#include <pch.h>
#include <cstdarg>

namespace controller
{
    namespace
    {
        utils::detour create_cmd_hook;
        utils::detour SEH_Localize_TextMessage_hook;

        float ComputeFrameDeltaSeconds()
        {
            static auto last = std::chrono::steady_clock::now();
            const auto now = std::chrono::steady_clock::now();
            const auto delta = std::chrono::duration<float>(now - last).count();
            last = now;
            return delta;
        }

        usercmd_s* CreateCmdHook(usercmd_s* result, const int localClientNum)
        {
            const auto frameDelta = ComputeFrameDeltaSeconds();

            const auto gamepadActive = localClientNum >= 0 && localClientNum < MAX_GPAD_COUNT
                && Gamepad::gpad_enabled.get<bool>()
                && Gamepad::UpdateAxesFromXInput(localClientNum);

            const auto isSelectingLocation = gamepadActive && Gamepad::FeedLocationSelectionInput(localClientNum, frameDelta);

            if (gamepadActive)
            {
                static bool buttonsBound = false;
                if (!buttonsBound)
                {
                    Gamepad::InitDefaultButtonBindings();
                    buttonsBound = true;
                }

                Gamepad::UpdateButtonsFromXInput(localClientNum);
            }

            const auto original = create_cmd_hook.invoke<usercmd_s*>(result, localClientNum);

            if (gamepadActive)
            {
                if (!isSelectingLocation)
                {
                    Gamepad::CL_GamepadMove(localClientNum, frameDelta, original);
                    Gamepad::ApplyWeaponHandButtonSwap(localClientNum, original);
                    Gamepad::ApplyPredictedReload(localClientNum, original);
                }

                Gamepad::UpdateVibration(localClientNum);
            }

            return original;
        }

		const char* SEH_LocalizeTextMessage_Hook(const char* pszInputBuffer, const char* pszMessageType, msgLocErrType_t errType)
		{
			const char* const original = SEH_Localize_TextMessage_hook.invoke<char*>(pszInputBuffer, pszMessageType, errType);

			if (Gamepad::gpad_enabled.get<bool>() && !Gamepad::gpad_present.get<bool>() && pszInputBuffer && std::strcmp(pszInputBuffer, "PLATFORM_RELOAD") == 0)
			{
				static std::string buffer;
				buffer = "\x03\x20";
				buffer += original ? original : "";
				return buffer.c_str();
			}

			return original;
		}

        class component final : public component_interface
        {
        public:
            void post_startup() override
            {
                Gamepad::InitDvars();
                Gamepad::LoadDvars();
                Gamepad::InitDefaultAxisBindings();

                create_cmd_hook.attach(reinterpret_cast<void*>(CreateCmd.get()), reinterpret_cast<void*>(&CreateCmdHook));
				SEH_Localize_TextMessage_hook.attach(reinterpret_cast<void*>(SEH_LocalizeTextMessage.get()), reinterpret_cast<void*>(&SEH_LocalizeTextMessage_Hook));
            }

            void pre_shutdown() override
            {
                create_cmd_hook.leak();
                SEH_Localize_TextMessage_hook.leak();
                Gamepad::RestoreButtonBindings();
                Gamepad::StopVibration();
            }
        };
    }
}

REGISTER_COMPONENT(controller::component)
