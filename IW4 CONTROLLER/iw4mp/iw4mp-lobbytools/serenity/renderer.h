#pragma once

#include "imgui/imgui.h"

// D3D9 EndScene/Reset hook + ImGui lifecycle. Ported from the main iw4mp
// project's own serenity/renderer.h/.cpp (itself ported from
// simasce_carrera-iw4_controller's D3DHook/WndprocManager -- see that
// file's history for why this uses a real function-entry detour via
// utils::detour instead of the reference's x86-only naked-asm trampolines,
// and reads EndScene/Reset off a throwaway D3D9 device's vtable instead of
// a hard-coded, game-build-specific device pointer address).
class Renderer
{
public:
	// Renders this mod's ImGui UI for the current frame. Called from inside
	// EndSceneHook, between ImGui::NewFrame() and ImGui::Render(), only
	// while the menu is open (INSERT toggles it). Add windows/widgets here.
	static void DrawUI();
};

// Mirrors the main iw4mp project's own IW4MP_RegisterFrameHook/
// IW4MP_RegisterResetHook/IW4MP_RegisterWndProcHook (see its renderer.h
// for the full rationale) -- lets that mod (or any other in this family)
// piggyback on THIS mod's own EndScene/Reset/WndProc hooks instead of
// installing its own competing ones, for whichever of the two mods loses
// the render-hook ownership race at startup (see ClaimRenderHookOwnership,
// renderer.cpp). Plain C ABI (extern "C", no STL/ImGui types crossing the
// boundary) for the same reason as the iw4mp side: the caller is a
// different DLL from a different translation unit.
extern "C"
{
	// Called once per real rendered frame, right after this mod's own
	// per-frame logic, with the same live device and game window
	// EndSceneHook itself resolved. The callback must be idempotent/safe
	// to call every frame and should do its own once-only
	// ImGui_ImplWin32_Init/ImGui_ImplDX9_Init using the device/window it's
	// given here. Multiple callbacks may be registered; all are invoked,
	// in registration order, every frame.
	__declspec(dllexport) void IW4MPLOBBY_RegisterFrameHook(void(__cdecl* callback)(IDirect3DDevice9* device, HWND window));

	// Called around every real Reset(): before=true immediately before
	// the real Reset() (release any non-D3DPOOL_MANAGED resources now),
	// before=false immediately after it succeeds (recreate them).
	__declspec(dllexport) void IW4MPLOBBY_RegisterResetHook(void(__cdecl* callback)(bool before));

	// Called for every window message this mod's own WndProc hook
	// receives, after its own ImGui/menu-swallow handling and before
	// forwarding to the real game WndProc. Return true to mark the
	// message as handled/swallowed.
	__declspec(dllexport) void IW4MPLOBBY_RegisterWndProcHook(bool(__cdecl* callback)(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam));
}
