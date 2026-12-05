//=====================================================================================

#pragma once

#include "../Engine/Engine.hpp"

//=====================================================================================

namespace iw4
{
	constexpr auto blacklist_file = "Blacklist.nig";

	class black_list_c
	{
	public:

		black_list_c();

		struct entry_s
		{
			niggerware::utils::misc::ipv4_c ip_address;
			std::string name;
			std::string last_encountered = "Never";

			entry_s() {}

			entry_s(niggerware::utils::misc::ipv4_c ip_address, std::string name = "")
			{
				this->ip_address = ip_address;
				this->name = name;
			}
		};

		std::vector<entry_s> entries;
		niggerware::utils::misc::timer_c process_timer;

		void refresh();
		void update();

		std::vector<entry_s>::iterator get_if_present(niggerware::utils::misc::ipv4_c entry);

		bool is_present(niggerware::utils::misc::ipv4_c entry);
		bool is_in_session(niggerware::utils::misc::ipv4_c entry);

		void add(entry_s entry);
		void remove(entry_s entry);

		void process();

		void draw_modal_popup();
		void draw_menu_tab();
	};

	extern black_list_c black_list;
}

//=====================================================================================