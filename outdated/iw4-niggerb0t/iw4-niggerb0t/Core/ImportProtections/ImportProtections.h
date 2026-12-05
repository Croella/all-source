//=====================================================================================

#pragma once

#include "../Engine/Engine.hpp"

//=====================================================================================

namespace iw4
{
	LPVOID WINAPI VirtualAlloc_h(LPVOID lpAddress, SIZE_T dwSize, DWORD flAllocationType, DWORD flProtect);
	typedef decltype(VirtualAlloc_h)* VirtualAlloc_t;
	extern VirtualAlloc_t VirtualAlloc_o;

	BOOL WINAPI VirtualFree_h(LPVOID lpAddress, SIZE_T dwSize, DWORD dwFreeType);
	typedef decltype(VirtualFree_h)* VirtualFree_t;
	extern VirtualFree_t VirtualFree_o;

	SIZE_T WINAPI VirtualQuery_h(LPCVOID lpAddress, PMEMORY_BASIC_INFORMATION lpBuffer, SIZE_T dwLength);
	typedef decltype(VirtualQuery_h)* VirtualQuery_t;
	extern VirtualQuery_t VirtualQuery_o;

	FARPROC WINAPI GetProcAddress_h(HMODULE hModule, LPCSTR lpProcName);
	typedef decltype(GetProcAddress_h)* GetProcAddress_t;
	extern GetProcAddress_t GetProcAddress_o;

	HINSTANCE WINAPI ShellExecuteA_h(HWND hwnd, LPCSTR lpOperation, LPCSTR lpFile, LPCSTR lpParameters, LPCSTR lpDirectory, INT nShowCmd);
	typedef decltype(ShellExecuteA_h)* ShellExecuteA_t;
	extern ShellExecuteA_t ShellExecuteA_o;

	HMODULE WINAPI LoadLibraryA_h(LPCSTR lpLibFileName);
	typedef decltype(LoadLibraryA_h)* LoadLibraryA_t;
	extern LoadLibraryA_t LoadLibraryA_o;

	BOOL WINAPI FreeLibrary_h(HMODULE hLibModule);
	typedef decltype(FreeLibrary_h)* FreeLibrary_t;
	extern FreeLibrary_t FreeLibrary_o;

	int WINAPI MessageBoxA_h(HWND hWnd, LPCSTR lpText, LPCSTR lpCaption, UINT uType);
	typedef decltype(MessageBoxA_h)* MessageBoxA_t;
	extern MessageBoxA_t MessageBoxA_o;

	BOOL WINAPI SystemParametersInfoA_h(UINT uiAction, UINT uiParam, PVOID pvParam, UINT fWinIni);
	typedef decltype(SystemParametersInfoA_h)* SystemParametersInfoA_t;
	extern SystemParametersInfoA_t SystemParametersInfoA_o;

	HANDLE WINAPI CreateFileA_h(LPCSTR lpFileName, DWORD dwDesiredAccess, DWORD dwShareMode, LPSECURITY_ATTRIBUTES lpSecurityAttributes, DWORD dwCreationDisposition, DWORD dwFlagsAndAttributes, HANDLE hTemplateFile);
	typedef decltype(CreateFileA_h)* CreateFileA_t;
	extern CreateFileA_t CreateFileA_o;

	BOOL WINAPI DeleteFileA_h(LPCSTR lpFileName);
	typedef decltype(DeleteFileA_h)* DeleteFileA_t;
	extern DeleteFileA_t DeleteFileA_o;

	BOOL WINAPI ReadFile_h(HANDLE hFile, LPVOID lpBuffer, DWORD nNumberOfBytesToRead, LPDWORD lpNumberOfBytesRead, LPOVERLAPPED lpOverlapped);
	typedef decltype(ReadFile_h)* ReadFile_t;
	extern ReadFile_t ReadFile_o;

	BOOL WINAPI WriteFile_h(HANDLE hFile, LPCVOID lpBuffer, DWORD nNumberOfBytesToWrite, LPDWORD lpNumberOfBytesWritten, LPOVERLAPPED lpOverlapped);
	typedef decltype(WriteFile_h)* WriteFile_t;
	extern WriteFile_t WriteFile_o;

	class import_protections_c
	{
	public:

		void init();
		void free();
	};

	extern import_protections_c import_protections;
}

//=====================================================================================