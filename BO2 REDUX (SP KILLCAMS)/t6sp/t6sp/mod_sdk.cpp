#include "pch.h"
#include "mods.h"
#include "mod_sdk.h"

#include <cstddef>
#include <cstring>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

#include "gamescript.h"
#include "killcam.h"
#include "../sdk/include/t6sp_sdk.h"

namespace mod_sdk
{
    constexpr const char* module_file = "mod.dll";
    constexpr const char* inject_arg = "--inject";
    constexpr DWORD launcher_timeout_ms = 30000;
    constexpr std::uintptr_t scr_add_int_addr = 0x7EC970;
    constexpr std::uintptr_t scr_add_float_addr = 0x7EC9E0;
    constexpr std::uintptr_t scr_add_undefined_addr = 0x7ECAC0;
    constexpr std::uintptr_t scr_add_object_addr = 0x7ECB20;
    constexpr std::uintptr_t scr_add_entity_num_addr = 0x7ECBA0;
    constexpr std::uintptr_t scr_add_struct_addr = 0x7ECBD0;
    constexpr std::uintptr_t scr_add_istring_addr = 0x7ECC70;
    constexpr std::uintptr_t scr_add_const_string_addr = 0x7ECCE0;
    constexpr std::uintptr_t scr_add_vector_addr = 0x7ECD60;
    constexpr std::uintptr_t scr_make_array_addr = 0x7ECEB0;
    constexpr std::uintptr_t scr_add_array_addr = 0x7ECF20;
    constexpr std::uintptr_t scr_add_array_string_indexed_addr = 0x7ECF80;
    constexpr std::uintptr_t scr_get_int_addr = 0x7F1DA0;
    constexpr std::uintptr_t scr_get_float_addr = 0x7F2070;
    constexpr std::uintptr_t scr_get_const_string_addr = 0x7F2140;
    constexpr std::uintptr_t scr_get_const_lowercase_string_addr = 0x7F21F0;
    constexpr std::uintptr_t scr_get_const_istring_addr = 0x7F23F0;
    constexpr std::uintptr_t scr_get_istring_addr = 0x7F24B0;
    constexpr std::uintptr_t scr_get_vector_addr = 0x7F24D0;
    constexpr std::uintptr_t scr_get_func_addr = 0x7F25A0;
    constexpr std::uintptr_t scr_get_entity_ref_addr = 0x7F2660;
    constexpr std::uintptr_t scr_get_object_addr = 0x7F2790;
    constexpr std::uintptr_t scr_get_type_addr = 0x7F2850;
    constexpr std::uintptr_t scr_get_type_name_addr = 0x7F28A0;
    constexpr std::uintptr_t scr_get_pointer_type_addr = 0x7F2900;
    constexpr std::uintptr_t get_object_type_addr = 0x7E6930;
    constexpr std::uintptr_t sl_convert_to_string_addr = 0x7E3A00;
    constexpr std::uintptr_t sl_get_string_addr = 0x7E4450;
    constexpr std::uintptr_t vm_in_param_count_addr = 0x2E8A760;
    constexpr std::size_t vm_instance_stride = 4266 * 4;

    using scr_add_int_fn = void(__cdecl*)(scriptInstance_t inst, int value);
    using scr_add_float_fn = void(__cdecl*)(scriptInstance_t inst, float value);
    using scr_add_undefined_fn = void(__cdecl*)(scriptInstance_t inst);
    using scr_add_object_fn = void(__cdecl*)(scriptInstance_t inst, unsigned int id);
    using scr_add_entity_num_fn = void(__cdecl*)(scriptInstance_t inst, int entnum, unsigned int classnum, int client);
    using scr_add_string_fn = void(__cdecl*)(scriptInstance_t inst, const char* value);
    using scr_add_const_string_fn = void(__cdecl*)(scriptInstance_t inst, unsigned int stringId);
    using scr_add_vector_fn = void(__cdecl*)(scriptInstance_t inst, const float* value);
    using scr_add_string_indexed_fn = void(__cdecl*)(scriptInstance_t inst, unsigned int stringId);
    using scr_get_int_fn = int(__cdecl*)(scriptInstance_t inst, unsigned int index);
    using scr_get_float_fn = float(__cdecl*)(scriptInstance_t inst, unsigned int index);
    using scr_get_unsigned_fn = unsigned int(__cdecl*)(scriptInstance_t inst, unsigned int index);
    using scr_get_text_fn = const char*(__cdecl*)(scriptInstance_t inst, unsigned int index);
    using scr_get_vector_fn = void(__cdecl*)(scriptInstance_t inst, unsigned int index, float* out);
    using scr_get_entity_ref_fn = std::uint64_t(__cdecl*)(scriptInstance_t inst, unsigned int index);
    using get_object_type_fn = int(__cdecl*)(scriptInstance_t inst, unsigned int id);
    using sl_convert_to_string_fn = const char*(__cdecl*)(unsigned int stringId);
    using sl_get_string_fn = unsigned int(__cdecl*)(const char* value, int user);

    static_assert(sizeof(t6sp_entref) == sizeof(scr_entref_t), "t6sp_entref must match scr_entref_t");
    static_assert(offsetof(t6sp_entref, classnum) == offsetof(scr_entref_t, classnum), "t6sp_entref must match scr_entref_t");
    static_assert(offsetof(t6sp_entref, client) == offsetof(scr_entref_t, client), "t6sp_entref must match scr_entref_t");

    static bool is_valid_builtin_name(const char* name)
    {
        return name != nullptr && name[0] != '\0' && std::strlen(name) < 256;
    }

    static int __cdecl add_function(const char* name, t6sp_function callback, int minArgs, int maxArgs)
    {
        if (!is_valid_builtin_name(name) || callback == nullptr || minArgs < 0 || maxArgs < minArgs)
            return 0;
        if (function::find(name) != nullptr || method::find(name) != nullptr)
        {
            diag_log(__FUNCTION__ " '%s' is already registered\n", name);
            return 0;
        }
        function::add(name, callback, minArgs, maxArgs);
        return 1;
    }

    static int __cdecl add_method(const char* name, t6sp_method callback, int minArgs, int maxArgs)
    {
        if (!is_valid_builtin_name(name) || callback == nullptr || minArgs < 0 || maxArgs < minArgs)
            return 0;
        if (function::find(name) != nullptr || method::find(name) != nullptr)
        {
            diag_log(__FUNCTION__ " '%s' is already registered\n", name);
            return 0;
        }
        method::add(name, reinterpret_cast<void(__cdecl*)(scr_entref_t)>(callback), minArgs, maxArgs);
        return 1;
    }

    static int __cdecl get_arg_count()
    {
        return Scr_GetNumParam(SCRIPTINSTANCE_SERVER);
    }

    static const gamescript::custom_builtin::vm_value* find_arg(int index)
    {
        if (index < 0 || index >= get_arg_count())
            return nullptr;
        return gamescript::custom_builtin::get_arg(SCRIPTINSTANCE_SERVER, static_cast<unsigned int>(index));
    }

    static int __cdecl get_arg_type(int index)
    {
        const auto* const arg = find_arg(index);
        return arg != nullptr ? arg->type : T6SP_TYPE_UNDEFINED;
    }

    static float payload_to_float(int payload)
    {
        float value;
        std::memcpy(&value, &payload, sizeof(value));
        return value;
    }

    static int __cdecl get_int(int index)
    {
        const auto* const arg = find_arg(index);
        if (arg == nullptr)
            return 0;
        if (arg->type == T6SP_TYPE_INT)
            return arg->payload;
        if (arg->type == T6SP_TYPE_FLOAT)
            return static_cast<int>(payload_to_float(arg->payload));
        return 0;
    }

    static float __cdecl get_float(int index)
    {
        const auto* const arg = find_arg(index);
        if (arg == nullptr)
            return 0.0f;
        if (arg->type == T6SP_TYPE_FLOAT)
            return payload_to_float(arg->payload);
        if (arg->type == T6SP_TYPE_INT)
            return static_cast<float>(arg->payload);
        return 0.0f;
    }

    static const char* __cdecl get_string(int index)
    {
        const auto* const arg = find_arg(index);
        if (arg == nullptr || arg->type != T6SP_TYPE_STRING)
            return nullptr;
        return gamescript::custom_builtin::get_string(arg->payload);
    }

    static void __cdecl return_int(int value)
    {
        reinterpret_cast<scr_add_int_fn>(scr_add_int_addr)(SCRIPTINSTANCE_SERVER, value);
    }

    static void __cdecl return_float(float value)
    {
        reinterpret_cast<scr_add_float_fn>(scr_add_float_addr)(SCRIPTINSTANCE_SERVER, value);
    }

    static void __cdecl return_string(const char* value)
    {
        Scr_AddString(SCRIPTINSTANCE_SERVER, value != nullptr ? value : "");
    }

    static void __cdecl return_undefined()
    {
        reinterpret_cast<scr_add_undefined_fn>(scr_add_undefined_addr)(SCRIPTINSTANCE_SERVER);
    }

    static void __cdecl print(const char* text)
    {
        if (text != nullptr)
            diag_log("%s\n", text);
    }

    static void __cdecl execute_command(const char* text)
    {
        if (text != nullptr && text[0] != '\0')
            Cbuf_AddText(0, text);
    }

    static unsigned int to_param_index(int index)
    {
        return static_cast<unsigned int>(index);
    }

    static int __cdecl scr_get_int(int index)
    {
        return reinterpret_cast<scr_get_int_fn>(scr_get_int_addr)(SCRIPTINSTANCE_SERVER, to_param_index(index));
    }

    static float __cdecl scr_get_float(int index)
    {
        return reinterpret_cast<scr_get_float_fn>(scr_get_float_addr)(SCRIPTINSTANCE_SERVER, to_param_index(index));
    }

    static const char* __cdecl scr_get_string(int index)
    {
        return Scr_GetString(SCRIPTINSTANCE_SERVER, static_cast<int>(to_param_index(index)));
    }

    static const char* __cdecl scr_get_istring(int index)
    {
        return reinterpret_cast<scr_get_text_fn>(scr_get_istring_addr)(SCRIPTINSTANCE_SERVER, to_param_index(index));
    }

    static unsigned int __cdecl scr_get_const_string(int index)
    {
        return reinterpret_cast<scr_get_unsigned_fn>(scr_get_const_string_addr)(SCRIPTINSTANCE_SERVER, to_param_index(index));
    }

    static unsigned int __cdecl scr_get_const_lowercase_string(int index)
    {
        return reinterpret_cast<scr_get_unsigned_fn>(scr_get_const_lowercase_string_addr)(SCRIPTINSTANCE_SERVER, to_param_index(index));
    }

    static unsigned int __cdecl scr_get_const_istring(int index)
    {
        return reinterpret_cast<scr_get_unsigned_fn>(scr_get_const_istring_addr)(SCRIPTINSTANCE_SERVER, to_param_index(index));
    }

    static void __cdecl scr_get_vector(int index, float* out)
    {
        float value[3]{};
        reinterpret_cast<scr_get_vector_fn>(scr_get_vector_addr)(SCRIPTINSTANCE_SERVER, to_param_index(index), value);
        if (out != nullptr)
            std::memcpy(out, value, sizeof(value));
    }

    static void __cdecl scr_get_entity_ref(int index, t6sp_entref* out)
    {
        const std::uint64_t packed = reinterpret_cast<scr_get_entity_ref_fn>(scr_get_entity_ref_addr)(SCRIPTINSTANCE_SERVER, to_param_index(index));
        if (out == nullptr)
            return;
        out->entnum = static_cast<short>(packed & 0xFFFF);
        out->classnum = static_cast<short>((packed >> 16) & 0xFFFF);
        out->client = static_cast<short>((packed >> 32) & 0xFFFF);
    }

    static unsigned int __cdecl scr_get_object(int index)
    {
        return reinterpret_cast<scr_get_unsigned_fn>(scr_get_object_addr)(SCRIPTINSTANCE_SERVER, to_param_index(index));
    }

    static int __cdecl scr_get_func(int index)
    {
        return reinterpret_cast<scr_get_int_fn>(scr_get_func_addr)(SCRIPTINSTANCE_SERVER, to_param_index(index));
    }

    static int __cdecl scr_get_type(int index)
    {
        return reinterpret_cast<scr_get_int_fn>(scr_get_type_addr)(SCRIPTINSTANCE_SERVER, to_param_index(index));
    }

    static const char* __cdecl scr_get_type_name(int index)
    {
        return reinterpret_cast<scr_get_text_fn>(scr_get_type_name_addr)(SCRIPTINSTANCE_SERVER, to_param_index(index));
    }

    static int __cdecl scr_get_pointer_type(int index)
    {
        return reinterpret_cast<scr_get_int_fn>(scr_get_pointer_type_addr)(SCRIPTINSTANCE_SERVER, to_param_index(index));
    }

    static const char* __cdecl sl_convert_to_string(unsigned int stringId)
    {
        return reinterpret_cast<sl_convert_to_string_fn>(sl_convert_to_string_addr)(stringId);
    }

    static void __cdecl add_bool(int value)
    {
        reinterpret_cast<scr_add_int_fn>(scr_add_int_addr)(SCRIPTINSTANCE_SERVER, value != 0 ? 1 : 0);
    }

    static void __cdecl add_istring(const char* value)
    {
        reinterpret_cast<scr_add_string_fn>(scr_add_istring_addr)(SCRIPTINSTANCE_SERVER, value != nullptr ? value : "");
    }

    static void __cdecl add_const_string(unsigned int stringId)
    {
        reinterpret_cast<scr_add_const_string_fn>(scr_add_const_string_addr)(SCRIPTINSTANCE_SERVER, stringId);
    }

    static void __cdecl add_vector(const float* value)
    {
        if (value == nullptr)
        {
            return_undefined();
            return;
        }
        reinterpret_cast<scr_add_vector_fn>(scr_add_vector_addr)(SCRIPTINSTANCE_SERVER, value);
    }

    static void __cdecl add_entity(t6sp_entref entity)
    {
        reinterpret_cast<scr_add_entity_num_fn>(scr_add_entity_num_addr)(SCRIPTINSTANCE_SERVER,
            static_cast<unsigned short>(entity.entnum), static_cast<unsigned short>(entity.classnum), static_cast<unsigned short>(entity.client));
    }

    static void __cdecl add_object(unsigned int objectId)
    {
        reinterpret_cast<scr_add_object_fn>(scr_add_object_addr)(SCRIPTINSTANCE_SERVER, objectId);
    }

    static void __cdecl add_struct()
    {
        reinterpret_cast<scr_add_undefined_fn>(scr_add_struct_addr)(SCRIPTINSTANCE_SERVER);
    }

    static void __cdecl make_array()
    {
        reinterpret_cast<scr_add_undefined_fn>(scr_make_array_addr)(SCRIPTINSTANCE_SERVER);
    }

    static bool array_is_below_top(const char* caller)
    {
        const std::uintptr_t instanceOffset = vm_instance_stride * SCRIPTINSTANCE_SERVER;
        const int pushed = *reinterpret_cast<const int*>(vm_in_param_count_addr + instanceOffset);
        if (pushed >= 2)
        {
            const auto* const top = *reinterpret_cast<const gamescript::custom_builtin::vm_value* const*>(gamescript::custom_builtin::vm_stack_top_array_addr + instanceOffset);
            const auto& below = top[-1];
            if (below.type == T6SP_TYPE_OBJECT
                && reinterpret_cast<get_object_type_fn>(get_object_type_addr)(SCRIPTINSTANCE_SERVER, static_cast<unsigned int>(below.payload)) == T6SP_OBJECT_ARRAY)
                return true;
        }
        diag_log("%s requires make_array() followed by a value\n", caller);
        return false;
    }

    static void __cdecl add_array()
    {
        if (array_is_below_top(__FUNCTION__))
            reinterpret_cast<scr_add_undefined_fn>(scr_add_array_addr)(SCRIPTINSTANCE_SERVER);
    }

    static void __cdecl add_array_string_indexed(const char* key)
    {
        if (key == nullptr || !array_is_below_top(__FUNCTION__))
            return;
        const unsigned int stringId = reinterpret_cast<sl_get_string_fn>(sl_get_string_addr)(key, 0);
        reinterpret_cast<scr_add_string_indexed_fn>(scr_add_array_string_indexed_addr)(SCRIPTINSTANCE_SERVER, stringId);
    }

    static scr_entref_t to_scr_entref(t6sp_entref entity)
    {
        scr_entref_t entref;
        entref.entnum = entity.entnum;
        entref.classnum = entity.classnum;
        entref.client = entity.client;
        return entref;
    }

    static int __cdecl killcam_start(int milliseconds)
    {
        return killcam::start(milliseconds) ? 1 : 0;
    }

    static void __cdecl killcam_stop()
    {
        killcam::stop();
    }

    static int __cdecl killcam_track(t6sp_entref entity)
    {
        return killcam::track(to_scr_entref(entity)) ? 1 : 0;
    }

    static int __cdecl killcam_untrack(t6sp_entref entity)
    {
        return killcam::untrack(to_scr_entref(entity)) ? 1 : 0;
    }

    static int __cdecl killcam_focus(t6sp_entref entity)
    {
        return killcam::focus(to_scr_entref(entity)) ? 1 : 0;
    }

    static void __cdecl killcam_queue()
    {
        killcam::queue();
    }

    static int __cdecl killcam_pending()
    {
        return killcam::pending() ? 1 : 0;
    }

    static int __cdecl killcam_resume(int milliseconds, int afterKillMilliseconds)
    {
        return killcam::resume(milliseconds, afterKillMilliseconds);
    }

    static const t6sp_api s_api =
    {
        T6SP_SDK_VERSION,
        sizeof(t6sp_api),
        &add_function,
        &add_method,
        &get_arg_count,
        &get_arg_type,
        &get_int,
        &get_float,
        &get_string,
        &return_int,
        &return_float,
        &return_string,
        &return_undefined,
        &print,
        &execute_command,
        &scr_get_int,
        &scr_get_float,
        &scr_get_string,
        &scr_get_istring,
        &scr_get_const_string,
        &scr_get_const_lowercase_string,
        &scr_get_const_istring,
        &scr_get_vector,
        &scr_get_entity_ref,
        &scr_get_object,
        &scr_get_func,
        &scr_get_type,
        &scr_get_type_name,
        &scr_get_pointer_type,
        &sl_convert_to_string,
        &add_bool,
        &add_istring,
        &add_const_string,
        &add_vector,
        &add_entity,
        &add_object,
        &add_struct,
        &make_array,
        &add_array,
        &add_array_string_indexed,
        &killcam_start,
        &killcam_stop,
        &killcam_track,
        &killcam_untrack,
        &killcam_focus,
        &killcam_queue,
        &killcam_pending,
        &killcam_resume,
    };

    static std::string full_path(const std::string& path)
    {
        char buffer[MAX_PATH]{};
        const DWORD length = GetFullPathNameA(path.c_str(), MAX_PATH, buffer, nullptr);
        if (length == 0 || length >= MAX_PATH)
            return {};
        return std::string(buffer, length);
    }

    static bool inject_with_launcher(const std::string& modulePath)
    {
        const std::string launcherPath = mods::launcher_path();
        if (launcherPath.empty())
            return false;

        std::string commandLine = "\"" + launcherPath + "\" " + inject_arg + " " + std::to_string(GetCurrentProcessId()) + " \"" + modulePath + "\"";
        STARTUPINFOA startupInfo{};
        startupInfo.cb = sizeof(startupInfo);
        PROCESS_INFORMATION processInfo{};
        if (!CreateProcessA(launcherPath.c_str(), commandLine.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &startupInfo, &processInfo))
        {
            diag_log(__FUNCTION__ " failed to start '%s' (%lu)\n", launcherPath.c_str(), GetLastError());
            return false;
        }
        CloseHandle(processInfo.hThread);

        const DWORD waitResult = WaitForSingleObject(processInfo.hProcess, launcher_timeout_ms);
        DWORD exitCode = 1;
        if (waitResult == WAIT_OBJECT_0 && !GetExitCodeProcess(processInfo.hProcess, &exitCode))
            exitCode = 1;
        CloseHandle(processInfo.hProcess);

        if (waitResult != WAIT_OBJECT_0)
        {
            diag_log(__FUNCTION__ " launcher did not finish injecting '%s'\n", modulePath.c_str());
            return false;
        }
        if (exitCode != 0)
        {
            diag_log(__FUNCTION__ " launcher failed to inject '%s' (exit code %lu)\n", modulePath.c_str(), exitCode);
            return false;
        }
        return true;
    }

    static std::mutex s_moduleMutex;
    static bool s_moduleInitialized = false;

    static std::string active_module_path()
    {
        const std::string& root = mods::active_mod_root();
        if (root.empty())
            return {};

        const std::string relativePath = root + module_file;
        if (!filesystem::file_exists(relativePath))
            return {};

        const std::string modulePath = full_path(relativePath);
        if (modulePath.empty())
            diag_log(__FUNCTION__ " failed to resolve '%s'\n", relativePath.c_str());
        return modulePath;
    }

    void initialize_module()
    {
        std::string modulePath;
        t6sp_mod_init_fn init = nullptr;
        {
            std::lock_guard<std::mutex> lock(s_moduleMutex);
            if (s_moduleInitialized)
                return;

            modulePath = active_module_path();
            if (modulePath.empty())
                return;

            const HMODULE module = GetModuleHandleA(modulePath.c_str());
            if (module == nullptr)
                return;

            s_moduleInitialized = true;
            init = reinterpret_cast<t6sp_mod_init_fn>(reinterpret_cast<void*>(GetProcAddress(module, T6SP_MOD_INIT_NAME)));
        }

        if (init == nullptr)
        {
            diag_log(__FUNCTION__ " '%s' does not export %s\n", modulePath.c_str(), T6SP_MOD_INIT_NAME);
            return;
        }

        const int result = init(&s_api);
        diag_log(__FUNCTION__ " '%s' %s returned %d\n", modulePath.c_str(), T6SP_MOD_INIT_NAME, result);
    }

    static void load_active_mod_module()
    {
        const std::string modulePath = active_module_path();
        if (modulePath.empty())
            return;

        if (GetModuleHandleA(modulePath.c_str()) != nullptr)
        {
            diag_log(__FUNCTION__ " '%s' was injected by the launcher\n", modulePath.c_str());
        }
        else
        {
            if (!inject_with_launcher(modulePath))
                return;
            diag_log(__FUNCTION__ " injected '%s'\n", modulePath.c_str());
        }

        scheduler::once(&initialize_module, scheduler::pipeline::main, 0ms);
    }

    class component final : public component_interface
    {
    public:
        void post_startup() override
        {
            scheduler::once(&load_active_mod_module, scheduler::pipeline::async, 0ms);
        }
    };
}

REGISTER_COMPONENT(mod_sdk::component)
