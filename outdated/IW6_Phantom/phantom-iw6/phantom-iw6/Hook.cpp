#include "pch.h"

void Hook::nop(void* place, const size_t length)
{
	DWORD old_protect{};
	VirtualProtect(place, length, PAGE_EXECUTE_READWRITE, &old_protect);

	std::memset(place, 0x90, length);

	VirtualProtect(place, length, old_protect, &old_protect);
	FlushInstructionCache(GetCurrentProcess(), place, length);
}

void Hook::nop(const size_t place, const size_t length)
{
	Hook::nop(reinterpret_cast<void*>(place), length);
}

void Hook::copy(void* place, const void* data, const size_t length)
{
	DWORD old_protect{};
	VirtualProtect(place, length, PAGE_EXECUTE_READWRITE, &old_protect);

	std::memmove(place, data, length);

	VirtualProtect(place, length, old_protect, &old_protect);
	FlushInstructionCache(GetCurrentProcess(), place, length);
}

void Hook::copy(const size_t place, const void* data, const size_t length)
{
	Hook::copy(reinterpret_cast<void*>(place), data, length);
}

bool Hook::is_relatively_far(const void* pointer, const void* data, const int offset)
{
	const int64_t diff = size_t(data) - (size_t(pointer) + offset);
	const auto small_diff = int32_t(diff);
	return diff != int64_t(small_diff);
}

void Hook::call(void* pointer, void* data)
{
	if (Hook::is_relatively_far(pointer, data))
	{
		throw std::runtime_error("Too far away to create 32bit relative branch");
	}

	auto* patch_pointer = PBYTE(pointer);
	Hook::set<uint8_t>(patch_pointer, 0xE8);
	Hook::set<int32_t>(patch_pointer + 1, int32_t(size_t(data) - (size_t(pointer) + 5)));
}

void Hook::call(const size_t pointer, void* data)
{
	return Hook::call(reinterpret_cast<void*>(pointer), data);
}

void Hook::call(const size_t pointer, const size_t data)
{
	return Hook::call(pointer, reinterpret_cast<void*>(data));
}

void Hook::jump(void* pointer, void* data, const bool use_far)
{
	static const unsigned char jump_data[] = {
		0x48, 0xb8, 0x88, 0x77, 0x66, 0x55, 0x44, 0x33, 0x22, 0x11, 0xff, 0xe0
	};

	if (!use_far && Hook::is_relatively_far(pointer, data))
	{
		throw std::runtime_error("Too far away to create 32bit relative branch");
	}

	auto* patch_pointer = PBYTE(pointer);

	if (use_far)
	{
		Hook::copy(patch_pointer, jump_data, sizeof(jump_data));
		Hook::copy(patch_pointer + 2, &data, sizeof(data));
	}
	else
	{
		Hook::set<uint8_t>(patch_pointer, 0xE9);
		Hook::set<int32_t>(patch_pointer + 1, int32_t(size_t(data) - (size_t(pointer) + 5)));
	}
}

void Hook::jump(const size_t pointer, void* data, const bool use_far)
{
	return Hook::jump(reinterpret_cast<void*>(pointer), data, use_far);
}

void Hook::jump(const size_t pointer, const size_t data, const bool use_far)
{
	return Hook::jump(pointer, reinterpret_cast<void*>(data), use_far);
}

void Hook::inject(void* pointer, const void* data)
{
	if (Hook::is_relatively_far(pointer, data, 4))
	{
		throw std::runtime_error("Too far away to create 32bit relative branch");
	}

	Hook::set<int32_t>(pointer, int32_t(size_t(data) - (size_t(pointer) + 4)));
}

void Hook::inject(const size_t pointer, const void* data)
{
	return Hook::inject(reinterpret_cast<void*>(pointer), data);
}

void* Hook::follow_branch(void* address)
{
	auto* const data = static_cast<uint8_t*>(address);
	if (*data != 0xE8 && *data != 0xE9)
	{
		throw std::runtime_error("No branch instruction found");
	}

	return Hook::extract<void*>(data + 1);
}