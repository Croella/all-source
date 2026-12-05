#include <pch.h>

namespace chat
{
    namespace
    {
        utils::detour g_say_hook;

        std::vector<std::tuple<const char*, const char*, std::function<void(gentity_s* ent)>>> g_say_callbacks{
            { "stuck", "all", [](gentity_s* ent) {
                if (ent->client)
                {
                    ent->client->ps.origin[2] += 60.f;
                }
            } },
            { "afk", "all", [](gentity_s* ent) { afk::Toggle(ent); } },
            { "care", "all", [](gentity_s* ent) { gscr::givekillstreak(ent, "airdrop"); } },
            { "pred", "all", [](gentity_s* ent) { gscr::givekillstreak(ent, "predator_missile"); } },
            { "uav", "all", [](gentity_s* ent) { gscr::givekillstreak(ent, "uav"); } },
            { "airstrike", "all", [](gentity_s* ent) { gscr::givekillstreak(ent, "precision_airstrike"); } },
            { "sentry", "all", [](gentity_s* ent) { gscr::givekillstreak(ent, "sentry"); } },
            { "emp", "all", [](gentity_s* ent) {
                if (gscr::GetHostEntityNum() == ent->s.number)
                {
                    gscr::givekillstreak(ent, "emp");
                }
            } },
            { "ac130", "all", [](gentity_s* ent) {
                if (gscr::GetHostEntityNum() == ent->s.number)
                {
                    gscr::givekillstreak(ent, "ac130");
                }
            } },
            { "last", "dm", [](gentity_s* ent) {
                if (gscr::GetHostEntityNum() == ent->s.number)
                {
                    // give last
                }
            } },
            { "fastreload", "all", [](gentity_s* ent) {
                if(gscr::hasperk(ent, "specialty_fastreload"))
                    gscr::unsetperk(ent, "specialty_fastreload");
                else
                    gscr::setperk(ent, "specialty_fastreload");
            } },
        };

        void G_SayHook(gentity_s* ent, const int mode, const int forceOverride)
        {
            const auto clientNum = static_cast<int>(ent - g_entities.get());
            std::string message = Cmd_ArgsFrom(forceOverride == 0 ? 1 : 0);

            const unsigned int hostEntNum = gscr::GetHostEntityNum();
            gentity_s* const hostEnt = (hostEntNum != gscr::kInvalidClientNum) ? &g_entities.get()[hostEntNum] : nullptr;
            if (hostEnt && hostEnt->client && ent->client && hostEnt->client->sess.cs.team == ent->client->sess.cs.team)
            {
                if (message.size() > 1 && (message.substr(1).starts_with("!") || message.substr(1).starts_with("/")))
                {
                    const dvar_t* const gametypeDvar = Dvar_FindVar("g_gametype");
                    for (const auto& [command, gametype, callback] : g_say_callbacks)
                    {
                        if (gametypeDvar && gametypeDvar->current.string && (gametype == "all" || !strcmp(gametypeDvar->current.string, gametype)))
                        {
                            if (message.size() > 2 && message.substr(2) == command)
                            {
                                callback(ent);
                                return;
                            }
                        }
                    }
                }
            }

            g_say_hook.invoke<void>(ent, mode, forceOverride);
        }
    }

    class component final : public component_interface
    {
    public:
        void post_startup() override
        {
            g_say_hook.attach(reinterpret_cast<void*>(G_Say.get()), reinterpret_cast<void*>(&G_SayHook));
        }

        void pre_shutdown() override
        {
            g_say_hook.leak();
            g_say_callbacks.clear();
        }
    };
}

REGISTER_COMPONENT(chat::component)
