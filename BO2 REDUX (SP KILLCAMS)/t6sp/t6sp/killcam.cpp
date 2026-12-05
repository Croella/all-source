#include "pch.h"
#include "detour.h"
#include "killcam.h"

#include <algorithm>
#include <array>
#include <bitset>
#include <climits>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace killcam
{
    constexpr std::uintptr_t cl_get_snapshot_addr = 0x791CB0;
    constexpr std::uintptr_t cmd_add_command_addr = 0x6D17B0;
    constexpr std::uintptr_t cmd_find_command_addr = 0x6D1760;
    constexpr std::uintptr_t com_printf_addr = 0x6D7400;
    constexpr std::uintptr_t sys_get_value_addr = 0x6E9A60;
    constexpr std::uintptr_t dvar_set_command_addr = 0x749F60;
    constexpr std::uintptr_t ui_set_visibility_bit_addr = 0x712CC0;
    constexpr int ui_bit_in_killcam = 23;
    constexpr const char* ragdoll_life_dvar = "ragdoll_max_life";
    constexpr const char* ragdoll_life_during_rewind = "2147483647";
    constexpr std::size_t dvar_current_offset = 24;
    constexpr int cmd_args_value_index = 4;
    constexpr int cmd_args_argc_offset = 33;
    constexpr int cmd_args_argv_offset = 41;
    constexpr int console_channel = 0;

    using cl_get_snapshot_fn = int(__cdecl*)(int localClientNum, int snapshotNumber, std::uint8_t* snapshot);
    using cmd_add_command_fn = void*(__cdecl*)(const char* name, void* func, void* nodeStorage);
    using cmd_find_command_fn = void*(__cdecl*)(const char* name);
    using com_printf_fn = void(__cdecl*)(int channel, const char* fmt, ...);
    using sys_get_value_fn = int*(__cdecl*)(int valueIndex);
    using dvar_set_command_fn = void(__cdecl*)(const char* name, const char* value);
    using ui_set_visibility_bit_fn = void(__cdecl*)(int localClientNum, int bit, int enabled);

    constexpr std::size_t snapshot_server_time_offset = 0x8;
    constexpr std::size_t snapshot_header_size = 0x1A18;
    constexpr std::size_t snapshot_entity_count_offset = 0x1A08;
    constexpr std::size_t snapshot_client_count_offset = 0x1A0C;
    constexpr std::size_t snapshot_actor_count_offset = 0x1A10;
    constexpr std::size_t snapshot_anim_cmd_count_offset = 0x1A14;
    constexpr std::size_t snapshot_anim_cmds_offset = 0x1A18;
    constexpr std::size_t snapshot_anim_cmd_size = 0x2C;
    constexpr std::size_t snapshot_anim_cmd_pointers_offset = 0xCA18;
    constexpr std::size_t snapshot_anim_cmd_capacity = (snapshot_anim_cmd_pointers_offset - snapshot_anim_cmds_offset) / snapshot_anim_cmd_size;
    constexpr std::size_t snapshot_entity_mask_offset = 0xDA18;
    constexpr std::size_t snapshot_entity_mask_size = 0x404;
    constexpr std::size_t snapshot_entities_offset = 0xDE1C;
    constexpr std::size_t snapshot_entity_size = 0xF8;
    constexpr std::size_t snapshot_entity_capacity = 0x400;
    constexpr std::size_t snapshot_clients_offset = 0x4BE20;
    constexpr std::size_t snapshot_client_size = 0xE0;
    constexpr std::size_t snapshot_client_capacity = 1;
    constexpr std::size_t snapshot_actors_offset = 0x4BF00;
    constexpr std::size_t snapshot_actor_size = 0x90;
    constexpr std::size_t snapshot_actor_capacity = 0x20;
    constexpr std::size_t snapshot_tail_offset = 0x4D100;
    constexpr std::size_t snapshot_tail_size = 8;
    constexpr std::size_t snapshot_live_header_size = 0x10;
    constexpr std::size_t snapshot_command_time_offset = 0x10;
    constexpr std::size_t entity_trajectory_time_offsets[] = { 0x4C, 0x70 };
    constexpr std::size_t trajectory_type_to_time_offset = 4;
    constexpr std::size_t entity_flags_offset = 0x40;
    constexpr std::int32_t entity_flag_dead = 0x40000;
    constexpr std::size_t actor_entity_number_offset = 0x4;
    constexpr std::size_t anim_cmd_entity_offset = 0x10;
    constexpr int stale_body_strip_snapshots = 2;
    constexpr std::uint8_t trajectory_linear = 3;
    constexpr std::uint8_t trajectory_physics = 10;
    constexpr std::uint8_t trajectory_moon_gravity = 15;

    constexpr bool is_time_based_trajectory(std::uint8_t type)
    {
        return (type >= trajectory_linear && type <= trajectory_physics) || type == trajectory_moon_gravity;
    }
    constexpr std::size_t anim_cmd_time_offset = 0x8;
    constexpr std::size_t anim_cmd_type_offset = 0x4;
    constexpr std::size_t anim_cmd_anim_offset = 0x14;
    constexpr std::size_t anim_cmd_anim2_offset = 0x18;
    constexpr std::size_t anim_cmd_blend_time_offset = 0x24;
    constexpr std::size_t anim_cmd_flags_offset = 0x28;
    constexpr int anim_cmd_type_clear = 1;
    constexpr int anim_cmd_flag_tree = 1;
    constexpr std::size_t anim_history_capacity = 256;
    constexpr std::size_t anim_backfill_per_entity = 64;
    constexpr int anim_history_reuse_gap_ms = 1000;
    constexpr std::size_t cg_last_anim_cmd_time_offset = 0x9A248;
    constexpr std::size_t snapshot_ps_other_flags_offset = 0x10 + 0x18;
    constexpr std::uint8_t ps_other_flag_interpolate = 0x2;
    constexpr std::size_t ps_view_angles_offset = 0x1A0;
    constexpr std::size_t snapshot_ps_view_angles_offset = 0x10 + ps_view_angles_offset;
    constexpr std::size_t snapshot_ps_origin_offset = 0x10 + 0x28;
    constexpr std::size_t snapshot_ps_velocity_offset = 0x10 + 0x34;
    constexpr std::size_t snapshot_ps_view_height_offset = 0x10 + 0x1B0;
    constexpr std::size_t entity_trajectory_type_offset = 0x48;
    constexpr std::size_t entity_trajectory_time_offset = 0x4C;
    constexpr std::size_t entity_trajectory_base_offset = 0x54;
    constexpr std::size_t entity_trajectory_delta_offset = 0x60;
    constexpr std::uint8_t trajectory_linear_stop = 4;
    constexpr std::uint8_t trajectory_gravity = 6;
    constexpr std::uint8_t trajectory_low_gravity = 7;
    constexpr std::uint8_t trajectory_xdoll = 11;
    constexpr std::uint8_t trajectory_ragdoll = 12;
    constexpr std::uint8_t trajectory_ragdoll_gravity = 13;
    constexpr const char* gravity_dvar = "bg_gravity";
    constexpr float default_gravity = 800.0f;
    constexpr float low_gravity_scale = 0.5f;
    constexpr float moon_gravity_scale = 1.0f / 6.0f;
    constexpr const char* draw_gun_dvar = "cg_drawGun";
    constexpr std::int16_t entity_class_num = 0;
    constexpr float radians_to_degrees = 57.2957795f;

    constexpr std::size_t entity_apos_type_offset = 0x6C;
    constexpr std::size_t entity_apos_time_offset = 0x70;
    constexpr std::size_t entity_apos_base_offset = 0x78;
    constexpr std::size_t entity_apos_delta_offset = 0x84;
    constexpr std::size_t entity_type_offset = 0xD0;
    constexpr std::int16_t entity_type_missile = 4;

    constexpr std::uintptr_t cg_trace_capsule_addr = 0x557B10;
    constexpr std::uintptr_t camera_trace_mins_addr = 0xA2BC28;
    constexpr std::uintptr_t camera_trace_maxs_addr = 0xA2BC34;
    constexpr int killcam_trace_mask = 0x281C011;
    constexpr int local_client_entity = 0;
    constexpr std::uint32_t entity_none = 1023;
    constexpr std::size_t trace_buffer_size = 0x50;
    constexpr std::size_t trace_fraction_offset = 0x10;
    constexpr std::size_t trace_start_solid_offset = 0x2B;
    constexpr std::size_t collision_context_dwords = 10;
    constexpr std::size_t collision_context_ignore_first = 4;
    constexpr std::size_t collision_context_ignore_second = 5;
    using cg_trace_capsule_fn = void(__cdecl*)(void* trace, const float* start, const float* mins, const float* maxs, const float* end, int passEntityNum, int contentMask, void* context);

    constexpr float explosive_up_dist = 10.0f;
    constexpr float explosive_back_dist = 150.0f;
    constexpr float rocket_up_dist = 10.0f;
    constexpr float rocket_back_dist = 70.0f;
    constexpr float explosive_stop_dist = 200.0f;
    constexpr float explosive_stop_decel_dist = 100.0f;
    constexpr float killcam_lookat_height = 50.0f;
    constexpr float killcam_lookahead_dist = 512.0f;
    constexpr float look_both_full_cos = 0.98480779f;
    constexpr float look_both_limit_cos = 0.86602539f;
    constexpr int host_client = 0;
    constexpr int max_clients = 1;
    constexpr int no_entity = -1;
    constexpr std::uintptr_t cg_array_ptr_addr = 0x2C74A44;
    constexpr std::size_t cg_predicted_view_angles_offset = 0x9A280 + ps_view_angles_offset;

    constexpr int record_window_ms = 15000;
    constexpr std::size_t ring_capacity = 512;
    constexpr int max_rewind_ms = 7000;
    constexpr int actor_cap_warning_interval_ms = 5000;
    constexpr const char* map_name_dvar = "mapname";

    struct recorded_snapshot
    {
        int serverTime = 0;
        std::uint32_t entityCount = 0;
        std::uint32_t clientCount = 0;
        std::uint32_t actorCount = 0;
        std::uint32_t animCmdCount = 0;
        bool hasViewAngles = false;
        float viewAngles[3]{};
        std::vector<std::uint8_t> data;
    };

    enum class killcam_entity_type
    {
        explosive,
        rocket,
        scripted,
    };

    struct killcam_camera
    {
        int entity = no_entity;
        killcam_entity_type type = killcam_entity_type::scripted;
        bool hasEntity = false;
        float entityOrigin[3]{};
        float entityAngles[3]{};
        bool hasTravelDir = false;
        float travelDir[2]{};
        bool hasLookAt = false;
        float lookAt[3]{};
        bool firstFrameRan = false;
        int prevTime = 0;
        float prevOrigin[3]{};
        int stoppedTime = 0;
        float stoppedPos[3]{};
        float stoppedVel[3]{};
        float stoppedDecelTime = 0.0f;
        float origin[3]{};
        float angles[3]{};
    };

    using anim_cmd = std::array<std::uint8_t, snapshot_anim_cmd_size>;

    struct anim_cmd_record
    {
        int serverTime;
        anim_cmd data;
    };

    struct anim_history
    {
        int lastSeenTime = 0;
        std::vector<anim_cmd_record> cmds;
    };

    using anim_history_map = std::unordered_map<int, anim_history>;
    using entity_set = std::bitset<snapshot_entity_capacity>;

    static std::array<recorded_snapshot, ring_capacity> s_ring;
    static anim_history_map s_animHistory;
    static anim_history_map s_carriedAnimHistory;
    static entity_set s_replayEntities;
    static bool s_backfillLive = false;
    static std::size_t s_head = 0;
    static std::size_t s_count = 0;
    static int s_lastActorCapWarningTime = INT_MIN / 2;
    static int s_lastServerTime = 0;
    static std::array<int, max_clients> s_killcamEntity = { no_entity };
    static std::array<int, max_clients> s_killcamLookAt = { no_entity };
    static killcam_camera s_camera;
    static bool s_gunHideRequested = false;
    static bool s_gunHidden = false;
    static bool s_savedDrawGun = true;
    static float s_gravity = default_gravity;
    static std::mutex s_ringMutex;
    static utils::detour s_getSnapshotDetour;
    static std::uint8_t s_infoCommandNode[32]{};
    static std::uint8_t s_rewindCommandNode[32]{};
    static std::uint8_t s_dumpCommandNode[32]{};
    static std::uint8_t s_optionCommandNode[32]{};

    struct rewind_option
    {
        const char* name;
        bool enabled;
    };

    enum rewind_option_index
    {
        option_entity_times,
        option_anim_times,
        option_interpolate,
        option_angles,
    };

    static rewind_option s_options[] = {
        { "entity_times", true },
        { "anim_times", true },
        { "interpolate", true },
        { "angles", true },
    };
    static bool s_rewindActive = false;
    static int s_rewindStartTime = 0;
    static int s_rewindSourceEnd = 0;
    static int s_rewindMs = 0;
    static bool s_queued = false;
    static int s_queuedKillTime = 0;
    static std::string s_queuedMap;
    static std::vector<recorded_snapshot> s_carried;
    static bool s_playingCarried = false;
    static int s_carriedKillTime = 0;
    static int s_carriedKillcamEntity = no_entity;
    static int s_carriedKillcamLookAt = no_entity;
    static std::string s_carriedMap;
    static int s_staleBodySnapshotsRemaining = 0;
    static std::vector<int> s_liveDeadEntities;
    static bool s_ragdollLifeRaised = false;
    static int s_savedRagdollLife = 0;

    static void raise_ragdoll_life()
    {
        if (s_ragdollLifeRaised)
            return;
        const dvar_t* const dvar = Dvar_FindVar(ragdoll_life_dvar);
        if (!dvar)
            return;
        std::memcpy(&s_savedRagdollLife, reinterpret_cast<const std::uint8_t*>(dvar) + dvar_current_offset, sizeof(s_savedRagdollLife));
        reinterpret_cast<dvar_set_command_fn>(dvar_set_command_addr)(ragdoll_life_dvar, ragdoll_life_during_rewind);
        s_ragdollLifeRaised = true;
    }

    static void restore_ragdoll_life()
    {
        if (!s_ragdollLifeRaised)
            return;
        const std::string value = std::to_string(s_savedRagdollLife);
        reinterpret_cast<dvar_set_command_fn>(dvar_set_command_addr)(ragdoll_life_dvar, value.c_str());
        s_ragdollLifeRaised = false;
    }

    static void schedule_restore_ragdoll_life()
    {
        scheduler::once([]()
        {
            restore_ragdoll_life();
        }, scheduler::pipeline::main, 0ms);
    }

    // Main thread only: hides the weapon viewmodel while the camera is away from the player.
    static void set_gun_hidden(bool hidden)
    {
        if (hidden == s_gunHidden)
            return;
        if (hidden)
        {
            const dvar_t* const dvar = Dvar_FindVar(draw_gun_dvar);
            if (!dvar)
                return;
            s_savedDrawGun = reinterpret_cast<const std::uint8_t*>(dvar)[dvar_current_offset] != 0;
        }
        reinterpret_cast<dvar_set_command_fn>(dvar_set_command_addr)(draw_gun_dvar, hidden ? "0" : (s_savedDrawGun ? "1" : "0"));
        s_gunHidden = hidden;
    }

    // Called with the ring locked, from the snapshot hook.
    static void request_gun_hidden(bool hidden)
    {
        if (hidden == s_gunHideRequested)
            return;
        s_gunHideRequested = hidden;
        scheduler::once([hidden]()
        {
            set_gun_hidden(hidden);
        }, scheduler::pipeline::main, 0ms);
    }

    static void set_killcam_visibility(bool inKillcam)
    {
        scheduler::once([inKillcam]()
        {
            reinterpret_cast<ui_set_visibility_bit_fn>(ui_set_visibility_bit_addr)(0, ui_bit_in_killcam, inKillcam ? 1 : 0);
        }, scheduler::pipeline::main, 0ms);
    }

    static std::uint32_t read_count(const std::uint8_t* snapshot, std::size_t offset, std::size_t capacity)
    {
        std::int32_t count = 0;
        std::memcpy(&count, snapshot + offset, sizeof(count));
        if (count < 0)
            return 0;
        return static_cast<std::uint32_t>(count) > capacity ? static_cast<std::uint32_t>(capacity) : static_cast<std::uint32_t>(count);
    }

    static void append(std::vector<std::uint8_t>& data, const std::uint8_t* source, std::size_t size)
    {
        data.insert(data.end(), source, source + size);
    }

    static const std::uint8_t* find_entity(const std::uint8_t* snapshot, std::uint32_t entityCount, int number)
    {
        for (std::uint32_t i = 0; i < entityCount; ++i)
        {
            const std::uint8_t* const entity = snapshot + snapshot_entities_offset + i * snapshot_entity_size;
            int entityNumber = 0;
            std::memcpy(&entityNumber, entity, sizeof(entityNumber));
            if (entityNumber == number)
                return entity;
        }
        return nullptr;
    }

    static void clear_carried()
    {
        s_carried.clear();
        s_carriedAnimHistory.clear();
    }

    // Called with the ring locked.
    static void end_rewind()
    {
        s_rewindActive = false;
        s_backfillLive = true;
        if (s_playingCarried)
        {
            s_playingCarried = false;
            clear_carried();
        }
        schedule_restore_ragdoll_life();
        request_gun_hidden(false);
        set_killcam_visibility(false);
    }

    // Called with the ring locked, before the ring is discarded for a new timeline.
    static void carry_queued_killcam()
    {
        if (!s_queued || s_count == 0)
            return;
        s_queued = false;

        const int windowStart = s_queuedKillTime - max_rewind_ms;
        std::size_t first = s_count - 1;
        for (std::size_t i = s_count; i-- > 0;)
        {
            if (s_ring[(s_head + ring_capacity - i) % ring_capacity].serverTime <= windowStart)
                first = i;
        }

        s_carriedKillcamEntity = s_killcamEntity[host_client];
        s_carriedKillcamLookAt = s_killcamLookAt[host_client];
        s_carriedAnimHistory = std::move(s_animHistory);
        s_carried.clear();
        for (std::size_t i = first + 1; i-- > 0;)
            s_carried.push_back(std::move(s_ring[(s_head + ring_capacity - i) % ring_capacity]));
        s_carriedKillTime = s_queuedKillTime;
        s_carriedMap = s_queuedMap;
        diag_log("rewind: kept %u snapshots (serverTime %d..%d) for the queued killcam at %d\n",
            static_cast<unsigned>(s_carried.size()), s_carried.front().serverTime, s_carried.back().serverTime, s_carriedKillTime);
    }

    static void record_anim_history(const std::uint8_t* snapshot, std::uint32_t entityCount, std::uint32_t animCmdCount, int serverTime, int keepFrom)
    {
        for (std::uint32_t i = 0; i < entityCount; ++i)
        {
            int number = 0;
            std::memcpy(&number, snapshot + snapshot_entities_offset + i * snapshot_entity_size, sizeof(number));
            const auto it = s_animHistory.find(number);
            if (it == s_animHistory.end())
                continue;
            if (serverTime - it->second.lastSeenTime > anim_history_reuse_gap_ms)
                it->second.cmds.clear();
            it->second.lastSeenTime = serverTime;
        }

        for (std::uint32_t i = 0; i < animCmdCount; ++i)
        {
            const std::uint8_t* const cmd = snapshot + snapshot_anim_cmds_offset + i * snapshot_anim_cmd_size;
            int number = 0;
            std::memcpy(&number, cmd + anim_cmd_entity_offset, sizeof(number));
            anim_history& history = s_animHistory[number];
            history.lastSeenTime = serverTime;
            if (history.cmds.size() >= anim_history_capacity)
                history.cmds.erase(history.cmds.begin());
            history.cmds.push_back({ serverTime, {} });
            std::memcpy(history.cmds.back().data.data(), cmd, snapshot_anim_cmd_size);
        }

        for (auto it = s_animHistory.begin(); it != s_animHistory.end();)
        {
            if (it->second.lastSeenTime < keepFrom)
                it = s_animHistory.erase(it);
            else
                ++it;
        }
    }

    static void record(const std::uint8_t* snapshot)
    {
        int serverTime = 0;
        std::memcpy(&serverTime, snapshot + snapshot_server_time_offset, sizeof(serverTime));

        std::lock_guard<std::mutex> lock(s_ringMutex);
        if (s_count != 0 && serverTime <= s_lastServerTime)
        {
            if (serverTime == s_lastServerTime)
                return;
            diag_log("rewind: serverTime went back from %d to %d, discarding recording\n", s_lastServerTime, serverTime);
            if (s_rewindActive)
                end_rewind();
            carry_queued_killcam();
            s_count = 0;
            s_animHistory.clear();
            s_backfillLive = false;
            s_killcamEntity.fill(no_entity);
            s_killcamLookAt.fill(no_entity);
            s_camera = {};
            s_lastActorCapWarningTime = INT_MIN / 2;
        }

        const std::size_t slot = s_count == 0 ? 0 : (s_head + 1) % ring_capacity;
        recorded_snapshot& entry = s_ring[slot];
        entry.serverTime = serverTime;
        entry.entityCount = read_count(snapshot, snapshot_entity_count_offset, snapshot_entity_capacity);
        entry.clientCount = read_count(snapshot, snapshot_client_count_offset, snapshot_client_capacity);
        entry.actorCount = read_count(snapshot, snapshot_actor_count_offset, snapshot_actor_capacity);
        if (entry.actorCount >= snapshot_actor_capacity && serverTime - s_lastActorCapWarningTime >= actor_cap_warning_interval_ms)
        {
            s_lastActorCapWarningTime = serverTime;
            diag_log("rewind: WARNING snapshot at serverTime %d has %u AI, the engine limit -- AI beyond it are not sent and cannot be replayed\n",
                serverTime, entry.actorCount);
        }
        entry.animCmdCount = read_count(snapshot, snapshot_anim_cmd_count_offset, snapshot_anim_cmd_capacity);
        const std::uint8_t* const cg = *reinterpret_cast<const std::uint8_t* const*>(cg_array_ptr_addr);
        entry.hasViewAngles = cg != nullptr && !s_rewindActive;
        if (entry.hasViewAngles)
            std::memcpy(entry.viewAngles, cg + cg_predicted_view_angles_offset, sizeof(entry.viewAngles));

        entry.data.clear();
        append(entry.data, snapshot, snapshot_header_size);
        append(entry.data, snapshot + snapshot_anim_cmds_offset, entry.animCmdCount * snapshot_anim_cmd_size);
        append(entry.data, snapshot + snapshot_entity_mask_offset, snapshot_entity_mask_size);
        append(entry.data, snapshot + snapshot_entities_offset, entry.entityCount * snapshot_entity_size);
        append(entry.data, snapshot + snapshot_clients_offset, entry.clientCount * snapshot_client_size);
        append(entry.data, snapshot + snapshot_actors_offset, entry.actorCount * snapshot_actor_size);
        append(entry.data, snapshot + snapshot_tail_offset, snapshot_tail_size);

        s_head = slot;
        s_count = s_count < ring_capacity ? s_count + 1 : ring_capacity;
        s_lastServerTime = serverTime;

        int keepFrom = serverTime - record_window_ms;
        if (s_queued && s_queuedKillTime - max_rewind_ms < keepFrom)
            keepFrom = s_queuedKillTime - max_rewind_ms;
        record_anim_history(snapshot, entry.entityCount, entry.animCmdCount, serverTime, keepFrom);
        while (s_count > 1)
        {
            const std::size_t oldest = (s_head + ring_capacity - s_count + 1) % ring_capacity;
            if (s_ring[oldest].serverTime >= keepFrom)
                break;
            --s_count;
        }
    }

    static void print(int channel, const char* fmt, ...)
    {
        char text[512]{};
        va_list args;
        va_start(args, fmt);
        vsnprintf(text, sizeof(text), fmt, args);
        va_end(args);

        reinterpret_cast<com_printf_fn>(com_printf_addr)(channel, "%s", text);
        diag_log("%s", text);
    }

    static const recorded_snapshot* find_recorded(int targetTime)
    {
        const recorded_snapshot* found = nullptr;
        for (std::size_t i = 0; i < s_count; ++i)
        {
            const recorded_snapshot& entry = s_ring[(s_head + ring_capacity - i) % ring_capacity];
            found = &entry;
            if (entry.serverTime <= targetTime)
                break;
        }
        return found;
    }

    static const recorded_snapshot* find_carried(int targetTime)
    {
        const recorded_snapshot* found = nullptr;
        for (auto it = s_carried.rbegin(); it != s_carried.rend(); ++it)
        {
            found = &*it;
            if (it->serverTime <= targetTime)
                break;
        }
        return found;
    }

    static void unpack(const recorded_snapshot& entry, std::uint8_t* snapshot)
    {
        const std::uint8_t* source = entry.data.data();
        const auto take = [&source](std::uint8_t* target, std::size_t size)
        {
            std::memcpy(target, source, size);
            source += size;
        };
        take(snapshot, snapshot_header_size);
        take(snapshot + snapshot_anim_cmds_offset, entry.animCmdCount * snapshot_anim_cmd_size);
        take(snapshot + snapshot_entity_mask_offset, snapshot_entity_mask_size);
        take(snapshot + snapshot_entities_offset, entry.entityCount * snapshot_entity_size);
        take(snapshot + snapshot_clients_offset, entry.clientCount * snapshot_client_size);
        take(snapshot + snapshot_actors_offset, entry.actorCount * snapshot_actor_size);
        take(snapshot + snapshot_tail_offset, snapshot_tail_size);
    }

    static void shift_entity_times(std::uint8_t* snapshot, std::uint32_t entityCount, int delta)
    {
        for (std::uint32_t i = 0; i < entityCount; ++i)
        {
            std::uint8_t* const entity = snapshot + snapshot_entities_offset + i * snapshot_entity_size;
            for (const std::size_t offset : entity_trajectory_time_offsets)
            {
                if (!is_time_based_trajectory(entity[offset - trajectory_type_to_time_offset]))
                    continue;
                int time = 0;
                std::memcpy(&time, entity + offset, sizeof(time));
                if (time == 0)
                    continue;
                time += delta;
                std::memcpy(entity + offset, &time, sizeof(time));
            }
        }
    }

    static void shift_anim_cmd_times(std::uint8_t* snapshot, std::uint32_t animCmdCount, int delta)
    {
        for (std::uint32_t i = 0; i < animCmdCount; ++i)
        {
            std::uint8_t* const time = snapshot + snapshot_anim_cmds_offset + i * snapshot_anim_cmd_size + anim_cmd_time_offset;
            int value = 0;
            std::memcpy(&value, time, sizeof(value));
            value += delta;
            std::memcpy(time, &value, sizeof(value));
        }
    }

    static std::int32_t read_entity_flags(const std::uint8_t* entity)
    {
        std::int32_t flags = 0;
        std::memcpy(&flags, entity + entity_flags_offset, sizeof(flags));
        return flags;
    }

    static void collect_dead_entities(const std::uint8_t* snapshot, std::vector<int>& numbers)
    {
        numbers.clear();
        const std::uint32_t count = read_count(snapshot, snapshot_entity_count_offset, snapshot_entity_capacity);
        for (std::uint32_t i = 0; i < count; ++i)
        {
            const std::uint8_t* const entity = snapshot + snapshot_entities_offset + i * snapshot_entity_size;
            if ((read_entity_flags(entity) & entity_flag_dead) == 0)
                continue;
            int number = 0;
            std::memcpy(&number, entity, sizeof(number));
            numbers.push_back(number);
        }
    }

    static bool contains(const std::vector<int>& numbers, int number)
    {
        return std::find(numbers.begin(), numbers.end(), number) != numbers.end();
    }

    template <typename should_remove_fn>
    static void compact_records(std::uint8_t* snapshot, std::size_t countOffset, std::size_t capacity, std::size_t recordsOffset, std::size_t recordSize, should_remove_fn shouldRemove)
    {
        const std::uint32_t count = read_count(snapshot, countOffset, capacity);
        std::int32_t kept = 0;
        for (std::uint32_t i = 0; i < count; ++i)
        {
            std::uint8_t* const record = snapshot + recordsOffset + i * recordSize;
            if (shouldRemove(record))
                continue;
            if (static_cast<std::uint32_t>(kept) != i)
                std::memmove(snapshot + recordsOffset + kept * recordSize, record, recordSize);
            ++kept;
        }
        std::memcpy(snapshot + countOffset, &kept, sizeof(kept));
    }

    static void strip_revived_entities(std::uint8_t* snapshot, const std::vector<int>& liveDead)
    {
        if (liveDead.empty())
            return;

        std::vector<int> revived;
        const std::uint32_t count = read_count(snapshot, snapshot_entity_count_offset, snapshot_entity_capacity);
        for (std::uint32_t i = 0; i < count; ++i)
        {
            const std::uint8_t* const entity = snapshot + snapshot_entities_offset + i * snapshot_entity_size;
            int number = 0;
            std::memcpy(&number, entity, sizeof(number));
            if ((read_entity_flags(entity) & entity_flag_dead) == 0 && contains(liveDead, number))
                revived.push_back(number);
        }
        if (revived.empty())
            return;

        compact_records(snapshot, snapshot_entity_count_offset, snapshot_entity_capacity, snapshot_entities_offset, snapshot_entity_size,
            [&revived](const std::uint8_t* record)
            {
                int number = 0;
                std::memcpy(&number, record, sizeof(number));
                return contains(revived, number);
            });
        compact_records(snapshot, snapshot_actor_count_offset, snapshot_actor_capacity, snapshot_actors_offset, snapshot_actor_size,
            [&revived](const std::uint8_t* record)
            {
                std::uint16_t number = 0;
                std::memcpy(&number, record + actor_entity_number_offset, sizeof(number));
                return contains(revived, number);
            });
        compact_records(snapshot, snapshot_anim_cmd_count_offset, snapshot_anim_cmd_capacity, snapshot_anim_cmds_offset, snapshot_anim_cmd_size,
            [&revived](const std::uint8_t* record)
            {
                int number = 0;
                std::memcpy(&number, record + anim_cmd_entity_offset, sizeof(number));
                return contains(revived, number);
            });
        diag_log(__FUNCTION__ " held back %u entities that are dead live but alive in the replay\n", static_cast<unsigned>(revived.size()));
    }

    static int read_int(const std::uint8_t* base, std::size_t offset)
    {
        int value = 0;
        std::memcpy(&value, base + offset, sizeof(value));
        return value;
    }

    static void write_int(std::uint8_t* base, std::size_t offset, int value)
    {
        std::memcpy(base + offset, &value, sizeof(value));
    }

    static bool same_anim_slot(const std::uint8_t* a, const std::uint8_t* b)
    {
        return read_int(a, anim_cmd_type_offset) == read_int(b, anim_cmd_type_offset)
            && read_int(a, anim_cmd_anim_offset) == read_int(b, anim_cmd_anim_offset)
            && read_int(a, anim_cmd_anim2_offset) == read_int(b, anim_cmd_anim2_offset);
    }

    static anim_cmd make_reset_cmd(const std::uint8_t* source)
    {
        anim_cmd cmd{};
        std::memcpy(cmd.data(), source, cmd.size());
        const float noBlend = 0.0f;
        write_int(cmd.data(), anim_cmd_type_offset, anim_cmd_type_clear);
        write_int(cmd.data(), anim_cmd_anim_offset, 0);
        write_int(cmd.data(), anim_cmd_anim2_offset, 0);
        std::memcpy(cmd.data() + anim_cmd_blend_time_offset, &noBlend, sizeof(noBlend));
        write_int(cmd.data(), anim_cmd_flags_offset, anim_cmd_flag_tree);
        return cmd;
    }

    static void collect_backfill(const anim_history& history, int beforeTime, std::size_t limit, std::vector<anim_cmd>& out)
    {
        if (limit < 2)
            return;
        std::vector<const anim_cmd*> latest;
        for (auto it = history.cmds.rbegin(); it != history.cmds.rend() && latest.size() < limit - 1; ++it)
        {
            if (it->serverTime >= beforeTime)
                continue;
            const std::uint8_t* const cmd = it->data.data();
            if (std::none_of(latest.begin(), latest.end(), [cmd](const anim_cmd* kept) { return same_anim_slot(kept->data(), cmd); }))
                latest.push_back(&it->data);
        }
        if (latest.empty())
            return;
        out.push_back(make_reset_cmd(latest.back()->data()));
        for (auto it = latest.rbegin(); it != latest.rend(); ++it)
            out.push_back(**it);
    }

    static std::uint32_t backfill_anim_cmds(std::uint8_t* snapshot, int beforeTime, const entity_set& skip, const anim_history_map& histories)
    {
        const std::uint32_t entityCount = read_count(snapshot, snapshot_entity_count_offset, snapshot_entity_capacity);
        const std::uint32_t animCmdCount = read_count(snapshot, snapshot_anim_cmd_count_offset, snapshot_anim_cmd_capacity);
        const std::size_t free = snapshot_anim_cmd_capacity - animCmdCount;

        std::vector<const anim_history*> candidates;
        for (std::uint32_t i = 0; i < entityCount; ++i)
        {
            const int number = read_int(snapshot + snapshot_entities_offset + i * snapshot_entity_size, 0);
            if (number < 0 || static_cast<std::size_t>(number) >= skip.size() || skip.test(number))
                continue;
            const auto it = histories.find(number);
            if (it != histories.end() && !it->second.cmds.empty())
                candidates.push_back(&it->second);
        }
        if (candidates.empty())
            return 0;

        const std::size_t perEntity = (std::min)(anim_backfill_per_entity, free / candidates.size());
        std::vector<anim_cmd> backfill;
        for (const anim_history* const history : candidates)
            collect_backfill(*history, beforeTime, perEntity, backfill);
        if (backfill.empty())
            return 0;

        std::uint8_t* const cmds = snapshot + snapshot_anim_cmds_offset;
        std::memmove(cmds + backfill.size() * snapshot_anim_cmd_size, cmds, animCmdCount * snapshot_anim_cmd_size);
        std::memcpy(cmds, backfill.data(), backfill.size() * snapshot_anim_cmd_size);
        write_int(snapshot, snapshot_anim_cmd_count_offset, static_cast<int>(animCmdCount + backfill.size()));
        std::memset(snapshot + snapshot_entity_mask_offset, 0, snapshot_entity_mask_size);
        return static_cast<std::uint32_t>(backfill.size());
    }

    static void raise_backfill_times(std::uint8_t* snapshot, std::uint32_t backfillCount)
    {
        const std::uint8_t* const cg = *reinterpret_cast<const std::uint8_t* const*>(cg_array_ptr_addr);
        if (!cg || backfillCount == 0)
            return;
        const int lastApplied = read_int(cg, cg_last_anim_cmd_time_offset);
        for (std::uint32_t i = 0; i < backfillCount; ++i)
        {
            std::uint8_t* const cmd = snapshot + snapshot_anim_cmds_offset + i * snapshot_anim_cmd_size;
            if (read_int(cmd, anim_cmd_time_offset) < lastApplied)
                write_int(cmd, anim_cmd_time_offset, lastApplied);
        }
    }

    static entity_set entities_in(const std::uint8_t* snapshot)
    {
        entity_set present;
        const std::uint32_t count = read_count(snapshot, snapshot_entity_count_offset, snapshot_entity_capacity);
        for (std::uint32_t i = 0; i < count; ++i)
        {
            const int number = read_int(snapshot + snapshot_entities_offset + i * snapshot_entity_size, 0);
            if (number >= 0 && static_cast<std::size_t>(number) < present.size())
                present.set(number);
        }
        return present;
    }

    static void evaluate_trajectory(const std::uint8_t* entity, int atTime, float* position, float* velocity)
    {
        const std::uint8_t type = entity[entity_trajectory_type_offset];
        int trTime = 0;
        float base[3]{};
        float delta[3]{};
        std::memcpy(&trTime, entity + entity_trajectory_time_offset, sizeof(trTime));
        std::memcpy(base, entity + entity_trajectory_base_offset, sizeof(base));
        std::memcpy(delta, entity + entity_trajectory_delta_offset, sizeof(delta));

        float gravity = 0.0f;
        switch (type)
        {
        case trajectory_gravity:
        case trajectory_ragdoll_gravity:
            gravity = s_gravity;
            break;
        case trajectory_low_gravity:
            gravity = s_gravity * low_gravity_scale;
            break;
        case trajectory_moon_gravity:
            gravity = s_gravity * moon_gravity_scale;
            break;
        case trajectory_linear:
        case trajectory_linear_stop:
        case trajectory_xdoll:
        case trajectory_ragdoll:
            break;
        default:
            std::memcpy(position, base, sizeof(base));
            std::memset(velocity, 0, sizeof(float) * 3);
            return;
        }

        const float t = static_cast<float>(atTime - trTime) * 0.001f;
        for (int i = 0; i < 3; ++i)
        {
            position[i] = base[i] + delta[i] * t;
            velocity[i] = delta[i];
        }
        position[2] -= 0.5f * gravity * t * t;
        velocity[2] -= gravity * t;
    }

    static void evaluate_angles(const std::uint8_t* entity, int atTime, float* angles)
    {
        const std::uint8_t type = entity[entity_apos_type_offset];
        int trTime = 0;
        float base[3]{};
        float delta[3]{};
        std::memcpy(&trTime, entity + entity_apos_time_offset, sizeof(trTime));
        std::memcpy(base, entity + entity_apos_base_offset, sizeof(base));
        std::memcpy(delta, entity + entity_apos_delta_offset, sizeof(delta));
        const float t = (type == trajectory_linear || type == trajectory_linear_stop) ? static_cast<float>(atTime - trTime) * 0.001f : 0.0f;
        for (int i = 0; i < 3; ++i)
            angles[i] = base[i] + delta[i] * t;
    }

    static float dot(const float* a, const float* b)
    {
        return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
    }

    static void cross(const float* a, const float* b, float* out)
    {
        out[0] = a[1] * b[2] - a[2] * b[1];
        out[1] = a[2] * b[0] - a[0] * b[2];
        out[2] = a[0] * b[1] - a[1] * b[0];
    }

    static float normalize(float* v)
    {
        const float length = std::sqrt(dot(v, v));
        if (length > 0.0f)
        {
            v[0] /= length;
            v[1] /= length;
            v[2] /= length;
        }
        return length;
    }

    static void lerp(const float* from, const float* to, float fraction, float* out)
    {
        for (int i = 0; i < 3; ++i)
            out[i] = from[i] + (to[i] - from[i]) * fraction;
    }

    static float distance_sq(const float* a, const float* b)
    {
        const float d[3] = { a[0] - b[0], a[1] - b[1], a[2] - b[2] };
        return dot(d, d);
    }

    static bool is_zero(const float* v)
    {
        return v[0] == 0.0f && v[1] == 0.0f && v[2] == 0.0f;
    }

    static void direction_to_angles(const float* direction, float* angles)
    {
        angles[0] = -std::atan2(direction[2], std::sqrt(direction[0] * direction[0] + direction[1] * direction[1])) * radians_to_degrees;
        angles[1] = std::atan2(direction[1], direction[0]) * radians_to_degrees;
        angles[2] = 0.0f;
    }

    static void rotate_around(const float* axis, const float* point, float degrees, float* out)
    {
        const float radians = degrees / radians_to_degrees;
        const float c = std::cos(radians);
        const float s = std::sin(radians);
        float axisCrossPoint[3];
        cross(axis, point, axisCrossPoint);
        const float axisDotPoint = dot(axis, point);
        for (int i = 0; i < 3; ++i)
            out[i] = point[i] * c + axisCrossPoint[i] * s + axis[i] * axisDotPoint * (1.0f - c);
    }

    struct trace_result
    {
        float normal[3];
        float fraction;
        bool startSolid;
    };

    static trace_result trace_capsule(const float* start, const float* end, const float* mins, const float* maxs)
    {
        alignas(16) std::uint8_t trace[trace_buffer_size]{};
        std::uint32_t context[collision_context_dwords]{};
        context[collision_context_ignore_first] = entity_none;
        context[collision_context_ignore_second] = entity_none;
        reinterpret_cast<cg_trace_capsule_fn>(cg_trace_capsule_addr)(trace, start, mins, maxs, end, local_client_entity, killcam_trace_mask, context);

        trace_result result{};
        std::memcpy(result.normal, trace, sizeof(result.normal));
        std::memcpy(&result.fraction, trace + trace_fraction_offset, sizeof(result.fraction));
        result.startSolid = trace[trace_start_solid_offset] != 0;
        return result;
    }

    static void killcam_camera_trace(const float* entityOrigin, const float* desired, float* campos)
    {
        const float* const camMins = reinterpret_cast<const float*>(camera_trace_mins_addr);
        const float* const camMaxs = reinterpret_cast<const float*>(camera_trace_maxs_addr);
        constexpr float thin[3]{};
        const float pushOut = camMaxs[0] + 1.0f;

        float origin[3] = { entityOrigin[0], entityOrigin[1], entityOrigin[2] };
        std::memcpy(campos, desired, sizeof(float) * 3);
        trace_result trace = trace_capsule(origin, campos, camMins, camMaxs);
        for (int tryCount = 0; tryCount < 3 && trace.startSolid; ++tryCount)
        {
            trace = trace_capsule(origin, campos, thin, thin);
            if (trace.fraction == 1.0f)
            {
                origin[2] += pushOut;
            }
            else
            {
                for (int i = 0; i < 3; ++i)
                    origin[i] += pushOut * trace.normal[i];
            }
            trace = trace_capsule(origin, campos, camMins, camMaxs);
        }

        if (trace.startSolid)
        {
            std::memcpy(campos, origin, sizeof(origin));
            return;
        }
        if (trace.fraction >= 1.0f)
            return;

        float hit[3];
        lerp(origin, campos, trace.fraction, hit);
        for (int traceIndex = 0; traceIndex < 3; ++traceIndex)
        {
            const float cameraDir[3] = { campos[0] - hit[0], campos[1] - hit[1], campos[2] - hit[2] };
            const float slide = -dot(cameraDir, trace.normal) + 0.1f;
            for (int i = 0; i < 3; ++i)
                campos[i] = hit[i] + cameraDir[i] + slide * trace.normal[i];
            trace = trace_capsule(hit, campos, camMins, camMaxs);
            if (trace.fraction == 1.0f)
                break;
            lerp(hit, campos, trace.fraction, hit);
        }
        lerp(hit, campos, trace.fraction, campos);
    }

    static void look_at_both_points(const float* target, const float* entityOrigin, const float* campos, float* angles)
    {
        float targetDir[3] = { target[0] - campos[0], target[1] - campos[1], target[2] - campos[2] };
        normalize(targetDir);
        float entityDir[3] = { entityOrigin[0] - campos[0], entityOrigin[1] - campos[1], entityOrigin[2] - campos[2] };
        normalize(entityDir);

        float lookDir[3] = { (targetDir[0] + entityDir[0]) * 0.5f, (targetDir[1] + entityDir[1]) * 0.5f, (targetDir[2] + entityDir[2]) * 0.5f };
        normalize(lookDir);
        const float cosine = dot(lookDir, targetDir);
        if (cosine < look_both_full_cos)
        {
            if (cosine >= look_both_limit_cos)
            {
                float axis[3];
                cross(targetDir, entityDir, axis);
                normalize(axis);
                rotate_around(axis, targetDir, 10.0f, lookDir);
                lerp(lookDir, targetDir, (cosine - look_both_full_cos) / (look_both_limit_cos - look_both_full_cos), lookDir);
            }
            else
            {
                std::memcpy(lookDir, targetDir, sizeof(lookDir));
            }
        }
        if (lookDir[2] < -0.95f)
        {
            if (lookDir[2] >= -0.98f)
                lerp(targetDir, lookDir, (lookDir[2] + 0.98f) / 0.03f, lookDir);
            else
                std::memcpy(lookDir, targetDir, sizeof(lookDir));
        }
        normalize(lookDir);
        direction_to_angles(lookDir, angles);
    }

    static killcam_entity_type classify(const std::uint8_t* entity)
    {
        std::int16_t type = 0;
        std::memcpy(&type, entity + entity_type_offset, sizeof(type));
        if (type != entity_type_missile)
            return killcam_entity_type::scripted;
        return entity[entity_trajectory_type_offset] == trajectory_linear ? killcam_entity_type::rocket : killcam_entity_type::explosive;
    }

    static bool cache_killcam_entity(killcam_camera& camera, const std::uint8_t* snapshot, int serverTime, int entityNumber, int lookAtNumber)
    {
        if (camera.entity != entityNumber)
        {
            camera = {};
            camera.entity = entityNumber;
        }

        const std::uint32_t entityCount = read_count(snapshot, snapshot_entity_count_offset, snapshot_entity_capacity);
        if (const std::uint8_t* const entity = find_entity(snapshot, entityCount, entityNumber))
        {
            float velocity[3];
            camera.type = classify(entity);
            evaluate_trajectory(entity, serverTime, camera.entityOrigin, velocity);
            evaluate_angles(entity, serverTime, camera.entityAngles);
            const float speed = std::sqrt(velocity[0] * velocity[0] + velocity[1] * velocity[1]);
            if (speed > 1.0f)
            {
                camera.travelDir[0] = velocity[0] / speed;
                camera.travelDir[1] = velocity[1] / speed;
                camera.hasTravelDir = true;
            }
            camera.hasEntity = true;
        }
        if (!camera.hasEntity)
            return false;

        camera.hasLookAt = false;
        if (lookAtNumber != no_entity)
        {
            if (const std::uint8_t* const target = find_entity(snapshot, entityCount, lookAtNumber))
            {
                float velocity[3];
                evaluate_trajectory(target, serverTime, camera.lookAt, velocity);
                camera.lookAt[2] += killcam_lookat_height;
                camera.hasLookAt = true;
            }
        }
        if (!camera.hasLookAt)
        {
            if (!camera.hasTravelDir)
            {
                const float yaw = camera.entityAngles[1] / radians_to_degrees;
                camera.travelDir[0] = std::cos(yaw);
                camera.travelDir[1] = std::sin(yaw);
            }
            camera.lookAt[0] = camera.entityOrigin[0] + camera.travelDir[0] * killcam_lookahead_dist;
            camera.lookAt[1] = camera.entityOrigin[1] + camera.travelDir[1] * killcam_lookahead_dist;
            camera.lookAt[2] = camera.entityOrigin[2];
        }
        return true;
    }

    static void update_explosive_camera(killcam_camera& camera, int serverTime)
    {
        const bool rocket = camera.type == killcam_entity_type::rocket;
        const float* const realOrigin = camera.entityOrigin;

        float origin[3];
        if (camera.stoppedTime != 0 && serverTime > camera.stoppedTime)
        {
            const float time = static_cast<float>(serverTime - camera.stoppedTime);
            if (time < camera.stoppedDecelTime)
            {
                const float decel = -0.5f / camera.stoppedDecelTime;
                for (int i = 0; i < 3; ++i)
                    origin[i] = (time * decel * camera.stoppedVel[i] + camera.stoppedVel[i]) * time + camera.stoppedPos[i];
            }
            else
            {
                for (int i = 0; i < 3; ++i)
                    origin[i] = 0.5f * camera.stoppedDecelTime * camera.stoppedVel[i] + camera.stoppedPos[i];
            }
        }
        else
        {
            std::memcpy(origin, realOrigin, sizeof(origin));
        }

        float delta[3] = { camera.lookAt[0] - origin[0], camera.lookAt[1] - origin[1], camera.lookAt[2] - origin[2] };
        if (is_zero(delta))
            delta[0] = 1.0f;
        if (delta[2] > 0.0f)
            delta[2] = 0.0f;
        normalize(delta);
        float left[3] = { -delta[1], delta[0], 0.0f };
        if (left[0] == 0.0f && left[1] == 0.0f)
            left[0] = 1.0f;
        normalize(left);
        float up[3];
        cross(delta, left, up);

        const float upDist = rocket ? rocket_up_dist : explosive_up_dist;
        const float backDist = rocket ? rocket_back_dist : explosive_back_dist;
        float desired[3];
        for (int i = 0; i < 3; ++i)
            desired[i] = origin[i] + upDist * up[i] - backDist * delta[i];

        killcam_camera_trace(origin, desired, camera.origin);
        look_at_both_points(camera.lookAt, realOrigin, camera.origin, camera.angles);

        if (rocket && camera.hasLookAt && camera.stoppedTime == 0 && camera.firstFrameRan
            && explosive_stop_dist * explosive_stop_dist > distance_sq(camera.lookAt, realOrigin))
        {
            camera.stoppedTime = serverTime;
            std::memcpy(camera.stoppedPos, realOrigin, sizeof(camera.stoppedPos));
            const int frameTime = serverTime - camera.prevTime;
            float speed = 0.0f;
            float dir[3]{};
            if (frameTime > 0)
            {
                for (int i = 0; i < 3; ++i)
                    camera.stoppedVel[i] = (realOrigin[i] - camera.prevOrigin[i]) / static_cast<float>(frameTime);
                std::memcpy(dir, camera.stoppedVel, sizeof(dir));
                speed = normalize(dir);
            }
            else
            {
                std::memset(camera.stoppedVel, 0, sizeof(camera.stoppedVel));
            }
            if (speed > 0.0f)
            {
                float end[3];
                for (int i = 0; i < 3; ++i)
                    end[i] = realOrigin[i] + explosive_stop_decel_dist * dir[i];
                constexpr float point[3]{};
                const float stopDist = explosive_stop_decel_dist * trace_capsule(realOrigin, end, point, point).fraction;
                camera.stoppedDecelTime = 2.0f * stopDist / speed;
            }
            else
            {
                camera.stoppedDecelTime = 0.0f;
            }
        }
        std::memcpy(camera.prevOrigin, realOrigin, sizeof(camera.prevOrigin));
        camera.prevTime = serverTime;
        camera.firstFrameRan = true;
    }

    static void update_scripted_camera(killcam_camera& camera)
    {
        std::memcpy(camera.origin, camera.entityOrigin, sizeof(camera.origin));
        if (is_zero(camera.entityAngles))
        {
            const float dir[3] = { camera.lookAt[0] - camera.origin[0], camera.lookAt[1] - camera.origin[1], camera.lookAt[2] - camera.origin[2] };
            direction_to_angles(dir, camera.angles);
        }
        else
        {
            std::memcpy(camera.angles, camera.entityAngles, sizeof(camera.angles));
        }
    }

    static bool update_killcam_camera(killcam_camera& camera, const std::uint8_t* snapshot, int serverTime, int entityNumber, int lookAtNumber)
    {
        if (entityNumber == no_entity)
        {
            camera = {};
            return false;
        }
        if (!cache_killcam_entity(camera, snapshot, serverTime, entityNumber, lookAtNumber))
            return false;
        if (camera.type == killcam_entity_type::scripted)
            update_scripted_camera(camera);
        else
            update_explosive_camera(camera, serverTime);
        return true;
    }

    static void apply_killcam_camera(const killcam_camera& camera, std::uint8_t* snapshot)
    {
        float viewHeight = 0.0f;
        std::memcpy(&viewHeight, snapshot + snapshot_ps_view_height_offset, sizeof(viewHeight));
        const float origin[3] = { camera.origin[0], camera.origin[1], camera.origin[2] - viewHeight };
        const float velocity[3]{};
        std::memcpy(snapshot + snapshot_ps_origin_offset, origin, sizeof(origin));
        std::memcpy(snapshot + snapshot_ps_velocity_offset, velocity, sizeof(velocity));
        std::memcpy(snapshot + snapshot_ps_view_angles_offset, camera.angles, sizeof(camera.angles));
        snapshot[snapshot_ps_other_flags_offset] |= ps_other_flag_interpolate;
    }

    static void backfill_live(std::uint8_t* snapshot, int liveTime)
    {
        s_backfillLive = false;
        raise_backfill_times(snapshot, backfill_anim_cmds(snapshot, liveTime, {}, s_animHistory));
    }

    static void substitute(std::uint8_t* snapshot)
    {
        std::lock_guard<std::mutex> lock(s_ringMutex);
        int liveTime = 0;
        std::memcpy(&liveTime, snapshot + snapshot_server_time_offset, sizeof(liveTime));
        if (!s_rewindActive)
        {
            if (s_backfillLive)
                backfill_live(snapshot, liveTime);
            return;
        }

        const int elapsed = liveTime - s_rewindStartTime;
        if (elapsed < 0 || elapsed >= s_rewindMs)
        {
            end_rewind();
            backfill_live(snapshot, liveTime);
            diag_log(__FUNCTION__ " rewind finished\n");
            return;
        }

        const int sourceTime = s_rewindSourceEnd - s_rewindMs + elapsed;
        const recorded_snapshot* const entry = s_playingCarried ? find_carried(sourceTime) : find_recorded(sourceTime);
        if (!entry || entry->data.empty())
            return;

        std::uint8_t liveHeader[snapshot_live_header_size];
        std::memcpy(liveHeader, snapshot, sizeof(liveHeader));
        int liveCommandTime = 0;
        std::memcpy(&liveCommandTime, snapshot + snapshot_command_time_offset, sizeof(liveCommandTime));

        const bool stripStaleBodies = s_staleBodySnapshotsRemaining > 0;
        if (stripStaleBodies)
        {
            --s_staleBodySnapshotsRemaining;
            collect_dead_entities(snapshot, s_liveDeadEntities);
        }

        unpack(*entry, snapshot);

        if (stripStaleBodies)
            strip_revived_entities(snapshot, s_liveDeadEntities);
        const std::uint32_t backfillCount = backfill_anim_cmds(snapshot, entry->serverTime, s_replayEntities, s_playingCarried ? s_carriedAnimHistory : s_animHistory);
        s_replayEntities = entities_in(snapshot);
        const int killcamEntity = s_playingCarried ? s_carriedKillcamEntity : s_killcamEntity[host_client];
        const int killcamLookAt = s_playingCarried ? s_carriedKillcamLookAt : s_killcamLookAt[host_client];
        const bool killcamCamera = update_killcam_camera(s_camera, snapshot, entry->serverTime, killcamEntity, killcamLookAt);
        request_gun_hidden(killcamCamera);

        std::memcpy(snapshot, liveHeader, sizeof(liveHeader));
        std::memcpy(snapshot + snapshot_command_time_offset, &liveCommandTime, sizeof(liveCommandTime));
        if (s_options[option_entity_times].enabled)
            shift_entity_times(snapshot, entry->entityCount, liveTime - entry->serverTime);
        if (s_options[option_anim_times].enabled)
            shift_anim_cmd_times(snapshot, read_count(snapshot, snapshot_anim_cmd_count_offset, snapshot_anim_cmd_capacity), liveTime - entry->serverTime);
        if (s_options[option_interpolate].enabled)
            snapshot[snapshot_ps_other_flags_offset] |= ps_other_flag_interpolate;
        if (s_options[option_angles].enabled && entry->hasViewAngles)
            std::memcpy(snapshot + snapshot_ps_view_angles_offset, entry->viewAngles, sizeof(entry->viewAngles));
        if (killcamCamera)
            apply_killcam_camera(s_camera, snapshot);
        raise_backfill_times(snapshot, backfillCount);
    }

    // Called with the ring locked.
    static void begin_playback(int sourceEnd, int milliseconds, bool carried)
    {
        s_rewindStartTime = s_lastServerTime;
        s_rewindSourceEnd = sourceEnd;
        s_rewindMs = milliseconds;
        s_playingCarried = carried;
        s_rewindActive = true;
        s_staleBodySnapshotsRemaining = stale_body_strip_snapshots;
        s_camera = {};
        s_replayEntities.reset();
        scheduler::once([]()
        {
            if (const dvar_t* const gravity = Dvar_FindVar(gravity_dvar))
            {
                float value = 0.0f;
                std::memcpy(&value, reinterpret_cast<const std::uint8_t*>(gravity) + dvar_current_offset, sizeof(value));
                if (value > 0.0f)
                {
                    std::lock_guard<std::mutex> lock(s_ringMutex);
                    s_gravity = value;
                }
            }
            raise_ragdoll_life();
        }, scheduler::pipeline::main, 0ms);
        set_killcam_visibility(true);
        diag_log(__FUNCTION__ " rewinding %d ms ending at serverTime %d%s\n", s_rewindMs, s_rewindSourceEnd, carried ? " (carried over a load)" : "");
    }

    static bool start_rewind(int milliseconds)
    {
        std::lock_guard<std::mutex> lock(s_ringMutex);
        if (s_count == 0 || milliseconds <= 0)
            return false;

        const std::size_t oldest = (s_head + ring_capacity - s_count + 1) % ring_capacity;
        const int available = s_ring[s_head].serverTime - s_ring[oldest].serverTime;
        int rewindMs = milliseconds > max_rewind_ms ? max_rewind_ms : milliseconds;
        if (rewindMs > available)
            rewindMs = available;
        if (rewindMs <= 0)
            return false;

        s_playingCarried = false;
        clear_carried();
        begin_playback(s_lastServerTime, rewindMs, false);
        return true;
    }

    static void stop_rewind()
    {
        std::lock_guard<std::mutex> lock(s_ringMutex);
        s_queued = false;
        end_rewind();
    }

    static std::string current_map()
    {
        const dvar_t* const dvar = Dvar_FindVar(map_name_dvar);
        return dvar && dvar->current.string ? dvar->current.string : std::string();
    }

    // Called with the ring locked.
    static bool carried_waiting(const std::string& map)
    {
        if (s_carried.empty() || s_playingCarried)
            return false;
        if (map != s_carriedMap)
        {
            diag_log("rewind: dropped the carried killcam, it was recorded on '%s'\n", s_carriedMap.c_str());
            clear_carried();
            return false;
        }
        return true;
    }

    static int __cdecl cl_get_snapshot_hook(int localClientNum, int snapshotNumber, std::uint8_t* snapshot)
    {
        const int result = s_getSnapshotDetour.invoke<int>(localClientNum, snapshotNumber, snapshot);
        if (result && snapshot)
        {
            record(snapshot);
            substitute(snapshot);
        }
        return result;
    }

    static int seconds_to_ms(float seconds)
    {
        return seconds > 0.0f ? static_cast<int>(seconds * 1000.0f) : 0;
    }

    bool start(int milliseconds)
    {
        return start_rewind(milliseconds);
    }

    void stop()
    {
        stop_rewind();
    }

    void queue()
    {
        const std::string map = current_map();
        std::lock_guard<std::mutex> lock(s_ringMutex);
        s_queued = true;
        s_queuedKillTime = s_lastServerTime;
        s_queuedMap = map;
    }

    bool pending()
    {
        const std::string map = current_map();
        std::lock_guard<std::mutex> lock(s_ringMutex);
        return carried_waiting(map);
    }

    int resume(int milliseconds, int afterKillMs)
    {
        const std::string map = current_map();
        std::lock_guard<std::mutex> lock(s_ringMutex);
        if (milliseconds <= 0 || s_rewindActive || !carried_waiting(map))
            return -1;

        int sourceEnd = s_carriedKillTime + afterKillMs;
        if (sourceEnd > s_carried.back().serverTime)
            sourceEnd = s_carried.back().serverTime;
        int sourceStart = sourceEnd - (milliseconds > max_rewind_ms ? max_rewind_ms : milliseconds);
        if (sourceStart < s_carried.front().serverTime)
            sourceStart = s_carried.front().serverTime;
        if (sourceEnd <= sourceStart)
        {
            diag_log("rewind: the carried killcam has no footage around the kill\n");
            clear_carried();
            return -1;
        }

        begin_playback(sourceEnd, sourceEnd - sourceStart, true);
        const int killOffset = s_carriedKillTime - sourceStart;
        return killOffset > 0 ? killOffset : 0;
    }

    bool track(scr_entref_t entref)
    {
        if (entref.classnum != entity_class_num)
            return false;
        set_entity(host_client, entref.entnum);
        return true;
    }

    bool untrack(scr_entref_t entref)
    {
        if (entref.classnum != entity_class_num)
            return false;
        std::lock_guard<std::mutex> lock(s_ringMutex);
        if (s_killcamEntity[host_client] == entref.entnum)
            s_killcamEntity[host_client] = no_entity;
        return true;
    }

    bool focus(scr_entref_t entref)
    {
        if (entref.classnum != entity_class_num)
            return false;
        set_look_at(host_client, entref.entnum);
        return true;
    }

    void set_entity(int clientNum, int entityNumber)
    {
        if (clientNum < 0 || clientNum >= max_clients)
            return;
        std::lock_guard<std::mutex> lock(s_ringMutex);
        s_killcamEntity[clientNum] = entityNumber;
    }

    int entity(int clientNum)
    {
        std::lock_guard<std::mutex> lock(s_ringMutex);
        return clientNum >= 0 && clientNum < max_clients ? s_killcamEntity[clientNum] : no_entity;
    }

    void set_look_at(int clientNum, int entityNumber)
    {
        if (clientNum < 0 || clientNum >= max_clients)
            return;
        std::lock_guard<std::mutex> lock(s_ringMutex);
        s_killcamLookAt[clientNum] = entityNumber;
    }

    int look_at(int clientNum)
    {
        std::lock_guard<std::mutex> lock(s_ringMutex);
        return clientNum >= 0 && clientNum < max_clients ? s_killcamLookAt[clientNum] : no_entity;
    }

    static void __cdecl rewind_dump_command()
    {
        constexpr const char* dump_path = "redux/rewind_dump.bin";
        constexpr int dump_ages_ms[] = { 0, 1000, 3000 };

        const int* const args = reinterpret_cast<sys_get_value_fn>(sys_get_value_addr)(cmd_args_value_index);
        const int argc = args[args[0] + cmd_args_argc_offset];
        const char* const* const argv = reinterpret_cast<const char* const*>(args[args[0] + cmd_args_argv_offset]);
        const bool dumpAll = argc > 1 && argv[1] && _stricmp(argv[1], "all") == 0;

        std::string output;
        {
            std::lock_guard<std::mutex> lock(s_ringMutex);
            if (s_count == 0)
            {
                print(console_channel, "rewind_dump: no snapshots recorded\n");
                return;
            }

            std::vector<const recorded_snapshot*> entries;
            if (dumpAll)
            {
                for (std::size_t i = 0; i < s_count; ++i)
                    entries.push_back(&s_ring[(s_head + ring_capacity - i) % ring_capacity]);
            }
            else
            {
                for (const int age : dump_ages_ms)
                    entries.push_back(find_recorded(s_lastServerTime - age));
            }

            for (const recorded_snapshot* const entry : entries)
            {
                if (!entry)
                    continue;
                const std::uint32_t header[] = { static_cast<std::uint32_t>(entry->serverTime), entry->entityCount, entry->clientCount,
                    entry->actorCount, entry->animCmdCount, static_cast<std::uint32_t>(entry->data.size()) };
                output.append(reinterpret_cast<const char*>(header), sizeof(header));
                output.append(reinterpret_cast<const char*>(entry->data.data()), entry->data.size());
            }
        }

        if (filesystem::write_file(dump_path, output, false))
            print(console_channel, "rewind_dump: wrote %u bytes to %s\n", static_cast<unsigned>(output.size()), dump_path);
        else
            print(console_channel, "rewind_dump: failed to write %s\n", dump_path);
    }

    static void __cdecl rewind_command()
    {
        const int* const args = reinterpret_cast<sys_get_value_fn>(sys_get_value_addr)(cmd_args_value_index);
        const int argc = args[args[0] + cmd_args_argc_offset];
        const char* const* const argv = reinterpret_cast<const char* const*>(args[args[0] + cmd_args_argv_offset]);
        const float seconds = argc > 1 && argv[1] ? static_cast<float>(std::atof(argv[1])) : 5.0f;
        if (!start_rewind(seconds_to_ms(seconds)))
            diag_log("rewind: nothing recorded to rewind\n");
    }

    static void __cdecl rewind_option_command()
    {
        const int* const args = reinterpret_cast<sys_get_value_fn>(sys_get_value_addr)(cmd_args_value_index);
        const int argc = args[args[0] + cmd_args_argc_offset];
        const char* const* const argv = reinterpret_cast<const char* const*>(args[args[0] + cmd_args_argv_offset]);

        std::lock_guard<std::mutex> lock(s_ringMutex);
        if (argc >= 3 && argv[1] && argv[2])
        {
            for (rewind_option& option : s_options)
            {
                if (_stricmp(option.name, argv[1]) == 0)
                    option.enabled = std::atoi(argv[2]) != 0;
            }
        }
        for (const rewind_option& option : s_options)
            print(console_channel, "rewind_option %s %d\n", option.name, option.enabled ? 1 : 0);
    }

    static void __cdecl rewind_info_command()
    {
        std::lock_guard<std::mutex> lock(s_ringMutex);
        if (s_count == 0)
        {
            print(console_channel, "rewind: no snapshots recorded\n");
            return;
        }

        const std::size_t oldest = (s_head + ring_capacity - s_count + 1) % ring_capacity;
        std::size_t totalBytes = 0;
        std::size_t totalEntities = 0;
        std::size_t totalActors = 0;
        std::size_t totalClients = 0;
        std::size_t totalAnimCmds = 0;
        std::uint32_t maxActors = 0;
        std::size_t cappedSnapshots = 0;
        for (std::size_t i = 0; i < s_count; ++i)
        {
            const recorded_snapshot& entry = s_ring[(oldest + i) % ring_capacity];
            if (entry.actorCount > maxActors)
                maxActors = entry.actorCount;
            if (entry.actorCount >= snapshot_actor_capacity)
                ++cappedSnapshots;
            totalBytes += entry.data.size();
            totalEntities += entry.entityCount;
            totalActors += entry.actorCount;
            totalClients += entry.clientCount;
            totalAnimCmds += entry.animCmdCount;
        }

        const int spanMs = s_ring[s_head].serverTime - s_ring[oldest].serverTime;
        print(console_channel, "rewind: %u snapshots, serverTime %d..%d (%d ms)\n",
            static_cast<unsigned>(s_count), s_ring[oldest].serverTime, s_ring[s_head].serverTime, spanMs);
        print(console_channel, "rewind: avg per snapshot: %u entities, %u actors, %u clients, %u anim cmds\n",
            static_cast<unsigned>(totalEntities / s_count), static_cast<unsigned>(totalActors / s_count),
            static_cast<unsigned>(totalClients / s_count), static_cast<unsigned>(totalAnimCmds / s_count));
        print(console_channel, "rewind: latest: %u entities, %u actors, %u clients, %u anim cmds\n",
            s_ring[s_head].entityCount, s_ring[s_head].actorCount, s_ring[s_head].clientCount, s_ring[s_head].animCmdCount);
        print(console_channel, "rewind: most AI in one snapshot: %u of %u (%u snapshots at the limit)\n",
            maxActors, static_cast<unsigned>(snapshot_actor_capacity), static_cast<unsigned>(cappedSnapshots));
        print(console_channel, "rewind: %u KB stored\n", static_cast<unsigned>(totalBytes / 1024));
    }

    class component final : public component_interface
    {
    public:
        void post_startup() override
        {
            const bool ok = s_getSnapshotDetour.attach(reinterpret_cast<void*>(cl_get_snapshot_addr), reinterpret_cast<void*>(&cl_get_snapshot_hook));
            diag_log(__FUNCTION__ " CL_GetSnapshot hook (0x791CB0) attach returned %s\n", ok ? "true" : "false");

            scheduler::once([]()
            {
                const auto find = reinterpret_cast<cmd_find_command_fn>(cmd_find_command_addr);
                const auto add = reinterpret_cast<cmd_add_command_fn>(cmd_add_command_addr);
                if (!find("rewind_info"))
                    add("rewind_info", reinterpret_cast<void*>(&rewind_info_command), s_infoCommandNode);
                if (!find("rewind"))
                    add("rewind", reinterpret_cast<void*>(&rewind_command), s_rewindCommandNode);
                if (!find("rewind_dump"))
                    add("rewind_dump", reinterpret_cast<void*>(&rewind_dump_command), s_dumpCommandNode);
                if (!find("rewind_option"))
                    add("rewind_option", reinterpret_cast<void*>(&rewind_option_command), s_optionCommandNode);
            }, scheduler::pipeline::main, 0ms);
        }

        void pre_shutdown() override
        {
            s_getSnapshotDetour.detach();
        }
    };
}

REGISTER_COMPONENT(killcam::component)
