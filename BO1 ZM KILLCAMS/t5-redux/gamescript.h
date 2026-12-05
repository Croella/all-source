#pragma once

namespace gamescript
{
    using builtin_function = void(__cdecl*)();
    // Methods get the scr_entref_t by value: entity number in the low word, class in the high word.
    using builtin_method = void(__cdecl*)(unsigned int entref);

    void add_function(const char* name, builtin_function function);
    void add_method(const char* name, builtin_method method);

    int num_params();
    int get_int(int index);
    float get_float(int index);
    // Any parameter, converted to a string.
    const char* get_string(int index);
    void add_int(int value);
    void error(const char* message);
}
