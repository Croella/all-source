#pragma once

#include <cstddef>

// Checks on game memory for the watchers that read it (lobby, ...). From version_dll_source/readable.c.
namespace memory
{
    // Whether [p, p+n) can be read. VirtualQuery works out RegionSize by walking the whole region, and the game's heap
    // is one huge committed region: about 1 ms per call in the front end (measured: a lobby watcher spent 25 s of CPU
    // per 30 s on it, a game-thread hook cost about 20 fps). QueryWorkingSetEx looks at the given pages only (1 us per
    // call): a resident page reports its protection; a page that isn't resident falls back to VirtualQuery.
    bool readable(const void* p, size_t n);
}
