//=====================================================================================

#include "../../StdAfx.hpp"

//=====================================================================================

namespace iw4
{
	lagometer_c lagometer;

    CG_DrawActiveFrame_t CG_DrawActiveFrame_o = std::recast<CG_DrawActiveFrame_t>(offsets::CG_DrawActiveFrame);
    CG_ReadNextSnapshot_t CG_ReadNextSnapshot_o = std::recast<CG_ReadNextSnapshot_t>(offsets::CG_ReadNextSnapshot);

    lagometer_c::lagometer_c()
    {
        niggerware::utils::hook::attach(CG_DrawActiveFrame_o, CG_DrawActiveFrame_h);
        niggerware::utils::hook::attach(CG_ReadNextSnapshot_o, CG_ReadNextSnapshot_h);
    }
    /*
    //=====================================================================================
    */
    lagometer_c::~lagometer_c()
    {
        niggerware::utils::hook::detach(CG_DrawActiveFrame_o, CG_DrawActiveFrame_h);
        niggerware::utils::hook::detach(CG_ReadNextSnapshot_o, CG_ReadNextSnapshot_h);
    }
    /*
    //=====================================================================================
    */
    void lagometer_c::draw_lagometer()
	{
        if (!functions::CL_IsCgameInitialized())
            return;

        if (!configs.lagometer.current.enabled || structures::get_cgs()->localServer)
            return;

        ImVec4 red_color(1.0f, 0.0f, 0.0f, 1.0f);
        ImVec4 yellow_color(1.0f, 1.0f, 0.0f, 1.0f);
        ImVec4 green_color(0.0f, 1.0f, 0.0f, 1.0f);
        ImVec4 blue_color(0.0f, 0.0f, 1.0f, 1.0f);

		ImVec2 lagometer_pos(-55.0f, -140.0f);
		ImVec2 lagometer_size(48.0f, 48.0f);

        functions::UI_DrawHandlePic(lagometer_pos.x, lagometer_pos.y, lagometer_size.x, lagometer_size.y, 3, 3, nullptr, functions::Material_RegisterHandle("lagometer"));

		auto lagometer_range = lagometer_size.y / 3.0f;
		auto range_scale = lagometer_range / max_lagometer_range;

		auto mid_point = lagometer_pos.y + lagometer_range;

        for (auto draw_pos{ 0 }; draw_pos < std::stcast<std::int32_t>(lagometer_size.x); draw_pos++)
		{
			auto frame_index = (sample_info.frameCount - 1 - draw_pos) & (lag_samples - 1);
			auto frame_sample = std::stcast<std::float_t>(sample_info.frameSamples[frame_index]);

			frame_sample *= range_scale;

			if (frame_sample > 0.0f) 
			{
                ImVec2 temp_pos(lagometer_pos.x + lagometer_size.x - (draw_pos + 1.0f), mid_point - std::min(frame_sample, lagometer_range)), temp_size(1.0f, std::min(frame_sample, lagometer_range));
                functions::CL_DrawStretchPic(temp_pos.x, temp_pos.y, temp_size.x, temp_size.y, 3, 3, 0.0f, 0.0f, 0.0f, 0.0f, &yellow_color, functions::Material_RegisterHandle("white"));
			}

			else if (frame_sample < 0.0f)
			{
                ImVec2 temp_pos(lagometer_pos.x + lagometer_size.x - (draw_pos + 1.0f), mid_point), temp_size(1.0f, std::min(-frame_sample, lagometer_range));
                functions::CL_DrawStretchPic(temp_pos.x, temp_pos.y, temp_size.x, temp_size.y, 3, 3, 0.0f, 0.0f, 0.0f, 0.0f, &blue_color, functions::Material_RegisterHandle("white"));
			}
		}

		auto lagometer_ping = lagometer_size.y / 2.0f;
		auto ping_scale = lagometer_ping / max_lagometer_ping;

        for (auto draw_pos{ 0 }; draw_pos < std::stcast<std::int32_t>(lagometer_size.x); draw_pos++)
		{
			auto snapshot_index = (sample_info.snapshotCount - 1 - draw_pos) & (lag_samples - 1);
			auto snapshot_sample = std::stcast<std::float_t>(sample_info.snapshotSamples[snapshot_index]);

			snapshot_sample *= ping_scale;

			if (snapshot_sample > 0.0f)
			{
                ImVec2 temp_pos(lagometer_pos.x + lagometer_size.x - (draw_pos + 1.0f), lagometer_pos.y + lagometer_size.y - std::min(snapshot_sample, lagometer_ping)), temp_size(1.0f, std::min(snapshot_sample, lagometer_ping));
                functions::CL_DrawStretchPic(temp_pos.x, temp_pos.y, temp_size.x, temp_size.y, 3, 3, 0.0f, 0.0f, 0.0f, 0.0f, sample_info.snapshotFlags[snapshot_index] & snapflag_rate_delayed ? &yellow_color : &green_color, functions::Material_RegisterHandle("white"));
			}

			else if (snapshot_sample < 0.0f)
			{
                ImVec2 temp_pos(lagometer_pos.x + lagometer_size.x - (draw_pos + 1.0f), lagometer_pos.y + lagometer_size.y - lagometer_ping), temp_size(1.0f, lagometer_ping);
                functions::CL_DrawStretchPic(temp_pos.x, temp_pos.y, temp_size.x, temp_size.y, 3, 3, 0.0f, 0.0f, 0.0f, 0.0f, &red_color, functions::Material_RegisterHandle("white"));
			}
		}
	}
    /*
    //=====================================================================================
    */
    void lagometer_c::CG_AddLagometerFrameInfo(structures::cg_s* cgame_glob)
    {
        sample_info.frameSamples[sample_info.frameCount & (lag_samples - 1)] = cgame_glob->time - cgame_glob->latestSnapshotTime;
        ++sample_info.frameCount;
    }
    /*
    //=====================================================================================
    */
    void lagometer_c::CG_AddLagometerSnapshotInfo(structures::snap_shot_s* snap)
    {
        if (snap)
        {
            sample_info.snapshotSamples[sample_info.snapshotCount & (lag_samples - 1)] = snap->ping;
            sample_info.snapshotFlags[sample_info.snapshotCount & (lag_samples - 1)] = snap->snapFlags;
        }

        else
        {
            sample_info.snapshotSamples[sample_info.snapshotCount & (lag_samples - 1)] = -1;
        }

        ++sample_info.snapshotCount;
    }
    /*
    //=====================================================================================
    */
    __declspec(naked) void CG_DrawActiveFrame_h()
    {
        __asm
        {
            pushad
        }

        lagometer.CG_AddLagometerFrameInfo(structures::get_cg());

        __asm
        {
            popad
            jmp CG_DrawActiveFrame_o
        }
    }
    /*
    //=====================================================================================
    */
    structures::snap_shot_s* CG_ReadNextSnapshot_h()
    {
        structures::snap_shot_s* dest;

        while (structures::get_cgs()->processedSnapshotNum < structures::get_cg()->latestSnapshotNum)
        {
            if (structures::get_cg()->snap == &structures::get_cg()->activeSnapshots[0])
            {
                dest = &structures::get_cg()->activeSnapshots[1];
            }

            else
            {
                dest = &structures::get_cg()->activeSnapshots[0];
            }

            structures::get_cgs()->processedSnapshotNum++;

            if (auto r{ functions::CL_GetSnapshot(structures::get_cgs()->processedSnapshotNum, dest) }; r)
            {
                lagometer.CG_AddLagometerSnapshotInfo(dest);
                return dest;
            }

            lagometer.CG_AddLagometerSnapshotInfo(nullptr);
        }

        return nullptr;
    }
}

//=====================================================================================