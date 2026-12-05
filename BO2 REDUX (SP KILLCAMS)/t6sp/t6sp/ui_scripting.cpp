#include "pch.h"
#include "detour.h"
#include "scheduler.h"
#include "resource.h"
#include "mods.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <mutex>
#include <atomic>
#include <wincodec.h>

extern "C"
{
    #include "lua.h"
    #include "lauxlib.h"
}

namespace ui_scripting
{
    constexpr std::uintptr_t asset_find_addr = 0x58D580;
    constexpr int lua_asset_type = 41;
    constexpr const char* script_root = "redux/ui_scripts/";

    // WARNING: calls sub_835FE0 as its first real step (confirmed via
    // decompile) -- sub_835FE0's ONLY caller in the whole binary is this
    // function, and it's the same call this file's hks:: comment already
    // documents as having broken the screen when tried earlier this
    // session. Wiring this up per user request, but the risk is real, not
    // hypothetical -- if the screen breaks again, this is why.
    constexpr std::uintptr_t lui_init_addr = 0x83B940;
    using lui_init_fn = void(__cdecl*)(char);

    // Cmd_AddCommand -- CONFIRMED via its own "Cmd_AddCommand: %s already
    // defined" assert string and a real call site (sub_5024E0):
    // sub_6D17B0(name, handlerFn, &staticNodeStorage) where
    // staticNodeStorage is a caller-owned block the engine links into its
    // global command list (writes only touch offsets 0/4/16, but the real
    // call sites all pass a plain, otherwise-unused static global for it --
    // matched here with a generously-sized 32-byte buffer per command).
    constexpr std::uintptr_t cmd_add_command_addr = 0x6D17B0;
    using cmd_add_command_fn = void*(__cdecl*)(const char* name, void* func, void* nodeStorage);

    struct RawFile
    {
        const char* name;
        int len;
        char* buffer;
    };

    union XAssetHeader
    {
        RawFile* rawfile;
        void* data;
    };

    static utils::detour s_assetFindDetour;
    static std::unordered_map<std::string, std::vector<char>> g_looseCache;
    static std::unordered_map<std::string, RawFile> g_looseRawFiles;
    static std::unordered_map<std::string, RawFile> g_originalRawFiles;
    static std::unordered_set<std::string> g_dumpedNames;
    static std::mutex g_looseCacheMtx;

    constexpr const char* luadec_extract_path = "redux/luadec.exe";

    static std::string extract_luadec()
    {
        static std::string cachedPath;
        if (!cachedPath.empty())
            return cachedPath;

        if (filesystem::file_exists(luadec_extract_path))
        {
            cachedPath = luadec_extract_path;
            return cachedPath;
        }

        HMODULE hSelf = nullptr;
        if (!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCSTR>(&extract_luadec), &hSelf))
        {
            diag_log(__FUNCTION__ " GetModuleHandleExA failed (%lu)\n", GetLastError());
            return {};
        }

        const HRSRC res = FindResourceA(hSelf, MAKEINTRESOURCEA(LUADEC), "EXE");
        if (!res)
        {
            diag_log(__FUNCTION__ " FindResourceA(LUADEC) failed (%lu)\n", GetLastError());
            diag_log(__FUNCTION__ " FindResourceA(LUADEC) failed (%lu)\n", GetLastError());
            return {};
        }

        const HGLOBAL data = LoadResource(hSelf, res);
        const void* ptr = data ? LockResource(data) : nullptr;
        const DWORD size = SizeofResource(hSelf, res);
        if (!ptr || !size)
        {
            diag_log(__FUNCTION__ " LockResource/SizeofResource(LUADEC) failed\n");
            return {};
        }

        const std::string bytes(static_cast<const char*>(ptr), size);
        if (!filesystem::write_file(luadec_extract_path, bytes, false))
        {
            diag_log(__FUNCTION__ " failed to extract luadec.exe to '%s'\n", luadec_extract_path);
            return {};
        }

        diag_log(__FUNCTION__ " extracted luadec.exe (%lu bytes) to '%s'\n", size, luadec_extract_path);
        cachedPath = luadec_extract_path;
        return cachedPath;
    }

    // --- Real Havok Script compiler, called against the LIVE UI VM state ---
    // REWRITTEN (2026-09-24) after finding h1-mod's own LUI compiler hook
    // (github.com/auroramod/h1-mod, src/client/component/ui_scripting.cpp,
    // load_buffer()). Their approach: don't construct a Havok Script state
    // at all -- just grab the game's own already-running one
    // (*game::hks::lua_state there) and call the real loadbuffer on THAT.
    // Our prior version instead hand-built a whole separate state from raw
    // construction primitives (config array, allocator userdata, state
    // ctor) to avoid the live VM's fixed 4MB arena -- confirmed live via
    // minidump analysis that this let the real crash be something else
    // entirely (see git history), but the construction was always
    // "unverified beyond it decompiles the right shape," with no existing
    // working call site to diff against. Matching h1-mod's approach
    // instead: dword_3077AE8 (this project's already-confirmed live UI VM
    // global, from sub_83B940's own decompile) IS this build's
    // `*game::hks::lua_state` equivalent. Reusing it needs zero guessed
    // construction parameters.
    //
    // NOT yet ported from h1-mod: their load_buffer() also temporarily
    // flips state->m_global->m_bytecodeSharingMode to
    // HKS_BYTECODE_SHARING_ON around the loadbuffer call. Skipped here --
    // the m_global/m_bytecodeSharingMode field offsets for this build
    // aren't confirmed, and inventing them would violate this project's
    // own "never guess an offset" rule. If compiles succeed but produce
    // something the engine rejects in a way vendored Lua's format
    // mismatch doesn't explain, this toggle is the next thing to
    // re-derive.
    //
    //   hksi_hksL_loadbuffer(L, scratch, buff, sz, name) @ 0x886770 -- one
    //   extra param vs vanilla luaL_loadbuffer(L, buff, sz, name); resolved
    //   via sub_887760 (the real global `loadstring`, which calls this with
    //   `*(int*)((char*)L + 8) + 728` -- a scratch pointer that lives
    //   INSIDE the state itself, filled in during construction, not
    //   something a caller invents). Feeds the exact same sub_8855A0 ->
    //   sub_885290 pipeline as every other load path (bytecode-vs-source
    //   auto-detect via the leading 0x1B check, hks::SimpleCompilerState
    //   for the source path).
    //   hksi_hks_dump(L, writer, ud, mode) @ 0x85D890 -- reads the
    //   type tag of whatever's on top of the stack, pulls its Proto*, and
    //   calls sub_85B9A0 (DumpFunction) through a local dump-context
    //   struct. `mode` is not a strip flag: sub_85B6E0 writes a full debug
    //   block for 0 and an `int 1, int hash` stub for 2. Shipped UI
    //   bytecode uses the stub, and the undumper (sub_8789A0) skips child
    //   protos if the full block fails to parse, which left proto->p null
    //   and crashed on the first CLOSURE op.
    namespace hks
    {
        // The live UI VM state pointer -- CONFIRMED this session via
        // decompiling sub_83B940 (lui_init_addr above), which passes
        // dword_3077AE8 to every UI init call as the state parameter.
        constexpr std::uintptr_t live_vm_state_addr = 0x3077AE8;

        constexpr std::uintptr_t hksL_loadbuffer_addr = 0x886770;
        constexpr std::uintptr_t hks_dump_addr = 0x85D890;
        constexpr std::uintptr_t hks_tolstring_addr = 0x861270;

        constexpr std::size_t state_top_offset = 0x24;
        constexpr std::size_t global_dump_swap_endian_offset = 0x304;
        constexpr int dump_swap_endian_value = 1;
        constexpr int dump_mode_debug_full = 0;
        constexpr int dump_mode_debug_stub = 2;

        // Real struct, from a community-reverse-engineered hks.h for T7 (BO3,
        // T6's successor engine -- github.com/shiversoftdev/BO3Enhanced).
        // T7 is 64-bit; this is the same field layout sized for our 32-bit T6
        // target (every pointer/enum/int here is 4 bytes on T6, so no padding
        // differences vs. the 64-bit original -- the fields themselves were
        // already declared as 32-bit types, only pointer WIDTH changes
        // between the two, and there are none placed such that a width
        // change would shift a later field's offset here).
        //
        // Kept only as a type for the pointer below -- compile() no longer
        // instantiates this locally. An earlier version of this comment
        // argued against using the engine's own embedded settings (at
        // m_global+728) because, at the time, compile() built its OWN
        // throwaway lua_State (no openlibs/native registration/etc.), so
        // that offset in OUR hand-built state was plausibly uninitialized
        // garbage. That reasoning no longer applies: compile() now reuses
        // live_vm_state_addr, the REAL, fully-constructed retail global
        // state, so m_global+728 there is the engine's genuine, properly-
        // initialized HksCompilerSettings (confirmed via sub_887760, the
        // engine's own "loadstring"-equivalent builtin, which passes exactly
        // (state+8)+728 as hksL_loadbuffer's settings argument). A crash
        // root-caused to serving OUR compiled bytecode (ActorCmd_
        // BeginPrediction access violation, downstream of a working-looking
        // compile) is consistent with our local, default-initialized
        // instance producing bytecode that doesn't match what this settings
        // struct's real retail values would have produced.
        struct HksCompilerSettings
        {
            int m_emitStructCode = 0;
            int padding = 0;
            const char** m_stripNames = nullptr;
            int m_bytecodeSharingFormat = 1; // BYTECODE_INPLACE
            int m_enableIntLiterals = 0;     // INT_LITERALS_NONE
            void* m_debugMap = nullptr;      // retail defaults to a callback (hks_identity_map); we have none -- betting this is null-checked before use, matching the null-checked-callback pattern seen everywhere else in this codebase
        };

        using loadbuffer_fn = int(__cdecl*)(void*, HksCompilerSettings*, const char*, size_t, const char*);
        using writer_fn = int(__cdecl*)(void*, const void*, size_t, void*);
        using dump_fn = int(__cdecl*)(void*, writer_fn, void*, int);
        using tolstring_fn = const char*(__cdecl*)(void*, const void*, size_t*);

        static std::vector<char> compile(const std::string& chunkName, const std::string& source, int dumpMode = dump_mode_debug_stub)
        {
            void* const L = *reinterpret_cast<void**>(live_vm_state_addr);
            if (!L)
            {
                diag_log(__FUNCTION__ " live UI VM state (0x3077AE8) is null -- not initialized yet?\n");
                return {};
            }

            // m_global = *(L+8), confirmed via sub_8855A0's decompile.
            std::uint8_t* const global = *reinterpret_cast<std::uint8_t* const*>(reinterpret_cast<std::uint8_t*>(L) + 8);
            if (!global)
            {
                diag_log(__FUNCTION__ " live VM's m_global (L+8) is null -- not initialized yet?\n");
                return {};
            }
            HksCompilerSettings* const settings = reinterpret_cast<HksCompilerSettings*>(global + 728);

            std::uint8_t** const top = reinterpret_cast<std::uint8_t**>(reinterpret_cast<std::uint8_t*>(L) + state_top_offset);
            std::uint8_t* const savedTop = *top;

            const int loadResult = reinterpret_cast<loadbuffer_fn>(hksL_loadbuffer_addr)(
                L, settings, source.data(), source.size(), chunkName.c_str());
            if (loadResult != 0)
            {
                const char* message = nullptr;
                if (*top > savedTop)
                    message = reinterpret_cast<tolstring_fn>(hks_tolstring_addr)(L, *top - 8, nullptr);
                diag_log(__FUNCTION__ " hksL_loadbuffer failed (%d) for '%s': %s\n", loadResult, chunkName.c_str(),
                    message ? message : "(no message)");
                *top = savedTop;
                return {};
            }

            std::vector<char> bytecode;
            const auto writer = [](void*, const void* p, size_t sz, void* ud) -> int
            {
                auto* out = static_cast<std::vector<char>*>(ud);
                const auto* bytes = static_cast<const char*>(p);
                out->insert(out->end(), bytes, bytes + sz);
                return 0;
            };

            int* const dumpSwapEndian = reinterpret_cast<int*>(global + global_dump_swap_endian_offset);
            const int savedDumpSwapEndian = *dumpSwapEndian;
            if (savedDumpSwapEndian == dump_swap_endian_value)
                *dumpSwapEndian = 0;

            const int dumpResult = reinterpret_cast<dump_fn>(hks_dump_addr)(L, writer, &bytecode, dumpMode);

            *dumpSwapEndian = savedDumpSwapEndian;
            *top = savedTop;

            if (dumpResult != 0)
            {
                diag_log(__FUNCTION__ " hks_dump failed (%d) for '%s'\n", dumpResult, chunkName.c_str());
                return {};
            }

            return bytecode;
        }

        constexpr std::uintptr_t push_cclosure_addr = 0x873B40;
        constexpr std::uintptr_t push_lstring_addr = 0x58F840;
        constexpr std::uintptr_t set_field_addr = 0x58FAA0;
        constexpr std::uintptr_t type_names_addr = 0xE151CC;
        constexpr int globals_index = -10002;

        constexpr std::size_t state_base_offset = 0x28;
        constexpr std::size_t tvalue_size = 8;
        constexpr std::uint32_t tag_mask = 0xF;
        constexpr std::uint32_t tag_boolean = 1;
        constexpr std::uint32_t tag_number = 3;
        constexpr std::uint32_t tag_string = 4;
        constexpr std::uint32_t tag_last_named = 12;

        using cfunction = int(__cdecl*)(void*);
        using push_cclosure_fn = void(__cdecl*)(void*, cfunction, int, const char*, int);
        using set_field_fn = void(__cdecl*)(void*, int, const char*);
        using push_lstring_fn = void(__cdecl*)(void*, const char*, size_t);

        static int __cdecl print_to_console(void* L)
        {
            std::uint8_t* const state = static_cast<std::uint8_t*>(L);
            const std::uint8_t* const base = *reinterpret_cast<std::uint8_t* const*>(state + state_base_offset);
            const std::uint8_t* const top = *reinterpret_cast<std::uint8_t* const*>(state + state_top_offset);
            const char* const* const typeNames = reinterpret_cast<const char* const*>(type_names_addr);

            std::string line;
            for (const std::uint8_t* arg = base; arg < top; arg += tvalue_size)
            {
                if (arg != base)
                    line += '\t';

                const std::uint32_t tag = *reinterpret_cast<const std::uint32_t*>(arg) & tag_mask;
                if (tag == tag_boolean)
                {
                    line += arg[4] ? "true" : "false";
                }
                else if (tag == tag_number || tag == tag_string)
                {
                    const char* const text = reinterpret_cast<tolstring_fn>(hks_tolstring_addr)(L, arg, nullptr);
                    line += text ? text : "(null)";
                }
                else
                {
                    line += tag <= tag_last_named ? typeNames[tag] : "(unknown)";
                }
            }

            diag_log("%s\n", line.c_str());
            return 0;
        }

        static void bind_print_functions(void* L)
        {
            for (const char* const name : { "DebugPrint", "print" })
            {
                reinterpret_cast<push_cclosure_fn>(push_cclosure_addr)(L, &print_to_console, 0, "(t6sp_PrintToConsole)", 0);
                reinterpret_cast<set_field_fn>(set_field_addr)(L, globals_index, name);
            }
        }
    }

    namespace script_dump
    {
        constexpr std::uintptr_t asset_hash_table_addr = 0xFB8120;
        constexpr std::size_t asset_hash_table_size = 30000;
        constexpr std::uintptr_t asset_entries_addr = 0x10E92C8;
        constexpr std::size_t asset_entry_size = 16;
        constexpr std::size_t asset_entry_header_offset = 4;
        constexpr std::size_t asset_entry_next_offset = 10;
        constexpr std::size_t max_assets_visited = 0x10000;

        constexpr std::uintptr_t sys_lock_addr = 0x751CC0;
        constexpr std::uintptr_t sys_unlock_addr = 0x751D00;
        constexpr int db_hash_critical_section = 67;
        using sys_lock_fn = void(__cdecl*)(int);

        constexpr std::uintptr_t cmd_find_command_addr = 0x6D1760;
        using cmd_find_command_fn = void*(__cdecl*)(const char* name);

        constexpr const char* dump_dir = "redux/lua_dump/";
        constexpr const char* luadec_command_line = "\"redux\\luadec.exe\" \"redux\\lua_dump\"";
        constexpr const char* report_path = "redux/lua_dump/verify.txt";
        constexpr DWORD luadec_timeout_ms = 10 * 60 * 1000;

        constexpr int bytecode_header_size = 14;
        constexpr int max_type_table_entries = 64;
        constexpr int max_function_depth = 128;
        constexpr int debug_block_stub = 1;
        constexpr int debug_block_none = 0;

        struct function_shape
        {
            int codeCount = 0;
            int childCount = 0;
            int lineDefined = -1;
            std::vector<std::string> constants;
        };

        class bytecode_reader
        {
        public:
            explicit bytecode_reader(const std::string& data) : m_data(data) {}

            bool skip(std::size_t count)
            {
                if (count > m_data.size() - m_pos)
                    return false;
                m_pos += count;
                return true;
            }

            bool read_u8(std::uint8_t& out)
            {
                if (m_pos >= m_data.size())
                    return false;
                out = static_cast<std::uint8_t>(m_data[m_pos++]);
                return true;
            }

            bool read_i32(std::int32_t& out)
            {
                if (sizeof(out) > m_data.size() - m_pos)
                    return false;
                memcpy(&out, m_data.data() + m_pos, sizeof(out));
                m_pos += sizeof(out);
                return true;
            }

            bool read_count(std::int32_t& out, std::size_t elementSize)
            {
                return read_i32(out) && out >= 0 && static_cast<std::size_t>(out) <= (m_data.size() - m_pos) / elementSize;
            }

            bool read_string(std::string& out)
            {
                std::int32_t length = 0;
                if (!read_count(length, 1))
                    return false;
                out.assign(m_data.data() + m_pos, static_cast<std::size_t>(length));
                m_pos += static_cast<std::size_t>(length);
                while (!out.empty() && out.back() == '\0')
                    out.pop_back();
                return true;
            }

            bool align4()
            {
                return skip(((m_pos + 3) & ~static_cast<std::size_t>(3)) - m_pos);
            }

            bool at_end() const { return m_pos == m_data.size(); }

        private:
            const std::string& m_data;
            std::size_t m_pos = 0;
        };

        static bool read_constant(bytecode_reader& reader, std::string& out)
        {
            std::uint8_t type = 0;
            if (!reader.read_u8(type))
                return false;

            std::int32_t value = 0;
            std::uint8_t flag = 0;
            switch (type)
            {
            case 0:
                out = "nil";
                return true;
            case 1:
                if (!reader.read_u8(flag))
                    return false;
                out = flag ? "b:true" : "b:false";
                return true;
            case 2:
                if (!reader.read_i32(value))
                    return false;
                out = "lud:" + std::to_string(value);
                return true;
            case 3:
                if (!reader.read_i32(value))
                    return false;
                out = "n:" + std::to_string(static_cast<std::uint32_t>(value));
                return true;
            case 4:
                if (!reader.read_string(out))
                    return false;
                out.insert(0, "s:");
                return true;
            default:
                return false;
            }
        }

        static bool read_debug_block(bytecode_reader& reader, int& lineDefined)
        {
            std::int32_t size = 0;
            if (!reader.read_i32(size))
                return false;
            if (size == debug_block_none)
                return true;

            std::int32_t value = 0;
            if (size == debug_block_stub)
                return reader.read_i32(value);

            std::string text;
            std::int32_t count = 0;
            if (!reader.read_i32(value))
                return false;
            lineDefined = value;
            if (!reader.read_i32(value) || !reader.read_string(text) || !reader.read_string(text))
                return false;
            if (!reader.read_count(count, sizeof(std::int32_t)) || !reader.skip(static_cast<std::size_t>(count) * sizeof(std::int32_t)))
                return false;
            if (!reader.read_count(count, 1))
                return false;
            for (std::int32_t i = 0; i < count; ++i)
            {
                if (!reader.read_string(text) || !reader.read_i32(value) || !reader.read_i32(value))
                    return false;
            }
            if (!reader.read_count(count, 1))
                return false;
            for (std::int32_t i = 0; i < count; ++i)
            {
                if (!reader.read_string(text))
                    return false;
            }
            return true;
        }

        static bool read_function(bytecode_reader& reader, std::vector<function_shape>& out, int depth)
        {
            if (depth > max_function_depth)
                return false;

            function_shape shape;
            std::int32_t value = 0;
            std::uint8_t flags = 0;
            if (!reader.read_i32(value) || !reader.read_i32(value) || !reader.read_u8(flags) || !reader.read_i32(value))
                return false;

            std::int32_t count = 0;
            if (!reader.read_count(count, sizeof(std::uint32_t)) || !reader.align4()
                || !reader.skip(static_cast<std::size_t>(count) * sizeof(std::uint32_t)))
                return false;
            shape.codeCount = count;

            if (!reader.read_count(count, 1))
                return false;
            shape.constants.resize(static_cast<std::size_t>(count));
            for (std::string& constant : shape.constants)
            {
                if (!read_constant(reader, constant))
                    return false;
            }
            std::sort(shape.constants.begin(), shape.constants.end());

            if (!read_debug_block(reader, shape.lineDefined) || !reader.read_count(count, 1))
                return false;
            shape.childCount = count;

            out.push_back(std::move(shape));
            for (std::int32_t i = 0; i < count; ++i)
            {
                if (!read_function(reader, out, depth + 1))
                    return false;
            }
            return true;
        }

        static bool read_shapes(const std::string& bytecode, std::vector<function_shape>& out)
        {
            bytecode_reader reader(bytecode);
            std::int32_t count = 0;
            if (!reader.skip(bytecode_header_size) || !reader.read_i32(count) || count < 0 || count > max_type_table_entries)
                return false;

            std::string typeName;
            std::int32_t typeId = 0;
            for (std::int32_t i = 0; i < count; ++i)
            {
                if (!reader.read_i32(typeId) || !reader.read_string(typeName))
                    return false;
            }
            return read_function(reader, out, 0) && reader.at_end();
        }

        static std::vector<std::pair<std::string, std::string>> collect_loaded_scripts()
        {
            std::unordered_map<std::string, RawFile> originals;
            {
                std::lock_guard<std::mutex> lock(g_looseCacheMtx);
                originals = g_originalRawFiles;
            }

            std::vector<std::pair<std::string, std::string>> scripts;
            const std::uint16_t* const buckets = reinterpret_cast<const std::uint16_t*>(asset_hash_table_addr);
            const std::uint8_t* const entries = reinterpret_cast<const std::uint8_t*>(asset_entries_addr);
            std::size_t visited = 0;

            reinterpret_cast<sys_lock_fn>(sys_lock_addr)(db_hash_critical_section);
            for (std::size_t bucket = 0; bucket < asset_hash_table_size && visited < max_assets_visited; ++bucket)
            {
                for (std::uint16_t index = buckets[bucket]; index != 0 && visited < max_assets_visited; ++visited)
                {
                    const std::uint8_t* const entry = entries + static_cast<std::size_t>(index) * asset_entry_size;
                    index = *reinterpret_cast<const std::uint16_t*>(entry + asset_entry_next_offset);

                    if (*reinterpret_cast<const int*>(entry) != lua_asset_type)
                        continue;

                    const RawFile* rawfile = *reinterpret_cast<RawFile* const*>(entry + asset_entry_header_offset);
                    if (!rawfile || !rawfile->name)
                        continue;

                    const std::string name = rawfile->name;
                    if (!name.ends_with(".lua"))
                        continue;

                    const auto original = originals.find(name);
                    if (original != originals.end())
                        rawfile = &original->second;

                    if (rawfile->buffer && rawfile->len > 0)
                        scripts.emplace_back(name, std::string(rawfile->buffer, static_cast<std::size_t>(rawfile->len)));
                }
            }
            reinterpret_cast<sys_lock_fn>(sys_unlock_addr)(db_hash_critical_section);

            return scripts;
        }

        static bool run_luadec()
        {
            if (extract_luadec().empty())
                return false;

            SECURITY_ATTRIBUTES inheritable{ sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE };
            const HANDLE nulInput = CreateFileA("NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &inheritable, OPEN_EXISTING, 0, nullptr);
            if (nulInput == INVALID_HANDLE_VALUE)
            {
                diag_log(__FUNCTION__ " failed to open NUL for luadec stdin (%lu)\n", GetLastError());
                return false;
            }

            STARTUPINFOA startup{};
            startup.cb = sizeof(startup);
            startup.dwFlags = STARTF_USESTDHANDLES;
            startup.hStdInput = nulInput;
            startup.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE);
            startup.hStdError = GetStdHandle(STD_ERROR_HANDLE);

            std::string commandLine = luadec_command_line;
            PROCESS_INFORMATION process{};
            const BOOL created = CreateProcessA(nullptr, commandLine.data(), nullptr, nullptr, TRUE, 0, nullptr, nullptr, &startup, &process);
            CloseHandle(nulInput);
            if (!created)
            {
                diag_log(__FUNCTION__ " failed to start luadec (%lu)\n", GetLastError());
                return false;
            }

            const DWORD waitResult = WaitForSingleObject(process.hProcess, luadec_timeout_ms);
            DWORD exitCode = 0;
            GetExitCodeProcess(process.hProcess, &exitCode);
            if (waitResult != WAIT_OBJECT_0)
            {
                diag_log(__FUNCTION__ " luadec did not finish within %lu ms, terminating it\n", luadec_timeout_ms);
                TerminateProcess(process.hProcess, 1);
            }
            CloseHandle(process.hThread);
            CloseHandle(process.hProcess);
            return waitResult == WAIT_OBJECT_0;
        }

        static std::string verify_script(const std::string& name, const std::string& shipped, bool& matched)
        {
            matched = false;
            const std::string decompiledPath = std::string(dump_dir) + name.substr(0, name.size() - 4) + ".dec.lua";

            std::string source;
            if (!filesystem::file_exists(decompiledPath) || !filesystem::read_file(decompiledPath, &source))
                return name + ": DECOMPILE FAILED (no .dec.lua)\n";

            const std::vector<char> recompiled = hks::compile(decompiledPath, source, hks::dump_mode_debug_full);
            if (recompiled.empty())
                return name + ": RECOMPILE FAILED (see diag.log for the compiler error)\n";

            std::vector<function_shape> expected;
            std::vector<function_shape> actual;
            if (!read_shapes(shipped, expected))
                return name + ": could not parse shipped bytecode\n";
            if (!read_shapes(std::string(recompiled.begin(), recompiled.end()), actual))
                return name + ": could not parse recompiled bytecode\n";

            std::string report;
            if (expected.size() != actual.size())
                report += "  function count: shipped " + std::to_string(expected.size()) + ", decompiled " + std::to_string(actual.size()) + "\n";

            const std::size_t common = (std::min)(expected.size(), actual.size());
            for (std::size_t i = 0; i < common; ++i)
            {
                const function_shape& want = expected[i];
                const function_shape& got = actual[i];
                if (want.codeCount == got.codeCount && want.childCount == got.childCount && want.constants == got.constants)
                    continue;

                report += "  function #" + std::to_string(i) + " (" + (i == 0 ? std::string("main chunk") : "line " + std::to_string(got.lineDefined)) + "):";
                if (want.codeCount != got.codeCount)
                    report += " instructions " + std::to_string(want.codeCount) + " -> " + std::to_string(got.codeCount) + ";";
                if (want.childCount != got.childCount)
                    report += " nested functions " + std::to_string(want.childCount) + " -> " + std::to_string(got.childCount) + ";";
                if (want.constants != got.constants)
                    report += " constants differ;";
                report += "\n";
            }

            if (report.empty())
            {
                matched = true;
                return name + ": OK\n";
            }
            return name + ": MISMATCH\n" + report;
        }

        static void __cdecl dumplua_command()
        {
            const auto scripts = collect_loaded_scripts();
            diag_log(__FUNCTION__ " found %zu loaded lua scripts\n", scripts.size());

            std::size_t written = 0;
            for (const auto& [name, bytecode] : scripts)
            {
                if (filesystem::write_file(std::string(dump_dir) + name, bytecode, false))
                    ++written;
                else
                    diag_log(__FUNCTION__ " failed to write '%s%s'\n", dump_dir, name.c_str());
            }
            diag_log(__FUNCTION__ " wrote %zu scripts to '%s', running luadec (the game will freeze until it finishes)...\n", written, dump_dir);

            if (!run_luadec())
            {
                diag_log(__FUNCTION__ " luadec failed; bytecode is still in '%s'\n", dump_dir);
                return;
            }

            if (!*reinterpret_cast<void**>(hks::live_vm_state_addr))
            {
                diag_log(__FUNCTION__ " UI VM not initialized, skipping verification\n");
                return;
            }

            std::string report;
            std::size_t matchedCount = 0;
            for (const auto& [name, bytecode] : scripts)
            {
                bool matched = false;
                report += verify_script(name, bytecode, matched);
                if (matched)
                    ++matchedCount;
            }

            filesystem::write_file(report_path, report, false);
            diag_log(__FUNCTION__ " verified %zu/%zu decompiled scripts match the shipped bytecode; details in '%s'\n",
                matchedCount, scripts.size(), report_path);
        }

        static std::uint8_t s_dumpLuaCommandNode[32];

        static void register_commands()
        {
            if (reinterpret_cast<cmd_find_command_fn>(cmd_find_command_addr)("dumplua"))
                return;
            reinterpret_cast<cmd_add_command_fn>(cmd_add_command_addr)("dumplua", reinterpret_cast<void*>(&dumplua_command), s_dumpLuaCommandNode);
        }
    }

    constexpr std::uintptr_t lui_initialized_addr = 0xEDB5B4;
    constexpr std::uintptr_t render_thread_sync_addr = 0x6E9880;
    constexpr std::uintptr_t enter_critical_section_addr = 0x751CC0;
    constexpr std::uintptr_t leave_critical_section_addr = 0x751D00;
    constexpr std::uintptr_t lui_close_vm_addr = 0x830350;
    constexpr std::uintptr_t lui_reset_menu_state_addr = 0x83BDF0;
    constexpr int lui_critical_section = 40;

    constexpr std::uintptr_t lui_main_arena_in_use_addr = 0x313F507;
    constexpr std::uintptr_t lui_extra_arena_in_use_addr = 0x313F52C;
    constexpr std::uintptr_t lui_state_518_addr = 0x313F518;

    constexpr std::uintptr_t lui_element_pool_addr = 0x3077B0C;
    constexpr std::size_t lui_element_pool_data_size = 1007616;
    constexpr std::uint16_t lui_element_pool_count = 0xC00;
    constexpr std::size_t lui_element_pool_tail_offset = 1013760;
    constexpr std::uint32_t lui_element_pool_tail_value = 201392128;

    constexpr std::uintptr_t lui_anim_pool_addr = 0x3077B10;
    constexpr std::size_t lui_anim_pool_data_size = 729600;
    constexpr std::uint16_t lui_anim_pool_count = 0xE40;
    constexpr std::size_t lui_anim_pool_tail_offset = 736896;
    constexpr std::uint32_t lui_anim_pool_tail_value = 239140864;

    using void_fn = void(__cdecl*)();
    using critical_section_fn = void(__cdecl*)(int index);

    static std::atomic<bool> s_luiRestartPending{ false };
    static std::uint8_t s_restartLuiCommandNode[32];

    static void reset_lui_pool(std::uintptr_t poolPointerAddr, std::size_t dataSize, std::uint16_t count, std::size_t tailOffset, std::uint32_t tailValue)
    {
        auto* const pool = *reinterpret_cast<std::uint8_t**>(poolPointerAddr);
        if (!pool)
            return;

        memset(pool, 0, dataSize);
        auto* const freeList = reinterpret_cast<std::uint16_t*>(pool + dataSize);
        for (std::uint16_t i = 0; i < count; ++i)
            freeList[i] = static_cast<std::uint16_t>(i + 1);
        *reinterpret_cast<std::uint32_t*>(pool + tailOffset) = tailValue;
    }

    static void restart_lui()
    {
        {
            std::lock_guard<std::mutex> lock(g_looseCacheMtx);
            g_looseCache.clear();
        }

        diag_log(__FUNCTION__ " restarting LUI: waiting for render thread\n");
        reinterpret_cast<void_fn>(render_thread_sync_addr)();
        reinterpret_cast<critical_section_fn>(enter_critical_section_addr)(lui_critical_section);

        diag_log(__FUNCTION__ " closing LUI VM\n");
        reinterpret_cast<void_fn>(lui_close_vm_addr)();
        *reinterpret_cast<volatile std::uint8_t*>(lui_main_arena_in_use_addr) = 0;
        *reinterpret_cast<volatile std::uint8_t*>(lui_extra_arena_in_use_addr) = 0;
        *reinterpret_cast<volatile std::uint32_t*>(lui_state_518_addr) = 0;
        reinterpret_cast<void_fn>(lui_reset_menu_state_addr)();

        diag_log(__FUNCTION__ " resetting LUI element pools\n");
        reset_lui_pool(lui_element_pool_addr, lui_element_pool_data_size, lui_element_pool_count, lui_element_pool_tail_offset, lui_element_pool_tail_value);
        reset_lui_pool(lui_anim_pool_addr, lui_anim_pool_data_size, lui_anim_pool_count, lui_anim_pool_tail_offset, lui_anim_pool_tail_value);

        diag_log(__FUNCTION__ " initializing LUI\n");
        reinterpret_cast<lui_init_fn>(lui_init_addr)(1);

        reinterpret_cast<critical_section_fn>(leave_critical_section_addr)(lui_critical_section);
        diag_log(__FUNCTION__ " LUI restarted\n");
    }

    static void request_lui_restart()
    {
        if (s_luiRestartPending.exchange(true))
            return;

        scheduler::once([]()
        {
            s_luiRestartPending.store(false);
            restart_lui();
        }, scheduler::pipeline::main, 0ms);
    }

    static void __cdecl restartlui_command()
    {
        request_lui_restart();
    }

    static void register_restartlui_command()
    {
        if (reinterpret_cast<script_dump::cmd_find_command_fn>(script_dump::cmd_find_command_addr)("restartlui"))
            return;
        reinterpret_cast<cmd_add_command_fn>(cmd_add_command_addr)("restartlui", reinterpret_cast<void*>(&restartlui_command), s_restartLuiCommandNode);
    }

    static void bind_material_functions(void* L);

    constexpr std::uintptr_t lui_require_addr = 0x832840;
    static utils::detour s_luiRequireDetour;
    char lui_require_hook(const char* module, void* L)
    {
        script_dump::register_commands();
        register_restartlui_command();
        if (L)
        {
            hks::bind_print_functions(L);
            bind_material_functions(L);
        }
        return s_luiRequireDetour.invoke<char>(module, L);
    }

    constexpr std::uintptr_t lui_report_error_addr = 0x830110;
    static utils::detour s_luiReportErrorDetour;
    int lui_report_error_hook(const char* context, void* L)
    {
        const char* message = nullptr;
        if (L)
        {
            std::uint8_t* const state = static_cast<std::uint8_t*>(L);
            const std::uint8_t* const top = *reinterpret_cast<std::uint8_t* const*>(state + hks::state_top_offset);
            const std::uint8_t* const base = *reinterpret_cast<std::uint8_t* const*>(state + hks::state_base_offset);
            if (top - hks::tvalue_size >= base)
                message = reinterpret_cast<hks::tolstring_fn>(hks::hks_tolstring_addr)(L, top - hks::tvalue_size, nullptr);
        }

        diag_log("LUI error (%s): %s\n", context ? context : "(no context)", message ? message : "(no message)");
        return s_luiReportErrorDetour.invoke<int>(context, L);
    }

    // Fallback compiler: vendored Lua 5.1 (lua-static, vendor/lua @ v5.1.1),
    // used only if the real Havok Script compiler above isn't available or
    // fails. Guaranteed-safe (fully isolated from the game's own state) but
    // not guaranteed byte-identical to Havok's own bytecode format, since
    // Havok Script is a commercial fork of Lua 5.1, not vanilla upstream.
    static std::vector<char> compile_lua_source_vendored(const std::string& chunkName, const std::string& source)
    {
        lua_State* L = luaL_newstate();
        if (!L)
        {
            diag_log(__FUNCTION__ " luaL_newstate failed\n");
            return {};
        }

        std::vector<char> bytecode;

        const int loadResult = luaL_loadbuffer(L, source.data(), source.size(), chunkName.c_str());
        if (loadResult != 0)
        {
            diag_log(__FUNCTION__ " syntax error compiling '%s': %s\n", chunkName.c_str(),
                lua_isstring(L, -1) ? lua_tostring(L, -1) : "(no message)");
            lua_close(L);
            return {};
        }

        const auto writer = [](lua_State*, const void* p, size_t sz, void* ud) -> int
        {
            auto* out = static_cast<std::vector<char>*>(ud);
            const auto* bytes = static_cast<const char*>(p);
            out->insert(out->end(), bytes, bytes + sz);
            return 0;
        };

        if (lua_dump(L, writer, &bytecode) != 0)
        {
            diag_log(__FUNCTION__ " lua_dump failed for '%s'\n", chunkName.c_str());
            lua_close(L);
            return {};
        }

        lua_close(L);
        return bytecode;
    }

    static std::vector<char> compile_lua_source(const std::string& chunkName, const std::string& source)
    {
        // RE-ENABLED (2026-09-24): the vendored-Lua-only fallback compiles
        // fine but its bytecode isn't Havok-Script-compatible -- confirmed
        // live (EXE_UI_ERROR 85680 loading a vendored-compiled
        // campaignmenu.lua). The crash that originally disabled hks::compile()
        // happened before the CEG-vs-early-injection conflict was diagnosed
        // and fixed (see t6sp-launcher); that crash occurred through CALLS
        // into existing game functions, not code patches, so it was never
        // actually a CEG issue -- worth a clean retest now that the
        // launcher no longer fights Steam's anti-tamper self-check.
        auto bytecode = hks::compile(chunkName, source);
        if (!bytecode.empty())
        {
            diag_log(__FUNCTION__ " compiled '%s' via the real Havok Script compiler\n", chunkName.c_str());
            return bytecode;
        }

        diag_log(__FUNCTION__ " hks compile unavailable/failed for '%s', falling back to vendored Lua 5.1\n", chunkName.c_str());
        return compile_lua_source_vendored(chunkName, source);
    }

    constexpr int material_asset_type = 6;
    constexpr std::uintptr_t db_get_xasset_name_addr = 0x571970;
    using db_get_xasset_name_fn = const char*(__cdecl*)(const void* asset);

    constexpr const char* emblem_list_name = "emblems";
    constexpr char material_list_separator = ';';
    constexpr const char* calling_card_prefix = "emblem_bg_";
    constexpr const char* emblem_prefix = "emblem_";
    constexpr const char* medal_emblem_prefix = "hud_medals_";

    static void collect_loaded_materials(std::vector<std::string>& callingCards, std::vector<std::string>& emblems)
    {
        const std::uint16_t* const buckets = reinterpret_cast<const std::uint16_t*>(script_dump::asset_hash_table_addr);
        const std::uint8_t* const entries = reinterpret_cast<const std::uint8_t*>(script_dump::asset_entries_addr);
        std::size_t visited = 0;

        reinterpret_cast<script_dump::sys_lock_fn>(script_dump::sys_lock_addr)(script_dump::db_hash_critical_section);
        for (std::size_t bucket = 0; bucket < script_dump::asset_hash_table_size && visited < script_dump::max_assets_visited; ++bucket)
        {
            for (std::uint16_t index = buckets[bucket]; index != 0 && visited < script_dump::max_assets_visited; ++visited)
            {
                const std::uint8_t* const entry = entries + static_cast<std::size_t>(index) * script_dump::asset_entry_size;
                index = *reinterpret_cast<const std::uint16_t*>(entry + script_dump::asset_entry_next_offset);

                if (*reinterpret_cast<const int*>(entry) != material_asset_type)
                    continue;
                if (!*reinterpret_cast<void* const*>(entry + script_dump::asset_entry_header_offset))
                    continue;

                const char* const materialName = reinterpret_cast<db_get_xasset_name_fn>(db_get_xasset_name_addr)(entry);
                if (!materialName || !*materialName)
                    continue;

                const std::string_view view(materialName);
                if (view.starts_with(calling_card_prefix))
                    callingCards.emplace_back(view);
                else if (view.starts_with(emblem_prefix) || view.starts_with(medal_emblem_prefix))
                    emblems.emplace_back(view);
            }
        }
        reinterpret_cast<script_dump::sys_lock_fn>(script_dump::sys_unlock_addr)(script_dump::db_hash_critical_section);

        for (auto* list : { &callingCards, &emblems })
        {
            std::sort(list->begin(), list->end());
            list->erase(std::unique(list->begin(), list->end()), list->end());
        }
    }

    static int __cdecl get_materials_native(void* L)
    {
        std::uint8_t* const state = static_cast<std::uint8_t*>(L);
        const std::uint8_t* const base = *reinterpret_cast<std::uint8_t* const*>(state + hks::state_base_offset);
        const std::uint8_t* const top = *reinterpret_cast<std::uint8_t* const*>(state + hks::state_top_offset);

        std::string listName;
        if (base < top)
        {
            const char* const text = reinterpret_cast<hks::tolstring_fn>(hks::hks_tolstring_addr)(L, base, nullptr);
            if (text)
                listName = text;
        }

        std::vector<std::string> callingCards;
        std::vector<std::string> emblems;
        collect_loaded_materials(callingCards, emblems);

        const std::vector<std::string>& list = listName == emblem_list_name ? emblems : callingCards;
        std::string joined;
        for (const auto& materialName : list)
        {
            if (!joined.empty())
                joined += material_list_separator;
            joined += materialName;
        }

        reinterpret_cast<hks::push_lstring_fn>(hks::push_lstring_addr)(L, joined.c_str(), joined.size());
        return 1;
    }

    static int __cdecl get_mods_native(void* L)
    {
        std::string joined;
        for (const std::string& name : mods::list_mods())
        {
            if (!joined.empty())
                joined += material_list_separator;
            joined += name;
        }

        reinterpret_cast<hks::push_lstring_fn>(hks::push_lstring_addr)(L, joined.c_str(), joined.size());
        return 1;
    }

    static int __cdecl get_active_mod_native(void* L)
    {
        const std::string& name = mods::active_mod_name();
        reinterpret_cast<hks::push_lstring_fn>(hks::push_lstring_addr)(L, name.c_str(), name.size());
        return 1;
    }

    constexpr char mod_info_separator = '\x1F';

    constexpr const char* mod_preview_material_name = "menu_mp_lobby_none_selected";
    constexpr const char* mod_preview_files[] = { "preview.png", "preview.jpg" };
    constexpr UINT max_mod_preview_dimension = 2048;
    constexpr std::size_t max_mod_preview_file_size = 32 * 1024 * 1024;
    constexpr std::size_t material_texture_count_offset = 0x54;
    constexpr std::size_t material_texture_table_offset = 0x60;
    constexpr std::size_t material_texture_def_size = 16;
    constexpr std::size_t material_texture_def_semantic_offset = 7;
    constexpr std::size_t material_texture_def_image_offset = 0xC;
    constexpr std::uint8_t color_map_semantic = 2;

    struct GfxImage
    {
        ID3D11ShaderResourceView* basemap;
    };

    struct mod_preview_state
    {
        GfxImage* image = nullptr;
        ID3D11ShaderResourceView* original = nullptr;
        std::unordered_map<std::string, ID3D11ShaderResourceView*> cache;
    };

    static mod_preview_state s_modPreview;

    static const std::uint8_t* find_loaded_material(const char* name)
    {
        const std::uint16_t* const buckets = reinterpret_cast<const std::uint16_t*>(script_dump::asset_hash_table_addr);
        const std::uint8_t* const entries = reinterpret_cast<const std::uint8_t*>(script_dump::asset_entries_addr);
        const std::uint8_t* material = nullptr;
        std::size_t visited = 0;

        reinterpret_cast<script_dump::sys_lock_fn>(script_dump::sys_lock_addr)(script_dump::db_hash_critical_section);
        for (std::size_t bucket = 0; bucket < script_dump::asset_hash_table_size && visited < script_dump::max_assets_visited && !material; ++bucket)
        {
            for (std::uint16_t index = buckets[bucket]; index != 0 && visited < script_dump::max_assets_visited; ++visited)
            {
                const std::uint8_t* const entry = entries + static_cast<std::size_t>(index) * script_dump::asset_entry_size;
                index = *reinterpret_cast<const std::uint16_t*>(entry + script_dump::asset_entry_next_offset);
                if (*reinterpret_cast<const int*>(entry) != material_asset_type)
                    continue;
                const std::uint8_t* const header = *reinterpret_cast<const std::uint8_t* const*>(entry + script_dump::asset_entry_header_offset);
                if (!header)
                    continue;
                const char* const materialName = reinterpret_cast<db_get_xasset_name_fn>(db_get_xasset_name_addr)(entry);
                if (materialName && _stricmp(materialName, name) == 0)
                {
                    material = header;
                    break;
                }
            }
        }
        reinterpret_cast<script_dump::sys_lock_fn>(script_dump::sys_unlock_addr)(script_dump::db_hash_critical_section);
        return material;
    }

    static GfxImage* find_color_map_image(const std::uint8_t* material)
    {
        const std::uint8_t textureCount = material[material_texture_count_offset];
        const std::uint8_t* const textures = *reinterpret_cast<const std::uint8_t* const*>(material + material_texture_table_offset);
        if (textureCount == 0 || !textures)
            return nullptr;

        for (std::uint8_t i = 0; i < textureCount; ++i)
        {
            const std::uint8_t* const texture = textures + i * material_texture_def_size;
            if (texture[material_texture_def_semantic_offset] == color_map_semantic)
                return *reinterpret_cast<GfxImage* const*>(texture + material_texture_def_image_offset);
        }
        return *reinterpret_cast<GfxImage* const*>(textures + material_texture_def_image_offset);
    }

    static bool decode_preview(const std::wstring& path, std::vector<std::uint8_t>& pixels, UINT& width, UINT& height)
    {
        IWICImagingFactory* factory = nullptr;
        IWICBitmapDecoder* decoder = nullptr;
        IWICBitmapFrameDecode* frame = nullptr;
        IWICFormatConverter* converter = nullptr;
        bool ok = SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory)))
            && SUCCEEDED(factory->CreateDecoderFromFilename(path.c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &decoder))
            && SUCCEEDED(decoder->GetFrame(0, &frame))
            && SUCCEEDED(frame->GetSize(&width, &height))
            && width > 0 && height > 0 && width <= max_mod_preview_dimension && height <= max_mod_preview_dimension
            && SUCCEEDED(factory->CreateFormatConverter(&converter))
            && SUCCEEDED(converter->Initialize(frame, GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom));
        if (ok)
        {
            pixels.resize(static_cast<std::size_t>(width) * height * 4);
            ok = SUCCEEDED(converter->CopyPixels(nullptr, width * 4, static_cast<UINT>(pixels.size()), pixels.data()));
        }

        if (converter)
            converter->Release();
        if (frame)
            frame->Release();
        if (decoder)
            decoder->Release();
        if (factory)
            factory->Release();
        return ok;
    }

    static ID3D11ShaderResourceView* create_preview_texture(ID3D11ShaderResourceView* reference, const std::vector<std::uint8_t>& pixels, UINT width, UINT height)
    {
        ID3D11Device* device = nullptr;
        reference->GetDevice(&device);
        if (!device)
            return nullptr;

        D3D11_TEXTURE2D_DESC desc{};
        desc.Width = width;
        desc.Height = height;
        desc.MipLevels = 1;
        desc.ArraySize = 1;
        desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        desc.SampleDesc.Count = 1;
        desc.Usage = D3D11_USAGE_IMMUTABLE;
        desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

        D3D11_SUBRESOURCE_DATA data{};
        data.pSysMem = pixels.data();
        data.SysMemPitch = width * 4;

        ID3D11Texture2D* texture = nullptr;
        ID3D11ShaderResourceView* view = nullptr;
        if (SUCCEEDED(device->CreateTexture2D(&desc, &data, &texture)))
        {
            device->CreateShaderResourceView(texture, nullptr, &view);
            texture->Release();
        }
        device->Release();
        return view;
    }

    static ID3D11ShaderResourceView* load_mod_preview(const std::string& folder, ID3D11ShaderResourceView* reference)
    {
        if (const auto it = s_modPreview.cache.find(folder); it != s_modPreview.cache.end())
            return it->second;

        ID3D11ShaderResourceView* view = nullptr;
        const mods::mod_info info = mods::get_mod_info(folder);
        if (!info.name.empty())
        {
            for (const char* file : mod_preview_files)
            {
                const std::string path = "mods/" + folder + "/" + file;
                if (!filesystem::file_exists(path) || filesystem::file_size(path) > max_mod_preview_file_size)
                    continue;

                const HRESULT comResult = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
                std::vector<std::uint8_t> pixels;
                UINT width = 0;
                UINT height = 0;
                const int wideLength = MultiByteToWideChar(CP_ACP, 0, path.c_str(), -1, nullptr, 0);
                std::wstring widePath(wideLength > 0 ? static_cast<std::size_t>(wideLength) : 0, L'\0');
                if (wideLength > 0 && MultiByteToWideChar(CP_ACP, 0, path.c_str(), -1, widePath.data(), wideLength) > 0
                    && decode_preview(widePath.c_str(), pixels, width, height))
                    view = create_preview_texture(reference, pixels, width, height);
                if (SUCCEEDED(comResult))
                    CoUninitialize();

                if (view)
                    break;
                diag_log(__FUNCTION__ " failed to load '%s'\n", path.c_str());
            }
        }

        s_modPreview.cache.emplace(folder, view);
        return view;
    }

    static bool set_mod_preview(const std::string& folder)
    {
        const std::uint8_t* const material = find_loaded_material(mod_preview_material_name);
        GfxImage* const image = material ? find_color_map_image(material) : nullptr;
        if (!image)
        {
            s_modPreview.image = nullptr;
            s_modPreview.original = nullptr;
            return false;
        }

        if (image != s_modPreview.image)
        {
            s_modPreview.image = image;
            s_modPreview.original = image->basemap;
        }
        if (!s_modPreview.original)
            return false;

        ID3D11ShaderResourceView* const view = folder.empty() ? nullptr : load_mod_preview(folder, s_modPreview.original);
        image->basemap = view ? view : s_modPreview.original;
        return view != nullptr;
    }

    static int __cdecl set_mod_preview_native(void* L)
    {
        std::uint8_t* const state = static_cast<std::uint8_t*>(L);
        const std::uint8_t* const base = *reinterpret_cast<std::uint8_t* const*>(state + hks::state_base_offset);
        const std::uint8_t* const top = *reinterpret_cast<std::uint8_t* const*>(state + hks::state_top_offset);

        std::string folder;
        if (base < top)
        {
            const char* const text = reinterpret_cast<hks::tolstring_fn>(hks::hks_tolstring_addr)(L, base, nullptr);
            if (text)
                folder = text;
        }

        const char* const result = set_mod_preview(folder) ? "1" : "0";
        reinterpret_cast<hks::push_lstring_fn>(hks::push_lstring_addr)(L, result, 1);
        return 1;
    }

    static int __cdecl get_mod_info_native(void* L)
    {
        std::uint8_t* const state = static_cast<std::uint8_t*>(L);
        const std::uint8_t* const base = *reinterpret_cast<std::uint8_t* const*>(state + hks::state_base_offset);
        const std::uint8_t* const top = *reinterpret_cast<std::uint8_t* const*>(state + hks::state_top_offset);

        std::string folder;
        if (base < top)
        {
            const char* const text = reinterpret_cast<hks::tolstring_fn>(hks::hks_tolstring_addr)(L, base, nullptr);
            if (text)
                folder = text;
        }

        const mods::mod_info info = mods::get_mod_info(folder);
        const std::string joined = info.name + mod_info_separator + info.version + mod_info_separator + info.description + mod_info_separator + info.changelog;
        reinterpret_cast<hks::push_lstring_fn>(hks::push_lstring_addr)(L, joined.c_str(), joined.size());
        return 1;
    }

    static int __cdecl restart_game_native(void* L)
    {
        const char* const result = mods::restart_game() ? "1" : "0";
        reinterpret_cast<hks::push_lstring_fn>(hks::push_lstring_addr)(L, result, 1);
        return 1;
    }

    static void bind_material_functions(void* L)
    {
        reinterpret_cast<hks::push_cclosure_fn>(hks::push_cclosure_addr)(L, &get_materials_native, 0, "(t6sp_GetMaterials)", 0);
        reinterpret_cast<hks::set_field_fn>(hks::set_field_addr)(L, hks::globals_index, "ReduxGetMaterials");
        reinterpret_cast<hks::push_cclosure_fn>(hks::push_cclosure_addr)(L, &get_mods_native, 0, "(t6sp_GetMods)", 0);
        reinterpret_cast<hks::set_field_fn>(hks::set_field_addr)(L, hks::globals_index, "ReduxGetMods");
        reinterpret_cast<hks::push_cclosure_fn>(hks::push_cclosure_addr)(L, &get_active_mod_native, 0, "(t6sp_GetActiveMod)", 0);
        reinterpret_cast<hks::set_field_fn>(hks::set_field_addr)(L, hks::globals_index, "ReduxGetActiveMod");
        reinterpret_cast<hks::push_cclosure_fn>(hks::push_cclosure_addr)(L, &restart_game_native, 0, "(t6sp_RestartGame)", 0);
        reinterpret_cast<hks::set_field_fn>(hks::set_field_addr)(L, hks::globals_index, "ReduxRestartGame");
        reinterpret_cast<hks::push_cclosure_fn>(hks::push_cclosure_addr)(L, &get_mod_info_native, 0, "(t6sp_GetModInfo)", 0);
        reinterpret_cast<hks::set_field_fn>(hks::set_field_addr)(L, hks::globals_index, "ReduxGetModInfo");
        reinterpret_cast<hks::push_cclosure_fn>(hks::push_cclosure_addr)(L, &set_mod_preview_native, 0, "(t6sp_SetModPreview)", 0);
        reinterpret_cast<hks::set_field_fn>(hks::set_field_addr)(L, hks::globals_index, "ReduxSetModPreview");
    }

    void* asset_find_hook(int assetType, const char* name, char wait, int timeoutMs)
    {
        XAssetHeader header = s_assetFindDetour.invoke<XAssetHeader>(assetType, name, wait, timeoutMs);

        //if (assetType == lua_asset_type)
        //    dump_script(name, header.rawfile);

        if (assetType == lua_asset_type)
        {
            std::string loosePath = std::string(script_root) + name;
            if (!mods::active_mod_root().empty())
            {
                const std::string modPath = mods::active_mod_root() + "ui_scripts/" + name;
                if (filesystem::file_exists(modPath))
                    loosePath = modPath;
            }

            // Confirmed via sub_58D580's own decompile that this asset-find
            // entry point is called under the engine's own critical section
            // (sub_751CC0(67)/sub_751D00(67) bracket its cache lookup) --
            // i.e. it can be reached from more than one thread. g_looseCache
            // is a plain, unsynchronized std::unordered_map, so it stays
            // behind this mutex. Lua (type 41) loads specifically arrive via
            // sub_83BE60, whose only callers are Havok Script's own
            // loadfile/require paths (sub_886630, sub_8878B0), so
            // compile_lua_source() runs nested inside a UI VM call on the
            // VM's own thread -- the same re-entrancy loadstring uses.
            //
            // The ActorCmd_BeginPrediction access violation once blamed on a
            // race here is now attributed to hks::compile() emitting
            // byte-swapped bytecode: hks_dump swaps whenever
            // global+0x304 == 1, which is the live UI VM's default
            // (sub_86EB00 -> sub_876AB0), and the loader accepts swapped
            // bytecode in this VM's mode instead of rejecting it.
            // Unconfirmed in-game until campaignmenu.lua loads cleanly.
            std::lock_guard<std::mutex> lock(g_looseCacheMtx);

            bool freshlyCompiled = false;
            auto it = g_looseCache.find(name);
            if (it == g_looseCache.end())
            {
                if (!filesystem::file_exists(loosePath))
                    return header.data;

                std::string source;
                if (!filesystem::read_file(loosePath, &source))
                {
                    diag_log(__FUNCTION__ " found %s but failed to read it\n", loosePath.c_str());
                    return header.data;
                }


                auto bytecode = compile_lua_source(loosePath, source);
                if (bytecode.empty())
                {
                    diag_log(__FUNCTION__ " compile failed for '%s', leaving packaged version in place\n", loosePath.c_str());
                    return header.data;
                }

                it = g_looseCache.emplace(name, std::move(bytecode)).first;
                freshlyCompiled = true;
                diag_log(__FUNCTION__ " compiled loose UI script '%s' (%zu bytes source -> %zu bytes bytecode)\n",
                    loosePath.c_str(), source.size(), it->second.size());
            }

            // Verified via a live raw-memory dump (2026-09-24) that this
            // header sits in a 24-byte-stride pool array (two other
            // consecutive assets' headers landed exactly 24 bytes apart,
            // with one's trailing bytes exactly matching the next one's
            // name/len) -- confirming {name,len,buffer} at offsets 0/4/8 is
            // correct. The real, persistent bug was handing the engine a
            // pointer into g_looseCache's OWN std::vector buffer (this
            // DLL's private CRT heap) as long-lived, engine-owned memory --
            // if the engine ever frees/reallocates rawfile->buffer (asset
            // eviction, menu reload, level transition), that's a
            // cross-heap free, corrupting heap metadata that only crashed
            // later, in unrelated code (matches gsc_loader.cpp's asset_find_hook,
            // which already mallocs a FRESH copy on every single serve --
            // even for an already-cached script -- for exactly this reason).
            if (header.rawfile == nullptr)
            {
                auto [entry, inserted] = g_looseRawFiles.try_emplace(name);
                if (inserted || freshlyCompiled)
                {
                    char* buffer = static_cast<char*>(malloc(it->second.size()));
                    if (!buffer)
                    {
                        diag_log(__FUNCTION__ " failed to allocate %zu bytes for new UI script '%s'\n", it->second.size(), name);
                        if (inserted)
                        {
                            g_looseRawFiles.erase(entry);
                            return header.data;
                        }
                        return &entry->second;
                    }
                    memcpy(buffer, it->second.data(), it->second.size());

                    entry->second.name = entry->first.c_str();
                    entry->second.len = static_cast<int>(it->second.size());
                    entry->second.buffer = buffer;
                    diag_log(__FUNCTION__ " serving new UI script '%s' (not in any fastfile)\n", name);
                }
                return &entry->second;
            }

            void* alloc = malloc(it->second.size());
            memcpy(alloc, it->second.data(), it->second.size());

            RawFile* rawfile = header.rawfile;
            g_originalRawFiles.try_emplace(name, *rawfile);
            rawfile->len = static_cast<int>(it->second.size());
            rawfile->buffer = static_cast<char*>(alloc);
            return rawfile;
        }

        return header.data;
    }

    constexpr std::uintptr_t r_end_frame_addr = 0x4168F0;
    static utils::detour s_endFrameDetour;
    void r_end_frame_hook()
    {
        scheduler::execute(scheduler::pipeline::renderer);
        s_endFrameDetour.invoke<void>();
    }


    class component final : public component_interface
    {
    public:
        void pre_startup() override
        {
            const bool assetFindOk = s_assetFindDetour.attach(reinterpret_cast<void*>(asset_find_addr), reinterpret_cast<void*>(&asset_find_hook));
            diag_log(__FUNCTION__ " asset_find hook (0x58D580) attach returned %s\n", assetFindOk ? "true" : "false");

            const bool endFrameOk = s_endFrameDetour.attach(reinterpret_cast<void*>(r_end_frame_addr), reinterpret_cast<void*>(&r_end_frame_hook));
            diag_log(__FUNCTION__ " r_end_frame hook (0x4168F0) attach returned %s\n", endFrameOk ? "true" : "false");

            const bool luiRequireOk = s_luiRequireDetour.attach(reinterpret_cast<void*>(lui_require_addr), reinterpret_cast<void*>(&lui_require_hook));
            diag_log(__FUNCTION__ " lui_require hook (0x832840) attach returned %s\n", luiRequireOk ? "true" : "false");

            const bool luiReportErrorOk = s_luiReportErrorDetour.attach(reinterpret_cast<void*>(lui_report_error_addr), reinterpret_cast<void*>(&lui_report_error_hook));
            diag_log(__FUNCTION__ " lui_report_error hook (0x830110) attach returned %s\n", luiReportErrorOk ? "true" : "false");
        }

        void post_startup() override
        {
            scheduler::once([]()
            {
                register_restartlui_command();

                bool overridesApplied = false;
                {
                    std::lock_guard<std::mutex> lock(g_looseCacheMtx);
                    overridesApplied = !g_looseCache.empty();
                }

                if (*reinterpret_cast<const volatile int*>(lui_initialized_addr) != 0 && !overridesApplied)
                {
                    diag_log(__FUNCTION__ " injected after LUI was initialized, restarting LUI to apply UI scripts\n");
                    request_lui_restart();
                }
            }, scheduler::pipeline::main, 0ms);

            scheduler::once([]()
            {
                const std::string luadecPath = extract_luadec();
                diag_log(__FUNCTION__ " luadec.exe ready at '%s'\n", luadecPath.empty() ? "(extraction failed)" : luadecPath.c_str());
            }, scheduler::pipeline::async, 0ms);
        }

        void pre_shutdown() override
        {
            s_assetFindDetour.detach();
            s_endFrameDetour.detach();
            s_luiRequireDetour.detach();
            s_luiReportErrorDetour.detach();
        }
    };
}

REGISTER_COMPONENT(ui_scripting::component)
