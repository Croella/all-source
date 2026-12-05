#pragma once

#include "imgui/imgui.h"

// D3D9 EndScene/Reset hook + ImGui lifecycle, ported from
// simasce_carrera-iw4_controller's D3DHook/WndprocManager (which target 32-bit
// MW2/IW4X and are riddled with things that don't translate to this x64 port
// -- raw __declspec(naked) trampolines don't exist on x64 at all, and its
// SwapChainPresent_MidHook hard-codes "+5 bytes past the vtable slot" to dodge
// other overlays hooking the same function, an x86-instruction-length-specific
// hack that would land mid-instruction and crash immediately if applied to
// x64 machine code). Reimplemented here as a real function-entry detour via
// utils::detour (the same mechanism controller.cpp's CreateCmd hook already
// uses), which needs none of that.
//
// The device pointer itself isn't read from any game-internal address either
// -- unlike the reference's hard-coded D3D9_DEVICE_ADDR (a raw global that's
// a different, game-build-specific address per target and was never
// re-derived for this x64 binary), EndScene/Reset's real addresses are read
// off a throwaway D3D9 device's vtable instead (see renderer.cpp). Every
// IDirect3DDevice9 from the same d3d9.dll has an identical vtable layout for
// a given method regardless of which device instance created it -- that's
// just how a COM vtable works -- so this needs no engine-specific address at
// all, and is arguably more robust than a hard-coded global would be (no risk
// of it having moved between builds, or of hooking before the engine has
// actually created its own device).
class Renderer
{
public:
	// Renders the mod's ImGui UI for the current frame. Called from inside
	// EndSceneHook, between ImGui::NewFrame() and ImGui::Render(), only while
	// the menu is open (INSERT toggles it). Add windows/widgets here.
	static void DrawUI();
};

// Lets a SEPARATE injected DLL (namely iw4mp-lobbytools) piggyback on this
// mod's own EndScene/Reset/WndProc hooks instead of independently hooking
// the same D3D9 device/window itself when both mods are injected into the
// same process. Without this, each mod resolves and hooks the same real
// EndScene/Reset function and installs its own competing WndProc override
// -- Detours technically chains multiple hooks on the same target address
// across DLLs, but each mod also independently spins up its own throwaway
// D3D9 device (via Direct3DCreate9/CreateDevice) just to read those
// addresses off its vtable, and D3D9 is not safe to drive concurrently
// from two unsynchronized threads/modules like that; this avoids the whole
// problem by having at most one mod (whichever loads its hook first) ever
// touch EndScene/Reset/WndProc directly.
//
// Plain C ABI (extern "C", no STL/ImGui types crossing the boundary)
// deliberately: the caller is a different DLL from a different
// translation unit, so C++ name mangling and any STL/ImGui ABI are not
// guaranteed compatible across separately-compiled binaries, even ones
// built from near-identical sources.
extern "C"
{
	// Registers a callback invoked once per real rendered frame, right
	// after this mod's own per-frame logic (after runtime_materials::
	// EnsureBuilt and this mod's own DrawUI), with the same live device
	// and game window EndSceneHook itself resolved. The callback must be
	// idempotent/safe to call every frame and should do its own
	// once-only ImGui_ImplWin32_Init/ImGui_ImplDX9_Init using the
	// device/window it's given here -- exactly as if it had hooked
	// EndScene itself, just without ever installing that hook. Multiple
	// callbacks may be registered; all are invoked, in registration
	// order, every frame.
	__declspec(dllexport) void IW4MP_RegisterFrameHook(void(__cdecl* callback)(IDirect3DDevice9* device, HWND window));

	// Registers a callback invoked around every real Reset(), mirroring
	// ResetHook's own Invalidate/Create pairing contract: called once
	// with before=true immediately before the real Reset() (release any
	// non-D3DPOOL_MANAGED resources now), and once with before=false
	// immediately after it succeeds (recreate them). Every registered
	// callback is called for both phases regardless of this mod's own
	// imguiInitialized state -- callers are expected to no-op internally
	// if their own ImGui context isn't initialized yet.
	__declspec(dllexport) void IW4MP_RegisterResetHook(void(__cdecl* callback)(bool before));

	// Registers a callback invoked for every window message this mod's
	// own WndProc hook receives, after its own
	// ImGui_ImplWin32_WndProcHandler/menu-swallow handling and before
	// forwarding to the real game WndProc. Return true to mark the
	// message as handled/swallowed (stops it reaching the real game
	// WndProc, and stops any later-registered callback from seeing it
	// either); false to let it continue through the chain.
	__declspec(dllexport) void IW4MP_RegisterWndProcHook(bool(__cdecl* callback)(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam));
}
