#include "pch.h"
#include "proxy.h"
#include "logger.h"

// Export names by index and the SDK's data exports; see gen_partner_exports.ps1.
#include "partner_exports.inc"

namespace
{
    HMODULE g_real = nullptr;
    INIT_ONCE g_once = INIT_ONCE_STATIC_INIT;

    BOOL CALLBACK load_real(PINIT_ONCE, PVOID, PVOID*)
    {
        // Resolve relative to the game's exe, not this DLL.
        wchar_t path[MAX_PATH];
        const DWORD len = GetModuleFileNameW(nullptr, path, MAX_PATH);
        if (len == 0 || len >= MAX_PATH)
            return TRUE;

        wchar_t* slash = wcsrchr(path, L'\\');
        if (!slash)
            return TRUE;
        slash[1] = L'\0';

        // Full-path load, so the loader doesn't hand back this proxy (same base name).
        if (wcscat_s(path, proxy::real_dll_path) == 0)
            g_real = LoadLibraryExW(path, nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
        if (!g_real)
            logger::write("proxy: loading %ls failed (%lu)", path, GetLastError());
        return TRUE;
    }
}

namespace proxy
{
    bool load()
    {
        InitOnceExecuteOnce(&g_once, load_real, nullptr, nullptr);
        return g_real != nullptr;
    }

    HMODULE real_module()
    {
        return g_real;
    }

    void shutdown()
    {
        if (g_real)
        {
            FreeLibrary(g_real);
            g_real = nullptr;
        }
    }
}

// The export stubs (partner_exports.asm) jump through this table, one entry per export index.
extern "C" void* partner_targets[];

// Stands in for an export the real SDK can't provide: returns 0 / false / nullptr.
extern "C" uintptr_t partner_missing()
{
    return 0;
}

// Called by an export's stub on its first call: finds the real function, stores it in the stub's table
// entry and returns it.
extern "C" void* proxy_resolve(uint32_t index)
{
    const char* name = partner_exports::names[index];
    void* fn = proxy::load() ? reinterpret_cast<void*>(GetProcAddress(g_real, name)) : nullptr;
    if (!fn)
    {
        logger::write("proxy: %s unavailable, returning 0", name);
        fn = reinterpret_cast<void*>(&partner_missing);
    }
    partner_targets[index] = fn;
    return fn;
}
