#include <pch.h>
#include <algorithm>
#include <cctype>
#include <cstdarg>
#include <string>
#include "controller_icons.h"
#include "runtime_materials.h"

// See controller_icons.h and symbols.h (R_GetCharacterGlyph/UI_DrawGlyphQuad
// comments) for the RE this is built on. Two hooks, same split as the
// reference mod:
//  - R_GetCharacterGlyph: for glyph codes 0-31, resolve against the
//    fonts/gamepadFont icon font instead of whatever font the caller
//    passed (which normally has no real glyph data in that range).
//  - UI_DrawGlyphQuad (this build's per-glyph draw call, not the same code
//    shape as the reference's tess-based RB_DrawCharInSpace, but the same
//    role): for the same glyph-code range, substitute the icon-style
//    Material* in place of the calling text's own material.
// Font/material data is built at runtime in C++ (runtime_materials.cpp),
// not loaded from a zone -- see that file's own top-of-file comment for
// why (the original zone-loading approach hit an unrecoverable
// "Disc read error." deep in this x64 build's own zone-parsing internals,
// root-caused and ultimately abandoned this session).
namespace controller_icons
{
	namespace
	{
		utils::detour r_get_character_glyph_hook;
		utils::detour ui_draw_glyph_quad_hook;

		// Same file-based logging pattern as asset_hooks.cpp's LogToFile
		// (real printf goes nowhere in this project).
		void LogToFile(const char* fmt, ...)
		{
			static FILE* file = nullptr;
			if (!file)
			{
				fopen_s(&file, "controller_icons_debug.log", "a");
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

		// Sourced from runtime_materials.cpp -- built directly in C++ at
		// runtime (a stock already-loaded Material cloned as a template
		// plus a manually created D3D9 texture, and a Font_s/Glyph[]
		// pointing at recovered glyph UV data), NOT loaded from a zone.
		// An earlier version of this function called
		// DB_FindXAssetHeader("fonts/gamepadFont"/"fonts/gamefonts_gamepad")
		// against an embedded serenity_controller_common.ff -- that zone
		// (built by the reference mod's x86 toolchain) hit an
		// unrecoverable "Disc read error." deep in this x64 build's own
		// zone-parsing internals, root-caused this session but ultimately
		// abandoned in favor of runtime construction once an independent
		// x64 controller-icon mod's source (reviewed this session) proved
		// that's the working approach on this exact engine build. See
		// runtime_materials.h for the full rationale.
		Font_s* IconFont()
		{
			return runtime_materials::IconFont();
		}

		// Returns whichever of the 4 built-in styles Gamepad::gpad_style
		// currently selects (settings menu: Rumble & Misc -> Icons) --
		// runtime_materials::IconMaterial() re-reads the dvar every call.
		void* IconMaterial()
		{
			return runtime_materials::IconMaterial();
		}

		// Manual linear scan over the icon font's own glyph table, exactly
		// matching the reference mod's R_GetCharacterGlyph_Process --
		// deliberately NOT reusing this build's own R_GetCharacterGlyph
		// (symbols.h)'s binary-search algorithm here, since that assumes a
		// glyph layout (sorted entries from index 96 on) specific to this
		// engine's own UI fonts, which the reference mod's separately
		// authored gamepadFont asset was never built to match.
		Glyph* FindIconGlyph(Font_s* iconFont, Font_s* originalFont, unsigned int letter)
		{
			if (!iconFont || iconFont->glyphCount <= 0)
			{
				return nullptr;
			}

			int glyphIndex = 0;
			Glyph* glyph = iconFont->glyphs;
			while (glyph->letter != letter)
			{
				if (++glyphIndex >= iconFont->glyphCount)
				{
					return nullptr;
				}
				++glyph;
			}

			// Reference mod's own quirk: "big" HUD fonts (fontName
			// containing "big") shift the face-button icons (key 0-4) 18
			// slots further into the icon font's glyph table -- presumably
			// a second, larger-sized copy of those specific icons stored
			// later in the same asset.
			if (letter <= 4 && originalFont && originalFont->fontName)
			{
				std::string name = originalFont->fontName;
				std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
				if (name.find("big") != std::string::npos)
				{
					glyphIndex += 18;
				}
			}

			return &iconFont->glyphs[glyphIndex];
		}

		Glyph* R_GetCharacterGlyphHook(Font_s* font, unsigned int letter)
		{
			if (letter <= 31)
			{
				if (Glyph* const iconGlyph = FindIconGlyph(IconFont(), font, letter))
				{
					return iconGlyph;
				}
			}

			return r_get_character_glyph_hook.invoke<Glyph*>(font, letter);
		}

		void* UI_DrawGlyphQuadHook(void* material, __int64 a2, __int64 a3, __int64 a4, int a5, int a6, int a7, Glyph* glyph, int a9)
		{
			if (glyph && glyph->letter <= 31)
			{
				if (void* const iconMaterial = IconMaterial())
				{
					material = iconMaterial;
				}
			}

			return ui_draw_glyph_quad_hook.invoke<void*>(material, a2, a3, a4, a5, a6, a7, glyph, a9);
		}

		// Guards attach() against a null target (a pattern that failed to
		// resolve) -- DetourAttach dereferences the target while building a
		// trampoline, so attaching with a null target crashes immediately.
		// Only ever called from the deferred scheduler::once callback below
		// (never directly from post_startup()/DllMain), so the logging here
		// is safe -- see that callback's own comment for why.
		void SafeAttach(utils::detour& hook, void* target, void* replacement, const char* name)
		{
			if (!target)
			{
				LogToFile("[controller-icons] %s: symbol failed to resolve (pattern not found), hook NOT attached\n", name);
				return;
			}

			const auto ok = hook.attach(target, replacement);
			LogToFile("[controller-icons] %s: resolved to %p, attach %s\n", name, target, ok ? "OK" : "FAILED");
		}

		class component final : public component_interface
		{
		public:
			void post_startup() override
			{
				// component_loader::post_startup() (this function) runs
				// synchronously inside DllMain's DLL_PROCESS_ATTACH (see
				// dllmain.cpp), under the loader lock -- calling
				// DetourAttach directly from here was hanging on injection
				// (confirmed: removing an unrelated fopen_s call from this
				// same path did NOT fix it, so the hang is
				// DetourTransactionCommit itself -- thread-suspension
				// contending with the loader lock -- not file I/O).
				// renderer.cpp's EndScene/Reset hooks hit the exact same
				// class of problem for D3D9 device creation and fixed it
				// the same way: defer onto scheduler's async pipeline (a
				// real background thread, started by scheduler::init()
				// just before this runs) so the attach happens after
				// DllMain has already returned and the loader lock is
				// released.
				scheduler::once([]()
					{
						SafeAttach(r_get_character_glyph_hook, reinterpret_cast<void*>(R_GetCharacterGlyph.get()), reinterpret_cast<void*>(&R_GetCharacterGlyphHook), "R_GetCharacterGlyph");
						SafeAttach(ui_draw_glyph_quad_hook, reinterpret_cast<void*>(UI_DrawGlyphQuad.get()), reinterpret_cast<void*>(&UI_DrawGlyphQuadHook), "UI_DrawGlyphQuad");
					}, scheduler::pipeline::async);
			}

			void pre_shutdown() override
			{
				r_get_character_glyph_hook.leak();
				ui_draw_glyph_quad_hook.leak();
			}
		};
	}
}

REGISTER_COMPONENT(controller_icons::component)
