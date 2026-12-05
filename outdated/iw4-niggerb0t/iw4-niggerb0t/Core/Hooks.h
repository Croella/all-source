//=====================================================================================

#pragma once

#include "Engine/Engine.hpp"

//=====================================================================================

namespace iw4
{
	void CG_Draw2D_h(std::int32_t localnum);
	typedef decltype(CG_Draw2D_h)* CG_Draw2D_t;
	extern CG_Draw2D_t CG_Draw2D_o;

	void CL_CreateNewCommands_h(std::int32_t localnum);
	typedef decltype(CL_CreateNewCommands_h)* CL_CreateNewCommands_t;
	extern CL_CreateNewCommands_t CL_CreateNewCommands_o;

	void CL_WritePacket_h(std::int32_t localnum);
	typedef decltype(CL_WritePacket_h)* CL_WritePacket_t;
	extern CL_WritePacket_t CL_WritePacket_o;

	void CG_TransitionPlayerState_h(std::int32_t localnum, structures::player_state_s* playerstate, structures::trans_player_state_s* transplayerstate);
	typedef decltype(CG_TransitionPlayerState_h)* CG_TransitionPlayerState_t;
	extern CG_TransitionPlayerState_t CG_TransitionPlayerState_o;

	void CG_SimulateBulletFire_Internal_h(std::int32_t localnum, structures::bullet_fire_params_s* fireparams, std::int32_t weapon, structures::centity_s* attacker, std::int32_t entitynum, ImVec3* tracerstart, bool drawtracer);
	typedef decltype(CG_SimulateBulletFire_Internal_h)* CG_SimulateBulletFire_Internal_t;
	extern CG_SimulateBulletFire_Internal_t CG_SimulateBulletFire_Internal_o;

	void CG_BulletHitEvent_h(std::int32_t localnum, std::int32_t sourcenum, std::int32_t targetnum, std::int32_t weapon, ImVec3* start, ImVec3* position, ImVec3* normal, std::int32_t surface, std::int32_t eventnum, char eventparm, std::int32_t contents);
	typedef decltype(CG_BulletHitEvent_h)* CG_BulletHitEvent_t;
	extern CG_BulletHitEvent_t CG_BulletHitEvent_o;

	void CG_CalcEntityLerpPositions_h(std::int32_t localnum, structures::centity_s* entity);
	typedef decltype(CG_CalcEntityLerpPositions_h)* CG_CalcEntityLerpPositions_t;
	extern CG_CalcEntityLerpPositions_t CG_CalcEntityLerpPositions_o;

	std::int32_t SEH_ReadCharFromString_h(const char** a1, std::int32_t a2);
	typedef decltype(SEH_ReadCharFromString_h)* SEH_ReadCharFromString_t;
	extern SEH_ReadCharFromString_t SEH_ReadCharFromString_o;

	const char* Material_GetName_h(structures::material_s* material);
	typedef decltype(Material_GetName_h)* Material_GetName_t;
	extern Material_GetName_t Material_GetName_o;

	void* Xenon_GetXNAddr_h();
	typedef decltype(Xenon_GetXNAddr_h)* Xenon_GetXNAddr_t;
	extern Xenon_GetXNAddr_t Xenon_GetXNAddr_o;

	std::int32_t GetHostRating_h();
	typedef decltype(GetHostRating_h)* GetHostRating_t;
	extern GetHostRating_t GetHostRating_o;

	std::int32_t Live_GetSkill_h(std::int32_t a1, std::int32_t a2);
	typedef decltype(Live_GetSkill_h)* Live_GetSkill_t;
	extern Live_GetSkill_t Live_GetSkill_o;

	const char* Steam_GetClientPersonaName_h();
	typedef decltype(Steam_GetClientPersonaName_h)* Steam_GetClientPersonaName_t;
	extern Steam_GetClientPersonaName_t Steam_GetClientPersonaName_o;

	void __fastcall CG_AddToTeamChat_h(const char* message);
	typedef decltype(CG_AddToTeamChat_h)* CG_AddToTeamChat_t;
	extern CG_AddToTeamChat_t CG_AddToTeamChat_o;

	bool IN_IsTalkKeyHeld_h();
	typedef decltype(IN_IsTalkKeyHeld_h)* IN_IsTalkKeyHeld_t;
	extern IN_IsTalkKeyHeld_t IN_IsTalkKeyHeld_o;

	void SCR_UpdateScreen_h();
	typedef decltype(SCR_UpdateScreen_h)* SCR_UpdateScreen_t;
	extern SCR_UpdateScreen_t SCR_UpdateScreen_o;

	class hooks_c
	{
	public:

		hooks_c() : exception_handler_thunk(&hooks_c::VectoredExceptionHandler, this) {  }

		void init();
		void free();

		void* exception_handler, *sys_value;

		bool is_talk_key_held, is_air_stuck;
		niggerware::utils::misc::ipv4_c real_ip_address;

		void set_user_name(std::string name);
		void set_third_person_camera();
		void set_third_person();
		void set_dvars();

		void create_exception_handler();
		void destroy_exception_handler();

		void catch_access_violation(LPCONTEXT context);
		void catch_stack_overflow(LPCONTEXT context);
		void catch_stack_invalid(LPCONTEXT context);

		LONG VectoredExceptionHandler(LPEXCEPTION_POINTERS ExceptionInfo);
		niggerware::utils::thunk::std_c<PVECTORED_EXCEPTION_HANDLER, hooks_c> exception_handler_thunk;
	};

	extern hooks_c hooks;
}

//=====================================================================================