//=====================================================================================

#include "../../StdAfx.hpp"

//=====================================================================================

namespace iw4
{
	stats_c stats;

	void stats_c::set_rank(std::int32_t value)
	{
		structures::get_player_stats()->experience = xp_for_level[value];

		upload();
	}
	/*
	//=====================================================================================
	*/
	void stats_c::set_prestige(std::int32_t value)
	{
		structures::get_player_stats()->prestige = value;

		upload();
	}
	/*
	//=====================================================================================
	*/
	void stats_c::unlock_all()
	{
		niggerware::utils::memory::fill(&structures::get_player_stats()->challenges, 11, sizeof(structures::get_player_stats()->challenges));

		upload();
	}
	/*
	//=====================================================================================
	*/
	void stats_c::reset()
	{
		functions::LiveStorage_ResetStats();

		upload();
	}
	/*
	//=====================================================================================
	*/
	void stats_c::upload()
	{
		functions::LiveStorage_StatsWriteNeeded();
		functions::LiveStorage_UploadStats();
	}
}

//=====================================================================================