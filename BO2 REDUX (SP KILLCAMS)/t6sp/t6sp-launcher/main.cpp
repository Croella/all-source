#include <windows.h>
#include <tlhelp32.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace
{
    constexpr const char* GAME_EXE_NAME = "t6sp.exe";
    constexpr const char* GAME_INSTALL_DIR_NAME = "Call of Duty Black Ops II";
    constexpr const char* DLL_NAME = "t6sp.dll";
    constexpr const char* MOD_DIR_NAME = "redux";
    constexpr const char* USER_CONFIG_NAME = "redux.cfg";
    constexpr const char* WAIT_PID_ARG = "--wait-pid";
    constexpr DWORD WAIT_PID_TIMEOUT_MS = 60000;
    constexpr const char* INJECT_ARG = "--inject";
    constexpr const char* MODS_DIR_NAME = "mods";
    constexpr const char* MOD_MODULE_NAME = "mod.dll";
    constexpr const char* ACTIVE_MOD_PREFIX = "seta redux_mod ";
    constexpr const char* GAME_WINDOW_CLASS = "CoDBlackOps";
    constexpr DWORD GAME_WINDOW_TIMEOUT_MS = 120000;
    constexpr DWORD GAME_WINDOW_POLL_MS = 100;

    // Black Ops II's real Steam App ID -- confirmed via Steam's own
    // storefront API (store.steampowered.com/api/appdetails?appids=202970),
    // not guessed.
    constexpr const char* STEAM_APP_ID = "202970";

    // t6sp.dll is expected next to this launcher, not next to the game exe
    // -- keeps the mod DLL out of the Steam install folder, matching how
    // it's built today (solution-root Release\t6sp.dll).
    std::string get_launcher_dir()
    {
        char selfPath[MAX_PATH]{};
        GetModuleFileNameA(nullptr, selfPath, MAX_PATH);

        std::string path(selfPath);
        const auto pos = path.find_last_of("\\/");
        if (pos != std::string::npos)
            path.erase(pos);

        return path;
    }

    std::string get_dll_path()
    {
        return get_launcher_dir() + "\\" + DLL_NAME;
    }

    bool file_exists(const std::string& path)
    {
        const DWORD attributes = GetFileAttributesA(path.c_str());
        return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0;
    }

    bool is_game_dir(const std::string& dir)
    {
        return !dir.empty() && file_exists(dir + "\\" + GAME_EXE_NAME);
    }

    std::string read_registry_string(HKEY root, const char* subKey, const char* valueName, DWORD viewFlag)
    {
        char buffer[MAX_PATH * 2]{};
        DWORD size = sizeof(buffer);
        if (RegGetValueA(root, subKey, valueName, RRF_RT_REG_SZ | viewFlag, nullptr, buffer, &size) != ERROR_SUCCESS)
            return {};

        std::string value(buffer);
        for (char& c : value)
        {
            if (c == '/')
                c = '\\';
        }
        while (!value.empty() && value.back() == '\\')
            value.pop_back();
        return value;
    }

    std::string find_game_dir_from_uninstall_key()
    {
        const std::string subKey = std::string("SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\Steam App ") + STEAM_APP_ID;
        for (const DWORD view : { RRF_SUBKEY_WOW6464KEY, RRF_SUBKEY_WOW6432KEY })
        {
            const std::string dir = read_registry_string(HKEY_LOCAL_MACHINE, subKey.c_str(), "InstallLocation", view);
            if (is_game_dir(dir))
                return dir;
        }
        return {};
    }

    std::string find_steam_dir()
    {
        std::string dir = read_registry_string(HKEY_CURRENT_USER, "Software\\Valve\\Steam", "SteamPath", 0);
        if (!dir.empty())
            return dir;

        for (const DWORD view : { RRF_SUBKEY_WOW6432KEY, RRF_SUBKEY_WOW6464KEY })
        {
            dir = read_registry_string(HKEY_LOCAL_MACHINE, "SOFTWARE\\Valve\\Steam", "InstallPath", view);
            if (!dir.empty())
                return dir;
        }
        return {};
    }

    std::string read_text_file(const std::string& path)
    {
        const HANDLE file = CreateFileA(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (file == INVALID_HANDLE_VALUE)
            return {};

        std::string text;
        char chunk[4096];
        DWORD bytesRead = 0;
        while (ReadFile(file, chunk, sizeof(chunk), &bytesRead, nullptr) && bytesRead > 0)
            text.append(chunk, bytesRead);

        CloseHandle(file);
        return text;
    }

    std::string find_game_dir_from_steam_libraries()
    {
        const std::string steamDir = find_steam_dir();
        if (steamDir.empty())
            return {};

        const std::string suffix = std::string("\\steamapps\\common\\") + GAME_INSTALL_DIR_NAME;
        if (is_game_dir(steamDir + suffix))
            return steamDir + suffix;

        const std::string vdf = read_text_file(steamDir + "\\steamapps\\libraryfolders.vdf");
        const std::string key = "\"path\"";
        for (size_t pos = vdf.find(key); pos != std::string::npos; pos = vdf.find(key, pos))
        {
            pos += key.size();
            const size_t open = vdf.find('"', pos);
            if (open == std::string::npos)
                break;

            std::string library;
            size_t i = open + 1;
            for (; i < vdf.size() && vdf[i] != '"'; ++i)
            {
                if (vdf[i] == '\\' && i + 1 < vdf.size())
                    ++i;
                library.push_back(vdf[i]);
            }
            pos = i;

            if (is_game_dir(library + suffix))
                return library + suffix;
        }
        return {};
    }

    bool is_directory(const std::string& path)
    {
        const DWORD attributes = GetFileAttributesA(path.c_str());
        return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
    }

    bool copy_directory(const std::string& source, const std::string& target, int& copiedFiles)
    {
        if (!is_directory(target) && !CreateDirectoryA(target.c_str(), nullptr))
        {
            printf("[t6sp-launcher] CreateDirectoryA('%s') failed (%lu)\n", target.c_str(), GetLastError());
            return false;
        }

        WIN32_FIND_DATAA data{};
        const HANDLE find = FindFirstFileA((source + "\\*").c_str(), &data);
        if (find == INVALID_HANDLE_VALUE)
            return true;

        bool ok = true;
        do
        {
            const std::string name = data.cFileName;
            if (name == "." || name == "..")
                continue;

            const std::string sourcePath = source + "\\" + name;
            const std::string targetPath = target + "\\" + name;
            if (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
            {
                ok = copy_directory(sourcePath, targetPath, copiedFiles) && ok;
            }
            else if (_stricmp(name.c_str(), USER_CONFIG_NAME) != 0)
            {
                if (CopyFileA(sourcePath.c_str(), targetPath.c_str(), FALSE))
                {
                    ++copiedFiles;
                }
                else
                {
                    printf("[t6sp-launcher] CopyFileA('%s') failed (%lu)\n", sourcePath.c_str(), GetLastError());
                    ok = false;
                }
            }
        } while (FindNextFileA(find, &data));

        FindClose(find);
        return ok;
    }

    bool install_mod_files(const std::string& gameDir)
    {
        const std::string source = get_launcher_dir() + "\\" + MOD_DIR_NAME;
        const std::string target = gameDir + "\\" + MOD_DIR_NAME;

        if (_stricmp(source.c_str(), target.c_str()) == 0)
            return true;

        if (!is_directory(source))
        {
            printf("[t6sp-launcher] WARNING: no '%s' folder next to the launcher -- scripts in the game folder are used as-is\n", MOD_DIR_NAME);
            return true;
        }

        int copiedFiles = 0;
        const bool ok = copy_directory(source, target, copiedFiles);
        printf("[t6sp-launcher] installed %d mod file(s) into '%s'\n", copiedFiles, target.c_str());
        return ok;
    }

    std::string read_active_mod(const std::string& gameDir)
    {
        const std::string text = read_text_file(gameDir + "\\" + MOD_DIR_NAME + "\\" + USER_CONFIG_NAME);
        std::string active;
        size_t lineStart = 0;
        while (lineStart < text.size())
        {
            size_t lineEnd = text.find('\n', lineStart);
            if (lineEnd == std::string::npos)
                lineEnd = text.size();

            const std::string line = text.substr(lineStart, lineEnd - lineStart);
            lineStart = lineEnd + 1;
            if (line.rfind(ACTIVE_MOD_PREFIX, 0) != 0)
                continue;

            const size_t open = line.find('"');
            const size_t close = open == std::string::npos ? std::string::npos : line.find('"', open + 1);
            if (close != std::string::npos)
                active = line.substr(open + 1, close - open - 1);
        }

        if (active == "." || active == ".." || active.find_first_of("/\\:*?\"<>|") != std::string::npos)
            return {};
        return active;
    }

    std::string find_mod_module(const std::string& gameDir)
    {
        const std::string activeMod = read_active_mod(gameDir);
        if (activeMod.empty())
            return {};

        const std::string modulePath = gameDir + "\\" + MODS_DIR_NAME + "\\" + activeMod + "\\" + MOD_MODULE_NAME;
        return file_exists(modulePath) ? modulePath : std::string();
    }

    std::string find_game_dir()
    {
        const std::string launcherDir = get_launcher_dir();
        if (is_game_dir(launcherDir))
            return launcherDir;

        std::string dir = find_game_dir_from_uninstall_key();
        if (!dir.empty())
            return dir;

        return find_game_dir_from_steam_libraries();
    }

    // Scans running processes by name (CreateToolhelp32Snapshot), not by a
    // remembered PID from our own CreateProcessA call -- t6sp.exe is a
    // Steam CEG-wrapped binary, and CEG-wrapped games commonly self-decrypt
    // and re-exec, so the PID that ends up actually running the real game
    // may not be the one CreateProcessA handed back.
    DWORD find_process_by_name(const char* exeName)
    {
        const HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (snapshot == INVALID_HANDLE_VALUE)
            return 0;

        PROCESSENTRY32 entry{};
        entry.dwSize = sizeof(entry);

        DWORD pid = 0;
        if (Process32First(snapshot, &entry))
        {
            do
            {
                if (_stricmp(entry.szExeFile, exeName) == 0)
                {
                    pid = entry.th32ProcessID;
                    break;
                }
            } while (Process32Next(snapshot, &entry));
        }

        CloseHandle(snapshot);
        return pid;
    }

    struct window_search
    {
        DWORD pid;
        bool found;
    };

    BOOL CALLBACK find_game_window(HWND window, LPARAM param)
    {
        window_search& search = *reinterpret_cast<window_search*>(param);
        DWORD windowPid = 0;
        GetWindowThreadProcessId(window, &windowPid);
        if (windowPid != search.pid)
            return TRUE;

        char className[64]{};
        if (GetClassNameA(window, className, sizeof(className)) == 0 || strcmp(className, GAME_WINDOW_CLASS) != 0)
            return TRUE;

        search.found = true;
        return FALSE;
    }

    DWORD wait_for_game_window()
    {
        for (DWORD waited = 0; waited < GAME_WINDOW_TIMEOUT_MS; waited += GAME_WINDOW_POLL_MS)
        {
            const DWORD pid = find_process_by_name(GAME_EXE_NAME);
            if (pid)
            {
                window_search search{ pid, false };
                EnumWindows(&find_game_window, reinterpret_cast<LPARAM>(&search));
                if (search.found)
                    return pid;
            }
            Sleep(GAME_WINDOW_POLL_MS);
        }
        return 0;
    }

    // REVERTED (2026-09-24), twice over now: CreateProcessA(CREATE_SUSPENDED)
    // + inject-before-resume (both via CreateRemoteThread and, separately,
    // via QueueUserAPC "early bird") reliably reached "DllMain completes
    // cleanly" but then the game closed itself shortly after, before ever
    // rendering a frame -- identically across both injection techniques,
    // which meant the problem was never the injection method. Root cause:
    // Steam CEG (this game's anti-tamper wrapper) performs its own
    // integrity self-check once, early in startup, and kills the process
    // if it finds its own code already modified -- which our DetourAttach
    // hooks do, being code patches. A separately confirmed WORKING
    // reference tool (T6SP-Mod-Launcher.exe, already present in the game's
    // install folder) proves the fix: don't hook before the game starts --
    // let the game run normally and pass its own CEG self-check first,
    // THEN attach and inject. That tool's own strings show exactly this
    // shape: CreateToolhelp32Snapshot/Process32Next to find an already- or
    // newly-running process by name, OpenProcess, then plain
    // CreateRemoteThread+LoadLibraryA. Matched here.
    bool inject_dll(DWORD pid, const std::string& dllPath)
    {
        const HANDLE hProcess = OpenProcess(
            PROCESS_CREATE_THREAD | PROCESS_QUERY_INFORMATION | PROCESS_VM_OPERATION | PROCESS_VM_WRITE | PROCESS_VM_READ,
            FALSE, pid);
        if (!hProcess)
        {
            printf("[t6sp-launcher] OpenProcess(pid=%lu) failed (%lu)\n", pid, GetLastError());
            return false;
        }

        const SIZE_T pathSize = dllPath.size() + 1;
        LPVOID remoteMem = VirtualAllocEx(hProcess, nullptr, pathSize, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        if (!remoteMem)
        {
            printf("[t6sp-launcher] VirtualAllocEx failed (%lu)\n", GetLastError());
            CloseHandle(hProcess);
            return false;
        }

        if (!WriteProcessMemory(hProcess, remoteMem, dllPath.c_str(), pathSize, nullptr))
        {
            printf("[t6sp-launcher] WriteProcessMemory failed (%lu)\n", GetLastError());
            VirtualFreeEx(hProcess, remoteMem, 0, MEM_RELEASE);
            CloseHandle(hProcess);
            return false;
        }

        const HMODULE hKernel32 = GetModuleHandleA("kernel32.dll");
        const auto loadLibraryAddr = reinterpret_cast<LPTHREAD_START_ROUTINE>(
            reinterpret_cast<void*>(GetProcAddress(hKernel32, "LoadLibraryA")));
        if (!loadLibraryAddr)
        {
            printf("[t6sp-launcher] GetProcAddress(LoadLibraryA) failed (%lu)\n", GetLastError());
            VirtualFreeEx(hProcess, remoteMem, 0, MEM_RELEASE);
            CloseHandle(hProcess);
            return false;
        }

        const HANDLE hRemoteThread = CreateRemoteThread(hProcess, nullptr, 0, loadLibraryAddr, remoteMem, 0, nullptr);
        if (!hRemoteThread)
        {
            printf("[t6sp-launcher] CreateRemoteThread failed (%lu)\n", GetLastError());
            VirtualFreeEx(hProcess, remoteMem, 0, MEM_RELEASE);
            CloseHandle(hProcess);
            return false;
        }

        WaitForSingleObject(hRemoteThread, INFINITE);

        DWORD remoteModuleBase = 0;
        GetExitCodeThread(hRemoteThread, &remoteModuleBase); // LoadLibraryA's return value (HMODULE)

        CloseHandle(hRemoteThread);
        VirtualFreeEx(hProcess, remoteMem, 0, MEM_RELEASE);
        CloseHandle(hProcess);

        if (!remoteModuleBase)
        {
            printf("[t6sp-launcher] LoadLibraryA returned NULL in the target process -- DLL failed to load\n");
            return false;
        }

        printf("[t6sp-launcher] injected '%s' into pid=%lu, remote module base = 0x%08lX\n", dllPath.c_str(), pid, remoteModuleBase);
        return true;
    }
}

int main(int argc, char** argv)
{
    if (argc == 4 && _stricmp(argv[1], INJECT_ARG) == 0)
    {
        const DWORD targetPid = strtoul(argv[2], nullptr, 10);
        const std::string modulePath = argv[3];
        if (!targetPid || !file_exists(modulePath))
        {
            printf("[t6sp-launcher] ERROR: invalid %s arguments (pid='%s', module='%s')\n", INJECT_ARG, argv[2], argv[3]);
            return 1;
        }
        return inject_dll(targetPid, modulePath) ? 0 : 1;
    }

    for (int i = 1; i + 1 < argc; ++i)
    {
        if (_stricmp(argv[i], WAIT_PID_ARG) != 0)
            continue;

        const DWORD waitPid = strtoul(argv[i + 1], nullptr, 10);
        const HANDLE hOldGame = waitPid ? OpenProcess(SYNCHRONIZE, FALSE, waitPid) : nullptr;
        if (hOldGame)
        {
            printf("[t6sp-launcher] waiting for pid=%lu to exit...\n", waitPid);
            const DWORD waitResult = WaitForSingleObject(hOldGame, WAIT_PID_TIMEOUT_MS);
            CloseHandle(hOldGame);
            if (waitResult != WAIT_OBJECT_0)
            {
                printf("[t6sp-launcher] ERROR: pid=%lu did not exit in time\n", waitPid);
                return 1;
            }
        }
    }

    const std::string dllPath = get_dll_path();
    const std::string gameDir = find_game_dir();
    if (gameDir.empty())
    {
        printf("[t6sp-launcher] ERROR: couldn't find %s -- put this launcher in your Black Ops II folder (next to %s)\n", GAME_INSTALL_DIR_NAME, GAME_EXE_NAME);
        return 1;
    }

    const std::string gameExePath = gameDir + "\\" + GAME_EXE_NAME;
    printf("[t6sp-launcher] game: %s\n", gameExePath.c_str());
    printf("[t6sp-launcher] dll:  %s\n", dllPath.c_str());

    if (!file_exists(dllPath))
    {
        printf("[t6sp-launcher] ERROR: '%s' not found next to the launcher -- build t6sp.dll and copy it alongside this exe first\n", dllPath.c_str());
        return 1;
    }

    if (!install_mod_files(gameDir))
    {
        printf("[t6sp-launcher] ERROR: failed to copy mod files into the game folder -- close the game and try again\n");
        return 1;
    }

    // Standard Steamworks dev workaround, kept from the earlier fix attempt
    // -- harmless either way, and still correct practice for launching a
    // Steam game directly instead of through Steam's own process.
    const std::string steamAppIdPath = gameDir + "\\steam_appid.txt";
    HANDLE hAppIdFile = CreateFileA(steamAppIdPath.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hAppIdFile != INVALID_HANDLE_VALUE)
    {
        DWORD written = 0;
        WriteFile(hAppIdFile, STEAM_APP_ID, static_cast<DWORD>(strlen(STEAM_APP_ID)), &written, nullptr);
        CloseHandle(hAppIdFile);
    }
    SetEnvironmentVariableA("SteamAppId", STEAM_APP_ID);
    SetEnvironmentVariableA("SteamGameId", STEAM_APP_ID);

    DWORD pid = find_process_by_name(GAME_EXE_NAME);
    if (pid)
    {
        printf("[t6sp-launcher] %s already running, pid=%lu\n", GAME_EXE_NAME, pid);
    }
    else
    {
        char cmdLine[MAX_PATH]{};
        sprintf_s(cmdLine, "\"%s\"", gameExePath.c_str());

        STARTUPINFOA si{};
        si.cb = sizeof(si);
        PROCESS_INFORMATION pi{};

        // Plain launch -- no CREATE_SUSPENDED. Let the game run its own
        // startup (including its CEG self-check) all the way through
        // uninterrupted; see inject_dll's comment for why.
        if (!CreateProcessA(gameExePath.c_str(), cmdLine, nullptr, nullptr, FALSE, 0, nullptr, gameDir.c_str(), &si, &pi))
        {
            printf("[t6sp-launcher] CreateProcessA failed (%lu)\n", GetLastError());
            return 1;
        }
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        printf("[t6sp-launcher] launched, waiting for the game window...\n");
    }

    pid = wait_for_game_window();
    if (!pid)
    {
        printf("[t6sp-launcher] ERROR: the %s window never appeared\n", GAME_EXE_NAME);
        return 1;
    }
    printf("[t6sp-launcher] game window is up, pid=%lu\n", pid);

    const std::string modModulePath = find_mod_module(gameDir);
    if (!modModulePath.empty() && !inject_dll(pid, modModulePath))
        printf("[t6sp-launcher] WARNING: failed to inject '%s'\n", modModulePath.c_str());

    const bool injected = inject_dll(pid, dllPath);
    return injected ? 0 : 1;
}
