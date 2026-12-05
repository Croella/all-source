#include "pch.h"
#include "game_print.h"
#include "game.h"
#include "patch.h"

#include <cstdarg>
#include <cstdio>
#include <cstring>

namespace
{
    // DLog log(fmt, ...): home the four argument registers, then forward to the interface's print slot.
    constexpr uintptr_t rva_dlog_log2 = 0xaef97f0;
    constexpr uintptr_t rva_dlog_log0 = 0xaef98c0;
    constexpr uint8_t expect_dlog_log[] = {0x48, 0x89, 0x4C, 0x24, 0x08, 0x48, 0x89, 0x54, 0x24, 0x10, 0x4C, 0x89, 0x44,
                                           0x24, 0x18, 0x4C, 0x89, 0x4C, 0x24, 0x20, 0x48, 0x83, 0xEC, 0x28};

    // Store feed log: prints when level <= dword [[0x12f40fc8] + 0x28].
    constexpr uintptr_t rva_feed_log = 0x9da1150;     // (_, char level, fmt, ...)
    constexpr uintptr_t rva_feed_log_lv = 0x9da11d0;  // (char level, fmt, ...)
    constexpr uintptr_t rva_feed_verbosity = 0x12f40fc8;
    constexpr uint8_t expect_feed_log[] = {0x4C, 0x89, 0x44, 0x24, 0x18, 0x4C, 0x89, 0x4C, 0x24, 0x20, 0xB8, 0x48, 0x40,
                                           0x00, 0x00};
    constexpr uint8_t expect_feed_log_lv[] = {0x48, 0x89, 0x54, 0x24, 0x10, 0x4C, 0x89, 0x44, 0x24, 0x18, 0x4C, 0x89,
                                              0x4C, 0x24, 0x20, 0xB8, 0x48, 0x40, 0x00, 0x00};

    // Network transport log (_, fmt, ...).
    constexpr uintptr_t rva_net_log = 0xa21e980;
    constexpr uint8_t expect_net_log[] = {0x48, 0x89, 0x54, 0x24, 0x10, 0x4C, 0x89, 0x44, 0x24, 0x18, 0x4C, 0x89, 0x4C,
                                          0x24, 0x20, 0xB8, 0x48, 0x40, 0x00, 0x00};

    // The calls to the empty Lua print stubs, each `call rel32` right after the string argument is read.
    struct LuaCall
    {
        uintptr_t site, stub;
        const char* tag;
    };
    constexpr LuaCall lua_debug_print{0x8fc7bff, 0x8d700f0, "lua"};
    constexpr LuaCall lua_debug_print_log_only{0x8fc824f, 0x8d70120, "lua (log file only)"};

    // Logs text under a tag, one log line per line of it, skipping empty ones.
    void text(const char* tag, const char* s)
    {
        if (!s)
            return;
        while (*s)
        {
            const char* end = strchr(s, '\n');
            const size_t n = end ? static_cast<size_t>(end - s) : strlen(s);
            if (n && !(n == 1 && s[0] == '\r'))
                logger::write("%s: %.*s", tag, static_cast<int>(n), s);
            if (!end)
                break;
            s = end + 1;
        }
    }

    void emit(const char* tag, const char* fmt, va_list args)
    {
        if (!fmt)
            return;
        char buf[4096];
        vsnprintf(buf, sizeof(buf), fmt, args);
        text(tag, buf);
    }

    using dlog_log_t = void (*)(const char*, ...);
    dlog_log_t g_dlog_log2 = nullptr, g_dlog_log0 = nullptr;

    void dlog_log(const char* fmt, ...)
    {
        va_list args;
        va_start(args, fmt);
        emit("dlog", fmt, args);
        va_end(args);
    }

    bool feed_level_on(char level)
    {
        const unsigned char* dvar = *reinterpret_cast<unsigned char**>(game::base + rva_feed_verbosity);
        return dvar && level <= *reinterpret_cast<const int32_t*>(dvar + 0x28);
    }

    using feed_log_t = void (*)(void*, char, const char*, ...);
    using feed_log_lv_t = void (*)(char, const char*, ...);
    feed_log_t g_feed_log = nullptr;
    feed_log_lv_t g_feed_log_lv = nullptr;

    void feed_log(void*, char level, const char* fmt, ...)
    {
        if (!feed_level_on(level))
            return;
        va_list args;
        va_start(args, fmt);
        emit("feed", fmt, args);
        va_end(args);
    }

    void feed_log_lv(char level, const char* fmt, ...)
    {
        if (!feed_level_on(level))
            return;
        va_list args;
        va_start(args, fmt);
        emit("feed", fmt, args);
        va_end(args);
    }

    using net_log_t = void (*)(void*, const char*, ...);
    net_log_t g_net_log = nullptr;

    void net_log(void*, const char* fmt, ...)
    {
        va_list args;
        va_start(args, fmt);
        emit("net", fmt, args);
        va_end(args);
    }

    // The stubs return 0 in eax; the callers ignore it.
    int lua_print(const char* s)
    {
        text(lua_debug_print.tag, s);
        return 0;
    }

    int lua_print_log_only(const char* s)
    {
        text(lua_debug_print_log_only.tag, s);
        return 0;
    }
}

void game_print::install()
{
    int filled = 0;
    filled += game::hook(rva_dlog_log2, expect_dlog_log, g_dlog_log2, &dlog_log);
    filled += game::hook(rva_dlog_log0, expect_dlog_log, g_dlog_log0, &dlog_log);
    filled += game::hook(rva_feed_log, expect_feed_log, g_feed_log, &feed_log);
    filled += game::hook(rva_feed_log_lv, expect_feed_log_lv, g_feed_log_lv, &feed_log_lv);
    filled += game::hook(rva_net_log, expect_net_log, g_net_log, &net_log);
    filled += patch::call(lua_debug_print.site, lua_debug_print.stub, reinterpret_cast<void*>(&lua_print),
                          lua_debug_print.tag);
    filled += patch::call(lua_debug_print_log_only.site, lua_debug_print_log_only.stub,
                          reinterpret_cast<void*>(&lua_print_log_only), lua_debug_print_log_only.tag);
    logger::write("game_print: %d of 7 print stubs filled", filled);
}
