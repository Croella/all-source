#include "zone/debris.h"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <set>
#include "prefab.h"
#include "zone/gfxworld.h"

namespace debris {
namespace {
constexpr const char* kCostAttr = "iw4r_debris_cost ";

std::string lower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

// Positive-volume overlap (touching faces don't count: the floor under a wall isn't junk).
bool overlaps(const AABB& a, const AABB& b) {
    constexpr double eps = 0.5;
    for (int k = 0; k < 3; k++)
        if (a.maxs[k] <= b.mins[k] + eps || b.maxs[k] <= a.mins[k] + eps) return false;
    return true;
}

bool inside(const Vec3& p, const AABB& b, double pad) {
    for (int k = 0; k < 3; k++)
        if (p[k] < b.mins[k] - pad || p[k] > b.maxs[k] + pad) return false;
    return true;
}

bool allTool(const Brush& b) {
    for (const Face& f : b.faces)
        if (!gfx::isToolMaterial(f.material)) return false;
    return true;
}

bool isModelClass(const std::string& cls) { return cls == "misc_model" || cls == "script_model"; }

std::string num(double v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.6g", v == 0 ? 0.0 : v);
    return buf;
}
std::string vec(const Vec3& v) { return "(" + num(v.x) + ", " + num(v.y) + ", " + num(v.z) + ")"; }
}  // namespace

bool isDebrisMaterial(const std::string& material) {
    std::string n = lower(material);
    if (n.rfind("wc/", 0) == 0) n = n.substr(3);
    return n == "debris_trigger";
}

bool isDebrisBrush(const Brush& b) {
    return std::any_of(b.faces.begin(), b.faces.end(), [](const Face& f) { return isDebrisMaterial(f.material); });
}

int cost(const Brush& b) {
    for (const std::string& a : b.attrs)
        if (a.rfind(kCostAttr, 0) == 0) return std::max(0, std::atoi(a.c_str() + std::char_traits<char>::length(kCostAttr)));
    return kDefaultCost;
}

void setCost(Brush& b, int c) {
    std::erase_if(b.attrs, [](const std::string& a) { return a.rfind(kCostAttr, 0) == 0; });
    if (c != kDefaultCost) b.attrs.push_back(kCostAttr + std::to_string(std::max(0, c)) + ";");
}

bool prepare(const Document& in, Document& out, std::vector<Wall>& walls, std::vector<std::string>* warnings) {
    walls.clear();
    if (in.ents.empty()) return false;
    const std::vector<Brush>& world = in.ents[0].brushes;
    // Group the wall brushes: one wall per prefab, else one per brush.
    std::vector<std::pair<std::string, std::vector<int>>> groups;
    for (int b = 0; b < static_cast<int>(world.size()); b++) {
        if (!isDebrisBrush(world[b])) continue;
        const std::string p = prefab::of(in, {0, b});
        auto it = p.empty() ? groups.end()
                            : std::find_if(groups.begin(), groups.end(), [&](const auto& g) { return g.first == p; });
        if (it == groups.end()) groups.push_back({p, {b}});
        else it->second.push_back(b);
    }
    if (groups.empty()) return false;

    out = in;
    std::set<int> movedWorld;   // world brushes that leave ents[0]
    std::set<size_t> takenEnts;  // entities already part of a wall
    std::vector<Entity> added;
    for (size_t g = 0; g < groups.size(); g++) {
        const auto& [pf, ids] = groups[g];
        Wall w;
        w.name = "zm_debris_" + std::to_string(g + 1);
        AABB box;
        Entity blocker;
        blocker.set("classname", "script_brushmodel");
        blocker.set("targetname", w.name);
        blocker.set("spawnflags", "1");  // DYNAMICPATH: connectpaths / disconnectpaths
        int c = 0;
        for (int b : ids) {
            box.add(world[b].bounds);
            c = std::max(c, cost(world[b]));
            blocker.brushes.push_back(world[b]);
            movedWorld.insert(b);
        }
        w.cost = c;
        w.mins = box.mins;
        w.maxs = box.maxs;
        w.brushes = static_cast<int>(ids.size());

        // The junk: the prefab's other parts, else what lies inside the wall.
        Entity junk;
        junk.set("classname", "script_brushmodel");
        junk.set("script_linkname", w.name);
        for (int b = 0; b < static_cast<int>(world.size()); b++) {
            if (movedWorld.count(b) || isDebrisBrush(world[b]) || allTool(world[b])) continue;
            const bool part = pf.empty() ? overlaps(world[b].bounds, box) : prefab::of(in, {0, b}) == pf;
            if (!part) continue;
            junk.brushes.push_back(world[b]);
            movedWorld.insert(b);
        }
        if (!junk.brushes.empty()) {
            w.parts++;
            added.push_back(std::move(junk));
        }
        for (size_t e = 1; e < in.ents.size(); e++) {
            if (takenEnts.count(e)) continue;
            const Entity& src = in.ents[e];
            const std::string cls = src.classname();
            bool part = false;
            if (!pf.empty()) {
                const std::string* t = src.find(prefab::kKey);
                part = t && *t == pf && (isModelClass(cls) || cls == "script_brushmodel");
            } else if (isModelClass(cls)) {
                Vec3 o;
                part = src.origin(o) && inside(o, box, 8);
            } else if (cls == "script_brushmodel") {
                part = std::any_of(src.brushes.begin(), src.brushes.end(), [&](const Brush& b) { return overlaps(b.bounds, box); });
            }
            if (!part) continue;
            Entity& e2 = out.ents[e];
            if (cls == "misc_model") e2.set("classname", "script_model");
            e2.set("script_linkname", w.name);
            takenEnts.insert(e);
            w.parts++;
        }
        if (w.parts == 0 && warnings)
            warnings->push_back("debris " + w.name + ": nothing inside the debris_trigger brush to clear (only the invisible wall goes)");
        added.push_back(std::move(blocker));
        walls.push_back(w);
    }
    // World brushes that became entities leave worldspawn (back to front keeps indices valid).
    for (auto it = movedWorld.rbegin(); it != movedWorld.rend(); ++it) out.ents[0].brushes.erase(out.ents[0].brushes.begin() + *it);
    for (Entity& e : added) out.ents.push_back(std::move(e));
    if (warnings)
        for (const Wall& w : walls)
            warnings->push_back("debris " + w.name + ": " + std::to_string(w.brushes) + " wall brush(es), " + std::to_string(w.parts) +
                                " junk part(s), cost " + std::to_string(w.cost));
    return true;
}

std::string script(const std::vector<Wall>& walls) {
    std::string s =
        "// Generated by iw4-radiant: zombies debris (debris_trigger brushes). Hold USE next to a debris wall\n"
        "// with enough points to clear it; its junk lifts away and the zombies' paths through it open.\n"
        "main()\n{\n\tlevel.zm_debris = [];\n";
    for (const Wall& w : walls)
        s += "\tadd_debris(\"" + w.name + "\", " + std::to_string(w.cost) + ", " + vec(w.mins) + ", " + vec(w.maxs) + ");\n";
    s += R"(	for (i = 0; i < level.zm_debris.size; i++)
		level.zm_debris[i] thread debris_think();
}

add_debris(name, cost, mins, maxs)
{
	d = spawnstruct();
	d.name = name;
	d.cost = cost;
	d.mins = mins;
	d.maxs = maxs;
	d.blocker = getent(name, "targetname");
	d.parts = getentarray(name, "script_linkname");
	if (isdefined(d.blocker))
		d.blocker disconnectpaths();
	level.zm_debris[level.zm_debris.size] = d;
}

// Distance from org to the box (0 inside it).
box_distance(org, mins, maxs)
{
	x = 0;
	y = 0;
	z = 0;
	if (org[0] < mins[0]) x = mins[0] - org[0];
	else if (org[0] > maxs[0]) x = org[0] - maxs[0];
	if (org[1] < mins[1]) y = mins[1] - org[1];
	else if (org[1] > maxs[1]) y = org[1] - maxs[1];
	if (org[2] < mins[2]) z = mins[2] - org[2];
	else if (org[2] > maxs[2]) z = org[2] - maxs[2];
	return length((x, y, z));
}

// The zombies points (maps\_zombies), -1 without a points system (debris is free then).
debris_points()
{
	if (isdefined(level.zm_get_points))
		return [[level.zm_get_points]]();
	if (isdefined(level.zm_points))
		return level.zm_points;
	if (isdefined(level._points))
		return level._points;
	return -1;
}

debris_spend(cost)
{
	if (isdefined(level.zm_spend_points))
	{
		[[level.zm_spend_points]](cost);
		return;
	}
	if (isdefined(level.zm_points))
		level.zm_points -= cost;
	else if (isdefined(level._points))
		level._points -= cost;
	else
		return;
	if (isdefined(level.zm_hud_points))
		level.zm_hud_points setvalue(debris_points());
}

debris_think()
{
	while (!isdefined(level.player))
		wait 0.05;
	shown = false;
	for (;;)
	{
		wait 0.05;
		if (box_distance(level.player.origin + (0, 0, 36), self.mins, self.maxs) > 64)
		{
			shown = false;
			continue;
		}
		if (!shown)
		{
			iprintln("Hold USE to clear the debris [Cost: " + self.cost + "]");
			shown = true;
		}
		if (!level.player usebuttonpressed())
			continue;
		points = debris_points();
		if (points >= 0 && points < self.cost)
		{
			iprintln("Not enough points [Cost: " + self.cost + "]");
			wait 1.0;
			continue;
		}
		if (points >= 0)
			debris_spend(self.cost);
		self debris_clear();
		return;
	}
}

debris_clear()
{
	for (i = 0; i < self.parts.size; i++)
	{
		p = self.parts[i];
		p notsolid();
		p moveto(p.origin + (0, 0, 120), 1.2, 0.4, 0.2);
		p rotateyaw(randomfloatrange(-60, 60), 1.2);
	}
	if (isdefined(self.blocker))
	{
		// Faces of the wall with a real material (boards painted on one side) lift with the junk.
		self.blocker connectpaths();
		self.blocker notsolid();
		self.blocker moveto(self.blocker.origin + (0, 0, 120), 1.2, 0.4, 0.2);
	}
	level notify("zm_debris_cleared", self.name);
	wait 1.2;
	for (i = 0; i < self.parts.size; i++)
		if (isdefined(self.parts[i]))
			self.parts[i] delete();
	if (isdefined(self.blocker))
		self.blocker delete();
}
)";
    return s;
}

}  // namespace debris
