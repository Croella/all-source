#pragma once

// Builds the controller-icon Font_s/Glyph[]/Material/GfxImage data directly
// in C++ at runtime, with no .ff zone involved at all -- this replaces an
// earlier approach (embedding the reference mod's own x86-built
// serenity_controller_common.ff and hooking file I/O to serve it) that hit
// an unrecoverable "Disc read error." deep in this x64 build's own
// zone-parsing internals. An independent, more mature x64 controller-icon
// mod (source reviewed this session, not part of this repo) hit the exact
// same wall loading the same kind of x86-built FastFile and reached the
// same conclusion in its own code comment: "The current x64 engine rejects
// its normal disk-zone request before the embedded bridge can satisfy it,
// producing an immediate disk error." Its proven, working alternative --
// hand-construct a Material/GfxImage from an existing, already-loaded stock
// material plus a manually created D3D9 texture, and a Font_s/Glyph[]
// pointing at recovered glyph UV data -- is what this file ports.
namespace runtime_materials
{
	// Idempotent -- the real construction work happens once, on whichever
	// call first provides a valid device (matching this project's own
	// imguiInitialized one-time-init-on-first-frame pattern in
	// renderer.cpp's EndSceneHook, which is where this should be called
	// from: the engine's own D3D9 device doesn't exist yet at
	// post_startup()/DllMain time, and creating/locking a texture needs a
	// real, live device). Builds all 4 button-icon styles (Xbox 360, PS3,
	// Xbox One, PS5) up front so switching in the settings menu (see
	// Gamepad::gpad_style) takes effect immediately with no rebuild.
	void EnsureBuilt(IDirect3DDevice9* device);

	// The runtime-constructed icon Material* for whichever style
	// Gamepad::gpad_style currently selects (re-read every call, so a
	// settings-menu change takes effect on the very next glyph draw), or
	// nullptr if that style's build failed (e.g. the stock template
	// material wasn't found, or texture creation failed -- see the debug
	// log) or gpad_style is out of range.
	void* IconMaterial();

	// Glyph/UV data is identical across all 4 styles -- only the material
	// (texture) differs per style, matching the reference mod's own design
	// (its Current_FontMaterial swap only ever changes which texture a
	// glyph quad samples, never the glyph/UV data) -- so this needs no
	// style parameter.
	Font_s* IconFont();
}
