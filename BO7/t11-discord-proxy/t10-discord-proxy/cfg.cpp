#include "pch.h"
#include "cfg.h"
#include "dvar_names.h"
#include "game.h"
#include "game_console.h"
#include "patch.h"
#include "saturn.h"

#include <cctype>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <iterator>
#include <map>
#include <mutex>
#include <string>
#include <vector>

// BO7 build 29269900: Cmd_AddCommand 0x9f63ef0 (name, fn, cmd_function_s*), cmd_functions 0x12f15970 (next +0,
// name +8, function +0x10: a command is taken over by pointing its function at ours), CmdArgs 0x12f15a90 (nesting +0,
// argc[n] +0x44, argv[n] +0x68), Dvar_FindVar 0xa90f840 (hash), string dvar (type 10 at +0x15) value at +0x28.
// Commands run through the console (game_console::execute_command), as typed there.
//
// Binding commands (h1_cfg's +action injection): the game's bind names 0xdb45ef0 (const char*[392]: +x at an odd index
// below 205 with -x after it, one-shots from 205) are run by 0x2b9fac0 (localClient, index, key): a press runs +x's
// index, a release the -x one after it (the game's 0x2c04800 does the same for its keys; CL_KeyEvent compares the
// index a key resolves to with 1 / 0x29 for attack, 0x53 +talk, 250-253 menu_nav_*). They're sent with one key no
// device has (F15), as h1_cfg did with K_AUX16. Key names 0xb612250 ([key], 1..0xd9, 0x20..0x7e are the characters),
// keyCatchers 0xe23e894 (stride 0x1c0; 0x221 = typing: console 1, chat 0x20).

namespace cfg
{
    namespace
    {
        constexpr uintptr_t rva_cmd_add = 0x9f63ef0;
        constexpr uintptr_t rva_cmd_functions = 0x12f15970;
        constexpr uintptr_t rva_cmd_args = 0x12f15a90;
        constexpr uintptr_t rva_dvar_find = 0xa90f840;
        constexpr uintptr_t rva_binding_names = 0xdb45ef0;
        constexpr uintptr_t rva_run_binding = 0x2b9fac0;
        constexpr uintptr_t rva_key_names = 0xb612250;
        constexpr uintptr_t rva_key_catchers = 0xe23e894;

        constexpr int binding_count = 392;
        constexpr int key_name_count = 0xda;
        constexpr int action_key = 0xa8; // F15
        constexpr int typing_catchers = 0x221;

        constexpr size_t max_queue = 4u * 1024u * 1024u;
        constexpr size_t max_command = 8191u;
        constexpr long max_file = 1024 * 1024;
        constexpr unsigned max_per_frame = 4096;

        struct cmd_function_s
        {
            cmd_function_s* next;
            const char* name;
            void (*function)();
        };

        // exec / vstr / cfg_stop can come from the console's key events, on another thread than the frame hook's: the
        // queue is taken under the lock, never held while a command runs.
        std::recursive_mutex g_mutex;
        std::deque<std::string> g_queue;
        size_t g_queue_bytes = 0;
        uint64_t g_frame = 0, g_resume_frame = 0;
        bool g_executing = false, g_stopped = false, g_was_in_match = false;
        bool g_installed = false;
        DWORD g_main_thread = 0; // the frame hook's (the game's init runs on another)
        bool g_thread_warned = false;
        DWORD g_key_thread = 0;

        // Under the lock too: the binding commands held down by a cfg, and the cfg binds by key (with the keys they
        // took down, whose release they take as well).
        bool g_held[binding_count] = {};
        std::string g_binds[256];
        bool g_bind_down[256] = {};

        // set / seta strings (Quake's, for vstr: BO7 makes no dvars from names it doesn't know), by lowercase name;
        // the seta ones are saved to redux\cfg\vars.cfg and loaded at install. A seta of a game dvar is kept here
        // too (dvar), saved, and set again at install over the game's value. Under the lock.
        struct cfg_var
        {
            std::string value;
            bool archive = false;
            bool dvar = false;
        };
        std::map<std::string, cfg_var> g_vars;
        constexpr size_t max_vars = 4096;

        void (*g_old_exec)() = nullptr;
        void (*g_old_vstr)() = nullptr;
        void (*g_old_bind)() = nullptr;
        void (*g_old_unbind)() = nullptr;
        void (*g_old_unbindall)() = nullptr;
        void (*g_old_set)() = nullptr;
        void (*g_old_seta)() = nullptr;
        alignas(16) uint8_t g_cmd_storage[16][0x40];
        size_t g_cmd_count = 0;

        int cmd_argc()
        {
            const int nesting = *reinterpret_cast<int*>(game::base + rva_cmd_args);
            return nesting >= 0 && nesting < 8 ? *reinterpret_cast<int*>(game::base + rva_cmd_args + 0x44 + nesting * 4)
                                               : 0;
        }

        const char* cmd_argv(int n)
        {
            if (n < 0 || n >= cmd_argc())
                return "";
            const int nesting = *reinterpret_cast<int*>(game::base + rva_cmd_args);
            return (*reinterpret_cast<const char* const* const*>(game::base + rva_cmd_args + 0x68 + nesting * 8))[n];
        }

        void clear_queue()
        {
            g_queue.clear();
            g_queue_bytes = 0;
            g_resume_frame = 0;
        }

        // Inside a cfg run (an exec there runs in its place): the queue's own thread while it runs commands.
        bool nested()
        {
            return g_executing && GetCurrentThreadId() == g_main_thread;
        }

        const char* binding_name(int index)
        {
            return reinterpret_cast<const char* const*>(game::base + rva_binding_names)[index];
        }

        // The index of a binding command, 0 when there's none of that name.
        int find_binding(const char* name)
        {
            for (int i = 1; i < binding_count; i++)
            {
                const char* n = binding_name(i);
                if (n && !_stricmp(n, name))
                    return i;
            }
            return 0;
        }

        // A +x is pressed and released (by the -x after it), a one-shot runs on the press. Under the lock.
        void dispatch(int index, bool down)
        {
            const char* name = binding_name(index);
            const auto run = [](int i) { patch::spoof<void>(game::base + rva_run_binding, 0, i, action_key); };
            if (name[0] != '+')
            {
                if (down)
                    run(index);
                return;
            }
            const char* release = index + 1 < binding_count ? binding_name(index + 1) : nullptr;
            if (!release || release[0] != '-' || _stricmp(release + 1, name + 1))
            {
                logger::write("cfg: %s has no release command, not pressed", name);
                return;
            }
            if (down)
            {
                if (g_held[index])
                    return;
                run(index);
                g_held[index] = true;
            }
            else
            {
                run(index + 1); // even when not held by a cfg, as h1_cfg
                g_held[index] = false;
            }
        }

        bool release_all()
        {
            bool any = false;
            for (int i = 1; i < binding_count; i++)
            {
                if (g_held[i])
                {
                    dispatch(i, false);
                    any = true;
                }
            }
            return any;
        }

        void cancel()
        {
            std::lock_guard<std::recursive_mutex> lock(g_mutex);
            release_all();
            clear_queue();
            g_stopped = true;
            logger::write("cfg: cancelled, queue dropped and held commands released");
        }

        // Transactional parser: quoted semicolons, // comments, /* */ comments, CRLF. Nothing is queued if any of it
        // is malformed or too big.
        bool enqueue(const char* text, bool front)
        {
            std::vector<std::string> commands;
            size_t bytes = 0;
            std::string line;
            bool quote = false, block = false, comment = false, ok = true;

            const auto append = [&]() {
                size_t b = 0, e = line.size();
                while (b < e && isspace(static_cast<unsigned char>(line[b])))
                    b++;
                while (e > b && isspace(static_cast<unsigned char>(line[e - 1])))
                    e--;
                line = line.substr(b, e - b);
                if (line.empty())
                    return true;
                if (line.size() > max_command || bytes + line.size() + 1 > max_queue)
                    return false;
                bytes += line.size() + 1;
                commands.push_back(line);
                line.clear();
                return true;
            };

            for (size_t i = 0;; i++)
            {
                const char c = text[i];
                if (!c)
                {
                    ok = !quote && !block && append();
                    break;
                }
                if (block)
                {
                    if (c == '*' && text[i + 1] == '/')
                    {
                        block = false;
                        i++;
                    }
                    continue;
                }
                if (comment)
                {
                    if (c != '\n' && c != '\r')
                        continue;
                    comment = false;
                }
                if (!quote && c == '/' && text[i + 1] == '/')
                {
                    comment = true;
                    i++;
                    continue;
                }
                if (!quote && c == '/' && text[i + 1] == '*')
                {
                    block = true;
                    i++;
                    if (!line.empty() && line.size() < max_command)
                        line += ' ';
                    continue;
                }
                if (c == '"')
                    quote = !quote;
                if (!quote && (c == ';' || c == '\n' || c == '\r'))
                {
                    if (!append())
                    {
                        ok = false;
                        break;
                    }
                    line.clear();
                    continue;
                }
                if (line.size() == max_command)
                {
                    ok = false;
                    break;
                }
                line += c;
            }

            std::lock_guard<std::recursive_mutex> lock(g_mutex);
            if (g_queue_bytes + bytes > max_queue)
                ok = false;
            if (!ok)
            {
                logger::write("cfg: rejected, malformed quotes / comments or over the size limit");
                return false;
            }
            if (front)
                g_queue.insert(g_queue.begin(), commands.begin(), commands.end());
            else
                g_queue.insert(g_queue.end(), commands.begin(), commands.end());
            g_queue_bytes += bytes;
            return true;
        }

        bool safe_name(const char* s)
        {
            if (!*s || strlen(s) > 180 || strstr(s, "..") || strchr(s, ':') || *s == '/' || *s == '\\')
                return false;
            for (; *s; s++)
            {
                if (static_cast<unsigned char>(*s) < 32 || *s == '"')
                    return false;
            }
            return true;
        }

        // 1 queued, 0 not found, -1 refused.
        int load(const char* name)
        {
            if (!safe_name(name))
            {
                logger::write("cfg: \"%s\" is not a relative cfg path", name);
                return -1;
            }
            const size_t len = strlen(name);
            const std::string file = std::string(name) + (len >= 4 && !_stricmp(name + len - 4, ".cfg") ? "" : ".cfg");
            const char* dirs[] = {"redux\\cfg\\", "redux\\", "players\\", ""};
            std::string path;
            FILE* f = nullptr;
            for (const char* dir : dirs)
            {
                path = std::string(game::dir) + "\\" + dir + file;
                if (!fopen_s(&f, path.c_str(), "rb") && f)
                    break;
                f = nullptr;
            }
            if (!f)
                return 0;

            long size = -1;
            if (!fseek(f, 0, SEEK_END))
                size = ftell(f);
            rewind(f);
            if (size < 0 || size > max_file)
            {
                fclose(f);
                logger::write("cfg: %s is over the 1 MiB limit", path.c_str());
                return -1;
            }
            std::string text(static_cast<size_t>(size), '\0');
            const size_t n = fread(text.data(), 1, text.size(), f);
            fclose(f);
            if (n != text.size() || text.find('\0') != std::string::npos)
            {
                logger::write("cfg: %s is unreadable or not text", path.c_str());
                return -1;
            }
            const char* start = text.c_str();
            if (n >= 3 && !memcmp(start, "\xef\xbb\xbf", 3))
                start += 3;
            // An exec from inside a cfg runs in its place, before the rest.
            if (!enqueue(start, nested()))
                return -1;
            logger::write("cfg: queued %s", path.c_str());
            return 1;
        }

        void exec_handler()
        {
            if (cmd_argc() != 2)
            {
                logger::write("cfg: usage: exec <file>.cfg");
                return;
            }
            if (load(cmd_argv(1)) == 0)
            {
                if (g_old_exec)
                    patch::spoof<void>(reinterpret_cast<const void*>(g_old_exec)); // the game's own (its cfg/*.cfg)
                else
                    logger::write("cfg: %s not found", cmd_argv(1));
            }
        }

        std::string lower(std::string s)
        {
            for (char& c : s)
                c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
            return s;
        }

        std::string vars_path()
        {
            return std::string(game::dir) + "\\redux\\cfg\\vars.cfg";
        }

        // Rewrites vars.cfg with the seta strings (through a temporary file, so a failed write keeps the old one).
        // Under the lock.
        void save_vars()
        {
            const std::string path = vars_path(), tmp = path + ".tmp";
            CreateDirectoryA((std::string(game::dir) + "\\redux\\cfg").c_str(), nullptr);
            FILE* f = nullptr;
            if (fopen_s(&f, tmp.c_str(), "wb") || !f)
            {
                logger::write("cfg: can't write %s", tmp.c_str());
                return;
            }
            fputs("// seta strings, written by the proxy (cfg.cpp) on every seta\r\n", f);
            for (const auto& [name, var] : g_vars)
            {
                if (var.archive)
                    fprintf(f, "seta %s \"%s\"\r\n", name.c_str(), var.value.c_str());
            }
            const bool ok = !ferror(f);
            fclose(f);
            if (!ok || !MoveFileExA(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING))
                logger::write("cfg: can't write %s", path.c_str());
        }

        // vars.cfg's `seta name "value"` lines, read without running them (no commands at install).
        void load_vars()
        {
            FILE* f = nullptr;
            if (fopen_s(&f, vars_path().c_str(), "rb") || !f)
                return;
            char line[max_command + 64];
            int n = 0;
            while (fgets(line, sizeof(line), f))
            {
                const char* p = line;
                while (isspace(static_cast<unsigned char>(*p)))
                    p++;
                if (_strnicmp(p, "seta", 4) || !isspace(static_cast<unsigned char>(p[4])))
                    continue;
                p += 4;
                while (isspace(static_cast<unsigned char>(*p)))
                    p++;
                const char* name = p;
                while (*p && !isspace(static_cast<unsigned char>(*p)))
                    p++;
                const std::string key = lower(std::string(name, p));
                while (*p == ' ' || *p == '\t')
                    p++;
                if (key.empty() || *p != '"' || !strchr(p + 1, '"') || g_vars.size() >= max_vars)
                    continue;
                g_vars[key] = {std::string(p + 1, strchr(p + 1, '"')), true};
                n++;
            }
            fclose(f);
            logger::write("cfg: %d seta strings from %s", n, vars_path().c_str());
        }

        // set / seta <name> <value>: a game dvar is set as the console sets it (or by the game's own set); any other
        // name is a string for vstr. seta saves either to vars.cfg; a set of a saved one changes what's saved.
        void set_var(bool archive)
        {
            const char* command = archive ? "seta" : "set";
            const int argc = cmd_argc();
            if (argc < 2)
            {
                logger::write("cfg: usage: %s <name> <value>", command);
                return;
            }
            const std::string name = cmd_argv(1);
            const void* const dvar_ptr = patch::spoof<const void*>(game::base + rva_dvar_find, dvar_names::hash(name.c_str()));
            const bool dvar = dvar_ptr != nullptr;
            std::string value;
            for (int i = 2; i < argc; i++)
            {
                if (i > 2)
                    value += ' ';
                value += cmd_argv(i);
            }
            if (dvar)
            {
                if (void (*old)() = archive ? g_old_seta : g_old_set)
                    patch::spoof<void>(reinterpret_cast<const void*>(old));
                else if (argc >= 3)
                    game_console::execute_command(name + " \"" + value + "\"");
                else
                    game_console::execute_command(name);
                if (argc < 3)
                    return;
                saturn::user_set(dvar_ptr); // a kept dvar (walljump_enabled) keeps the user's value
                std::lock_guard<std::recursive_mutex> lock(g_mutex);
                const auto it = g_vars.find(lower(name));
                if (!archive && (it == g_vars.end() || !it->second.archive))
                    return;
                if (it == g_vars.end() && g_vars.size() >= max_vars)
                {
                    logger::write("cfg: %s: too many saved", command);
                    return;
                }
                g_vars[lower(name)] = {value, true, true};
                save_vars();
                return;
            }
            const std::string key = lower(name);
            std::lock_guard<std::recursive_mutex> lock(g_mutex);
            if (argc == 2)
            {
                const auto it = g_vars.find(key);
                if (it == g_vars.end())
                    logger::write("cfg: %s is not set", name.c_str());
                else
                    logger::write("cfg: %s is \"%s\"", key.c_str(), it->second.value.c_str());
                return;
            }
            if (key.size() > 64 || key.find_first_of(";\"") != std::string::npos || value.size() > max_command)
            {
                logger::write("cfg: %s: name or value not allowed", command);
                return;
            }
            auto it = g_vars.find(key);
            if (it == g_vars.end())
            {
                if (g_vars.size() >= max_vars)
                {
                    logger::write("cfg: %s: too many strings", command);
                    return;
                }
                it = g_vars.emplace(key, cfg_var{}).first;
            }
            const bool was_archived = it->second.archive;
            it->second.value = value;
            it->second.dvar = false;
            it->second.archive = was_archived || archive; // set keeps a seta string saved, as Quake's archive flag
            if (it->second.archive)
                save_vars();
        }

        void set_handler()
        {
            set_var(false);
        }

        void seta_handler()
        {
            set_var(true);
        }

        // unseta <name>: no longer saved. A dvar keeps its value until the game restarts; a string stays a set one.
        void unseta_handler()
        {
            if (cmd_argc() != 2)
            {
                logger::write("cfg: usage: unseta <name>");
                return;
            }
            std::lock_guard<std::recursive_mutex> lock(g_mutex);
            const auto it = g_vars.find(lower(cmd_argv(1)));
            if (it == g_vars.end() || !it->second.archive)
            {
                logger::write("cfg: %s is not saved", cmd_argv(1));
                return;
            }
            if (it->second.dvar)
                g_vars.erase(it);
            else
                it->second.archive = false;
            save_vars();
            logger::write("cfg: %s no longer saved", cmd_argv(1));
        }

        void vars_handler()
        {
            std::lock_guard<std::recursive_mutex> lock(g_mutex);
            for (const auto& [name, var] : g_vars)
                logger::write("cfg: %s%s \"%s\"", var.dvar ? "(saved dvar) " : var.archive ? "(seta) " : "", name.c_str(),
                              var.value.c_str());
            logger::write("cfg: %zu strings", g_vars.size());
        }

        void vstr_handler()
        {
            if (cmd_argc() != 2)
            {
                logger::write("cfg: usage: vstr <name>");
                return;
            }
            {
                std::lock_guard<std::recursive_mutex> lock(g_mutex);
                const auto it = g_vars.find(lower(cmd_argv(1)));
                if (it != g_vars.end() && !it->second.dvar)
                {
                    enqueue(it->second.value.c_str(), nested());
                    return;
                }
            }
            const auto* dvar =
                patch::spoof<const unsigned char*>(game::base + rva_dvar_find, dvar_names::hash(cmd_argv(1)));
            if (dvar && dvar[0x15] == 10)
            {
                if (const char* s = *reinterpret_cast<const char* const*>(dvar + 0x28))
                    enqueue(s, nested());
            }
            else if (g_old_vstr)
                patch::spoof<void>(reinterpret_cast<const void*>(g_old_vstr));
            else
                logger::write("cfg: vstr: %s is not set (set / seta) or a string dvar", cmd_argv(1));
        }

        void wait_handler()
        {
            logger::write("cfg: wait only works inside a cfg run with exec, or a string run with vstr");
        }

        void status_handler()
        {
            std::lock_guard<std::recursive_mutex> lock(g_mutex);
            logger::write("cfg: %zu commands (%zu bytes) queued, frame %llu, resumes at frame %llu", g_queue.size(),
                          g_queue_bytes, static_cast<unsigned long long>(g_frame),
                          static_cast<unsigned long long>(g_resume_frame));
            for (int i = 1; i < binding_count; i++)
            {
                if (g_held[i])
                    logger::write("cfg: %s held", binding_name(i));
            }
        }

        // A key by name (TAB, MOUSE1, F15, ...) or character, as Key_StringToKeynum; -1 when there's none.
        int key_number(const char* name)
        {
            if (name[0] && !name[1])
            {
                const unsigned char c = static_cast<unsigned char>(name[0]);
                if (c > 0x20 && c < 0x7f)
                    return tolower(c);
            }
            if (!_stricmp(name, "SPACE"))
                return 0x20;
            const auto* names = reinterpret_cast<const char* const*>(game::base + rva_key_names);
            for (int k = 1; k < key_name_count; k++)
            {
                if ((k < 0x20 || k > 0x7e) && names[k] && !_stricmp(names[k], name))
                    return k;
            }
            return -1;
        }

        std::string key_name(int k)
        {
            if (k == 0x20)
                return "SPACE";
            if (k > 0x20 && k < 0x7f)
                return std::string(1, static_cast<char>(k));
            const char* n = k < key_name_count ? reinterpret_cast<const char* const*>(game::base + rva_key_names)[k]
                                               : nullptr;
            return n ? n : "key " + std::to_string(k);
        }

        // bind <key> [command]: a single binding command (+attack, weapnext, ...) stays the game's bind; anything else
        // ("+attack;wait 5;-attack", exec, vstr, ...) is a cfg bind, run through the queue on the press.
        void bind_handler()
        {
            const int argc = cmd_argc();
            if (argc < 2)
            {
                logger::write("cfg: usage: bind <key> [command]");
                return;
            }
            const int key = key_number(cmd_argv(1));
            if (key < 0)
            {
                logger::write("cfg: \"%s\" isn't a key", cmd_argv(1));
                return;
            }
            if (argc == 2)
            {
                {
                    std::lock_guard<std::recursive_mutex> lock(g_mutex);
                    if (!g_binds[key].empty())
                    {
                        logger::write("cfg: %s is \"%s\"", key_name(key).c_str(), g_binds[key].c_str());
                        return;
                    }
                }
                if (g_old_bind)
                    patch::spoof<void>(reinterpret_cast<const void*>(g_old_bind));
                else
                    logger::write("cfg: %s is not bound", key_name(key).c_str());
                return;
            }
            std::string text;
            for (int i = 2; i < argc; i++)
            {
                if (i > 2)
                    text += ' ';
                text += cmd_argv(i);
            }
            if (argc == 3 && g_old_bind && find_binding(text.c_str()))
            {
                {
                    std::lock_guard<std::recursive_mutex> lock(g_mutex);
                    g_binds[key].clear();
                }
                patch::spoof<void>(reinterpret_cast<const void*>(g_old_bind));
                return;
            }
            if (text.size() > max_command)
            {
                logger::write("cfg: bind too long");
                return;
            }
            std::lock_guard<std::recursive_mutex> lock(g_mutex);
            g_binds[key] = text;
            logger::write("cfg: %s bound to \"%s\"", key_name(key).c_str(), text.c_str());
        }

        void unbind_handler()
        {
            if (cmd_argc() != 2)
            {
                logger::write("cfg: usage: unbind <key>");
                return;
            }
            const int key = key_number(cmd_argv(1));
            if (key < 0)
            {
                logger::write("cfg: \"%s\" isn't a key", cmd_argv(1));
                return;
            }
            bool had = false;
            {
                std::lock_guard<std::recursive_mutex> lock(g_mutex);
                had = !g_binds[key].empty();
                g_binds[key].clear();
            }
            if (g_old_unbind)
                patch::spoof<void>(reinterpret_cast<const void*>(g_old_unbind));
            else if (!had)
                logger::write("cfg: %s is not bound", key_name(key).c_str());
        }

        void unbindall_handler()
        {
            {
                std::lock_guard<std::recursive_mutex> lock(g_mutex);
                for (std::string& b : g_binds)
                    b.clear();
            }
            if (g_old_unbindall)
                patch::spoof<void>(reinterpret_cast<const void*>(g_old_unbindall));
        }

        void binds_handler()
        {
            std::lock_guard<std::recursive_mutex> lock(g_mutex);
            int n = 0;
            for (int k = 0; k < 256; k++)
            {
                if (!g_binds[k].empty())
                {
                    logger::write("cfg: %s \"%s\"", key_name(k).c_str(), g_binds[k].c_str());
                    n++;
                }
            }
            logger::write("cfg: %d cfg binds", n);
        }

        cmd_function_s* find_command(const char* name)
        {
            for (auto* c = *reinterpret_cast<cmd_function_s**>(game::base + rva_cmd_functions); c; c = c->next)
            {
                if (c->name && !_stricmp(c->name, name))
                    return c;
            }
            return nullptr;
        }

        // Takes over the game's command of that name (keeping its function in old) or adds one.
        void register_command(const char* name, void (*fn)(), void (**old)())
        {
            if (cmd_function_s* c = find_command(name))
            {
                if (old)
                    *old = c->function;
                c->function = fn;
                logger::write("cfg: %s takes over the game's", name);
                return;
            }
            if (g_cmd_count >= std::size(g_cmd_storage))
                return;
            patch::spoof<void>(game::base + rva_cmd_add, name, fn, g_cmd_storage[g_cmd_count++]);
        }

        // -1: malformed (the cfg stops), 0: not a wait, 1: a wait of out frames.
        int is_wait(const std::string& s, unsigned long& out)
        {
            if (_strnicmp(s.c_str(), "wait", 4) || (s.size() > 4 && !isspace(static_cast<unsigned char>(s[4]))))
                return 0;
            const char* p = s.c_str() + 4;
            while (isspace(static_cast<unsigned char>(*p)))
                p++;
            if (!*p)
            {
                out = 1;
                return 1;
            }
            const char* start = p;
            while (isdigit(static_cast<unsigned char>(*p)))
                p++;
            const char* end = p;
            while (isspace(static_cast<unsigned char>(*p)))
                p++;
            if (start == end || *p)
            {
                logger::write("cfg: wait needs a frame count (0 or more), cfg stopped");
                return -1;
            }
            errno = 0;
            const unsigned long n = strtoul(start, nullptr, 10);
            if (errno || n > 10000000)
            {
                logger::write("cfg: wait frame count too large, cfg stopped");
                return -1;
            }
            out = n;
            return 1;
        }

        void run_queue()
        {
            g_executing = true;
            {
                std::lock_guard<std::recursive_mutex> lock(g_mutex);
                g_stopped = false;
            }
            for (unsigned budget = 0;; budget++)
            {
                std::string command;
                {
                    std::lock_guard<std::recursive_mutex> lock(g_mutex);
                    if (g_queue.empty() || g_stopped)
                        break;
                    if (budget == max_per_frame)
                    {
                        logger::write("cfg: %u commands without a wait in one frame, stopped (recursion?)",
                                      max_per_frame);
                        cancel();
                        break;
                    }
                    command = std::move(g_queue.front());
                    g_queue.pop_front();
                    g_queue_bytes -= command.size() + 1;

                    unsigned long wait = 0;
                    const int w = is_wait(command, wait);
                    if (w < 0)
                    {
                        cancel();
                        break;
                    }
                    if (w)
                    {
                        g_resume_frame = g_frame + wait;
                        if (wait)
                            break;
                        continue;
                    }
                }
                game_console::execute_command(command);
            }
            g_executing = false;
        }
    }

    void install()
    {
        register_command("exec", exec_handler, &g_old_exec);
        register_command("cfg_exec", exec_handler, nullptr);
        register_command("vstr", vstr_handler, &g_old_vstr);
        // The queue handles its own waits; the game's wait (if it has one) stays for its own configs.
        if (!find_command("wait"))
            register_command("wait", wait_handler, nullptr);
        register_command("cfg_stop", cancel, nullptr);
        register_command("cfg_status", status_handler, nullptr);
        register_command("bind", bind_handler, &g_old_bind);
        register_command("unbind", unbind_handler, &g_old_unbind);
        if (find_command("unbindall"))
            register_command("unbindall", unbindall_handler, &g_old_unbindall);
        register_command("cfg_binds", binds_handler, nullptr);
        register_command("set", set_handler, &g_old_set);
        register_command("seta", seta_handler, &g_old_seta);
        register_command("unseta", unseta_handler, nullptr);
        register_command("cfg_vars", vars_handler, nullptr);
        {
            // Saved dvars are set over the game's values here, on the init thread, once the game's (and the proxy's,
            // registered before this) dvars exist.
            std::lock_guard<std::recursive_mutex> lock(g_mutex);
            load_vars();
            int n = 0;
            for (auto& [name, var] : g_vars)
            {
                if (patch::spoof<const void*>(game::base + rva_dvar_find, dvar_names::hash(name.c_str())))
                {
                    var.dvar = true;
                    game_console::execute_command(name + " \"" + var.value + "\"");
                    n++;
                }
            }
            if (n)
                logger::write("cfg: %d saved dvars set from vars.cfg", n);
        }
        logger::write("cfg: exec, cfg_exec, vstr, wait, cfg_stop, cfg_status, bind, unbind, cfg_binds, set, seta, "
                      "unseta, cfg_vars (files from redux\\cfg, redux, players)");
        g_installed = true;
    }

    bool action()
    {
        if (!g_installed || cmd_argc() < 1)
            return false;
        std::string name = cmd_argv(0);
        if (name.size() < 2 || name.size() > 64)
            return false;
        const bool down = name[0] != '-';
        if (!down)
            name[0] = '+';
        int index = find_binding(name.c_str());
        if (!index && cmd_argc() == 2) // +actionslot 1
        {
            name = name + ' ' + cmd_argv(1);
            index = find_binding(name.c_str());
        }
        if (!index)
            return false;
        std::lock_guard<std::recursive_mutex> lock(g_mutex);
        dispatch(index, down);
        return true;
    }

    bool key_event(int local_client_num, int key, bool down)
    {
        if (!g_installed || key < 0 || key > 255)
            return false;
        if (!g_key_thread)
            g_key_thread = GetCurrentThreadId(); // the queue's from its next frame (frame())
        std::string text;
        {
            std::lock_guard<std::recursive_mutex> lock(g_mutex);
            if (!down)
            {
                // Released: a +x bind releases its first command (the -x), as Quake's binds.
                if (!g_bind_down[key])
                    return false;
                g_bind_down[key] = false;
                const std::string& b = g_binds[key];
                if (b.empty() || b[0] != '+')
                    return true;
                text = "-" + b.substr(1, b.find(';') == std::string::npos ? std::string::npos : b.find(';') - 1);
            }
            else
            {
                if (g_bind_down[key]) // repeats
                    return true;
                if (g_binds[key].empty() ||
                    *reinterpret_cast<int*>(game::base + rva_key_catchers + local_client_num * 0x1c0) & typing_catchers)
                    return false;
                g_bind_down[key] = true;
                text = g_binds[key];
            }
        }
        enqueue(text.c_str(), false);
        return true;
    }

    void frame()
    {
        if (!g_installed)
            return;
        // The frame hook runs on a loading thread at first, then on the game's (the key events' thread, where typed
        // commands run too): the queue moves to that one once it shows up here.
        const DWORD thread = GetCurrentThreadId();
        if (!g_main_thread || (thread == g_key_thread && thread != g_main_thread))
        {
            g_main_thread = thread;
            g_thread_warned = false;
            logger::write("cfg: the queue runs on thread %lu (%s)", thread,
                          thread == g_key_thread ? "the key events'" : "the frame hook's first");
        }
        else if (thread != g_main_thread)
        {
            if (!g_thread_warned)
            {
                g_thread_warned = true;
                logger::write("cfg: the frame hook also runs on thread %lu, the queue stays on %lu", thread,
                              g_main_thread);
            }
            return;
        }
        g_frame++;
        const bool in_match = !game::in_frontend();
        {
            std::lock_guard<std::recursive_mutex> lock(g_mutex);
            if (g_was_in_match && !in_match && (!g_queue.empty() || release_all()))
                cancel();
        }
        g_was_in_match = in_match;
        if (g_frame >= g_resume_frame)
            run_queue();
    }
}
