#include "pch.h"
#include "assets.h"
#include "anim_slots.h"
#include "game.h"
#include "pmove.h"
#include "weapon_structs.h"

#include <algorithm>
#include <intrin.h>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

// BO7 build 29269900. Asset type names 0xb6754c0 (const char*[408]: 0x08 xmodel, 0x0a material, 0x0e image,
// 0x38 attachment, 0x39 weapon, 0x9d weaponblueprint); asset info 0xb4ab740 (0x30 per type, the asset's size at +0:
// weapon 0x568, attachment 0xe10, xmodel 0xd8, material 0x78, image 0x40); pools 0xe5c6778 (0xc8 per type: entries
// at +0, capacity +0x10, entry size +0x14, used +0x24; an entry is live when its index is below used, as 0x3a447a0
// checks). Every asset starts with its name hash (63 bits). Clients: g_clients 0xfa76870, 0x4ddc8 bytes each, the
// playerState first. The held weapon: ps+0xbe8 (word) indexes the weapon map's 64-byte entries ([[pm+0x740]+8],
// pmove.h); the entry from +8 is the weapon struct, whose definition is 0xed40a60[([weapon+8] >> 10) & 0x7ff].

namespace assets
{
    namespace
    {
        constexpr uintptr_t rva_type_names = 0xb6754c0;
        constexpr uintptr_t rva_type_info = 0xb4ab740;
        constexpr uintptr_t rva_pools = 0xe5c6778;
        constexpr uintptr_t rva_cmd_args = 0x12f15a90;
        constexpr uintptr_t rva_g_clients = 0xfa76870;
        constexpr uintptr_t rva_g_entities = 0xfa767f8; // gentity_t*, 0x7c8 bytes each
        constexpr int type_count = 408;
        constexpr size_t client_size = 0x4ddc8;
        constexpr uint64_t hash_mask = 0x7fffffffffffffffull;
        constexpr int array_scan = 32; // qwords looked at behind a pointer that isn't an asset
        // Weapon definitions by index ([weapon+8] >> 10 & 0x7ff), WeaponCompleteDef in weapon_structs.h: a cache of
        // the weapon assets' completeDef (rva_weapon_assets). Past the registered count is other data, so a real one is
        // told by its tunables pointing at a weapontunables asset.
        constexpr uintptr_t rva_weapon_defs = rva_weapon_complete_defs; // weapon_structs.h
        constexpr uint32_t weapon_def_scan = 0x1900;
        constexpr uint32_t weapon_def_count = 0x800;

        constexpr int type_xmodel = 0x08, type_attachment = 0x38, type_weapon = 0x39, type_blueprint = 0x9d,
                      type_weapon_tunables = 0x155;

        struct pool_t
        {
            unsigned char* base;
            uint32_t entry_size;
            uint32_t used;
        };

        int cmd_argc()
        {
            const int nesting = *reinterpret_cast<int*>(game::base + rva_cmd_args);
            return nesting >= 0 && nesting < 8 ? *reinterpret_cast<int*>(game::base + rva_cmd_args + 0x44 + nesting * 4)
                                               : 0;
        }

        const char* cmd_argv(int n)
        {
            if (n < 0 || n >= cmd_argc())
                return "";
            const int nesting = *reinterpret_cast<int*>(game::base + rva_cmd_args);
            return (*reinterpret_cast<const char* const* const*>(game::base + rva_cmd_args + 0x68 + nesting * 8))[n];
        }

        // Names of the animpkg timings (the +0x18 table, u16 ms by byte offset): confirmed in game with weaponPoke
        // t:<offset>; "?" for ones guessed from the values. animPkgDump and timingTrace print them.
        const char* timing_label(uint32_t off)
        {
            static const struct
            {
                uint16_t off;
                const char* name;
            } names[] = {{0x002, "firstRaise"},     {0x30a, "raise"},           {0x308, "drop"},
                         {0x31c, "quickDrop"},      {0x31e, "quickRaise"},      {0x322, "quickRaise2?"},
                         {0x324, "quickDrop2?"},    {0x0ac, "reloadEmpty"},     {0x0ae, "reload"},
                         {0x0b4, "reloadAdd"},      {0x0b6, "reloadEmptyAdd"},  {0x424, "reloadEmptyEnd?"},
                         {0x426, "reloadEnd?"},     {0x020, "meleeDelay?"},     {0x022, "melee?"},
                         {0x026, "meleeA?"},        {0x028, "meleeB?"},         {0x3a0, "sprintLoop?"},
                         {0x3a8, "walkIn?"},        {0x3aa, "sprintIn"},       {0x3b0, "sprintOut"},
                         {0x522, "sprintToFire"},   {0x524, "tacSprintToFire?"}, {0x3b2, "sprintB2?"},      {0x54a, "inspect"},         {0x54c, "inspect2?"},
                         {0x55a, "inspectEmpty?"}};
            for (const auto& n : names)
                if (n.off == off)
                    return n.name;
            return "";
        }

        const char* type_name(int t)
        {
            const char* n = reinterpret_cast<const char* const*>(game::base + rva_type_names)[t];
            return n ? n : "?";
        }

        uint32_t type_size(int t)
        {
            return *reinterpret_cast<uint32_t*>(game::base + rva_type_info + 0x30 * t);
        }

        pool_t pool(int t)
        {
            unsigned char* p = game::base + rva_pools + 0xc8 * t;
            return {*reinterpret_cast<unsigned char**>(p), *reinterpret_cast<uint32_t*>(p + 0x14),
                    *reinterpret_cast<uint32_t*>(p + 0x24)};
        }

        uint64_t hash_of(const unsigned char* asset)
        {
            return *reinterpret_cast<const uint64_t*>(asset) & hash_mask;
        }

        // The last readable region seen, so scans don't query the same region again and again.
        uint64_t g_region_lo = 0, g_region_hi = 0;

        bool readable(const void* p, size_t n)
        {
            const uint64_t lo = reinterpret_cast<uint64_t>(p), hi = lo + n;
            if (lo >= g_region_lo && hi <= g_region_hi)
                return true;
            MEMORY_BASIC_INFORMATION mbi{};
            if (!p || !VirtualQuery(p, &mbi, sizeof(mbi)) || mbi.State != MEM_COMMIT ||
                (mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD)))
                return false;
            g_region_lo = reinterpret_cast<uint64_t>(mbi.BaseAddress);
            g_region_hi = g_region_lo + mbi.RegionSize;
            return hi <= g_region_hi;
        }

        // The live part of every pool, sorted by address; rebuilt at the start of each command.
        struct range_t
        {
            uint64_t lo, hi;
            uint32_t entry_size;
            int type;
        };
        std::vector<range_t> g_ranges;

        void build_ranges()
        {
            g_ranges.clear();
            g_region_lo = g_region_hi = 0;
            for (int t = 0; t < type_count; t++)
            {
                const pool_t pl = pool(t);
                // Not every type's pool header is laid out like this: one had 0x700000006 as its base (weaponDump all
                // crashed reading it, 2026-10-29).
                if (pl.base && pl.entry_size && pl.used && readable(pl.base, pl.entry_size))
                {
                    const uint64_t b = reinterpret_cast<uint64_t>(pl.base);
                    g_ranges.push_back({b, b + static_cast<uint64_t>(pl.used) * pl.entry_size, pl.entry_size, t});
                }
            }
            std::sort(g_ranges.begin(), g_ranges.end(), [](const range_t& a, const range_t& b) { return a.lo < b.lo; });
        }

        // The type of the asset p is the start of, or -1.
        int owner(uint64_t p)
        {
            auto it = std::upper_bound(g_ranges.begin(), g_ranges.end(), p,
                                       [](uint64_t v, const range_t& r) { return v < r.lo; });
            if (it == g_ranges.begin())
                return -1;
            --it;
            return p < it->hi && (p - it->lo) % it->entry_size == 0 ? it->type : -1;
        }

        int parse_type(const char* s)
        {
            for (int t = 0; t < type_count; t++)
            {
                const char* n = reinterpret_cast<const char* const*>(game::base + rva_type_names)[t];
                if (n && !_stricmp(n, s))
                    return t;
            }
            char* end = nullptr;
            const long v = strtol(s, &end, 0);
            return end != s && !*end && v >= 0 && v < type_count ? static_cast<int>(v) : -1;
        }

        // An asset of type t by "#index" or its hash in hex (0x optional).
        unsigned char* find(int t, const char* s)
        {
            const pool_t pl = pool(t);
            if (!pl.base || !pl.entry_size)
                return nullptr;
            if (*s == '#')
            {
                const unsigned long i = strtoul(s + 1, nullptr, 10);
                return i < pl.used ? pl.base + static_cast<size_t>(i) * pl.entry_size : nullptr;
            }
            const uint64_t want = _strtoui64(s, nullptr, 16) & hash_mask;
            for (uint32_t i = 0; i < pl.used; i++)
            {
                unsigned char* a = pl.base + static_cast<size_t>(i) * pl.entry_size;
                if (hash_of(a) == want)
                    return a;
            }
            return nullptr;
        }

        // Every slot in asset a (its own size) or in an array one of its pointers leads to, with the slot's value.
        template <typename F>
        void each_slot(unsigned char* a, uint32_t size, F&& f)
        {
            for (uint32_t off = 8; off + 8 <= size; off += 8)
            {
                uint64_t* slot = reinterpret_cast<uint64_t*>(a + off);
                const uint64_t q = *slot;
                if (f(slot, off, -1, q))
                    continue;
                if (owner(q) >= 0 || !readable(reinterpret_cast<void*>(q), array_scan * 8))
                    continue;
                for (int i = 0; i < array_scan; i++)
                {
                    uint64_t* inner = reinterpret_cast<uint64_t*>(q) + i;
                    f(inner, off, i, *inner);
                }
            }
        }

        struct swap_t
        {
            uint64_t* slot;
            uint64_t old;
        };
        std::vector<swap_t> g_swaps;

        // Every 8-byte aligned slot in [lo, hi) holding value, up to max (out). A fault (a region freed while it's
        // read) ends that region's scan.
        size_t scan_region(const uint64_t* lo, const uint64_t* hi, uint64_t value, uint64_t** out, size_t max)
        {
            size_t n = 0;
            __try
            {
                for (const uint64_t* p = lo; p < hi && n < max; p++)
                {
                    if (*p == value)
                        out[n++] = const_cast<uint64_t*>(p);
                }
            }
            __except (EXCEPTION_EXECUTE_HANDLER)
            {
            }
            return n;
        }

        bool write_slot(uint64_t* slot, uint64_t value)
        {
            DWORD old = 0;
            if (!VirtualProtect(slot, 8, PAGE_READWRITE, &old))
                return false;
            *slot = value;
            DWORD unused = 0;
            VirtualProtect(slot, 8, old, &unused);
            return true;
        }
    }

    void pools()
    {
        for (const int t : {type_weapon, type_attachment, type_blueprint, type_xmodel, 0x0a, 0x0e})
        {
            unsigned char* p = game::base + rva_pools + 0xc8 * t;
            logger::write("assets: %-16s 0x%02x  %u of %u loaded, entry 0x%x (asset 0x%x)", type_name(t), t,
                          *reinterpret_cast<uint32_t*>(p + 0x24), *reinterpret_cast<uint32_t*>(p + 0x10),
                          *reinterpret_cast<uint32_t*>(p + 0x14), type_size(t));
        }
    }

    void refs()
    {
        if (cmd_argc() != 3)
        {
            logger::write("assets: usage: assetRefs <type> <hash | #index>");
            return;
        }
        build_ranges();
        const int t = parse_type(cmd_argv(1));
        unsigned char* a = t >= 0 ? find(t, cmd_argv(2)) : nullptr;
        if (!a)
        {
            logger::write("assets: no %s %s loaded", t >= 0 ? type_name(t) : cmd_argv(1), cmd_argv(2));
            return;
        }
        logger::write("assets: %s %016llx refers to:", type_name(t), static_cast<unsigned long long>(hash_of(a)));
        int n = 0;
        each_slot(a, type_size(t), [&](uint64_t*, uint32_t off, int i, uint64_t q) {
            const int ot = owner(q);
            if (ot < 0)
                return false;
            const unsigned long long h = hash_of(reinterpret_cast<unsigned char*>(q));
            if (i < 0)
                logger::write("assets:   +0x%03x       %-12s %016llx", off, type_name(ot), h);
            else
                logger::write("assets:   +0x%03x[%2d]   %-12s %016llx", off, i, type_name(ot), h);
            n++;
            return true;
        });
        logger::write("assets: %d references", n);
    }

    void weapon_held()
    {
        unsigned char* clients = *reinterpret_cast<unsigned char**>(game::base + rva_g_clients);
        if (!clients || !readable(clients, client_size))
        {
            logger::write("assets: no client (in a match only)");
            return;
        }
        build_ranges();
        // Weapon and attachment name hashes (not 0: some entries have none).
        std::unordered_set<uint64_t> weapons, attachments;
        for (const int t : {type_weapon, type_attachment})
        {
            const pool_t pl = pool(t);
            for (uint32_t i = 0; i < pl.used; i++)
                if (const uint64_t h = hash_of(pl.base + static_cast<size_t>(i) * pl.entry_size))
                    (t == type_weapon ? weapons : attachments).insert(h);
        }
        const auto describe = [&](uint64_t q) -> std::string {
            char text[96];
            const int ot = owner(q);
            if (ot >= 0)
                sprintf_s(text, "-> %s %016llx", type_name(ot),
                          static_cast<unsigned long long>(hash_of(reinterpret_cast<unsigned char*>(q))));
            else if (q && weapons.count(q & hash_mask))
                sprintf_s(text, "= weapon hash");
            else if (q && attachments.count(q & hash_mask))
                sprintf_s(text, "= attachment hash");
            else
                return {};
            return text;
        };

        // The held weapon: the playerState's index (ps+0xbe8) into the weapon map's 64-byte entries.
        const uint16_t index = *reinterpret_cast<uint16_t*>(clients + 0xbe8);
        unsigned char* map = static_cast<unsigned char*>(pmove::weapon_map());
        unsigned char* entries = map && readable(map + 8, 8) ? *reinterpret_cast<unsigned char**>(map + 8) : nullptr;
        if (entries && readable(entries + index * 64, 64))
        {
            logger::write("assets: held weapon index %u, map %p, entry %p:", index, map, entries + index * 64);
            for (int i = 0; i < 8; i++)
            {
                const uint64_t q = *reinterpret_cast<uint64_t*>(entries + index * 64 + i * 8);
                logger::write("assets:   entry +0x%02x %016llx %s", i * 8, static_cast<unsigned long long>(q),
                              describe(q).c_str());
            }
            // The weapon struct is the entry from +8; its definition is the table's (([weapon+8] >> 10) & 0x7ff)th.
            const uint32_t packed = *reinterpret_cast<uint32_t*>(entries + index * 64 + 0x10);
            const uint32_t def_index = (packed >> 10) & 0x7ff;
            unsigned char* def = *reinterpret_cast<unsigned char**>(game::base + rva_weapon_defs + def_index * 8);
            logger::write("assets: weapon definition %u at %p:", def_index, def);
            if (def && readable(def, weapon_def_scan))
            {
                int shown = 0;
                for (uint32_t off = 0; off + 8 <= weapon_def_scan && shown < 80; off += 8)
                {
                    const uint64_t q = *reinterpret_cast<uint64_t*>(def + off);
                    const int ot = owner(q);
                    if (ot == type_weapon || ot == type_attachment || ot == type_xmodel || ot == type_blueprint)
                    {
                        logger::write("assets:   def +0x%04x -> %-15s %016llx", off, type_name(ot),
                                      static_cast<unsigned long long>(hash_of(reinterpret_cast<unsigned char*>(q))));
                        shown++;
                    }
                    // An attachment's own models: the gun drawn in first person may be built from these parts.
                    if (ot == type_attachment)
                    {
                        each_slot(reinterpret_cast<unsigned char*>(q), type_size(type_attachment),
                                  [&](uint64_t*, uint32_t aoff, int i, uint64_t m) {
                                      if (owner(m) != type_xmodel)
                                          return false;
                                      const unsigned long long h = hash_of(reinterpret_cast<unsigned char*>(m));
                                      if (i < 0)
                                          logger::write("assets:       attachment +0x%03x     -> xmodel %016llx", aoff, h);
                                      else
                                          logger::write("assets:       attachment +0x%03x[%2d] -> xmodel %016llx", aoff, i, h);
                                      return true;
                                  });
                    }
                }
                logger::write("assets: %d asset pointers in the definition's first 0x%x bytes", shown, weapon_def_scan);
            }
        }
        else
            logger::write("assets: held weapon index %u, no weapon map yet (map %p)", index, map);

        int n = 0;
        for (size_t off = 0; off + 8 <= client_size && n < 40; off += 8)
        {
            const uint64_t q = *reinterpret_cast<uint64_t*>(clients + off);
            const std::string d = describe(q);
            if (!d.empty() && (owner(q) == type_weapon || owner(q) < 0))
            {
                logger::write("assets:   client +0x%05zx %016llx %s", off, static_cast<unsigned long long>(q), d.c_str());
                n++;
            }
        }
        logger::write("assets: %d weapon / attachment references in client 0 (%zu weapons, %zu attachments loaded)", n,
                      weapons.size(), attachments.size());
    }

    namespace
    {
        constexpr char dump_dir[] = "redux\\weapon_dump";
        constexpr uint32_t string_max = 80;

        // The C string at p if it's at least 3 printable characters (copied into out), else false.
        bool string_at(uint64_t p, char (&out)[string_max + 1])
        {
            if (!readable(reinterpret_cast<void*>(p), string_max))
                return false;
            const char* s = reinterpret_cast<const char*>(p);
            uint32_t n = 0;
            __try
            {
                while (n < string_max && s[n] >= 0x20 && s[n] < 0x7f)
                {
                    out[n] = s[n];
                    n++;
                }
                out[n] = 0;
                return n >= 3 && (n == string_max || !s[n]);
            }
            __except (EXCEPTION_EXECUTE_HANDLER)
            {
                return false;
            }
        }

        const char* field_name(const weapon_field_name* names, size_t count, uint32_t off)
        {
            for (size_t i = 0; i < count; i++)
                if (names[i].offset < off + 8 && off < names[i].offset + names[i].size)
                    return names[i].name;
            return "";
        }

        // A dword as a float when it looks like one, else as an int.
        std::string number(uint32_t v)
        {
            char text[32];
            float f;
            memcpy(&f, &v, 4);
            const float a = fabsf(f);
            if (v && a >= 1e-3f && a <= 1e6f)
                sprintf_s(text, "%gf", f);
            else
                sprintf_s(text, "%d", static_cast<int>(v));
            return text;
        }

        // The name hashes of a pool's entries (0 for none) into out; false if reading them faulted.
        bool read_hashes(const range_t& r, uint64_t* out)
        {
            __try
            {
                for (uint64_t a = r.lo, i = 0; a < r.hi; a += r.entry_size, i++)
                    out[i] = hash_of(reinterpret_cast<unsigned char*>(a));
                return true;
            }
            __except (EXCEPTION_EXECUTE_HANDLER)
            {
                return false;
            }
        }

        // One weapon definition (WeaponCompleteDef and its WeaponTunables) as a tab-separated file in redux\weapon_dump:
        // struct, offset, qword, kind, what it is, the field's name in weapon_structs.h. Only non-zero qwords. Kinds:
        // asset (points at one: type and hash), inside (into the middle of one), hash (an asset's name hash), self /
        // cd / wd (into this definition), game (into the exe: rva), string, memory (other readable), num (two dwords,
        // each as a float when it looks like one).
        bool dump_def(uint32_t index, const std::unordered_map<uint64_t, int>& hashes)
        {
            auto* cd = *reinterpret_cast<unsigned char**>(game::base + rva_weapon_defs + index * 8);
            if (!cd || !readable(cd, sizeof(WeaponCompleteDef)))
                return false;
            auto* wd = reinterpret_cast<unsigned char*>(reinterpret_cast<WeaponCompleteDef*>(cd)->tunables);
            if (owner(reinterpret_cast<uint64_t>(wd)) != type_weapon_tunables)
                return false; // past the table's end
            const bool has_wd = readable(wd, sizeof(WeaponTunables));
            const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(
                game::base + reinterpret_cast<const IMAGE_DOS_HEADER*>(game::base)->e_lfanew);
            const uint64_t exe = reinterpret_cast<uint64_t>(game::base), exe_end = exe + nt->OptionalHeader.SizeOfImage;

            char path[MAX_PATH];
            sprintf_s(path, "%s\\%s\\def_%04u.tsv", game::dir, dump_dir, index);
            FILE* f = nullptr;
            if (fopen_s(&f, path, "w") || !f)
                return false;
            fprintf(f, "# weapon definition %u: WeaponCompleteDef %p (0x%zx bytes), WeaponTunables %p (0x%zx bytes)%s\n", index,
                    cd, sizeof(WeaponCompleteDef), wd, sizeof(WeaponTunables), has_wd ? "" : " not readable");
            fprintf(f, "# struct\toffset\tqword\tkind\twhat\tfield\n");

            const auto write = [&](const char* st, unsigned char* base, uint32_t size, const weapon_field_name* names,
                                   size_t name_count) {
                for (uint32_t off = 0; off + 8 <= size; off += 8)
                {
                    const uint64_t q = *reinterpret_cast<uint64_t*>(base + off);
                    if (!q)
                        continue;
                    char what[string_max + 48];
                    const char* kind = "num";
                    const int ot = owner(q);
                    auto it = std::upper_bound(g_ranges.begin(), g_ranges.end(), q,
                                               [](uint64_t v, const range_t& r) { return v < r.lo; });
                    const auto hash = hashes.find(q & hash_mask);
                    char text[string_max + 1];
                    if (ot >= 0)
                    {
                        kind = "asset";
                        sprintf_s(what, "%s %016llx", type_name(ot),
                                  static_cast<unsigned long long>(hash_of(reinterpret_cast<unsigned char*>(q))));
                    }
                    else if (it != g_ranges.begin() && q < (--it)->hi)
                    {
                        const uint64_t start = q - (q - it->lo) % it->entry_size;
                        kind = "inside";
                        sprintf_s(what, "%s %016llx +0x%llx", type_name(it->type),
                                  static_cast<unsigned long long>(hash_of(reinterpret_cast<unsigned char*>(start))),
                                  static_cast<unsigned long long>(q - start));
                    }
                    else if (hash != hashes.end())
                    {
                        kind = "hash";
                        sprintf_s(what, "%s", type_name(hash->second));
                    }
                    else if (q >= reinterpret_cast<uint64_t>(cd) && q < reinterpret_cast<uint64_t>(cd) + sizeof(WeaponCompleteDef))
                    {
                        kind = "cd";
                        sprintf_s(what, "+0x%llx", static_cast<unsigned long long>(q - reinterpret_cast<uint64_t>(cd)));
                    }
                    else if (has_wd && q >= reinterpret_cast<uint64_t>(wd) && q < reinterpret_cast<uint64_t>(wd) + sizeof(WeaponTunables))
                    {
                        kind = "wd";
                        sprintf_s(what, "+0x%llx", static_cast<unsigned long long>(q - reinterpret_cast<uint64_t>(wd)));
                    }
                    else if (q >= exe && q < exe_end)
                    {
                        kind = "game";
                        sprintf_s(what, "0x%llx", static_cast<unsigned long long>(q - exe));
                    }
                    else if (string_at(q, text))
                    {
                        kind = "string";
                        sprintf_s(what, "\"%s\"", text);
                    }
                    else if (q % 8 == 0 && readable(reinterpret_cast<void*>(q), 8))
                    {
                        kind = "memory";
                        what[0] = 0;
                    }
                    else
                        sprintf_s(what, "%s %s", number(static_cast<uint32_t>(q)).c_str(),
                                  number(static_cast<uint32_t>(q >> 32)).c_str());
                    fprintf(f, "%s\t%04x\t%016llx\t%s\t%s\t%s\n", st, off, static_cast<unsigned long long>(q), kind, what,
                            field_name(names, name_count, off));
                }
            };
            write("cd", cd, sizeof(WeaponCompleteDef), weapon_complete_def_names, std::size(weapon_complete_def_names));
            if (has_wd)
                write("wd", wd, sizeof(WeaponTunables), weapon_tunables_names, std::size(weapon_tunables_names));
            fclose(f);
            return true;
        }

        // The held weapon's struct (the weapon map entry from +8, weaponHeld), or null.
        unsigned char* held_weapon()
        {
            unsigned char* clients = *reinterpret_cast<unsigned char**>(game::base + rva_g_clients);
            if (!clients || !readable(clients, client_size))
                return nullptr;
            const uint16_t index = *reinterpret_cast<uint16_t*>(clients + 0xbe8);
            unsigned char* map = static_cast<unsigned char*>(pmove::weapon_map());
            unsigned char* entries = map && readable(map + 8, 8) ? *reinterpret_cast<unsigned char**>(map + 8) : nullptr;
            if (!entries || !readable(entries + index * 64, 64))
                return nullptr;
            return entries + index * 64 + 8;
        }

        // The held weapon's definition index, or -1.
        int held_def_index()
        {
            const unsigned char* weapon = held_weapon();
            return weapon ? (*reinterpret_cast<const uint32_t*>(weapon + 8) >> 10) & 0x7ff : -1;
        }
    }

    namespace
    {
        // The definitions a weaponDump / weaponJson argument names: all, one index, or the held weapon's (none given).
        // Empty after logging why.
        std::vector<uint32_t> chosen_defs(const char* command)
        {
            const char* arg = cmd_argc() > 1 ? cmd_argv(1) : "";
            std::vector<uint32_t> defs;
            if (!_stricmp(arg, "all"))
            {
                for (uint32_t i = 0; i < weapon_def_count; i++)
                    if (*reinterpret_cast<uint64_t*>(game::base + rva_weapon_defs + i * 8))
                        defs.push_back(i);
            }
            else if (*arg)
            {
                char* end = nullptr;
                const unsigned long i = strtoul(arg, &end, 0);
                if (end == arg || *end || i >= weapon_def_count)
                    logger::write("assets: usage: %s [all | <definition index>] (the held weapon's by default)", command);
                else
                    defs.push_back(i);
            }
            else
            {
                const int i = held_def_index();
                if (i < 0)
                    logger::write("assets: no held weapon (in a match only), or %s <definition index>", command);
                else
                    defs.push_back(i);
            }
            return defs;
        }
    }

    void weapon_dump()
    {
        const std::vector<uint32_t> defs = chosen_defs("weaponDump");
        if (defs.empty())
            return;

        build_ranges();
        // Every loaded asset's name hash, to recognise hashes stored in the definition.
        std::unordered_map<uint64_t, int> hashes;
        std::vector<uint64_t> pool_hashes;
        for (const range_t& r : g_ranges)
        {
            // These don't start with a name hash (curve: 0 or 1, soundglobal*: floats, calloutmarkerping: a pointer).
            const char* tn = type_name(r.type);
            if (!strcmp(tn, "curve") || !strncmp(tn, "soundglobal", 11) || !strcmp(tn, "calloutmarkerping"))
                continue;
            pool_hashes.resize((r.hi - r.lo) / r.entry_size);
            if (!read_hashes(r, pool_hashes.data()))
            {
                logger::write("assets: %s pool at %llx not readable, its hashes left out", type_name(r.type),
                              static_cast<unsigned long long>(r.lo));
                continue;
            }
            for (const uint64_t h : pool_hashes)
                if (h)
                    hashes.emplace(h, r.type);
        }

        CreateDirectoryA((std::string(game::dir) + "\\" + dump_dir).c_str(), nullptr);
        int written = 0;
        for (const uint32_t i : defs)
            written += dump_def(i, hashes);
        logger::write("assets: %d of %zu weapon definitions written to %s (def_<index>.tsv; the rest aren't ones)",
                      written, defs.size(), dump_dir);
    }

    namespace
    {
        constexpr char json_dir[] = "redux\\weapons";
        void json_written(const char* path); // weaponReloadWatch's record of the file times (below)

        void json_string(FILE* f, const char* s)
        {
            fputc('"', f);
            for (; *s; s++)
            {
                if (*s == '"' || *s == '\\')
                    fputc('\\', f);
                fputc(*s, f);
            }
            fputc('"', f);
        }

        void json_float(FILE* f, float v)
        {
            if (!std::isfinite(v))
            {
                fputs("null", f);
                return;
            }
            char buf[32];
            snprintf(buf, sizeof(buf), "%.9g", v);
            fputs(buf, f);
            if (!strpbrk(buf, ".eE"))
                fputs(".0", f); // a float stays one when the file is read back (weaponReload)
        }

        // The enum fields the struct notes describe (weapon_structs.h): weaponJson writes their number with a comment of
        // what it means and every value it can take.
        struct enum_value
        {
            int value;
            const char* name;
        };
        constexpr enum_value weap_class_values[] = {{1, "rifle"}, {2, "sniper / marksman"}, {3, "machine gun"}, {4, "smg"},
                                                    {5, "shotgun"}, {6, "pistol"}, {7, "grenade / equipment"},
                                                    {8, "launcher"}, {9, "turret"}, {10, "throwing"}, {15, "melee / fists"}};
        constexpr enum_value weap_type_values[] = {{0, "none"}, {2, "bullet"}, {3, "grenade"}, {4, "projectile"}, {6, "item"}};
        constexpr enum_value fire_type_values[] = {{0, "full auto"}, {1, "single shot"}, {2, "burst"}, {5, "beam"}};
        constexpr enum_value offhand_type_values[] = {{0, "not an offhand"}, {1, "tactical"}, {2, "lethal / other"}};
        struct enum_field
        {
            const char* field;
            const enum_value* values;
            size_t count;
        };
        constexpr enum_field enum_fields[] = {
            {"weapClass", weap_class_values, std::size(weap_class_values)},
            {"weapType", weap_type_values, std::size(weap_type_values)},
            {"fireType", fire_type_values, std::size(fire_type_values)},
            {"offhandType", offhand_type_values, std::size(offhand_type_values)},
        };

        // "rifle; 1 rifle, 2 sniper / marksman, ..." for an enum field's value, or "" for any other field.
        std::string enum_comment(const char* field, long long v)
        {
            for (const enum_field& e : enum_fields)
            {
                if (strcmp(e.field, field))
                    continue;
                std::string current = "?", all;
                for (size_t i = 0; i < e.count; i++)
                {
                    if (e.values[i].value == v)
                        current = e.values[i].name;
                    all += (i ? ", " : "") + std::to_string(e.values[i].value) + " " + e.values[i].name;
                }
                return current + "; " + all;
            }
            return {};
        }

        // One element of a named field, by its kind (weapon_field_name): a pointer as its asset ("type hash"), a hash
        // in hex, a C string; null when there's nothing to show (a pointer that isn't an asset: an address means
        // nothing in another session).
        void json_value(FILE* f, const unsigned char* p, char kind, uint8_t element)
        {
            const uint64_t q = element == 8 ? *reinterpret_cast<const uint64_t*>(p) : 0;
            char text[string_max + 1];
            switch (kind)
            {
            case 'f':
                json_float(f, *reinterpret_cast<const float*>(p));
                break;
            case 'h':
                fprintf(f, "\"%016llx\"", static_cast<unsigned long long>(q & hash_mask));
                break;
            case 's':
                if (q && string_at(q, text))
                    json_string(f, text);
                else
                    fputs("null", f);
                break;
            case 'p':
                if (q && owner(q) >= 0)
                    fprintf(f, "\"%s %016llx\"", type_name(owner(q)),
                            static_cast<unsigned long long>(hash_of(reinterpret_cast<const unsigned char*>(q))));
                else
                    fputs("null", f);
                break;
            default:
                if (element == 1)
                    fprintf(f, "%d", kind == 'u' ? *p : *reinterpret_cast<const int8_t*>(p));
                else if (element == 2)
                    fprintf(f, "%d", kind == 'u' ? *reinterpret_cast<const uint16_t*>(p) : *reinterpret_cast<const int16_t*>(p));
                else if (element == 4 && kind == 'u')
                    fprintf(f, "%u", *reinterpret_cast<const uint32_t*>(p));
                else if (element == 4)
                    fprintf(f, "%d", *reinterpret_cast<const int32_t*>(p));
                else
                    fprintf(f, "%llu", static_cast<unsigned long long>(q));
            }
        }

        // The named fields of a struct as JSON members (arrays for the ones with several elements).
        void json_fields(FILE* f, const unsigned char* base, const weapon_field_name* names, size_t count)
        {
            std::string comment; // the last field's, written after its comma
            for (size_t i = 0; i < count; i++)
            {
                const weapon_field_name& n = names[i];
                if (i)
                    fputc(',', f);
                if (!comment.empty())
                    fprintf(f, " // %s", comment.c_str());
                comment.clear();
                fputs("\n    ", f);
                json_string(f, n.name);
                fputs(": ", f);
                const uint32_t elements = n.size / n.element;
                if (elements > 1)
                    fputc('[', f);
                for (uint32_t e = 0; e < elements; e++)
                {
                    if (e)
                        fputs(", ", f);
                    json_value(f, base + n.offset + e * n.element, n.kind, n.element);
                }
                if (elements > 1)
                    fputc(']', f);
                else if ((n.kind == 'i' || n.kind == 'u') && n.element <= 4)
                {
                    const unsigned char* p = base + n.offset;
                    const long long v = n.element == 1 ? (n.kind == 'u' ? *p : *reinterpret_cast<const int8_t*>(p))
                                        : n.element == 2 ? *reinterpret_cast<const int16_t*>(p)
                                                         : *reinterpret_cast<const int32_t*>(p);
                    comment = enum_comment(n.name, v);
                }
            }
            if (!comment.empty())
                fprintf(f, " // %s", comment.c_str());
        }

        // One weapon definition as redux\weapons\<name>.json: its WeaponCompleteDef and WeaponTunables fields by
        // name, then every other non-zero 4-byte value of the tunables by offset (the weaponPoke offset), as a float
        // when it looks like one. file_name is the name to write it under.
        bool json_def(uint32_t index, const std::string& file_name)
        {
            auto* cd = *reinterpret_cast<WeaponCompleteDef**>(game::base + rva_weapon_defs + index * 8);
            const auto* wd = reinterpret_cast<const unsigned char*>(cd->tunables);
            char path[MAX_PATH];
            sprintf_s(path, "%s\\%s\\%s.json", game::dir, json_dir, file_name.c_str());
            FILE* f = nullptr;
            if (fopen_s(&f, path, "w") || !f)
                return false;
            char name[string_max + 1] = "";
            string_at(reinterpret_cast<uint64_t>(cd->name), name);
            // The display name as a comment next to the name (weaponReload skips comments).
            std::string display;
            auto* asset = *reinterpret_cast<unsigned char**>(game::base + rva_weapon_assets + index * 8);
            if (asset && readable(asset, sizeof(WeaponAsset)))
                if (const uint64_t dn = reinterpret_cast<WeaponAsset*>(asset)->displayName & hash_mask)
                    if (const char* t = reinterpret_cast<const char* (*)(uint64_t)>(game::base + 0xa8eea90)(dn))
                        display = t;
            fputs("{\n  \"name\": ", f);
            json_string(f, name);
            fputc(',', f);
            if (!display.empty())
                fprintf(f, " // %s", display.c_str());
            fprintf(f, "\n  \"index\": %u,", index);
            fputs("\n  \"completeDef\": {", f);
            json_fields(f, reinterpret_cast<const unsigned char*>(cd), weapon_complete_def_names,
                        std::size(weapon_complete_def_names));
            fputs("\n  },\n  \"tunables\": {", f);
            json_fields(f, wd, weapon_tunables_names, std::size(weapon_tunables_names));
            fputs("\n  },\n  \"tunablesUnnamed\": {", f);
            bool first = true;
            for (uint32_t off = 0; off + 4 <= sizeof(WeaponTunables); off += 4)
            {
                const uint32_t v = *reinterpret_cast<const uint32_t*>(wd + off);
                if (!v || std::any_of(std::begin(weapon_tunables_names), std::end(weapon_tunables_names),
                                      [&](const weapon_field_name& n) { return off >= n.offset && off < n.offset + n.size; }))
                    continue;
                float fv;
                memcpy(&fv, &v, 4);
                fprintf(f, "%s\n    \"%04x\": ", first ? "" : ",", off);
                if (fabsf(fv) >= 1e-3f && fabsf(fv) <= 1e6f)
                    json_float(f, fv);
                else
                    fprintf(f, "%d", static_cast<int>(v));
                first = false;
            }
            fputs("\n  }\n}\n", f);
            fclose(f);
            json_written(path);
            return true;
        }
    }

    void weapon_json()
    {
        const std::vector<uint32_t> defs = chosen_defs("weaponJson");
        if (defs.empty())
            return;
        build_ranges();
        CreateDirectoryA((std::string(game::dir) + "\\" + json_dir).c_str(), nullptr);
        std::unordered_set<std::string> used;
        int written = 0;
        for (const uint32_t i : defs)
        {
            auto* cd = *reinterpret_cast<WeaponCompleteDef**>(game::base + rva_weapon_defs + i * 8);
            if (!cd || !readable(cd, sizeof(WeaponCompleteDef)) ||
                owner(reinterpret_cast<uint64_t>(cd->tunables)) != type_weapon_tunables ||
                !readable(cd->tunables, sizeof(WeaponTunables)))
                continue; // past the table's end, or not a weapon definition
            // The weapon's name as a file name; a variant sharing it gets its index too.
            char name[string_max + 1];
            std::string file = string_at(reinterpret_cast<uint64_t>(cd->name), name) ? name : "def";
            for (char& c : file)
                if (!isalnum(static_cast<unsigned char>(c)) && c != '_' && c != '-' && c != '.')
                    c = '_';
            if (!used.insert(file).second)
                file += "_" + std::to_string(i);
            written += json_def(i, file);
        }
        logger::write("assets: %d of %zu weapon definitions written to %s (<name>.json; the rest aren't ones)", written,
                      defs.size(), json_dir);
    }

    namespace
    {
        struct poke_t
        {
            unsigned char* p;
            uint8_t size;
            uint64_t old;
        };
        std::vector<poke_t> g_pokes;

        bool write_mem(void* dst, const void* src, size_t n)
        {
            DWORD old = 0;
            if (!VirtualProtect(dst, n, PAGE_READWRITE, &old))
                return false;
            memcpy(dst, src, n);
            DWORD unused = 0;
            VirtualProtect(dst, n, old, &unused);
            return true;
        }

        const weapon_field_name* find_field(const weapon_field_name* table, size_t n, const std::string& name)
        {
            for (size_t i = 0; i < n; i++)
                if (!_stricmp(table[i].name, name.c_str()))
                    return &table[i];
            return nullptr;
        }

        // A field element's value as text, by its kind (weapon_field_name) and width.
        std::string field_text(const unsigned char* p, char kind, uint8_t width)
        {
            char text[96];
            uint64_t raw = 0;
            memcpy(&raw, p, width);
            if (kind == 'f' && width == 4)
            {
                float f;
                memcpy(&f, p, 4);
                sprintf_s(text, "%g", f);
            }
            else if (kind == 'h')
                sprintf_s(text, "%016llx", static_cast<unsigned long long>(raw & hash_mask));
            else if (kind == 'u')
                sprintf_s(text, "%llu", static_cast<unsigned long long>(raw));
            else if (kind == 'i')
            {
                const long long v = width == 1 ? static_cast<int8_t>(raw) : width == 2 ? static_cast<int16_t>(raw)
                                    : width == 4 ? static_cast<int32_t>(raw) : static_cast<long long>(raw);
                sprintf_s(text, "%lld", v);
            }
            else
            {
                // A raw 4-byte slot: every reading.
                const uint32_t v = static_cast<uint32_t>(raw);
                float f;
                memcpy(&f, &v, 4);
                sprintf_s(text, "%d / %gf / 0x%08x", static_cast<int>(v), f, v);
            }
            return text;
        }


        // The game's list of a weapon's attachments (0x4683d10, read only): the clip reader (0x4667ead) calls it with
        // the slot order at 0xb4eda90 and reads the WeaponAttachment of each entry. alt picks the underbarrel's
        // attachments (the byte at weapon+0x70 in the game's call; not in the weapon map's copy, so 0 here).
        struct attachment_ref
        {
            WeaponAttachment* attachment;
            void* extra;
            uint8_t slot;
        };
        static_assert(sizeof(attachment_ref) == 0x18);
        constexpr uintptr_t rva_weapon_attachments = 0x4683d10, rva_attachment_slots = 0xb4eda90;
        constexpr int attachment_slot_count = 17;

        int held_attachments(attachment_ref (&out)[attachment_slot_count])
        {
            unsigned char* weapon = held_weapon();
            if (!weapon)
                return 0;
            using collect_t = uint8_t(__fastcall*)(void* weapon, uint8_t alt, attachment_ref* out, int mode, int count,
                                                   const uint8_t* slots, bool, bool);
            const auto collect = reinterpret_cast<collect_t>(game::base + rva_weapon_attachments);
            __try
            {
                return collect(weapon, 0, out, 0, attachment_slot_count,
                               reinterpret_cast<const uint8_t*>(game::base + rva_attachment_slots), false, false);
            }
            __except (EXCEPTION_EXECUTE_HANDLER)
            {
                return 0;
            }
        }
    }

    // One 4-byte value of the held weapon's WeaponTunables (or, with "cd:", its WeaponCompleteDef; "att<i>:", its ith
    // attachment; "ammo<i>:", that attachment's ammoOverride) changed, to see in game what a field does. The tunables
    // and attachment assets are shared by every weapon that uses them (variants too).
    void weapon_poke()
    {
        if (cmd_argc() == 2 && !_stricmp(cmd_argv(1), "reset"))
        {
            for (auto it = g_pokes.rbegin(); it != g_pokes.rend(); ++it)
                write_mem(it->p, &it->old, it->size);
            logger::write("assets: %zu weapon values put back", g_pokes.size());
            g_pokes.clear();
            return;
        }
        if (cmd_argc() < 2 || cmd_argc() > 3)
        {
            logger::write("assets: usage: weaponPoke [cd: | att<i>: | ammo<i>:]<field name | name[i] | hex offset> "
                          "[<int> | <float>[f] | 0x<hex>] (no value: show it) | weaponPoke att | weaponPoke reset");
            return;
        }
        build_ranges();
        const int index = held_def_index();
        auto* cd = index >= 0 ? *reinterpret_cast<WeaponCompleteDef**>(game::base + rva_weapon_defs + index * 8) : nullptr;
        if (!cd || owner(reinterpret_cast<uint64_t>(cd->tunables)) != type_weapon_tunables)
        {
            logger::write("assets: no held weapon (in a match only)");
            return;
        }
        const char* weapon_name = cd->name && readable(cd->name, 1) ? reinterpret_cast<const char*>(cd->name) : "?";
        attachment_ref atts[attachment_slot_count]{};
        const int att_count = held_attachments(atts);
        const char* arg = cmd_argv(1);

        if (!_stricmp(arg, "att"))
        {
            logger::write("assets: %s: %d attachments (tunables clipSize %d)", weapon_name, att_count,
                          cd->tunables->clipSize);
            for (int i = 0; i < att_count; i++)
            {
                WeaponAttachment* a = atts[i].attachment;
                if (!a || !readable(a, sizeof(WeaponAttachment)))
                {
                    logger::write("assets:   att%d slot %2u %p (not readable)", i, atts[i].slot, a);
                    continue;
                }
                const auto* ammo = static_cast<const unsigned char*>(a->ammoOverride);
                char clip[48] = "-";
                if (ammo && readable(ammo, 12))
                    sprintf_s(clip, "%p (clip %d)", ammo, *reinterpret_cast<const int32_t*>(ammo + 8));
                logger::write("assets:   att%d slot %2u %016llx  ammoOverride %s  clipScale %g", i, atts[i].slot,
                              static_cast<unsigned long long>(a->nameHash & hash_mask), clip, a->clipScale);
            }
            return;
        }

        // Where the offset points: the tunables, the definition, an attachment or its ammoOverride.
        unsigned char* base = reinterpret_cast<unsigned char*>(cd->tunables);
        uint32_t size = sizeof(WeaponTunables);
        char what[32] = "tunables";
        const char* off_text = arg;
        if (!_strnicmp(arg, "cd:", 3))
        {
            base = reinterpret_cast<unsigned char*>(cd);
            size = sizeof(WeaponCompleteDef);
            strcpy_s(what, "cd");
            off_text = arg + 3;
        }
        else if (!_strnicmp(arg, "t:", 2) || !_strnicmp(arg, "tl:", 3))
        {
            // The animation package's timings (u16 ms by byte offset, AnimPackage.timings): t: animPackages[0]'s, tl:
            // animPackages[1]'s (the other hand). Shared by every weapon using that package.
            const bool left = !_strnicmp(arg, "tl:", 3);
            const auto* pkg = cd->animPackages[left ? 1 : 0];
            base = pkg && readable(pkg, sizeof(AnimPackage)) ? static_cast<unsigned char*>(pkg->timings) : nullptr;
            size = 0x628;
            strcpy_s(what, left ? "timings[1]" : "timings");
            off_text = arg + (left ? 3 : 2);
            if (!base)
            {
                logger::write("assets: %s has no animPackages[%d] timings", weapon_name, left ? 1 : 0);
                return;
            }
        }
        else if (!_strnicmp(arg, "att", 3) || !_strnicmp(arg, "ammo", 4))
        {
            const bool ammo = !_strnicmp(arg, "ammo", 4);
            char* end = nullptr;
            const unsigned long i = strtoul(arg + (ammo ? 4 : 3), &end, 10);
            if (end == arg + (ammo ? 4 : 3) || *end != ':' || static_cast<int>(i) >= att_count)
            {
                logger::write("assets: %s has %d attachments (weaponPoke att lists them): att0: .. att%d:", weapon_name,
                              att_count, att_count - 1);
                return;
            }
            WeaponAttachment* a = atts[i].attachment;
            base = reinterpret_cast<unsigned char*>(a);
            size = sizeof(WeaponAttachment);
            sprintf_s(what, "att%lu", i);
            if (ammo)
            {
                // Its size isn't known: the clip reader reads only +8.
                base = static_cast<unsigned char*>(a->ammoOverride);
                size = 0x40;
                sprintf_s(what, "ammo%lu", i);
            }
            off_text = end + 1;
        }
        // A field by name (the chosen part's fields: tunables, then the definition's when the tunables have no such
        // field; att<i>: the attachment's), name[i] for an element of an array field, or a hex offset (a 4-byte slot).
        const weapon_field_name* table = weapon_tunables_names;
        size_t table_n = std::size(weapon_tunables_names);
        if (!strcmp(what, "cd"))
            table = weapon_complete_def_names, table_n = std::size(weapon_complete_def_names);
        else if (!strncmp(what, "att", 3))
            table = weapon_attachment_names, table_n = std::size(weapon_attachment_names);
        else if (!strncmp(what, "ammo", 4) || !strncmp(what, "timings", 7))
            table = nullptr, table_n = 0;
        std::string key = off_text;
        int element = 0;
        if (const size_t lb = key.find('['); lb != std::string::npos)
        {
            element = atoi(key.c_str() + lb + 1);
            key.resize(lb);
        }
        const weapon_field_name* field = table ? find_field(table, table_n, key) : nullptr;
        if (!field && !strcmp(what, "tunables"))
            if ((field = find_field(weapon_complete_def_names, std::size(weapon_complete_def_names), key)))
            {
                base = reinterpret_cast<unsigned char*>(cd);
                size = sizeof(WeaponCompleteDef);
                strcpy_s(what, "cd");
            }
        uint32_t off = 0;
        uint8_t width = 4;
        char kind = 0; // 0: a raw slot
        std::string label;
        if (field)
        {
            const uint32_t count = field->size / field->element;
            if (element < 0 || static_cast<uint32_t>(element) >= count)
            {
                logger::write("assets: %s has %u elements (%s[0] .. %s[%u])", field->name, count, field->name, field->name, count - 1);
                return;
            }
            off = field->offset + element * field->element;
            width = field->element;
            kind = field->kind;
            label = field->name;
            if (count > 1)
                label += "[" + std::to_string(element) + "]";
        }
        else
        {
            char* end = nullptr;
            const char* hex = !_strnicmp(off_text, "0x", 2) ? off_text + 2 : off_text;
            off = strtoul(hex, &end, 16);
            if (end == hex || *end)
            {
                logger::write("assets: %s has no field %s (weaponJson lists the names), and it isn't a hex offset", what,
                              off_text);
                return;
            }
            if (!strncmp(what, "timings", 7))
            {
                // u16 values: 2-byte slots.
                width = 2;
                kind = 'u';
                if (off % 2)
                {
                    logger::write("assets: timings offset 0x%x isn't a 2-byte slot", off);
                    return;
                }
            }
            else if (off % 4)
            {
                logger::write("assets: offset 0x%x isn't a 4-byte slot (use a field name for smaller fields)", off);
                return;
            }
        }
        if (!base || off + width > size || !readable(base + off, width))
        {
            logger::write("assets: 0x%x isn't inside %s (0x%x bytes)", off, what, size);
            return;
        }
        unsigned char* p = base + off;
        char where[64];
        sprintf_s(where, "%s+0x%x", what, off);
        const std::string shown = label.empty() ? std::string(where) : label + " (" + where + ")";
        if (cmd_argc() == 2)
        {
            logger::write("assets: %s %s = %s", weapon_name, shown.c_str(), field_text(p, kind, width).c_str());
            return;
        }
        if (kind == 's' || kind == 'p')
        {
            logger::write("assets: %s is a %s; weaponPoke writes numbers and hashes only", shown.c_str(),
                          kind == 's' ? "string" : "pointer");
            return;
        }
        // The value, by the field's kind: floats and hashes need no suffix / prefix; a raw slot keeps the old rules.
        const char* text = cmd_argv(2);
        const size_t len = strlen(text);
        uint64_t value = 0;
        if (kind == 'f' || (!kind && len && (text[len - 1] == 'f' || text[len - 1] == 'F' || strchr(text, '.'))))
        {
            const float f = strtof(text, nullptr);
            memcpy(&value, &f, 4);
            width = 4;
        }
        else if (kind == 'h')
        {
            uint64_t cur = 0;
            memcpy(&cur, p, 8);
            value = (strtoull(!_strnicmp(text, "0x", 2) ? text + 2 : text, nullptr, 16) & hash_mask) | (cur & ~hash_mask);
        }
        else if (!_strnicmp(text, "0x", 2))
            value = strtoull(text + 2, nullptr, 16);
        else
            value = static_cast<uint64_t>(strtoll(text, nullptr, 10));
        uint64_t old = 0;
        memcpy(&old, p, width);
        const std::string before = field_text(p, kind, width);
        if (!write_mem(p, &value, width))
        {
            logger::write("assets: %p not writable", p);
            return;
        }
        g_pokes.push_back({p, width, old});
        logger::write("assets: %s %s: %s -> %s (weaponPoke reset puts it back)", weapon_name, shown.c_str(), before.c_str(),
                      field_text(p, kind, width).c_str());
    }

    namespace
    {
        // The game's own weapon giving, as the giveweapon / givemaxammo / setweaponammoclip / switchtoweapon script
        // methods do it (handlers 0x73a3bd0, 0x73a38e0, 0x739e2c0, 0x73a6780) without a script calling them. A weapon is
        // the 0x38-byte struct those take (index in bits 10-20 of +8, attachments in bitfields).
        constexpr uintptr_t rva_entities = 0xfa767f8; // gentity array pointer, 0x7c8 each; the client at +0x170
        constexpr size_t entity_size = 0x7c8;

        struct weapon_t
        {
            alignas(8) unsigned char data[0x38];
        };

        using parse_weapon_t = bool(__fastcall*)(const char* name, weapon_t* out);
        using give_weapon_t = bool(__fastcall*)(void* client, void* ctx, const weapon_t* w, bool, bool alt, bool, bool, bool);
        using finish_give_t = void(__fastcall*)(void* client, const weapon_t* w, bool alt, bool had);
        using switch_weapon_t = void(__fastcall*)(int client_num, const weapon_t* w);
        using weapon_map_t = void*(__fastcall*)();
        using find_weapon_t = int(__fastcall*)(void* map, void* client, const weapon_t* w);
        using max_stock_t = int(__fastcall*)(void* map, void* client, const weapon_t* w, bool alt, const weapon_t* none,
                                             const void* table);
        using stock_t = int(__fastcall*)(void* client, const weapon_t* w, bool alt);
        using add_stock_t = void(__fastcall*)(void* client, const weapon_t* w, bool alt, int amount, bool);
        using clip_key_t = void*(__fastcall*)(void* out, const weapon_t* w, bool alt);
        using clip_key_ok_t = bool(__fastcall*)(const void* key);
        using clip_calc_t = void(__fastcall*)(void* calc);
        using clip_calc_arg_t = void(__fastcall*)(void* calc, const void* arg);
        using clip_max_t = int(__fastcall*)(int, void* calc);
        using set_clip_t = void(__fastcall*)(void* map, void* client, const void* key, const weapon_t* w, bool alt,
                                             bool left, int amount);
        using dual_wield_t = bool(__fastcall*)(const weapon_t* w);

        template <typename T>
        T game_fn(uintptr_t rva)
        {
            return reinterpret_cast<T>(game::base + rva);
        }

        // Player 0's client (gclient), or null outside a match.
        void* player_client()
        {
            unsigned char* entities = *reinterpret_cast<unsigned char**>(game::base + rva_entities);
            if (!entities || !readable(entities, entity_size))
                return nullptr;
            void* client = *reinterpret_cast<void**>(entities + 0x170);
            return client && readable(client, 0x3000) ? client : nullptr;
        }

        // The weapon in the client's ith inventory slot (15 of them, map indices at +0x7d0), or null if empty.
        const weapon_t* inventory_weapon(void* client, int i)
        {
            const uint16_t index = *reinterpret_cast<uint16_t*>(static_cast<unsigned char*>(client) + 0x7d0 + i * 2);
            unsigned char* map = static_cast<unsigned char*>(game_fn<weapon_map_t>(0x75a28f0)());
            unsigned char* entries = map ? *reinterpret_cast<unsigned char**>(map + 8) : nullptr;
            if (!index || !entries)
                return nullptr;
            const auto* w = reinterpret_cast<const weapon_t*>(entries + index * 64 + 8);
            return (*reinterpret_cast<const uint32_t*>(w->data + 8) >> 10) & 0x7ff ? w : nullptr;
        }

        // Fills the weapon's reserve (givemaxammo) and its clip (setweaponammoclip with the most it holds).
        bool fill_ammo(void* client, const weapon_t* w, bool alt)
        {
            __try
            {
                void* map = game_fn<weapon_map_t>(0x75a28f0)();
                const int most = game_fn<max_stock_t>(0x4627eb0)(map, client, w, alt,
                                                                reinterpret_cast<const weapon_t*>(game::base + 0xb48b120),
                                                                game::base + 0xcca9a50);
                const int now = game_fn<stock_t>(0x41bf380)(client, w, alt);
                if (most > now)
                    game_fn<add_stock_t>(0x73e7c50)(client, w, alt, most - now, false);

                alignas(16) unsigned char key_out[0x40];
                alignas(16) unsigned char key[0x40];
                memcpy(key, game_fn<clip_key_t>(0x4627d30)(key_out, w, alt), sizeof(key));
                if (!game_fn<clip_key_ok_t>(0x4629500)(key))
                    return true; // no clip (a melee weapon, equipment)
                alignas(16) unsigned char calc[0x400]{};
                const bool alt_arg = alt;
                game_fn<clip_calc_t>(0x4786180)(calc);
                game_fn<clip_calc_arg_t>(0x478e100)(calc, w);
                game_fn<clip_calc_arg_t>(0x478df50)(calc, &alt_arg);
                game_fn<clip_calc_arg_t>(0x478e090)(calc, static_cast<unsigned char*>(client) + 0x2904);
                const int clip = game_fn<clip_max_t>(0x4786650)(0, calc);
                game_fn<set_clip_t>(0x4629630)(map, client, key, w, alt, false, clip);
                if (game_fn<dual_wield_t>(0x46b4900)(w))
                    game_fn<set_clip_t>(0x4629630)(map, client, key, w, alt, true, clip);
                return true;
            }
            __except (EXCEPTION_EXECUTE_HANDLER)
            {
                return false;
            }
        }

        // 1 given, 0 the game refused (not a weapon it gives, inventory full), -1 it faulted.
        int give_one(void* client, const weapon_t* w, bool alt, bool select)
        {
            __try
            {
                void* map = game_fn<weapon_map_t>(0x75a28f0)();
                const bool had = game_fn<find_weapon_t>(0x45b8a90)(map, client, w) >= 0;
                if (!game_fn<give_weapon_t>(0x759d0e0)(client, nullptr, w, false, alt, false, false, false))
                    return 0;
                game_fn<finish_give_t>(0x73ea1a0)(client, w, alt, had);
                if (select)
                    game_fn<switch_weapon_t>(0x759f4f0)(0, w);
                return 1;
            }
            __except (EXCEPTION_EXECUTE_HANDLER)
            {
                return -1;
            }
        }

        bool parse_weapon(const char* name, weapon_t* w)
        {
            memset(w, 0, sizeof(*w));
            __try
            {
                return game_fn<parse_weapon_t>(0x46458f0)(name, w) && ((*reinterpret_cast<uint32_t*>(w->data + 8) >> 10) & 0x7ff);
            }
            __except (EXCEPTION_EXECUTE_HANDLER)
            {
                return false;
            }
        }
    }

    // give <weapon>: gives player 0 the weapon (a name as giveweapon takes it, attachments too: "sat_ar_hawk"), fills
    // its ammo and switches to it. give ammo: fills every weapon held. give all: every gun (sat_ classes 1-6) until
    // the inventory (15 slots) is full.
    void give()
    {
        if (cmd_argc() != 2)
        {
            logger::write("assets: usage: give <weapon name> | give ammo | give all");
            return;
        }
        void* client = player_client();
        if (!client)
        {
            logger::write("assets: give: no player (in a match only)");
            return;
        }
        const char* arg = cmd_argv(1);
        if (!_stricmp(arg, "ammo"))
        {
            int filled = 0;
            for (int i = 0; i < 15; i++)
                if (const weapon_t* w = inventory_weapon(client, i))
                    filled += fill_ammo(client, w, false);
            logger::write("assets: give ammo: %d weapons filled", filled);
            return;
        }
        if (!_stricmp(arg, "all"))
        {
            int given = 0, refused = 0;
            std::unordered_set<std::string> seen;
            for (uint32_t i = 0; i < weapon_def_count; i++)
            {
                auto* cd = *reinterpret_cast<WeaponCompleteDef**>(game::base + rva_weapon_defs + i * 8);
                char name[string_max + 1];
                if (!cd || !readable(cd, sizeof(WeaponCompleteDef)) || cd->weapClass < 1 || cd->weapClass > 6 ||
                    !string_at(reinterpret_cast<uint64_t>(cd->name), name) || strncmp(name, "sat_", 4) ||
                    strstr(name, "exotic") || !seen.insert(name).second)
                    continue;
                weapon_t w;
                if (!parse_weapon(name, &w))
                    continue;
                const int r = give_one(client, &w, false, false);
                if (r < 0)
                {
                    logger::write("assets: give all: %s faulted, stopped", name);
                    break;
                }
                if (r == 0 && ++refused >= 3)
                    break; // inventory full
                if (r > 0)
                {
                    fill_ammo(client, &w, false);
                    given++;
                }
            }
            logger::write("assets: give all: %d guns given (the inventory holds 15)", given);
            return;
        }
        // A definition index (weaponJson writes it as "index"), a name the game parses, or a definition's exact name.
        weapon_t w{};
        char* end = nullptr;
        const unsigned long index = strtoul(arg, &end, 0);
        const auto def_name = [](uint32_t i, char (&out)[string_max + 1]) {
            auto* cd = *reinterpret_cast<WeaponCompleteDef**>(game::base + rva_weapon_defs + i * 8);
            return cd && readable(cd, sizeof(WeaponCompleteDef)) &&
                   owner(reinterpret_cast<uint64_t>(cd->tunables)) == type_weapon_tunables &&
                   string_at(reinterpret_cast<uint64_t>(cd->name), out);
        };
        const auto by_index = [&](uint32_t i) {
            *reinterpret_cast<uint32_t*>(w.data + 8) = i << 10;
        };
        build_ranges();
        char name[string_max + 1];
        if (end != arg && !*end)
        {
            if (index == 0 || index >= weapon_def_count || !def_name(index, name))
            {
                logger::write("assets: give: %s isn't a weapon definition index", arg);
                return;
            }
            by_index(index);
            arg = name;
        }
        else if (!parse_weapon(arg, &w))
        {
            uint32_t found = 0;
            for (uint32_t i = 1; i < weapon_def_count && !found; i++)
                if (def_name(i, name) && !_stricmp(name, arg))
                    found = i;
            if (!found)
            {
                // Not loaded under that name: the definitions whose names contain it, to pick one by index.
                int shown = 0;
                for (uint32_t i = 1; i < weapon_def_count && shown < 15; i++)
                    if (def_name(i, name) && strstr(name, arg))
                        logger::write("assets:   %4u %s", i, name), shown++;
                logger::write("assets: give: no weapon named %s%s", arg,
                              shown ? "; the ones above contain it (give <index>)" : " loaded");
                return;
            }
            by_index(found);
        }
        const bool alt = !_strnicmp(arg, "alt_", 4);
        const int r = give_one(client, &w, alt, true);
        if (r > 0)
            fill_ammo(client, &w, alt);
        logger::write("assets: give %s: %s", arg, r > 0 ? "given" : r == 0 ? "refused (inventory full?)" : "faulted");
    }

    namespace
    {
        // takeweapon's (0x73a6ba0) take: (client, weapon) removes it from the client's inventory.
        using take_weapon_t = void(__fastcall*)(void* client, const weapon_t* w);
        constexpr size_t client_held_weapon = 0xbe8; // playerState's held weapon: a weapon map handle (word)

        // "name (Display name)" of a weapon struct, from its definition and the weapon asset's display name (+0x40).
        std::string weapon_label(const weapon_t* w)
        {
            const uint32_t def_index = (*reinterpret_cast<const uint32_t*>(w->data + 8) >> 10) & 0x7ff;
            char name[string_max + 1] = "?";
            auto* cd = def_index ? *reinterpret_cast<WeaponCompleteDef**>(game::base + rva_weapon_defs + def_index * 8) : nullptr;
            if (cd && readable(cd, sizeof(WeaponCompleteDef)))
                string_at(reinterpret_cast<uint64_t>(cd->name), name);
            std::string label = name;
            auto* asset = def_index ? *reinterpret_cast<unsigned char**>(game::base + rva_weapon_assets + def_index * 8) : nullptr;
            if (asset && readable(asset, sizeof(WeaponAsset)))
                if (const uint64_t dn = *reinterpret_cast<uint64_t*>(asset + 0x40) & hash_mask)
                    if (const char* t = reinterpret_cast<const char* (*)(uint64_t)>(game::base + 0xa8eea90)(dn))
                        label += std::string(" (") + t + ")";
            return label;
        }

        // The definition's internal name of a weapon struct, or "".
        std::string weapon_def_name(const weapon_t* w)
        {
            const uint32_t def_index = (*reinterpret_cast<const uint32_t*>(w->data + 8) >> 10) & 0x7ff;
            auto* cd = def_index ? *reinterpret_cast<WeaponCompleteDef**>(game::base + rva_weapon_defs + def_index * 8) : nullptr;
            char name[string_max + 1];
            return cd && readable(cd, sizeof(WeaponCompleteDef)) && string_at(reinterpret_cast<uint64_t>(cd->name), name)
                       ? std::string(name)
                       : std::string();
        }

        // The weapon the client holds (from the weapon map), or null.
        const weapon_t* held_weapon(void* client)
        {
            const uint16_t index = *reinterpret_cast<uint16_t*>(static_cast<unsigned char*>(client) + client_held_weapon);
            unsigned char* map = static_cast<unsigned char*>(game_fn<weapon_map_t>(0x75a28f0)());
            unsigned char* entries = map ? *reinterpret_cast<unsigned char**>(map + 8) : nullptr;
            if (!index || !entries || !readable(entries + index * 64, 64))
                return nullptr;
            const auto* w = reinterpret_cast<const weapon_t*>(entries + index * 64 + 8);
            return (*reinterpret_cast<const uint32_t*>(w->data + 8) >> 10) & 0x7ff ? w : nullptr;
        }

        bool same_weapon(const weapon_t* a, const weapon_t* b)
        {
            return a && b && !memcmp(a->data, b->data, sizeof(a->data));
        }

        // 1 taken, 0 still held afterwards, -1 it faulted.
        int take_one(void* client, const weapon_t* w)
        {
            __try
            {
                game_fn<take_weapon_t>(0x75a1000)(client, w);
                void* map = game_fn<weapon_map_t>(0x75a28f0)();
                return game_fn<find_weapon_t>(0x45b8a90)(map, client, w) >= 0 ? 0 : 1;
            }
            __except (EXCEPTION_EXECUTE_HANDLER)
            {
                return -1;
            }
        }

        void switch_to(const weapon_t* w)
        {
            __try
            {
                game_fn<switch_weapon_t>(0x759f4f0)(0, w);
            }
            __except (EXCEPTION_EXECUTE_HANDLER)
            {
            }
        }
    }

    // take: lists player 0's inventory (slot, name, display name; * marks the held weapon). take current: takes the
    // held weapon; take <name>: the inventory weapon with that definition name (else the weapon the name parses to,
    // attachments included); take <slot>: inventory slot 0-14. Taking the held weapon switches to the next one left.
    void take()
    {
        void* client = player_client();
        if (!client)
        {
            logger::write("assets: take: no player (in a match only)");
            return;
        }
        const weapon_t* held = held_weapon(client);
        if (cmd_argc() < 2)
        {
            int n = 0;
            for (int i = 0; i < 15; i++)
                if (const weapon_t* w = inventory_weapon(client, i))
                {
                    logger::write("assets:   %c%2d %s", same_weapon(w, held) ? '*' : ' ', i, weapon_label(w).c_str());
                    n++;
                }
            logger::write("assets: take: %d weapons (take current | <name> | <slot>)", n);
            return;
        }
        const char* arg = cmd_argv(1);
        weapon_t w{};
        bool found = false;
        char* end = nullptr;
        const unsigned long slot = strtoul(arg, &end, 10);
        if (!_stricmp(arg, "current"))
        {
            if (!held)
            {
                logger::write("assets: take current: no weapon held");
                return;
            }
            w = *held;
            found = true;
        }
        else if (end != arg && !*end)
        {
            const weapon_t* s = slot < 15 ? inventory_weapon(client, static_cast<int>(slot)) : nullptr;
            if (!s)
            {
                logger::write("assets: take: slot %s is empty (slots 0-14; take lists them)", arg);
                return;
            }
            w = *s;
            found = true;
        }
        else
        {
            for (int i = 0; i < 15 && !found; i++)
                if (const weapon_t* s = inventory_weapon(client, i))
                    if (!_stricmp(weapon_def_name(s).c_str(), arg))
                        w = *s, found = true;
            if (!found && parse_weapon(arg, &w))
                found = true;
            if (!found)
            {
                logger::write("assets: take: no weapon %s held (take lists them)", arg);
                return;
            }
        }
        const bool was_held = same_weapon(&w, held);
        const std::string label = weapon_label(&w);
        const int r = take_one(client, &w);
        logger::write("assets: take %s: %s", label.c_str(),
                      r > 0 ? "taken" : r == 0 ? "not taken (not in the inventory?)" : "faulted");
        if (r > 0 && was_held)
        {
            for (int i = 0; i < 15; i++)
                if (const weapon_t* next = inventory_weapon(client, i))
                {
                    const weapon_t copy = *next;
                    switch_to(&copy);
                    logger::write("assets: take: switched to %s", weapon_label(&copy).c_str());
                    break;
                }
        }
    }

    namespace
    {
        // Weapon registration (0x46470e0): returns the weapon of that name, registering its asset first if it isn't
        // yet (the next index, 0xed3e1c0 / 0xed40a60 filled, the callback run with the index). The server's call
        // (0x75a0880) passes the callback 0x73eb180 and the game interface 0xcca9a50; the client mirrors it by name.
        using register_weapon_t = weapon_t*(__fastcall*)(weapon_t* out, const char* name, void(__fastcall* callback)(uint32_t),
                                                         const void* game);
        constexpr uint32_t weapon_table_size = 0x514; // 0xed3e1c0 entries

        // 1 registered (or already was), 0 not, -1 it faulted.
        int register_weapon(const char* name, uint32_t& index)
        {
            __try
            {
                weapon_t out{};
                const weapon_t* w = game_fn<register_weapon_t>(0x46470e0)(
                    &out, name, reinterpret_cast<void(__fastcall*)(uint32_t)>(game::base + 0x73eb180),
                    game::base + 0xcca9a50);
                index = w ? (*reinterpret_cast<const uint32_t*>(w->data + 8) >> 10) & 0x7ff : 0;
                return index != 0;
            }
            __except (EXCEPTION_EXECUTE_HANDLER)
            {
                return -1;
            }
        }
    }

    // weaponPrecache: registers every weapon asset loaded (the weapon pool, type 0x39) that the match hasn't, the way
    // the server does for the ones it uses, so give / weaponPoke / weaponJson can reach them. Assets that aren't in
    // the pool (their fastfile isn't loaded) can't be.
    void weapon_precache()
    {
        if (!player_client())
        {
            logger::write("assets: weaponPrecache: in a match only (the server registers weapons)");
            return;
        }
        build_ranges();
        std::unordered_set<uint64_t> registered;
        for (uint32_t i = 1; i < weapon_table_size; i++)
            if (const uint64_t a = *reinterpret_cast<uint64_t*>(game::base + rva_weapon_assets + i * 8))
                registered.insert(a);
        const pool_t pl = pool(type_weapon);
        int added = 0, failed = 0, unnamed = 0;
        for (uint32_t i = 0; i < pl.used; i++)
        {
            unsigned char* asset = pl.base + static_cast<size_t>(i) * pl.entry_size;
            if (!readable(asset, pl.entry_size) || !hash_of(asset) || registered.count(reinterpret_cast<uint64_t>(asset)))
                continue;
            auto* cd = reinterpret_cast<WeaponAsset*>(asset)->completeDef;
            char name[string_max + 1];
            if (!cd || !readable(cd, sizeof(WeaponCompleteDef)) || !string_at(reinterpret_cast<uint64_t>(cd->name), name))
            {
                unnamed++;
                continue;
            }
            if (*reinterpret_cast<uint32_t*>(game::base + rva_weapon_count) + 1 >= weapon_table_size)
            {
                logger::write("assets: weaponPrecache: the weapon table is full (0x%x)", weapon_table_size);
                break;
            }
            uint32_t index = 0;
            const int r = register_weapon(name, index);
            if (r < 0)
            {
                logger::write("assets: weaponPrecache: %s faulted, stopped", name);
                break;
            }
            if (r > 0)
            {
                logger::write("assets:   %4u %s", index, name);
                added++;
            }
            else
                failed++;
        }
        logger::write("assets: weaponPrecache: %d registered, %d refused, %d without a name; %u weapons now (%u in the "
                      "pool, %zu were registered)", added, failed, unnamed,
                      *reinterpret_cast<uint32_t*>(game::base + rva_weapon_count), pl.used, registered.size());
    }

    namespace
    {
    // Every slot in the game's writable memory holding value, but this thread's stack (the command's own copies).
    std::vector<uint64_t*> find_everywhere(uint64_t value, size_t max_refs, uint64_t& scanned)
    {
        std::vector<uint64_t*> found(max_refs);
        size_t n = 0;
        scanned = 0;
        ULONG_PTR stack_lo = 0, stack_hi = 0;
        GetCurrentThreadStackLimits(&stack_lo, &stack_hi);
        MEMORY_BASIC_INFORMATION mbi{};
        for (unsigned char* p = reinterpret_cast<unsigned char*>(0x10000);
             n < max_refs && VirtualQuery(p, &mbi, sizeof(mbi)); p = static_cast<unsigned char*>(mbi.BaseAddress) + mbi.RegionSize)
        {
            const DWORD writable = PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY;
            if (mbi.State != MEM_COMMIT || !(mbi.Protect & writable) || (mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS)))
                continue;
            const uint64_t base = reinterpret_cast<uint64_t>(mbi.BaseAddress);
            if (base >= stack_lo && base < stack_hi)
                continue;
            auto* lo = static_cast<const uint64_t*>(mbi.BaseAddress);
            n += scan_region(lo, lo + mbi.RegionSize / 8, value, found.data() + n, max_refs - n);
            scanned += mbi.RegionSize;
        }
        found.resize(n);
        return found;
    }
    }

    // Every place in the game's writable memory that holds a pointer to the xmodel: which asset (and field) or weapon
    // definition it is in, or its address and the 8 qwords around it, to find the copies the renderer draws from.
    void model_refs()
    {
        if (cmd_argc() != 2)
        {
            logger::write("assets: usage: modelRefs <xmodel>");
            return;
        }
        build_ranges();
        unsigned char* model = find(type_xmodel, cmd_argv(1));
        if (!model)
        {
            logger::write("assets: xmodel %s not loaded", cmd_argv(1));
            return;
        }
        constexpr size_t max_refs = 200;
        uint64_t scanned = 0;
        const std::vector<uint64_t*> found = find_everywhere(reinterpret_cast<uint64_t>(model), max_refs, scanned);
        const size_t n = found.size();
        logger::write("assets: xmodel %016llx (%p): %zu references in %llu MB of writable memory%s",
                      static_cast<unsigned long long>(hash_of(model)), model, n,
                      static_cast<unsigned long long>(scanned >> 20), n == max_refs ? " (stopped at the limit)" : "");
        for (size_t i = 0; i < n; i++)
        {
            const uint64_t a = reinterpret_cast<uint64_t>(found[i]);
            // In an asset: its type, hash and the field's offset.
            auto it = std::upper_bound(g_ranges.begin(), g_ranges.end(), a,
                                       [](uint64_t v, const range_t& r) { return v < r.lo; });
            if (it != g_ranges.begin() && a < (--it)->hi)
            {
                const uint64_t start = a - (a - it->lo) % it->entry_size;
                logger::write("assets:   %p  %s %016llx +0x%llx", found[i], type_name(it->type),
                              static_cast<unsigned long long>(hash_of(reinterpret_cast<unsigned char*>(start))),
                              static_cast<unsigned long long>(a - start));
                continue;
            }
            // In a weapon definition.
            bool in_def = false;
            for (uint32_t d = 0; d < weapon_def_count && !in_def; d++)
            {
                const uint64_t def = *reinterpret_cast<uint64_t*>(game::base + rva_weapon_defs + d * 8);
                if (def && a >= def && a < def + weapon_def_scan)
                {
                    logger::write("assets:   %p  weapon definition %u +0x%llx", found[i], d,
                                  static_cast<unsigned long long>(a - def));
                    in_def = true;
                }
            }
            if (in_def)
                continue;
            const uint64_t exe = reinterpret_cast<uint64_t>(game::base);
            MEMORY_BASIC_INFORMATION r{};
            VirtualQuery(found[i], &r, sizeof(r));
            if (r.AllocationBase == game::base)
                logger::write("assets:   %p  game image +0x%llx", found[i], static_cast<unsigned long long>(a - exe));
            else
                logger::write("assets:   %p  memory %p +0x%llx", found[i], r.AllocationBase,
                              static_cast<unsigned long long>(a - reinterpret_cast<uint64_t>(r.AllocationBase)));
            // What's around it: 4 qwords before and 4 after, asset pointers named.
            if (readable(found[i] - 4, 9 * 8))
            {
                for (int k = -4; k <= 4; k++)
                {
                    const uint64_t q = found[i][k];
                    const int ot = owner(q);
                    if (ot >= 0)
                        logger::write("assets:       %+3d  %016llx  -> %s %016llx", k * 8, static_cast<unsigned long long>(q),
                                      type_name(ot),
                                      static_cast<unsigned long long>(hash_of(reinterpret_cast<unsigned char*>(q))));
                    else
                        logger::write("assets:       %+3d  %016llx", k * 8, static_cast<unsigned long long>(q));
                }
            }
        }
    }

    void model_swap()
    {
        if (cmd_argc() == 2 && !_stricmp(cmd_argv(1), "reset"))
        {
            for (auto it = g_swaps.rbegin(); it != g_swaps.rend(); ++it)
                write_slot(it->slot, it->old);
            logger::write("assets: %zu model references put back", g_swaps.size());
            g_swaps.clear();
            return;
        }
        if (cmd_argc() != 3)
        {
            logger::write("assets: usage: modelSwap <from xmodel> <to xmodel> | modelSwap reset");
            return;
        }
        build_ranges();
        unsigned char* from = find(type_xmodel, cmd_argv(1));
        unsigned char* to = find(type_xmodel, cmd_argv(2));
        if (!from || !to)
        {
            logger::write("assets: xmodel %s not loaded", from ? cmd_argv(2) : cmd_argv(1));
            return;
        }
        const uint64_t f = reinterpret_cast<uint64_t>(from), r = reinterpret_cast<uint64_t>(to);
        int slots = 0, owners = 0;
        for (const int t : {type_weapon, type_attachment, type_blueprint})
        {
            const pool_t pl = pool(t);
            for (uint32_t i = 0; i < pl.used; i++)
            {
                unsigned char* a = pl.base + static_cast<size_t>(i) * pl.entry_size;
                int here = 0;
                each_slot(a, type_size(t), [&](uint64_t* slot, uint32_t, int, uint64_t q) {
                    if (q != f)
                        return false;
                    if (write_slot(slot, r))
                    {
                        g_swaps.push_back({slot, q});
                        here++;
                    }
                    return true;
                });
                slots += here;
                owners += here > 0;
            }
        }
        // The weapon definitions the game uses (the held weapon's models are read from these, weaponHeld): xmodels
        // at +0x3c0 (the arms), +0x418-0x428 and +0x448 in the ones seen.
        int def_slots = 0, defs = 0;
        for (uint32_t i = 0; i < weapon_def_count; i++)
        {
            unsigned char* def = *reinterpret_cast<unsigned char**>(game::base + rva_weapon_defs + i * 8);
            if (!def || !readable(def, weapon_def_scan))
                continue;
            int here = 0;
            for (uint32_t off = 0; off + 8 <= weapon_def_scan; off += 8)
            {
                uint64_t* slot = reinterpret_cast<uint64_t*>(def + off);
                if (*slot == f && write_slot(slot, r))
                {
                    g_swaps.push_back({slot, f});
                    here++;
                }
            }
            def_slots += here;
            defs += here > 0;
        }
        logger::write("assets: xmodel %016llx -> %016llx in %d places (%d weapons / attachments / blueprints) and %d "
                      "places in %d weapon definitions; switch weapons to see it",
                      static_cast<unsigned long long>(hash_of(from)), static_cast<unsigned long long>(hash_of(to)),
                      slots, owners, def_slots, defs);
    }

    // One pointer modelRefs found, made to point at another xmodel (undone by modelSwap reset). Swapping every pointer
    // at once crashed the game (exception 0x1337, 2026-10-29): the ones in the asset lookup table ({info, pointer}
    // pairs, info 0x...c0080001 with the type 8 in it) must stay.
    void model_swap_at()
    {
        if (cmd_argc() != 3)
        {
            logger::write("assets: usage: modelSwapAt <address from modelRefs> <to xmodel>");
            return;
        }
        build_ranges();
        auto* slot = reinterpret_cast<uint64_t*>(_strtoui64(cmd_argv(1), nullptr, 16));
        unsigned char* to = find(type_xmodel, cmd_argv(2));
        if (!to)
        {
            logger::write("assets: xmodel %s not loaded", cmd_argv(2));
            return;
        }
        if (reinterpret_cast<uint64_t>(slot) % 8 || !readable(slot, 8) || owner(*slot) != type_xmodel)
        {
            logger::write("assets: %p doesn't hold an xmodel pointer (run modelRefs again: addresses change)", slot);
            return;
        }
        const uint64_t old = *slot;
        if (!write_slot(slot, reinterpret_cast<uint64_t>(to)))
        {
            logger::write("assets: %p not writable", slot);
            return;
        }
        g_swaps.push_back({slot, old});
        logger::write("assets: %p: xmodel %016llx -> %016llx; switch weapons to see it", slot,
                      static_cast<unsigned long long>(hash_of(reinterpret_cast<unsigned char*>(old))),
                      static_cast<unsigned long long>(hash_of(to)));
    }
    // whatIs <address>: what holds an address (hex, 0x optional; "+<rva>" for one in the game exe): its memory block
    // and offset in it, the module and RVA when it's in one, the entity or client it falls in, and the exe globals
    // that point at most 1 MB below it - each is a way to reach it every launch, as [game + RVA] + offset.
    void what_is()
    {
        if (cmd_argc() < 2)
        {
            logger::write("whatIs: whatIs <address> (hex, or +<rva> in the game exe)");
            return;
        }
        const char* arg = cmd_argv(1);
        const bool relative = *arg == '+';
        uintptr_t a = static_cast<uintptr_t>(strtoull(arg + (relative ? 1 : 0), nullptr, 16));
        if (relative)
            a += reinterpret_cast<uintptr_t>(game::base);
        const uintptr_t base = reinterpret_cast<uintptr_t>(game::base);

        MEMORY_BASIC_INFORMATION mbi{};
        if (!VirtualQuery(reinterpret_cast<void*>(a), &mbi, sizeof(mbi)) || mbi.State != MEM_COMMIT)
        {
            logger::write("whatIs: %llx isn't mapped (heap addresses change every launch)", static_cast<unsigned long long>(a));
            return;
        }
        const uintptr_t block = reinterpret_cast<uintptr_t>(mbi.AllocationBase);
        logger::write("whatIs: %llx: block %llx (+%llx), region %llx size %llx, protect %lx, %s",
                      static_cast<unsigned long long>(a), static_cast<unsigned long long>(block),
                      static_cast<unsigned long long>(a - block), static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(mbi.BaseAddress)),
                      static_cast<unsigned long long>(mbi.RegionSize), mbi.Protect,
                      mbi.Type == MEM_IMAGE ? "image" : mbi.Type == MEM_MAPPED ? "mapped" : "private (heap)");

        HMODULE module = nullptr;
        if (mbi.Type == MEM_IMAGE &&
            GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                               reinterpret_cast<LPCWSTR>(a), &module))
        {
            char name[MAX_PATH] = {};
            GetModuleFileNameA(module, name, sizeof(name));
            const char* file = strrchr(name, '\\');
            logger::write("whatIs: in %s at RVA %llx%s", file ? file + 1 : name,
                          static_cast<unsigned long long>(a - reinterpret_cast<uintptr_t>(module)),
                          reinterpret_cast<uintptr_t>(module) == base ? " (use \"+0x...\" in GSC)" : "");
        }

        // Entities and clients.
        if (const uintptr_t ents = *reinterpret_cast<uintptr_t*>(game::base + rva_g_entities))
        {
            if (a >= ents && a < ents + 0x800ull * 0x7c8)
                logger::write("whatIs: entity %llu + %llx (entity array [game+%llx] + %llx)",
                              static_cast<unsigned long long>((a - ents) / 0x7c8), static_cast<unsigned long long>((a - ents) % 0x7c8),
                              static_cast<unsigned long long>(rva_g_entities), static_cast<unsigned long long>(a - ents));
        }
        if (const uintptr_t clients = *reinterpret_cast<uintptr_t*>(game::base + rva_g_clients))
        {
            const int max_clients = std::clamp(*reinterpret_cast<int*>(game::base + rva_g_clients + 8), 1, 256);
            if (a >= clients && a < clients + static_cast<uintptr_t>(max_clients) * client_size)
                logger::write("whatIs: client %llu + %llx (the playerState is first; client array [game+%llx] + %llx)",
                              static_cast<unsigned long long>((a - clients) / client_size),
                              static_cast<unsigned long long>((a - clients) % client_size),
                              static_cast<unsigned long long>(rva_g_clients), static_cast<unsigned long long>(a - clients));
        }

        // Exe globals pointing at most 1 MB below it, nearest first.
        const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(game::base);
        const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(game::base + dos->e_lfanew);
        const IMAGE_SECTION_HEADER* sec = IMAGE_FIRST_SECTION(nt);
        std::vector<std::pair<uintptr_t, uintptr_t>> hits; // offset, rva
        for (unsigned i = 0; i < nt->FileHeader.NumberOfSections; i++)
        {
            if (!(sec[i].Characteristics & IMAGE_SCN_MEM_WRITE) || (sec[i].Characteristics & IMAGE_SCN_MEM_EXECUTE))
                continue;
            const uintptr_t lo = base + sec[i].VirtualAddress, hi = lo + sec[i].Misc.VirtualSize;
            for (uintptr_t p = lo; p < hi;)
            {
                MEMORY_BASIC_INFORMATION r{};
                if (!VirtualQuery(reinterpret_cast<void*>(p), &r, sizeof(r)))
                    break;
                const uintptr_t end = (std::min)(hi, reinterpret_cast<uintptr_t>(r.BaseAddress) + r.RegionSize);
                if (r.State == MEM_COMMIT && !(r.Protect & (PAGE_NOACCESS | PAGE_GUARD)))
                {
                    for (uintptr_t q = (p + 7) & ~uintptr_t(7); q + 8 <= end; q += 8)
                    {
                        const uintptr_t v = *reinterpret_cast<const uintptr_t*>(q);
                        if (v <= a && a - v < 0x100000)
                            hits.emplace_back(a - v, q - base);
                    }
                }
                p = end;
            }
        }
        std::sort(hits.begin(), hits.end());
        logger::write("whatIs: %zu exe globals point at most 1 MB below it%s", hits.size(), hits.empty() ? "" : ", nearest:");
        for (size_t i = 0; i < hits.size() && i < 25; i++)
            logger::write("whatIs:   [game+%llx] + %llx", static_cast<unsigned long long>(hits[i].second),
                          static_cast<unsigned long long>(hits[i].first));
    }

    // weaponLocalizeScan: finds where a weapon keeps its display name. Every localize entry loaded (asset type 0x37:
    // name hash +0, text +8) is collected, then every loaded weapon's asset (0x568 bytes), WeaponCompleteDef and
    // WeaponTunables are searched for qwords holding one of their hashes or pointing at one; the offsets found in
    // the most weapons are logged with a few examples.
    void weapon_localize_scan()
    {
        constexpr int type_localize = 0x37;
        const pool_t lp = pool(type_localize);
        if (!lp.base || lp.entry_size < 0x10)
        {
            logger::write("assets: weaponLocalizeScan: no localize pool");
            return;
        }
        std::unordered_map<uint64_t, const unsigned char*> by_hash;
        const uint64_t lp_lo = reinterpret_cast<uint64_t>(lp.base), lp_hi = lp_lo + uint64_t(lp.used) * lp.entry_size;
        for (uint32_t i = 0; i < lp.used; i++)
        {
            const unsigned char* e = lp.base + size_t(i) * lp.entry_size;
            if (readable(e, 0x10) && hash_of(e))
                by_hash.emplace(hash_of(e), e);
        }
        auto text_of = [](const unsigned char* e) -> std::string {
            char t[string_max + 1];
            return string_at(*reinterpret_cast<const uint64_t*>(e + 8), t) ? std::string(t) : std::string("?");
        };

        struct Hit
        {
            int weapons = 0;
            std::vector<std::string> examples;
        };
        std::unordered_map<std::string, Hit> hits; // "asset+off hash" -> weapons
        const pool_t wp = pool(type_weapon);
        int weapons = 0;
        for (uint32_t i = 0; i < wp.used; i++)
        {
            unsigned char* asset = wp.base + size_t(i) * wp.entry_size;
            if (!readable(asset, sizeof(WeaponAsset)) || !hash_of(asset))
                continue;
            weapons++;
            auto* cd = reinterpret_cast<WeaponAsset*>(asset)->completeDef;
            char name[string_max + 1] = "?";
            const bool has_cd = cd && readable(cd, sizeof(WeaponCompleteDef));
            if (has_cd)
                string_at(reinterpret_cast<uint64_t>(cd->name), name);
            void* wd = has_cd ? cd->tunables : nullptr;
            const struct
            {
                const char* what;
                const unsigned char* p;
                size_t size;
            } parts[] = {{"asset", asset, sizeof(WeaponAsset)},
                         {"cd", reinterpret_cast<unsigned char*>(cd), has_cd ? sizeof(WeaponCompleteDef) : 0},
                         {"wd", static_cast<unsigned char*>(wd), wd && readable(wd, sizeof(WeaponTunables)) ? sizeof(WeaponTunables) : 0}};
            for (const auto& part : parts)
            {
                for (size_t off = 0; off + 8 <= part.size; off += 8)
                {
                    const uint64_t q = *reinterpret_cast<const uint64_t*>(part.p + off);
                    const unsigned char* entry = nullptr;
                    const char* how = nullptr;
                    if (off && q)
                    {
                        auto it = by_hash.find(q & hash_mask);
                        if (it != by_hash.end())
                            entry = it->second, how = "hash";
                        else if (q >= lp_lo && q < lp_hi && (q - lp_lo) % lp.entry_size == 0)
                            entry = reinterpret_cast<const unsigned char*>(q), how = "pointer";
                    }
                    if (!entry)
                        continue;
                    char key[64];
                    snprintf(key, sizeof(key), "%s+%04zx %s", part.what, off, how);
                    Hit& h = hits[key];
                    h.weapons++;
                    if (h.examples.size() < 4)
                        h.examples.push_back(std::string(name) + " = \"" + text_of(entry) + "\"");
                }
            }
        }
        std::vector<std::pair<std::string, Hit>> sorted(hits.begin(), hits.end());
        std::sort(sorted.begin(), sorted.end(), [](const auto& a, const auto& b) { return a.second.weapons > b.second.weapons; });
        logger::write("assets: weaponLocalizeScan: %zu localize entries, %d weapons, %zu offsets hold one", by_hash.size(),
                      weapons, sorted.size());
        for (size_t i = 0; i < sorted.size() && i < 15; i++)
        {
            logger::write("assets:   %s in %d weapons", sorted[i].first.c_str(), sorted[i].second.weapons);
            for (const std::string& e : sorted[i].second.examples)
                logger::write("assets:       %s", e.c_str());
        }
    }

    // ---------- loaded weapons for GSC (builtins.cpp) ----------

    namespace
    {
        // The weapon asset's display name: a localize entry's hash (found by weaponLocalizeScan, set in 580 of 851
        // weapons; fists, equipment and the like have none).
        constexpr size_t weapon_display_name = 0x40;

        SRWLOCK g_weapons_lock = SRWLOCK_INIT;
        const unsigned char* g_weapons_base = nullptr;
        uint32_t g_weapons_used = 0;
        std::vector<const unsigned char*> g_weapons; // the live weapon assets, in pool order

        // Reads that can fault (GSC runs on the server thread while fastfiles load and unload).
        bool read_qword(const unsigned char* p, uint64_t& out)
        {
            __try
            {
                out = *reinterpret_cast<const uint64_t*>(p);
                return true;
            }
            __except (EXCEPTION_EXECUTE_HANDLER)
            {
                return false;
            }
        }

        // The definition's internal name ("sat_ar_eagle") when it's a plain one; not every definition's name field is.
        bool read_name(const unsigned char* asset, char* out, size_t size)
        {
            __try
            {
                const auto* cd = reinterpret_cast<const WeaponAsset*>(asset)->completeDef;
                const char* s = cd ? cd->name : nullptr;
                if (!s)
                    return false;
                size_t n = 0;
                for (; n + 1 < size && s[n]; n++)
                {
                    const char c = s[n];
                    if (!(isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '-' || c == '.' || c == '/'))
                        return false;
                    out[n] = c;
                }
                out[n] = 0;
                return n >= 2 && !s[n];
            }
            __except (EXCEPTION_EXECUTE_HANDLER)
            {
                return false;
            }
        }

        // Under the lock: rebuilt when the pool changed.
        void refresh_weapons()
        {
            const pool_t p = pool(type_weapon);
            if (p.base == g_weapons_base && p.used == g_weapons_used)
                return;
            g_weapons.clear();
            g_weapons_base = p.base;
            g_weapons_used = p.used;
            if (!p.base || p.entry_size < sizeof(WeaponAsset))
                return;
            for (uint32_t i = 0; i < p.used; i++)
            {
                const unsigned char* a = p.base + size_t(i) * p.entry_size;
                uint64_t h = 0;
                if (read_qword(a, h) && (h & hash_mask))
                    g_weapons.push_back(a);
            }
        }

        const unsigned char* weapon_at(int index)
        {
            AcquireSRWLockExclusive(&g_weapons_lock);
            refresh_weapons();
            const unsigned char* a = index >= 0 && size_t(index) < g_weapons.size() ? g_weapons[index] : nullptr;
            ReleaseSRWLockExclusive(&g_weapons_lock);
            return a;
        }
    }

    int loaded_weapon_count()
    {
        AcquireSRWLockExclusive(&g_weapons_lock);
        refresh_weapons();
        const int n = static_cast<int>(g_weapons.size());
        ReleaseSRWLockExclusive(&g_weapons_lock);
        return n;
    }

    std::string loaded_weapon_name(int index)
    {
        const unsigned char* a = weapon_at(index);
        uint64_t h = 0;
        if (!a || !read_qword(a, h))
            return {};
        char name[128];
        if (read_name(a, name, sizeof(name)))
            return name;
        char buf[24];
        snprintf(buf, sizeof(buf), "#x%llx", static_cast<unsigned long long>(h & hash_mask));
        return buf;
    }

    int find_loaded_weapon(const char* name)
    {
        uint64_t want = 0;
        if (!_strnicmp(name, "#x", 2))
            want = strtoull(name + 2, nullptr, 16) & hash_mask;
        else if (!_strnicmp(name, "hash_", 5))
            want = strtoull(name + 5, nullptr, 16) & hash_mask;
        const uint64_t by_name = want ? 0 : game::asset_hash(name);
        AcquireSRWLockExclusive(&g_weapons_lock);
        refresh_weapons();
        int found = -1;
        for (size_t i = 0; i < g_weapons.size() && found < 0; i++)
        {
            uint64_t h = 0;
            if (!read_qword(g_weapons[i], h))
                continue;
            h &= hash_mask;
            char n[128];
            if (want ? h == want : (h == by_name || (read_name(g_weapons[i], n, sizeof(n)) && !_stricmp(n, name))))
                found = static_cast<int>(i);
        }
        ReleaseSRWLockExclusive(&g_weapons_lock);
        return found;
    }

    bool loaded_weapon_display_hash(int index, uint64_t& hash)
    {
        const unsigned char* a = weapon_at(index);
        hash = 0;
        if (!a || !read_qword(a + weapon_display_name, hash))
            return false;
        hash &= hash_mask;
        return hash != 0;
    }

    namespace
    {
        // A weapon struct's attachments as getweaponattachments (0x753dee0) reads them: 0x46633e0 (weapon, out, extra,
        // 0, 1) fills out with up to 17 (0x11 slots, table 0xb4eda90) 0x18-byte items, the attachment asset first,
        // and returns how many; an attachment's name is the script string at +0xb30 (checked by 0xa559e80, read with
        // 0xa559f70). 0 when it faults.
        int weapon_attachments(const void* weapon, const char* (&names)[17])
        {
            constexpr uintptr_t rva_attachments = 0x46633e0, rva_sl_valid = 0xa559e80, rva_sl_tostring = 0xa559f70;
            struct Item
            {
                unsigned char* attachment;
                uint64_t rest[2];
            };
            Item items[24] = {};
            uint64_t extra[4] = {};
            __try
            {
                int n = reinterpret_cast<int (*)(const void*, Item*, void*, uint8_t, uint8_t)>(game::base + rva_attachments)(
                    weapon, items, extra, 0, 1);
                if (n < 0 || n > 17)
                    n = 0;
                int k = 0;
                for (int i = 0; i < n; i++)
                {
                    if (!items[i].attachment)
                        continue;
                    const uint32_t id = *reinterpret_cast<const uint32_t*>(items[i].attachment + 0xb30);
                    const char* name = reinterpret_cast<bool (*)(uint32_t)>(game::base + rva_sl_valid)(id)
                                           ? reinterpret_cast<const char* (*)(uint32_t)>(game::base + rva_sl_tostring)(id)
                                           : nullptr;
                    names[k++] = name && *name ? name : "?";
                }
                return k;
            }
            __except (EXCEPTION_EXECUTE_HANDLER)
            {
                return 0;
            }
        }
    }

    // weaponMapDump: every handle in the game's weapon map (GWeaponMap, 0x75a28f0() -> map) to redux\weapon_map.txt.
    // The map, from its acquire-handle function (0x75a2269, "GWeaponMap: unable to acquire handle. Limit %i
    // exceeded."): entries at [map+8], 64 bytes each (+0 the handle as a word, the weapon struct from +8, 0x38 bytes:
    // the definition index in bits 10-20 of its +8, attachments in bitfields); references per handle at +0x74 (dwords,
    // shared) and +0x1070 (words); in use +0x186e, most ever in use +0x1870, highest handle +0x1872 (words); the limit
    // is the word at 0x144ef6a8. The game's own dumpWeaponMap command has no handler in this build.
    void weapon_map_dump()
    {
        constexpr uintptr_t rva_get_weapon_map = 0x75a28f0, rva_handle_limit = 0x144ef6a8, rva_localize = 0xa8eea90;
        auto* map = reinterpret_cast<unsigned char* (*)()>(game::base + rva_get_weapon_map)();
        if (!map || !readable(map, 0x1880))
        {
            logger::write("assets: weaponMapDump: no weapon map yet (load a match first)");
            return;
        }
        unsigned char* entries = *reinterpret_cast<unsigned char**>(map + 8);
        const uint16_t in_use = *reinterpret_cast<uint16_t*>(map + 0x186e);
        const uint16_t peak = *reinterpret_cast<uint16_t*>(map + 0x1870);
        const uint16_t highest = *reinterpret_cast<uint16_t*>(map + 0x1872);
        const uint16_t limit = *reinterpret_cast<uint16_t*>(game::base + rva_handle_limit);
        if (!entries || !readable(entries, (size_t(highest) + 1) * 64))
        {
            logger::write("assets: weaponMapDump: map %p, entries %p not readable", map, entries);
            return;
        }

        const std::string path = std::string(game::dir) + "\\redux\\weapon_map.txt";
        FILE* f = nullptr;
        if (fopen_s(&f, path.c_str(), "wb") || !f)
        {
            logger::write("assets: weaponMapDump: can't write %s", path.c_str());
            return;
        }
        fprintf(f, "# weapon map %p: %u handles in use (most ever %u), highest handle %u, limit %u\r\n", map, in_use, peak,
                highest, limit);
        fprintf(f, "# handle\trefs\tuses\tdef\tname\tdisplay name\tattachments\tweapon struct (7 qwords)\r\n");
        int listed = 0;
        for (uint32_t h = 1; h <= highest; h++)
        {
            const unsigned char* e = entries + size_t(h) * 64;
            const unsigned char* w = e + 8;
            const uint32_t def_index = (*reinterpret_cast<const uint32_t*>(w + 8) >> 10) & 0x7ff;
            const int refs = *reinterpret_cast<const int*>(map + 0x74 + h * 4);
            const int uses = *reinterpret_cast<const uint16_t*>(map + 0x1070 + h * 2);
            if (!def_index && !refs && !uses)
                continue;
            char name[string_max + 1] = "?";
            std::string display;
            auto* cd = def_index ? *reinterpret_cast<WeaponCompleteDef**>(game::base + rva_weapon_defs + def_index * 8) : nullptr;
            if (cd && readable(cd, sizeof(WeaponCompleteDef)))
                string_at(reinterpret_cast<uint64_t>(cd->name), name);
            auto* asset = def_index ? *reinterpret_cast<unsigned char**>(game::base + rva_weapon_assets + def_index * 8) : nullptr;
            if (asset && readable(asset, sizeof(WeaponAsset)))
            {
                const uint64_t dn = *reinterpret_cast<uint64_t*>(asset + 0x40) & hash_mask;
                if (dn)
                    if (const char* t = reinterpret_cast<const char* (*)(uint64_t)>(game::base + rva_localize)(dn))
                        display = t;
            }
            std::string attachments;
            if (def_index)
            {
                const char* names[17] = {};
                const int n = weapon_attachments(w, names);
                for (int a = 0; a < n; a++)
                    attachments += (a ? ", " : "") + std::string(names[a]);
            }
            fprintf(f, "%u\t%d\t%d\t%u\t%s\t%s\t%s\t", h, refs, uses, def_index, name, display.c_str(),
                    attachments.c_str());
            for (int q = 0; q < 7; q++)
                fprintf(f, "%s%016llx", q ? " " : "", static_cast<unsigned long long>(*reinterpret_cast<const uint64_t*>(w + q * 8)));
            fprintf(f, "\r\n");
            if (listed < 25)
                logger::write("assets:   %4u refs %d uses %d def %4u %s%s%s%s%s%s", h, refs, uses, def_index, name,
                              display.empty() ? "" : " (", display.c_str(), display.empty() ? "" : ")",
                              attachments.empty() ? "" : " + ", attachments.c_str());
            listed++;
        }
        fclose(f);
        logger::write("assets: weaponMapDump: %d handles listed (%u in use, most ever %u, highest %u, limit %u) -> %s", listed,
                      in_use, peak, highest, limit, path.c_str());
    }

    // ---------- weaponReload / weaponReloadWatch: the weapons files back into the definitions ----------

    namespace
    {
        // A small JSON document: what weapon_json writes (objects, arrays, numbers, strings, null, booleans).
        struct JVal
        {
            enum Type { Null, Num, Str, Arr, Obj, Bool } type = Null;
            std::string text; // a number as written, or a string's value
            bool flag = false;
            std::vector<JVal> items;
            std::vector<std::pair<std::string, JVal>> members;

            const JVal* get(const char* key) const
            {
                for (const auto& [k, v] : members)
                    if (k == key)
                        return &v;
                return nullptr;
            }
        };

        struct JParser
        {
            const char* p;
            const char* error = nullptr;

            // Whitespace and comments (// to the end of the line, /* */): weaponJson writes comments next to values.
            void ws()
            {
                for (;;)
                {
                    while (*p == ' ' || *p == '\n' || *p == '\r' || *p == '\t')
                        p++;
                    if (p[0] == '/' && p[1] == '/')
                    {
                        while (*p && *p != '\n')
                            p++;
                        continue;
                    }
                    if (p[0] == '/' && p[1] == '*')
                    {
                        const char* e = strstr(p + 2, "*/");
                        p = e ? e + 2 : p + strlen(p);
                        continue;
                    }
                    return;
                }
            }

            bool string(std::string& out)
            {
                if (*p != '"')
                    return error = "expected a string", false;
                p++;
                while (*p && *p != '"')
                {
                    char c = *p++;
                    if (c == '\\' && *p)
                    {
                        c = *p++;
                        if (c == 'n')
                            c = '\n';
                        else if (c == 't')
                            c = '\t';
                        else if (c == 'u')
                        {
                            char hex[5] = {};
                            for (int k = 0; k < 4 && *p; k++)
                                hex[k] = *p++;
                            c = static_cast<char>(strtol(hex, nullptr, 16));
                        }
                    }
                    out += c;
                }
                if (*p != '"')
                    return error = "unterminated string", false;
                p++;
                return true;
            }

            bool value(JVal& v, int depth = 0)
            {
                ws();
                if (depth > 32)
                    return error = "nested too deep", false;
                if (*p == '{')
                {
                    v.type = JVal::Obj;
                    p++;
                    ws();
                    while (*p && *p != '}')
                    {
                        std::string key;
                        if (!string(key))
                            return false;
                        ws();
                        if (*p != ':')
                            return error = "expected ':'", false;
                        p++;
                        JVal child;
                        if (!value(child, depth + 1))
                            return false;
                        v.members.emplace_back(std::move(key), std::move(child));
                        ws();
                        if (*p == ',')
                            p++, ws();
                        else if (*p != '}')
                            return error = "expected ',' or '}'", false;
                    }
                    if (*p != '}')
                        return error = "unterminated object", false;
                    p++;
                    return true;
                }
                if (*p == '[')
                {
                    v.type = JVal::Arr;
                    p++;
                    ws();
                    while (*p && *p != ']')
                    {
                        JVal child;
                        if (!value(child, depth + 1))
                            return false;
                        v.items.push_back(std::move(child));
                        ws();
                        if (*p == ',')
                            p++, ws();
                        else if (*p != ']')
                            return error = "expected ',' or ']'", false;
                    }
                    if (*p != ']')
                        return error = "unterminated array", false;
                    p++;
                    return true;
                }
                if (*p == '"')
                {
                    v.type = JVal::Str;
                    return string(v.text);
                }
                if (!strncmp(p, "null", 4))
                    return p += 4, v.type = JVal::Null, true;
                if (!strncmp(p, "true", 4))
                    return p += 4, v.type = JVal::Bool, v.flag = true, true;
                if (!strncmp(p, "false", 5))
                    return p += 5, v.type = JVal::Bool, v.flag = false, true;
                const char* start = p;
                while ((*p >= '0' && *p <= '9') || *p == '-' || *p == '+' || *p == '.' || *p == 'e' || *p == 'E')
                    p++;
                if (p == start)
                    return error = "unexpected character", false;
                v.type = JVal::Num;
                v.text.assign(start, p);
                return true;
            }
        };

        bool write_bytes(void* dst, const void* src, size_t n)
        {
            DWORD old = 0;
            if (!VirtualProtect(dst, n, PAGE_READWRITE, &old))
                return false;
            memcpy(dst, src, n);
            DWORD unused = 0;
            VirtualProtect(dst, n, old, &unused);
            return true;
        }

        bool is_float_text(const std::string& t)
        {
            return t.find_first_of(".eE") != std::string::npos;
        }

        // Puts one JSON element into a field element; logs the change. 1 changed, 0 the same, -1 not settable.
        int apply_element(const char* weapon, const char* where, const char* field, int element, unsigned char* p,
                          char kind, uint8_t size, const JVal& v)
        {
            char label[160];
            if (element >= 0)
                snprintf(label, sizeof(label), "%s: %s.%s[%d]", weapon, where, field, element);
            else
                snprintf(label, sizeof(label), "%s: %s.%s", weapon, where, field);
            if (kind == 's' || kind == 'p')
                return 0; // names and asset pointers aren't written back
            if (kind == 'h')
            {
                if (v.type != JVal::Str)
                    return -1;
                const uint64_t want = strtoull(v.text.c_str(), nullptr, 16) & hash_mask;
                uint64_t cur = 0;
                memcpy(&cur, p, 8);
                if ((cur & hash_mask) == want)
                    return 0;
                const uint64_t next = want | (cur & ~hash_mask);
                if (!write_bytes(p, &next, 8))
                    return -1;
                logger::write("assets:   %s %016llx -> %016llx", label, static_cast<unsigned long long>(cur & hash_mask),
                              static_cast<unsigned long long>(want));
                return 1;
            }
            if (v.type != JVal::Num)
                return v.type == JVal::Null ? 0 : -1;
            if (kind == 'f')
            {
                const float want = static_cast<float>(atof(v.text.c_str()));
                float cur = 0;
                memcpy(&cur, p, 4);
                if (!memcmp(&cur, &want, 4))
                    return 0;
                if (!write_bytes(p, &want, 4))
                    return -1;
                logger::write("assets:   %s %g -> %g", label, cur, want);
                return 1;
            }
            const long long want = strtoll(v.text.c_str(), nullptr, 10);
            long long cur = 0;
            if (size == 1)
                cur = kind == 'u' ? *p : *reinterpret_cast<int8_t*>(p);
            else if (size == 2)
                cur = kind == 'u' ? *reinterpret_cast<uint16_t*>(p) : *reinterpret_cast<int16_t*>(p);
            else if (size == 4)
                cur = kind == 'u' ? static_cast<long long>(*reinterpret_cast<uint32_t*>(p)) : *reinterpret_cast<int32_t*>(p);
            else
                cur = *reinterpret_cast<long long*>(p);
            if (cur == want)
                return 0;
            if (!write_bytes(p, &want, size)) // little endian: the low bytes
                return -1;
            logger::write("assets:   %s %lld -> %lld", label, cur, want);
            return 1;
        }

        // The named fields of one struct section ("completeDef" / "tunables").
        int apply_fields(const char* weapon, const char* where, unsigned char* base, const weapon_field_name* names,
                         size_t count, const JVal* obj, int& bad)
        {
            if (!obj || obj->type != JVal::Obj)
                return 0;
            int changed = 0;
            for (const auto& [key, v] : obj->members)
            {
                const weapon_field_name* n = nullptr;
                for (size_t i = 0; i < count && !n; i++)
                    if (key == names[i].name)
                        n = &names[i];
                if (!n)
                {
                    logger::write("assets:   %s: %s.%s isn't a field, skipped", weapon, where, key.c_str());
                    bad++;
                    continue;
                }
                const uint32_t elements = n->size / n->element;
                for (uint32_t e = 0; e < elements; e++)
                {
                    const JVal* ev = elements > 1 ? (v.type == JVal::Arr && e < v.items.size() ? &v.items[e] : nullptr) : &v;
                    if (!ev)
                        continue;
                    const int r = apply_element(weapon, where, n->name, elements > 1 ? int(e) : -1,
                                                base + n->offset + e * n->element, n->kind, n->element, *ev);
                    if (r > 0)
                        changed++;
                    else if (r < 0)
                    {
                        logger::write("assets:   %s: %s.%s: value not usable, skipped", weapon, where, n->name);
                        bad++;
                    }
                }
            }
            return changed;
        }

        std::string def_name_of(uint32_t index)
        {
            auto* cd = *reinterpret_cast<WeaponCompleteDef**>(game::base + rva_weapon_defs + index * 8);
            char name[string_max + 1];
            return cd && readable(cd, sizeof(WeaponCompleteDef)) && string_at(reinterpret_cast<uint64_t>(cd->name), name)
                       ? std::string(name)
                       : std::string();
        }

        bool real_def(uint32_t index)
        {
            auto* cd = *reinterpret_cast<WeaponCompleteDef**>(game::base + rva_weapon_defs + index * 8);
            return cd && readable(cd, sizeof(WeaponCompleteDef)) &&
                   owner(reinterpret_cast<uint64_t>(cd->tunables)) == type_weapon_tunables &&
                   readable(cd->tunables, sizeof(WeaponTunables));
        }

        // Applies one weapons file. Returns the values changed, or -1 when the file can't be used.
        int apply_json_file(const std::string& path, const std::string& file)
        {
            std::string text;
            if (FILE* f = nullptr; !fopen_s(&f, path.c_str(), "rb") && f)
            {
                char buf[16384];
                for (size_t n; (n = fread(buf, 1, sizeof(buf), f)) > 0;)
                    text.append(buf, n);
                fclose(f);
            }
            else
            {
                logger::write("assets: weaponReload: can't read %s", file.c_str());
                return -1;
            }
            JVal doc;
            JParser parser{text.c_str()};
            if (!parser.value(doc) || doc.type != JVal::Obj)
            {
                logger::write("assets: weaponReload: %s: %s near byte %zu", file.c_str(),
                              parser.error ? parser.error : "not a JSON object", static_cast<size_t>(parser.p - text.c_str()));
                return -1;
            }
            const JVal* name = doc.get("name");
            const JVal* index = doc.get("index");
            if (!name || name->type != JVal::Str || name->text.empty())
            {
                logger::write("assets: weaponReload: %s has no \"name\"", file.c_str());
                return -1;
            }
            // The definition: the file's index when it still has that name (indexes change between matches), else the
            // first one with the name.
            build_ranges();
            uint32_t def = 0;
            const unsigned long want_index = index && index->type == JVal::Num ? strtoul(index->text.c_str(), nullptr, 10) : 0;
            if (want_index && want_index < weapon_def_count && real_def(want_index) && def_name_of(want_index) == name->text)
                def = want_index;
            for (uint32_t i = 1; i < weapon_def_count && !def; i++)
                if (real_def(i) && def_name_of(i) == name->text)
                    def = i;
            if (!def)
            {
                logger::write("assets: weaponReload: %s: no loaded weapon %s", file.c_str(), name->text.c_str());
                return -1;
            }
            auto* cd = *reinterpret_cast<WeaponCompleteDef**>(game::base + rva_weapon_defs + def * 8);
            auto* wd = reinterpret_cast<unsigned char*>(cd->tunables);
            const char* weapon = name->text.c_str();
            int bad = 0;
            int changed = apply_fields(weapon, "completeDef", reinterpret_cast<unsigned char*>(cd), weapon_complete_def_names,
                                       std::size(weapon_complete_def_names), doc.get("completeDef"), bad);
            changed += apply_fields(weapon, "tunables", wd, weapon_tunables_names, std::size(weapon_tunables_names),
                                    doc.get("tunables"), bad);
            // Unnamed tunables by offset: a number with '.' / exponent is a float, one without is an int unless the
            // value there now looks like a float (files from before floats kept their '.').
            if (const JVal* raw = doc.get("tunablesUnnamed"); raw && raw->type == JVal::Obj)
            {
                for (const auto& [key, v] : raw->members)
                {
                    char* end = nullptr;
                    const unsigned long off = strtoul(key.c_str(), &end, 16);
                    if (end == key.c_str() || *end || off % 4 || off + 4 > sizeof(WeaponTunables) || v.type != JVal::Num)
                    {
                        logger::write("assets:   %s: tunablesUnnamed.%s skipped (offset or value)", weapon, key.c_str());
                        bad++;
                        continue;
                    }
                    uint32_t cur = 0;
                    memcpy(&cur, wd + off, 4);
                    float cur_f;
                    memcpy(&cur_f, &cur, 4);
                    const bool looks_float = std::isfinite(cur_f) && fabsf(cur_f) >= 1e-3f && fabsf(cur_f) <= 1e6f;
                    const bool as_float = is_float_text(v.text) || looks_float;
                    if (apply_element(weapon, "tunablesUnnamed", key.c_str(), -1, wd + off, as_float ? 'f' : 'i', 4, v) > 0)
                        changed++;
                }
            }
            logger::write("assets: weaponReload: %s -> definition %u: %d values changed%s", file.c_str(), def, changed,
                          bad ? " (some skipped, see above)" : "");
            return changed;
        }

        std::string json_dir_path()
        {
            return std::string(game::dir) + "\\" + json_dir;
        }

        // weaponReloadWatch: each file's last write time as last seen (written by weaponJson, applied, or skipped).
        std::unordered_map<std::string, uint64_t> g_json_times;
        SRWLOCK g_json_lock = SRWLOCK_INIT;
        bool g_json_watch = true;
        bool g_json_snapshot = false; // the files present at start are recorded, not applied
        ULONGLONG g_json_last_check = 0;

        uint64_t file_time(const WIN32_FIND_DATAA& fd)
        {
            return (uint64_t(fd.ftLastWriteTime.dwHighDateTime) << 32) | fd.ftLastWriteTime.dwLowDateTime;
        }

        // Every .json file in redux\weapons: (file name, last write time).
        std::vector<std::pair<std::string, uint64_t>> json_files()
        {
            std::vector<std::pair<std::string, uint64_t>> out;
            WIN32_FIND_DATAA fd;
            HANDLE h = FindFirstFileA((json_dir_path() + "\\*.json").c_str(), &fd);
            if (h == INVALID_HANDLE_VALUE)
                return out;
            do
            {
                if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
                    out.emplace_back(fd.cFileName, file_time(fd));
            } while (FindNextFileA(h, &fd));
            FindClose(h);
            return out;
        }

        void json_written(const char* path)
        {
            WIN32_FIND_DATAA fd;
            HANDLE h = FindFirstFileA(path, &fd);
            if (h == INVALID_HANDLE_VALUE)
                return;
            FindClose(h);
            AcquireSRWLockExclusive(&g_json_lock);
            g_json_times[fd.cFileName] = file_time(fd);
            ReleaseSRWLockExclusive(&g_json_lock);
        }
    }

    // weaponReload [<name>]: applies redux\weapons\<name>.json (every file without one) to the loaded weapon of
    // its "name": the named completeDef / tunables fields and the tunablesUnnamed offsets; only values that differ are
    // written, each logged. Names, asset pointers and "info" aren't written back.
    void weapon_reload()
    {
        if (!player_client())
        {
            logger::write("assets: weaponReload: in a match only (the weapons are registered there)");
            return;
        }
        std::vector<std::pair<std::string, uint64_t>> files = json_files();
        if (cmd_argc() > 1)
        {
            std::string want = cmd_argv(1);
            if (want.size() < 5 || _stricmp(want.c_str() + want.size() - 5, ".json"))
                want += ".json";
            files.erase(std::remove_if(files.begin(), files.end(),
                                       [&](const auto& f) { return _stricmp(f.first.c_str(), want.c_str()) != 0; }),
                        files.end());
            if (files.empty())
            {
                logger::write("assets: weaponReload: no %s in %s", want.c_str(), json_dir);
                return;
            }
        }
        int total = 0, used = 0;
        for (const auto& [file, time] : files)
        {
            const int r = apply_json_file(json_dir_path() + "\\" + file, file);
            if (r >= 0)
                total += r, used++;
            AcquireSRWLockExclusive(&g_json_lock);
            g_json_times[file] = time;
            ReleaseSRWLockExclusive(&g_json_lock);
        }
        logger::write("assets: weaponReload: %d values changed in %d of %zu files%s", total, used, files.size(),
                      total ? " (some, like clipSize, apply when the weapon is given again: respawn)" : "");
    }

    // weaponReloadWatch [0|1]: while on (the default), a file in redux\weapons saved after the game started is
    // applied within a second of saving it (in a match; saved outside one, when the next match starts).
    void weapon_reload_watch()
    {
        if (cmd_argc() > 1)
            g_json_watch = atoi(cmd_argv(1)) != 0;
        else
            g_json_watch = !g_json_watch;
        logger::write("assets: weaponReloadWatch %s", g_json_watch ? "on: saved files are applied" : "off");
    }

    namespace
    {
        void pkg_dump_step(); // animPkgDump's queue (below)
    }

    void frame()
    {
        pkg_dump_step(); // animPkgDump's queue
        const ULONGLONG now = GetTickCount64();
        if (now - g_json_last_check < 1000)
            return;
        g_json_last_check = now;
        if (!g_json_snapshot)
        {
            // The files there at start were written in earlier sessions: recorded, not applied.
            AcquireSRWLockExclusive(&g_json_lock);
            for (const auto& [file, time] : json_files())
                g_json_times[file] = time;
            ReleaseSRWLockExclusive(&g_json_lock);
            g_json_snapshot = true;
            return;
        }
        if (!g_json_watch || !player_client())
            return;
        for (const auto& [file, time] : json_files())
        {
            AcquireSRWLockShared(&g_json_lock);
            auto it = g_json_times.find(file);
            const bool changed = it == g_json_times.end() || it->second != time;
            ReleaseSRWLockShared(&g_json_lock);
            if (!changed)
                continue;
            AcquireSRWLockExclusive(&g_json_lock);
            g_json_times[file] = time;
            ReleaseSRWLockExclusive(&g_json_lock);
            logger::write("assets: weaponReloadWatch: %s changed", file.c_str());
            apply_json_file(json_dir_path() + "\\" + file, file);
        }
    }

    namespace
    {
        // animPkgDump's queue: definitions still to write, a few a frame (one long pass blocked the main thread
        // until the game's hang check raised 0x1337), and the packages already written this run.
        std::vector<uint32_t> g_pkg_queue;
        size_t g_pkg_next = 0;
        int g_pkg_written = 0;
        std::unordered_set<uint64_t> g_pkg_done;
        constexpr int type_xanim = 0x06, type_animpkg = 0x57;
        constexpr size_t pkg_size = 0x6d0;

        // "xanim <hash>" (or another asset's type and hash), or what else p is.
        std::string pkg_label(uint64_t p)
        {
            if (!p)
                return "-";
            const int t = owner(p);
            char buf[96];
            if (t >= 0)
                snprintf(buf, sizeof(buf), "%s %016llx", type_name(t),
                         static_cast<unsigned long long>(hash_of(reinterpret_cast<const unsigned char*>(p))));
            else
            {
                char str[string_max + 1];
                if (string_at(p, str))
                    snprintf(buf, sizeof(buf), "\"%s\"", str);
                else if (p > 0x10000 && readable(reinterpret_cast<void*>(p), 8))
                    snprintf(buf, sizeof(buf), "pointer %016llx", static_cast<unsigned long long>(p));
                else
                {
                    const uint32_t a = static_cast<uint32_t>(p), b = static_cast<uint32_t>(p >> 32);
                    float lo, hi;
                    memcpy(&lo, &a, 4);
                    memcpy(&hi, &b, 4);
                    snprintf(buf, sizeof(buf), "%d %d / %g %g", int(a), int(b), lo, hi);
                }
            }
            return buf;
        }

        // Every non-zero qword of size bytes at p, labelled, indented.
        void pkg_block(FILE* f, const char* title, uint64_t p, size_t size)
        {
            if (!p || !readable(reinterpret_cast<void*>(p), size))
            {
                fprintf(f, "\n### %s: %s\n", title, p ? "not readable" : "null");
                return;
            }
            fprintf(f, "\n### %s (%016llx, 0x%zx bytes)\n", title, static_cast<unsigned long long>(p), size);
            for (size_t off = 0; off + 8 <= size; off += 8)
                if (const uint64_t q = *reinterpret_cast<const uint64_t*>(p + off))
                    fprintf(f, "  +%03zx\t%016llx\t%s\n", off, static_cast<unsigned long long>(q), pkg_label(q).c_str());
        }

        void pkg_write(FILE* f, const char* field, uint32_t cd_off, uint64_t p)
        {
            if (owner(p) != type_animpkg || !readable(reinterpret_cast<void*>(p), pkg_size))
            {
                fprintf(f, "\n## %s (cd+0x%x): %s\n", field, cd_off, pkg_label(p).c_str());
                return;
            }
            const auto* pkg = reinterpret_cast<const unsigned char*>(p);
            const uint64_t h = hash_of(pkg);
            if (!g_pkg_done.insert(h).second)
            {
                fprintf(f, "\n## %s (cd+0x%x): animpkg %016llx (written above or in another weapon's file)\n", field, cd_off,
                        static_cast<unsigned long long>(h));
                return;
            }
            fprintf(f, "\n## %s (cd+0x%x): animpkg %016llx\n# offset\tqword\twhat\n", field, cd_off, static_cast<unsigned long long>(h));
            for (uint32_t off = 0; off + 8 <= pkg_size; off += 8)
                if (const uint64_t q = *reinterpret_cast<const uint64_t*>(pkg + off))
                    fprintf(f, "+%03x\t%016llx\t%s\n", off, static_cast<unsigned long long>(q), pkg_label(q).c_str());
            const auto at = [&](uint32_t off) { return *reinterpret_cast<const uint64_t*>(pkg + off); };
            // The blocks behind +0x10 / +0x18 (the +0x10 one: 0x260 bytes, then a count and the anim list).
            pkg_block(f, "+0x10 block", at(0x10), 0x270);
            // +0x18: the package's timings, u16 ms at fixed byte offsets (0x46858a0 reads them; each getter passes its
            // offset: 0x308 is the drop time, 0x465bc10; attachments' packages override, 0xffff = no value).
            if (const uint64_t t = at(0x18); t && readable(reinterpret_cast<void*>(t), 0x628))
            {
                fprintf(f, "\n### +0x18 timings (u16 ms by byte offset; 0xffff skipped)\n");
                for (uint32_t off = 0; off + 2 <= 0x628; off += 2)
                {
                    const uint16_t v = *reinterpret_cast<const uint16_t*>(t + off);
                    if (v == 0xffff)
                        continue;
                    fprintf(f, "  t+%03x\t%u\t%s\n", off, v, timing_label(off));
                }
            }
            if (const uint64_t list = at(0x10); list && readable(reinterpret_cast<void*>(list), 0x270))
            {
                // animList: +0x258 u16 slot per anim, +0x260 count, +0x268 xanim*[] (0x45b7427 puts anim i in slot[i]).
                const int64_t n = *reinterpret_cast<const int64_t*>(list + 0x260);
                const uint64_t arr = *reinterpret_cast<const uint64_t*>(list + 0x268);
                const uint64_t slots_p = *reinterpret_cast<const uint64_t*>(list + 0x258);
                const bool has_slots = slots_p && n > 0 && n < 4096 && readable(reinterpret_cast<void*>(slots_p), size_t(n) * 2);
                fprintf(f, "\n### +0x10 animList: %lld anims (+0x250 = %lld)\n", static_cast<long long>(n),
                        static_cast<long long>(*reinterpret_cast<const int64_t*>(list + 0x250)));
                for (int64_t i = 0; arr && i < n && i < 512 && readable(reinterpret_cast<void*>(arr + i * 8), 8); i++)
                {
                    const int slot = has_slots ? *reinterpret_cast<const uint16_t*>(slots_p + i * 2) : -1;
                    fprintf(f, "  [%3lld] slot %4d %-18s %s\n", static_cast<long long>(i), slot, anim_slot_name_of(slot),
                            pkg_label(*reinterpret_cast<const uint64_t*>(arr + i * 8)).c_str());
                }
            }
            // Gestures at +0x20..+0x40: each one's +0x8 -> xanim*[44] (what the package reader walks).
            for (int g = 0; g < 5; g++)
            {
                const uint64_t gp = at(0x20 + g * 8);
                if (!gp || !readable(reinterpret_cast<void*>(gp), 0x10))
                    continue;
                const uint64_t arr = *reinterpret_cast<const uint64_t*>(gp + 8);
                fprintf(f, "\n### +0x%x %s: its 44 anims\n", 0x20 + g * 8, pkg_label(gp).c_str());
                if (arr && readable(reinterpret_cast<void*>(arr), 44 * 8))
                    for (int i = 0; i < 44; i++)
                        if (const uint64_t x = *reinterpret_cast<const uint64_t*>(arr + i * 8))
                            fprintf(f, "  slot %2d: %s\n", i, pkg_label(x).c_str());
            }
            // +0xa0..+0xc0 and the first record's pointer (+0xc8).
            for (uint32_t off = 0xa8; off <= 0xc8; off += 8)
            {
                char title[32];
                snprintf(title, sizeof(title), "+0x%x block", off);
                pkg_block(f, title, at(off), 0x100);
            }
            // +0xa0: 31 groups, each +0xb0 count, +0xb8 entries of 0x30 (xanim at +0x10): every entry in full.
            if (const uint64_t ga = at(0xa0); ga && readable(reinterpret_cast<void*>(ga), 31 * 8))
                for (int g = 0; g < 31; g++)
                {
                    const uint64_t gp = *reinterpret_cast<const uint64_t*>(ga + g * 8);
                    if (!gp || !readable(reinterpret_cast<void*>(gp), 0xc0))
                        continue;
                    const uint32_t n = *reinterpret_cast<const uint32_t*>(gp + 0xb0);
                    const uint64_t ents = *reinterpret_cast<const uint64_t*>(gp + 0xb8);
                    char title[48];
                    snprintf(title, sizeof(title), "group %d header", g);
                    pkg_block(f, title, gp, 0xc0);
                    if (!n || !ents)
                        continue;
                    fprintf(f, "### group %d: %u entries of 0x30\n", g, n);
                    for (uint32_t i = 0; i < n && i < 256 && readable(reinterpret_cast<void*>(ents + i * 0x30), 0x30); i++)
                    {
                        fprintf(f, "  [%3u]", i);
                        for (int q = 0; q < 6; q++)
                        {
                            const uint64_t v = *reinterpret_cast<const uint64_t*>(ents + i * 0x30 + q * 8);
                            fprintf(f, " %s", q == 2 ? pkg_label(v).c_str() : (std::to_string(q * 8) + ":" + [&] {
                                char b[20];
                                snprintf(b, sizeof(b), "%llx", static_cast<unsigned long long>(v));
                                return std::string(b);
                            }()).c_str());
                        }
                        fprintf(f, "\n");
                    }
                }
        }

        void pkg_dump_def(uint32_t index)
        {
            if (!real_def(index))
                return;
            auto* cd = *reinterpret_cast<WeaponCompleteDef**>(game::base + rva_weapon_defs + index * 8);
            const std::string wname = def_name_of(index);
            std::string file = wname.empty() ? "def_" + std::to_string(index) : wname;
            for (char& c : file)
                if (!isalnum(static_cast<unsigned char>(c)) && c != '_' && c != '-' && c != '.')
                    c = '_';
            const std::string path = std::string(game::dir) + "\\redux\\animpkg_dump\\" + file + ".txt";
            FILE* f = nullptr;
            if (fopen_s(&f, path.c_str(), "w") || !f)
                return;
            fprintf(f, "# %s (definition %u): its animation packages\n", wname.c_str(), index);
            const struct
            {
                const char* field;
                uint32_t off;
            } slots[] = {{"animPackage", 0x338}, {"animPackages[0]", 0x350}, {"animPackages[1]", 0x358},
                         {"animPackages[2]", 0x360}, {"+0x488", 0x488}};
            for (const auto& s : slots)
                if (const uint64_t p = *reinterpret_cast<const uint64_t*>(reinterpret_cast<const unsigned char*>(cd) + s.off))
                    pkg_write(f, s.field, s.off, p);
            fclose(f);
            g_pkg_written++;
        }

        // Up to 3 definitions a frame (assets::frame).
        void pkg_dump_step()
        {
            if (g_pkg_next >= g_pkg_queue.size())
                return;
            build_ranges();
            for (int n = 0; n < 3 && g_pkg_next < g_pkg_queue.size(); n++)
                pkg_dump_def(g_pkg_queue[g_pkg_next++]);
            if (g_pkg_next >= g_pkg_queue.size())
            {
                logger::write("assets: animPkgDump: %d weapons written to redux\\animpkg_dump (%zu packages)", g_pkg_written,
                              g_pkg_done.size());
                g_pkg_queue.clear();
                g_pkg_next = 0;
            }
        }
    }

    // animPkgDump [all | <definition index>]: the held weapon's animation packages (animpkg assets, type 0x57, 0x6d0
    // bytes: WeaponCompleteDef animPackage +0x338, animPackages[3] +0x350, +0x488) as redux\animpkg_dump\<weapon>.txt:
    // every non-zero qword labelled, the blocks it points to, the +0x10 anim list, the gestures' 44 anims and the
    // groups at +0xa0. Written 3 weapons a frame; a package shared by several weapons is written once.
    void anim_pkg_dump()
    {
        if (g_pkg_next < g_pkg_queue.size())
        {
            logger::write("assets: animPkgDump: still writing (%zu of %zu)", g_pkg_next, g_pkg_queue.size());
            return;
        }
        const std::vector<uint32_t> defs = chosen_defs("animPkgDump");
        if (defs.empty())
            return;
        CreateDirectoryA((std::string(game::dir) + "\\redux\\animpkg_dump").c_str(), nullptr);
        g_pkg_queue = defs;
        g_pkg_next = 0;
        g_pkg_written = 0;
        g_pkg_done.clear();
        logger::write("assets: animPkgDump: %zu definitions queued, 3 a frame", defs.size());
        pkg_dump_step();
    }
}

// timingTrace: which animpkg timings the game reads, between markers you set, to name them by what you were doing.
// Every timing goes through 0x46858a0 (ctx, weapon*, u8, u8 other hand, u64 byte offset, u32 slot or 0x1266) -> u16
// ms (animPackages[0], or [1] for the other hand; an attachment's package overrides). Hooked on the first
// "timingTrace on"; the hook only counts while tracing is on.
namespace assets
{
    namespace
    {
        constexpr uintptr_t rva_anim_timing = 0x46858a0;
        constexpr uint8_t expect_anim_timing[] = {0x40, 0x56, 0x57, 0x41, 0x54, 0x41, 0x55,
                                                  0x41, 0x57, 0x48, 0x83, 0xEC, 0x40};
        using anim_timing_t = uint16_t (*)(void*, void*, uint8_t, uint8_t, uint64_t, uint32_t);
        anim_timing_t g_anim_timing = nullptr;
        bool g_anim_timing_hooked = false;

        constexpr uint32_t timing_bytes = 0x628;
        struct TimingHit
        {
            volatile long count;
            volatile long value;
            volatile long caller; // rva of the return address, first read in the section
            volatile long def;    // weapon definition index, first read in the section
        };
        TimingHit g_hits[timing_bytes][2];
        bool g_baseline[timing_bytes][2];
        volatile long g_tracing = 0;
        int g_section = 0;
        std::string g_section_label;

        uint16_t hooked_anim_timing(void* ctx, void* weapon, uint8_t a3, uint8_t other, uint64_t off, uint32_t slot)
        {
            const uint16_t v = g_anim_timing(ctx, weapon, a3, other, off, slot);
            if (g_tracing && off < timing_bytes)
            {
                TimingHit& h = g_hits[off][other ? 1 : 0];
                if (InterlockedIncrement(&h.count) == 1)
                {
                    h.caller = static_cast<long>(reinterpret_cast<uintptr_t>(_ReturnAddress()) -
                                                 reinterpret_cast<uintptr_t>(game::base));
                    h.def = weapon && readable(weapon, 0x10)
                                ? static_cast<long>((*reinterpret_cast<const uint32_t*>(
                                                         static_cast<const char*>(weapon) + 8) >> 10) & 0x7ff)
                                : -1;
                }
                h.value = v;
            }
            return v;
        }

        // Logs the section that just ended and clears the counts; the first section (from "on") is the baseline,
        // and later sections mark with * the timings it didn't read.
        void flush_timing_section()
        {
            int lines = 0;
            for (uint32_t off = 0; off < timing_bytes; off++)
                for (int k = 0; k < 2; k++)
                {
                    TimingHit& h = g_hits[off][k];
                    const long n = InterlockedExchange(&h.count, 0);
                    if (!n)
                        continue;
                    if (g_section == 0)
                        g_baseline[off][k] = true;
                    char name[string_max + 1] = "?";
                    if (h.def > 0 && h.def < 0x514)
                    {
                        auto* cd = *reinterpret_cast<WeaponCompleteDef**>(game::base + rva_weapon_defs + h.def * 8);
                        if (!cd || !readable(cd, sizeof(WeaponCompleteDef)) ||
                            !string_at(reinterpret_cast<uint64_t>(cd->name), name))
                            strcpy_s(name, "?");
                    }
                    logger::write("timingTrace [%s] %c t%s+%03x = %ld ms  x%ld  %s  (%s, from %lx)",
                                  g_section_label.c_str(), g_section && !g_baseline[off][k] ? '*' : ' ', k ? "l" : "",
                                  off, h.value, n, timing_label(off), name, h.caller);
                    lines++;
                }
            logger::write("timingTrace [%s]: %d timings read%s", g_section_label.c_str(), lines,
                          g_section ? " (* = not read in the baseline)" : " (the baseline)");
            g_section++;
        }
    }

    void timing_trace()
    {
        const char* what = cmd_argc() > 1 ? cmd_argv(1) : "";
        if (!_stricmp(what, "on"))
        {
            if (!g_anim_timing_hooked)
            {
                g_anim_timing_hooked =
                    game::hook(rva_anim_timing, expect_anim_timing, g_anim_timing, &hooked_anim_timing);
                if (!g_anim_timing_hooked)
                {
                    logger::write("timingTrace: couldn't hook the timing reader");
                    return;
                }
            }
            InterlockedExchange(&g_tracing, 0);
            for (auto& row : g_hits)
                for (auto& h : row)
                    h.count = 0;
            memset(g_baseline, 0, sizeof(g_baseline));
            g_section = 0;
            g_section_label = "baseline";
            InterlockedExchange(&g_tracing, 1);
            logger::write("timingTrace: on; stand still for the baseline, then timingTrace mark <what you'll do>");
        }
        else if (!_stricmp(what, "mark") || !_stricmp(what, "off"))
        {
            if (!g_tracing)
            {
                logger::write("timingTrace: not on (timingTrace on)");
                return;
            }
            flush_timing_section();
            if (!_stricmp(what, "off"))
            {
                InterlockedExchange(&g_tracing, 0);
                logger::write("timingTrace: off");
                return;
            }
            std::string label;
            for (int i = 2; i < cmd_argc(); i++)
                label += (label.empty() ? "" : " ") + std::string(cmd_argv(i));
            g_section_label = label.empty() ? "section " + std::to_string(g_section) : label;
            logger::write("timingTrace: now [%s]", g_section_label.c_str());
        }
        else
            logger::write("timingTrace: usage: timingTrace on | mark <label> | off  (results in proxy.log)");
    }
}

// transitionDump / transitionPoke: the movement-transition times in the player settings asset. 0x469aa80 picks a
// weapon timing (mode 0-2, transition 0-0x15 -> offset, 0x469ae80) and an animation slot (0x96-0xf2); then
// 0x4559550 looks the slot up in the player settings ([0xed384b0 + ps+0x1a48 * 8], the table at +0x4e8, or +0x4f0 /
// +0x4f8 / +0x508 by two conditions). The table is a fallback: 0x4692c00 skips it when the weapon's own animation
// package has the slot, so these entries only apply to weapons without that anim. [table+8] (0x45593b0): 8 groups
// of 0x4b0 bytes, +0 entries, +0x440 count, +0x444 weapon-class mask (bit weapClass + 1; group 0 always applies,
// searched last). An entry is 0x18 bytes: +8 time (ms), +0xc a second value, +0x10 the slot.
namespace assets
{
    namespace
    {
        constexpr uintptr_t rva_player_settings = 0xed384b0;
        constexpr size_t ps_settings_index = 0x1a48;
        constexpr uint32_t settings_tables[] = {0x4e8, 0x4f0, 0x4f8, 0x508};
        constexpr size_t transition_group_size = 0x4b0, transition_entry_size = 0x18;

        // Which weapon timing each slot stands in for (transition_map.py: mode / transition, offset).
        const char* transition_timing(uint32_t slot)
        {
            static const struct
            {
                uint32_t slot;
                const char* what;
            } map[] = {{0x96, "m0/5 t+3a8"}, {0x97, "m0/6 t+3aa"}, {0x98, "m0/7 t+3ac"}, {0x9a, "m0/4 t+3a6"},
                       {0x9e, "m0/2 t+3b0 sprintOut, m0/3 t+3b2"}, {0xa1, "m0/8 t+3ae"},
                       {0xa2, "m0/1 t+3b4, m0/21 t+570"}, {0xa6, "m0/0 t+3b6 / 3b8"}, {0xa9, "m1/5 t+3de"},
                       {0xaa, "m1/6 t+3e0"}, {0xab, "m1/7 t+3e2"}, {0xad, "m1/4 t+3dc"},
                       {0xb1, "m1/2 t+3e6, m1/3 t+3e8"}, {0xb4, "m1/8 t+3e4"}, {0xb5, "m1/1 t+3ea, m1/21 t+572"},
                       {0xb9, "m1/0 t+3ec / 3ee"}, {0xbc, "m2/5 t+3fc"}, {0xbd, "m2/6 t+3fe"}, {0xbe, "m2/7 t+400"},
                       {0xc0, "m2/4 t+3fa"}, {0xc4, "m2/2 t+404, m2/3 t+406"}, {0xc7, "m2/8 t+402"},
                       {0xc8, "m2/1 t+408, m2/21 t+574"}, {0xcc, "m2/0 t+40a / 40c"}, {0xcf, "m0/9 t+3ba"},
                       {0xd0, "m0/10 t+3bc"}, {0xd1, "m0/11 t+3be"}, {0xda, "m0/12 t+3c0"}, {0xdb, "m0/13 t+3c2"},
                       {0xdc, "m0/14 t+3c4"}, {0xe5, "m0/15 t+3c6"}, {0xe6, "m0/16 t+3c8"}, {0xe7, "m0/17 t+3ca"},
                       {0xf0, "m0/18 t+3cc"}, {0xf1, "m0/19 t+3ce"}, {0xf2, "m0/20 t+3d0"}};
            for (const auto& m : map)
                if (m.slot == slot)
                    return m.what;
            return "";
        }

        unsigned char* local_player_settings()
        {
            unsigned char* clients = *reinterpret_cast<unsigned char**>(game::base + rva_g_clients);
            if (!clients || !readable(clients, client_size))
                return nullptr;
            const int i = *reinterpret_cast<int*>(clients + ps_settings_index);
            if (i < 0 || i >= 0x100)
                return nullptr;
            unsigned char* settings = *reinterpret_cast<unsigned char**>(game::base + rva_player_settings + i * 8);
            return settings && readable(settings, 0x510) ? settings : nullptr;
        }

        // f(table offset, group, class mask, entry) for every entry of every table.
        template <typename F>
        int each_transition(F f)
        {
            unsigned char* settings = local_player_settings();
            if (!settings)
                return -1;
            int n = 0;
            for (const uint32_t t : settings_tables)
            {
                unsigned char* table = *reinterpret_cast<unsigned char**>(settings + t);
                if (!table || !readable(table, 0x10))
                    continue;
                unsigned char* groups = *reinterpret_cast<unsigned char**>(table + 8);
                if (!groups || !readable(groups, 8 * transition_group_size))
                    continue;
                for (int g = 0; g < 8; g++)
                {
                    unsigned char* grp = groups + g * transition_group_size;
                    unsigned char* entries = *reinterpret_cast<unsigned char**>(grp);
                    const uint32_t count = *reinterpret_cast<uint32_t*>(grp + 0x440);
                    const uint32_t mask = *reinterpret_cast<uint32_t*>(grp + 0x444);
                    if (!entries || !count || count > 0x1000 || !readable(entries, count * transition_entry_size))
                        continue;
                    for (uint32_t e = 0; e < count; e++, n++)
                        f(t, g, mask, entries + e * transition_entry_size);
                }
            }
            return n;
        }

        std::vector<std::pair<uint32_t*, uint32_t>> g_transition_pokes; // (time, original)

        std::string class_list(uint32_t mask)
        {
            std::string out;
            for (int b = 1; b < 32; b++)
                if (mask & (1u << b))
                    out += (out.empty() ? "" : ",") + std::to_string(b - 1);
            return out.empty() ? "-" : out;
        }
    }

    void transition_dump()
    {
        const int held = held_def_index();
        int cls = -1;
        if (held > 0)
            if (auto* cd = *reinterpret_cast<WeaponCompleteDef**>(game::base + rva_weapon_defs + held * 8);
                cd && readable(cd, sizeof(WeaponCompleteDef)))
                cls = cd->weapClass;
        logger::write("transitionDump: held weapon class %d (* = its group applies to it; group 0 always does)", cls);
        const int n = each_transition([&](uint32_t t, int g, uint32_t mask, unsigned char* e) {
            const uint32_t slot = *reinterpret_cast<uint32_t*>(e + 0x10);
            const bool applies = g == 0 || (cls >= 0 && (mask >> (cls + 1)) & 1);
            logger::write("  settings+0x%x group %d %c classes %-12s slot 0x%-3x = %5u ms  (2nd %u)  %s", t, g,
                          applies ? '*' : ' ', class_list(mask).c_str(), slot, *reinterpret_cast<uint32_t*>(e + 8),
                          *reinterpret_cast<uint32_t*>(e + 0xc), transition_timing(slot));
        });
        if (n < 0)
            logger::write("transitionDump: no player settings (in a match only)");
        else
            logger::write("transitionDump: %d entries", n);
    }

    void transition_poke()
    {
        const char* a = cmd_argc() > 1 ? cmd_argv(1) : "";
        if (!_stricmp(a, "reset"))
        {
            for (auto it = g_transition_pokes.rbegin(); it != g_transition_pokes.rend(); ++it)
                *it->first = it->second;
            logger::write("transitionPoke: %zu entries put back", g_transition_pokes.size());
            g_transition_pokes.clear();
            return;
        }
        char* end = nullptr;
        const unsigned long slot = strtoul(a, &end, 16);
        if (!*a || *end)
        {
            logger::write("transitionPoke: usage: transitionPoke <slot, hex> [ms] | reset  (every table and group)");
            return;
        }
        const bool write = cmd_argc() > 2;
        const unsigned long ms = write ? strtoul(cmd_argv(2), nullptr, 10) : 0;
        int hits = 0;
        each_transition([&](uint32_t t, int g, uint32_t mask, unsigned char* e) {
            if (*reinterpret_cast<uint32_t*>(e + 0x10) != slot)
                return;
            uint32_t* time = reinterpret_cast<uint32_t*>(e + 8);
            hits++;
            if (!write)
            {
                logger::write("transitionPoke: settings+0x%x group %d (classes %s) slot 0x%lx = %u ms", t, g,
                              class_list(mask).c_str(), slot, *time);
                return;
            }
            const bool seen = std::any_of(g_transition_pokes.begin(), g_transition_pokes.end(),
                                          [&](const auto& p) { return p.first == time; });
            if (!seen)
                g_transition_pokes.emplace_back(time, *time);
            logger::write("transitionPoke: settings+0x%x group %d (classes %s) slot 0x%lx: %u -> %lu ms", t, g,
                          class_list(mask).c_str(), slot, *time, ms);
            *time = static_cast<uint32_t>(ms);
        });
        if (!hits)
            logger::write("transitionPoke: no entry for slot 0x%lx (the weapon's timing %s is used)", slot,
                          *transition_timing(slot) ? transition_timing(slot) : "");
    }
}

// tacSprint: why super (tactical) sprint won't start. 0x4418fa0 starts it, first needing 0x455b770: player settings byte
// +0x1e4a set, or perk 0x86. allowsupersprint(0) sets pm_flags3 0x8, which fails the check 0x43f3080. 0x43fab10 then
// wants the charge ps+0x4d4 above superSprintMinActivationChargePercent of the time from 0x42a5590.
namespace assets
{
    namespace
    {
        constexpr size_t settings_super_sprint = 0x1e4a, ps_pm_flags3 = 0x24, ps_super_sprint_charge = 0x4d4;
        constexpr uint32_t pmf3_no_super_sprint = 0x8;
        unsigned char* g_tac_sprint_byte = nullptr;
        unsigned char g_tac_sprint_original = 0;
    }

    void tac_sprint()
    {
        unsigned char* settings = local_player_settings();
        unsigned char* ps = *reinterpret_cast<unsigned char**>(game::base + rva_g_clients);
        if (!settings || !ps || !readable(settings + settings_super_sprint, 1))
        {
            logger::write("tacSprint: no player settings (in a match only)");
            return;
        }
        unsigned char* byte = settings + settings_super_sprint;
        uint32_t* flags3 = reinterpret_cast<uint32_t*>(ps + ps_pm_flags3);
        const char* what = cmd_argc() > 1 ? cmd_argv(1) : "";
        if (!_stricmp(what, "on"))
        {
            if (!g_tac_sprint_byte)
            {
                g_tac_sprint_byte = byte;
                g_tac_sprint_original = *byte;
            }
            *byte = 1;
            *flags3 &= ~pmf3_no_super_sprint;
        }
        else if (!_stricmp(what, "off") && g_tac_sprint_byte)
        {
            *g_tac_sprint_byte = g_tac_sprint_original;
            g_tac_sprint_byte = nullptr;
        }
        logger::write("tacSprint: settings+0x1e4a = %u, pm_flags3 no-super-sprint %s, charge ps+0x4d4 = %d", *byte,
                      *flags3 & pmf3_no_super_sprint ? "SET" : "clear",
                      *reinterpret_cast<int*>(ps + ps_super_sprint_charge));
    }
}
