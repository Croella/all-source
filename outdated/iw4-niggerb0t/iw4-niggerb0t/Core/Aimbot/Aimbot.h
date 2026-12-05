//=====================================================================================

#pragma once

#include "../Engine/Engine.hpp"

//=====================================================================================

namespace iw4
{
	class aimbot_c
	{
	public:

		struct aim_state_s
		{
			bool is_akimbo, aim_target_acquired, anti_aim_target_acquired, is_zooming, is_locked_on, is_auto_aiming, is_auto_zooming, is_auto_firing;
			std::chrono::milliseconds current_aim_time, current_aim_delay, current_zoom_delay, current_fire_delay;
			std::chrono::time_point<std::chrono::high_resolution_clock> delta_timer;
			std::int32_t aim_target_num, last_aim_target_num, anti_aim_target_num;
			ImVec3 world_aim_pos, aim_angles, anti_aim_angles;
			ImVec2 screen_aim_pos;

			void reset()
			{
				aim_target_num = -1;
				anti_aim_target_num = -1;
			}
		} aim_state;

		void standard_aim();
		void silent_aim(structures::usercmd_s* usercmd);
		void mouse_aim(ImVec2 position);
		void manual_fire(structures::usercmd_s* oldcmd, structures::usercmd_s* currentcmd, structures::usercmd_s* newcmd);
		void auto_fire(structures::usercmd_s* usercmd);
		void set_aim_state();
	};

	extern aimbot_c aimbot;
}

//=====================================================================================
