//=====================================================================================

#pragma once

#include "../Engine/Engine.hpp"

//=====================================================================================

namespace iw4
{
	class scheduler_c
	{
	public:

		scheduler_c();
		~scheduler_c();

		enum pipeline_e
		{
			pl_async,
			pl_renderer,
			pl_server,
			pl_main,
		};

		static const bool cond_continue = false;
		static const bool cond_end = true;

		struct task_s
		{
			pipeline_e type;
			std::function<bool()> handler;
			std::chrono::milliseconds interval{};
			std::chrono::high_resolution_clock::time_point last_call{};
		};

		volatile bool kill = false;
		std::thread async_thread;
		niggerware::utils::async::concurrent_list<task_s> callbacks;

		void execute(const pipeline_e type);

		void schedule(const std::function<bool()>& callback, const pipeline_e type = pl_async, const std::chrono::milliseconds delay = 0ms);
		void loop(const std::function<void()>& callback, const pipeline_e type = pl_async, const std::chrono::milliseconds delay = 0ms);
		void once(const std::function<void()>& callback, const pipeline_e type = pl_async, const std::chrono::milliseconds delay = 0ms);

		void async_func();

		void R_EndFrame();
		void G_Glass_Update();
		void Com_Frame_Try_Block_Function();

		niggerware::utils::thunk::cdecl_c<decltype(functions::R_EndFrame)*, scheduler_c> R_EndFrame_thunk;
		niggerware::utils::hook::hook_c R_EndFrame_hook;

		niggerware::utils::thunk::cdecl_c<decltype(functions::G_Glass_Update)*, scheduler_c> G_Glass_Update_thunk;
		niggerware::utils::hook::hook_c G_Glass_Update_hook;

		niggerware::utils::thunk::cdecl_c<decltype(functions::Com_Frame_Try_Block_Function)*, scheduler_c> Com_Frame_Try_Block_Function_thunk;
		niggerware::utils::hook::hook_c Com_Frame_Try_Block_Function_hook;
	};

	extern scheduler_c scheduler;
}

//=====================================================================================