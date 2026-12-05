#include "pch.h"
#include "store.h"
#include "builtins.h"
#include "game.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <utility>
#include <vector>

// Each store holds typed values (kept sorted by key, like cengine's std::map) and string dvars, and is saved
// as {"dvars": {..}, "values": {..}, "version": 1}. <store>\index.json holds {"default": "<name>"}.

namespace
{
    enum Type
    {
        t_none = 0,
        t_int = 1,
        t_float = 2,
        t_string = 3,
        t_vector = 4,
    };

    struct Value
    {
        int type = t_none;
        int i = 0;
        float f = 0.0f;
        std::string s;
        float v[3] = {};
    };

    struct Store
    {
        std::map<std::string, Value> values;
        std::vector<std::pair<std::string, std::string>> dvars; // in insertion order
    };

    constexpr size_t max_stores = 32;
    constexpr size_t max_entries = 256;

    std::map<std::string, Store> g_stores;
    char g_pushed[1024];

    using builtins::param_string;
    using builtins::push_int;
    using builtins::push_float;
    using builtins::push_string;

    // Up to 32 chars of [a-z0-9_-], lowered.
    std::string sanitize(const char* in)
    {
        std::string out;
        for (; *in && out.size() < 32; in++)
        {
            const char c = static_cast<char>(tolower(static_cast<unsigned char>(*in)));
            if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '-')
                out += c;
        }
        return out;
    }

    bool param_name(void* ctx, uint32_t i, std::string& out)
    {
        const char* s = param_string(ctx, i);
        if (!s)
            return false;
        out = sanitize(s);
        return !out.empty();
    }

    Store* get_store(const std::string& name)
    {
        if (auto it = g_stores.find(name); it != g_stores.end())
            return &it->second;
        if (g_stores.size() >= max_stores)
            return nullptr;
        return &g_stores[name];
    }

    Store* param_store(void* ctx)
    {
        std::string name;
        return param_name(ctx, 0, name) ? get_store(name) : nullptr;
    }

    Value* find_val(Store& s, const char* key)
    {
        auto it = s.values.find(key);
        return it != s.values.end() ? &it->second : nullptr;
    }

    Value& put_val(Store& s, const std::string& key)
    {
        Value& v = s.values[key];
        v = Value{};
        return v;
    }

    void put_dvar(Store& s, const std::string& key, const std::string& value)
    {
        for (auto& [k, v] : s.dvars)
        {
            if (k == key)
            {
                v = value;
                return;
            }
        }
        s.dvars.emplace_back(key, value);
    }

    void push_pushed(void* ctx, const std::string& s)
    {
        snprintf(g_pushed, sizeof(g_pushed), "%s", s.c_str());
        push_string(ctx, g_pushed);
    }

    // ---------- files ----------

    std::string store_dir(const std::string& store)
    {
        return std::string(game::dir) + "\\" + store::root + "\\" + store;
    }

    std::string store_path(const std::string& store, const std::string& name)
    {
        return store_dir(store) + "\\" + name + ".json";
    }

    void make_dirs(const std::string& store)
    {
        CreateDirectoryA((std::string(game::dir) + "\\" + store::root).c_str(), nullptr);
        CreateDirectoryA(store_dir(store).c_str(), nullptr);
    }

    bool read_file(const std::string& path, std::string& out)
    {
        FILE* f = nullptr;
        if (fopen_s(&f, path.c_str(), "rb") != 0 || !f)
            return false;
        fseek(f, 0, SEEK_END);
        const long size = ftell(f);
        fseek(f, 0, SEEK_SET);
        out.resize(size > 0 ? size : 0);
        out.resize(fread(out.data(), 1, out.size(), f));
        fclose(f);
        return true;
    }

    void json_str(FILE* f, const char* s)
    {
        fputc('"', f);
        for (; *s; s++)
        {
            if (*s == '"' || *s == '\\')
                fprintf(f, "\\%c", *s);
            else if (static_cast<unsigned char>(*s) < 0x20)
                fprintf(f, "\\u%04x", *s);
            else
                fputc(*s, f);
        }
        fputc('"', f);
    }

    // ---------- minimal JSON reader for the documents above ----------

    struct JsonReader
    {
        const char* p;

        void ws()
        {
            while (*p == ' ' || *p == '\n' || *p == '\r' || *p == '\t')
                p++;
        }

        bool str(char* out, int cap)
        {
            ws();
            if (*p != '"')
                return false;
            p++;
            int n = 0;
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
                if (n < cap - 1)
                    out[n++] = c;
            }
            out[n] = 0;
            if (*p == '"')
                p++;
            return true;
        }

        void skip()
        {
            ws();
            const char c = *p;
            if (c == '"')
            {
                static char big[4096];
                str(big, sizeof(big));
                return;
            }
            if (c == '{' || c == '[')
            {
                const char close = c == '{' ? '}' : ']';
                p++;
                ws();
                while (*p && *p != close)
                {
                    if (c == '{')
                    {
                        char tmp[8];
                        str(tmp, sizeof(tmp));
                        ws();
                        if (*p == ':')
                            p++;
                    }
                    skip();
                    ws();
                    if (*p == ',')
                        p++;
                    ws();
                }
                if (*p)
                    p++;
                return;
            }
            while (*p && *p != ',' && *p != '}' && *p != ']')
                p++;
        }

        void comma()
        {
            ws();
            if (*p == ',')
                p++;
            ws();
        }
    };

    std::string read_default(const std::string& store)
    {
        std::string d;
        if (!read_file(store_dir(store) + "\\index.json", d))
            return {};
        const char* k = strstr(d.c_str(), "\"default\"");
        if (!k)
            return {};
        JsonReader j{k + 9};
        j.ws();
        if (*j.p != ':')
            return {};
        j.p++;
        char tmp[256];
        return j.str(tmp, sizeof(tmp)) ? sanitize(tmp) : std::string{};
    }

    bool write_default(const std::string& store, const std::string& name)
    {
        make_dirs(store);
        FILE* f = nullptr;
        if (fopen_s(&f, (store_dir(store) + "\\index.json").c_str(), "wb") != 0 || !f)
            return false;
        fputs("{\n    \"default\": ", f);
        json_str(f, name.c_str());
        fputs("\n}", f);
        fclose(f);
        return true;
    }

    std::vector<std::string> list_entries(const std::string& store)
    {
        std::vector<std::string> names;
        WIN32_FIND_DATAA fd;
        HANDLE h = FindFirstFileA((store_dir(store) + "\\*.json").c_str(), &fd);
        if (h == INVALID_HANDLE_VALUE)
            return names;
        do
        {
            std::string stem = fd.cFileName;
            if (const size_t dot = stem.rfind('.'); dot != std::string::npos)
                stem.resize(dot);
            std::string s = sanitize(stem.c_str());
            if (!s.empty() && s != "index" && names.size() < max_entries)
                names.push_back(std::move(s));
        } while (FindNextFileA(h, &fd));
        FindClose(h);
        std::sort(names.begin(), names.end());
        return names;
    }

    // ---------- builtins ----------

    // nengine_store_clear(store)
    void nengine_store_clear(void* ctx)
    {
        if (Store* s = param_store(ctx))
        {
            s->values.clear();
            s->dvars.clear();
        }
    }

    // nengine_store_set(store, key, value): int, float, string or vector
    void nengine_store_set(void* ctx)
    {
        Store* s = param_store(ctx);
        const char* key = param_string(ctx, 1);
        const builtins::VarValue* v = builtins::param(ctx, 2);
        if (!s || !key || !key[0] || !v)
            return;

        if (v->type == builtins::var_int)
        {
            Value& o = put_val(*s, key);
            o.type = t_int;
            o.i = static_cast<int>(v->u.i);
        }
        else if (v->type == builtins::var_float)
        {
            Value& o = put_val(*s, key);
            o.type = t_float;
            o.f = v->u.f;
        }
        else if (v->type == builtins::var_string)
        {
            const char* str = param_string(ctx, 2);
            Value& o = put_val(*s, key);
            o.type = t_string;
            o.s = str ? str : "";
        }
        else if (v->type == builtins::var_vector && v->u.p)
        {
            Value& o = put_val(*s, key);
            o.type = t_vector;
            memcpy(o.v, static_cast<const char*>(v->u.p) + 4, sizeof(o.v));
        }
    }

    // nengine_store_component(store, key, index) -> float: one component of a vector value
    void nengine_store_component(void* ctx)
    {
        Store* s = param_store(ctx);
        const char* key = param_string(ctx, 1);
        int idx = -1;
        builtins::param_int(ctx, 2, idx);
        const Value* v = (s && key && idx >= 0 && idx <= 2) ? find_val(*s, key) : nullptr;
        push_float(ctx, (v && v->type == t_vector) ? v->v[idx] : 0.0f);
    }

    // nengine_store_type(store, key) -> 0 none, 1 int, 2 float, 3 string, 4 vector
    void nengine_store_type(void* ctx)
    {
        Store* s = param_store(ctx);
        const char* key = param_string(ctx, 1);
        const Value* v = (s && key) ? find_val(*s, key) : nullptr;
        push_int(ctx, v ? v->type : t_none);
    }

    // nengine_store_get(store, key) -> int, float or string (0 when missing)
    void nengine_store_get(void* ctx)
    {
        Store* s = param_store(ctx);
        const char* key = param_string(ctx, 1);
        const Value* v = (s && key) ? find_val(*s, key) : nullptr;
        if (!v)
            push_int(ctx, 0);
        else if (v->type == t_float)
            push_float(ctx, v->f);
        else if (v->type == t_string)
            push_pushed(ctx, v->s);
        else
            push_int(ctx, v->i);
    }

    // nengine_store_count(store) -> number of values
    void nengine_store_count(void* ctx)
    {
        Store* s = param_store(ctx);
        push_int(ctx, s ? static_cast<int>(s->values.size()) : 0);
    }

    // nengine_store_key(store, index) -> the index-th key, in sorted order
    void nengine_store_key(void* ctx)
    {
        Store* s = param_store(ctx);
        int idx = -1;
        builtins::param_int(ctx, 1, idx);
        if (!s || idx < 0 || idx >= static_cast<int>(s->values.size()))
        {
            push_string(ctx, "");
            return;
        }
        push_pushed(ctx, std::next(s->values.begin(), idx)->first);
    }

    // nengine_store_set_dvar(store, name, value)
    void nengine_store_set_dvar(void* ctx)
    {
        Store* s = param_store(ctx);
        const char* name = param_string(ctx, 1);
        const char* val = param_string(ctx, 2);
        if (s && name && name[0] && val)
            put_dvar(*s, name, val);
    }

    // nengine_store_dvar(store, name) -> string ("" when missing)
    void nengine_store_dvar(void* ctx)
    {
        Store* s = param_store(ctx);
        const char* name = param_string(ctx, 1);
        if (s && name)
        {
            for (const auto& [k, v] : s->dvars)
            {
                if (k == name)
                {
                    push_pushed(ctx, v);
                    return;
                }
            }
        }
        push_string(ctx, "");
    }

    // nengine_store_save(store, name) -> 1 on success
    void nengine_store_save(void* ctx)
    {
        std::string store, name;
        if (!param_name(ctx, 0, store) || !param_name(ctx, 1, name))
        {
            push_int(ctx, 0);
            return;
        }
        Store* s = get_store(store);
        if (!s)
        {
            push_int(ctx, 0);
            return;
        }

        make_dirs(store);
        FILE* f = nullptr;
        if (fopen_s(&f, store_path(store, name).c_str(), "wb") != 0 || !f)
        {
            push_int(ctx, 0);
            return;
        }

        fputs("{\n    \"dvars\": {", f);
        bool first = true;
        for (const auto& [k, v] : s->dvars)
        {
            fputs(first ? "\n        " : ",\n        ", f);
            first = false;
            json_str(f, k.c_str());
            fputs(": ", f);
            json_str(f, v.c_str());
        }
        fputs(!s->dvars.empty() ? "\n    },\n    \"values\": {" : "},\n    \"values\": {", f);
        first = true;
        for (const auto& [k, v] : s->values)
        {
            fputs(first ? "\n        " : ",\n        ", f);
            first = false;
            json_str(f, k.c_str());
            fputs(": ", f);
            if (v.type == t_float)
                fprintf(f, "%.9g%s", v.f, (v.f == static_cast<int>(v.f)) ? ".0" : "");
            else if (v.type == t_string)
                json_str(f, v.s.c_str());
            else if (v.type == t_vector)
                fprintf(f, "[%.9g, %.9g, %.9g]", v.v[0], v.v[1], v.v[2]);
            else
                fprintf(f, "%d", v.i);
        }
        fputs(!s->values.empty() ? "\n    },\n    \"version\": 1\n}" : "},\n    \"version\": 1\n}", f);
        fclose(f);
        push_int(ctx, 1);
    }

    // nengine_store_load(store, name) -> 1 on success; replaces the store's contents
    void nengine_store_load(void* ctx)
    {
        std::string store, name, d;
        if (!param_name(ctx, 0, store) || !param_name(ctx, 1, name) || !read_file(store_path(store, name), d))
        {
            push_int(ctx, 0);
            return;
        }
        Store* s = get_store(store);
        if (!s)
        {
            push_int(ctx, 0);
            return;
        }

        JsonReader j{d.c_str()};
        j.ws();
        if (*j.p != '{')
        {
            logger::write("store: '%s/%s' is malformed", store.c_str(), name.c_str());
            push_int(ctx, 0);
            return;
        }
        s->values.clear();
        s->dvars.clear();
        j.p++;

        char key[256];
        for (j.ws(); *j.p && *j.p != '}';)
        {
            if (!j.str(key, sizeof(key)))
                break;
            j.ws();
            if (*j.p == ':')
                j.p++;
            j.ws();

            const bool is_values = !strcmp(key, "values");
            const bool is_dvars = !strcmp(key, "dvars");
            if ((is_values || is_dvars) && *j.p == '{')
            {
                j.p++;
                j.ws();
                while (*j.p && *j.p != '}')
                {
                    char k[64];
                    if (!j.str(k, sizeof(k)))
                        break;
                    j.ws();
                    if (*j.p == ':')
                        j.p++;
                    j.ws();

                    if (*j.p == '"')
                    {
                        static char sv[4096];
                        j.str(sv, sizeof(sv));
                        if (is_values)
                        {
                            Value& v = put_val(*s, k);
                            v.type = t_string;
                            v.s = sv;
                        }
                        else
                            put_dvar(*s, k, sv);
                    }
                    else if (is_values && (*j.p == '-' || isdigit(static_cast<unsigned char>(*j.p))))
                    {
                        char* e;
                        const double x = strtod(j.p, &e);
                        bool is_float = false;
                        for (const char* q = j.p; q < e; q++)
                            is_float |= *q == '.' || *q == 'e' || *q == 'E';
                        Value& v = put_val(*s, k);
                        if (is_float)
                        {
                            v.type = t_float;
                            v.f = static_cast<float>(x);
                        }
                        else
                        {
                            v.type = t_int;
                            v.i = static_cast<int>(x);
                        }
                        j.p = e;
                    }
                    else if (is_values && *j.p == '[')
                    {
                        float vv[3] = {};
                        int c = 0;
                        j.p++;
                        for (j.ws(); *j.p && *j.p != ']';)
                        {
                            char* e;
                            const double x = strtod(j.p, &e);
                            if (e == j.p)
                                break;
                            if (c < 3)
                                vv[c] = static_cast<float>(x);
                            c++;
                            j.p = e;
                            j.comma();
                        }
                        if (*j.p == ']')
                            j.p++;
                        if (c == 3)
                        {
                            Value& v = put_val(*s, k);
                            v.type = t_vector;
                            memcpy(v.v, vv, sizeof(vv));
                        }
                    }
                    else if (is_values && (!strncmp(j.p, "true", 4) || !strncmp(j.p, "false", 5)))
                    {
                        Value& v = put_val(*s, k);
                        v.type = t_int;
                        v.i = *j.p == 't';
                        j.skip();
                    }
                    else
                        j.skip();
                    j.comma();
                }
                if (*j.p)
                    j.p++;
            }
            else
                j.skip();
            j.comma();
        }
        push_int(ctx, 1);
    }

    // nengine_store_delete(store, name) -> 1 if the file was deleted; clears the default if it was this one
    void nengine_store_delete(void* ctx)
    {
        std::string store, name;
        if (!param_name(ctx, 0, store) || !param_name(ctx, 1, name))
        {
            push_int(ctx, 0);
            return;
        }
        const bool ok = DeleteFileA(store_path(store, name).c_str()) != 0;
        if (ok && read_default(store) == name)
            write_default(store, "");
        push_int(ctx, ok);
    }

    // nengine_store_list_count(store) -> number of saved names
    void nengine_store_list_count(void* ctx)
    {
        std::string store;
        push_int(ctx, param_name(ctx, 0, store) ? static_cast<int>(list_entries(store).size()) : 0);
    }

    // nengine_store_list_name(store, index) -> the index-th saved name, sorted
    void nengine_store_list_name(void* ctx)
    {
        std::string store;
        int idx = -1;
        builtins::param_int(ctx, 1, idx);
        if (!param_name(ctx, 0, store) || idx < 0)
        {
            push_string(ctx, "");
            return;
        }
        const std::vector<std::string> names = list_entries(store);
        if (idx >= static_cast<int>(names.size()))
        {
            push_string(ctx, "");
            return;
        }
        push_pushed(ctx, names[idx]);
    }

    // nengine_store_set_default(store, name) -> 1 on success; "" clears it, otherwise name must be saved
    void nengine_store_set_default(void* ctx)
    {
        std::string store;
        const char* raw = param_string(ctx, 1);
        if (!param_name(ctx, 0, store) || !raw)
        {
            push_int(ctx, 0);
            return;
        }
        const std::string name = sanitize(raw);
        if (!name.empty() && GetFileAttributesA(store_path(store, name).c_str()) == INVALID_FILE_ATTRIBUTES)
        {
            push_int(ctx, 0);
            return;
        }
        push_int(ctx, write_default(store, name));
    }

    // nengine_store_default(store) -> the default name, or ""
    void nengine_store_default(void* ctx)
    {
        std::string store;
        push_pushed(ctx, param_name(ctx, 0, store) ? read_default(store) : std::string{});
    }
}

void store::add_builtins()
{
    function::add("nengine_store_clear", nengine_store_clear);
    function::add("nengine_store_set", nengine_store_set);
    function::add("nengine_store_type", nengine_store_type);
    function::add("nengine_store_get", nengine_store_get);
    function::add("nengine_store_component", nengine_store_component);
    function::add("nengine_store_count", nengine_store_count);
    function::add("nengine_store_key", nengine_store_key);
    function::add("nengine_store_set_dvar", nengine_store_set_dvar);
    function::add("nengine_store_dvar", nengine_store_dvar);
    function::add("nengine_store_save", nengine_store_save);
    function::add("nengine_store_load", nengine_store_load);
    function::add("nengine_store_delete", nengine_store_delete);
    function::add("nengine_store_list_count", nengine_store_list_count);
    function::add("nengine_store_list_name", nengine_store_list_name);
    function::add("nengine_store_set_default", nengine_store_set_default);
    function::add("nengine_store_default", nengine_store_default);
}
