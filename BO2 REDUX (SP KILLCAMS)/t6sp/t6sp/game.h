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

static symbol<dvar_t* (const char*)> Dvar_FindVar{ 0x746E50 };
static symbol<int(scriptInstance_t inst)> Scr_GetNumParam{ 0x7EC950 };
static symbol<void(int localClientNum, const char* text)> Cbuf_AddText{ 0x6D0EE0 };
static symbol<void(scriptInstance_t inst, const char* value)> Scr_AddString{ 0x7ECC00 };
static symbol<const char*(scriptInstance_t inst, int index)> Scr_GetString{ 0x7F2330 };