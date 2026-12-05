#include <stdafx.h>
#include "anti.h"

namespace component
{
	XexUtils::Detour *CL_WritePacket = nullptr;

	void anti::cl_write_packet(int localclientnum)
	{
		CL_WritePacket->GetOriginal<decltype(&cl_write_packet)>()(localclientnum);
	}

	void anti::post_load()
	{
		CL_WritePacket = new XexUtils::Detour(0x821402E0, cl_write_packet);
		CL_WritePacket->Install();
	}
}

REGISTER_COMPONENT(component::anti)