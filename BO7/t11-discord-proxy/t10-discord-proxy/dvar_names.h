#pragma once

#include <cstdint>

// Lets scripts name dvars with plain strings (cengine Scr_PeekXHashDvar_stub): getdvarint("name") and the like
// work as with @"name", and "hash_<hex>" gives that hash directly.
namespace dvar_names
{
    // Hooks the dvar hash parameter reader. Call once the game's code is unpacked.
    void install();

    // A dvar name's hash (HashSecure, dvar pattern).
    uint64_t hash(const char* name);
}
