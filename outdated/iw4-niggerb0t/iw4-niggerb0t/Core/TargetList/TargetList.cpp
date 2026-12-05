//=====================================================================================

#include "../../StdAfx.hpp"

//=====================================================================================

namespace iw4
{
	target_list_c target_list;

	void target_list_c::get_information()
	{
		aimbot.aim_state.reset();

		for (auto i{ 0 }; i < max_entities; i++)
		{
			entities[i].reset();

			interpolate_pos(i);

			if (!entity_is_valid(i))
				continue;

			if (!setup_hit_points(i))
				continue;

			if (should_skip_target(i))
				continue;

			scan_target_info(i);

			add_to_aim_target_list(i);
			add_to_anti_aim_target_list(i);
		}

		sort_aim_target_list();
		sort_anti_aim_target_list();

		aimbot.set_aim_state();
	}
	/*
	//=====================================================================================
	*/
	void target_list_c::interpolate_pos(std::int32_t index)
	{
		if (structures::get_cg()->snap && structures::get_cg()->nextSnap)
		{
			functions::CG_InterpolateEntityPosition(structures::get_cg(), structures::get_centity(index));
		}
	}
	/*
	//=====================================================================================
	*/
	bool target_list_c::setup_hit_points(std::int32_t index)
	{
		if (auto dobj_ptr{ functions::Com_GetClientDObj(index) }; dobj_ptr)
		{
			if (structures::get_centity(index)->nextState.entityType == structures::et_player)
			{
				for (auto i{ 0 }; i < structures::bone_max; i++)
				{
					if (!functions::CG_DObjGetWorldTagPos(&structures::get_centity(index)->pose, dobj_ptr, functions::GScr_AllocString(structures::bone_names[i].second), &entities[index].bones[i]))
					{
						return false;
					}
				}

				if (functions::entity_has_riotshield(index) > structures::riotshield_held_none)
				{
					if (!functions::CG_DObjGetWorldTagMatrix(&structures::get_centity(index)->pose, dobj_ptr, functions::GScr_AllocString("tag_riot_shield"), &entities[index].orient))
					{
						return false;
					}

					functions::XModelGetBounds(structures::get_weapon_def(functions::G_GetWeaponIndexForName("riotshield_mp"))->gunXModel[0], &entities[index].bounds);

					entities[index].orient.origin += (entities[index].orient.axis[2] * -2.7f);
					entities[index].bounds.halfSize *= 1.3f;
				}

				if (should_scan_index(index))
				{
					for (auto i{ 0 }; i < structures::bone_max; i++)
					{
						if (bone_list.is_selected(i))
						{
							entities[index].hit_points.push_back(entities[index].bones[i]);
						}
					}
				}

				else
				{
					entities[index].hit_points.push_back(entities[index].bones[configs.aim_bone.current.integer]);
				}

				if (priorities[index].is_multi_pointed)
				{
					auto multi_points = calculate_multi_points(structures::get_centity(index), entities[index].bones, configs.multipoint_divisor.current.value, configs.multipoint_radius.current.value);
					entities[index].hit_points.insert(entities[index].hit_points.end(), multi_points.begin(), multi_points.end());
				}
			} else return false;
		} else return false;

		return true;
	}
	/*
	//=====================================================================================
	*/
	bool target_list_c::should_skip_target(std::int32_t index)
	{
		if (!entity_is_enemy(index))
		{
			return true;
		}

		if (functions::are_we_host())
		{
			if (structures::get_gentity(index)->health < 1 || structures::get_gentity(index)->flags & 0x1)
			{
				return true;
			}
		}

		if (index < max_clients)
		{
			if (priorities[index].is_ignored)
			{
				return true;
			}
		}

		return false;
	}
	/*
	//=====================================================================================
	*/
	void target_list_c::scan_target_info(std::int32_t index)
	{
		entities[index].trace_success = trace_entity(structures::get_centity(index), configs.auto_wall.current.enabled, entities[index].hit_points, &entities[index].hit_location, &entities[index].damage);
		entities[index].distance = mathematics.calculate_distance(entities[index].hit_location, functions::get_view_origin());
		entities[index].fov = mathematics.calculate_fov(entities[index].hit_location, functions::get_view_origin(), functions::get_view_angles());
	}
	/*
	//=====================================================================================
	*/
	void target_list_c::add_to_aim_target_list(std::int32_t index)
	{
		aim_target_info_s aim_target_info;

		if (entities[index].trace_success && entities[index].fov <= configs.aim_angle.current.value)
		{
			if (index < max_clients)
			{
				aim_target_info.is_priority = priorities[index].is_prioritized;
			}

			aim_target_info.index = index;

			aim_target_info.distance = entities[index].distance;
			aim_target_info.damage = entities[index].damage;
			aim_target_info.fov = entities[index].fov;

			aim_target_list.push_back(aim_target_info);
		}
	}
	/*
	//=====================================================================================
	*/
	void target_list_c::add_to_anti_aim_target_list(std::int32_t index)
	{
		anti_aim_target_info_s anti_aim_target_info;

		if (index < max_clients)
		{
			if (priorities[index].is_prioritized && !priorities[index].is_ignored)
			{
				anti_aim_target_info.index = index;

				anti_aim_target_info.distance = entities[index].distance;
				anti_aim_target_info.damage = entities[index].damage;
				anti_aim_target_info.fov = entities[index].fov;

				anti_aim_target_list.push_back(anti_aim_target_info);
			}
		}
	}
	/*
	//=====================================================================================
	*/
	void target_list_c::sort_aim_target_list()
	{
		if (!aim_target_list.empty())
		{
			if (configs.sort_algorithm_targets.current.integer == configs_c::sort_algorithm_distance)
			{
				std::stable_sort(aim_target_list.begin(), aim_target_list.end(), [&](const aim_target_info_s& a, const aim_target_info_s& b) { return a.distance < b.distance; });

				if (auto aim_target{ std::find_if(aim_target_list.begin(), aim_target_list.end(), [&](const aim_target_info_s& targetinfo)
				{
					return targetinfo.is_priority;
				}) }; aim_target != aim_target_list.end())
				{
					aimbot.aim_state.aim_target_num = aim_target->index;
				}
				else
				{
					aimbot.aim_state.aim_target_num = aim_target_list.front().index;
				}
			}

			else if (configs.sort_algorithm_targets.current.integer == configs_c::sort_algorithm_damage)
			{
				std::stable_sort(aim_target_list.begin(), aim_target_list.end(), [&](const aim_target_info_s& a, const aim_target_info_s& b) { return a.damage > b.damage; });

				if (auto aim_target{ std::find_if(aim_target_list.begin(), aim_target_list.end(), [&](const aim_target_info_s& targetinfo)
				{
					return targetinfo.is_priority;
				}) }; aim_target != aim_target_list.end())
				{
					aimbot.aim_state.aim_target_num = aim_target->index;
				}
				else
				{
					aimbot.aim_state.aim_target_num = aim_target_list.front().index;
				}
			}

			else if (configs.sort_algorithm_targets.current.integer == configs_c::sort_algorithm_fov)
			{
				std::stable_sort(aim_target_list.begin(), aim_target_list.end(), [&](const aim_target_info_s& a, const aim_target_info_s& b) { return a.fov < b.fov; });

				if (auto aim_target{ std::find_if(aim_target_list.begin(), aim_target_list.end(), [&](const aim_target_info_s& targetinfo)
				{
					return targetinfo.is_priority;
				}) }; aim_target != aim_target_list.end())
				{
					aimbot.aim_state.aim_target_num = aim_target->index;
				}
				else
				{
					aimbot.aim_state.aim_target_num = aim_target_list.front().index;
				}
			}

			aim_target_list.clear();
		}
	}
	/*
	//=====================================================================================
	*/
	void target_list_c::sort_anti_aim_target_list()
	{
		if (!anti_aim_target_list.empty())
		{
			if (configs.sort_algorithm_targets.current.integer == configs_c::sort_algorithm_distance)
			{
				std::stable_sort(anti_aim_target_list.begin(), anti_aim_target_list.end(), [&](const anti_aim_target_info_s& a, const anti_aim_target_info_s& b) { return a.distance < b.distance; });

				aimbot.aim_state.anti_aim_target_num = anti_aim_target_list.front().index;
			}

			else if (configs.sort_algorithm_targets.current.integer == configs_c::sort_algorithm_damage)
			{
				std::stable_sort(anti_aim_target_list.begin(), anti_aim_target_list.end(), [&](const anti_aim_target_info_s& a, const anti_aim_target_info_s& b) { return a.damage > b.damage; });

				aimbot.aim_state.anti_aim_target_num = anti_aim_target_list.front().index;
			}

			else if (configs.sort_algorithm_targets.current.integer == configs_c::sort_algorithm_fov)
			{
				std::stable_sort(anti_aim_target_list.begin(), anti_aim_target_list.end(), [&](const anti_aim_target_info_s& a, const anti_aim_target_info_s& b) { return a.fov < b.fov; });

				aimbot.aim_state.anti_aim_target_num = anti_aim_target_list.front().index;
			}

			anti_aim_target_list.clear();
		}
	}
	/*
	//=====================================================================================
	*/
	bool target_list_c::entity_is_valid(std::int32_t index)
	{
		return ((index != structures::get_cg()->predictedPlayerState.clientNum) && (structures::get_centity(index)->flags & 1) && !(structures::get_centity(index)->nextState.lerp.entityFlags & entity_flag_dead));
	}
	/*
	//=====================================================================================
	*/
	bool target_list_c::entity_is_visible(std::int32_t index)
	{
		return trace_entity_internal(structures::get_centity(index), false, entities[index].bones[structures::bone_helmet]);
	}
	/*
	//=====================================================================================
	*/
	bool target_list_c::entity_is_enemy(std::int32_t index)
	{
		auto a_index = structures::get_cg()->predictedPlayerState.clientNum;
		auto b_index = structures::get_centity(index)->nextState.entityType == structures::et_player ? index : structures::get_centity(index)->nextState.otherNum;

		auto a_team = structures::get_client_info(a_index)->team;
		auto b_team = structures::get_client_info(b_index)->team;

		auto is_team_based = a_team != structures::team_free && b_team != structures::team_free;

		if (is_team_based)
		{
			if (a_team == b_team)
			{
				return configs.team_killer.current.enabled;
			}
		}

		else
		{
			if (a_index == b_index)
			{
				return configs.team_killer.current.enabled;
			}
		}

		return !configs.team_killer.current.enabled;
	}
	/*
	//=====================================================================================
	*/
	bool target_list_c::entities_are_enemies(std::int32_t a, std::int32_t b)
	{
		auto a_index = structures::get_centity(a)->nextState.entityType == structures::et_player ? a : structures::get_centity(a)->nextState.otherNum;
		auto b_index = structures::get_centity(b)->nextState.entityType == structures::et_player ? b : structures::get_centity(b)->nextState.otherNum;

		auto a_team = structures::get_client_info(a_index)->team;
		auto b_team = structures::get_client_info(b_index)->team;

		auto is_team_based = a_team != structures::team_free && b_team != structures::team_free;

		if (is_team_based)
		{
			if (a_team == b_team)
			{
				return configs.team_killer.current.enabled;
			}
		}

		else
		{
			if (a_index == b_index)
			{
				return configs.team_killer.current.enabled;
			}
		}

		return !configs.team_killer.current.enabled;
	}
	/*
	//=====================================================================================
	*/
	std::float_t target_list_c::trace_entity_internal(structures::centity_s* entity, bool autowall, ImVec3 position)
	{
		if (autowall)
		{
			return auto_wall.get_bullet_damage(entity, functions::get_view_origin(), position);
		}

		else
		{
			return auto_wall.trace_bullet(entity, functions::get_view_origin(), position);
		}
	}
	/*
	//=====================================================================================
	*/
	bool target_list_c::trace_entity(structures::centity_s* entity, bool autowall, std::vector<ImVec3> hitpoints, ImVec3* position, std::float_t* damage)
	{
		damage_info_s damage_info;
		std::vector<damage_info_s> targets;
		std::vector<std::future<std::float_t>> futures;

		if (configs.multi_threading.current.enabled)
		{
			for (auto i{ 0u }; i < hitpoints.size(); i++)
			{
				futures.push_back(std::async(&target_list_c::trace_entity_internal, this, entity, autowall, hitpoints[i]));
			}

			for (auto i{ 0u }; i < hitpoints.size(); i++)
			{
				if ((damage_info.damage = futures[i].get()) > configs.min_damage.current.value)
				{
					damage_info.pos = hitpoints[i];
					damage_info.distance = mathematics.calculate_distance(hitpoints[i], functions::get_view_origin());
					damage_info.fov = mathematics.calculate_fov(hitpoints[i], functions::get_view_origin(), functions::get_view_angles());

					targets.push_back(damage_info);
				}
			}

			futures.clear();
		}

		else
		{
			for (auto i{ 0u }; i < hitpoints.size(); i++)
			{
				if ((damage_info.damage = trace_entity_internal(entity, autowall, hitpoints[i])) > configs.min_damage.current.value)
				{
					damage_info.pos = hitpoints[i];
					damage_info.distance = mathematics.calculate_distance(hitpoints[i], functions::get_view_origin());
					damage_info.fov = mathematics.calculate_fov(hitpoints[i], functions::get_view_origin(), functions::get_view_angles());

					targets.push_back(damage_info);
				}
			}
		}

		if (!targets.empty())
		{
			if (configs.sort_algorithm_bones.current.integer == configs_c::sort_algorithm_distance)
			{
				std::stable_sort(targets.begin(), targets.end(), [&](const damage_info_s& a, const damage_info_s& b) { return a.distance < b.distance; });

				if (damage) *damage = targets.front().damage;
				if (position) *position = targets.front().pos;
			}

			if (configs.sort_algorithm_bones.current.integer == configs_c::sort_algorithm_damage)
			{
				std::stable_sort(targets.begin(), targets.end(), [&](const damage_info_s& a, const damage_info_s& b) { return a.damage > b.damage; });

				if (damage) *damage = targets.front().damage;
				if (position) *position = targets.front().pos;
			}

			if (configs.sort_algorithm_bones.current.integer == configs_c::sort_algorithm_fov)
			{
				std::stable_sort(targets.begin(), targets.end(), [&](const damage_info_s& a, const damage_info_s& b) { return a.fov < b.fov; });

				if (damage) *damage = targets.front().damage;
				if (position) *position = targets.front().pos;
			}

			targets.clear();

			return true;
		}

		return false;
	}
	/*
	//=====================================================================================
	*/
	std::vector<ImVec3> target_list_c::calculate_multi_points(structures::centity_s* entity, ImVec3 bones3d[structures::bone_max], std::float_t divisor, std::float_t radius)
	{
		std::vector<ImVec3> multi_points;

		multi_points.clear();

		auto calculate_inner_points = [&](const ImVec3 a, const ImVec3 b, const std::float_t c)
		{
			std::vector<ImVec3> inner_points;

			inner_points.clear();

			for (auto i = 0.0f; i <= c; i++)
			{
				auto inner_point = b + ((a - b) / c * i);
				inner_points.push_back(inner_point);
			}

			return inner_points;
		};

		auto calculate_outer_points = [&](const std::vector<ImVec3> a, const std::float_t b)
		{
			std::vector<ImVec3> outer_points;

			outer_points.clear();

			for (auto& inner_point : a)
			{
				ImVec3 front_point(inner_point.x + b, inner_point.y, inner_point.z);
				ImVec3 back_point(inner_point.x - b, inner_point.y, inner_point.z);

				ImVec3 left_point(inner_point.x, inner_point.y + b, inner_point.z);
				ImVec3 right_point(inner_point.x, inner_point.y - b, inner_point.z);

				mathematics.rotate_point_yaw(front_point, inner_point, entity->pose.angles.y, &front_point);
				mathematics.rotate_point_yaw(back_point, inner_point, entity->pose.angles.y, &back_point);

				mathematics.rotate_point_yaw(left_point, inner_point, entity->pose.angles.y, &left_point);
				mathematics.rotate_point_yaw(right_point, inner_point, entity->pose.angles.y, &right_point);

				outer_points.push_back(front_point);
				outer_points.push_back(back_point);

				outer_points.push_back(left_point);
				outer_points.push_back(right_point);
			}

			return outer_points;
		};

		auto upper_left_leg_inner = calculate_inner_points(bones3d[structures::bone_left_hip], bones3d[structures::bone_left_knee], divisor);
		auto upper_right_leg_inner = calculate_inner_points(bones3d[structures::bone_right_hip], bones3d[structures::bone_right_knee], divisor);

		auto lower_left_leg_inner = calculate_inner_points(bones3d[structures::bone_left_knee], bones3d[structures::bone_left_ankle], divisor);
		auto lower_right_leg_inner = calculate_inner_points(bones3d[structures::bone_right_knee], bones3d[structures::bone_right_ankle], divisor);

		auto left_foot_inner = calculate_inner_points(bones3d[structures::bone_left_ankle], bones3d[structures::bone_left_ball], divisor);
		auto right_foot_inner = calculate_inner_points(bones3d[structures::bone_right_ankle], bones3d[structures::bone_right_ball], divisor);

		auto upper_left_leg_outer = calculate_outer_points(upper_left_leg_inner, radius);
		auto upper_right_leg_outer = calculate_outer_points(upper_right_leg_inner, radius);

		auto lower_left_leg_outer = calculate_outer_points(lower_left_leg_inner, radius);
		auto lower_right_leg_outer = calculate_outer_points(lower_right_leg_inner, radius);

		auto left_foot_outer = calculate_outer_points(left_foot_inner, radius);
		auto right_foot_outer = calculate_outer_points(right_foot_inner, radius);

		multi_points.insert(multi_points.end(), upper_left_leg_inner.begin(), upper_left_leg_inner.end());
		multi_points.insert(multi_points.end(), upper_right_leg_inner.begin(), upper_right_leg_inner.end());

		multi_points.insert(multi_points.end(), lower_left_leg_inner.begin(), lower_left_leg_inner.end());
		multi_points.insert(multi_points.end(), lower_right_leg_inner.begin(), lower_right_leg_inner.end());

		multi_points.insert(multi_points.end(), left_foot_inner.begin(), left_foot_inner.end());
		multi_points.insert(multi_points.end(), right_foot_inner.begin(), right_foot_inner.end());

		multi_points.insert(multi_points.end(), upper_left_leg_outer.begin(), upper_left_leg_outer.end());
		multi_points.insert(multi_points.end(), upper_right_leg_outer.begin(), upper_right_leg_outer.end());

		multi_points.insert(multi_points.end(), lower_left_leg_outer.begin(), lower_left_leg_outer.end());
		multi_points.insert(multi_points.end(), lower_right_leg_outer.begin(), lower_right_leg_outer.end());

		multi_points.insert(multi_points.end(), left_foot_outer.begin(), left_foot_outer.end());
		multi_points.insert(multi_points.end(), right_foot_outer.begin(), right_foot_outer.end());

		return multi_points;
	}
	/*
	//=====================================================================================
	*/
	bool target_list_c::should_scan_index(std::int32_t index)
	{
		switch (configs.bones_inclusion.current.integer)
		{
		case configs_c::bone_scan_priorities_only:
			return priorities[index].is_prioritized;

		case configs_c::bone_scan_riotshielders_only:
			return (functions::entity_has_riotshield(index) > structures::riotshield_held_none);

		case configs_c::bone_scan_priorities_and_riotshielders:
			return (priorities[index].is_prioritized || (functions::entity_has_riotshield(index) > structures::riotshield_held_none));

		case configs_c::bone_scan_everyone:
			return true;

		default:
			return false;
		}
	}
	/*
	//=====================================================================================
	*/
	void target_list_c::draw_tab_header()
	{
		if (ImGui::CollapsingHeader("Bone Selection"))
		{
			ImGui::PushItemWidth(ImGui::GetContentRegionAvailWidth());

			ImGui::Combo("##inclusion", &configs.bones_inclusion.current.integer, niggerware::utils::string::concatenate(configs.bones_inclusion.items).c_str());
			if (ImGui::ListBoxHeader("##selection", structures::bone_max, 10))
			{
				bone_list.get_bone_selection();

				ImGui::ListBoxFooter();
			}

			ImGui::PopItemWidth();
		}
	}
}

//=====================================================================================