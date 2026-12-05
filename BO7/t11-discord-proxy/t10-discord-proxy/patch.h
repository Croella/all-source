#pragma once

#include <cstddef>
#include <cstdint>
#include <type_traits>

// Code patching shared by the modules that write into the game's code (game_print, saturn).
namespace patch
{
    // Writes write over the game's code at rva if it holds expect there (only the first expect_n bytes are checked).
    bool bytes(uintptr_t rva, const uint8_t* expect, size_t expect_n, const uint8_t* write, size_t write_n,
               const char* what);

    template <size_t E, size_t W>
    bool bytes(uintptr_t rva, const uint8_t (&expect)[E], const uint8_t (&write)[W], const char* what)
    {
        return bytes(rva, expect, E, write, W, what);
    }

    // 14-byte `jmp [rip+0]; dq target` block within rel32 reach of the image, or nullptr.
    unsigned char* near_jump(const void* target);

    // A 5-byte `jmp rel32` at rva (which must hold expect) to target, through a near jump when target is far.
    template <size_t E>
    bool jump(uintptr_t rva, const uint8_t (&expect)[E], const void* target, const char* what);
    bool jump(uintptr_t rva, const uint8_t* expect, size_t expect_n, const void* target, const char* what);

    // Points the `call rel32` at rva, which must call callee_rva, at fn (through a near jump).
    bool call(uintptr_t rva, uintptr_t callee_rva, const void* fn, const char* what);

    // Calls into the game with a return address inside its image. Some of its functions (the Lua API, Com init)
    // check that their caller is game code (return address in [base, base + 0x20000000) and preceded by a call)
    // and silently do nothing otherwise. The fake return address is a `jmp [rbx]` gadget in the game that comes
    // back here (the same trick Saturn uses). Integer and pointer arguments only.
    struct SpoofContext
    {
        const void* gadget; // then where the gadget comes back to
        const void* fn;     // then the real return address
        void* rbx;
    };
    void* spoof_thunk(); // nullptr until init_spoof succeeds
    const void* spoof_gadget();
    bool init_spoof();

    template <typename T>
    uintptr_t word(T v)
    {
        if constexpr (std::is_pointer_v<T> || std::is_null_pointer_v<T>)
            return reinterpret_cast<uintptr_t>(v);
        else
            return static_cast<uintptr_t>(v);
    }

    template <typename R, typename... Stack>
    R spoof4(const void* fn, uintptr_t a1, uintptr_t a2, uintptr_t a3, uintptr_t a4, Stack... stack)
    {
        if (void* thunk = spoof_thunk())
        {
            SpoofContext ctx{spoof_gadget(), fn, nullptr};
            using thunk_t = R (*)(uintptr_t, uintptr_t, uintptr_t, uintptr_t, SpoofContext*, uintptr_t, Stack...);
            return reinterpret_cast<thunk_t>(thunk)(a1, a2, a3, a4, &ctx, 0, stack...);
        }
        using fn_t = R (*)(uintptr_t, uintptr_t, uintptr_t, uintptr_t, Stack...);
        return reinterpret_cast<fn_t>(const_cast<void*>(fn))(a1, a2, a3, a4, stack...);
    }

    template <typename R, typename... Stack>
    R spoof_split(const void* fn, uintptr_t a1, uintptr_t a2, uintptr_t a3, uintptr_t a4, Stack... stack)
    {
        return spoof4<R>(fn, a1, a2, a3, a4, stack...);
    }

    template <typename R = uintptr_t, typename... Args>
    R spoof(const void* fn, Args... args)
    {
        if constexpr (sizeof...(Args) <= 4)
        {
            uintptr_t w[4] = {};
            [[maybe_unused]] size_t i = 0;
            ((w[i++] = word(args)), ...);
            return spoof4<R>(fn, w[0], w[1], w[2], w[3]);
        }
        else
            return spoof_split<R>(fn, word(args)...);
    }

    template <size_t E>
    bool jump(uintptr_t rva, const uint8_t (&expect)[E], const void* target, const char* what)
    {
        return jump(rva, expect, E, target, what);
    }
}
