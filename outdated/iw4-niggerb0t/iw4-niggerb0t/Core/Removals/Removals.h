//=====================================================================================

#pragma once

#include "../Engine/Engine.hpp"

//=====================================================================================

namespace iw4
{
	constexpr auto damage_deflect_time = 100.0f;
	constexpr auto damage_return_time = 400.0f;

	void BG_CalculateViewMovement_Angles_Idle_h();
	typedef decltype(BG_CalculateViewMovement_Angles_Idle_h)* BG_CalculateViewMovement_Angles_Idle_t;
	extern BG_CalculateViewMovement_Angles_Idle_t BG_CalculateViewMovement_Angles_Idle_o;

	void BG_CalculateViewMovement_Angles_Bob_h();
	typedef decltype(BG_CalculateViewMovement_Angles_Bob_h)* BG_CalculateViewMovement_Angles_Bob_t;
	extern BG_CalculateViewMovement_Angles_Bob_t BG_CalculateViewMovement_Angles_Bob_o;

	void BG_CalculateViewMovement_Angles_AdsBob_h();
	typedef decltype(BG_CalculateViewMovement_Angles_AdsBob_h)* BG_CalculateViewMovement_Angles_AdsBob_t;
	extern BG_CalculateViewMovement_Angles_AdsBob_t BG_CalculateViewMovement_Angles_AdsBob_o;

	class removals_c
	{
	public:

		removals_c();
		~removals_c();

		void no_recoil_visual();
		void no_recoil_real();
		void no_flinch_visual(structures::player_state_s* playerstate);
		void no_flinch_real();
		void no_spread(structures::usercmd_s* usercmd, bool akimbo);
		void no_bob();
		void no_flash();
		void quick_reload();
		void get_spread_angles(bool akimbo, std::int32_t servertime, std::float_t spread, ImVec3* angles);
		void bullet_end_pos(std::int32_t* seed, std::float_t spread, ImVec3 start, ImVec3* end, ImVec3* direction, ImVec3 forward, ImVec3 right, ImVec3 up, std::float_t range);
		void bullet_random_dir(std::int32_t* seed, std::float_t* right, std::float_t* up);
		std::int32_t transform_seed(bool akimbo, std::int32_t servertime);
		std::float_t get_weapon_spread();
		void first_bullet_fix();

	private:

		structures::shellshock_parms_s shellshock_backup[max_shellshock];
	};

	extern removals_c removals;
}

//=====================================================================================