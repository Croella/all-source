#include <pch.h>

namespace gscr
{
    struct ScriptFunction
    {
        const char* file;
        const char* name;

        unsigned int handle() const
        {
            return Scr_GetFunctionHandle(file, name);
        }
    };


    extern unsigned int kInvalidClientNum;
    extern bool IsHost();
    extern unsigned int GetHostEntityNum();


    extern std::vector<std::pair<const char*, unsigned int>> g_scr_functions;

    extern unsigned int GetScriptFunctionHandle(const char* name);
    extern void givekillstreak(gentity_s* ent, const char* streakName);
	extern void setperk(gentity_s* ent, const char* perkname);
	extern void unsetperk(gentity_s* ent, const char* perkname);
	extern bool hasperk(gentity_s* ent, const char* perkname);
    // Drops (kicks) a connected client by slot number, straight through the
    // server's own SV_DropClient with a real client_s* -- same svs.clients[]
    // array/stride as steamauth::GetRealSteamId. No-ops if clientNum is out
    // of range. `reason` is shown to the dropped client; `tellThem` controls
    // whether other clients are notified of the drop.
    extern void DropClient(int clientNum, const char* reason, bool tellThem);
}
