#pragma once
class Hook
{
public:
	static void nop(void* place, size_t length);
	static void nop(size_t place, size_t length);

	static void copy(void* place, const void* data, size_t length);
	static void copy(size_t place, const void* data, size_t length);

	static bool is_relatively_far(const void* pointer, const void* data, int offset = 5);

	static void call(void* pointer, void* data);
	static void call(size_t pointer, void* data);
	static void call(size_t pointer, size_t data);

	static void jump(void* pointer, void* data, bool use_far = false);
	static void jump(size_t pointer, void* data, bool use_far = false);
	static void jump(size_t pointer, size_t data, bool use_far = false);

	static void inject(void* pointer, const void* data);
	static void inject(size_t pointer, const void* data);

	template <typename T>
	static T extract(void* address)
	{
		auto* const data = static_cast<uint8_t*>(address);
		const auto offset = *reinterpret_cast<int32_t*>(data);
		return reinterpret_cast<T>(data + offset + 4);
	}

	static void* follow_branch(void* address);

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

	template <typename T, typename... Args>
	static T invoke(size_t func, Args ... args)
	{
		return reinterpret_cast<T(*)(Args ...)>(func)(args...);
	}

	template <typename T, typename... Args>
	static T invoke(void* func, Args ... args)
	{
		return static_cast<T(*)(Args ...)>(func)(args...);
	}
};

extern Hook hook;