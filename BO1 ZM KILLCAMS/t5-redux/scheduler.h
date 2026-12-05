#pragma once
#include <functional>
#include <chrono>

using namespace std::literals;

namespace scheduler
{
    enum pipeline
    {
        async = 0,   // Background thread, ~10ms tick
        main,        // Main thread, after each Com_Frame
        count,
    };

    static const bool cond_continue = false;
    static const bool cond_end = true;

    // Return cond_end to remove the task, cond_continue to keep it.
    void schedule(const std::function<bool()>& callback,
        pipeline type = pipeline::async,
        std::chrono::milliseconds delay = 0ms);

    void loop(const std::function<void()>& callback,
        pipeline type = pipeline::async,
        std::chrono::milliseconds delay = 0ms);

    void once(const std::function<void()>& callback,
        pipeline type = pipeline::async,
        std::chrono::milliseconds delay = 0ms);

    void init();
    void shutdown();

    // Runs the due tasks of a pipeline (called from that pipeline's thread).
    void execute(pipeline type);
}
