#pragma once

#include <cstdint>

// Custom GSC builtins (cengine gsc_builtins), added to the server builtin API.
namespace builtins
{
    // A script value on the VM stack: 16 bytes, type at +8.
    struct VarValue
    {
        union
        {
            int64_t i;
            float f;
            uint32_t s;
            void* p;
        } u;
        uint8_t type;
        uint8_t pad[7];
    };
    inline constexpr uint8_t var_string = 2;
    inline constexpr uint8_t var_vector = 4; // pointer to a block, floats at +4 (0xa5674c0)
    inline constexpr uint8_t var_float = 6;
    inline constexpr uint8_t var_int = 7;

    // A method's self: 12 bytes, passed by pointer. Read from the engine's method handlers: entity number at +0,
    // class at +4 (the engine's entity methods require 0), client at +8 (client-VM methods index the per-local-client
    // pointer array at 0xef374d8 with it).
    struct EntRef
    {
        int32_t entnum;
        uint8_t classnum;
        uint8_t pad[3];
        int32_t client;
    };
    static_assert(sizeof(EntRef) == 12);

    // Handlers get the builtin context; the VM is ctx + 0x10.
    using function_t = void (*)(void* ctx);
    using method_t = void (*)(void* ctx, const EntRef* self);

    // Adds every built-in custom function, then waits (on the calling thread) for the builtin API to come up and
    // registers everything added so far.
    void start();
    // Registers now if start() has not managed to yet. Called before the custom scripts are verified.
    void ensure_registered();

    bool api_has(uint64_t name, bool method);

    uint32_t param_count(void* ctx);
    const VarValue* param(void* ctx, uint32_t i);
    // The same, given the VM itself rather than the builtin context.
    const VarValue* vm_param(void* vm, uint32_t i);
    // The text of a script string value (VarValue::u.s).
    const char* sl_string(uint32_t s);
    bool param_int(void* ctx, uint32_t i, int& out);
    const char* param_string(void* ctx, uint32_t i);
    void push_int(void* ctx, int v);
    void push_float(void* ctx, float v);
    void push_string(void* ctx, const char* v);
}

// Custom script functions and methods, as in t6sp's gamescript. A name the engine already has is overridden.
// min/max are the argument counts the engine allows (0-255). Adding after registration registers right away.
namespace function
{
    void add(const char* name, builtins::function_t f, int min = 0, int max = 255);
}

namespace method
{
    void add(const char* name, builtins::method_t f, int min = 0, int max = 255);
}
