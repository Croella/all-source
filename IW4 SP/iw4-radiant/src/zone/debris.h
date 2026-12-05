#pragma once
#include <string>
#include <vector>
#include "document.h"

// Zombies debris: a solid wall the player buys to clear (CoD Zombies style).
//
// Editor: brushes with debris_trigger faces are the wall itself: solid; its debris_trigger faces are
// invisible in game, other faces (a material put on one side, Ctrl+Shift+click) draw and lift away
// with the junk. The
// junk you see is ordinary geometry: world brushes and models inside the wall's bounds, or, when the
// debris_trigger brush is in a prefab, the prefab's other parts. Cost per brush: Inspector
// ("iw4r_debris_cost N;" brush attribute, default kDefaultCost); a wall made of several brushes
// (same prefab) costs the most expensive one.
//
// Compiler (prepare): each wall becomes a script_brushmodel "zm_debris_<n>" (DYNAMICPATH spawnflag)
// and its junk becomes script entities with script_linkname "zm_debris_<n>" (world brushes -> one
// script_brushmodel, misc_model -> script_model). script() writes maps/<map>_debris.gsc, which
// the map's main() calls first: the wall disconnects the zombies' paths through it; holding USE
// next to it with enough points (maps\_zombies: level.zm_points / level._points, or
// level.zm_get_points / level.zm_spend_points function pointers; free without a points system)
// lifts the junk away, deletes the wall and reconnects the paths. level notify("zm_debris_cleared", name).
namespace debris {

inline constexpr int kDefaultCost = 1000;

bool isDebrisMaterial(const std::string& material);  // debris_trigger (wc/ prefix allowed)
bool isDebrisBrush(const Brush& b);                  // any debris_trigger face
int cost(const Brush& b);                            // kDefaultCost if unset
void setCost(Brush& b, int cost);

struct Wall {
    std::string name;  // zm_debris_<n>
    int cost = kDefaultCost;
    Vec3 mins, maxs;
    int brushes = 0, parts = 0;
};

// Rewrites `in` into `out` as described above. Returns false (out untouched) when the map has no
// debris_trigger brushes.
bool prepare(const Document& in, Document& out, std::vector<Wall>& walls, std::vector<std::string>* warnings);
std::string script(const std::vector<Wall>& walls);

}  // namespace debris
