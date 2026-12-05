#pragma once

namespace gsc
{
    // Relative to the game's exe directory. Every *.gsc / *.gscc in scripts_dir is loaded into each match
    // (files starting with _nocomp_ are skipped); .gsc files are compiled with acts_dir\acts.exe into
    // scripts_dir\compiled, and a .gscc with the same name takes precedence over its .gsc.
    inline constexpr char scripts_dir[] = "redux\\custom_scripts";
    inline constexpr char acts_dir[] = "redux\\tools";

    // Starts a thread that waits for the game's code to be unpacked, then hooks the script linker and the
    // hud text lookups and registers the nengine_* builtins.
    void start();
}
