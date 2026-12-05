---
name: wet-ground
description: "Rain splashes/wetness on the ground + placeable \"puddle\" entities (2026-11-25): post pass psWet in DLL + editor, baked rain-shelter map; voltest wet/wetroof/puddle PASS, not tested in-game yet"
metadata:
  node_type: memory
  type: project
  originSessionId: cf56c4c9-7c49-4cff-abf8-49523fb2268d
  modified: 2026-11-25T23:27:25.750Z
---

User (2026-11-25): "make it so when it rains fx pops up on the ground, and puddles can be placed etc". Built as a
screen-space post pass (no FX assets), like the rest of [[ssao-colorgrade]]'s weather.

**Keys:** worldspawn volumetric_weather 1 (rain) turns on splashes + wetness; volumetric_weather_wetness (0.25),
_weather_splash (1), _weather_splash_distance (1500), volumetric_puddle_sky "r g b", volumetric_puddle_distance (1500).
`puddle` point entity (Effects menu; stripped from the zone like trigger_weather): radius, width, angles (yaw), height (8),
reflect, darken, edge, noise, ripple, color. Puddles draw in any weather; the 16 nearest the camera.

**Rain map:** lightbake buildRainMask: top-down highest cover per cell from drawn/caulk faces (sky brushes, tool and clip
excluded), grid = 5..95 percentile of drawn-face centres + spawns/path nodes ±2048 (highrise's skyline backdrop spans
~90000 units; full bounds gave 121-unit cells, now 24), cell >= 16, <= ~1020 a side; cached on sceneHash + spawn origins
(150 ms on highrise).
misc_models cover too (2026-11-25, user asked): light::ModelCover (model name -> model-space tris) passed to
readVolumetric/volumetricConfig/buildRainMask; editor = App::modelCover() over liveModels (zone_source + stock models
loaded from the running game; unloaded stock models don't cover), Mod Tools/iw4r_zone = zoneSourceModelCover(dir)
(zone_source models only). Near-vertical tris skipped; "raincover" "0" opts out; cache key includes misc_model placement
+ mesh pointer. .volumetric: wet, wetparm, puddlesky, puddle (15 floats), rainmask x0 y0 cell w h, rainrow j i0
<4-hex cells or r+count+code runs> (rainCode: 0 open, z+32768).

**Shader:** psWet (volumetric.hlsl c41-c111, s4 R32F rain map; DLL saveBindings now c0-111 = kSavedPsConsts) runs after
AO/contact, before fog. Planar SSR for puddles (16 steps + 4 refine), sky fallback = screen-edge sky toward the
reflection, ripples fade when under a pixel. Editor copy in renderer.cpp kPostShader (t6), only in the lit view.

**Next:** user's first in-game look; mapload.log "wet ground: ..." line.

**Weather shelter from cover (2026-11-26, user: "make it so script_models and static models hide you from weather"):**
the rain map now also takes script_models (coversRain: misc_model | script_model, "raincover" "0" opts out), is built for
snow too (weather != 0), and the screen-space rain/snow fade by gradevol::coverAbove (5x5 samples within 40 units of the
camera whose cover is above eye z - 8), eased over 0.5 s, multiplied with the trigger_weather factor (DLL weatherShelter
+ Renderer::weatherShelter). Brush roofs shelter too (same map). voltest mode wxroof PASS; tests.cpp checks script_model
cover, snow map, coverAbove under/open/above/edge.

**Water footsteps on wet ground (2026-11-27, user: "when a mat is wet, water is the footstep fx"):** compiler writes
maps/<map>_wet.gsc (zonebuild wetGroundScript) when the map has volumetric_weather 1 or puddles, injected first in
main(): level._iw4r_wet {rain, covertop = max rain-map cover top, puddles[] origin/radius/width/yaw/height}.
_iw4r_footfx footfx_is_wet: inside a puddle ellipse (|dz| <= height+16), or rain + bullettrace up from foot reaching
above covertop (fraction 1 or hit z > covertop: bullets hit sky brushes, CONTENTS_SKY 0x800 is in MASK_SHOT).
Player only: AI footsteps use the stock animscripts (surface -> level._effect). trigger_weather volumes ignored.
testWetGroundScript. Not yet run in-game. highrise covertop 5676.
