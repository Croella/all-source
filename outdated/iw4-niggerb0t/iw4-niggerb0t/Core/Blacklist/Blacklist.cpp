//=====================================================================================

#include "../../StdAfx.hpp"

//=====================================================================================

namespace iw4
{
	black_list_c black_list;

	black_list_c::black_list_c()
	{
		refresh();
	}
	/*
	//=====================================================================================
	*/
	void black_list_c::refresh()
	{
		entries.clear();

		if (auto j{ niggerware::utils::file::json_read(blacklist_file) }; j.is_object())
		{
			for (auto& [key, value] : j.items())
			{
				std::string name;
				niggerware::utils::file::json_get(value, { "Name" }, name);

				std::string last_encountered;
				niggerware::utils::file::json_get(value, { "LastEncountered" }, last_encountered);

				entry_s entry;

				entry.ip_address = key;
				entry.name = name;
				entry.last_encountered = last_encountered;

				if (entry.ip_address.is_valid())
				{
					entries.push_back(entry);
				}
			}
		}
	}
	/*
	//=====================================================================================
	*/
	void black_list_c::update()
	{
		niggerware::utils::file::json j;

		for (auto& entry : entries)
		{
			j[entry.ip_address.to_string()] =
			{
				{ "Name", entry.name },
				{ "LastEncountered", entry.last_encountered },
			};
		}

		niggerware::utils::file::json_write(blacklist_file, j);
	}
	/*
	//=====================================================================================
	*/
	std::vector<black_list_c::entry_s>::iterator black_list_c::get_if_present(niggerware::utils::misc::ipv4_c entry)
	{
		return std::find_if(entries.begin(), entries.end(), [&](const entry_s& a)
		{
			return entry.is_equal(a.ip_address);
		});
	}
	/*
	//=====================================================================================
	*/
	bool black_list_c::is_present(niggerware::utils::misc::ipv4_c entry)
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
	bool black_list_c::is_in_session(niggerware::utils::misc::ipv4_c entry)
	{
		for (auto i{ 0 }; i < max_clients; i++)
		{
			if (!functions::is_client_valid(i))
				continue;

			if (functions::get_client_ip_address(i).is_equal(entry))
				return true;
		}

		return false;
	}
	/*
	//=====================================================================================
	*/
	void black_list_c::add(entry_s entry)
	{
		if (entry.ip_address.is_valid() && !is_present(entry.ip_address))
		{
			entries.push_back(entry);

			update();
		}
	}
	/*
	//=====================================================================================
	*/
	void black_list_c::remove(entry_s entry)
	{
		entries.erase(std::remove_if(entries.begin(), entries.end(), [&](const entry_s& a)
		{
			return entry.ip_address.is_equal(a.ip_address);
		}), entries.end());

		update();
	}
	/*
	//=====================================================================================
	*/
	void black_list_c::process()
	{
		if (process_timer.expired())
		{
			for (auto i{ 0 }; i < max_clients; i++)
			{
				if (functions::is_client_valid(i))
				{
					auto ip_address = functions::get_client_ip_address(i);
					if (auto entry{ get_if_present(ip_address) }; entry != entries.end())
					{
						auto name = functions::get_client_name(i);
						if (niggerware::utils::string::is_not_equal(entry->name, name))
						{
							entry->name = name;

							update();
						}

						auto last_encountered = niggerware::utils::misc::get_current_time();
						if (niggerware::utils::string::is_not_equal(entry->last_encountered, last_encountered))
						{
							entry->last_encountered = last_encountered;

							update();
						}
					}
				}
			}

			process_timer.reset(1s);
		}
	}
	/*
	//=====================================================================================
	*/
	void black_list_c::draw_modal_popup()
	{
		auto& style = ImGui::GetStyle();

		if (ImGui::BeginPopupModal("Add To Blacklist", nullptr, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoCollapse))
		{
			ImGui::PushItemWidth(250.0f * main_gui.scaling_factor);

			ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
			ImGui::Text("Name:");
			ImGui::PopStyleColor();

			static char temp_name[32] = { 0 };
			ImGui::InputText("##name", temp_name, sizeof(temp_name));

			ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);
			ImGui::Text("IP Address:");
			ImGui::PopStyleColor();

			static char temp_ip_address[16] = { 0 };
			ImGui::InputText("##ipaddress", temp_ip_address, sizeof(temp_ip_address), ImGuiInputTextFlags_CharsIPAddress | ImGuiInputTextFlags_CharsNoBlank);

			ImGui::PopItemWidth();

			ImGui::Indent(150.0f * main_gui.scaling_factor - style.ItemSpacing.x);
			if (ImGui::Button("OK", { 50.0f * main_gui.scaling_factor, 0.0f }))
			{
				if (temp_ip_address[0] && temp_name[0])
				{
					add({ std::string(temp_ip_address), temp_name });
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
	void black_list_c::draw_menu_tab()
	{
		if (ImGui::BeginTabItem("Blacklist"))
		{
			static char temp_filter[256] = { 0 };
			std::vector<entry_s*> filtered_entries;
			for (auto& entry : entries)
			{
				if
				(
					!std::strlen(temp_filter) ||
					niggerware::utils::string::does_contain(entry.name, temp_filter, false) ||
					niggerware::utils::string::does_contain(entry.last_encountered, temp_filter, false) ||
					niggerware::utils::string::does_contain(entry.ip_address.to_string(), temp_filter, false)
				)
				{
					filtered_entries.push_back(&entry);
				}
			}

			auto open_modal_popup = false;
			ImGui::PushItemWidth(304.0f * main_gui.scaling_factor);
			ImGui::InputTextEx("##filter", "Filter blacklist entries...", temp_filter, sizeof(temp_filter), {}, ImGuiInputTextFlags_None); ImGui::SameLine();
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
				ImGui::OpenPopup("Add To Blacklist");
			}

			draw_modal_popup();

			ImGui::Columns(3, "BlackList");
			ImGui::Separator();

			ImGui::PushStyleColor(ImGuiCol_Text, ImGuiCol_TextDisabled);

			ImGui::Text("Name:"); ImGui::NextColumn();
			ImGui::Text("Last Encountered:"); ImGui::NextColumn();
			ImGui::Text("IP Address:"); ImGui::NextColumn();

			ImGui::PopStyleColor();

			for (auto i{ 0u }; i < filtered_entries.size(); i++)
			{
				auto entry = filtered_entries[i];

				auto item_id = niggerware::utils::string::va("entry##%u", i);
				auto in_current_session = is_in_session({ entry->ip_address });

				ImGui::Separator();
				ImGui::PushID(item_id.c_str());

				if (in_current_session)
				{
					ImGui::PushStyleColor(ImGuiCol_Text, { 0.3f, 1.0f, 0.3f, 1.0f });
					ImGui::Selectable(entry->name.c_str(), false, ImGuiSelectableFlags_SpanAllColumns);
					ImGui::PopStyleColor();
				}
				else
				{
					ImGui::Selectable(entry->name.c_str(), false, ImGuiSelectableFlags_SpanAllColumns);
				}

				if (ImGui::BeginPopupContextItem(item_id.c_str()))
				{
					if (ImGui::MenuItem("View Tracker"))
					{
						steam.view_tracker(entry->ip_address.to_string());
						main_gui.show_window = false;
					}

					if (ImGui::MenuItem("Remove From Black List"))
					{
						remove({ entry->ip_address });
					}

					ImGui::Separator();

					if (ImGui::MenuItem("Copy Name"))
					{
						ImGui::LogToClipboard();
						ImGui::LogText(entry->name.c_str());
						ImGui::LogFinish();
					}

					if (ImGui::MenuItem("Copy Last Encountered"))
					{
						ImGui::LogToClipboard();
						ImGui::LogText(entry->last_encountered.c_str());
						ImGui::LogFinish();
					}

					if (ImGui::MenuItem("Copy IP Address"))
					{
						ImGui::LogToClipboard();
						ImGui::LogText(entry->ip_address.to_string().c_str());
						ImGui::LogFinish();
					}

					ImGui::EndPopup();
				} ImGui::NextColumn();

				if (in_current_session)
				{
					ImGui::PushStyleColor(ImGuiCol_Text, { 0.3f, 1.0f, 0.3f, 1.0f });
					ImGui::Selectable(entry->last_encountered.c_str(), false, ImGuiSelectableFlags_SpanAllColumns);
					ImGui::PopStyleColor();
				}
				else
				{
					ImGui::Selectable(entry->last_encountered.c_str(), false, ImGuiSelectableFlags_SpanAllColumns);
				}

				ImGui::OpenPopupOnItemClick(item_id.c_str());
				ImGui::NextColumn();

				if (in_current_session)
				{
					ImGui::PushStyleColor(ImGuiCol_Text, { 0.3f, 1.0f, 0.3f, 1.0f });
					ImGui::Selectable(entry->ip_address.to_string().c_str(), false, ImGuiSelectableFlags_SpanAllColumns);
					ImGui::PopStyleColor();
				}
				else
				{
					ImGui::Selectable(entry->ip_address.to_string().c_str(), false, ImGuiSelectableFlags_SpanAllColumns);
				}

				ImGui::OpenPopupOnItemClick(item_id.c_str());
				ImGui::NextColumn();

				ImGui::PopID();
			}

			ImGui::Columns(1);
			ImGui::Separator();
			ImGui::EndTabItem();
		}
	}
}

//=====================================================================================