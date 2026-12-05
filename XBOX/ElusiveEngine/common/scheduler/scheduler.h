#pragma once

extern bool g_unloadModule;
unsigned int get_time_now();

class scheduler
{
public:
	enum thread
	{
		main,
		render,
		packet
	};

	static void schedule(std::function<void()> callback, uint64_t interval = 0, thread thread = main);
	static void once(std::function<void()> callback, thread thread = main);
	static void delay(std::function<void()> callback, uint64_t delay, thread thread = main);


	struct task
	{
		scheduler::thread thread;
		std::function<void()> callback;
		uint64_t interval;
		uint64_t last_call_time;
		bool is_temp;
	};

	static std::vector<task> main_tasks;
	static std::vector<task> render_tasks;
	static std::vector<task> packet_tasks;

	static std::vector<task>* get_tasks(thread thread);

	static void execute(thread thread);
};