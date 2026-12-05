#include "zone/zoneexport.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <sstream>
#include "zone/animbuild.h"
#include "zone/gfxworld.h"
#include "zone/soundalias.h"
#include "zone/iw4.h"
#include "zone/weapondef.h"
#include "zone/menus.h"
#include "zone/zonebuild.h"
#include "zone/zonedump.h"
#include <miniz.h>

namespace zexport {
namespace fs = std::filesystem;

namespace {

constexpr uint32_t kXAnim = 2, kXModel = 4, kMaterial = 5, kImage = 10, kSound = 11, kWeapon = 28, kFx = 30, kTracer = 40;

uint64_t rd64(const void* p, size_t off) {
    uint64_t v;
    std::memcpy(&v, static_cast<const uint8_t*>(p) + off, 8);
    return v;
}
template <class T>
T get(const void* p, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const uint8_t*>(p) + off, sizeof(T));
    return v;
}
const char* strAt(const void* p, size_t off) { return reinterpret_cast<const char*>(rd64(p, off)); }
std::string lower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}
// Asset names: a leading ',' marks a by-name reference.
std::string bareName(const char* n) {
    if (!n) return "";
    return n[0] == ',' ? std::string(n + 1) : std::string(n);
}
const char* assetNameOf(uint32_t type, const void* header) {
    if (!header) return nullptr;
    if (type == kImage) return strAt(header, 0x20);
    if (type == 27) return strAt(header, 8);  // LocalizeEntry {value, name}
    return strAt(header, 0);
}
std::string scriptString(const Zone& z, uint16_t idx) {
    return idx < z.sim.scriptStrings.size() ? z.sim.scriptStrings[idx] : "";
}
std::string num(double v) {
    char b[64];
    std::snprintf(b, sizeof b, "%.6g", v);
    return b;
}

using Quat = std::array<float, 4>;  // x y z w
using V3 = std::array<float, 3>;
Quat qmul(const Quat& a, const Quat& b) {
    return {a[3] * b[0] + a[0] * b[3] + a[1] * b[2] - a[2] * b[1], a[3] * b[1] - a[0] * b[2] + a[1] * b[3] + a[2] * b[0],
            a[3] * b[2] + a[0] * b[1] - a[1] * b[0] + a[2] * b[3], a[3] * b[3] - a[0] * b[0] - a[1] * b[1] - a[2] * b[2]};
}
V3 qrot(const Quat& q, const V3& v) {
    const Quat p{v[0], v[1], v[2], 0};
    const Quat r = qmul(qmul(q, p), Quat{-q[0], -q[1], -q[2], q[3]});
    return {r[0], r[1], r[2]};
}
Quat qnorm(Quat q) {
    const float l = std::sqrt(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3]);
    if (l < 1e-12f) return {0, 0, 0, 1};
    for (float& c : q) c /= l;
    return q;
}
// Rotation -> X/Y/Z axis rows (the export's convention: row k = the rotated basis vector k).
void axesFromQuat(const Quat& q, float axis[3][3]) {
    const V3 x = qrot(q, {1, 0, 0}), y = qrot(q, {0, 1, 0}), zz = qrot(q, {0, 0, 1});
    for (int k = 0; k < 3; k++) axis[0][k] = x[k], axis[1][k] = y[k], axis[2][k] = zz[k];
}
float halfToFloat(uint16_t h) {
    const uint32_t sign = (h >> 15) & 1, e = (h >> 10) & 0x1F, m = h & 0x3FF;
    uint32_t bits;
    if (e == 0) bits = sign << 31;
    else bits = (sign << 31) | ((e - 15 + 127) << 23) | (m << 13);
    float f;
    std::memcpy(&f, &bits, 4);
    return f;
}

bool writeText(const fs::path& p, const std::string& text, const Options& o, const std::string& rel, Report& r) {
    std::error_code ec;
    if (!o.overwrite && fs::exists(p, ec)) {
        r.kept.push_back(rel);
        return true;
    }
    fs::create_directories(p.parent_path(), ec);
    std::ofstream f(p, std::ios::binary | std::ios::trunc);
    f << text;
    if (!f) {
        r.warnings.push_back("can't write " + p.string());
        return false;
    }
    r.written.push_back(rel);
    return true;
}

// ---- DXT ----
void rgb565(uint16_t c, uint8_t out[3]) {
    out[0] = static_cast<uint8_t>(((c >> 11) & 31) * 255 / 31);
    out[1] = static_cast<uint8_t>(((c >> 5) & 63) * 255 / 63);
    out[2] = static_cast<uint8_t>((c & 31) * 255 / 31);
}
void colorBlock(const uint8_t* b, uint8_t px[16][4], bool dxt1) {
    const uint16_t c0 = static_cast<uint16_t>(b[0] | (b[1] << 8)), c1 = static_cast<uint16_t>(b[2] | (b[3] << 8));
    uint8_t pal[4][4];
    rgb565(c0, pal[0]);
    rgb565(c1, pal[1]);
    pal[0][3] = pal[1][3] = 255;
    if (c0 > c1 || !dxt1) {
        for (int k = 0; k < 3; k++) {
            pal[2][k] = static_cast<uint8_t>((2 * pal[0][k] + pal[1][k]) / 3);
            pal[3][k] = static_cast<uint8_t>((pal[0][k] + 2 * pal[1][k]) / 3);
        }
        pal[2][3] = pal[3][3] = 255;
    } else {
        for (int k = 0; k < 3; k++) pal[2][k] = static_cast<uint8_t>((pal[0][k] + pal[1][k]) / 2), pal[3][k] = 0;
        pal[2][3] = 255;
        pal[3][3] = 0;
    }
    const uint32_t bits = b[4] | (b[5] << 8) | (b[6] << 16) | (static_cast<uint32_t>(b[7]) << 24);
    for (int i = 0; i < 16; i++) std::memcpy(px[i], pal[(bits >> (2 * i)) & 3], 4);
}
void decodeDxt(const uint8_t* data, size_t size, int w, int h, int kind, imageio::Rgba& out) {
    out.width = w;
    out.height = h;
    out.pixels.assign(static_cast<size_t>(w) * h * 4, 255);
    const int bw = (w + 3) / 4, bh = (h + 3) / 4, blockBytes = kind == 1 ? 8 : 16;
    for (int by = 0; by < bh; by++)
        for (int bx = 0; bx < bw; bx++) {
            const size_t at = (static_cast<size_t>(by) * bw + bx) * blockBytes;
            if (at + blockBytes > size) return;
            const uint8_t* b = data + at;
            uint8_t px[16][4];
            colorBlock(kind == 1 ? b : b + 8, px, kind == 1);
            if (kind == 3) {  // explicit 4-bit alpha
                for (int i = 0; i < 16; i++) px[i][3] = static_cast<uint8_t>(((b[i / 2] >> ((i & 1) * 4)) & 15) * 17);
            } else if (kind == 5) {  // interpolated alpha
                uint8_t a[8] = {b[0], b[1]};
                if (a[0] > a[1])
                    for (int k = 1; k < 7; k++) a[k + 1] = static_cast<uint8_t>(((7 - k) * a[0] + k * a[1]) / 7);
                else {
                    for (int k = 1; k < 5; k++) a[k + 1] = static_cast<uint8_t>(((5 - k) * a[0] + k * a[1]) / 5);
                    a[6] = 0;
                    a[7] = 255;
                }
                uint64_t bits = 0;
                for (int k = 0; k < 6; k++) bits |= static_cast<uint64_t>(b[2 + k]) << (8 * k);
                for (int i = 0; i < 16; i++) px[i][3] = a[(bits >> (3 * i)) & 7];
            }
            for (int i = 0; i < 16; i++) {
                const int x = bx * 4 + (i & 3), y = by * 4 + i / 4;
                if (x < w && y < h) std::memcpy(&out.pixels[(static_cast<size_t>(y) * w + x) * 4], px[i], 4);
            }
        }
}

// ---- weapon file ----
const char* const* surfaceNames() { return weapondef::kSurfaceNames; }

}  // namespace

void dxtToRgba(const uint8_t* data, size_t size, int w, int h, int kind, imageio::Rgba& out) { decodeDxt(data, size, w, h, kind, out); }

const void* Zone::find(uint32_t type, const std::string& name) const {
    const std::string want = lower(name);
    for (const zone::LoadedAsset& a : sim.assets)
        if (a.type == type && !a.reference) {
            const char* n = assetNameOf(type, a.header);
            if (n && lower(n) == want) return a.header;
        }
    return nullptr;
}

Related relatedZones(const std::string& ffPath) {
    Related r;
    const fs::path path(ffPath);
    const std::string stem = path.stem().string();
    std::error_code ec;
    if (zoneKind(path.filename().string()) == ZoneKind::Multiplayer) {
        // Multiplayer zones lean on common_mp.ff; what our (singleplayer) maps can take by name is
        // still what singleplayer always loads: common.ff.
        const fs::path commonMp = path.parent_path() / "common_mp.ff";
        if (lower(stem) != "common_mp" && fs::exists(commonMp, ec)) r.baseLevel = commonMp.string();
        const fs::path common = path.parent_path() / "common.ff";
        if (fs::exists(common, ec)) r.common = common.string();
        return r;
    }
    for (size_t at = stem.find('_'); at != std::string::npos; at = stem.find('_', at + 1)) {
        const fs::path cand = path.parent_path() / (stem.substr(at + 1) + ".ff");
        if (stem.size() > at + 1 && fs::exists(cand, ec)) {
            r.baseLevel = cand.string();
            break;
        }
    }
    const fs::path common = path.parent_path() / "common.ff";
    if (lower(stem) != "common" && fs::exists(common, ec)) r.common = common.string();
    return r;
}

std::vector<std::string> Zone::names(uint32_t type) const {
    std::set<std::string> out;
    for (const zone::LoadedAsset& a : sim.assets)
        if (a.type == type && !a.reference)
            if (const char* n = assetNameOf(type, a.header)) out.insert(n);
    return {out.begin(), out.end()};
}

bool open(const std::string& ffPath, Zone& out, std::string& error) {
    std::ifstream f(ffPath, std::ios::binary);
    if (!f) {
        error = "can't read " + ffPath;
        return false;
    }
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    out.path = ffPath;
    if (!readFastfile(bytes, out.ff, error)) return false;
    if (!zone::simulateLoad(out.ff.zone, out.sim, error)) {
        error = fs::path(ffPath).filename().string() + ": the zone doesn't load offline yet (" + error + ")";
        return false;
    }
    return true;
}

std::string weaponFile(const Zone& z, const void* c) {
    namespace w = weapondef;
    namespace o = weapondef::off;
    const uint8_t* cb = static_cast<const uint8_t*>(c);
    const uint8_t* d = reinterpret_cast<const uint8_t*>(rd64(c, o::cWeapDef));
    std::string out = "WEAPONFILE";
    auto kv = [&](const std::string& k, const std::string& v) { out += "\\" + k + "\\" + v; };
    auto ptrName = [&](const uint8_t* base, size_t off) { return base ? bareName(strAt(reinterpret_cast<const void*>(rd64(base, off)), 0)) : ""; };
    auto nameOfPtr = [&](uint64_t p) { return p ? bareName(strAt(reinterpret_cast<const void*>(p), 0)) : std::string(); };
    auto soundName = [&](const uint8_t* base, size_t off) {  // field -> 8-byte slot -> alias name
        const uint64_t slot = rd64(base, off);
        return slot ? bareName(reinterpret_cast<const char*>(rd64(reinterpret_cast<const void*>(slot), 0))) : std::string();
    };
    (void)ptrName;
    for (const w::Field& f : w::fields()) {
        const uint8_t* b = f.complete ? cb : d;
        if (!b) continue;
        std::string v;
        switch (f.kind) {
            case w::Kind::Str: {
                const char* s = strAt(b, f.offset);
                if (!s || !*s) continue;
                v = s;
                break;
            }
            case w::Kind::Int: v = std::to_string(get<int32_t>(b, f.offset)); break;
            case w::Kind::Float: v = num(get<float>(b, f.offset)); break;
            case w::Kind::Bool: v = b[f.offset] ? "1" : "0"; break;
            case w::Kind::Msec: v = num(get<int32_t>(b, f.offset) / 1000.0); break;
            case w::Kind::Enum: {
                const int32_t e = get<int32_t>(b, f.offset);
                int n = 0;
                while (f.enumNames && f.enumNames[n]) n++;
                if (e < 0 || e >= n) continue;
                v = f.enumNames[e];
                break;
            }
            case w::Kind::Model:
            case w::Kind::Fx:
            case w::Kind::Material: v = nameOfPtr(rd64(b, f.offset)); break;
            case w::Kind::Sound: v = soundName(b, f.offset); break;
            case w::Kind::Ignored:
                if (f.offset == o::dAccuracyGraphName0 || f.offset == o::dAccuracyGraphName1) {
                    const char* s = strAt(b, f.offset);
                    v = s ? s : "";
                } else {
                    v = nameOfPtr(rd64(b, f.offset));  // physCollmap, tracerType
                }
                break;
        }
        if (v.empty() && f.kind != w::Kind::Str) {
            if (f.kind == w::Kind::Model || f.kind == w::Kind::Fx || f.kind == w::Kind::Material || f.kind == w::Kind::Sound ||
                f.kind == w::Kind::Ignored)
                continue;
        }
        kv(f.key, v);
    }
    if (d) {
        for (int i = 0; i < w::kModelCount; i++) {
            const uint64_t a = rd64(d, o::dGunModels), b = rd64(d, o::dWorldModels);
            const std::string g = a ? nameOfPtr(rd64(reinterpret_cast<const void*>(a), 8 * i)) : "";
            const std::string wm = b ? nameOfPtr(rd64(reinterpret_cast<const void*>(b), 8 * i)) : "";
            const std::string suffix = i ? std::to_string(i + 1) : "";
            if (!g.empty()) kv("gunModel" + suffix, g);
            if (!wm.empty()) kv("worldModel" + suffix, wm);
        }
        auto noteMap = [&](size_t keys, size_t values, const char* key) {
            const uint64_t k = rd64(d, keys), v = rd64(d, values);
            if (!k || !v) return;
            std::string s;
            for (int i = 0; i < w::kNoteMaps; i++) {
                const uint16_t a = get<uint16_t>(reinterpret_cast<const void*>(k), 2 * i), b = get<uint16_t>(reinterpret_cast<const void*>(v), 2 * i);
                if (!a) continue;
                s += (s.empty() ? "" : " ") + scriptString(z, a) + " " + scriptString(z, b);
            }
            if (!s.empty()) kv(key, s);
        };
        noteMap(o::dNoteSoundKeys, o::dNoteSoundValues, "notetrackSoundMap");
        noteMap(o::dNoteRumbleKeys, o::dNoteRumbleValues, "notetrackRumbleMap");
        if (const uint64_t bs = rd64(d, o::dBounceSound))
            for (int s = 0; s < w::kSurfaceTypes; s++) {
                const std::string a = soundName(reinterpret_cast<const uint8_t*>(bs), 8 * s);
                const std::string suffix = std::string("_") + surfaceNames()[s];
                if (a.size() > suffix.size() && a.compare(a.size() - suffix.size(), suffix.size(), suffix) == 0) {
                    kv("bounceSound", a.substr(0, a.size() - suffix.size()));
                    break;
                }
            }
        auto floats = [&](size_t off, int n, const std::function<std::string(int)>& key) {
            const uint64_t p = rd64(d, off);
            if (!p) return;
            for (int i = 0; i < n; i++) kv(key(i), num(get<float>(reinterpret_cast<const void*>(p), 4 * i)));
        };
        floats(o::dParallelBounce, w::kSurfaceTypes, [](int s) { return std::string("parallel") + surfaceNames()[s] + "Bounce"; });
        floats(o::dPerpendicularBounce, w::kSurfaceTypes, [](int s) { return std::string("perpendicular") + surfaceNames()[s] + "Bounce"; });
        floats(o::dLocationDamage, w::kHitLocs, [](int h) { return std::string(w::hitLocKey(h)); });
    }
    if (const uint64_t anims = rd64(c, o::cXAnims))
        for (int a = 0; a < w::kAnimCount; a++) {
            const char* s = strAt(reinterpret_cast<const void*>(anims), 8 * a);
            if (s && *s) kv(w::animKey(a), bareName(s));
        }
    if (const uint64_t tags = rd64(c, o::cHideTags)) {
        std::string s;
        for (int i = 0; i < w::kHideTags; i++) {
            const uint16_t t = get<uint16_t>(reinterpret_cast<const void*>(tags), 2 * i);
            if (t) s += (s.empty() ? "" : " ") + scriptString(z, t);
        }
        if (!s.empty()) kv("hideTags", s);
    }
    return out;
}

// ---- models ----
namespace {
struct Skel {
    std::string name;
    std::string parent;  // "" = root
    Quat local{0, 0, 0, 1};
    V3 trans{};       // XModel trans (the game adds it to the anim's translation)
    bool hasParent = false;
    Quat world{0, 0, 0, 1};
    V3 worldT{};
};
// A model's bones: names, parents, local bind (quats/trans) and world bind (baseMat).
std::vector<Skel> skeletonOf(const Zone& z, const iw4::XModel& m) {
    std::vector<Skel> bones(m.numBones);
    const int nr = m.numRootBones;
    for (int i = 0; i < m.numBones; i++) {
        Skel& b = bones[i];
        b.name = lower(m.boneNames ? scriptString(z, m.boneNames[i]) : "bone" + std::to_string(i));
        if (m.baseMat) {
            const iw4::DObjAnimMat& bm = m.baseMat[i];
            b.world = qnorm({bm.quat[0], bm.quat[1], bm.quat[2], bm.quat[3]});
            b.worldT = {bm.trans[0], bm.trans[1], bm.trans[2]};
        }
        if (i >= nr && m.parentList) {
            const int parent = i - m.parentList[i - nr];
            if (parent >= 0 && parent < i) {
                b.parent = bones[parent].name;
                b.hasParent = true;
            }
            if (m.quats) {
                const short* q = m.quats + 4 * (i - nr);
                b.local = qnorm({q[0] / 32767.0f, q[1] / 32767.0f, q[2] / 32767.0f, q[3] / 32767.0f});
            }
            if (m.trans) b.trans = {m.trans[3 * (i - nr)], m.trans[3 * (i - nr) + 1], m.trans[3 * (i - nr) + 2]};
        } else {
            b.local = b.world;
            b.trans = b.worldT;
        }
    }
    return bones;
}
// The colour map of a material the zone has (semantic 2), else the caller's lookup.
std::string colorImage(const Zone& z, const iw4::Material* mat, const Options& o, const void** imageOut) {
    *imageOut = nullptr;
    if (!mat) return "";
    const std::string name = bareName(mat->info.name);
    if (mat->textureTable && mat->textureCount)
        for (int i = 0; i < mat->textureCount; i++) {
            const uint8_t* t = reinterpret_cast<const uint8_t*>(mat->textureTable) + 16 * i;
            if (t[7] != 2) continue;  // TS_COLOR_MAP
            const void* img = reinterpret_cast<const void*>(rd64(t, 8));
            if (!img) continue;
            *imageOut = img;
            return bareName(strAt(img, 0x20));
        }
    return o.materialImage ? o.materialImage(lower(name)) : "";
}
}  // namespace

bool modelToExport(const Zone& z, const void* xm, xmodelexport::Model& out, std::vector<std::string>& textures, const Options& o,
                   std::vector<std::string>& warnings) {
    const iw4::XModel& m = *static_cast<const iw4::XModel*>(xm);
    out = xmodelexport::Model{};
    out.version = 6;
    const std::vector<Skel> sk = skeletonOf(z, m);
    std::map<std::string, int> idx;
    for (size_t i = 0; i < sk.size(); i++) {
        xmodelexport::Bone b;
        b.name = sk[i].name;
        b.parent = sk[i].hasParent ? idx[sk[i].parent] : -1;
        for (int k = 0; k < 3; k++) b.offset[k] = sk[i].worldT[k];
        axesFromQuat(sk[i].world, b.axis);
        idx[b.name] = static_cast<int>(i);
        out.bones.push_back(b);
    }
    const iw4::XModelLodInfo& lod = m.lodInfo[0];
    if (!lod.modelSurfs || !lod.modelSurfs->surfs) {
        warnings.push_back(bareName(m.name) + ": no surfaces in this zone");
        return false;
    }
    std::map<const iw4::Material*, int> matIndex;
    for (int s = 0; s < lod.numsurfs; s++) {
        const iw4::XSurface& xs = lod.modelSurfs->surfs[s];
        const iw4::Material* mat = m.materialHandles ? m.materialHandles[lod.surfIndex + s] : nullptr;
        int mi;
        if (auto it = matIndex.find(mat); it != matIndex.end()) {
            mi = it->second;
        } else {
            xmodelexport::Material em;
            em.name = mat ? bareName(mat->info.name) : "default";
            if (em.name.rfind("mc/", 0) == 0) em.name = em.name.substr(3);  // the compiler looks up mc/<name>
            for (char& c : em.name)
                if (c == '/' || c == '\\' || c == ' ') c = '_';
            em.type = "Lambert";
            const void* img = nullptr;
            const std::string image = colorImage(z, mat, o, &img);
            if (!image.empty()) {
                em.texture = image + ".png";
                textures.push_back(image);
            }
            mi = static_cast<int>(out.materials.size());
            matIndex[mat] = mi;
            out.materials.push_back(em);
        }
        const int object = static_cast<int>(out.objects.size());
        out.objects.push_back("surf" + std::to_string(s));
        const int base = static_cast<int>(out.verts.size());
        const auto* pv = reinterpret_cast<const uint8_t*>(xs.verts0);
        std::vector<std::vector<std::pair<int, float>>> weights(xs.vertCount);
        // Skinned: vertsBlend groups of 1..4 influences; rigid: vertList runs of one bone each.
        size_t blendAt = 0, v = 0;
        const unsigned short* blend = xs.vertInfo.vertsBlend;
        for (int g = 0; g < 4 && blend; g++)
            for (int n = 0; n < xs.vertInfo.vertCount[g] && v < xs.vertCount; n++, v++) {
                const int b0 = blend[blendAt] / 64;
                float rest = 0;
                std::vector<std::pair<int, float>> wv;
                for (int k = 0; k < g; k++) {
                    const int bk = blend[blendAt + 1 + 2 * k] / 64;
                    const float wk = blend[blendAt + 2 + 2 * k] / 65536.0f;
                    wv.push_back({bk, wk});
                    rest += wk;
                }
                wv.insert(wv.begin(), {b0, std::max(0.0f, 1.0f - rest)});
                weights[v] = wv;
                blendAt += 1 + 2 * g;
            }
        if (v == 0 && xs.vertList)
            for (unsigned l = 0; l < xs.vertListCount; l++)
                for (int n = 0; n < xs.vertList[l].vertCount && v < xs.vertCount; n++, v++)
                    weights[v] = {{xs.vertList[l].boneOffset / 64, 1.0f}};
        for (; v < xs.vertCount; v++) weights[v] = {{0, 1.0f}};
        for (int i = 0; i < xs.vertCount; i++) {
            xmodelexport::Vertex ev;
            const float* xyz = reinterpret_cast<const float*>(pv + 32 * i);
            for (int k = 0; k < 3; k++) ev.pos[k] = xyz[k];
            for (auto& [b, wgt] : weights[i])
                if (b >= 0 && b < static_cast<int>(out.bones.size())) ev.weights.push_back({b, wgt});
            if (ev.weights.empty()) ev.weights.push_back({0, 1.0f});
            out.verts.push_back(ev);
        }
        for (int t = 0; t < xs.triCount; t++) {
            xmodelexport::Face f;
            f.object = object;
            f.material = mi;
            for (int k = 0; k < 3; k++) {
                const int vi = xs.triIndices[3 * t + (2 - k)];  // the game's clockwise -> export order
                const uint8_t* vp = pv + 32 * vi;
                xmodelexport::FaceVertex& fv = f.v[k];
                fv.vert = base + vi;
                const Vec3 n = gfx::unpackUnitVec(get<uint32_t>(vp, 24));
                fv.normal[0] = static_cast<float>(n.x), fv.normal[1] = static_cast<float>(n.y), fv.normal[2] = static_cast<float>(n.z);
                for (int c = 0; c < 4; c++) fv.color[c] = vp[16 + c] / 255.0f;
                const uint32_t uv = get<uint32_t>(vp, 20);
                fv.uv[0] = halfToFloat(static_cast<uint16_t>(uv & 0xFFFF));
                fv.uv[1] = halfToFloat(static_cast<uint16_t>(uv >> 16));
            }
            out.faces.push_back(f);
        }
    }
    return true;
}

// ---- anims ----
bool animToExport(const Zone& z, const void* ap, const std::vector<const void*>& skeletons, xanimexport::Anim& out,
                  std::vector<std::string>& warnings) {
    const iw4::XAnimParts& a = *static_cast<const iw4::XAnimParts*>(ap);
    const std::string aname = bareName(a.name);
    out = xanimexport::Anim{};
    out.version = 3;
    out.framerate = a.framerate > 0 ? a.framerate : 30;
    const int parts = a.boneCount[9];
    const int frames = a.numframes + 1;
    for (int p = 0; p < parts; p++) out.parts.push_back(lower(a.names ? scriptString(z, a.names[p]) : "part" + std::to_string(p)));
    if (a.deltaPart) warnings.push_back("anim " + aname + ": root motion (delta part) left out");

    // Keys per part: rotation and translation tracks, each a list of (frame, value).
    struct RotTrack { std::vector<int> frames; std::vector<Quat> keys; };
    struct TransTrack { bool has = false; std::vector<int> frames; std::vector<V3> keys; };
    std::vector<RotTrack> rot(parts);
    std::vector<TransTrack> tr(parts);
    const uint8_t* dataByte = reinterpret_cast<const uint8_t*>(a.dataByte);
    const int16_t* dataShort = a.dataShort;
    const float* dataInt = reinterpret_cast<const float*>(a.dataInt);
    const int16_t* rShort = a.randomDataShort;
    const uint8_t* rByte = reinterpret_cast<const uint8_t*>(a.randomDataByte);
    const bool bigIndices = a.numframes >= 256;
    const uint16_t* indices = bigIndices ? a.indices._2 : nullptr;
    size_t ib = 0, is = 0, ii = 0, irs = 0, irb = 0, ix = 0;
    auto keyFrames = [&](int count) {  // count + 1 key frame numbers
        std::vector<int> f(count + 1);
        for (int k = 0; k <= count; k++) f[k] = bigIndices ? indices[ix++] : dataByte[ib++];
        return f;
    };
    const float qs = 1.0f / 32767.0f;
    int p = 0;
    for (int n = 0; n < a.boneCount[0]; n++, p++) rot[p].keys = {{0, 0, 0, 1}}, rot[p].frames = {0};
    for (int n = 0; n < a.boneCount[1]; n++, p++) {  // half quat, keyed
        const int count = static_cast<uint16_t>(dataShort[is++]);
        rot[p].frames = keyFrames(count);
        for (int k = 0; k <= count; k++, irs += 2) rot[p].keys.push_back(qnorm({0, 0, rShort[irs] * qs, rShort[irs + 1] * qs}));
    }
    for (int n = 0; n < a.boneCount[2]; n++, p++) {  // full quat, keyed
        const int count = static_cast<uint16_t>(dataShort[is++]);
        rot[p].frames = keyFrames(count);
        for (int k = 0; k <= count; k++, irs += 4)
            rot[p].keys.push_back(qnorm({rShort[irs] * qs, rShort[irs + 1] * qs, rShort[irs + 2] * qs, rShort[irs + 3] * qs}));
    }
    for (int n = 0; n < a.boneCount[3]; n++, p++, is += 2)  // half quat, constant
        rot[p].keys = {qnorm({0, 0, dataShort[is] * qs, dataShort[is + 1] * qs})}, rot[p].frames = {0};
    for (int n = 0; n < a.boneCount[4]; n++, p++, is += 4)  // full quat, constant
        rot[p].keys = {qnorm({dataShort[is] * qs, dataShort[is + 1] * qs, dataShort[is + 2] * qs, dataShort[is + 3] * qs})},
        rot[p].frames = {0};
    // Translations reference parts by index (a dataByte each).
    for (int n = 0; n < a.boneCount[5]; n++) {  // small trans: byte keys
        const int count = static_cast<uint16_t>(dataShort[is++]);
        const int part = dataByte[ib++];
        TransTrack t;
        t.has = true;
        t.frames = keyFrames(count);
        const float* mn = dataInt + ii;
        ii += 6;
        for (int k = 0; k <= count; k++, irb += 3)
            t.keys.push_back({mn[0] + rByte[irb] * mn[3], mn[1] + rByte[irb + 1] * mn[4], mn[2] + rByte[irb + 2] * mn[5]});
        if (part < parts) tr[part] = t;
    }
    for (int n = 0; n < a.boneCount[6]; n++) {  // trans: u16 keys
        const int count = static_cast<uint16_t>(dataShort[is++]);
        const int part = dataByte[ib++];
        TransTrack t;
        t.has = true;
        t.frames = keyFrames(count);
        const float* mn = dataInt + ii;
        ii += 6;
        for (int k = 0; k <= count; k++, irs += 3) {
            const uint16_t* u = reinterpret_cast<const uint16_t*>(rShort + irs);
            t.keys.push_back({mn[0] + u[0] * mn[3], mn[1] + u[1] * mn[4], mn[2] + u[2] * mn[5]});
        }
        if (part < parts) tr[part] = t;
    }
    for (int n = 0; n < a.boneCount[7]; n++) {  // trans, constant
        const int part = dataByte[ib++];
        TransTrack t;
        t.has = true;
        t.frames = {0};
        t.keys = {{dataInt[ii], dataInt[ii + 1], dataInt[ii + 2]}};
        ii += 3;
        if (part < parts) tr[part] = t;
    }
    for (int n = 0; n < a.boneCount[8]; n++) ib++;  // no trans
    (void)ii;

    // The skeleton: bones of the given models by name (first model wins), parents by name.
    std::map<std::string, Skel> skel;
    std::vector<std::string> skelOrder;
    for (const void* m : skeletons)
        if (m) {
            std::vector<Skel> bones = skeletonOf(z, *static_cast<const iw4::XModel*>(m));
            // A view-hands rig: weapon anims carry the arms' full offsets. Some SP rigs (oilrig's
            // viewhands_player_sas_woodland) store real bone trans where MP / base rigs store 0;
            // adding those put every arm bone at bind pose + pose (hands and gun pulled apart in
            // game). The compiler zeroes hand-rig trans, so pose the anim against zero trans too.
            bool view = false, torso = false;
            for (const Skel& b : bones) view |= b.name == "tag_view", torso |= b.name == "tag_torso";
            if (view && torso)
                for (Skel& b : bones) b.trans = V3{};
            for (const Skel& b : bones)
                if (skel.emplace(b.name, b).second) skelOrder.push_back(b.name);
        }
    std::map<std::string, int> partOf;
    for (int i = 0; i < parts; i++) partOf[out.parts[i]] = i;
    size_t missing = 0;
    std::string some;
    for (const std::string& pn : out.parts)
        if (!skel.count(pn) && missing++ < 6) some += (some.empty() ? "" : ", ") + pn;
    if (missing)
        warnings.push_back("anim " + aname + ": " + std::to_string(missing) + " part(s) aren't in its models' skeletons (exported as roots: " + some +
                           (missing > 6 ? ", ..." : "") + ")");

    auto sampleQ = [&](const RotTrack& t, int f) {
        if (t.keys.size() == 1 || f <= t.frames.front()) return t.keys.front();
        for (size_t k = 1; k < t.keys.size(); k++)
            if (f <= t.frames[k]) {
                const float w = float(f - t.frames[k - 1]) / float(std::max(1, t.frames[k] - t.frames[k - 1]));
                Quat q;
                for (int c = 0; c < 4; c++) q[c] = t.keys[k - 1][c] + (t.keys[k][c] - t.keys[k - 1][c]) * w;
                return qnorm(q);
            }
        return t.keys.back();
    };
    auto sampleT = [&](const TransTrack& t, int f) {
        if (t.keys.size() == 1 || f <= t.frames.front()) return t.keys.front();
        for (size_t k = 1; k < t.keys.size(); k++)
            if (f <= t.frames[k]) {
                const float w = float(f - t.frames[k - 1]) / float(std::max(1, t.frames[k] - t.frames[k - 1]));
                V3 v;
                for (int c = 0; c < 3; c++) v[c] = t.keys[k - 1][c] + (t.keys[k][c] - t.keys[k - 1][c]) * w;
                return v;
            }
        return t.keys.back();
    };
    // View hands + gun: the game hangs the gun's root (j_gun) off the hands' tag_weapon. Written in
    // true model space like the stock tools' exports (animbuild::kGunModelSpaceMarker).
    std::set<std::string> handsChain;  // tag_weapon and its ancestors
    if (skel.count("tag_view") && skel.count("tag_weapon"))
        for (std::string b = "tag_weapon"; !b.empty() && handsChain.size() < 256;) {
            handsChain.insert(b);
            auto it = skel.find(b);
            b = it != skel.end() && it->second.hasParent ? it->second.parent : std::string();
        }
    out.frames.assign(frames, std::vector<xanimexport::PartPose>(parts));
    for (int f = 0; f < frames; f++) {
        std::map<std::string, std::pair<Quat, V3>> world;
        std::function<std::pair<Quat, V3>(const std::string&, int)> worldOf = [&](const std::string& bone, int depth) {
            if (auto it = world.find(bone); it != world.end()) return it->second;
            auto sit = skel.find(bone);
            auto pit = partOf.find(bone);
            Quat lq{0, 0, 0, 1};
            V3 lt{};
            const bool hasParent = sit != skel.end() && sit->second.hasParent && depth < 256;
            if (pit != partOf.end()) {
                lq = sampleQ(rot[pit->second], f);
                const TransTrack& t = tr[pit->second];
                if (t.has) lt = sampleT(t, f);
                if (hasParent)  // the game adds the model's trans to the anim's
                    for (int k = 0; k < 3; k++) lt[k] += sit->second.trans[k];
            } else if (sit != skel.end()) {
                lq = sit->second.local;
                lt = sit->second.trans;
            }
            std::pair<Quat, V3> r{lq, lt};
            const bool gunRoot = !handsChain.empty() && sit != skel.end() && !sit->second.hasParent && !handsChain.count(bone) && depth < 256;
            if (hasParent || gunRoot) {
                const auto pw = worldOf(hasParent ? sit->second.parent : std::string("tag_weapon"), depth + 1);
                const V3 rt = qrot(pw.first, lt);
                r = {qnorm(qmul(pw.first, lq)), {pw.second[0] + rt[0], pw.second[1] + rt[1], pw.second[2] + rt[2]}};
            }
            world[bone] = r;
            return r;
        };
        for (int i = 0; i < parts; i++) {
            const auto w = worldOf(out.parts[i], 0);
            xanimexport::PartPose& pp = out.frames[f][i];
            for (int k = 0; k < 3; k++) pp.offset[k] = w.second[k];
            axesFromQuat(w.first, pp.axis);
        }
    }
    for (int n = 0; n < a.notifyCount && a.notify; n++) {
        const std::string nm = scriptString(z, a.notify[n].name);
        if (nm.empty() || nm == "end") continue;
        out.notes.push_back({static_cast<int>(std::lround(a.notify[n].time * a.numframes)), nm});
    }
    return true;
}

// ---- images ----
bool iwiToRgba(const IwiImage& img, imageio::Rgba& out, std::string& error) {
    if (img.levels.empty()) {
        error = "no pixels";
        return false;
    }
    const IwiLevel& l = img.levels[0];
    if (img.format == IwiFormat::Dxt1 || img.format == IwiFormat::Dxt3 || img.format == IwiFormat::Dxt5) {
        decodeDxt(l.data.data(), l.data.size(), l.width, l.height, img.format == IwiFormat::Dxt1 ? 1 : img.format == IwiFormat::Dxt3 ? 3 : 5, out);
        return true;
    }
    out.width = l.width;
    out.height = l.height;
    out.pixels.resize(static_cast<size_t>(l.width) * l.height * 4);
    for (int y = 0; y < l.height; y++)
        for (int x = 0; x < l.width; x++) {
            const uint8_t* s = &l.data[static_cast<size_t>(y) * l.rowPitch + 4 * x];
            uint8_t* d = &out.pixels[(static_cast<size_t>(y) * l.width + x) * 4];
            d[0] = s[2], d[1] = s[1], d[2] = s[0], d[3] = s[3];  // BGRA -> RGBA
        }
    return true;
}

bool imageToRgba(const Zone& z, const void* image, const Options& o, imageio::Rgba& out, std::string& error) {
    (void)z;
    const iw4::GfxImage& im = *static_cast<const iw4::GfxImage*>(image);
    const std::string name = bareName(im.name);
    const auto* ld = reinterpret_cast<const uint8_t*>(im.texture.loadDef);
    const int w = im.width, h = im.height;
    if (ld && get<int32_t>(ld, 12) > 0 && w > 0 && h > 0) {
        const uint32_t format = get<uint32_t>(ld, 8);
        const uint8_t* px = ld + 16;
        const size_t size = static_cast<size_t>(get<int32_t>(ld, 12));
        const uint32_t dxt1 = 0x31545844, dxt3 = 0x33545844, dxt5 = 0x35545844;
        if (format == dxt1 || format == dxt3 || format == dxt5) {
            decodeDxt(px, size, w, h, format == dxt1 ? 1 : format == dxt3 ? 3 : 5, out);
            return true;
        }
        out.width = w;
        out.height = h;
        out.pixels.assign(static_cast<size_t>(w) * h * 4, 255);
        const size_t n = static_cast<size_t>(w) * h;
        if (format == 21 || format == 22) {  // A8R8G8B8 / X8R8G8B8: BGRA bytes
            if (size < n * 4) { error = name + ": short pixel data"; return false; }
            for (size_t i = 0; i < n; i++) {
                out.pixels[4 * i] = px[4 * i + 2], out.pixels[4 * i + 1] = px[4 * i + 1], out.pixels[4 * i + 2] = px[4 * i];
                out.pixels[4 * i + 3] = format == 21 ? px[4 * i + 3] : 255;
            }
            return true;
        }
        if (format == 50 || format == 28) {  // L8 / A8
            if (size < n) { error = name + ": short pixel data"; return false; }
            for (size_t i = 0; i < n; i++) {
                if (format == 50) out.pixels[4 * i] = out.pixels[4 * i + 1] = out.pixels[4 * i + 2] = px[i];
                else out.pixels[4 * i + 3] = px[i];
            }
            return true;
        }
        if (format == 51) {  // A8L8
            if (size < 2 * n) { error = name + ": short pixel data"; return false; }
            for (size_t i = 0; i < n; i++) {
                out.pixels[4 * i] = out.pixels[4 * i + 1] = out.pixels[4 * i + 2] = px[2 * i];
                out.pixels[4 * i + 3] = px[2 * i + 1];
            }
            return true;
        }
        error = name + ": pixel format " + std::to_string(format) + " isn't decoded";
        return false;
    }
    if (o.streamedImage) {
        IwiImage iwi;
        if (o.streamedImage(name, iwi)) return iwiToRgba(iwi, out, error);
    }
    error = name + ": streams from the game's IWDs, which aren't available here";
    return false;
}



// ---- effects ----
namespace {
const char* const kFxTypes[] = {"billboardSprite", "orientedSprite", "tail", "trail", "cloud", "sparkCloud", "sparkFountain",
                                "model", "light", "spotLight", "sound", "decal", "runner"};
const std::pair<const char*, uint32_t> kFxFlags[] = {
    {"spawnRelative", 0x2}, {"spawnFrustumCull", 0x4}, {"runnerUsesRandRot", 0x8}, {"spawnOffsetSphere", 0x10},
    {"spawnOffsetCylinder", 0x20}, {"useCollision", 0x100}, {"dieOnTouch", 0x200}, {"drawPastFog", 0x400},
    {"drawWithViewModel", 0x800}, {"blocksSight", 0x1000}, {"drawInThermalViewOnly", 0x2000},
    {"trailOrientByVelocity", 0x4000}, {"emitOrientByElem", 0x8000}, {"modelUsesPhysics", 0x8000000},
    {"nonUniformScale", 0x10000000}, {"fountainDisableCollision", 0x80000000u}};
constexpr float kRadToDeg = 57.29577951308232f;
std::string graphText(const char* key, const std::vector<float>& t, const std::vector<std::vector<float>>& c0,
                      const std::vector<std::vector<float>>* c1) {
    std::string o = std::string("\t") + key + " 1 { {";
    auto curve = [&](const std::vector<std::vector<float>>& c) {
        for (size_t i = 0; i < t.size(); i++) {
            o += " " + num(t[i]);
            for (float v : c[i]) o += " " + num(v);
        }
    };
    curve(c0);
    o += " } {";
    curve(c1 ? *c1 : c0);
    o += " } };\n";
    return o;
}
}  // namespace

std::string effectFile(const void* fx, std::set<std::string>& deps, std::set<std::string>& materials) {
    const uint8_t* f = static_cast<const uint8_t*>(fx);
    const int looping = get<int32_t>(f, 20), oneShot = get<int32_t>(f, 24), emission = get<int32_t>(f, 28);
    const uint8_t* elems = reinterpret_cast<const uint8_t*>(rd64(f, 32));
    std::string out = "iwfx 2\n\n";
    const int n = looping + oneShot + emission;
    auto range = [&](const uint8_t* d, size_t off, const char* key, float k = 1.0f) {
        const float a = get<float>(d, off) * k, b = get<float>(d, off + 4) * k;
        if (a != 0 || b != 0) out += std::string("\t") + key + " " + num(a) + " " + num(b) + ";\n";
    };
    for (int i = 0; elems && i < n; i++) {
        const uint8_t* d = elems + 288 * i;
        const uint8_t type = d[176];
        const uint32_t flags = get<uint32_t>(d, 0);
        const int velN = std::max<int>(1, d[178]), visN = std::max<int>(1, d[179]);
        const auto* vel = reinterpret_cast<const float*>(rd64(d, 184));
        const auto* vis = reinterpret_cast<const uint8_t*>(rd64(d, 192));
        // which random amplitudes are present
        bool rv[2] = {false, false}, rc = false, ra = false, rs0 = false, rs1 = false, rsc = false, rr = false;
        for (int s = 0; vel && s <= velN; s++)
            for (int g = 0; g < 2; g++)
                for (int ax = 0; ax < 3; ax++) rv[g] |= vel[24 * s + 12 * g + 3 + ax] != 0;
        for (int s = 0; vis && s <= visN; s++) {
            const uint8_t* st = vis + 48 * s;
            rc |= st[0] != st[24] || st[1] != st[25] || st[2] != st[26];
            ra |= st[3] != st[27];
            rr |= get<float>(st, 28) != 0;
            rs0 |= get<float>(st, 36) != 0;
            rs1 |= get<float>(st, 40) != 0;
            rsc |= get<float>(st, 44) != 0;
        }
        out += "{\n\tname \"elem" + std::to_string(i) + "\";\n\teditorFlags";
        if (i < looping) out += " looping";
        if (rv[0]) out += " useRandVel0";
        if (rv[1]) out += " useRandVel1";
        if (rc) out += " useRandColor";
        if (ra) out += " useRandAlpha";
        if (rs0) out += " useRandSize0";
        if (rs1) out += " useRandSize1";
        if (rsc) out += " useRandScale";
        if (rr) out += " useRandRotDelta";
        if (d[282]) out += " useItemClip";
        out += ";\n\tflags";
        const uint32_t rel = flags & 0xC0;
        if (rel == 0x40) out += " runRelToSpawn";
        else if (rel == 0x80) out += " runRelToEffect";
        else if (rel == 0xC0) out += " runRelToOffset";
        const uint32_t cloud = flags & 0x60000000;
        if (cloud == 0x20000000) out += " cloudShapeSphereLarge";
        else if (cloud == 0x40000000) out += " cloudShapeSphereMedium";
        else if (cloud == 0x60000000) out += " cloudShapeSphereSmall";
        for (const auto& [nm, bit] : kFxFlags)
            if ((flags & bit) == bit && bit != 0x10000000u) out += std::string(" ") + nm;
        if (flags & 0x10000000u) out += " nonUniformScale";
        out += ";\n";
        const int32_t s0 = get<int32_t>(d, 4), s1 = get<int32_t>(d, 8);
        if (i < looping) out += "\tspawnLooping " + std::to_string(s0) + " " + std::to_string(s1 == 0x7FFFFFFF ? 0 : s1) + ";\n";
        else out += "\tspawnOneShot " + std::to_string(s0) + " " + std::to_string(s1) + ";\n";
        range(d, 12, "spawnRange");
        range(d, 20, "fadeInRange");
        range(d, 28, "fadeOutRange");
        if (get<float>(d, 36) != 0) out += "\tspawnFrustumCullRadius " + num(get<float>(d, 36)) + ";\n";
        out += "\tspawnDelayMsec " + std::to_string(get<int32_t>(d, 40)) + " " + std::to_string(get<int32_t>(d, 44)) + ";\n";
        out += "\tlifeSpanMsec " + std::to_string(get<int32_t>(d, 48)) + " " + std::to_string(get<int32_t>(d, 52)) + ";\n";
        const char* org[3] = {"spawnOrgX", "spawnOrgY", "spawnOrgZ"};
        for (int k = 0; k < 3; k++) range(d, 56 + 8 * k, org[k]);
        range(d, 80, "spawnOffsetRadius");
        range(d, 88, "spawnOffsetHeight");
        const char* ang[3] = {"spawnAnglePitch", "spawnAngleYaw", "spawnAngleRoll"};
        for (int k = 0; k < 3; k++) range(d, 96 + 8 * k, ang[k], kRadToDeg);
        const char* avel[3] = {"angleVelPitch", "angleVelYaw", "angleVelRoll"};
        for (int k = 0; k < 3; k++) range(d, 120 + 8 * k, avel[k], kRadToDeg * 1000.0f);
        range(d, 144, "initialRot", kRadToDeg);
        range(d, 152, "gravity", 100.0f);
        range(d, 160, "elasticity");
        const bool hasMaterial = type <= 4 || type == 11;
        if (hasMaterial) {
            std::string beh;
            if (d[168] & 1) beh += " startRandom";
            if (d[168] & 2) beh += " startIndexed";
            if (d[168] & 4) beh += " playOverLife";
            if (d[168] & 8) beh += " loopOnlyNTimes";
            if (!beh.empty()) out += "\tatlasBehavior" + beh + ";\n";
            out += "\tatlasIndex " + std::to_string(d[169]) + ";\n\tatlasFps " + std::to_string(d[170]) + ";\n\tatlasLoopCount " +
                   std::to_string(d[171]) + ";\n\tatlasColIndexBits " + std::to_string(d[172]) + ";\n\tatlasRowIndexBits " +
                   std::to_string(d[173]) + ";\n\tatlasEntryCount " + std::to_string(d[174] | (d[175] << 8)) + ";\n";
        }
        // graphs from the samples
        if (vel && (flags & 0x3000000)) {
            const float k = 1000.0f * velN;
            std::vector<float> t;
            for (int s = 0; s <= velN; s++) t.push_back(float(s) / velN);
            static const char* const keys[2][3] = {{"velGraph0X", "velGraph0Y", "velGraph0Z"}, {"velGraph1X", "velGraph1Y", "velGraph1Z"}};
            for (int g = 0; g < 2; g++)
                for (int ax = 0; ax < 3; ax++) {
                    std::vector<std::vector<float>> c0, c1;
                    bool any = false;
                    for (int s = 0; s <= velN; s++) {
                        const float b = vel[24 * s + 12 * g + ax] * k, a = vel[24 * s + 12 * g + 3 + ax] * k;
                        c0.push_back({b});
                        c1.push_back({b + a});
                        any |= b != 0 || a != 0;
                    }
                    if (any) out += graphText(keys[g][ax], t, c0, rv[g] ? &c1 : nullptr);
                }
        }
        if (vis) {
            std::vector<float> t;
            for (int s = 0; s <= visN; s++) t.push_back(float(s) / visN);
            std::vector<std::vector<float>> col0, col1, al0, al1, rot0, rot1, sz0, sz0a, sz1, sz1a, sc0, sc1;
            const float rk = 1000.0f * visN * kRadToDeg;
            for (int s = 0; s <= visN; s++) {
                const uint8_t* st = vis + 48 * s;
                col0.push_back({st[2] / 255.0f, st[1] / 255.0f, st[0] / 255.0f});
                col1.push_back({st[26] / 255.0f, st[25] / 255.0f, st[24] / 255.0f});
                al0.push_back({st[3] / 255.0f});
                al1.push_back({st[27] / 255.0f});
                const float r0 = get<float>(st, 4) * rk, r1 = get<float>(st, 28) * rk;
                rot0.push_back({r0});
                rot1.push_back({r0 + r1});
                sz0.push_back({get<float>(st, 12) * 2}), sz0a.push_back({(get<float>(st, 12) + get<float>(st, 36)) * 2});
                sz1.push_back({get<float>(st, 16) * 2}), sz1a.push_back({(get<float>(st, 16) + get<float>(st, 40)) * 2});
                sc0.push_back({get<float>(st, 20)}), sc1.push_back({get<float>(st, 20) + get<float>(st, 44)});
            }
            out += graphText("colorGraph", t, col0, rc ? &col1 : nullptr);
            out += graphText("alphaGraph", t, al0, ra ? &al1 : nullptr);
            out += graphText("rotGraph", t, rot0, rr ? &rot1 : nullptr);
            out += graphText("sizeGraph0", t, sz0, rs0 ? &sz0a : nullptr);
            if (flags & 0x10000000u) out += graphText("sizeGraph1", t, sz1, rs1 ? &sz1a : nullptr);
            out += graphText("scaleGraph", t, sc0, rsc ? &sc1 : nullptr);
        }
        // collision, references, emission, sorting, lighting
        const float* cb = reinterpret_cast<const float*>(d + 208);
        if (cb[0] || cb[1] || cb[2]) out += "\tcollOffset " + num(cb[0]) + " " + num(cb[1]) + " " + num(cb[2]) + ";\n";
        if (cb[3]) out += "\tcollRadius " + num(cb[3]) + ";\n";
        auto ref = [&](size_t off, const char* key) {
            const char* r = strAt(d, off);
            if (r && *r) {
                out += std::string("\t") + key + " \"" + bareName(r) + "\";\n";
                deps.insert(bareName(r));
            }
        };
        ref(232, "fxOnImpact");
        ref(240, "fxOnDeath");
        ref(248, "emission");
        range(d, 256, "emitDist");
        range(d, 264, "emitDistVariance");
        out += "\tsortOrder " + std::to_string(d[280]) + ";\n";
        if (d[281]) out += "\tlightingFrac " + num(d[281] / 255.0f) + ";\n";
        if (type == 3)
            if (const uint8_t* tr = reinterpret_cast<const uint8_t*>(rd64(d, 272))) {
                out += "\ttrailScrollTime " + std::to_string(get<int32_t>(tr, 0)) + ";\n\ttrailRepeatDist " + std::to_string(get<int32_t>(tr, 4)) + ";\n";
                if (get<float>(tr, 8) > 0) out += "\ttrailSplitDist " + num(1.0f / get<float>(tr, 8)) + ";\n";
                if (get<float>(tr, 16) > 0) out += "\ttrailRepeatTime " + num(1.0f / get<float>(tr, 16)) + ";\n";
                const int nv = get<int32_t>(tr, 20), ni = get<int32_t>(tr, 32);
                const auto* v = reinterpret_cast<const float*>(rd64(tr, 24));
                const auto* ix = reinterpret_cast<const uint16_t*>(rd64(tr, 40));
                if (v && ix) {
                    out += "\ttrailDef\n\t{\n";
                    for (int k = 0; k < nv; k++) out += "\t\t" + num(v[5 * k]) + " " + num(v[5 * k + 1]) + " " + num(v[5 * k + 4]) + "\n";
                    out += "\t} {\n";
                    for (int k = 0; k < ni; k++) out += "\t\t" + std::to_string(ix[k]) + "\n";
                    out += "\t};\n";
                }
            }
        // the visual list
        std::vector<std::string> names;
        auto visualName = [&](const uint8_t* field) {
            const uint64_t p = rd64(field, 0);
            if (!p) return std::string();
            if (type == 10 || type == 12) return bareName(reinterpret_cast<const char*>(p));  // sound / runner names
            return bareName(strAt(reinterpret_cast<const void*>(p), 0));                     // model / material
        };
        const int vc = d[177];
        if (type == 11) {
            if (const uint8_t* m = reinterpret_cast<const uint8_t*>(rd64(d, 200)))
                for (int k = 0; k < vc; k++) names.push_back(visualName(m + 16 * k));
        } else if (vc > 1) {
            if (const uint8_t* a = reinterpret_cast<const uint8_t*>(rd64(d, 200)))
                for (int k = 0; k < vc; k++) names.push_back(visualName(a + 8 * k));
        } else if (type != 8 && type != 9) {
            names.push_back(visualName(d + 200));
        }
        out += std::string("\t") + (type < 13 ? kFxTypes[type] : "billboardSprite");
        if (type == 8 || type == 9) {
            out += ";\n";
        } else {
            out += "\n\t{\n";
            for (const std::string& nm : names) {
                if (nm.empty()) continue;
                out += "\t\t\"" + nm + "\"\n";
                if (hasMaterial) materials.insert(nm);
                if (type == 12) deps.insert(nm);
            }
            out += "\t};\n";
        }
        out += "}\n";
    }
    return out;
}

// ---- sounds ----
std::string soundFile(const void* list, std::map<std::string, std::vector<uint8_t>>& waves) {
    sound::AliasList out;
    out.name = bareName(strAt(list, 0));
    const uint8_t* head = reinterpret_cast<const uint8_t*>(rd64(list, 8));
    const uint32_t n = get<uint32_t>(list, 16);
    for (uint32_t i = 0; head && i < n; i++) {
        const uint8_t* a = head + 136 * i;
        sound::Alias al;
        auto str = [&](size_t off) { const char* p = strAt(a, off); return p ? std::string(p) : std::string(); };
        al.name = str(0), al.subtitle = str(8), al.secondary = str(16), al.chain = str(24), al.mixerGroup = str(32);
        if (const uint8_t* sf = reinterpret_cast<const uint8_t*>(rd64(a, 40))) {
            al.fileExists = sf[1] != 0;
            if (sf[0] == 1) {
                al.fileType = 1;
                if (const uint8_t* ls = reinterpret_cast<const uint8_t*>(rd64(sf, 8))) {
                    al.loaded = bareName(strAt(ls, 0));
                    std::memcpy(al.mssExtra.data(), ls + 24, 8);
                    if (!waves.count(al.loaded)) {
                        sound::Wave w;
                        std::memcpy(w.format, ls + 8, 16);
                        const uint32_t size = get<uint32_t>(ls, 32);
                        const uint8_t* data = reinterpret_cast<const uint8_t*>(rd64(ls, 56));
                        if (data && strAt(ls, 0)[0] != ',') w.data.assign(data, data + size);
                        waves[al.loaded] = w.data.empty() ? std::vector<uint8_t>() : sound::toWav(w);
                    }
                }
            } else {
                al.fileType = 2;
                const char* dir = strAt(sf, 8);
                const char* nm = strAt(sf, 16);
                al.streamDir = dir ? dir : "";
                al.streamName = nm ? nm : "";
            }
        }
        al.sequence = get<int32_t>(a, 48);
        al.volMin = get<float>(a, 52), al.volMax = get<float>(a, 56);
        al.pitchMin = get<float>(a, 60), al.pitchMax = get<float>(a, 64);
        al.distMin = get<float>(a, 68), al.distMax = get<float>(a, 72);
        al.velocityMin = get<float>(a, 76);
        al.flags = get<int32_t>(a, 80);
        al.slavePercentage = get<float>(a, 84), al.probability = get<float>(a, 88);
        al.lfePercentage = get<float>(a, 92), al.centerPercentage = get<float>(a, 96);
        al.startDelay = get<int32_t>(a, 100);
        if (const void* c = reinterpret_cast<const void*>(rd64(a, 104))) al.curve = bareName(strAt(c, 0));
        al.envelopMin = get<float>(a, 112), al.envelopMax = get<float>(a, 116), al.envelopPercentage = get<float>(a, 120);
        if (const uint8_t* sm = reinterpret_cast<const uint8_t*>(rd64(a, 128))) {
            al.hasSpeakerMap = true;
            al.speakerMap.isDefault = sm[0] != 0;
            const char* nm = strAt(sm, 8);
            al.speakerMap.name = nm ? nm : "";
            for (int m = 0; m < 4; m++) {
                const uint8_t* cm = sm + 16 + 16 * m;
                if (const uint8_t* sp = reinterpret_cast<const uint8_t*>(rd64(cm, 8))) al.speakerMap.maps[m].assign(sp, sp + 8 * cm[0]);
            }
        }
        out.aliases.push_back(std::move(al));
    }
    return sound::format(out);
}

// ---- streamed images ----
struct GameImages::Zip {
    mz_zip_archive archive{};
    ~Zip() { mz_zip_reader_end(&archive); }
};

GameImages::GameImages(const std::string& gameDir) {
    std::vector<fs::path> files;
    std::error_code ec;
    for (const auto& e : fs::directory_iterator(fs::path(gameDir) / "main", ec))
        if (lower(e.path().extension().string()) == ".iwd") files.push_back(e.path());
    std::sort(files.begin(), files.end());
    for (const fs::path& p : files) {
        auto zip = std::make_unique<Zip>();
        if (!mz_zip_reader_init_file(&zip->archive, p.string().c_str(), 0)) continue;
        const mz_uint n = mz_zip_reader_get_num_files(&zip->archive);
        for (mz_uint i = 0; i < n; i++) {
            char name[260];
            mz_zip_reader_get_filename(&zip->archive, i, name, sizeof name);
            const std::string ln = lower(name);
            if (ln.size() > 11 && ln.rfind("images/", 0) == 0 && ln.compare(ln.size() - 4, 4, ".iwi") == 0)
                index_[ln.substr(7, ln.size() - 11)] = {zips_.size(), i};
        }
        zips_.push_back(std::move(zip));
    }
}
GameImages::~GameImages() = default;

bool GameImages::load(const std::string& image, IwiImage& out) {
    auto it = index_.find(lower(image));
    if (it == index_.end()) return false;
    size_t size = 0;
    void* data = mz_zip_reader_extract_to_heap(&zips_[it->second.first]->archive, it->second.second, &size, 0);
    if (!data) return false;
    std::string err;
    const bool ok = parseIwi(static_cast<uint8_t*>(data), size, 1 << 16, out, err);  // full size
    mz_free(data);
    return ok;
}

std::map<std::string, std::string> loadMaterialCache(const std::string& cacheDir) {
    std::map<std::string, std::string> out;
    std::ifstream f(fs::path(cacheDir) / "materials.cache");
    std::string line;
    while (std::getline(f, line)) {
        if (line.size() < 3 || line[0] != 'M' || line[1] != '\t') continue;
        const size_t tab = line.find('\t', 2);
        if (tab == std::string::npos) continue;
        std::string image = line.substr(tab + 1);
        while (!image.empty() && (image.back() == '\r' || image.back() == '\n')) image.pop_back();
        if (!image.empty()) out[lower(line.substr(2, tab - 2))] = image;
    }
    return out;
}

namespace {
// Colour maps (image -> the zone its model came from) -> images/<image>.png.
void writeTextures(const std::map<std::string, const Zone*>& textures, const fs::path& root, const Options& o, Report& r) {
    for (const auto& [t, tz] : textures) {
        const std::string rel = std::string(zsrc::kImages) + "/" + t + ".png";
        const fs::path p = root / rel;
        std::error_code ec;
        if (!o.overwrite && fs::exists(p, ec)) {
            r.kept.push_back(rel);
            continue;
        }
        const void* img = tz->find(kImage, t);
        imageio::Rgba rgba;
        std::string err;
        bool ok = false;
        if (img) {
            ok = imageToRgba(*tz, img, o, rgba, err);
        } else if (o.streamedImage) {
            IwiImage iwi;
            ok = o.streamedImage(t, iwi) && iwiToRgba(iwi, rgba, err);
            if (!ok && err.empty()) err = t + ": not in this zone or the game's IWDs";
        } else {
            err = t + ": not in this zone (streamed images need the game folder)";
        }
        if (!ok) {
            r.warnings.push_back("texture " + err);
            continue;
        }
        fs::create_directories(p.parent_path(), ec);
        if (imageio::savePng(p.string(), rgba, err)) r.written.push_back(rel);
        else r.warnings.push_back("texture " + t + ": " + err);
    }
}
}  // namespace

// An asset by name: z, then o.more; *where = o.alwaysLoaded (and nullptr back) when the
// always-loaded zone has it.
const void* findAnyIn(const Zone& z, const Options& o, uint32_t type, const std::string& name, const Zone** where) {
    if (o.alwaysLoaded && o.alwaysLoaded->find(type, name)) {
        *where = o.alwaysLoaded;
        return nullptr;
    }
    *where = nullptr;
    std::vector<const Zone*> v{&z};
    v.insert(v.end(), o.more.begin(), o.more.end());
    for (const Zone* zz : v)
        if (const void* h = zz->find(type, name)) {
            *where = zz;
            return h;
        }
    return nullptr;
}

void exportEffects(const Zone& z, const std::vector<std::string>& names, const Options& o, Report& r) {
    {
        std::set<std::string> todo(names.begin(), names.end()), done, mats;
        size_t provided = 0;
        while (!todo.empty()) {
            const std::string fxn = *todo.begin();
            todo.erase(todo.begin());
            if (fxn.empty() || !done.insert(fxn).second) continue;
            const Zone* fz = nullptr;
            const void* fx = findAnyIn(z, o, kFx, fxn, &fz);
            if (!fx) {
                if (fz) provided++;
                else r.warnings.push_back("effect " + fxn + " isn't in the searched zones (left as a name)");
                continue;
            }
            std::set<std::string> deps, em;
            const std::string text = effectFile(fx, deps, em);
            writeText(fs::path(o.zoneSourceDir) / zsrc::kEffects / (fxn + ".efx"), text, o, std::string(zsrc::kEffects) + "/" + fxn + ".efx", r);
            for (const std::string& dn : deps)
                if (!done.count(dn)) todo.insert(dn);
            for (const std::string& m : em) mats.insert(m);
        }
        if (provided) r.warnings.push_back(std::to_string(provided) + " effect(s) the game always has (left as names)");
        // Sprite materials only these zones have: their colour image as images/<material>.png and
        // the atlas in fx/materials/<material>.txt (the effect compiler reads both).
        for (const std::string& mn : mats) {
            const Zone* mz = nullptr;
            const void* mat = findAnyIn(z, o, kMaterial, mn, &mz);
            if (!mat) continue;  // the game has it (or nobody does): by name
            const iw4::Material* m = static_cast<const iw4::Material*>(mat);
            const void* img = nullptr;
            colorImage(*mz, m, o, &img);
            if (!img) continue;
            imageio::Rgba rgba;
            std::string err;
            if (!imageToRgba(*mz, img, o, rgba, err)) {
                r.warnings.push_back("effect material " + mn + ": " + err);
                continue;
            }
            const std::string rel = std::string(zsrc::kImages) + "/" + mn + ".png";
            std::error_code ec;
            if (o.overwrite || !fs::exists(fs::path(o.zoneSourceDir) / rel, ec)) {
                fs::create_directories((fs::path(o.zoneSourceDir) / rel).parent_path(), ec);
                if (imageio::savePng((fs::path(o.zoneSourceDir) / rel).string(), rgba, err)) r.written.push_back(rel);
            }
            const std::string blend = lower(mn).find("add") != std::string::npos || lower(mn).find("glow") != std::string::npos ||
                                              lower(mn).find("flash") != std::string::npos ? "add" : "blend";
            writeText(fs::path(o.zoneSourceDir) / zsrc::kEffects / "materials" / (mn + ".txt"),
                      "blend " + blend + "\natlas " + std::to_string(std::max<int>(1, m->info.textureAtlasRowCount)) + " " +
                          std::to_string(std::max<int>(1, m->info.textureAtlasColumnCount)) + "\n",
                      o, std::string(zsrc::kEffects) + "/materials/" + mn + ".txt", r);
        }
    }
}

std::string tracerFile(const void* tracer) {
    const iw4::TracerDef* t = static_cast<const iw4::TracerDef*>(tracer);
    auto f = [](float x) {
        char b[32];
        std::snprintf(b, sizeof b, "%g", x);
        return std::string(b);
    };
    std::string o = "TRACER";
    auto kv = [&](const std::string& k, const std::string& v) { o += "\\" + k + "\\" + v; };
    kv("material", t->material && t->material->info.name ? bareName(t->material->info.name) : "");
    kv("drawInterval", std::to_string(t->drawInterval));
    kv("speed", f(t->speed));
    kv("beamLength", f(t->beamLength));
    kv("beamWidth", f(t->beamWidth));
    kv("screwRadius", f(t->screwRadius));
    kv("screwDist", f(t->screwDist));
    static const char rgba[] = "RGBA";
    for (int c = 0; c < 5; c++)
        for (int k = 0; k < 4; k++) kv(std::string("color") + rgba[k] + std::to_string(c), f(t->colors[c][k]));
    return o;
}

bool exportTracer(const Zone& z, const std::string& name, const Options& o, Report& r, std::string& error) {
    const Zone* where = nullptr;
    const void* t = findAnyIn(z, o, kTracer, name, &where);
    if (!t) {
        if (where) return true;  // the game always has it: by name
        error = "tracer " + name + " isn't in the searched zones (left as a name)";
        return false;
    }
    const std::string rel = std::string(zsrc::kTracers) + "/" + lower(name);
    writeText(fs::path(o.zoneSourceDir) / rel, tracerFile(t), o, rel, r);
    return true;
}

namespace {
// A sound alias list -> sounds/<alias>.sound + the .wav files it loads.
void writeSoundAlias(const Zone& sz, const void* list, const std::string& al, const Options& o, Report& r) {
    const fs::path root(o.zoneSourceDir);
    std::map<std::string, std::vector<uint8_t>> waves;
    const std::string text = soundFile(list, waves);
    writeText(root / zsrc::kSounds / (al + ".sound"), text, o, std::string(zsrc::kSounds) + "/" + al + ".sound", r);
    for (const auto& [wn, bytes] : waves) {
        const std::string rel = std::string(zsrc::kSounds) + "/" + wn;
        if (bytes.empty()) {
            r.warnings.push_back("sound " + al + ": loaded sound " + wn + " has no data in " + fs::path(sz.path).filename().string());
            continue;
        }
        writeText(root / rel, std::string(bytes.begin(), bytes.end()), o, rel, r);
    }
}
}  // namespace

// ---- a whole weapon ----
bool exportWeapon(const Zone& z, const std::string& weapon, const Options& o, Report& r, std::string& error) {
    namespace off = weapondef::off;
    // An asset by name: the weapon's zone, then o.more; "provided" when the always-loaded zone has it.
    auto findAny = [&](uint32_t type, const std::string& name, const Zone** where) -> const void* {
        if (o.alwaysLoaded && o.alwaysLoaded->find(type, name)) {
            *where = o.alwaysLoaded;
            return nullptr;
        }
        *where = nullptr;
        for (const Zone* zz : [&] { std::vector<const Zone*> v{&z}; v.insert(v.end(), o.more.begin(), o.more.end()); return v; }())
            if (const void* h = zz->find(type, name)) {
                *where = zz;
                return h;
            }
        return nullptr;
    };
    const void* c = z.find(kWeapon, weapon);
    if (!c) {
        error = "weapon " + weapon + " isn't in " + fs::path(z.path).filename().string();
        return false;
    }
    const uint8_t* d = reinterpret_cast<const uint8_t*>(rd64(c, off::cWeapDef));
    const fs::path root(o.zoneSourceDir);
    const std::string wname = lower(bareName(strAt(c, 0)));
    writeText(root / zsrc::kWeapons / wname, weaponFile(z, c), o, std::string(zsrc::kWeapons) + "/" + wname, r);
    // AI accuracy graphs: the knots baked into the weapon -> zone_source/accuracy/<aivsai|aivsplayer>/<name>
    if (d)
        for (int g = 0; g < 2; g++) {
            const char* gname = strAt(d, weapondef::kAccuracyNameOffsets[g]);
            uint16_t n = 0;
            std::memcpy(&n, static_cast<const uint8_t*>(c) + off::cKnotCount + 2 * g, 2);
            const float* k = reinterpret_cast<const float*>(rd64(c, static_cast<uint16_t>(off::cKnots0 + 8 * g)));
            if (!gname || !*gname || !n || !k) continue;
            std::string file = lower(gname);
            if (fs::path(file).extension().empty()) file += ".accu";
            const std::string rel = std::string(zsrc::kAccuracy) + "/" + weapondef::kAccuracyDirs[g] + "/" + file;
            writeText(root / rel, weapondef::formatAccuracyGraph(k, n), o, rel, r);
        }

    // Models: every XModel field (gun/world models, hands, knife, projectile...).
    std::vector<const void*> models;
    auto addModel = [&](uint64_t p) {
        if (!p) return;
        const void* m = reinterpret_cast<const void*>(p);
        if (std::find(models.begin(), models.end(), m) == models.end()) models.push_back(m);
    };
    if (d) {
        for (size_t arr : {static_cast<size_t>(off::dGunModels), static_cast<size_t>(off::dWorldModels)})
            if (const uint64_t a = rd64(d, arr))
                for (int i = 0; i < weapondef::kModelCount; i++) addModel(rd64(reinterpret_cast<const void*>(a), 8 * i));
        for (const weapondef::Field& f : weapondef::fields())
            if (f.kind == weapondef::Kind::Model) addModel(rd64(f.complete ? c : static_cast<const void*>(d), f.offset));
    }
    // Anims, against the hands + first gun model's skeletons.
    std::vector<const void*> skel;
    if (d) {
        // SP weapons have no hand model (the level sets the player's view hands): use the zone's
        // view hands and export them too. Without them the anims' arm bones have no skeleton and
        // come out as parent-relative values the compiler can't place (broken arms in game).
        uint64_t hands = rd64(d, off::dHandModel);
        if (hands && strAt(reinterpret_cast<const void*>(hands), 0)[0] == ',')  // by name: the zone's own copy
            if (const void* own = z.find(kXModel, lower(bareName(strAt(reinterpret_cast<const void*>(hands), 0)))))
                hands = reinterpret_cast<uint64_t>(own);
        if (!hands || strAt(reinterpret_cast<const void*>(hands), 0)[0] == ',') {
            // A view-hands rig is any model with the arm bones, whatever it's called
            // (viewhands_player_*, viewhands_*, viewmodel_base_viewhands...); viewhands_player first.
            auto isHands = [&](const void* mp) {
                const iw4::XModel& m = *static_cast<const iw4::XModel*>(mp);
                bool shoulder = false, torso = false;
                for (int i = 0; m.boneNames && i < m.numBones; i++) {
                    const std::string bn = lower(scriptString(z, m.boneNames[i]));
                    shoulder |= bn == "j_shoulder_le";
                    torso |= bn == "tag_torso";
                }
                return shoulder && torso;
            };
            std::vector<std::string> names = z.names(kXModel);
            auto rank = [](const std::string& n) {
                return n.rfind("viewhands_player", 0) == 0 ? 0 : n.find("viewhands") != std::string::npos ? 1 : 2;
            };
            std::stable_sort(names.begin(), names.end(), [&](const std::string& a, const std::string& b) { return rank(a) < rank(b); });
            for (const std::string& n : names) {
                const void* mp = z.find(kXModel, n);
                if (!mp || strAt(mp, 0)[0] == ',' || !isHands(mp)) continue;
                hands = reinterpret_cast<uint64_t>(mp);
                r.warnings.push_back("no hand model in the weapon: using the zone's " + n + " for its anims (exported too)");
                break;
            }
            if (!hands || strAt(reinterpret_cast<const void*>(hands), 0)[0] == ',')
                r.warnings.push_back("no view-hands model in this zone: the anims' arm bones have no skeleton (arms will be wrong)");
        }
        if (hands) skel.push_back(reinterpret_cast<const void*>(hands)), addModel(hands);
        if (const uint64_t guns = rd64(d, off::dGunModels))
            if (const uint64_t g0 = rd64(reinterpret_cast<const void*>(guns), 0)) {
                const void* gm = reinterpret_cast<const void*>(g0);
                if (strAt(gm, 0)[0] == ',')  // a by-name reference: the zone's own copy, if it has one
                    if (const void* own = z.find(kXModel, lower(bareName(strAt(gm, 0))))) gm = own;
                skel.push_back(gm);
            }
    }
    std::map<std::string, const Zone*> textures;  // image -> the zone its model came from
    for (const void* m0 : models) {
        const void* m = m0;
        const Zone* mz = &z;
        const char* n = strAt(m, 0);
        const std::string mn = bareName(n);
        if (n && n[0] == ',') {  // only named here: find it in the other zones
            m = findAny(kXModel, mn, &mz);
            if (!m) {
                if (mz) r.warnings.push_back("model " + mn + ": the game always has it (" + fs::path(mz->path).filename().string() + "), left as a name");
                else r.warnings.push_back("model " + mn + " isn't in the searched zones (left as a name)");
                continue;
            }
        }
        xmodelexport::Model em;
        std::vector<std::string> tex;
        if (!modelToExport(*mz, m, em, tex, o, r.warnings)) continue;
        for (const std::string& t : tex) textures.emplace(t, mz);
        writeText(root / zsrc::kModels / (mn + ".xmodel_export"), xmodelexport::format(em, {"exported by iw4-radiant from " + fs::path(z.path).filename().string()}),
                  o, std::string(zsrc::kModels) + "/" + mn + ".xmodel_export", r);
    }
    if (const uint64_t anims = rd64(c, off::cXAnims)) {
        std::set<std::string> done;
        for (int i = 0; i < weapondef::kAnimCount; i++) {
            const std::string an = lower(bareName(strAt(reinterpret_cast<const void*>(anims), 8 * i)));
            if (an.empty() || !done.insert(an).second) continue;
            const Zone* az = nullptr;
            const void* ap = findAny(kXAnim, an, &az);
            if (!ap) {
                if (az) r.warnings.push_back("anim " + an + ": the game always has it (" + fs::path(az->path).filename().string() + "), left as a name");
                else r.warnings.push_back("anim " + an + " isn't in the searched zones (left as a name)");
                continue;
            }
            xanimexport::Anim ea;
            if (!animToExport(*az, ap, skel, ea, r.warnings)) continue;
            std::string skelLine = "skeleton:";
            for (const void* sm : skel) skelLine += " " + lower(bareName(strAt(sm, 0)));
            std::vector<std::string> header{"exported by iw4-radiant from " + fs::path(z.path).filename().string(), skelLine,
                                            animbuild::kGunModelSpaceMarker};
            if (static_cast<const iw4::XAnimParts*>(ap)->flags & 1) header.push_back(animbuild::kLoopingMarker);
            writeText(root / zsrc::kAnims / (an + ".xanim_export"), xanimexport::format(ea, header), o,
                      std::string(zsrc::kAnims) + "/" + an + ".xanim_export", r);
        }
    }
    writeTextures(textures, root, o, r);
    // Effects (+ the ones they run), and their sprite materials, when only these zones have them.
    {
        std::set<std::string> todo;
        for (const weapondef::Field& f : weapondef::fields())
            if (f.kind == weapondef::Kind::Fx)
                if (const void* p = reinterpret_cast<const void*>(rd64(f.complete ? c : static_cast<const void*>(d), f.offset)))
                    todo.insert(bareName(strAt(p, 0)));
        exportEffects(z, std::vector<std::string>(todo.begin(), todo.end()), o, r);
    }
    // Tracer
    if (d)
        if (const void* t = reinterpret_cast<const void*>(rd64(d, off::dTracer))) {
            std::string err;
            const std::string tn = bareName(strAt(t, 0));
            if (!tn.empty() && !exportTracer(z, tn, o, r, err) && !err.empty()) r.warnings.push_back(err);
        }
    // Sounds: every alias the weapon names that the always-loaded zone doesn't have.
    {
        weapondef::Weapon wd;
        std::vector<std::string> pw;
        std::string perr;
        std::set<std::string> aliases;
        if (weapondef::parse(weaponFile(z, c), wname, wd, pw, perr)) {
            for (const auto& [off, nm] : wd.defSounds) aliases.insert(nm);
            for (const auto& [k, v] : wd.noteSounds) aliases.insert(v);
            if (!wd.bounceSound.empty())
                for (int sfc = 0; sfc < weapondef::kSurfaceTypes; sfc++) aliases.insert(wd.bounceSound + "_" + weapondef::kSurfaceNames[sfc]);
        }
        size_t provided = 0, missing = 0;
        for (const std::string& al : aliases) {
            if (al.empty()) continue;
            const Zone* sz = nullptr;
            const void* list = findAny(kSound, al, &sz);
            if (!list) {
                (sz ? provided : missing)++;
                continue;
            }
            writeSoundAlias(*sz, list, al, o, r);
        }
        if (provided) r.warnings.push_back(std::to_string(provided) + " sound alias(es) the game always has (left as names)");
        if (missing) r.warnings.push_back(std::to_string(missing) + " sound alias(es) aren't in the searched zones (silent unless the level has them)");
    }
    return true;
}

bool exportModel(const Zone& z, const std::string& model, const Options& o, Report& r, std::string& error) {
    const Zone* mz = &z;
    const void* m = z.find(kXModel, model);
    for (size_t i = 0; !m && i < o.more.size(); i++)
        if ((m = o.more[i]->find(kXModel, model))) mz = o.more[i];
    if (!m) {
        error = "model " + model + " isn't in " + fs::path(z.path).filename().string();
        return false;
    }
    xmodelexport::Model em;
    std::vector<std::string> tex;
    if (!modelToExport(*mz, m, em, tex, o, r.warnings)) {
        error = "model " + model + " has no surfaces in this zone";
        return false;
    }
    const fs::path root(o.zoneSourceDir);
    const std::string mn = lower(model);
    writeText(root / zsrc::kModels / (mn + ".xmodel_export"), xmodelexport::format(em, {"exported by iw4-radiant from " + fs::path(mz->path).filename().string()}),
              o, std::string(zsrc::kModels) + "/" + mn + ".xmodel_export", r);
    std::map<std::string, const Zone*> textures;
    for (const std::string& t : tex) textures.emplace(t, mz);
    writeTextures(textures, root, o, r);
    return true;
}

// ---- single assets of any type ----
namespace {
// Characters Windows file names can't hold (image names such as "*lightmap0").
std::string fileSafe(std::string n) {
    for (char& c : n)
        if (std::strchr("*?:<>|\"", c)) c = '_';
    return n;
}
}  // namespace

bool exportAnim(const Zone& z, const std::string& name, const Options& o, Report& r, std::string& error) {
    const void* ap = z.find(kXAnim, name);
    if (!ap) {
        error = "anim " + name + " isn't in " + fs::path(z.path).filename().string();
        return false;
    }
    // The skeleton: the zone's models that hold the anim's parts, greedily (best cover first, e.g.
    // view hands then the gun), as a weapon export pairs them.
    const iw4::XAnimParts& a = *static_cast<const iw4::XAnimParts*>(ap);
    std::set<std::string> uncovered;
    for (int p = 0; p < a.boneCount[9]; p++)
        if (a.names) uncovered.insert(lower(scriptString(z, a.names[p])));
    struct Cand {
        const void* model;
        std::set<std::string> bones;
    };
    std::vector<Cand> cands;
    for (const zone::LoadedAsset& la : z.sim.assets) {
        if (la.type != kXModel || la.reference) continue;
        const iw4::XModel& m = *static_cast<const iw4::XModel*>(la.header);
        Cand c{la.header, {}};
        for (int i = 0; m.boneNames && i < m.numBones; i++) c.bones.insert(lower(scriptString(z, m.boneNames[i])));
        cands.push_back(std::move(c));
    }
    std::vector<const void*> skel;
    while (skel.size() < 3 && !uncovered.empty()) {
        const Cand* best = nullptr;
        size_t bestGain = 0;
        for (const Cand& c : cands) {
            size_t gain = 0;
            for (const std::string& b : uncovered) gain += c.bones.count(b);
            if (gain > bestGain) bestGain = gain, best = &c;
        }
        if (!best) break;
        skel.push_back(best->model);
        for (const std::string& b : best->bones) uncovered.erase(b);
    }
    if (skel.empty()) r.warnings.push_back("anim " + name + ": no model in this zone has its bones (parts exported as roots)");
    xanimexport::Anim ea;
    if (!animToExport(z, ap, skel, ea, r.warnings)) {
        error = "anim " + name + " couldn't be decoded";
        return false;
    }
    std::vector<std::string> header{"exported by iw4-radiant from " + fs::path(z.path).filename().string(), animbuild::kGunModelSpaceMarker};
    if (static_cast<const iw4::XAnimParts*>(ap)->flags & 1) header.push_back(animbuild::kLoopingMarker);  // stock looping flag
    if (!skel.empty()) {
        std::string line = "skeleton:";
        for (const void* sm : skel) line += " " + lower(bareName(strAt(sm, 0)));
        header.push_back(line);
    }
    const std::string an = lower(name);
    writeText(fs::path(o.zoneSourceDir) / zsrc::kAnims / (an + ".xanim_export"), xanimexport::format(ea, header), o,
              std::string(zsrc::kAnims) + "/" + an + ".xanim_export", r);
    return true;
}

bool exportImage(const Zone& z, const std::string& name, const Options& o, Report& r, std::string& error) {
    const void* img = z.find(kImage, name);
    if (!img) {
        error = "image " + name + " isn't in " + fs::path(z.path).filename().string();
        return false;
    }
    imageio::Rgba rgba;
    if (!imageToRgba(z, img, o, rgba, error)) {
        error = "image " + name + ": " + error;
        return false;
    }
    const std::string rel = std::string(zsrc::kImages) + "/" + fileSafe(lower(name)) + ".png";
    const fs::path p = fs::path(o.zoneSourceDir) / rel;
    std::error_code ec;
    if (!o.overwrite && fs::exists(p, ec)) {
        r.kept.push_back(rel);
        return true;
    }
    fs::create_directories(p.parent_path(), ec);
    if (!imageio::savePng(p.string(), rgba, error)) return false;
    r.written.push_back(rel);
    return true;
}

bool exportSound(const Zone& z, const std::string& alias, const Options& o, Report& r, std::string& error) {
    const void* list = z.find(kSound, alias);
    if (!list) {
        error = "sound " + alias + " isn't in " + fs::path(z.path).filename().string();
        return false;
    }
    writeSoundAlias(z, list, lower(alias), o, r);
    return true;
}

bool exportRawFile(const Zone& z, const std::string& name, const Options& o, Report& r, std::string& error) {
    const iw4::RawFile* f = static_cast<const iw4::RawFile*>(z.find(36, name));
    if (!f || !f->buffer) {
        error = "rawfile " + name + " isn't in " + fs::path(z.path).filename().string();
        return false;
    }
    std::string data;
    if (f->compressedLen > 0) {
        data.resize(static_cast<size_t>(std::max(0, f->len)));
        mz_ulong n = static_cast<mz_ulong>(data.size());
        if (mz_uncompress(reinterpret_cast<unsigned char*>(data.data()), &n, reinterpret_cast<const unsigned char*>(f->buffer),
                          static_cast<mz_ulong>(f->compressedLen)) != MZ_OK) {
            error = "rawfile " + name + ": decompression failed";
            return false;
        }
        data.resize(n);
    } else {
        data.assign(f->buffer, f->buffer + std::max(0, f->len));
    }
    std::string relName = lower(name);
    for (char& c : relName)
        if (c == '\\') c = '/';
    while (!relName.empty() && (relName[0] == '/' || relName[0] == '.')) relName.erase(0, 1);
    if (relName.empty() || relName.find("..") != std::string::npos || relName.find(':') != std::string::npos) {
        error = "rawfile " + name + ": unsafe path";
        return false;
    }
    const std::string rel = std::string(zsrc::kScripts) + "/" + relName;
    const std::string ext = fs::path(relName).extension().string();
    if (ext != ".gsc" && ext != ".csv")
        r.warnings.push_back(rel + ": only .gsc / .csv files under scripts/ are compiled into maps (kept as a reference)");
    return writeText(fs::path(o.zoneSourceDir) / rel, data, o, rel, r);
}

const char* typeName(uint32_t type) { return zone::assetTypeName(type); }

bool canExport(uint32_t type) {
    switch (type) {
    case kWeapon: case kXModel: case kXAnim: case kImage: case kSound: case kFx: case kTracer: case IW4_MENULIST: case 36:
        return true;
    default:
        return false;
    }
}

const char* exportTarget(uint32_t type) {
    switch (type) {
    case kWeapon: return "weapons/ (+ its models, anims, textures, effects, sounds)";
    case kXModel: return "xmodels/*.xmodel_export (+ its textures in images/)";
    case kXAnim: return "xanims/*.xanim_export";
    case kImage: return "images/*.png";
    case kSound: return "sounds/<alias>.sound + its .wav files";
    case kFx: return "fx/*.efx (+ the effects it runs and its sprite images)";
    case kTracer: return "tracers/<name>";
    case IW4_MENULIST: return "ui/**.menu (menu source)";
    case 36: return "scripts/<path> (rawfile)";
    default: return "";
    }
}

std::vector<AssetRef> listAssets(const Zone& z) {
    std::set<std::pair<uint32_t, std::string>> seen;
    for (const zone::LoadedAsset& a : z.sim.assets)
        if (!a.reference)
            if (const char* n = assetNameOf(a.type, a.header); n && *n) seen.insert({a.type, n});
    std::vector<AssetRef> out;
    for (const auto& [t, n] : seen) out.push_back({t, n});
    return out;
}

bool exportAsset(const Zone& z, uint32_t type, const std::string& name, const Options& o, Report& r, std::string& error) {
    switch (type) {
    case kWeapon: return exportWeapon(z, name, o, r, error);
    case kXModel: return exportModel(z, name, o, r, error);
    case kXAnim: return exportAnim(z, name, o, r, error);
    case kImage: return exportImage(z, name, o, r, error);
    case kSound: return exportSound(z, name, o, r, error);
    case 36: return exportRawFile(z, name, o, r, error);
    case IW4_MENULIST: return exportMenuList(z, name, o, r, error);
    case kFx:
    case kTracer: {
        if (!z.find(type, name)) {
            error = std::string(typeName(type)) + " " + name + " isn't in " + fs::path(z.path).filename().string();
            return false;
        }
        // Picked by hand: exported even when the always-loaded zone has one of the same name (what
        // it uses still stays a name when the game has it).
        Options mine = o;
        if (o.alwaysLoaded && o.alwaysLoaded != &z && o.alwaysLoaded->find(type, name)) {
            r.warnings.push_back(name + ": " + fs::path(o.alwaysLoaded->path).filename().string() +
                                 " (always loaded) has one by this name too; exported anyway");
            mine.alwaysLoaded = nullptr;
        }
        if (type == kTracer) return exportTracer(z, name, mine, r, error);
        exportEffects(z, {lower(name)}, mine, r);
        return true;
    }
    default:
        error = std::string("no exporter for ") + typeName(type) + " assets";
        return false;
    }
}

// ---- the game's zones ----
ZoneKind zoneKind(const std::string& fileName) {
    const std::string n = lower(fs::path(fileName).stem().string());
    if (n.rfind("mp_", 0) == 0 || n.find("_mp") != std::string::npos) return ZoneKind::Multiplayer;
    if (n.rfind("localized", 0) == 0 || n.rfind("code_", 0) == 0 || n.rfind("patch", 0) == 0) return ZoneKind::Shared;
    return ZoneKind::Singleplayer;
}

std::vector<std::string> gameZoneFiles(const std::string& gameDir) {
    std::vector<std::string> out;
    std::error_code ec;
    for (const auto& e : fs::directory_iterator(fs::path(gameDir) / "zone" / "english", ec))
        if (e.is_regular_file(ec) && lower(e.path().extension().string()) == ".ff") out.push_back(e.path().filename().string());
    std::sort(out.begin(), out.end(), [](const std::string& a, const std::string& b) { return lower(a) < lower(b); });
    return out;
}

bool buildCatalog(const std::string& gameDir, const std::string& cacheDir, Catalog& out,
                  const std::function<bool(size_t, size_t, const std::string&)>& progress) {
    out = Catalog{};
    const fs::path zoneDir = fs::path(gameDir) / "zone" / "english";
    const std::vector<std::string> files = gameZoneFiles(gameDir);
    // Cache: per zone "Z\t<file>\t<size>" (or "F\t<file>\t<size>\t<why>") then "<type>\t<name>" lines.
    struct Cached {
        uintmax_t size = 0;
        bool failed = false;
        std::string why;
        std::vector<AssetRef> assets;
    };
    std::map<std::string, Cached> cache;
    const fs::path cachePath = cacheDir.empty() ? fs::path() : fs::path(cacheDir) / "zone_catalog.txt";
    {
        std::ifstream in(cachePath);
        std::string line;
        Cached* cur = nullptr;
        if (in && std::getline(in, line) && line == "iw4r-catalog 1")
            while (std::getline(in, line)) {
                if (line.empty()) continue;
                std::vector<std::string> f;
                for (size_t a = 0;;) {
                    const size_t b = line.find('\t', a);
                    f.push_back(line.substr(a, b == std::string::npos ? std::string::npos : b - a));
                    if (b == std::string::npos) break;
                    a = b + 1;
                }
                if ((f[0] == "Z" || f[0] == "F") && f.size() >= 3) {
                    cur = &cache[f[1]];
                    *cur = Cached{};
                    cur->size = std::strtoull(f[2].c_str(), nullptr, 10);
                    cur->failed = f[0] == "F";
                    if (cur->failed && f.size() >= 4) cur->why = f[3];
                } else if (cur && f.size() == 2) {
                    cur->assets.push_back({static_cast<uint32_t>(std::strtoul(f[0].c_str(), nullptr, 10)), f[1]});
                }
            }
    }
    bool cancelled = false;
    for (size_t i = 0; i < files.size(); i++) {
        const std::string& file = files[i];
        std::error_code ec;
        const uintmax_t size = fs::file_size(zoneDir / file, ec);
        auto it = cache.find(file);
        if (it == cache.end() || it->second.size != size) {
            if (progress && !progress(i, files.size(), file)) {
                cancelled = true;
                break;
            }
            Cached c;
            c.size = size;
            Zone z;
            std::string err;
            if (open((zoneDir / file).string(), z, err)) c.assets = listAssets(z);
            else c.failed = true, c.why = err;
            it = cache.insert_or_assign(file, std::move(c)).first;
        }
        const uint16_t zi = static_cast<uint16_t>(out.zones.size());
        out.zones.push_back(file);
        if (it->second.failed) out.failed.push_back(file + ": " + it->second.why);
        for (const AssetRef& a : it->second.assets) out.entries.push_back({a.type, a.name, zi});
    }
    if (progress && !cancelled) progress(files.size(), files.size(), "");
    if (!cachePath.empty()) {
        std::error_code ec;
        fs::create_directories(cachePath.parent_path(), ec);
        std::ofstream o(cachePath, std::ios::trunc);
        o << "iw4r-catalog 1\n";
        for (const auto& [file, c] : cache) {
            if (c.failed) {
                std::string why = c.why;
                for (char& ch : why)
                    if (ch == '\t' || ch == '\n' || ch == '\r') ch = ' ';
                o << "F\t" << file << "\t" << c.size << "\t" << why << "\n";
                continue;
            }
            o << "Z\t" << file << "\t" << c.size << "\n";
            for (const AssetRef& a : c.assets) o << a.type << "\t" << a.name << "\n";
        }
    }
    return !cancelled;
}

void exportAccuracyGraphs(const Zone& z, const Options& o, Report& r) {
    std::set<std::string> done;
    for (const zone::LoadedAsset& a : z.sim.assets) {
        if (a.type != kWeapon || a.reference) continue;
        const uint8_t* c = static_cast<const uint8_t*>(a.header);
        const uint8_t* d = reinterpret_cast<const uint8_t*>(rd64(c, weapondef::off::cWeapDef));
        if (!d) continue;
        for (int g = 0; g < 2; g++) {
            const char* gname = strAt(d, weapondef::kAccuracyNameOffsets[g]);
            uint16_t n = 0;
            std::memcpy(&n, c + weapondef::off::cKnotCount + 2 * g, 2);
            const float* k = reinterpret_cast<const float*>(rd64(c, static_cast<uint16_t>(weapondef::off::cKnots0 + 8 * g)));
            if (!gname || !*gname || !n || !k) continue;
            std::string file = lower(gname);
            if (fs::path(file).extension().empty()) file += ".accu";
            const std::string rel = std::string(zsrc::kAccuracy) + "/" + weapondef::kAccuracyDirs[g] + "/" + file;
            if (!done.insert(rel).second) continue;
            writeText(fs::path(o.zoneSourceDir) / rel, weapondef::formatAccuracyGraph(k, n), o, rel, r);
        }
    }
}

std::vector<std::string> menuLists(const Zone& z) {
    std::vector<std::string> out;
    for (const zone::LoadedAsset& a : z.sim.assets) {
        if (a.type != IW4_MENULIST || a.reference) continue;
        const iw4::MenuList* l = static_cast<const iw4::MenuList*>(a.header);
        bool own = false;
        for (int i = 0; i < l->menuCount; i++) own |= l->menus[i] && l->menus[i]->window.name && l->menus[i]->window.name[0] != ',';
        if (own && l->name) out.push_back(l->name);
    }
    std::sort(out.begin(), out.end());
    return out;
}

bool exportMenuList(const Zone& z, const std::string& list, const Options& o, Report& r, std::string& error) {
    for (const zone::LoadedAsset& a : z.sim.assets) {
        if (a.type != IW4_MENULIST || a.reference) continue;
        const iw4::MenuList* l = static_cast<const iw4::MenuList*>(a.header);
        if (!l->name || zsrc::lower(l->name) != zsrc::lower(list)) continue;
        std::vector<const iw4::menuDef_t*> ms;
        for (int i = 0; i < l->menuCount; i++)
            if (l->menus[i] && l->menus[i]->window.name && l->menus[i]->window.name[0] != ',') ms.push_back(l->menus[i]);
            else if (l->menus[i] && l->menus[i]->window.name) r.warnings.push_back(std::string("menu ") + (l->menus[i]->window.name + 1) + " is defined in another zone: left out");
        if (ms.empty()) {
            error = list + ": its menus are all defined in other zones";
            return false;
        }
        std::string rel = zsrc::lower(l->name);
        if (rel.size() > 4 && rel.compare(rel.size() - 4, 4, ".txt") == 0) rel = rel.substr(0, rel.size() - 4) + ".menu";
        if (rel.rfind("ui/", 0) != 0) rel = "ui/" + rel;
        const fs::path p = fs::path(o.zoneSourceDir) / rel;
        std::error_code ec;
        if (fs::exists(p, ec) && !o.overwrite) {
            r.kept.push_back(rel);
            return true;
        }
        fs::create_directories(p.parent_path(), ec);
        std::ofstream f(p, std::ios::binary);
        if (!(f << menus::decompile(ms))) {
            error = "can't write " + p.string();
            return false;
        }
        r.written.push_back(rel);
        return true;
    }
    error = "no menu list " + list + " in " + fs::path(z.path).filename().string();
    return false;
}

// ---- weapon effects / tracers the map's weapons need from the game ----
namespace {
// Inline assets of a zone by name, cheaply: the name as a whole string ("...\0name\0", not ",name",
// a by-name reference). Candidates only: the caller confirms by loading the zone.
bool zoneMentions(const std::vector<uint8_t>& zone, const std::string& name) {
    const std::string needle = name + std::string(1, '\0');
    const auto isNameChar = [](uint8_t c) { return std::isalnum(c) || c == '_' || c == '/' || c == ',' || c == '.' || c == '-'; };
    for (auto it = zone.begin();; ++it) {
        it = std::search(it, zone.end(), needle.begin(), needle.end());
        if (it == zone.end()) return false;
        if (it == zone.begin() || !isNameChar(*(it - 1))) return true;
    }
}
bool isSpZone(const std::string& file) {
    const std::string n = lower(file);
    return n.size() > 3 && n.substr(n.size() - 3) == ".ff" && n.rfind("mp_", 0) != 0 && n.find("_mp") == std::string::npos &&
           n.rfind("localized", 0) != 0 && n.rfind("code_", 0) != 0 && n.rfind("patch_code", 0) != 0;
}

// Which singleplayer zone defines each asset inline (zone file name, "-" for none). Cached as
// "type name zone" lines in <cacheDir>/stock_asset_zones.txt, else found by scanning the zones
// (common.ff first): a cheap name search, confirmed by loading the zone.
std::map<std::pair<uint32_t, std::string>, std::string> locateAssets(const std::string& gameDir, const std::string& cacheDir,
                                                                       const std::vector<std::pair<uint32_t, std::string>>& want) {
    std::error_code ec;
    const fs::path zoneDir = fs::path(gameDir) / "zone" / "english";
    const fs::path indexCache = cacheDir.empty() ? fs::path() : fs::path(cacheDir) / "stock_asset_zones.txt";
    std::map<std::pair<uint32_t, std::string>, std::string> where;
    {
        std::ifstream in(indexCache);
        uint32_t t;
        std::string n, z;
        while (in >> t >> n >> z) where[{t, n}] = z;
    }
    std::vector<std::pair<uint32_t, std::string>> unknown;
    for (const auto& w : want)
        if (!where.count(w)) unknown.push_back(w);
    if (unknown.empty()) return where;
    std::vector<fs::path> zones;
    for (const auto& e : fs::directory_iterator(zoneDir, ec))
        if (e.is_regular_file(ec) && isSpZone(e.path().filename().string())) zones.push_back(e.path());
    std::sort(zones.begin(), zones.end(), [](const fs::path& a, const fs::path& b) {
        const bool ca = lower(a.filename().string()) == "common.ff", cb = lower(b.filename().string()) == "common.ff";
        return ca != cb ? ca : a < b;
    });
    for (const fs::path& zp : zones) {
        if (unknown.empty()) break;
        std::ifstream in(zp, std::ios::binary);
        std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        Fastfile ff;
        std::string err;
        if (!readFastfile(bytes, ff, err)) continue;
        std::vector<std::pair<uint32_t, std::string>> hits;
        for (const auto& w : unknown)
            if (zoneMentions(ff.zone, w.second)) hits.push_back(w);
        if (hits.empty()) continue;
        Zone z;  // confirm: the zone must load offline and hold it inline
        if (!open(zp.string(), z, err)) continue;
        for (const auto& h : hits)
            if (z.find(h.first, h.second)) {
                where[h] = zp.filename().string();
                unknown.erase(std::find(unknown.begin(), unknown.end(), h));
            }
    }
    for (const auto& u : unknown) where[u] = "-";  // nowhere: don't scan for it again
    if (!indexCache.empty()) {
        fs::create_directories(indexCache.parent_path(), ec);
        std::ofstream o(indexCache);
        for (const auto& [k, z] : where) o << k.first << " " << k.second << " " << z << "\n";
    }
    return where;
}
}  // namespace

void pullWeaponAssets(const std::string& zoneSourceDir, const std::string& gameDir, const std::string& cacheDir,
                      std::vector<std::string>& log) {
    if (zoneSourceDir.empty() || gameDir.empty()) return;
    // What the weapons name.
    std::set<std::string> fx, tracers;
    for (const fs::path& f : zsrc::weaponFiles(zoneSourceDir)) {
        std::ifstream in(f, std::ios::binary);
        const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        weapondef::Weapon w;
        std::vector<std::string> warn;
        std::string err;
        if (!weapondef::parse(text, lower(f.filename().string()), w, warn, err)) continue;
        for (const auto& [off, n] : w.defFx)
            if (!n.empty()) fx.insert(lower(n));
        if (!w.tracer.empty()) tracers.insert(lower(w.tracer));
    }
    // What zone_source has.
    for (const fs::path& f : zsrc::effectFiles(zoneSourceDir)) fx.erase(zsrc::effectName(zoneSourceDir, f));
    std::error_code ec;
    for (auto it = tracers.begin(); it != tracers.end();)
        it = fs::is_regular_file(fs::path(zoneSourceDir) / zsrc::kTracers / *it, ec) ? tracers.erase(it) : std::next(it);
    if (fx.empty() && tracers.empty()) return;

    const fs::path zoneDir = fs::path(gameDir) / "zone" / "english";
    // The always-loaded zone's inline effects/tracers (cached: "type name" lines; first line = the
    // zone's size, so a game update rebuilds it).
    std::set<std::pair<uint32_t, std::string>> common;
    const fs::path commonFf = zoneDir / "common.ff";
    const std::string stamp = std::to_string(fs::is_regular_file(commonFf, ec) ? fs::file_size(commonFf, ec) : 0);
    const fs::path commonCache = cacheDir.empty() ? fs::path() : fs::path(cacheDir) / "stock_common_fx.txt";
    std::unique_ptr<Zone> commonZone;
    {
        std::ifstream in(commonCache);
        std::string first;
        if (in && std::getline(in, first) && first == stamp) {
            uint32_t t;
            std::string n;
            while (in >> t >> n) common.insert({t, n});
        } else {
            commonZone = std::make_unique<Zone>();
            std::string err;
            if (!open(commonFf.string(), *commonZone, err)) {
                log.push_back("weapon effects: can't load common.ff (" + err + "); missing effects stay names");
                return;
            }
            for (uint32_t t : {kFx, kTracer})
                for (const std::string& n : commonZone->names(t)) common.insert({t, lower(n)});
            if (!commonCache.empty()) {
                fs::create_directories(commonCache.parent_path(), ec);
                std::ofstream o(commonCache);
                o << stamp << "\n";
                for (const auto& [t, n] : common) o << t << " " << n << "\n";
            }
        }
    }
    for (auto it = fx.begin(); it != fx.end();) it = common.count({kFx, *it}) ? fx.erase(it) : std::next(it);
    for (auto it = tracers.begin(); it != tracers.end();) it = common.count({kTracer, *it}) ? tracers.erase(it) : std::next(it);
    if (fx.empty() && tracers.empty()) return;

    std::vector<std::pair<uint32_t, std::string>> want;
    for (const std::string& n : fx) want.push_back({kFx, n});
    for (const std::string& n : tracers) want.push_back({kTracer, n});
    auto where = locateAssets(gameDir, cacheDir, want);
    // Export, one zone at a time.
    std::map<std::string, std::vector<std::pair<uint32_t, std::string>>> byZone;
    for (const auto& w : want) {
        const std::string& z = where[w];
        if (z == "-")
            log.push_back(std::string(w.first == kFx ? "effect " : "tracer ") + w.second +
                          ": no singleplayer zone defines it; referenced by name (as stock weapons do with defaulttracer)");
        else byZone[z].push_back(w);
    }
    if (byZone.empty()) return;
    if (!commonZone) {
        commonZone = std::make_unique<Zone>();
        std::string err;
        if (!open(commonFf.string(), *commonZone, err)) commonZone.reset();
    }
    GameImages images(gameDir);
    const auto mats = loadMaterialCache(cacheDir);
    for (const auto& [zn, items] : byZone) {
        Zone z;
        std::string err;
        if (!open((zoneDir / zn).string(), z, err)) {
            log.push_back("weapon effects: " + zn + " doesn't load (" + err + ")");
            continue;
        }
        Options o;
        o.zoneSourceDir = zoneSourceDir;
        o.alwaysLoaded = commonZone.get();
        o.streamedImage = [&images](const std::string& n, IwiImage& out) { return images.load(n, out); };
        o.materialImage = [&mats](const std::string& m) {
            auto it = mats.find(m);
            return it == mats.end() ? std::string() : it->second;
        };
        Report r;
        std::vector<std::string> fxNames;
        for (const auto& [t, n] : items) {
            if (t == kFx) fxNames.push_back(n);
            else if (!exportTracer(z, n, o, r, err)) log.push_back(err);
        }
        if (!fxNames.empty()) exportEffects(z, fxNames, o, r);
        std::string names;
        for (const auto& [t, n] : items) names += (names.empty() ? "" : ", ") + n;
        log.push_back("from " + zn + " into zone_source: " + names + " (" + std::to_string(r.written.size()) + " file(s))");
        for (const std::string& f : r.written) log.push_back("  wrote " + f);
        for (const std::string& x : r.warnings) log.push_back("  " + x);
    }
}

void loadStockModels(const std::string& gameDir, const std::string& cacheDir, const std::set<std::string>& names,
                     std::map<std::string, xmodelexport::Model>& out, std::vector<std::string>& log) {
    if (names.empty() || gameDir.empty()) return;
    std::vector<std::pair<uint32_t, std::string>> want;
    for (const std::string& n : names) want.push_back({kXModel, lower(n)});
    auto where = locateAssets(gameDir, cacheDir, want);
    std::map<std::string, std::vector<std::string>> byZone;
    for (const auto& w : want) {
        const std::string& z = where[w];
        if (z == "-") log.push_back("model " + w.second + ": no singleplayer zone defines it");
        else byZone[z].push_back(w.second);
    }
    const fs::path zoneDir = fs::path(gameDir) / "zone" / "english";
    for (const auto& [zn, models] : byZone) {
        Zone z;
        std::string err;
        if (!open((zoneDir / zn).string(), z, err)) {
            log.push_back("models: " + zn + " doesn't load (" + err + ")");
            continue;
        }
        Options o;
        for (const std::string& n : models) {
            const void* xm = z.find(kXModel, n);
            xmodelexport::Model m;
            std::vector<std::string> textures, warnings;
            if (xm && modelToExport(z, xm, m, textures, o, warnings)) out[n] = std::move(m);
            else log.push_back("model " + n + ": can't read it from " + zn);
            for (const std::string& x : warnings) log.push_back("  " + x);
        }
    }
}

}  // namespace zexport
