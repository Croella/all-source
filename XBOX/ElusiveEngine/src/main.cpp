#include <stdafx.h>

#include <XOR.h>
#include <network\network.h>

#include <iw4\iw4.h>
#include <iw5\iw5.h>
#include <t5\t5.h>

bool UnloadPlugin = false;
DWORD _current_title_id;
bool waiting_for_dash = true;

void launcher(DWORD TitleID)
{
	//if(!waiting_for_dash)
	//{
		_current_title_id = TitleID;
		switch(TitleID)
		{
			case common::utils::COD_WORLD_AT_WAR:
				break;
			case common::utils::COD_BLACK_OPS_1:
				XexUtils::Xam::XNotify("BO1 TU11 detected!", XexUtils::Xam::_XNOTIFYQUEUEUI_TYPE::XNOTIFYUI_TYPE_PREFERRED_REVIEW);
				component::t5::initiate();
				break;
			case common::utils::COD_BLACK_OPS_2:
				break;
			case common::utils::COD_MODERN_WARFARE_2:
				//XexUtils::Xam::XNotify("Elusive - MW2 TU9 detected!", XexUtils::Xam::_XNOTIFYQUEUEUI_TYPE::XNOTIFYUI_TYPE_PREFERRED_REVIEW);
				//component::iw4::initiate();
				break;
			case common::utils::COD_MODERN_WARFARE_3:
				break;
			case common::utils::COD_GHOSTS:
				break;
			case common::utils::COD_ADVANCED_WARFARE:
			default:
				return;
		}
	//}
}

DWORD check_title_id(void *pArgs)
{
	while (!UnloadPlugin)
	{
		//if(waiting_for_dash)
		//{
			DWORD title = XamGetCurrentTitleId();
			if (title == common::utils::DASHBOARD)
			{
				//XexUtils::Xam::XNotify("Elusive - Welcome " + common::utils::get_gamertag(), XexUtils::Xam::_XNOTIFYQUEUEUI_TYPE::XNOTIFYUI_TYPE_PREFERRED_REVIEW);
				//waiting_for_dash = false;
			}
		//}

		if (XamGetCurrentTitleId() != _current_title_id)
		{
			launcher(XamGetCurrentTitleId());
		}
	}

	return 0;
}

bool WINAPI DllMain(HANDLE hInstDLL, DWORD fdwReason, LPVOID lpReserved)
{
	if (fdwReason == DLL_PROCESS_ATTACH)
	{
		component::t5::initiate();

		//int dummy = 0;
		//XexUtils::Memory::ThreadEx(reinterpret_cast<PTHREAD_START_ROUTINE>(check_title_id), &dummy, EXCREATETHREAD_SYSTEM);
		//launcher(XamGetCurrentTitleId());
	}
	
	if (fdwReason == DLL_PROCESS_DETACH)
	{
		component::t5::uninitiate();
		UnloadPlugin = true;
		Sleep(250);
	}

	return true;
}