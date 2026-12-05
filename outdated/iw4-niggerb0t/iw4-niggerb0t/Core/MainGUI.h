//=====================================================================================

#pragma once

#include "Engine/Engine.hpp"

//=====================================================================================

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

//=====================================================================================

namespace iw4
{
	constexpr auto max_virtual_keys = 0x100;

	LRESULT WINAPI MainWndProc_h(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
	typedef decltype(MainWndProc_h)* MainWndProc_t;
	extern MainWndProc_t MainWndProc_o;

	HRESULT WINAPI EndScene_h(IDirect3DDevice9* pDevice);
	typedef decltype(EndScene_h)* EndScene_t;
	extern EndScene_t EndScene_o;

	HRESULT WINAPI Reset_h(IDirect3DDevice9* pDevice, D3DPRESENT_PARAMETERS* pPresentationParameters);
	typedef decltype(Reset_h)* Reset_t;
	extern Reset_t Reset_o;

	class main_gui_c
	{
	public:

		void init();
		void free();

		bool initialized, show_window;

		struct text_buffers_s
		{
			char kill_spam_message[1024] = { 0 };
			char mock_chat_message[1024] = { 0 };
			char change_name[32] = { 0 };
			char spoof_steam_id[20] = { 0 };
			char spoof_ip_address[16] = { 0 };
			char anti_exploit_message[1024] = { 0 };
			char auto_tea_bag_message[1024] = { 0 };
			char cbuf_add_text[1024] = { 0 };
			char cl_add_reliable_command[1024] = { 0 };
			char sv_game_send_server_command[1024] = { 0 };
		} text_buffers;

		ImFont* tahoma, *bank_gothic_pro_light, *eurostile_extended;
		std::float_t scaling_factor = 1.0f, tahoma_size = 13.0f, bank_gothic_pro_light_size = 14.0f, eurostile_extended_size = 18.0f;

		struct virtual_keys_s
		{
			bool key, down, up;
		} virtual_keys[max_virtual_keys];

		HWND window_handle;

		IDirect3DDevice9* render_device;
		IDirect3DPixelShader9* fill_shader;

		IDirect3DTexture9* axis_visible_texture;
		IDirect3DTexture9* axis_occluded_texture;
		IDirect3DTexture9* allies_visible_texture;
		IDirect3DTexture9* allies_occluded_texture;
		IDirect3DTexture9* view_model_visible_texture;
		IDirect3DTexture9* view_model_occluded_texture;
		IDirect3DTexture9* weapons_visible_texture;
		IDirect3DTexture9* weapons_occluded_texture;

		template <class type>
		void safe_release(type** classptr)
		{
			if (*classptr)
			{
				(*classptr)->Release();
				*classptr = nullptr;
			}
		}

		ImVec2 get_view_port();

		void setup_imgui();
		void invalidate();
		void create_shader(IDirect3DDevice9* device, IDirect3DPixelShader9** shader);
		void set_texture_color(IDirect3DTexture9** texture, std::uint32_t color);
		void update_colors();
		void process_lobby();
		void draw_main_gui();
		void draw_toast_popups();
		void draw_color_picker(configs_c::cvar_s* cvar, bool alpha);
		bool get_key_press(std::int32_t index, bool immediate);
		bool should_ignore_msg(UINT uMsg);

		void MainWndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
		void EndScene(IDirect3DDevice9* pDevice);
	};

	extern main_gui_c main_gui;
}

//=====================================================================================
