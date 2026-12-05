//=====================================================================================

#pragma once

#include "../Engine/Engine.hpp"

//=====================================================================================

namespace iw4
{
	extern structures::gfx_cmd_buf_state_s* gfx_cmd_buf_state;

	HRESULT WINAPI DrawIndexedPrimitive(IDirect3DDevice9* pDevice, D3DPRIMITIVETYPE Type, INT BaseVertexIndex, UINT MinIndex, UINT NumVertices, UINT StartIndex, UINT PrimitiveCount);
	HRESULT WINAPI DrawIndexedPrimitive_h(IDirect3DDevice9* pDevice, D3DPRIMITIVETYPE Type, INT BaseVertexIndex, UINT MinIndex, UINT NumVertices, UINT StartIndex, UINT PrimitiveCount);
	
	typedef decltype(DrawIndexedPrimitive_h)* DrawIndexedPrimitive_t;
	extern DrawIndexedPrimitive_t DrawIndexedPrimitive_o;

	class chams_c
	{
	public:

		std::string get_model_string();

		bool is_team_axis();
		bool is_team_allies();
		bool is_weapons();
		bool is_view_model();
		bool is_map();
		bool is_smoke();
		bool is_sky();
		bool is_wall();
	};

	extern chams_c chams;
}

//=====================================================================================