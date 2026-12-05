#pragma once

class component_interface
{
public:
    virtual ~component_interface() = default;
    virtual void pre_shutdown() {}
    virtual void pre_startup() {}
    virtual void post_startup() {}
};
