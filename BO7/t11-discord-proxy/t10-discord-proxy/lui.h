#pragma once

#include <cstdint>

// Loads LUI Lua files from disk in place of the game's (what Saturn's Assets\Lua folder does). Every *.lua under dir
// replaces the game's Lua module with the same relative path: redux\lui\ui\LUIFPSCounter.lua is ui/LUIFPSCounter.lua.
// Files are read again when they change, so a LUI reload picks up edits.
namespace lui
{
    // Relative to the game's exe directory.
    inline constexpr char dir[] = "redux\\lui";

    // Hooks the Lua file reader. Call once the game's code is unpacked.
    void install();

    // From the asset lookup: our stand-in luafile asset for this name hash, or nullptr.
    void* find(uint64_t name);
}
