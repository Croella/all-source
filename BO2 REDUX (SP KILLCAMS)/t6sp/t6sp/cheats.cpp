#include "pch.h"
#include "detour.h"

#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace cheats
{
    constexpr std::uintptr_t pmove_single_addr = 0x4AAC10;
    constexpr std::uintptr_t g_damage_addr = 0x608BE0;
    constexpr std::uintptr_t g_damage_menu_level_call_addr = 0x608FED;
    constexpr std::uintptr_t com_is_menu_level_addr = 0x6D7100;
    constexpr std::uintptr_t cmd_add_command_addr = 0x6D17B0;
    constexpr std::uintptr_t cmd_find_command_addr = 0x6D1760;
    constexpr std::uintptr_t dvar_get_float_addr = 0x746FF0;
    constexpr std::uintptr_t seh_localize_text_message_addr = 0x6F6D50;
    constexpr std::uintptr_t com_printf_addr = 0x6D7400;
    constexpr std::uintptr_t g_entities_addr = 0x1D731F8;
    constexpr std::uintptr_t sys_get_value_addr = 0x6E9A60;
    constexpr std::uintptr_t g_get_weapon_for_name_addr = 0x66A470;
    constexpr std::uintptr_t bg_get_player_weapon_state_addr = 0x49B350;
    constexpr std::uintptr_t g_give_player_weapon_addr = 0x66B3C0;
    constexpr std::uintptr_t g_initialize_ammo_addr = 0x5FD7A0;
    constexpr std::uintptr_t drop_weapon_addr = 0x616560;
    constexpr std::uintptr_t scr_const_tag_weapon_addr = 0x2676BAC;

    constexpr int cmd_args_value_index = 4;
    constexpr int cmd_args_argc_offset = 33;
    constexpr int cmd_args_argv_offset = 41;

    constexpr std::size_t ps_weapon_offset = 0x160;
    constexpr std::size_t ps_pending_weapon_offset = 0x1A28;
    constexpr std::size_t player_weapon_state_model_offset = 0x15;
    constexpr std::uint32_t weapon_index_mask = 0x7Fu;

    constexpr std::size_t pmove_cmd_server_time_offset = 0x04;
    constexpr std::size_t pmove_cmd_buttons_offset = 0x08;
    constexpr std::size_t pmove_cmd_forwardmove_offset = 0x28;
    constexpr std::size_t pmove_cmd_rightmove_offset = 0x29;
    constexpr std::size_t pmove_cmd_last_input_offset = 0x42;
    constexpr std::size_t pmove_tracemask_offset = 0x84;

    constexpr std::size_t ps_command_time_offset = 0x00;
    constexpr std::size_t ps_pm_type_offset = 0x04;
    constexpr std::size_t ps_origin_offset = 0x28;
    constexpr std::size_t ps_velocity_offset = 0x34;
    constexpr std::size_t ps_speed_offset = 0x94;
    constexpr std::size_t ps_ground_entity_num_offset = 0xA4;
    constexpr std::size_t ps_viewangles_offset = 0x1A0;

    constexpr std::size_t gentity_client_offset = 0x158;
    constexpr std::size_t gentity_sentient_offset = 0x160;
    constexpr std::size_t sentient_entity_offset = 0x00;
    constexpr std::size_t sentient_ignore_me_offset = 0x10;
    constexpr std::size_t sentient_in_use_offset = 0x7C;

    constexpr int pm_type_fly = 5;
    constexpr int entitynum_none = 1023;

    constexpr std::uint32_t button_up_gamepad = 0x80000000u;
    constexpr std::uint32_t button_down_gamepad = 0x00100000u;
    constexpr std::uint32_t button_up_keyboard = 0x01000000u;
    constexpr std::uint32_t button_down_keyboard = 0x02000000u;
    constexpr std::uint32_t button_sprint = 0x40000000u;

    constexpr float move_max = 127.0f;
    constexpr float move_accelerate = 9.0f;
    constexpr float move_friction_scale = 1.5f;
    constexpr float sprint_speed_scale = 15.0f;
    constexpr float ufo_gamepad_vertical_scale = 0.3f;
    constexpr float default_friction = 5.5f;
    constexpr float default_stopspeed = 100.0f;
    constexpr float deg_to_rad = 3.14159265358979f / 180.0f;

    using cmd_add_command_fn = void*(__cdecl*)(const char* name, void* func, void* nodeStorage);
    using cmd_find_command_fn = void*(__cdecl*)(const char* name);
    using dvar_get_float_fn = float(__cdecl*)(const dvar_t* dvar);
    using seh_localize_text_message_fn = const char*(__cdecl*)(const char* key, const char* context, int flags);
    using com_printf_fn = void(__cdecl*)(int channel, const char* fmt, ...);
    using com_is_menu_level_fn = bool(__cdecl*)(int localClientNum);
    using sys_get_value_fn = int*(__cdecl*)(int valueIndex);
    using g_get_weapon_for_name_fn = std::uint32_t(__cdecl*)(const char* name);
    using bg_get_player_weapon_state_fn = std::uint8_t*(__cdecl*)(std::uint8_t* ps, std::uint32_t weapon);
    using g_give_player_weapon_fn = int(__cdecl*)(std::uint8_t* ps, std::uint32_t weapon, std::uint32_t modelIndex, std::uint32_t renderOptions);
    using drop_weapon_fn = std::uint8_t*(__cdecl*)(std::uint8_t* ent, std::uint32_t weapon, std::uint32_t modelIndex, std::uint32_t tag, float pitch, float yaw);

    enum class move_mode
    {
        normal,
        noclip,
        ufo,
    };

    static utils::detour s_pmoveSingleDetour;
    static utils::detour s_damageDetour;
    static utils::hook::call_hook s_menuLevelCallHook;

    static std::atomic<bool> s_noclip{ false };
    static std::atomic<bool> s_ufo{ false };
    static std::atomic<bool> s_god{ false };
    static std::atomic<bool> s_demigod{ false };
    static std::atomic<bool> s_notarget{ false };

    static bool s_notargetApplied = false;
    static std::uint8_t s_savedIgnoreMe = 0;

    static std::uint8_t s_noclipCommandNode[32]{};
    static std::uint8_t s_ufoCommandNode[32]{};
    static std::uint8_t s_godCommandNode[32]{};
    static std::uint8_t s_demigodCommandNode[32]{};
    static std::uint8_t s_notargetCommandNode[32]{};
    static std::uint8_t s_dropCommandNode[32]{};

    template <typename T>
    static T& field(std::uint8_t* base, std::size_t offset)
    {
        return *reinterpret_cast<T*>(base + offset);
    }

    static float dvar_float(const dvar_t* dvar, float fallback)
    {
        return dvar ? reinterpret_cast<dvar_get_float_fn>(dvar_get_float_addr)(dvar) : fallback;
    }

    static void print(const char* text)
    {
        reinterpret_cast<com_printf_fn>(com_printf_addr)(0, "%s\n", text);
    }

    static void print_localized(const char* key, const char* context)
    {
        print(reinterpret_cast<seh_localize_text_message_fn>(seh_localize_text_message_addr)(key, context, 0));
    }

    static move_mode current_move_mode()
    {
        if (s_noclip.load(std::memory_order_relaxed))
            return move_mode::noclip;
        if (s_ufo.load(std::memory_order_relaxed))
            return move_mode::ufo;
        return move_mode::normal;
    }

    static void view_vectors(const float* angles, float* forward, float* right, float* up)
    {
        const float yaw = angles[1] * deg_to_rad;
        const float pitch = angles[0] * deg_to_rad;
        const float sy = std::sin(yaw), cy = std::cos(yaw);
        const float sp = std::sin(pitch), cp = std::cos(pitch);

        forward[0] = cp * cy;
        forward[1] = cp * sy;
        forward[2] = -sp;

        right[0] = sy;
        right[1] = -cy;
        right[2] = 0.0f;

        up[0] = sp * cy;
        up[1] = sp * sy;
        up[2] = cp;
    }

    static float vertical_move(std::uint8_t* pm, bool scaleGamepad)
    {
        const auto buttons = field<std::uint32_t>(pm, pmove_cmd_buttons_offset);
        const bool keyboard = field<std::uint16_t>(pm, pmove_cmd_last_input_offset) != 0;
        const std::uint32_t up = keyboard ? button_up_keyboard : button_up_gamepad;
        const std::uint32_t down = keyboard ? button_down_keyboard : button_down_gamepad;

        float move = 0.0f;
        if (buttons & up)
            move += move_max;
        if (buttons & down)
            move -= move_max;
        if (!keyboard && scaleGamepad)
            move *= ufo_gamepad_vertical_scale;
        return move;
    }

    static void apply_friction(float* velocity, float frametime)
    {
        static const dvar_t* const frictionDvar = Dvar_FindVar("friction");
        static const dvar_t* const stopspeedDvar = Dvar_FindVar("stopspeed");

        const float speed = std::sqrt(velocity[0] * velocity[0] + velocity[1] * velocity[1] + velocity[2] * velocity[2]);
        if (speed < 1.0f)
        {
            velocity[0] = velocity[1] = velocity[2] = 0.0f;
            return;
        }

        const float friction = dvar_float(frictionDvar, default_friction) * move_friction_scale;
        const float control = std::fmax(speed, dvar_float(stopspeedDvar, default_stopspeed));
        const float newspeed = std::fmax(speed - control * friction * frametime, 0.0f) / speed;
        velocity[0] *= newspeed;
        velocity[1] *= newspeed;
        velocity[2] *= newspeed;
    }

    static void free_move(std::uint8_t* pm, std::uint8_t* ps, float frametime, move_mode mode)
    {
        float* const origin = &field<float>(ps, ps_origin_offset);
        float* const velocity = &field<float>(ps, ps_velocity_offset);

        const float fmove = static_cast<float>(field<std::int8_t>(pm, pmove_cmd_forwardmove_offset));
        const float smove = static_cast<float>(field<std::int8_t>(pm, pmove_cmd_rightmove_offset));
        const float umove = vertical_move(pm, mode == move_mode::ufo);

        if (mode == move_mode::ufo && fmove == 0.0f && smove == 0.0f && umove == 0.0f)
            velocity[0] = velocity[1] = velocity[2] = 0.0f;
        else
            apply_friction(velocity, frametime);

        const float largest = std::fmax(std::fabs(fmove), std::fmax(std::fabs(smove), std::fabs(umove)));
        const float total = std::sqrt(fmove * fmove + smove * smove + umove * umove);
        float scale = (largest > 0.0f && total > 0.0f)
            ? static_cast<float>(field<int>(ps, ps_speed_offset)) * largest / (move_max * total)
            : 0.0f;
        if (field<std::uint32_t>(pm, pmove_cmd_buttons_offset) & button_sprint)
            scale *= sprint_speed_scale;

        float forward[3], right[3], up[3];
        view_vectors(&field<float>(ps, ps_viewangles_offset), forward, right, up);

        float wishvel[3];
        if (mode == move_mode::ufo)
        {
            const float flatForward[2] = { -right[1], right[0] };
            wishvel[0] = flatForward[0] * fmove + right[0] * smove;
            wishvel[1] = flatForward[1] * fmove + right[1] * smove;
            wishvel[2] = umove;
        }
        else
        {
            for (int i = 0; i < 3; ++i)
                wishvel[i] = forward[i] * fmove + right[i] * smove + up[i] * umove;
        }

        const float wishlength = std::sqrt(wishvel[0] * wishvel[0] + wishvel[1] * wishvel[1] + wishvel[2] * wishvel[2]);
        if (wishlength > 0.0f)
        {
            const float wishspeed = wishlength * scale;
            const float wishdir[3] = { wishvel[0] / wishlength, wishvel[1] / wishlength, wishvel[2] / wishlength };

            const float currentspeed = velocity[0] * wishdir[0] + velocity[1] * wishdir[1] + velocity[2] * wishdir[2];
            const float addspeed = wishspeed - currentspeed;
            if (addspeed > 0.0f)
            {
                const float accelspeed = std::fmin(move_accelerate * frametime * wishspeed, addspeed);
                for (int i = 0; i < 3; ++i)
                    velocity[i] += accelspeed * wishdir[i];
            }
        }

        for (int i = 0; i < 3; ++i)
            origin[i] += frametime * velocity[i];

        field<int>(ps, ps_ground_entity_num_offset) = entitynum_none;
    }

    static void __cdecl pmove_single_hook(std::uint8_t* pm)
    {
        const move_mode mode = current_move_mode();
        if (mode == move_mode::normal)
        {
            s_pmoveSingleDetour.invoke<void>(pm);
            return;
        }

        std::uint8_t* const ps = field<std::uint8_t*>(pm, 0);
        const int msec = field<int>(pm, pmove_cmd_server_time_offset) - field<int>(ps, ps_command_time_offset);

        float savedOrigin[3], savedVelocity[3];
        std::memcpy(savedOrigin, &field<float>(ps, ps_origin_offset), sizeof(savedOrigin));
        std::memcpy(savedVelocity, &field<float>(ps, ps_velocity_offset), sizeof(savedVelocity));

        int& pmType = field<int>(ps, ps_pm_type_offset);
        int& tracemask = field<int>(pm, pmove_tracemask_offset);
        const int savedPmType = pmType;
        const int savedTracemask = tracemask;

        pmType = pm_type_fly;
        tracemask = 0;

        s_pmoveSingleDetour.invoke<void>(pm);

        if (pmType == pm_type_fly)
            pmType = savedPmType;
        tracemask = savedTracemask;

        std::memcpy(&field<float>(ps, ps_origin_offset), savedOrigin, sizeof(savedOrigin));
        std::memcpy(&field<float>(ps, ps_velocity_offset), savedVelocity, sizeof(savedVelocity));

        if (msec > 0)
            free_move(pm, ps, static_cast<float>(msec) * 0.001f, mode);
    }

    static void __cdecl g_damage_hook(std::uint8_t* targ, void* inflictor, void* attacker, void* dir, void* point,
        int damage, int dflags, int mod, int weapon, int hitLoc, int boneIndex, int timeOffset)
    {
        if (s_god.load(std::memory_order_relaxed) && targ && field<void*>(targ, gentity_client_offset))
            return;

        s_damageDetour.invoke<void>(targ, inflictor, attacker, dir, point, damage, dflags, mod, weapon, hitLoc, boneIndex, timeOffset);
    }

    static bool __cdecl com_is_menu_level_or_demigod(int localClientNum)
    {
        return s_demigod.load(std::memory_order_relaxed)
            || reinterpret_cast<com_is_menu_level_fn>(com_is_menu_level_addr)(localClientNum);
    }

    static std::uint8_t* player_sentient()
    {
        auto* const player = reinterpret_cast<std::uint8_t*>(g_entities_addr);
        auto* const sentient = field<std::uint8_t*>(player, gentity_sentient_offset);
        if (!sentient || !field<std::uint8_t>(sentient, sentient_in_use_offset) || field<std::uint8_t*>(sentient, sentient_entity_offset) != player)
            return nullptr;
        return sentient;
    }

    static void update_notarget()
    {
        std::uint8_t* const sentient = player_sentient();
        const bool wanted = s_notarget.load(std::memory_order_relaxed);

        if (wanted)
        {
            if (!sentient)
                return;
            if (!s_notargetApplied)
            {
                s_savedIgnoreMe = field<std::uint8_t>(sentient, sentient_ignore_me_offset);
                s_notargetApplied = true;
            }
            field<std::uint8_t>(sentient, sentient_ignore_me_offset) = 1;
        }
        else if (s_notargetApplied)
        {
            if (sentient)
                field<std::uint8_t>(sentient, sentient_ignore_me_offset) = s_savedIgnoreMe;
            s_notargetApplied = false;
        }
    }

    static bool toggle(std::atomic<bool>& state)
    {
        const bool enabled = !state.load();
        state.store(enabled);
        return enabled;
    }

    static void __cdecl noclip_command()
    {
        print_localized(toggle(s_noclip) ? "GAME_NOCLIPON" : "GAME_NOCLIPOFF", "noclip print");
    }

    static void __cdecl ufo_command()
    {
        print_localized(toggle(s_ufo) ? "GAME_UFOON" : "GAME_UFOOFF", "ufo print");
    }

    static void __cdecl god_command()
    {
        print(toggle(s_god) ? "godmode ON" : "godmode OFF");
    }

    static void __cdecl demigod_command()
    {
        print(toggle(s_demigod) ? "demigod mode ON" : "demigod mode OFF");
    }

    static void __cdecl notarget_command()
    {
        print(toggle(s_notarget) ? "notarget ON" : "notarget OFF");
    }

    static const char* cmd_argv(int index)
    {
        const int* const args = reinterpret_cast<sys_get_value_fn>(sys_get_value_addr)(cmd_args_value_index);
        if (index >= args[args[0] + cmd_args_argc_offset])
            return "";
        const char* const* const argv = reinterpret_cast<const char* const*>(args[args[0] + cmd_args_argv_offset]);
        return argv[index] ? argv[index] : "";
    }

    static bool valid_weapon(std::uint32_t weapon)
    {
        const std::uint32_t index = weapon & weapon_index_mask;
        return index != 0 && index != weapon_index_mask;
    }

    static void initialize_ammo(std::uint8_t* ent, std::uint32_t weapon, int hadWeapon)
    {
        const std::uintptr_t target = g_initialize_ammo_addr;
        __asm
        {
            mov edi, ent
            push hadWeapon
            push weapon
            call target
            add esp, 8
        }
    }

    static std::uint32_t give_weapon(std::uint8_t* ent, std::uint8_t* ps, const char* name)
    {
        const std::uint32_t weapon = reinterpret_cast<g_get_weapon_for_name_fn>(g_get_weapon_for_name_addr)(name);
        if (!valid_weapon(weapon))
            return 0;

        const int hadWeapon = reinterpret_cast<bg_get_player_weapon_state_fn>(bg_get_player_weapon_state_addr)(ps, weapon) != nullptr;
        reinterpret_cast<g_give_player_weapon_fn>(g_give_player_weapon_addr)(ps, weapon, 0, 0);
        initialize_ammo(ent, weapon, hadWeapon);
        return weapon;
    }

    static std::uint32_t current_weapon(std::uint8_t* ps)
    {
        const std::uint32_t weapon = field<std::uint32_t>(ps, ps_weapon_offset);
        if (valid_weapon(weapon))
            return weapon;
        const std::uint32_t pending = field<std::uint32_t>(ps, ps_pending_weapon_offset);
        return valid_weapon(pending) ? pending : 0;
    }

    static void __cdecl drop_command()
    {
        auto* const player = reinterpret_cast<std::uint8_t*>(g_entities_addr);
        std::uint8_t* const ps = field<std::uint8_t*>(player, gentity_client_offset);
        if (!ps)
        {
            print("drop: no player");
            return;
        }

        const char* const name = cmd_argv(1);
        const std::uint32_t weapon = *name ? give_weapon(player, ps, name) : current_weapon(ps);
        if (!weapon)
        {
            print(*name ? "drop: unknown weapon" : "drop: no weapon to drop");
            return;
        }

        std::uint8_t* const state = reinterpret_cast<bg_get_player_weapon_state_fn>(bg_get_player_weapon_state_addr)(ps, weapon);
        const std::uint32_t modelIndex = state ? field<std::uint8_t>(state, player_weapon_state_model_offset) : 0;
        const std::uint32_t tag = *reinterpret_cast<const std::uint16_t*>(scr_const_tag_weapon_addr);
        if (!reinterpret_cast<drop_weapon_fn>(drop_weapon_addr)(player, weapon, modelIndex, tag, 0.0f, 0.0f))
            print("drop: failed to drop weapon");
    }

    static void add_command(const char* name, void (__cdecl* function)(), std::uint8_t* node)
    {
        if (!reinterpret_cast<cmd_find_command_fn>(cmd_find_command_addr)(name))
            reinterpret_cast<cmd_add_command_fn>(cmd_add_command_addr)(name, reinterpret_cast<void*>(function), node);
    }

    class component final : public component_interface
    {
    public:
        void post_startup() override
        {
            const bool pmoveOk = s_pmoveSingleDetour.attach(reinterpret_cast<void*>(pmove_single_addr), reinterpret_cast<void*>(&pmove_single_hook));
            const bool damageOk = s_damageDetour.attach(reinterpret_cast<void*>(g_damage_addr), reinterpret_cast<void*>(&g_damage_hook));
            s_menuLevelCallHook.set(reinterpret_cast<void*>(g_damage_menu_level_call_addr), reinterpret_cast<void*>(&com_is_menu_level_or_demigod));
            diag_log(__FUNCTION__ " PmoveSingle hook %s, G_Damage hook %s\n", pmoveOk ? "ok" : "FAILED", damageOk ? "ok" : "FAILED");

            scheduler::loop(&update_notarget, scheduler::pipeline::main);

            scheduler::once([]()
            {
                add_command("noclip", &noclip_command, s_noclipCommandNode);
                add_command("ufo", &ufo_command, s_ufoCommandNode);
                add_command("god", &god_command, s_godCommandNode);
                add_command("demigod", &demigod_command, s_demigodCommandNode);
                add_command("notarget", &notarget_command, s_notargetCommandNode);
                add_command("drop", &drop_command, s_dropCommandNode);
            }, scheduler::pipeline::main);
        }

        void pre_shutdown() override
        {
            s_menuLevelCallHook.restore();
            s_damageDetour.detach();
            s_pmoveSingleDetour.detach();
        }
    };
}

REGISTER_COMPONENT(cheats::component)
