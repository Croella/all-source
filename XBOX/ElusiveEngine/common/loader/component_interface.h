#pragma once
#include <xtl.h>

namespace loader
{
    enum component_priority
    {
        priority_min = 0,
        priority_low = 25,
        priority_normal = 50,
        priority_high = 75,
        priority_max = 100
    };

    class component_interface
    {
    public:
        virtual ~component_interface() {}

        // Component lifecycle
        virtual void pre_start() {}
        virtual void post_start() {}
        virtual void post_load() {}
        virtual void pre_destroy() {}
        
        // Component info
        virtual const char* get_name() const = 0;
        virtual int get_priority() const { return priority_normal; }
        
        // Enable/disable
        virtual bool is_enabled() const { return true; }
    };
}