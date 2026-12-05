---
name: game-export
description: Export stock assets (weapons, models, anims, images, sounds, fx, tracers, menus, rawfiles) one at a time from any SP/MP .ff into zone_source; all-zones name catalog; weapon packs removed
metadata:
  type: project
---

2026-11-22, user: "don't bake the maps with a weapon pack, compile the maps to use the weapons directly from the map
(export assets and put them into our zone_source folder)". User chose OFFLINE export from zone files (not the
running game) and FULL export (sounds + effects too).

**Weapon packs are gone** (worldspawn weaponpack, Map > Weapon Pack, deployWeaponPack, addonLevel, so_w_*.ff).

**zonesim (src/zone/zonesim.cpp) now loads 94/101 stock zones whole** (all SO packs, SP levels, common.ff, MP
maps). Added from iw4mp_2013 loaders (headless IDA, tools/ida/decpush.py on a COPY of the .i64): physCollmap 1
(0x11e370), sound 11 (0x126550/0x126630), sndcurve 12, loaded_sound 13 (0x11c870, data in TEMP), menufile 25 /
menu 26 (0x125940; itemDef 0x125070, statements 0x11ee70, handler sets 0x11dce0), tracer 40, lightdef 22,
impactfx 31, vehicle 41, FxWorld glass (0x119740), G_GlassData (0x11a030), clipMap dynEntDefList (0x118b70);
weapon: knots, tracer, physCollmap, shared back-refs (weapDef, bounce sounds, model arrays, sound slots).
Still failing: cliffhanger (vehicleTrack), fonts 24, snddriverglobals 29 (SP-only, no SP IDA db), 39, playlists.

**Exporter: src/zone/zoneexport.{h,cpp}** (zexport::open/exportWeapon/GameImages/loadMaterialCache/relatedZones).
Search order: weapon's zone, then o.more (base level: so_x_favela -> favela.ff), skip what o.alwaysLoaded
(common.ff) has (game resolves by name). SP weapons have no handModel: uses the zone's viewhands* for anim
skeletons (and exports it). Anim decode from evaluator 0x2b4d30 (<256 frames; >=256 uses u16 indices at +112,
0x2b5f30). Textures: zone images or IWD (GameImages), material->image via materials.cache. CLI:
`iw4r_zone exportweapon <zone.ff> [weapon|type:N|hex:T:B] [zone_source]`. UI: Asset Manager "Export from game..."
(AssetPanel::drawGameExport, host gameDir()). Test: testGameExport (m240 -> compile -> loader ok).

**Sounds: zone_source/sounds/<alias>.sound + .wav** (zone/soundalias.{h,cpp}; zsrc::kSounds); compiled by
loadZoneSourceSounds before weapons; curves by name; loaded sounds shared via insert slot.

**FX export done** (zexport::effectFile: FxElemDef -> iwfx 2, graphs one key per sample, deps followed, sprite
materials only in these zones -> images/<mat>.png + fx/materials/<mat>.txt). Test checks recompiled element counts
== stock. exportModel (model:<name> on the CLI, "also a model" field in the UI) for character bodies.
geotest + zm_test now carry m240 + body_complete_sp_juggernaut in zone_source (zombie AI); no packs.
Sleeve bones (j_sleeveanim_*) of other hand rigs export as roots (harmless).
Related: [[weapons]], [[zone-source]], [[effects]], [[reference-iw4-symbols]].

Player view arms: geotest/zm_test set viewhands_tf141 (2026-11-22, user choice) so stock MW2 weapon anims fit;
the BO1 rig viewmodel_usa_cuban_casual_arms mismatched them. Exported xanims carry "// skeleton: <hands> <gun>"
and the compiler builds against those rigs first. The BO1 AK-74u's anims don't fit tf141.
Exported xmodel materials are named like stock exports ("mtl_weapon_m240", no "mc/"); planModelMaterials then finds
the stock def mc/<name> in the matdefs library (full colour+normal+spec+detail, images streamed from IWDs). Older
exports wrote "mc_mtl_..." (flattened "/") - also accepted. The template fallback (colour map only) looked flat/grey.

**Any asset, any zone (2026-11-24, user: export individual assets from fast files, not just SP; by name; sort by type).**
zexport::exportAsset(zone, type, name) dispatches weapon/xmodel/xanimparts/image/sound/fx/tracer/menufile/rawfile
(rawfile -> scripts/<path>; anim skeleton = greedy best-cover models of the SAME zone, since bone names are that zone's
script strings). listAssets, typeName/canExport/exportTarget, zoneKind (SP/MP/Shared). relatedZones for MP zones:
baseLevel = common_mp.ff (searched), common = SP common.ff (maps are SP, so that's what stays a name).
Catalog of every zone: zexport::buildCatalog -> %LOCALAPPDATA%/iw4-radiant/zone_catalog.txt (per-zone, keyed by file size);
first build ~70 s for 99 zones / ~380k assets; 7 zones don't load offline (cliffhanger, code_post_gfx*, localized_*_mp
fonts, mp_playlists_dlc2, patch_mp). UI: Asset Manager > Export from game: tabs 'Browse a zone' (sections per type) and
'Find by name (every zone)' (sortable table). Mod Tools flags --export-game <zone.ff>, --export-find <name>.
CLI: iw4r_zone list <ff> [type] | export <ff> <type> <name> [zone_source] | catalog [search]. Test: testExportAnyAsset.
MP loaded sounds often have no wave data in the zone (warning, .sound still written).

**Broken view arms (fixed 2026-11-24):** weapon export with no hand model fell back to models named viewhands* only; so_ghillies hands are viewmodel_base_viewhands, so wa2000 anims got skeleton = gun only -> arm parts written parent-relative ("exported as roots") -> compiler treats them as model space -> mangled arms with ANY handModel. Fallback now = any inline model with j_shoulder_le + tag_torso (viewhands_player* first); a by-name handModel uses the zone's own copy. Check: line 2 of an .xanim_export ("// skeleton: ...") must name a hands rig. Test in testExportAnyAsset. iw4r_tests must run from the repo root (relative maps/ paths).
**Doubled arm offsets (fixed 2026-11-27, user: "skeleton is broken for the guns on highrise"):** weapon export picks
viewhands_player_* first; oilrig's viewhands_player_sas_woodland stores REAL bone trans (MP/base rigs store 0), and
animToExport added model trans -> every arm bone = bind pose + pose (hands/gun pulled apart). animToExport now zeroes
trans of any skeleton with tag_view + tag_torso (same as the compiler's hand-rig rule). highrise's 54 viewmodel_*
anims re-exported from oilrig (old copies in that session's scratchpad); poses match stock to 0.01.
