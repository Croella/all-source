#include "pch.h"
#include "hud_text.h"
#include "builtins.h"
#include "game.h"

#include <cstdio>
#include <cstring>

// Custom hud text (cengine's MP/NEURA_ NetConstStrings slots).
// This listen server uses the static NetConstStrings tables on both sides (variant byte 2 at 0xf9b1b40 server /
// 0xe0ba908 client, measured). settext (0x73e3780) builds its text with the parameter reader 0x76a4790, which writes
// a plain string as 0x1f + text (0x1f marks literal, unlocalized text), hashes that like an asset name (0x29ece90)
// and asks GetIndex (vtable 0xb56ac08 slot 3, 0x766db80 -> 0x965a050(7, hash, 1, &out)) for its type-7 index; an
// unknown hash gives 0, which the hudelem drawer (0x5313109) skips. Each setsafetext string takes one of the last
// max_texts type-7 indices: the server lookup returns it, and the client's index -> name lookup (0x315a2e0 ->
// 0x966da10) returns the same 0x1f + text, which the drawer's message decoder (0x8cd3a60) copies as literal text.

namespace
{
    constexpr uintptr_t rva_netstr_index = 0x965a050; // (type, hash, plus_one, uint32* out) -> found
    constexpr uintptr_t rva_netstr_name = 0x966da10;  // (type, index_plus_one, const char** out) -> found
    constexpr uintptr_t rva_netstr_types = 0x1231c3c0; // per type, 24 bytes: chunk list head first
    constexpr int netstr_localized = 7;
    constexpr uint64_t hash_mask = 0x7FFFFFFFFFFFFFFFULL;
    constexpr LONG max_texts = 256;

    constexpr uint8_t expect_index[] = {0x48, 0x89, 0x5C, 0x24, 0x08};            // mov [rsp+8],rbx
    constexpr uint8_t expect_name[] = {0x48, 0x63, 0xC1, 0x44, 0x8D, 0x52, 0xFF}; // movsxd rax,ecx; lea r10d,[rdx-1]

    struct NetStrChunk
    {
        const unsigned char* table; // count at +0x14, names at +0x20
        NetStrChunk* next;
        uint16_t base;
    };

    struct HudText
    {
        uint64_t hash;
        const char* name; // 0x1f + text
    };

    using netstr_index_t = char (*)(int, uint64_t, int, uint32_t*);
    using netstr_name_t = char (*)(int, int, const char**);

    HudText g_texts[max_texts];
    volatile LONG g_ntexts = 0;
    volatile LONG g_slot_base = -1; // 0-based type-7 index of slot 0
    netstr_index_t g_netstr_index = nullptr;
    netstr_name_t g_netstr_name = nullptr;
    char g_pushed[1024];

    LONG type7_count()
    {
        LONG n = 0;
        auto* head = *reinterpret_cast<NetStrChunk**>(game::base + rva_netstr_types + netstr_localized * 24);
        for (const NetStrChunk* c = head; c; c = c->next)
        {
            const LONG end = static_cast<LONG>(c->base) + static_cast<LONG>(*reinterpret_cast<const uint32_t*>(c->table + 0x14));
            if (end > n)
                n = end;
        }
        return n;
    }

    LONG find_text(uint64_t hash)
    {
        const LONG n = g_ntexts;
        MemoryBarrier();
        for (LONG i = 0; i < n; i++)
        {
            if (g_texts[i].hash == hash)
                return i;
        }
        return -1;
    }

    char hooked_netstr_index(int type, uint64_t hash, int plus_one, uint32_t* out)
    {
        if (type == netstr_localized && g_slot_base >= 0)
        {
            const LONG i = find_text(hash & hash_mask);
            if (i >= 0)
            {
                *out = static_cast<uint32_t>(g_slot_base + i + plus_one);
                return 1;
            }
        }
        return g_netstr_index(type, hash, plus_one, out);
    }

    char hooked_netstr_name(int type, int index_plus_one, const char** out)
    {
        if (type == netstr_localized && g_slot_base >= 0)
        {
            const LONG i = index_plus_one - 1 - g_slot_base;
            const LONG n = g_ntexts;
            MemoryBarrier();
            if (i >= 0 && i < n)
            {
                *out = g_texts[i].name;
                return 1;
            }
        }
        return g_netstr_name(type, index_plus_one, out);
    }

    // setsafetext(text) -> text, given a hud text slot
    void setsafetext(void* ctx)
    {
        const char* s = builtins::param_string(ctx, 0);
        if (!s)
        {
            builtins::push_string(ctx, "");
            return;
        }
        snprintf(g_pushed, sizeof(g_pushed), "%s", s);

        if (g_slot_base < 0 && g_netstr_index && g_netstr_name)
        {
            const LONG n = type7_count();
            if (n > max_texts)
            {
                g_slot_base = n - max_texts;
                logger::write("gsc: setsafetext slots %ld-%ld of %ld localized net strings", g_slot_base + 1, n, n);
            }
            else
                logger::write("gsc: setsafetext: only %ld localized net strings, slots disabled", n);
        }

        if (s[0])
        {
            // The name settext hashes: 0x1f, then the text with 0x16/0x1e/0x1f turned into '.' (0x76a4a84..0x76a4abf)
            char name[1024];
            size_t k = 0;
            name[k++] = 0x1f;
            for (const char* p = s; *p && k < sizeof(name) - 1; p++)
                name[k++] = (*p == 0x16 || *p == 0x1e || *p == 0x1f) ? '.' : *p;
            name[k] = 0;

            const uint64_t h = game::asset_hash(name);
            if (find_text(h) < 0)
            {
                if (g_ntexts < max_texts)
                {
                    g_texts[g_ntexts].name = _strdup(name);
                    g_texts[g_ntexts].hash = h;
                    MemoryBarrier();
                    g_ntexts++;
                }
                else
                {
                    static bool warned = false;
                    if (!warned)
                    {
                        warned = true;
                        logger::write("gsc: setsafetext table full (%ld)", max_texts);
                    }
                }
            }
        }
        builtins::push_string(ctx, g_pushed);
    }
}

void hud_text::install()
{
    if (game::hook(rva_netstr_index, expect_index, g_netstr_index, &hooked_netstr_index))
        game::hook(rva_netstr_name, expect_name, g_netstr_name, &hooked_netstr_name);
    logger::write("gsc: hooks netstr_index=%p netstr_name=%p", g_netstr_index, g_netstr_name);
}

void hud_text::add_builtins()
{
    function::add("setsafetext", setsafetext);
}

void hud_text::reset()
{
    g_slot_base = -1;
}
