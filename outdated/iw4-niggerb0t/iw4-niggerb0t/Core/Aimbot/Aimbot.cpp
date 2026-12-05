//=====================================================================================

#include "../../StdAfx.hpp"

//=====================================================================================

namespace iw4
{
	aimbot_c aimbot;

	void aimbot_c::standard_aim()
	{
		if (!configs.silent_aim.current.enabled)
		{
			if (aim_state.is_auto_aiming)
			{
				aim_state.aim_angles *= configs.aim_power.current.value / 100.0f;

				if (configs.auto_aim_time.current.value)
				{
					aim_state.aim_angles *= std::stcast<std::float_t>(aim_state.current_aim_time.count()) / configs.auto_aim_time.current.value;
				}

				if (aim_state.current_aim_delay.count() == configs.auto_aim_delay.current.value)
				{
					if (functions::using_vehicle_weapon() == structures::vehicle_weapon_predator)
					{
						mouse_aim(aim_state.screen_aim_pos);
					}

					else
					{
						structures::get_client_active()->clViewangles += aim_state.aim_angles;
					}
				}
			}

			if (aim_state.is_auto_zooming && aim_state.current_zoom_delay.count() == configs.auto_zoom_delay.current.value)
				functions::CL_SetADS(true);
		}
	}
	/*
	//=====================================================================================
	*/
	void aimbot_c::silent_aim(structures::usercmd_s* usercmd)
	{
		if (configs.silent_aim.current.enabled)
		{
			if (aim_state.is_auto_aiming)
			{
				if (functions::using_vehicle_weapon() == structures::vehicle_weapon_predator)
				{
					mouse_aim(aim_state.screen_aim_pos);
				}

				else
				{
					if (usercmd->buttons & functions::get_left_hand_fire_button() || (functions::get_akimbo_mode() > structures::akimbo_mode_none && (usercmd->buttons & functions::get_left_hand_fire_button() || usercmd->buttons & functions::get_right_hand_fire_button())))
					{
						packets.final_angles += aim_state.aim_angles;

						mathematics.movement_fix(usercmd, short_to_angle(usercmd->viewAngles[1] + angle_to_short(aim_state.aim_angles.y)), short_to_angle(usercmd->viewAngles[1]), usercmd->forwardMove, usercmd->rightMove);
					}
				}
			}

			if (aim_state.is_auto_zooming && aim_state.current_zoom_delay.count() == configs.auto_zoom_delay.current.value)
				functions::CL_SetADS(true);
		}
	}
	/*
	//=====================================================================================
	*/
	void aimbot_c::mouse_aim(ImVec2 position)
	{
		ImVec2 target(0.0f, 0.0f);
		ImVec2 screen_center
		(
			std::stcast<std::float_t>(structures::get_cg()->refdef.displayViewport.width / 2),
			std::stcast<std::float_t>(structures::get_cg()->refdef.displayViewport.height / 2)
		);

		if (position.x)
		{
			if (position.x > screen_center.x)
				target.x = -(screen_center.x - position.x);

			if (position.x < screen_center.x)
				target.x = position.x - screen_center.x;
		}

		if (position.y)
		{
			if (position.y > screen_center.y)
				target.y = -(screen_center.y - position.y);

			if (position.y < screen_center.y)
				target.y = position.y - screen_center.y;
		}

		mouse_event(MOUSEEVENTF_MOVE, std::stcast<std::uint32_t>(target.x), std::stcast<std::uint32_t>(target.y), 0, 0);
	}
	/*
	//=====================================================================================
	*/
	void aimbot_c::manual_fire(structures::usercmd_s* oldcmd, structures::usercmd_s* currentcmd, structures::usercmd_s* newcmd)
	{
		if (!(aim_state.is_auto_firing && aim_state.current_fire_delay.count() == configs.auto_fire_delay.current.value))
		{
			if (functions::BG_GetWeaponDef(functions::BG_GetViewmodelWeaponIndex())->fireType == structures::weapon_firetype_fullauto || configs.full_auto_all_weapons.current.enabled)
			{
				if (functions::get_akimbo_mode() > structures::akimbo_mode_none)
				{
					if (oldcmd->buttons & functions::get_left_hand_fire_button() || currentcmd->buttons & functions::get_left_hand_fire_button() || newcmd->buttons & functions::get_left_hand_fire_button())
					{
						oldcmd->buttons ^= functions::get_left_hand_fire_button();
						currentcmd->buttons ^= functions::get_left_hand_fire_button();
						newcmd->buttons ^= functions::get_left_hand_fire_button();
					}

					if (oldcmd->buttons & functions::get_right_hand_fire_button() || currentcmd->buttons & functions::get_right_hand_fire_button() || newcmd->buttons & functions::get_right_hand_fire_button())
					{
						oldcmd->buttons ^= functions::get_right_hand_fire_button();
						currentcmd->buttons ^= functions::get_right_hand_fire_button();
						newcmd->buttons ^= functions::get_right_hand_fire_button();
					}
				}

				else
				{
					if (oldcmd->buttons & functions::get_left_hand_fire_button() || currentcmd->buttons & functions::get_left_hand_fire_button() || newcmd->buttons & functions::get_left_hand_fire_button())
					{
						oldcmd->buttons ^= functions::get_left_hand_fire_button();
						currentcmd->buttons ^= functions::get_left_hand_fire_button();
						newcmd->buttons ^= functions::get_left_hand_fire_button();
					}
				}
			}

			else
			{
				if (functions::get_akimbo_mode() > structures::akimbo_mode_none)
				{
					if (currentcmd->buttons & functions::get_left_hand_fire_button())
					{
						oldcmd->buttons |= functions::get_left_hand_fire_button();
					}

					if (currentcmd->buttons & functions::get_right_hand_fire_button())
					{
						oldcmd->buttons |= functions::get_right_hand_fire_button();
					}
				}

				else
				{
					if (currentcmd->buttons & functions::get_left_hand_fire_button())
					{
						oldcmd->buttons |= functions::get_left_hand_fire_button();
					}
				}
			}
		}
	}
	/*
	//=====================================================================================
	*/
	void aimbot_c::auto_fire(structures::usercmd_s* usercmd)
	{
		static auto last_fire_time = 0;
		if (last_fire_time > usercmd->serverTime)
		{
			last_fire_time = 0;
		}

		auto fire_time = std::stcast<std::float_t>(functions::BG_GetWeaponCompleteDef(functions::BG_GetViewmodelWeaponIndex())->fireTime);
		auto perks = structures::get_cg()->predictedPlayerState.perks;

		if (functions::BG_HasPerk(perks, 3))
		{
			fire_time *= functions::Dvar_FindVar("perk_weapRateMultiplier")->current.value;
		}

		if (aim_state.is_auto_firing && aim_state.current_fire_delay.count() == configs.auto_fire_delay.current.value)
		{
			if (usercmd->serverTime - last_fire_time > std::max(fire_time, configs.fire_rate_limiter.current.value))
			{
				if (functions::get_akimbo_mode() > structures::akimbo_mode_none)
				{
					if (aim_state.is_akimbo)
					{
						usercmd->buttons |= functions::get_left_hand_fire_button();
					}

					else
					{
						usercmd->buttons |= functions::get_right_hand_fire_button();
					}

					aim_state.is_akimbo = !aim_state.is_akimbo;
				}

				else
				{
					usercmd->buttons |= functions::get_left_hand_fire_button();
				}

				last_fire_time = usercmd->serverTime;
			}
		}
	}
	/*
	//=====================================================================================
	*/
	void aimbot_c::set_aim_state()
	{
		aim_state.aim_target_acquired = (aim_state.aim_target_num > -1);
		aim_state.anti_aim_target_acquired = (aim_state.anti_aim_target_num > -1);
		aim_state.is_zooming = (structures::get_centity(structures::get_cg()->predictedPlayerState.clientNum)->nextState.lerp.entityFlags & entity_flag_zoom);
		aim_state.is_locked_on = (configs.aimbot_mode.current.integer == configs_c::aimbot_mode_auto || (configs.aimbot_mode.current.integer == configs_c::aimbot_mode_manual && aim_state.is_zooming));
		aim_state.is_auto_aiming = (aim_state.aim_target_acquired && aim_state.is_locked_on);
		aim_state.is_auto_zooming = (configs.auto_zoom.current.enabled && aim_state.aim_target_acquired && configs.aimbot_mode.current.integer == configs_c::aimbot_mode_auto);
		aim_state.is_auto_firing = (configs.auto_fire.current.enabled && aim_state.is_auto_aiming);

		if (aim_state.is_locked_on)
		{
			if (aim_state.current_aim_delay.count() == configs.auto_aim_delay.current.value)
				aim_state.current_aim_time += std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::high_resolution_clock::now() - aim_state.delta_timer);

			aim_state.current_aim_delay += std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::high_resolution_clock::now() - aim_state.delta_timer);
			aim_state.current_zoom_delay += std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::high_resolution_clock::now() - aim_state.delta_timer);
			aim_state.current_fire_delay += std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::high_resolution_clock::now() - aim_state.delta_timer);
		}

		aim_state.delta_timer = std::chrono::high_resolution_clock::now();

		if (aim_state.last_aim_target_num != aim_state.aim_target_num)
		{
			aim_state.last_aim_target_num = aim_state.aim_target_num;
			aim_state.current_aim_time = 0ms;
		}

		if (!aim_state.aim_target_acquired || hooks.is_air_stuck)
			aim_state.current_aim_delay = aim_state.current_zoom_delay = aim_state.current_fire_delay = 0ms;

		if (aim_state.current_aim_time.count() > configs.auto_aim_time.current.value)
			aim_state.current_aim_time = niggerware::utils::misc::milliseconds_cast(configs.auto_aim_time.current.value);

		if (aim_state.current_aim_delay.count() > configs.auto_aim_delay.current.value)
			aim_state.current_aim_delay = niggerware::utils::misc::milliseconds_cast(configs.auto_aim_delay.current.value);

		if (aim_state.current_zoom_delay.count() > configs.auto_zoom_delay.current.value)
			aim_state.current_zoom_delay = niggerware::utils::misc::milliseconds_cast(configs.auto_zoom_delay.current.value);

		if (aim_state.current_fire_delay.count() > configs.auto_fire_delay.current.value)
			aim_state.current_fire_delay = niggerware::utils::misc::milliseconds_cast(configs.auto_fire_delay.current.value);

		if (aim_state.aim_target_acquired)
		{
			aim_state.world_aim_pos = target_list.entities[aim_state.aim_target_num].hit_location;

			mathematics.calculate_aim_angles(aim_state.world_aim_pos, functions::get_view_origin(), &aim_state.aim_angles);
			mathematics.calculate_anti_aim_angles(structures::get_centity(aim_state.aim_target_num)->pose.origin, structures::get_cg()->predictedPlayerState.origin, &aim_state.anti_aim_angles);
		}

		if (aim_state.anti_aim_target_acquired)
		{
			mathematics.calculate_anti_aim_angles(structures::get_centity(aim_state.anti_aim_target_num)->pose.origin, structures::get_cg()->predictedPlayerState.origin, &aim_state.anti_aim_angles);
		}
	}
}

//=====================================================================================