// The Asset Manager window (View > Asset Manager, F4): the map's zone_source folder by kind with
// details, cross-references, problems, a weapon-file editor and file operations. The indexing,
// analysis and file operations are in assetmanager.{h,cpp}; this file is only the UI.
#include <windows.h>
#include <commdlg.h>
#include <shellapi.h>
#include "assetpanel.h"
#include <imgui.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <future>
#include <thread>
#include "zone/menus.h"
#include "zone/zonebuild.h"

namespace fs = std::filesystem;
using assetman::Asset;
using assetman::Issue;
using assetman::Kind;

namespace {

bool containsNoCase(const std::string& text, const char* needle) {
    if (!*needle) return true;
    auto it = std::search(text.begin(), text.end(), needle, needle + std::strlen(needle),
                          [](unsigned char a, unsigned char b) { return std::tolower(a) == std::tolower(b); });
    return it != text.end();
}

bool iequals(const std::string& a, const std::string& b) { return zsrc::lower(a) == zsrc::lower(b); }

// ImGui text input on a std::string (grows as you type).
int resizeCallback(ImGuiInputTextCallbackData* d) {
    if (d->EventFlag == ImGuiInputTextFlags_CallbackResize) {
        auto* s = static_cast<std::string*>(d->UserData);
        s->resize(static_cast<size_t>(d->BufTextLen));
        d->Buf = s->data();
    }
    return 0;
}
bool inputString(const char* id, std::string& s, ImGuiInputTextFlags flags = 0) {
    return ImGui::InputText(id, s.data(), s.capacity() + 1, flags | ImGuiInputTextFlags_CallbackResize, resizeCallback, &s);
}
bool inputMultiline(const char* id, std::string& s, const ImVec2& size) {
    return ImGui::InputTextMultiline(id, s.data(), s.capacity() + 1, size, ImGuiInputTextFlags_CallbackResize, resizeCallback, &s);
}

ImVec4 levelColor(Issue::Level l) {
    switch (l) {
        case Issue::Level::Error: return {1.0f, 0.38f, 0.33f, 1};
        case Issue::Level::Warning: return {1.0f, 0.78f, 0.30f, 1};
        default: return {0.55f, 0.70f, 0.90f, 1};
    }
}
const char* levelName(Issue::Level l) {
    return l == Issue::Level::Error ? "error" : l == Issue::Level::Warning ? "warning" : "info";
}

std::string humanBytes(uintmax_t b) {
    char buf[32];
    if (b >= 1024 * 1024) std::snprintf(buf, sizeof buf, "%.1f MB", b / (1024.0 * 1024.0));
    else if (b >= 1024) std::snprintf(buf, sizeof buf, "%.1f KB", b / 1024.0);
    else std::snprintf(buf, sizeof buf, "%u B", static_cast<unsigned>(b));
    return buf;
}

void showInExplorer(const fs::path& p) {
    const std::string args = "/select,\"" + p.string() + "\"";
    ShellExecuteA(nullptr, "open", "explorer.exe", args.c_str(), nullptr, SW_SHOWNORMAL);
}

void openExternally(const fs::path& p) {
    // Weapon files have no extension: open those (and anything without a handler) in Notepad.
    if (p.extension().empty() ||
        reinterpret_cast<INT_PTR>(ShellExecuteA(nullptr, "open", p.string().c_str(), nullptr, nullptr, SW_SHOWNORMAL)) <= 32)
        ShellExecuteA(nullptr, "open", "notepad.exe", ("\"" + p.string() + "\"").c_str(), nullptr, SW_SHOWNORMAL);
}

// Moves files to the Recycle Bin (undoable from Explorer).
bool recycle(const std::vector<fs::path>& files) {
    std::wstring list;
    for (const fs::path& f : files) list += f.wstring() + L'\0';
    list += L'\0';
    SHFILEOPSTRUCTW op{};
    op.wFunc = FO_DELETE;
    op.pFrom = list.c_str();
    op.fFlags = FOF_ALLOWUNDO | FOF_NOCONFIRMATION | FOF_SILENT;
    return SHFileOperationW(&op) == 0 && !op.fAnyOperationsAborted;
}

weapondef::RefKind refFor(Kind k) {
    switch (k) {
        case Kind::XModel: return weapondef::RefKind::Model;
        case Kind::XAnim: return weapondef::RefKind::Anim;
        case Kind::Effect: return weapondef::RefKind::Fx;
        default: return weapondef::RefKind::None;
    }
}

// Gameplay keys worth having on one page, with what they mean.
struct StatKey {
    const char* key;
    const char* label;
    const char* help;
};
const StatKey kStatKeys[] = {
    {"displayName", "Display name", "Localized string or plain text shown in the HUD"},
    {"weaponType", "Weapon type", "bullet, grenade, projectile, riotshield"},
    {"weaponClass", "Class", "rifle, mg, smg, spread, pistol, grenade, rocketlauncher, ..."},
    {"inventoryType", "Inventory", "primary, offhand, item, altmode, exclusive"},
    {"fireType", "Fire type", "Full Auto, Single Shot, 2-Round Burst, ..."},
    {"playerAnimType", "Player anim type", "third-person animation set (autorifle, pistol, smg, ...)"},
    {"damage", "Damage", "damage to AI/players at close range"},
    {"minDamage", "Min damage", "damage at and beyond minDamageRange"},
    {"playerDamage", "Player damage (SP)", "damage AI deal to the player with it (SP), percent"},
    {"maxDamageRange", "Full-damage range", "units; damage falls off from here..."},
    {"minDamageRange", "Min-damage range", "...to minDamage here"},
    {"meleeDamage", "Melee damage", ""},
    {"fireTime", "Fire time (s)", "seconds between shots; RPM = 60 / fireTime"},
    {"clipSize", "Magazine", "rounds per magazine"},
    {"startAmmo", "Start ammo", "reserve when picked up / given"},
    {"maxAmmo", "Max ammo", "reserve cap"},
    {"shotCount", "Pellets", "bullets per shot (shotguns)"},
    {"reloadTime", "Reload (s)", ""},
    {"reloadEmptyTime", "Reload empty (s)", ""},
    {"reloadAddTime", "Reload add (s)", "when the new rounds count (partial reload)"},
    {"raiseTime", "Raise (s)", ""},
    {"dropTime", "Drop (s)", ""},
    {"firstRaiseTime", "First raise (s)", ""},
    {"adsZoomFov", "ADS FOV", "field of view while aiming"},
    {"adsTransInTime", "ADS in (s)", ""},
    {"adsTransOutTime", "ADS out (s)", ""},
    {"hipSpreadStandMin", "Hip spread min", "degrees"},
    {"hipSpreadMax", "Hip spread max", "degrees"},
    {"moveSpeedScale", "Move speed", "1 = normal"},
    {"adsMoveSpeedScale", "ADS move speed", "1 = normal"},
    {"penetrateType", "Penetration", "none, small, medium, large"},
};

// The enum names a key accepts (nullptr = free text).
const char* const* enumNamesFor(const std::string& key) {
    for (const weapondef::Field& f : weapondef::fields())
        if (f.kind == weapondef::Kind::Enum && iequals(key, f.key)) return f.enumNames;
    return nullptr;
}

}  // namespace

// ---- state ----

void AssetPanel::setRoot(const std::string& zoneSourceDir, const char* noRootMessage) {
    if (noRootMessage) noRoot = noRootMessage;
    if (zoneSourceDir == rootDir && (!rootDir.empty() || index.root.empty())) return;
    // A different folder: unsaved weapon edits belong to the old one.
    if (weaponDirty) saveOrDiscard();
    weaponDirty = false;
    weaponEditName.clear();
    selName.clear();
    showProblems = false;
    rootDir = zoneSourceDir;
    analysis.reset();
    rescan();
}

bool AssetPanel::saveOrDiscard() {
    if (!weaponDirty) return true;
    const int r = MessageBoxA(host.window(), ("Save changes to weapon " + weaponEditName + "?").c_str(), "Asset Manager",
                              MB_YESNOCANCEL | MB_ICONQUESTION);
    if (r == IDCANCEL) return false;
    if (r == IDYES)
        if (const Asset* w = index.find(Kind::Weapon, weaponEditName)) {
            std::string err;
            if (!assetman::saveWeapon(*w, weaponEdit, err)) {
                MessageBoxA(host.window(), err.c_str(), "Save failed", MB_OK | MB_ICONERROR);
                return false;
            }
            host.log("Saved weapon " + weaponEditName);
        }
    weaponDirty = false;
    weaponEditName.clear();
    return true;
}

void AssetPanel::rescan() {
    index.scan(rootDir);
    index.root = rootDir;
    if (analysis) index.addMaterials(*analysis);  // until the new analysis lists them
    if (job.valid()) {  // one at a time: run again when this one finishes
        rescanPending = true;
        return;
    }
    startAnalysis();
}

void AssetPanel::startAnalysis() {
    // A detached thread, not std::async: that future would block closing the program until the
    // analysis (seconds, with the material library) finished.
    std::packaged_task<std::shared_ptr<assetman::Analysis>()> task([idx = index, cache = host.cacheDir()] {
        matdef::Library lib;  // how materials compile (the compiler reads the same file)
        const bool haveLib = !cache.empty() && matdef::load(cache + "\\materialdefs.bin", lib);
        return std::make_shared<assetman::Analysis>(assetman::analyse(idx, haveLib ? &lib : nullptr));
    });
    job = task.get_future();
    std::thread(std::move(task)).detach();
}

void AssetPanel::poll() {
    if (job.valid() && job.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
        analysis = job.get();
        index.addMaterials(*analysis);
        if (rescanPending) {
            rescanPending = false;
            startAnalysis();
        }
    }
}

void AssetPanel::afterChange(bool previewToo) {
    rescan();
    if (previewToo) host.reloadPreview();
}

bool AssetPanel::selectAsset(Kind k, const std::string& name) {
    if (k == selKind && name == selName && !showProblems) return true;
    if (weaponDirty && weaponEditName != name && !saveOrDiscard()) return false;
    selKind = k;
    selName = name;
    showProblems = false;
    return true;
}

void AssetPanel::select(const std::string& name) {
    if (job.valid()) job.wait();
    poll();
    if (job.valid()) job.wait();  // a pending rescan
    poll();
    for (const Asset& a : index.assets)
        if (a.name == name) {
            selectAsset(a.kind, a.name);
            break;
        }
}

// ---- window ----

void AssetPanel::draw(const char* title, bool* open) {
    ImGui::SetNextWindowSize({1040, 660}, ImGuiCond_FirstUseEver);
    if (!ImGui::Begin(title, open)) {
        ImGui::End();
        return;
    }
    if (rootDir.empty()) {
        ImGui::TextWrapped("%s", noRoot.c_str());
        ImGui::End();
        return;
    }
    // Toolbar.
    ImGui::SetNextItemWidth(220);
    ImGui::InputTextWithHint("##afilter", "filter by name", filter, sizeof filter);
    ImGui::SameLine();
    if (ImGui::Button("Import...")) importFiles();
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("Copy files into zone_source, sorted by type:\n"
                          "  .xmodel_export -> xmodels (with its _lodN files and the textures beside it -> images)\n"
                          "  .xanim_export -> xanims, .png/.tga -> images, .efx -> fx, .gsc -> scripts,\n"
                          "  .menu -> ui/scriptmenus,\n"
                          "  files without an extension -> weapons (IW4 weapon files)");
    ImGui::SameLine();
    if (ImGui::Button("New weapon...")) {
        popup = Popup::NewWeapon;
        popupName[0] = 0;
        popupError.clear();
    }
    ImGui::SameLine();
    if (ImGui::Button("New menu...")) {
        popup = Popup::NewMenu;
        popupName[0] = 0;
        popupError.clear();
    }
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("A script menu (zone_source/ui/scriptmenus/<name>.menu): a popup with Yes/No buttons that\n"
                          "sends \"yes\" / \"no\" to the level script. Open it from script with precachemenu + openpopupmenu.");
    ImGui::SameLine();
    if (ImGui::Button("Export from game...")) exportOpen = true;
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("Copy stock weapons out of the game's zone files into zone_source: the weapon file, its\n"
                          "models, anims, textures and sounds, so the map builds them in (no weapon pack).");
    ImGui::SameLine();
    if (ImGui::Button("Rescan")) afterChange(true);
    ImGui::SameLine();
    if (ImGui::Button("Open folder")) {
        std::error_code ec;
        fs::create_directories(rootDir, ec);
        ShellExecuteA(host.window(), "open", rootDir.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    }
    ImGui::SameLine();
    if (job.valid()) ImGui::TextDisabled("analysing...");
    else if (analysis) {
        size_t e = 0, w = 0;
        for (const Issue& i : analysis->issues) e += i.level == Issue::Level::Error, w += i.level == Issue::Level::Warning;
        ImGui::TextDisabled("%zu assets  |  %zu errors, %zu warnings", index.assets.size(), e, w);
    }

    if (ImGui::BeginTable("##assetsplit", 2, ImGuiTableFlags_Resizable | ImGuiTableFlags_BordersInnerV)) {
        ImGui::TableSetupColumn("tree", ImGuiTableColumnFlags_WidthFixed, 280);
        ImGui::TableSetupColumn("details", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        if (ImGui::BeginChild("##atree")) drawTree();
        ImGui::EndChild();
        ImGui::TableNextColumn();
        if (ImGui::BeginChild("##adetails")) {
            if (showProblems) drawProblems();
            else drawDetails();
        }
        ImGui::EndChild();
        ImGui::EndTable();
    }
    drawPopups();
    drawGameExport();
    ImGui::End();
}

void AssetPanel::drawTree() {
    const assetman::Analysis* an = analysis.get();
    {
        size_t e = 0, w = 0;
        if (an)
            for (const Issue& i : an->issues) e += i.level == Issue::Level::Error, w += i.level == Issue::Level::Warning;
        const std::string label = "Problems (" + std::to_string(e) + " errors, " + std::to_string(w) + " warnings)";
        if (e || w) ImGui::PushStyleColor(ImGuiCol_Text, levelColor(e ? Issue::Level::Error : Issue::Level::Warning));
        if (ImGui::Selectable(label.c_str(), showProblems) && selectAsset(selKind, selName)) showProblems = true;
        if (e || w) ImGui::PopStyleColor();
    }
    ImGui::Separator();
    const Asset* pending = nullptr;  // context-menu action target (acted on after the loop)
    enum { None, Rename, Duplicate, Delete } action = None;
    for (int ki = 0; ki < assetman::kKindCount; ki++) {
        const Kind k = static_cast<Kind>(ki);
        const size_t n = index.count(k);
        if (!n) continue;
        const std::string head = std::string(assetman::kindName(k)) + " (" + std::to_string(n) + ")";
        const bool open = ImGui::TreeNodeEx(assetman::kindName(k),
                                            k == Kind::Weapon || k == Kind::XModel || k == Kind::XAnim || k == Kind::Material
                                                ? ImGuiTreeNodeFlags_DefaultOpen
                                                : 0,
                                            "%s", head.c_str());
        if (!open) continue;
        for (const Asset& a : index.assets) {
            if (a.kind != k || !containsNoCase(a.name, filter)) continue;
            ImGui::PushID(&a);
            const size_t errs = an ? an->issuesFor(k, a.name, Issue::Level::Error) : 0;
            const size_t warns = an ? an->issuesFor(k, a.name, Issue::Level::Warning) : 0;
            const bool sel = !showProblems && selKind == k && selName == a.name;
            if (errs || warns) ImGui::PushStyleColor(ImGuiCol_Text, levelColor(errs ? Issue::Level::Error : Issue::Level::Warning));
            std::string label = (k == Kind::Weapon && weaponDirty && weaponEditName == a.name ? a.name + " *" : a.name);
            if (k == Kind::Material && an)  // the set it compiles with, "*" = swapped by an override file
                if (auto it = an->materials.find(a.name); it != an->materials.end() && !it->second.techset.empty())
                    label += "  (" + it->second.techset + (it->second.hasFile ? "*" : "") + ")";
            if (ImGui::Selectable(label.c_str(), sel, ImGuiSelectableFlags_AllowDoubleClick)) {
                selectAsset(k, a.name);
                if (k == Kind::XModel && host.isEditor() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) host.placeModel(a.name);
            }
            if (errs || warns) ImGui::PopStyleColor();
            if (ImGui::IsItemHovered() && (errs || warns)) ImGui::SetTooltip("%zu error(s), %zu warning(s)", errs, warns);
            if (k == Kind::XModel && ImGui::BeginDragDropSource()) {
                ImGui::SetDragDropPayload("IW4R_XMODEL", a.name.c_str(), a.name.size() + 1);
                ImGui::Text("%s", a.name.c_str());
                ImGui::EndDragDropSource();
            }
            if (k == Kind::Material && ImGui::BeginPopupContextItem()) {
                const bool file = fs::exists(a.path);
                if (file && ImGui::MenuItem("Show in Explorer")) showInExplorer(a.path);
                if (file && ImGui::MenuItem("Open in external editor")) openExternally(a.path);
                if (file && ImGui::MenuItem("Reset to its own technique set")) pending = &a, action = Delete;
                if (!file) ImGui::TextDisabled("no override (select it to swap the technique set)");
                ImGui::EndPopup();
            } else if (k != Kind::Material && ImGui::BeginPopupContextItem()) {
                if (k == Kind::XModel && host.isEditor() && ImGui::MenuItem("Place at camera")) host.placeModel(a.name);
                if (ImGui::MenuItem("Rename...")) pending = &a, action = Rename;
                if (k == Kind::Weapon && ImGui::MenuItem("Duplicate...")) pending = &a, action = Duplicate;
                if (ImGui::MenuItem("Show in Explorer")) showInExplorer(a.path);
                if (ImGui::MenuItem("Open in external editor")) openExternally(a.path);
                ImGui::Separator();
                if (ImGui::MenuItem("Delete...")) pending = &a, action = Delete;
                ImGui::EndPopup();
            }
            ImGui::PopID();
        }
        ImGui::TreePop();
    }
    if (pending) {
        const Asset a = *pending;  // a copy: the index may be rebuilt below
        if (selectAsset(a.kind, a.name)) {
            if (action == Delete) deleteAsset(a);
            else {
                popup = action == Rename ? Popup::Rename : Popup::Duplicate;
                std::string start = a.name;
                if (a.kind == Kind::Image || a.kind == Kind::Effect || a.kind == Kind::Script || a.kind == Kind::Menu)
                    start = fs::path(a.name).stem().string();
                if (action == Duplicate) start += "_copy";
                strncpy_s(popupName, start.c_str(), _TRUNCATE);
                popupError.clear();
            }
        }
    }
}

void AssetPanel::drawProblems() {
    const assetman::Analysis* an = analysis.get();
    if (!an) {
        ImGui::TextDisabled("analysing...");
        return;
    }
    ImGui::Checkbox("Show info", &showInfo);
    ImGui::SameLine();
    ImGui::TextDisabled("(click an asset to open it)");
    if (!ImGui::BeginTable("##problems", 3, ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_ScrollY)) return;
    ImGui::TableSetupColumn("level", ImGuiTableColumnFlags_WidthFixed, 60);
    ImGui::TableSetupColumn("asset", ImGuiTableColumnFlags_WidthFixed, 230);
    ImGui::TableSetupColumn("problem", ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableSetupScrollFreeze(0, 1);
    ImGui::TableHeadersRow();
    int row = 0;
    Kind goKind{};
    std::string goName;
    for (const Issue& i : an->issues) {
        if (i.level == Issue::Level::Info && !showInfo) continue;
        ImGui::PushID(row++);
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::TextColored(levelColor(i.level), "%s", levelName(i.level));
        ImGui::TableNextColumn();
        const std::string label = std::string(assetman::kindName(i.kind)).substr(0, 1) + "  " + i.asset;
        if (ImGui::Selectable(label.c_str())) goKind = i.kind, goName = i.asset;
        ImGui::TableNextColumn();
        ImGui::TextWrapped("%s", i.text.c_str());
        ImGui::PopID();
    }
    ImGui::EndTable();
    if (!goName.empty()) selectAsset(goKind, goName);
}

void AssetPanel::drawDetails() {
    const Asset* a = selName.empty() ? nullptr : index.find(selKind, selName);
    if (!a) {
        ImGui::TextDisabled("Select an asset on the left. Right-click one for rename / duplicate / delete;");
        if (host.isEditor()) ImGui::TextDisabled("drag an xmodel into a view (or double-click it) to place it.");
        if (index.assets.empty()) {
            ImGui::Spacing();
            ImGui::TextWrapped("This map's zone_source is empty or missing (%s). Use Import... to add exported models, "
                               "anims, textures and weapon files, or New weapon... to start a weapon.",
                               rootDir.c_str());
        }
        return;
    }
    const assetman::Analysis* an = analysis.get();
    // Header.
    ImGui::Text("%s", a->name.c_str());
    ImGui::SameLine();
    ImGui::TextDisabled("%s  |  %s", assetman::kindName(a->kind), humanBytes(a->bytes).c_str());
    if (a->kind == Kind::Material) {  // no file of its own unless it has an override
        const Asset copy = *a;
        drawMaterial(copy);
        return;
    }
    ImGui::TextDisabled("%s", a->path.string().c_str());
    if (ImGui::Button("Show in Explorer")) showInExplorer(a->path);
    ImGui::SameLine();
    if (ImGui::Button("Open externally")) openExternally(a->path);
    ImGui::SameLine();
    if (ImGui::Button("Rename...")) {
        popup = Popup::Rename;
        std::string start = a->kind == Kind::Image || a->kind == Kind::Effect || a->kind == Kind::Script || a->kind == Kind::Menu
                                ? fs::path(a->name).stem().string()
                                : a->name;
        strncpy_s(popupName, start.c_str(), _TRUNCATE);
        popupError.clear();
    }
    if (a->kind == Kind::Weapon) {
        ImGui::SameLine();
        if (ImGui::Button("Duplicate...")) {
            popup = Popup::Duplicate;
            strncpy_s(popupName, (a->name + "_copy").c_str(), _TRUNCATE);
            popupError.clear();
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Delete...")) {
        const Asset copy = *a;
        deleteAsset(copy);
        return;
    }
    // Problems for this asset.
    if (an)
        for (const Issue& i : an->issues)
            if (i.kind == a->kind && i.asset == a->name) {
                ImGui::PushStyleColor(ImGuiCol_Text, levelColor(i.level));
                ImGui::Bullet();
                ImGui::TextWrapped("%s", i.text.c_str());
                ImGui::PopStyleColor();
            }
    ImGui::Separator();

    // Used by (weapons/models from the analysis; map entities for models).
    auto usedBy = [&] {
        std::vector<std::string> users;
        if (an)
            if (auto it = an->usedBy.find({a->kind, a->name}); it != an->usedBy.end()) users = it->second;
        if (a->kind == Kind::XModel) {
            const int ents = host.entitiesUsingModel(a->name);
            if (ents) users.push_back(std::to_string(ents) + " entit" + (ents == 1 ? "y" : "ies") + " in this map");
        }
        if (ImGui::CollapsingHeader(("Used by (" + std::to_string(users.size()) + ")").c_str(), ImGuiTreeNodeFlags_DefaultOpen)) {
            if (users.empty()) ImGui::TextDisabled("nothing references it");
            for (const std::string& u : users) ImGui::BulletText("%s", u.c_str());
        }
    };

    switch (a->kind) {
        case Kind::Weapon: drawWeaponEditor(*a); break;
        case Kind::XModel: {
            const assetman::ModelInfo* mi = nullptr;
            if (an)
                if (auto it = an->models.find(a->name); it != an->models.end()) mi = &it->second;
            const float spin = static_cast<float>(std::fmod(ImGui::GetTime() * 40.0, 360.0));
            if (ID3D11ShaderResourceView* thumb = host.modelThumbnail(a->name, 200, 35.0f + spin)) {
                ImGui::Image((ImTextureID)(intptr_t)thumb, {200, 200});
                ImGui::SameLine();
            }
            ImGui::BeginGroup();
            if (host.isEditor()) {
                if (ImGui::Button("Place at camera")) host.placeModel(a->name);
                ImGui::BeginDisabled(host.selectedEntityCount() == 0);
                if (ImGui::Button("Use on selected entities")) host.useModelOnSelection(a->name);
                ImGui::EndDisabled();
            }
            if (!mi) ImGui::TextDisabled("analysing...");
            else if (mi->ok) {
                ImGui::Text("%zu triangles, %zu vertices", mi->tris, mi->verts);
                ImGui::Text("%zu bones, %zu materials", mi->bones.size(), mi->materials.size());
                ImGui::Text("size %.1f x %.1f x %.1f", mi->maxs[0] - mi->mins[0], mi->maxs[1] - mi->mins[1], mi->maxs[2] - mi->mins[2]);
                ImGui::Text("LODs: %zu extra", a->lods.size());
                for (const fs::path& l : a->lods) ImGui::BulletText("%s", l.filename().string().c_str());
            }
            ImGui::EndGroup();
            if (mi && mi->ok) {
                if (ImGui::CollapsingHeader(("Materials (" + std::to_string(mi->materials.size()) + ")").c_str(),
                                            mi->materials.size() <= 8 ? ImGuiTreeNodeFlags_DefaultOpen : 0) &&
                    ImGui::BeginTable("##mats", 3, ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH)) {
                    ImGui::TableSetupColumn("material");
                    ImGui::TableSetupColumn("exported texture");
                    ImGui::TableSetupColumn("embedded file");
                    ImGui::TableHeadersRow();
                    for (const auto& m : mi->materials) {
                        ImGui::TableNextRow();
                        ImGui::TableNextColumn();
                        const std::string matName = zsrc::materialName(m.name);
                        std::string label = m.name;
                        if (an)
                            if (auto it = an->materials.find(matName); it != an->materials.end() && !it->second.techset.empty())
                                label += "  (" + it->second.techset + ")";
                        if (ImGui::Selectable((label + "##m").c_str())) selectAsset(Kind::Material, matName);
                        ImGui::TableNextColumn();
                        ImGui::TextUnformatted(m.texture.empty() ? "-" : fs::path(m.texture).filename().string().c_str());
                        ImGui::TableNextColumn();
                        if (m.image.empty()) ImGui::TextColored(levelColor(Issue::Level::Warning), "not found");
                        else {
                            const std::string rel = m.image.parent_path().filename().string() + "/" + m.image.filename().string();
                            if (ImGui::Selectable(rel.c_str())) selectAsset(Kind::Image, zsrc::lower(m.image.filename().string()));
                        }
                    }
                    ImGui::EndTable();
                }
                if (ImGui::CollapsingHeader(("Bones (" + std::to_string(mi->bones.size()) + ")").c_str())) {
                    ImGui::Indent();
                    for (size_t b = 0; b < mi->bones.size(); b++) ImGui::Text("%3zu  %s", b, mi->bones[b].c_str());
                    ImGui::Unindent();
                }
            }
            usedBy();
            break;
        }
        case Kind::XAnim: {
            const assetman::AnimInfo* ai = nullptr;
            if (an)
                if (auto it = an->anims.find(a->name); it != an->anims.end()) ai = &it->second;
            if (!ai) {
                ImGui::TextDisabled("analysing...");
                break;
            }
            if (ai->ok) {
                ImGui::Text("%d frames at %.0f fps = %.2f s%s", ai->frames, ai->framerate,
                            ai->framerate > 0 ? std::max(0, ai->frames - 1) / ai->framerate : 0.0f, ai->looping ? "  |  looping" : "");
                ImGui::TextDisabled("Looping comes from the name: ..._loop or ..._idle.");
                ImGui::Text("%zu animated parts", ai->parts.size());
                if (!ai->model.empty()) {
                    ImGui::Text("Skeleton from model:");
                    ImGui::SameLine();
                    if (ImGui::SmallButton(ai->model.c_str())) selectAsset(Kind::XModel, ai->model);
                    ImGui::SameLine();
                    ImGui::TextDisabled("(%zu of %zu parts match)", ai->modelBones, ai->parts.size());
                }
                if (ImGui::CollapsingHeader(("Notetracks (" + std::to_string(ai->notes.size()) + ")").c_str(),
                                            ImGuiTreeNodeFlags_DefaultOpen)) {
                    if (ai->notes.empty()) ImGui::TextDisabled("none (the compiler adds \"end\")");
                    for (const auto& [f, n] : ai->notes)
                        ImGui::BulletText("frame %d (%.2f s)  %s", f, ai->framerate > 0 ? f / ai->framerate : 0.0f, n.c_str());
                }
                if (ImGui::CollapsingHeader(("Parts (" + std::to_string(ai->parts.size()) + ")").c_str())) {
                    ImGui::Indent();
                    for (const std::string& p : ai->parts) ImGui::TextUnformatted(p.c_str());
                    ImGui::Unindent();
                }
            }
            // Wire it into a weapon slot.
            if (index.count(Kind::Weapon) && ImGui::CollapsingHeader("Use in weapon")) {
                int& weaponIdx = assignWeapon;
                int& slot = assignSlot;
                std::vector<std::string> weapons = index.names(Kind::Weapon);
                weaponIdx = std::clamp(weaponIdx, 0, static_cast<int>(weapons.size()) - 1);
                ImGui::SetNextItemWidth(200);
                if (ImGui::BeginCombo("Weapon", weapons[weaponIdx].c_str())) {
                    for (int i = 0; i < static_cast<int>(weapons.size()); i++)
                        if (ImGui::Selectable(weapons[i].c_str(), i == weaponIdx)) weaponIdx = i;
                    ImGui::EndCombo();
                }
                ImGui::SameLine();
                ImGui::SetNextItemWidth(200);
                if (ImGui::BeginCombo("Slot", weapondef::animKey(slot))) {
                    for (int i = 1; i < weapondef::kAnimCount; i++)
                        if (ImGui::Selectable(weapondef::animKey(i), i == slot)) slot = i;
                    ImGui::EndCombo();
                }
                ImGui::SameLine();
                if (ImGui::Button("Assign")) {
                    const std::string wname = weapons[weaponIdx];
                    const std::string anim = a->name;
                    const Asset* w = index.find(Kind::Weapon, wname);
                    if (w && (weaponEditName == wname || selectAsset(Kind::Weapon, wname))) {
                        // into the weapon editor (unsaved until Save)
                        if (weaponEditName != wname) {
                            std::ifstream in(w->path, std::ios::binary);
                            const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
                            std::string err;
                            weaponEdit = {};
                            if (weaponEdit.parse(text, err)) weaponEditName = wname;
                        }
                        if (weaponEditName == wname) {
                            weaponEdit.set(weapondef::animKey(slot), anim);
                            weaponDirty = true;
                        }
                        selKind = Kind::Weapon;
                        selName = wname;
                    }
                }
            }
            usedBy();
            break;
        }
        case Kind::Image:
        case Kind::Sky: {
            const assetman::ImageInfo* ii = nullptr;
            if (an)
                if (auto it = an->images.find(a->name); it != an->images.end()) ii = &it->second;
            if (ii && ii->ok) {
                ImGui::Text("%d x %d%s", ii->width, ii->height, ii->alpha ? "  |  has alpha" : "");
            }
            const float w = std::min(ImGui::GetContentRegionAvail().x, 512.0f);
            float h = w;
            if (ii && ii->ok && ii->width > 0) h = w * ii->height / ii->width;
            if (ID3D11ShaderResourceView* tex = host.imageTexture(a->path.string())) ImGui::Image((ImTextureID)(intptr_t)tex, {w, h});
            if (a->kind == Kind::Image) usedBy();
            break;
        }
        case Kind::Menu: {
            const Asset copy = *a;
            drawMenu(copy);
            usedBy();
            break;
        }
        case Kind::Effect: {
            ImGui::TextWrapped("Effect \"%s\": place it with an fx_origin entity (fx key) or name it in a weapon (viewFlashEffect, ...).",
                               a->name.c_str());
            usedBy();
            break;
        }
        default: {
            if (zsrc::lower(a->path.extension().string()) == ".accu") {  // an AI accuracy graph
                std::ifstream in(a->path, std::ios::binary);
                const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
                std::vector<float> k;
                std::string err;
                if (!weapondef::parseAccuracyGraph(text, k, err)) {
                    ImGui::TextColored(levelColor(Issue::Level::Error), "%s", err.c_str());
                } else {
                    const bool vsPlayer = a->name.find("aivsplayer/") != std::string::npos;
                    ImGui::TextWrapped("AI accuracy graph (%s): chance to hit (up) by distance as a fraction of the weapon's range "
                                       "(right). Weapons name it with %s.",
                                       vsPlayer ? "AI vs the player" : "AI vs AI", vsPlayer ? "aiVsPlayerAccuracyGraph" : "aiVsAiAccuracyGraph");
                    const ImVec2 sz{360, 180}, o = ImGui::GetCursorScreenPos();
                    ImGui::Dummy(sz);
                    ImDrawList* dl = ImGui::GetWindowDrawList();
                    dl->AddRectFilled(o, {o.x + sz.x, o.y + sz.y}, IM_COL32(24, 26, 30, 255));
                    for (int gl = 1; gl < 4; gl++) {
                        dl->AddLine({o.x + sz.x * gl / 4, o.y}, {o.x + sz.x * gl / 4, o.y + sz.y}, IM_COL32(48, 52, 58, 255));
                        dl->AddLine({o.x, o.y + sz.y * gl / 4}, {o.x + sz.x, o.y + sz.y * gl / 4}, IM_COL32(48, 52, 58, 255));
                    }
                    auto pt = [&](size_t i) { return ImVec2{o.x + k[2 * i] * sz.x, o.y + (1 - std::clamp(k[2 * i + 1], 0.0f, 1.0f)) * sz.y}; };
                    for (size_t i = 1; i < k.size() / 2; i++) dl->AddLine(pt(i - 1), pt(i), IM_COL32(120, 200, 255, 255), 2);
                    for (size_t i = 0; i < k.size() / 2; i++) dl->AddCircleFilled(pt(i), 3, IM_COL32(255, 220, 120, 255));
                    for (size_t i = 0; i < k.size() / 2; i++) ImGui::BulletText("%.4f  ->  %.4f", k[2 * i], k[2 * i + 1]);
                }
            } else {
                ImGui::TextDisabled("Open it externally to edit.");
            }
            usedBy();
            break;
        }
    }
}

// ---- menus ----

namespace {
// Where a menu rect lands on the 640x480 virtual screen (alignment: 0 sub-left/top, 1 left/top,
// 2 center, 3 right/bottom, 4 fullscreen (stretched), 5 no scale, 6 to 640/480, 7 center of the safe area).
void alignedRect(const iw4::rectDef_s& r, float& x, float& y) {
    static const float h[] = {0, 0, 320, 640, 0, 0, 0, 320}, v[] = {0, 0, 240, 480, 0, 0, 0, 240};
    x = r.x + (r.horzAlign >= 0 && r.horzAlign < 8 ? h[static_cast<int>(r.horzAlign)] : 0);
    y = r.y + (r.vertAlign >= 0 && r.vertAlign < 8 ? v[static_cast<int>(r.vertAlign)] : 0);
}
ImU32 col(const float* c, float alphaScale = 1) {
    return ImGui::ColorConvertFloat4ToU32({c[0], c[1], c[2], std::clamp(c[3] * alphaScale, 0.0f, 1.0f)});
}
}  // namespace

void AssetPanel::drawMenu(const Asset& a) {
    const assetman::Analysis* an = analysis.get();
    auto it = an ? an->menus.find(a.name) : decltype(an->menus.end()){};
    if (!an || it == an->menus.end()) {
        ImGui::TextDisabled(job.valid() ? "analysing..." : "not analysed yet");
        return;
    }
    const assetman::MenuInfo& mi = it->second;
    ImGui::Text("Menu list %s: %zu menu(s)", mi.listName.c_str(), mi.menus.size());
    if (!mi.scriptName.empty()) {
        const std::string first = mi.menus.empty() ? mi.scriptName : mi.menus[0].name;
        const std::string snippet = "precachemenu( \"" + mi.scriptName + "\" );  // in main(), before maps\\_load::main()\n"
                                    "level.player openpopupmenu( \"" + first + "\" );\n"
                                    "level.player waittill( \"menuresponse\", menu, response );  // scriptMenuResponse \"...\"";
        ImGui::TextDisabled("Level script:");
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.75f, 0.9f, 0.75f, 1));
        ImGui::TextUnformatted(snippet.c_str());
        ImGui::PopStyleColor();
        if (ImGui::SmallButton("Copy script lines")) ImGui::SetClipboardText(snippet.c_str());
    }
    if (!mi.ok) return;
    if (mi.menus.empty()) return;
    if (ImGui::BeginTable("##menus", 5, ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_SizingFixedFit)) {
        ImGui::TableSetupColumn("menu", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("items");
        ImGui::TableSetupColumn("rect");
        ImGui::TableSetupColumn("align");
        ImGui::TableSetupColumn("");
        ImGui::TableHeadersRow();
        for (int i = 0; i < static_cast<int>(mi.menus.size()); i++) {
            const assetman::MenuInfo::Entry& e = mi.menus[i];
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            if (ImGui::Selectable((e.name + "##mp" + std::to_string(i)).c_str(), menuPreview == i, ImGuiSelectableFlags_SpanAllColumns)) menuPreview = i;
            ImGui::TableNextColumn();
            ImGui::Text("%d", e.items);
            ImGui::TableNextColumn();
            ImGui::Text("%g %g %g %g", e.rect[0], e.rect[1], e.rect[2], e.rect[3]);
            ImGui::TableNextColumn();
            ImGui::Text("%d %d", e.align[0], e.align[1]);
            ImGui::TableNextColumn();
            ImGui::TextDisabled("%s%s", e.popup ? "popup " : "", e.fullscreen ? "fullscreen" : "");
        }
        ImGui::EndTable();
    }
    if (!mi.materials.empty()) {
        std::string stock;
        for (const std::string& x : mi.materials) {
            auto ci = mi.customImages.find(x);
            if (ci == mi.customImages.end()) {
                stock += (stock.empty() ? "" : ", ") + x;
                continue;
            }
            ImGui::BulletText("%s", x.c_str());
            ImGui::SameLine();
            ImGui::TextDisabled("<- zone_source image");
            ImGui::SameLine();
            const std::string imgName = zsrc::lower(ci->second.filename().string());
            if (ImGui::SmallButton((imgName + "##mimg").c_str())) selectAsset(Kind::Image, imgName);
        }
        if (!stock.empty()) ImGui::TextWrapped("Stock materials (by name): %s", stock.c_str());
        ImGui::TextDisabled("background <name> uses zone_source/images/**/<name>.png|.tga when there is one.");
    }
    if (!mi.file || mi.file->menus.empty()) return;
    menuPreview = std::clamp(menuPreview, 0, static_cast<int>(mi.file->menus.size()) - 1);
    const iw4::menuDef_t& m = *mi.file->menus[menuPreview];
    if (!ImGui::CollapsingHeader("Preview", ImGuiTreeNodeFlags_DefaultOpen)) return;
    ImGui::Checkbox("Show items that start hidden", &menuPreviewHidden);
    ImGui::SameLine();
    ImGui::TextDisabled("(640x480 layout; zone_source images drawn, stock materials as boxes; scripts not run)");
    const float availW = ImGui::GetContentRegionAvail().x;
    const float scale = std::max(0.25f, std::min(availW / 640.0f, 1.5f));
    const ImVec2 o = ImGui::GetCursorScreenPos();
    ImGui::InvisibleButton("##menuprev", {640 * scale, 480 * scale});
    const bool hovered = ImGui::IsItemHovered();
    const ImVec2 mouse = ImGui::GetIO().MousePos;
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->PushClipRect(o, {o.x + 640 * scale, o.y + 480 * scale}, true);
    dl->AddRectFilled(o, {o.x + 640 * scale, o.y + 480 * scale}, IM_COL32(20, 22, 26, 255));
    for (int gx = 1; gx < 4; gx++) dl->AddLine({o.x + gx * 160 * scale, o.y}, {o.x + gx * 160 * scale, o.y + 480 * scale}, IM_COL32(40, 44, 50, 255));
    for (int gy = 1; gy < 4; gy++) dl->AddLine({o.x, o.y + gy * 120 * scale}, {o.x + 640 * scale, o.y + gy * 120 * scale}, IM_COL32(40, 44, 50, 255));
    auto box = [&](const iw4::windowDef_t& w, float alpha, const char* text, float textScale, int textAlign, float tax, float tay) -> bool {
        float x, y;
        alignedRect(w.rect, x, y);
        float ww = w.rect.w, hh = w.rect.h;
        if (w.rect.horzAlign == 4) x = w.rect.x, ww = w.rect.w;  // fullscreen: stretched over 640
        const ImVec2 a0{o.x + x * scale, o.y + y * scale}, a1{o.x + (x + ww) * scale, o.y + (y + hh) * scale};
        const ImVec2 p0{std::min(a0.x, a1.x), std::min(a0.y, a1.y)}, p1{std::max(a0.x, a1.x), std::max(a0.y, a1.y)};
        if (w.style == 1 || w.style == 2) dl->AddRectFilled(p0, p1, col(w.backColor, alpha));
        if (w.style == 3 && w.background) {
            const char* n = w.background->info.name ? w.background->info.name : "";
            if (n[0] == ',') n++;
            auto ci = mi.customImages.find(n);
            ID3D11ShaderResourceView* tex = ci != mi.customImages.end() ? host.imageTexture(ci->second.string()) : nullptr;
            if (tex) {
                // flipped rects (negative w/h) mirror the image, as the game draws them
                const ImVec2 uv0{a0.x <= a1.x ? 0.0f : 1.0f, a0.y <= a1.y ? 0.0f : 1.0f}, uv1{1 - uv0.x, 1 - uv0.y};
                dl->AddImage((ImTextureID)(intptr_t)tex, p0, p1, uv0, uv1, col(w.foreColor, alpha));
            } else {
                dl->AddRectFilled(p0, p1, col(w.foreColor, alpha * 0.35f));
                if (p1.x - p0.x > 40 && p1.y - p0.y > 14) dl->AddText({p0.x + 2, p0.y + 1}, IM_COL32(200, 200, 200, static_cast<int>(120 * alpha)), n);
            }
        }
        if (w.border && w.borderSize > 0) dl->AddRect(p0, p1, col(w.borderColor, alpha), 0, 0, std::max(1.0f, w.borderSize * scale));
        if (text && *text) {
            const float px = std::max(6.0f, textScale * 48.0f * scale);
            const ImVec2 ts = ImGui::GetFont()->CalcTextSizeA(px, FLT_MAX, 0, text);
            const int h3 = textAlign & 3, v3 = (textAlign >> 2) & 3;  // left/center/right; legacy/top/middle/bottom
            float tx = p0.x + tax * scale, ty = p0.y + tay * scale;
            if (h3 == 1) tx = (p0.x + p1.x - ts.x) * 0.5f + tax * scale;
            if (h3 == 2) tx = p1.x - ts.x + tax * scale;
            if (v3 == 0 || v3 == 3) ty = p1.y - ts.y + tay * scale;  // legacy: text sits on the rect's bottom
            if (v3 == 1) ty = p0.y + tay * scale;
            if (v3 == 2) ty = (p0.y + p1.y - ts.y) * 0.5f + tay * scale;
            dl->AddText(ImGui::GetFont(), px, {tx, ty}, col(w.foreColor, alpha), text);
        }
        return hovered && mouse.x >= p0.x && mouse.x < p1.x && mouse.y >= p0.y && mouse.y < p1.y;
    };
    box(m.window, 1, nullptr, 0, 0, 0, 0);
    int hot = -1;
    for (int i = 0; i < m.itemCount; i++) {
        const iw4::itemDef_s* item = m.items[i];
        if (!item) continue;
        const bool visible = (item->window.dynamicFlags[0] & 4) != 0;
        const bool conditional = item->visibleExp != nullptr;
        if (!visible && !menuPreviewHidden) continue;
        const float alpha = visible && !conditional ? 1.0f : 0.45f;
        if (box(item->window, alpha, item->text, item->textscale, item->textAlignMode, item->textalignx, item->textaligny) &&
            !(item->window.staticFlags & 0x100000))
            hot = i;
    }
    if (hot >= 0) {
        const iw4::itemDef_s& item = *m.items[hot];
        float x, y;
        alignedRect(item.window.rect, x, y);
        const ImVec2 p0{o.x + x * scale, o.y + y * scale};
        dl->AddRect(p0, {p0.x + item.window.rect.w * scale, p0.y + item.window.rect.h * scale}, IM_COL32(255, 200, 60, 255), 0.0f, 0, 2.0f);
        ImGui::SetTooltip("item %d%s%s\nrect %g %g %g %g (align %d %d)\n%s%s", hot, item.window.name ? " " : "", item.window.name ? item.window.name : "",
                          item.window.rectClient.x, item.window.rectClient.y, item.window.rectClient.w, item.window.rectClient.h,
                          int(item.window.rectClient.horzAlign), int(item.window.rectClient.vertAlign), item.text ? item.text : "",
                          item.action ? "\n(has an action)" : "");
    }
    dl->PopClipRect();
}

// ---- materials ----

void AssetPanel::drawMaterial(const Asset& a) {
    const assetman::Analysis* an = analysis.get();
    const bool file = fs::exists(a.path);
    if (file) {
        ImGui::TextDisabled("%s", a.path.string().c_str());
        if (ImGui::Button("Show in Explorer")) showInExplorer(a.path);
        ImGui::SameLine();
        if (ImGui::Button("Open externally")) openExternally(a.path);
    } else {
        ImGui::TextDisabled("no override file (zone_source/%s/%s.material is written when you swap the set)", zsrc::kMaterials, a.name.c_str());
    }
    const assetman::MaterialInfo* mi = nullptr;
    if (an)
        if (auto it = an->materials.find(a.name); it != an->materials.end()) mi = &it->second;
    if (!mi) {
        ImGui::TextDisabled("analysing...");
        return;
    }
    for (const Issue& i : an->issues)
        if (i.kind == Kind::Material && i.asset == a.name) {
            ImGui::PushStyleColor(ImGuiCol_Text, levelColor(i.level));
            ImGui::Bullet();
            ImGui::TextWrapped("%s", i.text.c_str());
            ImGui::PopStyleColor();
        }
    ImGui::Separator();
    if (!an->haveLibrary) {
        ImGui::TextWrapped("No material library yet (materialdefs.bin in %s): the editor builds it when it scans the game's zones "
                           "(or run iw4r_zone matdefs <game>/zone/english). Until then model materials compile by name.",
                           host.cacheDir().c_str());
    }
    using Src = assetman::MaterialInfo::Source;
    ImGui::Text("Compiles as %s", mi->asset.empty() ? ("mc/" + a.name).c_str() : mi->asset.c_str());
    ImGui::TextDisabled("%s", mi->source == Src::Stock    ? "the stock material from the game (its images stream from the IWDs)"
                              : mi->source == Src::Custom ? "custom: the model's colour map on a stock lit template"
                                                          : "by name: whatever material a loaded zone has (else the default)");
    ImGui::Text("Technique set:");
    ImGui::SameLine();
    ImGui::TextColored({0.55f, 0.85f, 0.55f, 1}, "%s", mi->techset.empty() ? "-" : mi->techset.c_str());
    ImGui::SameLine();
    if (mi->hasFile && !mi->override.techset.empty())
        ImGui::TextDisabled("(swapped; its own: %s, %s)", mi->ownTechset.empty() ? "-" : mi->ownTechset.c_str(),
                            mi->ownReal ? "the stock one" : "guessed from its textures");
    else
        ImGui::TextDisabled("(%s)", mi->ownReal ? "the stock material's own" : "guessed from its textures");

    // The texture table it is written with.
    if (!mi->textures.empty() && ImGui::BeginTable("##mtex", 3, ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH)) {
        ImGui::TableSetupColumn("texture", ImGuiTableColumnFlags_WidthFixed, 130);
        ImGui::TableSetupColumn("image");
        ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, 150);
        ImGui::TableHeadersRow();
        for (const auto& t : mi->textures) {
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(t.label.c_str());
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(t.image[0] == ',' ? t.image.substr(1).c_str() : t.image.c_str());
            ImGui::TableNextColumn();
            if (t.added) ImGui::TextColored(levelColor(Issue::Level::Info), "added for the set");
            else if (t.image[0] == ',') ImGui::TextDisabled("global image");
        }
        ImGui::EndTable();
    }

    // Swap the set.
    if (ImGui::CollapsingHeader("Swap technique set", ImGuiTreeNodeFlags_DefaultOpen)) {
        if (matPickFor != a.name) {
            matPick = mi->hasFile && !mi->override.techset.empty() ? mi->override.techset : mi->techset;
            matPickFor = a.name;
        }
        const bool world = mi->asset.rfind("wc/", 0) == 0;
        const char* family = world ? "wc_" : "mc_";
        ImGui::SetNextItemWidth(260);
        inputString("Set##mtpick", matPick);
        ImGui::SameLine();
        ImGui::SetNextItemWidth(180);
        ImGui::InputTextWithHint("##mtfilter", "filter sets", matFilter, sizeof matFilter);
        const assetman::TechsetEntry* picked = nullptr;
        for (const auto& e : an->techsets)
            if (e.name == matPick) picked = &e;
        if (ImGui::BeginChild("##mtlist", {0, 180}, ImGuiChildFlags_Borders)) {
            if (an->techsets.empty()) ImGui::TextDisabled("no library: type a set name");
            for (const auto& e : an->techsets) {
                if (e.name.rfind(family, 0) != 0 || !containsNoCase(e.name, matFilter)) continue;
                const bool own = e.name == mi->ownTechset;
                if (ImGui::Selectable((e.name + (own ? "  (own)" : "")).c_str(), e.name == matPick)) matPick = e.name;
                if (ImGui::IsItemHovered())
                    ImGui::SetTooltip("%zu stock material(s), e.g. %s\nsamples: %s\nconstants: %s", e.materials, e.example.c_str(),
                                      e.textures.c_str(), e.constants.empty() ? "-" : e.constants.c_str());
                ImGui::SameLine(320);
                ImGui::TextDisabled("%zu  %s", e.materials, e.textures.c_str());
            }
        }
        ImGui::EndChild();
        // What the picked set will add.
        if (picked) {
            std::string adds;
            for (size_t p = 0; p < picked->textures.size();) {
                size_t q = picked->textures.find(", ", p);
                const std::string lbl = picked->textures.substr(p, q == std::string::npos ? std::string::npos : q - p);
                const bool have = std::any_of(mi->textures.begin(), mi->textures.end(), [&](const auto& t) { return t.label == lbl && !t.added; });
                if (!have) adds += (adds.empty() ? "" : ", ") + lbl;
                p = q == std::string::npos ? picked->textures.size() : q + 2;
            }
            if (!adds.empty()) ImGui::TextColored(levelColor(Issue::Level::Info), "%s also samples %s: added from stock materials when compiled.", matPick.c_str(), adds.c_str());
        } else if (!matPick.empty()) {
            ImGui::TextColored(levelColor(Issue::Level::Warning), "No library material uses '%s': its textures are unknown (a missing one crashes the game).",
                               matPick.c_str());
        }
        const std::string current = mi->hasFile ? mi->override.techset : std::string();
        const bool toOwn = matPick == mi->ownTechset;
        ImGui::BeginDisabled(matPick.empty() || (toOwn ? !mi->hasFile : matPick == current));
        if (ImGui::Button(toOwn ? "Use its own set (remove override)" : "Save swap")) {
            assetman::MaterialInfo copy = *mi;  // the analysis is replaced below
            std::string err;
            matdef::Override o;
            if (!toOwn) o.techset = matPick;
            if (assetman::saveMaterialOverride(rootDir, a.name, o, err)) {
                host.log(toOwn ? "Material " + a.name + ": back to its own technique set " + matPick
                               : "Material " + a.name + ": technique set " + matPick + " (zone_source/materials/" + a.name + ".material)");
                afterChange(false);
            } else {
                MessageBoxA(host.window(), err.c_str(), "Save failed", MB_OK | MB_ICONERROR);
            }
        }
        ImGui::EndDisabled();
        if (mi->hasFile) {
            ImGui::SameLine();
            if (ImGui::Button("Reset")) {
                std::string err;
                if (assetman::saveMaterialOverride(rootDir, a.name, {}, err)) {
                    host.log("Material " + a.name + ": override removed");
                    matPickFor.clear();
                    afterChange(false);
                } else {
                    MessageBoxA(host.window(), err.c_str(), "Reset failed", MB_OK | MB_ICONERROR);
                }
            }
        }
        ImGui::TextDisabled("Takes effect on the next compile.");
    }
    if (auto it = an->usedBy.find({Kind::Material, a.name}); it != an->usedBy.end()) {
        if (ImGui::CollapsingHeader(("Used by (" + std::to_string(it->second.size()) + ")").c_str(), ImGuiTreeNodeFlags_DefaultOpen))
            for (const std::string& u : it->second) {
                const std::string model = u.rfind("model ", 0) == 0 ? u.substr(6) : std::string();
                if (!model.empty() && ImGui::Selectable(u.c_str())) selectAsset(Kind::XModel, model);
                else if (model.empty()) ImGui::BulletText("%s", u.c_str());
            }
    }
}

// ---- weapon editor ----

void AssetPanel::drawWeaponEditor(const Asset& a) {
    const assetman::Analysis* an = analysis.get();
    if (weaponEditName != a.name) {
        std::string text, err;
        {
            std::ifstream in(a.path, std::ios::binary);
            text.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
        }
        weaponEdit = {};
        if (!weaponEdit.parse(text, err)) {
            ImGui::TextColored(levelColor(Issue::Level::Error), "%s", err.c_str());
            return;
        }
        weaponEditName = a.name;
        weaponDirty = false;
    }
    ImGui::BeginDisabled(!weaponDirty);
    if (ImGui::Button("Save") || (weaponDirty && ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) &&
                                  ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_S, false))) {
        std::string err;
        if (assetman::saveWeapon(a, weaponEdit, err)) {
            weaponDirty = false;
            host.log("Saved weapon " + a.name);
            rescan();
        } else {
            MessageBoxA(host.window(), err.c_str(), "Save failed", MB_OK | MB_ICONERROR);
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Revert")) weaponEditName.clear();
    ImGui::EndDisabled();
    ImGui::SameLine();
    if (weaponDirty) ImGui::TextColored(levelColor(Issue::Level::Warning), "unsaved changes");
    else ImGui::TextDisabled("%zu keys", weaponEdit.kv.size());

    if (!ImGui::BeginTabBar("##wtabs")) return;
    const std::vector<std::string> modelNames = index.names(Kind::XModel), animNames = index.names(Kind::XAnim),
                                   fxNames = index.names(Kind::Effect);
    // One reference row: key, value (typed or picked from zone_source), and where it resolves.
    auto refRow = [&](const std::string& key, weapondef::RefKind rk) {
        ImGui::PushID(key.c_str());
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::TextUnformatted(key.c_str());
        ImGui::TableNextColumn();
        const std::string* cur = weaponEdit.get(key);
        std::string v = cur ? *cur : "";
        const std::vector<std::string>& pick = rk == weapondef::RefKind::Model ? modelNames
                                               : rk == weapondef::RefKind::Anim ? animNames
                                                                                : fxNames;
        ImGui::SetNextItemWidth(-30);
        if (inputString("##v", v)) weaponEdit.set(key, v), weaponDirty = true;
        ImGui::SameLine(0, 2);
        if (ImGui::BeginCombo("##pick", nullptr, ImGuiComboFlags_NoPreview | ImGuiComboFlags_PopupAlignLeft | ImGuiComboFlags_HeightLarge)) {
            if (ImGui::Selectable("(none)")) weaponEdit.set(key, ""), weaponDirty = true;
            for (const std::string& n : pick)
                if (ImGui::Selectable(n.c_str(), iequals(n, v))) weaponEdit.set(key, n), weaponDirty = true;
            ImGui::EndCombo();
        }
        ImGui::TableNextColumn();
        v = weaponEdit.get(key) ? *weaponEdit.get(key) : "";
        if (v.empty()) ImGui::TextDisabled("-");
        else {
            std::string res;
            if (rk == weapondef::RefKind::Model) {
                res = zsrc::resolve(v, modelNames);
                if (res.empty() && iequals(key, "handModel"))
                    for (const std::string& m : modelNames)
                        if (m.rfind("viewhands", 0) == 0) {
                            res = m;
                            break;
                        }
            } else if (rk == weapondef::RefKind::Anim) res = zsrc::resolve(v, animNames);
            else if (rk == weapondef::RefKind::Fx && std::find(fxNames.begin(), fxNames.end(), zsrc::lower(v)) != fxNames.end())
                res = zsrc::lower(v);
            if (!res.empty()) {
                const Kind k = rk == weapondef::RefKind::Model ? Kind::XModel : rk == weapondef::RefKind::Anim ? Kind::XAnim : Kind::Effect;
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4{0.45f, 0.85f, 0.45f, 1});
                if (ImGui::Selectable(("zone_source: " + res).c_str())) selectAsset(k, res);
                ImGui::PopStyleColor();
            } else if (rk == weapondef::RefKind::Anim) {
                ImGui::TextColored(levelColor(Issue::Level::Error), "missing (left empty)");
            } else {
                ImGui::TextColored(levelColor(Issue::Level::Warning), "by name (stock)");
                if (ImGui::IsItemHovered())
                    ImGui::SetTooltip("Not in zone_source: the game looks it up by name. It works only if a loaded zone\n"
                                      "has it (common stock assets do); a missing model shows the default model.");
            }
        }
        ImGui::PopID();
    };
    auto refTable = [&](const char* id, auto rows) {
        if (!ImGui::BeginTable(id, 3, ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_Resizable)) return;
        ImGui::TableSetupColumn("key", ImGuiTableColumnFlags_WidthFixed, 170);
        ImGui::TableSetupColumn("value", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("resolves to", ImGuiTableColumnFlags_WidthFixed, 230);
        ImGui::TableHeadersRow();
        rows();
        ImGui::EndTable();
    };

    if (ImGui::BeginTabItem("Models & anims")) {
        ImGui::TextDisabled("Pick from zone_source with the arrow, or type a stock name. Green = compiled into the map.");
        if (ImGui::CollapsingHeader("Models", ImGuiTreeNodeFlags_DefaultOpen))
            refTable("##wmodels", [&] {
                for (const char* k : {"gunModel", "handModel", "worldModel", "knifeModel", "worldKnifeModel", "worldClipModel",
                                      "rocketModel", "projectileModel"})
                    if (weaponEdit.get(k) || !std::strcmp(k, "gunModel") || !std::strcmp(k, "handModel") || !std::strcmp(k, "worldModel"))
                        refRow(k, weapondef::RefKind::Model);
                for (const auto& [k, v] : weaponEdit.kv)  // gunModel2.. / worldModel2.. in use
                    if (!v.empty() && weapondef::refKind(k) == weapondef::RefKind::Model && k.size() > 0 &&
                        std::isdigit(static_cast<unsigned char>(k.back())))
                        refRow(k, weapondef::RefKind::Model);
            });
        if (ImGui::CollapsingHeader("Animations (all 37 slots)", ImGuiTreeNodeFlags_DefaultOpen))
            refTable("##wanims", [&] {
                for (int s = 1; s < weapondef::kAnimCount; s++) refRow(weapondef::animKey(s), weapondef::RefKind::Anim);
            });
        if (ImGui::CollapsingHeader("Effects"))
            refTable("##wfx", [&] {
                for (const char* k : {"viewFlashEffect", "worldFlashEffect", "viewShellEjectEffect", "worldShellEjectEffect",
                                      "viewLastShotEjectEffect", "worldLastShotEjectEffect", "projExplosionEffect", "projTrailEffect"})
                    refRow(k, weapondef::RefKind::Fx);
            });
        ImGui::EndTabItem();
    }

    if (ImGui::BeginTabItem("Stats")) {
        auto num = [&](const char* k) {
            const std::string* v = weaponEdit.get(k);
            return v ? std::strtod(v->c_str(), nullptr) : 0.0;
        };
        const double ft = num("fireTime");
        ImGui::Text("%.0f RPM  |  %.0f -> %.0f damage over %.0f..%.0f units  |  %.0f / %.0f rounds", ft > 0 ? 60.0 / ft : 0.0,
                    num("damage"), num("minDamage"), num("maxDamageRange"), num("minDamageRange"), num("clipSize"), num("maxAmmo"));
        if (ImGui::BeginTable("##wstats", 2, ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH)) {
            ImGui::TableSetupColumn("stat", ImGuiTableColumnFlags_WidthFixed, 170);
            ImGui::TableSetupColumn("value", ImGuiTableColumnFlags_WidthStretch);
            for (const StatKey& sk : kStatKeys) {
                ImGui::PushID(sk.key);
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(sk.label);
                if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s%s%s", sk.key, *sk.help ? "\n" : "", sk.help);
                ImGui::TableNextColumn();
                const std::string* cur = weaponEdit.get(sk.key);
                std::string v = cur ? *cur : "";
                ImGui::SetNextItemWidth(-1);
                if (const char* const* names = enumNamesFor(sk.key)) {
                    if (ImGui::BeginCombo("##e", v.empty() ? names[0] : v.c_str())) {
                        for (int e = 0; names[e]; e++)
                            if (ImGui::Selectable(names[e], iequals(v, names[e]))) weaponEdit.set(sk.key, names[e]), weaponDirty = true;
                        ImGui::EndCombo();
                    }
                } else if (inputString("##v", v)) {
                    weaponEdit.set(sk.key, v);
                    weaponDirty = true;
                }
                ImGui::PopID();
            }
            ImGui::EndTable();
        }
        ImGui::EndTabItem();
    }

    if (ImGui::BeginTabItem("All keys")) {
        ImGui::SetNextItemWidth(200);
        ImGui::InputTextWithHint("##kfilter", "filter keys / values", weaponKeyFilter, sizeof weaponKeyFilter);
        ImGui::SameLine();
        ImGui::SetNextItemWidth(170);
        if (ImGui::BeginCombo("##newkey", weaponNewKey[0] ? weaponNewKey : "add key...", ImGuiComboFlags_HeightLarge)) {
            ImGui::SetNextItemWidth(-1);
            if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
            ImGui::InputTextWithHint("##nk", "key name", weaponNewKey, sizeof weaponNewKey);
            for (const weapondef::Field& f : weapondef::fields())
                if (!weaponEdit.get(f.key) && containsNoCase(f.key, weaponNewKey) && ImGui::Selectable(f.key))
                    strncpy_s(weaponNewKey, f.key, _TRUNCATE);
            for (int s = 1; s < weapondef::kAnimCount; s++)
                if (!weaponEdit.get(weapondef::animKey(s)) && containsNoCase(weapondef::animKey(s), weaponNewKey) &&
                    ImGui::Selectable(weapondef::animKey(s)))
                    strncpy_s(weaponNewKey, weapondef::animKey(s), _TRUNCATE);
            ImGui::EndCombo();
        }
        ImGui::SameLine();
        ImGui::SetNextItemWidth(160);
        ImGui::InputTextWithHint("##nv", "value", weaponNewValue, sizeof weaponNewValue);
        ImGui::SameLine();
        ImGui::BeginDisabled(!weaponNewKey[0]);
        if (ImGui::Button("Add")) {
            weaponEdit.set(weaponNewKey, weaponNewValue);
            weaponDirty = true;
            weaponNewKey[0] = weaponNewValue[0] = 0;
        }
        ImGui::EndDisabled();
        if (ImGui::BeginTable("##wkeys", 3, ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_ScrollY | ImGuiTableFlags_Resizable)) {
            ImGui::TableSetupColumn("key", ImGuiTableColumnFlags_WidthFixed, 200);
            ImGui::TableSetupColumn("value", ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableSetupColumn("##del", ImGuiTableColumnFlags_WidthFixed, 22);
            ImGui::TableSetupScrollFreeze(0, 1);
            ImGui::TableHeadersRow();
            std::vector<int> rows;
            for (int i = 0; i < static_cast<int>(weaponEdit.kv.size()); i++)
                if (containsNoCase(weaponEdit.kv[i].first, weaponKeyFilter) || containsNoCase(weaponEdit.kv[i].second, weaponKeyFilter))
                    rows.push_back(i);
            int erase = -1;
            ImGuiListClipper clip;
            clip.Begin(static_cast<int>(rows.size()));
            while (clip.Step())
                for (int r = clip.DisplayStart; r < clip.DisplayEnd; r++) {
                    auto& [k, v] = weaponEdit.kv[rows[r]];
                    ImGui::PushID(rows[r]);
                    ImGui::TableNextRow();
                    ImGui::TableNextColumn();
                    ImGui::TextUnformatted(k.c_str());
                    ImGui::TableNextColumn();
                    ImGui::SetNextItemWidth(-1);
                    const bool multi = v.find('\n') != std::string::npos;
                    if (multi ? inputMultiline("##v", v, {-1, ImGui::GetTextLineHeight() * 4}) : inputString("##v", v)) weaponDirty = true;
                    if (const char* const* names = enumNamesFor(k); names && ImGui::IsItemHovered()) {
                        std::string list;
                        for (int e = 0; names[e]; e++) list += std::string(e ? ", " : "") + names[e];
                        ImGui::SetTooltip("one of: %s", list.c_str());
                    }
                    ImGui::TableNextColumn();
                    if (ImGui::SmallButton("x")) erase = rows[r];
                    ImGui::PopID();
                }
            ImGui::EndTable();
            if (erase >= 0) {
                weaponEdit.kv.erase(weaponEdit.kv.begin() + erase);
                weaponDirty = true;
            }
        }
        ImGui::EndTabItem();
    }

    if (an)
        if (auto it = an->weapons.find(a.name); it != an->weapons.end() && !it->second.warnings.empty() &&
                                                ImGui::BeginTabItem(("Compiler notes (" + std::to_string(it->second.warnings.size()) + ")").c_str())) {
            ImGui::TextDisabled("From the last save, as the map compiler reads the file:");
            for (const std::string& w : it->second.warnings) ImGui::BulletText("%s", w.c_str());
            ImGui::EndTabItem();
        }
    ImGui::EndTabBar();
}

// ---- file operations ----

void AssetPanel::drawPopups() {
    static const char* const titles[] = {"", "Rename asset", "Duplicate weapon", "New weapon", "New menu"};
    if (popup != Popup::None && !ImGui::IsPopupOpen(titles[static_cast<int>(popup)]))
        ImGui::OpenPopup(titles[static_cast<int>(popup)]);
    for (int p = 1; p <= 4; p++) {
        if (!ImGui::BeginPopupModal(titles[p], nullptr, ImGuiWindowFlags_AlwaysAutoResize)) continue;
        const Popup kind = static_cast<Popup>(p);
        const Asset* a = index.find(selKind, selName);
        if (kind != Popup::NewWeapon && kind != Popup::NewMenu && a) ImGui::Text("%s  %s", assetman::kindName(a->kind), a->name.c_str());
        if (kind == Popup::NewMenu) ImGui::TextDisabled("zone_source/ui/scriptmenus/<name>.menu; the menu is named the same");
        if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
        const bool enter = ImGui::InputText("New name", popupName, sizeof popupName, ImGuiInputTextFlags_EnterReturnsTrue);
        ImGui::TextDisabled("lowercase letters, digits and _");
        int& gun = newGun;
        int& world = newWorld;
        const std::vector<std::string> models = index.names(Kind::XModel);
        if (kind == Popup::NewWeapon) {
            auto modelCombo = [&](const char* label, int& idx) {
                if (ImGui::BeginCombo(label, idx >= 0 && idx < static_cast<int>(models.size()) ? models[idx].c_str() : "(none)")) {
                    if (ImGui::Selectable("(none)", idx < 0)) idx = -1;
                    for (int i = 0; i < static_cast<int>(models.size()); i++)
                        if (ImGui::Selectable(models[i].c_str(), i == idx)) idx = i;
                    ImGui::EndCombo();
                }
            };
            modelCombo("View model", gun);
            modelCombo("World model", world);
            ImGui::TextDisabled("Starts from a full-auto rifle (AK-74u stats); set anims in the weapon's tabs.");
        }
        if (kind == Popup::Rename && a) {
            if (a->kind == Kind::XModel || a->kind == Kind::XAnim || a->kind == Kind::Effect)
                ImGui::Checkbox(a->kind == Kind::XModel ? "Update weapon files and map entities that use it" : "Update weapon files that use it",
                                &updateRefs);
            if (a->kind == Kind::Image) ImGui::TextColored(levelColor(Issue::Level::Warning), "Models find textures by file name: ones using it lose it.");
            if (a->kind == Kind::Weapon) ImGui::TextDisabled("Scripts that give the weapon by name aren't changed.");
        }
        if (!popupError.empty()) ImGui::TextColored(levelColor(Issue::Level::Error), "%s", popupError.c_str());
        bool ok = ImGui::Button("OK", {100, 0}) || enter;
        ImGui::SameLine();
        if (ImGui::Button("Cancel", {100, 0}) || ImGui::IsKeyPressed(ImGuiKey_Escape)) {
            popup = Popup::None;
            ImGui::CloseCurrentPopup();
            ok = false;
        }
        if (ok) {
            std::string err;
            const std::string name = popupName;
            bool done = false, preview = false;
            if (kind == Popup::NewMenu) {
                fs::path made;
                done = assetman::newMenu(rootDir, name, made, err);
                if (done) host.log("Created menu " + made.string() + " (precachemenu( \"" + name + "\" ); then level.player openpopupmenu( \"" + name + "\" );)");
            } else if (kind == Popup::NewWeapon) {
                done = assetman::newWeapon(rootDir, name, gun >= 0 && gun < static_cast<int>(models.size()) ? models[gun] : "",
                                           world >= 0 && world < static_cast<int>(models.size()) ? models[world] : "", err);
                if (done) host.log("Created weapon " + name);
            } else if (a && kind == Popup::Duplicate) {
                done = assetman::duplicateWeapon(index, *a, name, err);
                if (done) host.log("Duplicated weapon " + a->name + " as " + name);
            } else if (a && kind == Popup::Rename) {
                if (a->kind == Kind::Weapon && weaponDirty) {
                    assetman::saveWeapon(*a, weaponEdit, err);
                    weaponDirty = false;
                }
                std::vector<fs::path> changed;
                const std::string old = a->name;
                const Kind k = a->kind;
                done = assetman::renameAsset(index, *a, name, updateRefs, changed, err);
                if (done) {
                    host.log("Renamed " + old + " -> " + name + (changed.empty() ? "" : " (" + std::to_string(changed.size()) + " weapon file(s) updated)"));
                    if (k == Kind::XModel && updateRefs) host.renameEntityModels(old, name);
                    preview = k == Kind::XModel || k == Kind::Image;
                    weaponEditName.clear();
                }
            }
            if (done) {
                Kind k = kind == Popup::Rename && a ? a->kind : Kind::Weapon;
                std::string sel = name;
                if (kind == Popup::Rename && a && a->kind == Kind::Image) sel = name + zsrc::lower(a->path.extension().string());
                if (kind == Popup::Rename && a && (a->kind == Kind::Effect || a->kind == Kind::Script || a->kind == Kind::Menu)) {
                    const size_t slash = a->name.rfind('/');
                    sel = (slash == std::string::npos ? "" : a->name.substr(0, slash + 1)) + name +
                          (a->kind == Kind::Script || a->kind == Kind::Menu ? zsrc::lower(a->path.extension().string()) : "");
                }
                if (kind == Popup::NewMenu) k = Kind::Menu, sel = "scriptmenus/" + name + ".menu";
                afterChange(preview);
                selKind = k;
                selName = sel;
                showProblems = false;
                popup = Popup::None;
                ImGui::CloseCurrentPopup();
            } else {
                popupError = err;
            }
        }
        ImGui::EndPopup();
    }
}

namespace {
std::string lowerStr(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}
// Every space-separated word of the (lower-case) filter is in the name.
bool nameMatches(const std::string& name, const std::string& filter) {
    if (filter.empty()) return true;
    const std::string n = lowerStr(name);
    for (size_t a = 0; a < filter.size();) {
        size_t b = filter.find(' ', a);
        if (b == std::string::npos) b = filter.size();
        if (b > a && n.find(filter.substr(a, b - a)) == std::string::npos) return false;
        a = b + 1;
    }
    return true;
}
const char* zoneKindLabel(zexport::ZoneKind k) {
    switch (k) {
    case zexport::ZoneKind::Singleplayer: return "Singleplayer";
    case zexport::ZoneKind::Multiplayer: return "Multiplayer";
    default: return "Shared (code, localized, patch)";
    }
}
// A type filter: "All types" or one type with its count. Exportable types are listed first.
void typeCombo(const char* id, int& sel, const std::map<uint32_t, size_t>& counts, bool exportableOnly) {
    char preview[96];
    if (sel < 0) std::snprintf(preview, sizeof preview, "All types");
    else std::snprintf(preview, sizeof preview, "%s", zexport::typeName(static_cast<uint32_t>(sel)));
    ImGui::SetNextItemWidth(200);
    if (!ImGui::BeginCombo(id, preview)) return;
    if (ImGui::Selectable("All types", sel < 0)) sel = -1;
    for (int pass = 0; pass < 2; pass++) {
        if (pass == 1 && exportableOnly) break;
        if (pass == 1) ImGui::SeparatorText("no exporter (listed only)");
        for (const auto& [t, n] : counts) {
            if (zexport::canExport(t) != (pass == 0)) continue;
            char label[96];
            std::snprintf(label, sizeof label, "%s (%zu)", zexport::typeName(t), n);
            if (ImGui::Selectable(label, sel == static_cast<int>(t))) sel = static_cast<int>(t);
            if (ImGui::IsItemHovered() && zexport::canExport(t)) ImGui::SetTooltip("-> zone_source/%s", zexport::exportTarget(t));
        }
    }
    ImGui::EndCombo();
}
}  // namespace

void AssetPanel::startGameExport(std::vector<ExportPick> picks) {
    if (picks.empty() || rootDir.empty() || exportJob.valid()) return;
    const std::shared_ptr<GameZones> loaded = gameZones;
    const std::string root = rootDir, game = host.gameDir(), cache = host.cacheDir();
    const bool overwrite = exportOverwrite;
    host.log("Export from game: " + std::to_string(picks.size()) + " asset(s)...");
    exportJob = std::async(std::launch::async, [picks, loaded, root, game, cache, overwrite] {
        std::vector<std::string> lines;
        zexport::GameImages images(game);
        const auto mats = zexport::loadMaterialCache(cache);
        const fs::path zoneDir = fs::path(game) / "zone" / "english";
        std::map<std::string, std::vector<ExportPick>> byZone;
        for (const ExportPick& p : picks) byZone[p.zone].push_back(p);
        // Zones by path: the browser's loaded ones, else loaded here once (common.ff serves them all).
        std::map<std::string, std::shared_ptr<zexport::Zone>> opened;
        auto get = [&](const std::string& path, std::string& err) -> const zexport::Zone* {
            if (loaded && loaded->error.empty()) {
                if (fs::path(loaded->main.path) == fs::path(path)) return &loaded->main;
                if (loaded->hasBase && fs::path(loaded->base.path) == fs::path(path)) return &loaded->base;
                if (loaded->hasCommon && fs::path(loaded->common.path) == fs::path(path)) return &loaded->common;
            }
            if (auto it = opened.find(path); it != opened.end()) {
                if (!it->second) err = fs::path(path).filename().string() + " doesn't load offline";
                return it->second.get();
            }
            auto z = std::make_shared<zexport::Zone>();
            if (!zexport::open(path, *z, err)) z.reset();
            opened[path] = z;
            return z.get();
        };
        size_t done = 0, failed = 0, files = 0;
        for (const auto& [zf, list] : byZone) {
            const std::string path = (zoneDir / zf).string();
            std::string err;
            const zexport::Zone* z = get(path, err);
            if (!z) {
                lines.push_back("Export from " + zf + " failed: " + err);
                failed += list.size();
                continue;
            }
            const zexport::Related rel = zexport::relatedZones(path);
            zexport::Options o;
            o.zoneSourceDir = root;
            o.overwrite = overwrite;
            std::string relErr;
            if (!rel.baseLevel.empty())
                if (const zexport::Zone* b = get(rel.baseLevel, relErr)) o.more.push_back(b);
            if (!rel.common.empty())
                if (const zexport::Zone* c = get(rel.common, relErr)) o.alwaysLoaded = c;
            o.streamedImage = [&images](const std::string& n, IwiImage& out) { return images.load(n, out); };
            o.materialImage = [&mats](const std::string& m) {
                auto it = mats.find(m);
                return it == mats.end() ? std::string() : it->second;
            };
            for (const ExportPick& p : list) {
                zexport::Report r;
                const std::string what = std::string(zexport::typeName(p.type)) + " " + p.name;
                if (!zexport::exportAsset(*z, p.type, p.name, o, r, err)) {
                    lines.push_back("Export " + what + " failed: " + err);
                    failed++;
                    continue;
                }
                done++;
                files += r.written.size();
                std::string line = "Exported " + what + " from " + zf + ": " + std::to_string(r.written.size()) + " file(s) written";
                if (!r.kept.empty()) line += ", " + std::to_string(r.kept.size()) + " already there (kept; tick Overwrite to replace)";
                lines.push_back(line);
                for (const std::string& x : r.warnings) lines.push_back("  " + x);
            }
        }
        lines.push_back("Export from game: " + std::to_string(done) + " exported, " + std::to_string(failed) + " failed, " +
                        std::to_string(files) + " file(s) written to zone_source");
        return lines;
    });
}

void AssetPanel::drawGameExport() {
    // Finished jobs first (also while the window is closed).
    if (gameZoneJob.valid() && gameZoneJob.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
        gameZones = gameZoneJob.get();
        exportPick.clear();
        exportType = -1;
        if (!gameZones->error.empty()) host.log("Export from game: " + gameZones->error);
    }
    if (exportJob.valid() && exportJob.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
        for (const std::string& line : exportJob.get()) host.log(line);
        afterChange(true);
    }
    if (catalogJob.valid() && catalogJob.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
        auto c = catalogJob.get();
        catalogPartial = catalogProgress && catalogProgress->cancel;
        catalogCounts.clear();
        for (const zexport::Catalog::Entry& e : c->entries) catalogCounts[e.type]++;
        catalog = std::move(c);
        findKey.clear();
        findPick.clear();
    }
    if (!exportOpen) return;
    if (gameZoneFiles.empty()) gameZoneFiles = zexport::gameZoneFiles(host.gameDir());
    if (!pendingZone.empty() && !gameZoneJob.valid()) {
        for (int i = 0; i < static_cast<int>(gameZoneFiles.size()); i++)
            if (lowerStr(gameZoneFiles[i]) == lowerStr(pendingZone)) loadGameZone(i);
        pendingZone.clear();
    }
    ImGui::SetNextWindowSize({900, 600}, ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Export from game", &exportOpen)) {
        ImGui::End();
        return;
    }
    const bool busy = gameZoneJob.valid() || exportJob.valid();
    if (rootDir.empty()) ImGui::TextColored({1, 0.6f, 0.3f, 1}, "%s", noRoot.c_str());
    ImGui::Checkbox("Overwrite files already in zone_source", &exportOverwrite);
    ImGui::SameLine();
    ImGui::Checkbox("Exportable types only", &exportableOnly);
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("Exported: weapons, xmodels, anims, images, sounds, effects, tracers, menus and rawfiles.\n"
                          "Untick to list every asset type of a zone (materials, techsets, shaders...).");
    if (exportJob.valid()) {
        ImGui::SameLine();
        ImGui::TextColored({1, 0.85f, 0.4f, 1}, "exporting...");
    }
    if (ImGui::BeginTabBar("##getabs")) {
        if (ImGui::BeginTabItem("Browse a zone")) {
            drawZoneBrowser(busy);
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Find by name (every zone)", nullptr, pendingFindTab ? ImGuiTabItemFlags_SetSelected : 0)) {
            pendingFindTab = false;
            drawCatalogSearch(busy);
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
    ImGui::End();
}

void AssetPanel::loadGameZone(int index) {
    if (index < 0 || index >= static_cast<int>(gameZoneFiles.size()) || gameZoneJob.valid() || exportJob.valid()) return;
    gameZoneSel = index;
    const std::string path = (fs::path(host.gameDir()) / "zone" / "english" / gameZoneFiles[index]).string();
    gameZones.reset();
    gameZoneJob = std::async(std::launch::async, [path] {
        auto g = std::make_shared<GameZones>();
        std::string err;
        if (!zexport::open(path, g->main, err)) {
            g->error = err;
            return g;
        }
        const zexport::Related rel = zexport::relatedZones(path);
        g->hasBase = !rel.baseLevel.empty() && zexport::open(rel.baseLevel, g->base, err);
        g->hasCommon = !rel.common.empty() && zexport::open(rel.common, g->common, err);
        g->assets = zexport::listAssets(g->main);
        return g;
    });
}

void AssetPanel::openGameExport(const std::string& zone, const std::string& search) {
    exportOpen = true;
    pendingZone = zone;
    if (!search.empty()) {
        strncpy_s(findFilter, search.c_str(), _TRUNCATE);
        pendingFindTab = true;
    }
}

void AssetPanel::drawZoneBrowser(bool busy) {
    if (!ImGui::BeginTable("##ge", 2, ImGuiTableFlags_Resizable | ImGuiTableFlags_BordersInnerV)) return;
    ImGui::TableSetupColumn("zones", ImGuiTableColumnFlags_WidthFixed, 230);
    ImGui::TableSetupColumn("assets", ImGuiTableColumnFlags_WidthStretch);
    ImGui::TableNextColumn();
    ImGui::SetNextItemWidth(-1);
    ImGui::InputTextWithHint("##gzf", "filter zones", gameZoneFilter, sizeof gameZoneFilter);
    bool load = false;
    if (ImGui::BeginChild("##zones", {0, -30})) {
        const std::string lf = lowerStr(gameZoneFilter);
        for (zexport::ZoneKind kind : {zexport::ZoneKind::Singleplayer, zexport::ZoneKind::Multiplayer, zexport::ZoneKind::Shared}) {
            bool header = false;
            for (int i = 0; i < static_cast<int>(gameZoneFiles.size()); i++) {
                if (zexport::zoneKind(gameZoneFiles[i]) != kind || !nameMatches(gameZoneFiles[i], lf)) continue;
                if (!header) ImGui::SeparatorText(zoneKindLabel(kind)), header = true;
                if (ImGui::Selectable(gameZoneFiles[i].c_str(), gameZoneSel == i, ImGuiSelectableFlags_AllowDoubleClick)) {
                    gameZoneSel = i;
                    load |= ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left);
                }
            }
        }
    }
    ImGui::EndChild();
    ImGui::BeginDisabled(busy || gameZoneSel < 0);
    load |= ImGui::Button(gameZoneJob.valid() ? "Loading..." : "Load zone", {-1, 0});
    ImGui::EndDisabled();
    if (load && !busy) loadGameZone(gameZoneSel);

    ImGui::TableNextColumn();
    if (!gameZones || !gameZones->error.empty()) {
        if (gameZoneJob.valid()) ImGui::TextDisabled("Loading the zone...");
        else if (gameZones) ImGui::TextColored({1, 0.5f, 0.4f, 1}, "%s", gameZones->error.c_str());
        else ImGui::TextDisabled("Pick a zone and load it (double-click). Singleplayer and multiplayer zones both work.");
        ImGui::EndTable();
        return;
    }
    const GameZones& g = *gameZones;
    const std::string zoneFile = fs::path(g.main.path).filename().string();
    ImGui::Text("%s", zoneFile.c_str());
    ImGui::SameLine();
    ImGui::TextDisabled("%zu assets%s%s", g.assets.size(), g.hasBase ? (", also searching " + fs::path(g.base.path).filename().string()).c_str() : "",
                        g.hasCommon ? (" (what " + fs::path(g.common.path).filename().string() + " has stays a name)").c_str() : "");
    std::map<uint32_t, size_t> counts;
    for (const zexport::AssetRef& a : g.assets) counts[a.type]++;
    if (exportableOnly && exportType >= 0 && !zexport::canExport(static_cast<uint32_t>(exportType))) exportType = -1;
    typeCombo("##getype", exportType, counts, exportableOnly);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(-1);
    ImGui::InputTextWithHint("##gename", "filter by name (several words: all must match)", exportFilter, sizeof exportFilter);
    const std::string lf = lowerStr(exportFilter);
    auto shown = [&](const zexport::AssetRef& a) {
        return (exportType < 0 || static_cast<int>(a.type) == exportType) && (!exportableOnly || zexport::canExport(a.type)) && nameMatches(a.name, lf);
    };
    if (ImGui::BeginChild("##geassets", {0, -ImGui::GetFrameHeightWithSpacing() * 2})) {
        // One section per type (the list is sorted by type, then name).
        for (size_t i = 0; i < g.assets.size();) {
            const uint32_t t = g.assets[i].type;
            size_t end = i;
            while (end < g.assets.size() && g.assets[end].type == t) end++;
            std::vector<size_t> rows;
            for (size_t k = i; k < end; k++)
                if (shown(g.assets[k])) rows.push_back(k);
            i = end;
            if (rows.empty()) continue;
            const bool can = zexport::canExport(t);
            char label[160];
            std::snprintf(label, sizeof label, "%s  (%zu)%s%s###t%u", zexport::typeName(t), rows.size(), can ? "   -> " : "   (listed only)",
                          can ? zexport::exportTarget(t) : "", t);
            const ImGuiTreeNodeFlags fl = (exportType >= 0 || !lf.empty() || t == 28) ? ImGuiTreeNodeFlags_DefaultOpen : 0;
            if (exportType >= 0 || !lf.empty()) ImGui::SetNextItemOpen(true, ImGuiCond_Always);
            if (!ImGui::CollapsingHeader(label, fl)) continue;
            ImGui::PushID(static_cast<int>(t));
            ImGui::BeginDisabled(!can);
            ImGuiListClipper clip;
            clip.Begin(static_cast<int>(rows.size()));
            while (clip.Step())
                for (int r = clip.DisplayStart; r < clip.DisplayEnd; r++) {
                    const zexport::AssetRef& a = g.assets[rows[r]];
                    const ExportPick key{zoneFile, a.type, a.name};
                    bool on = exportPick.count(key) != 0;
                    ImGui::PushID(r);
                    if (ImGui::Checkbox(a.name.c_str(), &on)) on ? (void)exportPick.insert(key) : (void)exportPick.erase(key);
                    ImGui::PopID();
                }
            ImGui::EndDisabled();
            ImGui::PopID();
        }
    }
    ImGui::EndChild();
    if (ImGui::Button("Tick shown")) {
        size_t n = 0;
        for (const zexport::AssetRef& a : g.assets)
            if (shown(a) && zexport::canExport(a.type) && n++ < 5000) exportPick.insert({zoneFile, a.type, a.name});
    }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Ticks every exportable asset the type and name filters show (up to 5000).");
    ImGui::SameLine();
    if (ImGui::Button("Untick all")) exportPick.clear();
    ImGui::SameLine();
    ImGui::TextDisabled("%zu ticked", exportPick.size());
    ImGui::BeginDisabled(busy || exportPick.empty() || rootDir.empty());
    if (ImGui::Button(exportJob.valid() ? "Exporting..." : "Export ticked to zone_source", {-1, 0}))
        startGameExport(std::vector<ExportPick>(exportPick.begin(), exportPick.end()));
    ImGui::EndDisabled();
    ImGui::EndTable();
}

void AssetPanel::drawCatalogSearch(bool busy) {
    auto startIndex = [this] {
        auto prog = std::make_shared<CatalogProgress>();
        catalogProgress = prog;
        const std::string game = host.gameDir(), cache = host.cacheDir();
        catalogJob = std::async(std::launch::async, [prog, game, cache] {
            auto c = std::make_shared<zexport::Catalog>();
            zexport::buildCatalog(game, cache, *c, [prog](size_t done, size_t total, const std::string& zone) {
                prog->done = done;
                prog->total = total;
                {
                    std::lock_guard<std::mutex> lock(prog->m);
                    prog->zone = zone;
                }
                return !prog->cancel.load();
            });
            return c;
        });
    };
    if (!catalog && !catalogJob.valid()) startIndex();  // reads the cache; loads only zones it hasn't seen
    if (catalogJob.valid()) {
        const size_t done = catalogProgress->done, total = catalogProgress->total;
        std::string zone;
        {
            std::lock_guard<std::mutex> lock(catalogProgress->m);
            zone = catalogProgress->zone;
        }
        ImGui::TextWrapped("Indexing the game's zones (once; later only new or changed zones are read again)...");
        char overlay[160];
        std::snprintf(overlay, sizeof overlay, "%zu / %zu  %s", done, total, zone.c_str());
        ImGui::ProgressBar(total ? static_cast<float>(done) / total : 0.0f, {-90, 0}, overlay);
        ImGui::SameLine();
        if (ImGui::Button("Stop", {-1, 0})) catalogProgress->cancel = true;
        return;
    }
    if (!catalog) return;
    ImGui::TextDisabled("%zu zones, %zu assets indexed%s", catalog->zones.size(), catalog->entries.size(), catalogPartial ? " (stopped early)" : "");
    if (!catalog->failed.empty()) {
        ImGui::SameLine();
        ImGui::TextDisabled("| %zu zone(s) don't load offline", catalog->failed.size());
        if (ImGui::IsItemHovered()) {
            std::string tip;
            for (const std::string& f : catalog->failed) tip += f + "\n";
            ImGui::SetTooltip("%s", tip.c_str());
        }
    }
    ImGui::SameLine();
    if (ImGui::SmallButton("Refresh")) {
        catalog.reset();
        startIndex();
        return;
    }
    if (exportableOnly && findType >= 0 && !zexport::canExport(static_cast<uint32_t>(findType))) findType = -1;
    typeCombo("##fitype", findType, catalogCounts, exportableOnly);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(-1);
    ImGui::InputTextWithHint("##finame", "asset name (e.g. m240, viewhands, weap_ak47_fire; several words: all must match)", findFilter,
                             sizeof findFilter);
    // Results, recomputed when the search changes.
    const std::string lf = lowerStr(findFilter);
    const std::string key = lf + "\n" + std::to_string(findType) + (exportableOnly ? "e" : "a");
    if (key != findKey) {
        findKey = key;
        findResults.clear();
        findTruncated = false;
        if (!lf.empty() || findType >= 0)
            for (size_t i = 0; i < catalog->entries.size(); i++) {
                const zexport::Catalog::Entry& e = catalog->entries[i];
                if ((findType >= 0 && static_cast<int>(e.type) != findType) || (exportableOnly && !zexport::canExport(e.type)) || !nameMatches(e.name, lf))
                    continue;
                if (findResults.size() >= 20000) {
                    findTruncated = true;
                    break;
                }
                findResults.push_back(i);
            }
        std::stable_sort(findResults.begin(), findResults.end(), [this](size_t a, size_t b) {
            const auto &ea = catalog->entries[a], &eb = catalog->entries[b];
            if (ea.type != eb.type) return ea.type < eb.type;
            return ea.name < eb.name;
        });
    }
    if (lf.empty() && findType < 0) {
        ImGui::TextDisabled("Type a name (or pick a type) to search every zone. The same asset is often in several zones: tick the one to export from.");
    } else {
        ImGui::TextDisabled("%zu match(es)%s", findResults.size(), findTruncated ? " (first 20000: narrow the search)" : "");
    }
    const ImGuiTableFlags tf = ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY | ImGuiTableFlags_Resizable | ImGuiTableFlags_BordersInnerV |
                               ImGuiTableFlags_Sortable | ImGuiTableFlags_SortMulti;
    if (ImGui::BeginTable("##finds", 3, tf, {0, -ImGui::GetFrameHeightWithSpacing() * 2})) {
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_DefaultSort, 110);
        ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_DefaultSort);
        ImGui::TableSetupColumn("Zone", ImGuiTableColumnFlags_WidthFixed, 190);
        ImGui::TableHeadersRow();
        // Click a header to sort by it (Shift-click adds a second key); kept until the search changes.
        if (ImGuiTableSortSpecs* sort = ImGui::TableGetSortSpecs(); sort && (sort->SpecsDirty || findSorted != findKey)) {
            std::vector<ImGuiTableColumnSortSpecs> specs(sort->Specs, sort->Specs + sort->SpecsCount);
            const zexport::Catalog& c = *catalog;
            std::stable_sort(findResults.begin(), findResults.end(), [&](size_t a, size_t b) {
                const auto &ea = c.entries[a], &eb = c.entries[b];
                for (const ImGuiTableColumnSortSpecs& sp : specs) {
                    int d = 0;
                    if (sp.ColumnIndex == 0) d = std::strcmp(zexport::typeName(ea.type), zexport::typeName(eb.type));
                    else if (sp.ColumnIndex == 1) d = lowerStr(ea.name).compare(lowerStr(eb.name));
                    else d = c.zones[ea.zone].compare(c.zones[eb.zone]);
                    if (d) return sp.SortDirection == ImGuiSortDirection_Descending ? d > 0 : d < 0;
                }
                return false;
            });
            sort->SpecsDirty = false;
            findSorted = findKey;
        }
        ImGuiListClipper clip;
        clip.Begin(static_cast<int>(findResults.size()));
        while (clip.Step())
            for (int r = clip.DisplayStart; r < clip.DisplayEnd; r++) {
                const zexport::Catalog::Entry& e = catalog->entries[findResults[r]];
                const ExportPick pk{catalog->zones[e.zone], e.type, e.name};
                const bool can = zexport::canExport(e.type);
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::TextDisabled("%s", zexport::typeName(e.type));
                ImGui::TableNextColumn();
                bool on = findPick.count(pk) != 0;
                ImGui::PushID(r);
                ImGui::BeginDisabled(!can);
                if (ImGui::Checkbox(e.name.c_str(), &on)) on ? (void)findPick.insert(pk) : (void)findPick.erase(pk);
                ImGui::EndDisabled();
                ImGui::PopID();
                if (can && ImGui::IsItemHovered()) ImGui::SetTooltip("-> zone_source/%s", zexport::exportTarget(e.type));
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(pk.zone.c_str());
            }
        ImGui::EndTable();
    }
    if (ImGui::Button("Tick first of each")) {
        // One tick per asset (its first zone in the list), for "export these, from wherever".
        std::set<std::pair<uint32_t, std::string>> seen;
        for (size_t i : findResults) {
            const zexport::Catalog::Entry& e = catalog->entries[i];
            if (zexport::canExport(e.type) && seen.insert({e.type, lowerStr(e.name)}).second && seen.size() <= 5000)
                findPick.insert({catalog->zones[e.zone], e.type, e.name});
        }
    }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Ticks every exportable match once (from the first zone that has it), up to 5000.");
    ImGui::SameLine();
    if (ImGui::Button("Untick all##f")) findPick.clear();
    ImGui::SameLine();
    ImGui::TextDisabled("%zu ticked", findPick.size());
    ImGui::BeginDisabled(busy || findPick.empty() || rootDir.empty());
    if (ImGui::Button(exportJob.valid() ? "Exporting...##f" : "Export ticked to zone_source##f", {-1, 0}))
        startGameExport(std::vector<ExportPick>(findPick.begin(), findPick.end()));
    ImGui::EndDisabled();
}

void AssetPanel::importFiles() {
    std::vector<char> buf(64 * 1024, 0);
    OPENFILENAMEA ofn{};
    ofn.lStructSize = sizeof ofn;
    ofn.hwndOwner = host.window();
    ofn.lpstrFilter =
        "zone_source assets\0*.xmodel_export;*.xanim_export;*.png;*.tga;*.efx;*.gsc;*.csc;*.atr;*.menu;*.\0"
        "Models (*.xmodel_export)\0*.xmodel_export\0Anims (*.xanim_export)\0*.xanim_export\0"
        "Textures (*.png, *.tga)\0*.png;*.tga\0Effects (*.efx)\0*.efx\0All files (weapon files have no extension)\0*.*\0";
    ofn.lpstrFile = buf.data();
    ofn.nMaxFile = static_cast<DWORD>(buf.size());
    ofn.lpstrTitle = "Import into zone_source";
    ofn.Flags = OFN_NOCHANGEDIR | OFN_FILEMUSTEXIST | OFN_ALLOWMULTISELECT | OFN_EXPLORER;
    if (!GetOpenFileNameA(&ofn)) return;
    std::vector<fs::path> files;
    const char* p = buf.data();
    const std::string first = p;
    p += first.size() + 1;
    if (!*p) files.push_back(first);  // one file: the full path
    else
        for (; *p; p += std::strlen(p) + 1) files.push_back(fs::path(first) / p);
    int ok = 0;
    bool preview = false;
    std::string errors;
    std::string lastName;
    Kind lastKind = Kind::Other;
    for (const fs::path& f : files) {
        std::vector<fs::path> copied;
        std::string err;
        if (assetman::importFile(rootDir, f, copied, err)) {
            ok++;
            for (const fs::path& c : copied) host.log("Imported " + c.string());
            lastKind = assetman::importKind(f);
            lastName = lastKind == Kind::Image ? zsrc::lower(f.filename().string())
                       : lastKind == Kind::Weapon ? zsrc::lower(f.filename().string())
                       : lastKind == Kind::Menu   ? "scriptmenus/" + zsrc::lower(f.filename().string())
                                                  : zsrc::assetName(f);
            preview |= lastKind == Kind::XModel || lastKind == Kind::Image;
        } else {
            errors += err + "\n";
            host.log("Import failed: " + err);
        }
    }
    if (ok) {
        afterChange(preview);
        if (selectAsset(lastKind, lastName)) {}
    }
    if (!errors.empty()) MessageBoxA(host.window(), errors.c_str(), "Some files weren't imported", MB_OK | MB_ICONWARNING);
}

void AssetPanel::deleteAsset(const Asset& a) {
    std::vector<fs::path> files{a.path};
    files.insert(files.end(), a.lods.begin(), a.lods.end());
    std::string msg = "Move " + a.name + " to the Recycle Bin?";
    if (a.lods.size()) msg += "\n(with its " + std::to_string(a.lods.size()) + " LOD file(s))";
    if (analysis)
        if (auto it = analysis->usedBy.find({a.kind, a.name}); it != analysis->usedBy.end() && !it->second.empty())
            msg += "\n\nIt is used by " + std::to_string(it->second.size()) + " other asset(s), e.g. " + it->second[0] + ".";
    if (MessageBoxA(host.window(), msg.c_str(), "Delete asset", MB_OKCANCEL | MB_ICONWARNING) != IDOK) return;
    if (!recycle(files)) {
        MessageBoxA(host.window(), ("Couldn't delete " + a.path.string()).c_str(), "Delete failed", MB_OK | MB_ICONERROR);
        return;
    }
    host.log("Deleted " + a.path.string() + " (Recycle Bin)");
    if (a.kind == Kind::Weapon && weaponEditName == a.name) weaponEditName.clear(), weaponDirty = false;
    selName.clear();
    afterChange(a.kind == Kind::XModel || a.kind == Kind::Image);
}
