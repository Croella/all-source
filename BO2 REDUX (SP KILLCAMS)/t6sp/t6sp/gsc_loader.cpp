#include "pch.h"
#include "detour.h"

#undef TRUE
#undef FALSE
#undef CONST
#undef IN
#undef OUT

#include "xsk/arc/engine/t6_pc.hpp"

#include "gamescript.h"
#include "mods.h"
#include "mod_sdk.h"

#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <string>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <memory>
#include <filesystem>
#include <process.h>

namespace gsc_loader
{
    constexpr std::uintptr_t asset_find_addr = 0x58D580;
    constexpr int scriptparsetree_asset_type = 48;
    constexpr const char* script_root = "redux/scripts/";

    constexpr std::uintptr_t begin_load_scripts_addr = 0x7DEAF0;
    constexpr std::uintptr_t end_load_scripts_addr = 0x7DE700;

    using scr_load_script_fn = int(__cdecl*)(scriptInstance_t inst, const char* name);
    static const auto scr_load_script = reinterpret_cast<scr_load_script_fn>(0x7DE520);

    constexpr std::uintptr_t scr_get_checksum_addr = 0x7E7A50;
    constexpr std::uint32_t fnv_offset_basis = 2166136261u;
    constexpr std::uint32_t fnv_prime = 16777619u;

    static utils::detour s_assetFindDetour;
    static utils::detour s_beginLoadScriptsDetour;
    static utils::detour s_endLoadScriptsDetour;
    static utils::detour s_getChecksumDetour;

    static std::uint32_t s_looseScriptHash = 0;
    static std::size_t s_looseScriptCount = 0;

    static void fnv1a(std::uint32_t& hash, const std::uint8_t* data, std::size_t size)
    {
        for (std::size_t i = 0; i < size; ++i)
        {
            hash ^= data[i];
            hash *= fnv_prime;
        }
    }

    static void add_loose_script_hash(const char* name, const std::vector<std::uint8_t>& bytes)
    {
        std::uint32_t hash = fnv_offset_basis;
        fnv1a(hash, reinterpret_cast<const std::uint8_t*>(name), std::strlen(name) + 1);
        fnv1a(hash, bytes.data(), bytes.size());
        s_looseScriptHash += hash;
        ++s_looseScriptCount;
        diag_log(__FUNCTION__ " '%s' hash %08X, combined %08X over %zu scripts\n", name, hash, s_looseScriptHash, s_looseScriptCount);
    }

    static void __cdecl scr_get_checksum_hook(scriptInstance_t inst, std::uint32_t* checksum)
    {
        s_getChecksumDetour.invoke<void>(inst, checksum);
        if (inst == SCRIPTINSTANCE_SERVER && checksum && s_looseScriptCount != 0)
            checksum[0] ^= s_looseScriptHash;
    }

    static std::unique_ptr<xsk::arc::t6::pc::context> s_ctx =
        std::make_unique<xsk::arc::t6::pc::context>(xsk::arc::instance::server);

    static bool s_ctxReady = false;

    struct ScriptParseTree
    {
        const char* name;
        int len;
        char* buffer;
    };

    union XAssetHeader
    {
        ScriptParseTree* scriptParseTree;
        void* data;
    };

    enum XAssetType
    {
        ASSET_TYPE_SCRIPTPARSETREE = 0x30
    };

    static std::vector<std::string> script_roots()
    {
        std::vector<std::string> roots;
        if (!mods::active_mod_root().empty())
            roots.push_back(mods::active_mod_root() + "scripts/");
        roots.emplace_back(script_root);
        return roots;
    }

    static std::string find_loose_script(const std::string& name)
    {
        for (const std::string& root : script_roots())
        {
            std::string path = root + name;
            if (filesystem::file_exists(path))
                return path;
        }
        return {};
    }

    static bool contains_loose_scriptfile(const std::string& name)
    {
        return !find_loose_script(name).empty();
    }

    static std::string to_lower(std::string s)
    {
        std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return s;
    }

    static bool is_stubbed_for_map(const std::string& sourceStr, const std::string& currentMap)
    {
        if (currentMap.empty())
            return false;

        const auto newlinePos = sourceStr.find('\n');
        const std::string firstLine = sourceStr.substr(0, newlinePos);

        const auto directiveStart = firstLine.find_first_not_of(" \t\r");
        if (directiveStart == std::string::npos || firstLine.compare(directiveStart, 7, "#setmap") != 0)
            return false;

        const std::string current = to_lower(currentMap);

        std::stringstream ss(firstLine.substr(directiveStart + 7));
        std::string token;
        while (std::getline(ss, token, ','))
        {
            const auto a = token.find_first_not_of(" \t\r");
            if (a == std::string::npos)
                continue;

            const auto b = token.find_last_not_of(" \t\r");
            if (to_lower(token.substr(a, b - a + 1)) == current)
                return false;
        }

        return true;
    }

    static const compiled_script* compile_loose_script(const std::string& name)
    {
        const std::string cacheKey = name + '\x1F' + std::string(s_ctx->current_map());

        if (const auto it = g_compiledCache.find(cacheKey); it != g_compiledCache.end())
            return &it->second;

        if (!s_ctxReady)
        {
            diag_log(__FUNCTION__ " compile_loose_script(%s) called outside the Begin/EndLoadScripts window -- skipped\n", name.c_str());
            return nullptr;
        }

        const std::string srcPath = find_loose_script(name);
        if (srcPath.empty())
            return nullptr;

        std::string sourceStr;
        if (!filesystem::read_file(srcPath, &sourceStr))
        {
            diag_log(__FUNCTION__ " found %s but failed to read it\n", srcPath.c_str());
            return nullptr;
        }

        std::vector<std::uint8_t> source(sourceStr.begin(), sourceStr.end());

        const bool stubbed = is_stubbed_for_map(sourceStr, s_ctx->current_map());
        if (stubbed)
        {
            diag_log(__FUNCTION__ " skipping %s due to #setmap directive, current map is '%s'\n", srcPath.c_str(), s_ctx->current_map().c_str());
            static const std::string empty = "//skipped by #setmap directive";
            source.assign(empty.begin(), empty.end());
        }

        try
        {
            auto compiledAst = s_ctx->compiler().compile(srcPath, source);
            auto bin = s_ctx->assembler().assemble(*compiledAst);
            std::vector<std::uint8_t> compiled(bin.first.data, bin.first.data + bin.first.size);

            diag_log(__FUNCTION__ " compiled %s (%zu bytes)%s\n", srcPath.c_str(), compiled.size(),
                stubbed ? " (stubbed by #setmap)" : "");

            auto& slot = g_compiledCache[cacheKey];
            slot.bytes = std::move(compiled);
            slot.stubbed = stubbed;
            return &slot;
        }
        catch (const std::exception& e)
        {
            diag_log(__FUNCTION__ " FAILED to compile %s: %s\n", srcPath.c_str(), e.what());
            return nullptr;
        }
    }

    static void load_all_loose_scripts()
    {
        namespace fs = std::filesystem;

        try
        {
        std::unordered_set<std::string> loadedNames;
        diag_log(__FUNCTION__ " active mod '%s' root '%s'\n", mods::active_mod_name().c_str(), mods::active_mod_root().c_str());
        for (const std::string& root : script_roots())
        {
        std::error_code rootError;
        if (!fs::is_directory(root, rootError))
        {
            diag_log(__FUNCTION__ " script folder '%s' not found (%s)\n", root.c_str(), rootError ? rootError.message().c_str() : "not a directory");
            continue;
        }
        diag_log(__FUNCTION__ " scanning '%s'\n", root.c_str());

        for (const auto& entry : fs::recursive_directory_iterator(root))
        {
            if (!entry.is_regular_file())
                continue;

            const auto ext = entry.path().extension().generic_string();
            if (ext != ".gsc" && ext != ".csc")
                continue;

            const auto name = fs::relative(entry.path(), root).generic_string();
            if (!loadedNames.insert(to_lower(name)).second)
                continue;
            diag_log(__FUNCTION__ " compiling %s...\n", name.c_str());
            const auto* compiled = compile_loose_script(name);
            if (!compiled)
                continue;

            if (compiled->stubbed)
                continue;

            const auto nameNoExt = name.substr(0, name.size() - ext.size());
            scr_load_script(SCRIPTINSTANCE_SERVER, nameNoExt.c_str());
        }
        }
        }
        catch (const std::exception& e)
        {
            diag_log(__FUNCTION__ " FAILED: %s\n", e.what());
        }
    }

    static std::unordered_set<std::string> g_dumpedNames;
    static void dump_script_passes(const char* name, const std::uint8_t* data, std::size_t size)
    {
        try
        {
            auto disasm = s_ctx->disassembler().disassemble(data, size);
            auto program = s_ctx->decompiler().decompile(*disasm);
            const auto srcBytes = s_ctx->printer().print(*program);
            filesystem::write_file("redux/scripts_dump/" + std::string(name),
                std::string(srcBytes.begin(), srcBytes.end()), false);

            diag_log(__FUNCTION__ " dumped decompile for %s (%zu bytes)\n", name, size);
        }
        catch (const std::exception& e)
        {
            auto disasm = s_ctx->disassembler().disassemble(data, size);

            const auto asmBytes = s_ctx->printer().print(*disasm);
            filesystem::write_file("redux/scripts_dump/" + std::string(name) + "asm",
                std::string(asmBytes.begin(), asmBytes.end()), false);

            diag_log(__FUNCTION__ " decompile FAILED for %s: %s\n", name, e.what());
        }
    }

    static DWORD dump_script_seh(const char* name, const std::uint8_t* data, std::size_t size)
    {
        __try
        {
            dump_script_passes(name, data, size);
            return 0;
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            return GetExceptionCode();
        }
    }

    struct dump_job
    {
        const char* name;
        const std::uint8_t* data;
        std::size_t size;
        DWORD sehCode;
    };

    static unsigned __stdcall dump_thread_proc(void* param)
    {
        auto* job = static_cast<dump_job*>(param);
        job->sehCode = dump_script_seh(job->name, job->data, job->size);
        return 0;
    }

    static void dump_script(const std::string& name, const ScriptParseTree* script)
    {
        if (!script || !script->buffer || script->len <= 0)
            return;

        if (!g_dumpedNames.insert(name).second)
            return;

        const std::vector<std::uint8_t> copy(
            reinterpret_cast<const std::uint8_t*>(script->buffer),
            reinterpret_cast<const std::uint8_t*>(script->buffer) + script->len);

        dump_job job{ name.c_str(), copy.data(), copy.size(), 0 };
        const HANDLE worker = reinterpret_cast<HANDLE>(_beginthreadex(
            nullptr, 16 * 1024 * 1024, &dump_thread_proc, &job,
            STACK_SIZE_PARAM_IS_A_RESERVATION, nullptr));
        if (!worker)
            return;

        WaitForSingleObject(worker, INFINITE);
        CloseHandle(worker);
    }

    static std::unordered_set<std::string> g_servedThisSession;

    void* asset_find_hook(XAssetType assetType, const char* name, char wait, int timeoutMs)
    {
        XAssetHeader header = s_assetFindDetour.invoke<XAssetHeader>(assetType, name, wait, timeoutMs);

        //if (assetType == ASSET_TYPE_SCRIPTPARSETREE)
        //    dump_script(name, header.scriptParseTree);

        if (assetType == ASSET_TYPE_SCRIPTPARSETREE && contains_loose_scriptfile(name))
        {
            if (const auto* compiled = compile_loose_script(name); compiled)
            {
                if (!g_servedThisSession.insert(name).second)
                {
                    return header.data;
                }

                ScriptParseTree* script = header.scriptParseTree;
                void* alloc = malloc(compiled->bytes.size());
                memcpy(alloc, compiled->bytes.data(), compiled->bytes.size());

                diag_log(__FUNCTION__ " loading script '%s'\n", name);
                add_loose_script_hash(name, compiled->bytes);

                script->len = compiled->bytes.size();
                script->buffer = (char*)alloc;
                return script;
            }
        }

        return header.data;
    }

    static void __cdecl begin_load_scripts_hook(scriptInstance_t inst, int user)
    {
        if (inst == SCRIPTINSTANCE_SERVER)
        {
            mod_sdk::initialize_module();

            s_ctx->init(xsk::arc::build::prod, [](std::string const& includeName) -> std::vector<std::uint8_t>
            {
                const std::string includePath = find_loose_script(includeName);
                std::string data;
                if (includePath.empty() || !filesystem::read_file(includePath, &data))
                    throw std::runtime_error("include not found: " + includeName);
                return std::vector<std::uint8_t>(data.begin(), data.end());
            });

            const dvar_t* mapDvar = Dvar_FindVar("mapname");
            const std::string currentMap = (mapDvar && mapDvar->current.string) ? mapDvar->current.string : std::string();
            s_ctx->current_map(currentMap);
            s_ctxReady = true;
        }

        s_beginLoadScriptsDetour.invoke<void>(inst, user);

        if (inst == SCRIPTINSTANCE_SERVER && s_ctxReady)
        {
            g_servedThisSession.clear();
            g_compiledCache.clear();
            s_looseScriptHash = 0;
            s_looseScriptCount = 0;
            const bool assetHookOk = s_assetFindDetour.attach(reinterpret_cast<void*>(asset_find_addr), reinterpret_cast<void*>(&asset_find_hook));
            load_all_loose_scripts();
        }
    }

    static void __cdecl end_load_scripts_hook(scriptInstance_t inst)
    {
        if (inst == SCRIPTINSTANCE_SERVER)
        {
            s_assetFindDetour.detach();

            if (s_ctxReady)
            {
                s_ctx->cleanup();
                s_ctxReady = false;
            }
        }

        s_endLoadScriptsDetour.invoke<void>(inst);
    }

    class component final : public component_interface
    {
    public:
        void post_startup() override
        {
            const bool beginOk = s_beginLoadScriptsDetour.attach(reinterpret_cast<void*>(begin_load_scripts_addr), reinterpret_cast<void*>(&begin_load_scripts_hook));
            const bool endOk = s_endLoadScriptsDetour.attach(reinterpret_cast<void*>(end_load_scripts_addr), reinterpret_cast<void*>(&end_load_scripts_hook));
            const bool checksumOk = s_getChecksumDetour.attach(reinterpret_cast<void*>(scr_get_checksum_addr), reinterpret_cast<void*>(&scr_get_checksum_hook));
            diag_log(__FUNCTION__ " Scr_GetChecksum hook (0x7E7A50) attach returned %s\n", checksumOk ? "true" : "false");
        }

        void pre_shutdown() override
        {
            s_getChecksumDetour.detach();
            s_assetFindDetour.detach();
            s_beginLoadScriptsDetour.detach();
            s_endLoadScriptsDetour.detach();
        }
    };
}

REGISTER_COMPONENT(gsc_loader::component)