---
name: prefabs
description: "Editor prefabs (src/prefab.h): editor-only grouping tag on brushes/entities, whole-vs-part picking, scriptable parts for animation, save/insert prefab .map files"
metadata:
  node_type: memory
  type: project
  originSessionId: 80724081-0107-481e-9b1e-0e2c5ade6d9b
  modified: 2026-11-29T16:02:20.571Z
---

Prefabs added 2026-11-29 (src/prefab.h/.cpp, UI in app.cpp drawPrefabSection/drawPrefabMenu). Membership is a tag, not a container, so parts stay normal map objects:
- entities: key `"iw4r_prefab" "<name>"` (stripped by compilerOnlyKey in zonebuild.cpp)
- world brushes: attr line `iw4r_prefab <name>;` (clipmap.cpp's "detail" attr check now skips `iw4r_*` lines, so a prefab named detail_* doesn't change collision)

Click = whole prefab, Alt+click or the "Prefab parts" toggle = one part. Ctrl+G group, Ctrl+Shift+G ungroup. "Make parts scriptable" turns misc_model into script_model, world brushes into script_brushmodel, and sets targetname=<prefab> + script_noteworthy=partN, so a script can call `getentarray(<prefab>,"targetname")`. Cloning a whole prefab gives the copy a new name (targetnames follow). Cloning a fully selected brush entity now copies the entity. Prefab files go in maps/prefabs/*.map.

Status: unit test testPrefab passes and the Inspector panel was checked in a screenshot. Not yet tested in-game (script_brushmodel parts from a prefab moving at runtime).

**Why:** the user wanted to group brushes/script_models/misc_models but still edit each part on its own for animations.
**How to apply:** any new editor-only key must go through compilerOnlyKey. New brush-attr consumers in the compiler should ignore `iw4r_*` lines. See [[world-geometry]] for brush models *N.
