#pragma once

// Renders controller button-icon glyphs (dpad/face-button HUD prompts) in
// place of whatever a UI element's normal font would draw for glyph codes
// 0-31, using the fonts/gamepadFont + fonts/gamefonts_gamepad assets from
// serenity_controller_common.ff (asset_hooks.cpp). Ported from
// simasce_carrera-iw4_controller's ControllerPatches.cpp
// R_GetCharacterGlyphHook/RB_DrawCharInSpaceHook, adapted to this build's
// different (non-tess, UI-batcher) glyph draw call -- see symbols.h's
// R_GetCharacterGlyph/UI_DrawGlyphQuad comments for the RE behind the
// chosen hook points.
//
// Currently hardcoded to the Xbox 360 icon style (fonts/gamefonts_gamepad)
// for initial testing -- no style switch yet.
namespace controller_icons
{
}
