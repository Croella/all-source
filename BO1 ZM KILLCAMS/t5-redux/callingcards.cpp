#include "pch.h"

#include <atomic>
#include <cctype>
#include <cmath>
#include <list>
#include <mutex>
#include <string>
#include <unordered_map>

// MP calling cards (emblem_bg_*), rank icons (rank_*) and emblem icons (em_*) in SP. Their images ship in the shared
// iwds (iw_04 / iw_05), but the Material assets only exist in MP's fastfiles. When SP can't find
// one of those materials, it gets built here: a copy of the "white" 2D UI material with its
// texture swapped for the image loaded from images/<name>.iwi.
//
// Animated cards are frames stacked vertically in one image. MP animates them in the
// sw4_2d_anim_icon_pingpong pixel shader; SP has no such shader, so the same frame is picked on
// the CPU and the stretch-pic's UVs are narrowed to it.
namespace callingcards
{
    constexpr std::uintptr_t material_register_handle_addr = 0x6D4080;
    constexpr std::uintptr_t image_load_addr = 0x737270;
    constexpr std::uintptr_t r_add_cmd_draw_stretch_pic_w_addr = 0x6D5DD0;
    constexpr const char* template_material = "white";
    constexpr const char* default_material = "$default";
    constexpr int template_image_track = 3;
    // Track 0, like the engine's own code images ($white): never purged on a level change, so the
    // materials built on them stay valid for the whole process.
    constexpr int card_image_track = 0;

    // Material (r_material.h, same layout as MP's PDB).
    constexpr std::size_t material_size = 0xC0;
    constexpr std::size_t material_name_offset = 0x0;
    constexpr std::size_t material_texture_count_offset = 0xAA;
    constexpr std::size_t material_texture_table_offset = 0xB4;
    constexpr std::size_t texture_def_size = 0x10;
    constexpr std::size_t texture_def_semantic_offset = 0x7;
    constexpr std::size_t texture_def_image_offset = 0xC;

    // Calling cards, rank icons, emblem icons.
    constexpr const char* card_prefixes[] = { "emblem_bg_", "rank_", "em_" };

    // The constant table of MP's sw4_2d_anim_icon_pingpong materials (raw/materials/<name>).
    struct anim_params
    {
        const char* name;
        float numFrames;
        float animSpeed;
        float firstFrame;
        float lastFrame;
        float startDelay;
        float endDelay;
    };

    static const anim_params s_animatedCards[] = {
        { "emblem_bg_prestige15", 16.0f, 1.5f, 0.0f, 15.0f, 1.0f, 8.0f },
    };

    // Filled in as the materials are built; read lock-free by the draw hook.
    struct animated_material
    {
        std::atomic<const std::uint8_t*> material{ nullptr };
        const anim_params* params = nullptr;
    };

    static animated_material s_animated[std::size(s_animatedCards)];

    using material_register_handle_fn = std::uint8_t*(__cdecl*)(const char* name, int imageTrack);

    struct card_material
    {
        // Built here, or null when the name is a real SP material (or has no image).
        std::uint8_t* material = nullptr;
    };

    static utils::detour s_registerHandleDetour;
    static utils::detour s_stretchPicDetour;
    static std::mutex s_mutex;
    static std::unordered_map<std::string, card_material> s_cards;
    static std::list<std::string> s_names;

    static bool is_card_name(const char* name)
    {
        for (const char* const prefix : card_prefixes)
        {
            if (_strnicmp(name, prefix, std::strlen(prefix)) == 0)
                return true;
        }
        return false;
    }

    static std::uint8_t* register_original(const char* name, int imageTrack)
    {
        return s_registerHandleDetour.invoke<std::uint8_t*>(name, imageTrack);
    }

    // Image_Load(imageTrack@ecx, semantic@edx, name): Image_Alloc + Image_LoadFromFile, the
    // fallback Image_Register uses when an image isn't in a fastfile.
    static void* image_load(int imageTrack, int semantic, const char* name)
    {
        void* image = nullptr;
        __asm
        {
            mov ecx, imageTrack
            mov edx, semantic
            push name
            mov eax, 0x737270 // image_load_addr
            call eax
            add esp, 4
            mov image, eax
        }
        return image;
    }

    static std::uint8_t* build_material(const char* name)
    {
        const std::uint8_t* const source = register_original(template_material, template_image_track);
        if (!source)
            return nullptr;
        const std::uint8_t textureCount = source[material_texture_count_offset];
        const std::uint8_t* const sourceTextures = *reinterpret_cast<std::uint8_t* const*>(source + material_texture_table_offset);
        if (!textureCount || !sourceTextures)
            return nullptr;

        void* const image = image_load(card_image_track, sourceTextures[texture_def_semantic_offset], name);
        if (!image)
            return nullptr;

        std::uint8_t* const material = new std::uint8_t[material_size];
        std::memcpy(material, source, material_size);
        const char* const storedName = s_names.emplace_back(name).c_str();
        std::memcpy(material + material_name_offset, &storedName, sizeof(storedName));

        std::uint8_t* const textures = new std::uint8_t[textureCount * texture_def_size];
        std::memcpy(textures, sourceTextures, textureCount * texture_def_size);
        for (std::uint8_t i = 0; i < textureCount; ++i)
            std::memcpy(textures + i * texture_def_size + texture_def_image_offset, &image, sizeof(image));
        std::memcpy(material + material_texture_table_offset, &textures, sizeof(textures));
        return material;
    }

    // Whether the engine's lookup found the real material rather than the $default stand-in.
    static const void* first_image(const std::uint8_t* material)
    {
        if (!material || !material[material_texture_count_offset])
            return nullptr;
        const std::uint8_t* const textures = *reinterpret_cast<std::uint8_t* const*>(material + material_texture_table_offset);
        if (!textures)
            return nullptr;
        const void* image = nullptr;
        std::memcpy(&image, textures + texture_def_image_offset, sizeof(image));
        return image;
    }

    // Whether the engine's lookup found a real material. A missing one comes back as a copy of
    // $default registered under the requested name, so the name proves nothing; its image does.
    static bool is_real(const std::uint8_t* material, int imageTrack)
    {
        if (!material)
            return false;
        const std::uint8_t* const fallback = register_original(default_material, imageTrack);
        return material != fallback && first_image(material) != first_image(fallback);
    }

    static std::uint8_t* __cdecl material_register_handle_hook(const char* name, int imageTrack)
    {
        if (!name || !*name || !is_card_name(name))
            return register_original(name, imageTrack);

        std::lock_guard lock(s_mutex);
        std::string key = name;
        for (char& c : key)
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        if (const auto it = s_cards.find(key); it != s_cards.end())
            return it->second.material ? it->second.material : register_original(name, imageTrack);

        card_material& card = s_cards[key];
        std::uint8_t* const native = register_original(name, imageTrack);
        if (is_real(native, imageTrack))
        {
            diag_log("callingcards: '%s' is a real SP material, leaving it\n", key.c_str());
            return native;
        }
        card.material = build_material(key.c_str());
        if (card.material)
        {
            for (std::size_t i = 0; i < std::size(s_animatedCards); ++i)
            {
                if (key == s_animatedCards[i].name)
                {
                    s_animated[i].params = &s_animatedCards[i];
                    s_animated[i].material.store(card.material);
                }
            }
        }
        diag_log("callingcards: %s '%s'\n", card.material ? "built" : "no image for", key.c_str());
        return card.material ? card.material : native;
    }

    // sw4_2d_anim_icon_pingpong's frame: a triangle wave over EndDelay (AnimSpeed-scaled seconds)
    // that holds the first frame for StartDelay around its middle, plays to the last frame, and
    // holds that at the ends.
    static float anim_frame(const anim_params& anim, float seconds)
    {
        const float t = seconds * anim.animSpeed;
        const float wave = std::fabs(std::fmod(t / anim.endDelay, 1.0f) * anim.endDelay - 0.5f * anim.endDelay);
        const float progress = std::fmin(std::fmax(wave - anim.startDelay, 0.0f), 0.99f);
        const float span = std::floor(anim.lastFrame - anim.firstFrame) + 1.0f;
        return std::floor(progress * span) + anim.firstFrame;
    }

    static const anim_params* animation_of(const std::uint8_t* material)
    {
        if (!material)
            return nullptr;
        for (const animated_material& entry : s_animated)
        {
            if (entry.material.load() == material)
                return entry.params;
        }
        return nullptr;
    }

    // R_AddCmdDrawStretchPicW(x, y, w0, w, h, s0, t0, s1, t1, color, material).
    static int __cdecl stretch_pic_hook(float x, float y, float w0, float w, float h, float s0, float t0, float s1, float t1, const float* color, const std::uint8_t* material)
    {
        if (const anim_params* const anim = animation_of(material))
        {
            const float frame = anim_frame(*anim, static_cast<float>(GetTickCount64() % 3600000ull) / 1000.0f);
            t0 = (frame + t0) / anim->numFrames;
            t1 = (frame + t1) / anim->numFrames;
        }
        return s_stretchPicDetour.invoke<int>(x, y, w0, w, h, s0, t0, s1, t1, color, material);
    }

    class component final : public component_interface
    {
    public:
        void post_startup() override
        {
            const bool ok = s_registerHandleDetour.attach(reinterpret_cast<void*>(material_register_handle_addr), reinterpret_cast<void*>(&material_register_handle_hook));
            const bool stretchOk = s_stretchPicDetour.attach(reinterpret_cast<void*>(r_add_cmd_draw_stretch_pic_w_addr), reinterpret_cast<void*>(&stretch_pic_hook));
            diag_log(__FUNCTION__ " Material_RegisterHandle hook %s, R_AddCmdDrawStretchPicW hook %s\n", ok ? "true" : "false", stretchOk ? "true" : "false");
        }

        void pre_shutdown() override
        {
            s_stretchPicDetour.detach();
            s_registerHandleDetour.detach();
        }
    };
}

REGISTER_COMPONENT(callingcards::component)
