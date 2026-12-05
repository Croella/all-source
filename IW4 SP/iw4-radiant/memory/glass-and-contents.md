---
name: glass-and-contents
description: "Breakable glass (FxWorld glass system, decoded from stock), brush contents rules + iw4r_contents overrides (fixed invisible walls / ladders on imported highrise)"
metadata:
  node_type: memory
  type: project
  originSessionId: 1921425f-c7d3-4be9-9d58-c3ef45f0e897
  modified: 2026-11-28T02:18:31.512Z
---

**2026-11-27 (user: "compile ladder materials, allow glass to break, I cannot use some portals" -> portals = invisible walls in game).**

**Contents (src/zone/clipmap.cpp brushContents):** caulk only makes a brush solid when no other face says what it is (stock: hint/portal + caulk = 0, mantle_on + caulk = 0x1000000, glass + caulk = 0x10). ladder = 0x10000 + surf 0x440b8 (0x8 = climbable); mantle_on/over = CONTENTS_MANTLE 0x1000000 (NOT solid); clip_foliage = 0x2; tool surface flags copied from stock mp_highrise (surfaceFlagsForMaterial). ladder/mantle are tool materials (not drawn). The invisible walls were two solid 1024^3 hint+caulk blocks and long mantle brushes.
**Overrides:** brush attr `iw4r_contents 0x..;` (Brush::contentsOverride) = stock contents where faces disagree; the importer sets it (mapimport::applyStockContents; 0 mismatches over mp_highrise's 24239 brushes). `iw4r_zone stockcontents <stock.ff> <map.map>` migrates an older import (matched by bounds+face count, .bak kept) - run on maps/highrise/highrise.map (6045 overrides + 126 glass).
**Glass (src/zone/glass.{h,cpp}, zonebuild buildFxWorld):** brush attr `iw4r_glass;` (Inspector "Breakable glass"; importer sets it where cbrush_t.glassPieceIndex != 0). Piece = FxGlassInitPieceState: quat (local z = normal) + area-centroid origin on mid plane, verts int16 in 1/32 units clockwise about +z, radius, areaX2, supportMask = top vertCount bits, texCoordOrigin/texVecs from faceUV per 1/32 unit; pieceLimit = n+1024, geoDataLimit = 8*limit, words = ceil(limit/32), firstFreePiece 65535, lightingHandles 0 (all verified vs stock highrise/terminal/favela/subbase/airport). clipMap brush: glassPieceIndex = piece+1, contents 0x10. Not drawn in GfxWorld. G_GlassData pieceCount n + zeroed 12*n glassPieces.
**Materials:** m/com_glass_clear (techset m_l_sm_b0c0n0s0p0) + m/com_glass_clear_shattered (m_l_sm_b0c0q0n0s0) exist only in map zones -> copied in full (techset with all 35 techniques, decls, shaders, args, literals, images) from boneyard.ff via zexport sim as top-level assets before FxWorld; defs reference ",m/..." and ",glass_chunk" (SP common.ff). testBreakableGlass compares byte-for-byte. Loader sim OK on highrise (126 pieces, 11 defs). AWAITING IN-GAME TEST (texVecs[uv][axis] orientation is a guess; stock data was symmetric).
Related: [[brush-triggers]], [[world-geometry]], [[world-materials]].

**Mantle fix (2026-11-29, user: "compile mantle_on brushes"):** mantling never worked because the surface flags
were wrong. Stock SP clipMaps (airport, favela, trainer; IW4R_CLIPMATS=1 iw4r_zone dump) use mantle_on
surf 0x020440b0 (SURF_MANTLEON 0x2000000) and mantle_over surf 0x040440b0 (SURF_MANTLEOVER 0x4000000), contents
0x01000000. We wrote 0x440b0 for both, and the surface-type pass cleared bits 20-25 (mask 0x3F00000). That mask is
now 0x1F00000: the type is 5 bits (31 types). mantle_on / mantle_over / ladder are in the texture browser's tool
row. testMantleBrushes compiles them and checks the flags, a typed (metal) mantle brush, and CONTENTS_MANTLE.
Not yet tried in-game.
