#pragma once
#include <cstdint>

// IW4 (MW2 2009) .ff FastFile container + zone-stream format, reverse
// engineered THIS session against a real sample
// (iw4mp/serenity/assets/serenity_controller_common.ff, 3906 bytes, built
// by the original x86-2013 reference mod's own zone-building toolchain --
// see iw4mp/serenity/asset_hooks.h for how this project loads it) plus
// cross-checked against ZoneTool's actual IW4 source
// (github.com/ZoneTool/zonetool, src/IW4/) for asset struct layouts. NOT
// public documentation transcribed blind -- every field here was verified
// against the real file's bytes (see main.cpp's ParseAndReport, which
// prints exactly what each field decodes to for this sample file).
namespace ff
{
	// Confirmed via raw byte inspection: the 8-byte magic is followed
	// immediately by a 4-byte version (0x00000114 = 276, matching MW2 PC's
	// documented FastFile version), then 9 reserved/zero bytes, then the
	// zlib stream starts (confirmed: byte 21 is 0x78 -- a standard zlib
	// header). 21 bytes total, NOT a round/power-of-two size -- this was
	// found empirically by scanning for the zlib signature, not assumed
	// from any external doc.
	//
	// kMagic is "IWffu100" -- the UNSIGNED variant (per OpenAssetTools'
	// own ZoneConstantsIW4.h: MAGIC_UNSIGNED = "IWffu100" vs
	// MAGIC_SIGNED_INFINITY_WARD = "IWff0100"), matching the original
	// reference mod's own file. This went through a detour this session:
	// decompiling iw4mp_2013's zone-stream-header parser (sub_117D40)
	// found sub_118070 ("Disc read error.") ALWAYS fails for this magic,
	// unconditionally -- but switching to the SIGNED magic instead only
	// trades that for a DIFFERENT failure: dword_D30680 (set true only
	// for the signed magic) routes decompression (sub_117960) through an
	// 8KB windowed verification path (sub_117660) that expects the data
	// to itself start with a THIRD magic variant, "IWffs100" (a real
	// signed-block wrapper format), which a plain zlib body was never
	// built to have. The unsigned path, by contrast, is a single
	// unverified call straight into real zlib inflate (sub_2C8BE0) --
	// genuinely simpler, no signed-wrapper format to replicate. So the
	// actual fix is this magic (unsigned, as originally) PLUS a Detour
	// hook in iw4mp itself (see asset_hooks.cpp's sub_118070 hook) that
	// neutralizes sub_118070's own unconditional-failure bug for the
	// unsigned case, rather than trying to make this tool emit a real
	// Infinity-Ward-signed zone.
	constexpr size_t kHeaderSize = 21;
	constexpr char kMagic[8] = { 'I','W','f','f','u','1','0','0' };
	constexpr uint32_t kVersionMW2 = 0x114;

	// The decompressed zone stream's own header -- confirmed via byte
	// inspection of the actual decompressed sample (see main.cpp), fixed
	// after an initial mis-sized attempt (see git history/session log):
	// the header is 48 bytes total, not 24 -- three (size, zero) u32 pairs
	// (offsets 0-23), THEN 6 more reserved/always-zero u32s (offsets
	// 24-47), THEN the asset count at offset 48. Confirmed by dumping the
	// first 16 u32s of the real sample: (6262, 0, 1248, 0, 0, 5067, 0, 0,
	// 0, 0, 0, 0, 39, -1, 8, -1) -- index 12 (byte 48) is exactly the
	// asset count (39, matching the sample's known asset composition),
	// and indices 13-14 are the first AssetTableEntry32 (-1 placeholder,
	// type 8 = VERTEXDECL). The first 3 pairs' exact semantics still
	// aren't confirmed (plausibly per-pool sizes in the general "multiple
	// memory pools" XFile/XBlock design public IW-engine documentation
	// describes) -- treat sizes[] as opaque/pass-through data for a
	// converter that doesn't change the asset graph's total size, not as
	// verified semantics. The 6 reserved u32s are confirmed always-zero
	// in this sample but their purpose (padding? unused pool slots?)
	// isn't confirmed either.
	struct StreamHeader
	{
		uint32_t sizes[3][2];   // observed: {6262,0}, {1248,0}, {0,5067} for the sample file
		uint32_t reserved[6];   // confirmed always zero in the sample; purpose unconfirmed
	};
	static_assert(sizeof(StreamHeader) == 48);

	// Immediately follows StreamHeader: a u32 asset count, then that many
	// 8-byte entries. CONFIRMED (not guessed) via the sample file: entry
	// layout is { int32 headerPlaceholder /* always -1 until resolved by
	// the real engine's loader */; int32 type /* XAssetType */ } -- i.e.
	// the OPPOSITE field order from structs.h's in-memory `struct XAsset {
	// XAssetType type; XAssetHeader header; }` (that struct's field order
	// is for the LOADED, in-memory representation; the ON-DISK stream
	// layout here places the header placeholder first). On a 64-bit
	// target this entry needs to become 16 bytes (8-byte header pointer +
	// 4-byte type + 4 bytes padding) to match a real x64 XAssetHeader's
	// width -- this is exactly the kind of stream-layout shift that
	// motivates this whole converter.
	struct AssetTableEntry32
	{
		int32_t headerPlaceholder; // always -1 in an unlinked/on-disk zone
		int32_t type;              // XAssetType
	};
	static_assert(sizeof(AssetTableEntry32) == 8);

	struct AssetTableEntry64
	{
		int64_t headerPlaceholder; // widened to match a real x64 pointer/XAssetHeader
		int32_t type;
		int32_t pad;
	};
	static_assert(sizeof(AssetTableEntry64) == 16);

	// XAssetType values actually present in the sample file (confirmed by
	// decoding its asset table): 5=MATERIAL x4, 6=PIXELSHADER x1,
	// 7=VERTEXSHADER x1, 8=VERTEXDECL x1, 9=TECHNIQUE_SET x1, 0xA=IMAGE x3,
	// 0x18=FONT x1, 0x1B=LOCALIZE_ENTRY x14, 0x24=RAWFILE x10 (39 total).
	// Full enum copied from iw4mp/common/game/structs.h for consistency
	// (that copy is the one independently verified against the retail x64
	// binary this session; duplicated here rather than #included so this
	// tool stays a standalone project with no dependency on iw4mp's own
	// pch/Windows-specific headers).
	enum XAssetType : int32_t
	{
		ASSET_TYPE_PHYSPRESET = 0x0,
		ASSET_TYPE_PHYSCOLLMAP = 0x1,
		ASSET_TYPE_XANIMPARTS = 0x2,
		ASSET_TYPE_XMODEL_SURFS = 0x3,
		ASSET_TYPE_XMODEL = 0x4,
		ASSET_TYPE_MATERIAL = 0x5,
		ASSET_TYPE_PIXELSHADER = 0x6,
		ASSET_TYPE_VERTEXSHADER = 0x7,
		ASSET_TYPE_VERTEXDECL = 0x8,
		ASSET_TYPE_TECHNIQUE_SET = 0x9,
		ASSET_TYPE_IMAGE = 0xA,
		ASSET_TYPE_SOUND = 0xB,
		ASSET_TYPE_SOUND_CURVE = 0xC,
		ASSET_TYPE_LOADED_SOUND = 0xD,
		ASSET_TYPE_CLIPMAP_SP = 0xE,
		ASSET_TYPE_CLIPMAP_MP = 0xF,
		ASSET_TYPE_COMWORLD = 0x10,
		ASSET_TYPE_GAMEWORLD_SP = 0x11,
		ASSET_TYPE_GAMEWORLD_MP = 0x12,
		ASSET_TYPE_MAP_ENTS = 0x13,
		ASSET_TYPE_FXWORLD = 0x14,
		ASSET_TYPE_GFXWORLD = 0x15,
		ASSET_TYPE_LIGHT_DEF = 0x16,
		ASSET_TYPE_UI_MAP = 0x17,
		ASSET_TYPE_FONT = 0x18,
		ASSET_TYPE_MENULIST = 0x19,
		ASSET_TYPE_MENU = 0x1A,
		ASSET_TYPE_LOCALIZE_ENTRY = 0x1B,
		ASSET_TYPE_WEAPON = 0x1C,
		ASSET_TYPE_SNDDRIVER_GLOBALS = 0x1D,
		ASSET_TYPE_FX = 0x1E,
		ASSET_TYPE_IMPACT_FX = 0x1F,
		ASSET_TYPE_AITYPE = 0x20,
		ASSET_TYPE_MPTYPE = 0x21,
		ASSET_TYPE_CHARACTER = 0x22,
		ASSET_TYPE_XMODELALIAS = 0x23,
		ASSET_TYPE_RAWFILE = 0x24,
		ASSET_TYPE_STRINGTABLE = 0x25,
		ASSET_TYPE_LEADERBOARD = 0x26,
		ASSET_TYPE_STRUCTURED_DATA_DEF = 0x27,
		ASSET_TYPE_TRACER = 0x28,
		ASSET_TYPE_VEHICLE = 0x29,
		ASSET_TYPE_ADDON_MAP_ENTS = 0x2A,
		ASSET_TYPE_COUNT = 0x2B,
	};

	inline const char* AssetTypeName(int32_t type)
	{
		switch (type)
		{
		case ASSET_TYPE_MATERIAL: return "MATERIAL";
		case ASSET_TYPE_PIXELSHADER: return "PIXELSHADER";
		case ASSET_TYPE_VERTEXSHADER: return "VERTEXSHADER";
		case ASSET_TYPE_VERTEXDECL: return "VERTEXDECL";
		case ASSET_TYPE_TECHNIQUE_SET: return "TECHNIQUE_SET";
		case ASSET_TYPE_IMAGE: return "IMAGE";
		case ASSET_TYPE_FONT: return "FONT";
		case ASSET_TYPE_LOCALIZE_ENTRY: return "LOCALIZE_ENTRY";
		case ASSET_TYPE_RAWFILE: return "RAWFILE";
		case ASSET_TYPE_STRINGTABLE: return "STRINGTABLE";
		default: return "UNKNOWN";
		}
	}
}
