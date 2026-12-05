#pragma once
#include <string>

struct IDirect3DDevice9;
struct IDirect3DSwapChain9;

// Volumetric light scattering (sun shafts) for the editor's maps, drawn by iw4r_mapload.dll as a
// post pass on the game's D3D9 device (hooked Present). No game addresses: the depth comes from the
// game's own floatz render target (found as the full-screen R32F target it renders to), the camera
// from its GfxViewParms (found by scanning memory for view/projection/viewProjection matrices that
// multiply out), and the settings from "<map>.volumetric" next to the deployed "<map>.ff" (written
// by the compiler from worldspawn keys; re-read live when the file changes).
namespace volumetric {

using LogFn = void (*)(const std::string&);

// Installs the D3D9 hooks (safe before or after the game creates its device). synchronous = on
// this thread before returning (the launcher, before the game starts), else on a new thread.
void init(LogFn log, bool synchronous = false);

// Something drawn last on every presented frame (iw4-redux's console), and told before a device
// Reset so it can drop its default-pool resources.
// The launcher calls this from the game's own Present call (a patched call site) instead of us
// hooking Present in d3d9's vtables: the Steam and Discord overlays hook Present too, and after a
// vid_restart their hooks and a vtable hook of ours called each other until the stack overflowed.
// Call useGamePresent() before the game creates its device.
void useGamePresent();
void presentFromGame(IDirect3DSwapChain9* swapChain);

using OverlayFn = void (*)(IDirect3DDevice9*);
using OverlayResetFn = void (*)();
void setOverlay(OverlayFn draw, OverlayResetFn reset);

// Called for every *.ff the game opens. redirected = served from the deploy folder. A redirected
// map with a .volumetric file next to it turns the effect on; opening another map's zone turns it
// off.
void onZoneOpen(const std::string& path, const std::string& redirectedPath);

}  // namespace volumetric
