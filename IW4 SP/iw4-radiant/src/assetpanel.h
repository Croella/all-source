#pragma once
#include <windows.h>
#include <d3d11.h>
#include <atomic>
#include <cstdlib>
#include <future>
#include <mutex>
#include <memory>
#include <set>
#include <string>
#include "assetmanager.h"
#include "zone/zoneexport.h"

// What the Asset Manager window needs from the program hosting it (Mod Tools or Radiant).
// Everything editor-specific is optional: Mod Tools has no map open, so it leaves those alone.
class AssetHost {
public:
    virtual ~AssetHost() = default;
    virtual void log(const std::string& text) = 0;
    virtual HWND window() = 0;
    // A rendered preview of a zone_source model / an image file (nullptr = none or not ready).
    virtual ID3D11ShaderResourceView* modelThumbnail(const std::string& model, int size, float yawDeg) = 0;
    virtual ID3D11ShaderResourceView* imageTexture(const std::string& path) = 0;
    virtual void reloadPreview() {}  // zone_source models / images changed on disk
    // The game folder (stock zones and IWDs for "Export from game").
    virtual std::string gameDir() { return "C:\\Program Files (x86)\\Steam\\steamapps\\common\\Call of Duty Modern Warfare 2"; }
    // Where materialdefs.bin (the material library) lives.
    virtual std::string cacheDir() {
        const char* la = std::getenv("LOCALAPPDATA");
        return la ? std::string(la) + "\\iw4-radiant" : std::string();
    }
    // Map editing (Radiant only).
    virtual bool isEditor() const { return false; }
    virtual void placeModel(const std::string&) {}
    virtual int selectedEntityCount() { return 0; }
    virtual void useModelOnSelection(const std::string&) {}
    virtual int entitiesUsingModel(const std::string&) { return 0; }
    virtual void renameEntityModels(const std::string&, const std::string&) {}
};

// The Asset Manager window: a zone_source folder by kind with details, cross-references, problems,
// a weapon-file editor and file operations (assetmanager.h does the work).
class AssetPanel {
public:
    explicit AssetPanel(AssetHost& h) : host(h) {}
    // The zone_source folder to manage ("" = none); a change rescans.
    void setRoot(const std::string& zoneSourceDir, const char* noRootMessage = nullptr);
    const std::string& root() const { return rootDir; }
    // Draws the window (p_open: close button, nullptr = none). Call every frame while shown.
    void draw(const char* title, bool* open);
    void rescan();          // index now, analysis on a worker thread
    void poll();            // picks up a finished analysis (call every frame, shown or not)
    void select(const std::string& name);  // any kind; waits for the analysis (command line, tests)
    // Opens "Export from game" with a zone loading ("mp_rust.ff") and/or a name in its all-zones search.
    void openGameExport(const std::string& zone, const std::string& search);
    bool hasUnsavedChanges() const { return weaponDirty; }
    bool saveOrDiscard();   // asks about unsaved weapon edits; false = cancelled

private:
    void afterChange(bool previewToo);
    bool selectAsset(assetman::Kind k, const std::string& name);
    void drawTree();
    void drawDetails();
    void drawProblems();
    void drawWeaponEditor(const assetman::Asset& a);
    void drawMaterial(const assetman::Asset& a);
    void drawMenu(const assetman::Asset& a);
    void startAnalysis();
    void drawPopups();
    void importFiles();
    // "Export from game": stock weapons (with their models, anims, textures, sounds) out of the
    // game's zone files into zone_source (zone/zoneexport.h). Zones load on a worker thread.
    void drawGameExport();
    // Any game zone (singleplayer, multiplayer, shared): browse one zone's assets by type, or find
    // assets by name in every zone (zexport::Catalog), and export the ticked ones.
    struct GameZones {
        zexport::Zone main, base, common;
        bool hasBase = false, hasCommon = false;
        std::vector<zexport::AssetRef> assets;  // by type, then name
        std::string error;
    };
    struct ExportPick {
        std::string zone;  // file name in <game>/zone/english
        uint32_t type = 0;
        std::string name;
        bool operator<(const ExportPick& o) const {
            return zone != o.zone ? zone < o.zone : type != o.type ? type < o.type : name < o.name;
        }
    };
    struct CatalogProgress {
        std::atomic<size_t> done{0}, total{0};
        std::atomic<bool> cancel{false};
        std::mutex m;
        std::string zone;
    };
    void drawZoneBrowser(bool busy);
    void drawCatalogSearch(bool busy);
    void startGameExport(std::vector<ExportPick> picks);
    void loadGameZone(int index);
    std::string pendingZone;    // openGameExport: load once the zone list exists
    bool pendingFindTab = false;
    void deleteAsset(const assetman::Asset& a);

    AssetHost& host;
    std::string rootDir, noRoot = "No zone_source folder.";
    assetman::Index index;
    std::shared_ptr<const assetman::Analysis> analysis;
    std::future<std::shared_ptr<assetman::Analysis>> job;
    bool rescanPending = false;
    assetman::Kind selKind = assetman::Kind::Weapon;
    std::string selName;  // "" = none
    bool showProblems = false, showInfo = false;
    char filter[64] = "";
    assetman::WeaponFile weaponEdit;
    std::string weaponEditName;  // the weapon weaponEdit holds
    bool weaponDirty = false;
    char weaponKeyFilter[64] = "";
    char weaponNewKey[64] = "", weaponNewValue[256] = "";
    std::string matPick, matPickFor;  // the technique set being picked, and for which material
    char matFilter[64] = "";
    enum class Popup { None, Rename, Duplicate, NewWeapon, NewMenu };
    Popup popup = Popup::None;
    char popupName[64] = "";
    bool updateRefs = true;
    std::string popupError;
    int assignWeapon = 0, assignSlot = 1, newGun = -1, newWorld = -1;
    bool exportOpen = false;
    std::vector<std::string> gameZoneFiles;
    int gameZoneSel = -1;
    char gameZoneFilter[64] = "";
    std::shared_ptr<GameZones> gameZones;
    std::future<std::shared_ptr<GameZones>> gameZoneJob;
    std::set<ExportPick> exportPick, findPick;  // the zone browser's / the all-zones search's ticks
    int exportType = -1, findType = -1;        // type filter (-1 = all)
    bool exportableOnly = true, exportOverwrite = false;
    char exportFilter[96] = "", findFilter[96] = "";
    std::shared_ptr<const zexport::Catalog> catalog;
    std::future<std::shared_ptr<zexport::Catalog>> catalogJob;
    std::shared_ptr<CatalogProgress> catalogProgress;
    std::map<uint32_t, size_t> catalogCounts;  // assets per type in the catalog
    bool catalogPartial = false;               // indexing was cancelled
    std::vector<size_t> findResults;  // catalog entries matching the search
    std::string findKey;              // the search findResults is for
    std::string findSorted;           // the search findResults was last sorted for
    bool findTruncated = false;
    int menuPreview = 0;           // which menu of the selected .menu file the preview shows
    bool menuPreviewHidden = true;  // also draw items that start hidden
    std::future<std::vector<std::string>> exportJob;  // report lines
};
