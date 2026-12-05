#include "prefab.h"
#include <algorithm>
#include <cctype>
#include <set>
#include "mapio.h"

namespace prefab {
namespace {
constexpr const char* kAttr = "iw4r_prefab ";

std::string brushTag(const Brush& b) {
    for (const std::string& a : b.attrs) {
        if (a.rfind(kAttr, 0) != 0) continue;
        std::string n = a.substr(std::char_traits<char>::length(kAttr));
        while (!n.empty() && (n.back() == ';' || n.back() == ' ')) n.pop_back();
        return n;
    }
    return {};
}

void setBrushTag(Brush& b, const std::string& name) {
    std::erase_if(b.attrs, [](const std::string& a) { return a.rfind(kAttr, 0) == 0; });
    if (!name.empty()) b.attrs.push_back(kAttr + name + ";");
}

std::string entityTag(const Entity& e) {
    const std::string* v = e.find(kKey);
    return v ? *v : std::string();
}

void clearEntityTag(Entity& e) {
    std::erase_if(e.kv, [](const KeyValue& k) { return k.key == kKey; });
}

void tagEntity(Entity& e, const std::string& name) {
    if (name.empty()) clearEntityTag(e);
    else e.set(kKey, name);
    for (Brush& b : e.brushes) setBrushTag(b, "");  // the entity's key covers all its brushes
}

bool isScriptClass(const std::string& cls) { return cls.rfind("script_", 0) == 0; }

// Fills empty targetname / script_noteworthy on the prefab's script entities.
int nameScriptParts(Document& doc, const std::string& name) {
    std::set<std::string> used;
    for (const Entity& e : doc.ents)
        if (entityTag(e) == name)
            if (const std::string* n = e.find("script_noteworthy")) used.insert(*n);
    int changed = 0, next = 1;
    for (size_t i = 1; i < doc.ents.size(); i++) {
        Entity& e = doc.ents[i];
        if (entityTag(e) != name || !isScriptClass(e.classname())) continue;
        bool c = false;
        if (!e.find("targetname") || e.find("targetname")->empty()) e.set("targetname", name), c = true;
        if (!e.find("script_noteworthy") || e.find("script_noteworthy")->empty()) {
            std::string part;
            do part = "part" + std::to_string(next++);
            while (used.count(part));
            used.insert(part);
            e.set("script_noteworthy", part);
            c = true;
        }
        changed += c;
    }
    return changed;
}

}  // namespace

void adoptBrushEntities(Document& doc) {
    for (size_t i = 1; i < doc.ents.size(); i++) {
        Entity& e = doc.ents[i];
        if (!entityTag(e).empty() || e.brushes.empty()) continue;
        std::string n;
        for (const Brush& b : e.brushes)
            if (n.empty()) n = brushTag(b);
        if (!n.empty()) tagEntity(e, n);
    }
}

std::string sanitize(const std::string& name) {
    std::string s;
    for (char c : name) {
        if (std::isalnum(static_cast<unsigned char>(c)) || c == '_') s += c;
        else if ((c == ' ' || c == '-' || c == '.') && !s.empty() && s.back() != '_') s += '_';
        if (s.size() >= 48) break;
    }
    while (!s.empty() && s.back() == '_') s.pop_back();
    return s;
}

std::string of(const Document& doc, const Sel& s) {
    if (s.ent < 0 || s.ent >= static_cast<int>(doc.ents.size())) return {};
    const Entity& e = doc.ents[s.ent];
    if (s.brush >= 0 && s.brush < static_cast<int>(e.brushes.size())) {
        std::string t = brushTag(e.brushes[s.brush]);
        if (!t.empty()) return t;
    }
    return s.ent != 0 ? entityTag(e) : std::string();
}

std::vector<Sel> members(const Document& doc, const std::string& name) {
    std::vector<Sel> out;
    if (name.empty()) return out;
    for (size_t e = 0; e < doc.ents.size(); e++) {
        const Entity& ent = doc.ents[e];
        const int ei = static_cast<int>(e);
        if (e != 0 && entityTag(ent) == name) {
            if (ent.brushes.empty()) out.push_back({ei, -1});
            for (size_t b = 0; b < ent.brushes.size(); b++) out.push_back({ei, static_cast<int>(b)});
            continue;
        }
        for (size_t b = 0; b < ent.brushes.size(); b++)
            if (brushTag(ent.brushes[b]) == name) out.push_back({ei, static_cast<int>(b)});
    }
    return out;
}

std::vector<std::string> names(const Document& doc) {
    std::set<std::string> s;
    for (size_t e = 0; e < doc.ents.size(); e++) {
        if (e != 0) {
            std::string t = entityTag(doc.ents[e]);
            if (!t.empty()) s.insert(t);
        }
        for (const Brush& b : doc.ents[e].brushes) {
            std::string t = brushTag(b);
            if (!t.empty()) s.insert(t);
        }
    }
    return {s.begin(), s.end()};
}

std::string uniqueName(const Document& doc, const std::string& base, const std::vector<std::string>& taken) {
    std::string b = sanitize(base);
    if (b.empty()) b = "prefab";
    const std::vector<std::string> used = names(doc);
    auto free = [&](const std::string& n) {
        return std::find(used.begin(), used.end(), n) == used.end() && std::find(taken.begin(), taken.end(), n) == taken.end();
    };
    if (free(b)) return b;
    for (int i = 2;; i++)
        if (std::string n = b + "_" + std::to_string(i); free(n)) return n;
}

void pick(Document& doc, const Sel& s, bool additive, bool parts) {
    doc.faceSel.clear();
    const std::string name = parts ? std::string() : of(doc, s);
    if (name.empty()) return doc.select(s, additive);
    const std::vector<Sel> m = members(doc, name);
    if (!additive) {
        doc.sel = m;
    } else if (std::all_of(m.begin(), m.end(), [&](const Sel& x) { return doc.isSelected(x); })) {
        std::erase_if(doc.sel, [&](const Sel& x) { return std::find(m.begin(), m.end(), x) != m.end(); });
    } else {
        for (const Sel& x : m)
            if (!doc.isSelected(x)) doc.sel.push_back(x);
    }
    doc.touchSelection();
}

void expandSelection(Document& doc) {
    std::set<std::string> seen;
    const std::vector<Sel> start = doc.sel;
    for (const Sel& s : start) {
        const std::string n = of(doc, s);
        if (n.empty() || !seen.insert(n).second) continue;
        for (const Sel& x : members(doc, n))
            if (!doc.isSelected(x)) doc.sel.push_back(x);
    }
    doc.touchSelection();
}

std::string group(Document& doc, const std::string& name) {
    if (doc.sel.empty()) return {};
    std::string n = sanitize(name);
    if (n.empty()) n = uniqueName(doc, "prefab");
    for (const Sel& s : doc.sel) {
        if (s.ent == 0) {
            if (s.brush >= 0) setBrushTag(doc.ents[0].brushes[s.brush], n);
        } else {
            tagEntity(doc.ents[s.ent], n);
        }
    }
    doc.sel = members(doc, n);
    doc.touch();
    return n;
}

void ungroup(Document& doc, const std::string& name) {
    if (name.empty()) return;
    for (size_t e = 0; e < doc.ents.size(); e++) {
        Entity& ent = doc.ents[e];
        if (e != 0 && entityTag(ent) == name) clearEntityTag(ent);
        for (Brush& b : ent.brushes)
            if (brushTag(b) == name) setBrushTag(b, "");
    }
    doc.touch();
}

bool rename(Document& doc, const std::string& from, const std::string& to) {
    const std::string n = sanitize(to);
    const std::vector<std::string> used = names(doc);
    if (n.empty() || n == from || std::find(used.begin(), used.end(), n) != used.end()) return false;
    for (size_t e = 0; e < doc.ents.size(); e++) {
        Entity& ent = doc.ents[e];
        if (e != 0 && entityTag(ent) == from) {
            ent.set(kKey, n);
            if (const std::string* t = ent.find("targetname"); t && *t == from) ent.set("targetname", n);
        }
        for (Brush& b : ent.brushes)
            if (brushTag(b) == from) setBrushTag(b, n);
    }
    doc.touch();
    return true;
}

std::vector<Part> parts(const Document& doc, const std::string& name) {
    std::vector<Part> out;
    if (name.empty()) return out;
    for (size_t e = 0; e < doc.ents.size(); e++) {
        const Entity& ent = doc.ents[e];
        if (e != 0 && entityTag(ent) == name) {
            Part p{{static_cast<int>(e), -1}, ent.classname(), ent.classname()};
            const std::string* detail = ent.find("script_noteworthy");
            if (!detail) detail = ent.find("targetname");
            if (!detail) detail = ent.find("model");
            if (detail) p.label += "  " + *detail;
            if (!ent.brushes.empty()) p.label += "  (" + std::to_string(ent.brushes.size()) + (ent.brushes.size() == 1 ? " brush)" : " brushes)");
            out.push_back(std::move(p));
            continue;
        }
        for (size_t b = 0; b < ent.brushes.size(); b++) {
            if (brushTag(ent.brushes[b]) != name) continue;
            const Brush& br = ent.brushes[b];
            out.push_back({{static_cast<int>(e), static_cast<int>(b)}, "brush",
                           "brush " + std::to_string(b) + (br.faces.empty() ? "" : "  " + br.faces[0].material)});
        }
    }
    return out;
}

std::vector<Sel> partSels(const Document& doc, const Part& p) {
    if (p.sel.brush >= 0 || p.sel.ent <= 0) return {p.sel};
    const Entity& e = doc.ents[p.sel.ent];
    if (e.brushes.empty()) return {p.sel};
    std::vector<Sel> out;
    for (size_t b = 0; b < e.brushes.size(); b++) out.push_back({p.sel.ent, static_cast<int>(b)});
    return out;
}

int makeScriptable(Document& doc, const std::string& name) {
    if (name.empty()) return 0;
    int changed = 0;
    for (size_t i = 1; i < doc.ents.size(); i++) {
        Entity& e = doc.ents[i];
        if (entityTag(e) == name && e.classname() == "misc_model") {
            e.set("classname", "script_model");
            changed++;
        }
    }
    // World brush parts: the selected ones, or all of them when none is selected.
    std::vector<int> brushes;
    bool anySelected = false;
    for (size_t b = 0; b < doc.ents[0].brushes.size(); b++) {
        if (brushTag(doc.ents[0].brushes[b]) != name) continue;
        const bool s = doc.isSelected({0, static_cast<int>(b)});
        if (s && !anySelected) brushes.clear(), anySelected = true;
        if (s || !anySelected) brushes.push_back(static_cast<int>(b));
    }
    std::sort(brushes.rbegin(), brushes.rend());
    std::vector<Entity> made;
    for (int b : brushes) {
        Entity e;
        e.set("classname", "script_brushmodel");
        e.brushes.push_back(std::move(doc.ents[0].brushes[b]));
        doc.ents[0].brushes.erase(doc.ents[0].brushes.begin() + b);
        tagEntity(e, name);
        made.push_back(std::move(e));
        changed++;
    }
    std::reverse(made.begin(), made.end());  // keeps the brushes' original order
    for (Entity& e : made) doc.ents.push_back(std::move(e));
    changed += nameScriptParts(doc, name);
    doc.sel = members(doc, name);
    doc.touch();
    return changed;
}

bool brushesToScriptModel(Document& doc) {
    std::string name;
    bool any = false;
    for (const Sel& s : doc.sel) {
        if (s.ent != 0 || s.brush < 0) continue;
        any = true;
        if (name.empty()) name = brushTag(doc.ents[0].brushes[s.brush]);
    }
    if (!any) return false;
    // Only the world brushes go into the new entity; other selected parts are left alone.
    std::erase_if(doc.sel, [](const Sel& s) { return s.ent != 0 || s.brush < 0; });
    doc.selectedToEntity("script_brushmodel");
    tagEntity(doc.ents.back(), name);
    if (!name.empty()) nameScriptParts(doc, name);
    doc.touch();
    return true;
}

std::vector<std::string> wholeInSelection(const Document& doc) {
    std::vector<std::string> out;
    for (const Sel& s : doc.sel) {
        const std::string n = of(doc, s);
        if (n.empty() || std::find(out.begin(), out.end(), n) != out.end()) continue;
        const std::vector<Sel> m = members(doc, n);
        if (std::all_of(m.begin(), m.end(), [&](const Sel& x) { return doc.isSelected(x); })) out.push_back(n);
    }
    return out;
}

void renameCopies(Document& doc, const std::vector<Sel>& copies, const std::vector<std::string>& whole) {
    if (whole.empty()) return;
    std::vector<std::pair<std::string, std::string>> map;  // old -> new
    std::vector<std::string> taken;
    for (const std::string& n : whole) {
        taken.push_back(uniqueName(doc, n, taken));
        map.emplace_back(n, taken.back());
    }
    auto lookup = [&](const std::string& n) -> const std::string* {
        for (const auto& [o, r] : map)
            if (o == n) return &r;
        return nullptr;
    };
    std::set<int> doneEnts;
    for (const Sel& c : copies) {
        if (c.ent == 0) {
            Brush& b = doc.ents[0].brushes[c.brush];
            if (const std::string* r = lookup(brushTag(b))) setBrushTag(b, *r);
            continue;
        }
        Entity& e = doc.ents[c.ent];
        const std::string old = entityTag(e);
        if (const std::string* r = lookup(old)) {
            if (!doneEnts.insert(c.ent).second) continue;
            e.set(kKey, *r);
            if (const std::string* t = e.find("targetname"); t && *t == old) e.set("targetname", *r);
        } else if (c.brush >= 0) {
            Brush& b = e.brushes[c.brush];
            if (const std::string* rb = lookup(brushTag(b))) setBrushTag(b, *rb);
        }
    }
}

std::string toMapText(const Document& doc, const std::string& name) {
    Document out;
    for (const Brush& b : doc.ents[0].brushes)
        if (brushTag(b) == name) out.ents[0].brushes.push_back(b);
    for (size_t e = 1; e < doc.ents.size(); e++) {
        const Entity& ent = doc.ents[e];
        if (entityTag(ent) == name) {
            out.ents.push_back(ent);
            continue;
        }
        Entity part;  // tagged brushes inside an untagged brush entity
        for (const Brush& b : ent.brushes)
            if (brushTag(b) == name) part.brushes.push_back(b);
        if (!part.brushes.empty()) {
            part.kv = ent.kv;
            out.ents.push_back(std::move(part));
        }
    }
    return writeMapText(out);
}

std::string insert(Document& doc, const std::string& mapText, const std::string& baseName, const Vec3& at, double grid,
                   std::string& error) {
    Document src;
    if (!parseMapText(mapText, src, error)) return {};
    AABB box;
    for (size_t e = 0; e < src.ents.size(); e++) {
        const Entity& ent = src.ents[e];
        if (e != 0 && ent.classname() == "worldspawn") continue;
        for (const Brush& b : ent.brushes) box.add(b.bounds);
        if (e != 0 && ent.brushes.empty()) box.add(pointEntityBounds(ent));
    }
    if (!box.valid()) {
        error = "the prefab file has no brushes or entities";
        return {};
    }
    const std::string n = uniqueName(doc, baseName);
    const std::vector<std::string> oldNames = names(src);
    auto snap = [&](double v) { return grid > 0 ? snapTo(v, grid) : v; };
    const Vec3 c = box.center();
    const Vec3 d{snap(at.x - c.x), snap(at.y - c.y), snap(at.z - box.mins.z)};
    for (Brush& b : src.ents[0].brushes) {
        b.translate(d);
        setBrushTag(b, n);
        doc.ents[0].brushes.push_back(std::move(b));
    }
    for (size_t e = 1; e < src.ents.size(); e++) {
        Entity& ent = src.ents[e];
        if (ent.classname() == "worldspawn") continue;
        for (Brush& b : ent.brushes) b.translate(d);
        Vec3 o;
        if (ent.brushes.empty() && ent.origin(o)) ent.setOrigin(o + d);
        if (const std::string* t = ent.find("targetname"); t && std::find(oldNames.begin(), oldNames.end(), *t) != oldNames.end())
            ent.set("targetname", n);
        tagEntity(ent, n);
        doc.ents.push_back(std::move(ent));
    }
    doc.sel = members(doc, n);
    doc.touch();
    return n;
}

}  // namespace prefab
