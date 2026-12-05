#pragma once

class Gamepad
{
	struct GamePadGlobals
	{
		GpadAxesGlob axes;
		unsigned nextScrollTime;

		// Persistent, per-client exponentially-smoothed axis state -- see
		// SmoothAxis's own comment (gamepad.cpp) for why raw
		// CL_GamepadAxisValue output needs this filter on top of it, for
		// both look (pitch/yaw) and movement (forward/side).
		float smoothedPitchAxis;
		float smoothedYawAxis;
		float smoothedForwardAxis;
		float smoothedSideAxis;

		GamePadGlobals();
	};

public:
	static void InitDvars();

	static Dvar::Var gpad_enabled;
	static Dvar::Var gpad_present;
	static Dvar::Var gpad_in_use;
	// 0=Xbox 360, 1=PS3, 2=Xbox One, 3=PS5 -- selects which
	// runtime_materials-built controller-icon style renders in HUD prompts
	// and the controls menu (see runtime_materials::IconMaterial). Was
	// registered as a bool ("Switch between Xbox and PS HUD") from before
	// this mod's controller-icon feature existed, back when only 2 styles
	// were ever going to be supported -- widened to a 4-way int now that
	// all 4 embedded .iwi styles build at runtime. Already listed in
	// PersistedDvars, so this type change needs no separate save/load
	// wiring; Dvar::LoadVars simply skips/discards a stale bool-formatted
	// "true"/"false" line from an old config on the next load (caught and
	// ignored by its own try/catch around std::stoi) rather than crashing.
	static Dvar::Var gpad_style;
	static Dvar::Var gpad_sticksConfig;
	static Dvar::Var gpad_buttonConfig;
	static Dvar::Var gpad_menu_scroll_delay_first;
	static Dvar::Var gpad_menu_scroll_delay_rest;
	static Dvar::Var gpad_rumble;
	static Dvar::Var gpad_rumble_strength;
	static Dvar::Var gpad_stick_deadzone_min;
	static Dvar::Var gpad_stick_deadzone_max;
	static Dvar::Var gpad_button_deadzone;
	static Dvar::Var gpad_digitalMove;
	static Dvar::Var gpad_digitalMoveDeadzone;
	static Dvar::Var gpad_use_hold_time;
	static Dvar::Var gpad_lockon_enabled;
	static Dvar::Var gpad_slowdown_enabled;
	static Dvar::Var input_viewSensitivity;
	static Dvar::Var input_invertPitch;
	static Dvar::Var sv_allowAimAssist;
	static Dvar::Var aim_turnrate_pitch;
	static Dvar::Var aim_turnrate_pitch_ads;
	static Dvar::Var aim_turnrate_yaw;
	static Dvar::Var aim_turnrate_yaw_ads;
	static Dvar::Var aim_sniperScopeAdsScale_pitch;
	static Dvar::Var aim_sniperScopeAdsScale_yaw;
	static Dvar::Var aim_accel_turnrate_enabled;
	static Dvar::Var aim_accel_turnrate_lerp;
	static Dvar::Var aim_scale_view_axis;
	static Dvar::Var cl_bypassMouseInput;
	static Dvar::Var cg_mapLocationSelectionCursorSpeed;
	static Dvar::Var aim_slowdown_debug;
	static Dvar::Var aim_lockon_deflection;
	static Dvar::Var gpad_locSelSensitivity;
	static Dvar::Var gpad_usePredictedReload;

	// --- Pure logic / lookup helpers -- no engine addresses required ---
	static float LinearTrack(float target, float current, float rate, float deltaTime);
	static bool AimAssist_DoBoundsIntersectCenterBox(const float* clipMins, const float* clipMaxs, float clipHalfWidth, float clipHalfHeight);
	static char ClampChar(int value);
	static bool Key_IsValidGamePadChar(int key);
	static GamepadPhysicalAxis StringToPhysicalAxis(const char* str);
	static GamepadVirtualAxis StringToVirtualAxis(const char* str);
	static GamepadMapping StringToGamePadMapping(const char* str);
	static const char* GetGamePadCommand(const char* command);

	// Reads a virtual axis (post stick-squaring) for a local client from
	// gamePadGlobals -- pure logic, no engine addresses required.
	static float CL_GamepadAxisValue(int localClientNum, GamepadVirtualAxis virtualAxis);

	// Movement-axis translation: reads the virtual axes and writes
	// cmd->forwardmove/rightmove and the aim-assist view-angle update,
	// matching the original's clamped-move-scale math.
	static void CL_GamepadMove(int localClientNum, float frameTimeBase, usercmd_s* cmd);

	// Akimbo/dual-wield trigger fix, ported from
	// simasce_carrera-iw4_controller's XInputManager::GPad_AnalogMove (its
	// PPS_WeapCommon_LastWeaponHand-gated IN_ATTACK/IN_ATTACK2 swap) --
	// polls the physical L_TRIG/R_TRIG state directly via XInput rather
	// than trusting whichever bit the bound console command happened to
	// set, and swaps between CMD_BUTTON_ATTACK and (CMD_BUTTON_ADS |
	// CMD_BUTTON_THROW) accordingly, whenever weapCommon.lastWeaponHand is
	// truthy (confirmed live: nonzero whenever the equipped weapon is
	// akimbo). See the definition's comment in gamepad.cpp for the full
	// decompiled evidence tying this to DEFAULT_COMMANDS' "+speed_throw"
	// bind. Must run AFTER native CreateCmd has already set cmd->buttons
	// for the frame.
	static void ApplyWeaponHandButtonSwap(int localClientNum, usercmd_s* cmd, unsigned long xinputUserIndex = 0);

	// Predicted reload, ported from simasce_carrera-iw4_controller's
	// XInputManager::GPad_AnalogMove (its `gpad_predictedReload`-gated
	// IN_USERELOAD -> IN_USE|IN_RELOAD split). K_BUTTON_X stays bound to
	// "+usereload" regardless of gpad_usePredictedReload (see
	// DEFAULT_COMMANDS in gamepad.cpp) -- while the dvar is on, this
	// splits the single CMD_BUTTON_USE_RELOAD bit CL_CmdButtons set for it
	// into both CMD_BUTTON_ACTIVATE and CMD_BUTTON_RELOAD together, every
	// frame the button is held, so the client's own predicted-reload path
	// (which reads the raw CMD_BUTTON_RELOAD bit, not the combined one)
	// fires immediately instead of waiting on whatever native
	// USE_RELOAD handling would otherwise do with the combined bit alone.
	// Must run AFTER native CreateCmd has already set cmd->buttons for the
	// frame, same as ApplyWeaponHandButtonSwap above.
	static void ApplyPredictedReload(int localClientNum, usercmd_s* cmd);

	// --- Platform input glue -- NOT ported from the original; the engine's
	// own GPad_*/IN_Gamepads* subsystem (see symbols.h) was never compiled
	// into PC retail (it's Xbox-360-only in the leaked source tree), so
	// there's nothing to hook for reading the pad itself. This reads a
	// physical XInput controller directly instead, standing in for that
	// subsystem until DualSense/raw HID support is ported too.

	// Polls XInput controller `xinputUserIndex` and updates
	// gamePadGlobals[localClientNum].axes.axesValues. Returns false (leaving
	// axesValues untouched) if that controller isn't connected.
	static bool UpdateAxesFromXInput(int localClientNum, unsigned long xinputUserIndex = 0);

	// One-time default virtual-axis bindings (left stick = move, right stick
	// = look), standing in for the native binding loader
	// (Gamepad_BindAxis/gpad_sticksConfig), which reads a controller config
	// file this port doesn't have yet.
	static void InitDefaultAxisBindings();

	// One-time setup: binds each default gamepad command via the real
	// console "bind <numeric key code> <command>" command (e.g.
	// "bind 1 \"+gostand\"\n"), using a raw key number instead of a name
	// string. This is deliberate -- see the detailed comment on this
	// function in gamepad.cpp for why binding by name ("bind BUTTON_A ...")
	// and hand-writing CL_KeyEvent's binding-index table both failed. Using
	// the engine's own native "bind" command lets ITS logic resolve and
	// store each command correctly instead of this port guessing at
	// internal table layout. Must run before UpdateButtonsFromXInput has
	// anything for CL_KeyEvent to dispatch to.
	static void InitDefaultButtonBindings();

	// Unbinds every key InitDefaultButtonBindings bound (via the real
	// "unbind <numeric key code>" console command), so the retail process's
	// key bindings are left as they were found if the module gets
	// unhooked/unloaded. Safe to call even if InitDefaultButtonBindings
	// never ran.
	static void RestoreButtonBindings();

	// Polls XInput controller `xinputUserIndex`'s digital buttons and
	// triggers, diffs against last call's state, and fires CL_KeyEvent for
	// each down/up transition using buttonList's GPAD_* -> K_BUTTON_*
	// mapping (a no-op for any button InitDefaultButtonBindings didn't
	// bind). Known gap: this skips CL_GamepadButtonEvent's
	// menu-navigation layer (dpad repeat debounce, devgui toggle,
	// scoreboard input routing) -- gameplay buttons work, gamepad menu
	// navigation doesn't yet.
	static void UpdateButtonsFromXInput(int localClientNum, unsigned long xinputUserIndex = 0);

	// Polls clientActive.snap.ps (see the provenance note on cl_snap_ps in
	// symbols.h) for new predictable events (weapon fire, reload, melee) and
	// damage taken since the last call, and drives XInput rumble motors
	// directly for a short pulse when one is recognized. Unlike the rest of
	// this class's XInput calls this doesn't stand in for a stripped native
	// subsystem -- vibration output has no engine dependency at all, it's a
	// bare OS call -- but the *trigger* data (cl_snap_ps) is unverified by
	// playtesting; see that symbol's comment before trusting this blindly.
	static void UpdateVibration(int localClientNum, unsigned long xinputUserIndex = 0);

	// Zeroes the rumble motors immediately, bypassing UpdateVibration's normal
	// timed decay. Call on shutdown -- once the CreateCmd hook is detached
	// nothing will poll to naturally end an in-progress pulse, which would
	// otherwise leave the controller buzzing until something else resets it.
	static void StopVibration(unsigned long xinputUserIndex = 0);

	// Feeds the left stick's side/forward axes into retail's own real
	// mouseSelectDeltaX/Y accumulator (see symbols.h) for the map/compass
	// cursor used to place airstrikes/killstreaks -- retail's native
	// CreateCmd already calls the real LocationSelectionInput internally
	// every frame (for every player, gamepad or not) to drain that
	// accumulator, so this only supplies input, it never calls
	// LocationSelectionInput itself. MUST be called before the real
	// CreateCmd runs each frame (i.e. before create_cmd_hook.invoke in
	// controller.cpp) -- calling it after would feed a delta that sits
	// unconsumed until next frame, one frame later than intended. Returns
	// whether location selection is currently active (mirroring
	// Key_IsCatcherActive(localClientNum, 8), the same gate retail's own
	// CreateCmd uses), so the caller can skip Gamepad::CL_GamepadMove for
	// the frame -- retail's own CreateCmd likewise suppresses
	// CL_CmdButtons/CL_KeyMove/CL_MouseMove entirely while this is active,
	// since the player is meant to be frozen in place while placing a
	// marker, not still moving/looking around.
	static bool FeedLocationSelectionInput(int localClientNum, float frameTimeBase);

	// Populates aaGlobArray[localClientNum].screenTargets/screenTargetCount
	// from a live scan of g_cgEntities each frame -- the actual missing
	// piece lock-on/slowdown needed (see the long provenance comment above
	// AimAssistGlobals in structs.h: retail's own AimAssist_AddToTargetList
	// cluster was optimized away entirely, so screenTargetCount always read
	// 0 and every screenTargets-dependent branch below was a guaranteed
	// no-op until this). NOT a bit-exact port of the original: it treats
	// every entity's aim-assist hitbox as an upright, axis-aligned box in
	// world space (skipping the original's per-entity AnglesToAxis
	// rotation, whose exact handedness/sign convention isn't verified
	// against this binary), and tracks velocity itself via a simple
	// previous-position diff rather than reading real per-entity velocity
	// data. See gamepad.cpp for the full reasoning. Must be called before
	// AimAssist_ApplyLockOn/CalcSlowdown each frame (CL_GamepadMove does
	// this).
	static void AimAssist_UpdateScreenTargets(int localClientNum, float frameTimeBase);

	// --- Aim assist -- pure logic over AimInput/AimOutput/AimAssistGlobals.
	// See the provenance note above AimAssistGlobals in structs.h: these
	// operate correctly on whatever aaGlobArray/BG_GetWeaponDef end up
	// returning, but neither is wired to real engine state yet.
	static bool AimAssist_IsPlayerUsingOffhand(const AimAssistPlayerState* ps);
	static const AimScreenTarget* AimAssist_GetBestTarget(const AimAssistGlobals* aaGlob, float range, float regionWidth, float regionHeight);
	static const AimScreenTarget* AimAssist_GetTargetFromEntity(const AimAssistGlobals* aaGlob, int entIndex);
	static const AimScreenTarget* AimAssist_GetPrevOrBestTarget(const AimAssistGlobals* aaGlob, float range, float regionWidth, float regionHeight, int prevTargetEnt);
	static bool AimAssist_IsLockonActive(int localClientNum);
	static void AimAssist_ApplyLockOn(const AimInput* input, AimOutput* output);
	static void AimAssist_CalcAdjustedAxis(const AimInput* input, float* pitchAxis, float* yawAxis);
	static bool AimAssist_IsSlowdownActive(const AimAssistPlayerState* ps);
	static void AimAssist_CalcSlowdown(const AimInput* input, float* pitchScale, float* yawScale);
	static void AimAssist_ApplyTurnRates(const AimInput* input, AimOutput* output);
	static void ExportDvars();

	// Real persistence across restarts (see Dvar::SaveVars/LoadVars's own
	// comment for why DVAR_ARCHIVE alone doesn't already do this in this
	// retail build). LoadDvars is meant to be called once, right after
	// InitDvars registers everything; SaveDvars is meant to be called
	// whenever the settings menu (renderer.cpp) reports one of these
	// changed. Both share PersistedDvars' list rather than each keeping
	// their own copy, for the same drift-avoidance reason ExportDvars'
	// own list comment already gives.
	static void SaveDvars();
	static void LoadDvars();

	// NOT ported -- the original called AimAssist_UpdateTweakables(),
	// AimAssist_UpdateAdsLerp(), and AimAssist_ApplyAutoMelee() here, but none
	// of those three were ever declared or defined anywhere in the source
	// project, so this function could not have compiled there either. Left
	// out entirely rather than guessed at.
	// static void AimAssist_UpdateGamePadInput(const AimInput* input, AimOutput* output);

private:
	// The single shared list ExportDvars/SaveDvars/LoadDvars all read from
	// -- see ExportDvars' own comment for why this is a function returning
	// pointers at the existing static Dvar::Var members rather than a
	// second, separately-maintained name list.
	static Dvar::Var* const* PersistedDvars(size_t& count);

	static ButtonToCodeMap_t buttonList[];
	static StickToCodeMap_t analogStickList[4];
	static GamePadStick stickForAxis[GPAD_PHYSAXIS_COUNT];
	static GamepadPhysicalAxis axisSameStick[GPAD_PHYSAXIS_COUNT];
	static const char* physicalAxisNames[GPAD_PHYSAXIS_COUNT];
	static const char* virtualAxisNames[GPAD_VIRTAXIS_COUNT];
	static const char* gamePadMappingTypeNames[GPAD_MAP_COUNT];

	static GamePadGlobals gamePadGlobals[MAX_GPAD_COUNT];

	// The rest of the original Gamepad class (input reading via
	// XInput/DualSense, key binding, engine hooks for
	// MSG_WriteDeltaUsercmdKey/aim-assist/etc.) still needs its target
	// addresses resolved -- and the naked x86 asm trampolines rewritten for
	// x64 (MSVC x64 doesn't support inline asm at all) -- before it can be
	// ported.
};
