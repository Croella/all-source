#pragma once

// Copies the redux LUI override's log lines into the proxy log (version_dll_source/luilog.c). Saturn's DebugPrint
// only reaches its console, so the Lua side keeps its last lines in the string dvar redux_lua_log as "seq\ttext"
// lines, newest first, and a thread logs every sequence number it has not seen yet.
// Also keeps the override's menu theme color: the string dvar redux_theme_color (six hex digits) starts from
// <game>\redux\theme.txt, and a thread writes it back there when the override's Theme tile changes it.
namespace lua_log
{
    // Registers redux_lua_log and redux_theme_color once the dvar system is up, then starts their threads. Blocks
    // until registered.
    void start();
}
