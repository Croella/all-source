// dllmain.cpp : Defines the entry point for the DLL application.
#include "pch.h"

static bool s_started = false;

BOOL APIENTRY DllMain( HMODULE hModule,
                       DWORD  ul_reason_for_call,
                       LPVOID lpReserved
                     )
{
    switch (ul_reason_for_call)
    {
    case DLL_PROCESS_ATTACH:
        diag_log(__FUNCTION__ " DLL base = %p, exe base = %p\n", static_cast<void*>(hModule), static_cast<void*>(GetModuleHandleA(nullptr)));
        if (!game::is_supported_build())
        {
            diag_log(__FUNCTION__ " UNSUPPORTED executable -- expected BlackOps.exe (SP), no hooks installed\n");
            break;
        }
        component_loader::pre_startup();
        scheduler::init();
        component_loader::post_startup();
        s_started = true;
        diag_log("[REDUX] process attached\n");
        break;
    case DLL_PROCESS_DETACH:
        if (s_started)
        {
            component_loader::pre_destroy();
            scheduler::shutdown();
        }
        break;
    case DLL_THREAD_ATTACH:
    case DLL_THREAD_DETACH:
        break;
    }
    return TRUE;
}
