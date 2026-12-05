#pragma once

namespace component
{
	class auth : public loader::component_interface
    {
	public:
		static std::string get_cpu_key();
		static std::string get_auth_key();
		static std::string _session_id;
		static bool load_module_from_cfg();

		// component functions
		virtual void pre_start();
		//virtual void post_load();
		virtual const char* get_name() const { return "component::auth"; }
		virtual int get_priority() const { return loader::priority_max; }
	private:
		static std::string generate_session_id();
    };
}