#include "pch.h"
#include "component_loader.h"
#include <cstdio>
#include <typeinfo>

namespace component_loader
{
    std::vector<std::unique_ptr<component_interface>>& get_components()
    {
        using component_vector = std::vector<std::unique_ptr<component_interface>>;
        using component_vector_container = std::unique_ptr<component_vector, std::function<void(component_vector*)>>;

        static component_vector_container components(new component_vector, [](component_vector* vec)
            {
                pre_destroy();
                delete vec;
            });

        return *components;
    }

    void pre_destroy()
    {
        for (auto& comp : get_components())
            comp->pre_shutdown();
    }

    void pre_startup()
    {
        for (auto& comp : get_components())
        {
            diag_log(__FUNCTION__ "   pre_startup: %s...\n", typeid(*comp).name());
            comp->pre_startup();
            diag_log(__FUNCTION__ "   pre_startup: %s OK\n", typeid(*comp).name());
        }
    }

    void post_startup()
    {
        for (auto& comp : get_components())
        {
            diag_log(__FUNCTION__ "   post_startup: %s...\n", typeid(*comp).name());
            comp->post_startup();
            diag_log(__FUNCTION__ "   post_startup: %s OK\n", typeid(*comp).name());
        }
    }

    void on_gametype_startup()
    {
        for (auto& comp : get_components())
            comp->on_gametype_startup();
    }

    void on_gametype_pre_shutdown()
    {
        for (auto& comp : get_components())
            comp->on_gametype_pre_shutdown();
    }

    void on_gametype_post_shutdown()
    {
        for (auto& comp : get_components())
            comp->on_gametype_post_shutdown();
    }
}
