#include <pch.h>
#include "gamepad.h"

// aaGlobArray is now a real engine address (common/game/symbols.h) -- see
// the long provenance comment above AimAssistGlobals in structs.h for the
// full derivation. Short version: retail's CL_MouseMove already calls a
// reduced-but-real AimAssist_UpdateGamePadInput every frame for
// keyboard+mouse play, which keeps aaGlobArray's ps/initialized/
// prevButtons/adsLerp fields genuinely live with no help from this mod.
//
// This used to also read a per-profile response-curve graph (aaInputGraph)
// through a GraphFloat_GetValue stub, but the engine function that would
// have evaluated that curve was optimized out of retail along with the
// rest of the axis-driven aim-assist math (same provenance comment), so
// the stub always returned a neutral 1.0 -- i.e. it never actually curved
// anything, just added indirection around a no-op. Removed entirely:
// AimAssist_CalcAdjustedAxis now uses the deadzone-normalized stick
// magnitude directly (see NormalizeStick below), so look speed is a
// straight-line function of how far the stick is pulled past the deadzone
// threshold toward full deflection, with no hidden easing curve.
ButtonToCodeMap_t Gamepad::buttonList[]
{
	{GPAD_X, K_BUTTON_X},
	{GPAD_A, K_BUTTON_A},
	{GPAD_B, K_BUTTON_B},
	{GPAD_Y, K_BUTTON_Y},
	{GPAD_L_TRIG, K_BUTTON_LTRIG},
	{GPAD_R_TRIG, K_BUTTON_RTRIG},
	{GPAD_L_SHLDR, K_BUTTON_LSHLDR},
	{GPAD_R_SHLDR, K_BUTTON_RSHLDR},
	{GPAD_START, K_BUTTON_START},
	{GPAD_BACK, K_BUTTON_BACK},
	{GPAD_L3, K_BUTTON_LSTICK},
	{GPAD_R3, K_BUTTON_RSTICK},
	{GPAD_UP, K_DPAD_UP},
	{GPAD_DOWN, K_DPAD_DOWN},
	{GPAD_LEFT, K_DPAD_LEFT},
	{GPAD_RIGHT, K_DPAD_RIGHT},
};

StickToCodeMap_t Gamepad::analogStickList[4]
{
	{GPAD_LX, K_APAD_RIGHT, K_APAD_LEFT},
	{GPAD_LY, K_APAD_UP, K_APAD_DOWN},
	{GPAD_RX, K_APAD_RIGHT, K_APAD_LEFT},
	{GPAD_RY, K_APAD_UP, K_APAD_DOWN},
};

GamePadStick Gamepad::stickForAxis[GPAD_PHYSAXIS_COUNT]
{
	GPAD_RX,
	GPAD_RY,
	GPAD_LX,
	GPAD_LY,
	GPAD_INVALID,
	GPAD_INVALID
};

GamepadPhysicalAxis Gamepad::axisSameStick[GPAD_PHYSAXIS_COUNT]
{
	GPAD_PHYSAXIS_RSTICK_Y,
	GPAD_PHYSAXIS_RSTICK_X,
	GPAD_PHYSAXIS_LSTICK_Y,
	GPAD_PHYSAXIS_LSTICK_X,
	GPAD_PHYSAXIS_NONE,
	GPAD_PHYSAXIS_NONE
};

const char* Gamepad::physicalAxisNames[GPAD_PHYSAXIS_COUNT]
{
	"A_RSTICK_X",
	"A_RSTICK_Y",
	"A_LSTICK_X",
	"A_LSTICK_Y",
	"A_RTRIGGER",
	"A_LTRIGGER"
};

const char* Gamepad::virtualAxisNames[GPAD_VIRTAXIS_COUNT]
{
	"VA_SIDE",
	"VA_FORWARD",
	"VA_UP",
	"VA_YAW",
	"VA_PITCH",
	"VA_ATTACK"
};

Gamepad::GamePadGlobals Gamepad::gamePadGlobals[MAX_GPAD_COUNT]{ {} };

const char* Gamepad::gamePadMappingTypeNames[GPAD_MAP_COUNT]
{
	"MAP_LINEAR",
	"MAP_SQUARED"
};

Dvar::Var Gamepad::gpad_enabled;
Dvar::Var Gamepad::gpad_present;
Dvar::Var Gamepad::gpad_in_use;
Dvar::Var Gamepad::gpad_style;
Dvar::Var Gamepad::gpad_sticksConfig;
Dvar::Var Gamepad::gpad_buttonConfig;
Dvar::Var Gamepad::gpad_menu_scroll_delay_first;
Dvar::Var Gamepad::gpad_menu_scroll_delay_rest;
Dvar::Var Gamepad::gpad_rumble;
Dvar::Var Gamepad::gpad_rumble_strength;
Dvar::Var Gamepad::gpad_stick_deadzone_min;
Dvar::Var Gamepad::gpad_stick_deadzone_max;
Dvar::Var Gamepad::gpad_button_deadzone;
Dvar::Var Gamepad::gpad_digitalMove;
Dvar::Var Gamepad::gpad_digitalMoveDeadzone;
Dvar::Var Gamepad::gpad_use_hold_time;
Dvar::Var Gamepad::gpad_lockon_enabled;
Dvar::Var Gamepad::gpad_slowdown_enabled;
Dvar::Var Gamepad::input_viewSensitivity;
Dvar::Var Gamepad::input_invertPitch;
Dvar::Var Gamepad::sv_allowAimAssist;
Dvar::Var Gamepad::aim_turnrate_pitch;
Dvar::Var Gamepad::aim_turnrate_pitch_ads;
Dvar::Var Gamepad::aim_turnrate_yaw;
Dvar::Var Gamepad::aim_turnrate_yaw_ads;
Dvar::Var Gamepad::aim_sniperScopeAdsScale_pitch;
Dvar::Var Gamepad::aim_sniperScopeAdsScale_yaw;
Dvar::Var Gamepad::aim_accel_turnrate_enabled;
Dvar::Var Gamepad::aim_accel_turnrate_lerp;
Dvar::Var Gamepad::aim_scale_view_axis;
Dvar::Var Gamepad::cl_bypassMouseInput;
Dvar::Var Gamepad::cg_mapLocationSelectionCursorSpeed;
Dvar::Var Gamepad::aim_slowdown_debug;
Dvar::Var Gamepad::aim_lockon_deflection;
Dvar::Var Gamepad::gpad_locSelSensitivity;
Dvar::Var Gamepad::gpad_usePredictedReload;

Gamepad::GamePadGlobals::GamePadGlobals()
	: axes{},
	nextScrollTime(0),
	smoothedPitchAxis(0.0f),
	smoothedYawAxis(0.0f),
	smoothedForwardAxis(0.0f),
	smoothedSideAxis(0.0f)
{
	for (auto& virtualAxis : axes.virtualAxes)
	{
		virtualAxis.physicalAxis = GPAD_PHYSAXIS_NONE;
		virtualAxis.mapType = GPAD_MAP_NONE;
	}
}

void Gamepad::InitDvars()
{
	gpad_enabled = Dvar::Register<bool>("gpad_enabled", true, DVAR_ARCHIVE, "Game pad enabled");
	gpad_present = Dvar::Register<bool>("gpad_present", false, DVAR_ROM, "Game pad present");
	gpad_in_use = Dvar::Register<bool>("gpad_in_use", false, DVAR_ROM, "A game pad is in use");
	gpad_style = Dvar::Register<int>("gpad_style", 0, 0, 3, DVAR_ARCHIVE, "Controller button-icon style (0=Xbox 360, 1=PS3, 2=Xbox One, 3=PS5)");
	gpad_usePredictedReload = Dvar::Register<bool>("gpad_usePredictedReload", false, DVAR_ARCHIVE, "Use predicted reload for gamepad");
	gpad_sticksConfig = Dvar::Register<const char*>("gpad_sticksConfig", "", DVAR_ARCHIVE, "Game pad stick configuration");
	gpad_buttonConfig = Dvar::Register<const char*>("gpad_buttonConfig", "", DVAR_ARCHIVE, "Game pad button configuration");
	gpad_menu_scroll_delay_first = Dvar::Register<int>("gpad_menu_scroll_delay_first", 420, 0, 1000, DVAR_ARCHIVE, "Menu scroll key-repeat delay, for the first repeat, in milliseconds");
	gpad_menu_scroll_delay_rest = Dvar::Register<int>("gpad_menu_scroll_delay_rest", 210, 0, 1000, DVAR_ARCHIVE,
		"Menu scroll key-repeat delay, for repeats after the first, in milliseconds");
	gpad_rumble = Dvar::Register<bool>("gpad_rumble", true, DVAR_ARCHIVE, "Enable game pad rumble");
	gpad_rumble_strength = Dvar::Register<float>("gpad_rumble_strength", 1.0f, 0.0f, 1.0f, DVAR_ARCHIVE, "Game pad rumble strength scale");

	// Radial stick deadzone / trigger deadzone. Values and formula cross-checked
	// against a separate, independently-written IW4 controller-support mod
	// (simasce_carrera-iw4_controller, XInputManager::ConvertStickToFloat /
	// DvarManager::Init) rather than this binary -- like the aim_turnrate_*
	// dvars below, none of these are native retail dvars, so there's no
	// "confirmed native default" to match, only a second independent
	// implementation's tuned values. That mod applies the stick deadzone
	// radially (from the combined X/Y magnitude of each stick, scaled between
	// gpad_stick_deadzone_min and 1-gpad_stick_deadzone_max) rather than
	// thresholding each axis independently the way UpdateAxesFromXInput did
	// before -- see the reworked normalization below.
	// 0.24 matches Microsoft's own documented XInput constant
	// (XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE = 7849, 7849/32768 ~= 0.24) --
	// used here instead of the previous 0.2f after live testing showed a
	// slight, unintentional stick tilt registering as real movement.
	gpad_stick_deadzone_min = Dvar::Register<float>("gpad_stick_deadzone_min", 0.2f, 0.0f, 1.0f, DVAR_ARCHIVE, "Minimum gamepad stick deflection before movement/look begins");
	gpad_stick_deadzone_max = Dvar::Register<float>("gpad_stick_deadzone_max", 0.01f, 0.0f, 1.0f, DVAR_ARCHIVE, "Gamepad stick deflection headroom reserved at full deflection");
	gpad_button_deadzone = Dvar::Register<float>("gpad_button_deadzone", 0.13f, 0.0f, 1.0f, DVAR_ARCHIVE, "Gamepad trigger deadzone");

	// See the provenance comment on the digital-snap block in CL_GamepadMove
	// for why this defaults on. Matches simasce_carrera-iw4_controller's own
	// default behavior for the common case, not just its dvar default:
	// that mod's snap path runs whenever `gpad_forceEmulation ||
	// !Globals::Gamepad_Emulation`, and Globals::Gamepad_Emulation
	// (Globals.cpp) itself defaults false, only ever flipping true if the
	// server's config string carries a "sv_gamepad" = "1" key
	// (CG_Respawn_Hook) -- an opt-in flag a server has to specifically
	// implement. So for any server that doesn't (the common case,
	// gpad_forceEmulation's own false default notwithstanding), that
	// reference mod runs this exact snap-to-digital path too, at this same
	// deadzone. This port has no equivalent handshake to gate on, so
	// defaulting on unconditionally matches the reference's real-world
	// common-case behavior, not a deviation from it.
	gpad_digitalMove = Dvar::Register<bool>("gpad_digitalMove", true, DVAR_ARCHIVE, "Snap gamepad movement to full digital (keyboard-equivalent) forward/right values instead of sending true analog magnitude");

	// 15.0 matches gpad_wasd_deadzone's own unchanged default (DvarManager.cpp)
	// -- but that number was never actually tuned for feel in the reference
	// either: its own UI (MenuManager.cpp) labels this whole mode "WASD
	// Emulation (Analog Move Not Supported By Server)" in red, i.e. the
	// reference treats it purely as a degraded compatibility fallback, not
	// a mode worth polishing. Raised well above that inherited value after
	// live testing found the inherited 15.0 (out of a ~127-179 raw range,
	// depending on stick angle -- see moveScale below) let well under half a
	// stick's throw snap straight to full speed in any direction, worst on
	// the diagonal where the full-speed resultant vector is fastest --
	// "too sensitive," not a server-compatibility concern, so there's no
	// reference value to stay faithful to here, just a bad inherited
	// default to fix.
	gpad_digitalMoveDeadzone = Dvar::Register<float>("gpad_digitalMoveDeadzone", 37.0f, 1.0f, 75.0f, DVAR_ARCHIVE, "Post-scale movement magnitude (out of ~179, the diagonal-boosted max) before gpad_digitalMove snaps to full deflection");

	// TODO: GamepadControls::Controller::InitializeDvars() -- DualSenseWindows/XInput
	// controller submodule not ported yet.

	gpad_use_hold_time = Dvar::Register<int>("gpad_use_hold_time", 250, 0, std::numeric_limits<int>::max(), DVAR_ARCHIVE, "Time to hold the 'use' button on gamepads to activate use");
	gpad_lockon_enabled = Dvar::Register<bool>("gpad_lockon_enabled", true, DVAR_ARCHIVE, "Game pad lockon aim assist enabled");
	gpad_slowdown_enabled = Dvar::Register<bool>("gpad_slowdown_enabled", true, DVAR_ARCHIVE, "Game pad slowdown aim assist enabled");

	// 4.035 matches simasce_carrera-iw4_controller's own MenuManager.cpp
	// "Sensitivity" slider, confirmed bound to input_viewSensitivity there
	// (not just label-guessed) and within our own 0.0001-5.0 registered
	// range unchanged, so it carries over directly.
	input_viewSensitivity = Dvar::Register<float>("input_viewSensitivity", 3.989f, 0.0001f, 5.0f, DVAR_ARCHIVE, "View Sensitivity");
	input_invertPitch = Dvar::Register<bool>("input_invertPitch", false, DVAR_ARCHIVE, "Invert gamepad pitch");
	sv_allowAimAssist = Dvar::Register<bool>("sv_allowAimAssist", true, DVAR_NONE, "Controls whether aim assist features on clients are enabled");

	// NOTE on the split below: `Dvar::Var(name)`'s fallback (see dvar.cpp) is
	// to create the dvar as an empty DVAR_TYPE_STRING if Dvar_FindVar can't
	// find it -- and `.get<float>()`/`.get<bool>()` silently return 0/false
	// for a dvar of the wrong type. So a lookup-only Var for a dvar that
	// isn't actually present natively doesn't fail loudly, it just always
	// reads as zero. Checked against the `iw4mp` MCP server (iw4mp_dump.exe):
	// none of these aim_/cl_/cg_ names showed up as their own string literal
	// anywhere in the binary except within an unrelated large data blob
	// (~0x6569xxx, a per-profile/gametype dvar-override list, never
	// referenced by a code pointer) and one per-gametype config table entry
	// (~0x1e3c9c4) -- neither proves a real Dvar_RegisterFloat/Bool call
	// exists for them. Two exceptions genuinely do exist as their own
	// literal (cl_bypassMouseInput @0x378790, cg_mapLocationSelectionCursorSpeed
	// @0x371840) and are kept as plain lookups below.
	//
	// The turn-rate/accel/graph/scale dvars have no confirmed native default
	// anywhere in this binary (same absence-check as above), so rather than
	// fabricate gameplay tuning numbers or leave them at the always-zero
	// bare-lookup default, these are now registered with the default values
	// from simasce_carrera-iw4_controller's DvarManager::Init -- a separate,
	// independently-written IW4 controller-support mod, not this binary, so
	// these are "a second implementation's tuned values", not "confirmed
	// retail defaults". Still strictly better than reading as zero. Flagging
	// this here for whoever wires up AimAssist_UpdateGamePadInput next.
	aim_turnrate_pitch = Dvar::Register<float>("aim_turnrate_pitch", 65.f, 0.0f, 1080.0f, DVAR_ARCHIVE, "Gamepad pitch turn rate, degrees/sec, hip fire");
	aim_turnrate_pitch_ads = Dvar::Register<float>("aim_turnrate_pitch_ads", 70.f, 0.0f, 1080.0f, DVAR_ARCHIVE, "Gamepad pitch turn rate, degrees/sec, aim down sight");
	aim_turnrate_yaw = Dvar::Register<float>("aim_turnrate_yaw", 240.0f, 0.0f, 1080.0f, DVAR_ARCHIVE, "Gamepad yaw turn rate, degrees/sec, hip fire");
	aim_turnrate_yaw_ads = Dvar::Register<float>("aim_turnrate_yaw_ads", 70.0f, 0.0f, 1080.0f, DVAR_ARCHIVE, "Gamepad yaw turn rate, degrees/sec, aim down sight");

	// Multipliers, not divisors -- a divisor hitting 0 would produce
	// infinite turn rate, so these scale the pitch/yaw ADS turn rate
	// directly instead (matching every other *_scale dvar in this file,
	// e.g. kSlowdownPitchScale/kLockonYawStrength). 0 freezes ADS
	// turn rate entirely, 1 leaves it unchanged, up to 3x faster. Split
	// into separate pitch/yaw dvars (rather than one shared scale) because
	// pitch still read as faster than yaw even once both used the same
	// scale against equal aim_turnrate_pitch_ads/aim_turnrate_yaw_ads base
	// rates (both 70 deg/sec) -- consistent with the standard
	// widescreen-FOV effect where a narrower vertical FOV than horizontal
	// makes identical degrees/sec read as faster vertically. Pitch's own
	// default is tuned lower than yaw's to compensate; both are
	// independently tunable from here.
	aim_sniperScopeAdsScale_pitch = Dvar::Register<float>("aim_sniperScopeAdsScale_pitch", 0.35f, 0.0f, 3.0f, DVAR_ARCHIVE, "Pitch ADS turn rate scale while aiming a sniper-scoped weapon (1 = unchanged)");
	aim_sniperScopeAdsScale_yaw = Dvar::Register<float>("aim_sniperScopeAdsScale_yaw", 0.5f, 0.0f, 3.0f, DVAR_ARCHIVE, "Yaw ADS turn rate scale while aiming a sniper-scoped weapon (1 = unchanged)");

	aim_accel_turnrate_enabled = Dvar::Register<bool>("aim_accel_turnrate_enabled", true, DVAR_ARCHIVE, "Ramp gamepad turn rate up over time instead of applying it instantly");
	aim_accel_turnrate_lerp = Dvar::Register<float>("aim_accel_turnrate_lerp", 1200.0f, 0.0f, 4000.0f, DVAR_ARCHIVE, "Gamepad turn rate ramp-up speed, degrees/sec^2");
	aim_scale_view_axis = Dvar::Register<bool>("aim_scale_view_axis", true, DVAR_ARCHIVE, "Scale down the smaller of pitch/yaw look input toward the larger, for cleaner diagonal aim");
	cl_bypassMouseInput = Dvar::Var("cl_bypassMouseInput");
	cg_mapLocationSelectionCursorSpeed = Dvar::Var("cg_mapLocationSelectionCursorSpeed");
	// aim_slowdown_enabled/aim_lockon_enabled used to be bare-looked-up
	// here too, but a string search against the retail binary confirmed
	// neither exists as a real dvar at all (unlike cl_bypassMouseInput/
	// cg_mapLocationSelectionCursorSpeed just above, which genuinely do) --
	// removed entirely rather than kept as permanently-empty, always-false
	// dead lookups. AimAssist_IsLockonActive/IsSlowdownActive no longer
	// check them.

	// aim_aimAssistRangeScale/aim_slowdown_pitch_scale(_ads)/
	// aim_slowdown_yaw_scale(_ads)/aim_lockon_pitch_strength/aim_lockon_strength
	// used to be registered as tweakable dvars here. Deliberately turned into
	// fixed constexpr constants instead (see kAimAssistRangeScale etc. near
	// AimAssist_UpdateScreenTargets) for two reasons: (1) player-adjustable
	// aim-assist strength is an abuse vector on a public-facing mod, and
	// (2) this registration had its own latent bug -- aim_aimAssistRangeScale
	// was registered with a default of 2.511f despite this exact comment
	// block confirming (name AND value both read directly out of
	// iw4mp_dump.exe's per-profile/gametype default-override blob) the real
	// retail default is "aim_aimAssistRangeScale 1.0" -- i.e. aim assist was
	// scanning at 2.5x the intended range, a likely major contributor to
	// aim assist reading as "too extreme". The fixed constant uses the
	// confirmed-real 1.0. aim_slowdown_debug/aim_lockon_deflection remain
	// real, non-abusable (a threshold/a debug toggle) dvars below.
	aim_slowdown_debug = Dvar::Register<bool>("aim_slowdown_debug", false, DVAR_NONE, "Show debug info for aim slowdown");
	aim_lockon_deflection = Dvar::Register<float>("aim_lockon_deflection", 0.05f, 0.0f, 1.0f, DVAR_NONE, "Minimum stick deflection to activate the lock-on assist");

	// This port's own tuned guess, not extracted from anywhere -- there's no
	// "real" value to match since feeding the stick into retail's raw
	// mouseSelectDeltaX/Y accumulator (see symbols.h and
	// Gamepad::FeedLocationSelectionInput) as a synthetic per-frame delta is
	// this port's own approach, not something the original engine or
	// simasce_carrera-iw4_controller (which drove its own reimplemented
	// cursor math directly, not a real accumulator) ever did. Needs
	// playtesting to tune feel; if the compass cursor moves opposite to the
	// stick, the fix is a sign flip in FeedLocationSelectionInput, not this
	// dvar.
	gpad_locSelSensitivity = Dvar::Register<float>("gpad_locSelSensitivity", 6000.0f, 0.0f, 1000000.0f, DVAR_ARCHIVE, "Gamepad stick-to-cursor sensitivity for airstrike/killstreak location selection");
}

namespace
{
	// Radial deadzone over the stick's combined X/Y magnitude, matching the
	// original engine's own Gpad_UpdateSticks/ConvertStickToFloat (cross-checked
	// against simasce_carrera-iw4_controller's XInputManager::ConvertStickToFloat --
	// see the provenance note on gpad_stick_deadzone_min/max in InitDvars).
	// This replaces an earlier version of this function that thresholded each
	// axis independently against XInput's own documented deadzone constants,
	// which shaped the deadzone as a square around center instead of a circle
	// and let a stick held at, say, (0.3, 0.0) register differently than one
	// held at (0.21, 0.21) despite equal magnitude.
	void NormalizeStick(const SHORT rawX, const SHORT rawY, float* outX, float* outY)
	{
		const auto x = static_cast<float>(rawX) / 32768.0f;
		const auto y = static_cast<float>(rawY) / 32768.0f;

		const auto minDeadzone = Gamepad::gpad_stick_deadzone_min.get<float>();
		const auto maxDeadzone = Gamepad::gpad_stick_deadzone_max.get<float>();

		const auto length = std::sqrt(x * x + y * y);

		auto scale = 0.0f;
		if (length >= minDeadzone)
		{
			scale = 1.0f;
			if (length <= 1.0f - maxDeadzone)
			{
				scale = (length - minDeadzone) / (1.0f - minDeadzone - maxDeadzone);
			}
		}

		*outX = scale * x;
		*outY = scale * y;
	}

	// Symmetric, framerate-independent exponential smoothing for the look
	// axes specifically -- reported as visible jitter/stutter when moving
	// the stick slowly. Root cause: NormalizeStick's deadzone is a hard
	// threshold (scale snaps from 0 to a nonzero value the instant length
	// crosses gpad_stick_deadzone_min), and a stick held at a slow,
	// sustained deflection tends to sit right at/near that boundary, where
	// ordinary stick-hardware noise repeatedly crosses it and flickers the
	// output between 0 and a small value every frame. This is a different
	// problem from (and complements rather than replaces) the pitch/yaw
	// turn-rate acceleration ramp in AimAssist_ApplyTurnRates, which is
	// deliberately asymmetric (ramps up, snaps down instantly on release,
	// so releasing the stick still stops the view immediately) -- that ramp
	// alone can't fix boundary flicker since it only smooths increases.
	// This filter is symmetric on purpose, applied upstream of that ramp,
	// on the raw axis value itself, before either the aim-assist or
	// placeholder path in CL_GamepadMove consumes it.
	//
	// Exponential time-constant form (as opposed to a flat per-frame lerp
	// factor) is used so the smoothing amount stays consistent across
	// different frame rates: after kStickSmoothingTimeConstant seconds of
	// steady input, the smoothed value has closed ~63% of the gap to the
	// raw target, regardless of how many frames that took.
	constexpr float kStickSmoothingTimeConstant = 0.05f; // 50ms

	float SmoothAxis(float& smoothed, const float raw, const float deltaTime)
	{
		// raw == 0.0f is NormalizeStick's own exact sentinel for "inside the
		// deadzone" (scale defaults to 0.0f and is only ever set above the
		// threshold), i.e. the stick is centered/released. Snap the smoothed
		// value straight to 0 in that case instead of exponentially decaying
		// toward it -- otherwise letting go of the stick "coasts" to a stop
		// over kStickSmoothingTimeConstant instead of stopping the instant
		// the stick recenters, which reads as sluggish/unresponsive input
		// rather than the jitter-suppression this filter is actually for.
		// The exponential blend below is still exactly what's wanted for
		// every other transition (including a small deflection settling
		// back toward, but not all the way to, center).
		if (deltaTime <= 0.0f || raw == 0.0f)
		{
			smoothed = raw;
			return smoothed;
		}

		const auto alpha = 1.0f - std::exp(-deltaTime / kStickSmoothingTimeConstant);
		smoothed += (raw - smoothed) * alpha;
		return smoothed;
	}

	float NormalizeTriggerAxis(const BYTE raw, const float deadzone)
	{
		const auto value = static_cast<float>(raw) / 255.0f;
		if (value < deadzone)
		{
			return 0.0f;
		}

		return (value - deadzone) / (1.0f - deadzone);
	}
}

bool Gamepad::UpdateAxesFromXInput(const int localClientNum, const unsigned long xinputUserIndex)
{
	assert(localClientNum >= 0 && localClientNum < MAX_GPAD_COUNT);

	XINPUT_STATE state{};
	if (XInputGetState(xinputUserIndex, &state) != ERROR_SUCCESS)
	{
		return false;
	}

	auto& axesValues = gamePadGlobals[localClientNum].axes.axesValues;
	NormalizeStick(state.Gamepad.sThumbLX, state.Gamepad.sThumbLY, &axesValues[GPAD_PHYSAXIS_LSTICK_X], &axesValues[GPAD_PHYSAXIS_LSTICK_Y]);
	NormalizeStick(state.Gamepad.sThumbRX, state.Gamepad.sThumbRY, &axesValues[GPAD_PHYSAXIS_RSTICK_X], &axesValues[GPAD_PHYSAXIS_RSTICK_Y]);

	const auto triggerDeadzone = gpad_button_deadzone.get<float>();
	axesValues[GPAD_PHYSAXIS_RTRIGGER] = NormalizeTriggerAxis(state.Gamepad.bRightTrigger, triggerDeadzone);
	axesValues[GPAD_PHYSAXIS_LTRIGGER] = NormalizeTriggerAxis(state.Gamepad.bLeftTrigger, triggerDeadzone);

	return true;
}

void Gamepad::InitDefaultAxisBindings()
{
	for (auto& gamePadGlobal : gamePadGlobals)
	{
		// Movement axes are LINEAR, not SQUARED: CL_GamepadMove already does
		// its own radial-to-square scaling (confirmed bit-for-bit against
		// the real retail-equivalent, PDB 0x82215188) to give correct
		// full-speed diagonal movement, so squaring the raw axis on top of
		// that stacks a second, independent nonlinear transform. That
		// transform's sqrt(x^2+y^2)*x formula is most sensitive to small
		// stick noise exactly at the diagonal (both axes contribute
		// comparably to the shared magnitude term there), which is a
		// plausible source of the diagonal movement jitter this was
		// changed to fix. The real engine's actual default is config-file
		// driven (gpad_sticksConfig/Gamepad_BindAxis, loaded from a .cfg
		// asset neither binary embeds), so this isn't a confirmed retail
		// match -- it's a targeted fix for the reported jitter, matching
		// the common FPS convention of linear movement / curved look.
		gamePadGlobal.axes.virtualAxes[GPAD_VIRTAXIS_SIDE] = { GPAD_PHYSAXIS_LSTICK_X, GPAD_MAP_LINEAR };
		gamePadGlobal.axes.virtualAxes[GPAD_VIRTAXIS_FORWARD] = { GPAD_PHYSAXIS_LSTICK_Y, GPAD_MAP_LINEAR };
		gamePadGlobal.axes.virtualAxes[GPAD_VIRTAXIS_YAW] = { GPAD_PHYSAXIS_RSTICK_X, GPAD_MAP_SQUARED };
		gamePadGlobal.axes.virtualAxes[GPAD_VIRTAXIS_PITCH] = { GPAD_PHYSAXIS_RSTICK_Y, GPAD_MAP_SQUARED };
	}
}

namespace
{
	// Default command per gamepad button. Every command string is confirmed
	// real (a genuine Cmd_AddCommandInternal registration in the PDB build's
	// CL_InitInput, and confirmed present as a literal in retail too).
	// "togglecrouch"/"weapnext"/"toggleads" are one-shot tap commands (no
	// leading '+', so the engine doesn't derive a "-cmd" release action for
	// them); the rest are hold-style. D-pad, right stick click, Start, and
	// Back are intentionally left unbound (weapon-select/menu/scoreboard
	// territory, out of scope for this first pass).
	//
	// This stores the keyNum_t `code` directly (K_BUTTON_A etc.), NOT the
	// GamePadButton -- an earlier version stored padButton and derived the
	// numeric key to bind from `padButton & GPAD_VALUE_MASK`, which for a
	// digital button is the raw XInput bitmask value (e.g. GPAD_A's is
	// 0x1000 = 4096), not the small keyNum_t code UpdateButtonsFromXInput
	// actually fires CL_KeyEvent with via buttonList (K_BUTTON_A = 1). That
	// mismatch meant InitDefaultButtonBindings was binding command strings to
	// key numbers (0, 1, 64, 256, 512, 4096, 8192, 16384, 32768 -- all well
	// past K_LAST_KEY) that CL_KeyEvent's actual down/up calls never used,
	// so none of these buttons could ever have worked. Storing `code` here
	// and binding it directly keeps a single source of truth with
	// buttonList/UpdateButtonsFromXInput instead of two independently-wrong
	// derivations of the same number.
	struct GamepadDefaultCommand
	{
		int code; // keyNum_t
		const char* command;
	};

	constexpr GamepadDefaultCommand DEFAULT_COMMANDS[]
	{
		{ K_BUTTON_RTRIG,  "+attack" },			// fire
		{ K_BUTTON_LTRIG,  "+speed_throw" },    // aim down sights
		{ K_BUTTON_A,      "+gostand" },		// jump / mantle / stand
		{ K_BUTTON_B,      "+stance" },			// crouch / prone toggle
		{ K_BUTTON_X,      "+usereload" },		// use / reload
		{ K_BUTTON_Y,      "weapnext" },		// switch weapon
		{ K_BUTTON_LSHLDR, "+smoke" },			// tactical (LB)
		{ K_BUTTON_RSHLDR, "+frag" },			// lethal grenade (RB)
		{ K_BUTTON_LSTICK, "+breath_sprint" },	// sprint (L3)
		{ K_BUTTON_RSTICK, "+melee" },			// sprint (R3)
		{ K_DPAD_UP, "+actionslot 1" },			// nightvision (DPAD-UP)
		{ K_DPAD_DOWN, "+actionslot 2" },		// null (DPAD-DOWN)
		{ K_DPAD_LEFT, "+actionslot 3" },		// underbarrel (DPAD-LEFT)
		{ K_DPAD_RIGHT, "+actionslot 4" },		// killstreak (DPAD-RIGHT)
		{ K_BUTTON_START, "togglemenu" },		// pause menu (START)
		{ K_BUTTON_BACK, "+scores" },			// scoreboard (BACK)
	};
}

// Binds each DEFAULT_COMMANDS entry via the real "bind" console command,
// using the button's raw numeric keyNum_t code as a "0xNN" hex literal (e.g.
// "bind 0x01 ...") instead of a name string. This replaces two earlier, more
// fragile attempts: binding by name ("bind BUTTON_A ...") fails outright
// since none of the gamepad keyname strings exist anywhere in retail (that
// name-parser table was stripped along with the rest of gamepad support);
// and writing the binding-index table directly by hand (reverse-engineered
// by matching address offsets against the PDB Xbox debug build's kbutton_t
// layout) turned out unreliable -- several indices that looked correct on
// paper triggered the wrong action once actually tested (retail's kbutton
// layout for those slots genuinely differs from the Xbox build's).
//
// The numeric key MUST be formatted as exactly "0x" + two lowercase hex
// digits, not a decimal string -- confirmed by decompiling Key_Bind_f/
// Key_StringToKeynum in the PDB build (0x822194d8/0x82218dc0): the bind
// command's argument parser has exactly three cases -- a single-character
// string returns that character's raw byte value (not the integer it looks
// like, so a decimal "1" bound ASCII '1' == 0x31, not keynum 1); a string
// matching the exact 4-byte pattern "0x" + isdigit-or-lowercase-a-through-f
// twice is parsed as a hex byte; anything else is looked up by name against
// the (empty, in retail) keynames table and returns -1 ("isn't a valid
// key") on no match, which is what a decimal multi-digit string like "19"
// or "4096" fell into. An earlier version of this function used "%u"
// (decimal) for both binds below, which is why every default binding was
// either silently wrong (single-digit keynums) or silently rejected
// (multi-digit ones) -- CL_KeyEvent's calls with the real keynum were firing
// against bindings that were never actually set.
void Gamepad::InitDefaultButtonBindings()
{
	for (const auto& binding : DEFAULT_COMMANDS)
	{
		// Routed through GetGamePadCommand so gpad_usePredictedReload (and
		// the +melee_breath->+holdbreath remap alongside it) actually takes
		// effect -- previously this bound binding.command verbatim, so the
		// dvar was registered and readable but nothing ever called the
		// function that reads it.
		const auto* const command = GetGamePadCommand(binding.command);

		char cmd[128];
		std::snprintf(cmd, sizeof(cmd), "bind 0x%02x \"%s\"\n", binding.code, command);
		Cbuf_AddText(0, cmd);
	}
}

void Gamepad::RestoreButtonBindings()
{
	for (const auto& binding : DEFAULT_COMMANDS)
	{
		char cmd[32];
		std::snprintf(cmd, sizeof(cmd), "unbind 0x%02x\n", binding.code);
		Cbuf_AddText(0, cmd);
	}
}

// Akimbo/dual-wield trigger swap, ported directly from
// simasce_carrera-iw4_controller's XInputManager::GPad_AnalogMove (its
// PPS_WeapCommon_LastWeaponHand-gated IN_ATTACK/IN_ATTACK2 block) rather
// than this port's own earlier guesses at the same problem, after three
// increasingly-informed but still-wrong attempts (a cl_snap_ps weapFlags
// read -- inert, the network snapshot never carries it; a WeaponDef-name
// heuristic -- dual-wielding isn't weapon-table data; then two different
// unconditional-ATTACK/ADS-bit-swap versions gated on offHandIndex/
// lastWeaponHand truthiness alone -- each "fixed" one symptom and broke
// another because neither is what the reference implementation actually
// does). The reference's IN_ATTACK2 is NOT plain CMD_BUTTON_ADS (0x800) --
// it's `2048 | 524288` in its own source, i.e. CMD_BUTTON_ADS |
// CMD_BUTTON_THROW (0x800 | 0x80000) together. That combined mask is the
// missing piece this port's earlier attempts didn't have: CMD_BUTTON_THROW
// is exactly the bit retail's own IN_Speed_Throw_Down sets in cmd->buttons
// (confirmed by decompiling it and CL_CmdButtons, PDB 0x82214540/
// 0x82215a00 -- kbutton index 29 maps to bit 0x80000), which is why
// DEFAULT_COMMANDS binds L_TRIG to "+speed_throw" and NOT "toggleads" --
// toggleads (PDB 0x82214320) only flips clientActive_t::usingAds, a
// client-side rendering flag CL_CmdButtons never reads, so it can never
// satisfy `cmd->buttons & IN_ATTACK2` at all. The swap below fires only
// when the *other* half of IN_ATTACK2 (CMD_BUTTON_THROW, from
// "+speed_throw") is present without CMD_BUTTON_ATTACK, gated on which
// physical trigger is actually held (not on which console command happens
// to be bound) via a direct per-frame XInput trigger poll, exactly
// mirroring the reference's LTrigPressed/RTrigPressed (its own
// key-event-tracked equivalent of the same raw trigger state).
//
// Gated on weapCommon.lastWeaponHand (truthy whenever the equipped weapon
// is akimbo, confirmed live -- not literally "which hand fired last"
// despite the field's name) rather than offHandIndex, matching the
// reference's own PPS_WeapCommon_LastWeaponHand gate and this port's own
// live-tested confirmation that offHandIndex live-tested wrong here.
void Gamepad::ApplyWeaponHandButtonSwap(const int localClientNum, usercmd_s* cmd, const unsigned long xinputUserIndex)
{
	assert(localClientNum >= 0 && localClientNum < MAX_GPAD_COUNT);

	if (!cg_predictedPlayerState.get()->weapCommon.lastWeaponHand)
		return;

	XINPUT_STATE state{};
	if (XInputGetState(xinputUserIndex, &state) != ERROR_SUCCESS)
		return;

	const auto lTrigPressed = state.Gamepad.bLeftTrigger > XINPUT_GAMEPAD_TRIGGER_THRESHOLD;
	const auto rTrigPressed = state.Gamepad.bRightTrigger > XINPUT_GAMEPAD_TRIGGER_THRESHOLD;

	constexpr auto IN_ATTACK2 = CMD_BUTTON_ADS | CMD_BUTTON_THROW;

	if ((cmd->buttons & IN_ATTACK2) && !(cmd->buttons & CMD_BUTTON_ATTACK) && lTrigPressed)
	{
		cmd->buttons &= ~IN_ATTACK2;
		cmd->buttons |= CMD_BUTTON_ATTACK;
	}

	if ((cmd->buttons & CMD_BUTTON_ATTACK) && !(cmd->buttons & IN_ATTACK2) && rTrigPressed)
	{
		cmd->buttons &= ~CMD_BUTTON_ATTACK;
		cmd->buttons |= IN_ATTACK2;
	}
}

void Gamepad::ApplyPredictedReload(const int localClientNum, usercmd_s* cmd)
{
	assert(localClientNum >= 0 && localClientNum < MAX_GPAD_COUNT);

	if (!gpad_usePredictedReload.get<bool>())
		return;

	if (cmd->buttons & CMD_BUTTON_USE_RELOAD)
	{
		cmd->buttons &= ~CMD_BUTTON_USE_RELOAD;
		cmd->buttons |= (CMD_BUTTON_ACTIVATE | CMD_BUTTON_RELOAD);
	}
}

void Gamepad::UpdateButtonsFromXInput(const int localClientNum, const unsigned long xinputUserIndex)
{
	assert(localClientNum >= 0 && localClientNum < MAX_GPAD_COUNT);

	XINPUT_STATE state{};
	if (XInputGetState(xinputUserIndex, &state) != ERROR_SUCCESS)
	{
		return;
	}

	static bool prevDown[MAX_GPAD_COUNT][std::extent_v<decltype(buttonList)>]{};

	// BACK/scoreboard toggle state -- see the special-case below.
	static bool scoresShowing[MAX_GPAD_COUNT]{};

	const auto time = static_cast<unsigned int>(GetTickCount());

	// While a location-selection marker (airstrike/killstreak compass
	// cursor) is up, B and Back cancel it instead of firing their normal
	// bindings ("+stance"/nothing) -- CL_KeyEvent's own keyCatchers&8 branch
	// (see its provenance comment in symbols.h) handles raw K_ESCAPE as
	// "cancel" and returns before reaching normal binding dispatch, so
	// substituting the raw key below fully replaces (never doubles up with)
	// B's normal action rather than firing both. Matches
	// simasce_carrera-iw4_controller's own ButtonRemapMap, which maps
	// B/Back/Start to K_ESCAPE for the same reason. cg_predictedPlayerState
	// is already resolved (symbols.h) and its predictedPlayerState member is
	// cg_s's own first field, so this reaches locationSelectionInfo with no
	// new symbol needed -- see the cross-check comment on it in symbols.h.
	const auto isSelectingLocation = cg_predictedPlayerState.get()->locationSelectionInfo != 0;

	for (std::size_t i = 0; i < std::extent_v<decltype(buttonList)>; ++i)
	{
		const auto& mapping = buttonList[i];

		bool down;
		if (mapping.padButton & GPAD_DIGITAL_MASK)
		{
			down = (state.Gamepad.wButtons & (mapping.padButton & GPAD_VALUE_MASK)) != 0;
		}
		else if (mapping.padButton & GPAD_ANALOG_MASK)
		{
			const auto isRightTrigger = (mapping.padButton & GPAD_VALUE_MASK) != 0;
			const auto raw = isRightTrigger ? state.Gamepad.bRightTrigger : state.Gamepad.bLeftTrigger;
			down = raw > XINPUT_GAMEPAD_TRIGGER_THRESHOLD;
		}
		else
		{
			continue;
		}

		auto& wasDown = prevDown[localClientNum][i];
		if (down == wasDown)
		{
			continue;
		}
		wasDown = down;

		auto code = mapping.code;
		if (isSelectingLocation && (code == K_BUTTON_B || code == K_BUTTON_BACK))
		{
			code = K_ESCAPE;
		}
		else if (code == K_BUTTON_BACK)
		{
			// Scoreboard as a tap-to-toggle instead of hold-to-show on
			// gamepad -- BACK's own bind is still "+scores"/"-scores"
			// unchanged (see DEFAULT_COMMANDS), this just changes how the
			// press/release edges above get turned into calls into it. The
			// physical release is swallowed entirely (only the press edge
			// below fires anything); each press alternates between sending
			// the "+scores" half and the "-scores" half instead of one
			// press sending "+scores" and the following release sending
			// "-scores" like every other held button in this loop.
			if (!down)
			{
				continue;
			}

			auto& showing = scoresShowing[localClientNum];
			showing = !showing;
			CL_KeyEvent(localClientNum, code, showing ? 1 : 0, time);
			continue;
		}

		CL_KeyEvent(localClientNum, code, down ? 1 : 0, time);
	}
}

bool Gamepad::FeedLocationSelectionInput(const int localClientNum, const float frameTimeBase)
{
	assert(localClientNum >= 0 && localClientNum < MAX_GPAD_COUNT);

	if (!Key_IsCatcherActive(localClientNum, 8))
	{
		return false;
	}

	const auto side = CL_GamepadAxisValue(localClientNum, GPAD_VIRTAXIS_SIDE);
	const auto forward = CL_GamepadAxisValue(localClientNum, GPAD_VIRTAXIS_FORWARD);

	// Right stick feeds the exact same accumulator as left stick, not a
	// separate one -- confirmed via disassembly (see LocationSelectionInput's
	// own use of this accumulator, sub_F7D00) that retail's native handler
	// doesn't distinguish "placing the initial point" from "dragging to set
	// a directional run's rotation" by input source at all: both phases of
	// e.g. Precision Airstrike read the SAME mouse-delta accumulator this
	// whole function feeds, and which phase is active (and therefore
	// whether the accumulated delta becomes cmd->selectedLoc or
	// cmd->selectedLocAngle) is native game/script state this mod doesn't
	// need to know about -- it only needs to keep the accumulator fed,
	// exactly like a real mouse would, regardless of phase. Right stick is
	// added here specifically (rather than replacing left stick) so
	// Precision Airstrike's rotate-the-indicator drag responds to the same
	// stick "look" naturally maps to, while left stick keeps working for
	// every other killstreak that only ever needs simple point placement
	// (UAV, Care Package, etc., which have no rotate phase to benefit from
	// a second stick).
	const auto yawAxis = CL_GamepadAxisValue(localClientNum, GPAD_VIRTAXIS_YAW);
	const auto pitchAxis = CL_GamepadAxisValue(localClientNum, GPAD_VIRTAXIS_PITCH);

	const auto sensitivity = gpad_locSelSensitivity.get<float>();
	const auto flip = *mouseSelectDeltaFlip.get();

	// Negate forward/pitch: pushing a stick up is a positive forward/pitch
	// axis (see CL_GamepadMove's use of the same axes for movement/look),
	// but a real mouse moved physically UP produces a NEGATIVE raw dy in
	// this engine's convention (matching the standard "Y increases
	// downward" screen-space assumption this cursor almost certainly uses)
	// -- unverified by playtesting; if the compass cursor/rotation moves
	// vertically opposite to the stick, remove the negation rather than
	// touching gpad_locSelSensitivity.
	//
	// Precision Airstrike's "hold the fire button to expand the drop
	// radius" half of this request needs no code here: that's driven by
	// cmd->buttons carrying CMD_BUTTON_ATTACK while held, which the R
	// trigger's existing "+attack" binding (InitDefaultButtonBindings)
	// already sends through the same input path a real mouse1 hold would --
	// unconfirmed independently (the radius-growth logic itself lives in
	// GSC script data, not decompilable C code), but it reads the same
	// attack-held state every other "hold fire" equipment/killstreak
	// mechanic in this engine does, so no separate handling should be
	// needed. Flag it if it doesn't grow in testing.
	mouseSelectDeltaX.get()[flip] += static_cast<int>((side + yawAxis) * sensitivity * frameTimeBase);
	mouseSelectDeltaY.get()[flip] += static_cast<int>(-(forward + pitchAxis) * sensitivity * frameTimeBase);

	return true;
}

namespace
{
	// Rumble profile per entity_event_t we react to. Motor speeds/durations
	// are this port's own feel-tuning (not extracted from anywhere) -- there's
	// no original PC gamepad-rumble implementation to match, since retail
	// never shipped one. leftMotor is the low-frequency ("strong") motor,
	// rightMotor the high-frequency ("weak") one, matching XINPUT_VIBRATION.
	struct GamepadRumbleEvent
	{
		int event;
		WORD leftMotor;
		WORD rightMotor;
		unsigned int durationMs;
	};

	constexpr GamepadRumbleEvent RUMBLE_EVENTS[]
	{
		{ EV_FIRE_WEAPON,               0,     20000, 60  },
		{ EV_FIRE_WEAPON_LASTSHOT,      0,     20000, 60  },
		{ EV_FIRE_WEAPON_LEFT,          0,     20000, 60  },
		{ EV_FIRE_WEAPON_LASTSHOT_LEFT, 0,     20000, 60  },
		{ EV_FIRE_TURRET,               25000, 10000, 80  },
		{ EV_FIRE_SENTRY,               25000, 10000, 80  },
		{ EV_FIRE_QUADBARREL_1,         25000, 10000, 80  },
		{ EV_FIRE_QUADBARREL_2,         25000, 10000, 80  },
		{ EV_FIRE_MELEE,                40000, 0,     120 },
		{ EV_MELEE_HIT,                 55000, 15000, 150 },
		{ EV_RELOAD_START,              15000, 0,     90  },
		{ EV_RELOAD_END,                20000, 0,     70  },
	};

	// Not in RUMBLE_EVENTS -- playerState_s::damageEvent is a separate
	// sequence-style field (bumped whenever the local player takes damage,
	// alongside damageYaw/damagePitch/damageCount/damageFlags), not one of
	// the circular events[]/eventParms[] entries, so it's diffed and mapped
	// to a rumble profile separately in UpdateVibration rather than going
	// through FindRumbleEvent.
	constexpr GamepadRumbleEvent DAMAGE_RUMBLE{ EV_NONE, 45000, 45000, 200 };

	const GamepadRumbleEvent* FindRumbleEvent(const int event)
	{
		for (const auto& entry : RUMBLE_EVENTS)
		{
			if (entry.event == event)
			{
				return &entry;
			}
		}

		return nullptr;
	}

	void SetVibration(const unsigned long xinputUserIndex, const WORD leftMotor, const WORD rightMotor)
	{
		XINPUT_VIBRATION vibration{};
		vibration.wLeftMotorSpeed = leftMotor;
		vibration.wRightMotorSpeed = rightMotor;
		XInputSetState(xinputUserIndex, &vibration);
	}
}

void Gamepad::UpdateVibration(const int localClientNum, const unsigned long xinputUserIndex)
{
	assert(localClientNum >= 0 && localClientNum < MAX_GPAD_COUNT);

	if (!gpad_rumble.get<bool>())
	{
		return;
	}

	static unsigned int lastEventSequence[MAX_GPAD_COUNT]{};
	static unsigned int lastDamageEvent[MAX_GPAD_COUNT]{};
	static unsigned int rumbleStopTimeMs[MAX_GPAD_COUNT]{};
	static bool synced[MAX_GPAD_COUNT]{};

	const auto* ps = cl_snap_ps.get();
	const auto now = static_cast<unsigned int>(GetTickCount());

	// First call for this client: sync to whatever's already in the snapshot
	// instead of replaying every event that happened before the mod loaded.
	if (!synced[localClientNum])
	{
		lastEventSequence[localClientNum] = static_cast<unsigned int>(ps->eventSequence);
		lastDamageEvent[localClientNum] = static_cast<unsigned int>(ps->damageEvent);
		synced[localClientNum] = true;
		return;
	}

	const GamepadRumbleEvent* triggered = nullptr;

	const auto newSequence = static_cast<unsigned int>(ps->eventSequence);
	auto oldSequence = lastEventSequence[localClientNum];
	if (newSequence < oldSequence)
	{
		// Sequence went backwards (respawn/map change/reconnect) -- resync
		// without replaying instead of looping on an unsigned underflow.
		oldSequence = newSequence;
	}
	else if (newSequence != oldSequence)
	{
		constexpr auto eventCount = std::extent_v<decltype(ps->events)>;
		if (newSequence - oldSequence > eventCount)
		{
			// More events happened between polls than the ring buffer holds
			// -- the oldest ones are already overwritten, so start from what
			// is still there instead of re-reading stale/wrapped slots.
			oldSequence = newSequence - eventCount;
		}

		for (auto seq = oldSequence; seq != newSequence; ++seq)
		{
			if (const auto* found = FindRumbleEvent(ps->events[seq % eventCount]))
			{
				triggered = found;
			}
		}
	}
	lastEventSequence[localClientNum] = newSequence;

	const auto newDamageEvent = static_cast<unsigned int>(ps->damageEvent);
	if (newDamageEvent != lastDamageEvent[localClientNum])
	{
		triggered = &DAMAGE_RUMBLE;
		lastDamageEvent[localClientNum] = newDamageEvent;
	}

	if (triggered)
	{
		const auto strength = gpad_rumble_strength.get<float>();
		SetVibration(xinputUserIndex, static_cast<WORD>(triggered->leftMotor * strength), static_cast<WORD>(triggered->rightMotor * strength));
		rumbleStopTimeMs[localClientNum] = now + triggered->durationMs;
	}
	else if (rumbleStopTimeMs[localClientNum] != 0 && now >= rumbleStopTimeMs[localClientNum])
	{
		SetVibration(xinputUserIndex, 0, 0);
		rumbleStopTimeMs[localClientNum] = 0;
	}
}

void Gamepad::StopVibration(const unsigned long xinputUserIndex)
{
	SetVibration(xinputUserIndex, 0, 0);
}

float Gamepad::LinearTrack(const float target, const float current, const float rate, const float deltaTime)
{
	const auto err = target - current;
	float step;
	if (err <= 0.0f)
	{
		step = -rate * deltaTime;
	}
	else
	{
		step = rate * deltaTime;
	}

	if (std::fabs(err) <= 0.001f)
	{
		return target;
	}

	if (std::fabs(step) <= std::fabs(err))
	{
		return current + step;
	}

	return target;
}

bool Gamepad::AimAssist_DoBoundsIntersectCenterBox(const float* clipMins, const float* clipMaxs, const float clipHalfWidth, const float clipHalfHeight)
{
	return clipHalfWidth >= clipMins[0] && clipMaxs[0] >= -clipHalfWidth && clipHalfHeight >= clipMins[1] && clipMaxs[1] >= -clipHalfHeight;
}

char Gamepad::ClampChar(const int value)
{
	return static_cast<char>(std::clamp<int>(value, (std::numeric_limits<char>::min)(), (std::numeric_limits<char>::max)()));
}

bool Gamepad::Key_IsValidGamePadChar(const int key)
{
	return key >= K_FIRSTGAMEPADBUTTON_RANGE_1 && key <= K_LASTGAMEPADBUTTON_RANGE_1
		|| key >= K_FIRSTGAMEPADBUTTON_RANGE_2 && key <= K_LASTGAMEPADBUTTON_RANGE_2
		|| key >= K_FIRSTGAMEPADBUTTON_RANGE_3 && key <= K_LASTGAMEPADBUTTON_RANGE_3;
}

GamepadPhysicalAxis Gamepad::StringToPhysicalAxis(const char* str)
{
	for (std::size_t i = 0; i < std::extent_v<decltype(physicalAxisNames)>; i++)
	{
		if (std::strcmp(str, physicalAxisNames[i]) == 0)
		{
			return static_cast<GamepadPhysicalAxis>(i);
		}
	}

	return GPAD_PHYSAXIS_NONE;
}

GamepadVirtualAxis Gamepad::StringToVirtualAxis(const char* str)
{
	for (std::size_t i = 0; i < std::extent_v<decltype(virtualAxisNames)>; ++i)
	{
		if (std::strcmp(str, virtualAxisNames[i]) == 0)
		{
			return static_cast<GamepadVirtualAxis>(i);
		}
	}

	return GPAD_VIRTAXIS_NONE;
}

GamepadMapping Gamepad::StringToGamePadMapping(const char* str)
{
	for (std::size_t i = 0; i < std::extent_v<decltype(gamePadMappingTypeNames)>; ++i)
	{
		if (std::strcmp(str, gamePadMappingTypeNames[i]) == 0)
		{
			return static_cast<GamepadMapping>(i);
		}
	}

	return GPAD_MAP_NONE;
}

const char* Gamepad::GetGamePadCommand(const char* command)
{
	if (std::strcmp(command, "+activate") == 0 || std::strcmp(command, "+reload") == 0)
	{
		return "+usereload";
	}

	if (std::strcmp(command, "+melee_breath") == 0)
	{
		return "+holdbreath";
	}

	return command;
}

float Gamepad::CL_GamepadAxisValue(const int localClientNum, const GamepadVirtualAxis virtualAxis)
{
	assert(virtualAxis > GPAD_VIRTAXIS_NONE && virtualAxis < GPAD_VIRTAXIS_COUNT);

	const auto& gamePadGlobal = gamePadGlobals[localClientNum];
	const auto& [physicalAxis, mapType] = gamePadGlobal.axes.virtualAxes[virtualAxis];

	if (physicalAxis <= GPAD_PHYSAXIS_NONE || physicalAxis >= GPAD_PHYSAXIS_COUNT)
	{
		return 0.0f;
	}

	auto axisDeflection = gamePadGlobal.axes.axesValues[physicalAxis];

	if (mapType == GPAD_MAP_SQUARED)
	{
		const auto otherAxisSameStick = axisSameStick[physicalAxis];

		float otherAxisDeflection;
		if (otherAxisSameStick <= GPAD_PHYSAXIS_NONE || otherAxisSameStick >= GPAD_PHYSAXIS_COUNT)
		{
			otherAxisDeflection = 0.0f;
		}
		else
		{
			otherAxisDeflection = gamePadGlobal.axes.axesValues[otherAxisSameStick];
		}

		axisDeflection = std::sqrt(axisDeflection * axisDeflection + otherAxisDeflection * otherAxisDeflection) * axisDeflection;
	}

	return axisDeflection;
}

void Gamepad::CL_GamepadMove(const int localClientNum, const float frameTimeBase, usercmd_s* cmd)
{
	assert(localClientNum >= 0 && localClientNum < MAX_GPAD_COUNT);

	auto& gamePadGlobal = gamePadGlobals[localClientNum];

	// Same symmetric smoothing filter as the look axes (see SmoothAxis's own
	// comment) applied here too: gpad_digitalMove's snapToDigital below has
	// its own hard on/off threshold, which is exactly the kind of boundary
	// that raw stick noise flickers across at a slow/sustained partial push
	// -- smoothing the raw axis first keeps that snap decision stable
	// frame-to-frame instead of chattering between 0 and full deflection.
	const auto forward = SmoothAxis(gamePadGlobal.smoothedForwardAxis,
		CL_GamepadAxisValue(localClientNum, GPAD_VIRTAXIS_FORWARD), frameTimeBase);
	const auto side = SmoothAxis(gamePadGlobal.smoothedSideAxis,
		CL_GamepadAxisValue(localClientNum, GPAD_VIRTAXIS_SIDE), frameTimeBase);

	// Smoothed once here rather than separately inside each of the two look
	// branches further below (or not at all, for the remote-control write
	// just below) -- SmoothAxis blends against persistent per-client state
	// (gamePadGlobal.smoothedPitchAxis/YawAxis), so calling it a second time
	// in the same frame would blend that state again against itself instead
	// of reading it, corrupting the filter.
	const auto pitchAxis = SmoothAxis(gamePadGlobal.smoothedPitchAxis,
		CL_GamepadAxisValue(localClientNum, GPAD_VIRTAXIS_PITCH), frameTimeBase);
	const auto yawAxis = SmoothAxis(gamePadGlobal.smoothedYawAxis,
		CL_GamepadAxisValue(localClientNum, GPAD_VIRTAXIS_YAW), frameTimeBase);

	// Pushing the stick up should look up, pitchSign flips the raw axis to
	// achieve that (and flips again if input_invertPitch is set) -- the
	// exact same convention the two look branches below apply, already
	// confirmed correct by playtesting there. Yaw needs no equivalent
	// dvar-gated flip, just the negation that matches CL_MouseMove's own
	// m_yaw convention.
	const auto pitchSign = input_invertPitch.get<bool>() ? 1.0f : -1.0f;

	// Remote-control (Predator Missile, and any other killstreak that
	// possesses/steers a remote entity through the same mechanism) steering.
	// Confirmed via disassembly (see cl_special_input_flags's own provenance
	// comment, symbols.h): while bit 0x80000 is set, native CreateCmd runs a
	// wholly separate branch (sub_F73A0) instead of the normal
	// CL_CmdButtons/CL_KeyMove/CL_MouseMove/LocationSelectionInput chain,
	// and writes cmd->remoteControlAngles -- NOT cmd->angles, and NOT
	// derived from clViewangles/cl_viewangle_pitch/yaw at all. It's a
	// per-frame normalized steering axis (confirmed clamped, scaled by 127,
	// truncated to a signed byte), not an absolute angle -- so this reuses
	// the same deadzone-normalized, smoothed stick axes as normal look,
	// just written to a different field with a different (linear, not
	// angular) encoding. The sign convention below matches normal look's
	// own (confirmed-by-playtesting) convention, on the assumption the
	// remote camera's pitch/yaw sign matches the normal player camera's --
	// unverified specifically for this mode; flip here if it's backwards
	// in testing.
	//
	// The normal cl_viewangle_pitch/yaw update and cmd->angles re-encode
	// further below are deliberately left unconditional rather than also
	// gated on this flag -- matching simasce_carrera-iw4_controller's own
	// GPad_AnalogMove, which never special-cases remote-control state and
	// just always updates the normal view angle regardless; retail's own
	// CL_FinishMove-equivalent (sub_F6B70) similarly always re-encodes
	// cmd->angles from clViewangles every frame regardless of which branch
	// ran, so a redundant/unused cmd->angles write during remote-control is
	// exactly what retail itself does too, not a mod-specific quirk to
	// avoid.
	if ((*cl_special_input_flags.get() & 0x80000) != 0)
	{
		cmd->remoteControlAngles[0] = static_cast<char>((pitchAxis * pitchSign) * 127.0f);
		cmd->remoteControlAngles[1] = static_cast<char>(-yawAxis * 127.0f);
	}

	// The game implements an attack axis at this location. This axis is unused however so for this patch it was not implemented.
	//auto attack = CL_GamepadAxisValue(localClientNum, GPAD_VIRTAXIS_ATTACK);

	auto moveScale = static_cast<float>((std::numeric_limits<char>::max)());

	if (std::fabs(side) > 0.0f || std::fabs(forward) > 0.0f)
	{
		const auto length = std::fabs(side) <= std::fabs(forward)
			? side / forward
			: forward / side;
		moveScale = std::sqrt((length * length) + 1.0f) * moveScale;
	}

	// Plain truncation toward zero, not floor -- confirmed against the real
	// retail-equivalent CL_GamepadMove (PDB 0x82215188): it does a bare
	// `(int)(float)(...)` C-style cast here, which truncates, not floor()'s
	// round-toward-negative-infinity. Only affects negative-axis (backward/
	// left) movement, where floor() was landing one unit further than the
	// original for a non-integer product.
	auto forwardMove = static_cast<int>(forward * moveScale);
	auto rightMove = static_cast<int>(side * moveScale);

	// Snap to full digital (WASD-equivalent) movement above a small deadzone,
	// ported from simasce_carrera-iw4_controller's XInputManager::GPad_AnalogMove
	// (its `gpad_forceEmulation || !Globals::Gamepad_Emulation` branch,
	// gpad_wasd_deadzone default 15). That mod only sends true analog
	// forwardmove/rightmove once a connected server has confirmed (via its own
	// "sv_gamepad" config-string flag, set in that mod's CG_Respawn hook) that
	// it understands non-canonical movement values -- for any server that
	// hasn't (the default), it snaps to exactly the values a keyboard would
	// send instead. This port hasn't implemented that server handshake at all,
	// so there's no way to know whether the server on the other end expects/
	// accepts continuous analog forwardmove/rightmove or only ever validated
	// against real keyboard clients (which only ever send -127/0/127) -- and a
	// server-side movement/anti-speedhack check silently reinterpreting or
	// rejecting an unrecognized magnitude would explain a client/server
	// prediction mismatch that resyncs (visibly, as a snap) every frame,
	// worst exactly on the diagonal where this function's own analog scaling
	// pushes forwardmove/rightmove magnitude highest (up to 127 on EACH axis
	// simultaneously, i.e. a resultant vector magnitude beyond what a single
	// keyboard diagonal press -- also both axes at 127 -- would have if the
	// mismatch is in how that combination gets validated/renormalized).
	// Defaulting this on (matching the reference mod's own default for any
	// server that hasn't opted in) trades true analog movement speed control
	// for the same keyboard-shaped values every vanilla/unconfirmed server
	// already knows how to handle correctly.
	if (gpad_digitalMove.get<bool>())
	{
		const auto deadzone = static_cast<int>(gpad_digitalMoveDeadzone.get<float>());

		const auto snapToDigital = [deadzone](int& move)
		{
			if (move <= deadzone)
			{
				move = (move < -deadzone) ? -127 : 0;
			}
			else
			{
				move = 127;
			}
		};

		snapToDigital(forwardMove);
		snapToDigital(rightMove);
	}

	cmd->rightmove = ClampChar(cmd->rightmove + rightMove);
	cmd->forwardmove = ClampChar(cmd->forwardmove + forwardMove);

	// View-angle update. CG_ShouldUpdateViewAngles doesn't exist in retail --
	// see the provenance note on Key_IsCatcherActive/cl_viewangle_pitch in
	// symbols.h. cl_viewangle_pitch/yaw (0x6CFEF8/0x6CFEFC) are now confirmed
	// correct: a read-only diagnostic build logged them against mouse-look
	// input and cmd->angles, and pitch/yaw matched cmd->angles via the
	// standard ANGLE2SHORT encoding (angle/360*65536) to within rounding --
	// e.g. logged yaw=13.09 against cmd->angles[1]=2383 (13.09/360*65536 ~
	// 2382.4). The earlier "movement AND look broke" report that looked like
	// write corruption from these addresses turned out to be an uninjected
	// build (no mod loaded at all), not a real regression -- these addresses
	// are safe to write.
	//
	// The Key_IsCatcherActive(-1) gate this originally had is dropped: an
	// earlier, properly-injected test with that gate active reported look
	// not working at all, consistent with mask -1 ("any catcher") returning
	// true throughout normal gameplay in retail -- unverified at any of
	// retail's real call sites (all 14 use 8/16/32, not -1). Matches
	// movement above, which was never gated either. Known gap: view angles
	// will now also update while a menu/console has input focus; revisit
	// once the correct retail catcher mask (if any) is found.
	//
	// aaGlobArray is now a real, live address (see the provenance comment
	// above AimAssistGlobals in structs.h and on aaGlobArray in symbols.h) --
	// retail's own CL_MouseMove keeps its ps/initialized/prevButtons/adsLerp
	// fields populated every frame regardless of this mod. `initialized`
	// only goes true once cgame has actually started predicting a player
	// (first snapshot received), so this still falls back to the previous
	// direct hip-fire-rate placeholder for the handful of frames before
	// that -- otherwise the stick would do nothing at all while connecting.
	auto& aaGlob = aaGlobArray[localClientNum];
	if (aaGlob.initialized)
	{
		AimInput aimInput{};
		AimOutput aimOutput{};

		// pitchAxis/yawAxis/pitchSign are the shared, already-smoothed
		// values computed once at the top of this function (see the
		// comment there) -- not re-read/re-smoothed here.
		aimInput.localClientNum = localClientNum;
		aimInput.deltaTime = frameTimeBase;
		aimInput.deltaTimeScaled = frameTimeBase;
		aimInput.pitch = *cl_viewangle_pitch.get();
		aimInput.yaw = *cl_viewangle_yaw.get();
		aimInput.pitchAxis = pitchAxis * pitchSign;
		aimInput.yawAxis = -yawAxis;
		aimInput.forwardAxis = CL_GamepadAxisValue(localClientNum, GPAD_VIRTAXIS_FORWARD);
		aimInput.rightAxis = CL_GamepadAxisValue(localClientNum, GPAD_VIRTAXIS_SIDE);
		aimInput.pitchMax = *cl_cgameMaxPitchSpeed.get();
		aimInput.yawMax = *cl_cgameMaxYawSpeed.get();
		aimInput.buttons = cmd->buttons;

		aimOutput.pitch = aimInput.pitch;
		aimOutput.yaw = aimInput.yaw;

		// fovTurnRateScale is force-owned at a neutral 1.0 rather than read
		// out of aaGlob: its real retail offset within AimAssistGlobals is
		// NOT independently confirmed (see the structs.h comment -- only
		// ps/initialized/prevButtons/adsLerp are), and AimAssist_ApplyTurnRates
		// multiplies turn rate by this value directly, so trusting an
		// unconfirmed offset here could silently zero out or wildly scale
		// gamepad look. adsLerp, by contrast, IS confirmed (offset +288) and
		// is read as-is, so ADS turn-rate lerp now reflects the real weapon
		// aim-down-sight fraction instead of always being 0.
		aaGlob.fovTurnRateScale = 1.0f;

		// Must run before ApplyTurnRates/ApplyLockOn below -- see its own
		// comment (gamepad.h) for why this is the actual missing piece
		// that made lock-on/slowdown no-ops until now.
		AimAssist_UpdateScreenTargets(localClientNum, frameTimeBase);

		AimAssist_ApplyTurnRates(&aimInput, &aimOutput);
		AimAssist_ApplyLockOn(&aimInput, &aimOutput);

		*cl_viewangle_pitch.get() = aimOutput.pitch;
		*cl_viewangle_yaw.get() = aimOutput.yaw;
	}
	else
	{
		const auto pitchTurnRate = aim_turnrate_pitch.get<float>();
		const auto yawTurnRate = aim_turnrate_yaw.get<float>();

		const auto sensitivity = input_viewSensitivity.get<float>();

		// pitchAxis/yawAxis/pitchSign are the shared, already-smoothed
		// values computed once at the top of this function.
		const auto pitchDelta = pitchAxis * pitchTurnRate * sensitivity * pitchSign * frameTimeBase;
		const auto yawDelta = -yawAxis * yawTurnRate * sensitivity * frameTimeBase;

		*cl_viewangle_pitch.get() += pitchDelta;
		*cl_viewangle_yaw.get() += yawDelta;
	}

	// Re-encode cmd->angles[PITCH]/[YAW] from the view angle just updated
	// above. This is required because this port hooks CreateCmd at function
	// granularity (see controller.cpp's CreateCmdHook: the whole native
	// CreateCmd runs to completion, via create_cmd_hook.invoke, BEFORE this
	// function is even called), whereas the real, leaked-source CL_GamepadMove
	// ran INSIDE CreateCmd, between CL_MouseMove and the final view-angle
	// encode (see the provenance note atop controller.cpp). In retail, by the
	// time CreateCmd returned, whatever step bakes clientActive.clViewangles
	// into cmd->angles had already run AFTER CL_GamepadMove's own write, so
	// it picked up the updated angle. Here, that baking step is inside the
	// native call this hook already returned from, so without this
	// re-encode, cmd->angles for this frame would keep reflecting the angle
	// from BEFORE this call's pitch/yaw update -- one full frame stale
	// relative to both cl_viewangle_pitch/yaw (used for cgame's own
	// rendering) and next frame's CL_MouseMove base. Anything that derives a
	// world-space movement direction from cmd->angles would then rotate this
	// frame's freshly-computed forwardmove/rightmove by a stale angle while
	// the camera is already showing the new one -- a genuine per-frame
	// world-space direction mismatch while turning, not just imprecise
	// tuning. ANGLE2SHORT (angle/360*65536) is the same encoding already
	// confirmed correct in this function's own provenance comment above
	// (logged yaw=13.09 matched cmd->angles[1]=2383).
	//
	// This re-encode used to omit the weapon-fire kick term entirely --
	// confirmed (see cl_kick_angle_pitch/yaw's provenance comment,
	// symbols.h) that retail's own CreateCmd tail bakes
	// ANGLE2SHORT(clViewangles + kickAngle) into cmd->angles, not a bare
	// ANGLE2SHORT(clViewangles). The native CreateCmd call above already
	// wrote a correct, kick-inclusive original->angles, but this re-encode
	// (necessary at all only because this port hooks CreateCmd at function
	// granularity -- see this function's own top-of-file provenance
	// comment) was unconditionally clobbering it with a kick-less value on
	// every gamepad-active frame. That silent kick loss, not any
	// rendering/device gate, was the actual cause of "no recoil with
	// controller". The +0.5f matches retail's own rounding bias (it adds
	// 0.5 before a truncating cvttsd2si, i.e. round-half-up rather than
	// round-toward-zero).
	const auto angleToShort = [](const float angle) { return static_cast<int>(angle * (65536.0f / 360.0f) + 0.5f); };
	cmd->angles[0] = angleToShort(*cl_viewangle_pitch.get() + *cl_kick_angle_pitch.get());
	cmd->angles[1] = angleToShort(*cl_viewangle_yaw.get() + *cl_kick_angle_yaw.get());
}

namespace
{
	// Raw offsets into g_cgEntities (NOT added to structs.h's centity_s --
	// that struct's own size assert is disabled/unverified, same class of
	// bug hit repeatedly this session; see g_cgEntities's own provenance
	// comment in symbols.h for how each of these was independently
	// confirmed via multiple small retail accessor functions).
	constexpr size_t kEntityStride = 0x220;
	constexpr size_t kEntityOriginOffset = 32;
	constexpr size_t kEntityActiveFlagOffset = 488;
	// DWORD entity-type discriminator, confirmed to mean "this is a player
	// entity" when == 1 -- cross-verified two independent ways: PDB's own
	// AimAssist_CalcAimPos gates its tag-based (vs. box-midpoint) aim
	// position on `targetEnt->nextState.eType == 1` (ET_PLAYER), and this
	// exact retail x64 offset (236) is checked against exactly 1 by
	// sub_80180 for the identical purpose (deciding whether to do a
	// tag-position lookup at all) -- same value, same semantic, two
	// independently-derived builds. Used below to keep aim assist off
	// non-player entities (turrets, vehicles, dogs, etc.) that might
	// otherwise pass the plain "active" flag check.
	constexpr size_t kEntityTypeOffset = 236;
	constexpr int kEntityTypePlayer = 1;
	constexpr int kMaxEntities = 2048;

	// Fixed, deliberately NOT exposed as a dvar or UI control -- these
	// directly control how strongly aim assist corrects the player's own
	// aim, which is exactly the kind of value that shouldn't be player-
	// adjustable (a maxed-out slider here is indistinguishable from an
	// aimbot). kAimAssistRangeScale in particular used to be registered
	// as a *dvar* defaulting to 2.511 despite that registration's own
	// comment citing 1.0 as the value actually extracted from the retail
	// per-profile blob -- a real, previously-unnoticed bug that alone
	// made aim assist trigger across a much larger range than the real
	// game ever did; fixed to the confirmed real value here. Lock-on
	// strength is toned down further below that confirmed 0.6 default,
	// since this port's per-target velocity is a crude frame-to-frame
	// position delta (see AimAssist_UpdateScreenTargets), not the
	// original's smoother per-entity network velocity -- feeding that
	// noisier signal through the original's full strength produced a
	// much twitchier correction than the real game's.
	constexpr float kAimAssistRangeScale = 1.0f;
	constexpr float kLockonPitchStrength = 0.35f;
	constexpr float kLockonYawStrength = 0.35f;
	constexpr float kSlowdownPitchScale = 0.4f;
	constexpr float kSlowdownPitchScaleAds = 0.13f;
	constexpr float kSlowdownYawScale = 0.4f;
	constexpr float kSlowdownYawScaleAds = 0.13f;

	// Generic upright player hitbox for aim-assist target bounds --
	// NOT per-entity verified dimensions (the original computed this from
	// AimTarget::box, a precomputed-elsewhere value this port has no
	// source for); a reasonable approximation of this engine family's
	// standing player bounding box, centered under the entity's origin
	// (origin sits at the feet, matching how idTech-derived engines place
	// player origins).
	constexpr float kPlayerBoxHalfWidth = 16.0f;
	constexpr float kPlayerBoxMinZ = 0.0f;
	constexpr float kPlayerBoxMaxZ = 72.0f;

	bool EntityIsActive(const char* entBase)
	{
		return (entBase[kEntityActiveFlagOffset] & 1) != 0;
	}

	// Client-side centity_s has no gclient_s* the way the server-side
	// gentity_s does (that's server-authoritative gameplay state, never
	// replicated to observing clients at all -- there is nothing to null-
	// check here even in principle), so this is the closest real
	// equivalent available to a client-side mod: confirm the entity's own
	// type discriminator says "player" (see kEntityTypeOffset's provenance
	// comment above) rather than trusting the bare "active" flag alone,
	// which turrets/vehicles/etc. can also set.
	bool EntityIsPlayer(const char* entBase)
	{
		return *reinterpret_cast<const int*>(entBase + kEntityTypeOffset) == kEntityTypePlayer;
	}

	const float* EntityOrigin(const char* entBase)
	{
		return reinterpret_cast<const float*>(entBase + kEntityOriginOffset);
	}

	// Ported directly from the PDB build's AimAssist_XfmWorldPointToClipSpace
	// -- a standard homogeneous world-to-clip transform through the
	// engine's own live screenMtx (confirmed populated every frame by
	// retail's own surviving code, per AimAssistGlobals' provenance
	// comment in structs.h), Y-flipped to match screen-space convention.
	bool XfmWorldPointToClipSpace(const AimAssistGlobals& aaGlob, const float* in, float* out)
	{
		const float(&m)[4][4] = aaGlob.screenMtx;
		const auto w = m[3][0] * in[0] + m[3][1] * in[1] + m[3][2] * in[2] + m[3][3];
		if (w <= 0.0f)
		{
			return false;
		}

		const auto invW = 1.0f / w;
		out[0] = invW * (m[0][0] * in[0] + m[0][1] * in[1] + m[0][2] * in[2] + m[0][3]);
		out[1] = -invW * (m[1][0] * in[0] + m[1][1] * in[1] + m[1][2] * in[2] + m[1][3]);
		out[2] = invW * (m[2][0] * in[0] + m[2][1] * in[1] + m[2][2] * in[2] + m[2][3]);
		return true;
	}

	// Simplified port of AimAssist_ConvertToClipBounds: projects all 8
	// corners of an AXIS-ALIGNED world-space box (see kPlayerBoxHalfWidth/
	// kPlayerBoxMinZ/MaxZ above -- the original instead rotated the box by
	// the entity's own angles first, via AnglesToAxis/MatrixTransformVector43,
	// which this port deliberately skips: player aim-assist hitboxes in
	// this engine family are upright regardless of facing, and guessing at
	// AnglesToAxis' unverified handedness/sign convention risked silently
	// miscalculating every target's screen bounds) through clip space,
	// taking the min/max per axis, then gates and clamps against the
	// [-1,1]x[-1,1]x[0,1] visible clip cube -- same gating logic as the
	// original, translated from its branchless PowerPC fsel selects to
	// plain clamps (equivalent result, not bit-exact instruction-for-
	// instruction).
	bool ConvertToClipBounds(const AimAssistGlobals& aaGlob, const float* origin, float* clipMins, float* clipMaxs)
	{
		clipMins[0] = clipMins[1] = clipMins[2] = 131072.0f;
		clipMaxs[0] = clipMaxs[1] = clipMaxs[2] = -131072.0f;

		auto any = false;
		for (int corner = 0; corner < 8; ++corner)
		{
			const float cornerWorld[3]
			{
				origin[0] + ((corner & 1) ? kPlayerBoxHalfWidth : -kPlayerBoxHalfWidth),
				origin[1] + ((corner & 2) ? kPlayerBoxHalfWidth : -kPlayerBoxHalfWidth),
				origin[2] + ((corner & 4) ? kPlayerBoxMaxZ : kPlayerBoxMinZ),
			};

			float clipPt[3];
			if (XfmWorldPointToClipSpace(aaGlob, cornerWorld, clipPt))
			{
				any = true;
				for (int i = 0; i < 3; ++i)
				{
					clipMins[i] = (std::min)(clipMins[i], clipPt[i]);
					clipMaxs[i] = (std::max)(clipMaxs[i], clipPt[i]);
				}
			}
		}

		if (!any
			|| clipMins[0] >= clipMaxs[0] || clipMins[1] >= clipMaxs[1] || clipMins[2] >= clipMaxs[2]
			|| clipMins[0] > 1.0f || clipMins[1] > 1.0f || clipMins[2] > 1.0f
			|| clipMaxs[0] < -1.0f || clipMaxs[1] < -1.0f || clipMaxs[2] < 0.0f)
		{
			return false;
		}

		clipMins[0] = std::clamp(clipMins[0], -1.0f, 1.0f);
		clipMins[1] = std::clamp(clipMins[1], -1.0f, 1.0f);
		clipMins[2] = std::clamp(clipMins[2], 0.0f, 1.0f);
		clipMaxs[0] = std::clamp(clipMaxs[0], -1.0f, 1.0f);
		clipMaxs[1] = std::clamp(clipMaxs[1], -1.0f, 1.0f);
		clipMaxs[2] = std::clamp(clipMaxs[2], 0.0f, 1.0f);
		return true;
	}

	// Direct port of AimAssist_GetCrosshairDistSqr: squared screen-space
	// distance from dead-center to the target box's own center.
	float GetCrosshairDistSqr(const float* clipMins, const float* clipMaxs)
	{
		const auto cx = (clipMins[0] + clipMaxs[0]) * 0.5f;
		const auto cy = (clipMins[1] + clipMaxs[1]) * 0.5f;
		return cx * cx + cy * cy;
	}

	// Direct port of AimAssist_AddToTargetList: insertion-sorts by
	// crosshairDistSqr ascending (closest-to-crosshair first), capped at
	// the array's real capacity (screenTargets[64], structs.h). Linear
	// insertion rather than the original's binary search -- screenTargetCount
	// tops out at 64 per frame, not worth the extra complexity for this.
	void AddToTargetList(AimAssistGlobals& aaGlob, const AimScreenTarget& target)
	{
		constexpr auto kMaxScreenTargets = 64; // AimAssistGlobals::screenTargets[64], structs.h

		auto insertAt = aaGlob.screenTargetCount;
		while (insertAt > 0 && aaGlob.screenTargets[insertAt - 1].crosshairDistSqr > target.crosshairDistSqr)
		{
			--insertAt;
		}

		if (insertAt >= kMaxScreenTargets)
		{
			return;
		}

		constexpr auto capacity = kMaxScreenTargets;
		const auto count = (std::min)(aaGlob.screenTargetCount, capacity - 1);
		for (auto i = count; i > insertAt; --i)
		{
			aaGlob.screenTargets[i] = aaGlob.screenTargets[i - 1];
		}

		aaGlob.screenTargets[insertAt] = target;
		if (aaGlob.screenTargetCount < capacity)
		{
			++aaGlob.screenTargetCount;
		}
	}
}

void Gamepad::AimAssist_UpdateScreenTargets(const int localClientNum, const float frameTimeBase)
{
	assert(localClientNum >= 0 && localClientNum < MAX_GPAD_COUNT);

	auto& aaGlob = aaGlobArray[localClientNum];
	aaGlob.screenTargetCount = 0;

	if (!aaGlob.initialized)
	{
		return;
	}

	auto* const entities = g_cgEntities.get();
	const auto* const ps = cg_predictedPlayerState.get();
	if (!entities || !ps)
	{
		return;
	}

	// Previous-frame origins, for a simple per-entity velocity estimate --
	// the original read real velocity data out of its own AimTarget
	// candidate list (a separate subsystem this port doesn't have); this
	// approximates it well enough for AimAssist_ApplyLockOn's relative-
	// velocity turn-rate compensation.
	static float prevOrigin[kMaxEntities][3]{};
	static bool prevOriginValid[kMaxEntities]{};

	const auto selfClientNum = ps->clientNum;

	for (auto i = 0; i < kMaxEntities; ++i)
	{
		if (i == selfClientNum)
		{
			continue;
		}

		const char* const entBase = entities + static_cast<size_t>(i) * kEntityStride;
		if (!EntityIsActive(entBase) || !EntityIsPlayer(entBase))
		{
			prevOriginValid[i] = false;
			continue;
		}

		const auto* const origin = EntityOrigin(entBase);

		float clipMins[3];
		float clipMaxs[3];
		if (!ConvertToClipBounds(aaGlob, origin, clipMins, clipMaxs))
		{
			prevOriginValid[i] = true;
			prevOrigin[i][0] = origin[0];
			prevOrigin[i][1] = origin[1];
			prevOrigin[i][2] = origin[2];
			continue;
		}

		AimScreenTarget target{};
		target.entIndex = i;
		target.clipMins[0] = clipMins[0];
		target.clipMins[1] = clipMins[1];
		target.clipMaxs[0] = clipMaxs[0];
		target.clipMaxs[1] = clipMaxs[1];
		target.aimPos[0] = origin[0];
		target.aimPos[1] = origin[1];
		target.aimPos[2] = origin[2] + (kPlayerBoxMinZ + kPlayerBoxMaxZ) * 0.5f;
		// ps->origin, not aaGlob.eyeOrigin -- structs.h's own provenance
		// comment on AimAssistGlobals explicitly flags eyeOrigin as NOT
		// independently confirmed, while playerState_s::origin sits
		// alongside clientNum/viewangles/eventSequence, all already
		// verified and used successfully elsewhere in this codebase.
		target.distSqr =
			(origin[0] - ps->origin[0]) * (origin[0] - ps->origin[0]) +
			(origin[1] - ps->origin[1]) * (origin[1] - ps->origin[1]) +
			(origin[2] - ps->origin[2]) * (origin[2] - ps->origin[2]);
		target.crosshairDistSqr = GetCrosshairDistSqr(clipMins, clipMaxs);

		// Units/second, matching ps.velocity's units -- AimAssist_ApplyLockOn
		// subtracts the two directly, so a units mismatch here (e.g. raw
		// per-frame position delta instead of delta/time) would silently
		// scale lock-on's velocity-compensation term by 1/frameTimeBase.
		if (prevOriginValid[i] && frameTimeBase > 0.0f)
		{
			target.velocity[0] = (origin[0] - prevOrigin[i][0]) / frameTimeBase;
			target.velocity[1] = (origin[1] - prevOrigin[i][1]) / frameTimeBase;
			target.velocity[2] = (origin[2] - prevOrigin[i][2]) / frameTimeBase;
		}

		prevOriginValid[i] = true;
		prevOrigin[i][0] = origin[0];
		prevOrigin[i][1] = origin[1];
		prevOrigin[i][2] = origin[2];

		AddToTargetList(aaGlob, target);
	}
}

bool Gamepad::AimAssist_IsPlayerUsingOffhand(const AimAssistPlayerState* ps)
{
	// Check offhand flag
	if ((ps->weapFlags & PWF_USING_OFFHAND) == 0)
	{
		return false;
	}

	// If offhand weapon has no id we are not using one
	if (!ps->weapIndex)
	{
		return false;
	}

	const auto* weaponDef = BG_GetWeaponDef(static_cast<std::uint32_t>(ps->weapIndex));

	return weaponDef->offhandClass != OFFHAND_CLASS_NONE;
}

const AimScreenTarget* Gamepad::AimAssist_GetBestTarget(const AimAssistGlobals* aaGlob, const float range, const float regionWidth, const float regionHeight)
{
	const auto rangeSqr = range * range;
	for (auto targetIndex = 0; targetIndex < aaGlob->screenTargetCount; targetIndex++)
	{
		const auto* currentTarget = &aaGlob->screenTargets[targetIndex];
		if (currentTarget->distSqr <= rangeSqr && AimAssist_DoBoundsIntersectCenterBox(currentTarget->clipMins, currentTarget->clipMaxs, regionWidth, regionHeight))
		{
			return currentTarget;
		}
	}

	return nullptr;
}

const AimScreenTarget* Gamepad::AimAssist_GetTargetFromEntity(const AimAssistGlobals* aaGlob, const int entIndex)
{
	if (entIndex == AIM_TARGET_INVALID)
	{
		return nullptr;
	}

	for (auto targetIndex = 0; targetIndex < aaGlob->screenTargetCount; targetIndex++)
	{
		const auto* currentTarget = &aaGlob->screenTargets[targetIndex];
		if (currentTarget->entIndex == entIndex)
		{
			return currentTarget;
		}
	}

	return nullptr;
}

const AimScreenTarget* Gamepad::AimAssist_GetPrevOrBestTarget(const AimAssistGlobals* aaGlob, const float range, const float regionWidth, const float regionHeight,
	const int prevTargetEnt)
{
	const auto screenTarget = AimAssist_GetTargetFromEntity(aaGlob, prevTargetEnt);

	if (screenTarget && (range * range) > screenTarget->distSqr && AimAssist_DoBoundsIntersectCenterBox(screenTarget->clipMins, screenTarget->clipMaxs, regionWidth, regionHeight))
	{
		return screenTarget;
	}

	return AimAssist_GetBestTarget(aaGlob, range, regionWidth, regionHeight);
}

bool Gamepad::AimAssist_IsLockonActive(const int localClientNum)
{
	assert(localClientNum >= 0 && localClientNum < MAX_GPAD_COUNT);

	// sv_allowAimAssist was registered (InitDvars) but never actually
	// checked anywhere -- a real, confirmed native MW2 dvar (server-side
	// aim-assist kill switch, e.g. for competitive/hardcore configs), not
	// one of the unconfirmed bare lookups elsewhere in this file, so wiring
	// it in here is a plain bug fix, not a guess.
	//
	// aim_lockon_enabled deliberately NOT checked here anymore -- confirmed
	// (string search against the retail binary) that it doesn't exist as a
	// real dvar at all, so Dvar::Var("aim_lockon_enabled")'s fallback
	// silently created an empty STRING dvar, and .get<bool>() on that
	// always reads false. That made this function unconditionally return
	// false regardless of everything else, which is the actual reason
	// lock-on "didn't work" even after screenTargets started getting
	// populated for real. gpad_lockon_enabled (this port's own, definitely
	// real dvar) is the only enable/disable gate that still makes sense.
	if (!sv_allowAimAssist.get<bool>() || !gpad_lockon_enabled.get<bool>())
	{
		return false;
	}

	auto& aaGlob = aaGlobArray[localClientNum];
	if (AimAssist_IsPlayerUsingOffhand(&aaGlob.ps))
	{
		return false;
	}

	// autoAimActive/autoMeleeState deliberately NOT checked anymore --
	// confirmed via live diagnostic logging (not just structs.h's own
	// "still not independently confirmed" comment) that these read
	// garbage here: autoMeleeState logged as 2047, impossible for a
	// 3-value enum (OFF/TARGETED/UPDATING) and suspiciously exactly
	// AIM_TARGET_INVALID, meaning this offset is actually landing on a
	// different field (almost certainly autoMeleeTargetEnt); autoAimActive
	// (declared bool) logged as 7, equally impossible for a real bool.
	// Both sit in AimAssistGlobals' tail region, which structs.h's own
	// provenance comment already flagged as unconfirmed (the struct's
	// declared size is 16 bytes short of retail's real, confirmed
	// 3680-byte stride). Treating garbage-but-truthy autoAimActive as "a
	// real auto-aim is active, suppress lock-on" made this function
	// return false unconditionally once initialized -- and neither the
	// real auto-aim nor auto-melee systems are actually wired up in this
	// port anyway, so gating lock-on on either's state serves no purpose
	// here even if the offsets were right.
	return true;
}

void Gamepad::AimAssist_ApplyLockOn(const AimInput* input, AimOutput* output)
{
	assert(input);
	assert(output);
	assert(input->localClientNum >= 0 && input->localClientNum < MAX_GPAD_COUNT);

	auto& aaGlob = aaGlobArray[input->localClientNum];

	const auto prevTargetEnt = aaGlob.lockOnTargetEnt;
	aaGlob.lockOnTargetEnt = AIM_TARGET_INVALID;

	if (!AimAssist_IsLockonActive(input->localClientNum))
	{
		return;
	}

	const auto* weaponDef = BG_GetWeaponDef(static_cast<std::uint32_t>(aaGlob.ps.weapIndex));
	if (weaponDef->requireLockonToFire)
	{
		return;
	}

	const auto deflection = aim_lockon_deflection.get<float>();
	if (deflection > std::fabs(input->pitchAxis) && deflection > std::fabs(input->yawAxis) && deflection > std::fabs(input->rightAxis))
	{
		return;
	}

	if (!aaGlob.ps.weapIndex)
	{
		return;
	}

	const auto aimAssistRange = std::lerp(weaponDef->aimAssistRange, weaponDef->aimAssistRangeAds, aaGlob.adsLerp) * kAimAssistRangeScale;
	const auto screenTarget = AimAssist_GetPrevOrBestTarget(&aaGlob, aimAssistRange, aaGlob.tweakables.lockOnRegionWidth, aaGlob.tweakables.lockOnRegionHeight, prevTargetEnt);

	if (screenTarget && screenTarget->distSqr > 0.0f)
	{
		aaGlob.lockOnTargetEnt = screenTarget->entIndex;
		const auto arcLength = std::sqrt(screenTarget->distSqr) * static_cast<float>(M_PI);

		const auto pitchTurnRate =
			(screenTarget->velocity[0] * aaGlob.viewAxis[2][0] + screenTarget->velocity[1] * aaGlob.viewAxis[2][1] + screenTarget->velocity[2] * aaGlob.viewAxis[2][2]
				- (aaGlob.ps.velocity[0] * aaGlob.viewAxis[2][0] + aaGlob.ps.velocity[1] * aaGlob.viewAxis[2][1] + aaGlob.ps.velocity[2] * aaGlob.viewAxis[2][2]))
			/ arcLength * 180.0f * kLockonPitchStrength;

		const auto yawTurnRate =
			(screenTarget->velocity[0] * aaGlob.viewAxis[1][0] + screenTarget->velocity[1] * aaGlob.viewAxis[1][1] + screenTarget->velocity[2] * aaGlob.viewAxis[1][2]
				- (aaGlob.ps.velocity[0] * aaGlob.viewAxis[1][0] + aaGlob.ps.velocity[1] * aaGlob.viewAxis[1][1] + aaGlob.ps.velocity[2] * aaGlob.viewAxis[1][2]))
			/ arcLength * 180.0f * kLockonYawStrength;

		output->pitch -= pitchTurnRate * input->deltaTime;
		output->yaw += yawTurnRate * input->deltaTime;
	}
}

void Gamepad::AimAssist_CalcAdjustedAxis(const AimInput* input, float* pitchAxis, float* yawAxis)
{
	assert(input);
	assert(pitchAxis);
	assert(yawAxis);

	// input->pitchAxis/yawAxis already come out of NormalizeStick as a
	// linear 0-1 fraction of "how far past the deadzone threshold, toward
	// full deflection, the stick is pulled" (0 right at gpad_stick_deadzone_min,
	// 1 at 1-gpad_stick_deadzone_max) -- see NormalizeStick's own comment.
	// Passing them straight through here (rather than reshaping them
	// through a response-curve graph) is a deliberate choice, not a
	// leftover: look speed should be a straight-line function of stick
	// pull, with no hidden easing/acceleration baked into the axis itself
	// (aim_accel_turnrate_enabled below still provides an explicit,
	// separately-tunable ramp-up if wanted).
	*pitchAxis = input->pitchAxis;
	*yawAxis = input->yawAxis;

	if (aim_scale_view_axis.get<bool>())
	{
		const auto absPitchAxis = std::fabs(*pitchAxis);
		const auto absYawAxis = std::fabs(*yawAxis);

		if (absPitchAxis <= absYawAxis)
		{
			*pitchAxis = (1.0f - (absYawAxis - absPitchAxis)) * *pitchAxis;
		}
		else
		{
			*yawAxis = (1.0f - (absPitchAxis - absYawAxis)) * *yawAxis;
		}
	}
}

bool Gamepad::AimAssist_IsSlowdownActive(const AimAssistPlayerState* ps)
{
	// See the same sv_allowAimAssist note on AimAssist_IsLockonActive above
	// -- aim_slowdown_enabled is the same class of confirmed-fake bare
	// lookup as aim_lockon_enabled was (also absent from the retail
	// binary's strings entirely), so it's dropped here too.
	if (!sv_allowAimAssist.get<bool>() || !gpad_slowdown_enabled.get<bool>())
	{
		return false;
	}

	if (!ps->weapIndex)
	{
		return false;
	}

	const auto* weaponDef = BG_GetWeaponDef(static_cast<std::uint32_t>(ps->weapIndex));
	if (weaponDef->requireLockonToFire)
	{
		return false;
	}

	if (ps->linkFlags & PLF_WEAPONVIEW_ONLY)
	{
		return false;
	}

	if (ps->weaponState >= WEAPON_STUNNED_START && ps->weaponState <= WEAPON_STUNNED_END)
	{
		return false;
	}

	if (ps->eFlags & (EF_VEHICLE_ACTIVE | EF_TURRET_ACTIVE_DUCK | EF_TURRET_ACTIVE_PRONE))
	{
		return false;
	}

	if (!ps->hasAmmo)
	{
		return false;
	}

	return true;
}

void Gamepad::AimAssist_CalcSlowdown(const AimInput* input, float* pitchScale, float* yawScale)
{
	assert(input);
	assert(pitchScale);
	assert(yawScale);
	assert(input->localClientNum >= 0 && input->localClientNum < MAX_GPAD_COUNT);

	auto& aaGlob = aaGlobArray[input->localClientNum];

	*pitchScale = 1.0f;
	*yawScale = 1.0f;

	if (!AimAssist_IsSlowdownActive(&aaGlob.ps))
	{
		return;
	}

	const auto* weaponDef = BG_GetWeaponDef(static_cast<std::uint32_t>(aaGlob.ps.weapIndex));
	const auto aimAssistRange = std::lerp(weaponDef->aimAssistRange, weaponDef->aimAssistRangeAds, aaGlob.adsLerp) * kAimAssistRangeScale;
	const auto screenTarget = AimAssist_GetBestTarget(&aaGlob, aimAssistRange, aaGlob.tweakables.slowdownRegionWidth, aaGlob.tweakables.slowdownRegionHeight);

	if (screenTarget)
	{
		*pitchScale = std::lerp(kSlowdownPitchScale, kSlowdownPitchScaleAds, aaGlob.adsLerp);
		*yawScale = std::lerp(kSlowdownYawScale, kSlowdownYawScaleAds, aaGlob.adsLerp);
	}

	if (AimAssist_IsPlayerUsingOffhand(&aaGlob.ps))
	{
		*pitchScale = 1.0f;
	}
}

void Gamepad::AimAssist_ApplyTurnRates(const AimInput* input, AimOutput* output)
{
	assert(input);
	assert(output);
	assert(input->localClientNum >= 0 && input->localClientNum < MAX_GPAD_COUNT);

	auto& aaGlob = aaGlobArray[input->localClientNum];

	auto slowdownPitchScale = 0.0f;
	auto slowdownYawScale = 0.0f;
	float adjustedPitchAxis;
	float adjustedYawAxis;

	// Confirmed (live diagnostic logging) that autoMeleeState reads
	// garbage at this offset -- see the long comment on the same field in
	// AimAssist_IsLockonActive above. Harmless here specifically (this
	// branch just never triggers, silently skipping melee-lunge axis
	// suppression, since garbage never equals AIM_MELEE_STATE_UPDATING),
	// unlike the hard block it caused there.
	if (aaGlob.autoMeleeState == AIM_MELEE_STATE_UPDATING)
	{
		adjustedPitchAxis = 0.0f;
		adjustedYawAxis = 0.0f;
		slowdownPitchScale = 1.0f;
		slowdownYawScale = 1.0f;
	}
	else
	{
		AimAssist_CalcAdjustedAxis(input, &adjustedPitchAxis, &adjustedYawAxis);
		AimAssist_CalcSlowdown(input, &slowdownPitchScale, &slowdownYawScale);
	}

	const auto sensitivity = input_viewSensitivity.get<float>();

	// Sniper scopes zoom in far more than a red dot/ACOG's ADS FOV change,
	// so the same raw stick deflection would otherwise swing the view
	// across a much wider effective angle while scoped -- scale both ADS
	// endpoints of the lerps below (independently per axis, see
	// aim_sniperScopeAdsScale_pitch/_yaw's own comment in InitDvars) for
	// WEAPCLASS_SNIPER weapons specifically (not the hip-fire rate).
	// weapClass is the same WeaponDef field already ported/used elsewhere
	// in this file (e.g. AimAssist_IsPlayerUsingOffhand's offhandClass
	// check above), so this needs no new symbol.
	const auto* const weaponDef = BG_GetWeaponDef(static_cast<std::uint32_t>(aaGlob.ps.weapIndex));
	const auto isSniperScoped = weaponDef && weaponDef->weapClass == WEAPCLASS_SNIPER;

	auto pitchTurnRateAds = aim_turnrate_pitch_ads.get<float>();
	auto yawTurnRateAds = aim_turnrate_yaw_ads.get<float>();
	if (isSniperScoped)
	{
		pitchTurnRateAds *= aim_sniperScopeAdsScale_pitch.get<float>();
		yawTurnRateAds *= aim_sniperScopeAdsScale_yaw.get<float>();
	}

	auto pitchTurnRate = std::lerp(aim_turnrate_pitch.get<float>(), pitchTurnRateAds, aaGlob.adsLerp);
	pitchTurnRate = slowdownPitchScale * aaGlob.fovTurnRateScale * sensitivity * pitchTurnRate;

	auto yawTurnRate = std::lerp(aim_turnrate_yaw.get<float>(), yawTurnRateAds, aaGlob.adsLerp);
	yawTurnRate = slowdownYawScale * aaGlob.fovTurnRateScale * sensitivity * yawTurnRate;

	if (input->pitchMax > 0 && input->pitchMax < pitchTurnRate)
		pitchTurnRate = input->pitchMax;
	if (input->yawMax > 0 && input->yawMax < yawTurnRate)
		yawTurnRate = input->yawMax;

	const auto pitchSign = adjustedPitchAxis >= 0.0f ? 1.0f : -1.0f;
	const auto yawSign = adjustedYawAxis >= 0.0f ? 1.0f : -1.0f;

	const auto pitchDelta = std::fabs(adjustedPitchAxis) * pitchTurnRate;
	const auto yawDelta = std::fabs(adjustedYawAxis) * yawTurnRate;

	if (!aim_accel_turnrate_enabled.get<bool>())
	{
		aaGlob.pitchDelta = pitchDelta;
		aaGlob.yawDelta = yawDelta;
	}
	else
	{
		const auto accel = aim_accel_turnrate_lerp.get<float>() * sensitivity;
		if (pitchDelta <= aaGlob.pitchDelta)
			aaGlob.pitchDelta = pitchDelta;
		else
			aaGlob.pitchDelta = LinearTrack(pitchDelta, aaGlob.pitchDelta, accel, input->deltaTime);

		if (yawDelta <= aaGlob.yawDelta)
			aaGlob.yawDelta = yawDelta;
		else
			aaGlob.yawDelta = LinearTrack(yawDelta, aaGlob.yawDelta, accel, input->deltaTime);
	}

	output->pitch += aaGlob.pitchDelta * input->deltaTime * pitchSign;
	output->yaw += aaGlob.yawDelta * input->deltaTime * yawSign;
}

Dvar::Var* const* Gamepad::PersistedDvars(size_t& count)
{
	// Every gamepad-related dvar this port registers or looks up (see the
	// static Dvar::Var members declared in gamepad.h, same order). Kept as
	// an array of pointers to those existing members rather than a second,
	// separately-maintained list of names, so this doesn't silently drift
	// out of sync with gamepad.h whenever a dvar is added/removed there.
	static Dvar::Var* const dvars[]
	{
		&gpad_enabled, &gpad_present, &gpad_in_use, &gpad_style,
		&gpad_sticksConfig, &gpad_buttonConfig, &gpad_menu_scroll_delay_first,
		&gpad_menu_scroll_delay_rest, &gpad_rumble, &gpad_rumble_strength,
		&gpad_stick_deadzone_min, &gpad_stick_deadzone_max, &gpad_button_deadzone,
		&gpad_digitalMove, &gpad_digitalMoveDeadzone, &gpad_use_hold_time,
		&gpad_lockon_enabled, &gpad_slowdown_enabled, &input_viewSensitivity,
		&input_invertPitch, &sv_allowAimAssist, &aim_turnrate_pitch,
		&aim_turnrate_pitch_ads, &aim_turnrate_yaw, &aim_turnrate_yaw_ads,
		&aim_sniperScopeAdsScale_pitch, &aim_sniperScopeAdsScale_yaw,
		&aim_accel_turnrate_enabled, &aim_accel_turnrate_lerp,
		&aim_scale_view_axis,
		&cl_bypassMouseInput, &cg_mapLocationSelectionCursorSpeed,
		&aim_slowdown_debug, &aim_lockon_deflection,
		&gpad_locSelSensitivity, &gpad_usePredictedReload,
	};

	count = std::extent_v<decltype(dvars)>;
	return dvars;
}

void Gamepad::SaveDvars()
{
	size_t count = 0;
	auto* const dvars = PersistedDvars(count);
	Dvar::SaveVars("gamepad_config.cfg", dvars, count);
}

void Gamepad::LoadDvars()
{
	size_t count = 0;
	auto* const dvars = PersistedDvars(count);
	Dvar::LoadVars("gamepad_config.cfg", dvars, count);
}

void Gamepad::ExportDvars()
{
	size_t count = 0;
	auto* const dvars = PersistedDvars(count);

	std::ofstream file("controller.txt", std::ios::out | std::ios::trunc);
	if (!file.is_open())
	{
		printf("[gamepad] ExportDvars: failed to open controller.txt\n");
		return;
	}

	for (size_t i = 0; i < count; ++i)
	{
		// The raw dvar_t* (Dvar::Var::get<dvar_t*>(), see dvar.cpp) reads
		// name/type/current generically instead of needing this function to
		// already know each dvar's type up front the way DvarCheckbox/
		// DvarSliderFloat/DvarSliderInt (renderer.cpp) do.
		const auto* const dvar = dvars[i]->get<dvar_t*>();
		if (!dvar || !dvar->name)
		{
			continue;
		}

		file << dvar->name << " ";

		switch (dvar->type)
		{
		case DVAR_TYPE_BOOL:
			file << (dvar->current.enabled ? "true" : "false");
			break;
		case DVAR_TYPE_INT:
		case DVAR_TYPE_ENUM:
			file << dvar->current.integer;
			break;
		case DVAR_TYPE_FLOAT:
			file << dvar->current.value;
			break;
		case DVAR_TYPE_STRING:
			file << "\"" << (dvar->current.string ? dvar->current.string : "") << "\"";
			break;
		default:
			// Colors/float vectors -- none of this port's own gamepad dvars
			// are these types, only listed for completeness.
			file << "(unsupported dvar type " << static_cast<int>(dvar->type) << ")";
			break;
		}

		file << "\n";
	}

	printf("[gamepad] Exported %zu dvars to controller.txt\n", count);
}