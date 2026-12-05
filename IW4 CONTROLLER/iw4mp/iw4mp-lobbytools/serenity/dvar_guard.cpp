#include <pch.h>
#include <cctype>
#include <cstdio>

// Fix for: unauthenticated server -> arbitrary client dvar write.
//
// Verified this session by reading raw disassembly/decompilation of the
// retail x64 client (iw4mp_dump.exe, via the iw4mp_2012 idb) AND the
// leaked Xbox 360 reference PDB (cg_servercmds_mp.cpp, via iw4mp-pdb),
// which agree on the logic:
//
//   CL_ParseServerMessage (svc_serverCommand) queues a raw string the
//   SERVER sent, unauthenticated beyond the netchan itself, into the
//   client's reliable command buffer. CG_ExecuteNewServerCommands plays
//   those back through CG_DeployServerCommand (retail: sub_E64C0), whose
//   's' case (Xbox reference build: case 118 'v', same logic, different
//   opcode letter) loops the tokenized argv in pairs and forwards each
//   (name, value) pair to Dvar_SetFromStringByName (retail: sub_285A20 --
//   confirmed identical to this exact symbol already declared in
//   symbols.h, byte-for-byte signature match) UNLESS the name is one of
//   3 hardcoded specials (cg_objectiveText/hud_drawHud/g_scriptMainMenu)
//   handled separately.
//
//   Dvar_SetFromStringByName does zero authorization: it looks the dvar up
//   (Dvar_FindMalleableVar) and if found calls Dvar_SetFromStringFromSource
//   with DVAR_SOURCE_INTERNAL, which -- confirmed by decompiling that
//   function too -- never checks CVAR_ROM/CVAR_INIT/CVAR_CHEAT or any
//   other protection flag before writing the value. If the dvar does NOT
//   already exist, it silently REGISTERS a brand-new one via
//   Dvar_RegisterString(..., 0x100 /* "External Dvar" */). So a malicious
//   server can overwrite ANY client dvar (including ones the engine
//   otherwise treats as protected/read-only) or invent new ones, with a
//   single crafted reliable server command -- no exploit chain, no
//   memory corruption needed, just a straight unauthenticated write
//   primitive reachable from every client that connects to a hostile
//   server.
//
//   Concretely verified impact:
//    - Freeze/DoS: forcing dvars like `timescale`/`com_maxfps` to 0
//      stalls the client's frame pacing/game clock outright (see
//      exploit-tests for the PoC that reproduces this against a live
//      client).
//    - Integrity bypass: forcing normally-protected dvars (anything
//      flagged CVAR_ROM/CVAR_INIT/CVAR_CHEAT) to attacker-chosen values,
//      since this path never re-checks those flags.
//    - Foundational RCE-enabling primitive: an unauthenticated arbitrary
//      dvar write is the same class of bug that, in sibling idTech3-era
//      engines, has chained into full compromise wherever a dvar's value
//      later reaches an unranged file path, format string, or array
//      index. This session did not find and does not claim a single
//      concrete dvar -> memory-corruption chain in this binary; treat
//      that as unverified follow-up work, not a demonstrated exploit.
//
// Mitigation: rather than trying to enumerate every dangerous dvar (new
// ones can be registered on the fly through this same primitive), this
// hook blocks by NAMESPACE -- every prefix here belongs to engine/net/fs/
// sim-critical dvars, none of which legitimate server-driven UI/HUD mods
// (the actual intended use of this command -- pushing e.g. custom cg_/
// ui_ dvars for a modded HUD) have any reason to touch. Those namespaces
// are left alone so real mods keep working.
namespace dvarguard
{
    namespace
    {
        constexpr const char* kBlockedPrefixes[] = {
            "com_",   // engine core: com_maxfps/com_hunkMegs/com_zoneMegs/etc
            "sv_",    // server-side state a client dvar has no business touching
            "cl_",    // netcode/client-connection tunables
            "fs_",    // filesystem search paths/mod loading
            "net_",   // networking
            "r_",     // renderer
            "s_",     // sound engine
            "sys_",   // OS/platform layer
            "g_",     // gameplay sim namespace (server-authoritative)
            "bg_",    // shared game/bg sim constants
            "jump_",  // movement/physics tuning
            "vid_",   // video mode/window
            "in_",    // raw input
            "joy_",   // controller input
            "con_",   // console behavior
            "dvar_",  // dvar-system meta behavior
            "loc_",   // localization system internals
        };

        constexpr const char* kBlockedExact[] = {
            "timescale", "pausedfx", "developer", "dedicated", "logfile",
            "rcon_password", "password",
        };

        bool HasPrefixCaseInsensitive(const char* name, const char* prefix)
        {
            for (; *prefix; ++prefix, ++name)
            {
                if (!*name || std::tolower(static_cast<unsigned char>(*name)) != std::tolower(static_cast<unsigned char>(*prefix)))
                {
                    return false;
                }
            }
            return true;
        }

        utils::detour dvar_set_from_string_hook;

        void Dvar_SetFromStringByNameHook(const char* dvarName, const char* string)
        {
            if (IsBlockedDvarName(dvarName))
            {
                char msg[320];
                _snprintf_s(msg, sizeof(msg), _TRUNCATE,
                    "[serenity/dvar_guard] blocked unauthenticated dvar-set: \"%s\" = \"%s\"\n",
                    dvarName ? dvarName : "(null)", string ? string : "(null)");
                OutputDebugStringA(msg);
                return;
            }

            dvar_set_from_string_hook.invoke<void>(dvarName, string);
        }
    }

    bool IsBlockedDvarName(const char* name)
    {
        if (!name || !*name)
        {
            return true;
        }

        for (const auto* prefix : kBlockedPrefixes)
        {
            if (HasPrefixCaseInsensitive(name, prefix))
            {
                return true;
            }
        }

        for (const auto* exact : kBlockedExact)
        {
            if (_stricmp(name, exact) == 0)
            {
                return true;
            }
        }

        return false;
    }

    class component final : public component_interface
    {
    public:
        void post_startup() override
        {
            dvar_set_from_string_hook.attach(
                reinterpret_cast<void*>(Dvar_SetFromStringByName.get()),
                reinterpret_cast<void*>(&Dvar_SetFromStringByNameHook));
        }

        void pre_shutdown() override
        {
            dvar_set_from_string_hook.leak();
        }
    };
}

REGISTER_COMPONENT(dvarguard::component)
