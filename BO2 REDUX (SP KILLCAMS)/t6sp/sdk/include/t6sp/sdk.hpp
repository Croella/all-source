#pragma once

#include "../t6sp_sdk.h"

#if !defined(_M_IX86)
#error "t6sp mods must be built for Win32 (x86)"
#endif

#pragma comment(linker, "/INCLUDE:_t6sp_mod_init")

namespace t6sp
{
    enum class value_type : int
    {
        undefined = T6SP_TYPE_UNDEFINED,
        object = T6SP_TYPE_OBJECT,
        string = T6SP_TYPE_STRING,
        localized_string = T6SP_TYPE_LOCALIZED_STRING,
        vector = T6SP_TYPE_VECTOR,
        hash = T6SP_TYPE_HASH,
        float_ = T6SP_TYPE_FLOAT,
        integer = T6SP_TYPE_INT,
        function = T6SP_TYPE_FUNCTION,
        animation = T6SP_TYPE_ANIMATION,
    };

    enum class object_type : int
    {
        thread = T6SP_OBJECT_THREAD,
        struct_ = T6SP_OBJECT_STRUCT,
        removed_entity = T6SP_OBJECT_REMOVED_ENTITY,
        entity = T6SP_OBJECT_ENTITY,
        array = T6SP_OBJECT_ARRAY,
    };

    using entref = t6sp_entref;
    using function = t6sp_function;
    using method = t6sp_method;

    bool on_load();

    const t6sp_api* api();

    bool add_function(const char* name, function callback, int minArgs, int maxArgs);
    bool add_method(const char* name, method callback, int minArgs, int maxArgs);

    int arg_count();
    value_type arg_type(int index);
    int get_int(int index);
    float get_float(int index);
    const char* get_string(int index);

    void return_int(int value);
    void return_float(float value);
    void return_string(const char* value);
    void return_undefined();

    void print(const char* format, ...);
    void execute(const char* command);

    const char* sl_convert_to_string(unsigned int stringId);

    namespace scr
    {
        int get_num_param();
        int get_int(int index);
        float get_float(int index);
        const char* get_string(int index);
        const char* get_istring(int index);
        unsigned int get_const_string(int index);
        unsigned int get_const_lowercase_string(int index);
        unsigned int get_const_istring(int index);
        void get_vector(int index, float out[3]);
        entref get_entity_ref(int index);
        unsigned int get_object(int index);
        int get_func(int index);
        value_type get_type(int index);
        const char* get_type_name(int index);
        object_type get_pointer_type(int index);

        void add_int(int value);
        void add_float(float value);
        void add_bool(bool value);
        void add_string(const char* value);
        void add_istring(const char* value);
        void add_const_string(unsigned int stringId);
        void add_vector(const float value[3]);
        void add_entity(entref entity);
        void add_object(unsigned int objectId);
        void add_struct();
        void add_undefined();
        void make_array();
        void add_array();
        void add_array_string_indexed(const char* key);
    }

    namespace killcam
    {
        bool start(int milliseconds);
        void stop();
        bool track(entref entity);
        bool untrack(entref entity);
        bool focus(entref entity);
        void queue();
        bool pending();
        int resume(int milliseconds, int afterKillMs);
    }
}
