// dllmain.cpp : Defines the entry point for the DLL application.
#include <pch.h>

BOOL APIENTRY DllMain( HMODULE hModule, DWORD  ul_reason_for_call, LPVOID lpReserved )
{
    if (ul_reason_for_call == DLL_PROCESS_ATTACH)
    {
		//AllocConsole();
        //FILE* fDummy;
        //freopen_s(&fDummy, "CONIN$", "r", stdin);
        //freopen_s(&fDummy, "CONOUT$", "w", stderr);
        //freopen_s(&fDummy, "CONOUT$", "w", stdout);

        // Needed before anything reads an embedded resource (runtime_materials.cpp's
        // ResourceReader, used to build controller-icon textures/materials at
        // runtime) -- FindResourceA/LoadResource/LockResource all need this DLL's
        // own HMODULE to look inside its resource section, not the host
        // process's (iw4mp_dump.exe's own).
        ResourceReader::CurrentModule = hModule;

        component_loader::pre_startup();
        scheduler::init();
        component_loader::post_startup();
    }

    if (ul_reason_for_call == DLL_PROCESS_DETACH)
    {
        component_loader::pre_destroy();
        scheduler::shutdown();
    }

    return TRUE;
}