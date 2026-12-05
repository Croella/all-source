#include "pch.h"

void Utils::nop(void* place, const size_t length)
{
	DWORD old_protect{};
	VirtualProtect(place, length, PAGE_EXECUTE_READWRITE, &old_protect);

	std::memset(place, 0x90, length);

	VirtualProtect(place, length, old_protect, &old_protect);
	FlushInstructionCache(GetCurrentProcess(), place, length);
}

void Utils::nop(const size_t place, const size_t length)
{
	Utils::nop(reinterpret_cast<void*>(place), length);
}

void Utils::copy(void* place, const void* data, const size_t length)
{
	DWORD old_protect{};
	VirtualProtect(place, length, PAGE_EXECUTE_READWRITE, &old_protect);

	std::memmove(place, data, length);

	VirtualProtect(place, length, old_protect, &old_protect);
	FlushInstructionCache(GetCurrentProcess(), place, length);
}

void Utils::copy(const size_t place, const void* data, const size_t length)
{
	Utils::copy(reinterpret_cast<void*>(place), data, length);
}

bool Utils::is_relatively_far(const void* pointer, const void* data, const int offset)
{
	const int64_t diff = size_t(data) - (size_t(pointer) + offset);
	const auto small_diff = int32_t(diff);
	return diff != int64_t(small_diff);
}

void Utils::call(void* pointer, void* data)
{
	if (Utils::is_relatively_far(pointer, data))
	{
		throw std::runtime_error("Too far away to create 32bit relative branch");
	}

	auto* patch_pointer = PBYTE(pointer);
	Utils::set<uint8_t>(patch_pointer, 0xE8);
	Utils::set<int32_t>(patch_pointer + 1, int32_t(size_t(data) - (size_t(pointer) + 5)));
}

void Utils::call(const size_t pointer, void* data)
{
	return Utils::call(reinterpret_cast<void*>(pointer), data);
}

void Utils::call(const size_t pointer, const size_t data)
{
	return Utils::call(pointer, reinterpret_cast<void*>(data));
}

void Utils::jump(void* pointer, void* data, const bool use_far)
{
	static const unsigned char jump_data[] = {
		0x48, 0xb8, 0x88, 0x77, 0x66, 0x55, 0x44, 0x33, 0x22, 0x11, 0xff, 0xe0
	};

	if (!use_far && is_relatively_far(pointer, data))
	{
		throw std::runtime_error("Too far away to create 32bit relative branch");
	}

	auto* patch_pointer = PBYTE(pointer);

	if (use_far)
	{
		Utils::copy(patch_pointer, jump_data, sizeof(jump_data));
		Utils::copy(patch_pointer + 2, &data, sizeof(data));
	}
	else
	{
		Utils::set<uint8_t>(patch_pointer, 0xE9);
		Utils::set<int32_t>(patch_pointer + 1, int32_t(size_t(data) - (size_t(pointer) + 5)));
	}
}

void Utils::jump(const size_t pointer, void* data, const bool use_far)
{
	return jump(reinterpret_cast<void*>(pointer), data, use_far);
}

void Utils::jump(const size_t pointer, const size_t data, const bool use_far)
{
	return jump(pointer, reinterpret_cast<void*>(data), use_far);
}

const char* Utils::va(const char* fmt, ...)
{
	char buffer[0x400] = { 0 };
	va_list argList;
	va_start(argList, fmt);
	vsprintf_s(buffer, fmt, argList);
	va_end(argList);
	return buffer;
}

void Utils::nlog(const char* fmt, ...)
{
	va_list ap;
	HWND notepad, edit;
	char buf[256];

	va_start(ap, fmt);
	vsprintf(buf, fmt, ap);
	va_end(ap);
	strcat(buf, "");
	notepad = FindWindowA(NULL, ("Untitled - Notepad"));
	if (!notepad)
		notepad = FindWindowA(NULL, ("*Untitled - Notepad"));

	edit = FindWindowExA(notepad, NULL, "EDIT", NULL);
	SendMessageA(edit, EM_REPLACESEL, 0, (LPARAM)buf);
}