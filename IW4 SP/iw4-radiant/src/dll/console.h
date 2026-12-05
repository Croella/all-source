#pragma once
#include <windows.h>

#include <cstdint>
#include <string>

// In-game console for iw4-redux (drawn with ImGui on the game's D3D9 device at Present), in the
// style of h1-mod's: `~` opens a one-line input with dvar/command suggestions (live values),
// Shift+`~` the full console with output. Replaces the game's own console, whose printing is
// compiled out of this SP build anyway (the output shown is ours: command echo, dvar queries, the
// map loader's log). Commands go to the game's command buffer (Cbuf_AddText) on its main thread.
namespace console {

// Checks the game build (code bytes at the RVAs this uses) and hooks the overlay into the D3D9
// hooks (volumetric::setOverlay). Without a match the console still opens but can't list or run
// anything; it says so.
std::string install(uint8_t* gameBase);  // returns a status line

// Adds a line to the output (any thread).
void print(const std::string& line);

// The game's cursor imports (the launcher points them here): while the console is open the game
// sees no mouse movement and can't recentre the cursor.
BOOL WINAPI gameGetCursorPos(LPPOINT p);
BOOL WINAPI gameSetCursorPos(int x, int y);

// Offline test hooks (iw4-redux's IW4R_CONSOLE_TEST): treat Shift as held for the toggle key, and
// save the next drawn console frame as a .bmp.
void testShift(bool down);
void testSnapshot(const std::string& bmpPath);

}  // namespace console
