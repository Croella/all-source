#pragma once

template <typename T>
class symbol
{
public:
	symbol(const size_t mp_address)
		: mp_object_(reinterpret_cast<T*>(mp_address))
	{
	}

	T* get() const
	{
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
	T* mp_object_;
};