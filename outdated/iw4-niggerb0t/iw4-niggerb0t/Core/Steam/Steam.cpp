//=====================================================================================

#include "../../StdAfx.hpp"

//=====================================================================================

namespace iw4
{
	steam_c steam;

	void steam_c::init()
	{
		while (!get_user)
			get_user = niggerware::utils::memory::get_export<user_t>("SteamUser", "steam_api.dll");

		while (!user)
			user = get_user();

		while (!get_friends)
			get_friends = niggerware::utils::memory::get_export<friends_t>("SteamFriends", "steam_api.dll");

		while (!friends)
			friends = get_friends();

		while (!get_user_stats)
			get_user_stats = niggerware::utils::memory::get_export<user_stats_t>("SteamUserStats", "steam_api.dll");

		while (!user_stats)
			user_stats = get_user_stats();
	}
	/*
	//=====================================================================================
	*/
	void steam_c::view_profile(std::uint64_t xuid)
	{
		if (friends)
		{
			friends->ActivateGameOverlayToUser("steamid", xuid);
		}
	}
	/*
	//=====================================================================================
	*/
	void steam_c::view_tracker(std::string ip)
	{
		if (friends)
		{
			friends->ActivateGameOverlayToWebPage(niggerware::utils::string::va("https://www.ip-tracker.org/lookup.php?ip=%s", ip.c_str()).c_str());
		}
	}
}

//=====================================================================================