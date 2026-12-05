#include <pch.h>

// `base` used to be a plain global with dynamic initialization
// (GetModuleHandle(NULL) run at static-init time). Every `symbol<T>` in
// symbols.h is itself a global whose initializer calls _b(), and C++ gives no
// guarantee about initialization order *between* translation units -- so a
// symbol in another TU could construct before `base` was set here, silently
// computing an address relative to 0 instead of the real module base (this is
// exactly what crashed the game on the CreateCmd detour: DetourAttach got
// handed a near-null pointer). A function-local static is guaranteed by the
// standard to initialize lazily on first use, which sidesteps the ordering
// problem entirely regardless of which TU's globals run first.
size_t _b(const size_t val)
{
	static const uintptr_t base = (uintptr_t)GetModuleHandle(NULL);
	return base + val;
}
size_t operator"" _b(const size_t val) { return _b(val); }

// No lazy-static/ordering concern here the way _b's `base` has -- a string
// literal's address is fixed at compile time (static storage duration), so
// there's nothing to defer. symbol<T>'s pattern constructor is what
// actually defers the real work (the find_pattern scan itself) to first
// use; this just hands that constructor the pattern string unchanged.
const char* _s(const char* pattern) { return pattern; }
const char* operator"" _s(const char* pattern, size_t) { return _s(pattern); }