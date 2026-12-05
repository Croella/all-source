#pragma once

namespace logger
{
    // Log file, relative to the game's exe directory.
    inline constexpr wchar_t path[] = L"redux\\proxy.log";

    // printf-style; appends one line. Safe to call from any thread.
    void write(const char* fmt, ...);
}
