#pragma once
#include <cstdint>
#include <filesystem>
#include <functional>
#include <map>
#include <string>
#include <vector>
#include <memory>
#include "clipmap.h"
#include "gfxworld.h"
#include "document.h"
#include "zonewriter.h"
#include "pathnodes.h"
#include <array>
#include "light/lightbake.h"
#include "zone/skysource.h"
#include "zone/matdefs.h"
#include "zone/modelbuild.h"
#include "zone/weapondef.h"

// Builds an unsigned IW4 (x64) fastfile zone from map data. Scope so far: the three simple world
// assets (ComWorld, GameWorldMp, FxWorld) and collision (clipMap_t, carrying the entity lump as
// an inline MapEnts). Rendering (GfxWorld) comes next.
//
// The zone stream follows the loader model reversed from iw4mp_2013.exe (see zonewriter.h):
//   - Layout: XFile(40) | XAssetList(32) | script-string ptrs + strings | asset array | assets
//   - XFile.size = inflated size - 40; blockSize[] computed by ZoneWriter, exact per loader
//   - XAssetList.assets = -1; .strings = -1 when there are script strings, else 0 (count 0)
//   - each XAsset.header = -1 (inline) or -2 (inline + insert a referencable pointer slot)
//   - a pointer inside asset data: -1 = data follows inline in load order, offsetPointer() = back-ref
//   - the file stream is packed; alignment only moves the in-memory block positions
// Validated byte-for-byte against the stock patch_code_pre_gfx.ff (see tests).

enum IW4AssetType : uint32_t {
    IW4_CLIPMAP_SP = 0x0E,
    IW4_CLIPMAP_MP = 0x0F,
    IW4_COMWORLD = 0x10,
    IW4_GAMEWORLD_SP = 0x11,
    IW4_GAMEWORLD_MP = 0x12,
    IW4_MAPENTS = 0x13,
    IW4_FXWORLD = 0x14,
    IW4_GFXWORLD = 0x15,
    IW4_RAWFILE = 0x24,
    IW4_ADDON_MAP_ENTS = 0x2A,
    IW4_XMODEL = 0x04,
    IW4_XANIMPARTS = 0x02,
    IW4_WEAPON = 0x1C,
    IW4_MATERIAL = 0x05,
    IW4_FX = 0x1E,
    IW4_SOUND = 0x0B,
    IW4_MENULIST = 0x19,
    IW4_MENU = 0x1A,
};

struct ZoneAsset {
    IW4AssetType type;
    // Emits the asset exactly as its Load_<Asset> walks it: the top-level struct (the writer is
    // already in TEMP and aligned), then sub-data under push(VIRTUAL)/pop.
    std::function<void(zone::ZoneWriter&)> load;
    uint64_t header = zone::kPtrInsert;  // XAsset.header sentinel: kPtrInsert or kPtrFollow
};

// The entity lump text MapEnts.entityString holds: every entity as a { "key" "value" ... } block.
// Brushes are geometry and are not part of the entity string, and neither are compiler-only keys
// (volumetric / volumetric_*: they go to <map>.volumetric).
std::string documentToEntityString(const Document& doc);
bool compilerOnlyKey(const std::string& key);
// The game's spawn parser allows this many key/value pairs per entity ("MAX_SPAWN_VARS" error).
constexpr size_t kMaxSpawnVars = 64;

// Individual asset builders (exposed for testing).
ZoneAsset buildMapEnts(const std::string& name, const std::string& entityString);
ZoneAsset buildAddonMapEnts(const std::string& name, const std::string& entityString);
// withSun: primary lights {0: empty, 1: sun}, matching GfxWorld's primaryLightCount 2.
// env: the baked map's sun (direction + linear colour) for primary light 1; nullptr = default.
// primaries: the map's primary spotlights (primary lights 2..), written after the sun.
ZoneAsset buildComWorld(const std::string& name, bool withSun = false, const light::Environment* env = nullptr,
                        const std::vector<gfx::PrimaryLight>& primaries = {});
ZoneAsset buildGameWorldMp(const std::string& name);
// Singleplayer game world: path nodes (zone/pathnodes), no vehicle tracks or glass.
ZoneAsset buildGameWorldSp(const std::string& name, std::shared_ptr<const pathnodes::Graph> path = nullptr,
                           std::vector<std::array<uint16_t, 4>> nodeStrings = {});
ZoneAsset buildFxWorld(const std::string& name);

// State shared between world assets written into the same zone (in load order).
struct SharedWorld {
    bool havePlanes = false;
    uint32_t planesAt = 0;  // VIRTUAL position of GfxWorld's plane array
    // XModel insert slots GfxWorld's static models created (by name), for clipMap's static models.
    std::map<std::string, uint64_t> modelSlots;
};
// Rendering. Writes the plane array and records it in `shared` for clipMap to back-reference.
// skySrc: the embedded sky's stock pieces (needed when gw has sky surfaces), or nullptr.
ZoneAsset buildGfxWorld(const std::string& name, const std::string& baseName, const gfx::GfxWorldData& gw,
                        const clip::ClipMapData& cm, std::shared_ptr<SharedWorld> shared,
                        std::shared_ptr<const sky::Source> skySrc = nullptr,
                        std::shared_ptr<const matdef::Library> materials = nullptr);
// Collision. The MapEnts (entity lump) is loaded inline through clipMap_t.mapEnts, as in stock.
// With a GfxWorld earlier in the zone (shared->havePlanes), planes back-reference its array.
// withDefaultStage: give the MapEnts one default stage (required by SP, see writeMapEnts).
ZoneAsset buildClipMap(const std::string& name, const clip::ClipMapData& cm, const std::string& entityString,
                       std::shared_ptr<SharedWorld> shared = nullptr, bool withDefaultStage = false);
// compressedLen 0 = stored uncompressed: buffer holds len bytes + NUL (len+1 total).
ZoneAsset buildRawFile(const std::string& name, int compressedLen, int len,
                       std::vector<uint8_t> buffer);
// A zlib-compressed rawfile, the form stock zones use for any rawfile with content.
ZoneAsset buildCompressedRawFile(const std::string& name, const std::string& text);
// Which game a map zone is built for. MP: maps/mp/<map>.d3dbsp, clipmap_mp + game_map_mp, the
// MP _load script. SP: maps/<map>.d3dbsp, clipmap_sp + game_map_sp, the SP _load script.
enum class MapTarget { MP, SP };

// The map script the game runs at map start (maps/mp/<map>.gsc or maps/<map>.gsc main()).
std::string mapScriptSource(const std::string& mapName, MapTarget target = MapTarget::MP);
// "maps/mp/" or "maps/": where the target's bsp and map script live.
std::string mapAssetDir(MapTarget target);

// Assembles the inflated zone image from assets (in load order). scriptStrings excludes the
// implicit null entry 0; when non-empty the pool is written as [null, strings...].
std::vector<uint8_t> buildZoneImage(const std::vector<ZoneAsset>& assets,
                                    const std::vector<std::string>& scriptStrings = {});

// Full pipeline: map -> the standard minimal asset set -> inflated zone -> IWffu100 fastfile.
// mapName is the zone/base name (e.g. "mp_test"). Returns false with an error on failure.
struct CompileOptions {
    bool bakeLighting = true;               // false: uniform placeholder lighting (fast)
    light::Settings light;                  // bake quality
    const light::Bake* prebaked = nullptr;  // an up-to-date bake of this doc (skips baking)
    light::Progress* progress = nullptr;
    // Sky: the stock sky shader set is copied from <gameDir>/zone/english/trainer.ff once and
    // cached in cacheDir. If that fails the sky is left out and a warning is added.
    std::string gameDir = "C:/Program Files (x86)/Steam/steamapps/common/Call of Duty Modern Warfare 2";
    std::string cacheDir;
    std::vector<std::string>* warnings = nullptr;
    // Stock world-material definitions to embed (see matdef). Null: loaded from
    // <cacheDir>/materialdefs.bin if there is one; materials not in it stay by-name references.
    std::shared_ptr<const matdef::Library> materials;
    // Custom content: <map folder>/zone_source. zone_source/xmodels/**/*.xmodel_export compile into
    // XModels (asset name = file stem), textures come from zone_source/images/** (png/tga, embedded)
    // or, failing that, stream from the game's IWDs by name. Place them with script_model
    // entities ("model" key); misc_model entities using them become script_models.
    std::string zoneSourceDir;
    // The map's own script (maps/[mp/]<map>.gsc source). Empty: the generated minimal one
    // (mapScriptSource). Editor and CLI read it from <map>.gsc next to the .map (mapScriptPath).
    std::string mapScript;
};


// zone_source next to a .map.
std::string zoneSourcePath(const std::string& mapPath);
// Where Compile / Compile & Run write a map's <map>.ff + <map>.volumetric:
// <game>/redux/usermaps/<map>/ (iw4-redux's map loader finds maps there and in zone/english).
std::string userMapFolder(const std::string& gameDir, const std::string& mapName);

// zone_source/fx/**/*.efx (IW EffectsEd text, see zone/efx.h) -> FxEffectDef assets named by their
// path under fx/ without the extension ("fx/muzzleflashes/my_flash.efx" -> "muzzleflashes/my_flash"),
// preceded by the sprite materials they need from zone_source (images/**/<material>.png/.tga,
// optional settings in fx/**/<material>.txt, e.g. fx/materials/). Materials not in zone_source are
// by-name references (common.ff's resolve; their atlas sizes are read from the game's common zone).
struct ZoneSourceEffects {
    std::vector<ZoneAsset> assets;
    std::map<std::string, bool> looping;  // effect -> has looping elements
};
ZoneSourceEffects loadZoneSourceEffects(const std::string& zoneSourceDir, const std::string& gameDir, const std::string& cacheDir,
                                        MapTarget target, std::vector<std::string>& warnings);
// The editor's effect preview: a sprite material's blend mode, atlas and texture, found the way the
// compiler finds it (zone_source, then the game's common zone by name, then Black Ops). `stock`:
// only the game has it (no pixels here; the editor loads its image from the game like any material).
struct FxPreviewMaterial {
    bool found = false, stock = false, additive = true;
    int rows = 1, cols = 1, width = 0, height = 0;
    uint32_t format = 0;          // D3DFORMAT: A8R8G8B8 (BGRA bytes) or DXT1/3/5 FourCC
    std::vector<uint8_t> pixels;  // top level only
};
class FxPreviewMaterials {
public:
    FxPreviewMaterials(const std::string& zoneSourceDir, const std::string& gameDir, const std::string& cacheDir);
    ~FxPreviewMaterials();
    const FxPreviewMaterial& get(const std::string& name);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
// fx_origin entities -> the generated map fx script. Keys: "fx" effect name, "angles", "delay"
// (one-shot effects: repeat every `delay` seconds, 0 = play once), and for dynamic effects:
//   targetname  names the effect's group: `level notify("<name>")` starts it, `level notify("<name>_stop")`
//               stops it (from any script, or from triggers below)
//   (triggers)  a trigger_radius or brush trigger (trigger_multiple...) with "target" = the name
//               starts the group when a player walks in
//               (each entry starts it once); with script_noteworthy "stop" it stops the group instead.
//               A targeted fx_origin, or one with "start_off" "1", waits for its first start.
//   duration    seconds it runs once started, then stops by itself (0 = until stopped)
//   once        "1": can only be started one time
struct FxPlacement {
    std::string effect;
    float origin[3], forward[3], up[3];
    float delay;
    bool looping = true;   // the effect has looping elements (spawnfx) vs one-shot (playfx)
    std::string name;      // targetname ("" = not controllable)
    bool waitStart = false;  // targeted or start_off: wait for the first start
    float duration = 0;
    bool once = false;
    std::vector<std::string> triggers;  // classnames of what targets the group (the script finds them by "target")
};
std::string fxPlacementScript(const std::vector<FxPlacement>& fx);
// Reads the fx_origin entities of a map into placements (see FxPlacement): `looping` says which
// effects have looping elements (one-shot ones default to delay 2 unless dynamic). Also gives
// trigger_radius entities that target an fx group a radius/height when they have none. Brush
// triggers (trigger_multiple... with brushes) work too.
std::vector<FxPlacement> fxPlacements(Document& doc, const std::map<std::string, bool>& looping, std::vector<std::string>* warnings);
std::string injectIntoMain(const std::string& script, const std::string& call);
// maps/<map>_wet.gsc for a map with rain or puddles: level._iw4r_wet (rain, covertop, puddles), read
// by maps\_iw4r_footfx to play water footsteps on wet ground. Called first in the map's main().
std::string wetGroundScript(const light::Volumetric& v);
// zone_source/sounds/**/*.sound (+ the .wav files they name) -> snd_alias_list assets, loaded sounds
// inline (shared across lists through an insert slot). Warnings for unreadable files.
// zone_source/ui/**.menu -> MenuList assets named "ui/<path>" (lowercase), each holding the file's menus.
// Files that don't parse are skipped with their errors in warnings ("menu error: ...").
namespace menus { struct File; }
ZoneAsset buildMenuList(const std::string& name, std::shared_ptr<const menus::File> file);
std::vector<ZoneAsset> loadZoneSourceMenus(const std::string& zoneSourceDir, std::vector<std::string>& warnings);
std::vector<ZoneAsset> loadZoneSourceSounds(const std::string& zoneSourceDir, std::vector<std::string>& warnings);

// Loads every zone_source/xmodels/**/*.xmodel_export (warnings for skipped ones).
// hints: per-model build options by asset name (from loadZoneSourceWeapons).
std::vector<modelbuild::Model> loadZoneSourceModels(const std::string& zoneSourceDir, std::vector<std::string>& warnings,
                                                    const std::map<std::string, modelbuild::BuildOptions>* hints = nullptr);
// misc_model rain cover (light::ModelCover) from the zone_source models; empty if there are none.
light::ModelCover zoneSourceModelCover(const std::string& zoneSourceDir);

// zone_source/weapons/** (IW4 weapon files), with model/anim references resolved to
// zone_source assets, and the build options their models need (hidden tags, zero trans).
struct ZoneSourceWeapons {
    std::vector<weapondef::Weapon> weapons;
    std::map<std::string, modelbuild::BuildOptions> hints;
};
ZoneSourceWeapons loadZoneSourceWeapons(const std::string& zoneSourceDir, std::vector<std::string>& warnings);
// A WeaponCompleteDef asset. hideTags / noteMaps: script string indices (hide tags; notetrack sound
// keys, values, rumble keys, values).
ZoneAsset buildWeapon(const weapondef::Weapon& wd, std::vector<uint16_t> hideTags, std::array<std::vector<uint16_t>, 4> noteMaps);

// zone_source naming rules shared with editors (zonebuild.cpp).
namespace zsrc {
std::string lower(std::string x);
bool isExtraLod(const std::string& lowerStem);  // <stem>_lod1.._lod9
// Every asset type has its own folder: zone_source/<type>/<any sub-folders>/<asset>. The folders:
inline constexpr const char* kWeapons = "weapons";  // IW4 weapon files, asset = file name
inline constexpr const char* kEffects = "fx";       // *.efx, asset = path under fx/ ("env/fire/x"); fx/materials: sprite settings
inline constexpr const char* kModels = "xmodels";   // *.xmodel_export (+ _lodN), asset = file stem
inline constexpr const char* kAnims = "xanims";     // *.xanim_export, asset = file stem
inline constexpr const char* kImages = "images";    // *.png / *.tga, by file name
inline constexpr const char* kSkies = "skies";      // sky panoramas, asset = file stem
inline constexpr const char* kScripts = "scripts";  // game scripts, by path under scripts/
inline constexpr const char* kSounds = "sounds";    // <alias>.sound (zone/soundalias.h) + the .wav files they load
inline constexpr const char* kAccuracy = "accuracy";  // aivsai/<name>.accu, aivsplayer/<name>.accu: weapon AI accuracy graphs
inline constexpr const char* kTracers = "tracers";  // <name>: "TRACER\material\gfx_tracer\speed\4500..." (weapon tracerType)
inline constexpr const char* kMenus = "ui";  // *.menu -> MenuList "ui/<path under ui/>" (ui/scriptmenus/<name>.menu for precachemenu)
inline constexpr const char* kMaterials = "materials";  // <material>.material: technique set swaps (matdef::Override), asset = file stem
// Files under zone_source/<sub>, in any sub-folder, with extension ext (lowercase, nullptr = any),
// sorted by path. Extra LODs are left out, and so is a later file with an asset name (assetName
// for models/anims, else the file name) already seen: the first path wins.
std::vector<std::filesystem::path> list(const std::string& zoneSourceDir, const char* sub, const char* ext);
std::string assetName(const std::filesystem::path& f);  // stem, lowercase, without _lod0
// A weapon file's model/anim reference -> the zone_source asset it compiles to ("" if none).
std::string resolve(const std::string& ref, const std::vector<std::string>& names);
bool isWeaponFile(const std::filesystem::path& f);  // an IW weapon text file ("WEAPONFILE\...")
std::vector<std::filesystem::path> weaponFiles(const std::string& zoneSourceDir);  // weapons/**
std::vector<std::filesystem::path> effectFiles(const std::string& zoneSourceDir);  // fx/**/*.efx (not fx/materials)
// An effect's asset name: its path under fx/, lowercase, '/' separators, no extension.
std::string effectName(const std::string& zoneSourceDir, const std::filesystem::path& f);
// A file in `files` by file name (any case); empty if none.
std::filesystem::path findFile(const std::vector<std::filesystem::path>& files, const std::string& fileName);
bool isImageFile(const std::filesystem::path& f);  // .png / .tga
// A weapon's accuracy graph file: zone_source/accuracy/<aivsai|aivsplayer>/<name> (graph 0 / 1), with
// ".accu" added when the name has no extension. Empty if it isn't there.
std::filesystem::path accuracyGraphFile(const std::string& zoneSourceDir, int graph, const std::string& name);
// A model material's texture: images/** first, then beside the models (xmodels/**), by the exported
// texture's file name, then <stem>.png/.tga, then the same without a t5_/t6_/t7_ prefix (stem = the
// texture's, else the material name). Empty if none.
std::filesystem::path findTexture(const std::string& zoneSourceDir, const std::string& texture, const std::string& material);
// A material's zone_source name: lowercase, without the "mc/" / "wc/" asset prefix.
std::string materialName(const std::string& assetOrExportName);
// zone_source/materials/**/*.material by material name (unreadable ones are reported in warnings).
std::map<std::string, matdef::Override> materialOverrides(const std::string& zoneSourceDir, std::vector<std::string>* warnings);
// Applies overrides to the library's mc/<name> and wc/<name> definitions (matdef::applyTechset).
void applyMaterialOverrides(matdef::Library& lib, const std::map<std::string, matdef::Override>& overrides,
                            std::vector<std::string>* warnings);
// The stock model material the compiler embeds for an exported material name (nullptr: none, the
// model gets a custom colour-only material), and that custom material's stock template.
const matdef::Def* stockModelMaterial(const matdef::Library& lib, const std::string& exportedName);
const matdef::Def* customMaterialTemplate(const matdef::Library& lib);
}  // namespace zsrc

// The custom map script that goes with a .map: same folder and name, ".gsc" extension.
std::string mapScriptPath(const std::string& mapPath);
// Reads mapScriptPath(mapPath) into out; false (out empty) if there is no such file.
bool readMapScript(const std::string& mapPath, std::string& out);
bool compileMapToFastfile(const Document& doc, const std::string& mapName,
                          std::vector<uint8_t>& fastfileOut, std::string& error,
                          MapTarget target = MapTarget::MP, const CompileOptions& options = {});
