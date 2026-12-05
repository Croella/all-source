#pragma once
#include <string>
#include <vector>
#include "document.h"

// Prefabs: a named group of world brushes, brush entities (script_brushmodel, ...) and point
// entities (script_model, misc_model, ...). Membership is an editor-only tag, so every part stays
// an ordinary map object that compiles as before:
//   entities      "iw4r_prefab" "<name>"   (the whole entity, all its brushes)
//   world brushes iw4r_prefab <name>;      (brush attribute line)
// Clicking any part selects the whole prefab; Alt+click (or the parts toggle) picks one part so it
// can be moved, keyed and animated on its own. For script animation, parts are made into script
// entities named targetname = <prefab>, script_noteworthy = <part>:
//   parts = getentarray("<prefab>", "targetname");  // then pick by part.script_noteworthy
// A prefab saves to / inserts from a .map file holding only its parts.
namespace prefab {

inline constexpr const char* kKey = "iw4r_prefab";

// Letters, digits and underscores only (it ends up in a brush attribute line and in scripts).
std::string sanitize(const std::string& name);
// The prefab a selectable belongs to, "" if none.
std::string of(const Document& doc, const Sel& s);
// Every selectable of a prefab: whole entities (all brushes, or {ent, -1}) and tagged world brushes.
std::vector<Sel> members(const Document& doc, const std::string& name);
std::vector<std::string> names(const Document& doc);  // sorted
// base, base_2, base_3... whichever isn't used yet (also avoiding `taken`).
std::string uniqueName(const Document& doc, const std::string& base, const std::vector<std::string>& taken = {});

// Click selection: whole prefab unless `parts` (then just s). additive toggles like Document::select.
void pick(Document& doc, const Sel& s, bool additive, bool parts);
// Expands the selection to whole prefabs (after a box select, select all, ...).
void expandSelection(Document& doc);

// Tags the selection as prefab `name` (sanitized; "" picks prefab, prefab_2, ...); selected parts
// of other prefabs move over. Brushes of a brush entity bring the whole entity. Returns the name,
// "" if nothing was selected. The selection becomes the whole prefab.
std::string group(Document& doc, const std::string& name);
void ungroup(Document& doc, const std::string& name);
// Also renames targetname values equal to the old name (the scriptable parts' shared name).
bool rename(Document& doc, const std::string& from, const std::string& to);

// The parts of a prefab: one per member entity, one per tagged world brush.
struct Part {
    Sel sel;           // the entity ({ent, -1} for brush entities too) or the world brush
    std::string kind;  // classname, or "brush"
    std::string label;
};
std::vector<Part> parts(const Document& doc, const std::string& name);
std::vector<Sel> partSels(const Document& doc, const Part& p);

// Makes the prefab's parts addressable from script: misc_models become script_models, each
// selected world brush part (or each world brush, if none is selected) becomes its own
// script_brushmodel, and every script entity gets targetname = <prefab> and a script_noteworthy
// part name when those are empty. Returns how many entities changed.
int makeScriptable(Document& doc, const std::string& name);
// Selected world brushes of one prefab -> one script_brushmodel (an animated piece made of
// several brushes), keeping the prefab. Returns false if no world brush was selected.
bool brushesToScriptModel(Document& doc);

// A brush entity made from tagged world brushes (Edit > Brushes to Entity) joins their prefab.
void adoptBrushEntities(Document& doc);

// Cloning (Document::cloneSelected): prefabs selected as a whole, taken before the copies are made;
// their copies become new prefabs (targetname values that named the old one follow). Copies of
// single parts stay in their prefab.
std::vector<std::string> wholeInSelection(const Document& doc);
void renameCopies(Document& doc, const std::vector<Sel>& copies, const std::vector<std::string>& whole);

// Prefab files: a .map holding only the prefab's parts (world brushes under worldspawn).
std::string toMapText(const Document& doc, const std::string& name);
// Adds a prefab file's contents as a new prefab named after `baseName`, its bounds' bottom
// centre at `at` (the offset snapped to `grid`). Selects it and returns the prefab name; "" + error on failure.
std::string insert(Document& doc, const std::string& mapText, const std::string& baseName, const Vec3& at, double grid,
                   std::string& error);

}  // namespace prefab
