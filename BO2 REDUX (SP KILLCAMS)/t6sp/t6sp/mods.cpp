#include "pch.h"
#include "mods.h"
#include "player.h"

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <mutex>
#include <sstream>
#include <string>
#include <system_error>
#include <vector>

namespace mods
{
    constexpr const char* mods_dir = "mods/";
    constexpr const char* config_path = "redux/redux.cfg";
    constexpr const char* config_prefix = "seta redux_mod ";
    constexpr const char* zone_target_dir = "zone/all/";
    constexpr const char* mod_zone_name = "mod";
    constexpr const char* mod_zone_file = "mod.ff";
    constexpr const char* mod_ipak_file = "mod.ipak";
    constexpr const char* mod_info_file = "mod.json";
    constexpr std::size_t max_mod_info_size = 64 * 1024;
    constexpr std::size_t max_mod_name_length = 64;
    constexpr std::size_t max_mod_version_length = 32;
    constexpr std::size_t max_mod_description_length = 512;
    constexpr const char* mod_changelog_file = "changelog.md";
    constexpr std::size_t max_mod_changelog_size = 256 * 1024;
    constexpr std::size_t max_mod_changelog_length = max_mod_changelog_size;
    constexpr const char* launcher_file = "t6sp-launcher.exe";
    constexpr const char* wait_pid_arg = "--wait-pid";
    constexpr std::uintptr_t cbuf_execute_buffer_addr = 0x6D23C0;

    using cbuf_execute_buffer_fn = void(__cdecl*)(int localClientNum, int controllerIndex, int isOutsideCommand, const char* text);

    constexpr char unsigned_magic[] = "TAffu100";
    constexpr char signed_magic[] = "TAff0100";
    constexpr char auth_magic[] = "PHEEBs71";
    constexpr std::size_t magic_size = 8;
    constexpr std::uint32_t fastfile_version = 0x93;
    constexpr std::size_t version_size = 4;
    constexpr std::size_t auth_reserved_size = 4;
    constexpr std::size_t auth_name_size = 32;
    constexpr std::size_t auth_signature_size = 256;

    static std::atomic<bool> s_levelZoneAvailable{ false };
    static std::mutex s_activeModMutex;
    static bool s_activeModResolved = false;
    static std::string s_activeModName;
    static std::string s_activeModRoot;

    static bool is_valid_mod_name(const std::string& name)
    {
        if (name.empty() || name == "." || name == "..")
            return false;
        return name.find_first_of("/\\:*?\"<>|") == std::string::npos;
    }

    static bool mod_exists(const std::string& name)
    {
        std::error_code error;
        return is_valid_mod_name(name) && std::filesystem::is_directory(std::string(mods_dir) + name, error);
    }

    static std::string read_configured_mod()
    {
        std::string text;
        if (!filesystem::read_file(config_path, &text))
            return {};

        std::string configured;
        std::istringstream lines(text);
        std::string line;
        while (std::getline(lines, line))
        {
            if (line.rfind(config_prefix, 0) != 0)
                continue;
            const std::size_t open = line.find('"');
            const std::size_t close = open == std::string::npos ? std::string::npos : line.find('"', open + 1);
            if (close != std::string::npos)
                configured = line.substr(open + 1, close - open - 1);
        }
        return configured;
    }

    static std::string resolve_active_mod()
    {
        const std::string configured = read_configured_mod();
        if (configured.empty())
            return {};
        if (!mod_exists(configured))
        {
            diag_log(__FUNCTION__ " configured mod '%s' not found in '%s'\n", configured.c_str(), mods_dir);
            return {};
        }
        diag_log(__FUNCTION__ " active mod '%s'\n", configured.c_str());
        return configured;
    }

    static void ensure_active_mod_resolved()
    {
        std::lock_guard<std::mutex> lock(s_activeModMutex);
        if (s_activeModResolved)
            return;

        s_activeModName = resolve_active_mod();
        if (!s_activeModName.empty())
            s_activeModRoot = std::string(mods_dir) + s_activeModName + "/";
        s_activeModResolved = true;
    }

    const std::string& active_mod_name()
    {
        ensure_active_mod_resolved();
        return s_activeModName;
    }

    const std::string& active_mod_root()
    {
        ensure_active_mod_resolved();
        return s_activeModRoot;
    }

    std::vector<std::string> list_mods()
    {
        std::vector<std::string> names;
        std::error_code error;
        for (std::filesystem::directory_iterator it(mods_dir, error), end; !error && it != end; it.increment(error))
        {
            std::error_code entryError;
            if (!it->is_directory(entryError))
                continue;
            std::string name = it->path().filename().string();
            if (is_valid_mod_name(name))
                names.push_back(std::move(name));
        }
        std::sort(names.begin(), names.end());
        return names;
    }

    class json_reader
    {
    public:
        explicit json_reader(const std::string& text) : m_text(text)
        {
        }

        bool read_object(mod_info& info)
        {
            if (m_text.compare(0, 3, "\xEF\xBB\xBF") == 0)
                m_pos = 3;
            skip_whitespace();
            if (!consume('{'))
                return false;
            skip_whitespace();
            if (consume('}'))
                return true;

            while (true)
            {
                std::string key;
                skip_whitespace();
                if (!read_string(key))
                    return false;
                skip_whitespace();
                if (!consume(':'))
                    return false;
                skip_whitespace();

                std::string value;
                bool isText = false;
                if (!read_value(value, isText, 0))
                    return false;
                if (isText || key == "version")
                {
                    if (key == "name")
                        info.name = value;
                    else if (key == "version")
                        info.version = value;
                    else if (key == "description")
                        info.description = value;
                }

                skip_whitespace();
                if (consume('}'))
                    return true;
                if (!consume(','))
                    return false;
            }
        }

    private:
        static constexpr int max_depth = 16;

        const std::string& m_text;
        std::size_t m_pos = 0;

        void skip_whitespace()
        {
            while (m_pos < m_text.size() && (m_text[m_pos] == ' ' || m_text[m_pos] == '\t' || m_text[m_pos] == '\r' || m_text[m_pos] == '\n'))
                ++m_pos;
        }

        bool consume(char expected)
        {
            if (m_pos >= m_text.size() || m_text[m_pos] != expected)
                return false;
            ++m_pos;
            return true;
        }

        bool read_hex(unsigned int& value)
        {
            if (m_pos + 4 > m_text.size())
                return false;
            value = 0;
            for (int i = 0; i < 4; ++i)
            {
                const char c = m_text[m_pos++];
                value <<= 4;
                if (c >= '0' && c <= '9')
                    value |= static_cast<unsigned int>(c - '0');
                else if (c >= 'a' && c <= 'f')
                    value |= static_cast<unsigned int>(c - 'a' + 10);
                else if (c >= 'A' && c <= 'F')
                    value |= static_cast<unsigned int>(c - 'A' + 10);
                else
                    return false;
            }
            return true;
        }

        static void append_utf8(std::string& out, unsigned int codepoint)
        {
            if (codepoint < 0x80)
                out += static_cast<char>(codepoint);
            else if (codepoint < 0x800)
            {
                out += static_cast<char>(0xC0 | (codepoint >> 6));
                out += static_cast<char>(0x80 | (codepoint & 0x3F));
            }
            else if (codepoint < 0x10000)
            {
                out += static_cast<char>(0xE0 | (codepoint >> 12));
                out += static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F));
                out += static_cast<char>(0x80 | (codepoint & 0x3F));
            }
            else
            {
                out += static_cast<char>(0xF0 | (codepoint >> 18));
                out += static_cast<char>(0x80 | ((codepoint >> 12) & 0x3F));
                out += static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F));
                out += static_cast<char>(0x80 | (codepoint & 0x3F));
            }
        }

        bool read_string(std::string& out)
        {
            if (!consume('"'))
                return false;
            while (m_pos < m_text.size())
            {
                const char c = m_text[m_pos++];
                if (c == '"')
                    return true;
                if (c != '\\')
                {
                    out += c;
                    continue;
                }
                if (m_pos >= m_text.size())
                    return false;
                const char escape = m_text[m_pos++];
                switch (escape)
                {
                case '"': out += '"'; break;
                case '\\': out += '\\'; break;
                case '/': out += '/'; break;
                case 'b': out += '\b'; break;
                case 'f': out += '\f'; break;
                case 'n': out += '\n'; break;
                case 'r': out += '\r'; break;
                case 't': out += '\t'; break;
                case 'u':
                {
                    unsigned int codepoint = 0;
                    if (!read_hex(codepoint))
                        return false;
                    if (codepoint >= 0xD800 && codepoint <= 0xDBFF)
                    {
                        unsigned int low = 0;
                        if (!consume('\\') || !consume('u') || !read_hex(low) || low < 0xDC00 || low > 0xDFFF)
                            return false;
                        codepoint = 0x10000 + ((codepoint - 0xD800) << 10) + (low - 0xDC00);
                    }
                    append_utf8(out, codepoint);
                    break;
                }
                default:
                    return false;
                }
            }
            return false;
        }

        bool read_literal(std::string& out)
        {
            const std::size_t start = m_pos;
            while (m_pos < m_text.size() && std::strchr(",}] \t\r\n", m_text[m_pos]) == nullptr)
                ++m_pos;
            if (m_pos == start)
                return false;
            out = m_text.substr(start, m_pos - start);
            return true;
        }

        bool skip_container(char close, int depth)
        {
            skip_whitespace();
            if (consume(close))
                return true;
            while (true)
            {
                skip_whitespace();
                if (close == '}')
                {
                    std::string key;
                    if (!read_string(key))
                        return false;
                    skip_whitespace();
                    if (!consume(':'))
                        return false;
                    skip_whitespace();
                }
                std::string ignored;
                bool ignoredIsText = false;
                if (!read_value(ignored, ignoredIsText, depth + 1))
                    return false;
                skip_whitespace();
                if (consume(close))
                    return true;
                if (!consume(','))
                    return false;
            }
        }

        bool read_value(std::string& out, bool& isText, int depth)
        {
            if (depth > max_depth || m_pos >= m_text.size())
                return false;
            isText = false;
            const char c = m_text[m_pos];
            if (c == '"')
            {
                isText = true;
                return read_string(out);
            }
            if (c == '{' || c == '[')
            {
                ++m_pos;
                return skip_container(c == '{' ? '}' : ']', depth);
            }
            return read_literal(out);
        }
    };

    static std::string clean_text(const std::string& text, std::size_t maxLength)
    {
        std::string cleaned;
        for (const char c : text)
        {
            if (cleaned.size() >= maxLength)
                break;
            if (c == '\n' || c == '\t' || c == '\r')
                cleaned += ' ';
            else if (static_cast<unsigned char>(c) >= 0x20)
                cleaned += c;
        }
        return cleaned;
    }

    static std::string clean_multiline_text(const std::string& text, std::size_t maxLength)
    {
        std::string cleaned;
        for (const char c : text)
        {
            if (cleaned.size() >= maxLength)
                break;
            if (c == '\n')
                cleaned += c;
            else if (c == '\t')
                cleaned += ' ';
            else if (static_cast<unsigned char>(c) >= 0x20)
                cleaned += c;
        }
        return cleaned;
    }

    mod_info get_mod_info(const std::string& folder)
    {
        mod_info info;
        if (!mod_exists(folder))
            return info;

        const std::string path = std::string(mods_dir) + folder + "/" + mod_info_file;
        std::string text;
        if (filesystem::file_exists(path) && filesystem::file_size(path) <= max_mod_info_size && filesystem::read_file(path, &text))
        {
            mod_info parsed;
            if (json_reader(text).read_object(parsed))
                info = parsed;
            else
                diag_log(__FUNCTION__ " '%s' is not a valid JSON object\n", path.c_str());
        }

        info.name = clean_text(info.name, max_mod_name_length);
        info.version = clean_text(info.version, max_mod_version_length);
        info.description = clean_text(info.description, max_mod_description_length);

        const std::string changelogPath = std::string(mods_dir) + folder + "/" + mod_changelog_file;
        std::string changelog;
        if (filesystem::file_exists(changelogPath) && filesystem::file_size(changelogPath) <= max_mod_changelog_size && filesystem::read_file(changelogPath, &changelog))
            info.changelog = clean_multiline_text(changelog, max_mod_changelog_length);
        if (info.name.empty())
            info.name = folder;
        return info;
    }

    bool level_zone_available()
    {
        return s_levelZoneAvailable.load();
    }

    const char* level_zone_name()
    {
        return mod_zone_name;
    }

    static bool convert_fastfile(const std::string& data, std::string* converted)
    {
        if (data.size() < magic_size + version_size)
            return false;

        if (data.compare(0, magic_size, signed_magic, magic_size) == 0)
        {
            *converted = data;
            return true;
        }

        std::uint32_t version = 0;
        std::memcpy(&version, data.data() + magic_size, version_size);
        if (data.compare(0, magic_size, unsigned_magic, magic_size) != 0 || version != fastfile_version)
            return false;

        std::string auth(auth_magic, magic_size);
        auth.append(auth_reserved_size, '\0');
        std::string name(mod_zone_name);
        name.resize(auth_name_size, '\0');
        auth += name;
        auth.append(auth_signature_size, '\0');

        converted->assign(signed_magic, magic_size);
        converted->append(data, magic_size, version_size);
        converted->append(auth);
        converted->append(data, magic_size + version_size, std::string::npos);
        return true;
    }

    static bool file_is_current(const std::string& source, const std::string& target)
    {
        WIN32_FILE_ATTRIBUTE_DATA sourceData{};
        WIN32_FILE_ATTRIBUTE_DATA targetData{};
        if (!GetFileAttributesExA(source.c_str(), GetFileExInfoStandard, &sourceData)
            || !GetFileAttributesExA(target.c_str(), GetFileExInfoStandard, &targetData))
            return false;
        return sourceData.nFileSizeLow == targetData.nFileSizeLow
            && sourceData.nFileSizeHigh == targetData.nFileSizeHigh
            && CompareFileTime(&sourceData.ftLastWriteTime, &targetData.ftLastWriteTime) == 0;
    }

    static bool install_zone(const std::string& root)
    {
        const std::string zoneSource = root + mod_zone_file;
        if (!filesystem::file_exists(zoneSource))
            return false;

        std::string data;
        std::string converted;
        if (!filesystem::read_file(zoneSource, &data) || !convert_fastfile(data, &converted))
        {
            diag_log(__FUNCTION__ " '%s' is not a T6 fastfile\n", zoneSource.c_str());
            return false;
        }

        const std::string zoneTarget = std::string(zone_target_dir) + mod_zone_file;
        if (!filesystem::write_file(zoneTarget, converted, false))
        {
            diag_log(__FUNCTION__ " failed to write '%s'\n", zoneTarget.c_str());
            return false;
        }

        const std::string ipakSource = root + mod_ipak_file;
        if (filesystem::file_exists(ipakSource))
        {
            const std::string ipakTarget = std::string(zone_target_dir) + mod_ipak_file;
            if (!file_is_current(ipakSource, ipakTarget) && !CopyFileA(ipakSource.c_str(), ipakTarget.c_str(), FALSE))
            {
                diag_log(__FUNCTION__ " failed to install '%s' (%lu)\n", ipakTarget.c_str(), GetLastError());
                return false;
            }
        }

        diag_log(__FUNCTION__ " installed zone from '%s'\n", root.c_str());
        return true;
    }

    static std::string module_directory()
    {
        HMODULE self = nullptr;
        if (!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCSTR>(&module_directory), &self))
            return {};

        char path[MAX_PATH]{};
        const DWORD length = GetModuleFileNameA(self, path, MAX_PATH);
        if (length == 0 || length >= MAX_PATH)
            return {};

        std::string directory(path, length);
        const std::size_t separator = directory.find_last_of("\\/");
        return separator == std::string::npos ? std::string() : directory.substr(0, separator);
    }

    std::string launcher_path()
    {
        const std::string directory = module_directory();
        const std::string launcherPath = directory + "\\" + launcher_file;
        if (directory.empty() || !filesystem::file_exists(launcherPath))
        {
            diag_log(__FUNCTION__ " launcher not found at '%s'\n", launcherPath.c_str());
            return {};
        }
        return launcherPath;
    }

    bool restart_game()
    {
        const std::string launcherPath = launcher_path();
        if (launcherPath.empty())
            return false;
        const std::string directory = module_directory();

        if (!player::write_config_now())
            return false;

        std::string commandLine = "\"" + launcherPath + "\" " + wait_pid_arg + " " + std::to_string(GetCurrentProcessId());
        STARTUPINFOA startupInfo{};
        startupInfo.cb = sizeof(startupInfo);
        PROCESS_INFORMATION processInfo{};
        if (!CreateProcessA(launcherPath.c_str(), commandLine.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, directory.c_str(), &startupInfo, &processInfo))
        {
            diag_log(__FUNCTION__ " failed to start '%s' (%lu)\n", launcherPath.c_str(), GetLastError());
            return false;
        }
        CloseHandle(processInfo.hThread);
        CloseHandle(processInfo.hProcess);

        diag_log(__FUNCTION__ " relaunching through '%s'\n", launcherPath.c_str());
        scheduler::once([]()
        {
            reinterpret_cast<cbuf_execute_buffer_fn>(cbuf_execute_buffer_addr)(0, 0, 0, "quit\n");
        }, scheduler::pipeline::main, 0ms);
        return true;
    }

    class component final : public component_interface
    {
    public:
        void post_startup() override
        {
            scheduler::once([]()
            {
                if (!filesystem::directory_exists(mods_dir) && !filesystem::create_directory(mods_dir))
                    diag_log(__FUNCTION__ " failed to create '%s'\n", mods_dir);

                const std::string& root = active_mod_root();
                if (!root.empty())
                    s_levelZoneAvailable.store(install_zone(root));
            }, scheduler::pipeline::async, 0ms);
        }
    };
}

REGISTER_COMPONENT(mods::component)
