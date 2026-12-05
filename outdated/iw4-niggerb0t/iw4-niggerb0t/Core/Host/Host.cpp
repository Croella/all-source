//=====================================================================================

#include "../../StdAfx.hpp"

//=====================================================================================

namespace iw4
{
	host_c host;

	void host_c::process()
	{
		host_auto_wall();
		rapid_fire();
		no_reload();

		forge_mode();
		teleport_mode();
	}
	/*
	//=====================================================================================
	*/
	void host_c::host_auto_wall()
	{
		auto local_client_num = exploits.get_our_client_num();

		static auto enabled = false;
		if (configs.host_auto_wall.current.enabled && !enabled)
		{
			if (functions::are_we_host())
			{
				functions::PlayerCmd_SetPerk(local_client_num, 5);
			}
			else
			{
				exploits.host_auto_wall(true);
			}

			functions::Dvar_FindVar("perk_bulletPenetrationMultiplier")->current.value = 30.0f;
			functions::Dvar_FindVar("bullet_penetrationMinFxDist")->current.value = 1024.0f;

			enabled = true;
		}
		else if (!configs.host_auto_wall.current.enabled && enabled)
		{
			if (functions::are_we_host())
			{
				functions::PlayerCmd_UnsetPerk(local_client_num, 5);
			}
			else
			{
				exploits.host_auto_wall(false);
			}

			functions::Dvar_FindVar("perk_bulletPenetrationMultiplier")->current.value = functions::Dvar_FindVar("perk_bulletPenetrationMultiplier")->reset.value;
			functions::Dvar_FindVar("bullet_penetrationMinFxDist")->current.value = functions::Dvar_FindVar("bullet_penetrationMinFxDist")->reset.value;

			enabled = false;
		}
	}
	/*
	//=====================================================================================
	*/
	void host_c::rapid_fire()
	{
		auto local_client_num = exploits.get_our_client_num();

		static auto enabled = false;
		if (configs.rapid_fire.current.enabled && !enabled)
		{
			if (functions::are_we_host())
			{
				functions::PlayerCmd_SetPerk(local_client_num, 3);
			}
			else
			{
				exploits.rapid_fire(true);
			}

			functions::Dvar_FindVar("perk_weapRateMultiplier")->current.value = 0.1f;

			enabled = true;
		}
		else if (!configs.rapid_fire.current.enabled && enabled)
		{
			if (functions::are_we_host())
			{
				functions::PlayerCmd_UnsetPerk(local_client_num, 3);
			}
			else
			{
				exploits.rapid_fire(false);
			}

			functions::Dvar_FindVar("perk_weapRateMultiplier")->current.value = functions::Dvar_FindVar("perk_weapRateMultiplier")->reset.value;

			enabled = false;
		}
	}
	/*
	//=====================================================================================
	*/
	void host_c::no_reload()
	{
		auto local_client_num = exploits.get_our_client_num();

		static auto enabled = false;
		if (configs.no_reload.current.enabled && !enabled)
		{
			if (functions::are_we_host())
			{
				functions::PlayerCmd_SetPerk(local_client_num, 2);
			}
			else
			{
				exploits.no_reload(true);
			}

			functions::Dvar_FindVar("perk_weapReloadMultiplier")->current.value = 0.0f;

			enabled = true;
		}
		else if (!configs.no_reload.current.enabled && enabled)
		{
			if (functions::are_we_host())
			{
				functions::PlayerCmd_UnsetPerk(local_client_num, 2);
			}
			else
			{
				exploits.no_reload(false);
			}

			functions::Dvar_FindVar("perk_weapReloadMultiplier")->current.value = functions::Dvar_FindVar("perk_weapReloadMultiplier")->reset.value;

			enabled = false;
		}
	}
	/*
	//=====================================================================================
	*/
	void host_c::forge_mode()
	{
		if (configs.forge_mode.current.integer > configs_c::forge_mode_off)
		{
			if (functions::CL_IsLocalClientInGame())
			{
				if (!(forge_mode_num > -1 && aimbot.aim_state.is_zooming && target_list.entity_is_valid(forge_mode_num) && structures::get_centity(forge_mode_num)->nextState.entityType == structures::et_player))
				{
					forge_mode_num = -1;

					structures::trace_s trace;
					auto view_origin = functions::get_view_origin(), view_forward = mathematics.angle_to_forward(functions::get_view_origin(), functions::get_view_angles(), functions::get_bullet_range());

					functions::CG_LocationalTrace(&trace, &view_origin, &view_forward, exploits.get_our_client_num(), mask_bullet_trace);

					if (trace.traceHitType == structures::trace_hittype_entity)
					{
						forge_mode_num = functions::Trace_GetEntityHitId(&trace);
						forge_mode_dist = mathematics.calculate_distance(structures::get_centity(forge_mode_num)->pose.origin, functions::get_view_origin());
					}
				}

				if (forge_mode_num > -1 && aimbot.aim_state.is_zooming && target_list.entity_is_valid(forge_mode_num) && structures::get_centity(forge_mode_num)->nextState.entityType == structures::et_player)
				{
					if (functions::are_we_host())
					{
						teleport_player(forge_mode_num, mathematics.angle_to_forward(functions::get_view_origin(), functions::get_view_angles(), forge_mode_dist));
					}

					else
					{
						exploits.teleport_player(forge_mode_num, mathematics.angle_to_forward(functions::get_view_origin(), functions::get_view_angles(), forge_mode_dist));
					}

					if (configs.forge_mode.current.integer == configs_c::forge_mode_launch)
					{
						if (structures::get_players_kb()->get_button(14)->active)
						{
							if (functions::are_we_host())
							{
								launch_player(forge_mode_num, mathematics.angle_to_forward(functions::get_view_origin(), functions::get_view_angles(), 10000.0f) - functions::get_view_origin());
							}

							else
							{
								exploits.launch_player(forge_mode_num, mathematics.angle_to_forward(functions::get_view_origin(), functions::get_view_angles(), 10000.0f) - functions::get_view_origin());
							}

							forge_mode_num = -1;
							functions::CL_SetADS(false);
						}
					}
				}
			}
		}
	}
	/*
	//=====================================================================================
	*/
	void host_c::teleport_mode()
	{
		if (functions::CL_IsLocalClientInGame())
		{
			for (auto i{ 0 }; i < max_clients; i++)
			{
				if (target_list.entity_is_valid(i))
				{
					if (configs.teleport_mode.current.integer == configs_c::teleport_mode_overhead)
					{
						auto teleport_pos = structures::get_centity(exploits.get_our_client_num())->pose.origin;
						teleport_pos.z += 100.0f;

						if (functions::are_we_host())
						{
							teleport_player(i, teleport_pos);
						}
					}

					else if (configs.teleport_mode.current.integer == configs_c::teleport_mode_crosshair)
					{
						if (functions::are_we_host())
						{
							teleport_player(i, mathematics.angle_to_forward(functions::get_view_origin(), functions::get_view_angles(), 100.0f));
						}
					}
				}
			}
		}
	}
	/*
	//=====================================================================================
	*/
	void host_c::mass_kill_mode()
	{
		if (functions::CL_IsLocalClientInGame() && functions::are_we_host())
		{
			static auto client_num = 0;
			auto local_client_num = exploits.get_our_client_num();

			std::vector<std::int32_t> mass_kill_list;

			for (auto i{ 0 }; i < max_clients; i++)
			{
				if (i == local_client_num)
					continue;

				if (!functions::is_client_valid(i))
					continue;

				if (!should_kill_index(i))
					continue;

				mass_kill_list.push_back(i);
			}

			if (!mass_kill_list.empty())
			{
				for (auto& i : mass_kill_list)
				{
					if (client_num < i)
					{
						client_num = i;
						break;
					}

					if (client_num >= mass_kill_list.back())
					{
						client_num = mass_kill_list.front();
						break;
					}
				}

				force_kill(local_client_num, client_num);

				mass_kill_list.clear();
			}
		}
	}
	/*
	//=====================================================================================
	*/
	bool host_c::should_kill_index(std::int32_t index)
	{
		return
		(
			(configs.mass_kill_mode.current.integer == configs_c::mass_kill_mode_axis && target_list.entity_is_enemy(index)) ||
			(configs.mass_kill_mode.current.integer == configs_c::mass_kill_mode_allies && !target_list.entity_is_enemy(index)) ||
			configs.mass_kill_mode.current.integer == configs_c::mass_kill_mode_full
		);
	}
	/*
	//=====================================================================================
	*/
	void host_c::anti_leave()
	{
		auto local_client_num = exploits.get_our_client_num();

		for (auto i{ 0 }; i < max_clients; i++)
		{
			if (i != local_client_num)
			{
				if (configs.anti_leave.current.enabled)
				{
					if (functions::CL_IsLocalClientInGame())
					{
						if (functions::are_we_host())
						{
							functions::SV_GameSendServerCommand(i, structures::sv_cmd_reliable, "s g_scriptMainMenu block");
						}
						else
						{
							exploits.anti_leave(i);
						}
					}
				}
			}
		}
	}
	/*
	//=====================================================================================
	*/
	void host_c::teleport_player(std::int32_t clientnum, ImVec3 pos)
	{
		structures::get_gclient(clientnum)->ps.origin = pos;
		structures::get_gclient(clientnum)->ps.velocity = {};
		structures::get_gclient(clientnum)->ps.gravity = 0;
	}
	/*
	//=====================================================================================
	*/
	void host_c::launch_player(std::int32_t clientnum, ImVec3 vel)
	{
		structures::get_gclient(clientnum)->ps.velocity = vel;
	}
	/*
	//=====================================================================================
	*/
	void host_c::force_spawn(std::int32_t clientnum)
	{
		scheduler.once([=]()
		{
			select_team(structures::get_gentity(clientnum));

			scheduler.once([=]()
			{
				select_class(structures::get_gentity(clientnum));
			}, scheduler_c::pl_server, 100ms);
		}, scheduler_c::pl_server, 100ms);
	}
	/*
	//=====================================================================================
	*/
	void host_c::spawn_bots(std::int32_t count)
	{
		auto add_test_clients = [=]()
		{
			auto private_match = functions::Dvar_FindVar("xblive_privatematch")->current.enabled;

			if (!private_match)
			{
				functions::Cbuf_AddText("xblive_privatematch 1;");
			}

			auto delay = 200ms;

			for (auto i{ 0 }; i < count; i++)
			{
				scheduler.once([=]()
				{
					auto spawned_bot = add_test_client();

					if (spawned_bot)
					{
						scheduler.once([=]()
						{
							select_team(spawned_bot);

							scheduler.once([=]()
							{
								select_class(spawned_bot);
							}, scheduler_c::pl_server, 100ms);
						}, scheduler_c::pl_server, 100ms);
					}
				}, scheduler_c::pl_server, 100ms * i);
			}

			delay += 100ms * count;

			std::this_thread::sleep_for(delay);

			if (!private_match)
			{
				functions::Cbuf_AddText("xblive_privatematch 0;");
			}
		};

		scheduler.once([=]()
		{
			add_test_clients();
		});
	}
	/*
	//=====================================================================================
	*/
	void host_c::apply_lobby_settings()
	{
		functions::Cbuf_AddText
		(
			niggerware::utils::string::va
			(
				"ui_mapname %s; ui_gametype %s; g_gametype %s; g_hardcore %i; scr_game_allowkillcam %i;",
				structures::map_names[configs.map_name.current.integer].second.c_str(),
				structures::game_types[configs.game_type.current.integer].second.c_str(),
				structures::game_types[configs.game_type.current.integer].second.c_str(),
				configs.hard_core.current.enabled,
				configs.allow_killcam.current.enabled
			)
		);

		functions::get_current_session()->publicSlots = configs.max_players.current.integer;
	}
	/*
	//=====================================================================================
	*/
	void host_c::force_host()
	{
		apply_lobby_settings();

		functions::Dvar_FindVar("party_connectTimeout")->current.integer = 1;
		functions::Dvar_FindVar("bandwidthtest_enable")->current.enabled = false;
		functions::Dvar_FindVar("party_autoteams")->current.enabled = true;
		functions::Dvar_FindVar("party_maxTeamDiff")->current.integer = 18;
		functions::Dvar_FindVar("requireOpenNat")->current.enabled = false;

		niggerware::utils::memory::write(offsets::g_shouldWeHost, true);
		niggerware::utils::memory::write(offsets::g_natType, structures::bd_nat_open);

		functions::Cbuf_AddText("xblive_privatematch 1; xpartygo; xblive_privatematch 0;");
	}
	/*
	//=====================================================================================
	*/
	void host_c::load_map()
	{
		functions::Cbuf_AddCall(functions::UI_Map);
	}
	/*
	//=====================================================================================
	*/
	void host_c::force_kill(std::int32_t attacker, std::int32_t victim)
	{
		functions::Scr_PlayerKilled
		(
			structures::get_gentity(victim),
			target_list.entities_are_enemies(attacker, victim) ? structures::get_gentity(attacker) : structures::get_gentity(victim),
			target_list.entities_are_enemies(attacker, victim) ? structures::get_gentity(attacker) : structures::get_gentity(victim),
			target_list.entities_are_enemies(attacker, victim) ? structures::mod_head_shot : structures::mod_trigger_hurt,
			0, nullptr
		);
	}
	/*
	//=====================================================================================
	*/
	void host_c::kill_client(std::int32_t clientnum)
	{
		auto local_client_num = exploits.get_our_client_num();

		scheduler.once([=]()
		{
			host.force_kill(local_client_num, clientnum);
		}, scheduler_c::pl_server);
	}
	/*
	//=====================================================================================
	*/
	void host_c::blame_client(std::int32_t clientnum)
	{
		scheduler.once([=]()
		{
			for (auto i{ 0 }; i < max_clients; i++)
			{
				if (i == clientnum)
					continue;

				if (!functions::is_client_valid(i))
					continue;

				host.force_kill(clientnum, i);
			}
		}, scheduler_c::pl_server);
	}
	/*
	//=====================================================================================
	*/
	void host_c::god_mode(std::int32_t clientnum, bool enable)
	{
		if (enable)
		{
			structures::get_gentity(clientnum)->flags |= 0x1;
		}

		else
		{
			structures::get_gentity(clientnum)->flags &= ~0x1;
		}

		functions::SV_GameSendServerCommand(clientnum, structures::sv_cmd_reliable, niggerware::utils::string::va("g \"God Mode: %s\"", enable ? "^2On" : "^1Off"));
	}
	/*
	//=====================================================================================
	*/
	void host_c::no_clip(std::int32_t clientnum, bool enable)
	{
		if (enable)
		{
			structures::get_gclient(clientnum)->flags |= 0x1;
		}

		else
		{
			structures::get_gclient(clientnum)->flags &= ~0x1;
		}

		functions::SV_GameSendServerCommand(clientnum, structures::sv_cmd_reliable, niggerware::utils::string::va("g \"No Clip: %s\"", enable ? "^2On" : "^1Off"));
	}
	/*
	//=====================================================================================
	*/
	void host_c::ufo_mode(std::int32_t clientnum, bool enable)
	{
		if (enable)
		{
			structures::get_gclient(clientnum)->flags |= 0x2;
		}

		else
		{
			structures::get_gclient(clientnum)->flags &= ~0x2;
		}

		functions::SV_GameSendServerCommand(clientnum, structures::sv_cmd_reliable, niggerware::utils::string::va("g \"UFO Mode: %s\"", enable ? "^2On" : "^1Off"));
	}
	/*
	//=====================================================================================
	*/
	void host_c::freeze(std::int32_t clientnum, bool enable)
	{
		if (enable)
		{
			structures::get_gclient(clientnum)->flags |= 0x4;
		}

		else
		{
			structures::get_gclient(clientnum)->flags &= ~0x4;
		}

		functions::SV_GameSendServerCommand(clientnum, structures::sv_cmd_reliable, niggerware::utils::string::va("g \"Freeze: %s\"", enable ? "^2On" : "^1Off"));
	}
	/*
	//=====================================================================================
	*/
	void host_c::infinite_ammo(std::int32_t clientnum, bool enable)
	{
		for (auto i{ 0 }; i < max_held_weapons; i++)
		{
			if (enable)
			{
				structures::get_gclient(clientnum)->ps.ammoNotInClip[i].ammoCount = std::numeric_limits<std::int32_t>::max();
				structures::get_gclient(clientnum)->ps.ammoInClip[i].ammoCount[0] = std::numeric_limits<std::int32_t>::max();
				structures::get_gclient(clientnum)->ps.ammoInClip[i].ammoCount[1] = std::numeric_limits<std::int32_t>::max();
			}

			else
			{
				structures::get_gclient(clientnum)->ps.ammoNotInClip[i].ammoCount = 0;
				structures::get_gclient(clientnum)->ps.ammoInClip[i].ammoCount[0] = 0;
				structures::get_gclient(clientnum)->ps.ammoInClip[i].ammoCount[1] = 0;
			}
		}

		functions::SV_GameSendServerCommand(clientnum, structures::sv_cmd_reliable, niggerware::utils::string::va("g \"Infinite Ammo: %s\"", enable ? "^2On" : "^1Off"));
	}
	/*
	//=====================================================================================
	*/
	void host_c::invisibility(std::int32_t clientnum, bool enable)
	{
		if (enable)
		{
			structures::get_gclient(clientnum)->ps.entityFlags |= 0x20;
		}

		else
		{
			structures::get_gclient(clientnum)->ps.entityFlags &= ~0x20;
		}

		functions::SV_GameSendServerCommand(clientnum, structures::sv_cmd_reliable, niggerware::utils::string::va("g \"Invisibility: %s\"", enable ? "^2On" : "^1Off"));
	}
	/*
	//=====================================================================================
	*/
	void host_c::super_speed(std::int32_t clientnum, bool enable)
	{
		if (enable)
		{
			structures::get_gclient(clientnum)->speedMultiplier = 3.0f;
		}

		else
		{
			structures::get_gclient(clientnum)->speedMultiplier = 1.0f;
		}

		functions::SV_GameSendServerCommand(clientnum, structures::sv_cmd_reliable, niggerware::utils::string::va("g \"Super Speed: %s\"", enable ? "^2On" : "^1Off"));
	}
	/*
	//=====================================================================================
	*/
	void host_c::akimbo_weapons(std::int32_t clientnum, bool enable)
	{
		if (enable)
		{
			structures::get_gclient(clientnum)->ps.akimboPrimary = true;
			structures::get_gclient(clientnum)->ps.akimboSecondary = true;
		}

		else
		{
			structures::get_gclient(clientnum)->ps.akimboPrimary = false;
			structures::get_gclient(clientnum)->ps.akimboSecondary = false;
		}

		functions::SV_GameSendServerCommand(clientnum, structures::sv_cmd_reliable, niggerware::utils::string::va("g \"Akimbo Weapons: %s\"", enable ? "^2On" : "^1Off"));
	}
	/*
	//=====================================================================================
	*/
	void host_c::give_weapon(std::int32_t clientnum, std::string weaponname)
	{
		auto weapon_index = functions::G_GetWeaponIndexForName(weaponname);
		auto weapon_string = niggerware::utils::string::va("a %i", weapon_index);

		functions::G_TakePlayerWeapon(&structures::get_gclient(clientnum)->ps, structures::get_centity(clientnum)->nextState.weapon);
		functions::G_GivePlayerWeapon(&structures::get_gclient(clientnum)->ps, weapon_index, 0, (weaponname.find("akimbo") != std::string::npos));
		functions::Add_Ammo(structures::get_gentity(clientnum), weapon_index, 0, std::numeric_limits<std::int32_t>::max(), 1);

		functions::SV_GameSendServerCommand(clientnum, structures::sv_cmd_reliable, weapon_string);
	}
	/*
	//=====================================================================================
	*/
	void host_c::take_weapon(std::int32_t clientnum)
	{
		auto weapon_index = functions::G_GetWeaponIndexForName("none");
		auto weapon_string = niggerware::utils::string::va("a %i", weapon_index);

		functions::G_TakePlayerWeapon(&structures::get_gclient(clientnum)->ps, structures::get_centity(clientnum)->nextState.weapon);

		functions::SV_GameSendServerCommand(clientnum, structures::sv_cmd_reliable, weapon_string);
	}
	/*
	//=====================================================================================
	*/
	void host_c::set_player_model(std::int32_t clientnum, std::string name)
	{
		functions::G_SetModel(structures::get_gentity(clientnum), name);
	}
	/*
	//=====================================================================================
	*/
	structures::gentity_s* host_c::add_test_client()
	{
		niggerware::utils::hook::set(offsets::connect_bot_ptr, connect_nigger);

		auto test_client = functions::SV_AddTestClient();

		niggerware::utils::hook::set(offsets::connect_bot_ptr, offsets::connect_bot_str);

		return test_client;
	}
}

//=====================================================================================