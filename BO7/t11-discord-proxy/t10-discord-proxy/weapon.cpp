#include "pch.h"
#include "weapon.h"
#include "bo7_structs.h"
#include "builtins.h"
#include "game.h"

namespace
{
    using pm_start_weapon_anim_t = void (*)(playerState_t* ps, int16_t anim, uint8_t hand);

    // self's playerState (the client's, else the agent's, like 0x7592e60), or null with a log line.
    playerState_t* self_ps(const builtins::EntRef* self, const char* method)
    {
        gentity_t* entities = *reinterpret_cast<gentity_t**>(game::base + rva_g_entities);
        if (self->classnum != 0 || self->entnum < 0 || self->entnum >= max_gentities || !entities)
        {
            logger::write("script: %s: self is not an entity", method);
            return nullptr;
        }
        const gentity_t& ent = entities[self->entnum];
        if (ent.client)
            return &ent.client->ps;
        if (ent.agent)
            return &ent.agent->ps;
        logger::write("script: %s: entity %d is not a player or agent", method, self->entnum);
        return nullptr;
    }

    // Parameter i as a hand (0 or 1), 0 when it's not given.
    bool param_hand(void* ctx, uint32_t i, const char* method, int& hand)
    {
        hand = 0;
        if (builtins::param_count(ctx) <= i)
            return true;
        if (builtins::param_int(ctx, i, hand) && (hand == 0 || hand == 1))
            return true;
        logger::write("script: %s: hand must be 0 or 1", method);
        return false;
    }

    // The weapon state self's call is about: value from parameter 0, hand from parameter 1.
    PlayerWeaponState* set_target(void* ctx, const builtins::EntRef* self, const char* method, int& value)
    {
        playerState_t* ps = self_ps(self, method);
        int hand = 0;
        if (!ps || !param_hand(ctx, 1, method, hand))
            return nullptr;
        if (!builtins::param_int(ctx, 0, value))
        {
            logger::write("script: %s: expected a number", method);
            return nullptr;
        }
        return &ps->weapState[hand];
    }

    PlayerWeaponState* get_target(void* ctx, const builtins::EntRef* self, const char* method)
    {
        playerState_t* ps = self_ps(self, method);
        int hand = 0;
        if (!ps || !param_hand(ctx, 0, method, hand))
            return nullptr;
        return &ps->weapState[hand];
    }

    void setweaponanim(void* ctx, const builtins::EntRef* self)
    {
        playerState_t* ps = self_ps(self, "setweaponanim");
        int anim = 0, hand = 0;
        if (!ps || !param_hand(ctx, 1, "setweaponanim", hand))
            return;
        if (!builtins::param_int(ctx, 0, anim) || anim < 0 || anim >= static_cast<int>(WEAP_ANIM_TOGGLEBIT))
        {
            logger::write("script: setweaponanim: anim must be 0-255");
            return;
        }
        reinterpret_cast<pm_start_weapon_anim_t>(game::base + rva_pm_start_weapon_anim)(
            ps, static_cast<int16_t>(anim), static_cast<uint8_t>(hand));
    }

    void setweapontime(void* ctx, const builtins::EntRef* self)
    {
        int ms = 0;
        if (PlayerWeaponState* ws = set_target(ctx, self, "setweapontime", ms))
            ws->weaponTime = ms;
    }

    void setweaponstate(void* ctx, const builtins::EntRef* self)
    {
        int state = 0;
        if (PlayerWeaponState* ws = set_target(ctx, self, "setweaponstate", state))
            ws->weaponState = state;
    }

    void getweaponanim(void* ctx, const builtins::EntRef* self)
    {
        if (const PlayerWeaponState* ws = get_target(ctx, self, "getweaponanim"))
            builtins::push_int(ctx, ws->weapAnim & ~static_cast<int32_t>(WEAP_ANIM_TOGGLEBIT));
    }

    void getweapontime(void* ctx, const builtins::EntRef* self)
    {
        if (const PlayerWeaponState* ws = get_target(ctx, self, "getweapontime"))
            builtins::push_int(ctx, ws->weaponTime);
    }

    void getweaponstate(void* ctx, const builtins::EntRef* self)
    {
        if (const PlayerWeaponState* ws = get_target(ctx, self, "getweaponstate"))
            builtins::push_int(ctx, ws->weaponState);
    }

    void resetweapon(void* ctx, const builtins::EntRef* self)
    {
        playerState_t* ps = self_ps(self, "resetweapon");
        int hand = 0;
        if (!ps || !param_hand(ctx, 0, "resetweapon", hand))
            return;
        const bool both = builtins::param_count(ctx) == 0;
        for (int h = 0; h < 2; h++)
        {
            if (both || h == hand)
            {
                ps->weapState[h].weaponTime = 0;
                ps->weapState[h].weaponState = WEAPSTATE_READY;
            }
        }
    }
}

void weapon::add_builtins()
{
    method::add("setweaponanim", setweaponanim, 1, 2);
    method::add("setweapontime", setweapontime, 1, 2);
    method::add("setweaponstate", setweaponstate, 1, 2);
    method::add("getweaponanim", getweaponanim, 0, 1);
    method::add("getweapontime", getweapontime, 0, 1);
    method::add("getweaponstate", getweaponstate, 0, 1);
    method::add("resetweapon", resetweapon, 0, 1);
}
