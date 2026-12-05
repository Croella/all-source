//=====================================================================================

#pragma once

#include "../Engine/Engine.hpp"

//=====================================================================================

namespace iw4
{
	constexpr auto lag_samples = 128;
	constexpr auto max_lagometer_ping = 900.0f;
	constexpr auto max_lagometer_range = 300.0f;
	constexpr auto snapflag_rate_delayed = 0x1;

	void CG_DrawActiveFrame_h();
	typedef decltype(CG_DrawActiveFrame_h)* CG_DrawActiveFrame_t;
	extern CG_DrawActiveFrame_t CG_DrawActiveFrame_o;

	structures::snap_shot_s* CG_ReadNextSnapshot_h();
	typedef decltype(CG_ReadNextSnapshot_h)* CG_ReadNextSnapshot_t;
	extern CG_ReadNextSnapshot_t CG_ReadNextSnapshot_o;

	class lagometer_c
	{
	public:

		struct sample_info_s
		{
			std::int32_t frameSamples[lag_samples];
			std::int32_t frameCount;
			std::int32_t snapshotFlags[lag_samples];
			std::int32_t snapshotSamples[lag_samples];
			std::int32_t snapshotCount;
		} sample_info;

		lagometer_c();
		~lagometer_c();

		void draw_lagometer();

		void CG_AddLagometerFrameInfo(structures::cg_s* cgame_glob);
		void CG_AddLagometerSnapshotInfo(structures::snap_shot_s* snap);
	};

	extern lagometer_c lagometer;
}

//=====================================================================================