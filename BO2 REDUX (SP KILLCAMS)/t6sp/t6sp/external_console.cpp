#include "pch.h"

#include <atomic>
#include <cstdint>
#include <cstring>
#include <process.h>
#include <vector>

namespace external_console
{
    constexpr std::uintptr_t sys_create_console_wndproc_imm_addr = 0x75A7DF;
    constexpr std::uintptr_t sys_create_console_register_class_addr = 0x75A822;
    constexpr std::uintptr_t sys_create_console_adjust_style_imm_addr = 0x75A835;
    constexpr std::uintptr_t sys_create_console_create_style_imm_addr = 0x75A8CE;
    constexpr std::uintptr_t sys_create_console_title_call_addr = 0x75A8D8;
    constexpr std::uintptr_t sys_create_console_logo_branch_addr = 0x75A97C;
    constexpr std::uintptr_t sys_create_console_output_height_imm_addr = 0x75A9E8;
    constexpr std::uintptr_t sys_create_console_output_y_imm_addr = 0x75A9F2;
    constexpr std::uintptr_t conbuf_append_text_clear_addr = 0x75ABCA;
    constexpr std::uintptr_t conbuf_append_text_set_sel_addr = 0x75ABF9;
    constexpr std::uintptr_t sys_destroy_console_call_addr = 0x75894C;

    constexpr std::uintptr_t sys_console_wndproc_addr = 0x75A4E0;
    constexpr std::uintptr_t sys_show_console_addr = 0x75AAF0;
    constexpr std::uintptr_t sys_destroy_console_addr = 0x75AAB0;
    constexpr std::uintptr_t console_window_addr = 0x2AA7370;
    constexpr std::uintptr_t console_output_box_addr = 0x2AA7374;
    constexpr std::uintptr_t main_thread_id_addr = 0x2871E20;

    constexpr const char* console_title = "t6sp: redux";

    constexpr std::uint32_t console_style = WS_CAPTION | WS_SIZEBOX | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX;
    constexpr std::int32_t output_box_y = 10;
    constexpr std::int32_t output_box_height = 384;
    constexpr int output_max_chars = 0x4000;

    constexpr COLORREF text_color =
#ifdef _DEBUG
        RGB(255, 200, 117);
#else
        RGB(120, 237, 122);
#endif

    constexpr COLORREF background_color =
#ifdef _DEBUG
        RGB(35, 21, 0);
#else
        RGB(25, 32, 25);
#endif

    using wndproc_fn = LRESULT(CALLBACK*)(HWND, UINT, WPARAM, LPARAM);
    using sys_show_console_fn = int(__cdecl*)();
    using sys_destroy_console_fn = HWND(__cdecl*)();
    using dwm_set_window_attribute_fn = HRESULT(WINAPI*)(HWND, DWORD, LPCVOID, DWORD);

    static HBRUSH s_backgroundBrush{ nullptr };
    static HANDLE s_consoleThread{ nullptr };
    static DWORD s_consoleThreadId{ 0 };
    static std::atomic<bool> s_skipShutdown{ false };
    static std::atomic<std::uint64_t> s_lastMainFrame{ 0 };

    static std::vector<std::uintptr_t> s_patchedAddresses;

    static HWND get_console_window()
    {
        return *reinterpret_cast<HWND*>(console_window_addr);
    }

    static HWND get_output_box()
    {
        return *reinterpret_cast<HWND*>(console_output_box_addr);
    }

    static void patch_bytes(std::uintptr_t address, std::vector<std::uint8_t>&& bytes)
    {
        utils::hook::set(address, std::move(bytes));
        s_patchedAddresses.push_back(address);
    }

    template <typename T>
    static void patch_value(std::uintptr_t address, T value)
    {
        std::vector<std::uint8_t> bytes(sizeof(T));
        std::memcpy(bytes.data(), &value, sizeof(T));
        patch_bytes(address, std::move(bytes));
    }

    static void patch_branch(std::uintptr_t address, std::uint8_t opcode, const void* destination, std::size_t size)
    {
        const auto relative = static_cast<std::int32_t>(reinterpret_cast<std::uintptr_t>(destination) - (address + 5));

        std::vector<std::uint8_t> bytes(size, 0x90);
        bytes[0] = opcode;
        std::memcpy(&bytes[1], &relative, sizeof(relative));
        patch_bytes(address, std::move(bytes));
    }

    static bool has_command_line_flag(const char* flag)
    {
        const char* commandLine = GetCommandLineA();
        const std::size_t flagLength = std::strlen(flag);

        for (const char* match = std::strstr(commandLine, flag); match; match = std::strstr(match + 1, flag))
        {
            const bool startsToken = match == commandLine || match[-1] == ' ' || match[-1] == '\t';
            const char next = match[flagLength];
            const bool endsToken = next == '\0' || next == ' ' || next == '\t';
            if (startsToken && endsToken)
                return true;
        }

        return false;
    }

    static const char* __cdecl get_console_title()
    {
        return console_title;
    }

    static void __cdecl make_room_for_text(int addedCharacters)
    {
        const HWND outputBox = get_output_box();
        const int totalChars = GetWindowTextLengthA(outputBox);
        const int excess = totalChars + addedCharacters - output_max_chars;
        if (excess <= 0)
            return;

        int clearLength = excess;
        const LRESULT line = SendMessageA(outputBox, EM_LINEFROMCHAR, static_cast<WPARAM>(excess), 0);
        const LRESULT nextLineStart = SendMessageA(outputBox, EM_LINEINDEX, static_cast<WPARAM>(line + 1), 0);
        if (nextLineStart > excess)
            clearLength = static_cast<int>(nextLineStart);
        if (clearLength > totalChars)
            clearLength = totalChars;

        SendMessageA(outputBox, WM_SETREDRAW, FALSE, 0);
        SendMessageA(outputBox, EM_SETSEL, 0, clearLength);
        SendMessageA(outputBox, EM_REPLACESEL, FALSE, reinterpret_cast<LPARAM>(""));
        SendMessageA(outputBox, WM_SETREDRAW, TRUE, 0);
    }

    static __declspec(naked) void conbuf_append_text_stub()
    {
        __asm
        {
            add esp, 4

            pushad
            push edi
            call make_room_for_text
            add esp, 4
            popad

            jmp conbuf_append_text_set_sel_addr
        }
    }

    static void apply_dark_title_bar(HWND hwnd)
    {
        const HMODULE dwmapi = LoadLibraryA("dwmapi.dll");
        if (!dwmapi)
            return;

        const auto setWindowAttribute = reinterpret_cast<dwm_set_window_attribute_fn>(GetProcAddress(dwmapi, "DwmSetWindowAttribute"));
        if (setWindowAttribute)
        {
            constexpr DWORD dwmwa_use_immersive_dark_mode = 20;
            const BOOL darkMode = TRUE;
            setWindowAttribute(hwnd, dwmwa_use_immersive_dark_mode, &darkMode, sizeof(darkMode));
        }

        FreeLibrary(dwmapi);
    }

    static LRESULT CALLBACK console_wndproc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
    {
        const auto originalWndProc = reinterpret_cast<wndproc_fn>(sys_console_wndproc_addr);

        switch (msg)
        {
        case WM_CREATE:
            apply_dark_title_bar(hwnd);
            break;

        case WM_CTLCOLORSTATIC:
        case WM_CTLCOLOREDIT:
            SetBkColor(reinterpret_cast<HDC>(wParam), background_color);
            SetTextColor(reinterpret_cast<HDC>(wParam), text_color);
            return reinterpret_cast<LRESULT>(s_backgroundBrush);

        case WM_SIZE:
        {
            const LRESULT result = originalWndProc(hwnd, msg, wParam, lParam);

            const HWND outputBox = get_output_box();
            if (outputBox)
            {
                const int width = static_cast<int>(LOWORD(lParam)) - 15;
                const int height = static_cast<int>(HIWORD(lParam)) - 40;
                SetWindowPos(outputBox, nullptr, 5, output_box_y, width > 0 ? width : 0, height > 0 ? height : 0, SWP_NOZORDER);
            }

            return result;
        }
        }

        return originalWndProc(hwnd, msg, wParam, lParam);
    }

    static ATOM WINAPI register_class_hook(WNDCLASSA* wndClass)
    {
        if (s_backgroundBrush)
            wndClass->hbrBackground = s_backgroundBrush;

        return RegisterClassA(wndClass);
    }

    static unsigned __stdcall console_thread_proc(void*)
    {
        reinterpret_cast<sys_show_console_fn>(sys_show_console_addr)();

        if (!IsWindow(get_console_window()))
        {
            diag_log(__FUNCTION__ " external console: window creation failed\n");
            return 0;
        }

        MSG message;
        while (IsWindow(get_console_window()) && GetMessageA(&message, nullptr, 0, 0) > 0)
        {
            TranslateMessage(&message);
            DispatchMessageA(&message);
        }

        if (s_skipShutdown.load())
            return 0;

        if (GetTickCount64() - s_lastMainFrame.load() > 100
            && MessageBoxA(nullptr, "The application is not responding anymore, do you want to force its termination?", "Application is not responding", MB_ICONEXCLAMATION | MB_YESNO) == IDYES)
        {
            TerminateProcess(GetCurrentProcess(), EXIT_FAILURE);
        }

        Cbuf_AddText(0, "wait 200;quit\n");
        PostThreadMessageA(*reinterpret_cast<DWORD*>(main_thread_id_addr), WM_QUIT, 0, 0);
        return 0;
    }

    static HWND __cdecl sys_destroy_console_hook()
    {
        s_skipShutdown.store(true);

        if (s_consoleThread)
        {
            PostThreadMessageA(s_consoleThreadId, WM_QUIT, 0, 0);
            WaitForSingleObject(s_consoleThread, 1000);
        }

        return reinterpret_cast<sys_destroy_console_fn>(sys_destroy_console_addr)();
    }

    static void apply_console_style()
    {
        s_backgroundBrush = CreateSolidBrush(background_color);

        patch_value<std::uint32_t>(sys_create_console_wndproc_imm_addr, reinterpret_cast<std::uint32_t>(&console_wndproc));
        patch_branch(sys_create_console_register_class_addr, 0xE8, &register_class_hook, 6);

        patch_value<std::uint32_t>(sys_create_console_adjust_style_imm_addr, console_style);
        patch_value<std::uint32_t>(sys_create_console_create_style_imm_addr, console_style);

        patch_branch(sys_create_console_title_call_addr, 0xE8, &get_console_title, 5);

        patch_value<std::uint8_t>(sys_create_console_logo_branch_addr, 0xEB);
        patch_value<std::int32_t>(sys_create_console_output_height_imm_addr, output_box_height);
        patch_value<std::int8_t>(sys_create_console_output_y_imm_addr, static_cast<std::int8_t>(output_box_y));

        patch_branch(conbuf_append_text_clear_addr, 0xE9, &conbuf_append_text_stub, 5);
    }

    class component final : public component_interface
    {
    public:
        void post_startup() override
        {
            if (get_console_window())
            {
                diag_log(__FUNCTION__ " external console already exists, skipping console patches\n");
                return;
            }

            apply_console_style();

            if (!has_command_line_flag("-console"))
                return;

            patch_branch(sys_destroy_console_call_addr, 0xE8, &sys_destroy_console_hook, 5);

            s_lastMainFrame.store(GetTickCount64());
            scheduler::loop([]()
            {
                s_lastMainFrame.store(GetTickCount64());
            }, scheduler::pipeline::main);

            unsigned threadId = 0;
            s_consoleThread = reinterpret_cast<HANDLE>(_beginthreadex(nullptr, 0, &console_thread_proc, nullptr, 0, &threadId));
            s_consoleThreadId = threadId;
            diag_log(__FUNCTION__ " external console: thread %s\n", s_consoleThread ? "started" : "FAILED to start");
        }

        void pre_shutdown() override
        {
            s_skipShutdown.store(true);

            for (auto it = s_patchedAddresses.rbegin(); it != s_patchedAddresses.rend(); ++it)
                utils::hook::restore(*it);
            s_patchedAddresses.clear();
        }
    };
}

REGISTER_COMPONENT(external_console::component)
