#include "pch.h"
#include <typeinfo>

namespace component_loader
{
    std::vector<std::unique_ptr<component_interface>>& get_components()
    {
        static std::vector<std::unique_ptr<component_interface>> components;
        return components;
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
            diag_log(__FUNCTION__ "   pre_startup: %s\n", typeid(*comp).name());
            comp->pre_startup();
        }
    }

    void post_startup()
    {
        for (auto& comp : get_components())
        {
            diag_log(__FUNCTION__ "   post_startup: %s\n", typeid(*comp).name());
            comp->post_startup();
        }
    }
}
