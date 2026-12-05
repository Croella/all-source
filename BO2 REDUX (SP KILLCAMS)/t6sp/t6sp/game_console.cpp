#include "pch.h"
#include "detour.h"

#include <algorithm>
#include <cctype>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <deque>
#include <map>
#include <mutex>
#include <string>
#include <vector>

namespace game_console
{
    namespace
    {
        constexpr std::uintptr_t r_register_font_addr = 0x566F00;
        constexpr std::uintptr_t material_register_handle_addr = 0x4277B0;
        constexpr std::uintptr_t r_text_width_addr = 0x426C10;
        constexpr std::uintptr_t r_add_cmd_draw_text_addr = 0x415230;
        constexpr std::uintptr_t r_add_cmd_draw_text_with_cursor_addr = 0x415050;
        constexpr std::uintptr_t r_add_cmd_draw_stretch_pic_w_addr = 0x414D40;
        constexpr std::uintptr_t cl_key_event_addr = 0x562A90;
        constexpr std::uintptr_t cl_char_event_addr = 0x562FB0;
        constexpr std::uintptr_t com_print_message_addr = 0x6D72B0;
        constexpr std::uintptr_t dvar_register_vec4_addr = 0x749080;
        constexpr std::uintptr_t dvar_for_each_addr = 0x74B520;
        constexpr std::uintptr_t cmd_add_command_addr = 0x6D17B0;
        constexpr std::uintptr_t cmd_find_command_addr = 0x6D1760;
        constexpr std::uintptr_t key_bind_f_addr = 0x561AA0;
        constexpr std::uintptr_t key_unbind_f_addr = 0x560F20;
        constexpr std::uintptr_t key_string_to_keynum_addr = 0x560910;
        constexpr std::uintptr_t key_to_lower_addr = 0x91800D;
        constexpr std::uintptr_t key_get_command_index_addr = 0x561420;
        constexpr std::uintptr_t key_set_binding_addr = 0x560B60;
        constexpr std::uintptr_t cbuf_execute_buffer_addr = 0x6D23C0;
        constexpr std::uintptr_t sys_get_value_addr = 0x6E9A60;

        constexpr std::uintptr_t key_catchers_addr = 0xEDB364;
        constexpr std::uintptr_t player_keys_down_addr = 0xED2BA4;
        constexpr std::uintptr_t cmd_functions_addr = 0x2733AD4;
        constexpr std::uintptr_t screen_placement_addr = 0xF5EB40;
        constexpr std::uintptr_t r_frame_active_addr = 0x331C311;
        constexpr std::uintptr_t r_draw_sort_state_ptr_addr = 0x31535CC;

        constexpr std::size_t screen_placement_viewport_size_offset = 0x40;
        constexpr std::size_t r_draw_sort_key_offset = 0x18;
        constexpr int r_draw_sort_key_ui_bias = 1024;
        constexpr std::size_t player_key_stride = 16;

        constexpr std::size_t dvar_description_offset = 0x04;
        constexpr std::size_t dvar_type_offset = 0x10;
        constexpr std::size_t dvar_current_offset = 0x18;
        constexpr std::size_t dvar_reset_offset = 0x38;
        constexpr std::size_t dvar_domain_offset = 0x48;

        constexpr int dvar_type_bool = 1;
        constexpr int dvar_type_float = 2;
        constexpr int dvar_type_float_2 = 3;
        constexpr int dvar_type_float_3 = 4;
        constexpr int dvar_type_float_4 = 5;
        constexpr int dvar_type_int = 6;
        constexpr int dvar_type_enum = 7;
        constexpr int dvar_type_string = 8;
        constexpr int dvar_type_color = 9;
        constexpr int dvar_type_int64 = 10;
        constexpr int dvar_type_linear_color_rgb = 11;
        constexpr int dvar_type_color_xyz = 12;

        constexpr int key_catcher_console = 1;
        constexpr int key_catchers_blocking_binds = 0x1 | 0x8 | 0x20 | 0x40;
        constexpr int key_count = 256;

        constexpr int cmd_args_value_index = 4;
        constexpr int cmd_args_argc_offset = 33;
        constexpr int cmd_args_argv_offset = 41;

        constexpr const char* binds_config_path = "redux/redux.cfg";

        constexpr int k_tab = 9;
        constexpr int k_enter = 13;
        constexpr int k_escape = 27;
        constexpr int k_uparrow = 154;
        constexpr int k_downarrow = 155;
        constexpr int k_leftarrow = 156;
        constexpr int k_rightarrow = 157;
        constexpr int k_shift = 160;
        constexpr int k_pgdn = 163;
        constexpr int k_pgup = 164;
        constexpr int k_kp_enter = 191;
        constexpr int k_mwheeldown = 205;
        constexpr int k_mwheelup = 206;
        constexpr int k_grave = '`';
        constexpr int k_tilde = '~';

        constexpr const char* console_font_name = "fonts/720/consolefont";
        constexpr const char* console_title = "t6sp: redux >";
        constexpr const char* console_version = "1.0.0";

        constexpr std::size_t buffer_size = 256;
        constexpr std::size_t output_max_lines = 512;
        constexpr std::size_t history_max = 10;
        constexpr std::size_t max_shown_matches = 24;

        struct Font_s;
        struct Material;
        struct dvar_s;
        struct cmd_function_s
        {
            cmd_function_s* next;
            const char* name;
        };

        using r_register_font_fn = Font_s*(__cdecl*)(const char* name, int imageTrack);
        using material_register_handle_fn = Material*(__cdecl*)(const char* name, int imageTrack);
        using r_text_width_fn = int(__cdecl*)(int localClientNum, const char* text, int maxChars, Font_s* font);
        using r_add_cmd_draw_text_fn = void(__cdecl*)(const char* text, int maxChars, Font_s* font, float x, float y, float xScale, float yScale, float rotation, const float* color, int style);
        using r_add_cmd_draw_text_with_cursor_fn = void(__cdecl*)(const char* text, int maxChars, Font_s* font, float x, float y, float w, float xScale, float yScale, float rotation, const float* color, int style, int cursorPos, char cursor, float padding);
        using r_add_cmd_draw_stretch_pic_w_fn = void(__cdecl*)(float x, float y, float w0, float w, float h, float s0, float t0, float s1, float t1, const float* color, Material* material);
        using dvar_register_vec4_fn = dvar_s*(__cdecl*)(const char* name, float x, float y, float z, float w, float min, float max, unsigned int flags, const char* description);
        using dvar_for_each_callback_fn = void(__cdecl*)(dvar_s* dvar, void* userData);
        using dvar_for_each_fn = void(__cdecl*)(dvar_for_each_callback_fn callback, void* userData);
        using cmd_add_command_fn = void*(__cdecl*)(const char* name, void* func, void* nodeStorage);
        using cmd_find_command_fn = void*(__cdecl*)(const char* name);
        using key_string_to_keynum_fn = int(__cdecl*)(int localClientNum, const char* name);
        using key_to_lower_fn = int(__cdecl*)(int key);
        using key_get_command_index_fn = int(__cdecl*)(const char* command);
        using key_set_binding_fn = int(__cdecl*)(int localClientNum, int keynum, int binding, int slot);
        using cbuf_execute_buffer_fn = void(__cdecl*)(int localClientNum, int controllerIndex, int isOutsideCommand, const char* text);
        using sys_get_value_fn = int*(__cdecl*)(int valueIndex);

        struct dvar_info
        {
            std::string name;
            dvar_s* dvar;
        };

        struct console_globals
        {
            float x{};
            float y{};
            float left_x{};
            float font_height{};
            bool may_auto_complete{};
            char auto_complete_choice[64]{};
        };

        struct ingame_console
        {
            char buffer[buffer_size]{};
            int cursor{};
            int font_height{};
            int visible_line_count{};
            int visible_pixel_width{};
            float screen_min[2]{};
            float screen_max[2]{};
            console_globals globals{};
            bool output_visible{};
            int display_line_offset{};
        };

        ingame_console con{};

        std::recursive_mutex s_outputMutex;
        std::deque<std::string> s_output;
        std::string s_pendingLine;

        int history_index = -1;
        std::deque<std::string> history;

        std::string fixed_input;
        std::vector<dvar_info> matches;

        Font_s* s_font{ nullptr };
        Material* s_white{ nullptr };

        dvar_s* con_inputBoxColor{ nullptr };
        dvar_s* con_inputHintBoxColor{ nullptr };
        dvar_s* con_outputBarColor{ nullptr };
        dvar_s* con_outputSliderColor{ nullptr };
        dvar_s* con_outputWindowColor{ nullptr };
        dvar_s* con_inputDvarMatchColor{ nullptr };
        dvar_s* con_inputDvarValueColor{ nullptr };
        dvar_s* con_inputDvarInactiveValueColor{ nullptr };
        dvar_s* con_inputCmdMatchColor{ nullptr };

        float color_white[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
        float color_title[4] = { 1.0f, 0.55f, 0.0f, 1.0f };

        float default_input_box_color[4] = { 0.2f, 0.2f, 0.2f, 0.9f };
        float default_input_hint_box_color[4] = { 0.3f, 0.3f, 0.3f, 1.0f };
        float default_output_bar_color[4] = { 0.5f, 0.5f, 0.5f, 0.6f };
        float default_output_slider_color[4] = { 1.0f, 0.55f, 0.0f, 1.0f };
        float default_output_window_color[4] = { 0.25f, 0.25f, 0.25f, 0.85f };
        float default_input_dvar_match_color[4] = { 1.0f, 1.0f, 0.8f, 1.0f };
        float default_input_dvar_value_color[4] = { 1.0f, 1.0f, 0.8f, 1.0f };
        float default_input_dvar_inactive_value_color[4] = { 0.8f, 0.8f, 0.8f, 1.0f };
        float default_input_cmd_match_color[4] = { 0.80f, 0.80f, 1.0f, 1.0f };

        std::uint8_t s_clearCommandNode[32]{};

        utils::detour s_keyEventDetour;
        utils::detour s_charEventDetour;
        utils::detour s_printMessageDetour;
        utils::detour s_bindDetour;
        utils::detour s_unbindDetour;

        struct custom_bind
        {
            std::string key;
            std::string command;
        };

        std::map<int, custom_bind> s_customBinds;
        bool s_loadingBinds = false;

        template <typename T>
        T dvar_field(const dvar_s* dvar, std::size_t offset)
        {
            T value;
            std::memcpy(&value, reinterpret_cast<const std::uint8_t*>(dvar) + offset, sizeof(T));
            return value;
        }

        int& key_catchers()
        {
            return *reinterpret_cast<int*>(key_catchers_addr);
        }

        bool is_console_open()
        {
            return (key_catchers() & key_catcher_console) != 0;
        }

        bool is_key_down(int key)
        {
            return *reinterpret_cast<const int*>(player_keys_down_addr + player_key_stride * key) != 0;
        }

        float* dvar_color(dvar_s* dvar, float* fallback)
        {
            if (!dvar)
                return fallback;

            return reinterpret_cast<float*>(reinterpret_cast<std::uint8_t*>(dvar) + dvar_current_offset);
        }

        std::string to_lower(std::string text)
        {
            std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            return text;
        }

        bool match_compare(const std::string& input, const std::string& text, bool exact)
        {
            return exact ? text == input : text.find(input) != std::string::npos;
        }

        const char* va(const char* fmt, ...)
        {
            static char buffers[4][1024];
            static int index = 0;
            char* buffer = buffers[index];
            index = (index + 1) & 3;

            va_list ap;
            va_start(ap, fmt);
            vsnprintf_s(buffer, sizeof(buffers[0]), _TRUNCATE, fmt, ap);
            va_end(ap);
            return buffer;
        }

        const char* dvar_value_to_string(const dvar_s* dvar, std::size_t valueOffset)
        {
            const int type = dvar_field<int>(dvar, dvar_type_offset);
            const auto* value = reinterpret_cast<const std::uint8_t*>(dvar) + valueOffset;
            float v[4];
            std::memcpy(v, value, sizeof(v));

            switch (type)
            {
            case dvar_type_bool:
                return *value ? "1" : "0";
            case dvar_type_float:
                return va("%g", v[0]);
            case dvar_type_float_2:
                return va("%g %g", v[0], v[1]);
            case dvar_type_float_3:
            case dvar_type_linear_color_rgb:
            case dvar_type_color_xyz:
                return va("%g %g %g", v[0], v[1], v[2]);
            case dvar_type_float_4:
                return va("%g %g %g %g", v[0], v[1], v[2], v[3]);
            case dvar_type_int:
                return va("%i", *reinterpret_cast<const int*>(value));
            case dvar_type_enum:
            {
                const int index = *reinterpret_cast<const int*>(value);
                const int count = dvar_field<int>(dvar, dvar_domain_offset);
                const auto strings = dvar_field<const char**>(dvar, dvar_domain_offset + 4);
                if (index < 0 || index >= count || !strings || !strings[index])
                    return "";
                return strings[index];
            }
            case dvar_type_string:
            {
                const char* text = *reinterpret_cast<const char* const*>(value);
                return text ? text : "";
            }
            case dvar_type_color:
                return va("%g %g %g %g", value[0] / 255.0f, value[1] / 255.0f, value[2] / 255.0f, value[3] / 255.0f);
            case dvar_type_int64:
                return va("%lli", *reinterpret_cast<const long long*>(value));
            default:
                return "";
            }
        }

        std::string dvar_get_domain(const dvar_s* dvar)
        {
            const int type = dvar_field<int>(dvar, dvar_type_offset);
            const float fmin = dvar_field<float>(dvar, dvar_domain_offset);
            const float fmax = dvar_field<float>(dvar, dvar_domain_offset + 4);
            const int imin = dvar_field<int>(dvar, dvar_domain_offset);
            const int imax = dvar_field<int>(dvar, dvar_domain_offset + 4);

            switch (type)
            {
            case dvar_type_bool:
                return "Domain is 0 or 1";
            case dvar_type_float:
                return va("Domain is any number from %g to %g", fmin, fmax);
            case dvar_type_float_2:
                return va("Domain is any 2D vector with components from %g to %g", fmin, fmax);
            case dvar_type_float_3:
            case dvar_type_linear_color_rgb:
            case dvar_type_color_xyz:
                return va("Domain is any 3D vector with components from %g to %g", fmin, fmax);
            case dvar_type_float_4:
                return va("Domain is any 4D vector with components from %g to %g", fmin, fmax);
            case dvar_type_int:
                return va("Domain is any integer from %i to %i", imin, imax);
            case dvar_type_enum:
            {
                std::string domain = "Domain is one of the following:";
                const auto strings = dvar_field<const char**>(dvar, dvar_domain_offset + 4);
                for (int i = 0; strings && i < imin; ++i)
                    domain += va("\n  %2i: %s", i, strings[i] ? strings[i] : "");
                return domain;
            }
            case dvar_type_string:
                return "Domain is any text";
            case dvar_type_color:
                return "Domain is any 4-component color, in RGBA format";
            case dvar_type_int64:
                return "Domain is any integer";
            default:
                return "";
            }
        }

        int dvar_domain_line_count(const dvar_s* dvar)
        {
            if (dvar_field<int>(dvar, dvar_type_offset) == dvar_type_enum)
                return dvar_field<int>(dvar, dvar_domain_offset) + 1;
            return 1;
        }

        void clear()
        {
            con.buffer[0] = '\0';
            con.cursor = 0;

            fixed_input.clear();
            matches.clear();
        }

        void print_internal(const std::string& data)
        {
            std::lock_guard lock(s_outputMutex);

            if (con.visible_line_count > 0
                && con.display_line_offset == static_cast<int>(s_output.size()) - con.visible_line_count)
            {
                con.display_line_offset++;
            }

            s_output.push_back(data);
            if (s_output.size() > output_max_lines)
            {
                s_output.pop_front();
                if (con.display_line_offset > 0)
                    con.display_line_offset--;
            }
        }

        void print_text(const char* text)
        {
            std::lock_guard lock(s_outputMutex);

            for (const char* p = text; *p; ++p)
            {
                if (*p == '\n')
                {
                    print_internal(s_pendingLine);
                    s_pendingLine.clear();
                }
                else if (*p != '\r')
                {
                    s_pendingLine.push_back(*p);
                }
            }
        }

        void info(const char* fmt, ...)
        {
            char buffer[1024];
            va_list ap;
            va_start(ap, fmt);
            vsnprintf_s(buffer, sizeof(buffer), _TRUNCATE, fmt, ap);
            va_end(ap);
            print_text(buffer);
        }

        void clear_output()
        {
            clear();
            con.display_line_offset = 0;

            {
                std::lock_guard lock(s_outputMutex);
                s_output.clear();
                s_pendingLine.clear();
            }

            history_index = -1;
            history.clear();
        }

        void toggle_console()
        {
            clear();

            con.output_visible = false;
            key_catchers() ^= key_catcher_console;
        }

        void toggle_console_output()
        {
            con.output_visible = !con.output_visible;
        }

        bool ensure_assets()
        {
            if (!s_font)
                s_font = reinterpret_cast<r_register_font_fn>(r_register_font_addr)(console_font_name, 1);
            if (!s_white)
                s_white = reinterpret_cast<material_register_handle_fn>(material_register_handle_addr)("white", 7);

            return s_font && s_white;
        }

        int font_pixel_height()
        {
            return *reinterpret_cast<const int*>(reinterpret_cast<const std::uint8_t*>(s_font) + 4);
        }

        void check_resize()
        {
            const auto* viewportSize = reinterpret_cast<const float*>(screen_placement_addr + screen_placement_viewport_size_offset);

            con.screen_min[0] = 6.0f;
            con.screen_min[1] = 6.0f;
            con.screen_max[0] = viewportSize[0] - 6.0f;
            con.screen_max[1] = viewportSize[1] - 6.0f;

            con.font_height = font_pixel_height();
            if (con.font_height > 0)
            {
                con.visible_line_count = static_cast<int>((con.screen_max[1] - con.screen_min[1] - (con.font_height * 2)) - 24.0f) / con.font_height;
                con.visible_pixel_width = static_cast<int>(((con.screen_max[0] - con.screen_min[0]) - 10.0f) - 18.0f);
            }
            else
            {
                con.visible_line_count = 0;
                con.visible_pixel_width = 0;
            }
        }

        void draw_text(const char* text, int maxChars, float x, float y, const float* color)
        {
            reinterpret_cast<r_add_cmd_draw_text_fn>(r_add_cmd_draw_text_addr)(text, maxChars, s_font, x, y, 1.0f, 1.0f, 0.0f, color, 0);
        }

        void draw_pic(float x, float y, float w, float h, const float* color)
        {
            reinterpret_cast<r_add_cmd_draw_stretch_pic_w_fn>(r_add_cmd_draw_stretch_pic_w_addr)(x, y, 1.0f, w, h, 0.0f, 0.0f, 0.0f, 0.0f, color, s_white);
        }

        void draw_box(const float x, const float y, const float w, const float h, const float* color)
        {
            float dark_color[4];
            dark_color[0] = color[0] * 0.5f;
            dark_color[1] = color[1] * 0.5f;
            dark_color[2] = color[2] * 0.5f;
            dark_color[3] = color[3];

            draw_pic(x, y, w, h, color);
            draw_pic(x, y, 2.0f, h, dark_color);
            draw_pic((x + w) - 2.0f, y, 2.0f, h, dark_color);
            draw_pic(x, y, w, 2.0f, dark_color);
            draw_pic(x, (y + h) - 2.0f, w, 2.0f, dark_color);
        }

        void draw_input_box(const int lines, const float* color)
        {
            draw_box(
                con.globals.x - 6.0f,
                con.globals.y - 6.0f,
                (con.screen_max[0] - con.screen_min[0]) - ((con.globals.x - 6.0f) - con.screen_min[0]),
                (lines * con.globals.font_height) + 12.0f,
                color);
        }

        void draw_input_text_and_over(const char* str, const float* color)
        {
            draw_text(str, 0x7FFFFFFF, con.globals.x, con.globals.y + con.globals.font_height, color);
            con.globals.x = reinterpret_cast<r_text_width_fn>(r_text_width_addr)(0, str, 0, s_font) + con.globals.x + 6.0f;
        }

        float draw_hint_box(const int lines, const float* color, float offset_y = 0.0f)
        {
            const auto h = lines * con.globals.font_height + 12.0f;
            const auto y = con.globals.y - 3.0f + con.globals.font_height + 12.0f + offset_y;
            const auto w = (con.screen_max[0] - con.screen_min[0]) - ((con.globals.x - 6.0f) - con.screen_min[0]);

            draw_box(con.globals.x - 6.0f, y, w, h, color);
            return h;
        }

        void draw_hint_text(const int line, const char* text, const float* color, const float offset_x = 0.0f, const float offset_y = 0.0f)
        {
            const auto y = con.globals.font_height + con.globals.y + (con.globals.font_height * (line + 1)) + 15.0f + offset_y;
            draw_text(text, 0x7FFFFFFF, con.globals.x + offset_x, y, color);
        }

        struct find_matches_context
        {
            const std::string* input;
            std::vector<dvar_info>* suggestions;
            bool exact;
        };

        void __cdecl find_dvar_match(dvar_s* dvar, void* userData)
        {
            auto* context = static_cast<find_matches_context*>(userData);
            if (!dvar || (context->exact && context->suggestions->size() > 1))
                return;

            const char* name = *reinterpret_cast<const char* const*>(dvar);
            if (!name || !*name)
                return;

            if (match_compare(*context->input, to_lower(name), context->exact))
                context->suggestions->push_back({ name, dvar });
        }

        void find_matches(const std::string& rawInput, std::vector<dvar_info>& suggestions, const bool exact)
        {
            const std::string input = to_lower(rawInput);

            find_matches_context context{ &input, &suggestions, exact };
            reinterpret_cast<dvar_for_each_fn>(dvar_for_each_addr)(&find_dvar_match, &context);

            if (exact && suggestions.size() > 1)
                return;

            for (auto* cmd = *reinterpret_cast<cmd_function_s**>(cmd_functions_addr); cmd; cmd = cmd->next)
            {
                if (!cmd->name)
                    continue;

                if (match_compare(input, to_lower(cmd->name), exact))
                    suggestions.push_back({ cmd->name, nullptr });

                if (exact && suggestions.size() > 1)
                    return;
            }
        }

        void draw_input()
        {
            con.globals.font_height = static_cast<float>(font_pixel_height());
            con.globals.x = con.screen_min[0] + 6.0f;
            con.globals.y = con.screen_min[1] + 6.0f;
            con.globals.left_x = con.screen_min[0] + 6.0f;

            draw_input_box(1, dvar_color(con_inputBoxColor, default_input_box_color));
            draw_input_text_and_over(console_title, color_title);

            con.globals.left_x = con.globals.x;
            con.globals.auto_complete_choice[0] = 0;

            reinterpret_cast<r_add_cmd_draw_text_with_cursor_fn>(r_add_cmd_draw_text_with_cursor_addr)(con.buffer, 0x7FFFFFFF, s_font,
                con.globals.x, con.globals.y + con.globals.font_height, 1.0f, 1.0f, 1.0f, 0.0f, color_white, 0, con.cursor, '|', 0.0f);

            const auto input = con.buffer[1] && (con.buffer[0] == '/' || con.buffer[0] == '\\')
                ? std::string(con.buffer).substr(1)
                : std::string(con.buffer);

            if (input.empty())
                return;

            if (input != fixed_input)
            {
                matches.clear();

                const auto space = input.find(' ');
                if (space != std::string::npos)
                    find_matches(input.substr(0, space), matches, true);
                else
                    find_matches(input, matches, false);

                fixed_input = input;
            }

            float* const hintBoxColor = dvar_color(con_inputHintBoxColor, default_input_hint_box_color);
            float* const dvarMatchColor = dvar_color(con_inputDvarMatchColor, default_input_dvar_match_color);
            float* const dvarValueColor = dvar_color(con_inputDvarValueColor, default_input_dvar_value_color);
            float* const dvarInactiveValueColor = dvar_color(con_inputDvarInactiveValueColor, default_input_dvar_inactive_value_color);
            float* const cmdMatchColor = dvar_color(con_inputCmdMatchColor, default_input_cmd_match_color);

            con.globals.may_auto_complete = false;
            if (matches.size() > max_shown_matches)
            {
                draw_hint_box(1, hintBoxColor);
                draw_hint_text(0, va("%i matches (too many to show here, press shift+tilde to open full console, press tab to print them all)",
                    static_cast<int>(matches.size())), dvarMatchColor);
            }
            else if (matches.size() == 1)
            {
                dvar_s* const dvar = matches[0].dvar;
                const auto line_count = dvar ? 3 : 1;

                const auto height = draw_hint_box(line_count, hintBoxColor);
                draw_hint_text(0, matches[0].name.data(), dvar ? dvarMatchColor : cmdMatchColor);

                if (dvar)
                {
                    const auto offset = (con.screen_max[0] - con.globals.x) / 4.f;
                    const char* description = dvar_field<const char*>(dvar, dvar_description_offset);

                    draw_hint_text(0, dvar_value_to_string(dvar, dvar_current_offset), dvarValueColor, offset);
                    draw_hint_text(1, "  default", dvarInactiveValueColor);
                    draw_hint_text(1, dvar_value_to_string(dvar, dvar_reset_offset), dvarInactiveValueColor, offset);
                    draw_hint_text(2, description ? description : "", color_white, 0);

                    const auto offset_y = height + 3.f;
                    draw_hint_box(dvar_domain_line_count(dvar), hintBoxColor, offset_y);
                    draw_hint_text(0, dvar_get_domain(dvar).data(), cmdMatchColor, 0, offset_y);
                }

                strncpy_s(con.globals.auto_complete_choice, matches[0].name.data(), _TRUNCATE);
                con.globals.may_auto_complete = true;
            }
            else if (matches.size() > 1)
            {
                draw_hint_box(static_cast<int>(matches.size()), hintBoxColor);

                const auto offset = (con.screen_max[0] - con.globals.x) / 4.f;

                for (std::size_t i = 0; i < matches.size(); i++)
                {
                    dvar_s* const dvar = matches[i].dvar;

                    draw_hint_text(static_cast<int>(i), matches[i].name.data(), dvar ? dvarMatchColor : cmdMatchColor);

                    if (dvar)
                    {
                        const char* description = dvar_field<const char*>(dvar, dvar_description_offset);

                        draw_hint_text(static_cast<int>(i), dvar_value_to_string(dvar, dvar_current_offset), dvarValueColor, offset);
                        draw_hint_text(static_cast<int>(i), description ? description : "", dvarValueColor, offset * 1.5f);
                    }
                }

                strncpy_s(con.globals.auto_complete_choice, matches[0].name.data(), _TRUNCATE);
                con.globals.may_auto_complete = true;
            }
        }

        void draw_output_scrollbar(const float x, float y, const float width, const float height)
        {
            const auto bar_x = (x + width) - 10.0f;
            draw_box(bar_x, y, 10.0f, height, dvar_color(con_outputBarColor, default_output_bar_color));

            auto slider_height = height;
            const auto output_size = static_cast<int>(s_output.size());
            if (output_size > con.visible_line_count)
            {
                const auto percentage = static_cast<float>(con.visible_line_count) / output_size;
                slider_height *= percentage;

                const auto remaining_space = height - slider_height;
                const auto percentage_above = static_cast<float>(con.display_line_offset) / (output_size - con.visible_line_count);

                y = y + (remaining_space * percentage_above);
            }

            draw_box(bar_x, y, 10.0f, slider_height, dvar_color(con_outputSliderColor, default_output_slider_color));
        }

        void draw_output_text(const float x, float y)
        {
            const auto output_size = static_cast<int>(s_output.size());
            const auto offset = output_size >= con.visible_line_count
                ? 0.0f
                : static_cast<float>(con.font_height * (con.visible_line_count - output_size));

            for (auto i = 0; i < con.visible_line_count; i++)
            {
                y = con.font_height + y;

                const auto index = i + con.display_line_offset;
                if (index >= output_size)
                    break;

                draw_text(s_output[index].data(), 0x7FFF, x, y + offset, color_white);
            }
        }

        void draw_output_window()
        {
            std::lock_guard lock(s_outputMutex);

            draw_box(con.screen_min[0], con.screen_min[1] + 32.0f, con.screen_max[0] - con.screen_min[0],
                (con.screen_max[1] - con.screen_min[1]) - 32.0f, dvar_color(con_outputWindowColor, default_output_window_color));

            const auto x = con.screen_min[0] + 6.0f;
            const auto y = (con.screen_min[1] + 32.0f) + 6.0f;
            const auto width = (con.screen_max[0] - con.screen_min[0]) - 12.0f;
            const auto height = ((con.screen_max[1] - con.screen_min[1]) - 32.0f) - 12.0f;

            draw_text(console_version, 0x7FFFFFFF, x, ((height - 16.0f) + y) + con.font_height, color_title);

            draw_output_scrollbar(x, y, width, height);
            draw_output_text(x, y);
        }

        void draw_console()
        {
            if (!is_console_open() || !*reinterpret_cast<const std::uint8_t*>(r_frame_active_addr))
                return;

            if (!ensure_assets())
                return;

            check_resize();
            if (con.font_height <= 0)
                return;

            int& sortKey = *reinterpret_cast<int*>(*reinterpret_cast<std::uintptr_t*>(r_draw_sort_state_ptr_addr) + r_draw_sort_key_offset);
            sortKey += r_draw_sort_key_ui_bias;

            if (con.output_visible)
                draw_output_window();

            draw_input();

            sortKey -= r_draw_sort_key_ui_bias;
        }

        std::string get_clipboard_data()
        {
            std::string data;
            if (!OpenClipboard(nullptr))
                return data;

            if (const HANDLE handle = GetClipboardData(CF_TEXT))
            {
                if (const auto* text = static_cast<const char*>(GlobalLock(handle)))
                {
                    data = text;
                    GlobalUnlock(handle);
                }
            }

            CloseClipboard();
            return data;
        }

        void insert_char(int key)
        {
            const auto length = static_cast<int>(std::strlen(con.buffer));
            if (length >= static_cast<int>(buffer_size) - 1)
                return;

            std::memmove(con.buffer + con.cursor + 1, con.buffer + con.cursor, length + 1 - con.cursor);
            con.buffer[con.cursor] = static_cast<char>(key);
            con.cursor++;
        }

        void console_char_event(const int key)
        {
            if (key == k_grave || key == k_tilde || key == '|' || key == '\\' || key > 127)
                return;

            if (key == k_tab)
            {
                if (con.globals.may_auto_complete)
                {
                    const auto first_char = con.buffer[0];

                    clear();

                    if (first_char == '\\' || first_char == '/')
                    {
                        con.buffer[0] = first_char;
                        con.buffer[1] = '\0';
                    }

                    strncat_s(con.buffer, con.globals.auto_complete_choice, _TRUNCATE);
                    con.cursor = static_cast<int>(std::strlen(con.buffer));

                    if (con.cursor < static_cast<int>(buffer_size) - 1)
                    {
                        con.buffer[con.cursor++] = ' ';
                        con.buffer[con.cursor] = '\0';
                    }
                }
                return;
            }

            if (key == 'v' - 'a' + 1)
            {
                const auto clipboard = get_clipboard_data();
                for (const char c : clipboard)
                {
                    if (c >= 32 && c <= 126)
                        insert_char(c);
                }
                return;
            }

            if (key == 'c' - 'a' + 1)
            {
                clear_output();
                return;
            }

            if (key == 'h' - 'a' + 1)
            {
                if (con.cursor > 0)
                {
                    std::memmove(con.buffer + con.cursor - 1, con.buffer + con.cursor, std::strlen(con.buffer) + 1 - con.cursor);
                    con.cursor--;
                }
                return;
            }

            if (key < 32)
                return;

            insert_char(key);
        }

        bool console_key_event(const int key, const int down)
        {
            if (key == k_grave || key == k_tilde)
            {
                if (!down)
                    return false;

                if (is_key_down(k_shift))
                {
                    if (!is_console_open())
                        toggle_console();

                    toggle_console_output();
                    return false;
                }

                toggle_console();
                return false;
            }

            if (!is_console_open())
                return true;

            if (!down)
                return true;

            if (key == k_escape)
            {
                toggle_console();
                return false;
            }

            if (key == k_uparrow)
            {
                if (++history_index >= static_cast<int>(history.size()))
                    history_index = static_cast<int>(history.size()) - 1;

                clear();

                if (history_index != -1)
                {
                    strncpy_s(con.buffer, history.at(history_index).c_str(), _TRUNCATE);
                    con.cursor = static_cast<int>(std::strlen(con.buffer));
                }
            }
            else if (key == k_downarrow)
            {
                if (--history_index < -1)
                    history_index = -1;

                clear();

                if (history_index != -1)
                {
                    strncpy_s(con.buffer, history.at(history_index).c_str(), _TRUNCATE);
                    con.cursor = static_cast<int>(std::strlen(con.buffer));
                }
            }

            if (key == k_rightarrow)
            {
                if (con.cursor < static_cast<int>(std::strlen(con.buffer)))
                    con.cursor++;
                return false;
            }

            if (key == k_leftarrow)
            {
                if (con.cursor > 0)
                    con.cursor--;
                return false;
            }

            {
                std::lock_guard lock(s_outputMutex);
                const auto output_size = static_cast<int>(s_output.size());

                if (key == k_mwheelup || key == k_pgup)
                {
                    if (output_size > con.visible_line_count && con.display_line_offset > 0)
                        con.display_line_offset--;
                }
                else if (key == k_mwheeldown || key == k_pgdn)
                {
                    if (output_size > con.visible_line_count && con.display_line_offset < output_size - con.visible_line_count)
                        con.display_line_offset++;
                }
            }

            if (key == k_enter || key == k_kp_enter)
            {
                Cbuf_AddText(0, va("%s \n", fixed_input.data()));

                if (history_index != -1)
                {
                    const auto itr = history.begin() + history_index;
                    if (*itr == con.buffer)
                        history.erase(itr);
                }

                history.push_front(con.buffer);

                info("]%s\n", con.buffer);

                if (history.size() > history_max)
                    history.erase(history.begin() + history_max);

                history_index = -1;

                clear();
            }

            if (key == k_tab && std::strlen(con.buffer) >= 2 && matches.size() > max_shown_matches)
            {
                info("]%s\n", con.buffer);
                for (const auto& match : matches)
                    info("\t%s\n", match.name.data());
            }

            return true;
        }

        int cmd_argc()
        {
            const int* const args = reinterpret_cast<sys_get_value_fn>(sys_get_value_addr)(cmd_args_value_index);
            return args[args[0] + cmd_args_argc_offset];
        }

        const char* cmd_argv(int index)
        {
            const int* const args = reinterpret_cast<sys_get_value_fn>(sys_get_value_addr)(cmd_args_value_index);
            if (index >= args[args[0] + cmd_args_argc_offset])
                return "";
            const char* const* const argv = reinterpret_cast<const char* const*>(args[args[0] + cmd_args_argv_offset]);
            return argv[index] ? argv[index] : "";
        }

        int bind_keynum(const char* name)
        {
            const int keynum = reinterpret_cast<key_string_to_keynum_fn>(key_string_to_keynum_addr)(0, name);
            if (keynum < 0)
                return -1;
            const int lowered = reinterpret_cast<key_to_lower_fn>(key_to_lower_addr)(keynum);
            return lowered >= 0 && lowered < key_count ? lowered : -1;
        }

        bool is_bind_line(const std::string& line)
        {
            const std::size_t start = line.find_first_not_of(" \t");
            if (start == std::string::npos)
                return false;
            const std::size_t end = line.find_first_of(" \t\r", start);
            const std::string word = to_lower(line.substr(start, end == std::string::npos ? std::string::npos : end - start));
            return word == "bind" || word == "unbind";
        }

        std::string quote_bind_command(const std::string& command)
        {
            std::string quoted = "\"";
            for (const char c : command)
                quoted += c == '"' ? '\'' : c;
            quoted += '"';
            return quoted;
        }

        void save_custom_binds()
        {
            if (s_loadingBinds)
                return;

            std::string existing;
            filesystem::read_file(binds_config_path, &existing);

            std::string text;
            std::size_t pos = 0;
            while (pos < existing.size())
            {
                std::size_t next = existing.find('\n', pos);
                if (next == std::string::npos)
                    next = existing.size();
                const std::string line = existing.substr(pos, next - pos);
                if (!is_bind_line(line))
                {
                    text += line;
                    text += '\n';
                }
                pos = next + 1;
            }

            for (const auto& [keynum, bind] : s_customBinds)
                text += "bind " + bind.key + " " + quote_bind_command(bind.command) + "\n";

            if (!filesystem::write_file(binds_config_path, text, false))
                info("failed to write %s\n", binds_config_path);
        }

        void load_custom_binds()
        {
            std::string text;
            if (!filesystem::read_file(binds_config_path, &text))
                return;

            s_loadingBinds = true;
            reinterpret_cast<cbuf_execute_buffer_fn>(cbuf_execute_buffer_addr)(0, 0, 0, text.c_str());
            s_loadingBinds = false;
            diag_log(__FUNCTION__ " loaded '%s', %zu custom binds\n", binds_config_path, s_customBinds.size());
        }

        void __cdecl key_bind_hook()
        {
            const int argc = cmd_argc();
            const int keynum = argc >= 2 ? bind_keynum(cmd_argv(1)) : -1;
            if (keynum < 0)
            {
                s_bindDetour.invoke<void>();
                return;
            }

            if (argc == 2)
            {
                const auto it = s_customBinds.find(keynum);
                if (it != s_customBinds.end())
                    info("\"%s\" = \"%s\"\n", it->second.key.c_str(), it->second.command.c_str());
                else
                    s_bindDetour.invoke<void>();
                return;
            }

            if (argc == 3 && reinterpret_cast<key_get_command_index_fn>(key_get_command_index_addr)(cmd_argv(2)) != 0)
            {
                if (s_customBinds.find(keynum) != s_customBinds.end())
                {
                    info("\"%s\" has a custom bind, unbind it first\n", cmd_argv(1));
                    return;
                }
                s_bindDetour.invoke<void>();
                return;
            }

            std::string command;
            for (int i = 2; i < argc; ++i)
            {
                if (i > 2)
                    command += ' ';
                command += cmd_argv(i);
            }

            s_customBinds[keynum] = custom_bind{ to_lower(cmd_argv(1)), command };
            reinterpret_cast<key_set_binding_fn>(key_set_binding_addr)(0, keynum, 0, 0);
            save_custom_binds();
        }

        void __cdecl key_unbind_hook()
        {
            s_unbindDetour.invoke<void>();

            if (cmd_argc() != 2)
                return;

            const int keynum = bind_keynum(cmd_argv(1));
            if (keynum >= 0 && s_customBinds.erase(keynum) != 0)
                save_custom_binds();
        }

        void run_custom_bind(int key, int down)
        {
            if (!down || key < 0 || key >= key_count || is_key_down(key) || (key_catchers() & key_catchers_blocking_binds) != 0)
                return;

            const auto it = s_customBinds.find(key);
            if (it == s_customBinds.end())
                return;

            reinterpret_cast<key_set_binding_fn>(key_set_binding_addr)(0, key, 0, 0);
            Cbuf_AddText(0, va("%s\n", it->second.command.c_str()));
        }

        char __cdecl cl_key_event_hook(int localClientNum, int key, int down, unsigned int time)
        {
            if (!console_key_event(key, down))
                return 0;

            run_custom_bind(key, down);

            return s_keyEventDetour.invoke<char>(localClientNum, key, down, time);
        }

        void __cdecl cl_char_event_hook(int localClientNum, int key)
        {
            if (is_console_open())
            {
                console_char_event(key);
                return;
            }

            s_charEventDetour.invoke<void>(localClientNum, key);
        }

        void __cdecl com_print_message_hook(int channel, const char* msg, int error)
        {
            if (msg && channel != 8 && channel < 46)
                print_text(msg);

            s_printMessageDetour.invoke<void>(channel, msg, error);
        }

        void __cdecl clear_command()
        {
            clear_output();
        }

        void register_dvars()
        {
            const auto register_vec4 = reinterpret_cast<dvar_register_vec4_fn>(dvar_register_vec4_addr);

            con_inputBoxColor = register_vec4("con_inputBoxColor", 0.2f, 0.2f, 0.2f, 0.9f, 0.0f, 1.0f, DVAR_ARCHIVE, "color of console input box");
            con_inputHintBoxColor = register_vec4("con_inputHintBoxColor", 0.3f, 0.3f, 0.3f, 1.0f, 0.0f, 1.0f, DVAR_ARCHIVE, "color of console input hint box");
            con_outputBarColor = register_vec4("con_outputBarColor", 0.5f, 0.5f, 0.5f, 0.6f, 0.0f, 1.0f, DVAR_ARCHIVE, "color of console output bar");
            con_outputSliderColor = register_vec4("con_outputSliderColor", 1.0f, 0.55f, 0.0f, 1.0f, 0.0f, 1.0f, DVAR_ARCHIVE, "color of console output slider");
            con_outputWindowColor = register_vec4("con_outputWindowColor", 0.25f, 0.25f, 0.25f, 0.85f, 0.0f, 1.0f, DVAR_ARCHIVE, "color of console output window");
            con_inputDvarMatchColor = register_vec4("con_inputDvarMatchColor", 1.0f, 1.0f, 0.8f, 1.0f, 0.0f, 1.0f, DVAR_ARCHIVE, "color of console matched dvar");
            con_inputDvarValueColor = register_vec4("con_inputDvarValueColor", 1.0f, 1.0f, 0.8f, 1.0f, 0.0f, 1.0f, DVAR_ARCHIVE, "color of console matched dvar value");
            con_inputDvarInactiveValueColor = register_vec4("con_inputDvarInactiveValueColor", 0.8f, 0.8f, 0.8f, 1.0f, 0.0f, 1.0f, DVAR_ARCHIVE, "color of console inactive dvar value");
            con_inputCmdMatchColor = register_vec4("con_inputCmdMatchColor", 0.80f, 0.80f, 1.0f, 1.0f, 0.0f, 1.0f, DVAR_ARCHIVE, "color of console matched command");
        }

        constexpr std::uintptr_t dvar_can_change_flags_addr = 0x748720;
        constexpr std::uintptr_t dvar_can_change_allow_addr = 0x74871C;
        constexpr std::uintptr_t dvar_can_change_resume_addr = 0x748725;

        constexpr std::uintptr_t cheat_gate_call_addrs[] =
        {
            0x606809,
            0x4E21B6,
            0x4E2264,
            0x4E22FC,
            0x6F149A,
            0x465A7D,
        };

        std::vector<std::uintptr_t> s_unlockPatches;

        __declspec(naked) void dvar_can_change_value_stub()
        {
            __asm
            {
                cmp dword ptr [esp + 18h], 1
                je allow

                mov eax, [esi + 0Ch]
                test al, 40h
                jmp dvar_can_change_resume_addr

            allow:
                jmp dvar_can_change_allow_addr
            }
        }

        void apply_console_unlocks()
        {
            const auto relative = static_cast<std::int32_t>(reinterpret_cast<std::uintptr_t>(&dvar_can_change_value_stub) - (dvar_can_change_flags_addr + 5));
            std::vector<std::uint8_t> jump(5);
            jump[0] = 0xE9;
            std::memcpy(&jump[1], &relative, sizeof(relative));
            utils::hook::set(dvar_can_change_flags_addr, std::move(jump));
            s_unlockPatches.push_back(dvar_can_change_flags_addr);

            for (const std::uintptr_t address : cheat_gate_call_addrs)
            {
                utils::hook::set(address, std::vector<std::uint8_t>{ 0xB0, 0x01, 0x90, 0x90, 0x90 });
                s_unlockPatches.push_back(address);
            }
        }
    }

    class component final : public component_interface
    {
    public:
        void post_startup() override
        {
            const bool printOk = s_printMessageDetour.attach(reinterpret_cast<void*>(com_print_message_addr), reinterpret_cast<void*>(&com_print_message_hook));
            const bool keyOk = s_keyEventDetour.attach(reinterpret_cast<void*>(cl_key_event_addr), reinterpret_cast<void*>(&cl_key_event_hook));
            const bool charOk = s_charEventDetour.attach(reinterpret_cast<void*>(cl_char_event_addr), reinterpret_cast<void*>(&cl_char_event_hook));
            const bool bindOk = s_bindDetour.attach(reinterpret_cast<void*>(key_bind_f_addr), reinterpret_cast<void*>(&key_bind_hook));
            const bool unbindOk = s_unbindDetour.attach(reinterpret_cast<void*>(key_unbind_f_addr), reinterpret_cast<void*>(&key_unbind_hook));
            diag_log(__FUNCTION__ " game_console: Com_PrintMessage %s, CL_KeyEvent %s, CL_CharEvent %s, Key_Bind_f %s, Key_Unbind_f %s\n",
                printOk ? "ok" : "FAILED", keyOk ? "ok" : "FAILED", charOk ? "ok" : "FAILED", bindOk ? "ok" : "FAILED", unbindOk ? "ok" : "FAILED");

            scheduler::loop(draw_console, scheduler::pipeline::renderer);

            apply_console_unlocks();

            scheduler::once([]()
            {
                register_dvars();

                const auto find = reinterpret_cast<cmd_find_command_fn>(cmd_find_command_addr);
                const auto add = reinterpret_cast<cmd_add_command_fn>(cmd_add_command_addr);
                if (!find("clear"))
                    add("clear", reinterpret_cast<void*>(&clear_command), s_clearCommandNode);

                load_custom_binds();
            }, scheduler::pipeline::main);
        }

        void pre_shutdown() override
        {
            s_unbindDetour.detach();
            s_bindDetour.detach();
            s_charEventDetour.detach();
            s_keyEventDetour.detach();
            s_printMessageDetour.detach();

            for (auto it = s_unlockPatches.rbegin(); it != s_unlockPatches.rend(); ++it)
                utils::hook::restore(*it);
            s_unlockPatches.clear();
        }
    };
}

REGISTER_COMPONENT(game_console::component)
