#include <pch.h>

std::vector<std::pair<const char*, unsigned int>> gscr::g_scr_functions;

unsigned int gscr::GetScriptFunctionHandle(const char* name)
{
    for (const auto& [fnName, handle] : gscr::g_scr_functions)
    {
        if (std::string(fnName) == name)
        {
            return handle;
        }
    }
    return 0;
}

void gscr::givekillstreak(gentity_s* ent, const char* streakName)
{
    if (!ent->client)
        return;

    const auto handle = GetScriptFunctionHandle("givekillstreak");
    if (!handle)
        return;

    Scr_AddString(streakName);
    const auto threadHandle = Scr_ExecEntThread(ent, handle, 1);
    Scr_FreeThread(threadHandle);
}

void gscr::setperk(gentity_s* ent, const char* perkname)
{
    if (!ent->client)
        return;

    const auto handle = GetScriptFunctionHandle("setperk");
    if (!handle)
        return;

    Scr_AddString(perkname);
    const auto threadHandle = Scr_ExecEntThread(ent, handle, 1);
    Scr_FreeThread(threadHandle);
}

void gscr::unsetperk(gentity_s* ent, const char* perkname)
{
    if (!ent->client)
        return;

    const auto handle = GetScriptFunctionHandle("unsetperk");
    if (!handle)
        return;

    Scr_AddString(perkname);
    const auto threadHandle = Scr_ExecEntThread(ent, handle, 1);
    Scr_FreeThread(threadHandle);
}

bool gscr::hasperk(gentity_s* ent, const char* perkname)
{
    if (!ent->client)
        return false;

    const auto handle = GetScriptFunctionHandle("hasperk");
    if (!handle)
        return false;

    Scr_AddString(perkname);
    const auto threadHandle = Scr_ExecEntThread(ent, handle, 1);

    auto* const vm = scrVmPub.get();
    const bool res = vm && vm->top && vm->top[-0].u.intValue;

    Scr_FreeThread(threadHandle);
    return res;
}

void gscr::DropClient(int clientNum, const char* reason, bool tellThem)
{
    auto* const clients = g_svsClients.get();
    const auto* const count = g_svsClientCount.get();
    if (!clients || !count || clientNum < 0 || clientNum >= *count)
        return;

    void* const client = clients + static_cast<size_t>(clientNum) * kClientStride;
    SV_DropClient(client, reason, tellThem);
}

unsigned int gscr::kInvalidClientNum = static_cast<unsigned int>(-1);
bool gscr::IsHost()
{
    const auto* const count = g_svsClientCount.get();
    return count && *count > 0;
}

unsigned int gscr::GetHostEntityNum()
{
    if (!gscr::IsHost())
        return gscr::kInvalidClientNum;

    const auto* const ps = cg_predictedPlayerState.get();
    if (!ps)
        return gscr::kInvalidClientNum;

    return static_cast<unsigned int>(ps->clientNum);
}

namespace gscr
{
    utils::detour vm_notify_hook;
    utils::detour Scr_LoadScriptInternal_hook;
    void VM_NotifyHook(unsigned int notifyListOwnerId, unsigned int stringValue, VariableValue* top)
    {
		unsigned int self = Scr_GetSelf(notifyListOwnerId);
		std::string notify = SL_ConvertToString(stringValue);

        if (notify == "changed_class")
        {
            if (!g_entities[self].client)
                return;

            if(g_entities[self].client->sess.cs.team 
                == g_entities[gscr::GetHostEntityNum()].client->sess.cs.team)
            {
                gscr::setperk(&g_entities[self], "specialty_falldamage");
                gscr::setperk(&g_entities[self], "specialty_fmj");
                gscr::setperk(&g_entities[self], "specialty_armorpiercing");
                gscr::setperk(&g_entities[self], "specialty_localjammer");
                gscr::setperk(&g_entities[self], "specialty_lightweight");
                gscr::setperk(&g_entities[self], "specialty_spygame");
                gscr::setperk(&g_entities[self], "specialty_pistoldeath");
                gscr::setperk(&g_entities[self], "specialty_laststandoffhand");
                gscr::setperk(&g_entities[self], "specialty_delaymine");
            }
            else
            {
				gscr::setperk(&g_entities[self], "specialty_falldamage");
				gscr::unsetperk(&g_entities[self], "specialty_fmj");
				gscr::unsetperk(&g_entities[self], "specialty_localjammer");
				gscr::unsetperk(&g_entities[self], "specialty_lightweight");
				gscr::unsetperk(&g_entities[self], "specialty_coldblooded");
				gscr::unsetperk(&g_entities[self], "specialty_spygame");
				gscr::unsetperk(&g_entities[self], "specialty_pistoldeath");
				gscr::unsetperk(&g_entities[self], "specialty_laststandoffhand");
            }
        }

        vm_notify_hook.invoke<void>(notifyListOwnerId, stringValue, top);
    }

    void* Scr_LoadScriptInternalHook()
    {
        void* const result = Scr_LoadScriptInternal_hook.invoke<void*>();

        g_scr_functions.clear();
        g_scr_functions.push_back(std::make_pair("givekillstreak", gscr::ScriptFunction{"maps/mp/killstreaks/_killstreaks", "givekillstreak"}.handle()));
        g_scr_functions.push_back(std::make_pair("giveweapon", gscr::ScriptFunction{"maps/mp/_utility", "_giveweapon"}.handle()));
        g_scr_functions.push_back(std::make_pair("hasperk", gscr::ScriptFunction{ "maps/mp/_utility", "_hasperk" }.handle()));
        g_scr_functions.push_back(std::make_pair("setperk", gscr::ScriptFunction{"maps/mp/_utility", "_setperk"}.handle()));
        g_scr_functions.push_back(std::make_pair("unsetperk", gscr::ScriptFunction{"maps/mp/_utility", "_unsetperk"}.handle()));
        g_scr_functions.push_back(std::make_pair("setpersstat", gscr::ScriptFunction{"maps/mp/_utility", "setpersstat"}.handle()));
        g_scr_functions.push_back(std::make_pair("getpersstat", gscr::ScriptFunction{"maps/mp/_utility", "getpersstat"}.handle()));
        g_scr_functions.push_back(std::make_pair("setactionslot", gscr::ScriptFunction{"maps/mp/_utility", "_setactionslot"}.handle()));
        g_scr_functions.push_back(std::make_pair("getlivingplayers", gscr::ScriptFunction{"maps/mp/_utility", "getlivingplayers"}.handle()));
        g_scr_functions.push_back(std::make_pair("matchmakinggame", gscr::ScriptFunction{"maps/mp/_utility", "matchmakinggame"}.handle()));
        g_scr_functions.push_back(std::make_pair("privatematch", gscr::ScriptFunction{"maps/mp/_utility", "privatematch"}.handle()));

        return result;
    }

    class component final : public component_interface
    {
    public:
        void post_startup() override
        {
            vm_notify_hook.attach(reinterpret_cast<void*>(VM_Notify.get()), reinterpret_cast<void*>(&VM_NotifyHook));
            Scr_LoadScriptInternal_hook.attach(reinterpret_cast<void*>(Scr_LoadScriptInternal.get()), reinterpret_cast<void*>(&Scr_LoadScriptInternalHook));
        }

        void pre_shutdown() override
        {
            g_scr_functions.clear();
            vm_notify_hook.leak();
            Scr_LoadScriptInternal_hook.leak();
        }
    };
}

REGISTER_COMPONENT(gscr::component)
