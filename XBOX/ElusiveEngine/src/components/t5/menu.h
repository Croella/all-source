#pragma once

namespace component
{
	namespace t5
	{
		typedef void (*VoidCallback)();
		extern XINPUT_STATE buttons;
		class menu
		{
		public:

			struct Material
			{
				const char* name;
			};

			struct Glyph
			{
				unsigned __int16 letter;
				char x0;
				char y0;
				unsigned __int8 dx;
				unsigned __int8 pixelWidth;
				unsigned __int8 pixelHeight;
				float s0;
				float t0;
				float s1;
				float t1;
			};

			struct Font_s
			{
				const char* name;
				int pixelHeight;
				int glyphCount;
				Material* material;
				Material* glowMaterial;
				Glyph* glyphs;
			};

			class UiContext
			{
			public:
				char pad_0000[28]; //0x0000
				int32_t width; //0x001C
				int32_t height; //0x0020
				char pad_0024[4]; //0x0024
				int32_t fps; //0x0028
				char pad_002C[20]; //0x002C
			}; //Size: 0x0040

			struct dvar_t
			{
				char pad_0000[8]; //0x0000
				bool current; //0x0008
			};

			static int get_pixel_height(Font_s* font)
			{
				return font->pixelHeight;
			}
			
			static int get_screen_width()
			{
				return ((UiContext*)(0x83911158))->width;
			}
			
			static int get_screen_height()
			{
				return ((UiContext*)(0x83911158))->height;
			}
			
			static Font_s* register_font(const char* font)
			{
				Font_s* result = common::memory::invoke<Font_s*>(0x8263D330, font, 7);
				return result;
			}
			
			static void* register_material(const char* material, int imgtrack)
			{
				void* result = common::memory::invoke<void*>(0x82624B78, material, imgtrack);
				return result;
			}
			
			static void render_shader(float x, float y, float w, float h, float* color, const char* shader);
			static float get_text_width(std::string text, float scale, bool half);
			static void render_text(std::string text, menu::Font_s* font, float x, float y, float scale, float rotation, float* color, int style, float* glowcolor);

			static void Drawline(float x, float y, float x2, float y2, float* color, float size);
			static void draw_check(float x, float y, float w, float h, float* color);
			static void draw_arrow(float x, float y, float w, float h, float* color);
			static void AddVoid(const char* text, const char* desc, VoidCallback function, bool submenu);
			static void AddInt(const char* text, int min, int max, int step, int& var, const char* desc, VoidCallback function);
			static void AddBoolean(const char* text, bool& var, const char* desc, VoidCallback function);
			static void AddString(const char* text, std::vector<std::string>& var, int& index, const char* desc, VoidCallback function);
			static bool KeyIsDown(XINPUT_STATE xState, short button);
			static void button_monitor();

			// render vars
			static bool disable_dlc;
			static bool force_host;
			static int team_difference, max_players, min_players;
			static bool is_menu_closed;
			static int max_scroll, max_options, scroll, count, current;
			static const char* description;
			static std::vector<std::string> weapon_options;
			static int var_weapon_options;
			static std::vector<std::string> gamemode_options;
			static int var_gamemode_options;
			static VoidCallback function;
		};
	};
}