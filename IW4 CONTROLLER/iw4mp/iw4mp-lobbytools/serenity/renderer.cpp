#include <pch.h>
#include "renderer.h"

#include "imgui/imgui_impl_dx9.h"
#include "imgui/imgui_impl_win32.h"

// Declared, not defined, in imgui_impl_win32.h -- its own header comment
// says to copy this line rather than pull in <windows.h> from a header that
// doesn't otherwise need it. Our pch.h already brings in <windows.h>, so
// this is just the forward declaration the .h intentionally omits.
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

namespace
{
	utils::detour end_scene_hook;
	utils::detour reset_hook;

	bool imguiInitialized = false;
	HWND gameWindow = nullptr;
	WNDPROC originalWndProc = nullptr;
	bool menuOpen = false;

	// Set once at startup: true if this DLL LOST the render-hook ownership
	// race (see ClaimRenderHookOwnership) and registered with whichever
	// other mod in this family won it instead of hooking EndScene/Reset/
	// WndProc itself. When true, none of end_scene_hook/reset_hook/
	// originalWndProc above are ever touched -- EndSceneHook/ResetHook/
	// WndProcHook below are simply never installed, and
	// HostFrameCallback/HostResetCallback/HostWndProcCallback (also below)
	// do the equivalent work instead, driven by the winning mod's own
	// hooks. When false, this DLL WON the race (or is running standalone,
	// with no other mod in this family injected) and owns the real
	// EndScene/Reset/WndProc hooks itself.
	bool usingHostHooks = false;

	// Mirrors the main iw4mp project's own g_externalFrameHooks/
	// g_externalResetHooks/g_externalWndProcHooks -- populated by
	// IW4MPLOBBY_RegisterFrameHook/ResetHook/WndProcHook (see renderer.h)
	// when THIS mod wins the render-hook ownership race and some other
	// mod registers with it instead. Only ever dispatched from this DLL's
	// own EndSceneHook/ResetHook/WndProcHook below (the owner path) --
	// never touched while usingHostHooks is true, since a guest has
	// nothing of its own to dispatch to.
	std::vector<void(__cdecl*)(IDirect3DDevice9*, HWND)> g_externalFrameHooks;
	std::vector<void(__cdecl*)(bool)> g_externalResetHooks;
	std::vector<bool(__cdecl*)(HWND, UINT, WPARAM, LPARAM)> g_externalWndProcHooks;

	struct DeviceVTable
	{
		void* endScene;
		void* reset;
	};

	// Creates a throwaway, invisible D3D9 device purely to read EndScene's
	// (vtable slot 42) and Reset's (slot 16, both fixed by the public D3D9
	// ABI, not something specific to this game) real function addresses --
	// see renderer.h for why this needs no game-specific device pointer at
	// all. Everything created here (the dummy window class/window, the
	// IDirect3D9 object, and the dummy device itself) is released again
	// before returning; leaking any of them would be a real, permanent
	// per-injection resource leak (a stray top-level window, a COM object
	// each holding onto GPU/driver resources) for the life of the host
	// process, not just a theoretical one.
	bool GetDeviceVTable(DeviceVTable& out)
	{
		WNDCLASSEXA wc{};
		wc.cbSize = sizeof(wc);
		wc.lpfnWndProc = DefWindowProcA;
		wc.hInstance = GetModuleHandleA(nullptr);
		wc.lpszClassName = "iw4mplobbytools_dummy_d3d9_wndclass";

		if (!RegisterClassExA(&wc))
		{
			printf("[renderer] RegisterClassExA failed, error=%lu\n", GetLastError());
			return false;
		}

		// WS_POPUP (no title bar/borders) rather than WS_OVERLAPPEDWINDOW --
		// a 1x1 *outer* window with WS_OVERLAPPEDWINDOW's title bar and
		// borders subtracted can clip to a 0x0 *client* rect, and
		// D3DPRESENT_PARAMETERS::BackBufferWidth/Height explicitly set below
		// removes any dependency on that client rect anyway, but there's no
		// reason to leave the window styled in a way that fights it.
		const auto hwnd = CreateWindowExA(0, wc.lpszClassName, "", WS_POPUP,
			0, 0, 1, 1, nullptr, nullptr, wc.hInstance, nullptr);
		if (!hwnd)
		{
			printf("[renderer] CreateWindowExA failed, error=%lu\n", GetLastError());
			UnregisterClassA(wc.lpszClassName, wc.hInstance);
			return false;
		}

		auto result = false;
		auto* const d3d9 = Direct3DCreate9(D3D_SDK_VERSION);
		if (d3d9)
		{
			D3DPRESENT_PARAMETERS pp{};
			pp.Windowed = TRUE;
			pp.SwapEffect = D3DSWAPEFFECT_DISCARD;
			pp.BackBufferFormat = D3DFMT_UNKNOWN;
			pp.BackBufferWidth = 1;
			pp.BackBufferHeight = 1;
			pp.hDeviceWindow = hwnd;

			IDirect3DDevice9* device = nullptr;
			const auto hr = d3d9->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, hwnd,
				D3DCREATE_SOFTWARE_VERTEXPROCESSING, &pp, &device);

			if (SUCCEEDED(hr) && device)
			{
				auto* const vtable = *reinterpret_cast<void***>(device);
				out.endScene = vtable[42];
				out.reset = vtable[16];
				result = true;

				printf("[renderer] dummy device created, EndScene=%p Reset=%p\n", out.endScene, out.reset);

				device->Release();
			}
			else
			{
				printf("[renderer] IDirect3D9::CreateDevice failed, hr=0x%08lX\n", static_cast<unsigned long>(hr));
			}

			d3d9->Release();
		}
		else
		{
			printf("[renderer] Direct3DCreate9 failed\n");
		}

		DestroyWindow(hwnd);
		UnregisterClassA(wc.lpszClassName, wc.hInstance);

		return result;
	}

	void ToggleMenuOnInsert()
	{
		static auto insertWasDown = false;
		const auto insertDown = (GetAsyncKeyState(VK_INSERT) & 0x8000) != 0;
		if (insertDown && !insertWasDown)
		{
			menuOpen = !menuOpen;
			ImGui::GetIO().MouseDrawCursor = menuOpen;
		}
		insertWasDown = insertDown;
	}

	// Shared between standalone WndProcHook below (this DLL's own
	// SetWindowLongPtrA hook) and, in cooperative mode, the callback
	// registered with iw4mp's IW4MP_RegisterWndProcHook -- same ImGui
	// input routing and menu-swallow behavior either way, just driven by
	// a different owner. Returns true if the message was handled/
	// swallowed and should not be forwarded any further.
	bool HandleWndProcMessage(const HWND hwnd, const UINT msg, const WPARAM wParam, const LPARAM lParam)
	{
		if (imguiInitialized)
		{
			ImGui_ImplWin32_WndProcHandler(hwnd, msg, wParam, lParam);

			// Swallow input while the menu is open so it doesn't also reach
			// the game.
			if (menuOpen)
			{
				return true;
			}
		}

		return false;
	}

	LRESULT CALLBACK WndProcHook(const HWND hwnd, const UINT msg, const WPARAM wParam, const LPARAM lParam)
	{
		if (HandleWndProcMessage(hwnd, msg, wParam, lParam))
		{
			return TRUE;
		}

		// Give every externally-registered mod (see
		// IW4MPLOBBY_RegisterWndProcHook) a chance to handle/swallow this
		// message next, before it's forwarded to the real game WndProc.
		for (const auto callback : g_externalWndProcHooks)
		{
			if (callback && callback(hwnd, msg, wParam, lParam))
			{
				return TRUE;
			}
		}

		// Explicit ANSI variant to match RegisterClassExA/SetWindowLongPtrA
		// above -- the project builds with CharacterSet=Unicode, so the
		// unsuffixed CallWindowProc would resolve to CallWindowProcW, and
		// mixing that with an ANSI-registered window can mis-decode
		// character-carrying messages (WM_CHAR and friends) passed through
		// to the real game WndProc.
		return CallWindowProcA(originalWndProc, hwnd, msg, wParam, lParam);
	}

	void SetupFonts(ImGuiIO& io)
	{
		static const ImWchar ranges[] =
		{
			0x0020, 0x00FF, // Basic Latin + Latin-1 Supplement
			0x2190, 0x21FF, // Arrows
			0x25A0, 0x27BF, // Geometric Shapes, Misc Symbols, Dingbats
			0,
		};

		if (!io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\segoeui.ttf", 18.0f, nullptr, ranges))
		{
			io.Fonts->AddFontDefault();
		}
	}

	void SetupStyle()
	{
		ImGui::StyleColorsDark();

		// Metrics match the main iw4mp project's "Serenity Controller"
		// panel (iw4mp/serenity/renderer.cpp) exactly -- GrabMinSize/
		// FrameRounding=0 in particular is a deliberate flat-frame look
		// that project uses, not an oversight here.
		auto& style = ImGui::GetStyle();
		style.GrabMinSize = 0.0f;
		style.GrabRounding = 0.f;
		style.WindowRounding = 9.0f;
		style.ChildRounding = 6.0f;
		style.FrameRounding = 0.0f;
		style.PopupRounding = 4.0f;
		style.ScrollbarRounding = 8.0f;
		style.GrabRounding = 4.0f;
		style.TabRounding = 4.0f;
		style.WindowPadding = ImVec2(14.0f, 14.0f);
		style.FramePadding = ImVec2(8.0f, 5.0f);
		style.ItemSpacing = ImVec2(10.0f, 8.0f);
		style.WindowBorderSize = 1.0f;
		style.PopupBorderSize = 1.0f;

		ImVec4 accent(0.20f, 0.78f, 0.85f, 1.00f);
		ImVec4 accentHover(0.32f, 0.88f, 0.95f, 1.00f);
		ImVec4 accentActive(0.15f, 0.68f, 0.75f, 1.00f);
		ImVec4 offGrey(0.28f, 0.31f, 0.35f, 1.00f);

		auto* colors = style.Colors;
		colors[ImGuiCol_WindowBg] = ImVec4(0.07f, 0.08f, 0.10f, 0.98f);
		colors[ImGuiCol_ChildBg] = ImVec4(0.09f, 0.10f, 0.12f, 1.00f);
		colors[ImGuiCol_PopupBg] = ImVec4(0.07f, 0.08f, 0.10f, 0.98f);
		colors[ImGuiCol_Border] = ImVec4(0.20f, 0.22f, 0.26f, 1.00f);
		colors[ImGuiCol_TitleBg] = ImVec4(0.05f, 0.06f, 0.08f, 1.00f);
		colors[ImGuiCol_TitleBgActive] = ImVec4(0.09f, 0.11f, 0.14f, 1.00f);
		colors[ImGuiCol_FrameBg] = ImVec4(0.13f, 0.15f, 0.18f, 1.00f);
		colors[ImGuiCol_FrameBgHovered] = ImVec4(0.17f, 0.20f, 0.24f, 1.00f);
		colors[ImGuiCol_FrameBgActive] = accentActive;
		colors[ImGuiCol_CheckBoxBgOn] = accent;
		colors[ImGuiCol_CheckBoxBgOnHovered] = accentHover;
		colors[ImGuiCol_CheckBoxBgOff] = offGrey;
		colors[ImGuiCol_CheckBoxBgOffHovered] = ImVec4(0.35f, 0.38f, 0.42f, 1.00f);
		colors[ImGuiCol_CheckBoxCircle] = ImVec4(1.00f, 1.00f, 1.00f, 1.00f);
		colors[ImGuiCol_SliderGrab] = accent;
		colors[ImGuiCol_SliderGrabActive] = accentHover;
		colors[ImGuiCol_Button] = ImVec4(0.15f, 0.18f, 0.21f, 1.00f);
		colors[ImGuiCol_ButtonHovered] = accentHover;
		colors[ImGuiCol_ButtonActive] = accentActive;
		colors[ImGuiCol_Header] = accentActive;
		colors[ImGuiCol_HeaderHovered] = accentHover;
		colors[ImGuiCol_HeaderActive] = accent;
		colors[ImGuiCol_Separator] = ImVec4(0.22f, 0.25f, 0.29f, 1.00f);
		colors[ImGuiCol_Tab] = ImVec4(0.11f, 0.13f, 0.16f, 1.00f);
		colors[ImGuiCol_TabHovered] = accentHover;
		colors[ImGuiCol_TabActive] = accentActive;
		colors[ImGuiCol_TabUnfocused] = colors[ImGuiCol_Tab];
		colors[ImGuiCol_TabUnfocusedActive] = ImVec4(0.12f, 0.42f, 0.46f, 1.00f);
		colors[ImGuiCol_ScrollbarGrab] = offGrey;
		colors[ImGuiCol_ScrollbarGrabHovered] = accentHover;
		colors[ImGuiCol_ScrollbarGrabActive] = accentActive;
		colors[ImGuiCol_TextSelectedBg] = ImVec4(accent.x, accent.y, accent.z, 0.35f);
	}

	// Shared between standalone EndSceneHook below and, in cooperative
	// mode, HostFrameCallback (registered with iw4mp's
	// IW4MP_RegisterFrameHook). `hookWndProcOurselves` is false in
	// cooperative mode: iw4mp already owns the one real WndProc hook, and
	// routes messages to this DLL via HandleWndProcMessage/
	// HostWndProcCallback instead, so installing a second
	// SetWindowLongPtrA subclass here would just be a redundant, unused
	// hook.
	void EnsureImGuiInitialized(IDirect3DDevice9* device, HWND window, bool hookWndProcOurselves)
	{
		if (imguiInitialized || !window)
		{
			return;
		}

		gameWindow = window;

		ImGui::CreateContext();
		ImGuiIO& io = ImGui::GetIO();
		io.IniFilename = nullptr; // no imgui.ini written to disk

		SetupFonts(io);
		SetupStyle();

		ImGui_ImplWin32_Init(gameWindow);
		ImGui_ImplDX9_Init(device);

		if (hookWndProcOurselves)
		{
			originalWndProc = reinterpret_cast<WNDPROC>(
				SetWindowLongPtrA(gameWindow, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&WndProcHook)));
		}

		imguiInitialized = true;

		printf("[renderer] ImGui initialized, hwnd=%p device=%p\n", static_cast<void*>(gameWindow), static_cast<void*>(device));
	}

	// Shared between standalone EndSceneHook below and HostFrameCallback --
	// draws this mod's own ImGui frame. Assumes EnsureImGuiInitialized has
	// already succeeded (imguiInitialized is true); callers check that
	// themselves since standalone mode also needs to know whether to still
	// invoke the real EndScene.
	void DrawFrame()
	{
		ToggleMenuOnInsert();

		ImGui_ImplDX9_NewFrame();
		ImGui_ImplWin32_NewFrame();
		ImGui::NewFrame();

		if (menuOpen)
		{
			Renderer::DrawUI();
		}

		ImGui::Render();
		ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());
	}

	HRESULT STDMETHODCALLTYPE EndSceneHook(IDirect3DDevice9* device)
	{
		if (!imguiInitialized)
		{
			D3DDEVICE_CREATION_PARAMETERS params{};
			HWND const window = SUCCEEDED(device->GetCreationParameters(&params)) ? params.hFocusWindow : nullptr;
			EnsureImGuiInitialized(device, window, /*hookWndProcOurselves=*/true);

			if (!imguiInitialized)
			{
				return end_scene_hook.invoke<HRESULT>(device);
			}
		}

		DrawFrame();

		// Give every externally-registered mod (see
		// IW4MPLOBBY_RegisterFrameHook) a chance to draw its own overlay on
		// this same real frame, after this mod's own ImGui::Render() has
		// already finished.
		for (const auto callback : g_externalFrameHooks)
		{
			if (callback)
			{
				callback(device, gameWindow);
			}
		}

		return end_scene_hook.invoke<HRESULT>(device);
	}

	// Registered with whichever other mod won the render-hook ownership
	// race when this DLL loses it (see usingHostHooks) -- called by that
	// mod's own already-hooked EndScene once per real frame, with the
	// same device/window it resolved. Equivalent to EndSceneHook above
	// minus ever touching end_scene_hook/the real EndScene call itself,
	// which the owner already did.
	void __cdecl HostFrameCallback(IDirect3DDevice9* device, HWND window)
	{
		EnsureImGuiInitialized(device, window, /*hookWndProcOurselves=*/false);

		if (!imguiInitialized)
		{
			return;
		}

		DrawFrame();

		for (const auto callback : g_externalFrameHooks)
		{
			if (callback)
			{
				callback(device, gameWindow);
			}
		}
	}

	// Shared between standalone ResetHook below and, in cooperative mode,
	// HostResetCallback -- both directions of D3D9's mandatory Invalidate/
	// Create pairing around Reset() for any non-D3DPOOL_MANAGED resource
	// (ImGui's font texture and vertex/index buffers). See the reference
	// project's hkReset for why skipping this pairing is the single most
	// common bug in D3D9 ImGui integrations.
	void InvalidateDeviceObjectsIfInitialized()
	{
		if (imguiInitialized)
		{
			ImGui_ImplDX9_InvalidateDeviceObjects();
		}
	}

	void CreateDeviceObjectsIfInitialized()
	{
		if (imguiInitialized)
		{
			ImGui_ImplDX9_CreateDeviceObjects();
		}
	}

	HRESULT STDMETHODCALLTYPE ResetHook(IDirect3DDevice9* device, D3DPRESENT_PARAMETERS* presentParams)
	{
		InvalidateDeviceObjectsIfInitialized();

		for (const auto callback : g_externalResetHooks)
		{
			if (callback)
			{
				callback(true);
			}
		}

		const auto result = reset_hook.invoke<HRESULT>(device, presentParams);

		if (SUCCEEDED(result))
		{
			CreateDeviceObjectsIfInitialized();

			for (const auto callback : g_externalResetHooks)
			{
				if (callback)
				{
					callback(false);
				}
			}
		}

		return result;
	}

	// Registered with whichever other mod won the render-hook ownership
	// race when this DLL loses it -- called by that mod's own already-
	// hooked Reset around the real Reset() call, before=true immediately
	// before it and before=false immediately after it succeeds, matching
	// ResetHook's own pairing above exactly.
	void __cdecl HostResetCallback(bool before)
	{
		if (before)
		{
			InvalidateDeviceObjectsIfInitialized();
		}
		else
		{
			CreateDeviceObjectsIfInitialized();
		}
	}

	// Registered with whichever other mod won the render-hook ownership
	// race when this DLL loses it -- called by that mod's own already-
	// hooked WndProc for every message, after its own ImGui/menu handling.
	bool __cdecl HostWndProcCallback(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
	{
		return HandleWndProcMessage(hwnd, msg, wParam, lParam);
	}

	void DvarCheckbox(const char* label, Dvar::Var var, const char* tooltip = nullptr)
	{
		auto value = var.get<bool>();
		if (ImGui::Checkbox(label, &value))
		{
			var.set(value);
		}
		if (tooltip && ImGui::IsItemHovered())
		{
			ImGui::SetTooltip("%s", tooltip);
		}
	}

	void DvarSliderFloat(const char* label, Dvar::Var var, const float min, const float max, const char* tooltip = nullptr, const char* format = "%.3f")
	{
		auto value = var.get<float>();
		if (ImGui::SliderFloat(label, &value, min, max, format))
		{
			var.set(value);
		}
		if (tooltip && ImGui::IsItemHovered())
		{
			ImGui::SetTooltip("%s", tooltip);
		}
	}

	void DvarSliderInt(const char* label, Dvar::Var var, const int min, const int max, const char* tooltip = nullptr)
	{
		auto value = var.get<int>();
		if (ImGui::SliderInt(label, &value, min, max))
		{
			var.set(value);
		}
		if (tooltip && ImGui::IsItemHovered())
		{
			ImGui::SetTooltip("%s", tooltip);
		}
	}

	// Plain sub-heading within a CollapsingHeader group, e.g. "Player Count"
	// -- matches the main iw4mp project's own SubLabel exactly (see
	// iw4mp/serenity/renderer.cpp). No icon/color dressing: this is a
	// settings panel, not a splash screen.
	void SubLabel(const char* text)
	{
		ImGui::TextDisabled("%s", text);
	}

	// Real, live state (this session's own already-proven g_svsClientCount
	// signal -- see chat.cpp's IsHost, which this mirrors) rather than
	// anything sv_running-based. Duplicated as a one-liner here instead of
	// exposing chat::IsHost() through a header, since it's cheap and this
	// is the only other place that needs it.
	bool IsHosting()
	{
		const auto* const count = g_svsClientCount.get();
		return count && *count > 0;
	}

	// String-valued dvar combo box (e.g. g_gametype) -- options is a
	// fixed list of candidate values; falls back to showing the dvar's
	// actual current string (even if it isn't one of options) rather
	// than silently mismatching the display.
	void DvarCombo(const char* label, const char* dvarName, const char* const* options, int optionCount, const char* tooltip = nullptr)
	{
		const dvar_t* const dvar = Dvar_FindVar(dvarName);
		const char* current = (dvar && dvar->current.string) ? dvar->current.string : "";

		if (ImGui::BeginCombo(label, current))
		{
			for (int i = 0; i < optionCount; ++i)
			{
				const bool selected = strcmp(current, options[i]) == 0;
				if (ImGui::Selectable(options[i], selected))
				{
					Dvar_SetStringByName(dvarName, options[i]);
				}
				if (selected)
				{
					ImGui::SetItemDefaultFocus();
				}
			}
			ImGui::EndCombo();
		}
		if (tooltip && ImGui::IsItemHovered())
		{
			ImGui::SetTooltip("%s", tooltip);
		}
	}

	// Not backed by a real dvar -- MW2 has no "force host" dvar in this
	// binary (checked; doesn't exist), since forcing host is a
	// matchmaking-level behavior, not a simple setting. Placeholder UI
	// state until that's actually implemented.
	bool g_forceHostPlaceholder = false;
	int maxplayers, minplayers;
}

void Renderer::DrawUI()
{
	// Fixed width, free height, matching the main iw4mp project's own
	// "Serenity Controller" panel exactly: SetNextWindowSizeConstraints
	// with min==max on width pins it while leaving height unconstrained,
	// so AlwaysAutoResize still recomputes height every frame as
	// CollapsingHeader sections open/close -- NoResize on top removes the
	// drag-to-resize grip that would otherwise fight that auto-sizing.
	constexpr auto kWindowWidth = 420.0f;
	ImGui::SetNextWindowSizeConstraints(ImVec2(kWindowWidth, 0.0f), ImVec2(kWindowWidth, (std::numeric_limits<float>::max)()));
	ImGui::Begin("Serenity Lobby Tools", nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoResize);

	const auto hosting = IsHosting();
	ImGui::TextColored(hosting ? ImVec4(0.30f, 0.85f, 0.35f, 1.00f) : ImVec4(0.70f, 0.25f, 0.25f, 1.00f), "\xE2\x97\x8F");
	ImGui::SameLine();
	ImGui::TextDisabled(hosting ? "You Are Host" : "You Are Not Host");

	ImGui::Separator();

	ImGui::Indent();
	ImGui::Checkbox("Force Host", &Dvar_FindVar("force_host")->current.enabled);

	ImGui::Spacing();
	SubLabel("Player Count");
	if (ImGui::SliderInt("Min Players", &minplayers, 1, 18))
	{
		if (Dvar_FindVar("force_host")->current.enabled)
		{
			scheduler::loop([]()
				{
					Dvar_FindVar("party_minplayers")->current.integer = minplayers;
				}, scheduler::pipeline::async, 10ms);
		}
	}
	if (ImGui::SliderInt("Max Players", &maxplayers, 1, 18))
	{
		if (Dvar_FindVar("force_host")->current.enabled)
		{
			scheduler::loop([]()
				{
					Dvar_FindVar("party_maxplayers")->current.integer = maxplayers;
				}, scheduler::pipeline::async, 10ms);
		}
	}

	ImGui::Unindent();

	if (ImGui::CollapsingHeader("Client"))
	{
		ImGui::Indent();

		SubLabel("Performance");
		DvarSliderInt("Max FPS", Dvar::Var("com_maxfps"), 0, 333);

		ImGui::Spacing();
		SubLabel("View");
		DvarSliderFloat("Field of View", Dvar::Var("cg_fov"), 65.f, 80.f, nullptr, "%.0f");

		ImGui::Unindent();
	}

	if (ImGui::CollapsingHeader("Players List"))
	{
		ImGui::Indent();
		for(int i = 0; i < 17; i++)
		{
			gentity_s* const ent = &g_entities.get()[i];
			if (ent->client && ent->client->sess.connected == CON_CONNECTED)
			{
				char buf[100];
				snprintf(buf, sizeof(buf), "%s##player%d", ent->client->sess.cs.name, i);

				ImGui::Selectable(buf);

				char popupId[24];
				snprintf(popupId, sizeof(popupId), "player_ctx_%d", i);
				if (ImGui::IsItemClicked(1))
				{
					ImGui::OpenPopup(popupId);
				}

				if (ImGui::BeginPopup(popupId))
				{
					ImGui::TextDisabled("%s", ent->client->sess.cs.name);
					ImGui::Separator();

					if (ImGui::MenuItem("Toggle AFK Protection"))
						afk::Toggle(ent);

					if (ImGui::MenuItem("Copy Real Steam64 ID"))
					{
						char steamIdBuf[32];
						snprintf(steamIdBuf, sizeof(steamIdBuf), "%llu", steamauth::GetRealSteamId(i));
						ImGui::SetClipboardText(steamIdBuf);
					}

					if (ImGui::BeginMenu("Give Killstreak"))
					{
						static const std::pair<const char*, const char*> kStreaks[] = {
							{ "UAV", "uav" },
							{ "Care Package", "airdrop" },
							{ "Predator Missile", "predator_missile" },
							{ "Precision Airstrike", "precision_airstrike" },
							{ "Sentry Gun", "sentry" },
							{ "EMP", "emp" },
							{ "AC-130", "ac130" },
						};
						for (const auto& [display, streakName] : kStreaks)
						{
							if (ImGui::MenuItem(display))
							{
								gscr::givekillstreak(ent, streakName);
							}
						}
						ImGui::EndMenu();
					}

					ImGui::Separator();
					if (ImGui::MenuItem("Kick"))
					{
						gscr::DropClient(i, "Kicked by host", true);
					}
					if (ImGui::MenuItem("Ban Steam64 ID"))
					{
						gscr::DropClient(i, "Kicked by host", true);
					}

					ImGui::EndPopup();
				}
			}
		}
		ImGui::Unindent();
	}

	ImGui::End();
}

	using RegisterFrameHookFn = void(__cdecl*)(void(__cdecl*)(IDirect3DDevice9*, HWND));
	using RegisterResetHookFn = void(__cdecl*)(void(__cdecl*)(bool));
	using RegisterWndProcHookFn = void(__cdecl*)(bool(__cdecl*)(HWND, UINT, WPARAM, LPARAM));

	// A single named mutex, shared by every mod in this family (currently
	// iw4mp and iw4mp-lobbytools) that hooks the game's own D3D9 EndScene/
	// Reset/WndProc, arbitrates which ONE of them actually installs those
	// hooks when more than one is injected into the same process --
	// whichever mod's CreateMutexA call for this name executes first
	// "wins" (GetLastError() != ERROR_ALREADY_EXISTS) regardless of
	// injection order, since each mod's own startup timing (its own
	// scheduler::once(pipeline::async) callback) isn't otherwise
	// synchronized with the other mod's at all. Must be the exact same
	// name the main iw4mp project's own ClaimRenderHookOwnership uses
	// (renderer.cpp there) -- this is how the two sides of the race
	// actually contend for the same kernel object. The mutex handle is
	// deliberately never closed -- it just needs to keep existing as a
	// process-lifetime ownership marker; Windows reclaims it
	// automatically when the process exits.
	bool ClaimRenderHookOwnership()
	{
		HANDLE const mutex = CreateMutexA(nullptr, FALSE, "iw4mp_serenity_render_hook_owner");
		if (!mutex)
		{
			printf("[renderer] CreateMutexA failed, error=%lu -- assuming ownership anyway\n", GetLastError());
			return true;
		}
		return GetLastError() != ERROR_ALREADY_EXISTS;
	}

	// Tries to find `moduleName` (the other known mod in this family)
	// already loaded with its own frame/reset/WndProc registration
	// exports, and if so registers this mod's Host*Callback functions
	// with it. Returns false if that module isn't loaded yet or doesn't
	// export the expected API (e.g. an older build without it) -- callers
	// retry, since the real owner (whichever mod won
	// ClaimRenderHookOwnership) may not have finished loading or exposing
	// itself yet even though the ownership race above already resolved.
	bool TryRegisterWithHost(const char* moduleName)
	{
		HMODULE const hostModule = GetModuleHandleA(moduleName);
		if (!hostModule)
		{
			return false;
		}

		auto* const registerFrameHook = reinterpret_cast<RegisterFrameHookFn>(GetProcAddress(hostModule, "IW4MP_RegisterFrameHook"));
		auto* const registerResetHook = reinterpret_cast<RegisterResetHookFn>(GetProcAddress(hostModule, "IW4MP_RegisterResetHook"));
		auto* const registerWndProcHook = reinterpret_cast<RegisterWndProcHookFn>(GetProcAddress(hostModule, "IW4MP_RegisterWndProcHook"));

		if (!registerFrameHook || !registerResetHook || !registerWndProcHook)
		{
			return false;
		}

		registerFrameHook(&HostFrameCallback);
		registerResetHook(&HostResetCallback);
		registerWndProcHook(&HostWndProcCallback);

		printf("[renderer] joined %s's render hook instead of installing our own\n", moduleName);
		return true;
	}

void IW4MPLOBBY_RegisterFrameHook(void(__cdecl* const callback)(IDirect3DDevice9*, HWND))
{
	if (callback)
	{
		g_externalFrameHooks.push_back(callback);
	}
}

void IW4MPLOBBY_RegisterResetHook(void(__cdecl* const callback)(bool))
{
	if (callback)
	{
		g_externalResetHooks.push_back(callback);
	}
}

void IW4MPLOBBY_RegisterWndProcHook(bool(__cdecl* const callback)(HWND, UINT, WPARAM, LPARAM))
{
	if (callback)
	{
		g_externalWndProcHooks.push_back(callback);
	}
}

namespace renderer
{
	class component final : public component_interface
	{
	public:
		void post_startup() override
		{
			Dvar_RegisterBool("force_host", false, 0, "Forces the local player to be the host of the lobby.");

			scheduler::once([]()
				{
					if (ClaimRenderHookOwnership())
					{
						DeviceVTable vtable{};
						if (!GetDeviceVTable(vtable))
						{
							printf("[renderer] GetDeviceVTable failed, hook not installed\n");
							return;
						}

						end_scene_hook.attach(vtable.endScene, &EndSceneHook);
						reset_hook.attach(vtable.reset, &ResetHook);

						printf("[renderer] EndScene/Reset hooks attached (this mod owns the render hook)\n");
						return;
					}

					// Lost the ownership race -- some other mod in this family
					// (currently only iw4mp) already claimed it. Poll briefly
					// for its registration exports: the winner may not have
					// finished loading/exposing itself yet even though the
					// mutex race above already resolved. Uses
					// scheduler::schedule's own bounded-retry mechanism (a
					// callback re-run every 50ms until it returns cond_end)
					// rather than a blocking Sleep loop here -- this whole
					// lambda runs synchronously inside task_pipeline::execute()
					// (scheduler.cpp), which holds that pipeline's lock and
					// calls every scheduled task's handler one at a time in a
					// single execute() call; a Sleep here would stall EVERY
					// other pipeline::async task in this mod for up to the
					// whole retry window, not just this one.
					usingHostHooks = true;
					const auto attemptsRemaining = std::make_shared<int>(100);
					scheduler::schedule([attemptsRemaining]() -> bool
						{
							if (TryRegisterWithHost("iw4mp.dll"))
							{
								return scheduler::cond_end;
							}

							if (--(*attemptsRemaining) <= 0)
							{
								usingHostHooks = false;
								printf("[renderer] lost the render-hook ownership race but couldn't find/join the owner -- no render hook installed\n");
								return scheduler::cond_end;
							}

							return scheduler::cond_continue;
						}, scheduler::pipeline::async, 50ms);
				}, scheduler::pipeline::async);
		}

		void pre_shutdown() override
		{
			end_scene_hook.leak();
			reset_hook.leak();
		}
	};
}

REGISTER_COMPONENT(renderer::component)
