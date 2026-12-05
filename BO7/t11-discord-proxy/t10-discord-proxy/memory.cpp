#include "pch.h"
#include "memory.h"

#define PSAPI_VERSION 2
#include <psapi.h>

#include <cstdint>

namespace
{
    constexpr uintptr_t page = 0x1000;
    constexpr int chunk = 64;

    bool slow_readable(const void* p, size_t n)
    {
        MEMORY_BASIC_INFORMATION m{};
        if (!p || !VirtualQuery(p, &m, sizeof(m)) || m.State != MEM_COMMIT || (m.Protect & (PAGE_NOACCESS | PAGE_GUARD)))
            return false;
        return static_cast<const unsigned char*>(p) + n <=
               static_cast<const unsigned char*>(m.BaseAddress) + m.RegionSize;
    }
}

bool memory::readable(const void* p, size_t n)
{
    if (!p)
        return false;
    const uintptr_t start = reinterpret_cast<uintptr_t>(p), end = start + (n ? n : 1);
    if (end < start)
        return false;
    PSAPI_WORKING_SET_EX_INFORMATION info[chunk];
    for (uintptr_t a = start & ~(page - 1); a < end;)
    {
        int k = 0;
        for (; k < chunk && a + static_cast<uintptr_t>(k) * page < end; k++)
            info[k].VirtualAddress = reinterpret_cast<void*>(a + static_cast<uintptr_t>(k) * page);
        if (!QueryWorkingSetEx(GetCurrentProcess(), info, k * sizeof(info[0])))
        {
            const uintptr_t from = a > start ? a : start;
            return slow_readable(reinterpret_cast<const void*>(from), end - from);
        }
        for (int i = 0; i < k; i++)
        {
            const uintptr_t pg = a + static_cast<uintptr_t>(i) * page, from = pg > start ? pg : start;
            if (!info[i].VirtualAttributes.Valid)
                return slow_readable(reinterpret_cast<const void*>(from), end - from);
            if (info[i].VirtualAttributes.Win32Protection & (PAGE_NOACCESS | PAGE_GUARD))
                return false;
        }
        a += static_cast<uintptr_t>(k) * page;
    }
    return true;
}
