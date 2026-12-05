//=====================================================================================

#include "../../StdAfx.hpp"

//=====================================================================================

namespace iw4
{
	drawing_c drawing;

	void drawing_c::draw_border(ImVec2 position, ImVec2 dimentions, bool fill, ImVec4 col)
	{
		if (fill)
		{
			ImGui::GetWindowDrawList()->AddRectFilled(position, position + dimentions, ImGui::GetColorU32({ col.x, col.y, col.z, col.w * 0.25f }));
		}

		ImGui::GetWindowDrawList()->AddRectFilled({ position.x, position.y }, { position.x + dimentions.x, position.y + 1.0f }, ImGui::GetColorU32(col));
		ImGui::GetWindowDrawList()->AddRectFilled({ position.x, position.y }, { position.x + 1.0f, position.y + dimentions.y }, ImGui::GetColorU32(col));

		ImGui::GetWindowDrawList()->AddRectFilled({ position.x + dimentions.x - 1.0f, position.y }, { position.x + dimentions.x, position.y + dimentions.y }, ImGui::GetColorU32(col));
		ImGui::GetWindowDrawList()->AddRectFilled({ position.x, position.y + dimentions.y - 1.0f }, { position.x + dimentions.x, position.y + dimentions.y }, ImGui::GetColorU32(col));
	}
	/*
	//=====================================================================================
	*/
	void drawing_c::draw_border(ImVec2 corners2d[8], ImVec4 col)
	{
		draw_line(corners2d[0], corners2d[1], col);
		draw_line(corners2d[0], corners2d[2], col);
		draw_line(corners2d[0], corners2d[4], col);
		draw_line(corners2d[1], corners2d[3], col);
		draw_line(corners2d[1], corners2d[5], col);
		draw_line(corners2d[2], corners2d[3], col);
		draw_line(corners2d[2], corners2d[6], col);
		draw_line(corners2d[3], corners2d[7], col);
		draw_line(corners2d[4], corners2d[5], col);
		draw_line(corners2d[4], corners2d[6], col);
		draw_line(corners2d[6], corners2d[7], col);
		draw_line(corners2d[5], corners2d[7], col);
	}
	/*
	//=====================================================================================
	*/
	void drawing_c::draw_corners(ImVec2 position, ImVec2 dimentions, std::float_t length, bool fill, ImVec4 col)
	{
		if (fill)
		{
			ImGui::GetWindowDrawList()->AddRectFilled(position, position + dimentions, ImGui::GetColorU32({ col.x, col.y, col.z, col.w * 0.25f }));
		}

		ImGui::GetWindowDrawList()->AddRectFilled({ position.x, position.y }, { position.x + dimentions.x / length + 1.0f, position.y + 1.0f }, ImGui::GetColorU32(col));
		ImGui::GetWindowDrawList()->AddRectFilled({ position.x, position.y }, { position.x + 1.0f, position.y + dimentions.y / length + 1.0f }, ImGui::GetColorU32(col));

		ImGui::GetWindowDrawList()->AddRectFilled({ position.x + dimentions.x - dimentions.x / length, position.y }, { position.x + dimentions.x, position.y + 1.0f }, ImGui::GetColorU32(col));
		ImGui::GetWindowDrawList()->AddRectFilled({ position.x + dimentions.x - 1.0f, position.y }, { position.x + dimentions.x, position.y + dimentions.y / length + 1.0f }, ImGui::GetColorU32(col));

		ImGui::GetWindowDrawList()->AddRectFilled({ position.x, position.y + dimentions.y - 1.0f }, { position.x + dimentions.x / length + 1.0f, position.y + dimentions.y }, ImGui::GetColorU32(col));
		ImGui::GetWindowDrawList()->AddRectFilled({ position.x, position.y + dimentions.y - dimentions.y / length }, { position.x + 1.0f, position.y + dimentions.y }, ImGui::GetColorU32(col));

		ImGui::GetWindowDrawList()->AddRectFilled({ position.x + dimentions.x - dimentions.x / length, position.y + dimentions.y - 1.0f }, { position.x + dimentions.x, position.y + dimentions.y }, ImGui::GetColorU32(col));
		ImGui::GetWindowDrawList()->AddRectFilled({ position.x + dimentions.x - 1.0f, position.y + dimentions.y - dimentions.y / length }, { position.x + dimentions.x, position.y + dimentions.y }, ImGui::GetColorU32(col));
	}
	/*
	//=====================================================================================
	*/
	void drawing_c::draw_corners(ImVec2 corners2d[8], std::float_t length, ImVec4 col)
	{
		ImVec2 mid_points[12][2];

		auto calculate_mid_points = [&](const ImVec2 a, const ImVec2 b, ImVec2* c, ImVec2* d, const std::float_t e)
		{
			c->x = b.x + (a.x - b.x) / e * (e - 1.0f);
			c->y = b.y + (a.y - b.y) / e * (e - 1.0f);

			d->x = b.x + (a.x - b.x) / e;
			d->y = b.y + (a.y - b.y) / e;
		};

		calculate_mid_points(corners2d[0], corners2d[1], &mid_points[0][0], &mid_points[0][1], length);
		calculate_mid_points(corners2d[0], corners2d[2], &mid_points[1][0], &mid_points[1][1], length);
		calculate_mid_points(corners2d[0], corners2d[4], &mid_points[2][0], &mid_points[2][1], length);
		calculate_mid_points(corners2d[1], corners2d[3], &mid_points[3][0], &mid_points[3][1], length);
		calculate_mid_points(corners2d[1], corners2d[5], &mid_points[4][0], &mid_points[4][1], length);
		calculate_mid_points(corners2d[2], corners2d[3], &mid_points[5][0], &mid_points[5][1], length);
		calculate_mid_points(corners2d[2], corners2d[6], &mid_points[6][0], &mid_points[6][1], length);
		calculate_mid_points(corners2d[3], corners2d[7], &mid_points[7][0], &mid_points[7][1], length);
		calculate_mid_points(corners2d[4], corners2d[5], &mid_points[8][0], &mid_points[8][1], length);
		calculate_mid_points(corners2d[4], corners2d[6], &mid_points[9][0], &mid_points[9][1], length);
		calculate_mid_points(corners2d[6], corners2d[7], &mid_points[10][0], &mid_points[10][1], length);
		calculate_mid_points(corners2d[5], corners2d[7], &mid_points[11][0], &mid_points[11][1], length);

		draw_line(corners2d[0], mid_points[0][0], col);
		draw_line(corners2d[0], mid_points[1][0], col);
		draw_line(corners2d[0], mid_points[2][0], col);
		draw_line(corners2d[1], mid_points[3][0], col);
		draw_line(corners2d[1], mid_points[4][0], col);
		draw_line(corners2d[2], mid_points[5][0], col);
		draw_line(corners2d[2], mid_points[6][0], col);
		draw_line(corners2d[3], mid_points[7][0], col);
		draw_line(corners2d[4], mid_points[8][0], col);
		draw_line(corners2d[4], mid_points[9][0], col);
		draw_line(corners2d[6], mid_points[10][0], col);
		draw_line(corners2d[5], mid_points[11][0], col);

		draw_line(corners2d[1], mid_points[0][1], col);
		draw_line(corners2d[2], mid_points[1][1], col);
		draw_line(corners2d[4], mid_points[2][1], col);
		draw_line(corners2d[3], mid_points[3][1], col);
		draw_line(corners2d[5], mid_points[4][1], col);
		draw_line(corners2d[3], mid_points[5][1], col);
		draw_line(corners2d[6], mid_points[6][1], col);
		draw_line(corners2d[7], mid_points[7][1], col);
		draw_line(corners2d[5], mid_points[8][1], col);
		draw_line(corners2d[6], mid_points[9][1], col);
		draw_line(corners2d[7], mid_points[10][1], col);
		draw_line(corners2d[7], mid_points[11][1], col);
	}
	/*
	//=====================================================================================
	*/
	void drawing_c::draw_bones(ImVec2 bones2d[structures::bone_max], ImVec4 col)
	{
		auto center = (bones2d[structures::bone_helmet] + bones2d[structures::bone_head]) / 2.0f;
		auto diameter = mathematics.calculate_distance(bones2d[structures::bone_helmet], bones2d[structures::bone_head]);

		ImGui::GetWindowDrawList()->AddCircle(center, diameter / 2.0f, ImGui::GetColorU32(col), std::stcast<std::int32_t>(diameter));

		draw_line
		(
			bones2d[structures::bone_head],
			bones2d[structures::bone_neck],
			col
		);

		draw_line
		(
			bones2d[structures::bone_neck],
			bones2d[structures::bone_left_shoulder],
			col
		);

		draw_line
		(
			bones2d[structures::bone_left_shoulder],
			bones2d[structures::bone_left_elbow],
			col
		);

		draw_line
		(
			bones2d[structures::bone_left_elbow],
			bones2d[structures::bone_left_wrist],
			col
		);

		draw_line
		(
			bones2d[structures::bone_neck],
			bones2d[structures::bone_right_shoulder],
			col
		);

		draw_line
		(
			bones2d[structures::bone_right_shoulder],
			bones2d[structures::bone_right_elbow],
			col
		);

		draw_line
		(
			bones2d[structures::bone_right_elbow],
			bones2d[structures::bone_right_wrist],
			col
		);

		draw_line
		(
			bones2d[structures::bone_neck],
			bones2d[structures::bone_upper_spine],
			col
		);

		draw_line
		(
			bones2d[structures::bone_upper_spine],
			bones2d[structures::bone_lower_spine],
			col
		);

		draw_line
		(
			bones2d[structures::bone_lower_spine],
			bones2d[structures::bone_left_hip],
			col
		);

		draw_line
		(
			bones2d[structures::bone_left_hip],
			bones2d[structures::bone_left_knee],
			col
		);

		draw_line
		(
			bones2d[structures::bone_left_knee],
			bones2d[structures::bone_left_ankle],
			col
		);

		draw_line
		(
			bones2d[structures::bone_lower_spine],
			bones2d[structures::bone_right_hip],
			col
		);

		draw_line
		(
			bones2d[structures::bone_right_hip],
			bones2d[structures::bone_right_knee],
			col
		);

		draw_line
		(
			bones2d[structures::bone_right_knee],
			bones2d[structures::bone_right_ankle],
			col
		);
	}
	/*
	//=====================================================================================
	*/
	void drawing_c::draw_bones(ImVec2 bones2d[structures::bone_max], ImVec4 col, ImVec4 outlinecol)
	{
		ImGui::GetWindowDrawList()->AddRectFilled
		(
			{ bones2d[structures::bone_helmet].x - 1.0f, bones2d[structures::bone_helmet].y - 1.0f },
			{ bones2d[structures::bone_helmet].x + 2.0f, bones2d[structures::bone_helmet].y + 2.0f },
			ImGui::GetColorU32(outlinecol)
		);

		ImGui::GetWindowDrawList()->AddRectFilled
		(
			{ bones2d[structures::bone_helmet].x, bones2d[structures::bone_helmet].y },
			{ bones2d[structures::bone_helmet].x + 1.0f, bones2d[structures::bone_helmet].y + 1.0f },
			ImGui::GetColorU32(col)
		);

		ImGui::GetWindowDrawList()->AddRectFilled
		(
			{ bones2d[structures::bone_head].x - 1.0f, bones2d[structures::bone_head].y - 1.0f },
			{ bones2d[structures::bone_head].x + 2.0f, bones2d[structures::bone_head].y + 2.0f },
			ImGui::GetColorU32(outlinecol)
		);

		ImGui::GetWindowDrawList()->AddRectFilled
		(
			{ bones2d[structures::bone_head].x, bones2d[structures::bone_head].y },
			{ bones2d[structures::bone_head].x + 1.0f, bones2d[structures::bone_head].y + 1.0f },
			ImGui::GetColorU32(col)
		);

		ImGui::GetWindowDrawList()->AddRectFilled
		(
			{ bones2d[structures::bone_neck].x - 1.0f, bones2d[structures::bone_neck].y - 1.0f },
			{ bones2d[structures::bone_neck].x + 2.0f, bones2d[structures::bone_neck].y + 2.0f },
			ImGui::GetColorU32(outlinecol)
		);

		ImGui::GetWindowDrawList()->AddRectFilled
		(
			{ bones2d[structures::bone_neck].x, bones2d[structures::bone_neck].y },
			{ bones2d[structures::bone_neck].x + 1.0f, bones2d[structures::bone_neck].y + 1.0f },
			ImGui::GetColorU32(col)
		);

		ImGui::GetWindowDrawList()->AddRectFilled
		(
			{ bones2d[structures::bone_upper_spine].x - 1.0f, bones2d[structures::bone_upper_spine].y - 1.0f },
			{ bones2d[structures::bone_upper_spine].x + 2.0f, bones2d[structures::bone_upper_spine].y + 2.0f },
			ImGui::GetColorU32(outlinecol)
		);

		ImGui::GetWindowDrawList()->AddRectFilled
		(
			{ bones2d[structures::bone_upper_spine].x, bones2d[structures::bone_upper_spine].y },
			{ bones2d[structures::bone_upper_spine].x + 1.0f, bones2d[structures::bone_upper_spine].y + 1.0f },
			ImGui::GetColorU32(col)
		);

		ImGui::GetWindowDrawList()->AddRectFilled
		(
			{ bones2d[structures::bone_lower_spine].x - 1.0f, bones2d[structures::bone_lower_spine].y - 1.0f },
			{ bones2d[structures::bone_lower_spine].x + 2.0f, bones2d[structures::bone_lower_spine].y + 2.0f },
			ImGui::GetColorU32(outlinecol)
		);

		ImGui::GetWindowDrawList()->AddRectFilled
		(
			{ bones2d[structures::bone_lower_spine].x, bones2d[structures::bone_lower_spine].y },
			{ bones2d[structures::bone_lower_spine].x + 1.0f, bones2d[structures::bone_lower_spine].y + 1.0f },
			ImGui::GetColorU32(col)
		);

		ImGui::GetWindowDrawList()->AddRectFilled
		(
			{ bones2d[structures::bone_left_shoulder].x - 1.0f, bones2d[structures::bone_left_shoulder].y - 1.0f },
			{ bones2d[structures::bone_left_shoulder].x + 2.0f, bones2d[structures::bone_left_shoulder].y + 2.0f },
			ImGui::GetColorU32(outlinecol)
		);

		ImGui::GetWindowDrawList()->AddRectFilled
		(
			{ bones2d[structures::bone_left_shoulder].x, bones2d[structures::bone_left_shoulder].y },
			{ bones2d[structures::bone_left_shoulder].x + 1.0f, bones2d[structures::bone_left_shoulder].y + 1.0f },
			ImGui::GetColorU32(col)
		);

		ImGui::GetWindowDrawList()->AddRectFilled
		(
			{ bones2d[structures::bone_right_shoulder].x - 1.0f, bones2d[structures::bone_right_shoulder].y - 1.0f },
			{ bones2d[structures::bone_right_shoulder].x + 2.0f, bones2d[structures::bone_right_shoulder].y + 2.0f },
			ImGui::GetColorU32(outlinecol)
		);

		ImGui::GetWindowDrawList()->AddRectFilled
		(
			{ bones2d[structures::bone_right_shoulder].x, bones2d[structures::bone_right_shoulder].y },
			{ bones2d[structures::bone_right_shoulder].x + 1.0f, bones2d[structures::bone_right_shoulder].y + 1.0f },
			ImGui::GetColorU32(col)
		);

		ImGui::GetWindowDrawList()->AddRectFilled
		(
			{ bones2d[structures::bone_left_hip].x - 1.0f, bones2d[structures::bone_left_hip].y - 1.0f },
			{ bones2d[structures::bone_left_hip].x + 2.0f, bones2d[structures::bone_left_hip].y + 2.0f },
			ImGui::GetColorU32(outlinecol)
		);

		ImGui::GetWindowDrawList()->AddRectFilled
		(
			{ bones2d[structures::bone_left_hip].x, bones2d[structures::bone_left_hip].y },
			{ bones2d[structures::bone_left_hip].x + 1.0f, bones2d[structures::bone_left_hip].y + 1.0f },
			ImGui::GetColorU32(col)
		);

		ImGui::GetWindowDrawList()->AddRectFilled
		(
			{ bones2d[structures::bone_right_hip].x - 1.0f, bones2d[structures::bone_right_hip].y - 1.0f },
			{ bones2d[structures::bone_right_hip].x + 2.0f, bones2d[structures::bone_right_hip].y + 2.0f },
			ImGui::GetColorU32(outlinecol)
		);

		ImGui::GetWindowDrawList()->AddRectFilled
		(
			{ bones2d[structures::bone_right_hip].x, bones2d[structures::bone_right_hip].y },
			{ bones2d[structures::bone_right_hip].x + 1.0f, bones2d[structures::bone_right_hip].y + 1.0f },
			ImGui::GetColorU32(col)
		);

		ImGui::GetWindowDrawList()->AddRectFilled
		(
			{ bones2d[structures::bone_left_elbow].x - 1.0f, bones2d[structures::bone_left_elbow].y - 1.0f },
			{ bones2d[structures::bone_left_elbow].x + 2.0f, bones2d[structures::bone_left_elbow].y + 2.0f },
			ImGui::GetColorU32(outlinecol)
		);

		ImGui::GetWindowDrawList()->AddRectFilled
		(
			{ bones2d[structures::bone_left_elbow].x, bones2d[structures::bone_left_elbow].y },
			{ bones2d[structures::bone_left_elbow].x + 1.0f, bones2d[structures::bone_left_elbow].y + 1.0f },
			ImGui::GetColorU32(col)
		);

		ImGui::GetWindowDrawList()->AddRectFilled
		(
			{ bones2d[structures::bone_right_elbow].x - 1.0f, bones2d[structures::bone_right_elbow].y - 1.0f },
			{ bones2d[structures::bone_right_elbow].x + 2.0f, bones2d[structures::bone_right_elbow].y + 2.0f },
			ImGui::GetColorU32(outlinecol)
		);

		ImGui::GetWindowDrawList()->AddRectFilled
		(
			{ bones2d[structures::bone_right_elbow].x, bones2d[structures::bone_right_elbow].y },
			{ bones2d[structures::bone_right_elbow].x + 1.0f, bones2d[structures::bone_right_elbow].y + 1.0f },
			ImGui::GetColorU32(col)
		);

		ImGui::GetWindowDrawList()->AddRectFilled
		(
			{ bones2d[structures::bone_left_knee].x - 1.0f, bones2d[structures::bone_left_knee].y - 1.0f },
			{ bones2d[structures::bone_left_knee].x + 2.0f, bones2d[structures::bone_left_knee].y + 2.0f },
			ImGui::GetColorU32(outlinecol)
		);

		ImGui::GetWindowDrawList()->AddRectFilled
		(
			{ bones2d[structures::bone_left_knee].x, bones2d[structures::bone_left_knee].y },
			{ bones2d[structures::bone_left_knee].x + 1.0f, bones2d[structures::bone_left_knee].y + 1.0f },
			ImGui::GetColorU32(col)
		);

		ImGui::GetWindowDrawList()->AddRectFilled
		(
			{ bones2d[structures::bone_right_knee].x - 1.0f, bones2d[structures::bone_right_knee].y - 1.0f },
			{ bones2d[structures::bone_right_knee].x + 2.0f, bones2d[structures::bone_right_knee].y + 2.0f },
			ImGui::GetColorU32(outlinecol)
		);

		ImGui::GetWindowDrawList()->AddRectFilled
		(
			{ bones2d[structures::bone_right_knee].x, bones2d[structures::bone_right_knee].y },
			{ bones2d[structures::bone_right_knee].x + 1.0f, bones2d[structures::bone_right_knee].y + 1.0f },
			ImGui::GetColorU32(col)
		);

		ImGui::GetWindowDrawList()->AddRectFilled
		(
			{ bones2d[structures::bone_left_wrist].x - 1.0f, bones2d[structures::bone_left_wrist].y - 1.0f },
			{ bones2d[structures::bone_left_wrist].x + 2.0f, bones2d[structures::bone_left_wrist].y + 2.0f },
			ImGui::GetColorU32(outlinecol)
		);

		ImGui::GetWindowDrawList()->AddRectFilled
		(
			{ bones2d[structures::bone_left_wrist].x, bones2d[structures::bone_left_wrist].y },
			{ bones2d[structures::bone_left_wrist].x + 1.0f, bones2d[structures::bone_left_wrist].y + 1.0f },
			ImGui::GetColorU32(col)
		);

		ImGui::GetWindowDrawList()->AddRectFilled
		(
			{ bones2d[structures::bone_right_wrist].x - 1.0f, bones2d[structures::bone_right_wrist].y - 1.0f },
			{ bones2d[structures::bone_right_wrist].x + 2.0f, bones2d[structures::bone_right_wrist].y + 2.0f },
			ImGui::GetColorU32(outlinecol)
		);

		ImGui::GetWindowDrawList()->AddRectFilled
		(
			{ bones2d[structures::bone_right_wrist].x, bones2d[structures::bone_right_wrist].y },
			{ bones2d[structures::bone_right_wrist].x + 1.0f, bones2d[structures::bone_right_wrist].y + 1.0f },
			ImGui::GetColorU32(col)
		);

		ImGui::GetWindowDrawList()->AddRectFilled
		(
			{ bones2d[structures::bone_left_ankle].x - 1.0f, bones2d[structures::bone_left_ankle].y - 1.0f },
			{ bones2d[structures::bone_left_ankle].x + 2.0f, bones2d[structures::bone_left_ankle].y + 2.0f },
			ImGui::GetColorU32(outlinecol)
		);

		ImGui::GetWindowDrawList()->AddRectFilled
		(
			{ bones2d[structures::bone_left_ankle].x, bones2d[structures::bone_left_ankle].y },
			{ bones2d[structures::bone_left_ankle].x + 1.0f, bones2d[structures::bone_left_ankle].y + 1.0f },
			ImGui::GetColorU32(col)
		);

		ImGui::GetWindowDrawList()->AddRectFilled
		(
			{ bones2d[structures::bone_right_ankle].x - 1.0f, bones2d[structures::bone_right_ankle].y - 1.0f },
			{ bones2d[structures::bone_right_ankle].x + 2.0f, bones2d[structures::bone_right_ankle].y + 2.0f },
			ImGui::GetColorU32(outlinecol)
		);

		ImGui::GetWindowDrawList()->AddRectFilled
		(
			{ bones2d[structures::bone_right_ankle].x, bones2d[structures::bone_right_ankle].y },
			{ bones2d[structures::bone_right_ankle].x + 1.0f, bones2d[structures::bone_right_ankle].y + 1.0f },
			ImGui::GetColorU32(col)
		);
	}
	/*
	//=====================================================================================
	*/
	void drawing_c::draw_line(ImVec2 a, ImVec2 b, ImVec4 col)
	{
		ImGui::GetWindowDrawList()->AddLine(a, b, ImGui::GetColorU32(col));
	}
	/*
	//=====================================================================================
	*/
	void drawing_c::draw_string(std::string text, ImVec2 position, ImVec4 col, ImVec4 outlinecol)
	{
		ImGui::GetWindowDrawList()->AddText(main_gui.bank_gothic_pro_light, main_gui.bank_gothic_pro_light_size, { position.x + 1.0f, position.y + 1.0f }, ImGui::GetColorU32(outlinecol), text.c_str());
		ImGui::GetWindowDrawList()->AddText(main_gui.bank_gothic_pro_light, main_gui.bank_gothic_pro_light_size, { position.x, position.y }, ImGui::GetColorU32(col), text.c_str());
	}
	/*
	//=====================================================================================
	*/
	void drawing_c::draw_multi_points(std::vector<ImVec2> multipoints, ImVec4 col, ImVec4 outlinecol)
	{
		for (auto& multi_point : multipoints)
		{
			ImGui::GetWindowDrawList()->AddRectFilled({ multi_point.x - 1.0f, multi_point.y - 1.0f }, { multi_point.x + 2.0f, multi_point.y + 2.0f }, ImGui::GetColorU32(outlinecol));
			ImGui::GetWindowDrawList()->AddRectFilled({ multi_point.x, multi_point.y }, { multi_point.x + 1.0f, multi_point.y + 1.0f }, ImGui::GetColorU32(col));
		}
	}
	/*
	//=====================================================================================
	*/
	void drawing_c::draw_aim_pos(ImVec2 position, ImVec4 col, ImVec4 outlinecol)
	{
		ImGui::GetWindowDrawList()->AddCircleFilled(position, 2.0f, ImGui::GetColorU32(outlinecol));
		ImGui::GetWindowDrawList()->AddCircleFilled(position, 1.0f, ImGui::GetColorU32(col));
	}
	/*
	//=====================================================================================
	*/
	void drawing_c::draw_client(structures::centity_s* entity, ImVec2 bones2d[structures::bone_max], ImVec2 corners2d[8], ImVec2 center, std::float_t scale, std::float_t distance, std::string name, ImVec4 col, ImVec4 textcol, ImVec4 outlinecol)
	{
		auto width = 0.0f, height = 0.0f, padding = 3.0f * main_gui.scaling_factor;
		auto client_num = entity->nextState.entityNum;
		auto is_enemy = entities[client_num].is_enemy;

		if (entity->nextState.lerp.entityFlags & entity_flag_prone)
		{
			width = scale / 1.5f;
			height = scale / 2.0f;
		}

		else if (entity->nextState.lerp.entityFlags & entity_flag_crouch)
		{
			width = scale / 2.0f;
			height = scale / 2.0f;
		}

		else
		{
			width = scale / 2.0f;
			height = scale / 1.5f;
		}

		width *= 2.0f;
		height *= 2.0f;

		auto& io = ImGui::GetIO();

		if (configs.esp_boxes.current.integer == configs_c::esp_boxes_border)
			draw_border({ center.x - width / 2.0f, center.y - height / 2.0f }, { width, height }, false, col);

		else if (configs.esp_boxes.current.integer == configs_c::esp_boxes_corner)
			draw_corners({ center.x - width / 2.0f, center.y - height / 2.0f }, { width, height }, 3.0f, false, col);

		else if (configs.esp_boxes.current.integer == configs_c::esp_boxes_border_filled)
			draw_border({ center.x - width / 2.0f, center.y - height / 2.0f }, { width, height }, true, col);

		else if (configs.esp_boxes.current.integer == configs_c::esp_boxes_corner_filled)
			draw_corners({ center.x - width / 2.0f, center.y - height / 2.0f }, { width, height }, 3.0f, true, col);

		else if (configs.esp_boxes.current.integer == configs_c::esp_boxes_border_3d)
			draw_border(corners2d, col);

		else if (configs.esp_boxes.current.integer == configs_c::esp_boxes_corner_3d)
			draw_corners(corners2d, 3.0f, col);

		if (configs.esp_bones.current.integer == configs_c::esp_bones_dots)
			draw_bones(bones2d, col, outlinecol);

		else if (configs.esp_bones.current.integer == configs_c::esp_bones_lines)
			draw_bones(bones2d, col);

		if (configs.esp_snap_lines.current.integer == configs_c::esp_snap_lines_top)
			draw_line({ center.x, center.y - height / 2.0f }, { io.DisplaySize.x / 2.0f, 0.0f }, col);

		else if (configs.esp_snap_lines.current.integer == configs_c::esp_snap_lines_center)
			draw_line({ center.x, center.y }, { io.DisplaySize.x / 2.0f, io.DisplaySize.y / 2.0f }, col);

		else if (configs.esp_snap_lines.current.integer == configs_c::esp_snap_lines_bottom)
			draw_line({ center.x, center.y + height / 2.0f }, { io.DisplaySize.x / 2.0f, io.DisplaySize.y }, col);

		else if (configs.esp_snap_lines.current.integer == configs_c::esp_snap_lines_alternating_1)
			is_enemy ?
			draw_line({ center.x, center.y - height / 2.0f }, { io.DisplaySize.x / 2.0f, 0.0f }, col) :
			draw_line({ center.x, center.y + height / 2.0f }, { io.DisplaySize.x / 2.0f, io.DisplaySize.y }, col);

		else if (configs.esp_snap_lines.current.integer == configs_c::esp_snap_lines_alternating_2)
			is_enemy ? 
			draw_line({ center.x, center.y + height / 2.0f }, { io.DisplaySize.x / 2.0f, io.DisplaySize.y }, col) :
			draw_line({ center.x, center.y - height / 2.0f }, { io.DisplaySize.x / 2.0f, 0.0f }, col);
			
		if (configs.esp_distances.current.enabled && configs.esp_names.current.enabled)
		{
			auto text(functions::strip_modifiers(niggerware::utils::string::va("[%.0fft] %s", convert_to_feet(distance), name.c_str())));
			auto text_size = main_gui.bank_gothic_pro_light->CalcTextSizeA(main_gui.bank_gothic_pro_light_size, std::numeric_limits<std::float_t>::max(), 0.0f, text.c_str());

			draw_string(text, { center.x - text_size.x / 2.0f, center.y - height / 2.0f - padding - text_size.y }, textcol, outlinecol);
		}

		else if (configs.esp_distances.current.enabled)
		{
			auto text(functions::strip_modifiers(niggerware::utils::string::va("[%.0fft]", convert_to_feet(distance))));
			auto text_size = main_gui.bank_gothic_pro_light->CalcTextSizeA(main_gui.bank_gothic_pro_light_size, std::numeric_limits<std::float_t>::max(), 0.0f, text.c_str());

			draw_string(text, { center.x - text_size.x / 2.0f, center.y - height / 2.0f - padding - text_size.y }, textcol, outlinecol);
		}

		else if (configs.esp_names.current.enabled)
		{
			auto text(functions::strip_modifiers(name));
			auto text_size = main_gui.bank_gothic_pro_light->CalcTextSizeA(main_gui.bank_gothic_pro_light_size, std::numeric_limits<std::float_t>::max(), 0.0f, text.c_str());

			draw_string(text, { center.x - text_size.x / 2.0f, center.y - height / 2.0f - padding - text_size.y }, textcol, outlinecol);
		}

		if (configs.esp_weapons.current.enabled)
		{
			auto text(functions::strip_modifiers(entities[client_num].weapon_name));
			auto text_size = main_gui.bank_gothic_pro_light->CalcTextSizeA(main_gui.bank_gothic_pro_light_size, std::numeric_limits<std::float_t>::max(), 0.0f, text.c_str());

			draw_string(text, { center.x - text_size.x / 2.0f, center.y + height / 2.0f + padding }, textcol, outlinecol);
		}

		if (configs.esp_shield_bounding_box.current.enabled && functions::entity_has_riotshield(client_num) > structures::riotshield_held_none)
		{
			draw_border(entities[client_num].screen_space.shield, entities[client_num].shield_bounding_box_color);
		}

		if (configs.esp_multi_points.current.enabled && target_list.priorities[client_num].is_multi_pointed)
		{
			draw_multi_points(entities[client_num].screen_space.multi_points, entities[client_num].multi_points_color, entities[client_num].multi_points_outline_color);
		}
	}
	/*
	//=====================================================================================
	*/
	void drawing_c::draw_entity(ImVec2 corners2d[8], std::string name, ImVec2 center, std::float_t distance, ImVec4 col, ImVec4 textcol, ImVec4 outlinecol)
	{
		if (configs.esp_entities.current.integer == configs_c::esp_entities_info)
		{
			auto text(functions::strip_modifiers(niggerware::utils::string::va("[%.0fft] %s", convert_to_feet(distance), name.c_str())));
			auto text_size = main_gui.bank_gothic_pro_light->CalcTextSizeA(main_gui.bank_gothic_pro_light_size, std::numeric_limits<std::float_t>::max(), 0.0f, text.c_str());

			draw_string(text, { center.x - text_size.x / 2.0f, center.y - text_size.y / 2.0f }, textcol, outlinecol);
		}

		else if (configs.esp_entities.current.integer == configs_c::esp_entities_border_3d)
			draw_border(corners2d, col);

		else if (configs.esp_entities.current.integer == configs_c::esp_entities_corner_3d)
			draw_corners(corners2d, 3.0f, col);
	}
	/*
	//=====================================================================================
	*/
	bool drawing_c::calculate_box(ImVec3 bones3d[structures::bone_max], ImVec2 bones2d[structures::bone_max], ImVec2* position, ImVec2* dimentions)
	{
		ImVec2 temp, min_temp =
		{
			std::numeric_limits<std::float_t>::max(),
			std::numeric_limits<std::float_t>::max()
		}, max_temp =
		{
			-std::numeric_limits<std::float_t>::max(),
			-std::numeric_limits<std::float_t>::max()
		};

		for (auto i{ 0 }; i < structures::bone_max; i++)
		{
			if (!functions::CG_WorldPosToScreenPosReal(&bones3d[i], &temp))
				return false;

			if (temp.x < min_temp.x)
				min_temp.x = temp.x;

			if (temp.x > max_temp.x)
				max_temp.x = temp.x;

			if (temp.y < min_temp.y)
				min_temp.y = temp.y;

			if (temp.y > max_temp.y)
				max_temp.y = temp.y;

			bones2d[i] = temp;
		}

		*dimentions = max_temp - min_temp;
		*position = min_temp;

		return true;
	}
	/*
	//=====================================================================================
	*/
	bool drawing_c::calculate_box(structures::centity_s* entity, ImVec3 center, ImVec3 corners3d[8], ImVec2 corners2d[8])
	{
		if (entity->nextState.entityType == structures::et_player)
		{
			ImVec3 minimum, maximum;

			if (entity->nextState.lerp.entityFlags & entity_flag_prone)
			{
				minimum.x = center.x - 32.5f;
				minimum.y = center.y - 20.0f;
				minimum.z = center.z - 10.0f;

				maximum.x = center.x + 32.5f;
				maximum.y = center.y + 20.0f;
				maximum.z = center.z + 10.0f;
			}

			else if (entity->nextState.lerp.entityFlags & entity_flag_crouch)
			{
				minimum.x = center.x - 20.0f;
				minimum.y = center.y - 20.0f;
				minimum.z = center.z - 21.0f;

				maximum.x = center.x + 20.0f;
				maximum.y = center.y + 20.0f;
				maximum.z = center.z + 21.0f;
			}

			else
			{
				minimum.x = center.x - 20.0f;
				minimum.y = center.y - 20.0f;
				minimum.z = center.z - 32.5f;

				maximum.x = center.x + 20.0f;
				maximum.y = center.y + 20.0f;
				maximum.z = center.z + 32.5f;
			}

			mathematics.setup_box(corners3d, minimum, maximum);

			for (auto i{ 0 }; i < 8; i++)
			{
				mathematics.rotate_point_yaw(corners3d[i], center, entity->pose.angles.y, &corners3d[i]);

				if (!functions::CG_WorldPosToScreenPosReal(&corners3d[i], &corners2d[i]))
					return false;
			}
		}

		else
		{
			for (auto i{ 0 }; i < 8; i++)
			{
				if (!functions::CG_WorldPosToScreenPosReal(&corners3d[i], &corners2d[i]))
				{
					return false;
				}
			}
		}

		return true;
	}
	/*
	//=====================================================================================
	*/
	void drawing_c::get_esp_color(std::int32_t index)
	{
		if (aimbot.aim_state.aim_target_num == index && configs.color_aimbot_target.current.color.w > 0.0f)
		{
			entities[index].esp_color = configs.color_aimbot_target.current.color;
		}

		else if (aimbot.aim_state.anti_aim_target_num == index && configs.color_anti_aim_target.current.color.w > 0.0f)
		{
			entities[index].esp_color = configs.color_anti_aim_target.current.color;
		}

		else if (target_list.priorities[index].is_prioritized && !target_list.priorities[index].is_ignored && entities[index].is_enemy && configs.color_prioritized.current.color.w > 0.0f)
		{
			entities[index].esp_color = configs.color_prioritized.current.color;
		}

		else if (functions::entity_has_riotshield(index) > structures::riotshield_held_none && configs.color_riot_shielders.current.color.w > 0.0f)
		{
			entities[index].esp_color = configs.color_riot_shielders.current.color;
		}

		else
		{
			if (entities[index].is_enemy)
			{
				if (entities[index].is_visible)
				{
					entities[index].esp_color = configs.color_axis_visible.current.color;
				}

				else
				{
					entities[index].esp_color = configs.color_axis_occluded.current.color;
				}
			}

			else
			{
				if (entities[index].is_visible)
				{
					entities[index].esp_color = configs.color_allies_visible.current.color;
				}

				else
				{
					entities[index].esp_color = configs.color_allies_occluded.current.color;
				}
			}
		}
	}
	/*
	//=====================================================================================
	*/
	void drawing_c::get_esp_text_color(std::int32_t index)
	{
		if (aimbot.aim_state.aim_target_num == index && configs.color_aimbot_target_text.current.color.w > 0.0f)
		{
			entities[index].esp_text_color = configs.color_aimbot_target_text.current.color;
		}

		else if (aimbot.aim_state.anti_aim_target_num == index && configs.color_anti_aim_target_text.current.color.w > 0.0f)
		{
			entities[index].esp_text_color = configs.color_anti_aim_target_text.current.color;
		}

		else if (target_list.priorities[index].is_prioritized && !target_list.priorities[index].is_ignored && entities[index].is_enemy && configs.color_prioritized_text.current.color.w > 0.0f)
		{
			entities[index].esp_text_color = configs.color_prioritized_text.current.color;
		}

		else if (functions::entity_has_riotshield(index) > structures::riotshield_held_none && configs.color_riot_shielders_text.current.color.w > 0.0f)
		{
			entities[index].esp_text_color = configs.color_riot_shielders_text.current.color;
		}

		else
		{
			if (entities[index].is_enemy)
			{
				if (entities[index].is_visible)
				{
					entities[index].esp_text_color = configs.color_axis_visible_text.current.color;
				}

				else
				{
					entities[index].esp_text_color = configs.color_axis_occluded_text.current.color;
				}
			}

			else
			{
				if (entities[index].is_visible)
				{
					entities[index].esp_text_color = configs.color_allies_visible_text.current.color;
				}

				else
				{
					entities[index].esp_text_color = configs.color_allies_occluded_text.current.color;
				}
			}
		}
	}
	/*
	//=====================================================================================
	*/
	void drawing_c::get_esp_outline_color(std::int32_t index)
	{
		if (aimbot.aim_state.aim_target_num == index && configs.color_aimbot_target_outline.current.color.w > 0.0f)
		{
			entities[index].esp_outline_color = configs.color_aimbot_target_outline.current.color;
		}

		else if (aimbot.aim_state.anti_aim_target_num == index && configs.color_anti_aim_target_outline.current.color.w > 0.0f)
		{
			entities[index].esp_outline_color = configs.color_anti_aim_target_outline.current.color;
		}

		else if (target_list.priorities[index].is_prioritized && !target_list.priorities[index].is_ignored && entities[index].is_enemy && configs.color_prioritized_outline.current.color.w > 0.0f)
		{
			entities[index].esp_outline_color = configs.color_prioritized_outline.current.color;
		}

		else if (functions::entity_has_riotshield(index) > structures::riotshield_held_none && configs.color_riot_shielders_outline.current.color.w > 0.0f)
		{
			entities[index].esp_outline_color = configs.color_riot_shielders_outline.current.color;
		}

		else
		{
			if (entities[index].is_enemy)
			{
				if (entities[index].is_visible)
				{
					entities[index].esp_outline_color = configs.color_axis_visible_outline.current.color;
				}

				else
				{
					entities[index].esp_outline_color = configs.color_axis_occluded_outline.current.color;
				}
			}

			else
			{
				if (entities[index].is_visible)
				{
					entities[index].esp_outline_color = configs.color_allies_visible_outline.current.color;
				}

				else
				{
					entities[index].esp_outline_color = configs.color_allies_occluded_outline.current.color;
				}
			}
		}
	}
	/*
	//=====================================================================================
	*/
	void drawing_c::get_shield_bounding_box_color(std::int32_t index)
	{
		if (configs.color_shield_bounding_box.current.color.w > 0.0f)
		{
			entities[index].shield_bounding_box_color = configs.color_shield_bounding_box.current.color;
		}

		else
		{
			entities[index].shield_bounding_box_color = entities[index].esp_color;
		}
	}
	/*
	//=====================================================================================
	*/
	void drawing_c::get_multi_points_color(std::int32_t index)
	{
		if (configs.color_multi_points.current.color.w > 0.0f)
		{
			entities[index].multi_points_color = configs.color_multi_points.current.color;
		}

		else
		{
			entities[index].multi_points_color = entities[index].esp_color;
		}
	}
	/*
	//=====================================================================================
	*/
	void drawing_c::get_multi_points_outline_color(std::int32_t index)
	{
		if (configs.color_multi_points_outline.current.color.w > 0.0f)
		{
			entities[index].multi_points_outline_color = configs.color_multi_points_outline.current.color;
		}

		else
		{
			entities[index].multi_points_outline_color = entities[index].esp_outline_color;
		}
	}
	/*
	//=====================================================================================
	*/
	void drawing_c::get_aim_pos_color(std::int32_t index)
	{
		if (configs.color_aim_pos.current.color.w > 0.0f)
		{
			entities[index].aim_pos_color = configs.color_aim_pos.current.color;
		}

		else
		{
			entities[index].aim_pos_color = entities[index].esp_color;
		}
	}
	/*
	//=====================================================================================
	*/
	void drawing_c::get_aim_pos_outline_color(std::int32_t index)
	{
		if (configs.color_aim_pos_outline.current.color.w > 0.0f)
		{
			entities[index].aim_pos_outline_color = configs.color_aim_pos_outline.current.color;
		}

		else
		{
			entities[index].aim_pos_outline_color = entities[index].esp_outline_color;
		}
	}
	/*
	//=====================================================================================
	*/
	void drawing_c::calculate_colors()
	{
		for (auto i{ 0 }; i < max_clients; i++)
		{
			get_esp_color(i);
			get_esp_text_color(i);
			get_esp_outline_color(i);
			get_shield_bounding_box_color(i);
			get_multi_points_color(i);
			get_multi_points_outline_color(i);
			get_aim_pos_color(i);
			get_aim_pos_outline_color(i);
		}
	}
	/*
	//=====================================================================================
	*/
	void drawing_c::calculate_tracers()
	{
		tracers.erase(std::remove_if(tracers.begin(), tracers.end(), [&](tracer_s& a)
		{
			auto delta_time = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::high_resolution_clock::now() - a.start_time);

			if (a.world_to_screen_success = functions::CG_WorldPosToScreenPosReal(&a.world_hit_pos, &a.screen_hit_pos))
			{
				functions::CG_WorldPosToScreenPosReal(&a.world_start_pos, &a.screen_start_pos);

				a.hit_outline_color.w = (1.0f - (std::stcast<std::float_t>(delta_time.count()) / 1000)) * a.hit_outline_alpha;
				a.hit_color.w = (1.0f - (std::stcast<std::float_t>(delta_time.count()) / 1000)) * a.hit_alpha;
				a.line_color.w = (1.0f - (std::stcast<std::float_t>(delta_time.count()) / 1000)) * a.line_alpha;
			}

			return (a.hit_outline_color.w <= 0.0f && a.hit_color.w <= 0.0f && a.line_color.w <= 0.0f);
		}), tracers.end());
	}
	/*
	//=====================================================================================
	*/
	bool drawing_c::should_draw_index(std::int32_t index)
	{
		return
		(
			(configs.esp_mode.current.integer == configs_c::esp_mode_axis && target_list.entity_is_enemy(index)) ||
			(configs.esp_mode.current.integer == configs_c::esp_mode_allies && !target_list.entity_is_enemy(index)) ||
			configs.esp_mode.current.integer == configs_c::esp_mode_full
		);
	}
	/*
	//=====================================================================================
	*/
	void drawing_c::get_information()
	{
		for (auto i{ 0 }; i < max_entities; i++)
		{
			entities[i].reset();

			if (!target_list.entity_is_valid(i))
				continue;

			if (!setup_world_space(i))
				continue;

			setup_screen_space(i);
		}
	}
	/*
	//=====================================================================================
	*/
	bool drawing_c::setup_world_space(std::int32_t index)
	{
		if (auto dobj_ptr{ functions::Com_GetClientDObj(index) }; dobj_ptr)
		{
			if (structures::get_centity(index)->nextState.entityType == structures::et_player)
			{
				ImVec3 temp_min =
				{
					std::numeric_limits<std::float_t>::max(),
					std::numeric_limits<std::float_t>::max(),
					std::numeric_limits<std::float_t>::max()
				}, temp_max =
				{
					-std::numeric_limits<std::float_t>::max(),
					-std::numeric_limits<std::float_t>::max(),
					-std::numeric_limits<std::float_t>::max()
				};

				for (auto i{ 0 }; i < structures::bone_max; i++)
				{
					if (!functions::CG_DObjGetWorldTagPos(&structures::get_centity(index)->pose, dobj_ptr, functions::GScr_AllocString(structures::bone_names[i].second), &entities[index].world_space.bones[i]))
						return false;

					if (entities[index].world_space.bones[i].x < temp_min.x)
						temp_min.x = entities[index].world_space.bones[i].x;

					if (entities[index].world_space.bones[i].x > temp_max.x)
						temp_max.x = entities[index].world_space.bones[i].x;

					if (entities[index].world_space.bones[i].y < temp_min.y)
						temp_min.y = entities[index].world_space.bones[i].y;

					if (entities[index].world_space.bones[i].y > temp_max.y)
						temp_max.y = entities[index].world_space.bones[i].y;

					if (entities[index].world_space.bones[i].z < temp_min.z)
						temp_min.z = entities[index].world_space.bones[i].z;

					if (entities[index].world_space.bones[i].z > temp_max.z)
						temp_max.z = entities[index].world_space.bones[i].z;
				}

				if (functions::entity_has_riotshield(index) > structures::riotshield_held_none)
				{
					if (!functions::CG_DObjGetWorldTagMatrix(&structures::get_centity(index)->pose, dobj_ptr, functions::GScr_AllocString("tag_riot_shield"), &entities[index].orient))
						return false;

					functions::XModelGetBounds(structures::get_weapon_def(functions::G_GetWeaponIndexForName("riotshield_mp"))->gunXModel[0], &entities[index].bounds);

					entities[index].orient.origin += (entities[index].orient.axis[2] * -2.7f);
					entities[index].bounds.halfSize *= 1.3f;

					mathematics.rotate_box(entities[index].world_space.shield, entities[index].bounds, entities[index].orient);
				}

				entities[index].world_space.center = (temp_min + temp_max) / 2.0f;

				if (target_list.priorities[index].is_multi_pointed)
				{
					entities[index].world_space.multi_points = target_list.calculate_multi_points(structures::get_centity(index), entities[index].world_space.bones, configs.multipoint_divisor.current.value, configs.multipoint_radius.current.value);
				}
			}

			else
			{
				functions::DObjPhysicsGetBounds(dobj_ptr, &entities[index].bounds);
				functions::CG_GetDObjOrientation(index, &entities[index].orient);

				mathematics.rotate_box(entities[index].world_space.box_corners, entities[index].bounds, entities[index].orient);
				mathematics.get_box_center(entities[index].world_space.box_corners, &entities[index].world_space.center);
			}
		} else return false;

		return true;
	}
	/*
	//=====================================================================================
	*/
	void drawing_c::setup_screen_space(std::int32_t index)
	{
		entities[index].weapon_name = functions::get_weapon_display_name(structures::get_centity(index)->nextState.weapon);
		
		if (structures::get_centity(index)->nextState.entityType == structures::et_player)
		{
			auto view_origin = structures::get_centity(index)->pose.origin;
			view_origin.z += 55.0f;

			entities[index].world_to_screen_success = 
			(
				drawing.calculate_box(entities[index].world_space.bones, entities[index].screen_space.bones, &entities[index].screen_space.box_pos, &entities[index].screen_space.box_size) &&
				drawing.calculate_box(structures::get_centity(index), entities[index].world_space.center, entities[index].world_space.box_corners, entities[index].screen_space.box_corners) &&
				functions::CG_WorldPosToScreenPosReal(&entities[index].world_space.center, &entities[index].screen_space.center) &&
				functions::CG_WorldPosToScreenPosReal(&structures::get_centity(index)->pose.origin, &entities[index].screen_space.lower_point) &&
				functions::CG_WorldPosToScreenPosReal(&view_origin, &entities[index].screen_space.upper_point)
			);

			mathematics.world_to_compass(structures::get_centity(index)->pose.origin, drawing.compass.compass_pos, drawing.compass.compass_size, &drawing.compass.arrow_pos[index]);
			mathematics.world_to_radar(structures::get_centity(index)->pose.origin, drawing.radar.radar_pos, drawing.radar.radar_scale, drawing.radar.radar_size, drawing.radar.blip_size, &drawing.radar.blip_pos[index]);

			entities[index].screen_space.scale = entities[index].screen_space.lower_point.y - entities[index].screen_space.upper_point.y;

			if (functions::entity_has_riotshield(index) > structures::riotshield_held_none)
			{
				for (auto i{ 0 }; i < 8; i++)
				{
					functions::CG_WorldPosToScreenPosReal(&entities[index].world_space.shield[i], &entities[index].screen_space.shield[i]);
				}
			}

			if (target_list.priorities[index].is_multi_pointed)
			{
				for (auto& world_point : entities[index].world_space.multi_points)
				{
					ImVec2 screen_point;

					functions::CG_WorldPosToScreenPosReal(&world_point, &screen_point);
					entities[index].screen_space.multi_points.push_back(screen_point);
				}
			}

			entities[index].is_visible = target_list.entity_is_visible(index);
			entities[index].is_enemy = target_list.entity_is_enemy(index);
		}

		else
		{
			entities[index].world_to_screen_success = 
			(
				drawing.calculate_box(structures::get_centity(index), entities[index].world_space.center, entities[index].world_space.box_corners, entities[index].screen_space.box_corners) &&
				functions::CG_WorldPosToScreenPosReal(&entities[index].world_space.center, &entities[index].screen_space.center)
			);
		}

		if (aimbot.aim_state.aim_target_acquired)
		{
			functions::CG_WorldPosToScreenPosReal(&aimbot.aim_state.world_aim_pos, &aimbot.aim_state.screen_aim_pos);
		}
	}
	/*
	//=====================================================================================
	*/
	void drawing_c::draw_esp()
	{
		for (auto i{ 0 }; i < max_entities; i++)
		{
			if (target_list.entity_is_valid(i) && entities[i].world_to_screen_success)
			{
				switch (structures::get_centity(i)->nextState.entityType)
				{
				case structures::et_player:
				{
					if (should_draw_index(i))
					{
						draw_client
						(
							structures::get_centity(i),
							entities[i].screen_space.bones,
							entities[i].screen_space.box_corners,
							entities[i].screen_space.center,
							entities[i].screen_space.scale,
							mathematics.calculate_distance(structures::get_centity(i)->pose.origin, structures::get_cg()->predictedPlayerState.origin),
							structures::get_client_info(i)->name,
							entities[i].esp_color,
							entities[i].esp_text_color,
							entities[i].esp_outline_color
						);
					}
				} break;

				case structures::et_item:
				{
					if (configs.esp_items.current.enabled)
					{
						draw_entity
						(
							entities[i].screen_space.box_corners,
							entities[i].weapon_name.empty() ? "Item" : entities[i].weapon_name,
							entities[i].screen_space.center,
							mathematics.calculate_distance(structures::get_centity(i)->pose.origin, structures::get_cg()->predictedPlayerState.origin),
							configs.color_entities.current.color,
							configs.color_entities_text.current.color,
							configs.color_entities_outline.current.color
						);
					}
				} break;

				case structures::et_missile:
				{
					if (configs.esp_missiles.current.enabled)
					{
						draw_entity
						(
							entities[i].screen_space.box_corners,
							entities[i].weapon_name.empty() ? "Missile" : entities[i].weapon_name,
							entities[i].screen_space.center,
							mathematics.calculate_distance(structures::get_centity(i)->pose.origin, structures::get_cg()->predictedPlayerState.origin),
							configs.color_entities.current.color,
							configs.color_entities_text.current.color,
							configs.color_entities_outline.current.color
						);
					}
				} break;

				case structures::et_turret:
				{
					if (configs.esp_turrets.current.enabled)
					{
						draw_entity
						(
							entities[i].screen_space.box_corners,
							"Turret",
							entities[i].screen_space.center,
							mathematics.calculate_distance(structures::get_centity(i)->pose.origin, structures::get_cg()->predictedPlayerState.origin),
							configs.color_entities.current.color,
							configs.color_entities_text.current.color,
							configs.color_entities_outline.current.color
						);
					}
				} break;

				case structures::et_helicopter:
				{
					if (configs.esp_helicopters.current.enabled)
					{
						draw_entity
						(
							entities[i].screen_space.box_corners,
							"Helicopter",
							entities[i].screen_space.center,
							mathematics.calculate_distance(structures::get_centity(i)->pose.origin, structures::get_cg()->predictedPlayerState.origin),
							configs.color_entities.current.color,
							configs.color_entities_text.current.color,
							configs.color_entities_outline.current.color
						);
					}
				} break;

				case structures::et_plane:
				{
					if (configs.esp_planes.current.enabled)
					{
						draw_entity
						(
							entities[i].screen_space.box_corners,
							"Plane",
							entities[i].screen_space.center,
							mathematics.calculate_distance(structures::get_centity(i)->pose.origin, structures::get_cg()->predictedPlayerState.origin),
							configs.color_entities.current.color,
							configs.color_entities_text.current.color,
							configs.color_entities_outline.current.color
						);
					}
				} break;
				}
			}
		}

		if (configs.esp_aim_pos.current.enabled && aimbot.aim_state.aim_target_acquired)
		{
			draw_aim_pos(aimbot.aim_state.screen_aim_pos, configs.color_aim_pos.current.color, configs.color_aim_pos_outline.current.color);
		}
	}
	/*
	//=====================================================================================
	*/
	void drawing_c::draw_compass()
	{
		auto draw_compass_arrow = [&](std::int32_t index, ImVec4 col)
		{
			auto angle = (((functions::get_view_angles().y - structures::get_centity(index)->pose.angles.y) + 180.0f) / 360.0f - 0.25f) * pi_double;

			ImVec2 base_x(compass.arrow_size / -2.0f, 0.0f);
			ImVec2 base_y(compass.arrow_size / 2.0f, compass.arrow_size / 2.0f * -0.75f);
			ImVec2 base_z(compass.arrow_size / 2.0f, compass.arrow_size / 2.0f * +0.75f);

			auto final_x = compass.arrow_pos[index] + ImRotate(base_x, ImCos(angle), ImSin(angle));
			auto final_y = compass.arrow_pos[index] + ImRotate(base_y, ImCos(angle), ImSin(angle));
			auto final_z = compass.arrow_pos[index] + ImRotate(base_z, ImCos(angle), ImSin(angle));

			ImGui::GetWindowDrawList()->AddTriangleFilled(final_x, final_y, final_z, ImGui::GetColorU32({ col.x, col.y, col.z, col.w * 0.25f }));

			ImGui::GetWindowDrawList()->AddLine(final_x, final_y, ImGui::GetColorU32(col));
			ImGui::GetWindowDrawList()->AddLine(final_y, final_z, ImGui::GetColorU32(col));
			ImGui::GetWindowDrawList()->AddLine(final_z, final_x, ImGui::GetColorU32(col));
		};

		auto& io = ImGui::GetIO();

		if (configs.esp_compass.current.enabled)
		{
			compass.compass_pos = io.DisplaySize / 2.0f;

			for (auto i{ 0 }; i < max_clients; i++)
			{
				if (target_list.entity_is_valid(i))
				{
					if (should_draw_index(i))
					{
						draw_compass_arrow(i, entities[i].esp_color);
					}
				}
			}
		}
	}
	/*
	//=====================================================================================
	*/
	void drawing_c::draw_radar()
	{
		auto draw_radar_blip = [&](std::int32_t index, ImVec4 col)
		{
			ImGui::GetWindowDrawList()->AddCircleFilled(radar.blip_pos[index], radar.blip_size / 2.0f,
				ImGui::GetColorU32({ col.x, col.y, col.z, col.w * 0.25f }));

			ImGui::GetWindowDrawList()->AddCircle(radar.blip_pos[index], radar.blip_size / 2.0f,
				ImGui::GetColorU32(col));
		};

		if (configs.esp_radar.current.enabled)
		{
			ImGui::PushStyleColor(ImGuiCol_WindowBg, ImGuiCol_TitleBg);

			ImGui::SetNextWindowSize({ radar.radar_size, radar.radar_size });
			ImGui::Begin("##Radar", &configs.esp_radar.current.enabled, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoCollapse);
			ImGui::GetWindowDrawList()->PushClipRectFullScreen();

			ImGui::PopStyleColor(1);

			radar.radar_pos = 
			{ 
				ImGui::GetWindowPos().x + ImGui::GetWindowSize().x / 2.0f,
				ImGui::GetWindowPos().y + ImGui::GetWindowSize().y / 2.0f 
			};

			ImGui::GetWindowDrawList()->AddLine
			(
				{ radar.radar_pos.x - radar.radar_size / 2.0f + 1.0f, radar.radar_pos.y },
				{ radar.radar_pos.x + radar.radar_size / 2.0f - 1.0f, radar.radar_pos.y }, 
				ImGui::GetColorU32({ 0.50f, 0.50f, 0.50f, 0.50f })
			);

			ImGui::GetWindowDrawList()->AddLine
			(
				{ radar.radar_pos.x, radar.radar_pos.y - radar.radar_size / 2.0f },
				{ radar.radar_pos.x, radar.radar_pos.y + radar.radar_size / 2.0f - 1.0f }, 
				ImGui::GetColorU32({ 0.50f, 0.50f, 0.50f, 0.50f })
			);

			ImGui::GetWindowDrawList()->AddRectFilled
			(
				{ radar.radar_pos.x - 2.0f * main_gui.scaling_factor, radar.radar_pos.y - 2.0f * main_gui.scaling_factor }, 
				{ radar.radar_pos.x + 3.0f * main_gui.scaling_factor, radar.radar_pos.y + 3.0f * main_gui.scaling_factor },
				ImGui::GetColorU32({ 1.0f, 1.0f, 1.0f, 1.0f })
			);

			for (auto i{ 0 }; i < max_clients; i++)
			{
				if (target_list.entity_is_valid(i))
				{
					if (should_draw_index(i))
					{
						draw_radar_blip(i, entities[i].esp_color);
					}
				}
			}

			ImGui::End();
		}
	}
	/*
	//=====================================================================================
	*/
	void drawing_c::draw_crosshair()
	{
		auto& io = ImGui::GetIO();

		if (configs.esp_cross_hair.current.enabled)
		{
			if (!aimbot.aim_state.is_zooming)
			{
				ImGui::GetWindowDrawList()->AddLine
				(
					{ (io.DisplaySize.x / 2.0f) - (12.0f * main_gui.scaling_factor), (io.DisplaySize.y / 2.0f) - (1.0f * main_gui.scaling_factor) }, 
					{ (io.DisplaySize.x / 2.0f) - (4.0f * main_gui.scaling_factor), (io.DisplaySize.y / 2.0f) - (1.0f * main_gui.scaling_factor) }, 
					ImGui::GetColorU32(configs.color_cross_hair.current.color)
				);

				ImGui::GetWindowDrawList()->AddLine
				(
					{ (io.DisplaySize.x / 2.0f) + (3.0f * main_gui.scaling_factor), (io.DisplaySize.y / 2.0f) - (1.0f * main_gui.scaling_factor) }, 
					{ (io.DisplaySize.x / 2.0f) + (11.0f * main_gui.scaling_factor), (io.DisplaySize.y / 2.0f) - (1.0f * main_gui.scaling_factor) }, 
					ImGui::GetColorU32(configs.color_cross_hair.current.color)
				);

				ImGui::GetWindowDrawList()->AddLine
				(
					{ (io.DisplaySize.x / 2.0f) - (1.0f * main_gui.scaling_factor), (io.DisplaySize.y / 2.0f) - (12.0f * main_gui.scaling_factor) }, 
					{ (io.DisplaySize.x / 2.0f) - (1.0f * main_gui.scaling_factor), (io.DisplaySize.y / 2.0f) - (4.0f * main_gui.scaling_factor) }, 
					ImGui::GetColorU32(configs.color_cross_hair.current.color)
				);

				ImGui::GetWindowDrawList()->AddLine
				(
					{ (io.DisplaySize.x / 2.0f) - (1.0f * main_gui.scaling_factor), (io.DisplaySize.y / 2.0f) + (3.0f * main_gui.scaling_factor) }, 
					{ (io.DisplaySize.x / 2.0f) - (1.0f * main_gui.scaling_factor), (io.DisplaySize.y / 2.0f) + (11.0f * main_gui.scaling_factor) }, 
					ImGui::GetColorU32(configs.color_cross_hair.current.color)
				);
			}
		}
	}
	/*
	//=====================================================================================
	*/
	void drawing_c::draw_tracers()
	{
		for (auto& tracer : tracers)
		{
			if (tracer.world_to_screen_success)
			{
				ImGui::GetWindowDrawList()->AddLine
				(
					{ tracer.screen_hit_pos.x + (5.0f * main_gui.scaling_factor), tracer.screen_hit_pos.y + (5.0f * main_gui.scaling_factor) }, 
					{ tracer.screen_hit_pos.x + (-5.0f * main_gui.scaling_factor), tracer.screen_hit_pos.y + (-5.0f * main_gui.scaling_factor) }, 
					ImGui::GetColorU32(tracer.hit_outline_color), 
					3.0f
				);

				ImGui::GetWindowDrawList()->AddLine
				(
					{ tracer.screen_hit_pos.x + (5.0f * main_gui.scaling_factor), tracer.screen_hit_pos.y + (-5.0f * main_gui.scaling_factor) },
					{ tracer.screen_hit_pos.x + (-5.0f * main_gui.scaling_factor), tracer.screen_hit_pos.y + (5.0f * main_gui.scaling_factor) },
					ImGui::GetColorU32(tracer.hit_outline_color), 
					3.0f
				);

				ImGui::GetWindowDrawList()->AddLine
				(
					{ tracer.screen_hit_pos.x + (4.0f * main_gui.scaling_factor), tracer.screen_hit_pos.y + (4.0f * main_gui.scaling_factor) },
					{ tracer.screen_hit_pos.x + (-4.0f * main_gui.scaling_factor), tracer.screen_hit_pos.y + (-4.0f * main_gui.scaling_factor) },
					ImGui::GetColorU32(tracer.hit_color), 
					1.0f
				);

				ImGui::GetWindowDrawList()->AddLine
				(
					{ tracer.screen_hit_pos.x + (4.0f * main_gui.scaling_factor), tracer.screen_hit_pos.y + (-4.0f * main_gui.scaling_factor) },
					{ tracer.screen_hit_pos.x + (-4.0f * main_gui.scaling_factor), tracer.screen_hit_pos.y + (4.0f * main_gui.scaling_factor) },
					ImGui::GetColorU32(tracer.hit_color), 
					1.0f
				);

				ImGui::GetWindowDrawList()->AddLine(tracer.screen_start_pos, tracer.screen_hit_pos, ImGui::GetColorU32(tracer.line_color), 1.0f);
			}
		}
	}
	/*
	//=====================================================================================
	*/
	void drawing_c::draw_threat_warning()
	{
		if (configs.esp_threat_warning.current.enabled)
		{
			if (aimbot.aim_state.aim_target_acquired)
			{
				ImGui::GetWindowDrawList()->AddRectFilled
				(
					ImGui::GetCurrentWindow()->Rect().Min, 
					ImGui::GetCurrentWindow()->Rect().Max, 
					ImGui::GetColorU32(configs.color_threat_warning.current.color)
				);
			}
		}
	}
}

//=====================================================================================