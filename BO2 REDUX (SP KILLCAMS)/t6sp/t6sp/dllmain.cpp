// dllmain.cpp : Defines the entry point for the DLL application.
#include "pch.h"
#include <cstdio>
#include <string>
#include "assets.h"

// DIAGNOSTIC (2026-07-07): temporary instrumentation to bisect an immediate
// silent crash-on-injection report. This DLL previously had zero console
// output wired up -- AllocConsole was never called, so the existing
// printf() calls below have NEVER actually been visible to anyone; "silent
// crash" told us nothing about where it died. This adds a real console +
// breadcrumb prints around every risky init step so the LAST line printed
// before the crash tells us exactly which stage failed. Remove once the
// crash is root-caused.
static void diag_init_console()
{
    AllocConsole();
    FILE* f = nullptr;
    freopen_s(&f, "CONOUT$", "w", stdout);
    freopen_s(&f, "CONOUT$", "w", stderr);
    setvbuf(stdout, nullptr, _IONBF, 0);
    setvbuf(stderr, nullptr, _IONBF, 0);
    diag_log(__FUNCTION__ " console attached\n");
}

static bool directory_exists_at(const std::string& base, const char* relative)
{
    const DWORD attributes = GetFileAttributesA((base + "\\" + relative).c_str());
    return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
}

static void diag_check_environment()
{
    constexpr std::uintptr_t build_date_addr = 0xA329BC;
    constexpr const char* expected_build_date = "Aug 14 2026";

    char exePath[MAX_PATH]{};
    GetModuleFileNameA(nullptr, exePath, MAX_PATH);
    std::string exeDir(exePath);
    if (const auto pos = exeDir.find_last_of("\\/"); pos != std::string::npos)
        exeDir.erase(pos);

    char cwd[MAX_PATH]{};
    GetCurrentDirectoryA(MAX_PATH, cwd);
    diag_log(__FUNCTION__ " exe: %s\n", exePath);
    diag_log(__FUNCTION__ " working directory: %s\n", cwd);

    if (!directory_exists_at(cwd, "redux") && directory_exists_at(exeDir, "redux"))
    {
        const BOOL changed = SetCurrentDirectoryA(exeDir.c_str());
        diag_log(__FUNCTION__ " 'redux' not found in working directory, switched to exe directory: %s\n", changed ? "OK" : "FAILED");
    }

    GetCurrentDirectoryA(MAX_PATH, cwd);
    diag_log(__FUNCTION__ " redux\\scripts: %s\n", directory_exists_at(cwd, "redux\\scripts") ? "found" : "MISSING");
    diag_log(__FUNCTION__ " redux\\ui_scripts: %s\n", directory_exists_at(cwd, "redux\\ui_scripts") ? "found" : "MISSING");

    const auto* buildDate = reinterpret_cast<const char*>(build_date_addr);
    MEMORY_BASIC_INFORMATION mbi{};
    const bool readable = VirtualQuery(buildDate, &mbi, sizeof(mbi)) == sizeof(mbi)
        && mbi.State == MEM_COMMIT
        && (mbi.Protect & (PAGE_READONLY | PAGE_READWRITE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE)) != 0
        && (mbi.Protect & PAGE_GUARD) == 0;
    const bool buildMatches = readable && strncmp(buildDate, expected_build_date, strlen(expected_build_date) + 1) == 0;
    diag_log(__FUNCTION__ " game build: %s\n", buildMatches
        ? "matches (Aug 14 2026)"
        : "UNSUPPORTED -- this t6sp.exe is a different version, hooks will not work");
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD  ul_reason_for_call, LPVOID lpReserved)
{
    if (ul_reason_for_call == DLL_PROCESS_ATTACH)
    {

        diag_init_console();
        diag_log(__FUNCTION__ " our DLL base = %p\n", static_cast<void*>(hModule));
        diag_log(__FUNCTION__ " t6sp.exe base (GetModuleHandleA(NULL)) = %p (IDA/expected = 0x00400000)\n",
               static_cast<void*>(GetModuleHandleA(nullptr)));
        diag_check_environment();
        assets::install();
        diag_log(__FUNCTION__ " calling component_loader::pre_startup()...\n");
        component_loader::pre_startup();
        diag_log(__FUNCTION__ " pre_startup() returned OK\n");
        diag_log(__FUNCTION__ " calling scheduler::init()...\n");
        scheduler::init();
        diag_log(__FUNCTION__ " scheduler::init() returned OK\n");
        diag_log(__FUNCTION__ " calling component_loader::post_startup()...\n");
        component_loader::post_startup();
        diag_log(__FUNCTION__ " post_startup() returned OK\n");
        diag_log("[T6SP] process attached...\n");
    }

    if (ul_reason_for_call == DLL_PROCESS_DETACH)
    {
        component_loader::pre_destroy();
        scheduler::shutdown();
        diag_log("[T6SP] process detached...\n");
    }

    return TRUE;
}