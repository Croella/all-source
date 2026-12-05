#include "pch.h"
#include "fastfile.h"

#include <string>
#include <atomic>
#include <iostream>
#include <cstdio>
#include <process.h>

namespace console
{
    static std::atomic<bool> s_running{ false };
    static HANDLE s_thread{ nullptr };

    static unsigned __stdcall input_thread_proc(void*)
    {
        // diag_init_console only reopened CONOUT$ (stdout/stderr). Reopen
        // CONIN$ so std::getline actually has a console to read from --
        // without this stdin is still the (absent) original handle and
        // reads return EOF immediately.
        FILE* in = nullptr;
        freopen_s(&in, "CONIN$", "r", stdin);

        diag_log(__FUNCTION__ " console: input thread ready -- type a command and press Enter\n");

        std::string line;
        while (s_running.load(std::memory_order_relaxed) && std::getline(std::cin, line))
        {
            if (line.empty())
                continue;

            // Handled ourselves, not forwarded to Cbuf_AddText -- loads an
            // extra zone/fastfile by name via fastfile::load_zone (see that
            // file for why this goes through our own call instead of a real
            // console/GSC command).
            constexpr const char* loadffPrefix = "t6sp_loadff ";
            constexpr std::size_t loadffPrefixLen = 12;
            if (line.compare(0, loadffPrefixLen, loadffPrefix) == 0)
            {
                const std::string zoneName = line.substr(loadffPrefixLen);
                fastfile::load_zone(zoneName.c_str());
                diag_log(__FUNCTION__ " console: t6sp_loadff -> requested '%s'\n", zoneName.c_str());
                continue;
            }

            // Cbuf_AddText tokenizes on newlines, so terminate the line.
            line.push_back('\n');
            Cbuf_AddText(0, line.c_str());

            diag_log(__FUNCTION__ " console: queued '%.*s'\n",
                static_cast<int>(line.size() - 1), line.c_str());
        }

        return 0;
    }

    class component final : public component_interface
    {
    public:
        void post_startup() override
        {
            s_running.store(true, std::memory_order_relaxed);
            s_thread = reinterpret_cast<HANDLE>(
                _beginthreadex(nullptr, 0, &input_thread_proc, nullptr, 0, nullptr));
            diag_log(__FUNCTION__ " console: input thread %s\n", s_thread ? "started" : "FAILED to start");
        }

        void pre_shutdown() override
        {
            // std::getline blocks the worker on stdin; we can't cleanly
            // interrupt that from here, so just flag it to stop looping and
            // let the process teardown reclaim the thread. Deliberately not
            // joined -- a blocked read would hang shutdown.
            s_running.store(false, std::memory_order_relaxed);
        }
    };
}

REGISTER_COMPONENT(console::component)
