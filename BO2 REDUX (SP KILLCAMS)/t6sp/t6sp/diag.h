#pragma once
#include <windows.h>
#include <cstdio>
#include <cstdarg>
#include <share.h>

#define PRINTITALL 1

// DIAGNOSTIC (2026-07-07): temporary crash-bisection logging. The console
// approach (AllocConsole + printf) doesn't work for a crash-on-injection
// report -- the console window disappears the instant the process dies,
// before it can be read. This writes the same messages to a plain text
// file in %TEMP% instead, flushed after every line, so the last lines
// written survive the crash and can be read afterward. Remove this whole
// file (and revert call sites back to plain printf, or just leave them --
// diag_log also still prints to stdout/the console for convenience when
// it doesn't crash) once the underlying bug is root-caused; not meant to
// be permanent.
inline void diag_log(const char* fmt, ...)
{
#ifdef PRINTITALL
    va_list args;

    va_start(args, fmt);
    vprintf(fmt, args);
    va_end(args);

    static FILE* s_logFile = []() -> FILE*
    {
        // Absolute path: a bare relative name resolves against the game
        // process's CWD (the BO2 install dir when launched via Steam), not
        // %TEMP% -- which cost a real debugging session hunting for the log.
        char path[MAX_PATH]{};
        const DWORD n = GetTempPathA(MAX_PATH, path);
        if (n == 0 || n >= MAX_PATH - 16)
            return nullptr;
        strcat_s(path, "t6sp_diag.log");
        return _fsopen(path, "w", _SH_DENYNO);
    }();

    if (s_logFile)
    {
        va_start(args, fmt);
        vfprintf(s_logFile, fmt, args);
        va_end(args);
        fflush(s_logFile);
    }
#endif
}
