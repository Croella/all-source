#pragma once
#include <functional>
#include <array>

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
			{
			}

			signature(const DWORD start, const size_t length) : signature(reinterpret_cast<void*>(start), length)
			{
			}

			signature() : signature(0x400000, 0x800000)
			{
			}

			void process();
			void add(const container& container);

		private:
			void* start_;
			size_t length_;
			std::vector<container> signatures_;
		};

		bool is_relatively_far(const void* pointer, const void* data, int offset = 5);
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