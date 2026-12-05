#include "pch.h"
#include "game_console.h"
#include "assets.h"
#include "cfg.h"
#include "dvar_names.h"
#include "game.h"
#include "patch.h"
#include "saturn.h"

#include <algorithm>
#include <cctype>
#include <cfloat>
#include <climits>
#include <cstdio>
#include <cstring>
#include <deque>
#include <fstream>
#include <mutex>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <vector>

// Port of h1-mod's game_console. BO7 build 29269900 equivalents (the ones Saturn's port of the same console used):
//   cls 0xe118f00: renderer started byte +2, realtime (ms) +0x114, console font +0x120 (pixelHeight at +8), white
//                  material +0x138, screen width / height (int) +0x148 / +0x14c
//   R_AddCmdDrawText 0x2a786a0 (text, maxChars, font, x, y, xScale, yScale, color, style): no rotation argument
//   R_AddCmdDrawStretchPic 0x2a76970 (x, y, w, h, s0, t0, s1, t1, color, material)
//   R_TextWidth 0x845e7f0 (text, maxChars (0 = all), font)
//   keyCatchers 0xe23e894 + localClient * 0x1c0 (1 = console; CL_CharEvent 0x2d8ec60 drops chars while it is set)
//   CL_KeyEvent 0x2d8f390 (localClient, key, down, time, int, int, pointer, byte, byte): the mouse path stores the
//                  pointer (7th), so all nine go on to the game; CL_CharEvent 0x2d8ec60 (localClient, char)
//   Key_IsDown 0x2d9f9d0 (localClient, key); key numbers from the keynames table 0xb612250 (TAB 9, ENTER 13, ` 96,
//                  ~ 126, BACKSPACE 127, UPARROW 132, DOWNARROW 133, LEFTARROW 134, RIGHTARROW 135, LSHIFT 140,
//                  RSHIFT 141, PGDN 150, PGUP 151, MWHEELDOWN 192, MWHEELUP 193)
//   cmd_functions 0x12f15970 (next +0, name +8), Dvar_ValueToString 0xa914c90 (dvar, value*): current +0x28,
//                  reset +0x48
//   dvar_t: hash +0, flags +0x10, type +0x15, domain +0x18 (float / vec: min, max floats; int, uint: min, max
//                  32-bit; int64, uint64: min +0x18, max +0x20; enum: string count +0x18, strings +0x20), current
//                  +0x28, latched +0x38, reset +0x48. Types (Dvar_ValueToString's switch): 0 bool, 1 float, 2-4
//                  vec2-4, 5 int, 6 uint, 7 int64, 8 uint64, 9 enum, 10 string, 11 color, 12 vec3 color, 13 / 14 hash.
//                  No names or descriptions: Dvar_RegisterNew (0xa910da0) drops them; they come from redux\dvars.txt.
//                  Setting: the text is parsed by type into a DvarValue for Dvar_SetVariant 0xa913900 (dvar, value*,
//                  source, 0); the game's own Dvar_Command 0x9f663f0 doesn't find them by name.
//   0x86a0db0: per-frame 2D draw (no arguments), the console is drawn before it
// Commands run the way the Lua Engine.exec (0x8e12ed0) runs them: Cmd_TokenizeString 0x9f65960 (text); argc / argv
// in the CmdArgs at 0x12f15a90 (nesting +0, argc[n] +0x44, argv[n] +0x68); a command in the list is called
// (cmd_function_s function +0x10, no arguments), then Cmd_EndTokenizedString 0x9f64400 unless 0x9f65b00 says it has
// already ended; otherwise Dvar_Command 0x9f663f0 (controller, 0) sets or prints a dvar, then the tokenize ends.
// Commands whose function is the server forwarder 0x9f63e30 go through 0x76b6ba0 instead, which queues the .rdata
// string "xpartydisbandafterround\n" at 0xb56d7e0: the command is written over it for the call (Saturn's way). That
// path alone didn't run anything in the menus (2026-10-26).

namespace game_console
{
    namespace
    {
        constexpr uintptr_t rva_cls = 0xe118f00;
        constexpr uintptr_t rva_draw_text = 0x2a786a0;
        constexpr uintptr_t rva_draw_stretch_pic = 0x2a76970;
        constexpr uintptr_t rva_text_width = 0x845e7f0;
        constexpr uintptr_t rva_key_catchers = 0xe23e894;
        constexpr uintptr_t rva_key_event = 0x2d8f390;
        constexpr uintptr_t rva_char_event = 0x2d8ec60;
        constexpr uintptr_t rva_key_is_down = 0x2d9f9d0;
        constexpr uintptr_t rva_cmd_functions = 0x12f15970;
        constexpr uintptr_t rva_dvar_value_to_string = 0xa914c90;
        constexpr uintptr_t rva_dvar_find = 0xa90f840;
        constexpr uintptr_t rva_draw_2d = 0x86a0db0;
        constexpr uintptr_t rva_cmd_text = 0xb56d7e0;
        constexpr uintptr_t rva_exec_cmd_text = 0x76b6ba0;
        constexpr uintptr_t rva_cmd_tokenize = 0x9f65960;
        constexpr uintptr_t rva_cmd_end_tokenize = 0x9f64400;
        constexpr uintptr_t rva_cmd_tokenize_ended = 0x9f65b00;
        constexpr uintptr_t rva_dvar_command = 0x9f663f0;
        constexpr uintptr_t rva_cmd_server_forward = 0x9f63e30;
        constexpr uintptr_t rva_cmd_args = 0x12f15a90;

        constexpr uint8_t expect_key_event[] = {0x44, 0x89, 0x4C, 0x24, 0x20, 0x44, 0x88, 0x44, 0x24, 0x18};
        constexpr uint8_t expect_char_event[] = {0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10};
        constexpr uint8_t expect_draw_2d[] = {0x48, 0x83, 0xEC, 0x28, 0xE8};
        constexpr char cmd_text_original[] = "xpartydisbandafterround\n";

        enum key_num : int
        {
            K_TAB = 9,
            K_ENTER = 13,
            K_GRAVE = 96,
            K_TILDE = 126,
            K_UPARROW = 132,
            K_DOWNARROW = 133,
            K_LEFTARROW = 134,
            K_RIGHTARROW = 135,
            K_LSHIFT = 140,
            K_RSHIFT = 141,
            K_PGDN = 150,
            K_PGUP = 151,
            K_MWHEELDOWN = 192,
            K_MWHEELUP = 193,
        };

        struct cmd_function_s
        {
            cmd_function_s* next;
            const char* name;
            void (*function)();
        };

        using draw_text_t = void (*)(const char*, int, void*, float, float, float, float, const float*, int);
        using draw_stretch_pic_t = void (*)(float, float, float, float, float, float, float, float, const float*, void*);
        using text_width_t = int (*)(const char*, int, void*);
        using key_is_down_t = bool (*)(int, uint8_t);
        using dvar_value_to_string_t = const char* (*)(void*, const void*);
        using key_event_t = void (*)(int, uint8_t, uint8_t, uint32_t, int, int, void*, uint8_t, uint8_t);
        using char_event_t = void (*)(int, int);
        using draw_2d_t = void (*)();

        key_event_t g_key_event = nullptr;
        char_event_t g_char_event = nullptr;
        draw_2d_t g_draw_2d = nullptr;

        struct console_globals
        {
            float x{};
            float y{};
            float left_x{};
            float font_height{};
            bool may_auto_complete{};
            char auto_complete_choice[64]{};
            int info_line_count{};
        };

        using output_queue = std::deque<std::string>;

        struct ingame_console
        {
            char buffer[256]{};
            int cursor{};
            int font_height{};
            int visible_line_count{};
            int visible_pixel_width{};
            float screen_min[2]{}; // left & top
            float screen_max[2]{}; // right & bottom
            console_globals globals{};
            bool output_visible{};
            int display_line_offset{};
            int line_count{};
            output_queue output{};
            std::recursive_mutex output_mutex{};
        };

        ingame_console con{};

        std::int32_t history_index = -1;
        std::deque<std::string> history{};

        struct match
        {
            std::string name;
            void* dvar; // the dvar this name hashes to, or nullptr for a command
        };

        std::string fixed_input{};
        std::vector<match> matches{};

        // The input line, matches and history: drawn each frame, changed by key events (maybe another thread). Taken
        // before con.output_mutex wherever both are.
        std::recursive_mutex input_mutex;

        float color_white[4] = {1.0f, 1.0f, 1.0f, 1.0f};
        float color_title[4] = {0.3f, 0.7f, 0.3f, 1.0f};

        // h1-mod's con_* color dvars, at their defaults.
        float con_input_box_color[4] = {0.2f, 0.2f, 0.2f, 0.9f};
        float con_input_hint_box_color[4] = {0.3f, 0.3f, 0.3f, 1.0f};
        float con_output_bar_color[4] = {0.5f, 0.5f, 0.5f, 0.6f};
        float con_output_slider_color[4] = {0.3f, 0.7f, 0.3f, 1.0f};
        float con_output_window_color[4] = {0.25f, 0.25f, 0.25f, 0.85f};
        float con_input_dvar_match_color[4] = {1.0f, 1.0f, 0.8f, 1.0f};
        float con_input_dvar_value_color[4] = {1.0f, 1.0f, 0.8f, 1.0f};
        float con_input_dvar_inactive_value_color[4] = {0.8f, 0.8f, 0.8f, 1.0f};
        float con_input_cmd_match_color[4] = {0.80f, 0.80f, 1.0f, 1.0f};

        unsigned char* cls()
        {
            return game::base + rva_cls;
        }

        void* console_font()
        {
            return *reinterpret_cast<void**>(cls() + 0x120);
        }

        void* material_white()
        {
            return *reinterpret_cast<void**>(cls() + 0x138);
        }

        int font_pixel_height(void* font)
        {
            return *reinterpret_cast<int*>(static_cast<unsigned char*>(font) + 8);
        }

        int* key_catchers(int local_client_num)
        {
            return reinterpret_cast<int*>(game::base + rva_key_catchers + local_client_num * 0x1c0);
        }

        void draw_text(const char* text, int max_chars, void* font, float x, float y, const float* color)
        {
            reinterpret_cast<draw_text_t>(game::base + rva_draw_text)(text, max_chars, font, x, y, 1.0f, 1.0f, color, 0);
        }

        void draw_stretch_pic(float x, float y, float w, float h, const float* color)
        {
            reinterpret_cast<draw_stretch_pic_t>(game::base + rva_draw_stretch_pic)(x, y, w, h, 0.0f, 0.0f, 0.0f, 0.0f,
                                                                                   color, material_white());
        }

        int text_width(const char* text, int max_chars, void* font)
        {
            return reinterpret_cast<text_width_t>(game::base + rva_text_width)(text, max_chars, font);
        }

        bool key_is_down(int local_client_num, int key)
        {
            return reinterpret_cast<key_is_down_t>(game::base + rva_key_is_down)(local_client_num,
                                                                                static_cast<uint8_t>(key));
        }

        void* find_dvar(const std::string& name)
        {
            return patch::spoof<void*>(game::base + rva_dvar_find, dvar_names::hash(name.c_str()));
        }

        const char* dvar_value_to_string(void* dvar, size_t value_offset)
        {
            return reinterpret_cast<dvar_value_to_string_t>(game::base + rva_dvar_value_to_string)(
                dvar, static_cast<unsigned char*>(dvar) + value_offset);
        }

        // The domain, as h1-mod's dvars::dvar_get_domain words it, one entry per line.
        std::vector<std::string> dvar_domain(void* dvar)
        {
            const auto* d = static_cast<const unsigned char*>(dvar);
            const auto f = [d](size_t o) { return *reinterpret_cast<const float*>(d + o); };
            const auto i32 = [d](size_t o) { return *reinterpret_cast<const int*>(d + o); };
            const auto u32 = [d](size_t o) { return *reinterpret_cast<const unsigned*>(d + o); };
            const auto i64 = [d](size_t o) { return *reinterpret_cast<const long long*>(d + o); };
            const auto u64 = [d](size_t o) { return *reinterpret_cast<const unsigned long long*>(d + o); };
            char text[256];

            const auto float_range = [&](const char* what) {
                const float min = f(0x18), max = f(0x1c);
                if (min == -FLT_MAX && max == FLT_MAX)
                    sprintf_s(text, "Domain is any %s", what);
                else if (min == -FLT_MAX)
                    sprintf_s(text, "Domain is any %s %g or smaller", what, max);
                else if (max == FLT_MAX)
                    sprintf_s(text, "Domain is any %s %g or bigger", what, min);
                else
                    sprintf_s(text, "Domain is any %s from %g to %g", what, min, max);
                return std::vector<std::string>{text};
            };

            switch (d[0x15])
            {
            case 0:
                return {"Domain is 0 or 1"};
            case 1:
                return float_range("number");
            case 2:
                return float_range("2D vector with components");
            case 3:
                return float_range("3D vector with components");
            case 4:
                return float_range("4D vector with components");
            case 5:
                if (i32(0x18) == INT_MIN && i32(0x1c) == INT_MAX)
                    sprintf_s(text, "Domain is any integer");
                else if (i32(0x18) == INT_MIN)
                    sprintf_s(text, "Domain is any integer %i or smaller", i32(0x1c));
                else if (i32(0x1c) == INT_MAX)
                    sprintf_s(text, "Domain is any integer %i or bigger", i32(0x18));
                else
                    sprintf_s(text, "Domain is any integer from %i to %i", i32(0x18), i32(0x1c));
                return {text};
            case 6:
                if (u32(0x18) == 0 && u32(0x1c) == UINT_MAX)
                    sprintf_s(text, "Domain is any unsigned integer");
                else
                    sprintf_s(text, "Domain is any unsigned integer from %u to %u", u32(0x18), u32(0x1c));
                return {text};
            case 7:
                if (i64(0x18) == LLONG_MIN && i64(0x20) == LLONG_MAX)
                    sprintf_s(text, "Domain is any 64-bit integer");
                else
                    sprintf_s(text, "Domain is any 64-bit integer from %lli to %lli", i64(0x18), i64(0x20));
                return {text};
            case 8:
                if (u64(0x18) == 0 && u64(0x20) == ULLONG_MAX)
                    sprintf_s(text, "Domain is any unsigned 64-bit integer");
                else
                    sprintf_s(text, "Domain is any unsigned 64-bit integer from %llu to %llu", u64(0x18), u64(0x20));
                return {text};
            case 9:
            {
                std::vector<std::string> lines{"Domain is one of the following:"};
                const int count = i32(0x18);
                const auto* const* strings = *reinterpret_cast<const char* const* const*>(d + 0x20);
                for (int i = 0; strings && i < count && i < 64; i++)
                {
                    sprintf_s(text, "  %2i: %s", i, strings[i] ? strings[i] : "");
                    lines.emplace_back(text);
                }
                return lines;
            }
            case 10:
                return {"Domain is any text"};
            case 11:
                return {"Domain is any 4-component color, in RGBA format"};
            case 12:
                return {"Domain is any 3-component color, in RGB format"};
            case 13:
            case 14:
                return {"Domain is any hash"};
            default:
                sprintf_s(text, "Domain is unknown (type %u)", d[0x15]);
                return {text};
            }
        }

        std::string to_lower(std::string s)
        {
            std::transform(s.begin(), s.end(), s.begin(),
                           [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            return s;
        }

        bool match_compare(const std::string& input, const std::string& text, const bool exact)
        {
            if (exact && text == input)
                return true;
            if (!exact && text.find(input) != std::string::npos)
                return true;
            return false;
        }

        // redux\dvars.txt: one dvar per line, its name, then (after a tab or space) its description, if any; # starts
        // a comment line. BO7 keeps dvars only as hashes, so this is where their names come from (Saturn's table);
        // a name counts only when it hashes to a dvar in the game.
        struct dvar_info
        {
            std::string name;
            std::string lower;
            std::string description;
        };
        std::vector<dvar_info> g_dvar_list;
        std::unordered_map<uint64_t, size_t> g_dvar_by_hash;
        std::once_flag g_dvar_list_loaded;

        const std::vector<dvar_info>& dvar_list()
        {
            std::call_once(g_dvar_list_loaded, [] {
                std::ifstream in(std::string(game::dir) + "\\redux\\dvars.txt");
                std::string line;
                while (std::getline(in, line))
                {
                    if (!line.empty() && line.back() == '\r')
                        line.pop_back();
                    if (line.empty() || line[0] == '#')
                        continue;
                    dvar_info d;
                    const size_t name_end = line.find_first_of(" \t");
                    d.name = line.substr(0, name_end);
                    if (name_end != std::string::npos)
                    {
                        const size_t text = line.find_first_not_of(" \t", name_end);
                        if (text != std::string::npos)
                            d.description = line.substr(text);
                    }
                    d.lower = to_lower(d.name);
                    g_dvar_by_hash[dvar_names::hash(d.name.c_str())] = g_dvar_list.size();
                    g_dvar_list.push_back(std::move(d));
                }
                logger::write("console: %zu dvar names from redux\\dvars.txt", g_dvar_list.size());
            });
            return g_dvar_list;
        }

        const std::string* dvar_description(const std::string& name)
        {
            dvar_list();
            const auto it = g_dvar_by_hash.find(dvar_names::hash(name.c_str()));
            if (it == g_dvar_by_hash.end() || g_dvar_list[it->second].description.empty())
                return nullptr;
            return &g_dvar_list[it->second].description;
        }

        // Dvar_SetFromString: the text is read for the dvar's type into a DvarValue (16 bytes), which goes to
        // Dvar_SetVariant 0xa913900 (dvar, value*, source, 0); that clamps to the domain.
        constexpr uintptr_t rva_dvar_set_variant = 0xa913900;

        bool set_dvar(void* dvar, const std::vector<std::string>& args, std::string& error)
        {
            const auto* d = static_cast<const unsigned char*>(dvar);
            alignas(16) unsigned char value[16] = {};
            std::string joined;
            for (const auto& a : args)
                joined += (joined.empty() ? "" : " ") + a;

            const auto floats = [&](int n) {
                std::vector<float> v;
                for (const auto& a : args)
                {
                    char* end = nullptr;
                    const float f = strtof(a.c_str(), &end);
                    if (end == a.c_str())
                        return false;
                    v.push_back(f);
                }
                if (static_cast<int>(v.size()) != n)
                    return false;
                memcpy(value, v.data(), n * sizeof(float));
                return true;
            };
            const auto integer = [&](auto& out, auto parse) {
                char* end = nullptr;
                out = static_cast<std::remove_reference_t<decltype(out)>>(parse(joined.c_str(), &end));
                return end != joined.c_str() && *end == 0;
            };

            switch (d[0x15])
            {
            case 0:
            {
                const std::string v = to_lower(joined);
                value[0] = v == "1" || v == "true" || v == "yes" || v == "on";
                if (!value[0] && v != "0" && v != "false" && v != "no" && v != "off")
                {
                    error = "expected 0 or 1";
                    return false;
                }
                break;
            }
            case 1:
                if (!floats(1))
                {
                    error = "expected a number";
                    return false;
                }
                break;
            case 2:
            case 3:
            case 4:
            case 12:
            {
                const int n = d[0x15] == 12 ? 3 : d[0x15];
                if (!floats(n))
                {
                    error = "expected " + std::to_string(n) + " numbers";
                    return false;
                }
                break;
            }
            case 5:
            {
                int v = 0;
                if (!integer(v, [](const char* s, char** e) { return strtol(s, e, 0); }))
                {
                    error = "expected an integer";
                    return false;
                }
                memcpy(value, &v, sizeof(v));
                break;
            }
            case 6:
            {
                unsigned v = 0;
                if (!integer(v, [](const char* s, char** e) { return strtoul(s, e, 0); }))
                {
                    error = "expected an unsigned integer";
                    return false;
                }
                memcpy(value, &v, sizeof(v));
                break;
            }
            case 7:
            {
                long long v = 0;
                if (!integer(v, [](const char* s, char** e) { return strtoll(s, e, 0); }))
                {
                    error = "expected an integer";
                    return false;
                }
                memcpy(value, &v, sizeof(v));
                break;
            }
            case 8:
            {
                unsigned long long v = 0;
                if (!integer(v, [](const char* s, char** e) { return strtoull(s, e, 0); }))
                {
                    error = "expected an unsigned integer";
                    return false;
                }
                memcpy(value, &v, sizeof(v));
                break;
            }
            case 13:
            case 14:
            {
                // a hash in hex, as Dvar_ValueToString writes it (#x<kind><hex>) or with 0x or nothing in front
                std::string hex = joined;
                if (hex.size() > 3 && hex[0] == '#' && (hex[1] == 'x' || hex[1] == 'X'))
                    hex = hex.substr(3);
                else if (hex.size() > 2 && hex[0] == '0' && (hex[1] == 'x' || hex[1] == 'X'))
                    hex = hex.substr(2);
                char* end = nullptr;
                const unsigned long long v = strtoull(hex.c_str(), &end, 16);
                if (hex.empty() || *end != 0)
                {
                    error = "expected a hash in hex";
                    return false;
                }
                memcpy(value, &v, sizeof(v));
                break;
            }
            case 9:
            {
                // a choice by its number or its name
                const int count = *reinterpret_cast<const int*>(d + 0x18);
                const auto* const* strings = *reinterpret_cast<const char* const* const*>(d + 0x20);
                int index = -1;
                for (int i = 0; strings && i < count; i++)
                {
                    if (strings[i] && _stricmp(strings[i], joined.c_str()) == 0)
                        index = i;
                }
                char* end = nullptr;
                const long n = strtol(joined.c_str(), &end, 10);
                if (index < 0 && end != joined.c_str() && *end == 0 && n >= 0 && n < count)
                    index = static_cast<int>(n);
                if (index < 0)
                {
                    error = "not one of its choices";
                    return false;
                }
                memcpy(value, &index, sizeof(index));
                break;
            }
            case 10:
            {
                const char* text = joined.c_str();
                memcpy(value, &text, sizeof(text));
                break;
            }
            case 11:
            {
                if (!floats(4) && !floats(3))
                {
                    error = "expected 3 or 4 numbers from 0 to 1 (r g b [a])";
                    return false;
                }
                float rgba[4] = {0.0f, 0.0f, 0.0f, 1.0f};
                memcpy(rgba, value, args.size() * sizeof(float));
                for (int i = 0; i < 4; i++)
                    value[i] = static_cast<unsigned char>((std::clamp)(rgba[i], 0.0f, 1.0f) * 255.0f + 0.5f);
                memset(value + 4, 0, 12);
                break;
            }
            default:
                error = "can't set this type (" + std::to_string(d[0x15]) + ")";
                return false;
            }
            patch::spoof<void>(game::base + rva_dvar_set_variant, dvar, value, 0, 0);
            return true;
        }

        std::string get_clipboard_data()
        {
            std::string data;
            if (!OpenClipboard(nullptr))
                return data;
            if (HANDLE h = GetClipboardData(CF_TEXT))
            {
                if (const char* text = static_cast<const char*>(GlobalLock(h)))
                {
                    data = text;
                    GlobalUnlock(h);
                }
            }
            CloseClipboard();
            return data;
        }

        // Cbuf_AddText: the command takes the place of the string 0x76b6ba0 queues, for the call.
        // Server commands: queued through 0x76b6ba0 with the command written over its string.
        void queue_command(const std::string& text)
        {
            std::string line = text + "\n";
            if (line.size() > 0x7ff)
                return;
            char* dst = reinterpret_cast<char*>(game::base + rva_cmd_text);
            if (memcmp(dst, cmd_text_original, sizeof(cmd_text_original)) != 0)
            {
                logger::write("console: the command string at %llx moved, \"%s\" not run",
                              static_cast<unsigned long long>(rva_cmd_text), text.c_str());
                return;
            }
            const size_t n = (std::max)(line.size() + 1, sizeof(cmd_text_original));
            std::vector<char> saved(dst, dst + n);
            DWORD old = 0;
            if (!VirtualProtect(dst, n, PAGE_READWRITE, &old))
                return;
            memcpy(dst, line.c_str(), line.size() + 1);
            reinterpret_cast<void (*)()>(game::base + rva_exec_cmd_text)();
            memcpy(dst, saved.data(), n);
            VirtualProtect(dst, n, old, &old);
        }

        cmd_function_s* find_command(const char* name)
        {
            for (auto* cmd = *reinterpret_cast<cmd_function_s**>(game::base + rva_cmd_functions); cmd; cmd = cmd->next)
            {
                if (cmd->name && _stricmp(cmd->name, name) == 0)
                    return cmd;
            }
            return nullptr;
        }

        // Input isn't case sensitive: the command (or dvar) name, the first word, is lowercased, as the game's own
        // names are; the arguments keep their case (bind text, say, set values).
        std::string lower_command_name(std::string text)
        {
            const size_t start = text.find_first_not_of(" \t");
            if (start == std::string::npos || text[start] == '"')
                return text;
            const size_t end = text.find_first_of(" \t\"", start);
            std::transform(text.begin() + start, end == std::string::npos ? text.end() : text.begin() + end,
                           text.begin() + start, [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            return text;
        }

        // One command: Engine.exec's way (see the top of the file).
        void execute_single(const std::string& typed)
        {
            const std::string text = lower_command_name(typed);
            patch::spoof<void>(game::base + rva_cmd_tokenize, text.c_str());
            const int nesting = *reinterpret_cast<int*>(game::base + rva_cmd_args);
            const int argc = *reinterpret_cast<int*>(game::base + rva_cmd_args + 0x44 + nesting * 4);
            if (argc > 0)
            {
                const char* name = **reinterpret_cast<const char***>(game::base + rva_cmd_args + 0x68 + nesting * 8);
                if (cmd_function_s* cmd = find_command(name))
                {
                    if (cmd->function == reinterpret_cast<void (*)()>(game::base + rva_cmd_server_forward))
                    {
                        patch::spoof<void>(game::base + rva_cmd_end_tokenize);
                        queue_command(text);
                        return;
                    }
                    if (cmd->function)
                        patch::spoof<void>(reinterpret_cast<const void*>(cmd->function));
                    if (!patch::spoof<bool>(game::base + rva_cmd_tokenize_ended))
                        patch::spoof<void>(game::base + rva_cmd_end_tokenize);
                    return;
                }
                // A binding command (+attack, -attack, weapnext, ...): cfg.h.
                if (cfg::action())
                {
                    patch::spoof<void>(game::base + rva_cmd_end_tokenize);
                    return;
                }
                // A dvar: by the hash of its name (the game's Dvar_Command doesn't find them by name).
                if (void* dvar = find_dvar(name))
                {
                    const char* const* argv = *reinterpret_cast<const char* const* const*>(game::base + rva_cmd_args + 0x68 +
                                                                                     nesting * 8);
                    const std::string dvar_name = name;
                    std::vector<std::string> args;
                    for (int i = 1; i < argc; i++)
                        args.emplace_back(argv[i]);
                    patch::spoof<void>(game::base + rva_cmd_end_tokenize);

                    std::string error;
                    if (args.empty())
                        logger::write("%s is \"%s\", default \"%s\"", dvar_name.c_str(), dvar_value_to_string(dvar, 0x28),
                                      dvar_value_to_string(dvar, 0x48));
                    else if (!set_dvar(dvar, args, error))
                        logger::write("console: %s not set: %s", dvar_name.c_str(), error.c_str());
                    else
                        saturn::user_set(dvar); // a kept dvar (walljump_enabled) keeps the user's value
                    return;
                }
                if (!patch::spoof<bool>(game::base + rva_dvar_command, 0, 0))
                    logger::write("console: unknown command or dvar \"%s\"", name);
            }
            patch::spoof<void>(game::base + rva_cmd_end_tokenize);
        }

        // A line can hold several commands, split at ';' outside quotes.
        void execute(const std::string& text)
        {
            std::string command;
            bool quoted = false;
            for (const char c : text + ";")
            {
                if (c == '"')
                    quoted = !quoted;
                if (c == ';' && !quoted)
                {
                    const size_t start = command.find_first_not_of(' ');
                    if (start != std::string::npos)
                        execute_single(command.substr(start));
                    command.clear();
                    continue;
                }
                command += c;
            }
        }

        void clear()
        {
            strncpy_s(con.buffer, "", sizeof(con.buffer));
            con.cursor = 0;

            fixed_input = "";
            matches.clear();
        }

        void print_internal(const std::string& data)
        {
            std::lock_guard<std::recursive_mutex> lock(con.output_mutex);
            auto& output = con.output;
            if (con.visible_line_count > 0 &&
                con.display_line_offset == static_cast<int>(output.size()) - con.visible_line_count)
            {
                con.display_line_offset++;
            }
            output.push_back(data);
            if (output.size() > 512)
            {
                output.pop_front();
            }
        }

        void toggle_console(int local_client_num)
        {
            clear();

            con.output_visible = false;
            *key_catchers(local_client_num) ^= 1;
        }

        void toggle_console_output()
        {
            con.output_visible = con.output_visible == 0;
        }

        void check_resize()
        {
            con.screen_min[0] = 6.0f;
            con.screen_min[1] = 6.0f;
            con.screen_max[0] = static_cast<float>(*reinterpret_cast<int*>(cls() + 0x148)) - 6.0f;
            con.screen_max[1] = static_cast<float>(*reinterpret_cast<int*>(cls() + 0x14c)) - 6.0f;

            if (void* font = console_font())
            {
                con.font_height = font_pixel_height(font);
                con.visible_line_count = static_cast<int>((con.screen_max[1] - con.screen_min[1] -
                                                           (con.font_height * 2)) -
                                                          24.0f) /
                                         con.font_height;
                con.visible_pixel_width = static_cast<int>(((con.screen_max[0] - con.screen_min[0]) - 10.0f) - 18.0f);
            }
            else
            {
                con.font_height = 0;
                con.visible_line_count = 0;
                con.visible_pixel_width = 0;
            }
        }

        void draw_box(const float x, const float y, const float w, const float h, float* color)
        {
            float dark_color[4];

            dark_color[0] = color[0] * 0.5f;
            dark_color[1] = color[1] * 0.5f;
            dark_color[2] = color[2] * 0.5f;
            dark_color[3] = color[3];

            draw_stretch_pic(x, y, w, h, color);
            draw_stretch_pic(x, y, 2.0f, h, dark_color);
            draw_stretch_pic((x + w) - 2.0f, y, 2.0f, h, dark_color);
            draw_stretch_pic(x, y, w, 2.0f, dark_color);
            draw_stretch_pic(x, (y + h) - 2.0f, w, 2.0f, dark_color);
        }

        void draw_input_box(const int lines, float* color)
        {
            draw_box(con.globals.x - 6.0f, con.globals.y - 6.0f,
                     (con.screen_max[0] - con.screen_min[0]) - ((con.globals.x - 6.0f) - con.screen_min[0]),
                     (lines * con.globals.font_height) + 12.0f, color);
        }

        void draw_input_text_and_over(const char* str, float* color)
        {
            draw_text(str, 0x7FFFFFFF, console_font(), con.globals.x, con.globals.y + con.globals.font_height, color);
            con.globals.x = text_width(str, 0, console_font()) + con.globals.x + 6.0f;
        }

        // R_AddCmdDrawTextWithCursor: the text, then a blinking '|' at the cursor.
        void draw_input_text_with_cursor()
        {
            void* font = console_font();
            const float y = con.globals.y + con.globals.font_height;
            draw_text(con.buffer, 0x7FFFFFFF, font, con.globals.x, y, color_white);

            const int realtime = *reinterpret_cast<int*>(cls() + 0x114);
            if (realtime % 1000 >= 500)
                return;
            const float offset = con.cursor ? static_cast<float>(text_width(con.buffer, con.cursor, font)) : 0.0f;
            draw_text("|", 1, font, con.globals.x + offset - 2.5f, y, color_white);
        }

        float draw_hint_box(const int lines, float* color, [[maybe_unused]] float offset_x = 0.0f,
                            [[maybe_unused]] float offset_y = 0.0f)
        {
            const auto _h = lines * con.globals.font_height + 12.0f;
            const auto _y = con.globals.y - 3.0f + con.globals.font_height + 12.0f + offset_y;
            const auto _w = (con.screen_max[0] - con.screen_min[0]) - ((con.globals.x - 6.0f) - con.screen_min[0]);

            draw_box(con.globals.x - 6.0f, _y, _w, _h, color);
            return _h;
        }

        void draw_hint_text(const int line, const char* text, float* color, const float offset_x = 0.0f,
                            const float offset_y = 0.0f)
        {
            const auto _y = con.globals.font_height + con.globals.y + (con.globals.font_height * (line + 1)) + 15.0f +
                            offset_y;

            draw_text(text, 0x7FFFFFFF, console_font(), con.globals.x + offset_x, _y, color);
        }

        // Dvars from redux\dvars.txt that are in the game, then commands from the command list (h1-mod's order); a
        // dvar typed in full is found by its hash even when it isn't in the file.
        void find_matches(std::string input, std::vector<match>& suggestions, const bool exact)
        {
            input = to_lower(input);

            for (const auto& d : dvar_list())
            {
                if (match_compare(input, d.lower, exact))
                {
                    if (void* dvar = find_dvar(d.name))
                        suggestions.push_back({d.name, dvar});
                }

                if (exact && suggestions.size() > 1)
                {
                    return;
                }
            }

            if (suggestions.empty())
            {
                if (void* dvar = find_dvar(input))
                    suggestions.push_back({input, dvar});
            }

            for (auto* cmd = *reinterpret_cast<cmd_function_s**>(game::base + rva_cmd_functions); cmd; cmd = cmd->next)
            {
                if (cmd->name)
                {
                    std::string name = to_lower(cmd->name);

                    if (match_compare(input, name, exact))
                    {
                        suggestions.push_back({cmd->name, nullptr});
                    }

                    if (exact && suggestions.size() > 1)
                    {
                        return;
                    }
                }
            }
        }

        void draw_input()
        {
            con.globals.font_height = static_cast<float>(font_pixel_height(console_font()));
            con.globals.x = con.screen_min[0] + 6.0f;
            con.globals.y = con.screen_min[1] + 6.0f;
            con.globals.left_x = con.screen_min[0] + 6.0f;

            draw_input_box(1, con_input_box_color);
            draw_input_text_and_over("Redux>", color_title);

            con.globals.left_x = con.globals.x;
            con.globals.auto_complete_choice[0] = 0;

            draw_input_text_with_cursor();

            // check if using a prefixed '/' or not
            const auto input = con.buffer[1] && (con.buffer[0] == '/' || con.buffer[0] == '\\')
                                   ? std::string(con.buffer).substr(1)
                                   : std::string(con.buffer);

            if (!input.length())
            {
                return;
            }

            if (input != fixed_input)
            {
                matches.clear();

                if (input.find(" ") != std::string::npos)
                {
                    find_matches(input.substr(0, input.find(" ")), matches, true);
                }
                else
                {
                    find_matches(input, matches, false);
                }

                fixed_input = input;
            }

            con.globals.may_auto_complete = false;
            if (matches.size() > 24)
            {
                char text[160];
                sprintf_s(text,
                          "%zu matches (too many to show here, press shift+tilde to open full console, press tab to "
                          "print them all)",
                          matches.size());
                draw_hint_box(1, con_input_hint_box_color);
                draw_hint_text(0, text, con_input_dvar_match_color);
            }
            else if (matches.size() == 1)
            {
                void* const dvar = matches[0].dvar;
                const auto line_count = dvar ? 3 : 1;

                const auto height = draw_hint_box(line_count, con_input_hint_box_color);
                draw_hint_text(0, matches[0].name.data(), dvar ? con_input_dvar_match_color : con_input_cmd_match_color);

                if (dvar)
                {
                    const auto offset = (con.screen_max[0] - con.globals.x) / 4.f;

                    draw_hint_text(0, dvar_value_to_string(dvar, 0x28), con_input_dvar_value_color, offset);
                    draw_hint_text(1, "  default", con_input_dvar_inactive_value_color);
                    draw_hint_text(1, dvar_value_to_string(dvar, 0x48), con_input_dvar_inactive_value_color, offset);
                    const std::string* description = dvar_description(matches[0].name);
                    draw_hint_text(2, description ? description->c_str() : "no description",
                                   description ? color_white : con_input_dvar_inactive_value_color, 0);

                    const auto offset_y = height + 3.f;
                    const auto domain = dvar_domain(dvar);

                    draw_hint_box(static_cast<int>(domain.size()), con_input_hint_box_color, 0, offset_y);
                    for (size_t i = 0; i < domain.size(); i++)
                    {
                        draw_hint_text(static_cast<int>(i), domain[i].c_str(), con_input_cmd_match_color, 0, offset_y);
                    }
                }

                strncpy_s(con.globals.auto_complete_choice, matches[0].name.data(), 63);
                con.globals.may_auto_complete = true;
            }
            else if (matches.size() > 1)
            {
                draw_hint_box(static_cast<int>(matches.size()), con_input_hint_box_color);

                const auto offset = (con.screen_max[0] - con.globals.x) / 4.f;

                for (size_t i = 0; i < matches.size(); i++)
                {
                    void* const dvar = matches[i].dvar;

                    draw_hint_text(static_cast<int>(i), matches[i].name.data(),
                                   dvar ? con_input_dvar_match_color : con_input_cmd_match_color);

                    if (dvar)
                    {
                        draw_hint_text(static_cast<int>(i), dvar_value_to_string(dvar, 0x28), con_input_dvar_value_color,
                                       offset);
                    }
                }

                strncpy_s(con.globals.auto_complete_choice, matches[0].name.data(), 63);
                con.globals.may_auto_complete = true;
            }
        }

        void draw_output_scrollbar(const float x, float y, const float width, const float height, output_queue& output)
        {
            const auto _x = (x + width) - 10.0f;
            draw_box(_x, y, 10.0f, height, con_output_bar_color);

            auto _height = height;
            if (static_cast<int>(output.size()) > con.visible_line_count)
            {
                const auto percentage = static_cast<float>(con.visible_line_count) / output.size();
                _height *= percentage;

                const auto remainingSpace = height - _height;
                const auto percentageAbove = static_cast<float>(con.display_line_offset) /
                                             (output.size() - con.visible_line_count);

                y = y + (remainingSpace * percentageAbove);
            }

            draw_box(_x, y, 10.0f, _height, con_output_slider_color);
        }

        void draw_output_text(const float x, float y, output_queue& output)
        {
            const auto offset = static_cast<int>(output.size()) >= con.visible_line_count
                                    ? 0.0f
                                    : (con.font_height * (con.visible_line_count - output.size()));

            for (auto i = 0; i < con.visible_line_count; i++)
            {
                y = font_pixel_height(console_font()) + y;

                const auto index = i + con.display_line_offset;
                if (index >= static_cast<int>(output.size()))
                {
                    break;
                }

                draw_text(output.at(index).data(), 0x7FFF, console_font(), x, y + offset, color_white);
            }
        }

        void draw_output_window()
        {
            std::lock_guard<std::recursive_mutex> lock(con.output_mutex);
            auto& output = con.output;

            draw_box(con.screen_min[0], con.screen_min[1] + 32.0f, con.screen_max[0] - con.screen_min[0],
                     (con.screen_max[1] - con.screen_min[1]) - 32.0f, con_output_window_color);

            const auto x = con.screen_min[0] + 6.0f;
            const auto y = (con.screen_min[1] + 32.0f) + 6.0f;
            const auto width = (con.screen_max[0] - con.screen_min[0]) - 12.0f;
            const auto height = ((con.screen_max[1] - con.screen_min[1]) - 32.0f) - 12.0f;

            draw_text("Redux", 0x7FFFFFFF, console_font(), x,
                      ((height - 16.0f) + y) + font_pixel_height(console_font()), color_title);

            draw_output_scrollbar(x, y, width, height, output);
            draw_output_text(x, y, output);
        }

        volatile LONG g_draws_logged = 0;
        volatile LONG g_renderer_logged = 0;
        volatile LONG g_keys_logged = 0;

        void draw_console()
        {
            if (!InterlockedExchange(&g_draws_logged, 1))
                logger::write("console: first draw: renderer %d, font %p, white %p, screen %dx%d", cls()[2],
                              console_font(), material_white(), *reinterpret_cast<int*>(cls() + 0x148),
                              *reinterpret_cast<int*>(cls() + 0x14c));
            if (!cls()[2] || !console_font() || !material_white())
            {
                return;
            }
            if (!InterlockedExchange(&g_renderer_logged, 1))
                logger::write("console: drawing (font %p, white %p, screen %dx%d)", console_font(), material_white(),
                              *reinterpret_cast<int*>(cls() + 0x148), *reinterpret_cast<int*>(cls() + 0x14c));

            std::lock_guard<std::recursive_mutex> lock(input_mutex);
            check_resize();

            if (*key_catchers(0) & 1)
            {
                if (con.output_visible)
                {
                    draw_output_window();
                }

                draw_input();
            }
        }

        bool console_char_event(const int local_client_num, const int key)
        {
            if (key == K_GRAVE || key == K_TILDE || key == '|' || key == '\\')
            {
                return false;
            }

            if (key > 127)
            {
                return true;
            }

            if (*key_catchers(local_client_num) & 1)
            {
                if (key == K_TAB) // tab (auto complete)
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

                        strncat_s(con.buffer, con.globals.auto_complete_choice, 64);
                        con.cursor = static_cast<int>(std::string(con.buffer).length());

                        if (con.cursor != 254)
                        {
                            con.buffer[con.cursor++] = ' ';
                            con.buffer[con.cursor] = '\0';
                        }
                    }
                }

                if (key == 'v' - 'a' + 1) // paste
                {
                    const auto clipboard = get_clipboard_data();
                    if (clipboard.empty())
                    {
                        return false;
                    }

                    for (size_t i = 0; i < clipboard.length(); i++)
                    {
                        console_char_event(local_client_num, clipboard[i]);
                    }

                    return false;
                }

                if (key == 'c' - 'a' + 1) // clear
                {
                    clear_command();
                    return false;
                }

                if (key == 'h' - 'a' + 1) // backspace
                {
                    if (con.cursor > 0)
                    {
                        memmove(con.buffer + con.cursor - 1, con.buffer + con.cursor,
                                strlen(con.buffer) + 1 - con.cursor);
                        con.cursor--;
                    }

                    return false;
                }

                if (key < 32)
                {
                    return false;
                }

                if (con.cursor == 256 - 1)
                {
                    return false;
                }

                memmove(con.buffer + con.cursor + 1, con.buffer + con.cursor, strlen(con.buffer) + 1 - con.cursor);
                con.buffer[con.cursor] = static_cast<char>(key);
                con.cursor++;

                if (con.cursor == static_cast<int>(strlen(con.buffer)) + 1)
                {
                    con.buffer[con.cursor] = 0;
                }
            }

            return true;
        }

        bool console_key_event(const int local_client_num, const int key, const int down)
        {
            if (key == K_GRAVE || key == K_TILDE)
            {
                if (!down)
                {
                    return false;
                }

                const auto shift_down = key_is_down(local_client_num, K_LSHIFT) || key_is_down(local_client_num, K_RSHIFT);
                if (shift_down)
                {
                    if (!(*key_catchers(local_client_num) & 1))
                    {
                        toggle_console(local_client_num);
                    }

                    toggle_console_output();
                    return false;
                }

                toggle_console(local_client_num);

                return false;
            }

            if (*key_catchers(local_client_num) & 1)
            {
                if (down)
                {
                    if (key == K_UPARROW)
                    {
                        if (++history_index >= static_cast<int>(history.size()))
                        {
                            history_index = static_cast<int>(history.size()) - 1;
                        }

                        clear();

                        if (history_index != -1)
                        {
                            strncpy_s(con.buffer, history.at(history_index).c_str(), 0xFF);
                            con.cursor = static_cast<int>(strlen(con.buffer));
                        }
                    }
                    else if (key == K_DOWNARROW)
                    {
                        if (--history_index < -1)
                        {
                            history_index = -1;
                        }

                        clear();

                        if (history_index != -1)
                        {
                            strncpy_s(con.buffer, history.at(history_index).c_str(), 0xFF);
                            con.cursor = static_cast<int>(strlen(con.buffer));
                        }
                    }

                    if (key == K_RIGHTARROW)
                    {
                        if (con.cursor < static_cast<int>(strlen(con.buffer)))
                        {
                            con.cursor++;
                        }

                        return false;
                    }

                    if (key == K_LEFTARROW)
                    {
                        if (con.cursor > 0)
                        {
                            con.cursor--;
                        }

                        return false;
                    }

                    // scroll through output
                    if (key == K_MWHEELUP || key == K_PGUP)
                    {
                        std::lock_guard<std::recursive_mutex> lock(con.output_mutex);
                        if (static_cast<int>(con.output.size()) > con.visible_line_count && con.display_line_offset > 0)
                        {
                            con.display_line_offset--;
                        }
                    }
                    else if (key == K_MWHEELDOWN || key == K_PGDN)
                    {
                        std::lock_guard<std::recursive_mutex> lock(con.output_mutex);
                        if (static_cast<int>(con.output.size()) > con.visible_line_count &&
                            con.display_line_offset < static_cast<int>(con.output.size()) - con.visible_line_count)
                        {
                            con.display_line_offset++;
                        }
                    }

                    if (key == K_ENTER)
                    {
                        const std::string line = con.buffer[1] && (con.buffer[0] == '/' || con.buffer[0] == '\\')
                                                     ? std::string(con.buffer).substr(1)
                                                     : std::string(con.buffer);
                        if (!line.empty())
                        {
                            execute(line);
                        }

                        if (history_index != -1)
                        {
                            const auto itr = history.begin() + history_index;

                            if (*itr == con.buffer)
                            {
                                history.erase(history.begin() + history_index);
                            }
                        }

                        history.push_front(con.buffer);

                        if (history.size() > 10)
                        {
                            history.erase(history.begin() + 10);
                        }

                        history_index = -1;

                        clear();
                    }

                    if (key == K_TAB && std::strlen(con.buffer) >= 2 && matches.size() > 24)
                    {
                        for (const auto& m : matches)
                        {
                            logger::write("\t%s", m.name.data());
                        }
                    }
                }
            }

            return true;
        }

        void hooked_key_event(int local_client_num, uint8_t key, uint8_t down, uint32_t time, int a5, int a6, void* a7,
                              uint8_t a8, uint8_t a9)
        {
            if (down && InterlockedIncrement(&g_keys_logged) <= 3)
                logger::write("console: key event %d (local client %d)", key, local_client_num);
            {
                std::lock_guard<std::recursive_mutex> lock(input_mutex);
                if (!console_key_event(local_client_num, key, down))
                    return;
            }
            if (cfg::key_event(local_client_num, key, down != 0))
                return;
            patch::spoof<void>(reinterpret_cast<const void*>(g_key_event), local_client_num, key, down, time, a5, a6, a7,
                               a8, a9);
        }

        void hooked_char_event(int local_client_num, int key)
        {
            {
                std::lock_guard<std::recursive_mutex> lock(input_mutex);
                if (!console_char_event(local_client_num, key))
                    return;
            }
            patch::spoof<void>(reinterpret_cast<const void*>(g_char_event), local_client_num, key);
        }

        void hooked_draw_2d()
        {
            cfg::frame(); // the cfg queue runs once a frame (cfg.h)
            saturn::frame(); // keeps walljump_enabled on (saturn.h)
            assets::frame(); // weaponReloadWatch (assets.h)
            draw_console();
            patch::spoof<void>(reinterpret_cast<const void*>(g_draw_2d));
        }
    }

    void execute_command(const std::string& text)
    {
        execute(text);
    }

    void print(const char* text)
    {
        const char* p = text;
        while (true)
        {
            const char* nl = strchr(p, '\n');
            print_internal(nl ? std::string(p, nl) : std::string(p));
            if (!nl)
                break;
            p = nl + 1;
        }
    }

    void clear_command()
    {
        std::lock_guard<std::recursive_mutex> input_lock(input_mutex);
        clear();
        con.line_count = 0;
        con.display_line_offset = 0;
        {
            std::lock_guard<std::recursive_mutex> lock(con.output_mutex);
            con.output.clear();
        }
        history_index = -1;
        history.clear();
    }

    // Called by saturn when the game's code is unpacked, in the game's first SetUnhandledExceptionFilter call, before
    // the game goes on: input functions hooked any later are put back by the game (keys never reach them).
    void install()
    {
        int hooked = 0;
        hooked += game::hook(rva_key_event, expect_key_event, g_key_event, &hooked_key_event);
        hooked += game::hook(rva_char_event, expect_char_event, g_char_event, &hooked_char_event);
        hooked += game::hook(rva_draw_2d, expect_draw_2d, g_draw_2d, &hooked_draw_2d);
    }
}
