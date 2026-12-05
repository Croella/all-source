#pragma once

// The local player as a lobby/party member offline, so the party list shows them with their own profile (operator,
// name). From version_dll_source/lobby.c.
//
// Lobby/party sessions (party 0xe4ae308, game lobby 0xe4f6ff8) keep members at [session+0x20e8], 0x160 bytes each:
// name +0x68, XUID +0x110, platform id +0x118, isMyPlayer flags +0x27 (bit 3), state +0x14a. When the local player is
// added (0x33af3e0 -> SetMemberName 0x33a5610), +0x118 gets the local XUID but +0x110 stays 0 offline, and everything
// that shows a member looks it up by +0x110 (member model builder; operator lookup 0x9595b50 -> 0x9ccf9a0 ->
// 0x9d0a9d0 xuid -> user handle). XUID 0 resolves to a non-local user without a profile, so the lobby showed the
// default operator.
namespace lobby
{
    // Hooks SetMemberName (fills +0x110 with the local XUID), the XUID -> user lookup (the local XUID gives the local
    // user) and the party UI frame (gives the local user its name), and starts a watcher that fills +0x110 whenever it
    // is found empty. Call once the game's code is unpacked.
    void install();
}
