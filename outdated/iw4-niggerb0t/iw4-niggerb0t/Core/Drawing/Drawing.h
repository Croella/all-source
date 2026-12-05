//=====================================================================================

#pragma once

#include "../Engine/Engine.hpp"

//=====================================================================================

namespace iw4
{
	class drawing_c
	{
	public:

		struct tracer_s
		{
			bool world_to_screen_success;
			ImVec2 screen_hit_pos, screen_start_pos;
			ImVec3 world_hit_pos, world_start_pos;
			ImVec4 hit_outline_color, hit_color, line_color;
			std::float_t hit_outline_alpha, hit_alpha, line_alpha;
			std::chrono::time_point<std::chrono::high_resolution_clock> start_time;
		};

		std::vector<tracer_s> tracers;

		struct compass_s
		{
			std::float_t compass_size, arrow_size;
			ImVec2 compass_pos, arrow_pos[max_clients];
		} compass;

		struct radar_s
		{
			std::float_t radar_scale = 10.0f, radar_size, blip_size;
			ImVec2 radar_pos, blip_pos[max_clients];
		} radar;

		struct world_space_s
		{
			ImVec3 bones[structures::bone_max], box_corners[8], shield[8], center;
			std::vector<ImVec3> multi_points;

			void reset()
			{
				multi_points.clear();
			}
		};

		struct screen_space_s
		{
			ImVec2 bones[structures::bone_max], box_corners[8], shield[8], center, box_pos, box_size, lower_point, upper_point;
			std::vector<ImVec2> multi_points;
			std::float_t scale;

			void reset()
			{
				multi_points.clear();
			}
		};

		struct entities_s
		{
			bool is_visible, is_enemy, world_to_screen_success;
			ImVec4 esp_color, esp_text_color, esp_outline_color, shield_bounding_box_color, multi_points_color, multi_points_outline_color, aim_pos_color, aim_pos_outline_color;
			structures::bounds_s bounds;
			structures::orientation_s orient;
			std::string weapon_name;

			world_space_s world_space;
			screen_space_s screen_space;

			void reset()
			{
				is_visible = false;
				is_enemy = false;
				world_to_screen_success = false;

				world_space.reset();
				screen_space.reset();
			}
		} entities[max_entities];

		void draw_border(ImVec2 position, ImVec2 dimentions, bool fill, ImVec4 col);
		void draw_border(ImVec2 corners2d[8], ImVec4 col);
		void draw_corners(ImVec2 position, ImVec2 dimentions, std::float_t length, bool fill, ImVec4 col);
		void draw_corners(ImVec2 corners2d[8], std::float_t length, ImVec4 col);
		void draw_bones(ImVec2 bones2d[structures::bone_max], ImVec4 col);
		void draw_bones(ImVec2 bones2d[structures::bone_max], ImVec4 col, ImVec4 outlinecol);
		void draw_line(ImVec2 a, ImVec2 b, ImVec4 col);
		void draw_string(std::string text, ImVec2 position, ImVec4 col, ImVec4 outlinecol);
		void draw_multi_points(std::vector<ImVec2> multipoints, ImVec4 col, ImVec4 outlinecol);
		void draw_aim_pos(ImVec2 position, ImVec4 col, ImVec4 outlinecol);
		void draw_client(structures::centity_s* entity, ImVec2 bones2d[structures::bone_max], ImVec2 corners2d[8], ImVec2 center, std::float_t scale, std::float_t distance, std::string name, ImVec4 col, ImVec4 textcol, ImVec4 outlinecol);
		void draw_entity(ImVec2 corners2d[8], std::string name, ImVec2 center, std::float_t distance, ImVec4 col, ImVec4 textcol, ImVec4 outlinecol);
		bool calculate_box(ImVec3 bones3d[structures::bone_max], ImVec2 bones2d[structures::bone_max], ImVec2* position, ImVec2* dimentions);
		bool calculate_box(structures::centity_s* entity, ImVec3 center, ImVec3 corners3d[8], ImVec2 corners2d[8]);
		void get_esp_color(std::int32_t index);
		void get_esp_text_color(std::int32_t index);
		void get_esp_outline_color(std::int32_t index);
		void get_shield_bounding_box_color(std::int32_t index);
		void get_multi_points_color(std::int32_t index);
		void get_multi_points_outline_color(std::int32_t index);
		void get_aim_pos_color(std::int32_t index);
		void get_aim_pos_outline_color(std::int32_t index);
		void calculate_colors();
		void calculate_tracers();
		bool should_draw_index(std::int32_t index);
		void get_information();
		bool setup_world_space(std::int32_t index);
		void setup_screen_space(std::int32_t index);
		void draw_esp();
		void draw_compass();
		void draw_radar();
		void draw_crosshair();
		void draw_tracers();
		void draw_threat_warning();
	};

	extern drawing_c drawing;
}

//=====================================================================================