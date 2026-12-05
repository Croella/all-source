#pragma once

// Raises the domain of float dvars after the game registers them (e.g. cl_yawspeed max 280 -> 2000).
namespace dvar_limits
{
    // Starts a thread that waits for each dvar to be registered, then rewrites its max.
    void start();
}
