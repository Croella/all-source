#pragma once

// BINARY resource IDs for the embedded controller HUD .iwi textures (see
// iw4mp.rc and serenity/assets/*) -- ported from
// simasce_carrera-iw4_controller's Resources.h/IW4_Controller.rc.
// runtime_materials.cpp reads these directly via ResourceReader to build
// D3D9 textures at runtime. 101 (the serenity_controller_common.ff zone)
// is deliberately unused/removed -- loading that zone through the real
// engine hit an unrecoverable "Disc read error." on this x64 build (root-
// caused this session, see runtime_materials.cpp's top-of-file comment);
// this mod no longer loads any zone for these assets.
#define IDR_GAMEFONTS_GAMEPAD_360_IWI      102
#define IDR_GAMEFONTS_GAMEPAD_PS3_IWI      103
#define IDR_HUD_DPAD_PS3_IWI               104
#define IDR_GAMEFONTS_GAMEPAD_XB1_IWI      105
#define IDR_GAMEFONTS_GAMEPAD_PS5_IWI      106
#define IDR_HUD_DPAD_PS5_IWI               107
