#include "pch.h"
#include "lobby.h"
#include "game.h"
#include "memory.h"

#include <cstdio>
#include <cstring>

namespace
{
    constexpr uintptr_t rva_set_member_name = 0x33a5610; // (session, member index, name)
    constexpr uint8_t expect_set_member_name[] = {0x48, 0x89, 0x5C, 0x24, 0x20}; // mov [rsp+20h],rbx
    constexpr uintptr_t rva_local_xuid = 0x96fa3c0;      // (out, ctrl) -> out

    // XUID -> user handle 0x9d0a9d0(registry, out, xuid). The local XUID's entry is a separate, non-local handle
    // (measured 131073, while the local user is 65536), so every member lookup treated the local player as a remote
    // one with no profile. The local XUID is answered with the local user's handle 0x9aeda00(out, ctrl 0).
    constexpr uintptr_t rva_xuid_to_user = 0x9d0a9d0;
    constexpr uint8_t expect_xuid_to_user[] = {0x4C, 0x89, 0x44, 0x24, 0x18}; // mov [rsp+18h],r8
    constexpr uintptr_t rva_local_handle = 0x9aeda00;    // (out, ctrl) -> out
    constexpr uintptr_t rva_handle_valid = 0x9d04500;    // (handle*) -> bool

    // The local player's user data object has no name offline: SetMemberName writes the name into the object of the
    // member's handle before 0x33af6c0 assigns that handle, and online the profile download fills it. Once the local
    // member has a handle and its object's name is empty, SetMemberName runs again for it, from the lobby UI frame
    // 0x9597b90 (game thread, outside any registry call).
    constexpr uintptr_t rva_party_ui_frame = 0x9597b90;
    constexpr uint8_t expect_party_ui_frame[] = {0x40, 0x55, 0x48, 0x8D, 0xAC, 0x24, 0x50, 0xED, 0xFF, 0xFF};
    constexpr uintptr_t rva_user_registry = 0x9d0a730;   // () -> registry
    constexpr uintptr_t rva_user_object = 0x9d09e60;     // (registry, handle, 4) -> user data object or 0 (lookup only)

    constexpr uintptr_t sessions[] = {0xe4ae308, 0xe4f6ff8}; // party, game lobby
    constexpr size_t member_size = 0x160;
    constexpr int max_slots = 256; // session+0x44dc is the slot count: party 200, game lobby 32

    using set_member_name_t = void (*)(void*, int, const char*);
    using xuid_to_user_t = uint32_t* (*)(void*, uint32_t*, uint64_t);
    using party_ui_frame_t = void (*)(void*, void*, void*, void*);

    set_member_name_t g_set_member_name = nullptr;
    xuid_to_user_t g_xuid_to_user = nullptr;
    party_ui_frame_t g_party_ui_frame = nullptr;
    volatile uint64_t g_xuid = 0; // read on the game thread in the hooks, used by the watcher

    uint64_t local_xuid()
    {
        uint64_t x = 0;
        reinterpret_cast<void* (*)(uint64_t*, int)>(game::base + rva_local_xuid)(&x, 0);
        return x;
    }

    void* user_registry()
    {
        return reinterpret_cast<void* (*)()>(game::base + rva_user_registry)();
    }

    unsigned char* user_object(void* registry, uint32_t handle)
    {
        return registry ? reinterpret_cast<unsigned char* (*)(void*, uint32_t, char)>(game::base + rva_user_object)(
                              registry, handle, 4)
                        : nullptr;
    }

    // The members of session k, or null.
    unsigned char* members(int k, int& count)
    {
        unsigned char* s = game::base + sessions[k];
        count = *reinterpret_cast<int*>(s + 0x44dc);
        unsigned char* m = *reinterpret_cast<unsigned char**>(s + 0x20e8);
        if (count <= 0 || count > max_slots || !m || !memory::readable(m, static_cast<size_t>(count) * member_size))
            return nullptr;
        return m;
    }

    void fix_member(unsigned char* m, uint64_t xuid)
    {
        if (!xuid || !memory::readable(m, member_size))
            return;
        if (*reinterpret_cast<uint64_t*>(m + 0x110) == 0 && *reinterpret_cast<uint64_t*>(m + 0x118) == xuid)
        {
            *reinterpret_cast<uint64_t*>(m + 0x110) = xuid;
            static int n;
            if (n < 8)
            {
                n++;
                logger::write("lobby: local member %p xuid set to %llx", m, static_cast<unsigned long long>(xuid));
            }
        }
    }

    void hooked_set_member_name(void* session, int index, const char* name)
    {
        g_set_member_name(session, index, name);
        unsigned char* m = *reinterpret_cast<unsigned char**>(static_cast<unsigned char*>(session) + 0x20e8);
        g_xuid = local_xuid();
        if (m)
            fix_member(m + static_cast<size_t>(index) * member_size, g_xuid);
    }

    // The members' state for the log, from the game thread, when it changes (at most 12 times, 2 s apart): per session
    // the active bytes and every used slot (state, name, number, user handle, XUIDs, flags, user object name).
    void snapshot()
    {
        static DWORD last_tick;
        static int shots;
        static uint32_t last_sig;
        const DWORD now = GetTickCount();
        if (shots >= 12 || now - last_tick < 2000)
            return;
        last_tick = now;
        char buf[4096];
        int len = 0;
        void* registry = user_registry();
        for (int k = 0; k < 2; k++)
        {
            const unsigned char* s = game::base + sessions[k];
            int count = 0;
            unsigned char* m = members(k, count);
            len += snprintf(buf + len, sizeof(buf) - len, "%s%s active %d%d%d slots %d:", len ? " || " : "",
                            k ? "lobby" : "party", s[0x44f0], s[0x44f1], s[0x44f2], count);
            for (int i = 0; m && i < count && len < static_cast<int>(sizeof(buf)) - 300; i++)
            {
                unsigned char* e = m + static_cast<size_t>(i) * member_size;
                if (!e[0x14a] && !e[0x68])
                    continue;
                const uint32_t handle = *reinterpret_cast<uint32_t*>(e + 0x10);
                unsigned char* obj = user_object(registry, handle);
                len += snprintf(buf + len, sizeof(buf) - len,
                                " [%d st%d '%.36s'#%d h%u x110 %llx x118 %llx f27 %02x obj '%.40s']", i, e[0x14a],
                                reinterpret_cast<char*>(e) + 0x68, *reinterpret_cast<int*>(e + 0x8c), handle,
                                static_cast<unsigned long long>(*reinterpret_cast<uint64_t*>(e + 0x110)),
                                static_cast<unsigned long long>(*reinterpret_cast<uint64_t*>(e + 0x118)), e[0x27],
                                obj && memory::readable(obj + 0x10, 0x40) ? reinterpret_cast<char*>(obj) + 0x10 : "");
            }
        }
        uint32_t sig = 2166136261u;
        for (int i = 0; i < len; i++)
            sig = (sig ^ static_cast<unsigned char>(buf[i])) * 16777619u;
        if (sig == last_sig)
            return;
        last_sig = sig;
        shots++;
        logger::write("lobby state: %s", buf);
    }

    uint32_t* hooked_xuid_to_user(void* registry, uint32_t* out, uint64_t xuid)
    {
        uint32_t* r = g_xuid_to_user(registry, out, xuid);
        snapshot();
        if (xuid && out)
        {
            uint64_t lx = g_xuid;
            if (!lx)
                g_xuid = lx = local_xuid();
            if (xuid == lx)
            {
                uint32_t h = 0;
                reinterpret_cast<void* (*)(uint32_t*, int)>(game::base + rva_local_handle)(&h, 0);
                if (reinterpret_cast<char (*)(uint32_t*)>(game::base + rva_handle_valid)(&h) && *out != h)
                {
                    static int n;
                    if (n < 4)
                    {
                        n++;
                        logger::write("lobby: xuid %llx -> local user %u (was %u)",
                                      static_cast<unsigned long long>(xuid), h, *out);
                    }
                    *out = h;
                }
            }
        }
        return r;
    }

    void fill_local_user_name()
    {
        static int tries;
        static DWORD last;
        const DWORD now = GetTickCount();
        if (tries >= 8 || !g_set_member_name || now - last < 500) // the UI frame runs every frame; twice a second is enough
            return;
        last = now;
        void* registry = user_registry();
        for (int k = 0; k < 2; k++)
        {
            int count = 0;
            unsigned char* m = members(k, count);
            for (int i = 0; m && i < count; i++)
            {
                unsigned char* e = m + static_cast<size_t>(i) * member_size;
                if (!e[0x14a] || !(e[0x27] & 8) || !e[0x68]) // in use, isMyPlayer, named
                    continue;
                const uint32_t handle = *reinterpret_cast<uint32_t*>(e + 0x10);
                if (!handle)
                    continue;
                unsigned char* obj = user_object(registry, handle);
                if (obj && obj[0x10])
                    continue;
                char name[0x24];
                memcpy(name, e + 0x68, sizeof(name));
                name[sizeof(name) - 1] = '\0';
                g_set_member_name(game::base + sessions[k], i, name);
                tries++;
                obj = user_object(registry, handle);
                logger::write("lobby: %s member %d user %u data name set to '%s'", k ? "lobby" : "party", i, handle,
                              obj ? reinterpret_cast<char*>(obj) + 0x10 : "(no object)");
            }
        }
    }

    void hooked_party_ui_frame(void* a, void* b, void* c, void* d)
    {
        fill_local_user_name();
        g_party_ui_frame(a, b, c, d);
    }

    DWORD WINAPI watcher(LPVOID)
    {
        for (;;)
        {
            Sleep(250);
            if (const uint64_t xuid = g_xuid)
                for (int k = 0; k < 2; k++)
                {
                    int count = 0;
                    if (unsigned char* m = members(k, count))
                        for (int i = 0; i < count; i++)
                            fix_member(m + static_cast<size_t>(i) * member_size, xuid);
                }
        }
    }
}

void lobby::install()
{
    if (game::hook(rva_set_member_name, expect_set_member_name, g_set_member_name, &hooked_set_member_name))
        if (HANDLE thread = CreateThread(nullptr, 0, watcher, nullptr, 0, nullptr))
            CloseHandle(thread);
    game::hook(rva_xuid_to_user, expect_xuid_to_user, g_xuid_to_user, &hooked_xuid_to_user);
    game::hook(rva_party_ui_frame, expect_party_ui_frame, g_party_ui_frame, &hooked_party_ui_frame);
    logger::write("lobby: hooks set_member_name=%p xuid_to_user=%p party_ui_frame=%p", g_set_member_name,
                  g_xuid_to_user, g_party_ui_frame);
}
