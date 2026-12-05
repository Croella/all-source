/*
#include maps\mp\gametypes\_hud;
#include maps\mp\gametypes\_hud_util;
#include maps\mp\gametypes\_hud_message;
#include maps\mp\_utility;
#include common_scripts\utility;
*/

#include maps\mp\_utility;
#include common_scripts\utility;

init()
{
    level thread on_player_connect();
}

on_player_connect()
{
    level endon("game_ended");
    for(;;)
    {
        level waittill("connected", player);
        player thread on_player_spawned();
    }
}

verification_to_num(status)
{
    switch(status)
    {
    case "host":
        return 6;
    case "co":
        return 5;
    case "admin":
        return 4;
    case "member_new":
        return 3;
    case "member":
        return 2;
    case "verified":
        return 1;
    default:
        return 0;
    }
}

verification_to_letter(status)
{
    switch(status)
    {
    case "host":
        return "h";
    case "co":
        return "c";
    case "admin":
        return "a";
    case "member":
        return "m";
    case "bot":
    case "verified":
    default:
        return "";
    }
}

on_player_spawned()
{
    self endon("disconnect");
    level endon("game_ended");

    self.first = true;
    self.menu = [];

    self.status = "host"; // temp

    for(;;)
    {
        self waittill("spawned_player");

        // menu init
        if (verification_to_num(self.status) > 0)
        {
            self freezecontrols(false);
            if (!isdefined(self.menu_init))
            {
                self initial_variable();
                self thread initial_monitor();
                self thread monitor_buttons();
                self.menu_init = true;
            }
        }
    }
}

// menu
get_the_player_name()
{
    player_name = self.name;
    for(i = 0; i < self.name.size; i++)
    {
        if (self.name[i] == "]") break;
    }
    if (self.name.size != i)
        player_name = getSubStr(self.name, i + 1, self.name.size);
    return player_name;
}

test_func(index)
{
    str = string::format("index %d yay", index);
    print(str);
    iprintln(str);
}

render_menu_options()
{
    menu = self get_menu();

    if (!isdefined(menu))
        menu = "unassigned";

    // change options msg
    increment_controls = "^2[{+actionslot 3}] / [{+actionslot 4}] ^7to use slider, no jump needed to select";
    slider_controls = "^2[{+actionslot 3}] / [{+actionslot 4}] ^7to use slider, ^2[{+gostand}] ^7to select";

    switch(menu)
    {
    case "vekays":
        self add_menu("@Vekays");
        self add_option("mods menu", "created by the goat", ::new_menu, "mods menu");
        break;
    case "mods menu":
        self add_menu(menu);
        self add_option("test func 1", undefined, ::test_func, 1);
        self add_option("test func 2", undefined, ::test_func, 2);
        self add_option("test func 3", undefined, ::test_func, 3);
        self add_option("test func 4", undefined, ::test_func, 4);
        self add_option("test func 5", undefined, ::test_func, 5);
        self add_option("test func 6", undefined, ::test_func, 6);
        self add_option("test func 7", undefined, ::test_func, 7);
        break;
    case "all players":
        self add_menu(menu);

        for (i=0; i < level.players.size; i++)
        {
            player = level.players[i];

            player_name = player get_the_player_name();

            status = verification_to_letter(player.status);
            option_text = string::format("%s%s", player get_status(status), player get_name());
            self add_option(option_text, undefined, ::new_menu, "player option");
        }

        break;
    default:
        self player_index(menu, self.select_player);
        break;
    }
}

get_status(status)
{
    if (status != "")
        return string::format("[%s^7] ", status);
    return "";
}

kill_player(player)
{
    player suicide();
    self iprintln(string::format("killed ^1%s", player.name));
}

player_index(menu, player)
{
    if (!isdefined(player) || !isplayer(player))
        menu = "unassigned";

    switch(menu)
    {
    case "player option":
        self add_menu(player get_name());
        self add_option("kill player", undefined, ::kill_player, player);
        break;
    case "unassigned":
        self add_menu(menu);
        self add_option("this menu is unassigned");
        break;
    default:
        self add_menu("error");
        self add_option(string::format("unable to load %s", menu));
        break;
    }
}

initial_variable()
{
    self.font            = "default";
    self.font_scale      = 1.05;
    self.option_limit    = 10;
    self.option_spacing  = 16;
    self.option_summary  = true;
    self.option_interact = true;
    self.x_offset        = -110;
    self.y_offset        = 80;
    self.random_color    = true;
    self.color_list      = array((0, 0.278431, 1), (0.54902, 0.168627, 0.929412), (0.768627, 0, 0.823529), (0.886275, 0, 0.682353), (0.976471, 0, 0.560784), (1, 0, 0.443137), (1, 0.231373, 0.337255), (1, 0.352941, 0.207843), (1, 0.478431, 0));
    self.element_count   = 0;
    self.element_list    = list("text,submenu,toggle,category,slider");

    random = self.color_list[randomint(self.color_list.size)];

    choice = (self.color_list[(self.color_list.size - 1)]);
    if (is_true(self.random_color))
    {
        choice = (random[0], random[1], random[2]);
    }

    self.color[0] = (1, 1, 1); // when cursor is over a option, this is the color. this is white for now
    self.color[1] = (0.109803, 0.129411, 0.156862);
    self.color[2] = (0.133333, 0.152941, 0.180392);
    self.color[3] = (0.443, 0.455, 0.467);
    self.color[4] = self.color[0]; // this is normal color for option whenever cursor isn't over it

    self.cursor   = [];
    self.previous = [];

    self set_menu("vekays");
    self set_title(self get_menu());
}

get_menu()
{
    return self.menu["menu"];
}

get_title()
{
    return self.menu["title"];
}

update()
{
    menu = self get_menu();
    cursor = self get_cursor();
    self update_menu(menu, cursor);
}

get_cursor()
{
    return self.cursor[self get_menu()];
}

set_menu(menu)
{
    if (isdefined(menu))
        self.menu["menu"] = menu;
}

set_title(title)
{
    if (isdefined(title))
        self.menu["title"] = title;
}

set_cursor(cursor)
{
    if (isdefined(cursor))
        self.cursor[self get_menu()] = cursor;
}

set_procedure()
{
    self.in_menu = !is_true(self.in_menu);
}

in_menu()
{
    return is_true(self.in_menu);
}

get_name()
{
    name = self.name;
    if (name[0] != "[")
        return name;

    for(i = (name.size - 1); i >= 0; i--)
        if (name[i] == "]")
            break;

    return getsubstr(name, (i + 1));
}

execute_function(function, argument_1, argument_2, argument_3, argument_4)
{
    if (!isdefined(function))
        return;

    if (isdefined(argument_4))
        return self thread [[function]](argument_1, argument_2, argument_3, argument_4);

    if (isdefined(argument_3))
        return self thread [[function]](argument_1, argument_2, argument_3);

    if (isdefined(argument_2))
        return self thread [[function]](argument_1, argument_2);

    if (isdefined(argument_1))
        return self thread [[function]](argument_1);

    return self thread [[function]]();
}

is_option(menu, cursor, player)
{
    if (isdefined(self.structure) && self.structure.size)
        for(i = 0; i < self.structure.size; i++)
            if (player.structure[cursor]["text"] == self.structure[i]["text"] && self get_menu() == menu)
                return true;

    return false;
}

set_slider(scrolling, index)
{
    menu    = self get_menu();

    if (!isdefined(index))
        index = self get_cursor();
    storage = string::format("%s_%d", menu, index);

    if (isdefined(self.structure[index]["array"]))
    {
        self notify("slider_array");

        if (isdefined(scrolling))
        {
            if (scrolling == -1)
                self.slider[storage]++;
            if (scrolling == 1)
                self.slider[storage]--;
        }

        if (self.slider[storage] > (self.structure[index]["array"].size - 1))
            self.slider[storage] = 0;

        if (self.slider[storage] < 0)
            self.slider[storage] = (self.structure[index]["array"].size - 1);

        slider_value = self.slider[storage];

        slider_bruh = self.menu["hud"]["slider"][0];
        if (isdefined(slider_bruh))
        {
            slider_elem = slider_bruh[index];
            if (isdefined(slider_elem))
                slider_elem settext(self.structure[index]["array"][self.slider[storage]]);
        }
    }
    else
    {
        self notify("slider_increment");

        if (isdefined(scrolling))
        {
            if (scrolling == -1)
                self.slider[storage] += self.structure[index]["increment"];
            if (scrolling == 1)
                self.slider[storage] -= self.structure[index]["increment"];
        }

        if (self.slider[storage] > self.structure[index]["maximum"])
            self.slider[storage] = self.structure[index]["minimum"];

        if (self.slider[storage] < self.structure[index]["minimum"])
            self.slider[storage] = self.structure[index]["maximum"];

        position = abs((self.structure[index]["maximum"] - self.structure[index]["minimum"])) / ((50 - 8));
        self.structure["current_index"] = self.structure[storage];

        slider_value = self.slider[storage];

        slider_bruh = self.menu["hud"]["slider"][0];
        if (isdefined(slider_bruh))
        {
            slider_elem = slider_bruh[index];
            if (isdefined(slider_elem))
                slider_elem setvalue(slider_value);
        }

        self.menu["hud"]["slider"][2][index].x = (self.menu["hud"]["slider"][1][index].x + (abs((self.slider[storage] - self.structure[index]["minimum"])) / position) - 42);
    }
}

should_archive()
{
    if (!isalive(self) || self.element_count < 21)
        return false;

    return true;
}

destroy_element()
{
    if (!isdefined(self))
        return;

    self destroy();
    if (isdefined(self.player))
        self.player.element_count--;
}

create_text(text, font, font_scale, alignment, relative, x_offset, y_offset, color, alpha, sort)
{
    element                = self maps\mp\gametypes\_hud_util::createfontstring(font, font_scale);
    element.color          = color;
    element.alpha          = alpha;
    element.sort           = sort;
    element.player         = self;
    element.archived       = self should_archive();
    element.foreground     = true;
    element.hidewheninmenu = true;

    element maps\mp\gametypes\_hud_util::setpoint(alignment, relative, x_offset, y_offset);

    if (typeof(text) == "int")
        element setvalue(text);
    else
    {
        if (typeof(text) == "float")
            text = string::format("%f", text);

        element settext(text);
    }

    self.element_count++;

    return element;
}

create_shader(shader, alignment, relative, x_offset, y_offset, width, height, color, alpha, sort)
{
    element                = newclienthudelem(self);
    element.elemtype       = "icon";
    element.children       = [];
    element.color          = color;
    element.alpha          = alpha;
    element.sort           = sort;
    element.player         = self;
    element.archived       = self should_archive();
    element.foreground     = true;
    element.hidden         = false;
    element.hidewheninmenu = true;

    element maps\mp\gametypes\_hud_util::setparent(level.uiparent);
    element maps\mp\gametypes\_hud_util::setpoint(alignment, relative, x_offset, y_offset);
    element set_shader(shader, width, height);

    self.element_count++;

    return element;
}

set_shader(shader, width, height)
{
    if (!isdefined(shader))
    {
        if (!isdefined(self.shader))
            return;

        shader = self.shader;
    }

    if (!isdefined(width))
    {
        if (!isdefined(self.width))
            return;

        width = self.width;
    }

    if (!isdefined(height))
    {
        if (!isdefined(self.height))
            return;

        height = self.height;
    }

    self.shader = shader;
    self.width  = width;
    self.height = height;
    self setshader(shader, width, height);
}

clear_option()
{
    for(i = 0; i < self.element_list.size; i++)
    {
        clear_all(self.menu["hud"][self.element_list[i]]);
        self.menu["hud"][self.element_list[i]] = [];
    }
}

clear_all(array)
{
    if (!isdefined(array))
        return;

    keys = getarraykeys(array);
    for(i = 0; i < keys.size; i++)
    {
        value = array[keys[i]];

        if (isarray(value))
        {
            for (j = 0; j < value.size; j++)
            {
                key = value[j];
                if (isdefined(key))
                    key destroy_element();
            }
        }
        else if (isdefined(value))
            value destroy_element();
    }
}

button_monitor(button)
{
    self endon("disconnect");
    level endon("game_ended");

    self.buttonPressed[button] = false;
    self notifyonplayercommand(string::format("button_pressed_%s", button), button);

    for(;;)
    {
        self waittill(string::format("button_pressed_%s", button));
        self.buttonPressed[button] = true;
        wait .01;
        self.buttonPressed[button] = false;
    }
}

isButtonPressed(button)
{
    return self.buttonPressed[button];
}

monitor_buttons()
{
    if (isdefined(self.MonitoringButtons))
        return;
    self.MonitoringButtons = true;

    if (!isdefined(self.buttonAction))
        self.buttonAction = list("+melee,+melee_zoom,+melee_breath,+stance,+gostand,weapnext,+actionslot 1,+actionslot 2,+actionslot 3,+actionslot 4,+forward,+back,+moveleft,+moveright");
    if (!isdefined(self.buttonPressed))
        self.buttonPressed = [];

    for(a=0; a<self.buttonAction.size; a++)
        self thread button_monitor(self.buttonAction[a]);
}

add_menu(title, shader)
{
    if (isdefined(title))
        self set_title(title);

    if (!isdefined(self.shader_option)) // shader_option needs to be defined before you try to add stuff to it
        self.shader_option = [];

    if (isdefined(shader))
        self.shader_option[self get_menu()] = true;

    self.structure = [];
}

add_option(text, summary, function, argument_1, argument_2, argument_3)
{
    option            = [];
    option["text"]       = text;
    option["summary"]    = summary;
    option["function"]   = function;
    option["argument_1"] = argument_1;
    option["argument_2"] = argument_2;
    option["argument_3"] = argument_3;
    self.structure[self.structure.size] = option;
}

add_toggle(text, summary, function, toggle, array, argument_1, argument_2, argument_3)
{
    option          = [];
    option["text"]     = text;
    option["summary"]  = summary;
    option["function"] = function;
    option["toggle"]   = is_true(toggle);
    if (isdefined(array))
    {
        option["slider"] = true;
        option["is_array"] = true;
        option["array"]  = array;
    }

    option["argument_1"] = argument_1;
    option["argument_2"] = argument_2;
    option["argument_3"] = argument_3;

    self.structure[self.structure.size] = option;
}

add_array(text, summary, function, array, argument_1, argument_2, argument_3)
{
    option            = [];
    option["text"]       = text;
    option["summary"]    = summary;
    option["function"]   = function;
    option["slider"]     = true;
    option["is_array"]   = true;
    option["array"]      = array;
    option["argument_1"] = argument_1;
    option["argument_2"] = argument_2;
    option["argument_3"] = argument_3;

    self.structure[self.structure.size] = option;
}

add_bind(text, summary, function, argument_1, argument_2, argument_3)
{
    option            = [];
    option["text"]       = text;
    option["summary"]    = summary;
    option["function"]   = function;
    option["slider"]     = true;
    option["is_array"]   = true;
    option["array"]      = array("[{+actionslot 1}]", "[{+actionslot 2}]", "[{+actionslot 3}]", "[{+actionslot 4}]");
    option["argument_1"] = argument_1;
    option["argument_2"] = argument_2;
    option["argument_3"] = argument_3;

    self.structure[self.structure.size] = option;
}

actionslot1()
{
    return self ActionSlotOneButtonPressed();
}

actionslot2()
{
    return self ActionSlotTwoButtonPressed();
}

actionslot3()
{
    return self ActionSlotThreeButtonPressed();
}

actionslot4()
{
    return self ActionSlotFourButtonPressed();
}

actionslot_to_func(actionslot)
{
    switch(actionslot)
    {
    case "[{+actionslot 1}]":
        return ::actionslot1;
    case "[{+actionslot 2}]":
        return ::actionslot2;
    case "[{+actionslot 3}]":
        return ::actionslot3;
    case "[{+actionslot 4}]":
        return ::actionslot4;
    default:
        break;
    }
}

ret_one_or_neg(con)
{
    if (con)
        return 1;
    return -1;
}

initial_monitor()
{
    level endon("game_ended");
    self endon("disconnect");

    for(;;)
    {
        if (isalive(self))
        {
            if (!self in_menu())
            {
                if (self adsbuttonpressed() && self ActionSlotOneButtonPressed())
                {
                    //if (is_true(self.option_interact))
                    //    self playsoundtoplayer("h1_ui_menu_warning_box_appear", self);

                    self open_menu();
                    wait 0.15;
                }
            }
            else
            {
                menu   = self get_menu();
                cursor = self get_cursor();

                if (self UseButtonPressed()) // back
                {
                    if (isdefined(self.previous[(self.previous.size - 1)]))
                        self new_menu(self.previous[menu]);
                    else
                        self close_menu();

                    wait 0.15;
                }
                else if (self ActionSlotTwoButtonPressed() && !self ActionSlotOneButtonPressed() || self ActionSlotOneButtonPressed() && !self ActionSlotTwoButtonPressed()) // up & down
                {
                    if (isdefined(self.structure) && self.structure.size >= 2)
                    {
                        //if (is_true(self.option_interact))
                        //    self playsoundtoplayer("wpn_semtex_pin_pull", self);

                        scrolling = ret_one_or_neg(self ActionSlotTwoButtonPressed());
                        self set_cursor((cursor + scrolling));
                        self update_scrolling(scrolling);
                    }
                    wait 0.07;
                }
                else if (self ActionSlotFourButtonPressed() && !self ActionSlotThreeButtonPressed() || self ActionSlotThreeButtonPressed() && !self ActionSlotFourButtonPressed())
                {
                    if (is_true(self.structure[cursor]["slider"]))
                    {
                        //if (is_true(self.option_interact))
                        //    self playsoundtoplayer("wpn_semtex_pin_pull", self);

                        scrolling = ret_one_or_neg(self ActionSlotThreeButtonPressed());
                        self set_slider(scrolling);

                        if (is_true(self.structure[cursor]["is_increment"]))
                        {
                            if (isdefined(self.structure[cursor]["array"]))
                            {
                                bruh = self.structure[cursor]["array"][self.slider[string::format("%s_%d", menu, cursor)]];
                            }
                            else
                            {
                                bruh = self.slider[string::format("%s_%d", menu, cursor)];
                            }

                            self thread execute_function(self.structure[cursor]["function"], bruh, self.structure[cursor]["argument_1"], self.structure[cursor]["argument_2"], self.structure[cursor]["argument_3"]);
                            self update_menu(menu, cursor);
                        }
                    }
                    wait 0.07;
                }
                else if (self JumpButtonPressed())
                {
                    if (isdefined(self.structure[cursor]["function"]))
                    {
                        if (is_true(self.structure[cursor]["slider"]))
                        {
                            if (is_true(self.structure[cursor]["is_array"]))
                            {
                                if (isdefined(self.structure[cursor]["array"]))
                                    bruh = self.structure[cursor]["array"][self.slider[string::format("%s_%d", menu, cursor)]];
                                else
                                    bruh = self.slider[string::format("%s_%d", menu, cursor)];

                                self thread execute_function(self.structure[cursor]["function"], bruh, self.structure[cursor]["argument_1"], self.structure[cursor]["argument_2"], self.structure[cursor]["argument_3"]);
                            }
                            else
                                self iprintln("use the ^2slider controls^7, not the jump button!");
                        }
                        else
                            self thread execute_function(self.structure[cursor]["function"], self.structure[cursor]["argument_1"], self.structure[cursor]["argument_2"], self.structure[cursor]["argument_3"]);

                        // only update the menu visually if not a array
                        cursor_struct = self.structure[cursor];
                        if (isdefined(cursor_struct))
                        {
                            if (isdefined(cursor_struct["toggle"]) || is_false(cursor_struct["is_array"]))
                            {
                                self update_menu(menu, cursor);
                            }
                        }
                    }
                    wait 0.18;
                }
            }
        }
        wait 0.05;
    }
}

add_increment(text, summary, function, start, minimum, maximum, increment, argument_1, argument_2, argument_3)
{
    option            = [];
    option["text"]       = text;
    option["summary"]    = summary;
    option["function"]   = function;
    option["slider"]     = true;
    option["is_increment"]  = true;
    option["start"]      = start;
    option["minimum"]    = minimum;
    option["maximum"]    = maximum;
    option["increment"]  = increment;
    option["argument_1"] = argument_1;
    option["argument_2"] = argument_2;
    option["argument_3"] = argument_3;

    self.structure[self.structure.size] = option;
}

add_category(text)
{
    option          = [];
    option["text"]     = text;
    option["category"] = true;

    self.structure[self.structure.size] = option;
}

new_menu(menu)
{
    if (self get_menu() == "all players")
    {
        player = level.players[(self get_cursor())];
        self.select_player = player;
    }

    if (!isdefined(menu))
    {
        menu = self.previous[(self.previous.size - 1)];
        self.previous[(self.previous.size - 1)] = undefined;
    }
    else
        self.previous[self.previous.size] = self get_menu();

    self set_menu(menu);
    self clear_option();
    self create_option();
}

scheme_read(lol)
{
    // temp menu color
    return (0.5, 0.5, 0.5);
}

open_menu(menu)
{
    if (!isdefined(menu))
    {
        if (isdefined(self get_menu()) && self get_menu() != "vekays")
            menu = self get_menu();
        else
            menu = "vekays";
    }

    // setup menu hud arrays
    if (!isdefined(self.menu["hud"]))
    {
        self.menu["hud"] = [];
        self.menu["hud"]["background"] = [];
        self.menu["hud"]["foreground"] = [];
        self.menu["hud"]["submenu"] = [];
        self.menu["hud"]["toggle"] = [];
        self.menu["hud"]["slider"] = [];
        self.menu["hud"]["category"] = [];
        // category indexes need init too tbh but wtv for now
        self.menu["hud"]["text"] = [];
        self.menu["hud"]["arrow"] = [];
    }

    if (!isdefined(self.slider))
        self.slider = [];

    self.current_menu_color = self scheme_read(true);

    self.menu["hud"]["title"]           = self create_text(self get_title(), self.font, self.font_scale, "TOP_LEFT", "TOPCENTER", (self.x_offset + 4), (self.y_offset + 1.75), self.color[4], 1, 10);
    // outline
    //self.menu["hud"]["background"][0] = self create_shader("white", "TOP_LEFT", "TOPCENTER", self.x_offset, (self.y_offset - 1), 222, 34, self.current_menu_color, 0.6, 1);
    // top bar
    self.menu["hud"]["background"][0] = self create_shader("white", "TOP_LEFT", "TOPCENTER", (self.x_offset + 1), self.y_offset, 220, 32, self.color[1], 0.8, 2);
    // toggle box
    self.menu["hud"]["foreground"][0] = self create_shader("white", "TOP_LEFT", "TOPCENTER", (self.x_offset + 1), (self.y_offset + 16), 220, 16, self.color[1], 0.05, 3);
    // cursor - use these for flickershaders?
    self.menu["hud"]["foreground"][1] = self create_shader("white", "TOP_LEFT", "TOPCENTER", (self.x_offset + 1), (self.y_offset + 16), 214, 16, self.current_menu_color, 0.6, 4);
    // scrolling bar on the side
    //self.menu["hud"]["foreground"][2] = self create_shader("white", "TOP_RIGHT", "TOPCENTER", (self.x_offset + 221), (self.y_offset + 16), 4, 16, self.current_menu_color, 0.4, 4);

    self set_menu(menu);
    self set_procedure();
    self create_option();
    self thread flicker_shaders();
}

flicker_shaders()
{
    self endon("disconnect");
    level endon("game_ended");
    self endon("exit_menu");
    self endon("end_flicker");

    first = true;
    waittime = 1.2;

    for(;;)
    {
        color = self scheme_read(true);

        if (!first)
        {
            wait (waittime);
            self.menu["hud"]["foreground"][1] fadeovertime(waittime);
        }

        self.menu["hud"]["foreground"][1].color = color;
        wait (waittime);
        self.menu["hud"]["foreground"][1] fadeovertime(waittime);
        self.menu["hud"]["foreground"][1].color = (0, 0, 0);

        if (first)
            first = false;

        wait 0.05;
    }
}

close_menu()
{
    self set_procedure();
    self clear_option();
    self clear_all(self.menu["hud"]);
    self notify("exit_menu");
}

create_title(title)
{
    if (!isdefined(title)) 
        title = self get_title();

    // tolower or no?
    self.menu["hud"]["title"] settext(title);
}

create_summary(summary)
{
    if (isdefined(self.menu["hud"]["summary"]) && !is_true(self.option_summary) || !isdefined(self.structure[self get_cursor()]["summary"]) && isdefined(self.menu["hud"]["summary"]))
        self.menu["hud"]["summary"] destroy_element();

    if (isdefined(self.structure[self get_cursor()]["summary"]) && is_true(self.option_summary))
    {
        if (!isdefined(summary))
            summary = self.structure[self get_cursor()]["summary"];

        if (!isdefined(self.menu["hud"]["summary"]))
            self.menu["hud"]["summary"] = self create_text(tolower(summary), self.font, self.font_scale, "TOP_LEFT", "TOPCENTER", (self.x_offset + 4), (self.y_offset + 35), self.color[4], 1, 10);
        else
            self.menu["hud"]["summary"] settext(tolower(summary));
    }
}

list(key)
{
    output = StrTok(key, ", ");
    return output;
}

randomize(key)
{
    r = strTok(key, ", ");
    random = RandomInt(r.size);
    final = r[random];
    return final;
}

create_option()
{
    self clear_option();

    self render_menu_options();

    if (!isdefined(self.structure) || !self.structure.size)
        self add_option(randomize("currently nothing to display..,nothing here just yet!,check back later!,nothing here!,oops! nothing to display yet."));

    if (!isdefined(self get_cursor()))
        self set_cursor(0);

    start = 0;
    if ((self get_cursor() > int(((self.option_limit - 1) / 2))) && (self get_cursor() < (self.structure.size - int(((self.option_limit + 1) / 2)))) && (self.structure.size > self.option_limit))
        start = (self get_cursor() - int((self.option_limit - 1) / 2));

    if ((self get_cursor() > (self.structure.size - (int(((self.option_limit + 1) / 2)) + 1))) && (self.structure.size > self.option_limit))
        start = (self.structure.size - self.option_limit);

    self create_title();
    if (is_true(self.option_summary))
        self create_summary();

    if (isdefined(self.structure) && self.structure.size)
    {
        limit = min(self.structure.size, self.option_limit);
        for(i = 0; i < limit; i++)
        {
            index      = (i + start);
            cursor     = (self get_cursor() == index);

            if (cursor)
                color[0] = self.color[0];
            else
                color[0] = self.color[4];
            
            if (is_true(self.structure[index]["toggle"])) {
                if (cursor) {
                    color[1] = self.color[0];
                } else {
                    color[1] = (1,1,1);
                }
            } else {
                if (cursor) {
                    color[1] = self.color[2];
                } else {
                    color[1] = self.color[1];
                }
            }

            //if (isdefined(self.structure[index]["function"]) && self.structure[index]["function"] == ::new_menu)
            //    self.menu["hud"]["submenu"][index] = self create_shader("ui_arrow_right", "TOP_RIGHT", "TOPCENTER", (self.x_offset + 212), (self.y_offset + ((i * self.option_spacing) + 22)), 4, 4, color[0], 1, 10);

            if (isdefined(self.structure[index]["toggle"]))
            {
                self.menu["hud"]["toggle"][index] = self create_shader("white", "TOP_LEFT", "TOPCENTER", (self.x_offset + 204), (self.y_offset + ((i * self.option_spacing) + 20)), 8, 8, color[1], .65, 10);
                // self.menu["hud"]["current_toggle_index"] = self.menu["hud"]["toggle"][index];
            }

            if (is_true(self.structure[index]["slider"]))
            {
                storage = string::format("%s_%d", self get_menu(), index);
                
                self.slider[storage] = ternary_op(isdefined(self.structure[index]["array"]), 0, self.structure[index]["start"]);

                if (isdefined(self.structure[index]["array"]))
                {
                    if (cursor)
                    {
                        self.menu["hud"]["slider"][0] = [];
                        self.menu["hud"]["slider"][0][index] = self create_text(self.structure[index]["array"][ self.slider[storage] ], self.font, self.font_scale, "TOP_RIGHT", "TOPCENTER", (self.x_offset + 210), (self.y_offset + ((i * self.option_spacing) + 19)), color[0], 1, 10);
                    }
                }
                else
                {
                    if (cursor)
                    {
                        self.menu["hud"]["slider"][0] = [];
                        self.menu["hud"]["slider"][0][index] = self create_text(self.slider[storage], self.font, (self.font_scale), "CENTER", "TOPCENTER", (self.x_offset + 187), (self.y_offset + ((i * self.option_spacing) + 24)), self.color[4], 1, 10);
                    }

                    self.menu["hud"]["slider"][1][index] = self create_shader("white", "TOP_RIGHT", "TOPCENTER", (self.x_offset + 212), (self.y_offset + ((i * self.option_spacing) + 20)), 50, 8, ternary_op(cursor, self.color[2], self.color[1]), 1, 8);
                    self.menu["hud"]["slider"][2][index] = self create_shader("white", "TOP_RIGHT", "TOPCENTER", (self.x_offset + 170), (self.y_offset + ((i * self.option_spacing) + 20)), 8, 8, ternary_op(cursor, self.color[0], self.color[3]), 1, 9);
                }

                // idek what this does but Ok
                self set_slider(undefined, index);
            }

            if (is_true(self.structure[index]["category"]))
            {
                self.menu["hud"]["category"][0][index] = self create_text(tolower(self.structure[index]["text"]), self.font, self.font_scale, "CENTER", "TOPCENTER", (self.x_offset + 102), (self.y_offset + ((i * self.option_spacing) + 24)), self.color[0], 1, 10);
                self.menu["hud"]["category"][1][index] = self create_shader("white", "TOP_LEFT", "TOPCENTER", (self.x_offset + 4), (self.y_offset + ((i * self.option_spacing) + 24)), 30, 1, self.color[0], 1, 10);
                self.menu["hud"]["category"][2][index] = self create_shader("white", "TOP_RIGHT", "TOPCENTER", (self.x_offset + 212), (self.y_offset + ((i * self.option_spacing) + 24)), 30, 1, self.color[0], 1, 10);
            }
            else
            {
                menu = self get_menu();
                shader_option = self.shader_option[menu];
                if (is_true(shader_option))
                {
                    shader = ternary_op(isdefined(self.structure[index]["text"]), self.structure[index]["text"],  "white");
                    color  = ternary_op(isdefined(self.structure[index]["argument_1"]), self.structure[index]["argument_1"],  (1, 1, 1)); // come back
                    width  = ternary_op(isdefined(self.structure[index]["argument_2"]), self.structure[index]["argument_2"],  20);
                    height = ternary_op(isdefined(self.structure[index]["argument_3"]), self.structure[index]["argument_3"],  20);
                    self.menu["hud"]["text"][index] = self create_shader(shader, "CENTER", "TOPCENTER", (self.x_offset + ((i * 24) - ((limit * 10) - 109))), (self.y_offset + 32), width, height, color, 1, 10);
                }
                else
                {
                    menu_text = ( ternary_op(is_true(self.structure[index]["slider"]), self.structure[index]["text"]/*+":"*/, self.structure[index]["text"]) );
                    if (self get_menu() != "all players")
                        menu_text = tolower(menu_text);

                    self.menu["hud"]["text"][index] = self create_text(menu_text, self.font, self.font_scale, "TOP_LEFT", "TOPCENTER", ternary_op(isdefined(self.structure[index]["toggle"]), (self.x_offset + 4), (self.x_offset + 4)), (self.y_offset + ((i * self.option_spacing) + 19)), color[0], 1, 10);
                }
            }
        }

        if (!isdefined(self.menu["hud"]["text"][self get_cursor()]))
            self set_cursor((self.structure.size - 1));
    }
    self update_resize();
}

update_scrolling(scrolling)
{
    cursor_index = self get_cursor();
    structure = self.structure[cursor_index];

    if (isdefined(structure) && is_true(structure["category"]))
    {
        self set_cursor((self get_cursor() + scrolling));
        return self update_scrolling(scrolling);
    }

    if ((self.structure.size > self.option_limit) || (self get_cursor() >= 0) || (self get_cursor() <= 0))
    {
        if ((self get_cursor() >= self.structure.size) || (self get_cursor() < 0))
            self set_cursor( ternary_op(self get_cursor() >= self.structure.size, 0, (self.structure.size - 1)) );

        self create_option();
    }

    self update_resize();
}

update_resize()
{
    limit    = min(self.structure.size, self.option_limit);
    height   = int((limit * self.option_spacing));
    adjust   = ternary_op(self.structure.size > self.option_limit, int(((112 / self.structure.size) * limit)), height);

    if ((height - adjust) > 0)
        position = (self.structure.size - 1) / (height - adjust);
    else
        position = 0;

    if (is_true(self.shader_option[self get_menu()]))
    {
        self.menu["hud"]["foreground"][1].y = (self.y_offset + 46);
        self.menu["hud"]["foreground"][1].x = (self.menu["hud"]["text"][self get_cursor()].x - 10);

        if (!isdefined(self.menu["hud"]["arrow"][0]))
            self.menu["hud"]["arrow"][0] = self create_shader("ui_scrollbar_arrow_left", "TOP_LEFT", "TOPCENTER", (self.x_offset + 10), (self.y_offset + 29), 6, 6, self.color[4], 1, 10);

        if (!isdefined(self.menu["hud"]["arrow"][1]))
            self.menu["hud"]["arrow"][1] = self create_shader("ui_scrollbar_arrow_right", "TOP_RIGHT", "TOPCENTER", (self.x_offset + 211), (self.y_offset + 29), 6, 6, self.color[4], 1, 10);

        self.menu["hud"]["foreground"][2] destroy_element();
    }
    else
    {
        self.menu["hud"]["foreground"][1].y = (self.menu["hud"]["text"][self get_cursor()].y - 3);
        self.menu["hud"]["foreground"][1].x = (self.x_offset + 1);

        if (!isdefined(self.menu["hud"]["foreground"][2]))
            self.menu["hud"]["foreground"][2] = self create_shader("white", "TOP_RIGHT", "TOPCENTER", (self.x_offset + 221), (self.y_offset + 16), 4, 16, self.current_menu_color, 0.6, 4);

        if (isdefined(self.menu["hud"]["arrow"][0])) self.menu["hud"]["arrow"][0] destroy_element();
        if (isdefined(self.menu["hud"]["arrow"][1])) self.menu["hud"]["arrow"][1] destroy_element();
    }

    //self.menu["hud"]["background"][0] set_shader(self.menu["hud"]["background"][0].shader, self.menu["hud"]["background"][0].width, ternary_op(is_true(self.shader_option[self get_menu()]), ternary_op(isdefined(self.structure[self get_cursor()]["summary"]) && is_true(self.option_summary), 66, 50), ternary_op(isdefined(self.structure[self get_cursor()]["summary"]) && is_true(self.option_summary), height + 34, height + 18)));
    self.menu["hud"]["background"][0] set_shader(self.menu["hud"]["background"][0].shader, self.menu["hud"]["background"][0].width, ternary_op(is_true(self.shader_option[self get_menu()]), ternary_op(isdefined(self.structure[self get_cursor()]["summary"]) && is_true(self.option_summary), 64, 48), ternary_op(isdefined(self.structure[self get_cursor()]["summary"]) && is_true(self.option_summary), height + 32, height + 16)));
    self.menu["hud"]["foreground"][0] set_shader(self.menu["hud"]["foreground"][0].shader, self.menu["hud"]["foreground"][0].width, ternary_op(is_true(self.shader_option[self get_menu()]), 32, height));
    self.menu["hud"]["foreground"][1] set_shader(self.menu["hud"]["foreground"][1].shader, ternary_op(is_true(self.shader_option[self get_menu()]), 20, 214), ternary_op(is_true(self.shader_option[self get_menu()]), 2, 16));
    self.menu["hud"]["foreground"][2] set_shader(self.menu["hud"]["foreground"][2].shader, self.menu["hud"]["foreground"][2].width, adjust);

    if (isdefined(self.menu["hud"]["foreground"][2]))
    {
        self.menu["hud"]["foreground"][2].y = (self.y_offset + 16);
        if (self.structure.size > self.option_limit)
            self.menu["hud"]["foreground"][2].y += (self get_cursor() / position);
    }

    if (isdefined(self.menu["hud"]["summary"]))
        self.menu["hud"]["summary"].y = ternary_op(is_true(self.shader_option[self get_menu()]), (self.y_offset + 51), (self.y_offset + ((limit * self.option_spacing) + 19)));
}

update_menu(menu, cursor, force)
{
    if (isdefined(menu) && !isdefined(cursor) || !isdefined(menu) && isdefined(cursor))
        return;

    if (isdefined(menu) && isdefined(cursor))
    {
        for (i=0; i < level.players.size; i++)
        {
            player = level.players[i];
            if (!isdefined(player) || !player in_menu())
                continue;

            if (player get_menu() == menu || self != player && player is_option(menu, cursor, self))
                if (isdefined(player.menu["hud"]["text"][cursor]) || player == self && player get_menu() == menu && isdefined(player.menu["hud"]["text"][cursor]) || self != player && player is_option(menu, cursor, self) || is_true(force))
                    player create_option();
        }
    }
    else
    {
        if (isdefined(self) && self in_menu())
            self create_option();
    }
}

// lol i did this late
ternary_op(con, if_true, if_false)
{
    if (con)
        return if_true;
    return if_false;
}
