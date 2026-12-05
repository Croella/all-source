//=====================================================================================

#include "../../StdAfx.hpp"

//=====================================================================================

namespace iw4
{
	import_protections_c import_protections;

	VirtualAlloc_t VirtualAlloc_o;
	VirtualFree_t VirtualFree_o;
	VirtualQuery_t VirtualQuery_o;
	GetProcAddress_t GetProcAddress_o;
	ShellExecuteA_t ShellExecuteA_o;
	LoadLibraryA_t LoadLibraryA_o;
	FreeLibrary_t FreeLibrary_o;
	MessageBoxA_t MessageBoxA_o;
	SystemParametersInfoA_t SystemParametersInfoA_o;
	CreateFileA_t CreateFileA_o;
	DeleteFileA_t DeleteFileA_o;
	ReadFile_t ReadFile_o;
	WriteFile_t WriteFile_o;

	void import_protections_c::init()
	{
		while (!VirtualAlloc_o)
			VirtualAlloc_o = niggerware::utils::memory::get_export<VirtualAlloc_t>("VirtualAlloc", "Kernel32.dll");

		while (!VirtualFree_o)
			VirtualFree_o = niggerware::utils::memory::get_export<VirtualFree_t>("VirtualFree", "Kernel32.dll");

		while (!VirtualQuery_o)
			VirtualQuery_o = niggerware::utils::memory::get_export<VirtualQuery_t>("VirtualQuery", "Kernel32.dll");

		while (!GetProcAddress_o)
			GetProcAddress_o = niggerware::utils::memory::get_export<GetProcAddress_t>("GetProcAddress", "Kernel32.dll");

		while (!ShellExecuteA_o)
			ShellExecuteA_o = niggerware::utils::memory::get_export<ShellExecuteA_t>("ShellExecuteA", "Shell32.dll");

		while (!LoadLibraryA_o)
			LoadLibraryA_o = niggerware::utils::memory::get_export<LoadLibraryA_t>("LoadLibraryA", "Kernel32.dll");

		while (!FreeLibrary_o)
			FreeLibrary_o = niggerware::utils::memory::get_export<FreeLibrary_t>("FreeLibrary", "Kernel32.dll");

		while (!MessageBoxA_o)
			MessageBoxA_o = niggerware::utils::memory::get_export<MessageBoxA_t>("MessageBoxA", "User32.dll");

		while (!SystemParametersInfoA_o)
			SystemParametersInfoA_o = niggerware::utils::memory::get_export<SystemParametersInfoA_t>("SystemParametersInfoA", "User32.dll");

		while (!CreateFileA_o)
			CreateFileA_o = niggerware::utils::memory::get_export<CreateFileA_t>("CreateFileA", "Kernel32.dll");

		while (!DeleteFileA_o)
			DeleteFileA_o = niggerware::utils::memory::get_export<DeleteFileA_t>("DeleteFileA", "Kernel32.dll");

		while (!ReadFile_o)
			ReadFile_o = niggerware::utils::memory::get_export<ReadFile_t>("ReadFile", "Kernel32.dll");

		while (!WriteFile_o)
			WriteFile_o = niggerware::utils::memory::get_export<WriteFile_t>("WriteFile", "Kernel32.dll");

		niggerware::utils::hook::attach(VirtualAlloc_o, VirtualAlloc_h);
		niggerware::utils::hook::attach(VirtualFree_o, VirtualFree_h);
		niggerware::utils::hook::attach(VirtualQuery_o, VirtualQuery_h);
		niggerware::utils::hook::attach(GetProcAddress_o, GetProcAddress_h);
		niggerware::utils::hook::attach(ShellExecuteA_o, ShellExecuteA_h);
		niggerware::utils::hook::attach(LoadLibraryA_o, LoadLibraryA_h);
		niggerware::utils::hook::attach(FreeLibrary_o, FreeLibrary_h);
		niggerware::utils::hook::attach(MessageBoxA_o, MessageBoxA_h);
		niggerware::utils::hook::attach(SystemParametersInfoA_o, SystemParametersInfoA_h);
		niggerware::utils::hook::attach(CreateFileA_o, CreateFileA_h);
		niggerware::utils::hook::attach(DeleteFileA_o, DeleteFileA_h);
		niggerware::utils::hook::attach(ReadFile_o, ReadFile_h);
		niggerware::utils::hook::attach(WriteFile_o, WriteFile_h);
	}
	/*
	//=====================================================================================
	*/
	void import_protections_c::free()
	{
		niggerware::utils::hook::detach(VirtualAlloc_o, VirtualAlloc_h);
		niggerware::utils::hook::detach(VirtualFree_o, VirtualFree_h);
		niggerware::utils::hook::detach(VirtualQuery_o, VirtualQuery_h);
		niggerware::utils::hook::detach(GetProcAddress_o, GetProcAddress_h);
		niggerware::utils::hook::detach(ShellExecuteA_o, ShellExecuteA_h);
		niggerware::utils::hook::detach(LoadLibraryA_o, LoadLibraryA_h);
		niggerware::utils::hook::detach(FreeLibrary_o, FreeLibrary_h);
		niggerware::utils::hook::detach(MessageBoxA_o, MessageBoxA_h);
		niggerware::utils::hook::detach(SystemParametersInfoA_o, SystemParametersInfoA_h);
		niggerware::utils::hook::detach(CreateFileA_o, CreateFileA_h);
		niggerware::utils::hook::detach(DeleteFileA_o, DeleteFileA_h);
		niggerware::utils::hook::detach(ReadFile_o, ReadFile_h);
		niggerware::utils::hook::detach(WriteFile_o, WriteFile_h);
	}
	/*
	//=====================================================================================
	*/
	LPVOID WINAPI VirtualAlloc_h(LPVOID lpAddress, SIZE_T dwSize, DWORD flAllocationType, DWORD flProtect)
	{
		if (auto return_address{ niggerware::utils::memory::return_address() }; niggerware::utils::exploit::is_valid_ret_addr(return_address))
		{
			if (!niggerware::utils::exploit::is_valid_iat_call(offsets::iat_VirtualAlloc, return_address))
			{

				if (configs.debug_mode.current.enabled)
				{
					__debugbreak();
				}

				else
				{
					notify::fatal("Invalid return address for %s (0x%X)\nPossible exploit attempt", "VirtualAlloc", return_address);
				}

				return nullptr;
			}
		}

		return VirtualAlloc_o(lpAddress, dwSize, flAllocationType, flProtect);
	}
	/*
	//=====================================================================================
	*/
	BOOL WINAPI VirtualFree_h(LPVOID lpAddress, SIZE_T dwSize, DWORD dwFreeType)
	{
		if (auto return_address{ niggerware::utils::memory::return_address() }; niggerware::utils::exploit::is_valid_ret_addr(return_address))
		{
			if (!niggerware::utils::exploit::is_valid_iat_call(offsets::iat_VirtualFree, return_address))
			{

				if (configs.debug_mode.current.enabled)
				{
					__debugbreak();
				}

				else
				{
					notify::fatal("Invalid return address for %s (0x%X)\nPossible exploit attempt", "VirtualFree", return_address);
				}

				return NULL;
			}
		}

		return VirtualFree_o(lpAddress, dwSize, dwFreeType);
	}
	/*
	//=====================================================================================
	*/
	SIZE_T WINAPI VirtualQuery_h(LPCVOID lpAddress, PMEMORY_BASIC_INFORMATION lpBuffer, SIZE_T dwLength)
	{
		if (auto return_address{ niggerware::utils::memory::return_address() }; niggerware::utils::exploit::is_valid_ret_addr(return_address))
		{
			if (!niggerware::utils::exploit::is_valid_iat_call(offsets::iat_VirtualQuery, return_address))
			{

				if (configs.debug_mode.current.enabled)
				{
					__debugbreak();
				}

				else
				{
					notify::fatal("Invalid return address for %s (0x%X)\nPossible exploit attempt", "VirtualQuery", return_address);
				}

				return NULL;
			}
		}

		return VirtualQuery_o(lpAddress, lpBuffer, dwLength);
	}
	/*
	//=====================================================================================
	*/
	FARPROC WINAPI GetProcAddress_h(HMODULE hModule, LPCSTR lpProcName)
	{
		if (auto return_address{ niggerware::utils::memory::return_address() }; niggerware::utils::exploit::is_valid_ret_addr(return_address))
		{
			if (!niggerware::utils::exploit::is_valid_iat_call(offsets::iat_GetProcAddress, return_address))
			{

				if (configs.debug_mode.current.enabled)
				{
					__debugbreak();
				}

				else
				{
					notify::fatal("Invalid return address for %s (0x%X)\nPossible exploit attempt", "GetProcAddress", return_address);
				}

				return nullptr;
			}
		}

		return GetProcAddress_o(hModule, lpProcName);
	}
	/*
	//=====================================================================================
	*/
	HINSTANCE WINAPI ShellExecuteA_h(HWND hwnd, LPCSTR lpOperation, LPCSTR lpFile, LPCSTR lpParameters, LPCSTR lpDirectory, INT nShowCmd)
	{
		if (auto return_address{ niggerware::utils::memory::return_address() }; niggerware::utils::exploit::is_valid_ret_addr(return_address))
		{
			if (!niggerware::utils::exploit::is_valid_iat_call(offsets::iat_ShellExecuteA, return_address))
			{

				if (configs.debug_mode.current.enabled)
				{
					__debugbreak();
				}

				else
				{
					notify::fatal("Invalid return address for %s (0x%X)\nPossible exploit attempt", "ShellExecuteA", return_address);
				}

				return nullptr;
			}
		}

		return ShellExecuteA_o(hwnd, lpOperation, lpFile, lpParameters, lpDirectory, nShowCmd);
	}
	/*
	//=====================================================================================
	*/
	HMODULE WINAPI LoadLibraryA_h(LPCSTR lpLibFileName)
	{
		if (auto return_address{ niggerware::utils::memory::return_address() }; niggerware::utils::exploit::is_valid_ret_addr(return_address))
		{
			if (!niggerware::utils::exploit::is_valid_iat_call(offsets::iat_LoadLibraryA, return_address))
			{

				if (configs.debug_mode.current.enabled)
				{
					__debugbreak();
				}

				else
				{
					notify::fatal("Invalid return address for %s (0x%X)\nPossible exploit attempt", "LoadLibraryA", return_address);
				}

				return nullptr;
			}
		}

		return LoadLibraryA_o(lpLibFileName);
	}
	/*
	//=====================================================================================
	*/
	BOOL WINAPI FreeLibrary_h(HMODULE hLibModule)
	{
		if (auto return_address{ niggerware::utils::memory::return_address() }; niggerware::utils::exploit::is_valid_ret_addr(return_address))
		{
			if (!niggerware::utils::exploit::is_valid_iat_call(offsets::iat_FreeLibrary, return_address))
			{

				if (configs.debug_mode.current.enabled)
				{
					__debugbreak();
				}

				else
				{
					notify::fatal("Invalid return address for %s (0x%X)\nPossible exploit attempt", "FreeLibrary", return_address);
				}

				return NULL;
			}
		}

		return FreeLibrary_o(hLibModule);
	}
	/*
	//=====================================================================================
	*/
	int WINAPI MessageBoxA_h(HWND hWnd, LPCSTR lpText, LPCSTR lpCaption, UINT uType)
	{
		if (auto return_address{ niggerware::utils::memory::return_address() }; niggerware::utils::exploit::is_valid_ret_addr(return_address))
		{
			if (!niggerware::utils::exploit::is_valid_iat_call(offsets::iat_MessageBoxA, return_address))
			{

				if (configs.debug_mode.current.enabled)
				{
					__debugbreak();
				}

				else
				{
					notify::fatal("Invalid return address for %s (0x%X)\nPossible exploit attempt", "MessageBoxA", return_address);
				}

				return NULL;
			}
		}

		return MessageBoxA_o(hWnd, lpText, lpCaption, uType);
	}
	/*
	//=====================================================================================
	*/
	BOOL WINAPI SystemParametersInfoA_h(UINT uiAction, UINT uiParam, PVOID pvParam, UINT fWinIni)
	{
		if (auto return_address{ niggerware::utils::memory::return_address() }; niggerware::utils::exploit::is_valid_ret_addr(return_address))
		{
			if (!niggerware::utils::exploit::is_valid_iat_call(offsets::iat_SystemParametersInfoA, return_address))
			{

				if (configs.debug_mode.current.enabled)
				{
					__debugbreak();
				}

				else
				{
					notify::fatal("Invalid return address for %s (0x%X)\nPossible exploit attempt", "SystemParametersInfoA", return_address);
				}

				return NULL;
			}
		}

		return SystemParametersInfoA_o(uiAction, uiParam, pvParam, fWinIni);
	}
	/*
	//=====================================================================================
	*/
	HANDLE WINAPI CreateFileA_h(LPCSTR lpFileName, DWORD dwDesiredAccess, DWORD dwShareMode, LPSECURITY_ATTRIBUTES lpSecurityAttributes, DWORD dwCreationDisposition, DWORD dwFlagsAndAttributes, HANDLE hTemplateFile)
	{
		if (auto return_address{ niggerware::utils::memory::return_address() }; niggerware::utils::exploit::is_valid_ret_addr(return_address))
		{
			if (!niggerware::utils::exploit::is_valid_iat_call(offsets::iat_CreateFileA, return_address))
			{

				if (configs.debug_mode.current.enabled)
				{
					__debugbreak();
				}

				else
				{
					notify::fatal("Invalid return address for %s (0x%X)\nPossible exploit attempt", "CreateFileA", return_address);
				}

				return nullptr;
			}
		}

		return CreateFileA_o(lpFileName, dwDesiredAccess, dwShareMode, lpSecurityAttributes, dwCreationDisposition, dwFlagsAndAttributes, hTemplateFile);
	}
	/*
	//=====================================================================================
	*/
	BOOL WINAPI DeleteFileA_h(LPCSTR lpFileName)
	{
		if (auto return_address{ niggerware::utils::memory::return_address() }; niggerware::utils::exploit::is_valid_ret_addr(return_address))
		{
			if (!niggerware::utils::exploit::is_valid_iat_call(offsets::iat_DeleteFileA, return_address))
			{

				if (configs.debug_mode.current.enabled)
				{
					__debugbreak();
				}

				else
				{
					notify::fatal("Invalid return address for %s (0x%X)\nPossible exploit attempt", "DeleteFileA", return_address);
				}

				return NULL;
			}
		}

		return DeleteFileA_o(lpFileName);
	}
	/*
	//=====================================================================================
	*/
	BOOL WINAPI ReadFile_h(HANDLE hFile, LPVOID lpBuffer, DWORD nNumberOfBytesToRead, LPDWORD lpNumberOfBytesRead, LPOVERLAPPED lpOverlapped)
	{
		if (auto return_address{ niggerware::utils::memory::return_address() }; niggerware::utils::exploit::is_valid_ret_addr(return_address))
		{
			if (!niggerware::utils::exploit::is_valid_iat_call(offsets::iat_ReadFile, return_address))
			{

				if (configs.debug_mode.current.enabled)
				{
					__debugbreak();
				}

				else
				{
					notify::fatal("Invalid return address for %s (0x%X)\nPossible exploit attempt", "ReadFile", return_address);
				}

				return NULL;
			}
		}

		return ReadFile_o(hFile, lpBuffer, nNumberOfBytesToRead, lpNumberOfBytesRead, lpOverlapped);
	}
	/*
	//=====================================================================================
	*/
	BOOL WINAPI WriteFile_h(HANDLE hFile, LPCVOID lpBuffer, DWORD nNumberOfBytesToWrite, LPDWORD lpNumberOfBytesWritten, LPOVERLAPPED lpOverlapped)
	{
		if (auto return_address{ niggerware::utils::memory::return_address() }; niggerware::utils::exploit::is_valid_ret_addr(return_address))
		{
			if (!niggerware::utils::exploit::is_valid_iat_call(offsets::iat_WriteFile, return_address))
			{

				if (configs.debug_mode.current.enabled)
				{
					__debugbreak();
				}

				else
				{
					notify::fatal("Invalid return address for %s (0x%X)\nPossible exploit attempt", "WriteFile", return_address);
				}

				return NULL;
			}
		}

		return WriteFile_o(hFile, lpBuffer, nNumberOfBytesToWrite, lpNumberOfBytesWritten, lpOverlapped);
	}
}

//=====================================================================================