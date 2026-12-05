#pragma once
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include "zone/iw4.h"
#include "zone/zonewriter.h"

// IW4 menus (.menu source <-> menuDef_t), for zone_source/ui/**.menu.
//
// The SP exe has no menu parser (only the runtime), so the source syntax is the classic
// CoD/IW menu language (menuDef { itemDef { ... } }, #include / #define, scripts with
// if/else/setLocalVar*, expressions) and the compiled form is what stock zones hold. The
// encoding rules were read off ui.ff / common.ff (2026-11-23):
//   - scripts are stored token by token, each followed by a space: single characters bare,
//     everything else quoted, "" too ("play" "mouse_click" ; ), split into handlers at if /
//     else / setLocalVar*;
//   - expressions are infix token lists (operator ids from this build's operator table, see
//     opName), '(' kept and the closing ')' of the enclosing "( ... )" dropped; a function op
//     includes its '('; dvarint/bool/float/string("name") become the static ops with an index
//     into the menu's ExpressionSupportingData.staticDvarList;
//   - items: rect is stored in rectClient; rect = rectClient + the menu's x/y (+ borderSize when the
//     menu has a border), with the menu's
//     alignment when the item has none of its own;
//   - unary minus stays an operator ("( - 854 )" is '(' '-' 854), never folded into the literal.
// Menus live in game structs in memory this module owns; write() emits them exactly as
// Load_menuDef_t (zonesim menuAt) reads them back.
namespace menus {

struct File {
    std::vector<iw4::menuDef_t*> menus;
    std::shared_ptr<void> memory;  // owns every struct and string the menus point at
    std::vector<std::string> errors, warnings;
    std::vector<std::string> materials;  // backgrounds / icons used (names, sorted, unique)
};

// Reads a file for #include "name": returns false when it doesn't exist. Tried with the name as
// written; the built-in "ui/menudef.h" (item types, alignments, fonts, ...) is used when the
// callback can't find it.
using IncludeFn = std::function<bool(const std::string& name, const std::string& fromFile, std::string& text, std::string& resolvedPath)>;

// Parses .menu source. Returns false (and errors) on a syntax error; out.menus holds what parsed.
bool parse(const std::string& text, const std::string& path, File& out, const IncludeFn& include = nullptr);
bool parseFile(const std::string& path, File& out, const std::vector<std::string>& includeDirs);

// .menu source for menus (stock ones out of a loaded zone, or parsed ones).
std::string decompile(const std::vector<const iw4::menuDef_t*>& menus);

// Emits one menu as Load_menuDef_t walks it: the 488-byte struct first (the caller is in TEMP,
// aligned, inside Load_menuDef_ptr), then its data under push(VIRTUAL). materialRef writes a
// by-name Material reference (the pointer field holds -2).
using MaterialRefFn = std::function<void(zone::ZoneWriter&, const std::string& name)>;
void write(zone::ZoneWriter& w, const iw4::menuDef_t& m, const MaterialRefFn& materialRef);

// Differences between two menus as the game would run them ("" = same). Ignores runtime fields,
// how expressions share sub-statements, and how a script is split into handlers.
std::string compare(const iw4::menuDef_t& a, const iw4::menuDef_t& b);

// Expression operator names of this build (iw4sp, table at RVA 0x3c4a60, 196 entries).
int opCount();
const char* opName(int op);

// The built-in ui/menudef.h.
const char* builtinMenuDef();

// A new script menu (popup with a title, two buttons, scriptMenuResponse) for the Asset Manager.
std::string templateMenu(const std::string& name);

}  // namespace menus
