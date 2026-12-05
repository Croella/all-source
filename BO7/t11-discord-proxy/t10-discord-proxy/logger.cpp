#include "pch.h"
#include "logger.h"
#include "game_console.h"

#include <cstdarg>
#include <cstdio>
#include <share.h>

namespace
{
    FILE* g_file = nullptr;
    SRWLOCK g_lock = SRWLOCK_INIT;
    INIT_ONCE g_once = INIT_ONCE_STATIC_INIT;

    BOOL CALLBACK open_log(PINIT_ONCE, PVOID, PVOID*)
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

        if (wcscat_s(path, logger::path) == 0)
            g_file = _wfsopen(path, L"a", _SH_DENYNO);
        if (g_file)
            fprintf(g_file, "---- pid %lu\n", GetCurrentProcessId());
        return TRUE;
    }
}

void logger::write(const char* fmt, ...)
{
    char line[4096];
    va_list args;
    va_start(args, fmt);
    vsnprintf(line, sizeof(line), fmt, args);
    va_end(args);

    // The in-game console's output window shows the log.
    game_console::print(line);

    InitOnceExecuteOnce(&g_once, open_log, nullptr, nullptr);
    if (!g_file)
        return;

    AcquireSRWLockExclusive(&g_lock);
    fputs(line, g_file);
    fputc('\n', g_file);
    fflush(g_file);
    ReleaseSRWLockExclusive(&g_lock);
}
