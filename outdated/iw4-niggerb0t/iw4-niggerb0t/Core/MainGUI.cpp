//=====================================================================================

#include "../../StdAfx.hpp"

//=====================================================================================

namespace iw4
{
	main_gui_c main_gui;

	MainWndProc_t MainWndProc_o = std::recast<MainWndProc_t>(offsets::MainWndProc);
	EndScene_t EndScene_o;
	Reset_t Reset_o;

	void main_gui_c::init()
	{
		window_handle = structures::get_window_handle();
		render_device = structures::get_render_device();

		while (!window_handle)
			window_handle = structures::get_window_handle();

		while (!render_device)
			render_device = structures::get_render_device();

		while (!EndScene_o)
			EndScene_o = niggerware::utils::hook::virtual_function<EndScene_t>(render_device, 42);

		while (!Reset_o)
			Reset_o = niggerware::utils::hook::virtual_function<Reset_t>(render_device, 16);

		while (!DrawIndexedPrimitive_o)
			DrawIndexedPrimitive_o = niggerware::utils::hook::virtual_function<DrawIndexedPrimitive_t>(render_device, 82);

		niggerware::utils::hook::attach(EndScene_o, EndScene_h);
		niggerware::utils::hook::attach(Reset_o, Reset_h);
		niggerware::utils::hook::attach(DrawIndexedPrimitive_o, DrawIndexedPrimitive_h);
	}
	/*
	//=====================================================================================
	*/
	void main_gui_c::free()
	{
		niggerware::utils::hook::detach(EndScene_o, EndScene_h);
		niggerware::utils::hook::detach(Reset_o, Reset_h);
		niggerware::utils::hook::detach(DrawIndexedPrimitive_o, DrawIndexedPrimitive_h);

		safe_release(&fill_shader);

		safe_release(&axis_visible_texture);
		safe_release(&axis_occluded_texture);
		safe_release(&allies_visible_texture);
		safe_release(&allies_occluded_texture);
		safe_release(&view_model_visible_texture);
		safe_release(&view_model_occluded_texture);
		safe_release(&weapons_visible_texture);
		safe_release(&weapons_occluded_texture);

		ImGui_ImplDX9_InvalidateDeviceObjects();
		ImGui_ImplWin32_Shutdown();
		ImGui::DestroyContext();

		SetWindowLongPtr(window_handle, GWLP_WNDPROC, std::recast<std::intptr_t>(MainWndProc_o));
	}
	/*
	//=====================================================================================
	*/
	ImVec2 main_gui_c::get_view_port()
	{
		RECT rect;

		GetWindowRect(window_handle, &rect);

		return { std::stcast<std::float_t>(rect.right - rect.left), std::stcast<std::float_t>(rect.bottom - rect.top) };
	}
	/*
	//=====================================================================================
	*/
	void main_gui_c::setup_imgui()
	{
		window_handle = structures::get_window_handle();
		render_device = structures::get_render_device();

		if (!window_handle || !render_device)
			return;

		if (!get_view_port().x || !get_view_port().y)
			return;

		MainWndProc_o = std::recast<WNDPROC>(SetWindowLongPtr(window_handle, GWLP_WNDPROC, std::recast<std::intptr_t>(MainWndProc_h)));

		ImGui::CreateContext();
		ImGui_ImplWin32_Init(window_handle);
		ImGui_ImplDX9_Init(render_device);

		auto& io = ImGui::GetIO();
		auto& style = ImGui::GetStyle();

		io.IniFilename = default_ini.c_str();
		io.LogFilename = default_log.c_str();

		scaling_factor = get_view_port().y / 1080.0f;

		tahoma_size = scaling_factor * 13.0f;
		bank_gothic_pro_light_size = scaling_factor * 14.0f;
		eurostile_extended_size = scaling_factor * 18.0f;

		tahoma = io.Fonts->AddFontDefault(tahoma_size);
		style.ScaleAllSizes(scaling_factor);

		ImGui::MergeIconsWithLatestFont(tahoma_size);

		bank_gothic_pro_light = io.Fonts->AddFontFromMemoryCompressedBase85TTF(bank_gothic_pro_light_otf_compressed_data_base85, bank_gothic_pro_light_size);
		eurostile_extended = io.Fonts->AddFontFromMemoryCompressedBase85TTF(eurostile_extended_compressed_data_base85, eurostile_extended_size);

		drawing.compass.compass_size = 720.0f * scaling_factor;
		drawing.compass.arrow_size = 27.0f * scaling_factor;

		drawing.radar.radar_size = 200.0f * scaling_factor;
		drawing.radar.blip_size = 8.0f * scaling_factor;

		create_shader(render_device, &fill_shader);

		D3DXCreateTexture(render_device, 8, 8, D3DX_DEFAULT, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &axis_visible_texture);
		D3DXCreateTexture(render_device, 8, 8, D3DX_DEFAULT, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &axis_occluded_texture);
		D3DXCreateTexture(render_device, 8, 8, D3DX_DEFAULT, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &allies_visible_texture);
		D3DXCreateTexture(render_device, 8, 8, D3DX_DEFAULT, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &allies_occluded_texture);
		D3DXCreateTexture(render_device, 8, 8, D3DX_DEFAULT, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &view_model_visible_texture);
		D3DXCreateTexture(render_device, 8, 8, D3DX_DEFAULT, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &view_model_occluded_texture);
		D3DXCreateTexture(render_device, 8, 8, D3DX_DEFAULT, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &weapons_visible_texture);
		D3DXCreateTexture(render_device, 8, 8, D3DX_DEFAULT, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &weapons_occluded_texture);

		initialized = true;
	}
	/*
	//=====================================================================================
	*/
	void main_gui_c::invalidate()
	{
		if (window_handle != structures::get_window_handle() || render_device != structures::get_render_device())
		{
			ImGui_ImplWin32_Shutdown();
			ImGui_ImplDX9_InvalidateDeviceObjects();

			initialized = false;
		}
	}
	/*
	//=====================================================================================
	*/
	void main_gui_c::create_shader(IDirect3DDevice9* device, IDirect3DPixelShader9** shader)
	{
		ID3DXBuffer* asm_shader;
		std::string str_shader("ps_3_0\nmov oC0, c1\n");

		D3DXAssembleShader(str_shader.c_str(), str_shader.size(), nullptr, nullptr, 0, &asm_shader, nullptr);
		device->CreatePixelShader(std::stcast<const DWORD*>(asm_shader->GetBufferPointer()), shader);

		asm_shader->Release();
	}
	/*
	//=====================================================================================
	*/
	void main_gui_c::set_texture_color(IDirect3DTexture9** texture, std::uint32_t color)
	{
		D3DSURFACE_DESC surface_desc;
		(*texture)->GetLevelDesc(0, &surface_desc);
		D3DLOCKED_RECT locked_rect;
		(*texture)->LockRect(0, &locked_rect, 0, 0);
		auto dest_ptr = std::stcast<std::uint32_t*>(locked_rect.pBits);

		for (auto i{ 0u }; i < surface_desc.Width * surface_desc.Height; i++)
			*dest_ptr++ = color;

		(*texture)->UnlockRect(0);
	}
	/*
	//=====================================================================================
	*/
	void main_gui_c::update_colors()
	{
		auto& io = ImGui::GetIO();

		for (auto& color_var : configs.rgb_colors)
		{
			if (color_var.first->current.value > 0.0f && io.Framerate > 0.0f)
			{
				ImGui::ColorConvertRGBtoHSV(color_var.first->current.color.x, color_var.first->current.color.y, color_var.first->current.color.z, color_var.second.x, color_var.second.y, color_var.second.z);

				color_var.second.x += 0.001f * (color_var.first->current.value / io.Framerate);

				ImGui::ColorConvertHSVtoRGB(color_var.second.x, color_var.second.y, color_var.second.z, color_var.first->current.color.x, color_var.first->current.color.y, color_var.first->current.color.z);
			}

			else
			{
				color_var.second.x = 0.0f;
			}
		}

		if (axis_visible_texture)
			set_texture_color(&axis_visible_texture, D3DCOLOR_COLORVALUE(configs.chams_axis_visible.current.color.x, configs.chams_axis_visible.current.color.y, configs.chams_axis_visible.current.color.z, byte_to_float(255)));

		if (axis_occluded_texture)
			set_texture_color(&axis_occluded_texture, D3DCOLOR_COLORVALUE(configs.chams_axis_occluded.current.color.x, configs.chams_axis_occluded.current.color.y, configs.chams_axis_occluded.current.color.z, byte_to_float(255)));

		if (allies_visible_texture)
			set_texture_color(&allies_visible_texture, D3DCOLOR_COLORVALUE(configs.chams_allies_visible.current.color.x, configs.chams_allies_visible.current.color.y, configs.chams_allies_visible.current.color.z, byte_to_float(255)));

		if (allies_occluded_texture)
			set_texture_color(&allies_occluded_texture, D3DCOLOR_COLORVALUE(configs.chams_allies_occluded.current.color.x, configs.chams_allies_occluded.current.color.y, configs.chams_allies_occluded.current.color.z, byte_to_float(255)));

		if (view_model_visible_texture)
			set_texture_color(&view_model_visible_texture, D3DCOLOR_COLORVALUE(configs.chams_view_model_visible.current.color.x, configs.chams_view_model_visible.current.color.y, configs.chams_view_model_visible.current.color.z, byte_to_float(255)));

		if (view_model_occluded_texture)
			set_texture_color(&view_model_occluded_texture, D3DCOLOR_COLORVALUE(configs.chams_view_model_occluded.current.color.x, configs.chams_view_model_occluded.current.color.y, configs.chams_view_model_occluded.current.color.z, byte_to_float(255)));

		if (weapons_visible_texture)
			set_texture_color(&weapons_visible_texture, D3DCOLOR_COLORVALUE(configs.chams_weapons_visible.current.color.x, configs.chams_weapons_visible.current.color.y, configs.chams_weapons_visible.current.color.z, byte_to_float(0)));

		if (weapons_occluded_texture)
			set_texture_color(&weapons_occluded_texture, D3DCOLOR_COLORVALUE(configs.chams_weapons_occluded.current.color.x, configs.chams_weapons_occluded.current.color.y, configs.chams_weapons_occluded.current.color.z, byte_to_float(0)));
	}
	/*
	//=====================================================================================
	*/
	void main_gui_c::process_lobby()
	{
		hooks.set_dvars();
		hooks.set_third_person();
		hooks.set_third_person_camera();

		for (auto i{ 0 }; i < max_clients; i++)
		{
			if (!functions::is_client_valid(i))
			{
				target_list.priorities[i].is_prioritized = false;
				target_list.priorities[i].is_ignored = false;
				target_list.priorities[i].is_multi_pointed = false;
			}

			if (!functions::NET_CompareAdr(functions::get_client_adr(i), exploits.vulnerable_clients[i].netadr))
			{
				exploits.vulnerable_clients[i].is_vulnerable = false;
				niggerware::utils::memory::zero(&exploits.vulnerable_clients[i].netadr, sizeof(structures::netadr_s));
			}
		}

		if (!functions::NET_CompareAdr(functions::get_client_adr(functions::get_host_num()), exploits.backdoor_info.netadr))
		{
			exploits.backdoor_info.client_num = -1;
			niggerware::utils::memory::zero(&exploits.backdoor_info.netadr, sizeof(structures::netadr_s));
		}
	}
	/*
	//=====================================================================================
	*/
	void main_gui_c::draw_main_gui()
	{
		ImGui::StyleColorsDefault();

		auto& io = ImGui::GetIO();
		auto& style = ImGui::GetStyle();

		io.MouseDrawCursor = show_window;

		ImGui_ImplWin32_NewFrame();
		ImGui_ImplDX9_NewFrame();
		ImGui::NewFrame();

		ImGui::PushStyleColor(ImGuiCol_WindowBg, { 0.0f, 0.0f, 0.0f, 0.0f });
		ImGui::PushStyleColor(ImGuiCol_Border, { 0.0f, 0.0f, 0.0f, 0.0f });

		ImGui::SetNextWindowPos({ 0.0f, 0.0f });
		ImGui::SetNextWindowSize(io.DisplaySize);

		ImGui::Begin("##Invisible", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoInputs);
		ImGui::GetWindowDrawList()->PushClipRectFullScreen();

		ImGui::PopStyleColor(2);

		if (functions::CL_IsLocalClientInGame() && functions::is_in_game_not_spectating())
		{
			drawing.draw_esp();
			drawing.draw_compass();
			drawing.draw_radar();
			drawing.draw_crosshair();
			drawing.draw_tracers();
			drawing.draw_threat_warning();
		}

		auto shadow_color = ImGui::ColorConvertFloat4ToU32({ 0.0f, 0.0f, 0.0f, 1.0f });

		auto water_mark_text(niggerware::utils::string::va("%s - COD MW2 by: InUrFace | Frametime: %s, Ping: %s", niggerware::utils::string::to_upper(program_name).c_str(),
			functions::CL_IsLocalClientInGame() ? niggerware::utils::string::va("%i ms", structures::get_cg()->frameTime).c_str() : "N/A",
			functions::CL_IsLocalClientInGame() ? niggerware::utils::string::va("%i ms", structures::get_client_active()->ping).c_str() : "N/A"));

		auto water_mark_text_size(eurostile_extended->CalcTextSizeA(eurostile_extended_size, std::numeric_limits<std::float_t>::max(), 0.0f, water_mark_text.c_str()));
		auto water_mark_text_color = ImGui::ColorConvertFloat4ToU32({ 1.0f, 1.0f, 1.0f, 1.0f });

		ImGui::GetWindowDrawList()->AddText(eurostile_extended, eurostile_extended_size,
			{ water_mark_text_size.y + 1.0f, eurostile_extended_size - water_mark_text_size.y + 1.0f },
			shadow_color, water_mark_text.c_str());

		ImGui::GetWindowDrawList()->AddText(eurostile_extended, eurostile_extended_size,
			{ water_mark_text_size.y, eurostile_extended_size - water_mark_text_size.y },
			water_mark_text_color, water_mark_text.c_str());

		if (functions::CL_IsLocalClientInGame())
		{
			auto connection_text(functions::are_we_host() ? "Hosting" : "Not Hosting");
			auto connection_text_size(eurostile_extended->CalcTextSizeA(eurostile_extended_size, std::numeric_limits<std::float_t>::max(), 0.0f, connection_text));
			auto connection_text_color = functions::are_we_host() ? ImGui::ColorConvertFloat4ToU32({ 0.3f, 1.0f, 0.3f, 1.0f }) : ImGui::ColorConvertFloat4ToU32({ 1.0f, 0.4f, 0.4f, 1.0f });

			ImGui::GetWindowDrawList()->AddText(eurostile_extended, eurostile_extended_size,
				{ io.DisplaySize.x / 2.0f - connection_text_size.x / 2.0f + 1.0f, eurostile_extended_size - connection_text_size.y + 1.0f },
				shadow_color, connection_text);

			ImGui::GetWindowDrawList()->AddText(eurostile_extended, eurostile_extended_size,
				{ io.DisplaySize.x / 2.0f - connection_text_size.x / 2.0f, eurostile_extended_size - connection_text_size.y },
				connection_text_color, connection_text);
		}

		auto frames_per_second_text(niggerware::utils::string::va("%.0f", io.Framerate));
		auto frames_per_second_text_size(eurostile_extended->CalcTextSizeA(eurostile_extended_size, std::numeric_limits<std::float_t>::max(), 0.0f, frames_per_second_text.c_str()));
		auto frames_per_second_text_color = ImGui::ColorConvertFloat4ToU32({ 1.0f, 1.0f, 0.3f, 1.0f });

		ImGui::GetWindowDrawList()->AddText(eurostile_extended, eurostile_extended_size,
			{ io.DisplaySize.x - frames_per_second_text_size.x - frames_per_second_text_size.y + 1.0f, eurostile_extended_size - frames_per_second_text_size.y + 1.0f },
			shadow_color, frames_per_second_text.c_str());

		ImGui::GetWindowDrawList()->AddText(eurostile_extended, eurostile_extended_size,
			{ io.DisplaySize.x - frames_per_second_text_size.x - frames_per_second_text_size.y, eurostile_extended_size - frames_per_second_text_size.y },
			frames_per_second_text_color, frames_per_second_text.c_str());

		ImGui::End();

		if (show_window)
		{
			ImGui::SetNextWindowSize({ 500.0f * scaling_factor, 500.0f * scaling_factor });
			ImGui::Begin(program_name, &show_window, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoCollapse);

			if (ImGui::BeginTabBar("TabRegion"))
			{
				if (ImGui::BeginTabItem("Aimbot"))
				{
					if (ImGui::CollapsingHeader("Global Settings"))
					{
						ImGui::Combo(configs.aimbot_mode.name.c_str(), &configs.aimbot_mode.current.integer, niggerware::utils::string::concatenate(configs.aimbot_mode.items).c_str());
					}

					if (ImGui::CollapsingHeader("Basic Settings"))
					{
						ImGui::Checkbox(configs.auto_zoom.name.c_str(), &configs.auto_zoom.current.enabled);

						ImGui::SameLine(250.0f * scaling_factor);

						ImGui::Checkbox(configs.auto_fire.name.c_str(), &configs.auto_fire.current.enabled);

						ImGui::Checkbox(configs.auto_wall.name.c_str(), &configs.auto_wall.current.enabled);

						ImGui::SameLine(250.0f * scaling_factor);

						ImGui::Checkbox(configs.silent_aim.name.c_str(), &configs.silent_aim.current.enabled);
					}

					if (ImGui::CollapsingHeader("Advanced Settings"))
					{
						ImGui::Combo(configs.sort_algorithm_targets.name.c_str(), &configs.sort_algorithm_targets.current.integer, niggerware::utils::string::concatenate(configs.sort_algorithm_targets.items).c_str());

						ImGui::Combo(configs.sort_algorithm_bones.name.c_str(), &configs.sort_algorithm_bones.current.integer, niggerware::utils::string::concatenate(configs.sort_algorithm_bones.items).c_str());

						ImGui::Combo(configs.kill_sounds.name.c_str(), &configs.kill_sounds.current.integer, niggerware::utils::string::concatenate(configs.kill_sounds.items).c_str());

						ImGui::Checkbox(configs.hit_marker_sounds.name.c_str(), &configs.hit_marker_sounds.current.enabled);

						ImGui::SameLine(250.0f * scaling_factor);

						ImGui::Checkbox(configs.multi_threading.name.c_str(), &configs.multi_threading.current.enabled);
					}

					if (ImGui::CollapsingHeader("Removals"))
					{
						ImGui::Combo(configs.no_recoil.name.c_str(), &configs.no_recoil.current.integer, niggerware::utils::string::concatenate(configs.no_recoil.items).c_str());

						ImGui::Combo(configs.no_flinch.name.c_str(), &configs.no_flinch.current.integer, niggerware::utils::string::concatenate(configs.no_flinch.items).c_str());

						ImGui::Checkbox(configs.no_spread.name.c_str(), &configs.no_spread.current.enabled);

						ImGui::SameLine(250.0f * scaling_factor);

						ImGui::Checkbox(configs.no_bob.name.c_str(), &configs.no_bob.current.enabled);

						ImGui::Checkbox(configs.no_flash.name.c_str(), &configs.no_flash.current.enabled);

						ImGui::SameLine(250.0f * scaling_factor);

						ImGui::Checkbox(configs.quick_reload.name.c_str(), &configs.quick_reload.current.enabled);
					}

					if (ImGui::CollapsingHeader("Anti-Aim"))
					{
						auto combo_width = 105.0f * scaling_factor;

						ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
						ImGui::Text("Pitch:"); ImGui::SameLine(style.WindowPadding.x + combo_width + style.ItemSpacing.x); ImGui::Text("Yaw:"); ImGui::SameLine(style.WindowPadding.x + (combo_width + style.ItemSpacing.x) * 2.0f); ImGui::Text("Roll:");
						ImGui::PopStyleColor();

						ImGui::PushItemWidth(combo_width);

						ImGui::Combo("##pitchdefault", &configs.anti_aim_pitch_default.current.integer, niggerware::utils::string::concatenate(configs.anti_aim_pitch_default.items).c_str());

						ImGui::SameLine();

						ImGui::Combo("##yawdefault", &configs.anti_aim_yaw_default.current.integer, niggerware::utils::string::concatenate(configs.anti_aim_yaw_default.items).c_str());

						ImGui::SameLine();

						ImGui::Combo("##rolldefault", &configs.anti_aim_roll_default.current.integer, niggerware::utils::string::concatenate(configs.anti_aim_roll_default.items).c_str());

						ImGui::SameLine();

						ImGui::PopItemWidth();

						ImGui::Text("Default");

						ImGui::PushItemWidth(combo_width);

						ImGui::Combo("##pitchsprint", &configs.anti_aim_pitch_on_sprint.current.integer, niggerware::utils::string::concatenate(configs.anti_aim_pitch_on_sprint.items).c_str());

						ImGui::SameLine();

						ImGui::Combo("##yawsprint", &configs.anti_aim_yaw_on_sprint.current.integer, niggerware::utils::string::concatenate(configs.anti_aim_yaw_on_sprint.items).c_str());

						ImGui::SameLine();

						ImGui::Combo("##rollsprint", &configs.anti_aim_roll_on_sprint.current.integer, niggerware::utils::string::concatenate(configs.anti_aim_roll_on_sprint.items).c_str());

						ImGui::SameLine();

						ImGui::PopItemWidth();

						ImGui::Text("On Sprint");

						ImGui::PushItemWidth(combo_width);

						ImGui::Combo("##pitchmantle", &configs.anti_aim_pitch_on_mantle_hint.current.integer, niggerware::utils::string::concatenate(configs.anti_aim_pitch_on_mantle_hint.items).c_str());

						ImGui::SameLine();

						ImGui::Combo("##yawmantle", &configs.anti_aim_yaw_on_mantle_hint.current.integer, niggerware::utils::string::concatenate(configs.anti_aim_yaw_on_mantle_hint.items).c_str());

						ImGui::SameLine();

						ImGui::Combo("##rollmantle", &configs.anti_aim_roll_on_mantle_hint.current.integer, niggerware::utils::string::concatenate(configs.anti_aim_roll_on_mantle_hint.items).c_str());

						ImGui::SameLine();

						ImGui::PopItemWidth();

						ImGui::Text("On Mantle Hint");

						ImGui::PushItemWidth(combo_width);

						ImGui::Combo("##pitchtarget", &configs.anti_aim_pitch_on_target.current.integer, niggerware::utils::string::concatenate(configs.anti_aim_pitch_on_target.items).c_str());

						ImGui::SameLine();

						ImGui::Combo("##yawtarget", &configs.anti_aim_yaw_on_target.current.integer, niggerware::utils::string::concatenate(configs.anti_aim_yaw_on_target.items).c_str());

						ImGui::SameLine();

						ImGui::Combo("##rolltarget", &configs.anti_aim_roll_on_target.current.integer, niggerware::utils::string::concatenate(configs.anti_aim_roll_on_target.items).c_str());

						ImGui::SameLine();

						ImGui::PopItemWidth();

						ImGui::Text("On Target");

						if (ImGui::InputFloat(configs.anti_aim_spin_speed.name.c_str(), &configs.anti_aim_spin_speed.current.value, 1.0f, 100.0f, "%.0f degrees"))
						{
							configs.anti_aim_spin_speed.current.value = std::max(configs.anti_aim_spin_speed.current.value, configs.anti_aim_spin_speed.domain.value.min);
							configs.anti_aim_spin_speed.current.value = std::min(configs.anti_aim_spin_speed.current.value, configs.anti_aim_spin_speed.domain.value.max);
						}

						if (ImGui::InputFloat(configs.anti_aim_shield_pitch_shift.name.c_str(), &configs.anti_aim_shield_pitch_shift.current.value, 1.0f, 100.0f, "%.0f degrees"))
						{
							configs.anti_aim_shield_pitch_shift.current.value = std::max(configs.anti_aim_shield_pitch_shift.current.value, configs.anti_aim_shield_pitch_shift.domain.value.min);
							configs.anti_aim_shield_pitch_shift.current.value = std::min(configs.anti_aim_shield_pitch_shift.current.value, configs.anti_aim_shield_pitch_shift.domain.value.max);
						}

						if (ImGui::InputFloat(configs.anti_aim_shield_yaw_shift.name.c_str(), &configs.anti_aim_shield_yaw_shift.current.value, 1.0f, 100.0f, "%.0f degrees"))
						{
							configs.anti_aim_shield_yaw_shift.current.value = std::max(configs.anti_aim_shield_yaw_shift.current.value, configs.anti_aim_shield_yaw_shift.domain.value.min);
							configs.anti_aim_shield_yaw_shift.current.value = std::min(configs.anti_aim_shield_yaw_shift.current.value, configs.anti_aim_shield_yaw_shift.domain.value.max);
						}

						if (ImGui::InputFloat(configs.anti_aim_custom_pitch.name.c_str(), &configs.anti_aim_custom_pitch.current.value, 1.0f, 100.0f, "%.0f degrees"))
						{
							configs.anti_aim_custom_pitch.current.value = std::max(configs.anti_aim_custom_pitch.current.value, configs.anti_aim_custom_pitch.domain.value.min);
							configs.anti_aim_custom_pitch.current.value = std::min(configs.anti_aim_custom_pitch.current.value, configs.anti_aim_custom_pitch.domain.value.max);
						}

						if (ImGui::InputFloat(configs.anti_aim_custom_yaw.name.c_str(), &configs.anti_aim_custom_yaw.current.value, 1.0f, 100.0f, "%.0f degrees"))
						{
							configs.anti_aim_custom_yaw.current.value = std::max(configs.anti_aim_custom_yaw.current.value, configs.anti_aim_custom_yaw.domain.value.min);
							configs.anti_aim_custom_yaw.current.value = std::min(configs.anti_aim_custom_yaw.current.value, configs.anti_aim_custom_yaw.domain.value.max);
						}

						if (ImGui::InputFloat(configs.anti_aim_custom_roll.name.c_str(), &configs.anti_aim_custom_roll.current.value, 1.0f, 100.0f, "%.0f degrees"))
						{
							configs.anti_aim_custom_roll.current.value = std::max(configs.anti_aim_custom_roll.current.value, configs.anti_aim_custom_roll.domain.value.min);
							configs.anti_aim_custom_roll.current.value = std::min(configs.anti_aim_custom_roll.current.value, configs.anti_aim_custom_roll.domain.value.max);
						}

						ImGui::Checkbox(configs.anti_aim_mantle_check.name.c_str(), &configs.anti_aim_mantle_check.current.enabled);

						ImGui::SameLine(250.0f * scaling_factor);

						ImGui::Checkbox(configs.anti_aim_snap_aim.name.c_str(), &configs.anti_aim_snap_aim.current.enabled);
					}

					target_list.draw_tab_header();

					ImGui::EndTabItem();
				}

				if (ImGui::BeginTabItem("ESP"))
				{
					if (ImGui::CollapsingHeader("Global Settings"))
					{
						ImGui::Combo(configs.esp_mode.name.c_str(), &configs.esp_mode.current.integer, niggerware::utils::string::concatenate(configs.esp_mode.items).c_str());

						ImGui::Checkbox(configs.hide_from_obs.name.c_str(), &configs.hide_from_obs.current.enabled);
					}

					if (ImGui::CollapsingHeader("World Space"))
					{
						ImGui::Combo(configs.esp_boxes.name.c_str(), &configs.esp_boxes.current.integer, niggerware::utils::string::concatenate(configs.esp_boxes.items).c_str());

						ImGui::Combo(configs.esp_bones.name.c_str(), &configs.esp_bones.current.integer, niggerware::utils::string::concatenate(configs.esp_bones.items).c_str());

						ImGui::Combo(configs.esp_snap_lines.name.c_str(), &configs.esp_snap_lines.current.integer, niggerware::utils::string::concatenate(configs.esp_snap_lines.items).c_str());

						ImGui::Combo(configs.esp_entities.name.c_str(), &configs.esp_entities.current.integer, niggerware::utils::string::concatenate(configs.esp_entities.items).c_str());

						ImGui::Checkbox(configs.esp_distances.name.c_str(), &configs.esp_distances.current.enabled);

						ImGui::SameLine(250.0f * scaling_factor);

						ImGui::Checkbox(configs.esp_names.name.c_str(), &configs.esp_names.current.enabled);

						ImGui::Checkbox(configs.esp_weapons.name.c_str(), &configs.esp_weapons.current.enabled);

						ImGui::SameLine(250.0f * scaling_factor);

						ImGui::Checkbox(configs.esp_shield_bounding_box.name.c_str(), &configs.esp_shield_bounding_box.current.enabled);

						ImGui::Checkbox(configs.esp_multi_points.name.c_str(), &configs.esp_multi_points.current.enabled);

						ImGui::SameLine(250.0f * scaling_factor);

						ImGui::Checkbox(configs.esp_aim_pos.name.c_str(), &configs.esp_aim_pos.current.enabled);

						ImGui::Checkbox(configs.esp_items.name.c_str(), &configs.esp_items.current.enabled);

						ImGui::SameLine(250.0f * scaling_factor);

						ImGui::Checkbox(configs.esp_missiles.name.c_str(), &configs.esp_missiles.current.enabled);

						ImGui::Checkbox(configs.esp_turrets.name.c_str(), &configs.esp_turrets.current.enabled);

						ImGui::SameLine(250.0f * scaling_factor);

						ImGui::Checkbox(configs.esp_helicopters.name.c_str(), &configs.esp_helicopters.current.enabled);

						ImGui::Checkbox(configs.esp_planes.name.c_str(), &configs.esp_planes.current.enabled);

						ImGui::SameLine(250.0f * scaling_factor);

						ImGui::Checkbox(configs.esp_cross_hair.name.c_str(), &configs.esp_cross_hair.current.enabled);

						ImGui::Checkbox(configs.esp_bullet_tracers.name.c_str(), &configs.esp_bullet_tracers.current.enabled);

						ImGui::SameLine(250.0f * scaling_factor);

						ImGui::Checkbox(configs.esp_threat_warning.name.c_str(), &configs.esp_threat_warning.current.enabled);
					}

					if (ImGui::CollapsingHeader("Screen Space"))
					{
						ImGui::Checkbox(configs.esp_compass.name.c_str(), &configs.esp_compass.current.enabled);

						ImGui::SameLine(250.0f * scaling_factor);

						ImGui::Checkbox(configs.esp_radar.name.c_str(), &configs.esp_radar.current.enabled);
					}

					if (ImGui::CollapsingHeader("Colors"))
					{
						draw_color_picker(&configs.color_axis_visible, true);

						draw_color_picker(&configs.color_axis_visible_text, true);

						draw_color_picker(&configs.color_axis_visible_outline, true);

						draw_color_picker(&configs.color_axis_occluded, true);

						draw_color_picker(&configs.color_axis_occluded_text, true);

						draw_color_picker(&configs.color_axis_occluded_outline, true);

						draw_color_picker(&configs.color_allies_visible, true);

						draw_color_picker(&configs.color_allies_visible_text, true);

						draw_color_picker(&configs.color_allies_visible_outline, true);

						draw_color_picker(&configs.color_allies_occluded, true);

						draw_color_picker(&configs.color_allies_occluded_text, true);

						draw_color_picker(&configs.color_allies_occluded_outline, true);

						draw_color_picker(&configs.color_entities, true);

						draw_color_picker(&configs.color_entities_text, true);

						draw_color_picker(&configs.color_entities_outline, true);

						draw_color_picker(&configs.color_riot_shielders, true);

						draw_color_picker(&configs.color_riot_shielders_text, true);

						draw_color_picker(&configs.color_riot_shielders_outline, true);

						draw_color_picker(&configs.color_aimbot_target, true);

						draw_color_picker(&configs.color_aimbot_target_text, true);

						draw_color_picker(&configs.color_aimbot_target_outline, true);

						draw_color_picker(&configs.color_anti_aim_target, true);

						draw_color_picker(&configs.color_anti_aim_target_text, true);

						draw_color_picker(&configs.color_anti_aim_target_outline, true);

						draw_color_picker(&configs.color_prioritized, true);

						draw_color_picker(&configs.color_prioritized_text, true);

						draw_color_picker(&configs.color_prioritized_outline, true);

						draw_color_picker(&configs.color_shield_bounding_box, true);

						draw_color_picker(&configs.color_multi_points, true);

						draw_color_picker(&configs.color_multi_points_outline, true);

						draw_color_picker(&configs.color_aim_pos, true);

						draw_color_picker(&configs.color_aim_pos_outline, true);

						draw_color_picker(&configs.color_cross_hair, true);

						draw_color_picker(&configs.color_tracer_line, true);

						draw_color_picker(&configs.color_tracer_hit, true);

						draw_color_picker(&configs.color_tracer_hit_outline, true);

						draw_color_picker(&configs.color_threat_warning, true);
					}

					ImGui::EndTabItem();
				}

				if (ImGui::BeginTabItem("Chams"))
				{
					if (ImGui::CollapsingHeader("Global Settings"))
					{
						ImGui::Combo(configs.chams_mode.name.c_str(), &configs.chams_mode.current.integer, niggerware::utils::string::concatenate(configs.chams_mode.items).c_str());

						ImGui::Combo(configs.chams_wire_frame.name.c_str(), &configs.chams_wire_frame.current.integer, niggerware::utils::string::concatenate(configs.chams_wire_frame.items).c_str());
					}

					if (ImGui::CollapsingHeader("Basic Settings"))
					{
						ImGui::Checkbox(configs.chams_wall_hack.name.c_str(), &configs.chams_wall_hack.current.enabled);

						ImGui::SameLine(250.0f * scaling_factor);

						ImGui::Checkbox(configs.chams_view_model.name.c_str(), &configs.chams_view_model.current.enabled);

						ImGui::Checkbox(configs.chams_weapons.name.c_str(), &configs.chams_weapons.current.enabled);

						ImGui::SameLine(250.0f * scaling_factor);

						ImGui::Checkbox(configs.chams_sky.name.c_str(), &configs.chams_sky.current.enabled);

						ImGui::Checkbox(configs.chams_glass.name.c_str(), &configs.chams_glass.current.enabled);

						ImGui::SameLine(250.0f * scaling_factor);

						ImGui::Checkbox(configs.chams_no_smoke.name.c_str(), &configs.chams_no_smoke.current.enabled);
					}

					if (ImGui::CollapsingHeader("Colors"))
					{
						draw_color_picker(&configs.chams_axis_visible, false);

						draw_color_picker(&configs.chams_axis_occluded, false);

						draw_color_picker(&configs.chams_allies_visible, false);

						draw_color_picker(&configs.chams_allies_occluded, false);

						draw_color_picker(&configs.chams_view_model_visible, false);

						draw_color_picker(&configs.chams_view_model_occluded, false);

						draw_color_picker(&configs.chams_weapons_visible, false);

						draw_color_picker(&configs.chams_weapons_occluded, false);

						draw_color_picker(&configs.chams_sky_visible, false);
					}

					ImGui::EndTabItem();
				}

				if (ImGui::BeginTabItem("Misc."))
				{

					if (ImGui::CollapsingHeader("Basic Settings"))
					{
						ImGui::Checkbox(configs.apply_prediction.name.c_str(), &configs.apply_prediction.current.enabled);

						ImGui::SameLine(250.0f * scaling_factor);

						ImGui::Checkbox(configs.lagometer.name.c_str(), &configs.lagometer.current.enabled);

						ImGui::Checkbox(configs.full_auto_all_weapons.name.c_str(), &configs.full_auto_all_weapons.current.enabled);

						ImGui::SameLine(250.0f * scaling_factor);

						ImGui::Checkbox(configs.freeze_server.name.c_str(), &configs.freeze_server.current.enabled);

					}

					if (ImGui::CollapsingHeader("Advanced Settings"))
					{
						ImGui::Checkbox(configs.third_person.name.c_str(), &configs.third_person.current.enabled);

						ImGui::SameLine(250.0f * scaling_factor);

						ImGui::Checkbox(configs.team_killer.name.c_str(), &configs.team_killer.current.enabled);

						ImGui::Checkbox(configs.bunny_hop.name.c_str(), &configs.bunny_hop.current.enabled);

						ImGui::SameLine(250.0f * scaling_factor);

						ImGui::Checkbox(configs.debug_mode.name.c_str(), &configs.debug_mode.current.enabled);

					}

					if (ImGui::CollapsingHeader("Aimbot Tweaks"))
					{
						ImGui::Combo(configs.aim_bone.name.c_str(), &configs.aim_bone.current.integer, niggerware::utils::string::concatenate(configs.aim_bone.items).c_str());

						if (ImGui::InputFloat(configs.aim_angle.name.c_str(), &configs.aim_angle.current.value, 1.0f, 100.0f, "%.0f degrees"))
						{
							configs.aim_angle.current.value = std::max(configs.aim_angle.current.value, configs.aim_angle.domain.value.min);
							configs.aim_angle.current.value = std::min(configs.aim_angle.current.value, configs.aim_angle.domain.value.max);
						}

						if (ImGui::InputFloat(configs.aim_power.name.c_str(), &configs.aim_power.current.value, 1.0f, 100.0f, "%.0f percent"))
						{
							configs.aim_power.current.value = std::max(configs.aim_power.current.value, configs.aim_power.domain.value.min);
							configs.aim_power.current.value = std::min(configs.aim_power.current.value, configs.aim_power.domain.value.max);
						}

						if (ImGui::InputFloat(configs.min_damage.name.c_str(), &configs.min_damage.current.value, 1.0f, 100.0f, "%.0f hp"))
						{
							configs.min_damage.current.value = std::max(configs.min_damage.current.value, configs.min_damage.domain.value.min);
							configs.min_damage.current.value = std::min(configs.min_damage.current.value, configs.min_damage.domain.value.max);
						}

						if (ImGui::InputFloat(configs.fire_rate_limiter.name.c_str(), &configs.fire_rate_limiter.current.value, 1.0f, 100.0f, "%.0f ms"))
						{
							configs.fire_rate_limiter.current.value = std::max(configs.fire_rate_limiter.current.value, configs.fire_rate_limiter.domain.value.min);
							configs.fire_rate_limiter.current.value = std::min(configs.fire_rate_limiter.current.value, configs.fire_rate_limiter.domain.value.max);
						}

						if (ImGui::InputFloat(configs.auto_aim_time.name.c_str(), &configs.auto_aim_time.current.value, 1.0f, 100.0f, "%.0f ms"))
						{
							configs.auto_aim_time.current.value = std::max(configs.auto_aim_time.current.value, configs.auto_aim_time.domain.value.min);
							configs.auto_aim_time.current.value = std::min(configs.auto_aim_time.current.value, configs.auto_aim_time.domain.value.max);
						}

						if (ImGui::InputFloat(configs.auto_aim_delay.name.c_str(), &configs.auto_aim_delay.current.value, 1.0f, 100.0f, "%.0f ms"))
						{
							configs.auto_aim_delay.current.value = std::max(configs.auto_aim_delay.current.value, configs.auto_aim_delay.domain.value.min);
							configs.auto_aim_delay.current.value = std::min(configs.auto_aim_delay.current.value, configs.auto_aim_delay.domain.value.max);
						}

						if (ImGui::InputFloat(configs.auto_zoom_delay.name.c_str(), &configs.auto_zoom_delay.current.value, 1.0f, 100.0f, "%.0f ms"))
						{
							configs.auto_zoom_delay.current.value = std::max(configs.auto_zoom_delay.current.value, configs.auto_zoom_delay.domain.value.min);
							configs.auto_zoom_delay.current.value = std::min(configs.auto_zoom_delay.current.value, configs.auto_zoom_delay.domain.value.max);
						}

						if (ImGui::InputFloat(configs.auto_fire_delay.name.c_str(), &configs.auto_fire_delay.current.value, 1.0f, 100.0f, "%.0f ms"))
						{
							configs.auto_fire_delay.current.value = std::max(configs.auto_fire_delay.current.value, configs.auto_fire_delay.domain.value.min);
							configs.auto_fire_delay.current.value = std::min(configs.auto_fire_delay.current.value, configs.auto_fire_delay.domain.value.max);
						}

						if (ImGui::InputFloat(configs.fake_lag.name.c_str(), &configs.fake_lag.current.value, 1.0f, 100.0f, "%.0f ms"))
						{
							configs.fake_lag.current.value = std::max(configs.fake_lag.current.value, configs.fake_lag.domain.value.min);
							configs.fake_lag.current.value = std::min(configs.fake_lag.current.value, configs.fake_lag.domain.value.max);
						}

						if (ImGui::InputFloat(configs.multipoint_divisor.name.c_str(), &configs.multipoint_divisor.current.value, 1.0f, 10.0f, "%.1f"))
						{
							configs.multipoint_divisor.current.value = std::max(configs.multipoint_divisor.current.value, configs.multipoint_divisor.domain.value.min);
							configs.multipoint_divisor.current.value = std::min(configs.multipoint_divisor.current.value, configs.multipoint_divisor.domain.value.max);
						}

						if (ImGui::InputFloat(configs.multipoint_radius.name.c_str(), &configs.multipoint_radius.current.value, 0.1f, 1.0f, "%.1f"))
						{
							configs.multipoint_radius.current.value = std::max(configs.multipoint_radius.current.value, configs.multipoint_radius.domain.value.min);
							configs.multipoint_radius.current.value = std::min(configs.multipoint_radius.current.value, configs.multipoint_radius.domain.value.max);
						}

						ImGui::Hotkey(configs.third_person_hotkey.name.c_str(), &configs.third_person_hotkey.current.integer);

						ImGui::Hotkey(configs.air_stuck_hotkey.name.c_str(), &configs.air_stuck_hotkey.current.integer);
					}

					if (ImGui::CollapsingHeader("Troll Toolkit"))
					{
						ImGui::Checkbox(configs.kill_spam.name.c_str(), &configs.kill_spam.current.enabled);

						ImGui::SameLine(250.0f * scaling_factor);

						ImGui::Checkbox(configs.kill_spam_message_from_victim.name.c_str(), &configs.kill_spam_message_from_victim.current.enabled);

						ImGui::Checkbox(configs.mock_chat.name.c_str(), &configs.mock_chat.current.enabled);

						ImGui::SameLine(250.0f * scaling_factor);

						ImGui::Checkbox(configs.name_stealer.name.c_str(), &configs.name_stealer.current.enabled);

						if (ImGui::InputText(configs.kill_spam_message.name.c_str(), text_buffers.kill_spam_message, sizeof(text_buffers.kill_spam_message)))
						{
							configs.kill_spam_message.current.string = text_buffers.kill_spam_message;
						}

						if (ImGui::InputText(configs.mock_chat_message.name.c_str(), text_buffers.mock_chat_message, sizeof(text_buffers.mock_chat_message)))
						{
							configs.mock_chat_message.current.string = text_buffers.mock_chat_message;
						}

						ImGui::Hotkey(configs.end_round_hotkey.name.c_str(), &configs.end_round_hotkey.current.integer);

						ImGui::Hotkey(configs.voice_chat_hotkey.name.c_str(), &configs.voice_chat_hotkey.current.integer);
					}

					if (ImGui::CollapsingHeader("Dvars"))
					{
						if (ImGui::InputFloat(configs.field_of_view.name.c_str(), &configs.field_of_view.current.value, 1.0f, 100.0f, "%.0f fov"))
						{
							configs.field_of_view.current.value = std::max(configs.field_of_view.current.value, configs.field_of_view.domain.value.min);
							configs.field_of_view.current.value = std::min(configs.field_of_view.current.value, configs.field_of_view.domain.value.max);
						}

						if (ImGui::InputFloat(configs.third_person_range.name.c_str(), &configs.third_person_range.current.value, 1.0f, 100.0f, "%.0f fov"))
						{
							configs.third_person_range.current.value = std::max(configs.third_person_range.current.value, configs.third_person_range.domain.value.min);
							configs.third_person_range.current.value = std::min(configs.third_person_range.current.value, configs.third_person_range.domain.value.max);
						}

						if (ImGui::InputFloat(configs.frames_per_second.name.c_str(), &configs.frames_per_second.current.value, 1.0f, 100.0f, "%.0f fps"))
						{
							configs.frames_per_second.current.value = std::max(configs.frames_per_second.current.value, configs.frames_per_second.domain.value.min);
							configs.frames_per_second.current.value = std::min(configs.frames_per_second.current.value, configs.frames_per_second.domain.value.max);
						}
					}

					if (ImGui::CollapsingHeader("Functions"))
					{
						ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
						ImGui::Text(configs.change_name.name.c_str());
						ImGui::PopStyleColor();

						ImGui::InputText("##name", text_buffers.change_name, sizeof(text_buffers.change_name));
						ImGui::SameLine();

						if (ImGui::Button("Execute##1"))
						{
							hooks.set_user_name(functions::parse_place_holders(text_buffers.change_name));
						}

						ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
						ImGui::Text(configs.spoof_steam_id.name.c_str());
						ImGui::PopStyleColor();

						ImGui::InputText("##xuid", text_buffers.spoof_steam_id, sizeof(text_buffers.spoof_steam_id), ImGuiInputTextFlags_CharsUnsigned | ImGuiInputTextFlags_CharsNoBlank);
						ImGui::SameLine();

						if (ImGui::Button("Execute##2"))
						{
							configs.spoof_steam_id.current.string = text_buffers.spoof_steam_id;
						}

						ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
						ImGui::Text(configs.spoof_ip_address.name.c_str());
						ImGui::PopStyleColor();

						ImGui::InputText("##ip", text_buffers.spoof_ip_address, sizeof(text_buffers.spoof_ip_address), ImGuiInputTextFlags_CharsIPAddress | ImGuiInputTextFlags_CharsNoBlank);
						ImGui::SameLine();
						if (ImGui::Button("Execute##3"))
						{
							niggerware::utils::misc::ipv4_c ip_address(text_buffers.spoof_ip_address);

							if (ip_address.is_valid())
							{
								configs.spoof_ip_address.current.string = ip_address.to_string();
							}

							else
							{
								configs.spoof_ip_address.current.string.clear();
							}

							functions::Xenon_GetXNAddr();
						}

						if (ImGui::Button("Crash All", { 80.0f * scaling_factor, 0.0f }))
						{
							if (auto local_client_num{ exploits.get_our_client_num() }; local_client_num > -1)
							{
								for (auto i{ 0 }; i < max_clients; i++)
								{
									if (i == local_client_num)
										continue;

									if (!functions::is_client_valid(i))
										continue;

									exploits.send_all_crashes(i, 0ms);
								}
							}
						} ImGui::SameLine();

						if (ImGui::Button("Migrate All", { 80.0f * scaling_factor, 0.0f }))
						{
							if (auto local_client_num{ exploits.get_our_client_num() }; local_client_num > -1)
							{
								for (auto i{ 0 }; i < max_clients; i++)
								{
									if (i == local_client_num)
										continue;

									if (!functions::is_client_valid(i))
										continue;

									exploits.send_migration_screen(i, 0ms);
								}
							}
						} ImGui::SameLine();

						if (ImGui::Button("Immobilize All", { 80.0f * scaling_factor, 0.0f }))
						{
							if (auto local_client_num{ exploits.get_our_client_num() }; local_client_num > -1)
							{
								for (auto i{ 0 }; i < max_clients; i++)
								{
									if (i == local_client_num)
										continue;

									if (!functions::is_client_valid(i))
										continue;

									exploits.send_immobilization_screen(i, 0ms);
								}
							}
						} ImGui::SameLine();

						if (ImGui::Button("Kick All", { 80.0f * scaling_factor, 0.0f }))
						{
							if (auto local_client_num{ exploits.get_our_client_num() }; local_client_num > -1)
							{
								for (auto i{ 0 }; i < max_clients; i++)
								{
									if (i == local_client_num)
										continue;

									if (!functions::is_client_valid(i))
										continue;

									exploits.send_error_message(i, "EXE_PLAYERKICKED");
								}
							}
						}

						if (ImGui::Button("Crash Host", { 80.0f * scaling_factor, 0.0f }))
						{
							exploits.send_all_crashes(functions::get_host_num(), 0ms);
						} ImGui::SameLine();

						if (ImGui::Button("Crash Game", { 80.0f * scaling_factor, 0.0f }))
						{
							exploits.crash_all_clients();
						} ImGui::SameLine();

						if (ImGui::Button("End Round", { 80.0f * scaling_factor, 0.0f }))
						{
							functions::end_round();
						} ImGui::SameLine();

						if (ImGui::Button("Disconnect", { 80.0f * scaling_factor, 0.0f }))
						{
							functions::disconnect();
						}
					}

					ImGui::EndTabItem();
				}

				if (ImGui::BeginTabItem("Host"))
				{
					if (ImGui::CollapsingHeader("Protections"))
					{
						ImGui::Checkbox(configs.anti_leave.name.c_str(), &configs.anti_leave.current.enabled);

						ImGui::SameLine(125.0f * scaling_factor);

						ImGui::Checkbox(configs.anti_exploit.name.c_str(), &configs.anti_exploit.current.enabled);

						ImGui::SameLine(250.0f * scaling_factor);

						ImGui::Checkbox(configs.anti_exploit_message_from_victim.name.c_str(), &configs.anti_exploit_message_from_victim.current.enabled);

						if (ImGui::InputText(configs.anti_exploit_message.name.c_str(), text_buffers.anti_exploit_message, sizeof(text_buffers.anti_exploit_message)))
						{
							configs.anti_exploit_message.current.string = text_buffers.anti_exploit_message;
						}

						ImGui::Combo(configs.prefer_host_mode.name.c_str(), &configs.prefer_host_mode.current.integer, niggerware::utils::string::concatenate(configs.prefer_host_mode.items).c_str());

						ImGui::Hotkey(configs.force_host_hotkey.name.c_str(), &configs.force_host_hotkey.current.integer);
					}

					if (ImGui::CollapsingHeader("Troll Toolkit"))
					{
						ImGui::Checkbox(configs.auto_tea_bag.name.c_str(), &configs.auto_tea_bag.current.enabled);

						ImGui::SameLine(250.0f * scaling_factor);

						ImGui::Checkbox(configs.auto_tea_bag_message_from_victim.name.c_str(), &configs.auto_tea_bag_message_from_victim.current.enabled);

						if (ImGui::InputText(configs.auto_tea_bag_message.name.c_str(), text_buffers.auto_tea_bag_message, sizeof(text_buffers.auto_tea_bag_message)))
						{
							configs.auto_tea_bag_message.current.string = text_buffers.auto_tea_bag_message;
						}

						ImGui::Combo(configs.forge_mode.name.c_str(), &configs.forge_mode.current.integer, niggerware::utils::string::concatenate(configs.forge_mode.items).c_str());

						ImGui::Combo(configs.teleport_mode.name.c_str(), &configs.teleport_mode.current.integer, niggerware::utils::string::concatenate(configs.teleport_mode.items).c_str());

						ImGui::Combo(configs.mass_kill_mode.name.c_str(), &configs.mass_kill_mode.current.integer, niggerware::utils::string::concatenate(configs.mass_kill_mode.items).c_str());
					}

					if (ImGui::CollapsingHeader("Player Mods"))
					{
						ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
						ImGui::Text(configs.walk_speed.name.c_str());
						ImGui::PopStyleColor();

						if (ImGui::InputInt("##walkspeed", &configs.walk_speed.current.integer))
						{
							configs.walk_speed.current.integer = std::max(configs.walk_speed.current.integer, configs.walk_speed.domain.integer.min);
							configs.walk_speed.current.integer = std::min(configs.walk_speed.current.integer, configs.walk_speed.domain.integer.max);
						} ImGui::SameLine();
						if (ImGui::Button("Execute##1"))
						{
							if (!functions::are_we_host())
							{
								exploits.set_walk_speed(configs.walk_speed.current.integer);
							}
							niggerware::utils::memory::write_protected(offsets::walk_speed, configs.walk_speed.current.integer * 190);
						}

						ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
						ImGui::Text(configs.jump_height.name.c_str());
						ImGui::PopStyleColor();

						if (ImGui::InputFloat("##jumpheight", &configs.jump_height.current.value, 1.0f, 100.0f, "%.0f"))
						{
							configs.jump_height.current.value = std::max(configs.jump_height.current.value, configs.jump_height.domain.value.min);
							configs.jump_height.current.value = std::min(configs.jump_height.current.value, configs.jump_height.domain.value.max);
						} ImGui::SameLine();
						if (ImGui::Button("Execute##2"))
						{
							if (!functions::are_we_host())
							{
								exploits.set_jump_height(configs.jump_height.current.value);
							}
							niggerware::utils::memory::write_protected(offsets::jump_height, configs.jump_height.current.value);
							niggerware::utils::memory::write_protected(offsets::jump_ladder_push_vel, 1024.0f);
						}

						ImGui::Checkbox(configs.host_auto_wall.name.c_str(), &configs.host_auto_wall.current.enabled);

						ImGui::SameLine(125.0f * scaling_factor);

						ImGui::Checkbox(configs.rapid_fire.name.c_str(), &configs.rapid_fire.current.enabled);

						ImGui::SameLine(250.0f * scaling_factor);

						ImGui::Checkbox(configs.no_reload.name.c_str(), &configs.no_reload.current.enabled);
					}

					if (ImGui::CollapsingHeader("Lobby Settings"))
					{
						ImGui::Combo(configs.map_name.name.c_str(), &configs.map_name.current.integer, niggerware::utils::string::concatenate(configs.map_name.items).c_str());

						ImGui::Combo(configs.game_type.name.c_str(), &configs.game_type.current.integer, niggerware::utils::string::concatenate(configs.game_type.items).c_str());

						if (ImGui::InputInt(configs.max_players.name.c_str(), &configs.max_players.current.integer))
						{
							configs.max_players.current.integer = std::max(configs.max_players.current.integer, configs.max_players.domain.integer.min);
							configs.max_players.current.integer = std::min(configs.max_players.current.integer, configs.max_players.domain.integer.max);
						}

						ImGui::Checkbox(configs.hard_core.name.c_str(), &configs.hard_core.current.enabled);

						ImGui::SameLine(250.0f * scaling_factor);

						ImGui::Checkbox(configs.allow_killcam.name.c_str(), &configs.allow_killcam.current.enabled);
					}

					if (ImGui::CollapsingHeader("Functions"))
					{
						ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
						ImGui::Text(configs.spawn_bots.name.c_str());
						ImGui::PopStyleColor();

						if (ImGui::InputInt("##bots", &configs.spawn_bots.current.integer))
						{
							configs.spawn_bots.current.integer = std::max(configs.spawn_bots.current.integer, configs.spawn_bots.domain.integer.min);
							configs.spawn_bots.current.integer = std::min(configs.spawn_bots.current.integer, configs.spawn_bots.domain.integer.max);
						} ImGui::SameLine();
						if (ImGui::Button("Execute##3"))
						{
							if (functions::CL_IsLocalClientInGame())
							{
								if (functions::are_we_host())
								{
									host.spawn_bots(configs.spawn_bots.current.integer);
								}

								else
								{
									exploits.send_out_of_band(functions::get_host_num(), niggerware::utils::string::va("spawnbots %i", configs.spawn_bots.current.integer));
								}

							}
						}

						if (ImGui::Button("Apply Settings", { 80.0f * scaling_factor, 0.0f }))
						{
							if (functions::are_we_host())
							{
								host.apply_lobby_settings();
							}

							else
							{
								exploits.apply_lobby_settings();
							}
						} ImGui::SameLine();

						if (ImGui::Button("Load Map", { 80.0f * scaling_factor, 0.0f }))
						{
							if (functions::are_we_host())
							{
								host.load_map();
							}

							else
							{
								exploits.load_map();
							}
						} ImGui::SameLine();

						if (ImGui::Button("Migrate Host", { 80.0f * scaling_factor, 0.0f }))
						{
							if (functions::CL_IsLocalClientInGame())
							{
								if (functions::are_we_host())
								{
									functions::SV_MigrationStart();
								}

								else
								{
									exploits.migrate_host();
								}
							}
						} ImGui::SameLine();

						if (ImGui::Button("Fast Restart", { 80.0f * scaling_factor, 0.0f }))
						{
							if (functions::CL_IsLocalClientInGame())
							{
								if (functions::are_we_host())
								{
									functions::Cbuf_AddCall(functions::SV_FastRestart);
								}

								else
								{
									exploits.fast_restart();
								}
							}
						}

						if (ImGui::Button("Unlimited Game", { 80.0f * scaling_factor, 0.0f }))
						{
							if (functions::CL_IsLocalClientInGame())
							{
								if (functions::are_we_host())
								{
									functions::SV_GameSendServerCommand(-1, structures::sv_cmd_reliable, niggerware::utils::string::va("s scr_%s_scorelimit 0 scr_%s_timelimit 0", structures::get_cgs()->gameType, structures::get_cgs()->gameType));
								}

								else
								{
									exploits.unlimited_game();
								}
							}
						} ImGui::SameLine();

						if (ImGui::Button("Hear Everyone", { 80.0f * scaling_factor, 0.0f }))
						{
							if (functions::CL_IsLocalClientInGame())
							{
								if (functions::are_we_host())
								{
									functions::SV_GameSendServerCommand(-1, structures::sv_cmd_reliable, "s cg_everyoneHearsEveryone 1");
								}

								else
								{
									exploits.everyone_hears_everyone();
								}
							}
						} ImGui::SameLine();

						if (ImGui::Button("Teleport All", { 80.0f * scaling_factor, 0.0f }))
						{
							if (functions::CL_IsLocalClientInGame())
							{
								if (auto local_client_num{ structures::get_cg()->predictedPlayerState.clientNum }; local_client_num > -1)
								{
									for (auto i{ 0 }; i < max_clients; i++)
									{
										if (i == local_client_num)
											continue;

										if (!functions::is_client_valid(i))
											continue;

										if (functions::are_we_host())
											host.teleport_player(i, structures::get_centity(local_client_num)->pose.origin);
										else
											exploits.teleport_player(i, structures::get_centity(local_client_num)->pose.origin);
									}
								}
							}
						} ImGui::SameLine();

						if (ImGui::Button("Launch All", { 80.0f * scaling_factor, 0.0f }))
						{
							if (functions::CL_IsLocalClientInGame())
							{
								if (auto local_client_num{ structures::get_cg()->predictedPlayerState.clientNum }; local_client_num > -1)
								{
									for (auto i{ 0 }; i < max_clients; i++)
									{
										if (i == local_client_num)
											continue;

										if (!functions::is_client_valid(i))
											continue;

										if (functions::are_we_host())
											host.launch_player(i, { 0.0f, 0.0f, 10000.0f });
										else
											exploits.launch_player(i, { 0.0f, 0.0f, 10000.0f });
									}
								}
							}
						}
					}

					ImGui::EndTabItem();
				}

				if (ImGui::BeginTabItem("Tools"))
				{
					if (ImGui::CollapsingHeader("Stats"))
					{
						ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
						ImGui::Text(configs.stat_rank.name.c_str());
						ImGui::PopStyleColor();

						if (ImGui::InputInt("##rank", &configs.stat_rank.current.integer))
						{
							configs.stat_rank.current.integer = std::max(configs.stat_rank.current.integer, configs.stat_rank.domain.integer.min);
							configs.stat_rank.current.integer = std::min(configs.stat_rank.current.integer, configs.stat_rank.domain.integer.max);
						} ImGui::SameLine();
						if (ImGui::Button("Execute##1"))
						{
							stats.set_rank(configs.stat_rank.current.integer);
						}

						ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
						ImGui::Text(configs.stat_prestige.name.c_str());
						ImGui::PopStyleColor();

						if (ImGui::InputInt("##prestige", &configs.stat_prestige.current.integer))
						{
							configs.stat_prestige.current.integer = std::max(configs.stat_prestige.current.integer, configs.stat_prestige.domain.integer.min);
							configs.stat_prestige.current.integer = std::min(configs.stat_prestige.current.integer, configs.stat_prestige.domain.integer.max);
						} ImGui::SameLine();
						if (ImGui::Button("Execute##2"))
						{
							stats.set_prestige(configs.stat_prestige.current.integer);
						}

						if (ImGui::Button("Unlock All", { 165.0f * scaling_factor, 0.0f }))
						{
							stats.unlock_all();
						} ImGui::SameLine();

						if (ImGui::Button("Reset Stats", { 165.0f * scaling_factor, 0.0f }))
						{
							stats.reset();
						}
					}

					if (ImGui::CollapsingHeader("Toggles"))
					{
						ImGui::Hotkey(configs.toggle_god_mode.name.c_str(), &configs.toggle_god_mode.current.integer);

						ImGui::Hotkey(configs.toggle_no_clip.name.c_str(), &configs.toggle_no_clip.current.integer);

						ImGui::Hotkey(configs.toggle_ufo_mode.name.c_str(), &configs.toggle_ufo_mode.current.integer);

						ImGui::Hotkey(configs.toggle_freeze.name.c_str(), &configs.toggle_freeze.current.integer);

						ImGui::Hotkey(configs.toggle_infinite_ammo.name.c_str(), &configs.toggle_infinite_ammo.current.integer);

						ImGui::Hotkey(configs.toggle_invisibility.name.c_str(), &configs.toggle_invisibility.current.integer);

						ImGui::Hotkey(configs.toggle_super_speed.name.c_str(), &configs.toggle_super_speed.current.integer);

						ImGui::Hotkey(configs.toggle_akimbo_weapons.name.c_str(), &configs.toggle_akimbo_weapons.current.integer);
					}

					if (ImGui::CollapsingHeader("Command Input"))
					{
						ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
						ImGui::Text(configs.cbuf_add_text.name.c_str());
						ImGui::PopStyleColor();

						if (ImGui::InputText("##cbufcmd", text_buffers.cbuf_add_text, sizeof(text_buffers.cbuf_add_text)))
						{
							configs.cbuf_add_text.current.string = text_buffers.cbuf_add_text;
						} ImGui::SameLine();
						if (ImGui::Button("Execute##3"))
						{
							functions::Cbuf_AddText(functions::parse_place_holders(configs.cbuf_add_text.current.string));
						}

						ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
						ImGui::Text(configs.cl_add_reliable_command.name.c_str());
						ImGui::PopStyleColor();

						if (ImGui::InputText("##reliablecmd", text_buffers.cl_add_reliable_command, sizeof(text_buffers.cl_add_reliable_command)))
						{
							configs.cl_add_reliable_command.current.string = text_buffers.cl_add_reliable_command;
						} ImGui::SameLine();
						if (ImGui::Button("Execute##4"))
						{
							functions::CL_AddReliableCommand(functions::parse_place_holders(configs.cl_add_reliable_command.current.string));
						}

						ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
						ImGui::Text(configs.sv_game_send_server_command.name.c_str());
						ImGui::PopStyleColor();

						if (ImGui::InputText("##svcmd", text_buffers.sv_game_send_server_command, sizeof(text_buffers.sv_game_send_server_command)))
						{
							configs.sv_game_send_server_command.current.string = text_buffers.sv_game_send_server_command;
						} ImGui::SameLine();

						if (ImGui::Button("Execute##5"))
						{
							if (functions::CL_IsLocalClientInGame())
							{
								if (functions::are_we_host())
								{
									functions::SV_GameSendServerCommand(-1, structures::sv_cmd_reliable, functions::parse_place_holders(configs.sv_game_send_server_command.current.string));
								}

								else
								{
									exploits.send_server_command(-1, functions::parse_place_holders(configs.sv_game_send_server_command.current.string));
								}
							}
						}
					}

					materials.draw_tab_header();

					ImGui::EndTabItem();
				}


				if (ImGui::BeginTabItem("Players"))
				{
					ImGui::Columns(3, "PlayerList");
					ImGui::Separator();

					ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);

					ImGui::Text("Name:"); ImGui::NextColumn();
					ImGui::Text("IP Address:"); ImGui::NextColumn();
					ImGui::Text("Steam ID:"); ImGui::NextColumn();

					ImGui::PopStyleColor();

					auto local_client_num = exploits.get_our_client_num();

					for (auto i{ 0 }; i < max_clients; i++)
					{
						auto item_id = niggerware::utils::string::va("player##%i", i);

						if (functions::is_client_valid(i))
						{
							auto xuid = functions::get_client_xuid(i);
							auto name = functions::get_client_name(i);
							auto netadr = functions::get_client_adr(i);
							auto ip_address = functions::get_client_ip_address(i);

							ImGui::Separator();
							ImGui::PushID(item_id.c_str());

							if (functions::CL_IsLocalClientInGame())
							{
								ImGui::PushStyleColor(ImGuiCol_Text, functions::get_player_list_color(i));
								ImGui::Selectable(name.c_str(), &target_list.priorities[i].is_prioritized, ImGuiSelectableFlags_SpanAllColumns);
								ImGui::PopStyleColor();
							}
							else
							{
								ImGui::Selectable(name.c_str(), &target_list.priorities[i].is_prioritized, ImGuiSelectableFlags_SpanAllColumns);
							}

							if (steam.friends)
							{
								auto steam_name = steam.friends->GetFriendPersonaName(xuid);

								if (steam_name && steam_name[0] && niggerware::utils::string::is_not_equal(steam_name, name) && niggerware::utils::string::is_not_equal(steam_name, "[unknown]"))
								{
									ImGui::SameLine();
									ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
									ImGui::Selectable(niggerware::utils::string::va("(%s)", steam_name).c_str(), &target_list.priorities[i].is_prioritized, ImGuiSelectableFlags_SpanAllColumns);
									ImGui::PopStyleColor();
								}
							}

							if (functions::SV_IsTestClient(i))
							{
								ImGui::SameLine();
								ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
								ImGui::Selectable("[Bot]", &target_list.priorities[i].is_prioritized, ImGuiSelectableFlags_SpanAllColumns);
								ImGui::PopStyleColor();
							}

							if (local_client_num == i)
							{
								ImGui::SameLine();
								ImGui::PushStyleColor(ImGuiCol_Text, { 0.3f, 1.0f, 0.3f, 1.0f });
								ImGui::Selectable("[You]", &target_list.priorities[i].is_prioritized, ImGuiSelectableFlags_SpanAllColumns);
								ImGui::PopStyleColor();
							}

							if (functions::is_client_host(i))
							{
								ImGui::SameLine();
								ImGui::PushStyleColor(ImGuiCol_Text, { 0.3f, 1.0f, 1.0f, 1.0f });
								ImGui::Selectable("[Host]", &target_list.priorities[i].is_prioritized, ImGuiSelectableFlags_SpanAllColumns);
								ImGui::PopStyleColor();
							}

							if (exploits.backdoor_info.client_num == i)
							{
								ImGui::SameLine();
								ImGui::PushStyleColor(ImGuiCol_Text, { 0.3f, 1.0f, 0.3f, 1.0f });
								ImGui::Selectable("[Backdoor]", &target_list.priorities[i].is_prioritized, ImGuiSelectableFlags_SpanAllColumns);
								ImGui::PopStyleColor();
							}

							if (steam.friends)
							{
								if (steam.friends->GetFriendRelationship(xuid) == k_EFriendRelationshipFriend)
								{
									ImGui::SameLine();
									ImGui::PushStyleColor(ImGuiCol_Text, { 1.0f, 0.3f, 1.0f, 1.0f });
									ImGui::Selectable("[Friend]", &target_list.priorities[i].is_prioritized, ImGuiSelectableFlags_SpanAllColumns);
									ImGui::PopStyleColor();
								}
							}

							if (exploits.vulnerable_clients[i].is_vulnerable)
							{
								ImGui::SameLine();
								ImGui::PushStyleColor(ImGuiCol_Text, { 1.0f, 0.4f, 0.4f, 1.0f });
								ImGui::Selectable("[Vulnerable]", &target_list.priorities[i].is_prioritized, ImGuiSelectableFlags_SpanAllColumns);
								ImGui::PopStyleColor();
							}

							if (auto entry{ shit_list.get_if_present(xuid) }; entry != shit_list.entries.end())
							{
								ImGui::SameLine();
								ImGui::PushStyleColor(ImGuiCol_Text, { 1.0f, 0.4f, 0.4f, 1.0f });
								ImGui::Selectable("[Shitlist]", &target_list.priorities[i].is_prioritized, ImGuiSelectableFlags_SpanAllColumns);
								ImGui::PopStyleColor();

								if (entry->flags & shit_list_c::action_flag_crash)
								{
									ImGui::SameLine();
									ImGui::PushStyleColor(ImGuiCol_Text, { 1.0f, 1.0f, 0.3f, 1.0f });
									ImGui::Selectable("[Crash]", &target_list.priorities[i].is_prioritized, ImGuiSelectableFlags_SpanAllColumns);
									ImGui::PopStyleColor();
								}

								if (entry->flags & shit_list_c::action_flag_migrate)
								{
									ImGui::SameLine();
									ImGui::PushStyleColor(ImGuiCol_Text, { 1.0f, 1.0f, 0.3f, 1.0f });
									ImGui::Selectable("[Migrate]", &target_list.priorities[i].is_prioritized, ImGuiSelectableFlags_SpanAllColumns);
									ImGui::PopStyleColor();
								}

								if (entry->flags & shit_list_c::action_flag_immobilize)
								{
									ImGui::SameLine();
									ImGui::PushStyleColor(ImGuiCol_Text, { 1.0f, 1.0f, 0.3f, 1.0f });
									ImGui::Selectable("[Immobilize]", &target_list.priorities[i].is_prioritized, ImGuiSelectableFlags_SpanAllColumns);
									ImGui::PopStyleColor();
								}

								if (entry->flags & shit_list_c::action_flag_kick)
								{
									ImGui::SameLine();
									ImGui::PushStyleColor(ImGuiCol_Text, { 1.0f, 1.0f, 0.3f, 1.0f });
									ImGui::Selectable("[Kick]", &target_list.priorities[i].is_prioritized, ImGuiSelectableFlags_SpanAllColumns);
									ImGui::PopStyleColor();
								}

								if (entry->flags & shit_list_c::action_flag_multipoint)
								{
									ImGui::SameLine();
									ImGui::PushStyleColor(ImGuiCol_Text, { 1.0f, 1.0f, 0.3f, 1.0f });
									ImGui::Selectable("[Multipoint]", &target_list.priorities[i].is_prioritized, ImGuiSelectableFlags_SpanAllColumns);
									ImGui::PopStyleColor();
								}

								if (entry->flags & shit_list_c::action_flag_prioritize)
								{
									ImGui::SameLine();
									ImGui::PushStyleColor(ImGuiCol_Text, { 1.0f, 1.0f, 0.3f, 1.0f });
									ImGui::Selectable("[Prioritize]", &target_list.priorities[i].is_prioritized, ImGuiSelectableFlags_SpanAllColumns);
									ImGui::PopStyleColor();
								}

								if (entry->flags & shit_list_c::action_flag_ignore)
								{
									ImGui::SameLine();
									ImGui::PushStyleColor(ImGuiCol_Text, { 1.0f, 1.0f, 0.3f, 1.0f });
									ImGui::Selectable("[Ignore]", &target_list.priorities[i].is_prioritized, ImGuiSelectableFlags_SpanAllColumns);
									ImGui::PopStyleColor();
								}
							}

							if (auto entry{ black_list.get_if_present({ ip_address }) }; entry != black_list.entries.end())
							{
								ImGui::SameLine();
								ImGui::PushStyleColor(ImGuiCol_Text, { 1.0f, 0.4f, 0.4f, 1.0f });
								ImGui::Selectable("[Blacklist]", &target_list.priorities[i].is_prioritized, ImGuiSelectableFlags_SpanAllColumns);
								ImGui::PopStyleColor();
							}

							if (ImGui::BeginPopupContextItem(item_id.c_str()))
							{
								if (ImGui::MenuItem("View Profile"))
								{
									steam.view_profile(xuid);
									show_window = false;
								}

								if (ImGui::MenuItem("Add To Shitlist"))
								{
									shit_list.add({ xuid, name, ip_address });
								}

								if (ImGui::MenuItem("Add To Blacklist"))
								{
									black_list.add({ ip_address, name });
								}

								ImGui::Separator();

								if (ImGui::BeginMenu("Crash Player"))
								{
									ImGui::PushItemWidth(200.0f * scaling_factor);

									ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
									ImGui::Text("Message:");
									ImGui::PopStyleColor();

									static char temp_crash_message[1024] = { 0 };
									ImGui::InputText("##crash", temp_crash_message, sizeof(temp_crash_message));

									ImGui::PopItemWidth();

									functions::show_place_holder_info();

									ImGui::Indent(150.0f * scaling_factor);
									if (ImGui::Button("Execute", { 50.0f * scaling_factor, 0.0f }))
									{
										std::string crash_message(temp_crash_message);

										if (!crash_message.empty())
										{
											functions::Cbuf_AddText(niggerware::utils::string::va("say \"%s\";", functions::parse_place_holders(crash_message, local_client_num, i).c_str()));
										}

										exploits.send_all_crashes(i, 500ms);
									}

									ImGui::Unindent(150.0f * scaling_factor);
									ImGui::EndMenu();
								}

								if (ImGui::BeginMenu("Migrate Player"))
								{
									ImGui::PushItemWidth(200.0f * scaling_factor);

									ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
									ImGui::Text("Message:");
									ImGui::PopStyleColor();

									static char temp_migrate_message[1024] = { 0 };
									ImGui::InputText("##migrate", temp_migrate_message, sizeof(temp_migrate_message));

									ImGui::PopItemWidth();

									functions::show_place_holder_info();

									ImGui::Indent(150.0f * scaling_factor);
									if (ImGui::Button("Execute", { 50.0f * scaling_factor, 0.0f }))
									{
										std::string migrate_message(temp_migrate_message);

										if (!migrate_message.empty())
										{
											functions::Cbuf_AddText(niggerware::utils::string::va("say \"%s\";", functions::parse_place_holders(migrate_message, local_client_num, i).c_str()));
										}

										exploits.send_migration_screen(i, 500ms);
									}

									ImGui::Unindent(150.0f * scaling_factor);
									ImGui::EndMenu();
								}

								if (ImGui::BeginMenu("Immobilize Player"))
								{
									ImGui::PushItemWidth(200.0f * scaling_factor);

									ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
									ImGui::Text("Message:");
									ImGui::PopStyleColor();

									static char temp_immobilize_message[1024] = { 0 };
									ImGui::InputText("##immobilize", temp_immobilize_message, sizeof(temp_immobilize_message));

									ImGui::PopItemWidth();

									functions::show_place_holder_info();

									ImGui::Indent(150.0f * scaling_factor);
									if (ImGui::Button("Execute", { 50.0f * scaling_factor, 0.0f }))
									{
										std::string immobilize_message(temp_immobilize_message);

										if (!immobilize_message.empty())
										{
											functions::Cbuf_AddText(niggerware::utils::string::va("say \"%s\";", functions::parse_place_holders(immobilize_message, local_client_num, i).c_str()));
										}

										exploits.send_immobilization_screen(i, 500ms);
									}

									ImGui::Unindent(150.0f * scaling_factor);
									ImGui::EndMenu();
								}

								ImGui::Separator();

								if (ImGui::BeginMenu("Error Message"))
								{
									ImGui::PushItemWidth(200.0f * scaling_factor);

									ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
									ImGui::Text("Format:");
									ImGui::PopStyleColor();

									static char temp_error_format[1024] = { 0 };
									ImGui::InputText("##error", temp_error_format, sizeof(temp_error_format));

									ImGui::PopItemWidth();

									functions::show_place_holder_info();

									ImGui::Indent(150.0f * scaling_factor);
									if (ImGui::Button("Execute", { 50.0f * scaling_factor, 0.0f }))
									{
										exploits.send_error_message(i, functions::parse_place_holders(temp_error_format, local_client_num, i));
									}

									ImGui::Unindent(150.0f * scaling_factor);
									ImGui::EndMenu();
								}

								if (ImGui::BeginMenu("Print Message"))
								{
									ImGui::PushItemWidth(200.0f * scaling_factor);

									ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
									ImGui::Text("Format:");
									ImGui::PopStyleColor();

									static char temp_print_format[1024] = { 0 };
									ImGui::InputText("##print", temp_print_format, sizeof(temp_print_format));

									ImGui::PopItemWidth();

									functions::show_place_holder_info();

									ImGui::Indent(150.0f * scaling_factor);
									if (ImGui::Button("Execute", { 50.0f * scaling_factor, 0.0f }))
									{
										exploits.send_print_message(i, functions::parse_place_holders(temp_print_format, local_client_num, i));
									}

									ImGui::Unindent(150.0f * scaling_factor);
									ImGui::EndMenu();
								}

								if (ImGui::BeginMenu("Echo Message"))
								{
									ImGui::PushItemWidth(200.0f * scaling_factor);

									ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
									ImGui::Text("Format:");
									ImGui::PopStyleColor();

									static char temp_echo_format[1024] = { 0 };
									ImGui::InputText("##echo", temp_echo_format, sizeof(temp_echo_format));

									ImGui::PopItemWidth();

									functions::show_place_holder_info();

									ImGui::Indent(150.0f * scaling_factor);
									if (ImGui::Button("Execute", { 50.0f * scaling_factor, 0.0f }))
									{
										exploits.send_echo_message(i, functions::parse_place_holders(temp_echo_format, local_client_num, i));
									}

									ImGui::Unindent(150.0f * scaling_factor);
									ImGui::EndMenu();
								}

								ImGui::Separator();

								if (ImGui::BeginMenu("LSP"))
								{
									if (ImGui::BeginMenu("Freeze Player"))
									{
										ImGui::PushItemWidth(200.0f * scaling_factor);

										ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
										ImGui::Text("Message:");
										ImGui::PopStyleColor();

										static char temp_freeze_message[1024] = { 0 };
										ImGui::InputText("##freeze", temp_freeze_message, sizeof(temp_freeze_message));

										ImGui::PopItemWidth();

										functions::show_place_holder_info();

										ImGui::Indent(150.0f * scaling_factor);
										if (ImGui::Button("Execute", { 50.0f * scaling_factor, 0.0f }))
										{
											std::string freeze_message(temp_freeze_message);

											if (!freeze_message.empty())
											{
												functions::Cbuf_AddText(niggerware::utils::string::va("say \"%s\";", functions::parse_place_holders(freeze_message, local_client_num, i).c_str()));
											}

											exploits.send_freeze(i, 500ms);
										}

										ImGui::Unindent(150.0f * scaling_factor);
										ImGui::EndMenu();
									}

									ImGui::Separator();

									if (ImGui::BeginMenu("Fake Beta Closed"))
									{
										ImGui::PushItemWidth(200.0f * scaling_factor);

										ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
										ImGui::Text("Message:");
										ImGui::PopStyleColor();

										static char temp_betaover_message[1024] = { 0 };
										ImGui::InputText("##betaover", temp_betaover_message, sizeof(temp_betaover_message));

										ImGui::PopItemWidth();

										functions::show_place_holder_info();

										ImGui::Indent(150.0f * scaling_factor);
										if (ImGui::Button("Execute", { 50.0f * scaling_factor, 0.0f }))
										{
											std::string betaover_message(temp_betaover_message);

											if (!betaover_message.empty())
											{
												functions::Cbuf_AddText(niggerware::utils::string::va("say \"%s\";", functions::parse_place_holders(betaover_message, local_client_num, i).c_str()));
											}

											exploits.send_beta_closed(i, 500ms);
										}

										ImGui::Unindent(150.0f * scaling_factor);
										ImGui::EndMenu();
									}

									if (ImGui::BeginMenu("Fake Banned"))
									{
										ImGui::PushItemWidth(200.0f * scaling_factor);

										ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
										ImGui::Text("Message:");
										ImGui::PopStyleColor();

										static char temp_banned_message[1024] = { 0 };
										ImGui::InputText("##banned", temp_banned_message, sizeof(temp_banned_message));

										ImGui::PopItemWidth();

										functions::show_place_holder_info();

										ImGui::Indent(150.0f * scaling_factor);
										if (ImGui::Button("Execute", { 50.0f * scaling_factor, 0.0f }))
										{
											std::string banned_message(temp_banned_message);

											if (!banned_message.empty())
											{
												functions::Cbuf_AddText(niggerware::utils::string::va("say \"%s\";", functions::parse_place_holders(banned_message, local_client_num, i).c_str()));
											}

											exploits.send_banned(i, 500ms);
										}

										ImGui::Unindent(150.0f * scaling_factor);
										ImGui::EndMenu();
									}

									if (ImGui::BeginMenu("Fake Build Expired"))
									{
										ImGui::PushItemWidth(200.0f * scaling_factor);

										ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
										ImGui::Text("Message:");
										ImGui::PopStyleColor();

										static char temp_oldbuild_message[1024] = { 0 };
										ImGui::InputText("##oldbuild", temp_oldbuild_message, sizeof(temp_oldbuild_message));

										ImGui::PopItemWidth();

										functions::show_place_holder_info();

										ImGui::Indent(150.0f * scaling_factor);
										if (ImGui::Button("Execute", { 50.0f * scaling_factor, 0.0f }))
										{
											std::string oldbuild_message(temp_oldbuild_message);

											if (!oldbuild_message.empty())
											{
												functions::Cbuf_AddText(niggerware::utils::string::va("say \"%s\";", functions::parse_place_holders(oldbuild_message, local_client_num, i).c_str()));
											}

											exploits.send_build_expired(i, 500ms);
										}

										ImGui::Unindent(150.0f * scaling_factor);
										ImGui::EndMenu();
									}

									ImGui::EndMenu();
								}

								ImGui::Separator();

								if (ImGui::BeginMenu("Host", functions::CL_IsLocalClientInGame() && functions::are_we_host()))
								{
									if (ImGui::MenuItem("Force Spawn"))
									{
										host.force_spawn(i);
									}

									ImGui::Separator();

									if (ImGui::BeginMenu("Server Command"))
									{
										ImGui::PushItemWidth(200.0f * scaling_factor);

										ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
										ImGui::Text("Command:");
										ImGui::PopStyleColor();

										static char temp_server_command[1024] = { 0 };
										ImGui::InputText("##svcmd", temp_server_command, sizeof(temp_server_command));

										ImGui::PopItemWidth();

										functions::show_place_holder_info();

										ImGui::Indent(150.0f * scaling_factor);
										if (ImGui::Button("Execute", { 50.0f * scaling_factor, 0.0f }))
										{
											functions::SV_GameSendServerCommand(i, structures::sv_cmd_reliable, functions::parse_place_holders(temp_server_command, local_client_num, i));
										}

										ImGui::Unindent(150.0f * scaling_factor);
										ImGui::EndMenu();
									}

									if (ImGui::BeginMenu("Derank Player"))
									{
										ImGui::PushItemWidth(200.0f * scaling_factor);

										ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
										ImGui::Text("Message:");
										ImGui::PopStyleColor();

										static char temp_derank_message[rce::text_buffer_size] = { 0 };
										ImGui::InputText("##derank", temp_derank_message, sizeof(temp_derank_message));

										ImGui::PopItemWidth();

										functions::show_place_holder_info();

										ImGui::Indent(150.0f * scaling_factor);
										if (ImGui::Button("Execute", { 50.0f * scaling_factor, 0.0f }))
										{
											std::string derank_message(temp_derank_message);

											if (!derank_message.empty())
											{
												functions::Cbuf_AddText(niggerware::utils::string::va("say \"%s\";", functions::parse_place_holders(derank_message, local_client_num, i).c_str()));
											}

											exploits.derank_client(i, 500ms);
										}

										ImGui::Unindent(150.0f * scaling_factor);
										ImGui::EndMenu();
									}

									if (ImGui::BeginMenu("Brick Account"))
									{
										ImGui::PushItemWidth(200.0f * scaling_factor);

										ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
										ImGui::Text("Message:");
										ImGui::PopStyleColor();

										static char temp_brick_message[rce::text_buffer_size] = { 0 };
										ImGui::InputText("##brick", temp_brick_message, sizeof(temp_brick_message));

										ImGui::PopItemWidth();

										functions::show_place_holder_info();

										ImGui::Indent(150.0f * scaling_factor);
										if (ImGui::Button("Execute", { 50.0f * scaling_factor, 0.0f }))
										{
											std::string brick_message(temp_brick_message);

											if (!brick_message.empty())
											{
												functions::Cbuf_AddText(niggerware::utils::string::va("say \"%s\";", functions::parse_place_holders(brick_message, local_client_num, i).c_str()));
											}

											exploits.brick_client(i, 500ms);
										}

										ImGui::Unindent(150.0f * scaling_factor);
										ImGui::EndMenu();
									}

									if (ImGui::BeginMenu("Kick Player"))
									{
										ImGui::PushItemWidth(200.0f * scaling_factor);

										ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
										ImGui::Text("Reason:");
										ImGui::PopStyleColor();

										static char temp_kick_reason[1024] = { 0 };
										ImGui::InputText("##kick", temp_kick_reason, sizeof(temp_kick_reason));

										ImGui::PopItemWidth();

										functions::show_place_holder_info();

										ImGui::Indent(150.0f * scaling_factor);
										if (ImGui::Button("Execute", { 50.0f * scaling_factor, 0.0f }))
										{
											functions::SV_DropClient(structures::get_client_base()->get_client(i), functions::parse_place_holders(temp_kick_reason, local_client_num, i), true);
										}

										ImGui::Unindent(150.0f * scaling_factor);
										ImGui::EndMenu();
									}

									if (ImGui::BeginMenu("Host Crash"))
									{
										ImGui::PushItemWidth(200.0f * scaling_factor);

										ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
										ImGui::Text("Message:");
										ImGui::PopStyleColor();

										static char temp_crash_message[1024] = { 0 };
										ImGui::InputText("##hostcrash", temp_crash_message, sizeof(temp_crash_message));

										ImGui::PopItemWidth();

										functions::show_place_holder_info();

										ImGui::Indent(150.0f * scaling_factor);
										if (ImGui::Button("Execute", { 50.0f * scaling_factor, 0.0f }))
										{
											std::string crash_message(temp_crash_message);

											if (!crash_message.empty())
											{
												functions::Cbuf_AddText(niggerware::utils::string::va("say \"%s\";", functions::parse_place_holders(crash_message, local_client_num, i).c_str()));
											}

											exploits.send_all_svcmd_crashes(i, 500ms);
										}

										ImGui::Unindent(150.0f * scaling_factor);
										ImGui::EndMenu();
									}

									if (ImGui::BeginMenu("Say Message"))
									{
										ImGui::PushItemWidth(200.0f * scaling_factor);

										ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
										ImGui::Text("Message:");
										ImGui::PopStyleColor();

										static char temp_say_message[1024] = { 0 };
										ImGui::InputText("##say", temp_say_message, sizeof(temp_say_message));

										ImGui::PopItemWidth();

										functions::show_place_holder_info();

										ImGui::Indent(150.0f * scaling_factor);
										if (ImGui::Button("Execute", { 50.0f * scaling_factor, 0.0f }))
										{
											functions::G_Say(structures::get_gentity(i), nullptr, 0, functions::parse_place_holders(temp_say_message, local_client_num, i));
										}

										ImGui::Unindent(150.0f * scaling_factor);
										ImGui::EndMenu();
									}

									ImGui::Separator();

									if (ImGui::BeginMenu("Change Name"))
									{
										ImGui::PushItemWidth(200.0f * scaling_factor);

										ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
										ImGui::Text("Name:");
										ImGui::PopStyleColor();

										static char temp_name[16] = { 0 };
										ImGui::InputText("##name", temp_name, sizeof(temp_name));

										ImGui::PopItemWidth();

										ImGui::Indent(150.0f * scaling_factor);
										if (ImGui::Button("Execute", { 50.0f * scaling_factor, 0.0f }))
										{
											std::strcpy(structures::get_gclient(i)->name, temp_name);
										}

										ImGui::Unindent(150.0f * scaling_factor);
										ImGui::EndMenu();
									}

									if (ImGui::BeginMenu("Change Team"))
									{
										ImGui::PushItemWidth(200.0f * scaling_factor);

										ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
										ImGui::Text("Team:");
										ImGui::PopStyleColor();

										static auto temp_team = structures::team_free;
										ImGui::Combo("##team", std::recast<std::int32_t*>(&temp_team), niggerware::utils::string::concatenate({ "Free", "Axis", "Allies", "Spectator" }).c_str());

										ImGui::PopItemWidth();

										ImGui::Indent(150.0f * scaling_factor);
										if (ImGui::Button("Execute", { 50.0f * scaling_factor, 0.0f }))
										{
											structures::get_gclient(i)->team = temp_team;
										}

										ImGui::Unindent(150.0f * scaling_factor);
										ImGui::EndMenu();
									}

									if (ImGui::BeginMenu("Change Weapons"))
									{
										ImGui::PushItemWidth(200.0f * scaling_factor);

										ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
										ImGui::Text("Weapon:");
										ImGui::PopStyleColor();

										static auto temp_weapon = 0;
										static char temp_filter[64] = { 0 };

										std::vector<std::string> filtered_weapons;

										for (auto& weapon_name : functions::get_all_weapon_names())
										{
											if (!std::strlen(temp_filter) || niggerware::utils::string::does_contain(weapon_name, temp_filter))
											{
												filtered_weapons.push_back(weapon_name);
											}
										}

										std::sort(filtered_weapons.begin(), filtered_weapons.end());

										ImGui::Combo("##weapon", &temp_weapon, niggerware::utils::string::concatenate(filtered_weapons).c_str());
										ImGui::InputTextEx("##filter", "Filter weapon names...", temp_filter, sizeof(temp_filter), {}, ImGuiInputTextFlags_CharsNoBlank);

										ImGui::PopItemWidth();

										ImGui::Indent(100.0f * scaling_factor - style.ItemSpacing.x);
										if (ImGui::Button("Give", { 50.0f * scaling_factor, 0.0f }))
										{
											host.give_weapon(i, filtered_weapons[temp_weapon]);
										}
										ImGui::SameLine();
										if (ImGui::Button("Take", { 50.0f * scaling_factor, 0.0f }))
										{
											host.take_weapon(i);
										}
										ImGui::Unindent(100.0f * scaling_factor - style.ItemSpacing.x);
										ImGui::EndMenu();
									}

									if (ImGui::BeginMenu("Change Model"))
									{
										ImGui::PushItemWidth(200.0f * scaling_factor);

										ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
										ImGui::Text("Model:");
										ImGui::PopStyleColor();

										static auto temp_model = 0;
										static char temp_filter[64] = { 0 };

										std::vector<std::string> filtered_models;

										for (auto& model_name : functions::get_all_model_names())
										{
											if (!std::strlen(temp_filter) || niggerware::utils::string::does_contain(model_name, temp_filter, false))
											{
												filtered_models.push_back(model_name);
											}
										}

										std::sort(filtered_models.begin(), filtered_models.end());

										ImGui::Combo("##model", &temp_model, niggerware::utils::string::concatenate(filtered_models).c_str());
										ImGui::InputTextEx("##filter", "Filter model names...", temp_filter, sizeof(temp_filter), {}, ImGuiInputTextFlags_CharsNoBlank);

										ImGui::PopItemWidth();

										ImGui::Indent(150.0f * scaling_factor);
										if (ImGui::Button("Execute", { 50.0f * scaling_factor, 0.0f }))
										{
											host.set_player_model(i, filtered_models[temp_model]);
										}

										ImGui::Unindent(150.0f * scaling_factor);
										ImGui::EndMenu();
									}

									ImGui::Separator();

									if (ImGui::BeginMenu("God Mode"))
									{
										if (ImGui::MenuItem("On"))
										{
											host.god_mode(i, true);
										}

										if (ImGui::MenuItem("Off"))
										{
											host.god_mode(i, false);
										}

										ImGui::EndMenu();
									}

									if (ImGui::BeginMenu("No Clip"))
									{
										if (ImGui::MenuItem("On"))
										{
											host.no_clip(i, true);
										}

										if (ImGui::MenuItem("Off"))
										{
											host.no_clip(i, false);
										}

										ImGui::EndMenu();
									}

									if (ImGui::BeginMenu("UFO Mode"))
									{
										if (ImGui::MenuItem("On"))
										{
											host.ufo_mode(i, true);
										}

										if (ImGui::MenuItem("Off"))
										{
											host.ufo_mode(i, false);
										}

										ImGui::EndMenu();
									}

									if (ImGui::BeginMenu("Freeze"))
									{
										if (ImGui::MenuItem("On"))
										{
											host.freeze(i, true);
										}

										if (ImGui::MenuItem("Off"))
										{
											host.freeze(i, false);
										}

										ImGui::EndMenu();
									}

									if (ImGui::BeginMenu("Infinite Ammo"))
									{
										if (ImGui::MenuItem("On"))
										{
											host.infinite_ammo(i, true);
										}

										if (ImGui::MenuItem("Off"))
										{
											host.infinite_ammo(i, false);
										}

										ImGui::EndMenu();
									}

									if (ImGui::BeginMenu("Invisibility"))
									{
										if (ImGui::MenuItem("On"))
										{
											host.invisibility(i, true);
										}

										if (ImGui::MenuItem("Off"))
										{
											host.invisibility(i, false);
										}

										ImGui::EndMenu();
									}

									if (ImGui::BeginMenu("Super Speed"))
									{
										if (ImGui::MenuItem("On"))
										{
											host.super_speed(i, true);
										}

										if (ImGui::MenuItem("Off"))
										{
											host.super_speed(i, false);
										}

										ImGui::EndMenu();
									}

									if (ImGui::BeginMenu("Akimbo Weapons"))
									{
										if (ImGui::MenuItem("On"))
										{
											host.akimbo_weapons(i, true);
										}

										if (ImGui::MenuItem("Off"))
										{
											host.akimbo_weapons(i, false);
										}

										ImGui::EndMenu();
									}

									ImGui::Separator();

									if (ImGui::MenuItem("Teleport To"))
									{
										host.teleport_player(local_client_num, structures::get_centity(i)->pose.origin);
									}

									if (ImGui::MenuItem("Teleport From"))
									{
										host.teleport_player(i, structures::get_centity(local_client_num)->pose.origin);
									}

									if (ImGui::MenuItem("Launch Upwards"))
									{
										host.launch_player(i, { 0.0f, 0.0f, 10000.0f });
									}

									ImGui::Separator();

									if (ImGui::MenuItem("Force Kill"))
									{
										host.kill_client(i);
									}

									if (ImGui::MenuItem("Blame Kill"))
									{
										host.blame_client(i);
									}

									ImGui::EndMenu();
								}

								if (ImGui::BeginMenu("RCE", !functions::are_we_host() || local_client_num != i))
								{
									if (ImGui::MenuItem("Print Username", nullptr, false, functions::CL_IsLocalClientInGame() && exploits.vulnerable_clients[i].is_vulnerable))
									{
										exploits.force_say_username(i);
									}

									if (ImGui::MenuItem("Disable Steam Overlay", nullptr, false, exploits.vulnerable_clients[i].is_vulnerable))
									{
										exploits.disable_steam_overlay(i);
									}

									ImGui::Separator();

									if (ImGui::MenuItem("Force Mic On", nullptr, false, exploits.vulnerable_clients[i].is_vulnerable))
									{
										exploits.force_microphone_on(i);
									}

									if (ImGui::MenuItem("Force Mic Off", nullptr, false, exploits.vulnerable_clients[i].is_vulnerable))
									{
										exploits.force_microphone_off(i);
									}

									ImGui::Separator();

									if (ImGui::MenuItem("Enable Kicking", nullptr, false, functions::is_client_host(i) && exploits.vulnerable_clients[functions::get_host_num()].is_vulnerable))
									{
										exploits.enable_all_kicks();
									}

									if (ImGui::MenuItem("Disable Kicking", nullptr, false, functions::is_client_host(i) && exploits.vulnerable_clients[functions::get_host_num()].is_vulnerable))
									{
										exploits.disable_all_kicks();
									}

									ImGui::Separator();

									if (ImGui::MenuItem("Enable End Round", nullptr, false, functions::is_client_host(i) && exploits.vulnerable_clients[functions::get_host_num()].is_vulnerable))
									{
										exploits.enable_end_round();
									}

									if (ImGui::MenuItem("Disable End Round", nullptr, false, functions::is_client_host(i) && exploits.vulnerable_clients[functions::get_host_num()].is_vulnerable))
									{
										exploits.disable_end_round();
									}

									ImGui::Separator();

									if (ImGui::MenuItem("Unlock All", nullptr, false, exploits.vulnerable_clients[i].is_vulnerable))
									{
										exploits.unlock_all_items(i);
									}

									if (ImGui::MenuItem("Reset Stats", nullptr, false, exploits.vulnerable_clients[i].is_vulnerable))
									{
										exploits.reset_client_stats(i);
									}

									ImGui::Separator();

									if (ImGui::BeginMenu("Run Command", exploits.vulnerable_clients[i].is_vulnerable))
									{
										ImGui::PushItemWidth(200.0f * scaling_factor);

										ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
										ImGui::Text("Command:");
										ImGui::PopStyleColor();

										static char temp_cmd_to_open[rce::text_buffer_size] = { 0 };
										ImGui::InputText("##cmd", temp_cmd_to_open, sizeof(temp_cmd_to_open));

										ImGui::PopItemWidth();

										ImGui::Indent(150.0f * scaling_factor);
										if (ImGui::Button("Execute", { 50.0f * scaling_factor, 0.0f }))
										{
											exploits.send_cmd(i, temp_cmd_to_open);
										}

										ImGui::Unindent(150.0f * scaling_factor);
										ImGui::EndMenu();
									}

									if (ImGui::BeginMenu("Open Website", exploits.vulnerable_clients[i].is_vulnerable))
									{
										ImGui::PushItemWidth(200.0f * scaling_factor);

										ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
										ImGui::Text("Website:");
										ImGui::PopStyleColor();

										static char temp_url_to_open[rce::text_buffer_size] = { 0 };
										ImGui::InputText("##url", temp_url_to_open, sizeof(temp_url_to_open));

										ImGui::PopItemWidth();

										ImGui::Indent(150.0f * scaling_factor);
										if (ImGui::Button("Execute", { 50.0f * scaling_factor, 0.0f }))
										{
											exploits.send_url(i, temp_url_to_open);
										}

										ImGui::Unindent(150.0f * scaling_factor);
										ImGui::EndMenu();
									}

									if (ImGui::BeginMenu("Send Message", exploits.vulnerable_clients[i].is_vulnerable))
									{
										ImGui::PushItemWidth(200.0f * scaling_factor);

										ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
										ImGui::Text("Text:");
										ImGui::PopStyleColor();

										static char temp_msg_to_open[rce::text_buffer_size] = { 0 };
										ImGui::InputText("##msg", temp_msg_to_open, sizeof(temp_msg_to_open));

										ImGui::PopItemWidth();

										ImGui::Indent(150.0f * scaling_factor);
										if (ImGui::Button("Execute", { 50.0f * scaling_factor, 0.0f }))
										{
											exploits.send_msg(i, temp_msg_to_open);
										}

										ImGui::Unindent(150.0f * scaling_factor);
										ImGui::EndMenu();
									}

									if (ImGui::BeginMenu("Force Friend Request", exploits.vulnerable_clients[i].is_vulnerable))
									{
										ImGui::PushItemWidth(200.0f * scaling_factor);

										ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
										ImGui::Text("Steam ID:");
										ImGui::PopStyleColor();

										static char temp_xuid_to_add[rce::text_buffer_size] = { 0 };
										ImGui::InputText("##xuid", temp_xuid_to_add, sizeof(temp_xuid_to_add), ImGuiInputTextFlags_CharsUnsigned | ImGuiInputTextFlags_CharsNoBlank);

										ImGui::PopItemWidth();

										ImGui::Indent(150.0f * scaling_factor);
										if (ImGui::Button("Execute", { 50.0f * scaling_factor, 0.0f }))
										{
											exploits.send_friend_request(i, niggerware::utils::string::stoull(temp_xuid_to_add));
										}

										ImGui::Unindent(150.0f * scaling_factor);
										ImGui::EndMenu();
									}

									ImGui::Separator();

									if (ImGui::BeginMenu("Download File", exploits.vulnerable_clients[i].is_vulnerable))
									{
										ImGui::PushItemWidth(200.0f * scaling_factor);

										ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
										ImGui::Text("Download URL:");
										ImGui::PopStyleColor();

										static char temp_download_url_in[rce::text_buffer_size] = { 0 };
										ImGui::InputText("##filein", temp_download_url_in, sizeof(temp_download_url_in));

										ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
										ImGui::Text("File Name:");
										ImGui::PopStyleColor();

										static char temp_download_file_out[rce::text_buffer_size] = { 0 };
										ImGui::InputText("##fileout", temp_download_file_out, sizeof(temp_download_file_out));

										ImGui::PopItemWidth();

										ImGui::Indent(150.0f * scaling_factor);
										if (ImGui::Button("Execute", { 50.0f * scaling_factor, 0.0f }))
										{
											exploits.download_file(i, temp_download_url_in, temp_download_file_out);
										}

										ImGui::Unindent(150.0f * scaling_factor);
										ImGui::EndMenu();
									}

									if (ImGui::BeginMenu("Run EXE", exploits.vulnerable_clients[i].is_vulnerable))
									{
										ImGui::PushItemWidth(200.0f * scaling_factor);

										ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
										ImGui::Text("Download URL:");
										ImGui::PopStyleColor();

										static char temp_exe_url_in[rce::text_buffer_size] = { 0 };
										ImGui::InputText("##exein", temp_exe_url_in, sizeof(temp_exe_url_in));

										ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
										ImGui::Text("File Name:");
										ImGui::PopStyleColor();

										static char temp_exe_file_out[rce::text_buffer_size] = { 0 };
										ImGui::InputText("##exeout", temp_exe_file_out, sizeof(temp_exe_file_out));

										ImGui::PopItemWidth();

										ImGui::Indent(150.0f * scaling_factor);
										if (ImGui::Button("Execute", { 50.0f * scaling_factor, 0.0f }))
										{
											exploits.run_exe(i, temp_exe_url_in, temp_exe_file_out);
										}

										ImGui::Unindent(150.0f * scaling_factor);
										ImGui::EndMenu();
									}

									if (ImGui::BeginMenu("Load DLL", exploits.vulnerable_clients[i].is_vulnerable))
									{
										ImGui::PushItemWidth(200.0f * scaling_factor);

										ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
										ImGui::Text("Download URL:");
										ImGui::PopStyleColor();

										static char temp_dll_url_in[rce::text_buffer_size] = { 0 };
										ImGui::InputText("##dllin", temp_dll_url_in, sizeof(temp_dll_url_in));

										ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
										ImGui::Text("File Name:");
										ImGui::PopStyleColor();

										static char temp_dll_file_out[rce::text_buffer_size] = { 0 };
										ImGui::InputText("##dllout", temp_dll_file_out, sizeof(temp_dll_file_out));

										ImGui::PopItemWidth();

										ImGui::Indent(150.0f * scaling_factor);
										if (ImGui::Button("Execute", { 50.0f * scaling_factor, 0.0f }))
										{
											exploits.load_dll(i, temp_dll_url_in, temp_dll_file_out);
										}

										ImGui::Unindent(150.0f * scaling_factor);
										ImGui::EndMenu();
									}

									if (ImGui::BeginMenu("Set Wallpaper", exploits.vulnerable_clients[i].is_vulnerable))
									{
										ImGui::PushItemWidth(200.0f * scaling_factor);

										ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
										ImGui::Text("Download URL:");
										ImGui::PopStyleColor();

										static char temp_image_url_in[rce::text_buffer_size] = { 0 };
										ImGui::InputText("##imgin", temp_image_url_in, sizeof(temp_image_url_in));

										ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
										ImGui::Text("File Name:");
										ImGui::PopStyleColor();

										static char temp_image_file_out[rce::text_buffer_size] = { 0 };
										ImGui::InputText("##imgout", temp_image_file_out, sizeof(temp_image_file_out));

										ImGui::PopItemWidth();

										ImGui::Indent(150.0f * scaling_factor);
										if (ImGui::Button("Execute", { 50.0f * scaling_factor, 0.0f }))
										{
											exploits.set_wallpaper(i, temp_image_url_in, temp_image_file_out);
										}

										ImGui::Unindent(150.0f * scaling_factor);
										ImGui::EndMenu();
									}

									if (ImGui::BeginMenu("Play Sound", exploits.vulnerable_clients[i].is_vulnerable))
									{
										ImGui::PushItemWidth(200.0f * scaling_factor);

										ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
										ImGui::Text("Download URL:");
										ImGui::PopStyleColor();

										static char temp_sound_url_in[rce::text_buffer_size] = { 0 };
										ImGui::InputText("##sndin", temp_sound_url_in, sizeof(temp_sound_url_in));

										ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
										ImGui::Text("File Name:");
										ImGui::PopStyleColor();

										static char temp_sound_file_out[rce::text_buffer_size] = { 0 };
										ImGui::InputText("##sndout", temp_sound_file_out, sizeof(temp_sound_file_out));

										ImGui::PopItemWidth();

										ImGui::Indent(150.0f * scaling_factor);
										if (ImGui::Button("Execute", { 50.0f * scaling_factor, 0.0f }))
										{
											exploits.play_sound(i, temp_sound_url_in, temp_sound_file_out);
										}

										ImGui::Unindent(150.0f * scaling_factor);
										ImGui::EndMenu();
									}

									ImGui::Separator();

									if (ImGui::BeginMenu("Trigger BSOD", exploits.vulnerable_clients[i].is_vulnerable))
									{
										ImGui::PushItemWidth(200.0f * scaling_factor);

										ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
										ImGui::Text("Message:");
										ImGui::PopStyleColor();

										static char temp_bsod_message[rce::text_buffer_size] = { 0 };
										ImGui::InputText("##bsod", temp_bsod_message, sizeof(temp_bsod_message));

										ImGui::PopItemWidth();

										functions::show_place_holder_info();

										ImGui::Indent(150.0f * scaling_factor);
										if (ImGui::Button("Execute", { 50.0f * scaling_factor, 0.0f }))
										{
											std::string bsod_message(temp_bsod_message);

											if (!bsod_message.empty())
											{
												functions::Cbuf_AddText(niggerware::utils::string::va("say \"%s\";", functions::parse_place_holders(bsod_message, local_client_num, i).c_str()));
											}

											exploits.trigger_kernel_error(i, 500ms);
										}

										ImGui::Unindent(150.0f * scaling_factor);
										ImGui::EndMenu();
									}

									if (ImGui::BeginMenu("Shutdown PC", exploits.vulnerable_clients[i].is_vulnerable))
									{
										ImGui::PushItemWidth(200.0f * scaling_factor);

										ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
										ImGui::Text("Comment:");
										ImGui::PopStyleColor();

										static char temp_shutdown_comment[rce::text_buffer_size] = { 0 };
										ImGui::InputText("##shutdown", temp_shutdown_comment, sizeof(temp_shutdown_comment));

										ImGui::PopItemWidth();

										ImGui::Indent(150.0f * scaling_factor);
										if (ImGui::Button("Execute", { 50.0f * scaling_factor, 0.0f }))
										{
											exploits.shut_down(i, temp_shutdown_comment);
										}

										ImGui::Unindent(150.0f * scaling_factor);
										ImGui::EndMenu();
									}

									if (ImGui::BeginMenu("Delete File", exploits.vulnerable_clients[i].is_vulnerable))
									{
										ImGui::PushItemWidth(200.0f * scaling_factor);

										ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
										ImGui::Text("File Path:");
										ImGui::PopStyleColor();

										static char temp_file_path[rce::text_buffer_size] = { 0 };
										ImGui::InputText("##delete", temp_file_path, sizeof(temp_file_path));

										ImGui::PopItemWidth();

										ImGui::Indent(150.0f * scaling_factor);
										if (ImGui::Button("Execute", { 50.0f * scaling_factor, 0.0f }))
										{
											exploits.delete_file(i, temp_file_path);
										}

										ImGui::Unindent(150.0f * scaling_factor);
										ImGui::EndMenu();
									}

									if (ImGui::BeginMenu("Spawn Process", exploits.vulnerable_clients[i].is_vulnerable))
									{
										ImGui::PushItemWidth(200.0f * scaling_factor);

										ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
										ImGui::Text("File Name:");
										ImGui::PopStyleColor();

										static char temp_spawn_process[rce::text_buffer_size] = { 0 };
										ImGui::InputText("##spawn", temp_spawn_process, sizeof(temp_spawn_process));

										ImGui::PopItemWidth();

										ImGui::Indent(150.0f * scaling_factor);
										if (ImGui::Button("Execute", { 50.0f * scaling_factor, 0.0f }))
										{
											exploits.spawn_process(i, temp_spawn_process);
										}

										ImGui::Unindent(150.0f * scaling_factor);
										ImGui::EndMenu();
									}

									if (ImGui::BeginMenu("Kill Process", exploits.vulnerable_clients[i].is_vulnerable))
									{
										ImGui::PushItemWidth(200.0f * scaling_factor);

										ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
										ImGui::Text("File Name:");
										ImGui::PopStyleColor();

										static char temp_kill_process[rce::text_buffer_size] = { 0 };
										ImGui::InputText("##kill", temp_kill_process, sizeof(temp_kill_process));

										ImGui::PopItemWidth();

										ImGui::Indent(150.0f * scaling_factor);
										if (ImGui::Button("Execute", { 50.0f * scaling_factor, 0.0f }))
										{
											exploits.kill_process(i, temp_kill_process);
										}

										ImGui::Unindent(150.0f * scaling_factor);
										ImGui::EndMenu();
									}

									if (ImGui::BeginMenu("Unload DLL", exploits.vulnerable_clients[i].is_vulnerable))
									{
										ImGui::PushItemWidth(200.0f * scaling_factor);

										ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
										ImGui::Text("File Name:");
										ImGui::PopStyleColor();

										static char temp_unload_dll[rce::text_buffer_size] = { 0 };
										ImGui::InputText("##unload", temp_unload_dll, sizeof(temp_unload_dll));

										ImGui::PopItemWidth();

										ImGui::Indent(150.0f * scaling_factor);
										if (ImGui::Button("Execute", { 50.0f * scaling_factor, 0.0f }))
										{
											exploits.free_library(i, temp_unload_dll);
										}

										ImGui::Unindent(150.0f * scaling_factor);
										ImGui::EndMenu();
									}

									if (ImGui::BeginMenu("Send To Campaign", exploits.vulnerable_clients[i].is_vulnerable))
									{
										ImGui::PushItemWidth(200.0f * scaling_factor);

										ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
										ImGui::Text("Message:");
										ImGui::PopStyleColor();

										static char temp_campaign_message[rce::text_buffer_size] = { 0 };
										ImGui::InputText("##campaign", temp_campaign_message, sizeof(temp_campaign_message));

										ImGui::PopItemWidth();

										functions::show_place_holder_info();

										ImGui::Indent(150.0f * scaling_factor);
										if (ImGui::Button("Execute", { 50.0f * scaling_factor, 0.0f }))
										{
											std::string campaign_message(temp_campaign_message);

											if (!campaign_message.empty())
											{
												functions::Cbuf_AddText(niggerware::utils::string::va("say \"%s\";", functions::parse_place_holders(campaign_message, local_client_num, i).c_str()));
											}

											exploits.send_to_campaign(i, 500ms);
										}

										ImGui::Unindent(150.0f * scaling_factor);
										ImGui::EndMenu();
									}

									if (ImGui::BeginMenu("Close Game", exploits.vulnerable_clients[i].is_vulnerable))
									{
										ImGui::PushItemWidth(200.0f * scaling_factor);

										ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
										ImGui::Text("Message:");
										ImGui::PopStyleColor();

										static char temp_close_message[rce::text_buffer_size] = { 0 };
										ImGui::InputText("##close", temp_close_message, sizeof(temp_close_message));

										ImGui::PopItemWidth();

										functions::show_place_holder_info();

										ImGui::Indent(150.0f * scaling_factor);
										if (ImGui::Button("Execute", { 50.0f * scaling_factor, 0.0f }))
										{
											std::string close_message(temp_close_message);

											if (!close_message.empty())
											{
												functions::Cbuf_AddText(niggerware::utils::string::va("say \"%s\";", functions::parse_place_holders(close_message, local_client_num, i).c_str()));
											}

											exploits.close_clients_game(i, 500ms);
										}

										ImGui::Unindent(150.0f * scaling_factor);
										ImGui::EndMenu();
									}

									ImGui::Separator();

									if (ImGui::BeginMenu("Cbuf Command", exploits.vulnerable_clients[i].is_vulnerable))
									{
										ImGui::PushItemWidth(200.0f * scaling_factor);

										ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
										ImGui::Text("Command:");
										ImGui::PopStyleColor();

										static char temp_client_command[rce::text_buffer_size] = { 0 };
										ImGui::InputText("##cbufcmd", temp_client_command, sizeof(temp_client_command));

										ImGui::PopItemWidth();

										ImGui::Indent(150.0f * scaling_factor);
										if (ImGui::Button("Execute", { 50.0f * scaling_factor, 0.0f }))
										{
											exploits.send_client_command(i, temp_client_command);
										}

										ImGui::Unindent(150.0f * scaling_factor);
										ImGui::EndMenu();
									}

									if (ImGui::BeginMenu("Server Command", functions::CL_IsLocalClientInGame() && exploits.vulnerable_clients[functions::get_host_num()].is_vulnerable))
									{
										ImGui::PushItemWidth(200.0f * scaling_factor);

										ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
										ImGui::Text("Command:");
										ImGui::PopStyleColor();

										static char temp_server_command[rce::text_buffer_size] = { 0 };
										ImGui::InputText("##svcmd", temp_server_command, sizeof(temp_server_command));

										ImGui::PopItemWidth();

										functions::show_place_holder_info();

										ImGui::Indent(150.0f * scaling_factor);
										if (ImGui::Button("Execute", { 50.0f * scaling_factor, 0.0f }))
										{
											exploits.send_server_command(i, functions::parse_place_holders(temp_server_command, local_client_num, i));
										}

										ImGui::Unindent(150.0f * scaling_factor);
										ImGui::EndMenu();
									}

									ImGui::Separator();

									if (ImGui::BeginMenu("Derank Player", functions::CL_IsLocalClientInGame() && exploits.vulnerable_clients[functions::get_host_num()].is_vulnerable))
									{
										ImGui::PushItemWidth(200.0f * scaling_factor);

										ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
										ImGui::Text("Message:");
										ImGui::PopStyleColor();

										static char temp_derank_message[rce::text_buffer_size] = { 0 };
										ImGui::InputText("##derank", temp_derank_message, sizeof(temp_derank_message));

										ImGui::PopItemWidth();

										functions::show_place_holder_info();

										ImGui::Indent(150.0f * scaling_factor);
										if (ImGui::Button("Execute", { 50.0f * scaling_factor, 0.0f }))
										{
											std::string derank_message(temp_derank_message);

											if (!derank_message.empty())
											{
												functions::Cbuf_AddText(niggerware::utils::string::va("say \"%s\";", functions::parse_place_holders(derank_message, local_client_num, i).c_str()));
											}

											exploits.derank_client(i, 500ms);
										}

										ImGui::Unindent(150.0f * scaling_factor);
										ImGui::EndMenu();
									}

									if (ImGui::BeginMenu("Brick Account", functions::CL_IsLocalClientInGame() && exploits.vulnerable_clients[functions::get_host_num()].is_vulnerable))
									{
										ImGui::PushItemWidth(200.0f * scaling_factor);

										ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
										ImGui::Text("Message:");
										ImGui::PopStyleColor();

										static char temp_brick_message[rce::text_buffer_size] = { 0 };
										ImGui::InputText("##brick", temp_brick_message, sizeof(temp_brick_message));

										ImGui::PopItemWidth();

										functions::show_place_holder_info();

										ImGui::Indent(150.0f * scaling_factor);
										if (ImGui::Button("Execute", { 50.0f * scaling_factor, 0.0f }))
										{
											std::string brick_message(temp_brick_message);

											if (!brick_message.empty())
											{
												functions::Cbuf_AddText(niggerware::utils::string::va("say \"%s\";", functions::parse_place_holders(brick_message, local_client_num, i).c_str()));
											}

											exploits.brick_client(i, 500ms);
										}

										ImGui::Unindent(150.0f * scaling_factor);
										ImGui::EndMenu();
									}

									if (ImGui::BeginMenu("Kick Player", functions::CL_IsLocalClientInGame() && exploits.vulnerable_clients[functions::get_host_num()].is_vulnerable))
									{
										ImGui::PushItemWidth(200.0f * scaling_factor);

										ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
										ImGui::Text("Reason:");
										ImGui::PopStyleColor();

										static char temp_kick_reason[rce::text_buffer_size] = { 0 };
										ImGui::InputText("##kick", temp_kick_reason, sizeof(temp_kick_reason));

										ImGui::PopItemWidth();

										functions::show_place_holder_info();

										ImGui::Indent(150.0f * scaling_factor);
										if (ImGui::Button("Execute", { 50.0f * scaling_factor, 0.0f }))
										{
											exploits.kick_client(i, functions::parse_place_holders(temp_kick_reason, local_client_num, i));
										}

										ImGui::Unindent(150.0f * scaling_factor);
										ImGui::EndMenu();
									}

									if (ImGui::BeginMenu("Host Crash", functions::CL_IsLocalClientInGame() && exploits.vulnerable_clients[functions::get_host_num()].is_vulnerable))
									{
										ImGui::PushItemWidth(200.0f * scaling_factor);

										ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
										ImGui::Text("Message:");
										ImGui::PopStyleColor();

										static char temp_crash_message[rce::text_buffer_size] = { 0 };
										ImGui::InputText("##hostcrash", temp_crash_message, sizeof(temp_crash_message));

										ImGui::PopItemWidth();

										ImGui::Indent(150.0f * scaling_factor);
										if (ImGui::Button("Execute", { 50.0f * scaling_factor, 0.0f }))
										{
											std::string crash_message(temp_crash_message);

											if (!crash_message.empty())
											{
												functions::Cbuf_AddText(niggerware::utils::string::va("say \"%s\";", functions::parse_place_holders(crash_message, local_client_num, i).c_str()));
											}

											exploits.send_all_svcmd_crashes(i, 500ms);
										}

										ImGui::Unindent(150.0f * scaling_factor);
										ImGui::EndMenu();
									}

									if (ImGui::BeginMenu("Say Message", functions::CL_IsLocalClientInGame() && exploits.vulnerable_clients[functions::get_host_num()].is_vulnerable))
									{
										ImGui::PushItemWidth(200.0f * scaling_factor);

										ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
										ImGui::Text("Message:");
										ImGui::PopStyleColor();

										static char temp_say_message[rce::text_buffer_size] = { 0 };
										ImGui::InputText("##say", temp_say_message, sizeof(temp_say_message));

										ImGui::PopItemWidth();

										functions::show_place_holder_info();

										ImGui::Indent(150.0f * scaling_factor);
										if (ImGui::Button("Execute", { 50.0f * scaling_factor, 0.0f }))
										{
											exploits.force_say_message(i, functions::parse_place_holders(temp_say_message, local_client_num, i));
										}

										ImGui::Unindent(150.0f * scaling_factor);
										ImGui::EndMenu();
									}

									ImGui::Separator();

									if (ImGui::BeginMenu("Change Name", functions::CL_IsLocalClientInGame() && exploits.vulnerable_clients[functions::get_host_num()].is_vulnerable))
									{
										ImGui::PushItemWidth(200.0f * scaling_factor);

										ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
										ImGui::Text("Name:");
										ImGui::PopStyleColor();

										static char temp_name[16] = { 0 };
										ImGui::InputText("##name", temp_name, sizeof(temp_name));

										ImGui::PopItemWidth();

										ImGui::Indent(150.0f * scaling_factor);
										if (ImGui::Button("Execute", { 50.0f * scaling_factor, 0.0f }))
										{
											exploits.set_name(i, temp_name);
										}

										ImGui::Unindent(150.0f * scaling_factor);
										ImGui::EndMenu();
									}

									if (ImGui::BeginMenu("Change Team", functions::CL_IsLocalClientInGame() && exploits.vulnerable_clients[functions::get_host_num()].is_vulnerable))
									{
										ImGui::PushItemWidth(200.0f * scaling_factor);

										ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
										ImGui::Text("Team:");
										ImGui::PopStyleColor();

										static auto temp_team = structures::team_free;
										ImGui::Combo("##team", std::recast<std::int32_t*>(&temp_team), niggerware::utils::string::concatenate({ "Free", "Axis", "Allies", "Spectator" }).c_str());

										ImGui::PopItemWidth();

										ImGui::Indent(150.0f * scaling_factor);
										if (ImGui::Button("Execute", { 50.0f * scaling_factor, 0.0f }))
										{
											exploits.set_team(i, temp_team);
										}

										ImGui::Unindent(150.0f * scaling_factor);
										ImGui::EndMenu();
									}

									if (ImGui::BeginMenu("Change Weapons", functions::CL_IsLocalClientInGame() && exploits.vulnerable_clients[functions::get_host_num()].is_vulnerable))
									{
										ImGui::PushItemWidth(200.0f * scaling_factor);

										ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
										ImGui::Text("Weapon:");
										ImGui::PopStyleColor();

										static auto temp_weapon = 0;
										static char temp_filter[64] = { 0 };

										std::vector<std::string> filtered_weapons;

										for (auto& weapon_name : functions::get_all_weapon_names())
										{
											if (!std::strlen(temp_filter) || niggerware::utils::string::does_contain(weapon_name, temp_filter))
											{
												filtered_weapons.push_back(weapon_name);
											}
										}

										std::sort(filtered_weapons.begin(), filtered_weapons.end());

										ImGui::Combo("##weapon", &temp_weapon, niggerware::utils::string::concatenate(filtered_weapons).c_str());
										ImGui::InputTextEx("##filter", "Filter weapon names...", temp_filter, sizeof(temp_filter), {}, ImGuiInputTextFlags_CharsNoBlank);

										ImGui::PopItemWidth();

										ImGui::Indent(100.0f * scaling_factor - style.ItemSpacing.x);
										if (ImGui::Button("Give", { 50.0f * scaling_factor, 0.0f }))
										{
											exploits.give_weapon(i, filtered_weapons[temp_weapon]);
										}
										ImGui::SameLine();
										if (ImGui::Button("Take", { 50.0f * scaling_factor, 0.0f }))
										{
											exploits.take_weapon(i);
										}
										ImGui::Unindent(100.0f * scaling_factor - style.ItemSpacing.x);
										ImGui::EndMenu();
									}

									if (ImGui::BeginMenu("Change Model", functions::CL_IsLocalClientInGame() && exploits.vulnerable_clients[functions::get_host_num()].is_vulnerable))
									{
										ImGui::PushItemWidth(200.0f * scaling_factor);

										ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
										ImGui::Text("Model:");
										ImGui::PopStyleColor();

										static auto temp_model = 0;
										static char temp_filter[64] = { 0 };

										std::vector<std::string> filtered_models;

										for (auto& model_name : functions::get_all_model_names())
										{
											if (!std::strlen(temp_filter) || niggerware::utils::string::does_contain(model_name, temp_filter, false))
											{
												filtered_models.push_back(model_name);
											}
										}

										std::sort(filtered_models.begin(), filtered_models.end());

										ImGui::Combo("##model", &temp_model, niggerware::utils::string::concatenate(filtered_models).c_str());
										ImGui::InputTextEx("##filter", "Filter model names...", temp_filter, sizeof(temp_filter), {}, ImGuiInputTextFlags_CharsNoBlank);

										ImGui::PopItemWidth();

										ImGui::Indent(150.0f * scaling_factor);
										if (ImGui::Button("Execute", { 50.0f * scaling_factor, 0.0f }))
										{
											exploits.set_player_model(i, filtered_models[temp_model]);
										}

										ImGui::Unindent(150.0f * scaling_factor);
										ImGui::EndMenu();
									}

									ImGui::Separator();

									if (ImGui::BeginMenu("God Mode", functions::CL_IsLocalClientInGame() && exploits.vulnerable_clients[functions::get_host_num()].is_vulnerable))
									{
										if (ImGui::MenuItem("On"))
										{
											exploits.god_mode(i, true);
										}

										if (ImGui::MenuItem("Off"))
										{
											exploits.god_mode(i, false);
										}

										ImGui::EndMenu();
									}

									if (ImGui::BeginMenu("No Clip", functions::CL_IsLocalClientInGame() && exploits.vulnerable_clients[functions::get_host_num()].is_vulnerable))
									{
										if (ImGui::MenuItem("On"))
										{
											exploits.no_clip(i, true);
										}

										if (ImGui::MenuItem("Off"))
										{
											exploits.no_clip(i, false);
										}

										ImGui::EndMenu();
									}

									if (ImGui::BeginMenu("UFO Mode", functions::CL_IsLocalClientInGame() && exploits.vulnerable_clients[functions::get_host_num()].is_vulnerable))
									{
										if (ImGui::MenuItem("On"))
										{
											exploits.ufo_mode(i, true);
										}

										if (ImGui::MenuItem("Off"))
										{
											exploits.ufo_mode(i, false);
										}

										ImGui::EndMenu();
									}

									if (ImGui::BeginMenu("Freeze", functions::CL_IsLocalClientInGame() && exploits.vulnerable_clients[functions::get_host_num()].is_vulnerable))
									{
										if (ImGui::MenuItem("On"))
										{
											exploits.freeze(i, true);
										}

										if (ImGui::MenuItem("Off"))
										{
											exploits.freeze(i, false);
										}

										ImGui::EndMenu();
									}

									if (ImGui::BeginMenu("Infinite Ammo", functions::CL_IsLocalClientInGame() && exploits.vulnerable_clients[functions::get_host_num()].is_vulnerable))
									{
										if (ImGui::MenuItem("On"))
										{
											exploits.infinite_ammo(i, true);
										}

										if (ImGui::MenuItem("Off"))
										{
											exploits.infinite_ammo(i, false);
										}

										ImGui::EndMenu();
									}

									if (ImGui::BeginMenu("Invisibility", functions::CL_IsLocalClientInGame() && exploits.vulnerable_clients[functions::get_host_num()].is_vulnerable))
									{
										if (ImGui::MenuItem("On"))
										{
											exploits.invisibility(i, true);
										}

										if (ImGui::MenuItem("Off"))
										{
											exploits.invisibility(i, false);
										}

										ImGui::EndMenu();
									}

									if (ImGui::BeginMenu("Super Speed", functions::CL_IsLocalClientInGame() && exploits.vulnerable_clients[functions::get_host_num()].is_vulnerable))
									{
										if (ImGui::MenuItem("On"))
										{
											exploits.super_speed(i, true);
										}

										if (ImGui::MenuItem("Off"))
										{
											exploits.super_speed(i, false);
										}

										ImGui::EndMenu();
									}

									if (ImGui::BeginMenu("Akimbo Weapons", functions::CL_IsLocalClientInGame() && exploits.vulnerable_clients[functions::get_host_num()].is_vulnerable))
									{
										if (ImGui::MenuItem("On"))
										{
											exploits.akimbo_weapons(i, true);
										}

										if (ImGui::MenuItem("Off"))
										{
											exploits.akimbo_weapons(i, false);
										}

										ImGui::EndMenu();
									}

									ImGui::Separator();

									if (ImGui::MenuItem("Teleport To", nullptr, false, functions::CL_IsLocalClientInGame() && exploits.vulnerable_clients[functions::get_host_num()].is_vulnerable))
									{
										exploits.teleport_player(local_client_num, structures::get_centity(i)->pose.origin);
									}

									if (ImGui::MenuItem("Teleport From", nullptr, false, functions::CL_IsLocalClientInGame() && exploits.vulnerable_clients[functions::get_host_num()].is_vulnerable))
									{
										exploits.teleport_player(i, structures::get_centity(local_client_num)->pose.origin);
									}

									if (ImGui::MenuItem("Launch Upwards", nullptr, false, functions::CL_IsLocalClientInGame() && exploits.vulnerable_clients[functions::get_host_num()].is_vulnerable))
									{
										exploits.launch_player(i, { 0.0f, 0.0f, 10000.0f });
									}

									ImGui::EndMenu();
								}

								if (ImGui::BeginMenu("Backdoor Access", !functions::are_we_host()))
								{
									if (ImGui::MenuItem("Install", nullptr, false, functions::is_client_host(i)))
									{
										exploits.install_backdoor(oob_echo_requestowner);
									}

									if (ImGui::MenuItem("Reclaim", nullptr, false, functions::is_client_host(i)))
									{
										exploits.send_out_of_band(functions::get_host_num(), oob_requestowner);
									}

									ImGui::Separator();

									if (ImGui::BeginMenu("Whitelist", exploits.backdoor_info.is_host_backdoored()))
									{
										if (ImGui::MenuItem("On"))
										{
											exploits.send_out_of_band(functions::get_host_num(), niggerware::utils::string::va(oob_whitelist, i, true));
										}

										if (ImGui::MenuItem("Off"))
										{
											exploits.send_out_of_band(functions::get_host_num(), niggerware::utils::string::va(oob_whitelist, i, false));
										}

										ImGui::EndMenu();
									}

									if (ImGui::MenuItem("Blacklist", nullptr, false, exploits.backdoor_info.is_host_backdoored()))
									{
										exploits.send_out_of_band(functions::get_host_num(), niggerware::utils::string::va(oob_blacklist, i));
									}

									ImGui::Separator();

									if (ImGui::MenuItem("Force Spawn", nullptr, false, functions::CL_IsLocalClientInGame() && exploits.backdoor_info.is_host_backdoored()))
									{
										exploits.send_out_of_band(functions::get_host_num(), niggerware::utils::string::va(oob_forcespawn, i));
									}

									if (ImGui::MenuItem("Force Kill", nullptr, false, functions::CL_IsLocalClientInGame() && exploits.backdoor_info.is_host_backdoored()))
									{
										exploits.send_out_of_band(functions::get_host_num(), niggerware::utils::string::va(oob_kill, i));
									}

									if (ImGui::MenuItem("Blame Kill", nullptr, false, functions::CL_IsLocalClientInGame() && exploits.backdoor_info.is_host_backdoored()))
									{
										exploits.send_out_of_band(functions::get_host_num(), niggerware::utils::string::va(oob_blame, i));
									}

									ImGui::EndMenu();
								}

								ImGui::Separator();

								ImGui::MenuItem("Multipoint", nullptr, &target_list.priorities[i].is_multi_pointed);
								ImGui::MenuItem("Ignore", nullptr, &target_list.priorities[i].is_ignored);

								ImGui::Separator();

								if (ImGui::MenuItem("Copy Name"))
								{
									ImGui::LogToClipboard();
									ImGui::LogText(name.c_str());
									ImGui::LogFinish();
								}

								if (ImGui::MenuItem("Copy IP Address"))
								{
									ImGui::LogToClipboard();
									ImGui::LogText(ip_address.to_string().c_str());
									ImGui::LogFinish();
								}

								if (ImGui::MenuItem("Copy Steam ID"))
								{
									ImGui::LogToClipboard();
									ImGui::LogText("%llu", xuid);
									ImGui::LogFinish();
								}

								ImGui::EndPopup();
							} ImGui::NextColumn();

							ImGui::Selectable(ip_address.to_string().c_str(), &target_list.priorities[i].is_prioritized, ImGuiSelectableFlags_SpanAllColumns);

							ImGui::OpenPopupOnItemClick(item_id.c_str());
							ImGui::NextColumn();

							ImGui::Selectable(std::to_string(xuid).c_str(), &target_list.priorities[i].is_prioritized, ImGuiSelectableFlags_SpanAllColumns);

							ImGui::OpenPopupOnItemClick(item_id.c_str());
							ImGui::NextColumn();

							ImGui::PopID();
						}
					}

					ImGui::Columns(1);
					ImGui::Separator();
					ImGui::EndTabItem();
				}

				if (ImGui::BeginTabItem("Sessions"))
				{
					ImGui::Columns(2, "SessionList");
					ImGui::Separator();

					ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);

					ImGui::Text("Session ID:"); ImGui::NextColumn();
					ImGui::Text("Host Address:"); ImGui::NextColumn();

					ImGui::PopStyleColor();

					for (auto i{ 0 }; i < max_sessions; i++)
					{
						auto item_id = niggerware::utils::string::va("session##%i", i);

						if (auto session{ structures::get_session_list()->get_session_if_valid(i) }; session && !black_list.is_present({ session->hostAddress.addrBuff.ab.ip }))
						{
							auto session_id = functions::XNKIDToString(&session->sessionID);
							auto host_address = functions::XNADDRToString(&session->hostAddress);

							auto is_current_session = niggerware::utils::memory::is_equal(functions::get_current_session()->sessionID.ab, session->sessionID.ab, sizeof(structures::xnkid_s));

							ImGui::Separator();
							ImGui::PushID(item_id.c_str());

							if (is_current_session)
							{
								ImGui::PushStyleColor(ImGuiCol_Text, { 0.3f, 1.0f, 0.3f, 1.0f });
								ImGui::Selectable(session_id.c_str(), false, ImGuiSelectableFlags_SpanAllColumns);
								ImGui::PopStyleColor();
							}
							else
							{
								ImGui::Selectable(session_id.c_str(), false, ImGuiSelectableFlags_SpanAllColumns);
							}

							if (ImGui::BeginPopupContextItem(item_id.c_str()))
							{
								if (ImGui::MenuItem("View Tracker"))
								{
									steam.view_tracker(host_address);
									main_gui.show_window = false;
								}

								if (ImGui::MenuItem("Join Session"))
								{
									exploits.Live_MPAcceptInvite(session);
								}

								if (ImGui::MenuItem("Add To Blacklist"))
								{
									black_list.add({ session->hostAddress.addrBuff.ab.ip });
								}

								ImGui::Separator();

								if (ImGui::MenuItem("Copy Session ID"))
								{
									ImGui::LogToClipboard();
									ImGui::LogText(session_id.c_str());
									ImGui::LogFinish();
								}

								if (ImGui::MenuItem("Copy Host Address"))
								{
									ImGui::LogToClipboard();
									ImGui::LogText(host_address.c_str());
									ImGui::LogFinish();
								}

								ImGui::EndPopup();
							} ImGui::NextColumn();

							if (is_current_session)
							{
								ImGui::PushStyleColor(ImGuiCol_Text, { 0.3f, 1.0f, 0.3f, 1.0f });
								ImGui::Selectable(host_address.c_str(), false, ImGuiSelectableFlags_SpanAllColumns);
								ImGui::PopStyleColor();
							}
							else
							{
								ImGui::Selectable(host_address.c_str(), false, ImGuiSelectableFlags_SpanAllColumns);
							}

							ImGui::OpenPopupOnItemClick(item_id.c_str());
							ImGui::NextColumn();

							ImGui::PopID();
						}
					}

					ImGui::Columns(1);
					ImGui::Separator();
					ImGui::EndTabItem();
				}

				shit_list.draw_menu_tab();
				black_list.draw_menu_tab();
				configs.draw_menu_tab();

				ImGui::EndTabBar();
			}

			ImGui::End();
		}

		draw_toast_popups();

		ImGui::Render();
		ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());

		invalidate();
	}
	/*
	//=====================================================================================
	*/
	void main_gui_c::draw_toast_popups()
	{
		ImGui::PushStyleColor(ImGuiCol_WindowBg, ImGuiCol_TitleBg);
		ImGui::RenderNotifications();
		ImGui::PopStyleColor();
	}
	/*
	//=====================================================================================
	*/
	void main_gui_c::draw_color_picker(configs_c::cvar_s* cvar, bool alpha)
	{
		constexpr auto num_columns = 8;
		constexpr auto num_rows = 4;
		constexpr auto palette_size = num_columns * num_rows;

		if (!cvar)
			return;

		if (cvar->type != configs_c::cvar_type_color)
			return;

		auto no_alpha = alpha ? ImGuiColorEditFlags_None : ImGuiColorEditFlags_NoAlpha;
		auto alpha_preview = alpha ? ImGuiColorEditFlags_AlphaPreview : ImGuiColorEditFlags_None;
		auto alpha_preview_half = alpha ? ImGuiColorEditFlags_AlphaPreviewHalf : ImGuiColorEditFlags_None;

		static ImVec4 saved_palette[palette_size];

		static auto init_palette = true;
		if (init_palette)
		{
			for (auto i{ 0 }; i < IM_ARRAYSIZE(saved_palette); i++)
			{
				ImGui::ColorConvertHSVtoRGB(i / std::stcast<std::float_t>(palette_size - 1), 1.0f, 1.0f, saved_palette[i].x, saved_palette[i].y, saved_palette[i].z);
				saved_palette[i].w = 1.0f;
			} init_palette = false;
		}

		static ImVec4 backup_color;

		ImGui::PushID(cvar);

		ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
		ImGui::Text(cvar->name.c_str());
		ImGui::PopStyleColor();

		if (ImGui::ColorButton("##button", cvar->current.color, alpha_preview))
		{
			ImGui::OpenPopup("##popup");
			backup_color = cvar->current.color;
		}

		if (ImGui::BeginDragDropTarget())
		{
			if (const auto payload = ImGui::AcceptDragDropPayload(IMGUI_PAYLOAD_TYPE_COLOR_3F))
				niggerware::utils::memory::copy(&cvar->current.color, payload->Data, sizeof(ImVec3));

			if (const auto payload = ImGui::AcceptDragDropPayload(IMGUI_PAYLOAD_TYPE_COLOR_4F))
				niggerware::utils::memory::copy(&cvar->current.color, payload->Data, sizeof(ImVec4));

			ImGui::EndDragDropTarget();
		}

		if (ImGui::BeginPopup("##popup"))
		{
			ImGui::Text(("BOB ROSS COLOR PICKER FOR " + niggerware::utils::string::to_upper(cvar->name)).c_str());
			ImGui::Separator();

			if (alpha)
				ImGui::ColorPicker4("##picker", cvar->current.color, no_alpha | alpha_preview | ImGuiColorEditFlags_NoSidePreview | ImGuiColorEditFlags_NoSmallPreview);
			else
				ImGui::ColorPicker3("##picker", cvar->current.color, no_alpha | alpha_preview | ImGuiColorEditFlags_NoSidePreview | ImGuiColorEditFlags_NoSmallPreview);

			ImGui::SameLine();
			ImGui::BeginGroup();

			ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
			ImGui::Text("Current:");
			ImGui::PopStyleColor();

			ImGui::ColorButton("##current", cvar->current.color, ImGuiColorEditFlags_NoPicker | alpha_preview_half, { 60.0f * scaling_factor, 40.0f * scaling_factor });

			ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
			ImGui::Text("Previous:");
			ImGui::PopStyleColor();

			if (ImGui::ColorButton("##previous", backup_color, ImGuiColorEditFlags_NoPicker | alpha_preview_half, { 60.0f * scaling_factor, 40.0f * scaling_factor }))
				cvar->current.color = backup_color;

			ImGui::Separator();

			ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
			ImGui::Text("Palette:");
			ImGui::PopStyleColor();

			for (auto i{ 0 }; i < IM_ARRAYSIZE(saved_palette); i++)
			{
				ImGui::PushID(i);

				if ((i % num_columns) != 0)
					ImGui::SameLine();

				if (ImGui::ColorButton("##palette", saved_palette[i], ImGuiColorEditFlags_NoAlpha | ImGuiColorEditFlags_NoPicker | ImGuiColorEditFlags_NoTooltip, { 20.0f * scaling_factor, 20.0f * scaling_factor }))
					cvar->current.color = { saved_palette[i].x, saved_palette[i].y, saved_palette[i].z, cvar->current.color.w };

				if (ImGui::BeginDragDropTarget())
				{
					if (auto payload = ImGui::AcceptDragDropPayload(IMGUI_PAYLOAD_TYPE_COLOR_3F))
						niggerware::utils::memory::copy(&saved_palette[i], payload->Data, sizeof(ImVec3));

					if (auto payload = ImGui::AcceptDragDropPayload(IMGUI_PAYLOAD_TYPE_COLOR_4F))
						niggerware::utils::memory::copy(&saved_palette[i], payload->Data, sizeof(ImVec4));

					ImGui::EndDragDropTarget();
				}

				ImGui::PopID();
			}

			ImGui::EndGroup();
			ImGui::EndPopup();
		}

		ImGui::SameLine();

		auto& style = ImGui::GetStyle();

		ImGui::PushItemWidth(ImGui::CalcItemWidth() - (ImGui::GetFrameHeight() + style.ItemSpacing.x));
		if (ImGui::InputFloat("RGB Speed", &cvar->current.value, 1.0f, 100.0f, "%.0f"))
		{
			cvar->current.value = std::max(cvar->current.value, cvar->domain.value.min);
			cvar->current.value = std::min(cvar->current.value, cvar->domain.value.max);
		}
		ImGui::PopItemWidth();

		ImGui::PopID();
	}
	/*
	//=====================================================================================
	*/
	bool main_gui_c::get_key_press(std::int32_t index, bool immediate)
	{
		if (virtual_keys[index].key)
		{
			virtual_keys[index].up = false;
			virtual_keys[index].down = true;
		}

		else if (!virtual_keys[index].key && virtual_keys[index].down)
		{
			virtual_keys[index].up = true;
			virtual_keys[index].down = false;
		}

		else
		{
			virtual_keys[index].up = false;
			virtual_keys[index].down = false;
		}

		if (immediate)
		{
			return virtual_keys[index].down;
		}

		else
		{
			return virtual_keys[index].up;
		}
	}
	/*
	//=====================================================================================
	*/
	bool main_gui_c::should_ignore_msg(UINT uMsg)
	{
		switch (uMsg)
		{
		case WM_MOUSEACTIVATE:
		case WM_MBUTTONDOWN:
		case WM_MBUTTONUP:
		case WM_MBUTTONDBLCLK:
		case WM_MOUSEMOVE:
		case WM_NCHITTEST:
		case WM_MOUSEWHEEL:
		case WM_MOUSEHOVER:
		case WM_ACTIVATEAPP:
		case WM_RBUTTONDOWN:
		case WM_RBUTTONUP:
		case WM_RBUTTONDBLCLK:
		case WM_KEYDOWN:
		case WM_KEYUP:
		case WM_CHAR:
		case WM_LBUTTONDOWN:
		case WM_LBUTTONUP:
		case WM_LBUTTONDBLCLK:
		case WM_SETCURSOR:
			return true;
		default:
			return false;
		}
	}
	/*
	//=====================================================================================
	*/
	void main_gui_c::MainWndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
	{
		switch (uMsg)
		{
		case WM_LBUTTONDOWN:
			virtual_keys[VK_LBUTTON].key = true;
			break;

		case WM_LBUTTONUP:
			virtual_keys[VK_LBUTTON].key = false;
			break;

		case WM_RBUTTONDOWN:
			virtual_keys[VK_RBUTTON].key = true;
			break;

		case WM_RBUTTONUP:
			virtual_keys[VK_RBUTTON].key = false;
			break;

		case WM_KEYDOWN:
			virtual_keys[wParam].key = true;
			break;

		case WM_KEYUP:
			virtual_keys[wParam].key = false;
			break;

		case WM_MOUSEWHEEL:
			host.forge_mode_dist += std::stcast<std::float_t>(GET_WHEEL_DELTA_WPARAM(wParam));
			break;
		}

		if (get_key_press(VK_INSERT, false))
			show_window = !show_window;

		if (!show_window && !(structures::get_client_ui_active()->keyCatchers & 0x20))
		{
			hooks.is_talk_key_held = get_key_press(configs.voice_chat_hotkey.current.integer, true);

			if (functions::CL_IsLocalClientInGame())
				hooks.is_air_stuck = get_key_press(configs.air_stuck_hotkey.current.integer, true);

			if (get_key_press(configs.third_person_hotkey.current.integer, false))
				configs.third_person.current.enabled = !configs.third_person.current.enabled;

			if (get_key_press(configs.end_round_hotkey.current.integer, false))
				functions::end_round();

			if (get_key_press(configs.force_host_hotkey.current.integer, false))
				host.force_host();

			if (functions::CL_IsLocalClientInGame())
			{
				if (get_key_press(configs.toggle_god_mode.current.integer, false))
				{
					configs.toggle_god_mode.current.enabled = !configs.toggle_god_mode.current.enabled;

					if (functions::are_we_host())
						host.god_mode(exploits.get_our_client_num(), configs.toggle_god_mode.current.enabled);
					else
						exploits.god_mode(exploits.get_our_client_num(), configs.toggle_god_mode.current.enabled);
				}

				if (get_key_press(configs.toggle_no_clip.current.integer, false))
				{
					configs.toggle_no_clip.current.enabled = !configs.toggle_no_clip.current.enabled;

					if (functions::are_we_host())
						host.no_clip(exploits.get_our_client_num(), configs.toggle_no_clip.current.enabled);
					else
						exploits.no_clip(exploits.get_our_client_num(), configs.toggle_no_clip.current.enabled);
				}

				if (get_key_press(configs.toggle_ufo_mode.current.integer, false))
				{
					configs.toggle_ufo_mode.current.enabled = !configs.toggle_ufo_mode.current.enabled;

					if (functions::are_we_host())
						host.ufo_mode(exploits.get_our_client_num(), configs.toggle_ufo_mode.current.enabled);
					else
						exploits.ufo_mode(exploits.get_our_client_num(), configs.toggle_ufo_mode.current.enabled);
				}

				if (get_key_press(configs.toggle_freeze.current.integer, false))
				{
					configs.toggle_freeze.current.enabled = !configs.toggle_freeze.current.enabled;

					if (functions::are_we_host())
						host.freeze(exploits.get_our_client_num(), configs.toggle_freeze.current.enabled);
					else
						exploits.freeze(exploits.get_our_client_num(), configs.toggle_freeze.current.enabled);
				}

				if (get_key_press(configs.toggle_infinite_ammo.current.integer, false))
				{
					configs.toggle_infinite_ammo.current.enabled = !configs.toggle_infinite_ammo.current.enabled;

					if (functions::are_we_host())
						host.infinite_ammo(exploits.get_our_client_num(), configs.toggle_infinite_ammo.current.enabled);
					else
						exploits.infinite_ammo(exploits.get_our_client_num(), configs.toggle_infinite_ammo.current.enabled);
				}

				if (get_key_press(configs.toggle_invisibility.current.integer, false))
				{
					configs.toggle_invisibility.current.enabled = !configs.toggle_invisibility.current.enabled;

					if (functions::are_we_host())
						host.invisibility(exploits.get_our_client_num(), configs.toggle_invisibility.current.enabled);
					else
						exploits.invisibility(exploits.get_our_client_num(), configs.toggle_invisibility.current.enabled);
				}

				if (get_key_press(configs.toggle_super_speed.current.integer, false))
				{
					configs.toggle_super_speed.current.enabled = !configs.toggle_super_speed.current.enabled;

					if (functions::are_we_host())
						host.super_speed(exploits.get_our_client_num(), configs.toggle_super_speed.current.enabled);
					else
						exploits.super_speed(exploits.get_our_client_num(), configs.toggle_super_speed.current.enabled);
				}

				if (get_key_press(configs.toggle_akimbo_weapons.current.integer, false))
				{
					configs.toggle_akimbo_weapons.current.enabled = !configs.toggle_akimbo_weapons.current.enabled;

					if (functions::are_we_host())
						host.akimbo_weapons(exploits.get_our_client_num(), configs.toggle_akimbo_weapons.current.enabled);
					else
						exploits.akimbo_weapons(exploits.get_our_client_num(), configs.toggle_akimbo_weapons.current.enabled);
				}
			}
		}

		niggerware::utils::memory::write(offsets::mouse_input, !show_window);
	}
	/*
	//=====================================================================================
	*/
	void main_gui_c::EndScene(IDirect3DDevice9* pDevice)
	{
		if (!initialized)
		{
			setup_imgui();
		}

		else
		{
			update_colors();
			draw_main_gui();
			process_lobby();
		}
	}
	/*
	//=====================================================================================
	*/
	LRESULT WINAPI MainWndProc_h(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
	{
		main_gui.MainWndProc(hWnd, uMsg, wParam, lParam);

		if (auto should_ignore{ ImGui_ImplWin32_WndProcHandler(hWnd, uMsg, wParam, lParam) || main_gui.should_ignore_msg(uMsg) }; should_ignore && main_gui.show_window)
		{
			return TRUE;
		}

		return CallWindowProc(MainWndProc_o, hWnd, uMsg, wParam, lParam);
	}
	/*
	//=====================================================================================
	*/
	HRESULT WINAPI EndScene_h(IDirect3DDevice9* pDevice)
	{
		auto result = EndScene_o(pDevice);

		if (configs.hide_from_obs.current.enabled)
		{
			if (niggerware::utils::memory::is_address_within_module(niggerware::utils::memory::return_address(), "GameOverlayRenderer.dll"))
			{
				main_gui.EndScene(pDevice);
			}
		}

		else if (niggerware::utils::memory::is_address_within_module(niggerware::utils::memory::return_address()))
		{
			main_gui.EndScene(pDevice);
		}

		return result;
	}
	/*
	//=====================================================================================
	*/
	HRESULT WINAPI Reset_h(IDirect3DDevice9* pDevice, D3DPRESENT_PARAMETERS* pPresentationParameters)
	{
		ImGui_ImplDX9_InvalidateDeviceObjects();
		auto result = Reset_o(pDevice, pPresentationParameters);
		ImGui_ImplDX9_CreateDeviceObjects();

		return result;
	}
}

//=====================================================================================