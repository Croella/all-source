#include "pch.h"
#include "dvar_limits.h"
#include "dvar_names.h"
#include "game.h"

#include <cstdint>
#include <cstring>

namespace
{
    // dvar, from the template Dvar_Create (0xa910da0) fills (static): name hash +0, flags +0x10, type +0x15, domain
    // +0x18 (float: min +0x18, max +0x1c), current +0x28, latched +0x38, reset +0x48.
    constexpr size_t dvar_hash = 0x00, dvar_min = 0x18, dvar_max = 0x1c;

    struct limit
    {
        const char* name;
        uintptr_t rva_dvar; // global the registration stores the dvar* in
        float expect_min, expect_max;
        float max;
    };

    // cl_yawspeed: Dvar_RegisterFloat (0xa910c70) at 0x2daffe7, default 140 min 0 max 280 (the 280.0 constant at
    // 0xb48dc24 is shared by 19 other uses, so the dvar is patched instead), stored in 0xe118488.
    constexpr limit limits[] = {
        {"cl_yawspeed", 0xe118488, 0.0f, 280.0f, 2000.0f},
    };

    // The game's data can be unreadable for a while as it starts (a read faults; seen with Saturn's DLL loaded), so
    // every read and write of it goes through SEH.
    bool read_dvar_ptr(const void* global, char*& dvar)
    {
        __try
        {
            dvar = *static_cast<char* const*>(global);
            return true;
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            return false;
        }
    }

    bool read_limits(const char* dvar, uint64_t& hash, float& min, float& max)
    {
        __try
        {
            memcpy(&hash, dvar + dvar_hash, sizeof(hash));
            memcpy(&min, dvar + dvar_min, sizeof(min));
            memcpy(&max, dvar + dvar_max, sizeof(max));
            return true;
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            return false;
        }
    }

    bool write_max(char* dvar, float max)
    {
        __try
        {
            memcpy(dvar + dvar_max, &max, sizeof(max));
            return true;
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            return false;
        }
    }

    DWORD WINAPI patch_thread(LPVOID)
    {
        bool done[sizeof(limits) / sizeof(limits[0])] = {};
        size_t left = sizeof(limits) / sizeof(limits[0]);
        for (int t = 0; t < 6000 && left; t++) // 20 minutes
        {
            for (size_t i = 0; i < sizeof(limits) / sizeof(limits[0]); i++)
            {
                const limit& l = limits[i];
                char* dvar = nullptr;
                uint64_t hash = 0;
                float min = 0, max = 0;
                if (done[i] || !read_dvar_ptr(game::base + l.rva_dvar, dvar) || !dvar || !read_limits(dvar, hash, min, max))
                    continue;
                done[i] = true;
                left--;

                if (hash != dvar_names::hash(l.name) || min != l.expect_min || max != l.expect_max)
                {
                    logger::write("dvar_limits: %s at %p doesn't look as expected (hash %llx, min %g, max %g), skipped",
                                  l.name, dvar, static_cast<unsigned long long>(hash), min, max);
                    continue;
                }
                if (write_max(dvar, l.max))
                    logger::write("dvar_limits: %s max %g -> %g", l.name, max, l.max);
                else
                    logger::write("dvar_limits: %s at %p can't be written", l.name, dvar);
            }
            Sleep(200);
        }
        return 0;
    }
}

void dvar_limits::start()
{
    if (HANDLE thread = CreateThread(nullptr, 0, patch_thread, nullptr, 0, nullptr))
        CloseHandle(thread);
}
