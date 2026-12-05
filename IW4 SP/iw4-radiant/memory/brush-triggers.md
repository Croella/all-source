---
name: brush-triggers
description: "Brush triggers (trigger_multiple etc.) compile to MapEnts.trigger '?N' models (stock format RE'd from boneyard/favela); other brush entities are brush models '*N' (see world-geometry)"
metadata:
  node_type: memory
  type: project
  originSessionId: c635133b-e9c7-4023-9bad-d8499390d538
  modified: 2026-11-15T23:18:27.866Z
---

Added 2026-11-15 (user: "make it target brush entities").

**Stock ground truth** (dumped from mp_boneyard, boneyard, favela): brush triggers are NOT "*N"
cmodels. Their entity has "model" "?N" = MapEnts.trigger.models[N], numbered in entity order.
TriggerModel{contents, hullCount, firstHull}; one TriggerHull per brush (AABB relative to the
entity origin, contents, slabs); TriggerSlab = one per non-axial face direction (parallel faces
share one), dir + mid/half of the brush's extent along it, relative to the origin. Contents vary in
stock (0x28000001 / 0x28000000 / 0x28004000, even within trigger_multiple); we use 0x28000001.
info_volume and stage also use "?N". script_brushmodel uses "*N" cmodels (leaf -> leafBrushNode
listing its brushes, bounds local): compiled since 2026-11-16, see [[world-geometry]].

**Code:** clip::buildTriggers/addTriggerModel/isBrushTriggerClass (src/zone/clipmap.*), arrays in
ClipMapData.trigger*, written by writeMapEnts (zonebuild.cpp, Load_MapTriggers order after the
entity string). Origin = rounded brush centre unless the entity has one. testBrushTriggers.
NOT yet verified in-game (loader sim only).

Related: [[effects]], [[zone-linker]], [[x64-struct-layouts]].

**2026-11-25 SP crash on imported MP map (mp_highrise):** the importer kept the zone's "model" "?N" /
"*N" keys on brushless entities (all clipMap brushes went to worldspawn), so the compiled zone had 0
trigger models while entities still said "?3" -> SP crashed at iw4sp+0x1f032a (trigger-model lookup
falls through to the null addon MapEnts). Fix: mapimport fillDocument rebuilds "?N" trigger brushes
from MapEnts.trigger hulls/slabs (material "trigger") and moves "*N" cmodel brushes (leaf-brush tree,
origin-relative) onto their entity; leftovers are stripped. clip::buildTriggers also drops "*N"/"?N"
on brushless entities with a warning. Not yet re-tested in-game.
**2026-11-25 SP load HANG on big maps (mp_highrise import) fixed:** our leaf-brush kd-tree wrote interior
nodes as leafBrushCount -1 with child 0 at node+1. The game's CM walk (iw4sp+0x1f5a20, recursive) treats
count < 0 as "node+1 is an extra subtree, walk it first", so child 0 was walked twice per level (2^depth;
main thread found 35 deep in a live dump). Interior = 0 now (clip::buildLeafBrushTree). Stock check
(IW4R_DUMP_SMODELS=1 iw4r_zone import, prints leafbrushNodes stats): mp_highrise 3117 count<0 / 1732 ==0,
boneyard 4565 / 2241, never child0 == node+1. After the fix highrise reached in-game rendering.
Hang debugging: python ctypes MiniDumpWriteDump on the live pid (scratchpad mkdump.py) + thread stack scan.
Force-killing the game makes the next start show a "Run In Safe Mode?" dialog (WM_COMMAND IDNO dismisses it).
**2026-11-25 "nothing solid" on highrise (first map big enough for interior nodes) fixed:** child order was
reversed. Game: child 0 = ABOVE dist (position test iw4sp+0x1f5a20: box min > dist -> child 0 only; trace
iw4sp+0x1f6b30 same with threshold extent - range); stock leaves confirm (child0 leaves all above dist).
buildLeafBrushTree now c0 = right (max >= dist), c1 = left, range 0. testBigClipMap descends in game order.
**2026-11-27 "map lags when I touch the ground" (highrise) fixed:** buildLeafBrushTree made leaves of up to 1024
brushes (~26 leaves for 26k brushes) -> every player-movement trace tested ~1000+ brushes. Stock mp_highrise: 24726
leaves / 29575 nodes (1-2 brushes each). Now leaf target 8, best of 3 axes per split, stop when a split keeps >90%
(straddler blow-up), retry with bigger leaves if a u16 childOffset overflows. Compiled highrise: 21766 leaves.
testLargeClipMapTree checks max 32/leaf. Not yet re-tested in-game.
