//=====================================================================================

#pragma once

#include "../Engine/Engine.hpp"

//=====================================================================================

namespace iw4
{
	class steam_c
	{
	public:

		ISteamUser* user;
		ISteamFriends* friends;
		ISteamUserStats* user_stats;

		void init();

		void view_profile(std::uint64_t xuid);
		void view_tracker(std::string ip);

	private:

		typedef decltype(SteamUser)* user_t;
		user_t get_user;

		typedef decltype(SteamFriends)* friends_t;
		friends_t get_friends;

		typedef decltype(SteamUserStats)* user_stats_t;
		user_stats_t get_user_stats;
	};

	extern steam_c steam;
}

//=====================================================================================
