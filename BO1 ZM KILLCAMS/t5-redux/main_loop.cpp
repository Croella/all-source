#include "pch.h"

namespace main_loop
{
    constexpr std::uintptr_t com_frame_addr = 0x636A30;

    static utils::detour s_comFrameDetour;

    static void __cdecl com_frame_hook()
    {
        s_comFrameDetour.invoke<void>();
        scheduler::execute(scheduler::pipeline::main);
    }

    class component final : public component_interface
    {
    public:
        void pre_startup() override
        {
            const bool ok = s_comFrameDetour.attach(reinterpret_cast<void*>(com_frame_addr), reinterpret_cast<void*>(&com_frame_hook));
            diag_log(__FUNCTION__ " Com_Frame hook (0x636A30) attach returned %s\n", ok ? "true" : "false");
        }

        void pre_shutdown() override
        {
            s_comFrameDetour.detach();
        }
    };
}

REGISTER_COMPONENT(main_loop::component)
