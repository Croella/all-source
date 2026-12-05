require( "T6.HardwareProfileLeftRightSelector" )
require( "T6.HardwareProfileLeftRightSlider" )
require( "T6.KeyBindSelector" )
require( "T6.CategoryCarousel" )
require( "T6.Menus.OptionsControls" )
require( "T6.Menus.OptionsSettings" )
require( "T6.Menus.SafeAreaMenu" )
require( "T6.Menus.SystemInfoMenu" )
require( "T6.AudioSettingsOptions" )
require( "T6.BrightnessOptions" )
require( "T6.ButtonLayoutOptions" )
require( "T6.StickLayoutOptions" )

CoD.Options = {}
CoD.Options.ButtonListWidth = 500
CoD.Options.Width = 540
CoD.Options.AdjustSFX = "cac_safearea"
CoD.Options.Back = function ( f1_arg0, f1_arg1 )
	CoD.Options.UpdateWindowPosition()
	Engine.Exec( f1_arg1.controller, "updategamerprofile" )
	Engine.SaveHardwareProfile()
	Engine.ApplyHardwareProfileSettings()
	if CoD.isSinglePlayer == true then
		Engine.SendMenuResponse( f1_arg1.controller, "luisystem", "modal_stop" )
	end
	f1_arg0:goBack( f1_arg1.controller )
end

CoD.Options.CloseMenu = function ( f2_arg0, f2_arg1 )
	CoD.Options.UpdateWindowPosition()
	Engine.Exec( f2_arg1.controller, "updategamerprofile" )
	Engine.SaveHardwareProfile()
	Engine.ApplyHardwareProfileSettings()
	f2_arg0:close()
end

CoD.Options.Close = function ( f3_arg0 )
	Engine.Exec( f3_arg0:getOwner(), "updategamerprofile" )
	CoD.Menu.close( f3_arg0 )
end

CoD.Options.ApplyChanges = function ( f4_arg0, f4_arg1 )
	CoD.Options.SetDvarChanges( f4_arg0 )
	Engine.Exec( f4_arg1.controller, "vid_restart" )
end

CoD.Options.OpenControls = function ( f5_arg0, f5_arg1 )
	if f5_arg0:getParent() then
		f5_arg0:openMenu( "OptionsControlsMenu", f5_arg1.controller )
		f5_arg0:close()
	end
end

CoD.Options.OpenSettings = function ( f6_arg0, f6_arg1 )
	if f6_arg0:getParent() then
		f6_arg0:openMenu( "OptionsSettingsMenu", f6_arg1.controller )
		f6_arg0:close()
	end
end

CoD.Options.OpenSystemInfo = function ( f7_arg0, f7_arg1 )
	f7_arg0:saveState()
	f7_arg0:openMenu( "SystemInfo", f7_arg1.controller )
	f7_arg0:close()
end

CoD.Options.IsCommonLoaded = function ( f8_arg0, f8_arg1 )
	if Engine.IsCommonLoaded() then
		f8_arg0.timer:close()
		f8_arg0.spinner:close()
		f8_arg0.message:close()
		CoD.Options.AddOptionCategories( f8_arg0 )
	end
end

CoD.Options.SupportsSubtitles = function ()
	local f9_local0 = Dvar.loc_language:get()
	if f9_local0 == CoD.LANGUAGE_ENGLISH or f9_local0 == CoD.LANGUAGE_BRITISH or f9_local0 == CoD.LANGUAGE_POLISH or f9_local0 == CoD.LANGUAGE_JAPANESE or f9_local0 == CoD.LANGUAGE_FULLJAPANESE then
		return true
	else
		return false
	end
end

CoD.Options.SupportsMatureContent = function ()
	if Dvar.loc_language:get() == CoD.LANGUAGE_ENGLISH then
		return true
	else
		return false
	end
end

CoD.Options.Button_EnumProfile_SelectionChanged = function ( f11_arg0 )
	Engine.SetProfileVar( f11_arg0.parentSelectorButton.m_currentController, f11_arg0.parentSelectorButton.m_profileVarName, f11_arg0.value )
	f11_arg0.parentSelectorButton.hintText = f11_arg0.extraParams.associatedHintText
	local f11_local0 = f11_arg0.parentSelectorButton:getParent()
	if f11_local0 ~= nil and f11_local0.hintText ~= nil then
		f11_local0.hintText:updateText( f11_arg0.parentSelectorButton.hintText )
	end
end

CoD.Options.Button_AddChoices = function ( f12_arg0 )
	if f12_arg0.strings == nil or #f12_arg0.strings == 0 then
		return 
	end
	for f12_local0 = 1, #f12_arg0.strings, 1 do
		f12_arg0:addChoice( f12_arg0.strings[f12_local0], f12_arg0.values[f12_local0] )
	end
end

CoD.Options.Button_AddChoices_EnabledOrDisabled = function ( f13_arg0 )
	f13_arg0.strings = {
		Engine.Localize( "MENU_DISABLED_CAPS" ),
		Engine.Localize( "MENU_ENABLED_CAPS" )
	}
	f13_arg0.values = {
		0,
		1
	}
	CoD.Options.Button_AddChoices( f13_arg0 )
end

CoD.Options.Button_AddChoices_OnOrOff = function ( f14_arg0 )
	f14_arg0.strings = {
		Engine.Localize( "MENU_OFF_CAPS" ),
		Engine.Localize( "MENU_ON_CAPS" )
	}
	f14_arg0.values = {
		0,
		1
	}
	CoD.Options.Button_AddChoices( f14_arg0 )
end

CoD.Options.Button_AddChoices_YesOrNo = function ( f15_arg0 )
	f15_arg0.strings = {
		Engine.Localize( "MENU_NO_CAPS" ),
		Engine.Localize( "MENU_YES_CAPS" )
	}
	f15_arg0.values = {
		0,
		1
	}
	CoD.Options.Button_AddChoices( f15_arg0 )
end

CoD.Options.AddHardwareProfileLeftRightSelector = function ( f16_arg0, f16_arg1, f16_arg2, f16_arg3, f16_arg4, f16_arg5 )
	local f16_local0 = CoD.HardwareProfileLeftRightSelector.new( f16_arg1, f16_arg2, f16_arg4, {
		leftAnchor = true,
		rightAnchor = true,
		left = 0,
		right = 0,
		topAnchor = true,
		bottomAnchor = false,
		top = 0,
		bottom = CoD.CoD9Button.Height
	} )
	f16_local0.hintText = f16_arg3
	f16_local0:setPriority( f16_arg5 )
	CoD.ButtonList.AssociateHintTextListenerToButton( f16_local0 )
	f16_arg0.m_selectors[f16_arg2] = f16_local0
	f16_arg0:addElement( f16_local0 )
	return f16_local0
end

CoD.Options.AddHardwareProfileLeftRightSlider = function ( f17_arg0, f17_arg1, f17_arg2, f17_arg3, f17_arg4, f17_arg5, f17_arg6, f17_arg7 )
	local f17_local0 = CoD.HardwareProfileLeftRightSlider.new( f17_arg1, f17_arg2, f17_arg3, f17_arg4, f17_arg6, {
		leftAnchor = true,
		rightAnchor = true,
		left = 0,
		right = 0,
		topAnchor = true,
		bottomAnchor = false,
		top = 0,
		bottom = CoD.CoD9Button.Height
	} )
	f17_local0.hintText = f17_arg5
	f17_local0:setPriority( f17_arg7 )
	CoD.ButtonList.AssociateHintTextListenerToButton( f17_local0 )
	f17_arg0.m_selectors[f17_arg2] = f17_local0
	f17_arg0:addElement( f17_local0 )
	return f17_local0
end

CoD.Options.AddLeftRightSelector = function ( f18_arg0, f18_arg1, f18_arg2, f18_arg3, f18_arg4, f18_arg5 )
	local f18_local0 = CoD.LeftRightSelector.new( f18_arg1, f18_arg2, f18_arg4, {
		leftAnchor = true,
		rightAnchor = true,
		left = 0,
		right = 0,
		topAnchor = true,
		bottomAnchor = false,
		top = 0,
		bottom = CoD.CoD9Button.Height
	} )
	f18_local0.hintText = f18_arg3
	f18_local0:setPriority( f18_arg5 )
	CoD.ButtonList.AssociateHintTextListenerToButton( f18_local0 )
	f18_arg0:addElement( f18_local0 )
	return f18_local0
end

CoD.Options.AddVoiceMeter = function ( f19_arg0, f19_arg1, f19_arg2, f19_arg3 )
	local f19_local0 = CoD.OptionElement.new( f19_arg1, nil, {
		leftAnchor = true,
		rightAnchor = true,
		left = 0,
		right = 0,
		topAnchor = true,
		bottomAnchor = false,
		top = 0,
		bottom = CoD.CoD9Button.Height
	} )
	f19_local0.id = "VoiceMeter"
	f19_local0.hintText = f19_arg2
	CoD.ButtonList.AssociateHintTextListenerToButton( f19_local0 )
	local self = LUI.UIElement.new()
	self:setLeftRight( true, false, 0, 300 )
	self:setTopBottom( true, true, 0, 0 )
	self:setupVoiceMeter( 20 )
	f19_local0.horizontalList:addElement( self )
	f19_arg0:addElement( f19_local0 )
end

CoD.Options.AddApplyPrompt = function ( f20_arg0 )
	if f20_arg0.applyPrompt == nil then
		f20_arg0.applyPrompt = CoD.ButtonPrompt.new( "alt1", Engine.Localize( "MENU_APPLY_CAPS" ), f20_arg0, "open_apply_popup", false, false, false, false, "F" )
	end
	f20_arg0:addRightButtonPrompt( f20_arg0.applyPrompt )
end

CoD.Options.AddResetPrompt = function ( f21_arg0 )
	if f21_arg0.resetPrompt == nil then
		f21_arg0.resetPrompt = CoD.ButtonPrompt.new( "alt2", Engine.Localize( "MENU_RESET_TO_DEFAULT" ), f21_arg0, "open_default_popup", false, false, false, false, "R" )
	end
	f21_arg0:addRightButtonPrompt( f21_arg0.resetPrompt )
end

CoD.Options.RegisterSocialEventHandlers = function ( f22_arg0 )
	f22_arg0:registerEventHandler( "check_for_youtube_account", CoD.Options.CheckForYouTubeAccount )
	f22_arg0:registerEventHandler( "youtube_connect_complete", CoD.Options.YouTubeConnectComplete )
	f22_arg0:registerEventHandler( "check_for_twitter_account", CoD.Options.CheckForTwitterAccount )
	f22_arg0:registerEventHandler( "twitter_connect_complete", CoD.Options.TwitterConnectComplete )
	f22_arg0:registerEventHandler( "twitch_connect_complete", CoD.Options.TwitchConnectComplete )
end

CoD.Options.AddYouTubeButton = function ( f23_arg0, f23_arg1 )
	f23_arg0.youtubeAccountButton = f23_arg0.buttonList:addButton( Engine.Localize( "MENU_LINK_TO_YOUTUBE_CAPS" ), Engine.Localize( "MENU_LINK_YOUTUBE_DESC" ) )
	CoD.Options.UpdateYouTubeButtonText( f23_arg0.youtubeAccountButton, f23_arg1 )
	f23_arg0.youtubeAccountButton:setActionEventName( "youtube_connect" )
end

CoD.Options.UpdateYouTubeButtonText = function ( f24_arg0, f24_arg1 )
	if not Engine.IsYouTubeAccountRegistered( f24_arg1 ) then
		f24_arg0:setLabel( Engine.Localize( "MENU_LINK_TO_YOUTUBE_CAPS" ) )
	else
		f24_arg0:setLabel( Engine.Localize( "MENU_UNLINK_FROM_YOUTUBE_CAPS" ) )
	end
	if CoD.isZombie and f24_arg0.brackets then
		f24_arg0.brackets:setAlpha( 0 )
	end
end

CoD.Options.CheckForYouTubeAccount = function ( f25_arg0, f25_arg1 )
	if not Engine.IsYouTubeAccountChecked( f25_arg1.controller ) then
		return 
	else
		CoD.Options.AddYouTubeButton( f25_arg0, f25_arg1.controller )
		f25_arg0.youtubeCheckTimer:close()
		f25_arg0.youtubeCheckTimer = nil
	end
end

CoD.Options.OpenYouTubeConnect = function ( f26_arg0, f26_arg1 )
	if not Engine.IsYouTubeAccountChecked( controller ) or not Engine.IsYouTubeAccountRegistered( controller ) then
		f26_arg0:openPopup( "YouTube_Connect", f26_arg1.controller )
	else
		f26_arg0:openPopup( "YouTube_UnRegister", f26_arg1.controller )
	end
end

CoD.Options.YouTubeConnectComplete = function ( f27_arg0, f27_arg1 )
	CoD.Options.UpdateYouTubeButtonText( f27_arg0.youtubeAccountButton, f27_arg1.controller )
end

CoD.Options.AddTwitterButton = function ( f28_arg0, f28_arg1 )
	f28_arg0.twitterAccountButton = f28_arg0.buttonList:addButton( Engine.Localize( "MENU_LINK_TO_TWITTER_CAPS" ), Engine.Localize( "MENU_LINK_TWITTER_DESC" ) )
	CoD.Options.UpdateTwitterButtonText( f28_arg0.twitterAccountButton, f28_arg1 )
	f28_arg0.twitterAccountButton:setActionEventName( "twitter_connect" )
end

CoD.Options.UpdateTwitterButtonText = function ( f29_arg0, f29_arg1 )
	if not Engine.IsTwitterAccountRegistered( f29_arg1 ) then
		f29_arg0.label:setText( Engine.Localize( "MENU_LINK_TO_TWITTER_CAPS" ) )
	else
		f29_arg0.label:setText( Engine.Localize( "MENU_UNLINK_FROM_TWITTER_CAPS" ) )
	end
end

CoD.Options.CheckForTwitterAccount = function ( f30_arg0, f30_arg1 )
	if not Engine.IsTwitterAccountChecked( f30_arg1.controller ) then
		return 
	else
		CoD.Options.AddTwitterButton( f30_arg0, f30_arg1.controller )
		f30_arg0.twitterCheckTimer:close()
		f30_arg0.twitterCheckTimer = nil
	end
end

CoD.Options.OpenTwitterConnect = function ( f31_arg0, f31_arg1 )
	if not Engine.IsTwitterAccountChecked( f31_arg1.controller ) or not Engine.IsTwitterAccountRegistered( f31_arg1.controller ) then
		f31_arg0:openPopup( "Twitter_Connect", f31_arg1.controller )
	else
		f31_arg0:openPopup( "Twitter_UnRegister", f31_arg1.controller )
	end
end

CoD.Options.TwitterConnectComplete = function ( f32_arg0, f32_arg1 )
	CoD.Options.UpdateTwitterButtonText( f32_arg0.twitterAccountButton, f32_arg1.controller )
end

CoD.Options.AddTwitchButton = function ( f33_arg0, f33_arg1 )
	if CoD.Twitch.IsRegistered( f33_arg1 ) then
		f33_arg0.twitchAccountButton = f33_arg0.buttonList:addButton( Engine.Localize( "MENU_UNLINK_FROM_TWITCH_CAPS" ), Engine.Localize( "MENU_LINK_TWITCH_DESC" ) )
		f33_arg0.twitchAccountButton:setActionEventName( "twitch_connect" )
	end
end

CoD.Options.OpenTwitchConnect = function ( f34_arg0, f34_arg1 )
	if CoD.Twitch.IsRegistered( f34_arg1.controller ) then
		f34_arg0:openPopup( "Twitch_UnRegister", f34_arg1.controller )
	end
end

CoD.Options.TwitchConnectComplete = function ( f35_arg0, f35_arg1 )
	if f35_arg0.twitchAccountButton then
		f35_arg0.twitchAccountButton:close()
		f35_arg0.buttonList:processEvent( {
			name = "gain_focus",
			controller = f35_arg1.controller
		} )
	end
end

CoD.Options.UpdateWindowPosition = function ()
	Engine.SetHardwareProfileValue( "vid_xpos", Dvar.vid_xpos:get() )
	Engine.SetHardwareProfileValue( "vid_ypos", Dvar.vid_ypos:get() )
	Engine.SetHardwareProfileValue( "sd_xa2_device_guid", UIExpression.DvarString( nil, "sd_xa2_device_guid" ) )
end

CoD.Options.BumperControlOverride = function ( f37_arg0, f37_arg1 )
	if LUI.UIElement.handleGamepadButton( f37_arg0, f37_arg1 ) == true then
		return true
	end
	local f37_local0 = nil
	if f37_arg1.down == true then
		if f37_arg1.button == "shoulderr" then
			f37_local0 = 1
		elseif f37_arg1.button == "shoulderl" then
			f37_local0 = -1
		end
	end
	if f37_local0 ~= nil and f37_arg0.m_currentItem ~= nil then
		f37_arg0:scrollToItem( f37_arg0.m_currentItem + f37_local0, f37_arg0.m_scrollTime )
	end
end

CoD.Options.SetupTabManager = function ( f38_arg0, f38_arg1 )
	local f38_local0 = CoD.Menu.TitleHeight + CoD.MFTabManager.TabHeight + 15
	local f38_local1 = CoD.ButtonPrompt.Height
	local self = LUI.UIElement.new()
	self:setLeftRight( true, true, 0, 0 )
	self:setTopBottom( true, true, f38_local0, -f38_local1 )
	f38_arg0:addElement( self )
	local f38_local3 = CoD.Menu.TitleHeight + 15
	local f38_local4 = CoD.MFTabManager.new( self, nil, nil, CoD.BOIIOrange )
	if f38_arg1 then
		f38_local4:setLeftRight( false, false, -f38_arg1 / 2, f38_arg1 / 2 )
	else
		f38_local4:setLeftRight( true, true, 0, 0 )
	end
	f38_local4:setTopBottom( true, false, f38_local3, f38_local3 + CoD.MFTabManager.TabHeight )
	f38_local4:setTabAlignment( LUI.Alignment.Center )
	f38_local4:setTabSpacing( 20 )
	f38_arg0.tabManager = f38_local4
	f38_arg0:addElement( f38_local4 )
	return f38_local4
end

CoD.Options.CreateButtonList = function ()
	local f39_local0 = CoD.Options.ButtonListWidth
	local f39_local1 = 20
	local f39_local2 = CoD.ButtonList.new()
	if CoD.isSinglePlayer then
		f39_local2:setLeftRight( false, false, -f39_local0 / 2, f39_local0 / 2 )
		f39_local2:setTopBottom( true, true, f39_local1, 0 )
	else
		f39_local2:setLeftRight( true, false, 0, f39_local0 )
		f39_local2:setTopBottom( true, true, f39_local1, 0 )
		f39_local2.hintText:setLeftRight( true, false, 0, 800 )
	end
	f39_local2.addHardwareProfileLeftRightSelector = CoD.Options.AddHardwareProfileLeftRightSelector
	f39_local2.addHardwareProfileLeftRightSlider = CoD.Options.AddHardwareProfileLeftRightSlider
	f39_local2.addLeftRightSelector = CoD.Options.AddLeftRightSelector
	f39_local2.addVoiceMeter = CoD.Options.AddVoiceMeter
	f39_local2.m_selectors = {}
	return f39_local2
end


local addspacer = function ( owner, rightalign, priority )
	local self = LUI.UIElement.new( {
		leftAnchor = true,
		rightAnchor = false,
		left = 0,
		right = rightalign,
		topAnchor = true,
		bottomAnchor = true,
		top = 0,
		bottom = 0
	} )
	self:setPriority( priority )
	f1_arg0:addElement( self )
	return self
end

CoD.Options.AddOptionCategories = function ( f40_arg0 )
	if UIExpression.IsInGame() == 0 then
		f40_arg0.systemInfoButton = CoD.ButtonPrompt.new( "select", Engine.Localize( "MENU_SYSTEM_INFO_CAPS" ), f40_arg0, "open_system_info", nil, nil, nil, nil, "S" )
		f40_arg0:addRightButtonPrompt( f40_arg0.systemInfoButton )
	end
	local f40_local0, f40_local1, playercard, unlockables = nil
	local f40_local2 = CoD.ButtonList.new()
	if UIExpression.IsInGame() == 0 then
		local f40_local3 = 50
		local f40_local4 = 30
		local f40_local5 = 300
		local f40_local6 = 2 * (f40_local3 + f40_local4) - f40_local4
		f40_local2:setLeftRight( false, false, -f40_local5 / 2, f40_local5 / 2 )
		f40_local2:setTopBottom( false, false, -(f40_local6 / 2) - 100, f40_local6 / 2 )
		f40_local2:setSpacing( f40_local4 )
		f40_local0 = f40_local2:addNavButton( Engine.Localize( "MENU_SETTINGS_CAPS" ), "open_settings" )
		f40_local1 = f40_local2:addNavButton( Engine.Localize( "MENU_CONTROLS_CAPS" ), "open_controls" )
		unlockables = f40_local2:addNavButton( "UNLOCKABLES", "open_unlockables" )
		playercard = f40_local2:addNavButton( "PLAYERCARD", "open_playercard" )
		if not CoD.isSinglePlayer then
			f40_local0.brackets:close()
			f40_local1.brackets:close()
			playercard.brackets:close()
			unlockables.brackets:close()
		end
	else
		if CoD.isSinglePlayer then
			f40_local2:setLeftRight( false, false, -CoD.ObjectiveInfoMenu.ElementWidth - CoD.ObjectiveInfoMenu.ElementSpacing / 2, -CoD.ObjectiveInfoMenu.ElementSpacing / 2 )
			f40_local2:setTopBottom( true, true, CoD.ObjectiveInfoMenu.Pause_ButtonsTopAnchor, 0 )
		else
			f40_local2:setLeftRight( true, false, 0, CoD.ButtonList.DefaultWidth )
			f40_local2:setTopBottom( true, true, CoD.Menu.TitleHeight + 50, 0 )
		end
		if not CoD.isMultiplayer then
			f40_local2:setButtonBackingAnimationState( {
				leftAnchor = true,
				rightAnchor = true,
				left = -5,
				right = 0,
				topAnchor = true,
				bottomAnchor = true,
				top = 0,
				bottom = 0,
				material = RegisterMaterial( "menu_mp_small_row" )
			} )
		end
		f40_local0 = f40_local2:addButton( Engine.Localize( "MENU_SETTINGS_CAPS" ) )
		f40_local0:setActionEventName( "open_settings" )
		f40_local1 = f40_local2:addButton( Engine.Localize( "MENU_CONTROLS_CAPS" ) )
		f40_local1:setActionEventName( "open_controls" )
	end
	f40_arg0:addElement( f40_local2 )
	f40_local0:processEvent( {
		name = "gain_focus"
	} )
	if CoD.isSinglePlayer == true and Engine.IsMenuLevel() == true then
		f40_arg0:setPreviousMenu( "CampaignMenu" )
	end
	Engine.SyncHardwareProfileWithDvars()
end

CoD.Playercard = {}
CoD.Playercard.NameMaxLength = 32

CoD.Playercard.GetNameLabel = function ()
	return "NAME: " .. UIExpression.DvarString( nil, "name" )
end

CoD.Playercard.OpenNameKeyboard = function ( f1_arg0, f1_arg1 )
	local f1_local0 = string.gsub( UIExpression.DvarString( nil, "name" ), "\"", "" )
	Engine.Exec( f1_arg1.controller, "ui_keyboard_new " .. CoD.KEYBOARD_TYPE_TEXT_MESSAGE .. " \"ENTER NAME\" \"" .. f1_local0 .. "\" " .. CoD.Playercard.NameMaxLength )
end

CoD.Playercard.NameEntered = function ( f2_arg0, f2_arg1 )
	if f2_arg1.type ~= CoD.KEYBOARD_TYPE_TEXT_MESSAGE or f2_arg1.input == nil or f2_arg1.input == "" then
		return
	end
	Engine.SetDvar( "name", f2_arg1.input )
	f2_arg0.nameButton:setLabel( CoD.Playercard.GetNameLabel() )
	CoD.PlayercardMenu.RefreshCard( f2_arg0.card )
end

CoD.ReduxEmblemData = {}
CoD.ReduxEmblemData.Icons = {
	{ id = 0, material = "em_weapon_kard", category = "weapon" },
	{ id = 1, material = "em_weapon_fnp45", category = "weapon" },
	{ id = 2, material = "em_weapon_b23r", category = "weapon" },
	{ id = 3, material = "em_weapon_judge", category = "weapon" },
	{ id = 4, material = "em_weapon_five_seven", category = "weapon" },
	{ id = 5, material = "em_weapon_mp7", category = "weapon" },
	{ id = 6, material = "em_weapon_skorpion", category = "weapon" },
	{ id = 7, material = "em_weapon_pdw", category = "weapon" },
	{ id = 8, material = "em_weapon_chicom", category = "weapon" },
	{ id = 9, material = "em_weapon_msmc", category = "weapon" },
	{ id = 10, material = "em_weapon_vector", category = "weapon" },
	{ id = 11, material = "em_weapon_m8a1", category = "weapon" },
	{ id = 12, material = "em_weapon_scar", category = "weapon" },
	{ id = 13, material = "em_weapon_an94", category = "weapon" },
	{ id = 14, material = "em_weapon_sig556", category = "weapon" },
	{ id = 15, material = "em_weapon_type95", category = "weapon" },
	{ id = 16, material = "em_weapon_sa58", category = "weapon" },
	{ id = 17, material = "em_weapon_smr", category = "weapon" },
	{ id = 18, material = "em_weapon_m27", category = "weapon" },
	{ id = 19, material = "em_weapon_tar", category = "weapon" },
	{ id = 20, material = "em_weapon_mk48", category = "weapon" },
	{ id = 21, material = "em_weapon_qbb", category = "weapon" },
	{ id = 22, material = "em_weapon_lsat", category = "weapon" },
	{ id = 23, material = "em_weapon_hamr", category = "weapon" },
	{ id = 24, material = "em_weapon_ballista", category = "weapon" },
	{ id = 25, material = "em_weapon_svu", category = "weapon" },
	{ id = 26, material = "em_weapon_dsr", category = "weapon" },
	{ id = 27, material = "em_weapon_xpr", category = "weapon" },
	{ id = 28, material = "em_weapon_mcs", category = "weapon" },
	{ id = 29, material = "em_weapon_m1216", category = "weapon" },
	{ id = 30, material = "em_weapon_saiga", category = "weapon" },
	{ id = 31, material = "em_weapon_ksg", category = "weapon" },
	{ id = 32, material = "em_weapon_smaw", category = "weapon" },
	{ id = 33, material = "em_weapon_fhj", category = "weapon" },
	{ id = 34, material = "em_weapon_rpg", category = "weapon" },
	{ id = 35, material = "em_weapon_riot_shield", category = "weapon" },
	{ id = 36, material = "em_weapon_crossbow", category = "weapon" },
	{ id = 37, material = "em_weapon_balistic_knife", category = "weapon" },
	{ id = 38, material = "em_ffa_crush_victory", category = "icon" },
	{ id = 39, material = "em_tdm_crush_victory", category = "icon" },
	{ id = 40, material = "em_sd_crush_victory", category = "icon" },
	{ id = 41, material = "em_hq_crush_victory", category = "icon" },
	{ id = 42, material = "em_dom_crush_victory", category = "icon" },
	{ id = 43, material = "em_ctf_crush_victory", category = "icon" },
	{ id = 44, material = "em_dem_crush_victory", category = "icon" },
	{ id = 45, material = "em_koth_crush_victory", category = "icon" },
	{ id = 46, material = "em_koth_shutout", category = "icon" },
	{ id = 47, material = "em_tdm_relentless", category = "icon" },
	{ id = 48, material = "em_tdm_triple_kill", category = "icon" },
	{ id = 49, material = "em_tdm_avenger", category = "icon" },
	{ id = 50, material = "em_tdm_savior", category = "icon" },
	{ id = 51, material = "em_ffa_unstoppable", category = "icon" },
	{ id = 52, material = "em_sd_clutch", category = "icon" },
	{ id = 53, material = "em_sd_last_man", category = "icon" },
	{ id = 54, material = "em_sd_hard_to_kill", category = "icon" },
	{ id = 55, material = "em_sd_shutout", category = "icon" },
	{ id = 56, material = "em_sd_bomb_protector", category = "icon" },
	{ id = 57, material = "em_sd_interruption", category = "icon" },
	{ id = 58, material = "em_dem_bomb_protector", category = "icon" },
	{ id = 59, material = "em_dem_interruption", category = "icon" },
	{ id = 60, material = "em_starburst2_full", category = "icon" },
	{ id = 61, material = "em_dom_double_denied", category = "icon" },
	{ id = 62, material = "em_dom_bravo_hot", category = "icon" },
	{ id = 63, material = "em_dom_alpha_lockdown", category = "icon" },
	{ id = 64, material = "em_dom_bravo_lockdown", category = "icon" },
	{ id = 65, material = "em_dom_charlie_lockdown", category = "icon" },
	{ id = 66, material = "em_dem_synch_attack", category = "icon" },
	{ id = 67, material = "em_koth_point_man", category = "icon" },
	{ id = 68, material = "em_koth_annihilation_victory", category = "icon" },
	{ id = 69, material = "em_old_gun01", category = "icon" },
	{ id = 70, material = "em_feather_duster01", category = "icon" },
	{ id = 71, material = "em_cleaver01", category = "icon" },
	{ id = 72, material = "em_lips01_full", category = "icon" },
	{ id = 73, material = "em_bandage01", category = "icon" },
	{ id = 74, material = "em_glasses02_full", category = "icon" },
	{ id = 75, material = "em_pocketwatch01", category = "icon" },
	{ id = 76, material = "em_prestige02a_full", category = "icon" },
	{ id = 77, material = "em_say_hello", category = "icon" },
	{ id = 78, material = "em_shrunk_head01", category = "icon" },
	{ id = 79, material = "em_tin_star01", category = "icon" },
	{ id = 80, material = "em_ninja_mask01", category = "icon" },
	{ id = 81, material = "em_hacker_tool01", category = "icon" },
	{ id = 82, material = "em_present01_full", category = "icon" },
	{ id = 83, material = "em_boltcutter01", category = "icon" },
	{ id = 84, material = "em_lizard01", category = "icon" },
	{ id = 85, material = "em_broom01", category = "icon" },
	{ id = 86, material = "em_bullet_belt_full", category = "icon" },
	{ id = 87, material = "em_flak_jacket01", category = "icon" },
	{ id = 88, material = "em_phone01", category = "icon" },
	{ id = 89, material = "em_ha_ha01", category = "icon" },
	{ id = 90, material = "em_combat_axe01", category = "icon" },
	{ id = 91, material = "em_vulture_full", category = "icon" },
	{ id = 92, material = "em_explode01", category = "icon" },
	{ id = 93, material = "em_bolt02_full", category = "icon" },
	{ id = 94, material = "em_shock_charge01", category = "icon" },
	{ id = 95, material = "em_splat2_full", category = "icon" },
	{ id = 96, material = "em_football_full", category = "icon" },
	{ id = 97, material = "em_grim_reaper01", category = "icon" },
	{ id = 98, material = "em_skull01_full", category = "icon" },
	{ id = 99, material = "em_skull04_full", category = "icon" },
	{ id = 100, material = "em_triple_kill", category = "icon" },
	{ id = 101, material = "em_crosshair01", category = "icon" },
	{ id = 102, material = "em_plus_sign01", category = "icon" },
	{ id = 103, material = "em_claymore01", category = "icon" },
	{ id = 104, material = "em_silverback_full", category = "icon" },
	{ id = 105, material = "em_car01", category = "icon" },
	{ id = 106, material = "em_dolphin_full", category = "icon" },
	{ id = 107, material = "em_ladder01", category = "icon" },
	{ id = 108, material = "em_shield01_full", category = "icon" },
	{ id = 109, material = "em_grenade01", category = "icon" },
	{ id = 110, material = "em_soldier_back01", category = "icon" },
	{ id = 111, material = "em_soldier_gunfighter01", category = "icon" },
	{ id = 112, material = "em_streak_killjoy", category = "icon" },
	{ id = 113, material = "em_streak_pest_control", category = "icon" },
	{ id = 114, material = "em_streak_drones_eliminated", category = "icon" },
	{ id = 115, material = "em_streak_dog_pound", category = "icon" },
	{ id = 116, material = "em_dog1_full", category = "icon" },
	{ id = 117, material = "em_streak_opportunistic", category = "icon" },
	{ id = 118, material = "em_streak_max_payload", category = "icon" },
	{ id = 119, material = "em_streak_anti_swatter", category = "icon" },
	{ id = 120, material = "em_streak_threat_neutral", category = "icon" },
	{ id = 121, material = "em_streak_special_delivery", category = "icon" },
	{ id = 122, material = "em_streak_rc_multi_bomber", category = "icon" },
	{ id = 123, material = "em_streak_heavy_cover", category = "icon" },
	{ id = 124, material = "em_streak_thumper", category = "icon" },
	{ id = 125, material = "em_streak_shredder", category = "icon" },
	{ id = 126, material = "em_streak_focus_fire", category = "icon" },
	{ id = 127, material = "em_streak_tracker", category = "icon" },
	{ id = 128, material = "em_streak_guide_dogs", category = "icon" },
	{ id = 129, material = "em_streak_hard_counter", category = "icon" },
	{ id = 130, material = "em_streak_overcooked", category = "icon" },
	{ id = 131, material = "em_streak_cancelled_out", category = "icon" },
	{ id = 132, material = "em_streak_assault_package", category = "icon" },
	{ id = 133, material = "em_streak_support_package", category = "icon" },
	{ id = 134, material = "em_streak_small_game", category = "icon" },
	{ id = 135, material = "em_streak_big_game", category = "icon" },
	{ id = 136, material = "em_thief", category = "icon" },
	{ id = 137, material = "em_shape_circle_half", category = "symbol" },
	{ id = 138, material = "em_shape_circle_quarter", category = "symbol" },
	{ id = 139, material = "em_shape_odd_028", category = "symbol" },
	{ id = 140, material = "em_shape_odd_029", category = "symbol" },
	{ id = 141, material = "em_shape_odd_030", category = "symbol" },
	{ id = 142, material = "em_shape_odd_031", category = "symbol" },
	{ id = 143, material = "em_shape_scribble01", category = "symbol" },
	{ id = 144, material = "em_shape_square_rounded", category = "symbol" },
	{ id = 145, material = "em_shape_star01", category = "symbol" },
	{ id = 146, material = "em_shape_star01_half", category = "symbol" },
	{ id = 147, material = "em_shape_star02", category = "symbol" },
	{ id = 148, material = "em_shape_star02_half", category = "symbol" },
	{ id = 149, material = "em_shape_trap01", category = "symbol" },
	{ id = 150, material = "em_shape_triangle_rounded", category = "symbol" },
	{ id = 151, material = "em_shape_tube01", category = "symbol" },
	{ id = 152, material = "em_shape_tube01_half", category = "symbol" },
	{ id = 153, material = "em_shape_odd_001", category = "symbol" },
	{ id = 154, material = "em_shape_odd_002", category = "symbol" },
	{ id = 155, material = "em_shape_odd_003", category = "symbol" },
	{ id = 156, material = "em_shape_odd_004", category = "symbol" },
	{ id = 157, material = "em_shape_odd_005", category = "symbol" },
	{ id = 158, material = "em_shape_odd_006", category = "symbol" },
	{ id = 159, material = "em_shape_odd_007", category = "symbol" },
	{ id = 160, material = "em_shape_odd_008", category = "symbol" },
	{ id = 161, material = "em_shape_odd_009", category = "symbol" },
	{ id = 162, material = "em_shape_odd_010", category = "symbol" },
	{ id = 163, material = "em_shape_odd_011", category = "symbol" },
	{ id = 164, material = "em_shape_odd_012", category = "symbol" },
	{ id = 165, material = "em_shape_odd_013", category = "symbol" },
	{ id = 166, material = "em_shape_odd_014", category = "symbol" },
	{ id = 167, material = "em_shape_odd_015", category = "symbol" },
	{ id = 168, material = "em_shape_odd_016", category = "symbol" },
	{ id = 169, material = "em_shape_odd_017", category = "symbol" },
	{ id = 170, material = "em_shape_odd_018", category = "symbol" },
	{ id = 171, material = "em_shape_odd_019", category = "symbol" },
	{ id = 172, material = "em_shape_odd_020", category = "symbol" },
	{ id = 173, material = "em_shape_odd_021", category = "symbol" },
	{ id = 174, material = "em_shape_odd_022", category = "symbol" },
	{ id = 175, material = "em_shape_odd_023", category = "symbol" },
	{ id = 176, material = "em_shape_odd_024", category = "symbol" },
	{ id = 177, material = "em_shape_odd_025", category = "symbol" },
	{ id = 178, material = "em_shape_odd_026", category = "symbol" },
	{ id = 179, material = "em_shape_odd_027", category = "symbol" },
	{ id = 180, material = "em_shape_odd_038", category = "symbol" },
	{ id = 181, material = "em_asterisk_full", category = "symbol" },
	{ id = 182, material = "em_biohazard_full", category = "symbol" },
	{ id = 183, material = "em_curvedline_full", category = "symbol" },
	{ id = 184, material = "em_happyface_outline", category = "symbol" },
	{ id = 185, material = "em_heart_full", category = "symbol" },
	{ id = 186, material = "em_star04_full", category = "symbol" },
	{ id = 187, material = "em_triangle01_full", category = "symbol" },
	{ id = 188, material = "em_tent01_full", category = "symbol" },
	{ id = 189, material = "em_wotsit_full", category = "symbol" },
	{ id = 190, material = "em_snowflake_full", category = "symbol" },
	{ id = 191, material = "em_snake01_full", category = "symbol" },
	{ id = 192, material = "em_circle_full", category = "symbol" },
	{ id = 193, material = "em_circle02_full", category = "symbol" },
	{ id = 194, material = "em_diamond_cards_full", category = "symbol" },
	{ id = 195, material = "em_rectangle01_full", category = "symbol" },
	{ id = 196, material = "em_square_full", category = "symbol" },
	{ id = 197, material = "em_treyarch_full", category = "symbol" },
	{ id = 198, material = "em_rank_pvt_full", category = "ranks" },
	{ id = 199, material = "em_rank_lcpl_full", category = "ranks" },
	{ id = 200, material = "em_rank_cpl_full", category = "ranks" },
	{ id = 201, material = "em_rank_sgt_full", category = "ranks" },
	{ id = 202, material = "em_rank_ssgt_full", category = "ranks" },
	{ id = 203, material = "em_rank_gysgt_full", category = "ranks" },
	{ id = 204, material = "em_rank_msgt_full", category = "ranks" },
	{ id = 205, material = "em_rank_mgysgt_full", category = "ranks" },
	{ id = 206, material = "em_rank_2ndlt_full", category = "ranks" },
	{ id = 207, material = "em_rank_lt_full", category = "ranks" },
	{ id = 208, material = "em_rank_capt_full", category = "ranks" },
	{ id = 209, material = "em_rank_maj_full", category = "ranks" },
	{ id = 210, material = "em_rank_ltcol_full", category = "ranks" },
	{ id = 211, material = "em_rank_col_full", category = "ranks" },
	{ id = 212, material = "em_rank_bgen_full", category = "ranks" },
	{ id = 213, material = "em_rank_majgen_full", category = "ranks" },
	{ id = 214, material = "em_rank_ltgen_full", category = "ranks" },
	{ id = 215, material = "em_rank_gen_full", category = "ranks" },
	{ id = 216, material = "em_rank_comm_full", category = "ranks" },
	{ id = 217, material = "em_letter_a", category = "alphanumeric" },
	{ id = 218, material = "em_letter_b", category = "alphanumeric" },
	{ id = 219, material = "em_letter_c", category = "alphanumeric" },
	{ id = 220, material = "em_letter_d", category = "alphanumeric" },
	{ id = 221, material = "em_letter_e", category = "alphanumeric" },
	{ id = 222, material = "em_letter_f", category = "alphanumeric" },
	{ id = 223, material = "em_letter_g", category = "alphanumeric" },
	{ id = 224, material = "em_letter_h", category = "alphanumeric" },
	{ id = 225, material = "em_letter_i", category = "alphanumeric" },
	{ id = 226, material = "em_letter_j", category = "alphanumeric" },
	{ id = 227, material = "em_letter_k", category = "alphanumeric" },
	{ id = 228, material = "em_letter_l", category = "alphanumeric" },
	{ id = 229, material = "em_letter_m", category = "alphanumeric" },
	{ id = 230, material = "em_letter_n", category = "alphanumeric" },
	{ id = 231, material = "em_letter_o", category = "alphanumeric" },
	{ id = 232, material = "em_letter_p", category = "alphanumeric" },
	{ id = 233, material = "em_letter_q", category = "alphanumeric" },
	{ id = 234, material = "em_letter_r", category = "alphanumeric" },
	{ id = 235, material = "em_letter_s", category = "alphanumeric" },
	{ id = 236, material = "em_letter_t", category = "alphanumeric" },
	{ id = 237, material = "em_letter_u", category = "alphanumeric" },
	{ id = 238, material = "em_letter_v", category = "alphanumeric" },
	{ id = 239, material = "em_letter_w", category = "alphanumeric" },
	{ id = 240, material = "em_letter_x", category = "alphanumeric" },
	{ id = 241, material = "em_letter_y", category = "alphanumeric" },
	{ id = 242, material = "em_letter_z", category = "alphanumeric" },
	{ id = 243, material = "em_num_0", category = "alphanumeric" },
	{ id = 244, material = "em_num_1", category = "alphanumeric" },
	{ id = 245, material = "em_num_2", category = "alphanumeric" },
	{ id = 246, material = "em_num_3", category = "alphanumeric" },
	{ id = 247, material = "em_num_4", category = "alphanumeric" },
	{ id = 248, material = "em_num_5", category = "alphanumeric" },
	{ id = 249, material = "em_num_6", category = "alphanumeric" },
	{ id = 250, material = "em_num_7", category = "alphanumeric" },
	{ id = 251, material = "em_num_8", category = "alphanumeric" },
	{ id = 252, material = "em_num_9", category = "alphanumeric" },
	{ id = 253, material = "em_tdm_merciless", category = "icon" },
	{ id = 254, material = "em_tdm_ruthless", category = "icon" },
	{ id = 255, material = "em_ffa_hard_to_kill", category = "icon" },
	{ id = 256, material = "em_ffa_invincible", category = "icon" },
	{ id = 257, material = "em_elitelogo", category = "icon" },
	{ id = 258, material = "em_eliteskull", category = "icon" },
	{ id = 259, material = "em_league_icon", category = "icon" },
	{ id = 260, material = "em_weapon_peacekeeper", category = "weapon" },
}
CoD.ReduxEmblemData.Categories = {
	"weapon",
	"icon",
	"symbol",
	"ranks",
	"alphanumeric",
}
CoD.ReduxEmblemData.Swatches = {
	{ 0.2000, 0.0000, 0.0000 },
	{ 0.2000, 0.0980, 0.0000 },
	{ 0.2000, 0.2000, 0.0000 },
	{ 0.1333, 0.2784, 0.0000 },
	{ 0.0000, 0.2000, 0.0000 },
	{ 0.0000, 0.2000, 0.0980 },
	{ 0.0000, 0.2000, 0.2000 },
	{ 0.0000, 0.0980, 0.2000 },
	{ 0.0000, 0.0000, 0.2000 },
	{ 0.0980, 0.0000, 0.2000 },
	{ 0.2000, 0.0000, 0.2000 },
	{ 0.2000, 0.0000, 0.0980 },
	{ 0.0000, 0.0000, 0.0000 },
	{ 0.4000, 0.0000, 0.0000 },
	{ 0.4000, 0.2000, 0.0000 },
	{ 0.4000, 0.4000, 0.0000 },
	{ 0.2000, 0.4000, 0.0000 },
	{ 0.0000, 0.4000, 0.0000 },
	{ 0.0000, 0.4000, 0.2000 },
	{ 0.0000, 0.4000, 0.4000 },
	{ 0.0000, 0.2000, 0.4000 },
	{ 0.0000, 0.0000, 0.4000 },
	{ 0.2039, 0.0000, 0.4000 },
	{ 0.4000, 0.0000, 0.4000 },
	{ 0.4000, 0.0000, 0.2000 },
	{ 0.1255, 0.1255, 0.1255 },
	{ 0.6000, 0.0000, 0.0000 },
	{ 0.6000, 0.2980, 0.0000 },
	{ 0.6000, 0.6000, 0.0000 },
	{ 0.2980, 0.6000, 0.0000 },
	{ 0.0000, 0.6000, 0.0000 },
	{ 0.0000, 0.6000, 0.2980 },
	{ 0.0000, 0.6000, 0.6000 },
	{ 0.0000, 0.2980, 0.6000 },
	{ 0.0000, 0.0000, 0.6000 },
	{ 0.2980, 0.0000, 0.6000 },
	{ 0.6000, 0.0000, 0.6000 },
	{ 0.6000, 0.0000, 0.2980 },
	{ 0.2510, 0.2510, 0.2510 },
	{ 0.8000, 0.0000, 0.0000 },
	{ 0.8000, 0.4000, 0.0000 },
	{ 0.8000, 0.8000, 0.0000 },
	{ 0.4000, 0.8000, 0.0000 },
	{ 0.0000, 0.8000, 0.0000 },
	{ 0.0000, 0.8000, 0.4000 },
	{ 0.0000, 0.8000, 0.8000 },
	{ 0.0000, 0.4000, 0.8000 },
	{ 0.0000, 0.0000, 0.8000 },
	{ 0.4000, 0.0000, 0.8000 },
	{ 0.8000, 0.0000, 0.8000 },
	{ 0.8000, 0.0000, 0.4000 },
	{ 0.3765, 0.3765, 0.3765 },
	{ 1.0000, 0.0000, 0.0000 },
	{ 1.0000, 0.5020, 0.0000 },
	{ 1.0000, 1.0000, 0.0000 },
	{ 0.5020, 1.0000, 0.0000 },
	{ 0.0000, 1.0000, 0.0000 },
	{ 0.0000, 1.0000, 0.5020 },
	{ 0.0000, 1.0000, 1.0000 },
	{ 0.0000, 0.5020, 1.0000 },
	{ 0.0000, 0.0000, 1.0000 },
	{ 0.4980, 0.0000, 1.0000 },
	{ 1.0000, 0.0000, 1.0000 },
	{ 1.0000, 0.0000, 0.4980 },
	{ 0.5020, 0.5020, 0.5020 },
	{ 1.0000, 0.2000, 0.2000 },
	{ 1.0000, 0.6000, 0.2000 },
	{ 1.0000, 1.0000, 0.2000 },
	{ 0.6000, 1.0000, 0.2000 },
	{ 0.2000, 1.0000, 0.2000 },
	{ 0.2000, 1.0000, 0.6000 },
	{ 0.2000, 1.0000, 1.0000 },
	{ 0.2000, 0.6000, 1.0000 },
	{ 0.2000, 0.2000, 1.0000 },
	{ 0.6000, 0.2000, 1.0000 },
	{ 1.0000, 0.2000, 1.0000 },
	{ 1.0000, 0.2000, 0.6000 },
	{ 0.6275, 0.6275, 0.6275 },
	{ 1.0000, 0.4000, 0.4000 },
	{ 1.0000, 0.6980, 0.4000 },
	{ 1.0000, 1.0000, 0.4000 },
	{ 0.6980, 1.0000, 0.4000 },
	{ 0.4000, 1.0000, 0.4000 },
	{ 0.4000, 1.0000, 0.6980 },
	{ 0.4000, 1.0000, 1.0000 },
	{ 0.4000, 0.6980, 1.0000 },
	{ 0.4000, 0.4000, 1.0000 },
	{ 0.6980, 0.4000, 1.0000 },
	{ 1.0000, 0.4000, 1.0000 },
	{ 1.0000, 0.4000, 0.6980 },
	{ 0.7529, 0.7529, 0.7529 },
	{ 1.0000, 0.6000, 0.6000 },
	{ 1.0000, 0.8000, 0.6000 },
	{ 1.0000, 1.0000, 0.6000 },
	{ 0.8000, 1.0000, 0.6000 },
	{ 0.6000, 1.0000, 0.6000 },
	{ 0.6000, 1.0000, 0.8000 },
	{ 0.6000, 1.0000, 1.0000 },
	{ 0.6000, 0.8000, 1.0000 },
	{ 0.6000, 0.6000, 1.0000 },
	{ 0.8000, 0.6000, 1.0000 },
	{ 1.0000, 0.6000, 1.0000 },
	{ 1.0000, 0.6000, 0.8000 },
	{ 0.8784, 0.8784, 0.8784 },
	{ 1.0000, 0.8000, 0.8000 },
	{ 1.0000, 0.8980, 0.8000 },
	{ 1.0000, 1.0000, 0.8000 },
	{ 0.8980, 1.0000, 0.8000 },
	{ 0.8000, 1.0000, 0.8000 },
	{ 0.8000, 1.0000, 0.8980 },
	{ 0.8000, 1.0000, 1.0000 },
	{ 0.8000, 0.8980, 1.0000 },
	{ 0.8000, 0.8000, 1.0000 },
	{ 0.8980, 0.8000, 1.0000 },
	{ 1.0000, 0.8000, 1.0000 },
	{ 1.0000, 0.8000, 0.8980 },
	{ 1.0000, 1.0000, 1.0000 },
}
CoD.ReduxEmblemData.Backgrounds = {
	{ id = 0, material = "emblem_bg_default", category = "none" },
	{ id = 1, material = "emblem_bg_default", category = "general" },
	{ id = 2, material = "em_bg_wpn_attach_kap40", category = "weapons" },
	{ id = 3, material = "em_bg_wpn_camo_kap40", category = "weapons" },
	{ id = 4, material = "em_bg_wpn_complete_kap40", category = "weapons" },
	{ id = 5, material = "em_bg_wpn_attach_tac45", category = "weapons" },
	{ id = 6, material = "em_bg_wpn_camo_tac40", category = "weapons" },
	{ id = 7, material = "em_bg_wpn_complete_tac45", category = "weapons" },
	{ id = 8, material = "em_bg_wpn_attach_b23", category = "weapons" },
	{ id = 9, material = "em_bg_wpn_camo_b23", category = "weapons" },
	{ id = 10, material = "em_bg_wpn_complete_b23", category = "weapons" },
	{ id = 11, material = "em_bg_wpn_attach_judge", category = "weapons" },
	{ id = 12, material = "em_bg_wpn_camo_judge", category = "weapons" },
	{ id = 13, material = "em_bg_wpn_complete_judge", category = "weapons" },
	{ id = 14, material = "em_bg_wpn_attach_five_seven", category = "weapons" },
	{ id = 15, material = "em_bg_wpn_camo_five_seven", category = "weapons" },
	{ id = 16, material = "em_bg_wpn_complete_five_seven", category = "weapons" },
	{ id = 17, material = "em_bg_wpn_attach_mp7", category = "weapons" },
	{ id = 18, material = "em_bg_wpn_camo_mp7", category = "weapons" },
	{ id = 19, material = "em_bg_wpn_complete_mp7", category = "weapons" },
	{ id = 20, material = "em_bg_wpn_attach_skorpion", category = "weapons" },
	{ id = 21, material = "em_bg_wpn_camo_skorpion", category = "weapons" },
	{ id = 22, material = "em_bg_wpn_complete_skorpion", category = "weapons" },
	{ id = 23, material = "em_bg_wpn_attach_pdw", category = "weapons" },
	{ id = 24, material = "em_bg_wpn_camo_pdw", category = "weapons" },
	{ id = 25, material = "em_bg_wpn_complete_pdw", category = "weapons" },
	{ id = 26, material = "em_bg_wpn_attach_chicom", category = "weapons" },
	{ id = 27, material = "em_bg_wpn_camo_chicom", category = "weapons" },
	{ id = 28, material = "em_bg_wpn_complete_chicom", category = "weapons" },
	{ id = 29, material = "em_bg_wpn_attach_msmc", category = "weapons" },
	{ id = 30, material = "em_bg_wpn_camo_msmc", category = "weapons" },
	{ id = 31, material = "em_bg_wpn_complete_msmc", category = "weapons" },
	{ id = 32, material = "em_bg_wpn_attach_vector", category = "weapons" },
	{ id = 33, material = "em_bg_wpn_camo_vector", category = "weapons" },
	{ id = 34, material = "em_bg_wpn_complete_vector", category = "weapons" },
	{ id = 35, material = "em_bg_wpn_attach_m8a1", category = "weapons" },
	{ id = 36, material = "em_bg_wpn_camo_m8a1", category = "weapons" },
	{ id = 37, material = "em_bg_wpn_complete_m8a1", category = "weapons" },
	{ id = 38, material = "em_bg_wpn_attach_scar", category = "weapons" },
	{ id = 39, material = "em_bg_wpn_camo_scar", category = "weapons" },
	{ id = 40, material = "em_bg_wpn_complete_scar", category = "weapons" },
	{ id = 41, material = "em_bg_wpn_attach_an94", category = "weapons" },
	{ id = 42, material = "em_bg_wpn_camo_an94", category = "weapons" },
	{ id = 43, material = "em_bg_wpn_complete_an94", category = "weapons" },
	{ id = 44, material = "em_bg_wpn_attach_sig", category = "weapons" },
	{ id = 45, material = "em_bg_wpn_camo_sig", category = "weapons" },
	{ id = 46, material = "em_bg_wpn_complete_sig", category = "weapons" },
	{ id = 47, material = "em_bg_wpn_attach_type25", category = "weapons" },
	{ id = 48, material = "em_bg_wpn_camo_type25", category = "weapons" },
	{ id = 49, material = "em_bg_wpn_complete_type25", category = "weapons" },
	{ id = 50, material = "em_bg_wpn_attach_fal", category = "weapons" },
	{ id = 51, material = "em_bg_wpn_camo_fal", category = "weapons" },
	{ id = 52, material = "em_bg_wpn_complete_fal", category = "weapons" },
	{ id = 53, material = "em_bg_wpn_attach_smr", category = "weapons" },
	{ id = 54, material = "em_bg_wpn_camo_smr", category = "weapons" },
	{ id = 55, material = "em_bg_wpn_complete_smr", category = "weapons" },
	{ id = 56, material = "em_bg_wpn_attach_m27", category = "weapons" },
	{ id = 57, material = "em_bg_wpn_camo_m27", category = "weapons" },
	{ id = 58, material = "em_bg_wpn_complete_m27", category = "weapons" },
	{ id = 59, material = "em_bg_wpn_attach_mtar", category = "weapons" },
	{ id = 60, material = "em_bg_wpn_camo_mtar", category = "weapons" },
	{ id = 61, material = "em_bg_wpn_complete_mtar", category = "weapons" },
	{ id = 62, material = "em_bg_wpn_attach_mk48", category = "weapons" },
	{ id = 63, material = "em_bg_wpn_camo_mk48", category = "weapons" },
	{ id = 64, material = "em_bg_wpn_complete_mk48", category = "weapons" },
	{ id = 65, material = "em_bg_wpn_attach_qbb", category = "weapons" },
	{ id = 66, material = "em_bg_wpn_camo_qbb", category = "weapons" },
	{ id = 67, material = "em_bg_wpn_complete_qbb", category = "weapons" },
	{ id = 68, material = "em_bg_wpn_attach_lsat", category = "weapons" },
	{ id = 69, material = "em_bg_wpn_camo_lsat", category = "weapons" },
	{ id = 70, material = "em_bg_wpn_complete_lsat", category = "weapons" },
	{ id = 71, material = "em_bg_wpn_attach_hamr", category = "weapons" },
	{ id = 72, material = "em_bg_wpn_camo_hamr", category = "weapons" },
	{ id = 73, material = "em_bg_wpn_complete_hamr", category = "weapons" },
	{ id = 74, material = "em_bg_wpn_attach_ballista", category = "weapons" },
	{ id = 75, material = "em_bg_wpn_camo_ballista", category = "weapons" },
	{ id = 76, material = "em_bg_wpn_complete_ballista", category = "weapons" },
	{ id = 77, material = "em_bg_wpn_attach_svu", category = "weapons" },
	{ id = 78, material = "em_bg_wpn_camo_svu", category = "weapons" },
	{ id = 79, material = "em_bg_wpn_complete_svu", category = "weapons" },
	{ id = 80, material = "em_bg_wpn_attach_dsr", category = "weapons" },
	{ id = 81, material = "em_bg_wpn_camo_dsr", category = "weapons" },
	{ id = 82, material = "em_bg_wpn_complete_dsr", category = "weapons" },
	{ id = 83, material = "em_bg_wpn_attach_xpr", category = "weapons" },
	{ id = 84, material = "em_bg_wpn_camo_xpr", category = "weapons" },
	{ id = 85, material = "em_bg_wpn_complete_xpr", category = "weapons" },
	{ id = 86, material = "em_bg_wpn_attach_mcs", category = "weapons" },
	{ id = 87, material = "em_bg_wpn_camo_mcs", category = "weapons" },
	{ id = 88, material = "em_bg_wpn_complete_mcs", category = "weapons" },
	{ id = 89, material = "em_bg_wpn_attach_m1216", category = "weapons" },
	{ id = 90, material = "em_bg_wpn_camo_m1216", category = "weapons" },
	{ id = 91, material = "em_bg_wpn_complete_m1216", category = "weapons" },
	{ id = 92, material = "em_bg_wpn_attach_saiga", category = "weapons" },
	{ id = 93, material = "em_bg_wpn_camo_saiga", category = "weapons" },
	{ id = 94, material = "em_bg_wpn_complete_saiga", category = "weapons" },
	{ id = 95, material = "em_bg_wpn_attach_ksg", category = "weapons" },
	{ id = 96, material = "em_bg_wpn_camo_ksg", category = "weapons" },
	{ id = 97, material = "em_bg_wpn_complete_ksg", category = "weapons" },
	{ id = 331, material = "em_bg_wpn_attach_smaw", category = "weapons" },
	{ id = 98, material = "em_bg_wpn_camo_smaw", category = "weapons" },
	{ id = 99, material = "em_bg_wpn_complete_smaw", category = "weapons" },
	{ id = 332, material = "em_bg_wpn_attach_fhj", category = "weapons" },
	{ id = 100, material = "em_bg_wpn_camo_fhj", category = "weapons" },
	{ id = 101, material = "em_bg_wpn_complete_fhj", category = "weapons" },
	{ id = 333, material = "em_bg_wpn_attach_rpg", category = "weapons" },
	{ id = 102, material = "em_bg_wpn_camo_rpg", category = "weapons" },
	{ id = 103, material = "em_bg_wpn_complete_rpg", category = "weapons" },
	{ id = 334, material = "em_bg_wpn_attach_shield", category = "weapons" },
	{ id = 104, material = "em_bg_wpn_camo_shield", category = "weapons" },
	{ id = 105, material = "em_bg_wpn_complete_shield", category = "weapons" },
	{ id = 106, material = "em_bg_wpn_attach_crossbow", category = "weapons" },
	{ id = 111, material = "emblem_bg_bo2_griz_vet", category = "general" },
	{ id = 112, material = "emblem_bg_bo2_career_wins", category = "general" },
	{ id = 113, material = "emblem_bg_bo2_top_3_player", category = "general" },
	{ id = 114, material = "emblem_bg_bo2_hc_vet", category = "general" },
	{ id = 115, material = "emblem_bg_bo2_hc_vanquish", category = "general" },
	{ id = 116, material = "emblem_bg_bo2_hc_superior", category = "general" },
	{ id = 117, material = "emblem_bg_bo2_mt_vet", category = "general" },
	{ id = 118, material = "emblem_bg_bo2_mt_vanquish", category = "general" },
	{ id = 119, material = "emblem_bg_bo2_mt_superior", category = "general" },
	{ id = 120, material = "emblem_bg_combat_master", category = "general" },
	{ id = 121, material = "emblem_bg_ffa_hydra", category = "general" },
	{ id = 122, material = "emblem_bg_ffa_superior", category = "general" },
	{ id = 123, material = "emblem_bg_return_to_sender", category = "general" },
	{ id = 124, material = "emblem_bg_movie_star", category = "general" },
	{ id = 125, material = "emblem_bg_sit_aware", category = "general" },
	{ id = 126, material = "emblem_bg_precision_master", category = "general" },
	{ id = 127, material = "emblem_bg_masterchef", category = "general" },
	{ id = 128, material = "emblem_bg_backfire", category = "general" },
	{ id = 129, material = "emblem_bg_buzzkill", category = "general" },
	{ id = 130, material = "emblem_bg_from_grave", category = "general" },
	{ id = 131, material = "emblem_bg_backstabber", category = "general" },
	{ id = 132, material = "emblem_bg_unforgiving", category = "general" },
	{ id = 133, material = "emblem_bg_sticky", category = "general" },
	{ id = 134, material = "emblem_bg_bloodthirsty", category = "general" },
	{ id = 135, material = "emblem_bg_merciless", category = "general" },
	{ id = 136, material = "emblem_bg_ruthless", category = "general" },
	{ id = 137, material = "emblem_bg_relentless", category = "general" },
	{ id = 138, material = "emblem_bg_bo2_nuclear_killer", category = "general" },
	{ id = 139, material = "emblem_bg_double_kill", category = "general" },
	{ id = 140, material = "emblem_bg_triple_killer", category = "general" },
	{ id = 141, material = "emblem_bg_chain_killer", category = "general" },
	{ id = 142, material = "emblem_bg_mega_killer", category = "general" },
	{ id = 143, material = "emblem_bg_ultra_killer", category = "general" },
	{ id = 144, material = "emblem_bg_four_piece", category = "general" },
	{ id = 145, material = "emblem_bg_master", category = "general" },
	{ id = 146, material = "emblem_bg_xray", category = "general" },
	{ id = 147, material = "emblem_bg_spotter", category = "general" },
	{ id = 148, material = "emblem_bg_laid_to_rest", category = "general" },
	{ id = 149, material = "emblem_bg_stalking_prey", category = "general" },
	{ id = 150, material = "emblem_bg_streak_vsat", category = "general" },
	{ id = 151, material = "emblem_bg_streak_emp_kill", category = "general" },
	{ id = 152, material = "emblem_bg_streak_uav", category = "general" },
	{ id = 153, material = "emblem_bg_streak_emp", category = "general" },
	{ id = 154, material = "emblem_bg_OVSAT_Support", category = "general" },
	{ id = 155, material = "emblem_bg_streak_hk", category = "general" },
	{ id = 156, material = "emblem_bg_streak_missle", category = "general" },
	{ id = 157, material = "emblem_bg_streak_light_strike", category = "general" },
	{ id = 158, material = "emblem_bg_streak_dragonfire", category = "general" },
	{ id = 159, material = "emblem_bg_streak_stealth_heli", category = "general" },
	{ id = 160, material = "emblem_bg_streak_escort", category = "general" },
	{ id = 161, material = "emblem_bg_streak_warthog", category = "general" },
	{ id = 162, material = "emblem_bg_streak_lodestar", category = "general" },
	{ id = 163, material = "emblem_bg_streak_vtol", category = "general" },
	{ id = 164, material = "emblem_bg_streak_swarm", category = "general" },
	{ id = 165, material = "emblem_bg_streak_rcxd", category = "general" },
	{ id = 166, material = "emblem_bg_streak_sentry", category = "general" },
	{ id = 167, material = "emblem_bg_streak_deathmachine", category = "general" },
	{ id = 168, material = "emblem_bg_streak_warmachine", category = "general" },
	{ id = 169, material = "emblem_bg_streak_agr", category = "general" },
	{ id = 170, material = "emblem_bg_streak_dogs", category = "general" },
	{ id = 171, material = "emblem_bg_career_mastery_primary", category = "general" },
	{ id = 172, material = "emblem_bg_career_mastery_secondary", category = "general" },
	{ id = 173, material = "emblem_bg_weapons_master", category = "general" },
	{ id = 174, material = "emblem_bg_kills_ar", category = "general" },
	{ id = 175, material = "emblem_bg_kills_smg", category = "general" },
	{ id = 176, material = "emblem_bg_kills_lmg", category = "general" },
	{ id = 177, material = "emblem_bg_kills_shotgun", category = "general" },
	{ id = 178, material = "emblem_bg_kills_sniper", category = "general" },
	{ id = 179, material = "emblem_bg_kills_pistol", category = "general" },
	{ id = 180, material = "emblem_bg_kills_score_streaks", category = "general" },
	{ id = 181, material = "emblem_bg_kills_assists", category = "general" },
	{ id = 182, material = "emblem_bg_streak_uav_kill", category = "general" },
	{ id = 183, material = "emblem_bg_streak_hpm_kill", category = "general" },
	{ id = 184, material = "emblem_bg_streak_cuav_kill", category = "general" },
	{ id = 185, material = "emblem_bg_streak_hpm", category = "general" },
	{ id = 186, material = "emblem_bg_streak_cuav", category = "general" },
	{ id = 187, material = "em_bg_wpn_complete_reflex", category = "general" },
	{ id = 188, material = "em_bg_wpn_complete_acog", category = "general" },
	{ id = 189, material = "em_bg_wpn_complete_holo", category = "general" },
	{ id = 190, material = "em_bg_wpn_complete_hybrid", category = "general" },
	{ id = 191, material = "emblem_bg_prestige_reflex", category = "prestige" },
	{ id = 192, material = "emblem_bg_prestige_mms", category = "prestige" },
	{ id = 193, material = "emblem_bg_prestige_ironsites", category = "prestige" },
	{ id = 194, material = "emblem_bg_prestige_sniper", category = "prestige" },
	{ id = 195, material = "emblem_bg_att_ext_clip", category = "prestige" },
	{ id = 196, material = "emblem_bg_att_rapid_fire", category = "prestige" },
	{ id = 197, material = "emblem_bg_att_silencer", category = "prestige" },
	{ id = 198, material = "emblem_bg_att_long_barrel", category = "prestige" },
	{ id = 199, material = "emblem_bg_att_las_sight", category = "prestige" },
	{ id = 200, material = "emblem_bg_att_dual_wield", category = "prestige" },
	{ id = 201, material = "emblem_bg_att_v_zoom", category = "prestige" },
	{ id = 202, material = "emblem_bg_att_fore_grip", category = "prestige" },
	{ id = 203, material = "emblem_bg_att_quick_draw", category = "prestige" },
	{ id = 204, material = "emblem_bg_att_adj_stock", category = "prestige" },
	{ id = 205, material = "emblem_bg_att_bal_cpu", category = "prestige" },
	{ id = 206, material = "emblem_bg_att_grenade_launcher", category = "prestige" },
	{ id = 207, material = "emblem_bg_prestige_frag", category = "prestige" },
	{ id = 208, material = "emblem_bg_equip_ax", category = "prestige" },
	{ id = 209, material = "emblem_bg_equip_stuck", category = "prestige" },
	{ id = 210, material = "emblem_bg_prestige_c4", category = "prestige" },
	{ id = 211, material = "emblem_bg_bouncing_betty", category = "prestige" },
	{ id = 212, material = "emblem_bg_prestige_claymore", category = "prestige" },
	{ id = 213, material = "emblem_bg_att_select_fire", category = "prestige" },
	{ id = 214, material = "emblem_bg_att_fmj", category = "prestige" },
	{ id = 215, material = "emblem_bg_att_fast_mag", category = "prestige" },
	{ id = 216, material = "emblem_bg_att_tac_knife", category = "prestige" },
	{ id = 217, material = "emblem_bg_prestige_tazer", category = "prestige" },
	{ id = 218, material = "emblem_bg_EMP_V", category = "prestige" },
	{ id = 219, material = "emblem_bg_prestige_concussion", category = "prestige" },
	{ id = 220, material = "emblem_bg_prestige_flash", category = "prestige" },
	{ id = 221, material = "emblem_bg_equip_smoke", category = "prestige" },
	{ id = 222, material = "emblem_bg_tacinsert_V", category = "prestige" },
	{ id = 223, material = "emblem_bg_sensor_V", category = "prestige" },
	{ id = 224, material = "emblem_bg_trophy_V", category = "prestige" },
	{ id = 225, material = "emblem_bg_PDA_V", category = "prestige" },
	{ id = 226, material = "emblem_bg_prestige_perk1_flak", category = "prestige" },
	{ id = 227, material = "emblem_bg_prestige_perk1_ghost", category = "prestige" },
	{ id = 228, material = "emblem_bg_prestige_perk1_blindeye", category = "prestige" },
	{ id = 229, material = "emblem_bg_prestige_perk1_hline", category = "prestige" },
	{ id = 230, material = "emblem_bg_prestige_perk1_lweight", category = "prestige" },
	{ id = 231, material = "emblem_bg_prestige_perk2_coldblooded", category = "prestige" },
	{ id = 232, material = "emblem_bg_prestige_perk1_hline2", category = "prestige" },
	{ id = 233, material = "emblem_bg_prestige_perk2_scavenger", category = "prestige" },
	{ id = 234, material = "emblem_bg_prestige_perk2_fasthands", category = "prestige" },
	{ id = 235, material = "emblem_bg_prestige_perk2_toughness", category = "prestige" },
	{ id = 236, material = "emblem_bg_prestige_perk3_engineer", category = "prestige" },
	{ id = 237, material = "emblem_bg_tdm_vanquisher", category = "prestige" },
	{ id = 238, material = "emblem_bg_prestige_perk3_extreme", category = "prestige" },
	{ id = 239, material = "emblem_bg_prestige_perk3_tacmask", category = "prestige" },
	{ id = 240, material = "emblem_bg_prestige_perk3_dexterity", category = "prestige" },
	{ id = 241, material = "emblem_bg_prestige_perk3_awareness", category = "prestige" },
	{ id = 242, material = "emblem_bg_prestige_pfighter", category = "prestige" },
	{ id = 243, material = "emblem_bg_prestige_sfighter", category = "prestige" },
	{ id = 244, material = "emblem_bg_prestige_overkill", category = "prestige" },
	{ id = 245, material = "emblem_bg_prestige_dclose", category = "prestige" },
	{ id = 246, material = "emblem_bg_prestige_tactician", category = "prestige" },
	{ id = 247, material = "emblem_bg_prestige_p1", category = "prestige" },
	{ id = 248, material = "emblem_bg_prestige_p2", category = "prestige" },
	{ id = 249, material = "emblem_bg_prestige_p3", category = "prestige" },
	{ id = 250, material = "emblem_bg_tdm_veteran", category = "gamemodes" },
	{ id = 251, material = "emblem_bg_tdm_superior", category = "gamemodes" },
	{ id = 252, material = "emblem_bg_snd_veteran", category = "gamemodes" },
	{ id = 253, material = "emblem_bg_dom_vet", category = "gamemodes" },
	{ id = 254, material = "emblem_bg_hq_veteran3", category = "gamemodes" },
	{ id = 255, material = "emblem_bg_ctf_veteran", category = "gamemodes" },
	{ id = 256, material = "emblem_bg_dem_veteran3", category = "gamemodes" },
	{ id = 257, material = "emblem_bg_kcon_vet", category = "gamemodes" },
	{ id = 258, material = "emblem_bg_bo2_pl_sup_ffa", category = "gamemodes" },
	{ id = 259, material = "emblem_bg_bo2_pl_sup_tdm", category = "gamemodes" },
	{ id = 260, material = "emblem_bg_bo2_pl_sup_sd", category = "gamemodes" },
	{ id = 261, material = "emblem_bg_bo2_pl_sup_dom_tu", category = "gamemodes" },
	{ id = 262, material = "emblem_bg_bo2_pl_sup_hq", category = "gamemodes" },
	{ id = 263, material = "emblem_bg_bo2_pl_sup_ctf", category = "gamemodes" },
	{ id = 264, material = "emblem_bg_bo2_pl_sup_dem", category = "gamemodes" },
	{ id = 265, material = "emblem_bg_bo2_pl_sup_hardpoint", category = "gamemodes" },
	{ id = 266, material = "emblem_bg_bo2_pl_sup_kc", category = "gamemodes" },
	{ id = 267, material = "emblem_bg_bo2_pl_sup_sharpshooter", category = "gamemodes" },
	{ id = 268, material = "emblem_bg_bo2_pl_sup_oic", category = "gamemodes" },
	{ id = 269, material = "emblem_bg_bo2_pl_sup_gungame", category = "gamemodes" },
	{ id = 270, material = "emblem_bg_bo2_pl_sup_stick_stone", category = "gamemodes" },
	{ id = 271, material = "emblem_bg_ffa_vanquisher", category = "gamemodes" },
	{ id = 272, material = "emblem_bg_bo2_pl_ffa", category = "gamemodes" },
	{ id = 273, material = "emblem_bg_bo2_pl_tdm", category = "gamemodes" },
	{ id = 274, material = "emblem_bg_bo2_pl_s_and_d", category = "gamemodes" },
	{ id = 275, material = "emblem_bg_bo2_pl_dom", category = "gamemodes" },
	{ id = 276, material = "emblem_bg_bo2_pl_hq", category = "gamemodes" },
	{ id = 277, material = "emblem_bg_bo2_pl_ctf", category = "gamemodes" },
	{ id = 278, material = "emblem_bg_bo2_pl_demo", category = "gamemodes" },
	{ id = 279, material = "emblem_bg_bo2_pl_hardpoint", category = "gamemodes" },
	{ id = 280, material = "emblem_bg_bo2_pl_kc", category = "gamemodes" },
	{ id = 281, material = "emblem_bg_bo2_pl_sharpshooter", category = "gamemodes" },
	{ id = 282, material = "emblem_bg_bo2_pl_sticks_stones", category = "gamemodes" },
	{ id = 283, material = "emblem_bg_bo2_pl_gungame", category = "gamemodes" },
	{ id = 284, material = "emblem_bg_bo2_pl_oic", category = "gamemodes" },
	{ id = 285, material = "emblem_bg_dem_destroyer3", category = "gamemodes" },
	{ id = 286, material = "emblem_bg_snd_destroyer", category = "gamemodes" },
	{ id = 287, material = "emblem_bg_ctf_aggression", category = "gamemodes" },
	{ id = 288, material = "emblem_bg_dom_aggression", category = "gamemodes" },
	{ id = 289, material = "emblem_bg_hq_vanquisher", category = "gamemodes" },
	{ id = 290, material = "emblem_bg_ctf_flag_warden", category = "gamemodes" },
	{ id = 291, material = "emblem_bg_dom_vanquisher", category = "gamemodes" },
	{ id = 292, material = "emblem_bg_dom_assault", category = "gamemodes" },
	{ id = 293, material = "emblem_bg_hq_assault", category = "gamemodes" },
	{ id = 294, material = "emblem_bg_bo2_bandolier", category = "gamemodes" },
	{ id = 295, material = "emblem_bg_snd_superior", category = "gamemodes" },
	{ id = 296, material = "emblem_bg_dom_defender", category = "gamemodes" },
	{ id = 297, material = "emblem_bg_hq_superior", category = "gamemodes" },
	{ id = 298, material = "emblem_bg_ctf_defender", category = "gamemodes" },
	{ id = 299, material = "emblem_bg_dem_bomb_defuser3", category = "gamemodes" },
	{ id = 300, material = "emblem_bg_snd_bomb_defuser", category = "gamemodes" },
	{ id = 301, material = "emblem_bg_anti_air_IV", category = "general" },
	{ id = 302, material = "emblem_bg_junkyard", category = "general" },
	{ id = 303, material = "emblem_bg_bo2_nuked_out", category = "gamemodes" },
	{ id = 304, material = "emblem_bg_ctf_assassination3", category = "gamemodes" },
	{ id = 305, material = "emblem_bg_ctf_escort3", category = "gamemodes" },
	{ id = 306, material = "emblem_bg_dom_superior", category = "gamemodes" },
	{ id = 307, material = "emblem_bg_tdm_master", category = "gamemodes" },
	{ id = 308, material = "emblem_bg_ffa_master", category = "gamemodes" },
	{ id = 309, material = "emblem_bg_dom_master", category = "gamemodes" },
	{ id = 310, material = "emblem_bg_snd_master", category = "gamemodes" },
	{ id = 311, material = "emblem_bg_dem_master3", category = "gamemodes" },
	{ id = 312, material = "emblem_bg_ctf_master", category = "gamemodes" },
	{ id = 313, material = "emblem_bg_hq_master", category = "gamemodes" },
	{ id = 314, material = "emblem_bg_kingofhill", category = "gamemodes" },
	{ id = 315, material = "emblem_bg_kcon_masterl", category = "gamemodes" },
	{ id = 316, material = "emblem_bg_pg_game_master", category = "gamemodes" },
	{ id = 317, material = "emblem_bg_pg_sticks_stones", category = "gamemodes" },
	{ id = 318, material = "emblem_bg_pg_oic", category = "gamemodes" },
	{ id = 319, material = "emblem_bg_pg_gun_game", category = "gamemodes" },
	{ id = 320, material = "emblem_bg_att_tritip", category = "prestige" },
	{ id = 321, material = "emblem_bg_elite1", category = "dlc" },
	{ id = 322, material = "emblem_bg_elite2", category = "dlc" },
	{ id = 323, material = "emblem_bg_prestige_reset", category = "general" },
	{ id = 324, material = "emblem_bg_dragonfire", category = "dlc" },
	{ id = 325, material = "emblem_bg_nuketown_2025", category = "dlc" },
	{ id = 326, material = "emblem_bg_nuketown_z", category = "dlc" },
	{ id = 327, material = "emblem_bg_seasonpass", category = "dlc" },
	{ id = 107, material = "em_bg_wpn_camo_crossbow", category = "weapons" },
	{ id = 329, material = "emblem_bg_weapon_bootcamp", category = "general" },
	{ id = 330, material = "emblem_bg_master_humiliation", category = "general" },
	{ id = 108, material = "em_bg_wpn_complete_crossbow", category = "weapons" },
	{ id = 575, material = "emblem_bg_roxann_soldier", category = "dlc" },
	{ id = 109, material = "em_bg_wpn_camo_ballistic", category = "weapons" },
	{ id = 110, material = "em_bg_wpn_complete_ballistic", category = "weapons" },
	{ id = 335, material = "em_bg_wpn_attach_pk", category = "weapons" },
	{ id = 336, material = "em_bg_wpn_camo_pk", category = "weapons" },
	{ id = 337, material = "em_bg_wpn_complete_pk", category = "weapons" },
	{ id = 569, material = "emblem_bg_ghost", category = "dlc" },
	{ id = 563, material = "emblem_bg_aqua", category = "dlc" },
	{ id = 564, material = "emblem_bg_breach", category = "dlc" },
	{ id = 565, material = "emblem_bg_dcoyote", category = "dlc" },
	{ id = 566, material = "emblem_bg_zulu", category = "dlc" },
	{ id = 567, material = "emblem_bg_massacre", category = "dlc" },
	{ id = 568, material = "emblem_bg_pap", category = "dlc" },
	{ id = 338, material = "emblem_bg_mil", category = "dlc" },
	{ id = 340, material = "emblem_bg_ben", category = "dlc" },
	{ id = 341, material = "emblem_bg_dayofdead", category = "dlc" },
	{ id = 342, material = "emblem_bg_graf", category = "dlc" },
	{ id = 343, material = "emblem_bg_kawaii", category = "dlc" },
	{ id = 344, material = "emblem_bg_partyrock", category = "dlc" },
	{ id = 345, material = "emblem_bg_zombies", category = "dlc" },
	{ id = 346, material = "emblem_bg_snake", category = "dlc" },
	{ id = 347, material = "emblem_bg_bacon", category = "dlc" },
	{ id = 348, material = "em_bg_flag_antigua", category = "dlc" },
	{ id = 349, material = "em_bg_flag_bahamas", category = "dlc" },
	{ id = 350, material = "em_bg_flag_barbados", category = "dlc" },
	{ id = 351, material = "em_bg_flag_belize", category = "dlc" },
	{ id = 352, material = "em_bg_flag_canada", category = "dlc" },
	{ id = 353, material = "em_bg_flag_costa_rica", category = "dlc" },
	{ id = 354, material = "em_bg_flag_cuba", category = "dlc" },
	{ id = 355, material = "em_bg_flag_dominica", category = "dlc" },
	{ id = 356, material = "em_bg_flag_dominican_republic", category = "dlc" },
	{ id = 357, material = "em_bg_flag_el_salvador", category = "dlc" },
	{ id = 358, material = "em_bg_flag_grenada", category = "dlc" },
	{ id = 359, material = "em_bg_flag_guatemala", category = "dlc" },
	{ id = 360, material = "em_bg_flag_haiti", category = "dlc" },
	{ id = 361, material = "em_bg_flag_honduras", category = "dlc" },
	{ id = 362, material = "em_bg_flag_jamaica", category = "dlc" },
	{ id = 363, material = "em_bg_flag_mexico", category = "dlc" },
	{ id = 364, material = "em_bg_flag_nicaragua", category = "dlc" },
	{ id = 365, material = "em_bg_flag_panama", category = "dlc" },
	{ id = 366, material = "em_bg_flag_saint_kitts_nevis", category = "dlc" },
	{ id = 367, material = "em_bg_flag_saint_lucia", category = "dlc" },
	{ id = 368, material = "em_bg_flag_st_vincent_grenadines", category = "dlc" },
	{ id = 369, material = "em_bg_flag_trinidad_tobago", category = "dlc" },
	{ id = 370, material = "em_bg_flag_united_states", category = "dlc" },
	{ id = 371, material = "em_bg_flag_argentina", category = "dlc" },
	{ id = 372, material = "em_bg_flag_bolivia", category = "dlc" },
	{ id = 373, material = "em_bg_flag_brazil", category = "dlc" },
	{ id = 374, material = "em_bg_flag_chile", category = "dlc" },
	{ id = 375, material = "em_bg_flag_colombia", category = "dlc" },
	{ id = 376, material = "em_bg_flag_ecuador", category = "dlc" },
	{ id = 377, material = "em_bg_flag_falkland_islands", category = "dlc" },
	{ id = 378, material = "em_bg_flag_guyana", category = "dlc" },
	{ id = 379, material = "em_bg_flag_paraguay", category = "dlc" },
	{ id = 380, material = "em_bg_flag_peru", category = "dlc" },
	{ id = 381, material = "em_bg_flag_suriname", category = "dlc" },
	{ id = 382, material = "em_bg_flag_uruguay", category = "dlc" },
	{ id = 383, material = "em_bg_flag_venezuela", category = "dlc" },
	{ id = 384, material = "em_bg_flag_algeria", category = "dlc" },
	{ id = 385, material = "em_bg_flag_angola", category = "dlc" },
	{ id = 386, material = "em_bg_flag_benin", category = "dlc" },
	{ id = 387, material = "em_bg_flag_botswana", category = "dlc" },
	{ id = 388, material = "em_bg_flag_burundi", category = "dlc" },
	{ id = 389, material = "em_bg_flag_cameroon", category = "dlc" },
	{ id = 390, material = "em_bg_flag_cape_verde", category = "dlc" },
	{ id = 391, material = "em_bg_flag_central_african_rep", category = "dlc" },
	{ id = 392, material = "em_bg_flag_chad", category = "dlc" },
	{ id = 393, material = "em_bg_flag_comoros", category = "dlc" },
	{ id = 394, material = "em_bg_flag_congo", category = "dlc" },
	{ id = 395, material = "em_bg_flag_congo_pr", category = "dlc" },
	{ id = 396, material = "em_bg_flag_cote_divoire", category = "dlc" },
	{ id = 397, material = "em_bg_flag_djibouti", category = "dlc" },
	{ id = 398, material = "em_bg_flag_eqypt", category = "dlc" },
	{ id = 399, material = "em_bg_flag_equitorial_guinea", category = "dlc" },
	{ id = 400, material = "em_bg_flag_eritrea", category = "dlc" },
	{ id = 401, material = "em_bg_flag_ethiopia", category = "dlc" },
	{ id = 402, material = "em_bg_flag_gabon", category = "dlc" },
	{ id = 403, material = "em_bg_flag_gambia", category = "dlc" },
	{ id = 404, material = "em_bg_flag_ghana", category = "dlc" },
	{ id = 405, material = "em_bg_flag_guinea", category = "dlc" },
	{ id = 406, material = "em_bg_flag_guinea_bissau", category = "dlc" },
	{ id = 407, material = "em_bg_flag_kenya", category = "dlc" },
	{ id = 408, material = "em_bg_flag_lesotho", category = "dlc" },
	{ id = 409, material = "em_bg_flag_liberia", category = "dlc" },
	{ id = 410, material = "em_bg_flag_libya", category = "dlc" },
	{ id = 411, material = "em_bg_flag_madagascar", category = "dlc" },
	{ id = 412, material = "em_bg_flag_malawi", category = "dlc" },
	{ id = 413, material = "em_bg_flag_mali", category = "dlc" },
	{ id = 414, material = "em_bg_flag_mauritania", category = "dlc" },
	{ id = 415, material = "em_bg_flag_mauritius", category = "dlc" },
	{ id = 416, material = "em_bg_flag_morocco", category = "dlc" },
	{ id = 417, material = "em_bg_flag_mozambique", category = "dlc" },
	{ id = 418, material = "em_bg_flag_namibia", category = "dlc" },
	{ id = 419, material = "em_bg_flag_niger", category = "dlc" },
	{ id = 420, material = "em_bg_flag_nigeria", category = "dlc" },
	{ id = 421, material = "em_bg_flag_rwanda", category = "dlc" },
	{ id = 422, material = "em_bg_flag_sao_tome_principe", category = "dlc" },
	{ id = 423, material = "em_bg_flag_senegal", category = "dlc" },
	{ id = 424, material = "em_bg_flag_seychelles", category = "dlc" },
	{ id = 425, material = "em_bg_flag_sierra_leone", category = "dlc" },
	{ id = 426, material = "em_bg_flag_somalia", category = "dlc" },
	{ id = 427, material = "em_bg_flag_south_africa", category = "dlc" },
	{ id = 428, material = "em_bg_flag_south_sudan", category = "dlc" },
	{ id = 429, material = "em_bg_flag_sudan", category = "dlc" },
	{ id = 430, material = "em_bg_flag_swaziland", category = "dlc" },
	{ id = 431, material = "em_bg_flag_tanzania", category = "dlc" },
	{ id = 432, material = "em_bg_flag_togo", category = "dlc" },
	{ id = 433, material = "em_bg_flag_tunisia", category = "dlc" },
	{ id = 434, material = "em_bg_flag_uganda", category = "dlc" },
	{ id = 435, material = "em_bg_flag_zambia", category = "dlc" },
	{ id = 436, material = "em_bg_flag_zimbabwe", category = "dlc" },
	{ id = 437, material = "em_bg_flag_albania", category = "dlc" },
	{ id = 438, material = "em_bg_flag_andorra", category = "dlc" },
	{ id = 439, material = "em_bg_flag_austria", category = "dlc" },
	{ id = 440, material = "em_bg_flag_belarus", category = "dlc" },
	{ id = 441, material = "em_bg_flag_belgium", category = "dlc" },
	{ id = 442, material = "em_bg_flag_bosnia_herzegovina", category = "dlc" },
	{ id = 443, material = "em_bg_flag_bulgaria", category = "dlc" },
	{ id = 444, material = "em_bg_flag_croatia", category = "dlc" },
	{ id = 445, material = "em_bg_flag_cyprus", category = "dlc" },
	{ id = 446, material = "em_bg_flag_czech_republic", category = "dlc" },
	{ id = 447, material = "em_bg_flag_denmark", category = "dlc" },
	{ id = 448, material = "em_bg_flag_england", category = "dlc" },
	{ id = 449, material = "em_bg_flag_estonia", category = "dlc" },
	{ id = 450, material = "em_bg_flag_faroe_islands", category = "dlc" },
	{ id = 451, material = "em_bg_flag_finland", category = "dlc" },
	{ id = 452, material = "em_bg_flag_france", category = "dlc" },
	{ id = 453, material = "em_bg_flag_germany", category = "dlc" },
	{ id = 454, material = "em_bg_flag_gibraltar", category = "dlc" },
	{ id = 455, material = "em_bg_flag_greece", category = "dlc" },
	{ id = 456, material = "em_bg_flag_hungary", category = "dlc" },
	{ id = 457, material = "em_bg_flag_iceland", category = "dlc" },
	{ id = 458, material = "em_bg_flag_ireland", category = "dlc" },
	{ id = 459, material = "em_bg_flag_isle_of_man", category = "dlc" },
	{ id = 460, material = "em_bg_flag_italy", category = "dlc" },
	{ id = 461, material = "em_bg_flag_latvia", category = "dlc" },
	{ id = 462, material = "em_bg_flag_liechtenstein", category = "dlc" },
	{ id = 463, material = "em_bg_flag_lithuania", category = "dlc" },
	{ id = 464, material = "em_bg_flag_luxembourg", category = "dlc" },
	{ id = 465, material = "em_bg_flag_macedonia", category = "dlc" },
	{ id = 466, material = "em_bg_flag_malta", category = "dlc" },
	{ id = 467, material = "em_bg_flag_moldova", category = "dlc" },
	{ id = 468, material = "em_bg_flag_monaco", category = "dlc" },
	{ id = 469, material = "em_bg_flag_montenegro", category = "dlc" },
	{ id = 470, material = "em_bg_flag_n_ireland", category = "dlc" },
	{ id = 471, material = "em_bg_flag_netherlands", category = "dlc" },
	{ id = 472, material = "em_bg_flag_norway", category = "dlc" },
	{ id = 473, material = "em_bg_flag_poland", category = "dlc" },
	{ id = 474, material = "em_bg_flag_portugal", category = "dlc" },
	{ id = 475, material = "em_bg_flag_romania", category = "dlc" },
	{ id = 476, material = "em_bg_flag_russia", category = "dlc" },
	{ id = 477, material = "em_bg_flag_san_marino", category = "dlc" },
	{ id = 478, material = "em_bg_flag_scotland", category = "dlc" },
	{ id = 479, material = "em_bg_flag_serbia", category = "dlc" },
	{ id = 480, material = "em_bg_flag_slovakia", category = "dlc" },
	{ id = 481, material = "em_bg_flag_slovenia", category = "dlc" },
	{ id = 482, material = "em_bg_flag_spain", category = "dlc" },
	{ id = 483, material = "em_bg_flag_sweden", category = "dlc" },
	{ id = 484, material = "em_bg_flag_switzerland", category = "dlc" },
	{ id = 485, material = "em_bg_flag_ukraine", category = "dlc" },
	{ id = 486, material = "em_bg_flag_united_kingdom", category = "dlc" },
	{ id = 487, material = "em_bg_flag_wales", category = "dlc" },
	{ id = 488, material = "em_bg_flag_afghanistan", category = "dlc" },
	{ id = 489, material = "em_bg_flag_armenia", category = "dlc" },
	{ id = 490, material = "em_bg_flag_australia", category = "dlc" },
	{ id = 491, material = "em_bg_flag_azerbaijan", category = "dlc" },
	{ id = 492, material = "em_bg_flag_bahrain", category = "dlc" },
	{ id = 493, material = "em_bg_flag_bangladesh", category = "dlc" },
	{ id = 494, material = "em_bg_flag_bhutan", category = "dlc" },
	{ id = 495, material = "em_bg_flag_brunei", category = "dlc" },
	{ id = 496, material = "em_bg_flag_cambodia", category = "dlc" },
	{ id = 497, material = "em_bg_flag_china", category = "dlc" },
	{ id = 498, material = "em_bg_flag_fiji", category = "dlc" },
	{ id = 499, material = "em_bg_flag_georgia", category = "dlc" },
	{ id = 500, material = "em_bg_flag_india", category = "dlc" },
	{ id = 501, material = "em_bg_flag_indonesia", category = "dlc" },
	{ id = 502, material = "em_bg_flag_iran", category = "dlc" },
	{ id = 503, material = "em_bg_flag_iraq", category = "dlc" },
	{ id = 504, material = "em_bg_flag_israel", category = "dlc" },
	{ id = 505, material = "em_bg_flag_japan", category = "dlc" },
	{ id = 506, material = "em_bg_flag_jordan", category = "dlc" },
	{ id = 507, material = "em_bg_flag_kazakhstan", category = "dlc" },
	{ id = 508, material = "em_bg_flag_kiribati", category = "dlc" },
	{ id = 509, material = "em_bg_flag_kuwait", category = "dlc" },
	{ id = 510, material = "em_bg_flag_kyrgyzstan", category = "dlc" },
	{ id = 511, material = "em_bg_flag_laos", category = "dlc" },
	{ id = 512, material = "em_bg_flag_lebanon", category = "dlc" },
	{ id = 513, material = "em_bg_flag_malaysia", category = "dlc" },
	{ id = 514, material = "em_bg_flag_maldives", category = "dlc" },
	{ id = 515, material = "em_bg_flag_marshall_islands", category = "dlc" },
	{ id = 516, material = "em_bg_flag_micronesia", category = "dlc" },
	{ id = 517, material = "em_bg_flag_mongolia", category = "dlc" },
	{ id = 518, material = "em_bg_flag_myanmar", category = "dlc" },
	{ id = 519, material = "em_bg_flag_nauru", category = "dlc" },
	{ id = 520, material = "em_bg_flag_nepal", category = "dlc" },
	{ id = 521, material = "em_bg_flag_new_zealand", category = "dlc" },
	{ id = 522, material = "em_bg_flag_north_korea", category = "dlc" },
	{ id = 523, material = "em_bg_flag_oman", category = "dlc" },
	{ id = 524, material = "em_bg_flag_pakistan", category = "dlc" },
	{ id = 525, material = "em_bg_flag_palau", category = "dlc" },
	{ id = 526, material = "em_bg_flag_papua_new_guinea", category = "dlc" },
	{ id = 527, material = "em_bg_flag_philippines", category = "dlc" },
	{ id = 528, material = "em_bg_flag_qatar", category = "dlc" },
	{ id = 529, material = "em_bg_flag_samoa", category = "dlc" },
	{ id = 530, material = "em_bg_flag_saudi_arabia", category = "dlc" },
	{ id = 531, material = "em_bg_flag_singapore", category = "dlc" },
	{ id = 532, material = "em_bg_flag_solomon_islands", category = "dlc" },
	{ id = 533, material = "em_bg_flag_south_korea", category = "dlc" },
	{ id = 534, material = "em_bg_flag_sri_lanka", category = "dlc" },
	{ id = 535, material = "em_bg_flag_syria", category = "dlc" },
	{ id = 536, material = "em_bg_flag_tajikistan", category = "dlc" },
	{ id = 537, material = "em_bg_flag_thailand", category = "dlc" },
	{ id = 538, material = "em_bg_flag_timor_leste", category = "dlc" },
	{ id = 539, material = "em_bg_flag_tonga", category = "dlc" },
	{ id = 540, material = "em_bg_flag_turkey", category = "dlc" },
	{ id = 541, material = "em_bg_flag_turkmenistan", category = "dlc" },
	{ id = 542, material = "em_bg_flag_tuvalu", category = "dlc" },
	{ id = 543, material = "em_bg_flag_uae", category = "dlc" },
	{ id = 544, material = "em_bg_flag_uzbekistan", category = "dlc" },
	{ id = 545, material = "em_bg_flag_vanuatu", category = "dlc" },
	{ id = 546, material = "em_bg_flag_vietnam", category = "dlc" },
	{ id = 547, material = "em_bg_flag_yemen", category = "dlc" },
	{ id = 548, material = "em_bg_prestige_1", category = "prestige" },
	{ id = 549, material = "em_bg_prestige_2", category = "prestige" },
	{ id = 550, material = "em_bg_prestige_3", category = "prestige" },
	{ id = 551, material = "em_bg_prestige_4", category = "prestige" },
	{ id = 552, material = "em_bg_prestige_5", category = "prestige" },
	{ id = 553, material = "em_bg_prestige_6", category = "prestige" },
	{ id = 554, material = "em_bg_prestige_7", category = "prestige" },
	{ id = 555, material = "em_bg_prestige_8", category = "prestige" },
	{ id = 556, material = "em_bg_prestige_9", category = "prestige" },
	{ id = 557, material = "em_bg_prestige_10", category = "prestige" },
	{ id = 558, material = "em_bg_prestige_11", category = "prestige" },
	{ id = 328, material = "em_bg_wpn_attach_ballistic_tu", category = "weapons" },
}
CoD.ReduxEmblemData.BackgroundCategories = {
	"none",
	"general",
	"weapons",
	"prestige",
	"gamemodes",
	"dlc",
}

CoD.ReduxEmblem = {}
CoD.ReduxEmblem.LayerCount = 32
CoD.ReduxEmblem.LayerDvarPrefix = "redux_emblem_layer_"
CoD.ReduxEmblem.RotationSign = -1
CoD.ReduxEmblem.IconsById = {}
CoD.ReduxEmblem.IconsByCategory = {}
for index, icon in ipairs( CoD.ReduxEmblemData.Icons ) do
	CoD.ReduxEmblem.IconsById[icon.id] = icon
	if CoD.ReduxEmblem.IconsByCategory[icon.category] == nil then
		CoD.ReduxEmblem.IconsByCategory[icon.category] = {}
	end
	table.insert( CoD.ReduxEmblem.IconsByCategory[icon.category], icon )
end

CoD.ReduxEmblem.GetDisplayName = function ( materialName )
	local displayName = materialName
	for index, prefix in ipairs( {
		"emblem_bg_",
		"em_bg_",
		"em_"
	} ) do
		if string.sub( materialName, 1, string.len( prefix ) ) == prefix then
			displayName = string.sub( materialName, string.len( prefix ) + 1 )
			break
		end
	end
	return string.upper( string.gsub( displayName, "_", " " ) )
end

CoD.ReduxEmblem.ParseLayer = function ( index )
	local text = UIExpression.DvarString( nil, CoD.ReduxEmblem.LayerDvarPrefix .. index )
	if text == nil or text == "" then
		return nil
	end
	local values = {}
	for value in string.gmatch( text, "%S+" ) do
		table.insert( values, tonumber( value ) )
	end
	if #values < 12 or values[1] == nil or values[1] < 0 then
		return nil
	end
	return {
		icon = values[1],
		red = values[2],
		green = values[3],
		blue = values[4],
		alpha = values[5],
		moveX = values[6],
		moveY = values[7],
		scaleX = values[8],
		scaleY = values[9],
		rotate = values[10],
		flip = values[11] ~= 0,
		outline = values[12] ~= 0,
		outlineRed = values[13] or 0,
		outlineGreen = values[14] or 0,
		outlineBlue = values[15] or 0
	}
end

CoD.ReduxEmblem.CreateView = function ( size )
	local view = LUI.UIElement.new()
	view:setUseStencil( true )
	view.size = size
	view.layers = {}
	view.outlines = {}
	for index = 0, CoD.ReduxEmblem.LayerCount - 1 do
		local image = LUI.UIImage.new()
		image:setAlpha( 0 )
		view:addElement( image )
		view.layers[index] = image
	end
	CoD.ReduxEmblem.RefreshView( view )
	return view
end

CoD.ReduxEmblem.OutlineOffsetFraction = 0.012
CoD.ReduxEmblem.OutlineDirections = {
	{ -1, -1 },
	{ 0, -1 },
	{ 1, -1 },
	{ -1, 0 },
	{ 1, 0 },
	{ -1, 1 },
	{ 0, 1 },
	{ 1, 1 }
}

CoD.ReduxEmblem.PlaceImage = function ( image, material, layer, offsetX, offsetY, size )
	local width = size * 2 ^ layer.scaleX
	local height = size * 2 ^ layer.scaleY
	local centerX = size * (0.5 + layer.moveX) + offsetX
	local centerY = size * (0.5 + layer.moveY) + offsetY
	image:setLeftRight( true, false, centerX - width / 2, centerX + width / 2 )
	image:setTopBottom( true, false, centerY - height / 2, centerY + height / 2 )
	image:setImage( material )
	image:setZRot( CoD.ReduxEmblem.RotationSign * layer.rotate )
	if layer.flip then
		image:setYRot( 180 )
	else
		image:setYRot( 0 )
	end
end

CoD.ReduxEmblem.GetOutlineImages = function ( view, index )
	if view.outlines[index] == nil then
		local images = {}
		for direction = 1, #CoD.ReduxEmblem.OutlineDirections do
			local outlineImage = LUI.UIImage.new()
			outlineImage:setRGB( 0, 0, 0 )
			outlineImage:setAlpha( 0 )
			outlineImage:addElementBefore( view.layers[index] )
			images[direction] = outlineImage
		end
		view.outlines[index] = images
	end
	return view.outlines[index]
end

CoD.ReduxEmblem.HideOutline = function ( view, index )
	if view.outlines[index] ~= nil then
		for direction, outlineImage in ipairs( view.outlines[index] ) do
			outlineImage:setAlpha( 0 )
		end
	end
end

CoD.ReduxEmblem.RefreshView = function ( view )
	if view == nil then
		return
	end
	local size = view.size
	local outlineOffset = size * CoD.ReduxEmblem.OutlineOffsetFraction
	for index = 0, CoD.ReduxEmblem.LayerCount - 1 do
		local image = view.layers[index]
		local layer = CoD.ReduxEmblem.ParseLayer( index )
		local icon = nil
		if layer ~= nil then
			icon = CoD.ReduxEmblem.IconsById[layer.icon]
		end
		if icon == nil then
			image:setAlpha( 0 )
			CoD.ReduxEmblem.HideOutline( view, index )
		else
			local material = RegisterMaterial( icon.material )
			CoD.ReduxEmblem.PlaceImage( image, material, layer, 0, 0, size )
			image:setRGB( layer.red, layer.green, layer.blue )
			image:setAlpha( layer.alpha )
			if layer.outline then
				for direction, outlineImage in ipairs( CoD.ReduxEmblem.GetOutlineImages( view, index ) ) do
					local offset = CoD.ReduxEmblem.OutlineDirections[direction]
					CoD.ReduxEmblem.PlaceImage( outlineImage, material, layer, offset[1] * outlineOffset, offset[2] * outlineOffset, size )
					outlineImage:setRGB( layer.outlineRed, layer.outlineGreen, layer.outlineBlue )
					outlineImage:setAlpha( layer.alpha )
				end
			else
				CoD.ReduxEmblem.HideOutline( view, index )
			end
		end
	end
end

CoD.ReduxEmblem.Exec = function ( controller, layerIndex, command )
	Engine.Exec( controller, "emblemSelect " .. layerIndex .. "; " .. command )
end

CoD.PlayercardMenu = {}
CoD.PlayercardMenu.AspectRatio = 5.64
CoD.PlayercardMenu.CardWidth = 450
CoD.PlayercardMenu.CardTop = CoD.Menu.TitleHeight + 20

CoD.PlayercardMenu.ApplyMaterial = function ( image, materialName )
	if materialName == nil or materialName == "" then
		image:setAlpha( 0 )
	else
		image:setImage( RegisterMaterial( materialName ) )
		image:setAlpha( 1 )
	end
end

CoD.PlayercardMenu.RefreshCard = function ( card )
	if card == nil then
		return
	end
	CoD.PlayercardMenu.ApplyMaterial( card.callingCardImage, UIExpression.DvarString( nil, "redux_callingcard" ) )
	CoD.ReduxEmblem.RefreshView( card.emblemView )
	card.nameText:setText( UIExpression.DvarString( nil, "name" ) )
end

CoD.PlayercardMenu.CreateCard = function ( width )
	local height = width / CoD.PlayercardMenu.AspectRatio
	local card = LUI.UIElement.new()

	local backing = LUI.UIImage.new()
	backing:setLeftRight( true, true, 0, 0 )
	backing:setTopBottom( true, true, 0, 0 )
	backing:setRGB( 0.1, 0.1, 0.1 )
	backing:setAlpha( 0.8 )
	card:addElement( backing )

	card.callingCardImage = LUI.UIImage.new()
	card.callingCardImage:setLeftRight( true, true, 0, 0 )
	card.callingCardImage:setTopBottom( true, true, 0, 0 )
	card:addElement( card.callingCardImage )

	local emblemSize = height - 8
	card.emblemView = CoD.ReduxEmblem.CreateView( emblemSize )
	card.emblemView:setLeftRight( true, false, 4, 4 + emblemSize )
	card.emblemView:setTopBottom( true, false, 4, 4 + emblemSize )
	card:addElement( card.emblemView )

	card.nameText = LUI.UIText.new()
	card.nameText:setLeftRight( true, true, height + 6, -6 )
	card.nameText:setTopBottom( true, false, 6, 6 + CoD.textSize.Default )
	card.nameText:setFont( CoD.fonts.Default )
	card.nameText:setAlignment( LUI.Alignment.Left )
	card:addElement( card.nameText )

	CoD.PlayercardMenu.RefreshCard( card )
	return card, height
end

CoD.PlayercardMenu.AddPauseCard = function ( menu )
	if CoD.ObjectiveInfoMenu == nil then
		return
	end
	local width = CoD.ObjectiveInfoMenu.ElementWidth
	local top = CoD.ObjectiveInfoMenu.Pause_ButtonsTopAnchor + 8 * CoD.CoD9Button.Height + 20
	local card, height = CoD.PlayercardMenu.CreateCard( width )
	card:setLeftRight( false, false, -width - CoD.ObjectiveInfoMenu.ElementSpacing / 2, -CoD.ObjectiveInfoMenu.ElementSpacing / 2 )
	card:setTopBottom( true, false, top, top + height )
	menu:addElement( card )
	menu.card = card
end

CoD.PlayercardMenu.PauseMenuName = "ObjectiveInfoMenu"
CoD.PlayercardMenu.PauseHookKey = "ReduxPauseCardHook"

CoD.PlayercardMenu.InstallPauseCardHook = function ()
	if LUI.createMenu[CoD.PlayercardMenu.PauseHookKey] == true then
		return
	end
	local menus = LUI.createMenu
	local pauseMenuName = CoD.PlayercardMenu.PauseMenuName
	local hookKey = CoD.PlayercardMenu.PauseHookKey
	local createPauseMenuWithCard = function ( controller, extraArg )
		local menu = menus[pauseMenuName]( controller, extraArg )
		if menu ~= nil and CoD.PlayercardMenu ~= nil then
			CoD.PlayercardMenu.AddPauseCard( menu )
		end
		return menu
	end
	local proxy = {}
	setmetatable( proxy, {
		__index = function ( proxyTable, key )
			if key == hookKey then
				return true
			elseif key == pauseMenuName and menus[pauseMenuName] ~= nil then
				return createPauseMenuWithCard
			end
			return menus[key]
		end,
		__newindex = function ( proxyTable, key, value )
			menus[key] = value
		end
	} )
	LUI.createMenu = proxy
end

CoD.PlayercardMenu.InstallPauseCardHook()

CoD.ReduxGrid = {}
CoD.ReduxGrid.FrameThickness = 2

CoD.ReduxGrid.AddFrame = function ( parent, thickness, color )
	local frame = LUI.UIElement.new()
	frame:setLeftRight( true, true, 0, 0 )
	frame:setTopBottom( true, true, 0, 0 )
	for index, edge in ipairs( {
		{ true, true, 0, 0, true, false, 0, thickness },
		{ true, true, 0, 0, false, true, -thickness, 0 },
		{ true, false, 0, thickness, true, true, 0, 0 },
		{ false, true, -thickness, 0, true, true, 0, 0 }
	} ) do
		local line = LUI.UIImage.new()
		line:setLeftRight( edge[1], edge[2], edge[3], edge[4] )
		line:setTopBottom( edge[5], edge[6], edge[7], edge[8] )
		line:setRGB( color.r, color.g, color.b )
		frame:addElement( line )
	end
	parent:addElement( frame )
	return frame
end

CoD.ReduxGrid.new = function ( options )
	local grid = LUI.UIElement.new()
	grid.columns = options.columns
	grid.rows = options.rows
	grid.cellWidth = options.cellWidth
	grid.cellHeight = options.cellHeight
	grid.spacing = options.spacing or 6
	grid.fillCell = options.fillCell
	grid.onActivate = options.onActivate
	grid.onFocus = options.onFocus
	grid.items = {}
	grid.focusIndex = 1
	grid.firstRow = 0
	grid.cells = {}
	grid.width = grid.columns * (grid.cellWidth + grid.spacing) - grid.spacing
	grid.height = grid.rows * (grid.cellHeight + grid.spacing) - grid.spacing
	for slot = 1, grid.columns * grid.rows do
		local column = (slot - 1) % grid.columns
		local row = math.floor( (slot - 1) / grid.columns )
		local cell = LUI.UIElement.new()
		local left = column * (grid.cellWidth + grid.spacing)
		local top = row * (grid.cellHeight + grid.spacing)
		cell:setLeftRight( true, false, left, left + grid.cellWidth )
		cell:setTopBottom( true, false, top, top + grid.cellHeight )
		local backing = LUI.UIImage.new()
		backing:setLeftRight( true, true, 0, 0 )
		backing:setTopBottom( true, true, 0, 0 )
		backing:setRGB( 0.12, 0.12, 0.12 )
		backing:setAlpha( 0.85 )
		cell:addElement( backing )
		cell.backing = backing
		options.buildCell( cell, grid.cellWidth, grid.cellHeight )
		cell.frame = CoD.ReduxGrid.AddFrame( cell, CoD.ReduxGrid.FrameThickness, CoD.BOIIOrange )
		cell.frame:setAlpha( 0 )
		cell.slot = slot
		cell:setHandleMouse( true )
		cell:registerEventHandler( "mouseenter", function ( element, event )
			local itemIndex = grid.firstRow * grid.columns + element.slot
			if grid.items[itemIndex] ~= nil then
				grid:setFocus( itemIndex )
			end
		end )
		cell:registerEventHandler( "leftmousedown", CoD.NullFunction )
		cell:registerEventHandler( "leftmouseup", function ( element, event )
			local itemIndex = grid.firstRow * grid.columns + element.slot
			if grid.items[itemIndex] ~= nil then
				grid:setFocus( itemIndex )
				if grid.onActivate ~= nil then
					grid.onActivate( grid, itemIndex, event )
				end
			end
		end )
		grid:addElement( cell )
		grid.cells[slot] = cell
	end
	grid.setItems = CoD.ReduxGrid.SetItems
	grid.setFocus = CoD.ReduxGrid.SetFocus
	grid.refresh = CoD.ReduxGrid.Refresh
	grid.handleButton = CoD.ReduxGrid.HandleButton
	return grid
end

CoD.ReduxGrid.SetItems = function ( grid, items, focusIndex )
	grid.items = items
	grid.firstRow = 0
	grid:setFocus( math.max( 1, math.min( focusIndex or 1, #items ) ) )
end

CoD.ReduxGrid.SetFocus = function ( grid, itemIndex )
	grid.focusIndex = itemIndex
	local row = math.floor( (itemIndex - 1) / grid.columns )
	if row < grid.firstRow then
		grid.firstRow = row
	elseif row >= grid.firstRow + grid.rows then
		grid.firstRow = row - grid.rows + 1
	end
	grid:refresh()
	if grid.onFocus ~= nil and grid.items[itemIndex] ~= nil then
		grid.onFocus( grid, itemIndex )
	end
end

CoD.ReduxGrid.Refresh = function ( grid )
	for slot, cell in ipairs( grid.cells ) do
		local itemIndex = grid.firstRow * grid.columns + slot
		local item = grid.items[itemIndex]
		if item == nil then
			cell:setAlpha( 0 )
		else
			cell:setAlpha( 1 )
			grid.fillCell( cell, item, itemIndex )
			if itemIndex == grid.focusIndex then
				cell.frame:setAlpha( 1 )
			else
				cell.frame:setAlpha( 0 )
			end
		end
	end
end

CoD.ReduxGrid.HandleButton = function ( grid, event )
	local count = #grid.items
	if count == 0 then
		return false
	end
	local target = grid.focusIndex
	if event.button == "left" then
		target = target - 1
	elseif event.button == "right" then
		target = target + 1
	elseif event.button == "up" then
		target = target - grid.columns
	elseif event.button == "down" then
		target = target + grid.columns
	elseif event.button == "primary" then
		if grid.onActivate ~= nil then
			grid.onActivate( grid, grid.focusIndex, event )
		end
		return true
	else
		return false
	end
	if target < 1 or target > count then
		return true
	end
	grid:setFocus( target )
	return true
end

CoD.ReduxKeys = {}

CoD.ReduxKeys.Add = function ( menu, key, label, eventName, handler, visible )
	menu:registerEventHandler( eventName, handler )
	local prompt = CoD.ButtonPrompt.new( "redux_key_" .. key, label, menu, eventName, false, false, false, false, key )
	if visible then
		menu:addLeftButtonPrompt( prompt )
	else
		prompt:setAlpha( 0 )
		menu:addElement( prompt )
	end
	return prompt
end

CoD.ReduxKeys.Dispatch = function ( menu, event )
	if event.button == "key_shortcut" then
		return menu:dispatchEventToChildren( event )
	elseif event.button == "secondary" then
		if event.down == true then
			menu:processEvent( {
				name = "button_prompt_back",
				controller = event.controller
			} )
		end
		return true
	end
end

CoD.ReduxKeys.Clear = function ( list )
	for index, prompt in ipairs( list ) do
		prompt:close()
	end
end

CoD.ReduxEmblem.LayerCommands = function ( index, layer )
	return "emblemSelect " .. index .. "; emblemClear; emblemIcon " .. layer.icon .. "; emblemPalette " .. layer.red .. " " .. layer.green .. " " .. layer.blue .. " " .. layer.alpha .. "; emblemMove " .. layer.moveX .. " " .. layer.moveY .. "; emblemScale " .. layer.scaleX .. " " .. layer.scaleY .. "; emblemRotate " .. layer.rotate .. "; emblemFlip " .. (layer.flip and 1 or 0) .. "; emblemOutline " .. (layer.outline and 1 or 0) .. "; emblemOutlineColor " .. layer.outlineRed .. " " .. layer.outlineGreen .. " " .. layer.outlineBlue
end

CoD.ReduxEmblem.Snapshot = function ()
	local snapshot = {}
	for index = 0, CoD.ReduxEmblem.LayerCount - 1 do
		snapshot[index] = UIExpression.DvarString( nil, CoD.ReduxEmblem.LayerDvarPrefix .. index )
	end
	return snapshot
end

CoD.ReduxEmblem.SnapshotChanged = function ( snapshot )
	for index = 0, CoD.ReduxEmblem.LayerCount - 1 do
		if snapshot[index] ~= UIExpression.DvarString( nil, CoD.ReduxEmblem.LayerDvarPrefix .. index ) then
			return true
		end
	end
	return false
end

CoD.ReduxEmblem.RestoreSnapshot = function ( controller, snapshot )
	Engine.Exec( controller, "emblemClearAll" )
	for index = 0, CoD.ReduxEmblem.LayerCount - 1 do
		local layer = CoD.ReduxEmblem.ParseLayerText( snapshot[index] )
		if layer ~= nil then
			Engine.Exec( controller, CoD.ReduxEmblem.LayerCommands( index, layer ) )
		end
	end
end

CoD.ReduxEmblem.ParseLayerText = function ( text )
	if text == nil or text == "" then
		return nil
	end
	local values = {}
	for value in string.gmatch( text, "%S+" ) do
		table.insert( values, tonumber( value ) )
	end
	if #values < 12 or values[1] == nil or values[1] < 0 then
		return nil
	end
	return {
		icon = values[1],
		red = values[2],
		green = values[3],
		blue = values[4],
		alpha = values[5],
		moveX = values[6],
		moveY = values[7],
		scaleX = values[8],
		scaleY = values[9],
		rotate = values[10],
		flip = values[11] ~= 0,
		outline = values[12] ~= 0,
		outlineRed = values[13] or 0,
		outlineGreen = values[14] or 0,
		outlineBlue = values[15] or 0
	}
end

CoD.ReduxEmblem.CreateThumb = function ( parent, size, inset )
	local image = LUI.UIImage.new()
	image:setLeftRight( true, true, inset, -inset )
	image:setTopBottom( true, true, inset, -inset )
	image:setAlpha( 0 )
	parent:addElement( image )
	return image
end

CoD.ReduxEmblem.FillThumb = function ( image, layer )
	local icon = nil
	if layer ~= nil then
		icon = CoD.ReduxEmblem.IconsById[layer.icon]
	end
	if icon == nil then
		image:setAlpha( 0 )
		return
	end
	image:setImage( RegisterMaterial( icon.material ) )
	image:setRGB( layer.red, layer.green, layer.blue )
	image:setAlpha( math.max( layer.alpha, 0.35 ) )
	if layer.flip then
		image:setYRot( 180 )
	else
		image:setYRot( 0 )
	end
end

CoD.PlayercardMenu.CallingCardName = function ()
	local material = UIExpression.DvarString( nil, "redux_callingcard" )
	if material == nil or material == "" then
		return "NONE"
	end
	return CoD.ReduxEmblem.GetDisplayName( material )
end

CoD.PlayercardMenu.OpenEmblemEditor = function ( menu, event )
	menu:openMenu( "EmblemEditor", event.controller )
	menu:close()
end

CoD.PlayercardMenu.OpenCallingCardPicker = function ( menu, event )
	menu:openPopup( "CallingCardPicker", event.controller )
end

CoD.PlayercardMenu.RefreshMenu = function ( menu, event )
	CoD.PlayercardMenu.RefreshCard( menu.card )
	menu.callingCardButton:setLabel( "CALLING CARD: " .. CoD.PlayercardMenu.CallingCardName() )
end

LUI.createMenu.Playercard = function ( controller )
	local self = CoD.Menu.New( "Playercard" )
	self:addTitle( "PLAYER CARD", LUI.Alignment.Center )
	self:setPreviousMenu( "OptionsMenu" )
	self:addSelectButton()
	self:addBackButton()
	self:registerEventHandler( "open_name_keyboard", CoD.Playercard.OpenNameKeyboard )
	self:registerEventHandler( "ui_keyboard_input", CoD.Playercard.NameEntered )
	self:registerEventHandler( "open_emblem_editor", CoD.PlayercardMenu.OpenEmblemEditor )
	self:registerEventHandler( "open_calling_card_picker", CoD.PlayercardMenu.OpenCallingCardPicker )
	self:registerEventHandler( "playercard_refresh", CoD.PlayercardMenu.RefreshMenu )

	local cardWidth = CoD.PlayercardMenu.CardWidth
	local cardTop = CoD.PlayercardMenu.CardTop
	local card, cardHeight = CoD.PlayercardMenu.CreateCard( cardWidth )
	card:setLeftRight( false, false, -cardWidth / 2, cardWidth / 2 )
	card:setTopBottom( true, false, cardTop, cardTop + cardHeight )
	self:addElement( card )
	self.card = card

	self.buttonList = CoD.Options.CreateButtonList()
	self.buttonList:setTopBottom( true, true, cardTop + cardHeight + 30, 0 )
	self:addElement( self.buttonList )

	self.callingCardButton = self.buttonList:addButton( "CALLING CARD: " .. CoD.PlayercardMenu.CallingCardName(), "Choose the background of your player card." )
	self.callingCardButton:setActionEventName( "open_calling_card_picker" )

	local emblemButton = self.buttonList:addButton( "EDIT EMBLEM", "Build your emblem from layers, like in multiplayer." )
	emblemButton:setActionEventName( "open_emblem_editor" )

	self.nameButton = self.buttonList:addButton( CoD.Playercard.GetNameLabel(), "Change your player name." )
	self.nameButton:setActionEventName( "open_name_keyboard" )

	self:addElement( LUI.UITimer.new( 250, "playercard_refresh", false, self ) )
	CoD.PlayercardMenu.RefreshCard( card )
	self.callingCardButton:processEvent( {
		name = "gain_focus"
	} )

	return self
end

CoD.ReduxPicker = {}
CoD.ReduxPicker.TabSpacing = 24
CoD.ReduxPicker.Back = function ( menu, event )
	menu:goBack( event.controller or menu.m_ownerController )
end

CoD.ReduxPicker.New = function ( name, title )
	local self = CoD.Menu.New( name )
	local dim = LUI.UIImage.new()
	dim:setLeftRight( false, false, -640, 640 )
	dim:setTopBottom( false, false, -360, 360 )
	dim:setRGB( 0, 0, 0 )
	dim:setAlpha( 0.85 )
	self:addElement( dim )
	self:addTitle( title, LUI.Alignment.Center )
	self:addSelectButton()
	self:addBackButton()
	return self
end

CoD.ReduxPicker.BuildTabs = function ( menu, labels, top )
	menu.tabTexts = {}
	menu.tabLabels = labels
	local font = CoD.fonts.Condensed
	local textSize = CoD.textSize.Condensed
	local totalWidth = 0
	local widths = {}
	for index, label in ipairs( labels ) do
		local textLeft, textTop, textRight, textBottom = GetTextDimensions( label, font, textSize )
		if type( textLeft ) == "table" then
			widths[index] = textLeft[3] - textLeft[1]
		elseif type( textLeft ) == "number" and type( textRight ) == "number" then
			widths[index] = textRight - textLeft
		else
			widths[index] = string.len( label ) * textSize * 0.5
		end
		totalWidth = totalWidth + widths[index]
	end
	totalWidth = totalWidth + CoD.ReduxPicker.TabSpacing * (#labels - 1)
	local left = -totalWidth / 2
	for index, label in ipairs( labels ) do
		local text = LUI.UIText.new()
		text:setLeftRight( false, false, left, left + widths[index] )
		text:setTopBottom( true, false, top, top + textSize )
		text:setFont( font )
		text:setText( label )
		text:setHandleMouse( true )
		text.tabIndex = index
		text:registerEventHandler( "leftmousedown", CoD.NullFunction )
		text:registerEventHandler( "leftmouseup", function ( element, event )
			menu:processEvent( {
				name = "picker_select_tab",
				tab = element.tabIndex,
				controller = event.controller
			} )
		end )
		menu:addElement( text )
		menu.tabTexts[index] = text
		left = left + widths[index] + CoD.ReduxPicker.TabSpacing
	end
end

CoD.ReduxPicker.HighlightTab = function ( menu, selected )
	for index, text in ipairs( menu.tabTexts ) do
		if index == selected then
			text:setRGB( CoD.BOIIOrange.r, CoD.BOIIOrange.g, CoD.BOIIOrange.b )
		else
			text:setRGB( 0.6, 0.6, 0.6 )
		end
	end
end

CoD.ReduxPicker.AddLabel = function ( menu, top, font, textSize )
	local text = LUI.UIText.new()
	text:setLeftRight( true, true, 0, 0 )
	text:setTopBottom( true, false, top, top + textSize )
	text:setFont( font )
	text:setAlignment( LUI.Alignment.Center )
	menu:addElement( text )
	return text
end

CoD.EmblemIconPicker = {}
CoD.EmblemIconPicker.Columns = 8
CoD.EmblemIconPicker.Rows = 4
CoD.EmblemIconPicker.CellSize = 88

CoD.EmblemIconPicker.SelectTab = function ( menu, tab )
	local categories = CoD.ReduxEmblemData.Categories
	menu.tab = (tab - 1) % #categories + 1
	CoD.ReduxPicker.HighlightTab( menu, menu.tab )
	local icons = CoD.ReduxEmblem.IconsByCategory[categories[menu.tab]] or {}
	local focus = 1
	for index, icon in ipairs( icons ) do
		if icon.id == menu.currentIcon then
			focus = index
		end
	end
	menu.grid:setItems( icons, focus )
end

CoD.EmblemIconPicker.Activate = function ( grid, itemIndex, event )
	local menu = grid.menu
	local icon = grid.items[itemIndex]
	Engine.Exec( menu.m_ownerController, "emblemSelect " .. menu.context.layer .. "; emblemIcon " .. icon.id )
	if menu.context.onPicked ~= nil then
		menu.context.onPicked( icon )
	end
	menu:goBack( menu.m_ownerController )
end

CoD.EmblemIconPicker.HandleButton = function ( menu, event )
	if menu.m_inputDisabled then
		return
	end
	if LUI.UIElement.handleGamepadButton( menu, event ) == true then
		return true
	end
	if CoD.ReduxKeys.Dispatch( menu, event ) == true then
		return true
	end
	if event.down ~= true then
		return
	end
	if event.button == "shoulderl" then
		CoD.EmblemIconPicker.SelectTab( menu, menu.tab - 1 )
		return true
	elseif event.button == "shoulderr" then
		CoD.EmblemIconPicker.SelectTab( menu, menu.tab + 1 )
		return true
	end
	return menu.grid:handleButton( event )
end

LUI.createMenu.EmblemIconPicker = function ( controller, context )
	local self = CoD.ReduxPicker.New( "EmblemIconPicker", "CHOOSE EMBLEM" )
	self.m_ownerController = controller
	self.context = context
	self.currentIcon = context.currentIcon

	local labels = {}
	for index, category in ipairs( CoD.ReduxEmblemData.Categories ) do
		labels[index] = string.upper( category )
	end
	local tabTop = CoD.Menu.TitleHeight + 10
	CoD.ReduxPicker.BuildTabs( self, labels, tabTop )

	local cellSize = CoD.EmblemIconPicker.CellSize
	self.grid = CoD.ReduxGrid.new( {
		columns = CoD.EmblemIconPicker.Columns,
		rows = CoD.EmblemIconPicker.Rows,
		cellWidth = cellSize,
		cellHeight = cellSize,
		buildCell = function ( cell, width, height )
			cell.icon = CoD.ReduxEmblem.CreateThumb( cell, width, 8 )
		end,
		fillCell = function ( cell, icon, itemIndex )
			cell.icon:setImage( RegisterMaterial( icon.material ) )
			cell.icon:setAlpha( 1 )
		end,
		onActivate = CoD.EmblemIconPicker.Activate,
		onFocus = function ( grid, itemIndex )
			self.nameText:setText( CoD.ReduxEmblem.GetDisplayName( grid.items[itemIndex].material ) )
		end
	} )
	self.grid.menu = self
	local gridTop = tabTop + CoD.textSize.Condensed + 20
	self.grid:setLeftRight( false, false, -self.grid.width / 2, self.grid.width / 2 )
	self.grid:setTopBottom( true, false, gridTop, gridTop + self.grid.height )
	self:addElement( self.grid )
	self.nameText = CoD.ReduxPicker.AddLabel( self, gridTop + self.grid.height + 12, CoD.fonts.Condensed, CoD.textSize.Condensed )

	CoD.ReduxKeys.Add( self, "Q", "Previous Category", "picker_prev_tab", function ( menu, event )
		CoD.EmblemIconPicker.SelectTab( menu, menu.tab - 1 )
	end, true )
	CoD.ReduxKeys.Add( self, "E", "Next Category", "picker_next_tab", function ( menu, event )
		CoD.EmblemIconPicker.SelectTab( menu, menu.tab + 1 )
	end, true )
	self:registerEventHandler( "picker_select_tab", function ( menu, event )
		CoD.EmblemIconPicker.SelectTab( menu, event.tab )
	end )
	self:registerEventHandler( "gamepad_button", CoD.EmblemIconPicker.HandleButton )
	self:registerEventHandler( "button_prompt_back", CoD.ReduxPicker.Back )

	local startTab = 1
	local currentIcon = CoD.ReduxEmblem.IconsById[context.currentIcon or -1]
	if currentIcon ~= nil then
		for index, category in ipairs( CoD.ReduxEmblemData.Categories ) do
			if category == currentIcon.category then
				startTab = index
			end
		end
	end
	CoD.EmblemIconPicker.SelectTab( self, startTab )
	return self
end

CoD.CallingCardPicker = {}
CoD.CallingCardPicker.Columns = 4
CoD.CallingCardPicker.Rows = 5
CoD.CallingCardPicker.CellWidth = 250

CoD.CallingCardPicker.Categories = function ()
	local categories = {}
	for index, category in ipairs( CoD.ReduxEmblemData.BackgroundCategories ) do
		if category ~= "none" then
			table.insert( categories, category )
		end
	end
	return categories
end

CoD.CallingCardPicker.CategoryOf = function ( background )
	if background.category == "none" then
		return "general"
	end
	return background.category
end

CoD.CallingCardPicker.SelectTab = function ( menu, tab )
	menu.tab = (tab - 1) % #menu.categories + 1
	CoD.ReduxPicker.HighlightTab( menu, menu.tab )
	local items = {}
	local focus = 1
	local current = UIExpression.DvarString( nil, "redux_callingcard" )
	for index, background in ipairs( CoD.ReduxEmblemData.Backgrounds ) do
		if CoD.CallingCardPicker.CategoryOf( background ) == menu.categories[menu.tab] then
			table.insert( items, background )
			if background.material == current then
				focus = #items
			end
		end
	end
	menu.grid:setItems( items, focus )
end

CoD.CallingCardPicker.HandleButton = function ( menu, event )
	if menu.m_inputDisabled then
		return
	end
	if LUI.UIElement.handleGamepadButton( menu, event ) == true then
		return true
	end
	if CoD.ReduxKeys.Dispatch( menu, event ) == true then
		return true
	end
	if event.down ~= true then
		return
	end
	if event.button == "shoulderl" then
		CoD.CallingCardPicker.SelectTab( menu, menu.tab - 1 )
		return true
	elseif event.button == "shoulderr" then
		CoD.CallingCardPicker.SelectTab( menu, menu.tab + 1 )
		return true
	end
	return menu.grid:handleButton( event )
end

LUI.createMenu.CallingCardPicker = function ( controller )
	local self = CoD.ReduxPicker.New( "CallingCardPicker", "CHOOSE CALLING CARD" )
	self.m_ownerController = controller
	self.categories = CoD.CallingCardPicker.Categories()
	local labels = {}
	for index, category in ipairs( self.categories ) do
		labels[index] = string.upper( category )
	end
	local tabTop = CoD.Menu.TitleHeight + 10
	CoD.ReduxPicker.BuildTabs( self, labels, tabTop )

	local cellWidth = CoD.CallingCardPicker.CellWidth
	local cellHeight = math.floor( cellWidth / CoD.PlayercardMenu.AspectRatio )
	self.grid = CoD.ReduxGrid.new( {
		columns = CoD.CallingCardPicker.Columns,
		rows = CoD.CallingCardPicker.Rows,
		cellWidth = cellWidth,
		cellHeight = cellHeight,
		spacing = 10,
		buildCell = function ( cell, width, height )
			cell.card = CoD.ReduxEmblem.CreateThumb( cell, width, 2 )
		end,
		fillCell = function ( cell, background, itemIndex )
			cell.card:setImage( RegisterMaterial( background.material ) )
			cell.card:setAlpha( 1 )
		end,
		onActivate = function ( grid, itemIndex, event )
			Engine.SetDvar( "redux_callingcard", grid.items[itemIndex].material )
			self:goBack( self.m_ownerController )
		end,
		onFocus = function ( grid, itemIndex )
			self.nameText:setText( CoD.ReduxEmblem.GetDisplayName( grid.items[itemIndex].material ) )
		end
	} )
	local gridTop = tabTop + CoD.textSize.Condensed + 20
	self.grid:setLeftRight( false, false, -self.grid.width / 2, self.grid.width / 2 )
	self.grid:setTopBottom( true, false, gridTop, gridTop + self.grid.height )
	self:addElement( self.grid )
	self.nameText = CoD.ReduxPicker.AddLabel( self, gridTop + self.grid.height + 12, CoD.fonts.Condensed, CoD.textSize.Condensed )

	CoD.ReduxKeys.Add( self, "Q", "Previous Category", "picker_prev_tab", function ( menu, event )
		CoD.CallingCardPicker.SelectTab( menu, menu.tab - 1 )
	end, true )
	CoD.ReduxKeys.Add( self, "E", "Next Category", "picker_next_tab", function ( menu, event )
		CoD.CallingCardPicker.SelectTab( menu, menu.tab + 1 )
	end, true )
	CoD.ReduxKeys.Add( self, "N", "No Calling Card", "picker_clear", function ( menu, event )
		Engine.SetDvar( "redux_callingcard", "" )
		menu:goBack( menu.m_ownerController )
	end, true )
	self:registerEventHandler( "picker_select_tab", function ( menu, event )
		CoD.CallingCardPicker.SelectTab( menu, event.tab )
	end )
	self:registerEventHandler( "gamepad_button", CoD.CallingCardPicker.HandleButton )
	self:registerEventHandler( "button_prompt_back", CoD.ReduxPicker.Back )

	local startTab = 1
	local current = UIExpression.DvarString( nil, "redux_callingcard" )
	for index, background in ipairs( CoD.ReduxEmblemData.Backgrounds ) do
		if background.material == current then
			for tab, category in ipairs( self.categories ) do
				if category == CoD.CallingCardPicker.CategoryOf( background ) then
					startTab = tab
				end
			end
		end
	end
	CoD.CallingCardPicker.SelectTab( self, startTab )
	return self
end

CoD.EmblemColorPicker = {}
CoD.EmblemColorPicker.Columns = 13
CoD.EmblemColorPicker.Rows = 9
CoD.EmblemColorPicker.CellSize = 34
CoD.EmblemColorPicker.ChannelStep = 0.02
CoD.EmblemColorPicker.Channels = {
	{ label = "RED", field = "red" },
	{ label = "GREEN", field = "green" },
	{ label = "BLUE", field = "blue" },
	{ label = "OPACITY", field = "alpha" }
}

CoD.EmblemColorPicker.OutlineChannels = {
	CoD.EmblemColorPicker.Channels[1],
	CoD.EmblemColorPicker.Channels[2],
	CoD.EmblemColorPicker.Channels[3]
}

CoD.EmblemColorPicker.Apply = function ( menu )
	local color = menu.color
	if menu.outlineMode then
		Engine.Exec( menu.m_ownerController, "emblemSelect " .. menu.context.layer .. "; emblemOutline 1; emblemOutlineColor " .. color.red .. " " .. color.green .. " " .. color.blue )
	else
		Engine.Exec( menu.m_ownerController, "emblemSelect " .. menu.context.layer .. "; emblemPalette " .. color.red .. " " .. color.green .. " " .. color.blue .. " " .. color.alpha )
	end
	menu.preview:setRGB( color.red, color.green, color.blue )
	menu.preview:setAlpha( color.alpha )
	for index, channel in ipairs( menu.channels ) do
		local row = menu.channelRows[index]
		row.valueText:setText( tostring( math.floor( color[channel.field] * 255 + 0.5 ) ) )
		if menu.focusArea == index then
			row.labelText:setRGB( CoD.BOIIOrange.r, CoD.BOIIOrange.g, CoD.BOIIOrange.b )
		else
			row.labelText:setRGB( 1, 1, 1 )
		end
	end
end

CoD.EmblemColorPicker.HandleButton = function ( menu, event )
	if menu.m_inputDisabled then
		return
	end
	if LUI.UIElement.handleGamepadButton( menu, event ) == true then
		return true
	end
	if CoD.ReduxKeys.Dispatch( menu, event ) == true then
		return true
	end
	if event.down ~= true then
		return
	end
	if menu.focusArea == 0 then
		if event.button == "down" and menu.grid.focusIndex + menu.grid.columns > #menu.grid.items then
			menu.focusArea = 1
			CoD.EmblemColorPicker.Apply( menu )
			return true
		end
		return menu.grid:handleButton( event )
	end
	local channel = menu.channels[menu.focusArea]
	if event.button == "up" then
		menu.focusArea = menu.focusArea - 1
	elseif event.button == "down" then
		menu.focusArea = math.min( menu.focusArea + 1, #menu.channels )
	elseif event.button == "left" then
		menu.color[channel.field] = math.max( 0, menu.color[channel.field] - CoD.EmblemColorPicker.ChannelStep )
	elseif event.button == "right" then
		menu.color[channel.field] = math.min( 1, menu.color[channel.field] + CoD.EmblemColorPicker.ChannelStep )
	elseif event.button == "primary" then
		menu:goBack( menu.m_ownerController )
		return true
	else
		return false
	end
	CoD.EmblemColorPicker.Apply( menu )
	return true
end

LUI.createMenu.EmblemColorPicker = function ( controller, context )
	local outlineMode = context.target == "outline"
	local title = "LAYER COLOR"
	if outlineMode then
		title = "OUTLINE COLOR"
	end
	local self = CoD.ReduxPicker.New( "EmblemColorPicker", title )
	self.m_ownerController = controller
	self.context = context
	self.outlineMode = outlineMode
	self.channels = CoD.EmblemColorPicker.Channels
	if outlineMode then
		self.channels = CoD.EmblemColorPicker.OutlineChannels
		self.original = {
			red = context.layer_data.outlineRed,
			green = context.layer_data.outlineGreen,
			blue = context.layer_data.outlineBlue,
			alpha = 1
		}
	else
		self.original = {
			red = context.layer_data.red,
			green = context.layer_data.green,
			blue = context.layer_data.blue,
			alpha = context.layer_data.alpha
		}
	end
	self.color = {
		red = self.original.red,
		green = self.original.green,
		blue = self.original.blue,
		alpha = self.original.alpha
	}
	self.focusArea = 0

	local swatches = {}
	for index, swatch in ipairs( CoD.ReduxEmblemData.Swatches ) do
		swatches[index] = swatch
	end
	local cellSize = CoD.EmblemColorPicker.CellSize
	self.grid = CoD.ReduxGrid.new( {
		columns = CoD.EmblemColorPicker.Columns,
		rows = CoD.EmblemColorPicker.Rows,
		cellWidth = cellSize,
		cellHeight = cellSize,
		spacing = 4,
		buildCell = function ( cell, width, height )
			cell.swatch = LUI.UIImage.new()
			cell.swatch:setLeftRight( true, true, 3, -3 )
			cell.swatch:setTopBottom( true, true, 3, -3 )
			cell:addElement( cell.swatch )
		end,
		fillCell = function ( cell, swatch, itemIndex )
			cell.swatch:setRGB( swatch[1], swatch[2], swatch[3] )
		end,
		onActivate = function ( grid, itemIndex, event )
			self:goBack( self.m_ownerController )
		end,
		onFocus = function ( grid, itemIndex )
			if self.color ~= nil then
				local swatch = grid.items[itemIndex]
				self.color.red = swatch[1]
				self.color.green = swatch[2]
				self.color.blue = swatch[3]
				self.focusArea = 0
				CoD.EmblemColorPicker.Apply( self )
			end
		end
	} )
	local gridTop = CoD.Menu.TitleHeight + 20
	local gridLeft = -self.grid.width / 2 - 120
	self.grid:setLeftRight( false, false, gridLeft, gridLeft + self.grid.width )
	self.grid:setTopBottom( true, false, gridTop, gridTop + self.grid.height )
	self:addElement( self.grid )

	local previewLeft = gridLeft + self.grid.width + 40
	local previewBacking = LUI.UIImage.new()
	previewBacking:setLeftRight( false, false, previewLeft, previewLeft + 160 )
	previewBacking:setTopBottom( true, false, gridTop, gridTop + 160 )
	previewBacking:setRGB( 0.15, 0.15, 0.15 )
	self:addElement( previewBacking )
	self.preview = LUI.UIImage.new()
	self.preview:setLeftRight( false, false, previewLeft + 10, previewLeft + 150 )
	self.preview:setTopBottom( true, false, gridTop + 10, gridTop + 150 )
	self:addElement( self.preview )

	self.channelRows = {}
	local rowTop = gridTop + 190
	local textSize = CoD.textSize.Condensed
	for index, channel in ipairs( self.channels ) do
		local top = rowTop + (index - 1) * (textSize + 8)
		local labelText = LUI.UIText.new()
		labelText:setLeftRight( false, false, previewLeft, previewLeft + 120 )
		labelText:setTopBottom( true, false, top, top + textSize )
		labelText:setFont( CoD.fonts.Condensed )
		labelText:setText( channel.label )
		self:addElement( labelText )
		local valueText = LUI.UIText.new()
		valueText:setLeftRight( false, false, previewLeft + 130, previewLeft + 200 )
		valueText:setTopBottom( true, false, top, top + textSize )
		valueText:setFont( CoD.fonts.Condensed )
		self:addElement( valueText )
		self.channelRows[index] = {
			labelText = labelText,
			valueText = valueText
		}
	end

	self:registerEventHandler( "button_prompt_back", function ( menu, event )
		menu.color = menu.original
		if menu.outlineMode and not menu.context.layer_data.outline then
			Engine.Exec( menu.m_ownerController, "emblemSelect " .. menu.context.layer .. "; emblemOutlineColor " .. menu.original.red .. " " .. menu.original.green .. " " .. menu.original.blue .. "; emblemOutline 0" )
			menu:goBack( event.controller )
			return
		end
		CoD.EmblemColorPicker.Apply( menu )
		menu:goBack( event.controller )
	end )
	self:registerEventHandler( "gamepad_button", CoD.EmblemColorPicker.HandleButton )

	local focus = 1
	local bestDistance = nil
	for index, swatch in ipairs( swatches ) do
		local distance = math.abs( swatch[1] - self.color.red ) + math.abs( swatch[2] - self.color.green ) + math.abs( swatch[3] - self.color.blue )
		if bestDistance == nil or distance < bestDistance then
			bestDistance = distance
			focus = index
		end
	end
	local savedColor = self.color
	self.color = nil
	self.grid:setItems( swatches, focus )
	self.color = savedColor
	CoD.EmblemColorPicker.Apply( self )
	return self
end

CoD.EmblemSaveConfirm = {}

LUI.createMenu.EmblemSaveConfirm = function ( controller, editor )
	local self = CoD.Menu.NewSmallPopup( "EmblemSaveConfirm" )
	self:addTitle( "SAVE EMBLEM?" )
	self:addBackButton()
	self.m_ownerController = controller
	local buttonList = CoD.ButtonList.new()
	buttonList:setLeftRight( true, true, 0, 0 )
	buttonList:setTopBottom( true, true, CoD.Menu.TitleHeight + 20, 0 )
	self:addElement( buttonList )
	local saveButton = buttonList:addButton( "SAVE CHANGES" )
	saveButton:setActionEventName( "emblem_save" )
	local discardButton = buttonList:addButton( "DISCARD CHANGES" )
	discardButton:setActionEventName( "emblem_discard" )
	self:registerEventHandler( "emblem_save", function ( menu, event )
		menu:goBack( event.controller )
		editor:goBack( event.controller )
	end )
	self:registerEventHandler( "emblem_discard", function ( menu, event )
		CoD.ReduxEmblem.RestoreSnapshot( event.controller, editor.snapshot )
		menu:goBack( event.controller )
		editor:goBack( event.controller )
	end )
	saveButton:processEvent( {
		name = "gain_focus"
	} )
	return self
end

CoD.EmblemEditor = {}
CoD.EmblemEditor.CanvasSize = 300
CoD.EmblemEditor.CanvasMouseMargin = 30
CoD.EmblemEditor.RotateHandleMargin = 30
CoD.EmblemEditor.StripCardSize = 88
CoD.EmblemEditor.StripVisible = 10
CoD.EmblemEditor.StripSpacing = 8
CoD.EmblemEditor.MoveStep = 0.01
CoD.EmblemEditor.ScaleStep = 0.05
CoD.EmblemEditor.WheelScaleStep = 0.08
CoD.EmblemEditor.RefreshInterval = 100
CoD.EmblemEditor.GridLines = 8
CoD.EmblemEditor.SliderWidth = 260
CoD.EmblemEditor.SliderHeight = 14
CoD.EmblemEditor.OpacityThreshold = 0.01

CoD.EmblemEditor.CurrentLayer = function ( menu )
	return CoD.ReduxEmblem.ParseLayer( menu.selectedLayer )
end

CoD.EmblemEditor.Run = function ( menu, command )
	Engine.Exec( menu.m_ownerController, "emblemSelect " .. menu.selectedLayer .. "; " .. command )
end

CoD.EmblemEditor.RunOnLayer = function ( menu, command )
	if CoD.EmblemEditor.CurrentLayer( menu ) == nil then
		return
	end
	CoD.EmblemEditor.Run( menu, command )
end

CoD.EmblemEditor.SetMode = function ( menu, mode )
	menu.mode = mode
	CoD.ReduxKeys.Clear( menu.modeKeys )
	menu.modeKeys = {}
	local add = function ( key, label, eventName, handler, visible )
		table.insert( menu.modeKeys, CoD.ReduxKeys.Add( menu, key, label, eventName, handler, visible ) )
	end
	if mode == "browse" then
		add( "E", "Change Emblem", "emblem_change_icon", CoD.EmblemEditor.ChooseIcon, true )
		add( "X", "Clear Layer", "emblem_clear_layer", function ( editor, event )
			CoD.EmblemEditor.Run( editor, "emblemClear" )
		end, true )
		add( "C", "Copy", "emblem_copy_layer", CoD.EmblemEditor.CopyLayer, true )
		add( "V", "Paste", "emblem_paste_layer", CoD.EmblemEditor.PasteLayer, true )
		add( "R", "Color", "emblem_color", CoD.EmblemEditor.OpenColorPicker, true )
		add( "Y", "Outline Color", "emblem_outline_color", CoD.EmblemEditor.OpenOutlineColorPicker, true )
		add( "G", "Grid", "emblem_toggle_grid", CoD.EmblemEditor.ToggleGrid, true )
		add( "I", "Import MP", "emblem_import", function ( editor, event )
			Engine.Exec( editor.m_ownerController, "emblemImport" )
		end, true )
	else
		add( "Q", "Narrower", "emblem_width_down", function ( editor, event )
			CoD.EmblemEditor.RunOnLayer( editor, "emblemScale " .. -CoD.EmblemEditor.ScaleStep .. " 0" )
		end, false )
		add( "E", "Wider", "emblem_width_up", function ( editor, event )
			CoD.EmblemEditor.RunOnLayer( editor, "emblemScale " .. CoD.EmblemEditor.ScaleStep .. " 0" )
		end, false )
		add( "W", "Taller", "emblem_height_up", function ( editor, event )
			CoD.EmblemEditor.RunOnLayer( editor, "emblemScale 0 " .. CoD.EmblemEditor.ScaleStep )
		end, false )
		add( "S", "Shorter", "emblem_height_down", function ( editor, event )
			CoD.EmblemEditor.RunOnLayer( editor, "emblemScale 0 " .. -CoD.EmblemEditor.ScaleStep )
		end, false )
		add( "F", "Flip", "emblem_flip", function ( editor, event )
			CoD.EmblemEditor.RunOnLayer( editor, "emblemToggleFlip" )
		end, true )
		add( "T", "Outline", "emblem_outline", function ( editor, event )
			CoD.EmblemEditor.RunOnLayer( editor, "emblemToggleOutline" )
		end, true )
		add( "R", "Color", "emblem_color", CoD.EmblemEditor.OpenColorPicker, true )
		add( "Y", "Outline Color", "emblem_outline_color", CoD.EmblemEditor.OpenOutlineColorPicker, true )
		add( "G", "Grid", "emblem_toggle_grid", CoD.EmblemEditor.ToggleGrid, true )
	end
	CoD.EmblemEditor.Refresh( menu )
end

CoD.EmblemEditor.SetOpacity = function ( menu, alpha )
	local layer = CoD.EmblemEditor.CurrentLayer( menu )
	if layer == nil then
		return
	end
	alpha = math.min( math.max( alpha, 0 ), 1 )
	if menu.lastOpacitySent ~= nil and math.abs( menu.lastOpacitySent - alpha ) < CoD.EmblemEditor.OpacityThreshold then
		return
	end
	menu.lastOpacitySent = alpha
	CoD.EmblemEditor.Run( menu, "emblemPalette " .. layer.red .. " " .. layer.green .. " " .. layer.blue .. " " .. alpha )
end

CoD.EmblemEditor.MoveLayerTo = function ( menu, from, to )
	if from == to or CoD.ReduxEmblem.ParseLayer( from ) == nil then
		return
	end
	local step = 1
	if to < from then
		step = -1
	end
	local command = "emblemSelect " .. from
	for moved = 1, math.abs( to - from ) do
		command = command .. "; emblemMoveLayerRelative " .. step
	end
	Engine.Exec( menu.m_ownerController, command )
	CoD.EmblemEditor.SelectLayer( menu, to )
end

CoD.EmblemEditor.ChooseIcon = function ( menu, event )
	local layer = CoD.EmblemEditor.CurrentLayer( menu )
	local currentIcon = nil
	if layer ~= nil then
		currentIcon = layer.icon
	end
	menu:openPopup( "EmblemIconPicker", menu.m_ownerController, {
		layer = menu.selectedLayer,
		currentIcon = currentIcon,
		onPicked = function ( icon )
			if menu.mode ~= "edit" then
				CoD.EmblemEditor.SetMode( menu, "edit" )
			end
		end
	} )
end

CoD.EmblemEditor.OpenColorPicker = function ( menu, event )
	local layer = CoD.EmblemEditor.CurrentLayer( menu )
	if layer == nil then
		return
	end
	menu:openPopup( "EmblemColorPicker", menu.m_ownerController, {
		layer = menu.selectedLayer,
		layer_data = layer
	} )
end

CoD.EmblemEditor.OpenOutlineColorPicker = function ( menu, event )
	local layer = CoD.EmblemEditor.CurrentLayer( menu )
	if layer == nil then
		return
	end
	menu:openPopup( "EmblemColorPicker", menu.m_ownerController, {
		layer = menu.selectedLayer,
		layer_data = layer,
		target = "outline"
	} )
end

CoD.EmblemEditor.CopyLayer = function ( menu, event )
	menu.clipboard = CoD.EmblemEditor.CurrentLayer( menu )
end

CoD.EmblemEditor.PasteLayer = function ( menu, event )
	if menu.clipboard ~= nil then
		Engine.Exec( menu.m_ownerController, CoD.ReduxEmblem.LayerCommands( menu.selectedLayer, menu.clipboard ) )
	end
end

CoD.EmblemEditor.ToggleGrid = function ( menu, event )
	menu.showGrid = not menu.showGrid
	if menu.showGrid then
		menu.gridLines:setAlpha( 1 )
	else
		menu.gridLines:setAlpha( 0 )
	end
end

CoD.EmblemEditor.SelectLayer = function ( menu, index )
	menu.selectedLayer = math.max( 0, math.min( index, CoD.ReduxEmblem.LayerCount - 1 ) )
	menu.lastOpacitySent = nil
	if menu.selectedLayer < menu.stripFirst then
		menu.stripFirst = menu.selectedLayer
	elseif menu.selectedLayer >= menu.stripFirst + CoD.EmblemEditor.StripVisible then
		menu.stripFirst = menu.selectedLayer - CoD.EmblemEditor.StripVisible + 1
	end
	CoD.EmblemEditor.Refresh( menu )
end

CoD.EmblemEditor.Activate = function ( menu )
	if menu.mode == "edit" then
		CoD.EmblemEditor.SetMode( menu, "browse" )
	elseif CoD.EmblemEditor.CurrentLayer( menu ) == nil then
		CoD.EmblemEditor.ChooseIcon( menu )
	else
		CoD.EmblemEditor.SetMode( menu, "edit" )
	end
end

CoD.EmblemEditor.WheelDirection = function ( event )
	if event.qualifier ~= "mwheel" then
		return 0
	elseif event.button == "up" then
		return 1
	elseif event.button == "down" then
		return -1
	end
	return 0
end

CoD.EmblemEditor.HandleButton = function ( menu, event )
	if menu.m_inputDisabled then
		return
	end
	if LUI.UIElement.handleGamepadButton( menu, event ) == true then
		return true
	end
	if CoD.ReduxKeys.Dispatch( menu, event ) == true then
		return true
	end
	if event.down ~= true then
		return
	end
	local wheel = CoD.EmblemEditor.WheelDirection( event )
	if wheel ~= 0 and menu.canvasDrag ~= nil then
		local step = CoD.EmblemEditor.WheelScaleStep * wheel
		CoD.EmblemEditor.RunOnLayer( menu, "emblemScale " .. step .. " " .. step )
		return true
	end
	if menu.mode == "browse" then
		if event.button == "left" then
			CoD.EmblemEditor.SelectLayer( menu, menu.selectedLayer - 1 )
		elseif event.button == "right" then
			CoD.EmblemEditor.SelectLayer( menu, menu.selectedLayer + 1 )
		elseif event.button == "primary" then
			CoD.EmblemEditor.Activate( menu )
		else
			return false
		end
		return true
	end
	local step = CoD.EmblemEditor.MoveStep
	if event.button == "left" then
		CoD.EmblemEditor.RunOnLayer( menu, "emblemMove " .. -step .. " 0" )
	elseif event.button == "right" then
		CoD.EmblemEditor.RunOnLayer( menu, "emblemMove " .. step .. " 0" )
	elseif event.button == "up" then
		CoD.EmblemEditor.RunOnLayer( menu, "emblemMove 0 " .. -step )
	elseif event.button == "down" then
		CoD.EmblemEditor.RunOnLayer( menu, "emblemMove 0 " .. step )
	elseif event.button == "primary" then
		CoD.EmblemEditor.SetMode( menu, "browse" )
	else
		return false
	end
	return true
end

CoD.EmblemEditor.Back = function ( menu, event )
	if menu.mode == "edit" then
		CoD.EmblemEditor.SetMode( menu, "browse" )
		return
	end
	if CoD.ReduxEmblem.SnapshotChanged( menu.snapshot ) then
		menu:openPopup( "EmblemSaveConfirm", event.controller, menu )
	else
		menu:goBack( event.controller )
	end
end

CoD.EmblemEditor.FormatNumber = function ( value )
	return string.format( "%.2f", value )
end

CoD.EmblemEditor.Refresh = function ( menu )
	CoD.ReduxEmblem.RefreshView( menu.canvas )
	local layer = CoD.EmblemEditor.CurrentLayer( menu )
	for slot, card in ipairs( menu.stripCards ) do
		local index = menu.stripFirst + slot - 1
		CoD.ReduxEmblem.FillThumb( card.thumb, CoD.ReduxEmblem.ParseLayer( index ) )
		card.number:setText( tostring( index + 1 ) )
		if index == menu.selectedLayer then
			card.frame:setAlpha( 1 )
		elseif menu.stripDrag ~= nil and index == menu.stripHover then
			card.frame:setAlpha( 0.5 )
		else
			card.frame:setAlpha( 0 )
		end
	end
	local lines = {}
	table.insert( lines, "LAYER " .. (menu.selectedLayer + 1) .. " / " .. CoD.ReduxEmblem.LayerCount )
	if layer == nil then
		table.insert( lines, "EMPTY" )
		menu.selection:setAlpha( 0 )
		menu.opacitySlider:setAlpha( 0.3 )
		menu.opacityFill:setLeftRight( true, false, 0, 0 )
		menu.opacityText:setText( "OPACITY" )
	else
		local icon = CoD.ReduxEmblem.IconsById[layer.icon]
		local flags = ""
		if layer.flip then
			flags = flags .. "FLIPPED  "
		end
		if layer.outline then
			flags = flags .. "OUTLINED"
		end
		table.insert( lines, flags )
		local size = CoD.EmblemEditor.CanvasSize
		local width = size * 2 ^ layer.scaleX
		local height = size * 2 ^ layer.scaleY
		local centerX = size * (0.5 + layer.moveX)
		local centerY = size * (0.5 + layer.moveY)
		menu.selection:setLeftRight( true, false, centerX - width / 2, centerX + width / 2 )
		menu.selection:setTopBottom( true, false, centerY - height / 2, centerY + height / 2 )
		menu.selection:setZRot( CoD.ReduxEmblem.RotationSign * layer.rotate )
		if menu.mode == "edit" then
			menu.selection:setAlpha( 1 )
		else
			menu.selection:setAlpha( 0.5 )
		end
		menu.opacitySlider:setAlpha( 1 )
		menu.opacityFill:setLeftRight( true, false, 0, CoD.EmblemEditor.SliderWidth * layer.alpha )
		menu.opacityText:setText( "OPACITY " .. math.floor( layer.alpha * 100 + 0.5 ) .. "%" )
	end
	for index, text in ipairs( menu.infoLines ) do
		text:setText( lines[index] or "" )
	end
	if menu.mode == "edit" then
		menu.modeText:setText( "EDITING LAYER" )
		menu.helpText:setText( "DRAG LAYER TO MOVE   DRAG AROUND ITS BOX TO ROTATE   HOLD ON LAYER + WHEEL TO SCALE   Q/E WIDTH   W/S HEIGHT   ARROWS NUDGE" )
	else
		menu.modeText:setText( "LAYERS" )
		menu.helpText:setText( "CLICK A LAYER TO SELECT   DOUBLE CLICK OR ENTER TO EDIT   DRAG LAYERS TO REORDER" )
	end
end

CoD.EmblemEditor.AddGridLines = function ( parent, size )
	local container = LUI.UIElement.new()
	container:setLeftRight( true, true, 0, 0 )
	container:setTopBottom( true, true, 0, 0 )
	for line = 1, CoD.EmblemEditor.GridLines - 1 do
		local offset = size * line / CoD.EmblemEditor.GridLines
		local vertical = LUI.UIImage.new()
		vertical:setLeftRight( true, false, offset - 0.5, offset + 0.5 )
		vertical:setTopBottom( true, true, 0, 0 )
		vertical:setRGB( 0.5, 0.5, 0.5 )
		vertical:setAlpha( 0.35 )
		container:addElement( vertical )
		local horizontal = LUI.UIImage.new()
		horizontal:setLeftRight( true, true, 0, 0 )
		horizontal:setTopBottom( true, false, offset - 0.5, offset + 0.5 )
		horizontal:setRGB( 0.5, 0.5, 0.5 )
		horizontal:setAlpha( 0.35 )
		container:addElement( horizontal )
	end
	parent:addElement( container )
	return container
end

CoD.EmblemEditor.LayerScreenGeometry = function ( menu, layer )
	local left, top, right, bottom = menu.canvas:getRect()
	local width = right - left
	local height = bottom - top
	return {
		centerX = left + width * (0.5 + layer.moveX),
		centerY = top + height * (0.5 + layer.moveY),
		halfWidth = width * 2 ^ layer.scaleX / 2,
		halfHeight = height * 2 ^ layer.scaleY / 2,
		pixelsPerUnitX = width,
		pixelsPerUnitY = height,
		marginScale = width / CoD.EmblemEditor.CanvasSize
	}
end

CoD.EmblemEditor.HitTest = function ( menu, layer, x, y )
	local geometry = CoD.EmblemEditor.LayerScreenGeometry( menu, layer )
	local angle = math.rad( layer.rotate )
	local deltaX = x - geometry.centerX
	local deltaY = y - geometry.centerY
	local localX = deltaX * math.cos( angle ) + deltaY * math.sin( angle )
	local localY = -deltaX * math.sin( angle ) + deltaY * math.cos( angle )
	local margin = CoD.EmblemEditor.RotateHandleMargin * geometry.marginScale
	if math.abs( localX ) <= geometry.halfWidth and math.abs( localY ) <= geometry.halfHeight then
		return "move", geometry
	elseif math.abs( localX ) <= geometry.halfWidth + margin and math.abs( localY ) <= geometry.halfHeight + margin then
		return "rotate", geometry
	end
	return nil, geometry
end

CoD.EmblemEditor.AddCanvasMouse = function ( menu, left, top, size )
	local margin = CoD.EmblemEditor.CanvasMouseMargin
	local listener = LUI.UIElement.new()
	listener:setLeftRight( false, false, left - margin, left + size + margin )
	listener:setTopBottom( true, false, top - margin, top + size + margin )
	listener:setHandleMouse( true )
	listener:registerEventHandler( "leftmousedown", function ( element, event )
		local layer = CoD.EmblemEditor.CurrentLayer( menu )
		if layer == nil or event.x == nil or event.y == nil then
			return
		end
		local action, geometry = CoD.EmblemEditor.HitTest( menu, layer, event.x, event.y )
		if action == nil then
			return
		end
		if menu.mode ~= "edit" then
			CoD.EmblemEditor.SetMode( menu, "edit" )
		end
		menu.canvasDrag = {
			action = action,
			lastX = event.x,
			lastY = event.y,
			centerX = geometry.centerX,
			centerY = geometry.centerY,
			pixelsPerUnitX = geometry.pixelsPerUnitX,
			pixelsPerUnitY = geometry.pixelsPerUnitY,
			lastAngle = math.atan2( event.y - geometry.centerY, event.x - geometry.centerX )
		}
	end )
	listener:registerEventHandler( "leftmouseup", function ( element, event )
		menu.canvasDrag = nil
	end )
	listener:registerEventHandler( "mousedrag", function ( element, event )
		local drag = menu.canvasDrag
		if drag == nil or event.x == nil or event.y == nil then
			return
		end
		if drag.action == "move" then
			local deltaX = (event.x - drag.lastX) / drag.pixelsPerUnitX
			local deltaY = (event.y - drag.lastY) / drag.pixelsPerUnitY
			drag.lastX = event.x
			drag.lastY = event.y
			if deltaX ~= 0 or deltaY ~= 0 then
				CoD.EmblemEditor.RunOnLayer( menu, "emblemMove " .. deltaX .. " " .. deltaY )
				drag.centerX = drag.centerX + deltaX * drag.pixelsPerUnitX
				drag.centerY = drag.centerY + deltaY * drag.pixelsPerUnitY
			end
		else
			local angle = math.atan2( event.y - drag.centerY, event.x - drag.centerX )
			local delta = math.deg( angle - drag.lastAngle )
			if delta > 180 then
				delta = delta - 360
			elseif delta < -180 then
				delta = delta + 360
			end
			drag.lastAngle = angle
			if delta ~= 0 then
				CoD.EmblemEditor.RunOnLayer( menu, "emblemRotate " .. -CoD.ReduxEmblem.RotationSign * delta )
			end
		end
	end )
	menu:addElement( listener )
end

CoD.EmblemEditor.AddOpacitySlider = function ( menu, left, top )
	local textSize = CoD.textSize.Condensed
	menu.opacityText = LUI.UIText.new()
	menu.opacityText:setLeftRight( false, false, left, left + CoD.EmblemEditor.SliderWidth )
	menu.opacityText:setTopBottom( true, false, top, top + textSize )
	menu.opacityText:setFont( CoD.fonts.Condensed )
	menu.opacityText:setAlignment( LUI.Alignment.Left )
	menu:addElement( menu.opacityText )

	local barTop = top + textSize + 6
	local slider = LUI.UIElement.new()
	slider:setLeftRight( false, false, left, left + CoD.EmblemEditor.SliderWidth )
	slider:setTopBottom( true, false, barTop, barTop + CoD.EmblemEditor.SliderHeight )
	local backing = LUI.UIImage.new()
	backing:setLeftRight( true, true, 0, 0 )
	backing:setTopBottom( true, true, 0, 0 )
	backing:setRGB( 0.2, 0.2, 0.2 )
	slider:addElement( backing )
	menu.opacityFill = LUI.UIImage.new()
	menu.opacityFill:setLeftRight( true, false, 0, 0 )
	menu.opacityFill:setTopBottom( true, true, 0, 0 )
	menu.opacityFill:setRGB( CoD.BOIIOrange.r, CoD.BOIIOrange.g, CoD.BOIIOrange.b )
	slider:addElement( menu.opacityFill )
	CoD.ReduxGrid.AddFrame( slider, 1, CoD.offWhite )
	slider:setHandleMouse( true )
	local update = function ( element, event )
		if not element.dragging or event.x == nil then
			return
		end
		local sliderLeft, sliderTop, sliderRight, sliderBottom = element:getRect()
		if sliderRight > sliderLeft then
			CoD.EmblemEditor.SetOpacity( menu, (event.x - sliderLeft) / (sliderRight - sliderLeft) )
		end
	end
	slider:registerEventHandler( "leftmousedown", function ( element, event )
		element.dragging = true
		menu.lastOpacitySent = nil
		update( element, event )
	end )
	slider:registerEventHandler( "mousedrag", update )
	slider:registerEventHandler( "leftmouseup", function ( element, event )
		update( element, event )
		element.dragging = false
	end )
	menu:addElement( slider )
	menu.opacitySlider = slider
end

CoD.EmblemEditor.StripIndexAt = function ( menu, card, event )
	local index = menu.stripFirst + card.slot - 1
	if event.x == nil then
		return index
	end
	local left, top, right, bottom = card:getRect()
	local cardSize = CoD.EmblemEditor.StripCardSize
	if left == nil or right <= left then
		return index
	end
	local pitch = (right - left) * (cardSize + CoD.EmblemEditor.StripSpacing) / cardSize
	local target = index + math.floor( (event.x - left) / pitch )
	target = math.max( target, menu.stripFirst )
	return math.min( target, menu.stripFirst + CoD.EmblemEditor.StripVisible - 1, CoD.ReduxEmblem.LayerCount - 1 )
end

CoD.EmblemEditor.AddLayerStrip = function ( menu, top )
	local cardSize = CoD.EmblemEditor.StripCardSize
	local stripSpacing = CoD.EmblemEditor.StripSpacing
	local stripWidth = CoD.EmblemEditor.StripVisible * (cardSize + stripSpacing) - stripSpacing
	menu.stripCards = {}
	for slot = 1, CoD.EmblemEditor.StripVisible do
		local left = -stripWidth / 2 + (slot - 1) * (cardSize + stripSpacing)
		local card = LUI.UIElement.new()
		card:setLeftRight( false, false, left, left + cardSize )
		card:setTopBottom( true, false, top, top + cardSize )
		local backing = LUI.UIImage.new()
		backing:setLeftRight( true, true, 0, 0 )
		backing:setTopBottom( true, true, 0, 0 )
		backing:setRGB( 0.12, 0.12, 0.12 )
		backing:setAlpha( 0.9 )
		card:addElement( backing )
		card.thumb = CoD.ReduxEmblem.CreateThumb( card, cardSize, 10 )
		card.number = LUI.UIText.new()
		card.number:setLeftRight( true, true, 4, 0 )
		card.number:setTopBottom( true, false, 2, 2 + CoD.textSize.ExtraSmall )
		card.number:setFont( CoD.fonts.ExtraSmall )
		card.number:setAlignment( LUI.Alignment.Left )
		card:addElement( card.number )
		card.frame = CoD.ReduxGrid.AddFrame( card, 2, CoD.BOIIOrange )
		card.frame:setAlpha( 0 )
		card.slot = slot
		card:setHandleMouse( true )
		card:registerEventHandler( "leftmousedown", function ( element, event )
			local index = menu.stripFirst + element.slot - 1
			menu.stripDrag = index
			menu.stripHover = index
		end )
		card:registerEventHandler( "mousedrag", function ( element, event )
			if menu.stripDrag ~= nil then
				menu.stripHover = CoD.EmblemEditor.StripIndexAt( menu, element, event )
			end
		end )
		card:registerEventHandler( "leftmouseup", function ( element, event )
			local index = menu.stripFirst + element.slot - 1
			local target = CoD.EmblemEditor.StripIndexAt( menu, element, event )
			menu.stripDrag = nil
			menu.stripHover = nil
			if target ~= index then
				CoD.EmblemEditor.MoveLayerTo( menu, index, target )
			elseif index == menu.selectedLayer and menu.mode == "browse" then
				CoD.EmblemEditor.Activate( menu )
			else
				CoD.EmblemEditor.SelectLayer( menu, index )
			end
		end )
		menu:addElement( card )
		menu.stripCards[slot] = card
	end
	return top + cardSize
end

LUI.createMenu.EmblemEditor = function ( controller )
	local self = CoD.Menu.New( "EmblemEditor" )
	self:addTitle( "EMBLEM EDITOR", LUI.Alignment.Center )
	self:setPreviousMenu( "Playercard" )
	self:addSelectButton()
	self:addBackButton()
	self.m_ownerController = controller
	self.selectedLayer = 0
	self.stripFirst = 0
	self.modeKeys = {}
	self.showGrid = false
	self.snapshot = CoD.ReduxEmblem.Snapshot()

	local canvasSize = CoD.EmblemEditor.CanvasSize
	local canvasTop = CoD.Menu.TitleHeight + 20
	local canvasLeft = -canvasSize - 60

	local canvasBacking = LUI.UIImage.new()
	canvasBacking:setLeftRight( false, false, canvasLeft - 4, canvasLeft + canvasSize + 4 )
	canvasBacking:setTopBottom( true, false, canvasTop - 4, canvasTop + canvasSize + 4 )
	canvasBacking:setRGB( 0.08, 0.08, 0.08 )
	canvasBacking:setAlpha( 0.95 )
	self:addElement( canvasBacking )

	self.canvas = CoD.ReduxEmblem.CreateView( canvasSize )
	self.canvas:setLeftRight( false, false, canvasLeft, canvasLeft + canvasSize )
	self.canvas:setTopBottom( true, false, canvasTop, canvasTop + canvasSize )
	self:addElement( self.canvas )
	self.gridLines = CoD.EmblemEditor.AddGridLines( self.canvas, canvasSize )
	self.gridLines:setAlpha( 0 )
	self.selection = LUI.UIElement.new()
	self.canvas:addElement( self.selection )
	CoD.ReduxGrid.AddFrame( self.selection, 2, CoD.BOIIOrange )
	self.selection:setAlpha( 0 )
	CoD.EmblemEditor.AddCanvasMouse( self, canvasLeft, canvasTop, canvasSize )

	local infoLeft = canvasLeft + canvasSize + 40
	local textSize = CoD.textSize.Condensed
	self.modeText = LUI.UIText.new()
	self.modeText:setLeftRight( false, false, infoLeft, infoLeft + 500 )
	self.modeText:setTopBottom( true, false, canvasTop, canvasTop + CoD.textSize.Big )
	self.modeText:setFont( CoD.fonts.Big )
	self.modeText:setAlignment( LUI.Alignment.Left )
	self.modeText:setRGB( CoD.BOIIOrange.r, CoD.BOIIOrange.g, CoD.BOIIOrange.b )
	self:addElement( self.modeText )
	self.infoLines = {}
	local sliderTop = canvasTop + CoD.textSize.Big + 12
	CoD.EmblemEditor.AddOpacitySlider( self, infoLeft, sliderTop )
	local lineTop = sliderTop + textSize + 6 + CoD.EmblemEditor.SliderHeight + 16
	for index = 1, 6 do
		local top = lineTop + (index - 1) * (textSize + 6)
		local text = LUI.UIText.new()
		text:setLeftRight( false, false, infoLeft, infoLeft + 500 )
		text:setTopBottom( true, false, top, top + textSize )
		text:setFont( CoD.fonts.Condensed )
		text:setAlignment( LUI.Alignment.Left )
		self:addElement( text )
		self.infoLines[index] = text
	end

	local stripBottom = CoD.EmblemEditor.AddLayerStrip( self, canvasTop + canvasSize + 30 )

	local helpTop = stripBottom + 12
	self.helpText = LUI.UIText.new()
	self.helpText:setLeftRight( false, false, -640, 640 )
	self.helpText:setTopBottom( true, false, helpTop, helpTop + CoD.textSize.ExtraSmall )
	self.helpText:setFont( CoD.fonts.ExtraSmall )
	self.helpText:setAlignment( LUI.Alignment.Center )
	self.helpText:setRGB( 0.75, 0.75, 0.75 )
	self:addElement( self.helpText )

	self:registerEventHandler( "button_prompt_back", CoD.EmblemEditor.Back )
	self:registerEventHandler( "gamepad_button", CoD.EmblemEditor.HandleButton )
	self:registerEventHandler( "emblem_refresh", CoD.EmblemEditor.Refresh )
	self:addElement( LUI.UITimer.new( CoD.EmblemEditor.RefreshInterval, "emblem_refresh", false, self ) )
	CoD.EmblemEditor.SetMode( self, "browse" )
	return self
end

CoD.Options.Playercard = function ( fB_arg0, fB_arg1 )
	fB_arg0:openMenu( "Playercard", fB_arg1.controller )
	fB_arg0:close()
end

LUI.createMenu.Unlockables = function ( controller )
	local self = CoD.Menu.New( "Unlockables" )
	
	self:addTitle( "UNLOCKABLES", LUI.Alignment.Center )
	self:setPreviousMenu( "OptionsMenu" )
	self:addSelectButton()
	self:addBackButton()

	self.buttonlist = CoD.Options.CreateButtonList()
	self:addElement( self.buttonlist )

	local itemsSelector = self.buttonlist:addDvarLeftRightSelector( controller, "UNLOCK ALL ITEMS", "unlock_all_items", "Unlock every weapon, attachment and camo." )
	itemsSelector:addChoice( controller, Engine.Localize( "MENU_DISABLED_CAPS" ), 0 )
	itemsSelector:addChoice( controller, Engine.Localize( "MENU_ENABLED_CAPS" ), 1 )

	local operationsSelector = self.buttonlist:addDvarLeftRightSelector( controller, "UNLOCK ALL OPERATIONS", "unlock_all_operations", "Unlock every Strike Force operation." )
	operationsSelector:addChoice( controller, Engine.Localize( "MENU_DISABLED_CAPS" ), 0 )
	operationsSelector:addChoice( controller, Engine.Localize( "MENU_ENABLED_CAPS" ), 1 )

	itemsSelector:processEvent( {
		name = "gain_focus"
	} )

	return self
end

CoD.Options.Unlockables = function ( fB_arg0, fB_arg1 )
	fB_arg0:openMenu( "Unlockables", fB_arg1.controller )
	fB_arg0:close()
end

LUI.createMenu.OptionsMenu = function ( f41_arg0 )
	local f41_local0 = nil
	if UIExpression.IsInGame() == 1 then
		f41_local0 = CoD.InGameMenu.New( "OptionsMenu", f41_arg0, Engine.Localize( "MENU_OPTIONS_CAPS" ) )
		if CoD.isSinglePlayer == true then
			f41_local0:setPreviousMenu( "ObjectiveInfoMenu" )
		elseif UIExpression.IsDemoPlaying( f41_arg0 ) ~= 0 then
			f41_local0:setPreviousMenu( "Demo_InGame" )
		else
			f41_local0:setPreviousMenu( "class" )
		end
	else
		f41_local0 = CoD.Menu.New( "OptionsMenu" )
		f41_local0.anyControllerAllowed = true
		f41_local0:addTitle( Engine.Localize( "MENU_OPTIONS_CAPS" ), LUI.Alignment.Center )
		if CoD.isSinglePlayer == false then
			f41_local0:addLargePopupBackground()
		end
	end
	if CoD.isSinglePlayer == true then
		Engine.SendMenuResponse( f41_arg0, "luisystem", "modal_start" )
	end
	f41_local0:registerEventHandler( "button_prompt_back", CoD.Options.Back )
	f41_local0:registerEventHandler( "apply_changes", CoD.Options.ApplyChanges )
	f41_local0:registerEventHandler( "open_controls", CoD.Options.OpenControls )
	f41_local0:registerEventHandler( "open_settings", CoD.Options.OpenSettings )
	f41_local0:registerEventHandler( "open_playercard", CoD.Options.Playercard )
	f41_local0:registerEventHandler( "open_unlockables", CoD.Options.Unlockables )
	f41_local0:registerEventHandler( "open_system_info", CoD.Options.OpenSystemInfo )
	f41_local0:registerEventHandler( "is_common_loaded", CoD.Options.IsCommonLoaded )
	f41_local0:addSelectButton()
	f41_local0:addBackButton()
	CoD.Options.AddOptionCategories( f41_local0 )
	return f41_local0
end
