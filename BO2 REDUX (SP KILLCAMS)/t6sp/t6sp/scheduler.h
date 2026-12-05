#pragma once
#include <functional>
#include <chrono>
#include <vector>
#include <thread>
#include <mutex>
#include <cassert>

using namespace std::literals;

namespace scheduler
{
    enum pipeline
    {
        async = 0,   // Background thread, ~10ms tick
        renderer,    // Hooked: runs each render frame
        main,        // Hooked: runs on the main thread after each Com_Frame
        count,
    };

    static const bool cond_continue = false;
    static const bool cond_end = true;

    // Schedule a callback that returns bool — return cond_end to remove, cond_continue to keep
    void schedule(const std::function<bool()>& callback,
        pipeline type = pipeline::async,
        std::chrono::milliseconds delay = 0ms);

    // Schedule a callback that runs every tick forever (or until you remove it)
    void loop(const std::function<void()>& callback,
        pipeline type = pipeline::async,
        std::chrono::milliseconds delay = 0ms);

    // Schedule a callback that runs exactly once
    void once(const std::function<void()>& callback,
        pipeline type = pipeline::async,
        std::chrono::milliseconds delay = 0ms);

    void init();    // Call once at startup
    void shutdown(); // Call once at shutdown

    // Manually tick a pipeline (call from your hook/loop)
    void execute(pipeline type);
}