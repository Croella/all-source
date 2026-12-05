#pragma once
#include <cstdint>

// 32-bit (x86) struct layouts as the original MW2/IW4 zone-building
// toolchain emitted them. SOURCE: cross-checked against TWO independent
// open-source reimplementations -- ZoneTool (github.com/ZoneTool/zonetool)
// and, where they disagreed, OpenAssetTools
// (github.com/Laupetin/OpenAssetTools, the more actively-maintained,
// format-accuracy-focused project) -- and then VERIFIED against the real
// decompressed bytes of iw4mp/serenity/assets/serenity_controller_common.ff
// wherever noted below. Where ZoneTool and OpenAssetTools disagreed
// (Material, confirmed this pass), OpenAssetTools' layout is the one that
// matched the real bytes exactly; ZoneTool's did not (it declares
// subRendererIndex/rendererIndex/unknown fields and a 2-byte cameraRegion
// that aren't actually present -- the real layout has a GfxDrawSurf/
// hashIndex pair instead, and a 1-byte cameraRegion). Treat anything marked
// "NOT independently byte-verified" below as a well-founded but unconfirmed
// starting point, same as this project's own general convention for
// not-yet-decompiled game structs (see iw4mp/common/game/structs.h).
namespace iw4_x86
{
#pragma pack(push, 1)
	// BYTE-VERIFIED (Glyph): iw4mp/common/game/structs.h's independently
	// decompile-confirmed x64 Glyph has s0 at offset 8, not 7 -- one
	// explicit reserved byte here (this struct is pack(1)'d, so this isn't
	// compiler padding, it's a real unused byte in the format).
	struct Glyph
	{
		uint16_t letter;
		int8_t x0;
		int8_t y0;
		uint8_t dx;
		uint8_t pixelWidth;
		uint8_t pixelHeight;
		uint8_t _reserved;
		float s0;
		float t0;
		float s1;
		float t1;
	};
	static_assert(sizeof(Glyph) == 24);
#pragma pack(pop)

	// Natural x86 (4-byte) alignment -- fontName/material/glowMaterial/
	// glyphs are all 4-byte pointers/placeholders on this side.
	struct Font_s
	{
		uint32_t fontName;     // char* (stream offset/placeholder, not a live pointer)
		int32_t pixelHeight;
		int32_t glyphCount;
		uint32_t material;     // Material*
		uint32_t glowMaterial; // Material*
		uint32_t glyphs;       // Glyph*
	};
	static_assert(sizeof(Font_s) == 24);

	// BYTE-VERIFIED against the real sample (the 3 IMAGE assets, e.g. the
	// "hud_dpad_ps3" GfxImage at zone-stream offset 0x66A): texture/name
	// both read as -1 placeholders at exactly the offsets below, and
	// width=height=depth=1 (a streamed/deferred-load placeholder texture,
	// real pixel dims filled in at .iwi-load time, not zone-load time).
	// Matches OpenAssetTools' GfxImage exactly; does NOT match this
	// project's OWN earlier structs.h GfxImage guess (different field
	// composition entirely) -- that guess was wrong, this is confirmed.
	struct GfxImage
	{
		uint32_t texture;        // GfxTexture (union; only ptr-sized member matters for layout) -- GfxImageLoadDef*
		uint8_t mapType;
		uint8_t semantic;
		uint8_t category;
		uint8_t useSrgbReads;    // bool
		uint8_t picmip[2];
		uint8_t noPicmip;        // bool
		int8_t track;
		int32_t cardMemory[2];   // CardMemory::platform[2]
		uint16_t width;
		uint16_t height;
		uint16_t depth;
		uint8_t delayLoadPixels; // bool
		uint8_t _pad;            // 1 byte to 4-align `name`
		uint32_t name;           // char*
	};
	static_assert(sizeof(GfxImage) == 32);

	// BYTE-VERIFIED against the real sample (all 4 MATERIAL assets, e.g.
	// "fonts/gamefonts_gamepad" at zone-stream offset 0x6A7): info.name
	// reads as -1 immediately at struct start; info.drawSurf (offset 8,
	// 8 bytes) reads as all-zero, matching OpenAssetTools' own comment
	// "seems to be zeroed when loading" EXACTLY; cameraRegion is
	// confirmed a SINGLE byte (offset 76), not two; techniqueSet (offset
	// 80) decoded to a non-(-1) "block-tagged" value (0x3000001D for the
	// gamepad material) rather than a simple sequential stream offset --
	// this is a CROSS-ASSET reference (to the zone's own separate
	// TECHNIQUE_SET XAsset entry), not "data immediately following this
	// struct" the way `name`/`textureTable`/`stateBitsTable` are. See
	// main.cpp's conversion code for how these two different reference
	// kinds are handled differently.
	struct MaterialInfo
	{
		uint32_t name;                  // char*, offset 0
		uint8_t gameFlags;
		uint8_t sortKey;
		uint8_t textureAtlasRowCount;
		uint8_t textureAtlasColumnCount;
		uint64_t drawSurf;               // GfxDrawSurf union/bitfield, 8-byte aligned, confirmed all-zero in every sample instance
		uint32_t surfaceTypeBits;
		uint16_t hashIndex;
		uint16_t _pad;                   // trailing pad to keep struct size an 8-byte multiple
	};
	static_assert(sizeof(MaterialInfo) == 24);

	struct Material
	{
		MaterialInfo info;
		uint8_t stateBitsEntry[48];
		uint8_t textureCount;
		uint8_t constantCount;
		uint8_t stateBitsCount;
		uint8_t stateFlags;
		uint8_t cameraRegion;   // BYTE-VERIFIED: 1 byte, not 2 (ZoneTool's own struct is wrong here)
		uint8_t _pad[3];        // to 4-align the pointer fields below
		uint32_t techniqueSet;  // MaterialTechniqueSet* -- CROSS-ASSET reference, see MaterialInfo's comment above
		uint32_t textureTable;  // MaterialTextureDef*
		uint32_t constantTable; // MaterialConstantDef*
		uint32_t stateBitsTable;// GfxStateBits*
	};
	static_assert(sizeof(Material) == 96);

	// NOT independently byte-verified this pass (no time remaining to
	// cross-check every nested field against real bytes the way
	// Material/GfxImage/Font were) -- taken directly from OpenAssetTools'
	// declared IW4 layout (src/Common/Game/IW4/IW4_Assets.h). Treat as a
	// well-founded but unconfirmed starting point.
	struct MaterialTextureDef
	{
		uint32_t nameHash;
		uint8_t nameStart;
		uint8_t nameEnd;
		uint8_t samplerState;
		uint8_t semantic;
		uint32_t image; // GfxImage*
	};
	static_assert(sizeof(MaterialTextureDef) == 12);

	struct MaterialShaderArgument
	{
		uint16_t type;
		uint16_t dest;
		uint32_t u; // MaterialArgumentDef union -- widest member (a pointer/uint) is 4 bytes on x86
	};
	static_assert(sizeof(MaterialShaderArgument) == 8);

	struct MaterialPass
	{
		uint32_t vertexDecl;  // MaterialVertexDeclaration*
		uint32_t vertexShader;// MaterialVertexShader*
		uint32_t pixelShader; // MaterialPixelShader*
		uint8_t perPrimArgCount;
		uint8_t perObjArgCount;
		uint8_t stableArgCount;
		uint8_t customSamplerFlags;
		uint32_t args; // MaterialShaderArgument* -- array of (perPrimArgCount+perObjArgCount+stableArgCount) entries
	};
	static_assert(sizeof(MaterialPass) == 20);

	// Variable-length: passArray actually holds `passCount` MaterialPass
	// entries (declared [1] in the source as a flexible-array-member
	// idiom). Fixed part only, below -- pass array handled separately in
	// main.cpp's conversion code.
	struct MaterialTechniqueHeader
	{
		uint32_t name; // char*
		uint16_t flags;
		uint16_t passCount;
	};
	static_assert(sizeof(MaterialTechniqueHeader) == 8);

	// BYTE-VERIFIED this pass: the real TechniqueSet asset in the sample
	// file occupies EXACTLY 200 bytes (struct) + its name string, with the
	// very next asset (the first GfxImage) starting immediately after --
	// confirmed via direct offset math (struct start 0x501, name string
	// "trivial_vertcol_simple2d" at 0x5C9, 0x5C9-0x501=200). This RULES
	// OUT a separate `remappedTechniqueSet` field ZoneTool/OpenAssetTools
	// declare here (8 + 4 + 48*4 = 204, not 200) -- removed; whatever that
	// field means in general, it isn't present as declared in this build,
	// or it overlaps techniques[0] somehow. 8-byte header + techniques[48]
	// directly matches the confirmed 200-byte total.
	struct MaterialTechniqueSet
	{
		uint32_t name; // char*
		uint8_t worldVertFormat;
		uint8_t hasBeenUploaded; // bool
		uint8_t unused[1];
		uint8_t _pad;
		uint32_t techniques[48]; // MaterialTechnique* -- CROSS-ASSET-style "block-tagged" reference (see main.cpp), NOT inline data for this file's technique set (confirmed: nothing trails the name string)
	};
	static_assert(sizeof(MaterialTechniqueSet) == 8 + 48 * 4);

	// GfxPixelShaderLoadDef/GfxVertexShaderLoadDef: program is a pointer to
	// programSize dwords of compiled shader bytecode, immediately following
	// in the depth-first stream (same "data follows its struct" pattern as
	// a string). NOT independently byte-verified.
	struct MaterialPixelShader
	{
		uint32_t name;         // char*
		uint32_t ps;            // IDirect3DPixelShader9* -- always null/placeholder pre-load
		uint32_t program;      // unsigned int* -- compiled bytecode, follows in stream
		uint16_t programSize;
		uint16_t loadForRenderer;
	};
	static_assert(sizeof(MaterialPixelShader) == 16);

	struct MaterialVertexShader
	{
		uint32_t name;
		uint32_t vs;
		uint32_t program;
		uint16_t programSize;
		uint16_t loadForRenderer;
	};
	static_assert(sizeof(MaterialVertexShader) == 16);

	// MaterialVertexStreamRouting: data[13] (2 bytes each) + decl[VERTDECL_COUNT
	// void* pointers -- VERTDECL_COUNT not independently confirmed, using
	// OpenAssetTools' declared value (17) for the routing.decl array size.
	// NOT independently byte-verified.
	constexpr int kVertDeclCount = 17;
	struct MaterialVertexDeclaration
	{
		uint32_t name;
		uint8_t streamCount;
		uint8_t hasOptionalSource; // bool
		uint8_t routingData[13][2];
		uint32_t routingDecl[kVertDeclCount];
	};

	struct LocalizeEntry
	{
		uint32_t value; // char*
		uint32_t name;  // char*
	};
	static_assert(sizeof(LocalizeEntry) == 8);

	struct RawFile
	{
		uint32_t name;          // char*
		int32_t compressedLen;
		int32_t len;
		uint32_t data;           // RawFileBuffer union (single ptr-sized member) -- raw bytes follow in stream
	};
	static_assert(sizeof(RawFile) == 16);
}
