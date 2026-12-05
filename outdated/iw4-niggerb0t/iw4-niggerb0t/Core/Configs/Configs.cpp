//=====================================================================================

#include "../../StdAfx.hpp"

//=====================================================================================

namespace iw4
{
	configs_c configs;

	configs_c::configs_c()
	{
		aimbot_mode = add_int("Mode", { "Off", "Manual", "Auto" }, aimbot_mode_off, aimbot_mode_off, aimbot_mode_max);

		auto_zoom = add_bool("Autozoom", false);
		auto_fire = add_bool("Autofire", false);
		auto_wall = add_bool("Autowall", false);
		silent_aim = add_bool("Silent-Aim", false);

		sort_algorithm_targets = add_int("Sort Algorithm Targets", { "Distance", "Damage", "Field of View" }, sort_algorithm_distance, sort_algorithm_distance, sort_algorithm_max);
		sort_algorithm_bones = add_int("Sort Algorithm Bones", { "Distance", "Damage", "Field of View" }, sort_algorithm_distance, sort_algorithm_distance, sort_algorithm_max);
		kill_sounds = add_int("Kill Sounds", { "Off", "Male", "Female" }, kill_sounds_off, kill_sounds_off, kill_sounds_max);
		hit_marker_sounds = add_bool("Hitmarker Sounds", false);
		multi_threading = add_bool("Multithreading", false);

		no_recoil = add_int("No-Recoil", { "Off", "Visual", "Real" }, no_recoil_off, no_recoil_off, no_recoil_max);
		no_flinch = add_int("No-Flinch", { "Off", "Visual", "Real" }, no_flinch_off, no_flinch_off, no_flinch_max);
		no_spread = add_bool("No-Spread", false);
		no_bob = add_bool("No-Bob", false);
		no_flash = add_bool("No-Flash", false);
		quick_reload = add_bool("Quick-Reload", false);

		anti_aim_pitch_default = add_int("Pitch Default", { "Off", "Zero", "Up", "Down", "Jitter", "Random", "Reverse", "Custom" }, anti_aim_pitch_off, anti_aim_pitch_off, anti_aim_pitch_max);
		anti_aim_yaw_default = add_int("Yaw Default", { "Off", "Spin", "Jitter", "Random", "Reverse", "Custom" }, anti_aim_yaw_off, anti_aim_yaw_off, anti_aim_yaw_max);
		anti_aim_roll_default = add_int("Roll Default", { "Off", "Spin", "Jitter", "Random", "Inverse", "Custom" }, anti_aim_roll_off, anti_aim_roll_off, anti_aim_roll_max);

		anti_aim_pitch_on_sprint = add_int("Pitch On Sprint", { "Off", "Zero", "Up", "Down", "Jitter", "Random", "Reverse", "Custom" }, anti_aim_pitch_off, anti_aim_pitch_off, anti_aim_pitch_max);
		anti_aim_yaw_on_sprint = add_int("Yaw On Sprint", { "Off", "Spin", "Jitter", "Random", "Reverse", "Custom" }, anti_aim_yaw_off, anti_aim_yaw_off, anti_aim_yaw_max);
		anti_aim_roll_on_sprint = add_int("Roll On Sprint", { "Off", "Spin", "Jitter", "Random", "Inverse", "Custom" }, anti_aim_roll_off, anti_aim_roll_off, anti_aim_roll_max);

		anti_aim_pitch_on_mantle_hint = add_int("Pitch On Mantle Hint", { "Off", "Zero", "Up", "Down", "Jitter", "Random", "Reverse", "Custom" }, anti_aim_pitch_off, anti_aim_pitch_off, anti_aim_pitch_max);
		anti_aim_yaw_on_mantle_hint = add_int("Yaw On Mantle Hint", { "Off", "Spin", "Jitter", "Random", "Reverse", "Custom" }, anti_aim_yaw_off, anti_aim_yaw_off, anti_aim_yaw_max);
		anti_aim_roll_on_mantle_hint = add_int("Roll On Mantle Hint", { "Off", "Spin", "Jitter", "Random", "Inverse", "Custom" }, anti_aim_roll_off, anti_aim_roll_off, anti_aim_roll_max);

		anti_aim_pitch_on_target = add_int("Pitch On Target", { "Off", "Zero", "Up", "Down", "Jitter", "Random", "Reverse", "Custom" }, anti_aim_pitch_off, anti_aim_pitch_off, anti_aim_pitch_max);
		anti_aim_yaw_on_target = add_int("Yaw On Target", { "Off", "Spin", "Jitter", "Random", "Reverse", "Custom" }, anti_aim_yaw_off, anti_aim_yaw_off, anti_aim_yaw_max);
		anti_aim_roll_on_target = add_int("Roll On Target", { "Off", "Spin", "Jitter", "Random", "Inverse", "Custom" }, anti_aim_roll_off, anti_aim_roll_off, anti_aim_roll_max);

		anti_aim_spin_speed = add_float("Spin Speed", 0.0f, -90.0f, 90.0f);

		anti_aim_shield_pitch_shift = add_float("Shield Pitch Shift", 0.0f, -70.0f, 70.0f);
		anti_aim_shield_yaw_shift = add_float("Shield Yaw Shift", 0.0f, -180.0f, 180.0f);

		anti_aim_custom_pitch = add_float("Custom Pitch", 0.0f, -70.0f, 70.0f);
		anti_aim_custom_yaw = add_float("Custom Yaw", 0.0f, -180.0f, 180.0f);
		anti_aim_custom_roll = add_float("Custom Roll", 0.0f, -180.0f, 180.0f);

		anti_aim_mantle_check = add_bool("Mantle Check", false);
		anti_aim_snap_aim = add_bool("Snap-Aim", false);

		bones_inclusion = add_int("Inclusion", { "Off", "Priorities Only", "Riotshielders Only", "Priorities + Riotshielders", "Everyone" }, bone_scan_off, bone_scan_off, bone_scan_max);
		bones_selection = add_int("Selection", {}, 0);

		esp_mode = add_int("Mode", { "Off", "Axis", "Allies", "Full" }, esp_mode_off, esp_mode_off, esp_mode_max);
		hide_from_obs = add_bool("Hide From OBS", false);

		esp_boxes = add_int("Boxes", { "Off", "Border", "Corner", "Border Filled", "Corner Filled", "Border 3D", "Corner 3D" }, esp_boxes_off, esp_boxes_off, esp_boxes_max);
		esp_bones = add_int("Bones", { "Off", "Dots", "Lines" }, esp_bones_off, esp_bones_off, esp_bones_max);
		esp_snap_lines = add_int("Snaplines", { "Off", "Top", "Center", "Bottom", "Alternating 1", "Alternating 2" }, esp_snap_lines_off, esp_snap_lines_off, esp_snap_lines_max);
		esp_entities = add_int("Entities", { "Off", "Info", "Border 3D", "Corner 3D" }, esp_entities_off, esp_entities_off, esp_entities_max);
		esp_distances = add_bool("Distances", false);
		esp_names = add_bool("Names", false);
		esp_weapons = add_bool("Weapons", false);
		esp_shield_bounding_box = add_bool("Shield Bounding Box", false);
		esp_multi_points = add_bool("Multipoints", false);
		esp_aim_pos = add_bool("Aim Pos", false);
		esp_items = add_bool("Items", false);
		esp_missiles = add_bool("Missiles", false);
		esp_turrets = add_bool("Turrets", false);
		esp_helicopters = add_bool("Helicopters", false);
		esp_planes = add_bool("Planes", false);
		esp_cross_hair = add_bool("Crosshair", false);
		esp_bullet_tracers = add_bool("Bullet Tracers", false);
		esp_threat_warning = add_bool("Threat Warning", false);

		esp_compass = add_bool("Compass", false);
		esp_radar = add_bool("Radar", false);

		color_axis_visible = add_color("Axis Visible:", { 0.0f, 1.0f, 0.5f, 1.0f });
		rgb_colors.push_back({ &color_axis_visible, {} });
		color_axis_visible_text = add_color("Axis Visible Text:", { 0.0f, 1.0f, 0.5f, 1.0f });
		rgb_colors.push_back({ &color_axis_visible_text, {} });
		color_axis_visible_outline = add_color("Axis Visible Outline:", { 0.0f, 0.0f, 0.0f, 1.0f });
		rgb_colors.push_back({ &color_axis_visible_outline, {} });
		color_axis_occluded = add_color("Axis Occluded:", { 0.0f, 1.0f, 0.5f, 1.0f });
		rgb_colors.push_back({ &color_axis_occluded, {} });
		color_axis_occluded_text = add_color("Axis Occluded Text:", { 0.0f, 1.0f, 0.5f, 1.0f });
		rgb_colors.push_back({ &color_axis_occluded_text, {} });
		color_axis_occluded_outline = add_color("Axis Occluded Outline:", { 0.0f, 0.0f, 0.0f, 1.0f });
		rgb_colors.push_back({ &color_axis_occluded_outline, {} });
		color_allies_visible = add_color("Allies Visible:", { 1.0f, 1.0f, 1.0f, 1.0f });
		rgb_colors.push_back({ &color_allies_visible, {} });
		color_allies_visible_text = add_color("Allies Visible Text:", { 1.0f, 1.0f, 1.0f, 1.0f });
		rgb_colors.push_back({ &color_allies_visible_text, {} });
		color_allies_visible_outline = add_color("Allies Visible Outline:", { 0.0f, 0.0f, 0.0f, 1.0f });
		rgb_colors.push_back({ &color_allies_visible_outline, {} });
		color_allies_occluded = add_color("Allies Occluded:", { 1.0f, 1.0f, 1.0f, 1.0f });
		rgb_colors.push_back({ &color_allies_occluded, {} });
		color_allies_occluded_text = add_color("Allies Occluded Text:", { 1.0f, 1.0f, 1.0f, 1.0f });
		rgb_colors.push_back({ &color_allies_occluded_text, {} });
		color_allies_occluded_outline = add_color("Allies Occluded Outline:", { 0.0f, 0.0f, 0.0f, 1.0f });
		rgb_colors.push_back({ &color_allies_occluded_outline, {} });
		color_entities = add_color("Entities:", { 1.0f, 1.0f, 1.0f, 1.0f });
		rgb_colors.push_back({ &color_entities, {} });
		color_entities_text = add_color("Entities Text:", { 1.0f, 1.0f, 1.0f, 1.0f });
		rgb_colors.push_back({ &color_entities_text, {} });
		color_entities_outline = add_color("Entities Outline:", { 0.0f, 0.0f, 0.0f, 1.0f });
		rgb_colors.push_back({ &color_entities_outline, {} });
		color_riot_shielders = add_color("Riotshielders:", { 0.0f, 0.0f, 0.0f, 0.0f });
		rgb_colors.push_back({ &color_riot_shielders, {} });
		color_riot_shielders_text = add_color("Riotshielders Text:", { 0.0f, 0.0f, 0.0f, 0.0f });
		rgb_colors.push_back({ &color_riot_shielders_text, {} });
		color_riot_shielders_outline = add_color("Riotshielders Outline:", { 0.0f, 0.0f, 0.0f, 0.0f });
		rgb_colors.push_back({ &color_riot_shielders_outline, {} });
		color_aimbot_target = add_color("Aimbot Target:", { 1.0f, 0.0f, 0.25f, 1.0f });
		rgb_colors.push_back({ &color_aimbot_target, {} });
		color_aimbot_target_text = add_color("Aimbot Target Text:", { 1.0f, 0.0f, 0.25f, 1.0f });
		rgb_colors.push_back({ &color_aimbot_target_text, {} });
		color_aimbot_target_outline = add_color("Aimbot Target Outline:", { 0.0f, 0.0f, 0.0f, 1.0f });
		rgb_colors.push_back({ &color_aimbot_target_outline, {} });
		color_anti_aim_target = add_color("Anti-Aim Target:", { 1.0f, 1.0f, 0.25f, 1.0f });
		rgb_colors.push_back({ &color_anti_aim_target, {} });
		color_anti_aim_target_text = add_color("Anti-Aim Target Text:", { 1.0f, 1.0f, 0.25f, 1.0f });
		rgb_colors.push_back({ &color_anti_aim_target_text, {} });
		color_anti_aim_target_outline = add_color("Anti-Aim Target Outline:", { 0.0f, 0.0f, 0.0f, 1.0f });
		rgb_colors.push_back({ &color_anti_aim_target_outline, {} });
		color_prioritized = add_color("Prioritized:", { 1.0f, 1.0f, 0.25f, 1.0f });
		rgb_colors.push_back({ &color_prioritized, {} });
		color_prioritized_text = add_color("Prioritized Text:", { 1.0f, 1.0f, 0.25f, 1.0f });
		rgb_colors.push_back({ &color_prioritized_text, {} });
		color_prioritized_outline = add_color("Prioritized Outline:", { 0.0f, 0.0f, 0.0f, 1.0f });
		rgb_colors.push_back({ &color_prioritized_outline, {} });
		color_shield_bounding_box = add_color("Shield Bounding Box:", { 1.0f, 1.0f, 1.0f, 1.0f });
		rgb_colors.push_back({ &color_shield_bounding_box, {} });
		color_multi_points = add_color("Multipoints:", { 1.0f, 1.0f, 1.0f, 1.0f });
		rgb_colors.push_back({ &color_multi_points, {} });
		color_multi_points_outline = add_color("Multipoints Outline:", { 0.0f, 0.0f, 0.0f, 1.0f });
		rgb_colors.push_back({ &color_multi_points_outline, {} });
		color_aim_pos = add_color("Aim Pos:", { 1.0f, 1.0f, 1.0f, 1.0f });
		rgb_colors.push_back({ &color_aim_pos, {} });
		color_aim_pos_outline = add_color("Aim Pos Outline:", { 0.0f, 0.0f, 0.0f, 1.0f });
		rgb_colors.push_back({ &color_aim_pos_outline, {} });
		color_cross_hair = add_color("Crosshair:", { 1.0f, 1.0f, 1.0f, 1.0f });
		rgb_colors.push_back({ &color_cross_hair, {} });
		color_tracer_line = add_color("Tracer Line:", { 1.0f, 0.0f, 0.0f, 1.0f }, 1000.0f);
		rgb_colors.push_back({ &color_tracer_line, {} });
		color_tracer_hit = add_color("Tracer Hit:", { 1.0f, 1.0f, 1.0f, 1.0f });
		rgb_colors.push_back({ &color_tracer_hit, {} });
		color_tracer_hit_outline = add_color("Tracer Hit Outline:", { 0.0f, 0.0f, 0.0f, 1.0f });
		rgb_colors.push_back({ &color_tracer_hit_outline, {} });
		color_threat_warning = add_color("Threat Warning:", { 1.0f, 1.0f, 1.0f, 0.125f });
		rgb_colors.push_back({ &color_threat_warning, {} });

		chams_mode = add_int("Mode", { "Off", "Axis", "Allies", "Full" }, chams_mode_off, chams_mode_off, chams_mode_max);
		chams_wire_frame = add_int("Wireframe", { "Off", "Occluded", "Visible", "Full" }, wire_frame_mode_off, wire_frame_mode_off, wire_frame_mode_max);

		chams_wall_hack = add_bool("Wallhack", false);
		chams_view_model = add_bool("Viewmodel", false);
		chams_weapons = add_bool("Weapons", false);
		chams_sky = add_bool("Sky", false);
		chams_glass = add_bool("Glass", false);
		chams_no_smoke = add_bool("No-Smoke", false);

		chams_axis_visible = add_color("Axis Visible:", { 1.0f, 1.0f, 1.0f, 1.0f });
		rgb_colors.push_back({ &chams_axis_visible, {} });
		chams_axis_occluded = add_color("Axis Occluded:", { 0.0f, 1.0f, 0.5f, 1.0f });
		rgb_colors.push_back({ &chams_axis_occluded, {} });
		chams_allies_visible = add_color("Allies Visible:", { 1.0f, 1.0f, 1.0f, 1.0f });
		rgb_colors.push_back({ &chams_allies_visible, {} });
		chams_allies_occluded = add_color("Allies Occluded:", { 0.0f, 1.0f, 0.5f, 1.0f });
		rgb_colors.push_back({ &chams_allies_occluded, {} });
		chams_view_model_visible = add_color("Viewmodel Visible:", { 1.0f, 1.0f, 1.0f, 1.0f });
		rgb_colors.push_back({ &chams_view_model_visible, {} });
		chams_view_model_occluded = add_color("Viewmodel Occluded:", { 0.0f, 1.0f, 0.5f, 1.0f });
		rgb_colors.push_back({ &chams_view_model_occluded, {} });
		chams_weapons_visible = add_color("Weapons Visible:", { 1.0f, 0.0f, 0.25f, 0.0f });
		rgb_colors.push_back({ &chams_weapons_visible, {} });
		chams_weapons_occluded = add_color("Weapons Occluded:", { 1.0f, 0.0f, 0.25f, 0.0f });
		rgb_colors.push_back({ &chams_weapons_occluded, {} });
		chams_sky_visible = add_color("Sky Visible:", { 0.0f, 0.0f, 0.0f, 1.0f });
		rgb_colors.push_back({ &chams_sky_visible, {} });

		apply_prediction = add_bool("Apply Prediction", false);
		lagometer = add_bool("Lagometer", false);
		full_auto_all_weapons = add_bool("Full-Auto All Weapons", false);

		freeze_server = add_bool("Freeze Server", false);

		third_person = add_bool("Third Person", false);
		team_killer = add_bool("Team Killer", false);
		bunny_hop = add_bool("Bunny Hop", false);

		debug_mode = add_bool("Debug Mode", false);

		aim_bone = add_int("Aimbone", [&]() { std::vector<std::string> v; for (auto& [key, value] : structures::bone_names) v.push_back(value.first); return v; } (), structures::bone_helmet, structures::bone_helmet, structures::bone_max);
		aim_angle = add_float("Aimangle", 180.0f, 1.0f, 180.0f);
		aim_power = add_float("Aimpower", 100.0f, 1.0f, 100.0f);
		min_damage = add_float("Min Damage", 0.0f, 0.0f, 50.0f);
		fire_rate_limiter = add_float("Firerate Limiter", 0.0f, 0.0f, 1000.0f);
		auto_aim_time = add_float("Autoaim Time", 0.0f, 0.0f, 1000.0f);
		auto_aim_delay = add_float("Autoaim Delay", 0.0f, 0.0f, 1000.0f);
		auto_zoom_delay = add_float("Autozoom Delay", 0.0f, 0.0f, 1000.0f);
		auto_fire_delay = add_float("Autofire Delay", 0.0f, 0.0f, 1000.0f);
		fake_lag = add_float("Fake Lag", 0.0f, 0.0f, 1000.0f);
		multipoint_divisor = add_float("Multipoint Divisor", 1.0f, 1.0f, 10.0f);
		multipoint_radius = add_float("Multipoint Radius", 0.0f, 0.0f, 2.0f);
		third_person_hotkey = add_int("Third Person Hotkey", {}, 0);
		air_stuck_hotkey = add_int("Airstuck Hotkey", {}, 0);

		kill_spam = add_bool("Killspam", false);
		kill_spam_message_from_victim = add_bool("Killspam Message From Victim", false);
		mock_chat = add_bool("Mock Chat", false);
		name_stealer = add_bool("Name Stealer", false);
		kill_spam_message = add_string("Killspam Message", "");
		mock_chat_message = add_string("Mock Chat Message", "");
		end_round_hotkey = add_int("End Round Hotkey", {}, 0);
		voice_chat_hotkey = add_int("Voice Chat Hotkey", {}, 0);

		field_of_view = add_float("Field Of View", 65.0f, 65.0f, 120.0f);
		third_person_range = add_float("Third Person Range", 65.0f, 65.0f, 120.0f);
		frames_per_second = add_float("Frames Per Second", 85.0f, 0.0f, 240.0f);

		change_name = add_string("Change Name:", "");
		spoof_steam_id = add_string("Spoof Steam ID:", "");
		spoof_ip_address = add_string("Spoof IP Address:", "");

		anti_leave = add_bool("Anti-Leave", false);
		anti_exploit = add_bool("Anti-Exploit", false);
		anti_exploit_message_from_victim = add_bool("Anti-Exploit Message From Victim", false);
		anti_exploit_message = add_string("Anti-Exploit Message", "");
		prefer_host_mode = add_int("Prefer Host Mode", { "Off", "Always", "Never" }, prefer_host_mode_off, prefer_host_mode_off, prefer_host_mode_max);
		force_host_hotkey = add_int("Force Host Hotkey", {}, 0);

		auto_tea_bag = add_bool("Auto Teabag", false);
		auto_tea_bag_message_from_victim = add_bool("Auto Teabag Message From Victim", false);
		auto_tea_bag_message = add_string("Auto Teabag Message", "");
		forge_mode = add_int("Forge Mode", { "Off", "Hold", "Launch" }, forge_mode_off, forge_mode_off, forge_mode_max);
		teleport_mode = add_int("Teleport Mode", { "Off", "Overhead", "Crosshair" }, teleport_mode_off, teleport_mode_off, teleport_mode_max);
		mass_kill_mode = add_int("Masskill Mode", { "Off", "Axis", "Allies", "Full" }, mass_kill_mode_off, mass_kill_mode_off, mass_kill_mode_max);

		walk_speed = add_int("Walk Speed:", {}, 1, 1, 5);
		jump_height = add_float("Jump Height:", 39.0f, 39.0f, 3000.0f);
		host_auto_wall = add_bool("Host Autowall", false);
		rapid_fire = add_bool("Rapid-Fire", false);
		no_reload = add_bool("No-Reload", false);

		map_name = add_int("Map Name", [&]() { std::vector<std::string> v; for (auto& [key, value] : structures::map_names) v.push_back(value.first); return v; } (), structures::map_name_invasion, structures::map_name_invasion, structures::map_name_max);
		game_type = add_int("Game Type", [&]() { std::vector<std::string> v; for (auto& [key, value] : structures::game_types) v.push_back(value.first); return v; } (), structures::game_type_free_for_all, structures::game_type_free_for_all, structures::game_type_max);
		max_players = add_int("Max Players", {}, 1, 1, 18);
		hard_core = add_bool("Hardcore", false);
		allow_killcam = add_bool("Allow Killcam", false);

		spawn_bots = add_int("Spawn Bots:", {}, 1, 1, 17);

		stat_rank = add_int("Rank:", {}, 1, 1, 70);
		stat_prestige = add_int("Prestige:", {}, 0, 0, 10);

		toggle_god_mode = add_int("God Mode", {}, 0);
		toggle_no_clip = add_int("No Clip", {}, 0);
		toggle_ufo_mode = add_int("UFO Mode", {}, 0);
		toggle_freeze = add_int("Freeze", {}, 0);
		toggle_infinite_ammo = add_int("Infinite Ammo", {}, 0);
		toggle_invisibility = add_int("Invisibility", {}, 0);
		toggle_super_speed = add_int("Super Speed", {}, 0);
		toggle_akimbo_weapons = add_int("Akimbo Weapons", {}, 0);

		cbuf_add_text = add_string("Cbuf_AddText:", "");
		cl_add_reliable_command = add_string("CL_AddReliableCommand:", "");
		sv_game_send_server_command = add_string("SV_GameSendServerCommand:", "");

		material_flip = add_bool("Flip", false);
		material_width = add_int("Width:", {}, 32, 32, 127);
		material_height = add_int("Height:", {}, 32, 32, 127);
	}
	/*
	//=====================================================================================
	*/
	bool configs_c::save(const std::string& name)
	{
		if (name.empty())
		{
			return false;
		}

		niggerware::utils::file::json j;

		niggerware::utils::file::json_set(j, { "IW4", "Aimbot", "GlobalSettings", "Mode" }, aimbot_mode.current.integer);

		niggerware::utils::file::json_set(j, { "IW4", "Aimbot", "BasicSettings", "Autozoom" }, auto_zoom.current.enabled);
		niggerware::utils::file::json_set(j, { "IW4", "Aimbot", "BasicSettings", "Autofire" }, auto_fire.current.enabled);
		niggerware::utils::file::json_set(j, { "IW4", "Aimbot", "BasicSettings", "Autowall" }, auto_wall.current.enabled);
		niggerware::utils::file::json_set(j, { "IW4", "Aimbot", "BasicSettings", "SilentAim" }, silent_aim.current.enabled);

		niggerware::utils::file::json_set(j, { "IW4", "Aimbot", "AdvancedSettings", "SortAlgorithmTargets" }, sort_algorithm_targets.current.integer);
		niggerware::utils::file::json_set(j, { "IW4", "Aimbot", "AdvancedSettings", "SortAlgorithmBones" }, sort_algorithm_bones.current.integer);
		niggerware::utils::file::json_set(j, { "IW4", "Aimbot", "AdvancedSettings", "KillSounds" }, kill_sounds.current.integer);
		niggerware::utils::file::json_set(j, { "IW4", "Aimbot", "AdvancedSettings", "HitmarkerSounds" }, hit_marker_sounds.current.enabled);
		niggerware::utils::file::json_set(j, { "IW4", "Aimbot", "AdvancedSettings", "Multithreading" }, multi_threading.current.enabled);

		niggerware::utils::file::json_set(j, { "IW4", "Aimbot", "Removals", "NoRecoil" }, no_recoil.current.integer);
		niggerware::utils::file::json_set(j, { "IW4", "Aimbot", "Removals", "NoFlinch" }, no_flinch.current.integer);
		niggerware::utils::file::json_set(j, { "IW4", "Aimbot", "Removals", "NoSpread" }, no_spread.current.enabled);
		niggerware::utils::file::json_set(j, { "IW4", "Aimbot", "Removals", "NoBob" }, no_bob.current.enabled);
		niggerware::utils::file::json_set(j, { "IW4", "Aimbot", "Removals", "NoFlash" }, no_flash.current.enabled);
		niggerware::utils::file::json_set(j, { "IW4", "Aimbot", "Removals", "QuickReload" }, quick_reload.current.enabled);

		niggerware::utils::file::json_set(j, { "IW4", "Aimbot", "AntiAim", "PitchDefault" }, anti_aim_pitch_default.current.integer);
		niggerware::utils::file::json_set(j, { "IW4", "Aimbot", "AntiAim", "YawDefault" }, anti_aim_yaw_default.current.integer);
		niggerware::utils::file::json_set(j, { "IW4", "Aimbot", "AntiAim", "RollDefault" }, anti_aim_roll_default.current.integer);

		niggerware::utils::file::json_set(j, { "IW4", "Aimbot", "AntiAim", "PitchOnSprint" }, anti_aim_pitch_on_sprint.current.integer);
		niggerware::utils::file::json_set(j, { "IW4", "Aimbot", "AntiAim", "YawOnSprint" }, anti_aim_yaw_on_sprint.current.integer);
		niggerware::utils::file::json_set(j, { "IW4", "Aimbot", "AntiAim", "RollOnSprint" }, anti_aim_roll_on_sprint.current.integer);

		niggerware::utils::file::json_set(j, { "IW4", "Aimbot", "AntiAim", "PitchOnMantleHint" }, anti_aim_pitch_on_mantle_hint.current.integer);
		niggerware::utils::file::json_set(j, { "IW4", "Aimbot", "AntiAim", "YawOnMantleHint" }, anti_aim_yaw_on_mantle_hint.current.integer);
		niggerware::utils::file::json_set(j, { "IW4", "Aimbot", "AntiAim", "RollOnMantleHint" }, anti_aim_roll_on_mantle_hint.current.integer);

		niggerware::utils::file::json_set(j, { "IW4", "Aimbot", "AntiAim", "PitchOnTarget" }, anti_aim_pitch_on_target.current.integer);
		niggerware::utils::file::json_set(j, { "IW4", "Aimbot", "AntiAim", "YawOnTarget" }, anti_aim_yaw_on_target.current.integer);
		niggerware::utils::file::json_set(j, { "IW4", "Aimbot", "AntiAim", "RollOnTarget" }, anti_aim_roll_on_target.current.integer);

		niggerware::utils::file::json_set(j, { "IW4", "Aimbot", "AntiAim", "SpinSpeed" }, anti_aim_spin_speed.current.value);

		niggerware::utils::file::json_set(j, { "IW4", "Aimbot", "AntiAim", "ShieldPitchShift" }, anti_aim_shield_pitch_shift.current.value);
		niggerware::utils::file::json_set(j, { "IW4", "Aimbot", "AntiAim", "ShieldYawShift" }, anti_aim_shield_yaw_shift.current.value);

		niggerware::utils::file::json_set(j, { "IW4", "Aimbot", "AntiAim", "CustomPitch" }, anti_aim_custom_pitch.current.value);
		niggerware::utils::file::json_set(j, { "IW4", "Aimbot", "AntiAim", "CustomYaw" }, anti_aim_custom_yaw.current.value);
		niggerware::utils::file::json_set(j, { "IW4", "Aimbot", "AntiAim", "CustomRoll" }, anti_aim_custom_roll.current.value);

		niggerware::utils::file::json_set(j, { "IW4", "Aimbot", "AntiAim", "MantleCheck" }, anti_aim_mantle_check.current.enabled);
		niggerware::utils::file::json_set(j, { "IW4", "Aimbot", "AntiAim", "SnapAim" }, anti_aim_snap_aim.current.enabled);

		niggerware::utils::file::json_set(j, { "IW4", "Aimbot", "BoneSelection", "Inclusion" }, bones_inclusion.current.integer);
		niggerware::utils::file::json_set(j, { "IW4", "Aimbot", "BoneSelection", "Selection" }, bones_selection.current.integer);

		niggerware::utils::file::json_set(j, { "IW4", "Esp", "GlobalSettings", "Mode" }, esp_mode.current.integer);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "GlobalSettings", "HideFromObs" }, hide_from_obs.current.enabled);

		niggerware::utils::file::json_set(j, { "IW4", "Esp", "WorldSpace", "Boxes" }, esp_boxes.current.integer);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "WorldSpace", "Bones" }, esp_bones.current.integer);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "WorldSpace", "Snaplines" }, esp_snap_lines.current.integer);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "WorldSpace", "Entities" }, esp_entities.current.integer);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "WorldSpace", "Distances" }, esp_distances.current.enabled);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "WorldSpace", "Names" }, esp_names.current.enabled);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "WorldSpace", "Weapons" }, esp_weapons.current.enabled);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "WorldSpace", "ShieldBoundingBox" }, esp_shield_bounding_box.current.enabled);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "WorldSpace", "Multipoints" }, esp_multi_points.current.enabled);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "WorldSpace", "AimPos" }, esp_aim_pos.current.enabled);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "WorldSpace", "Items" }, esp_items.current.enabled);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "WorldSpace", "Missiles" }, esp_missiles.current.enabled);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "WorldSpace", "Turrets" }, esp_turrets.current.enabled);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "WorldSpace", "Helicopters" }, esp_helicopters.current.enabled);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "WorldSpace", "Planes" }, esp_planes.current.enabled);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "WorldSpace", "Crosshair" }, esp_cross_hair.current.enabled);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "WorldSpace", "BulletTracers" }, esp_bullet_tracers.current.enabled);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "WorldSpace", "ThreatWarning" }, esp_threat_warning.current.enabled);

		niggerware::utils::file::json_set(j, { "IW4", "Esp", "ScreenSpace", "Compass" }, esp_compass.current.enabled);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "ScreenSpace", "Radar" }, esp_radar.current.enabled);

		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AxisVisible", "Red" }, color_axis_visible.current.color.x);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AxisVisible", "Green" }, color_axis_visible.current.color.y);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AxisVisible", "Blue" }, color_axis_visible.current.color.z);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AxisVisible", "Alpha" }, color_axis_visible.current.color.w);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AxisVisible", "Speed" }, color_axis_visible.current.value);

		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AxisVisibleText", "Red" }, color_axis_visible_text.current.color.x);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AxisVisibleText", "Green" }, color_axis_visible_text.current.color.y);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AxisVisibleText", "Blue" }, color_axis_visible_text.current.color.z);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AxisVisibleText", "Alpha" }, color_axis_visible_text.current.color.w);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AxisVisibleText", "Speed" }, color_axis_visible_text.current.value);

		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AxisVisibleOutline", "Red" }, color_axis_visible_outline.current.color.x);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AxisVisibleOutline", "Green" }, color_axis_visible_outline.current.color.y);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AxisVisibleOutline", "Blue" }, color_axis_visible_outline.current.color.z);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AxisVisibleOutline", "Alpha" }, color_axis_visible_outline.current.color.w);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AxisVisibleOutline", "Speed" }, color_axis_visible_outline.current.value);

		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AxisOccluded", "Red" }, color_axis_occluded.current.color.x);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AxisOccluded", "Green" }, color_axis_occluded.current.color.y);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AxisOccluded", "Blue" }, color_axis_occluded.current.color.z);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AxisOccluded", "Alpha" }, color_axis_occluded.current.color.w);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AxisOccluded", "Speed" }, color_axis_occluded.current.value);

		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AxisOccludedText", "Red" }, color_axis_occluded_text.current.color.x);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AxisOccludedText", "Green" }, color_axis_occluded_text.current.color.y);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AxisOccludedText", "Blue" }, color_axis_occluded_text.current.color.z);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AxisOccludedText", "Alpha" }, color_axis_occluded_text.current.color.w);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AxisOccludedText", "Speed" }, color_axis_occluded_text.current.value);

		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AxisOccludedOutline", "Red" }, color_axis_occluded_outline.current.color.x);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AxisOccludedOutline", "Green" }, color_axis_occluded_outline.current.color.y);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AxisOccludedOutline", "Blue" }, color_axis_occluded_outline.current.color.z);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AxisOccludedOutline", "Alpha" }, color_axis_occluded_outline.current.color.w);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AxisOccludedOutline", "Speed" }, color_axis_occluded_outline.current.value);

		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AlliesVisible", "Red" }, color_allies_visible.current.color.x);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AlliesVisible", "Green" }, color_allies_visible.current.color.y);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AlliesVisible", "Blue" }, color_allies_visible.current.color.z);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AlliesVisible", "Alpha" }, color_allies_visible.current.color.w);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AlliesVisible", "Speed" }, color_allies_visible.current.value);

		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AlliesVisibleText", "Red" }, color_allies_visible_text.current.color.x);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AlliesVisibleText", "Green" }, color_allies_visible_text.current.color.y);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AlliesVisibleText", "Blue" }, color_allies_visible_text.current.color.z);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AlliesVisibleText", "Alpha" }, color_allies_visible_text.current.color.w);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AlliesVisibleText", "Speed" }, color_allies_visible_text.current.value);

		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AlliesVisibleOutline", "Red" }, color_allies_visible_outline.current.color.x);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AlliesVisibleOutline", "Green" }, color_allies_visible_outline.current.color.y);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AlliesVisibleOutline", "Blue" }, color_allies_visible_outline.current.color.z);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AlliesVisibleOutline", "Alpha" }, color_allies_visible_outline.current.color.w);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AlliesVisibleOutline", "Speed" }, color_allies_visible_outline.current.value);

		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AlliesOccluded", "Red" }, color_allies_occluded.current.color.x);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AlliesOccluded", "Green" }, color_allies_occluded.current.color.y);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AlliesOccluded", "Blue" }, color_allies_occluded.current.color.z);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AlliesOccluded", "Alpha" }, color_allies_occluded.current.color.w);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AlliesOccluded", "Speed" }, color_allies_occluded.current.value);

		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AlliesOccludedText", "Red" }, color_allies_occluded_text.current.color.x);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AlliesOccludedText", "Green" }, color_allies_occluded_text.current.color.y);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AlliesOccludedText", "Blue" }, color_allies_occluded_text.current.color.z);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AlliesOccludedText", "Alpha" }, color_allies_occluded_text.current.color.w);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AlliesOccludedText", "Speed" }, color_allies_occluded_text.current.value);

		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AlliesOccludedOutline", "Red" }, color_allies_occluded_outline.current.color.x);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AlliesOccludedOutline", "Green" }, color_allies_occluded_outline.current.color.y);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AlliesOccludedOutline", "Blue" }, color_allies_occluded_outline.current.color.z);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AlliesOccludedOutline", "Alpha" }, color_allies_occluded_outline.current.color.w);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AlliesOccludedOutline", "Speed" }, color_allies_occluded_outline.current.value);

		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "Entities", "Red" }, color_entities.current.color.x);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "Entities", "Green" }, color_entities.current.color.y);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "Entities", "Blue" }, color_entities.current.color.z);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "Entities", "Alpha" }, color_entities.current.color.w);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "Entities", "Speed" }, color_entities.current.value);

		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "EntitiesText", "Red" }, color_entities_text.current.color.x);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "EntitiesText", "Green" }, color_entities_text.current.color.y);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "EntitiesText", "Blue" }, color_entities_text.current.color.z);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "EntitiesText", "Alpha" }, color_entities_text.current.color.w);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "EntitiesText", "Speed" }, color_entities_text.current.value);

		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "EntitiesOutline", "Red" }, color_entities_outline.current.color.x);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "EntitiesOutline", "Green" }, color_entities_outline.current.color.y);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "EntitiesOutline", "Blue" }, color_entities_outline.current.color.z);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "EntitiesOutline", "Alpha" }, color_entities_outline.current.color.w);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "EntitiesOutline", "Speed" }, color_entities_outline.current.value);

		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "Riotshielders", "Red" }, color_riot_shielders.current.color.x);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "Riotshielders", "Green" }, color_riot_shielders.current.color.y);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "Riotshielders", "Blue" }, color_riot_shielders.current.color.z);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "Riotshielders", "Alpha" }, color_riot_shielders.current.color.w);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "Riotshielders", "Speed" }, color_riot_shielders.current.value);

		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "RiotshieldersText", "Red" }, color_riot_shielders_text.current.color.x);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "RiotshieldersText", "Green" }, color_riot_shielders_text.current.color.y);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "RiotshieldersText", "Blue" }, color_riot_shielders_text.current.color.z);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "RiotshieldersText", "Alpha" }, color_riot_shielders_text.current.color.w);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "RiotshieldersText", "Speed" }, color_riot_shielders_text.current.value);

		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "RiotshieldersOutline", "Red" }, color_riot_shielders_outline.current.color.x);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "RiotshieldersOutline", "Green" }, color_riot_shielders_outline.current.color.y);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "RiotshieldersOutline", "Blue" }, color_riot_shielders_outline.current.color.z);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "RiotshieldersOutline", "Alpha" }, color_riot_shielders_outline.current.color.w);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "RiotshieldersOutline", "Speed" }, color_riot_shielders_outline.current.value);

		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AimbotTarget", "Red" }, color_aimbot_target.current.color.x);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AimbotTarget", "Green" }, color_aimbot_target.current.color.y);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AimbotTarget", "Blue" }, color_aimbot_target.current.color.z);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AimbotTarget", "Alpha" }, color_aimbot_target.current.color.w);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AimbotTarget", "Speed" }, color_aimbot_target.current.value);

		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AimbotTargetText", "Red" }, color_aimbot_target_text.current.color.x);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AimbotTargetText", "Green" }, color_aimbot_target_text.current.color.y);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AimbotTargetText", "Blue" }, color_aimbot_target_text.current.color.z);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AimbotTargetText", "Alpha" }, color_aimbot_target_text.current.color.w);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AimbotTargetText", "Speed" }, color_aimbot_target_text.current.value);

		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AimbotTargetOutline", "Red" }, color_aimbot_target_outline.current.color.x);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AimbotTargetOutline", "Green" }, color_aimbot_target_outline.current.color.y);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AimbotTargetOutline", "Blue" }, color_aimbot_target_outline.current.color.z);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AimbotTargetOutline", "Alpha" }, color_aimbot_target_outline.current.color.w);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AimbotTargetOutline", "Speed" }, color_aimbot_target_outline.current.value);

		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AntiAimTarget", "Red" }, color_anti_aim_target.current.color.x);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AntiAimTarget", "Green" }, color_anti_aim_target.current.color.y);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AntiAimTarget", "Blue" }, color_anti_aim_target.current.color.z);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AntiAimTarget", "Alpha" }, color_anti_aim_target.current.color.w);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AntiAimTarget", "Speed" }, color_anti_aim_target.current.value);

		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AntiAimTargetText", "Red" }, color_anti_aim_target_text.current.color.x);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AntiAimTargetText", "Green" }, color_anti_aim_target_text.current.color.y);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AntiAimTargetText", "Blue" }, color_anti_aim_target_text.current.color.z);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AntiAimTargetText", "Alpha" }, color_anti_aim_target_text.current.color.w);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AntiAimTargetText", "Speed" }, color_anti_aim_target_text.current.value);

		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AntiAimTargetOutline", "Red" }, color_anti_aim_target_outline.current.color.x);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AntiAimTargetOutline", "Green" }, color_anti_aim_target_outline.current.color.y);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AntiAimTargetOutline", "Blue" }, color_anti_aim_target_outline.current.color.z);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AntiAimTargetOutline", "Alpha" }, color_anti_aim_target_outline.current.color.w);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AntiAimTargetOutline", "Speed" }, color_anti_aim_target_outline.current.value);

		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "Prioritized", "Red" }, color_prioritized.current.color.x);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "Prioritized", "Green" }, color_prioritized.current.color.y);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "Prioritized", "Blue" }, color_prioritized.current.color.z);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "Prioritized", "Alpha" }, color_prioritized.current.color.w);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "Prioritized", "Speed" }, color_prioritized.current.value);

		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "PrioritizedText", "Red" }, color_prioritized_text.current.color.x);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "PrioritizedText", "Green" }, color_prioritized_text.current.color.y);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "PrioritizedText", "Blue" }, color_prioritized_text.current.color.z);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "PrioritizedText", "Alpha" }, color_prioritized_text.current.color.w);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "PrioritizedText", "Speed" }, color_prioritized_text.current.value);

		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "PrioritizedOutline", "Red" }, color_prioritized_outline.current.color.x);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "PrioritizedOutline", "Green" }, color_prioritized_outline.current.color.y);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "PrioritizedOutline", "Blue" }, color_prioritized_outline.current.color.z);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "PrioritizedOutline", "Alpha" }, color_prioritized_outline.current.color.w);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "PrioritizedOutline", "Speed" }, color_prioritized_outline.current.value);

		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "ShieldBoundingBox", "Red" }, color_shield_bounding_box.current.color.x);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "ShieldBoundingBox", "Green" }, color_shield_bounding_box.current.color.y);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "ShieldBoundingBox", "Blue" }, color_shield_bounding_box.current.color.z);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "ShieldBoundingBox", "Alpha" }, color_shield_bounding_box.current.color.w);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "ShieldBoundingBox", "Speed" }, color_shield_bounding_box.current.value);

		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "Multipoints", "Red" }, color_multi_points.current.color.x);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "Multipoints", "Green" }, color_multi_points.current.color.y);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "Multipoints", "Blue" }, color_multi_points.current.color.z);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "Multipoints", "Alpha" }, color_multi_points.current.color.w);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "Multipoints", "Speed" }, color_multi_points.current.value);

		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "MultipointsOutline", "Red" }, color_multi_points_outline.current.color.x);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "MultipointsOutline", "Green" }, color_multi_points_outline.current.color.y);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "MultipointsOutline", "Blue" }, color_multi_points_outline.current.color.z);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "MultipointsOutline", "Alpha" }, color_multi_points_outline.current.color.w);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "MultipointsOutline", "Speed" }, color_multi_points_outline.current.value);

		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AimPos", "Red" }, color_aim_pos.current.color.x);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AimPos", "Green" }, color_aim_pos.current.color.y);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AimPos", "Blue" }, color_aim_pos.current.color.z);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AimPos", "Alpha" }, color_aim_pos.current.color.w);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AimPos", "Speed" }, color_aim_pos.current.value);

		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AimPosOutline", "Red" }, color_aim_pos_outline.current.color.x);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AimPosOutline", "Green" }, color_aim_pos_outline.current.color.y);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AimPosOutline", "Blue" }, color_aim_pos_outline.current.color.z);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AimPosOutline", "Alpha" }, color_aim_pos_outline.current.color.w);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "AimPosOutline", "Speed" }, color_aim_pos_outline.current.value);

		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "Crosshair", "Red" }, color_cross_hair.current.color.x);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "Crosshair", "Green" }, color_cross_hair.current.color.y);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "Crosshair", "Blue" }, color_cross_hair.current.color.z);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "Crosshair", "Alpha" }, color_cross_hair.current.color.w);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "Crosshair", "Speed" }, color_cross_hair.current.value);

		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "TracerLine", "Red" }, color_tracer_line.current.color.x);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "TracerLine", "Green" }, color_tracer_line.current.color.y);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "TracerLine", "Blue" }, color_tracer_line.current.color.z);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "TracerLine", "Alpha" }, color_tracer_line.current.color.w);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "TracerLine", "Speed" }, color_tracer_line.current.value);

		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "TracerHit", "Red" }, color_tracer_hit.current.color.x);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "TracerHit", "Green" }, color_tracer_hit.current.color.y);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "TracerHit", "Blue" }, color_tracer_hit.current.color.z);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "TracerHit", "Alpha" }, color_tracer_hit.current.color.w);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "TracerHit", "Speed" }, color_tracer_hit.current.value);

		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "TracerHitOutline", "Red" }, color_tracer_hit_outline.current.color.x);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "TracerHitOutline", "Green" }, color_tracer_hit_outline.current.color.y);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "TracerHitOutline", "Blue" }, color_tracer_hit_outline.current.color.z);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "TracerHitOutline", "Alpha" }, color_tracer_hit_outline.current.color.w);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "TracerHitOutline", "Speed" }, color_tracer_hit_outline.current.value);

		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "ThreatWarning", "Red" }, color_threat_warning.current.color.x);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "ThreatWarning", "Green" }, color_threat_warning.current.color.y);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "ThreatWarning", "Blue" }, color_threat_warning.current.color.z);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "ThreatWarning", "Alpha" }, color_threat_warning.current.color.w);
		niggerware::utils::file::json_set(j, { "IW4", "Esp", "Colors", "ThreatWarning", "Speed" }, color_threat_warning.current.value);

		niggerware::utils::file::json_set(j, { "IW4", "Chams", "GlobalSettings", "Mode" }, chams_mode.current.integer);
		niggerware::utils::file::json_set(j, { "IW4", "Chams", "GlobalSettings", "Wireframe" }, chams_wire_frame.current.integer);

		niggerware::utils::file::json_set(j, { "IW4", "Chams", "BasicSettings", "Wallhack" }, chams_wall_hack.current.enabled);
		niggerware::utils::file::json_set(j, { "IW4", "Chams", "BasicSettings", "Viewmodel" }, chams_view_model.current.enabled);
		niggerware::utils::file::json_set(j, { "IW4", "Chams", "BasicSettings", "Weapons" }, chams_weapons.current.enabled);
		niggerware::utils::file::json_set(j, { "IW4", "Chams", "BasicSettings", "Sky" }, chams_sky.current.enabled);
		niggerware::utils::file::json_set(j, { "IW4", "Chams", "BasicSettings", "Glass" }, chams_glass.current.enabled);
		niggerware::utils::file::json_set(j, { "IW4", "Chams", "BasicSettings", "NoSmoke" }, chams_no_smoke.current.enabled);

		niggerware::utils::file::json_set(j, { "IW4", "Chams", "Colors", "AxisVisible", "Red" }, chams_axis_visible.current.color.x);
		niggerware::utils::file::json_set(j, { "IW4", "Chams", "Colors", "AxisVisible", "Green" }, chams_axis_visible.current.color.y);
		niggerware::utils::file::json_set(j, { "IW4", "Chams", "Colors", "AxisVisible", "Blue" }, chams_axis_visible.current.color.z);
		niggerware::utils::file::json_set(j, { "IW4", "Chams", "Colors", "AxisVisible", "Alpha" }, chams_axis_visible.current.color.w);
		niggerware::utils::file::json_set(j, { "IW4", "Chams", "Colors", "AxisVisible", "Speed" }, chams_axis_visible.current.value);

		niggerware::utils::file::json_set(j, { "IW4", "Chams", "Colors", "AxisOccluded", "Red" }, chams_axis_occluded.current.color.x);
		niggerware::utils::file::json_set(j, { "IW4", "Chams", "Colors", "AxisOccluded", "Green" }, chams_axis_occluded.current.color.y);
		niggerware::utils::file::json_set(j, { "IW4", "Chams", "Colors", "AxisOccluded", "Blue" }, chams_axis_occluded.current.color.z);
		niggerware::utils::file::json_set(j, { "IW4", "Chams", "Colors", "AxisOccluded", "Alpha" }, chams_axis_occluded.current.color.w);
		niggerware::utils::file::json_set(j, { "IW4", "Chams", "Colors", "AxisOccluded", "Speed" }, chams_axis_occluded.current.value);

		niggerware::utils::file::json_set(j, { "IW4", "Chams", "Colors", "AlliesVisible", "Red" }, chams_allies_visible.current.color.x);
		niggerware::utils::file::json_set(j, { "IW4", "Chams", "Colors", "AlliesVisible", "Green" }, chams_allies_visible.current.color.y);
		niggerware::utils::file::json_set(j, { "IW4", "Chams", "Colors", "AlliesVisible", "Blue" }, chams_allies_visible.current.color.z);
		niggerware::utils::file::json_set(j, { "IW4", "Chams", "Colors", "AlliesVisible", "Alpha" }, chams_allies_visible.current.color.w);
		niggerware::utils::file::json_set(j, { "IW4", "Chams", "Colors", "AlliesVisible", "Speed" }, chams_allies_visible.current.value);

		niggerware::utils::file::json_set(j, { "IW4", "Chams", "Colors", "AlliesOccluded", "Red" }, chams_allies_occluded.current.color.x);
		niggerware::utils::file::json_set(j, { "IW4", "Chams", "Colors", "AlliesOccluded", "Green" }, chams_allies_occluded.current.color.y);
		niggerware::utils::file::json_set(j, { "IW4", "Chams", "Colors", "AlliesOccluded", "Blue" }, chams_allies_occluded.current.color.z);
		niggerware::utils::file::json_set(j, { "IW4", "Chams", "Colors", "AlliesOccluded", "Alpha" }, chams_allies_occluded.current.color.w);
		niggerware::utils::file::json_set(j, { "IW4", "Chams", "Colors", "AlliesOccluded", "Speed" }, chams_allies_occluded.current.value);

		niggerware::utils::file::json_set(j, { "IW4", "Chams", "Colors", "ViewmodelVisible", "Red" }, chams_view_model_visible.current.color.x);
		niggerware::utils::file::json_set(j, { "IW4", "Chams", "Colors", "ViewmodelVisible", "Green" }, chams_view_model_visible.current.color.y);
		niggerware::utils::file::json_set(j, { "IW4", "Chams", "Colors", "ViewmodelVisible", "Blue" }, chams_view_model_visible.current.color.z);
		niggerware::utils::file::json_set(j, { "IW4", "Chams", "Colors", "ViewmodelVisible", "Alpha" }, chams_view_model_visible.current.color.w);
		niggerware::utils::file::json_set(j, { "IW4", "Chams", "Colors", "ViewmodelVisible", "Speed" }, chams_view_model_visible.current.value);

		niggerware::utils::file::json_set(j, { "IW4", "Chams", "Colors", "ViewmodelOccluded", "Red" }, chams_view_model_occluded.current.color.x);
		niggerware::utils::file::json_set(j, { "IW4", "Chams", "Colors", "ViewmodelOccluded", "Green" }, chams_view_model_occluded.current.color.y);
		niggerware::utils::file::json_set(j, { "IW4", "Chams", "Colors", "ViewmodelOccluded", "Blue" }, chams_view_model_occluded.current.color.z);
		niggerware::utils::file::json_set(j, { "IW4", "Chams", "Colors", "ViewmodelOccluded", "Alpha" }, chams_view_model_occluded.current.color.w);
		niggerware::utils::file::json_set(j, { "IW4", "Chams", "Colors", "ViewmodelOccluded", "Speed" }, chams_view_model_occluded.current.value);

		niggerware::utils::file::json_set(j, { "IW4", "Chams", "Colors", "WeaponsVisible", "Red" }, chams_weapons_visible.current.color.x);
		niggerware::utils::file::json_set(j, { "IW4", "Chams", "Colors", "WeaponsVisible", "Green" }, chams_weapons_visible.current.color.y);
		niggerware::utils::file::json_set(j, { "IW4", "Chams", "Colors", "WeaponsVisible", "Blue" }, chams_weapons_visible.current.color.z);
		niggerware::utils::file::json_set(j, { "IW4", "Chams", "Colors", "WeaponsVisible", "Alpha" }, chams_weapons_visible.current.color.w);
		niggerware::utils::file::json_set(j, { "IW4", "Chams", "Colors", "WeaponsVisible", "Speed" }, chams_weapons_visible.current.value);

		niggerware::utils::file::json_set(j, { "IW4", "Chams", "Colors", "WeaponsOccluded", "Red" }, chams_weapons_occluded.current.color.x);
		niggerware::utils::file::json_set(j, { "IW4", "Chams", "Colors", "WeaponsOccluded", "Green" }, chams_weapons_occluded.current.color.y);
		niggerware::utils::file::json_set(j, { "IW4", "Chams", "Colors", "WeaponsOccluded", "Blue" }, chams_weapons_occluded.current.color.z);
		niggerware::utils::file::json_set(j, { "IW4", "Chams", "Colors", "WeaponsOccluded", "Alpha" }, chams_weapons_occluded.current.color.w);
		niggerware::utils::file::json_set(j, { "IW4", "Chams", "Colors", "WeaponsOccluded", "Speed" }, chams_weapons_occluded.current.value);

		niggerware::utils::file::json_set(j, { "IW4", "Chams", "Colors", "SkyVisible", "Red" }, chams_sky_visible.current.color.x);
		niggerware::utils::file::json_set(j, { "IW4", "Chams", "Colors", "SkyVisible", "Green" }, chams_sky_visible.current.color.y);
		niggerware::utils::file::json_set(j, { "IW4", "Chams", "Colors", "SkyVisible", "Blue" }, chams_sky_visible.current.color.z);
		niggerware::utils::file::json_set(j, { "IW4", "Chams", "Colors", "SkyVisible", "Alpha" }, chams_sky_visible.current.color.w);
		niggerware::utils::file::json_set(j, { "IW4", "Chams", "Colors", "SkyVisible", "Speed" }, chams_sky_visible.current.value);

		niggerware::utils::file::json_set(j, { "IW4", "Misc", "BasicSettings", "ApplyPrediction" }, apply_prediction.current.enabled);
		niggerware::utils::file::json_set(j, { "IW4", "Misc", "BasicSettings", "Lagometer" }, lagometer.current.enabled);
		niggerware::utils::file::json_set(j, { "IW4", "Misc", "BasicSettings", "FullAutoAllWeapons" }, full_auto_all_weapons.current.enabled);

		niggerware::utils::file::json_set(j, { "IW4", "Misc", "BasicSettings", "FreezeServer" }, freeze_server.current.enabled);

		niggerware::utils::file::json_set(j, { "IW4", "Misc", "AdvancedSettings", "ThirdPerson" }, third_person.current.enabled);
		niggerware::utils::file::json_set(j, { "IW4", "Misc", "AdvancedSettings", "TeamKiller" }, team_killer.current.enabled);
		niggerware::utils::file::json_set(j, { "IW4", "Misc", "AdvancedSettings", "BunnyHop" }, bunny_hop.current.enabled);

		niggerware::utils::file::json_set(j, { "IW4", "Misc", "AdvancedSettings", "DebugMode" }, debug_mode.current.enabled);

		niggerware::utils::file::json_set(j, { "IW4", "Misc", "AimbotTweaks", "Aimbone" }, aim_bone.current.integer);
		niggerware::utils::file::json_set(j, { "IW4", "Misc", "AimbotTweaks", "Aimangle" }, aim_angle.current.value);
		niggerware::utils::file::json_set(j, { "IW4", "Misc", "AimbotTweaks", "Aimpower" }, aim_power.current.value);
		niggerware::utils::file::json_set(j, { "IW4", "Misc", "AimbotTweaks", "MinDamage" }, min_damage.current.value);
		niggerware::utils::file::json_set(j, { "IW4", "Misc", "AimbotTweaks", "FirerateLimiter" }, fire_rate_limiter.current.value);
		niggerware::utils::file::json_set(j, { "IW4", "Misc", "AimbotTweaks", "AutoaimTime" }, auto_aim_time.current.value);
		niggerware::utils::file::json_set(j, { "IW4", "Misc", "AimbotTweaks", "AutoaimDelay" }, auto_aim_delay.current.value);
		niggerware::utils::file::json_set(j, { "IW4", "Misc", "AimbotTweaks", "AutozoomDelay" }, auto_zoom_delay.current.value);
		niggerware::utils::file::json_set(j, { "IW4", "Misc", "AimbotTweaks", "AutofireDelay" }, auto_fire_delay.current.value);
		niggerware::utils::file::json_set(j, { "IW4", "Misc", "AimbotTweaks", "FakeLag" }, fake_lag.current.value);
		niggerware::utils::file::json_set(j, { "IW4", "Misc", "AimbotTweaks", "MultipointDivisor" }, multipoint_divisor.current.value);
		niggerware::utils::file::json_set(j, { "IW4", "Misc", "AimbotTweaks", "MultipointRadius" }, multipoint_radius.current.value);
		niggerware::utils::file::json_set(j, { "IW4", "Misc", "AimbotTweaks", "ThirdPersonHotkey" }, third_person_hotkey.current.integer);
		niggerware::utils::file::json_set(j, { "IW4", "Misc", "AimbotTweaks", "AirstuckHotkey" }, air_stuck_hotkey.current.integer);

		niggerware::utils::file::json_set(j, { "IW4", "Misc", "TrollToolkit", "Killspam" }, kill_spam.current.enabled);
		niggerware::utils::file::json_set(j, { "IW4", "Misc", "TrollToolkit", "KillspamMessageFromVictim" }, kill_spam_message_from_victim.current.enabled);
		niggerware::utils::file::json_set(j, { "IW4", "Misc", "TrollToolkit", "MockChat" }, mock_chat.current.enabled);
		niggerware::utils::file::json_set(j, { "IW4", "Misc", "TrollToolkit", "NameStealer" }, name_stealer.current.enabled);
		niggerware::utils::file::json_set(j, { "IW4", "Misc", "TrollToolkit", "KillspamMessage" }, kill_spam_message.current.string);
		niggerware::utils::file::json_set(j, { "IW4", "Misc", "TrollToolkit", "MockChatMessage" }, mock_chat_message.current.string);
		niggerware::utils::file::json_set(j, { "IW4", "Misc", "TrollToolkit", "EndRoundHotkey" }, end_round_hotkey.current.integer);
		niggerware::utils::file::json_set(j, { "IW4", "Misc", "TrollToolkit", "VoiceChatHotkey" }, voice_chat_hotkey.current.integer);

		niggerware::utils::file::json_set(j, { "IW4", "Misc", "Dvars", "FieldOfView" }, field_of_view.current.value);
		niggerware::utils::file::json_set(j, { "IW4", "Misc", "Dvars", "ThirdPersonRange" }, third_person_range.current.value);
		niggerware::utils::file::json_set(j, { "IW4", "Misc", "Dvars", "FramesPerSecond" }, frames_per_second.current.value);

		niggerware::utils::file::json_set(j, { "IW4", "Misc", "Functions", "ChangeName" }, change_name.current.string);
		niggerware::utils::file::json_set(j, { "IW4", "Misc", "Functions", "SpoofSteamId" }, spoof_steam_id.current.string);
		niggerware::utils::file::json_set(j, { "IW4", "Misc", "Functions", "SpoofIpAddress" }, spoof_ip_address.current.string);

		niggerware::utils::file::json_set(j, { "IW4", "Host", "Protections", "AntiLeave" }, anti_leave.current.enabled);
		niggerware::utils::file::json_set(j, { "IW4", "Host", "Protections", "AntiExploit" }, anti_exploit.current.enabled);
		niggerware::utils::file::json_set(j, { "IW4", "Host", "Protections", "AntiExploitMessageFromVictim" }, anti_exploit_message_from_victim.current.enabled);
		niggerware::utils::file::json_set(j, { "IW4", "Host", "Protections", "AntiExploitMessage" }, anti_exploit_message.current.string);
		niggerware::utils::file::json_set(j, { "IW4", "Host", "Protections", "PreferHostMode" }, prefer_host_mode.current.integer);
		niggerware::utils::file::json_set(j, { "IW4", "Host", "Protections", "ForceHostHotkey" }, force_host_hotkey.current.integer);

		niggerware::utils::file::json_set(j, { "IW4", "Host", "TrollToolkit", "AutoTeabag" }, auto_tea_bag.current.enabled);
		niggerware::utils::file::json_set(j, { "IW4", "Host", "TrollToolkit", "AutoTeabagMessageFromVictim" }, auto_tea_bag_message_from_victim.current.enabled);
		niggerware::utils::file::json_set(j, { "IW4", "Host", "TrollToolkit", "AutoTeabagMessage" }, auto_tea_bag_message.current.string);
		niggerware::utils::file::json_set(j, { "IW4", "Host", "TrollToolkit", "ForgeMode" }, forge_mode.current.integer);
		niggerware::utils::file::json_set(j, { "IW4", "Host", "TrollToolkit", "TeleportMode" }, teleport_mode.current.integer);
		niggerware::utils::file::json_set(j, { "IW4", "Host", "TrollToolkit", "MasskillMode" }, mass_kill_mode.current.integer);

		niggerware::utils::file::json_set(j, { "IW4", "Host", "PlayerMods", "WalkSpeed" }, walk_speed.current.integer);
		niggerware::utils::file::json_set(j, { "IW4", "Host", "PlayerMods", "JumpHeight" }, jump_height.current.value);
		niggerware::utils::file::json_set(j, { "IW4", "Host", "PlayerMods", "HostAutowall" }, host_auto_wall.current.enabled);
		niggerware::utils::file::json_set(j, { "IW4", "Host", "PlayerMods", "RapidFire" }, rapid_fire.current.enabled);
		niggerware::utils::file::json_set(j, { "IW4", "Host", "PlayerMods", "NoReload" }, no_reload.current.enabled);

		niggerware::utils::file::json_set(j, { "IW4", "Host", "LobbySettings", "MapName" }, map_name.current.integer);
		niggerware::utils::file::json_set(j, { "IW4", "Host", "LobbySettings", "GameType" }, game_type.current.integer);
		niggerware::utils::file::json_set(j, { "IW4", "Host", "LobbySettings", "MaxPlayers" }, max_players.current.integer);
		niggerware::utils::file::json_set(j, { "IW4", "Host", "LobbySettings", "Hardcore" }, hard_core.current.enabled);
		niggerware::utils::file::json_set(j, { "IW4", "Host", "LobbySettings", "AllowKillcam" }, allow_killcam.current.enabled);

		niggerware::utils::file::json_set(j, { "IW4", "Host", "Functions", "SpawnBots" }, spawn_bots.current.integer);

		niggerware::utils::file::json_set(j, { "IW4", "Tools", "Stats", "Rank" }, stat_rank.current.integer);
		niggerware::utils::file::json_set(j, { "IW4", "Tools", "Stats", "Prestige" }, stat_prestige.current.integer);

		niggerware::utils::file::json_set(j, { "IW4", "Tools", "Toggles", "GodMode" }, toggle_god_mode.current.integer);
		niggerware::utils::file::json_set(j, { "IW4", "Tools", "Toggles", "NoClip" }, toggle_no_clip.current.integer);
		niggerware::utils::file::json_set(j, { "IW4", "Tools", "Toggles", "UfoMode" }, toggle_ufo_mode.current.integer);
		niggerware::utils::file::json_set(j, { "IW4", "Tools", "Toggles", "Freeze" }, toggle_freeze.current.integer);
		niggerware::utils::file::json_set(j, { "IW4", "Tools", "Toggles", "InfiniteAmmo" }, toggle_infinite_ammo.current.integer);
		niggerware::utils::file::json_set(j, { "IW4", "Tools", "Toggles", "Invisibility" }, toggle_invisibility.current.integer);
		niggerware::utils::file::json_set(j, { "IW4", "Tools", "Toggles", "SuperSpeed" }, toggle_super_speed.current.integer);
		niggerware::utils::file::json_set(j, { "IW4", "Tools", "Toggles", "AkimboWeapons" }, toggle_akimbo_weapons.current.integer);

		niggerware::utils::file::json_set(j, { "IW4", "Tools", "CommandInput", "Cbuf_AddText" }, cbuf_add_text.current.string);
		niggerware::utils::file::json_set(j, { "IW4", "Tools", "CommandInput", "CL_AddReliableCommand" }, cl_add_reliable_command.current.string);
		niggerware::utils::file::json_set(j, { "IW4", "Tools", "CommandInput", "SV_GameSendServerCommand" }, sv_game_send_server_command.current.string);

		niggerware::utils::file::json_set(j, { "IW4", "Tools", "Materials", "Flip" }, material_flip.current.enabled);
		niggerware::utils::file::json_set(j, { "IW4", "Tools", "Materials", "Width" }, material_width.current.integer);
		niggerware::utils::file::json_set(j, { "IW4", "Tools", "Materials", "Height" }, material_height.current.integer);

		niggerware::utils::file::json_write(name, j);

		return true;
	}
	/*
	//=====================================================================================
	*/
	bool configs_c::load(const std::string& name)
	{
		if (name.empty())
		{
			return false;
		}

		auto j = niggerware::utils::file::json_read(name);

		niggerware::utils::file::json_get(j, { "IW4", "Aimbot", "GlobalSettings", "Mode" }, aimbot_mode.current.integer);

		niggerware::utils::file::json_get(j, { "IW4", "Aimbot", "BasicSettings", "Autozoom" }, auto_zoom.current.enabled);
		niggerware::utils::file::json_get(j, { "IW4", "Aimbot", "BasicSettings", "Autofire" }, auto_fire.current.enabled);
		niggerware::utils::file::json_get(j, { "IW4", "Aimbot", "BasicSettings", "Autowall" }, auto_wall.current.enabled);
		niggerware::utils::file::json_get(j, { "IW4", "Aimbot", "BasicSettings", "SilentAim" }, silent_aim.current.enabled);

		niggerware::utils::file::json_get(j, { "IW4", "Aimbot", "AdvancedSettings", "SortAlgorithmTargets" }, sort_algorithm_targets.current.integer);
		niggerware::utils::file::json_get(j, { "IW4", "Aimbot", "AdvancedSettings", "SortAlgorithmBones" }, sort_algorithm_bones.current.integer);
		niggerware::utils::file::json_get(j, { "IW4", "Aimbot", "AdvancedSettings", "KillSounds" }, kill_sounds.current.integer);
		niggerware::utils::file::json_get(j, { "IW4", "Aimbot", "AdvancedSettings", "HitmarkerSounds" }, hit_marker_sounds.current.enabled);
		niggerware::utils::file::json_get(j, { "IW4", "Aimbot", "AdvancedSettings", "Multithreading" }, multi_threading.current.enabled);

		niggerware::utils::file::json_get(j, { "IW4", "Aimbot", "Removals", "NoRecoil" }, no_recoil.current.integer);
		niggerware::utils::file::json_get(j, { "IW4", "Aimbot", "Removals", "NoFlinch" }, no_flinch.current.integer);
		niggerware::utils::file::json_get(j, { "IW4", "Aimbot", "Removals", "NoSpread" }, no_spread.current.enabled);
		niggerware::utils::file::json_get(j, { "IW4", "Aimbot", "Removals", "NoBob" }, no_bob.current.enabled);
		niggerware::utils::file::json_get(j, { "IW4", "Aimbot", "Removals", "NoFlash" }, no_flash.current.enabled);
		niggerware::utils::file::json_get(j, { "IW4", "Aimbot", "Removals", "QuickReload" }, quick_reload.current.enabled);

		niggerware::utils::file::json_get(j, { "IW4", "Aimbot", "AntiAim", "PitchDefault" }, anti_aim_pitch_default.current.integer);
		niggerware::utils::file::json_get(j, { "IW4", "Aimbot", "AntiAim", "YawDefault" }, anti_aim_yaw_default.current.integer);
		niggerware::utils::file::json_get(j, { "IW4", "Aimbot", "AntiAim", "RollDefault" }, anti_aim_roll_default.current.integer);

		niggerware::utils::file::json_get(j, { "IW4", "Aimbot", "AntiAim", "PitchOnSprint" }, anti_aim_pitch_on_sprint.current.integer);
		niggerware::utils::file::json_get(j, { "IW4", "Aimbot", "AntiAim", "YawOnSprint" }, anti_aim_yaw_on_sprint.current.integer);
		niggerware::utils::file::json_get(j, { "IW4", "Aimbot", "AntiAim", "RollOnSprint" }, anti_aim_roll_on_sprint.current.integer);

		niggerware::utils::file::json_get(j, { "IW4", "Aimbot", "AntiAim", "PitchOnMantleHint" }, anti_aim_pitch_on_mantle_hint.current.integer);
		niggerware::utils::file::json_get(j, { "IW4", "Aimbot", "AntiAim", "YawOnMantleHint" }, anti_aim_yaw_on_mantle_hint.current.integer);
		niggerware::utils::file::json_get(j, { "IW4", "Aimbot", "AntiAim", "RollOnMantleHint" }, anti_aim_roll_on_mantle_hint.current.integer);

		niggerware::utils::file::json_get(j, { "IW4", "Aimbot", "AntiAim", "PitchOnTarget" }, anti_aim_pitch_on_target.current.integer);
		niggerware::utils::file::json_get(j, { "IW4", "Aimbot", "AntiAim", "YawOnTarget" }, anti_aim_yaw_on_target.current.integer);
		niggerware::utils::file::json_get(j, { "IW4", "Aimbot", "AntiAim", "RollOnTarget" }, anti_aim_roll_on_target.current.integer);

		niggerware::utils::file::json_get(j, { "IW4", "Aimbot", "AntiAim", "SpinSpeed" }, anti_aim_spin_speed.current.value);

		niggerware::utils::file::json_get(j, { "IW4", "Aimbot", "AntiAim", "ShieldPitchShift" }, anti_aim_shield_pitch_shift.current.value);
		niggerware::utils::file::json_get(j, { "IW4", "Aimbot", "AntiAim", "ShieldYawShift" }, anti_aim_shield_yaw_shift.current.value);

		niggerware::utils::file::json_get(j, { "IW4", "Aimbot", "AntiAim", "CustomPitch" }, anti_aim_custom_pitch.current.value);
		niggerware::utils::file::json_get(j, { "IW4", "Aimbot", "AntiAim", "CustomYaw" }, anti_aim_custom_yaw.current.value);
		niggerware::utils::file::json_get(j, { "IW4", "Aimbot", "AntiAim", "CustomRoll" }, anti_aim_custom_roll.current.value);

		niggerware::utils::file::json_get(j, { "IW4", "Aimbot", "AntiAim", "MantleCheck" }, anti_aim_mantle_check.current.enabled);
		niggerware::utils::file::json_get(j, { "IW4", "Aimbot", "AntiAim", "SnapAim" }, anti_aim_snap_aim.current.enabled);

		niggerware::utils::file::json_get(j, { "IW4", "Aimbot", "BoneSelection", "Inclusion" }, bones_inclusion.current.integer);
		niggerware::utils::file::json_get(j, { "IW4", "Aimbot", "BoneSelection", "Selection" }, bones_selection.current.integer);

		niggerware::utils::file::json_get(j, { "IW4", "Esp", "GlobalSettings", "Mode" }, esp_mode.current.integer);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "GlobalSettings", "HideFromObs" }, hide_from_obs.current.enabled);

		niggerware::utils::file::json_get(j, { "IW4", "Esp", "WorldSpace", "Boxes" }, esp_boxes.current.integer);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "WorldSpace", "Bones" }, esp_bones.current.integer);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "WorldSpace", "Snaplines" }, esp_snap_lines.current.integer);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "WorldSpace", "Entities" }, esp_entities.current.integer);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "WorldSpace", "Distances" }, esp_distances.current.enabled);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "WorldSpace", "Names" }, esp_names.current.enabled);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "WorldSpace", "Weapons" }, esp_weapons.current.enabled);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "WorldSpace", "ShieldBoundingBox" }, esp_shield_bounding_box.current.enabled);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "WorldSpace", "Multipoints" }, esp_multi_points.current.enabled);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "WorldSpace", "AimPos" }, esp_aim_pos.current.enabled);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "WorldSpace", "Items" }, esp_items.current.enabled);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "WorldSpace", "Missiles" }, esp_missiles.current.enabled);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "WorldSpace", "Turrets" }, esp_turrets.current.enabled);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "WorldSpace", "Helicopters" }, esp_helicopters.current.enabled);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "WorldSpace", "Planes" }, esp_planes.current.enabled);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "WorldSpace", "Crosshair" }, esp_cross_hair.current.enabled);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "WorldSpace", "BulletTracers" }, esp_bullet_tracers.current.enabled);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "WorldSpace", "ThreatWarning" }, esp_threat_warning.current.enabled);

		niggerware::utils::file::json_get(j, { "IW4", "Esp", "ScreenSpace", "Compass" }, esp_compass.current.enabled);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "ScreenSpace", "Radar" }, esp_radar.current.enabled);

		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AxisVisible", "Red" }, color_axis_visible.current.color.x);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AxisVisible", "Green" }, color_axis_visible.current.color.y);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AxisVisible", "Blue" }, color_axis_visible.current.color.z);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AxisVisible", "Alpha" }, color_axis_visible.current.color.w);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AxisVisible", "Speed" }, color_axis_visible.current.value);

		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AxisVisibleText", "Red" }, color_axis_visible_text.current.color.x);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AxisVisibleText", "Green" }, color_axis_visible_text.current.color.y);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AxisVisibleText", "Blue" }, color_axis_visible_text.current.color.z);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AxisVisibleText", "Alpha" }, color_axis_visible_text.current.color.w);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AxisVisibleText", "Speed" }, color_axis_visible_text.current.value);

		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AxisVisibleOutline", "Red" }, color_axis_visible_outline.current.color.x);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AxisVisibleOutline", "Green" }, color_axis_visible_outline.current.color.y);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AxisVisibleOutline", "Blue" }, color_axis_visible_outline.current.color.z);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AxisVisibleOutline", "Alpha" }, color_axis_visible_outline.current.color.w);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AxisVisibleOutline", "Speed" }, color_axis_visible_outline.current.value);

		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AxisOccluded", "Red" }, color_axis_occluded.current.color.x);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AxisOccluded", "Green" }, color_axis_occluded.current.color.y);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AxisOccluded", "Blue" }, color_axis_occluded.current.color.z);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AxisOccluded", "Alpha" }, color_axis_occluded.current.color.w);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AxisOccluded", "Speed" }, color_axis_occluded.current.value);

		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AxisOccludedText", "Red" }, color_axis_occluded_text.current.color.x);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AxisOccludedText", "Green" }, color_axis_occluded_text.current.color.y);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AxisOccludedText", "Blue" }, color_axis_occluded_text.current.color.z);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AxisOccludedText", "Alpha" }, color_axis_occluded_text.current.color.w);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AxisOccludedText", "Speed" }, color_axis_occluded_text.current.value);

		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AxisOccludedOutline", "Red" }, color_axis_occluded_outline.current.color.x);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AxisOccludedOutline", "Green" }, color_axis_occluded_outline.current.color.y);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AxisOccludedOutline", "Blue" }, color_axis_occluded_outline.current.color.z);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AxisOccludedOutline", "Alpha" }, color_axis_occluded_outline.current.color.w);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AxisOccludedOutline", "Speed" }, color_axis_occluded_outline.current.value);

		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AlliesVisible", "Red" }, color_allies_visible.current.color.x);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AlliesVisible", "Green" }, color_allies_visible.current.color.y);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AlliesVisible", "Blue" }, color_allies_visible.current.color.z);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AlliesVisible", "Alpha" }, color_allies_visible.current.color.w);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AlliesVisible", "Speed" }, color_allies_visible.current.value);

		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AlliesVisibleText", "Red" }, color_allies_visible_text.current.color.x);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AlliesVisibleText", "Green" }, color_allies_visible_text.current.color.y);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AlliesVisibleText", "Blue" }, color_allies_visible_text.current.color.z);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AlliesVisibleText", "Alpha" }, color_allies_visible_text.current.color.w);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AlliesVisibleText", "Speed" }, color_allies_visible_text.current.value);

		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AlliesVisibleOutline", "Red" }, color_allies_visible_outline.current.color.x);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AlliesVisibleOutline", "Green" }, color_allies_visible_outline.current.color.y);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AlliesVisibleOutline", "Blue" }, color_allies_visible_outline.current.color.z);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AlliesVisibleOutline", "Alpha" }, color_allies_visible_outline.current.color.w);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AlliesVisibleOutline", "Speed" }, color_allies_visible_outline.current.value);

		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AlliesOccluded", "Red" }, color_allies_occluded.current.color.x);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AlliesOccluded", "Green" }, color_allies_occluded.current.color.y);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AlliesOccluded", "Blue" }, color_allies_occluded.current.color.z);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AlliesOccluded", "Alpha" }, color_allies_occluded.current.color.w);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AlliesOccluded", "Speed" }, color_allies_occluded.current.value);

		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AlliesOccludedText", "Red" }, color_allies_occluded_text.current.color.x);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AlliesOccludedText", "Green" }, color_allies_occluded_text.current.color.y);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AlliesOccludedText", "Blue" }, color_allies_occluded_text.current.color.z);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AlliesOccludedText", "Alpha" }, color_allies_occluded_text.current.color.w);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AlliesOccludedText", "Speed" }, color_allies_occluded_text.current.value);

		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AlliesOccludedOutline", "Red" }, color_allies_occluded_outline.current.color.x);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AlliesOccludedOutline", "Green" }, color_allies_occluded_outline.current.color.y);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AlliesOccludedOutline", "Blue" }, color_allies_occluded_outline.current.color.z);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AlliesOccludedOutline", "Alpha" }, color_allies_occluded_outline.current.color.w);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AlliesOccludedOutline", "Speed" }, color_allies_occluded_outline.current.value);

		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "Entities", "Red" }, color_entities.current.color.x);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "Entities", "Green" }, color_entities.current.color.y);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "Entities", "Blue" }, color_entities.current.color.z);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "Entities", "Alpha" }, color_entities.current.color.w);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "Entities", "Speed" }, color_entities.current.value);

		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "EntitiesText", "Red" }, color_entities_text.current.color.x);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "EntitiesText", "Green" }, color_entities_text.current.color.y);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "EntitiesText", "Blue" }, color_entities_text.current.color.z);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "EntitiesText", "Alpha" }, color_entities_text.current.color.w);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "EntitiesText", "Speed" }, color_entities_text.current.value);

		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "EntitiesOutline", "Red" }, color_entities_outline.current.color.x);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "EntitiesOutline", "Green" }, color_entities_outline.current.color.y);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "EntitiesOutline", "Blue" }, color_entities_outline.current.color.z);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "EntitiesOutline", "Alpha" }, color_entities_outline.current.color.w);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "EntitiesOutline", "Speed" }, color_entities_outline.current.value);

		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "Riotshielders", "Red" }, color_riot_shielders.current.color.x);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "Riotshielders", "Green" }, color_riot_shielders.current.color.y);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "Riotshielders", "Blue" }, color_riot_shielders.current.color.z);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "Riotshielders", "Alpha" }, color_riot_shielders.current.color.w);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "Riotshielders", "Speed" }, color_riot_shielders.current.value);

		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "RiotshieldersText", "Red" }, color_riot_shielders_text.current.color.x);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "RiotshieldersText", "Green" }, color_riot_shielders_text.current.color.y);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "RiotshieldersText", "Blue" }, color_riot_shielders_text.current.color.z);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "RiotshieldersText", "Alpha" }, color_riot_shielders_text.current.color.w);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "RiotshieldersText", "Speed" }, color_riot_shielders_text.current.value);

		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "RiotshieldersOutline", "Red" }, color_riot_shielders_outline.current.color.x);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "RiotshieldersOutline", "Green" }, color_riot_shielders_outline.current.color.y);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "RiotshieldersOutline", "Blue" }, color_riot_shielders_outline.current.color.z);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "RiotshieldersOutline", "Alpha" }, color_riot_shielders_outline.current.color.w);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "RiotshieldersOutline", "Speed" }, color_riot_shielders_outline.current.value);

		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AimbotTarget", "Red" }, color_aimbot_target.current.color.x);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AimbotTarget", "Green" }, color_aimbot_target.current.color.y);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AimbotTarget", "Blue" }, color_aimbot_target.current.color.z);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AimbotTarget", "Alpha" }, color_aimbot_target.current.color.w);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AimbotTarget", "Speed" }, color_aimbot_target.current.value);

		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AimbotTargetText", "Red" }, color_aimbot_target_text.current.color.x);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AimbotTargetText", "Green" }, color_aimbot_target_text.current.color.y);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AimbotTargetText", "Blue" }, color_aimbot_target_text.current.color.z);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AimbotTargetText", "Alpha" }, color_aimbot_target_text.current.color.w);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AimbotTargetText", "Speed" }, color_aimbot_target_text.current.value);

		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AimbotTargetOutline", "Red" }, color_aimbot_target_outline.current.color.x);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AimbotTargetOutline", "Green" }, color_aimbot_target_outline.current.color.y);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AimbotTargetOutline", "Blue" }, color_aimbot_target_outline.current.color.z);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AimbotTargetOutline", "Alpha" }, color_aimbot_target_outline.current.color.w);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AimbotTargetOutline", "Speed" }, color_aimbot_target_outline.current.value);

		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AntiAimTarget", "Red" }, color_anti_aim_target.current.color.x);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AntiAimTarget", "Green" }, color_anti_aim_target.current.color.y);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AntiAimTarget", "Blue" }, color_anti_aim_target.current.color.z);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AntiAimTarget", "Alpha" }, color_anti_aim_target.current.color.w);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AntiAimTarget", "Speed" }, color_anti_aim_target.current.value);

		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AntiAimTargetText", "Red" }, color_anti_aim_target_text.current.color.x);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AntiAimTargetText", "Green" }, color_anti_aim_target_text.current.color.y);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AntiAimTargetText", "Blue" }, color_anti_aim_target_text.current.color.z);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AntiAimTargetText", "Alpha" }, color_anti_aim_target_text.current.color.w);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AntiAimTargetText", "Speed" }, color_anti_aim_target_text.current.value);

		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AntiAimTargetOutline", "Red" }, color_anti_aim_target_outline.current.color.x);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AntiAimTargetOutline", "Green" }, color_anti_aim_target_outline.current.color.y);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AntiAimTargetOutline", "Blue" }, color_anti_aim_target_outline.current.color.z);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AntiAimTargetOutline", "Alpha" }, color_anti_aim_target_outline.current.color.w);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AntiAimTargetOutline", "Speed" }, color_anti_aim_target_outline.current.value);

		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "Prioritized", "Red" }, color_prioritized.current.color.x);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "Prioritized", "Green" }, color_prioritized.current.color.y);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "Prioritized", "Blue" }, color_prioritized.current.color.z);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "Prioritized", "Alpha" }, color_prioritized.current.color.w);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "Prioritized", "Speed" }, color_prioritized.current.value);

		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "PrioritizedText", "Red" }, color_prioritized_text.current.color.x);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "PrioritizedText", "Green" }, color_prioritized_text.current.color.y);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "PrioritizedText", "Blue" }, color_prioritized_text.current.color.z);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "PrioritizedText", "Alpha" }, color_prioritized_text.current.color.w);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "PrioritizedText", "Speed" }, color_prioritized_text.current.value);

		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "PrioritizedOutline", "Red" }, color_prioritized_outline.current.color.x);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "PrioritizedOutline", "Green" }, color_prioritized_outline.current.color.y);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "PrioritizedOutline", "Blue" }, color_prioritized_outline.current.color.z);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "PrioritizedOutline", "Alpha" }, color_prioritized_outline.current.color.w);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "PrioritizedOutline", "Speed" }, color_prioritized_outline.current.value);

		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "ShieldBoundingBox", "Red" }, color_shield_bounding_box.current.color.x);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "ShieldBoundingBox", "Green" }, color_shield_bounding_box.current.color.y);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "ShieldBoundingBox", "Blue" }, color_shield_bounding_box.current.color.z);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "ShieldBoundingBox", "Alpha" }, color_shield_bounding_box.current.color.w);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "ShieldBoundingBox", "Speed" }, color_shield_bounding_box.current.value);

		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "Multipoints", "Red" }, color_multi_points.current.color.x);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "Multipoints", "Green" }, color_multi_points.current.color.y);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "Multipoints", "Blue" }, color_multi_points.current.color.z);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "Multipoints", "Alpha" }, color_multi_points.current.color.w);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "Multipoints", "Speed" }, color_multi_points.current.value);

		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "MultipointsOutline", "Red" }, color_multi_points_outline.current.color.x);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "MultipointsOutline", "Green" }, color_multi_points_outline.current.color.y);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "MultipointsOutline", "Blue" }, color_multi_points_outline.current.color.z);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "MultipointsOutline", "Alpha" }, color_multi_points_outline.current.color.w);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "MultipointsOutline", "Speed" }, color_multi_points_outline.current.value);

		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AimPos", "Red" }, color_aim_pos.current.color.x);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AimPos", "Green" }, color_aim_pos.current.color.y);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AimPos", "Blue" }, color_aim_pos.current.color.z);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AimPos", "Alpha" }, color_aim_pos.current.color.w);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AimPos", "Speed" }, color_aim_pos.current.value);

		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AimPosOutline", "Red" }, color_aim_pos_outline.current.color.x);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AimPosOutline", "Green" }, color_aim_pos_outline.current.color.y);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AimPosOutline", "Blue" }, color_aim_pos_outline.current.color.z);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AimPosOutline", "Alpha" }, color_aim_pos_outline.current.color.w);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "AimPosOutline", "Speed" }, color_aim_pos_outline.current.value);

		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "Crosshair", "Red" }, color_cross_hair.current.color.x);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "Crosshair", "Green" }, color_cross_hair.current.color.y);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "Crosshair", "Blue" }, color_cross_hair.current.color.z);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "Crosshair", "Alpha" }, color_cross_hair.current.color.w);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "Crosshair", "Speed" }, color_cross_hair.current.value);

		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "TracerLine", "Red" }, color_tracer_line.current.color.x);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "TracerLine", "Green" }, color_tracer_line.current.color.y);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "TracerLine", "Blue" }, color_tracer_line.current.color.z);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "TracerLine", "Alpha" }, color_tracer_line.current.color.w);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "TracerLine", "Speed" }, color_tracer_line.current.value);

		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "TracerHit", "Red" }, color_tracer_hit.current.color.x);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "TracerHit", "Green" }, color_tracer_hit.current.color.y);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "TracerHit", "Blue" }, color_tracer_hit.current.color.z);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "TracerHit", "Alpha" }, color_tracer_hit.current.color.w);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "TracerHit", "Speed" }, color_tracer_hit.current.value);

		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "TracerHitOutline", "Red" }, color_tracer_hit_outline.current.color.x);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "TracerHitOutline", "Green" }, color_tracer_hit_outline.current.color.y);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "TracerHitOutline", "Blue" }, color_tracer_hit_outline.current.color.z);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "TracerHitOutline", "Alpha" }, color_tracer_hit_outline.current.color.w);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "TracerHitOutline", "Speed" }, color_tracer_hit_outline.current.value);

		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "ThreatWarning", "Red" }, color_threat_warning.current.color.x);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "ThreatWarning", "Green" }, color_threat_warning.current.color.y);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "ThreatWarning", "Blue" }, color_threat_warning.current.color.z);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "ThreatWarning", "Alpha" }, color_threat_warning.current.color.w);
		niggerware::utils::file::json_get(j, { "IW4", "Esp", "Colors", "ThreatWarning", "Speed" }, color_threat_warning.current.value);

		niggerware::utils::file::json_get(j, { "IW4", "Chams", "GlobalSettings", "Mode" }, chams_mode.current.integer);
		niggerware::utils::file::json_get(j, { "IW4", "Chams", "GlobalSettings", "Wireframe" }, chams_wire_frame.current.integer);

		niggerware::utils::file::json_get(j, { "IW4", "Chams", "BasicSettings", "Wallhack" }, chams_wall_hack.current.enabled);
		niggerware::utils::file::json_get(j, { "IW4", "Chams", "BasicSettings", "Viewmodel" }, chams_view_model.current.enabled);
		niggerware::utils::file::json_get(j, { "IW4", "Chams", "BasicSettings", "Weapons" }, chams_weapons.current.enabled);
		niggerware::utils::file::json_get(j, { "IW4", "Chams", "BasicSettings", "Sky" }, chams_sky.current.enabled);
		niggerware::utils::file::json_get(j, { "IW4", "Chams", "BasicSettings", "Glass" }, chams_glass.current.enabled);
		niggerware::utils::file::json_get(j, { "IW4", "Chams", "BasicSettings", "NoSmoke" }, chams_no_smoke.current.enabled);

		niggerware::utils::file::json_get(j, { "IW4", "Chams", "Colors", "AxisVisible", "Red" }, chams_axis_visible.current.color.x);
		niggerware::utils::file::json_get(j, { "IW4", "Chams", "Colors", "AxisVisible", "Green" }, chams_axis_visible.current.color.y);
		niggerware::utils::file::json_get(j, { "IW4", "Chams", "Colors", "AxisVisible", "Blue" }, chams_axis_visible.current.color.z);
		niggerware::utils::file::json_get(j, { "IW4", "Chams", "Colors", "AxisVisible", "Alpha" }, chams_axis_visible.current.color.w);
		niggerware::utils::file::json_get(j, { "IW4", "Chams", "Colors", "AxisVisible", "Speed" }, chams_axis_visible.current.value);

		niggerware::utils::file::json_get(j, { "IW4", "Chams", "Colors", "AxisOccluded", "Red" }, chams_axis_occluded.current.color.x);
		niggerware::utils::file::json_get(j, { "IW4", "Chams", "Colors", "AxisOccluded", "Green" }, chams_axis_occluded.current.color.y);
		niggerware::utils::file::json_get(j, { "IW4", "Chams", "Colors", "AxisOccluded", "Blue" }, chams_axis_occluded.current.color.z);
		niggerware::utils::file::json_get(j, { "IW4", "Chams", "Colors", "AxisOccluded", "Alpha" }, chams_axis_occluded.current.color.w);
		niggerware::utils::file::json_get(j, { "IW4", "Chams", "Colors", "AxisOccluded", "Speed" }, chams_axis_occluded.current.value);

		niggerware::utils::file::json_get(j, { "IW4", "Chams", "Colors", "AlliesVisible", "Red" }, chams_allies_visible.current.color.x);
		niggerware::utils::file::json_get(j, { "IW4", "Chams", "Colors", "AlliesVisible", "Green" }, chams_allies_visible.current.color.y);
		niggerware::utils::file::json_get(j, { "IW4", "Chams", "Colors", "AlliesVisible", "Blue" }, chams_allies_visible.current.color.z);
		niggerware::utils::file::json_get(j, { "IW4", "Chams", "Colors", "AlliesVisible", "Alpha" }, chams_allies_visible.current.color.w);
		niggerware::utils::file::json_get(j, { "IW4", "Chams", "Colors", "AlliesVisible", "Speed" }, chams_allies_visible.current.value);

		niggerware::utils::file::json_get(j, { "IW4", "Chams", "Colors", "AlliesOccluded", "Red" }, chams_allies_occluded.current.color.x);
		niggerware::utils::file::json_get(j, { "IW4", "Chams", "Colors", "AlliesOccluded", "Green" }, chams_allies_occluded.current.color.y);
		niggerware::utils::file::json_get(j, { "IW4", "Chams", "Colors", "AlliesOccluded", "Blue" }, chams_allies_occluded.current.color.z);
		niggerware::utils::file::json_get(j, { "IW4", "Chams", "Colors", "AlliesOccluded", "Alpha" }, chams_allies_occluded.current.color.w);
		niggerware::utils::file::json_get(j, { "IW4", "Chams", "Colors", "AlliesOccluded", "Speed" }, chams_allies_occluded.current.value);

		niggerware::utils::file::json_get(j, { "IW4", "Chams", "Colors", "ViewmodelVisible", "Red" }, chams_view_model_visible.current.color.x);
		niggerware::utils::file::json_get(j, { "IW4", "Chams", "Colors", "ViewmodelVisible", "Green" }, chams_view_model_visible.current.color.y);
		niggerware::utils::file::json_get(j, { "IW4", "Chams", "Colors", "ViewmodelVisible", "Blue" }, chams_view_model_visible.current.color.z);
		niggerware::utils::file::json_get(j, { "IW4", "Chams", "Colors", "ViewmodelVisible", "Alpha" }, chams_view_model_visible.current.color.w);
		niggerware::utils::file::json_get(j, { "IW4", "Chams", "Colors", "ViewmodelVisible", "Speed" }, chams_view_model_visible.current.value);

		niggerware::utils::file::json_get(j, { "IW4", "Chams", "Colors", "ViewmodelOccluded", "Red" }, chams_view_model_occluded.current.color.x);
		niggerware::utils::file::json_get(j, { "IW4", "Chams", "Colors", "ViewmodelOccluded", "Green" }, chams_view_model_occluded.current.color.y);
		niggerware::utils::file::json_get(j, { "IW4", "Chams", "Colors", "ViewmodelOccluded", "Blue" }, chams_view_model_occluded.current.color.z);
		niggerware::utils::file::json_get(j, { "IW4", "Chams", "Colors", "ViewmodelOccluded", "Alpha" }, chams_view_model_occluded.current.color.w);
		niggerware::utils::file::json_get(j, { "IW4", "Chams", "Colors", "ViewmodelOccluded", "Speed" }, chams_view_model_occluded.current.value);

		niggerware::utils::file::json_get(j, { "IW4", "Chams", "Colors", "WeaponsVisible", "Red" }, chams_weapons_visible.current.color.x);
		niggerware::utils::file::json_get(j, { "IW4", "Chams", "Colors", "WeaponsVisible", "Green" }, chams_weapons_visible.current.color.y);
		niggerware::utils::file::json_get(j, { "IW4", "Chams", "Colors", "WeaponsVisible", "Blue" }, chams_weapons_visible.current.color.z);
		niggerware::utils::file::json_get(j, { "IW4", "Chams", "Colors", "WeaponsVisible", "Alpha" }, chams_weapons_visible.current.color.w);
		niggerware::utils::file::json_get(j, { "IW4", "Chams", "Colors", "WeaponsVisible", "Speed" }, chams_weapons_visible.current.value);

		niggerware::utils::file::json_get(j, { "IW4", "Chams", "Colors", "WeaponsOccluded", "Red" }, chams_weapons_occluded.current.color.x);
		niggerware::utils::file::json_get(j, { "IW4", "Chams", "Colors", "WeaponsOccluded", "Green" }, chams_weapons_occluded.current.color.y);
		niggerware::utils::file::json_get(j, { "IW4", "Chams", "Colors", "WeaponsOccluded", "Blue" }, chams_weapons_occluded.current.color.z);
		niggerware::utils::file::json_get(j, { "IW4", "Chams", "Colors", "WeaponsOccluded", "Alpha" }, chams_weapons_occluded.current.color.w);
		niggerware::utils::file::json_get(j, { "IW4", "Chams", "Colors", "WeaponsOccluded", "Speed" }, chams_weapons_occluded.current.value);

		niggerware::utils::file::json_get(j, { "IW4", "Chams", "Colors", "SkyVisible", "Red" }, chams_sky_visible.current.color.x);
		niggerware::utils::file::json_get(j, { "IW4", "Chams", "Colors", "SkyVisible", "Green" }, chams_sky_visible.current.color.y);
		niggerware::utils::file::json_get(j, { "IW4", "Chams", "Colors", "SkyVisible", "Blue" }, chams_sky_visible.current.color.z);
		niggerware::utils::file::json_get(j, { "IW4", "Chams", "Colors", "SkyVisible", "Alpha" }, chams_sky_visible.current.color.w);
		niggerware::utils::file::json_get(j, { "IW4", "Chams", "Colors", "SkyVisible", "Speed" }, chams_sky_visible.current.value);

		niggerware::utils::file::json_get(j, { "IW4", "Misc", "BasicSettings", "ApplyPrediction" }, apply_prediction.current.enabled);
		niggerware::utils::file::json_get(j, { "IW4", "Misc", "BasicSettings", "Lagometer" }, lagometer.current.enabled);
		niggerware::utils::file::json_get(j, { "IW4", "Misc", "BasicSettings", "FullAutoAllWeapons" }, full_auto_all_weapons.current.enabled);

		niggerware::utils::file::json_get(j, { "IW4", "Misc", "BasicSettings", "FreezeServer" }, freeze_server.current.enabled);

		niggerware::utils::file::json_get(j, { "IW4", "Misc", "AdvancedSettings", "ThirdPerson" }, third_person.current.enabled);
		niggerware::utils::file::json_get(j, { "IW4", "Misc", "AdvancedSettings", "TeamKiller" }, team_killer.current.enabled);
		niggerware::utils::file::json_get(j, { "IW4", "Misc", "AdvancedSettings", "BunnyHop" }, bunny_hop.current.enabled);

		niggerware::utils::file::json_get(j, { "IW4", "Misc", "AdvancedSettings", "DebugMode" }, debug_mode.current.enabled);

		niggerware::utils::file::json_get(j, { "IW4", "Misc", "AimbotTweaks", "Aimbone" }, aim_bone.current.integer);
		niggerware::utils::file::json_get(j, { "IW4", "Misc", "AimbotTweaks", "Aimangle" }, aim_angle.current.value);
		niggerware::utils::file::json_get(j, { "IW4", "Misc", "AimbotTweaks", "Aimpower" }, aim_power.current.value);
		niggerware::utils::file::json_get(j, { "IW4", "Misc", "AimbotTweaks", "MinDamage" }, min_damage.current.value);
		niggerware::utils::file::json_get(j, { "IW4", "Misc", "AimbotTweaks", "FirerateLimiter" }, fire_rate_limiter.current.value);
		niggerware::utils::file::json_get(j, { "IW4", "Misc", "AimbotTweaks", "AutoaimTime" }, auto_aim_time.current.value);
		niggerware::utils::file::json_get(j, { "IW4", "Misc", "AimbotTweaks", "AutoaimDelay" }, auto_aim_delay.current.value);
		niggerware::utils::file::json_get(j, { "IW4", "Misc", "AimbotTweaks", "AutozoomDelay" }, auto_zoom_delay.current.value);
		niggerware::utils::file::json_get(j, { "IW4", "Misc", "AimbotTweaks", "AutofireDelay" }, auto_fire_delay.current.value);
		niggerware::utils::file::json_get(j, { "IW4", "Misc", "AimbotTweaks", "FakeLag" }, fake_lag.current.value);
		niggerware::utils::file::json_get(j, { "IW4", "Misc", "AimbotTweaks", "MultipointDivisor" }, multipoint_divisor.current.value);
		niggerware::utils::file::json_get(j, { "IW4", "Misc", "AimbotTweaks", "MultipointRadius" }, multipoint_radius.current.value);
		niggerware::utils::file::json_get(j, { "IW4", "Misc", "AimbotTweaks", "ThirdPersonHotkey" }, third_person_hotkey.current.integer);
		niggerware::utils::file::json_get(j, { "IW4", "Misc", "AimbotTweaks", "AirstuckHotkey" }, air_stuck_hotkey.current.integer);

		niggerware::utils::file::json_get(j, { "IW4", "Misc", "TrollToolkit", "Killspam" }, kill_spam.current.enabled);
		niggerware::utils::file::json_get(j, { "IW4", "Misc", "TrollToolkit", "KillspamMessageFromVictim" }, kill_spam_message_from_victim.current.enabled);
		niggerware::utils::file::json_get(j, { "IW4", "Misc", "TrollToolkit", "MockChat" }, mock_chat.current.enabled);
		niggerware::utils::file::json_get(j, { "IW4", "Misc", "TrollToolkit", "NameStealer" }, name_stealer.current.enabled);
		niggerware::utils::file::json_get(j, { "IW4", "Misc", "TrollToolkit", "KillspamMessage" }, kill_spam_message.current.string);
		niggerware::utils::file::json_get(j, { "IW4", "Misc", "TrollToolkit", "MockChatMessage" }, mock_chat_message.current.string);
		niggerware::utils::file::json_get(j, { "IW4", "Misc", "TrollToolkit", "EndRoundHotkey" }, end_round_hotkey.current.integer);
		niggerware::utils::file::json_get(j, { "IW4", "Misc", "TrollToolkit", "VoiceChatHotkey" }, voice_chat_hotkey.current.integer);

		niggerware::utils::file::json_get(j, { "IW4", "Misc", "Dvars", "FieldOfView" }, field_of_view.current.value);
		niggerware::utils::file::json_get(j, { "IW4", "Misc", "Dvars", "ThirdPersonRange" }, third_person_range.current.value);
		niggerware::utils::file::json_get(j, { "IW4", "Misc", "Dvars", "FramesPerSecond" }, frames_per_second.current.value);

		niggerware::utils::file::json_get(j, { "IW4", "Misc", "Functions", "ChangeName" }, change_name.current.string);
		niggerware::utils::file::json_get(j, { "IW4", "Misc", "Functions", "SpoofSteamId" }, spoof_steam_id.current.string);
		niggerware::utils::file::json_get(j, { "IW4", "Misc", "Functions", "SpoofIpAddress" }, spoof_ip_address.current.string);

		niggerware::utils::file::json_get(j, { "IW4", "Host", "Protections", "AntiLeave" }, anti_leave.current.enabled);
		niggerware::utils::file::json_get(j, { "IW4", "Host", "Protections", "AntiExploit" }, anti_exploit.current.enabled);
		niggerware::utils::file::json_get(j, { "IW4", "Host", "Protections", "AntiExploitMessageFromVictim" }, anti_exploit_message_from_victim.current.enabled);
		niggerware::utils::file::json_get(j, { "IW4", "Host", "Protections", "AntiExploitMessage" }, anti_exploit_message.current.string);
		niggerware::utils::file::json_get(j, { "IW4", "Host", "Protections", "PreferHostMode" }, prefer_host_mode.current.integer);
		niggerware::utils::file::json_get(j, { "IW4", "Host", "Protections", "ForceHostHotkey" }, force_host_hotkey.current.integer);

		niggerware::utils::file::json_get(j, { "IW4", "Host", "TrollToolkit", "AutoTeabag" }, auto_tea_bag.current.enabled);
		niggerware::utils::file::json_get(j, { "IW4", "Host", "TrollToolkit", "AutoTeabagMessageFromVictim" }, auto_tea_bag_message_from_victim.current.enabled);
		niggerware::utils::file::json_get(j, { "IW4", "Host", "TrollToolkit", "AutoTeabagMessage" }, auto_tea_bag_message.current.string);
		niggerware::utils::file::json_get(j, { "IW4", "Host", "TrollToolkit", "ForgeMode" }, forge_mode.current.integer);
		niggerware::utils::file::json_get(j, { "IW4", "Host", "TrollToolkit", "TeleportMode" }, teleport_mode.current.integer);
		niggerware::utils::file::json_get(j, { "IW4", "Host", "TrollToolkit", "MasskillMode" }, mass_kill_mode.current.integer);

		niggerware::utils::file::json_get(j, { "IW4", "Host", "PlayerMods", "WalkSpeed" }, walk_speed.current.integer);
		niggerware::utils::file::json_get(j, { "IW4", "Host", "PlayerMods", "JumpHeight" }, jump_height.current.value);
		niggerware::utils::file::json_get(j, { "IW4", "Host", "PlayerMods", "HostAutowall" }, host_auto_wall.current.enabled);
		niggerware::utils::file::json_get(j, { "IW4", "Host", "PlayerMods", "RapidFire" }, rapid_fire.current.enabled);
		niggerware::utils::file::json_get(j, { "IW4", "Host", "PlayerMods", "NoReload" }, no_reload.current.enabled);

		niggerware::utils::file::json_get(j, { "IW4", "Host", "LobbySettings", "MapName" }, map_name.current.integer);
		niggerware::utils::file::json_get(j, { "IW4", "Host", "LobbySettings", "GameType" }, game_type.current.integer);
		niggerware::utils::file::json_get(j, { "IW4", "Host", "LobbySettings", "MaxPlayers" }, max_players.current.integer);
		niggerware::utils::file::json_get(j, { "IW4", "Host", "LobbySettings", "Hardcore" }, hard_core.current.enabled);
		niggerware::utils::file::json_get(j, { "IW4", "Host", "LobbySettings", "AllowKillcam" }, allow_killcam.current.enabled);

		niggerware::utils::file::json_get(j, { "IW4", "Host", "Functions", "SpawnBots" }, spawn_bots.current.integer);

		niggerware::utils::file::json_get(j, { "IW4", "Tools", "Stats", "Rank" }, stat_rank.current.integer);
		niggerware::utils::file::json_get(j, { "IW4", "Tools", "Stats", "Prestige" }, stat_prestige.current.integer);

		niggerware::utils::file::json_get(j, { "IW4", "Tools", "Toggles", "GodMode" }, toggle_god_mode.current.integer);
		niggerware::utils::file::json_get(j, { "IW4", "Tools", "Toggles", "NoClip" }, toggle_no_clip.current.integer);
		niggerware::utils::file::json_get(j, { "IW4", "Tools", "Toggles", "UfoMode" }, toggle_ufo_mode.current.integer);
		niggerware::utils::file::json_get(j, { "IW4", "Tools", "Toggles", "Freeze" }, toggle_freeze.current.integer);
		niggerware::utils::file::json_get(j, { "IW4", "Tools", "Toggles", "InfiniteAmmo" }, toggle_infinite_ammo.current.integer);
		niggerware::utils::file::json_get(j, { "IW4", "Tools", "Toggles", "Invisibility" }, toggle_invisibility.current.integer);
		niggerware::utils::file::json_get(j, { "IW4", "Tools", "Toggles", "SuperSpeed" }, toggle_super_speed.current.integer);
		niggerware::utils::file::json_get(j, { "IW4", "Tools", "Toggles", "AkimboWeapons" }, toggle_akimbo_weapons.current.integer);

		niggerware::utils::file::json_get(j, { "IW4", "Tools", "CommandInput", "Cbuf_AddText" }, cbuf_add_text.current.string);
		niggerware::utils::file::json_get(j, { "IW4", "Tools", "CommandInput", "CL_AddReliableCommand" }, cl_add_reliable_command.current.string);
		niggerware::utils::file::json_get(j, { "IW4", "Tools", "CommandInput", "SV_GameSendServerCommand" }, sv_game_send_server_command.current.string);

		niggerware::utils::file::json_get(j, { "IW4", "Tools", "Materials", "Flip" }, material_flip.current.enabled);
		niggerware::utils::file::json_get(j, { "IW4", "Tools", "Materials", "Width" }, material_width.current.integer);
		niggerware::utils::file::json_get(j, { "IW4", "Tools", "Materials", "Height" }, material_height.current.integer);

		niggerware::utils::string::copy(main_gui.text_buffers.kill_spam_message, kill_spam_message.current.string);
		niggerware::utils::string::copy(main_gui.text_buffers.mock_chat_message, mock_chat_message.current.string);
		niggerware::utils::string::copy(main_gui.text_buffers.change_name, change_name.current.string);
		niggerware::utils::string::copy(main_gui.text_buffers.spoof_steam_id, spoof_steam_id.current.string);
		niggerware::utils::string::copy(main_gui.text_buffers.spoof_ip_address, spoof_ip_address.current.string);
		niggerware::utils::string::copy(main_gui.text_buffers.anti_exploit_message, anti_exploit_message.current.string);
		niggerware::utils::string::copy(main_gui.text_buffers.auto_tea_bag_message, auto_tea_bag_message.current.string);
		niggerware::utils::string::copy(main_gui.text_buffers.cbuf_add_text, cbuf_add_text.current.string);
		niggerware::utils::string::copy(main_gui.text_buffers.cl_add_reliable_command, cl_add_reliable_command.current.string);
		niggerware::utils::string::copy(main_gui.text_buffers.sv_game_send_server_command, sv_game_send_server_command.current.string);

		return true;
	}
	/*
	//=====================================================================================
	*/
	void configs_c::draw_menu_tab()
	{
		if (ImGui::BeginTabItem("Configs"))
		{
			config_list.config_files.clear();

			for (auto& file : std::filesystem::directory_iterator{ "." })
			{
				if (niggerware::utils::string::is_equal(file.path().extension().string(), ".json"))
				{
					config_list.config_files.push_back(file.path().filename().string());
				}
			}

			ImGui::PushItemWidth(ImGui::GetContentRegionAvailWidth());
			if (ImGui::ListBoxHeader("##configs", config_list.config_files.size(), 20))
			{
				config_list.set_config_selection();

				ImGui::ListBoxFooter();
			} ImGui::PopItemWidth();

			ImGui::PushItemWidth(304.0f * main_gui.scaling_factor);
			ImGui::InputTextEx("##new", "New config name...", config_list.new_config_name, sizeof(config_list.new_config_name), {}, ImGuiInputTextFlags_CharsNoBlank); ImGui::SameLine();
			ImGui::PopItemWidth();
			if (ImGui::Button("Create", { 40.0f * main_gui.scaling_factor, 0.0f }))
			{
				std::filesystem::directory_entry file(config_list.new_config_name);

				if (!file.path().string().empty())
				{
					save(file.path().string() + ".json");
					niggerware::utils::memory::zero(config_list.new_config_name, sizeof(config_list.new_config_name));
				}
			} ImGui::SameLine();

			if (ImGui::Button("Delete", { 40.0f * main_gui.scaling_factor, 0.0f }))
			{
				if (!config_list.config_files.empty())
				{
					std::filesystem::remove(config_list.get_config_selection());
				}
			} ImGui::SameLine();

			if (ImGui::Button("Save", { 40.0f * main_gui.scaling_factor, 0.0f }))
			{
				if (!config_list.config_files.empty())
				{
					save(config_list.get_config_selection());
				}
			} ImGui::SameLine();

			if (ImGui::Button("Load", { 40.0f * main_gui.scaling_factor, 0.0f }))
			{
				if (!config_list.config_files.empty())
				{
					load(config_list.get_config_selection());
				}
			}

			ImGui::EndTabItem();
		}
	}
	/*
	//=====================================================================================
	*/
	configs_c::cvar_s configs_c::add_bool(const std::string& name, const bool value)
	{
		cvar_value_s cvar_value;

		cvar_value.enabled = value;

		return { name, {}, {}, cvar_type_bool, cvar_value, {}, {} };
	}
	/*
	//=====================================================================================
	*/
	configs_c::cvar_s configs_c::add_int(const std::string& name, const std::vector<std::string>& items, const std::int32_t value, const std::int32_t min, const std::int32_t max, const std::int32_t step, const std::string& format)
	{
		cvar_value_s cvar_value;
		cvar_limits_s cvar_limits;
		cvar_step_s cvar_step;

		cvar_value.integer = value;
		cvar_limits.integer.min = min;
		cvar_limits.integer.max = max;
		cvar_step.integer = step;

		return { name, format, items, cvar_type_int, cvar_value, cvar_limits, cvar_step };
	}
	/*
	//=====================================================================================
	*/
	configs_c::cvar_s configs_c::add_float(const std::string& name, const std::float_t value, const std::float_t min, const std::float_t max, const std::float_t step, const std::string& format)
	{
		cvar_value_s cvar_value;
		cvar_limits_s cvar_limits;
		cvar_step_s cvar_step;

		cvar_value.value = value;
		cvar_limits.value.min = min;
		cvar_limits.value.max = max;
		cvar_step.value = step;

		return { name, format, {}, cvar_type_float, cvar_value, cvar_limits, cvar_step };
	}
	/*
	//=====================================================================================
	*/
	configs_c::cvar_s configs_c::add_string(const std::string& name, const std::string& value)
	{
		cvar_value_s cvar_value;

		cvar_value.string = value;

		return { name, {}, {}, cvar_type_string, cvar_value, {}, {} };
	}
	/*
	//=====================================================================================
	*/
	configs_c::cvar_s configs_c::add_color(const std::string& name, const ImVec4& value, const std::float_t speed, const std::float_t minspeed, const std::float_t maxspeed)
	{
		cvar_value_s cvar_value;
		cvar_limits_s cvar_limits;

		cvar_value.color = value;
		cvar_value.value = speed;
		cvar_limits.value.min = minspeed;
		cvar_limits.value.max = maxspeed;

		return { name, {}, {}, cvar_type_color, cvar_value, cvar_limits, {} };
	}
}

//=====================================================================================