# iw4-modtools

A map editor, map compiler and asset pipeline for **Modern Warfare 2 (IW4) singleplayer**,
targeting the x64 game. You build a map in Radiant, and the tools compile it to a loadable
`.ff` and start the game on it. The tools are written in C++20 with Direct3D 11 and ImGui.

- **Mod Tools** (`iw4modtools.exe`) is the main program. It lists your maps, creates new
  ones, compiles them and runs them in the game. It also opens the Asset Manager and launches
  Radiant.
- **Radiant** (`bin/iw4radiant.exe`) is the map editor. It has brushes, entities, terrain,
  prefabs, lighting, an effects preview and post-effects, and it compiles and runs the map.
- **iw4-redux** (`iw4-redux.exe`) starts `iw4sp.exe` in-process with the map loader and an
  in-game console built in.
- **iw4r_zone** (`bin/tools/iw4r_zone.exe`) is the command-line fastfile tool: compile, verify,
  dump, export and import.

Features marked *(experimental)* compile and pass the offline loader simulation, but haven't
been confirmed in-game yet.

## Build

Requires Visual Studio 2026 with the C++ desktop workload, and CMake 3.24 or newer. ImGui and
miniz are included in `third_party/`.

```sh
cmake -S . -B build -G "Visual Studio 18 2026" -A x64
cmake --build build --config Release
```

## Release layout

`build/Release/` is the release folder as built:

```
iw4modtools.exe              the main program: maps, Asset Manager; launches Radiant
bin/iw4radiant.exe           the map editor
bin/tools/iw4r_mapload.dll   map loader / post-effects, injected into the game (fallback launch)
bin/tools/iw4r_zone.exe      command-line zone tool
bin/tools/iw4r_tests.exe, iw4r_structcheck.exe, iw4r_voltest.exe   tests
```

`iw4-redux.exe`, the game launcher, is built straight into the game folder when CMake finds the
game, and into `bin/tools/` otherwise. Compile & Run uses it when it's there, and otherwise
starts `iw4sp.exe` with the injected DLL.

The programs find each other through this layout, so ship the folder as a whole. Mod Tools and
Radiant look for a `maps` folder next to or above them.

## Map folder layout

```
maps/<map>/<map>.map          the map
maps/<map>/<map>.gsc          the map script (Map > Edit Map Script)
maps/<map>/zone_source/       the map's own assets (models, anims, weapons, fx, images, sounds,
                              menus, scripts, skies), compiled into its zone
maps/prefabs/<name>.map       saved prefabs
```

Compiling writes `<game>/redux/usermaps/<map>/<map>.ff` (plus a `.volumetric` file for the
post-effects). **Compile & Run** then starts the game, and `devmap <map>` in the console loads
the map.

## Run

```sh
build/Release/iw4modtools.exe                   # Mod Tools (opens maps in Radiant)
build/Release/bin/iw4radiant.exe                # empty map
build/Release/bin/iw4radiant.exe my_map.map     # open a map
build/Release/bin/iw4radiant.exe --demo         # generated sample room
build/Release/bin/iw4radiant.exe --game "D:/path/to/mw2"
```

The first launch scans the zones in the background, which takes about 3 minutes. Results are
cached in `%LOCALAPPDATA%\iw4-radiant\`, so later launches start immediately. Delete
`materials.cache` there to force a rescan. The game folder can be changed in
**File > Settings**.

### Radiant command line

| Option | Effect |
| --- | --- |
| `[map]` | Open a map |
| `--game <folder>` | Game install to read assets from |
| `--demo` | Start with a generated sample room |
| `--import <map.ff>` | Import a compiled map (File > Import > Map from .ff) |
| `--bake` | Bake lighting (F9) before showing |
| `--select-all` | Select everything after loading |
| `--select <ent> [brush]` | Select one entity, or one of its brushes |
| `--camera x y z yaw pitch` | Start the 3D camera there (degrees) |
| `--cull` | Back-face culling on in the 3D view |
| `--hide-tools` | Hide tool brushes (caulk, clip...) in the 3D view |
| `--focus <window>` | Bring a window or tab to the front (e.g. `Models`) |
| `--assets <name>` | Open the Asset Manager with that asset selected |
| `--screenshot <png>` | Render hidden, save the window to a PNG, and exit |
| `--frames <n>` | Frames to run before the screenshot (default 240) |
| `--ui-test <report>` | Run scripted input through the real UI and write pass/fail |

## Hotkeys

### Radiant: keyboard

| Key | Action |
| --- | --- |
| Ctrl+N, Ctrl+O | New map, open map |
| Ctrl+S, Ctrl+Shift+S | Save, save as |
| Ctrl+Z, Ctrl+Y | Undo, redo (64 steps) |
| Ctrl+A | Select all |
| Esc | Deselect (or cancel the current tool) |
| Del, Backspace | Delete the selection |
| Ctrl+D | Clone (offset by one grid step) |
| Ctrl+H | Hollow, with walls one grid unit thick |
| Ctrl+G | Group the selection as a prefab, or add it to the selected prefab |
| Ctrl+Shift+G | Ungroup the selected prefabs |
| G, R, S | Move, rotate, scale the selection (over the view under the cursor) |
| Shift+D | Duplicate and grab |
| P | Pen tool on/off |
| T | Terrain sculpting on/off |
| `[`, `]` | Halve, double the grid (1 to 512) |
| Home | Frame the whole map in every view |
| F4 | Asset Manager |
| F5 | Compile & Run |
| F6 | Back-face culling in the 3D view (as in game) |
| F7 | Compile |
| F9 | Bake lighting |

### Radiant: during a move, rotate or scale (G / R / S)

| Key | Action |
| --- | --- |
| X, Y, Z | Lock to that axis (press again to unlock) |
| Shift+X, Shift+Y, Shift+Z | Lock to the plane of the other two axes |
| G, R, S | Switch to move, rotate or scale, starting over from the original state |
| 0-9, `.`, `-` | Type an exact distance, angle or factor; Backspace edits it |
| Ctrl (hold) | Turn snapping off (grid, 15 degrees, grid sizes) |
| Left click, Enter, Space | Confirm |
| Right click, Esc | Cancel |

Rotating an entity sets `angles`. Scaling a model sets `modelscale`, and an axis scale uses
that axis' factor.

### Radiant: pen tool (P)

| Input | Action |
| --- | --- |
| Click in a grid view | Add an outline point (snapped) |
| Click the first point, or Enter | Finish: the outline is extruded through the work area's depth and split into convex brushes |
| Double-click the last point | Finish |
| Backspace | Remove the last point |
| Esc | Clear the outline; again to turn the pen off |

### Radiant: mouse

| Where | Input | Action |
| --- | --- | --- |
| Grid | Drag on empty space | Create a brush (current material) |
| Grid | Click | Select what's under the cursor (smallest first) |
| Grid | Shift+click | Add to or remove from the selection |
| Grid | Alt+click | Pick a single part of a prefab (whole prefab when Prefab parts mode is on) |
| Grid | Drag inside the selection | Move |
| Grid | Drag a selection edge or corner | Resize |
| Grid | Right-drag | Pan |
| Grid | Right-click | Add an entity here (lights, script, models, effects, AI, triggers, terrain), plus Selection actions |
| Grid | Wheel | Zoom at the cursor |
| Grid | Middle-click | Move the camera here |
| Camera | Hold right mouse + WASD, Q/E | Fly; Q/E go down/up, Shift is faster |
| Camera | Wheel | Dolly |
| Camera | Click, Shift+click, Alt+click | Select, add to the selection, pick one prefab part |
| Camera | Ctrl+Shift+click | Select a single face (again to deselect); a material then goes on the selected faces only |
| Camera | Drag a gizmo handle | Move, rotate or scale (toolbar: Off / Move / Rotate / Scale) |
| Camera | Shift-drag a move handle | Drag a copy |
| Camera / Top | Hold left mouse (terrain sculpting on) | Sculpt; Ctrl inverts raise/lower and makes Paint erase |
| Textures | Click | Set the current material and apply it to the selection (or to the selected faces) |
| Models | Click, or drag into a view | Place the model as a `script_model` |

### Mod Tools

| Key | Action |
| --- | --- |
| F5 | Compile & Run the selected map |
| F7 | Compile the selected map |
| Ctrl+S | Save in the Asset Manager's editors (weapons, text assets) |
| Enter, Esc | Create, cancel in the New Map dialog |

### In game (iw4-redux)

| Key | Action |
| --- | --- |
| `~` (the key left of 1) | Open or close the in-game console |

## Radiant features

### Geometry
- **Convex brushes**: create, move, resize, rotate, scale, clone, hollow. Sloped brushes load,
  render and save.
- **Shapes** (toolbar): Cylinder, Cone, Pyramid, Ramp, Sphere, Stairs, Arch, Pipe and Room. A
  shape fits the selected brushes (replacing them), or a 128-unit box where the camera looks.
  Sides, steps and thickness are set on the toolbar.
- **Pen tool**: draw any outline in a grid view, and it becomes convex brushes.
- **Patches** are drawn and compiled. Brush models (`*N`) and `misc_model` static models are
  compiled, including XModel collision.
- **Terrain** (the Terrain panel, T): a sculptable height field made of world brushes. Its tools
  are Raise, Lower, Smooth, Flatten, Noise, Melt and Paint. It can also generate terrain
  (mountains, octaves, seed) and paint by slope.
- **Per-brush options** (Inspector): Two-sided, surface type (footsteps, impacts), collision
  contents override, and breakable glass *(experimental)*.
- **Tool materials** compile with the game's own contents: caulk, clip, hint, portal, ladder,
  mantle (`mantle_on` / `mantle_over`), sky and trigger, plus `debris_trigger` for zombies
  debris.

### Prefabs
- **Group** brushes, script_brushmodels, script_models and misc_models into a named prefab
  (Ctrl+G, Edit > Prefab, or the Inspector).
- **Selecting:** a click selects the whole prefab, so moving, rotating, scaling, cloning and
  deleting act on all of it. **Alt+click**, or the **Prefab parts** toolbar toggle, picks one
  part so it can be moved or keyed on its own.
- **Inspector prefab section**: rename the prefab, list its parts (click one to select it),
  select the whole prefab, merge or ungroup.
- **Animation:**
  - **Make parts scriptable** turns misc_models into script_models, and world brushes into
    script_brushmodels. With parts selected, only those brushes are converted.
  - **Merge to brushmodel** makes several selected brushes into one moving piece.
  - Script parts get `targetname = <prefab>` and a `script_noteworthy` part name. A script
    then finds them with `getentarray("<prefab>", "targetname")`.
- **Cloning:**
  - A clone of a whole prefab becomes a new prefab (`door` → `door_2`), and its targetnames
    follow the new name.
  - A clone of a single part stays in its prefab.
- **Files:** **Save prefab** writes `maps/prefabs/<name>.map`. **Insert** places a saved prefab
  where the camera looks, under a unique name.
- **Compiling:** prefab tags are editor-only and never reach the game.

### Entities and models
- **Entities**: point and brush entities with a key/value inspector. Add them from the grid's
  right-click menu. Edit > Brushes to Entity makes `trigger_multiple`, `trigger_grade`,
  `trigger_weather` or `script_brushmodel`.
- **Model preview**: zone_source models are shown in the views, and stock models are read from
  the running game (File > Import).
- **Model Inspector**: shows the model's source, bones, mesh, materials and placement.
- **Scaled models keep their scale in game.** misc_models compile as scaled static models. IW4
  entities can't be scaled, so the compiler gives each scaled `script_model` its own scaled
  copy of the model, `<model>__s<scale>`. The geometry comes from zone_source, or for a stock
  model from the game's zones.
- **AI** *(singleplayer)*: `node_pathnode` compiles to path data, and `actor_zombie` spawners
  are supported. The zm_test sample works in game.
- **Zombies debris** *(experimental)*: texture a brush with `debris_trigger` to make a solid,
  invisible wall the player buys to clear. The junk is the brushes and models inside the wall,
  or the wall's prefab parts. Set the cost in the Inspector (default 1000). To show a material
  on one side, Ctrl+Shift+click that face and pick the material: it draws, and lifts away with
  the junk.
  - Hold USE next to the wall with enough zombies points: the junk lifts away and zombie paths
    through it open.
  - The compiler generates the script (`maps/<map>_debris.gsc`). When a wall is cleared, it
    sends `level notify("zm_debris_cleared", name)`.
- **Effects**: `fx_origin` entities, with a live effects preview (View > Effects Preview).
  `.efx` effects in zone_source compile to FxEffectDefs *(experimental)*.

### Lighting and post-effects
- **Light baking** (F9, on the GPU with a CPU fallback): directional lightmaps, sun, primary
  spot lights, light grid and probes. It drives both the 3D preview and the compile. Add lights
  at the camera, including flickering ones, from the Map menu.
- **Sky**: the stock sky, a custom panorama (`zone_source/skies/<sky>.png`), or a generated
  night sky.
- **Post-effects**, drawn in game by the loader DLL and previewed in the editor
  *(experimental)*:
  - volumetric light shafts and height fog
  - SSAO, contact shadows, colour grading (`trigger_grade` volumes), depth of field, lens flare
    and glare
  - weather: rain and snow, with `trigger_weather` volumes for shelter
  - wet ground with rain splashes, and `puddle` entities with reflections
  - passing clouds, fog drift and lightning
  - Settings are `volumetric*` worldspawn keys, which the compiler strips from the zone.
  - Light shafts and fog pass through caulk, clip and every other invisible tool brush, as in
    the game. To make player clip block the sun's shafts, set `volumetric_clip_blocks 1` on
    worldspawn.

### Assets
- **Asset Manager** (F4, also in Mod Tools): the map's zone_source weapons, models, anims,
  images, effects, sounds and menus. It shows details, what uses what, and problems. It can
  edit weapons, and import, rename or delete assets.
- **Game export**: export any single asset from any SP or MP `.ff` into zone_source. Supported
  types are weapon, model, anim, image, sound, effect, tracer, menu and rawfile. Assets can be
  browsed by type, or found by name across all zones.
- **Custom content**: weapons (`zone_source/weapons`), rigid and skinned models, xanims,
  sounds, `.menu` files *(experimental)*, and scripts.
- **Looping anims**: an xanim repeats when its file starts with a `// looping` comment, or its
  name ends in `_loop` or `_idle`. A `// not looping` comment forces a one-shot. Game export
  writes `// looping` for stock anims that loop, such as roof vents, fans and tarps in the
  wind.
- **Tools menu**: Convert TGA to PNG, Fix Skeletons for IW4 (BO1 / CoD4 rigs), and Dump Fast
  File.

### Import
- **File > Import > Map from .ff**: imports any SP or MP map, including the signed retail `mp_*`
  zones. It rebuilds the brushes, trigger and brush models, contents, glass and patches, and
  adds reference geometry.
- **Models from Running Game**: reads the running `iw4sp.exe` or `iw4mp.exe` to bring in the
  loaded map's models and materials, either as reference geometry or as entities.

## iw4r_zone (command line)

```sh
iw4r_zone info <in.ff>                          # header, prefix bytes, string/asset counts
iw4r_zone rebuild <in.ff> <out.ff>              # read then re-write, verifying the round trip
iw4r_zone [--sp|--mp] [--cpubake] compile <map.map> <out.ff>   # compile a map + loader check
iw4r_zone verify <in.ff>                        # load a zone through the offline loader port
iw4r_zone dump <in.ff> [out-dir]                # inflated zone + report + rawfiles/entities
iw4r_zone list <in.ff> [type]                   # inline assets by type
iw4r_zone export <in.ff> <type> <name> [zone_source]   # one asset -> zone_source
iw4r_zone catalog [search]                      # every game zone's assets (cached)
iw4r_zone import <map.ff> [out.map]             # compiled map -> .map
iw4r_zone stockcontents <map.ff> <map.map>      # copy stock brush contents + glass onto an older import
iw4r_zone menudump <in.ff> [out-dir]            # menus -> .menu source
iw4r_zone menutest <in.ff...>                   # stock menus: decompile, compile, load, compare
iw4r_zone accuexport <in.ff> <zone_source>      # weapon AI accuracy graphs
iw4r_zone livedump [out.map] | liveprobe | livemodels <name...>   # read the running game
iw4r_zone neutrallut <out.png> [size]           # identity colour-grade LUT strip
```

`IW4R_GAME` sets the game folder (default: the Steam install). `rebuild` never touches its
input or any game file.

## Tests

```sh
build/Release/bin/tools/iw4r_tests.exe        # core logic, plus real game files if installed
build/Release/bin/tools/iw4r_structcheck.exe  # x64 asset layout guard (fails to build if a struct drifts)
build/Release/bin/tools/iw4r_voltest.exe      # post-effect DLL checks
build/Release/bin/iw4radiant.exe --ui-test r.txt  # scripted mouse and keyboard through the real UI
```

## Known limitations

- Singleplayer only: maps compile for `iw4sp`.
- No vertex editing or clipper yet.
- Skinned models scaled with `modelscale` scale their mesh, but animations that move their bones
  don't scale with them.
- Stock models used as static models are referenced by name. They only show when another loaded
  zone has them, and get no collision.

## Format notes

- `iw4mp.exe` / `iw4sp.exe` are x64. Fastfiles report version 276, but use **64-bit pointers on
  disk** (`0xFFFFFFFFFFFFFFFF` = follow; otherwise an offset-encoded back-reference, top
  nibble = block).
- The x64 asset struct layouts are in **`src/game/iw4_structs.h`**, guarded at build time by
  `iw4r_structcheck` and validated against real zone bytes. Asset types use the PC/x64
  numbering (`CLIPMAP_MP`=0xF, `GFXWORLD`=0x15).
- **Signed (`IWffs100`) container:** after the file header comes a fixed `DB_AuthHeader` (RSA
  signature + 244 master-block hashes) and a `DB_MasterBlock` (256 SHA-256 chunk hashes), then
  the compressed data at `0x4015`. The zlib stream is interrupted every `0x200000` bytes by a
  fresh `0x2000`-byte master block. `fastfile.cpp` strips the master blocks to recover the
  stream.
- The game accepts unsigned `IWffu100` zones, which is what the compiler writes.
