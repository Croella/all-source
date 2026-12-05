// iw4r_zone: command-line utilities for unsigned IW4 fastfiles.
//
//   iw4r_zone info <in.ff>            header, prefix bytes, inflated size, string/asset counts
//   iw4r_zone rebuild <in.ff> <out.ff>   read then re-write, verifying the payload round-trips
//   iw4r_zone compile <map.map> <out.ff> compile a map, then verify it with the loader simulator
//   iw4r_zone verify <in.ff>             load a zone through the offline port of the game loader
//   iw4r_zone dump <in.ff> [out-dir]     inflated zone + report.txt + extracted rawfiles/entities
//
// rebuild never touches the input or any game file; it writes only <out.ff>, so it's safe to
// point at a copy of a zone and compare the result, or drop the rebuilt file in to test loading.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
#include "fastfile.h"
#include "mapio.h"
#include "zone/iw4.h"
#include "zone/zonebuild.h"
#include "light/lightbake.h"
#include <chrono>
#include "zone/mapimport.h"
#include "live/liveimport.h"
#include "zone/zonedump.h"
#include "zone/zonesim.h"
#include "zone/zoneexport.h"
#include "zone/matdefs.h"
#include "zone/efx.h"
#include "zone/menus.h"
#include "brush.h"
#include <map>

namespace {
bool readFile(const std::string& path, std::vector<uint8_t>& out) {
    std::ifstream f(path, std::ios::binary | std::ios::ate);
    if (!f) return false;
    out.resize(static_cast<size_t>(f.tellg()));
    f.seekg(0);
    return out.empty() || static_cast<bool>(f.read(reinterpret_cast<char*>(out.data()), out.size()));
}

bool writeFile(const std::string& path, const std::vector<uint8_t>& data) {
    std::ofstream f(path, std::ios::binary | std::ios::trunc);
    if (!f) return false;
    f.write(reinterpret_cast<const char*>(data.data()), data.size());
    return static_cast<bool>(f);
}

std::string prefixHex(const uint8_t p[9]) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%02x %02x %02x %02x %02x %02x %02x %02x %02x", p[0], p[1], p[2], p[3], p[4],
                  p[5], p[6], p[7], p[8]);
    return buf;
}

int info(const std::string& path) {
    std::vector<uint8_t> file;
    if (!readFile(path, file)) {
        std::printf("error: can't read %s\n", path.c_str());
        return 1;
    }
    FastfileKind kind = classifyFastfile(file.data(), file.size());
    const char* kindName = kind == FastfileKind::Unsigned ? "unsigned (IWffu100)"
                           : kind == FastfileKind::Signed ? "signed (IWffs100)"
                                                          : "not a fastfile";
    std::printf("file:      %s\n", path.c_str());
    std::printf("size:      %zu bytes\n", file.size());
    std::printf("kind:      %s\n", kindName);
    if (kind != FastfileKind::Unsigned && kind != FastfileKind::Signed) return 1;

    Fastfile ff;
    std::string err;
    if (!readFastfile(file, ff, err)) {
        std::printf("read failed: %s\n", err.c_str());
        return 1;
    }
    std::printf("prefix[9]: %s\n", prefixHex(ff.prefix).c_str());
    std::printf("inflated:  %zu bytes\n", ff.zone.size());
    ZoneHeader h;
    if (readZoneHeader(ff.zone, h))
        std::printf("zone:      %u strings, %u assets\n", h.stringCount, h.assetCount);
    else
        std::printf("zone:      header didn't validate (unexpected layout)\n");
    return 0;
}

int rebuild(const std::string& in, const std::string& out) {
    std::vector<uint8_t> file;
    if (!readFile(in, file)) {
        std::printf("error: can't read %s\n", in.c_str());
        return 1;
    }
    Fastfile ff;
    std::string err;
    if (!readFastfile(file, ff, err)) {
        std::printf("read failed: %s\n", err.c_str());
        return 1;
    }
    std::vector<uint8_t> rebuilt;
    if (!writeFastfile(ff, rebuilt, err)) {
        std::printf("write failed: %s\n", err.c_str());
        return 1;
    }
    // Verify the payload survives a full read/write/read cycle before trusting the file.
    Fastfile back;
    if (!readFastfile(rebuilt, back, err)) {
        std::printf("verify failed: rebuilt file won't read back: %s\n", err.c_str());
        return 1;
    }
    if (back.zone != ff.zone) {
        std::printf("verify FAILED: inflated payload differs after round-trip\n");
        return 2;
    }
    bool prefixKept = std::equal(ff.prefix, ff.prefix + 9, back.prefix);
    if (!writeFile(out, rebuilt)) {
        std::printf("error: can't write %s\n", out.c_str());
        return 1;
    }
    std::printf("rebuilt %s -> %s\n", in.c_str(), out.c_str());
    std::printf("  payload: %zu bytes, identical after round-trip: yes\n", ff.zone.size());
    std::printf("  prefix preserved: %s\n", prefixKept ? "yes" : "no");
    std::printf("  size: %zu -> %zu bytes (recompressed)\n", file.size(), rebuilt.size());
    return 0;
}
// Loads the inflated zone the way the game does and prints what came out.
bool verifyZone(const std::vector<uint8_t>& zoneImage) {
    zone::SimulatedZone sim;
    std::string err;
    if (!zone::simulateLoad(zoneImage, sim, err)) {
        std::printf("  loader simulation FAILED: %s\n", err.c_str());
        return false;
    }
    std::printf("  loader simulation: ok, %zu assets\n%s", sim.assets.size(), zone::describeSimulatedZone(sim).c_str());
    return true;
}

// Bakes the map and writes the compiled lighting data as raw files for pictures (tools/lightviz.py):
// each lightmap page (secondary = T over B, BGRA; primary = L8 mask), each reflection probe (the
// stock cube bytes), light grid samples on a line through the map, and info.txt (atlas, pages,
// faces with their rect / page / primary light / tangent frame).
int lightViz(const std::string& mapPath, const std::string& outDir, const char* luxel, const char* pages) {
    Document doc;
    std::string err;
    if (!loadMap(mapPath, doc, err)) {
        std::printf("map load failed: %s\n", err.c_str());
        return 1;
    }
    light::Settings s;
    if (luxel) s.luxelSize = std::atof(luxel);
    if (pages) s.maxPages = std::atoi(pages);
    light::Bake b;
    if (!light::bake(doc, s, b, err)) {
        std::printf("bake failed: %s\n", err.c_str());
        return 1;
    }
    gfx::GfxWorldData gw;
    if (!gfx::buildGfxWorldData(doc, gw, err, &b, true, nullptr)) {
        std::printf("gfx world failed: %s\n", err.c_str());
        return 1;
    }
    namespace fs = std::filesystem;
    fs::create_directories(outDir);
    auto raw = [&](const std::string& name, const std::vector<uint8_t>& data) {
        std::ofstream(fs::path(outDir) / name, std::ios::binary).write(reinterpret_cast<const char*>(data.data()),
                                                                        static_cast<std::streamsize>(data.size()));
    };
    std::ofstream info(fs::path(outDir) / "info.txt");
    info << "atlas " << b.width << " " << b.height << " luxel " << b.luxelSize << " device " << b.device << "\n";
    info << "sun " << b.env.sunDir.x << " " << b.env.sunDir.y << " " << b.env.sunDir.z << " hasSun " << b.env.hasSun << "\n";
    for (size_t p = 0; p < gw.lightmapPrimaries.size(); p++) {
        raw("page" + std::to_string(p) + "_secondary.bin", gw.lightmapSecondaries[p].pixels);
        raw("page" + std::to_string(p) + "_primary.bin", gw.lightmapPrimaries[p].pixels);
        info << "page " << p << " " << gw.lightmapSecondaries[p].width << " " << gw.lightmapSecondaries[p].height / 2 << "\n";
    }
    for (size_t i = 0; i < gw.reflectionProbes.size(); i++) {
        raw("probe" + std::to_string(i) + ".bin", gw.reflectionProbes[i].pixels);
        info << "probe " << i << " " << gw.probeOrigins[i][0] << " " << gw.probeOrigins[i][1] << " " << gw.probeOrigins[i][2] << " "
             << gw.reflectionProbes[i].width << "\n";
    }
    for (size_t i = 0; i < b.primaries.size(); i++)
        info << "primarylight " << i << " " << b.primaries[i].origin.x << " " << b.primaries[i].origin.y << " " << b.primaries[i].origin.z << "\n";
    for (const Brush& br : doc.ents[0].brushes) {
        Brush bb = br;
        if (!bb.rebuild()) continue;
        for (const Face& f : bb.faces) {
            const light::FaceMap* m = b.find(f);
            if (!m) continue;
            const Vec3 t = gfx::texGradientOf(f), bn = cross(f.normal, t) * gfx::binormalSignOf(f);
            info << "face " << m->x << " " << m->y << " " << m->w << " " << m->h << " page " << m->page << " primary " << m->primary
                 << " n " << f.normal.x << " " << f.normal.y << " " << f.normal.z << " t " << t.x << " " << t.y << " " << t.z << " b " << bn.x
                 << " " << bn.y << " " << bn.z << " axes " << m->axisU << " " << m->axisV << " min " << m->minU << " " << m->minV << " d " << f.dist
                 << "\n";
        }
    }
    // Grid samples at the points listed in the map's "info_null" entities named "viz" (else none).
    std::vector<Vec3> pts;
    for (const Entity& e : doc.ents) {
        const std::string* tn = e.find("targetname");
        Vec3 o;
        if (tn && *tn == "viz" && e.origin(o)) pts.push_back(o);
    }
    const std::vector<light::GridSample> gs = light::sampleGrid(b, pts);
    const auto& gd = light::gridDirections();
    for (size_t i = 0; i < gs.size(); i++) {
        info << "grid " << pts[i].x << " " << pts[i].y << " " << pts[i].z << " primary " << gs[i].primary;
        for (size_t k = 0; k < 56; k++) info << " " << gs[i].dir[k].x << " " << gs[i].dir[k].y << " " << gs[i].dir[k].z;
        info << "\n";
    }
    for (size_t k = 0; k < 56; k++) info << "griddir " << gd[k].x << " " << gd[k].y << " " << gd[k].z << "\n";
    std::printf("wrote %s: %zu page(s), %zu probe(s), %zu primary light(s), %zu grid point(s)\n", outDir.c_str(), gw.lightmapPrimaries.size(),
                gw.reflectionProbes.size(), b.primaries.size(), gs.size());
    return 0;
}

// Bakes the map on the CPU and on the GPU and compares them: timings, and how far apart the
// results are (sun mask exactly; light per luxel relative to the CPU's, both noisy).
int bakeBench(const std::string& mapPath, const char* luxel) {
    Document doc;
    std::string err;
    if (!loadMap(mapPath, doc, err)) {
        std::printf("map load failed: %s\n", err.c_str());
        return 1;
    }
    light::Settings s;
    if (luxel) s.luxelSize = std::atof(luxel);
    light::Bake cpu, gpu;
    s.gpu = false;
    auto t0 = std::chrono::steady_clock::now();
    if (!light::bake(doc, s, cpu, err)) {
        std::printf("cpu bake failed: %s\n", err.c_str());
        return 1;
    }
    const double tc = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    s.gpu = true;
    t0 = std::chrono::steady_clock::now();
    if (!light::bake(doc, s, gpu, err)) {
        std::printf("gpu bake failed: %s\n", err.c_str());
        return 1;
    }
    const double tg = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::printf("atlas %dx%d at %g units/luxel, %zu faces\n", cpu.width, cpu.height, cpu.luxelSize, cpu.faces.size());
    std::printf("cpu: %.2fs on %s\n", tc, cpu.device.c_str());
    std::printf("gpu: %.2fs on %s%s%s\n", tg, gpu.device.c_str(), gpu.gpuNote.empty() ? "" : " - GPU not used: ", gpu.gpuNote.c_str());
    if (gpu.width != cpu.width || gpu.height != cpu.height || gpu.light.size() != cpu.light.size()) {
        std::printf("FAIL: different atlases\n");
        return 1;
    }
    size_t sunDiff = 0;
    for (size_t i = 0; i < cpu.sunVis.size(); i++) sunDiff += cpu.sunVis[i] != gpu.sunVis[i];
    double sc = 0, sg = 0, sad = 0;
    for (size_t i = 0; i < cpu.light.size(); i++) sc += cpu.light[i], sg += gpu.light[i], sad += std::fabs(cpu.light[i] - gpu.light[i]);
    const double meanRel = sc > 0 ? (sg - sc) / sc : 0, madRel = sc > 0 ? sad / sc : 0;
    std::printf("sun mask: %zu of %zu samples differ (%.3f%%)\n", sunDiff, cpu.sunVis.size(), 100.0 * sunDiff / std::max<size_t>(1, cpu.sunVis.size()));
    std::printf("light: total %+.2f%% vs cpu, mean abs difference %.2f%% of the mean (sampling noise)\n", 100 * meanRel, 100 * madRel);
    std::printf("speed-up: %.1fx\n", tg > 0 ? tc / tg : 0.0);
    return 0;
}

int verify(const std::string& path) {
    std::vector<uint8_t> file;
    if (!readFile(path, file)) {
        std::printf("error: can't read %s\n", path.c_str());
        return 1;
    }
    Fastfile ff;
    std::string err;
    if (!readFastfile(file, ff, err)) {
        std::printf("read failed: %s\n", err.c_str());
        return 1;
    }
    std::printf("verify %s\n", path.c_str());
    return verifyZone(ff.zone) ? 0 : 2;
}

// Game the live* commands read / compile targets: nullptr = default (live: whichever of iw4mp/iw4sp
// is running; compile: MP). --mp / --sp force one.
const char* gLiveGame = nullptr;
bool gCpuBake = false;  // --cpubake: light bake on the CPU only

int compile(const std::string& mapPath, const std::string& outPath) {
    const MapTarget target = gLiveGame && std::string(gLiveGame) == "iw4sp.exe" ? MapTarget::SP : MapTarget::MP;
    Document doc;
    std::string err;
    if (!loadMap(mapPath, doc, err)) {
        std::printf("map load failed: %s\n", err.c_str());
        return 1;
    }
    // Zone/base name is the output file stem (e.g. mp_test.ff -> "mp_test").
    std::string mapName = std::filesystem::path(outPath).stem().string();
    std::vector<uint8_t> ff;
    CompileOptions options;
    if (const char* la = std::getenv("LOCALAPPDATA")) options.cacheDir = std::string(la) + "\\iw4-radiant";
    // Game folder (stock materials, effects): IW4R_GAME, else the default Steam install.
    const char* game = std::getenv("IW4R_GAME");
    options.gameDir = game ? game : "C:\\Program Files (x86)\\Steam\\steamapps\\common\\Call of Duty Modern Warfare 2";
    if (readMapScript(mapPath, options.mapScript))
        std::printf("map script: %s\n", mapScriptPath(mapPath).c_str());
    options.zoneSourceDir = zoneSourcePath(mapPath);
    std::vector<std::string> warnings;
    options.warnings = &warnings;
    options.light.gpu = !gCpuBake;
    bool compiled = compileMapToFastfile(doc, mapName, ff, err, target, options);
    for (const std::string& w : warnings) std::printf("warning: %s\n", w.c_str());
    if (!compiled) {
        std::printf("compile failed: %s\n", err.c_str());
        return 1;
    }
    Fastfile back;
    if (!readFastfile(ff, back, err)) {
        std::printf("internal error: compiled zone won't read back: %s\n", err.c_str());
        return 1;
    }
    std::printf("compiled %s (zone name %s)\n", mapPath.c_str(), mapName.c_str());
    if (!verifyZone(back.zone)) return 2;  // never write a zone the loader would reject
    {  // sun-shaft settings for iw4r_mapload.dll, next to the zone
        std::filesystem::path vp = std::filesystem::path(outPath).replace_extension(".volumetric");
        std::ofstream(vp, std::ios::trunc) << light::volumetricConfig(doc, zoneSourceModelCover(zoneSourcePath(mapPath)));
    }
    if (!writeFile(outPath, ff)) {
        std::printf("error: can't write %s\n", outPath.c_str());
        return 1;
    }
    std::printf("  wrote %s (%zu bytes): ComWorld, FxWorld, GfxWorld, %s, clipMap (+MapEnts, %zu entities)\n",
                outPath.c_str(), ff.size(), target == MapTarget::SP ? "GameWorldSp" : "GameWorldMp",
                doc.ents.size());
    std::printf("  not yet in the zone: non-world/unknown materials (by name), stock models' geometry\n"
                "  (static models using them are by-name references, no collision)\n");
    return 0;
}
int importMap(const std::string& in, const std::string& outMap) {
    Document doc;
    mapimport::ImportStats st;
    std::string err;
    auto t0 = std::chrono::steady_clock::now();
    if (!mapimport::importFastfile(in, doc, st, err)) {
        std::printf("import failed: %s\n", err.c_str());
        return 1;
    }
    double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::printf("imported %s in %.1fs (%s)\n", in.c_str(), secs, st.partial ? "stock zone, per-asset" : "whole zone");
    std::printf("  entities: %zu\n  brushes:  %zu (%zu skipped)\n", st.entities, st.brushes, st.brushesSkipped);
    std::printf("  render:   %zu surfaces (%zu with a material), %zu triangles\n", st.surfaces, st.surfacesTextured,
                st.triangles);
    if (!st.notes.empty()) std::printf("  notes:    %s\n", st.notes.c_str());
    if (doc.refMesh) {
        std::vector<RefMesh::Batch> top = doc.refMesh->batches;
        std::sort(top.begin(), top.end(), [](const auto& a, const auto& b) { return a.indexCount > b.indexCount; });
        std::printf("  render materials: %zu (%zu with a colorMap image), largest:", top.size(), doc.refMesh->materialImages.size());
        for (size_t i = 0; i < top.size() && i < 6; i++)
            std::printf(" %s(%u)", top[i].material.empty() ? "<none>" : top[i].material.c_str(), top[i].indexCount / 3);
        std::printf("\n");
    }
    if (!outMap.empty()) {
        if (!saveMap(outMap, doc, err)) {
            std::printf("save failed: %s\n", err.c_str());
            return 1;
        }
        std::printf("  wrote %s (brushes + entities; the render mesh is reference-only)\n", outMap.c_str());
    }
    return 0;
}

// stockcontents <stock.ff> <map.map>: a map imported from stock.ff before brush contents and glass
// were carried over gets them now (matched by bounds + face count). Keeps a .bak of the map.
int stockContents(const std::string& ff, const std::string& mapPath) {
    Document stock, doc;
    mapimport::ImportStats st;
    std::string err;
    if (!mapimport::importFastfile(ff, stock, st, err)) {
        std::printf("import failed: %s\n", err.c_str());
        return 1;
    }
    if (!loadMap(mapPath, doc, err)) {
        std::printf("can't read %s: %s\n", mapPath.c_str(), err.c_str());
        return 1;
    }
    size_t overrides = 0, glass = 0;
    for (const Brush& b : stock.ents[0].brushes) overrides += b.contentsOverride() >= 0, glass += b.breakableGlass();
    const size_t changed = mapimport::copyStockContents(stock, doc);
    std::printf("stock: %zu brushes with a contents override, %zu glass; %zu brush(es) in %s updated\n", overrides, glass, changed,
                mapPath.c_str());
    if (!changed) return 0;
    std::error_code ec;
    std::filesystem::copy_file(mapPath, mapPath + ".bak", std::filesystem::copy_options::overwrite_existing, ec);
    if (!saveMap(mapPath, doc, err)) {
        std::printf("save failed: %s\n", err.c_str());
        return 1;
    }
    std::printf("wrote %s (backup %s.bak)\n", mapPath.c_str(), mapPath.c_str());
    return 0;
}

int liveDump(const std::string& outMap) {
    Document doc;
    live::LiveStats st;
    std::string err;
    auto t0 = std::chrono::steady_clock::now();
    if (!live::importFromProcess(doc, st, err, gLiveGame)) {
        std::printf("live dump failed: %s\n", err.c_str());
        return 1;
    }
    double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::printf("dumped %s from %s in %.1fs\n", st.mapName.c_str(), st.game.c_str(), secs);
    std::printf("  models:    %zu instances (%zu unique, %zu skipped)\n", st.models, st.uniqueModels, st.modelsSkipped);
    std::printf("  geometry:  %zu surfaces, %zu triangles\n", st.surfaces, st.triangles);
    std::printf("  materials: %zu (%zu with a colorMap image)\n", st.materials, st.images);
    if (doc.refMesh) {
        std::vector<RefMesh::Batch> top = doc.refMesh->batches;
        std::sort(top.begin(), top.end(), [](const auto& a, const auto& b) { return a.indexCount > b.indexCount; });
        std::printf("  largest:  ");
        for (size_t i = 0; i < top.size() && i < 6; i++)
            std::printf(" %s(%u)", top[i].material.empty() ? "<none>" : top[i].material.c_str(), top[i].indexCount / 3);
        std::printf("\n");
    }
    if (!outMap.empty()) {
        live::LiveEntityStats es;
        if (!live::dumpModelEntities(doc, es, err, gLiveGame)) {
            std::printf("entity dump failed: %s\n", err.c_str());
            return 1;
        }
        if (!saveMap(outMap, doc, err)) {
            std::printf("save failed: %s\n", err.c_str());
            return 1;
        }
        std::printf("  wrote %s: %zu misc_model entities (%zu models), %zu skipped\n", outMap.c_str(), es.added, es.models.size(),
                    es.skipped);
    }
    return 0;
}

int liveModels(int argc, char** argv) {
    std::vector<std::string> names(argv, argv + argc);
    live::LiveModelLibrary lib;
    live::LiveModelStats st;
    std::string err;
    if (!live::loadLiveModels(names, lib, st, err, gLiveGame)) {
        std::printf("live models failed: %s\n", err.c_str());
        return 1;
    }
    std::printf("[%s] found %zu of %zu (%zu surfaces, %zu triangles)\n", st.game.c_str(), st.found, st.requested, st.surfaces, st.triangles);
    for (const auto& [key, m] : lib) {
        std::printf("  %s: %zu surfaces, bounds (%.0f %.0f %.0f)-(%.0f %.0f %.0f)", m->name.c_str(), m->surfs.size(),
                    m->bounds.mins.x, m->bounds.mins.y, m->bounds.mins.z, m->bounds.maxs.x, m->bounds.maxs.y,
                    m->bounds.maxs.z);
        if (!m->surfs.empty()) std::printf(", first material %s -> %s", m->surfs[0].material.c_str(), m->surfs[0].image.c_str());
        std::printf("\n");
    }
    for (const std::string& n : st.missing) std::printf("  missing: %s\n", n.c_str());
    return 0;
}

std::string defaultCacheDir() {
    const char* la = std::getenv("LOCALAPPDATA");
    return la ? std::string(la) + "\\iw4-radiant" : std::string();
}

// matdefs <zone.ff|zone-folder>... : scans zones into the material-definition library (the cache
// the compiler and editor use), or with "show <name>" prints one definition.
int matDefs(int argc, char** argv) {
    const std::string cache = defaultCacheDir() + "\\materialdefs.bin";
    matdef::Library lib;
    matdef::load(cache, lib);
    if (argc >= 2 && std::string(argv[0]) == "show") {
        auto it = lib.find(matdef::key(argv[1]));
        if (it == lib.end()) {
            std::printf("%s: not in the library (%zu materials)\n", argv[1], lib.size());
            return 1;
        }
        const matdef::Def& d = it->second;
        std::printf("%s: techset %s, %zu textures, %zu constants, %zu state bits\n", d.name.c_str(),
                    matdef::techsetFor(d).c_str(), d.textures.size(), d.constants.size() / 32, d.stateBits.size() / 8);
        for (const matdef::Texture& t : d.textures)
            std::printf("  %c..%c sem %d sampler 0x%02x image %s\n", t.def[4], t.def[5], t.def[7], t.def[6],
                        t.image.empty() ? "<unknown>" : t.image.c_str());
        for (const matdef::Texture& t : d.stockTextures)
            std::printf("  stock %c..%c sem %d sampler 0x%02x image %s\n", t.def[4], t.def[5], t.def[7], t.def[6], t.image.c_str());
        return 0;
    }
    std::vector<std::filesystem::path> files;
    for (int i = 0; i < argc; i++) {
        std::filesystem::path p(argv[i]);
        if (std::filesystem::is_directory(p)) {
            for (const auto& e : std::filesystem::directory_iterator(p))
                if (e.path().extension() == ".ff") files.push_back(e.path());
        } else {
            files.push_back(p);
        }
    }
    size_t before = lib.size();
    for (const auto& f : files) {
        std::ifstream in(f, std::ios::binary);
        std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        Fastfile zf;
        std::string err;
        if (!readFastfile(bytes, zf, err)) {
            std::printf("  %s: %s\n", f.filename().string().c_str(), err.c_str());
            continue;
        }
        size_t n = lib.size();
        matdef::scan(zf.zone, lib);
        const size_t ts = matdef::scanTechsets(zf.zone, lib, !matdef::isMultiplayerZone(f.filename().string()));
        std::printf("  %s: +%zu, %zu techset name(s)\n", f.filename().string().c_str(), lib.size() - n, ts);
    }
    std::printf("%zu world materials (%zu new) -> %s\n", lib.size(), lib.size() - before, cache.c_str());
    return matdef::save(cache, lib) ? 0 : 1;
}

// refprobe <zone.ff> <ref>... : loads the zone's leading assets the sim supports, then dumps the
// 32 bytes each back-reference points to (as hex and as floats).
int refProbe(int argc, char** argv) {
    std::ifstream in(argv[0], std::ios::binary);
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    Fastfile zf;
    std::string err;
    if (!readFastfile(bytes, zf, err)) { std::printf("%s\n", err.c_str()); return 1; }
    zone::SimulatedZone sim;
    size_t loaded = 0;
    std::string stopped;
    zone::simulatePrefix(zf.zone, sim, loaded, stopped);
    std::printf("loaded %zu assets; VIRTUAL used 0x%x; stopped: %s\n", loaded, sim.blockUsed[3], stopped.c_str());
    for (int i = 1; i < argc; i++) {
        uint64_t ref = std::strtoull(argv[i], nullptr, 16);
        const uint8_t* p = sim.resolve(ref);
        if (!p) { std::printf("  %s: not loaded\n", argv[i]); continue; }
        float f[4];
        std::memcpy(f, p, 16);
        std::printf("  %s: %g %g %g %g |", argv[i], f[0], f[1], f[2], f[3]);
        for (int k = 0; k < 32; k++) std::printf(" %02x", p[k]);
        std::printf("\n");
    }
    return 0;
}

// modelprobe <zone.ff> : prefix-loads a stock zone and prints the XModels it reaches.
// fxprobe <zone.ff> [name-substring] [--samples]: loads the zone's leading assets the sim supports
// and prints each effect (FxEffectDef/FxElemDef, x64 layout) and the materials its sprites use.
namespace {
const char* matTechset(const uint8_t* m) {
    const uint8_t* ts;
    std::memcpy(&ts, m + 88, 8);
    if (!ts) return "-";
    const char* n;
    std::memcpy(&n, ts, 8);
    return n ? n : "?";
}
void printMaterial(const uint8_t* m) {
    const char* name;
    std::memcpy(&name, m, 8);
    std::printf("      material %s techset %s sortKey %u gameFlags 0x%02x atlas %ux%u stateFlags 0x%02x camRegion %u tex %u const %u sb %u\n",
                name ? name : "?", matTechset(m), m[9], m[8], m[10], m[11], m[83], m[84], m[80], m[81], m[82]);
    std::printf("        stateBitsEntry:");
    for (int i = 0; i < 48; i++) std::printf(" %d", static_cast<int8_t>(m[32 + i]));
    std::printf("\n");
    const uint8_t* sb;
    std::memcpy(&sb, m + 112, 8);
    for (int i = 0; sb && i < m[82]; i++) {
        uint32_t a, b;
        std::memcpy(&a, sb + 8 * i, 4);
        std::memcpy(&b, sb + 8 * i + 4, 4);
        std::printf("        stateBits[%d] %08x %08x\n", i, a, b);
    }
    const uint8_t* tt;
    std::memcpy(&tt, m + 96, 8);
    for (int i = 0; tt && i < m[80]; i++) {
        const uint8_t* img;
        std::memcpy(&img, tt + 16 * i + 8, 8);
        const char* in = nullptr;
        if (img) std::memcpy(&in, img + 32, 8);
        uint32_t hash;
        std::memcpy(&hash, tt + 16 * i, 4);
        std::printf("        texture hash %08x %c..%c sampler 0x%02x semantic %u image %s\n", hash, tt[16 * i + 4], tt[16 * i + 5],
                    tt[16 * i + 6], tt[16 * i + 7], in ? in : "-");
    }
    const uint8_t* ct;
    std::memcpy(&ct, m + 104, 8);
    for (int i = 0; ct && i < m[81]; i++) {
        float v[4];
        std::memcpy(v, ct + 32 * i + 16, 16);
        std::printf("        constant %.12s = %g %g %g %g\n", reinterpret_cast<const char*>(ct + 32 * i + 4), v[0], v[1], v[2], v[3]);
    }
}
}  // namespace

int fxProbe(int argc, char** argv) {
    std::ifstream in(argv[0], std::ios::binary);
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    Fastfile zf;
    std::string err;
    if (!readFastfile(bytes, zf, err)) { std::printf("%s\n", err.c_str()); return 1; }
    if (argc >= 2 && std::string(argv[1]) == "--loops") {
        // Raw scan for looping FxElemDefs (the sim stops early in most stock zones): the spawn
        // count at +8 of each element, after a plausible interval at +4 and life span at +48.
        std::map<int32_t, int> counts;
        const std::vector<uint8_t>& z = zf.zone;
        auto rd = [&](size_t o) { int32_t v; std::memcpy(&v, z.data() + o, 4); return v; };
        for (size_t o = 0; o + 288 <= z.size(); o += 4) {
            const int32_t flags = rd(o), interval = rd(o + 4), count = rd(o + 8), life = rd(o + 48);
            if (interval < 10 || interval > 20000 || life < 50 || life > 60000) continue;
            float cull, rangeLo;
            std::memcpy(&rangeLo, z.data() + o + 12, 4);
            std::memcpy(&cull, z.data() + o + 36, 4);
            if (!(cull >= 0 && cull < 100000) || !(rangeLo >= 0 && rangeLo < 100000)) continue;
            if ((static_cast<uint32_t>(flags) & 0xFF000000u) == 0 || (static_cast<uint32_t>(flags) >> 28) > 7) continue;
            if (count == 0x7FFFFFFF || count == 0 || (count > 0 && count < 1000)) counts[count]++;
        }
        (void)counts;
        // Exact: an inline FxEffectDef is 40 bytes (name -1, flags, totalSize, msecLoopingLife,
        // looping/oneShot/emission counts, elemDefs -1), then its name, then its elemDefs (288 each).
        int shown = 0;
        for (size_t o = 0; o + 48 <= z.size() && shown < 40; o += 1) {
            uint64_t np, ep;
            std::memcpy(&np, z.data() + o, 8);
            std::memcpy(&ep, z.data() + o + 32, 8);
            if (np != ~0ull || ep != ~0ull) continue;
            const int32_t loop = rd(o + 20), one = rd(o + 24), emis = rd(o + 28);
            if (loop <= 0 || loop > 32 || one < 0 || one > 64 || emis < 0 || emis > 64) continue;
            const char* nm = reinterpret_cast<const char*>(z.data() + o + 40);
            size_t len = strnlen(nm, 128);
            if (len < 4 || len >= 128 || std::memchr(nm, '/', len) == nullptr) continue;
            bool ok = true;
            for (size_t k = 0; k < len; k++) ok &= nm[k] >= 0x20 && nm[k] < 0x7f;
            if (!ok) continue;
            const size_t elems = o + 40 + len + 1;  // align 4
            const size_t e0 = (elems + 3) & ~size_t(3);
            std::printf("%-44s msecLoopingLife %d looping %d:", nm, rd(o + 16), loop);
            for (int k = 0; k < loop && e0 + 288 * (k + 1) <= z.size(); k++)
                std::printf(" [interval %d count %d]", rd(e0 + 288 * k + 4), rd(e0 + 288 * k + 8));
            std::printf("\n");
            shown++;
        }
        return 0;
    }
    zone::SimulatedZone sim;
    size_t loaded = 0;
    std::string stopped;
    if (!zone::simulatePrefix(zf.zone, sim, loaded, stopped)) {
        std::string e;  // a complete zone (our own): load it fully
        zone::simulateLoad(zf.zone, sim, e);
    }
    std::string filter;
    bool samples = false, mats = false;
    for (int i = 1; i < argc; i++) {
        std::string a = argv[i];
        if (a == "--samples") samples = true;
        else if (a == "--materials") mats = true;
        else filter = a;
    }
    std::printf("loaded %zu assets; stopped: %s\n", loaded, stopped.c_str());
    if (mats) {
        for (const auto& a : sim.assets)
            if (a.type == 5 && !a.reference) {
                const uint8_t* m = static_cast<const uint8_t*>(a.header);
                const char* n;
                std::memcpy(&n, m, 8);
                if (n && std::string(n).find(filter) != std::string::npos) printMaterial(m);
            }
        return 0;
    }
    static const char* kTypes[] = {"billboard", "oriented", "tail", "trail", "cloud", "sparkcloud", "sparkfountain",
                                   "model", "omnilight", "spotlight", "sound", "decal", "runner"};
    for (const auto& a : sim.assets) {
        if (a.type != 30 || a.reference) continue;
        const uint8_t* fx = static_cast<const uint8_t*>(a.header);
        const char* name;
        std::memcpy(&name, fx, 8);
        if (!name || std::string(name).find(filter) == std::string::npos) continue;
        int32_t h[6];
        std::memcpy(h, fx + 8, 24);
        std::printf("fx %s: flags 0x%x totalSize %d msecLoopingLife %d elems looping %d oneShot %d emission %d\n", name, h[0], h[1], h[2],
                    h[3], h[4], h[5]);
        const uint8_t* elems;
        std::memcpy(&elems, fx + 32, 8);
        for (int i = 0; elems && i < h[3] + h[4] + h[5]; i++) {
            const uint8_t* e = elems + 288 * i;
            auto f = [&](int o) { float v; std::memcpy(&v, e + o, 4); return v; };
            auto n = [&](int o) { int32_t v; std::memcpy(&v, e + o, 4); return v; };
            std::printf("  elem %d %s flags 0x%08x spawn %d %d range %g %g fadeIn %g %g fadeOut %g %g cull %g delay %d %d life %d %d\n", i,
                        e[176] <= 12 ? kTypes[e[176]] : "?", static_cast<uint32_t>(n(0)), n(4), n(8), f(12), f(16), f(20), f(24), f(28),
                        f(32), f(36), n(40), n(44), n(48), n(52));
            std::printf("    org %g %g / %g %g / %g %g offRadius %g %g offHeight %g %g angles %g %g / %g %g / %g %g\n", f(56), f(60), f(64),
                        f(68), f(72), f(76), f(80), f(84), f(88), f(92), f(96), f(100), f(104), f(108), f(112), f(116));
            std::printf("    angVel %g %g / %g %g / %g %g initialRot %g %g gravity %g %g reflection %g %g\n", f(120), f(124), f(128), f(132),
                        f(136), f(140), f(144), f(148), f(152), f(156), f(160), f(164));
            std::printf("    atlas behavior %d index %d fps %d loops %d colBits %d rowBits %d entries %d | visuals %d velN %d visN %d\n", e[168],
                        e[169], e[170], e[171], e[172], e[173], e[174] | (e[175] << 8), e[177], e[178], e[179]);
            float cb[6];
            std::memcpy(cb, e + 208, 24);
            const char *imp, *death, *emit;
            std::memcpy(&imp, e + 232, 8);
            std::memcpy(&death, e + 240, 8);
            std::memcpy(&emit, e + 248, 8);
            std::printf("    collBounds %g %g %g / %g %g %g impact %s death %s emitted %s emitDist %g %g var %g %g\n", cb[0], cb[1], cb[2], cb[3],
                        cb[4], cb[5], imp ? imp : "-", death ? death : "-", emit ? emit : "-", f(256), f(260), f(264), f(268));
            const uint8_t* ext;
            std::memcpy(&ext, e + 272, 8);
            std::printf("    sortOrder %d lightingFrac %d useItemClip %d fadeInfo %d extended %s\n", e[280], e[281], e[282], e[283],
                        ext ? "yes" : "-");
            const uint8_t* vis;
            std::memcpy(&vis, e + 200, 8);
            auto visual = [&](const uint8_t* p) {
                if (!p) { std::printf("      (null)\n"); return; }
                const uint8_t t = e[176];
                if (t == 8 || t == 9) return;
                if (t == 10 || t == 12) { std::printf("      %s\n", reinterpret_cast<const char*>(p)); return; }
                if (t == 7) {
                    const char* mn;
                    std::memcpy(&mn, p, 8);
                    std::printf("      model %s\n", mn ? mn : "?");
                    return;
                }
                printMaterial(p);
            };
            if (e[176] == 11) {
                for (int k = 0; vis && k < 2 * e[177]; k++) {
                    const uint8_t* m;
                    std::memcpy(&m, vis + 8 * k, 8);
                    visual(m);
                }
            } else if (e[177] > 1) {
                for (int k = 0; vis && k < e[177]; k++) {
                    const uint8_t* p;
                    std::memcpy(&p, vis + 8 * k, 8);
                    visual(p);
                }
            } else if (e[177] == 1) {
                visual(vis);
            }
            if (samples) {
                const float* vs;
                std::memcpy(&vs, e + 184, 8);
                for (int k = 0; vs && k <= e[178]; k++) {
                    const float* s = vs + 24 * k;
                    std::printf("    vel[%d] local v %g %g %g +%g %g %g  d %g %g %g +%g %g %g | world v %g %g %g +%g %g %g  d %g %g %g +%g %g %g\n", k,
                                s[0], s[1], s[2], s[3], s[4], s[5], s[6], s[7], s[8], s[9], s[10], s[11], s[12], s[13], s[14], s[15], s[16],
                                s[17], s[18], s[19], s[20], s[21], s[22], s[23]);
                }
                const uint8_t* ss;
                std::memcpy(&ss, e + 192, 8);
                for (int k = 0; ss && k <= e[179]; k++) {
                    const uint8_t* s = ss + 48 * k;
                    float b[5], am[5];
                    std::memcpy(b, s + 4, 20);
                    std::memcpy(am, s + 28, 20);
                    std::printf("    vis[%d] color %u %u %u %u / %u %u %u %u rotDelta %g +%g rotTotal %g +%g size %g %g +%g %g scale %g +%g\n", k,
                                s[0], s[1], s[2], s[3], s[24], s[25], s[26], s[27], b[0], am[0], b[1], am[1], b[2], b[3], am[2], am[3], b[4],
                                am[4]);
                }
            }
        }
    }
    return 0;
}

// efxcheck <dir> [zoneCount]: parses + compiles every .efx under <dir> (e.g. BO1's raw/fx), then
// compiles the first zoneCount of them (default 300) into one SP zone and runs the loader on it.
int efxCheck(int argc, char** argv) {
    namespace fs = std::filesystem;
    const fs::path root = argv[0];
    const size_t zoneCount = argc >= 2 ? static_cast<size_t>(std::atoi(argv[1])) : 300;
    std::vector<fs::path> files;
    std::error_code ec;
    for (fs::recursive_directory_iterator it(root, ec), end; it != end && !ec; it.increment(ec))
        if (it->is_regular_file(ec) && it->path().extension() == ".efx") files.push_back(it->path());
    std::sort(files.begin(), files.end());
    size_t parsed = 0, compiled = 0, elems = 0;
    std::map<std::string, size_t> failures, warnKinds;
    std::map<int, size_t> types;
    auto lookup = [](const std::string&) { efx::MaterialInfo m; m.known = true; return m; };
    for (const fs::path& f : files) {
        std::ifstream in(f, std::ios::binary);
        std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        efx::Effect fx;
        std::string err;
        if (!efx::parse(text, fx, err)) {
            failures["parse: " + err]++;
            continue;
        }
        parsed++;
        efx::Compiled c;
        std::vector<std::string> warnings;
        if (!efx::compile(fx, f.stem().string(), lookup, c, warnings, err)) {
            failures["compile: " + err.substr(err.find(':') + 2)]++;
            continue;
        }
        compiled++;
        elems += c.elems.size();
        for (const efx::ElemOut& e : c.elems) types[e.type]++;
        for (const std::string& w : warnings) {
            std::string k = w.substr(w.find(':') + 2);
            if (k.find("material '") != std::string::npos) k = "material not in zone_source";
            else if (k.find("element '") == 0) k = "element " + k.substr(k.find("' ") + 2);
            else if (k.find("' ") != std::string::npos) k = k.substr(k.find("' ") + 2);
            warnKinds[k]++;
        }
    }
    static const char* kTypes[] = {"billboard", "oriented", "tail", "trail", "cloud", "sparkcloud", "sparkfountain",
                                   "model", "omnilight", "spotlight", "sound", "decal", "runner"};
    std::printf("%zu files: %zu parsed, %zu compiled, %zu elements\n", files.size(), parsed, compiled, elems);
    for (const auto& [t, n] : types) std::printf("  %-13s %zu\n", kTypes[t], n);
    for (const auto& [k, n] : failures) std::printf("  FAIL %zu x %s\n", n, k.c_str());
    for (const auto& [k, n] : warnKinds) std::printf("  warn %zu x %s\n", n, k.c_str());
    // zone + loader
    const fs::path tmp = fs::temp_directory_path() / "iw4r_efxcheck";
    fs::remove_all(tmp, ec);
    fs::create_directories(tmp / "zone_source" / "fx", ec);
    size_t copied = 0;
    for (const fs::path& f : files) {
        if (copied >= zoneCount) break;
        fs::path rel = fs::relative(f, root, ec);
        fs::create_directories((tmp / "zone_source" / "fx" / rel).parent_path(), ec);
        fs::copy_file(f, tmp / "zone_source" / "fx" / rel, fs::copy_options::overwrite_existing, ec);
        copied++;
    }
    Document d;
    d.addBrush(makeBox({-128, -128, -16}, {128, 128, 0}, "wc/me_concrete"));
    CompileOptions o;
    o.bakeLighting = false;
    o.zoneSourceDir = (tmp / "zone_source").string();
    const char* game = std::getenv("IW4R_GAME");
    o.gameDir = game ? game : "C:\\Program Files (x86)\\Steam\\steamapps\\common\\Call of Duty Modern Warfare 2";
    if (const char* la = std::getenv("LOCALAPPDATA")) o.cacheDir = std::string(la) + "\\iw4-radiant";
    std::vector<std::string> warnings;
    o.warnings = &warnings;
    std::vector<uint8_t> ff;
    std::string err;
    if (!compileMapToFastfile(d, "efxcheck", ff, err, MapTarget::SP, o)) {
        std::printf("zone compile failed: %s\n", err.c_str());
        return 1;
    }
    Fastfile zf;
    readFastfile(ff, zf, err);
    zone::SimulatedZone sim;
    const bool ok = zone::simulateLoad(zf.zone, sim, err);
    std::map<std::string, size_t> zw;
    for (const std::string& w : warnings) {
        if (w.find("built from Black Ops") != std::string::npos) std::printf("  %s\n", w.c_str());
        else if (w.rfind("fx material ", 0) == 0) zw[w.substr(w.find(": ") + 2, 40)]++;
    }
    for (const auto& [k, n] : zw) std::printf("  material warn %zu x %s\n", n, k.c_str());
    std::printf("zone: %zu effects copied, %zu fx assets, %zu materials, %zu bytes, loader %s %s\n", copied, sim.count(30, false),
                sim.count(5, false), zf.zone.size(),
                ok ? "ok" : "FAILED:", ok ? "" : err.c_str());
    fs::remove_all(tmp, ec);
    return ok ? 0 : 2;
}

int modelProbe(const char* path) {
    std::ifstream in(path, std::ios::binary);
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    Fastfile zf;
    std::string err;
    if (!readFastfile(bytes, zf, err)) { std::printf("%s\n", err.c_str()); return 1; }
    zone::SimulatedZone sim;
    size_t loaded = 0;
    std::string stopped;
    zone::simulatePrefix(zf.zone, sim, loaded, stopped);
    std::printf("loaded %zu assets; stopped: %s\n", loaded, stopped.c_str());
    int shown = 0;
    for (const auto& a : sim.assets) {
        if (a.type != 4 || a.reference || shown >= 6) continue;
        const iw4::XModel& m = *static_cast<const iw4::XModel*>(a.header);
        shown++;
        std::printf("xmodel %s: bones %u root %u surfs %u lodRamp %u scale %g numLods %u collLod %d flags 0x%x contents 0x%x radius %g collSurfs %d\n",
                    m.name, m.numBones, m.numRootBones, m.numsurfs, m.lodRampType, m.scale, m.numLods, (int)(signed char)m.collLod, m.flags,
                    m.contents, m.radius, m.numCollSurfs);
        std::printf("  bounds mid %g %g %g half %g %g %g  memUsage %d bad %d physPreset %s physCollmap %p\n",
                    m.bounds.midPoint[0], m.bounds.midPoint[1], m.bounds.midPoint[2], m.bounds.halfSize[0], m.bounds.halfSize[1],
                    m.bounds.halfSize[2], m.memUsage, m.bad, m.physPreset && m.physPreset->name ? m.physPreset->name : "-", (void*)m.physCollmap);
        for (int i = 0; i < m.numBones && i < 4; i++)
            std::printf("  bone %d name idx %u class %u baseMat q %g %g %g %g t %g %g %g w %g\n", i, m.boneNames ? m.boneNames[i] : 0,
                        m.partClassification ? m.partClassification[i] : 0, m.baseMat[i].quat[0], m.baseMat[i].quat[1], m.baseMat[i].quat[2],
                        m.baseMat[i].quat[3], m.baseMat[i].trans[0], m.baseMat[i].trans[1], m.baseMat[i].trans[2], m.baseMat[i].transWeight);
        if (std::getenv("IW4R_BONES")) {
            const int nr = m.numRootBones;
            if (std::getenv("IW4R_ALLBONES")) {  // name, parent, model-space bind pose, every bone
                for (int i = 0; i < m.numBones; i++) {
                    const int par = i < nr ? -1 : i - m.parentList[i - nr];
                    auto nm = [&](int b) { return m.boneNames[b] < sim.scriptStrings.size() ? sim.scriptStrings[m.boneNames[b]].c_str() : "?"; };
                    std::printf("  BONE %-3d %-32s parent %-28s base q %7.4f %7.4f %7.4f %7.4f t %8.3f %8.3f %8.3f\n", i, nm(i),
                                par < 0 ? "-" : nm(par), m.baseMat[i].quat[0], m.baseMat[i].quat[1], m.baseMat[i].quat[2],
                                m.baseMat[i].quat[3], m.baseMat[i].trans[0], m.baseMat[i].trans[1], m.baseMat[i].trans[2]);
                    if (i >= nr)
                        std::printf("           local q %6d %6d %6d %6d t %8.3f %8.3f %8.3f\n", m.quats[4 * (i - nr)], m.quats[4 * (i - nr) + 1],
                                    m.quats[4 * (i - nr) + 2], m.quats[4 * (i - nr) + 3], m.trans[3 * (i - nr)], m.trans[3 * (i - nr) + 1],
                                    m.trans[3 * (i - nr) + 2]);
                }
            }
            for (int i = 0; i < m.numBones && i < 14; i++) {
                std::printf("  B%-2d %-24s", i, m.boneNames && m.boneNames[i] < sim.scriptStrings.size() ? sim.scriptStrings[m.boneNames[i]].c_str() : "?");
                if (i >= nr) {
                    int j = i - nr;
                    std::printf(" parentByte %3u q %6d %6d %6d %6d t %8.3f %8.3f %8.3f", m.parentList[j], m.quats[4 * j], m.quats[4 * j + 1],
                                m.quats[4 * j + 2], m.quats[4 * j + 3], m.trans[3 * j], m.trans[3 * j + 1], m.trans[3 * j + 2]);
                }
                std::printf(" | base q %7.4f %7.4f %7.4f %7.4f t %8.3f %8.3f %8.3f w %g\n", m.baseMat[i].quat[0], m.baseMat[i].quat[1],
                            m.baseMat[i].quat[2], m.baseMat[i].quat[3], m.baseMat[i].trans[0], m.baseMat[i].trans[1], m.baseMat[i].trans[2],
                            m.baseMat[i].transWeight);
            }
            const iw4::XSurface& x = m.lodInfo[0].modelSurfs->surfs[0];
            std::printf("  surf0 vertCount %u blend counts %u %u %u %u\n  blend[0..40]:", x.vertCount, x.vertInfo.vertCount[0],
                        x.vertInfo.vertCount[1], x.vertInfo.vertCount[2], x.vertInfo.vertCount[3]);
            const uint16_t* vb = x.vertInfo.vertsBlend;
            if (!vb) { std::printf("\n"); continue; }
            for (int i = 0; i < 12; i++) std::printf(" %u", vb[i]);
            std::printf("\n  2-bone group start:");
            const uint16_t* g2 = vb + x.vertInfo.vertCount[0];
            for (int i = 0; i < 12; i++) std::printf(" %u", g2[i]);
            std::printf("\n  3-bone group start:");
            const uint16_t* g3 = g2 + 3 * x.vertInfo.vertCount[1];
            for (int i = 0; i < 15; i++) std::printf(" %u", g3[i]);
            std::printf("\n");
        }
        for (int l = 0; l < m.numLods; l++) {
            const iw4::XModelLodInfo& lod = m.lodInfo[l];
            std::printf("  lod %d dist %g numsurfs %u surfIndex %u smc %d/%d/%d/%d surfs %s\n", l, lod.dist, lod.numsurfs, lod.surfIndex,
                        lod.lod, lod.smcBaseIndexPlusOne, lod.smcSubIndexMask, lod.smcBucket,
                        lod.modelSurfs && lod.modelSurfs->name ? lod.modelSurfs->name : "-");
            if (!lod.modelSurfs || !lod.modelSurfs->surfs || l > 0) continue;
            for (int k = 0; k < lod.numsurfs && k < 3; k++) {
                const iw4::XSurface& x = lod.modelSurfs->surfs[k];
                std::printf("    surf %d tile %d deformed %d verts %u tris %u baseTri %u baseVert %u vertInfo %u/%u/%u/%u blend %p lists %u partBits %08x\n", k,
                            x.tileMode, x.deformed, x.vertCount, x.triCount, x.baseTriIndex, x.baseVertIndex, x.vertInfo.vertCount[0],
                            x.vertInfo.vertCount[1], x.vertInfo.vertCount[2], x.vertInfo.vertCount[3], (void*)x.vertInfo.vertsBlend,
                            x.vertListCount, x.partBits[0]);
                for (unsigned v = 0; v < x.vertListCount && v < 2; v++) {
                    const iw4::XRigidVertList& rl = x.vertList[v];
                    std::printf("      rigid bone %u verts %u triOff %u tris %u tree %p", rl.boneOffset, rl.vertCount, rl.triOffset, rl.triCount,
                                (void*)rl.collisionTree);
                    if (rl.collisionTree)
                        std::printf(" nodes %u leafs %u trans %g %g %g scale %g %g %g", rl.collisionTree->nodeCount, rl.collisionTree->leafCount,
                                    rl.collisionTree->trans[0], rl.collisionTree->trans[1], rl.collisionTree->trans[2],
                                    rl.collisionTree->scale[0], rl.collisionTree->scale[1], rl.collisionTree->scale[2]);
                    std::printf("\n");
                    if (rl.collisionTree && rl.collisionTree->nodeCount)
                        for (unsigned n = 0; n < rl.collisionTree->nodeCount && n < 3; n++) {
                            const auto& nd = rl.collisionTree->nodes[n];
                            std::printf("        node %u mins %u %u %u maxs %u %u %u child %u count %u\n", n, nd.aabb.mins[0], nd.aabb.mins[1],
                                        nd.aabb.mins[2], nd.aabb.maxs[0], nd.aabb.maxs[1], nd.aabb.maxs[2], nd.childBeginIndex, nd.childCount);
                        }
                }
                const iw4::GfxPackedVertex& pv = x.verts0[0];
                std::printf("      v0 xyz %g %g %g binSign %g color %08x tex %08x normal %08x tangent %08x\n", pv.xyz[0], pv.xyz[1], pv.xyz[2],
                            pv.binormalSign, pv.color.packed, pv.texCoord.packed, pv.normal.packed, pv.tangent.packed);
            }
        }
        for (int i = 0; i < m.numsurfs && m.materialHandles; i++)
            if (m.materialHandles[i]) {
                const iw4::Material* mt = m.materialHandles[i];
                std::printf("  material %d %s sortKey %u techset %s\n", i, mt->info.name ? mt->info.name : "?", mt->info.sortKey,
                            mt->techniqueSet && mt->techniqueSet->name ? mt->techniqueSet->name : "?");
            }
    }
    return 0;
}

// animprobe <zone.ff> : prefix-loads a stock zone and, for each XAnimParts reached, checks the
// key-data reading of the anim evaluator (iw4mp 0x2b4d30) against the declared array sizes.
int animProbe(const char* path) {
    std::ifstream in(path, std::ios::binary);
    std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    Fastfile zf;
    std::string err;
    if (!readFastfile(bytes, zf, err)) { std::printf("%s\n", err.c_str()); return 1; }
    zone::SimulatedZone sim;
    size_t loaded = 0;
    std::string stopped;
    zone::simulatePrefix(zf.zone, sim, loaded, stopped);
    std::printf("loaded %zu assets; stopped: %s\n", loaded, stopped.c_str());
    int shown = 0, ok = 0, total = 0;
    for (const auto& a : sim.assets) {
        if (a.type != 2) continue;
        const iw4::XAnimParts& x = *static_cast<const iw4::XAnimParts*>(a.header);
        total++;
        if (x.numframes >= 256) continue;
        const uint8_t* b = x.boneCount;
        size_t db = 0, ds = 0, di = 0, rds = 0, rdb = 0;
        auto sh = [&](size_t i) { return i < x.dataShortCount ? static_cast<uint16_t>(x.dataShort[i]) : 0; };
        for (int i = 0; i < b[1]; i++) { uint16_t n = sh(ds++); db += n + 1; rds += 2ull * (n + 1); }
        for (int i = 0; i < b[2]; i++) { uint16_t n = sh(ds++); db += n + 1; rds += 4ull * (n + 1); }
        ds += 2ull * b[3] + 4ull * b[4];
        for (int i = 0; i < b[5]; i++) { uint16_t n = sh(ds++); db += 1 + n + 1; di += 6; rdb += 3ull * (n + 1); }
        for (int i = 0; i < b[6]; i++) { uint16_t n = sh(ds++); db += 1 + n + 1; di += 6; rds += 3ull * (n + 1); }
        db += b[7] + b[8];
        di += 3ull * b[7];
        if (std::getenv("IW4R_FRAMES") && x.boneCount[2]) {  // first full-quat bone's key frames + first key
            size_t s0 = x.boneCount[1] ? 0 : 0, d0 = 0;
            for (int i = 0; i < b[1]; i++) { uint16_t n = sh(s0++); d0 += n + 1; }
            uint16_t n = sh(s0);
            std::printf("  %s: full-quat bone 0: %u keys, frames:", x.name, n + 1);
            for (unsigned k = 0; k <= n && k < 40; k++) std::printf(" %u", static_cast<uint8_t>(x.dataByte[d0 + k]));
            std::printf("\n");
        }
        const bool match = db == x.dataByteCount && ds == x.dataShortCount && di == x.dataIntCount &&
                           rds == x.randomDataShortCount && rdb == x.randomDataByteCount;
        ok += match;
        if (shown++ < 8 || !match)
            std::printf("%-40s frames %3u rate %4.1f flags 0x%02x bones %u [%u %u %u %u %u | %u %u %u %u] idx %u delta %s | "
                        "byte %zu/%u short %zu/%u int %zu/%u rshort %zu/%u rbyte %zu/%u rint %u %s\n",
                        x.name, x.numframes, x.framerate, (unsigned)(uint8_t)x.flags, b[9], b[0], b[1], b[2], b[3], b[4], b[5], b[6], b[7],
                        b[8], x.indexCount, x.deltaPart ? "yes" : "no", db, x.dataByteCount, ds, x.dataShortCount, di, x.dataIntCount, rds,
                        x.randomDataShortCount, rdb, x.randomDataByteCount, x.randomDataIntCount, match ? "OK" : "MISMATCH");
    }
    std::printf("%d of %d short anims match the decoding (%d anims total)\n", ok, shown, total);
    return 0;
}

int liveWorld() {
    std::string report, err;
    if (!live::inspectWorld(report, err, gLiveGame)) {
        std::printf("live world failed: %s\n", err.c_str());
        return 1;
    }
    std::fputs(report.c_str(), stdout);
    return 0;
}

int liveWeapon(const char* name) {
    std::string report, err;
    if (!live::dumpWeapons(name ? name : "", report, err, gLiveGame)) {
        std::printf("liveweapon failed: %s\n", err.c_str());
        return 1;
    }
    std::fputs(report.c_str(), stdout);
    return 0;
}

int liveProbe() {
    std::string report, err;
    if (!live::probeProcess(report, err, gLiveGame)) {
        std::printf("live probe failed: %s\n", err.c_str());
        return 1;
    }
    std::fputs(report.c_str(), stdout);
    return 0;
}

int dump(const std::string& in, const std::string& outRoot) {
    zone::DumpResult r;
    std::string err;
    if (!zone::dumpFastfile(in, outRoot, r, err)) {
        std::printf("dump failed: %s\n", err.c_str());
        return 1;
    }
    std::printf("dumped %s -> %s\n  %s\n", in.c_str(), r.folder.c_str(), r.summary.c_str());
    for (const std::string& f : r.files) std::printf("  %s\n", f.c_str());
    return 0;
}
}  // namespace

// exportweapon <zone.ff> [weapon | model:<name> | type:<n> | hex:<type>:<bytes>] [zone_source]: without a
// weapon, lists the zone's weapons; with one, exports it and what it uses into zone_source (default
// ./zone_source); model:<name> exports one XModel and its textures.
static int exportWeaponCmd(const std::string& ffPath, const std::string& weapon, const std::string& zoneSource) {
    zexport::Zone z;
    std::string err;
    if (!zexport::open(ffPath, z, err)) {
        std::printf("error: %s\n", err.c_str());
        return 1;
    }
    if (weapon.rfind("hex:", 0) == 0) {  // hex:<type>:<bytes>: first inline assets' struct bytes
        const uint32_t type = static_cast<uint32_t>(std::atoi(weapon.c_str() + 4));
        const int bytes = std::atoi(weapon.c_str() + weapon.find(':', 4) + 1);
        int shown = 0;
        for (const zone::LoadedAsset& a : z.sim.assets) {
            if (a.type != type || a.reference || shown++ >= 6) continue;
            const uint8_t* p = static_cast<const uint8_t*>(a.header);
            for (int i = 0; i < bytes; i++) std::printf("%02x%s", p[i], (i % 16 == 15) ? "\n" : " ");
            std::printf("\n");
        }
        return 0;
    }
    if (weapon.empty() || weapon.rfind("type:", 0) == 0) {  // list weapons, or type:<n> assets
        const uint32_t type = weapon.empty() ? IW4_WEAPON : static_cast<uint32_t>(std::atoi(weapon.c_str() + 5));
        for (const std::string& n : z.names(type)) std::printf("%s\n", n.c_str());
        return 0;
    }
    zexport::Options o;
    o.zoneSourceDir = zoneSource.empty() ? "zone_source" : zoneSource;
    o.overwrite = true;
    const char* game = std::getenv("IW4R_GAME");
    zexport::GameImages images(game ? game : "C:\\Program Files (x86)\\Steam\\steamapps\\common\\Call of Duty Modern Warfare 2");
    o.streamedImage = [&](const std::string& n, IwiImage& out) { return images.load(n, out); };
    std::map<std::string, std::string> matImages;
    if (const char* la = std::getenv("LOCALAPPDATA")) matImages = zexport::loadMaterialCache(std::string(la) + "\\iw4-radiant");
    o.materialImage = [&](const std::string& m) {
        auto it = matImages.find(m);
        return it == matImages.end() ? std::string() : it->second;
    };
    // The base level and common.ff: what the weapon's zone only names.
    const zexport::Related rel = zexport::relatedZones(ffPath);
    zexport::Zone baseZone, commonZone;
    if (!rel.baseLevel.empty()) {
        if (zexport::open(rel.baseLevel, baseZone, err)) o.more.push_back(&baseZone);
        else std::printf("  note: %s\n", err.c_str());
    }
    if (!rel.common.empty()) {
        if (zexport::open(rel.common, commonZone, err)) o.alwaysLoaded = &commonZone;
        else std::printf("  note: %s\n", err.c_str());
    }
    zexport::Report r;
    const bool isModel = weapon.rfind("model:", 0) == 0;  // model:<name>: one XModel + textures
    if (isModel ? !zexport::exportModel(z, weapon.substr(6), o, r, err) : !zexport::exportWeapon(z, weapon, o, r, err)) {
        std::printf("error: %s\n", err.c_str());
        return 1;
    }
    for (const std::string& w : r.written) std::printf("  wrote %s\n", w.c_str());
    for (const std::string& w : r.kept) std::printf("  kept %s\n", w.c_str());
    for (const std::string& w : r.warnings) std::printf("  warning: %s\n", w.c_str());
    std::printf("%zu file(s) written\n", r.written.size());
    return 0;
}

// ---- any asset: list <zone.ff> [type] / export <zone.ff> <type> <name> [zone_source] / catalog [search] ----
static std::string gameFolder() {
    const char* game = std::getenv("IW4R_GAME");
    return game ? game : "C:\\Program Files (x86)\\Steam\\steamapps\\common\\Call of Duty Modern Warfare 2";
}
static int typeArg(const std::string& t) {  // "weapon" / "xmodel" / "28"; -1 = unknown
    if (!t.empty() && std::isdigit(static_cast<unsigned char>(t[0]))) return std::atoi(t.c_str());
    for (uint32_t i = 0; i < 64; i++)
        if (t == zexport::typeName(i)) return static_cast<int>(i);
    return -1;
}
static int listCmd(const std::string& ffPath, const std::string& type) {
    zexport::Zone z;
    std::string err;
    if (!zexport::open(ffPath, z, err)) {
        std::printf("error: %s\n", err.c_str());
        return 1;
    }
    const int want = type.empty() ? -1 : typeArg(type);
    for (const zexport::AssetRef& a : zexport::listAssets(z))
        if (want < 0 || static_cast<int>(a.type) == want)
            std::printf("%-14s %s%s\n", zexport::typeName(a.type), a.name.c_str(), zexport::canExport(a.type) ? "" : "   (no exporter)");
    return 0;
}
static int exportCmd(const std::string& ffPath, const std::string& type, const std::string& name, const std::string& zoneSource) {
    const int t = typeArg(type);
    if (t < 0) {
        std::printf("error: unknown asset type %s\n", type.c_str());
        return 1;
    }
    zexport::Zone z, baseZone, commonZone;
    std::string err;
    if (!zexport::open(ffPath, z, err)) {
        std::printf("error: %s\n", err.c_str());
        return 1;
    }
    zexport::Options o;
    o.zoneSourceDir = zoneSource.empty() ? "zone_source" : zoneSource;
    o.overwrite = true;
    zexport::GameImages images(gameFolder());
    o.streamedImage = [&](const std::string& n, IwiImage& out) { return images.load(n, out); };
    std::map<std::string, std::string> matImages;
    if (const char* la = std::getenv("LOCALAPPDATA")) matImages = zexport::loadMaterialCache(std::string(la) + "\\iw4-radiant");
    o.materialImage = [&](const std::string& m) {
        auto it = matImages.find(m);
        return it == matImages.end() ? std::string() : it->second;
    };
    const zexport::Related rel = zexport::relatedZones(ffPath);
    if (!rel.baseLevel.empty() && zexport::open(rel.baseLevel, baseZone, err)) o.more.push_back(&baseZone);
    if (!rel.common.empty() && zexport::open(rel.common, commonZone, err)) o.alwaysLoaded = &commonZone;
    zexport::Report r;
    if (!zexport::exportAsset(z, static_cast<uint32_t>(t), name, o, r, err)) {
        std::printf("error: %s\n", err.c_str());
        return 1;
    }
    for (const std::string& w : r.written) std::printf("  wrote %s\n", w.c_str());
    for (const std::string& w : r.kept) std::printf("  kept %s\n", w.c_str());
    for (const std::string& w : r.warnings) std::printf("  warning: %s\n", w.c_str());
    std::printf("%zu file(s) written\n", r.written.size());
    return 0;
}
static int catalogCmd(const std::string& search) {
    const char* la = std::getenv("LOCALAPPDATA");
    zexport::Catalog c;
    zexport::buildCatalog(gameFolder(), la ? std::string(la) + "\\iw4-radiant" : "", c, [](size_t done, size_t total, const std::string& zone) {
        if (!zone.empty()) std::printf("  [%zu/%zu] %s\n", done + 1, total, zone.c_str());
        return true;
    });
    std::string want = search;
    for (char& ch : want) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    size_t shown = 0;
    for (const auto& e : c.entries) {
        if (want.empty()) continue;
        std::string n = e.name;
        for (char& ch : n) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
        if (n.find(want) == std::string::npos) continue;
        std::printf("%-14s %-48s %s\n", zexport::typeName(e.type), e.name.c_str(), c.zones[e.zone].c_str());
        shown++;
    }
    for (const std::string& f : c.failed) std::printf("  not loadable offline: %s\n", f.c_str());
    std::printf("%zu zones, %zu assets%s\n", c.zones.size(), c.entries.size(), want.empty() ? "" : (", " + std::to_string(shown) + " match").c_str());
    return 0;
}

// ---- menus: menudump <zone.ff> [out-dir] / menutest <zone.ff...> ----
static std::vector<const iw4::menuDef_t*> zoneMenus(const zexport::Zone& z) {
    std::vector<const iw4::menuDef_t*> out;
    for (const zone::LoadedAsset& a : z.sim.assets)
        if (a.type == 26 && !a.reference) out.push_back(static_cast<const iw4::menuDef_t*>(a.header));
    return out;
}
static int menuDump(const char* ff, const char* outDir) {
    zexport::Zone z;
    std::string err;
    if (!zexport::open(ff, z, err)) {
        std::printf("error: %s\n", err.c_str());
        return 1;
    }
    int files = 0;
    for (const zone::LoadedAsset& a : z.sim.assets) {
        if (a.type != 25 || a.reference) continue;
        const iw4::MenuList* l = static_cast<const iw4::MenuList*>(a.header);
        std::vector<const iw4::menuDef_t*> ms;
        for (int i = 0; i < l->menuCount; i++)
            if (l->menus[i] && l->menus[i]->window.name && l->menus[i]->window.name[0] != ',') ms.push_back(l->menus[i]);
        std::printf("%s: %d menu(s)%s\n", l->name, l->menuCount, ms.size() < size_t(l->menuCount) ? " (some defined in other zones)" : "");
        if (!outDir || ms.empty()) continue;
        std::string rel = l->name;
        if (rel.size() > 4 && rel.substr(rel.size() - 4) == ".txt") rel = rel.substr(0, rel.size() - 4) + ".menu";
        const std::filesystem::path p = std::filesystem::path(outDir) / rel;
        std::filesystem::create_directories(p.parent_path());
        std::ofstream(p, std::ios::binary) << menus::decompile(ms);
        files++;
    }
    // menus no list of this zone holds (standalone menu assets): one file each
    std::set<const void*> listed;
    for (const zone::LoadedAsset& a : z.sim.assets)
        if (a.type == 25 && !a.reference) {
            const iw4::MenuList* l = static_cast<const iw4::MenuList*>(a.header);
            for (int i = 0; i < l->menuCount; i++) listed.insert(l->menus[i]);
        }
    for (const iw4::menuDef_t* m : zoneMenus(z)) {
        if (listed.count(m) || !m->window.name) continue;
        std::printf("menu %s (not in a list)\n", m->window.name);
        if (!outDir) continue;
        const std::filesystem::path p = std::filesystem::path(outDir) / "ui" / (std::string(m->window.name) + ".menu");
        std::filesystem::create_directories(p.parent_path());
        std::ofstream(p, std::ios::binary) << menus::decompile({m});
        files++;
    }
    if (outDir) std::printf("wrote %d file(s) to %s\n", files, outDir);
    return 0;
}
static int menuTest(int n, char** ffs) {
    int bad = 0, total = 0;
    for (int f = 0; f < n; f++) {
        zexport::Zone z;
        std::string err;
        if (!zexport::open(ffs[f], z, err)) {
            std::printf("error: %s\n", err.c_str());
            return 1;
        }
        for (const iw4::menuDef_t* m : zoneMenus(z)) {
            total++;
            const std::string text = menus::decompile({m});
            auto file = std::make_shared<menus::File>();
            if (!menus::parse(text, std::string(m->window.name) + ".menu", *file) || file->menus.size() != 1) {
                std::printf("PARSE %s: %s\n", m->window.name, file->errors.empty() ? "no menu" : file->errors[0].c_str());
                bad++;
                continue;
            }
            std::string d = menus::compare(*m, *file->menus[0]);
            if (!d.empty()) {
                std::printf("SOURCE %s\n", d.c_str());
                bad++;
                continue;
            }
            // through a zone and the offline loader
            std::vector<uint8_t> img = buildZoneImage({buildMenuList("ui/test.menu", file)});
            zone::SimulatedZone sim;
            if (!zone::simulateLoad(img, sim, err)) {
                std::printf("LOAD %s: %s\n", m->window.name, err.c_str());
                bad++;
                continue;
            }
            const iw4::menuDef_t* back = nullptr;
            for (const zone::LoadedAsset& a : sim.assets)
                if (a.type == 26) back = static_cast<const iw4::menuDef_t*>(a.header);
            d = back ? menus::compare(*m, *back) : "no menu after loading";
            if (!d.empty()) {
                std::printf("ZONE %s\n", d.c_str());
                bad++;
            }
        }
    }
    std::printf("%d/%d menus round-trip (source and zone)\n", total - bad, total);
    return bad ? 1 : 0;
}

// accuexport <zone.ff> <zone_source>: the zone's weapon accuracy graphs as .accu files
static int accuExport(const char* ff, const char* zoneSource) {
    zexport::Zone z;
    std::string err;
    if (!zexport::open(ff, z, err)) {
        std::printf("error: %s\n", err.c_str());
        return 1;
    }
    zexport::Options o;
    o.zoneSourceDir = zoneSource;
    zexport::Report r;
    zexport::exportAccuracyGraphs(z, o, r);
    for (const std::string& f : r.written) std::printf("wrote %s\n", f.c_str());
    for (const std::string& f : r.kept) std::printf("kept %s (already there)\n", f.c_str());
    return 0;
}
// TEMP trprobe <ff...>
static int trProbe(int n, char** ffs) {
    for (int f = 0; f < n; f++) {
        zexport::Zone z;
        std::string err;
        if (!zexport::open(ffs[f], z, err)) {
            std::printf("error: %s\n", err.c_str());
            continue;
        }
        for (const zone::LoadedAsset& a : z.sim.assets) {
            if (a.type != 40) continue;
            const iw4::TracerDef* t = static_cast<const iw4::TracerDef*>(a.header);
            std::printf("%s %s%s mat=%s interval=%u speed=%g len=%g width=%g screw=%g/%g colors:", ffs[f], t->name, a.reference ? " (ref)" : "",
                        t->material && t->material->info.name ? t->material->info.name : "-", t->drawInterval, t->speed, t->beamLength, t->beamWidth,
                        t->screwRadius, t->screwDist);
            for (int c = 0; c < 5; c++) std::printf(" [%g %g %g %g]", t->colors[c][0], t->colors[c][1], t->colors[c][2], t->colors[c][3]);
            std::printf("\n");
            if (!a.reference && t->material && t->material->info.name && t->material->info.name[0] != ',') {
                const iw4::Material* m = t->material;
                const uint8_t* b = reinterpret_cast<const uint8_t*>(m);
                std::printf("   material techset=%s tex=%d const=%d sb=%d flags=%02x cam=%d sort=%d info:", m->techniqueSet ? m->techniqueSet->name : "-", m->textureCount,
                            m->constantCount, m->stateBitsCount, uint8_t(m->stateFlags), m->cameraRegion, b[9]);
                for (int i = 8; i < 80; i++) std::printf(" %02x", b[i]);
                std::printf("\n");
                for (int i = 0; i < m->textureCount; i++) {
                    const uint8_t* td = reinterpret_cast<const uint8_t*>(&m->textureTable[i]);
                    std::printf("   tex %02x%02x%02x%02x %c%c s%02x sem%d %s\n", td[0], td[1], td[2], td[3], td[4], td[5], td[6], td[7],
                                m->textureTable[i].u.image && m->textureTable[i].u.image->name ? m->textureTable[i].u.image->name : "-");
                }
                for (int i = 0; i < m->constantCount; i++)
                    std::printf("   const %.12s %g %g %g %g\n", m->constantTable[i].name, m->constantTable[i].literal[0], m->constantTable[i].literal[1],
                                m->constantTable[i].literal[2], m->constantTable[i].literal[3]);
                for (int i = 0; i < m->stateBitsCount; i++) std::printf("   sb %08x %08x\n", m->stateBitsTable[i].loadBits[0], m->stateBitsTable[i].loadBits[1]);
            }
        }
    }
    return 0;
}

int main(int argc, char** argv) {
    if (argc >= 3 && std::string(argv[1]) == "trprobe") return trProbe(argc - 2, argv + 2);
    if (argc >= 4 && std::string(argv[1]) == "accuexport") return accuExport(argv[2], argv[3]);
    if (argc >= 3 && std::string(argv[1]) == "menudump") return menuDump(argv[2], argc >= 4 ? argv[3] : nullptr);
    if (argc >= 3 && std::string(argv[1]) == "menutest") return menuTest(argc - 2, argv + 2);
    // Strip --mp / --sp (pick the game for the live* commands) wherever they appear.
    int n = 1;
    for (int i = 1; i < argc; i++) {
        std::string a = argv[i];
        if (a == "--mp") gLiveGame = "iw4mp.exe";
        else if (a == "--sp") gLiveGame = "iw4sp.exe";
        else if (a == "--cpubake") gCpuBake = true;
        else argv[n++] = argv[i];
    }
    argc = n;
    if (argc >= 3 && std::string(argv[1]) == "info") return info(argv[2]);
    if (argc >= 4 && std::string(argv[1]) == "rebuild") return rebuild(argv[2], argv[3]);
    if (argc >= 4 && std::string(argv[1]) == "compile") return compile(argv[2], argv[3]);
    if (argc >= 4 && std::string(argv[1]) == "lightviz") return lightViz(argv[2], argv[3], argc >= 5 ? argv[4] : nullptr, argc >= 6 ? argv[5] : nullptr);
    if (argc >= 3 && std::string(argv[1]) == "bakebench") return bakeBench(argv[2], argc >= 4 ? argv[3] : nullptr);
    if (argc >= 3 && std::string(argv[1]) == "verify") return verify(argv[2]);
    // modelverts <stock.ff> <ours.ff> <xmodel>: the stock tangent convention (from its first surface) and how
    // our compiled vertices compare with stock ones at the same position + UV (normal, tangent, sign, colour).
    if (argc >= 5 && std::string(argv[1]) == "modelverts") {
        zexport::Zone a, b;
        std::string err;
        if (!zexport::open(argv[2], a, err) || !zexport::open(argv[3], b, err)) { std::printf("%s\n", err.c_str()); return 1; }
        auto unpack = [](uint32_t p, float* v) {
            const uint8_t* c = reinterpret_cast<const uint8_t*>(&p);
            const float s = (c[3] - -192.0f) / 32385.0f;
            for (int i = 0; i < 3; i++) v[i] = (c[i] - 127.0f) * s;
        };
        struct V { float pos[3], bs; uint32_t col, uv, n, t; };
        auto verts = [&](const zexport::Zone& z, std::map<std::string, std::vector<V>>& out) {
            const auto* m = static_cast<const iw4::XModel*>(z.find(IW4_XMODEL, argv[4]));
            if (!m) return;
            const iw4::XModelLodInfo& li = m->lodInfo[0];
            const iw4::XSurface* sfs = li.modelSurfs && li.modelSurfs->surfs ? li.modelSurfs->surfs : li.surfs;
            for (int s = 0; s < li.numsurfs; s++) {
                const iw4::Material* mat = m->materialHandles[li.surfIndex + s];
                std::string mn = mat && mat->info.name ? mat->info.name : "?";
                if (!mn.empty() && mn[0] == ',') mn = mn.substr(1);
                for (int i = 0; i < sfs[s].vertCount; i++) {
                    V v;
                    std::memcpy(&v, reinterpret_cast<const uint8_t*>(sfs[s].verts0) + 32 * i, 32);
                    out[mn].push_back(v);
                }
            }
        };
        {  // stock convention: tangent vs dP/du, dP/dv; binormalSign vs cross(n, t) . dP/dv
            const auto* m = static_cast<const iw4::XModel*>(a.find(IW4_XMODEL, argv[4]));
            const iw4::XModelLodInfo& li = m->lodInfo[0];
            const iw4::XSurface* sfs = li.modelSurfs && li.modelSurfs->surfs ? li.modelSurfs->surfs : li.surfs;
            const iw4::XSurface& sf = sfs[0];
            auto half = [](uint16_t h) {
                const int e = (h >> 10) & 31, mnt = h & 1023;
                float v = e == 0 ? mnt / 1024.0f * std::pow(2.0f, -14.0f) : (1 + mnt / 1024.0f) * std::pow(2.0f, float(e - 15));
                return (h & 0x8000) ? -v : v;
            };
            int stat[8] = {};
            for (int t = 0; t < sf.triCount; t++) {
                V v[3];
                for (int k = 0; k < 3; k++)
                    std::memcpy(&v[k], reinterpret_cast<const uint8_t*>(sf.verts0) + 32 * sf.triIndices[3 * t + k], 32);
                float uv[3][2];
                for (int k = 0; k < 3; k++) uv[k][0] = half(uint16_t(v[k].uv & 0xffff)), uv[k][1] = half(uint16_t(v[k].uv >> 16));
                float e1[3], e2[3];
                for (int k = 0; k < 3; k++) e1[k] = v[1].pos[k] - v[0].pos[k], e2[k] = v[2].pos[k] - v[0].pos[k];
                const float du1 = uv[1][0] - uv[0][0], dv1 = uv[1][1] - uv[0][1], du2 = uv[2][0] - uv[0][0], dv2 = uv[2][1] - uv[0][1];
                const float det = du1 * dv2 - du2 * dv1;
                if (std::fabs(det) < 1e-8f) continue;
                float dpdu[3], dpdv[3];
                for (int k = 0; k < 3; k++) dpdu[k] = (e1[k] * dv2 - e2[k] * dv1) / det, dpdv[k] = (e2[k] * du1 - e1[k] * du2) / det;
                auto nrm = [](float* x) { float l = std::sqrt(x[0] * x[0] + x[1] * x[1] + x[2] * x[2]); if (l > 0) for (int k = 0; k < 3; k++) x[k] /= l; };
                nrm(dpdu), nrm(dpdv);
                float n[3], tg[3];
                unpack(v[0].n, n), unpack(v[0].t, tg);
                const float a0 = tg[0] * dpdu[0] + tg[1] * dpdu[1] + tg[2] * dpdu[2], a1 = tg[0] * dpdv[0] + tg[1] * dpdv[1] + tg[2] * dpdv[2];
                if (a0 > 0.9f) stat[0]++; else if (a0 < -0.9f) stat[1]++; else if (a1 > 0.9f) stat[2]++; else if (a1 < -0.9f) stat[3]++; else stat[4]++;
                const float c[3] = {n[1] * tg[2] - n[2] * tg[1], n[2] * tg[0] - n[0] * tg[2], n[0] * tg[1] - n[1] * tg[0]};
                // the other UV axis vs cross(n,t)*sign
                const float* other = std::fabs(a0) > std::fabs(a1) ? dpdv : dpdu;
                const float d = (c[0] * other[0] + c[1] * other[1] + c[2] * other[2]) * v[0].bs;
                if (d > 0.5f) stat[5]++; else if (d < -0.5f) stat[6]++; else stat[7]++;
            }
            std::printf("stock tangent: +dPdu %d, -dPdu %d, +dPdv %d, -dPdv %d, other %d | sign*cross(n,t).otherAxis: + %d, - %d, ? %d\n", stat[0],
                        stat[1], stat[2], stat[3], stat[4], stat[5], stat[6], stat[7]);
        }
        // Every triangle: vertex normals against the face normal (clockwise = front), per zone.
        for (const zexport::Zone* zz : {&a, &b}) {
            const auto* m = static_cast<const iw4::XModel*>(zz->find(IW4_XMODEL, argv[4]));
            if (!m) continue;
            const iw4::XModelLodInfo& li = m->lodInfo[0];
            const iw4::XSurface* sfs = li.modelSurfs && li.modelSurfs->surfs ? li.modelSurfs->surfs : li.surfs;
            int agree = 0, against = 0, side = 0, zeroN = 0;
            uint32_t colMin = 0xffffffff;
            for (int s = 0; s < li.numsurfs; s++)
                for (int t = 0; t < sfs[s].triCount; t++) {
                    V v[3];
                    for (int k = 0; k < 3; k++)
                        std::memcpy(&v[k], reinterpret_cast<const uint8_t*>(sfs[s].verts0) + 32 * sfs[s].triIndices[3 * t + k], 32);
                    float e1[3], e2[3];
                    for (int k = 0; k < 3; k++) e1[k] = v[1].pos[k] - v[0].pos[k], e2[k] = v[2].pos[k] - v[0].pos[k];
                    const float g[3] = {e1[1] * e2[2] - e1[2] * e2[1], e1[2] * e2[0] - e1[0] * e2[2], e1[0] * e2[1] - e1[1] * e2[0]};
                    const float gl = std::sqrt(g[0] * g[0] + g[1] * g[1] + g[2] * g[2]);
                    if (gl < 1e-9f) continue;
                    for (int k = 0; k < 3; k++) {
                        float n[3];
                        unpack(v[k].n, n);
                        const float nl = std::sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
                        if (nl < 0.5f) { zeroN++; continue; }
                        const float d = (g[0] * n[0] + g[1] * n[1] + g[2] * n[2]) / (gl * nl);
                        if (d < -0.3f) agree++;  // clockwise front: cross(b-a, c-a) points away from the normal
                        else if (d > 0.3f) against++;
                        else side++;
                        colMin = std::min(colMin, v[k].col);
                    }
                }
            std::printf("%s: vertex normal vs clockwise face: agree %d, opposite %d, sideways %d, zero-length %d\n", zz == &a ? "stock" : "ours ",
                        agree, against, side, zeroN);
            std::map<uint32_t, int> cols;
            int signNeg = 0, total = 0;
            for (int s = 0; s < li.numsurfs; s++)
                for (int i = 0; i < sfs[s].vertCount; i++) {
                    V v;
                    std::memcpy(&v, reinterpret_cast<const uint8_t*>(sfs[s].verts0) + 32 * i, 32);
                    cols[v.col]++, total++, signNeg += v.bs < 0;
                }
            std::printf("       %d verts, binormalSign<0 %d; colours:", total, signNeg);
            std::vector<std::pair<int, uint32_t>> top;
            for (auto& [c, k] : cols) top.push_back({k, c});
            std::sort(top.rbegin(), top.rend());
            for (size_t i = 0; i < top.size() && i < 6; i++) std::printf(" %08x x%d", top[i].second, top[i].first);
            std::printf("\n");
        }
        std::map<std::string, std::vector<V>> va, vb;
        verts(a, va);
        verts(b, vb);
        for (auto& [mn, list] : vb) {
            auto it = va.find(mn);
            if (it == va.end()) { std::printf("%s: not in stock\n", mn.c_str()); continue; }
            int matched = 0, badN = 0, badT = 0, badSign = 0, badCol = 0, shown = 0;
            for (const V& o : list) {
                const V* best = nullptr;
                for (const V& s : it->second)
                    if (std::fabs(s.pos[0] - o.pos[0]) < 0.01f && std::fabs(s.pos[1] - o.pos[1]) < 0.01f && std::fabs(s.pos[2] - o.pos[2]) < 0.01f && s.uv == o.uv) {
                        best = &s;
                        break;
                    }
                if (!best) continue;
                matched++;
                float n0[3], n1[3], t0[3], t1[3];
                unpack(best->n, n0), unpack(o.n, n1), unpack(best->t, t0), unpack(o.t, t1);
                const float dn = n0[0] * n1[0] + n0[1] * n1[1] + n0[2] * n1[2], dt = t0[0] * t1[0] + t0[1] * t1[1] + t0[2] * t1[2];
                const bool bn = dn < 0.9f, bt = dt < 0.9f, bsg = (best->bs < 0) != (o.bs < 0), bc = best->col != o.col;
                badN += bn, badT += bt, badSign += bsg, badCol += bc;
                if ((bn || bt || bsg || bc) && shown++ < 4)
                    std::printf("  pos %g %g %g: n %.2f %.2f %.2f vs %.2f %.2f %.2f | t %.2f %.2f %.2f vs %.2f %.2f %.2f | sign %g vs %g | col %08x vs %08x\n",
                                o.pos[0], o.pos[1], o.pos[2], n0[0], n0[1], n0[2], n1[0], n1[1], n1[2], t0[0], t0[1], t0[2], t1[0], t1[1], t1[2],
                                best->bs, o.bs, best->col, o.col);
            }
            std::printf("%s: %zu ours, %d matched stock; normal off %d, tangent off %d, sign off %d, colour off %d\n", mn.c_str(), list.size(), matched,
                        badN, badT, badSign, badCol);
        }
        return 0;
    }
    if (argc >= 3 && std::string(argv[1]) == "lightgrid") {  // lightgrid <zone.ff>: the GfxWorld light grid's layout + colour stats
        zexport::Zone z;
        std::string err;
        if (!zexport::open(argv[2], z, err)) {
            std::printf("%s\n", err.c_str());
            return 1;
        }
        const iw4::GfxWorld* g = nullptr;
        for (const auto& a : z.sim.assets)
            if (a.type == IW4_GFXWORLD && !a.reference) g = static_cast<const iw4::GfxWorld*>(a.header);
        if (!g) {
            std::printf("no GfxWorld\n");
            return 1;
        }
        const iw4::GfxLightGrid& lg = g->lightGrid;
        std::printf("lightgrid: mins %u %u %u maxs %u %u %u rowAxis %u colAxis %u rawRowData %u entries %u colours %u lastSun %u regions %d\n",
                    lg.mins[0], lg.mins[1], lg.mins[2], lg.maxs[0], lg.maxs[1], lg.maxs[2], lg.rowAxis, lg.colAxis, lg.rawRowDataSize, lg.entryCount,
                    lg.colorCount, lg.lastSunPrimaryLightIndex, int(lg.hasLightRegions));
        if (lg.colors && lg.colorCount) {
            double sum[3] = {}, mn = 255, mx = 0;
            for (unsigned c = 0; c < lg.colorCount; c++)
                for (int d = 0; d < 56; d++)
                    for (int k = 0; k < 3; k++) {
                        const double v = lg.colors[c].rgb[d][k];
                        sum[k] += v, mn = std::min(mn, v), mx = std::max(mx, v);
                    }
            const double n = 56.0 * lg.colorCount;
            std::printf("  colours avg %.1f %.1f %.1f min %.0f max %.0f\n", sum[0] / n, sum[1] / n, sum[2] / n, mn, mx);
        }
        if (lg.entries && lg.entryCount) {
            std::map<int, int> prim, needs;
            unsigned badIdx = 0;
            for (unsigned i = 0; i < lg.entryCount; i++) {
                prim[lg.entries[i].primaryLightIndex]++, needs[lg.entries[i].needsTrace]++;
                badIdx += lg.entries[i].colorsIndex >= lg.colorCount;
            }
            std::printf("  entries by primary light:");
            for (auto [p, k] : prim) std::printf(" %d:%d", p, k);
            std::printf("  needsTrace:");
            for (auto [p, k] : needs) std::printf(" %d:%d", p, k);
            std::printf("  colour index out of range: %u\n", badIdx);
        }
        if (lg.rowDataStart && lg.rawRowData) {
            const unsigned rows = lg.maxs[lg.rowAxis] - lg.mins[lg.rowAxis] + 1u;
            std::printf("  rows %u, rowDataStart[0..3]:", rows);
            for (unsigned r = 0; r < rows && r < 4; r++) std::printf(" %u", lg.rowDataStart[r]);
            std::printf("  rawRowData[0..15]:");
            for (unsigned i = 0; i < lg.rawRowDataSize && i < (std::getenv("IW4R_ROWBYTES") ? 160u : 16u); i++) std::printf(" %02x", static_cast<uint8_t>(lg.rawRowData[i]));
            std::printf("\n");
        }
        if (const char* dumpTo = std::getenv("IW4R_ROWDUMP"); dumpTo && lg.rowDataStart && lg.rawRowData) {  // rows u32, rowDataStart, raw
            std::ofstream o(dumpTo, std::ios::binary);
            const uint32_t rows = lg.maxs[lg.rowAxis] - lg.mins[lg.rowAxis] + 1u;
            o.write(reinterpret_cast<const char*>(&rows), 4);
            o.write(reinterpret_cast<const char*>(&lg.entryCount), 4);
            o.write(reinterpret_cast<const char*>(lg.rowDataStart), 2 * rows);
            o.write(lg.rawRowData, lg.rawRowDataSize);
        }
        // lightgrid <zone.ff> x y z: the entry at a point (cells 32 x 32 x 64, offset 131072) and its 56 colours.
        if (argc >= 6 && lg.rowDataStart && lg.rawRowData && lg.entries) {
            const double p[3] = {std::atof(argv[3]), std::atof(argv[4]), std::atof(argv[5])};
            int cell[3];
            for (int k = 0; k < 3; k++) cell[k] = static_cast<int>(std::floor((p[k] + 131072.0) / (k == 2 ? 64 : 32)));
            const int ra = static_cast<int>(lg.rowAxis), ca = static_cast<int>(lg.colAxis);
            const int row = cell[ra] - lg.mins[ra];
            if (row < 0 || cell[ra] > lg.maxs[ra] || lg.rowDataStart[row] == 0xFFFF) {
                std::printf("  %g %g %g: no row\n", p[0], p[1], p[2]);
                return 0;
            }
            const uint8_t* rd = reinterpret_cast<const uint8_t*>(lg.rawRowData) + 4u * lg.rowDataStart[row];
            auto u16 = [&](int o) { return static_cast<unsigned>(rd[o] | (rd[o + 1] << 8)); };
            const unsigned colStart = u16(0), colCount = u16(2), zStart = u16(4), zCount = u16(6);
            uint32_t entry;
            std::memcpy(&entry, rd + 8, 4);
            std::printf("  row %d: colStart %u cols %u zStart %u zCount %u firstEntry %u\n", row, colStart, colCount, zStart, zCount, entry);
            int col = cell[ca] - static_cast<int>(colStart);
            const uint8_t* run = rd + 12;
            int found = -1;
            for (unsigned c = 0; c < colCount && found < 0;) {
                const unsigned n = run[0], zc = run[1], zs = run[2];
                for (unsigned k = 0; k < n && found < 0; k++, c++) {
                    if (static_cast<int>(c) == col) {
                        const int z = cell[2] - static_cast<int>(zStart) - static_cast<int>(zs);
                        found = (z >= 0 && z < static_cast<int>(zc)) ? static_cast<int>(entry) + z : -2;
                    }
                    entry += zc;
                }
                run += zc ? (zCount > 255 ? 4 : 3) : 2;  // empty runs have no zStart; 2-byte zStart past 255 z-cells
            }
            if (found < 0) {
                std::printf("  %g %g %g: not covered\n", p[0], p[1], p[2]);
                return 0;
            }
            const iw4::GfxLightGridEntry& en = lg.entries[found];
            std::printf("  %g %g %g: entry %d colorsIndex %u primary %d needsTrace %d\n", p[0], p[1], p[2], found, en.colorsIndex,
                        int(en.primaryLightIndex), int(en.needsTrace));
            if (en.colorsIndex < lg.colorCount)
                for (int d = 0; d < 56; d++)
                    std::printf("%s%3u %3u %3u", d % 8 == 0 ? "\n   " : " | ", lg.colors[en.colorsIndex].rgb[d][0], lg.colors[en.colorsIndex].rgb[d][1],
                                lg.colors[en.colorsIndex].rgb[d][2]);
            std::printf("\n");
        }
        return 0;
    }
    if (argc >= 4 && std::string(argv[1]) == "modelbones") {  // modelbones <zone.ff> <xmodel>: bone parents/quats/trans/baseMat
        zexport::Zone z;
        std::string err;
        if (!zexport::open(argv[2], z, err)) {
            std::printf("%s\n", err.c_str());
            return 1;
        }
        const auto* m = static_cast<const iw4::XModel*>(z.find(IW4_XMODEL, argv[3]));
        if (!m) {
            std::printf("%s: no inline xmodel %s\n", argv[2], argv[3]);
            return 1;
        }
        std::printf("bones %d roots %d surfs %d lodRampType %d scale %g numLods %d maxLoadedLod %d collLod %d flags 0x%02x contents 0x%x radius %g bad %d\n",
                    m->numBones, m->numRootBones, m->numsurfs, m->lodRampType, m->scale, m->numLods, m->maxLoadedLod, int(static_cast<int8_t>(m->collLod)),
                    m->flags, m->contents, m->radius, int(m->bad));
        std::printf("  bounds mid %.2f %.2f %.2f half %.2f %.2f %.2f  noScalePartBits %08x %08x %08x %08x %08x %08x\n", m->bounds.midPoint[0],
                    m->bounds.midPoint[1], m->bounds.midPoint[2], m->bounds.halfSize[0], m->bounds.halfSize[1], m->bounds.halfSize[2],
                    m->noScalePartBits[0], m->noScalePartBits[1], m->noScalePartBits[2], m->noScalePartBits[3], m->noScalePartBits[4],
                    m->noScalePartBits[5]);
        for (int l = 0; l < m->numLods; l++) {
            const iw4::XModelLodInfo& li = m->lodInfo[l];
            std::printf("  lod %d: partBits %08x %08x %08x %08x %08x %08x lod %d smc %d/%d/%d\n", l, li.partBits[0], li.partBits[1], li.partBits[2],
                        li.partBits[3], li.partBits[4], li.partBits[5], li.lod, li.smcBaseIndexPlusOne, li.smcSubIndexMask, li.smcBucket);
        }
        if (m->partClassification) {
            std::printf("  partClassification:");
            for (int i = 0; i < m->numBones; i++) std::printf(" %d", m->partClassification[i]);
            std::printf("\n");
        }
        for (int i = 0; i < m->numBones; i++) {
            const uint16_t s = m->boneNames[i];
            const std::string nm = s < z.sim.scriptStrings.size() ? z.sim.scriptStrings[s] : "?";
            int par = -1;
            float t[3] = {};
            short q[4] = {};
            if (i >= m->numRootBones) {
                par = i - m->parentList[i - m->numRootBones];
                if (m->trans) std::memcpy(t, m->trans + 3 * (i - m->numRootBones), 12);
                if (m->quats) std::memcpy(q, m->quats + 4 * (i - m->numRootBones), 8);
            }
            const auto& b = m->baseMat[i];
            std::printf("%2d %-28s par %2d trans %8.3f %8.3f %8.3f q %6d %6d %6d %6d | base t %8.3f %8.3f %8.3f\n", i, nm.c_str(), par, t[0], t[1],
                        t[2], q[0], q[1], q[2], q[3], b.trans[0], b.trans[1], b.trans[2]);
        }
        for (int l = 0; l < m->numLods; l++) {
            const iw4::XModelLodInfo& li = m->lodInfo[l];
            int tris = 0, verts = 0;
            const iw4::XSurface* sfs = li.modelSurfs && li.modelSurfs->surfs ? li.modelSurfs->surfs : li.surfs;
            for (int s = 0; sfs && s < li.numsurfs; s++) tris += sfs[s].triCount, verts += sfs[s].vertCount;
            std::printf("lod %d dist %g: %d surfs, %d verts, %d tris\n", l, li.dist, li.numsurfs, verts, tris);
            for (int s = 0; l == 0 && sfs && s < li.numsurfs; s++) {
                const iw4::XSurface& sf = sfs[s];
                const iw4::Material* mat = m->materialHandles ? m->materialHandles[li.surfIndex + s] : nullptr;
                std::printf("  surf %2d %5d verts %5d tris deformed %d blend %d/%d/%d/%d rigid lists %u parts %08x %08x  %s\n", s, sf.vertCount, sf.triCount,
                            int(sf.deformed), sf.vertInfo.vertCount[0], sf.vertInfo.vertCount[1], sf.vertInfo.vertCount[2],
                            sf.vertInfo.vertCount[3], sf.vertListCount, unsigned(sf.partBits[0]), unsigned(sf.partBits[1]), mat && mat->info.name ? mat->info.name : "?");
                if (mat && mat->info.name && mat->info.name[0] != ',') {  // header bytes 8..87 (no pointers)
                    const uint8_t* mb = reinterpret_cast<const uint8_t*>(mat);
                    std::printf("           header[8..88):");
                    for (int i = 8; i < 88; i++) std::printf("%s%02x", i % 8 == 0 ? " " : "", mb[i]);
                    const char* ts = matTechset(mb);
                    std::printf("\n           techset %s\n", ts);
                    for (int t = 0; mat->textureTable && t < mat->textureCount; t++) {
                        const iw4::MaterialTextureDef& td = mat->textureTable[t];
                        const char* img = td.semantic != 11 && td.u.image && td.u.image->name ? td.u.image->name : "?";
                        std::printf("           tex %08x %c..%c sampler %02x semantic %d %s\n", td.nameHash, td.nameStart, td.nameEnd,
                                    unsigned(uint8_t(td.samplerState)), int(td.semantic), img);
                    }
                    for (int c = 0; mat->constantTable && c < mat->constantCount; c++)
                        std::printf("           const %.12s %g %g %g %g\n", mat->constantTable[c].name, mat->constantTable[c].literal[0],
                                    mat->constantTable[c].literal[1], mat->constantTable[c].literal[2], mat->constantTable[c].literal[3]);
                }
                if (mat && mat->info.name && mat->info.name[0] != ',' && mat->stateBitsTable) {
                    std::printf("           stateBits:");
                    for (int i = 0; i < mat->stateBitsCount; i++)
                        std::printf(" %08x/%08x", mat->stateBitsTable[i].loadBits[0], mat->stateBitsTable[i].loadBits[1]);
                    std::printf("\n");
                }
                // Rigid runs: the bone of each and the bounds of its vertices.
                for (unsigned rl = 0, v0 = 0; sf.vertList && rl < sf.vertListCount; rl++) {
                    const iw4::XRigidVertList& r = sf.vertList[rl];
                    float mn[3] = {1e30f, 1e30f, 1e30f}, mx[3] = {-1e30f, -1e30f, -1e30f};
                    for (unsigned i = v0; i < v0 + r.vertCount && i < sf.vertCount; i++) {
                        const float* p = reinterpret_cast<const float*>(reinterpret_cast<const uint8_t*>(sf.verts0) + 32 * i);
                        for (int k = 0; k < 3; k++) mn[k] = std::min(mn[k], p[k]), mx[k] = std::max(mx[k], p[k]);
                    }
                    const int bone = r.boneOffset / 64;
                    const uint16_t bs = bone < m->numBones ? m->boneNames[bone] : 0;
                    std::printf("           rigid bone %d %s: tris %u+%u, %u verts, bounds %.2f %.2f %.2f .. %.2f %.2f %.2f\n", bone,
                                bs < z.sim.scriptStrings.size() ? z.sim.scriptStrings[bs].c_str() : "?", unsigned(r.triOffset), unsigned(r.triCount), unsigned(r.vertCount), mn[0], mn[1], mn[2], mx[0],
                                mx[1], mx[2]);
                    v0 += r.vertCount;
                }
            }
        }
        return 0;
    }
    if (argc >= 3 && std::string(argv[1]) == "list") return listCmd(argv[2], argc >= 4 ? argv[3] : "");
    if (argc >= 5 && std::string(argv[1]) == "export") return exportCmd(argv[2], argv[3], argv[4], argc >= 6 ? argv[5] : "");
    if (argc >= 2 && std::string(argv[1]) == "catalog") return catalogCmd(argc >= 3 ? argv[2] : "");
    if (argc >= 3 && std::string(argv[1]) == "exportweapon")
        return exportWeaponCmd(argv[2], argc >= 4 ? argv[3] : "", argc >= 5 ? argv[4] : "");
    if (argc >= 3 && std::string(argv[1]) == "dump") return dump(argv[2], argc >= 4 ? argv[3] : ".");
    if (argc >= 3 && std::string(argv[1]) == "import") return importMap(argv[2], argc >= 4 ? argv[3] : "");
    if (argc >= 4 && std::string(argv[1]) == "stockcontents") return stockContents(argv[2], argv[3]);
    if (argc >= 2 && std::string(argv[1]) == "livedump") return liveDump(argc >= 3 ? argv[2] : "");
    if (argc >= 2 && std::string(argv[1]) == "liveprobe") return liveProbe();
    if (argc >= 2 && std::string(argv[1]) == "liveweapon") return liveWeapon(argc >= 3 ? argv[2] : nullptr);
    if (argc >= 2 && std::string(argv[1]) == "liveworld") return liveWorld();
    if (argc >= 3 && std::string(argv[1]) == "matdefs") return matDefs(argc - 2, argv + 2);
    if (argc >= 4 && std::string(argv[1]) == "refprobe") return refProbe(argc - 2, argv + 2);
    if (argc >= 3 && std::string(argv[1]) == "modelprobe") return modelProbe(argv[2]);
    if (argc >= 3 && std::string(argv[1]) == "fxprobe") return fxProbe(argc - 2, argv + 2);
    if (argc >= 3 && std::string(argv[1]) == "efxcheck") return efxCheck(argc - 2, argv + 2);
    if (argc >= 3 && std::string(argv[1]) == "animprobe") return animProbe(argv[2]);
    if (argc >= 3 && std::string(argv[1]) == "neutrallut") {  // a strip LUT to grade in an image editor
        std::string err;
        const int size = argc >= 4 ? std::atoi(argv[3]) : 32;
        if (!light::saveNeutralStripLut(argv[2], size, err)) {
            std::printf("error: %s\n", err.c_str());
            return 1;
        }
        std::printf("wrote %s (neutral %dx%dx%d LUT strip)\n", argv[2], size, size, size);
        return 0;
    }
    if (argc >= 3 && std::string(argv[1]) == "livemodels") return liveModels(argc - 2, argv + 2);
    std::printf("usage:\n"
                "  iw4r_zone info <in.ff>\n"
                "  iw4r_zone rebuild <in.ff> <out.ff>\n"
                "  iw4r_zone compile <map.map> <out.ff>\n"
                "  iw4r_zone verify <in.ff>\n"
                "  iw4r_zone dump <in.ff> [out-dir]\n"
                "  iw4r_zone list <in.ff> [type]   (inline assets by type; type = name or number)\n"
                "  iw4r_zone export <in.ff> <type> <name> [zone_source]   (one asset -> zone_source)\n"
                "  iw4r_zone catalog [search]   (every game zone's assets, cached; IW4R_GAME = game folder)\n"
                "  iw4r_zone menudump <in.ff> [out-dir]   (menus -> .menu source)\n"
                "  iw4r_zone menutest <in.ff...>   (stock menus: decompile, compile, load, compare)\n"
                "  iw4r_zone accuexport <in.ff> <zone_source>   (weapon AI accuracy graphs -> accuracy/*.accu)\n"
                "  iw4r_zone import <map.ff> [out.map]\n"
                "  iw4r_zone stockcontents <map.ff> <map.map>   (copy stock brush contents + glass onto an older import)\n"
                "  iw4r_zone livedump [out.map]   (reads the running iw4mp.exe or iw4sp.exe; load a map first)\n"
                "  iw4r_zone liveprobe | livemodels <name...>\n"
                "  iw4r_zone neutrallut <out.png> [size]   (identity colour-grade LUT strip, default 32)\n"
                "  --mp / --sp pick the game (compile default MP; live* default: whichever is running)\n");
    return 1;
}
