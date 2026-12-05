#pragma once

// Persistent key/value stores for scripts (cengine store.cpp): the nengine_store_* builtins.
namespace store
{
    // Stores are saved as <root>\<store>\<name>.json, relative to the game's exe directory.
    inline constexpr char root[] = "redux";

    void add_builtins();
}
