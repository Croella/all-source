//=====================================================================================

#include "../../StdAfx.hpp"

//=====================================================================================

namespace iw4
{
	scheduler_c scheduler;

	scheduler_c::scheduler_c() :
		async_thread(&scheduler_c::async_func, this),

		R_EndFrame_thunk(&scheduler_c::R_EndFrame, this),
		R_EndFrame_hook(niggerware::utils::hook::call_hook, offsets::R_EndFrame_call, R_EndFrame_thunk.get_thunk()),

		G_Glass_Update_thunk(&scheduler_c::G_Glass_Update, this),
		G_Glass_Update_hook(niggerware::utils::hook::call_hook, offsets::G_Glass_Update_call, G_Glass_Update_thunk.get_thunk()),

		Com_Frame_Try_Block_Function_thunk(&scheduler_c::Com_Frame_Try_Block_Function, this),
		Com_Frame_Try_Block_Function_hook(niggerware::utils::hook::call_hook, offsets::Com_Frame_Try_Block_Function_call, Com_Frame_Try_Block_Function_thunk.get_thunk())
	{
		R_EndFrame_hook.set_hook();
		G_Glass_Update_hook.set_hook();
		Com_Frame_Try_Block_Function_hook.set_hook();

		loop([=]()
		{
			exploits.find_vulnerable_clients();
		}, scheduler_c::pl_async, 10s);

		loop([=]()
		{
			host.anti_leave();
		}, scheduler_c::pl_renderer, 1s);

		loop([=]()
		{
			host.mass_kill_mode();
		}, scheduler_c::pl_server, 50ms);
	}
	/*
	//=====================================================================================
	*/
	scheduler_c::~scheduler_c()
	{
		kill = true;
		if (async_thread.joinable())
		{
			async_thread.join();
		}

		R_EndFrame_hook.un_hook();
		G_Glass_Update_hook.un_hook();
		Com_Frame_Try_Block_Function_hook.un_hook();
	}
	/*
	//=====================================================================================
	*/
	void scheduler_c::execute(const pipeline_e type)
	{
		for (auto callback : callbacks)
		{
			if (callback->type != type)
			{
				continue;
			}

			const auto now = std::chrono::high_resolution_clock::now();
			const auto diff = now - callback->last_call;

			if (diff < callback->interval) continue;

			callback->last_call = now;

			const auto res = callback->handler();
			if (res == cond_end)
			{
				callbacks.remove(callback);
			}
		}
	}
	/*
	//=====================================================================================
	*/
	void scheduler_c::schedule(const std::function<bool()>& callback, const pipeline_e type, const std::chrono::milliseconds delay)
	{
		task_s task;

		task.type = type;
		task.handler = callback;
		task.interval = delay;
		task.last_call = std::chrono::high_resolution_clock::now();

		callbacks.add(task);
	}
	/*
	//=====================================================================================
	*/
	void scheduler_c::loop(const std::function<void()>& callback, const pipeline_e type, const std::chrono::milliseconds delay)
	{
		schedule([callback]()
		{
			callback();
			return cond_continue;
		}, type, delay);
	}
	/*
	//=====================================================================================
	*/
	void scheduler_c::once(const std::function<void()>& callback, const pipeline_e type, const std::chrono::milliseconds delay)
	{
		schedule([callback]()
		{
			callback();
			return cond_end;
		}, type, delay);
	}
	/*
	//=====================================================================================
	*/
	void scheduler_c::async_func()
	{
		while (!kill)
		{
			execute(pl_async);
			std::this_thread::sleep_for(10ms);
		}
	}
	/*
	//=====================================================================================
	*/
	void scheduler_c::R_EndFrame()
	{
		execute(pl_renderer);
		functions::R_EndFrame();
	}
	/*
	//=====================================================================================
	*/
	void scheduler_c::G_Glass_Update()
	{
		execute(pl_server);
		functions::G_Glass_Update();
	}
	/*
	//=====================================================================================
	*/
	void scheduler_c::Com_Frame_Try_Block_Function()
	{
		execute(pl_main);
		functions::Com_Frame_Try_Block_Function();
	}
}

//=====================================================================================