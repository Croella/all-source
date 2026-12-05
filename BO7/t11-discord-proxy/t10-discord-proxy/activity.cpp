#include "pch.h"
#include "activity.h"
#include "game.h"

#include <atomic>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <string>

// Frames on \\.\pipe\discord-ipc-N are: u32 opcode, u32 length, JSON. Opcode 0 is the handshake, 1 a command.

namespace
{
    struct Presence
    {
        std::string details;
        std::string state;
        int64_t start = 0; // unix seconds; shows "elapsed" when set
    };

    std::atomic<int> g_round{0};
    HANDLE g_pipe = INVALID_HANDLE_VALUE;
    int g_nonce = 0;

    // What Discord shows. Runs every 5 seconds; a change is sent on the next pass.
    void describe(Presence& p, bool frontend, int round)
    {
        p.details = "Playing";
        if (frontend)
            p.state = "Main Menu";
        else if (round > 0)
            p.state = "Round " + std::to_string(round);
        else
            p.state = "In Match";
    }

    std::string json_escape(const std::string& s)
    {
        std::string out;
        for (const char c : s)
        {
            if (c == '"' || c == '\\')
                out += '\\';
            if (static_cast<unsigned char>(c) >= 0x20)
                out += c;
        }
        return out;
    }

    bool send_frame(uint32_t op, const std::string& json)
    {
        const uint32_t header[2] = {op, static_cast<uint32_t>(json.size())};
        DWORD written;
        return WriteFile(g_pipe, header, sizeof(header), &written, nullptr) &&
               WriteFile(g_pipe, json.data(), static_cast<DWORD>(json.size()), &written, nullptr);
    }

    void disconnect()
    {
        if (g_pipe != INVALID_HANDLE_VALUE)
            CloseHandle(g_pipe);
        g_pipe = INVALID_HANDLE_VALUE;
    }

    bool connect()
    {
        for (int i = 0; i < 10; i++)
        {
            char name[64];
            snprintf(name, sizeof(name), "\\\\.\\pipe\\discord-ipc-%d", i);
            g_pipe = CreateFileA(name, GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
            if (g_pipe == INVALID_HANDLE_VALUE)
                continue;
            if (!send_frame(0, std::string("{\"v\":1,\"client_id\":\"") + activity::application_id + "\"}"))
            {
                disconnect();
                continue;
            }
            logger::write("discord: connected on %s", name);
            return true;
        }
        return false;
    }

    // Reads Discord's replies so the pipe doesn't fill up; logs errors (bad application id, asset, ...).
    void drain()
    {
        DWORD avail = 0;
        char buf[4096];
        while (PeekNamedPipe(g_pipe, nullptr, 0, nullptr, &avail, nullptr) && avail)
        {
            DWORD got;
            if (!ReadFile(g_pipe, buf, avail > sizeof(buf) - 1 ? sizeof(buf) - 1 : avail, &got, nullptr))
                break;
            buf[got] = 0;
            for (DWORD i = 0; i < got; i++)
                if (!buf[i])
                    buf[i] = ' ';
            if (strstr(buf, "\"evt\":\"ERROR\"") || strstr(buf, "\"code\":"))
                logger::write("discord: %s", buf);
        }
    }

    DWORD WINAPI presence_thread(LPVOID)
    {
        std::string last;
        int64_t match_start = 0;
        for (;;)
        {
            Sleep(5000);
            if (g_pipe == INVALID_HANDLE_VALUE && !connect())
                continue;
            drain();

            const bool frontend = game::in_frontend();
            if (frontend)
                match_start = 0;
            else if (!match_start)
                match_start = static_cast<int64_t>(time(nullptr));

            Presence p;
            p.start = match_start;
            describe(p, frontend, frontend ? 0 : g_round.load());

            std::string act = "{\"details\":\"" + json_escape(p.details) + "\",\"state\":\"" + json_escape(p.state) + "\"";
            if (p.start)
                act += ",\"timestamps\":{\"start\":" + std::to_string(p.start) + "}";
            if (activity::large_image[0])
                act += std::string(",\"assets\":{\"large_image\":\"") + activity::large_image + "\",\"large_text\":\"" +
                       activity::large_text + "\"}";
            act += ",\"instance\":true}";
            if (act == last)
                continue;

            const std::string msg = "{\"cmd\":\"SET_ACTIVITY\",\"args\":{\"pid\":" + std::to_string(GetCurrentProcessId()) +
                                    ",\"activity\":" + act + "},\"nonce\":\"" + std::to_string(++g_nonce) + "\"}";
            if (!send_frame(1, msg))
            {
                logger::write("discord: pipe closed");
                disconnect();
                last.clear();
                continue;
            }
            last = act;
        }
    }
}

void activity::start()
{
    if (HANDLE thread = CreateThread(nullptr, 0, presence_thread, nullptr, 0, nullptr))
        CloseHandle(thread);
}

void activity::set_round(int round)
{
    g_round.store(round);
}
