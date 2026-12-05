#pragma once

// Fixes the in-game display of a controller button's key binding so it
// shows its icon glyph (via controller_icons.cpp's R_GetCharacterGlyph/
// UI_DrawGlyphQuad hooks) instead of a raw "0xXX" hex string. See
// controller_binding_display.cpp for the RE this is built on.
namespace controller_binding_display
{
}
