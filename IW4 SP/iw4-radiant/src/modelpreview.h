#pragma once
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include "renderer.h"

// zone_source models as preview meshes (for the 3D view, the Models browser and Asset Manager
// thumbnails), built with the compiler's own options so they look like what the game will get.
namespace modelpreview {

struct ModelInfo {
    std::string name;
    size_t tris = 0, verts = 0, bones = 0, surfaces = 0;
    Vec3 size;
    std::vector<std::string> textures;
};

// Everything read from a zone_source folder, ready to hand to the renderer (no GPU work yet).
struct Prepared {
    std::string dir;
    std::vector<std::shared_ptr<live::LiveModel>> models;
    std::vector<std::pair<std::string, std::string>> textures;  // preview material -> image file
    std::vector<ModelInfo> infos;
    std::vector<std::string> log;
};

// Reads and builds every zone_source/xmodels model (slow: parses the exports). Any thread.
Prepared prepare(const std::string& zoneSourceDir);

// Puts prepared models into `library` (by live::modelKey) and registers their textures with the
// renderer. infos (optional) gets one entry per model. UI thread. Returns the model count.
size_t apply(Prepared& p, Renderer& renderer, live::LiveModelLibrary& library, std::vector<ModelInfo>* infos,
             const std::function<void(const std::string&)>& log);

// prepare + apply, blocking.
size_t load(const std::string& zoneSourceDir, Renderer& renderer, live::LiveModelLibrary& library, std::vector<ModelInfo>* infos,
            const std::function<void(const std::string&)>& log);

// prepare() on a background thread, so opening a map doesn't freeze the window. start() again
// replaces a load still running (its result is dropped).
class AsyncLoader {
public:
    void start(const std::string& zoneSourceDir);
    // Applies a finished load (see apply). Returns true on the frame it did.
    bool poll(Renderer& renderer, live::LiveModelLibrary& library, std::vector<ModelInfo>* infos,
              const std::function<void(const std::string&)>& log);
    bool busy() const;

private:
    struct Job;
    std::shared_ptr<Job> job;
};

}  // namespace modelpreview
