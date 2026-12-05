#include "pch.h"
#include "images.h"
#include "game.h"
#include "gfx_image.h"
#include "patch.h"

#include <cstddef>
#include <cstring>
#include <string>

// How the game shows a dynamic image: RegisterDynamicImage (0x8d710d0) interns the source path (0x3bc3c80) and files
// a request (0x3bc4640), which takes one of the 32 $dynamic_image slots and asks the fetcher (0x3bc1b80) for the
// file's bytes. The fetcher's callback (0x3bc4410) decodes them with stb_image into RGBA8 sRGB, makes the image
// (0x84d1700) and uploads it (0x84d1cb0), and the request is marked loaded; the elements waiting on it then get
// "dynamicImageLoaded" with the material. The fetcher is hooked to answer paths that name one of our files at once,
// with the file's bytes, through that same callback.

namespace
{
    constexpr uintptr_t rva_fetch = 0x3bc1b80;  // (key*, callback, user) -> queued
    constexpr uintptr_t rva_intern = 0x3bc3c80; // (out*, path) -> out; first thing RegisterDynamicImage does
    constexpr uintptr_t rva_init = 0x3bc40c0;   // manager init, called once from the game's init (0x9ff3d49)
    constexpr uintptr_t rva_enabled = 0xe8669b8; // byte: the manager is up
    constexpr uintptr_t rva_manager = 0xe8669e0; // DynamicImages*

    constexpr uint8_t expect_fetch[] = {0x48, 0x89, 0x74, 0x24, 0x18, 0x57, 0x48, 0x83, 0xEC, 0x20};
    constexpr uint8_t expect_intern[] = {0x41, 0x56, 0x41, 0x57, 0x48, 0x83, 0xEC, 0x28};

    // The init only runs when a config entry (hash ca9606b6e6dea771, looked up by 0x3a49fb0) exists and, when it
    // names a dvar, that dvar is on. Both jumps past it are taken out so the manager always starts.
    constexpr uintptr_t rva_init_gate1 = 0x3bc413d;
    constexpr uintptr_t rva_init_gate2 = 0x3bc41ae;
    constexpr uint8_t expect_init_gate1[] = {0x0F, 0x84, 0xC3, 0x01, 0x00, 0x00}; // je 3bc4306
    constexpr uint8_t expect_init_gate2[] = {0x0F, 0x84, 0x52, 0x01, 0x00, 0x00}; // je 3bc4306
    constexpr uint8_t nop6[] = {0x66, 0x0F, 0x1F, 0x44, 0x00, 0x00};

    // An interned source path (manager +0x6360, 64 of them).
    struct PathEntry
    {
        const char* path;
        volatile LONG refs;
    };

    // What a request is keyed on, as the fetcher and its callback get it.
    struct Key
    {
        uint32_t source_type; // Enum ad46c96b9eb2ba80
        uint32_t pad;
        PathEntry* path;
    };

    // One request (manager +8, 0xd8 each, 32 of them).
    struct DynamicImage
    {
        uint8_t unknown00[8];
        GfxImage* image;      // +0x08 the $dynamic_image slot once loaded
        uint8_t builtin;      // +0x10 built-in image index, 0x54-0x73 ($dynamic_image_0-31)
        uint8_t unknown11[3];
        uint32_t status;      // +0x14 1 fetching, 3 loaded, 4 failed
        uint32_t source_type; // +0x18
        uint32_t pad1c;
        PathEntry* path;      // +0x20
        uint64_t listeners;   // +0x28 elements waiting on it, up to 16 at +0x30
        void* listener[16];   // +0x30
        uint8_t unknownb0[8];
        int32_t width;        // +0xb8 decoded size
        int32_t height;       // +0xbc
        uint8_t unknownc0[0x18]; // +0xd4 is a flag a repeated request clears
    };
    static_assert(offsetof(DynamicImage, status) == 0x14);
    static_assert(offsetof(DynamicImage, path) == 0x20);
    static_assert(offsetof(DynamicImage, listener) == 0x30);
    static_assert(offsetof(DynamicImage, width) == 0xb8);
    static_assert(sizeof(DynamicImage) == 0xd8);

    struct DynamicImages
    {
        uint64_t count;
        DynamicImage request[32];
    };

    using fetch_cb_t = void (*)(const Key*, void*, const void*, uint32_t);
    using fetch_t = bool (*)(const Key*, fetch_cb_t, void*);
    using intern_t = void* (*)(void*, const char*);
    fetch_t g_fetch = nullptr;
    intern_t g_intern = nullptr;
    volatile LONG g_init_tried = 0;

    // A source path we answer: a relative file name under images::dir ("logo.png", "menus/bg.jpg"), optionally
    // written as "file://..." or "redux://...". Anything else that has a scheme (http://) is left to the game.
    bool local_path(const char* path, std::string& out)
    {
        for (const char* scheme : {"file://", "redux://"})
        {
            const size_t n = strlen(scheme);
            if (_strnicmp(path, scheme, n) == 0)
            {
                path += n;
                break;
            }
        }
        if (!*path || strstr(path, "://") || strstr(path, "..") || strchr(path, ':') || *path == '/' || *path == '\\')
            return false;
        out = std::string(game::dir) + "\\" + images::dir + "\\" + path;
        for (char& c : out)
            if (c == '/')
                c = '\\';
        return true;
    }

    bool read_file(const std::string& path, std::string& data)
    {
        HANDLE h = CreateFileA(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
        if (h == INVALID_HANDLE_VALUE)
            return false;
        LARGE_INTEGER size{};
        bool ok = GetFileSizeEx(h, &size) && size.QuadPart > 0 && size.QuadPart < 0x4000000;
        if (ok)
        {
            data.resize(static_cast<size_t>(size.QuadPart));
            DWORD got = 0;
            ok = ReadFile(h, data.data(), static_cast<DWORD>(data.size()), &got, nullptr) && got == data.size();
        }
        CloseHandle(h);
        return ok;
    }

    const DynamicImage* find_request(const Key* key)
    {
        const auto* m = *reinterpret_cast<DynamicImages* const*>(game::base + rva_manager);
        if (!m)
            return nullptr;
        for (uint64_t i = 0; i < m->count && i < 32; i++)
            if (m->request[i].source_type == key->source_type && m->request[i].path == key->path)
                return &m->request[i];
        return nullptr;
    }

    bool hooked_fetch(const Key* key, fetch_cb_t callback, void* user)
    {
        std::string file, data;
        const char* path = key && key->path ? key->path->path : nullptr;
        if (!callback || !path || !local_path(path, file))
            return patch::spoof<bool>(reinterpret_cast<const void*>(g_fetch), key, callback, user);

        if (!read_file(file, data))
        {
            logger::write("images: %s: can't read %s", path, file.c_str());
            return false; // the request fails and the element shows its fallback
        }
        patch::spoof<void>(reinterpret_cast<const void*>(callback), key, user, data.data(), static_cast<uint32_t>(data.size()));

        const DynamicImage* r = find_request(key);
        const GfxImage* img = r ? r->image : nullptr;
        if (r && r->status == 3 && img)
            logger::write("images: %s -> $dynamic_image_%d, %ux%u format %x flags %x levels %u texture %x (%zu bytes)",
                          path, r->builtin - 0x54, img->width, img->height, img->format, img->flags, img->levelCount,
                          img->texture, data.size());
        else
            logger::write("images: %s (%zu bytes) didn't load (status %u); PNG or JPEG, up to about 1024x1024", path,
                          data.size(), r ? r->status : 0);
        return true;
    }

    // The manager may still be off if install ran after the game's init: start it the first time the LUI uses it.
    void* hooked_intern(void* out, const char* path)
    {
        if (!*(game::base + rva_enabled) && !InterlockedExchange(&g_init_tried, 1))
        {
            patch::spoof<void>(game::base + rva_init);
            logger::write("images: dynamic images %s", *(game::base + rva_enabled) ? "started" : "still off");
        }
        return patch::spoof<void*>(reinterpret_cast<const void*>(g_intern), out, path);
    }
}

void images::install()
{
    const int gates = patch::bytes(rva_init_gate1, expect_init_gate1, nop6, "dynamic image init gate 1") +
                      patch::bytes(rva_init_gate2, expect_init_gate2, nop6, "dynamic image init gate 2");
    const bool fetch = game::hook(rva_fetch, expect_fetch, g_fetch, &hooked_fetch);
    const bool intern = game::hook(rva_intern, expect_intern, g_intern, &hooked_intern);

    const std::string folder = std::string(game::dir) + "\\" + dir;
    CreateDirectoryA(folder.c_str(), nullptr);
    logger::write("images: %s from %s (fetch hook %d, init %d gates open, manager %s yet)", fetch && intern ? "serving" : "NOT serving",
                  folder.c_str(), fetch && intern, gates, *(game::base + rva_enabled) ? "up" : "not up");
    install_overrides();
}
