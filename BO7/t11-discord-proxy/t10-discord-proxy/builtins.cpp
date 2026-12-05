#include "pch.h"
#include "builtins.h"
#include "activity.h"
#include "assets.h"
#include "game.h"
#include "hud_text.h"
#include "lui_menu.h"
#include "store.h"
#include "weapon.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <iterator>
#include <map>
#include <string>
#include <vector>

namespace
{
    // Server builtin API (initialised by 0xa549880, which zeroes 0xa8c0 bytes of function pairs and 0xdac0 bytes
    // of method pairs, then fills them with 0xb15a540 / 0xb15a590 from lists of 24-byte defs).
    constexpr uintptr_t rva_scr_api = 0x136a9ac0;
    constexpr uintptr_t rva_scrapi_finalize = 0xb15a5e0; // sorts each table whose sorted flag is clear
    // VM value helpers; the VM is builtin ctx + 0x10.
    constexpr uintptr_t rva_add_int = 0xa584780;
    constexpr uintptr_t rva_add_float = 0xa584640;
    constexpr uintptr_t rva_add_string = 0xa584c30;
    constexpr uintptr_t rva_sl_tostring = 0xa559f70;
    // Native GSC map_restart builtin handler (builtin table entry 0xccad1a0).
    constexpr uintptr_t rva_map_restart = 0x74b20e0;
    // (local client, key name) -> key down: Key_StringToKeynum (0xa11afb0), then the key state at 0xc946382.
    constexpr uintptr_t rva_key_down_by_name = 0x2d9fa00;
    // GSC arrays, as getarraykeys (0x44b1c70 -> 0xa576e50) reads them: an array parameter is an object (value type 1)
    // whose object type (0xa581690) is 0x20 and whose id comes from 0xa583690. Its elements are variables in the table
    // at [vars + 0x370] (vars = ctx + 0x6d0), 32 bytes each: value at +0, key at +8, key type in the low 4 bits of
    // +0x14 and value type in bits 4-9; 0xa5700c0 / 0xa570100 give the first / next element, newest first, and
    // 0xa573a90 turns a key into a value (a string key holds a reference, released with 0xa5581a0).
    constexpr uintptr_t rva_param_object_type = 0xa581690;
    constexpr uintptr_t rva_param_object = 0xa583690;
    constexpr uintptr_t rva_first_element = 0xa5700c0;
    constexpr uintptr_t rva_next_element = 0xa570100;
    constexpr uintptr_t rva_key_to_value = 0xa573a90;
    constexpr uintptr_t rva_release_string = 0xa5581a0;
    // Making one, as getarraykeys returns its keys: 0xa5669b0 (vars) -> a new array object, pushed as an object value;
    // 0xa573bf0 (vars, array, 1, index) -> a new element with that int key, 0xa575a10 (vars, element, value*) sets it.
    // getarraykeys adds the highest index first, so elements (walked newest first) come out from index 0.
    constexpr uintptr_t rva_new_array = 0xa5669b0;
    constexpr uintptr_t rva_new_element = 0xa573bf0;
    constexpr uintptr_t rva_set_element = 0xa575a10;
    constexpr uintptr_t rva_clear_params = 0xa578dc0;
    constexpr size_t max_read = 0x10000;
    constexpr uint8_t var_object = 1;
    constexpr uint8_t object_array = 0x20;

    // {hash, def*} pairs, their count, the sorted flag and the room the initialiser clears.
    struct Table
    {
        size_t pairs, count, sorted;
        uint32_t capacity;
        const char* kind;
    };
    constexpr Table functions{0x0, 0x18380, 0x18388, 0xa8c0 / 16, "function"};
    constexpr Table methods{0xa8c0, 0x18384, 0x18389, 0xdac0 / 16, "method"};

    struct BuiltinDef
    {
        uint64_t name;
        void* fn;
        uint8_t dev, min_params, max_params, pad;
        uint32_t pad2;
    };
    static_assert(sizeof(BuiltinDef) == 0x18);

    struct Custom
    {
        BuiltinDef def; // the table points here, so it must not move
        const char* name;
        bool method;
    };

    Custom g_customs[256];
    int g_ncustoms = 0;
    int g_nregistered = 0;
    SRWLOCK g_lock = SRWLOCK_INIT;
    volatile bool g_registered = false;

    // HashT10Scr
    uint64_t hash_scr(const char* s)
    {
        constexpr uint64_t iv = 0x10000000233ULL;
        uint64_t h = (0x1C2F2E3C8A257D07ULL ^ static_cast<uint64_t>(tolower(static_cast<unsigned char>(s[0])))) * iv;
        for (const char* p = "zt@f3yp(d[kkd=_@"; *p; p++)
            h = (h ^ static_cast<unsigned char>(*p)) * iv;
        for (const char* p = s + 1; *p; p++)
            h = (h ^ static_cast<unsigned char>(tolower(static_cast<unsigned char>(*p)))) * iv;
        return h;
    }

    uint32_t* count_of(const Table& t)
    {
        return reinterpret_cast<uint32_t*>(game::base + rva_scr_api + t.count);
    }

    uint64_t* pairs_of(const Table& t)
    {
        return reinterpret_cast<uint64_t*>(game::base + rva_scr_api + t.pairs);
    }

    uint64_t* find_pair(const Table& t, uint64_t name)
    {
        uint64_t* pairs = pairs_of(t);
        const uint32_t n = *count_of(t);
        for (uint32_t i = 0; i < n; i++)
        {
            if (pairs[i * 2] == name)
                return &pairs[i * 2];
        }
        return nullptr;
    }

    // Puts every custom added since the last call into the tables. Caller holds g_lock and has checked that the
    // API is initialised.
    void register_pending()
    {
        if (g_nregistered == g_ncustoms)
            return;

        unsigned char* api = game::base + rva_scr_api;
        for (; g_nregistered < g_ncustoms; g_nregistered++)
        {
            Custom& c = g_customs[g_nregistered];
            const Table& t = c.method ? methods : functions;
            if (uint64_t* pair = find_pair(t, c.def.name))
            {
                pair[1] = reinterpret_cast<uint64_t>(&c.def);
                logger::write("gsc: %s %s overrides the engine's", t.kind, c.name);
                continue;
            }

            uint32_t* count = count_of(t);
            if (*count >= t.capacity)
            {
                logger::write("gsc: %s table full, %s not added", t.kind, c.name);
                continue;
            }
            uint64_t* pair = pairs_of(t) + static_cast<size_t>(*count) * 2;
            pair[0] = c.def.name;
            pair[1] = reinterpret_cast<uint64_t>(&c.def);
            (*count)++;
            api[t.sorted] = 0;
        }
        reinterpret_cast<void (*)(void*)>(game::base + rva_scrapi_finalize)(api);
        logger::write("gsc: %d custom builtins registered (%u functions, %u methods)", g_ncustoms, *count_of(functions),
                      *count_of(methods));
    }

    void add_custom(const char* name, void* fn, bool method, int min, int max)
    {
        AcquireSRWLockExclusive(&g_lock);
        const uint64_t hash = hash_scr(name);
        bool duplicate = false;
        for (int i = 0; i < g_ncustoms; i++)
            duplicate |= g_customs[i].def.name == hash && g_customs[i].method == method;

        if (duplicate)
            logger::write("gsc: %s %s already added", method ? "method" : "function", name);
        else if (g_ncustoms >= static_cast<int>(std::size(g_customs)))
            logger::write("gsc: too many custom builtins, %s not added", name);
        else
        {
            Custom& c = g_customs[g_ncustoms++];
            c.def.name = hash;
            c.def.fn = fn;
            c.def.min_params = static_cast<uint8_t>(std::clamp(min, 0, 255));
            c.def.max_params = static_cast<uint8_t>(std::clamp(max, 0, 255));
            c.name = name;
            c.method = method;
            if (g_registered)
                register_pending();
        }
        ReleaseSRWLockExclusive(&g_lock);
    }

    // The call's arguments as text, space-separated.
    std::string format_args(void* ctx)
    {
        std::string out;
        const uint32_t n = builtins::param_count(ctx);
        for (uint32_t i = 0; i < n; i++)
        {
            if (i)
                out += ' ';
            const builtins::VarValue* v = builtins::param(ctx, i);
            char buf[96];
            if (v->type == builtins::var_string)
            {
                const char* s = builtins::sl_string(v->u.s);
                out += s ? s : "";
            }
            else if (v->type == builtins::var_int)
                out += std::to_string(v->u.i);
            else if (v->type == builtins::var_float)
            {
                snprintf(buf, sizeof(buf), "%g", v->u.f);
                out += buf;
            }
            else if (v->type == builtins::var_vector && v->u.p)
            {
                const float* f = reinterpret_cast<const float*>(static_cast<const char*>(v->u.p) + 4);
                snprintf(buf, sizeof(buf), "(%g, %g, %g)", f[0], f[1], f[2]);
                out += buf;
            }
            else
            {
                snprintf(buf, sizeof(buf), "<type %u>", v->type);
                out += buf;
            }
        }
        return out;
    }

    // print(...) / println(...): the engine's versions read their arguments and discard them (console output is
    // compiled out of this build), so these write them to the proxy log (t6sp printf_builtin).
    void print(void* ctx)
    {
        logger::write("script: %s", format_args(ctx).c_str());
    }

    // Parameter i as an address: an int is absolute; a string is hex (0x optional), absolute, or relative to the game
    // exe's base with a leading "+" (the base changes every launch; RVAs don't).
    bool param_address(void* ctx, uint32_t i, uintptr_t& out)
    {
        const builtins::VarValue* v = builtins::param(ctx, i);
        if (!v)
            return false;
        if (v->type == builtins::var_int)
        {
            out = static_cast<uintptr_t>(v->u.i);
            return true;
        }
        if (v->type != builtins::var_string)
            return false;
        const char* s = builtins::sl_string(v->u.s);
        if (!s)
            return false;
        const bool relative = *s == '+';
        if (relative)
            s++;
        char* end = nullptr;
        const unsigned long long n = strtoull(s, &end, 16);
        if (end == s || *end)
            return false;
        out = static_cast<uintptr_t>(n) + (relative ? reinterpret_cast<uintptr_t>(game::base) : 0);
        return true;
    }

    // Parameter i as bytes: an array of ints by index (0..n-1, each 0-255), or a hex string ("90 90 C3", "9090C3").
    bool param_bytes(void* ctx, uint32_t i, std::vector<uint8_t>& out, const char*& error)
    {
        const builtins::VarValue* v = builtins::param(ctx, i);
        if (!v)
        {
            error = "no bytes";
            return false;
        }
        if (v->type == builtins::var_string)
        {
            const char* s = builtins::sl_string(v->u.s);
            int nibbles = 0, value = 0;
            for (; s && *s; s++)
            {
                if (isspace(static_cast<unsigned char>(*s)) || *s == ',')
                    continue;
                if (!isxdigit(static_cast<unsigned char>(*s)))
                {
                    error = "the hex string has a character that isn't a hex digit";
                    return false;
                }
                value = value * 16 + (isdigit(static_cast<unsigned char>(*s)) ? *s - '0' : (tolower(*s) - 'a' + 10));
                if (++nibbles == 2)
                {
                    out.push_back(static_cast<uint8_t>(value));
                    nibbles = value = 0;
                }
            }
            if (nibbles)
            {
                error = "the hex string has an odd number of digits";
                return false;
            }
            return true;
        }

        void* vm = static_cast<unsigned char*>(ctx) + 0x10;
        if (v->type != var_object ||
            reinterpret_cast<uint8_t (*)(void*, uint32_t)>(game::base + rva_param_object_type)(vm, i) != object_array)
        {
            error = "bytes must be an array of ints or a hex string";
            return false;
        }
        const uint32_t array = reinterpret_cast<uint32_t (*)(void*, uint32_t)>(game::base + rva_param_object)(vm, i);
        unsigned char* vars = static_cast<unsigned char*>(ctx) + 0x6d0;
        const auto first = reinterpret_cast<uint32_t (*)(void*, uint32_t)>(game::base + rva_first_element);
        const auto next = reinterpret_cast<uint32_t (*)(void*, uint32_t)>(game::base + rva_next_element);
        const auto key_to_value = reinterpret_cast<void (*)(void*, builtins::VarValue*, uint32_t, uint64_t)>(
            game::base + rva_key_to_value);
        const auto release_string = reinterpret_cast<void (*)(uint32_t)>(game::base + rva_release_string);

        std::map<int64_t, int64_t> bytes;
        for (uint32_t e = first(vars, array); e; e = next(vars, e))
        {
            const unsigned char* var = *reinterpret_cast<unsigned char**>(vars + 0x370) + static_cast<size_t>(e) * 32;
            const uint32_t bits = *reinterpret_cast<const uint32_t*>(var + 0x14);
            builtins::VarValue key{};
            key_to_value(vars, &key, bits & 0xf, *reinterpret_cast<const uint64_t*>(var + 8));
            if (key.type == builtins::var_string)
                release_string(key.u.s);
            if (key.type != builtins::var_int)
            {
                error = "the array has a key that isn't a number";
                return false;
            }
            if (((bits >> 4) & 0x3f) != builtins::var_int)
            {
                error = "the array has a value that isn't an int";
                return false;
            }
            const int64_t value = *reinterpret_cast<const int64_t*>(var);
            if (value < -128 || value > 255)
            {
                error = "the array has a value outside 0-255";
                return false;
            }
            bytes[key.u.i] = value;
        }
        int64_t expect = 0;
        for (const auto& [index, value] : bytes)
        {
            if (index != expect++)
            {
                error = "the array's indexes aren't 0, 1, 2, ...";
                return false;
            }
            out.push_back(static_cast<uint8_t>(value));
        }
        return true;
    }

    // getlocalizedstring(ref) -> the text a localized string shows in the current language. ref is a localized
    // string (&"MENU_RESUMEGAME": opcode 0x43 pushes value type 9 with the key's asset hash), its key as a string
    // ("MENU_RESUMEGAME", or the hash as "#x<hex>" / "hash_<hex>") or the hash as an int. The text comes from the
    // engine's localize (0xa8eea90: the localize entry, asset type 0x37, by that hash); a key it doesn't have comes
    // back as "#x<hash>", as the menus would show it. Also istringtostring, which the engine has only as a dev
    // builtin (0x44b3ba0) that returns the "#x<hash>" text.
    constexpr uintptr_t rva_localize = 0xa8eea90;
    constexpr uint8_t var_localized = 9;

    void getlocalizedstring(void* ctx)
    {
        const builtins::VarValue* v = builtins::param(ctx, 0);
        uint64_t hash = 0;
        if (v && v->type == var_localized)
            hash = static_cast<uint64_t>(v->u.i);
        else if (v && v->type == builtins::var_int)
            hash = static_cast<uint64_t>(v->u.i);
        else if (v && v->type == builtins::var_string)
        {
            const char* s = builtins::sl_string(v->u.s);
            if (!s || !*s)
                s = nullptr;
            else if (!_strnicmp(s, "#x", 2))
                hash = strtoull(s + 2, nullptr, 16);
            else if (!_strnicmp(s, "hash_", 5))
                hash = strtoull(s + 5, nullptr, 16);
            else
                hash = game::asset_hash(s);
            if (!s)
                v = nullptr;
        }
        else
            v = nullptr;
        if (!v)
        {
            logger::write("script: getlocalizedstring: expected a localized string (&\"KEY\"), a key or a hash");
            return;
        }
        hash &= 0x7FFFFFFFFFFFFFFFULL;
        const char* text = reinterpret_cast<const char* (*)(uint64_t)>(game::base + rva_localize)(hash);
        builtins::push_string(ctx, text ? text : "");
    }

    // getloadedweaponcount() -> how many weapons are loaded (the weapon asset pool's live entries).
    void getloadedweaponcount(void* ctx)
    {
        builtins::push_int(ctx, assets::loaded_weapon_count());
    }

    // getloadedweapon(index) -> the internal name of loaded weapon index (0 to getloadedweaponcount() - 1), e.g.
    // "sat_ar_eagle", or "#x<asset hash>" when its definition has no plain name; undefined past the end.
    void getloadedweapon(void* ctx)
    {
        int index = 0;
        if (!builtins::param_int(ctx, 0, index))
        {
            logger::write("script: getloadedweapon: expected an index");
            return;
        }
        const std::string name = assets::loaded_weapon_name(index);
        if (!name.empty())
            builtins::push_string(ctx, name.c_str());
    }

    // getweapondisplayname(weapon) -> the weapon's display name in the current language ("Eagle"). weapon is a
    // loaded weapon's name ("sat_ar_eagle", or "#x<hash>" as getloadedweapon gives it) or its index. "" for a weapon
    // without a display name (fists, some equipment); undefined when no loaded weapon matches.
    void getweapondisplayname(void* ctx)
    {
        const builtins::VarValue* v = builtins::param(ctx, 0);
        int index = -1;
        if (v && v->type == builtins::var_int)
            index = static_cast<int>(v->u.i);
        else if (v && v->type == builtins::var_string)
        {
            const char* s = builtins::sl_string(v->u.s);
            index = s && *s ? assets::find_loaded_weapon(s) : -1;
        }
        else
        {
            logger::write("script: getweapondisplayname: expected a weapon name or index");
            return;
        }
        if (index < 0 || index >= assets::loaded_weapon_count())
            return;
        uint64_t hash = 0;
        if (!assets::loaded_weapon_display_hash(index, hash))
        {
            builtins::push_string(ctx, "");
            return;
        }
        const char* text = reinterpret_cast<const char* (*)(uint64_t)>(game::base + rva_localize)(hash);
        builtins::push_string(ctx, text ? text : "");
    }

    // writememory(address, bytes) -> 1 when written: puts bytes (an array of ints or a hex string) at address (an int,
    // or a hex string, "+" for relative to the game exe's base), making the memory writable for the write (code
    // included) and flushing the instruction cache. Logs why when it doesn't.
    void writememory(void* ctx)
    {
        uintptr_t address = 0;
        std::vector<uint8_t> bytes;
        const char* error = nullptr;
        if (!param_address(ctx, 0, address))
            error = "address must be an int or a hex string";
        else if (param_bytes(ctx, 1, bytes, error) && bytes.empty())
            error = "no bytes";

        if (!error)
        {
            // Every page the write touches must be committed.
            for (uintptr_t p = address; p < address + bytes.size();)
            {
                MEMORY_BASIC_INFORMATION mbi{};
                if (!VirtualQuery(reinterpret_cast<void*>(p), &mbi, sizeof(mbi)) || mbi.State != MEM_COMMIT)
                {
                    error = "the address isn't mapped";
                    break;
                }
                p = reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize;
            }
        }

        DWORD old = 0;
        if (!error && !VirtualProtect(reinterpret_cast<void*>(address), bytes.size(), PAGE_EXECUTE_READWRITE, &old))
            error = "VirtualProtect failed";
        if (error)
        {
            logger::write("script: writememory(%llx, %zu bytes): %s", static_cast<unsigned long long>(address),
                          bytes.size(), error);
            builtins::push_int(ctx, 0);
            return;
        }
        memcpy(reinterpret_cast<void*>(address), bytes.data(), bytes.size());
        VirtualProtect(reinterpret_cast<void*>(address), bytes.size(), old, &old);
        FlushInstructionCache(GetCurrentProcess(), reinterpret_cast<void*>(address), bytes.size());
        logger::write("script: writememory: %zu bytes at %llx (game +%llx)", bytes.size(),
                      static_cast<unsigned long long>(address),
                      static_cast<unsigned long long>(address - reinterpret_cast<uintptr_t>(game::base)));
        builtins::push_int(ctx, 1);
    }

    // readmemory(address, count) -> an array of count ints (0-255) read from address (as writememory takes it), or
    // undefined when the memory can't be read (logged). count is 1 to 65536.
    void readmemory(void* ctx)
    {
        uintptr_t address = 0;
        int count = 0;
        const char* error = nullptr;
        std::vector<uint8_t> bytes;
        if (!param_address(ctx, 0, address))
            error = "address must be an int or a hex string";
        else if (!builtins::param_int(ctx, 1, count) || count < 1 || static_cast<size_t>(count) > max_read)
            error = "count must be 1 to 65536";
        else
        {
            bytes.resize(static_cast<size_t>(count));
            SIZE_T got = 0;
            if (!ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(address), bytes.data(),
                                   bytes.size(), &got) ||
                got != bytes.size())
                error = "the memory can't be read";
        }
        if (error)
        {
            logger::write("script: readmemory(%llx, %d): %s", static_cast<unsigned long long>(address), count, error);
            return;
        }

        unsigned char* vm = static_cast<unsigned char*>(ctx) + 0x10;
        unsigned char* vars = static_cast<unsigned char*>(ctx) + 0x6d0;
        reinterpret_cast<void (*)(void*)>(game::base + rva_clear_params)(vm);
        builtins::VarValue** top = *reinterpret_cast<builtins::VarValue***>(vm + 0x688);
        if (*top == *reinterpret_cast<builtins::VarValue**>(vm + 0x678))
        {
            logger::write("script: readmemory: script stack full");
            return;
        }
        const uint32_t array = reinterpret_cast<uint32_t (*)(void*)>(game::base + rva_new_array)(vars);
        ++*reinterpret_cast<uint32_t*>(vm + 0x690);
        ++*top;
        (*top)->u.i = 0;
        (*top)->u.s = array;
        (*top)->type = var_object;

        const auto new_element = reinterpret_cast<uint32_t (*)(void*, uint32_t, uint8_t, uint64_t)>(game::base + rva_new_element);
        const auto set_element = reinterpret_cast<void (*)(void*, uint32_t, const builtins::VarValue*)>(game::base + rva_set_element);
        for (size_t i = bytes.size(); i-- > 0;)
        {
            builtins::VarValue value{};
            value.u.i = bytes[i];
            value.type = builtins::var_int;
            set_element(vars, new_element(vars, array, 1, i), &value);
        }
    }

    // self buttonpressed(key) -> whether the host has key down, by key name ("DPAD_RIGHT", "BUTTON_A", "F", ...).
    // The engine's buttonpressed (0x73a1bb0) is dev only and returns 0 otherwise; its real body (0x772ba00) reads the
    // key state through 0x2d9fa00, as this does. Offline the host is entity 0 and local client 0; others get 0.
    void buttonpressed(void* ctx, const builtins::EntRef* self)
    {
        const char* key = builtins::param_string(ctx, 0);
        bool down = false;
        if (key && self->classnum == 0 && self->entnum == 0)
            down = reinterpret_cast<char (*)(int, const char*)>(game::base + rva_key_down_by_name)(0, key) != 0;
        builtins::push_int(ctx, down ? 1 : 0);
    }

    // self test_method(...) -> self's entity number. Logs self and the arguments, to check the method path.
    void test_method(void* ctx, const builtins::EntRef* self)
    {
        logger::write("script: test_method on entity %d (class %u, client %d) args: %s", self->entnum, self->classnum,
                      self->client, format_args(ctx).c_str());
        builtins::push_int(ctx, self->entnum);
    }

    // map_restart() (SV_CmdsMP_RequestMapRestart)
    void map_restart(void* ctx)
    {
        reinterpret_cast<void (*)(void*)>(game::base + rva_map_restart)(ctx);
    }

    // nengine_presence_round(round): shown in the Discord presence (activity.cpp)
    void nengine_presence_round(void* ctx)
    {
        int round = 0;
        if (builtins::param_int(ctx, 0, round))
            activity::set_round(round);
    }
}

void function::add(const char* name, builtins::function_t f, int min, int max)
{
    add_custom(name, reinterpret_cast<void*>(f), false, min, max);
}

void method::add(const char* name, builtins::method_t f, int min, int max)
{
    add_custom(name, reinterpret_cast<void*>(f), true, min, max);
}

void builtins::start()
{
    function::add("map_restart", map_restart);
    function::add("nengine_presence_round", nengine_presence_round);
    function::add("print", print);
    function::add("println", print);
    method::add("test_method", test_method);
    method::add("buttonpressed", buttonpressed, 1, 1);
    function::add("writememory", writememory, 2, 2);
    function::add("readmemory", readmemory, 2, 2);
    function::add("getlocalizedstring", getlocalizedstring, 1, 1);
    function::add("istringtostring", getlocalizedstring, 1, 1);
    function::add("getloadedweaponcount", getloadedweaponcount, 0, 0);
    function::add("getloadedweapon", getloadedweapon, 1, 1);
    function::add("getweapondisplayname", getweapondisplayname, 1, 1);
    hud_text::add_builtins();
    lui_menu::add_builtins();
    store::add_builtins();
    weapon::add_builtins();

    // The API fills in while the game boots; register once its function count has stopped changing.
    uint32_t last = 0;
    int stable = 0;
    for (int t = 0; t < 600 && !g_registered; t++)
    {
        const uint32_t count = *count_of(functions);
        stable = (count && count == last) ? stable + 1 : 0;
        last = count;
        if (stable >= 4)
        {
            ensure_registered();
            return;
        }
        Sleep(500);
    }
    if (!g_registered)
        logger::write("gsc: builtin api still not up, registering at the first match load");
}

void builtins::ensure_registered()
{
    if (g_registered)
        return;
    AcquireSRWLockExclusive(&g_lock);
    if (!g_registered)
    {
        if (*count_of(functions))
        {
            register_pending();
            g_registered = true;
        }
        else
            logger::write("gsc: builtin api not initialized");
    }
    ReleaseSRWLockExclusive(&g_lock);
}

bool builtins::api_has(uint64_t name, bool method)
{
    return find_pair(method ? methods : functions, name) != nullptr;
}

uint32_t builtins::param_count(void* ctx)
{
    return *reinterpret_cast<uint32_t*>(static_cast<unsigned char*>(ctx) + 0x10 + 0x694);
}

// Params: param count at VM+0x694, stack top at **(VM+0x688), param i is top - i.
const builtins::VarValue* builtins::param(void* ctx, uint32_t i)
{
    return vm_param(static_cast<unsigned char*>(ctx) + 0x10, i);
}

const builtins::VarValue* builtins::vm_param(void* vm, uint32_t i)
{
    unsigned char* p = static_cast<unsigned char*>(vm);
    if (i >= *reinterpret_cast<uint32_t*>(p + 0x694))
        return nullptr;
    return *reinterpret_cast<VarValue**>(*reinterpret_cast<void**>(p + 0x688)) - i;
}

const char* builtins::sl_string(uint32_t s)
{
    return reinterpret_cast<const char* (*)(uint32_t)>(game::base + rva_sl_tostring)(s);
}

bool builtins::param_int(void* ctx, uint32_t i, int& out)
{
    const VarValue* v = param(ctx, i);
    if (!v)
        return false;
    if (v->type == var_int)
    {
        out = static_cast<int>(v->u.i);
        return true;
    }
    if (v->type == var_float)
    {
        out = static_cast<int>(v->u.f);
        return true;
    }
    return false;
}

const char* builtins::param_string(void* ctx, uint32_t i)
{
    const VarValue* v = param(ctx, i);
    if (!v || v->type != var_string)
        return nullptr;
    return sl_string(v->u.s);
}

void builtins::push_int(void* ctx, int v)
{
    reinterpret_cast<void (*)(void*, int)>(game::base + rva_add_int)(static_cast<unsigned char*>(ctx) + 0x10, v);
}

void builtins::push_float(void* ctx, float v)
{
    reinterpret_cast<void (*)(void*, float)>(game::base + rva_add_float)(static_cast<unsigned char*>(ctx) + 0x10, v);
}

void builtins::push_string(void* ctx, const char* v)
{
    reinterpret_cast<void (*)(void*, const char*)>(game::base + rva_add_string)(static_cast<unsigned char*>(ctx) + 0x10, v);
}
