#pragma once

// Diagnostic: when redux\textdump.on exists, writes the game's first code section as it is in memory to
// redux\textdump_<saturn|port>_<pid>.bin 10 seconds after the game's code is unpacked, so a run with Saturn's DLL and a
// run with the port can be compared byte for byte (what Saturn changes that the port doesn't, or what the game puts
// back). Format: "TXD1", u64 image base, u32 section count, then per section u32 rva, u32 size and its bytes
// (uncommitted pages zeroed).
namespace textdump
{
    void start();
}
