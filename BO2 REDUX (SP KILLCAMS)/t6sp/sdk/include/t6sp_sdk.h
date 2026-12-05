#pragma once

#define T6SP_SDK_VERSION 4u
#define T6SP_MOD_INIT_NAME "t6sp_mod_init"

#ifdef __cplusplus
#define T6SP_MOD_EXPORT extern "C" __declspec(dllexport)
extern "C" {
#else
#define T6SP_MOD_EXPORT __declspec(dllexport)
#endif

typedef struct t6sp_entref
{
    short entnum;
    short classnum;
    short client;
} t6sp_entref;

typedef enum t6sp_value_type
{
    T6SP_TYPE_UNDEFINED = 0x00,
    T6SP_TYPE_OBJECT = 0x01,
    T6SP_TYPE_STRING = 0x02,
    T6SP_TYPE_LOCALIZED_STRING = 0x03,
    T6SP_TYPE_VECTOR = 0x04,
    T6SP_TYPE_HASH = 0x05,
    T6SP_TYPE_FLOAT = 0x06,
    T6SP_TYPE_INT = 0x07,
    T6SP_TYPE_FUNCTION = 0x0A,
    T6SP_TYPE_ANIMATION = 0x0C,
} t6sp_value_type;

typedef enum t6sp_object_type
{
    T6SP_OBJECT_THREAD = 0x0E,
    T6SP_OBJECT_STRUCT = 0x12,
    T6SP_OBJECT_REMOVED_ENTITY = 0x13,
    T6SP_OBJECT_ENTITY = 0x14,
    T6SP_OBJECT_ARRAY = 0x15,
} t6sp_object_type;

typedef void(__cdecl* t6sp_function)(void);
typedef void(__cdecl* t6sp_method)(t6sp_entref self);

typedef struct t6sp_api
{
    unsigned int version;
    unsigned int size;

    int(__cdecl* add_function)(const char* name, t6sp_function function, int min_args, int max_args);
    int(__cdecl* add_method)(const char* name, t6sp_method method, int min_args, int max_args);

    int(__cdecl* get_arg_count)(void);
    int(__cdecl* get_arg_type)(int index);
    int(__cdecl* get_int)(int index);
    float(__cdecl* get_float)(int index);
    const char*(__cdecl* get_string)(int index);

    void(__cdecl* return_int)(int value);
    void(__cdecl* return_float)(float value);
    void(__cdecl* return_string)(const char* value);
    void(__cdecl* return_undefined)(void);

    void(__cdecl* print)(const char* text);
    void(__cdecl* execute_command)(const char* text);

    int(__cdecl* scr_get_int)(int index);
    float(__cdecl* scr_get_float)(int index);
    const char*(__cdecl* scr_get_string)(int index);
    const char*(__cdecl* scr_get_istring)(int index);
    unsigned int(__cdecl* scr_get_const_string)(int index);
    unsigned int(__cdecl* scr_get_const_lowercase_string)(int index);
    unsigned int(__cdecl* scr_get_const_istring)(int index);
    void(__cdecl* scr_get_vector)(int index, float* out);
    void(__cdecl* scr_get_entity_ref)(int index, t6sp_entref* out);
    unsigned int(__cdecl* scr_get_object)(int index);
    int(__cdecl* scr_get_func)(int index);
    int(__cdecl* scr_get_type)(int index);
    const char*(__cdecl* scr_get_type_name)(int index);
    int(__cdecl* scr_get_pointer_type)(int index);
    const char*(__cdecl* sl_convert_to_string)(unsigned int string_id);

    void(__cdecl* add_bool)(int value);
    void(__cdecl* add_istring)(const char* value);
    void(__cdecl* add_const_string)(unsigned int string_id);
    void(__cdecl* add_vector)(const float* value);
    void(__cdecl* add_entity)(t6sp_entref entity);
    void(__cdecl* add_object)(unsigned int object_id);
    void(__cdecl* add_struct)(void);
    void(__cdecl* make_array)(void);
    void(__cdecl* add_array)(void);
    void(__cdecl* add_array_string_indexed)(const char* key);

    int(__cdecl* killcam_start)(int milliseconds);
    void(__cdecl* killcam_stop)(void);
    int(__cdecl* killcam_track)(t6sp_entref entity);
    int(__cdecl* killcam_untrack)(t6sp_entref entity);
    int(__cdecl* killcam_focus)(t6sp_entref entity);
    void(__cdecl* killcam_queue)(void);
    int(__cdecl* killcam_pending)(void);
    int(__cdecl* killcam_resume)(int milliseconds, int after_kill_milliseconds);
} t6sp_api;

typedef int(__cdecl* t6sp_mod_init_fn)(const t6sp_api* api);

#ifdef __cplusplus
}
#endif
