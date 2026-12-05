#include "pch.h"
#include "progression.h"
#include "game.h"

#include <cstdio>
#include <cstring>
#include <string>

namespace
{
    constexpr uintptr_t rva_service = 0xd902db0;
    constexpr uintptr_t rva_model_root = 0x94334d0;   // (ctrl) -> controller model root
    constexpr uintptr_t rva_model_global = 0x94331c0; // () -> global model root
    constexpr uintptr_t rva_model_get = 0x94322c0;    // (root, {path begin, end}, create) -> model
    constexpr uintptr_t rva_model_set_int = 0x9435fd0; // (model, value)

    constexpr uint64_t h_progression = 0xdffc2cf2d66f1248ULL;
    constexpr uint64_t h_player = 0xc7091fb2a7344c70ULL;
    constexpr uint64_t h_xp = 0x08f14807b58ddf35ULL;
    constexpr uint64_t h_rank = 0x6db3201fd1eb3847ULL;
    constexpr uint64_t h_prestige = 0x847d5beda159d298ULL;
    constexpr uint64_t h_level_xp = 0x89dce07ddb4cf2c0ULL; // global model the Level & Rewards panel reads

    // The MP rank table (global_shared_mp.ff rank bundle): ranks 0-999, rank 999 ends at 46512000 xp and rank.gsc
    // caps the xp one below that.
    constexpr long long max_rank = 999;
    constexpr long long max_xp = 46511999;

    constexpr char default_file[] =
        "# The player level the menus show (redux proxy). Edit and save; it is applied within a second.\n"
        "# rank: the game's rank number, counting from 0 (rank 54 is level 55); 999 is the highest\n"
        "# xp: rank XP, for the Level & Rewards progress bar; 46511999 is the highest (rank 999 starts at 46464000)\n"
        "# prestige: 0 for none\n"
        "rank 0\n"
        "xp 0\n"
        "prestige 0\n";

    long long g_rank = 0, g_xp = 0, g_prestige = 0;

    std::string path()
    {
        return std::string(game::dir) + "\\players\\progression.txt";
    }

    FILETIME modified(const std::string& p)
    {
        WIN32_FILE_ATTRIBUTE_DATA a{};
        if (!GetFileAttributesExA(p.c_str(), GetFileExInfoStandard, &a))
            return {};
        return a.ftLastWriteTime;
    }

    bool load(const std::string& p)
    {
        FILE* f = nullptr;
        if (fopen_s(&f, p.c_str(), "r") || !f)
            return false;
        long long rank = 0, xp = 0, prestige = 0;
        char line[256];
        while (fgets(line, sizeof(line), f))
        {
            char key[32];
            long long v;
            if (line[0] == '#' || sscanf_s(line, "%31s %lld", key, static_cast<unsigned>(sizeof(key)), &v) != 2 || v < 0)
                continue;
            if (!_stricmp(key, "rank"))
                rank = v;
            else if (!_stricmp(key, "xp"))
                xp = v;
            else if (!_stricmp(key, "prestige"))
                prestige = v;
        }
        fclose(f);
        g_rank = rank < max_rank ? rank : max_rank;
        g_xp = xp < max_xp ? xp : max_xp;
        g_prestige = prestige;
        logger::write("progression: rank %lld, %lld xp, prestige %lld from %s", g_rank, g_xp, g_prestige, p.c_str());
        return true;
    }

    void set_model(int root, uint64_t leaf, int v)
    {
        const uint64_t path[3] = {h_progression, h_player, leaf};
        const uint64_t* range[2] = {path, path + 3};
        const int m = reinterpret_cast<int (*)(int, const uint64_t* const*, char)>(game::base + rva_model_get)(root, range, 1);
        if (m)
            reinterpret_cast<void (*)(int, int)>(game::base + rva_model_set_int)(m, v);
    }

    // Controller 0's cache entry, written when it differs, and the models, set every pass: they get reset (to 0)
    // without the cache changing, which left the Level & Rewards bar empty.
    void apply()
    {
        unsigned char* s = game::base + rva_service;
        const int xp = static_cast<int>(g_xp);
        auto& cache_xp = *reinterpret_cast<int32_t*>(s + 0x50);
        auto& cache_xp2 = *reinterpret_cast<int32_t*>(s + 0x78);
        auto& cache_rank = *reinterpret_cast<int64_t*>(s + 0x58);
        auto& cache_rank2 = *reinterpret_cast<int64_t*>(s + 0x80);
        auto& cache_prestige = *reinterpret_cast<int64_t*>(s + 0x60);
        if (cache_xp != xp || cache_xp2 || cache_rank != g_rank || cache_rank2 || cache_prestige != g_prestige)
        {
            cache_xp = xp, cache_xp2 = 0;
            cache_rank = g_rank, cache_rank2 = 0;
            cache_prestige = g_prestige;
            *reinterpret_cast<int64_t*>(s + 0x88) = g_prestige;
        }
        if (const int root = reinterpret_cast<int (*)(int)>(game::base + rva_model_root)(0))
        {
            set_model(root, h_xp, xp);
            set_model(root, h_rank, static_cast<int>(g_rank));
            set_model(root, h_prestige, static_cast<int>(g_prestige));
        }
        if (const int global = reinterpret_cast<int (*)()>(game::base + rva_model_global)())
            set_model(global, h_level_xp, xp);
    }

    // The models go away while the game shuts down (a read of 0x50 in 0x94322c0 after DLog_Shutdown, 2026-10-26), so
    // a fault here ends the updates instead of the game.
    bool apply_guarded()
    {
        __try
        {
            apply();
            return true;
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            return false;
        }
    }

    DWORD WINAPI watcher(LPVOID)
    {
        const std::string p = path();
        FILETIME seen = modified(p);
        for (;;)
        {
            Sleep(1000);
            const FILETIME now = modified(p);
            if (CompareFileTime(&now, &seen) != 0)
            {
                seen = now;
                load(p);
            }
            if (!apply_guarded())
            {
                logger::write("progression: the game's models went away (shutting down?), updates stopped");
                return 0;
            }
        }
    }
}

void progression::start()
{
    const std::string p = path();
    if (!load(p))
    {
        FILE* f = nullptr;
        if (!fopen_s(&f, p.c_str(), "w") && f)
        {
            fputs(default_file, f);
            fclose(f);
            logger::write("progression: wrote %s with rank 0", p.c_str());
        }
        else
            logger::write("progression: no %s and can't write it", p.c_str());
    }
    if (HANDLE thread = CreateThread(nullptr, 0, watcher, nullptr, 0, nullptr))
        CloseHandle(thread);
}
