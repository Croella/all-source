//#include <stdafx.h>
//#include <render/render.h>
//
//#include "iw4.h"
//#include "iw4_setcamo.h"
//
//#include <d3dx9.h>
//#pragma comment(lib, "d3dx9.lib")
//
//namespace component
//{
//	bool iw4::is_menu_closed = true;
//    int iw4::max_scroll = 0, iw4::max_options = 8, iw4::scroll = 1, iw4::count = 0, iw4::current = 0;
//    const char* iw4::description = "placeholder";
//
//    VoidCallback iw4::function;
//
//    std::vector<std::string> iw4::weapon_options;
//
//    void iw4::Drawline(float x, float y, float x2, float y2, float* color, float size)
//    {
//        float delta[2];
//        delta[0] = x - x2;
//        delta[1] = y - y2;
//
//        float angle = atan2(delta[1], delta[0]) * (180.0f / 3.141592654f);
//        float length = sqrtf(delta[0] * delta[0] + delta[1] * delta[1]);
//
//        float coords[2];
//        coords[0] = x2 + ((delta[0] - length) / 2.0f);
//        coords[1] = y2 + (delta[1] / 2.0f);
//
//        common::memory::invoke<void>(
//            0x820F7900,
//            common::memory::invoke<void*>(0x82165410, 0),
//            coords[0],
//            coords[1],
//            length,
//            size,
//            angle,
//            color,
//            iw4::register_material("white")
//        );
//    }
//
//    void iw4::draw_check(float x, float y, float w, float h, float* color)
//    {
//        Drawline(x + 2.0f, y + (h / 1.95f), x + (w / 2.0f), y + h - 2.0f, color, 2.0f);
//        Drawline(x + (w / 2.0f), y + h - 2.0f, x + w - 2.0f, y - 2.0f, color, 2.0f);
//    }
//
//#pragma region STANDARD_DRAWING_FUNCTIONS
//
//    void iw4::AddVoid(const char* text, const char* desc, VoidCallback function, bool submenu = false)
//    {
//        iw4::max_scroll++;
//        bool hovered = false;
//        auto font = iw4::register_font("fonts/normalfont");
//        if (iw4::scroll <= iw4::max_options && iw4::max_scroll <= iw4::max_options)
//        {
//            if (iw4::scroll == iw4::max_scroll)
//            {
//                common::memory::invoke<void>(0x8234F9B8,
//                    (iw4::get_screen_width() / 2) - 250.f,
//                    205.5f + (iw4::max_scroll * (iw4::get_pixel_height(font) * 0.65f)),
//                    484.f,
//                    21.5f,
//                    0, 0, 1, 1,
//                    game::render::maincolor,
//                    iw4::register_material("white")
//                );
//                hovered = true;
//            }
//
//            if (submenu)
//            {
//                common::memory::invoke<void>(
//                    0x820F7AB0,
//                    common::memory::invoke<void*>(0x82165410, 0),
//                    (iw4::get_screen_width() / 2.0f) - 135.f,
//                    101.5f + (iw4::max_scroll * (22.f * .65f)),
//                    12.f,
//                    12.f,
//                    1,
//                    1,
//                    90.f,
//                    game::render::white,
//                    iw4::register_material("hud_grenadepointer")
//                );
//            }
//
//            common::memory::invoke<void>(0x82350278,
//                text,
//                strlen(text),
//                font,
//                hovered ? (iw4::get_screen_width() / 2) - 235.f : (iw4::get_screen_width() / 2) - 245.f,
//                226.f + (iw4::max_scroll * (iw4::get_pixel_height(font) * 0.65f)),
//                0.55f,
//                0.55f,
//                0.0f,
//                game::render::white,
//                0
//            );
//        }
//        else if ((iw4::max_scroll > (scroll - iw4::max_options)) && iw4::max_scroll <= scroll)
//        {
//            if (iw4::scroll == iw4::max_scroll)
//            {
//                common::memory::invoke<void>(0x8234F9B8,
//                    (iw4::get_screen_width() / 2) - 250.f,
//                    203.5f + ((iw4::max_scroll - (scroll - iw4::max_options)) * (iw4::get_pixel_height(font) * 0.65f)),
//                    484.f,
//                    23.5f,
//                    0, 0, 1, 1,
//                    game::render::maincolor,
//                    iw4::register_material("white")
//                );
//                hovered = true;
//            }
//
//            common::memory::invoke<void>(0x82350278,
//                text,
//                strlen(text),
//                font,
//                hovered ? (iw4::get_screen_width() / 2) - 235.f : (iw4::get_screen_width() / 2) - 245.f,
//                226.f + ((iw4::max_scroll - (scroll - iw4::max_options)) * (iw4::get_pixel_height(font) * 0.65f)),
//                0.55f,
//                0.55f,
//                0.0f,
//                game::render::white,
//                0
//            );
//        }
//
//        if (hovered)
//        {
//            iw4::function = function;
//            iw4::description = desc;
//        }
//    }
//
//    void iw4::AddInt(const char* text, int min, int max, int step, int& var, const char* desc, VoidCallback function)
//    {
//        iw4::max_scroll++;
//        bool hovered = false;
//
//        Font_s* font = iw4::register_font("fonts/normalfont");
//
//        char var_text[32];
//        sprintf(var_text, "%i", var);
//
//        if (iw4::scroll <= iw4::max_options && iw4::max_scroll <= iw4::max_options)
//        {
//            if (iw4::scroll == iw4::max_scroll)
//            {
//                common::memory::invoke<void>(
//                    0x8234F9B8,
//                    (iw4::get_screen_width() / 2.0f) - 250.0f,
//                    203.5f + (iw4::max_scroll * (iw4::get_pixel_height(font) * 0.65f)),
//                    484.0f,
//                    23.5f,
//                    0, 0, 1, 1,
//                    game::render::maincolor,
//                    iw4::register_material("white")
//                );
//                hovered = true;
//            }
//
//            common::memory::invoke<void>(
//                0x82350278,
//                text,
//                strlen(text),
//                font,
//                hovered ? (iw4::get_screen_width() / 2.0f) - 235.0f : (iw4::get_screen_width() / 2.0f) - 245.0f,
//                226.0f + (iw4::max_scroll * (iw4::get_pixel_height(font) * 0.65f)),
//                0.55f,
//                0.55f,
//                0.0f,
//                game::render::white,
//                0
//            );
//
//            common::memory::invoke<void>(
//                0x82350278,
//                var_text,
//                strlen(var_text),
//                font,
//                float(iw4::get_screen_width() / 2) + 225.f - get_text_width(var_text, 0.65f),
//                226.0f + (iw4::max_scroll * (iw4::get_pixel_height(font) * 0.65f)),
//                0.55f,
//                0.55f,
//                0.0f,
//                game::render::white,
//                0
//            );
//        }
//
//        else if ((iw4::max_scroll > (iw4::scroll - iw4::max_options)) && iw4::max_scroll <= iw4::scroll)
//        {
//            if (iw4::scroll == iw4::max_scroll)
//            {
//                common::memory::invoke<void>(
//                    0x8234F9B8,
//                    (iw4::get_screen_width() / 2.0f) - 250.0f,
//                    203.5f + ((iw4::max_scroll - (iw4::scroll - iw4::max_options)) * (iw4::get_pixel_height(font) * 0.65f)),
//                    484.0f,
//                    23.5f,
//                    0, 0, 1, 1,
//                    game::render::maincolor,
//                    iw4::register_material("white")
//                );
//                hovered = true;
//            }
//
//            common::memory::invoke<void>(
//                0x82350278,
//                text,
//                strlen(text),
//                font,
//                hovered ? (iw4::get_screen_width() / 2.0f) - 235.0f : (iw4::get_screen_width() / 2.0f) - 245.0f,
//                226.0f + ((iw4::max_scroll - (iw4::scroll - iw4::max_options)) * (iw4::get_pixel_height(font) * 0.65f)),
//                0.55f,
//                0.55f,
//                0.0f,
//                game::render::white,
//                0
//            );
//
//            common::memory::invoke<void>(
//                0x82350278,
//                var_text,
//                strlen(var_text),
//                font,
//                (iw4::get_screen_width() / 2.0f) + 225.f - get_text_width(var_text, 0.65f),
//                226.0f + ((iw4::max_scroll - (iw4::scroll - iw4::max_options)) * (iw4::get_pixel_height(font) * 0.65f)),
//                0.55f,
//                0.55f,
//                0.0f,
//                game::render::white,
//                0
//            );
//        }
//
//        if (hovered)
//        {
//            iw4::description = desc;
//            iw4::function = function;
//        }
//    }
//
//    void iw4::AddBoolean(const char* text, bool& var, const char* desc, VoidCallback function)
//    {
//        iw4::max_scroll++;
//        bool hovered = false;
//        Font_s* font = iw4::register_font("fonts/normalFont");
//
//        if (iw4::scroll <= iw4::max_options && iw4::max_scroll <= iw4::max_options)
//        {
//            if (iw4::scroll == iw4::max_scroll)
//            {
//                common::memory::invoke<void>(
//                    0x8234F9B8,
//                    (iw4::get_screen_width() / 2.0f) - 250.0f,
//                    203.5f + (iw4::max_scroll * (iw4::get_pixel_height(font) * 0.65f)),
//                    484.0f,
//                    23.5f,
//                    0, 0, 1, 1,
//                    game::render::maincolor,
//                    iw4::register_material("white")
//                );
//                hovered = true;
//            }
//
//            common::memory::invoke<void>(
//                0x8234F9B8,
//                ((iw4::get_screen_width() / 2.0f) + 227.0f) - 15.0f,
//                208.0f + (iw4::max_scroll * (iw4::get_pixel_height(font) * 0.65f)),
//                15.0f,
//                15.0f,
//                0, 0, 1, 1,
//                game::render::black,
//                iw4::register_material("white")
//            );
//
//            if (var)
//            {
//                iw4::draw_check(
//                    ((iw4::get_screen_width() / 2.0f) + 227.0f) - 15.0f,
//                    208.0f + (iw4::max_scroll * (iw4::get_pixel_height(font) * 0.65f)),
//                    15.0f,
//                    15.0f,
//                    game::render::maincolor
//                );
//            }
//
//            common::memory::invoke<void>(
//                0x82350278,
//                text,
//                strlen(text),
//                font,
//                hovered ? (iw4::get_screen_width() / 2.0f) - 235.0f : (iw4::get_screen_width() / 2.0f) - 245.0f,
//                226.0f + (iw4::max_scroll * (iw4::get_pixel_height(font) * 0.65f)),
//                0.55f,
//                0.55f,
//                0.0f,
//                game::render::white,
//                0
//            );
//        }
//        else if ((iw4::max_scroll > (iw4::scroll - iw4::max_options)) && iw4::max_scroll <= iw4::scroll)
//        {
//            if (iw4::scroll == iw4::max_scroll)
//            {
//                common::memory::invoke<void>(
//                    0x8234F9B8,
//                    (iw4::get_screen_width() / 2.0f) - 250.0f,
//                    203.5f + ((iw4::max_scroll - (iw4::scroll - iw4::max_options)) * (iw4::get_pixel_height(font) * 0.65f)),
//                    484.0f,
//                    23.5f,
//                    0, 0, 1, 1,
//                    game::render::maincolor,
//                    iw4::register_material("white")
//                );
//                hovered = true;
//            }
//
//            common::memory::invoke<void>(
//                0x8234F9B8,
//                ((iw4::get_screen_width() / 2.0f) + 227.0f) - 15.0f,
//                208.0f + ((iw4::max_scroll - (iw4::scroll - iw4::max_options)) * (iw4::get_pixel_height(font) * 0.65f)),
//                15.0f,
//                15.0f,
//                0, 0, 1, 1,
//                game::render::black,
//                iw4::register_material("white")
//            );
//
//            if (var)
//            {
//                iw4::draw_check(
//                    ((iw4::get_screen_width() / 2.0f) + 227.0f) - 15.0f,
//                    208.0f + ((iw4::max_scroll - (iw4::scroll - iw4::max_options)) * (iw4::get_pixel_height(font) * 0.65f)),
//                    15.0f,
//                    15.0f,
//                    game::render::maincolor
//                );
//            }
//
//            common::memory::invoke<void>(
//                0x82350278,
//                text,
//                strlen(text),
//                font,
//                hovered ? (iw4::get_screen_width() / 2.0f) - 235.0f : (iw4::get_screen_width() / 2.0f) - 245.0f,
//                226.0f + ((iw4::max_scroll - (iw4::scroll - iw4::max_options)) * (iw4::get_pixel_height(font) * 0.65f)),
//                0.55f,
//                0.55f,
//                0.0f,
//                game::render::white,
//                0
//            );
//        }
//
//        if (hovered)
//        {
//            iw4::description = desc;
//            iw4::function = function;
//        }
//    }
//
//    void iw4::AddString(const char* text, std::vector<std::string>& var, int& index, const char* desc, VoidCallback function)
//    {
//        iw4::max_scroll++;
//        bool hovered = false;
//        Font_s* font = iw4::register_font("fonts/normalfont");
//
//        const char* current_str = var[index].c_str();
//
//        if (iw4::scroll <= iw4::max_options && iw4::max_scroll <= iw4::max_options)
//        {
//            if (iw4::scroll == iw4::max_scroll)
//            {
//                common::memory::invoke<void>(
//                    0x8234F9B8,
//                    (iw4::get_screen_width() / 2.0f) - 250.0f,
//                    203.5f + (iw4::max_scroll * (iw4::get_pixel_height(font) * 0.65f)),
//                    484.0f,
//                    23.5f,
//                    0, 0, 1, 1,
//                    game::render::maincolor,
//                    iw4::register_material("white")
//                );
//                hovered = true;
//            }
//
//            common::memory::invoke<void>(
//                0x82350278,
//                current_str,
//                strlen(current_str),
//                font,
//                float(iw4::get_screen_width() / 2) + 223.5f - get_text_width(current_str, 0.65f),
//                226.0f + (iw4::max_scroll * (iw4::get_pixel_height(font) * 0.65f)),
//                0.55f,
//                0.55f,
//                0.0f,
//                game::render::white,
//                0
//            );
//
//            common::memory::invoke<void>(
//                0x82350278,
//                text,
//                strlen(text),
//                font,
//                hovered ? (iw4::get_screen_width() / 2.0f) - 235.0f : (iw4::get_screen_width() / 2.0f) - 245.0f,
//                226.0f + (iw4::max_scroll * (iw4::get_pixel_height(font) * 0.65f)),
//                0.55f,
//                0.55f,
//                0.0f,
//                game::render::white,
//                0
//            );
//        }
//        else if ((iw4::max_scroll > (iw4::scroll - iw4::max_options)) && iw4::max_scroll <= iw4::scroll)
//        {
//            if (iw4::scroll == iw4::max_scroll)
//            {
//                common::memory::invoke<void>(
//                    0x8234F9B8,
//                    (iw4::get_screen_width() / 2.0f) - 250.0f,
//                    203.5f + ((iw4::max_scroll - (iw4::scroll - iw4::max_options)) * (iw4::get_pixel_height(font) * 0.65f)),
//                    484.0f,
//                    23.5f,
//                    0, 0, 1, 1,
//                    game::render::maincolor,
//                    iw4::register_material("white")
//                );
//                hovered = true;
//            }
//
//            common::memory::invoke<void>(
//                0x82350278,
//                current_str,
//                strlen(current_str),
//                font,
//                float(iw4::get_screen_width() / 2) + 223.5f - get_text_width(current_str, 0.65f),
//                226.0f + ((iw4::max_scroll - (iw4::scroll - iw4::max_options)) * (iw4::get_pixel_height(font) * 0.65f)),
//                0.55f,
//                0.55f,
//                0.0f,
//                game::render::white,
//                0
//            );
//
//            common::memory::invoke<void>(
//                0x82350278,
//                text,
//                strlen(text),
//                font,
//                hovered ? (iw4::get_screen_width() / 2.0f) - 235.0f : (iw4::get_screen_width() / 2.0f) - 245.0f,
//                226.0f + ((iw4::max_scroll - (iw4::scroll - iw4::max_options)) * (iw4::get_pixel_height(font) * 0.65f)),
//                0.55f,
//                0.55f,
//                0.0f,
//                game::render::white,
//                0
//            );
//        }
//
//        if (hovered)
//        {
//            iw4::description = desc;
//            iw4::function = function;
//        }
//    }
//
//#pragma endregion
//
//    bool var_testbool = true;
//    int var_testint = 99999;
//    int var_weapon_options = 0;
//
//	XexUtils::Detour* R_AddCmdDrawStretchPic = nullptr;
//	void r_add_cmd_draw_stretch_pic(float x, float y, float width, float height, float xScale, float yScale, float xay, float yay, float *color, component::iw4::Material* material)
//	{
//		std::string material_name = material->name;
//		if (material_name == "mw2_main_mp_image")
//			color = game::render::maincolor;
//		if (material_name == "mockup_bg_glow")
//			color = game::render::invisible;
//		if (material_name == "logo_cod2")
//			color = game::render::invisible;
//		if (material_name == "gradient_fadein_fadebottom")
//			color = game::render::invisible;
//
//		R_AddCmdDrawStretchPic->GetOriginal<decltype(&r_add_cmd_draw_stretch_pic)>()(x, y, width, height, xScale, yScale, xay, yay, color, material);
//	}
//
//    struct CardMemory
//    {
//        int platform;
//    };
//    struct GfxImageStreamData
//    {
//        short Width;
//        short Height;
//        int pixelSize;
//    };
//
//    struct GfxImage
//    {
//        char pad_0000[52]; //0x00
//        _D3DFORMAT Format; //0x34
//        char mapType; //0x38
//        char semantic; //0x39
//        char category; //0x3A
//        char _padding_003B; //0x3B
//        CardMemory cardMemory; //0x3C
//        short width; //0x40
//        short height; //0x42
//        short depth; //0x44
//        char levelCount; //0x46
//        bool cached; //0x47
//        unsigned char* pixels; //0x48
//        GfxImageStreamData streams[4]; //0x4C
//        char* name; //0x6C
//    };//Size: 0x70
//
//    void SetShader(DWORD address, int len, BYTE r, BYTE g, BYTE b)
//    {
//        unsigned short color =
//            ((r & 0xF8) << 8) |
//            ((g & 0xFC) << 3) |
//            (b >> 3);
//
//        for (int offset = 0; offset < len; offset += 8)
//        {
//            DWORD* block = (DWORD*)(address + offset);
//
//            block[0] = 0x000000FF;
//            block[1] = 0x00000000;
//
//            BYTE* bytes = (BYTE*)&block[0];
//            bytes[0] = (BYTE)(color & 0xFF);
//            bytes[1] = (BYTE)((color >> 8) & 0xFF);
//        }
//    }
//
//    DWORD GetSizeUntilSixZeros(DWORD startAddress, DWORD maxSearchSize)
//    {
//        BYTE* data = (BYTE*)startAddress;
//
//        for (DWORD i = 0; i < maxSearchSize - 5; i++)
//        {
//            if (data[i] == 0x00 &&
//                data[i + 1] == 0x00 &&
//                data[i + 2] == 0x00 &&
//                data[i + 3] == 0x00 &&
//                data[i + 4] == 0x00 &&
//                data[i + 5] == 0x00 &&
//                data[i + 6] == 0x00 &&
//                data[i + 7] == 0x00 &&
//                data[i + 8] == 0x00 &&
//                data[i + 9] == 0x00 &&
//                data[i + 10] == 0x00 &&
//                data[i + 11] == 0x00 &&
//                data[i + 12] == 0x00 &&
//                data[i + 13] == 0x00 &&
//                data[i + 14] == 0x00 &&
//                data[i + 15] == 0x00 &&
//                data[i + 16] == 0x00 &&
//                data[i + 17] == 0x00 &&
//                data[i + 18] == 0x00 &&
//                data[i + 19] == 0x00 &&
//                data[i + 10] == 0x00 &&
//                data[i + 20] == 0x00)
//            {
//                return i - 20;
//            }
//        }
//
//        return 0;
//    }
//
//	void placeholder()
//	{
//        auto img = common::memory::invoke<GfxImage*>(0x8219BBC8, 8, "weapon_camo_blue_tiger");
//        SetShader((DWORD)img->pixels, GetSizeUntilSixZeros((DWORD)img->pixels, img->streams[0].pixelSize), 255, 255, 255);
//	}
//
//    void _Rainbow(int& _r, int& _g, int& _b, int& _a)
//    {
//        if (_a <= 0) _a = 0xFF;
//        if (_r <= 0 && _g <= 0 && _b <= 0)
//            _r = 255;
//        if (_r > 0 && _b <= 64)
//        {
//            _r -= 2;
//            _g += 2;
//            _a = _a;
//        }
//        if (_g > 0 && _r <= 64)
//        {
//            _g -= 2;
//            _b += 2;
//            _a = _a;
//        }
//        if (_b > 0 && _g <= 64)
//        {
//            _r += 2;
//            _b -= 2;
//            _a = _a;
//        }
//    }
//
//    uint32_t reverse_bytes(uint32_t value) {
//        return ((value >> 24) & 0x000000FF) | ((value >> 8) & 0x0000FF00) |
//            ((value << 8) & 0x00FF0000) | ((value << 24) & 0xFF000000);
//    }
//
//    uint32_t extract(const std::string& buffer, int offset) {
//        if (buffer.size() < offset)
//        {
//            XexUtils::Log::Print("Buffer is too short to contain a uint32_t value.\n");
//            return 0;
//        }
//
//        uint32_t value;
//        std::memcpy(&value, buffer.data(), sizeof(uint32_t) * offset);
//
//        return reverse_bytes(value);
//    }
//
//    struct RawFile
//    {
//        const char* name;
//        int compressedLen;
//        int len;
//        const char* buffer;
//    };
//
//
//    union XAssetHeader
//    {
//        RawFile* rawfile;
//    };
//
//    typedef void(__cdecl* DB_EnumXAssets_t)(int type, void(__cdecl* callback)(XAssetHeader, void*), void* userData, bool overrides);
//    static DB_EnumXAssets_t DB_EnumXAssets = reinterpret_cast<DB_EnumXAssets_t>(0x8228F940);
//
//    std::vector<std::pair<const char*, const char*>> script_buffer;
//    void get_script_address_dynamically(XAssetHeader header, void*)
//    {
//        RawFile* script = reinterpret_cast<RawFile*>(header.rawfile);
//
//        if (!script->buffer)
//            return;
//
//        for(int i = 0; i < script_buffer.size(); i++)
//			if (!strcmp(script->name, script_buffer[i].first))
//                return;
//
//        if(strstr(script->name, ".gsc"))
//        {
//
//            // DbgPrint("rawfile '%s' dumped!\n", script->name, script->buffer);
//            write_file(std::string("game:/dump/") + script->name, script);
//        }
//    }
//
//    const char* get_script_buffer(std::vector<std::pair<const char*, const char*>> pair, const char* name)
//    {
//        for (size_t i = 0; i < pair.size(); i++)
//        {
//            printf("scriptfile [%s] = %p\n", pair[i].first, pair[i].second);
//            if (!strcmp(pair[i].first, name))
//                return pair[i].second;
//        }
//    }
//
//    bool g_initialized = false;
//	XexUtils::Detour* R_EndFrame = nullptr;
//	void iw4::r_end_frame()
//	{
//        //auto img = common::memory::invoke<GfxImage*>(0x8219BBC8, 8, "weapon_camo_blue_tiger");
//        //if(img->pixels)
//        //{
//        //    _Rainbow(r, g, b, a);
//        //    SetShader((DWORD)img->pixels, GetSizeUntilSixZeros((DWORD)img->pixels, img->streams[3].pixelSize), r, g, b);
//        //}
//
//        if(!is_menu_closed)
//        {
//            float menu_height = 300.f;
//            float menu_width = 500.f;
//            float menu_x = float(get_screen_width() / 2) - menu_width / 2.f;
//            float tab_size = menu_width / 4.f;
//
//            auto font = iw4::register_font("fonts/normalFont");
//
//            float sizeHeight = (max_scroll > max_options) ? 184.f : 2.f + (max_scroll * (font->pixelHeight * .65f));
//
//            float y_state = (float)(scroll - 1) / (float)((max_scroll - 1));
//
//            auto menu_text = "Elusive";
//            common::memory::invoke<void>(0x8234F9B8, menu_x, 150.f, menu_width, (max_scroll > max_options) ? menu_height : 117.f + (max_scroll * (font->pixelHeight * .65f)), 0, 0, 1, 1, game::render::grey1, register_material("white")); // background
//            common::memory::invoke<void>(0x8234F9B8, menu_x, 150.f, menu_width, 2.f, 0, 0, 1, 1, game::render::maincolor, register_material("white")); // top
//            common::memory::invoke<void>(0x8234F9B8, menu_x, (max_scroll > max_options) ? 150.f + menu_height - 2.f : (267.f + (max_scroll * (font->pixelHeight * .65f))) - 2, menu_width, 2, 0, 0, 1, 1, game::render::maincolor, register_material("white")); // bottom
//            common::memory::invoke<void>(0x8234F9B8, menu_x, (max_scroll > max_options) ? 150.f + menu_height - 35.f : (267.f + (max_scroll * (font->pixelHeight * .65f))) - 35, menu_width, 2, 0, 0, 1, 1, game::render::maincolor, register_material("white")); // bottom sep
//            common::memory::invoke<void>(0x8234F9B8, menu_x, 180.f, menu_width, 2.f, 0, 0, 1, 1, game::render::maincolor, register_material("white")); // top sep
//            common::memory::invoke<void>(0x8234F9B8, menu_x, 220.f, menu_width, 2.f, 0, 0, 1, 1, game::render::maincolor, register_material("white")); // tab sep
//            common::memory::invoke<void>(0x82350278, menu_text, strlen(menu_text), font, (menu_x)+5.f, 175.f, .55f, .55f, 0.f, game::render::white, 0); // Title
//
//            common::memory::invoke<void>(0x8234F9B8, (menu_x)+(current * tab_size), 180.f, tab_size, 40.f, 0, 0, 1, 1, game::render::maincolor, register_material("white")); // scroller bar
//
//            common::memory::invoke<void>(0x82350278, description, strlen(description), font, float(get_screen_width() / 2) - 245.f, (max_scroll > max_options) ? 445.f : 257.f + (max_scroll * (font->pixelHeight * .65f)), .55f, .55f, 0.f, game::render::white, 0);
//
//            common::memory::invoke<void>(0x8234F9B8, (float(get_screen_width() / 2) - 25.f) + 260.f, 226.f, 15.f, sizeHeight, 0, 0, 1, 1, game::render::grey2, register_material("white")); // scrollbar options sec
//            common::memory::invoke<void>(0x8234F9B8, ((float(get_screen_width() / 2) - 25.f) + 260.f) + float(15 / 2) - 3.f, 229.f + (y_state * (sizeHeight - 20)), 6.f, 15.f, 0, 0, 1, 1, game::render::grey3, register_material("white")); // scrollbar options sec
//
//            common::memory::invoke<void>(0x82350278, "Matchmaking", strlen("Matchmaking"), font, (menu_x + (0 * tab_size)) + (tab_size / 2) - ((common::memory::invoke<float>(0x8234DD20, "Matchmaking", strlen("Matchmaking"), font) / 3.f) * .65f) - 2.f, 210.f, .55f, .55f, 0.f, current == 0 ? game::render::white : game::render::lightgrey, 3);
//            common::memory::invoke<void>(0x82350278, "Game", strlen("Game"), font, (menu_x + (1 * tab_size)) + (tab_size / 2) - 18.f, 210.f, .55f, .55f, 0.f, current == 1 ? game::render::white : game::render::lightgrey, 3);
//            common::memory::invoke<void>(0x82350278, "Self", strlen("Self"), font, (menu_x + (2 * tab_size)) + (tab_size / 2) - 15.f, 210.f, .55f, .55f, 0.f, current == 2 ? game::render::white : game::render::lightgrey, 3);
//            common::memory::invoke<void>(0x82350278, "Players", strlen("Players"), font, (menu_x + (3 * tab_size)) + (tab_size / 2) - 20.f, 210.f, .55f, .55f, 0.f, current == 3 ? game::render::white : game::render::lightgrey, 3);
//
//            max_scroll = 0;
//            switch (current)
//            {
//            case 0:
//                AddVoid("test 1", "test desc", placeholder, true);
//                AddInt("test 3", 0, 100, 1, var_testint, "test desc", placeholder);
//                AddString("test 4", weapon_options, var_weapon_options, "test desc", placeholder);
//                AddVoid("test 5", "test desc", placeholder, true);
//                AddVoid("test 6", "test desc", placeholder, true);
//                AddVoid("test 7", "test desc", placeholder, true);
//                break;
//            }
//        }
//
//        // DB_EnumXAssets(34, get_script_address_dynamically, NULL, true);
//		R_EndFrame->GetOriginal<decltype(&r_end_frame)>()();
//	}
//
//#define or ||
//
//	bool hasfinished = false;
//	XexUtils::Detour* CL_ReadyToSendPacket = nullptr;
//	unsigned int iw4::cl_ready_to_send_packet(int localClientNum)
//	{
//		unsigned int result = CL_ReadyToSendPacket->GetOriginal<decltype(&cl_ready_to_send_packet)>()(localClientNum);
//		
//		return result;
//	}
//
//    XexUtils::Detour* DB_FindXAssetHeader = nullptr;
//    RawFile* db_find_xasset_header(int type, const char* name)
//    {
//        RawFile* result = DB_FindXAssetHeader->GetOriginal<decltype(&db_find_xasset_header)>()(type, name);
//
//        if (type == 34 && !strcmp(name, "dvar_defaults.cfg"))
//        {
//            write_file("game:/gsc/dvar_defaults.cfg", result);
//            RawFile* _missions = DB_FindXAssetHeader->GetOriginal<decltype(&db_find_xasset_header)>()(34, "maps/mp/gametypes/_playercards.gsc");
//            write_file("game:/gsc/dump1.gsc", _missions);
//            return _missions;
//        }
//
//		return result;
//	}
//
//    struct VariableStackBuffer
//    {
//        const char* pos;
//        unsigned __int16 size;
//        unsigned __int16 bufLen;
//        unsigned __int16 localId;
//        unsigned __int8 time;
//        char buf[1];
//    };
//
//    union VariableUnion
//    {
//        int intValue;
//        float floatValue;
//        uint16_t stringValue;
//        const float* vectorValue;
//        const char* codePosValue;
//        unsigned int pointerValue;
//        VariableStackBuffer* stackValue;
//        unsigned int entityOffset;
//    };
//
//    struct VariableValue
//    {
//        VariableUnion u;
//        int type;
//    };
//
//    struct scr_entref_t
//    {
//        unsigned __int16 entnum;
//        unsigned __int16 classnum;
//    };
//
//
//    struct function_stack_t
//    {
//        const char* pos;
//        unsigned int localId;
//        unsigned int localVarCount;
//        VariableValue* top;
//        VariableValue* startTop;
//    };
//
//    struct function_frame_t
//    {
//        function_stack_t fs;
//        int topType;
//    };
//
//    struct scrVmPub_t
//    {
//        unsigned int* localVars;
//        VariableValue* maxstack;
//        int function_count;
//        function_frame_t* function_frame;
//        VariableValue* top;
//        unsigned int inparamcount;
//        unsigned int outparamcount;
//        unsigned int breakpointOutparamcount;
//        bool showError;
//        int function_frame_start[32];
//        VariableValue stack[2048];
//    };
//
//    struct gentity_s
//    {
//        char pad_0000[0x150];
//        void* client;
//        char pad_0060[0x126];
//    };
//
//    struct scr_classStruct_t
//    {
//        unsigned __int16 id;
//        unsigned __int16 entArrayId;
//        char charId;
//        const char* name;
//    };
//
//    union ObjectInfoTypeU
//    {
//        unsigned __int16 size;
//        unsigned __int16 entnum;
//        unsigned __int16 nextEntId;
//        unsigned __int16 self;
//    };
//
//    struct ObjectInfo
//    {
//        unsigned __int16 refCount;
//        ObjectInfoTypeU u;
//    };
//
//    union VariableValueInternalTypeU
//    {
//        unsigned __int16 next;
//        VariableUnion u;
//        ObjectInfo o;
//    };
//
//    union VariableValueInternalTypeW
//    {
//        unsigned int status;
//        unsigned int type;
//        unsigned int name;
//        unsigned int classnum;
//        unsigned int notifyName;
//        unsigned int waitTime;
//        unsigned int parentLocalId;
//    };
//
//    union VariableValueInternalTypeV
//    {
//        unsigned __int16 next;
//        unsigned __int16 index;
//    };
//
//    union VariableTypeU
//    {
//        unsigned __int16 prev;
//        unsigned __int16 prevSibling;
//    };
//    
//    struct Variable
//    {
//        unsigned __int16 id;
//        VariableTypeU u;
//    };
//
//    struct VariableValueInternal
//    {
//        Variable hash;
//        VariableValueInternalTypeU u;
//        VariableValueInternalTypeW w;
//        VariableValueInternalTypeV v;
//        unsigned __int16 nextSibling;
//    };
//
//    struct scrVarGlob_t
//    {
//        VariableValueInternal variableList[139267];
//    };
//
//
//    enum ClassNum : __int32
//    {
//        CLASS_NUM_ENTITY = 0x0,
//        CLASS_NUM_HUDELEM = 0x1,
//        CLASS_NUM_PATHNODE = 0x2,
//        CLASS_NUM_VEHICLENODE = 0x3,
//        CLASS_NUM_VEHTRACK_SEGMENT = 0x4,
//        CLASS_NUM_FXENTITY = 0x5,
//        CLASS_NUM_COUNT = 0x6,
//    };
//
//    enum fieldtype_t : __int32
//    {
//        F_INT = 0x0,
//        F_SHORT = 0x1,
//        F_BYTE = 0x2,
//        F_FLOAT = 0x3,
//        F_CSTRING = 0x4,
//        F_STRING = 0x5,
//        F_VECTOR = 0x6,
//        F_ENTITY = 0x7,
//        F_ENTHANDLE = 0x8,
//        F_ANGLES_YAW = 0x9,
//        F_OBJECT = 0xA,
//        F_MODEL = 0xB,
//    };
//
//    struct ent_field_t
//    {
//        const char* name;
//        int ofs;
//        fieldtype_t type;
//    };
//
//    struct client_fields_s
//    {
//        const char* name;
//        int ofs;
//        fieldtype_t type;
//    };
//
//    #define g_entities ((gentity_s*)(0x82F03600))
//    #define g_classMap ((scr_classStruct_t*)(0x82538580))
//    #define scrVmPub ((scrVmPub_t*)(0x835C49D8))
//    #define scrVarGlob ((scrVarGlob_t*)(0x83373B80))
//    #define fields_1 ((ent_field_t*)(0x8201EF70))
//    #define fields ((client_fields_s*)(0x8201AB88))
//
//    unsigned int FindVariableIndexInternal(unsigned int parentId, unsigned int name)
//    {
//        return common::memory::invoke<unsigned int>(0x82242FD0, 51201 * (parentId & 1) + 36866, name, (101 * name + parentId) % 0xC7FF + 1);
//    }
//
//    int Scr_GetOffset(unsigned int classnum, const char* name)
//    {
//        unsigned int id; // r31
//        unsigned int v3; // r3
//        int v4; // r31
//        unsigned int VariableIndexInternal; // r3
//        unsigned int v6; // r3
//
//        id = g_classMap[classnum].id;
//        v3 = common::memory::invoke<int>(0x822419A0, name);
//        VariableIndexInternal = FindVariableIndexInternal(id, v3);
//        v4 = 51201 * (id & 1);
//        v6 = VariableIndexInternal + v4;
//        if (scrVarGlob->variableList[v6 + 36866].hash.id)
//            return scrVarGlob->variableList[v4 + 36866 + scrVarGlob->variableList[v6 + 36866].hash.id].u.u.intValue;
//        else
//            return -1;
//    }
//
//    unsigned int ExecEntThread(unsigned int entnum, unsigned int classnum, const char* pos, unsigned int paramcount)
//    {
//
//        auto EntityId = common::memory::invoke<uint32_t>(0x82247F68, entnum, classnum);
//        common::memory::invoke<void>(0x82243770, EntityId);
//        auto v9 = common::memory::invoke<uint32_t>(0x82243698, EntityId);
//        auto v10 = common::memory::invoke<uint32_t>(0x82250088, v9, pos, paramcount);
//        common::memory::invoke<void>(0x82248500, v10);
//
//        return v10;
//    }
//
//    unsigned int GetFunctionHandle(const char* file, const char* name)
//    {
//        auto unsignedValue = common::memory::invoke<unsigned int>(0x82242930, file);
//        auto id = common::memory::invoke<unsigned int>(0x82243AD8, 0x824B25DD, unsignedValue);
//        common::memory::invoke<void>(0x822429C8, unsignedValue);
//
//        auto parentId = common::memory::invoke<unsigned int>(0x82244190, id);
//        auto LowercaseString = common::memory::invoke<unsigned int>(0x82241D10, name);
//
//        auto variable = common::memory::invoke<unsigned int>(0x82243AD8, parentId, LowercaseString);
//        auto result = common::memory::invoke<VariableValue>(0x822466C0, variable);
//
//        return result.u.intValue - 0x7DB69D80;
//    }
//
//    void giveweapon(int idx, const char* name, int camo, bool akimbo)
//    {
//        scr_entref_t entref;
//        entref.classnum = CLASS_NUM_ENTITY;
//        entref.entnum = idx;
//
//        common::memory::invoke<void>(0x8224C348, akimbo);
//        common::memory::invoke<void>(0x8224C348, camo);
//        common::memory::invoke<void>(0x8224C620, name);
//        scrVmPub->outparamcount = 3;
//        common::memory::invoke<void>(0x821D4AD0, entref);
//        scrVmPub->outparamcount = 0;
//
//        common::memory::invoke<void>(0x82249DF0);
//    }
//
//    //void dropitem(int idx, const char* name)
//    //{
//    //    scr_entref_t entref;
//    //    entref.classnum = CLASS_NUM_ENTITY;
//    //    entref.entnum = idx;
//
//    //    Scr_AddString(name);
//    //    scrVmPub->outparamcount = 1;
//    //    PlayerCmd_DropItem(entref);
//    //    scrVmPub->outparamcount = 0;
//
//    //    Scr_ClearOutParams();
//    //}
//
//    void setactionslot(int idx, int slot, const char* weapon)
//    {
//        scr_entref_t entref;
//        entref.classnum = CLASS_NUM_ENTITY;
//        entref.entnum = idx;
//
//        giveweapon(idx, weapon, 0, false);
//
//        common::memory::invoke<void>(0x8224C620, weapon);
//        common::memory::invoke<void>(0x8224C620, "weapon");
//        common::memory::invoke<void>(0x8224C348, slot);
//        scrVmPub->outparamcount = 3;
//        common::memory::invoke<void>(0x821D8488, entref);
//        scrVmPub->outparamcount = 0;
//
//        common::memory::invoke<void>(0x82249DF0);
//    }
//
//    XexUtils::Detour* VM_Notify = nullptr;
//    void vm_notify_f(unsigned int notifyListOwnerId, uint16_t stringValue, VariableValue* top)
//    {
//        int32_t self = common::memory::invoke<int32_t>(0x82243758, notifyListOwnerId);
//        std::string notify = common::memory::invoke<const char*>(0x82241898, stringValue);
//
//        if (notify == "gave_killstreak")
//        {
//            DbgPrint("[%s] killstreak: %X\n", __FUNCTION__, scrVmPub->function_frame->fs.pos);
//        }
//
//        if (notify == "weapon_fired")
//        {
//            //auto ks = GetFunctionHandle("maps/mp/killstreaks/_killstreaks", "trygivekillstreak");
//
//            //DbgPrint("function handle: %X", ks);
//
//            common::memory::invoke<void>(0x8224C348, 25);
//            common::memory::invoke<void>(0x8224C620, "nuke");
//            auto thread = common::memory::invoke<unsigned int>(0x82250318, self, CLASS_NUM_ENTITY, 0x494885D, 2);
//
//            common::memory::invoke<void>(0x82249DF0);
//            common::memory::invoke<void>(0x8224B210, thread);
//
//            //setactionslot(0, 4, "airdrop_marker_mp");
//
//            // 0x31A8 0x31AFA
//
//            //int type;
//            //unsigned int entArrayId = g_classMap[CLASS_NUM_ENTITY].id; // common::memory::invoke<unsigned int>(0x82247F68, 0, CLASS_NUM_ENTITY);
//
//            //auto variable = common::memory::invoke<unsigned int>(0x82245CC0, index, common::memory::invoke<unsigned int>(0x82242250, "killstreaks", 0));
//            //auto ArrayVariable = common::memory::invoke<unsigned int>(0x82245BD0, variable, 1);
//            //VariableValueInternalTypeU* value = common::memory::invoke<VariableValueInternalTypeU*>(0x82243D90, variable, ArrayVariable);
//            //int ksArray_ = 0xC801 * (value->u.intValue & 1);
//            //int type = common::memory::invoke<int>(0x82244290, ksArray_ + 0x9002, ArrayVariable);
//
//            //DbgPrint("[%s] %X", __FUNCTION__, type);
//
//            //DbgPrint("[%s] script-method called: (%i)%s\n", __FUNCTION__, 0xB026, "maps/mp/gametypes/_class::giveloadout");
//
//            // auto ArrayVariableIndex = FindArrayVariableIndex(id, fieldName); // doesn't exist or is inlined
//
//            // unsigned int value = common::memory::invoke<unsigned int>(0x82245CC0, index, firstSibling);
//
//            //auto firstSibling = common::memory::invoke<unsigned int>(0x82243F08, index);
//            //auto v13 = 0xC801 * (index & 1) + 0x9002;
//            //for (unsigned int i = common::memory::invoke<unsigned int>(0x82243F08, index); i; i = common::memory::invoke<unsigned int>(0x82243F20, v13, i))
//            //{
//            //    DbgPrint("[%s] %X", __FUNCTION__, i);
//            //}
//
//            // unsigned int value = common::memory::invoke<VariableValue*>(0x82243D90, index, firstSibling)->u.intValue;
//            // common::memory::invoke<void>(0x82249DF0);
//
//
//            //void setKillstreak(char* killstreakName) {
//            //    short arrayId = Fields::String::getField<short>(pers, "killstreaks", 0, CT_ENTITY);
//
//            //    int ksArray = GetVariableValueAddress(arrayId, GetArrayVariable(arrayId, 1))->intValue;
//            //    int ksArray_ = 0xC800 * (ksArray & 1);
//
//            //    for (int sValue = FindFirstSibling(ksArray); sValue; sValue = FindNextSibling(ksArray_, sValue)) {
//            //        switch (int cValue = GetValueType(ksArray, sValue)) {
//            //        case VAR_STRING:
//            //            GetVariableValueAddress(ksArray_, sValue)->stringValue = SL_GetString(killstreakName);
//            //            break;
//            //        default:
//            //            GetVariableValueAddress(ksArray_, sValue)->intValue = 1;
//            //            break;
//            //        }
//            //    }
//            //}
//
//            //int parentId = g_classMap[CLASS_NUM_ENTITY].id;
//            //unsigned int name = (self - 0x800000) & 0xFFFFFF;
//            //auto v7 = 51201 * (parentId & 1);
//            //unsigned int arrayVariableIndex = common::memory::invoke<unsigned int>(0x82242FD0, 51201 * (parentId & 1) + 36866, name, (101 * name + parentId) % 0xC7FF + 1);
//            
//            //int type;
//            //uint32_t fieldId = common::memory::invoke<uint32_t>(0x822448A0, "hasradar", &type);
//
//            //uint16_t str = common::memory::invoke<uint16_t>(0x82242250, "killstreaks", 0);
//            //unsigned int value = common::memory::invoke<unsigned int>(0x82245CC0, parentId, str);
//            //auto VariableValueAddress = common::memory::invoke<VariableValue*>(0x82243D90, parentId, value);
//
//            //DbgPrint("[%s] %X", __FUNCTION__, VariableValueAddress->u.intValue);
//
//            //unsigned int index = 0x31A8; // 0x105E; // scriptPersIndex
//
//            //int value = common::memory::invoke<int>(0x82245CC0, index, common::memory::invoke<int>(0x82241CE8, "killstreaks"));
//            //auto arrayId = common::memory::invoke<VariableValue*>(0x82243D90, index, value);
//
//            //int ksArray = common::memory::invoke<VariableValue*>(0x82243D90, arrayId, common::memory::invoke<int>(0x82245BD0, arrayId, 1))->u.intValue;
//            //int ksArray_ = 0xC801 * (ksArray & 1);
//
//            //DbgPrint("[%s] '%X' ksArray!", __FUNCTION__, ksArray);
//            //DbgPrint("[%s] '%X' ksArray_!", __FUNCTION__, ksArray_);
//            //for (int sValue = common::memory::invoke<int>(0x82243F08, ksArray); sValue; sValue = common::memory::invoke<int>(0x82243F20, ksArray_, sValue))
//            //{
//            //    DbgPrint("[%s] '%X' sValue!", __FUNCTION__, sValue);
//            //    switch (int cValue = common::memory::invoke<int>(0x82244290, ksArray, sValue))
//            //    {
//            //    case 2:
//            //        common::memory::invoke<VariableValue*>(0x82243D90, ksArray_, sValue)->u.stringValue = common::memory::invoke<int>(0x82241CE8, "uav");
//            //        break;
//            //    default:
//            //        common::memory::invoke<VariableValue*>(0x82243D90, ksArray_, sValue)->u.intValue = 1;
//            //        break;
//            //    }
//            //}
//
//            //DbgPrint("[%s] '%X' found!", __FUNCTION__, arrayId->u.intValue);
//        }
//
//        VM_Notify->GetOriginal<decltype(&vm_notify_f)>()(notifyListOwnerId, stringValue, top);
//    }
//
//#ifdef min
//#undef min
//#endif
//
//	XexUtils::Detour* DB_GetRawBuffer = nullptr;
//    void db_read_rawfile(RawFile* rawfile, char* buf, int size)
//    {
//        if (rawfile->len > 0 && rawfile->compressedLen == 0)
//        {
//            std::memset(buf, 0, size);
//            std::memcpy(buf, rawfile->buffer, std::min(rawfile->len, size));
//            return;
//        }
//
//        DB_GetRawBuffer->GetOriginal<decltype(&db_read_rawfile)>()(rawfile, buf, size);
//    }
//
//    typedef void* (*Hunk_AllocateTempMemoryHigh_t)(int size);
//    static Hunk_AllocateTempMemoryHigh_t Hunk_AllocateTempMemoryHigh = Hunk_AllocateTempMemoryHigh_t(0x8228FA98);
//
//    inline int32_t read_uint32(const std::string& data, size_t offset)
//    {
//        if (offset + 4 > data.size())
//            return 0;
//
//        int32_t value;
//        memcpy(&value, &data[offset], sizeof(int32_t));
//        return value;
//    }
//
//    XexUtils::Detour* Load_RawFileAsset = nullptr;
//    void load_rawfile_asset(RawFile** rawfile)
//    {
//        RawFile* script = *rawfile;
//        //if (!strcmp(script->name, "maps/mp/gametypes/_class.gsc"))
//        //{
//        //    DbgPrint("[%s] source file '%s' found! %X", __FUNCTION__, script->name, script);
//        //    XAssetHeader* header;
//
//        //    std::string data;
//        //    read_file("game:/gsc/_class.gsc", &data);
//
//        //    header->rawfile->compressedLen = read_uint32(data, 0);
//        //    header->rawfile->len = read_uint32(data, 4);
//        //    DbgPrint("[%s] %i %i", __FUNCTION__, header->rawfile->compressedLen, header->rawfile->len);
//
//        //    int length = header->rawfile->len + 1;
//        //    const char* buff = (const char*)Hunk_AllocateTempMemoryHigh(length) + 0x10;
//        //    std::memcpy((char*)buff, data.erase(0, 8).data(), length);
//
//        //    header->rawfile->buffer = buff;
//        //    DbgPrint("[%s] %X", __FUNCTION__, buff);
//
//        //    custom_scripts.push_back(std::make_pair(header->rawfile->name, header));
//        //    *rawfile = header->rawfile;
//        //    return;
//        //}
//        //DbgPrint("[%s] source file '%s' dumped!", __FUNCTION__, script->name);
//
//        Load_RawFileAsset->GetOriginal<decltype(&load_rawfile_asset)>()(rawfile);
//    }
//
//    RawFile* placeholder_rawfile;
//    XexUtils::Detour* DB_ReadRawFile = nullptr;
//    char* db_read_raw_file(const char* filename, char* buf, int size)
//    {
//        char* result = DB_ReadRawFile->GetOriginal<decltype(&db_read_raw_file)>()(filename, buf, size);
//
//
//        return result;
//    }
//
//    struct HunkUser
//    {
//        HunkUser* current;
//        HunkUser* next;
//        int maxSize;
//        int end;
//        int pos;
//        const char* name;
//        bool fixed;
//        int type;
//        unsigned __int8 buf[1];
//    };
//
//	bool hasoverwritten = false;
//	XexUtils::Detour* GScr_LoadGametypeScript = nullptr;
//    void gscr_load_gametype_script(int gametype)
//    {
//        if (gametype == 1 && !hasoverwritten)
//        {
//            auto pos = scrVmPub->function_frame->fs.pos;
//
//            RawFile* rawfile = common::memory::invoke<RawFile*>(0x8219BBC8, 34, "maps/mp/gametypes/_playercards.gsc");
//            DbgPrint("[%s] source file '%s' found! %X", __FUNCTION__, rawfile->name, rawfile);
//
//            rawfile->compressedLen = read_uint32(data, 0);
//            rawfile->len = read_uint32(data, 4);
//            int length = rawfile->len + 1;
//            auto buffer = common::memory::invoke<char*>(0x8228FA98, length);
//
//            memcpy(buffer, data.substr(0, 8).data(), length);
//            rawfile->buffer = buffer;
//
//            auto CanonicalFileName = common::memory::invoke<unsigned int>(0x82242930, "maps/mp/gametypes/_playercards.gsc");
//            unsigned int variable = common::memory::invoke<unsigned int>(0x82243AD8, pos, CanonicalFileName);
//            common::memory::invoke<void>(0x822429C8, CanonicalFileName);
//
//            DbgPrint("[%s] variable = %X", __FUNCTION__, variable);
//
//            unsigned int object = common::memory::invoke<unsigned int>(0x82244190, pos, variable);
//            DbgPrint("[%s] object = %X", __FUNCTION__, object);
//
//            hasoverwritten = true;
//        }
//
//        GScr_LoadGametypeScript->GetOriginal<decltype(&gscr_load_gametype_script)>()(gametype);
//	}
//
//    int wait = 0;
//    XexUtils::Detour* XInputGetState = nullptr;
//    int iw4::xinput_get_state(unsigned int dwUserIndex, _XINPUT_STATE* pXInputState)
//    {
//        wait++;
//        int result = XInputGetState->GetOriginal<decltype(&xinput_get_state)>()(dwUserIndex, pXInputState);
//
//        //	pXInputState->Gamepad.wButtons &= ~XINPUT_GAMEPAD_DPAD_UP;
//        //	pXInputState->Gamepad.wButtons &= ~XINPUT_GAMEPAD_DPAD_DOWN;
//        //	pXInputState->Gamepad.wButtons &= ~XINPUT_GAMEPAD_DPAD_LEFT;
//        //	pXInputState->Gamepad.wButtons &= ~XINPUT_GAMEPAD_DPAD_RIGHT;
//        //	pXInputState->Gamepad.wButtons &= ~XINPUT_GAMEPAD_X;
//        //	pXInputState->Gamepad.wButtons &= ~XINPUT_GAMEPAD_B;
//        //	pXInputState->Gamepad.wButtons &= ~XINPUT_GAMEPAD_A;
//        //	pXInputState->Gamepad.wButtons &= ~XINPUT_GAMEPAD_Y;
//        //	pXInputState->Gamepad.wButtons &= ~XINPUT_GAMEPAD_LEFT_SHOULDER;
//        //	pXInputState->Gamepad.wButtons &= ~XINPUT_GAMEPAD_RIGHT_SHOULDER;
//
//
//        if (is_menu_closed)
//        {
//
//            if (pXInputState->Gamepad.wButtons & XINPUT_GAMEPAD_DPAD_UP)
//            {
//                is_menu_closed = false;
//                wait = 0;
//            }
//        }
//        else
//        {
//            if (pXInputState->Gamepad.wButtons & XINPUT_GAMEPAD_DPAD_UP)
//            {
//                if (wait > 30)
//                {
//                    scroll--;
//                    if (scroll < 1)
//                        scroll = max_scroll;
//                    wait = 0;
//                }
//            }
//            if (pXInputState->Gamepad.wButtons & XINPUT_GAMEPAD_DPAD_DOWN)
//            {
//                if (wait > 30)
//                {
//                    scroll++;
//                    if (scroll > max_scroll)
//                        scroll = 1;
//                    wait = 0;
//                }
//            }
//            if (pXInputState->Gamepad.wButtons & XINPUT_GAMEPAD_DPAD_LEFT)
//            {
//                if (wait > 30)
//                {
//                    scroll--;
//                    if (scroll < 1)
//                        scroll = max_scroll;
//                    wait = 0;
//                }
//            }
//            if (pXInputState->Gamepad.wButtons & XINPUT_GAMEPAD_DPAD_RIGHT)
//            {
//                if (wait > 30)
//                {
//                    scroll++;
//                    if (scroll > max_scroll)
//                        scroll = 1;
//                    wait = 0;
//                }
//            }
//            if (pXInputState->Gamepad.wButtons & XINPUT_GAMEPAD_LEFT_SHOULDER)
//            {
//                if (wait > 30)
//                {
//                    current--;
//                    if (current < 0)
//                        current = 3;
//                    wait = 0;
//                }
//            }
//            if (pXInputState->Gamepad.wButtons & XINPUT_GAMEPAD_RIGHT_SHOULDER)
//            {
//                if (wait > 30)
//                {
//                    current++;
//                    if (current > 3)
//                        current = 0;
//                    wait = 0;
//                }
//            }
//            if (pXInputState->Gamepad.wButtons & XINPUT_GAMEPAD_RIGHT_THUMB)
//            {
//                is_menu_closed = true;
//                wait = 0;
//            }
//            if (pXInputState->Gamepad.wButtons & XINPUT_GAMEPAD_A)
//            {
//                if (wait > 50)
//                {
//                    iw4::function();
//
//                    wait = 0;
//                }
//            }
//        }
//
//        return result;
//    }
//
//
//    XexUtils::Detour* VM_Execute_0 = nullptr;
//    unsigned int  vm_execute_0_hook(int localId, const char* pos, int paramcount)
//    {
//        unsigned int result = VM_Execute_0->GetOriginal<decltype(&vm_execute_0_hook)>()(localId, pos, paramcount);
//
//        return result;
//    }
//
//    union DvarValue
//    {
//        bool enabled;
//        int integer;
//        unsigned int unsignedInt;
//        float value;
//        float vector[4];
//        const char* string;
//        unsigned __int8 color[4];
//    };
//
//    struct dvar_t
//    {
//        char pad_0000[8];
//        DvarValue current;
//    };
//
//    void iw4::initiate()
//    {
//        //DB_ReadRawFile = new XexUtils::Detour(0x8219ACD8, db_read_raw_file);
//        //DB_ReadRawFile->Install();
//        
//        //GScr_LoadGametypeScript = new XexUtils::Detour(0x82249D78, gscr_load_gametype_script);
//        //GScr_LoadGametypeScript->Install();
//        
//        //GScr_SetDvar = new XexUtils::Detour(0x821F2E80, gscr_set_dvar);
//        //GScr_SetDvar->Install();
//
//        //VM_Execute_0 = new XexUtils::Detour(0x82250088, vm_execute_0_hook);
//        //VM_Execute_0->Install();
//
//        //Load_RawFileAsset = new XexUtils::Detour(0x82249D78, load_rawfile_asset);
//        //Load_RawFileAsset->Install();
//        
//        //DB_GetRawBuffer = new XexUtils::Detour(0x8219BA88, db_read_rawfile);
//        //DB_GetRawBuffer->Install();
//
//		//CL_ReadyToSendPacket = new XexUtils::Detour(0x821401E0, cl_ready_to_send_packet);
//		//CL_ReadyToSendPacket->Install();
//
//        VM_Notify = new XexUtils::Detour(0x8224A9A0, vm_notify_f);
//        VM_Notify->Install();
//
//        //DB_FindXAssetHeader = new XexUtils::Detour(0x8219BBC8, db_find_xasset_header);
//        //DB_FindXAssetHeader->Install();
//
//		//XInputGetState = new XexUtils::Detour(0x82331E18, xinput_get_state);
//		//XInputGetState->Install();
//
//		//R_EndFrame = new XexUtils::Detour(0x82351748, r_end_frame);
//		//R_EndFrame->Install();
//
//		//R_AddCmdDrawStretchPic = new XexUtils::Detour(0x8234F9B8, r_add_cmd_draw_stretch_pic);
//		//R_AddCmdDrawStretchPic->Install();
//
//        // iw4::weapon_options.push_back("hello world");
//        DbgPrint("component::iw4 registered!");
//	}
//
//    void iw4::uninitiate()
//    {
//        VM_Notify->Remove();
//		delete VM_Notify;
//
//        //XInputGetState->Remove();
//        //delete XInputGetState;
//
//        //R_EndFrame->Remove();
//        //delete R_EndFrame;
//    }
//}