#pragma once

#include <windows.h>

namespace proxy
{
    // The original discord_partner_sdk.dll, relative to the game's exe directory.
    inline constexpr wchar_t real_dll_path[] = L"redux\\tools\\discord_partner_sdk.dll";

    bool load();
    HMODULE real_module();
    void shutdown();
}
