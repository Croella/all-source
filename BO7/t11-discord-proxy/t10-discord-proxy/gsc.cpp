#include "pch.h"
#include "gsc.h"
#include "activity.h"
#include "builtins.h"
#include "dvar_limits.h"
#include "dvar_names.h"
#include "game.h"
#include "hud_text.h"
#include "lobby.h"
#include "lua_log.h"
#include "images.h"
#include "lui.h"
#include "lui_menu.h"
#include "patch.h"
#include "game_print.h"
#include "pmove.h"
#include "progression.h"
#include "textdump.h"

#include <cctype>
#include <cstdio>
#include <cstring>
#include <vector>

// Custom GSC loading for BO7 build 29269900, ported from version_dll_source/gsc.c (itself ported from cengine).
// Every RVA below belongs to that build; each hook checks its target's bytes first and is skipped on a mismatch.
// The nengine_* builtins live in builtins.cpp, hud_text.cpp and store.cpp.

namespace
{
    // ScrLinker_Finalize(linker): sorts the linked entries. The server/client end-of-load functions (0xa54f210,
    // 0xa54f442) tail-call it after the main scripts and the forced includes (0xa54cae0) are linked, so this is
    // the post-link point cengine uses.
    constexpr uintptr_t rva_linker_finalize = 0xa54e830;
    // ScrLinker_Link(linker, name, errors_fatal) -> <0 on failure; does DB_FindXAssetHeader(0x40, name).
    constexpr uintptr_t rva_linker_link = 0xa54c9b0;
    // DB_FindXAssetHeader inner impl (out, type, name, 0, a4) -> out; the outer wrapper is hooked by saturn.
    constexpr uintptr_t rva_db_find_impl = 0x3a516e0;
    constexpr uintptr_t rva_db_find = 0x3a516b0;
    // Script memory: pages << 16 is its size (getters 0x3a5a010 / 0x3a5a030).
    constexpr uintptr_t rva_scrmem_pages = 0xe6925d0;
    constexpr uintptr_t rva_scrmem_base = 0xe6925d8;
    // Server script context pointer; linker = (ctx[0x4ae50] ?: ctx) + 0x4ada8. Measured in-game: the zombies
    // load finalizes only this context's linker; 0xdbcd048 is the other VM.
    constexpr uintptr_t rva_server_ctx = 0xdbcd040;
    // The highest address any of the script code touches (the builtin API, builtins.cpp).
    constexpr uintptr_t rva_highest = 0x136a9ac0;

    constexpr uint32_t asset_gscobj = 0x40;
    constexpr uint32_t asset_luafile = 0x47; // asset type names at 0xb6754c0: [0x40] "gscobj", [0x47] "luafile"
    constexpr uint64_t gsc_magic = 0x00000A0D4353471AULL;
    constexpr uint64_t hash_mask = 0x7FFFFFFFFFFFFFFFULL;
    constexpr size_t region_size = 0x400000;
    constexpr int max_customs = 64;

    constexpr uint8_t expect_db_find[] = {0x48, 0x89, 0x5C, 0x24, 0x08, 0x55};  // mov [rsp+8],rbx; push rbp
    constexpr uint8_t expect_finalize[] = {0x40, 0x53, 0x48, 0x83, 0xEC, 0x20}; // push rbx; sub rsp,20h

    // GSC object layout (acts GscObj24 / IW24GSCExport2 / IW23GSCImport).
#pragma pack(push, 1)
    struct GscObj
    {
        uint64_t magic, name;
        uint16_t unk10, animtree_use_count, animtree_count, devblock_string_count, export_count, fixup_count, unk1C,
            imports_count, includes_count, string_count;
        uint32_t checksum, unk28, animtree_use_offset, animtree_offset, cseg_offset, cseg_size, devblock_string_offset,
            export_offset, fixup_offset, size1, import_table, include_table, string_table;
    };
    struct GscExport
    {
        uint64_t name, name_space, file_name_space;
        uint32_t checksum, address;
        uint8_t param_count, flags;
        uint8_t pad[6];
    };
    struct GscImport
    {
        uint64_t name, name_space;
        uint16_t num_address;
        uint8_t param_count, flags;
        uint32_t pad;
    };
#pragma pack(pop)
    static_assert(sizeof(GscObj) == 0x58);
    static_assert(sizeof(GscExport) == 0x28);
    static_assert(sizeof(GscImport) == 0x18);

    struct GscObjAsset
    {
        uint64_t name;
        uint32_t len;
        uint32_t pad;
        GscObj* buffer;
    };
    struct LinkerEntry
    {
        const GscObj* obj;
        uint32_t references, generation;
    };

    struct Custom
    {
        GscObjAsset asset;
        char file[64];
    };

    using db_find_impl_t = void** (*)(void*, uint32_t, uint64_t, uint64_t, uint64_t);
    using db_find_t = GscObjAsset* (*)(uint32_t, uint64_t, uint32_t);
    using finalize_t = void (*)(void*);
    using linker_link_t = int (*)(void*, uint64_t, char);

    Custom g_customs[max_customs];
    int g_ncustom = 0;
    unsigned char* g_region = nullptr;
    unsigned char* g_cursor = nullptr;
    // The custom region's bounds, read by the local store fix's stub.
    struct
    {
        uintptr_t lo, hi;
    } g_custom_code = {};

    db_find_impl_t g_db_find_impl = nullptr;
    finalize_t g_finalize = nullptr;

    // ---------- custom script region: the tail of script memory ----------

    bool ensure_region()
    {
        if (g_region)
            return true;

        const uint64_t base = *reinterpret_cast<uint64_t*>(game::base + rva_scrmem_base);
        const uint64_t size = static_cast<uint64_t>(*reinterpret_cast<uint32_t*>(game::base + rva_scrmem_pages)) << 16;
        if (!base || !size)
        {
            logger::write("gsc: script memory not initialized (base=%llx size=%llx)", base, size);
            return false;
        }

        // Only take the tail if nothing (game or saturn) has committed it.
        unsigned char* const r = reinterpret_cast<unsigned char*>(base + size - region_size);
        for (unsigned char* p = r; p < r + region_size;)
        {
            MEMORY_BASIC_INFORMATION mbi{};
            if (!VirtualQuery(p, &mbi, sizeof(mbi)))
                return false;
            if (mbi.State != MEM_RESERVE)
            {
                logger::write("gsc: script memory tail %p in use (state %lx), custom scripts disabled", p, mbi.State);
                return false;
            }
            p = static_cast<unsigned char*>(mbi.BaseAddress) + mbi.RegionSize;
        }

        if (!VirtualAlloc(r, region_size, MEM_COMMIT, PAGE_READWRITE))
        {
            logger::write("gsc: commit %p failed %lu", r, GetLastError());
            return false;
        }
        g_region = g_cursor = r;
        g_custom_code.hi = reinterpret_cast<uintptr_t>(r + region_size);
        g_custom_code.lo = reinterpret_cast<uintptr_t>(r);
        logger::write("gsc: script memory %llx size %llx, custom region %p", base, size, r);
        return true;
    }

    void place(const std::vector<char>& data, const char* file)
    {
        const size_t n = data.size();
        if (n < sizeof(GscObj) || *reinterpret_cast<const uint64_t*>(data.data()) != gsc_magic)
        {
            logger::write("gsc: %s is not a BO7 gscc", file);
            return;
        }
        if (g_ncustom >= max_customs)
            return;

        g_cursor = reinterpret_cast<unsigned char*>((reinterpret_cast<uintptr_t>(g_cursor) + 7) & ~uintptr_t{7});
        if (g_cursor + n > g_region + region_size)
        {
            logger::write("gsc: %s does not fit", file);
            return;
        }
        memcpy(g_cursor, data.data(), n);

        Custom& c = g_customs[g_ncustom++];
        c.asset.name = reinterpret_cast<const GscObj*>(g_cursor)->name;
        c.asset.len = static_cast<uint32_t>(n);
        c.asset.buffer = reinterpret_cast<GscObj*>(g_cursor);
        snprintf(c.file, sizeof(c.file), "%s", file);
        logger::write("gsc: %s -> %016llx placed (%zu bytes @ %p)", file, c.asset.name, n, g_cursor);
        g_cursor += n;
    }

    bool read_file(const char* path, std::vector<char>& out)
    {
        FILE* f = nullptr;
        if (fopen_s(&f, path, "rb") != 0 || !f)
            return false;
        fseek(f, 0, SEEK_END);
        const long size = ftell(f);
        fseek(f, 0, SEEK_SET);
        out.resize(size > 0 ? size : 0);
        out.resize(fread(out.data(), 1, out.size(), f));
        fclose(f);
        return true;
    }

    // a is newer than b, or b is missing
    bool newer(const char* a, const char* b)
    {
        WIN32_FILE_ATTRIBUTE_DATA fa, fb;
        if (!GetFileAttributesExA(b, GetFileExInfoStandard, &fb))
            return true;
        if (!GetFileAttributesExA(a, GetFileExInfoStandard, &fa))
            return false;
        return CompareFileTime(&fa.ftLastWriteTime, &fb.ftLastWriteTime) > 0;
    }

    bool compile(const char* src, const char* out_noext, const char* stem)
    {
        char tools[MAX_PATH], exe[MAX_PATH], cmd[2048];
        snprintf(tools, sizeof(tools), "%s\\%s", game::dir, gsc::acts_dir);
        snprintf(exe, sizeof(exe), "%s\\acts.exe", tools);
        if (GetFileAttributesA(exe) == INVALID_FILE_ATTRIBUTES)
        {
            logger::write("gsc: %s missing, cannot compile %s.gsc", exe, stem);
            return false;
        }
        snprintf(cmd, sizeof(cmd), "\"%s\" gscc \"%s\" -o \"%s\" -g bo7 --name \"custom_scripts/%s.gsc\"", exe, src, out_noext, stem);

        SECURITY_ATTRIBUTES sa{sizeof(sa), nullptr, TRUE};
        HANDLE rd, wr;
        if (!CreatePipe(&rd, &wr, &sa, 0))
            return false;
        SetHandleInformation(rd, HANDLE_FLAG_INHERIT, 0);

        STARTUPINFOA si{sizeof(si)};
        si.dwFlags = STARTF_USESTDHANDLES;
        si.hStdOutput = wr;
        si.hStdError = wr;
        PROCESS_INFORMATION pi{};
        if (!CreateProcessA(nullptr, cmd, nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr, tools, &si, &pi))
        {
            CloseHandle(rd);
            CloseHandle(wr);
            logger::write("gsc: acts launch failed %lu", GetLastError());
            return false;
        }
        CloseHandle(wr);

        static char output[16384];
        size_t used = 0;
        char buf[4096];
        DWORD got;
        while (ReadFile(rd, buf, sizeof(buf), &got, nullptr) && got)
        {
            if (used + got < sizeof(output) - 1)
            {
                memcpy(output + used, buf, got);
                used += got;
            }
        }
        output[used] = 0;
        CloseHandle(rd);

        DWORD code = 1;
        if (WaitForSingleObject(pi.hProcess, 60000) == WAIT_TIMEOUT)
            TerminateProcess(pi.hProcess, 1);
        else
            GetExitCodeProcess(pi.hProcess, &code);
        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);

        char* next = nullptr;
        for (char* line = strtok_s(output, "\r\n", &next); line; line = strtok_s(nullptr, "\r\n", &next))
        {
            if (!strstr(line, "Atian tools") && !strstr(line, "updater"))
                logger::write("acts: %s", line);
        }
        return code == 0;
    }

    void load_scripts()
    {
        g_ncustom = 0;
        g_cursor = g_region;
        if (!ensure_region())
            return;

        char dir[MAX_PATH], comp[MAX_PATH], pattern[MAX_PATH];
        snprintf(dir, sizeof(dir), "%s\\%s", game::dir, gsc::scripts_dir);
        snprintf(comp, sizeof(comp), "%s\\compiled", dir);
        if (GetFileAttributesA(dir) == INVALID_FILE_ATTRIBUTES)
            return;
        CreateDirectoryA(comp, nullptr);

        WIN32_FIND_DATAA fd;
        snprintf(pattern, sizeof(pattern), "%s\\*", dir);
        HANDLE h = FindFirstFileA(pattern, &fd);
        if (h == INVALID_HANDLE_VALUE)
            return;

        std::vector<char> data;
        do
        {
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
                continue;
            if (!strncmp(fd.cFileName, "_nocomp_", 8))
                continue;
            const char* ext = strrchr(fd.cFileName, '.');
            if (!ext)
                continue;

            char stem[MAX_PATH];
            snprintf(stem, sizeof(stem), "%.*s", static_cast<int>(ext - fd.cFileName), fd.cFileName);
            for (char* q = stem; *q; q++)
                *q = static_cast<char>(tolower(static_cast<unsigned char>(*q)));
            char path[MAX_PATH];
            snprintf(path, sizeof(path), "%s\\%s", dir, fd.cFileName);

            if (!_stricmp(ext, ".gscc"))
            {
                if (read_file(path, data))
                    place(data, fd.cFileName);
            }
            else if (!_stricmp(ext, ".gsc"))
            {
                char pre[MAX_PATH];
                snprintf(pre, sizeof(pre), "%s\\%s.gscc", dir, stem);
                if (GetFileAttributesA(pre) != INVALID_FILE_ATTRIBUTES)
                {
                    logger::write("gsc: %s.gsc skipped, precompiled %s.gscc present", stem, stem);
                    continue;
                }

                char out_noext[MAX_PATH], cache[MAX_PATH];
                snprintf(out_noext, sizeof(out_noext), "%s\\%s", comp, stem);
                snprintf(cache, sizeof(cache), "%s.gscc", out_noext);
                if (newer(path, cache))
                {
                    logger::write("gsc: compiling %s.gsc", stem);
                    if (!compile(path, out_noext, stem))
                    {
                        logger::write("gsc: compile FAILED for %s.gsc", stem);
                        DeleteFileA(cache);
                        continue;
                    }
                }
                if (read_file(cache, data))
                    place(data, fd.cFileName);
            }
        } while (FindNextFileA(h, &fd));
        FindClose(h);
    }

    // ---------- asset lookup: serve the custom gscobjs ----------

    void** hooked_db_find_impl(void* out, uint32_t type, uint64_t name, uint64_t r9, uint64_t a5)
    {
        void** r = g_db_find_impl(out, type, name, r9, a5);
        if (type == asset_gscobj)
        {
            for (int i = 0; i < g_ncustom; i++)
            {
                if ((g_customs[i].asset.name & hash_mask) == (name & hash_mask))
                {
                    r[0] = &g_customs[i].asset;
                    break;
                }
            }
        }
        else if (type == asset_luafile)
        {
            if (void* asset = lui::find(name & hash_mask))
                r[0] = asset;
        }
        return r;
    }

    const GscObj* find_obj(uint64_t name)
    {
        GscObjAsset* a = reinterpret_cast<db_find_t>(game::base + rva_db_find)(asset_gscobj, name & hash_mask, 0);
        return a ? a->buffer : nullptr;
    }

    // ---------- import verification (cengine verify_gsc_imports) ----------

    bool obj_exports(const GscObj* o, const GscImport* im)
    {
        const GscExport* ex = reinterpret_cast<const GscExport*>(reinterpret_cast<const unsigned char*>(o) + o->export_offset);
        const bool full_ns = (im->flags & 0x20) != 0;
        const bool method = (im->flags & 0xF) == 5;
        for (int i = 0; i < o->export_count; i++)
        {
            if (ex[i].name != im->name)
                continue;
            if ((full_ns ? ex[i].file_name_space : ex[i].name_space) != im->name_space)
                continue;
            if (method || ex[i].param_count >= im->param_count || (ex[i].flags & 0x40))
                return true;
        }
        return false;
    }

    bool verify(const Custom& c)
    {
        const GscObj* o = c.asset.buffer;
        const unsigned char* base = reinterpret_cast<const unsigned char*>(o);
        const unsigned char* end = base + c.asset.len;

        const uint64_t* inc = reinterpret_cast<const uint64_t*>(base + o->include_table);
        const GscObj* includes[64];
        int ni = 0;
        for (int i = 0; i < o->includes_count && ni < 64; i++)
        {
            const GscObj* d = find_obj(inc[i]);
            if (!d)
            {
                logger::write("gsc: %s include %016llx missing", c.file, inc[i]);
                return false;
            }
            includes[ni++] = d;
        }

        const unsigned char* p = base + o->import_table;
        int bad = 0;
        for (int i = 0; i < o->imports_count; i++)
        {
            if (p + sizeof(GscImport) > end)
            {
                bad++;
                break;
            }
            const GscImport* im = reinterpret_cast<const GscImport*>(p);
            p += sizeof(GscImport) + im->num_address * 4;
            if (im->flags & 0x10)
                continue;

            const int kind = im->flags & 0xF;
            if (kind >= 8 && kind <= 0xB)
            {
                if (!builtins::api_has(im->name, kind == 9 || kind == 0xB))
                {
                    logger::write("gsc: %s unknown builtin %016llx", c.file, im->name);
                    bad++;
                }
                continue;
            }
            if (kind < 1 || kind > 7)
                continue;

            bool ok = obj_exports(o, im);
            for (int k = 0; k < ni && !ok; k++)
                ok = obj_exports(includes[k], im);
            if (!ok)
            {
                logger::write("gsc: %s unresolved import %016llx (ns %016llx)", c.file, im->name, im->name_space);
                bad++;
            }
        }
        return bad == 0;
    }

    // ---------- fx limits ----------
    // 0x47abfd0 sets the fx index limit (0xec349ac) to the fx count (0x966d460) + 1 and the fx index bit width
    // (0xec34998), but only if the network string tables are ready (byte 0x122b96a8, read by 0x966b4a0). Offline
    // the limit stays 1, so playfxontag rejects every effect (ERR_62D6BCEF): measured, the fx count (hooked by
    // saturn) is 0 even with the tables ready, while the bit width is already set (11 or 12). fx indices are sent
    // in `bits` bits and real indices are 1346..1682, so the encodable range is the correct bound.
    // Only the limit is written. Re-running 0x47abfd0 here rewrote its whole block in the middle of the map load
    // while other threads stream the map; with it, Rex Infernus loaded with walls that had no collision or crashed
    // when a physics query hit an invalid object (null collision dispatch at 0xa1a350, BE4D521B).
    constexpr uintptr_t rva_netstr_ready = 0x122b96a8;
    constexpr uintptr_t rva_fx_index_bits = 0xec34998;
    constexpr uintptr_t rva_fx_limit = 0xec349ac; // playfxontag helper 0x7545520 requires 0 < index < this

    void fix_fx_limits()
    {
        int* limit = reinterpret_cast<int*>(game::base + rva_fx_limit);
        const int bits = *reinterpret_cast<int*>(game::base + rva_fx_index_bits);
        const unsigned char ready = game::base[rva_netstr_ready];
        logger::write("fx: limits before: ready=%d limit=%d bits=%d", ready, *limit, bits);
        if (ready && *limit <= 1 && bits > 0 && bits <= 16)
        {
            *limit = 1 << bits;
            logger::write("fx: limit set from bit width: %d", *limit);
        }
    }

    // ---------- local variable stores in acts-compiled scripts ----------
    // acts compiles `x = value;` as EvalLocalVariableRefCached idx (opcode 0xa2, handler 0xa57c219) + SetVariableField
    // (0x5a, 0xa57c38e). The VM's 0xa2 only sets the variable ([rbp+0x9c8]), and SetVariableField stores nothing when
    // the object register [rbp+0x9cc] is 0, so a custom script's local kept its value only when a field access or a
    // method call happened to leave an object there: `x = self getentitynumber();` and `x = 5;` in a new frame were
    // lost (measured: custom builtin results arrived as undefined; the leftover call marker showed in their place).
    // The name-based local ref (0x67, 0xa57c329) sets the register to the thread's local variable object
    // (0xa573b50: [[ctx+0x6d0+0x368] + thread*32], thread = [stack+0x20]); 0xa2's handler now does the same before
    // going on to the next opcode (its `jmp 0xa579fa2` at 0xa57c23e goes through the stub below), for bytecode in the
    // custom region only (r15 is the VM's code pointer), so the game's own scripts run as before. A local store that
    // doesn't depend on the register is SetLocalVariableFieldCached (0x3e, 0xa57c5ad).
    constexpr uintptr_t rva_local_ref_next = 0xa57c23e;
    constexpr uint8_t expect_local_ref_next[] = {0xE9, 0x5F, 0xDD, 0xFF, 0xFF}; // jmp 0xa579fa2
    constexpr uintptr_t rva_vm_next_opcode = 0xa579fa2;

    void fix_local_stores()
    {
        // r8, r9 and r10 are live at 0xa579fa2 (set at 0xa579f8a), rcx and rdx are kept too; rax is free.
        static const uint8_t code[] = {
            0x51,                                     // push rcx
            0x52,                                     // push rdx
            0x48, 0xB9, 0, 0, 0, 0, 0, 0, 0, 0,       // mov rcx, &g_custom_code   (filled in below, at +4)
            0x48, 0x8B, 0x11,                         // mov rdx, [rcx]            (lo)
            0x49, 0x39, 0xD7,                         // cmp r15, rdx
            0x72, 0x2E,                               // jb skip
            0x48, 0x8B, 0x51, 0x08,                   // mov rdx, [rcx+8]          (hi)
            0x49, 0x39, 0xD7,                         // cmp r15, rdx
            0x73, 0x25,                               // jae skip
            0x49, 0x8B, 0x85, 0x88, 0x06, 0x00, 0x00, // mov rax, [r13+0x688]   (stack)
            0x8B, 0x50, 0x20,                         // mov edx, [rax+0x20]    (thread)
            0x49, 0x8B, 0x8D, 0xB8, 0x06, 0x00, 0x00, // mov rcx, [r13+0x6b8]   (ctx)
            0x48, 0x8B, 0x89, 0x38, 0x0A, 0x00, 0x00, // mov rcx, [rcx+0xa38]   (ctx+0x6d0+0x368)
            0x48, 0xC1, 0xE2, 0x05,                   // shl rdx, 5
            0x8B, 0x04, 0x11,                         // mov eax, [rcx+rdx]
            0x89, 0x85, 0xCC, 0x09, 0x00, 0x00,       // mov [rbp+0x9cc], eax
            0x5A,                                     // skip: pop rdx
            0x59,                                     // pop rcx
            0xFF, 0x25, 0x00, 0x00, 0x00, 0x00,       // jmp [rip+0]
        };
        auto* stub = static_cast<unsigned char*>(VirtualAlloc(nullptr, 0x1000, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE));
        if (!stub)
        {
            logger::write("gsc: no memory for the local store fix");
            return;
        }
        memcpy(stub, code, sizeof(code));
        const uintptr_t bounds = reinterpret_cast<uintptr_t>(&g_custom_code);
        memcpy(stub + 4, &bounds, sizeof(bounds));
        const uintptr_t next = reinterpret_cast<uintptr_t>(game::base + rva_vm_next_opcode);
        memcpy(stub + sizeof(code), &next, sizeof(next));
        FlushInstructionCache(GetCurrentProcess(), stub, sizeof(code) + sizeof(next));
        if (patch::jump(rva_local_ref_next, expect_local_ref_next, stub, "local variable store fix"))
            logger::write("gsc: local variable stores fixed for compiled scripts");
    }

    // ---------- link the custom scripts after the forced includes ----------

    unsigned char* server_linker()
    {
        unsigned char* ctx = *reinterpret_cast<unsigned char**>(game::base + rva_server_ctx);
        if (!ctx)
            return nullptr;
        unsigned char* parent = *reinterpret_cast<unsigned char**>(ctx + 0x4ae50);
        return (parent ? parent : ctx) + 0x4ada8;
    }

    void unregister_customs(unsigned char* linker)
    {
        LinkerEntry* e = *reinterpret_cast<LinkerEntry**>(linker + 0x18);
        uint32_t* count = reinterpret_cast<uint32_t*>(linker + 0x20);
        uint32_t w = 0;
        for (uint32_t i = 0; i < *count; i++)
        {
            const unsigned char* a = reinterpret_cast<const unsigned char*>(e[i].obj);
            if (a >= g_region && a < g_region + region_size)
                continue;
            e[w++] = e[i];
        }
        *count = w;
    }

    void hooked_finalize(void* linker)
    {
        unsigned char* const sv = server_linker();
        const uint32_t entries = *reinterpret_cast<uint32_t*>(static_cast<unsigned char*>(linker) + 0x20);
        const bool frontend = game::in_frontend();
        logger::write("gsc: linker finalize %p (server %p) entries=%u frontend=%d", linker, sv, entries, frontend);

        if (linker == sv)
        {
            activity::set_round(0);
            lui_menu::reset();
        }

        // Only the server linker of a match; cengine skips the frontend too.
        if (linker == sv && !frontend)
            fix_fx_limits();
        if (linker == sv && entries && !frontend)
        {
            hud_text::reset();
            builtins::ensure_registered();
            load_scripts();
            for (int i = 0; i < g_ncustom; i++)
            {
                if (!verify(g_customs[i]))
                {
                    logger::write("gsc: %s not linked (unresolved imports)", g_customs[i].file);
                    continue;
                }
                const int rc = reinterpret_cast<linker_link_t>(game::base + rva_linker_link)(linker, g_customs[i].asset.name, 0);
                logger::write("gsc: link %s -> %d", g_customs[i].file, rc);
                if (rc < 0)
                {
                    unregister_customs(static_cast<unsigned char*>(linker));
                    break;
                }
            }
        }
        g_finalize(linker);
    }

    // ---------- install ----------

    // The exe is packed; its code is only there once the bytes we expect show up.
    bool code_matches(uintptr_t rva, const uint8_t* expect, size_t n)
    {
        const unsigned char* p = game::base + rva;
        MEMORY_BASIC_INFORMATION mbi{};
        if (!VirtualQuery(p, &mbi, sizeof(mbi)) || mbi.State != MEM_COMMIT || (mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD)))
            return false;
        return memcmp(p, expect, n) == 0;
    }

    DWORD WINAPI install_thread(LPVOID)
    {
        HMODULE proxy = nullptr;
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCWSTR>(&install_thread), &proxy);
        logger::write("gsc: proxy loaded in %s, waiting for the game's code (game base %p, proxy base %p)", game::dir,
                      game::base, proxy);

        const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(game::base);
        const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(game::base + dos->e_lfanew);
        if (nt->OptionalHeader.SizeOfImage <= rva_highest)
        {
            logger::write("gsc: exe image too small (%lx), not the expected game build", nt->OptionalHeader.SizeOfImage);
            return 0;
        }

        for (int t = 0; t < 240; t++)
        {
            if (code_matches(rva_db_find_impl, expect_db_find, sizeof(expect_db_find)) &&
                code_matches(rva_linker_finalize, expect_finalize, sizeof(expect_finalize)))
            {
                if (game::hook(rva_db_find_impl, expect_db_find, g_db_find_impl, &hooked_db_find_impl))
                    game::hook(rva_linker_finalize, expect_finalize, g_finalize, &hooked_finalize);
                logger::write("gsc: hooks db_find=%p finalize=%p", g_db_find_impl, g_finalize);
                dvar_names::install();
                dvar_limits::start();
                fix_local_stores();
                hud_text::install();
                lui::install();
                images::install();
                pmove::install();
                game_print::install();
                lobby::install();
                activity::start();
                builtins::start();
                lua_log::start();
                lui_menu::start(); // after lua_log, which waits for the game's string memory
                progression::start(); // after lua_log, which waits for the game's string memory
                textdump::start();
                return 0;
            }
            Sleep(500);
        }
        logger::write("gsc: hook targets never matched; wrong game build?");
        return 0;
    }
}

void gsc::start()
{
    game::base = reinterpret_cast<unsigned char*>(GetModuleHandleW(nullptr));
    const DWORD len = GetModuleFileNameA(nullptr, game::dir, MAX_PATH);
    if (len == 0 || len >= MAX_PATH)
        return;
    if (char* slash = strrchr(game::dir, '\\'))
        *slash = '\0';

    // The hooks point into this DLL, so it must outlive any FreeLibrary from the game.
    HMODULE self = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
                       reinterpret_cast<LPCWSTR>(&gsc::start), &self);

    if (HANDLE thread = CreateThread(nullptr, 0, install_thread, nullptr, 0, nullptr))
        CloseHandle(thread);
}
