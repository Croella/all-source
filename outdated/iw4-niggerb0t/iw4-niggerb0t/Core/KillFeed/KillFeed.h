//=====================================================================================

#pragma once

#include "../Engine/Engine.hpp"

//=====================================================================================

namespace iw4
{
	extern std::int32_t event_param;
	extern structures::entity_state_s* entity_state;

	void CG_Obituary_h();
	typedef decltype(CG_Obituary_h)* CG_Obituary_t;
	extern CG_Obituary_t CG_Obituary_o;

	class kill_feed_c
	{
	public:

		kill_feed_c();
		~kill_feed_c();

		std::string get_death_icon(std::int32_t eventparm);
		void CG_Obituary(std::int32_t eventparm, structures::entity_state_s* entitystate);
	};

	extern kill_feed_c kill_feed;
}

//=====================================================================================