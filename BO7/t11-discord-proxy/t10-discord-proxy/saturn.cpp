#include "pch.h"
#include "saturn.h"
#include "assets.h"
#include "cfg.h"
#include "game.h"
#include "game_console.h"
#include "images.h"
#include "patch.h"
#include "pmove.h"

#include <cstdlib>
#include <cstring>
#include <intrin.h>
#include <iterator>

namespace
{
    // ---------- game functions and data (Saturn sig id in brackets) ----------

    constexpr uintptr_t rva_init = 0x9fd8da0;             // [702f60f6] its return is Saturn's post_load
    constexpr uintptr_t rva_frontend = 0xa0a8c60;         // [d61bcaab]
    constexpr uintptr_t rva_dvar_find = 0xa90f840;        // [6352a748] (name hash) -> dvar, bool value at +0x28
    constexpr uintptr_t rva_dvar_register_bool = 0xa9109e0; // [2abe1681] (hash, value, flags, desc)
    constexpr uintptr_t rva_dvar_register = 0xa911250;    // [843ac157] (hash, type, flags, value*, domain*, desc)
    constexpr uintptr_t rva_dvar_set = 0xa913900;         // [eafd6382] (dvar, value*, source, ...)
    constexpr uintptr_t rva_cmd_add = 0x9f63ef0;          // [df00b8b3] (name, fn, cmd_function_s*)
    constexpr uintptr_t rva_cmd_args = 0x12f15a90;        // [8d91c747] nesting +0, argc[] +0x44, argv[] +0x68
    constexpr uintptr_t rva_lobby = 0x33826c0;            // [bd0ab0e4] () -> game lobby session
    constexpr uintptr_t rva_lobby_go = 0x33b3990;         // [45cc17c4] (session, 0)
    constexpr uintptr_t rva_map_restart = 0xa5a76c0;      // [9ac6b0bc] (1, 0)
    constexpr uintptr_t rva_lui_open_menu = 0xa8ea0e0;    // [b701e482] (controller, menu hash, 0, 0, 0)
    constexpr uintptr_t rva_lui_shutdown = 0x8da2e00;     // [7b807245]
    constexpr uintptr_t rva_lui_init = 0x8d94970;         // [85ae9459] (frontend, 0)
    constexpr uintptr_t rva_client_ui = 0xe23e890;        // [50bc1573] key catcher flags at +4
    constexpr uintptr_t rva_server_flag = 0x9ff4020;      // [d1865013]

    constexpr uint64_t h_sv_running = 0x3db32dae8d48e097ULL;
    constexpr uint64_t h_systemlink = 0xa3ddb961100b5f47ULL;
    constexpr uint64_t h_xblive_privatematch = 0x485ef1ed1d39d3a3ULL;
    constexpr uint64_t h_forced_bool = 0xd5c285c156418645ULL; // registered true instead of false (name unknown)

    // ---------- patches once the code is unpacked ----------

    struct Bytes
    {
        uintptr_t rva;
        uint8_t expect[16];
        size_t expect_n;
        uint8_t write[16];
        size_t write_n;
        const char* what;
    };

    // The `*r8 = 0x0b6db5103add6ff9; return 1` and `*r8 = rdx; return 1` stubs are written in place of the code.
    const Bytes code_patches[] = {
        {0x9ae7aa0, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x8B, 0xFA, 0x49, 0x8B, 0xD8, 0x8B}, 16,
         {0x48, 0xB8, 0xF9, 0x6F, 0xDD, 0x3A, 0x10, 0xB5, 0x6D, 0x0B, 0x49, 0x89, 0x00, 0xB0, 0x01, 0xC3}, 16,
         "9ae7aa0 -> *out = 0b6db5103add6ff9, true"},
        {0xa187970, {0x48, 0x83, 0xEC, 0x28, 0x48, 0x63, 0xC1}, 7, {0xB8, 0x01, 0x00, 0x00, 0x00, 0xC3}, 6,
         "a187970 -> 1"},
        {0x969aa20, {0x40, 0x53, 0x48, 0x83, 0xEC, 0x20}, 6, {0xB0, 0x01, 0xC3}, 3, "969aa20 -> true"},
        {0x9bcf120, {0x48, 0x83, 0xEC, 0x38, 0x4C, 0x8D}, 6, {0xB8, 0x63, 0x00, 0x00, 0x00, 0xC3}, 6,
         "item quantity -> 99"},
        {0xa5e973e, {0x0F, 0x85, 0x45, 0x01, 0x00, 0x00}, 6, {0x90, 0x90, 0x90, 0x90, 0x90, 0x90}, 6, "a5e973e jne"},
        // Saturn 46350: in DB_FindXAssetHeader (0x3a516e0), the jump to the fatal missing-asset error (Com_Error
        // 0xcae6e5dd at 0x3a51e87); without it the lookup goes on and comes back without the asset.
        {0x3a51ba4, {0x0F, 0x85, 0x6D, 0x02, 0x00, 0x00}, 6, {0x90, 0x90, 0x90, 0x90, 0x90, 0x90}, 6, "3a51ba4 missing asset error"},
        // Ours, not Saturn's: the online login state machine (0x9ae5b30, state per controller at 0x1259a4b8: 1
        // requested, 2 active, 3 success, 4 failure; the LUI's onlineServices fence lets the main menu through only
        // on 3) asks whether login task 0x400 failed (0x969a9b0, status flag 8) before it asks whether it succeeded.
        // With no real online service it always fails ("Failed to login to online services"), so those three
        // checks answer "not failed" (xor al, al) and a finished login is a success. Without Saturn the task doesn't
        // always finish either (the title screen sits on "Connecting"), so state 2 doesn't wait for it: its first
        // instruction jumps to the `state = 3` exit at 0x9ae5c50.
        {0x9ae5b7a, {0xE8, 0x31, 0x4E, 0xBB, 0xFF}, 5, {0x30, 0xC0, 0x90, 0x90, 0x90}, 5, "9ae5b7a login failed? -> no"},
        {0x9ae5bc7, {0xE8, 0xE4, 0x4D, 0xBB, 0xFF}, 5, {0x30, 0xC0, 0x90, 0x90, 0x90}, 5, "9ae5bc7 login failed? -> no"},
        {0x9ae5c36, {0xE8, 0x75, 0x4D, 0xBB, 0xFF}, 5, {0x30, 0xC0, 0x90, 0x90, 0x90}, 5, "9ae5c36 login failed? -> no"},
        {0x9ae5bee, {0xE8, 0xBD, 0x4C, 0x02, 0x00}, 5, {0xE9, 0x5D, 0x00, 0x00, 0x00}, 5, "9ae5bee login active -> success"},
        {0xa5e95fc, {0xE8, 0x8F, 0xAA, 0xC2, 0xFF}, 5, {0xB0, 0x01, 0x90, 0x90, 0x90}, 5, "a5e95fc call -> true"},
        {0x96fb300, {0x48, 0x8B, 0x05, 0x89, 0x57, 0x84, 0x09}, 7, {0xB0, 0x01, 0xC3}, 3, "96fb300 -> true"},
        {0x9c046e0, {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48}, 6, {0x49, 0x89, 0x10, 0xB0, 0x01, 0xC3}, 6,
         "9c046e0 -> *out = arg, true"},
        {0x9c042c0, {0x48, 0x89, 0x74, 0x24, 0x18, 0x48}, 6, {0x49, 0x89, 0x10, 0xB0, 0x01, 0xC3}, 6,
         "9c042c0 -> *out = arg, true"},
        {0x8e55f7c, {0xE8, 0xEF, 0x51, 0x8A, 0x00}, 5, {0xB0, 0x00, 0x90, 0x90, 0x90}, 5, "8e55f7c call -> false"},
        {0x966d460, {0x48, 0x63, 0xC1, 0x48, 0x8D, 0x0C, 0x40}, 7, {0x33, 0xC0, 0xC3}, 3, "kill switches -> off"},
        {0x33db480, {0x40, 0x53, 0x55, 0x56, 0x57}, 5, {0xC3}, 1, "33db480 -> ret"},
        // UnlockFeed function 2a12f0c416f9c83f: no results
        {0x9020540, {0x48, 0x89, 0x6C, 0x24, 0x18}, 5, {0x33, 0xC0, 0xC3}, 3, "lua UnlockFeed 2a12f0c416f9c83f"},
    };

    // Lua C functions that push one boolean and return 1, which the overridden ones jump to. The Lua API checks
    // that its caller is game code, so the replacement has to be game code too.
    constexpr uintptr_t rva_lua_true = 0x8cebc90;
    constexpr uintptr_t rva_lua_false = 0x8ce6fb0;
    constexpr uint8_t expect_lua_true[] = {0x48, 0x83, 0xEC, 0x28, 0xBA, 0x01, 0x00, 0x00, 0x00, 0xE8};
    constexpr uint8_t expect_lua_false[] = {0x48, 0x83, 0xEC, 0x28, 0x33, 0xD2, 0xE8};

    struct LuaOverride
    {
        uintptr_t rva;
        uint8_t expect[6];
        bool value;
        const char* what;
    };
    const LuaOverride lua_overrides[] = {
        {0x8f7d080, {0x40, 0x57, 0x48, 0x83, 0xEC, 0x70}, true, "lua Engine c5ea7eb683287036"},
        {0x8f7c2e0, {0x40, 0x53, 0x48, 0x83, 0xEC, 0x20}, false, "lua Engine 2a702108a29ecd3c"},
        {0x8f7b0c0, {0x48, 0x89, 0x74, 0x24, 0x18, 0x57}, true, "lua Engine a8b495dc361731f7"},
        {0x8f7b230, {0x48, 0x89, 0x74, 0x24, 0x18, 0x57}, true, "lua Engine 1eb0606d5d898ba6"},
        {0x9004480, {0x40, 0x53, 0x48, 0x83, 0xEC, 0x20}, false, "lua Social 04ea0063f0473c43"},
        {0x8f77d80, {0x40, 0x53, 0x48, 0x83, 0xEC, 0x20}, true, "lua Engine 0dd9d856ea1c159e"},
    };

    template <typename F>
    const void* fp(F f)
    {
        return reinterpret_cast<const void*>(f);
    }

    unsigned char* find_dvar(uint64_t hash)
    {
        return patch::spoof<unsigned char*>(game::base + rva_dvar_find, hash);
    }

    bool dvar_bool(uint64_t hash)
    {
        const unsigned char* d = find_dvar(hash);
        return d && d[0x28];
    }

    // Saturn b13e0, in place of the call at a5e95b5 (to 9b1d9d0): true on a listen server outside the frontend.
    bool hosting_check()
    {
        if (patch::spoof<char>(game::base + rva_frontend))
            return false;
        return dvar_bool(h_sv_running) && !patch::spoof<char>(game::base + rva_server_flag);
    }

    // Stores the platform id (cx) in a global; Saturn passes 1 for 2.
    using platform_set_t = void (*)(uint16_t);
    platform_set_t g_platform_set = nullptr;
    constexpr uint8_t expect_platform_set[] = {0x66, 0x89, 0x0D, 0x71, 0x8F, 0xBC, 0x08, 0xC3};

    void hooked_platform_set(uint16_t v)
    {
        patch::spoof<void>(fp(g_platform_set), v == 2 ? 1 : v);
    }

    // Saturn b16a0: a value of 2 the lookup gives back is changed to 1.
    using lookup_t = char (*)(uintptr_t, uintptr_t, int64_t*, uintptr_t);
    lookup_t g_lookup = nullptr;
    constexpr uintptr_t rva_lookup = 0xa18ad20; // [67040838]
    constexpr uint8_t expect_lookup[] = {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C};

    char hooked_lookup(uintptr_t a, uintptr_t b, int64_t* out, uintptr_t d)
    {
        const char r = patch::spoof<char>(fp(g_lookup), a, b, out, d);
        if (r && *out == 2)
            *out = 1;
        return r;
    }

    using dvar_register_t = uintptr_t (*)(uint64_t, uintptr_t, uintptr_t, unsigned char*, uintptr_t, uintptr_t);
    dvar_register_t g_dvar_register = nullptr;
    constexpr uint8_t expect_dvar_register[] = {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C, 0x24, 0x10};

    uintptr_t hooked_dvar_register(uint64_t hash, uintptr_t type, uintptr_t flags, unsigned char* value,
                                   uintptr_t domain, uintptr_t desc)
    {
        if (hash == h_forced_bool && static_cast<uint8_t>(type) == 0)
            value[0] = 1;
        return patch::spoof(fp(g_dvar_register), hash, type, flags, value, domain, desc);
    }

    // systemlink stays true whatever sets it.
    using dvar_set_t = uintptr_t (*)(unsigned char*, unsigned char*, uintptr_t, uintptr_t);
    dvar_set_t g_dvar_set = nullptr;
    constexpr uint8_t expect_dvar_set[] = {0x40, 0x53, 0x55, 0x56, 0x57, 0x48, 0x83, 0xEC, 0x48};

    uintptr_t hooked_dvar_set(unsigned char* dvar, unsigned char* value, uintptr_t source, uintptr_t r9)
    {
        if (*reinterpret_cast<const uint64_t*>(dvar) == h_systemlink)
            value[0] = 1;
        return patch::spoof(fp(g_dvar_set), dvar, value, source, r9);
    }

    using init_t = uintptr_t (*)(uintptr_t, uintptr_t, uintptr_t, uintptr_t);
    init_t g_init = nullptr;
    constexpr uint8_t expect_init[] = {0x48, 0x89, 0x5C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18};

    void after_init();
    volatile LONG g_init_done = 0;

    // The game's init; Saturn's post_load runs once it returns.
    uintptr_t hooked_init(uintptr_t a, uintptr_t b, uintptr_t c, uintptr_t d)
    {
        const uintptr_t r = patch::spoof(fp(g_init), a, b, c, d);
        if (!InterlockedExchange(&g_init_done, 1))
            after_init();
        return r;
    }

    void after_unpack()
    {
        patch::init_spoof();

        int applied = 0, total = 0;
        for (const Bytes& b : code_patches)
        {
            total++;
            applied += patch::bytes(b.rva, b.expect, b.expect_n, b.write, b.write_n, b.what);
        }
        if (memcmp(game::base + rva_lua_true, expect_lua_true, sizeof(expect_lua_true)) == 0 &&
            memcmp(game::base + rva_lua_false, expect_lua_false, sizeof(expect_lua_false)) == 0)
        {
            for (const LuaOverride& o : lua_overrides)
            {
                total++;
                applied += patch::jump(o.rva, o.expect, game::base + (o.value ? rva_lua_true : rva_lua_false), o.what);
            }
        }
        else
            logger::write("saturn: the Lua boolean functions moved, %zu Lua overrides skipped", std::size(lua_overrides));
        total++;
        applied += patch::call(0xa5e95b5, 0x9b1d9d0, reinterpret_cast<void*>(&hosting_check), "a5e95b5 hosting check");

        total += 5;
        applied += game::hook(0x95c95f0, expect_platform_set, g_platform_set, &hooked_platform_set);
        applied += game::hook(rva_lookup, expect_lookup, g_lookup, &hooked_lookup);
        applied += game::hook(rva_dvar_register, expect_dvar_register, g_dvar_register, &hooked_dvar_register);
        applied += game::hook(rva_dvar_set, expect_dvar_set, g_dvar_set, &hooked_dvar_set);
        applied += game::hook(rva_init, expect_init, g_init, &hooked_init);
        logger::write("saturn: %d of %d patches applied", applied, total);

        game_console::install(); // here, not later: see game_console.h
    }

    // ---------- after the game's init ----------

    struct ForcedDvar
    {
        uint64_t hash;
        bool value;
        const char* name;
    };
    const ForcedDvar forced_dvars[] = {
        {0x720b7294857fe7afULL, false, "frontEndScenePreload"},
        {0x2c194523e26f4307ULL, false, "stream_http"},
        {0x09622d573e93f795ULL, false, "online_combatrecord_enabled"},
        {0x07156e1260ce80e4ULL, false, "enable_cod_account"},
        {h_xblive_privatematch, true, "xblive_privatematch"},
        {h_systemlink, true, "systemlink"},
        {0xf21edbd36421e41aULL, false, "dlog_enabled"},
        {0x318f6197ba31a549ULL, false, "blackboxUseBlackbox"},
        {0x50d5816c2310444fULL, false, "afterActionReport_Celebration_enable"},
        {0x9cf7929f0f6ca759ULL, false, "lui_showBuildAndServerText"},
        {0x70783b497d2a672bULL, false, "xp_dec_dc"},
        {0x8ba637c3651aa9fbULL, false, "8ba637c3651aa9fb"},
        // Not 81c587292adc9ec9 (CONDITIONS 142e9ee96cc2bc29: the COD HQ main menu goes straight on to the MP main
        // menu as it is created). Saturn doesn't set it, and with it the MP main menu opens before the frontend has
        // loaded and the game crashes once the private party is created (2026-10-26).
    };

    // Forced like the ones above, and kept that way: their reset and latched values are set too (so a reset to
    // default keeps them), and saturn::frame sets them again whenever something else changes them. A value the user
    // sets (console `name value`, set / seta, saved ones from vars.cfg: saturn::user_set) is kept instead.
    const ForcedDvar sticky_dvars[] = {
        // Registered off (0x4322194) and turned on by the online settings, so offline nobody could wall jump: the wall
        // jump step (0x78ff640, from 0x440113b) returns at once while it's off. The menus put it back to off on every
        // menu change (2026-10-31).
        {0x60e53c1534cc563cULL, true, "walljump_enabled"},
    };
    unsigned char* volatile g_sticky[std::size(sticky_dvars)] = {};
    volatile unsigned char g_sticky_value[std::size(sticky_dvars)] = {}; // the value kept: forced, or the user's
    int g_sticky_restores = 0;

    int cmd_argc()
    {
        const unsigned char* a = game::base + rva_cmd_args;
        const int nesting = *reinterpret_cast<const int*>(a);
        return *reinterpret_cast<const int*>(a + 0x44 + nesting * 4);
    }

    const char* cmd_argv(int i)
    {
        const unsigned char* a = game::base + rva_cmd_args;
        const int nesting = *reinterpret_cast<const int*>(a);
        if (i >= cmd_argc())
            return "";
        const char* const* v = *reinterpret_cast<const char* const* const*>(a + 0x68 + nesting * 8);
        return v[i] ? v[i] : "";
    }

    // Menu names hash as FNV-1a 64 of the lowercased name; "0x..." is taken as the hash itself.
    uint64_t menu_hash(const char* s)
    {
        if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X'))
            return _strtoui64(s + 2, nullptr, 16);
        uint64_t h = 0xCBF29CE484222325ULL;
        for (; *s; s++)
        {
            const unsigned char c = static_cast<unsigned char>(*s);
            h = (h ^ static_cast<uint64_t>(static_cast<signed char>(c >= 'A' && c <= 'Z' ? c + 0x20 : c))) *
                0x100000001B3ULL;
        }
        return h;
    }

    void cmd_quit()
    {
        ExitProcess(0);
    }

    void cmd_lui_open_menu()
    {
        if (cmd_argc() != 2)
        {
            logger::write("saturn: USAGE: %s <name>", cmd_argv(0));
            return;
        }
        patch::spoof<void>(game::base + rva_lui_open_menu, 0, menu_hash(cmd_argv(1)), 0, 0, 0);
    }

    // Saturn 84fd0: drops the 0x40 key catcher, shuts LUI down and starts it again, so the Lua is loaded afresh
    // (the game's own restart at 8da2140 does the same).
    void cmd_lui_reload()
    {
        *reinterpret_cast<uint32_t*>(game::base + rva_client_ui + 4) &= ~0x40u;
        patch::spoof<void>(game::base + rva_lui_shutdown);
        const char frontend = patch::spoof<char>(game::base + rva_frontend);
        patch::spoof<void>(game::base + rva_lui_init, static_cast<uint8_t>(frontend), 0);
    }

    // xpartygo / sv_systemlinkStartMatch
    void cmd_lobby_go()
    {
        void* lobby = patch::spoof<void*>(game::base + rva_lobby);
        patch::spoof<void>(game::base + rva_lobby_go, lobby, 0);
    }

    void cmd_map_restart()
    {
        patch::spoof<void>(game::base + rva_map_restart, 1, 0);
    }

    // Saturn 6f0c0: creates the game lobby and starts it, for a private match or system link game offline.
    void cmd_start_lobby()
    {
        if (!dvar_bool(h_xblive_privatematch) && !dvar_bool(h_systemlink))
        {
            logger::write("saturn: xblive_privatematch or systemlink must be set to true to start lobby!");
            return;
        }
        void* lobby = patch::spoof<void*>(game::base + rva_lobby);
        patch::spoof<void>(game::base + 0x2e7e0c0, 0);       // [ad873ec0]
        patch::spoof<void>(game::base + 0x33a5d10, lobby);   // [f4393da3]
        uint8_t params[16] = {};
        params[8] = 0x00, params[9] = 0x02, params[10] = 0;  // word 0x200, byte 0
        patch::spoof<void>(game::base + 0xa2126a0, lobby, params); // [5909002e]
        patch::spoof<void>(game::base + 0x33a5050);          // [d0150379]
        lobby = patch::spoof<void*>(game::base + rva_lobby);
        patch::spoof<void>(game::base + 0x338ec90, lobby, 0); // [d5b78b73]
        patch::spoof<void>(game::base + 0x33b5c20, lobby, 0, 0, 0x20, 0); // [cda370c2]
    }

    struct Command
    {
        const char* name;
        void (*fn)();
    };
    const Command commands[] = {
        {"quit", cmd_quit},
        {"luiOpenMenu", cmd_lui_open_menu},
        {"luiReload", cmd_lui_reload},
        {"imageReload", images::reload},     // ours, not Saturn's (images.h)
        {"imageLog", images::toggle_log},
        {"xpartygo", cmd_lobby_go},
        {"sv_systemlinkStartMatch", cmd_lobby_go},
        {"xstartlobby_patched", cmd_start_lobby},
        {"map_restart", cmd_map_restart},
        {"clear", game_console::clear_command}, // ours (game_console.h)
        {"assetPools", assets::pools},          // ours (assets.h)
        {"assetRefs", assets::refs},
        {"weaponHeld", assets::weapon_held},
        {"weaponDump", assets::weapon_dump},
        {"weaponJson", assets::weapon_json},
        {"weaponReload", assets::weapon_reload},
        {"weaponReloadWatch", assets::weapon_reload_watch},
        {"weaponPoke", assets::weapon_poke},
        {"give", assets::give},
        {"take", assets::take},
        {"weaponPrecache", assets::weapon_precache},
        {"modelRefs", assets::model_refs},
        {"modelSwap", assets::model_swap},
        {"modelSwapAt", assets::model_swap_at},
        {"whatIs", assets::what_is},
        {"weaponLocalizeScan", assets::weapon_localize_scan},
        {"weaponMapDump", assets::weapon_map_dump},
        {"animPkgDump", assets::anim_pkg_dump},
        {"timingTrace", assets::timing_trace},
        {"transitionDump", assets::transition_dump},
        {"transitionPoke", assets::transition_poke},
        {"tacSprint", assets::tac_sprint},
    };
    alignas(16) uint8_t g_cmd_storage[std::size(commands)][0x40];

    void after_init()
    {
        // Saturn a2a10
        *(game::base + 0x146f3a13) = 1;                                   // [f2124ae3]
        memset(game::base + 0x146f3840, 0, 0x14);                         // [c19d2404] - 8
        constexpr uint8_t expect_96fb170[] = {0x32, 0xC0, 0xC3};          // [d1de2aba] xor al, al; ret
        constexpr uint8_t write_96fb170[] = {0xB0, 0x01};                 // mov al, 1
        patch::bytes(0x96fb170, expect_96fb170, write_96fb170, "96fb170 -> true");

        int set = 0;
        for (const ForcedDvar& d : forced_dvars)
        {
            if (unsigned char* dvar = find_dvar(d.hash))
                dvar[0x28] = d.value;
            else
                patch::spoof(game::base + rva_dvar_register_bool, d.hash, d.value, 0, 0);
            set++;
        }
        for (size_t i = 0; i < std::size(sticky_dvars); i++)
        {
            const ForcedDvar& d = sticky_dvars[i];
            unsigned char* dvar = find_dvar(d.hash);
            if (!dvar)
            {
                patch::spoof(game::base + rva_dvar_register_bool, d.hash, d.value, 0, 0);
                dvar = find_dvar(d.hash);
            }
            if (!dvar)
            {
                logger::write("saturn: %s not found, not kept on", d.name);
                continue;
            }
            dvar[0x28] = dvar[0x38] = dvar[0x48] = d.value; // current, latched, reset
            g_sticky_value[i] = d.value;
            g_sticky[i] = dvar;
            set++;
        }

        for (size_t i = 0; i < std::size(commands); i++)
            patch::spoof<void>(game::base + rva_cmd_add, commands[i].name, commands[i].fn, g_cmd_storage[i]);
        logger::write("saturn: %d dvars forced, %zu commands added", set, std::size(commands));

        pmove::register_dvars(); // pm_nobarriers, pm_oldmechanics (pmove.h); before cfg sets the saved dvars
        cfg::install(); // ours (cfg.h): on the main thread, once the game's commands exist
    }

    // ---------- trigger ----------

    using set_filter_t = LPTOP_LEVEL_EXCEPTION_FILTER(WINAPI*)(LPTOP_LEVEL_EXCEPTION_FILTER);
    set_filter_t g_set_filter = nullptr;
    volatile LONG g_unpacked = 0;

    ULONGLONG g_start_ms = 0;
    volatile LONG g_filter_calls = 0;

    // ---------- crash logging ----------
    // The game's own crash handler leaves no dump on the hard crashes, so a crash is logged to proxy.log first: the
    // exception, where (module + offset), the registers and the return addresses into the game or the proxy found on
    // the stack, from the unhandled filter (the game's is wrapped). Not first-chance faults: the game raises and
    // handles plenty of its own (its anti-tamper), so they say nothing about a crash.

    LPTOP_LEVEL_EXCEPTION_FILTER g_game_filter = nullptr;

    void describe(const void* p, char* out, size_t n)
    {
        HMODULE m = nullptr;
        char name[MAX_PATH];
        if (p && GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                                    static_cast<const char*>(p), &m) &&
            GetModuleFileNameA(m, name, MAX_PATH))
        {
            const char* file = strrchr(name, '\\');
            sprintf_s(out, n, "%s+%llx", file ? file + 1 : name,
                      static_cast<unsigned long long>(static_cast<const char*>(p) - reinterpret_cast<const char*>(m)));
        }
        else
            sprintf_s(out, n, "%p", p);
    }

    void log_exception(const char* where, EXCEPTION_POINTERS* ep)
    {
        const EXCEPTION_RECORD* er = ep->ExceptionRecord;
        const CONTEXT* c = ep->ContextRecord;
        char at[160];
        describe(er->ExceptionAddress, at, sizeof(at));
        logger::write("crash (%s): exception %08lx at %s, thread %lu%s", where, er->ExceptionCode, at,
                      GetCurrentThreadId(),
                      er->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && er->NumberParameters >= 2
                          ? (er->ExceptionInformation[0] == 1 ? " (write)" : er->ExceptionInformation[0] == 8 ? " (execute)" : " (read)")
                          : "");
        if (er->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && er->NumberParameters >= 2)
            logger::write("crash:   address %llx", static_cast<unsigned long long>(er->ExceptionInformation[1]));
        logger::write("crash:   rax %llx rbx %llx rcx %llx rdx %llx rsi %llx rdi %llx", c->Rax, c->Rbx, c->Rcx, c->Rdx,
                      c->Rsi, c->Rdi);
        logger::write("crash:   r8 %llx r9 %llx r10 %llx r11 %llx r12 %llx r13 %llx r14 %llx r15 %llx", c->R8, c->R9,
                      c->R10, c->R11, c->R12, c->R13, c->R14, c->R15);
        logger::write("crash:   rsp %llx rbp %llx", c->Rsp, c->Rbp);

        // Return addresses on the stack that point into the game or the proxy.
        HMODULE self = nullptr;
        GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<const char*>(&log_exception), &self);
        const auto* sp = reinterpret_cast<const uintptr_t*>(c->Rsp);
        int found = 0;
        for (int i = 0; i < 512 && found < 16; i++)
        {
            uintptr_t v;
            __try
            {
                v = sp[i];
            }
            __except (EXCEPTION_EXECUTE_HANDLER)
            {
                break;
            }
            const auto* p = reinterpret_cast<const unsigned char*>(v);
            const bool game_code = p >= game::base + 0x1000 && p < game::base + 0x20000000;
            HMODULE m = nullptr;
            const bool proxy_code =
                GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                                   reinterpret_cast<const char*>(p), &m) &&
                m == self;
            if (!game_code && !proxy_code)
                continue;
            char d[160];
            describe(p, d, sizeof(d));
            logger::write("crash:   stack +%x %s", i * 8, d);
            found++;
        }
    }

    LONG WINAPI crash_filter(EXCEPTION_POINTERS* ep)
    {
        log_exception("unhandled", ep);
        return g_game_filter ? g_game_filter(ep) : EXCEPTION_CONTINUE_SEARCH;
    }


    LPTOP_LEVEL_EXCEPTION_FILTER WINAPI hooked_set_filter(LPTOP_LEVEL_EXCEPTION_FILTER filter)
    {
        // Diagnostic: who calls it and when, against the moment the patches go in (Saturn patches on the first call).
        const LONG n = InterlockedIncrement(&g_filter_calls);
        const bool code = memcmp(game::base + rva_init, expect_init, sizeof(expect_init)) == 0;
        if (n <= 8)
        {
            const void* ret = _ReturnAddress();
            HMODULE m = nullptr;
            char name[MAX_PATH] = "?";
            if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                                   static_cast<const char*>(ret), &m))
                GetModuleFileNameA(m, name, MAX_PATH);
            const char* base = strrchr(name, '\\');
            logger::write("saturn: SetUnhandledExceptionFilter call %ld at %llu ms from %s+%llx, game code %s", n,
                          GetTickCount64() - g_start_ms, base ? base + 1 : name,
                          static_cast<unsigned long long>(static_cast<const char*>(ret) - reinterpret_cast<const char*>(m)),
                          code ? "unpacked" : "not there yet");
        }

        // Other modules can call it before the game's code is there.
        if (!g_unpacked && code && !InterlockedExchange(&g_unpacked, 1))
        {
            logger::write("saturn: game code unpacked, applying patches");
            after_unpack();
        }

        // The game's filter runs after crash_filter has logged the crash.
        const LPTOP_LEVEL_EXCEPTION_FILTER previous_game = g_game_filter;
        g_game_filter = filter;
        const LPTOP_LEVEL_EXCEPTION_FILTER previous = g_set_filter(filter ? &crash_filter : nullptr);
        return previous == &crash_filter ? previous_game : previous;
    }

    // Saturn's DLL is XINPUT9_1_0.dll in the game's directory (the system one is in System32).
    bool saturn_loaded()
    {
        HMODULE m = GetModuleHandleW(L"XINPUT9_1_0.dll");
        char path[MAX_PATH];
        if (!m || !GetModuleFileNameA(m, path, MAX_PATH))
            return false;
        const size_t n = strlen(game::dir);
        return _strnicmp(path, game::dir, n) == 0 && path[n] == '\\';
    }
}

void saturn::start()
{
    if (saturn_loaded())
    {
        logger::write("saturn: XINPUT9_1_0.dll (Saturn) is loaded, its patches are left to it");
        return;
    }
    HMODULE kernel32 = GetModuleHandleW(L"kernel32.dll");
    g_set_filter = reinterpret_cast<set_filter_t>(GetProcAddress(kernel32, "SetUnhandledExceptionFilter"));
    if (!g_set_filter)
        return;
    AcquireSRWLockExclusive(&game::hook_lock);
    DetourTransactionBegin();
    DetourUpdateThread(GetCurrentThread());
    DetourAttach(reinterpret_cast<PVOID*>(&g_set_filter), reinterpret_cast<PVOID>(&hooked_set_filter));
    const LONG err = DetourTransactionCommit();
    ReleaseSRWLockExclusive(&game::hook_lock);
    g_start_ms = GetTickCount64();
    logger::write(err == NO_ERROR ? "saturn: waiting for the game's code"
                                  : "saturn: SetUnhandledExceptionFilter hook failed");
}

void saturn::frame()
{
    for (size_t i = 0; i < std::size(sticky_dvars); i++)
    {
        unsigned char* dvar = g_sticky[i];
        const unsigned char value = g_sticky_value[i];
        const unsigned char was = dvar ? dvar[0x28] : value;
        if (was == value)
            continue;
        dvar[0x28] = value;
        dvar[0x38] = dvar[0x48] = value;
        if (++g_sticky_restores <= 20)
            logger::write("saturn: %s was changed to %u, set back to %u (%d)", sticky_dvars[i].name, was, value,
                          g_sticky_restores);
    }
}

void saturn::user_set(const void* dvar)
{
    for (size_t i = 0; i < std::size(sticky_dvars); i++)
    {
        unsigned char* d = g_sticky[i];
        if (!d || d != dvar)
            continue;
        const unsigned char value = d[0x28];
        d[0x38] = d[0x48] = value;
        if (g_sticky_value[i] != value)
            logger::write("saturn: %s kept at %u from now on (set by you)", sticky_dvars[i].name, value);
        g_sticky_value[i] = value;
    }
}
