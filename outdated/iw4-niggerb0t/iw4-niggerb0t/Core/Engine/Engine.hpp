//=====================================================================================

#pragma once

using namespace std::literals;

//=====================================================================================

namespace iw4
{
	constexpr auto program_name = "Niggerb0t";

	const static auto default_ini = niggerware::utils::file::append_to_current_dir(niggerware::utils::string::find_and_erase(program_name, " ") + ".ini");
	const static auto default_log = niggerware::utils::file::append_to_current_dir(niggerware::utils::string::find_and_erase(program_name, " ") + ".log");
	const static auto default_txt = niggerware::utils::file::append_to_current_dir(niggerware::utils::string::find_and_erase(program_name, " ") + ".txt");

	constexpr auto max_clients = 18;
	constexpr auto max_entities = 2048;
	constexpr auto max_sessions = 50;
	
	constexpr auto weapon_count = 1191;
	constexpr auto max_weapons = 1400;
	constexpr auto max_models = 512;
	constexpr auto max_shellshock = 16;
	constexpr auto max_held_weapons = 15;
	constexpr auto max_materials = 48;

	constexpr auto mask_contents = 0x803003;
	constexpr auto mask_bullet_trace = 0x2806831;

	constexpr auto world_entity_num = 2046;

	constexpr auto entity_flag_crouch = 0x4;
	constexpr auto entity_flag_prone = 0x8;
	constexpr auto entity_flag_dead = 0x20;
	constexpr auto entity_flag_mantle = 0x10000;
	constexpr auto entity_flag_zoom = 0x40000;

	constexpr auto other_flag_spectating = 0x800;
	constexpr auto other_flag_isingame = 0x1000;

	constexpr auto pi_double = std::stcast<std::float_t>(M_PI) * 2.0f;
	constexpr auto pi_half = std::stcast<std::float_t>(M_PI) / 2.0f;

	constexpr auto oob_flag = "ÿÿÿÿ";

	constexpr auto oob_relay = "relay";
	constexpr auto oob_loadingnewmap = "loadingnewmap";
	constexpr auto oob_playlistisold = "playlistIsOld";

	constexpr auto oob = "endparty";
	constexpr auto oob_vt = "vt";

	constexpr auto oob_joinparty = "joinParty";
	constexpr auto oob_vulnerable = "vulnerable";
	constexpr auto oob_backdoor = "backdoor";

	constexpr auto oob_echo_requestowner = "echo requestowner";
	constexpr auto oob_requestowner = "requestowner";

	constexpr auto oob_whitelist = "whitelist %i %i";
	constexpr auto oob_blacklist = "blacklist %i";
	constexpr auto oob_forcespawn = "forcespawn %i";

	constexpr auto oob_kill = "kill %i";
	constexpr auto oob_blame = "blame %i";

	constexpr auto oob_mstart = "mstart";
	constexpr auto oob_requeststats = "requeststats";

	constexpr auto oob_error = "error";
	constexpr auto oob_print = "print";
	constexpr auto oob_echo = "echo";
	constexpr auto oob_hping = "hping";
	constexpr auto oob_hpong = "hpong";
	constexpr auto oob_ident = "ident";

	constexpr auto svcmd_crash_K = "K -123456789 123456789";

	constexpr auto invalid_material = "^1[PROTECTION] ^7Material crash blocked!";

	constexpr auto ph_attacker = "%a";
	constexpr auto ph_victim = "%v";
	constexpr auto ph_ip = "%ip";
	constexpr auto ph_crash = "%c";
	constexpr auto ph_weapon_name = "%w";

	constexpr auto ph_newline_char = "%n";
	constexpr auto ph_tab_char = "%t";
	constexpr auto ph_hex_value = "%x";
	constexpr auto ph_random_color = "%r";

	constexpr auto convert_to_meters(std::float_t a) { return a / 55.0f; }
	constexpr auto convert_to_feet(std::float_t a) { return convert_to_meters(a) * 3.281f; }
	constexpr auto byte_to_float(std::float_t a) { return a / 255.0f; }
	constexpr auto float_to_byte(std::float_t a) { return a * 255.0f; }
	constexpr auto get_sign(std::float_t a) { return a ? ((*std::recast<std::int32_t*>(&a) >> 31) | 1) : 0; }
	constexpr auto degrees_to_radians(std::float_t a) { return a * (std::stcast<std::float_t>(M_PI) / 180.0f); }
	constexpr auto radians_to_degrees(std::float_t a) { return a * (180.0f / std::stcast<std::float_t>(M_PI)); }
	constexpr auto angle_to_short(std::float_t a) { return std::stcast<std::int32_t>(a * (65536 / 360.0f)) & 65535; }
	constexpr auto short_to_angle(std::int32_t a) { return std::stcast<std::float_t>(a * (360.0f / 65536)); }
	constexpr auto angle_normalize(std::float_t a) { return short_to_angle(angle_to_short(a)); }
	constexpr auto angle_compare_180(std::float_t a) { return (a < 90.0f && a > -90.0f) || (a > 270.0f || a < -270.0f); }

	constexpr auto low_dword(std::uint64_t ll) { return std::stcast<std::uint32_t>(ll & 0xFFFFFFFF); }
	constexpr auto high_dword(std::uint64_t ll) { return std::stcast<std::uint32_t>((ll >> 32) & 0xFFFFFFFF); }

	constexpr auto low_word(std::uint32_t l) { return std::stcast<std::uint16_t>(l & 0xFFFF); }
	constexpr auto high_word(std::uint32_t l) { return std::stcast<std::uint16_t>((l >> 16) & 0xFFFF); }

	constexpr auto low_byte(std::uint32_t l) { return std::stcast<std::uint8_t>(l & 0xFFFFFF); }
	constexpr auto high_byte(std::uint32_t l) { return std::stcast<std::uint8_t>((l >> 24) & 0xFFFFFF); }

	constexpr auto low_byte(std::uint16_t h) { return std::stcast<std::uint8_t>(h & 0xFF); }
	constexpr auto high_byte(std::uint16_t h) { return std::stcast<std::uint8_t>((h >> 8) & 0xFF); }

	namespace offsets
	{
		constexpr auto dx_ptr = 0x6664C60;
		constexpr auto hWnd = 0x642E218;
		constexpr auto MainWndProc = 0x5CC9F0;
		constexpr auto SCR_UpdateScreen = 0x4CB280;
		constexpr auto CG_Draw2D = 0x488460;
		constexpr auto BG_WeaponFireRecoil = 0x479F60;
		constexpr auto CG_PredictPlayerState = 0x4A2A70;
		constexpr auto CL_CreateNewCMD = 0x4C07B0;
		constexpr auto CL_CreateNewCommands = 0x4C08F0;
		constexpr auto CL_WritePacket = 0x4C0A10;
		constexpr auto CG_TransitionPlayerState = 0x4A0D90;
		constexpr auto BG_CalculateViewMovement_Angles = 0x47CAE0;
		constexpr auto BG_CalculateViewMovement_Angles_DamageKick = 0x47C540;
		constexpr auto BG_CalculateViewMovement_Angles_Idle = 0x47C6F0;
		constexpr auto BG_CalculateViewMovement_Angles_Bob = 0x47C860;
		constexpr auto BG_CalculateViewMovement_Angles_AdsBob = 0x47CA20;
		constexpr auto CG_SimulateBulletFire_Internal = 0x4B8A40;
		constexpr auto CG_BulletHitEvent = 0x4B8690;
		constexpr auto CG_InterpolateEntityPosition = 0x48D410;
		constexpr auto CG_CalcEntityLerpPositions = 0x48E870;
		constexpr auto CG_DrawActiveFrame = 0x4B0BF0;
		constexpr auto CG_ReadNextSnapshot = 0x4A8F10;
		constexpr auto UI_OpenMenu = 0x59DF10;
		constexpr auto Menus_OpenByName = 0x5ADA30;
		constexpr auto LiveStorage_FetchPlaylists = 0x5CADA0;
		constexpr auto CG_TranslateHudElemMessage = 0x492A30;
		constexpr auto SEH_LocalizeTextMessage = 0x591CF0;
		constexpr auto CG_GameMessage = 0x497600;
		constexpr auto CG_BoldGameMessage = 0x497630;
		constexpr auto CG_MapRestart = 0x4A7690;
		constexpr auto ClientCommand = 0x526280;
		constexpr auto ClientEndFrame = 0x51DEC0;
		constexpr auto SEH_ReadCharFromString = 0x5922B0;
		constexpr auto SEH_GetLocalizedTokenReference = 0x591C40;
		constexpr auto R_AddCmdDrawText = 0x4113D0;
		constexpr auto R_AddCmdDrawTextWithEffects = 0x411660;
		constexpr auto R_TextureFromCodeError = 0x688880;
		constexpr auto R_SetupPass_jnz = 0x451A4B;
		constexpr auto R_SetupPass_retn = 0x451A4D;
		constexpr auto R_SetupPassPerObjectArgs_jnz = 0x451478;
		constexpr auto R_SetupPassPerObjectArgs_retn = 0x45147A;
		constexpr auto BG_GetWeaponDef = 0x479510;
		constexpr auto BG_GetWeaponCompleteDef = 0x479520;
		constexpr auto BG_GetWeaponName = 0x479530;
		constexpr auto Xenon_GetXNAddr = 0x5C72F0;
		constexpr auto GetHostRating = 0x4C8C10;
		constexpr auto Live_GetSkill = 0x5CABC0;
		constexpr auto Steam_GetClientPersonaName = 0x627500;
		constexpr auto Steam_HasDLC = 0x627450;
		constexpr auto CG_AddToTeamChat = 0x4A6680;
		constexpr auto IN_IsTalkKeyHeld = 0x4BF840;
		constexpr auto XAnimNotetrackExists_exception = 0x5D3710;
		constexpr auto XAnimNotetrackExists_jumpto = 0x5D3721;
		constexpr auto CG_Obituary = 0x48F2F0;
		constexpr auto Info_SetValueForKey = 0x5C2460;
		constexpr auto Com_Error = 0x56A0C0;
		constexpr auto va = 0x5C1F80;
		constexpr auto Cbuf_AddText = 0x563D10;
		constexpr auto Cbuf_AddCall = 0x563DC0;
		constexpr auto CL_AddReliableCommand = 0x4C2E40;
		constexpr auto R_EndFrame = 0x412130;
		constexpr auto R_EndFrame_call = 0x4CB268;
		constexpr auto G_Glass_Update = 0x528F90;
		constexpr auto G_Glass_Update_call = 0x52FD19;
		constexpr auto Com_Frame_Try_Block_Function = 0x56B0D0;
		constexpr auto Com_Frame_Try_Block_Function_call = 0x56B4CF;
		constexpr auto MSG_ReadStringLine_recv = 0x4C7758;
		constexpr auto MSG_ReadStringLine_reliable_recv = 0x4C77B3;
		constexpr auto CL_Netchan_Transmit = 0x4C94C0;
		constexpr auto Sys_SendPacket = 0x5C9930;
		constexpr auto Sys_GetPacket = 0x5C9760;
		constexpr auto CL_DispatchConnectionlessPacket = 0x4C6B20;
		constexpr auto CG_SelectWeaponIndex = 0x4B6CC0;
		constexpr auto CL_GetConfigString = 0x4BBFC0;
		constexpr auto CG_ServerCommand = 0x4A77F0;
		constexpr auto RB_SetTessTechnique = 0x429CF0;
		constexpr auto RB_EndTessSurface_exception = 0x429B7B;
		constexpr auto RB_EndTessSurface_jumpto = 0x429CE5;
		constexpr auto CL_HandleRelayPacket = 0x4C49F9;
		constexpr auto PartyHost_HandleJoinPartyRequest = 0x4DB248;
		constexpr auto CL_CGameNeedsServerCommand = 0x4BD1DA;
		constexpr auto CL_ConfigstringModified = 0x4BCFD3;
		constexpr auto SV_ExecuteClientMessage = 0x5870E0;
		constexpr auto CG_ServerCommand_case_A = 0x4A7AEC;
		constexpr auto CG_ServerCommand_case_B = 0x4A7AFB;
		constexpr auto CG_ServerCommand_case_J = 0x4A72E0;
		constexpr auto CG_ServerCommand_case_K_argv_1 = 0x4A7D65;
		constexpr auto CG_ServerCommand_case_K_argv_2 = 0x4A7D54;
		constexpr auto CG_ServerCommand_case_b_argv_1 = 0x4A5044;
		constexpr auto CG_ServerCommand_case_b_argv_5 = 0x4A5189;
		constexpr auto CG_ServerCommand_case_n_argv_1 = 0x4A7AA9;
		constexpr auto CG_ServerCommand_case_n_argv_2 = 0x4A7A98;
		constexpr auto CG_ServerCommand_case_q = 0x4A6853;
		constexpr auto CG_ServerCommand_case_s_argv_1 = 0x4A7BB6;
		constexpr auto CG_ServerCommand_case_t_argv_0 = 0x4BD22C;
		constexpr auto CG_ServerCommand_case_t_argv_1 = 0x4BD244;
		constexpr auto CG_ServerCommand_case_u = 0x4A6992;
		constexpr auto Com_Error_crash_1 = 0x5B220F;
		constexpr auto Com_Error_crash_2 = 0x5B225D;
		constexpr auto Com_Error_crash_3 = 0x5B22FB;
		constexpr auto Com_Error_kick_1 = 0x491A1B;
		constexpr auto Com_Error_kick_2 = 0x4BD231;
		constexpr auto Com_Error_kick_3 = 0x4C2E61;
		constexpr auto Com_Error_kick_4 = 0x4C4111;
		constexpr auto Com_Error_kick_5 = 0x4C4171;
		constexpr auto Com_Error_kick_6 = 0x4C49C6;
		constexpr auto Com_Error_kick_7 = 0x4C7455;
		constexpr auto Cmd_TokenizeString = 0x564350;
		constexpr auto Cmd_EndTokenizedString = 0x564380;
		constexpr auto CL_DisconnectError = 0x4C47D0;
		constexpr auto CL_DisconnectPacket_retn = 0x4C49B6;
		constexpr auto CL_CGameNeedsServerCommand_retn = 0x4BD249;
		constexpr auto SV_PacketEvent_call = 0x58AD5C;
		constexpr auto SV_PacketEvent_retn = 0x58AD61;
		constexpr auto CL_PacketEvent_call = 0x4C79C3;
		constexpr auto CL_PacketEvent_retn = 0x4C79C8;
		constexpr auto LiveStorage_ResetStats = 0x5678E0;
		constexpr auto LiveStorage_StatsWriteNeeded = 0x566D30;
		constexpr auto LiveStorage_UploadStats = 0x5CAB20;
		constexpr auto CL_CanWeConnectToClient = 0x4CB520;
		constexpr auto MSG_Init = 0x56FA70;
		constexpr auto MSG_WriteString = 0x56FF60;
		constexpr auto MSG_WriteData = 0x56FE30;
		constexpr auto MSG_WriteByte = 0x56FDE0;
		constexpr auto MSG_WriteInt64 = 0x56FF10;
		constexpr auto MSG_WriteLong = 0x56FEC0;
		constexpr auto MSG_ReadBigString = 0x5703D0;
		constexpr auto MSG_ReadStringLine = 0x570430;
		constexpr auto MSG_ReadString = 0x570380;
		constexpr auto MSG_ReadBits = 0x491DE0;
		constexpr auto MSG_ReadLong = 0x5702C0;
		constexpr auto LargeLocal_ctor = 0x5B8220;
		constexpr auto LargeLocal_dtor = 0x5B8260;
		constexpr auto LargeLocal_GetBuf = 0x5B82A0;
		constexpr auto Live_GetPlayerAddr = 0x621C90;
		constexpr auto NetadrToSockadr = 0x5B8630;
		constexpr auto SockadrToNetadr = 0x5B86D0;
		constexpr auto NET_IPSocket = 0x5C9B40;
		constexpr auto NET_StringToAdr = 0x573600;
		constexpr auto NET_CompareAdr = 0x572FD0;
		constexpr auto NET_OutOfBandData = 0x5734C0;
		constexpr auto NET_OutOfBandPrint = 0x573400;
		constexpr auto CL_SendPeerData = 0x4CBC80;
		constexpr auto CL_SendBandwidthTestPacketMsg = 0x4C8A00;
		constexpr auto CL_GetXuidForLocalClient = 0x4C2E30;
		constexpr auto XUIDToString = 0x573760;
		constexpr auto Int64ToString = 0x573700;
		constexpr auto Steam_GetUid = 0x627730;
		constexpr auto Live_GetXuid = 0x5C7190;
		constexpr auto Live_GetLocalClientXuidString = 0x5C71B0;
		constexpr auto Live_GetOurClientNum = 0x5C74F0;
		constexpr auto Live_GetCurrentSession = 0x5C7160;
		constexpr auto Live_MPAcceptInvite = 0x5C7E50;
		constexpr auto Party_FindMemberByXUID = 0x4D28C0;
		constexpr auto Party_FindMember = 0x4D2CC0;
		constexpr auto Session_HostNum = 0x621D50;
		constexpr auto Party_AreWeHost = 0x4D3760;
		constexpr auto Session_IsHost = 0x621CF0;
		constexpr auto Session_IsUserRegistered = 0x621340;
		constexpr auto Session_CountTotalSlots = 0x621320;
		constexpr auto Session_CountTotalSlots_call = 0x4D766B;
		constexpr auto PartyHost_SendPingMsg = 0x4D8690;
		constexpr auto PartyHost_StartMatch = 0x4D7550;
		constexpr auto GetProtocolVersion = 0x5BB7C0;
		constexpr auto Playlist_GetVersionNumber = 0x5A1FC0;
		constexpr auto Dvar_FindVar = 0x5BCF30;
		constexpr auto Sys_Error_retn_1 = 0x56A0F2;
		constexpr auto Sys_Error_retn_2 = 0x56A11C;
		constexpr auto Sys_Error_retn_3 = 0x56B538;
		constexpr auto Sys_GetValue = 0x576760;
		constexpr auto Sys_GetValue_exception = 0x576779;
		constexpr auto Sys_GetValue_jumpto = 0x57677C;
		constexpr auto Sys_Milliseconds = 0x5CA750;
		constexpr auto SV_FastRestart = 0x5853E0;
		constexpr auto SV_MigrationStart = 0x58C7F0;
		constexpr auto UI_Map = 0x59BE70;
		constexpr auto SV_KickClientNum = 0x585540;
		constexpr auto SV_GameDropClient = 0x5884D0;
		constexpr auto SV_DropClient = 0x585E30;
		constexpr auto SV_GameSendServerCommand = 0x588480;
		constexpr auto Com_Quit_f = 0x56A2D0;
		constexpr auto CL_startSingleplayer_f = 0x4C5060;
		constexpr auto SV_GetGuid = 0x588BB0;
		constexpr auto player_die = 0x526A00;
		constexpr auto Scr_PlayerKilled = 0x547DC0;
		constexpr auto G_Damage = 0x526ED0;
		constexpr auto G_Say = 0x5260E0;
		constexpr auto G_GetWeaponIndexForName = 0x550AD0;
		constexpr auto G_GivePlayerWeapon = 0x550ED0;
		constexpr auto G_TakePlayerWeapon = 0x550D90;
		constexpr auto Add_Ammo = 0x52B530;
		constexpr auto G_ModelIndex = 0x54D870;
		constexpr auto G_ModelName = 0x54D990;
		constexpr auto G_SetModel = 0x54DDB0;
		constexpr auto CL_IsLocalClientInGame = 0x4C4EA0;
		constexpr auto CL_IsCgameInitialized = 0x4BCC40;
		constexpr auto CG_GetPlayerViewOrigin = 0x4B4480;
		constexpr auto Com_GetClientDObj = 0x56B8E0;
		constexpr auto CG_WeaponDObjHandle = 0x4B2E20;
		constexpr auto CG_DObjGetWorldTagPos = 0x48E720;
		constexpr auto CG_DObjGetWorldTagMatrix = 0x48E590;
		constexpr auto GScr_AllocString = 0x539B50;
		constexpr auto CG_GetBoneIndex = 0x48F760;
		constexpr auto FX_GetBoneOrientation = 0x5173F0;
		constexpr auto CG_GetDObjOrientation = 0x497520;
		constexpr auto XModelGetBounds = 0x5DB010;
		constexpr auto DObjPhysicsGetBounds = 0x5CD8E0;
		constexpr auto DObjGetVisibleBounds = 0x5CD910;
		constexpr auto CG_BulletTrace = 0x4B4520;
		constexpr auto CG_LocationalTrace = 0x4BB120;
		constexpr auto CG_TraceCapsule = 0x4BB150;
		constexpr auto CG_IsPlayerReloading = 0x4B2710;
		constexpr auto CG_GetPlayerClipAmmoCount = 0x49FC10;
		constexpr auto CG_GetPlayerWeaponAmmoStock = 0x47D4C0;
		constexpr auto BG_GetClipSize = 0x47A540;
		constexpr auto CG_CycleWeapon = 0x4B9C20;
		constexpr auto CG_TeamColor = 0x48BF90;
		constexpr auto Trace_GetEntityHitId = 0x55D550;
		constexpr auto BG_GetSurfacePenetrationDepth = 0x479430;
		constexpr auto BG_HasPerk = 0x45FAE0;
		constexpr auto BG_AdvanceTrace = 0x479A80;
		constexpr auto CL_SetADS = 0x4BCB40;
		constexpr auto CL_SetStance = 0x4BF7E0;
		constexpr auto ScrPlace_GetActivePlacement = 0x4DF860;
		constexpr auto CG_WorldPosToScreenPosReal = 0x48BF30;
		constexpr auto UI_DrawHandlePic = 0x592450;
		constexpr auto CL_DrawStretchPic = 0x4BC1B0;
		constexpr auto CL_AddMessageIcon = 0x4BE910;
		constexpr auto Material_RegisterHandle = 0x40FD60;
		constexpr auto Material_GetName = 0x5B96F0;
		constexpr auto CL_GetSnapshot = 0x4BBB90;
		constexpr auto BG_EvaluateTrajectory = 0x4690C0;
		constexpr auto CL_SetFOVSensitivityScale = 0x4BBE50;
		constexpr auto CL_SetUserCmdAimValues = 0x4BBDB0;
		constexpr auto BG_AssertOffhandIndexOrNone = 0x5467C0;
		constexpr auto CL_SetUserCmdWeapons = 0x4BBD90;
		constexpr auto CL_SetExtraButtons = 0x4BBE60;
		constexpr auto BG_srand = 0x472230;
		constexpr auto BG_random = 0x4709E0;
		constexpr auto BG_GetSpreadForWeapon = 0x47A1A0;
		constexpr auto BG_GetViewmodelWeaponIndex = 0x4795C0;
		constexpr auto BG_GetPrimaryIfAltIsNotWeapon = 0x4795F0;
		constexpr auto CG_ShouldSimulateBulletFire = 0x4B47A0;
		constexpr auto BG_WeaponBulletFire_GetMethodOfDeath = 0x47AC30;
		constexpr auto BG_WeaponBulletFire_ShouldSpread = 0x47A7A0;
		constexpr auto UI_SafeTranslateString = 0x59DB60;
		constexpr auto UI_SetActiveMenu = 0x59D470;
		constexpr auto Bullet_GetDamage = 0x5199B0;
		constexpr auto G_ParseHitLocDmgTable = 0x5263F0;
		constexpr auto G_GetWeaponHitLocationMultiplier = 0x526C40;
		constexpr auto SV_AddTestClient = 0x588280;
		constexpr auto SV_IsTestClient = 0x587360;
		constexpr auto Scr_AddString = 0x581100;
		constexpr auto Scr_Notify = 0x54AE70;
		constexpr auto SL_ConvertToString = 0x579AF0;
		constexpr auto SL_GetString = 0x57A4A0;
		constexpr auto DL_GetHTTPFileToDisk = 0x56B7D0;
		constexpr auto TaskManager_GetOpenTaskSlot = 0x568580;
		constexpr auto TaskManager_ClearTask = 0x5685C0;
		constexpr auto PlaylistDownloadCallback = 0x5CAD40;
		constexpr auto GetLeanFraction = 0x5C29F0;
		constexpr auto AngleNormalize180 = 0x45FA50;
		constexpr auto storageTasks = 0x1B89BB8;
		constexpr auto overlappedTasks = 0x6427E78;
		constexpr auto menu_response = 0x1B6AB60;
		constexpr auto walk_speed = 0x51D67A;
		constexpr auto jump_height = 0x67EC88;
		constexpr auto jump_ladder_push_vel = 0x6F2238;
		constexpr auto force_start_match = 0x4C51E6;
		constexpr auto bullet_range = 0x68F3E4;
		constexpr auto bounds_origin = 0x6ABAA0;
		constexpr auto cg = 0x8A0ED0;
		constexpr auto cgs = 0x89D420;
		constexpr auto centity = 0x9A4110;
		constexpr auto gentity = 0x194B9D0;
		constexpr auto gclient = 0x1B0E1C0;
		constexpr auto client_info = 0x9978E0;
		constexpr auto client_active = 0xBC4518;
		constexpr auto client_static = 0xB17468;
		constexpr auto client_base = 0x3172088;
		constexpr auto client_array = 0x3172090;
		constexpr auto BG_WeaponFireRecoil_jz = 0x4B9FCB;
		constexpr auto weapon_def_pool = 0x86F9F0;
		constexpr auto weapon_complete_def_pool = 0x86CE20;
		constexpr auto shellshock_parms_pool = 0x86A428;
		constexpr auto player_stats = 0x1B8B7E8;
		constexpr auto players_kb = 0xAB2B98;
		constexpr auto cmd_args = 0x1B74148;
		constexpr auto sv_cmd_args = 0x1B87210;
		constexpr auto subdir = 0x6D6A6C;
		constexpr auto xuid_spoof_1 = 0x4D0E81;
		constexpr auto xuid_spoof_2 = 0x4D146E;
		constexpr auto spoof_ip_address = 0x6466898;
		constexpr auto host_ip_address = 0xAF6028;
		constexpr auto party_data = 0x10F5A98;
		constexpr auto lobby_data = 0x10F9268;
		constexpr auto connection_state = 0xBC43C0;
		constexpr auto g_steamInitialized = 0x66547A8;
		constexpr auto g_shouldWeHost = 0x6427E66;
		constexpr auto g_natType = 0x85CCC0;
		constexpr auto g_acceptingInvite = 0x6428E9C;
		constexpr auto QoSinfoArray = 0x66475C8;
		constexpr auto mouse_input = 0x6427DBD;
		constexpr auto client_ui_active = 0xBC3878;
		constexpr auto socksBuf = 0x642C5B8;
		constexpr auto socksRelayAddr = 0x642C550;

		constexpr auto connect_bot_ptr = 0x5882F6;
		constexpr auto connect_bot_str = 0x6A76B0;

		constexpr auto memcpy = 0x65CF50;
		constexpr auto memset = 0x65CED0;
		constexpr auto sprintf = 0x65E697;
		constexpr auto getcwd = 0x661254;

		constexpr auto iat_VirtualAlloc = 0x67D1E4;
		constexpr auto iat_VirtualFree = 0x67D1E8;
		constexpr auto iat_VirtualQuery = 0x67D06C;
		constexpr auto iat_GetModuleHandleA = 0x67D1FC;
		constexpr auto iat_GetProcAddress = 0x67D210;
		constexpr auto iat_ShellExecuteA = 0x67D278;
		constexpr auto iat_LoadLibraryA = 0x67D11C;
		constexpr auto iat_FreeLibrary = 0x67D120;
		constexpr auto iat_MessageBoxA = 0x67D350;
		constexpr auto iat_SystemParametersInfoA = 0x67D338;
		constexpr auto iat_CreateFileA = 0x67D1EC;
		constexpr auto iat_DeleteFileA = 0x67D24C;
		constexpr auto iat_ReadFile = 0x67D244;
		constexpr auto iat_WriteFile = 0x67D240;
		constexpr auto iat_CloseHandle = 0x67D190;
		constexpr auto iat_GetCurrentDirectoryA = 0x67D268;
		constexpr auto iat_CreateThread = 0x67D1D0;

		constexpr auto string_endround = 0x73ED54;
		constexpr auto string_open = 0x6AB166;
		constexpr auto string_cmd = 0x6EF94D;
		constexpr auto string_vulnerable = 0x85A1FD;
		constexpr auto string_steamid = 0x690ACC;
		constexpr auto string_derank = 0x68C7F9;
		constexpr auto string_kernel32dll = 0x6F4C52;
		constexpr auto string_advapi32dll = 0x6F50D2;
		constexpr auto string_user32dll = 0x6F5010;

		constexpr auto DrawIndexedPrimitive_1 = 0x45E2E0;
		constexpr auto DrawIndexedPrimitive_2 = 0x4573B6;
		constexpr auto DrawIndexedPrimitive_3 = 0x45C9D6;
		constexpr auto DrawIndexedPrimitive_4 = 0x458AED;
		constexpr auto DrawIndexedPrimitive_5 = 0x456469;
	}

	namespace structures
	{
		enum privilege_e
		{
			se_create_token = 1,
			se_assign_primary_token,
			se_lock_memory,
			se_increase_quota,
			se_unsolicited_input,
			se_machine_account,
			se_tcb,
			se_security,
			se_take_ownership,
			se_load_driver,
			se_system_profile,
			se_systemtime,
			se_profile_single_process,
			se_increase_base_priority,
			se_create_pagefile,
			se_create_permanent,
			se_backup,
			se_restore,
			se_shutdown,
			se_debug,
			se_audit,
			se_system_environment,
			se_change_notify,
			se_remote_shutdown,
			se_undock,
			se_sync_agent,
			se_enable_delegation,
			se_manage_volume,
			se_impersonate,
			se_create_global,
			se_trusted_cred_man_access,
			se_relabel,
			se_increase_working_set,
			se_time_zone,
			se_create_symbolic_link
		};
		/*
		//=====================================================================================
		*/
		enum harderror_response_option_e
		{
			option_abort_retry_ignore,
			option_ok,
			option_ok_cancel,
			option_retry_cancel,
			option_yes_no,
			option_yes_no_cancel,
			option_shutdown_system
		};
		/*
		//=====================================================================================
		*/
		enum button_bits_e
		{
			cmd_button_attack = 0x1,
			cmd_button_sprint = 0x2,
			cmd_button_melee = 0x4,
			cmd_button_activate = 0x8,
			cmd_button_reload = 0x10,
			cmd_button_use_reload = 0x20,
			cmd_button_prone = 0x100,
			cmd_button_crouch = 0x200,
			cmd_button_up = 0x400,
			cmd_button_ads = 0x800,
			cmd_button_down = 0x1000,
			cmd_button_breath = 0x2000,
			cmd_button_frag = 0x4000,
			cmd_button_offhand_secondary = 0x8000,
			cmd_button_throw = 0x80000,
		};
		/*
		//=====================================================================================
		*/
		enum error_parm_e
		{
			err_fatal,
			err_drop,
			err_serverdisconnect,
			err_disconnect,
			err_script,
			err_script_drop,
			err_localization,
			err_maploaderrorsummary,
			err_max
		};
		/*
		//=====================================================================================
		*/
		enum msg_loc_err_type_e
		{
			locmsg_safe,
			locmsg_noerr,
		};
		/*
		//=====================================================================================
		*/
		enum svs_cmd_type_e
		{
			sv_cmd_can_ignore,
			sv_cmd_reliable,
			sv_cmd_max
		};
		/*
		//=====================================================================================
		*/
		enum team_index_e
		{
			team_free,
			team_axis,
			team_allies,
			team_spectator,
			team_max
		};
		/*
		//=====================================================================================
		*/
		enum trace_hit_type_e
		{
			trace_hittype_none,
			trace_hittype_entity,
			trace_hittype_dynent_model,
			trace_hittype_dynent_brush,
			trace_hittype_glass,
			trace_hittype_max
		};
		/*
		//=====================================================================================
		*/
		enum penetrate_type_e
		{
			penetrate_type_none,
			penetrate_type_small,
			penetrate_type_medium,
			penetrate_type_large,
			penetrate_type_max
		};
		/*
		//=====================================================================================
		*/
		enum weapon_type_e
		{
			weaptype_none,
			weaptype_bullet,
			weaptype_grenade,
			weaptype_projectile,
			weaptype_riotshield,
			weaptype_max
		};
		/*
		//=====================================================================================
		*/
		enum weapon_class_e
		{
			weapclass_rifle,
			weapclass_sniper,
			weapclass_mg,
			weapclass_smg,
			weapclass_spread,
			weapclass_pistol,
			weapclass_grenade,
			weapclass_rocketlauncher,
			weapclass_turret,
			weapclass_throwingknife,
			weapclass_non_player,
			weapclass_item,
			weapclass_max
		};
		/*
		//=====================================================================================
		*/
		enum weapon_fire_type_e
		{
			weapon_firetype_fullauto,
			weapon_firetype_singleshot,
			weapon_firetype_burstfire_2,
			weapon_firetype_burstfire_3,
			weapon_firetype_burstfire_4,
			weapon_firetype_doublebarrel,
			weapon_firetype_max
		};
		/*
		//=====================================================================================
		*/
		enum weap_overlay_reticle_e
		{
			weapoverlayreticle_none,
			weapoverlayreticle_crosshair,
			weapoverlayreticle_num,
		};
		/*
		//=====================================================================================
		*/
		enum weapon_icon_ratio_type_e
		{
			weapon_icon_ratio_1to1,
			weapon_icon_ratio_2to1,
			weapon_icon_ratio_4to1,
			weapon_icon_ratio_count,
		};
		/*
		//=====================================================================================
		*/
		enum means_of_death_e
		{
			mod_unknown,
			mod_pistol_bullet,
			mod_rifle_bullet,
			mod_explosive_bullet,
			mod_grenade,
			mod_grenade_splash,
			mod_projectile,
			mod_projectile_splash,
			mod_melee,
			mod_head_shot,
			mod_crush,
			mod_falling,
			mod_suicide,
			mod_trigger_hurt,
			mod_explosive,
			mod_impact,
			mod_max,
		};
		/*
		//=====================================================================================
		*/
		enum entity_type_e
		{
			et_general,
			et_player,
			et_player_corpse,
			et_item,
			et_missile,
			et_invisible,
			et_scriptmover,
			et_sound_blend,
			et_fx,
			et_loop_fx,
			et_primary_light,
			et_turret,
			et_helicopter,
			et_plane,
			et_vehicle,
			et_vehicle_collmap,
			et_vehicle_corpse,
			et_vehicle_spawner,
			et_max
		};
		/*
		//=====================================================================================
		*/
		enum nat_type_e
		{
			bd_nat_unknown,
			bd_nat_open,
			bd_nat_moderate,
			bd_nat_strict,
			bd_nat_max
		};
		/*
		//=====================================================================================
		*/
		enum player_hand_index_e
		{
			weapon_hand_right,
			weapon_hand_left,
			weapon_hand_max
		};
		/*
		//=====================================================================================
		*/
		enum stance_state_e
		{
			cl_stance_stand = 0x0,
			cl_stance_crouch = 0x1,
			cl_stance_prone = 0x2,
		};
		/*
		//=====================================================================================
		*/
		enum demo_type_e
		{
			demo_type_none,
			demo_type_client,
			demo_type_server,
			demo_type_max
		};
		/*
		//=====================================================================================
		*/
		enum cube_map_shot_e
		{
			cubemapshot_none,
			cubemapshot_right,
			cubemapshot_left,
			cubemapshot_back,
			cubemapshot_front,
			cubemapshot_up,
			cubemapshot_down,
			cubemapshot_max
		};
		/*
		//=====================================================================================
		*/
		enum riot_shield_held_e
		{
			riotshield_held_none,
			riotshield_held_primary,
			riotshield_held_secondary,
			riotshield_held_both,
			riotshield_held_max
		};
		/*
		//=====================================================================================
		*/
		enum vehicle_weapon_e
		{
			vehicle_weapon_none,
			vehicle_weapon_killstreak,
			vehicle_weapon_predator,
			vehicle_weapon_max
		};
		/*
		//=====================================================================================
		*/
		enum akimbo_mode_e
		{
			akimbo_mode_none,
			akimbo_mode_normal,
			akimbo_mode_flipped,
			akimbo_mode_max
		};
		/*
		//=====================================================================================
		*/
		enum bone_index_e
		{
			bone_helmet,
			bone_head,
			bone_neck,
			bone_spine_4,
			bone_upper_spine,
			bone_lower_spine,
			bone_main_root,
			bone_left_clavicle,
			bone_right_clavicle,
			bone_left_shoulder,
			bone_right_shoulder,
			bone_left_hip,
			bone_right_hip,
			bone_left_elbow,
			bone_right_elbow,
			bone_left_knee,
			bone_right_knee,
			bone_left_ankle,
			bone_right_ankle,
			bone_left_wrist,
			bone_right_wrist,
			bone_left_ball,
			bone_right_ball,
			bone_max
		};
		/*
		//=====================================================================================
		*/
		enum map_names_e
		{
			map_name_invasion,
			map_name_highrise,
			map_name_karachi,
			map_name_skidrow,
			map_name_favela,
			map_name_quarry,
			map_name_wasteland,
			map_name_derail,
			map_name_sub_base,
			map_name_underpass,
			map_name_estate,
			map_name_rundown,
			map_name_scrapyard,
			map_name_afghan,
			map_name_terminal,
			map_name_rust,
			map_name_storm,
			map_name_salvage,
			map_name_bailout,
			map_name_crash,
			map_name_overgrown,
			map_name_carnival,
			map_name_fuel,
			map_name_trailer_park,
			map_name_vacant,
			map_name_strike,
			map_name_max
		};
		/*
		//=====================================================================================
		*/
		enum game_types_e
		{
			game_type_free_for_all,
			game_type_domination,
			game_type_search_and_destroy,
			game_type_sabotage,
			game_type_team_deathmatch,
			game_type_headquarters,
			game_type_one_flag_ctf,
			game_type_arena,
			game_type_demolition,
			game_type_vip,
			game_type_capture_the_flag,
			game_type_global_thermonuclear_war,
			game_type_max
		};
		/*
		//=====================================================================================
		*/
		static std::map<std::int32_t, std::pair<std::string, std::string>> bone_names =
		{
			{ bone_helmet, { "Helmet", "j_helmet"} },
			{ bone_head, { "Head", "j_head"} },
			{ bone_neck, { "Neck", "j_neck"} },
			{ bone_spine_4, { "Spine 4", "j_spine4"} },
			{ bone_upper_spine, { "Upper Spine", "j_spineupper"} },
			{ bone_lower_spine, { "Lower Spine", "j_spinelower"} },
			{ bone_main_root, { "Main Root", "j_mainroot"} },
			{ bone_left_clavicle, { "Left Clavicle", "j_clavicle_le"} },
			{ bone_right_clavicle, { "Right Clavicle", "j_clavicle_ri"} },
			{ bone_left_shoulder, { "Left Shoulder", "j_shoulder_le"} },
			{ bone_right_shoulder, { "Right Shoulder", "j_shoulder_ri"} },
			{ bone_left_hip, { "Left Hip", "j_hip_le"} },
			{ bone_right_hip, { "Right Hip", "j_hip_ri"} },
			{ bone_left_elbow, { "Left Elbow", "j_elbow_le"} },
			{ bone_right_elbow, { "Right Elbow", "j_elbow_ri"} },
			{ bone_left_knee, { "Left Knee", "j_knee_le"} },
			{ bone_right_knee, { "Right Knee", "j_knee_ri"} },
			{ bone_left_ankle, { "Left Ankle", "j_ankle_le"} },
			{ bone_right_ankle, { "Right Ankle", "j_ankle_ri"} },
			{ bone_left_wrist, { "Left Wrist", "j_wrist_le"} },
			{ bone_right_wrist, { "Right Wrist", "j_wrist_ri"} },
			{ bone_left_ball, { "Left Ball", "j_ball_le"} },
			{ bone_right_ball, { "Right Ball", "j_ball_ri"} }
		};
		/*
		//=====================================================================================
		*/
		static std::map<std::int32_t, std::pair<std::string, std::string>> map_names =
		{
			{ map_name_invasion, { "Invasion", "mp_invasion"} },
			{ map_name_highrise, { "Highrise", "mp_highrise"} },
			{ map_name_karachi, { "Karachi", "mp_checkpoint"} },
			{ map_name_skidrow, { "Skidrow", "mp_nightshift"} },
			{ map_name_favela, { "Favela", "mp_favela"} },
			{ map_name_quarry, { "Quarry", "mp_quarry"} },
			{ map_name_wasteland, { "Wasteland", "mp_brecourt"} },
			{ map_name_derail, { "Derail", "mp_derail"} },
			{ map_name_sub_base, { "Sub Base", "mp_subbase"} },
			{ map_name_underpass, { "Underpass", "mp_underpass"} },
			{ map_name_estate, { "Estate", "mp_estate"} },
			{ map_name_rundown, { "Rundown", "mp_rundown"} },
			{ map_name_scrapyard, { "Scrapyard", "mp_boneyard"} },
			{ map_name_afghan, { "Afghan", "mp_afghan"} },
			{ map_name_terminal, { "Terminal", "mp_terminal"} },
			{ map_name_rust, { "Rust", "mp_rust"} },
			{ map_name_storm, { "Storm", "mp_storm"} },
			{ map_name_salvage, { "Salvage", "mp_compact"} },
			{ map_name_bailout, { "Bailout", "mp_complex"} },
			{ map_name_crash, { "Crash", "mp_crash"} },
			{ map_name_overgrown, { "Overgrown", "mp_overgrown"} },
			{ map_name_carnival, { "Carnival", "mp_abandon"} },
			{ map_name_fuel, { "Fuel", "mp_fuel2"} },
			{ map_name_trailer_park, { "Trailer Park", "mp_trailerpark"} },
			{ map_name_vacant, { "Vacant", "mp_vacant"} },
			{ map_name_strike, { "Strike", "mp_strike"} }
		};
		/*
		//=====================================================================================
		*/
		static std::map<std::int32_t, std::pair<std::string, std::string>> game_types =
		{
			{ game_type_free_for_all, { "Free-for-all", "dm"} },
			{ game_type_domination, { "Domination", "dom"} },
			{ game_type_search_and_destroy, { "Search and Destroy", "sd"} },
			{ game_type_sabotage, { "Sabotage", "sab"} },
			{ game_type_team_deathmatch, { "Team Deathmatch", "war"} },
			{ game_type_headquarters, { "Headquarters", "koth"} },
			{ game_type_one_flag_ctf, { "One Flag CTF", "oneflag"} },
			{ game_type_arena, { "Arena", "arena"} },
			{ game_type_demolition, { "Demolition", "dd"} },
			{ game_type_vip, { "VIP", "vip"} },
			{ game_type_capture_the_flag, { "Capture the Flag", "ctf"} },
			{ game_type_global_thermonuclear_war, { "Global Thermonuclear War", "gtnw"} }
		};
		/*
		//=====================================================================================
		*/
		using cbuf_call_t = void(*)(std::int32_t);
		using overlapped_task_t = void(*)(std::int32_t, char*, void*);
		/*
		//=====================================================================================
		*/
		union dvar_limits_u
		{
			struct
			{
				std::int32_t stringCount;
				char** strings;
			} enumeration;
			struct
			{
				std::int32_t min;
				std::int32_t max;
			} integer;
			struct
			{
				std::float_t min;
				std::float_t max;
			} value;
		};
		/*
		//=====================================================================================
		*/
		union dvar_value_u
		{
			bool enabled;
			std::int32_t integer;
			std::uint32_t unsignedInt;
			std::float_t value;
			ImVec4 vector;
			char* string;
			ImVec4 color;
		};
		/*
		//=====================================================================================
		*/
		struct dvar_s
		{
		public:
			char* dvarName;
		private:
			byte _0x4[0x8];
		public:
			dvar_value_u current;
			dvar_value_u latched;
			dvar_value_u reset;
			dvar_limits_u domain;
		private:
			byte _0x44[0x8];
		};
		/*
		//=====================================================================================
		*/
		enum netsrc_e
		{
			ns_client,
			ns_maxclients,
			ns_server,
			ns_packet,
			ns_invalid_netsrc
		};
		/*
		//=====================================================================================
		*/
		struct msg_s
		{
		public:
			std::int32_t overflowed;
			std::int32_t readOnly;
			char* data;
			char* splitData;
			std::int32_t maxsize;
			std::int32_t cursize;
			std::int32_t splitSize;
			std::int32_t readcount;
		private:
			byte _0x20[0x10];
		};
		/*
		//=====================================================================================
		*/
		enum netadrtype_e
		{
			na_bot,
			na_bad,
			na_loopback,
			na_broadcast,
			na_ip
		};
		/*
		//=====================================================================================
		*/
		union netipv4_u
		{
			std::uint8_t octets[4];
			std::uint32_t inaddr;
		};
		/*
		//=====================================================================================
		*/
		struct netadr_s
		{
		public:
			netadrtype_e type;
			netipv4_u ip;
			std::uint16_t port;
			std::uint8_t ipx[10];
		};
		/*
		//=====================================================================================
		*/
		union sockaddr_u
		{
			sockaddr sa;
			sockaddr_in sin;
		};
		/*
		//=====================================================================================
		*/
		struct large_local_s
		{
		public:
			std::int32_t startPos;
			std::int32_t size;

			large_local_s(std::int32_t size_param)
			{
				__asm
				{
					push size_param
					mov ecx, this
					call offsets::LargeLocal_ctor
					add esp, 0x4
				}
			}

			~large_local_s()
			{
				__asm
				{
					mov ecx, this
					call offsets::LargeLocal_dtor
				}
			}

			char* get_buf()
			{
				char* result = nullptr;

				__asm
				{
					mov ecx, this
					call offsets::LargeLocal_GetBuf
					mov result, eax
				}

				return result;
			}
		};
		/*
		//=====================================================================================
		*/
		struct security_id_s
		{
		public:
			std::uint8_t ab[8];
		}; typedef security_id_s xnkid_s;
		/*
		//=====================================================================================
		*/
#pragma pack(push, 1)
		struct xnaddr_s
		{
			union addrbuff_u
			{
				struct addrbuff_s
				{
				private:
					byte _0x0[0x4];
				public:
					std::uint8_t ip[4];
					std::uint16_t port;
				private:
					byte _0xA[0x1A];
				} ab;

				std::uint8_t bytes[36];
			} addrBuff;
		};
#pragma pack(pop)
		/*
		//=====================================================================================
		*/
		struct security_key_s
		{
		public:
			std::uint8_t ab[16];
		}; typedef security_key_s xnkey_s;
		/*
		//=====================================================================================
		*/
		struct xsession_info_s
		{
		public:
			xnkid_s sessionID;
			xnaddr_s hostAddress;
			xnkey_s keyExchangeKey;
		};
		/*
		//=====================================================================================
		*/
		struct session_data_s
		{
		private:
			byte _0x0[0x1D8];
		public:
			security_id_s sessionID;
		private:
			byte _0x1E0[0x40];
		public:
			std::int32_t privateSlots;
			std::int32_t publicSlots;
		};
		/*
		//=====================================================================================
		*/
		struct session_list_s
		{
		private:
			xsession_info_s* session[max_sessions];
		public:

			xsession_info_s* get_session_if_valid(std::int32_t index)
			{
				if (index < 0)
					return nullptr;
				if (index > max_sessions - 1)
					return nullptr;
				if (!session[index])
					return nullptr;

				constexpr auto invalid_id = std::numeric_limits<std::uint64_t>::max();
				constexpr auto invalid_ip = std::numeric_limits<std::uint32_t>::max();

				if (niggerware::utils::memory::is_equal(&session[index]->sessionID, &invalid_id, 8) || niggerware::utils::memory::is_equal(&session[index]->hostAddress.addrBuff.ab.ip, &invalid_ip, 4))
				{
					return nullptr;
				}

				return session[index];
			}
		};
		/*
		//=====================================================================================
		*/
		enum party_type_e
		{
			game_lobby_id,
			private_party_id,
			any_party_id
		};
		/*
		//=====================================================================================
		*/
		struct party_member_s
		{
		private:
			byte _0x0[0x2];
		public:
			char name[32];
		private:
			byte _0x22[0x22];
		public:
			std::uint8_t ipAddress[4];
		private:
			byte _0x48[0x24];
		public:
			security_id_s sessionID;
		private:
			byte _0x74[0x3C];
		public:
			std::uint64_t xuid;
		private:
			byte _0xB8[0x28];
		};
		/*
		//=====================================================================================
		*/
#pragma pack(push, 4)
		struct party_data_s
		{
		public:
			session_data_s* session;
		private:
			byte _0x4[0xF4];
		public:
			party_member_s partyMembers[max_clients];
		private:
			byte _0x10B8[0x738];
		public:
			std::int32_t areWeHost;
		private:
			byte _0x17F4[0x8];
		public:
			std::int32_t inParty;
			std::int32_t party_systemActive;
		private:
			byte _0x1804[0x44];
		public:
			party_type_e partyId;
		};
#pragma pack(pop)
		/*
		//=====================================================================================
		*/
		struct global_ammo_s
		{
		public:
			std::int32_t ammoType;
			std::int32_t ammoCount;
		};
		/*
		//=====================================================================================
		*/
		struct clip_ammo_s
		{
		public:
			std::int32_t clipIndex;
			std::int32_t ammoCount[2];
		};
		/*
		//=====================================================================================
		*/
		struct player_state_s
		{
		public:
			std::int32_t commandTime;
			std::int32_t isAlive;
			std::int32_t jumpDelay;
			std::int32_t weaponActionState;
			std::int32_t otherFlags;
		private:
			byte _0x14[0x8];
		public:
			ImVec3 origin;
			ImVec3 velocity;
			std::int32_t lethalTimer;
			std::int32_t maxEntites;
		private:
			byte _0x3C[0x1C];
		public:
			std::int32_t gravity;
			std::int32_t speed;
			ImVec3 deltaAngles;
			std::int32_t maxClients;
		private:
			byte _0x70[0x40];
		public:
			std::int32_t entityFlags;
		private:
			byte _0xB4[0x50];
		public:
			std::int32_t clientNum;
		private:
			byte _0x108[0x4];
		public:
			ImVec3 viewAngles;
			std::int32_t playerHeightInt;
			std::float_t playerHeightFlt;
		private:
			byte _0x120[0x20];
		public:
			std::int32_t damageYaw;
			std::int32_t damagePitch;
			std::int32_t damageCount;
			std::int32_t damageFlags;
			std::int32_t health;
		private:
			byte _0x154[0x4];
		public:
			std::int32_t maxHealth;
		private:
			byte _0x15C[0x88];
		public:
			std::int32_t flags;
			std::int32_t state;
		private:
			byte _0x1EC[0x34];
		public:
			std::int32_t heldWeapon[max_held_weapons];
		private:
			byte _0x25C[0x1];
		public:
			bool akimboSecondary;
		private:
			byte _0x25E[0x9];
		public:
			bool akimboPrimary;
		private:
			byte _0x268[0x54];
		public:
			std::int32_t overlay;
			std::float_t weaponPosFrac;
			std::float_t aimSpreadScale;
		private:
			byte _0x2C8[0x10];
		public:
			global_ammo_s ammoNotInClip[max_held_weapons];
			clip_ammo_s ammoInClip[max_held_weapons];
		private:
			byte _0x404[0x24];
		public:
			std::uint32_t perks[2];
		private:
			byte _0x430[0x270];
		public:
			std::int32_t entityCount;
		private:
			byte _0x6A4[0x194];
		public:
			std::int32_t deltaTime;
		private:
			byte _0x83C[0x28E0];
		};
		/*
		//=====================================================================================
		*/
		struct trans_player_state_s
		{
		public:
			std::int32_t otherFlags;
			std::int32_t damageEvent;
			std::int32_t eventSequence;
			std::int32_t events[4];
			std::int32_t unpredictableEventSequence;
			std::int32_t unpredictableEvents[4];
		};
		/*
		//=====================================================================================
		*/
		struct client_s
		{
		private:
			byte _0x0[0x28];
		public:
			netadr_s remoteAddress;
		private:
			byte _0x3C[0x20E20];
		public:
			std::int32_t reliableSequence;
			std::int32_t reliableAcknowledge;
		private:
			byte _0x20E64[0x8592C];
		public:

			std::int32_t get_client_num()
			{
				return std::stcast<std::int32_t>((std::recast<std::uintptr_t>(this) - offsets::client_array) / sizeof(client_s));
			}
		};
		/*
		//=====================================================================================
		*/
		struct client_base_s
		{
		public:
			std::int32_t max_client_num;
		private:
			byte _0x4[0x4];
			client_s clients[max_clients];
		public:

			client_s* get_client(std::int32_t clientnum)
			{
				return &clients[clientnum];
			}
		};
		/*
		//=====================================================================================
		*/
		struct gclient_s
		{
		public:
			player_state_s ps;
		private:
			byte _0x311C[0xAC];
		public:
			std::float_t speedMultiplier;
		private:
			byte _0x31CC[0x10];
		public:
			team_index_e team;
		private:
			byte _0x31E0[0x3C];
		public:
			char name[16];
		private:
			byte _0x322C[0x168];
		public:
			std::int32_t flags;
		private:
			byte _0x3398[0x2D4];
		};
		/*
		//=====================================================================================
		*/
		struct trajectory_s
		{
		public:
			std::int32_t time;
			std::int32_t type;
			std::int32_t duration;
			ImVec3 delta;
			ImVec3 base;
		};
		/*
		//=====================================================================================
		*/
		struct lerp_entity_state_s
		{
		public:
			std::int32_t entityFlags;
			trajectory_s pos;
			trajectory_s apos;
		private:
			byte _0x4C[0xC];
		public:
			std::int32_t offhandWeapon;
			std::int32_t stowedWeapon;
		private:
			byte _0x60[0x10];
		};
		/*
		//=====================================================================================
		*/
		struct entity_state_s
		{
		public:
			std::int32_t entityNum;
			std::int32_t entityType;
		private:
			byte _0x8[0x4];
		public:
			lerp_entity_state_s lerp;
			std::int32_t otherNum;
			std::int32_t attackerNum;
			std::int32_t groundNum;
		private:
			byte _0x88[0x44];
		public:
			std::uint16_t weapon;
		private:
			byte _0xCE[0x2];
		public:
			std::int32_t inAltWeaponMode;
		private:
			byte _0xD4[0x2C];
		};
		/*
		//=====================================================================================
		*/
		struct orientation_s
		{
		public:
			ImVec3 origin;
			ImVec3 axis[3];
		};
		/*
		//=====================================================================================
		*/
		struct bounds_s
		{
		public:
			ImVec3 midPoint;
			ImVec3 halfSize;
		};
		/*
		//=====================================================================================
		*/
		struct ent_handle_s
		{
			std::uint16_t number;
			std::uint16_t infoIndex;
		};
		/*
		//=====================================================================================
		*/
		struct entity_shared_s
		{
			char isLinked;
			char modelType;
			char svFlags;
			char isInUse;
			bounds_s box;
			std::int32_t contents;
			bounds_s absBox;
			ImVec3 currentOrigin;
			ImVec3 currentAngles;
			ent_handle_s ownerNum;
			std::int32_t eventTime;
		};
		/*
		//=====================================================================================
		*/
		struct gentity_s
		{
		public:
			entity_state_s s;
			entity_shared_s r;
			gclient_s* client;
		private:
			byte _0x15C[0x28];
		public:
			std::int32_t flags;
			std::int32_t commandCount;
		private:
			byte _0x18C[0x4];
		public:
			std::int32_t serverTime;
		private:
			byte _0x194[0x8];
		public:
			std::int32_t health;
		private:
			byte _0x1A0[0xD4];
		};
		/*
		//=====================================================================================
		*/
		struct usercmd_s
		{
		public:
			std::int32_t serverTime;
			std::int32_t buttons;
			std::int32_t viewAngles[3];
			std::int16_t weapon;
		private:
			byte _0x16[0x2];
		public:
			std::int16_t offHandWeapon;
			char forwardMove;
			char rightMove;
		private:
			byte _0x1C[0xC];
		};
		/*
		//=====================================================================================
		*/
		struct client_active_s
		{
		private:
			byte _0x0[0x3138];
		public:
			std::int32_t ping;
		private:
			byte _0x313C[0xBC];
		public:
			ImVec3 cgameKickAngles;
		private:
			byte _0x3204[0x34];
		public:
			ImVec3 clViewangles;
			usercmd_s userCmd[128];
			std::int32_t currentCmdNum;

			usercmd_s* get_user_cmd(std::int32_t cmdnum)
			{
				return &userCmd[cmdnum & 0x7F];
			}
		};
		/*
		//=====================================================================================
		*/
		struct client_static_s
		{
		private:
			byte _0x0[0x8];
		public:
			char servername[256];
		private:
			byte _0x108[0x40BE0];
		public:
			std::int32_t serverId;
		};
		/*
		//=====================================================================================
		*/
		struct gfx_draw_surf_fields_s
		{
		public:
			std::uint64_t objectId : 16;
			std::uint64_t reflectionProbeIndex : 8;
			std::uint64_t hasGfxEntIndex : 1;
			std::uint64_t customIndex : 5;
			std::uint64_t materialSortedIndex : 12;
			std::uint64_t prepass : 2;
			std::uint64_t useHeroLighting : 1;
			std::uint64_t sceneLightIndex : 8;
			std::uint64_t surfType : 4;
			std::uint64_t primarySortKey : 6;
			std::uint64_t unused : 1;
		};
		/*
		//=====================================================================================
		*/
		union gfx_draw_surf_u
		{
		public:
			gfx_draw_surf_fields_s fields;
			std::uint64_t packed;
		};
		/*
		//=====================================================================================
		*/
		struct material_info_s
		{
		public:
			const char* name;
			char gameFlags;
			char sortKey;
			byte textureAtlasRowCount;
			byte textureAtlasColumnCount;
			gfx_draw_surf_u drawSurf;
			std::uint32_t surfaceTypeBits;
			std::uint16_t hashIndex;
		};
		/*
		//=====================================================================================
		*/
		struct material_stream_routing_s
		{
		public:
			char source;
			char dest;
		};
		/*
		//=====================================================================================
		*/
		struct material_vertex_stream_routing_s
		{
		public:
			material_stream_routing_s data[13];
			IDirect3DVertexDeclaration9* decl[16];
		};
		/*
		//=====================================================================================
		*/
		struct material_vertex_declaration_s
		{
		public:
			const char* name;
			char streamCount;
			bool hasOptionalSource;
			material_vertex_stream_routing_s routing;
		};
		/*
		//=====================================================================================
		*/
		struct gfx_vertex_shader_load_def_s
		{
		public:
			std::uint32_t* program;
			std::uint16_t programSize;
			std::uint16_t loadForRenderer;
		};
		/*
		//=====================================================================================
		*/
		struct material_vertex_shader_program_s
		{
		public:
			IDirect3DVertexShader9* vs;
			gfx_vertex_shader_load_def_s loadDef;
		};
		/*
		//=====================================================================================
		*/
		struct material_vertex_shader_s
		{
		public:
			const char* name;
			material_vertex_shader_program_s prog;
		};
		/*
		//=====================================================================================
		*/
		struct gfx_pixel_shader_load_def_s
		{
		public:
			std::uint32_t* program;
			std::uint16_t programSize;
			std::uint16_t loadForRenderer;
		};
		/*
		//=====================================================================================
		*/
		struct material_pixel_shader_program_s
		{
		public:
			IDirect3DPixelShader9* ps;
			gfx_pixel_shader_load_def_s loadDef;
		};
		/*
		//=====================================================================================
		*/
		struct material_pixel_shader_s
		{
		public:
			const char* name;
			material_pixel_shader_program_s prog;
		};
		/*
		//=====================================================================================
		*/
		struct material_argument_code_const_s
		{
		public:
			std::uint16_t index;
			char firstRow;
			char rowCount;
		};
		/*
		//=====================================================================================
		*/
		union material_argument_def_u
		{
		public:
			const std::float_t* literalConst;
			material_argument_code_const_s codeConst;
			std::uint32_t codeSampler;
			std::uint32_t nameHash;
		};
		/*
		//=====================================================================================
		*/
		struct material_shader_argument_s
		{
		public:
			std::uint16_t type;
			std::uint16_t dest;
			material_argument_def_u u;
		};
		/*
		//=====================================================================================
		*/
		struct material_pass_s
		{
		public:
			material_vertex_declaration_s* vertexDecl;
			material_vertex_shader_s* vertexShader;
			material_pixel_shader_s* pixelShader;
			char perPrimArgCount;
			char perObjArgCount;
			char stableArgCount;
			char customSamplerFlags;
			material_shader_argument_s* args;
		};
		/*
		//=====================================================================================
		*/
		struct material_technique_s
		{
		public:
			const char* name;
			std::uint16_t flags;
			std::uint16_t passCount;
			material_pass_s passArray[1];
		};
		/*
		//=====================================================================================
		*/
		struct material_technique_set_s
		{
		public:
			const char* name;
			char worldVertFormat;
			bool hasBeenUploaded;
			char unused[1];
			material_technique_set_s* remappedTechniqueSet;
			material_technique_s* techniques[max_materials];
		};
		/*
		//=====================================================================================
		*/
		struct gfx_image_load_def_s
		{
		public:
			char levelCount;
			char pad[3];
			std::int32_t flags;
			std::int32_t format;
			std::int32_t resourceSize;
			char data[1];
		};
		/*
		//=====================================================================================
		*/
		union gfx_texture_u
		{
		public:
			IDirect3DBaseTexture9* basemap;
			IDirect3DTexture9* map;
			IDirect3DVolumeTexture9* volmap;
			IDirect3DCubeTexture9* cubemap;
			gfx_image_load_def_s* loadDef;
		};
		/*
		//=====================================================================================
		*/
		struct picmip_s
		{
		public:
			char platform[2];
		};
		/*
		//=====================================================================================
		*/
		struct card_memory_s
		{
		public:
			std::int32_t platform[2];
		};
		/*
		//=====================================================================================
		*/
		struct gfx_image_s
		{
		public:
			gfx_texture_u texture;
			char mapType;
			char semantic;
			char category;
			bool useSrgbReads;
			picmip_s picmip;
			bool noPicmip;
			char track;
			card_memory_s cardMemory;
			std::uint16_t width;
			std::uint16_t height;
			std::uint16_t depth;
			bool delayLoadPixels;
			const char* name;
		};
		/*
		//=====================================================================================
		*/
		struct water_writable_s
		{
		public:
			std::float_t floatTime;
		};
		/*
		//=====================================================================================
		*/
		struct complex_s
		{
		public:
			std::float_t real;
			std::float_t imag;
		};
		/*
		//=====================================================================================
		*/
		struct water_s
		{
		public:
			water_writable_s writable;
			complex_s* H0;
			std::float_t* wTerm;
			std::int32_t M;
			std::int32_t N;
			std::float_t Lx;
			std::float_t Lz;
			std::float_t gravity;
			std::float_t windvel;
			std::float_t winddir[2];
			std::float_t amplitude;
			std::float_t codeConstant[4];
			gfx_image_s* image;
		};
		/*
		//=====================================================================================
		*/
		union material_texture_def_info_u
		{
		public:
			gfx_image_s* image;
			water_s* water;
		};
		/*
		//=====================================================================================
		*/
		struct material_texture_def_s
		{
		public:
			std::uint32_t nameHash;
			char nameStart;
			char nameEnd;
			char samplerState;
			char semantic;
			material_texture_def_info_u u;
		};
		/*
		//=====================================================================================
		*/
		struct material_constant_def_s
		{
		public:
			std::uint32_t nameHash;
			char name[12];
			std::float_t literal[4];
		};
		/*
		//=====================================================================================
		*/
		struct gfx_state_bits_s
		{
		public:
			std::uint32_t loadBits[2];
		};
		/*
		//=====================================================================================
		*/
		struct material_s
		{
		public:
			material_info_s info;
			char stateBitsEntry[max_materials];
			byte textureCount;
			byte constantCount;
			byte stateBitsCount;
			char stateFlags;
			char cameraRegion;
			material_technique_set_s* techniqueSet;
			material_texture_def_s* textureTable;
			material_constant_def_s* constantTable;
			gfx_state_bits_s* stateBitsTable;
		};
		/*
		//=====================================================================================
		*/
		enum material_technique_type_e
		{
			technique_depth_prepass,
			technique_build_float_z,
			technique_build_shadowmap_depth,
			technique_build_shadowmap_color,
			technique_unlit,
			technique_emissive,
			technique_emissive_dfog,
			technique_emissive_shadow,
			technique_emissive_shadow_dfog,
			technique_lit,
			technique_lit_dfog,
			technique_lit_sun,
			technique_lit_sun_dfog,
			technique_lit_sun_shadow,
			technique_lit_sun_shadow_dfog,
			technique_lit_spot,
			technique_lit_spot_dfog,
			technique_lit_spot_shadow,
			technique_lit_spot_shadow_dfog,
			technique_lit_omni,
			technique_lit_omni_dfog,
			technique_lit_omni_shadow,
			technique_lit_omni_shadow_dfog,
			technique_lit_instanced,
			technique_lit_instanced_dfog,
			technique_lit_instanced_sun,
			technique_lit_instanced_sun_dfog,
			technique_lit_instanced_sun_shadow,
			technique_lit_instanced_sun_shadow_dfog,
			technique_lit_instanced_spot,
			technique_lit_instanced_spot_dfog,
			technique_lit_instanced_spot_shadow,
			technique_lit_instanced_spot_shadow_dfog,
			technique_lit_instanced_omni,
			technique_lit_instanced_omni_dfog,
			technique_lit_instanced_omni_shadow,
			technique_lit_instanced_omni_shadow_dfog,
			technique_light_spot,
			technique_light_omni,
			technique_light_spot_shadow,
			technique_fakelight_normal,
			technique_fakelight_view,
			technique_sunlight_preview,
			technique_case_texture,
			technique_wireframe_solid,
			technique_wireframe_shaded,
			technique_debug_bumpmap,
			technique_debug_bumpmap_instanced,
			technique_count,
			technique_total_count,
			technique_none,
		};
		/*
		//=====================================================================================
		*/
		enum material_vertex_decl_type_e
		{
			vertdecl_generic,
			vertdecl_packed,
			vertdecl_world,
			vertdecl_world_t1n0,
			vertdecl_world_t1n1,
			vertdecl_world_t2n0,
			vertdecl_world_t2n1,
			vertdecl_world_t2n2,
			vertdecl_world_t3n0,
			vertdecl_world_t3n1,
			vertdecl_world_t3n2,
			vertdecl_world_t4n0,
			vertdecl_world_t4n1,
			vertdecl_world_t4n2,
			vertdecl_pos_tex,
			vertdecl_staticmodelcache,
			vertdecl_count,
		};
		/*
		//=====================================================================================
		*/
		struct material_vertex_stream_s
		{
		public:
			std::uint32_t stride;
			IDirect3DVertexBuffer9* vb;
			std::uint32_t offset;
		};
		/*
		//=====================================================================================
		*/
		struct gfx_cmd_buf_prim_state_s
		{
		public:
			IDirect3DDevice9* device;
			IDirect3DIndexBuffer9* indexBuffer;
			material_vertex_decl_type_e vertDeclType;
			material_vertex_stream_s streams[2];
			IDirect3DVertexDeclaration9* vertexDecl;
		};
		/*
		//=====================================================================================
		*/
		enum gfx_depth_range_type_e
		{
			gfx_depth_range_scene = 0,
			gfx_depth_range_viewmodel = 2,
			gfx_depth_range_full = -1,
		};
		/*
		//=====================================================================================
		*/
		struct gfx_viewport_s
		{
		public:
			std::int32_t x;
			std::int32_t y;
			std::int32_t width;
			std::int32_t height;
		};
		/*
		//=====================================================================================
		*/
		enum gfx_render_target_id_e
		{
			r_rendertarget_saved_screen,
			r_rendertarget_frame_buffer,
			r_rendertarget_scene,
			r_rendertarget_resolved_post_sun,
			r_rendertarget_resolved_scene,
			r_rendertarget_float_z,
			r_rendertarget_pingpong_0,
			r_rendertarget_pingpong_1,
			r_rendertarget_post_effect_0,
			r_rendertarget_post_effect_1,
			r_rendertarget_shadowmap_large,
			r_rendertarget_shadowmap_small,
			r_rendertarget_count,
			r_rendertarget_none,
		};
		/*
		//=====================================================================================
		*/
		struct gfx_cmd_buf_state_s
		{
		public:
			char refSamplerState[16];
			std::uint32_t samplerState[16];
			gfx_texture_u* samplerTexture[16];
			gfx_cmd_buf_prim_state_s prim;
			material_s* material;
			material_technique_type_e techType;
			material_technique_s* technique;
			material_pass_s* pass;
			std::uint32_t passIndex;
			gfx_depth_range_type_e depthRangeType;
			std::float_t depthRangeNear;
			std::float_t depthRangeFar;
			std::uint64_t vertexShaderConstState[64];
			std::uint64_t pixelShaderConstState[256];
			char alphaRef;
			std::uint32_t refStateBits[2];
			std::uint32_t activeStateBits[2];
			material_pixel_shader_s* pixelShader;
			material_vertex_shader_s* vertexShader;
			std::uint32_t scissorX;
			std::uint32_t scissorY;
			std::uint32_t scissorW;
			std::uint32_t scissorH;
			std::uint32_t pixPrimarySortKey;
			std::uint32_t pixSceneLightIndex;
			material_s* pixMaterial;
			material_technique_s* pixTechnique;
			std::int32_t pixCombine;
			gfx_viewport_s viewport;
			gfx_render_target_id_e renderTargetId;
			material_s* origMaterial;
			material_technique_type_e origTechType;
		};
		/*
		//=====================================================================================
		*/
		struct gfx_draw_prim_args_s
		{
		public:
			std::int32_t primCount;
			std::int32_t baseIndex;
			std::uint32_t vertIndexBase;
		};
		/*
		//=====================================================================================
		*/
		struct trace_s
		{
		public:
			std::float_t fraction;
			ImVec3 normal;
			std::int32_t surfaceFlags;
			std::int32_t contents;
			material_s* material;
			trace_hit_type_e traceHitType;
			std::int16_t entityNum;
			std::int16_t modelIndex;
			std::int16_t partName;
			std::int16_t partGroup;
			bool allSolid;
			bool startSolid;
			bool walkable;
			bool getPenetration;
		};
		/*
		//=====================================================================================
		*/
		struct bullet_trace_results_s
		{
		public:
			trace_s trace;
			gentity_s* hitEnt;
			ImVec3 hitPos;
			std::int32_t ignoreHitEnt;
			std::int32_t depthSurfaceType;
			std::int32_t hitClientNum;
		};
		/*
		//=====================================================================================
		*/
		struct bullet_fire_params_s
		{
		public:
			std::int32_t worldEntNum;
			std::int32_t ignoreEntIndex;
			std::float_t damageMultiplier;
			means_of_death_e methodOfDeath;
			ImVec3 origStart;
			ImVec3 start;
			ImVec3 end;
			ImVec3 dir;
		};
		/*
		//=====================================================================================
		*/
		struct cpose_s
		{
		private:
			byte _0x0[0x2];
		public:
			std::int16_t wValid;
		private:
			byte _0x4[0x14];
		public:
			ImVec3 origin;
			ImVec3 angles;
			ImVec3 prevOrigin;
			ImVec3 prevAngles;
		private:
			byte _0x48[0x24];
		};
		/*
		//=====================================================================================
		*/
		struct centity_s
		{
		public:
			cpose_s pose;
			lerp_entity_state_s prevState;
			entity_state_s nextState;
			std::int32_t flags;
		private:
			byte _0x1E0[0x24];
		};
		/*
		//=====================================================================================
		*/
		struct client_info_s
		{
		public:
			std::int32_t infoValid;
			std::int32_t nextValid;
			std::int32_t entityNum;
			char name[16];
			team_index_e team;
			team_index_e oldTeam;
			std::int32_t rank;
			std::int32_t prestige;
			std::uint32_t perks[2];
			std::int32_t score;
		private:
			byte _0x38[0x8];
		public:
			char model[4][64];
		private:
			byte _0x140[0x100];
		public:
			char backModel[2][64];
		private:
			byte _0x2C0[0x140];
		public:
			ImVec3 viewAngles;
		private:
			byte _0x40C[0x78];
		public:
			std::int32_t state;
		private:
			byte _0x488[0xC];
		public:
			std::int32_t attacking;
		private:
			byte _0x498[0x4];
		public:
			std::int32_t zooming;
		private:
			byte _0x4A0[0x44];
		public:
			std::uint16_t weapon1;
		private:
			byte _0x4E6[0x1A];
		public:
			std::uint16_t weapon2;
		private:
			byte _0x502[0x12];
		public:
			std::int32_t akimbo;
		private:
			byte _0x518[0x4];
		public:
			std::int32_t riotShieldNext;
			std::int32_t cardTitleInfo[3];
		};
		/*
		//=====================================================================================
		*/
		struct snap_shot_s
		{
		public:
			player_state_s ps;
			std::int32_t snapFlags;
			std::int32_t ping;
			std::int32_t serverTime;
			std::int32_t currentEntities;
			std::int32_t currentClients;
			entity_state_s entityState[max_clients];
		private:
			byte _0x4330[0x2F6BC];
		};
		/*
		//=====================================================================================
		*/
		struct gfx_view_port_s
		{
		public:
			std::int32_t x;
			std::int32_t y;
			std::int32_t width;
			std::int32_t height;
		};
		/*
		//=====================================================================================
		*/
		struct refdef_view_s
		{
		public:
			std::float_t tanHalfFovX;
			std::float_t tanHalfFovY;
			ImVec3 org;
			ImVec3 axis[3];
			std::float_t zNear;
		};
		/*
		//=====================================================================================
		*/
		struct refdef_s
		{
		public:
			gfx_view_port_s displayViewport;
			refdef_view_s view;
		private:
			byte _0x4C[0x3F44];
		};
		/*
		//=====================================================================================
		*/
		struct shellshock_s
		{
		public:
			const void* parms;
			std::int32_t startTime;
			std::int32_t duration;
			std::float_t sensitivity;
			ImVec2 viewDelta;
			std::int32_t wantSavedScreen;
			std::int32_t hasSavedScreen;
			std::int32_t hasScissor;
			std::int32_t loopEndTime;
		};
		/*
		//=====================================================================================
		*/
		struct cg_s
		{
		public:
			player_state_s predictedPlayerState;
			centity_s* predictedPlayerEntity;
		private:
			byte _0x3120[0x248];
		public:
			std::int32_t latestSnapshotNum;
			std::int32_t latestSnapshotTime;
			snap_shot_s* snap;
			snap_shot_s* nextSnap;
			snap_shot_s activeSnapshots[2];
			std::float_t frameInterpolation;
			std::int32_t frameTime;
			std::int32_t time;
			std::int32_t oldTime;
		private:
			byte _0x6A760[0x18];
		public:
			refdef_s refdef;
			ImVec3 refDefViewAngles;
			std::float_t thirdPersonGunPitch;
			std::float_t thirdPersonGunYaw;
		private:
			byte _0x6E71C[0x4040];
		public:
			std::float_t zoomSensitivity;
		private:
			byte _0x72760[0x8EC];
		public:
			std::int32_t weaponSelect;
		private:
			byte _0x73050[0xB04];
		public:
			std::int32_t equippedOffHand;
		private:
			byte _0x73B58[0x330];
		public:
			std::int32_t damageTime;
		private:
			byte _0x73E8C[0x20];
		public:
			std::float_t v_dmg_pitch;
			std::float_t v_dmg_roll;
			std::float_t xyspeed;
			ImVec3 kickAVel;
			ImVec3 kickAngles;
			ImVec3 offsetAngles;
			std::float_t gunPitch;
			std::float_t gunYaw;
			std::float_t gunXOfs;
			std::float_t gunYOfs;
			std::float_t gunZOfs;
			ImVec3 viewModelAxis[4];
		private:
			byte _0x73F20[0x40];
		public:
			shellshock_s shellshock;
		private:
			byte _0x73F88[0x8936C];
		public:
			std::int32_t extraButtons;
		private:
			byte _0xFD2F8[0xC];
		public:
			std::float_t aimSpreadScale;
		};
		/*
		//=====================================================================================
		*/
		struct cgs_s
		{
		private:
			byte _0x0[0x8];
		public:
			std::int32_t screenXScale;
			std::int32_t screenYScale;
			std::float_t screenXBias;
			std::int32_t serverCommandSequence;
			std::int32_t processedSnapshotNum;
			std::uint32_t localServer;
			char gameType[4];
		private:
			byte _0x24[0x1C];
		public:
			char hostName[64];
		private:
			byte _0x80[0xC4];
		public:
			std::int32_t maxClients;
		private:
			byte _0x148[0x4];
		public:
			char mapName[64];
		};
		/*
		//=====================================================================================
		*/
		struct xmodel_lod_info_s
		{
		private:
			byte _0x0[0x4];
		public:
			std::int16_t surfCount;
		private:
			byte _0x6[0x26];
		};
		/*
		//=====================================================================================
		*/
		struct xmodel_s
		{
		public:
			const char* modelName;
		private:
			byte _0x4[0x34];
		public:
			std::uint32_t baseMat;
		private:
			byte _0x3C[0x4];
		public:
			xmodel_lod_info_s lodInfo[4];
		private:
			byte _0xF0[0x1];
		public:
			std::uint8_t numLods;
		private:
			byte _0xF2[0xA];
		public:
			std::uint32_t contents;
		};
		/*
		//=====================================================================================
		*/
		struct dobj_s
		{
		public:
			std::uint32_t animTree;
			std::int16_t duplicateParts;
			std::int16_t entNum;
			std::uint8_t duplicatePartsSize;
			std::uint8_t numModels;
			std::uint8_t numBones;
		private:
			byte _0xB[0x6D];
		public:
			std::uint32_t rotTransArray;
			std::float_t radius;
		private:
			byte _0x80[0x18];
		public:
			xmodel_s** pXModelList;
		};
		/*
		//=====================================================================================
		*/
		enum shock_view_types_e
		{
			shellshock_viewtype_blurred,
			shellshock_viewtype_flashed,
			shellshock_viewtype_none,
		};
		/*
		//=====================================================================================
		*/
		struct screen_blend_s
		{
		public:
			std::int32_t blurredFadeTime;
			std::int32_t blurredEffectTime;
			std::int32_t flashWhiteFadeTime;
			std::int32_t flashShotFadeTime;
			shock_view_types_e type;
		};
		/*
		//=====================================================================================
		*/
		struct view_s
		{
		public:
			std::int32_t fadeTime;
			std::float_t kickRate;
			std::float_t kickRadius;
		};
		/*
		//=====================================================================================
		*/
		struct sound_s
		{
		public:
			bool affect;
			char loop[64];
			char loopSilent[64];
			char end[64];
			char endAbort[64];
			std::int32_t fadeInTime;
			std::int32_t fadeOutTime;
			std::float_t drylevel;
			std::float_t wetlevel;
			char roomtype[16];
			std::float_t channelvolume[64];
			std::int32_t modEndDelay;
			std::int32_t loopFadeTime;
			std::int32_t loopEndDelay;
		};
		/*
		//=====================================================================================
		*/
		struct look_control_s
		{
		public:
			bool affect;
			std::int32_t fadeTime;
			std::float_t mouseSensitivity;
			std::float_t maxPitchSpeed;
			std::float_t maxYawSpeed;
		};
		/*
		//=====================================================================================
		*/
		struct movement_s
		{
		public:
			bool affect;
		};
		/*
		//=====================================================================================
		*/
		struct weapon_def_s
		{
		private:
			byte _0x0[0x4];
		public:
			xmodel_s** gunXModel;
			xmodel_s* handXModel;
			xmodel_s* camoWorldModel;
			xmodel_s* camoViewModel;
		private:
			byte _0x14[0x18];
		public:
			weapon_type_e weaponType;
			weapon_class_e weaponClass;
			penetrate_type_e penetrateType;
		private:
			byte _0x38[0x4];
		public:
			weapon_fire_type_e fireType;
		private:
			byte _0x40[0x1E0];
		public:
			std::int32_t shotCount;
		private:
			byte _0x224[0xF4];
		public:
			weap_overlay_reticle_e reticle;
		private:
			byte _0x31C[0xB4];
		public:
			weapon_icon_ratio_type_e killIconRatio;
		private:
			byte _0x3D4[0xEC];
		public:
			std::float_t adsSpread;
		private:
			byte _0x4C4[0xE0];
		public:
			std::float_t damageRange;
		private:
			byte _0x5A8[0xC4];
		public:
			bool flipKillIcon;
		};
		/*
		//=====================================================================================
		*/
		struct weapon_def_pool_s
		{
		private:
			weapon_def_s* entries[max_weapons];
		public:

			weapon_def_s* get_entry(std::int32_t index)
			{
				return entries[index];
			}
		};
		/*
		//=====================================================================================
		*/
		struct weapon_complete_def_s
		{
		public:
			char* name;
			weapon_def_s* weaponDef;
			char* localizedName;
		private:
			byte _0xC[0x1C];
		public:
			std::int32_t fireTime;
		private:
			byte _0x2C[0x4];
		public:
			std::float_t damage;
		private:
			byte _0x34[0x14];
		public:
			material_s* killIcon;
		};
		/*
		//=====================================================================================
		*/
		struct weapon_complete_def_pool_s
		{
		private:
			weapon_complete_def_s* entries[max_weapons];
		public:

			weapon_complete_def_s* get_entry(std::int32_t index)
			{
				return entries[index];
			}
		};
		/*
		//=====================================================================================
		*/
		struct weapon_parms_s
		{
		public:
			ImVec3 forward;
			ImVec3 right;
			ImVec3 up;
			ImVec3 muzzleTrace;
			ImVec3 gunForward;
			std::uint32_t weapon;
			weapon_def_s* weapDef;
			weapon_complete_def_s* weapCompleteDef;
		};
		/*
		//=====================================================================================
		*/
		struct shellshock_parms_s
		{
		public:
			screen_blend_s screenBlend;
			view_s view;
			sound_s sound;
			look_control_s lookControl;
			movement_s movement;
		};
		/*
		//=====================================================================================
		*/
		struct shellshock_parms_pool_s
		{
		private:
			shellshock_parms_s entries[max_shellshock];
		public:

			shellshock_parms_s* get_entry(std::int32_t index)
			{
				return &entries[index];
			}
		};
		/*
		//=====================================================================================
		*/
		struct player_stats_s
		{
		public:
			std::int32_t experience;
		private:
			byte _0x4[0x4];
		public:
			std::int32_t prestige;
		private:
			byte _0xC[0x4];
		public:
			std::int32_t score;
			std::int32_t kills;
			std::int32_t streaks;
			std::int32_t deaths;
		private:
			byte _0x20[0x4];
		public:
			std::int32_t assists;
			std::int32_t headShots;
		private:
			byte _0x2C[0x18];
		public:
			std::int32_t kdRatio;
			std::int32_t wins;
			std::int32_t loses;
			std::int32_t ties;
			std::int32_t winStreak;
		private:
			byte _0x58[0x5DB];
		public:
			char challenges[487];
		private:
			byte _0x81A[0x2];
		};
		/*
		//=====================================================================================
		*/
		struct cmd_args_s
		{
		private:
			std::int32_t nesting;
			std::int32_t localClientNum[8];
			std::int32_t controllerIndex[8];
			std::int32_t argc[8];
			char** argv[8];
		public:

			char** get_args()
			{
				return argv[nesting];
			}

			std::int32_t get_arg_count()
			{
				return argc[nesting];
			}

			char* get_arg_value(std::int32_t index)
			{
				return argv[nesting][index];
			}

			void clear(std::int32_t index)
			{
				niggerware::utils::string::copy(get_arg_value(index), "");
			}

			void clear()
			{
				for (auto i{ 0 }; i < get_arg_count(); i++)
				{
					clear(i);
				}
			}
		};
		/*
		//=====================================================================================
		*/
		struct client_ui_active_s
		{
		private:
			byte _0x0[0xB40];
		public:
			std::uint32_t keyCatchers;
		private:
			byte _0xB44[0x4];
		public:
			std::uint32_t connectionState;
		};
		/*
		//=====================================================================================
		*/
		struct kbutton_s
		{
		public:
			std::int32_t down[2];
			std::uint32_t downtime;
			std::uint32_t msec;
			bool active;
			bool wasPressed;
		private:
			byte _0x12[0x2];
		};
		/*
		//=====================================================================================
		*/
		struct players_kb_s
		{
		private:
			kbutton_s buttons[28];
		public:

			kbutton_s* get_button(std::int32_t index)
			{
				return &buttons[index];
			}
		};
		/*
		//=====================================================================================
		*/
		struct material_name_s
		{
		public:
			char prefix;
			char flip;

			std::uint8_t width;
			std::uint8_t height;

			material_s* handle;
		};
		/*
		//=====================================================================================
		*/
#pragma pack(push, 1)
		struct socks_buf_s
		{
		public:
			union
			{
				struct
				{
					char header[4];
					std::uint32_t addr;
					std::uint16_t port;
					char format[2048];
				};

				char data[2058];
			} u;
		};
#pragma pack(pop)
		/*
		//=====================================================================================
		*/
		const static auto get_render_device() { return *std::recast<IDirect3DDevice9**>(offsets::dx_ptr); }
		const static auto get_window_handle() { return *std::recast<HWND*>(offsets::hWnd); }
		const static auto get_cg() { return std::recast<cg_s*>(offsets::cg); }
		const static auto get_cgs() { return std::recast<cgs_s*>(offsets::cgs); }
		const static auto get_centity(std::int32_t index) { return &std::recast<centity_s*>(offsets::centity)[index]; }
		const static auto get_gentity(std::int32_t index) { return &std::recast<gentity_s*>(offsets::gentity)[index]; }
		const static auto get_gclient(std::int32_t index) { return &std::recast<gclient_s*>(offsets::gclient)[index]; }
		const static auto get_client_info(std::int32_t index) { return &std::recast<client_info_s*>(offsets::client_info)[index]; }
		const static auto get_client_active() { return std::recast<client_active_s*>(offsets::client_active); }
		const static auto get_client_static() { return std::recast<client_static_s*>(offsets::client_static); }
		const static auto get_client_base() { return std::recast<client_base_s*>(offsets::client_base); }
		const static auto get_client_ui_active() { return std::recast<client_ui_active_s*>(offsets::client_ui_active); }
		const static auto get_weapon_def(std::int32_t index) { return std::recast<weapon_def_pool_s*>(offsets::weapon_def_pool)->get_entry(index); }
		const static auto get_weapon_complete_def(std::int32_t index) { return std::recast<weapon_complete_def_pool_s*>(offsets::weapon_complete_def_pool)->get_entry(index); }
		const static auto get_shellshock_parms(std::int32_t index) { return std::recast<shellshock_parms_pool_s*>(offsets::shellshock_parms_pool)->get_entry(index); }
		const static auto get_player_stats() { return std::recast<player_stats_s*>(offsets::player_stats); }
		const static auto get_players_kb() { return std::recast<players_kb_s*>(offsets::players_kb); }
		const static auto get_cmd_args() { return std::recast<cmd_args_s*>(offsets::cmd_args); }
		const static auto get_sv_cmd_args() { return std::recast<cmd_args_s*>(offsets::sv_cmd_args); }
		const static auto get_spoof_ip_address() { return std::recast<std::uint8_t*>(offsets::spoof_ip_address); }
		const static auto get_host_ip_address() { return std::recast<std::uint8_t*>(offsets::host_ip_address); }
		const static auto get_party_data() { return std::recast<party_data_s*>(offsets::party_data); }
		const static auto get_lobby_data() { return std::recast<party_data_s*>(offsets::lobby_data); }
		const static auto get_session_list() { return std::recast<session_list_s*>(offsets::QoSinfoArray); }
		const static auto get_sock_buf() { return std::recast<socks_buf_s*>(offsets::socksBuf); }
		const static auto get_sock_relay_addr() { return std::recast<sockaddr*>(offsets::socksRelayAddr); }
	}

	namespace functions
	{
		static structures::cbuf_call_t SV_FastRestart = std::recast<structures::cbuf_call_t>(offsets::SV_FastRestart);
		static structures::cbuf_call_t UI_Map = std::recast<structures::cbuf_call_t>(offsets::UI_Map);

		template<typename... parameters>
		static void write_log(std::string line, parameters... params)
		{
			niggerware::utils::file::write_log(default_log, line, params...);
		}
		/*
		//=====================================================================================
		*/
		template <typename... parameters>
		static bool Com_Error(structures::error_parm_e code, std::string format, parameters... params)
		{
			return niggerware::utils::call::cdecl_<bool>(offsets::Com_Error, code, format.c_str(), params...);
		}
		/*
		//=====================================================================================
		*/
		static void Cbuf_AddText(std::string command)
		{
			return niggerware::utils::call::cdecl_<void>(offsets::Cbuf_AddText, 0, command.c_str());
		}
		/*
		//=====================================================================================
		*/
		static void Cbuf_AddCall(structures::cbuf_call_t func)
		{
			return niggerware::utils::call::cdecl_<void>(offsets::Cbuf_AddCall, 0, func);
		}
		/*
		//=====================================================================================
		*/
		static void CL_AddReliableCommand(std::string command)
		{
			return niggerware::utils::call::cdecl_<void>(offsets::CL_AddReliableCommand, 0, command.c_str());
		}
		/*
		//=====================================================================================
		*/
		static const char* CL_GetConfigString(std::uint32_t index)
		{
			return niggerware::utils::call::cdecl_<const char*>(offsets::CL_GetConfigString, index);
		}
		/*
		//=====================================================================================
		*/
		static void SV_DropClient(structures::client_s* client, std::string reason, bool notify)
		{
			return niggerware::utils::call::cdecl_<void>(offsets::SV_DropClient, client, reason.c_str(), notify);
		}
		/*
		//=====================================================================================
		*/
		static void SV_GameSendServerCommand(std::int32_t clientnum, structures::svs_cmd_type_e type, std::string command)
		{
			return niggerware::utils::call::cdecl_<void>(offsets::SV_GameSendServerCommand, clientnum, type, command.c_str());
		}
		/*
		//=====================================================================================
		*/
		static structures::xnaddr_s* Xenon_GetXNAddr()
		{
			return niggerware::utils::call::cdecl_<structures::xnaddr_s*>(offsets::Xenon_GetXNAddr);
		}
		/*
		//=====================================================================================
		*/
		static void R_EndFrame()
		{
			return niggerware::utils::call::cdecl_<void>(offsets::R_EndFrame);
		}
		/*
		//=====================================================================================
		*/
		static void G_Glass_Update()
		{
			return niggerware::utils::call::cdecl_<void>(offsets::G_Glass_Update);
		}
		/*
		//=====================================================================================
		*/
		static void Com_Frame_Try_Block_Function()
		{
			return niggerware::utils::call::cdecl_<void>(offsets::Com_Frame_Try_Block_Function);
		}
		/*
		//=====================================================================================
		*/
		static void MSG_Init(structures::msg_s* buf, char* data, std::size_t length)
		{
			return niggerware::utils::call::cdecl_<void>(offsets::MSG_Init, buf, data, length);
		}
		/*
		//=====================================================================================
		*/
		static void MSG_WriteString(structures::msg_s* sb, std::string s)
		{
			return niggerware::utils::call::cdecl_<void>(offsets::MSG_WriteString, sb, s.c_str());
		}
		/*
		//=====================================================================================
		*/
		static void MSG_WriteData(structures::msg_s* msg, const void* data, std::size_t length)
		{
			return niggerware::utils::call::cdecl_<void>(offsets::MSG_WriteData, msg, data, length);
		}
		/*
		//=====================================================================================
		*/
		static void MSG_WriteByte(structures::msg_s* msg, std::int32_t c)
		{
			return niggerware::utils::call::cdecl_<void>(offsets::MSG_WriteByte, msg, c);
		}
		/*
		//=====================================================================================
		*/
		static void MSG_WriteInt64(structures::msg_s* msg, std::uint64_t c)
		{
			return niggerware::utils::call::cdecl_<void>(offsets::MSG_WriteInt64, msg, c);
		}
		/*
		//=====================================================================================
		*/
		static void MSG_WriteLong(structures::msg_s* msg, std::int32_t c)
		{
			return niggerware::utils::call::cdecl_<void>(offsets::MSG_WriteLong, msg, c);
		}
		/*
		//=====================================================================================
		*/
		static char* MSG_ReadBigString(structures::msg_s* msg)
		{
			return niggerware::utils::call::cdecl_<char*>(offsets::MSG_ReadBigString, msg);
		}
		/*
		//=====================================================================================
		*/
		static char* MSG_ReadStringLine(structures::msg_s* msg, char* string, std::uint32_t maxChars)
		{
			return niggerware::utils::call::cdecl_<char*>(offsets::MSG_ReadStringLine, msg, string, maxChars);
		}
		/*
		//=====================================================================================
		*/
		static char* MSG_ReadString(structures::msg_s* msg, char* string, std::size_t maxChars)
		{
			return niggerware::utils::call::cdecl_<char*>(offsets::MSG_ReadString, msg, string, maxChars);
		}
		/*
		//=====================================================================================
		*/
		static std::int32_t MSG_ReadBits(structures::msg_s* msg, std::int32_t bits)
		{
			return niggerware::utils::call::cdecl_<std::int32_t>(offsets::MSG_ReadBits, msg, bits);
		}
		/*
		//=====================================================================================
		*/
		static std::uint32_t MSG_ReadLong(structures::msg_s* msg)
		{
			return niggerware::utils::call::cdecl_<std::uint32_t>(offsets::MSG_ReadLong, msg);
		}
		/*
		//=====================================================================================
		*/
		static structures::netadr_s* Live_GetPlayerAddr(structures::netadr_s* result, structures::session_data_s* session, std::int32_t clientnum)
		{
			return niggerware::utils::call::cdecl_<structures::netadr_s*>(offsets::Live_GetPlayerAddr, result, session, clientnum);
		}
		/*
		//=====================================================================================
		*/
		static sockaddr* NetadrToSockadr(structures::netadr_s* a, sockaddr* s)
		{
			return niggerware::utils::call::cdecl_<sockaddr*>(offsets::NetadrToSockadr, a, s);
		}
		/*
		//=====================================================================================
		*/
		static structures::netadr_s* SockadrToNetadr(sockaddr* s, structures::netadr_s* a)
		{
			return niggerware::utils::call::cdecl_<structures::netadr_s*>(offsets::SockadrToNetadr, a, s);
		}
		/*
		//=====================================================================================
		*/
		static bool NET_StringToAdr(std::string s, structures::netadr_s* a)
		{
			return niggerware::utils::call::cdecl_<bool>(offsets::NET_StringToAdr, s.c_str(), a);
		}
		/*
		//=====================================================================================
		*/
		static bool NET_CompareAdr(structures::netadr_s a, structures::netadr_s b)
		{
			return niggerware::utils::call::cdecl_<bool>(offsets::NET_CompareAdr, a, b);
		}
		/*
		//=====================================================================================
		*/
		static bool NET_OutOfBandData(structures::netsrc_e sock, structures::netadr_s adr, structures::msg_s msg)
		{
			return niggerware::utils::call::cdecl_<bool>(offsets::NET_OutOfBandData, sock, adr, msg.data, msg.cursize);
		}
		/*
		//=====================================================================================
		*/
		static bool NET_OutOfBandPrint(structures::netsrc_e sock, structures::netadr_s adr, std::string format)
		{
			return niggerware::utils::call::cdecl_<bool>(offsets::NET_OutOfBandPrint, sock, adr, format.c_str());
		}
		/*
		//=====================================================================================
		*/
		static bool CL_SendPeerData(structures::session_data_s* sessionData, std::int32_t localClientNum, structures::netsrc_e sock, std::int32_t clientNum, structures::msg_s* msg, bool voicedata)
		{
			return niggerware::utils::call::cdecl_<bool>(offsets::CL_SendPeerData, sessionData, localClientNum, sock, clientNum, msg, voicedata);
		}
		/*
		//=====================================================================================
		*/
		static bool CL_SendBandwidthTestPacketMsg(std::int32_t clientnum, std::string msg)
		{
			return niggerware::utils::call::cdecl_<bool>(offsets::CL_SendBandwidthTestPacketMsg, 0, clientnum, msg.c_str(), msg.size());
		}
		/*
		//=====================================================================================
		*/
		static std::int32_t LiveStorage_ResetStats()
		{
			return niggerware::utils::call::cdecl_<std::int32_t>(offsets::LiveStorage_ResetStats, 0, 0);
		}
		/*
		//=====================================================================================
		*/
		static std::int32_t LiveStorage_StatsWriteNeeded()
		{
			return niggerware::utils::call::cdecl_<std::int32_t>(offsets::LiveStorage_StatsWriteNeeded, 0);
		}
		/*
		//=====================================================================================
		*/
		static std::int32_t LiveStorage_UploadStats()
		{
			return niggerware::utils::call::cdecl_<std::int32_t>(offsets::LiveStorage_UploadStats, 0);
		}
		/*
		//=====================================================================================
		*/
		static std::int32_t CL_CanWeConnectToClient(structures::session_data_s* sessionData, std::int32_t ourClientNum, std::int32_t theirClientNum)
		{
			return niggerware::utils::call::cdecl_<std::int32_t>(offsets::CL_CanWeConnectToClient, sessionData, ourClientNum, theirClientNum);
		}
		/*
		//=====================================================================================
		*/
		static char* CL_GetXuidForLocalClient(std::int32_t controllerIndex)
		{
			return niggerware::utils::call::cdecl_<char*>(offsets::CL_GetXuidForLocalClient, controllerIndex);
		}
		/*
		//=====================================================================================
		*/
		static std::int32_t XUIDToString(std::uint64_t* xuid, char* string)
		{
			return niggerware::utils::call::cdecl_<std::int32_t>(offsets::XUIDToString, xuid, string);
		}
		/*
		//=====================================================================================
		*/
		static std::int32_t Int64ToString(std::uint64_t xuid, char* string)
		{
			return niggerware::utils::call::cdecl_<std::int32_t>(offsets::Int64ToString, xuid, string);
		}
		/*
		//=====================================================================================
		*/
		static std::uint64_t Steam_GetUid()
		{
			return niggerware::utils::call::cdecl_<std::uint64_t>(offsets::Steam_GetUid);
		}
		/*
		//=====================================================================================
		*/
		static std::uint64_t Live_GetXuid(std::int32_t controllerIndex)
		{
			return niggerware::utils::call::cdecl_<std::uint64_t>(offsets::Live_GetXuid, controllerIndex);
		}
		/*
		//=====================================================================================
		*/
		static char* Live_GetLocalClientXuidString(std::int32_t controllerIndex)
		{
			return niggerware::utils::call::cdecl_<char*>(offsets::Live_GetLocalClientXuidString, controllerIndex);
		}
		/*
		//=====================================================================================
		*/
		static std::int32_t Live_GetOurClientNum(structures::session_data_s* session)
		{
			return niggerware::utils::call::cdecl_<std::int32_t>(offsets::Live_GetOurClientNum, 0, session);
		}
		/*
		//=====================================================================================
		*/
		static structures::session_data_s* Live_GetCurrentSession()
		{
			return niggerware::utils::call::cdecl_<structures::session_data_s*>(offsets::Live_GetCurrentSession);
		}
		/*
		//=====================================================================================
		*/
		static std::int32_t Party_FindMemberByXUID(structures::party_data_s* party, std::uint64_t xuid)
		{
			return niggerware::utils::call::cdecl_<std::int32_t>(offsets::Party_FindMemberByXUID, party, xuid);
		}
		/*
		//=====================================================================================
		*/
		static std::int32_t Party_FindMember(structures::party_data_s* party, structures::netadr_s playerAddr)
		{
			return niggerware::utils::call::cdecl_<std::int32_t>(offsets::Party_FindMember, party, playerAddr);
		}
		/*
		//=====================================================================================
		*/
		static std::int32_t Session_HostNum(structures::session_data_s* session)
		{
			return niggerware::utils::call::cdecl_<std::int32_t>(offsets::Session_HostNum, session);
		}
		/*
		//=====================================================================================
		*/
		static bool Party_AreWeHost(structures::party_data_s* party)
		{
			return niggerware::utils::call::cdecl_<bool>(offsets::Party_AreWeHost, party);
		}
		/*
		//=====================================================================================
		*/
		static bool Session_IsHost(structures::session_data_s* session, std::int32_t clientnum)
		{
			return niggerware::utils::call::cdecl_<bool>(offsets::Session_IsHost, session, clientnum);
		}
		/*
		//=====================================================================================
		*/
		static bool Session_IsUserRegistered(structures::session_data_s* session, std::int32_t clientnum)
		{
			return niggerware::utils::call::cdecl_<bool>(offsets::Session_IsUserRegistered, session, clientnum);
		}
		/*
		//=====================================================================================
		*/
		static std::int32_t Session_CountTotalSlots(structures::session_data_s* session)
		{
			return niggerware::utils::call::cdecl_<std::int32_t>(offsets::Session_CountTotalSlots, session);
		}
		/*
		//=====================================================================================
		*/
		static bool PartyHost_SendPingMsg(structures::party_data_s* party, structures::netadr_s adr)
		{
			return niggerware::utils::call::cdecl_<bool>(offsets::PartyHost_SendPingMsg, party, adr);
		}
		/*
		//=====================================================================================
		*/
		static void PartyHost_StartMatch(structures::party_data_s* party)
		{
			return niggerware::utils::call::cdecl_<void>(offsets::PartyHost_StartMatch, party, 0);
		}
		/*
		//=====================================================================================
		*/
		static std::int32_t GetProtocolVersion()
		{
			return niggerware::utils::call::cdecl_<std::int32_t>(offsets::GetProtocolVersion);
		}
		/*
		//=====================================================================================
		*/
		static std::int32_t Playlist_GetVersionNumber()
		{
			return niggerware::utils::call::cdecl_<std::int32_t>(offsets::Playlist_GetVersionNumber);
		}
		/*
		//=====================================================================================
		*/
		static structures::dvar_s* Dvar_FindVar(std::string name)
		{
			return niggerware::utils::call::cdecl_<structures::dvar_s*>(offsets::Dvar_FindVar, name.c_str());
		}
		/*
		//=====================================================================================
		*/
		static std::int32_t G_GetWeaponIndexForName(std::string name)
		{
			return niggerware::utils::call::cdecl_<std::int32_t>(offsets::G_GetWeaponIndexForName, name.c_str());
		}
		/*
		//=====================================================================================
		*/
		static std::int32_t G_GivePlayerWeapon(structures::player_state_s* ps, std::uint32_t weapon, std::int32_t alternate, std::int32_t akimbo)
		{
			return niggerware::utils::call::cdecl_<std::int32_t>(offsets::G_GivePlayerWeapon, ps, weapon, alternate, akimbo);
		}
		/*
		//=====================================================================================
		*/
		static std::int32_t G_TakePlayerWeapon(structures::player_state_s* ps, std::uint32_t weapon)
		{
			return niggerware::utils::call::cdecl_<std::int32_t>(offsets::G_TakePlayerWeapon, ps, weapon);
		}
		/*
		//=====================================================================================
		*/
		static std::int32_t Add_Ammo(structures::gentity_s* entity, std::uint32_t weapon, std::int32_t alternate, std::int32_t count, std::int32_t fill)
		{
			return niggerware::utils::call::cdecl_<std::int32_t>(offsets::Add_Ammo, entity, weapon, alternate, count, fill);
		}
		/*
		//=====================================================================================
		*/
		static std::int32_t G_ModelIndex(std::string name)
		{
			return niggerware::utils::call::cdecl_<std::int32_t>(offsets::G_ModelIndex, name.c_str());
		}
		/*
		//=====================================================================================
		*/
		static std::uint16_t G_ModelName(std::int32_t index)
		{
			return niggerware::utils::call::cdecl_<std::uint16_t>(offsets::G_ModelName, index);
		}
		/*
		//=====================================================================================
		*/
		static std::int32_t G_SetModel(structures::gentity_s* entity, std::string name)
		{
			return niggerware::utils::call::cdecl_<std::int32_t>(offsets::G_SetModel, entity, name.c_str());
		}
		/*
		//=====================================================================================
		*/
		static void* Sys_GetValue(std::int32_t value)
		{
			return niggerware::utils::call::cdecl_<void*>(offsets::Sys_GetValue, value);
		}
		/*
		//=====================================================================================
		*/
		static void SV_MigrationStart()
		{
			return niggerware::utils::call::cdecl_<void>(offsets::SV_MigrationStart, 0);
		}
		/*
		//=====================================================================================
		*/
		static std::int32_t Sys_Milliseconds()
		{
			return niggerware::utils::call::cdecl_<std::int32_t>(offsets::Sys_Milliseconds);
		}
		/*
		//=====================================================================================
		*/
		static const char* SV_GetGuid(std::int32_t clientnum)
		{
			return niggerware::utils::call::cdecl_<const char*>(offsets::SV_GetGuid, clientnum);
		}
		/*
		//=====================================================================================
		*/
		static void player_die(structures::gentity_s* target, structures::gentity_s* inflictor, structures::gentity_s* attacker, structures::means_of_death_e meansofdeath, std::int32_t weapon, ImVec3* direction)
		{
			return niggerware::utils::call::cdecl_<void>(offsets::player_die, target, inflictor, attacker, 100000, meansofdeath, weapon, direction, 0, 0);
		}
		/*
		//=====================================================================================
		*/
		static void Scr_PlayerKilled(structures::gentity_s* target, structures::gentity_s* inflictor, structures::gentity_s* attacker, structures::means_of_death_e meansofdeath, std::int32_t weapon, ImVec3* direction)
		{
			return niggerware::utils::call::cdecl_<void>(offsets::Scr_PlayerKilled, target, inflictor, attacker, 100000, meansofdeath, weapon, direction, 0, 0, 0);
		}
		/*
		//=====================================================================================
		*/
		static void G_Damage(structures::gentity_s* target, structures::gentity_s* inflictor, structures::gentity_s* attacker, std::int32_t weapon)
		{
			return niggerware::utils::call::cdecl_<void>(offsets::G_Damage, target, inflictor, attacker, 0, 0, 100000, 0, 0, weapon, 0, 0, 0, 0);
		}
		/*
		//=====================================================================================
		*/
		static void G_Say(structures::gentity_s* from, structures::gentity_s* to, std::int32_t mode, std::string message)
		{
			return niggerware::utils::call::cdecl_<void>(offsets::G_Say, from, to, mode, message.c_str());
		}
		/*
		//=====================================================================================
		*/
		static bool CL_IsLocalClientInGame()
		{
			return niggerware::utils::call::cdecl_<bool>(offsets::CL_IsLocalClientInGame);
		}
		/*
		//=====================================================================================
		*/
		static bool CL_IsCgameInitialized()
		{
			return niggerware::utils::call::cdecl_<bool>(offsets::CL_IsCgameInitialized);
		}
		/*
		//=====================================================================================
		*/
		static void CG_GetPlayerViewOrigin(ImVec3* position)
		{
			return niggerware::utils::call::cdecl_<void>(offsets::CG_GetPlayerViewOrigin, 0, &structures::get_cg()->predictedPlayerState, position);
		}
		/*
		//=====================================================================================
		*/
		static structures::dobj_s* Com_GetClientDObj(std::int32_t entitynum)
		{
			return niggerware::utils::call::cdecl_<structures::dobj_s*>(offsets::Com_GetClientDObj, entitynum);
		}
		/*
		//=====================================================================================
		*/
		static std::uint32_t CG_WeaponDObjHandle(structures::player_hand_index_e handindex)
		{
			return niggerware::utils::call::cdecl_<std::uint32_t>(offsets::CG_WeaponDObjHandle, handindex);
		}
		/*
		//=====================================================================================
		*/
		static bool CG_DObjGetWorldTagPos(structures::cpose_s* pose, structures::dobj_s* entitydobj, std::uint16_t tag, ImVec3* position)
		{
			return niggerware::utils::call::cdecl_<bool>(offsets::CG_DObjGetWorldTagPos, pose, entitydobj, tag, position);
		}
		/*
		//=====================================================================================
		*/
		static bool CG_DObjGetWorldTagMatrix(structures::cpose_s* pose, structures::dobj_s* entitydobj, std::uint16_t tag, structures::orientation_s* orient)
		{
			return niggerware::utils::call::cdecl_<bool>(offsets::CG_DObjGetWorldTagMatrix, pose, entitydobj, tag, orient->axis, &orient->origin);
		}
		/*
		//=====================================================================================
		*/
		static std::uint16_t GScr_AllocString(std::string name)
		{
			return niggerware::utils::call::cdecl_<std::uint16_t>(offsets::GScr_AllocString, name.c_str());
		}
		/*
		//=====================================================================================
		*/
		static void* CG_GetBoneIndex(std::int32_t entitynum, std::uint16_t name, char* index)
		{
			return niggerware::utils::call::cdecl_<void*>(offsets::CG_GetBoneIndex, 0, entitynum, name, index);
		}
		/*
		//=====================================================================================
		*/
		static bool FX_GetBoneOrientation(std::int32_t entitynum, std::int32_t index, structures::orientation_s* orient)
		{
			return niggerware::utils::call::cdecl_<bool>(offsets::FX_GetBoneOrientation, 0, entitynum, index, orient);
		}
		/*
		//=====================================================================================
		*/
		static void CG_GetDObjOrientation(std::int32_t entitynum, structures::orientation_s* orient)
		{
			return niggerware::utils::call::cdecl_<void>(offsets::CG_GetDObjOrientation, 0, entitynum, orient->axis, &orient->origin);
		}
		/*
		//=====================================================================================
		*/
		static void XModelGetBounds(structures::xmodel_s* xmodel, structures::bounds_s* bounds)
		{
			return niggerware::utils::call::cdecl_<void>(offsets::XModelGetBounds, xmodel, bounds);
		}
		/*
		//=====================================================================================
		*/
		static void DObjPhysicsGetBounds(structures::dobj_s* dobj, structures::bounds_s* bounds)
		{
			return niggerware::utils::call::cdecl_<void>(offsets::DObjPhysicsGetBounds, dobj, bounds);
		}
		/*
		//=====================================================================================
		*/
		static void DObjGetVisibleBounds(structures::dobj_s* dobj, structures::bounds_s* bounds)
		{
			return niggerware::utils::call::cdecl_<void>(offsets::DObjGetVisibleBounds, dobj, bounds);
		}
		/*
		//=====================================================================================
		*/
		static std::int32_t CG_LocationalTrace(structures::trace_s* trace, ImVec3* from, ImVec3* to, std::int32_t skip, std::uint32_t mask)
		{
			return niggerware::utils::call::cdecl_<std::int32_t>(offsets::CG_LocationalTrace, trace, from, to, skip, mask);
		}
		/*
		//=====================================================================================
		*/
		static std::int32_t CG_TraceCapsule(structures::trace_s* trace, ImVec3* from, ImVec3* to, structures::bounds_s* bounds, std::int32_t skip, std::uint32_t mask)
		{
			return niggerware::utils::call::cdecl_<std::int32_t>(offsets::CG_TraceCapsule, trace, from, to, bounds, skip, mask);
		}
		/*
		//=====================================================================================
		*/
		static bool CG_IsPlayerReloading()
		{
			return niggerware::utils::call::cdecl_<bool>(offsets::CG_IsPlayerReloading);
		}
		/*
		//=====================================================================================
		*/
		static std::int32_t CG_GetPlayerClipAmmoCount(structures::player_hand_index_e handindex)
		{
			return niggerware::utils::call::cdecl_<std::int32_t>(offsets::CG_GetPlayerClipAmmoCount, 0, handindex);
		}
		/*
		//=====================================================================================
		*/
		static std::int32_t CG_GetPlayerWeaponAmmoStock()
		{
			return niggerware::utils::call::cdecl_<std::int32_t>(offsets::CG_GetPlayerWeaponAmmoStock);
		}
		/*
		//=====================================================================================
		*/
		static std::int32_t BG_GetClipSize(std::int32_t weapon, bool alternate)
		{
			return niggerware::utils::call::cdecl_<std::int32_t>(offsets::BG_GetClipSize, &structures::get_cg()->predictedPlayerState, weapon, alternate);
		}
		/*
		//=====================================================================================
		*/
		static void CG_CycleWeapon(std::int32_t forward)
		{
			return niggerware::utils::call::cdecl_<void>(offsets::CG_CycleWeapon, 0, forward);
		}
		/*
		//=====================================================================================
		*/
		static std::int32_t CG_TeamColor(structures::team_index_e team, std::string name, ImVec4* color)
		{
			return niggerware::utils::call::cdecl_<std::int32_t>(offsets::CG_TeamColor, team, name.c_str(), color);
		}
		/*
		//=====================================================================================
		*/
		static std::uint16_t Trace_GetEntityHitId(structures::trace_s* trace)
		{
			return niggerware::utils::call::cdecl_<std::uint16_t>(offsets::Trace_GetEntityHitId, trace);
		}
		/*
		//=====================================================================================
		*/
		static std::float_t BG_GetSurfacePenetrationDepth(structures::weapon_def_s* weapondef, std::int32_t surfacetype)
		{
			return niggerware::utils::call::cdecl_<std::float_t>(offsets::BG_GetSurfacePenetrationDepth, weapondef, surfacetype);
		}
		/*
		//=====================================================================================
		*/
		static bool BG_HasPerk(std::uint32_t* perks, std::int32_t index)
		{
			return niggerware::utils::call::cdecl_<bool>(offsets::BG_HasPerk, perks, index);
		}
		/*
		//=====================================================================================
		*/
		static bool BG_AdvanceTrace(structures::bullet_fire_params_s* fireparams, structures::bullet_trace_results_s* traceresults, std::float_t distance)
		{
			return niggerware::utils::call::cdecl_<bool>(offsets::BG_AdvanceTrace, fireparams, traceresults, distance);
		}
		/*
		//=====================================================================================
		*/
		static void CL_SetADS(bool enable)
		{
			return niggerware::utils::call::cdecl_<void>(offsets::CL_SetADS, 0, enable);
		}
		/*
		//=====================================================================================
		*/
		static void CL_SetStance(structures::stance_state_e stance)
		{
			return niggerware::utils::call::cdecl_<void>(offsets::CL_SetStance, 0, stance);
		}
		/*
		//=====================================================================================
		*/
		static void* ScrPlace_GetActivePlacement()
		{
			return niggerware::utils::call::cdecl_<void*>(offsets::ScrPlace_GetActivePlacement, 0);
		}
		/*
		//=====================================================================================
		*/
		static bool CG_WorldPosToScreenPosReal(ImVec3* world, ImVec2* screen)
		{
			return niggerware::utils::call::cdecl_<bool>(offsets::CG_WorldPosToScreenPosReal, 0, ScrPlace_GetActivePlacement(), world, screen);
		}
		/*
		//=====================================================================================
		*/
		static void UI_DrawHandlePic(std::float_t x, std::float_t y, std::float_t w, std::float_t h, std::int32_t horzalign, std::int32_t vertalign, ImVec4* color, structures::material_s* material)
		{
			return niggerware::utils::call::cdecl_<void>(offsets::UI_DrawHandlePic, ScrPlace_GetActivePlacement(), x, y, w, h, horzalign, vertalign, color, material);
		}
		/*
		//=====================================================================================
		*/
		static void CL_DrawStretchPic(std::float_t x, std::float_t y, std::float_t w, std::float_t h, std::int32_t horzalign, std::int32_t vertalign, std::float_t s1, std::float_t t1, std::float_t s2, std::float_t t2, ImVec4* color, structures::material_s* material)
		{
			return niggerware::utils::call::cdecl_<void>(offsets::CL_DrawStretchPic, ScrPlace_GetActivePlacement(), x, y, w, h, horzalign, vertalign, s1, t1, s2, t2, color, material);
		}
		/*
		//=====================================================================================
		*/
		static structures::material_s* Material_RegisterHandle(std::string name, std::int32_t imagetrack = 7)
		{
			return niggerware::utils::call::cdecl_<structures::material_s*>(offsets::Material_RegisterHandle, name.c_str(), imagetrack);
		}
		/*
		//=====================================================================================
		*/
		static const char* Material_GetName(structures::material_s* material)
		{
			return niggerware::utils::call::cdecl_<const char*>(offsets::Material_GetName, material);
		}
		/*
		//=====================================================================================
		*/
		static bool CL_GetSnapshot(std::int32_t snapshotnum, structures::snap_shot_s* snapshot)
		{
			return niggerware::utils::call::cdecl_<bool>(offsets::CL_GetSnapshot, 0, snapshotnum, snapshot);
		}
		/*
		//=====================================================================================
		*/
		static void CL_SetFOVSensitivityScale(std::float_t scale)
		{
			return niggerware::utils::call::cdecl_<void>(offsets::CL_SetFOVSensitivityScale, 0, scale);
		}
		/*
		//=====================================================================================
		*/
		static void CL_SetUserCmdAimValues(ImVec3* angles)
		{
			return niggerware::utils::call::cdecl_<void>(offsets::CL_SetUserCmdAimValues, 0, angles);
		}
		/*
		//=====================================================================================
		*/
		static void BG_AssertOffhandIndexOrNone()
		{
			return niggerware::utils::call::cdecl_<void>(offsets::BG_AssertOffhandIndexOrNone);
		}
		/*
		//=====================================================================================
		*/
		static void CL_SetUserCmdWeapons(std::int32_t weapon, std::int32_t offhand)
		{
			return niggerware::utils::call::cdecl_<void>(offsets::CL_SetUserCmdWeapons, 0, weapon, offhand);
		}
		/*
		//=====================================================================================
		*/
		static void CL_SetExtraButtons(std::int32_t bits)
		{
			return niggerware::utils::call::cdecl_<void>(offsets::CL_SetExtraButtons, 0, bits);
		}
		/*
		//=====================================================================================
		*/
		static std::int32_t BG_srand(std::int32_t* servertime)
		{
			return niggerware::utils::call::cdecl_<std::uint32_t>(offsets::BG_srand, servertime);
		}
		/*
		//=====================================================================================
		*/
		static std::float_t BG_random(std::int32_t* seed)
		{
			return niggerware::utils::call::cdecl_<std::float_t>(offsets::BG_random, seed);
		}
		/*
		//=====================================================================================
		*/
		static std::float_t BG_GetSpreadForWeapon(structures::weapon_def_s* weapondef, std::float_t* minimum, std::float_t* maximum)
		{
			return niggerware::utils::call::cdecl_<std::float_t>(offsets::BG_GetSpreadForWeapon, &structures::get_cg()->predictedPlayerState, weapondef, minimum, maximum);
		}
		/*
		//=====================================================================================
		*/
		static std::uint32_t BG_GetViewmodelWeaponIndex()
		{
			return niggerware::utils::call::cdecl_<std::uint32_t>(offsets::BG_GetViewmodelWeaponIndex, &structures::get_cg()->predictedPlayerState);
		}
		/*
		//=====================================================================================
		*/
		static structures::weapon_def_s* BG_GetPrimaryIfAltIsNotWeapon(std::uint32_t weapon)
		{
			return niggerware::utils::call::cdecl_<structures::weapon_def_s*>(offsets::BG_GetPrimaryIfAltIsNotWeapon, &structures::get_cg()->predictedPlayerState, weapon);
		}
		/*
		//=====================================================================================
		*/
		static structures::weapon_def_s* BG_GetWeaponDef(std::uint32_t weapon)
		{
			return niggerware::utils::call::cdecl_<structures::weapon_def_s*>(offsets::BG_GetWeaponDef, weapon);
		}
		/*
		//=====================================================================================
		*/
		static structures::weapon_complete_def_s* BG_GetWeaponCompleteDef(std::uint32_t weapon)
		{
			return niggerware::utils::call::cdecl_<structures::weapon_complete_def_s*>(offsets::BG_GetWeaponCompleteDef, weapon);
		}
		/*
		//=====================================================================================
		*/
		static const char* BG_GetWeaponName(std::uint32_t weapon)
		{
			return niggerware::utils::call::cdecl_<const char*>(offsets::BG_GetWeaponName, weapon);
		}
		/*
		//=====================================================================================
		*/
		static structures::means_of_death_e BG_WeaponBulletFire_GetMethodOfDeath(std::uint32_t* perks, structures::weapon_def_s* weapondef)
		{
			return niggerware::utils::call::cdecl_<structures::means_of_death_e>(offsets::BG_WeaponBulletFire_GetMethodOfDeath, perks, weapondef);
		}
		/*
		//=====================================================================================
		*/
		static bool BG_WeaponBulletFire_ShouldSpread(std::uint32_t* perks, structures::weapon_def_s* weapondef)
		{
			return niggerware::utils::call::cdecl_<std::int32_t>(offsets::BG_WeaponBulletFire_ShouldSpread, perks, weapondef);
		}
		/*
		//=====================================================================================
		*/
		static char* UI_SafeTranslateString(std::string string)
		{
			return niggerware::utils::call::cdecl_<char*>(offsets::UI_SafeTranslateString, string.c_str());
		}
		/*
		//=====================================================================================
		*/
		static std::int32_t UI_SetActiveMenu(std::int32_t menu)
		{
			return niggerware::utils::call::cdecl_<std::int32_t>(offsets::UI_SetActiveMenu, 0, menu);
		}
		/*
		//=====================================================================================
		*/
		static void G_ParseHitLocDmgTable()
		{
			return niggerware::utils::call::cdecl_<void>(offsets::G_ParseHitLocDmgTable);
		}
		/*
		//=====================================================================================
		*/
		static std::float_t G_GetWeaponHitLocationMultiplier(std::int32_t hitloc, std::uint32_t weapon)
		{
			return niggerware::utils::call::cdecl_<std::float_t>(offsets::G_GetWeaponHitLocationMultiplier, hitloc, weapon);
		}
		/*
		//=====================================================================================
		*/
		static structures::gentity_s* SV_AddTestClient()
		{
			return niggerware::utils::call::cdecl_<structures::gentity_s*>(offsets::SV_AddTestClient);
		}
		/*
		//=====================================================================================
		*/
		static bool SV_IsTestClient(std::int32_t clientnum)
		{
			return niggerware::utils::call::cdecl_<bool>(offsets::SV_IsTestClient, clientnum);
		}
		/*
		//=====================================================================================
		*/
		static void Scr_AddString(std::string value)
		{
			return niggerware::utils::call::cdecl_<void>(offsets::Scr_AddString, value.c_str());
		}
		/*
		//=====================================================================================
		*/
		static void Scr_Notify(structures::gentity_s* entity, std::uint16_t value, std::int32_t params)
		{
			return niggerware::utils::call::cdecl_<void>(offsets::Scr_Notify, entity, value, params);
		}
		/*
		//=====================================================================================
		*/
		static const char* SL_ConvertToString(std::uint16_t string)
		{
			return niggerware::utils::call::cdecl_<const char*>(offsets::SL_ConvertToString, string);
		}
		/*
		//=====================================================================================
		*/
		static std::uint16_t SL_GetString(std::string string, std::int32_t user)
		{
			return niggerware::utils::call::cdecl_<std::uint16_t>(offsets::SL_GetString, string.c_str(), user);
		}
		/*
		//=====================================================================================
		*/
		static bool DL_GetHTTPFileToDisk(std::string src, std::string dst, structures::overlapped_task_t* callback, structures::overlapped_task_t* taskslot)
		{
			return niggerware::utils::call::cdecl_<bool>(offsets::DL_GetHTTPFileToDisk, src.c_str(), dst.c_str(), callback, taskslot);
		}
		/*
		//=====================================================================================
		*/
		static structures::overlapped_task_t* TaskManager_GetOpenTaskSlot()
		{
			return niggerware::utils::call::cdecl_<structures::overlapped_task_t*>(offsets::TaskManager_GetOpenTaskSlot, offsets::storageTasks, 0, 0);
		}
		/*
		//=====================================================================================
		*/
		static void TaskManager_ClearTask(structures::overlapped_task_t* taskslot)
		{
			return niggerware::utils::call::cdecl_<void>(offsets::TaskManager_ClearTask, taskslot);
		}
		/*
		//=====================================================================================
		*/
		static void Cmd_TokenizeString(std::string string)
		{
			return niggerware::utils::call::cdecl_<void>(offsets::Cmd_TokenizeString, string.c_str());
		}
		/*
		//=====================================================================================
		*/
		static void Cmd_EndTokenizedString()
		{
			return niggerware::utils::call::cdecl_<void>(offsets::Cmd_EndTokenizedString);
		}
		/*
		//=====================================================================================
		*/
		static void CL_DisconnectError(std::string message)
		{
			return niggerware::utils::call::cdecl_<void>(offsets::CL_DisconnectError, message.c_str());
		}
		/*
		//=====================================================================================
		*/
		static void CG_GameMessage(std::string message)
		{
			return niggerware::utils::call::cdecl_<void>(offsets::CG_GameMessage, 0, message.c_str());
		}
		/*
		//=====================================================================================
		*/
		static void CG_BoldGameMessage(std::string message)
		{
			return niggerware::utils::call::cdecl_<void>(offsets::CG_BoldGameMessage, 0, message.c_str());
		}
		/*
		//=====================================================================================
		*/
		static std::float_t GetLeanFraction(std::float_t f)
		{
			return niggerware::utils::call::cdecl_<std::float_t>(offsets::GetLeanFraction, f);
		}
		/*
		//=====================================================================================
		*/
		static std::float_t AngleNormalize180(std::float_t a, std::float_t b)
		{
			return niggerware::utils::call::cdecl_<std::float_t>(offsets::AngleNormalize180, a, b);
		}
		/*
		//=====================================================================================
		*/
		static std::string XNKIDToString(structures::xnkid_s* xnkid)
		{
			return niggerware::utils::string::va
			(
				"%02X:%02X:%02X:%02X:%02X:%02X:%02X:%02X",
				xnkid->ab[0],
				xnkid->ab[1],
				xnkid->ab[2],
				xnkid->ab[3],
				xnkid->ab[4],
				xnkid->ab[5],
				xnkid->ab[6],
				xnkid->ab[7]
			);
		}
		/*
		//=====================================================================================
		*/
		static std::string XNADDRToString(structures::xnaddr_s* xnaddr)
		{
			return niggerware::utils::string::va
			(
				"%u.%u.%u.%u:%u",
				xnaddr->addrBuff.ab.ip[0],
				xnaddr->addrBuff.ab.ip[1],
				xnaddr->addrBuff.ab.ip[2],
				xnaddr->addrBuff.ab.ip[3],
				xnaddr->addrBuff.ab.port
			);
		}
		/*
		//=====================================================================================
		*/
		static std::string XNKEYToString(structures::xnkey_s* xnkey)
		{
			return niggerware::utils::string::va
			(
				"%02X:%02X:%02X:%02X:%02X:%02X:%02X:%02X - %02X:%02X:%02X:%02X:%02X:%02X:%02X:%02X",
				xnkey->ab[0],
				xnkey->ab[1],
				xnkey->ab[2],
				xnkey->ab[3],
				xnkey->ab[4],
				xnkey->ab[5],
				xnkey->ab[6],
				xnkey->ab[7],
				xnkey->ab[8],
				xnkey->ab[9],
				xnkey->ab[10],
				xnkey->ab[11],
				xnkey->ab[12],
				xnkey->ab[13],
				xnkey->ab[14],
				xnkey->ab[15]
			);
		}
		/*
		//=====================================================================================
		*/
		static bool LSP_SendPacket(std::uint16_t port, structures::netadr_s adr, const char* buf, std::size_t len)
		{
			structures::sockaddr_u from;
			from.sin.sin_family = AF_INET;
			from.sin.sin_port = htons(port);
			from.sin.sin_addr.s_addr = htonl(INADDR_ANY);

			structures::sockaddr_u to;
			NetadrToSockadr(&adr, &to.sa);

			auto sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
			bind(sock, &from.sa, sizeof(from));

			if (!sock) return false;

			auto result = sendto(sock, buf, len, 0, &to.sa, 16);
			closesocket(sock);

			if (result != SOCKET_ERROR) return true;

			result = WSAGetLastError();

			return result == WSAEWOULDBLOCK || result == WSAEADDRNOTAVAIL;
		}
		/*
		//=====================================================================================
		*/
		static bool LSP_OutOfBandData(std::uint16_t port, structures::netadr_s adr, structures::msg_s msg)
		{
			auto result = false;

			structures::large_local_s large_local(2048);

			auto buffer = large_local.get_buf();
			auto length = msg.cursize;

			if ((length + 4) <= 2048)
			{
				niggerware::utils::memory::copy(buffer, oob_flag, 4);
				niggerware::utils::memory::copy(buffer + 4, msg.data, length);

				result = LSP_SendPacket(port, adr, buffer, length + 4);
			}

			return result;
		}
		/*
		//=====================================================================================
		*/
		static bool LSP_OutOfBandPrint(std::uint16_t port, structures::netadr_s adr, std::string format)
		{
			auto result = false;

			structures::large_local_s large_local(2048);

			auto buffer = large_local.get_buf();
			auto length = format.length() + 1;

			if ((length + 4) <= 2048)
			{
				niggerware::utils::memory::copy(buffer, oob_flag, 4);
				niggerware::utils::memory::copy(buffer + 4, format.data(), length);

				result = LSP_SendPacket(port, adr, buffer, length + 4);
			}

			return result;
		}
		/*
		//=====================================================================================
		*/
		static void force_class(std::int32_t index)
		{
			Cbuf_AddText(niggerware::utils::string::va("mr %i 9 custom%i;", structures::get_client_static()->serverId, index + 1));
		}
		/*
		//=====================================================================================
		*/
		static void force_juggernaut()
		{
			Cbuf_AddText(niggerware::utils::string::va("mr %i 9 axis;", structures::get_client_static()->serverId));
		}
		/*
		//=====================================================================================
		*/
		static void force_godmode()
		{
			Cbuf_AddText(niggerware::utils::string::va("mr %i 9 gamemode;", structures::get_client_static()->serverId));
		}
		/*
		//=====================================================================================
		*/
		static void change_class()
		{
			Cbuf_AddText(niggerware::utils::string::va("mr %i 8 changeclass_opfor;", structures::get_client_static()->serverId));
		}
		/*
		//=====================================================================================
		*/
		static void change_team()
		{
			Cbuf_AddText(niggerware::utils::string::va("mr %i 8 changeteam;", structures::get_client_static()->serverId));
		}
		/*
		//=====================================================================================
		*/
		static void force_autoassign()
		{
			Cbuf_AddText(niggerware::utils::string::va("mr %i 2 autoassign;", structures::get_client_static()->serverId));
		}
		/*
		//=====================================================================================
		*/
		static void force_axis()
		{
			Cbuf_AddText(niggerware::utils::string::va("mr %i 2 axis;", structures::get_client_static()->serverId));
		}
		/*
		//=====================================================================================
		*/
		static void force_allies()
		{
			Cbuf_AddText(niggerware::utils::string::va("mr %i 2 allies;", structures::get_client_static()->serverId));
		}
		/*
		//=====================================================================================
		*/
		static void force_spectator()
		{
			Cbuf_AddText(niggerware::utils::string::va("mr %i 2 spectator;", structures::get_client_static()->serverId));
		}
		/*
		//=====================================================================================
		*/
		static void end_round()
		{
			Cbuf_AddText(niggerware::utils::string::va("mr %i -1 endround;", structures::get_client_static()->serverId));
		}
		/*
		//=====================================================================================
		*/
		static void disconnect()
		{
			Cbuf_AddText("disconnect;");
		}
		/*
		//=====================================================================================
		*/
		static bool CG_GetTagOrientation(std::int32_t entitynum, std::int32_t tag, structures::orientation_s* orientation)
		{
			char index = -2;

			if (CG_GetBoneIndex(entitynum, tag, &index))
			{
				return FX_GetBoneOrientation(entitynum, index, orientation);
			}

			return false;
		}
		/*
		//=====================================================================================
		*/
		static bool CG_ClientHasPerk(std::int32_t clientnum, std::int32_t perk)
		{
			return structures::get_client_info(clientnum)->perks[perk >> 0x5] & (0x1 << (perk & 0x1F));
		}
		/*
		//=====================================================================================
		*/
		static bool PlayerCmd_HasPerk(std::int32_t clientnum, std::int32_t perk)
		{
			return structures::get_gclient(clientnum)->ps.perks[perk >> 0x5] & (0x1 << (perk & 0x1F));
		}
		/*
		//=====================================================================================
		*/
		static void PlayerCmd_SetPerk(std::int32_t clientnum, std::int32_t perk)
		{
			structures::get_gclient(clientnum)->ps.perks[perk >> 0x5] |= (0x1 << (perk & 0x1F));
		}
		/*
		//=====================================================================================
		*/
		static void PlayerCmd_UnsetPerk(std::int32_t clientnum, std::int32_t perk)
		{
			structures::get_gclient(clientnum)->ps.perks[perk >> 0x5] &= ~(0x1 << (perk & 0x1F));
		}
		/*
		//=====================================================================================
		*/
		static std::uint64_t get_perks_after_set(std::uint32_t* perks, std::int32_t perk)
		{
			std::uint32_t temp_perks[2] = { perks[0], perks[1] };

			temp_perks[perk >> 0x5] |= (0x1 << (perk & 0x1F));

			return *std::recast<std::uint64_t*>(temp_perks);
		}
		/*
		//=====================================================================================
		*/
		static std::uint64_t get_perks_after_unset(std::uint32_t* perks, std::int32_t perk)
		{
			std::uint32_t temp_perks[2] = { perks[0], perks[1] };

			temp_perks[perk >> 0x5] &= ~(0x1 << (perk & 0x1F));

			return *std::recast<std::uint64_t*>(temp_perks);
		}
		/*
		//=====================================================================================
		*/
		static bool is_in_party(structures::party_data_s* party)
		{
			return party->party_systemActive == 1 && party->inParty;
		}
		/*
		//=====================================================================================
		*/
		static structures::party_data_s* get_active_party()
		{
			return is_in_party(structures::get_party_data()) ? structures::get_party_data() : structures::get_lobby_data();
		}
		/*
		//=====================================================================================
		*/
		static structures::session_data_s* get_current_session()
		{
			return Live_GetCurrentSession();
		}
		/*
		//=====================================================================================
		*/
		static std::int32_t get_host_num()
		{
			return Session_HostNum(get_current_session());
		}
		/*
		//=====================================================================================
		*/
		static bool is_client_host(std::int32_t clientnum)
		{
			return Session_IsHost(get_current_session(), clientnum);
		}
		/*
		//=====================================================================================
		*/
		static bool are_we_host()
		{
			return get_active_party()->areWeHost && get_active_party()->inParty;
		}
		/*
		//=====================================================================================
		*/
		static bool is_user_registered(std::int32_t clientnum)
		{
			return Session_IsUserRegistered(get_current_session(), clientnum);
		}
		/*
		//=====================================================================================
		*/
		static std::int32_t party_find_member(structures::netadr_s adr)
		{
			return Party_FindMember(get_active_party(), adr);
		}
		/*
		//=====================================================================================
		*/
		static structures::netadr_s get_client_adr(std::int32_t clientnum)
		{
			structures::netadr_s netadr;
			Live_GetPlayerAddr(&netadr, get_current_session(), clientnum);
			return netadr;
		}
		/*
		//=====================================================================================
		*/
		static structures::netadr_s get_host_adr()
		{
			return get_client_adr(get_host_num());
		}
		/*
		//=====================================================================================
		*/
		static bool is_host_netadr(structures::netadr_s adr)
		{
			return NET_CompareAdr(get_host_adr(), adr);
		}
		/*
		//=====================================================================================
		*/
		static niggerware::utils::misc::ipv4_c get_client_ip_address(structures::netadr_s netadr)
		{
			return netadr.ip.octets;
		}
		/*
		//=====================================================================================
		*/
		static niggerware::utils::misc::ipv4_c get_client_ip_address(std::int32_t clientnum)
		{
			return get_active_party()->partyMembers[clientnum].ipAddress;
		}
		/*
		//=====================================================================================
		*/
		static std::string get_client_name(std::int32_t clientnum)
		{
			return CL_IsLocalClientInGame() ? structures::get_client_info(clientnum)->name : get_active_party()->partyMembers[clientnum].name;
		}
		/*
		//=====================================================================================
		*/
		static std::uint64_t get_client_xuid(std::int32_t clientnum)
		{
			return get_active_party()->partyMembers[clientnum].xuid;
		}
		/*
		//=====================================================================================
		*/
		static std::string get_client_identity(std::int32_t clientnum)
		{
			return niggerware::utils::string::va("%s (%s) [%llu]", get_client_name(clientnum).c_str(), get_client_ip_address(clientnum).to_string().c_str(), get_client_xuid(clientnum));
		}
		/*
		//=====================================================================================
		*/
		static std::string CL_AddMessageIcon(structures::material_s* shader, std::float_t width, std::float_t height, bool flip)
		{
			auto result = 0;
			char buf[1024] = { 0 };

			__asm
			{
				movzx eax, flip
				push eax

				sub esp, 0x8

				fld height
				fstp[esp + 0x4]

				fld width
				fstp[esp + 0x0]

				push shader

				lea ecx, buf
				mov eax, 0

				call offsets::CL_AddMessageIcon

				add esp, 0x10
				mov result, eax
			}

			return buf;
		}
		/*
		//=====================================================================================
		*/
		static std::string CL_AddMessageIcon(std::string name, std::int32_t width, std::int32_t height, bool flip)
		{
			char buf[8] = { 0 };

			buf[0] = flip + 1;
			buf[1] = width;
			buf[2] = height;

			*std::recast<structures::material_s**>(&buf[3]) = Material_RegisterHandle(name);

			return niggerware::utils::string::va("^%s", buf);
		}
		/*
		//=====================================================================================
		*/
		static void CG_InterpolateEntityPosition(structures::cg_s* cg, structures::centity_s* ent)
		{
			__asm
			{
				mov esi, ent
				mov eax, cg

				call offsets::CG_InterpolateEntityPosition
			}
		}
		/*
		//=====================================================================================
		*/
		static std::string crashbox()
		{
			return CL_AddMessageIcon("postfx", 61, 61, false);
		}
		/*
		//=====================================================================================
		*/
		static std::string convert_text_to_hex(std::string text)
		{
			std::string data;

			for (auto& c : text)
				data += niggerware::utils::string::va("%02X", std::stcast<std::uint8_t>(c));

			return data + "00";
		}
		/*
		//=====================================================================================
		*/
		static std::string insert_newline_chars(std::string text)
		{
			text = niggerware::utils::string::find_and_replace(text, ph_newline_char, "\n");

			return text;
		}
		/*
		//=====================================================================================
		*/
		static std::string insert_tab_chars(std::string text)
		{
			text = niggerware::utils::string::find_and_replace(text, ph_tab_char, "\t");

			return text;
		}
		/*
		//=====================================================================================
		*/
		static std::string insert_hex_chars(std::string text)
		{
			std::size_t pos;

			while ((pos = niggerware::utils::string::to_lower(text).find(niggerware::utils::string::to_lower(ph_hex_value))) != std::string::npos)
				text.replace(pos, std::strlen(ph_hex_value) + 2, 1, std::stcast<char>(niggerware::utils::string::stoul(text.substr(pos + std::strlen(ph_hex_value), 2), nullptr, 0x10)));

			return text;
		}
		/*
		//=====================================================================================
		*/
		static std::string insert_random_color(std::string text)
		{
			static std::random_device random_device;
			static std::uniform_int_distribution random_color_code(0, 9);

			std::size_t pos;

			while ((pos = niggerware::utils::string::to_lower(text).find(niggerware::utils::string::to_lower(ph_random_color))) != std::string::npos)
				text.replace(pos, std::strlen(ph_random_color), "^" + std::to_string(random_color_code(random_device)));

			return text;
		}
		/*
		//=====================================================================================
		*/
		static std::string insert_crash_shader(std::string text)
		{
			text = niggerware::utils::string::find_and_replace(text, ph_crash, crashbox());

			return text;
		}
		/*
		//=====================================================================================
		*/
		static std::string parse_place_holders(std::string text)
		{
			text = insert_newline_chars(text);
			text = insert_tab_chars(text);
			text = insert_hex_chars(text);
			text = insert_random_color(text);
			text = insert_crash_shader(text);

			return text;
		}
		/*
		//=====================================================================================
		*/
		static std::string strip_color_codes(std::string text)
		{
			text = niggerware::utils::string::find_and_erase(text, "^0");
			text = niggerware::utils::string::find_and_erase(text, "^1");
			text = niggerware::utils::string::find_and_erase(text, "^2");
			text = niggerware::utils::string::find_and_erase(text, "^3");
			text = niggerware::utils::string::find_and_erase(text, "^4");
			text = niggerware::utils::string::find_and_erase(text, "^5");
			text = niggerware::utils::string::find_and_erase(text, "^6");
			text = niggerware::utils::string::find_and_erase(text, "^7");
			text = niggerware::utils::string::find_and_erase(text, "^8");
			text = niggerware::utils::string::find_and_erase(text, "^9");

			return text;
		}
		/*
		//=====================================================================================
		*/
		static std::string strip_material_handles(std::string text)
		{
			text = niggerware::utils::string::find_and_erase(text, "^\x01");
			text = niggerware::utils::string::find_and_erase(text, "^\x02");

			return text;
		}
		/*
		//=====================================================================================
		*/
		static std::string strip_modifiers(std::string text)
		{
			text = strip_color_codes(text);
			text = strip_material_handles(text);

			return text;
		}
		/*
		//=====================================================================================
		*/
		static bool are_valid_material_chars(std::string text)
		{
			if (text.empty())
			{
				return false;
			}

			for (auto& c : text)
			{
				if (!::isalnum(c) && c != '$' && c != '/' && c != '_')
				{
					return false;
				}
			}

			return true;
		}
		/*
		//=====================================================================================
		*/
		static bool Material_Is2D(structures::material_s* material)
		{
			for (auto i{ 0u }; i < std::to_array(material->techniqueSet->techniques).size(); i++)
			{
				if (material->techniqueSet->techniques[i])
				{
					return false;
				}
			}

			return true;
		}
		/*
		//=====================================================================================
		*/
		static bool is_valid_material(structures::material_s* material)
		{
			if (!material || !material->textureCount || !material->textureTable)
			{
				return false;
			}

			for (auto i{ 0 }; i < material->textureCount; i++)
			{
				if (!material->textureTable[i].u.image || !material->textureTable[i].u.image->texture.map)
				{
					return false;
				}
			}

			return true;
		}
		/*
		//=====================================================================================
		*/
		static bool is_valid_material_name(std::string name)
		{
			structures::material_name_s material;

			if (name.size() > 1)
			{
				material.flip = name.at(1);

				if (material.flip == '\x01' || material.flip == '\x02')
				{
					if (name.size() > 4)
					{
						auto material_offset = *std::recast<std::uintptr_t*>(&name[4]);
						material.handle = std::recast<structures::material_s*>(material_offset);

						if (material_offset % 4)
						{
							return false;
						}

						if (!niggerware::utils::memory::is_address_within_section(material_offset, ".data"))
						{
							return false;
						}

						else if (!is_valid_material(material.handle))
						{
							return false;
						}
					}

					else
					{
						return false;
					}
				}
			}

			return true;
		}
		/*
		//=====================================================================================
		*/
		static std::size_t find_invalid_materials(std::string text)
		{
			std::size_t pos = 0u;

			while ((pos = text.find('^', pos)) != std::string::npos)
			{
				if (!is_valid_material_name(text.substr(pos)))
				{
					return pos;
				}

				pos++;
			}

			return std::string::npos;
		}
		/*
		//=====================================================================================
		*/
		static std::string parse_place_holders(std::string text, std::uint32_t attacker, std::uint32_t victim)
		{
			text = niggerware::utils::string::find_and_replace(text, ph_attacker, get_client_name(attacker));
			text = niggerware::utils::string::find_and_replace(text, ph_victim, get_client_name(victim));
			text = niggerware::utils::string::find_and_replace(text, ph_ip, get_client_ip_address(victim).to_string());

			text = parse_place_holders(text);

			return text;
		}
		/*
		//=====================================================================================
		*/
		static void show_place_holder_info()
		{
			if (ImGui::GetMouseCursor() == ImGuiMouseCursor_TextInput)
			{
				ImGui::BeginTooltipEx(0, ImGuiTooltipFlags_OverridePreviousTooltip);
				ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);

				ImGui::TextUnformatted(niggerware::utils::string::va
				(
					"%s = your name\n%s = their name\n%s = their ip\n%s = crash box\n%s = random color\n%s = newline char\n%s = tab char\n%s = hex value",
					ph_attacker, ph_victim, ph_ip, ph_crash, ph_random_color, ph_newline_char, ph_tab_char, ph_hex_value
				).c_str());

				ImGui::PopStyleColor();
				ImGui::EndTooltip();
			}
		}
		/*
		//=====================================================================================
		*/
		static ImVec4 get_player_list_color(std::int32_t clientnum)
		{
			ImVec4 color;

			CG_TeamColor(structures::get_client_info(clientnum)->team, "g_ScoresColor", &color);

			return { color.x, color.y, color.z, 1.0f };
		}
		/*
		//=====================================================================================
		*/
		static bool is_in_game_not_spectating()
		{
			return
			(
				(structures::get_cg()->predictedPlayerState.otherFlags & other_flag_isingame) &&
				!(structures::get_cg()->predictedPlayerState.otherFlags & other_flag_spectating)
			);
		}
		/*
		//=====================================================================================
		*/
		static bool is_client_valid(std::int32_t clientnum)
		{
			return CL_IsLocalClientInGame() ? structures::get_client_info(clientnum)->infoValid : is_user_registered(clientnum);
		}
		/*
		//=====================================================================================
		*/
		static std::string get_weapon_name_complete(std::uint32_t weapon)
		{
			if (auto weapon_complete_def{ BG_GetWeaponCompleteDef(weapon) }; weapon_complete_def && weapon_complete_def->name)
			{
				return UI_SafeTranslateString(weapon_complete_def->name);
			}

			return {};
		}
		/*
		//=====================================================================================
		*/
		static std::string get_weapon_display_name(std::uint32_t weapon)
		{
			if (auto weapon_complete_def{ BG_GetWeaponCompleteDef(weapon) }; weapon_complete_def && weapon_complete_def->localizedName)
			{
				return UI_SafeTranslateString(weapon_complete_def->localizedName);
			}

			return {};
		}
		/*
		//=====================================================================================
		*/
		static std::vector<std::string> get_all_weapon_names()
		{
			std::vector<std::string> buf;

			for (auto i{ 0 }; i < weapon_count; i++)
			{
				auto entry = structures::get_weapon_complete_def(i);
				if (!entry)
					continue;

				auto name = entry->name;
				if (!name)
					continue;

				buf.push_back(name);
			}

			return buf;
		}
		/*
		//=====================================================================================
		*/
		static std::string get_model_config_string(std::uint32_t index)
		{
			return CL_GetConfigString(index + 1125);
		}
		/*
		//=====================================================================================
		*/
		static std::vector<std::string> get_all_model_names()
		{
			std::vector<std::string> buf;

			for (auto i{ 1 }; i < max_models; i++)
			{
				auto name = get_model_config_string(i);
				if (name.empty())
					continue;

				buf.push_back(name);
			}

			return buf;
		}
		/*
		//=====================================================================================
		*/
		static structures::riot_shield_held_e entity_has_riotshield(std::int32_t entitynum)
		{
			if (auto weapon_name_complete{ get_weapon_name_complete(structures::get_centity(entitynum)->nextState.weapon) }; !weapon_name_complete.empty())
			{
				if (niggerware::utils::string::does_contain(weapon_name_complete, "riotshield") && niggerware::utils::string::does_contain(structures::get_client_info(entitynum)->backModel[0], "shield"))
				{
					return structures::riotshield_held_both;
				}

				else if (niggerware::utils::string::does_contain(weapon_name_complete, "riotshield"))
				{
					return structures::riotshield_held_primary;
				}

				else if (niggerware::utils::string::does_contain(structures::get_client_info(entitynum)->backModel[0], "shield"))
				{
					return structures::riotshield_held_secondary;
				}
			}

			return structures::riotshield_held_none;
		}
		/*
		//=====================================================================================
		*/
		static bool entity_is_shielded(std::int32_t entitynum, std::float_t yaw)
		{
			return
			(
				(entity_has_riotshield(entitynum) == structures::riotshield_held_primary && !angle_compare_180(yaw)) ||
				(entity_has_riotshield(entitynum) == structures::riotshield_held_secondary && angle_compare_180(yaw)) ||
				(entity_has_riotshield(entitynum) == structures::riotshield_held_both)
			);
		}
		/*
		//=====================================================================================
		*/
		static bool is_player_out_of_ammo()
		{
			return
			(
				CG_IsPlayerReloading() ||
				((CG_GetPlayerClipAmmoCount(structures::weapon_hand_right) + CG_GetPlayerClipAmmoCount(structures::weapon_hand_left)) == 0) ||
				(entity_has_riotshield(structures::get_cg()->predictedPlayerState.clientNum) == structures::riotshield_held_primary) ||
				(entity_has_riotshield(structures::get_cg()->predictedPlayerState.clientNum) == structures::riotshield_held_both)
			);
		}
		/*
		//=====================================================================================
		*/
		static structures::vehicle_weapon_e using_vehicle_weapon()
		{
			if (auto weapon_name_complete{ get_weapon_name_complete(BG_GetViewmodelWeaponIndex()) }; !weapon_name_complete.empty())
			{
				if (niggerware::utils::string::does_contain(weapon_name_complete, "predator"))
				{
					return structures::vehicle_weapon_predator;
				}

				else if (niggerware::utils::string::does_contain(weapon_name_complete, "remote") || niggerware::utils::string::does_contain(weapon_name_complete, "ac130"))
				{
					return structures::vehicle_weapon_killstreak;
				}
			}

			return structures::vehicle_weapon_none;
		}
		/*
		//=====================================================================================
		*/
		static structures::akimbo_mode_e get_akimbo_mode()
		{
			if (structures::get_cg()->predictedPlayerState.akimboPrimary && structures::get_cg()->predictedPlayerState.akimboSecondary)
			{
				return structures::akimbo_mode_flipped;
			}

			else if (niggerware::utils::string::does_contain(get_weapon_name_complete(BG_GetViewmodelWeaponIndex()), "akimbo"))
			{
				return structures::akimbo_mode_normal;
			}

			else
			{
				return structures::akimbo_mode_none;
			}
		}
		/*
		//=====================================================================================
		*/
		static std::int32_t get_left_hand_fire_button()
		{
			if (get_akimbo_mode() == structures::akimbo_mode_flipped)
			{
				return structures::cmd_button_throw;
			}

			else
			{
				return structures::cmd_button_attack;
			}
		}
		/*
		//=====================================================================================
		*/
		static std::int32_t get_right_hand_fire_button()
		{
			if (get_akimbo_mode() == structures::akimbo_mode_flipped)
			{
				return structures::cmd_button_attack;
			}

			else
			{
				return structures::cmd_button_throw;
			}
		}
		/*
		//=====================================================================================
		*/
		static bool is_third_person()
		{
			return Dvar_FindVar("cg_thirdPerson")->current.enabled;
		}
		/*
		//=====================================================================================
		*/
		static std::uint32_t get_connection_state()
		{
			return structures::get_client_ui_active()->connectionState;
		}
		/*
		//=====================================================================================
		*/
		static bool is_connection_state(std::uint32_t state)
		{
			return get_connection_state() == state;
		}
		/*
		//=====================================================================================
		*/
		static ImVec3 get_view_origin()
		{
			ImVec3 view_origin;

			if (using_vehicle_weapon() > structures::vehicle_weapon_none)
			{
				view_origin = structures::get_cg()->refdef.view.org;
			}

			else
			{
				CG_GetPlayerViewOrigin(&view_origin);
			}

			return view_origin;
		}
		/*
		//=====================================================================================
		*/
		static ImVec3 get_view_angles()
		{
			if (using_vehicle_weapon() > structures::vehicle_weapon_none)
			{
				return structures::get_cg()->predictedPlayerState.viewAngles;
			}

			else
			{
				return structures::get_cg()->refDefViewAngles;
			}
		}
		/*
		//=====================================================================================
		*/
		static std::float_t get_bullet_range()
		{
			if (auto weapon_def{ BG_GetWeaponDef(BG_GetViewmodelWeaponIndex()) }; weapon_def && weapon_def->weaponClass == structures::weapclass_spread)
			{
				return weapon_def->damageRange;
			}

			return *std::recast<std::float_t*>(offsets::bullet_range);
		}
		/*
		//=====================================================================================
		*/
		static std::chrono::milliseconds get_frame_time()
		{
			return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::duration<std::float_t>(ImGui::GetIO().DeltaTime));
		}
	}
}

//=====================================================================================

#include "Notification.hpp"

//=====================================================================================