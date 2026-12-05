#include "pch.h"

namespace game_console
{
    constexpr std::uintptr_t cl_keyboard_event_addr = 0x587500;
    constexpr std::uintptr_t field_clear_addr = 0x50DB60;
    constexpr std::uintptr_t con_cancel_auto_complete_addr = 0x51B6B0;
    constexpr std::uintptr_t con_toggle_console_output_addr = 0x5BF200;
    constexpr std::uintptr_t con_execute_line_addr = 0x675A40;
    constexpr std::uintptr_t cbuf_add_text_addr = 0x49B930;
    constexpr std::uintptr_t console_key_execute_gate_addr = 0x5121EE;
    constexpr std::array<std::uint8_t, 5> console_key_execute_gate_original = { 0xE8, 0xFD, 0x95, 0xEF, 0xFF };
    constexpr std::array<std::uint8_t, 5> console_key_execute_gate_patch = { 0xB0, 0x01, 0x90, 0x90, 0x90 };

    constexpr std::uintptr_t key_catchers_addr = 0x2910160;
    constexpr std::uintptr_t player_keys_addr = 0xC724C4;
    constexpr std::uintptr_t console_field_addr = 0xC72280;
    constexpr std::uintptr_t console_field_width_addr = 0xB72F80;
    constexpr std::uintptr_t console_char_height_addr = 0xB72F84;
    constexpr std::uintptr_t con_output_visible_addr = 0xC6924C;

    constexpr std::size_t player_keys_stride = 0x1128;
    constexpr std::size_t key_state_size = 16;
    constexpr std::size_t key_state_repeats_offset = 4;
    constexpr std::size_t field_width_in_pixels_offset = 0xC;
    constexpr std::size_t field_char_height_offset = 0x10;
    constexpr std::size_t field_fixed_size_offset = 0x14;

    constexpr int key_catcher_console = 1;
    constexpr int k_grave = '`';
    constexpr int k_tilde = '~';
    constexpr int k_shift = 160;

    using cl_keyboard_event_fn = int(__cdecl*)(int localClientNum, int key, int down);
    using field_clear_fn = void(__cdecl*)(void* field);
    using con_cancel_auto_complete_fn = bool(__cdecl*)();
    using con_toggle_console_output_fn = bool(__cdecl*)();
    using cbuf_add_text_fn = void(__cdecl*)(int localClientNum, const char* text);

    static utils::detour s_keyboardEventDetour;
    static utils::detour s_executeLineDetour;
    static bool s_executeGatePatched = false;

    static bool write_code(std::uintptr_t address, const std::uint8_t* bytes, std::size_t size)
    {
        void* const target = reinterpret_cast<void*>(address);
        DWORD oldProtect = 0;
        if (!VirtualProtect(target, size, PAGE_EXECUTE_READWRITE, &oldProtect))
            return false;
        std::memcpy(target, bytes, size);
        DWORD unused = 0;
        VirtualProtect(target, size, oldProtect, &unused);
        FlushInstructionCache(GetCurrentProcess(), target, size);
        return true;
    }

    static void patch_execute_gate()
    {
        if (std::memcmp(reinterpret_cast<const void*>(console_key_execute_gate_addr), console_key_execute_gate_original.data(), console_key_execute_gate_original.size()) != 0)
        {
            diag_log(__FUNCTION__ " console execute gate (0x5121EE) has unexpected bytes, not patched\n");
            return;
        }
        s_executeGatePatched = write_code(console_key_execute_gate_addr, console_key_execute_gate_patch.data(), console_key_execute_gate_patch.size());
        diag_log(__FUNCTION__ " console execute gate (0x5121EE) patch %s\n", s_executeGatePatched ? "applied" : "FAILED");
    }

    static void restore_execute_gate()
    {
        if (!s_executeGatePatched)
            return;
        write_code(console_key_execute_gate_addr, console_key_execute_gate_original.data(), console_key_execute_gate_original.size());
        s_executeGatePatched = false;
    }

    static volatile int& key_catchers()
    {
        return *reinterpret_cast<volatile int*>(key_catchers_addr);
    }

    static const int* key_state(int localClientNum, int key)
    {
        return reinterpret_cast<const int*>(player_keys_addr + localClientNum * player_keys_stride + key * key_state_size);
    }

    static void con_toggle_console()
    {
        auto* const field = reinterpret_cast<std::uint8_t*>(console_field_addr);
        reinterpret_cast<field_clear_fn>(field_clear_addr)(field);
        reinterpret_cast<con_cancel_auto_complete_fn>(con_cancel_auto_complete_addr)();
        std::memcpy(field + field_width_in_pixels_offset, reinterpret_cast<const void*>(console_field_width_addr), sizeof(int));
        std::memcpy(field + field_char_height_offset, reinterpret_cast<const void*>(console_char_height_addr), sizeof(float));
        const int fixedSize = 1;
        std::memcpy(field + field_fixed_size_offset, &fixedSize, sizeof(fixedSize));
        *reinterpret_cast<volatile std::uint8_t*>(con_output_visible_addr) = 0;
        key_catchers() ^= key_catcher_console;
    }

    static void __cdecl con_execute_line_hook(const char* text)
    {
        const auto add = reinterpret_cast<cbuf_add_text_fn>(cbuf_add_text_addr);
        add(0, text);
        add(0, "\n");
    }

    static int __cdecl cl_keyboard_event_hook(int localClientNum, int key, int down)
    {
        const bool wasOpen = (key_catchers() & key_catcher_console) != 0;
        const int result = s_keyboardEventDetour.invoke<int>(localClientNum, key, down);

        if (localClientNum != 0 || !down || (key != k_grave && key != k_tilde))
            return result;
        if (key_state(localClientNum, key)[key_state_repeats_offset / sizeof(int)] != 1)
            return result;

        if (key_state(localClientNum, k_shift)[0] != 0)
        {
            if (!wasOpen)
            {
                con_toggle_console();
                reinterpret_cast<con_toggle_console_output_fn>(con_toggle_console_output_addr)();
            }
            return result;
        }

        con_toggle_console();
        return result;
    }

    class component final : public component_interface
    {
    public:
        void pre_startup() override
        {
            const bool ok = s_keyboardEventDetour.attach(reinterpret_cast<void*>(cl_keyboard_event_addr), reinterpret_cast<void*>(&cl_keyboard_event_hook));
            diag_log(__FUNCTION__ " CL_KeyEvent keyboard hook (0x587500) attach returned %s\n", ok ? "true" : "false");
            patch_execute_gate();

            const bool executeOk = s_executeLineDetour.attach(reinterpret_cast<void*>(con_execute_line_addr), reinterpret_cast<void*>(&con_execute_line_hook));
            diag_log(__FUNCTION__ " unrestricted console execute hook (0x675A40) attach returned %s\n", executeOk ? "true" : "false");
        }

        void pre_shutdown() override
        {
            s_executeLineDetour.detach();
            restore_execute_gate();
            s_keyboardEventDetour.detach();
        }
    };
}

REGISTER_COMPONENT(game_console::component)
