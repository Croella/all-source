//=====================================================================================

#include "../../StdAfx.hpp"

//=====================================================================================

namespace iw4
{
	mathematics_c mathematics;

	std::float_t mathematics_c::calculate_fov(ImVec3 end, ImVec3 start, ImVec3 angles)
	{
		auto dir = end - start;
		ImVec3 aim_angles;

		vector_normalize(&dir);
		vector_angles(dir, &aim_angles);

		make_vector(angles, &angles);
		make_vector(aim_angles, &aim_angles);

		auto length = vector_length(angles);
		auto product = dot_product(angles, aim_angles);

		auto result = radians_to_degrees(std::acosf(product / std::powf(length, 2.0f)));

		if (std::isnan(result))
			result = 0.0f;

		return result;
	}
	/*
	//=====================================================================================
	*/
	std::float_t mathematics_c::dot_product(ImVec2 vec)
	{
		return (vec.x * vec.x + vec.y * vec.y);
	}
	/*
	//=====================================================================================
	*/
	std::float_t mathematics_c::dot_product(ImVec2 left, ImVec2 right)
	{
		return (left.x * right.x + left.y * right.y);
	}
	/*
	//=====================================================================================
	*/
	std::float_t mathematics_c::dot_product(ImVec3 vec)
	{
		return (vec.x * vec.x + vec.y * vec.y + vec.z * vec.z);
	}
	/*
	//=====================================================================================
	*/
	std::float_t mathematics_c::dot_product(ImVec3 left, ImVec3 right)
	{
		return (left.x * right.x + left.y * right.y + left.z * right.z);
	}
	/*
	//=====================================================================================
	*/
	std::float_t mathematics_c::vector_length(ImVec2 vec)
	{
		return std::sqrtf(dot_product(vec));
	}
	/*
	//=====================================================================================
	*/
	std::float_t mathematics_c::vector_length(ImVec2 left, ImVec2 right)
	{
		return std::sqrtf(dot_product(left, right));
	}
	/*
	//=====================================================================================
	*/
	std::float_t mathematics_c::vector_length(ImVec3 vec)
	{
		return std::sqrtf(dot_product(vec));
	}
	/*
	//=====================================================================================
	*/
	std::float_t mathematics_c::vector_length(ImVec3 left, ImVec3 right)
	{
		return std::sqrtf(dot_product(left, right));
	}
	/*
	//=====================================================================================
	*/
	std::float_t mathematics_c::calculate_distance(ImVec2 end, ImVec2 start)
	{
		return vector_length(end - start);
	}
	/*
	//=====================================================================================
	*/
	std::float_t mathematics_c::calculate_distance(ImVec3 end, ImVec3 start)
	{
		return vector_length(end - start);
	}
	/*
	//=====================================================================================
	*/
	ImVec3 mathematics_c::angle_to_forward(ImVec3 position, ImVec3 angles, std::float_t distance)
	{
		ImVec3 forward;

		angle_vectors(angles, &forward, nullptr, nullptr);

		return (position + (forward * distance));
	}
	/*
	//=====================================================================================
	*/
	ImVec3 mathematics_c::angle_to_right(ImVec3 position, ImVec3 angles, std::float_t distance)
	{
		ImVec3 right;

		angle_vectors(angles, nullptr, &right, nullptr);

		return (position + (right * distance));
	}
	/*
	//=====================================================================================
	*/
	ImVec3 mathematics_c::angle_to_up(ImVec3 position, ImVec3 angles, std::float_t distance)
	{
		ImVec3 up;

		angle_vectors(angles, nullptr, nullptr, &up);

		return (position + (up * distance));
	}
	/*
	//=====================================================================================
	*/
	ImVec3 mathematics_c::angle_to_axis(ImVec3 position, ImVec3 angles, std::float_t distance)
	{
		ImVec3 forward, right, up;

		angle_vectors(angles, &forward, &right, &up);

		return (position + (forward * distance + right * distance + up * distance));
	}
	/*
	//=====================================================================================
	*/
	void mathematics_c::vector_angles(ImVec3 direction, ImVec3* angles)
	{
		std::float_t temp, yaw, pitch;

		if (direction.x == 0.0f && direction.y == 0.0f)
		{
			yaw = 0.0f;

			if (direction.z > 0.0f)
				pitch = 90.0f;

			else
				pitch = 270.0f;
		}

		else
		{
			yaw = radians_to_degrees(std::atan2f(direction.y, direction.x));

			if (yaw < 0.0f)
				yaw += 360.0f;

			temp = std::sqrtf(direction.x * direction.x + direction.y * direction.y);
			pitch = radians_to_degrees(std::atan2f(direction.z, temp));

			if (pitch < 0.0f)
				pitch += 360.0f;
		}

		angles->x = -pitch;
		angles->y = yaw;
		angles->z = 0.0f;
	}
	/*
	//=====================================================================================
	*/
	void mathematics_c::angle_vectors(ImVec3 angles, ImVec3* forward, ImVec3* right, ImVec3* up)
	{
		std::float_t angle, sin_pitch, sin_yaw, sin_roll, cos_pitch, cos_yaw, cos_roll;

		angle = degrees_to_radians(angles.x);
		sin_pitch = std::sinf(angle);
		cos_pitch = std::cosf(angle);

		angle = degrees_to_radians(angles.y);
		sin_yaw = std::sinf(angle);
		cos_yaw = std::cosf(angle);

		angle = degrees_to_radians(angles.z);
		sin_roll = std::sinf(angle);
		cos_roll = std::cosf(angle);

		if (forward)
		{
			forward->x = cos_pitch * cos_yaw;
			forward->y = cos_pitch * sin_yaw;
			forward->z = -sin_pitch;
		}

		if (right)
		{
			right->x = (-1.0f * sin_roll * sin_pitch * cos_yaw + -1.0f * cos_roll * -sin_yaw);
			right->y = (-1.0f * sin_roll * sin_pitch * sin_yaw + -1.0f * cos_roll * cos_yaw);
			right->z = -1.0f * sin_roll * cos_pitch;
		}

		if (up)
		{
			up->x = (cos_roll * sin_pitch * cos_yaw + -sin_roll * -sin_yaw);
			up->y = (cos_roll * sin_pitch * sin_yaw + -sin_roll * cos_yaw);
			up->z = cos_roll * cos_pitch;
		}
	}
	/*
	//=====================================================================================
	*/
	void mathematics_c::vector_normalize(ImVec3* direction)
	{
		auto length = vector_length(*direction);

		if (length == 0.0f)
		{
			direction->x = 0.0f;
			direction->y = 0.0f;
			direction->z = 1.0f;
		}

		else
		{
			length = 1.0f / length;

			*direction *= length;
		}
	}
	/*
	//=====================================================================================
	*/
	ImVec3 mathematics_c::clamp_angles(ImVec3 angles)
	{
		if (angles.x > 180.0f)
			angles.x -= 360.0f;

		if (angles.x < -180.0f)
			angles.x += 360.0f;

		if (angles.y > 180.0f)
			angles.y -= 360.0f;

		if (angles.y < -180.0f)
			angles.y += 360.0f;

		if (angles.z != 0.0f)
			angles.z = 0.0f;

		return angles;
	}
	/*
	//=====================================================================================
	*/
	char mathematics_c::clamp_move(std::int32_t move)
	{
		if (move < -128)
			move = -128;

		if (move > 127)
			move = 127;

		return move;
	}
	/*
	//=====================================================================================
	*/
	void mathematics_c::calculate_aim_angles(ImVec3 end, ImVec3 start, ImVec3* angles)
	{
		auto dir = end - start;

		vector_normalize(&dir);
		vector_angles(dir, angles);

		*angles = clamp_angles(*angles);
		*angles -= functions::get_view_angles();
		*angles = clamp_angles(*angles);
	}
	/*
	//=====================================================================================
	*/
	void mathematics_c::calculate_anti_aim_angles(ImVec3 end, ImVec3 start, ImVec3* angles)
	{
		auto direction = end - start;

		vector_normalize(&direction);
		vector_angles(direction, angles);

		*angles = clamp_angles(*angles);

		angles->x = configs.anti_aim_shield_pitch_shift.current.value - angles->x;
		angles->y = configs.anti_aim_shield_yaw_shift.current.value + angles->y - 180.0f;

		*angles -= structures::get_cg()->predictedPlayerState.deltaAngles;
		*angles = clamp_angles(*angles);
	}
	/*
	//=====================================================================================
	*/
	void mathematics_c::make_vector(ImVec3 angles, ImVec3* output)
	{
		auto up = degrees_to_radians(angles.x);
		auto right = degrees_to_radians(angles.y);

		output->x = -std::cosf(up) * -std::cosf(right);
		output->y = std::sinf(right) * std::cosf(up);
		output->z = -std::sinf(up);
	}
	/*
	//=====================================================================================
	*/
	void mathematics_c::movement_fix(structures::usercmd_s* usercmd, std::float_t oldyaw, std::float_t newyaw, std::float_t forward, std::float_t right)
	{
		auto delta = degrees_to_radians(oldyaw - newyaw);

		usercmd->forwardMove = clamp_move(std::stcast<std::int32_t>(std::cosf(delta) * forward - std::sinf(delta) * right));
		usercmd->rightMove = clamp_move(std::stcast<std::int32_t>(std::sinf(delta) * forward + std::cosf(delta) * right));
	}
	/*
	//=====================================================================================
	*/
	void mathematics_c::world_to_compass(ImVec3 world, ImVec2 compasspos, std::float_t compasssize, ImVec2* screen)
	{
		auto dir = functions::get_view_origin() - world;

		ImVec3 angles;

		vector_normalize(&dir);
		vector_angles(dir, &angles);

		angles = functions::get_view_angles() - angles;
		angles = clamp_angles(angles);

		auto angle = ((angles.y + 180.0f) / 360.0f - 0.25f) * pi_double;

		screen->x = compasspos.x + (std::cosf(angle) * (compasssize / 2.0f));
		screen->y = compasspos.y + (std::sinf(angle) * (compasssize / 2.0f));
	}
	/*
	//=====================================================================================
	*/
	void mathematics_c::world_to_radar(ImVec3 world, ImVec2 radarpos, std::float_t scale, std::float_t radarsize, std::float_t blipsize, ImVec2* screen)
	{
		ImVec2 delta, location;

		auto angle_cos = std::cosf(degrees_to_radians(functions::get_view_angles().y));
		auto angle_sin = std::sinf(degrees_to_radians(functions::get_view_angles().y));

		delta.x = world.x - functions::get_view_origin().x;
		delta.y = world.y - functions::get_view_origin().y;

		location.x = (delta.y * angle_cos - delta.x * angle_sin) / scale;
		location.y = (delta.x * angle_cos + delta.y * angle_sin) / scale;

		if (location.x < -(radarsize / 2.0f - blipsize / 2.0f - 1.0f))
			location.x = -(radarsize / 2.0f - blipsize / 2.0f - 1.0f);

		else if (location.x > (radarsize / 2.0f - blipsize / 2.0f - 1.0f))
			location.x = (radarsize / 2.0f - blipsize / 2.0f - 1.0f);

		if (location.y < -(radarsize / 2.0f - blipsize / 2.0f - 1.0f))
			location.y = -(radarsize / 2.0f - blipsize / 2.0f - 1.0f);

		else if (location.y > (radarsize / 2.0f - blipsize / 2.0f))
			location.y = (radarsize / 2.0f - blipsize / 2.0f);

		*screen = (location * -1.0f) + radarpos;
	}
	/*
	//=====================================================================================
	*/
	void mathematics_c::setup_box(ImVec3 corners[8], ImVec3 mins, ImVec3 maxs)
	{
		corners[0] = { mins.x, mins.y, mins.z };
		corners[1] = { maxs.x, mins.y, mins.z };
		corners[2] = { mins.x, maxs.y, mins.z };
		corners[3] = { maxs.x, maxs.y, mins.z };
		corners[4] = { mins.x, mins.y, maxs.z };
		corners[5] = { maxs.x, mins.y, maxs.z };
		corners[6] = { mins.x, maxs.y, maxs.z };
		corners[7] = { maxs.x, maxs.y, maxs.z };
	}
	/*
	//=====================================================================================
	*/
	void mathematics_c::get_box_center(ImVec3 corners[8], ImVec3* center)
	{
		ImVec3 min_temp =
		{
			std::numeric_limits<std::float_t>::max(),
			std::numeric_limits<std::float_t>::max(),
			std::numeric_limits<std::float_t>::max()
		}, max_temp =
		{
			-std::numeric_limits<std::float_t>::max(),
			-std::numeric_limits<std::float_t>::max(),
			-std::numeric_limits<std::float_t>::max()
		};


		for (auto i = 0; i < 8; i++)
		{
			if (corners[i].x < min_temp.x)
				min_temp.x = corners[i].x;

			if (corners[i].x > max_temp.x)
				max_temp.x = corners[i].x;

			if (corners[i].y < min_temp.y)
				min_temp.y = corners[i].y;

			if (corners[i].y > max_temp.y)
				max_temp.y = corners[i].y;

			if (corners[i].z < min_temp.z)
				min_temp.z = corners[i].z;

			if (corners[i].z > max_temp.z)
				max_temp.z = corners[i].z;
		}

		*center = (min_temp + max_temp) / 2.0f;
	}
	/*
	//=====================================================================================
	*/
	void mathematics_c::rotate_box(ImVec3 corners[8], structures::bounds_s bounds, structures::orientation_s orient)
	{
		corners[0] = orient.origin + (orient.axis[0] * (bounds.midPoint.x - bounds.halfSize.x) + orient.axis[1] * (bounds.midPoint.y - bounds.halfSize.y) + orient.axis[2] * (bounds.midPoint.z - bounds.halfSize.z));
		corners[1] = orient.origin + (orient.axis[0] * (bounds.midPoint.x + bounds.halfSize.x) + orient.axis[1] * (bounds.midPoint.y - bounds.halfSize.y) + orient.axis[2] * (bounds.midPoint.z - bounds.halfSize.z));
		corners[2] = orient.origin + (orient.axis[0] * (bounds.midPoint.x - bounds.halfSize.x) + orient.axis[1] * (bounds.midPoint.y + bounds.halfSize.y) + orient.axis[2] * (bounds.midPoint.z - bounds.halfSize.z));
		corners[3] = orient.origin + (orient.axis[0] * (bounds.midPoint.x + bounds.halfSize.x) + orient.axis[1] * (bounds.midPoint.y + bounds.halfSize.y) + orient.axis[2] * (bounds.midPoint.z - bounds.halfSize.z));
		corners[4] = orient.origin + (orient.axis[0] * (bounds.midPoint.x - bounds.halfSize.x) + orient.axis[1] * (bounds.midPoint.y - bounds.halfSize.y) + orient.axis[2] * (bounds.midPoint.z + bounds.halfSize.z));
		corners[5] = orient.origin + (orient.axis[0] * (bounds.midPoint.x + bounds.halfSize.x) + orient.axis[1] * (bounds.midPoint.y - bounds.halfSize.y) + orient.axis[2] * (bounds.midPoint.z + bounds.halfSize.z));
		corners[6] = orient.origin + (orient.axis[0] * (bounds.midPoint.x - bounds.halfSize.x) + orient.axis[1] * (bounds.midPoint.y + bounds.halfSize.y) + orient.axis[2] * (bounds.midPoint.z + bounds.halfSize.z));
		corners[7] = orient.origin + (orient.axis[0] * (bounds.midPoint.x + bounds.halfSize.x) + orient.axis[1] * (bounds.midPoint.y + bounds.halfSize.y) + orient.axis[2] * (bounds.midPoint.z + bounds.halfSize.z));
	}
	/*
	//=====================================================================================
	*/
	void mathematics_c::rotate_point_yaw(ImVec3 point, ImVec3 center, std::float_t yaw, ImVec3* output)
	{
		ImVec2 delta;

		auto angle_cos = std::cosf(((-yaw + 180.0f) / 360.0f - 0.25f) * pi_double);
		auto angle_sin = std::sinf(((-yaw + 180.0f) / 360.0f - 0.25f) * pi_double);

		delta.x = point.x - center.x;
		delta.y = point.y - center.y;

		output->x = center.x + angle_sin * delta.x - angle_cos * delta.y;
		output->y = center.y + angle_cos * delta.x + angle_sin * delta.y;
		output->z = point.z;
	}
	/*
	//=====================================================================================
	*/
	bool mathematics_c::ray_intersects_box(ImVec3 start, ImVec3 direction, structures::bounds_s bounds, structures::orientation_s orient, std::float_t distance)
	{
		auto largest_near = 0.0f;
		auto smallest_far = distance;
		auto delta = orient.origin - start;

		auto solve_axis = [&](const std::float_t min, const std::float_t max, const std::float_t del, const std::float_t dir)
		{
			if (std::fabs(dir) > 0.001f)
			{
				auto left_plane = (del + min) / dir;
				auto right_plane = (del + max) / dir;

				if (left_plane > right_plane)
					std::swap(left_plane, right_plane);

				if (right_plane < smallest_far)
					smallest_far = right_plane;

				if (left_plane > largest_near)
					largest_near = left_plane;

				if (smallest_far < largest_near)
					return false;
			}

			else
			{
				if (-del + min > 0.0f || -del + max < 0.0f)
					return false;
			}

			return true;
		};

		auto x = solve_axis(-bounds.halfSize.x, bounds.halfSize.x, dot_product(orient.axis[0], delta), dot_product(orient.axis[0], direction));
		auto y = solve_axis(-bounds.halfSize.y, bounds.halfSize.y, dot_product(orient.axis[1], delta), dot_product(orient.axis[1], direction));
		auto z = solve_axis(-bounds.halfSize.z, bounds.halfSize.z, dot_product(orient.axis[2], delta), dot_product(orient.axis[2], direction));

		return (x && y && z);
	}
	/*
	//=====================================================================================
	*/
	void mathematics_c::predict_pos(structures::centity_s* entity)
	{
		ImVec3 old_pos, new_pos;

		auto result = entity_interpolation(&entity->prevState.pos, structures::get_cg()->snap->serverTime, &old_pos, structures::get_cg()->frameInterpolation);
		entity_interpolation(&entity->nextState.lerp.pos, structures::get_cg()->nextSnap->serverTime, &new_pos, result);

		auto delta_pos = new_pos - old_pos;

		delta_pos.x = std::stcast<std::float_t>(get_sign(delta_pos.x));
		delta_pos.y = std::stcast<std::float_t>(get_sign(delta_pos.y));
		delta_pos.z = std::stcast<std::float_t>(get_sign(delta_pos.z));

		entity->pose.origin += (delta_pos * (structures::get_cg()->frameTime / 1000.0f));
		entity->pose.origin += (delta_pos * (structures::get_client_active()->ping / 1000.0f));
	}
	/*
	//=====================================================================================
	*/
	void mathematics_c::predict_angles(structures::centity_s* entity)
	{
		ImVec3 old_angles, new_angles, delta_angles;

		auto result = entity_interpolation(&entity->prevState.apos, structures::get_cg()->snap->serverTime, &old_angles, structures::get_cg()->frameInterpolation);
		entity_interpolation(&entity->nextState.lerp.apos, structures::get_cg()->nextSnap->serverTime, &new_angles, result);

		delta_angles.x = functions::AngleNormalize180(new_angles.x, old_angles.x);
		delta_angles.y = functions::AngleNormalize180(new_angles.y, old_angles.y);
		delta_angles.z = functions::AngleNormalize180(new_angles.z, old_angles.z);

		delta_angles.x = std::stcast<std::float_t>(get_sign(delta_angles.x));
		delta_angles.y = std::stcast<std::float_t>(get_sign(delta_angles.y));
		delta_angles.z = std::stcast<std::float_t>(get_sign(delta_angles.z));

		entity->pose.angles += (delta_angles * (structures::get_cg()->frameTime / 1000.0f));
		entity->pose.angles += (delta_angles * (structures::get_client_active()->ping / 1000.0f));
	}
	/*
	//=====================================================================================
	*/
	std::float_t mathematics_c::entity_interpolation(structures::trajectory_s* trajectory, std::int32_t time, ImVec3* output, std::float_t scale)
	{
		auto result = 0.0f;

		__asm
		{
			fld scale
			push output
			push time
			push trajectory
			call offsets::BG_EvaluateTrajectory
			add esp, 0xC
			fstp result
		}

		return result;
	}
}

//=====================================================================================