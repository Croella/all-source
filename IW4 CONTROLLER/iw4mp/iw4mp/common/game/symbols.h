#pragma once

#include "structs.h"

// --- Dvar registration -------------------------------------------------
// Address-independent for the same Steam-update reason as CreateCmd above.
// All 28 Dvar_*/Scr_*-adjacent symbols in this block were re-signatured via
// mcp__iw4mp_2012__make_signature_for_function against the pre-update dump
// and confirmed unique (single match) in both the pre- and post-update
// dumps. Notably every single one of the 28 landed on a post-update address
// exactly +0x1AE0 from its pre-update one -- the whole Dvar_* function
// cluster moved together as one contiguous block -- which independently
// corroborates that these are genuinely the same functions, not incidental
// unique-but-wrong byte matches (an incidental match would have no reason to
// share the same delta as 27 others).
static symbol<dvar_t*(const char* dvarName, bool value, unsigned short flags, const char* description)> Dvar_RegisterBool{ "48 89 5C 24 ? 48 89 6C 24 ? 48 89 74 24 ? 57 48 83 EC 70 8B 05 ? ? ? ? 48 8B F9 B9 20 00 00 00"_s };
static symbol<dvar_t*(const char* dvarName, float value, float min, float max, unsigned short flags, const char* description)> Dvar_RegisterFloat{ "48 89 5C 24 ? 48 89 74 24 ? 57 48 83 EC 60 F3 0F 10 44 24"_s };
static symbol<dvar_t*(const char* dvarName, float x, float y, float min, float max, unsigned short flags, const char* description)> Dvar_RegisterVec2{ "48 89 5C 24 ? 48 89 74 24 ? 57 48 83 EC 60 F3 0F 10 84 24 ? ? ? ? 48 8B D9 65 48 8B 14 25 ? ? ? ? 8B 05 ? ? ? ? 8B BC 24 ? ? ? ? B9 20 00 00 00"_s };
static symbol<dvar_t*(const char* dvarName, float x, float y, float z, float min, float max, unsigned short flags, const char* description)> Dvar_RegisterVec3{ "48 89 5C 24 ? 48 89 74 24 ? 57 48 83 EC 60 F3 0F 10 84 24 ? ? ? ? 48 8B D9 65 48 8B 14 25 ? ? ? ? 8B 05 ? ? ? ? 8B BC 24 ? ? ? ? F3 0F 11 4C 24"_s };
static symbol<dvar_t*(const char* dvarName, float x, float y, float z, float w, float min, float max, unsigned short flags, const char* description)> Dvar_RegisterVec4{ "48 89 5C 24 ? 48 89 74 24 ? 57 48 83 EC 60 F3 0F 10 84 24 ? ? ? ? 48 8B D9 65 48 8B 0C 25"_s };
static symbol<dvar_t*(const char* dvarName, int value, int min, int max, unsigned short flags, const char* description)> Dvar_RegisterInt{ "48 89 5C 24 ? 48 89 74 24 ? 57 48 83 EC 60 8B 05"_s };
static symbol<dvar_t*(const char* dvarName, const char** valueList, int defaultIndex, unsigned short flags, const char* description)> Dvar_RegisterEnum{ "48 89 5C 24 ? 48 89 74 24 ? 57 48 83 EC 60 33 C0"_s };
static symbol<dvar_t*(const char* dvarName, const char* value, unsigned short flags, const char* description)> Dvar_RegisterString{ "48 89 5C 24 ? 48 89 6C 24 ? 48 89 74 24 ? 57 48 83 EC 70 8B 05 ? ? ? ? 48 8B F9 48 89 54 24"_s };
static symbol<dvar_t*(const char* dvarName, float r, float g, float b, float a, unsigned short flags, const char* description)> Dvar_RegisterColor{ "48 8B C4 48 89 58 ? 48 89 70 ? 57 48 81 EC D0 00 00 00 0F 29 70"_s };
static symbol<dvar_t*(const char* dvarName, float x, float y, float z, float max, unsigned short flags, const char* description)> Dvar_RegisterVec3Color{ "48 89 5C 24 ? 48 89 74 24 ? 57 48 83 EC 60 65 48 8B 14 25"_s };

// --- Dvar lookup / get ---------------------------------------------------
static symbol<dvar_t*(const char* dvarName)> Dvar_FindVar{ "48 89 5C 24 ? 57 48 83 EC 20 48 89 6C 24"_s };
static symbol<char*(const char* dvarName)> Dvar_GetString{ "48 83 EC 28 E8 ? ? ? ? 48 85 C0 75 ? 48 8D 05 ? ? ? ? 48 83 C4 28"_s };
static symbol<char*(const char* dvarName)> Dvar_GetVariantString{ "48 83 EC 38 E8 ? ? ? ? 48 85 C0"_s };
static symbol<void(const char* dvarName, float* expandedColor)> Dvar_GetUnpackedColorByName{ "40 53 48 83 EC 20 48 8B DA E8 ? ? ? ? 48 85 C0"_s };
static symbol<const char*(const dvar_t* dvar)> Dvar_DisplayableValue{ "48 83 EC 38 0F 10 41 ? 48 8D 54 24 ? 0F 29 44 24 ? E8 ? ? ? ? 48 83 C4 38 C3 CC CC CC CC 83 79"_s };

// --- Dvar set -------------------------------------------------------------
static symbol<void(const dvar_t* dvar, bool enabled)> Dvar_SetBool{ "48 83 EC 38 80 79 ? ? 75 ? 88 54 24 ? EB ? 84 D2 4C 8D 05"_s };
static symbol<void(const char* dvarName, bool value)> Dvar_SetBoolByName{ "48 89 5C 24 ? 57 48 83 EC 30 0F B6 DA"_s };
static symbol<void(const dvar_t* dvar, float value)> Dvar_SetFloat{ "40 53 48 83 EC 50 80 79"_s };
static symbol<void(const char* dvarName, float value)> Dvar_SetFloatByName{ "48 89 5C 24 ? 57 48 83 EC 60 0F 29 74 24 ? 48 8B F9"_s };
static symbol<void(const dvar_t* dvar, int integer)> Dvar_SetInt{ "40 53 48 83 EC 50 0F B6 41"_s };
static symbol<void(const dvar_t* dvar, const char* value)> Dvar_SetString{ "40 53 48 81 EC 30 04 00 00 80 79"_s };
static symbol<void(const char* dvarName, const char* value)> Dvar_SetStringByName{ "48 89 5C 24 ? 48 89 74 24 ? 57 48 81 EC 30 04 00 00"_s };
static symbol<void(const char* dvarName, const char* string)> Dvar_SetFromStringByName{ "48 89 5C 24 ? 57 48 83 EC 20 48 8B DA 48 8B F9 E8 ? ? ? ? 48 8B D3 48 85 C0"_s };
static symbol<const dvar_t*(const char* dvarName, const char* string, unsigned int source)> Dvar_SetFromStringByNameFromSource{ "48 89 5C 24 ? 48 89 6C 24 ? 48 89 74 24 ? 57 48 83 EC 20 41 8B E8 48 8B FA"_s };
static symbol<void(const char* dvarName, const char* string)> Dvar_SetCommand{ "48 89 5C 24 ? 48 89 74 24 ? 57 48 83 EC 30 48 8B FA 48 8B F1"_s };
static symbol<void(const dvar_t* dvar, const DvarValue* value, unsigned int source)> Dvar_SetVariant{ "48 89 5C 24 ? 48 89 6C 24 ? 48 89 74 24 ? 57 48 83 EC 40 41 8B F0"_s };
static symbol<void(const dvar_t* dvar, const char* string, unsigned int source)> Dvar_SetFromStringFromSource{ "48 89 5C 24 ? 57 48 81 EC 40 04 00 00"_s };
static symbol<void(const dvar_t* dvar, unsigned int setSource)> Dvar_Reset{ "48 83 EC 38 0F 10 41 ? 44 8B C2"_s };

static symbol<const char*(unsigned int stringValue)> SL_ConvertToString{ "85 C9 74 ? 48 8B 05 ? ? ? ? 8D 0C 49 C1 E1 02 48 83 C0 04 48 03 C1 C3 33 C0"_s };
static symbol<unsigned int(unsigned int threadId)> Scr_GetSelf{ "8D 41 ? 48 8D 04 40 48 8D 0D ? ? ? ? 0F B7 04 C1 C3 CC CC CC CC CC CC CC CC CC CC CC CC CC 48 89 5C 24"_s };
static symbol<void(const char* value)> Scr_AddString{ "40 53 48 83 EC 20 48 8B D9 E8 ? ? ? ? 48 8B 05 ? ? ? ? 33 D2 48 8B CB C7 40 ? ? ? ? ? E8 ? ? ? ? 48 8B 0D ? ? ? ? 89 01 48 83 C4 20 5B C3 CC CC CC CC CC CC CC CC CC CC CC 40 53 48 83 EC 20 E8"_s };
static symbol<void(int value)> Scr_AddInt{ "40 53 48 83 EC 20 8B D9 E8 ? ? ? ? 48 8B 05 ? ? ? ? C7 40"_s };
static symbol<void(unsigned int entNum)> Scr_AddEntity{ "40 53 48 83 EC 20 8B D9 E8 ? ? ? ? 48 8B 05 ? ? ? ? 8B CB C7 40 ? ? ? ? ? 48 8B 05 ? ? ? ? 89 18 48 83 C4 20 5B E9 ? ? ? ? 40 53 48 83 EC 20 48 8B D9"_s };
static symbol<unsigned int(gentity_s* ent, int handle, unsigned int paramcount)> Scr_ExecEntThread{ "8B 09 45 8B C8 44 8B C2"_s };
static symbol<void(unsigned int handle)> Scr_FreeThread{ "0F B7 C9 E9"_s };
static symbol<unsigned int(const char* filename, const char* name)> Scr_GetFunctionHandle{ "48 89 5C 24 ? 48 89 74 24 ? 57 48 83 EC 30 48 8B F2"_s };
// NOT void -- decompiling the real function (sub_21C140 in the pre-update
// dump) shows it returns a 64-bit value (stored into a global and used by
// its caller afterward: `qword_1E2AFD0 = v10;` where v10 is this
// function's own return value) and is called ONCE PER .gsc FILE during
// script loading (it builds "%s.gsc" from an internal script-name id and
// compiles/loads that one file), not once overall. This symbol isn't
// hooked in this project (only iw4mp-lobbytools's gscr.cpp does), but a
// hook declared void() here would discard that return value -- the caller
// would read whatever garbage is left in rax instead of the real
// per-script handle/pointer, exactly what broke every script load in
// iw4mp-lobbytools once that hook got actually enabled.
static symbol<void* ()> Scr_LoadScriptInternal{ "40 56 B8 70 20 00 00"_s };
static symbol<WeaponDef*(unsigned int weaponIndex)> BG_GetWeaponDef{ "48 8D 05 ? ? ? ? 48 8B 04 C8"_s };
static symbol<WeaponDef*> bg_weaponDefs{ "48 8D 05 ? ? ? ? 48 8B 04 C8"_s, 3, 7 };
// BG_GetWeaponCompleteDef/BG_GetWeaponName and BG_GetWeaponDef above share the
// same missing-bounds-check bug: each is a bare `table[weaponIndex]` with no
// validation against the table's real entry count before the load. Found via
// reverse engineering; bg_weapon_index_bounds_fix.cpp hooks all three to add
// the check the engine itself omits. weaponCompleteDefs shares a table with
// GetWeaponName (the latter just dereferences field 0 of the same entry for
// its display name), and bg_weaponCount is the live entry count both use --
// confirmed as the same bound an internal weapon-name search function
// (unnamed, sub_9C750 in the current idb) already checks against for the
// identical table.
static symbol<WeaponCompleteDef*(unsigned int weaponIndex)> BG_GetWeaponCompleteDef{ "8B C1 48 8D 0D ? ? ? ? 48 8B 04 C1 C3 CC CC 48 8D 05"_s };
static symbol<const char*(unsigned int weaponIndex)> BG_GetWeaponName{ "8B C1 48 8D 0D ? ? ? ? 48 8B 04 C1 48 8B 00 C3"_s };
static symbol<int> bg_weaponCount{ "8B 1D ? ? ? ? 48 8D 35 ? ? ? ? 85 DB 74 1D 8B 05 ? ? ? ? 3B D8"_s, 19, 23 };
static symbol<usercmd_s*(usercmd_s* result, int localClientNum)> CreateCmd{ "48 89 5C 24 ? 57 48 83 EC 30 0F 29 74 24 ? 48 8B D9"_s };
static symbol<void(int localClientNum, usercmd_s* cmd)> CL_MouseMove{ "48 89 5C 24 ? 57 48 81 EC A0 00 00 00 83 3D ? ? ? ? ? 48 8B DA"_s };
static symbol<bool(int localClientNum, int catcherBitmask)> Key_IsCatcherActive{ "85 15 ? ? ? ? 0F 95 C0"_s };
static symbol<void(int localClientNum, const char* text)> Cbuf_AddText{ "48 89 5C 24 ? 57 48 83 EC 20 8B F9 48 8B DA B9 24 00 00 00"_s };
static symbol<void(int localClientNum, int key, int down, unsigned int time)> CL_KeyEvent{ "48 89 5C 24 ? 48 89 74 24 ? 48 89 7C 24 ? 41 54 41 56 41 57 48 83 EC 20 41 8B F0"_s };
static const char* const kViewAngleSig = "84 C0 74 07 8B CF E8 ? ? ? ? F3 0F 10 35 ? ? ? ? 48 8D 05 ? ? ? ? F3 0F 10 2D ? ? ? ? 4C 69 D7 30 02 00 00 4C 03 D0 F7 05 ? ? ? ? 00 08 00 00"_s;
static symbol<float> cl_viewangle_pitch{ kViewAngleSig, 15, 19 }; // clientActive.clViewangles[0]
static symbol<float> cl_viewangle_yaw{ kViewAngleSig, 30, 34 };   // clientActive.clViewangles[1]
static symbol<unsigned int> cl_snap_ps_pm_flags{ kViewAngleSig, 46, 54 };

// This same address is ALSO the flag word CreateCmd itself branches on
// (confirmed via disassembly this session): bit 0x800 skips a pitch-clamp
// block, and bit 0x80000 dispatches to a wholly separate remote-control
// input branch (sub_F73A0, writes usercmd_s::remoteControlAngles --
// see Gamepad::CL_GamepadMove's own remote-control handling) INSTEAD of
// the normal CL_CmdButtons/CL_KeyMove/CL_MouseMove/LocationSelectionInput
// branch. Several unrelated "special input mode" bits living in one word
// that CreateCmd itself branches on looks more like a synthesized/cached
// input-mode flags word than genuine playerState_s::pm_flags -- which
// means cl_snap_ps below (computed as this address minus offsetof(pm_flags))
// is UNCONFIRMED as a real playerState_s*, despite its name/existing use
// (Gamepad::UpdateVibration). Worth independently re-deriving separately;
// not changed here since nothing in this pass depends on cl_snap_ps being
// correct. Named separately from cl_snap_ps_pm_flags (same address) so
// this specific, confirmed use -- reading the remote-control dispatch bit --
// doesn't inherit any of that naming uncertainty.
static symbol<unsigned int> cl_special_input_flags{ []() -> void*
{
	return cl_snap_ps_pm_flags.get();
} };

// clientActive's per-frame weapon-fire kick angle, added on top of
// clViewangles right before ANGLE2SHORT-encoding into usercmd_s::angles --
// confirmed by disassembling retail x64's own CreateCmd tail call
// (sub_F6B70 in the iw4mp_2013 IDA dump): it computes
// cmd->angles[i] = (int)((clViewangles[i] + kickAngle[i]) * (65536/360) + 0.5)
// for i in {pitch, yaw, roll}, i.e. kick is folded in at the very last
// encode step, NOT a render-only overlay independent of the outgoing
// usercmd. kickAngle sits at a fixed -0x40 (pitch) / -0x3C (yaw) byte
// offset from clViewangles in this exact binary (0x6D2038/0x6D203C vs
// 0x6D2078/0x6D207C) -- independently cross-checked against the Xbox 360
// PDB debug build, whose equivalent cgameKickAngles field sits exactly
// 0x40 bytes before viewangles too (0x3324 vs 0x3364), so this relative
// layout is stable across both builds despite very different absolute
// addresses/ABIs. Written by a small setter (sub_F54A0) called once per
// cgame frame with the decayed kickAngles+offsetAngles sum.
static symbol<float> cl_kick_angle_pitch{ []() -> void*
{
	auto* const pitch = cl_viewangle_pitch.get();
	return pitch ? reinterpret_cast<char*>(pitch) - 0x40 : nullptr;
} };
static symbol<float> cl_kick_angle_yaw{ []() -> void*
{
	auto* const pitch = cl_viewangle_pitch.get();
	return pitch ? reinterpret_cast<char*>(pitch) - 0x3C : nullptr;
} };
static symbol<float> cl_cgameMaxYawSpeed{ "48 8B 05 ? ? ? ? F3 0F 10 05 ? ? ? ? 0F 2F C4 F3 0F 10 58 10 76 04 F3 0F 5D D8 49 8D 4A 14"_s, 11, 15 };
static symbol<float> cl_cgameMaxPitchSpeed{ "48 8B 05 ? ? ? ? F3 0F 10 05 ? ? ? ? 0F 2F C4 F3 0F 10 58 10 76 04 F3 0F 5D D8 49 8D 4A 50"_s, 11, 15 };
static symbol<playerState_s> cl_snap_ps{ []() -> void*
{
	auto* const pm_flags = cl_snap_ps_pm_flags.get();
	return pm_flags ? reinterpret_cast<char*>(pm_flags) - 0xC : nullptr;
} };
static symbol<playerState_s> cg_predictedPlayerState{ "48 89 5C 24 ? 48 89 74 24 ? 57 48 83 EC 40 0F 29 74 24 ? 48 8D 0D ? ? ? ?"_s, 23, 27 };
static const char* const kAimAssistInitSig = "48 89 5C 24 ? 57 48 81 EC B0 00 00 00 48 63 C1 33 D2 48 69 C8 60 0E 00 00 0F 29 B4 24 A0 00 00 00 48 8D 05 ? ? ? ? 41 B8 60 0E 00 00 48 03 C8 E8 ? ? ? ? F3 0F 10 35 ? ? ? ? 48 8D 3D ? ? ? ?"_s;
static symbol<AimAssistGlobals> aaGlobArray{ kAimAssistInitSig, 36, 40 };
// The response-curve graph this signature also resolves (aaInputGraph, at
// disp offsets 65/69) used to be read here too, but the engine function
// that evaluated it (GraphFloat_GetValue) was optimized out of retail --
// see gamepad.cpp's top-of-file comment. Removed as dead/unused rather
// than kept around unread.
static symbol<bool(int localClientNum, usercmd_s* cmd)> LocationSelectionInput{ "48 89 5C 24 ? 56 48 83 EC 70 83 3D"_s };
static const char* const kMouseSelectDeltaSig = "8B 0D ? ? ? ? 03 0D ? ? ? ? 66 0F 6E F9 8B 0D ? ? ? ? 03 0D ? ? ? ?"_s;
static symbol<int> mouseSelectDeltaX{ kMouseSelectDeltaSig, 8, 12 }; // int[2], index by mouseSelectDeltaFlip
static symbol<int> mouseSelectDeltaY{ kMouseSelectDeltaSig, 24, 28 }; // int[2], index by mouseSelectDeltaFlip
static symbol<unsigned int> mouseSelectDeltaFlip{ []() -> void*
{
	auto* const deltaX = mouseSelectDeltaX.get();
	return deltaX ? reinterpret_cast<char*>(deltaX) + 0x10 : nullptr;
} }; // 0 or 1

static symbol<void(unsigned int notifyListOwnerId, unsigned int stringValue, VariableValue* top)> VM_Notify{ "4C 89 44 24 ? 89 54 24 ? 89 4C 24"_s };



static symbol<gentity_s> g_entities{ "48 8D 05 ? ? ? ? 48 2B C8 48 B8 47 53 E7 D7 1E 72 59 31 48 F7 E9 48 C1 FA 07"_s, 3, 7 };

// Client-side entity array (centity_s-equivalent, cg_entitiesArray[0] in
// the PDB build) -- NOT the same array as g_entities (server-side
// gentity_s), and needed separately since aim assist runs client-side
// and must work even when not hosting. Found via sub_D41B0 (a tiny
// bounds-checked "get entity N" accessor: `edx>=0x800 ? fallback :
// unk_59EB20 + 544*edx`), and independently re-confirmed against three
// more small accessors (sub_D4180/sub_D6300/sub_D63D0/sub_B24E0/
// sub_297E80) that all read/write the exact same byte offsets relative
// to this same base:
//   - per-entity stride: 0x220 (544) bytes -- NOT structs.h's guessed
//     centity_s size (0x200/512), same class of unverified-struct-size
//     issue hit repeatedly this session.
//   - offset 32: origin[3] (float) -- confirmed at 2 independent sites.
//   - offset 44: angles[3] (float) -- inferred from a paired
//     origin/angles accessor (sub_D6300/sub_D63D0 both also touch
//     unk_59EB4C == this base + 44 right alongside the origin read).
//   - offset 488, bit 0: "active"/valid flag -- confirmed at 3
//     independent sites (sub_D4180, sub_B24E0, sub_297E80).
//   - offset 236 (DWORD): some type/state discriminator (checked against
//     several different values across sites) -- NOT relied upon; the
//     simplified aim-assist target scan below only uses the offset-488
//     flag plus range/screen-bounds filtering instead of replicating
//     this field's exact semantics.
// Declared as a raw byte pointer (not a centity_s) so using it doesn't
// imply the rest of structs.h's centity_s layout is trustworthy.
static symbol<char> g_cgEntities{ "81 FA 00 08 00 00 7D ? 48 63 C2 48 8D 0D ? ? ? ?"_s, 14, 18 };

// --- Controller HUD asset loading (serenity_controller_common.ff etc,
// see serenity/asset_hooks.cpp) ------------------------------------------

// The engine's generic "open a game file by name, relative to the mod/base
// search paths" helper -- confirmed via decompile: formats "%s\%s%s" from
// an internally-resolved base directory plus these two params, then calls
// CreateFileA(..., GENERIC_READ, FILE_SHARE_READ, OPEN_EXISTING,
// FILE_FLAG_OVERLAPPED|FILE_FLAG_SEQUENTIAL_SCAN, ...). DB_LoadXAssets
// below calls this with (someModPathFragment, "<zoneName>.ff") to open a
// zone file, which is what asset_hooks.cpp actually needs to intercept --
// the filename arg is always exactly "<zoneName>.ff" for zone loads, no
// path prefix, so matching it directly (not the resolved full path) is
// enough to redirect a specific zone.
static symbol<HANDLE(const char* subdir, const char* filename)> Sys_CreateFile{ "48 89 5C 24 ? 57 48 81 EC 40 01 00 00 48 8B DA 48 8B F9 E8"_s };

// Loads a single named zone (a real .ff file this mod ships, e.g.
// "serenity_controller_common") -- confirmed via decompile: formats
// "<zoneName>.ff", opens it via Sys_CreateFile above (falling back to
// patch/ez_/dlc name-prefix variants on failure, then logging an error),
// records it in the engine's loaded-zone table, and parses it. `flags` is
// the same DB_ZONE_* bitmask as XZoneInfo::allocFlags (structs.h) --
// DB_ZONE_COMMON_LOC (0x1) for a zone that should stay loaded like the
// game's own "common"/"common_mp" zones do, matching the reference
// implementation's own AllocFlags choice for this exact use case.
static symbol<int(const char* zoneName, int flags)> DB_LoadXAssets{ "40 53 56 41 56 48 81 EC 20 01 00 00 44 8B F2 4C 8D 05 ? ? ? ? 48 8B F1"_s };

// Rebuilds the sv_referencedFFNames/sv_referencedFFCheckSums dvars (the
// list of zones a connecting client is required to already have) whenever
// hosting. asset_hooks.cpp hooks this to strip this mod's own zone name
// back out of both dvars right after the real function runs, so hosting a
// server never forces other players to also have this purely-cosmetic
// client-side zone -- both dvars are plain space-separated strings,
// read/written through this project's existing Dvar::Var("name") bare
// lookup (dvar.h), no new symbol needed for the dvars themselves.
static symbol<void()> SV_UpdateReferencedFiles{ "40 53 48 83 EC 30 E8 ? ? ? ? E8 ? ? ? ? 4C 8D 0D ? ? ? ?"_s };

// The statically-linked CRT's own low-level POSIX-style file I/O
// primitives (fopen/fread/fseek/ftell/fclose are all built on exactly
// these four internally) -- confirmed via decompile by tracing forward
// from real CRT internals (the sopen_s/CreateFileW dispatch chain) rather
// than backward from a guessed fopen shape. Hooking at this level instead
// of fopen/fread/etc directly is deliberately MORE robust, not a
// consolation: it transparently catches both a real buffered fopen() path
// (if one exists and is actually called) AND any code that uses these
// low-level primitives directly, with no need to separately locate the
// buffered FILE* layer at all.
static symbol<int(const char* path, int oflag, int pmode)> _open{ "48 8B C4 89 50 10 4C 89 40 18 4C 89 48 20 48 83 EC 28 48 8D 40 18"_s };
static symbol<int(int fd, void* buffer, unsigned int count)> _read{ "48 89 54 24 10 53 55 57 41 54 41 55 41 56 41 57 48 83 EC 60 4C 63 E1 4C"_s };
static symbol<long(int fd, long offset, int origin)> _lseek{ "48 89 5C 24 08 48 89 7C 24 10 55 48 8B EC 48 83 EC 60 48 83 65 C0 00 83 3D ? ? ? ? 00 C6 45 D0 00 C6 45 E8 00 C6 45 F0 00 C6 45 F8 00 75 10 0F 10 05 ? ? ? ? C6 45 E8 01 F3 0F 7F 45 D8 4C 8D 4D C0 E8 67 FE FF FF"_s };
// Not a byte-pattern signature: confirmed via decompile to be one of a
// byte-for-byte IDENTICAL pair of functions in this binary (the other,
// at a fixed +0x15C offset, is the internal "_close_nolock" variant this
// one calls through to after its own fd-validation -- both compile down
// to the exact same bytes because their respective inner-call targets
// happen to sit at the same relative distance from each caller, so no
// byte pattern of any practical length can distinguish them). This is
// exactly the documented case _b() exists for (see its own comment,
// game.h) -- _b() is itself safe to call from a global's static
// initializer regardless of translation-unit init order (a
// function-local static handles the module-base lookup lazily), so this
// needs no additional resolver wrapper the way an unsafe eager
// GetModuleHandle call would.
static symbol<int(unsigned int fd)> _close{ 0x346BC8_b };

// --- Controller-icon HUD glyph rendering ---------------------------------
// Confirmed via decompile against a full-debug-symbols Infinity Ward dev
// build (a separate loaded IDA project, "iw4mp-pdb", of an internal build
// whose asserts reference c:\trees\iw4build1-iw\iw4\code_source\src\
// gfx_d3d\r_font.cpp) which gave 100%-authoritative signatures/struct
// layouts for R_GetCharacterGlyph and RB_DrawCharInSpace to cross-check
// against. Font_s/Glyph's field layout in structs.h already matches this
// ground truth exactly (fontName@0, pixelHeight@8, glyphCount@0xC,
// material@0x10, glowMaterial@0x18, glyphs@0x20 for Font_s; the 24-byte
// Glyph with s0/t0/s1/t1 UVs at +8/+0xC/+0x10/+0x14) -- confirmed by
// decompiling this exact function and seeing it index glyphs@0x20 with a
// 24-byte (sizeof(Glyph)) stride and read glyphCount@0xC for its binary
// search bound.
//
// Takes a Font_s* and a glyph/character code: for ASCII 0x20-0x7F, directly
// indexes font->glyphs[letter-32]; otherwise (the 0-31 range controller
// button-icon glyphs use) binary-searches font->glyphs[96..glyphCount-1]
// comparing .letter, falling back to the "missing glyph" slot
// font->glyphs[14] if not found. Hooked so letter<32 can be redirected to
// a dedicated controller-icon Font_s's glyphs instead of the caller's own
// font (which normally has no real entries in that range) -- same idea as
// the reference mod's R_GetCharacterGlyph hook.
static symbol<Glyph*(Font_s* font, unsigned int letter)> R_GetCharacterGlyph{ "48 83 EC 08 8D 42 E0 44 8B CA 4C 8B D9 83 F8 5F 77 ? 48 8D 14 40 48 8B 41 20 48 8D 04 D0 48 83 C4 08"_s };

// The x64 retail build's per-glyph draw call -- NOT the same code shape as
// the reference mod's tess-based 3D-world RB_DrawCharInSpace (this is a
// separate, simpler 2D/UI immediate-mode textured-quad batcher used for
// menu/HUD text), but it's the function that actually determines which
// Material* a given glyph quad gets drawn with, confirmed via decompile:
// its `a1` param is read directly from Font_s::material/glowMaterial by
// its caller (the big text-draw function containing the
// R_GetCharacterGlyph call site above) and used as the batch/texture key;
// its `a8` param is the Glyph* for the character currently being drawn
// (its glyph->s0/t0/s1/t1 fields, read via a8[2..5], become the quad's
// UVs). This is the injection point for substituting a controller-icon
// style Material* in place of whatever material the calling UI text was
// already using, for glyph codes in the icon range -- the a1 override
// equivalent of the reference mod's RB_DrawCharInSpace/Current_FontMaterial
// hook. Named for what it does rather than reusing the reference's
// (inaccurate, for this build) function name.
static symbol<void*(void* material, __int64 a2, __int64 a3, __int64 a4, int a5, int a6, int a7, Glyph* glyph, int a9)> UI_DrawGlyphQuad{ "48 83 EC 78 48 8B 41 ? 0F 28 E1"_s };

// (type, name) -> XAssetHeader (returned as a plain pointer here -- the
// union is a single pointer-sized value, so no ABI risk in treating it as
// void* and casting to the member needed). Confirmed via decompile: the
// font-registration wrapper (itself confirmed against Font_s::pixelHeight
// @ offset+8) calls this with ASSET_TYPE_FONT (24) as the fixed first arg,
// forwarding straight through to it and returning its result -- exactly
// DB_FindXAssetHeader's documented behavior (look up an already-loaded
// XAsset by type+name; loads/blocks if not yet resident, matching the
// thread-synchronization logic visible in its decompiled body).
static symbol<void*(int type, const char* name)> DB_FindXAssetHeader{ "48 89 5C 24 ? 48 89 6C 24 ? 48 89 74 24 ? 48 89 7C 24 ? 41 56 48 83 EC 40 4C 8B F2 8B E9"_s };

// Zone-stream-header validation helper called once by DB_LoadXAssets's own
// stream parser (confirmed via decompile: `sub_118070(magic != "IWffu100")`,
// a bare statement -- its return value is never used by the caller). Its
// own logic is a genuine bug for the unsigned ("IWffu100") zone magic every
// zone this project embeds uses: `v1 = "file not supported"; if (a1) v1 =
// 0; if (v1 || sub_117B90(...)) print("Disc read error.");` -- since a1 is
// 0 for the unsigned magic, v1 stays non-null and the check
// UNCONDITIONALLY prints "Disc read error." and fails, WITHOUT ever
// calling sub_117B90 at all (short-circuit OR). That's a real problem, not
// just a cosmetic one -- sub_117B90 is the function that actually calls
// zlib's inflateInit2 (confirmed via sub_2C9090's own error-code/signature
// matching: `sub_2C9090(a1, 15, a2, a3)` = `inflateInit2_(strm,
// windowBits=15, version, streamSize)`, NOT encryption despite the
// surrounding naming). So the unsigned path in this build was NEVER
// wired to actually initialize decompression at all -- simply
// bypassing/no-op'ing this function (an earlier, incomplete attempt at
// this fix) leaves inflateInit2 uncalled and decompression silently
// broken, which just moves the "Disc read error." to one of the OTHER 4
// call sites sub_118400/sub_1182D0/sub_1181C0 have for "not enough
// buffered data available." The real fix (asset_hooks.cpp's hook) calls
// through to the genuine sub_117B90/inflateInit2 setup with the SAME
// (unsigned, isSignedMagic=0) value the original buggy short-circuit
// skipped -- see DB_InitZoneDecompression/DB_ZoneStreamBufferAddr/
// DB_ZoneFileHandleSlot below, all resolved from this exact call site's
// own instructions (confirmed via disasm at 0x118088-0x11809c: `mov r8,
// cs:qword_D36790` / `add r8, 8` / `lea rcx, off_D367E8` / `call
// sub_117B90`).
static symbol<__int64(unsigned int isSignedMagic)> DB_ValidateZoneMagic{ "48 83 EC 28 33 D2 48 8D 05 ? ? ? ? 85 C9 48 0F 45 C2 48 85 C0"_s };

// Address of `off_D367E8` (a raw zone-decompression stream-state struct,
// NOT its value -- this global itself gets passed as sub_117B90's 1st
// arg by reference, i.e. `&off_D367E8`, matching the `lea rcx,
// off_D367E8` instruction this is anchored on) and the ADDRESS of
// `qword_D36790` (a per-zone-file-record pointer whose VALUE, plus 8
// bytes, becomes sub_117B90's 3rd arg -- matching `mov r8,
// cs:qword_D36790` / `add r8, 8`; dereference this symbol's own .get()
// once to read that value before adding 8). Both anchored on the SAME
// unique 20-byte instruction sequence inside DB_ValidateZoneMagic itself.
static symbol<void*> DB_ZoneStreamBufferAddr{ "4C 8B 05 ? ? ? ? 8B D1 49 83 C0 08 48 8D 0D ? ? ? ?"_s, 16, 20 };
static symbol<void*> DB_ZoneFileHandleSlot{ "4C 8B 05 ? ? ? ? 8B D1 49 83 C0 08 48 8D 0D ? ? ? ?"_s, 3, 7 };

// The real zlib decompression setup DB_ValidateZoneMagic's own bug skips
// for the unsigned zone magic (see its comment above) -- confirmed via
// decompile to be `dword_D30680 = isSignedMagic;` (controls which
// decompression code path sub_117960 takes later -- correctly 0/unsigned
// for every zone this project embeds, keeping it on the SIMPLE
// unverified inflate path rather than the signed-block-verified one that
// needs a format this project can't produce) followed by
// `sub_2C9250(streamState-or-shuffled-copy, "1.1.4", 80)` = real zlib
// inflateInit2. Takes (streamStateAddr, isSignedMagic, fileHandleValuePlus8).
static symbol<int(void* streamState, int isSignedMagic, void* zoneHandlePlus8)> DB_InitZoneDecompression{ "48 89 5C 24 ? 48 89 74 24 ? 57 48 83 EC 20 49 8B F8 8B DA"_s };

// Allocates a new XAsset entry of the given type from that type's own free
// pool (asserts/errors "Exceeded limit of %d '%s' assets" if the pool is
// exhausted, "Could not allocate asset - increase XASSET_ENTRY_POOL_SIZE"
// if the entry freelist itself is empty). Confirmed via decompile: pops an
// entry off a freelist, calls a per-type constructor from a type-indexed
// function table, stores the constructor's result (the real header
// pointer) at entry+8, the zoneId at entry+16, and the type at entry+0 --
// exactly the "entry whose +8 offset holds the XAssetHeader pointer"
// shape an independent reference x64 controller-icon mod (source seen
// this session, not part of this repo) uses to build Material/GfxImage
// XAssets at runtime without ever loading a zone, working around the
// same x86-FastFile "Disc read error" wall this project spent extensive
// effort on before finding that reference. See controller_icons.cpp's
// runtime material/image construction for the actual usage.
static symbol<void*(unsigned int type, char zoneId)> DB_AllocXAssetEntry{ "48 89 5C 24 ? 48 89 6C 24 ? 56 57 41 56 48 83 EC 20 48 8B 3D"_s };

// Converts a numeric key code into a display string (e.g. "CTRL", "A",
// or -- for an unrecognized/unmapped keynum -- a "0xXX" hex-string
// fallback). Confirmed via decompile (sub_EF820, returns aKeyNotFound/
// aOutOfRange for -1/>0xFF, matches a keyname table by walking
// {name,keynum} pairs otherwise) cross-checked against a leaked PDB dev
// build's own `Key_KeynumToString` (mcp__iw4mp-pdb__* IDA project,
// 0x82218f60) -- same overall structure, but the PDB build additionally
// has a shortcut this x64 retail build is missing entirely: for the
// localized/`translate` case, if the keynum is a valid gamepad button
// (`Key_IsValidGamePadChar`), it returns a raw 1-byte string containing
// the keynum itself instead of doing a keyname-table lookup. Since PC
// retail's keyname tables have no real entries for controller buttons
// (this project's own established finding -- the native GPad_*/
// IN_Gamepads* subsystem was never compiled into PC retail), an
// unrecognized controller keynum here falls through to the hex-string
// fallback, which is the literal "hex value" symptom
// controller_binding_display.cpp's hook fixes by restoring the PDB
// build's own shortcut.
static symbol<char*(unsigned int keynum, int translate)> Key_KeynumToString{ "48 89 5C 24 ? 57 48 83 EC 20 48 63 D9 8B FA 83 FB FF"_s };
static symbol<char*(const char* pszInputBuffer, const char* pszMessageType, msgLocErrType_t errType)> SEH_LocalizeTextMessage{ "44 89 44 24 ? 48 89 54 24 ? 48 89 4C 24 ? 53 55 56 57 41 54 41 55 41 56 41 57 48 81 EC ? ? ? ? 8B 1D"_s };

// Draws one action-slot HUD icon (equipment/killstreak/weapon quick-select
// prompt) per call -- this build's equivalent of CG_DrawPlayerActionSlot.
// Signature confirmed via manual disasm (Hex-Rays cannot decompile this
// function even after force_recompile -- likely an unusual manual
// register-spill prologue, not a jump table): (unsigned int localClientNum,
// void* rect [4 floats x/y/z/w + 2 bytes alignment, at +0x0/+0x4/+0x8/+0xC/
// +0x10/+0x11], float textAlignX, float textAlignY, unsigned int
// actionSlotIndex, float* color [4 floats], __int64 font, int
// textAlignMode, int alignOrg, int alignScreen).
//
// Confirmed via a dedicated read-only research pass this session: only
// READS the 3 per-slot global arrays it indexes by actionSlotIndex
// (dword_4769A0 + actionSlotIndex*4 + 0x450/0x460/0x470) and a separate
// global (dword_4EC2BC, 25 xrefs, all inside other CG_Draw*-shaped HUD
// functions -- consistent with a shared "current client being rendered"
// context global, not input-handling state) -- zero writes to any of them
// found in this function's disassembly. Its only caller (sub_DDFC0, a
// large per-frame HUD-element dispatch function) does not appear to do
// input processing either. This is why hooking it -- PROVIDED the hook
// always calls the real original unconditionally and never uses
// actionSlotIndex outside the 0-3 range the stock caller already
// guarantees (no bounds check exists inside this function for that) -- is
// believed safe, unlike an independent reference x64 controller-icon mod's
// own earlier attempt at this exact HUD element, which their own source
// comments say caused "a live controller-input regression" before they
// rolled back to a read-only diagnostic probe. That reference project's
// hooking mechanism was a hand-rolled, fixed-byte-count inline patcher
// (fragile -- a miscounted instruction boundary corrupts adjacent bytes);
// this project uses Detours (a proper trampoline generator) for every
// hook, substantially mitigating that specific failure mode.
//
// actionSlotIndex-to-D-pad-direction mapping (confirmed via disasm of the
// caller, sub_DDFC0: a jump-table case range 0xAB-0xAE computes
// `actionSlotIndex = caseValue - 0xAB`, and the four case labels'
// referenced console-command strings are literally "actionslot 1"/"2"/
// "3"/"4" in sequence -- cross-referenced against this project's OWN
// already-confirmed gamepad.cpp DEFAULT_COMMANDS table, which binds
// K_DPAD_UP/DOWN/LEFT/RIGHT to "+actionslot 1"/"2"/"3"/"4" respectively):
// actionSlotIndex 0=DPAD_UP, 1=DPAD_DOWN, 2=DPAD_LEFT, 3=DPAD_RIGHT. High
// confidence (exact case-arithmetic plus matching command-string order),
// but not independently confirmed against the actual HUD element
// definition asset itself (that data lives outside the exe).
static symbol<__int64(unsigned int localClientNum, void* rect, float textAlignX, float textAlignY, unsigned int actionSlotIndex, float* color, __int64 font, int textAlignMode, int alignOrg, int alignScreen)> CG_DrawPlayerActionSlot{ "48 8B C4 48 89 58 ? 48 89 70 ? 48 89 78 ? 55 41 54 41 56"_s };

// Draws ONE character/glyph at a screen position -- a small, fully traced
// (49 instructions, single early-exit branch, clean return) wrapper built
// directly on top of R_GetCharacterGlyph (sub_1A950) and UI_DrawGlyphQuad
// (sub_4DE10), both already confirmed and hooked by this project
// (controller_icons.cpp). Confirmed via disasm (Hex-Rays decompiles this
// one fine, but its variable naming for 3 pass-through args was
// unreliable, so this signature is from register/stack-slot tracing, not
// the raw decompiler output): (void* material, unsigned char letter,
// float x, float y, float shadowOffsetX, float shadowOffsetY, void* font,
// float widthScale, float heightScale, int color). Internally: `glyph =
// R_GetCharacterGlyph(font, letter); UI_DrawGlyphQuad(material, x,
// glyph->dx*heightScale + y, glyph->pixelWidth*widthScale,
// glyph->pixelHeight*heightScale, shadowOffsetX, shadowOffsetY, glyph,
// color)` (approximately -- the exact position-composition arithmetic
// wasn't the point of tracing this, since letter codes 0-31 always route
// through this project's OWN glyph/material substitution hooks
// regardless of the font/material passed in, making the precise
// upstream math a don't-care for that range). Because letters 0-31
// unconditionally hit R_GetCharacterGlyphHook/UI_DrawGlyphQuadHook's own
// substitution logic (already proven safe/working for the controller-icon
// feature), calling this with a controller-icon letter code is exactly as
// safe as every other glyph this project already draws -- no new
// native-call-signature risk beyond what's already validated, unlike
// sub_F4190 (CG_DrawPlayerActionSlot's own icon-draw primitive, which has
// genuine unresolved parameter ambiguity -- see that symbol's comment).
static symbol<void*(void* material, unsigned char letter, float x, float y, float shadowOffsetX, float shadowOffsetY, void* font, float widthScale, float heightScale, int color)> RB_DrawCharacterAtPosition{ "48 89 5C 24 ? 57 48 83 EC 70 0F 29 74 24 ? 48 8B F9"_s };
