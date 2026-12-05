#include "pch.h"
#include "detour.h"
#include "mods.h"

#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <unordered_set>
#include <vector>

namespace emblems
{
    constexpr std::uintptr_t load_zones_addr = 0x58DAC0;
    constexpr std::uintptr_t is_zone_loaded_addr = 0x58AD20;
    constexpr std::uintptr_t is_zone_flag_loaded_addr = 0x58ADA0;
    constexpr std::uintptr_t lui_initialized_addr = 0xEDB5B4;
    constexpr std::uintptr_t cinematic_playing_addr = 0x3325860;
    constexpr std::uintptr_t cinematic_pending_addr = 0x3325B9C;
    constexpr int required_idle_checks = 3;
    constexpr std::uintptr_t cmd_add_command_addr = 0x6D17B0;
    constexpr std::uintptr_t cmd_find_command_addr = 0x6D1760;
    constexpr std::uintptr_t sys_get_value_addr = 0x6E9A60;
    constexpr std::uintptr_t dvar_set_command_addr = 0x749F60;
    constexpr std::uintptr_t com_printf_addr = 0x6D7400;
    constexpr std::uintptr_t dvar_register_string_addr = 0x749120;

    struct zone_info
    {
        const char* name;
        int allocFlags;
        int freeFlags;
    };

    using load_zones_fn = int(__cdecl*)(zone_info* zones, unsigned int count, int sync);
    using zone_query_fn = bool(__cdecl*)(const char* name);
    using zone_flag_query_fn = bool(__cdecl*)(int flags);
    using cmd_add_command_fn = void*(__cdecl*)(const char* name, void* func, void* nodeStorage);
    using cmd_find_command_fn = void*(__cdecl*)(const char* name);
    using sys_get_value_fn = int*(__cdecl*)(int valueIndex);
    using dvar_set_command_fn = void(__cdecl*)(const char* name, const char* value);
    using com_printf_fn = void(__cdecl*)(int channel, const char* fmt, ...);
    using dvar_register_string_fn = dvar_t*(__cdecl*)(const char* name, const char* value, int flags, const char* description);

    constexpr const char* zone_source_dir = "redux/zone/";
    constexpr const char* zone_target_dir = "zone/all/";
    constexpr const char* zone_extensions[] = { ".ff", ".ipak" };
    constexpr int level_zone_alloc_flags = 0x8000;
    constexpr int level_weapon_zone_alloc_flags = 0x100000;
    constexpr const char* level_weapon_zone_name = "redux_weapons";
    constexpr unsigned int max_level_zone_batch = 16;
    constexpr int zone_free_flags = static_cast<int>(0x80000000u);
    constexpr int common_zone_flags = 0x80;

    constexpr int cmd_args_value_index = 4;
    constexpr int cmd_args_argc_offset = 33;
    constexpr int cmd_args_argv_offset = 41;

    constexpr int layer_count = 32;
    constexpr int empty_icon = -1;
    constexpr float move_limit = 1.0f;
    constexpr float scale_limit = 6.0f;
    constexpr float full_rotation = 360.0f;
    constexpr const char* layer_dvar_prefix = "redux_emblem_layer_";
    constexpr const char* import_path = "redux/emblem_import.cfg";
    constexpr int console_channel = 0;

    struct emblem_layer
    {
        int icon = empty_icon;
        float color[4]{};
        float move[2]{};
        float scale[2]{};
        float rotate = 0.0f;
        float outlineColor[3]{};
        bool outline = false;
        bool flip = false;
    };

    static std::array<emblem_layer, layer_count> s_layers{};
    static std::array<std::string, layer_count> s_layerDvarNames{};
    static int s_selectedLayer = -1;
    static bool s_layersLoaded = false;
    static std::atomic<bool> s_zoneFilesReady{ false };
    constexpr const char* emblem_zone_name = "redux_emblems";
    constexpr const char* emblem_icons_zone_name = "redux_emblem_icons";
    constexpr const char* card_zone_prefix = "rcc_";
    constexpr const char* frontend_zone_name = "frontend";
    constexpr const char* part_source_dir = "redux/zone/parts/";
    constexpr const char* part_extension = ".ff";
    constexpr const char* calling_card_dvar_name = "redux_callingcard";
    constexpr unsigned int max_engine_zone_batch = 20;
    constexpr unsigned int engine_zone_expansion = 2;
    constexpr int engine_expanded_zone_flags = 0x204908A;
    constexpr std::uint32_t fnv1a_offset_basis = 0x811C9DC5u;
    constexpr std::uint32_t fnv1a_prime = 0x01000193u;

    static bool s_emblemZoneAvailable = false;
    static bool s_emblemIconsZoneAvailable = false;
    static std::unordered_set<std::string> s_availableParts;
    static bool s_bootstrapRequested = false;
    static int s_idleChecks = 0;
    static std::atomic<bool> s_levelWeaponZoneAvailable{ false };

    const std::array<std::string, layer_count>& layer_dvar_names()
    {
        if (s_layerDvarNames[0].empty())
        {
            for (int i = 0; i < layer_count; ++i)
                s_layerDvarNames[i] = layer_dvar_prefix + std::to_string(i);
        }
        return s_layerDvarNames;
    }

    static int cmd_argc()
    {
        const int* const args = reinterpret_cast<sys_get_value_fn>(sys_get_value_addr)(cmd_args_value_index);
        return args[args[0] + cmd_args_argc_offset];
    }

    static const char* cmd_argv(int index)
    {
        const int* const args = reinterpret_cast<sys_get_value_fn>(sys_get_value_addr)(cmd_args_value_index);
        if (index >= args[args[0] + cmd_args_argc_offset])
            return "";
        const char* const* const argv = reinterpret_cast<const char* const*>(args[args[0] + cmd_args_argv_offset]);
        return argv[index] ? argv[index] : "";
    }

    static float cmd_argf(int index)
    {
        return static_cast<float>(std::atof(cmd_argv(index)));
    }

    static int cmd_argi(int index)
    {
        return std::atoi(cmd_argv(index));
    }

    static void clear_layer(emblem_layer& layer)
    {
        layer = emblem_layer{};
    }

    static void normalize_layer(emblem_layer& layer)
    {
        for (float& value : layer.move)
            value = std::fmin(std::fmax(value, -move_limit), move_limit);
        for (float& value : layer.scale)
            value = std::fmin(std::fmax(value, -scale_limit), scale_limit);
        layer.rotate = std::fmod(layer.rotate, full_rotation);
        if (layer.rotate < 0.0f)
            layer.rotate += full_rotation;
    }

    static std::string serialize_layer(const emblem_layer& layer)
    {
        if (layer.icon == empty_icon)
            return {};

        char buffer[256]{};
        std::snprintf(buffer, sizeof(buffer), "%d %g %g %g %g %g %g %g %g %g %d %d %g %g %g",
            layer.icon, layer.color[0], layer.color[1], layer.color[2], layer.color[3],
            layer.move[0], layer.move[1], layer.scale[0], layer.scale[1], layer.rotate,
            layer.flip ? 1 : 0, layer.outline ? 1 : 0,
            layer.outlineColor[0], layer.outlineColor[1], layer.outlineColor[2]);
        return buffer;
    }

    static emblem_layer parse_layer(const char* text)
    {
        emblem_layer layer{};
        if (!text || !*text)
            return layer;

        int flip = 0;
        int outline = 0;
        const int parsed = sscanf_s(text, "%d %f %f %f %f %f %f %f %f %f %d %d %f %f %f",
            &layer.icon, &layer.color[0], &layer.color[1], &layer.color[2], &layer.color[3],
            &layer.move[0], &layer.move[1], &layer.scale[0], &layer.scale[1], &layer.rotate,
            &flip, &outline, &layer.outlineColor[0], &layer.outlineColor[1], &layer.outlineColor[2]);
        if ((parsed != 12 && parsed != 15) || layer.icon < 0)
            return emblem_layer{};

        layer.flip = flip != 0;
        layer.outline = outline != 0;
        normalize_layer(layer);
        return layer;
    }

    static void ensure_layers_loaded()
    {
        if (s_layersLoaded)
            return;

        s_layersLoaded = true;
        const auto& names = layer_dvar_names();
        for (int i = 0; i < layer_count; ++i)
        {
            const dvar_t* const dvar = Dvar_FindVar(names[i].c_str());
            s_layers[i] = parse_layer(dvar ? dvar->current.string : nullptr);
        }
    }

    static void save_layer(int index)
    {
        const std::string value = serialize_layer(s_layers[index]);
        reinterpret_cast<dvar_set_command_fn>(dvar_set_command_addr)(layer_dvar_names()[index].c_str(), value.c_str());
    }

    static void save_all_layers()
    {
        for (int i = 0; i < layer_count; ++i)
            save_layer(i);
    }

    static emblem_layer* selected_layer()
    {
        ensure_layers_loaded();
        if (s_selectedLayer < 0 || s_selectedLayer >= layer_count)
            return nullptr;
        return &s_layers[s_selectedLayer];
    }

    static void __cdecl emblem_select_command()
    {
        ensure_layers_loaded();
        const int index = cmd_argi(1);
        s_selectedLayer = (index >= 0 && index < layer_count) ? index : -1;
    }

    static void __cdecl emblem_clear_all_command()
    {
        ensure_layers_loaded();
        for (auto& layer : s_layers)
            clear_layer(layer);
        s_selectedLayer = -1;
        save_all_layers();
    }

    static void __cdecl emblem_clear_command()
    {
        if (emblem_layer* const layer = selected_layer())
        {
            clear_layer(*layer);
            save_layer(s_selectedLayer);
        }
    }

    static void __cdecl emblem_delete_command()
    {
        if (!selected_layer())
            return;

        for (int i = s_selectedLayer; i < layer_count - 1; ++i)
            s_layers[i] = s_layers[i + 1];
        clear_layer(s_layers[layer_count - 1]);
        save_all_layers();
    }

    static void __cdecl emblem_icon_command()
    {
        emblem_layer* const layer = selected_layer();
        if (!layer)
            return;

        const bool wasEmpty = layer->icon == empty_icon;
        layer->icon = cmd_argi(1);
        if (wasEmpty)
        {
            layer->move[0] = layer->move[1] = 0.0f;
            layer->scale[0] = layer->scale[1] = 0.0f;
            layer->rotate = 0.0f;
            layer->outline = false;
            layer->flip = false;
            for (float& channel : layer->color)
                channel = 1.0f;
        }
        save_layer(s_selectedLayer);
    }

    static void __cdecl emblem_palette_command()
    {
        emblem_layer* const layer = selected_layer();
        if (!layer)
            return;

        for (int i = 0; i < 4; ++i)
            layer->color[i] = cmd_argf(i + 1);
        save_layer(s_selectedLayer);
    }

    static void __cdecl emblem_move_command()
    {
        emblem_layer* const layer = selected_layer();
        if (!layer)
            return;

        layer->move[0] += cmd_argf(1);
        layer->move[1] += cmd_argf(2);
        normalize_layer(*layer);
        save_layer(s_selectedLayer);
    }

    static void __cdecl emblem_scale_command()
    {
        emblem_layer* const layer = selected_layer();
        if (!layer)
            return;

        layer->scale[0] += cmd_argf(1);
        layer->scale[1] += cmd_argf(2);
        normalize_layer(*layer);
        save_layer(s_selectedLayer);
    }

    static void __cdecl emblem_rotate_command()
    {
        emblem_layer* const layer = selected_layer();
        if (!layer)
            return;

        layer->rotate += cmd_argf(1);
        normalize_layer(*layer);
        save_layer(s_selectedLayer);
    }

    static void __cdecl emblem_flip_command()
    {
        if (emblem_layer* const layer = selected_layer())
        {
            layer->flip = cmd_argi(1) > 0;
            save_layer(s_selectedLayer);
        }
    }

    static void __cdecl emblem_toggle_flip_command()
    {
        if (emblem_layer* const layer = selected_layer())
        {
            layer->flip = !layer->flip;
            save_layer(s_selectedLayer);
        }
    }

    static void __cdecl emblem_outline_command()
    {
        if (emblem_layer* const layer = selected_layer())
        {
            layer->outline = cmd_argi(1) > 0;
            save_layer(s_selectedLayer);
        }
    }

    static void __cdecl emblem_outline_color_command()
    {
        emblem_layer* const layer = selected_layer();
        if (!layer)
            return;

        for (int i = 0; i < 3; ++i)
            layer->outlineColor[i] = std::fmin(std::fmax(cmd_argf(i + 1), 0.0f), 1.0f);
        save_layer(s_selectedLayer);
    }

    static void __cdecl emblem_toggle_outline_command()
    {
        if (emblem_layer* const layer = selected_layer())
        {
            layer->outline = !layer->outline;
            save_layer(s_selectedLayer);
        }
    }

    static void __cdecl emblem_move_layer_relative_command()
    {
        if (!selected_layer())
            return;

        const int target = s_selectedLayer + cmd_argi(1);
        if (target < 0 || target >= layer_count || target == s_selectedLayer)
            return;

        std::swap(s_layers[s_selectedLayer], s_layers[target]);
        save_layer(s_selectedLayer);
        save_layer(target);
        s_selectedLayer = target;
    }

    static void __cdecl emblem_noop_command()
    {
    }

    static void __cdecl emblem_dump_command()
    {
        ensure_layers_loaded();
        const auto print = reinterpret_cast<com_printf_fn>(com_printf_addr);
        print(console_channel, "\n// EMBLEM BEGIN\nemblemClearAll;\n");
        for (int i = 0; i < layer_count; ++i)
        {
            const emblem_layer& layer = s_layers[i];
            if (layer.icon == empty_icon)
                continue;
            print(console_channel,
                "emblemSelect %d; emblemIcon %d; emblemPalette %f %f %f %f; emblemMove %f %f; emblemScale %f %f; emblemRotate %f; emblemFlip %d; emblemOutline %d; emblemOutlineColor %f %f %f;\n",
                i, layer.icon, layer.color[0], layer.color[1], layer.color[2], layer.color[3],
                layer.move[0], layer.move[1], layer.scale[0], layer.scale[1], layer.rotate,
                layer.flip ? 1 : 0, layer.outline ? 1 : 0,
                layer.outlineColor[0], layer.outlineColor[1], layer.outlineColor[2]);
        }
        print(console_channel, "emblemSetProfile;\n// EMBLEM END\n\n");
    }

    constexpr std::uintptr_t zlib_uncompress_addr = 0x8188E0;
    using zlib_uncompress_fn = int(__cdecl*)(const void* source, unsigned int sourceLength, void* dest, unsigned int destCapacity);

    constexpr std::size_t load_code_max_json = 1 << 20;
    constexpr std::size_t load_code_min_length = 16;
    constexpr float editor_canvas_size = 300.0f;
    constexpr float editor_canvas_center = 150.0f;
    constexpr float editor_icon_size = 256.0f;
    constexpr float editor_min_scale = 0.001f;

    struct editor_icon
    {
        const char* name;
        int id;
    };

    static constexpr editor_icon editor_icons[] = {
        { "Letter A", 217 },
        { "Letter B", 218 },
        { "Letter C", 219 },
        { "Letter D", 220 },
        { "Letter E", 221 },
        { "Letter F", 222 },
        { "Letter G", 223 },
        { "Letter H", 224 },
        { "Letter I", 225 },
        { "Letter J", 226 },
        { "Letter K", 227 },
        { "Letter L", 228 },
        { "Letter M", 229 },
        { "Letter N", 230 },
        { "Letter O", 231 },
        { "Letter P", 232 },
        { "Letter Q", 233 },
        { "Letter R", 234 },
        { "Letter S", 235 },
        { "Letter T", 236 },
        { "Letter U", 237 },
        { "Letter V", 238 },
        { "Letter W", 239 },
        { "Letter X", 240 },
        { "Letter Y", 241 },
        { "Letter Z", 242 },
        { "Zero", 243 },
        { "One", 244 },
        { "Two", 245 },
        { "Three", 246 },
        { "Four", 247 },
        { "Five", 248 },
        { "Six", 249 },
        { "Seven", 250 },
        { "Eight", 251 },
        { "Nine", 252 },
        { "Half Circle", 137 },
        { "Quarter Circle", 138 },
        { "Half Heart", 139 },
        { "Cone", 140 },
        { "Thimble", 141 },
        { "Kiss", 142 },
        { "Scribble", 143 },
        { "Round Square", 144 },
        { "Ninja Star", 145 },
        { "Half Star", 146 },
        { "Shuriken", 147 },
        { "Half Shuriken", 148 },
        { "Lamp Shade", 149 },
        { "Pyramid", 150 },
        { "Half Tube", 151 },
        { "Tube", 152 },
        { "Golf Flag", 153 },
        { "Tongue", 154 },
        { "Broken Column", 155 },
        { "Visor", 156 },
        { "Bone", 157 },
        { "Armchair", 158 },
        { "Oven Mitt", 159 },
        { "Wind Sock", 160 },
        { "Podium", 161 },
        { "Pie Slice", 162 },
        { "Flashlight", 163 },
        { "Scoop", 164 },
        { "Flag Breeze", 165 },
        { "Flag No Wind", 166 },
        { "Axe", 167 },
        { "Fedora", 168 },
        { "Rock", 169 },
        { "Bike Ramp", 170 },
        { "Rock Shadow", 171 },
        { "Half Column", 172 },
        { "Monolith", 173 },
        { "Top Hat", 174 },
        { "Igloo", 175 },
        { "Mane", 176 },
        { "Swoop", 177 },
        { "Shield", 178 },
        { "Paint Splash", 179 },
        { "Pillow", 180 },
        { "Asterisk Full", 181 },
        { "Biohazard", 182 },
        { "Curved Line", 183 },
        { "Smile Outline", 184 },
        { "Heart", 185 },
        { "Ice Star", 186 },
        { "Triangle Wide", 187 },
        { "Tent", 188 },
        { "Half Short Hair", 189 },
        { "Half Mustache", 190 },
        { "Half Long Hair", 191 },
        { "Full Circle", 192 },
        { "Circle 02", 193 },
        { "Diamond", 194 },
        { "Rectangle Medium", 195 },
        { "Square Full", 196 },
        { "Treyarch", 197 },
        { "Private 1st Class", 198 },
        { "Lance Corporal", 199 },
        { "Corporal", 200 },
        { "Sergeant", 201 },
        { "Staff Sergeant", 202 },
        { "Gunnery Sergeant", 203 },
        { "Master Sergeant", 204 },
        { "Master Gunnery Sergeant", 205 },
        { "Second Lieutenant", 206 },
        { "Lieutenant", 207 },
        { "Captain", 208 },
        { "Major", 209 },
        { "Lt. Colonel", 210 },
        { "Colonel", 211 },
        { "Brigadier General", 212 },
        { "Major General", 213 },
        { "Lt. General", 214 },
        { "General", 215 },
        { "Commander", 216 },
        { "KAP-40 Qualified", 0 },
        { "Tac-45 Qualified", 1 },
        { "B23R Qualified", 2 },
        { "Executioner Qualified", 3 },
        { "Five-seven Qualified", 4 },
        { "MP7 Qualified", 5 },
        { "Skorpion EVO Qualified", 6 },
        { "PDW-57 Qualified", 7 },
        { "Chicom CQB Qualified", 8 },
        { "MSMC Qualified", 9 },
        { "Vector K10 Qualified", 10 },
        { "M8A1 Qualified", 11 },
        { "SCAR-H Qualified", 12 },
        { "AN-94 Qualified", 13 },
        { "SWAT-556 Qualified", 14 },
        { "Type 25 Qualified", 15 },
        { "FAL OSW Qualified", 16 },
        { "SMR Qualified", 17 },
        { "M27 Qualified", 18 },
        { "MTAR Qualified", 19 },
        { "Mk 48 Qualified", 20 },
        { "QBB LSW Qualified", 21 },
        { "LSAT Qualified", 22 },
        { "HAMR Qualified", 23 },
        { "Ballista Qualified", 24 },
        { "SVU-AS Qualified", 25 },
        { "DSR 50 Qualified", 26 },
        { "XPR-50 Qualified", 27 },
        { "R870 MCS Qualified", 28 },
        { "M1216 Qualified", 29 },
        { "S12 Qualified", 30 },
        { "KSG Qualified", 31 },
        { "SMAW Qualified", 32 },
        { "FHJ-18 AA Qualified", 33 },
        { "RPG Qualified", 34 },
        { "Assault Shield Qualified", 35 },
        { "Crossbow Qualified", 36 },
        { "Ballistic Knife Qualified", 37 },
        { "Peacekeeper Qualified", 260 },
        { "Elite Member", 257 },
        { "Elite Founder", 258 },
        { "Default Emblem", 259 },
        { "Crushing Victory", 38 },
        { "Crushing Victory ", 39 },
        { "Crushing Victory  ", 40 },
        { "Crushing Victory   ", 41 },
        { "Crushing Victory    ", 42 },
        { "Shutout", 43 },
        { "Shutout ", 44 },
        { "Crushing Victory     ", 45 },
        { "Annihilation Victory", 46 },
        { "Relentless", 47 },
        { "Triple Kill", 48 },
        { "Avenger", 49 },
        { "Savior", 50 },
        { "Unstoppable", 51 },
        { "Ninja", 52 },
        { "Last Man Standing", 53 },
        { "The Finisher", 54 },
        { "Shutout Round", 55 },
        { "Bomb Protector", 56 },
        { "Interruption", 57 },
        { "Bomb Protector ", 58 },
        { "Interruption ", 59 },
        { "Super Star", 60 },
        { "Double Denied", 61 },
        { "Bravo Hot", 62 },
        { "Alpha Lockdown", 63 },
        { "Bravo Lockdown", 64 },
        { "Charlie Lockdown", 65 },
        { "Synchronized Attack", 66 },
        { "Point Man", 67 },
        { "Zone Sweep", 68 },
        { "Trick Shot", 69 },
        { "Clean House", 70 },
        { "Slice 'n Dice", 71 },
        { "Wet Work", 72 },
        { "Situation Critical", 73 },
        { "Far Sighted", 74 },
        { "Tick Tick Boom", 75 },
        { "Pistoleer", 76 },
        { "Say Hello", 77 },
        { "Headhunter", 78 },
        { "Sharpshooter", 79 },
        { "Close Quarters Expert", 80 },
        { "Counter Trapper", 81 },
        { "Surprise Package", 82 },
        { "Counter Hacker", 83 },
        { "Aircraft Hunter", 84 },
        { "Clean Sweep", 85 },
        { "Grab n Go", 86 },
        { "Protected Kill", 87 },
        { "Close Call", 88 },
        { "Arch Nemesis", 89 },
        { "Circus Act", 90 },
        { "Found Kills", 91 },
        { "Short Fuse", 92 },
        { "High Voltage", 93 },
        { "Follow Through", 94 },
        { "Stick Around", 95 },
        { "Hail Mary", 96 },
        { "Brutal Killer", 97 },
        { "Fury Killer", 98 },
        { "Frenzy Killer", 99 },
        { "Super Killer", 100 },
        { "All Clear", 101 },
        { "Assisted Homicide", 102 },
        { "Backdraft", 103 },
        { "Guerilla Warfare", 104 },
        { "Vandalism", 105 },
        { "Action Hero", 106 },
        { "Commando", 107 },
        { "Perk Greed", 108 },
        { "Danger Close", 109 },
        { "Overkill", 110 },
        { "Gunfighter", 111 },
        { "Killjoy", 112 },
        { "Pest Control", 113 },
        { "Drones Eliminated", 114 },
        { "Dog Pound", 115 },
        { "Down Dog", 116 },
        { "Opportunistic", 117 },
        { "Maximum Payload", 118 },
        { "Anti-Swatter", 119 },
        { "Threat Neutralized", 120 },
        { "Special Delivery", 121 },
        { "RC Multi Bomber", 122 },
        { "Heavy Cover", 123 },
        { "Thumper", 124 },
        { "Shredder", 125 },
        { "Focus Fire", 126 },
        { "Tracker", 127 },
        { "Guide Dogs", 128 },
        { "Hard Counter", 129 },
        { "Overcooked", 130 },
        { "Cancelled Out", 131 },
        { "Make It Rain", 132 },
        { "Got Your Back", 133 },
        { "Small Game Hunter", 134 },
        { "Big Game Hunter", 135 },
        { "Thief", 136 },
        { "Merciless", 253 },
        { "Ruthless", 254 },
        { "Hard to Kill", 255 },
        { "Invincible", 256 },
    };

    struct editor_layer
    {
        std::string name;
        float x = editor_canvas_center;
        float y = editor_canvas_center;
        float rotate = 0.0f;
        float hue = 0.0f;
        float saturation = 0.0f;
        float brightness = 1.0f;
        float alpha = 1.0f;
        float scalex = 1.0f;
        float scaley = 1.0f;
    };

    static int editor_icon_id(const std::string& name)
    {
        for (const editor_icon& icon : editor_icons)
        {
            if (name == icon.name)
                return icon.id;
        }
        return empty_icon;
    }

    static bool is_load_code_char(char c)
    {
        return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')
            || c == '-' || c == '_' || c == '+' || c == '/' || c == '=';
    }

    static std::string trim(const std::string& text)
    {
        const std::size_t first = text.find_first_not_of(" \t\r\n");
        if (first == std::string::npos)
            return {};
        const std::size_t last = text.find_last_not_of(" \t\r\n");
        return text.substr(first, last - first + 1);
    }

    static std::string extract_load_code(const std::string& text)
    {
        std::string candidate;
        std::size_t start = 0;
        while (start <= text.size())
        {
            std::size_t end = text.find('\n', start);
            if (end == std::string::npos)
                end = text.size();
            const std::string line = trim(text.substr(start, end - start));
            start = end + 1;

            if (line.empty() || line.compare(0, 2, "//") == 0)
                continue;

            const std::size_t loadParam = line.find("load=");
            if (loadParam != std::string::npos)
            {
                const std::size_t codeStart = loadParam + 5;
                const std::size_t codeEnd = line.find_first_of(" &#\"'", codeStart);
                return line.substr(codeStart, codeEnd == std::string::npos ? std::string::npos : codeEnd - codeStart);
            }

            if (!candidate.empty())
                return {};
            candidate = line;
        }

        if (candidate.size() < load_code_min_length)
            return {};
        for (const char c : candidate)
        {
            if (!is_load_code_char(c))
                return {};
        }
        return candidate;
    }

    static int base64_value(char c)
    {
        if (c >= 'A' && c <= 'Z') return c - 'A';
        if (c >= 'a' && c <= 'z') return c - 'a' + 26;
        if (c >= '0' && c <= '9') return c - '0' + 52;
        if (c == '+' || c == '-') return 62;
        if (c == '/' || c == '_') return 63;
        return -1;
    }

    static bool decode_base64(const std::string& text, std::string& out)
    {
        unsigned int buffer = 0;
        int bits = 0;
        for (const char c : text)
        {
            if (c == '=')
                break;
            const int value = base64_value(c);
            if (value < 0)
                return false;
            buffer = (buffer << 6) | static_cast<unsigned int>(value);
            bits += 6;
            if (bits >= 8)
            {
                bits -= 8;
                out.push_back(static_cast<char>((buffer >> bits) & 0xFF));
            }
        }
        return !out.empty();
    }

    static bool decode_utf8_bytes(const std::string& text, std::string& out)
    {
        for (std::size_t i = 0; i < text.size(); ++i)
        {
            const auto c = static_cast<unsigned char>(text[i]);
            if (c < 0x80)
            {
                out.push_back(static_cast<char>(c));
                continue;
            }
            if ((c & 0xE0) != 0xC0 || i + 1 >= text.size())
                return false;
            const auto next = static_cast<unsigned char>(text[i + 1]);
            if ((next & 0xC0) != 0x80)
                return false;
            const unsigned int codePoint = ((c & 0x1Fu) << 6) | (next & 0x3Fu);
            if (codePoint > 0xFF)
                return false;
            out.push_back(static_cast<char>(codePoint));
            ++i;
        }
        return true;
    }

    class json_reader
    {
    public:
        explicit json_reader(const char* text) : p_(text) {}

        bool read_editor_stack(std::vector<editor_layer>& layers)
        {
            if (!expect('{'))
                return false;
            if (consume('}'))
                return true;

            do
            {
                std::string key;
                if (!read_string(key) || !expect(':'))
                    return false;
                if (key == "stack")
                {
                    if (!read_stack(layers))
                        return false;
                }
                else if (!skip_value(0))
                {
                    return false;
                }
            } while (consume(','));

            return expect('}');
        }

    private:
        static constexpr int max_depth = 32;
        const char* p_;

        void skip_ws()
        {
            while (*p_ == ' ' || *p_ == '\t' || *p_ == '\r' || *p_ == '\n')
                ++p_;
        }

        bool consume(char c)
        {
            skip_ws();
            if (*p_ != c)
                return false;
            ++p_;
            return true;
        }

        bool expect(char c)
        {
            return consume(c);
        }

        bool read_string(std::string& out)
        {
            if (!consume('"'))
                return false;
            while (*p_ && *p_ != '"')
            {
                char c = *p_++;
                if (c == '\\')
                {
                    const char escaped = *p_++;
                    switch (escaped)
                    {
                    case 'b': c = '\b'; break;
                    case 'f': c = '\f'; break;
                    case 'n': c = '\n'; break;
                    case 'r': c = '\r'; break;
                    case 't': c = '\t'; break;
                    case 'u':
                    {
                        unsigned int codePoint = 0;
                        for (int i = 0; i < 4; ++i)
                        {
                            const char h = *p_++;
                            codePoint <<= 4;
                            if (h >= '0' && h <= '9') codePoint |= h - '0';
                            else if (h >= 'a' && h <= 'f') codePoint |= h - 'a' + 10;
                            else if (h >= 'A' && h <= 'F') codePoint |= h - 'A' + 10;
                            else return false;
                        }
                        c = codePoint < 0x80 ? static_cast<char>(codePoint) : '?';
                        break;
                    }
                    case '\0':
                        return false;
                    default:
                        c = escaped;
                        break;
                    }
                }
                out.push_back(c);
            }
            return consume('"');
        }

        bool read_number(float& out)
        {
            skip_ws();
            char* end = nullptr;
            const double value = std::strtod(p_, &end);
            if (end == p_)
                return false;
            p_ = end;
            out = static_cast<float>(value);
            return true;
        }

        bool skip_value(int depth)
        {
            if (depth > max_depth)
                return false;

            skip_ws();
            if (*p_ == '"')
            {
                std::string ignored;
                return read_string(ignored);
            }
            if (*p_ == '{' || *p_ == '[')
            {
                const char close = *p_ == '{' ? '}' : ']';
                const bool isObject = *p_ == '{';
                ++p_;
                if (consume(close))
                    return true;
                do
                {
                    if (isObject)
                    {
                        std::string ignored;
                        if (!read_string(ignored) || !expect(':'))
                            return false;
                    }
                    if (!skip_value(depth + 1))
                        return false;
                } while (consume(','));
                return expect(close);
            }
            for (const char* literal : { "true", "false", "null" })
            {
                const std::size_t length = std::strlen(literal);
                if (std::strncmp(p_, literal, length) == 0)
                {
                    p_ += length;
                    return true;
                }
            }
            float ignored = 0.0f;
            return read_number(ignored);
        }

        bool read_layer(editor_layer& layer)
        {
            if (!expect('{'))
                return false;
            if (consume('}'))
                return true;

            do
            {
                std::string key;
                if (!read_string(key) || !expect(':'))
                    return false;

                float* target = nullptr;
                if (key == "x") target = &layer.x;
                else if (key == "y") target = &layer.y;
                else if (key == "rotate") target = &layer.rotate;
                else if (key == "hue") target = &layer.hue;
                else if (key == "saturation") target = &layer.saturation;
                else if (key == "brightness") target = &layer.brightness;
                else if (key == "alpha") target = &layer.alpha;
                else if (key == "scalex") target = &layer.scalex;
                else if (key == "scaley") target = &layer.scaley;

                if (key == "name")
                {
                    if (!read_string(layer.name))
                        return false;
                }
                else if (target)
                {
                    if (!read_number(*target))
                        return false;
                }
                else if (!skip_value(1))
                {
                    return false;
                }
            } while (consume(','));

            return expect('}');
        }

        bool read_stack(std::vector<editor_layer>& layers)
        {
            if (!expect('['))
                return false;
            if (consume(']'))
                return true;

            do
            {
                editor_layer layer;
                if (!read_layer(layer))
                    return false;
                layers.push_back(std::move(layer));
            } while (consume(','));

            return expect(']');
        }
    };

    static void hsv_to_rgb(float h, float s, float v, float* rgb)
    {
        const int sector = static_cast<int>(std::floor(h * 6.0f));
        const float f = h * 6.0f - static_cast<float>(sector);
        const float p = v * (1.0f - s);
        const float q = v * (1.0f - f * s);
        const float t = v * (1.0f - (1.0f - f) * s);

        switch (((sector % 6) + 6) % 6)
        {
        case 0: rgb[0] = v; rgb[1] = t; rgb[2] = p; break;
        case 1: rgb[0] = q; rgb[1] = v; rgb[2] = p; break;
        case 2: rgb[0] = p; rgb[1] = v; rgb[2] = t; break;
        case 3: rgb[0] = p; rgb[1] = q; rgb[2] = v; break;
        case 4: rgb[0] = t; rgb[1] = p; rgb[2] = v; break;
        default: rgb[0] = v; rgb[1] = p; rgb[2] = q; break;
        }
    }

    static float editor_scale_to_layer(float scale)
    {
        return std::log2(editor_icon_size * std::fmax(std::fabs(scale), editor_min_scale) / editor_canvas_size);
    }

    static emblem_layer convert_editor_layer(const editor_layer& source, int icon)
    {
        emblem_layer layer{};
        layer.icon = icon;

        hsv_to_rgb(source.hue, source.saturation, source.brightness, layer.color);
        layer.color[3] = std::fmin(std::fmax(source.alpha, 0.0f), 1.0f);

        layer.move[0] = (source.x - editor_canvas_center) / editor_canvas_size;
        layer.move[1] = (source.y - editor_canvas_center) / editor_canvas_size;
        layer.scale[0] = editor_scale_to_layer(source.scalex);
        layer.scale[1] = editor_scale_to_layer(source.scaley);

        const bool mirroredX = source.scalex < 0.0f;
        const bool mirroredY = source.scaley < 0.0f;
        layer.rotate = mirroredY ? source.rotate + 180.0f : source.rotate;
        layer.flip = mirroredX != mirroredY;

        normalize_layer(layer);
        return layer;
    }

    static bool import_load_code(const std::string& code)
    {
        const auto print = reinterpret_cast<com_printf_fn>(com_printf_addr);

        std::string encoded, compressed;
        if (!decode_base64(code, encoded) || !decode_utf8_bytes(encoded, compressed))
        {
            print(console_channel, "emblemImport: not a valid emblem load code\n");
            return false;
        }

        std::vector<char> json(load_code_max_json + 1, '\0');
        if (!reinterpret_cast<zlib_uncompress_fn>(zlib_uncompress_addr)(compressed.data(), static_cast<unsigned int>(compressed.size()),
            json.data(), static_cast<unsigned int>(load_code_max_json)))
        {
            print(console_channel, "emblemImport: emblem load code failed to decompress\n");
            return false;
        }

        std::vector<editor_layer> stack;
        if (!json_reader(json.data()).read_editor_stack(stack))
        {
            print(console_channel, "emblemImport: emblem load code has unreadable layer data\n");
            return false;
        }

        ensure_layers_loaded();
        for (auto& layer : s_layers)
            clear_layer(layer);

        int imported = 0;
        int skipped = 0;
        for (const editor_layer& source : stack)
        {
            const int icon = editor_icon_id(source.name);
            if (icon == empty_icon)
            {
                print(console_channel, "emblemImport: unknown shape '%s', skipped\n", source.name.c_str());
                ++skipped;
                continue;
            }
            if (imported >= layer_count)
            {
                ++skipped;
                continue;
            }
            s_layers[imported++] = convert_editor_layer(source, icon);
        }

        s_selectedLayer = -1;
        save_all_layers();
        print(console_channel, "emblemImport: imported %d layers from load code (%d skipped)\n", imported, skipped);
        return true;
    }

    static void __cdecl emblem_import_command()
    {
        std::string text;
        if (!filesystem::read_file(import_path, &text) || text.empty())
        {
            diag_log(__FUNCTION__ " nothing to import, paste an emblemDump into '%s'\n", import_path);
            return;
        }

        const std::string loadCode = extract_load_code(text);
        if (!loadCode.empty())
        {
            import_load_code(loadCode);
            return;
        }

        text.push_back('\n');
        Cbuf_AddText(0, text.c_str());
        diag_log(__FUNCTION__ " queued '%s' (%zu bytes)\n", import_path, text.size());
    }

    struct command_def
    {
        const char* name;
        void(__cdecl* handler)();
    };

    static constexpr command_def commands[] = {
        { "emblemSelect", &emblem_select_command },
        { "emblemClearAll", &emblem_clear_all_command },
        { "emblemClear", &emblem_clear_command },
        { "emblemDelete", &emblem_delete_command },
        { "emblemIcon", &emblem_icon_command },
        { "emblemPalette", &emblem_palette_command },
        { "emblemMove", &emblem_move_command },
        { "emblemScale", &emblem_scale_command },
        { "emblemRotate", &emblem_rotate_command },
        { "emblemFlip", &emblem_flip_command },
        { "emblemToggleFlip", &emblem_toggle_flip_command },
        { "emblemOutline", &emblem_outline_command },
        { "emblemToggleOutline", &emblem_toggle_outline_command },
        { "emblemOutlineColor", &emblem_outline_color_command },
        { "emblemMoveLayerRelative", &emblem_move_layer_relative_command },
        { "emblemSetProfile", &emblem_noop_command },
        { "emblemClearDefaults", &emblem_noop_command },
        { "emblemDump", &emblem_dump_command },
        { "emblemImport", &emblem_import_command },
    };

    static std::uint8_t s_commandNodes[std::size(commands)][32]{};

    static void register_dvars()
    {
        const auto registerString = reinterpret_cast<dvar_register_string_fn>(dvar_register_string_addr);
        for (const std::string& name : layer_dvar_names())
            registerString(name.c_str(), "", DVAR_ARCHIVE, "Emblem layer");
    }

    static void register_commands()
    {
        const auto find = reinterpret_cast<cmd_find_command_fn>(cmd_find_command_addr);
        const auto add = reinterpret_cast<cmd_add_command_fn>(cmd_add_command_addr);
        for (std::size_t i = 0; i < std::size(commands); ++i)
        {
            if (!find(commands[i].name))
                add(commands[i].name, reinterpret_cast<void*>(commands[i].handler), s_commandNodes[i]);
        }
    }

    static bool file_matches(const std::string& source, const std::string& target)
    {
        WIN32_FILE_ATTRIBUTE_DATA sourceData{};
        WIN32_FILE_ATTRIBUTE_DATA targetData{};
        if (!GetFileAttributesExA(source.c_str(), GetFileExInfoStandard, &sourceData))
            return true;
        if (!GetFileAttributesExA(target.c_str(), GetFileExInfoStandard, &targetData))
            return false;
        return sourceData.nFileSizeLow == targetData.nFileSizeLow
            && sourceData.nFileSizeHigh == targetData.nFileSizeHigh
            && CompareFileTime(&sourceData.ftLastWriteTime, &targetData.ftLastWriteTime) <= 0;
    }

    static bool install_zone(const char* name)
    {
        for (const char* extension : zone_extensions)
        {
            const std::string source = std::string(zone_source_dir) + name + extension;
            const std::string target = std::string(zone_target_dir) + name + extension;
            if (!filesystem::file_exists(source) || file_matches(source, target))
                continue;
            if (CopyFileA(source.c_str(), target.c_str(), FALSE))
                diag_log(__FUNCTION__ " installed '%s'\n", target.c_str());
            else
                diag_log(__FUNCTION__ " failed to install '%s' (%lu)\n", target.c_str(), GetLastError());
        }
        return filesystem::file_exists(std::string(zone_target_dir) + name + zone_extensions[0]);
    }

    static bool install_part(const std::string& name)
    {
        const std::string source = part_source_dir + name + part_extension;
        const std::string target = zone_target_dir + name + part_extension;
        if (!file_matches(source, target) && !CopyFileA(source.c_str(), target.c_str(), FALSE))
        {
            diag_log(__FUNCTION__ " failed to install '%s' (%lu)\n", target.c_str(), GetLastError());
            return false;
        }
        return filesystem::file_exists(target);
    }

    static void install_part_files()
    {
        if (!filesystem::directory_exists(part_source_dir))
        {
            diag_log(__FUNCTION__ " '%s' is missing\n", part_source_dir);
            return;
        }

        const std::string extension = part_extension;
        for (const std::string& path : filesystem::list_files(part_source_dir))
        {
            const std::size_t slash = path.find_last_of('/');
            const std::string file = slash == std::string::npos ? path : path.substr(slash + 1);
            if (file.size() <= extension.size() || file.compare(file.size() - extension.size(), extension.size(), extension) != 0)
                continue;
            const std::string name = file.substr(0, file.size() - extension.size());
            if (install_part(name))
                s_availableParts.insert(name);
        }
        diag_log(__FUNCTION__ " %u emblem part zone(s) available\n", static_cast<unsigned int>(s_availableParts.size()));
    }

    static void install_zone_files()
    {
        s_emblemZoneAvailable = install_zone(emblem_zone_name);
        s_emblemIconsZoneAvailable = install_zone(emblem_icons_zone_name);
        install_part_files();
        s_levelWeaponZoneAvailable.store(install_zone(level_weapon_zone_name));
        s_zoneFilesReady.store(true);
    }

    static std::uint32_t fnv1a_lower(const char* text)
    {
        std::uint32_t hash = fnv1a_offset_basis;
        for (const char* c = text; *c; ++c)
        {
            const unsigned char lower = static_cast<unsigned char>((*c >= 'A' && *c <= 'Z') ? *c - 'A' + 'a' : *c);
            hash = (hash ^ lower) * fnv1a_prime;
        }
        return hash;
    }

    static bool emblem_layers_used()
    {
        ensure_layers_loaded();
        for (const emblem_layer& layer : s_layers)
        {
            if (layer.icon != empty_icon)
                return true;
        }
        return false;
    }

    static const char* selected_card_zone()
    {
        static char s_cardZoneName[16]{};
        const dvar_t* const card = Dvar_FindVar(calling_card_dvar_name);
        if (!card || !card->current.string || !*card->current.string)
            return nullptr;
        std::snprintf(s_cardZoneName, sizeof(s_cardZoneName), "%s%08x", card_zone_prefix, fnv1a_lower(card->current.string));
        return s_availableParts.count(s_cardZoneName) != 0 ? s_cardZoneName : nullptr;
    }

    static void update_zone()
    {
        if (s_bootstrapRequested || !s_zoneFilesReady.load())
            return;

        const auto isLoaded = reinterpret_cast<zone_query_fn>(is_zone_loaded_addr);
        if (!isLoaded(frontend_zone_name))
            return;

        zone_info zones[3]{};
        unsigned int zoneCount = 0;
        if (s_levelWeaponZoneAvailable.load() && !isLoaded(level_weapon_zone_name))
            zones[zoneCount++] = zone_info{ level_weapon_zone_name, level_weapon_zone_alloc_flags, zone_free_flags };
        if (mods::level_zone_available() && !isLoaded(mods::level_zone_name()))
            zones[zoneCount++] = zone_info{ mods::level_zone_name(), level_weapon_zone_alloc_flags, zone_free_flags };
        if (s_emblemZoneAvailable && !isLoaded(emblem_zone_name))
            zones[zoneCount++] = zone_info{ emblem_zone_name, level_weapon_zone_alloc_flags, zone_free_flags };
        if (zoneCount == 0)
            return;
        if (!reinterpret_cast<zone_flag_query_fn>(is_zone_flag_loaded_addr)(common_zone_flags))
            return;
        if (*reinterpret_cast<const volatile int*>(lui_initialized_addr) == 0)
            return;

        const bool cinematicActive = *reinterpret_cast<const volatile int*>(cinematic_playing_addr) != 0
            || *reinterpret_cast<const volatile int*>(cinematic_pending_addr) != 0;
        s_idleChecks = cinematicActive ? 0 : s_idleChecks + 1;
        if (s_idleChecks < required_idle_checks)
            return;

        s_bootstrapRequested = true;
        reinterpret_cast<load_zones_fn>(load_zones_addr)(zones, zoneCount, 0);
        for (unsigned int i = 0; i < zoneCount; ++i)
            diag_log(__FUNCTION__ " requested load of zone '%s'\n", zones[i].name);
    }

    constexpr std::uintptr_t db_verify_zone_signature_addr = 0x5720C0;
    constexpr std::uintptr_t db_copy_info_count_addr = 0xFF0D9C;
    constexpr int unsigned_zone_copy_info_penalty = 2048;

    static utils::detour s_verifyZoneSignatureDetour;

    static int __cdecl verify_zone_signature_hook()
    {
        auto& copyInfoCount = *reinterpret_cast<volatile int*>(db_copy_info_count_addr);
        const int countBefore = copyInfoCount;
        const int result = s_verifyZoneSignatureDetour.invoke<int>();
        if (copyInfoCount == countBefore + unsigned_zone_copy_info_penalty)
        {
            copyInfoCount = countBefore;
            diag_log(__FUNCTION__ " unsigned zone accepted\n");
        }
        return result;
    }

    constexpr std::uintptr_t db_lock_enter_addr = 0x751CC0;
    constexpr std::uintptr_t db_lock_leave_addr = 0x751D00;
    constexpr int db_lock_index = 67;
    constexpr std::uintptr_t zone_table_addr = 0x13D4F08;
    constexpr std::size_t zone_stride = 72;
    constexpr std::size_t zone_flags_offset = 0x40;
    constexpr std::size_t zone_state_offset = 0x44;
    constexpr unsigned int first_zone_slot = 1;
    constexpr unsigned int zone_slot_count = 129;
    constexpr int zone_state_loading = 2;
    constexpr int zone_state_loaded = 3;
    constexpr std::uintptr_t asset_hash_table_addr = 0xFB8120;
    constexpr std::uintptr_t asset_entry_pool_addr = 0x10E92C8;
    constexpr std::size_t asset_hash_size = 30000;
    constexpr std::size_t asset_entry_size = 16;
    constexpr std::size_t asset_entry_zone_offset = 8;
    constexpr std::size_t asset_entry_by_name_offset = 9;
    constexpr std::size_t asset_entry_next_offset = 10;
    constexpr std::size_t asset_entry_override_offset = 12;

    using db_lock_fn = void(__cdecl*)(int);

    static unsigned int clear_by_name_flags(std::uint8_t* entries, std::uint16_t index, const bool* emblemZones)
    {
        unsigned int cleared = 0;
        while (index != 0)
        {
            std::uint8_t* const entry = entries + index * asset_entry_size;
            if (emblemZones[entry[asset_entry_zone_offset]] && entry[asset_entry_by_name_offset] != 0)
            {
                entry[asset_entry_by_name_offset] = 0;
                ++cleared;
            }
            index = *reinterpret_cast<const std::uint16_t*>(entry + asset_entry_override_offset);
        }
        return cleared;
    }

    static void release_emblem_stubs()
    {
        reinterpret_cast<db_lock_fn>(db_lock_enter_addr)(db_lock_index);

        bool emblemZones[256]{};
        bool anyZone = false;
        for (unsigned int slot = first_zone_slot; slot < zone_slot_count; ++slot)
        {
            const std::uintptr_t zone = zone_table_addr + slot * zone_stride;
            const int state = *reinterpret_cast<const int*>(zone + zone_state_offset);
            if (state != zone_state_loading && state != zone_state_loaded)
                continue;
            const char* const name = reinterpret_cast<const char*>(zone);
            if (_stricmp(name, emblem_zone_name) == 0 || _stricmp(name, emblem_icons_zone_name) == 0
                || _strnicmp(name, card_zone_prefix, std::strlen(card_zone_prefix)) == 0)
            {
                emblemZones[slot] = true;
                anyZone = true;
            }
        }

        unsigned int cleared = 0;
        if (anyZone)
        {
            auto* const buckets = reinterpret_cast<const std::uint16_t*>(asset_hash_table_addr);
            auto* const entries = reinterpret_cast<std::uint8_t*>(asset_entry_pool_addr);
            for (std::size_t bucket = 0; bucket < asset_hash_size; ++bucket)
            {
                for (std::uint16_t index = buckets[bucket]; index != 0;)
                {
                    cleared += clear_by_name_flags(entries, index, emblemZones);
                    index = *reinterpret_cast<const std::uint16_t*>(entries + index * asset_entry_size + asset_entry_next_offset);
                }
            }
        }

        reinterpret_cast<db_lock_fn>(db_lock_leave_addr)(db_lock_index);
        diag_log(__FUNCTION__ " cleared by-name flags on %u emblem asset(s)\n", cleared);
    }

    static utils::detour s_loadZonesDetour;

    static int __cdecl load_zones_hook(zone_info* zones, unsigned int count, int sync)
    {
        if (!zones || count == 0 || count > max_level_zone_batch)
            return s_loadZonesDetour.invoke<int>(zones, count, sync);

        bool loadsLevel = false;
        bool loadsFrontend = false;
        unsigned int expandedCount = 0;
        for (unsigned int i = 0; i < count; ++i)
        {
            if (zones[i].name && (_stricmp(zones[i].name, level_weapon_zone_name) == 0 || _stricmp(zones[i].name, mods::level_zone_name()) == 0))
                return s_loadZonesDetour.invoke<int>(zones, count, sync);
            if (zones[i].name && zones[i].allocFlags == level_zone_alloc_flags)
            {
                loadsLevel = true;
                loadsFrontend = loadsFrontend || _stricmp(zones[i].name, frontend_zone_name) == 0;
            }
            expandedCount += 1 + ((zones[i].allocFlags & engine_expanded_zone_flags) != 0 ? engine_zone_expansion : 0);
        }
        if (!loadsLevel)
            return s_loadZonesDetour.invoke<int>(zones, count, sync);

        const bool filesReady = s_zoneFilesReady.load();
        const char* extras[4]{};
        unsigned int extraCount = 0;
        if (s_levelWeaponZoneAvailable.load())
            extras[extraCount++] = level_weapon_zone_name;
        if (mods::level_zone_available())
            extras[extraCount++] = mods::level_zone_name();
        if (filesReady && loadsFrontend && s_emblemZoneAvailable)
            extras[extraCount++] = emblem_zone_name;
        if (filesReady && !loadsFrontend && s_emblemIconsZoneAvailable && emblem_layers_used())
            extras[extraCount++] = emblem_icons_zone_name;
        if (filesReady && !loadsFrontend)
        {
            if (const char* const card = selected_card_zone())
                extras[extraCount++] = card;
        }

        if (extraCount == 0)
            return s_loadZonesDetour.invoke<int>(zones, count, sync);
        while (extraCount > 0 && (count + extraCount > max_level_zone_batch || expandedCount + extraCount > max_engine_zone_batch))
            --extraCount;
        if (extraCount == 0)
        {
            diag_log(__FUNCTION__ " zone batch of %u has no room for redux zones\n", count);
            return s_loadZonesDetour.invoke<int>(zones, count, sync);
        }

        release_emblem_stubs();

        zone_info batch[max_level_zone_batch]{};
        unsigned int batchCount = 0;
        for (unsigned int i = 0; i < count; ++i)
            batch[batchCount++] = zones[i];
        for (unsigned int i = 0; i < extraCount; ++i)
        {
            batch[batchCount++] = zone_info{ extras[i], level_weapon_zone_alloc_flags, 0 };
            diag_log(__FUNCTION__ " adding '%s' to level load\n", extras[i]);
        }
        return s_loadZonesDetour.invoke<int>(batch, batchCount, sync);
    }

    class component final : public component_interface
    {
    public:
        void pre_startup() override
        {
            const bool loadZonesOk = s_loadZonesDetour.attach(reinterpret_cast<void*>(load_zones_addr), reinterpret_cast<void*>(&load_zones_hook));
            diag_log(__FUNCTION__ " load zones hook (0x58DAC0) attach returned %s\n", loadZonesOk ? "true" : "false");

            const bool ok = s_verifyZoneSignatureDetour.attach(reinterpret_cast<void*>(db_verify_zone_signature_addr), reinterpret_cast<void*>(&verify_zone_signature_hook));
            diag_log(__FUNCTION__ " zone signature hook (0x5720C0) attach returned %s\n", ok ? "true" : "false");
        }

        void pre_shutdown() override
        {
            s_verifyZoneSignatureDetour.detach();
            s_loadZonesDetour.detach();
        }

        void post_startup() override
        {
            scheduler::once([]()
            {
                install_zone_files();
            }, scheduler::pipeline::async, 0ms);

            scheduler::once([]()
            {
                register_dvars();
                register_commands();
            }, scheduler::pipeline::main, 0ms);

            scheduler::loop([]()
            {
                update_zone();
            }, scheduler::pipeline::main, 1000ms);
        }
    };
}

REGISTER_COMPONENT(emblems::component)
