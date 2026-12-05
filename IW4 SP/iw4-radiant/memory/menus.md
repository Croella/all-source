---
name: menus
description: ".menu support (2026-11-23): zone_source/ui/**.menu -> MenuList assets; src/zone/menus.{h,cpp} parser/decompiler/zone writer; SP encoding rules RE'd from stock zones; round-trips all ~1050 stock menus"
metadata:
  node_type: memory
  type: project
  originSessionId: 305a326b-0398-4961-a324-4854eb5ef2fc
  modified: 2026-11-24T02:13:12.565Z
---

User asked (2026-11-23) "add .menu support in mod tools". Built:
- src/zone/menus.{h,cpp}: preprocessor (#include, #define with args, #if/#ifdef, built-in ui/menudef.h), parser -> game
  structs (iw4::menuDef_t in an arena), decompile, compare (decompile-text diff, verbose adds item screen rects),
  write() mirrors zonesim menuAt. zonebuild: buildMenuList / loadZoneSourceMenus, zsrc::kMenus = "ui".
- zone_source/ui/<path>.menu -> MenuList "ui/<path>" (lowercase). SP script menus: ui/scriptmenus/<name>.menu;
  script does precachemenu("name"), player openpopupmenu("menuDefName"), waittill("menuresponse", menu, resp)
  (stock common_scripts\_elevator.gsc). iw4sp has NO menu parser (only runtime) -> syntax is ours/classic.
- CLI: iw4r_zone menudump <ff> [dir], menutest <ff...>. Test: iw4r_tests menus (testMenus).
- Asset Manager: Kind::Menu ("Menus", asset name = path under ui/), MenuInfo analysis, preview canvas (640x480,
  aligned rects/text, no materials), New menu... (template popup Yes/No), Export from game lists MenuLists.

**Encoding rules (read off ui.ff/common.ff, all verified by exact round trip):**
- expression operator ids: iw4sp table at RVA 0x3c4a60, 196 names (differs from IW4x MP enum!); ops >= 23 are
  functions whose entry includes '('. dvarint/bool/float/string("lit") -> static ops 23..26 + int index into the
  menu's ExpressionSupportingData.staticDvarList (StaticDvar.dvar = 0 on disk); statement.supportingData set only
  when it uses static ops. Stock fn operands (type 3, shared sub-statements) are flattened by our writer.
- "( ... )" expressions: '(' kept, matching final ')' dropped; non-paren expressions stored as written.
  Unary minus is op '-' (never folded into the literal).
- scripts: each token + space; single chars bare, everything else quoted (incl. ""), split into handlers at
  if/else/setLocalVar*. Adjacent unconditional handlers = one script (compare merges them).
- item rect: stored rectClient = source rect; rect = rectClient + menu x/y (+ borderSize if menu.border), menu's
  alignment if the item's is 0,0. dynamicFlags 4 = visible, 0x10000 = forecolor set. staticFlags 0x100000
  decoration, 0x800000 autowrapped, 0x1000000 popup, 0x2000000 outOfBoundsClick, 0x4000000 legacySplitScreenScale...
- `type N` allocates typeData (editField zeros); `dvar` sets editField min/max/def to -1; ownerdraw sets type 8
  keeping dataType. Menu defaults fadeCycle 1, fadeClamp 1, fadeAmount 0.1, cursorItem -1; item textscale 0.55.
- menuDef handler slots: +224 onOpen, +232 onRequestClose, +240 onClose, +248 onESC (loader order 224,240,232,248).

**Custom images (2026-11-23):** background/selectIcon <name> with zone_source/images/**/<name>.png|.tga (stem match,
any case) -> an embedded 2D material named <name> (zonebuild planUiMaterial/writeUiMaterial, written before the menu
lists; menus reference it by name). Layout = stock ui.ff mw2_main_background byte-for-byte (test): techset ",2d",
colorMap sampler 0xe2 semantic 0, sortKey 0x2f, sbe[4]=0, sb 0x18129165/0xe00e0002, stateFlags 3, cameraRegion 4;
image "iw4r_ui_<name>" A8R8G8B8 1 level category 2 (NPOT ok, stock UI images are 1280x720). Other names stay stock.
Asset Manager: MenuInfo::customImages, images used by menus, preview draws them.

Not done: .txt menu lists, in-game test. Related: [[asset-manager]], [[zone-source]], [[sp-launcher]].
