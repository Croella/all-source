//=====================================================================================

#pragma once

#include "Notifications/imgui_notify.h"

//=====================================================================================

namespace iw4
{
	namespace notify
	{
		template<typename... parameters>
		static void fatal(std::string message, parameters... params)
		{
			functions::Com_Error(structures::err_fatal, message, params...);
		}

		template<typename... parameters>
		static void drop(std::string message, parameters... params)
		{
			functions::Com_Error(structures::err_drop, message, params...);
		}

		template<typename... parameters>
		static void error(std::string message, parameters... params)
		{
			ImGuiToast toast(ImGuiToastType_Error);

			toast.set_title("[ERROR]");
			toast.set_content(message.c_str(), params...);

			ImGui::InsertNotification(toast);
			functions::write_log("%s %s", toast.get_title(), toast.get_content());
		}

		template<typename... parameters>
		static void warning(std::string message, parameters... params)
		{
			ImGuiToast toast(ImGuiToastType_Warning);

			toast.set_title("[WARNING]");
			toast.set_content(message.c_str(), params...);

			ImGui::InsertNotification(toast);
			functions::write_log("%s %s", toast.get_title(), toast.get_content());
		}

		template<typename... parameters>
		static void info(std::string message, parameters... params)
		{
			ImGuiToast toast(ImGuiToastType_Info);

			toast.set_title("[INFO]");
			toast.set_content(message.c_str(), params...);

			ImGui::InsertNotification(toast);
			functions::write_log("%s %s", toast.get_title(), toast.get_content());
		}

		template<typename... parameters>
		static void success(std::string message, parameters... params)
		{
			ImGuiToast toast(ImGuiToastType_Success);

			toast.set_title("[SUCCESS]");
			toast.set_content(message.c_str(), params...);

			ImGui::InsertNotification(toast);
			functions::write_log("%s %s", toast.get_title(), toast.get_content());
		}

		template<typename... parameters>
		static void protection(std::string message, parameters... params)
		{
			ImGuiToast toast(ImGuiToastType_Success);

			toast.set_title("[PROTECTION]");
			toast.set_content(message.c_str(), params...);

			ImGui::InsertNotification(toast);
			functions::write_log("%s %s", toast.get_title(), toast.get_content());
		}
	}
}

//=====================================================================================