#pragma once

#include "structs.h"

// --- Dvar registration -------------------------------------------------
static symbol<dvar_t* (const char* dvarName, bool value, unsigned short flags, const char* description)> Dvar_RegisterBool{ "48 89 5C 24 ? 48 89 6C 24 ? 48 89 74 24 ? 57 48 83 EC 70 8B 05 ? ? ? ? 48 8B F9 B9 20 00 00 00"_s };
static symbol<dvar_t* (const char* dvarName, float value, float min, float max, unsigned short flags, const char* description)> Dvar_RegisterFloat{ "48 89 5C 24 ? 48 89 74 24 ? 57 48 83 EC 60 F3 0F 10 44 24"_s };
static symbol<dvar_t* (const char* dvarName, float x, float y, float min, float max, unsigned short flags, const char* description)> Dvar_RegisterVec2{ "48 89 5C 24 ? 48 89 74 24 ? 57 48 83 EC 60 F3 0F 10 84 24 ? ? ? ? 48 8B D9 65 48 8B 14 25 ? ? ? ? 8B 05 ? ? ? ? 8B BC 24 ? ? ? ? B9 20 00 00 00"_s };
static symbol<dvar_t* (const char* dvarName, float x, float y, float z, float min, float max, unsigned short flags, const char* description)> Dvar_RegisterVec3{ "48 89 5C 24 ? 48 89 74 24 ? 57 48 83 EC 60 F3 0F 10 84 24 ? ? ? ? 48 8B D9 65 48 8B 14 25 ? ? ? ? 8B 05 ? ? ? ? 8B BC 24 ? ? ? ? F3 0F 11 4C 24"_s };
static symbol<dvar_t* (const char* dvarName, float x, float y, float z, float w, float min, float max, unsigned short flags, const char* description)> Dvar_RegisterVec4{ "48 89 5C 24 ? 48 89 74 24 ? 57 48 83 EC 60 F3 0F 10 84 24 ? ? ? ? 48 8B D9 65 48 8B 0C 25"_s };
static symbol<dvar_t* (const char* dvarName, int value, int min, int max, unsigned short flags, const char* description)> Dvar_RegisterInt{ "48 89 5C 24 ? 48 89 74 24 ? 57 48 83 EC 60 8B 05"_s };
static symbol<dvar_t* (const char* dvarName, const char** valueList, int defaultIndex, unsigned short flags, const char* description)> Dvar_RegisterEnum{ "48 89 5C 24 ? 48 89 74 24 ? 57 48 83 EC 60 33 C0"_s };
static symbol<dvar_t* (const char* dvarName, const char* value, unsigned short flags, const char* description)> Dvar_RegisterString{ "48 89 5C 24 ? 48 89 6C 24 ? 48 89 74 24 ? 57 48 83 EC 70 8B 05 ? ? ? ? 48 8B F9 48 89 54 24"_s };
static symbol<dvar_t* (const char* dvarName, float r, float g, float b, float a, unsigned short flags, const char* description)> Dvar_RegisterColor{ "48 8B C4 48 89 58 ? 48 89 70 ? 57 48 81 EC D0 00 00 00 0F 29 70"_s };
static symbol<dvar_t* (const char* dvarName, float x, float y, float z, float max, unsigned short flags, const char* description)> Dvar_RegisterVec3Color{ "48 89 5C 24 ? 48 89 74 24 ? 57 48 83 EC 60 65 48 8B 14 25"_s };

// --- Dvar lookup / get ---------------------------------------------------
static symbol<dvar_t* (const char* dvarName)> Dvar_FindVar{ "48 89 5C 24 ? 57 48 83 EC 20 48 89 6C 24"_s };
static symbol<char* (const char* dvarName)> Dvar_GetString{ "48 83 EC 28 E8 ? ? ? ? 48 85 C0 75 ? 48 8D 05 ? ? ? ? 48 83 C4 28"_s };
static symbol<char* (const char* dvarName)> Dvar_GetVariantString{ "48 83 EC 38 E8 ? ? ? ? 48 85 C0"_s };
static symbol<void(const char* dvarName, float* expandedColor)> Dvar_GetUnpackedColorByName{ "40 53 48 83 EC 20 48 8B DA E8 ? ? ? ? 48 85 C0"_s };
static symbol<const char* (const dvar_t* dvar)> Dvar_DisplayableValue{ "48 83 EC 38 0F 10 41 ? 48 8D 54 24 ? 0F 29 44 24 ? E8 ? ? ? ? 48 83 C4 38 C3 CC CC CC CC 83 79"_s };

// --- Dvar set -------------------------------------------------------------
static symbol<void(const dvar_t* dvar, bool enabled)> Dvar_SetBool{ "48 83 EC 38 80 79 ? ? 75 ? 88 54 24 ? EB ? 84 D2 4C 8D 05"_s };
static symbol<void(const char* dvarName, bool value)> Dvar_SetBoolByName{ "48 89 5C 24 ? 57 48 83 EC 30 0F B6 DA"_s };
static symbol<void(const dvar_t* dvar, float value)> Dvar_SetFloat{ "40 53 48 83 EC 50 80 79"_s };
static symbol<void(const char* dvarName, float value)> Dvar_SetFloatByName{ "48 89 5C 24 ? 57 48 83 EC 60 0F 29 74 24 ? 48 8B F9"_s };
static symbol<void(const dvar_t* dvar, int integer)> Dvar_SetInt{ "40 53 48 83 EC 50 0F B6 41"_s };
static symbol<void(const dvar_t* dvar, const char* value)> Dvar_SetString{ "40 53 48 81 EC 30 04 00 00 80 79"_s };
static symbol<void(const char* dvarName, const char* value)> Dvar_SetStringByName{ "48 89 5C 24 ? 48 89 74 24 ? 57 48 81 EC 30 04 00 00"_s };
static symbol<void(const char* dvarName, const char* string)> Dvar_SetFromStringByName{ "48 89 5C 24 ? 57 48 83 EC 20 48 8B DA 48 8B F9 E8 ? ? ? ? 48 8B D3 48 85 C0"_s };
static symbol<const dvar_t* (const char* dvarName, const char* string, unsigned int source)> Dvar_SetFromStringByNameFromSource{ "48 89 5C 24 ? 48 89 6C 24 ? 48 89 74 24 ? 57 48 83 EC 20 41 8B E8 48 8B FA"_s };
static symbol<void(const char* dvarName, const char* string)> Dvar_SetCommand{ "48 89 5C 24 ? 48 89 74 24 ? 57 48 83 EC 30 48 8B FA 48 8B F1"_s };
static symbol<void(const dvar_t* dvar, const DvarValue* value, unsigned int source)> Dvar_SetVariant{ "48 89 5C 24 ? 48 89 6C 24 ? 48 89 74 24 ? 57 48 83 EC 40 41 8B F0"_s };
static symbol<void(const dvar_t* dvar, const char* string, unsigned int source)> Dvar_SetFromStringFromSource{ "48 89 5C 24 ? 57 48 81 EC 40 04 00 00"_s };
static symbol<void(const dvar_t* dvar, unsigned int setSource)> Dvar_Reset{ "48 83 EC 38 0F 10 41 ? 44 8B C2"_s };

static symbol<const char* (unsigned int stringValue)> SL_ConvertToString{ "85 C9 74 ? 48 8B 05 ? ? ? ? 8D 0C 49 C1 E1 02 48 83 C0 04 48 03 C1 C3 33 C0"_s };
static symbol<unsigned int(unsigned int threadId)> Scr_GetSelf{ "8D 41 ? 48 8D 04 40 48 8D 0D ? ? ? ? 0F B7 04 C1 C3 CC CC CC CC CC CC CC CC CC CC CC CC CC 48 89 5C 24"_s };
static symbol<void(const char* value)> Scr_AddString{ "40 53 48 83 EC 20 48 8B D9 E8 ? ? ? ? 48 8B 05 ? ? ? ? 33 D2 48 8B CB C7 40 ? ? ? ? ? E8 ? ? ? ? 48 8B 0D ? ? ? ? 89 01 48 83 C4 20 5B C3 CC CC CC CC CC CC CC CC CC CC CC 40 53 48 83 EC 20 E8"_s };
static symbol<void(int value)> Scr_AddInt{ "40 53 48 83 EC 20 8B D9 E8 ? ? ? ? 48 8B 05 ? ? ? ? C7 40"_s };
static symbol<void(unsigned int entNum)> Scr_AddEntity{ "40 53 48 83 EC 20 8B D9 E8 ? ? ? ? 48 8B 05 ? ? ? ? 8B CB C7 40 ? ? ? ? ? 48 8B 05 ? ? ? ? 89 18 48 83 C4 20 5B E9 ? ? ? ? 40 53 48 83 EC 20 48 8B D9"_s };
static symbol<unsigned int(gentity_s* ent, int handle, unsigned int paramcount)> Scr_ExecEntThread{ "8B 09 45 8B C8 44 8B C2"_s };
static symbol<void(unsigned int handle)> Scr_FreeThread{ "0F B7 C9 E9"_s };

// The VM's single global stack-machine state (script call params AND
// return values live on its `top`-of-stack -- see gscr::hasperk for a
// reader). Verified against RAW DISASSEMBLY: Scr_AddInt's own signature
// above starts with `mov rax, cs:off_227B8B0`, whose RIP target IS the
// storage address of scrVmPub_t::top itself -- confirmed by dumping
// memory at that address minus 0x20 and finding localVars/maxStack/
// function_frame laid out exactly where scrVmPub_t predicts under
// natural x64 struct alignment (function_count's 4 bytes at +0x10 pad to
// +0x18 for function_frame's pointer, then top lands at +0x20). Also
// confirmed AddInt's push helper (sub_2276F0) ADVANCES top BEFORE
// writing the new value at the now-current *top -- i.e. top always
// points AT the most recently pushed value, not one past it, so a
// return value left on the stack is read at top[0]/top[-0], not top[-1].
static symbol<VariableValue*> scrVmPubTopSlot{ "40 53 48 83 EC 20 8B D9 E8 ? ? ? ? 48 8B 05 ? ? ? ? C7 40"_s, 16, 20 };
static symbol<scrVmPub_t> scrVmPub{ []() -> void*
{
	auto* const topSlot = scrVmPubTopSlot.get();
	return topSlot ? reinterpret_cast<char*>(topSlot) - 0x20 : nullptr;
} };
static symbol<unsigned int(const char* filename, const char* name)> Scr_GetFunctionHandle{ "48 89 5C 24 ? 48 89 74 24 ? 57 48 83 EC 30 48 8B F2"_s };

static symbol<void* ()> Scr_LoadScriptInternal{ "40 56 B8 70 20 00 00"_s };
static symbol<WeaponDef* (unsigned int weaponIndex)> BG_GetWeaponDef{ "48 8D 05 ? ? ? ? 48 8B 04 C8"_s };
static symbol<WeaponDef*> bg_weaponDefs{ "48 8D 05 ? ? ? ? 48 8B 04 C8"_s, 3, 7 };
static symbol<usercmd_s* (usercmd_s* result, int localClientNum)> CreateCmd{ "48 89 5C 24 ? 57 48 83 EC 30 0F 29 74 24 ? 48 8B D9"_s };
static symbol<void(int localClientNum, usercmd_s* cmd)> CL_MouseMove{ "48 89 5C 24 ? 57 48 81 EC A0 00 00 00 83 3D ? ? ? ? ? 48 8B DA"_s };
static symbol<bool(int localClientNum, int catcherBitmask)> Key_IsCatcherActive{ "85 15 ? ? ? ? 0F 95 C0"_s };
static symbol<void(int localClientNum, const char* text)> Cbuf_AddText{ "48 89 5C 24 ? 57 48 83 EC 20 8B F9 48 8B DA B9 24 00 00 00"_s };
static symbol<void(int localClientNum, int key, int down, unsigned int time)> CL_KeyEvent{ "48 89 5C 24 ? 48 89 74 24 ? 48 89 7C 24 ? 41 54 41 56 41 57 48 83 EC 20 41 8B F0"_s };
static const char* const kViewAngleSig = "84 C0 74 07 8B CF E8 ? ? ? ? F3 0F 10 35 ? ? ? ? 48 8D 05 ? ? ? ? F3 0F 10 2D ? ? ? ? 4C 69 D7 30 02 00 00 4C 03 D0 F7 05 ? ? ? ? 00 08 00 00"_s;
static symbol<float> cl_viewangle_pitch{ kViewAngleSig, 15, 19 }; // clientActive.clViewangles[0]
static symbol<float> cl_viewangle_yaw{ kViewAngleSig, 30, 34 };   // clientActive.clViewangles[1]
static symbol<unsigned int> cl_snap_ps_pm_flags{ kViewAngleSig, 46, 54 };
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
static symbol<GraphFloat> aaInputGraph{ kAimAssistInitSig, 65, 69 };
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

// --- G_Say ---------------------------------------------------------------
static symbol<void(gentity_s* ent, int mode, int forceOverride)> G_Say{ "40 55 57 41 56 48 8D AC 24 ? ? ? ? 48 81 EC 20 02 00 00"_s };
static symbol<char* (int startArg)> Cmd_ArgsFrom{ "4C 8B DC 49 89 5B ? 49 89 6B ? 49 89 7B ? 41 56 48 81 EC 20 04 00 00"_s };

static symbol<PartyData*> g_lobbyData{ "48 83 EC 28 45 33 C0 48 8D 0D ? ? ? ? 41 8D 50 02 E8 ? ? ? ? 45 33 C0 48 8D 0D ? ? ? ? 41 8D 50 02 48 83 C4 28 E9 ? ? ? ?"_s, 10, 14 };

static symbol<int> g_svsClientCount{ "48 89 5C 24 ? 57 48 83 EC 20 8B 05 ? ? ? ? 48 8D 1D ? ? ? ? 33 FF 85 C0 7E ? 0F 1F 00 83 3B 01 7E ? 48 8B CB E8 ? ? ? ? 8B 05"_s, 12, 16 };
static symbol<char> g_svsClients{ "48 89 5C 24 ? 57 48 83 EC 20 8B 05 ? ? ? ? 48 8D 1D ? ? ? ? 33 FF 85 C0 7E ? 0F 1F 00 83 3B 01 7E ? 48 8B CB E8 ? ? ? ? 8B 05"_s, 19, 23 };

// Per-slot stride of the svs.clients[] array (g_svsClients base above),
// i.e. sizeof(the real client_s) as laid out in the retail binary.
// Verified against RAW DISASSEMBLY of sub_24BFD0/sub_24BE40 (the real
// GSClientApprove_t/GSClientDeny_t Steam callback handlers) at three
// independent instruction sites: `cmp [rbx+43F20h], rax` for the
// steamID field, confirming a 0xA67B0 stride between slots. The
// decompiler's own pseudocode index (`(_QWORD*)i + 34788`) is
// misleading -- naively computed that's 34788*8 = 0x43EA0, 0x80 off
// from the real field offset -- and structs.h's own client_s size
// (0xA6790, static_assert disabled) is ALSO wrong; do not use either
// as a substitute for this value.
constexpr size_t kClientStride = 0xA67B0;

static symbol<int> svs_time{ "48 89 5C 24 ? 48 89 74 24 ? 57 48 83 EC 20 8B C1 33 F6 C1 E8 10 66 83 F8 01 75 ? 0F B7 C1 48 69 D8 B4 00 00 00 48 8D 05 ? ? ? ? 48 03 D8 EB ? E8 ? ? ? ? 48 8B DE E8 ? ? ? ? 83 F8 01 74 ? E8 ? ? ? ? 33 C9 E8 ? ? ? ? F3 0F 59 05 ? ? ? ? F3 0F 5A C0 E8 ? ? ? ? F2 0F 2C F8 85 FF 7F ? E8 ? ? ? ? 8B 0D ? ? ? ? 48 89 73 ? 03 CF 48 89 73 ? 48 89 73 ? 48 89 73 ? 48 89 73 ? 89 73 ? 48 89 73 ? 89 B3 ? ? ? ? 48 8B 74 24 ? 89 4B ? C7 03 05 00 00 00"_s, 112, 116 };

static symbol<void(int clientNum, unsigned int sendType, const char* message)> SV_GameSendServerCommand{ "83 F9 FF 75 ? 4D 8B C8"_s };
static symbol<void(PartyData* party, int localControllerIndex, int localClientNum)> PartyHost_Frame{ "44 89 44 24 ? 89 54 24 ? 57"_s };
static symbol<void(void* drop, const char* reason, bool tellThem)> SV_DropClient{ "48 89 5C 24 ? 55 41 56 41 57 48 81 EC"_s };
