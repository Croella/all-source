//=====================================================================================

#include "../../StdAfx.hpp"

//=====================================================================================

namespace iw4
{
	anti_aim_c anti_aim;

	void anti_aim_c::anti_aim_all(structures::usercmd_s* usercmd)
	{
		if (aimbot.aim_state.aim_target_acquired)
		{
			anti_aim_pitch(usercmd, configs.anti_aim_pitch_on_target.current.integer);
			anti_aim_yaw(usercmd, configs.anti_aim_yaw_on_target.current.integer);
			anti_aim_roll(usercmd, configs.anti_aim_roll_on_target.current.integer);
		}

		else if (structures::get_cg()->predictedPlayerState.flags & 0x8)
		{
			anti_aim_pitch(usercmd, configs.anti_aim_pitch_on_mantle_hint.current.integer);
			anti_aim_yaw(usercmd, configs.anti_aim_yaw_on_mantle_hint.current.integer);
			anti_aim_roll(usercmd, configs.anti_aim_roll_on_mantle_hint.current.integer);
		}

		else if (structures::get_cg()->predictedPlayerState.state & 0x18)
		{
			anti_aim_pitch(usercmd, configs.anti_aim_pitch_on_sprint.current.integer);
			anti_aim_yaw(usercmd, configs.anti_aim_yaw_on_sprint.current.integer);
			anti_aim_roll(usercmd, configs.anti_aim_roll_on_sprint.current.integer);
		}

		else
		{
			anti_aim_pitch(usercmd, configs.anti_aim_pitch_default.current.integer);
			anti_aim_yaw(usercmd, configs.anti_aim_yaw_default.current.integer);
			anti_aim_roll(usercmd, configs.anti_aim_roll_default.current.integer);
		}
	}
	/*
	//=====================================================================================
	*/
	void anti_aim_c::anti_aim_pitch(structures::usercmd_s* usercmd, std::int32_t pitch)
	{
		anti_aim_angles.x = short_to_angle(usercmd->viewAngles[0]);

		if (!functions::Dvar_FindVar("mantle_enable")->current.enabled && configs.anti_aim_mantle_check.current.enabled)
			return;

		if (pitch == configs_c::anti_aim_pitch_zero)
		{
			anti_aim_angles.x = 0.0f - structures::get_cg()->predictedPlayerState.deltaAngles.x;
		}

		else if (pitch == configs_c::anti_aim_pitch_up)
		{
			anti_aim_angles.x = -70.0f - structures::get_cg()->predictedPlayerState.deltaAngles.x;
		}

		else if (pitch == configs_c::anti_aim_pitch_down)
		{
			anti_aim_angles.x = 70.0f - structures::get_cg()->predictedPlayerState.deltaAngles.x;
		}

		else if (pitch == configs_c::anti_aim_pitch_jitter)
		{
			switch (usercmd->serverTime % 2)
			{
			case 0:
				anti_aim_angles.x = -70.0f - structures::get_cg()->predictedPlayerState.deltaAngles.x;
				break;

			case 1:
				anti_aim_angles.x = 70.0f - structures::get_cg()->predictedPlayerState.deltaAngles.x;
				break;
			}
		}

		else if (pitch == configs_c::anti_aim_pitch_random)
		{
			std::random_device random_device;
			std::uniform_real_distribution random_pitch(-70.0f, 70.0f);

			anti_aim_angles.x = random_pitch(random_device) - structures::get_cg()->predictedPlayerState.deltaAngles.x;
		}

		else if (pitch == configs_c::anti_aim_pitch_reverse)
		{
			if (aimbot.aim_state.aim_target_acquired || aimbot.aim_state.anti_aim_target_acquired)
			{
				anti_aim_angles.x = aimbot.aim_state.anti_aim_angles.x;
			}

			else
			{
				anti_aim_angles.x = configs.anti_aim_shield_pitch_shift.current.value - functions::get_view_angles().x;

				if (anti_aim_angles.x > 70.0f) anti_aim_angles.x = 70.0f;
				if (anti_aim_angles.x < -70.0f) anti_aim_angles.x = -70.0f;

				anti_aim_angles.x -= structures::get_cg()->predictedPlayerState.deltaAngles.x;
			}
		}

		else if (pitch == configs_c::anti_aim_pitch_custom)
		{
			anti_aim_angles.x = configs.anti_aim_custom_pitch.current.value - structures::get_cg()->predictedPlayerState.deltaAngles.x;
		}

		if (ready_for_snap_aim())
		{
			anti_aim_angles.x = aimbot.aim_state.aim_angles.x + functions::get_view_angles().x;

			if (anti_aim_angles.x > 70.0f) anti_aim_angles.x = 70.0f;
			if (anti_aim_angles.x < -70.0f) anti_aim_angles.x = -70.0f;

			anti_aim_angles.x -= structures::get_cg()->predictedPlayerState.deltaAngles.x;
		}

		if ((pitch > configs_c::anti_aim_pitch_off || ready_for_snap_aim()) && ready_for_anti_aim())
		{
			usercmd->viewAngles[0] = angle_to_short(anti_aim_angles.x);
		}
	}
	/*
	//=====================================================================================
	*/
	void anti_aim_c::anti_aim_yaw(structures::usercmd_s* usercmd, std::int32_t yaw)
	{
		anti_aim_angles.y = short_to_angle(usercmd->viewAngles[1]);

		if (!functions::Dvar_FindVar("mantle_enable")->current.enabled && configs.anti_aim_mantle_check.current.enabled)
			return;

		if (yaw == configs_c::anti_aim_yaw_spin)
		{
			static auto spin_angle = 0.0f;

			if (spin_angle >= 360.0f)
				spin_angle -= 360.0f;

			anti_aim_angles.y = spin_angle - structures::get_cg()->predictedPlayerState.deltaAngles.y;

			spin_angle += configs.anti_aim_spin_speed.current.value;
		}

		else if (yaw == configs_c::anti_aim_yaw_jitter)
		{
			switch (usercmd->serverTime % 4)
			{
			case 0:
				anti_aim_angles.y = 0.0f - structures::get_cg()->predictedPlayerState.deltaAngles.y;
				break;

			case 1:
				anti_aim_angles.y = 90.0f - structures::get_cg()->predictedPlayerState.deltaAngles.y;
				break;

			case 2:
				anti_aim_angles.y = 180.0f - structures::get_cg()->predictedPlayerState.deltaAngles.y;
				break;

			case 3:
				anti_aim_angles.y = 270.0f - structures::get_cg()->predictedPlayerState.deltaAngles.y;
				break;
			}
		}

		else if (yaw == configs_c::anti_aim_yaw_random)
		{
			std::random_device random_device;
			std::uniform_real_distribution random_yaw(0.0f, 360.0f);

			anti_aim_angles.y = random_yaw(random_device) - structures::get_cg()->predictedPlayerState.deltaAngles.y;
		}

		else if (yaw == configs_c::anti_aim_yaw_reverse)
		{
			if (aimbot.aim_state.aim_target_acquired || aimbot.aim_state.anti_aim_target_acquired)
			{
				anti_aim_angles.y = aimbot.aim_state.anti_aim_angles.y;
			}

			else
			{
				anti_aim_angles.y = configs.anti_aim_shield_yaw_shift.current.value + functions::get_view_angles().y - 180.0f;

				anti_aim_angles.y -= structures::get_cg()->predictedPlayerState.deltaAngles.y;
			}
		}

		else if (yaw == configs_c::anti_aim_yaw_custom)
		{
			anti_aim_angles.y = configs.anti_aim_custom_yaw.current.value - structures::get_cg()->predictedPlayerState.deltaAngles.y;
		}

		if (ready_for_snap_aim())
		{
			anti_aim_angles.y = aimbot.aim_state.aim_angles.y + functions::get_view_angles().y;

			anti_aim_angles.y -= structures::get_cg()->predictedPlayerState.deltaAngles.y;
		}

		if ((yaw > configs_c::anti_aim_yaw_off || ready_for_snap_aim()) && ready_for_anti_aim())
		{
			usercmd->viewAngles[1] = angle_to_short(anti_aim_angles.y);
		}
	}
	/*
	//=====================================================================================
	*/
	void anti_aim_c::anti_aim_roll(structures::usercmd_s* usercmd, std::int32_t roll)
	{
		anti_aim_angles.z = short_to_angle(usercmd->viewAngles[2]);

		if (!functions::Dvar_FindVar("mantle_enable")->current.enabled && configs.anti_aim_mantle_check.current.enabled)
			return;

		if (roll == configs_c::anti_aim_roll_spin)
		{
			static auto spin_angle = 0.0f;

			if (spin_angle >= 360.0f)
				spin_angle -= 360.0f;

			anti_aim_angles.z = spin_angle - structures::get_cg()->predictedPlayerState.deltaAngles.z;

			spin_angle += configs.anti_aim_spin_speed.current.value;
		}

		else if (roll == configs_c::anti_aim_roll_jitter)
		{
			switch (usercmd->serverTime % 4)
			{
			case 0:
				anti_aim_angles.z = 0.0f - structures::get_cg()->predictedPlayerState.deltaAngles.z;
				break;

			case 1:
				anti_aim_angles.z = 90.0f - structures::get_cg()->predictedPlayerState.deltaAngles.z;
				break;

			case 2:
				anti_aim_angles.z = 180.0f - structures::get_cg()->predictedPlayerState.deltaAngles.z;
				break;

			case 3:
				anti_aim_angles.z = 270.0f - structures::get_cg()->predictedPlayerState.deltaAngles.z;
				break;
			}
		}

		else if (roll == configs_c::anti_aim_roll_random)
		{
			std::random_device random_device;
			std::uniform_real_distribution random_roll(0.0f, 360.0f);

			anti_aim_angles.z = random_roll(random_device) - structures::get_cg()->predictedPlayerState.deltaAngles.z;
		}

		else if (roll == configs_c::anti_aim_roll_inverse)
		{
			anti_aim_angles.z = -180 - structures::get_cg()->predictedPlayerState.deltaAngles.z;
		}

		else if (roll == configs_c::anti_aim_roll_custom)
		{
			anti_aim_angles.z = configs.anti_aim_custom_roll.current.value - structures::get_cg()->predictedPlayerState.deltaAngles.z;
		}

		if (ready_for_anti_aim() && roll > configs_c::anti_aim_roll_off)
		{
			usercmd->viewAngles[2] = angle_to_short(anti_aim_angles.z);

			ImVec3 angles, one_vec(1.0f, 1.0f, 1.0f);
			auto dir = one_vec - functions::get_view_origin();

			mathematics.vector_normalize(&dir);
			mathematics.vector_angles(dir, &angles);
			angles = mathematics.clamp_angles(angles);

			structures::get_client_active()->clViewangles.z = angles.z - structures::get_cg()->predictedPlayerState.deltaAngles.z;
		}
	}
	/*
	//=====================================================================================
	*/
	void anti_aim_c::apply_to_third_person_view(structures::centity_s* entity)
	{
		if (functions::is_third_person() && ready_for_anti_aim() && !hooks.is_air_stuck)
		{
			if (structures::get_cg()->predictedPlayerState.clientNum == entity->nextState.entityNum)
			{
				structures::get_client_info(entity->nextState.entityNum)->viewAngles.x = anti_aim_angles.x + structures::get_cg()->predictedPlayerState.deltaAngles.x;
				entity->pose.angles.y = anti_aim_angles.y + structures::get_cg()->predictedPlayerState.deltaAngles.y;
			}
		}
	}
	/*
	//=====================================================================================
	*/
	bool anti_aim_c::ready_for_snap_aim()
	{
		return (configs.anti_aim_snap_aim.current.enabled && aimbot.aim_state.aim_target_acquired);
	}
	/*
	//=====================================================================================
	*/
	bool anti_aim_c::ready_for_anti_aim()
	{
		return
		(
			(functions::BG_GetViewmodelWeaponIndex() && functions::using_vehicle_weapon() == structures::vehicle_weapon_none) &&
			!(structures::get_centity(structures::get_cg()->predictedPlayerState.clientNum)->nextState.lerp.entityFlags & entity_flag_prone) &&
			!(structures::get_centity(structures::get_cg()->predictedPlayerState.clientNum)->nextState.lerp.entityFlags & entity_flag_mantle)
		);
	}
}

//=====================================================================================