//=====================================================================================

#include "../../StdAfx.hpp"

//=====================================================================================

namespace iw4
{
	removals_c removals;

	BG_CalculateViewMovement_Angles_Idle_t BG_CalculateViewMovement_Angles_Idle_o = std::recast<BG_CalculateViewMovement_Angles_Idle_t>(offsets::BG_CalculateViewMovement_Angles_Idle);
	BG_CalculateViewMovement_Angles_Bob_t BG_CalculateViewMovement_Angles_Bob_o = std::recast<BG_CalculateViewMovement_Angles_Bob_t>(offsets::BG_CalculateViewMovement_Angles_Bob);
	BG_CalculateViewMovement_Angles_AdsBob_t BG_CalculateViewMovement_Angles_AdsBob_o = std::recast<BG_CalculateViewMovement_Angles_AdsBob_t>(offsets::BG_CalculateViewMovement_Angles_AdsBob);

	removals_c::removals_c()
	{
		niggerware::utils::hook::attach(BG_CalculateViewMovement_Angles_Idle_o, BG_CalculateViewMovement_Angles_Idle_h);
		niggerware::utils::hook::attach(BG_CalculateViewMovement_Angles_Bob_o, BG_CalculateViewMovement_Angles_Bob_h);
		niggerware::utils::hook::attach(BG_CalculateViewMovement_Angles_AdsBob_o, BG_CalculateViewMovement_Angles_AdsBob_h);
	}
	/*
	//=====================================================================================
	*/
	removals_c::~removals_c()
	{
		niggerware::utils::hook::detach(BG_CalculateViewMovement_Angles_Idle_o, BG_CalculateViewMovement_Angles_Idle_h);
		niggerware::utils::hook::detach(BG_CalculateViewMovement_Angles_Bob_o, BG_CalculateViewMovement_Angles_Bob_h);
		niggerware::utils::hook::detach(BG_CalculateViewMovement_Angles_AdsBob_o, BG_CalculateViewMovement_Angles_AdsBob_h);
	}
	/*
	//=====================================================================================
	*/
	void removals_c::no_recoil_visual()
	{
		if (configs.no_recoil.current.integer == configs_c::no_recoil_visual)
		{
			if (*std::recast<std::uint8_t*>(offsets::BG_WeaponFireRecoil_jz) != 0xEB)
			{
				niggerware::utils::hook::copy(offsets::BG_WeaponFireRecoil_jz, "\xEB");
			}
		}

		else
		{
			if (*std::recast<std::uint8_t*>(offsets::BG_WeaponFireRecoil_jz) != 0x74)
			{
				niggerware::utils::hook::copy(offsets::BG_WeaponFireRecoil_jz, "\x74");
			}
		}
	}
	/*
	//=====================================================================================
	*/
	void removals_c::no_recoil_real()
	{
		if (configs.no_recoil.current.integer == configs_c::no_recoil_real)
		{
			structures::get_client_active()->cgameKickAngles = {};
		}
	}
	/*
	//=====================================================================================
	*/
	void removals_c::no_flinch_visual(structures::player_state_s* playerstate)
	{
		if (configs.no_flinch.current.integer == configs_c::no_flinch_visual)
		{
			playerstate->damageYaw = 255;
			playerstate->damagePitch = 255;
			playerstate->damageCount = 0;
			playerstate->damageFlags = 0;
		}
	}
	/*
	//=====================================================================================
	*/
	void removals_c::no_flinch_real()
	{
		if (configs.no_flinch.current.integer == configs_c::no_flinch_real)
		{
			auto damage_time = std::stcast<std::float_t>(structures::get_cg()->damageTime - structures::get_cg()->predictedPlayerState.deltaTime);
			auto server_time = std::stcast<std::float_t>(structures::get_cg()->time - structures::get_cg()->predictedPlayerState.deltaTime);

			auto v_dmg_pitch = structures::get_cg()->v_dmg_pitch;
			auto v_dmg_roll = structures::get_cg()->v_dmg_roll;

			if (structures::get_cg()->damageTime)
			{
				ImVec3 flinch_angles;

				auto weapon = functions::BG_GetViewmodelWeaponIndex();
				auto weapon_def = functions::BG_GetPrimaryIfAltIsNotWeapon(weapon);

				auto factor = 1.0f - (structures::get_cg()->predictedPlayerState.weaponPosFrac * 0.5f);
				auto ratio = server_time - damage_time;

				if (structures::get_cg()->predictedPlayerState.weaponPosFrac && weapon_def->reticle)
				{
					factor *= (structures::get_cg()->predictedPlayerState.weaponPosFrac * 0.5f) + 1.0f;
				}

				if (ratio >= damage_deflect_time)
				{
					ratio = 1.0f - ((ratio - damage_deflect_time) / damage_return_time);

					if (ratio > 0.0f)
					{
						ratio = (1.0f - functions::GetLeanFraction(1.0f - ratio)) * factor;

						flinch_angles.x += (ratio * v_dmg_pitch);
						flinch_angles.z += (ratio * v_dmg_roll);
					}
				}

				else
				{
					ratio = functions::GetLeanFraction(ratio / damage_deflect_time) * factor;

					flinch_angles.x += (ratio * v_dmg_pitch);
					flinch_angles.z += (ratio * v_dmg_roll);
				}

				packets.final_angles -= flinch_angles;
			}
		}
	}
	/*
	//=====================================================================================
	*/
	void removals_c::no_spread(structures::usercmd_s* usercmd, bool akimbo)
	{
		if (configs.no_spread.current.enabled)
		{
			first_bullet_fix();

			ImVec3 spread_angles;

			if (configs.silent_aim.current.enabled)
			{
				auto seed = transform_seed(akimbo, usercmd->serverTime);
				auto weapon_spread = get_weapon_spread();

				bullet_random_dir(&seed, &spread_angles.y, &spread_angles.x);

				spread_angles *= weapon_spread;
			}

			else
			{
				get_spread_angles(akimbo, usercmd->serverTime, get_weapon_spread(), &spread_angles);

				spread_angles = (functions::get_view_angles() - spread_angles);
			}

			packets.final_angles += spread_angles;
		}
	}
	/*
	//=====================================================================================
	*/
	void removals_c::no_bob()
	{
		if (configs.no_bob.current.enabled)
		{
			functions::Dvar_FindVar("bg_weaponBobAmplitudeBase")->current.value = 0.0f;
		}

		else
		{
			functions::Dvar_FindVar("bg_weaponBobAmplitudeBase")->current.value = functions::Dvar_FindVar("bg_weaponBobAmplitudeBase")->reset.value;
		}
	}
	/*
	//=====================================================================================
	*/
	void removals_c::no_flash()
	{
		auto null_effects = [&](structures::shellshock_parms_s* params)
		{
			params->lookControl.affect = false;
			params->lookControl.fadeTime = 0;
			params->lookControl.maxPitchSpeed = 0.0f;
			params->lookControl.maxYawSpeed = 0.0f;
			params->lookControl.mouseSensitivity = 0.0f;

			params->screenBlend.type = structures::shellshock_viewtype_none;
			params->screenBlend.blurredFadeTime = 0;
			params->screenBlend.blurredEffectTime = 0;

			params->view.kickRate = 0.0f;
			params->view.kickRadius = 0.0f;

			params->sound.affect = false;
		};

		static auto init_backup = true;
		if (init_backup)
		{
			for (auto i{ 0 }; i < max_shellshock; i++)
			{
				shellshock_backup[i] = *structures::get_shellshock_parms(i);
			} init_backup = false;
		}

		if (configs.no_flash.current.enabled)
		{
			for (auto i{ 0 }; i < max_shellshock; i++)
			{
				null_effects(structures::get_shellshock_parms(i));
			}
		}

		else
		{
			for (auto i{ 0 }; i < max_shellshock; i++)
			{
				*structures::get_shellshock_parms(i) = shellshock_backup[i];
			}
		}
	}
	/*
	//=====================================================================================
	*/
	void removals_c::quick_reload()
	{
		if (configs.quick_reload.current.enabled)
		{
			static auto reloaded_weapon{ 0 };

			auto is_reloading = [&]()
			{
				return functions::CG_IsPlayerReloading();
			};

			auto ammo_added = [&](std::int32_t weapon, bool alternate)
			{
				auto ammo_added = false;

				if (functions::get_akimbo_mode() > structures::akimbo_mode_none)
				{
					ammo_added =
					(
						(functions::CG_GetPlayerClipAmmoCount(structures::weapon_hand_right) == functions::BG_GetClipSize(weapon, alternate) &&
						(functions::CG_GetPlayerClipAmmoCount(structures::weapon_hand_left) == functions::BG_GetClipSize(weapon, alternate))) ||
						!functions::CG_GetPlayerWeaponAmmoStock()
					);
				}

				else
				{
					ammo_added =
					(
						(functions::CG_GetPlayerClipAmmoCount(structures::weapon_hand_right) == functions::BG_GetClipSize(weapon, alternate)) ||
						!functions::CG_GetPlayerWeaponAmmoStock()
					);
				}

				return ammo_added;
			};

			if (reloaded_weapon)
			{
				for (auto i{ 0 }; i < max_held_weapons; i++)
				{
					if (auto held_weapon{ structures::get_cg()->predictedPlayerState.heldWeapon[i] }; held_weapon == functions::BG_GetViewmodelWeaponIndex())
					{
						functions::CG_CycleWeapon(FALSE);
						break;
					}
				}

				reloaded_weapon = 0;
			}

			auto weapon_id = structures::get_centity(structures::get_cg()->predictedPlayerState.clientNum)->nextState.weapon;
			auto in_alt_weapon_mode = structures::get_centity(structures::get_cg()->predictedPlayerState.clientNum)->nextState.inAltWeaponMode;

			if (weapon_id && is_reloading() && ammo_added(weapon_id, in_alt_weapon_mode))
			{
				reloaded_weapon = weapon_id;

				for (auto i{ 0 }; i < max_held_weapons; i++)
				{
					if (auto held_weapon{ structures::get_cg()->predictedPlayerState.heldWeapon[i] }; held_weapon && held_weapon != reloaded_weapon)
					{
						functions::CG_CycleWeapon(TRUE);
						break;
					}
				}
			}
		}
	}
	/*
	//=====================================================================================
	*/
	void removals_c::get_spread_angles(bool akimbo, std::int32_t servertime, std::float_t spread, ImVec3* angles)
	{
		ImVec3 forward, right, up, end, dir;
		auto seed = transform_seed(akimbo, servertime);

		mathematics.angle_vectors(functions::get_view_angles(), &forward, &right, &up);
		bullet_end_pos(&seed, spread, functions::get_view_origin(), &end, &dir, forward, right, up, functions::get_bullet_range());

		mathematics.vector_angles(dir, angles);
		*angles = mathematics.clamp_angles(*angles);
	}
	/*
	//=====================================================================================
	*/
	void removals_c::bullet_end_pos(std::int32_t* seed, std::float_t spread, ImVec3 start, ImVec3* end, ImVec3* direction, ImVec3 forward, ImVec3 right, ImVec3 up, std::float_t range)
	{
		std::float_t random_right, random_up;
		bullet_random_dir(seed, &random_right, &random_up);

		random_right *= std::tanf(degrees_to_radians(spread)) * range;
		random_up *= std::tanf(degrees_to_radians(spread)) * range;

		*end = start + (forward * range) + (right * random_right) + (up * random_up);
		*direction = *end - start;

		mathematics.vector_normalize(direction);
	}
	/*
	//=====================================================================================
	*/
	void removals_c::bullet_random_dir(std::int32_t* seed, std::float_t* right, std::float_t* up)
	{
		auto random_a = functions::BG_random(seed) * 360.0f, random_b = functions::BG_random(seed);

		random_a = degrees_to_radians(random_a);

		*right = std::cosf(random_a) * random_b;
		*up = std::sinf(random_a) * random_b;
	}
	/*
	//=====================================================================================
	*/
	std::int32_t removals_c::transform_seed(bool akimbo, std::int32_t servertime)
	{
		auto server_time = servertime;

		if (akimbo)
			server_time += 10;

		functions::BG_srand(&server_time);

		return server_time;
	}
	/*
	//=====================================================================================
	*/
	std::float_t removals_c::get_weapon_spread()
	{
		std::float_t weapon_spread, min_spread, max_spread;
		functions::BG_GetSpreadForWeapon(functions::BG_GetWeaponDef(functions::BG_GetViewmodelWeaponIndex()), &min_spread, &max_spread);
		auto spread_multiplier = byte_to_float(structures::get_cg()->aimSpreadScale);
		auto ads_spread = functions::BG_GetWeaponDef(functions::BG_GetViewmodelWeaponIndex())->adsSpread;

		if (structures::get_cg()->predictedPlayerState.weaponPosFrac == 0.0f)
		{
			weapon_spread = ((max_spread - min_spread) * spread_multiplier) + min_spread;
		}

		else
		{
			weapon_spread = ((max_spread - ads_spread) * spread_multiplier) + ads_spread;
		}

		return weapon_spread;
	}
	/*
	//=====================================================================================
	*/
	void removals_c::first_bullet_fix()
	{
		auto scale = structures::get_cg()->zoomSensitivity;

		if (structures::get_cg()->shellshock.sensitivity)
			scale *= structures::get_cg()->shellshock.sensitivity;

		functions::CL_SetFOVSensitivityScale(scale);

		auto angles = structures::get_cg()->kickAngles + structures::get_cg()->offsetAngles;

		functions::CL_SetUserCmdAimValues(&angles);
		functions::CL_SetUserCmdWeapons(structures::get_cg()->weaponSelect, structures::get_cg()->equippedOffHand);
		functions::CL_SetExtraButtons(structures::get_cg()->extraButtons);

		structures::get_cg()->extraButtons = 0;
	}
	/*
	//=====================================================================================
	*/
	void BG_CalculateViewMovement_Angles_Idle_h()
	{
		if (!configs.no_bob.current.enabled)
		{
			BG_CalculateViewMovement_Angles_Idle_o();
		}
	}
	/*
	//=====================================================================================
	*/
	void BG_CalculateViewMovement_Angles_Bob_h()
	{
		if (!configs.no_bob.current.enabled)
		{
			BG_CalculateViewMovement_Angles_Bob_o();
		}
	}
	/*
	//=====================================================================================
	*/
	void BG_CalculateViewMovement_Angles_AdsBob_h()
	{
		if (!configs.no_bob.current.enabled)
		{
			BG_CalculateViewMovement_Angles_AdsBob_o();
		}
	}
}

//=====================================================================================