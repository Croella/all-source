---
name: sp-launcher
description: iw4-redux.exe - h1-mod style launcher that runs iw4sp.exe in its own process with the map loader (zone redirect + volumetrics) built in; replaces DLL injection
metadata:
  node_type: memory
  type: project
  originSessionId: 305a326b-0398-4961-a324-4854eb5ef2fc
  modified: 2026-11-23T19:19:33.990Z
---

Added 2026-11-23 (user: "turn our mapload dll into a exe that loads ontop of iw4sp.exe similar to h1-mod").
src/launcher/launcher.cpp + src/dll/mapload_dll.cpp + volumetric.cpp (IW4R_MAPLOAD_EMBEDDED -> `mapload_start()`,
setupHooks(synchronous=true) so the D3D hooks are in before the game's device exists). CMake target iw4-redux ->
build/Release/bin/tools/iw4-redux.exe. iw4r_mapload.dll is still built (voltest uses it; Radiant falls back to inject).

**iw4sp.exe facts (Steam, 2026-11 build):** SteamStub 3.1 x64 wrapper in .bind (EP 0x4908310), header at EP-0xF0
XOR-chained: OEP at +0x20 = 0x2B9CEC (mainCRTStartup), appid +0x38 = 10180, flags +0x3C = 0x6 = NoModuleVerification
| NoEncryption -> .text on disk is plaintext (byte-identical to the live dump). The Steam relaunch came from the
stub's ownership check (game doesn't import SteamAPI_RestartAppIfNecessary), so skipping the stub ends it.
Relocs only in .rdata/.data. TLS: 0x38-byte template (game CRT epoch at +0x24), one callback 0x2B94F4 that sets
the guard byte +0x20 on THREAD_ATTACH only.

**Launcher steps:** game dir (IW4R_GAME_DIR, cwd, exe dir, default Steam path) -> cwd + SetDllDirectory;
LoadLibraryEx(DONT_RESOLVE_DLL_REFERENCES) (OS maps/relocates/registers .pdata); resolve imports (game-folder DLLs
first; GetModuleFileNameA/W overridden -> game path, since GetModuleFileName(NULL) reads the first LDR entry);
PEB+0x10 ImageBaseAddress = game; game's TLS index := ours, our TLS block starts with g_gameTls[0x1000]
(launcher.cpp must stay the FIRST source); our TLS callback copies the template + runs game callbacks per thread;
SteamAppId/SteamGameId env from the stub; mapload_start(); call OEP on the main thread. /STACK:0x200000.
Log lines "[launcher]" in mapload.log. IW4R_LAUNCHER_DRYRUN=1 = everything but running the game (PASSED offline).

**Status:** dry run passes; NOT yet run in-game. Radiant F5 launches tools/iw4-redux.exe (cwd = game folder), falls
back to iw4sp.exe + inject if missing. See [[compile-and-run]], [[devmap-loader-dll]], [[volumetric-lighting]].

**In-game console (2026-11-23, user: "add an ingame console from h1-mod"):** src/dll/console.cpp (own code, h1-mod-style
look; h1-mod is GPL so nothing copied), iw4-redux only. ImGui + vendored imgui_impl_dx9 (same commit) drawn last in
volumetric's onFrame via volumetric::setOverlay; Reset -> InvalidateDeviceObjects. ~ (scancode 0x29) = input line +
suggestions, Shift+~ = full console with output, Esc closes; the game's own console never opens. WndProc subclass
(hFocusWindow from GetCreationParameters) queues input; ImGui runs on the render thread; commands PostMessage
WM_APP+0x3A1 -> Cbuf_AddText on the main thread. Game's GetCursorPos/SetCursorPos imports overridden (no mouse look while
open). **This SP build has Com_Printf compiled out** (cmdlist loops but prints nothing; only ~230 "\n" strings, all
errors), so output = echo, dvar queries ("name" alone prints value/default/domain locally), mapload/volumetric log.
SP RVAs (checked by code-byte signatures at install): Cbuf_AddText 0x1EE890, Com_Error 0x1FB5F0, Sys_Error 0x2906B0,
dvarCount 0x1AB9E80, sortedDvars 0x1AB9E90 (alphabetical, max 0x1000), dvarPool 0x1AC1E90 (0x60 each), cmd_functions
0x1315308 (next +0, name +8, fn +0x20). dvar_t: name +0, flags +8, type +0xC (0 bool,1 float,2-4 vecN,5 int,6 enum,7 string,
8 colour bytes,9 vec3 colour), current +0x10, latched +0x20, reset +0x30, domain +0x40 (enum count +0x40, strings +0x48).
Offline test: IW4R_CONSOLE_TEST=<bmp> IW4R_CONSOLE_TEST_TEXT="+cmd|clear|..." ('+' = Shift, '|' = Enter) PASSES
(render, echo, clear, typing kept across refocus). Suggestions untested offline (no dvars before game init).
RE helper: scratchpad sp.py (dump loader, rip-ref/call finders, capstone).

**Output location (2026-11-23, user request):** iw4-redux.exe builds straight into the game folder (CMake cache IW4R_GAME_DIR, default the Steam MW2 path; bin/tools/ if no iw4sp.exe there). Radiant F5 looks in gameInput first, then tools/.

**vid_restart crash fixed (2026-11-23, CONFIRMED in-game by user):** stack overflow: our swap-chain vtable Present hook <-> Steam overlay (inline-hooks d3d9 SwapChain::Present = d3d9+0xC100, vtable slot 3) <-> Discord (re-hooks after device recreate, saving OUR hook as its original) called each other forever. Fix: launcher patches the game's only Present call, iw4sp+0x450AB `mov rax,[rcx]; call [rax+18h]` (6 bytes, context-checked) -> `call [rip+slot]` (slot VirtualAlloc'd within 2 GB) -> gamePresent -> volumetric::presentFromGame (onFrame) then sc->Present via the vtable. volumetric::useGamePresent() turns off the swap-chain + device Present vtable hooks (the DLL build still uses them). Dump analysis: scratchpad dmp.py (python minidump: exception, module+offset stack scan).

**2026-11-24 (user: "make iw4-redux search for custom maps in zone/english and redux/usermaps/ and make compile and compile and run write to redux/usermaps/<mapname>/"):** Loader (mapload_dll.cpp, DLL + iw4-redux) redirects <game>/zone/<lang>/<name>.ff opens to redux/usermaps/<name>/<name>.ff, then redux/usermaps/<name>.ff; else the zone/english file is used in place. <game> = IW4R_GAME_DIR, else cwd. launch.cfg no longer read; IW4R_DEPLOY_DIR still an extra folder (voltest). Offline test: scratchpad usermaps_test.py (python ctypes loads the DLL) 12/12 pass. iw4sp imports only CreateFileA/W + FindFirstFileExW for files, so existence checks should go through the hook; not yet confirmed in-game with no zone/english copy.
