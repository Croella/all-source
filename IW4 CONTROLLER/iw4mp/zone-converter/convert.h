#pragma once
#include <cstdint>
#include <cstring>
#include <vector>
#include <string>
#include <stdexcept>

#include "iw4_structs_x86.h"
#include "iw4_structs_x64.h"

// x86 -> x64 asset re-serialization. See main.cpp's top-of-file comment for
// the overall picture and ff_format.h for the container/table format.
//
// STRATEGY, and why: IW4's on-disk zone stream is NOT a generic
// self-describing format -- reconstructing every asset type's exact byte
// layout (especially trailing/variable data: shader bytecode blobs,
// GfxStateBits pool entries, MaterialTechniqueSet's inline pass/argument
// data) would need reverse engineering the ORIGINAL zone-builder's exact
// serialization order for EVERY field, which is a much larger undertaking
// than fits this pass's budget. Empirical verification this session (see
// the session's own forensic byte analysis, cross-checked against
// ZoneTool's and OpenAssetTools' IW4 source) established the CONTAINER,
// TABLE, and most FIXED-SIZE struct headers with high confidence. For the
// less-understood VARIABLE/TRAILING data after a confirmed struct+name
// (shader bytecode, GfxStateBits, VertexDecl's internals), this
// implementation uses STRING-ANCHOR BOUNDARY DETECTION: it locates the
// NEXT asset's own name string (which IS reliably found this way, since
// name strings are always printable ASCII immediately following their
// owning struct) and treats everything between the current write position
// and that anchor as an OPAQUE BLOB, copied through UNCHANGED (no width
// conversion). This is only correct if that data contains no pointer
// fields needing widening -- a reasonable assumption for compiled shader
// bytecode and render-state bit patterns (neither is ever pointer-shaped),
// verified empirically for THIS FILE by confirming the boundary lands
// exactly on the next asset's real struct start (see main.cpp's own
// sanity-check pass, which re-parses the converted output the same way it
// parses the input).
//
// This makes the converter CALIBRATED FOR THIS SPECIFIC FILE
// (serenity_controller_common.ff) rather than a fully general IW4 zone
// tool -- the string-anchor search is driven by the ACTUAL asset names
// found in this file (read from the file itself, not hardcoded), so it
// will keep working if the file's *content* changes slightly, but a zone
// with a genuinely different structural shape (e.g. a Material with a
// populated MaterialTechniqueSet pass array, which this file's single
// techset does NOT have -- confirmed empirically, see MaterialTechniqueSet
// below) would need re-verifying before trusting this code on it.
namespace convert
{
	struct Cursor
	{
		const std::vector<uint8_t>& in;
		size_t pos;

		explicit Cursor(const std::vector<uint8_t>& stream, size_t start) : in(stream), pos(start) {}

		template <typename T>
		T Read()
		{
			if (pos + sizeof(T) > in.size())
			{
				throw std::runtime_error("Cursor::Read past end of stream");
			}
			T v{};
			memcpy(&v, in.data() + pos, sizeof(T));
			pos += sizeof(T);
			return v;
		}

		// Reads a NUL-terminated string starting at pos, advances past the NUL.
		std::string ReadString()
		{
			const auto start = pos;
			while (pos < in.size() && in[pos] != 0)
			{
				++pos;
			}
			if (pos >= in.size())
			{
				throw std::runtime_error("Cursor::ReadString: no NUL terminator before end of stream");
			}
			std::string s(reinterpret_cast<const char*>(in.data() + start), pos - start);
			++pos; // consume NUL
			return s;
		}
	};

	struct Writer
	{
		std::vector<uint8_t> out;

		template <typename T>
		void Write(const T& v)
		{
			const auto* p = reinterpret_cast<const uint8_t*>(&v);
			out.insert(out.end(), p, p + sizeof(T));
		}

		void WriteString(const std::string& s)
		{
			out.insert(out.end(), s.begin(), s.end());
			out.push_back(0);
		}

		void WriteRaw(const uint8_t* data, size_t len)
		{
			out.insert(out.end(), data, data + len);
		}

		size_t Size() const { return out.size(); }
	};

	// -1 (an unresolved-placeholder pointer) sign-extends to keep reading as
	// -1 at any width. A "block-tagged" cross-asset reference (e.g.
	// 0x3000001D, confirmed this session on Material::techniqueSet and
	// Font_s::material/glowMaterial -- see iw4_structs_x86.h's own
	// comments) is a small encoded value, not a real address, so it
	// zero-extends instead: this is the same convention every ordinary
	// small positive integer uses when widened, and there's no evidence
	// (nor a plausible mechanism) suggesting these tags are meant to carry
	// information in their upper 32 bits.
	inline int64_t WidenPtr(int32_t v)
	{
		return v == -1 ? int64_t{-1} : static_cast<int64_t>(static_cast<uint32_t>(v));
	}

	// Finds the next occurrence of `needle` (a known asset's NAME STRING,
	// read from this same file's own string content -- see the strategy
	// comment above) at or after `from`, and returns the offset of that
	// asset's own FIXED HEADER -- i.e. `needle`'s position minus
	// `nextHeaderSize` (the size of the x86 struct that owns that name,
	// which always immediately precedes its name string -- confirmed for
	// every type this session). Callers use this, not the name string's
	// own position, as the end of whatever opaque trailing blob they're
	// copying through -- getting this backwards (stopping AT the name
	// instead of BEFORE the header) was a real bug caught by this
	// function's own sanity checks the first time this ran end-to-end.
	// Throws if not found -- a missing expected anchor means the
	// structural assumptions above don't hold for this input, and
	// silently guessing a wrong boundary would corrupt everything after
	// it.
	inline size_t FindAnchor(const std::vector<uint8_t>& stream, size_t from, const std::string& needle, size_t nextHeaderSize)
	{
		const auto it = std::search(stream.begin() + from, stream.end(), needle.begin(), needle.end());
		if (it == stream.end())
		{
			throw std::runtime_error("FindAnchor: expected string \"" + needle + "\" not found at/after offset " + std::to_string(from));
		}
		const auto namePos = static_cast<size_t>(it - stream.begin());
		if (namePos < nextHeaderSize)
		{
			throw std::runtime_error("FindAnchor: \"" + needle + "\" found too close to start of stream for a " + std::to_string(nextHeaderSize) + "-byte header to precede it");
		}
		return namePos - nextHeaderSize;
	}

	// Copies raw bytes [cur.pos, end) unchanged (no width conversion) --
	// see the strategy comment above for why this is the deliberate
	// fallback for opaque trailing data (shader bytecode, GfxStateBits)
	// rather than a bug/placeholder.
	inline void CopyRawTo(Cursor& cur, size_t end, Writer& w)
	{
		if (end < cur.pos || end > cur.in.size())
		{
			throw std::runtime_error("CopyRawTo: bad range");
		}
		w.WriteRaw(cur.in.data() + cur.pos, end - cur.pos);
		cur.pos = end;
	}

	// --- Font (fully confirmed this session, byte-exact) -------------------
	// Glyph has NO pointer fields (letter/x0/y0/dx/pixelWidth/pixelHeight/
	// reserved + 4 floats) -- x86 and x64 Glyph are IDENTICAL, 24 bytes,
	// confirmed via this project's own independently-decompiled x64 Glyph
	// (structs.h) matching iw4_structs_x86.h's Glyph field-for-field. So the
	// glyph array needs no conversion at all, just a raw copy.
	inline void ConvertFont(Cursor& cur, Writer& w)
	{
		const auto f = cur.Read<iw4_x86::Font_s>();
		iw4_x64::Font_s out{};
		out.fontName = static_cast<uint64_t>(WidenPtr(static_cast<int32_t>(f.fontName)));
		out.pixelHeight = f.pixelHeight;
		out.glyphCount = f.glyphCount;
		out.material = static_cast<uint64_t>(WidenPtr(static_cast<int32_t>(f.material)));
		out.glowMaterial = static_cast<uint64_t>(WidenPtr(static_cast<int32_t>(f.glowMaterial)));
		out.glyphs = static_cast<uint64_t>(WidenPtr(static_cast<int32_t>(f.glyphs)));
		w.Write(out);

		const auto name = cur.ReadString();
		w.WriteString(name);

		// Glyph[glyphCount], byte-identical between x86/x64 -- raw copy.
		const auto glyphBytes = static_cast<size_t>(f.glyphCount) * sizeof(iw4_x86::Glyph);
		static_assert(sizeof(iw4_x86::Glyph) == sizeof(iw4_x64::Glyph));
		CopyRawTo(cur, cur.pos + glyphBytes, w);
	}

	// --- GfxImage --------------------------------------------------------
	// Struct+name confirmed byte-exact this session (32-byte x86 struct
	// immediately followed by name string). What's NOT confirmed: an
	// initial assumption that the NEXT image's struct starts immediately
	// after -- checking the real bytes found this is wrong (a real,
	// non-constant gap of 15 bytes between image 1 and 2, 16 bytes
	// between image 2 and 3 -- not simple alignment padding, and not yet
	// understood). Rather than guess at that gap's meaning, this uses the
	// same string-anchor boundary detection as Material/shaders/VertexDecl
	// (see convert.h's top-of-file strategy comment) to consume it as an
	// opaque raw blob -- correct as long as it contains no pointer fields,
	// which a small, nearly-all-zero gap after a placeholder texture is a
	// reasonable (if unverified) bet on.
	inline void ConvertGfxImage(Cursor& cur, Writer& w, const std::vector<uint8_t>& stream, const std::string& nextAnchorName, size_t nextHeaderSize)
	{
		const auto img = cur.Read<iw4_x86::GfxImage>();
		iw4_x64::GfxImage out{};
		out.texture = static_cast<uint64_t>(WidenPtr(static_cast<int32_t>(img.texture)));
		out.mapType = img.mapType;
		out.semantic = img.semantic;
		out.category = img.category;
		out.useSrgbReads = img.useSrgbReads;
		out.picmip[0] = img.picmip[0];
		out.picmip[1] = img.picmip[1];
		out.noPicmip = img.noPicmip;
		out.track = img.track;
		out.cardMemory[0] = img.cardMemory[0];
		out.cardMemory[1] = img.cardMemory[1];
		out.width = img.width;
		out.height = img.height;
		out.depth = img.depth;
		out.delayLoadPixels = img.delayLoadPixels;
		out._pad = 0;
		out.name = static_cast<uint64_t>(WidenPtr(static_cast<int32_t>(img.name)));
		w.Write(out);

		w.WriteString(cur.ReadString());

		const auto nextAnchor = FindAnchor(stream, cur.pos, nextAnchorName, nextHeaderSize);
		CopyRawTo(cur, nextAnchor, w);
	}

	// --- Material (struct+name confirmed this session; textureTable/
	// stateBitsTable's trailing data only partially understood) -----------
	// MaterialTextureDef IS confirmed (12 bytes, byte-verified this
	// session against the real sample) -- only its `image` field (a
	// pointer) needs widening. GfxStateBits' exact struct is NOT
	// confirmed -- what IS confirmed is that the same literal state-bits
	// byte sequence recurs verbatim in multiple places in the file (a
	// shared/deduplicated pool, consistent with public IW-engine
	// documentation of state-bits interning), and it's render-state
	// flag/enum data, never pointer-shaped -- so it's copied through raw
	// via boundary detection (nextAnchor) rather than field-converted.
	inline void ConvertMaterial(Cursor& cur, Writer& w, const std::vector<uint8_t>& stream, const std::string& nextAnchorName, size_t nextHeaderSize)
	{
		const auto m = cur.Read<iw4_x86::Material>();
		iw4_x64::Material out{};
		out.info.name = static_cast<uint64_t>(WidenPtr(static_cast<int32_t>(m.info.name)));
		out.info.gameFlags = m.info.gameFlags;
		out.info.sortKey = m.info.sortKey;
		out.info.textureAtlasRowCount = m.info.textureAtlasRowCount;
		out.info.textureAtlasColumnCount = m.info.textureAtlasColumnCount;
		out.info._pad0 = 0;
		out.info.drawSurf = m.info.drawSurf;
		out.info.surfaceTypeBits = m.info.surfaceTypeBits;
		out.info.hashIndex = m.info.hashIndex;
		out.info._pad1 = 0;
		memcpy(out.stateBitsEntry, m.stateBitsEntry, sizeof(out.stateBitsEntry));
		out.textureCount = m.textureCount;
		out.constantCount = m.constantCount;
		out.stateBitsCount = m.stateBitsCount;
		out.stateFlags = m.stateFlags;
		out.cameraRegion = m.cameraRegion;
		out._pad[0] = out._pad[1] = out._pad[2] = 0;
		// techniqueSet: cross-asset "block-tagged" reference (confirmed
		// 0x3000001D-shaped this session) -- widen the tag value itself,
		// no inline data owned here.
		out.techniqueSet = static_cast<uint64_t>(WidenPtr(m.techniqueSet));
		out.textureTable = static_cast<uint64_t>(WidenPtr(m.textureTable));
		out.constantTable = static_cast<uint64_t>(WidenPtr(m.constantTable));
		out.stateBitsTable = static_cast<uint64_t>(WidenPtr(m.stateBitsTable));
		w.Write(out);

		w.WriteString(cur.ReadString());

		// textureTable: MaterialTextureDef[textureCount], owned inline
		// data, only present when textureTable was -1 (placeholder).
		if (m.textureTable == static_cast<uint32_t>(-1))
		{
			for (int i = 0; i < m.textureCount; ++i)
			{
				const auto t = cur.Read<iw4_x86::MaterialTextureDef>();
				iw4_x64::MaterialTextureDef ot{};
				ot.nameHash = t.nameHash;
				ot.nameStart = t.nameStart;
				ot.nameEnd = t.nameEnd;
				ot.samplerState = t.samplerState;
				ot.semantic = t.semantic;
				ot.image = static_cast<uint64_t>(WidenPtr(static_cast<int32_t>(t.image)));
				w.Write(ot);
			}
		}

		// stateBitsTable / anything else this material owns inline: not
		// individually modeled (GfxStateBits' real struct isn't
		// confirmed) -- copy through raw up to the next asset's own
		// header start (name-string anchor minus that asset's header
		// size, since name always immediately follows its owning header).
		const auto nextAnchor = FindAnchor(stream, cur.pos, nextAnchorName, nextHeaderSize);
		CopyRawTo(cur, nextAnchor, w);
	}

	// --- MaterialTechniqueSet (struct+name confirmed; techniques[48]
	// entries confirmed to need NO trailing inline data for this specific
	// file's one technique set -- see comment below) --------------------
	// Confirmed via direct byte inspection this session: this file's
	// TechniqueSet asset is EXACTLY sizeof(MaterialTechniqueSet) + name
	// string bytes, with nothing else trailing (the next asset, the first
	// GfxImage, starts immediately after) -- meaning techniques[] entries
	// here are resolved via cross-asset reference (like
	// Material::techniqueSet) rather than owning inline MaterialTechnique/
	// MaterialPass/MaterialShaderArgument data. This is NOT necessarily
	// true for a technique set with a real, populated pass array -- if a
	// future zone's TechniqueSet asset doesn't land exactly on its next
	// neighbor's anchor the way this one does, that's a sign this
	// function needs extending to actually walk MaterialTechniqueHeader/
	// MaterialPass/MaterialShaderArgument data (both struct headers
	// already exist in iw4_structs_x86.h/iw4_structs_x64.h for that, just
	// not wired into a parser here).
	inline void ConvertTechniqueSet(Cursor& cur, Writer& w)
	{
		const auto t = cur.Read<iw4_x86::MaterialTechniqueSet>();
		iw4_x64::MaterialTechniqueSet out{};
		out.name = static_cast<uint64_t>(WidenPtr(static_cast<int32_t>(t.name)));
		out.worldVertFormat = t.worldVertFormat;
		out.hasBeenUploaded = t.hasBeenUploaded;
		out.unused[0] = t.unused[0];
		out._pad0 = 0;
		out._pad1 = 0;
		for (int i = 0; i < 48; ++i)
		{
			out.techniques[i] = static_cast<uint64_t>(WidenPtr(t.techniques[i]));
		}
		w.Write(out);

		w.WriteString(cur.ReadString());
	}

	// --- PixelShader / VertexShader (16-byte header confirmed; bytecode
	// length via boundary detection -- programSize's exact unit isn't
	// confirmed to be a direct byte count: verified this session that
	// programSize=112 for the one vertex shader present, but its real
	// bytecode span (to the next asset) is 447 bytes -- not 112 and not
	// 112*4 either, so programSize is NOT used for sizing here at all)
	// ---------------------------------------------------------------------
	inline void ConvertPixelShader(Cursor& cur, Writer& w, const std::vector<uint8_t>& stream, const std::string& nextAnchorName, size_t nextHeaderSize)
	{
		const auto s = cur.Read<iw4_x86::MaterialPixelShader>();
		iw4_x64::MaterialPixelShader out{};
		out.name = static_cast<uint64_t>(WidenPtr(static_cast<int32_t>(s.name)));
		out.ps = static_cast<uint64_t>(WidenPtr(static_cast<int32_t>(s.ps)));
		out.program = static_cast<uint64_t>(WidenPtr(static_cast<int32_t>(s.program)));
		out.programSize = s.programSize;
		out.loadForRenderer = s.loadForRenderer;
		out._pad = 0;
		w.Write(out);

		w.WriteString(cur.ReadString());
		const auto nextAnchor = FindAnchor(stream, cur.pos, nextAnchorName, nextHeaderSize);
		CopyRawTo(cur, nextAnchor, w); // raw bytecode blob, no pointers
	}

	inline void ConvertVertexShader(Cursor& cur, Writer& w, const std::vector<uint8_t>& stream, const std::string& nextAnchorName, size_t nextHeaderSize)
	{
		const auto s = cur.Read<iw4_x86::MaterialVertexShader>();
		iw4_x64::MaterialVertexShader out{};
		out.name = static_cast<uint64_t>(WidenPtr(static_cast<int32_t>(s.name)));
		out.vs = static_cast<uint64_t>(WidenPtr(static_cast<int32_t>(s.vs)));
		out.program = static_cast<uint64_t>(WidenPtr(static_cast<int32_t>(s.program)));
		out.programSize = s.programSize;
		out.loadForRenderer = s.loadForRenderer;
		out._pad = 0;
		w.Write(out);

		w.WriteString(cur.ReadString());
		const auto nextAnchor = FindAnchor(stream, cur.pos, nextAnchorName, nextHeaderSize);
		CopyRawTo(cur, nextAnchor, w);
	}

	// --- VertexDecl (LOWEST confidence of the confirmed types -- struct
	// field composition is ZoneTool/OpenAssetTools-sourced, NOT
	// byte-verified field-by-field the way Font/GfxImage/Material were;
	// kVertDeclCount=17 in particular is unconfirmed). Converts the fixed
	// header (widening name + the routingDecl pointer array), then copies
	// everything up to the next asset's anchor raw -- this covers
	// whatever the trailing "ppcc0t0t0"-shaped blob actually is without
	// needing to understand it. ---------------------------------------
	inline void ConvertVertexDecl(Cursor& cur, Writer& w, const std::vector<uint8_t>& stream, const std::string& nextAnchorName, size_t nextHeaderSize)
	{
		const auto d = cur.Read<iw4_x86::MaterialVertexDeclaration>();
		iw4_x64::MaterialVertexDeclaration out{};
		out.name = static_cast<uint64_t>(WidenPtr(static_cast<int32_t>(d.name)));
		out.streamCount = d.streamCount;
		out.hasOptionalSource = d.hasOptionalSource;
		memcpy(out.routingData, d.routingData, sizeof(out.routingData));
		out._pad[0] = out._pad[1] = out._pad[2] = out._pad[3] = 0;
		for (int i = 0; i < iw4_x86::kVertDeclCount; ++i)
		{
			out.routingDecl[i] = static_cast<uint64_t>(WidenPtr(static_cast<int32_t>(d.routingDecl[i])));
		}
		w.Write(out);

		const auto nextAnchor = FindAnchor(stream, cur.pos, nextAnchorName, nextHeaderSize);
		CopyRawTo(cur, nextAnchor, w);
	}

	// --- LocalizeEntry (empirically confirmed this session: NOT the
	// plain {value ptr, name ptr} ZoneTool/OpenAssetTools declare -- the
	// real on-disk shape is {value=-1, name=-1} (8 bytes) + a 2-byte
	// field that turned out to be a scriptString table index (values seen
	// non-sequentially: 1,2,3,4,5,6,14,15,16,17,19,18,20,21,22,23 for this
	// file's 16 entries -- clearly a GLOBAL index space, not a local
	// counter) + ONE name string (not two -- value and name apparently
	// resolve to the same interned string at load time). Widened to
	// {value=-1(8B), name=-1(8B)} + the SAME 2-byte index (not
	// pointer-shaped, no widening needed) + the one string. -------------
	inline void ConvertLocalizeEntry(Cursor& cur, Writer& w)
	{
		const auto value = cur.Read<int32_t>();
		const auto name = cur.Read<int32_t>();
		const auto scriptStringIndex = cur.Read<uint16_t>();

		iw4_x64::LocalizeEntry out{};
		out.value = static_cast<uint64_t>(WidenPtr(value));
		out.name = static_cast<uint64_t>(WidenPtr(name));
		w.Write(out);
		w.Write(scriptStringIndex);

		w.WriteString(cur.ReadString());
	}

	// --- RawFile (fully confirmed this session, byte-exact: struct's own
	// compressedLen field gives the exact trailing blob size, no boundary
	// detection needed) -----------------------------------------------
	inline void ConvertRawFile(Cursor& cur, Writer& w)
	{
		const auto r = cur.Read<iw4_x86::RawFile>();
		iw4_x64::RawFile out{};
		out.name = static_cast<uint64_t>(WidenPtr(static_cast<int32_t>(r.name)));
		out.compressedLen = r.compressedLen;
		out.len = r.len;
		out.data = static_cast<uint64_t>(WidenPtr(static_cast<int32_t>(r.data)));
		w.Write(out);

		w.WriteString(cur.ReadString());

		// compressedLen bytes follow (zlib-compressed payload, opaque
		// bytes either way -- confirmed via the real sample: e.g.
		// "gamepad_default.cfg"'s data starts with 78 DA, a zlib header).
		CopyRawTo(cur, cur.pos + static_cast<size_t>(r.compressedLen), w);
	}
}
