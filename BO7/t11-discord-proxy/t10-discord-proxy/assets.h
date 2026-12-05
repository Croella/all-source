#pragma once

#include <cstdint>
#include <string>

// The game's loaded assets, from the console: the first step toward custom weapons (a reskin proof of concept).
//
//   assetPools                     loaded count / capacity / entry size of the weapon-related asset types
//   assetRefs <type> <asset>       the other assets an asset points to, directly or through an array it points to
//                                  (weapon -> xmodels, xmodel -> materials, material -> images)
//   weaponHeld                     the held weapon's definition and the models / attachments it points to
//   weaponDump [all | <n>]         the held weapon's definition (or definition n, or every loaded one) as a labelled
//                                  table in redux\weapon_dump\def_<n>.tsv: every non-zero qword as an asset, string,
//                                  pointer or numbers (BO7_RE_Kit\structs\gen\wclassify.py sums up an "all" dump)
//   weaponJson [all | <n>]         the same definitions as redux\weapons\<name>.json: the named fields (typed, assets
//                                  as "type hash"), then every other non-zero tunables value by its weaponPoke offset
//   weaponReload [<name>]          applies redux\weapons\<name>.json (every file without one) back to the loaded
//                                  weapon of its "name": changed named fields and tunablesUnnamed offsets
//   weaponReloadWatch [0|1]        (on by default) applies a weapons file within a second of saving it
//   weaponPoke [cd:]<field> [value] shows or changes one value of the held weapon's WeaponTunables (cd: its
//                                  WeaponCompleteDef, att<i>: its ith attachment, ammo<i>: that attachment's
//                                  ammoOverride). <field> is a field name as weaponJson writes it (fireTime, weapType,
//                                  name[i] for an array; a tunables name not found falls back to the definition's)
//                                  written at its own size and type, or a hex offset of a 4-byte slot. Values: <int>,
//                                  <float> (f optional for float fields), 0x<hex>, a hash in hex; weaponPoke att lists
//                                  the attachments (with their clip override and scale); weaponPoke reset puts them back
//   give <weapon> | ammo | all     gives player 0 a weapon by name (attachments too), filled and switched to; ammo
//                                  fills every weapon held; all gives guns until the 15-slot inventory is full
//   take [current|<name>|<slot>]   lists player 0's inventory, or takes the held weapon, the one with that
//                                  name, or the one in slot 0-14 (then switches to the next one left)
//   weaponPrecache                 registers every loaded weapon asset the match hasn't (as the server does), so give
//                                  and the other weapon commands can reach it; ones whose fastfile isn't loaded can't
//   modelRefs <xmodel>       every place in writable memory holding a pointer to the xmodel
//   modelSwap <from> <to>          every weapon, attachment and weapon definition that points to xmodel <from> points
//                                  to <to> instead
//   modelSwapAt <address> <to>     one pointer modelRefs listed points to xmodel <to> instead (not the asset lookup
//                                  table's: changing those crashed the game)
//   modelSwap reset                undoes every swap
//   animPkgDump [all | <n>]        the held weapon's (or definition n's, or every) animation packages, labelled,
//                                  to redux\animpkg_dump\<weapon>.txt: slot sets, anim lists, xanim names
//   weaponMapDump                  every handle in the game's weapon map (GWeaponMap) to redux\weapon_map.txt:
//                                  its references, definition, name, display name and weapon struct
//   weaponLocalizeScan             where weapons keep their display name: the weapon, definition and tunables
//                                  offsets holding a loaded localize entry's hash or pointer, with examples
//   whatIs <address>               what holds an address (hex, or +<rva>): its memory block, module and RVA, the
//                                  entity or client it's in, and the exe globals pointing just below it (a way to
//                                  reach it every launch: [game + RVA] + offset)
//
// <type> is a type name (weapon, xmodel, material, image, attachment, ...) or number; <asset> is its name hash (hex,
// 0x optional) or #index in its pool. Textures then go through the image override (images.h): an image named by the
// hash assetRefs prints, as a file in redux\images, replaces it.
namespace assets
{
    void pools();       // assetPools
    void refs();        // assetRefs
    void weapon_held(); // weaponHeld
    void weapon_dump(); // weaponDump
    void weapon_json(); // weaponJson
    void weapon_reload(); // weaponReload
    void weapon_reload_watch();  // weaponReloadWatch
    // Once a frame (the console's draw hook): weaponReloadWatch's check of redux\weapons, once a second.
    void frame();
    void weapon_poke(); // weaponPoke
    void give();        // give
    void take();        // take
    void weapon_precache(); // weaponPrecache
    void model_refs();  // modelRefs
    void model_swap();    // modelSwap
    void model_swap_at(); // modelSwapAt
    void what_is();       // whatIs
    void weapon_localize_scan(); // weaponLocalizeScan
    void weapon_map_dump();      // weaponMapDump
    void anim_pkg_dump();        // animPkgDump
    void timing_trace();         // timingTrace on | mark <label> | off: which animpkg timings are read
    void transition_dump();      // transitionDump: the player settings' movement-transition times
    void transition_poke();      // transitionPoke <slot> [ms] | reset
    void tac_sprint();           // tacSprint [on | off]: what blocks super sprint

    // Loaded weapons for GSC (getloadedweaponcount / getloadedweapon / getweapondisplayname: builtins.cpp): the live
    // entries of the weapon asset pool, in pool order (rebuilt when the pool changes, so indexes shift when fastfiles
    // load or unload).
    int loaded_weapon_count();
    // Its internal name ("sat_ar_eagle"), or "#x<asset hash>" when the definition has no plain one; "" past the end.
    std::string loaded_weapon_name(int index);
    // The index of the weapon with that name (or "#x<hash>" / "hash_<hex>", or the name's asset hash), else -1.
    int find_loaded_weapon(const char* name);
    // Its display name's localize hash (weapon asset +0x40); false when it has none.
    bool loaded_weapon_display_hash(int index, uint64_t& hash);
}
