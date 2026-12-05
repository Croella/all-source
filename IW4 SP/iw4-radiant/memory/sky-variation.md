---
name: sky-variation
description: "Randomised animated sky/fog lighting (2026-11-26): volumetric_vary* clouds + fog drift, volumetric_lightning*; shared src/light/skyvary.h; DLL psSky pass + editor preview; voltest vary PASS, awaiting in-game test"
metadata:
  type: project
---
User asked "add randomized lighting to the sky and volumetric fog" (2026-11-26) and picked ANIMATED variation
(not per-load random presets). Lightmaps are baked, so only the post passes vary (sun direction never moves).

**Keys (worldspawn):** volumetric_vary 1, _vary_speed (1), _vary_clouds (0.6 sun dim), _vary_sky (0.35),
_vary_world (0.15 scene dim), _vary_cover (0.5; 0 never clouded, 1 always overcast), _vary_fog (0.4 density
wander), _vary_fog_color (0.15), _vary_seed (0 = new sequence each run; DLL seeds once per process so live
re-reads don't jump); volumetric_lightning <flashes/min, max 40> (works without vary), _lightning_intensity,
_lightning_color "r g b". .volumetric: vary, varyparm speed clouds sky world cover (own sscanf: 5 values),
varyfog d c, varyseed, lightning rate intensity, lightningcolor.

**Code:** header-only src/light/skyvary.h (evaluate(params, secs) -> State: sun/sky/world multipliers,
fogDensity, fogTint, lightning flash). light::applySkyVariation (lightbake) and the DLL's own copy scale
shaft intensity/glow, fogSun, flare, glare veil, fog density + colour. Sky/scene: psSky (DLL: aoViewZ sky test,
c17 + c112-114, kSavedPsConsts now 115; editor: alpha/depth sky test, cbuffer skyMul/skyAdd/worldMul appended)
runs after wet, before fog. Tests: testSkyVariation (tests.cpp), `iw4r_voltest <dll> vary`.
Related: [[volumetric-lighting]], [[ssao-colorgrade]].
