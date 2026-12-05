#pragma once

#include <string>

// In-game console, ported from h1-mod's game_console (src/client/component/game_console.cpp). Tilde (or `) opens
// the input line, shift+tilde the output window too; Enter runs the line (commands, and dvars: `name` prints one,
// `name value` sets it), Tab completes a command or dvar name (dvar names from redux\dvars.txt), Up / Down go through
// the last commands, Page Up / Page Down or the mouse wheel scroll the output. The output window shows the proxy's
// log lines. Drawn with the game's own 2D calls from its per-frame draw (the
// same functions Saturn's console used); commands go into the game's command buffer.
namespace game_console
{
    // Hooks the key, char and draw functions. Call when the game's code is unpacked, from inside the game's first
    // SetUnhandledExceptionFilter call (saturn), not later: the game puts its input functions back after that.
    void install();

    // Runs a command line the console's way (commands, dvars; several split at ';'). Game's main thread only.
    void execute_command(const std::string& text);

    // Adds lines (split at '\n') to the output window. Safe to call from any thread.
    void print(const char* text);

    // The `clear` command: empties the output and the history.
    void clear_command();
}
