#pragma once

// Saturn's (XINPUT9_1_0.dll, Lumen) game patches for BO7 build 29269900 on Steam, ported so the game runs offline
// without it. What each one does and where it came from: BO7_RE_Kit\SATURN.md. Its asset loading, GSC injection,
// console and overlay are not here.
//
// Saturn does its work when the game first calls SetUnhandledExceptionFilter (its code is unpacked by then and
// WinMain hasn't run), and again after the game's init 0x9fd8da0 returns; these run at the same two points:
//   unpacked: the code patches and the Lua function overrides, and the dvar hooks. Steam stays the game's own
//             steam_api64.dll (Goldberg): Saturn's switch to Lumen's GSE emulator never takes effect on this build
//             (with Saturn the game runs as Goldberg's account), and with GSE the game tries the online login at the
//             title screen and fails (DETRICK - GEILENKIRCHEN)
//   init:     data patches, forced dvars (systemlink, xblive_privatematch, dlog off, ...) and the console commands
//             xstartlobby_patched, luiOpenMenu, luiReload, xpartygo, sv_systemlinkStartMatch, map_restart, quit
//             (and ours, imageReload and imageLog: images.h)
// Nothing is done while Saturn's own DLL is loaded from the game's directory.
namespace saturn
{
    // From DllMain, once game::base is set. Also logs crashes to proxy.log (the exception, where, the registers and
    // the return addresses on the stack), from the game's unhandled exception filter.
    void start();
    // Once a frame (the console's draw hook): sets the kept dvars (walljump_enabled) back when something changed them.
    void frame();
    // After the user set a dvar (console `name value`, set / seta, saved values): a kept dvar keeps that value instead.
    void user_set(const void* dvar);
}
