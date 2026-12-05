#include <pch.h>

// Hardens two server-side configstring-blob writers against a buffer
// overflow found via reverse engineering of iw4mp_2013.exe.
//
// Both writers copy pending configstring strings into a fixed 0x20000-byte
// static buffer (unk_CA1EAC) at a running cursor (dword_CC1EAC). Both check
// whether the next string would push the cursor past 0x20000 and log a
// warning if so -- but then perform the copy at the string's full,
// un-truncated length regardless, and advance the cursor by that same
// unclamped length. Because dword_CC1EAC sits with zero padding immediately
// after unk_CA1EAC's end, this isn't just a contained overflow: the first
// bytes written past the nominal boundary land on the cursor itself, so a
// single oversized string can corrupt the very value that gates every
// subsequent write through these functions, turning a large overflow into
// an attacker-influenced offset/length/content write anchored at a fixed
// static address on the next call.
//
// The reliable-command writer (patched at k_pattern_reliable) is reached
// from client-submitted connect/download-handshake data, so this is
// remotely triggerable by any connecting client against a hosted server.
// The reload writer (k_pattern_reload) rebuilds the same blob from the
// current mod/fs_game configstring set on a local config change; it isn't
// directly network-triggered, but shares the identical broken idiom against
// the same buffer and cursor, so it's patched too for defense in depth.
//
// Fix: both sites contain a dead six-byte instruction in their "overflow
// detected" branch (IDA renders it as a redundant `v32 = dword_CC1EAC;`
// re-read that has no effect on control flow) immediately after the warning
// log call. This patch repurposes those six bytes as a short jump straight
// to each function's own next-iteration point, skipping the record write,
// the copy, and the cursor advance entirely when the check trips. A
// rejected string just leaves that configstring slot holding whatever value
// it already had -- nothing is written past the buffer and the cursor is
// never advanced on the rejected call.
namespace sv_configstring_overflow_fix
{
    namespace
    {
        struct patch_site
        {
            const char* name;
            const char* pattern;      // anchored at `cmp eax, 20000h`
            std::uint8_t jump_rel8;   // distance from the patched instruction to this
                                       // function's own loop-continuation point, minus
                                       // the 2 bytes of the jmp itself
            void* patched_address = nullptr;
        };

        // Both patterns share their first 30 bytes byte-for-byte (the same
        // compiled idiom appears at both call sites) and are disambiguated by
        // what each function does immediately after -- confirmed unique in the
        // binary via a byte-pattern search before writing this. `?` marks the
        // four address-dependent bytes in each disp32/rel32 field, following
        // this codebase's existing symbols.h convention.
        patch_site g_sites[] = {
            {
                "reliable-command writer (network-reachable)",
                "3D 00 00 02 00 7E 17 48 8D 15 ? ? ? ? B9 01 00 00 00 E8 ? ? ? ? 8B 0D ? ? ? ? 48 63 C5",
                0x44,
            },
            {
                "configstring-reload writer (local trigger only)",
                "3D 00 00 02 00 7E 17 48 8D 15 ? ? ? ? B9 01 00 00 00 E8 ? ? ? ? 8B 0D ? ? ? ? 41 89 8C B5",
                0x34,
            },
        };

        // Offset from each pattern's first byte (the `cmp eax, 20000h` bounds
        // check) to the six-byte dead store (`mov ecx, cs:dword_CC1EAC`) that
        // gets overwritten -- identical for both sites since the shared prefix
        // is byte-for-byte the same.
        constexpr size_t k_patch_offset = 24;

        void apply(patch_site& site)
        {
            void* anchor = utils::hook::find_pattern(site.pattern);
            if (!anchor)
            {
                printf("[sv_configstring_overflow_fix] anchor not found for %s -- skipping (game update?)\n", site.name);
                return;
            }

            site.patched_address = reinterpret_cast<std::uint8_t*>(anchor) + k_patch_offset;

            // jmp short +rel8, then NOPs padding out to the original
            // six-byte instruction's length so nothing after it shifts.
            const std::uint8_t bytes[6] = { 0xEB, site.jump_rel8, 0x90, 0x90, 0x90, 0x90 };
            utils::hook::set(reinterpret_cast<std::uintptr_t>(site.patched_address),
                std::vector<std::uint8_t>(std::begin(bytes), std::end(bytes)));

            printf("[sv_configstring_overflow_fix] patched %s at %p\n", site.name, site.patched_address);
        }

        class component final : public component_interface
        {
        public:
            void post_startup() override
            {
                for (auto& site : g_sites)
                {
                    apply(site);
                }
            }

            void pre_shutdown() override
            {
                for (auto& site : g_sites)
                {
                    if (site.patched_address)
                    {
                        utils::hook::restore(reinterpret_cast<std::uintptr_t>(site.patched_address));
                        site.patched_address = nullptr;
                    }
                }
            }
        };
    }
}

REGISTER_COMPONENT(sv_configstring_overflow_fix::component)
