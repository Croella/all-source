#pragma once
#include <memory>
#include <vector>
#include <functional>
#include "loader_interface.h"

namespace component_loader
{
    // Forward declaration of safe registry
    std::vector<std::unique_ptr<component_interface>>& get_components();

    template <typename T>
    struct registrar
    {
        registrar()
        {
            get_components().push_back(std::make_unique<T>());
        }
    };

    void pre_destroy();
    void pre_startup();
    void post_startup();
    void on_gametype_startup();
    void on_gametype_pre_shutdown();
    void on_gametype_post_shutdown();
}

// Helpers to make unique variable names per registration
#define CL_JOIN2(a,b) a##b
#define CL_JOIN(a,b)  CL_JOIN2(a,b)

// Usage in .cpp: REGISTER_COMPONENT(MyComponent)
#define REGISTER_COMPONENT(T) \
    static component_loader::registrar<T> CL_JOIN(_register_component_, __COUNTER__);
