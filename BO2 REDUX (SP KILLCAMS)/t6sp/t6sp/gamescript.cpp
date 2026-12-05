#include "pch.h"
#include "gamescript.h"
#include "killcam.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <string>
#include <unordered_map>

namespace function
{
    std::unordered_map<std::string, BuiltinFunctionDef> registered_functions;

    BuiltinFunctionDef* find(const std::string& name)
    {
        auto itr = registered_functions.find(name);
        if (itr != registered_functions.end())
            return &itr->second;

        return nullptr;
    }

    void add(const char* name, void(__cdecl* f)(), int min, int max)
    {
        if (find(name) != nullptr)
            return;

        registered_functions[name] = {};
        auto itr = registered_functions.find(name);

        itr->second.actionString = itr->first.c_str();
        itr->second.type = 0;
        itr->second.actionFunc = f;
        itr->second.minArgs = min;
        itr->second.maxArgs = max;
    }
}

namespace method
{
    std::unordered_map<std::string, BuiltinMethodDef> registered_methods;

    BuiltinMethodDef* find(const std::string& name)
    {
        auto itr = registered_methods.find(name);
        if (itr != registered_methods.end())
            return &itr->second;

        return nullptr;
    }

    void add(const char* name, void(__cdecl* f)(scr_entref_t), int min, int max)
    {
        if (find(name) != nullptr)
            return;

        registered_methods[name] = {};
        auto itr = registered_methods.find(name);

        itr->second.actionString = itr->first.c_str();
        itr->second.type = 0;
        itr->second.actionFunc = f;
        itr->second.minArgs = min;
        itr->second.maxArgs = max;
    }
}

namespace gamescript
{
    constexpr std::uintptr_t scr_get_function_addr = 0x7D7320;
    constexpr std::uintptr_t scr_get_function_resume_addr = 0x7D7326;

    constexpr std::uintptr_t player_get_method_addr = 0x604B20;
    constexpr std::uintptr_t player_get_method_resume_addr = 0x604B26;

    utils::detour Scr_ShutdownSystem;

    __declspec(naked) void* __cdecl scr_get_function_original(const char** /*pName*/, int* /*type*/, int* /*min_args*/, int* /*max_args*/)
    {
        __asm
        {
            push ebx
            push ebp
            mov ebp, [esp + 0Ch]
            jmp scr_get_function_resume_addr
        }
    }

    __declspec(naked) void* __cdecl player_get_method_original(const char** /*pName*/, int* /*type*/, int* /*min_args*/, int* /*max_args*/)
    {
        __asm
        {
            push ebx
            push ebp
            mov ebp, [esp + 0Ch]
            jmp player_get_method_resume_addr
        }
    }

    static void* __cdecl player_get_method_hook(const char** pName, int* type, int* min_args, int* max_args)
    {
        auto func = method::find(*pName);
        if (func == nullptr)
            return player_get_method_original(pName, type, min_args, max_args);

        *pName = func->actionString;
        *type = func->type;
        *min_args = func->minArgs;
        *max_args = func->maxArgs;
        return reinterpret_cast<void*>(func->actionFunc);
    }

    static void* __cdecl scr_get_function_hook(const char** pName, int* type, int* min_args, int* max_args)
    {
        auto func = function::find(*pName);
        if (func == nullptr)
            return scr_get_function_original(pName, type, min_args, max_args);

        *pName = func->actionString;
        *type = func->type;
        *min_args = func->minArgs;
        *max_args = func->maxArgs;
        return reinterpret_cast<void*>(func->actionFunc);
    }

    namespace custom_builtin
    {
        constexpr std::uintptr_t vm_execute_call_dispatch_addr = 0x7EF0BC;
        constexpr std::uintptr_t vm_execute_call_resume_addr = 0x7EF0C2;

        static std::unordered_map<int, int> replaced_functions;

        static int s_replacedTarget = 0;
        extern "C" int __cdecl get_replaced_func_pos(int pos)
        {
            const auto it = replaced_functions.find(pos);
            if (it != replaced_functions.end())
            {
                diag_log(__FUNCTION__ " replacefunc: hook fired, redirecting %X -> %X\n", pos, it->second);
                return it->second;
            }
            return pos;
        }

        __declspec(naked) void vm_execute_call_hook()
        {
            __asm
            {
                pushad

                push ebx
                call get_replaced_func_pos
                add esp, 4
                mov s_replacedTarget, eax

                popad

                mov ebx, s_replacedTarget

                mov ecx, [ebp + 68h]
                mov edx, [ebp + 58h]

                jmp vm_execute_call_resume_addr
            }
        }

        void scr_shutdown_system(scriptInstance_t inst, int sys, int bComplete)
        {/*
            if (!bComplete)
            {
                if(!replaced_functions.empty())
                {
                    printf(
                        __FUNCTION__ " replacefunc: before=%u\n",
                        static_cast<unsigned int>(replaced_functions.size())
                    );

                    for (auto it = replaced_functions.begin(); it != replaced_functions.end(); ++it)
                    {
                        printf(
                            __FUNCTION__ " replacefunc: removing %p -> %p\n",
                            it->first,
                            it->second
                        );
                    }

                    replaced_functions.clear();

                    printf(
                        __FUNCTION__ " replacefunc: after=%u\n",
                        static_cast<unsigned int>(replaced_functions.size())
                    );
                }
            }*/

            Scr_ShutdownSystem.invoke<void>(inst, sys, bComplete);
        }

        static void __cdecl replacefunc_builtin()
        {
            auto* const original = get_arg(SCRIPTINSTANCE_SERVER, 0);
            auto* const replacement = get_arg(SCRIPTINSTANCE_SERVER, 1);

            if (original->type == var_function && replacement->type == var_function)
            {
                replaced_functions[original->payload] = replacement->payload;
                diag_log(__FUNCTION__ " replacefunc: %X -> %X\n", original->payload, replacement->payload);
            }
        }

        static void __cdecl printf_builtin()
        {
            const int numArgs = Scr_GetNumParam(SCRIPTINSTANCE_SERVER);

            std::string output;
            for (int i = 0; i < numArgs; ++i)
            {
                auto* const arg = get_arg(SCRIPTINSTANCE_SERVER, i);

                switch (arg->type)
                {
                case var_string:
                    output += get_string(arg->payload);
                    break;
                case var_int:
                    output += std::to_string(arg->payload);
                    break;
                case var_float:
                {
                    float value;
                    std::memcpy(&value, &arg->payload, sizeof(value));
                    output += std::to_string(value);
                    break;
                }
                case var_undefined:
                    output += "undefined";
                    break;
                default:
                    output += "<type " + std::to_string(arg->type) + ">";
                    break;
                }

                if (i + 1 < numArgs)
                    output += ' ';
            }

            printf("%s\n", output.c_str());
        }


        void to_upper()
        {
            std::string s = Scr_GetString(SCRIPTINSTANCE_SERVER, 0);
            std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
            Scr_AddString(SCRIPTINSTANCE_SERVER, s.c_str());
        }

        void to_lower()
        {
            std::string s = Scr_GetString(SCRIPTINSTANCE_SERVER, 0);
            std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            Scr_AddString(SCRIPTINSTANCE_SERVER, s.c_str());
        }
    }

    namespace client_field
    {
        constexpr std::uintptr_t add_client_fields_addr = 0x5FD5A0;
        constexpr std::uintptr_t get_entity_field_addr = 0x640950;
        constexpr std::uintptr_t set_client_field_addr = 0x5FD5E0;
        constexpr std::uintptr_t scr_add_class_field_addr = 0x7E6A90;
        constexpr std::uintptr_t client_fields_addr = 0xA2BDD0;
        constexpr std::size_t client_field_size = 0x20;
        constexpr int field_tag_mask = 0xE000;
        constexpr int client_field_tag = 0x6000;
        constexpr int field_index_mask = 0xFFFF1FFF;
        constexpr int class_entity = 0;

        constexpr std::uintptr_t scr_get_int_addr = 0x7F1DA0;
        constexpr std::uintptr_t scr_add_int_addr = 0x7EC970;
        constexpr std::uintptr_t scr_error_addr = 0x7ECFE0;
        constexpr std::uintptr_t g_entities_addr = 0x1D731F8;
        constexpr std::size_t gentity_size = 0x370;
        constexpr std::size_t gentity_client_offset = 0x158;
        constexpr int max_clients = 1;
        constexpr int max_entities = 1024;

        using scr_get_int_fn = int(__cdecl*)(scriptInstance_t inst, unsigned int index);
        using scr_add_int_fn = void(__cdecl*)(scriptInstance_t inst, int value);
        using scr_error_fn = void(__cdecl*)(scriptInstance_t inst, const char* message, bool terminal);
        using scr_add_class_field_fn = void(__cdecl*)(scriptInstance_t inst, int classNum, const char* name, unsigned int id);

        struct custom_field
        {
            const char* name;
            void(__cdecl* set)(int clientNum);
            void(__cdecl* get)(int clientNum);
        };

        static std::vector<custom_field> s_fields;
        static int s_engineFieldCount = 0;
        static utils::detour s_addClientFieldsDetour;
        static utils::detour s_getEntityFieldDetour;
        static utils::detour s_setClientFieldDetour;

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

        static int engine_field_count()
        {
            int count = 0;
            while (*reinterpret_cast<const char* const*>(client_fields_addr + count * client_field_size))
                ++count;
            return count;
        }

        static const custom_field* find(int index)
        {
            const int custom = index - s_engineFieldCount;
            return custom >= 0 && custom < static_cast<int>(s_fields.size()) ? &s_fields[custom] : nullptr;
        }

        static void __cdecl add_client_fields_hook()
        {
            s_addClientFieldsDetour.invoke<void>();
            s_engineFieldCount = engine_field_count();
            for (std::size_t i = 0; i < s_fields.size(); ++i)
            {
                const unsigned int id = static_cast<unsigned int>(s_engineFieldCount + i) | client_field_tag;
                reinterpret_cast<scr_add_class_field_fn>(scr_add_class_field_addr)(SCRIPTINSTANCE_SERVER, class_entity, s_fields[i].name, id);
            }
        }

        static void* __cdecl get_entity_field_hook(int entityNumber, int fieldId)
        {
            if ((fieldId & field_tag_mask) == client_field_tag && entityNumber >= 0 && entityNumber < max_clients)
            {
                if (const custom_field* const field = find(fieldId & field_index_mask))
                {
                    if (client_of(entityNumber))
                        field->get(entityNumber);
                    return nullptr;
                }
            }
            return s_getEntityFieldDetour.invoke<void*>(entityNumber, fieldId);
        }

        static void* __cdecl set_client_field_hook(std::uintptr_t client, int index)
        {
            if (const custom_field* const field = find(index))
            {
                const int clientNum = client_number(client);
                if (clientNum >= 0)
                    field->set(clientNum);
                return nullptr;
            }
            return s_setClientFieldDetour.invoke<void*>(client, index);
        }

        static int get_entity_number_value(const char* errorMessage)
        {
            const int value = reinterpret_cast<scr_get_int_fn>(scr_get_int_addr)(SCRIPTINSTANCE_SERVER, 0);
            if (value < -1 || value >= max_entities)
            {
                reinterpret_cast<scr_error_fn>(scr_error_addr)(SCRIPTINSTANCE_SERVER, errorMessage, false);
                return -1;
            }
            return value;
        }

        static void add_int(int value)
        {
            reinterpret_cast<scr_add_int_fn>(scr_add_int_addr)(SCRIPTINSTANCE_SERVER, value);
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

        static bool attach()
        {
            s_fields.push_back({ "killcamentity", &set_killcamentity, &get_killcamentity });
            s_fields.push_back({ "killcamentitylookat", &set_killcamentitylookat, &get_killcamentitylookat });
            s_engineFieldCount = engine_field_count();

            return s_addClientFieldsDetour.attach(reinterpret_cast<void*>(add_client_fields_addr), reinterpret_cast<void*>(&add_client_fields_hook))
                && s_getEntityFieldDetour.attach(reinterpret_cast<void*>(get_entity_field_addr), reinterpret_cast<void*>(&get_entity_field_hook))
                && s_setClientFieldDetour.attach(reinterpret_cast<void*>(set_client_field_addr), reinterpret_cast<void*>(&set_client_field_hook));
        }

        static void detach()
        {
            s_setClientFieldDetour.detach();
            s_getEntityFieldDetour.detach();
            s_addClientFieldsDetour.detach();
        }
    }

    class component final : public component_interface
    {
    public:
        void pre_startup() override
        {
            // custom method / function handling
            utils::hook::jump(scr_get_function_addr, reinterpret_cast<void*>(&scr_get_function_hook));
            utils::hook::jump(player_get_method_addr, reinterpret_cast<void*>(&player_get_method_hook));

            // replace func
			Scr_ShutdownSystem.attach(reinterpret_cast<void*>(0x7EC790), reinterpret_cast<void*>(&custom_builtin::scr_shutdown_system));
            utils::hook::jump(custom_builtin::vm_execute_call_dispatch_addr, reinterpret_cast<void*>(&custom_builtin::vm_execute_call_hook));

            const bool fieldsOk = client_field::attach();
            diag_log(__FUNCTION__ " client field hooks %s (%d engine fields)\n", fieldsOk ? "true" : "false", client_field::s_engineFieldCount);
        }

        void post_startup() override
        {
            function::add("replacefunc", custom_builtin::replacefunc_builtin, 2, 2);
            function::add("print", custom_builtin::printf_builtin);
            function::add("toupper", custom_builtin::to_upper);
            function::add("tolower", custom_builtin::to_lower);
        }
        
        void pre_shutdown() override
        {
            utils::hook::restore(scr_get_function_addr);
            utils::hook::restore(player_get_method_addr);

            utils::hook::restore(custom_builtin::vm_execute_call_dispatch_addr);
            Scr_ShutdownSystem.detach();
            client_field::detach();
        }
    };
}

REGISTER_COMPONENT(gamescript::component)
