#pragma once

#include <cstdint>
#include <cstring>
#include "logger.h"

// Shared by the script code (gsc, builtins, hud_text, store), which targets BO7 build 29269900.
namespace game
{
    inline unsigned char* base = nullptr;
    inline char dir[MAX_PATH] = {}; // game exe directory, no trailing slash

    // Asset name hash (0x29ece90): FNV-1a 64 from 0x47f5817a5ef961ba, A-Z lowered, a run of '/' or '\' hashed as one
    // '/', 63 bits.
    inline uint64_t asset_hash(const char* s)
    {
        uint64_t h = 0x47F5817A5EF961BAULL;
        while (*s)
        {
            signed char c = *s++;
            if (c == '/' || c == '\\')
            {
                c = '/';
                while (*s == '/' || *s == '\\')
                    s++;
            }
            else if (c >= 'A' && c <= 'Z')
                c += 0x20;
            h = ((h ^ static_cast<uint64_t>(static_cast<int64_t>(c))) * 0x100000001B3ULL) & 0x7FFFFFFFFFFFFFFFULL;
        }
        return h;
    }

    // 0xa0a8c60 returns 1 while loading the frontend, 0 for a match (measured).
    inline bool in_frontend()
    {
        return reinterpret_cast<char (*)()>(base + 0xa0a8c60)() != 0;
    }

    // Detours transactions come from the install thread and the game's main thread (saturn), one at a time.
    inline SRWLOCK hook_lock = SRWLOCK_INIT;

    // Detours the function at rva if it starts with the expected bytes; original then calls the real one.
    template <typename T, size_t N>
    bool hook(uintptr_t rva, const uint8_t (&expect)[N], T& original, T detour)
    {
        unsigned char* target = base + rva;
        if (memcmp(target, expect, N) != 0)
        {
            logger::write("hook %llx bytes mismatch, skipped", static_cast<unsigned long long>(rva));
            return false;
        }

        original = reinterpret_cast<T>(target);
        AcquireSRWLockExclusive(&hook_lock);
        DetourTransactionBegin();
        DetourUpdateThread(GetCurrentThread());
        DetourAttach(reinterpret_cast<PVOID*>(&original), reinterpret_cast<PVOID>(detour));
        const LONG err = DetourTransactionCommit();
        ReleaseSRWLockExclusive(&hook_lock);
        if (err != NO_ERROR)
        {
            original = nullptr;
            logger::write("hook %llx failed (%ld)", static_cast<unsigned long long>(rva), err);
            return false;
        }
        return true;
    }
}
