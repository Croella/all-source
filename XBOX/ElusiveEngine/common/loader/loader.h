#pragma once

namespace loader
{
    class loader
    {
    public:
        static void initialize();
        static void uninitialize();
        static void post_load();
    };
}