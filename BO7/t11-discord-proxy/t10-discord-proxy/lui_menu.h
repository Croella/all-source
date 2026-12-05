#pragma once

// BO3's script LUI menus (OpenLUIMenu / SetLuiMenuData / CloseLUIMenu) on BO7, which has none of them:
//
//   id = self openluimenu(type [, id])       a new element: "HudElementText" (or anything with "text" in it) or
//                                            "HudElementImage"; returns its id, or uses the id given (above 0;
//                                            replaces an element already open with it)
//   self setluimenudata(id, key, value)      text, x, y, width, height, alignment (0 left, 1 center, 2 right),
//                                            alpha, red, green, blue (0-1), color (a vector), material, font
//                                            ("bold"); coordinates are BO3's 1280x720
//   self closeluimenu(id)                    removes it
//
// The proxy keeps every element and publishes them all in the string dvars redux_lui_menu(_1..31), which the redux LUI
// (redux\lui\ui\LUIFPSCounter.lua) reads each frame and draws on its root. Offline the host's UI is the only one, so
// only elements opened on entity 0 are shown. A new match starts with none.
namespace lui_menu
{
    void add_builtins();
    // Registers redux_lui_menu. Call after lua_log::start (which waits for the game's string memory).
    void start();
    // Drops every element (a new match's scripts start over with their ids).
    void reset();
}
