#include <pch.h>
#include <array>
#include <cstdarg>
#include <cstdlib>
#include <cstring>
#include <vector>
#include "runtime_materials.h"
#include "resource_reader.h"
#include "resources.h"

// See runtime_materials.h for the full rationale. Struct offsets below
// (GfxImage/Material/MaterialTextureDef) are NOT independently re-derived
// by this project's own decompile -- they're taken from the independent
// reference mod's own IDA analysis (source reviewed this session, not part
// of this repo), which itself cites "IDA confirmed" for each one. Treat
// them with the same confidence as any single-source, unverified-by-us
// claim elsewhere in this codebase; this is intentionally raw-byte-poked
// (not typed structs in structs.h) to keep that distinction visible rather
// than presenting borrowed offsets as this project's own confirmed layout.
namespace runtime_materials
{
	namespace
	{
		// Same file-based logging pattern as asset_hooks.cpp's LogToFile
		// (real printf goes nowhere in this project).
		void LogToFile(const char* fmt, ...)
		{
			static FILE* file = nullptr;
			if (!file)
			{
				fopen_s(&file, "runtime_materials_debug.log", "a");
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

		std::atomic<bool> g_built{ false };
		Font_s* g_iconFont = nullptr;

		// Exact logical glyph records for the controller-icon range (letter
		// codes 0-31), independently cross-checked this session between two
		// sources that agree exactly: this project's own zone-converter
		// tool (dumpzone against the preserved x86-original
		// serenity_controller_common_x86_original.ff) and the independent
		// x64 reference mod's own "kDiagnosticGlyphs" array (its own
		// comment: "Exact logical records recovered from the legacy IW4
		// zone" -- the SAME legacy zone this project's reference mod also
		// originates from). Agreement between two independently-derived
		// sources is strong evidence this data is correct. Shared across
		// all 4 icon styles -- only the material (texture) differs per
		// style, never the glyph/UV layout.
		constexpr Glyph kIconGlyphs[22] =
		{
			{1,0,-29,32,32,32,.53125f,.07f,.58984375f,.37f},
			{2,0,-29,32,32,32,.59765625f,.07f,.65625f,.37f},
			{3,0,-29,32,32,32,.6640625f,.07f,.72265625f,.37f},
			{4,0,-29,32,32,32,.73046875f,.07f,.7890625f,.37f},
			{5,0,-29,32,32,32,.7988281f,.07f,.8535156f,.37f},
			{6,0,-29,32,32,32,.8652344f,.07f,.9199219f,.37f},
			{14,0,-27,32,32,27,.9277344f,.43f,.9902344f,.67f},
			{15,0,-27,32,32,27,.9277344f,.1f,.9902344f,.34f},
			{16,0,-31,54,54,33,.39648438f,.4f,.49804688f,.72f},
			{17,0,-31,54,54,33,.39648438f,.05f,.49804688f,.37f},
			{18,0,-29,32,32,32,.53125f,.41f,.58984375f,.7f},
			{19,0,-29,32,32,32,.59765625f,.41f,.65625f,.7f},
			{20,0,-29,32,32,32,.6640625f,.4f,.72265625f,.7f},
			{21,0,-29,32,32,32,.73046875f,.4f,.7890625f,.7f},
			{22,0,-29,32,32,32,.796875f,.4f,.85546875f,.7f},
			{23,0,-29,32,32,32,.86328125f,.4f,.921875f,.7f},
			{24,0,-26,43,43,22,.265625f,.6f,.3671875f,.92f},
			{25,0,-43,42,42,42,.09765625f,.58f,.17578125f,.98f},
			{1,0,-43,42,42,42,.009765625f,.17f,.083984375f,.55f},
			{2,0,-43,42,42,42,.099609375f,.17f,.17382812f,.55f},
			{3,0,-43,42,42,42,.18945312f,.17f,.26367188f,.55f},
			{4,0,-43,42,42,42,.27929688f,.17f,.35351562f,.55f},
		};

		constexpr UINT kStyleTextureWidth = 512;
		constexpr UINT kStyleTextureHeight = 100;

		// 512x100 DXT5's exact payload size: ceil(512/4)*ceil(100/4)*16 =
		// 128*25*16 = 51200 bytes, identical across all 4 styles (confirmed
		// by inspecting all 4 embedded .iwi files directly). The HEADER
		// size is NOT identical, though -- confirmed by inspecting the raw
		// bytes: gamefonts_gamepad_360.iwi/gamefonts_gamepad_ps3.iwi are
		// IWI version 8 with a 32-byte header (51232 = 32 + 51200), but
		// gamefonts_gamepad_xb1.iwi/gamefonts_gamepad_ps5.iwi are IWI
		// version 6 with a 28-byte header (51228 = 28 + 51200) -- the
		// version-6 header drops one 4-byte field version 8 has. Computing
		// header size as (fileSize - payloadSize) per file, rather than
		// assuming every style shares the 360/ps3 pair's 32-byte header,
		// avoids silently misaligning the xb1/ps5 DXT5 block data by 4
		// bytes.
		constexpr size_t kDxt5PayloadSize = (kStyleTextureWidth / 4) * ((kStyleTextureHeight + 3) / 4) * 16;

		IDirect3DTexture9* CreateStyleTexture(IDirect3DDevice9* device, int resourceId, const char* styleName)
		{
			ResourceReader reader(resourceId);
			const size_t size = reader.GetSize();
			if (size <= kDxt5PayloadSize)
			{
				LogToFile("[runtime-materials] %s: .iwi resource missing/too small (size=%zu)\n", styleName, size);
				return nullptr;
			}

			const size_t headerSize = size - kDxt5PayloadSize;

			std::vector<unsigned char> bytes(size);
			reader.Read(bytes.data(), size);

			IDirect3DTexture9* texture = nullptr;
			const HRESULT created = device->CreateTexture(kStyleTextureWidth, kStyleTextureHeight, 1, 0, D3DFMT_DXT5, D3DPOOL_MANAGED, &texture, nullptr);
			if (FAILED(created) || !texture)
			{
				LogToFile("[runtime-materials] %s: CreateTexture failed, hr=0x%08lX\n", styleName, static_cast<unsigned long>(created));
				return nullptr;
			}

			D3DLOCKED_RECT locked{};
			const HRESULT lockedHr = texture->LockRect(0, &locked, nullptr, 0);
			if (FAILED(lockedHr) || !locked.pBits)
			{
				LogToFile("[runtime-materials] %s: LockRect failed, hr=0x%08lX\n", styleName, static_cast<unsigned long>(lockedHr));
				texture->Release();
				return nullptr;
			}

			const unsigned char* const source = bytes.data() + headerSize;
			const size_t sourcePitch = (kStyleTextureWidth / 4) * 16; // DXT5: 16 bytes per 4x4 block
			const size_t rows = (kStyleTextureHeight + 3) / 4;
			const size_t sourceBytesAvailable = size - headerSize;
			const size_t destPitch = static_cast<size_t>(std::abs(locked.Pitch));
			auto* const destination = static_cast<unsigned char*>(locked.pBits);

			for (size_t row = 0; row < rows; ++row)
			{
				const size_t srcOffset = row * sourcePitch;
				if (srcOffset + sourcePitch > sourceBytesAvailable)
				{
					LogToFile("[runtime-materials] %s: .iwi payload shorter than expected, stopped at row %zu of %zu\n", styleName, row, rows);
					break;
				}
				std::memcpy(destination + row * destPitch, source + srcOffset, sourcePitch);
			}

			texture->UnlockRect(0);
			LogToFile("[runtime-materials] %s: texture built, headerSize=%zu\n", styleName, headerSize);
			return texture;
		}

		// entry+8 holds the real header pointer -- see symbols.h's
		// DB_AllocXAssetEntry comment for the confirmed (via decompile of
		// this build's own sub_12CDE0) entry-struct shape.
		void* AllocAssetHeader(unsigned int type, char zoneId)
		{
			void* const entry = DB_AllocXAssetEntry(type, zoneId);
			if (!entry)
			{
				return nullptr;
			}
			return *reinterpret_cast<void**>(static_cast<unsigned char*>(entry) + 8);
		}

		// Copied from the independent reference mod's own live-tested
		// constant for this exact allocation call -- NOT independently
		// re-derived against iw4mp_2013 (its actual meaning, e.g. which
		// zone-table slot 32 refers to, wasn't traced this session).
		constexpr char kRuntimeZoneId = 32;

		// x64 MaterialTextureDef, per the reference mod's own "IDA
		// confirmed" struct (unverified independently by this project) --
		// see this file's own top-of-file caveat.
		struct RuntimeMaterialTextureDef
		{
			std::uint32_t nameHash;
			std::uint8_t nameStart;
			std::uint8_t nameEnd;
			std::uint8_t samplerState;
			std::uint8_t semantic;
			void* image;
		};
		static_assert(sizeof(RuntimeMaterialTextureDef) == 16);

		// One style's full set of runtime-built assets. A separate
		// RuntimeMaterialTextureDef per style (not one shared global) --
		// each style's Material::+0x60 points at its OWN copy, so building
		// style B doesn't retarget style A's already-built material.
		struct StyleAssets
		{
			int resourceId;
			const char* imageName;
			const char* materialName;
			void* material = nullptr;
			RuntimeMaterialTextureDef textureDef{};
		};

		std::array<StyleAssets, 4> g_styles
		{ {
			{ IDR_GAMEFONTS_GAMEPAD_360_IWI, "gamefonts_gamepad_360_runtime", "fonts/gamefonts_gamepad_360_runtime" },
			{ IDR_GAMEFONTS_GAMEPAD_PS3_IWI, "gamefonts_gamepad_ps3_runtime", "fonts/gamefonts_gamepad_ps3_runtime" },
			{ IDR_GAMEFONTS_GAMEPAD_XB1_IWI, "gamefonts_gamepad_xb1_runtime", "fonts/gamefonts_gamepad_xb1_runtime" },
			{ IDR_GAMEFONTS_GAMEPAD_PS5_IWI, "gamefonts_gamepad_ps5_runtime", "fonts/gamefonts_gamepad_ps5_runtime" },
		} };

		// Builds one style's Material+GfxImage pair by cloning an EXISTING,
		// already-loaded stock material as a byte-for-byte template (120
		// bytes -- the reference mod's own confirmed Material size for
		// this purpose) and only overwriting the name and texture-table
		// entry's image pointer. "fonts/gamefonts_pc" is the reference
		// mod's own load-bearing choice of stock template material --
		// this exact name doesn't appear as a literal string anywhere in
		// iw4mp_2013 (expected: asset names referenced from menu/UI zone
		// data aren't necessarily hardcoded in the exe), so unlike every
		// other symbol/offset in this project, its validity rests on the
		// reference mod's own live testing, not an independent
		// confirmation here -- if DB_FindXAssetHeader returns null for it,
		// this whole path fails cleanly (logged, returns nullptr) rather
		// than crashing. Looked up once per style call rather than cached
		// across calls -- DB_FindXAssetHeader is already an engine-side
		// lookup/cache, so a second call for the same name is cheap.
		void* BuildStyleMaterial(IDirect3DDevice9* device, StyleAssets& style)
		{
			void* const stockMaterial = DB_FindXAssetHeader(ASSET_TYPE_MATERIAL, "fonts/gamefonts_pc");
			if (!stockMaterial)
			{
				LogToFile("[runtime-materials] %s: stock material \"fonts/gamefonts_pc\" not found -- DB_FindXAssetHeader returned null\n", style.imageName);
				return nullptr;
			}

			IDirect3DTexture9* const texture = CreateStyleTexture(device, style.resourceId, style.imageName);
			if (!texture)
			{
				return nullptr;
			}

			void* const imageHeader = AllocAssetHeader(ASSET_TYPE_IMAGE, kRuntimeZoneId);
			if (!imageHeader)
			{
				LogToFile("[runtime-materials] %s: GfxImage allocation failed\n", style.imageName);
				texture->Release();
				return nullptr;
			}

			auto* const imageBytes = static_cast<unsigned char*>(imageHeader);
			*reinterpret_cast<IDirect3DTexture9**>(imageBytes + 0x00) = texture;
			imageBytes[0x08] = 3;       // 2D map type
			imageBytes[0x09] = 0;
			imageBytes[0x0A] = 0;
			imageBytes[0x0C] = 1;       // one mip level
			imageBytes[0x0D] = 0x0D;    // IW4 DXT5 format tag
			imageBytes[0x0E] = 0;
			imageBytes[0x0F] = 0;
			*reinterpret_cast<std::uint32_t*>(imageBytes + 0x10) = 0;
			*reinterpret_cast<std::uint16_t*>(imageBytes + 0x18) = static_cast<std::uint16_t>(kStyleTextureWidth);
			*reinterpret_cast<std::uint16_t*>(imageBytes + 0x1A) = static_cast<std::uint16_t>(kStyleTextureHeight);
			*reinterpret_cast<std::uint16_t*>(imageBytes + 0x1C) = 1;
			*reinterpret_cast<const char**>(imageBytes + 0x20) = style.imageName;

			void* const materialHeader = AllocAssetHeader(ASSET_TYPE_MATERIAL, kRuntimeZoneId);
			if (!materialHeader)
			{
				LogToFile("[runtime-materials] %s: Material allocation failed\n", style.imageName);
				texture->Release();
				return nullptr;
			}

			std::memcpy(materialHeader, stockMaterial, 120);
			*reinterpret_cast<const char**>(static_cast<unsigned char*>(materialHeader) + 0x00) = style.materialName;

			auto* const stockTable = *reinterpret_cast<RuntimeMaterialTextureDef**>(static_cast<unsigned char*>(materialHeader) + 0x60);
			const auto stockTextureCount = *reinterpret_cast<unsigned char*>(static_cast<unsigned char*>(materialHeader) + 0x50);
			if (!stockTable || stockTextureCount == 0)
			{
				LogToFile("[runtime-materials] %s: stock material's own texture table is empty -- can't clone it\n", style.imageName);
				texture->Release();
				return nullptr;
			}

			style.textureDef = *stockTable;
			style.textureDef.image = imageHeader;
			*reinterpret_cast<RuntimeMaterialTextureDef**>(static_cast<unsigned char*>(materialHeader) + 0x60) = &style.textureDef;

			LogToFile("[runtime-materials] %s: built material=%p image=%p texture=%p\n", style.imageName, materialHeader, imageHeader, static_cast<void*>(texture));
			return materialHeader;
		}

		Font_s g_iconFontStorage{};

		// Font_s::material/glowMaterial are left null -- this Font_s is
		// only ever consulted by controller_icons.cpp's own FindIconGlyph
		// (a manual linear scan over glyphs[]/glyphCount), never handed to
		// the engine's own text-draw code as "the current font" (only the
		// Glyph* it resolves to is substituted in), so those two fields
		// are never read.
		Font_s* BuildIconFont()
		{
			g_iconFontStorage.fontName = "fonts/gamepadFont_runtime";
			g_iconFontStorage.pixelHeight = 32;
			g_iconFontStorage.glyphCount = static_cast<int>(std::size(kIconGlyphs));
			g_iconFontStorage.material = nullptr;
			g_iconFontStorage.glowMaterial = nullptr;
			g_iconFontStorage.glyphs = const_cast<Glyph*>(kIconGlyphs);
			return &g_iconFontStorage;
		}
	}

	void EnsureBuilt(IDirect3DDevice9* device)
	{
		if (g_built.exchange(true, std::memory_order_acq_rel))
		{
			return;
		}

		LogToFile("[runtime-materials] EnsureBuilt: building runtime controller-icon assets\n");

		for (auto& style : g_styles)
		{
			style.material = BuildStyleMaterial(device, style);
		}

		g_iconFont = BuildIconFont();

		LogToFile("[runtime-materials] EnsureBuilt done: font=%p, materials=[%p,%p,%p,%p]\n",
			static_cast<void*>(g_iconFont), g_styles[0].material, g_styles[1].material, g_styles[2].material, g_styles[3].material);
	}

	void* IconMaterial()
	{
		auto index = Gamepad::gpad_style.get<int>();
		if (index < 0 || static_cast<size_t>(index) >= g_styles.size())
		{
			index = 0;
		}
		return g_styles[static_cast<size_t>(index)].material;
	}

	Font_s* IconFont()
	{
		return g_iconFont;
	}
}
