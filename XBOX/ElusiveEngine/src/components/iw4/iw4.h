//#pragma once
//
//
//#include <../common/memory.h>
//
//typedef void (*VoidCallback)();
//namespace component
//{
//	class iw4
//	{
//	public:
//		// component functions
//		static void initiate();
//		static void uninitiate();
//		
//		struct Material
//		{
//			const char* name;
//		};
//
//		struct Glyph
//		{
//			unsigned __int16 letter;
//			char x0;
//			char y0;
//			unsigned __int8 dx;
//			unsigned __int8 pixelWidth;
//			unsigned __int8 pixelHeight;
//			float s0;
//			float t0;
//			float s1;
//			float t1;
//		};
//
//		struct Font_s
//		{
//			const char* name;
//			int pixelHeight;
//			int glyphCount;
//			Material* material;
//			Material* glowMaterial;
//			Glyph* glyphs;
//		};
//
//		struct UiContext
//		{
//			char pad_0000[32]; //0x0000
//			int width; //0x0020
//			int height; //0x0024
//			char pad_0028[4]; //0x0028
//			float FPS; //0x002C
//			char pad_0030[16]; //0x0030
//		};
//
//		struct dvar_t
//		{
//			char pad_0000[8]; //0x0000
//			bool current; //0x0008
//		};
//
//		static int get_pixel_height(Font_s* font)
//		{
//			return font->pixelHeight;
//		}
//
//		static int get_screen_width()
//		{
//			return ((UiContext*)(0x83647860))->width;
//		}
//
//		static int get_screen_height()
//		{
//			return ((UiContext*)(0x83647860))->height;
//		}
//
//		static Font_s* register_font(const char* font)
//		{
//			Font_s* result = common::memory::invoke<Font_s*>(0x8234DCB0, font);
//			return result;
//		}
//
//		static Material* register_material(const char* material)
//		{
//			Material* result = common::memory::invoke<Material*>(0x8234E510, material);
//			return result;
//		}
//	private:
//		// render vars
//		static bool is_menu_closed;
//		static int max_scroll, max_options, scroll, count, current;
//		static const char* description;
//		static std::vector<std::string> weapon_options;
//		static VoidCallback function;
//
//		static void r_end_frame();
//		static unsigned int cl_ready_to_send_packet(int);		
//		static void draw_check(float x, float y, float w, float h, float* color);
//		static int xinput_get_state(unsigned int dwUserIndex, _XINPUT_STATE* pXInputState);
//
//		static void Drawline(float x, float y, float x2, float y2, float* color, float size);
//		static void AddVoid(const char* text, const char* desc, VoidCallback function, bool submenu);
//		static void AddBoolean(const char* text, bool& var, const char* desc, VoidCallback function);
//		static void AddInt(const char* text, int min, int max, int step, int& var, const char* desc, VoidCallback function);
//		static void AddString(const char* text, std::vector<std::string>& var, int& index, const char* desc, VoidCallback function);
//	};
//}