#pragma once
// invoke.hpp
#pragma once

namespace common
{
    namespace memory
    {
        // Invoke with 0 arguments
        template <typename T>
        static inline T invoke(size_t func)
        {
            typedef T(*FuncPtr)();
            return reinterpret_cast<FuncPtr>(func)();
        }

        // Invoke with 1 argument
        template <typename T, typename A1>
        static inline T invoke(size_t func, A1 a1)
        {
            typedef T(*FuncPtr)(A1);
            return reinterpret_cast<FuncPtr>(func)(a1);
        }

        // Invoke with 2 arguments
        template <typename T, typename A1, typename A2>
        static inline T invoke(size_t func, A1 a1, A2 a2)
        {
            typedef T(*FuncPtr)(A1, A2);
            return reinterpret_cast<FuncPtr>(func)(a1, a2);
        }

        // Invoke with 3 arguments
        template <typename T, typename A1, typename A2, typename A3>
        static inline T invoke(size_t func, A1 a1, A2 a2, A3 a3)
        {
            typedef T(*FuncPtr)(A1, A2, A3);
            return reinterpret_cast<FuncPtr>(func)(a1, a2, a3);
        }

        // Invoke with 4 arguments
        template <typename T, typename A1, typename A2, typename A3, typename A4>
        static inline T invoke(size_t func, A1 a1, A2 a2, A3 a3, A4 a4)
        {
            typedef T(*FuncPtr)(A1, A2, A3, A4);
            return reinterpret_cast<FuncPtr>(func)(a1, a2, a3, a4);
        }

        // Invoke with 5 arguments
        template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5>
        static inline T invoke(size_t func, A1 a1, A2 a2, A3 a3, A4 a4, A5 a5)
        {
            typedef T(*FuncPtr)(A1, A2, A3, A4, A5);
            return reinterpret_cast<FuncPtr>(func)(a1, a2, a3, a4, a5);
        }

        // Invoke with 6 arguments
        template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6>
        static inline T invoke(size_t func, A1 a1, A2 a2, A3 a3, A4 a4, A5 a5, A6 a6)
        {
            typedef T(*FuncPtr)(A1, A2, A3, A4, A5, A6);
            return reinterpret_cast<FuncPtr>(func)(a1, a2, a3, a4, a5, a6);
        }

        // Invoke with 7 arguments
        template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7>
        static inline T invoke(size_t func, A1 a1, A2 a2, A3 a3, A4 a4, A5 a5, A6 a6, A7 a7)
        {
            typedef T(*FuncPtr)(A1, A2, A3, A4, A5, A6, A7);
            return reinterpret_cast<FuncPtr>(func)(a1, a2, a3, a4, a5, a6, a7);
        }

        // Invoke with 8 arguments
        template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8>
        static inline T invoke(size_t func, A1 a1, A2 a2, A3 a3, A4 a4, A5 a5, A6 a6, A7 a7, A8 a8)
        {
            typedef T(*FuncPtr)(A1, A2, A3, A4, A5, A6, A7, A8);
            return reinterpret_cast<FuncPtr>(func)(a1, a2, a3, a4, a5, a6, a7, a8);
        }

        // Invoke with 9 arguments
        template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9>
        static inline T invoke(size_t func, A1 a1, A2 a2, A3 a3, A4 a4, A5 a5, A6 a6, A7 a7, A8 a8, A9 a9)
        {
            typedef T(*FuncPtr)(A1, A2, A3, A4, A5, A6, A7, A8, A9);
            return reinterpret_cast<FuncPtr>(func)(a1, a2, a3, a4, a5, a6, a7, a8, a9);
        }

        // Invoke with 10 arguments
        template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10>
        static inline T invoke(size_t func, A1 a1, A2 a2, A3 a3, A4 a4, A5 a5, A6 a6, A7 a7, A8 a8, A9 a9, A10 a10)
        {
            typedef T(*FuncPtr)(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10);
            return reinterpret_cast<FuncPtr>(func)(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10);
        }

        // Invoke with 11 arguments
        template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11>
        static inline T invoke(size_t func, A1 a1, A2 a2, A3 a3, A4 a4, A5 a5, A6 a6, A7 a7, A8 a8, A9 a9, A10 a10, A11 a11)
        {
            typedef T(*FuncPtr)(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11);
            return reinterpret_cast<FuncPtr>(func)(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11);
        }

        // Invoke with 12 arguments
        template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12>
        static inline T invoke(size_t func, A1 a1, A2 a2, A3 a3, A4 a4, A5 a5, A6 a6, A7 a7, A8 a8, A9 a9, A10 a10, A11 a11, A12 a12)
        {
            typedef T(*FuncPtr)(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12);
            return reinterpret_cast<FuncPtr>(func)(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12);
        }

        // Invoke with 13 arguments
        template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13>
        static inline T invoke(size_t func, A1 a1, A2 a2, A3 a3, A4 a4, A5 a5, A6 a6, A7 a7, A8 a8, A9 a9, A10 a10, A11 a11, A12 a12, A13 a13)
        {
            typedef T(*FuncPtr)(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13);
            return reinterpret_cast<FuncPtr>(func)(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13);
        }

        // Invoke with 14 arguments
        template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14>
        static inline T invoke(size_t func, A1 a1, A2 a2, A3 a3, A4 a4, A5 a5, A6 a6, A7 a7, A8 a8, A9 a9, A10 a10, A11 a11, A12 a12, A13 a13, A14 a14)
        {
            typedef T(*FuncPtr)(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14);
            return reinterpret_cast<FuncPtr>(func)(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14);
        }

        // Invoke with 15 arguments
        template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14, typename A15>
        static inline T invoke(size_t func, A1 a1, A2 a2, A3 a3, A4 a4, A5 a5, A6 a6, A7 a7, A8 a8, A9 a9, A10 a10, A11 a11, A12 a12, A13 a13, A14 a14, A15 a15)
        {
            typedef T(*FuncPtr)(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, A15);
            return reinterpret_cast<FuncPtr>(func)(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15);
        }
        // Invoke with 16 arguments
        template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14, typename A15, typename A16>
        static inline T invoke(size_t func, A1 a1, A2 a2, A3 a3, A4 a4, A5 a5, A6 a6, A7 a7, A8 a8, A9 a9, A10 a10, A11 a11, A12 a12, A13 a13, A14 a14, A15 a15, A16 a16)
        {
            typedef T(*FuncPtr)(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, A15, A16);
            return reinterpret_cast<FuncPtr>(func)(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16);
        }

        // Invoke with 17 arguments
        template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14, typename A15, typename A16, typename A17>
        static inline T invoke(size_t func, A1 a1, A2 a2, A3 a3, A4 a4, A5 a5, A6 a6, A7 a7, A8 a8, A9 a9, A10 a10, A11 a11, A12 a12, A13 a13, A14 a14, A15 a15, A16 a16, A17 a17)
        {
            typedef T(*FuncPtr)(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, A15, A16, A17);
            return reinterpret_cast<FuncPtr>(func)(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17);
        }

        // Invoke with 18 arguments
        template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14, typename A15, typename A16, typename A17, typename A18>
        static inline T invoke(size_t func, A1 a1, A2 a2, A3 a3, A4 a4, A5 a5, A6 a6, A7 a7, A8 a8, A9 a9, A10 a10, A11 a11, A12 a12, A13 a13, A14 a14, A15 a15, A16 a16, A17 a17, A18 a18)
        {
            typedef T(*FuncPtr)(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, A15, A16, A17, A18);
            return reinterpret_cast<FuncPtr>(func)(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18);
        }

        // Invoke with 19 arguments
        template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14, typename A15, typename A16, typename A17, typename A18, typename A19>
        static inline T invoke(size_t func, A1 a1, A2 a2, A3 a3, A4 a4, A5 a5, A6 a6, A7 a7, A8 a8, A9 a9, A10 a10, A11 a11, A12 a12, A13 a13, A14 a14, A15 a15, A16 a16, A17 a17, A18 a18, A19 a19)
        {
            typedef T(*FuncPtr)(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, A15, A16, A17, A18, A19);
            return reinterpret_cast<FuncPtr>(func)(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19);
        }

        // Invoke with 20 arguments
        template <typename T, typename A1, typename A2, typename A3, typename A4, typename A5, typename A6, typename A7, typename A8, typename A9, typename A10, typename A11, typename A12, typename A13, typename A14, typename A15, typename A16, typename A17, typename A18, typename A19, typename A20>
        static inline T invoke(size_t func, A1 a1, A2 a2, A3 a3, A4 a4, A5 a5, A6 a6, A7 a7, A8 a8, A9 a9, A10 a10, A11 a11, A12 a12, A13 a13, A14 a14, A15 a15, A16 a16, A17 a17, A18 a18, A19 a19, A20 a20)
        {
            typedef T(*FuncPtr)(A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13, A14, A15, A16, A17, A18, A19, A20);
            return reinterpret_cast<FuncPtr>(func)(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20);
        }

        // Void* overloads (if needed)
        template <typename T>
        static inline T invoke(void* func)
        {
            typedef T(*FuncPtr)();
            return reinterpret_cast<FuncPtr>(func)();
        }

        template <typename T, typename A1>
        static inline T invoke(void* func, A1 a1)
        {
            typedef T(*FuncPtr)(A1);
            return reinterpret_cast<FuncPtr>(func)(a1);
        }
    }
}