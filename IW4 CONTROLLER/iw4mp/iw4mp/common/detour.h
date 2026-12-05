#pragma once

namespace utils
{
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

            DetourTransactionBegin();
            DetourUpdateThread(GetCurrentThread());
            LONG err = DetourAttach(&m_original, m_detour);
            DetourTransactionCommit();

            return (err == NO_ERROR);
        }

        // Detach detour
        void detach()
        {
            if (m_target && m_original)
            {
                DetourTransactionBegin();
                DetourUpdateThread(GetCurrentThread());
                DetourDetach(&m_original, m_detour);
                DetourTransactionCommit();
            }

            m_target = nullptr;
            m_detour = nullptr;
            m_original = nullptr;
        }

        // Clears this object's state WITHOUT calling into Detours at all --
        // unlike detach(), never touches DetourTransactionBegin/Commit.
        // DetourTransactionCommit enumerates and suspends every thread in
        // the process to safely patch memory, which is exactly the kind of
        // call Microsoft's own Detours documentation says never to make
        // from DllMain/process-teardown code: if the loader lock (already
        // held by whatever thread is running DLL_PROCESS_DETACH) is
        // something any other thread needs in order to be cleanly
        // suspended or resumed, the whole process hangs instead of the
        // call simply failing. Call this instead of detach() from
        // shutdown paths -- leaving the hook physically in place is
        // harmless when the process is already exiting (the entire
        // address space is about to be reclaimed anyway); the unsafe part
        // was only ever the cleanup attempt itself.
        void leak()
        {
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
