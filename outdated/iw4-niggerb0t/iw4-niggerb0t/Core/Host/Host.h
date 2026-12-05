//=====================================================================================

#pragma once

#include "../Engine/Engine.hpp"

//=====================================================================================

namespace iw4
{
	constexpr auto connect_nigger = "connect bot%d \"\\cg_predictItems\\1\\cl_anonymous\\0\\color\\4\\head\\default\\model\\multi\\snaps\\20\\rate\\5000\\name\\nigger%d\\protocol\\%d\\checksum\\%d\\statver\\%d %u\\qport\\%d\"";

	class host_c
	{
	public:

		std::int32_t forge_mode_num;
		std::float_t forge_mode_dist;

		void process();
		void host_auto_wall();
		void rapid_fire();
		void no_reload();
		void forge_mode();
		void teleport_mode();
		void mass_kill_mode();
		bool should_kill_index(std::int32_t index);
		void anti_leave();
		void teleport_player(std::int32_t clientnum, ImVec3 pos);
		void launch_player(std::int32_t clientnum, ImVec3 vel);
		void force_spawn(std::int32_t clientnum);
		void spawn_bots(std::int32_t count);
		void apply_lobby_settings();
		void force_host();
		void load_map();
		void force_kill(std::int32_t attacker, std::int32_t victim);
		void kill_client(std::int32_t clientnum);
		void blame_client(std::int32_t clientnum);
		void god_mode(std::int32_t clientnum, bool enable);
		void no_clip(std::int32_t clientnum, bool enable);
		void ufo_mode(std::int32_t clientnum, bool enable);
		void freeze(std::int32_t clientnum, bool enable);
		void infinite_ammo(std::int32_t clientnum, bool enable);
		void invisibility(std::int32_t clientnum, bool enable);
		void super_speed(std::int32_t clientnum, bool enable);
		void akimbo_weapons(std::int32_t clientnum, bool enable);
		void give_weapon(std::int32_t clientnum, std::string weaponname);
		void take_weapon(std::int32_t clientnum);
		void set_player_model(std::int32_t clientnum, std::string name);

	private:

		void menu_response(structures::gentity_s* entity, std::string arg1, std::string arg2)
		{
			functions::Scr_AddString(arg2);
			functions::Scr_AddString(arg1);
			functions::Scr_Notify(entity, functions::SL_GetString("menuresponse", 0), 2);
		}

		void select_team(structures::gentity_s* entity)
		{
			menu_response(entity, "team_marinesopfor", "autoassign");
		}

		void select_class(structures::gentity_s* entity)
		{
			menu_response(entity, "changeclass", "class1");
		}

		structures::gentity_s* add_test_client();
	};

	extern host_c host;
}

//=====================================================================================
