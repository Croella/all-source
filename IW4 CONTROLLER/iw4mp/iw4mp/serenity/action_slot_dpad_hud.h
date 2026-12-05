#pragma once

// Hooks CG_DrawPlayerActionSlot (symbols.h) to draw a small D-pad-direction
// icon badge on each of the 4 action-slot HUD icons, confirming the
// actionSlotIndex-to-D-pad-direction mapping live via logging. The hook
// always calls the real original unconditionally first and never
// alters its control flow -- the badge draw is purely additive, via
// RB_DrawCharacterAtPosition (NOT CG_DrawPlayerActionSlot's own
// lower-level icon-draw primitive, sub_F4190, which has unresolved
// parameter-count ambiguity -- see symbols.h's own comments on both).
namespace action_slot_dpad_hud
{
}
