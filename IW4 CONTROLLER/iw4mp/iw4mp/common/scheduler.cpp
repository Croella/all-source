#include <pch.h>

namespace scheduler
{
    namespace
    {
        struct task
        {
            std::function<bool()> handler{};
            std::chrono::milliseconds interval{};
            std::chrono::high_resolution_clock::time_point last_call{};
        };

        using task_list = std::vector<task>;

        // Thread-safe pipeline: new tasks queue separately, merged before each execute
        class task_pipeline
        {
        public:
            void add(task&& t)
            {
                std::lock_guard lock(new_mtx_);
                new_tasks_.emplace_back(std::move(t));
            }

            void execute()
            {
                merge();
                std::lock_guard lock(mtx_);
                const auto now = std::chrono::high_resolution_clock::now();

                for (auto it = tasks_.begin(); it != tasks_.end();)
                {
                    if ((now - it->last_call) < it->interval)
                    {
                        ++it;
                        continue;
                    }

                    it->last_call = now;

                    if (it->handler() == cond_end)
                        it = tasks_.erase(it);
                    else
                        ++it;
                }
            }

        private:
            std::recursive_mutex mtx_;
            std::mutex           new_mtx_;
            task_list            tasks_;
            task_list            new_tasks_;

            void merge()
            {
                std::lock_guard lock1(mtx_);
                std::lock_guard lock2(new_mtx_);
                tasks_.insert(tasks_.end(),
                    std::make_move_iterator(new_tasks_.begin()),
                    std::make_move_iterator(new_tasks_.end()));
                new_tasks_.clear();
            }
        };

        volatile bool    kill_ = false;
        std::thread      async_thread_;
        task_pipeline    pipelines_[pipeline::count];
    }

    void execute(const pipeline type)
    {
        assert(type >= 0 && type < pipeline::count);
        pipelines_[type].execute();
    }

    void schedule(const std::function<bool()>& callback,
        const pipeline type,
        const std::chrono::milliseconds delay)
    {
        assert(type >= 0 && type < pipeline::count);
        task t;
        t.handler = callback;
        t.interval = delay;
        t.last_call = std::chrono::high_resolution_clock::now();
        pipelines_[type].add(std::move(t));
    }

    void loop(const std::function<void()>& callback,
        const pipeline type,
        const std::chrono::milliseconds delay)
    {
        schedule([callback]() { callback(); return cond_continue; }, type, delay);
    }

    void once(const std::function<void()>& callback,
        const pipeline type,
        const std::chrono::milliseconds delay)
    {
        schedule([callback]() { callback(); return cond_end; }, type, delay);
    }

    void init()
    {
        kill_ = false;
        async_thread_ = std::thread([]()
            {
                while (!kill_)
                {
                    execute(pipeline::async);
                    std::this_thread::sleep_for(10ms);
                }
            });
    }

    // NOT a join(): dllmain.cpp calls this from DLL_PROCESS_DETACH, which
    // runs under the loader lock. Waiting there for async_thread_ to exit
    // is the textbook DllMain deadlock -- the background thread's own
    // OS-level thread-exit sequence can itself need to acquire that same
    // loader lock (CRT/TLS teardown routinely does), so a join() here can
    // block forever with DllMain holding the lock the thread needs and
    // the thread holding nothing DllMain is waiting on except its exit,
    // which never comes. Setting kill_ still lets a still-running thread
    // notice and return from its own loop within one ~10ms tick; detach()
    // just stops this std::thread object from requiring that to happen
    // before it can be destroyed -- by the time DLL_PROCESS_DETACH runs
    // during a real process exit, the thread's own further work no longer
    // matters anyway.
    void shutdown()
    {
        kill_ = true;
        if (async_thread_.joinable())
            async_thread_.detach();
    }
}