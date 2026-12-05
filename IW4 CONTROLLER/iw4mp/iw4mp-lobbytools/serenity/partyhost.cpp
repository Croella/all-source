#include <pch.h>

namespace partyhost
{
    utils::detour PartyHost_Frame_hook;

	void party_host_frame(PartyData* party, int localControllerIndex, int localClientNum)
	{
        if (Dvar_FindVar("force_host")->current.enabled)
        {
            party->session->dyn.publicSlots = Dvar_FindVar("party_maxplayers")->current.integer;
            Dvar_FindVar("party_connectTimeout")->current.integer = 0;
            Dvar_FindVar("party_matchedPlayerCount")->current.integer = Dvar_FindVar("party_maxplayers")->current.integer;
            Dvar_FindVar("party_searchPauseTime")->current.integer = 0x7FFFFFFF;
            Dvar_FindVar("party_maxTeamDiff")->current.integer = 18;
        }
        else
        {
			Dvar_FindVar("party_connectTimeout")->current.integer = 1000;
			Dvar_FindVar("party_matchedPlayerCount")->current.integer = 4;
			Dvar_FindVar("party_searchPauseTime")->current.integer = 2000;
			Dvar_FindVar("party_maxTeamDiff")->current.integer = 1;
        }

        PartyHost_Frame_hook.invoke<void>(party, localControllerIndex, localClientNum);
	}

    class component final : public component_interface
    {
    public:
        void post_startup() override
        {
            
            PartyHost_Frame_hook.attach(reinterpret_cast<void*>(PartyHost_Frame.get()), reinterpret_cast<void*>(&party_host_frame));
        }

        void pre_shutdown() override
        {
            PartyHost_Frame_hook.leak();
        }
    };
}

REGISTER_COMPONENT(partyhost::component)
