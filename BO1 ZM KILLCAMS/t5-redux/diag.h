#pragma once
#include <windows.h>
#include <cstdio>
#include <cstdarg>
#include <share.h>

inline void diag_log(const char* fmt, ...)
{
    va_list args;

    va_start(args, fmt);
    vprintf(fmt, args);
    va_end(args);

    static FILE* s_logFile = []() -> FILE*
    {
        char path[MAX_PATH]{};
        const DWORD n = GetTempPathA(MAX_PATH, path);
        if (n == 0 || n >= MAX_PATH - 20)
            return nullptr;
        strcat_s(path, "t5redux_diag.log");
        return _fsopen(path, "w", _SH_DENYNO);
    }();

    if (s_logFile)
    {
        va_start(args, fmt);
        vfprintf(s_logFile, fmt, args);
        va_end(args);
        fflush(s_logFile);
    }
}
