//=====================================================================================

#pragma once

#include "../Engine/Engine.hpp"

//=====================================================================================

namespace iw4
{
	class auto_wall_c
	{
	public:

		std::float_t get_bullet_damage(structures::centity_s* entity, ImVec3 start, ImVec3 end);
		std::float_t trace_bullet(structures::centity_s* entity, ImVec3 start, ImVec3 end);
		std::float_t get_remaining_damage(structures::bullet_fire_params_s* fireparams, structures::bullet_trace_results_s* traceresults, std::uint32_t weapon);
		bool bullet_hit_riotshield(ImVec3 end, ImVec3 start);
		bool CG_BulletTrace(structures::bullet_fire_params_s* fireparams, structures::bullet_trace_results_s* traceresults, structures::centity_s* entity, std::int32_t surfacetype);
		bool CG_ShouldSimulateBulletFire(structures::bullet_fire_params_s* fireparams);
		std::int32_t Bullet_GetDamage(structures::bullet_trace_results_s* traceresults, structures::weapon_def_s* weapondef, structures::bullet_fire_params_s* fireparams);
	};

	extern auto_wall_c auto_wall;
}

//=====================================================================================
