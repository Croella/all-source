//=====================================================================================

#include "../../StdAfx.hpp"

//=====================================================================================

namespace iw4
{
	auto_wall_c auto_wall;

	std::float_t auto_wall_c::get_bullet_damage(structures::centity_s* entity, ImVec3 start, ImVec3 end)
	{
		if (functions::get_bullet_range() < mathematics.calculate_distance(end, start) || bullet_hit_riotshield(end, start))
			return 0.0f;

		auto perks = structures::get_cg()->predictedPlayerState.perks;
		auto local_client_num = structures::get_cg()->predictedPlayerState.clientNum;
		auto local_centity = structures::get_centity(local_client_num);
		auto weapon_id = local_centity->nextState.weapon;
		auto weapon_def = functions::BG_GetWeaponDef(weapon_id);
		auto weapon_complete_def = functions::BG_GetWeaponCompleteDef(weapon_id);
		auto weapon_damage = weapon_complete_def->damage;

		structures::bullet_fire_params_s fire_params_entrance, fire_params_exit;

		niggerware::utils::memory::zero(&fire_params_entrance, sizeof(structures::bullet_fire_params_s));
		niggerware::utils::memory::zero(&fire_params_exit, sizeof(structures::bullet_fire_params_s));

		structures::bullet_trace_results_s trace_results_entrance, trace_results_exit;

		niggerware::utils::memory::zero(&trace_results_entrance, sizeof(structures::bullet_trace_results_s));
		niggerware::utils::memory::zero(&trace_results_exit, sizeof(structures::bullet_trace_results_s));

		fire_params_entrance.worldEntNum = world_entity_num;
		fire_params_entrance.ignoreEntIndex = local_client_num;
		fire_params_entrance.damageMultiplier = 1.0f;
		fire_params_entrance.methodOfDeath = functions::BG_WeaponBulletFire_GetMethodOfDeath(perks, weapon_def);

		fire_params_entrance.origStart = start;
		fire_params_entrance.start = start;
		fire_params_entrance.end = end;

		fire_params_entrance.dir = end - start;
		auto trace_length = mathematics.vector_length(fire_params_entrance.dir);
		mathematics.vector_normalize(&fire_params_entrance.dir);

		auto entrance_hit = CG_BulletTrace(&fire_params_entrance, &trace_results_entrance, local_centity, structures::trace_hittype_none);

		if (entrance_hit)
		{
			if (functions::Trace_GetEntityHitId(&trace_results_entrance.trace) == entity->nextState.entityNum)
				return get_remaining_damage(&fire_params_entrance, &trace_results_entrance, weapon_id);

			auto entrance_depth = 0.0f, exit_depth = 0.0f, surface_depth = 0.0f;

			ImVec3 hit_pos, temp;

			for (auto surface_count{ 0 }; entrance_hit && surface_count < 5; ++surface_count)
			{
				entrance_depth = functions::BG_GetSurfacePenetrationDepth(weapon_def, trace_results_entrance.depthSurfaceType) * weapon_damage;

				if (functions::BG_HasPerk(perks, 5))
					entrance_depth *= functions::Dvar_FindVar("perk_bulletPenetrationMultiplier")->current.value;

				if (entrance_depth <= 0.0f)
					return 0.0f;

				hit_pos = trace_results_entrance.hitPos;
				temp = hit_pos - fire_params_entrance.start;

				if (mathematics.vector_length(temp) >= trace_length)
					return get_remaining_damage(&fire_params_entrance, &trace_results_entrance, weapon_id);

				if (!functions::BG_AdvanceTrace(&fire_params_entrance, &trace_results_entrance, 0.13500001f))
					return 0.0f;

				entrance_hit = CG_BulletTrace(&fire_params_entrance, &trace_results_entrance, local_centity, trace_results_entrance.depthSurfaceType);

				fire_params_exit = fire_params_entrance;
				trace_results_exit = trace_results_entrance;

				fire_params_exit.dir = fire_params_entrance.dir * -1.0f;
				fire_params_exit.start = fire_params_entrance.end;
				fire_params_exit.end = (fire_params_exit.dir * 0.0099999998f) + hit_pos;
				trace_results_exit.trace.normal *= -1.0f;

				if (entrance_hit)
					functions::BG_AdvanceTrace(&fire_params_exit, &trace_results_exit, 0.0099999998f);

				auto exit_hit = CG_BulletTrace(&fire_params_exit, &trace_results_exit, local_centity, trace_results_exit.depthSurfaceType);
				auto static_model = (exit_hit && trace_results_exit.trace.allSolid) || (trace_results_entrance.trace.startSolid && trace_results_exit.trace.startSolid);

				if (exit_hit || static_model)
				{
					if (static_model)
						surface_depth = mathematics.calculate_distance(fire_params_exit.end, fire_params_exit.start);
					else
						surface_depth = mathematics.calculate_distance(hit_pos, trace_results_exit.hitPos);

					surface_depth = std::max(surface_depth, 1.0f);

					if (exit_hit)
					{
						exit_depth = functions::BG_GetSurfacePenetrationDepth(weapon_def, trace_results_exit.depthSurfaceType) * weapon_damage;

						if (functions::BG_HasPerk(perks, 5))
							exit_depth *= functions::Dvar_FindVar("perk_bulletPenetrationMultiplier")->current.value;

						entrance_depth = std::min(entrance_depth, exit_depth);

						if (entrance_depth <= 0.0f)
							return 0.0f;
					}

					fire_params_entrance.damageMultiplier -= surface_depth / entrance_depth;

					if (fire_params_entrance.damageMultiplier <= 0.0f)
						return 0.0f;

					if (!static_model)
					{
						auto wall_thickness = trace_results_exit.hitPos - trace_results_entrance.hitPos;

						if (mathematics.dot_product(wall_thickness) > std::powf(functions::Dvar_FindVar("bullet_penetrationMinFxDist")->current.value, 2.0f))
						{
							if (!entrance_hit)
								return get_remaining_damage(&fire_params_entrance, &trace_results_entrance, weapon_id);
						}

						if (functions::Trace_GetEntityHitId(&trace_results_exit.trace) == entity->nextState.entityNum)
							return get_remaining_damage(&fire_params_entrance, &trace_results_entrance, weapon_id);
					}
				}

				else if (!entrance_hit)
					return get_remaining_damage(&fire_params_entrance, &trace_results_entrance, weapon_id);

				if (functions::Trace_GetEntityHitId(&trace_results_entrance.trace) == entity->nextState.entityNum)
					return get_remaining_damage(&fire_params_entrance, &trace_results_entrance, weapon_id);
			}

			return 0.0f;
		}

		return get_remaining_damage(&fire_params_entrance, &trace_results_entrance, weapon_id);
	}
	/*
	//=====================================================================================
	*/
	std::float_t auto_wall_c::trace_bullet(structures::centity_s* entity, ImVec3 start, ImVec3 end)
	{
		if (functions::get_bullet_range() < mathematics.calculate_distance(end, start) || bullet_hit_riotshield(end, start))
			return 0.0f;

		auto perks = structures::get_cg()->predictedPlayerState.perks;
		auto local_client_num = structures::get_cg()->predictedPlayerState.clientNum;
		auto local_centity = structures::get_centity(local_client_num);
		auto weapon_id = local_centity->nextState.weapon;
		auto weapon_def = functions::BG_GetWeaponDef(weapon_id);

		structures::bullet_fire_params_s fire_params;
		niggerware::utils::memory::zero(&fire_params, sizeof(structures::bullet_fire_params_s));

		structures::bullet_trace_results_s trace_results;
		niggerware::utils::memory::zero(&trace_results, sizeof(structures::bullet_trace_results_s));

		fire_params.worldEntNum = world_entity_num;
		fire_params.ignoreEntIndex = local_client_num;
		fire_params.damageMultiplier = 1.0f;
		fire_params.methodOfDeath = functions::BG_WeaponBulletFire_GetMethodOfDeath(perks, weapon_def);

		fire_params.origStart = start;
		fire_params.start = start;
		fire_params.end = end;

		fire_params.dir = end - start;
		mathematics.vector_normalize(&fire_params.dir);

		CG_BulletTrace(&fire_params, &trace_results, local_centity, structures::trace_hittype_none);

		if (functions::Trace_GetEntityHitId(&trace_results.trace) == entity->nextState.entityNum || trace_results.trace.fraction == 1.0f)
			return get_remaining_damage(&fire_params, &trace_results, weapon_id);

		return 0.0f;
	}
	/*
	//=====================================================================================
	*/
	std::float_t auto_wall_c::get_remaining_damage(structures::bullet_fire_params_s* fireparams, structures::bullet_trace_results_s* traceresults, std::uint32_t weapon)
	{
		auto result = 0.0f;

		if (fireparams->damageMultiplier > 0.0f)
		{
			result = std::stcast<std::float_t>(Bullet_GetDamage(traceresults, functions::BG_GetWeaponDef(weapon), fireparams));
			result = functions::G_GetWeaponHitLocationMultiplier(traceresults->trace.partGroup, weapon) * result;
		}

		return result;
	}
	/*
	//=====================================================================================
	*/
	bool auto_wall_c::bullet_hit_riotshield(ImVec3 end, ImVec3 start)
	{
		auto dir = end - start;
		mathematics.vector_normalize(&dir);

		for (auto i{ 0 }; i < max_clients; i++)
		{
			if (target_list.entity_is_valid(i) && functions::entity_has_riotshield(i))
			{
				if (mathematics.ray_intersects_box(start, dir, target_list.entities[i].bounds, target_list.entities[i].orient, mathematics.calculate_distance(end, start)))
				{
					return true;
				}
			}
		}

		return false;
	}
	/*
	//=====================================================================================
	*/
	bool auto_wall_c::CG_BulletTrace(structures::bullet_fire_params_s* fireparams, structures::bullet_trace_results_s* traceresults, structures::centity_s* entity, std::int32_t surfacetype)
	{
		auto result = false;

		__asm
		{
			push surfacetype
			push entity
			mov	esi, traceresults
			mov	eax, fireparams
			call offsets::CG_BulletTrace
			add	esp, 8h
			mov result, al
		}

		return result;
	}
	/*
	//=====================================================================================
	*/
	bool auto_wall_c::CG_ShouldSimulateBulletFire(structures::bullet_fire_params_s* fireparams)
	{
		auto result = false;

		__asm
		{
			mov eax, fireparams
			call offsets::CG_ShouldSimulateBulletFire
			mov result, al
		}

		return result;
	}
	/*
	//=====================================================================================
	*/
	std::int32_t auto_wall_c::Bullet_GetDamage(structures::bullet_trace_results_s* traceresults, structures::weapon_def_s* weapondef, structures::bullet_fire_params_s* fireparams)
	{
		auto result = 0;

		__asm
		{
			push fireparams
			mov esi, weapondef
			mov eax, traceresults
			call offsets::Bullet_GetDamage
			add esp, 4h
			mov result, eax
		}

		return result;
	}
}

//=====================================================================================