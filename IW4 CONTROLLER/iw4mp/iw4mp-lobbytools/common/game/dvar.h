#pragma once

class Dvar
{
public:
	class Var
	{
	public:
		Var() : dvar_(nullptr) {}
		Var(const Var& obj) { this->dvar_ = obj.dvar_; }
		Var(dvar_t* dvar) : dvar_(dvar) {}
		Var(const std::string& dvarName);

		template<typename T> T get();

		void set(const char* string);
		void set(const std::string& string);

		void set(int integer);
		void set(float value);
		void set(bool enabled);

		void setRaw(int integer);
		void setRaw(float value);
		void setRaw(bool enabled);

	private:
		dvar_t* dvar_;
	};

	// Only strings and bools use this type of declaration
	template<typename T> static Var Register(const char* dvarName, T value, std::uint16_t flag, const char* description);
	template<typename T> static Var Register(const char* dvarName, T value, T min, T max, std::uint16_t flag, const char* description);
};
