#pragma once

namespace loader
{
    class component_loader
    {
    public:
        // Component registration
        typedef component_interface* (*component_creator)();
        
        static void register_component(component_interface* component);
        static void add_component_creator(component_creator creator);
        
        static void trigger_post_start();
        static void trigger_post_load();
        static void trigger_pre_destroy();
        static void cleanup();

        // Get component by type (manual cast required)
        template <typename T>
        static T* get()
        {
            std::vector<component_interface*>& components = get_components();
            
            for (size_t i = 0; i < components.size(); ++i)
            {
                T* cast_component = dynamic_cast<T*>(components[i]);
                if (cast_component)
                {
                    return cast_component;
                }
            }
            return NULL;
        }

    private:
        static std::vector<component_interface*>& get_components();
        static std::vector<component_creator>& get_creators();
        static void sort_components();
        static void create_components();
		static DWORD _loader_title_id;
    }; 

    // Helper class for automatic registration
    class component_registration
    {
    public:
        component_registration(component_loader::component_creator creator)
        {
            component_loader::add_component_creator(creator);
        }
    };
}

#define REGISTER_COMPONENT_IMPL(class_name, unique_id) \
    loader::component_interface* create_component_##unique_id() \
    { \
        return new class_name(); \
    } \
    static loader::component_registration registration_##unique_id(create_component_##unique_id);

#define REGISTER_COMPONENT(class_name) REGISTER_COMPONENT_IMPL(class_name, __LINE__)