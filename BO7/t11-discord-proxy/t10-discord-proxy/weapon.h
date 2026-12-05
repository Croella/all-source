#pragma once

// Weapon state methods on a player or agent (its playerState_t::weapState[hand], bo7_structs.h). hand is 0 (right,
// the default) or 1 (left, dual wield).
//   self setweaponanim(anim [, hand])   starts weapon anim 0-255 through PM_StartWeaponAnim, so the same anim restarts
//   self setweapontime(ms [, hand])     ms left in the current weapon state
//   self setweaponstate(state [, hand]) WEAPSTATE_* value
//   self getweaponanim([hand]) / getweapontime([hand]) / getweaponstate([hand])
//   self resetweapon([hand])            weapon time and state to 0 (both hands when no hand is given)
namespace weapon
{
    void add_builtins();
}
