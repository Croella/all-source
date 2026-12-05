#pragma once

struct scr_entref_t
{
    int16_t entnum;
    int16_t classnum;
    int16_t client;
};

enum scriptInstance_t
{
    SCRIPTINSTANCE_SERVER = 0,
    SCRIPTINSTANCE_CLIENT = 1,
};

enum : unsigned __int16
{
	DVAR_NONE = 0,	// No flags
	DVAR_ARCHIVE = 1 << 0,	// Set to cause it to be saved to config_mp.cfg of the client
	DVAR_LATCH = 1 << 1,	// Will only change when C code next does a Dvar_Get(), so it can't be changed
	// without proper initialization. Modified will be set, even though the value hasn't changed yet
	DVAR_CHEAT = 1 << 2,	// Can not be changed if cheats are disabled
	DVAR_CODINFO = 1 << 3,	// On change, this is sent to all clients (if you are host)
	DVAR_SCRIPTINFO = 1 << 4,
	DVAR_TEMP = 1 << 5, // Best educated guess
	DVAR_SAVED = 1 << 6,
	DVAR_INTERNAL = 1 << 7, // Best educated guess
	DVAR_EXTERNAL = 1 << 8,	// Created by a set command
	DVAR_USERINFO = 1 << 9,	// Sent to server on connect or change
	DVAR_SERVERINFO = 1 << 10, // Sent in response to front end requests
	DVAR_INIT = 1 << 11, // Don't allow change from console at all
	DVAR_SYSTEMINFO = 1 << 12, // Will be duplicated on all clients
	DVAR_ROM = 1 << 13, // Display only, cannot be set by user at all
	DVAR_CHANGEABLE_RESET = 1 << 14,
	DVAR_AUTOEXEC = 1 << 15, // isLoadingAutoExecGlobalFlag is always false so it should be never set by the game
};

union DvarValue
{
    int integer;
    bool enabled;
    const char* string;
};

// Real layout confirmed via decompile of sub_60FE70 (the engine's own
// "get current value as string" accessor, called from many places):
// for a non-enum dvar it returns a1[6] where a1 is treated as _DWORD* --
// i.e. the current value lives at byte offset 24, not 12. The previous
// offset-12 guess read garbage a few fields over as if it were a
// const char*, and constructing a std::string from it crashed the first
// time anything actually read ->current.string (confirmed live via
// Dvar_FindVar("mapname")->current.string in gsc_loader.cpp).
struct dvar_t
{
    char padding_0000[24];
    DvarValue current;
};