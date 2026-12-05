#include "pch.h"
#include "lui.h"
#include "game.h"

#include <cstddef>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

// How the game loads a Lua module: the state's two loader callbacks (by name 0x8d08510, by hash 0x8d08540, set when
// the state is made) both end in 0x8d08590, which looks the module up as asset type 0x47 (luafile) by its name hash
// (0x29ece90 of "ui/name.lua") and compiles it with lua_load (0xb055110) using the reader 0x8d07de0. The reader
// returns the asset's whole buffer on every call, which only works for bytecode (it stops at its end marker); our
// files are source, so the reader is hooked to hand ours over once and then report the end.

namespace
{
    constexpr uintptr_t rva_reader = 0x8d07de0; // (L, data = {asset*, ...}, size_t* size) -> const char*
    constexpr uint8_t expect_reader[] = {0x48, 0x89, 0x5C, 0x24, 0x20, 0x56}; // mov [rsp+20h],rbx; push rsi

    // The luafile asset as the reader uses it: name hash +0, compressed flag +0x3b (1 = zlib), length +0x3c, buffer
    // +0x40. The bytes in between are not read on this path and are left zero.
    struct LuaFileAsset
    {
        uint64_t name;
        uint8_t unknown08[0x33];
        uint8_t compressed;
        int32_t length;
        const char* buffer;
    };
    static_assert(offsetof(LuaFileAsset, compressed) == 0x3b);
    static_assert(offsetof(LuaFileAsset, length) == 0x3c);
    static_assert(offsetof(LuaFileAsset, buffer) == 0x40);

    struct Module
    {
        std::string path; // relative to lui::dir, for the log
        uint64_t name = 0;
        FILETIME written{};
        std::string source;
        LuaFileAsset asset{};
        bool served = false; // the current load has had the source
    };

    using reader_t = const char* (*)(void*, void*, size_t*);
    reader_t g_reader = nullptr;

    // unique_ptr: the assets must not move while the game holds them.
    std::vector<std::unique_ptr<Module>> g_modules;
    SRWLOCK g_lock = SRWLOCK_INIT;
    ULONGLONG g_last_scan = 0;

    std::string full_path(const std::string& relative)
    {
        return std::string(game::dir) + "\\" + lui::dir + "\\" + relative;
    }

    bool load_file(Module& m)
    {
        WIN32_FILE_ATTRIBUTE_DATA attr;
        if (!GetFileAttributesExA(full_path(m.path).c_str(), GetFileExInfoStandard, &attr))
            return false;
        if (!m.source.empty() && CompareFileTime(&attr.ftLastWriteTime, &m.written) == 0)
            return true;

        FILE* f = nullptr;
        if (fopen_s(&f, full_path(m.path).c_str(), "rb") != 0 || !f)
            return false;
        std::string text;
        char buf[16384];
        for (size_t n; (n = fread(buf, 1, sizeof(buf), f)) > 0;)
            text.append(buf, n);
        fclose(f);
        if (text.empty())
            return false;

        m.source = std::move(text);
        m.written = attr.ftLastWriteTime;
        m.asset.buffer = m.source.data();
        m.asset.length = static_cast<int32_t>(m.source.size());
        logger::write("lui: loaded %s (%zu bytes)", m.path.c_str(), m.source.size());
        return true;
    }

    void scan(const std::string& relative)
    {
        WIN32_FIND_DATAA fd;
        HANDLE h = FindFirstFileA((full_path(relative) + "*").c_str(), &fd);
        if (h == INVALID_HANDLE_VALUE)
            return;
        do
        {
            const std::string name = fd.cFileName;
            if (name == "." || name == "..")
                continue;
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
            {
                scan(relative + name + "\\");
                continue;
            }
            if (name.size() < 4 || _stricmp(name.c_str() + name.size() - 4, ".lua") != 0)
                continue;

            const std::string path = relative + name;
            const uint64_t hash = game::asset_hash(path.c_str());
            bool known = false;
            for (const auto& m : g_modules)
                known |= m->name == hash;
            if (known)
                continue;

            auto m = std::make_unique<Module>();
            m->path = path;
            m->name = hash;
            m->asset.name = hash;
            logger::write("lui: %s replaces module %016llx", path.c_str(), hash);
            g_modules.push_back(std::move(m));
        } while (FindNextFileA(h, &fd));
        FindClose(h);
    }

    const char* hooked_reader(void* L, void* data, size_t* size)
    {
        const void* asset = data ? *static_cast<void* const*>(data) : nullptr;
        AcquireSRWLockShared(&g_lock);
        Module* ours = nullptr;
        for (const auto& m : g_modules)
        {
            if (&m->asset == asset)
                ours = m.get();
        }
        ReleaseSRWLockShared(&g_lock);
        if (!ours)
            return g_reader(L, data, size);

        if (ours->served)
        {
            *size = 0;
            return nullptr;
        }
        ours->served = true;
        *size = ours->source.size();
        return ours->source.data();
    }
}

void lui::install()
{
    game::hook(rva_reader, expect_reader, g_reader, &hooked_reader);
    logger::write("lui: hook reader=%p, files from %s\\%s", g_reader, game::dir, lui::dir);
}

void* lui::find(uint64_t name)
{
    if (!g_reader)
        return nullptr;

    AcquireSRWLockExclusive(&g_lock);
    const ULONGLONG now = GetTickCount64();
    if (now - g_last_scan >= 2000)
    {
        g_last_scan = now;
        scan("");
    }

    void* found = nullptr;
    for (const auto& m : g_modules)
    {
        if (m->name != name)
            continue;
        if (load_file(*m))
        {
            m->served = false; // the lookup comes right before each load
            found = &m->asset;
        }
        break;
    }
    ReleaseSRWLockExclusive(&g_lock);
    return found;
}
