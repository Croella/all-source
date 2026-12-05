//=====================================================================================

#include "../../StdAfx.hpp"

//=====================================================================================

namespace iw4
{
	packets_c packets;

	void packets_c::process_packets(structures::usercmd_s* oldcmd, structures::usercmd_s* currentcmd, structures::usercmd_s* newcmd)
	{
		if (functions::using_vehicle_weapon() == structures::vehicle_weapon_none && !functions::is_player_out_of_ammo())
		{
			aimbot.manual_fire(oldcmd, currentcmd, newcmd);
			aimbot.auto_fire(oldcmd);
			aimbot.silent_aim(oldcmd);

			removals.no_spread(oldcmd, functions::get_akimbo_mode() > structures::akimbo_mode_none && oldcmd->buttons & functions::get_left_hand_fire_button());
			removals.no_flinch_real();

			set_final_angles(oldcmd);
		}
	}
	/*
	//=====================================================================================
	*/
	void packets_c::process_packets(structures::usercmd_s* currentcmd)
	{
		if (functions::using_vehicle_weapon() > structures::vehicle_weapon_none)
		{
			aimbot.auto_fire(currentcmd);
			aimbot.silent_aim(currentcmd);

			set_final_angles(currentcmd);
		}

		anti_aim.anti_aim_all(currentcmd);

		if (configs.bunny_hop.current.enabled && structures::get_players_kb()->get_button(10)->active)
		{
			if (currentcmd->buttons & structures::cmd_button_up)
			{
				currentcmd->buttons &= ~structures::cmd_button_up;
			}

			else
			{
				currentcmd->buttons |= structures::cmd_button_up;
			}
		}

		if (!tea_bag_timer.expired())
		{
			if (functions::are_we_host())
			{
				host.teleport_player(structures::get_cg()->predictedPlayerState.clientNum, tea_bag_pos);
			}

			else
			{
				exploits.teleport_player(structures::get_cg()->predictedPlayerState.clientNum, tea_bag_pos);
			}

			if (currentcmd->buttons & structures::cmd_button_crouch)
			{
				currentcmd->buttons &= ~structures::cmd_button_crouch;
			}

			else
			{
				currentcmd->buttons |= structures::cmd_button_crouch;
			}
		}
	}
	/*
	//=====================================================================================
	*/
	void packets_c::set_final_angles(structures::usercmd_s* usercmd)
	{
		auto clamped_angles = mathematics.clamp_angles(functions::get_view_angles()) + mathematics.clamp_angles(final_angles);

		if (clamped_angles.x > 70.0f) final_angles.x -= (clamped_angles.x - 70.0f);
		if (clamped_angles.x < -70.0f) final_angles.x += (-70.0f - clamped_angles.x);

		usercmd->viewAngles[0] += angle_to_short(final_angles.x);
		usercmd->viewAngles[1] += angle_to_short(final_angles.y);

		final_angles = {};
	}
	/*
	//=====================================================================================
	*/
	bool packets_c::is_packet_choked(structures::usercmd_s* usercmd)
	{
		if (!configs.fake_lag.current.value || (configs.fake_lag.current.value && aimbot.aim_state.aim_target_acquired) || !functions::CL_IsLocalClientInGame())
		{
			return true;
		}

		static auto last_packet_time = 0;
		if (!last_packet_time || last_packet_time > usercmd->serverTime || usercmd->serverTime > last_packet_time + configs.fake_lag.current.value)
		{
			last_packet_time = usercmd->serverTime;

			return true;
		}

		return false;
	}
}

//=====================================================================================