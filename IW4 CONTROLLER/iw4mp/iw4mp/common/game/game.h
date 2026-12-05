#pragma once

template <typename T>
class symbol
{
public:
	symbol(const size_t mp_address)
		: mp_object_(reinterpret_cast<T*>(mp_address))
	{}

	// Resolved lazily -- on first get()/->/implicit-T*, not here at
	// construction -- by scanning the module for `pattern` (see
	// utils::hook::find_pattern). Scanning needs the module to actually be
	// loaded and mapped, which is true by the time any symbol is actually
	// USED, but isn't guaranteed true yet at the moment a global symbol<T>
	// itself gets constructed: static initialization order between
	// translation units is unspecified, so some other TU's global could
	// construct its symbol<T> before the module/CRT state this scan needs
	// is ready. Deferring the actual scan to first use sidesteps that
	// entirely, exactly mirroring why _b's own `base` (game .cpp) is a
	// lazily-initialized function-local static rather than computed at
	// _b()'s call site eagerly.
	symbol(const char* pattern)
		: pattern_(pattern)
	{}

	// For a raw data global (no callable function to signature directly --
	// see utils::hook::find_pattern_rip's own comment in hook.h for why a
	// plain dword/float/struct global needs this instead of the constructor
	// above): `pattern` signatures the instruction that references the
	// global via RIP-relative addressing, and disp_offset/insn_end_offset
	// tell find_pattern_rip where within that matched instruction to read
	// the displacement from and what to add it to. Distinguished from the
	// pattern-only constructor above by argument count, not by an explicit
	// tag -- there's no ambiguity since real call sites always pass either
	// one string or a string plus two offsets, never a string alone that
	// happens to need RIP resolution too.
	symbol(const char* pattern, const size_t disp_offset, const size_t insn_end_offset)
		: pattern_(pattern), rip_disp_offset_(disp_offset), rip_insn_end_offset_(insn_end_offset), is_rip_(true)
	{}

	// For a global whose address is best expressed relative to an ALREADY
	// resolved symbol<T> rather than its own independent signature -- e.g.
	// clientActive.snap.ps, which is simply pm_flags's already-signatured
	// address minus offsetof(playerState_s, pm_flags). Deferred the same way
	// as the pattern constructors above (the resolver runs lazily on first
	// get(), not at construction), both to sidestep the same static-init-order
	// hazard and because `resolver` will typically itself call another
	// symbol<T>'s get(), which needs to already be safe to call.
	symbol(std::function<void* ()> resolver)
		: resolver_(std::move(resolver))
	{}

	T* get() const
	{
		if (!mp_object_ && resolver_)
		{
			mp_object_ = reinterpret_cast<T*>(resolver_());
		}
		else if (!mp_object_ && pattern_)
		{
			mp_object_ = reinterpret_cast<T*>(is_rip_
				? utils::hook::find_pattern_rip(pattern_, rip_disp_offset_, rip_insn_end_offset_)
				: utils::hook::find_pattern(pattern_));
		}
		return mp_object_;
	}

	operator T* () const
	{
		return this->get();
	}

	T* operator->() const
	{
		return this->get();
	}

private:
	mutable T* mp_object_ = nullptr;
	const char* pattern_ = nullptr;
	size_t rip_disp_offset_ = 0;
	size_t rip_insn_end_offset_ = 0;
	bool is_rip_ = false;
	std::function<void* ()> resolver_;
};

size_t _b(size_t val);
size_t operator"" _b(size_t val);

// Signature-based alternative to _b: instead of a hardcoded
// moduleBase+offset (which breaks on every update that shifts the
// binary's layout, exactly what prompted this), names a byte-pattern
// signature string for symbol<T>'s pattern constructor above to resolve
// at runtime against whatever the current binary's layout actually is --
// e.g. `static symbol<...> CreateCmd{ "48 8B C4 48 89 58 ?? 48 89 70"_s };`
// See utils::hook::find_pattern (common/hook.h) for the pattern syntax
// ('?'/'??' wildcard bytes). Purely a marker/passthrough -- unlike _b,
// there's no address arithmetic to do here, the string literal itself
// already IS the pattern -- kept as a named function anyway for the same
// reason _b is (a real operator"" _s. Both are one-line forwards so the
// symmetry costs nothing).
const char* _s(const char* pattern);
const char* operator"" _s(const char* pattern, size_t len);
