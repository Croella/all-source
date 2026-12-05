#include "pch.h"
#include "textdump.h"
#include "game.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

namespace
{
    constexpr DWORD delay_ms = 10000;

    DWORD WINAPI dump_thread(LPVOID)
    {
        Sleep(delay_ms);

        // Saturn is the XINPUT9_1_0.dll in the game's directory (Windows has its own).
        char path[MAX_PATH];
        const HMODULE xinput = GetModuleHandleW(L"XINPUT9_1_0.dll");
        const size_t dir_n = strlen(game::dir);
        const bool saturn = xinput && GetModuleFileNameA(xinput, path, MAX_PATH) &&
                            _strnicmp(path, game::dir, dir_n) == 0 && path[dir_n] == '\\';
        snprintf(path, sizeof(path), "%s\\redux\\textdump_%s_%lu.bin", game::dir, saturn ? "saturn" : "port",
                 GetCurrentProcessId());
        // The first code section only (the game's own code, where every patch goes; the second is the protector's),
        // copied to memory region by region first, so the snapshot is quick and whole even if the game exits while
        // the file is written.
        const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(game::base);
        const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(game::base + dos->e_lfanew);
        const IMAGE_SECTION_HEADER* sec = IMAGE_FIRST_SECTION(nt);
        const IMAGE_SECTION_HEADER* code = nullptr;
        for (WORD i = 0; i < nt->FileHeader.NumberOfSections && !code; i++)
            if (sec[i].Characteristics & IMAGE_SCN_MEM_EXECUTE)
                code = &sec[i];
        if (!code)
            return 0;

        const uint32_t rva = code->VirtualAddress, size = (code->Misc.VirtualSize + 0xfff) & ~0xfffu;
        std::vector<unsigned char> snap(size);
        size_t unreadable = 0;
        for (uint32_t off = 0; off < size;)
        {
            const unsigned char* p = game::base + rva + off;
            MEMORY_BASIC_INFORMATION mbi{};
            if (!VirtualQuery(p, &mbi, sizeof(mbi)))
                break;
            const size_t n = (std::min)(static_cast<size_t>(size - off),
                                        static_cast<size_t>(static_cast<const unsigned char*>(mbi.BaseAddress) +
                                                            mbi.RegionSize - p));
            if (mbi.State == MEM_COMMIT && !(mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD)))
                memcpy(snap.data() + off, p, n);
            else
                unreadable += n;
            off += static_cast<uint32_t>(n);
        }

        FILE* f = nullptr;
        if (fopen_s(&f, path, "wb") != 0 || !f)
        {
            logger::write("textdump: can't write %s", path);
            return 0;
        }
        const uint64_t base = reinterpret_cast<uint64_t>(game::base);
        const uint32_t count = 1;
        fwrite("TXD1", 1, 4, f);
        fwrite(&base, 8, 1, f);
        fwrite(&count, 4, 1, f);
        fwrite(&rva, 4, 1, f);
        fwrite(&size, 4, 1, f);
        fwrite(snap.data(), 1, snap.size(), f);
        fclose(f);
        logger::write("textdump: code section %x, %u MB (%zu KB unreadable) to %s", rva, size >> 20, unreadable >> 10,
                      path);
        return 0;
    }
}

void textdump::start()
{
    const std::string flag = std::string(game::dir) + "\\redux\\textdump.on";
    if (GetFileAttributesA(flag.c_str()) == INVALID_FILE_ATTRIBUTES)
        return;
    logger::write("textdump: dumping the game's code in %lu s", delay_ms / 1000);
    if (HANDLE t = CreateThread(nullptr, 0, dump_thread, nullptr, 0, nullptr))
        CloseHandle(t);
}
