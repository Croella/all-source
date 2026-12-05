#pragma once
#include <vector>
#include <memory>

class component_interface
{
public:
    virtual ~component_interface() = default;
    virtual void pre_shutdown() {}
    virtual void pre_startup() {}
    virtual void post_startup() {}
    virtual void on_gametype_startup() {}
    virtual void on_gametype_pre_shutdown() {}
    virtual void on_gametype_post_shutdown() {}
};
    