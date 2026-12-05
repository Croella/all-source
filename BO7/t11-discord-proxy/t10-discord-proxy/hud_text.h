#pragma once

// nengine_text(text): lets settext show plain script text through spare localized net string slots.
namespace hud_text
{
    // Hooks the net string lookups. Call once the game's code is unpacked.
    void install();
    void add_builtins();
    // A new match load may have different localized net strings; the slots are recounted on next use.
    void reset();
}
