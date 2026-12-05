#include "zone/matdefs.h"
#include "zone/iw4.h"
#include "zone/zonesim.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>

namespace matdef {
namespace {

constexpr uint64_t kFollow = ~0ull, kInsert = ~1ull;
constexpr size_t kMaterial = 0x78, kTexDef = 16, kImage = 0x28;
constexpr uint32_t kMagic2 = 0x3246444D;  // "MDF2" (world + model materials)
constexpr uint32_t kMagic3 = 0x3346444D;  // "MDF3": + technique set names (without their tables: dropped)
constexpr uint32_t kMagic = 0x3446444D;   // "MDF4": + real technique set names and stock texture tables

bool inlinePtr(uint64_t v) { return v == kFollow || v == kInsert; }

struct Reader {
    const std::vector<uint8_t>& d;
    size_t pos;
    bool ok = true;
    uint64_t u64(size_t o) const {
        uint64_t v = 0;
        if (o + 8 <= d.size()) std::memcpy(&v, d.data() + o, 8);
        return v;
    }
    uint16_t u16(size_t o) const {
        uint16_t v = 0;
        if (o + 2 <= d.size()) std::memcpy(&v, d.data() + o, 2);
        return v;
    }
    size_t take(size_t n) {
        size_t o = pos;
        pos += n;
        if (pos > d.size()) ok = false;
        return o;
    }
    std::string xstring(uint64_t ptr) {
        if (!inlinePtr(ptr)) return {};
        size_t s = pos;
        while (pos < d.size() && d[pos]) pos++;
        if (pos >= d.size() || pos - s > 256) {
            ok = false;
            return {};
        }
        std::string r(reinterpret_cast<const char*>(d.data() + s), pos - s);
        pos++;
        return r;
    }
    std::vector<uint8_t> bytes(size_t o, size_t n) const {
        if (o + n > d.size()) return {};
        return {d.begin() + static_cast<std::ptrdiff_t>(o), d.begin() + static_cast<std::ptrdiff_t>(o + n)};
    }
    // Skips an inline technique set (Load_MaterialTechniqueSet order; see zonesim techsetPtr).
    void skipTechset() {
        size_t ts = take(0x198);
        if (!ok) return;
        xstring(u64(ts));
        for (int t = 0; t < 48 && ok; t++) {
            if (u64(ts + 24 + 8 * t) != kFollow) continue;
            size_t tech = take(16);
            uint16_t passes = u16(tech + 10);
            if (passes == 0 || passes > 16) {
                ok = false;
                return;
            }
            size_t pa0 = take(40ull * passes);
            for (uint16_t k = 0; k < passes && ok; k++) {
                size_t pa = pa0 + 40ull * k;
                if (inlinePtr(u64(pa))) {
                    size_t vd = take(0xB0);
                    xstring(u64(vd));
                }
                for (int s = 0; s < 2; s++) {
                    if (!inlinePtr(u64(pa + 8 + 8 * s))) continue;
                    size_t sh = take(0x20);
                    xstring(u64(sh));
                    if (u64(sh + 16)) take(4ull * u16(sh + 24));
                }
                size_t argc = static_cast<size_t>(d[pa + 24]) + d[pa + 25] + d[pa + 26];
                if (u64(pa + 32)) {
                    size_t ao = take(16 * argc);
                    for (size_t a = 0; a < argc && ok; a++) {
                        uint16_t type = u16(ao + 16 * a);
                        if ((type == 1 || type == 7) && u64(ao + 16 * a + 8) == kFollow) take(16);
                    }
                }
            }
            xstring(u64(tech));
        }
    }
};

bool printableName(const std::string& s) {
    if (s.size() < 4 || s.size() > 120) return false;
    for (unsigned char c : s)
        if (c <= 32 || c >= 127) return false;
    return true;
}

// Parses the material whose name string starts at nameAt (its struct is the 0x78 bytes before).
bool parseAt(const std::vector<uint8_t>& d, size_t nameAt, Def& out) {
    if (nameAt < kMaterial) return false;
    Reader r{d, nameAt};
    const size_t m = nameAt - kMaterial;
    if (r.u64(m) != kFollow) return false;
    const uint8_t texCount = d[m + 80], constCount = d[m + 81], sbCount = d[m + 82];
    if (texCount < 1 || texCount > 16 || constCount > 64 || sbCount < 1 || sbCount > 64) return false;
    const uint64_t techset = r.u64(m + 88), table = r.u64(m + 96), consts = r.u64(m + 104), sb = r.u64(m + 112);
    if (table != kFollow) return false;  // texture table must be inline (back-refs can't be read here)
    out = Def{};
    out.name = r.xstring(kFollow);
    if (!r.ok || !printableName(out.name) || (out.name.rfind("wc/", 0) != 0 && out.name.rfind("mc/", 0) != 0)) return false;
    out.header = r.bytes(m, kMaterial);
    if (inlinePtr(techset)) r.skipTechset();
    if (!r.ok) return false;
    const size_t tt = r.take(kTexDef * texCount);
    if (!r.ok) return false;
    for (int i = 0; i < texCount; i++) {
        Texture t;
        t.def = r.bytes(tt + kTexDef * i, kTexDef);
        const uint8_t semantic = t.def[7];
        if (semantic == 11) return false;  // water: needs its own data, not supported
        if (semantic > 0x20) return false;
        uint64_t img = r.u64(tt + kTexDef * i + 8);
        if (inlinePtr(img)) {
            size_t ih = r.take(kImage);
            if (!r.ok) return false;
            t.imageHeader = r.bytes(ih, kImage);
            uint64_t tex = r.u64(ih), name = r.u64(ih + 32);
            t.image = r.xstring(name);
            if (!r.ok) return false;
            if (!t.image.empty() && t.image[0] == ',') t.image.erase(0, 1);
            if (inlinePtr(tex)) {
                size_t ld = r.take(16);
                if (!r.ok) return false;
                t.loadDef = r.bytes(ld, 16);
                uint32_t size;
                std::memcpy(&size, t.loadDef.data() + 12, 4);
                if (size > (64u << 20)) return false;
                r.take(size);
                if (size) t.image.clear();  // pixels live in the zone, not an .iwi: can't stream it
            }
        }
        out.textures.push_back(std::move(t));
    }
    if (consts == kFollow) {
        size_t c = r.take(32ull * constCount);
        out.constants = r.bytes(c, 32ull * constCount);
    }
    if (sb == kFollow) {
        size_t s = r.take(8ull * sbCount);
        out.stateBits = r.bytes(s, 8ull * sbCount);
    }
    return r.ok;
}

size_t knownImages(const Def& d) {
    size_t n = 0;
    for (const Texture& t : d.textures) n += !t.image.empty() && t.imageHeader.size() == kImage;
    return n;
}

void putBlob(std::ofstream& f, const std::vector<uint8_t>& b) {
    uint32_t n = static_cast<uint32_t>(b.size());
    f.write(reinterpret_cast<const char*>(&n), 4);
    f.write(reinterpret_cast<const char*>(b.data()), n);
}
void putStr(std::ofstream& f, const std::string& s) { putBlob(f, std::vector<uint8_t>(s.begin(), s.end())); }
bool getBlob(std::ifstream& f, std::vector<uint8_t>& b) {
    uint32_t n = 0;
    if (!f.read(reinterpret_cast<char*>(&n), 4) || n > (1u << 20)) return false;
    b.resize(n);
    return !n || static_cast<bool>(f.read(reinterpret_cast<char*>(b.data()), n));
}
bool getStr(std::ifstream& f, std::string& s) {
    std::vector<uint8_t> b;
    if (!getBlob(f, b)) return false;
    s.assign(b.begin(), b.end());
    return true;
}

}  // namespace

std::string key(const std::string& name) {
    std::string k;
    for (char c : name) k += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return k;
}

void scan(const std::vector<uint8_t>& d, Library& out) {
    // A material's name follows its struct; look for the "wc/" names and check the struct.
    for (size_t o = kMaterial; o + 4 < d.size(); o++) {
        if ((d[o] != 'w' && d[o] != 'm') || d[o + 1] != 'c' || d[o + 2] != '/') continue;
        Def def;
        if (!parseAt(d, o, def)) continue;
        std::string k = key(def.name);
        auto it = out.find(k);
        if (it == out.end()) {
            out[k] = std::move(def);
        } else if (knownImages(def) > knownImages(it->second)) {
            keepTechset(def, it->second);
            it->second = std::move(def);
        }
    }
}

namespace {
std::string constantName(const Def& d, size_t i) {
    const char* p = reinterpret_cast<const char*>(d.constants.data() + 32 * i + 4);
    size_t n = 0;
    while (n < 12 && p[n]) n++;
    return std::string(p, n);
}
}  // namespace

bool hasConstant(const Def& d, uint32_t nameHash) {
    for (size_t i = 0; i + 1 <= d.constants.size() / 32; i++) {
        uint32_t h;
        std::memcpy(&h, d.constants.data() + 32 * i, 4);
        if (h == nameHash) return true;
    }
    return false;
}

bool constantValue(const Def& d, const char* namePrefix, float out[4]) {
    for (size_t i = 0; i < d.constants.size() / 32; i++)
        if (constantName(d, i).rfind(namePrefix, 0) == 0) {
            std::memcpy(out, d.constants.data() + 32 * i + 16, 16);
            return true;
        }
    return false;
}

Shading shadingFor(const Def& d) {
    bool falloff = false, other = false;
    for (size_t i = 0; i < d.constants.size() / 32; i++) {
        std::string n = constantName(d, i);
        if (n.rfind("falloff", 0) == 0) falloff = true;
        else if (n != "colorTint" && n != "envMapParms" && n != "detailScale" && n != "uvAnimParms") other = true;
    }
    bool color = false;
    for (const Texture* t : usedTextures(d)) color |= t->kind() == 'c';
    if (!color || other) return Shading::Unsupported;
    return falloff ? Shading::FalloffAdd : Shading::Lit;
}

std::vector<const Texture*> usedTextures(const Def& d) {
    std::vector<const Texture*> used;
    for (const Texture& t : d.textures) {
        if (t.image.empty() || t.imageHeader.size() != kImage || t.def.size() != kTexDef) continue;
        const char k = t.kind();
        const char last = static_cast<char>(t.def[5]);
        if (last == 'p' && (k == 'c' || k == 'n' || k == 's')) used.push_back(&t);  // colorMap/normalMap/specularMap
    }
    return used;
}

std::vector<const Texture*> drawnTextures(const Def& d) {
    if (d.techset.empty() || d.stockTextures.empty()) return usedTextures(d);
    std::vector<const Texture*> all;
    for (const Texture& t : d.stockTextures) all.push_back(&t);
    return all;
}

void keepTechset(Def& to, const Def& from) {
    if (!to.techset.empty() && !to.stockTextures.empty()) return;
    if (from.techset.empty() || from.stockTextures.empty()) return;
    to.techset = from.techset;
    to.stockTextures = from.stockTextures;
}

std::string techsetFor(const Def& d) {
    if (shadingFor(d) != Shading::Lit) return {};
    if (!d.techset.empty() && !d.stockTextures.empty()) return d.techset;  // the stock material's own set
    bool c = false, n = false, s = false;
    for (const Texture* t : usedTextures(d)) {
        c |= t->kind() == 'c';
        n |= t->kind() == 'n';
        s |= t->kind() == 's';
    }
    if (!c) return {};
    // World (wc/) and model (mc/) materials use the matching common.ff family.
    const bool model = d.name.rfind("mc/", 0) == 0;
    return std::string(model ? "mc_l_sm_b0c0" : "wc_l_sm_b0c0") + (n ? "n0" : "") + (s ? "s0" : "");
}

bool isMultiplayerZone(const std::string& zoneFileName) {
    std::string n;
    for (char c : zoneFileName) n += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return n.rfind("mp_", 0) == 0 || n.find("_mp") != std::string::npos;
}

size_t scanTechsets(const std::vector<uint8_t>& zone, Library& lib, bool singleplayer) {
    if (!singleplayer) return 0;
    zone::SimulatedZone sim;
    size_t loaded = 0;
    std::string stopped;
    zone::simulatePrefix(zone, sim, loaded, stopped);  // materials come early; a later stop is fine
    size_t set = 0;
    for (const auto& a : sim.assets) {
        if (a.type != 5 || a.reference || !a.header) continue;  // ASSET_TYPE_MATERIAL
        const char* name;
        const void* ts;
        std::memcpy(&name, a.header, 8);
        std::memcpy(&ts, static_cast<const uint8_t*>(a.header) + 88, 8);  // techniqueSet
        if (!name || !ts) continue;
        const char* tsName;
        std::memcpy(&tsName, ts, 8);
        if (!tsName || tsName[0] != ',') continue;  // inline in this zone: not globally available
        auto it = lib.find(key(name));
        if (it == lib.end() || (!it->second.techset.empty() && !it->second.stockTextures.empty())) continue;
        // The loaded texture table (back-references resolved). Every image must be writable:
        // a by-name global (kept as ",name") or one that streams from an .iwi (no pixels here).
        const uint8_t* m = static_cast<const uint8_t*>(a.header);
        const uint8_t texCount = m[80];
        const uint8_t* table;
        std::memcpy(&table, m + 96, 8);
        if (!texCount || !table) continue;
        std::vector<Texture> tex;
        bool ok = true;
        for (int i = 0; i < texCount && ok; i++) {
            const uint8_t* td = table + kTexDef * i;
            Texture t;
            t.def.assign(td, td + kTexDef);
            const uint8_t* img;
            std::memcpy(&img, td + 8, 8);
            const char* imgName = nullptr;
            if (td[7] != 11 && img) std::memcpy(&imgName, img + 32, 8);  // not water; GfxImage.name
            if (!imgName || !*imgName) {
                ok = false;
                break;
            }
            t.image = imgName;
            t.imageHeader.assign(img, img + kImage);
            if (t.image[0] != ',') {
                const uint8_t* ld;
                std::memcpy(&ld, img, 8);  // texture.loadDef
                if (!ld) {
                    ok = false;
                    break;
                }
                t.loadDef.assign(ld, ld + 16);
                uint32_t size;
                std::memcpy(&size, ld + 12, 4);
                ok = size == 0;  // pixels inline in that zone: no .iwi to stream
            }
            tex.push_back(std::move(t));
        }
        if (!ok) continue;
        it->second.techset = tsName + 1;
        it->second.stockTextures = std::move(tex);
        set++;
    }
    return set;
}

bool save(const std::string& path, const Library& lib) {
    std::ofstream f(path, std::ios::binary | std::ios::trunc);
    if (!f) return false;
    uint32_t magic = kMagic, count = static_cast<uint32_t>(lib.size());
    f.write(reinterpret_cast<const char*>(&magic), 4);
    f.write(reinterpret_cast<const char*>(&count), 4);
    for (const auto& [k, d] : lib) {
        putStr(f, d.name);
        putBlob(f, d.header);
        putBlob(f, d.constants);
        putBlob(f, d.stateBits);
        putStr(f, d.techset);
        for (const std::vector<Texture>* list : {&d.textures, &d.stockTextures}) {
            uint32_t n = static_cast<uint32_t>(list->size());
            f.write(reinterpret_cast<const char*>(&n), 4);
            for (const Texture& t : *list) {
                putBlob(f, t.def);
                putStr(f, t.image);
                putBlob(f, t.imageHeader);
                putBlob(f, t.loadDef);
            }
        }
    }
    return static_cast<bool>(f);
}

bool load(const std::string& path, Library& lib) {
    std::ifstream f(path, std::ios::binary);
    uint32_t magic = 0, count = 0;
    if (!f.read(reinterpret_cast<char*>(&magic), 4) || (magic != kMagic && magic != kMagic3 && magic != kMagic2) || !f.read(reinterpret_cast<char*>(&count), 4))
        return false;
    const bool hasTechset = magic != kMagic2, hasStock = magic == kMagic;
    Library out;
    auto readList = [&](std::vector<Texture>& list) {
        uint32_t n = 0;
        if (!f.read(reinterpret_cast<char*>(&n), 4) || n > 16) return false;
        list.resize(n);
        for (Texture& t : list)
            if (!getBlob(f, t.def) || !getStr(f, t.image) || !getBlob(f, t.imageHeader) || !getBlob(f, t.loadDef)) return false;
        return true;
    };
    for (uint32_t i = 0; i < count; i++) {
        Def d;
        if (!getStr(f, d.name) || !getBlob(f, d.header) || !getBlob(f, d.constants) || !getBlob(f, d.stateBits) ||
            (hasTechset && !getStr(f, d.techset)) || !readList(d.textures) || (hasStock && !readList(d.stockTextures)))
            return false;
        if (!hasStock) d.techset.clear();  // MDF3 named sets without their texture tables: unsafe
        out[key(d.name)] = std::move(d);
    }
    lib = std::move(out);
    return true;
}

bool parseOverride(const std::string& text, Override& out, std::string& error) {
    out = {};
    std::istringstream in(text);
    std::string line;
    int n = 0;
    while (std::getline(in, line)) {
        n++;
        if (auto c = line.find("//"); c != std::string::npos) line.erase(c);
        std::istringstream ls(line);
        std::string k, v;
        if (!(ls >> k)) continue;
        ls >> v;
        for (char& ch : k) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
        if (k == "techset") {
            if (v.empty()) {
                error = "line " + std::to_string(n) + ": techset needs a name";
                return false;
            }
            out.techset = v;
        } else {
            error = "line " + std::to_string(n) + ": unknown key '" + k + "'";
            return false;
        }
    }
    return true;
}

std::string formatOverride(const Override& o) {
    std::string s = "// iw4-radiant material override (zone_source/materials). The compiler draws the material\r\n"
                    "// with this technique set; textures the set needs that the material lacks are added.\r\n";
    if (!o.techset.empty()) s += "techset " + o.techset + "\r\n";
    return s;
}

namespace {
uint32_t texHash(const Texture& t) {
    uint32_t h = 0;
    if (t.def.size() >= 4) std::memcpy(&h, t.def.data(), 4);
    return h;
}
}  // namespace

std::string textureLabel(const Texture& t) {
    switch (t.def.size() > 7 ? t.def[7] : 0) {  // TextureSemantic
        case 1: return "function";
        case 2: return "colorMap";
        case 3: return t.kind() == 'd' ? "detailMap" : "color (secondary)";
        case 5: return "normalMap";
        case 8: return "specularMap";
        default: break;
    }
    std::string s;
    s += t.kind();
    s += "..";
    s += t.def.size() > 5 ? static_cast<char>(t.def[5]) : '?';
    return s;
}

std::string constantLabel(const uint8_t* c) {
    const char* n = reinterpret_cast<const char*>(c + 4);
    return std::string(n, strnlen(n, 12));
}

std::map<std::string, TechsetUse> techsetCatalog(const Library& lib) {
    std::map<std::string, TechsetUse> out;
    for (const auto& [k, d] : lib) {
        const std::string ts = techsetFor(d);
        if (ts.empty()) continue;
        TechsetUse& u = out[ts];
        if (!u.materials++) u.example = d.name;
        for (const Texture* t : drawnTextures(d)) {
            auto it = std::find_if(u.textures.begin(), u.textures.end(), [&](const Texture* x) { return texHash(*x) == texHash(*t); });
            if (it == u.textures.end()) u.textures.push_back(t);
            else if (t->image[0] == ',' && (*it)->image[0] != ',') *it = t;  // a global image beats a material's own
        }
        for (size_t c = 0; c + 32 <= d.constants.size(); c += 32) {
            const uint8_t* cd = d.constants.data() + c;
            if (std::none_of(u.constants.begin(), u.constants.end(), [&](const uint8_t* x) { return std::memcmp(x, cd, 4) == 0; }))
                u.constants.push_back(cd);
        }
    }
    return out;
}

void applyTechset(Def& d, const std::string& techset, const std::map<std::string, TechsetUse>& catalog,
                  std::vector<std::string>* notes) {
    std::vector<Texture> table;
    for (const Texture* t : drawnTextures(d)) table.push_back(*t);
    auto it = catalog.find(techset);
    if (it == catalog.end()) {
        if (notes) notes->push_back("technique set '" + techset + "' isn't used by any material in the library: the textures it "
                                    "samples are unknown (one the material lacks crashes the game)");
    } else {
        for (const Texture* need : it->second.textures) {
            if (std::any_of(table.begin(), table.end(), [&](const Texture& t) { return texHash(t) == texHash(*need); })) continue;
            Texture t = *need;
            if (t.image[0] != ',' && t.kind() == 'n') {  // a flat normal instead of another material's
                t.image = ",$identitynormalmap";
                t.imageHeader.assign(0x28, 0);
                t.loadDef.clear();
                t.def[6] = 1;  // sampler as stock uses with it
            }
            if (notes) notes->push_back(techset + " samples " + textureLabel(t) + ": added " + (t.image[0] == ',' ? t.image.substr(1) : t.image));
            table.push_back(std::move(t));
        }
        for (const uint8_t* need : it->second.constants) {
            bool have = false;
            for (size_t c = 0; c + 32 <= d.constants.size() && !have; c += 32) have = std::memcmp(d.constants.data() + c, need, 4) == 0;
            if (have) continue;
            d.constants.insert(d.constants.end(), need, need + 32);
            if (notes) {
                float v[4];
                std::memcpy(v, need + 16, 16);
                char buf[96];
                std::snprintf(buf, sizeof buf, ": added %g %g %g %g", v[0], v[1], v[2], v[3]);
                notes->push_back(techset + " reads constant " + constantLabel(need) + buf);
            }
        }
        std::vector<std::array<uint8_t, 32>> cs(d.constants.size() / 32);
        for (size_t c = 0; c < cs.size(); c++) std::memcpy(cs[c].data(), d.constants.data() + 32 * c, 32);
        auto chash = [](const std::array<uint8_t, 32>& a) { uint32_t h; std::memcpy(&h, a.data(), 4); return h; };
        std::sort(cs.begin(), cs.end(), [&](const auto& a, const auto& b) { return chash(a) < chash(b); });
        for (size_t c = 0; c < cs.size(); c++) std::memcpy(d.constants.data() + 32 * c, cs[c].data(), 32);
    }
    std::sort(table.begin(), table.end(), [](const Texture& a, const Texture& b) { return texHash(a) < texHash(b); });
    d.techset = techset;
    d.stockTextures = std::move(table);
}

bool colorMapSize(const Def& d, int& width, int& height) {
    for (const Texture& t : d.textures)
        if (t.kind() == 'c' && t.imageHeader.size() >= sizeof(iw4::GfxImage)) {
            iw4::GfxImage im;
            std::memcpy(&im, t.imageHeader.data(), sizeof im);
            if (!im.width || !im.height) return false;
            width = im.width;
            height = im.height;
            return true;
        }
    return false;
}

}  // namespace matdef
