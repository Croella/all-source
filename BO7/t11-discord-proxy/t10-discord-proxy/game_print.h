#pragma once

// Fills the game's print functions whose output was compiled out, so what they print goes to the proxy log:
//   dlog:  DLog's log(fmt, ...) wrappers 0xaef97f0 (level 2) and 0xaef98c0 (level 0); both call slot +0x28 of the DLog
//          interface [0x14fcd550], which is `ret 0`
//   feed:  the store feed's leveled log 0x9da1150 (_, level, fmt, ...) and 0x9da11d0 (level, fmt, ...), which vsnprintf
//          into a stack buffer and drop it; only levels the game would print (<= [0x12f40fc8]+0x28)
//   net:   0xa21e980 (_, fmt, ...), the same for a network transport (nack/fragment messages)
//   lua:   Lua DebugPrint / DebugPrintLogFileOnly, whose prints 0x8d700f0 / 0x8d70120 are `xor eax, eax; ret`. Those
//          stubs are followed by unrelated code, so their one call each (0x8fc7bff / 0x8fc824f) is pointed at a
//          jump near the image instead.
// GSC print/println are builtins (builtins.cpp).
namespace game_print
{
    // Call once the game's code is unpacked.
    void install();
}
