local __ORIG = "\27\76\74\132\24\114\0\2\6\0\5\0\12\12\6\3\55\2\0\0\60\2\1\2\60\2\2\2\60\2\3\2\18\4\0\0\18\5\1\0\69\2\3\1\18\4\0\0\60\2\4\0\18\5\1\0\69\2\3\1\78\0\1\0\21\83\101\116\117\112\70\80\83\67\111\117\110\116\101\114\10\105\110\105\116\11\115\117\112\101\114\18\85\73\70\80\83\67\111\117\110\116\101\114\9\76\85\73\1\1\1\1\1\1\1\2\2\2\2\3\146\1\3\0\4\0\8\0\16\16\0\11\55\0\0\0\55\1\0\0\60\1\2\1\55\3\0\0\60\3\3\3\69\1\2\2\64\1\1\0\55\0\0\0\60\0\1\0\52\1\5\0\64\1\4\0\55\0\0\0\60\0\1\0\39\1\7\0\64\1\6\0\78\0\1\0\19\76\85\73\70\80\83\67\111\117\110\116\101\114\8\105\100\0\10\105\110\105\116\15\85\73\69\108\101\109\101\110\116\11\67\108\97\115\115\18\85\73\70\80\83\67\111\117\110\116\101\114\9\76\85\73\3\3\3\3\3\3\3\6\6\9\6\11\11\11\11\11\0"
local __ARGS = {...}

requireUnlessHotload(#"6b0416d7c0362d7a")

do
-- redux LUI override: Multiplayer private match without console commands, from the lobby's Find a Match button
-- (now Private Match), and menu colors themed from one main color (redux\theme.txt). Saturn loads this file
-- in place of ui/LUIFPSCounter.lua; the original module still runs at the end (__ORIG is its bytecode).
-- Names in this LUI are 64-bit hashes. H(hex) builds the hash value for a hex string. Menu names hash as FNV-1a 64 of
-- the lowercased name (checked against ZMPublicLobby 5581b8d8a3324627, ZMModes, ZMModeMaps and ZMMainMenu).

local function uleb(n) local t = {} repeat local b = n % 128; n = math.floor(n / 128); if n > 0 then b = b + 128 end; t[#t+1] = string.char(b) until n == 0; return table.concat(t) end
local HC = {}
-- the hash constant as a value, from a one-constant LuaJIT chunk (kind 0 = name hash, 1 = dvar hash)
local function H(hex, kind)
  kind = kind or 0
  local ck = hex .. ":" .. kind
  if HC[ck] then return HC[ck] end
  local h = hex:gsub("^0*", ""); h = string.rep("0", 16 - #h) .. h
  local b8 = {}
  for i = 8, 1, -1 do b8[#b8+1] = string.char(tonumber(h:sub(i*2-1, i*2), 16)) end
  local kgc = string.char(4, kind) .. table.concat(b8)
  local bc = string.char(0x28, 0, 0, 0) .. string.char(0x4d, 0, 2, 0)
  local body = string.char(0, 0, 2, 0) .. uleb(1) .. uleb(0) .. uleb(2) .. bc .. kgc
  local chunk = string.char(27) .. "LJ" .. string.char(0x84) .. uleb(0x1a) .. uleb(#body) .. body .. string.char(0)
  local f = assert(load(chunk))
  HC[ck] = f()
  return HC[ck]
end

local origRequire = rawget(_G, "requirexhash")
local EXEC = "eb81a5136c5503e4"   -- Engine[EXEC](command, controller): runs a console command
local DV_SET = "1e3cb005036e0c0f" -- Dvar[DV_SET](dvar hash, value)
local DV_LOG = "7787502e30d2f730" -- redux_lua_log, registered by the proxy (lua_log.cpp)
local CTRL = 0

-- Log lines go to the proxy through the redux_lua_log dvar (newest first, "seq\ttext"), which it copies into
-- cod25\redux\proxy.log. Lines logged before the proxy registers the dvar go out with the next line, up to 10.
local L
do
  local queue, seq = {}, 0
  L = function(s)
    seq = seq + 1
    table.insert(queue, 1, seq .. "\t" .. tostring(s):gsub("[\t\n\r]", " "):sub(1, 180))
    if #queue > 10 then queue[11] = nil end
    pcall(function() Dvar[H(DV_SET)](H(DV_LOG, 1), table.concat(queue, "\n")) end)
  end
end

-- Errors: fn run so an error in it is logged with its traceback, then raised again as it was (the game still sees it).
local function logged(name, fn)
  return function(...)
    local tb
    local res = { xpcall(fn, function(e)
      local dbg = rawget(_G, "debug")
      tb = type(dbg) == "table" and type(dbg.traceback) == "function" and dbg.traceback() or nil
      return e
    end, ...) }
    if res[1] then return unpack(res, 2) end
    L("LUI error in " .. name .. ": " .. tostring(res[2]))
    if tb then
      local n = 0
      for line in tostring(tb):gmatch("[^\n]+") do
        n = n + 1
        if n > 1 and n <= 9 then L("  " .. line) end
      end
    end
    error(res[2], 0)
  end
end

local function exec(cmd)
  L("exec " .. cmd)
  local ok, e = pcall(function() Engine[H(EXEC)](cmd, CTRL) end)
  if not ok then L("exec err " .. tostring(e)) end
end

-- Menu theme: every menu color is built from one main color. Colors are 0xRRGGBB numbers in COLORS (ui module
-- 2d15ecd9a1b1afac, written only there), and every SWATCHES entry is copied from COLORS when the swatch loaders run
-- (again on each project or game mode switch), so recoloring COLORS and the swatches already built covers them all.
-- The game's accent orange (ACCENT) becomes the main color exactly; every other color with a hue keeps its distance in
-- hue from the accent squeezed into +-25 degrees around the main hue, its saturation scaled by the main color's, and
-- its lightness moved so black and white stay; greys stay. The main color is the dvar redux_theme_color (six hex
-- digits), which the proxy keeps in cod25\redux\theme.txt.
local ACCENT = 0xf96800
local DEFAULT_THEME = "f968ff"
local DV_GET_STRING = "254084d7ca2317bb" -- Dvar[DV_GET_STRING](dvar hash) -> string
local DV_THEME = "c314242e69fdd8e6"      -- redux_theme_color, registered by the proxy (lua_log.cpp)

local function hsl(v)
  local r, g, b = math.floor(v / 65536) % 256 / 255, math.floor(v / 256) % 256 / 255, v % 256 / 255
  local mx, mn = math.max(r, g, b), math.min(r, g, b)
  local d, l = mx - mn, (mx + mn) / 2
  if d == 0 then return 0, 0, l, d end
  local s = l > 0.5 and d / (2 - mx - mn) or d / (mx + mn)
  local h
  if mx == r then h = ((g - b) / d) % 6 elseif mx == g then h = (b - r) / d + 2 else h = (r - g) / d + 4 end
  return h * 60, s, l, d
end
local function hue2rgb(p, q, t)
  t = t % 1
  if t < 1/6 then return p + (q - p) * 6 * t end
  if t < 1/2 then return q end
  if t < 2/3 then return p + (q - p) * (2/3 - t) * 6 end
  return p
end
local function rgb(h, s, l)
  local q = l < 0.5 and l * (1 + s) or l + s - l * s
  local p = 2 * l - q
  h = h / 360
  local function c(x) return math.floor(math.min(1, math.max(0, x)) * 255 + 0.5) end
  return c(hue2rgb(p, q, h + 1/3)) * 65536 + c(hue2rgb(p, q, h)) * 256 + c(hue2rgb(p, q, h - 1/3))
end
local AH, AS, AL = hsl(ACCENT)
-- the theme color of an original color
local function derive(v, main)
  if type(v) ~= "number" or v < 0 or v > 0xffffff or v % 1 ~= 0 then return v end
  if v == ACCENT then return main end
  local h, s, l, d = hsl(v)
  if d < 0.06 then return v end  -- grey, white or black
  local mh, ms, ml = hsl(main)
  local dh = (h - AH + 540) % 360 - 180
  l = l <= AL and l * ml / AL or ml + (l - AL) * (1 - ml) / (1 - AL)
  return rgb((mh + dh * 25 / 180) % 360, math.min(1, s * ms / AS), l)
end

local themeColor = nil  -- the main color in use, as a number
local origColors = nil  -- COLORS as the game made them
local origSwatch = setmetatable({}, { __mode = "k" })  -- swatch group -> original values
local toOrig = {}  -- theme color -> original color, for swatch groups built from the themed COLORS
local function parseHex(s)
  s = type(s) == "string" and s:match("^#?(%x%x%x%x%x%x)$")
  return s and tonumber(s, 16) or nil
end
local function savedTheme()  -- nil until the proxy has registered the dvar
  local ok, v = pcall(function() return Dvar[H(DV_GET_STRING)](H(DV_THEME, 1)) end)
  return ok and parseHex(v) or nil
end
-- Recolors COLORS and every swatch group for main color m (a number). The first call needs COLORS to exist.
local function applyTheme(m)
  local C = rawget(_G, "COLORS")
  if type(C) ~= "table" or next(C) == nil then return false end
  if not origColors then
    origColors = {}
    for k, v in pairs(C) do origColors[k] = v end
  end
  local newToOrig = {}
  local function themed(orig)
    local v = derive(orig, m)
    newToOrig[v] = newToOrig[v] or orig
    return v
  end
  local colors = 0
  for k, v in pairs(origColors) do C[k] = themed(v); colors = colors + 1 end
  local S = rawget(_G, "SWATCHES")
  local groups = 0
  if type(S) == "table" then
    for _, group in pairs(S) do
      if type(group) == "table" then
        local o = origSwatch[group]
        if not o then
          o = {}
          for k, v in pairs(group) do o[k] = toOrig[v] or v end
          origSwatch[group] = o
        end
        for k, v in pairs(o) do group[k] = themed(v) end
        groups = groups + 1
      end
    end
  end
  toOrig = newToOrig
  themeColor = m
  L(string.format("theme #%06x: %d colors, %d swatch groups", m, colors, groups))
  return true
end
-- Run on every module load: themes COLORS as soon as it exists, with the default until the proxy's dvar (registered
-- from another thread, maybe after the LUI starts) has the saved color.
local themeSaved = false
local function themeOnLoad()
  if themeSaved and themeColor then return end
  local saved = savedTheme()
  local want = saved or themeColor or parseHex(DEFAULT_THEME)
  if want ~= themeColor and not applyTheme(want) then return end
  if saved then themeSaved = true end
end

-- All four are in the game's lobby-state menu table (exe 0xd6e5df0).
local MENUS = {
  mainmenu = "e51957c821558aef",
  mpmainmenu = "5bf324ba3f71422a",
  mppubliclobby = "281965782fc8ab1f",
  privatematchlobby = "e23b61144b840fc3",
}
-- the known menu a hash (or a list of them, as navigation passes) refers to
local function menuIn(s)
  local lower = s:lower()
  for name, hex in pairs(MENUS) do
    if lower == name or s:find(hex, 1, true) then return name end
  end
end
local function describe(v)
  if type(v) ~= "table" then return tostring(v) end
  local parts = {}
  for _, x in ipairs(v) do parts[#parts+1] = tostring(x) end
  return table.concat(parts, " ")
end

-- The command order that reaches a working private match lobby offline: create the private party and open the
-- lobby; once the lobby is built, create the party again and start it with Saturn's patched xstartlobby.
local pmPending = false
local function privateMatch(c)
  if type(c) == "number" then CTRL = c end
  L("private match: opening the lobby")
  pmPending = true
  exec("xstartprivateparty;luiOpenMenu privatematchlobby")
end
local function lobbyBuilt()
  if not pmPending then return end
  pmPending = false
  L("private match: starting the lobby")
  exec("xstartprivateparty;xstartlobby_patched")
end

-- The Find a Match button on the MP lobby's play tab becomes a Private Match button. The tab is LobbyPlayTab
-- (ui/generated/widgets/frontend/lobby/sat/LobbyPlayTab.lua, type fa33f32901703730); it builds the button
-- (FindAMatchButton, 7440db132e41f482), whose big label (39f7fcec8fcb623d) is bound to a data source. The label is
-- pinned and the button's button_action (e7eefe998522ec88, the press) starts the private match. The tab's own
-- handler on the button is gain_focus (b0a3c7cac3e03af5, the lobby focuses the button as it opens) and stays.
local LOBBY_PLAY_TAB = "fa33f32901703730"
local lastFire = -1
local function firePrivateMatch(c)
  local clk = (type(os) == "table" and os.clock) and os.clock() or nil
  if clk then if clk - lastFire < 0.4 then return end; lastFire = clk end
  privateMatch(c)
end
local function convertFindAMatch(tab, c)
  local btn = tab[H("7440db132e41f482")]
  if not btn then L("find a match button not found on the play tab"); return end
  -- the big label, and the connection status after "CONNECTION ::" (8955e7c00d5b5a70, bound to the online status)
  for key, text in pairs({ ["39f7fcec8fcb623d"] = "Private Match", ["8955e7c00d5b5a70"] = "Redux" }) do
    local label = btn[H(key)]
    if label then
      label:setText(text)
      label.setText = function() end
    end
  end
  btn:replaceEventHandler(H("e7eefe998522ec88"), function()
    L("private match button pressed")
    firePrivateMatch(c)
    return true
  end)
  L("find a match button is now private match")
end

-- The Daily Challenges panel on the play tab (ChallengePlaylistContainer, ee20bb189595aaaf, with its Next and All
-- Challenges buttons) is hidden; its show/hide and alpha are pinned so the tab's animations can't bring it back.
local function hideDailyChallenges(tab)
  local panel = tab[H("ee20bb189595aaaf")]
  if not panel then return end
  panel:SetAlpha(0, 0)
  panel:SetVisible(false)
  panel.SetAlpha = function() end
  panel.SetVisible = function() end
  L("daily challenges hidden")
end

-- Offline the frontend never creates the party, so the party list stays empty (0/32), as the Zombies override found.
-- It is created once, on the way into MPMainMenu (in the frontend), unless there is one already: the LUI starts over
-- after a match with the private match's party still up, and creating it again then looped the way into MPMainMenu
-- (LUI restarting each time, 2026-10-29). Lobby f63537242f1d48ff is "in a party" (HQMainMenu checks it the same way
-- before its own xstartprivateparty).
local partyStarted = false
local function ensureParty(c)
  if partyStarted then return end
  local ok, frontend = pcall(function() return Engine[H("112586a3f4fb490e")]() end)
  if not (ok and frontend) then return end
  partyStarted = true
  local okParty, inParty = pcall(function() return Lobby[H("f63537242f1d48ff")]() end)
  if okParty and inParty then
    L("party: already in a party, not created again")
    return
  end
  if type(c) == "number" then CTRL = c end
  L("party: creating the private party for the MP lobby")
  exec("xstartprivateparty")
end

-- Navigation: logs where the menus go, and sends the stock way into the private match lobby through privateMatch().
local navWrapped = false
local function wrapNav()
  if navWrapped then return end
  local MN = rawget(_G, "MenuNavigator")
  if type(MN) ~= "table" or type(MN.QueueURIXHash) ~= "function" then return end
  navWrapped = true
  local orig = MN.QueueURIXHash
  MN.QueueURIXHash = function(uri, ctrl, ...)
    local desc = describe(uri)
    local menu = menuIn(desc)
    L("nav " .. (menu or desc))
    if menu == "mpmainmenu" then pcall(ensureParty, ctrl) end
    if menu == "privatematchlobby" and not pmPending then
      local ok, e = pcall(privateMatch, ctrl)
      if ok then return end
      L("private match err " .. tostring(e))
    end
    return orig(uri, ctrl, ...)
  end
  L("MenuNavigator.QueueURIXHash wrapped")
  if type(MN.Frame) == "function" then MN.Frame = logged("MenuNavigator.Frame", MN.Frame) end
end

-- The root's per-frame function (LUIRoot d8d4335628b35226: events, fences, navigator, flow stack, layers, errors) with
-- its errors logged; and the engine's error message dvars (LUIRoot.HandleErrors shows d428539320f9520e for them).
local rootWrapped = false
local function wrapRoot()
  if rootWrapped then return end
  local R = type(rawget(_G, "LUI")) == "table" and LUI.UIRoot
  local k = H("d8d4335628b35226")
  if type(R) ~= "table" or type(R[k]) ~= "function" then return end
  rootWrapped = true
  R[k] = logged("LUI.UIRoot frame", R[k])
  L("LUI.UIRoot frame wrapped")
end
local function errorDvars()
  for _, hex in ipairs({ "4ceef44e99c361e4", "4c7fd770960649e9" }) do
    local ok, v = pcall(function() return Dvar[H(DV_GET_STRING)](H(hex, 1)) end)
    if ok and type(v) == "string" and #v > 0 then L("error dvar " .. hex .. " = " .. v) end
  end
end

-- Menu builds: turns Find a Match into Private Match on the play tab and finishes the private match once its lobby
-- is built.
local buildWrapped = false
local function wrapBuild()
  if buildWrapped then return end
  local MB = rawget(_G, "MenuBuilder")
  if type(MB) ~= "table" or type(MB.BuildRegisteredType) ~= "function" then return end
  buildWrapped = true
  local orig = MB.BuildRegisteredType
  MB.BuildRegisteredType = function(t, data, ...)
    local m = logged("build " .. tostring(t), orig)(t, data, ...)
    local name = tostring(t)
    if m and name:find(LOBBY_PLAY_TAB, 1, true) then
      local ok, e = pcall(convertFindAMatch, m, (data and data.controllerIndex) or CTRL)
      if not ok then L("find a match err " .. tostring(e)) end
      ok, e = pcall(hideDailyChallenges, m)
      if not ok then L("daily challenges err " .. tostring(e)) end
    end
    local menu = menuIn(name)
    if menu then
      L("built " .. menu)
      if menu == "privatematchlobby" then
        lobbyBuilt()
      end
    end
    return m
  end
  L("MenuBuilder.BuildRegisteredType wrapped")
end

-- Popups: the ones that report an online service failing, or wait on one (offline they never finish), are not opened;
-- each is logged as blocked. Popups about local problems (corrupt save or profile, fastfile and weapon data loading,
-- multiple logins) still show. Every other popup is logged (menu, title, message) with what asked for it.
local BLOCKED_POPUPS = {
  -- onlineServices fence: connection error, cancelled, connecting, queue, ban
  d40b09256c13b765 = true, ["92364524a5044a80"] = true, ["7393d5e5815e0f64"] = true, ["2a7f3f3394f3f341"] = true,
  d1dae1e013c583fb = true,
  -- signIn fence: queue, error
  ["613b4aadc5be12f0"] = true, ["76eff382cdf59539"] = true,
  -- onlineData fence: getting data, its error, cancelled
  ["4052cad6aac3d09b"] = true, ["2762e0862e78a4ba"] = true, ["4e98df42582c22e7"] = true,
  -- playlists fence: updating, error ("Failed to login to online services")
  ["0f17c3834754c48c"] = true, ["327edb9a3af22948"] = true,
  -- patch fence: error, cancelled
  ["395c42beede2bb8f"] = true, ["937dba94d27bba0e"] = true,
  -- waiting on platform services, ownership status, attestation, online subscription info
  ["798c62bdec49a2f2"] = true, fda9492925eb5937 = true, ["9c2679d5e833a6ac"] = true, deee336931f720e0 = true,
  -- missing online privilege, no online subscription, Game Pass trial subscription error
  ["4640d23e121a484c"] = true, ffc29b09ff55bd9d = true, fa7d518f74585d33 = true,
  -- deferred (per menu) online fences: in progress, failed
  ["3e0695e736007003"] = true, ["31124481640d25e0"] = true,
  -- web view "service unreachable", logon interruption screen
  ["00f0362de4c9928c"] = true, ["10c56a42ff6bd564"] = true,
}
local popupWrapped = false
local function wrapPopup()
  if popupWrapped then return end
  local FM = type(rawget(_G, "LUI")) == "table" and LUI.FlowManager
  if type(FM) ~= "table" or type(FM.RequestPopupMenu) ~= "function" then return end
  popupWrapped = true
  local orig = FM.RequestPopupMenu
  FM.RequestPopupMenu = function(a1, menu, a3, a4, a5, data, ...)
    local id = tostring(menu):match("(%x%x%x%x%x%x%x%x%x%x%x%x%x%x%x%x)$")
    if id and BLOCKED_POPUPS[id] then
      L("popup " .. id .. " blocked (online service)")
      return
    end
    pcall(function()
      local d = type(data) == "table" and data or {}
      L("popup " .. tostring(menu) .. " title=" .. tostring(d.title) .. " message=" .. tostring(d.message))
      local dbg = rawget(_G, "debug")
      local tb = type(dbg) == "table" and type(dbg.traceback) == "function" and dbg.traceback() or nil
      if tb then
        local n = 0
        for line in tostring(tb):gmatch("[^\n]+") do
          n = n + 1
          if n > 1 and n <= 7 then L("  " .. line) end
        end
      else
        L("  (no debug.traceback)")
      end
    end)
    return orig(a1, menu, a3, a4, a5, data, ...)
  end
  L("LUI.FlowManager.RequestPopupMenu wrapped")
end

-- Offline: menus open with no fences, the way they do under Saturn (a Saturn run logs "fences 0" for every menu and
-- never starts the online login). Each fence group is created from an empty list, so no fence is instantiated and
-- none of their init / Start code runs: those start the online login and the online data requests, which offline
-- end in "Failed to login to online services" (playlists, 2026-10-26) or, with only their results forced to pass,
-- a crash once the MP main menu loads. Left alone while Saturn's DLL is in (it adds the CLUA library).
local offlineDone, saturnNoted = false, false
local function offlineFences()
  if offlineDone then return end
  if rawget(_G, "CLUA") ~= nil then
    if not saturnNoted then saturnNoted = true; L("offline: Saturn's CLUA is loaded, fences left alone") end
    return
  end
  local FG = type(rawget(_G, "LUI")) == "table" and LUI.FenceGroup
  if type(FG) ~= "table" or type(FG.init) ~= "function" then return end
  offlineDone = true
  local orig = FG.init
  FG.init = function(group, names, ...)
    return orig(group, {}, ...)
  end
  L("offline: menus open without fences")
end

-- OperatorData (ui module 2d95f69b272a28fa): its init only sets __ddlRoot (LOADOUT 400f712514d83ab9(controller,
-- statsGroup, playMode)) when Engine 365fdbdf098854c3(controller), "player data available", is true; otherwise the
-- object stays invalid with no __ddlRoot. After a match that check stays false offline (online the stats are fetched
-- again), the MP main menu reads an operator skin (__ddlRoot.operatorCustomization[...]) and the LUI errors and
-- restarts in a loop (2026-10-29). The init builds __ddlRoot anyway when it was left out, and the six methods that
-- read __ddlRoot.operatorCustomization return nothing while there is still none.
local OPERATOR_DDL_METHODS = { "3fdddcd9963f2abe", "567f390fc1d0e262", "9d3e682a67fe4c9f", "ea19a091cc2b2be3",
  "b205e976eeb6121c", "6c4e99745dbe96b8" }
local operatorFixed = false
local function fixOperatorData()
  if operatorFixed then return end
  local OD = rawget(_G, "OperatorData")
  local LO = rawget(_G, "LOADOUT")
  if type(OD) ~= "table" or type(OD.init) ~= "function" or type(LO) ~= "table" then return end
  operatorFixed = true
  local orig = OD.init
  local noted = false
  OD.init = function(self, ctrl, playMode, statsSource, statsGroup, ...)
    orig(self, ctrl, playMode, statsSource, statsGroup, ...)
    if self.__ddlRoot ~= nil then return end
    local ok, root = pcall(function()
      local group = statsGroup or LO[H("1f3d4120102d8bb3")]()
      return LO[H("400f712514d83ab9")](ctrl, group, playMode), group
    end)
    if ok and root ~= nil then
      self.__ddlRoot = root
      self.__isValid = true
    end
    if not noted then
      noted = true
      L("operator data: player data not available, ddl root " .. (ok and root ~= nil and "built anyway" or "still missing"))
    end
  end
  local wrapped = 0
  for _, hex in ipairs(OPERATOR_DDL_METHODS) do
    local k = H(hex)
    local m = OD[k]
    if type(m) == "function" then
      OD[k] = function(self, ...)
        if type(self) ~= "table" or self.__ddlRoot ~= nil then return m(self, ...) end
        local res = { pcall(m, self, ...) }
        if res[1] then return unpack(res, 2) end
        if tostring(res[2]):find("__ddlRoot", 1, true) then return nil end
        error(res[2], 0)
      end
      wrapped = wrapped + 1
    end
  end
  L("OperatorData.init wrapped, " .. wrapped .. " of " .. #OPERATOR_DDL_METHODS .. " ddl readers guarded")
end

-- Everything unlocked: the lock checks the menus use all answer unlocked. Items, camos, calling cards, reticles and
-- operators go through LOOT / OPERATOR (engine functions) and PROGRESSION / ITEM_UTILS (ui modules), keyed
-- IsUnlocked (13d8bd2b211db6cc) or the loot-id check 33568d3533d63f69; PROGRESSION 1d92619de07147b5 is the game's own
-- everything-unlocked mode (system link and private match), which also drops the level and challenge requirements
-- on the weapon progression and gunsmith menus. The ui modules can be loaded again, so this runs after each one.
local UNLOCKS = {
  {"LOOT", "33568d3533d63f69"}, {"LOOT", "13d8bd2b211db6cc"},
  {"OPERATOR", "13d8bd2b211db6cc"}, {"OPERATOR_SKIN", "13d8bd2b211db6cc"},
  {"PROGRESSION", "1d92619de07147b5"}, {"PROGRESSION", "13d8bd2b211db6cc"}, {"PROGRESSION", "33568d3533d63f69"},
  {"ITEM_UTILS", "33568d3533d63f69"}, {"Unlocks", "13d8bd2b211db6cc"},
  {"GLIDE", "572d7d6554d61fbc", "13d8bd2b211db6cc"}, {"GLIDE", "2b4fb68f4b98bb41", "13d8bd2b211db6cc"},
}
local function unlockedYes() return true end
local unlockSeen, unlockCount = {}, 0
local function unlockAll()
  local before = unlockCount
  for _, u in ipairs(UNLOCKS) do
    local t = rawget(_G, u[1])
    for i = 2, #u - 1 do t = type(t) == "table" and t[H(u[i])] or nil end
    local k = H(u[#u])
    if type(t) == "table" and type(t[k]) == "function" and t[k] ~= unlockedYes then
      t[k] = unlockedYes
      local name = table.concat(u, " ")
      if not unlockSeen[name] then unlockSeen[name] = true; unlockCount = unlockCount + 1 end
    end
  end
  if unlockCount ~= before then L("unlocks: " .. unlockCount .. " of " .. #UNLOCKS .. " lock checks answer unlocked") end
  local mp = type(rawget(_G, "CoD")) == "table" and CoD.MusicPack
  if type(mp) == "table" and type(mp.IsUnlocked) == "function" then mp.IsUnlocked = unlockedYes end
end

-- Custom classes in a match: private matches only listed the default classes (2026-10-29). Two LOADOUT checks (module
-- 541b1f72c4f3396a, which doesn't decompile; read from its bytecode) depend on dvars that online settings set:
--   2f17143364c12907  in game (CONDITIONS 3f4ec3ecb1cadeb4) and dvar 8d87474aa5bc482f exists and is true; without it
--                     the class list (LoadoutOverview 5fe52d063bc6f660) stays on the default classes
--   e1414693410e8151  false in game with one local player when dvar bf6de65a52a3ca21 is set; in some modes (CONDITIONS
--                     8bc62b0e988dccaf) dvar e98d8f7c25d7cb52; otherwise true. The in-match class menu
--                     (SelectLoadoutOverview 46c0077f2d237033) only fills the custom list when it's true
-- Both answer true in game here (logged once each, with the dvars). The module can be loaded again, so this runs
-- after each one. Together with b111210efdbab5ec and the CUSTOM tab's checks below, this made custom classes work in
-- private matches (confirmed 2026-10-29).
--   b111210efdbab5ec  (controller) CONDITIONS f4872c251aca36f1 and the engine's cg.player.loadoutSelect.inGameState
--                     (DataSources.inGame.MP.loadoutSelect.inGameState) is LOADOUT.IN_GAME_STATE.default; the in-match
--                     class menu (LoadoutOverview 7946dee6374d5505) then lists the defaults (0dee62e072b82fe2) instead
--                     of the classes (294fa1b3f0f5f070). It answers false in game here; the state is logged
local CUSTOM_CHECKS = { "2f17143364c12907", "e1414693410e8151" }
local DEFAULT_ONLY = "b111210efdbab5ec"
local CUSTOM_DVARS = { "8d87474aa5bc482f", "bf6de65a52a3ca21", "e98d8f7c25d7cb52" }
local customWrapped, customNoted, customSaid = {}, false, {}
local function customClassesInGame()
  local LO, C = rawget(_G, "LOADOUT"), rawget(_G, "CONDITIONS")
  if type(LO) ~= "table" or type(C) ~= "table" then return end
  local inGame = C[H("3f4ec3ecb1cadeb4")]
  local function dvars()
    local t = {}
    for _, d in ipairs(CUSTOM_DVARS) do
      local ok, v = pcall(function() return Dvar[H("c9e5be3b4bba4e0e")](H(d, 1)) end)
      t[#t+1] = d:sub(1, 6) .. "=" .. tostring(ok and v)
    end
    return table.concat(t, " ")
  end
  for _, hex in ipairs(CUSTOM_CHECKS) do
    local k = H(hex)
    local orig = LO[k]
    if type(orig) == "function" and orig ~= customWrapped[hex] then
      customWrapped[hex] = function(...)
        local ok, v = pcall(orig, ...)
        if ok and v then return v end
        local game = type(inGame) == "function" and inGame() == true
        if game and not customSaid[hex] then
          customSaid[hex] = true
          L("custom classes: LOADOUT " .. hex .. " said " .. tostring(v) .. ", answering true (" .. dvars() .. ")")
        end
        return game or (ok and v)
      end
      LO[k] = customWrapped[hex]
    end
  end
  do
    local k = H(DEFAULT_ONLY)
    local orig = LO[k]
    if type(orig) == "function" and orig ~= customWrapped[DEFAULT_ONLY] then
      local lastState = {}
      customWrapped[DEFAULT_ONLY] = function(ctrl, ...)
        local ok, v = pcall(orig, ctrl, ...)
        local game = type(inGame) == "function" and inGame() == true
        local sok, state = pcall(function()
          return DataSources.inGame.MP.loadoutSelect.inGameState:GetValue(ctrl or CTRL)
        end)
        local key = tostring(sok and state)
        if not lastState[key] then
          lastState[key] = true
          local names = {}
          pcall(function() for n, s in pairs(LO.IN_GAME_STATE) do names[#names+1] = tostring(n) .. "=" .. tostring(s) end end)
          L("custom classes: LOADOUT " .. DEFAULT_ONLY .. " said " .. tostring(ok and v) .. ", in game state " .. key ..
            " (" .. table.concat(names, " ") .. ")" .. (game and ", answering false" or ""))
        end
        if game then return false end
        if ok then return v end
        error(v, 0)
      end
      LO[k] = customWrapped[DEFAULT_ONLY]
    end
  end
  -- The CUSTOM tab (LOADOUT 28becfc53a035bba builds the tabs) is disabled unless CONDITIONS 89e27fde491beb85(ctrl),
  -- "not dvar 0aad77be9c571ca5 and not omnvar 415f12e2ec36e02e" (Game 628624def6f708c8 reads omnvars, which the match
  -- server sets), and PROGRESSION 322ae50f456140d2(ctrl), Create-a-Class unlocked, are true. Both answer true in game.
  for _, t in ipairs({ { C, "89e27fde491beb85" }, { rawget(_G, "PROGRESSION"), "322ae50f456140d2" } }) do
    local tbl, hex = t[1], t[2]
    local k = H(hex)
    local orig = type(tbl) == "table" and tbl[k]
    if type(orig) == "function" and orig ~= customWrapped[hex] then
      local noted = false
      customWrapped[hex] = function(ctrl, ...)
        local ok, v = pcall(orig, ctrl, ...)
        if ok and v then return v end
        local game = type(inGame) == "function" and inGame() == true
        if game and not noted then
          noted = true
          local dok, dv = pcall(function() return Dvar[H("c9e5be3b4bba4e0e")](H("0aad77be9c571ca5", 1)) end)
          local ook, ov = pcall(function() return Game[H("628624def6f708c8")](ctrl or CTRL, H("415f12e2ec36e02e", 5)) end)
          L("custom classes: " .. hex .. " said " .. tostring(v) .. ", answering true (dvar 0aad77=" .. tostring(dok and dv) ..
            " omnvar 415f12=" .. tostring(ook and ov or ov) .. ")")
        end
        if game then return true end
        if ok then return v end
        error(v, 0)
      end
      tbl[k] = customWrapped[hex]
    end
  end
  if not customNoted and customWrapped[CUSTOM_CHECKS[1]] then
    customNoted = true
    local names = {}
    for hex in pairs(customWrapped) do names[#names+1] = hex end
    table.sort(names)
    L("custom classes: allowed in game without the online dvars (wrapped " .. table.concat(names, " ") .. ")")
  end
end

-- MenuNavigator and MenuBuilder appear as the LUI loads its modules, so try again after each one.
local ok, err = pcall(function()
  if type(origRequire) ~= "function" then error("no requirexhash") end
  rawset(_G, "requirexhash", function(h, ...)
    pcall(wrapNav); pcall(wrapBuild); pcall(wrapPopup); pcall(wrapRoot); pcall(offlineFences); pcall(themeOnLoad)
    pcall(unlockAll); pcall(fixOperatorData); pcall(customClassesInGame)
    local r1, r2, r3 = origRequire(h, ...)
    pcall(wrapNav); pcall(wrapBuild); pcall(wrapPopup); pcall(wrapRoot); pcall(offlineFences); pcall(themeOnLoad)
    pcall(unlockAll); pcall(fixOperatorData); pcall(customClassesInGame)
    return r1, r2, r3
  end)
end)
L("redux LUI loaded, requirexhash hook ok=" .. tostring(ok) .. " err=" .. tostring(err))
pcall(errorDvars)
pcall(wrapNav); pcall(wrapBuild); pcall(wrapPopup); pcall(wrapRoot); pcall(offlineFences); pcall(themeOnLoad)
pcall(unlockAll); pcall(fixOperatorData); pcall(customClassesInGame)

end
local __ld = loadstring or load
local __f = assert(__ld(__ORIG, "=ui/LUIFPSCounter.lua"))
return __f(unpack(__ARGS))
