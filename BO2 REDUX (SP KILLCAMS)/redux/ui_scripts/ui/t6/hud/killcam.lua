CoD.Killcam = {}
CoD.Killcam.BarHeight = 120
CoD.Killcam.BarRed = 1
CoD.Killcam.BarGreen = 0
CoD.Killcam.BarBlue = 0
CoD.Killcam.BarAlpha = 0.2
CoD.Killcam.TitleAlpha = 0.75
CoD.Killcam.TitleFont = "Morris"
CoD.Killcam.TitleText = "KILLCAM"

LUI.createMenu.Killcam = function ( controller )
	local menu = CoD.Menu.NewFromState( "Killcam" )
	menu:setOwner( controller )
	menu:setLeftRight( true, true, 0, 0 )
	menu:setTopBottom( true, true, 0, 0 )

	local topBar = LUI.UIElement.new()
	topBar:setLeftRight( true, true, 0, 0 )
	topBar:setTopBottom( true, false, 0, CoD.Killcam.BarHeight )
	menu:addElement( topBar )

	local topBarFill = LUI.UIImage.new()
	topBarFill:setLeftRight( true, true, 0, 0 )
	topBarFill:setTopBottom( true, true, 0, 0 )
	topBarFill:setRGB( CoD.Killcam.BarRed, CoD.Killcam.BarGreen, CoD.Killcam.BarBlue )
	topBarFill:setAlpha( CoD.Killcam.BarAlpha )
	topBar:addElement( topBarFill )

	local bottomBar = LUI.UIElement.new()
	bottomBar:setLeftRight( true, true, 0, 0 )
	bottomBar:setTopBottom( false, true, -CoD.Killcam.BarHeight, 0 )
	menu:addElement( bottomBar )

	local bottomBarFill = LUI.UIImage.new()
	bottomBarFill:setLeftRight( true, true, 0, 0 )
	bottomBarFill:setTopBottom( true, true, 0, 0 )
	bottomBarFill:setRGB( CoD.Killcam.BarRed, CoD.Killcam.BarGreen, CoD.Killcam.BarBlue )
	bottomBarFill:setAlpha( CoD.Killcam.BarAlpha )
	bottomBar:addElement( bottomBarFill )

	local title = LUI.UIText.new()
	title:setLeftRight( true, true, 0, 0 )
	title:setTopBottom( false, true, -CoD.textSize[CoD.Killcam.TitleFont], 0 )
	title:setFont( CoD.fonts[CoD.Killcam.TitleFont] )
	title:setAlpha( CoD.Killcam.TitleAlpha )
	title:setText( CoD.Killcam.TitleText )
	topBar:addElement( title )

	if CoD.PlayercardMenu ~= nil and CoD.PlayercardMenu.CreateCard ~= nil then
		local cardWidth = CoD.PlayercardMenu.CardWidth
		local card, cardHeight = CoD.PlayercardMenu.CreateCard( cardWidth )
		card:setLeftRight( false, false, -cardWidth / 2, cardWidth / 2 )
		card:setTopBottom( false, false, -cardHeight / 2, cardHeight / 2 )
		menu:addElement( card )
		menu.playerCard = card
	end

	return menu
end

CoD.Killcam.Start = function ( hud, controller )
	if not hud.killcamHUD then
		hud.killcamHUD = LUI.createMenu.Killcam( controller )
		hud:addElement( hud.killcamHUD )
	end
end

CoD.Killcam.Stop = function ( hud )
	if hud.killcamHUD then
		hud.killcamHUD:close()
		hud.killcamHUD = nil
	end
end

CoD.Killcam.UpdateVisibility = function ( hud, event )
	if UIExpression.IsVisibilityBitSet( event.controller, CoD.BIT_IN_KILLCAM ) == 1 then
		CoD.Killcam.Start( hud, event.controller )
	else
		CoD.Killcam.Stop( hud )
	end
end

CoD.Killcam.AttachToHUD = function ( hud )
	local eventName = "hud_update_bit_" .. CoD.BIT_IN_KILLCAM
	local previousHandler = hud.m_eventHandlers[eventName]
	hud:registerEventHandler( eventName, function ( element, event )
		CoD.Killcam.UpdateVisibility( element, event )
		if previousHandler then
			return previousHandler( element, event )
		end
		element:dispatchEventToChildren( event )
	end )
	local controller = UIExpression.GetPrimaryController()
	if UIExpression.IsVisibilityBitSet( controller, CoD.BIT_IN_KILLCAM ) == 1 then
		CoD.Killcam.Start( hud, controller )
	end
end

CoD.Killcam.WrapHUD = function ( createHUD )
	return function ( ... )
		local hud = createHUD( ... )
		if hud then
			CoD.Killcam.AttachToHUD( hud )
		end
		return hud
	end
end

if rawget( LUI.createMenu, "HUD" ) then
	LUI.createMenu.HUD = CoD.Killcam.WrapHUD( LUI.createMenu.HUD )
else
	local createMenuMeta = getmetatable( LUI.createMenu ) or {}
	local previousNewIndex = createMenuMeta.__newindex
	createMenuMeta.__newindex = function ( menus, name, value )
		if name == "HUD" and type( value ) == "function" then
			value = CoD.Killcam.WrapHUD( value )
		end
		if previousNewIndex then
			previousNewIndex( menus, name, value )
		else
			rawset( menus, name, value )
		end
	end
	setmetatable( LUI.createMenu, createMenuMeta )
end
