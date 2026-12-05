// iw4-redux.exe: runs the game's iw4sp.exe inside this process, the way h1-mod runs H1, with the map
// loader (src/dll/mapload_dll.cpp: zone redirect + volumetrics) built in. Replaces injecting
// iw4r_mapload.dll into a running game: the hooks are in before the game's first instruction, and
// Steam doesn't relaunch the game (that came from the SteamStub wrapper's ownership check, which
// this skips).
//
// How:
//  1. Find the game folder (IW4R_GAME_DIR, the working directory, this exe's folder, the default
//     Steam install) and make it the working directory and a DLL search folder.
//  2. Map iw4sp.exe as an image with LoadLibraryEx(DONT_RESOLVE_DLL_REFERENCES): the system loader
//     maps and relocates it and registers it (module list, exception tables), but runs nothing.
//  3. Resolve its imports ourselves (DLLs from the game folder first).
//  4. Make it the process's main module (PEB ImageBaseAddress), so GetModuleHandle(nullptr) and
//     GetModuleFileName(nullptr) mean the game, for the game and for the loader's scans.
//  5. Static TLS: the game's TLS index is pointed at ours, and our TLS block starts with room for
//     the game's TLS data (g_gameTls). A TLS callback here fills it from the game's template for
//     every new thread and runs the game's own TLS callbacks.
//  6. Start the map loader hooks, then call the game's real entry point. The .bind section's
//     SteamStub (DRM wrapper; flags say the code isn't encrypted) is skipped: its header holds the
//     original entry point and the Steam app id (set as SteamAppId so SteamAPI_Init works without
//     a Steam launch).
//
// Command-line arguments are the game's (GetCommandLine is shared): iw4-redux.exe +devmap geotest.

#include <windows.h>
#include <d3d9.h>

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

#include "dll/console.h"

void mapload_start();  // src/dll/mapload_dll.cpp (IW4R_MAPLOAD_EMBEDDED)
#include "dll/volumetric.h"

extern "C" unsigned long _tls_index;  // this exe's static TLS slot (CRT tlssup)

namespace {

// Our static TLS block starts with this (only the CRT's 1-byte _tls_start can come before it; checked
// at startup). The game's TLS data lives here: its code addresses it at fixed offsets from the
// block start. This file must stay first in the target's source list so nothing else of ours lands
// before it.
constexpr size_t kGameTlsRoom = 0x1000;
__declspec(thread) alignas(16) uint8_t g_gameTls[kGameTlsRoom];

uint8_t* g_game = nullptr;  // mapped iw4sp.exe
const uint8_t* g_tlsTemplate = nullptr;
size_t g_tlsTemplateSize = 0, g_tlsZeroFill = 0;
PIMAGE_TLS_CALLBACK* g_gameTlsCallbacks = nullptr;
std::string g_logPath;

void logf(const char* fmt, ...) {
    if (g_logPath.empty()) return;
    char line[1024];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(line, sizeof line, fmt, ap);
    va_end(ap);
    if (FILE* f = std::fopen(g_logPath.c_str(), "a")) {
        std::fprintf(f, "[launcher] %s\n", line);
        std::fclose(f);
    }
}

[[noreturn]] void fail(const std::string& msg) {
    logf("error: %s", msg.c_str());
    MessageBoxA(nullptr, msg.c_str(), "iw4-redux", MB_OK | MB_ICONERROR);
    ExitProcess(1);
}

std::string env(const char* name) {
    char buf[MAX_PATH * 2] = "";
    const DWORD n = GetEnvironmentVariableA(name, buf, sizeof buf);
    return n > 0 && n < sizeof buf ? std::string(buf) : std::string();
}

bool hasGameExe(const std::string& dir) {
    return !dir.empty() && GetFileAttributesA((dir + "\\iw4sp.exe").c_str()) != INVALID_FILE_ATTRIBUTES;
}

std::string findGameDir() {
    if (std::string d = env("IW4R_GAME_DIR"); hasGameExe(d)) return d;
    char buf[MAX_PATH] = "";
    if (GetCurrentDirectoryA(MAX_PATH, buf) && hasGameExe(buf)) return buf;
    if (GetModuleFileNameA(nullptr, buf, MAX_PATH)) {
        std::string d = buf;
        d.resize(d.find_last_of("\\/") == std::string::npos ? 0 : d.find_last_of("\\/"));
        if (hasGameExe(d)) return d;
    }
    const char* steam = "C:\\Program Files (x86)\\Steam\\steamapps\\common\\Call of Duty Modern Warfare 2";
    if (hasGameExe(steam)) return steam;
    return {};
}

std::string g_gameExe;  // full path of iw4sp.exe

// GetModuleFileName(nullptr) reads the process's first module entry (this exe), not the PEB image
// base, so the game's own calls are answered with its path here.
DWORD WINAPI gameGetModuleFileNameA(HMODULE m, LPSTR out, DWORD size) {
    if (m && m != reinterpret_cast<HMODULE>(g_game)) return GetModuleFileNameA(m, out, size);
    if (!size) return 0;
    const DWORD n = static_cast<DWORD>(g_gameExe.size());
    const DWORD c = n < size ? n : size - 1;
    std::memcpy(out, g_gameExe.c_str(), c);
    out[c] = 0;
    SetLastError(n < size ? ERROR_SUCCESS : ERROR_INSUFFICIENT_BUFFER);
    return n < size ? n : size;
}
DWORD WINAPI gameGetModuleFileNameW(HMODULE m, LPWSTR out, DWORD size) {
    if (m && m != reinterpret_cast<HMODULE>(g_game)) return GetModuleFileNameW(m, out, size);
    if (!size) return 0;
    wchar_t w[MAX_PATH * 2];
    const int n = MultiByteToWideChar(CP_ACP, 0, g_gameExe.c_str(), -1, w, MAX_PATH * 2) - 1;
    if (n < 0) return 0;
    const DWORD c = static_cast<DWORD>(n) < size ? static_cast<DWORD>(n) : size - 1;
    std::memcpy(out, w, c * sizeof(wchar_t));
    out[c] = 0;
    SetLastError(static_cast<DWORD>(n) < size ? ERROR_SUCCESS : ERROR_INSUFFICIENT_BUFFER);
    return static_cast<DWORD>(n) < size ? static_cast<DWORD>(n) : size;
}

// Imports the game gets from us instead.
FARPROC importOverride(const std::string& fn) {
    if (fn == "GetModuleFileNameA") return reinterpret_cast<FARPROC>(gameGetModuleFileNameA);
    if (fn == "GetModuleFileNameW") return reinterpret_cast<FARPROC>(gameGetModuleFileNameW);
    if (fn == "GetCursorPos") return reinterpret_cast<FARPROC>(console::gameGetCursorPos);
    if (fn == "SetCursorPos") return reinterpret_cast<FARPROC>(console::gameSetCursorPos);
    return nullptr;
}

IMAGE_NT_HEADERS* ntOf(uint8_t* base) {
    return reinterpret_cast<IMAGE_NT_HEADERS*>(base + reinterpret_cast<IMAGE_DOS_HEADER*>(base)->e_lfanew);
}

// The game's imports, DLLs from its own folder first (steam_api64, bink2w64), like a normal launch
// from that folder.
void resolveImports(uint8_t* base, const std::string& gameDir) {
    const IMAGE_DATA_DIRECTORY& dir = ntOf(base)->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!dir.VirtualAddress) return;
    int dlls = 0, fns = 0;
    for (auto* id = reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>(base + dir.VirtualAddress); id->Name; id++) {
        const char* name = reinterpret_cast<const char*>(base + id->Name);
        const std::string local = gameDir + "\\" + name;
        HMODULE m = GetFileAttributesA(local.c_str()) != INVALID_FILE_ATTRIBUTES
                        ? LoadLibraryExA(local.c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH)
                        : LoadLibraryA(name);
        if (!m) fail(std::string("The game needs ") + name + ", which didn't load (error " + std::to_string(GetLastError()) + ").");
        auto* names = reinterpret_cast<IMAGE_THUNK_DATA*>(base + (id->OriginalFirstThunk ? id->OriginalFirstThunk : id->FirstThunk));
        auto* iat = reinterpret_cast<IMAGE_THUNK_DATA*>(base + id->FirstThunk);
        for (; names->u1.AddressOfData; names++, iat++) {
            FARPROC f;
            std::string what;
            if (IMAGE_SNAP_BY_ORDINAL(names->u1.Ordinal)) {
                f = GetProcAddress(m, MAKEINTRESOURCEA(IMAGE_ORDINAL(names->u1.Ordinal)));
                what = "#" + std::to_string(IMAGE_ORDINAL(names->u1.Ordinal));
            } else {
                what = reinterpret_cast<IMAGE_IMPORT_BY_NAME*>(base + names->u1.AddressOfData)->Name;
                f = GetProcAddress(m, what.c_str());
                if (FARPROC o = f ? importOverride(what) : nullptr) f = o;
            }
            if (!f) fail(std::string("The game imports ") + name + "!" + what + ", which isn't there.");
            DWORD old = 0;
            VirtualProtect(&iat->u1.Function, sizeof(void*), PAGE_READWRITE, &old);
            iat->u1.Function = reinterpret_cast<ULONGLONG>(f);
            VirtualProtect(&iat->u1.Function, sizeof(void*), old, &old);
            fns++;
        }
        dlls++;
    }
    logf("imports: %d functions from %d DLLs", fns, dlls);
}

// SteamStub (variant 3.1, x64) header: 0xF0 bytes right before the .bind entry point, XOR-chained.
struct SteamStub {
    uint32_t signature = 0, appId = 0, flags = 0;
    uint64_t originalEntry = 0;
};
bool readSteamStub(uint8_t* base, SteamStub& out) {
    const uint32_t ep = ntOf(base)->OptionalHeader.AddressOfEntryPoint;
    if (ep < 0xF0) return false;
    uint8_t h[0xF0];
    std::memcpy(h, base + ep - 0xF0, sizeof h);
    uint32_t key;
    std::memcpy(&key, h, 4);
    for (size_t x = 4; x < sizeof h; x += 4) {
        uint32_t v;
        std::memcpy(&v, h + x, 4);
        const uint32_t plain = v ^ key;
        std::memcpy(h + x, &plain, 4);
        key = v;
    }
    std::memcpy(&out.signature, h + 4, 4);
    std::memcpy(&out.originalEntry, h + 0x20, 8);
    std::memcpy(&out.appId, h + 0x38, 4);
    std::memcpy(&out.flags, h + 0x3C, 4);
    return out.signature == 0xC0DEC0DF;
}

// ---- the game's Present -------------------------------------------------------------------------
// iw4sp+0x450AB (R_ present, this build):  mov rax,[rcx] / call [rax+18h]   (swapChain->Present)
// becomes  call [rip+slot]  -> gamePresent, which does the loader's per-frame work and then makes
// the same virtual call, so whatever the overlays hooked runs exactly as before.
constexpr uint32_t kPresentCall = 0x450AB;
constexpr uint8_t kPresentCtx[] = {0x48, 0x8B, 0x8C, 0xCF, 0x88, 0x32, 0x11, 0x04,  // mov rcx,[rdi+rcx*8+swapChains]
                                   0x48, 0x8B, 0x01, 0xFF, 0x50, 0x18,              // mov rax,[rcx]; call [rax+18h]
                                   0xBA, 0x00, 0x00, 0x00, 0x80};                   // mov edx,80000000h

HRESULT gamePresent(IDirect3DSwapChain9* sc, const RECT* src, const RECT* dst, HWND wnd, const RGNDATA* dirty, DWORD flags) {
    volumetric::presentFromGame(sc);
    return sc->Present(src, dst, wnd, dirty, flags);
}

// An 8-byte slot within 2 GB of `image` for the rip-relative call.
void** allocNear(uint8_t* image) {
    SYSTEM_INFO si;
    GetSystemInfo(&si);
    const uintptr_t gran = si.dwAllocationGranularity, base = reinterpret_cast<uintptr_t>(image);
    for (uintptr_t d = gran; d < 0x70000000; d += gran)
        for (uintptr_t a : {base - d, base + 0x5000000 + d}) {  // below the image, or past its end
            if (void* p = VirtualAlloc(reinterpret_cast<void*>(a & ~(gran - 1)), gran, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE))
                return static_cast<void**>(p);
        }
    return nullptr;
}

bool patchPresentCall(uint8_t* base) {
    uint8_t* at = base + kPresentCall - 8;
    if (std::memcmp(at, kPresentCtx, sizeof kPresentCtx) != 0) return false;
    void** slot = allocNear(base);
    if (!slot) return false;
    *slot = reinterpret_cast<void*>(gamePresent);
    uint8_t* call = base + kPresentCall;
    const int64_t rel = reinterpret_cast<uint8_t*>(slot) - (call + 6);
    if (rel < INT32_MIN || rel > INT32_MAX) return false;
    DWORD old = 0;
    if (!VirtualProtect(call, 6, PAGE_EXECUTE_READWRITE, &old)) return false;
    call[0] = 0xFF;
    call[1] = 0x15;  // call [rip+rel32]
    const int32_t r32 = static_cast<int32_t>(rel);
    std::memcpy(call + 2, &r32, 4);
    VirtualProtect(call, 6, old, &old);
    FlushInstructionCache(GetCurrentProcess(), call, 6);
    return true;
}

uint8_t* tlsBlock() {
    auto** slots = reinterpret_cast<uint8_t**>(__readgsqword(0x58));  // TEB ThreadLocalStoragePointer
    return slots ? slots[_tls_index] : nullptr;
}

// This thread's copy of the game's TLS data, from its template.
void initGameTls() {
    if (uint8_t* b = tlsBlock()) {
        std::memcpy(b, g_tlsTemplate, g_tlsTemplateSize);
        std::memset(b + g_tlsTemplateSize, 0, g_tlsZeroFill);
    }
}

void runGameTlsCallbacks(DWORD reason) {
    if (!g_gameTlsCallbacks) return;
    for (PIMAGE_TLS_CALLBACK* cb = g_gameTlsCallbacks; *cb; cb++) (*cb)(g_game, reason, nullptr);
}

void NTAPI tlsCallback(PVOID, DWORD reason, PVOID) {
    if (!g_game || !g_tlsTemplate) return;  // before the game is set up
    if (reason == DLL_THREAD_ATTACH) {
        initGameTls();
        runGameTlsCallbacks(DLL_THREAD_ATTACH);
    } else if (reason == DLL_THREAD_DETACH) {
        runGameTlsCallbacks(DLL_THREAD_DETACH);
    }
}

void setupTls(uint8_t* base) {
    const IMAGE_DATA_DIRECTORY& dir = ntOf(base)->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_TLS];
    if (!dir.VirtualAddress) return;
    auto* tls = reinterpret_cast<IMAGE_TLS_DIRECTORY64*>(base + dir.VirtualAddress);
    g_tlsTemplate = reinterpret_cast<const uint8_t*>(tls->StartAddressOfRawData);
    g_tlsTemplateSize = static_cast<size_t>(tls->EndAddressOfRawData - tls->StartAddressOfRawData);
    g_tlsZeroFill = tls->SizeOfZeroFill;
    const size_t need = g_tlsTemplateSize + g_tlsZeroFill;
    uint8_t* block = tlsBlock();
    const size_t ours = static_cast<size_t>(g_gameTls - block);  // where our room starts in the block
    if (!block || ours > 16 || need > kGameTlsRoom + ours)
        fail("The game's thread-local data doesn't fit this launcher's (needs " + std::to_string(need) + " bytes, room at +" +
             std::to_string(ours) + ").");
    DWORD old = 0;
    auto* index = reinterpret_cast<DWORD*>(tls->AddressOfIndex);
    VirtualProtect(index, 4, PAGE_READWRITE, &old);
    *index = _tls_index;
    VirtualProtect(index, 4, old, &old);
    g_gameTlsCallbacks = reinterpret_cast<PIMAGE_TLS_CALLBACK*>(tls->AddressOfCallBacks);
    initGameTls();
    logf("tls: %zu bytes (+%zu zero) in slot %lu", g_tlsTemplateSize, g_tlsZeroFill, _tls_index);
}

// Offline check of the console overlay (IW4R_CONSOLE_TEST=<out.bmp>, IW4R_CONSOLE_TEST_TEXT=<typed>):
// a hidden window + D3D9 device of our own go through the same hooks as the game's; press ~ (with
// Shift if the text starts with '+'), type, present a few frames, save the overlay's back buffer.
LRESULT CALLBACK testProc(HWND h, UINT m, WPARAM w, LPARAM l) { return DefWindowProcA(h, m, w, l); }
[[noreturn]] void consoleTest(const std::string& out) {
    WNDCLASSA wc{};
    wc.lpfnWndProc = testProc;
    wc.hInstance = GetModuleHandleA(nullptr);
    wc.lpszClassName = "iw4redux_test";
    RegisterClassA(&wc);
    HWND hw = CreateWindowA(wc.lpszClassName, "console test", WS_OVERLAPPEDWINDOW, 0, 0, 1280, 720, nullptr, nullptr, wc.hInstance, nullptr);
    IDirect3D9* d9 = Direct3DCreate9(D3D_SDK_VERSION);
    D3DPRESENT_PARAMETERS pp{};
    pp.Windowed = TRUE;
    pp.SwapEffect = D3DSWAPEFFECT_DISCARD;
    pp.BackBufferFormat = D3DFMT_A8R8G8B8;
    pp.BackBufferWidth = 1280;
    pp.BackBufferHeight = 720;
    pp.hDeviceWindow = hw;
    IDirect3DDevice9* dev = nullptr;
    if (!d9 || FAILED(d9->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, hw, D3DCREATE_HARDWARE_VERTEXPROCESSING, &pp, &dev)) || !dev)
        fail("console test: no device");
    auto frame = [&] {
        MSG msg;
        while (PeekMessageA(&msg, nullptr, 0, 0, PM_REMOVE)) DispatchMessageA(&msg);
        dev->Clear(0, nullptr, D3DCLEAR_TARGET, D3DCOLOR_XRGB(40, 70, 90), 1, 0);
        IDirect3DSwapChain9* sc = nullptr;  // presented the way the game's patched call does
        if (SUCCEEDED(dev->GetSwapChain(0, &sc)) && sc) {
            gamePresent(sc, nullptr, nullptr, nullptr, nullptr, 0);
            sc->Release();
        }
    };
    frame();  // hooks the window
    std::string text = env("IW4R_CONSOLE_TEST_TEXT");
    const bool full = !text.empty() && text[0] == '+';
    if (full) text.erase(0, 1);
    if (full) console::testShift(true);
    SendMessageA(hw, WM_KEYDOWN, VK_OEM_3, 0x29 << 16);
    SendMessageA(hw, WM_CHAR, '`', 0x29 << 16);
    console::testShift(false);
    for (int i = 0; i < 2; i++) frame();
    for (char c : text) {
        if (c == '|') {  // Enter
            SendMessageA(hw, WM_KEYDOWN, VK_RETURN, 0);
            SendMessageA(hw, WM_KEYUP, VK_RETURN, 0);
            for (int i = 0; i < 3; i++) frame();
            continue;
        }
        SendMessageA(hw, WM_CHAR, static_cast<WPARAM>(c), 0);
    }
    for (int i = 0; i < 3; i++) frame();
    console::testSnapshot(out);
    frame();
    logf("console test: wrote %s", out.c_str());
    ExitProcess(GetFileAttributesA(out.c_str()) != INVALID_FILE_ATTRIBUTES ? 0 : 3);
}

}  // namespace

// Our TLS callback (runs for every thread start/exit in the process).
#pragma comment(linker, "/INCLUDE:_tls_used")
#pragma comment(linker, "/INCLUDE:iw4r_tls_callback")
#pragma const_seg(".CRT$XLB")
extern "C" const PIMAGE_TLS_CALLBACK iw4r_tls_callback = tlsCallback;
#pragma const_seg()

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int) {
    {
        char buf[MAX_PATH] = ".";
        const DWORD n = GetEnvironmentVariableA("LOCALAPPDATA", buf, MAX_PATH);
        std::string dir = n && n < MAX_PATH ? std::string(buf) + "\\iw4-radiant" : std::string(".");
        CreateDirectoryA(dir.c_str(), nullptr);
        g_logPath = env("IW4R_MAPLOAD_LOG");
        if (g_logPath.empty()) g_logPath = dir + "\\mapload.log";
    }
    g_gameTls[0] = 0;  // keep the TLS room referenced

    const std::string gameDir = findGameDir();
    if (gameDir.empty())
        fail("iw4sp.exe wasn't found. Run this from the game folder, or set IW4R_GAME_DIR to it.");
    SetCurrentDirectoryA(gameDir.c_str());
    SetDllDirectoryA(gameDir.c_str());
    const std::string exe = gameDir + "\\iw4sp.exe";
    g_gameExe = exe;
    logf("--- iw4-redux: loading %s ---", exe.c_str());

    auto* base = reinterpret_cast<uint8_t*>(LoadLibraryExA(exe.c_str(), nullptr, DONT_RESOLVE_DLL_REFERENCES));
    if (!base) fail("Couldn't map " + exe + " (error " + std::to_string(GetLastError()) + ").");
    IMAGE_NT_HEADERS* nt = ntOf(base);
    if (nt->FileHeader.Machine != IMAGE_FILE_MACHINE_AMD64) fail(exe + " isn't the x64 game.");
    logf("mapped at 0x%llX (size 0x%lX)", static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(base)),
         nt->OptionalHeader.SizeOfImage);

    uint64_t entry = nt->OptionalHeader.AddressOfEntryPoint;
    SteamStub stub;
    if (readSteamStub(base, stub)) {
        logf("SteamStub: app %u, flags 0x%X, real entry +0x%llX", stub.appId, stub.flags, static_cast<unsigned long long>(stub.originalEntry));
        if (!(stub.flags & 4)) fail("This iw4sp.exe has encrypted code (SteamStub), which the launcher doesn't decrypt.");
        entry = stub.originalEntry;
        if (stub.appId && env("SteamAppId").empty()) {
            SetEnvironmentVariableA("SteamAppId", std::to_string(stub.appId).c_str());
            SetEnvironmentVariableA("SteamGameId", std::to_string(stub.appId).c_str());
        }
    }
    if (entry >= nt->OptionalHeader.SizeOfImage) fail("Bad entry point in " + exe + ".");

    resolveImports(base, gameDir);
    // The game is the main module from here on.
    *reinterpret_cast<void**>(__readgsqword(0x60) + 0x10) = base;  // PEB ImageBaseAddress
    DWORD64 imageBase = 0;
    if (!RtlLookupFunctionEntry(reinterpret_cast<DWORD64>(base + entry), &imageBase, nullptr)) {
        const IMAGE_DATA_DIRECTORY& ex = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXCEPTION];
        RtlAddFunctionTable(reinterpret_cast<PRUNTIME_FUNCTION>(base + ex.VirtualAddress),
                            ex.Size / sizeof(RUNTIME_FUNCTION), reinterpret_cast<DWORD64>(base));
        logf("registered the game's exception table");
    }
    setupTls(base);
    g_game = base;
    logf("%s", console::install(base).c_str());
    if (patchPresentCall(base)) {
        volumetric::useGamePresent();
        logf("present: the game's Present call goes through the launcher");
    } else {
        logf("present: game code not recognised; hooking Present in d3d9 instead");
    }
    mapload_start();
    if (!env("IW4R_LAUNCHER_DRYRUN").empty()) {  // offline check: everything but running the game
        HANDLE th = CreateThread(nullptr, 0, [](LPVOID) -> DWORD {
            // The game's TLS callback sets its dynamic-init guard byte (+0x20 on this build), so
            // allow a byte or two to differ from the template.
            const uint8_t* b = tlsBlock();
            int diff = 0;
            for (size_t i = 0; b && i < g_tlsTemplateSize; i++) diff += b[i] != g_tlsTemplate[i];
            return b && diff <= 2 ? 1 : 0;
        }, nullptr, 0, nullptr);
        WaitForSingleObject(th, INFINITE);
        DWORD ok = 0;
        GetExitCodeThread(th, &ok);
        char path[MAX_PATH] = "";
        gameGetModuleFileNameA(nullptr, path, MAX_PATH);
        logf("dry run: new-thread TLS %s, main module %s, GetModuleHandle(nullptr) %s", ok ? "ok" : "WRONG", path,
             GetModuleHandleA(nullptr) == reinterpret_cast<HMODULE>(base) ? "= game" : "WRONG");
        ExitProcess(ok ? 0 : 2);
    }
    if (std::string shot = env("IW4R_CONSOLE_TEST"); !shot.empty()) consoleTest(shot);
    runGameTlsCallbacks(DLL_PROCESS_ATTACH);
    logf("starting the game");
    reinterpret_cast<void (*)()>(base + entry)();  // mainCRTStartup: never returns (exits the process)
    return 0;
}
