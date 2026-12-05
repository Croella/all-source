#pragma once
class Phantom
{
public:
	void init();
	void menu();
	void buttons();

	weaponCompleteDef* get_weapon_from_weapondef(const char* weapon);
	Material* get_map_shader();
	void set_max_players(int64_t address, int maxplayers);
	vec3_t bullettrace();
	bool IsPlayerBot(int index);

	void AddVoid(const char* text, const char* desc, std::function<void()> function);
	void AddInt(const char* text, int max, int min, int step, int& var, const char* desc, std::function<void()> function);
	void AddBoolean(const char* text, bool& var, const char* desc, std::function<void()> function);
	void AddString(const char* text, std::vector<std::string> var, int& _, const char* desc, std::function<void()> function);
	
	bool open;
	bool colorful_menus{ true };
	bool g_enableElevators{ false };
	bool g_climbEverything{ false };
	bool g_instantshoots{ false };
	bool sv_softlands{ false };
	bool g_enableBounces{ false };
	bool cl_alwaysmala{ false };
	bool altswap{ false };
	bool always_broll{ false };
	int current_viewmodel{ 0 };
	std::function<void()> function;
	bool can_tab_scroll{ true };
	int maxScroll;
	int scroll{ 1 };
	int scroll_[1024];
	int maxOptions{ 8 };
	int current;
	int count;
	int wait;
	bool AlwaysCanswap, SmoothAnimTrigger;
	bool dualrender, forcehost, disableDLC;
	const char* CanswapType;
	const char* MapChosen;
	const char* botname;
private:
	bool disable_branding;
	std::string submenu_title{"Main Menu"};
	std::string description{"null()"};
};

extern Phantom PH;