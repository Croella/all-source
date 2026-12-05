#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <optional>
#include <stdexcept>

#include "json.hpp"
#include "ff_format.h"
#include "iw4_structs_x64.h"
#include "convert.h" // Cursor / Writer / FindAnchor / CopyRawTo -- generic, not x86-specific

// dumpzone/buildzone: decompile an x64-shaped .ff zone stream (the format
// convert.h's ConvertXxx functions PRODUCE -- run this against
// iw4mp/serenity/assets/serenity_controller_common.ff AFTER conversion,
// not the original x86 file) into a human-editable JSON file, and rebuild
// a JSON file (with or without edits) back into a valid x64 zone stream.
//
// Each Dump*/Build* pair below mirrors the READ ORDER of convert.h's
// corresponding Convert* function exactly (header -> name -> any owned
// variable-length data -> trailing opaque blob, in whatever order that
// specific asset type actually uses -- e.g. Material's optional
// MaterialTextureDef array comes AFTER its name string, not before). FONT
// gets a fully-structured, hand-editable "glyphs" array -- the actual
// point of this feature. Every other type dumps its fixed header as hex
// (not intended for hand-editing, just lossless round-trip) plus its name
// as a real string where one exists, plus a trailing opaque hex blob
// bounded by the same string-anchor technique convert.h already
// established and verified for this file's less-understood trailing data.
namespace zonejson
{
	using nlohmann::json;

	inline std::string ToHex(const uint8_t* data, size_t len)
	{
		static const char* digits = "0123456789abcdef";
		std::string out;
		out.reserve(len * 2);
		for (size_t i = 0; i < len; ++i)
		{
			out.push_back(digits[data[i] >> 4]);
			out.push_back(digits[data[i] & 0xF]);
		}
		return out;
	}

	inline std::vector<uint8_t> FromHex(const std::string& hex)
	{
		if (hex.size() % 2 != 0)
		{
			throw std::runtime_error("FromHex: odd-length hex string");
		}
		std::vector<uint8_t> out(hex.size() / 2);
		for (size_t i = 0; i < out.size(); ++i)
		{
			out[i] = static_cast<uint8_t>(std::stoul(hex.substr(i * 2, 2), nullptr, 16));
		}
		return out;
	}

	template <typename T>
	std::string HexOf(const T& v) { return ToHex(reinterpret_cast<const uint8_t*>(&v), sizeof(T)); }

	template <typename T>
	T FromHexOf(const std::string& hex)
	{
		const auto bytes = FromHex(hex);
		if (bytes.size() != sizeof(T)) throw std::runtime_error("FromHexOf: size mismatch");
		T v{};
		memcpy(&v, bytes.data(), sizeof(T));
		return v;
	}

	// --- Font: the fully-editable path ----------------------------------
	inline json GlyphToJson(const iw4_x64::Glyph& g)
	{
		return json{
			{"letter", g.letter}, {"x0", g.x0}, {"y0", g.y0}, {"dx", g.dx},
			{"pixelWidth", g.pixelWidth}, {"pixelHeight", g.pixelHeight},
			{"s0", g.s0}, {"t0", g.t0}, {"s1", g.s1}, {"t1", g.t1}
		};
	}

	inline iw4_x64::Glyph GlyphFromJson(const json& j)
	{
		iw4_x64::Glyph g{};
		g.letter = j.at("letter").get<uint16_t>();
		g.x0 = static_cast<int8_t>(j.at("x0").get<int>());
		g.y0 = static_cast<int8_t>(j.at("y0").get<int>());
		g.dx = static_cast<uint8_t>(j.at("dx").get<int>());
		g.pixelWidth = static_cast<uint8_t>(j.at("pixelWidth").get<int>());
		g.pixelHeight = static_cast<uint8_t>(j.at("pixelHeight").get<int>());
		g._reserved = 0;
		g.s0 = j.at("s0").get<float>();
		g.t0 = j.at("t0").get<float>();
		g.s1 = j.at("s1").get<float>();
		g.t1 = j.at("t1").get<float>();
		return g;
	}

	inline json DumpFont(convert::Cursor& cur)
	{
		const auto f = cur.Read<iw4_x64::Font_s>();
		const auto name = cur.ReadString();

		json glyphs = json::array();
		for (int32_t i = 0; i < f.glyphCount; ++i)
		{
			glyphs.push_back(GlyphToJson(cur.Read<iw4_x64::Glyph>()));
		}

		return json{
			{"type", ff::ASSET_TYPE_FONT}, {"typeName", "FONT"}, {"kind", "font"},
			{"fontName", name},
			{"pixelHeight", f.pixelHeight},
			// material/glowMaterial are cross-asset "block-tagged" references
			// (see convert.h), not real pointers -- dumped as plain integers,
			// not by-name, since this tool doesn't resolve asset references.
			{"material", static_cast<int64_t>(f.material)},
			{"glowMaterial", static_cast<int64_t>(f.glowMaterial)},
			{"glyphs", glyphs}
		};
	}

	// glyphCount is ALWAYS recomputed from glyphs.size() (never trusted
	// from a stored field) -- this is what makes adding/removing a glyph
	// by editing the array actually take effect.
	inline void BuildFont(const json& j, convert::Writer& w)
	{
		const auto& glyphsJ = j.at("glyphs");

		iw4_x64::Font_s f{};
		f.fontName = static_cast<uint64_t>(-1); // unresolved placeholder, same convention as every other name pointer this tool writes
		f.pixelHeight = j.at("pixelHeight").get<int32_t>();
		f.glyphCount = static_cast<int32_t>(glyphsJ.size());
		f.material = static_cast<uint64_t>(j.at("material").get<int64_t>());
		f.glowMaterial = static_cast<uint64_t>(j.at("glowMaterial").get<int64_t>());
		f.glyphs = static_cast<uint64_t>(-1);
		w.Write(f);
		w.WriteString(j.at("fontName").get<std::string>());
		for (const auto& gj : glyphsJ) w.Write(GlyphFromJson(gj));
	}

	// --- GfxImage ---------------------------------------------------------
	inline json DumpGfxImage(convert::Cursor& cur, const std::vector<uint8_t>& stream, const std::string& nextAnchorName, size_t nextHeaderSize)
	{
		const auto img = cur.Read<iw4_x64::GfxImage>();
		const auto headerHex = HexOf(img);
		const auto name = cur.ReadString();
		const auto anchor = convert::FindAnchor(stream, cur.pos, nextAnchorName, nextHeaderSize);
		const auto trailingHex = ToHex(stream.data() + cur.pos, anchor - cur.pos);
		cur.pos = anchor;
		return json{ {"type", ff::ASSET_TYPE_IMAGE}, {"typeName", "IMAGE"}, {"kind", "opaque"}, {"headerHex", headerHex}, {"name", name}, {"trailingHex", trailingHex} };
	}

	inline void BuildGfxImage(const json& j, convert::Writer& w)
	{
		const auto img = FromHexOf<iw4_x64::GfxImage>(j.at("headerHex").get<std::string>());
		w.Write(img);
		w.WriteString(j.at("name").get<std::string>());
		const auto trailing = FromHex(j.at("trailingHex").get<std::string>());
		w.WriteRaw(trailing.data(), trailing.size());
	}

	// --- Material (header -> name -> OPTIONAL inline MaterialTextureDef[]
	// -> trailing opaque blob, in that order -- see convert.h::ConvertMaterial) ---
	inline json DumpMaterial(convert::Cursor& cur, const std::vector<uint8_t>& stream, const std::string& nextAnchorName, size_t nextHeaderSize)
	{
		const auto m = cur.Read<iw4_x64::Material>();
		const auto headerHex = HexOf(m);
		const auto name = cur.ReadString();

		json textureDefs = json::array();
		if (m.textureTable == static_cast<uint64_t>(-1))
		{
			for (int i = 0; i < m.textureCount; ++i)
			{
				const auto t = cur.Read<iw4_x64::MaterialTextureDef>();
				textureDefs.push_back(HexOf(t));
			}
		}

		const auto anchor = convert::FindAnchor(stream, cur.pos, nextAnchorName, nextHeaderSize);
		const auto trailingHex = ToHex(stream.data() + cur.pos, anchor - cur.pos);
		cur.pos = anchor;

		json j{ {"type", ff::ASSET_TYPE_MATERIAL}, {"typeName", "MATERIAL"}, {"kind", "opaque"}, {"headerHex", headerHex}, {"name", name}, {"trailingHex", trailingHex} };
		if (!textureDefs.empty()) j["textureDefsHex"] = textureDefs;
		return j;
	}

	inline void BuildMaterial(const json& j, convert::Writer& w)
	{
		const auto m = FromHexOf<iw4_x64::Material>(j.at("headerHex").get<std::string>());
		w.Write(m);
		w.WriteString(j.at("name").get<std::string>());
		if (j.contains("textureDefsHex"))
		{
			for (const auto& th : j.at("textureDefsHex"))
			{
				w.Write(FromHexOf<iw4_x64::MaterialTextureDef>(th.get<std::string>()));
			}
		}
		const auto trailing = FromHex(j.at("trailingHex").get<std::string>());
		w.WriteRaw(trailing.data(), trailing.size());
	}

	// --- MaterialTechniqueSet (fixed size, no name-then-blob split beyond
	// the struct+name -- see convert.h::ConvertTechniqueSet) --------------
	inline json DumpTechniqueSet(convert::Cursor& cur)
	{
		const auto t = cur.Read<iw4_x64::MaterialTechniqueSet>();
		const auto headerHex = HexOf(t);
		const auto name = cur.ReadString();
		return json{ {"type", ff::ASSET_TYPE_TECHNIQUE_SET}, {"typeName", "TECHNIQUE_SET"}, {"kind", "opaque"}, {"headerHex", headerHex}, {"name", name}, {"trailingHex", ""} };
	}

	inline void BuildTechniqueSet(const json& j, convert::Writer& w)
	{
		w.Write(FromHexOf<iw4_x64::MaterialTechniqueSet>(j.at("headerHex").get<std::string>()));
		w.WriteString(j.at("name").get<std::string>());
	}

	// --- PixelShader / VertexShader (fixed header -> name -> raw bytecode
	// blob up to next anchor) ---------------------------------------------
	inline json DumpPixelShader(convert::Cursor& cur, const std::vector<uint8_t>& stream, const std::string& nextAnchorName, size_t nextHeaderSize)
	{
		const auto s = cur.Read<iw4_x64::MaterialPixelShader>();
		const auto headerHex = HexOf(s);
		const auto name = cur.ReadString();
		const auto anchor = convert::FindAnchor(stream, cur.pos, nextAnchorName, nextHeaderSize);
		const auto trailingHex = ToHex(stream.data() + cur.pos, anchor - cur.pos);
		cur.pos = anchor;
		return json{ {"type", ff::ASSET_TYPE_PIXELSHADER}, {"typeName", "PIXELSHADER"}, {"kind", "opaque"}, {"headerHex", headerHex}, {"name", name}, {"trailingHex", trailingHex} };
	}

	inline void BuildPixelShader(const json& j, convert::Writer& w)
	{
		w.Write(FromHexOf<iw4_x64::MaterialPixelShader>(j.at("headerHex").get<std::string>()));
		w.WriteString(j.at("name").get<std::string>());
		const auto trailing = FromHex(j.at("trailingHex").get<std::string>());
		w.WriteRaw(trailing.data(), trailing.size());
	}

	inline json DumpVertexShader(convert::Cursor& cur, const std::vector<uint8_t>& stream, const std::string& nextAnchorName, size_t nextHeaderSize)
	{
		const auto s = cur.Read<iw4_x64::MaterialVertexShader>();
		const auto headerHex = HexOf(s);
		const auto name = cur.ReadString();
		const auto anchor = convert::FindAnchor(stream, cur.pos, nextAnchorName, nextHeaderSize);
		const auto trailingHex = ToHex(stream.data() + cur.pos, anchor - cur.pos);
		cur.pos = anchor;
		return json{ {"type", ff::ASSET_TYPE_VERTEXSHADER}, {"typeName", "VERTEXSHADER"}, {"kind", "opaque"}, {"headerHex", headerHex}, {"name", name}, {"trailingHex", trailingHex} };
	}

	inline void BuildVertexShader(const json& j, convert::Writer& w)
	{
		w.Write(FromHexOf<iw4_x64::MaterialVertexShader>(j.at("headerHex").get<std::string>()));
		w.WriteString(j.at("name").get<std::string>());
		const auto trailing = FromHex(j.at("trailingHex").get<std::string>());
		w.WriteRaw(trailing.data(), trailing.size());
	}

	// --- VertexDecl (fixed header, NO separate name-string read -- see
	// convert.h::ConvertVertexDecl -- then raw blob up to next anchor) ----
	inline json DumpVertexDecl(convert::Cursor& cur, const std::vector<uint8_t>& stream, const std::string& nextAnchorName, size_t nextHeaderSize)
	{
		const auto d = cur.Read<iw4_x64::MaterialVertexDeclaration>();
		const auto headerHex = HexOf(d);
		const auto anchor = convert::FindAnchor(stream, cur.pos, nextAnchorName, nextHeaderSize);
		const auto trailingHex = ToHex(stream.data() + cur.pos, anchor - cur.pos);
		cur.pos = anchor;
		return json{ {"type", ff::ASSET_TYPE_VERTEXDECL}, {"typeName", "VERTEXDECL"}, {"kind", "opaque"}, {"headerHex", headerHex}, {"trailingHex", trailingHex} };
	}

	inline void BuildVertexDecl(const json& j, convert::Writer& w)
	{
		w.Write(FromHexOf<iw4_x64::MaterialVertexDeclaration>(j.at("headerHex").get<std::string>()));
		const auto trailing = FromHex(j.at("trailingHex").get<std::string>());
		w.WriteRaw(trailing.data(), trailing.size());
	}

	// --- LocalizeEntry (see convert.h::ConvertLocalizeEntry for the
	// empirically-confirmed on-disk shape: {value=-1,name=-1} + 2-byte
	// scriptString index + ONE name string) --------------------------------
	inline json DumpLocalizeEntry(convert::Cursor& cur)
	{
		const auto e = cur.Read<iw4_x64::LocalizeEntry>();
		const auto scriptStringIndex = cur.Read<uint16_t>();
		const auto name = cur.ReadString();
		return json{
			{"type", ff::ASSET_TYPE_LOCALIZE_ENTRY}, {"typeName", "LOCALIZE_ENTRY"}, {"kind", "opaque"},
			{"headerHex", HexOf(e)}, {"scriptStringIndex", scriptStringIndex}, {"name", name}, {"trailingHex", ""}
		};
	}

	inline void BuildLocalizeEntry(const json& j, convert::Writer& w)
	{
		w.Write(FromHexOf<iw4_x64::LocalizeEntry>(j.at("headerHex").get<std::string>()));
		w.Write(j.at("scriptStringIndex").get<uint16_t>());
		w.WriteString(j.at("name").get<std::string>());
	}

	// --- RawFile (compressedLen gives the exact trailing blob size, no
	// anchor search needed) ------------------------------------------------
	inline json DumpRawFile(convert::Cursor& cur)
	{
		const auto r = cur.Read<iw4_x64::RawFile>();
		const auto name = cur.ReadString();
		const auto payload = ToHex(cur.in.data() + cur.pos, static_cast<size_t>(r.compressedLen));
		cur.pos += static_cast<size_t>(r.compressedLen);
		return json{ {"type", ff::ASSET_TYPE_RAWFILE}, {"typeName", "RAWFILE"}, {"kind", "opaque"}, {"headerHex", HexOf(r)}, {"name", name}, {"trailingHex", payload} };
	}

	inline void BuildRawFile(const json& j, convert::Writer& w)
	{
		auto r = FromHexOf<iw4_x64::RawFile>(j.at("headerHex").get<std::string>());
		const auto payload = FromHex(j.at("trailingHex").get<std::string>());
		// compressedLen must match the actual trailing payload -- recompute
		// rather than trust the stored header field, same "don't trust a
		// stored count when the data itself can prove it" rule as Font's
		// glyphCount.
		r.compressedLen = static_cast<int32_t>(payload.size());
		w.Write(r);
		w.WriteString(j.at("name").get<std::string>());
		w.WriteRaw(payload.data(), payload.size());
	}
}
