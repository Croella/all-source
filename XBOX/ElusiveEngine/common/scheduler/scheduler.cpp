#include "stdafx.h"

bool g_unloadModule;
std::vector<scheduler::task> scheduler::main_tasks;
std::vector<scheduler::task> scheduler::render_tasks;
std::vector<scheduler::task> scheduler::packet_tasks;

unsigned int get_time_now()
{
	return 0;//symbols::Sys_Milliseconds();
}

std::vector<scheduler::task>* scheduler::get_tasks(thread thread)
{
	std::vector<scheduler::task>* _nullrtn;

	if (thread == thread::main) return &main_tasks;
	else if (thread == thread::render) return &render_tasks;
	else if (thread == thread::packet) return &packet_tasks;
	else
		return _nullrtn;
}

void scheduler::schedule(std::function<void()> callback, uint64_t interval, scheduler::thread thread)
{
	scheduler::task task;
	task.callback = callback;
	task.interval = interval;
	task.thread = thread;
	task.last_call_time = get_time_now();
	task.is_temp = false;

	get_tasks(thread)->push_back(task);
}

void scheduler::once(std::function<void()> callback, thread thread)
{
	scheduler::task task;
	task.callback = callback;
	task.interval = 0;
	task.thread = thread;
	task.last_call_time = get_time_now();
	task.is_temp = true;

	get_tasks(thread)->push_back(task);
}

void scheduler::delay(std::function<void()> callback, uint64_t delay, thread thread)
{
	scheduler::task task;
	task.callback = callback;
	task.interval = delay;
	task.thread = thread;
	task.last_call_time = get_time_now();
	task.is_temp = true;

	get_tasks(thread)->push_back(task);
}


void scheduler::execute(thread thread)
{
	if (g_unloadModule) return;

	auto tasks = get_tasks(thread);
	for (int i = 0; i < tasks->size(); i++)
	{
		auto task = tasks->at(i);

		const auto diff = get_time_now() - task.last_call_time;
		if (diff < task.interval)
			continue;

		task.last_call_time = get_time_now();
		task.callback();

		if (task.is_temp)
		{
			tasks->erase(tasks->begin() + i);
			--i;
		}
	}
}