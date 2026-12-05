#pragma once

// Hooks PmoveSingle (0x442d6e0), the per-step player movement, for both the server and the client's prediction.
// Pmove (0x442d500) calls it once per step of at most 66 ms until ps->commandTime reaches pm->cmd.serverTime.
// Also PM_Weapon (0x45e57d0). Behind our dvars (off by default):
//   pm_nobarriers    movement traces go through barriers (PmoveSingle's tracemask)
//   pm_oldmechanics  a weapon switch while sprinting keeps the sprint animations (IW's PM_Weapon_Hook)
namespace pmove
{
    void install();

    // Registers pm_nobarriers and pm_oldmechanics. Call once the game's init is done (saturn).
    void register_dvars();

    // The weapon map (pm+0x740) of the last Pmove, or null before one ran: [map+8] is the weapons' 64-byte entries.
    void* weapon_map();
}
