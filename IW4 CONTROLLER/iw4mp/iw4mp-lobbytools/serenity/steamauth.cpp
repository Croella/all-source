#include <pch.h>

namespace steamauth
{
    namespace
    {
        // Stride between slots is kClientStride (symbols.h, next to
        // g_svsClients) -- see its comment there for the full,
        // disassembly-verified discovery trail. NOT taken from client_s's
        // own (unverified, static_assert-disabled) field layout in
        // structs.h.
        constexpr size_t kSteamIdOffset = 0x43F20;
        constexpr size_t kStateOffset = 0;
        // `cmp dword ptr [x], 3` / `jl` at all three sites -- active/
        // connected clients have state >= 3, not sub_238A10's own `> 1`
        // (that threshold is for sub_238A10's unrelated per-client task,
        // not a general "is this slot a real client" check).
        constexpr int kActiveState = 3;
    }

    unsigned __int64 GetRealSteamId(int clientNum)
    {
        const auto* const clients = g_svsClients.get();
        const auto* const count = g_svsClientCount.get();
        if (!clients || !count || clientNum < 0 || clientNum >= *count)
        {
            return 0;
        }

        const char* const client = clients + static_cast<size_t>(clientNum) * kClientStride;
        if (*reinterpret_cast<const int*>(client + kStateOffset) < kActiveState)
        {
            return 0;
        }

        return *reinterpret_cast<const unsigned __int64*>(client + kSteamIdOffset);
    }
}
