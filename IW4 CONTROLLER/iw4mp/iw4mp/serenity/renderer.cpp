#include <pch.h>
#include "renderer.h"
#include "runtime_materials.h"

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
	bool settingsOpen = false;

	// See renderer.h's own extensive comment on IW4MP_RegisterFrameHook/
	// IW4MP_RegisterResetHook/IW4MP_RegisterWndProcHook for why this
	// exists at all -- lets iw4mp-lobbytools (or any other separately
	// injected mod) share this mod's own EndScene/Reset/WndProc hooks
	// instead of installing competing ones.
	std::vector<void(__cdecl*)(IDirect3DDevice9*, HWND)> g_externalFrameHooks;
	std::vector<void(__cdecl*)(bool)> g_externalResetHooks;
	std::vector<bool(__cdecl*)(HWND, UINT, WPARAM, LPARAM)> g_externalWndProcHooks;

	// Set by every DvarCheckbox/DvarSliderFloat/DvarSliderInt/DvarColor3
	// widget below (and the accent-color Reset button) when their
	// underlying ImGui call reports a change this frame, then drained once
	// at the end of DrawUI -- see Dvar::SaveVars/LoadVars's own comment
	// (dvar.h) for why persistence needs to be handled by this mod itself
	// rather than the engine (the native config auto-save path turned out
	// to be dead code in this retail build).
	bool settingsDirty = false;

	// Menu accent color. Not actually persisted by the engine despite the
	// DVAR_ARCHIVE flag set below -- see settingsDirty's comment just
	// above; this mod saves/loads it itself, the same as every gamepad
	// dvar. Kept local to renderer.cpp (rather than added to Gamepad,
	// where every other dvar in this project lives) since this is purely
	// a UI/appearance setting, not a gamepad one.
	Dvar::Var ui_accentColorR;
	Dvar::Var ui_accentColorG;
	Dvar::Var ui_accentColorB;

	// Small, separate persistence file from Gamepad's own
	// (gamepad_config.cfg) since these three dvars are owned here, not by
	// Gamepad -- see Dvar::SaveVars/LoadVars for the format and why this
	// mod needs its own persistence at all.
	void SaveUiDvars()
	{
		Dvar::Var* const dvars[]{ &ui_accentColorR, &ui_accentColorG, &ui_accentColorB };
		Dvar::SaveVars("ui_config.cfg", dvars, std::extent_v<decltype(dvars)>);
	}

	void LoadUiDvars()
	{
		Dvar::Var* const dvars[]{ &ui_accentColorR, &ui_accentColorG, &ui_accentColorB };
		Dvar::LoadVars("ui_config.cfg", dvars, std::extent_v<decltype(dvars)>);
	}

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
	// process, not just a theoretical one -- this is exactly the kind of
	// leak the reference project's own D3DHook::Hook() has, in a different
	// shape (see the note on GetSwapChain below).
	bool GetDeviceVTable(DeviceVTable& out)
	{
		WNDCLASSEXA wc{};
		wc.cbSize = sizeof(wc);
		wc.lpfnWndProc = DefWindowProcA;
		wc.hInstance = GetModuleHandleA(nullptr);
		wc.lpszClassName = "iw4mp_dummy_d3d9_wndclass";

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
		const auto insertDown = (GetAsyncKeyState(VK_F11) & 0x8000) != 0;
		if (insertDown && !insertWasDown)
		{
			menuOpen = !menuOpen;
			ImGui::GetIO().MouseDrawCursor = menuOpen;
		}
		insertWasDown = insertDown;
	}

	// Shared between standalone WndProcHook below (this mod's own
	// SetWindowLongPtrA hook, installed when this mod wins render-hook
	// ownership -- see ClaimRenderHookOwnership) and, when this mod loses
	// that race, HostWndProcCallback (registered with whichever other mod
	// won instead). Same ImGui input routing/menu-swallow behavior either
	// way, just driven by a different owner. Returns true if the message
	// was handled/swallowed and should not be forwarded any further.
	bool HandleWndProcMessage(const HWND hwnd, const UINT msg, const WPARAM wParam, const LPARAM lParam)
	{
		if (imguiInitialized)
		{
			ImGui_ImplWin32_WndProcHandler(hwnd, msg, wParam, lParam);

			// Swallow input while the menu is open so it doesn't also reach
			// the game (matches the reference's WndProc, which does the same
			// via MenuManager::MenuOpen).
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

		// Give every externally-registered mod (see IW4MP_RegisterWndProcHook)
		// a chance to handle/swallow this message next, before it's forwarded
		// to the real game WndProc -- same ordering as this mod's own
		// ImGui/menu handling just above.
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

	// Registered with whichever other mod won the render-hook ownership
	// race -- called by its own already-hooked WndProc for every message,
	// after its own ImGui/menu handling.
	bool __cdecl HostWndProcCallback(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
	{
		return HandleWndProcMessage(hwnd, msg, wParam, lParam);
	}

	void SetupFonts(ImGuiIO& io)
	{
		// Plain ASCII/Latin-1 -- DrawUI doesn't use any symbol/icon glyphs,
		// so there's no reason to bake extra Unicode blocks into the atlas.
		// `ranges` needs static storage regardless: ImFontAtlas keeps a
		// pointer to it rather than copying, and reads it when the atlas is
		// actually built on the first frame, not immediately here.
		static const ImWchar ranges[] =
		{
			0x0020, 0x00FF, // Basic Latin + Latin-1 Supplement
			0x2190, 0x21FF, // Arrows
			0x25A0, 0x27BF, // Geometric Shapes, Misc Symbols, Dingbats
			0,
		};

		// Segoe UI is the real Windows UI font -- present on every Windows
		// 10/11 install this game runs on, not a file this port ships or
		// downloads. Looks considerably better than ImGui's built-in bitmap
		// default. Falls back to that built-in font (always present, never
		// fails) if the machine genuinely doesn't have it, so the atlas is
		// never left empty.
		if (!io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\segoeui.ttf", 18.0f, nullptr, ranges))
		{
			io.Fonts->AddFontDefault();
		}
	}

	// The whole theme's accent family (Border/Header/Tab/Slider/Checkbox/
	// etc) all started life as hand-tuned tints of one base blue-purple,
	// (0.40, 0.40, 0.80) -- Retint re-derives a slot's color from whatever
	// the user's actually picked instead, preserving that slot's own
	// brightness/alpha *relative to* the original base (so HeaderHovered
	// stays brighter than Header, TabUnfocused stays dimmer than Tab, etc.)
	// rather than flattening every slot to one flat color.
	const ImVec4 kDefaultAccent(0.40f, 0.40f, 0.80f, 1.00f);

	ImVec4 Retint(const ImVec4& original, const ImVec4& accent)
	{
		const auto scale = [](const float o, const float base, const float a)
		{
			return base > 0.0f ? (std::min)(o / base * a, 1.0f) : o;
		};
		return ImVec4(
			scale(original.x, kDefaultAccent.x, accent.x),
			scale(original.y, kDefaultAccent.y, accent.y),
			scale(original.z, kDefaultAccent.z, accent.z),
			original.w);
	}

	// Re-derives every accent-tinted style color from the current
	// ui_accentColor* dvars. Always retints from the ORIGINAL hard-coded
	// palette below, never from style.Colors' current (possibly
	// already-retinted) value -- reading back an already-tinted color as
	// this call's "original" would compound/drift with every edit instead
	// of landing on the same result each time. Called once at init (from
	// SetupStyle) and again every time the color picker in DrawUI changes,
	// so edits preview live instead of requiring a reload.
	void ApplyAccentColor()
	{
		const ImVec4 accent(ui_accentColorR.get<float>(), ui_accentColorG.get<float>(), ui_accentColorB.get<float>(), 1.0f);
		auto* colors = ImGui::GetStyle().Colors;

		colors[ImGuiCol_Border] = Retint(ImVec4(0.40f, 0.40f, 0.80f, 0.40f), accent);
		colors[ImGuiCol_FrameBgHovered] = Retint(ImVec4(0.47f, 0.47f, 0.69f, 0.40f), accent);
		colors[ImGuiCol_FrameBgActive] = Retint(ImVec4(0.42f, 0.41f, 0.64f, 0.69f), accent);
		colors[ImGuiCol_TitleBg] = Retint(ImVec4(0.27f, 0.27f, 0.54f, 0.83f), accent);
		colors[ImGuiCol_TitleBgActive] = Retint(ImVec4(0.32f, 0.32f, 0.63f, 0.87f), accent);
		colors[ImGuiCol_TitleBgCollapsed] = Retint(ImVec4(0.40f, 0.40f, 0.80f, 0.20f), accent);
		colors[ImGuiCol_MenuBarBg] = Retint(ImVec4(0.40f, 0.40f, 0.55f, 0.80f), accent);
		colors[ImGuiCol_ScrollbarGrab] = Retint(ImVec4(0.40f, 0.40f, 0.80f, 0.30f), accent);
		colors[ImGuiCol_ScrollbarGrabHovered] = Retint(ImVec4(0.40f, 0.40f, 0.80f, 0.40f), accent);
		colors[ImGuiCol_ScrollbarGrabActive] = Retint(ImVec4(0.41f, 0.39f, 0.80f, 0.60f), accent);
		colors[ImGuiCol_CheckBoxBgOn] = Retint(ImVec4(0.25f, 0.23f, 0.58f, 0.60f), accent);
		colors[ImGuiCol_CheckBoxBgOnHovered] = Retint(ImVec4(0.25f, 0.24f, 0.58f, 0.60f), accent);
		colors[ImGuiCol_SliderGrab] = Retint(ImVec4(0.40f, 0.40f, 0.80f, 0.40f), accent);
		colors[ImGuiCol_SliderGrabActive] = Retint(ImVec4(0.41f, 0.39f, 0.80f, 0.60f), accent);
		colors[ImGuiCol_Button] = Retint(ImVec4(0.35f, 0.40f, 0.61f, 0.62f), accent);
		colors[ImGuiCol_ButtonHovered] = Retint(ImVec4(0.40f, 0.48f, 0.71f, 0.79f), accent);
		colors[ImGuiCol_ButtonActive] = Retint(ImVec4(0.46f, 0.54f, 0.80f, 1.00f), accent);
		colors[ImGuiCol_Header] = Retint(ImVec4(0.40f, 0.40f, 0.90f, 0.45f), accent);
		colors[ImGuiCol_HeaderHovered] = Retint(ImVec4(0.45f, 0.45f, 0.90f, 0.80f), accent);
		colors[ImGuiCol_HeaderActive] = Retint(ImVec4(0.53f, 0.53f, 0.87f, 0.80f), accent);
		colors[ImGuiCol_SeparatorHovered] = Retint(ImVec4(0.60f, 0.60f, 0.70f, 1.00f), accent);
		colors[ImGuiCol_SeparatorActive] = Retint(ImVec4(0.70f, 0.70f, 0.90f, 1.00f), accent);
		colors[ImGuiCol_ResizeGripHovered] = Retint(ImVec4(0.78f, 0.82f, 1.00f, 0.60f), accent);
		colors[ImGuiCol_ResizeGripActive] = Retint(ImVec4(0.78f, 0.82f, 1.00f, 0.90f), accent);
		colors[ImGuiCol_Tab] = Retint(ImVec4(0.34f, 0.34f, 0.68f, 0.79f), accent);
		colors[ImGuiCol_TabHovered] = Retint(ImVec4(0.45f, 0.45f, 0.90f, 0.80f), accent);
		colors[ImGuiCol_TabActive] = Retint(ImVec4(0.40f, 0.40f, 0.73f, 0.84f), accent);
		colors[ImGuiCol_TabUnfocused] = Retint(ImVec4(0.28f, 0.28f, 0.57f, 0.82f), accent);
		colors[ImGuiCol_TabUnfocusedActive] = Retint(ImVec4(0.35f, 0.35f, 0.65f, 0.84f), accent);
		colors[ImGuiCol_NavHighlight] = Retint(ImVec4(0.45f, 0.45f, 0.90f, 0.80f), accent);

		// Not retinted like the rest -- this is a flat selection-highlight
		// overlay, not one of the hand-tuned tints Retint's ratio math was
		// derived from (its original was pure blue, (0,0,1), which would
		// retint almost entirely off of the accent's blue channel alone and
		// go nearly black for a non-blue accent). Directly mirroring the
		// picked accent at a fixed alpha is what a selection tint should do
		// regardless of hue.
		colors[ImGuiCol_TextSelectedBg] = ImVec4(accent.x, accent.y, accent.z, 0.35f);
	}

	void SetupStyle()
	{
		ImGui::StyleColorsDark();

		auto& style = ImGui::GetStyle();
		style.GrabMinSize = 0.f;
		style.WindowRounding = 9.0f;
		style.ChildRounding = 6.0f;
		style.FrameRounding = 0.f;
		style.PopupRounding = 4.0f;
		style.ScrollbarRounding = 8.0f;
		style.GrabRounding = 4.0f;
		style.TabRounding = 4.0f;
		style.WindowPadding = ImVec2(14.0f, 14.0f);
		style.FramePadding = ImVec2(8.0f, 5.0f);
		style.ItemSpacing = ImVec2(10.0f, 8.0f);
		style.WindowBorderSize = 1.0f;
		style.PopupBorderSize = 1.0f;

		// Colors that never change with the accent picker -- greys, pure
		// white/black, and the plot/drag-drop colors, which are meant to
		// stay legible warning/data colors regardless of theme.
		auto* colors = style.Colors;
		colors[ImGuiCol_Text] = ImVec4(1.00f, 1.00f, 1.00f, 1.00f);
		colors[ImGuiCol_TextDisabled] = ImVec4(0.60f, 0.60f, 0.60f, 1.00f);
		colors[ImGuiCol_WindowBg] = ImVec4(0.00f, 0.00f, 0.00f, 0.70f);
		colors[ImGuiCol_ChildBg] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
		colors[ImGuiCol_PopupBg] = ImVec4(0.11f, 0.11f, 0.14f, 0.92f);
		colors[ImGuiCol_BorderShadow] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
		colors[ImGuiCol_FrameBg] = ImVec4(0.43f, 0.43f, 0.43f, 0.39f);
		colors[ImGuiCol_ScrollbarBg] = ImVec4(0.20f, 0.25f, 0.30f, 0.60f);
		colors[ImGuiCol_CheckBoxBgOff] = ImVec4(0.33f, 0.33f, 0.33f, 0.50f);
		colors[ImGuiCol_CheckBoxBgOffHovered] = ImVec4(0.33f, 0.33f, 0.33f, 0.50f);
		colors[ImGuiCol_CheckBoxCircle] = ImVec4(0.90f, 0.90f, 0.90f, 0.50f);
		colors[ImGuiCol_Separator] = ImVec4(0.50f, 0.50f, 0.50f, 0.60f);
		colors[ImGuiCol_ResizeGrip] = ImVec4(1.00f, 1.00f, 1.00f, 0.16f);
		colors[ImGuiCol_PlotLines] = ImVec4(1.00f, 1.00f, 1.00f, 1.00f);
		colors[ImGuiCol_PlotLinesHovered] = ImVec4(0.90f, 0.70f, 0.00f, 1.00f);
		colors[ImGuiCol_PlotHistogram] = ImVec4(0.90f, 0.70f, 0.00f, 1.00f);
		colors[ImGuiCol_PlotHistogramHovered] = ImVec4(1.00f, 0.60f, 0.00f, 1.00f);
		colors[ImGuiCol_DragDropTarget] = ImVec4(1.00f, 1.00f, 0.00f, 0.90f);
		colors[ImGuiCol_NavWindowingHighlight] = ImVec4(1.00f, 1.00f, 1.00f, 0.70f);
		colors[ImGuiCol_NavWindowingDimBg] = ImVec4(0.80f, 0.80f, 0.80f, 0.20f);
		colors[ImGuiCol_ModalWindowDimBg] = ImVec4(0.20f, 0.20f, 0.20f, 0.35f);

		// Everything else (Border/Header/Tab/Slider/Checkbox/etc) is
		// accent-tinted -- see ApplyAccentColor.
		ApplyAccentColor();
	}

	// Work this mod needs done every real rendered frame regardless of
	// whether it owns the real EndScene hook itself or is joining another
	// injected mod's (see ClaimRenderHookOwnership/HostFrameCallback below)
	// -- none of it is ImGui-specific, so it has to run from BOTH
	// EndSceneHook and HostFrameCallback, not just whichever one happens to
	// be wired to the real EndScene call this session.
	void RunPerFrameCoreWork(IDirect3DDevice9* device)
	{
		// Ticks scheduler::pipeline::renderer (previously defined but never
		// actually driven by anything -- see scheduler.h) once per real
		// rendered frame, on the game's own render/main thread. Added so
		// asset_hooks.cpp's DB_LoadXAssets call (which crashed when run on
		// scheduler::pipeline::async's foreign background thread, even
		// though it worked fine called synchronously from DllMain before
		// that was found to hang -- pointing at a single-threaded engine
		// assumption in the zone-loading path, not the call timing itself)
		// can run here instead: after DllMain has returned (same as
		// pipeline::async) but on the correct thread this time.
		scheduler::execute(scheduler::pipeline::renderer);

		// Builds the controller-icon Material/GfxImage/Font_s directly at
		// runtime (no zone load) -- see runtime_materials.h. Idempotent;
		// needs a real, live D3D9 device (to create/lock a texture), which
		// only exists once the engine has called its own real EndScene at
		// least once, matching imguiInitialized's own timing requirement
		// just below.
		runtime_materials::EnsureBuilt(device);
	}

	// Shared between standalone EndSceneHook below and, when this mod
	// loses the render-hook ownership race, HostFrameCallback.
	// `hookWndProcOurselves` is false in guest mode: whichever other mod
	// won ownership already owns the one real WndProc hook, and routes
	// messages to this mod via HandleWndProcMessage/HostWndProcCallback
	// instead, so installing a second SetWindowLongPtrA subclass here
	// would just be a redundant, unused hook.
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
			Renderer::DrawUI();

		ImGui::Render();
		ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());
	}

	HRESULT STDMETHODCALLTYPE EndSceneHook(IDirect3DDevice9* device)
	{
		RunPerFrameCoreWork(device);

		if (!imguiInitialized)
		{
			// The real device's own creation parameters name the real game
			// window directly -- no FindWindowA-by-title needed (the
			// reference's WndprocManager hard-codes the window title per
			// game build, e.g. "Modern Warfare 2"; this needs no such
			// string at all, and can't accidentally match some other
			// window with the same title).
			D3DDEVICE_CREATION_PARAMETERS params{};
			HWND const window = SUCCEEDED(device->GetCreationParameters(&params)) ? params.hFocusWindow : nullptr;
			EnsureImGuiInitialized(device, window, /*hookWndProcOurselves=*/true);

			if (!imguiInitialized)
			{
				return end_scene_hook.invoke<HRESULT>(device);
			}
		}

		DrawFrame();

		// Give every externally-registered mod (see IW4MP_RegisterFrameHook)
		// a chance to draw its own overlay on this same real frame, after
		// this mod's own ImGui::Render() has already finished -- keeps each
		// mod's draw calls cleanly separated instead of interleaved.
		for (const auto callback : g_externalFrameHooks)
		{
			if (callback)
			{
				callback(device, gameWindow);
			}
		}

		return end_scene_hook.invoke<HRESULT>(device);
	}

	// Registered with whichever other mod in this family (currently only
	// iw4mp-lobbytools) won the render-hook ownership race -- see
	// ClaimRenderHookOwnership/post_startup below -- called once per real
	// frame by that mod's own already-hooked EndScene, with the same
	// device/window it resolved. Equivalent to EndSceneHook above minus
	// ever touching end_scene_hook/the real EndScene call itself, which
	// the owner already did.
	void __cdecl HostFrameCallback(IDirect3DDevice9* device, HWND window)
	{
		RunPerFrameCoreWork(device);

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

	// Mirrors the reference's hkReset exactly (that part of it was already
	// correct): D3D9 requires every non-D3DPOOL_MANAGED resource -- which
	// includes ImGui's font texture and vertex/index buffers -- to be
	// released before Reset and recreated after, or Reset itself fails with
	// D3DERR_INVALIDCALL and every following frame silently renders nothing
	// (or the whole device is left unusable). Skipping this pairing is the
	// single most common bug in D3D9 ImGui integrations.
	// Shared between standalone ResetHook below and, in guest mode,
	// HostResetCallback -- both directions of D3D9's mandatory Invalidate/
	// Create pairing around Reset() for any non-D3DPOOL_MANAGED resource
	// (ImGui's font texture and vertex/index buffers).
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

		// See IW4MP_RegisterResetHook's own comment -- called for every
		// registered external mod regardless of this mod's own
		// imguiInitialized state, since that's this mod's own flag, not
		// theirs.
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
	// race -- called around its own real Reset() call, mirroring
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

	// Small binder widgets so the settings panel below doesn't repeat the
	// same get<T>()/if-changed/set(T) dance ~30 times. Dvar::Var is a thin
	// wrapper around a single dvar_t* (see dvar.h), so taking it by value
	// here just copies that one pointer -- cheap, and avoids needing a
	// non-const reference to something callers already store as a member.
	void DvarCheckbox(const char* label, Dvar::Var var, const char* tooltip = nullptr)
	{
		auto value = var.get<bool>();
		if (ImGui::Checkbox(label, &value))
		{
			var.set(value);
			settingsDirty = true;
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
			settingsDirty = true;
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
			settingsDirty = true;
		}
		if (tooltip && ImGui::IsItemHovered())
		{
			ImGui::SetTooltip("%s", tooltip);
		}
	}

	// Same get/if-changed/set pattern as the other Dvar* binders above, for
	// a small fixed set of named options (e.g. the controller icon style
	// below) rather than a free-ranging int. Out-of-range values (a stale
	// config from before an option list changed/grew) clamp to 0 instead
	// of indexing ImGui::Combo's items array out of bounds.
	void DvarCombo(const char* label, Dvar::Var var, const char* const* items, const int itemCount, const char* tooltip = nullptr)
	{
		auto value = var.get<int>();
		if (value < 0 || value >= itemCount)
		{
			value = 0;
		}
		if (ImGui::Combo(label, &value, items, itemCount))
		{
			var.set(value);
			settingsDirty = true;
		}
		if (tooltip && ImGui::IsItemHovered())
		{
			ImGui::SetTooltip("%s", tooltip);
		}
	}

	// Same get/if-changed/set pattern as the other Dvar* binders above, for
	// the three R/G/B accent dvars together as one ColorEdit3 widget.
	// Re-applies the whole accent-derived palette immediately on change
	// (ApplyAccentColor) so the picker previews live instead of only taking
	// effect after a reload.
	void DvarColor3(const char* label, Dvar::Var varR, Dvar::Var varG, Dvar::Var varB)
	{
		float color[3]{ varR.get<float>(), varG.get<float>(), varB.get<float>() };
		if (ImGui::ColorEdit3(label, color))
		{
			varR.set(color[0]);
			varG.set(color[1]);
			varB.set(color[2]);
			ApplyAccentColor();
			settingsDirty = true;
		}
	}

	// Plain sub-heading within a CollapsingHeader group, e.g. "Deadzones".
	// No icon/color dressing -- this is a settings panel, not a splash
	// screen, and every widget under it already reads as its own row.
	void SubLabel(const char* text)
	{
		ImGui::TextDisabled("%s", text);
	}

	// Real, live connection state (a direct XInputGetState poll, cheap
	// enough to do once per drawn frame) rather than gpad_present/
	// gpad_in_use -- those two are DVAR_ROM, meant to be written by native
	// engine code that only ever existed for the Xbox 360 build (see
	// gamepad.h's own note on GPad_*/IN_Gamepads* never being compiled into
	// PC retail), so nothing in this process ever actually sets them.
	// Displaying them as if they were live status would just be showing a
	// permanently-stale false.
	bool IsControllerConnected()
	{
		XINPUT_STATE state{};
		return XInputGetState(0, &state) == ERROR_SUCCESS;
	}

	// A genuinely separate floating window (its own Begin/End, not a child
	// window nested inside the main one), opened by the low-alpha
	// "Settings" link in the main window's top-right corner. `&settingsOpen`
	// as p_open gives it a real close button too, so clicking that or the
	// link again both close it the same way.
	void DrawSettingsWindow()
	{
		if (!settingsOpen)
		{
			return;
		}

		ImGui::SetNextWindowSize(ImVec2(320.0f, 0.0f), ImGuiCond_FirstUseEver);
		ImGui::Begin("Settings", &settingsOpen, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoResize);

		SubLabel("Appearance");
		DvarColor3("Accent color", ui_accentColorR, ui_accentColorG, ui_accentColorB);
		ImGui::SameLine();
		if (ImGui::Button("Reset"))
		{
			ui_accentColorR.set(kDefaultAccent.x);
			ui_accentColorG.set(kDefaultAccent.y);
			ui_accentColorB.set(kDefaultAccent.z);
			ApplyAccentColor();
			settingsDirty = true;
		}

		DvarCheckbox("Gamepad enabled", Gamepad::gpad_enabled, "Master switch");
		ImGui::TextDisabled("Saved automatically with the rest of this menu's settings.");

		ImGui::Spacing();
		SubLabel("Icons");
		{
			static constexpr const char* kIconStyleNames[]{ "Xbox 360", "PlayStation 3", "Xbox One", "PlayStation 5" };
			DvarCombo("Icon style", Gamepad::gpad_style, kIconStyleNames, static_cast<int>(std::size(kIconStyleNames)),
				"Controller button-icon style shown in HUD prompts and the controls menu. "
				"Takes effect immediately.");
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
	// synchronized with the other mod's at all -- without this, whichever
	// mod happened to reach its own GetDeviceVTable/DetourAttach first
	// would "win" by accident, which is exactly the injection-order
	// dependence this exists to remove. The mutex handle is deliberately
	// never closed -- it just needs to keep existing as a process-lifetime
	// ownership marker; Windows reclaims it automatically when the
	// process exits.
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

		auto* const registerFrameHook = reinterpret_cast<RegisterFrameHookFn>(GetProcAddress(hostModule, "IW4MPLOBBY_RegisterFrameHook"));
		auto* const registerResetHook = reinterpret_cast<RegisterResetHookFn>(GetProcAddress(hostModule, "IW4MPLOBBY_RegisterResetHook"));
		auto* const registerWndProcHook = reinterpret_cast<RegisterWndProcHookFn>(GetProcAddress(hostModule, "IW4MPLOBBY_RegisterWndProcHook"));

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
}

void IW4MP_RegisterFrameHook(void(__cdecl* const callback)(IDirect3DDevice9*, HWND))
{
	if (callback)
	{
		g_externalFrameHooks.push_back(callback);
	}
}

void IW4MP_RegisterResetHook(void(__cdecl* const callback)(bool))
{
	if (callback)
	{
		g_externalResetHooks.push_back(callback);
	}
}

void IW4MP_RegisterWndProcHook(bool(__cdecl* const callback)(HWND, UINT, WPARAM, LPARAM))
{
	if (callback)
	{
		g_externalWndProcHooks.push_back(callback);
	}
}

void Renderer::DrawUI()
{
	// Width fixed, height free: SetNextWindowSizeConstraints clamps width to
	// exactly kWindowWidth (min == max) while leaving height unconstrained
	// (0 .. float max), so AlwaysAutoResize below still recomputes height
	// from actual content every frame -- CollapsingHeader sections opening/
	// closing changes how tall that content is, so a fixed height would
	// either clip a section or leave dead space once others are collapsed
	// -- but width never drifts with it. NoResize on top of that is still
	// needed: AlwaysAutoResize stops the size from drifting away from the
	// content, but doesn't by itself remove the drag-to-resize border -- a
	// user could still grab it and fight the auto-sizing every frame
	// without NoResize explicitly disabling that grip.
	constexpr auto kWindowWidth = 620.0f;
	ImGui::SetNextWindowSizeConstraints(ImVec2(kWindowWidth, 0.0f), ImVec2(kWindowWidth, (std::numeric_limits<float>::max)()));
	ImGui::Begin("Serenity Controller", nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoResize);

	// Top-right "Settings" link, opening the accent-color config in its own
	// separate window (DrawSettingsWindow below) rather than as one more
	// CollapsingHeader in this list -- it's a meta/config concern about the
	// menu itself, not a gamepad tunable, so it reads better kept apart
	// from the rest. Styled as bare, low-alpha text rather than a normal
	// button: pushing Button/ButtonHovered/ButtonActive to fully
	// transparent leaves only the (also low-alpha) text behind, so it sits
	// quietly in the corner instead of competing with the actual controls.
	{
		const auto label = "Settings";
		const auto textWidth = ImGui::CalcTextSize(label).x + ImGui::GetStyle().FramePadding.x * 2.0f;
		// SetCursorPosX, not SameLine -- this is the first thing drawn after
		// Begin, with no preceding item on the line yet for SameLine to
		// continue from, so it needs an absolute position instead of an
		// offset-from-the-last-item one.
		ImGui::SetCursorPosX(ImGui::GetWindowContentRegionWidth() - textWidth + 10.f);
		ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 1.0f, 1.0f, 0.45f));
		ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
		ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
		ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
		if (ImGui::Button(label))
		{
			settingsOpen = !settingsOpen;
		}

		ImGui::PopStyleColor(4);
	}

	const auto connected = IsControllerConnected();
	ImGui::TextColored(connected ? ImVec4(0.30f, 0.85f, 0.35f, 1.00f) : ImVec4(0.70f, 0.25f, 0.25f, 1.00f), "●");
	ImGui::SameLine();
	ImGui::TextDisabled(connected ? "Controller connected" : "No controller found");

	ImGui::Separator();

	if (ImGui::CollapsingHeader("Movement"))
	{
		ImGui::Indent();

		SubLabel("Deadzones");
		DvarSliderFloat("Stick deadzone min", Gamepad::gpad_stick_deadzone_min, 0.0f, 1.0f,
			"Minimum radial stick deflection before movement/look begins.");
		DvarSliderFloat("Stick deadzone max", Gamepad::gpad_stick_deadzone_max, 0.0f, 1.0f,
			"Deflection headroom reserved at full stick throw.");
		DvarSliderFloat("Trigger deadzone", Gamepad::gpad_button_deadzone, 0.0f, 1.0f,
			"Analog trigger deadzone (L/R trigger axes and digital press threshold).");

		ImGui::Spacing();
		SubLabel("Digital move (WASD-equivalent snap)");
		DvarCheckbox("Snap movement to full digital", Gamepad::gpad_digitalMove,
			"When on, forwardmove/rightmove snap to keyboard-equivalent -127/0/127 "
			"instead of sending true analog magnitude -- see CL_GamepadMove's "
			"provenance comment for why this defaults on.");
		DvarSliderFloat("Digital snap threshold", Gamepad::gpad_digitalMoveDeadzone, 1.0f, 75.0f,
			"Post-scale movement magnitude (out of a ~127-179 range depending on "
			"stick angle) before the snap above kicks in. Only matters while "
			"\"Snap movement to full digital\" is on.", "%.1f");

		ImGui::Unindent();
	}

	if (ImGui::CollapsingHeader("Look & Aim"))
	{
		ImGui::Indent();

		DvarCheckbox("Invert pitch", Gamepad::input_invertPitch);
		DvarSliderFloat("View sensitivity", Gamepad::input_viewSensitivity, 0.0001f, 5.0f);

		ImGui::Spacing();
		SubLabel("Turn rate (degrees/sec)");
		DvarSliderFloat("Pitch, hip fire", Gamepad::aim_turnrate_pitch, 0.0f, 1080.0f, nullptr, "%.0f");
		DvarSliderFloat("Pitch, ADS", Gamepad::aim_turnrate_pitch_ads, 0.0f, 1080.0f, nullptr, "%.0f");
		DvarSliderFloat("Yaw, hip fire", Gamepad::aim_turnrate_yaw, 0.0f, 1080.0f, nullptr, "%.0f");
		DvarSliderFloat("Yaw, ADS", Gamepad::aim_turnrate_yaw_ads, 0.0f, 1080.0f, nullptr, "%.0f");
		DvarSliderFloat("Sniper scope scale, pitch", Gamepad::aim_sniperScopeAdsScale_pitch, 0.0f, 3.0f,
			"Multiplies pitch ADS turn rate while aiming a WEAPCLASS_SNIPER weapon. "
			"1 = unchanged, 0 freezes it entirely, up to 3x faster. Defaults lower than "
			"the yaw scale below -- identical pitch/yaw degrees/sec still reads as faster "
			"vertically, a standard widescreen-FOV effect.");
		DvarSliderFloat("Sniper scope scale, yaw", Gamepad::aim_sniperScopeAdsScale_yaw, 0.0f, 3.0f,
			"Multiplies yaw ADS turn rate while aiming a WEAPCLASS_SNIPER weapon. "
			"1 = unchanged, 0 freezes it entirely, up to 3x faster.");

		ImGui::Spacing();
		SubLabel("Ramp-up");
		DvarCheckbox("Accelerate turn rate", Gamepad::aim_accel_turnrate_enabled,
			"Ramp gamepad turn rate up over time instead of applying it instantly.");
		DvarSliderFloat("Ramp speed (deg/sec^2)", Gamepad::aim_accel_turnrate_lerp, 0.0f, 4000.0f, nullptr, "%.0f");

		ImGui::Spacing();
		// The response-curve graph controls used to live here. Removed --
		// look speed is now a straight-line function of deadzone-normalized
		// stick pull (see AimAssist_CalcAdjustedAxis's own comment,
		// gamepad.cpp), not a reshaped curve.
		DvarCheckbox("Scale view axis", Gamepad::aim_scale_view_axis,
			"Scales down the smaller of pitch/yaw look input toward the larger, "
			"for cleaner diagonal aim.");

		ImGui::Unindent();
	}

	if (ImGui::CollapsingHeader("Aim Assist"))
	{
		ImGui::Indent();

		SubLabel("Lock-on");
		DvarCheckbox("Lockon assist enabled", Gamepad::gpad_lockon_enabled);
		DvarSliderFloat("Lockon deflection", Gamepad::aim_lockon_deflection, 0.0f, 1.0f,
			"Minimum stick deflection to activate the lock-on assist.");

		ImGui::Spacing();
		SubLabel("Slowdown");
		DvarCheckbox("Slowdown assist enabled", Gamepad::gpad_slowdown_enabled);

		// Lock-on/yaw strength, slowdown pitch/yaw scale, and aim assist
		// range scale used to be sliders here. Deliberately made fixed,
		// non-tweakable constants instead (see kLockonPitchStrength etc. in
		// gamepad.cpp) -- player-adjustable aim-assist strength is an abuse
		// vector, so only the activation toggles and the lock-on deflection
		// threshold remain user-facing.

		ImGui::Unindent();
	}

	if (ImGui::CollapsingHeader("Rumble & Misc"))
	{
		ImGui::Indent();

		SubLabel("Rumble");
		DvarCheckbox("Rumble enabled", Gamepad::gpad_rumble);
		DvarSliderFloat("Rumble strength", Gamepad::gpad_rumble_strength, 0.0f, 1.0f);

		ImGui::Spacing();
		SubLabel("Location select");
		DvarSliderFloat("Cursor sensitivity", Gamepad::gpad_locSelSensitivity, 0.0f, 20000.0f,
			"Stick-to-cursor sensitivity for airstrike/killstreak location "
			"selection. Registered range goes up to 1,000,000 -- this slider is "
			"capped lower for usable drag resolution; type an exact value with "
			"ctrl+click if you need more.", "%.0f");

		ImGui::Spacing();
		SubLabel("Buttons");
		DvarCheckbox("Use predicted reload", Gamepad::gpad_usePredictedReload,
			"When on, ApplyPredictedReload splits the combined use/reload button "
			"press into both the use and reload commands together every frame it's "
			"held, instead of leaving it as the single combined button -- lets the "
			"client's own predicted-reload path (which reads the raw reload press, "
			"not the combined one) fire immediately.");

		ImGui::Unindent();
	}

	ImGui::End();

	DrawSettingsWindow();

	// Drained once per frame rather than saving inline in every widget
	// wrapper above -- a single change still means exactly one write here
	// (settingsDirty only ever goes true->false once per frame regardless
	// of how many widgets set it), and it keeps both save calls in one
	// place instead of repeating them at every call site. Cheap enough to
	// check unconditionally every frame; the actual file writes only
	// happen on the frame something really changed.
	if (settingsDirty)
	{
		Gamepad::SaveDvars();
		SaveUiDvars();
		settingsDirty = false;
	}
}

namespace renderer
{
	class component final : public component_interface
	{
	public:
		void post_startup() override
		{
			// Registered synchronously (like Gamepad::InitDvars() is from
			// controller.cpp's own post_startup) rather than deferred with
			// the D3D9/window setup below -- dvar registration is a plain
			// native call, not something that touches user32/d3d9, so
			// there's no loader-lock concern here to defer around. Default
			// matches kDefaultAccent (ApplyAccentColor's own reference
			// point) so the very first launch, before any config has saved
			// a choice, looks identical to what this palette always
			// hard-coded.
			ui_accentColorR = Dvar::Register<float>("ui_accentColorR", 0.40f, 0.0f, 1.0f, DVAR_ARCHIVE, "Menu accent color, red channel");
			ui_accentColorG = Dvar::Register<float>("ui_accentColorG", 0.40f, 0.0f, 1.0f, DVAR_ARCHIVE, "Menu accent color, green channel");
			ui_accentColorB = Dvar::Register<float>("ui_accentColorB", 0.80f, 0.0f, 1.0f, DVAR_ARCHIVE, "Menu accent color, blue channel");
			// Must run after the three Register() calls above -- LoadVars
			// looks each dvar up by name among them, so they need to
			// already exist. SetupStyle (later, once the deferred D3D9
			// init below actually runs) reads these same dvars when it
			// calls ApplyAccentColor, so loading here -- well before that
			// -- is enough for the very first frame to already show the
			// saved color, not just the hard-coded default.
			LoadUiDvars();

			// component_loader::post_startup() runs synchronously inside
			// DllMain's DLL_PROCESS_ATTACH (see dllmain.cpp) -- i.e. under
			// the loader lock. GetDeviceVTable below creates a window
			// (RegisterClassExA/CreateWindowExA, both calls into user32.dll)
			// and a full D3D9 device (Direct3DCreate9/CreateDevice, which
			// itself loads and initializes the graphics driver stack), any
			// of which can silently fail, hang, or misbehave while other
			// DLLs can't finish initializing around it. Deferred onto the
			// scheduler's async pipeline (a real background thread, started
			// by scheduler::init() just before this runs -- see dllmain.cpp)
			// so it executes after DllMain has already returned and the
			// loader lock is released, instead of fighting it directly.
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
					// (currently only iw4mp-lobbytools) already claimed it.
					// Poll briefly for its registration exports: the winner may
					// not have finished loading/exposing itself yet even though
					// the mutex race above already resolved. Uses
					// scheduler::schedule's own bounded-retry mechanism (a
					// callback re-run every 50ms until it returns cond_end)
					// rather than a blocking Sleep loop here -- this whole
					// lambda runs synchronously inside task_pipeline::execute()
					// (scheduler.cpp), which holds that pipeline's lock and
					// calls every scheduled task's handler one at a time in a
					// single execute() call; a Sleep here would stall EVERY
					// other pipeline::async task in this mod (any future
					// scheduler::loop/once work) for up to the whole retry
					// window, not just this one.
					const auto attemptsRemaining = std::make_shared<int>(100);
					scheduler::schedule([attemptsRemaining]() -> bool
						{
							if (TryRegisterWithHost("iw4mp-lobbytools.dll"))
							{
								return scheduler::cond_end;
							}

							if (--(*attemptsRemaining) <= 0)
							{
								printf("[renderer] lost the render-hook ownership race but couldn't find/join the owner -- no render hook installed\n");
								return scheduler::cond_end;
							}

							return scheduler::cond_continue;
						}, scheduler::pipeline::async, 50ms);
				}, scheduler::pipeline::async);
		}

		void pre_shutdown() override
		{
			// leak(), not detach() -- see utils::detour::leak's own
			// comment (detour.h). This runs from DLL_PROCESS_DETACH (or
			// the static-destructor path that fires around the same
			// time), where calling into Detours' thread-suspending
			// DetourTransactionCommit can hang the whole process instead
			// of cleanly unhooking -- confirmed to be exactly what was
			// happening here (process lingering after the game window
			// closed) before this was leak() instead of detach().
			//
			// Deliberately does NOT also release the D3D9/ImGui resources
			// (ImGui_ImplDX9_Shutdown etc.) or restore the WndProc
			// anymore, for the same underlying reason: the process is
			// already exiting by the time this runs (the window is
			// already gone), so none of that cleanup changes anything the
			// user can observe, while every one of those calls is itself
			// a COM Release()/window API call that could just as easily
			// block or crash if the game's own D3D9 device or window has
			// already started tearing down concurrently. Leaving
			// everything in place is the actually-safe choice once the
			// whole process is going away regardless.
			end_scene_hook.leak();
			reset_hook.leak();
		}
	};
}

REGISTER_COMPONENT(renderer::component)
