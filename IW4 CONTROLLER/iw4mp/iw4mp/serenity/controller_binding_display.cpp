#include <pch.h>
#include "controller_binding_display.h"

// Root cause (confirmed via decompile of Key_KeynumToString -- symbols.h
// -- cross-checked against a leaked PDB dev build's own version of the
// same function via the mcp__iw4mp-pdb__* IDA project): that dev build's
// Key_KeynumToString has a shortcut for the localized/translate case --
// for a keynum in the ASCII control-code range, if
// Gamepad::Key_IsValidGamePadChar(keynum) is true, it returns a 1-byte
// string containing the raw keynum itself, which is exactly the icon
// glyph code controller_icons.cpp's R_GetCharacterGlyphHook/
// UI_DrawGlyphQuadHook already know how to substitute a controller icon
// for. This x64 retail build's own Key_KeynumToString does NOT have that
// shortcut -- it falls straight from an ASCII-printable-range check into
// a keyname table lookup, and since PC retail's keyname tables have no
// real entries for controller buttons (this project's own established
// finding: the native GPad_*/IN_Gamepads* subsystem was never compiled
// into PC retail at all), an unrecognized controller keynum falls
// through to a "0x%02X"-style hex-string fallback -- exactly the "hex
// value" symptom reported once the icon-rendering/runtime-material
// pipeline was confirmed no longer crashing. This hooks
// Key_KeynumToString to restore the dev build's own intended shortcut
// for real controller keynums, gated on `translate` specifically -- every
// on-screen "what is this action bound to" display (HUD prompts, the
// controls menu) calls this with translate/localized set.
namespace controller_binding_display
{
	namespace
	{
		utils::detour key_keynum_to_string_hook;

		char* KeyKeynumToStringHook(unsigned int keynum, int translate)
		{
			if (translate && Gamepad::Key_IsValidGamePadChar(static_cast<int>(keynum)))
			{
				static char iconString[2];
				iconString[0] = static_cast<char>(keynum);
				iconString[1] = 0;
				return iconString;
			}

			return key_keynum_to_string_hook.invoke<char*>(keynum, translate);
		}

		class component final : public component_interface
		{
		public:
			void post_startup() override
			{
				// Plain Detours attach, no engine call inside -- safe on
				// scheduler::pipeline::async, matching
				// controller_icons.cpp's own hooks (this project's
				// established distinction: pipeline::async is fine for a
				// pure attach; only calls that need to run on the game's
				// real main/render thread, like DB_LoadXAssets was,
				// needed pipeline::renderer instead).
				scheduler::once([]()
					{
						key_keynum_to_string_hook.attach(reinterpret_cast<void*>(Key_KeynumToString.get()), reinterpret_cast<void*>(&KeyKeynumToStringHook));
					}, scheduler::pipeline::async);
			}

			void pre_shutdown() override
			{
				key_keynum_to_string_hook.leak();
			}
		};
	}
}

REGISTER_COMPONENT(controller_binding_display::component)
