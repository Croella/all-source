//=====================================================================================

#include "StdAfx.hpp"

using namespace iw4;

//=====================================================================================

void init()
{
	hooks.init();
	main_gui.init();
	steam.init();
}

//=====================================================================================

void free()
{
	hooks.free();
	main_gui.free();
}

//=====================================================================================

BOOL APIENTRY DllMain(HINSTANCE hinstDLL, DWORD fdwReason, void* lpvReserved)
{

	//VMProtectBegin("DllMain");

	DisableThreadLibraryCalls(hinstDLL);

	switch (fdwReason)
	{
	case DLL_PROCESS_ATTACH:
		std::thread(init).detach();
		return TRUE;

	case DLL_PROCESS_DETACH:
		free();
		return TRUE;

	default:
		return FALSE;
	}

	//VMProtectEnd();

}

//=====================================================================================