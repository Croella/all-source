// In-game console (see console.h). Threads: the WndProc (game main thread) only queues input events
// and runs commands; all ImGui work happens at Present (the render thread).
#include "dll/console.h"

#include <d3d9.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <deque>
#include <mutex>
#include <string>
#include <vector>

#include "dll/volumetric.h"
#include "imgui.h"
#include "imgui_impl_dx9.h"

namespace console {
namespace {

// ---- game build (iw4sp.exe, Steam 2.0.14 SP; RVAs from the live dump) ----------------------------
// Each address is only used when the code that references it matches byte for byte.
constexpr uint32_t kCbufAddText = 0x1EE890;  // void Cbuf_AddText(int localClientNum, const char* text)
constexpr uint8_t kCbufSig[] = {0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x8B, 0xF9, 0x48, 0x8B, 0xDA, 0xB9};
constexpr uint32_t kDvarCountRef = 0x26CCE0;  // mov edx, [dvarCount]   (in Dvar_RegisterNew)
constexpr uint8_t kDvarCountSig[] = {0x8B, 0x15, 0x9A, 0xD1, 0x84, 0x01};
constexpr uint32_t kSortedRef = 0x26CD50;     // mov [r15+rcx*8+sortedDvars], rbx
constexpr uint8_t kSortedSig[] = {0x49, 0x89, 0x9C, 0xCF, 0x90, 0x9E, 0xAB, 0x01};
constexpr uint32_t kCmdHeadRef = 0x1EF500;    // mov r9, [cmd_functions]  (in Cmd_RemoveCommand)
constexpr uint8_t kCmdHeadSig[] = {0x4C, 0x8B, 0x0D, 0x01, 0x5E, 0x12, 0x01};
constexpr uint32_t kDvarCount = 0x1AB9E80;    // int
constexpr uint32_t kSortedDvars = 0x1AB9E90;  // dvar_t* [4096], alphabetical
constexpr uint32_t kCmdHead = 0x1315308;      // cmd_function_s* (next +0, name +8)
// dvar_t (0x60): name +0, flags +8, type +0xC, current +0x10, latched +0x20, reset +0x30,
// domain +0x40 (enum: count +0x40, strings +0x48).

using CbufAddText_t = void (*)(int, const char*);
CbufAddText_t g_cbuf = nullptr;
uint8_t* g_base = nullptr;
bool g_lists = false;  // dvar and command lists readable

// ---- output ----------------------------------------------------------------------------------
std::mutex g_outMx;
std::deque<std::string> g_out;
bool g_outChanged = false;

// ---- input from the WndProc --------------------------------------------------------------------
enum class Ev { Key, Char, MouseMove, MouseButton, Wheel };
struct Event {
    Ev type;
    int a = 0, b = 0;
    bool ctrl = false, shift = false, alt = false;
};
std::mutex g_evMx;
std::vector<Event> g_events;
std::vector<std::string> g_pendingCmds;  // to Cbuf_AddText on the main thread

std::atomic<int> g_mode{0};  // 0 closed, 1 input line, 2 full console
std::atomic<bool> g_justOpened{false};
HWND g_hwnd = nullptr;
WNDPROC g_gameProc = nullptr;
bool g_skipChar = false;  // the WM_CHAR that follows the toggle key
constexpr UINT kExecMsg = WM_APP + 0x3A1;

// Cursor as the game last set it (its recentre point); reported back while the console is open.
std::atomic<bool> g_haveSetPos{false};
std::atomic<int> g_setX{0}, g_setY{0};

ImGuiKey vkToKey(WPARAM vk) {
    switch (vk) {
        case VK_TAB: return ImGuiKey_Tab;
        case VK_LEFT: return ImGuiKey_LeftArrow;
        case VK_RIGHT: return ImGuiKey_RightArrow;
        case VK_UP: return ImGuiKey_UpArrow;
        case VK_DOWN: return ImGuiKey_DownArrow;
        case VK_PRIOR: return ImGuiKey_PageUp;
        case VK_NEXT: return ImGuiKey_PageDown;
        case VK_HOME: return ImGuiKey_Home;
        case VK_END: return ImGuiKey_End;
        case VK_INSERT: return ImGuiKey_Insert;
        case VK_DELETE: return ImGuiKey_Delete;
        case VK_BACK: return ImGuiKey_Backspace;
        case VK_RETURN: return ImGuiKey_Enter;
        case VK_ESCAPE: return ImGuiKey_Escape;
        case VK_SPACE: return ImGuiKey_Space;
        default: break;
    }
    if (vk >= 'A' && vk <= 'Z') return static_cast<ImGuiKey>(ImGuiKey_A + (vk - 'A'));
    if (vk >= '0' && vk <= '9') return static_cast<ImGuiKey>(ImGuiKey_0 + (vk - '0'));
    return ImGuiKey_None;
}

void push(Event e) {
    e.ctrl = GetKeyState(VK_CONTROL) < 0;
    e.shift = GetKeyState(VK_SHIFT) < 0;
    e.alt = GetKeyState(VK_MENU) < 0;
    std::lock_guard<std::mutex> l(g_evMx);
    if (g_events.size() < 4096) g_events.push_back(e);
}

std::atomic<bool> g_testShift{false};
std::mutex g_snapMx;
std::string g_snapPath;

bool isToggleKey(WPARAM vk, LPARAM lp) { return ((lp >> 16) & 0xFF) == 0x29 || vk == VK_OEM_3; }  // the key left of 1

LRESULT CALLBACK wndProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == kExecMsg) {
        std::vector<std::string> cmds;
        {
            std::lock_guard<std::mutex> l(g_evMx);
            cmds.swap(g_pendingCmds);
        }
        for (const std::string& c : cmds)
            if (g_cbuf) g_cbuf(0, c.c_str());
        return 0;
    }
    const int mode = g_mode.load();
    switch (msg) {
        case WM_KEYDOWN:
        case WM_SYSKEYDOWN:
            if (isToggleKey(wp, lp)) {
                if (!(lp & (1 << 30))) {  // not auto-repeat
                    const bool shift = GetKeyState(VK_SHIFT) < 0 || g_testShift.load();
                    const int want = shift ? 2 : 1;
                    g_mode = mode == 0 ? want : (shift && mode == 1 ? 2 : 0);
                    if (g_mode.load()) g_justOpened = true;
                }
                g_skipChar = true;
                return 0;
            }
            if (!mode) break;
            if (wp == VK_ESCAPE) {
                g_mode = 0;
                return 0;
            }
            push({Ev::Key, static_cast<int>(vkToKey(wp)), 1});
            return 0;
        case WM_KEYUP:
        case WM_SYSKEYUP:
            if (isToggleKey(wp, lp)) return 0;
            if (!mode) break;
            push({Ev::Key, static_cast<int>(vkToKey(wp)), 0});
            break;  // the game still sees releases, so nothing it held stays down
        case WM_CHAR:
            if (g_skipChar) {
                g_skipChar = false;
                if (wp == '`' || wp == '~' || mode == 0) return 0;
            }
            if (!mode) break;
            if (wp >= 32 && wp != 127) push({Ev::Char, static_cast<int>(wp)});
            return 0;
        case WM_MOUSEMOVE:
            if (!mode) break;
            push({Ev::MouseMove, static_cast<short>(LOWORD(lp)), static_cast<short>(HIWORD(lp))});
            return 0;
        case WM_LBUTTONDOWN: case WM_LBUTTONUP: case WM_RBUTTONDOWN: case WM_RBUTTONUP:
        case WM_MBUTTONDOWN: case WM_MBUTTONUP: case WM_LBUTTONDBLCLK: case WM_RBUTTONDBLCLK:
            if (!mode) break;
            {
                const int btn = (msg == WM_LBUTTONDOWN || msg == WM_LBUTTONUP || msg == WM_LBUTTONDBLCLK) ? 0
                                : (msg == WM_RBUTTONDOWN || msg == WM_RBUTTONUP || msg == WM_RBUTTONDBLCLK) ? 1 : 2;
                const bool down = msg != WM_LBUTTONUP && msg != WM_RBUTTONUP && msg != WM_MBUTTONUP;
                push({Ev::MouseButton, btn, down ? 1 : 0});
            }
            return 0;
        case WM_MOUSEWHEEL:
            if (!mode) break;
            push({Ev::Wheel, GET_WHEEL_DELTA_WPARAM(wp)});
            return 0;
        default: break;
    }
    return CallWindowProcA(g_gameProc, h, msg, wp, lp);
}

void hookWindow(IDirect3DDevice9* d) {
    D3DDEVICE_CREATION_PARAMETERS cp{};
    if (FAILED(d->GetCreationParameters(&cp)) || !cp.hFocusWindow || cp.hFocusWindow == g_hwnd) return;
    if (!IsWindow(cp.hFocusWindow)) return;
    auto prev = reinterpret_cast<WNDPROC>(GetWindowLongPtrA(cp.hFocusWindow, GWLP_WNDPROC));
    if (prev == wndProc) {
        g_hwnd = cp.hFocusWindow;
        return;
    }
    g_gameProc = prev;
    SetWindowLongPtrA(cp.hFocusWindow, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(wndProc));
    g_hwnd = cp.hFocusWindow;
    print("console: ready (~ input line, Shift+~ full console, Esc closes)");
}

// ---- game data ---------------------------------------------------------------------------------
struct Dvar {
    const uint8_t* p;
    const char* name() const { return *reinterpret_cast<const char* const*>(p); }
    int type() const { return p[0xC]; }
};

int dvarCount() {
    if (!g_lists) return 0;
    const int n = *reinterpret_cast<const int*>(g_base + kDvarCount);
    return n < 0 ? 0 : std::min(n, 4096);
}
Dvar dvarAt(int i) { return {reinterpret_cast<const uint8_t* const*>(g_base + kSortedDvars)[i]}; }

std::string fmtFloat(float f) {
    char b[32];
    std::snprintf(b, sizeof b, "%g", f);
    return b;
}

// The value at +off (0x10 current, 0x30 reset), as the game would print it.
std::string dvarValue(const Dvar& d, int off) {
    const uint8_t* v = d.p + off;
    auto f = [&](int i) { return fmtFloat(reinterpret_cast<const float*>(v)[i]); };
    switch (d.type()) {
        case 0: return v[0] ? "1" : "0";
        case 1: return f(0);
        case 2: return f(0) + " " + f(1);
        case 3: case 9: return f(0) + " " + f(1) + " " + f(2);
        case 4: return f(0) + " " + f(1) + " " + f(2) + " " + f(3);
        case 5: return std::to_string(*reinterpret_cast<const int*>(v));
        case 6: {
            const int idx = *reinterpret_cast<const int*>(v), count = *reinterpret_cast<const int*>(d.p + 0x40);
            auto strs = *reinterpret_cast<const char* const* const*>(d.p + 0x48);
            if (strs && idx >= 0 && idx < count && strs[idx]) return strs[idx];
            return std::to_string(idx);
        }
        case 7: {
            const char* s = *reinterpret_cast<const char* const*>(v);
            return s ? s : "";
        }
        case 8: {
            char b[64];
            std::snprintf(b, sizeof b, "%g %g %g %g", v[0] / 255.0, v[1] / 255.0, v[2] / 255.0, v[3] / 255.0);
            return b;
        }
        default: return "?";
    }
}

std::string dvarDomain(const Dvar& d) {
    const uint8_t* m = d.p + 0x40;
    switch (d.type()) {
        case 1: case 2: case 3: case 4: case 9: {
            const float lo = reinterpret_cast<const float*>(m)[0], hi = reinterpret_cast<const float*>(m)[1];
            if (lo < -1e30f && hi > 1e30f) return "any number";
            return "number from " + fmtFloat(lo) + " to " + fmtFloat(hi);
        }
        case 5: {
            const int lo = reinterpret_cast<const int*>(m)[0], hi = reinterpret_cast<const int*>(m)[1];
            return "integer from " + std::to_string(lo) + " to " + std::to_string(hi);
        }
        case 6: {
            const int count = *reinterpret_cast<const int*>(m);
            auto strs = *reinterpret_cast<const char* const* const*>(d.p + 0x48);
            std::string s = "one of:";
            for (int i = 0; strs && i < count && i < 32; i++) s += std::string(" ") + (strs[i] ? strs[i] : "?");
            return s;
        }
        case 0: return "0 or 1";
        case 7: return "text";
        case 8: return "colour (r g b a, 0 to 1)";
        default: return {};
    }
}

bool iequalsPrefix(const char* s, const std::string& pre) {
    for (size_t i = 0; i < pre.size(); i++)
        if (!s[i] || std::tolower(static_cast<unsigned char>(s[i])) != std::tolower(static_cast<unsigned char>(pre[i]))) return false;
    return true;
}
bool icontains(const char* s, const std::string& sub) {
    const size_t n = std::strlen(s);
    for (size_t i = 0; i + sub.size() <= n; i++)
        if (iequalsPrefix(s + i, sub)) return true;
    return false;
}

const Dvar* findDvar(const std::string& name, Dvar& out) {
    for (int i = 0, n = dvarCount(); i < n; i++) {
        Dvar d = dvarAt(i);
        if (d.p && d.name() && _stricmp(d.name(), name.c_str()) == 0) {
            out = d;
            return &out;
        }
    }
    return nullptr;
}

struct Suggestion {
    std::string name, value;
    bool isDvar = false;
    bool prefix = false;
};

void suggestions(const std::string& word, std::vector<Suggestion>& out) {
    out.clear();
    if (word.empty() || !g_lists) return;
    for (int i = 0, n = dvarCount(); i < n; i++) {
        Dvar d = dvarAt(i);
        if (!d.p || !d.name()) continue;
        const bool pre = iequalsPrefix(d.name(), word);
        if (pre || icontains(d.name(), word)) out.push_back({d.name(), dvarValue(d, 0x10), true, pre});
    }
    int guard = 0;
    for (auto* c = *reinterpret_cast<const uint8_t* const*>(g_base + kCmdHead); c && guard < 8192;
         c = *reinterpret_cast<const uint8_t* const*>(c), guard++) {
        const char* nm = *reinterpret_cast<const char* const*>(c + 8);
        if (!nm) continue;
        const bool pre = iequalsPrefix(nm, word);
        if (pre || icontains(nm, word)) out.push_back({nm, {}, false, pre});
    }
    std::stable_sort(out.begin(), out.end(), [](const Suggestion& a, const Suggestion& b) {
        if (a.prefix != b.prefix) return a.prefix;
        return _stricmp(a.name.c_str(), b.name.c_str()) < 0;
    });
}

// ---- console state (render thread) -------------------------------------------------------------
char g_input[512] = "";
std::vector<std::string> g_history;
int g_histPos = -1;
int g_sel = -1;  // highlighted suggestion
std::vector<Suggestion> g_sugg;

std::string firstWord(const char* s) {
    while (*s == ' ') s++;
    const char* e = s;
    while (*e && *e != ' ') e++;
    return std::string(s, e);
}

void execute(const std::string& line) {
    std::string text = line;
    while (!text.empty() && text.back() == ' ') text.pop_back();
    size_t start = text.find_first_not_of(' ');
    if (start == std::string::npos) return;
    text = text.substr(start);
    if (g_history.empty() || g_history.back() != text) g_history.push_back(text);
    if (g_history.size() > 100) g_history.erase(g_history.begin());
    print("] " + text);
    if (text == "clear" || text == "cls") {
        std::lock_guard<std::mutex> l(g_outMx);
        g_out.clear();
        return;
    }
    const std::string word = firstWord(text.c_str());
    Dvar d{};
    if (word == text && findDvar(word, d)) {  // just a dvar name: show it
        print(std::string("  ") + d.name() + " is \"" + dvarValue(d, 0x10) + "\"   default \"" + dvarValue(d, 0x30) + "\"");
        if (std::string dom = dvarDomain(d); !dom.empty()) print("  " + dom);
        return;
    }
    if (!g_cbuf) {
        print("  can't run commands on this game build");
        return;
    }
    {
        std::lock_guard<std::mutex> l(g_evMx);
        g_pendingCmds.push_back(text + "\n");
    }
    if (g_hwnd) PostMessageA(g_hwnd, kExecMsg, 0, 0);
}

int inputCallback(ImGuiInputTextCallbackData* data) {
    auto replace = [&](const std::string& s) {
        data->DeleteChars(0, data->BufTextLen);
        data->InsertChars(0, s.c_str());
    };
    if (data->EventFlag == ImGuiInputTextFlags_CallbackCompletion) {
        if (!g_sugg.empty()) {
            const Suggestion& s = g_sugg[g_sel >= 0 && g_sel < static_cast<int>(g_sugg.size()) ? g_sel : 0];
            replace(s.name + " ");
            g_sel = -1;
        }
    } else if (data->EventFlag == ImGuiInputTextFlags_CallbackHistory) {
        const bool up = data->EventKey == ImGuiKey_UpArrow;
        const bool typingName = data->BufTextLen > 0 && !std::strchr(data->Buf, ' ');
        if (typingName && !g_sugg.empty()) {  // move through the suggestions
            const int n = static_cast<int>(std::min<size_t>(g_sugg.size(), 64));
            g_sel = up ? (g_sel <= 0 ? n - 1 : g_sel - 1) : (g_sel + 1) % n;
        } else if (!g_history.empty()) {
            const int n = static_cast<int>(g_history.size());
            if (up) g_histPos = g_histPos < 0 ? n - 1 : std::max(0, g_histPos - 1);
            else g_histPos = g_histPos < 0 ? -1 : (g_histPos + 1 >= n ? -1 : g_histPos + 1);
            replace(g_histPos < 0 ? std::string() : g_history[g_histPos]);
        }
    } else if (data->EventFlag == ImGuiInputTextFlags_CallbackEdit) {
        g_sel = -1;
        g_histPos = -1;
    }
    return 0;
}

// ---- drawing -----------------------------------------------------------------------------------
IDirect3DDevice9* g_dev = nullptr;
bool g_imguiReady = false;
LARGE_INTEGER g_lastTick{}, g_freq{};

const ImVec4 kAccent(0.96f, 0.62f, 0.18f, 1.0f);
const ImVec4 kBg(0.05f, 0.05f, 0.06f, 0.93f);
const ImVec4 kDim(0.62f, 0.62f, 0.66f, 1.0f);

void setupImGui(IDirect3DDevice9* d, float height) {
    if (g_imguiReady && g_dev == d) return;
    if (g_imguiReady) ImGui_ImplDX9_Shutdown();
    else {
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        io.IniFilename = nullptr;
        io.LogFilename = nullptr;
        io.BackendPlatformName = "iw4-redux";
        const float px = std::max(15.0f, std::round(height / 1080.0f * 18.0f));
        char win[MAX_PATH] = "C:\\Windows";
        GetWindowsDirectoryA(win, MAX_PATH);
        const std::string font = std::string(win) + "\\Fonts\\consola.ttf";
        if (GetFileAttributesA(font.c_str()) == INVALID_FILE_ATTRIBUTES || !io.Fonts->AddFontFromFileTTF(font.c_str(), px))
            io.Fonts->AddFontDefault();
        ImGui::GetStyle().FontSizeBase = px;
        ImGuiStyle& st = ImGui::GetStyle();
        st.WindowRounding = 0;
        st.WindowBorderSize = 1;
        st.FrameRounding = 0;
        st.ScrollbarRounding = 0;
        st.WindowPadding = ImVec2(8, 6);
        st.Colors[ImGuiCol_WindowBg] = kBg;
        st.Colors[ImGuiCol_Border] = kAccent;
        st.Colors[ImGuiCol_FrameBg] = ImVec4(0, 0, 0, 0);
        st.Colors[ImGuiCol_TextSelectedBg] = ImVec4(kAccent.x, kAccent.y, kAccent.z, 0.35f);
        st.Colors[ImGuiCol_InputTextCursor] = kAccent;
        QueryPerformanceFrequency(&g_freq);
        QueryPerformanceCounter(&g_lastTick);
    }
    ImGui_ImplDX9_Init(d);
    g_dev = d;
    g_imguiReady = true;
}

bool g_inputActive = false;  // the input box had keyboard focus last frame
int g_heldFrames = 0;

void feedInput() {
    std::vector<Event> evs;
    {
        std::lock_guard<std::mutex> l(g_evMx);
        evs.swap(g_events);
    }
    // Keys typed while the input box is (re)gaining focus (just opened, just after Enter) would be
    // lost: keep them for the next frame, briefly.
    if (!g_inputActive && g_heldFrames < 10) {
        std::vector<Event> keep, now;
        for (const Event& e : evs) (e.type == Ev::Key || e.type == Ev::Char ? keep : now).push_back(e);
        if (!keep.empty()) {
            g_heldFrames++;
            std::lock_guard<std::mutex> l(g_evMx);
            g_events.insert(g_events.begin(), keep.begin(), keep.end());
        }
        evs.swap(now);
    } else {
        g_heldFrames = 0;
    }
    ImGuiIO& io = ImGui::GetIO();
    for (const Event& e : evs) {
        io.AddKeyEvent(ImGuiMod_Ctrl, e.ctrl);
        io.AddKeyEvent(ImGuiMod_Shift, e.shift);
        io.AddKeyEvent(ImGuiMod_Alt, e.alt);
        switch (e.type) {
            case Ev::Key:
                if (e.a != ImGuiKey_None) io.AddKeyEvent(static_cast<ImGuiKey>(e.a), e.b != 0);
                break;
            case Ev::Char: io.AddInputCharacter(static_cast<unsigned>(e.a)); break;
            case Ev::MouseMove: io.AddMousePosEvent(static_cast<float>(e.a), static_cast<float>(e.b)); break;
            case Ev::MouseButton: io.AddMouseButtonEvent(e.a, e.b != 0); break;
            case Ev::Wheel: io.AddMouseWheelEvent(0, e.a / static_cast<float>(WHEEL_DELTA)); break;
        }
    }
}

void drawConsole(float w, float h, int mode) {
    const float margin = std::round(h * 0.012f);
    const float lineH = ImGui::GetFrameHeight();
    const float barH = lineH + ImGui::GetStyle().WindowPadding.y * 2;
    const ImGuiWindowFlags fixed = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
                                   ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav;
    float y = margin;

    if (mode == 2) {  // output
        const float outH = std::round(h * 0.45f);
        ImGui::SetNextWindowPos(ImVec2(margin, y));
        ImGui::SetNextWindowSize(ImVec2(w - 2 * margin, outH));
        ImGui::Begin("##iw4redux_out", nullptr, fixed);
        ImGui::TextColored(kAccent, "IW4-Redux");
        ImGui::SameLine();
        ImGui::TextColored(kDim, "%s", g_lists ? "" : "(game build not recognised: no dvar list)");
        ImGui::Separator();
        ImGui::BeginChild("##lines", ImVec2(0, 0), ImGuiChildFlags_None, ImGuiWindowFlags_None);
        bool changed;
        {
            std::lock_guard<std::mutex> l(g_outMx);
            for (const std::string& s : g_out) {
                if (!s.empty() && s[0] == ']') ImGui::TextColored(kAccent, "%s", s.c_str());
                else ImGui::TextUnformatted(s.c_str());
            }
            changed = g_outChanged;
            g_outChanged = false;
        }
        if (changed && ImGui::GetScrollY() >= ImGui::GetScrollMaxY() - lineH * 3) ImGui::SetScrollHereY(1.0f);
        ImGui::EndChild();
        ImGui::End();
        y += outH + margin * 0.5f;
    }

    // Input line.
    ImGui::SetNextWindowPos(ImVec2(margin, y));
    ImGui::SetNextWindowSize(ImVec2(w - 2 * margin, barH));
    ImGui::Begin("##iw4redux_in", nullptr, fixed);
    ImGui::TextColored(kAccent, "IW4-Redux >");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(-1);
    if (g_justOpened.exchange(false) || !ImGui::IsAnyItemActive()) ImGui::SetKeyboardFocusHere();
    const ImGuiInputTextFlags flags = ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_CallbackCompletion |
                                      ImGuiInputTextFlags_CallbackHistory | ImGuiInputTextFlags_CallbackEdit;
    if (ImGui::InputText("##input", g_input, sizeof g_input, flags, inputCallback)) {
        execute(g_input);
        g_input[0] = 0;
        g_sel = -1;
        g_histPos = -1;
        ImGui::SetKeyboardFocusHere(-1);  // keep typing
    }
    g_inputActive = ImGui::IsItemActive();
    ImGui::End();
    y += barH;

    // Suggestions for the word being typed (or the one dvar once arguments follow it).
    const std::string word = firstWord(g_input);
    const std::string in(g_input);
    const size_t wordStart = in.find_first_not_of(' ');
    const bool hasArgs = wordStart != std::string::npos && in.find(' ', wordStart) != std::string::npos;
    suggestions(word, g_sugg);
    if (hasArgs) {
        Dvar d{};
        g_sugg.clear();
        if (findDvar(word, d)) {
            ImGui::SetNextWindowPos(ImVec2(margin, y));
            ImGui::SetNextWindowSize(ImVec2(w - 2 * margin, 0));
            ImGui::Begin("##iw4redux_one", nullptr, fixed | ImGuiWindowFlags_AlwaysAutoResize);
            ImGui::Text("%s", d.name());
            ImGui::SameLine(0, 24);
            ImGui::TextColored(kAccent, "%s", dvarValue(d, 0x10).c_str());
            ImGui::TextColored(kDim, "default  %s", dvarValue(d, 0x30).c_str());
            if (std::string dom = dvarDomain(d); !dom.empty()) ImGui::TextColored(kDim, "%s", dom.c_str());
            ImGui::End();
        }
        return;
    }
    if (g_sugg.empty()) return;
    const int shown = static_cast<int>(std::min<size_t>(g_sugg.size(), 24));
    if (g_sel >= shown) g_sel = shown - 1;
    ImGui::SetNextWindowPos(ImVec2(margin, y));
    ImGui::SetNextWindowSize(ImVec2(w - 2 * margin, 0));
    ImGui::Begin("##iw4redux_sugg", nullptr, fixed | ImGuiWindowFlags_AlwaysAutoResize);
    if (ImGui::BeginTable("##s", 2, ImGuiTableFlags_SizingStretchProp)) {
        ImGui::TableSetupColumn("n", ImGuiTableColumnFlags_WidthStretch, 0.45f);
        ImGui::TableSetupColumn("v", ImGuiTableColumnFlags_WidthStretch, 0.55f);
        for (int i = 0; i < shown; i++) {
            const Suggestion& s = g_sugg[i];
            ImGui::TableNextRow();
            if (i == g_sel) ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0, ImGui::GetColorU32(ImVec4(kAccent.x, kAccent.y, kAccent.z, 0.25f)));
            ImGui::TableSetColumnIndex(0);
            ImGui::PushID(i);
            if (ImGui::Selectable(s.name.c_str(), false, ImGuiSelectableFlags_SpanAllColumns)) {
                std::snprintf(g_input, sizeof g_input, "%s ", s.name.c_str());
                g_sel = -1;
            }
            ImGui::PopID();
            ImGui::TableSetColumnIndex(1);
            if (s.isDvar) ImGui::TextColored(kAccent, "%s", s.value.c_str());
            else ImGui::TextColored(kDim, "command");
        }
        ImGui::EndTable();
    }
    if (g_sugg.size() > static_cast<size_t>(shown))
        ImGui::TextColored(kDim, "... %zu more", g_sugg.size() - static_cast<size_t>(shown));
    ImGui::End();
}

void saveSnapshot(IDirect3DDevice9* d, IDirect3DSurface9* bb, const D3DSURFACE_DESC& bd) {
    std::string path;
    {
        std::lock_guard<std::mutex> l(g_snapMx);
        path.swap(g_snapPath);
    }
    if (path.empty()) return;
    IDirect3DSurface9* sys = nullptr;
    if (FAILED(d->CreateOffscreenPlainSurface(bd.Width, bd.Height, bd.Format, D3DPOOL_SYSTEMMEM, &sys, nullptr)) || !sys) return;
    D3DLOCKED_RECT lr{};
    if (SUCCEEDED(d->GetRenderTargetData(bb, sys)) && SUCCEEDED(sys->LockRect(&lr, nullptr, D3DLOCK_READONLY))) {
        if (FILE* f = std::fopen(path.c_str(), "wb")) {
            BITMAPFILEHEADER fh{};
            BITMAPINFOHEADER ih{};
            fh.bfType = 0x4D42;
            fh.bfOffBits = sizeof fh + sizeof ih;
            fh.bfSize = fh.bfOffBits + bd.Width * bd.Height * 4;
            ih.biSize = sizeof ih;
            ih.biWidth = static_cast<LONG>(bd.Width);
            ih.biHeight = -static_cast<LONG>(bd.Height);
            ih.biPlanes = 1;
            ih.biBitCount = 32;
            std::fwrite(&fh, sizeof fh, 1, f);
            std::fwrite(&ih, sizeof ih, 1, f);
            for (UINT y = 0; y < bd.Height; y++) std::fwrite(static_cast<const uint8_t*>(lr.pBits) + y * lr.Pitch, 4, bd.Width, f);
            std::fclose(f);
        }
        sys->UnlockRect();
    }
    sys->Release();
}

void onPresent(IDirect3DDevice9* d) {
    hookWindow(d);
    const int mode = g_mode.load();
    if (!mode) {
        std::lock_guard<std::mutex> l(g_evMx);
        g_events.clear();
        return;
    }
    IDirect3DSurface9* bb = nullptr;
    if (FAILED(d->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &bb)) || !bb) return;
    D3DSURFACE_DESC bd{};
    bb->GetDesc(&bd);
    setupImGui(d, static_cast<float>(bd.Height));
    ImGuiIO& io = ImGui::GetIO();
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    io.DeltaTime = std::clamp(static_cast<float>(now.QuadPart - g_lastTick.QuadPart) / static_cast<float>(g_freq.QuadPart), 1e-4f, 0.25f);
    g_lastTick = now;
    io.DisplaySize = ImVec2(static_cast<float>(bd.Width), static_cast<float>(bd.Height));
    io.MouseDrawCursor = true;
    feedInput();

    ImGui_ImplDX9_NewFrame();
    ImGui::NewFrame();
    drawConsole(io.DisplaySize.x, io.DisplaySize.y, mode);
    ImGui::EndFrame();
    ImGui::Render();

    IDirect3DSurface9* oldRT = nullptr;
    d->GetRenderTarget(0, &oldRT);
    d->SetRenderTarget(0, bb);
    DWORD srgb = 0;
    d->GetRenderState(D3DRS_SRGBWRITEENABLE, &srgb);
    d->SetRenderState(D3DRS_SRGBWRITEENABLE, FALSE);
    if (SUCCEEDED(d->BeginScene())) {
        ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());
        d->EndScene();
    }
    d->SetRenderState(D3DRS_SRGBWRITEENABLE, srgb);
    saveSnapshot(d, bb, bd);
    if (oldRT) {
        d->SetRenderTarget(0, oldRT);
        oldRT->Release();
    }
    bb->Release();
}

void onReset() {
    if (g_imguiReady) ImGui_ImplDX9_InvalidateDeviceObjects();
}

bool matches(const uint8_t* at, const uint8_t* sig, size_t n) { return std::memcmp(at, sig, n) == 0; }

}  // namespace

std::string install(uint8_t* base) {
    g_base = base;
    if (matches(base + kCbufAddText, kCbufSig, sizeof kCbufSig)) g_cbuf = reinterpret_cast<CbufAddText_t>(base + kCbufAddText);
    g_lists = matches(base + kDvarCountRef, kDvarCountSig, sizeof kDvarCountSig) &&
              matches(base + kSortedRef, kSortedSig, sizeof kSortedSig) && matches(base + kCmdHeadRef, kCmdHeadSig, sizeof kCmdHeadSig);
    const std::string status = std::string("console: ") + (g_cbuf && g_lists ? "game build recognised" :
                                                          g_cbuf ? "commands only (dvar list not found on this build)" :
                                                                   "game build not recognised: can't run commands");
    print(status);
    if (g_lists) print("console: " + std::to_string(dvarCount()) + " dvars registered so far");
    volumetric::setOverlay(onPresent, onReset);
    return status;
}

void print(const std::string& line) {
    std::lock_guard<std::mutex> l(g_outMx);
    size_t a = 0;
    while (a <= line.size()) {
        size_t b = line.find('\n', a);
        if (b == std::string::npos) b = line.size();
        if (b > a || b < line.size()) g_out.emplace_back(line.substr(a, b - a));
        a = b + 1;
    }
    while (g_out.size() > 2000) g_out.pop_front();
    g_outChanged = true;
}

void testShift(bool down) {
    g_testShift = down;
    g_cbuf = nullptr;  // the test has no running game to send commands to
}
void testSnapshot(const std::string& bmpPath) {
    std::lock_guard<std::mutex> l(g_snapMx);
    g_snapPath = bmpPath;
}

BOOL WINAPI gameGetCursorPos(LPPOINT p) {
    if (g_mode.load() && g_haveSetPos.load() && p) {
        p->x = g_setX.load();
        p->y = g_setY.load();
        return TRUE;
    }
    return GetCursorPos(p);
}

BOOL WINAPI gameSetCursorPos(int x, int y) {
    g_setX = x;
    g_setY = y;
    g_haveSetPos = true;
    if (g_mode.load()) return TRUE;
    return SetCursorPos(x, y);
}

}  // namespace console
