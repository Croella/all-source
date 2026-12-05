#include "pch.h"
#include "killcam.h"

#include <algorithm>
#include <bitset>
#include <climits>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <string>
#include <unordered_map>

namespace killcam
{
    constexpr std::uintptr_t cl_get_snapshot_addr = 0x5D7A30;
    constexpr std::uintptr_t cmd_add_command_addr = 0x661400;
    constexpr std::uintptr_t cmd_find_command_addr = 0x479DD0;
    constexpr std::uintptr_t com_printf_addr = 0x43BF30;
    constexpr std::uintptr_t sys_get_value_addr = 0x67D4F0;
    constexpr std::uintptr_t dvar_set_command_addr = 0x40C0D0;
    constexpr std::uintptr_t cg_array_ptr_addr = 0x2FF5354;
    constexpr std::uintptr_t cg_predict_player_state_addr = 0x890610;
    constexpr std::uintptr_t cg_interpolate_player_state_addr = 0x890130;
    constexpr std::size_t cg_next_snap_offset = 0x34;
    constexpr std::uintptr_t cg_trace_capsule_addr = 0x68FD90;
    constexpr std::uintptr_t camera_trace_mins_addr = 0xA4E360;
    constexpr std::uintptr_t camera_trace_maxs_addr = 0xA4E36C;
    constexpr int cmd_args_value_index = 4;
    constexpr int cmd_args_argc_offset = 33;
    constexpr int cmd_args_argv_offset = 41;
    constexpr int console_channel = 0;

    using cmd_add_command_fn = void*(__cdecl*)(const char* name, void* func, void* nodeStorage);
    using cmd_find_command_fn = void*(__cdecl*)(const char* name);
    using com_printf_fn = void(__cdecl*)(int channel, const char* fmt, ...);
    using sys_get_value_fn = int*(__cdecl*)(int valueIndex);
    using dvar_set_command_fn = void(__cdecl*)(const char* name, const char* value);
    using cg_trace_capsule_fn = void(__cdecl*)(void* trace, const float* start, const float* mins, const float* maxs, const float* end, int passEntityNum, int contentMask, void* context);

    // Snapshot layout as filled by CL_GetSnapshot (0x5D7A30).
    constexpr std::size_t snapshot_server_time_offset = 0x8;
    constexpr std::size_t snapshot_ps_offset = 0xC;
    constexpr std::size_t snapshot_header_size = 0x1A30;
    constexpr std::size_t snapshot_entity_count_offset = 0x1A20;
    constexpr std::size_t snapshot_client_count_offset = 0x1A24;
    constexpr std::size_t snapshot_actor_count_offset = 0x1A28;
    constexpr std::size_t snapshot_anim_cmd_count_offset = 0x1A2C;
    constexpr std::size_t snapshot_anim_cmds_offset = 0x1A30;
    constexpr std::size_t snapshot_anim_cmd_size = 0x2C;
    constexpr std::size_t snapshot_anim_cmd_capacity = 0x400;
    // Byte flag + one "applied" byte per anim cmd, cleared by CL_GetSnapshot and used by sub_648830.
    constexpr std::size_t snapshot_anim_applied_offset = 0xDA30;
    constexpr std::size_t snapshot_anim_applied_size = 0x404;
    constexpr std::size_t snapshot_entities_offset = 0xDE34;
    constexpr std::size_t snapshot_entity_size = 0xD8;
    constexpr std::size_t snapshot_entity_capacity = 0x400;
    constexpr std::size_t snapshot_clients_offset = 0x43E38;
    constexpr std::size_t snapshot_client_size = 0xD0;
    constexpr std::size_t snapshot_client_capacity = 4;
    constexpr std::size_t snapshot_actors_offset = 0x44178;
    constexpr std::size_t snapshot_actor_size = 0x80;
    constexpr std::size_t snapshot_actor_capacity = 0x20;
    constexpr std::size_t snapshot_tail_offset = 0x45178;
    constexpr std::size_t snapshot_tail_size = 8;

    constexpr std::size_t snapshot_command_time_offset = snapshot_ps_offset;
    constexpr std::size_t snapshot_ps_other_flags_offset = snapshot_ps_offset + 0x14;
    constexpr std::size_t snapshot_ps_origin_offset = snapshot_ps_offset + 0x24;
    constexpr std::size_t snapshot_ps_velocity_offset = snapshot_ps_offset + 0x30;
    constexpr std::size_t ps_view_angles_offset = 0x180;
    constexpr std::size_t snapshot_ps_view_angles_offset = snapshot_ps_offset + ps_view_angles_offset;
    constexpr std::size_t snapshot_ps_view_height_offset = snapshot_ps_offset + 0x190;
    constexpr std::size_t cg_predicted_view_angles_offset = 0x8A364 + ps_view_angles_offset;

    constexpr std::size_t entity_flags_offset = 0x4;
    constexpr std::int32_t entity_flag_dead = 0x400000;
    constexpr std::size_t entity_trajectory_type_offset = 0xC;
    constexpr std::size_t entity_trajectory_time_offset = 0x10;
    constexpr std::size_t entity_trajectory_base_offset = 0x18;
    constexpr std::size_t entity_trajectory_delta_offset = 0x24;
    constexpr std::size_t entity_apos_type_offset = 0x30;
    constexpr std::size_t entity_apos_time_offset = 0x34;
    constexpr std::size_t entity_apos_base_offset = 0x3C;
    constexpr std::size_t entity_apos_delta_offset = 0x48;
    constexpr std::size_t entity_trajectory_time_offsets[] = { entity_trajectory_time_offset, entity_apos_time_offset };
    constexpr std::size_t entity_type_offset = 0xBE;
    constexpr std::int16_t entity_type_missile = 4;
    constexpr std::size_t trajectory_type_to_time_offset = 4;
    constexpr std::size_t actor_entity_number_offset = 0x4;

    // Anim cmd (0x2C), applied to the entity's client DObj by sub_525AB0.
    constexpr std::size_t anim_cmd_type_offset = 0x4;
    constexpr std::size_t anim_cmd_time_offset = 0x8;
    constexpr std::size_t anim_cmd_entity_offset = 0x10;
    constexpr std::size_t anim_cmd_anim_offset = 0x14;
    constexpr std::size_t anim_cmd_anim2_offset = 0x18;
    constexpr std::size_t anim_cmd_blend_time_offset = 0x24;
    constexpr std::size_t anim_cmd_flags_offset = 0x28;
    constexpr int anim_cmd_type_clear = 1;
    constexpr int anim_cmd_flag_tree = 1;

    constexpr std::uint8_t trajectory_linear = 3;
    constexpr std::uint8_t trajectory_linear_stop = 4;
    constexpr std::uint8_t trajectory_gravity = 6;
    constexpr std::uint8_t trajectory_low_gravity = 7;
    constexpr std::uint8_t trajectory_physics = 10;
    constexpr std::uint8_t trajectory_xdoll = 11;
    constexpr std::uint8_t trajectory_ragdoll = 12;
    constexpr std::uint8_t trajectory_ragdoll_gravity = 13;
    constexpr std::uint8_t trajectory_moon_gravity = 15;

    constexpr const char* gravity_dvar = "bg_gravity";
    constexpr const char* low_gravity_dvar = "bg_lowGravity";
    constexpr const char* moon_gravity_dvar = "bg_moonGravity";
    constexpr const char* ragdoll_life_dvar = "ragdoll_max_life";
    constexpr const char* ragdoll_life_during_rewind = "2147483647";
    // Drives the embedded killcam menu (menus/killcam.menu): 1 while a replay plays.
    constexpr const char* killcam_overlay_dvar = "ui_redux_killcam";
    constexpr float default_gravity = 800.0f;
    constexpr float default_low_gravity_scale = 0.5f;
    constexpr float default_moon_gravity_scale = 1.0f / 6.0f;

    // MP cg_explosiveKillCam* defaults. MP pulls rockets in closer (cg_rocketKillCam*, 70 back);
    // here every projectile gets the grenade's framing.
    constexpr float explosive_up_dist = 10.0f;
    constexpr float explosive_back_dist = 150.0f;
    constexpr float explosive_stop_dist = 200.0f;
    constexpr float explosive_stop_decel_dist = 100.0f;
    constexpr float killcam_lookat_height = 50.0f;
    constexpr float killcam_lookahead_dist = 512.0f;
    constexpr float look_both_full_cos = 0.98480779f;
    constexpr float look_both_limit_cos = 0.86602539f;
    constexpr int killcam_trace_mask = 2065;
    constexpr int local_client_entity = 0;
    constexpr int host_client = 0;
    constexpr int max_clients = 4;
    constexpr std::uint32_t entity_none = 1023;
    constexpr std::size_t trace_buffer_size = 0x40;
    constexpr std::size_t trace_fraction_offset = 0x10;
    constexpr std::size_t trace_start_solid_offset = 0x2B;
    constexpr std::size_t collision_context_dwords = 10;
    constexpr std::size_t collision_context_ignore_first = 4;
    constexpr std::size_t collision_context_ignore_second = 5;
    constexpr int no_entity = -1;
    constexpr float radians_to_degrees = 57.2957795f;

    constexpr int record_window_ms = 15000;
    constexpr std::size_t ring_capacity = 512;
    constexpr int max_rewind_ms = 7000;
    constexpr int stale_body_strip_snapshots = 2;
    constexpr int actor_cap_warning_interval_ms = 5000;
    constexpr std::size_t anim_history_capacity = 256;
    constexpr std::size_t anim_backfill_per_entity = 64;
    constexpr int anim_history_reuse_gap_ms = 1000;
    constexpr const char* map_name_dvar = "mapname";

    constexpr bool is_time_based_trajectory(std::uint8_t type)
    {
        return (type >= trajectory_linear && type <= trajectory_physics) || type == trajectory_moon_gravity;
    }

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

    struct anim_cmd_record
    {
        int serverTime;
        std::array<std::uint8_t, snapshot_anim_cmd_size> data;
    };

    // Every anim cmd seen for one entity number. The snapshot only carries anim *changes*, so
    // a DObj the client rebuilds mid-replay would otherwise sit in its bind pose until the
    // next change arrives.
    struct anim_history
    {
        int lastSeenTime = 0;
        std::vector<anim_cmd_record> cmds;
    };

    enum class killcam_entity_type
    {
        explosive,
        rocket,
        scripted,
    };

    // The cg_s killCam* state MP keeps for the killcam entity.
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

    using anim_history_map = std::unordered_map<int, anim_history>;
    using entity_set = std::bitset<snapshot_entity_capacity>;

    static std::mutex s_ringMutex;
    static std::array<recorded_snapshot, ring_capacity> s_ring;
    static std::size_t s_head = 0;
    static std::size_t s_count = 0;
    static int s_lastServerTime = 0;
    static int s_lastActorCapWarningTime = INT_MIN / 2;
    static anim_history_map s_animHistory;

    static std::array<int, max_clients> s_killcamEntity = { no_entity, no_entity, no_entity, no_entity };
    static std::array<int, max_clients> s_killcamLookAt = { no_entity, no_entity, no_entity, no_entity };
    static killcam_camera s_camera;

    static bool s_rewindActive = false;
    static int s_rewindStartTime = 0;
    static int s_rewindMs = 0;
    static int s_rewindSourceEnd = 0;
    // Live serverTimes of the snapshots the replay was put into, so cgame interpolates exactly those.
    static int s_replayLiveFirst = INT_MAX;
    static int s_replayLiveLast = INT_MIN;

    // killcam_queue marks a kill; the footage around it is kept past the record window and,
    // when a checkpoint load sends serverTime back, carried over into the new timeline.
    static bool s_queued = false;
    static int s_queuedKillTime = 0;
    static std::string s_queuedMap;
    static std::vector<recorded_snapshot> s_carried;
    static anim_history_map s_carriedAnimHistory;
    static bool s_playingCarried = false;
    static int s_carriedKillTime = 0;
    static int s_carriedKillcamEntity = no_entity;
    static int s_carriedKillcamLookAt = no_entity;
    static std::string s_carriedMap;
    static int s_staleBodySnapshotsRemaining = 0;
    static int s_lastLoggedSecond = -1;
    static std::vector<int> s_liveDeadEntities;
    static entity_set s_replayEntities;

    // Main-thread state, only touched from scheduler::pipeline::main.
    static float s_gravity = default_gravity;
    static float s_lowGravity = default_gravity * default_low_gravity_scale;
    static float s_moonGravity = default_gravity * default_moon_gravity_scale;
    static bool s_ragdollLifeRaised = false;
    static int s_savedRagdollLife = 0;
    // HUD that belongs to the player's own view and is wrong once the camera follows the killcam
    // entity: the first-person gun, the crosshair and the grenade indicator.
    struct entity_view_dvar
    {
        const char* name;
        bool boolean;
        const char* hiddenValue;
        bool saved = false;
        std::string savedValue;
    };

    static entity_view_dvar s_entityViewDvars[] = {
        { "cg_drawGun", true, "0" },
        { "cg_drawCrosshair", true, "0" },
        { "cg_hudGrenadeIndicatorFadeUp", true, "0" },
    };
    static bool s_entityViewHudHidden = false;

    // Ring-locked: what the replay last asked for, so the main thread only hears about changes.
    static bool s_entityViewHudRequested = false;

    static utils::detour s_getSnapshotDetour;
    static utils::detour s_predictPlayerStateDetour;
    static void*s_predictPlayerStateOriginal = nullptr;
    static std::uint8_t s_infoCommandNode[32]{};
    static std::uint8_t s_rewindCommandNode[32]{};
    static std::uint8_t s_dumpCommandNode[32]{};

    template <typename T>
    static T read(const std::uint8_t* base, std::size_t offset)
    {
        T value{};
        std::memcpy(&value, base + offset, sizeof(value));
        return value;
    }

    template <typename T>
    static void write(std::uint8_t* base, std::size_t offset, const T& value)
    {
        std::memcpy(base + offset, &value, sizeof(value));
    }

    static std::uint32_t read_count(const std::uint8_t* snapshot, std::size_t offset, std::size_t capacity)
    {
        const std::int32_t count = read<std::int32_t>(snapshot, offset);
        if (count < 0)
            return 0;
        return std::min(static_cast<std::uint32_t>(count), static_cast<std::uint32_t>(capacity));
    }

    static bool is_dead(const std::uint8_t* entity)
    {
        return (read<std::int32_t>(entity, entity_flags_offset) & entity_flag_dead) != 0;
    }

    static const std::uint8_t* find_entity(const std::uint8_t* entities, std::uint32_t entityCount, int number)
    {
        for (std::uint32_t i = 0; i < entityCount; ++i)
        {
            const std::uint8_t* const entity = entities + i * snapshot_entity_size;
            if (read<int>(entity, 0) == number)
                return entity;
        }
        return nullptr;
    }

    static const recorded_snapshot& ring_at_age(std::size_t age)
    {
        return s_ring[(s_head + ring_capacity - age) % ring_capacity];
    }

    static const recorded_snapshot& ring_oldest()
    {
        return ring_at_age(s_count - 1);
    }

    static void print(const char* fmt, ...)
    {
        char text[512]{};
        va_list args;
        va_start(args, fmt);
        vsnprintf(text, sizeof(text), fmt, args);
        va_end(args);

        reinterpret_cast<com_printf_fn>(com_printf_addr)(console_channel, "%s", text);
        diag_log("%s", text);
    }

    static void set_dvar(const char* name, const char* value)
    {
        reinterpret_cast<dvar_set_command_fn>(dvar_set_command_addr)(name, value);
    }

    static float read_positive_float_dvar(const char* name, float fallback)
    {
        const dvar_t* const dvar = Dvar_FindVar(name);
        return dvar && dvar->current.value > 0.0f ? dvar->current.value : fallback;
    }

    static void raise_ragdoll_life()
    {
        if (s_ragdollLifeRaised)
            return;
        const dvar_t* const dvar = Dvar_FindVar(ragdoll_life_dvar);
        if (!dvar)
            return;
        s_savedRagdollLife = dvar->current.integer;
        set_dvar(ragdoll_life_dvar, ragdoll_life_during_rewind);
        s_ragdollLifeRaised = true;
    }

    static void restore_ragdoll_life();

    // Main thread: hides the player's own-view HUD while the camera is away from the player,
    // putting each dvar back to what it was afterwards.
    static void set_entity_view_hud_hidden(bool hidden)
    {
        if (hidden == s_entityViewHudHidden)
            return;
        for (entity_view_dvar& entry : s_entityViewDvars)
        {
            if (hidden)
            {
                const dvar_t* const dvar = Dvar_FindVar(entry.name);
                entry.saved = dvar != nullptr;
                if (!dvar)
                    continue;
                if (entry.boolean)
                    entry.savedValue = dvar->current.enabled ? "1" : "0";
                else
                {
                    char value[32]{};
                    std::snprintf(value, sizeof(value), "%g", dvar->current.value);
                    entry.savedValue = value;
                }
                set_dvar(entry.name, entry.hiddenValue);
            }
            else if (entry.saved)
            {
                set_dvar(entry.name, entry.savedValue.c_str());
                entry.saved = false;
            }
        }
        s_entityViewHudHidden = hidden;
    }

    // Called with the ring locked, from the snapshot hook.
    static void request_entity_view_hud_hidden(bool hidden)
    {
        if (hidden == s_entityViewHudRequested)
            return;
        s_entityViewHudRequested = hidden;
        scheduler::once([hidden]()
        {
            set_entity_view_hud_hidden(hidden);
        }, scheduler::pipeline::main);
    }

    // Main thread.
    static void on_rewind_ended()
    {
        restore_ragdoll_life();
        set_entity_view_hud_hidden(false);
        set_dvar(killcam_overlay_dvar, "0");
    }

    static void restore_ragdoll_life()
    {
        if (!s_ragdollLifeRaised)
            return;
        set_dvar(ragdoll_life_dvar, std::to_string(s_savedRagdollLife).c_str());
        s_ragdollLifeRaised = false;
    }

    static void record_anim_history(const std::uint8_t* snapshot, std::uint32_t entityCount, std::uint32_t animCmdCount, int serverTime, int keepFrom)
    {
        for (std::uint32_t i = 0; i < entityCount; ++i)
        {
            const int number = read<int>(snapshot + snapshot_entities_offset + i * snapshot_entity_size, 0);
            const auto it = s_animHistory.find(number);
            if (it == s_animHistory.end())
                continue;
            // A gap means the number was freed and may now belong to a different entity.
            if (serverTime - it->second.lastSeenTime > anim_history_reuse_gap_ms)
                it->second.cmds.clear();
            it->second.lastSeenTime = serverTime;
        }

        for (std::uint32_t i = 0; i < animCmdCount; ++i)
        {
            const std::uint8_t* const cmd = snapshot + snapshot_anim_cmds_offset + i * snapshot_anim_cmd_size;
            anim_history& history = s_animHistory[read<int>(cmd, anim_cmd_entity_offset)];
            history.lastSeenTime = serverTime;
            if (history.cmds.size() >= anim_history_capacity)
                history.cmds.erase(history.cmds.begin());
            anim_cmd_record& record = history.cmds.emplace_back();
            record.serverTime = serverTime;
            std::memcpy(record.data.data(), cmd, snapshot_anim_cmd_size);
        }

        for (auto it = s_animHistory.begin(); it != s_animHistory.end();)
        {
            if (it->second.lastSeenTime < keepFrom)
                it = s_animHistory.erase(it);
            else
                ++it;
        }
    }

    static void append(std::vector<std::uint8_t>& data, const std::uint8_t* source, std::size_t size)
    {
        data.insert(data.end(), source, source + size);
    }

    static void clear_carried()
    {
        s_carried.clear();
        s_carriedAnimHistory.clear();
        s_playingCarried = false;
    }

    // Called with the ring locked. Ends a rewind that has no live snapshot to hand back to.
    static void abort_rewind()
    {
        if (!s_rewindActive)
            return;
        s_rewindActive = false;
        s_camera = {};
        if (s_playingCarried)
            clear_carried();
        s_entityViewHudRequested = false;
        scheduler::once(on_rewind_ended, scheduler::pipeline::main);
        diag_log(__FUNCTION__ " rewind aborted\n");
    }

    // Called with the ring locked. Moves (consumeRing) or copies the queued kill's footage out of
    // the ring into the carried store, which outlives a checkpoint load and the record window.
    static void carry_queued_killcam(bool consumeRing)
    {
        if (!s_queued || s_count == 0)
            return;
        s_queued = false;

        const int windowStart = s_queuedKillTime - max_rewind_ms;
        std::size_t first = s_count - 1;
        for (std::size_t age = s_count; age-- > 0;)
        {
            if (ring_at_age(age).serverTime <= windowStart)
                first = age;
        }

        s_carriedKillcamEntity = s_killcamEntity[host_client];
        s_carriedKillcamLookAt = s_killcamLookAt[host_client];
        if (consumeRing)
            s_carriedAnimHistory = std::move(s_animHistory);
        else
            s_carriedAnimHistory = s_animHistory;
        s_carried.clear();
        s_carried.reserve(first + 1);
        for (std::size_t age = first + 1; age-- > 0;)
        {
            recorded_snapshot& entry = s_ring[(s_head + ring_capacity - age) % ring_capacity];
            if (consumeRing)
                s_carried.push_back(std::move(entry));
            else
                s_carried.push_back(entry);
        }
        s_playingCarried = false;
        s_carriedKillTime = s_queuedKillTime;
        s_carriedMap = s_queuedMap;
        diag_log("rewind: kept %u snapshots (serverTime %d..%d) for the queued killcam at %d\n",
            static_cast<unsigned>(s_carried.size()), s_carried.front().serverTime, s_carried.back().serverTime, s_carriedKillTime);
    }

    static void record(const std::uint8_t* snapshot)
    {
        const int serverTime = read<int>(snapshot, snapshot_server_time_offset);

        std::lock_guard lock(s_ringMutex);
        if (s_count != 0 && serverTime <= s_lastServerTime)
        {
            if (serverTime == s_lastServerTime)
                return;
            // Checkpoint load, map change or restart: the recording no longer applies.
            diag_log("rewind: serverTime went back from %d to %d, discarding recording\n", s_lastServerTime, serverTime);
            abort_rewind();
            carry_queued_killcam(true);
            s_count = 0;
            s_animHistory.clear();
            s_killcamEntity.fill(no_entity);
            s_killcamLookAt.fill(no_entity);
            s_camera = {};
            s_lastActorCapWarningTime = INT_MIN / 2;
            s_replayLiveFirst = INT_MAX;
            s_replayLiveLast = INT_MIN;
        }

        const std::size_t slot = s_count == 0 ? 0 : (s_head + 1) % ring_capacity;
        // A full ring is about to overwrite its oldest snapshot; save the queued kill's footage first.
        if (s_queued && s_count == ring_capacity && s_ring[slot].serverTime >= s_queuedKillTime - max_rewind_ms)
            carry_queued_killcam(false);
        recorded_snapshot& entry = s_ring[slot];
        entry.serverTime = serverTime;
        entry.entityCount = read_count(snapshot, snapshot_entity_count_offset, snapshot_entity_capacity);
        entry.clientCount = read_count(snapshot, snapshot_client_count_offset, snapshot_client_capacity);
        entry.actorCount = read_count(snapshot, snapshot_actor_count_offset, snapshot_actor_capacity);
        entry.animCmdCount = read_count(snapshot, snapshot_anim_cmd_count_offset, snapshot_anim_cmd_capacity);
        if (entry.actorCount >= snapshot_actor_capacity && serverTime - s_lastActorCapWarningTime >= actor_cap_warning_interval_ms)
        {
            s_lastActorCapWarningTime = serverTime;
            diag_log("rewind: WARNING snapshot at serverTime %d has %u AI, the engine limit -- AI beyond it are not sent and cannot be replayed\n",
                serverTime, entry.actorCount);
        }
        const std::uint8_t* const cg = *reinterpret_cast<const std::uint8_t* const*>(cg_array_ptr_addr);
        entry.hasViewAngles = cg != nullptr && !s_rewindActive;
        if (entry.hasViewAngles)
            std::memcpy(entry.viewAngles, cg + cg_predicted_view_angles_offset, sizeof(entry.viewAngles));

        entry.data.clear();
        append(entry.data, snapshot, snapshot_header_size);
        append(entry.data, snapshot + snapshot_anim_cmds_offset, entry.animCmdCount * snapshot_anim_cmd_size);
        append(entry.data, snapshot + snapshot_anim_applied_offset, snapshot_anim_applied_size);
        append(entry.data, snapshot + snapshot_entities_offset, entry.entityCount * snapshot_entity_size);
        append(entry.data, snapshot + snapshot_clients_offset, entry.clientCount * snapshot_client_size);
        append(entry.data, snapshot + snapshot_actors_offset, entry.actorCount * snapshot_actor_size);
        append(entry.data, snapshot + snapshot_tail_offset, snapshot_tail_size);

        int keepFrom = serverTime - record_window_ms;
        if (s_queued)
            keepFrom = std::min(keepFrom, s_queuedKillTime - max_rewind_ms);
        record_anim_history(snapshot, entry.entityCount, entry.animCmdCount, serverTime, keepFrom);

        s_head = slot;
        s_count = std::min(s_count + 1, ring_capacity);
        s_lastServerTime = serverTime;
        while (s_count > 1 && ring_oldest().serverTime < keepFrom)
            --s_count;
    }

    static const recorded_snapshot* find_recorded(int targetTime)
    {
        const recorded_snapshot* found = nullptr;
        for (std::size_t i = 0; i < s_count; ++i)
        {
            found = &ring_at_age(i);
            if (found->serverTime <= targetTime)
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
            if (found->serverTime <= targetTime)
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
        take(snapshot + snapshot_anim_applied_offset, snapshot_anim_applied_size);
        take(snapshot + snapshot_entities_offset, entry.entityCount * snapshot_entity_size);
        take(snapshot + snapshot_clients_offset, entry.clientCount * snapshot_client_size);
        take(snapshot + snapshot_actors_offset, entry.actorCount * snapshot_actor_size);
        take(snapshot + snapshot_tail_offset, snapshot_tail_size);
    }

    static void shift_entity_times(std::uint8_t* snapshot, int delta)
    {
        const std::uint32_t count = read_count(snapshot, snapshot_entity_count_offset, snapshot_entity_capacity);
        for (std::uint32_t i = 0; i < count; ++i)
        {
            std::uint8_t* const entity = snapshot + snapshot_entities_offset + i * snapshot_entity_size;
            for (const std::size_t offset : entity_trajectory_time_offsets)
            {
                if (!is_time_based_trajectory(entity[offset - trajectory_type_to_time_offset]))
                    continue;
                const int time = read<int>(entity, offset);
                if (time != 0)
                    write(entity, offset, time + delta);
            }
        }
    }

    static void shift_anim_cmd_times(std::uint8_t* snapshot, int delta)
    {
        const std::uint32_t count = read_count(snapshot, snapshot_anim_cmd_count_offset, snapshot_anim_cmd_capacity);
        for (std::uint32_t i = 0; i < count; ++i)
        {
            std::uint8_t* const cmd = snapshot + snapshot_anim_cmds_offset + i * snapshot_anim_cmd_size;
            write(cmd, anim_cmd_time_offset, read<int>(cmd, anim_cmd_time_offset) + delta);
        }
    }

    static void collect_dead_entities(const std::uint8_t* snapshot, std::vector<int>& numbers)
    {
        numbers.clear();
        const std::uint32_t count = read_count(snapshot, snapshot_entity_count_offset, snapshot_entity_capacity);
        for (std::uint32_t i = 0; i < count; ++i)
        {
            const std::uint8_t* const entity = snapshot + snapshot_entities_offset + i * snapshot_entity_size;
            if (is_dead(entity))
                numbers.push_back(read<int>(entity, 0));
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
        write(snapshot, countOffset, kept);
    }

    // Hides entities that are dead live but alive in the replay, so the client drops them and
    // rebuilds them as new actors instead of drawing nothing.
    static void strip_revived_entities(std::uint8_t* snapshot, const std::vector<int>& liveDead)
    {
        if (liveDead.empty())
            return;

        std::vector<int> revived;
        const std::uint32_t count = read_count(snapshot, snapshot_entity_count_offset, snapshot_entity_capacity);
        for (std::uint32_t i = 0; i < count; ++i)
        {
            const std::uint8_t* const entity = snapshot + snapshot_entities_offset + i * snapshot_entity_size;
            const int number = read<int>(entity, 0);
            if (!is_dead(entity) && contains(liveDead, number))
                revived.push_back(number);
        }
        if (revived.empty())
            return;

        const auto remove_at = [&revived](std::size_t numberOffset)
        {
            return [&revived, numberOffset](const std::uint8_t* record) { return contains(revived, read<int>(record, numberOffset)); };
        };
        compact_records(snapshot, snapshot_entity_count_offset, snapshot_entity_capacity, snapshot_entities_offset, snapshot_entity_size, remove_at(0));
        compact_records(snapshot, snapshot_actor_count_offset, snapshot_actor_capacity, snapshot_actors_offset, snapshot_actor_size, remove_at(actor_entity_number_offset));
        compact_records(snapshot, snapshot_anim_cmd_count_offset, snapshot_anim_cmd_capacity, snapshot_anim_cmds_offset, snapshot_anim_cmd_size, remove_at(anim_cmd_entity_offset));
        diag_log(__FUNCTION__ " held back %u entities that are dead live but alive in the replay\n", static_cast<unsigned>(revived.size()));
    }

    static bool same_anim_slot(const std::uint8_t* a, const std::uint8_t* b)
    {
        return read<int>(a, anim_cmd_type_offset) == read<int>(b, anim_cmd_type_offset)
            && read<int>(a, anim_cmd_anim_offset) == read<int>(b, anim_cmd_anim_offset)
            && read<int>(a, anim_cmd_anim2_offset) == read<int>(b, anim_cmd_anim2_offset);
    }

    using anim_cmd = std::array<std::uint8_t, snapshot_anim_cmd_size>;

    // A type 1 cmd with the tree flag on anim 0 calls sub_41F500(tree, 0, 0.0), the same reset
    // sub_50E3D0 does to an actor's tree. Built from a real cmd so the header fields stay valid.
    static anim_cmd make_reset_cmd(const std::uint8_t* source)
    {
        anim_cmd cmd{};
        std::memcpy(cmd.data(), source, cmd.size());
        write(cmd.data(), anim_cmd_type_offset, anim_cmd_type_clear);
        write(cmd.data(), anim_cmd_anim_offset, 0);
        write(cmd.data(), anim_cmd_anim2_offset, 0);
        write(cmd.data(), anim_cmd_blend_time_offset, 0.0f);
        write(cmd.data(), anim_cmd_flags_offset, anim_cmd_flag_tree);
        return cmd;
    }

    // Rebuilds one entity's anim tree as of `beforeTime`: a reset, then the latest cmd for each
    // anim, oldest first, so the client applies them in their original order.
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

    // The client only applies anim cmds that arrive in its current snapshots, both to existing
    // DObjs and to ones it has just created (sub_6008B0 -> sub_4B8D80), and the snapshot only
    // carries anim changes. Entities new to the stream, or whose anims belong to another point in
    // time, get their anim state rebuilt from history in front of the snapshot's own cmds, so
    // their DObj shows the right pose instead of the bind (T) pose.
    static void backfill_anim_cmds(std::uint8_t* snapshot, int beforeTime, const entity_set& skip, const anim_history_map& histories)
    {
        const std::uint32_t entityCount = read_count(snapshot, snapshot_entity_count_offset, snapshot_entity_capacity);
        const std::uint32_t animCmdCount = read_count(snapshot, snapshot_anim_cmd_count_offset, snapshot_anim_cmd_capacity);
        const std::size_t free = snapshot_anim_cmd_capacity - animCmdCount;

        std::vector<const anim_history*> candidates;
        for (std::uint32_t i = 0; i < entityCount; ++i)
        {
            const int number = read<int>(snapshot + snapshot_entities_offset + i * snapshot_entity_size, 0);
            if (number < 0 || static_cast<std::size_t>(number) >= skip.size() || skip.test(number))
                continue;
            const auto it = histories.find(number);
            if (it != histories.end() && !it->second.cmds.empty())
                candidates.push_back(&it->second);
        }
        if (candidates.empty())
            return;

        const std::size_t perEntity = std::min(anim_backfill_per_entity, free / candidates.size());
        std::vector<anim_cmd> backfill;
        for (const anim_history* const history : candidates)
            collect_backfill(*history, beforeTime, perEntity, backfill);
        if (backfill.empty())
            return;

        std::uint8_t* const cmds = snapshot + snapshot_anim_cmds_offset;
        std::memmove(cmds + backfill.size() * snapshot_anim_cmd_size, cmds, animCmdCount * snapshot_anim_cmd_size);
        std::memcpy(cmds, backfill.data(), backfill.size() * snapshot_anim_cmd_size);
        write(snapshot, snapshot_anim_cmd_count_offset, static_cast<std::int32_t>(animCmdCount + backfill.size()));
        std::memset(snapshot + snapshot_anim_applied_offset, 0, snapshot_anim_applied_size);
    }

    static entity_set entities_in(const std::uint8_t* snapshot)
    {
        entity_set present;
        const std::uint32_t count = read_count(snapshot, snapshot_entity_count_offset, snapshot_entity_capacity);
        for (std::uint32_t i = 0; i < count; ++i)
        {
            const int number = read<int>(snapshot + snapshot_entities_offset + i * snapshot_entity_size, 0);
            if (number >= 0 && static_cast<std::size_t>(number) < present.size())
                present.set(number);
        }
        return present;
    }

    static void evaluate_trajectory(const std::uint8_t* entity, int atTime, float* position, float* velocity)
    {
        const std::uint8_t type = entity[entity_trajectory_type_offset];
        const int trTime = read<int>(entity, entity_trajectory_time_offset);
        float base[3]{};
        float delta[3]{};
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
            gravity = s_lowGravity;
            break;
        case trajectory_moon_gravity:
            gravity = s_moonGravity;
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
        float base[3]{};
        float delta[3]{};
        std::memcpy(base, entity + entity_apos_base_offset, sizeof(base));
        std::memcpy(delta, entity + entity_apos_delta_offset, sizeof(delta));
        const float t = (type == trajectory_linear || type == trajectory_linear_stop)
            ? static_cast<float>(atTime - read<int>(entity, entity_apos_time_offset)) * 0.001f : 0.0f;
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

    // Rodrigues rotation of `point` around the unit `axis`.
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
        result.fraction = read<float>(trace, trace_fraction_offset);
        result.startSolid = trace[trace_start_solid_offset] != 0;
        return result;
    }

    // CG_KillcamCameraTrace: pulls the camera in front of walls between the entity and the
    // desired position, sliding it along the hit surface.
    static void killcam_camera_trace(const float* entityOrigin, const float* desired, float* campos)
    {
        const float* const camMins = reinterpret_cast<const float*>(camera_trace_mins_addr);
        const float* const camMaxs = reinterpret_cast<const float*>(camera_trace_maxs_addr);
        constexpr float thin[3]{};
        constexpr float push_out = 5.0f + 1.0f;

        float origin[3] = { entityOrigin[0], entityOrigin[1], entityOrigin[2] };
        std::memcpy(campos, desired, sizeof(float) * 3);
        trace_result trace = trace_capsule(origin, campos, camMins, camMaxs);
        for (int tryCount = 0; tryCount < 3 && trace.startSolid; ++tryCount)
        {
            trace = trace_capsule(origin, campos, thin, thin);
            if (trace.fraction == 1.0f)
            {
                origin[2] += push_out;
            }
            else
            {
                for (int i = 0; i < 3; ++i)
                    origin[i] += push_out * trace.normal[i];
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

    // LookAtBothPoints: aims between the target and the entity, favouring the target once
    // they are more than ~10 degrees apart, and never straight down.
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
        if (read<std::int16_t>(entity, entity_type_offset) != entity_type_missile)
            return killcam_entity_type::scripted;
        return entity[entity_trajectory_type_offset] == trajectory_linear ? killcam_entity_type::rocket : killcam_entity_type::explosive;
    }

    // Caches the entity and look-at positions for this snapshot (CG_TransitionKillcam and
    // UpdateKillCamEntityCache). The camera keeps the last known pose once the entity is gone.
    static bool cache_killcam_entity(killcam_camera& camera, const std::uint8_t* snapshot, int serverTime, int entityNumber, int lookAtNumber)
    {
        if (camera.entity != entityNumber)
        {
            camera = {};
            camera.entity = entityNumber;
        }

        const std::uint32_t entityCount = read_count(snapshot, snapshot_entity_count_offset, snapshot_entity_capacity);
        const std::uint8_t* const entities = snapshot + snapshot_entities_offset;
        if (const std::uint8_t* const entity = find_entity(entities, entityCount, entityNumber))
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
            if (const std::uint8_t* const target = find_entity(entities, entityCount, lookAtNumber))
            {
                float velocity[3];
                evaluate_trajectory(target, serverTime, camera.lookAt, velocity);
                camera.lookAt[2] += killcam_lookat_height;
                camera.hasLookAt = true;
            }
        }
        if (!camera.hasLookAt)
        {
            // MP always has a victim to look at; without one, look ahead along the entity's path.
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

    // CG_UpdateExplosiveKillCam: behind the explosive on the far side from its target, at the same
    // distance for grenades and rockets. Rockets and fast projectiles ease to a stop short of the
    // target so the impact stays in view.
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

        float desired[3];
        for (int i = 0; i < 3; ++i)
            desired[i] = origin[i] + explosive_up_dist * up[i] - explosive_back_dist * delta[i];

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

    // CG_UpdateScriptedKillCam: the entity is the camera; with no angles of its own it looks at
    // the target.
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
        const float viewHeight = read<float>(snapshot, snapshot_ps_view_height_offset);
        const float origin[3] = { camera.origin[0], camera.origin[1], camera.origin[2] - viewHeight };
        const float velocity[3]{};
        std::memcpy(snapshot + snapshot_ps_origin_offset, origin, sizeof(origin));
        std::memcpy(snapshot + snapshot_ps_velocity_offset, velocity, sizeof(velocity));
        std::memcpy(snapshot + snapshot_ps_view_angles_offset, camera.angles, sizeof(camera.angles));
    }

    static void prepare_rewind_on_main_thread()
    {
        scheduler::once([]()
        {
            const float gravity = read_positive_float_dvar(gravity_dvar, default_gravity);
            const float lowGravity = read_positive_float_dvar(low_gravity_dvar, gravity * default_low_gravity_scale);
            const float moonGravity = read_positive_float_dvar(moon_gravity_dvar, gravity * default_moon_gravity_scale);
            {
                std::lock_guard lock(s_ringMutex);
                s_gravity = gravity;
                s_lowGravity = lowGravity;
                s_moonGravity = moonGravity;
            }
            raise_ragdoll_life();
            set_dvar(killcam_overlay_dvar, "1");
        }, scheduler::pipeline::main);
    }

    static void finish_rewind(std::uint8_t* liveSnapshot, int liveTime)
    {
        s_rewindActive = false;
        s_camera = {};
        // Live actors still carry the replay's anims; bring them back to their live state.
        backfill_anim_cmds(liveSnapshot, liveTime, {}, s_animHistory);
        if (s_playingCarried)
            clear_carried();
        s_entityViewHudRequested = false;
        scheduler::once(on_rewind_ended, scheduler::pipeline::main);
        diag_log(__FUNCTION__ " rewind finished\n");
    }

    static void substitute(std::uint8_t* snapshot)
    {
        std::lock_guard lock(s_ringMutex);
        if (!s_rewindActive)
            return;

        const int liveTime = read<int>(snapshot, snapshot_server_time_offset);
        const int elapsed = liveTime - s_rewindStartTime;
        if (elapsed < 0 || elapsed >= s_rewindMs)
        {
            diag_log("rewind: ending at live serverTime %d (elapsed %d of %d ms)\n", liveTime, elapsed, s_rewindMs);
            finish_rewind(snapshot, liveTime);
            return;
        }

        const int target = s_rewindSourceEnd - s_rewindMs + elapsed;
        const recorded_snapshot* const entry = s_playingCarried ? find_carried(target) : find_recorded(target);
        if (!entry || entry->data.empty())
        {
            diag_log("rewind: no recorded snapshot for target %d\n", target);
            return;
        }

        std::uint8_t liveHeader[snapshot_ps_offset];
        std::memcpy(liveHeader, snapshot, sizeof(liveHeader));
        const int liveCommandTime = read<int>(snapshot, snapshot_command_time_offset);

        const bool stripStaleBodies = s_staleBodySnapshotsRemaining > 0;
        if (stripStaleBodies)
        {
            --s_staleBodySnapshotsRemaining;
            collect_dead_entities(snapshot, s_liveDeadEntities);
        }

        unpack(*entry, snapshot);
        if (stripStaleBodies)
            strip_revived_entities(snapshot, s_liveDeadEntities);

        // Entities already in the previous replayed snapshot have the right anims applied.
        backfill_anim_cmds(snapshot, entry->serverTime, s_replayEntities, s_playingCarried ? s_carriedAnimHistory : s_animHistory);
        s_replayEntities = entities_in(snapshot);

        const int killcamEntity = s_playingCarried ? s_carriedKillcamEntity : s_killcamEntity[host_client];
        const int killcamLookAt = s_playingCarried ? s_carriedKillcamLookAt : s_killcamLookAt[host_client];
        const bool killcamCamera = update_killcam_camera(s_camera, snapshot, entry->serverTime, killcamEntity, killcamLookAt);
        // The camera only moves to the killcam entity once it exists in the replay (its birth
        // time); until then, and for kills with no killcam entity, the view is the player's own.
        request_entity_view_hud_hidden(killcamCamera);

        const int delta = liveTime - entry->serverTime;
        std::memcpy(snapshot, liveHeader, sizeof(liveHeader));
        write(snapshot, snapshot_command_time_offset, liveCommandTime);
        shift_entity_times(snapshot, delta);
        shift_anim_cmd_times(snapshot, delta);
        s_replayLiveFirst = std::min(s_replayLiveFirst, liveTime);
        s_replayLiveLast = liveTime;
        if (entry->hasViewAngles)
            std::memcpy(snapshot + snapshot_ps_view_angles_offset, entry->viewAngles, sizeof(entry->viewAngles));
        if (killcamCamera)
            apply_killcam_camera(s_camera, snapshot);

        if (elapsed / 1000 != s_lastLoggedSecond)
        {
            s_lastLoggedSecond = elapsed / 1000;
            const float* const origin = reinterpret_cast<const float*>(snapshot + snapshot_ps_origin_offset);
            diag_log("rewind: live %d elapsed %d -> target %d, replaying recorded %d, view (%.0f %.0f %.0f), killcam entity %d %s\n",
                liveTime, elapsed, target, entry->serverTime, origin[0], origin[1], origin[2],
                killcamEntity, killcamCamera ? "followed" : "not in this snapshot");
        }
    }

    // Called with the ring locked.
    static void begin_playback(int sourceEnd, int milliseconds, bool carried)
    {
        s_rewindStartTime = s_lastServerTime;
        s_rewindSourceEnd = sourceEnd;
        s_rewindMs = milliseconds;
        s_replayLiveFirst = INT_MAX;
        s_replayLiveLast = INT_MIN;
        s_playingCarried = carried;
        s_rewindActive = true;
        s_lastLoggedSecond = -1;
        s_staleBodySnapshotsRemaining = stale_body_strip_snapshots;
        s_replayEntities.reset();
        s_camera = {};

        prepare_rewind_on_main_thread();
        diag_log(__FUNCTION__ " rewinding %d ms ending at serverTime %d%s\n", s_rewindMs, s_rewindSourceEnd, carried ? " (carried)" : "");
    }

    static bool start_rewind(int milliseconds)
    {
        std::lock_guard lock(s_ringMutex);
        if (s_count == 0 || milliseconds <= 0 || s_rewindActive)
            return false;

        const int available = s_ring[s_head].serverTime - ring_oldest().serverTime;
        s_rewindMs = std::min({ milliseconds, max_rewind_ms, available });
        if (s_rewindMs <= 0)
            return false;

        diag_log("rewind: killcam_start(%d), recorded %d..%d (%d ms)\n",
            milliseconds, ring_oldest().serverTime, s_ring[s_head].serverTime, available);
        begin_playback(s_lastServerTime, s_rewindMs, false);
        return true;
    }

    // Whether cgame's newest snapshot carries the replay. Those are interpolated like a demo
    // instead of predicted from the live usercmds; MP's killcam does that through the follow
    // flag (otherFlags & 2), which also makes cgame draw the player as a spectator.
    static bool __cdecl replaying_next_snap()
    {
        const std::uint8_t* const cg = *reinterpret_cast<const std::uint8_t* const*>(cg_array_ptr_addr);
        if (!cg)
            return false;
        const std::uint8_t* const nextSnap = *reinterpret_cast<const std::uint8_t* const*>(cg + cg_next_snap_offset);
        if (!nextSnap)
            return false;
        const int serverTime = read<int>(nextSnap, snapshot_server_time_offset);
        std::lock_guard lock(s_ringMutex);
        return serverTime >= s_replayLiveFirst && serverTime <= s_replayLiveLast;
    }

    // CG_PredictPlayerState(localClientNum@edi): CG_InterpolatePlayerState(localClientNum, false)
    // for replayed snapshots, the original otherwise.
    static __declspec(naked) void cg_predict_player_state_stub()
    {
        __asm
        {
            call replaying_next_snap
            test al, al
            jz predict
            push 0
            push edi
            mov eax, 0x890130 // cg_interpolate_player_state_addr
            call eax
            add esp, 8
            ret
        predict:
            jmp s_predictPlayerStateOriginal
        }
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

    // Argument 1 of the console command being executed, or nullptr.
    static const char* command_arg1()
    {
        const int* const args = reinterpret_cast<sys_get_value_fn>(sys_get_value_addr)(cmd_args_value_index);
        const int argc = args[args[0] + cmd_args_argc_offset];
        const char* const* const argv = reinterpret_cast<const char* const*>(args[args[0] + cmd_args_argv_offset]);
        return argc > 1 ? argv[1] : nullptr;
    }

    static void __cdecl rewind_command()
    {
        const char* const arg = command_arg1();
        const float seconds = arg ? static_cast<float>(std::atof(arg)) : 5.0f;
        if (!start_rewind(seconds > 0.0f ? static_cast<int>(seconds * 1000.0f) : 0))
            print("rewind: nothing recorded to rewind\n");
    }

    static void __cdecl rewind_dump_command()
    {
        constexpr const char* dump_directory = "redux";
        constexpr const char* dump_path = "redux/rewind_dump.bin";
        constexpr int dump_ages_ms[] = { 0, 1000, 3000 };

        const char* const arg = command_arg1();
        const bool dumpAll = arg && _stricmp(arg, "all") == 0;

        std::string output;
        {
            std::lock_guard lock(s_ringMutex);
            if (s_count == 0)
            {
                print("rewind_dump: no snapshots recorded\n");
                return;
            }

            std::vector<const recorded_snapshot*> entries;
            if (dumpAll)
            {
                for (std::size_t i = 0; i < s_count; ++i)
                    entries.push_back(&ring_at_age(i));
            }
            else
            {
                for (const int age : dump_ages_ms)
                    entries.push_back(find_recorded(s_lastServerTime - age));
            }

            for (const recorded_snapshot* const entry : entries)
            {
                const std::uint32_t header[] = { static_cast<std::uint32_t>(entry->serverTime), entry->entityCount, entry->clientCount,
                    entry->actorCount, entry->animCmdCount, static_cast<std::uint32_t>(entry->data.size()) };
                output.append(reinterpret_cast<const char*>(header), sizeof(header));
                output.append(reinterpret_cast<const char*>(entry->data.data()), entry->data.size());
            }
        }

        std::error_code error;
        std::filesystem::create_directories(dump_directory, error);
        std::ofstream file(dump_path, std::ios::binary | std::ios::trunc);
        if (file && file.write(output.data(), static_cast<std::streamsize>(output.size())))
            print("rewind_dump: wrote %u bytes to %s\n", static_cast<unsigned>(output.size()), dump_path);
        else
            print("rewind_dump: failed to write %s\n", dump_path);
    }

    static void __cdecl rewind_info_command()
    {
        std::lock_guard lock(s_ringMutex);
        if (s_count == 0)
        {
            print("rewind: no snapshots recorded\n");
            return;
        }

        std::size_t totalBytes = 0;
        std::size_t totalEntities = 0;
        std::size_t totalActors = 0;
        std::size_t totalAnimCmds = 0;
        std::uint32_t maxActors = 0;
        std::size_t cappedSnapshots = 0;
        for (std::size_t i = 0; i < s_count; ++i)
        {
            const recorded_snapshot& entry = ring_at_age(i);
            maxActors = std::max(maxActors, entry.actorCount);
            if (entry.actorCount >= snapshot_actor_capacity)
                ++cappedSnapshots;
            totalBytes += entry.data.size();
            totalEntities += entry.entityCount;
            totalActors += entry.actorCount;
            totalAnimCmds += entry.animCmdCount;
        }

        const recorded_snapshot& latest = s_ring[s_head];
        const recorded_snapshot& oldest = ring_oldest();
        print("rewind: %u snapshots, serverTime %d..%d (%d ms)\n",
            static_cast<unsigned>(s_count), oldest.serverTime, latest.serverTime, latest.serverTime - oldest.serverTime);
        print("rewind: avg per snapshot: %u entities, %u actors, %u anim cmds\n",
            static_cast<unsigned>(totalEntities / s_count), static_cast<unsigned>(totalActors / s_count), static_cast<unsigned>(totalAnimCmds / s_count));
        print("rewind: most AI in one snapshot: %u of %u (%u snapshots at the limit)\n",
            maxActors, static_cast<unsigned>(snapshot_actor_capacity), static_cast<unsigned>(cappedSnapshots));
        print("rewind: %u KB stored, anim history for %u entities\n",
            static_cast<unsigned>(totalBytes / 1024), static_cast<unsigned>(s_animHistory.size()));
    }

    bool on_screen()
    {
        return replaying_next_snap();
    }

    bool start(int milliseconds)
    {
        return start_rewind(milliseconds);
    }

    void stop()
    {
        std::lock_guard lock(s_ringMutex);
        s_queued = false;
        if (s_rewindActive)
            s_rewindMs = 0;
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

    void queue()
    {
        const std::string map = current_map();
        std::lock_guard lock(s_ringMutex);
        if (s_count == 0)
            return;
        s_queued = true;
        s_queuedKillTime = s_lastServerTime;
        s_queuedMap = map;
        diag_log("rewind: killcam queued at serverTime %d on '%s'\n", s_queuedKillTime, s_queuedMap.c_str());
    }

    bool pending()
    {
        const std::string map = current_map();
        std::lock_guard lock(s_ringMutex);
        return (s_queued && map == s_queuedMap) || carried_waiting(map);
    }

    int resume(int milliseconds, int afterKillMs)
    {
        const std::string map = current_map();
        std::lock_guard lock(s_ringMutex);
        if (milliseconds <= 0 || s_rewindActive)
            return -1;
        // Still in the kill's timeline: take the footage out of the ring so the record window
        // can't trim it while it plays.
        carry_queued_killcam(false);
        if (!carried_waiting(map))
            return -1;

        const int sourceEnd = std::min(s_carriedKillTime + std::max(afterKillMs, 0), s_carried.back().serverTime);
        const int sourceStart = std::max(sourceEnd - std::min(milliseconds, max_rewind_ms), s_carried.front().serverTime);
        if (sourceEnd <= sourceStart)
        {
            diag_log("rewind: the queued killcam has no footage around the kill\n");
            clear_carried();
            return -1;
        }

        begin_playback(sourceEnd, sourceEnd - sourceStart, true);
        return std::max(s_carriedKillTime - sourceStart, 0);
    }

    void set_entity(int clientNum, int entityNumber)
    {
        if (clientNum < 0 || clientNum >= max_clients)
            return;
        std::lock_guard lock(s_ringMutex);
        s_killcamEntity[clientNum] = entityNumber;
    }

    int entity(int clientNum)
    {
        std::lock_guard lock(s_ringMutex);
        return clientNum >= 0 && clientNum < max_clients ? s_killcamEntity[clientNum] : no_entity;
    }

    void set_look_at(int clientNum, int entityNumber)
    {
        if (clientNum < 0 || clientNum >= max_clients)
            return;
        std::lock_guard lock(s_ringMutex);
        s_killcamLookAt[clientNum] = entityNumber;
    }

    int look_at(int clientNum)
    {
        std::lock_guard lock(s_ringMutex);
        return clientNum >= 0 && clientNum < max_clients ? s_killcamLookAt[clientNum] : no_entity;
    }

    class component final : public component_interface
    {
    public:
        void post_startup() override
        {
            const bool ok = s_getSnapshotDetour.attach(reinterpret_cast<void*>(cl_get_snapshot_addr), reinterpret_cast<void*>(&cl_get_snapshot_hook));
            diag_log(__FUNCTION__ " CL_GetSnapshot hook (0x5D7A30) attach returned %s\n", ok ? "true" : "false");
            const bool predictOk = s_predictPlayerStateDetour.attach(reinterpret_cast<void*>(cg_predict_player_state_addr), reinterpret_cast<void*>(&cg_predict_player_state_stub));
            s_predictPlayerStateOriginal = s_predictPlayerStateDetour.original();
            diag_log(__FUNCTION__ " CG_PredictPlayerState hook (0x890610) attach returned %s\n", predictOk ? "true" : "false");

            scheduler::once([]()
            {
                const auto find = reinterpret_cast<cmd_find_command_fn>(cmd_find_command_addr);
                const auto add = reinterpret_cast<cmd_add_command_fn>(cmd_add_command_addr);
                if (!find("rewind_info"))
                    add("rewind_info", reinterpret_cast<void*>(&rewind_info_command), s_infoCommandNode);
                if (!find("rewind"))
                    add("rewind", reinterpret_cast<void*>(&rewind_command), s_rewindCommandNode);
                set_dvar(killcam_overlay_dvar, "0");
                if (!find("rewind_dump"))
                    add("rewind_dump", reinterpret_cast<void*>(&rewind_dump_command), s_dumpCommandNode);
                diag_log("killcam: console commands registered (rewind %s)\n", find("rewind") ? "found" : "MISSING");
            }, scheduler::pipeline::main);
        }

        void pre_shutdown() override
        {
            s_predictPlayerStateDetour.detach();
            s_getSnapshotDetour.detach();
        }
    };
}

REGISTER_COMPONENT(killcam::component)
