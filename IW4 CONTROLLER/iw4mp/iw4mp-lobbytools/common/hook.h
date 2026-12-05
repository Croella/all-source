#pragma once

#define CalculateRelativeJMPAddress(X, Y) (((std::uintptr_t)Y - (std::uintptr_t)X) - 5)
namespace utils
{
	namespace hook
	{
		class signature final
		{
		public:
			struct container final
			{
				std::string signature;
				std::string mask;
				std::function<void(char*)> callback;
			};

			signature(void* start, const size_t length) : start_(start), length_(length)
			{}

			signature(const DWORD start, const size_t length) : signature(reinterpret_cast<void*>(start), length)
			{}

			signature() : signature(0x400000, 0x800000)
			{}

			void process();
			void add(const container& container);

		private:
			void* start_;
			size_t length_;
			std::vector<container> signatures_;
		};

		bool is_relatively_far(const void* pointer, const void* data, int offset = 5);

		// Scans [start, start+length) for the first byte sequence matching
		// `pattern` -- an IDA-style hex-byte string with spaces between
		// bytes and '?' or '??' marking a wildcard byte, e.g.
		// "48 8B ?? 89 5C 24 08". Returns the address of the match's first
		// byte, or nullptr if nothing matched. Distinct from the signature
		// class above: that one is built to walk a whole range and invoke
		// a callback for EVERY match it finds; this is the far more common
		// "I just want the one address this pattern names" case, and stops
		// at the first hit instead of always scanning to the end. Left at
		// its defaults, start/length cover the entire mapped image of the
		// current process's main module (its real SizeOfImage from the PE
		// header, not a guessed range) -- symbol<T>'s pattern-based
		// constructor (game.h) uses exactly this default, since "somewhere
		// in this whole binary" is what nearly every call site actually
		// wants.
		void* find_pattern(const char* pattern, void* start = nullptr, size_t length = 0);

		// For a raw data global with no callable function to anchor a
		// signature on (a plain dword/float/struct instance, accessed via
		// RIP-relative addressing in x64 code -- e.g. `movss xmm6,
		// cs:dword_6CFEF8`), signatures the surrounding INSTRUCTION bytes
		// instead of the data itself (the data has no distinguishing byte
		// pattern of its own) and recovers the actual global's address
		// from the instruction's encoded displacement. `disp_offset` is
		// the byte offset from the start of the pattern match to the
		// 4-byte little-endian displacement field; `insn_end_offset` is
		// the byte offset from the start of the match to the first byte
		// AFTER the whole instruction (RIP-relative addressing is always
		// relative to the address of the NEXT instruction, not the
		// current one). Both are offsets into the pattern, not absolute
		// addresses, since the match address itself moves between builds
		// exactly like every other signature here. Returns nullptr if
		// the pattern itself isn't found.
		void* find_pattern_rip(const char* pattern, size_t disp_offset, size_t insn_end_offset, void* start = nullptr, size_t length = 0);

		void call(void* pointer, void* data);
		void call(const size_t pointer, void* data);
		void call(const size_t pointer, const size_t data);

		// Both remember the bytes they overwrite (captured once per address,
		// the first time it's patched -- a later call at the same address
		// re-patches without clobbering the saved original) so restore() can
		// put them back later.
		void set(std::uintptr_t address, std::vector<std::uint8_t>&& bytes);
		void set(std::uintptr_t address, void* buffer, size_t size);

		// Writes back whatever set()/nop() originally overwrote at `address`,
		// then forgets it (a later set()/nop() at the same address will
		// capture a fresh original). No-op if nothing is tracked there.
		void restore(std::uintptr_t address);

		void jump(std::uintptr_t address, void* destination);

		// Overwrites `number` bytes at `place` with 0x90 (NOP), saving the
		// original bytes the same way set() does -- restore(place) undoes it.
		void nop(std::uintptr_t place, std::size_t number);
		inline void nop(void* place, std::size_t number) { nop(reinterpret_cast<std::uintptr_t>(place), number); }

		// Patches a single `call rel32` instruction at one specific call site to
		// redirect to a different function, remembering the original 5 bytes so
		// it can be restored later. Unlike utils::detour (which hooks a
		// function's entry point for every caller), this only affects the one
		// call site it's applied to -- e.g. overriding just the PM_IsInAir call
		// inside PM_MeleeChargeIsValid without touching PM_IsInAir's other callers.
		class call_hook final
		{
		public:
			call_hook() = default;
			call_hook(void* pointer, void* destination) { set(pointer, destination); }
			~call_hook() { restore(); }

			call_hook(const call_hook&) = delete;
			call_hook& operator=(const call_hook&) = delete;

			call_hook(call_hook&& other) noexcept { *this = std::move(other); }
			call_hook& operator=(call_hook&& other) noexcept;

			// Patches the call site at `pointer` to call `destination` instead,
			// saving the original bytes first. Safe to call again to re-target
			// an already-patched site (restores, then re-patches).
			void set(void* pointer, void* destination);

			// Writes the original bytes back, if currently patched.
			void restore();

			bool patched() const { return pointer_ != nullptr; }

		private:
			void* pointer_{ nullptr };
			std::array<std::uint8_t, 5> original_{};
		};

		template <typename T>
		static void set(void* place, T value)
		{
			DWORD old_protect;
			VirtualProtect(place, sizeof(T), PAGE_EXECUTE_READWRITE, &old_protect);

			*static_cast<T*>(place) = value;

			VirtualProtect(place, sizeof(T), old_protect, &old_protect);
			FlushInstructionCache(GetCurrentProcess(), place, sizeof(T));
		}

		template <typename T>
		static void set(const size_t place, T value)
		{
			return set<T>(reinterpret_cast<void*>(place), value);
		}
	}
}