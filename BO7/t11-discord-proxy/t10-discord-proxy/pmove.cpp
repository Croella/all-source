#include "pch.h"
#include "pmove.h"
#include "dvar_names.h"
#include "game.h"
#include "patch.h"

#include <cstdint>
#include <intrin.h>

namespace
{
    // PmoveSingle(pm). Found from Pmove (0x442d500), whose step loop is
    //   msec = min(finalTime - ps->commandTime, 66); pm->cmd.serverTime = ps->commandTime + msec; PmoveSingle(pm);
    //   pm->oldcmd = pm->cmd;
    // Pmove has 9 callers (server think, client prediction, ...).
    constexpr uintptr_t rva_pmove_single = 0x442d6e0;
    constexpr uint8_t expect_pmove_single[] = {0x4C, 0x8B, 0xDC, 0x55, 0x53, 0x57, 0x49, 0x8D, 0xAB, 0x28, 0xFC, 0xFF, 0xFF};

    // pmove_t, from Pmove and the start of PmoveSingle (static):
    //   +0x08 playerState* ps     (ps+0 commandTime, ps+0x2c flags; velocity at +0x64 as getvelocity reads it
    //                              from the entity's client)
    //   +0x10 usercmd cmd          (cmd.serverTime at pm+0x3c)
    //   +0x2e0 usercmd oldcmd      (copied from cmd after each step, 0x2d0 bytes)
    //   +0x5b0 int tracemask       (the PM trace wrapper 0x4586ec0 gets it as its contents mask, bit 14 cleared, e.g.
    //                              at 0x41c6a6d; its pass entity is ps+0x3f0)
    //   +0x5b4 int numtouch        (zeroed by Pmove before stepping)
    struct pmove_t;
    constexpr size_t pm_ps = 0x08, pm_cmd_server_time = 0x3c, pm_tracemask = 0x5b0, pm_numtouch = 0x5b4;
    constexpr size_t ps_command_time = 0x00, ps_velocity = 0x64;

    // Pmove(pm) -> bool. Its server callers (0x762b5e0, 0x762d180, 0x771eff0 use the entity array) set tracemask
    // 0x14010 (0x10010 in one mode) on a stack pmove_t; hooked only to log which callers reach PmoveSingle.
    constexpr uintptr_t rva_pmove = 0x442d500;
    constexpr uint8_t expect_pmove[] = {0x40, 0x53, 0x55, 0x41, 0x57, 0x48, 0x81, 0xEC, 0x80, 0x00, 0x00, 0x00};
    constexpr size_t ps_client_num = 0x3f0;

    using pmove_single_t = void (*)(pmove_t*);
    pmove_single_t g_pmove_single = nullptr;
    using pmove_t_fn = bool (*)(pmove_t*);
    pmove_t_fn g_pmove = nullptr;

    template <typename T>
    T& at(void* p, size_t offset)
    {
        return *reinterpret_cast<T*>(static_cast<char*>(p) + offset);
    }

    // Our dvars (bool, current value at +0x28), registered by register_dvars; off until then.
    constexpr uintptr_t rva_dvar_find = 0xa90f840;          // (name hash) -> dvar
    constexpr uintptr_t rva_dvar_register_bool = 0xa9109e0; // (hash, value, flags, desc)
    unsigned char* g_nobarriers = nullptr;
    unsigned char* g_oldmechanics = nullptr;

    bool enabled(const unsigned char* dvar)
    {
        return dvar && dvar[0x28];
    }

    // pm_nobarriers: movement traces leave out contents 0x10000 (the barriers) and take 0x400.
    void hooked_pmove_single(pmove_t* pm)
    {
        if (enabled(g_nobarriers))
        {
            int& tracemask = at<int>(pm, pm_tracemask);
            tracemask &= ~0x10000;
            tracemask |= 0x400;
        }

        g_pmove_single(pm);
    }

    // PM_Weapon(pm, pml), 0x45e57d0: the weapon step, called last by each movement type's step (0x43ffc00,
    // 0x44006b0, 0x4400c57, 0x4400f54) with the pml. It reads pml->msec (+0x34), runs each hand's state update
    // (0x45dc1b0 (pm, msec)) and is the only way to the weapon change start (0x795f0e0: weaponState 0xa, drop anim
    // 0x10, or 0xa2 / 0x90 when the hand isn't ready).
    constexpr uintptr_t rva_pm_weapon = 0x45e57d0;
    constexpr uint8_t expect_pm_weapon[] = {0x40, 0x55, 0x56, 0x57, 0x41, 0x54, 0x41, 0x56, 0x41, 0x57,
                                            0x48, 0x8D, 0xAC, 0x24, 0x58, 0xFE, 0xFF, 0xFF};
    using pm_weapon_t = void (*)(pmove_t*, void*);
    pm_weapon_t g_pm_weapon = nullptr;

    // playerState: pm_flags +0x1c (0x01000000 sprinting: issprinting), per-hand weapon state +0x560 (0x138 each:
    // weapAnim +0x30, weaponState +0x54).
    constexpr size_t ps_pm_flags = 0x1c, ps_weap_state = 0x560, weap_state_size = 0x138;
    constexpr size_t ws_weap_anim = 0x30, ws_weapon_state = 0x54;
    constexpr uint32_t pmf_sprinting = 0x01000000;

    // The states isdroppingweapon (0x73a4190) tests: 0xa-0x11, 0x15-0x19, 0x43, 0x44, 0x4b, 0x6e.
    bool is_dropping(int state)
    {
        const unsigned s = static_cast<unsigned>(state - 0xa);
        return (s <= 0x3a && (0x60000000000f8ffull >> s) & 1) || state == 0x4b || state == 0x6e;
    }

    // pm_oldmechanics: a weapon switch started while sprinting keeps the weapon animations it had (IW's
    // PM_Weapon_Hook: the drop animation doesn't replace them).
    void hooked_pm_weapon(pmove_t* pm, void* pml)
    {
        char* ps = at<char*>(pm, pm_ps);
        if (!enabled(g_oldmechanics) || !ps)
        {
            g_pm_weapon(pm, pml);
            return;
        }

        const int anims[2] = {at<int>(ps, ps_weap_state + ws_weap_anim),
                              at<int>(ps, ps_weap_state + weap_state_size + ws_weap_anim)};

        g_pm_weapon(pm, pml);

        if (is_dropping(at<int>(ps, ps_weap_state + ws_weapon_state)) && at<uint32_t>(ps, ps_pm_flags) & pmf_sprinting)
        {
            at<int>(ps, ps_weap_state + ws_weap_anim) = anims[0];
            at<int>(ps, ps_weap_state + weap_state_size + ws_weap_anim) = anims[1];
        }
    }

    // pm+0x740: the weapon map; the weapon code reads a playerState's current weapon (word at ps+0xbe8) as the
    // 64-byte entry [[pm+0x740]+8] + index * 64 (0x795f0e0). Kept from the last Pmove for assets::weapon_held.
    constexpr size_t pm_weapon_map = 0x740;
    void* volatile g_weapon_map = nullptr;

    // Logs each distinct caller once (rva of the return address), with the tracemask it set and the client number.
    bool hooked_pmove(pmove_t* pm)
    {
        g_weapon_map = at<void*>(pm, pm_weapon_map);
        static uintptr_t seen[16];
        static int n_seen = 0;
        const uintptr_t caller = reinterpret_cast<uintptr_t>(_ReturnAddress()) - reinterpret_cast<uintptr_t>(game::base);
        bool known = false;
        for (int i = 0; i < n_seen; i++)
            known |= seen[i] == caller;
        if (!known && n_seen < 16)
        {
            seen[n_seen++] = caller;
            char* ps = at<char*>(pm, pm_ps);
            logger::write("pmove: Pmove called from %llx, tracemask %x, client %d", static_cast<unsigned long long>(caller),
                          at<int>(pm, pm_tracemask), at<int>(ps, ps_client_num));
        }
        return g_pmove(pm);
    }

    // Player collision. The PM trace wrapper (0x4586ec0, 10 args, 63 callers, all movement code) takes the path
    // chosen by the const byte 0xb4e5a3c (1): it copies the trace context (pm+0x748) into a query, sets the query's
    // pass entity (+0x10) to its 7th argument (ps+0x3f0, the client number) and calls the trace 0x4587190, dropping
    // the mask argument. 0x4587190 (31 callers, not only movement) rebuilds an ignore list of entity numbers in the
    // query's state ([query+0x30]: count +0x488, int* +0x490, at most 0x8a) from the pass entity and two per-client
    // lists, then traces from 0x458731e. The stub hooked there adds every other player while a PM trace is running.
    constexpr uintptr_t rva_pm_trace = 0x4586ec0;
    constexpr uint8_t expect_pm_trace[] = {0x40, 0x53, 0x56, 0x57, 0x48, 0x81, 0xEC, 0xB0, 0x00, 0x00, 0x00};
    constexpr uintptr_t rva_ignore_built = 0x458731e;
    // mov rax, [rbx+0x30]; cmp byte ptr [rax+0x4a1], 0 (only jumped to at its start)
    constexpr uint8_t expect_ignore_built[] = {0x48, 0x8B, 0x43, 0x30, 0x80, 0xB8, 0xA1, 0x04, 0x00, 0x00, 0x00};
    constexpr size_t query_pass_entity = 0x10, query_state = 0x30;
    constexpr size_t state_ignore_count = 0x488, state_ignore_list = 0x490;
    constexpr int ignore_max = 0x8a;

    // g_entities: pointer to the entity array, 0x7c8 bytes each; players have a client pointer at +0x170.
    constexpr uintptr_t rva_entities = 0xfa767f8;
    constexpr size_t entity_size = 0x7c8, entity_client = 0x170;
    constexpr int max_player_entities = 200;

    using pm_trace_t = uint64_t (*)(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t,
                                    uint64_t, uint64_t);
    pm_trace_t g_pm_trace = nullptr;
    thread_local int t_in_pm_trace = 0;

    uint64_t hooked_pm_trace(uint64_t a1, uint64_t a2, uint64_t a3, uint64_t a4, uint64_t a5, uint64_t a6, uint64_t a7,
                             uint64_t a8, uint64_t a9, uint64_t a10)
    {
        t_in_pm_trace++;
        const uint64_t r = g_pm_trace(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10);
        t_in_pm_trace--;
        return r;
    }
}

extern "C" void pmove_ignore_stub();
extern "C" void (*pmove_ignore_resume)() = nullptr;

extern "C" void pmove_ignore_players(char* query)
{
    if (!t_in_pm_trace)
        return;
    char* entities = *reinterpret_cast<char**>(game::base + rva_entities);
    char* state = *reinterpret_cast<char**>(query + query_state);
    if (!entities || !state)
        return;
    int& count = at<int>(state, state_ignore_count);
    int* list = at<int*>(state, state_ignore_list);
    const int self = at<int>(query, query_pass_entity);
    for (int i = 0; i < max_player_entities && count < ignore_max; i++)
        if (i != self && at<void*>(entities + i * entity_size, entity_client))
            list[count++] = i;
}

void pmove::install()
{
    if (game::hook(rva_pmove_single, expect_pmove_single, g_pmove_single, &hooked_pmove_single))
        logger::write("pmove: hooked PmoveSingle");
    if (game::hook(rva_pm_weapon, expect_pm_weapon, g_pm_weapon, &hooked_pm_weapon))
        logger::write("pmove: hooked PM_Weapon");
    game::hook(rva_pmove, expect_pmove, g_pmove, &hooked_pmove);
    if (game::hook(rva_pm_trace, expect_pm_trace, g_pm_trace, &hooked_pm_trace) &&
        game::hook(rva_ignore_built, expect_ignore_built, pmove_ignore_resume, &pmove_ignore_stub))
        logger::write("pmove: players added to movement trace ignore lists");
}

void* pmove::weapon_map()
{
    return g_weapon_map;
}

void pmove::register_dvars()
{
    const auto register_bool = [](const char* name) {
        const uint64_t hash = dvar_names::hash(name);
        patch::spoof(game::base + rva_dvar_register_bool, hash, 0, 0, 0);
        unsigned char* dvar = patch::spoof<unsigned char*>(game::base + rva_dvar_find, hash);
        logger::write("pmove: %s %s", name, dvar ? "registered (0)" : "not registered");
        return dvar;
    };
    g_nobarriers = register_bool("pm_nobarriers");
    g_oldmechanics = register_bool("pm_oldmechanics");
}
