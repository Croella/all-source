#include <pch.h>
#include <cstdarg>
#include "action_slot_dpad_hud.h"
#include "runtime_materials.h"

// See action_slot_dpad_hud.h and symbols.h's CG_DrawPlayerActionSlot/
// RB_DrawCharacterAtPosition comments for the full RE this is built on.
// Draws a small D-pad-direction icon badge on each of the 4 action-slot
// HUD icons, via RB_DrawCharacterAtPosition (sub_4DEC0) -- NOT the
// action-slot's own icon-draw primitive (sub_F4190), which has genuine
// unresolved parameter-count ambiguity (see its own symbols.h comment).
// RB_DrawCharacterAtPosition is safe to call with a controller-icon
// letter code (20-23 = DPAD_UP/DOWN/LEFT/RIGHT) because letters 0-31
// unconditionally route through this project's OWN already-proven
// R_GetCharacterGlyphHook/UI_DrawGlyphQuadHook substitution logic
// (controller_icons.cpp) regardless of the font/material passed in --
// this reuses 100% already-validated code paths rather than replicating
// native rendering math ourselves. The hook always calls the real
// CG_DrawPlayerActionSlot original unconditionally first, and the badge
// draw only happens AFTER that (matching the "never skip/alter the
// stock function's own control flow" constraint this whole feature was
// designed around, following the reference mod's own "live
// controller-input regression" cautionary history).
namespace action_slot_dpad_hud
{
	namespace
	{
		void LogToFile(const char* fmt, ...)
		{
			static FILE* file = nullptr;
			if (!file)
			{
				fopen_s(&file, "action_slot_dpad_hud_debug.log", "a");
			}
			if (!file)
			{
				return;
			}

			va_list args;
			va_start(args, fmt);
			vfprintf(file, fmt, args);
			va_end(args);
			fflush(file);
		}

		utils::detour cg_draw_player_action_slot_hook;

		const char* DPadDirectionName(unsigned int actionSlotIndex)
		{
			switch (actionSlotIndex)
			{
			case 0: return "DPAD_UP (actionslot 1)";
			case 1: return "DPAD_DOWN (actionslot 2)";
			case 2: return "DPAD_LEFT (actionslot 3)";
			case 3: return "DPAD_RIGHT (actionslot 4)";
			default: return "out-of-range";
			}
		}

		__int64 CGDrawPlayerActionSlotHook(unsigned int localClientNum, void* rect, float textAlignX, float textAlignY,
			unsigned int actionSlotIndex, float* color, __int64 font, int textAlignMode, int alignOrg, int alignScreen)
		{
			// Always call the real original FIRST and unconditionally --
			// this hook must never skip or alter the stock function's own
			// control flow/side effects. Everything below is pure
			// diagnostic observation of the already-computed real result.
			const __int64 result = cg_draw_player_action_slot_hook.invoke<__int64>(
				localClientNum, rect, textAlignX, textAlignY, actionSlotIndex, color, font, textAlignMode, alignOrg, alignScreen);

			static bool loggedIndex[4]{};
			if (actionSlotIndex < 4 && !loggedIndex[actionSlotIndex])
			{
				loggedIndex[actionSlotIndex] = true;
				const float* const rectFloats = static_cast<const float*>(rect);
				LogToFile("[action-slot-dpad] actionSlotIndex=%u (%s) first fired: localClientNum=%u rect={%f,%f,%f,%f} textAlign={%f,%f}\n",
					actionSlotIndex, DPadDirectionName(actionSlotIndex), localClientNum,
					rect ? rectFloats[0] : 0.0f, rect ? rectFloats[1] : 0.0f, rect ? rectFloats[2] : 0.0f, rect ? rectFloats[3] : 0.0f,
					textAlignX, textAlignY);
			}

			// The actual badge draw, AFTER the original has already fully
			// run and returned -- purely additive, never gates/replaces
			// anything the stock call already did above. Skips cleanly
			// (no draw, no crash) if the icon material isn't built yet
			// (runtime_materials::EnsureBuilt hasn't completed) or `rect`
			// is null, rather than ever passing a null material through
			// to a native draw call.
			if (actionSlotIndex < 4 && rect)
			{
				if (void* const iconMaterial = runtime_materials::IconMaterial())
				{
					// rectDef_s{x,y,w,h} (structs.h) -- badge placed at the
					// icon's own bottom-right corner, well inside its
					// bounds (0.6 of width/height from the top-left) so it
					// reads as a small corner badge rather than
					// overlapping the main icon's center.
					const float* const r = static_cast<const float*>(rect);
					const float badgeX = r[0] + r[2] * 0.6f;
					const float badgeY = r[1] + r[3] * 0.6f;
					const unsigned char letter = static_cast<unsigned char>(20 + actionSlotIndex); // DPAD_UP..RIGHT (runtime_materials.cpp kIconGlyphs)

					// font/color are don't-cares for letters 0-31 (always
					// substituted by this project's own glyph/material
					// hooks -- see this file's top-of-file comment) beyond
					// needing to be non-null/well-formed for the pass-
					// through arithmetic in RB_DrawCharacterAtPosition
					// itself; reusing the real `font` this hook already
					// received (a genuine, non-null pointer the stock
					// call just used) is safer than fabricating one.
					RB_DrawCharacterAtPosition(iconMaterial, letter, badgeX, badgeY, 0.0f, 0.0f,
						reinterpret_cast<void*>(font), 0.5f, 0.5f, -1);
				}
			}

			return result;
		}

		void SafeAttach(utils::detour& hook, void* target, void* replacement, const char* name)
		{
			if (!target)
			{
				LogToFile("[action-slot-dpad] %s: symbol failed to resolve, hook NOT attached\n", name);
				return;
			}

			const auto ok = hook.attach(target, replacement);
			LogToFile("[action-slot-dpad] %s: resolved to %p, attach %s\n", name, target, ok ? "OK" : "FAILED");
		}

		class component final : public component_interface
		{
		public:
			void post_startup() override
			{
				// Pure Detours attach, no engine call inside -- safe on
				// scheduler::pipeline::async, matching controller_icons.cpp's
				// own already-proven-safe hook-attach pattern (post_startup()
				// runs synchronously inside DllMain under the loader lock;
				// attaching directly from there hung/crashed repeatedly
				// earlier this session for OTHER hooks in this project).
				scheduler::once([]()
					{
						SafeAttach(cg_draw_player_action_slot_hook, reinterpret_cast<void*>(CG_DrawPlayerActionSlot.get()),
							reinterpret_cast<void*>(&CGDrawPlayerActionSlotHook), "CG_DrawPlayerActionSlot");
					}, scheduler::pipeline::async);
			}

			void pre_shutdown() override
			{
				cg_draw_player_action_slot_hook.leak();
			}
		};
	}
}

REGISTER_COMPONENT(action_slot_dpad_hud::component)
