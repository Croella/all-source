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

	// Persists this mod's OWN dvars across restarts without the native
	// engine's help. DVAR_ARCHIVE alone isn't enough for a dvar this mod
	// registers itself: that flag only marks a dvar as "should be written
	// to config_mp.cfg", but the actual write is native code inlined into
	// the engine's own frame loop, gated behind a flag
	// (byte_1BDAB98 -- see symbols.h's provenance notes for the general
	// approach used to find things like this) that nothing in this retail
	// build ever sets -- confirmed by decompiling every reference to it.
	// The native save path is dead code here, same as the rest of the
	// menu/gamepad subsystem this port routes around, so this is a
	// minimal, fully independent replacement: plain "<name> <value>"
	// lines in our own file, no dependency on the engine's config/exec
	// system at all.
	//
	// Writes the CURRENT value of every dvar in `vars` to `filename`
	// (overwriting it). Pass every dvar the caller cares about every
	// call -- this has no notion of "only what changed".
	static void SaveVars(const char* filename, Var* const* vars, size_t count);

	// Reverse of SaveVars: reads `filename` (a no-op if it doesn't exist
	// yet -- first run, or a fresh install with nothing saved) and
	// re-applies each saved line by matching its name against `vars` and
	// calling that entry's set() with the type-appropriate parsed value.
	// Call once at startup, after every dvar in `vars` is already
	// registered (a lookup for a dvar that doesn't exist yet won't find
	// anything to apply the saved value to).
	static void LoadVars(const char* filename, Var* const* vars, size_t count);
};
