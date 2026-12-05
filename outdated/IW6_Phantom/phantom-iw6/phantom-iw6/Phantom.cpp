#include "pch.h"
#include "Phantom.h"

Phantom PH;

int wait;

int prestige;
bool dualrender, forcehost, disableDLC;

int secondary_VAR = 0, gamemode_VAR = 0, killstreak_VAR = 0, canswap_VAR = 0, viewmodels_VAR = 0, drop_VAR = 0;
int maxclients = 2, minclients = 0;

int scroller[1024];
int scroll_[1024];

int maxfps = Dvar_FindVar("com_maxfps")->current.integer;

float white[4] = { 1.f, 1.f, 1.f, 1.f };
float black[4] = { 0.f, 0.f, 0.f, 1.f };
float black2[4] = { 0.f, 0.f, 0.f, .85f };
float grey1[4] = { 0.15, 0.15, 0.15, .75f };
float grey2[4] = { 0.39, 0.39, 0.39, .75f };
float grey3[4] = { 0.82, 0.82, 0.82, .75f };
float lightgrey[4] = { .666f, .666f, .666f, .666f };
float red[4] = { 1.f, 0.f, 0.f, 1.f };
float maincolor[4] = { 0.13f, 0.75f, 0.40f, 1.f };

bool isConnected(int client)
{
	if (!&g_entities[client])
		return false;

	if (!g_entities[client].client)
		return false;

	if (strcmp(g_entities[client].client->sess.newnetname, ""))
		return true;

	return false;
}

void writememory(LPVOID address, const char* string)
{
	DWORD Old;

	VirtualProtect((void*)address, strlen(string), PAGE_READWRITE, &Old);
	std::memcpy((void*)address, (void*)string, strlen(string));
	VirtualProtect((void*)address, strlen(string), Old, &Old);
}

std::unordered_map<std::string, int> secondary;
std::vector<std::string> secondary_array =
{
	"Maverick-A2",
	"USR",
	"L115",
	"Lynx",
	"VKS"
};

std::unordered_map<std::string, std::string> gamemode;
std::vector<std::string> gamemode_array =
{
	"Default",
	"SND",
	"SNR",
	"FFA",
	"Dropzone"
};

std::unordered_map<std::string, std::string> canswap;
std::vector<std::string> canswap_array =
{
	"None",
	"Current Weapon",
	"All"
};

std::unordered_map<std::string, std::string> drop;
std::vector<std::string> drop_array =
{
	"Current Weapon",
	"Riotshield",
	"Minigun"
};

std::unordered_map<std::string, int> viewmodels;
std::vector<std::string> viewmodels_array =
{
	"Captain Price",
	"Juggernaut",
	"Default"
};

std::unordered_map<std::string, std::string> killstreak;
std::vector<std::string> killstreak_array =
{
	"SAT COM",//"uplink_support"
	"Care Package", //"airdrop_assault"
	"Ammo Crate", //"deployable_ammo"
	"IMS", //"ims"
	"Guard Dog", //"guard_dog"
	"Sentry Turret", //"sentry"
	"Trinity Rockets", //"drone_hive"
	"Maniac", //"airdrop_juggernaut_maniac"
	"Juggernaut", //"airdrop_juggernaut"
	"Helo Scout", //"heli_sniper"
	"Nuke", //"nuke"
	"Gryphon" //"vanguard"
};

void Phantom::init()
{
	if (secondary.empty())
	{
		secondary["Maverick-A2"] = 0x59;
		secondary["USR"] = 0x37;
		secondary["L115"] = 0x36;
		secondary["Lynx"] = 0x38;
		secondary["VKS"] = 0x35;
	}

	if (gamemode.empty())
	{
		gamemode["Default"] = "sr";
		gamemode["SND"] = "sd";
		gamemode["SNR"] = "sr";
		gamemode["FFA"] = "dm";
		gamemode["Dropzone"] = "grnd";
	}

	if (drop.empty())
	{
		drop["Current Weapon"] = "Current Weapon";
		drop["Riotshield"] = "Riotshield";
		drop["Minigun"] = "Minigun";
	}

	if (viewmodels.empty())
	{
		viewmodels["Captain Price"] = 0x43;
		viewmodels["Juggernaut"] = 0x44;
		viewmodels["Default"] = 0x45;
	}

	if (killstreak.empty())
	{
		killstreak["SAT COM"] = "uplink_support";
		killstreak["Care Package"] = "airdrop_assault";
		killstreak["Ammo Crate"] = "deployable_ammo";
		killstreak["IMS"] = "ims";
		killstreak["Guard Dog"] = "guard_dog";
		killstreak["Sentry Turret"] = "sentry";
		killstreak["Trinity Rockets"] = "drone_hive";
		killstreak["Maniac"] = "airdrop_juggernaut_maniac";
		killstreak["Juggernaut"] = "airdrop_juggernaut";
		killstreak["Helo Scout"] = "heli_sniper";
		killstreak["Nuke"] = "nuke";
		killstreak["Gryphon"] = "vanguard";
	}

	if (!PH.disable_branding)
	{
		const char* text;
		if(PH.open)
			text = "scroll \x05 \x06 | \x14 \x15 \x16 \x17 | close \x11 | select \x03";
		else
			text = "press \x05 + \x11 to open phantom package";

		R_AddCmdDrawText(text, strlen(text), R_RegisterFont("fonts/normalfont"), 5, cgDC->height - 5, .55f, .55f, 0.f, white, 3);
	}

	if (PH.open)
		PH.menu();


	if (!CL_LocalClientIsInGame(0))
		PH.buttons();
}

void Drawline(float x, float y, float x2, float y2, float* color, float size)
{
	float delta[3];

	delta[0] = x - x2;
	delta[1] = y - y2;

	float angle = atan2(delta[1], delta[0]) * (180 / 3.141592654f);
	float length = sqrtf(delta[0] * delta[0] + delta[1] * delta[1]);

	float coords[2];
	coords[0] = x2 + ((delta[0] - length) / 2);
	coords[1] = y2 + (delta[1] / 2);

	CG_DrawRotatedPic(Scr_GetActivePlacement(0), coords[0], coords[1], length, size, angle, color, Material_RegisterHandle("white"));
}

void draw_check(float x, float y, float w, float h, float* color) // credits to rokko
{
	Drawline(x + 2, y + (h / 1.95), x + (w / 2), y + h - 2, color, 2);
	Drawline(x + (w / 2), y + h - 2, x + (w)-2, y - 2, color, 2);
}

void Phantom::AddVoid(const char* text, const char* desc, std::function<void()> function)
{
	PH.maxScroll++;
	bool hovered = false;
	auto font = R_RegisterFont("fonts/normalfont");

	if (PH.scroll <= PH.maxOptions && PH.maxScroll <= PH.maxOptions)
	{
		if (PH.scroll == PH.maxScroll)
		{
			R_AddCmdDrawStretchPic((cgDC->width / 2) - 250, 203 + (PH.maxScroll * (font->pixelHeight * .65f)), 485, 25, 0, 0, 1, 1, maincolor, Material_RegisterHandle("white"));

			hovered = true;
		}

		R_AddCmdDrawText(text, strlen(text), font, hovered ? (cgDC->width / 2) - 235 : (cgDC->width / 2) - 245, 226 + (PH.maxScroll * (font->pixelHeight * .65f)), .55f, .55f, 0.f, white, 0);
	}
	else if ((PH.maxScroll > (PH.scroll - PH.maxOptions)) && PH.maxScroll <= PH.scroll)
	{
		if (scroll == maxScroll)
		{
			R_AddCmdDrawStretchPic((cgDC->width / 2) - 250, 203 + ((PH.maxScroll - (PH.scroll - PH.maxOptions)) * (font->pixelHeight * .65f)), 485, 25, 0, 0, 1, 1, maincolor, Material_RegisterHandle("white"));

			hovered = true;
		}

		R_AddCmdDrawText(text, strlen(text), font, hovered ? (cgDC->width / 2) - 235 : (cgDC->width / 2) - 245, 226 + ((PH.maxScroll - (PH.scroll - PH.maxOptions)) * (font->pixelHeight * .65f)), .55f, .55f, 0.f, white, 0);
	}

	if (hovered)
	{
		PH.can_tab_scroll = true;
		PH.function = function; 
		PH.description = desc;
	}
}

void Phantom::AddInt(const char* text, int min, int max, int step, int& var, const char* desc, std::function<void()> function)
{
	PH.maxScroll++;
	bool hovered = false;
	auto font = R_RegisterFont("fonts/normalfont");
	auto var_text = Utils::va("%i", var);
	auto var_width = R_GetTextWidth(var_text, strlen(var_text), font) * .55f;

	if (PH.scroll <= PH.maxOptions && PH.maxScroll <= PH.maxOptions)
	{
		if (PH.scroll == PH.maxScroll)
		{
			R_AddCmdDrawStretchPic((cgDC->width / 2) - 250, 203 + (PH.maxScroll * (font->pixelHeight * .65f)), 485, 25, 0, 0, 1, 1, maincolor, Material_RegisterHandle("white"));

			hovered = true;
		}

		R_AddCmdDrawText(text, strlen(text), font, hovered ? (cgDC->width / 2) - 235 : (cgDC->width / 2) - 245, 226 + (PH.maxScroll * (font->pixelHeight * .65f)), .55f, .55f, 0.f, white, 0);
		R_AddCmdDrawText(var_text, strlen(var_text), font, ((cgDC->width / 2) + 225) - var_width, 226 + (PH.maxScroll * (font->pixelHeight * .65f)), .55f, .55f, 0.f, white, 0);
	}
	else if ((PH.maxScroll > (PH.scroll - PH.maxOptions)) && PH.maxScroll <= PH.scroll)
	{
		if (scroll == maxScroll)
		{
			R_AddCmdDrawStretchPic((cgDC->width / 2) - 250, 203 + ((PH.maxScroll - (PH.scroll - PH.maxOptions)) * (font->pixelHeight * .65f)), 485, 25, 0, 0, 1, 1, maincolor, Material_RegisterHandle("white"));
			hovered = true;
		}

		R_AddCmdDrawText(text, strlen(text), font, hovered ? (cgDC->width / 2) - 235 : (cgDC->width / 2) - 245, 226 + ((PH.maxScroll - (PH.scroll - PH.maxOptions)) * (font->pixelHeight * .65f)), .55f, .55f, 0.f, white, 0);
		R_AddCmdDrawText(var_text, strlen(var_text), font, ((cgDC->width / 2) + 225) - var_width, 226 + ((PH.maxScroll - (PH.scroll - PH.maxOptions)) * (font->pixelHeight * .65f)), .55f, .55f, 0.f, white, 0);
	}

	if (hovered)
	{
		PH.can_tab_scroll = false;
		PH.description = desc;
		PH.function = function;

		if (!CL_LocalClientIsInGame(0))
		{
			if (wait > 30)
			{
				if (GetAsyncKeyState(VK_LEFT) || Key_IsDown(gamepad->Left))
				{
					if (var > min)
						var -= step;

					wait = 0;
				}

				if (GetAsyncKeyState(VK_RIGHT) || Key_IsDown(gamepad->Right))
				{
					if (var < max)
						var += step;

					wait = 0;
				}
			}
		}
		else
		{
			if (wait > 5)
			{
				if (GetAsyncKeyState(VK_LEFT) || Key_IsDown(gamepad->Left))
				{
					if (var > min)
						var -= step;

					wait = 0;
				}

				if (GetAsyncKeyState(VK_RIGHT) || Key_IsDown(gamepad->Right))
				{
					if (var < max)
						var += step;

					wait = 0;
				}
			}
		}
	}
}

void Phantom::AddBoolean(const char* text, bool& var, const char* desc, std::function<void()> function)
{
	PH.maxScroll++;
	bool hovered = false;
	auto font = R_RegisterFont("fonts/normalfont");
	auto var_text = Utils::va("%i", var);
	auto var_width = R_GetTextWidth(var_text, strlen(var_text), font) * .55f;

	if (PH.scroll <= PH.maxOptions && PH.maxScroll <= PH.maxOptions)
	{
		if (PH.scroll == PH.maxScroll)
		{
			R_AddCmdDrawStretchPic((cgDC->width / 2) - 250, 203 + (PH.maxScroll * (font->pixelHeight * .65f)), 485, 25, 0, 0, 1, 1, maincolor, Material_RegisterHandle("white"));

			hovered = true;
		}

		R_AddCmdDrawStretchPic(((cgDC->width / 2) + 227) - 15, 208 + (PH.maxScroll * (font->pixelHeight * .65f)), 15, 15, 0, 0, 1, 1, black, Material_RegisterHandle("white"));

		if (var)
		{
			draw_check(((cgDC->width / 2) + 227) - 15, 208 + (PH.maxScroll * (font->pixelHeight * .65f)), 15, 15, maincolor);
		}
		R_AddCmdDrawText(text, strlen(text), font, hovered ? (cgDC->width / 2) - 235 : (cgDC->width / 2) - 245, 226 + (PH.maxScroll * (font->pixelHeight * .65f)), .55f, .55f, 0.f, white, 0);
	}
	else if ((PH.maxScroll > (PH.scroll - PH.maxOptions)) && PH.maxScroll <= PH.scroll)
	{
		if (scroll == maxScroll)
		{
			R_AddCmdDrawStretchPic((cgDC->width / 2) - 250, 203 + ((PH.maxScroll - (PH.scroll - PH.maxOptions)) * (font->pixelHeight * .65f)), 485, 25, 0, 0, 1, 1, maincolor, Material_RegisterHandle("white"));
			hovered = true;
		}

		R_AddCmdDrawStretchPic(((cgDC->width / 2) + 227) - 15, 208 + ((PH.maxScroll - (PH.scroll - PH.maxOptions)) * (font->pixelHeight * .65f)), 15, 15, 0, 0, 1, 1, black, Material_RegisterHandle("white"));

		if (var)
		{
			draw_check(((cgDC->width / 2) + 227) - 15, 208 + ((PH.maxScroll - (PH.scroll - PH.maxOptions)) * (font->pixelHeight * .65f)), 15, 15, maincolor);
		}

		R_AddCmdDrawText(text, strlen(text), font, hovered ? (cgDC->width / 2) - 235 : (cgDC->width / 2) - 245, 226 + ((PH.maxScroll - (PH.scroll - PH.maxOptions)) * (font->pixelHeight * .65f)), .55f, .55f, 0.f, white, 0);
	}

	if (hovered)
	{
		PH.can_tab_scroll = true;
		PH.description = desc;
		PH.function = function;
		//if (!CL_LocalClientIsInGame(0))
		//{
		//	if (wait > 30)
		//	{
		//		if (GetAsyncKeyState(VK_SPACE))
		//		{
		//			var = !var;
		//			wait = 0;
		//		}
		//	}
		//}
		//else
		//{
		//	if (wait > 5)
		//	{
		//		if (GetAsyncKeyState(VK_SPACE))
		//		{
		//			var = !var;
		//			wait = 0;
		//		}
		//	}
		//}
	}
}

void Phantom::AddString(const char* text, std::vector<std::string> var, int& _, const char* desc, std::function<void()> function)
{
	PH.maxScroll++;
	bool hovered = false;
	auto font = R_RegisterFont("fonts/normalfont");
	auto var_width = R_GetTextWidth(var[_].data(), strlen(var[_].data()), font) * .55f;

	if (PH.scroll <= PH.maxOptions && PH.maxScroll <= PH.maxOptions)
	{
		if (PH.scroll == PH.maxScroll)
		{
			R_AddCmdDrawStretchPic((cgDC->width / 2) - 250, 203 + (PH.maxScroll * (font->pixelHeight * .65f)), 485, 25, 0, 0, 1, 1, maincolor, Material_RegisterHandle("white"));

			hovered = true;
		}

		R_AddCmdDrawText(var[_].data(), strlen(var[_].data()), font, ((cgDC->width / 2) + 225) - var_width, 226 + (PH.maxScroll * (font->pixelHeight * .65f)), .55f, .55f, 0.f, white, 0);

		R_AddCmdDrawText(text, strlen(text), font, hovered ? (cgDC->width / 2) - 235 : (cgDC->width / 2) - 245, 226 + (PH.maxScroll * (font->pixelHeight * .65f)), .55f, .55f, 0.f, white, 0);
	}
	else if ((PH.maxScroll > (PH.scroll - PH.maxOptions)) && PH.maxScroll <= PH.scroll)
	{
		if (scroll == maxScroll)
		{
			R_AddCmdDrawStretchPic((cgDC->width / 2) - 250, 203 + ((PH.maxScroll - (PH.scroll - PH.maxOptions)) * (font->pixelHeight * .65f)), 485, 25, 0, 0, 1, 1, maincolor, Material_RegisterHandle("white"));
			hovered = true;
		}

		R_AddCmdDrawText(var[_].data(), strlen(var[_].data()), font, ((cgDC->width / 2) + 225) - var_width, 226 + ((PH.maxScroll - (PH.scroll - PH.maxOptions)) * (font->pixelHeight * .65f)), .55f, .55f, 0.f, white, 0);
		
		R_AddCmdDrawText(text, strlen(text), font, hovered ? (cgDC->width / 2) - 235 : (cgDC->width / 2) - 245, 226 + ((PH.maxScroll - (PH.scroll - PH.maxOptions)) * (font->pixelHeight * .65f)), .55f, .55f, 0.f, white, 0);
	}

	if (hovered)
	{
		PH.description = desc;
		PH.function = function;
		PH.can_tab_scroll = false;
		if (!CL_LocalClientIsInGame(0))
		{
			if (wait > 30)
			{
				if (GetAsyncKeyState(VK_LEFT) || Key_IsDown(gamepad->Left))
				{
					_--;
					if (_ < 0)
						_ = var.size() - 1;

					wait = 0;
				}

				if (GetAsyncKeyState(VK_RIGHT) || Key_IsDown(gamepad->Right))
				{
					_++;
					if (_ > var.size() - 1)
						_ = 0;

					wait = 0;
				}
			}
		}
		else
		{
			if (wait > 5)
			{
				if (GetAsyncKeyState(VK_LEFT) || Key_IsDown(gamepad->Left))
				{
					_--;
					if (_ < 0)
						_ = var.size() - 1;

					wait = 0;
				}

				if (GetAsyncKeyState(VK_RIGHT) || Key_IsDown(gamepad->Right))
				{
					_++;
					if (_ > var.size() - 1)
						_ = 0;

					wait = 0;
				}
			}
		}
	}
}

void Phantom::menu()
{
	int menu_height = 300;
	int menu_width = 500;
	int menu_x = (cgDC->width / 2) - menu_width / 2;
	int tab_size = menu_width / 4;

	auto font = R_RegisterFont("fonts/normalfont");

	int sizeHeight = (maxScroll > maxOptions) ? 184 : 2 + (maxScroll * (font->pixelHeight * .65f));

	float y_state = (float)(PH.scroll - 1) / (float)((PH.maxScroll - 1));
	
	auto menu_text = "Phantom";
	auto menu_text_width = R_GetTextWidth(menu_text, strlen(menu_text), font) * .55f;

	auto text_scroll = Utils::va("%i/%i", PH.scroll, PH.maxScroll);
	auto text_scroll_width = R_GetTextWidth(text_scroll, strlen(text_scroll), font) * .55f;

	R_AddCmdDrawStretchPic(menu_x, 150, menu_width, (maxScroll > maxOptions) ? menu_height : 117 + (maxScroll * (font->pixelHeight * .65f)), 0, 0, 1, 1, grey1, (PH.current == 4 && PH.scroll > 1) ? get_map_shader() : Material_RegisterHandle("white")); // background
	R_AddCmdDrawStretchPic(menu_x, 150, menu_width, 2, 0, 0, 1, 1, maincolor, Material_RegisterHandle("white")); // top
	R_AddCmdDrawStretchPic(menu_x, (maxScroll > maxOptions) ? 150 + menu_height - 2 : (267 + (maxScroll * (font->pixelHeight * .65f))) - 2, menu_width, 2, 0, 0, 1, 1, maincolor, Material_RegisterHandle("white")); // bottom
	R_AddCmdDrawStretchPic(menu_x, (maxScroll > maxOptions) ? 150 + menu_height - 35 : (267 + (maxScroll * (font->pixelHeight * .65f))) - 35, menu_width, 2, 0, 0, 1, 1, maincolor, Material_RegisterHandle("white")); // bottom sep
	R_AddCmdDrawStretchPic(menu_x, 180, menu_width, 2, 0, 0, 1, 1, maincolor, Material_RegisterHandle("white")); // top sep
	R_AddCmdDrawStretchPic(menu_x, 220, menu_width, 2, 0, 0, 1, 1, maincolor, Material_RegisterHandle("white")); // tab sep
	R_AddCmdDrawText(menu_text, strlen(menu_text), font, (menu_x) + 5, 150 + 25, .55f, .55f, 0.f, white, 0); // Title
	R_AddCmdDrawText(text_scroll, strlen(text_scroll), font, ((menu_x) + menu_width) - text_scroll_width - 5, 150 + 25, .55f, .55f, 0.f, white, 0); // Scroller / Size of Menu 

	if(PH.current != 4 && PH.current != 5 && PH.current != 6)
		R_AddCmdDrawStretchPic((menu_x)+(PH.current * tab_size), 180, tab_size, 40, 0, 0, 1, 1, maincolor, Material_RegisterHandle("white")); // scroller bar
	
	R_AddCmdDrawText(PH.description.data(), strlen(PH.description.data()), font, (cgDC->width / 2) - 245, (maxScroll > maxOptions) ? 445 : 257 + (maxScroll * (font->pixelHeight * .65f)), .55f, .55f, 0.f, white, 0);

	R_AddCmdDrawStretchPic(((cgDC->width / 2) - 25) + 260, 226, 15, sizeHeight, 0, 0, 1, 1, grey2, Material_RegisterHandle("white")); // scrollbar options sec
	R_AddCmdDrawStretchPic((((cgDC->width / 2) - 25) + 260) + (15 / 2) - 3, 226 + 3 + (y_state * (sizeHeight - 20)), 6, 15, 0, 0, 1, 1, grey3, Material_RegisterHandle("white")); // scrollbar options sec

	PH.count = 0;
	R_AddCmdDrawText("Matchmaking", strlen("Matchmaking"), font, ((menu_x)) - (R_GetTextWidth("Matchmaking", strlen("Matchmaking"), font) * .55f) / 2 + tab_size / 2 + (PH.count++ * tab_size), 210, .55f, .55f, 0.f, white, 3);
	R_AddCmdDrawText("Game", strlen("Game"), font, ((menu_x)) - (R_GetTextWidth("Game", strlen("Game"), font) * .55f) / 2 + tab_size / 2 + (PH.count++ * tab_size), 210, .55f, .55f, 0.f, white, 3);
	R_AddCmdDrawText("Self", strlen("Self"), font, ((menu_x)) - (R_GetTextWidth("Self", strlen("Self"), font) * .55f) / 2 + tab_size / 2 + (PH.count++ * tab_size), 210, .55f, .55f, 0.f, white, 3);
	R_AddCmdDrawText("Account", strlen("Account"), font, ((menu_x)) - (R_GetTextWidth("Account", strlen("Account"), font) * .55f) / 2 + tab_size / 2 + (PH.count++ * tab_size), 210, .55f, .55f, 0.f, white, 3);

	PH.maxScroll = 0;
	switch (PH.current)
	{
	case 0:
		PH.AddBoolean("Force Host", PH.forcehost, "Force Host of Lobbies.", []() {
			bool boolean = PH.forcehost;
			if (boolean == true)
			{
				Hook::set<int16_t>(0x1402DC5EE, 0x7E04);
				Hook::set<int8_t>(0x1402DD890, 0x74);
				Hook::set<int8_t>(0x1402E66E8, 0x74);
				Dvar_FindVar("pt_connectTimeout")->current.integer = Dvar_FindVar("pt_connectTimeout")->reset.integer;
				Dvar_FindVar("pt_searchConnectAttempts")->current.integer = Dvar_FindVar("pt_searchConnectAttempts")->reset.integer;
				PH.forcehost = false;
			}
			else if(boolean == false)
			{
				Hook::nop(0x1402DC5EE, 2);
				Hook::set<int8_t>(0x1402DD890, 0x73);
				Hook::set<int8_t>(0x1402E66E8, 0x75);
				Dvar_FindVar("pt_connectTimeout")->current.integer = 1;
				Dvar_FindVar("pt_searchConnectAttempts")->current.integer = 1;
				PH.forcehost = true;
			}
			});
		//PH.AddBoolean("Disable DLC", disableDLC, "Disable search for DLC Maps.", []() {
		//	});
		PH.AddInt("Max Clients", 2, 18, 1, maxclients, "Set Maximum Lobby Clients.", [&]() { 
			*(int8_t*)0x14782ACDC = 18; // TDM
			set_max_players(0x147812067, maxclients);

			*(int8_t*)0x14782BA5C = 18; // FFA
			set_max_players(0x147812276, maxclients);

			*(int8_t*)0x14782E12C = 18; // SND
			set_max_players(0x1478130C6, maxclients);

			*(int8_t*)0x14782AE8C = 18; // Variety Mosh Pit
			set_max_players(0x1478120B4, maxclients);

			*(int8_t*)0x14782B8AC = 18; // Drop Zone
			set_max_players(0x1478121CA, maxclients);
			});
		PH.AddInt("Min Clients", 0, 18, 1, minclients, "Set Minimum Lobby Clients.", [&]() {
			auto party_minplayers = Dvar_FindVar("party_minplayers");

			party_minplayers->current.integer = minclients;
			party_minplayers->reset.integer = minclients;
			});
		PH.AddString("Change Gamemode", gamemode_array, gamemode_VAR, "Set Lobby Gamemode.", []() {
			auto g_gametype = Dvar_FindVar("g_gametype");
			auto ui_gametype = Dvar_FindVar("ui_gametype");

			g_gametype->current.string = gamemode[gamemode_array[gamemode_VAR]].data();
			g_gametype->reset.string = gamemode[gamemode_array[gamemode_VAR]].data();

			ui_gametype->current.string = gamemode[gamemode_array[gamemode_VAR]].data();
			ui_gametype->reset.string = gamemode[gamemode_array[gamemode_VAR]].data();
			});
		PH.AddVoid("Change Map", "Set Lobby Map.", []() {
			PH.current = 4;
			});
		PH.AddVoid("Force Start", "Force Start the Game. (Teams need to be balanced)", []() {
			auto party_maxTeamDiff = Dvar_FindVar("party_maxTeamDiff");
			party_maxTeamDiff->current.integer = 18;

			auto party_minplayers = Dvar_FindVar("party_minplayers");
			party_minplayers->current.integer = 1;

			auto pt_gameStartTimerLength = Dvar_FindVar("pt_gameStartTimerLength");
			pt_gameStartTimerLength->current.integer = 1;

			auto pt_pregameStartTimerLength = Dvar_FindVar("pt_pregameStartTimerLength");
			pt_pregameStartTimerLength->current.integer = 1;
			});
		PH.AddVoid("Kick Menu", "Kick Players From The Game.", []() {
			PH.current = 6;
			});
		//PH.AddVoid("Disconnect", "Disconnect From The Game.", []() {
		//	Cmd_ExecuteSingleCommand(0, 0, "disconnect");
		//	});
		break;
	case 1:
		PH.AddBoolean("Prevent Enemy Forfeit", Dvar_FindVar("preventenemyforfeit")->current.enabled, "Spawn a bot to prevent enemy forfeit.", [&]() {
			Dvar_FindVar("preventenemyforfeit")->current.enabled = !Dvar_FindVar("preventenemyforfeit")->current.enabled;
			});
		PH.AddBoolean("Freeze Bots Controls", Dvar_FindVar("freezebots")->current.enabled, "Disable bot systems.", [&]() {
			Dvar_FindVar("freezebots")->current.enabled = !Dvar_FindVar("freezebots")->current.enabled;
			});
		PH.AddVoid("Teleport Bot To Crosshair", "Teleport the bot to your crosshairs.", [&]() {
			vec3_t neworigin = Phantom::bullettrace();
			gentity_s* self = &g_entities[cgArray->clientNum];
			for (int i = 0; i < 11; i++)
			{
				gentity_s* ent = &g_entities[i];
				if (!ent)
					continue;

				if (!ent->client)
					continue;

				if (!Phantom::IsPlayerBot(i))
					continue;

				ent->client->ps.origin = neworigin;
			}
			});
		PH.AddBoolean("Change Class Whenever", Dvar_FindVar("change_class_whenever")->current.enabled, "Change class anytime.", [&]() {
			Dvar_FindVar("change_class_whenever")->current.enabled = !Dvar_FindVar("change_class_whenever")->current.enabled;
			});
		PH.AddBoolean("Soft Lands", PH.sv_softlands, "Enable Always Soft Land.", [&]() {

			PH.sv_softlands = !PH.sv_softlands;
			});
		PH.AddBoolean("Always Alt Swap", Dvar_FindVar("alwaysalt")->current.enabled, "Always alternate weapon switch.", [&]() {
			Dvar_FindVar("alwaysalt")->current.enabled = !Dvar_FindVar("alwaysalt")->current.enabled;
			});
		PH.AddBoolean("Disable Quick Switch", Dvar_FindVar("neveralt")->current.enabled, "Disables alternate weapon switch.", [&]() {
			Dvar_FindVar("neveralt")->current.enabled = !Dvar_FindVar("neveralt")->current.enabled;
			});
		PH.AddBoolean("MW2 Mechanics", Dvar_FindVar("mw2mechanics")->current.enabled, "Enable glides, still swaps, etc...", [&]() {
			Dvar_FindVar("mw2mechanics")->current.enabled = !Dvar_FindVar("mw2mechanics")->current.enabled;
			});
		PH.AddBoolean("Disable Enemy Bomb", Dvar_FindVar("disablebomb")->current.enabled, "Disable the ability to pickup the bomb for the enemy team.", [&]() {
			Dvar_FindVar("disablebomb")->current.enabled = !Dvar_FindVar("disablebomb")->current.enabled;
			});
		PH.AddBoolean("Disable Fall Damage", Dvar_FindVar("prevent_falldamage")->current.enabled, "Disables all falling damage.", [&]() {
			Dvar_FindVar("prevent_falldamage")->current.enabled = !Dvar_FindVar("prevent_falldamage")->current.enabled;
			});
		PH.AddBoolean("Miniscule Health", Dvar_FindVar("miniscule_health")->current.enabled, "Enemy team has miniscule health.", [&]() {
			Dvar_FindVar("miniscule_health")->current.enabled = !Dvar_FindVar("miniscule_health")->current.enabled;
			});
		PH.AddBoolean("Instashoot", PH.g_instantshoots, "Instashoots.", [&]() {
			PH.g_instantshoots = !PH.g_instantshoots;
			});
		PH.AddBoolean("Always Mala", PH.cl_alwaysmala, "Always mala.", [&]() {
			PH.cl_alwaysmala = !PH.cl_alwaysmala;
			});
		PH.AddInt("Max FPS", 0, 333, 1, maxfps, "Set maximum frames per second allowed.", []() {
			Dvar_FindVar("com_maxfps")->current.integer = maxfps;
			});
		PH.AddBoolean("Enable Knife Lunges", Dvar_FindVar("g_enableslides")->current.enabled, "Enable early patch knife lunges.", [&]() {
			bool boolean = Dvar_FindVar("g_enableslides")->current.enabled;
			if (boolean == true)
			{
				Hook::set<int16_t>(0x140222D6C, 0x0776);
				Hook::set<int16_t>(0x140222D6E, 0xC7434000004842);
				Dvar_FindVar("g_enableslides")->current.enabled = false;
			}
			else if(boolean == false)
			{
				Hook::nop(0x140222D6C, 2);
				Hook::nop(0x140222D6E, 7);
				Dvar_FindVar("g_enableslides")->current.enabled = true;
			}
		});
		PH.AddBoolean("Enable Elvators", PH.g_enableElevators, "Enable depatch elevators.", [&]() {
			bool boolean = PH.g_enableElevators;
			if (boolean == true)
			{
				Hook::set<int16_t>(0x140221F9B, 0x7568);
				Hook::set<int16_t>(0x140222003, 0x4274);
				Hook::set<int16_t>(0x14021F0ED, 0x7506);
				PH.g_enableElevators = false;
			}
			else if (boolean == false)
			{
				Hook::set<int16_t>(0x140221F9B, 0x9090);
				Hook::set<int16_t>(0x140222003, 0x42EB);
				Hook::set<int16_t>(0x14021F0ED, 0x9090);
				PH.g_enableElevators = true;
			}
			});
		PH.AddBoolean("Enable Bounces", PH.g_enableBounces, "Enable depatch bounces.", [&]() {
			bool boolean = PH.g_enableBounces;
			if (boolean == true)
			{
				Hook::set<int16_t>(0x140229009, 0xAD75);
				Hook::set<float>(0x140826010, 0.30000001);
				PH.g_enableBounces = false;
			}
			else if (boolean == false)
			{
				Hook::set<int16_t>(0x140229009, 0x9090);
				Hook::set<float>(0x140826010, 0.05);
				PH.g_enableBounces = true;
			}
			});
		PH.AddBoolean("Climb Everything", PH.g_climbEverything, "Enable Climbing all surfaces like ladders.", [&]() {
			PH.g_climbEverything = !PH.g_climbEverything;
			});
		break;
	case 2:
		PH.AddVoid("Refill Weapon", "Refill current weapon.", []() {
			auto Weapon = GS.CallScript(GetMethod("getcurrentweapon"), cgArray->clientNum, ClassNum::CLASS_NUM_ENTITY, 0);
			param::param(SL_ConvertToString(Weapon.u.stringValue));
			GS.CallScript(GetMethod("givemaxammo"), cgArray->clientNum, ClassNum::CLASS_NUM_ENTITY, 1);
		});
		PH.AddVoid("Refill Equipment", "Refill both equipment slots to 2", []() {
			*(int*)0x14444D458 = 0x02;
			*(int*)0x14444D448 = 0x02;
			});
		PH.AddString("Always Canswap", canswap_array, canswap_VAR, "Drop a canswap.", []() {
			if (canswap[canswap_array[canswap_VAR]] == "Current Weapon")
			{
				auto Weapon = GS.CallScript(GetMethod("getcurrentweapon"), cgArray->clientNum, ClassNum::CLASS_NUM_ENTITY, 0);
				PH.CanswapType = SL_ConvertToString(Weapon.u.stringValue);
				PH.AlwaysCanswap = true;
			}
			else if (canswap[canswap_array[canswap_VAR]] == "All")
			{
				PH.CanswapType = "All";
				PH.AlwaysCanswap = true;
			}
			else if (canswap[canswap_array[canswap_VAR]] == "None")
			{
				PH.CanswapType = "None";
				PH.AlwaysCanswap = false;
			}
			});
		PH.AddBoolean("Always Barrel Roll", PH.always_broll, "Weapon change barrel roll.", [&]() {
			PH.always_broll = !PH.always_broll;
			});
		PH.AddVoid("Set AK-47", "Sets the Base Honey Badger to the AK-47", [&]() {
			weaponCompleteDef* ak47 = NULL;
			ak47 = Phantom::get_weapon_from_weapondef("destructible_toy");
			weaponCompleteDef* current = NULL;
			current = Phantom::get_weapon_from_weapondef("iw6_honeybadger_mp");
			weaponCompleteDef* mk14 = NULL;
			mk14 = Phantom::get_weapon_from_weapondef("iw6_mk14_mp");

			current->SzxAnim->pulloutFirst = mk14->SzxAnim->pulloutFirst;
			current->weapDef->gunXModel = ak47->weapDef->gunXModel;
			});
		PH.AddString("Drop", drop_array, drop_VAR, "Drop a canswap.", []() {
			if (drop[drop_array[drop_VAR]] == "Current Weapon")
			{
				auto Weapon = GS.CallScript(GetMethod("getcurrentweapon"), 0, ClassNum::CLASS_NUM_ENTITY, 0);

				Scr_AddString(SL_ConvertToString(Weapon.u.stringValue));
				GS.CallScript(GetMethod("dropitem"), cgArray->clientNum, ClassNum::CLASS_NUM_ENTITY, 1);
			}
			else if (drop[drop_array[drop_VAR]] == "Riotshield")
			{
				Scr_AddString("iw6_riotshield_mp");
				GS.CallScript(GetMethod("giveweapon"), cgArray->clientNum, ClassNum::CLASS_NUM_ENTITY, 1);

				Scr_AddString("iw6_riotshield_mp");
				GS.CallScript(GetMethod("dropitem"), cgArray->clientNum, ClassNum::CLASS_NUM_ENTITY, 1);
			}
			else if (drop[drop_array[drop_VAR]] == "Minigun")
			{
				Scr_AddString("iw6_minigun_mp");
				GS.CallScript(GetMethod("giveweapon"), cgArray->clientNum, ClassNum::CLASS_NUM_ENTITY, 1);

				Scr_AddString("iw6_minigun_mp");
				GS.CallScript(GetMethod("dropitem"), cgArray->clientNum, ClassNum::CLASS_NUM_ENTITY, 1);
			}
			});
		PH.AddString("Killstreak", killstreak_array, killstreak_VAR, "Give a killstreak.", []() {
			const auto pos = Scr_GetFunctionHandle("maps/mp/killstreaks/_killstreaks", "_ID15602");

			if (!pos)
				return;

			Scr_AddString(killstreak[killstreak_array[killstreak_VAR]].data());

			Scr_ExecEntThread(&g_entities[cgArray->clientNum], pos, 1);
			Scr_ClearOutParams();
			});
		break;
	case 3:
		PH.AddVoid("Unlock All", "Unlock All ( Warning; you can get VAC banned )", [&]() {
			unlock_all_multiplayer();
			unlock_all_challenges();
			unlock_past_title_backgrounds();

			LiveStorage_StatsWriteNeeded(0); // needed to stick stats
			});
		PH.AddInt("Prestige", 0, 10, 1, prestige, "Set Prestige Level.", [&]() {
			const auto persistent_data_buffer{ LiveStorage_GetPersistentDataBuffer(0) };
			LiveStorage_PlayerDataSetReservedInt(persistent_data_buffer, "prestigeLevel", prestige, 0, STATSGROUP_RANKED);
			LiveStorage_StatsWriteNeeded(0); // needed to stick stats
		});
		PH.AddString("Secondary", secondary_array, secondary_VAR, "Set Class 1 Secondary.", [&]() {
			*(int8_t*)(0x14459F560) = secondary[secondary_array[secondary_VAR]];
			LiveStorage_StatsWriteNeeded(0); // needed to stick stats
		});
		break;
	case 4:
		PH.AddVoid("Bonus Maps", "Choose A Bonus Map.", []() {
			PH.current = 0; // go back to matchmaking window
			});
		PH.AddVoid("Prison Break", "Choose A Map.", []() {
			auto ui_mapname = Dvar_FindVar("ui_mapname");
			PH.current = 0; // go back to matchmaking window
			ui_mapname->current.string = "mp_prisonbreak";
			});
		PH.AddVoid("Octane", "Choose A Map.", []() {
			auto ui_mapname = Dvar_FindVar("ui_mapname");
			PH.current = 0; // go back to matchmaking window
			ui_mapname->current.string = "mp_dart";
			});
		PH.AddVoid("Tremor", "Choose A Map.", []() {
			auto ui_mapname = Dvar_FindVar("ui_mapname");
			PH.current = 0; // go back to matchmaking window
			ui_mapname->current.string = "mp_lonestar";
			});
		PH.AddVoid("Freight", "Choose A Map.", []() {
			auto ui_mapname = Dvar_FindVar("ui_mapname");
			PH.current = 0; // go back to matchmaking window
			ui_mapname->current.string = "mp_frag";
			});
		PH.AddVoid("Whiteout", "Choose A Map.", []() {
			auto ui_mapname = Dvar_FindVar("ui_mapname");
			PH.current = 0; // go back to matchmaking window
			ui_mapname->current.string = "mp_snow";
			});
		PH.AddVoid("Stormfront", "Choose A Map.", []() {
			auto ui_mapname = Dvar_FindVar("ui_mapname");
			PH.current = 0; // go back to matchmaking window
			ui_mapname->current.string = "mp_fahrenheit";
			});
		PH.AddVoid("Siege", "Choose A Map.", []() {
			auto ui_mapname = Dvar_FindVar("ui_mapname");
			PH.current = 0; // go back to matchmaking window
			ui_mapname->current.string = "mp_hashima";
			});
		PH.AddVoid("Warhawk", "Choose A Map.", []() {
			auto ui_mapname = Dvar_FindVar("ui_mapname");
			PH.current = 0; // go back to matchmaking window
			ui_mapname->current.string = "mp_warhawk";
			});
		PH.AddVoid("Sovereign", "Choose A Map.", []() {
			auto ui_mapname = Dvar_FindVar("ui_mapname");
			PH.current = 0; // go back to matchmaking window
			ui_mapname->current.string = "mp_sovereign";
			});
		PH.AddVoid("Overlord", "Choose A Map.", []() {
			auto ui_mapname = Dvar_FindVar("ui_mapname");
			PH.current = 0; // go back to matchmaking window
			ui_mapname->current.string = "mp_zebra";
			});
		PH.AddVoid("Stonehaven", "Choose A Map.", []() {
			auto ui_mapname = Dvar_FindVar("ui_mapname");
			PH.current = 0; // go back to matchmaking window
			ui_mapname->current.string = "mp_skeleton";
			});
		PH.AddVoid("Chasm", "Choose A Map.", []() {
			auto ui_mapname = Dvar_FindVar("ui_mapname");
			PH.current = 0; // go back to matchmaking window
			ui_mapname->current.string = "mp_chasm";
			});
		PH.AddVoid("Flooded", "Choose A Map.", []() {
			auto ui_mapname = Dvar_FindVar("ui_mapname");
			PH.current = 0; // go back to matchmaking window
			ui_mapname->current.string = "mp_flooded";
			});
		PH.AddVoid("Strikezone", "Choose A Map.", []() {
			auto ui_mapname = Dvar_FindVar("ui_mapname");
			PH.current = 0; // go back to matchmaking window
			ui_mapname->current.string = "mp_strikezone";
			});
		PH.AddVoid("Free Fall", "Choose A Map.", []() {
			auto ui_mapname = Dvar_FindVar("ui_mapname");
			PH.current = 0; // go back to matchmaking window
			ui_mapname->current.string = "mp_descent_new";
			});
		break;
	case 6:
		for (int i = 0; i < 11; i++)
		{
			if (!&g_entities[i])
				continue;

			if (!&g_entities[i].client)
				continue;

			if (isConnected(i))
			{
				char out[37];
				snprintf(out, 37, "kick %s", g_entities[i].client->sess.newnetname);
				PH.AddVoid(g_entities[i].client->sess.newnetname, out, [i]() {
					SV_KickClientNum(i, "EXE_PLAYERKICKED");
					});
			}
		}
		break;
	}
}

void Phantom::buttons()
{
	wait++;
	if (wait > 10)
	{
		if (PH.open)
		{
			if (Key_IsDown(gamepad->LB))
			{
				scroll_[PH.current] = PH.scroll;
				PH.current--;
				if (PH.current < 0)
					PH.current = PH.count - 1;

				if (scroll_[PH.current] > 1)
					PH.scroll = scroll_[PH.current];
				else
					PH.scroll = 1;

				wait = 0;
			}

			if (Key_IsDown(gamepad->RB))
			{
				scroll_[PH.current] = PH.scroll;
				PH.current++;
				if (PH.current > PH.count - 1)
					PH.current = 0;

				if (scroll_[PH.current] > 1)
					PH.scroll = scroll_[PH.current];
				else
					PH.scroll = 1;

				wait = 0;
			}

			if (GetAsyncKeyState(VK_LEFT))
			{
				if (PH.can_tab_scroll)
				{
					scroll_[PH.current] = PH.scroll;
					PH.current--;
					if (PH.current < 0)
						PH.current = PH.count - 1;

					if (scroll_[PH.current] > 1)
						PH.scroll = scroll_[PH.current];
					else
						PH.scroll = 1;

					wait = 0;
				}
			}

			if (GetAsyncKeyState(VK_RIGHT))
			{
				if (PH.can_tab_scroll)
				{
					scroll_[PH.current] = PH.scroll;
					PH.current++;
					if (PH.current > PH.count - 1)
						PH.current = 0;

					if (scroll_[PH.current] > 1)
						PH.scroll = scroll_[PH.current];
					else
						PH.scroll = 1;

					wait = 0;
				}
			}

			if (GetAsyncKeyState(VK_UP) || Key_IsDown(gamepad->Up))
			{
				PH.scroll--;
				if (PH.scroll < 1)
					PH.scroll = PH.maxScroll;

				wait = 0;
			}

			if (GetAsyncKeyState(VK_DOWN) || Key_IsDown(gamepad->Down))
			{
				PH.scroll++;
				if (PH.scroll > PH.maxScroll)
					PH.scroll = 1;

				wait = 0;
			}

			if (GetAsyncKeyState(VK_SPACE) || Key_IsDown(gamepad->X))
			{
				PH.function();
				wait = 0;
			}

			if (GetAsyncKeyState(VK_INSERT) || Key_IsDown(gamepad->R3))
			{
				PH.open = false;

				wait = 0;
			}
		}
		else
		{
			if (GetAsyncKeyState(VK_INSERT) || Key_IsDown(gamepad->R3) && Key_IsDown(gamepad->LB))
			{
				PH.open = true;

				wait = 0;
			}
		}
	}
}

Material* Phantom::get_map_shader()
{
	switch(PH.current)
	{
	case 4:
		switch (PH.scroll)
		{
		case 2:
			return Material_RegisterHandle("preview_mp_prisonbreak");
			break;
		case 3:
			return Material_RegisterHandle("preview_mp_dart");
			break;
		case 4:
			return Material_RegisterHandle("preview_mp_lonestar");
			break;
		case 5:
			return Material_RegisterHandle("preview_mp_frag");
			break;
		case 6:
			return Material_RegisterHandle("preview_mp_snow");
			break;
		case 7:
			return Material_RegisterHandle("preview_mp_fahrenheit");
			break;
		case 8:
			return Material_RegisterHandle("preview_mp_hashima");
			break;
		case 9:
			return Material_RegisterHandle("preview_mp_warhawk");
			break;
		case 10:
			return Material_RegisterHandle("preview_mp_sovereign");
			break;
		case 11:
			return Material_RegisterHandle("preview_mp_zebra");
			break;
		case 12:
			return Material_RegisterHandle("preview_mp_skeleton");
			break;
		case 13:
			return Material_RegisterHandle("preview_mp_chasm");
			break;
		case 14:
			return Material_RegisterHandle("preview_mp_flooded");
			break;
		case 15:
			return Material_RegisterHandle("preview_mp_strikezone");
			break;
		case 16:
			return Material_RegisterHandle("preview_mp_descent_new");
			break;
		default:
			return Material_RegisterHandle("white");
		}
		break;
	}
}

void Phantom::set_max_players(int64_t address, int maxplayers)
{
	std::string _ = Utils::va("party_maxplayers %i;", maxplayers);
	memcpy((char*)address, _.c_str(), _.length());
}

void InvisibleKillStreaks()
{
	*(char*)0x14444D1CC = 0x06;
}

weaponCompleteDef* BG_GetWeaponDef(int index)
{
	return *(weaponCompleteDef**)(0x141734DE0 + (sizeof(intptr_t) * index));
}

weaponCompleteDef* Phantom::get_weapon_from_weapondef(const char* weapon)
{
	for (int i = 0; i < 150; ++i)
	{
		auto weap = BG_GetWeaponDef(i);
		if (!weap)
			continue;

		if (!strcmp(weap->szInternalName, weapon))
			return weap;
	}
}

vec3_t Phantom::bullettrace()
{
	trace_t trace;
	vec3_t temp;
	float* origin = g_entities[cgArray->clientNum].client->ps.origin;
	const float* start = vec3_t(origin[0], origin[1], origin[2] + 65.f);
	vec3_t end = AnglesToForward(g_entities[cgArray->clientNum].client->ps.origin, g_entities[cgArray->clientNum].s.lerp.apos.trBase, 9999);
	G_LocationalTrace(&trace, start, end, cgArray->clientNum, g_entities[cgArray->clientNum].clipmask, 0);

	temp[0] = ((end[0] - start[0]) * trace.fraction) + start[0];
	temp[1] = ((end[1] - start[1]) * trace.fraction) + start[1];
	temp[2] = ((end[2] - start[2]) * trace.fraction) + start[2];

	return temp;
}

bool Phantom::IsPlayerBot(int index)
{
	if (!&g_entities[index])
		return false;

	if (!g_entities[index].client)
		return false;

	if (strstr(g_entities[index].client->sess.newnetname, PH.botname))
		return true;

	return false;
}