#include "pch.h"
#include "lui_menu.h"
#include "builtins.h"
#include "dvar_names.h"
#include "game.h"

#include <cctype>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace
{
    // Dvar_RegisterString(hash, default, flags, description) -> dvar* (as lua_log.cpp)
    constexpr uintptr_t rva_register_string = 0xa911160;
    constexpr uint8_t expect_register_string[] = {0x48, 0x83, 0xEC, 0x58, 0x48, 0x89, 0x54, 0x24, 0x30};
    using register_string_t = void* (*)(uint64_t, const char*, uint32_t, const char*);

    // The LUI reads string dvars through Dvar_ValueToString (0xa914c90), which formats them with va (0xa909930) into
    // a 0x800-byte buffer, so it sees at most 2047 characters of one. The menu text is split over the part dvars
    // redux_lui_menu_1..31 (each "<version>\x1d<text>"), and redux_lui_menu holds "<version>\x1d<part count>", written
    // last; the LUI reads the parts when the version changes and skips a frame whose parts aren't all that version.
    constexpr char dvar_name[] = "redux_lui_menu"; // hash d7821d6c8dff9485 in the LUI
    constexpr int part_count = 31;
    constexpr size_t part_size = 1900;
    constexpr char default_value[] = "0";
    constexpr int current_offset = 0x28; // dvar_t current value; a string dvar's is a char*
    constexpr int local_entity = 0;      // the host's player offline
    constexpr size_t max_elements = 512;

    // The published text: records split by \x1e, fields by \x1f. The first record is the version; each element is
    // id, type, then key / value pairs in the order they were first set.
    constexpr char record_sep = '\x1e';
    constexpr char field_sep = '\x1f';
    constexpr char part_sep = '\x1d';

    struct Element
    {
        int owner = 0;
        std::string type;
        std::vector<std::pair<std::string, std::string>> data;
    };

    SRWLOCK g_lock = SRWLOCK_INIT;
    std::map<int, Element> g_elements;
    int g_next_id = 1;
    unsigned g_version = 0;

    // [0] the header, [1..] the parts.
    char* g_dvars[part_count + 1] = {};
    // Each dvar points at one of its ring's strings; they are never set from anywhere else, so the game never frees
    // them. A reader still on an older one has eight publishes' time to finish.
    std::string g_rings[part_count + 1][8];
    unsigned g_ring_next = 0;
    bool g_overflow_logged = false;

    std::string clean(const char* s)
    {
        std::string out = s ? s : "";
        for (char& c : out)
            if (c == record_sep || c == field_sep || c == part_sep)
                c = ' ';
        return out;
    }

    // Under g_lock.
    void publish()
    {
        g_version++;
        if (!g_dvars[0])
            return;
        std::string out = std::to_string(g_version);
        for (const auto& [id, e] : g_elements)
        {
            if (e.owner != local_entity)
                continue;
            out += record_sep;
            out += std::to_string(id);
            out += field_sep;
            out += e.type;
            for (const auto& [k, v] : e.data)
            {
                out += field_sep;
                out += k;
                out += field_sep;
                out += v;
            }
        }

        size_t parts = (out.size() + part_size - 1) / part_size;
        if (parts > part_count)
        {
            if (!g_overflow_logged)
                logger::write("lui_menu: %zu bytes of elements, more than %d parts hold; the rest isn't shown",
                              out.size(), part_count);
            g_overflow_logged = true;
            parts = part_count;
        }
        const unsigned slot = g_ring_next++ % 8;
        const std::string tag = std::to_string(g_version) + part_sep;
        for (size_t k = 1; k <= parts; k++)
        {
            std::string& part = g_rings[k][slot];
            part = tag + out.substr((k - 1) * part_size, part_size);
            InterlockedExchangePointer(reinterpret_cast<void**>(g_dvars[k] + current_offset), const_cast<char*>(part.c_str()));
        }
        std::string& header = g_rings[0][slot];
        header = tag + std::to_string(parts);
        InterlockedExchangePointer(reinterpret_cast<void**>(g_dvars[0] + current_offset), const_cast<char*>(header.c_str()));
    }

    void set(Element& e, const std::string& key, const std::string& value)
    {
        for (auto& [k, v] : e.data)
        {
            if (k == key)
            {
                v = value;
                return;
            }
        }
        e.data.emplace_back(key, value);
    }

    std::string number(double v)
    {
        char buf[32];
        snprintf(buf, sizeof(buf), "%g", v);
        return buf;
    }

    // A material name as the asset hash the LUI's RegisterMaterial takes (16 hex digits); "white" or "" is none
    // (a plain colored rectangle). A hash can be given as #x<hex> or hash_<hex>.
    std::string material(const char* name)
    {
        if (!*name || !_stricmp(name, "white"))
            return "";
        char buf[24];
        if (!_strnicmp(name, "#x", 2) || !_strnicmp(name, "hash_", 5))
            snprintf(buf, sizeof(buf), "%016llx", strtoull(strchr(name, name[0] == '#' ? 'x' : '_') + 1, nullptr, 16));
        else
            snprintf(buf, sizeof(buf), "%016llx", game::asset_hash(name));
        return buf;
    }

    // self openluimenu(type [, id]) -> id. A script can choose the id (any number above 0; an element already open with
    // it is replaced) to keep its own numbering.
    void openluimenu(void* ctx, const builtins::EntRef* self)
    {
        const char* type = builtins::param_string(ctx, 0);
        if (!type)
        {
            logger::write("script: openluimenu: expected a menu name");
            builtins::push_int(ctx, -1);
            return;
        }
        int chosen = 0;
        if (builtins::param_count(ctx) > 1 && (!builtins::param_int(ctx, 1, chosen) || chosen <= 0))
        {
            logger::write("script: openluimenu: the id must be a number above 0");
            builtins::push_int(ctx, -1);
            return;
        }
        AcquireSRWLockExclusive(&g_lock);
        int id = -1;
        if (g_elements.size() < max_elements || (chosen && g_elements.count(chosen)))
        {
            id = chosen ? chosen : g_next_id++;
            if (id >= g_next_id)
                g_next_id = id + 1;
            Element& e = g_elements[id];
            e = Element{};
            e.owner = self->entnum;
            e.type = clean(type);
            publish();
        }
        ReleaseSRWLockExclusive(&g_lock);
        if (id < 0)
            logger::write("script: openluimenu: %zu elements open, no more", max_elements);
        builtins::push_int(ctx, id);
    }

    // self setluimenudata(id, key, value)
    void setluimenudata(void* ctx, const builtins::EntRef*)
    {
        int id = 0;
        const char* key = builtins::param_string(ctx, 1);
        const builtins::VarValue* v = builtins::param(ctx, 2);
        if (!builtins::param_int(ctx, 0, id) || !key || !v)
        {
            logger::write("script: setluimenudata: expected (id, key, value)");
            return;
        }
        std::string k = clean(key);
        for (char& c : k)
            c = static_cast<char>(tolower(static_cast<unsigned char>(c)));

        // Key / value pairs to set: a vector color becomes red, green and blue.
        std::vector<std::pair<std::string, std::string>> sets;
        if (v->type == builtins::var_vector)
        {
            const float* f = reinterpret_cast<const float*>(static_cast<const unsigned char*>(v->u.p) + 4);
            if (k == "color" || k == "rgb")
            {
                sets.emplace_back("red", number(f[0]));
                sets.emplace_back("green", number(f[1]));
                sets.emplace_back("blue", number(f[2]));
            }
            else
                sets.emplace_back(k, number(f[0]) + " " + number(f[1]) + " " + number(f[2]));
        }
        else if (v->type == builtins::var_int)
            sets.emplace_back(k, std::to_string(v->u.i));
        else if (v->type == builtins::var_float)
            sets.emplace_back(k, number(v->u.f));
        else if (v->type == builtins::var_string)
        {
            const char* s = builtins::sl_string(v->u.s);
            sets.emplace_back(k, k == "material" ? material(s ? s : "") : clean(s));
        }
        else
        {
            logger::write("script: setluimenudata: %s: value type %u not supported", k.c_str(), v->type);
            return;
        }

        AcquireSRWLockExclusive(&g_lock);
        auto it = g_elements.find(id);
        if (it != g_elements.end())
        {
            for (const auto& [sk, sv] : sets)
                set(it->second, sk, sv);
            publish();
        }
        ReleaseSRWLockExclusive(&g_lock);
        if (it == g_elements.end())
            logger::write("script: setluimenudata: no element %d", id);
    }

    // The engine's hudelem fadeovertime(time) (def at 0xcca9e00: 1 param).
    constexpr uintptr_t rva_hudelem_fadeovertime = 0x73e1df0;
    unsigned g_fade_seq = 0;

    // self fadeovertime(id, time): the element's next color change and next alpha change animate over time seconds
    // instead of jumping, like a hudelem's. Published as the key fade = "<seq>:<ms>"; the LUI uses each seq once per
    // property. With one parameter it's the engine's hudelem fadeovertime.
    void fadeovertime(void* ctx, const builtins::EntRef* self)
    {
        if (builtins::param_count(ctx) < 2)
        {
            reinterpret_cast<builtins::method_t>(game::base + rva_hudelem_fadeovertime)(ctx, self);
            return;
        }
        int id = 0;
        const builtins::VarValue* v = builtins::param(ctx, 1);
        double seconds = 0;
        if (v && v->type == builtins::var_float)
            seconds = v->u.f;
        else if (v && v->type == builtins::var_int)
            seconds = v->u.i;
        else
            v = nullptr;
        if (!builtins::param_int(ctx, 0, id) || !v)
        {
            logger::write("script: fadeovertime: expected (id, time)");
            return;
        }
        const int ms = seconds <= 0 ? 0 : seconds > 600 ? 600000 : static_cast<int>(seconds * 1000 + 0.5);
        AcquireSRWLockExclusive(&g_lock);
        auto it = g_elements.find(id);
        if (it != g_elements.end())
        {
            set(it->second, "fade", std::to_string(++g_fade_seq) + ":" + std::to_string(ms));
            publish();
        }
        ReleaseSRWLockExclusive(&g_lock);
        if (it == g_elements.end())
            logger::write("script: fadeovertime: no element %d", id);
    }

    // self closeluimenu(id)
    void closeluimenu(void* ctx, const builtins::EntRef*)
    {
        int id = 0;
        if (!builtins::param_int(ctx, 0, id))
            return;
        AcquireSRWLockExclusive(&g_lock);
        if (g_elements.erase(id))
            publish();
        ReleaseSRWLockExclusive(&g_lock);
    }
}

void lui_menu::add_builtins()
{
    method::add("openluimenu", openluimenu, 1, 2);
    method::add("setluimenudata", setluimenudata, 3, 3);
    method::add("closeluimenu", closeluimenu, 1, 1);
    method::add("fadeovertime", fadeovertime, 1, 2);
}

void lui_menu::start()
{
    auto* const reg = reinterpret_cast<register_string_t>(game::base + rva_register_string);
    if (memcmp(reinterpret_cast<const void*>(reg), expect_register_string, sizeof(expect_register_string)) != 0)
    {
        logger::write("lui_menu: Dvar_RegisterString bytes mismatch, no %s", dvar_name);
        return;
    }
    char* dvars[part_count + 1] = {};
    for (int k = 0; k <= part_count; k++)
    {
        char name[32];
        if (k)
            snprintf(name, sizeof(name), "%s_%d", dvar_name, k);
        else
            snprintf(name, sizeof(name), "%s", dvar_name);
        char* dvar = static_cast<char*>(reg(dvar_names::hash(name), default_value, 0, "redux script LUI menus"));
        const char* current = dvar ? *reinterpret_cast<const char**>(dvar + current_offset) : nullptr;
        MEMORY_BASIC_INFORMATION mbi{};
        const bool readable = current && VirtualQuery(current, &mbi, sizeof(mbi)) && mbi.State == MEM_COMMIT &&
                              !(mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD));
        if (!readable || strcmp(current, default_value) != 0)
        {
            logger::write("lui_menu: %s not usable (dvar %p)", name, dvar);
            return;
        }
        dvars[k] = dvar;
    }
    AcquireSRWLockExclusive(&g_lock);
    memcpy(g_dvars, dvars, sizeof(g_dvars));
    publish();
    ReleaseSRWLockExclusive(&g_lock);
    logger::write("lui_menu: %s and %d part dvars registered", dvar_name, part_count);
}

void lui_menu::reset()
{
    AcquireSRWLockExclusive(&g_lock);
    const size_t n = g_elements.size();
    g_elements.clear();
    g_next_id = 1;
    publish();
    ReleaseSRWLockExclusive(&g_lock);
    if (n)
        logger::write("lui_menu: %zu elements dropped for the new match", n);
}
