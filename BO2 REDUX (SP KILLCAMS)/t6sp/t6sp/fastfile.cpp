#include "pch.h"
#include "fastfile.h"
#include "scheduler.h"
#include "detour.h"

#include <cstdint>
#include <string>

namespace fastfile
{
    // The real "load these zones/fastfiles now" function -- confirmed via
    // decompiling TWO independent real call sites: sub_58DAC0 is what the
    // engine's own "loadzone" dev console command ultimately reaches, AND
    // it's exactly what the GSC-callable PrecacheFastFile(name, type)
    // builtin's native handler (sub_7961C0) calls, building the identical
    // {name, type, 0} triple and invoking sub_58DAC0(&entry, 1, 0). Since
    // PrecacheFastFile feeds it a transient, VM-owned string argument in the
    // retail path, sub_58DAC0 (or what it calls into) must copy the name
    // internally rather than holding onto the caller's pointer -- so a
    // temporary std::string's c_str() here is exactly as safe as what the
    // engine's own script builtin already relies on.
    constexpr std::uintptr_t load_zones_addr = 0x58DAC0;

    struct zone_entry
    {
        const char* name;
        int type;
        int unused;
    };

    using load_zones_fn = int(__cdecl*)(zone_entry*, unsigned int, int);

    // DO NOT set this to 0 -- tried that (2026-09-25) to mathematically skip
    // sub_58DAC0's "evict stuff to make room" pass (bitmask-gated against a
    // per-type memory-budget table; 0 ANDs to zero against everything). It
    // did skip the Sys_Error guards ("Cannot unload collision/world while it
    // is in use", hit with 0x8000 and 128 respectively, at both the main
    // menu and mid-gameplay), but the result was WORSE: a hard crash inside
    // ntdll.dll on a WRITE access violation, the classic signature of the
    // Windows heap manager detecting corruption during a free/alloc. That
    // reservation pass was evidently necessary for memory safety, not just
    // an obstacle -- skipping it let the real asset load proceed into pools
    // that were never properly sized for this zone's content. All THREE
    // values tried (0x8000, 128, 0) are confirmed unsafe for hot-loading an
    // extra zone into an already-running session via this function. Pending
    // a fundamentally different approach (e.g. declaring the zone as part of
    // a level's own dependency list so it loads during that level's own,
    // already-necessary reservation pass, instead of on-demand afterward).
    constexpr int zone_type_default = 0x8000;

    static void load_zone_now(const std::string& name)
    {
        zone_entry entry{ name.c_str(), zone_type_default, 0 };
        reinterpret_cast<load_zones_fn>(load_zones_addr)(&entry, 1, 0);
        diag_log(__FUNCTION__ " requested load of zone '%s'\n", name.c_str());
    }

    void load_zone(const char* name)
    {
        // sub_58DAC0 does real asset-loading work (memory reservation, zone
        // queueing) -- unlike Cbuf_AddText, which is designed for cross-thread
        // command queueing, this isn't known to be safe to call from our
        // background console input thread directly. Marshal it onto the
        // render thread via the existing scheduler (already pumped every
        // frame by ui_scripting's r_end_frame hook), matching how the rest
        // of this codebase safely reaches into engine state from a hook.
        std::string nameCopy = name;
        scheduler::once([nameCopy]()
        {
            load_zone_now(nameCopy);
        }, scheduler::pipeline::renderer, 0ms);
    }

    namespace image_pool
    {
        constexpr int image_asset_type = 8;
        constexpr std::uintptr_t asset_pool_table_addr = 0xB3F188;
        constexpr std::uintptr_t asset_pool_size_table_addr = 0xB3EDC8;
        constexpr std::uintptr_t image_pool_addr = 0x118C6A8;
        constexpr std::uintptr_t image_entries_addr = 0x118C6AC;
        constexpr std::uintptr_t image_entry_by_index_addr = 0x58BC50;
        constexpr std::uintptr_t image_pool_count_imm_addr = 0x58BC61;
        constexpr std::uintptr_t image_stream_info_by_index_addr = 0x58BC70;
        constexpr std::uintptr_t db_lock_enter_addr = 0x751CC0;
        constexpr std::uintptr_t db_lock_leave_addr = 0x751D00;
        constexpr int db_lock_index = 67;

        constexpr std::size_t image_entry_size = 80;
        constexpr std::size_t image_stream_info_offset = 0x24;
        constexpr std::uint32_t original_count = 4096;
        constexpr std::uint32_t expanded_count = 5376;
        constexpr std::uint32_t extra_count = expanded_count - original_count;

        using db_lock_fn = void(__cdecl*)(int);

        struct image_entry
        {
            alignas(4) std::uint8_t bytes[image_entry_size];
        };
        static_assert(sizeof(image_entry) == image_entry_size, "image pool entry must match engine stride");

        static image_entry s_extraEntries[extra_count]{};
        static bool s_expanded = false;

        static std::uint8_t* entry_by_index(unsigned int index)
        {
            if (index < original_count)
                return reinterpret_cast<std::uint8_t*>(image_entries_addr) + index * image_entry_size;
            return s_extraEntries[index - original_count].bytes;
        }

        static std::uint8_t* __cdecl image_entry_by_index_hook(unsigned int index)
        {
            return entry_by_index(index);
        }

        static std::uint8_t* __cdecl image_stream_info_by_index_hook(unsigned int index)
        {
            return entry_by_index(index) + image_stream_info_offset;
        }

        static void expand()
        {
            if (s_expanded)
                return;

            auto** const poolTable = reinterpret_cast<void**>(asset_pool_table_addr);
            if (poolTable[image_asset_type] != reinterpret_cast<void*>(image_pool_addr))
            {
                diag_log(__FUNCTION__ " image pool pointer is %p, expected 0x%08X; not expanding\n", poolTable[image_asset_type], static_cast<unsigned int>(image_pool_addr));
                return;
            }

            utils::hook::jump(image_entry_by_index_addr, reinterpret_cast<void*>(&image_entry_by_index_hook));
            utils::hook::jump(image_stream_info_by_index_addr, reinterpret_cast<void*>(&image_stream_info_by_index_hook));
            utils::hook::set<std::uint32_t>(image_pool_count_imm_addr, expanded_count);

            reinterpret_cast<db_lock_fn>(db_lock_enter_addr)(db_lock_index);
            auto** const freeHead = reinterpret_cast<void**>(image_pool_addr);
            for (std::uint32_t i = 0; i + 1 < extra_count; ++i)
                *reinterpret_cast<void**>(s_extraEntries[i].bytes) = s_extraEntries[i + 1].bytes;
            *reinterpret_cast<void**>(s_extraEntries[extra_count - 1].bytes) = *freeHead;
            *freeHead = s_extraEntries[0].bytes;
            reinterpret_cast<std::uint32_t*>(asset_pool_size_table_addr)[image_asset_type] = expanded_count;
            reinterpret_cast<db_lock_fn>(db_lock_leave_addr)(db_lock_index);

            s_expanded = true;
            diag_log(__FUNCTION__ " image pool expanded from %u to %u entries\n", original_count, expanded_count);
        }
    }

    namespace pool_report
    {
        constexpr std::uintptr_t db_alloc_xasset_header_addr = 0x5897F0;
        constexpr std::uintptr_t asset_pool_table_addr = 0xB3F188;
        constexpr std::uintptr_t asset_type_names_addr = 0xB3E700;
        constexpr std::uintptr_t asset_hash_table_addr = 0xFB8120;
        constexpr std::uintptr_t asset_entry_pool_addr = 0x10E92C8;
        constexpr std::uintptr_t zone_names_addr = 0x13D4F08;
        constexpr std::size_t asset_hash_size = 30000;
        constexpr std::size_t asset_entry_size = 16;
        constexpr std::size_t asset_entry_zone_offset = 8;
        constexpr std::size_t asset_entry_next_offset = 10;
        constexpr std::size_t zone_name_stride = 72;
        constexpr std::size_t zone_slot_count = 256;
        constexpr int material_asset_type = 6;
        constexpr int image_asset_type = 8;

        static utils::detour s_allocDetour;
        static bool s_reported = false;

        static void report(int type)
        {
            std::uint32_t counts[zone_slot_count]{};
            const auto* const buckets = reinterpret_cast<const std::uint16_t*>(asset_hash_table_addr);
            const auto* const entries = reinterpret_cast<const std::uint8_t*>(asset_entry_pool_addr);
            for (std::size_t bucket = 0; bucket < asset_hash_size; ++bucket)
            {
                for (std::uint16_t index = buckets[bucket]; index != 0;)
                {
                    const std::uint8_t* const entry = entries + index * asset_entry_size;
                    if (*reinterpret_cast<const int*>(entry) == type)
                        ++counts[entry[asset_entry_zone_offset]];
                    index = *reinterpret_cast<const std::uint16_t*>(entry + asset_entry_next_offset);
                }
            }

            const char* const typeName = reinterpret_cast<const char* const*>(asset_type_names_addr)[type];
            diag_log(__FUNCTION__ " '%s' pool is full, assets per zone:\n", typeName);
            for (std::size_t zone = 0; zone < zone_slot_count; ++zone)
            {
                if (counts[zone] != 0)
                    diag_log(__FUNCTION__ "   %4u  %s\n", counts[zone], reinterpret_cast<const char*>(zone_names_addr + zone * zone_name_stride));
            }
        }

        static int __cdecl alloc_xasset_header_hook(int type)
        {
            if (!s_reported && (type == material_asset_type || type == image_asset_type))
            {
                void* const pool = reinterpret_cast<void* const*>(asset_pool_table_addr)[type];
                if (pool && *static_cast<void* const*>(pool) == nullptr)
                {
                    s_reported = true;
                    report(type);
                }
            }
            return s_allocDetour.invoke<int>(type);
        }
    }

    class component final : public component_interface
    {
    public:
        void pre_startup() override
        {
            const bool ok = pool_report::s_allocDetour.attach(reinterpret_cast<void*>(pool_report::db_alloc_xasset_header_addr), reinterpret_cast<void*>(&pool_report::alloc_xasset_header_hook));
            diag_log(__FUNCTION__ " asset alloc hook (0x5897F0) attach returned %s\n", ok ? "true" : "false");
        }

        void pre_shutdown() override
        {
            pool_report::s_allocDetour.detach();
        }

        void post_startup() override
        {
            scheduler::once([]()
            {
                image_pool::expand();
            }, scheduler::pipeline::main, 0ms);
        }
    };
}

REGISTER_COMPONENT(fastfile::component)
