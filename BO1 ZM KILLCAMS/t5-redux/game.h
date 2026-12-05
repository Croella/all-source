#pragma once

template <typename T>
class symbol
{
public:
	symbol(const size_t sp_address)
		: sp_object_(reinterpret_cast<T*>(sp_address))
	{
	}

	T* get() const
	{
		return sp_object_;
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
	T* sp_object_;
};

static symbol<dvar_t* (const char*)> Dvar_FindVar{ 0x5AE810 };

namespace game
{
	constexpr std::uintptr_t build_check_addr = 0xA31FB4;
	constexpr const char* build_check_string = "CL_GetSnapshot: truncated %i entities to %i\n";

	inline bool is_supported_build()
	{
		const auto* const text = reinterpret_cast<const char*>(build_check_addr);
		MEMORY_BASIC_INFORMATION mbi{};
		const bool readable = VirtualQuery(text, &mbi, sizeof(mbi)) == sizeof(mbi)
			&& mbi.State == MEM_COMMIT
			&& (mbi.Protect & (PAGE_READONLY | PAGE_READWRITE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE)) != 0
			&& (mbi.Protect & PAGE_GUARD) == 0;
		return readable && std::strncmp(text, build_check_string, std::strlen(build_check_string) + 1) == 0;
	}
}
