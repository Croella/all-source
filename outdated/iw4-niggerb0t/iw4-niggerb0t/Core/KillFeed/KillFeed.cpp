//=====================================================================================

#include "../../StdAfx.hpp"

//=====================================================================================

namespace iw4
{
	kill_feed_c kill_feed; 

	std::int32_t event_param;
	structures::entity_state_s* entity_state;
	CG_Obituary_t CG_Obituary_o = std::recast<CG_Obituary_t>(offsets::CG_Obituary);

	kill_feed_c::kill_feed_c()
	{
		niggerware::utils::hook::attach(CG_Obituary_o, CG_Obituary_h);
	}
	/*
	//=====================================================================================
	*/
	kill_feed_c::~kill_feed_c()
	{
		niggerware::utils::hook::detach(CG_Obituary_o, CG_Obituary_h);
	}
	/*
	//=====================================================================================
	*/
	std::string kill_feed_c::get_death_icon(std::int32_t eventparm)
	{
		structures::means_of_death_e method_of_death = structures::mod_unknown;
		structures::material_s* icon_shader = nullptr;

		auto icon_width = 1.4f;
		auto icon_height = 1.4f;
		auto icon_flip = false;

		if (event_param < max_weapons)
		{
			auto weapon_def = structures::get_weapon_def(event_param);
			auto weapon_complete_def = structures::get_weapon_complete_def(event_param);

			if (weapon_complete_def->killIcon)
			{
				icon_shader = weapon_complete_def->killIcon;

				if (weapon_def->flipKillIcon)
					icon_flip = true;

				if (auto icon_ratio{ weapon_def->killIconRatio }; icon_ratio > structures::weapon_icon_ratio_1to1)
				{
					icon_width *= 2.0f;

					if (icon_ratio != structures::weapon_icon_ratio_2to1)
						icon_height /= 2.0f;
				}
			}

			else
			{
				icon_shader = functions::Material_RegisterHandle("killicondied");
			}
		}

		else
		{
			method_of_death = structures::means_of_death_e(event_param - max_weapons);
			icon_shader = functions::Material_RegisterHandle("killicondied");
		}

		switch (method_of_death)
		{
		case structures::mod_melee:
			icon_shader = functions::Material_RegisterHandle("killiconmelee");
			break;
		case structures::mod_head_shot:
			icon_shader = functions::Material_RegisterHandle("killiconheadshot");
			break;
		case structures::mod_crush:
			icon_shader = functions::Material_RegisterHandle("killiconcrush");
			break;
		case structures::mod_falling:
			icon_shader = functions::Material_RegisterHandle("killiconfalling");
			break;
		case structures::mod_suicide:
			icon_shader = functions::Material_RegisterHandle("killiconsuicide");
			break;
		case structures::mod_trigger_hurt:
			icon_shader = functions::Material_RegisterHandle("killicondied");
			break;
		case structures::mod_impact:
			icon_shader = functions::Material_RegisterHandle("killiconimpact");
			break;
		}

		return functions::CL_AddMessageIcon(icon_shader, icon_width, icon_height, icon_flip);
	}
	/*
	//=====================================================================================
	*/
	void kill_feed_c::CG_Obituary(std::int32_t eventparm, structures::entity_state_s* entitystate)
	{
		if (functions::CL_IsLocalClientInGame() && functions::is_in_game_not_spectating())
		{
			if (structures::get_cg()->predictedPlayerState.clientNum == entitystate->attackerNum && entitystate->attackerNum != entitystate->otherNum && target_list.entity_is_enemy(entitystate->otherNum))
			{
				auto message_icon = get_death_icon(eventparm);

				if (configs.auto_tea_bag.current.enabled)
				{
					packets.tea_bag_timer.reset(3s);
					packets.tea_bag_pos = structures::get_centity(entitystate->otherNum)->pose.origin;

					auto auto_tea_bag_message = functions::parse_place_holders(configs.auto_tea_bag_message.current.string, entitystate->attackerNum, entitystate->otherNum);
					auto_tea_bag_message = niggerware::utils::string::find_and_replace(auto_tea_bag_message, ph_weapon_name, message_icon);

					if (!auto_tea_bag_message.empty())
					{
						if (configs.auto_tea_bag_message_from_victim.current.enabled)
						{
							if (functions::are_we_host())
							{
								functions::G_Say(structures::get_gentity(entitystate->otherNum), nullptr, 0, auto_tea_bag_message);
							}

							else
							{
								exploits.force_say_message(entitystate->otherNum, auto_tea_bag_message);
							}
						}

						else
						{
							functions::Cbuf_AddText(niggerware::utils::string::va("say \"%s\";", auto_tea_bag_message.c_str()));
						}
					}
				}

				if (configs.kill_spam.current.enabled)
				{
					auto kill_spam_message = functions::parse_place_holders(configs.kill_spam_message.current.string, entitystate->attackerNum, entitystate->otherNum);
					kill_spam_message = niggerware::utils::string::find_and_replace(kill_spam_message, ph_weapon_name, message_icon);

					if (!kill_spam_message.empty())
					{
						if (configs.kill_spam_message_from_victim.current.enabled)
						{
							if (functions::are_we_host())
							{
								functions::G_Say(structures::get_gentity(entitystate->otherNum), nullptr, 0, kill_spam_message);
							}

							else
							{
								exploits.force_say_message(entitystate->otherNum, kill_spam_message);
							}
						}

						else
						{
							functions::Cbuf_AddText(niggerware::utils::string::va("say \"%s\";", kill_spam_message.c_str()));
						}
					}
				}

				if (configs.name_stealer.current.enabled)
				{
					hooks.set_user_name(structures::get_client_info(entitystate->otherNum)->name);
				}

				if (configs.kill_sounds.current.integer > configs_c::kill_sounds_off)
				{
					sounds.play_kill_sound();
				}
			}

			if (structures::get_cg()->predictedPlayerState.clientNum == entitystate->otherNum)
			{
				sounds.reset();
			}
		}
	}
	/*
	//=====================================================================================
	*/
	__declspec(naked) void CG_Obituary_h()
	{
		__asm
		{
			pushad
			mov event_param, ecx
			mov entity_state, eax
		}

		kill_feed.CG_Obituary(event_param, entity_state);

		__asm
		{
			popad
			jmp CG_Obituary_o
		}
	}
}

//=====================================================================================