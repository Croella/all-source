#pragma once
#include <imgui.h>
#include <array>
#include <atomic>
#include <map>
#include <chrono>
#include <deque>
#include <future>
#include <set>
#include <memory>
#include <thread>
#include <mutex>
#include <string>
#include <vector>
#include "assets.h"
#include "assetpanel.h"
#include "modelpreview.h"
#include "document.h"
#include "brushshapes.h"
#include "terrain.h"
#include "renderer.h"
#include "zone/zonebuild.h"
#include "light/lightbake.h"

// One orthographic view. u and v are world axes mapped to screen right and up.
struct GridView {
    const char* title;
    int u, v, w;
    double centerU = 0, centerV = 0;
    double zoom = 0.5;  // pixels per world unit
};

class App : public AssetHost {
public:
    void init(ID3D11Device* device, ID3D11DeviceContext* context, const std::string& gamePath);
    void shutdown();
    void frame();  // builds the UI for one frame
    std::string focusWindow;  // --focus: window/tab brought to the front once the layout exists

    bool confirmDiscard();  // asks about unsaved changes; false means cancel
    bool openMap(const std::string& path);
    bool importFastfileMap(const std::string& path);  // File > Import Map from .ff
    bool importLiveModels();  // File > Import Models from Running Game (reads the running iw4sp.exe's memory)
    bool importLiveEntities();  // File > Import > Models from Running Game as Entities: misc_models saved to the .map
    void loadEntityModels();  // File > Load Entity Models from Running Game: misc_model etc. by name
    void frameAll();  // camera + grid views fit the whole map
    void buildDemo();
    void selectAll();
    void bakeLightingNow();
    void openAssetManager(const std::string& select);  // --assets: shows it, selects that asset (any kind)  // bakes and waits (command line --bake)

    HWND hwnd = nullptr;
    Renderer renderer;
    Document doc;

    // Screen positions of widgets from the last frame, for the scripted UI test.
    struct ViewRect {
        ImVec2 pos, size;
    };
    ImVec2 gridToScreen(int view, double u, double v) const;
    friend class UiTest;  // the scripted UI test reads tool state (pen points, ...)
    ViewRect cameraRect;
    ImVec2 thumbCenters[2];
    FlyCamera camera;
    double gridSize = 16;

private:
    enum class DragMode { None, Create, Move, Resize };
    struct DragBase {
        Sel sel;
        Brush brush;
        Vec3 origin;
    };

    void log(const std::string& text) override;
    // AssetHost (the shared Asset Manager window, assetpanel.h)
    HWND window() override { return hwnd; }
    ID3D11ShaderResourceView* modelThumbnail(const std::string& model, int size, float yawDeg) override;
    ID3D11ShaderResourceView* imageTexture(const std::string& path) override;
    void reloadPreview() override { loadZoneSourcePreview(); }
    std::string gameDir() override { return gameInput; }
    bool isEditor() const override { return true; }
    void placeModel(const std::string& model) override { placeModelAtCamera(model); }
    int selectedEntityCount() override;
    void useModelOnSelection(const std::string& model) override;
    int entitiesUsingModel(const std::string& model) override;
    void renameEntityModels(const std::string& from, const std::string& to) override;
    void drawMenu();
    void drawDockspace();
    void drawGrid(GridView& view, int index);
    void drawCamera();
    void drawInspector();
    // Inspector sections: a material's stock definition / collision / surface type, and a model
    // entity's source, mesh and placement.
    void drawMaterialInfo(const std::string& material);
    void drawModelInfo(const Entity& e);
    std::string inspectMaterial;  // which of the selection's materials the Material section shows
    struct ZoneSourceModelInfo {
        std::string path;  // zone_source xmodel_export, "" if none
        int bones = -1, verts = -1, faces = -1, objects = -1;
        std::vector<std::pair<std::string, std::string>> materials;  // name, colour map
        double checked = 0;  // ImGui time of the last look (re-checked every few seconds)
    };
    std::map<std::string, ZoneSourceModelInfo> zsModelInfo;
    void drawTextures();
    void drawModelBrowser();  // "Models": zone_source xmodels as thumbnails; click/drag to place
    void drawToolbar();       // the button bar under the menu: converters + shaped brushes
    void convertTgaToPng();   // zone_source/**/*.tga -> .png next to them
    void convertSkeletons();  // zone_source/xmodels: BO1 / CoD4 skeletons -> IW4 (skeleton::convertForIw4)
    void addShape(int shape); // shapes::Shape, fitted to the selected brushes (replacing them) or at the camera
    shapes::Params shapeParams;
    // Pen tool: click points in a grid view; Enter / clicking the first point extrudes the outline
    // through the work area's depth (convex pieces, see shapes::fromOutline).
    // Terrain (terrain.h): the Terrain panel, sculpting in the camera / top view while terrainSculpt.
    void drawTerrainPanel();
    int activeTerrain();
    void drawTerrainPaint(int te, terrain::Field& f);  // the "Paint by slope" section                         // entity index of the terrain being edited, or -1
    bool terrainRayHit(const Vec3& dir, double& x, double& y);  // camera ray vs the active terrain
    void terrainStrokeAt(double x, double y);    // one sculpt step (starts a stroke on the first)
    void endTerrainStroke();
    bool terrainSculpt = false, terrainStroking = false;
    int terrainEnt = -1;
    terrain::Field terrainField;                 // the active field during a stroke
    terrain::Stroke terrainBrush;
    int terrainNew[2] = {32, 32};
    float terrainCell = 64, terrainDepth = 64, terrainMountain = 768;
    int terrainOctaves = 5;
    unsigned terrainSeed = 1;
    double terrainCursor[2] = {0, 0};
    bool terrainCursorValid = false;
    bool penActive = false;
    int penView = -1;
    std::vector<shapes::Point2> penPoints;
    void finishPen();
    bool deleteTgaAfterConvert = false;
    void placeModel(const std::string& model, const Vec3& at);
    void placeModelAtCamera(const std::string& model);  // where the camera looks (grid-snapped)

    // Asset Manager (View > Asset Manager, F4): the shared window (assetpanel.h) on this map's zone_source.
    AssetPanel assetPanel{*this};
    bool showAssets = false;
    bool assetsShown = false;
    int focusAssets = 0;  // last frame's showAssets (docks it on opening)
    unsigned dockId = 0;       // the main dockspace (ImGuiID)
    std::set<std::string> imageTextures;  // image files registered with the renderer (imageTexture)
    bool cameraRayHit(const Vec3& dir, Vec3& hit);  // nearest brush along a camera ray
    void drawConsole();
    void drawSettings();
    void handleShortcuts();

    // Move / rotate / scale (transformtool.cpp), Blender style, for brushes and point entities:
    // G / R / S over any view (X/Y/Z constrain, Shift+X/Y/Z = the other two, type a value, Ctrl =
    // no snapping, LMB / Enter confirm, RMB / Esc cancel), Shift+D duplicates and grabs, and a
    // gizmo in the camera view (toolbar: Off / Move / Rotate / Scale).
public:
    enum class XformOp { None, Move, Rotate, Scale };
    struct ViewProj {  // screen <-> world for the camera (view -1) or a grid view (0..2)
        bool ok = false, ortho = false;
        ImVec2 pos, size;
        Vec3 eye, f, r, u;
        double ys = 1, aspect = 1;
        int au = 0, av = 1, aw = 2;
        double cu = 0, cv = 0, zoom = 1;
        bool toScreen(const Vec3& p, ImVec2& out) const;
        void ray(ImVec2 s, const Vec3& pivot, Vec3& o, Vec3& d) const;
        Vec3 viewDir() const;  // into the screen
        double worldPerPixel(const Vec3& at) const;
        bool contains(ImVec2 p) const { return p.x >= pos.x && p.y >= pos.y && p.x < pos.x + size.x && p.y < pos.y + size.y; }
    };

private:
    struct XformBase {
        Sel sel;
        Brush brush;
        Entity ent;
    };
    struct XformState {
        XformOp op = XformOp::None;
        bool modal = false;  // G/R/S from the keyboard; else a gizmo handle drag (ends on release)
        int view = -1;
        bool mask[3] = {true, true, true};
        int constraint = 0;  // 0 free, 1 axis, 2 plane (mask holds which)
        int handle = -1;
        Vec3 pivot;
        AABB startBounds;
        ImVec2 startMouse;
        double angle = 0, lastAngle = 0;
        bool angleInit = false;
        std::string typed;
        bool changed = false;  // an undo step was pushed
        bool cloned = false;   // Shift+D / Shift-drag: the copies were made by this transform
        std::vector<XformBase> bases;
    } xf;
    int gizmoMode = 1;  // 0 off, 1 move, 2 rotate, 3 scale
    int gizmoHot = -1;  // the handle under the cursor in the camera view
    int xformEndFrame = -100;
    bool rmbBlocked = false;  // RMB cancelled a transform: no camera look / context menu until released
    bool xformBusy() const;
    ViewProj viewProj(int view) const;
    int hoveredView() const;  // -1 camera, 0..2 grid, -2 none
    void beginXform(XformOp op, bool modal, int view, int handle);
    void updateXform();      // every frame, before the shortcuts and views
    bool applyXform();
    void cancelXform();
    void restoreXformBases();
    void commitXform();
    void drawGizmo(ImDrawList* dl, const ViewProj& vp);
    int gizmoHit(const ViewProj& vp, ImVec2 mouse);
    void drawXformOverlay();
    Sel pickInCamera(const Vec3& origin, const Vec3& dir);  // nearest brush or point entity
    FaceSel pickFaceInCamera(const Vec3& origin, const Vec3& dir);  // nearest brush face (ent -1: none)
    void drawSelectedFaces(ImDrawList* dl, const ViewProj& vp);
    void drawFaceSection();  // Inspector: the selected faces' material and texture

    void newMap();
    void openDialog();
    void save(bool forceDialog);
    // Maps compile for singleplayer (iw4sp) only.
    // Both compile into the open map's folder (maps/<map>/<map>.ff + .volumetric), saving it first.
    void compileToFile();  // Build > Compile (F7): compile, loader-check, write
    bool saveForCompile();
    std::string compileFolder(const std::string& mapName) const;  // <game>/redux/usermaps/<map>
    std::string writeCompiledMap(const std::string& mapName, const std::vector<uint8_t>& ff, const char* title);
    void compileAndRun();  // Build > Compile & Run (F5): save, compile, deploy, launch iw4sp
    bool compileCurrentMap(const std::string& mapName, std::vector<uint8_t>& ff, std::string& err);
    void dumpDialog();     // Tools > Dump Fast File: inflate + report + extracted files
    void importDialog();
    void refreshMaterials();
    void pickInGrid(const GridView& view, double u, double v, bool additive);
    void applyDrag(const GridView& view, double u, double v);
    void endDrag();
    void cloneSelection();
    void hollowSelection();
    void deleteSelection();
    void applyMaterial(const std::string& name);

    // Prefabs (prefab.h): clicks select a whole prefab; Alt+click, or prefabParts, picks one part.
    bool prefabParts = false;
    bool pickParts() const { return prefabParts != ImGui::GetIO().KeyAlt; }
    void groupPrefab();                    // Ctrl+G: the selection becomes a prefab (or joins the selected one)
    void ungroupPrefabs();                 // Ctrl+Shift+G: the selected prefabs go back to loose parts
    void drawPrefabSection();              // Inspector: name, parts, scripting, save
    void drawPrefabMenu();                 // Edit > Prefab
    void savePrefabDialog(const std::string& name);
    void insertPrefabDialog();
    std::string prefabsDir() const;        // maps/prefabs
    struct PrefabBox {
        AABB box;
        bool selected = false;
    };
    std::map<std::string, PrefabBox> prefabBoxes;  // outlines in the grid views, rebuilt per doc.revision
    uint64_t prefabBoxRevision = 0;
    char prefabNameBuf[64] = "";
    std::string prefabNameFor;  // the prefab prefabNameBuf was filled from

    // Lighting (F9): bakes on a worker thread; the result drives the 3D preview and is reused by
    // compiles while the map's lighting inputs are unchanged.
    void startBake();
    void pollBake();          // picks up a finished bake (called every frame)
    void waitForBake();       // blocks until a running bake finishes
    uint64_t currentSceneHash();
    bool bakeUpToDate();
    void addLightAtCamera(bool flicker = false);
    Sel addLight(const Vec3& at, bool flicker);  // a light with default keys, selected (undoable)
    void refreshUnlitMaterials();  // fills lightSettings.unlitMaterials from the map's materials
    void editMapScript();          // Map > Edit Map Script: <map>.gsc next to the .map
    void loadZoneSourcePreview();  // starts it; pollZoneSourcePreview applies it when parsed
    void pollZoneSourcePreview();
    modelpreview::AsyncLoader previewLoader;  // zone_source/xmodels -> model preview library


    AssetDb assets;
    std::string gameInput, cacheDir;
    std::string lastDumpPath, lastImportPath;
    live::LiveModelLibrary liveModels;  // XModels read from the running game, drawn on their entities
    // Model-space triangles of liveModels entries for the rain-shelter map (see modelCover).
    std::map<std::string, std::pair<std::shared_ptr<const live::LiveModel>, std::vector<std::array<Vec3, 3>>>> coverMeshes;
    light::ModelCover modelCover();
    // zone_source models for the Models browser (filled by loadZoneSourcePreview).
    using BrowserModel = modelpreview::ModelInfo;
    std::vector<BrowserModel> browserModels;
    std::string currentModel;
    char modelFilter[64] = "";
    float modelThumbSize = 112;

    GridView views[3] = {{"Top (XY)", 0, 1, 2}, {"Front (XZ)", 0, 2, 1}, {"Side (YZ)", 1, 2, 0}};
    ViewRect gridRects[3];
    double camSpeed = 400;
    Vec3 workMin{0, 0, 0}, workMax{128, 128, 128};
    std::string currentMaterial = "caulk";

    DragMode dragMode = DragMode::None;
    int dragView = -1;
    double dragStartU = 0, dragStartV = 0;
    int resizeU = 0, resizeV = 0;
    AABB dragBox;
    bool dragMoved = false;
    std::vector<DragBase> dragBase;
    Sel createdBrush;
    double contextU = 0, contextV = 0, contextW = 0;

    uint64_t meshRevision = 0;
    // Live effect preview (fxpreview.h): starts after a lighting bake or a compile, View > Effects Preview.
    fxpreview::Preview fxPreview;
    bool showEffects = false;
    uint64_t fxRevision = 0;
    void startFxPreview(const char* why);
    void updateFxPreview();
    uint64_t materialsSeen = 0;
    std::vector<MaterialEntry> materials;
    std::vector<int> filtered;
    char filterText[64] = "";
    bool worldOnly = true;
    bool filterDirty = true;
    float thumbSize = 96;

    std::mutex logMutex;
    std::deque<std::string> logLines;
    bool logScroll = false;
    bool showSettings = false;
    light::Settings lightSettings;
    std::shared_ptr<const light::Bake> bakeResult;  // last finished bake (preview + compile)
    std::shared_ptr<light::Bake> bakeOut;           // the one being baked
    light::Progress bakeProgress;
    std::thread bakeThread;
    std::atomic<bool> bakeFinished{false};
    bool bakeOk = false;
    std::string bakeError;
    std::chrono::steady_clock::time_point bakeStarted;
    uint64_t hashRevision = 0, hashValue = 0;  // currentSceneHash cache
    bool firstFrame = true;
    char newKey[64] = "", newValue[128] = "";
};
