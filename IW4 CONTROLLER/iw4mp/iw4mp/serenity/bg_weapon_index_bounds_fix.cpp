#include <pch.h>

// BG_GetWeaponDef, BG_GetWeaponCompleteDef, and BG_GetWeaponName are each a
// bare `table[weaponIndex]` load with no validation that weaponIndex is
// actually within the table's live entry count (`bg_weaponCount`, symbols.h)
// before use -- found via reverse engineering of iw4mp_2013.exe. Over 150
// call sites across the weapon/CG/BG subsystem trust these three to return
// a valid pointer; BG_GetWeaponName additionally dereferences its result
// (it reads a name-string field out of the same out-of-bounds table entry
// BG_GetWeaponCompleteDef would return), so an out-of-range index there
// doesn't just hand back garbage, it reads through it.
//
// This hooks all three at their entry points -- rather than patching the
// table loads in place -- because each function is only a handful of bytes
// with no spare room to insert a real bounds check, and reimplementing them
// is unnecessary when the fix is just "clamp before calling the original".
// An invalid index is clamped to 0 (matching how BG_GetWeaponDef treats a
// caller-supplied 0: a real, always-valid "no weapon" entry) rather than
// returning null, so every existing caller's assumption that these
// functions return a live, dereferenceable object keeps holding.
namespace bg_weapon_index_bounds_fix
{
    namespace
    {
        utils::detour weapon_def_hook;
        utils::detour weapon_complete_def_hook;
        utils::detour weapon_name_hook;

        unsigned int ClampWeaponIndex(unsigned int weaponIndex)
        {
            const auto count = static_cast<unsigned int>(*bg_weaponCount);
            return weaponIndex > count ? 0u : weaponIndex;
        }

        WeaponDef* BG_GetWeaponDefHook(unsigned int weaponIndex)
        {
            return weapon_def_hook.invoke<WeaponDef*>(ClampWeaponIndex(weaponIndex));
        }

        WeaponCompleteDef* BG_GetWeaponCompleteDefHook(unsigned int weaponIndex)
        {
            return weapon_complete_def_hook.invoke<WeaponCompleteDef*>(ClampWeaponIndex(weaponIndex));
        }

        const char* BG_GetWeaponNameHook(unsigned int weaponIndex)
        {
            return weapon_name_hook.invoke<const char*>(ClampWeaponIndex(weaponIndex));
        }

        class component final : public component_interface
        {
        public:
            void post_startup() override
            {
                weapon_def_hook.attach(reinterpret_cast<void*>(BG_GetWeaponDef.get()), reinterpret_cast<void*>(&BG_GetWeaponDefHook));
                weapon_complete_def_hook.attach(reinterpret_cast<void*>(BG_GetWeaponCompleteDef.get()), reinterpret_cast<void*>(&BG_GetWeaponCompleteDefHook));
                weapon_name_hook.attach(reinterpret_cast<void*>(BG_GetWeaponName.get()), reinterpret_cast<void*>(&BG_GetWeaponNameHook));
            }

            void pre_shutdown() override
            {
                weapon_def_hook.leak();
                weapon_complete_def_hook.leak();
                weapon_name_hook.leak();
            }
        };
    }
}

REGISTER_COMPONENT(bg_weapon_index_bounds_fix::component)
