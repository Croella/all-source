#include "pch.h"
#include "patch.h"
#include "game.h"

#include <cstring>

namespace
{
    // Executable memory below the image, close enough that code anywhere in it (up to +0x20000000) still reaches it
    // with rel32. Handed out in 16-byte blocks.
    constexpr size_t region = 0x10000;
    unsigned char* g_region = nullptr;
    size_t g_used = 0;
    SRWLOCK g_lock = SRWLOCK_INIT;

    unsigned char* near_alloc(size_t n)
    {
        AcquireSRWLockExclusive(&g_lock);
        if (!g_region)
        {
            const uintptr_t base = reinterpret_cast<uintptr_t>(game::base) & ~(region - 1);
            for (uintptr_t a = base - region; a > base - 0x60000000ULL && !g_region; a -= region)
                g_region = static_cast<unsigned char*>(
                    VirtualAlloc(reinterpret_cast<void*>(a), region, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE));
        }
        unsigned char* p = nullptr;
        n = (n + 15) & ~static_cast<size_t>(15);
        if (g_region && g_used + n <= region)
        {
            p = g_region + g_used;
            g_used += n;
        }
        ReleaseSRWLockExclusive(&g_lock);
        return p;
    }

    bool write_code(unsigned char* p, const void* src, size_t n)
    {
        DWORD old;
        if (!VirtualProtect(p, n, PAGE_EXECUTE_READWRITE, &old))
            return false;
        memcpy(p, src, n);
        VirtualProtect(p, n, old, &old);
        FlushInstructionCache(GetCurrentProcess(), p, n);
        return true;
    }

    bool matches(uintptr_t rva, const uint8_t* expect, size_t n, const char* what)
    {
        if (memcmp(game::base + rva, expect, n) == 0)
            return true;
        logger::write("patch: %s at %llx doesn't hold the expected bytes, skipped", what, static_cast<unsigned long long>(rva));
        return false;
    }

    // rel32 from the end of a 5-byte instruction at site to target, through a near jump if needed.
    bool rel32_to(unsigned char* site, const void* target, int32_t& rel, const char* what)
    {
        int64_t d = static_cast<const unsigned char*>(target) - (site + 5);
        if (d != static_cast<int32_t>(d))
        {
            unsigned char* j = patch::near_jump(target);
            if (!j)
            {
                logger::write("patch: no memory near the image, %s not applied", what);
                return false;
            }
            d = j - (site + 5);
            if (d != static_cast<int32_t>(d))
                return false;
        }
        rel = static_cast<int32_t>(d);
        return true;
    }

    // pop r11; add rsp, 8 (the real return address and a shadow slot leave the stack); the fake return address
    // (the gadget) goes in the slot left on top, the callee's 5th argument onwards are the caller's 7th onwards.
    // ctx->fn becomes the real return address and ctx->gadget where the gadget jumps back to; rbx (callee-saved)
    // holds ctx across the call and is restored after.
    constexpr uint8_t spoof_code[] = {
        0x41, 0x5B,                               // pop r11
        0x48, 0x83, 0xC4, 0x08,                   // add rsp, 8
        0x48, 0x8B, 0x44, 0x24, 0x18,             // mov rax, [rsp+0x18]   ; ctx
        0x4C, 0x8B, 0x10,                         // mov r10, [rax]        ; gadget
        0x4C, 0x89, 0x14, 0x24,                   // mov [rsp], r10
        0x4C, 0x8B, 0x50, 0x08,                   // mov r10, [rax+8]      ; fn
        0x4C, 0x89, 0x58, 0x08,                   // mov [rax+8], r11
        0x48, 0x89, 0x58, 0x10,                   // mov [rax+0x10], rbx
        0x48, 0x8D, 0x1D, 0x09, 0x00, 0x00, 0x00, // lea rbx, [rip+9]      ; back
        0x48, 0x89, 0x18,                         // mov [rax], rbx
        0x48, 0x8B, 0xD8,                         // mov rbx, rax
        0x41, 0xFF, 0xE2,                         // jmp r10
        // back:
        0x48, 0x83, 0xEC, 0x10,                   // sub rsp, 0x10
        0x48, 0x8B, 0xCB,                         // mov rcx, rbx
        0x48, 0x8B, 0x59, 0x10,                   // mov rbx, [rcx+0x10]
        0xFF, 0x61, 0x08,                         // jmp [rcx+8]
    };

    // `jmp [rbx]` at game+0x76c09d (inside another instruction; the byte 3 before it is 0xff, so it passes the
    // caller check). Any other `ff 23` the check accepts works too.
    constexpr uintptr_t rva_gadget = 0x76c09d;
    void* g_thunk = nullptr;
    const void* g_gadget = nullptr;

    bool gadget_ok(const unsigned char* p)
    {
        return p[0] == 0xFF && p[1] == 0x23 &&
               (p[-5] == 0xE8 || p[-2] == 0xFF || p[-3] == 0xFF || p[-4] == 0xFF || p[-6] == 0xFF || p[-7] == 0xFF);
    }
}

bool patch::bytes(uintptr_t rva, const uint8_t* expect, size_t expect_n, const uint8_t* write, size_t write_n,
                  const char* what)
{
    if (!matches(rva, expect, expect_n, what))
        return false;
    return write_code(game::base + rva, write, write_n);
}

unsigned char* patch::near_jump(const void* target)
{
    unsigned char* j = near_alloc(16);
    if (!j)
        return nullptr;
    const uint8_t code[6] = {0xFF, 0x25, 0x00, 0x00, 0x00, 0x00};
    memcpy(j, code, sizeof(code));
    memcpy(j + 6, &target, sizeof(target));
    return j;
}

bool patch::jump(uintptr_t rva, const uint8_t* expect, size_t expect_n, const void* target, const char* what)
{
    if (!matches(rva, expect, expect_n, what))
        return false;
    unsigned char* site = game::base + rva;
    int32_t rel;
    if (!rel32_to(site, target, rel, what))
        return false;
    uint8_t code[5] = {0xE9};
    memcpy(code + 1, &rel, sizeof(rel));
    return write_code(site, code, sizeof(code));
}

bool patch::call(uintptr_t rva, uintptr_t callee_rva, const void* fn, const char* what)
{
    unsigned char* site = game::base + rva;
    int32_t rel;
    memcpy(&rel, site + 1, sizeof(rel));
    if (site[0] != 0xE8 || site + 5 + rel != game::base + callee_rva)
    {
        logger::write("patch: call at %llx doesn't call %llx, %s not applied", static_cast<unsigned long long>(rva),
                      static_cast<unsigned long long>(callee_rva), what);
        return false;
    }
    if (!rel32_to(site, fn, rel, what))
        return false;
    uint8_t code[5] = {0xE8};
    memcpy(code + 1, &rel, sizeof(rel));
    return write_code(site, code, sizeof(code));
}

void* patch::spoof_thunk()
{
    return g_thunk;
}

const void* patch::spoof_gadget()
{
    return g_gadget;
}

bool patch::init_spoof()
{
    if (g_thunk)
        return true;
    const unsigned char* gadget = game::base + rva_gadget;
    if (!gadget_ok(gadget))
    {
        // look for another one in the code
        const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(game::base);
        const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(game::base + dos->e_lfanew);
        const IMAGE_SECTION_HEADER* s = IMAGE_FIRST_SECTION(nt);
        gadget = nullptr;
        for (WORD i = 0; i < nt->FileHeader.NumberOfSections && !gadget; i++, s++)
        {
            if (!(s->Characteristics & IMAGE_SCN_MEM_EXECUTE))
                continue;
            const unsigned char* p = game::base + s->VirtualAddress;
            for (DWORD k = 8; k + 2 < s->Misc.VirtualSize; k++)
            {
                if (gadget_ok(p + k))
                {
                    gadget = p + k;
                    break;
                }
            }
        }
        if (!gadget)
        {
            logger::write("patch: no jmp [rbx] gadget in the game's code, calls are not spoofed");
            return false;
        }
    }
    unsigned char* thunk = near_alloc(sizeof(spoof_code));
    if (!thunk)
        return false;
    memcpy(thunk, spoof_code, sizeof(spoof_code));
    FlushInstructionCache(GetCurrentProcess(), thunk, sizeof(spoof_code));
    g_gadget = gadget;
    g_thunk = thunk;
    return true;
}
