#pragma once

#include <string>
#include <cstdint>
#include <cstddef>

struct compiled_script
{
    std::vector<std::uint8_t> bytes;
    bool stubbed;
};

static std::unordered_map<std::string, compiled_script> g_compiledCache;

struct BuiltinFunctionDef
{
    const char* actionString;
    void(__cdecl* actionFunc)();
    int type;
    int minArgs; 
	int maxArgs;
};

struct BuiltinMethodDef
{
    const char* actionString;
    void(__cdecl* actionFunc)(scr_entref_t);
    int type;
    int minArgs;
    int maxArgs;
};

namespace function
{
    BuiltinFunctionDef* find(const std::string& name);
    void add(const char* name, void(__cdecl* f)(), int min = 0, int max = 256);
}

namespace method
{
    BuiltinMethodDef* find(const std::string& name);
    void add(const char* name, void(__cdecl* f)(scr_entref_t), int min = 0, int max = 256);
}

namespace gamescript::custom_builtin
{
    // VM eval-stack `top` pointer array -- CONFIRMED (this session) via
    // decompiling several of the engine's own Scr_Add*-equivalent leaf
    // functions (e.g. sub_7ED310/sub_7ED360 in t6sp-latest), each indexing
    // it with the same 4266*4-byte-per-instance stride used here.
    constexpr std::uintptr_t vm_stack_top_array_addr = 0x2E8A758;
    constexpr int var_undefined = 0x00;
    constexpr int var_string = 0x02;
    constexpr int var_float = 0x06;
    constexpr int var_int = 0x07;
    constexpr int var_function = 0x0A;

    // String table -- CONFIRMED via decompiling the engine's SL_GetString
    // equivalent (t6sp-latest sub_7E4040) and its VAR_STRING push callers:
    // 24-byte records, string bytes starting at +4 of each record.
    constexpr std::uintptr_t string_table_addr = 0x2C92C24;
    constexpr std::size_t string_table_stride = 24;

    struct vm_value
    {
        int type;
        int payload;
    };

    inline vm_value* get_arg(scriptInstance_t inst, unsigned int index)
    {
        auto* const top = *reinterpret_cast<vm_value**>(vm_stack_top_array_addr + 4266ull * 4 * inst);
        return reinterpret_cast<vm_value*>(reinterpret_cast<std::uintptr_t>(top) - 8ull * index);
    }

    inline const char* get_string(int handle)
    {
        return reinterpret_cast<const char*>(string_table_addr + string_table_stride * handle + 4);
    }
}
