//=====================================================================================

#pragma once

#include "../Engine/Engine.hpp"

//=====================================================================================

namespace iw4
{
	constexpr auto shitlist_file = "Shitlist.nig";

	constexpr auto online_check_interval = 1s;
	constexpr auto online_check_timeout = 5s;

	class shit_list_c
	{
	public:

		shit_list_c();

		enum action_flags_e
		{
			action_flag_none,
			action_flag_crash = 1 << 0,
			action_flag_migrate = 1 << 1,
			action_flag_immobilize = 1 << 2,
			action_flag_kick = 1 << 3,
			action_flag_multipoint = 1 << 4,
			action_flag_prioritize = 1 << 5,
			action_flag_ignore = 1 << 6,
		};

		struct entry_s
		{
			std::uint64_t xuid;
			std::string name;

			std::string last_encountered = "Never";
			std::uint32_t flags = action_flag_none;

			niggerware::utils::misc::ipv4_c ip_address;
			structures::netadr_s netadr;

			niggerware::utils::misc::timer_c interval;
			niggerware::utils::misc::timer_c timeout;

			bool is_online = false;

			entry_s() {}

			entry_s(std::uint64_t xuid, std::string name = "", niggerware::utils::misc::ipv4_c ip_address = {})
			{
				this->xuid = xuid;
				this->name = name;
				this->ip_address = ip_address;
			}

			auto identity()
			{
				return niggerware::utils::string::va("%s (%s) [%llu]", name.c_str(), ip_address.to_string().c_str(), xuid);
			}
		};

		std::vector<entry_s> entries;
		niggerware::utils::misc::timer_c process_timer;

		void refresh();
		void update();

		std::vector<entry_s>::iterator get_if_present(std::uint64_t entry);
		std::vector<entry_s>::iterator get_if_present(structures::netadr_s entry);

		bool is_present(std::uint64_t entry);
		bool is_present(structures::netadr_s entry);

		bool is_in_session(std::uint64_t entry);
		bool is_in_session(structures::netadr_s entry);

		void add(entry_s entry);
		void remove(entry_s entry);

		void process();
		void draw_modal_popup();
		void draw_menu_tab();
	};

	extern shit_list_c shit_list;
}

//=====================================================================================