//=====================================================================================

#include "../../StdAfx.hpp"

//=====================================================================================

namespace iw4
{
	hooks_c hooks;

	CG_Draw2D_t CG_Draw2D_o = std::recast<CG_Draw2D_t>(offsets::CG_Draw2D);
	CL_CreateNewCommands_t CL_CreateNewCommands_o = std::recast<CL_CreateNewCommands_t>(offsets::CL_CreateNewCommands);
	CL_WritePacket_t CL_WritePacket_o = std::recast<CL_WritePacket_t>(offsets::CL_WritePacket);
	CG_TransitionPlayerState_t CG_TransitionPlayerState_o = std::recast<CG_TransitionPlayerState_t>(offsets::CG_TransitionPlayerState);
	CG_SimulateBulletFire_Internal_t CG_SimulateBulletFire_Internal_o = std::recast<CG_SimulateBulletFire_Internal_t>(offsets::CG_SimulateBulletFire_Internal);
	CG_BulletHitEvent_t CG_BulletHitEvent_o = std::recast<CG_BulletHitEvent_t>(offsets::CG_BulletHitEvent);
	CG_CalcEntityLerpPositions_t CG_CalcEntityLerpPositions_o = std::recast<CG_CalcEntityLerpPositions_t>(offsets::CG_CalcEntityLerpPositions);
	SEH_ReadCharFromString_t SEH_ReadCharFromString_o = std::recast<SEH_ReadCharFromString_t>(offsets::SEH_ReadCharFromString);
	Material_GetName_t Material_GetName_o = std::recast<Material_GetName_t>(offsets::Material_GetName);
	Xenon_GetXNAddr_t Xenon_GetXNAddr_o = std::recast<Xenon_GetXNAddr_t>(offsets::Xenon_GetXNAddr);
	GetHostRating_t GetHostRating_o = std::recast<GetHostRating_t>(offsets::GetHostRating);
	Live_GetSkill_t Live_GetSkill_o = std::recast<Live_GetSkill_t>(offsets::Live_GetSkill);
	Steam_GetClientPersonaName_t Steam_GetClientPersonaName_o = std::recast<Steam_GetClientPersonaName_t>(offsets::Steam_GetClientPersonaName);
	CG_AddToTeamChat_t CG_AddToTeamChat_o = std::recast<CG_AddToTeamChat_t>(offsets::CG_AddToTeamChat);
	IN_IsTalkKeyHeld_t IN_IsTalkKeyHeld_o = std::recast<IN_IsTalkKeyHeld_t>(offsets::IN_IsTalkKeyHeld);
	SCR_UpdateScreen_t SCR_UpdateScreen_o = std::recast<SCR_UpdateScreen_t>(offsets::SCR_UpdateScreen);

	void hooks_c::init()
	{
		create_exception_handler();

		niggerware::utils::hook::attach(CG_Draw2D_o, CG_Draw2D_h);
		niggerware::utils::hook::attach(CL_CreateNewCommands_o, CL_CreateNewCommands_h);
		niggerware::utils::hook::attach(CL_WritePacket_o, CL_WritePacket_h);
		niggerware::utils::hook::attach(CG_TransitionPlayerState_o, CG_TransitionPlayerState_h);
		niggerware::utils::hook::attach(CG_SimulateBulletFire_Internal_o, CG_SimulateBulletFire_Internal_h);
		niggerware::utils::hook::attach(CG_BulletHitEvent_o, CG_BulletHitEvent_h);
		niggerware::utils::hook::attach(CG_CalcEntityLerpPositions_o, CG_CalcEntityLerpPositions_h);
		niggerware::utils::hook::attach(SEH_ReadCharFromString_o, SEH_ReadCharFromString_h);
		niggerware::utils::hook::attach(Material_GetName_o, Material_GetName_h);
		niggerware::utils::hook::attach(Xenon_GetXNAddr_o, Xenon_GetXNAddr_h);
		niggerware::utils::hook::attach(GetHostRating_o, GetHostRating_h);
		niggerware::utils::hook::attach(Live_GetSkill_o, Live_GetSkill_h);
		niggerware::utils::hook::attach(Steam_GetClientPersonaName_o, Steam_GetClientPersonaName_h);
		niggerware::utils::hook::attach(CG_AddToTeamChat_o, CG_AddToTeamChat_h);
		niggerware::utils::hook::attach(IN_IsTalkKeyHeld_o, IN_IsTalkKeyHeld_h);
		niggerware::utils::hook::attach(SCR_UpdateScreen_o, SCR_UpdateScreen_h);

		niggerware::utils::misc::attach_console_window(program_name);
	}
	/*
	//=====================================================================================
	*/
	void hooks_c::free()
	{
		destroy_exception_handler();

		niggerware::utils::hook::detach(CG_Draw2D_o, CG_Draw2D_h);
		niggerware::utils::hook::detach(CL_CreateNewCommands_o, CL_CreateNewCommands_h);
		niggerware::utils::hook::detach(CL_WritePacket_o, CL_WritePacket_h);
		niggerware::utils::hook::detach(CG_TransitionPlayerState_o, CG_TransitionPlayerState_h);
		niggerware::utils::hook::detach(CG_SimulateBulletFire_Internal_o, CG_SimulateBulletFire_Internal_h);
		niggerware::utils::hook::detach(CG_BulletHitEvent_o, CG_BulletHitEvent_h);
		niggerware::utils::hook::detach(CG_CalcEntityLerpPositions_o, CG_CalcEntityLerpPositions_h);
		niggerware::utils::hook::detach(SEH_ReadCharFromString_o, SEH_ReadCharFromString_h);
		niggerware::utils::hook::detach(Material_GetName_o, Material_GetName_h);
		niggerware::utils::hook::detach(Xenon_GetXNAddr_o, Xenon_GetXNAddr_h);
		niggerware::utils::hook::detach(GetHostRating_o, GetHostRating_h);
		niggerware::utils::hook::detach(Live_GetSkill_o, Live_GetSkill_h);
		niggerware::utils::hook::detach(Steam_GetClientPersonaName_o, Steam_GetClientPersonaName_h);
		niggerware::utils::hook::detach(CG_AddToTeamChat_o, CG_AddToTeamChat_h);
		niggerware::utils::hook::detach(IN_IsTalkKeyHeld_o, IN_IsTalkKeyHeld_h);
		niggerware::utils::hook::detach(SCR_UpdateScreen_o, SCR_UpdateScreen_h);

		niggerware::utils::misc::detach_console_window();
	}
	/*
	//=====================================================================================
	*/
	void hooks_c::set_user_name(std::string name)
	{
		configs.change_name.current.string = name;
		functions::Cbuf_AddText(niggerware::utils::string::va("userinfo \"\\name\\%s\\xuid\\%s\";", exploits.get_our_name().c_str(), exploits.get_our_xuid_string().c_str()));
	}
	/*
	//=====================================================================================
	*/
	void hooks_c::set_third_person_camera()
	{
		functions::Dvar_FindVar("camera_thirdPerson")->current.enabled = functions::Dvar_FindVar("camera_thirdPerson")->reset.enabled;
		functions::Dvar_FindVar("camera_thirdPersonOffset")->current.vector = functions::Dvar_FindVar("camera_thirdPersonOffset")->reset.vector;
		functions::Dvar_FindVar("camera_thirdPersonCrosshairOffset")->current.value = functions::Dvar_FindVar("camera_thirdPersonCrosshairOffset")->reset.value;
	}
	/*
	//=====================================================================================
	*/
	void hooks_c::set_third_person()
	{
		functions::Dvar_FindVar("cg_thirdPerson")->current.enabled = configs.third_person.current.enabled;
		functions::Dvar_FindVar("cg_thirdPersonRange")->current.value = configs.third_person_range.current.value;
		functions::Dvar_FindVar("cg_thirdPersonAngle")->current.value = 0.0f;
	}
	/*
	//=====================================================================================
	*/
	void hooks_c::set_dvars()
	{
		functions::Dvar_FindVar("cl_maxpackets")->current.integer = 100;
		functions::Dvar_FindVar("ping_default_min")->current.integer = 500;
		functions::Dvar_FindVar("cg_scoreboardPingText")->current.enabled = true;

		functions::Dvar_FindVar("cg_fov")->current.value = configs.field_of_view.current.value;
		functions::Dvar_FindVar("com_maxfps")->current.integer = std::stcast<std::int32_t>(configs.frames_per_second.current.value);
	}
	/*
	//=====================================================================================
	*/
	void CG_Draw2D_h(std::int32_t localnum)
	{
		hooks.sys_value = functions::Sys_GetValue(3);

		if (functions::CL_IsLocalClientInGame() && functions::is_in_game_not_spectating())
		{
			functions::G_ParseHitLocDmgTable();
			lagometer.draw_lagometer();

			target_list.get_information();
			drawing.get_information();

			if (functions::using_vehicle_weapon() > structures::vehicle_weapon_none || !functions::is_player_out_of_ammo())
			{
				aimbot.standard_aim();
			}

			if (functions::using_vehicle_weapon() == structures::vehicle_weapon_none)
			{
				removals.quick_reload();
			}

			drawing.calculate_tracers();
			drawing.calculate_colors();

			removals.no_recoil_visual();
			removals.no_recoil_real();

			removals.no_bob();
			removals.no_flash();
		}

		else
		{
			drawing.tracers.clear();
			sounds.reset();
		}

		host.process();

		CG_Draw2D_o(localnum);
	}
	/*
	//=====================================================================================
	*/
	void CL_CreateNewCommands_h(std::int32_t localnum)
	{
		CL_CreateNewCommands_o(localnum);

		if (functions::CL_IsLocalClientInGame() && functions::is_in_game_not_spectating())
		{
			static std::int32_t backup_angles[3];

			auto old_cmd = structures::get_client_active()->get_user_cmd(structures::get_client_active()->currentCmdNum - 1);
			auto current_cmd = structures::get_client_active()->get_user_cmd(structures::get_client_active()->currentCmdNum);
			auto new_cmd = structures::get_client_active()->get_user_cmd(structures::get_client_active()->currentCmdNum + 1);

			if (hooks.is_air_stuck)
				*current_cmd = *old_cmd;

			*new_cmd = *current_cmd;
			++structures::get_client_active()->currentCmdNum;

			old_cmd->viewAngles[0] = backup_angles[0];
			old_cmd->viewAngles[1] = backup_angles[1];
			old_cmd->viewAngles[2] = backup_angles[2];

			backup_angles[0] = current_cmd->viewAngles[0];
			backup_angles[1] = current_cmd->viewAngles[1];
			backup_angles[2] = current_cmd->viewAngles[2];

			++old_cmd->serverTime;
			--current_cmd->serverTime;

			packets.process_packets(old_cmd, current_cmd, new_cmd);
		}
	}
	/*
	//=====================================================================================
	*/
	void CL_WritePacket_h(std::int32_t localnum)
	{
		auto current_cmd = structures::get_client_active()->get_user_cmd(structures::get_client_active()->currentCmdNum);

		if (functions::CL_IsLocalClientInGame() && functions::is_in_game_not_spectating())
		{
			packets.process_packets(current_cmd);
		}

		if (packets.is_packet_choked(current_cmd))
		{
			CL_WritePacket_o(localnum);
		}
	}
	/*
	//=====================================================================================
	*/
	void CG_TransitionPlayerState_h(std::int32_t localnum, structures::player_state_s* playerstate, structures::trans_player_state_s* transplayerstate)
	{
		if (functions::CL_IsLocalClientInGame() && functions::is_in_game_not_spectating())
		{
			removals.no_flinch_visual(playerstate);
		}

		CG_TransitionPlayerState_o(localnum, playerstate, transplayerstate);
	}
	/*
	//=====================================================================================
	*/
	void CG_SimulateBulletFire_Internal_h(std::int32_t localnum, structures::bullet_fire_params_s* fireparams, std::int32_t weapon, structures::centity_s* attacker, std::int32_t entitynum, ImVec3* tracerstart, bool drawtracer)
	{
		if (functions::CL_IsLocalClientInGame() && functions::is_in_game_not_spectating())
		{
			if (structures::get_cg()->predictedPlayerState.clientNum == fireparams->ignoreEntIndex)
			{
				auto user_cmd = structures::get_client_active()->get_user_cmd(structures::get_client_active()->currentCmdNum);
				auto seed = removals.transform_seed(functions::get_akimbo_mode() > structures::akimbo_mode_none && user_cmd->buttons & functions::get_left_hand_fire_button(), structures::get_cg()->predictedPlayerState.commandTime);

				auto angles = aimbot.aim_state.aim_angles + functions::get_view_angles();
				ImVec3 forward, right, up;

				mathematics.angle_vectors(configs.silent_aim.current.enabled && aimbot.aim_state.is_auto_aiming ? angles : functions::get_view_angles(), &forward, &right, &up);
				removals.bullet_end_pos(&seed, configs.no_spread.current.enabled ? 0.0f : removals.get_weapon_spread(), fireparams->start, &fireparams->end, &fireparams->dir, forward, right, up, functions::get_bullet_range());
			}
		}

		CG_SimulateBulletFire_Internal_o(localnum, fireparams, weapon, attacker, entitynum, tracerstart, drawtracer);
	}
	/*
	//=====================================================================================
	*/
	void CG_BulletHitEvent_h(std::int32_t localnum, std::int32_t sourcenum, std::int32_t targetnum, std::int32_t weapon, ImVec3* start, ImVec3* position, ImVec3* normal, std::int32_t surface, std::int32_t eventnum, char eventparm, std::int32_t contents)
	{
		if (functions::CL_IsLocalClientInGame() && functions::is_in_game_not_spectating())
		{
			if (structures::get_cg()->predictedPlayerState.clientNum == sourcenum && structures::get_centity(targetnum)->nextState.entityType == structures::et_player)
			{
				if (configs.hit_marker_sounds.current.enabled)
				{
					sounds.play_hit_marker_sound();
				}

				if (configs.esp_bullet_tracers.current.enabled)
				{
					drawing_c::tracer_s tracer;
					ImVec3 tracer_start;

					if (functions::is_third_person())
					{
						if (auto dobj_ptr{ functions::Com_GetClientDObj(sourcenum) }; dobj_ptr)
						{
							functions::CG_DObjGetWorldTagPos(&structures::get_centity(sourcenum)->pose, dobj_ptr, functions::GScr_AllocString("tag_flash"), &tracer_start);
						} else return;
					}

					else
					{
						structures::orientation_s orientation;
						auto user_cmd = structures::get_client_active()->get_user_cmd(structures::get_client_active()->currentCmdNum);

						if (functions::CG_GetTagOrientation
						(
							functions::CG_WeaponDObjHandle
							(
								structures::player_hand_index_e(functions::get_akimbo_mode() > structures::akimbo_mode_none && user_cmd->buttons & functions::get_left_hand_fire_button())
							), 
							functions::GScr_AllocString("tag_flash"), 
							&orientation)
						)
						{
							tracer_start = orientation.origin;
						} else return;
					}

					tracer.start_time = std::chrono::high_resolution_clock::now();

					tracer.hit_outline_color = configs.color_tracer_hit_outline.current.color;
					tracer.hit_color = configs.color_tracer_hit.current.color;
					tracer.line_color = configs.color_tracer_line.current.color;

					tracer.hit_outline_alpha = configs.color_tracer_hit_outline.current.color.w;
					tracer.hit_alpha = configs.color_tracer_hit.current.color.w;
					tracer.line_alpha = configs.color_tracer_line.current.color.w;

					tracer.world_start_pos = tracer_start;
					tracer.world_hit_pos = *position;

					drawing.tracers.push_back(tracer);
				}
			}
		}

		CG_BulletHitEvent_o(localnum, sourcenum, targetnum, weapon, start, position, normal, surface, eventnum, eventparm, contents);
	}
	/*
	//=====================================================================================
	*/
	void CG_CalcEntityLerpPositions_h(std::int32_t localnum, structures::centity_s* entity)
	{
		CG_CalcEntityLerpPositions_o(localnum, entity);

		if (functions::CL_IsLocalClientInGame() && functions::is_in_game_not_spectating())
		{
			anti_aim.apply_to_third_person_view(entity);

			if (configs.apply_prediction.current.enabled)
			{
				mathematics.predict_pos(entity);
			}
		}
	}
	/*
	//=====================================================================================
	*/
	std::int32_t SEH_ReadCharFromString_h(const char** a1, std::int32_t a2)
	{
		if (auto pos{ functions::find_invalid_materials(*a1) }; pos != std::string::npos)
		{
			*a1 = invalid_material;
		}

		return SEH_ReadCharFromString_o(a1, a2);
	}
	/*
	//=====================================================================================
	*/
	const char* Material_GetName_h(structures::material_s* material)
	{
		if (material)
		{
			return Material_GetName_o(material);
		}

		return "";
	}
	/*
	//=====================================================================================
	*/
	void* Xenon_GetXNAddr_h()
	{
		niggerware::utils::misc::ipv4_c spoof_ip_address(configs.spoof_ip_address.current.string);

		static auto init_backup = true;
		if (init_backup)
		{
			hooks.real_ip_address.set(structures::get_spoof_ip_address());
			init_backup = false;
		}

		if (spoof_ip_address.is_valid())
		{
			niggerware::utils::memory::copy(structures::get_spoof_ip_address(), spoof_ip_address.get().octets, 4);
		}

		else
		{
			niggerware::utils::memory::copy(structures::get_spoof_ip_address(), hooks.real_ip_address.get().octets, 4);
		}

		return Xenon_GetXNAddr_o();
	}
	/*
	//=====================================================================================
	*/
	std::int32_t GetHostRating_h()
	{
		if (configs.prefer_host_mode.current.integer == configs_c::prefer_host_mode_always)
		{
			return std::numeric_limits<std::int32_t>::max();
		}

		else if (configs.prefer_host_mode.current.integer == configs_c::prefer_host_mode_never)
		{
			return std::numeric_limits<std::int32_t>::min();
		}

		return GetHostRating_o();
	}
	/*
	//=====================================================================================
	*/
	std::int32_t Live_GetSkill_h(std::int32_t a1, std::int32_t a2)
	{
		return 0;
	}
	/*
	//=====================================================================================
	*/
	const char* Steam_GetClientPersonaName_h()
	{
		if (configs.change_name.current.string.empty())
		{
			return Steam_GetClientPersonaName_o();
		}

		else
		{
			return configs.change_name.current.string.c_str();
		}
	}
	/*
	//=====================================================================================
	*/
	void __fastcall CG_AddToTeamChat_h(const char* message)
	{
		if (configs.mock_chat.current.enabled)
		{
			std::string text(message);
			std::string find_say("^7: ^7");
			std::string find_say_team("^7: ^5");

			if (auto pos{ text.find(find_say) }; pos != std::string::npos)
			{
				static auto repeat = true;

				if (repeat)
				{
					if (configs.mock_chat_message.current.string.empty())
						functions::Cbuf_AddText(niggerware::utils::string::va("say \"%s\";", niggerware::utils::string::to_alternating_lower_first(text.substr(pos + find_say.size())).c_str()));

					else
						functions::Cbuf_AddText(niggerware::utils::string::va("say \"%s\";", functions::parse_place_holders(configs.mock_chat_message.current.string).c_str()));
				}

				repeat = !repeat;
			}

			if (auto pos{ text.find(find_say_team) }; pos != std::string::npos)
			{
				static auto repeat = true;

				if (repeat)
				{
					if (configs.mock_chat_message.current.string.empty())
						functions::Cbuf_AddText(niggerware::utils::string::va("say_team \"%s\";", niggerware::utils::string::to_alternating_lower_first(text.substr(pos + find_say_team.size())).c_str()));

					else
						functions::Cbuf_AddText(niggerware::utils::string::va("say_team \"%s\";", functions::parse_place_holders(configs.mock_chat_message.current.string).c_str()));
				}

				repeat = !repeat;
			}
		}

		CG_AddToTeamChat_o(message);
	}
	/*
	//=====================================================================================
	*/
	bool IN_IsTalkKeyHeld_h()
	{
		if (configs.voice_chat_hotkey.current.integer)
		{
			return hooks.is_talk_key_held;
		}

		return IN_IsTalkKeyHeld_o();
	}
	/*
	//=====================================================================================
	*/
	void SCR_UpdateScreen_h()
	{
		shit_list.process();
		black_list.process();

		SCR_UpdateScreen_o();
	}
	/*
	//=====================================================================================
	*/
	void hooks_c::create_exception_handler()
	{
		exception_handler = AddVectoredExceptionHandler(TRUE, exception_handler_thunk.get_thunk());
	}
	/*
	//=====================================================================================
	*/
	void hooks_c::destroy_exception_handler()
	{
		RemoveVectoredExceptionHandler(exception_handler);
	}
	/*
	//=====================================================================================
	*/
	void hooks_c::catch_access_violation(LPCONTEXT context)
	{
		notify::drop
		(
			"Access Violation at: 0x%X\nEax: 0x%X, Ecx: 0x%X\nEdx: 0x%X, Ebx: 0x%X\nEsi: 0x%X, Edi: 0x%X",
			context->Eip,
			context->Eax,
			context->Ecx,
			context->Edx,
			context->Ebx,
			context->Esi,
			context->Edi
		);
	}
	/*
	//=====================================================================================
	*/
	void hooks_c::catch_stack_overflow(LPCONTEXT context)
	{
		notify::drop
		(
			"Stack Overflow at: 0x%X\nEax: 0x%X, Ecx: 0x%X\nEdx: 0x%X, Ebx: 0x%X\nEsi: 0x%X, Edi: 0x%X",
			context->Eip,
			context->Eax,
			context->Ecx,
			context->Edx,
			context->Ebx,
			context->Esi,
			context->Edi
		);
	}
	/*
	//=====================================================================================
	*/
	void hooks_c::catch_stack_invalid(LPCONTEXT context)
	{
		notify::drop
		(
			"Stack Invalid at: 0x%X\nEax: 0x%X, Ecx: 0x%X\nEdx: 0x%X, Ebx: 0x%X\nEsi: 0x%X, Edi: 0x%X",
			context->Eip,
			context->Eax,
			context->Ecx,
			context->Edx,
			context->Ebx,
			context->Esi,
			context->Edi
		);
	}
	/*
	//=====================================================================================
	*/
	LONG hooks_c::VectoredExceptionHandler(LPEXCEPTION_POINTERS ExceptionInfo)
	{
		if (ExceptionInfo->ExceptionRecord->ExceptionCode == EXCEPTION_ACCESS_VIOLATION)
		{
			if (ExceptionInfo->ContextRecord->Eip == offsets::Sys_GetValue_exception)
			{
				ExceptionInfo->ContextRecord->Eip = offsets::Sys_GetValue_jumpto;
				ExceptionInfo->ContextRecord->Eax = std::recast<DWORD>(sys_value);

				return EXCEPTION_CONTINUE_EXECUTION;
			}

			else if (ExceptionInfo->ContextRecord->Eip == offsets::RB_EndTessSurface_exception)
			{
				ExceptionInfo->ContextRecord->Eip = offsets::RB_EndTessSurface_jumpto;

				return EXCEPTION_CONTINUE_EXECUTION;
			}

			else if (ExceptionInfo->ContextRecord->Eip == offsets::XAnimNotetrackExists_exception)
			{
				ExceptionInfo->ContextRecord->Eip = offsets::XAnimNotetrackExists_jumpto;

				return EXCEPTION_CONTINUE_EXECUTION;
			}

			else
			{
				catch_access_violation(ExceptionInfo->ContextRecord);

				return EXCEPTION_CONTINUE_EXECUTION;
			}
		}

		return EXCEPTION_CONTINUE_SEARCH;
	}
}

//=====================================================================================