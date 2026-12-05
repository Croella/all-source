//=====================================================================================

#pragma once

#include "../Engine/Engine.hpp"

//=====================================================================================

namespace iw4
{
	constexpr auto materials_file = "Materials.nig";

	structures::material_s* Material_RegisterHandle_h(const char* name, std::int32_t imagetrack);
	typedef decltype(Material_RegisterHandle_h)* Material_RegisterHandle_t;
	extern Material_RegisterHandle_t Material_RegisterHandle_o;

	class materials_c
	{
	public:

		materials_c();
		~materials_c();

		using entry_t = std::string;
		std::vector<entry_t> entries;

		void refresh();
		void update();

		std::vector<entry_t>::iterator get_if_present(std::string entry);
		bool is_present(std::string entry);

		void add(entry_t entry);
		void remove(entry_t entry);

		void draw_modal_popup();
		void draw_tab_header();
	};

	extern materials_c materials;
}

//=====================================================================================