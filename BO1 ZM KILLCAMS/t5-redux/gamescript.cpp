#include "pch.h"
#include "gamescript.h"
#include "killcam.h"

#include <cctype>
#include <string>
#include <unordered_map>

namespace gamescript
{
    // Server-instance lookups the script compiler calls for every builtin name
    // (sub_8A0270 / sub_8A04A0 when the script instance is 0).
    constexpr std::uintptr_t scr_get_function_addr = 0x52BF80;
    constexpr std::uintptr_t scr_get_method_addr = 0x68A640;

    // Client fields: the table GScr_AddFieldsForClient (sub_5E60E0) registers, and the get/set
    // dispatch for ids tagged client_field_tag.
    constexpr std::uintptr_t add_client_fields_addr = 0x5E60E0;
    constexpr std::uintptr_t get_entity_field_addr = 0x555F40;
    constexpr std::uintptr_t set_client_field_addr = 0x60A190;
    constexpr std::uintptr_t scr_add_class_field_addr = 0x60F840;
    constexpr std::uintptr_t client_fields_addr = 0xA527A8;
    constexpr std::size_t client_field_size = 0x1C;
    constexpr int field_tag_mask = 0xE000;
    constexpr int client_field_tag = 0x6000;
    constexpr int field_index_mask = 0xFFFF1FFF;
    constexpr int class_entity = 0;

    constexpr std::uintptr_t scr_get_int_addr = 0x4C1BB0;
    constexpr std::uintptr_t scr_get_float_addr = 0x473380;
    constexpr std::uintptr_t scr_get_string_addr = 0x43B860;
    constexpr std::uintptr_t scr_add_int_addr = 0x45DBB0;
    constexpr std::uintptr_t scr_error_addr = 0x644900;
    constexpr std::uintptr_t scr_param_count_addr = 0x32C8754;
    constexpr std::uintptr_t g_entities_addr = 0x1A796F8;
    constexpr std::size_t gentity_size = 0x34C;
    constexpr std::size_t gentity_client_offset = 0x13C;
    constexpr int max_clients = 4;
    constexpr int max_entities = 1024;

    constexpr int script_instance_server = 0;

    using scr_get_builtin_fn = void*(__cdecl*)(const char** name, int* developer);
    using scr_get_int_fn = int(__cdecl*)(unsigned int index, int inst);
    using scr_get_float_fn = float(__cdecl*)(unsigned int index, int inst);
    using scr_get_string_fn = const char*(__cdecl*)(unsigned int index, int inst);
    using scr_add_int_fn = void(__cdecl*)(int value, int inst);
    using scr_error_fn = void(__cdecl*)(const char* message, int inst);
    using scr_add_class_field_fn = void(__cdecl*)(int classNum, const char* name, unsigned int id, int inst);

    struct client_field
    {
        const char* name;
        void(__cdecl* set)(int clientNum);
        void(__cdecl* get)(int clientNum);
    };

    static std::unordered_map<std::string, builtin_function> s_functions;
    static std::unordered_map<std::string, builtin_method> s_methods;
    static std::vector<client_field> s_clientFields;
    static int s_engineClientFieldCount = 0;
    static utils::detour s_getFunctionDetour;
    static utils::detour s_getMethodDetour;
    static utils::detour s_addClientFieldsDetour;
    static utils::detour s_getEntityFieldDetour;
    static utils::detour s_setClientFieldDetour;

    void add_function(const char* name, builtin_function function)
    {
        s_functions.emplace(name, function);
    }

    void add_method(const char* name, builtin_method method)
    {
        s_methods.emplace(name, method);
    }

    int num_params()
    {
        return *reinterpret_cast<const int*>(scr_param_count_addr);
    }

    int get_int(int index)
    {
        return reinterpret_cast<scr_get_int_fn>(scr_get_int_addr)(index, script_instance_server);
    }

    float get_float(int index)
    {
        return reinterpret_cast<scr_get_float_fn>(scr_get_float_addr)(index, script_instance_server);
    }

    const char* get_string(int index)
    {
        return reinterpret_cast<scr_get_string_fn>(scr_get_string_addr)(index, script_instance_server);
    }

    void add_int(int value)
    {
        reinterpret_cast<scr_add_int_fn>(scr_add_int_addr)(value, script_instance_server);
    }

    void error(const char* message)
    {
        reinterpret_cast<scr_error_fn>(scr_error_addr)(message, 0);
    }

    static std::uintptr_t client_of(int entityNumber)
    {
        return *reinterpret_cast<const std::uintptr_t*>(g_entities_addr + entityNumber * gentity_size + gentity_client_offset);
    }

    static int client_number(std::uintptr_t client)
    {
        for (int i = 0; i < max_clients; ++i)
        {
            if (client_of(i) == client)
                return i;
        }
        return -1;
    }

    static int engine_client_field_count()
    {
        int count = 0;
        while (*reinterpret_cast<const char* const*>(client_fields_addr + count * client_field_size))
            ++count;
        return count;
    }

    static const client_field* custom_client_field(int index)
    {
        const int custom = index - s_engineClientFieldCount;
        return custom >= 0 && custom < static_cast<int>(s_clientFields.size()) ? &s_clientFields[custom] : nullptr;
    }

    // GSC names are case-insensitive; builtins are registered lowercase.
    static std::string lowercase(const char* name)
    {
        std::string result = name ? name : "";
        for (char& c : result)
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return result;
    }

    static void* __cdecl scr_get_function_hook(const char** name, int* developer)
    {
        const auto it = s_functions.find(lowercase(*name));
        if (it == s_functions.end())
            return s_getFunctionDetour.invoke<void*>(name, developer);
        *name = it->first.c_str();
        *developer = 0;
        return reinterpret_cast<void*>(it->second);
    }

    static void* __cdecl scr_get_method_hook(const char** name, int* developer)
    {
        const auto it = s_methods.find(lowercase(*name));
        if (it == s_methods.end())
            return s_getMethodDetour.invoke<void*>(name, developer);
        *name = it->first.c_str();
        *developer = 0;
        return reinterpret_cast<void*>(it->second);
    }

    // Appends the custom client fields after the engine's, with the same id scheme.
    static void __cdecl add_client_fields_hook()
    {
        s_addClientFieldsDetour.invoke<void>();
        s_engineClientFieldCount = engine_client_field_count();
        for (std::size_t i = 0; i < s_clientFields.size(); ++i)
        {
            const unsigned int id = static_cast<unsigned int>(s_engineClientFieldCount + i) | client_field_tag;
            reinterpret_cast<scr_add_class_field_fn>(scr_add_class_field_addr)(class_entity, s_clientFields[i].name, id, script_instance_server);
        }
    }

    static int __cdecl get_entity_field_hook(int entityNumber, int fieldId)
    {
        if ((fieldId & field_tag_mask) == client_field_tag && entityNumber < max_clients)
        {
            if (const client_field* const field = custom_client_field(fieldId & field_index_mask))
            {
                if (client_of(entityNumber))
                    field->get(entityNumber);
                return 0;
            }
        }
        return s_getEntityFieldDetour.invoke<int>(entityNumber, fieldId);
    }

    static int __cdecl set_client_field_hook(std::uintptr_t client, int index)
    {
        if (const client_field* const field = custom_client_field(index))
        {
            const int clientNum = client_number(client);
            if (clientNum >= 0)
                field->set(clientNum);
            return 0;
        }
        return s_setClientFieldDetour.invoke<int>(client, index);
    }

    // ClientScr_SetKillCamEntity: -1 or a valid entity number.
    static int get_entity_number_value(const char* error_message)
    {
        const int value = get_int(0);
        if (value < -1 || value >= max_entities)
        {
            error(error_message);
            return -1;
        }
        return value;
    }

    static void __cdecl set_killcamentity(int clientNum)
    {
        killcam::set_entity(clientNum, get_entity_number_value("killcamentity can only be set to -1, or a valid entity number"));
    }

    static void __cdecl get_killcamentity(int clientNum)
    {
        add_int(killcam::entity(clientNum));
    }

    static void __cdecl set_killcamentitylookat(int clientNum)
    {
        killcam::set_look_at(clientNum, get_entity_number_value("killcamentitylookat can only be set to -1, or a valid entity number"));
    }

    static void __cdecl get_killcamentitylookat(int clientNum)
    {
        add_int(killcam::look_at(clientNum));
    }

    // killcam_start(<milliseconds>): rewinds and replays the last milliseconds; returns true if started.
    static void __cdecl killcam_start_builtin()
    {
        add_int(killcam::start(get_int(0)) ? 1 : 0);
    }

    static void __cdecl killcam_stop_builtin()
    {
        killcam::stop();
    }

    // killcam_queue(): marks the kill now, so a later killcam_resume replays this moment, even
    // after a checkpoint load.
    static void __cdecl killcam_queue_builtin()
    {
        killcam::queue();
    }

    static void __cdecl killcam_pending_builtin()
    {
        add_int(killcam::pending() ? 1 : 0);
    }

    // killcam_resume(<milliseconds>, <after kill milliseconds>): replays the queued kill; returns
    // the ms into the replay at which the kill happens, or -1.
    static void __cdecl killcam_resume_builtin()
    {
        add_int(killcam::resume(get_int(0), get_int(1)));
    }

    class component final : public component_interface
    {
    public:
        void pre_startup() override
        {
            add_function("killcam_start", &killcam_start_builtin);
            add_function("killcam_stop", &killcam_stop_builtin);
            add_function("killcam_queue", &killcam_queue_builtin);
            add_function("killcam_pending", &killcam_pending_builtin);
            add_function("killcam_resume", &killcam_resume_builtin);
            s_clientFields.push_back({ "killcamentity", &set_killcamentity, &get_killcamentity });
            s_clientFields.push_back({ "killcamentitylookat", &set_killcamentitylookat, &get_killcamentitylookat });
            s_engineClientFieldCount = engine_client_field_count();

            const bool functionOk = s_getFunctionDetour.attach(reinterpret_cast<void*>(scr_get_function_addr), reinterpret_cast<void*>(&scr_get_function_hook));
            const bool methodOk = s_getMethodDetour.attach(reinterpret_cast<void*>(scr_get_method_addr), reinterpret_cast<void*>(&scr_get_method_hook));
            const bool fieldsOk = s_addClientFieldsDetour.attach(reinterpret_cast<void*>(add_client_fields_addr), reinterpret_cast<void*>(&add_client_fields_hook))
                && s_getEntityFieldDetour.attach(reinterpret_cast<void*>(get_entity_field_addr), reinterpret_cast<void*>(&get_entity_field_hook))
                && s_setClientFieldDetour.attach(reinterpret_cast<void*>(set_client_field_addr), reinterpret_cast<void*>(&set_client_field_hook));
            diag_log(__FUNCTION__ " Scr_GetFunction hook %s, Scr_GetMethod hook %s, client field hooks %s (%d engine fields)\n",
                functionOk ? "true" : "false", methodOk ? "true" : "false", fieldsOk ? "true" : "false", s_engineClientFieldCount);
        }

        void pre_shutdown() override
        {
            s_setClientFieldDetour.detach();
            s_getEntityFieldDetour.detach();
            s_addClientFieldsDetour.detach();
            s_getMethodDetour.detach();
            s_getFunctionDetour.detach();
        }
    };
}

REGISTER_COMPONENT(gamescript::component)
