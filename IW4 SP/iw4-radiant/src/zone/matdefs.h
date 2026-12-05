#pragma once
#include <cstdint>
#include <map>
#include <string>
#include <vector>

// Full definitions of stock world materials, so compiled maps can carry them. A by-name
// material reference (",wc/foo") only resolves if some loaded zone has the material, and world
// materials only ship inside the map zones that use them - so a compiled map that references them
// by name gets the default material (unlit 2d techset, default image) and none of its lighting.
//
// A definition is copied from a stock zone where the material is fully inline (Load_Material
// order: struct 0x78, name, technique set, texture table + images, constants, state bits). The
// technique set is NOT copied: world materials use the lit "wc_l_sm_b0c0[n0][s0]" sets, which
// common.ff (always loaded) has, so the compiled material names one by reference, picked from the
// textures it samples (c0 colorMap, n0 normalMap, s0 specularMap; RE'd from those sets' pixel
// shader samplers). Images keep their stock header and stream from the IWDs by name.
namespace matdef {

struct Texture {
    std::vector<uint8_t> def;          // MaterialTextureDef (16): nameHash, nameStart/End, sampler, semantic
    std::string image;                 // image asset name (images/<name>.iwi)
    std::vector<uint8_t> imageHeader;  // GfxImage (0x28)
    std::vector<uint8_t> loadDef;      // GfxImageLoadDef header (16), resourceSize 0
    char kind() const { return def.size() >= 6 ? def[4] : 0; }  // first letter of the texture name
};

struct Def {
    std::string name;                // full asset name, e.g. "wc/ch_asphalt01"
    std::vector<uint8_t> header;     // Material (0x78)
    std::vector<Texture> textures;
    std::vector<uint8_t> constants;  // 32 per constant
    std::vector<uint8_t> stateBits;  // 8 per entry
    // The stock material's real technique set name (e.g. "mc_l_sm_r0c0d0n0s0p0"), when a
    // singleplayer zone references it by name (so a global zone such as common.ff has it), and
    // that material's complete texture table as the zone loads it. The set samples every texture
    // in it (a detail map, "$identitynormalmap", ...) and the game's lookup has no bounds check, so
    // the set is only used with this table (crash otherwise). An image name starting with ',' is a
    // by-name reference to a global image. Both empty: techsetFor() guesses a set from textures.
    std::string techset;
    std::vector<Texture> stockTextures;
};

using Library = std::map<std::string, Def>;  // key: lower-case full name

// Adds every fully-inline world ("wc/...") and model ("mc/...") material found in an inflated zone.
void scan(const std::vector<uint8_t>& zone, Library& out);
// Fills Def::techset for the library's materials from a zone loaded through the offline loader
// (zone/zonesim.h): the names of the technique sets it only references by name. Singleplayer zones
// only (pass false for MP zones: their sets live in common_mp). Returns how many were set.
size_t scanTechsets(const std::vector<uint8_t>& zone, Library& lib, bool singleplayer);
// MP zones (mp_*, *_mp*): their by-name techsets come from common_mp, not SP common.ff.
bool isMultiplayerZone(const std::string& zoneFileName);

bool save(const std::string& path, const Library& lib);
bool load(const std::string& path, Library& lib);

// How a stock world material is drawn, decided from its material constants:
//   Lit        only colorTint / envMapParms / detailScale / uvAnimParms: the common.ff lit sets
//   FalloffAdd falloffBeginColor/EndColor/Parms (stock wc_unlit_falloff_add_lin[_ua], e.g.
//              wc/atmos_particles_dust): iw4-radiant's own embedded shader (scrolling, additive,
//              faded by view angle)
//   Unsupported anything else (distortion, ...): left as a by-name reference
enum class Shading { Lit, FalloffAdd, Unsupported };
Shading shadingFor(const Def& d);
// Material constant nameHashes (the first 4 bytes of a MaterialConstantDef).
constexpr uint32_t kHashUvAnimParms = 0x70ebaf95;
bool hasConstant(const Def& d, uint32_t nameHash);
// Constant value by name prefix (MaterialConstantDef.name is 12 chars, so "falloffBegin" etc.).
bool constantValue(const Def& d, const char* namePrefix, float out[4]);

// The common.ff lit technique set for a definition ("" if it has no colorMap), and the textures
// that set samples (colorMap, then normalMap / specularMap if present), in table order.
std::string techsetFor(const Def& d);
std::vector<const Texture*> usedTextures(const Def& d);
// The texture table a compiled copy of the material carries: the stock table with the stock
// set (Def::techset), else usedTextures() for the guessed set.
std::vector<const Texture*> drawnTextures(const Def& d);
// Copies the real set + its table from `from` to `to` when `to` has none (scans replace a
// definition with one that has more images; the set must survive that).
void keepTechset(Def& to, const Def& from);

std::string key(const std::string& name);

// ---- technique set swaps (zone_source/materials/<material>.material) ----
// A material override file: "key value" lines, "//" comments. Keys: techset <name>.
struct Override {
    std::string techset;  // "" = keep the material's own set
};
bool parseOverride(const std::string& text, Override& out, std::string& error);
std::string formatOverride(const Override& o);
// The sets the library's lit materials are drawn with (techsetFor), with how many materials use
// each and the textures they sample (union by name hash; one entry per texture name, the first
// material's, a by-name global image preferred).
struct TechsetUse {
    size_t materials = 0;
    std::string example;  // one material drawn with it
    std::vector<const Texture*> textures;
    std::vector<const uint8_t*> constants;  // MaterialConstantDef (32 bytes) by name hash, e.g. detailScale
};
std::map<std::string, TechsetUse> techsetCatalog(const Library& lib);
// Draws d with another technique set. Its texture table becomes drawnTextures(d) plus every
// texture the set samples that d lacks (from the catalog; a missing one would crash the game's
// texture lookup): a by-name global image as it is, a normal map as ",$identitynormalmap", others
// from the library material that has it; likewise its constants (detailScale, ...) with that
// material's values. Both tables stay sorted by name hash (as every stock one is). notes: what
// was added, or that the set is unknown.
void applyTechset(Def& d, const std::string& techset, const std::map<std::string, TechsetUse>& catalog,
                  std::vector<std::string>* notes);
// The texture's name from its def ("colorMap" etc. are only stored as first/last letters + hash).
std::string textureLabel(const Texture& t);
std::string constantLabel(const uint8_t* constantDef);  // its name (12 chars max)

// The colorMap image's size (texels), from its stored GfxImage header. False if it has none.
bool colorMapSize(const Def& d, int& width, int& height);

}  // namespace matdef
