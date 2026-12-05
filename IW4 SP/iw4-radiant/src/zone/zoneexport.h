#pragma once
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>
#include "fastfile.h"
#include "iwi.h"
#include "model/imageio.h"
#include "model/xanimexport.h"
#include "model/xmodelexport.h"
#include "zone/zonesim.h"

// Exports stock assets out of the game's own zone files into a map's zone_source, in the source
// formats the compiler reads back (zone/zonebuild.h): weapons -> zone_source/weapons/<name> (IW4
// weapon files), XModels -> zone_source/xmodels/<name>.xmodel_export, XAnimParts ->
// zone_source/xanims/<name>.xanim_export, the models' colour textures -> zone_source/images/*.png,
// effects -> zone_source/fx/<name>.efx, sound aliases -> zone_source/sounds/<name>.sound (+ .wav).
//
// The zone loads through the offline loader (zone/zonesim.h), so every pointer is real. Assets the
// zone only names (','-references, defined in another zone) are left as names; streamed images
// (no pixels in the zone) come from the game's IWDs through Options::streamedImage.
namespace zexport {

struct Zone {
    std::string path;
    Fastfile ff;
    zone::SimulatedZone sim;
    // Inline (non-reference) assets of a type by lower-case name.
    const void* find(uint32_t type, const std::string& name) const;
    std::vector<std::string> names(uint32_t type) const;  // inline assets of a type, sorted
};
bool open(const std::string& ffPath, Zone& out, std::string& error);

// The zones that go with a weapon's zone: its base level (the longest suffix after an '_' that is a
// zone beside it: so_juggernauts_favela -> favela) and common.ff (always loaded in singleplayer).
// Multiplayer zones: common_mp.ff in baseLevel (searched) and singleplayer's common.ff in common (what
// our singleplayer maps get by name). Empty strings for the ones that don't exist.
struct Related {
    std::string baseLevel, common;
};
Related relatedZones(const std::string& ffPath);

struct Options {
    std::string zoneSourceDir;
    // Where else to look for what the weapon's zone only names (its base level, e.g. favela.ff for
    // so_juggernauts_favela.ff), in order; and the zone the game always loads (common.ff): assets
    // found there aren't exported, the game finds them by name.
    std::vector<const Zone*> more;
    const Zone* alwaysLoaded = nullptr;
    bool overwrite = false;  // replace files that already exist (else they're kept and reported)
    // A streamed image's pixels (images/<name>.iwi from the IWDs); empty function = skip them.
    std::function<bool(const std::string& imageName, IwiImage& out)> streamedImage;
    // A material's colour image name for materials this zone only names ("" if unknown).
    std::function<std::string(const std::string& material)> materialImage;
};

struct Report {
    std::vector<std::string> written;   // files, relative to zone_source
    std::vector<std::string> kept;      // already there (not overwritten)
    std::vector<std::string> warnings;
};

// The game's streamed images: images/<name>.iwi in <game>/main/*.iwd (later archives win).
class GameImages {
public:
    explicit GameImages(const std::string& gameDir);
    ~GameImages();
    bool load(const std::string& image, IwiImage& out);  // largest level first
    size_t count() const { return index_.size(); }

private:
    struct Zip;
    std::vector<std::unique_ptr<Zip>> zips_;
    std::map<std::string, std::pair<size_t, unsigned>> index_;
};

// Material -> colour image names from the editor's zone scan (<cacheDir>/materials.cache, "M\tname\timage"
// lines), for materials a zone only names. Keys are full names ("mc/mtl_weapon_m240").
std::map<std::string, std::string> loadMaterialCache(const std::string& cacheDir);

// One weapon and everything it uses that the zone has: its models (gun, world, hands, knife,
// projectile...), anims, their textures, effects and sounds.
bool exportWeapon(const Zone& z, const std::string& weapon, const Options& o, Report& r, std::string& error);

// One XModel (+ its colour textures), e.g. a character body: the zone, then o.more.
bool exportModel(const Zone& z, const std::string& model, const Options& o, Report& r, std::string& error);

// Single assets (exportWeapon uses these).
// An FxEffectDef -> .efx text (iwfx 2; graphs rebuilt from the compiled samples, one key each).
// deps: the effects it uses (runners, impact/death/emission); materials: its sprite materials.
std::string effectFile(const void* fx, std::set<std::string>& deps, std::set<std::string>& materials);
// A sound alias list -> its .sound text; loaded sounds -> waves (name -> WAV bytes).
std::string soundFile(const void* aliasList, std::map<std::string, std::vector<uint8_t>>& waves);
std::string weaponFile(const Zone& z, const void* weaponComplete);  // WEAPONFILE\... text
bool modelToExport(const Zone& z, const void* xmodel, xmodelexport::Model& out, std::vector<std::string>& textures,
                   const Options& o, std::vector<std::string>& warnings);
// skeletons: the models whose bones the anim moves (hands + gun for weapon anims), in preference order.
bool animToExport(const Zone& z, const void* parts, const std::vector<const void*>& skeletons, xanimexport::Anim& out,
                  std::vector<std::string>& warnings);
// A GfxImage with pixels in the zone (or streamed via o.streamedImage) -> RGBA.
// Effects by name (and the effects they run) -> zone_source/fx/<name>.efx, their sprite materials ->
// images/<material>.png + fx/materials/<material>.txt; ones o.alwaysLoaded has stay names.
void exportEffects(const Zone& z, const std::vector<std::string>& names, const Options& o, Report& r);
// A tracer (TracerDef) -> zone_source/tracers/<name> ("TRACER\key\value..."). True with nothing
// written when o.alwaysLoaded has it; false + error when no searched zone has it.
bool exportTracer(const Zone& z, const std::string& name, const Options& o, Report& r, std::string& error);
// The effects and tracers zone_source's weapons name that neither zone_source nor the always-loaded
// common.ff has: found in the game's singleplayer zones (a name -> zone index cached in cacheDir)
// and exported into zone_source (exportEffects / exportTracer), so the compile builds them in.
// Never overwrites. log: one line per asset (exported, or why not).
void pullWeaponAssets(const std::string& zoneSourceDir, const std::string& gameDir, const std::string& cacheDir,
                      std::vector<std::string>& log);
// Stock XModels by (lower-case) name -> xmodel_export, read from whichever singleplayer zone defines
// them (common.ff first; zone lookup cached like pullWeaponAssets'). Missing ones get a log line.
void loadStockModels(const std::string& gameDir, const std::string& cacheDir, const std::set<std::string>& names,
                     std::map<std::string, xmodelexport::Model>& out, std::vector<std::string>& log);
// Every AI accuracy graph the zone's weapons carry -> zone_source/accuracy/<aivsai|aivsplayer>/<name>.accu
// (one file per folder + name; files already there are kept unless o.overwrite).
void exportAccuracyGraphs(const Zone& z, const Options& o, Report& r);
// Menu lists with menus defined in this zone (MenuList names: "ui/scriptmenus/painter.menu").
std::vector<std::string> menuLists(const Zone& z);
// A menu list -> zone_source/<its name> as .menu source (a ".txt" list -> the same path as .menu);
// menus it only names (defined in another zone) are left out.
bool exportMenuList(const Zone& z, const std::string& list, const Options& o, Report& r, std::string& error);
bool imageToRgba(const Zone& z, const void* image, const Options& o, imageio::Rgba& out, std::string& error);

// ---- any asset, one at a time ----
// Asset types in this build's numbering (zone/zonedump.h assetTypeName): "weapon", "xmodel"...
const char* typeName(uint32_t type);
bool canExport(uint32_t type);
const char* exportTarget(uint32_t type);  // where in zone_source it lands ("" when it can't be exported)
struct AssetRef {
    uint32_t type = 0;
    std::string name;
};
std::vector<AssetRef> listAssets(const Zone& z);  // every inline asset, by type then name
// One asset by type and name, from z itself (what it uses is searched in o.more; what o.alwaysLoaded
// has stays a name). Weapons, models, anims, images, sounds, effects, tracers, menu lists, rawfiles.
bool exportAsset(const Zone& z, uint32_t type, const std::string& name, const Options& o, Report& r, std::string& error);
// An anim against the zone's models that have its bones (greedy best cover, up to three).
bool exportAnim(const Zone& z, const std::string& name, const Options& o, Report& r, std::string& error);
bool exportImage(const Zone& z, const std::string& name, const Options& o, Report& r, std::string& error);
bool exportSound(const Zone& z, const std::string& alias, const Options& o, Report& r, std::string& error);
// A rawfile -> zone_source/scripts/<its path> (decompressed).
bool exportRawFile(const Zone& z, const std::string& name, const Options& o, Report& r, std::string& error);

// ---- the game's zones ----
enum class ZoneKind { Singleplayer, Multiplayer, Shared };  // shared: code_*, localized_*, patch*
ZoneKind zoneKind(const std::string& fileName);
std::vector<std::string> gameZoneFiles(const std::string& gameDir);  // <game>/zone/english/*.ff names, sorted

// Every inline asset of every game zone, for finding an asset by name. Built by loading each zone
// offline (slow the first time); cached per zone in <cacheDir>/zone_catalog.txt, so only zones
// whose size changed load again. progress(done, total, zone being loaded) returns false to stop
// (what was read so far is kept and cached); buildCatalog returns false then.
struct Catalog {
    struct Entry {
        uint32_t type = 0;
        std::string name;
        uint16_t zone = 0;  // index in zones
    };
    std::vector<std::string> zones;   // file names
    std::vector<Entry> entries;
    std::vector<std::string> failed;  // "zone.ff: why" for zones that don't load offline
};
bool buildCatalog(const std::string& gameDir, const std::string& cacheDir, Catalog& out,
                  const std::function<bool(size_t done, size_t total, const std::string& zone)>& progress);
bool iwiToRgba(const IwiImage& img, imageio::Rgba& out, std::string& error);
// DXT1/3/5 blocks (kind 1, 3 or 5) -> RGBA8.
void dxtToRgba(const uint8_t* data, size_t size, int w, int h, int kind, imageio::Rgba& out);

}  // namespace zexport
