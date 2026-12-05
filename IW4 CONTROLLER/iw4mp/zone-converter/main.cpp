// zone_converter -- standalone offline tool (NOT part of the injected
// iw4mp DLL) that converts an x86 (32-bit) IW4/MW2 .ff zone file into an
// x64-compatible one.
//
// Why: iw4mp/serenity/asset_hooks.cpp embeds serenity_controller_common.ff
// (built by the original x86-2013 reference mod's own zone-building
// toolchain) and serves it to iw4mp_dump.exe's real DB_LoadXAssets via a
// file-I/O redirect. That redirect is confirmed working end-to-end (every
// byte delivered correctly, logged and verified this session) -- but the
// game still crashes immediately after a clean read, inside real engine
// zone-parsing code. Working theory: the zone's on-disk stream layout was
// built against 32-bit struct sizes (4-byte pointers), while
// iw4mp_dump.exe's recompiled x64 zone loader expects 64-bit struct sizes
// (8-byte pointers) for the same asset types -- misaligning every read.
// This tool is the fix: unpack the x86 stream, re-serialize it with
// x64-shaped structs, repack.
//
// Current status (see README-ish comments below and in ff_format.h /
// iw4_structs_x86.h / iw4_structs_x64.h): the CONTAINER format (header +
// block-zlib compression) and the top-level ASSET TABLE are fully
// reverse-engineered and confirmed against the real sample file. Per-
// asset-type struct parsing (the part that actually needs to change size)
// is only started (Font_s/Glyph confirmed; GfxImage/Material declared but
// unverified; PixelShader/VertexShader/VertexDecl/LocalizeEntry/RawFile
// not yet started at all) -- see the TODO block in main() below.
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <vector>
#include <string>
#include <optional>
#include <algorithm>

#include "miniz.h"
#include "ff_format.h"
#include "iw4_structs_x86.h"
#include "iw4_structs_x64.h"
#include "convert.h"
#include "zone_json.h"

namespace
{
	std::vector<uint8_t> ReadFile(const char* path)
	{
		FILE* f = nullptr;
		fopen_s(&f, path, "rb");
		if (!f)
		{
			return {};
		}

		fseek(f, 0, SEEK_END);
		const auto size = ftell(f);
		fseek(f, 0, SEEK_SET);

		std::vector<uint8_t> data(static_cast<size_t>(size));
		fread(data.data(), 1, data.size(), f);
		fclose(f);
		return data;
	}

	void WriteFile(const char* path, const void* data, size_t size)
	{
		FILE* f = nullptr;
		fopen_s(&f, path, "wb");
		if (!f)
		{
			fprintf(stderr, "failed to open %s for writing\n", path);
			return;
		}
		fwrite(data, 1, size, f);
		fclose(f);
	}

	// Confirmed this session (see ff_format.h::kHeaderSize's comment):
	// header is exactly 21 bytes ("IWffu100" + u32 version + 9 reserved
	// bytes), then a plain zlib stream (mz_uncompress-compatible, i.e. it
	// includes the standard 2-byte zlib header + trailing adler32) runs to
	// EOF. No block-splitting was observed in this 3906-byte sample --
	// public docs describe IW-engine zones being split into 0x10000-byte
	// blocks each individually compressed for LARGER zones, but this
	// sample is far smaller than one block, so single-block-vs-multi-block
	// framing wasn't distinguishable here. Bigger zones may need revisiting
	// this assumption.
	std::optional<std::vector<uint8_t>> DecompressZone(const std::vector<uint8_t>& raw)
	{
		// Accepts EITHER magic on read (matching iw4mp_2013's own
		// sub_117D40, which checks both "IWffu100" and "IWff0100") --
		// older files in this repo (the original reference mod's own
		// export, and this tool's own earlier output before the magic fix
		// documented in ff_format.h) still use the unsigned "IWffu100"
		// magic. Every file this tool WRITES uses ff::kMagic ("IWff0100"),
		// the only variant iw4mp_2013's loader actually accepts without
		// an unconditional "Disc read error."
		constexpr char kMagicUnsigned[8] = { 'I','W','f','f','u','1','0','0' };
		const auto magicOk = raw.size() >= ff::kHeaderSize
			&& (memcmp(raw.data(), ff::kMagic, sizeof(ff::kMagic)) == 0
				|| memcmp(raw.data(), kMagicUnsigned, sizeof(kMagicUnsigned)) == 0);
		if (!magicOk)
		{
			fprintf(stderr, "not an IWffu100/IWff0100 file (bad magic)\n");
			return std::nullopt;
		}

		uint32_t version = 0;
		memcpy(&version, raw.data() + 8, sizeof(version));
		printf("magic OK, version=0x%X (%s MW2 PC's documented 0x114)\n", version, version == ff::kVersionMW2 ? "matches" : "DOES NOT MATCH");

		const auto* zlibStart = raw.data() + ff::kHeaderSize;
		const auto zlibLen = raw.size() - ff::kHeaderSize;

		// mz_uncompress needs the decompressed size up front -- we don't
		// know it exactly yet (that's inside the stream itself), so guess
		// generously and grow if MZ_BUF_ERROR. 1MB is comfortably larger
		// than anything a font/material zone like this needs.
		std::vector<uint8_t> out;
		for (mz_ulong guess = 1u << 20; guess <= (1u << 26); guess <<= 2)
		{
			out.resize(guess);
			mz_ulong destLen = guess;
			const int rc = mz_uncompress(out.data(), &destLen, zlibStart, static_cast<mz_ulong>(zlibLen));
			if (rc == MZ_OK)
			{
				out.resize(destLen);
				return out;
			}
			if (rc != MZ_BUF_ERROR)
			{
				fprintf(stderr, "zlib decompress failed, mz error %d\n", rc);
				return std::nullopt;
			}
		}

		fprintf(stderr, "zlib decompress failed: decompressed size exceeds 64MB guess ceiling\n");
		return std::nullopt;
	}

	std::vector<uint8_t> RecompressZone(const std::vector<uint8_t>& streamBytes)
	{
		mz_ulong bound = mz_compressBound(static_cast<mz_ulong>(streamBytes.size()));
		std::vector<uint8_t> compressed(bound);
		mz_ulong destLen = bound;
		const int rc = mz_compress2(compressed.data(), &destLen, streamBytes.data(), static_cast<mz_ulong>(streamBytes.size()), MZ_BEST_COMPRESSION);
		if (rc != MZ_OK)
		{
			fprintf(stderr, "zlib compress failed, mz error %d\n", rc);
			return {};
		}
		compressed.resize(destLen);

		std::vector<uint8_t> out;
		out.reserve(ff::kHeaderSize + compressed.size());
		out.insert(out.end(), ff::kMagic, ff::kMagic + sizeof(ff::kMagic));
		uint32_t version = ff::kVersionMW2;
		const auto* vBytes = reinterpret_cast<const uint8_t*>(&version);
		out.insert(out.end(), vBytes, vBytes + sizeof(version));
		out.insert(out.end(), ff::kHeaderSize - out.size(), 0); // pad reserved bytes
		out.insert(out.end(), compressed.begin(), compressed.end());
		return out;
	}

	// Parses StreamHeader + the asset table (confirmed format, see
	// ff_format.h). Returns the offset immediately after the asset table
	// (where per-asset data begins) plus the parsed entries, or
	// std::nullopt on a format mismatch.
	struct ParsedAssetTable
	{
		ff::StreamHeader header{};
		std::vector<ff::AssetTableEntry32> entries;
		size_t dataStartOffset = 0;
	};

	std::optional<ParsedAssetTable> ParseAssetTable(const std::vector<uint8_t>& stream)
	{
		if (stream.size() < sizeof(ff::StreamHeader) + 4)
		{
			fprintf(stderr, "stream too small for StreamHeader + count\n");
			return std::nullopt;
		}

		ParsedAssetTable result;
		memcpy(&result.header, stream.data(), sizeof(ff::StreamHeader));

		size_t off = sizeof(ff::StreamHeader);
		uint32_t count = 0;
		memcpy(&count, stream.data() + off, 4);
		off += 4;

		if (off + static_cast<size_t>(count) * sizeof(ff::AssetTableEntry32) > stream.size())
		{
			fprintf(stderr, "asset count %u implies a table larger than the stream -- format assumption wrong?\n", count);
			return std::nullopt;
		}

		result.entries.resize(count);
		memcpy(result.entries.data(), stream.data() + off, count * sizeof(ff::AssetTableEntry32));
		off += count * sizeof(ff::AssetTableEntry32);
		result.dataStartOffset = off;
		return result;
	}

	// x64 counterpart of ParsedAssetTable/ParseAssetTable -- same layout,
	// AssetTableEntry64 (16B) instead of AssetTableEntry32 (8B). Used by
	// dumpzone/buildzone, which operate on the x64-shaped zone this tool's
	// default conversion mode PRODUCES (e.g.
	// iw4mp/serenity/assets/serenity_controller_common.ff, already
	// converted this session), not the original x86 file.
	struct ParsedAssetTable64
	{
		ff::StreamHeader header{};
		std::vector<ff::AssetTableEntry64> entries;
		size_t dataStartOffset = 0;
	};

	std::optional<ParsedAssetTable64> ParseAssetTable64(const std::vector<uint8_t>& stream)
	{
		if (stream.size() < sizeof(ff::StreamHeader) + 4)
		{
			fprintf(stderr, "stream too small for StreamHeader + count\n");
			return std::nullopt;
		}

		ParsedAssetTable64 result;
		memcpy(&result.header, stream.data(), sizeof(ff::StreamHeader));

		size_t off = sizeof(ff::StreamHeader);
		uint32_t count = 0;
		memcpy(&count, stream.data() + off, 4);
		off += 4;

		if (off + static_cast<size_t>(count) * sizeof(ff::AssetTableEntry64) > stream.size())
		{
			fprintf(stderr, "asset count %u implies a table larger than the stream -- not an x64-shaped zone?\n", count);
			return std::nullopt;
		}

		result.entries.resize(count);
		memcpy(result.entries.data(), stream.data() + off, count * sizeof(ff::AssetTableEntry64));
		off += count * sizeof(ff::AssetTableEntry64);
		result.dataStartOffset = off;
		return result;
	}

	// Walks table.entries in order, dispatching each to its zonejson::Dump*
	// function. Anchor name/size tables mirror the x86->x64 driver below
	// exactly (SAME names, SAME order -- convert.h preserved both when it
	// produced this x64 file), just with iw4_x64:: struct sizes instead of
	// iw4_x86:: ones, since we're now reading the x64-shaped stream.
	nlohmann::json DumpZoneToJson(const std::vector<uint8_t>& stream, const ParsedAssetTable64& table)
	{
		using nlohmann::json;

		struct NextAnchor { const char* name; size_t headerSize; };
		static const NextAnchor kMaterialNextAnchors[] =
		{
			{ "fonts/gamefonts_gamepad_glow", sizeof(iw4_x64::Material) },
			{ "fonts/gamefonts_ps3",          sizeof(iw4_x64::Material) },
			{ "hud_dpad_ps3",                 sizeof(iw4_x64::Material) },
			{ "fonts/gamepadFont",            sizeof(iw4_x64::Font_s) },
		};
		static const NextAnchor kImageNextAnchors[] =
		{
			{ "gamefonts_gamepad_ps3",   sizeof(iw4_x64::GfxImage) },
			{ "hud_dpad_ps3",            sizeof(iw4_x64::GfxImage) },
			{ "fonts/gamefonts_gamepad", sizeof(iw4_x64::Material) },
		};

		convert::Cursor cur(stream, table.dataStartOffset);
		size_t materialIndex = 0, imageIndex = 0;
		json assets = json::array();

		for (const auto& e : table.entries)
		{
			switch (e.type)
			{
			case ff::ASSET_TYPE_VERTEXDECL:
				assets.push_back(zonejson::DumpVertexDecl(cur, stream, "trivial_vertcol_simple.hlsl", sizeof(iw4_x64::MaterialVertexShader)));
				break;
			case ff::ASSET_TYPE_VERTEXSHADER:
				assets.push_back(zonejson::DumpVertexShader(cur, stream, "trivial_vertcol_simple.hlsl", sizeof(iw4_x64::MaterialPixelShader)));
				break;
			case ff::ASSET_TYPE_PIXELSHADER:
				assets.push_back(zonejson::DumpPixelShader(cur, stream, "trivial_vertcol_simple2d", sizeof(iw4_x64::MaterialTechniqueSet)));
				break;
			case ff::ASSET_TYPE_TECHNIQUE_SET:
				assets.push_back(zonejson::DumpTechniqueSet(cur));
				break;
			case ff::ASSET_TYPE_IMAGE:
				if (imageIndex >= std::size(kImageNextAnchors)) throw std::runtime_error("more IMAGE assets than expected");
				assets.push_back(zonejson::DumpGfxImage(cur, stream, kImageNextAnchors[imageIndex].name, kImageNextAnchors[imageIndex].headerSize));
				++imageIndex;
				break;
			case ff::ASSET_TYPE_MATERIAL:
				if (materialIndex >= std::size(kMaterialNextAnchors)) throw std::runtime_error("more MATERIAL assets than expected");
				assets.push_back(zonejson::DumpMaterial(cur, stream, kMaterialNextAnchors[materialIndex].name, kMaterialNextAnchors[materialIndex].headerSize));
				++materialIndex;
				break;
			case ff::ASSET_TYPE_FONT:
				assets.push_back(zonejson::DumpFont(cur));
				break;
			case ff::ASSET_TYPE_LOCALIZE_ENTRY:
				assets.push_back(zonejson::DumpLocalizeEntry(cur));
				break;
			case ff::ASSET_TYPE_RAWFILE:
				assets.push_back(zonejson::DumpRawFile(cur));
				break;
			default:
				throw std::runtime_error("DumpZoneToJson: unhandled asset type " + std::to_string(e.type));
			}
		}

		if (cur.pos != stream.size())
		{
			fprintf(stderr, "WARNING: dumpzone left %zu trailing bytes unconsumed\n", stream.size() - cur.pos);
		}

		json root;
		root["_comment"] = "IW4/MW2 zone dump (x64-shaped). Edit \"glyphs\" arrays freely (add/remove/change entries -- letter/x0/y0/dx/pixelWidth/pixelHeight/s0/t0/s1/t1). Other fields are opaque hex, round-tripped byte-exact if left alone.";
		root["streamHeader"] = json{
			{"sizes", {
				{table.header.sizes[0][0], table.header.sizes[0][1]},
				{table.header.sizes[1][0], table.header.sizes[1][1]},
				{table.header.sizes[2][0], table.header.sizes[2][1]}
			}}
		};
		root["assets"] = assets;
		return root;
	}

	std::vector<uint8_t> BuildZoneFromJson(const nlohmann::json& root)
	{
		convert::Writer dataWriter;
		std::vector<ff::AssetTableEntry64> tableEntries;

		for (const auto& a : root.at("assets"))
		{
			const auto type = a.at("type").get<int32_t>();
			const auto kind = a.at("kind").get<std::string>();

			if (kind == "font")
			{
				zonejson::BuildFont(a, dataWriter);
			}
			else
			{
				switch (type)
				{
				case ff::ASSET_TYPE_VERTEXDECL: zonejson::BuildVertexDecl(a, dataWriter); break;
				case ff::ASSET_TYPE_VERTEXSHADER: zonejson::BuildVertexShader(a, dataWriter); break;
				case ff::ASSET_TYPE_PIXELSHADER: zonejson::BuildPixelShader(a, dataWriter); break;
				case ff::ASSET_TYPE_TECHNIQUE_SET: zonejson::BuildTechniqueSet(a, dataWriter); break;
				case ff::ASSET_TYPE_IMAGE: zonejson::BuildGfxImage(a, dataWriter); break;
				case ff::ASSET_TYPE_MATERIAL: zonejson::BuildMaterial(a, dataWriter); break;
				case ff::ASSET_TYPE_LOCALIZE_ENTRY: zonejson::BuildLocalizeEntry(a, dataWriter); break;
				case ff::ASSET_TYPE_RAWFILE: zonejson::BuildRawFile(a, dataWriter); break;
				default: throw std::runtime_error("BuildZoneFromJson: unhandled asset type " + std::to_string(type));
				}
			}

			ff::AssetTableEntry64 e{};
			e.headerPlaceholder = -1;
			e.type = type;
			e.pad = 0;
			tableEntries.push_back(e);
		}

		ff::StreamHeader header{};
		const auto& sizes = root.at("streamHeader").at("sizes");
		for (int i = 0; i < 3; ++i)
		{
			header.sizes[i][0] = sizes[i][0].get<uint32_t>();
			header.sizes[i][1] = sizes[i][1].get<uint32_t>();
		}
		// reserved[6] left zero -- confirmed always-zero in the sample (ff_format.h).

		std::vector<uint8_t> stream;
		stream.reserve(sizeof(header) + 4 + tableEntries.size() * sizeof(ff::AssetTableEntry64) + dataWriter.Size());

		const auto* hdrBytes = reinterpret_cast<const uint8_t*>(&header);
		stream.insert(stream.end(), hdrBytes, hdrBytes + sizeof(header));

		const uint32_t count = static_cast<uint32_t>(tableEntries.size());
		const auto* countBytes = reinterpret_cast<const uint8_t*>(&count);
		stream.insert(stream.end(), countBytes, countBytes + sizeof(count));

		for (const auto& e : tableEntries)
		{
			const auto* eBytes = reinterpret_cast<const uint8_t*>(&e);
			stream.insert(stream.end(), eBytes, eBytes + sizeof(e));
		}

		stream.insert(stream.end(), dataWriter.out.begin(), dataWriter.out.end());
		return stream;
	}

	void PrintReport(const std::vector<uint8_t>& stream, const ParsedAssetTable& table)
	{
		printf("\nStreamHeader (3 size/zero u32 pairs, semantics not fully confirmed -- see ff_format.h):\n");
		for (int i = 0; i < 3; ++i)
		{
			printf("  [%d] = { %u, %u }\n", i, table.header.sizes[i][0], table.header.sizes[i][1]);
		}

		printf("\nAsset table: %zu entries, data section starts at stream offset 0x%zX\n", table.entries.size(), table.dataStartOffset);

		std::vector<int32_t> counts(ff::ASSET_TYPE_COUNT + 1, 0);
		for (const auto& e : table.entries)
		{
			if (e.type >= 0 && e.type <= ff::ASSET_TYPE_COUNT) counts[e.type]++;
			printf("  type=0x%02X (%-14s) headerPlaceholder=%d\n", e.type, ff::AssetTypeName(e.type), e.headerPlaceholder);
		}

		printf("\nType histogram:\n");
		for (size_t t = 0; t < counts.size(); ++t)
		{
			if (counts[t] > 0)
			{
				printf("  %-14s x%d\n", ff::AssetTypeName(static_cast<int32_t>(t)), counts[t]);
			}
		}

		// Opportunistic string scan -- NOT a real parser (doesn't know
		// which bytes belong to which asset), just locates every
		// printable-ASCII NUL-terminated run of 4+ chars in the data
		// section, so the report shows what asset NAMES are present
		// without needing the full per-type field layout yet.
		printf("\nStrings found in the data section (heuristic scan, not attributed to a specific asset yet):\n");
		size_t i = table.dataStartOffset;
		while (i < stream.size())
		{
			if (isprint(stream[i]) && stream[i] != 0)
			{
				size_t start = i;
				while (i < stream.size() && isprint(stream[i]) && stream[i] != 0) ++i;
				if (i - start >= 4 && i < stream.size() && stream[i] == 0)
				{
					printf("  0x%04zX: \"%.*s\"\n", start, static_cast<int>(i - start), reinterpret_cast<const char*>(&stream[start]));
				}
			}
			else
			{
				++i;
			}
		}
	}
}

int main(int argc, char** argv)
{
	if (argc < 2)
	{
		printf("usage: zone_converter <input.ff> [output.ff]\n");
		printf("       zone_converter dumpzone <input.ff> <output.json>\n");
		printf("       zone_converter buildzone <input.json> <output.ff>\n");
		printf("  With no output path (first form), just parses and reports on <input.ff>.\n");
		printf("  dumpzone/buildzone operate on the x64-shaped zone (see zone_json.h) --\n");
		printf("  run dumpzone against an ALREADY-CONVERTED .ff, not the original x86 one.\n");
		return 1;
	}

	const std::string mode = argv[1];
	if (mode == "dumpzone" || mode == "buildzone")
	{
		if (argc < 4)
		{
			fprintf(stderr, "usage: zone_converter %s <input> <output>\n", mode.c_str());
			return 1;
		}

		try
		{
			if (mode == "dumpzone")
			{
				const auto raw = ReadFile(argv[2]);
				if (raw.empty()) { fprintf(stderr, "failed to read %s\n", argv[2]); return 1; }
				const auto decompressed = DecompressZone(raw);
				if (!decompressed) return 1;
				const auto table = ParseAssetTable64(*decompressed);
				if (!table) return 1;

				const auto json = DumpZoneToJson(*decompressed, *table);
				const auto text = json.dump(2);
				WriteFile(argv[3], text.data(), text.size());
				printf("Wrote %s (%zu bytes, %zu assets)\n", argv[3], text.size(), table->entries.size());
			}
			else // buildzone
			{
				const auto raw = ReadFile(argv[2]);
				if (raw.empty()) { fprintf(stderr, "failed to read %s\n", argv[2]); return 1; }
				const auto json = nlohmann::json::parse(raw.begin(), raw.end());
				const auto stream = BuildZoneFromJson(json);
				const auto container = RecompressZone(stream);
				if (container.empty()) return 1;
				WriteFile(argv[3], container.data(), container.size());
				printf("Wrote %s (%zu bytes, decompressed %zu bytes, %zu assets)\n", argv[3], container.size(), stream.size(), json.at("assets").size());

				// Sanity check: re-parse our own output the same way dumpzone
				// would, confirming the asset table/count round-trips.
				const auto reDecompressed = DecompressZone(container);
				if (reDecompressed)
				{
					const auto reTable = ParseAssetTable64(*reDecompressed);
					if (reTable)
					{
						printf("Sanity check: rebuilt zone re-parses OK, %zu assets, data starts at 0x%zX\n", reTable->entries.size(), reTable->dataStartOffset);
					}
					else
					{
						printf("WARNING: rebuilt zone's asset table failed to re-parse\n");
					}
				}
				else
				{
					printf("WARNING: rebuilt zone failed to re-decompress\n");
				}
			}
		}
		catch (const std::exception& ex)
		{
			fprintf(stderr, "%s FAILED: %s\n", mode.c_str(), ex.what());
			return 1;
		}

		return 0;
	}

	const auto raw = ReadFile(argv[1]);
	if (raw.empty())
	{
		fprintf(stderr, "failed to read %s\n", argv[1]);
		return 1;
	}
	printf("read %s: %zu bytes\n", argv[1], raw.size());

	const auto decompressed = DecompressZone(raw);
	if (!decompressed)
	{
		return 1;
	}
	printf("decompressed: %zu bytes\n", decompressed->size());

	const auto table = ParseAssetTable(*decompressed);
	if (!table)
	{
		return 1;
	}
	PrintReport(*decompressed, *table);

	// --- Container-level round-trip smoke test -------------------------
	// Proves the header/zlib pipeline itself is correct and reversible.
	// Does NOT yet touch the asset-table/per-asset struct bytes at all --
	// this recompresses the SAME x86-shaped stream unchanged, so the
	// output is still an x86-struct-sized zone (byte-identical asset
	// data), just round-tripped through decompress->recompress. This is
	// NOT yet the x86->x64 conversion the tool is ultimately for.
	const auto roundTrip = RecompressZone(*decompressed);
	if (!roundTrip.empty())
	{
		WriteFile("roundtrip_container_test.ff", roundTrip.data(), roundTrip.size());
		printf("\nWrote roundtrip_container_test.ff (%zu bytes) -- container-level round trip only, asset bytes unchanged.\n", roundTrip.size());
	}

	// --- Actual x86 -> x64 struct conversion ----------------------------
	// See convert.h's top-of-file comment for the overall strategy
	// (confirmed struct-by-struct conversion for fixed headers, string-
	// anchor boundary detection for opaque trailing data whose exact
	// shape isn't fully reverse engineered yet). This driver walks
	// table.entries in table order (confirmed this session to be the SAME
	// order the data section stores assets in) dispatching each to its
	// converter; anchor strings are hardcoded per-asset since they were
	// read directly out of THIS file during this session's own forensic
	// analysis (see convert.h's header comment on why that makes this
	// converter calibrated for this specific file rather than fully
	// general).
	try
	{
		convert::Cursor cur(*decompressed, table->dataStartOffset);
		convert::Writer dataWriter;

		size_t materialIndex = 0;
		struct NextAnchor { const char* name; size_t headerSize; };
		static const NextAnchor kMaterialNextAnchors[] =
		{
			{ "fonts/gamefonts_gamepad_glow", sizeof(iw4_x86::Material) }, // after material 1 -> material 2
			{ "fonts/gamefonts_ps3",          sizeof(iw4_x86::Material) }, // after material 2 -> material 3
			{ "hud_dpad_ps3",                 sizeof(iw4_x86::Material) }, // after material 3 -> material 4 (the MATERIAL name, found after all 3 images)
			{ "fonts/gamepadFont",            sizeof(iw4_x86::Font_s) },   // after material 4 -> Font
		};

		size_t imageIndex = 0;
		static const NextAnchor kImageNextAnchors[] =
		{
			{ "gamefonts_gamepad_ps3", sizeof(iw4_x86::GfxImage) },     // after image 1 -> image 2
			{ "hud_dpad_ps3",          sizeof(iw4_x86::GfxImage) },     // after image 2 -> image 3
			{ "fonts/gamefonts_gamepad", sizeof(iw4_x86::Material) },   // after image 3 -> material 1
		};

		for (const auto& e : table->entries)
		{
			switch (e.type)
			{
			case ff::ASSET_TYPE_VERTEXDECL:
				convert::ConvertVertexDecl(cur, dataWriter, *decompressed, "trivial_vertcol_simple.hlsl", sizeof(iw4_x86::MaterialVertexShader));
				break;
			case ff::ASSET_TYPE_VERTEXSHADER:
				convert::ConvertVertexShader(cur, dataWriter, *decompressed, "trivial_vertcol_simple.hlsl", sizeof(iw4_x86::MaterialPixelShader));
				break;
			case ff::ASSET_TYPE_PIXELSHADER:
				convert::ConvertPixelShader(cur, dataWriter, *decompressed, "trivial_vertcol_simple2d", sizeof(iw4_x86::MaterialTechniqueSet));
				break;
			case ff::ASSET_TYPE_TECHNIQUE_SET:
				convert::ConvertTechniqueSet(cur, dataWriter);
				break;
			case ff::ASSET_TYPE_IMAGE:
				if (imageIndex >= std::size(kImageNextAnchors))
				{
					throw std::runtime_error("more IMAGE assets than expected");
				}
				convert::ConvertGfxImage(cur, dataWriter, *decompressed, kImageNextAnchors[imageIndex].name, kImageNextAnchors[imageIndex].headerSize);
				++imageIndex;
				break;
			case ff::ASSET_TYPE_MATERIAL:
				if (materialIndex >= std::size(kMaterialNextAnchors))
				{
					throw std::runtime_error("more MATERIAL assets than expected");
				}
				convert::ConvertMaterial(cur, dataWriter, *decompressed, kMaterialNextAnchors[materialIndex].name, kMaterialNextAnchors[materialIndex].headerSize);
				++materialIndex;
				break;
			case ff::ASSET_TYPE_FONT:
				convert::ConvertFont(cur, dataWriter);
				break;
			case ff::ASSET_TYPE_LOCALIZE_ENTRY:
				convert::ConvertLocalizeEntry(cur, dataWriter);
				break;
			case ff::ASSET_TYPE_RAWFILE:
				convert::ConvertRawFile(cur, dataWriter);
				break;
			default:
				throw std::runtime_error("unhandled asset type " + std::to_string(e.type) + " -- this file wasn't expected to contain it");
			}
		}

		printf("\nConversion: consumed %zu of %zu x86 data-section bytes, produced %zu x64 data-section bytes\n",
			cur.pos - table->dataStartOffset, decompressed->size() - table->dataStartOffset, dataWriter.Size());

		if (cur.pos != decompressed->size())
		{
			printf("WARNING: %zu trailing x86 bytes were not consumed (parse ended short of EOF) -- output is likely wrong.\n", decompressed->size() - cur.pos);
		}

		// Rebuild the full x64 stream: StreamHeader (pass-through -- see
		// ff_format.h, sizes[] semantics aren't confirmed, so scaling them
		// isn't attempted; if the real x64 loader validates these against
		// actual data size this may need revisiting) + widened asset table
		// (AssetTableEntry64, 16B each) + the converted data section.
		std::vector<uint8_t> x64Stream;
		x64Stream.reserve(sizeof(ff::StreamHeader) + 4 + table->entries.size() * sizeof(ff::AssetTableEntry64) + dataWriter.Size());

		const auto* hdrBytes = reinterpret_cast<const uint8_t*>(&table->header);
		x64Stream.insert(x64Stream.end(), hdrBytes, hdrBytes + sizeof(ff::StreamHeader));

		const uint32_t count = static_cast<uint32_t>(table->entries.size());
		const auto* countBytes = reinterpret_cast<const uint8_t*>(&count);
		x64Stream.insert(x64Stream.end(), countBytes, countBytes + sizeof(count));

		for (const auto& e : table->entries)
		{
			ff::AssetTableEntry64 e64{};
			e64.headerPlaceholder = -1;
			e64.type = e.type;
			e64.pad = 0;
			const auto* eBytes = reinterpret_cast<const uint8_t*>(&e64);
			x64Stream.insert(x64Stream.end(), eBytes, eBytes + sizeof(e64));
		}

		x64Stream.insert(x64Stream.end(), dataWriter.out.begin(), dataWriter.out.end());

		const auto x64Container = RecompressZone(x64Stream);
		if (!x64Container.empty())
		{
			const char* outPath = (argc >= 3) ? argv[2] : "serenity_controller_common_x64.ff";
			WriteFile(outPath, x64Container.data(), x64Container.size());
			printf("\nWrote %s (%zu bytes, x64-converted, decompressed size %zu)\n", outPath, x64Container.size(), x64Stream.size());

			// --- Sanity check: re-parse our own output the same way we
			// parsed the input, using AssetTableEntry64 this time. ---
			const auto reDecompressed = DecompressZone(x64Container);
			if (reDecompressed && *reDecompressed == x64Stream)
			{
				printf("Sanity check: re-decompressing the output reproduces the exact stream we compressed (container round-trip OK).\n");

				if (reDecompressed->size() >= sizeof(ff::StreamHeader) + 4)
				{
					uint32_t reCount = 0;
					memcpy(&reCount, reDecompressed->data() + sizeof(ff::StreamHeader), 4);
					printf("Sanity check: re-read asset count = %u (expected %zu)\n", reCount, table->entries.size());

					size_t off = sizeof(ff::StreamHeader) + 4 + static_cast<size_t>(reCount) * sizeof(ff::AssetTableEntry64);
					printf("Sanity check: x64 data section would start at 0x%zX (stream size %zu)\n", off, reDecompressed->size());
				}
			}
			else
			{
				printf("WARNING: sanity check FAILED -- re-decompressing our own output did not reproduce the stream we compressed.\n");
			}
		}
	}
	catch (const std::exception& ex)
	{
		fprintf(stderr, "\nx86->x64 conversion FAILED: %s\n", ex.what());
		return 1;
	}

	return 0;
}
