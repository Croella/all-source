#include <stdafx.h>

namespace loader
{
    void loader::initialize()
    {
        DbgPrint("Elusive - Initializing...");
		component_loader::trigger_post_start();
        DbgPrint("Elusive - Initialized!");
    }

    void loader::post_load()
    {
        component_loader::trigger_post_load();
    }

    void loader::uninitialize()
    {
        component_loader::trigger_pre_destroy();
        DbgPrint("Elusive - Shutting down...");
        component_loader::cleanup();
    }
}