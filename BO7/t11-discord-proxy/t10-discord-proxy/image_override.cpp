#include "pch.h"
#include "images.h"
#include "game.h"
#include "gfx_image.h"
#include "patch.h"

#include <wincodec.h>
#include <wrl/client.h>

#include <algorithm>
#include <cstring>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#pragma comment(lib, "windowscodecs.lib")

// Replacing the game's own images, like h1-mod's images/<name>.png. An image asset gets its texture one of two ways:
// - not streamed: while its fastfile loads, 0x3a40410 gives the pixels that came with it to 0x88206c0, which makes
//   the texture from the image's fields (size, format, mips, flags) and those pixels (the game's Image_Setup);
// - streamed (flag 0x4, most of the big ones): the asset's init (0x3a3bf50) registers it with the streamer and gives it
//   a placeholder; the streamer makes the real texture later from the xpaks.
// Both are hooked. For an image that has a file under images::dir, the image is made a plain 2D one of the file's size
// and format, not streamed (so the streamer leaves it alone), and 0x88206c0 makes its texture from the file's pixels.

namespace
{
    constexpr uintptr_t rva_db_find = 0x3a516b0; // DB_FindXAssetHeader(type, hash, 0)
    constexpr int asset_image = 0xe;
    constexpr uint64_t hash_mask = 0x7FFFFFFFFFFFFFFFULL;

    constexpr uint8_t expect_create[] = {0x48, 0x89, 0x5C, 0x24, 0x10, 0x48, 0x89, 0x7C, 0x24, 0x18, 0x55};
    constexpr uint8_t expect_init[] = {0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x20};

    // Flags an override takes off; it sets GFX_IMAGE_KIND_2D (and GFX_IMAGE_SINGLE_MIP for one mip) instead.
    constexpr uint32_t override_cleared = GFX_IMAGE_SINGLE_MIP | GFX_IMAGE_STREAMED | GFX_IMAGE_STREAMED_8 |
                                          GFX_IMAGE_REMAP_FMT | GFX_IMAGE_KIND_MASK | GFX_IMAGE_UNKNOWN20000000;

    // The formats a file can be in. Each is checked against the game's own table (rva_dxgi_formats) before use.
    struct Format
    {
        uint32_t dxgi;
        uint8_t gfx;
        uint8_t bytes; // per pixel, or per 4x4 block
        bool block;
    };
    constexpr Format formats[] = {
        {28, GFX_PF_R8G8B8A8_UNORM, 4, false}, {29, GFX_PF_R8G8B8A8_UNORM_SRGB, 4, false},
        {87, GFX_PF_B8G8R8A8_UNORM, 4, false}, {91, GFX_PF_B8G8R8A8_UNORM_SRGB, 4, false},
        {71, GFX_PF_BC1_UNORM, 8, true},       {72, GFX_PF_BC1_UNORM_SRGB, 8, true},
        {74, GFX_PF_BC2_UNORM, 16, true},      {75, GFX_PF_BC2_UNORM_SRGB, 16, true},
        {77, GFX_PF_BC3_UNORM, 16, true},      {78, GFX_PF_BC3_UNORM_SRGB, 16, true},
        {80, GFX_PF_BC4_UNORM, 8, true},       {83, GFX_PF_BC5_UNORM, 16, true},
        {84, GFX_PF_BC5_SNORM, 16, true},      {95, GFX_PF_BC6H_UF16, 16, true},
        {96, GFX_PF_BC6H_SF16, 16, true},      {98, GFX_PF_BC7_UNORM, 16, true},
        {99, GFX_PF_BC7_UNORM_SRGB, 16, true},
    };

    const Format* format_of_dxgi(uint32_t dxgi)
    {
        for (const Format& f : formats)
            if (f.dxgi == dxgi)
                return *reinterpret_cast<const uint32_t*>(game::base + rva_dxgi_formats + f.gfx * 4) == dxgi ? &f : nullptr;
        return nullptr;
    }

    bool is_srgb(uint8_t format)
    {
        switch (format)
        {
        case GFX_PF_R8G8B8A8_UNORM_SRGB:
        case GFX_PF_B8G8R8A8_UNORM_SRGB:
        case GFX_PF_BC1_UNORM_SRGB:
        case GFX_PF_BC2_UNORM_SRGB:
        case GFX_PF_BC3_UNORM_SRGB:
        case GFX_PF_BC7_UNORM_SRGB:
            return true;
        default:
            return false;
        }
    }

    uint32_t full_chain(uint32_t w, uint32_t h)
    {
        uint32_t levels = 1;
        for (uint32_t d = (std::max)(w, h); d > 1; d >>= 1)
            levels++;
        return levels;
    }

    size_t mip_bytes(const Format& f, uint32_t w, uint32_t h)
    {
        return f.block ? size_t((w + 3) / 4) * ((h + 3) / 4) * f.bytes : size_t(w) * h * f.bytes;
    }

    // One file under images::dir and, once an image has asked for it, what's in it.
    struct Override
    {
        std::string name; // relative path, as found
        std::string file;
        bool tried = false;
        bool ok = false;
        uint32_t width = 0, height = 0, levels = 0;
        const Format* linear = nullptr; // what the image gets when its own format is linear
        const Format* srgb = nullptr;   // and when it's sRGB (the same for a DDS that says which)
        std::vector<uint8_t> pixels;    // every mip, packed, largest first
    };

    using create_t = void (*)(GfxImage*, const void*);
    using init_t = void (*)(GfxImage*, int);
    create_t g_create = nullptr;
    init_t g_init = nullptr;

    SRWLOCK g_lock = SRWLOCK_INIT;
    std::unordered_map<uint64_t, std::unique_ptr<Override>> g_overrides;
    std::vector<std::unique_ptr<Override>> g_retired; // from before an imageReload: their pixels may still be uploading
    volatile LONG g_log = 0;

    bool read_file(const std::string& path, std::string& data)
    {
        HANDLE h = CreateFileA(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
        if (h == INVALID_HANDLE_VALUE)
            return false;
        LARGE_INTEGER size{};
        bool ok = GetFileSizeEx(h, &size) && size.QuadPart > 0 && size.QuadPart < 0x20000000;
        if (ok)
        {
            data.resize(static_cast<size_t>(size.QuadPart));
            DWORD got = 0;
            ok = ReadFile(h, data.data(), static_cast<DWORD>(data.size()), &got, nullptr) && got == data.size();
        }
        CloseHandle(h);
        return ok;
    }

    // PNG, JPEG, BMP, GIF, TIFF through WIC, as RGBA8 with a box-filtered mip chain.
    const char* decode_wic(Override& o)
    {
        const HRESULT co = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        const char* err = nullptr;
        {
            using Microsoft::WRL::ComPtr;
            ComPtr<IWICImagingFactory> factory;
            ComPtr<IWICBitmapDecoder> decoder;
            ComPtr<IWICBitmapFrameDecode> frame;
            ComPtr<IWICBitmapSource> rgba;
            wchar_t path[MAX_PATH * 2] = {};
            MultiByteToWideChar(CP_ACP, 0, o.file.c_str(), -1, path, static_cast<int>(std::size(path)));
            UINT w = 0, h = 0;
            if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory))))
                err = "WIC isn't available";
            else if (FAILED(factory->CreateDecoderFromFilename(path, nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &decoder)) ||
                     FAILED(decoder->GetFrame(0, &frame)) ||
                     FAILED(WICConvertBitmapSource(GUID_WICPixelFormat32bppRGBA, frame.Get(), &rgba)) ||
                     FAILED(rgba->GetSize(&w, &h)))
                err = "can't decode it";
            else if (!w || !h || w > 16384 || h > 16384)
                err = "it's over 16384 pixels";
            else
            {
                o.pixels.resize(size_t(w) * h * 4);
                if (FAILED(rgba->CopyPixels(nullptr, w * 4, static_cast<UINT>(o.pixels.size()), o.pixels.data())))
                    err = "can't decode it";
                o.width = w;
                o.height = h;
            }
        }
        if (SUCCEEDED(co))
            CoUninitialize();
        if (err)
            return err;

        o.linear = format_of_dxgi(28);
        o.srgb = format_of_dxgi(29);
        if (!o.linear || !o.srgb)
            return "the game's format table doesn't have RGBA8";

        uint32_t w = o.width, h = o.height;
        size_t src = 0;
        o.levels = 1;
        for (const uint32_t levels = full_chain(w, h); o.levels < levels; o.levels++)
        {
            const uint32_t nw = (std::max)(1u, w / 2), nh = (std::max)(1u, h / 2);
            const size_t dst = o.pixels.size();
            o.pixels.resize(dst + size_t(nw) * nh * 4);
            const uint8_t* s = o.pixels.data() + src;
            uint8_t* d = o.pixels.data() + dst;
            for (uint32_t y = 0; y < nh; y++)
            {
                const uint32_t y0 = (std::min)(2 * y, h - 1), y1 = (std::min)(2 * y + 1, h - 1);
                for (uint32_t x = 0; x < nw; x++)
                {
                    const uint32_t x0 = (std::min)(2 * x, w - 1), x1 = (std::min)(2 * x + 1, w - 1);
                    for (int c = 0; c < 4; c++)
                        d[(size_t(y) * nw + x) * 4 + c] = static_cast<uint8_t>(
                            (s[(size_t(y0) * w + x0) * 4 + c] + s[(size_t(y0) * w + x1) * 4 + c] +
                             s[(size_t(y1) * w + x0) * 4 + c] + s[(size_t(y1) * w + x1) * 4 + c] + 2) / 4);
                }
            }
            src = dst;
            w = nw;
            h = nh;
        }
        return nullptr;
    }

    // A plain 2D DDS: DX10 header, DXT1-5 / ATI1 / ATI2 / BC4U / BC5U, or 32-bit RGBA / BGRA. Its mips are used as they
    // are; it needs at least one.
    const char* decode_dds(Override& o)
    {
        std::string data;
        if (!read_file(o.file, data))
            return "can't read it";
        if (data.size() < 128 || memcmp(data.data(), "DDS ", 4) != 0)
            return "not a DDS file";
        const auto u = [&](size_t off) {
            uint32_t v;
            memcpy(&v, data.data() + off, 4);
            return v;
        };
        const auto fourcc = [](const char (&s)[5]) {
            return uint32_t(uint8_t(s[0])) | uint32_t(uint8_t(s[1])) << 8 | uint32_t(uint8_t(s[2])) << 16 | uint32_t(uint8_t(s[3])) << 24;
        };

        const uint32_t height = u(12), width = u(16), mips = (std::max)(1u, u(28));
        const uint32_t pf_flags = u(80), cc = u(84), bits = u(88), rmask = u(92), gmask = u(96), bmask = u(100);
        if (u(112) & (0x200 | 0x200000)) // DDSCAPS2_CUBEMAP, DDSCAPS2_VOLUME
            return "only plain 2D textures (not a cube or volume)";

        size_t offset = 128;
        uint32_t linear = 0, srgb = 0;
        if (pf_flags & 0x4) // DDPF_FOURCC
        {
            if (cc == fourcc("DX10"))
            {
                if (data.size() < 148)
                    return "its DX10 header is cut off";
                if (u(132) != 3 || (u(136) & 0x4) || u(140) > 1) // TEXTURE2D, not TEXTURECUBE, one element
                    return "only plain 2D textures (not a cube or array)";
                linear = srgb = u(128);
                offset = 148;
            }
            else if (cc == fourcc("DXT1"))
                linear = 71, srgb = 72;
            else if (cc == fourcc("DXT2") || cc == fourcc("DXT3"))
                linear = 74, srgb = 75;
            else if (cc == fourcc("DXT4") || cc == fourcc("DXT5"))
                linear = 77, srgb = 78;
            else if (cc == fourcc("ATI1") || cc == fourcc("BC4U"))
                linear = srgb = 80;
            else if (cc == fourcc("ATI2") || cc == fourcc("BC5U"))
                linear = srgb = 83;
            else
                return "its compression isn't one the game has (DX10, DXT1-5, ATI1/2, BC4U/BC5U)";
        }
        else if ((pf_flags & 0x40) && bits == 32 && rmask == 0xff && gmask == 0xff00 && bmask == 0xff0000)
            linear = 28, srgb = 29;
        else if ((pf_flags & 0x40) && bits == 32 && rmask == 0xff0000 && gmask == 0xff00 && bmask == 0xff)
            linear = 87, srgb = 91;
        else
            return "its pixel format isn't one the game has";

        o.linear = format_of_dxgi(linear);
        o.srgb = format_of_dxgi(srgb);
        if (!o.linear || !o.srgb)
            return "its DXGI format isn't one we can give the game (RGBA8, BGRA8, BC1-7)";
        if (!width || !height || width > 16384 || height > 16384)
            return "it's empty or over 16384 pixels";
        if (o.linear->block && (width % 4 || height % 4))
            return "a block-compressed texture's size must be a multiple of 4";

        o.width = width;
        o.height = height;
        o.levels = (std::min)(mips, full_chain(width, height));
        size_t total = 0;
        for (uint32_t m = 0; m < o.levels; m++)
            total += mip_bytes(*o.linear, (std::max)(1u, width >> m), (std::max)(1u, height >> m));
        if (data.size() - offset < total)
            return "it's shorter than its mips";
        o.pixels.assign(data.begin() + offset, data.begin() + offset + total);
        return nullptr;
    }

    // Under g_lock (exclusive).
    bool load(Override& o)
    {
        if (o.tried)
            return o.ok;
        o.tried = true;
        const size_t dot = o.file.find_last_of('.');
        const bool dds = dot != std::string::npos && _stricmp(o.file.c_str() + dot, ".dds") == 0;
        if (const char* err = dds ? decode_dds(o) : decode_wic(o))
        {
            o.pixels.clear();
            o.pixels.shrink_to_fit();
            logger::write("images: %s isn't used: %s", o.name.c_str(), err);
            return false;
        }
        o.ok = true;
        return true;
    }

    // The override for an image, decoded the first time one asks for it.
    const Override* find(const GfxImage* image)
    {
        if (!image)
            return nullptr;
        AcquireSRWLockExclusive(&g_lock);
        const auto it = g_overrides.find(image->name & hash_mask);
        const Override* o = it != g_overrides.end() && load(*it->second) ? it->second.get() : nullptr;
        ReleaseSRWLockExclusive(&g_lock);
        return o;
    }

    // Makes the image a plain 2D one of the file's size and format, not streamed.
    bool apply(GfxImage* image, const Override& o)
    {
        if ((image->flags & GFX_IMAGE_KIND_MASK) != GFX_IMAGE_KIND_2D)
        {
            logger::write("images: %s isn't used for %llx: that's not a 2D image (flags %x)", o.name.c_str(),
                          static_cast<unsigned long long>(image->name & hash_mask), image->flags);
            return false;
        }
        const Format& f = is_srgb(image->format) ? *o.srgb : *o.linear;
        logger::write("images: %s -> %llx, %ux%u format %x, %u mips (was %ux%u format %x, %u mips, flags %x%s)",
                      o.name.c_str(), static_cast<unsigned long long>(image->name & hash_mask), o.width, o.height, f.gfx,
                      o.levels, image->width, image->height, image->format, image->levelCount, image->flags,
                      image->flags & GFX_IMAGE_STREAMED ? ", streamed" : "");
        image->width = static_cast<uint16_t>(o.width);
        image->height = static_cast<uint16_t>(o.height);
        image->depth = 1;
        image->arraySize = 1;
        image->format = f.gfx;
        image->levelCount = static_cast<uint8_t>(o.levels);
        image->flags = (image->flags & ~override_cleared) | GFX_IMAGE_KIND_2D | (o.levels == 1 ? GFX_IMAGE_SINGLE_MIP : 0);
        image->size = static_cast<uint32_t>((o.pixels.size() + 15) & ~size_t(15));
        return true;
    }

    // An image that isn't streamed, as its fastfile loads.
    void hooked_create(GfxImage* image, const void* pixels)
    {
        if (const Override* o = find(image); o && apply(image, *o))
            pixels = o->pixels.data();
        patch::spoof<void>(reinterpret_cast<const void*>(g_create), image, pixels);
    }

    // Every image, as it's linked; a streamed one with an override gets its texture here instead of from the streamer.
    void hooked_init(GfxImage* image, int arg)
    {
        if (g_log && image)
            logger::write("images: image %llx %ux%u format %x, %u mips, flags %x%s",
                          static_cast<unsigned long long>(image->name & hash_mask), image->width, image->height,
                          image->format, image->levelCount, image->flags,
                          image->flags & GFX_IMAGE_STREAMED ? ", streamed" : "");

        const Override* o = image && (image->flags & GFX_IMAGE_STREAMED) ? find(image) : nullptr;
        if (!o || !apply(image, *o))
            return patch::spoof<void>(reinterpret_cast<const void*>(g_init), image, arg);
        patch::spoof<void>(reinterpret_cast<const void*>(g_init), image, arg); // not streamed now: no placeholder
        patch::spoof<void>(reinterpret_cast<const void*>(g_create), image, o->pixels.data());
    }

    // The hash a file stands for: written out ("ximage_<hex>", "0x<hex>", "#x4<hex>" or 16 hex digits, the last part
    // of the path only), or else the asset name its path spells (ui/emblems/foo.png is the image "ui/emblems/foo").
    uint64_t hash_of(const std::string& stem)
    {
        const size_t slash = stem.find_last_of('/');
        const std::string last = slash == std::string::npos ? stem : stem.substr(slash + 1);
        const auto hex = [](const std::string& s, uint64_t& out) {
            if (s.empty() || s.size() > 16)
                return false;
            out = 0;
            for (char c : s)
            {
                const int v = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
                if (v < 0)
                    return false;
                out = out << 4 | v;
            }
            return true;
        };
        uint64_t h = 0;
        for (const char* prefix : {"ximage_", "0x", "#x4"})
            if (_strnicmp(last.c_str(), prefix, strlen(prefix)) == 0 && hex(last.substr(strlen(prefix)), h))
                return h & hash_mask;
        if (last.size() == 16 && hex(last, h))
            return h & hash_mask;
        return game::asset_hash(stem.c_str());
    }

    void scan(const std::string& root, const std::string& rel, std::unordered_map<uint64_t, std::unique_ptr<Override>>& out)
    {
        WIN32_FIND_DATAA fd;
        HANDLE h = FindFirstFileA((root + "\\" + rel + "*").c_str(), &fd);
        if (h == INVALID_HANDLE_VALUE)
            return;
        do
        {
            const std::string name = fd.cFileName;
            if (name == "." || name == "..")
                continue;
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
            {
                scan(root, rel + name + "\\", out);
                continue;
            }
            const size_t dot = name.find_last_of('.');
            if (dot == std::string::npos)
                continue;
            const char* ext = name.c_str() + dot;
            bool image_file = false;
            for (const char* e : {".png", ".jpg", ".jpeg", ".bmp", ".gif", ".tif", ".tiff", ".dds"})
                image_file |= _stricmp(ext, e) == 0;
            if (!image_file)
                continue;

            std::string stem = rel + name.substr(0, dot);
            std::replace(stem.begin(), stem.end(), '\\', '/');
            const uint64_t hash = hash_of(stem);
            if (const auto it = out.find(hash); it != out.end())
            {
                logger::write("images: %s%s is the same image as %s, skipped", rel.c_str(), name.c_str(), it->second->name.c_str());
                continue;
            }
            auto o = std::make_unique<Override>();
            o->name = rel + name;
            std::replace(o->name.begin(), o->name.end(), '\\', '/');
            o->file = root + "\\" + rel + name;
            out.emplace(hash, std::move(o));
        } while (FindNextFileA(h, &fd));
        FindClose(h);
    }

    std::unordered_map<uint64_t, std::unique_ptr<Override>> scan_all()
    {
        std::unordered_map<uint64_t, std::unique_ptr<Override>> found;
        scan(std::string(game::dir) + "\\" + images::dir, "", found);
        return found;
    }
}

void images::install_overrides()
{
    g_overrides = scan_all();
    const bool create = game::hook(rva_image_create_texture, expect_create, g_create, &hooked_create);
    const bool init = game::hook(rva_image_init, expect_init, g_init, &hooked_init);
    logger::write("images: %zu image files can replace the game's (create hook %d, init hook %d)", g_overrides.size(),
                  create, init);
    for (const auto& [hash, o] : g_overrides)
        logger::write("images:   %s = %llx", o->name.c_str(), static_cast<unsigned long long>(hash));
}

// Looks at the folder again and puts every override on the images that are already loaded. Their old textures are
// left as they are (one may still be drawing).
void images::reload()
{
    if (!g_create)
        return logger::write("images: not hooked, nothing to reload");
    auto found = scan_all();
    int applied = 0;
    AcquireSRWLockExclusive(&g_lock);
    for (auto& [hash, o] : g_overrides)
        g_retired.push_back(std::move(o));
    g_overrides = std::move(found);
    for (auto& [hash, o] : g_overrides)
    {
        auto* image = patch::spoof<GfxImage*>(game::base + rva_db_find, asset_image, hash, 0);
        if (!image || (image->name & hash_mask) != hash || !load(*o) || !apply(image, *o))
            continue;
        patch::spoof<void>(reinterpret_cast<const void*>(g_create), image, o->pixels.data());
        applied++;
    }
    const size_t total = g_overrides.size();
    ReleaseSRWLockExclusive(&g_lock);
    logger::write("images: reload: %zu image files, %d put on loaded images", total, applied);
}

void images::toggle_log()
{
    const bool on = !InterlockedXor(&g_log, 1);
    logger::write("images: logging every image as it loads %s", on ? "on" : "off");
}
