//=====================================================================================

#include "../../StdAfx.hpp"

//=====================================================================================

namespace iw4
{
	materials_c materials;

	Material_RegisterHandle_t Material_RegisterHandle_o = std::recast<Material_RegisterHandle_t>(offsets::Material_RegisterHandle);

	materials_c::materials_c()
	{
		refresh();

		niggerware::utils::hook::attach(Material_RegisterHandle_o, Material_RegisterHandle_h);
	}
	/*
	//=====================================================================================
	*/
	materials_c::~materials_c()
	{
		niggerware::utils::hook::detach(Material_RegisterHandle_o, Material_RegisterHandle_h);
	}
	/*
	//=====================================================================================
	*/
	void materials_c::refresh()
	{
		entries.clear();

		if (auto j{ niggerware::utils::file::json_read(materials_file) }; j.is_array())
		{
			for (auto& [key, value] : j.items())
			{
				std::string name;
				niggerware::utils::file::json_get(value, {}, name);

				entries.push_back(name);
			}
		}
	}
	/*
	//=====================================================================================
	*/
	void materials_c::update()
	{
		niggerware::utils::file::json j;

		for (auto& entry : entries)
		{
			j += entry;
		}

		niggerware::utils::file::json_write(materials_file, j);
	}
	/*
	//=====================================================================================
	*/
	std::vector<materials_c::entry_t>::iterator materials_c::get_if_present(std::string entry)
	{
		return std::find_if(entries.begin(), entries.end(), [&](const entry_t& a)
		{
			return niggerware::utils::string::is_equal(entry, a, false);
		});
	}
	/*
	//=====================================================================================
	*/
	bool materials_c::is_present(std::string entry)
	{
		if (auto it{ get_if_present(entry) }; it != entries.end())
		{
			return true;
		}

		return false;
	}
	/*
	//=====================================================================================
	*/
	void materials_c::add(entry_t entry)
	{
		if (functions::are_valid_material_chars(entry) && !is_present(entry))
		{
			entries.push_back(entry);

			update();
		}
	}
	/*
	//=====================================================================================
	*/
	void materials_c::remove(entry_t entry)
	{
		entries.erase(std::remove_if(entries.begin(), entries.end(), [&](const entry_t& a)
		{
			return niggerware::utils::string::is_equal(entry, a, false);
		}), entries.end());

		update();
	}
	/*
	//=====================================================================================
	*/
	void materials_c::draw_modal_popup()
	{
		auto& style = ImGui::GetStyle();

		if (ImGui::BeginPopupModal("Add To Materials", nullptr, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoCollapse))
		{
			ImGui::PushItemWidth(250.0f * main_gui.scaling_factor);

			ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
			ImGui::Text("Text:");
			ImGui::PopStyleColor();

			static char temp_text[32] = { 0 };
			ImGui::InputText("##text", temp_text, sizeof(temp_text));

			ImGui::PopItemWidth();

			ImGui::Indent(150.0f * main_gui.scaling_factor - style.ItemSpacing.x);
			if (ImGui::Button("OK", { 50.0f * main_gui.scaling_factor, 0.0f }))
			{
				if (temp_text[0])
				{
					add(temp_text);
				}
				ImGui::CloseCurrentPopup();
			}
			ImGui::SameLine();
			if (ImGui::Button("Cancel", { 50.0f * main_gui.scaling_factor, 0.0f }))
			{
				ImGui::CloseCurrentPopup();
			}
			ImGui::Unindent(150.0f * main_gui.scaling_factor - style.ItemSpacing.x);
			ImGui::EndPopup();
		}
	}
	/*
	//=====================================================================================
	*/
	void materials_c::draw_tab_header()
	{
		auto& style = ImGui::GetStyle();

		if (ImGui::CollapsingHeader("Materials"))
		{
			ImGui::Checkbox(configs.material_flip.name.c_str(), &configs.material_flip.current.enabled);

			auto combo_width = (ImGui::GetContentRegionAvailWidth() - style.ItemSpacing.x) / 2.0f;

			ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
			ImGui::Text(configs.material_width.name.c_str()); ImGui::SameLine(style.WindowPadding.x + combo_width + style.ItemSpacing.x); ImGui::Text(configs.material_height.name.c_str());
			ImGui::PopStyleColor();

			ImGui::PushItemWidth(combo_width);

			if (ImGui::InputInt("##width", &configs.material_width.current.integer))
			{
				configs.material_width.current.integer = std::max(configs.material_width.current.integer, configs.material_width.domain.integer.min);
				configs.material_width.current.integer = std::min(configs.material_width.current.integer, configs.material_width.domain.integer.max);
			}

			ImGui::SameLine();

			if (ImGui::InputInt("##height", &configs.material_height.current.integer))
			{
				configs.material_height.current.integer = std::max(configs.material_height.current.integer, configs.material_height.domain.integer.min);
				configs.material_height.current.integer = std::min(configs.material_height.current.integer, configs.material_height.domain.integer.max);
			}

			ImGui::PopItemWidth();

			static char temp_filter[256] = { 0 };
			std::vector<entry_t> filtered_entries;
			for (auto& entry : entries)
			{
				if (!std::strlen(temp_filter) || niggerware::utils::string::does_contain(entry, temp_filter, false))
				{
					filtered_entries.push_back(entry);
				}
			}

			std::sort(filtered_entries.begin(), filtered_entries.end());

			ImGui::PushItemWidth(ImGui::GetContentRegionAvailWidth());
			if (ImGui::ListBoxHeader("##materials", filtered_entries.size(), 10))
			{
				for (auto& entry : filtered_entries)
				{
					ImGui::Selectable(entry.c_str(), false, ImGuiSelectableFlags_Disabled);

					if (ImGui::BeginPopupContextItem(entry.c_str()))
					{
						if (ImGui::MenuItem("Set As Name"))
						{
							hooks.set_user_name(functions::CL_AddMessageIcon(entry, configs.material_width.current.integer, configs.material_height.current.integer, configs.material_flip.current.enabled));
						}

						if (ImGui::MenuItem("Print In Chat"))
						{
							functions::Cbuf_AddText(niggerware::utils::string::va("say \"%s\"", functions::CL_AddMessageIcon(entry, configs.material_width.current.integer, configs.material_height.current.integer, configs.material_flip.current.enabled).c_str()));
						}

						if (ImGui::MenuItem("Remove Material"))
						{
							remove(entry);
						}

						ImGui::Separator();

						if (ImGui::MenuItem("Copy Text"))
						{
							ImGui::LogToClipboard();
							ImGui::LogText(functions::CL_AddMessageIcon(entry, configs.material_width.current.integer, configs.material_height.current.integer, configs.material_flip.current.enabled).c_str());
							ImGui::LogFinish();
						}

						ImGui::EndPopup();
					}
				}

				ImGui::ListBoxFooter();
			} ImGui::PopItemWidth();

			auto open_modal_popup = false;
			ImGui::PushItemWidth(304.0f * main_gui.scaling_factor);
			ImGui::InputTextEx("##filter", "Filter material names...", temp_filter, sizeof(temp_filter), {}, ImGuiInputTextFlags_CharsNoBlank); ImGui::SameLine();
			ImGui::PopItemWidth();

			if (ImGui::Button("Add Manually", { 85.0f * main_gui.scaling_factor, 0.0f }))
			{
				open_modal_popup = true;
			} ImGui::SameLine();

			if (ImGui::Button("Refresh List", { 85.0f * main_gui.scaling_factor, 0.0f }))
			{
				refresh();
			}

			if (open_modal_popup)
			{
				ImGui::OpenPopup("Add To Materials");
			}

			draw_modal_popup();
		}
	}
	/*
	//=====================================================================================
	*/
	structures::material_s* Material_RegisterHandle_h(const char* name, std::int32_t imagetrack)
	{
		materials.add(name);

		return Material_RegisterHandle_o(name, imagetrack);
	}
}

//=====================================================================================