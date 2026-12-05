#include <pch.h>
#include "dvar.h"

Dvar::Var::Var(const std::string& dvarName)
	: dvar_(Dvar_FindVar(dvarName.data()))
{
	// If the dvar can't be found it will be registered as an empty string dvar
	if (!this->dvar_)
	{
		this->dvar_ = const_cast<dvar_t*>(Dvar_SetFromStringByNameFromSource(dvarName.data(), "", DVAR_SOURCE_INTERNAL));
	}
}

template <> dvar_t* Dvar::Var::get()
{
	return this->dvar_;
}

template <> const char* Dvar::Var::get()
{
	if (!this->dvar_)
	{
		return "";
	}

	if (this->dvar_->type == DVAR_TYPE_STRING || this->dvar_->type == DVAR_TYPE_ENUM)
	{
		if (this->dvar_->current.string)
		{
			return this->dvar_->current.string;
		}
	}

	return "";
}

template <> int Dvar::Var::get()
{
	if (!this->dvar_)
	{
		return 0;
	}

	if (this->dvar_->type == DVAR_TYPE_INT || this->dvar_->type == DVAR_TYPE_ENUM)
	{
		return this->dvar_->current.integer;
	}

	return 0;
}

template <> unsigned int Dvar::Var::get()
{
	if (!this->dvar_)
	{
		return 0;
	}

	if (this->dvar_->type == DVAR_TYPE_INT)
	{
		return this->dvar_->current.unsignedInt;
	}

	return 0;
}

template <> float Dvar::Var::get()
{
	if (!this->dvar_)
	{
		return 0.f;
	}

	if (this->dvar_->type == DVAR_TYPE_FLOAT)
	{
		return this->dvar_->current.value;
	}

	return 0.f;
}

template <> bool Dvar::Var::get()
{
	if (!this->dvar_)
	{
		return false;
	}

	if (this->dvar_->type == DVAR_TYPE_BOOL)
	{
		return this->dvar_->current.enabled;
	}

	return false;
}

template <> std::string Dvar::Var::get()
{
	return this->get<const char*>();
}

void Dvar::Var::set(const char* string)
{
	assert(string);
	assert(this->dvar_->type == DVAR_TYPE_STRING);

	if (this->dvar_)
	{
		Dvar_SetString(this->dvar_, string);
	}
}

void Dvar::Var::set(const std::string& string)
{
	this->set(string.data());
}

void Dvar::Var::set(int integer)
{
	assert(this->dvar_->type == DVAR_TYPE_INT);

	if (this->dvar_)
	{
		Dvar_SetInt(this->dvar_, integer);
	}
}

void Dvar::Var::set(float value)
{
	assert(this->dvar_->type == DVAR_TYPE_FLOAT);

	if (this->dvar_)
	{
		Dvar_SetFloat(this->dvar_, value);
	}
}

void Dvar::Var::set(bool enabled)
{
	assert(this->dvar_->type == DVAR_TYPE_BOOL);

	if (this->dvar_)
	{
		Dvar_SetBool(this->dvar_, enabled);
	}
}

void Dvar::Var::setRaw(int integer)
{
	assert(this->dvar_->type == DVAR_TYPE_INT);

	if (this->dvar_)
	{
		this->dvar_->current.integer = integer;
		this->dvar_->latched.integer = integer;
	}
}

void Dvar::Var::setRaw(float value)
{
	assert(this->dvar_->type == DVAR_TYPE_FLOAT);

	if (this->dvar_)
	{
		this->dvar_->current.value = value;
		this->dvar_->latched.value = value;
	}
}

void Dvar::Var::setRaw(bool enabled)
{
	assert(this->dvar_->type == DVAR_TYPE_BOOL);

	if (this->dvar_)
	{
		this->dvar_->current.enabled = enabled;
		this->dvar_->latched.enabled = enabled;
	}
}

template<> Dvar::Var Dvar::Register(const char* dvarName, bool value, std::uint16_t flag, const char* description)
{
	return Dvar_RegisterBool(dvarName, value, flag, description);
}

template<> Dvar::Var Dvar::Register(const char* dvarName, const char* value, std::uint16_t flag, const char* description)
{
	return Dvar_RegisterString(dvarName, value, flag, description);
}

template<> Dvar::Var Dvar::Register(const char* dvarName, int value, int min, int max, std::uint16_t flag, const char* description)
{
	return Dvar_RegisterInt(dvarName, value, min, max, flag, description);
}

template<> Dvar::Var Dvar::Register(const char* dvarName, float value, float min, float max, std::uint16_t flag, const char* description)
{
	return Dvar_RegisterFloat(dvarName, value, min, max, flag, description);
}
