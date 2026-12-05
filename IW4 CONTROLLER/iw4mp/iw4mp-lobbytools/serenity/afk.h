#pragma once

namespace afk
{
    // Toggles inactivity-kick immunity, movement freeze, and an on-screen
    // notice for ent. Returns the new state (true = now AFK).
    bool Toggle(gentity_s* ent);
}
