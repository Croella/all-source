//=====================================================================================

#pragma once

#include "../Engine/Engine.hpp"

//=====================================================================================

namespace iw4
{
	class packets_c
	{
	public:

		ImVec3 tea_bag_pos, final_angles;
		niggerware::utils::misc::timer_c tea_bag_timer;

		void process_packets(structures::usercmd_s* oldcmd, structures::usercmd_s* currentcmd, structures::usercmd_s* newcmd);
		void process_packets(structures::usercmd_s* currentcmd);

		void set_final_angles(structures::usercmd_s* usercmd);
		bool is_packet_choked(structures::usercmd_s* usercmd);
	};

	extern packets_c packets;
}

//=====================================================================================