#include "pch.h"
#include "dvar_names.h"
#include "builtins.h"
#include "game.h"

#include <cctype>
#include <cstdlib>

namespace
{
    // Scr_GetDvarHash(vm, out, index): only accepts dvar-hash values (type 0xc), errors otherwise.
    constexpr uintptr_t rva_get_dvar_hash = 0xa584000;
    constexpr uint8_t expect_get_dvar_hash[] = {0x48, 0x89, 0x5C, 0x24, 0x18, 0x57}; // mov [rsp+18h],rbx; push rdi

    using get_dvar_hash_t = uint64_t* (*)(void*, uint64_t*, uint32_t);
    get_dvar_hash_t g_get_dvar_hash = nullptr;

    uint64_t* hooked_get_dvar_hash(void* vm, uint64_t* out, uint32_t index)
    {
        const builtins::VarValue* v = builtins::vm_param(vm, index);
        if (v && v->type == builtins::var_string)
        {
            const char* name = builtins::sl_string(v->u.s);
            if (name && name[0])
            {
                *out = !_strnicmp(name, "hash_", 5) ? strtoull(name + 5, nullptr, 16) : dvar_names::hash(name);
                return out;
            }
        }
        return g_get_dvar_hash(vm, out, index);
    }
}

uint64_t dvar_names::hash(const char* s)
{
    constexpr uint64_t iv = 0x10000000233ULL;
    uint64_t h = (0xD86A3B09566EBAACULL ^ static_cast<uint64_t>(tolower(static_cast<unsigned char>(s[0])))) * iv;
    for (const char* p = "q6n-+7=tyytg94_*"; *p; p++)
        h = (h ^ static_cast<unsigned char>(*p)) * iv;
    for (const char* p = s + 1; *p; p++)
        h = (h ^ static_cast<unsigned char>(tolower(static_cast<unsigned char>(*p)))) * iv;
    return h;
}

void dvar_names::install()
{
    game::hook(rva_get_dvar_hash, expect_get_dvar_hash, g_get_dvar_hash, &hooked_get_dvar_hash);
    logger::write("gsc: hook dvar_hash=%p", g_get_dvar_hash);
}
