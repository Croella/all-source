#include "pch.h"

namespace window_title
{
    constexpr std::uintptr_t create_window_title_call_addr = 0x4297A4;
    constexpr const char* window_class_name = "CoDBlackOps";
    constexpr const char* title = "t6sp: redux";
    constexpr UINT set_text_timeout_ms = 2000;
    constexpr auto rename_retry_interval = 1000ms;

    static utils::hook::call_hook s_titleCallHook;

    static const char* __cdecl get_window_title()
    {
        return title;
    }

    static BOOL CALLBACK find_game_window(HWND hwnd, LPARAM lParam)
    {
        DWORD processId = 0;
        GetWindowThreadProcessId(hwnd, &processId);
        if (processId != GetCurrentProcessId())
            return TRUE;

        char className[64]{};
        if (GetClassNameA(hwnd, className, sizeof(className)) == 0 || strcmp(className, window_class_name) != 0)
            return TRUE;

        *reinterpret_cast<HWND*>(lParam) = hwnd;
        return FALSE;
    }

    static bool rename_game_window()
    {
        HWND hwnd = nullptr;
        EnumWindows(&find_game_window, reinterpret_cast<LPARAM>(&hwnd));
        if (!hwnd)
            return scheduler::cond_continue;

        DWORD_PTR result = 0;
        if (SendMessageTimeoutA(hwnd, WM_SETTEXT, 0, reinterpret_cast<LPARAM>(title), SMTO_ABORTIFHUNG, set_text_timeout_ms, &result))
            return scheduler::cond_end;

        diag_log(__FUNCTION__ " WM_SETTEXT did not complete (%lu), retrying\n", GetLastError());
        return scheduler::cond_continue;
    }

    class component final : public component_interface
    {
    public:
        void post_startup() override
        {
            s_titleCallHook.set(reinterpret_cast<void*>(create_window_title_call_addr), reinterpret_cast<void*>(&get_window_title));

            scheduler::schedule(&rename_game_window, scheduler::pipeline::async, rename_retry_interval);
        }

        void pre_shutdown() override
        {
            s_titleCallHook.restore();
        }
    };
}

REGISTER_COMPONENT(window_title::component)
