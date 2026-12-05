//=====================================================================================

#include "../../StdAfx.hpp"

//=====================================================================================

namespace iw4
{
	chams_c chams;

	structures::gfx_cmd_buf_state_s* gfx_cmd_buf_state;
	DrawIndexedPrimitive_t DrawIndexedPrimitive_o;

	std::string chams_c::get_model_string()
	{
		if (gfx_cmd_buf_state)
		{
			if (gfx_cmd_buf_state->material)
			{
				if (gfx_cmd_buf_state->material->info.name)
				{
					return gfx_cmd_buf_state->material->info.name;
				}
			}
		}

		return "";
	}
	/*
	//=====================================================================================
	*/
	bool chams_c::is_team_axis()
	{
		auto model_string = get_model_string();

		return niggerware::utils::string::does_contain(model_string, "mc/mtl") && (niggerware::utils::string::does_contain(model_string, "arab") || niggerware::utils::string::does_contain(model_string, "opforce") || niggerware::utils::string::does_contain(model_string, "russian") || niggerware::utils::string::does_contain(model_string, "airborne") || niggerware::utils::string::does_contain(model_string, "_arctic_") || niggerware::utils::string::does_contain(model_string, "militia") || niggerware::utils::string::does_contain(model_string, "slum") || niggerware::utils::string::does_contain(model_string, "ghillie"));
	}
	/*
	//=====================================================================================
	*/
	bool chams_c::is_team_allies()
	{
		auto model_string = get_model_string();

		return niggerware::utils::string::does_contain(model_string, "mc/mtl") && (niggerware::utils::string::does_contain(model_string, "141") || niggerware::utils::string::does_contain(model_string, "us_army") || niggerware::utils::string::does_contain(model_string, "ally") || niggerware::utils::string::does_contain(model_string, "seal") || niggerware::utils::string::does_contain(model_string, "ghillie"));
	}
	/*
	//=====================================================================================
	*/
	bool chams_c::is_weapons()
	{
		auto model_string = get_model_string();

		return niggerware::utils::string::does_contain(model_string, "mc/mtl") && niggerware::utils::string::does_contain(model_string, "weapon");
	}
	/*
	//=====================================================================================
	*/
	bool chams_c::is_view_model()
	{
		auto model_string = get_model_string();

		return niggerware::utils::string::does_contain(model_string, "mc/mtl_") && (niggerware::utils::string::does_contain(model_string, "arm") || niggerware::utils::string::does_contain(model_string, "sleeve") || niggerware::utils::string::does_contain(model_string, "glove"));
	}
	/*
	//=====================================================================================
	*/
	bool chams_c::is_map()
	{
		auto model_string = get_model_string();

		return niggerware::utils::string::does_contain(model_string, "wc/") || niggerware::utils::string::does_contain(model_string, "mc/") || niggerware::utils::string::does_contain(model_string, "m/");
	}
	/*
	//=====================================================================================
	*/
	bool chams_c::is_smoke()
	{
		auto model_string = get_model_string();

		return niggerware::utils::string::does_contain(model_string, "gfx_smk") || niggerware::utils::string::does_contain(model_string, "smoke");
	}
	/*
	//=====================================================================================
	*/
	bool chams_c::is_sky()
	{
		auto model_string = get_model_string();

		return niggerware::utils::string::does_contain(model_string, "wc/sky");
	}
	/*
	//=====================================================================================
	*/
	bool chams_c::is_wall()
	{
		auto model_string = get_model_string();

		return niggerware::utils::string::does_contain(model_string, "wall");
	}
	/*
	//=====================================================================================
	*/
	HRESULT WINAPI DrawIndexedPrimitive(IDirect3DDevice9* pDevice, D3DPRIMITIVETYPE Type, INT BaseVertexIndex, UINT MinIndex, UINT NumVertices, UINT StartIndex, UINT PrimitiveCount)
	{
		if (!main_gui.initialized)
			return DrawIndexedPrimitive_o(pDevice, Type, BaseVertexIndex, MinIndex, NumVertices, StartIndex, PrimitiveCount);
		
		if (niggerware::utils::memory::is_return_address(offsets::DrawIndexedPrimitive_1))
		{
			if (configs.chams_wire_frame.current.integer > configs_c::wire_frame_mode_off)
				main_gui.render_device->SetRenderState(D3DRS_FILLMODE, D3DFILL_SOLID);
		}

		else if (niggerware::utils::memory::is_return_address(offsets::DrawIndexedPrimitive_2) || niggerware::utils::memory::is_return_address(offsets::DrawIndexedPrimitive_3))
		{
			if ((configs.chams_mode.current.integer == configs_c::chams_mode_axis || configs.chams_mode.current.integer == configs_c::chams_mode_full) && chams.is_team_axis())
			{
				if (configs.chams_wall_hack.current.enabled)
				{
					pDevice->SetRenderState(D3DRS_ZENABLE, D3DZB_FALSE);

					if (main_gui.axis_occluded_texture)
						pDevice->SetTexture(0, main_gui.axis_occluded_texture);
				}

				if (configs.chams_wire_frame.current.integer == configs_c::wire_frame_mode_occluded || configs.chams_wire_frame.current.integer == configs_c::wire_frame_mode_full)
					pDevice->SetRenderState(D3DRS_FILLMODE, D3DFILL_WIREFRAME);

				else
					pDevice->SetRenderState(D3DRS_FILLMODE, D3DFILL_SOLID);

				if (configs.chams_wall_hack.current.enabled)
				{
					DrawIndexedPrimitive_o(pDevice, Type, BaseVertexIndex, MinIndex, NumVertices, StartIndex, PrimitiveCount);

					pDevice->SetRenderState(D3DRS_ZENABLE, D3DZB_TRUE);
				}

				if (main_gui.axis_visible_texture)
					pDevice->SetTexture(0, main_gui.axis_visible_texture);

				if (configs.chams_wire_frame.current.integer == configs_c::wire_frame_mode_visible || configs.chams_wire_frame.current.integer == configs_c::wire_frame_mode_full)
					pDevice->SetRenderState(D3DRS_FILLMODE, D3DFILL_WIREFRAME);

				else
					pDevice->SetRenderState(D3DRS_FILLMODE, D3DFILL_SOLID);
			}

			else if ((configs.chams_mode.current.integer == configs_c::chams_mode_allies || configs.chams_mode.current.integer == configs_c::chams_mode_full) && chams.is_team_allies())
			{
				if (configs.chams_wall_hack.current.enabled)
				{
					pDevice->SetRenderState(D3DRS_ZENABLE, D3DZB_FALSE);

					if (main_gui.allies_occluded_texture)
						pDevice->SetTexture(0, main_gui.allies_occluded_texture);
				}

				if (configs.chams_wire_frame.current.integer == configs_c::wire_frame_mode_occluded || configs.chams_wire_frame.current.integer == configs_c::wire_frame_mode_full)
					pDevice->SetRenderState(D3DRS_FILLMODE, D3DFILL_WIREFRAME);

				else
					pDevice->SetRenderState(D3DRS_FILLMODE, D3DFILL_SOLID);

				if (configs.chams_wall_hack.current.enabled)
				{
					DrawIndexedPrimitive_o(pDevice, Type, BaseVertexIndex, MinIndex, NumVertices, StartIndex, PrimitiveCount);

					pDevice->SetRenderState(D3DRS_ZENABLE, D3DZB_TRUE);
				}

				if (main_gui.allies_visible_texture)
					pDevice->SetTexture(0, main_gui.allies_visible_texture);

				if (configs.chams_wire_frame.current.integer == configs_c::wire_frame_mode_visible || configs.chams_wire_frame.current.integer == configs_c::wire_frame_mode_full)
					pDevice->SetRenderState(D3DRS_FILLMODE, D3DFILL_WIREFRAME);

				else
					pDevice->SetRenderState(D3DRS_FILLMODE, D3DFILL_SOLID);
			}

			else if (configs.chams_view_model.current.enabled && chams.is_view_model())
			{
				if (configs.chams_wall_hack.current.enabled)
				{
					main_gui.render_device->SetRenderState(D3DRS_ZENABLE, D3DZB_FALSE);

					if (main_gui.view_model_occluded_texture)
						main_gui.render_device->SetTexture(0, main_gui.view_model_occluded_texture);
				}

				if (configs.chams_wire_frame.current.integer == configs_c::wire_frame_mode_occluded || configs.chams_wire_frame.current.integer == configs_c::wire_frame_mode_full)
					main_gui.render_device->SetRenderState(D3DRS_FILLMODE, D3DFILL_WIREFRAME);

				else
					main_gui.render_device->SetRenderState(D3DRS_FILLMODE, D3DFILL_SOLID);

				if (configs.chams_wall_hack.current.enabled)
				{
					DrawIndexedPrimitive_o(pDevice, Type, BaseVertexIndex, MinIndex, NumVertices, StartIndex, PrimitiveCount);

					main_gui.render_device->SetRenderState(D3DRS_ZENABLE, D3DZB_TRUE);
				}

				if (main_gui.view_model_visible_texture)
					main_gui.render_device->SetTexture(0, main_gui.view_model_visible_texture);

				if (configs.chams_wire_frame.current.integer == configs_c::wire_frame_mode_visible || configs.chams_wire_frame.current.integer == configs_c::wire_frame_mode_full)
					main_gui.render_device->SetRenderState(D3DRS_FILLMODE, D3DFILL_WIREFRAME);

				else
					main_gui.render_device->SetRenderState(D3DRS_FILLMODE, D3DFILL_SOLID);
			}

			else if (configs.chams_weapons.current.enabled && chams.is_weapons())
			{
				if (configs.chams_wall_hack.current.enabled)
				{
					pDevice->SetRenderState(D3DRS_ZENABLE, D3DZB_FALSE);

					if (main_gui.weapons_occluded_texture)
						pDevice->SetTexture(0, main_gui.weapons_occluded_texture);
				}

				if (configs.chams_wire_frame.current.integer == configs_c::wire_frame_mode_occluded || configs.chams_wire_frame.current.integer == configs_c::wire_frame_mode_full)
					pDevice->SetRenderState(D3DRS_FILLMODE, D3DFILL_WIREFRAME);

				else
					pDevice->SetRenderState(D3DRS_FILLMODE, D3DFILL_SOLID);

				if (configs.chams_wall_hack.current.enabled)
				{
					DrawIndexedPrimitive_o(pDevice, Type, BaseVertexIndex, MinIndex, NumVertices, StartIndex, PrimitiveCount);

					pDevice->SetRenderState(D3DRS_ZENABLE, D3DZB_TRUE);
				}

				if (main_gui.weapons_visible_texture)
					pDevice->SetTexture(0, main_gui.weapons_visible_texture);

				if (configs.chams_wire_frame.current.integer == configs_c::wire_frame_mode_visible || configs.chams_wire_frame.current.integer == configs_c::wire_frame_mode_full)
					pDevice->SetRenderState(D3DRS_FILLMODE, D3DFILL_WIREFRAME);

				else
					pDevice->SetRenderState(D3DRS_FILLMODE, D3DFILL_SOLID);
			}

			else if (configs.chams_wire_frame.current.integer > configs_c::wire_frame_mode_off)
				pDevice->SetRenderState(D3DRS_FILLMODE, D3DFILL_SOLID);
		}

		else if (niggerware::utils::memory::is_return_address(offsets::DrawIndexedPrimitive_4))
		{
			if (configs.chams_wire_frame.current.integer > configs_c::wire_frame_mode_off)
				pDevice->SetRenderState(D3DRS_FILLMODE, D3DFILL_SOLID);

			if (configs.chams_sky.current.enabled && chams.is_sky())
			{
				if (main_gui.fill_shader)
				{
					main_gui.render_device->SetPixelShader(main_gui.fill_shader);
					main_gui.render_device->SetPixelShaderConstantF(1, configs.chams_sky_visible.current.color, 1);
				}
			}

			if (configs.chams_glass.current.enabled && chams.is_wall())
			{
				main_gui.render_device->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
				main_gui.render_device->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVDESTCOLOR);
				main_gui.render_device->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_INVSRCCOLOR);
			}
		}

		else if (niggerware::utils::memory::is_return_address(offsets::DrawIndexedPrimitive_5))
		{
			if (configs.chams_no_smoke.current.enabled && chams.is_smoke())
				return D3D_OK;
		}

		else if (configs.chams_wire_frame.current.integer > configs_c::wire_frame_mode_off)
			pDevice->SetRenderState(D3DRS_FILLMODE, D3DFILL_SOLID);

		return DrawIndexedPrimitive_o(pDevice, Type, BaseVertexIndex, MinIndex, NumVertices, StartIndex, PrimitiveCount);
	}
	/*
	//=====================================================================================
	*/
	HRESULT WINAPI DrawIndexedPrimitive_h(IDirect3DDevice9* pDevice, D3DPRIMITIVETYPE Type, INT BaseVertexIndex, UINT MinIndex, UINT NumVertices, UINT StartIndex, UINT PrimitiveCount)
	{
		__asm
		{
			cmp dword ptr[esp], 0x45E2E0

			push eax
			mov eax, [esp + 0x24]
			mov gfx_cmd_buf_state, eax
			pop eax

			je model_found

			cmp dword ptr[esp], 0x4573B6

			push eax
			mov eax, [esp + 0x40]
			mov gfx_cmd_buf_state, eax
			pop eax

			je model_found

			cmp dword ptr[esp], 0x45C9D6

			push eax
			mov eax, [esp + 0x28]
			mov gfx_cmd_buf_state, eax
			pop eax

			je model_found

			cmp dword ptr[esp], 0x458AED

			push eax
			mov eax, [esp + 0x28]
			mov gfx_cmd_buf_state, eax
			pop eax

			je model_found

			cmp dword ptr[esp], 0x456469

			push eax
			mov eax, [esp + 0x7C]
			mov gfx_cmd_buf_state, eax
			pop eax

			je model_found

		model_found:
			jmp DrawIndexedPrimitive
		}
	}
}

//=====================================================================================