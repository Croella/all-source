CoD.ModsMenu = {}
CoD.ModsMenu.ListWidth = 400
CoD.ModsMenu.PanelSpacing = 40
CoD.ModsMenu.PreviewWidth = 400
CoD.ModsMenu.PreviewHeight = 225
CoD.ModsMenu.VersionFont = "Condensed"
CoD.ModsMenu.DescriptionFont = "ExtraSmall"
CoD.ModsMenu.ChangelogHeadingFont = "Default"
CoD.ModsMenu.ChangelogFont = "ExtraSmall"
CoD.ModsMenu.ChangelogGap = 15
CoD.ModsMenu.ChangelogHeadingGap = 6
CoD.ModsMenu.DetailLineSpacing = 2
CoD.ModsMenu.MaxDescriptionLines = 8
CoD.ModsMenu.ChangelogVisibleLines = 48
CoD.ModsMenu.ScrollStep = 54
CoD.ModsMenu.ScrollbarWidth = 4
CoD.ModsMenu.ScrollbarGap = 8
CoD.ModsMenu.ScrollbarMinThumb = 20
CoD.ModsMenu.DefaultMenuWidth = 1280
CoD.ModsMenu.PreviewMaterial = "menu_mp_lobby_none_selected"
CoD.ModsMenu.InfoSeparator = "\31"
CoD.ModsMenu.SelectedDvar = "redux_mod"
CoD.ModsMenu.LoadedColor = {
	r = 0.35,
	g = 0.85,
	b = 0.35
}
CoD.ModsMenu.LoadedFocusColor = {
	r = 0.55,
	g = 1,
	b = 0.55
}

CoD.ModsMenu.SplitNames = function ( text )
	local names = {}
	if text ~= nil and text ~= "" then
		for name in string.gmatch( text, "[^;]+" ) do
			table.insert( names, name )
		end
	end
	return names
end

CoD.ModsMenu.GetInstalledMods = function ()
	if ReduxGetMods == nil then
		return {}
	end
	return CoD.ModsMenu.SplitNames( ReduxGetMods() )
end

CoD.ModsMenu.GetActiveMod = function ()
	if ReduxGetActiveMod == nil then
		return ""
	end
	return ReduxGetActiveMod()
end

CoD.ModsMenu.SplitInfo = function ( text )
	local fields = {}
	local start = 1
	while true do
		local separator = string.find( text, CoD.ModsMenu.InfoSeparator, start, true )
		if separator == nil then
			table.insert( fields, string.sub( text, start ) )
			return fields
		end
		table.insert( fields, string.sub( text, start, separator - 1 ) )
		start = separator + 1
	end
end

CoD.ModsMenu.StripInlineMarkdown = function ( text )
	text = string.gsub( text, "!?%[([^%]]*)%]%([^%)]*%)", "%1" )
	text = string.gsub( text, "%[([^%]]*)%]", "%1" )
	text = string.gsub( text, "%*%*(.-)%*%*", "%1" )
	text = string.gsub( text, "__(.-)__", "%1" )
	text = string.gsub( text, "%*(.-)%*", "%1" )
	text = string.gsub( text, "`", "" )
	return text
end

CoD.ModsMenu.ParseChangelog = function ( text )
	local items = {}
	local inComment = false
	for rawLine in string.gmatch( text .. "\n", "([^\n]*)\n" ) do
		local indent = string.match( rawLine, "^( *)" )
		local line = string.match( rawLine, "^%s*(.-)%s*$" )
		if inComment then
			if string.find( line, "-->", 1, true ) then
				inComment = false
			end
		elseif string.sub( line, 1, 4 ) == "<!--" then
			inComment = string.find( line, "-->", 5, true ) == nil
		elseif line ~= "" and not string.match( line, "^[%-=_%*]+$" ) then
			local heading = string.match( line, "^#+%s*(.-)%s*#*$" )
			local bullet = string.match( line, "^[%-%*%+]%s+(.*)$" )
			local numberLabel, numbered = string.match( line, "^(%d+[%.%)])%s+(.*)$" )
			if heading ~= nil then
				if string.lower( heading ) ~= "changelog" then
					table.insert( items, {
						heading = true,
						text = CoD.ModsMenu.StripInlineMarkdown( heading )
					} )
				end
			elseif bullet ~= nil or numbered ~= nil then
				local depth = string.rep( "  ", math.floor( string.len( indent ) / 2 ) )
				local prefix = bullet ~= nil and "- " or numberLabel .. " "
				table.insert( items, {
					prefix = depth .. prefix,
					text = CoD.ModsMenu.StripInlineMarkdown( bullet or numbered )
				} )
			else
				table.insert( items, {
					prefix = "",
					text = CoD.ModsMenu.StripInlineMarkdown( line )
				} )
			end
		end
	end
	return items
end

CoD.ModsMenu.GetModInfo = function ( folder )
	local info = {
		name = folder,
		version = "",
		description = "",
		changelog = ""
	}
	if folder == "" or ReduxGetModInfo == nil then
		return info
	end
	local fields = CoD.ModsMenu.SplitInfo( ReduxGetModInfo( folder ) )
	if #fields >= 3 then
		info.name = fields[1]
		info.version = fields[2]
		info.description = fields[3]
		info.changelog = fields[4] or ""
	end
	if info.name == "" then
		info.name = folder
	end
	return info
end

CoD.ModsMenu.DisplayName = function ( folder )
	if folder == "" then
		return "NONE"
	end
	return UIExpression.ToUpper( nil, CoD.ModsMenu.GetModInfo( folder ).name )
end

CoD.ModsMenu.SetPreview = function ( folder )
	if ReduxSetModPreview ~= nil then
		ReduxSetModPreview( folder )
	end
end

CoD.ModsMenu.DetailWidth = function ()
	local menuWidth = CoD.Menu.Width or CoD.ModsMenu.DefaultMenuWidth
	return menuWidth - CoD.ModsMenu.ListWidth - CoD.ModsMenu.PanelSpacing
end

CoD.ModsMenu.MeasureText = function ( text, fontName )
	local textSize = CoD.textSize[fontName]
	local textLeft, textTop, textRight, textBottom = GetTextDimensions( text, CoD.fonts[fontName], textSize )
	if type( textLeft ) == "table" then
		return textLeft[3] - textLeft[1]
	elseif type( textLeft ) == "number" and type( textRight ) == "number" then
		return textRight - textLeft
	end
	return string.len( text ) * textSize * 0.5
end

CoD.ModsMenu.AddWrappedLines = function ( entries, text, fontName, prefix, alpha, gap, width )
	width = width or CoD.ModsMenu.DetailWidth()
	local continuation = string.rep( " ", string.len( prefix ) )
	local line = ""
	local linePrefix = prefix
	local function flush ()
		table.insert( entries, {
			text = linePrefix .. line,
			font = fontName,
			alpha = alpha,
			gap = gap
		} )
		gap = 0
		line = ""
		linePrefix = continuation
	end
	for word in string.gmatch( text, "%S+" ) do
		local candidate = line == "" and word or line .. " " .. word
		if line ~= "" and CoD.ModsMenu.MeasureText( linePrefix .. candidate, fontName ) > width then
			flush()
			line = word
		else
			line = candidate
		end
	end
	if line ~= "" then
		flush()
	end
end

CoD.ModsMenu.BuildChangelogEntries = function ( info )
	local entries = {}
	local width = CoD.ModsMenu.DetailWidth() - CoD.ModsMenu.ScrollbarWidth - CoD.ModsMenu.ScrollbarGap
	for index, item in ipairs( CoD.ModsMenu.ParseChangelog( info.changelog ) ) do
		local gap = 0
		if item.heading and index > 1 then
			gap = CoD.ModsMenu.ChangelogHeadingGap
		end
		if item.heading then
			CoD.ModsMenu.AddWrappedLines( entries, item.text, CoD.ModsMenu.ChangelogHeadingFont, "", 1, gap, width )
		else
			CoD.ModsMenu.AddWrappedLines( entries, item.text, CoD.ModsMenu.ChangelogFont, item.prefix, 0.85, gap, width )
		end
	end
	local top = 0
	for index, entry in ipairs( entries ) do
		top = top + entry.gap
		entry.top = top
		entry.height = CoD.textSize[entry.font]
		top = top + entry.height + CoD.ModsMenu.DetailLineSpacing
	end
	local height = 0
	if #entries > 0 then
		height = entries[#entries].top + entries[#entries].height
	end
	return entries, height
end

CoD.ModsMenu.ApplyText = function ( element, entry, top )
	element:setTopBottom( true, false, top, top + entry.height )
	element:setFont( CoD.fonts[entry.font] )
	element:setAlpha( entry.alpha )
	element:setText( entry.text )
end

CoD.ModsMenu.SetDescription = function ( menu, entries )
	local count = #menu.descriptionTexts
	local top = 0
	for index, element in ipairs( menu.descriptionTexts ) do
		local entry = entries[index]
		if entry ~= nil and index == count and #entries > count then
			entry = {
				text = "...",
				font = entry.font,
				alpha = entry.alpha
			}
		end
		if entry == nil then
			element:setText( "" )
		else
			entry.height = CoD.textSize[entry.font]
			CoD.ModsMenu.ApplyText( element, entry, top )
			top = top + entry.height + CoD.ModsMenu.DetailLineSpacing
		end
	end
	return top
end

CoD.ModsMenu.FirstVisibleChangelogEntry = function ( entries, scroll )
	local low = 1
	local high = #entries
	while low < high do
		local middle = math.floor( (low + high) / 2 )
		if entries[middle].top + entries[middle].height <= scroll then
			low = middle + 1
		else
			high = middle
		end
	end
	return low
end

CoD.ModsMenu.RefreshChangelog = function ( menu )
	local entries = menu.changelogEntries
	local first = CoD.ModsMenu.FirstVisibleChangelogEntry( entries, menu.changelogScroll )
	for index, element in ipairs( menu.changelogTexts ) do
		local entry = entries[first + index - 1]
		if entry == nil then
			element:setText( "" )
		else
			CoD.ModsMenu.ApplyText( element, entry, entry.top - menu.changelogScroll )
		end
	end
	CoD.ModsMenu.UpdateScrollbar( menu )
end

CoD.ModsMenu.MaxChangelogScroll = function ( menu )
	local entries = menu.changelogEntries
	if #entries == 0 then
		return 0
	elseif menu.changelogViewHeight == nil then
		return entries[#entries].top
	end
	return math.max( 0, menu.changelogHeight - menu.changelogViewHeight )
end

CoD.ModsMenu.UpdateScrollbar = function ( menu )
	local viewHeight = menu.changelogViewHeight
	local maxScroll = CoD.ModsMenu.MaxChangelogScroll( menu )
	if viewHeight == nil or viewHeight <= 0 or maxScroll <= 0 then
		menu.scrollbarTrack:setAlpha( 0 )
		menu.scrollbarThumb:setAlpha( 0 )
		return
	end
	local thumbHeight = math.max( CoD.ModsMenu.ScrollbarMinThumb, viewHeight * viewHeight / menu.changelogHeight )
	thumbHeight = math.min( thumbHeight, viewHeight )
	local thumbTop = (viewHeight - thumbHeight) * menu.changelogScroll / maxScroll
	menu.scrollbarThumb:setTopBottom( true, false, thumbTop, thumbTop + thumbHeight )
	menu.scrollbarTrack:setAlpha( 0.2 )
	menu.scrollbarThumb:setAlpha( 0.8 )
end

CoD.ModsMenu.ScrollChangelog = function ( menu, direction )
	local entries = menu.changelogEntries
	if entries == nil or #entries == 0 then
		return false
	end
	local maxScroll = CoD.ModsMenu.MaxChangelogScroll( menu )
	local scroll = menu.changelogScroll + direction * CoD.ModsMenu.ScrollStep
	if scroll < 0 then
		scroll = 0
	elseif scroll > maxScroll then
		scroll = maxScroll
	end
	if scroll ~= menu.changelogScroll then
		menu.changelogScroll = scroll
		CoD.ModsMenu.RefreshChangelog( menu )
	end
	return true
end

CoD.ModsMenu.ShowDetails = function ( menu, button )
	if button == nil or button.modInfo == nil then
		return
	end
	local info = button.modInfo
	if button.descriptionEntries == nil then
		local description = info.description
		if button.modName == "" then
			description = "Play without a mod."
		elseif description == "" then
			description = "No description."
		end
		button.descriptionEntries = {}
		CoD.ModsMenu.AddWrappedLines( button.descriptionEntries, description, CoD.ModsMenu.DescriptionFont, "", 1, 0 )
		button.changelogEntries, button.changelogHeight = CoD.ModsMenu.BuildChangelogEntries( info )
	end
	if button.modName == "" then
		menu.versionText:setText( "" )
	elseif info.version ~= "" then
		menu.versionText:setText( "VERSION " .. info.version )
	else
		menu.versionText:setText( "VERSION UNKNOWN" )
	end

	local top = CoD.ModsMenu.SetDescription( menu, button.descriptionEntries )
	menu.changelogEntries = button.changelogEntries
	menu.changelogHeight = button.changelogHeight
	menu.changelogScroll = 0
	if #menu.changelogEntries == 0 then
		menu.changelogHeader:setText( "" )
	else
		top = top + CoD.ModsMenu.ChangelogGap
		local headerSize = CoD.textSize[CoD.ModsMenu.VersionFont]
		menu.changelogHeader:setTopBottom( true, false, top, top + headerSize )
		menu.changelogHeader:setText( "CHANGELOG" )
		top = top + headerSize + CoD.ModsMenu.ChangelogHeadingGap
	end
	menu.changelogView:setTopBottom( true, true, top, 0 )
	menu.changelogViewHeight = nil
	if type( menu.height ) == "number" then
		menu.changelogViewHeight = menu.height - menu.detailsTop - top
	end
	CoD.ModsMenu.RefreshChangelog( menu )
	CoD.ModsMenu.SetPreview( button.modName )
end

CoD.ModsMenu.WheelDirection = function ( event )
	if event.qualifier ~= "mwheel" then
		return 0
	elseif event.button == "up" then
		return -1
	elseif event.button == "down" then
		return 1
	end
	return 0
end

CoD.ModsMenu.HandleButton = function ( menu, event )
	if menu.m_inputDisabled then
		return
	end
	local wheel = CoD.ModsMenu.WheelDirection( event )
	if wheel ~= 0 then
		if event.down == true then
			CoD.ModsMenu.ScrollChangelog( menu, wheel )
		end
		return true
	end
	return LUI.UIElement.handleGamepadButton( menu, event )
end

CoD.ModsMenu.SetLoadedColor = function ( button )
	local color = CoD.ModsMenu.LoadedColor
	local focusColor = CoD.ModsMenu.LoadedFocusColor
	button.label:registerAnimationState( "default", {
		red = color.r,
		green = color.g,
		blue = color.b,
		alpha = 1
	} )
	button.label:registerAnimationState( "button_over", {
		red = focusColor.r,
		green = focusColor.g,
		blue = focusColor.b,
		alpha = 1
	} )
	button.label:animateToState( "default" )
end

CoD.ModsMenu.UpdateStatus = function ( menu )
	menu.statusText:setText( "LOADED: " .. CoD.ModsMenu.DisplayName( CoD.ModsMenu.GetActiveMod() ) )
end

CoD.ModsMenu.ModSelected = function ( menu, event )
	if menu.restarting then
		return
	end
	local name = event.button.modName
	Engine.SetDvar( CoD.ModsMenu.SelectedDvar, name )
	if name == CoD.ModsMenu.GetActiveMod() or ReduxRestartGame == nil then
		return
	end
	CoD.ModsMenu.SetPreview( "" )
	if ReduxRestartGame() == "1" then
		menu.restarting = true
		menu.statusText:setText( "RESTARTING TO LOAD " .. CoD.ModsMenu.DisplayName( name ) .. "..." )
	else
		menu.statusText:setText( "COULD NOT RESTART AUTOMATICALLY - RESTART THE GAME TO LOAD " .. CoD.ModsMenu.DisplayName( name ) )
	end
end

CoD.ModsMenu.NewText = function ( top, fontName )
	local text = LUI.UIText.new()
	text:setLeftRight( true, true, 0, 0 )
	text:setTopBottom( true, false, top, top + CoD.textSize[fontName] )
	text:setFont( CoD.fonts[fontName] )
	text:setAlignment( LUI.Alignment.Left )
	return text
end

LUI.createMenu.ModsMenu = function ( controller )
	local self = CoD.Menu.New( "ModsMenu" )
	self:addTitle( "MODS", LUI.Alignment.Center )
	self:setPreviousMenu( "CampaignMenu" )
	self:addSelectButton()
	self:addBackButton()
	self:registerEventHandler( "mod_selected", CoD.ModsMenu.ModSelected )

	local baseClose = self.close
	self.close = function ( menu )
		CoD.ModsMenu.SetPreview( "" )
		baseClose( menu )
	end

	local top = CoD.Menu.TitleHeight + 20
	self.statusText = LUI.UIText.new()
	self.statusText:setLeftRight( true, true, 0, 0 )
	self.statusText:setTopBottom( true, false, top, top + CoD.textSize.Default )
	self.statusText:setFont( CoD.fonts.Default )
	self.statusText:setAlignment( LUI.Alignment.Center )
	self:addElement( self.statusText )
	top = top + CoD.textSize.Default + 30

	local names = CoD.ModsMenu.GetInstalledMods()
	if #names == 0 then
		local emptyText = LUI.UIText.new()
		emptyText:setLeftRight( true, true, 0, 0 )
		emptyText:setTopBottom( true, false, top, top + CoD.textSize.Default )
		emptyText:setFont( CoD.fonts.Default )
		emptyText:setAlignment( LUI.Alignment.Center )
		emptyText:setAlpha( 0.7 )
		emptyText:setText( "NO MODS FOUND. PUT MODS IN THE GAME FOLDER UNDER MODS\\<NAME>\\" )
		self:addElement( emptyText )
		top = top + CoD.textSize.Default + 30
	end
	table.insert( names, 1, "" )

	local panel = LUI.UIElement.new()
	panel:setLeftRight( true, true, CoD.ModsMenu.ListWidth + CoD.ModsMenu.PanelSpacing, 0 )
	panel:setTopBottom( true, true, top, 0 )
	self:addElement( panel )

	local preview = LUI.UIImage.new()
	preview:setLeftRight( true, false, 0, CoD.ModsMenu.PreviewWidth )
	preview:setTopBottom( true, false, 0, CoD.ModsMenu.PreviewHeight )
	preview:setImage( RegisterMaterial( CoD.ModsMenu.PreviewMaterial ) )
	panel:addElement( preview )

	local panelTop = CoD.ModsMenu.PreviewHeight + 15
	self.versionText = CoD.ModsMenu.NewText( panelTop, CoD.ModsMenu.VersionFont )
	self.versionText:setAlpha( 0.7 )
	panel:addElement( self.versionText )
	panelTop = panelTop + CoD.textSize[CoD.ModsMenu.VersionFont] + 10

	local details = LUI.UIElement.new()
	details:setLeftRight( true, true, 0, 0 )
	details:setTopBottom( true, true, panelTop, 0 )
	panel:addElement( details )
	self.descriptionTexts = {}
	for index = 1, CoD.ModsMenu.MaxDescriptionLines do
		local text = CoD.ModsMenu.NewText( 0, CoD.ModsMenu.DescriptionFont )
		details:addElement( text )
		table.insert( self.descriptionTexts, text )
	end
	self.changelogHeader = CoD.ModsMenu.NewText( 0, CoD.ModsMenu.VersionFont )
	self.changelogHeader:setAlpha( 0.7 )
	details:addElement( self.changelogHeader )
	self.changelogView = LUI.UIElement.new()
	self.changelogView:setLeftRight( true, true, 0, 0 )
	self.changelogView:setTopBottom( true, true, 0, 0 )
	self.changelogView:setUseStencil( true )
	details:addElement( self.changelogView )
	self.changelogTexts = {}
	for index = 1, CoD.ModsMenu.ChangelogVisibleLines do
		local text = CoD.ModsMenu.NewText( 0, CoD.ModsMenu.ChangelogFont )
		text:setLeftRight( true, true, 0, -(CoD.ModsMenu.ScrollbarWidth + CoD.ModsMenu.ScrollbarGap) )
		self.changelogView:addElement( text )
		table.insert( self.changelogTexts, text )
	end
	self.scrollbarTrack = LUI.UIImage.new()
	self.scrollbarTrack:setLeftRight( false, true, -CoD.ModsMenu.ScrollbarWidth, 0 )
	self.scrollbarTrack:setTopBottom( true, true, 0, 0 )
	self.scrollbarTrack:setRGB( 1, 1, 1 )
	self.scrollbarTrack:setAlpha( 0 )
	self.changelogView:addElement( self.scrollbarTrack )
	self.scrollbarThumb = LUI.UIImage.new()
	self.scrollbarThumb:setLeftRight( false, true, -CoD.ModsMenu.ScrollbarWidth, 0 )
	self.scrollbarThumb:setTopBottom( true, false, 0, 0 )
	self.scrollbarThumb:setRGB( 1, 1, 1 )
	self.scrollbarThumb:setAlpha( 0 )
	self.changelogView:addElement( self.scrollbarThumb )
	self.detailsTop = top + panelTop
	self.changelogEntries = {}
	self.changelogHeight = 0
	self.changelogScroll = 0
	self:registerEventHandler( "gamepad_button", CoD.ModsMenu.HandleButton )

	local buttonList = CoD.ButtonList.new()
	buttonList.updateHintText = function ( list, button )
		CoD.ModsMenu.ShowDetails( self, button )
	end
	buttonList:setLeftRight( true, false, 0, CoD.ModsMenu.ListWidth )
	buttonList:setTopBottom( true, true, top, 0 )
	self:addElement( buttonList )

	local active = CoD.ModsMenu.GetActiveMod()
	local focusButton = nil
	self.modButtons = {}
	for index, name in ipairs( names ) do
		local info = CoD.ModsMenu.GetModInfo( name )
		local button = buttonList:addButton( CoD.ModsMenu.DisplayName( name ) )
		button.modName = name
		button.modInfo = info
		button:setActionEventName( "mod_selected" )
		if name == active then
			CoD.ModsMenu.SetLoadedColor( button )
			focusButton = button
		end
		table.insert( self.modButtons, button )
	end

	CoD.ModsMenu.UpdateStatus( self )
	focusButton = focusButton or self.modButtons[1]
	focusButton:processEvent( {
		name = "gain_focus"
	} )
	return self
end
