#pragma once

// The player level the menus show offline, from <game>\players\progression.txt (rank, xp, prestige; edited by hand).
// From version_dll_source/progression.c, without its match-script side. Rank and xp are capped at the top of the MP
// rank table (rank 999, 46511999 xp).
//
// The frontend level comes from the online progression service. Its reply handler 0x9c6ba40 (service object
// 0xd902db0, per controller c at +c*0x20) keeps xp = dword[+0x50] + dword[+0x78], rank = qword[+0x58] + qword[+0x80]
// (shown capped at 999) and prestige = qword[+0x60], then sets the controller models
// progression.<c7091fb2a7344c70>.xp/rank/prestige; the Level & Rewards panel reads the xp from the global model
// progression.<c709...>.<89dce07ddb4cf2c0>. Offline nothing answers, so the level stays 1.
namespace progression
{
    // Reads the file (writing a default one if there is none) and starts a thread that puts its values into the
    // service cache and the models for controller 0 every second (they get reset to 0), rereading the file when it
    // changes.
    void start();
}
