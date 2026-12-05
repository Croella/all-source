#include "pch.h"
#include "gamescript.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <unordered_map>

// setDvarTenthsTimer(<dvar>, <seconds>): hudelem setTenthsTimer, but counting a dvar down so
// menus can show it (dvarString). Runs on cgame time, so it follows timescale like the hudelem.
namespace dvar_timers
{
    constexpr std::uintptr_t cg_array_ptr_addr = 0x2FF5354;
    constexpr std::size_t cg_time_offset = 0x8A348;
    constexpr std::uintptr_t dvar_set_command_addr = 0x40C0D0;
    // HudElem tenths timers (sub_7790D0) show endTime - time + 99.
    constexpr int tenths_timer_bias_ms = 99;

    using dvar_set_command_fn = void(__cdecl*)(const char* name, const char* value);

    struct timer
    {
        int durationMs = 0;
        bool started = false;
        int startTime = 0;
        int endTime = 0;
        std::string shown;
    };

    // Main thread: scripts and the scheduler's main pipeline both run there.
    static std::unordered_map<std::string, timer> s_timers;

    static bool cg_time(int& time)
    {
        const std::uint8_t* const cg = *reinterpret_cast<const std::uint8_t* const*>(cg_array_ptr_addr);
        if (!cg)
            return false;
        std::memcpy(&time, cg + cg_time_offset, sizeof(time));
        return true;
    }

    // The hudelem tenths timer text (sub_7791B0).
    static std::string format_tenths(int ms)
    {
        const int tenths = std::max(ms, 0) / 100;
        const int hours = tenths / 36000;
        char text[32]{};
        if (hours)
            std::snprintf(text, sizeof(text), "%i:%02i:%02i.%i", hours, tenths / 600 % 60, tenths / 10 % 60, tenths % 10);
        else
            std::snprintf(text, sizeof(text), "%i:%02i.%i", tenths / 600, tenths / 10 % 60, tenths % 10);
        return text;
    }

    static void show(const std::string& dvar, timer& entry, int ms)
    {
        std::string text = format_tenths(ms);
        if (text == entry.shown)
            return;
        entry.shown = std::move(text);
        reinterpret_cast<dvar_set_command_fn>(dvar_set_command_addr)(dvar.c_str(), entry.shown.c_str());
    }

    static void tick()
    {
        int now = 0;
        if (s_timers.empty() || !cg_time(now))
            return;
        for (auto it = s_timers.begin(); it != s_timers.end();)
        {
            timer& entry = it->second;
            if (!entry.started)
            {
                entry.started = true;
                entry.startTime = now;
                entry.endTime = now + entry.durationMs;
            }
            // cgame time restarts on a map change or restart.
            if (now < entry.startTime)
            {
                it = s_timers.erase(it);
                continue;
            }
            const int remaining = entry.endTime - now + tenths_timer_bias_ms;
            show(it->first, entry, remaining);
            if (remaining <= 0)
                it = s_timers.erase(it);
            else
                ++it;
        }
    }

    // setDvarTenthsTimer(<dvar>, <seconds>); 0 seconds stops it at 0:00.0.
    static void __cdecl set_dvar_tenths_timer_builtin()
    {
        if (gamescript::num_params() < 2)
        {
            gamescript::error("setDvarTenthsTimer(<dvar>, <seconds>)");
            return;
        }
        const std::string dvar = gamescript::get_string(0);
        const float seconds = gamescript::get_float(1);
        timer& entry = s_timers[dvar];
        entry = {};
        entry.durationMs = seconds > 0.0f ? static_cast<int>(seconds * 1000.0f) : 0;
        show(dvar, entry, entry.durationMs + tenths_timer_bias_ms);
        if (entry.durationMs == 0)
            s_timers.erase(dvar);
    }

    class component final : public component_interface
    {
    public:
        void pre_startup() override
        {
            gamescript::add_function("setdvartenthstimer", &set_dvar_tenths_timer_builtin);
        }

        void post_startup() override
        {
            scheduler::loop(tick, scheduler::pipeline::main);
        }
    };
}

REGISTER_COMPONENT(dvar_timers::component)
