#pragma once

namespace fastfile
{
    // Requests the engine load an extra zone/fastfile by name (no extension),
    // e.g. a custom weapon .ff dropped in the game's zone\all\ folder.
    void load_zone(const char* name);
}
