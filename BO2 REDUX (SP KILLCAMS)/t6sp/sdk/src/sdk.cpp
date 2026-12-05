#include "t6sp/sdk.hpp"

#include <cstdarg>
#include <cstdio>

namespace t6sp
{
    static const t6sp_api* s_api = nullptr;

    const t6sp_api* api()
    {
        return s_api;
    }

    bool add_function(const char* name, function callback, int minArgs, int maxArgs)
    {
        return s_api != nullptr && s_api->add_function(name, callback, minArgs, maxArgs) != 0;
    }

    bool add_method(const char* name, method callback, int minArgs, int maxArgs)
    {
        return s_api != nullptr && s_api->add_method(name, callback, minArgs, maxArgs) != 0;
    }

    int arg_count()
    {
        return s_api != nullptr ? s_api->get_arg_count() : 0;
    }

    value_type arg_type(int index)
    {
        return static_cast<value_type>(s_api != nullptr ? s_api->get_arg_type(index) : T6SP_TYPE_UNDEFINED);
    }

    int get_int(int index)
    {
        return s_api != nullptr ? s_api->get_int(index) : 0;
    }

    float get_float(int index)
    {
        return s_api != nullptr ? s_api->get_float(index) : 0.0f;
    }

    const char* get_string(int index)
    {
        return s_api != nullptr ? s_api->get_string(index) : nullptr;
    }

    void return_int(int value)
    {
        if (s_api != nullptr)
            s_api->return_int(value);
    }

    void return_float(float value)
    {
        if (s_api != nullptr)
            s_api->return_float(value);
    }

    void return_string(const char* value)
    {
        if (s_api != nullptr)
            s_api->return_string(value);
    }

    void return_undefined()
    {
        if (s_api != nullptr)
            s_api->return_undefined();
    }

    void print(const char* format, ...)
    {
        if (s_api == nullptr || format == nullptr)
            return;

        char buffer[1024];
        va_list args;
        va_start(args, format);
        const int length = vsnprintf(buffer, sizeof(buffer), format, args);
        va_end(args);
        if (length >= 0)
            s_api->print(buffer);
    }

    void execute(const char* command)
    {
        if (s_api != nullptr)
            s_api->execute_command(command);
    }

    const char* sl_convert_to_string(unsigned int stringId)
    {
        return s_api != nullptr ? s_api->sl_convert_to_string(stringId) : nullptr;
    }

    namespace scr
    {
        int get_num_param()
        {
            return arg_count();
        }

        int get_int(int index)
        {
            return s_api != nullptr ? s_api->scr_get_int(index) : 0;
        }

        float get_float(int index)
        {
            return s_api != nullptr ? s_api->scr_get_float(index) : 0.0f;
        }

        const char* get_string(int index)
        {
            return s_api != nullptr ? s_api->scr_get_string(index) : nullptr;
        }

        const char* get_istring(int index)
        {
            return s_api != nullptr ? s_api->scr_get_istring(index) : nullptr;
        }

        unsigned int get_const_string(int index)
        {
            return s_api != nullptr ? s_api->scr_get_const_string(index) : 0;
        }

        unsigned int get_const_lowercase_string(int index)
        {
            return s_api != nullptr ? s_api->scr_get_const_lowercase_string(index) : 0;
        }

        unsigned int get_const_istring(int index)
        {
            return s_api != nullptr ? s_api->scr_get_const_istring(index) : 0;
        }

        void get_vector(int index, float out[3])
        {
            out[0] = out[1] = out[2] = 0.0f;
            if (s_api != nullptr)
                s_api->scr_get_vector(index, out);
        }

        entref get_entity_ref(int index)
        {
            entref result{};
            if (s_api != nullptr)
                s_api->scr_get_entity_ref(index, &result);
            return result;
        }

        unsigned int get_object(int index)
        {
            return s_api != nullptr ? s_api->scr_get_object(index) : 0;
        }

        int get_func(int index)
        {
            return s_api != nullptr ? s_api->scr_get_func(index) : 0;
        }

        value_type get_type(int index)
        {
            return static_cast<value_type>(s_api != nullptr ? s_api->scr_get_type(index) : T6SP_TYPE_UNDEFINED);
        }

        const char* get_type_name(int index)
        {
            return s_api != nullptr ? s_api->scr_get_type_name(index) : nullptr;
        }

        object_type get_pointer_type(int index)
        {
            return static_cast<object_type>(s_api != nullptr ? s_api->scr_get_pointer_type(index) : 0);
        }

        void add_int(int value)
        {
            return_int(value);
        }

        void add_float(float value)
        {
            return_float(value);
        }

        void add_bool(bool value)
        {
            if (s_api != nullptr)
                s_api->add_bool(value ? 1 : 0);
        }

        void add_string(const char* value)
        {
            return_string(value);
        }

        void add_istring(const char* value)
        {
            if (s_api != nullptr)
                s_api->add_istring(value);
        }

        void add_const_string(unsigned int stringId)
        {
            if (s_api != nullptr)
                s_api->add_const_string(stringId);
        }

        void add_vector(const float value[3])
        {
            if (s_api != nullptr)
                s_api->add_vector(value);
        }

        void add_entity(entref entity)
        {
            if (s_api != nullptr)
                s_api->add_entity(entity);
        }

        void add_object(unsigned int objectId)
        {
            if (s_api != nullptr)
                s_api->add_object(objectId);
        }

        void add_struct()
        {
            if (s_api != nullptr)
                s_api->add_struct();
        }

        void add_undefined()
        {
            return_undefined();
        }

        void make_array()
        {
            if (s_api != nullptr)
                s_api->make_array();
        }

        void add_array()
        {
            if (s_api != nullptr)
                s_api->add_array();
        }

        void add_array_string_indexed(const char* key)
        {
            if (s_api != nullptr)
                s_api->add_array_string_indexed(key);
        }
    }

    namespace killcam
    {
        bool start(int milliseconds)
        {
            return s_api != nullptr && s_api->killcam_start(milliseconds) != 0;
        }

        void stop()
        {
            if (s_api != nullptr)
                s_api->killcam_stop();
        }

        bool track(entref entity)
        {
            return s_api != nullptr && s_api->killcam_track(entity) != 0;
        }

        bool untrack(entref entity)
        {
            return s_api != nullptr && s_api->killcam_untrack(entity) != 0;
        }

        bool focus(entref entity)
        {
            return s_api != nullptr && s_api->killcam_focus(entity) != 0;
        }

        void queue()
        {
            if (s_api != nullptr)
                s_api->killcam_queue();
        }

        bool pending()
        {
            return s_api != nullptr && s_api->killcam_pending() != 0;
        }

        int resume(int milliseconds, int afterKillMs)
        {
            return s_api != nullptr ? s_api->killcam_resume(milliseconds, afterKillMs) : -1;
        }
    }
}

T6SP_MOD_EXPORT int __cdecl t6sp_mod_init(const t6sp_api* api)
{
    if (api == nullptr || api->version < T6SP_SDK_VERSION || api->size < sizeof(t6sp_api))
        return 0;

    t6sp::s_api = api;
    return t6sp::on_load() ? 1 : 0;
}
