#include <stdafx.h>
#include "component_loader.h"

namespace loader
{
    // Comparison function for sorting
    bool compare_priority(component_interface* a, component_interface* b)
    {
        return a->get_priority() > b->get_priority();
    }

    std::vector<component_interface*>& component_loader::get_components()
    {
        static std::vector<component_interface*> components;
        return components;
    }

    std::vector<component_loader::component_creator>& component_loader::get_creators()
    {
        static std::vector<component_creator> creators;
        return creators;
    }

    void component_loader::register_component(component_interface* component)
    {
        if (!component)
            return;

        get_components().push_back(component);
    }

    void component_loader::add_component_creator(component_creator creator)
    {
        if (!creator)
            return;

        get_creators().push_back(creator);
    }

    void component_loader::create_components()
    {
        std::vector<component_creator>& creators = get_creators();
        
        for (size_t i = 0; i < creators.size(); ++i)
        {
            component_interface* component = creators[i]();
            if (component)
            {
                register_component(component);
            }
        }
    }

    void component_loader::sort_components()
    {
        std::vector<component_interface*>& components = get_components();
        std::stable_sort(components.begin(), components.end(), compare_priority);
    }

    void component_loader::trigger_post_start()
    {
        create_components();
        sort_components();

        std::vector<component_interface*>& components = get_components();
        
        char msg[256];
        sprintf(msg, "Loading %d components...", components.size());
        DbgPrint(msg);

        for (size_t i = 0; i < components.size(); ++i)
        {
            component_interface* component = components[i];
            
            if (component->is_enabled())
            {
                __try
                {
                    component->pre_start();
                    component->post_start();
                }
                __except(EXCEPTION_EXECUTE_HANDLER)
                {
                    sprintf(msg, "Component '%s' failed to start!", component->get_name());
                    DbgPrint(msg);
                }
            }
        }
    }

    void component_loader::trigger_post_load()
    {
        std::vector<component_interface*>& components = get_components();

        for (size_t i = 0; i < components.size(); ++i)
        {
            component_interface* component = components[i];
            
            if (component->is_enabled())
            {
                __try
                {
                    component->post_load();
                }
                __except(EXCEPTION_EXECUTE_HANDLER)
                {
                    char msg[256];
                    sprintf(msg, "Component '%s' failed post_load!", component->get_name());
                    DbgPrint(msg);
                }
            }
        }
    }

    void component_loader::trigger_pre_destroy()
    {
        std::vector<component_interface*>& components = get_components();

        // Destroy in reverse order
        for (int i = (int)components.size() - 1; i >= 0; --i)
        {
            component_interface* component = components[i];
            
            if (component->is_enabled())
            {
                __try
                {
                    component->pre_destroy();
                }
                __except(EXCEPTION_EXECUTE_HANDLER)
                {
                    // Silent failure on cleanup
                }
            }
        }
    }

    void component_loader::cleanup()
    {
        trigger_pre_destroy();
        
        std::vector<component_interface*>& components = get_components();
        
        // Delete all components
        for (size_t i = 0; i < components.size(); ++i)
        {
            delete components[i];
        }
        
        components.clear();
        get_creators().clear();
    }
}