#pragma once
#include <windows.h>
#include <tlhelp32.h>
#include <detours.h>
#include <stdexcept>
#include <vector>

namespace utils
{
    namespace detour_detail
    {
        // Suspends every other thread in this process so DetourTransactionCommit
        // can safely patch already-live code. This project injects LATE (after
        // the game is fully running, to dodge Steam CEG's own self-check --
        // see t6sp-launcher's inject_dll comment), so unlike early injection the
        // game's own threads (render thread ticking every frame through hooks
        // like R_EndFrame, sim thread, etc) are actively executing by the time
        // any hook attaches. DetourUpdateThread() does not suspend a thread by
        // itself -- Detours only fixes up an ALREADY-suspended thread's
        // instruction pointer if it lands inside the patched region; suspending
        // and resuming is the caller's job. Registering only the calling thread
        // (as before) left every other thread free to execute through a
        // function's prologue mid-patch.
        inline std::vector<HANDLE> suspend_other_threads()
        {
            std::vector<HANDLE> threads;
            const DWORD pid = GetCurrentProcessId();
            const DWORD selfTid = GetCurrentThreadId();

            const HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
            if (snapshot == INVALID_HANDLE_VALUE)
                return threads;

            THREADENTRY32 entry{};
            entry.dwSize = sizeof(entry);
            if (Thread32First(snapshot, &entry))
            {
                do
                {
                    if (entry.dwSize < FIELD_OFFSET(THREADENTRY32, th32OwnerProcessID) + sizeof(entry.th32OwnerProcessID))
                        continue;
                    if (entry.th32OwnerProcessID != pid || entry.th32ThreadID == selfTid)
                        continue;

                    HANDLE hThread = OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | THREAD_SET_CONTEXT, FALSE, entry.th32ThreadID);
                    if (!hThread)
                        continue;

                    if (SuspendThread(hThread) == static_cast<DWORD>(-1))
                    {
                        CloseHandle(hThread);
                        continue;
                    }

                    threads.push_back(hThread);
                }
                while (Thread32Next(snapshot, &entry));
            }

            CloseHandle(snapshot);
            return threads;
        }

        inline void resume_threads(std::vector<HANDLE>& threads)
        {
            for (HANDLE h : threads)
            {
                ResumeThread(h);
                CloseHandle(h);
            }
            threads.clear();
        }
    }

    class detour
    {
    public:
        detour() = default;

        // RAII ctor
        detour(void* target, void* replacement)
        {
            attach(target, replacement);
        }

        ~detour()
        {
            detach();
        }

        // No copy, but movable
        detour(const detour&) = delete;
        detour& operator=(const detour&) = delete;
        detour(detour&& other) noexcept
        {
            m_target = other.m_target;
            m_detour = other.m_detour;
            m_original = other.m_original;
            other.m_target = nullptr;
            other.m_detour = nullptr;
            other.m_original = nullptr;
        }
        detour& operator=(detour&& other) noexcept
        {
            if (this != &other)
            {
                detach();
                m_target = other.m_target;
                m_detour = other.m_detour;
                m_original = other.m_original;
                other.m_target = nullptr;
                other.m_detour = nullptr;
                other.m_original = nullptr;
            }
            return *this;
        }

        // Attach detour
        bool attach(void* target, void* replacement)
        {
            detach();

            m_target = target;
            m_detour = replacement;
            m_original = target;

            auto suspended = detour_detail::suspend_other_threads();

            DetourTransactionBegin();
            DetourUpdateThread(GetCurrentThread());
            for (HANDLE h : suspended)
                DetourUpdateThread(h);
            LONG err = DetourAttach(&m_original, m_detour);
            DetourTransactionCommit();

            detour_detail::resume_threads(suspended);

            return (err == NO_ERROR);
        }

        // Detach detour
        void detach()
        {
            if (m_target && m_original)
            {
                auto suspended = detour_detail::suspend_other_threads();

                DetourTransactionBegin();
                DetourUpdateThread(GetCurrentThread());
                for (HANDLE h : suspended)
                    DetourUpdateThread(h);
                DetourDetach(&m_original, m_detour);
                DetourTransactionCommit();

                detour_detail::resume_threads(suspended);
            }

            m_target = nullptr;
            m_detour = nullptr;
            m_original = nullptr;
        }

        // Invoke original (trampoline) with proper type
        template <typename Ret, typename... Args>
        Ret invoke(Args... args)
        {
            using Fn = Ret(*)(Args...);
            Fn fn = reinterpret_cast<Fn>(m_original);
            if (!fn) throw std::runtime_error("detour::invoke called on null original");
            return fn(std::forward<Args>(args)...);
        }

        // Raw trampoline pointer — use when the hooked function has a non-standard
        // calling convention and invoke<>() cannot be used directly.
        void* get_original() const { return m_original; }

    private:
        void* m_target{ nullptr };
        void* m_detour{ nullptr };
        void* m_original{ nullptr }; // trampoline (Detours writes back)
    };
}
