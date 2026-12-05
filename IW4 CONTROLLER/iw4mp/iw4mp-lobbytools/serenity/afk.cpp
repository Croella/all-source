#include <pch.h>
#include <unordered_set>

namespace afk
{
    namespace
    {
        constexpr size_t kClientOffset = 344;
        constexpr size_t kInactivityDeadlineOffset = 0x33E8;
        constexpr size_t kInactivityWarnedOffset = 0x33EC;

        constexpr int kRefreshSeconds = 30;

        std::unordered_set<int> g_afkClients;

        char* GetClientBase(int clientNum)
        {
            auto* const count = g_svsClientCount.get();
            auto* const entities = g_entities.get();
            if (!count || !entities || clientNum < 0 || clientNum >= *count)
            {
                return nullptr;
            }

            return reinterpret_cast<char*>(entities[clientNum].client);
        }
    }

    bool Toggle(gentity_s* ent)
    {
        if (!ent->client)
        {
            return false;
        }

        const auto clientNum = static_cast<int>(ent - g_entities.get());
        const auto it = g_afkClients.find(clientNum);
        if (it != g_afkClients.end())
        {
            g_afkClients.erase(it);
            ent->client->flags = PM_NORMAL;
            SV_GameSendServerCommand(clientNum, SV_CMD_CAN_IGNORE, "c \"You are no longer ^2AFK^7\"");
            return false;
        }

        g_afkClients.insert(clientNum);
        ent->client->flags = PM_MPVIEWER;
        SV_GameSendServerCommand(clientNum, SV_CMD_CAN_IGNORE, "c \"You are now ^1AFK^7\"");
        return true;
    }

    class component final : public component_interface
    {
    public:
        void post_startup() override
        {
            scheduler::loop([]()
            {
                auto* const time = svs_time.get();
                if (!time)
                {
                    return;
                }

                for (auto it = g_afkClients.begin(); it != g_afkClients.end();)
                {
                    char* const client = GetClientBase(*it);
                    if (!client)
                    {
                        it = g_afkClients.erase(it); // no longer connected
                        continue;
                    }

                    *reinterpret_cast<int*>(client + kInactivityDeadlineOffset) = *time + kRefreshSeconds * 1000;
                    *reinterpret_cast<int*>(client + kInactivityWarnedOffset) = 0;
                    ++it;
                }
            }, scheduler::async, std::chrono::milliseconds(1000));
        }

        void pre_shutdown() override
        {
            g_afkClients.clear();
        }
    };
}

REGISTER_COMPONENT(afk::component)
