#pragma once
#include <cstdint>

// 64-bit (x64) struct layouts this project's recompiled engine
// (iw4mp_dump.exe) is expected to use -- every x86 pointer field from
// iw4_structs_x86.h widened to 8 bytes, with alignment/padding recomputed
// by hand following ordinary x64 struct-layout rules (natural alignment,
// no #pragma pack except where the x86 side also used pack(1), e.g. Glyph).
//
// Font_s/Glyph are NOT a guess -- they're copied verbatim from
// iw4mp/common/game/structs.h, independently confirmed this session via
// decompile against the real x64 retail binary. GfxImage/Material/
// MaterialInfo are mechanical-but-confident widenings of the x86 layouts
// that WERE byte-verified against the real sample this pass (see
// iw4_structs_x86.h's per-struct comments) -- the field composition is
// confirmed, only the exact x64 padding bytes are unverified (no x64
// sample to check against, by definition -- that's what this tool
// produces). Everything from MaterialTextureDef down is a best-effort
// widening of an ALREADY-unverified x86 starting point -- treat those as
// lower confidence than Font_s/GfxImage/Material.
namespace iw4_x64
{
#pragma pack(push, 1)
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

	struct Font_s
	{
		uint64_t fontName;
		int32_t pixelHeight;
		int32_t glyphCount;
		uint64_t material;
		uint64_t glowMaterial;
		uint64_t glyphs;
	};
	static_assert(sizeof(Font_s) == 0x28);

	struct GfxImage
	{
		uint64_t texture;
		uint8_t mapType;
		uint8_t semantic;
		uint8_t category;
		uint8_t useSrgbReads;
		uint8_t picmip[2];
		uint8_t noPicmip;
		int8_t track;
		int32_t cardMemory[2];
		uint16_t width;
		uint16_t height;
		uint16_t depth;
		uint8_t delayLoadPixels;
		uint8_t _pad;
		uint64_t name;
	};
	static_assert(sizeof(GfxImage) == 40);

	struct MaterialInfo
	{
		uint64_t name;
		uint8_t gameFlags;
		uint8_t sortKey;
		uint8_t textureAtlasRowCount;
		uint8_t textureAtlasColumnCount;
		uint32_t _pad0;   // 4 bytes to 8-align drawSurf
		uint64_t drawSurf;
		uint32_t surfaceTypeBits;
		uint16_t hashIndex;
		uint16_t _pad1;
	};
	static_assert(sizeof(MaterialInfo) == 32);

	struct Material
	{
		MaterialInfo info;
		uint8_t stateBitsEntry[48];
		uint8_t textureCount;
		uint8_t constantCount;
		uint8_t stateBitsCount;
		uint8_t stateFlags;
		uint8_t cameraRegion;
		uint8_t _pad[3];
		uint64_t techniqueSet;
		uint64_t textureTable;
		uint64_t constantTable;
		uint64_t stateBitsTable;
	};
	static_assert(sizeof(Material) == 120);

	// Everything below: best-effort widening of iw4_structs_x86.h's
	// already-unverified declarations, NOT independently byte-checked.
	// No explicit _pad needed: nameHash+4 single bytes = 8, already
	// 8-aligned for `image` to follow directly -- an earlier version of
	// this struct had a redundant explicit _pad here that double-counted
	// natural alignment and made sizeof() 24, not 16.
	struct MaterialTextureDef
	{
		uint32_t nameHash;
		uint8_t nameStart;
		uint8_t nameEnd;
		uint8_t samplerState;
		uint8_t semantic;
		uint64_t image;
	};
	static_assert(sizeof(MaterialTextureDef) == 16);

	struct MaterialShaderArgument
	{
		uint16_t type;
		uint16_t dest;
		uint32_t _pad;
		uint64_t u; // widest union member (a pointer) widened; smaller members (codeConst/codeSampler/nameHash) reinterpreted from the low 32 bits when read
	};
	static_assert(sizeof(MaterialShaderArgument) == 16);

	struct MaterialPass
	{
		uint64_t vertexDecl;
		uint64_t vertexShader;
		uint64_t pixelShader;
		uint8_t perPrimArgCount;
		uint8_t perObjArgCount;
		uint8_t stableArgCount;
		uint8_t customSamplerFlags;
		uint32_t _pad;
		uint64_t args;
	};
	static_assert(sizeof(MaterialPass) == 40);

	struct MaterialTechniqueHeader
	{
		uint64_t name;
		uint16_t flags;
		uint16_t passCount;
		uint32_t _pad; // pads to 8-align the MaterialPass array that follows
	};
	static_assert(sizeof(MaterialTechniqueHeader) == 16);

	// remappedTechniqueSet removed to match iw4_structs_x86.h's own fix --
	// see that struct's comment (byte-verified: no such field is actually
	// present in this build's TechniqueSet asset).
	struct MaterialTechniqueSet
	{
		uint64_t name;
		uint8_t worldVertFormat;
		uint8_t hasBeenUploaded;
		uint8_t unused[1];
		uint8_t _pad0;
		uint32_t _pad1; // pads to 8-align techniques[] below
		uint64_t techniques[48];
	};
	static_assert(sizeof(MaterialTechniqueSet) == 16 + 48 * 8);

	struct MaterialPixelShader
	{
		uint64_t name;
		uint64_t ps;
		uint64_t program;
		uint16_t programSize;
		uint16_t loadForRenderer;
		uint32_t _pad;
	};
	static_assert(sizeof(MaterialPixelShader) == 32);

	struct MaterialVertexShader
	{
		uint64_t name;
		uint64_t vs;
		uint64_t program;
		uint16_t programSize;
		uint16_t loadForRenderer;
		uint32_t _pad;
	};
	static_assert(sizeof(MaterialVertexShader) == 32);

	constexpr int kVertDeclCount = 17; // same as iw4_x86.h -- unconfirmed, from OpenAssetTools
	struct MaterialVertexDeclaration
	{
		uint64_t name;
		uint8_t streamCount;
		uint8_t hasOptionalSource;
		uint8_t routingData[13][2];
		uint8_t _pad[4];
		uint64_t routingDecl[kVertDeclCount];
	};

	struct LocalizeEntry
	{
		uint64_t value;
		uint64_t name;
	};
	static_assert(sizeof(LocalizeEntry) == 16);

	struct RawFile
	{
		uint64_t name;
		int32_t compressedLen;
		int32_t len;
		uint64_t data;
	};
	static_assert(sizeof(RawFile) == 24);
}
