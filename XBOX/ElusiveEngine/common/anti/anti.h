#pragma once

namespace component
{
	class anti : public loader::component_interface
    {
	public:
		static void cl_write_packet(int);
	private:
		virtual void post_load();
		virtual const char* get_name() const { return "component::anti"; }
		virtual int get_priority() const { return loader::priority_high; }
    };
}