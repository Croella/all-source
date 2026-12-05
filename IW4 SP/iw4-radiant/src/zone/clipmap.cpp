#include "clipmap.h"
#include "worldgeom.h"
#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstring>
#include <functional>
#include <map>

namespace clip {
namespace {

constexpr double kAxialEps = 1e-6;
constexpr double kOnPlaneEps = 0.05;

std::string lower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

bool contains(const std::string& s, const char* needle) { return s.find(needle) != std::string::npos; }

// Axial side index (2*axis + positive) for an axis-aligned normal, else -1.
int axialIndex(const Vec3& n) {
    for (int k = 0; k < 3; k++)
        if (std::fabs(n[k]) > 1.0 - kAxialEps) return 2 * k + (n[k] > 0 ? 1 : 0);
    return -1;
}

Bounds toBounds(const AABB& b) {
    Bounds r{};
    for (int k = 0; k < 3; k++) {
        r.midPoint[k] = static_cast<float>((b.mins[k] + b.maxs[k]) * 0.5);
        r.halfSize[k] = static_cast<float>((b.maxs[k] - b.mins[k]) * 0.5);
    }
    return r;
}

class Builder {
public:
    explicit Builder(ClipMapData& out, const std::set<std::string>* nonSolid) : out_(out), nonSolid_(nonSolid) {}

    uint32_t plane(const Vec3& n, double d) {
        std::array<long long, 4> key = {std::llround(n.x * 1e5), std::llround(n.y * 1e5),
                                        std::llround(n.z * 1e5), std::llround(d * 1e3)};
        auto it = planeIndex_.find(key);
        if (it != planeIndex_.end()) return it->second;
        Plane p{};
        p.normal[0] = static_cast<float>(n.x);
        p.normal[1] = static_cast<float>(n.y);
        p.normal[2] = static_cast<float>(n.z);
        p.dist = static_cast<float>(d);
        int ax = axialIndex(n);
        p.type = static_cast<uint8_t>(ax >= 0 ? ax / 2 : 3);
        for (int k = 0; k < 3; k++)
            if (n[k] < 0) p.signbits |= static_cast<uint8_t>(1 << k);
        uint32_t idx = static_cast<uint32_t>(out_.planes.size());
        out_.planes.push_back(p);
        planeIndex_[key] = idx;
        return idx;
    }

    // One clipMap material per (name, surface type override): brushes overriding their surface type
    // get their own entry with the same name.
    uint16_t material(const std::string& name) {
        const std::string key = name + "#" + std::to_string(surfaceOverride_);
        auto it = materialIndex_.find(key);
        if (it != materialIndex_.end()) return it->second;
        Material m;
        m.name = name.rfind("wc/", 0) == 0 ? name.substr(3) : name;  // stock clipMap names drop "wc/"
        m.contents = contentsForMaterial(name);
        m.surfaceFlags = surfaceFlagsForMaterial(name);
        m.surfaceType = surfaceOverride_;
        uint16_t idx = static_cast<uint16_t>(out_.materials.size());
        out_.materials.push_back(m);
        materialIndex_[key] = idx;
        return idx;
    }
    int surfaceOverride_ = -1;

    bool isNonSolid(const std::string& material) const {
        if (!nonSolid_ || nonSolid_->empty()) return false;
        std::string n = lower(material);
        if (n.rfind("wc/", 0) == 0) n = n.substr(3);
        return nonSolid_->count(n) > 0;
    }

    // Returns false if the brush has no collision (or is degenerate) and was skipped.
    bool addBrush(const ::Brush& src, bool world = false) {
        ::Brush b = src;
        if (!b.rebuild()) return false;
        surfaceOverride_ = surfaceTypeIndex(b.surfaceType());

        uint32_t contents = brushContents(b, [&](const std::string& m) { return isNonSolid(m); });
        if (!contents) return false;
        for (const std::string& a : b.attrs)  // not the editor's own iw4r_* lines (a prefab may be named "detail...")
            if (a.rfind("iw4r_", 0) != 0 && contains(lower(a), "detail")) contents |= CONTENTS_DETAIL;

        // Assign side numbers: the first face on each axial plane takes 0..5, the rest 6+.
        std::vector<int> sideOf(b.faces.size(), -1);
        int axialFace[6] = {-1, -1, -1, -1, -1, -1};
        std::vector<int> nonAxialFaces;
        for (size_t i = 0; i < b.faces.size(); i++) {
            const Face& f = b.faces[i];
            if (f.winding.size() < 3) continue;
            int ax = axialIndex(f.normal);
            if (ax >= 0) {
                if (axialFace[ax] < 0) {
                    axialFace[ax] = static_cast<int>(i);
                    sideOf[i] = ax;
                }
            } else {
                sideOf[i] = 6 + static_cast<int>(nonAxialFaces.size());
                nonAxialFaces.push_back(static_cast<int>(i));
            }
        }

        Brush br;
        br.bounds = toBounds(b.bounds);
        br.contents = contents;
        if (world && b.breakableGlass()) {
            glass::Piece piece;
            if (glass::makePiece(b, piece)) {
                out_.glassPieces.push_back(std::move(piece));
                br.glassPiece = static_cast<uint16_t>(out_.glassPieces.size());
            }
        }
        br.firstSide = static_cast<uint32_t>(out_.sides.size());
        br.numSides = static_cast<uint16_t>(nonAxialFaces.size());
        br.firstEdge = static_cast<uint32_t>(out_.brushEdges.size());

        // Material for each implicit axial side: its face, else the face leaning most that way.
        for (int ax = 0; ax < 6; ax++) {
            int face = axialFace[ax];
            if (face < 0) {
                double best = -2;
                for (size_t i = 0; i < b.faces.size(); i++) {
                    if (b.faces[i].winding.empty()) continue;
                    double s = b.faces[i].normal[ax / 2] * ((ax & 1) ? 1.0 : -1.0);
                    if (s > best) { best = s; face = static_cast<int>(i); }
                }
            }
            br.axialMaterial[ax & 1][ax / 2] = material(b.faces[face].material);
        }

        // Adjacency: for every side in side-number order, the side across each winding edge.
        std::vector<uint8_t> edges;
        bool edgesOk = true;
        auto emitFace = [&](int faceIdx, uint8_t& firstOut, uint8_t& countOut) {
            firstOut = static_cast<uint8_t>(std::min<size_t>(edges.size(), 255));
            countOut = 0;
            if (faceIdx < 0) return;
            const std::vector<Vec3>& w = b.faces[faceIdx].winding;
            for (size_t e = 0; e < w.size(); e++) {
                const Vec3& p0 = w[e];
                const Vec3& p1 = w[(e + 1) % w.size()];
                int neighbour = -1;
                for (size_t j = 0; j < b.faces.size() && neighbour < 0; j++) {
                    if (static_cast<int>(j) == faceIdx || sideOf[j] < 0) continue;
                    const Face& g = b.faces[j];
                    if (std::fabs(dot(g.normal, p0) - g.dist) < kOnPlaneEps &&
                        std::fabs(dot(g.normal, p1) - g.dist) < kOnPlaneEps)
                        neighbour = sideOf[j];
                }
                if (neighbour < 0) continue;
                edges.push_back(static_cast<uint8_t>(neighbour));
                countOut++;
            }
            if (edges.size() > 255) edgesOk = false;
        };
        for (int ax = 0; ax < 6; ax++)
            emitFace(axialFace[ax], br.firstAdjacentSideOffsets[ax & 1][ax / 2], br.edgeCount[ax & 1][ax / 2]);
        std::vector<Side> sides;
        for (int faceIdx : nonAxialFaces) {
            const Face& f = b.faces[faceIdx];
            Side s{};
            s.plane = plane(f.normal, f.dist);
            s.material = material(f.material);
            emitFace(faceIdx, s.firstAdjacentSideOffset, s.edgeCount);
            sides.push_back(s);
        }
        if (!edgesOk || nonAxialFaces.size() + 6 > 255) {
            // Offsets are bytes; past 255 the format can't address them. Drop adjacency only.
            edges.clear();
            std::memset(br.firstAdjacentSideOffsets, 0, sizeof(br.firstAdjacentSideOffsets));
            std::memset(br.edgeCount, 0, sizeof(br.edgeCount));
            for (Side& s : sides) s.firstAdjacentSideOffset = s.edgeCount = 0;
        }
        br.edgeBytes = static_cast<uint32_t>(edges.size());
        out_.brushEdges.insert(out_.brushEdges.end(), edges.begin(), edges.end());
        out_.sides.insert(out_.sides.end(), sides.begin(), sides.end());
        out_.brushes.push_back(br);
        worldBounds_.add(b.bounds);
        return true;
    }

    const AABB& worldBounds() const { return worldBounds_; }

private:
    ClipMapData& out_;
    const std::set<std::string>* nonSolid_ = nullptr;
    std::map<std::array<long long, 4>, uint32_t> planeIndex_;
    std::map<std::string, uint16_t> materialIndex_;
    AABB worldBounds_;
};

uint32_t fnv1a(uint32_t h, const void* p, size_t n) {
    const uint8_t* b = static_cast<const uint8_t*>(p);
    for (size_t i = 0; i < n; i++) h = (h ^ b[i]) * 16777619u;
    return h;
}

}  // namespace

uint32_t brushContents(const ::Brush& b, const std::function<bool(const std::string&)>& nonSolid) {
    if (b.breakableGlass()) return CONTENTS_GLASS;
    if (const long long o = b.contentsOverride(); o >= 0) return static_cast<uint32_t>(o) & ~static_cast<uint32_t>(CONTENTS_DETAIL);
    // Caulk is filler: it makes the brush solid only when no other face says what the brush is.
    // Stock: hint/portal brushes with caulk sides are non-solid, mantle_on + caulk is mantle only.
    uint32_t contents = 0;
    bool caulk = false, tool = false;
    for (const Face& f : b.faces) {
        if (f.winding.empty() || (nonSolid && nonSolid(f.material))) continue;
        std::string n = lower(f.material);
        if (n.rfind("wc/", 0) == 0) n = n.substr(3);
        if (contains(n, "caulk")) {
            caulk = true;
            continue;
        }
        const uint32_t c = contentsForMaterial(n);
        if (!c) tool = true;  // hint, skip, portal, ...
        contents |= c;
    }
    if (!contents && caulk && !tool) contents = CONTENTS_SOLID;
    return contents;
}

uint32_t contentsForMaterial(const std::string& rawName) {
    std::string n = lower(rawName);
    if (n.rfind("wc/", 0) == 0) n = n.substr(3);
    if (n == "mantle_on" || n == "mantle_over") return CONTENTS_MANTLE;  // stock: mantle trigger, not solid
    if (n == "debris_trigger") return CONTENTS_SOLID;                    // zombies debris wall (zone/debris.h)
    if (n == "clip_foliage") return 0x2;                                // stock: foliage clip
    // Tool materials that never collide.
    for (const char* t : {"trigger", "hint", "skip", "portal", "notsolid", "volume", "origin"})
        if (contains(n, t)) return 0;
    if (n.rfind("sky", 0) == 0 || contains(n, "/sky")) return CONTENTS_SKY;
    if (n == "ladder") return 0x10000;  // stock: player clip only; climbing comes from SURF_LADDER
    if (contains(n, "clip")) {
        bool weapon = contains(n, "missile") || contains(n, "weapon") || contains(n, "bullet") ||
                      contains(n, "shot");
        bool player = contains(n, "player") || contains(n, "monster") || contains(n, "ai");
        if (weapon && !player) return CONTENTS_WEAPONCLIP;
        if (player && !weapon) return CONTENTS_PLAYERCLIP;
        return CONTENTS_PLAYERCLIP | CONTENTS_WEAPONCLIP;
    }
    return CONTENTS_SOLID;
}

// Tool-material surface flags (the low bits; the surface type goes in bits 20+ later), copied from
// stock clipMaps (mp_highrise; airport, favela, trainer). 0x8 = ladder (climbable), 0x80 = nodraw,
// 0x20 = no marks, 0x80000000 = portal, sky 0x34. Mantling needs SURF_MANTLEON 0x2000000 (mantle_on)
// or SURF_MANTLEOVER 0x4000000 (mantle_over) on the face, with CONTENTS_MANTLE on the brush.
uint32_t surfaceFlagsForMaterial(const std::string& rawName) {
    std::string n = lower(rawName);
    if (n.rfind("wc/", 0) == 0) n = n.substr(3);
    if (n == "ladder") return 0x440b8;
    if (n == "debris_trigger") return 0x400a0;  // like caulk: nodraw, no marks
    if (n == "mantle_on") return 0x020440b0;
    if (n == "mantle_over") return 0x040440b0;
    if (n == "portal") return 0x800440a0u;
    if (n.rfind("portal", 0) == 0) return 0x440a0;
    if (n.rfind("sky", 0) == 0 || contains(n, "/sky")) return 0x34;
    if (contains(n, "caulk")) return 0x400a0;
    if (contains(n, "clip")) return 0x440a0;
    if (n == "com_glass_clear") return 0x4000;
    return 0;
}

// Builds a leaf-brush-node kd-tree over the brush indices and returns the root node's index.
// Mirrors stock maps (e.g. boneyard): interior nodes split a kd-axis and duplicate straddling
// brushes into both children, so a trace that reaches a child has every brush that overlaps that
// child's half. leafBrushCount is an int16, so leaves must stay <= 32767 brushes; small leaves
// also keep broad-phase cheap. childOffset is relative (childIndex = thisIndex + childOffset).
namespace {

// Recursive builder for buildLeafBrushTree. `overflow` is set when a child lies more than 65535
// nodes past its parent (childOffset is a u16); the caller then retries with bigger leaves.
uint32_t buildLeafBrushTreeR(ClipMapData& out, std::vector<uint32_t> idx, int depth, size_t leafTarget,
                             bool& overflow) {
    constexpr int kMaxDepth = 48;
    auto bmin = [&](uint32_t i, int k) { return out.brushes[i].bounds.midPoint[k] - out.brushes[i].bounds.halfSize[k]; };
    auto bmax = [&](uint32_t i, int k) { return out.brushes[i].bounds.midPoint[k] + out.brushes[i].bounds.halfSize[k]; };
    uint32_t contents = 0;
    for (uint32_t i : idx) contents |= out.brushes[i].contents;

    bool makeLeaf = idx.size() <= leafTarget || depth >= kMaxDepth;
    float dist = 0;
    int axis = 0;
    std::vector<uint32_t> left, right;
    if (!makeLeaf) {
        // Try each axis at the median of brush centres; keep the split whose bigger child is
        // smallest (fewest brushes a trace in either half has to test), ties -> fewer duplicates.
        size_t bestWorst = SIZE_MAX, bestTotal = SIZE_MAX;
        std::vector<float> centres;
        centres.reserve(idx.size());
        for (int k = 0; k < 3; k++) {
            centres.clear();
            for (uint32_t i : idx) centres.push_back(static_cast<float>(out.brushes[i].bounds.midPoint[k]));
            std::nth_element(centres.begin(), centres.begin() + centres.size() / 2, centres.end());
            const float d = centres[centres.size() / 2];
            size_t nl = 0, nr = 0;
            for (uint32_t i : idx) {
                bool inL = bmin(i, k) <= d, inR = bmax(i, k) >= d;
                if (!inL && !inR) inL = inR = true;
                nl += inL;
                nr += inR;
            }
            const size_t worst = std::max(nl, nr), total = nl + nr;
            if (worst < bestWorst || (worst == bestWorst && total < bestTotal)) {
                bestWorst = worst;
                bestTotal = total;
                axis = k;
                dist = d;
            }
        }
        for (uint32_t i : idx) {
            bool inL = bmin(i, axis) <= dist, inR = bmax(i, axis) >= dist;
            if (!inL && !inR) inL = inR = true;  // degenerate; keep it reachable
            if (inL) left.push_back(i);
            if (inR) right.push_back(i);
        }
        // A split that barely shrinks either half mostly duplicates brushes (huge straddlers):
        // stop there rather than let the tree grow exponentially (the leaf must fit the int16 count).
        if (idx.size() <= 32767 && std::max(left.size(), right.size()) * 10 > idx.size() * 9) makeLeaf = true;
        // No progress (every brush straddles, or one side empty): only acceptable as a leaf if it
        // fits the int16 cap. Otherwise force a count split so the tree still terminates.
        if (makeLeaf) {
        } else if (left.size() == idx.size() && right.size() == idx.size()) {
            if (idx.size() <= 32767) {
                makeLeaf = true;
            } else {
                std::sort(idx.begin(), idx.end(), [&](uint32_t a, uint32_t b) {
                    return out.brushes[a].bounds.midPoint[axis] < out.brushes[b].bounds.midPoint[axis];
                });
                left.assign(idx.begin(), idx.begin() + idx.size() / 2);
                right.assign(idx.begin() + idx.size() / 2, idx.end());
            }
        } else if (idx.size() <= 32767 && (left.empty() || right.empty())) {
            makeLeaf = true;
        }
    }

    uint32_t self = static_cast<uint32_t>(out.leafBrushNodes.size());
    if (makeLeaf) {
        LeafBrushNode n;
        n.leafBrushCount = static_cast<int16_t>(idx.size());
        n.contents = contents;
        n.firstLeafBrush = static_cast<uint32_t>(out.leafBrushes.size());
        for (uint32_t i : idx) out.leafBrushes.push_back(static_cast<uint16_t>(i));
        out.leafBrushNodes.push_back(n);
        return self;
    }
    out.leafBrushNodes.push_back(LeafBrushNode{});  // reserve this interior node; children follow
    // Child 0 = the side ABOVE dist, child 1 = below (game: position test iw4sp+0x1f5a20 goes to
    // child 0 alone when the box's min > dist; trace iw4sp+0x1f6b30 likewise; stock highrise /
    // boneyard: every child-0 leaf lies above dist). Reversed, every test descended into the wrong
    // half and the world wasn't solid.
    uint32_t c0 = buildLeafBrushTreeR(out, std::move(right), depth + 1, leafTarget, overflow);
    uint32_t c1 = buildLeafBrushTreeR(out, std::move(left), depth + 1, leafTarget, overflow);
    if (c1 - self > 0xFFFF) overflow = true;
    LeafBrushNode& n = out.leafBrushNodes[self];
    // Interior: 0. The game (CM trace/position test, iw4sp+0x1f5a20) treats a NEGATIVE count as
    // "node+1 is an extra subtree of straddling brushes" and walks it before the two children;
    // with child 0 at node+1 that walked child 0 twice per level (2^depth: SP hung loading
    // mp_highrise). Stock: count < 0 never has child 0 at node+1.
    n.leafBrushCount = 0;
    n.axis = static_cast<uint8_t>(axis);
    n.contents = contents;
    n.dist = dist;
    // range: the trace goes to one child only when it clears dist by (its extent - range), so each
    // child must hold every brush reaching `range` past dist. Ours share exactly the brushes that
    // touch dist, which is correct for range 0.
    n.range = 0;
    n.childOffset[0] = static_cast<uint16_t>(c0 - self);
    n.childOffset[1] = static_cast<uint16_t>(c1 - self);
    return self;
}

}  // namespace

// Leaves hold a handful of brushes like stock (mp_highrise: 24726 leaves in 29575 nodes, 1-2
// brushes each). Every brush in a reached leaf is tested by each trace, and player movement runs
// many traces per frame (server + client prediction): the old 1024-brush leaves made walking on
// big imported maps lag. If the tree gets too big for the u16 child offsets, retry with bigger leaves.
uint32_t buildLeafBrushTree(ClipMapData& out, std::vector<uint32_t> idx, int depth) {
    const size_t nodes0 = out.leafBrushNodes.size(), brushes0 = out.leafBrushes.size();
    for (size_t target = 8;; target *= 2) {
        bool overflow = false;
        const uint32_t root = buildLeafBrushTreeR(out, idx, depth, target, overflow);
        if (!overflow || target >= 32767) return root;
        out.leafBrushNodes.resize(nodes0);
        out.leafBrushes.resize(brushes0);
    }
}

namespace {

// Static model aabb tree (see ClipMapData::smodelNodes): median splits down to leaves of <= 8.
void buildSModelTree(ClipMapData& out) {
    const size_t n = out.staticModels.size();
    if (!n) return;
    struct Pending {
        std::vector<uint16_t> models;
        size_t node;
    };
    auto boundsOf = [&](const std::vector<uint16_t>& ms) {
        double lo[3] = {1e30, 1e30, 1e30}, hi[3] = {-1e30, -1e30, -1e30};
        for (uint16_t m : ms)
            for (int k = 0; k < 3; k++) {
                const Bounds& b = out.staticModels[m].absBounds;
                lo[k] = std::min(lo[k], static_cast<double>(b.midPoint[k] - b.halfSize[k]));
                hi[k] = std::max(hi[k], static_cast<double>(b.midPoint[k] + b.halfSize[k]));
            }
        Bounds r{};
        for (int k = 0; k < 3; k++) {
            r.midPoint[k] = static_cast<float>((lo[k] + hi[k]) * 0.5);
            r.halfSize[k] = static_cast<float>((hi[k] - lo[k]) * 0.5);
        }
        return r;
    };
    // Breadth-first so each node's children are consecutive.
    std::vector<uint16_t> all(n);
    for (size_t i = 0; i < n; i++) all[i] = static_cast<uint16_t>(i);
    // Leaves must list their models as one consecutive run, so the models are reordered by the
    // tree: collect the final order first, then remap.
    out.smodelNodes.push_back(ClipMapData::SModelNode{});
    std::vector<Pending> queue{{all, 0}};
    std::vector<uint16_t> order;
    for (size_t q = 0; q < queue.size(); q++) {
        std::vector<uint16_t> ms = queue[q].models;
        const size_t self = queue[q].node;
        out.smodelNodes[self].bounds = boundsOf(ms);
        if (ms.size() <= 8) {
            out.smodelNodes[self].firstChild = static_cast<uint16_t>(order.size());  // a run in `order`
            out.smodelNodes[self].childCount = static_cast<uint16_t>(ms.size());
            order.insert(order.end(), ms.begin(), ms.end());
            continue;
        }
        const Bounds& b = out.smodelNodes[self].bounds;
        int axis = b.halfSize[1] > b.halfSize[0] ? 1 : 0;
        if (b.halfSize[2] > b.halfSize[axis]) axis = 2;
        std::sort(ms.begin(), ms.end(), [&](uint16_t a, uint16_t c) {
            return out.staticModels[a].absBounds.midPoint[axis] < out.staticModels[c].absBounds.midPoint[axis];
        });
        const size_t half = ms.size() / 2;
        const size_t first = out.smodelNodes.size();
        out.smodelNodes.push_back(ClipMapData::SModelNode{});
        out.smodelNodes.push_back(ClipMapData::SModelNode{});
        out.smodelNodes[self].firstChild = static_cast<uint16_t>(n + first);
        out.smodelNodes[self].childCount = 2;
        queue.push_back({std::vector<uint16_t>(ms.begin(), ms.begin() + static_cast<std::ptrdiff_t>(half)), first});
        queue.push_back({std::vector<uint16_t>(ms.begin() + static_cast<std::ptrdiff_t>(half), ms.end()), first + 1});
    }
    std::vector<ClipMapData::StaticModel> sorted;
    for (uint16_t m : order) sorted.push_back(out.staticModels[m]);
    out.staticModels = std::move(sorted);
}

}  // namespace

bool buildClipMapData(const Document& doc, ClipMapData& out, std::string& error,
                      const std::set<std::string>* nonSolid, const ClipExtras* extras) {
    out = ClipMapData{};
    if (doc.ents.empty()) {
        error = "map has no worldspawn";
        return false;
    }
    out.leafs.push_back(Leaf{});                     // leaf 0: reserved, empty
    out.leafBrushNodes.push_back(LeafBrushNode{});   // node 0: "no brushes"

    Builder b(out, nonSolid);
    for (const ::Brush& br : doc.ents[0].brushes) b.addBrush(br, true);
    for (const patch::Patch& p : worldgeom::worldPatches(doc))
        for (const ::Brush& br : patch::collisionBrushes(p)) b.addBrush(br);
    if (extras)
        for (const ::Brush& br : extras->worldBrushes) b.addBrush(br);
    const size_t worldBrushes = out.brushes.size();
    out.worldBrushCount = worldBrushes;

    uint32_t allContents = 0;
    std::vector<uint32_t> allIdx;
    allIdx.reserve(out.brushes.size());
    for (size_t i = 0; i < out.brushes.size(); i++) {
        allContents |= out.brushes[i].contents;
        allIdx.push_back(static_cast<uint32_t>(i));
    }
    AABB world = b.worldBounds();
    if (!world.valid()) world = AABB{{-64, -64, -64}, {64, 64, 64}};
    Bounds wb = toBounds(world);

    // Leaf 1 holds the whole world. One node splits along a plane below everything, so every point
    // lands in leaf 1 (front), the back side being the empty leaf 0. The leaf's brushes are a
    // leaf-brush-node kd-tree (not a flat list), so maps with more than 32767 brushes still build.
    Leaf worldLeaf;
    worldLeaf.brushContents = allContents;
    worldLeaf.bounds = wb;
    if (!out.brushes.empty())
        worldLeaf.leafBrushNode = buildLeafBrushTree(out, std::move(allIdx), 0);
    out.leafs.push_back(worldLeaf);

    uint32_t splitPlane = b.plane(Vec3{0, 0, 1}, std::floor(world.mins.z) - 128.0);
    out.nodes.push_back(Node{splitPlane, {static_cast<int16_t>(-1 - 1), static_cast<int16_t>(-1 - 0)}});

    CModel worldModel;
    worldModel.bounds = wb;
    worldModel.radius = std::sqrt(wb.halfSize[0] * wb.halfSize[0] + wb.halfSize[1] * wb.halfSize[1] +
                                  wb.halfSize[2] * wb.halfSize[2]);
    out.cmodels.push_back(worldModel);  // world model: empty leaf, traces walk the tree

    // Brush models "*1"..: brushes relative to the origin, after the world's (not in its tree).
    for (size_t e : worldgeom::brushModelEntities(doc)) {
        const Entity& ent = doc.ents[e];
        const Vec3 origin = worldgeom::brushModelOrigin(ent);
        const size_t first = out.brushes.size();
        AABB local;
        for (const ::Brush& src : ent.brushes) {
            ::Brush br = src;
            br.translate(-origin);
            ::Brush rebuilt = br;
            if (rebuilt.rebuild()) local.add(rebuilt.bounds);
            b.addBrush(br);
        }
        CModel m;
        std::vector<uint32_t> idx;
        uint32_t contents = 0;
        for (size_t i = first; i < out.brushes.size(); i++) {
            idx.push_back(static_cast<uint32_t>(i));
            contents |= out.brushes[i].contents;
        }
        if (!local.valid()) local = AABB{{-1, -1, -1}, {1, 1, 1}};
        // Stock: cmodel bounds are the brushes' padded by 1; radius reaches the farthest corner.
        AABB padded = local;
        padded.mins = padded.mins - Vec3{1, 1, 1};
        padded.maxs = padded.maxs + Vec3{1, 1, 1};
        m.bounds = toBounds(padded);
        double r2 = 0;
        for (int k = 0; k < 3; k++) {
            const double c = std::max(std::fabs(padded.mins[k]), std::fabs(padded.maxs[k]));
            r2 += c * c;
        }
        m.radius = static_cast<float>(std::sqrt(r2));
        m.leaf.brushContents = contents;
        m.leaf.bounds = toBounds(local);
        if (!idx.empty()) m.leaf.leafBrushNode = buildLeafBrushTree(out, std::move(idx), 0);
        out.cmodels.push_back(m);
    }
    (void)worldBrushes;
    // leafBrushes holds u16 brush indices, so the map can have at most 65535 collision brushes.
    if (out.brushes.size() > 65535) {
        error = "too many collision brushes (" + std::to_string(out.brushes.size()) +
                " > 65535); the leaf-brush index is 16-bit";
        return false;
    }
    if (extras && !extras->staticModels.empty()) {
        if (extras->staticModels.size() > 32000) {
            error = "too many static models with collision (> 32000)";
            return false;
        }
        out.staticModels = extras->staticModels;
        buildSModelTree(out);
    }

    uint32_t h = 2166136261u;
    for (const Plane& p : out.planes) h = fnv1a(h, &p, sizeof(p));
    for (const Brush& br : out.brushes) h = fnv1a(h, &br.bounds, sizeof(br.bounds));
    out.checksum = h;
    return true;
}

bool isBrushTriggerClass(const std::string& classname) {
    return classname.rfind("trigger_", 0) == 0 || classname == "info_volume";
}

int addTriggerModel(ClipMapData& out, const std::vector<::Brush>& brushes, const Vec3& origin) {
    TriggerModel m;
    m.contents = kTriggerContents;
    m.firstHull = static_cast<uint16_t>(out.triggerHulls.size());
    for (const ::Brush& b : brushes) {
        double mn[3] = {1e30, 1e30, 1e30}, mx[3] = {-1e30, -1e30, -1e30};
        size_t verts = 0;
        for (const Face& f : b.faces)
            for (const Vec3& v : f.winding)
                for (int k = 0; k < 3; k++, verts++) mn[k] = std::min(mn[k], v[k]), mx[k] = std::max(mx[k], v[k]);
        if (!verts) continue;
        TriggerHull h;
        h.contents = kTriggerContents;
        for (int k = 0; k < 3; k++) {
            h.bounds.midPoint[k] = static_cast<float>((mn[k] + mx[k]) * 0.5 - origin[k]);
            h.bounds.halfSize[k] = static_cast<float>((mx[k] - mn[k]) * 0.5);
        }
        h.firstSlab = static_cast<uint16_t>(out.triggerSlabs.size());
        std::vector<Vec3> dirs;
        for (const Face& f : b.faces) {
            if (f.winding.size() < 3 || axialIndex(f.normal) >= 0) continue;
            bool dup = false;
            for (const Vec3& d : dirs) dup |= std::fabs(std::fabs(dot(d, f.normal)) - 1.0) < 1e-6;
            if (dup) continue;
            dirs.push_back(f.normal);
            double lo = 1e30, hi = -1e30;
            for (const Face& g : b.faces)
                for (const Vec3& v : g.winding) {
                    const double t = dot(v - origin, f.normal);
                    lo = std::min(lo, t), hi = std::max(hi, t);
                }
            TriggerSlab sl{};
            for (int k = 0; k < 3; k++) sl.dir[k] = static_cast<float>(f.normal[k]);
            sl.midPoint = static_cast<float>((lo + hi) * 0.5);
            sl.halfSize = static_cast<float>((hi - lo) * 0.5);
            out.triggerSlabs.push_back(sl);
            h.slabCount++;
        }
        out.triggerHulls.push_back(h);
        m.hullCount++;
    }
    out.triggerModels.push_back(m);
    return static_cast<int>(out.triggerModels.size()) - 1;
}

void buildTriggers(Document& doc, ClipMapData& out, std::vector<std::string>* warnings) {
    int models = 0;
    for (size_t i = 1; i < doc.ents.size(); i++) {
        Entity& e = doc.ents[i];
        if (e.brushes.empty()) {
            // "*N" / "?N" only exist for entities with brushes; one left over (e.g. from a map
            // imported from a zone) would point at a model this zone lacks. SP crashes on it.
            const std::string* m = e.find("model");
            if (m && m->size() > 1 && ((*m)[0] == '*' || (*m)[0] == '?')) {
                if (warnings)
                    warnings->push_back("entity " + std::to_string(i) + " (" + e.classname() + ") has model \"" + *m +
                                        "\" but no brushes; model key dropped");
                e.kv.erase(std::remove_if(e.kv.begin(), e.kv.end(), [](const KeyValue& kv) { return kv.key == "model"; }), e.kv.end());
            }
            continue;
        }
        const std::string cls = e.classname();
        if (worldgeom::isBrushModelClass(cls)) {  // "*N", numbered as buildClipMapData's cmodels
            Vec3 o;
            if (!e.origin(o)) e.setOrigin(worldgeom::brushModelOrigin(e));
            e.set("model", "*" + std::to_string(++models));
            continue;
        }
        if (!isBrushTriggerClass(cls)) continue;
        AABB all;
        for (const ::Brush& b : e.brushes)
            for (const Face& f : b.faces)
                for (const Vec3& v : f.winding) all.add(v);
        if (!all.valid()) continue;
        Vec3 origin;
        if (!e.origin(origin)) {
            origin = all.center();
            for (int k = 0; k < 3; k++) origin[k] = std::round(origin[k]);
            e.setOrigin(origin);
        }
        const int n = addTriggerModel(out, e.brushes, origin);
        e.set("model", "?" + std::to_string(n));
    }
    if (models && warnings) warnings->push_back("brush models: " + std::to_string(models) + " (script_brushmodel...) as *1..*" + std::to_string(models));
}

}  // namespace clip
