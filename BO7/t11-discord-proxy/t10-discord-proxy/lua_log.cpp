#include "pch.h"
#include "lua_log.h"
#include "dvar_names.h"
#include "game.h"

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace
{
    // Dvar_RegisterString(hash, default, flags, description) -> dvar*
    constexpr uintptr_t rva_register_string = 0xa911160;
    constexpr uint8_t expect_register_string[] = {0x48, 0x83, 0xEC, 0x58, 0x48, 0x89, 0x54, 0x24, 0x30};
    // String memory allocator: registering a dvar interns its name through 0xa559ab0 -> 0x964d9c0, which reads
    // [[0xdc6ad80]+0x2c]; registering before the game sets it up reads address 0x2c (boot crash 92E1E5FB).
    constexpr uintptr_t rva_sl_alloc = 0xdc6ad80;

    constexpr char dvar_name[] = "redux_lua_log";
    // Unique, so the dvar's current-string pointer can be found by its value.
    constexpr char default_value[] = "redux_lua_log_none";

    using register_string_t = void* (*)(uint64_t, const char*, uint32_t, const char*);

    void* g_dvar = nullptr;
    int g_offset = -1;

    constexpr char theme_dvar_name[] = "redux_theme_color";
    constexpr char theme_default[] = "f968ff";
    char g_theme[8] = {}; // the value registered and last saved (the dvar keeps pointing at what it was given)
    void* g_theme_dvar = nullptr;
    int g_theme_offsets[4] = {};
    int g_theme_offset_count = 0;

    bool readable(const void* p)
    {
        MEMORY_BASIC_INFORMATION mbi{};
        return p && VirtualQuery(p, &mbi, sizeof(mbi)) && mbi.State == MEM_COMMIT &&
               !(mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD));
    }

    int find_string_offset(void* dvar, const char* want)
    {
        for (int o = 0; o < 0x100; o += 8)
        {
            const char* p = *reinterpret_cast<const char**>(static_cast<char*>(dvar) + o);
            if (readable(p) && strcmp(p, want) == 0)
                return o;
        }
        return -1;
    }

    bool is_color(const char* s)
    {
        for (int i = 0; i < 6; i++)
            if (!isxdigit(static_cast<unsigned char>(s[i])))
                return false;
        return s[6] == '\0';
    }

    std::string theme_path()
    {
        return std::string(game::dir) + "\\redux\\theme.txt";
    }

    // The saved theme color, or the default.
    void load_theme()
    {
        strcpy_s(g_theme, theme_default);
        FILE* f = nullptr;
        if (fopen_s(&f, theme_path().c_str(), "r") || !f)
            return;
        char line[32] = {};
        if (fgets(line, sizeof(line), f))
        {
            line[strcspn(line, "\r\n \t")] = '\0';
            if (is_color(line))
                strcpy_s(g_theme, line);
        }
        fclose(f);
    }

    // The dvar's value pointers are among the string pointers that held the registered value; the current one is the
    // one that changes when the Lua side sets it.
    DWORD WINAPI theme_thread(LPVOID)
    {
        for (;;)
        {
            Sleep(1000);
            for (int i = 0; i < g_theme_offset_count; i++)
            {
                const char* p = *reinterpret_cast<const char**>(static_cast<char*>(g_theme_dvar) + g_theme_offsets[i]);
                if (!readable(p) || !is_color(p) || !_stricmp(p, g_theme))
                    continue;
                strcpy_s(g_theme, p);
                FILE* f = nullptr;
                if (!fopen_s(&f, theme_path().c_str(), "w") && f)
                {
                    fprintf(f, "%s\n", g_theme);
                    fclose(f);
                    logger::write("lua_log: theme color %s saved", g_theme);
                }
                else
                    logger::write("lua_log: theme color %s not saved (%s)", g_theme, theme_path().c_str());
                break;
            }
        }
    }

    void start_theme(register_string_t reg)
    {
        load_theme();
        static char value[8];
        strcpy_s(value, g_theme);
        g_theme_dvar = reg(dvar_names::hash(theme_dvar_name), value, 0, "redux LUI theme color");
        for (int o = 0; g_theme_dvar && o < 0x100 && g_theme_offset_count < 4; o += 8)
        {
            const char* p = *reinterpret_cast<const char**>(static_cast<char*>(g_theme_dvar) + o);
            if (readable(p) && strcmp(p, value) == 0)
                g_theme_offsets[g_theme_offset_count++] = o;
        }
        if (!g_theme_offset_count)
        {
            logger::write("lua_log: %s not usable (dvar %p)", theme_dvar_name, g_theme_dvar);
            return;
        }
        if (HANDLE thread = CreateThread(nullptr, 0, theme_thread, nullptr, 0, nullptr))
            CloseHandle(thread);
        logger::write("lua_log: %s = %s", theme_dvar_name, g_theme);
    }

    DWORD WINAPI copy_thread(LPVOID)
    {
        static char current[8192];
        long last = 0;
        for (;;)
        {
            Sleep(100);
            const char* p = *reinterpret_cast<const char**>(static_cast<char*>(g_dvar) + g_offset);
            if (!readable(p))
                continue;
            strncpy_s(current, p, _TRUNCATE);

            char* lines[64];
            int n = 0;
            char* next = nullptr;
            for (char* s = strtok_s(current, "\n", &next); s && n < 64; s = strtok_s(nullptr, "\n", &next))
                lines[n++] = s;

            long newest = 0;
            for (int i = 0; i < n; i++)
            {
                const long seq = strtol(lines[i], nullptr, 10);
                if (seq > newest)
                    newest = seq;
            }
            if (newest && newest < last)
                last = 0; // the LUI was reloaded and restarted its count

            long top = last;
            for (int i = n - 1; i >= 0; i--) // oldest first
            {
                const char* tab = strchr(lines[i], '\t');
                const long seq = strtol(lines[i], nullptr, 10);
                if (!tab || seq <= last)
                    continue;
                logger::write("lua: %s", tab + 1);
                if (seq > top)
                    top = seq;
            }
            last = top;
        }
    }
}

void lua_log::start()
{
    auto* const reg = reinterpret_cast<register_string_t>(game::base + rva_register_string);
    if (memcmp(reinterpret_cast<const void*>(reg), expect_register_string, sizeof(expect_register_string)) != 0)
    {
        logger::write("lua_log: Dvar_RegisterString bytes mismatch, no %s", dvar_name);
        return;
    }
    for (int t = 0; !*reinterpret_cast<void* volatile*>(game::base + rva_sl_alloc); t++)
    {
        if (t == 600)
        {
            logger::write("lua_log: string memory never set up, no %s", dvar_name);
            return;
        }
        Sleep(500);
    }

    g_dvar = reg(dvar_names::hash(dvar_name), default_value, 0, "redux LUI log");
    g_offset = g_dvar ? find_string_offset(g_dvar, default_value) : -1;
    if (g_offset < 0)
    {
        logger::write("lua_log: %s not usable (dvar %p)", dvar_name, g_dvar);
        return;
    }
    if (HANDLE thread = CreateThread(nullptr, 0, copy_thread, nullptr, 0, nullptr))
        CloseHandle(thread);
    logger::write("lua_log: copying %s", dvar_name);

    start_theme(reg);
}
