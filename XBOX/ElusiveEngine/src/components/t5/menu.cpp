#include <stdafx.h>
#include "menu.h"

#include "render/render.h"

namespace component 
{
	namespace t5
	{
        typedef void (*VoidCallback)();
        XINPUT_STATE buttons;

        bool menu::disable_dlc = false;
        bool menu::force_host = false;
        bool menu::is_menu_closed = true;
        int menu::team_difference, menu::max_players, menu::min_players;
        int menu::max_scroll = 0,menu::max_options = 7,menu::scroll = 1,menu::count = 0,menu::current = 0;
        const char*menu::description = "placeholder";

        VoidCallback menu::function;
        std::vector<std::string> menu::weapon_options;
        int menu::var_weapon_options = 0;
        std::vector<std::string> menu::gamemode_options;
        int menu::var_gamemode_options = 0;

        void menu::render_shader(float x, float y, float w, float h, float* color, const char* shader = "white")
        {
            common::memory::invoke<void>(0x8263EA68, x, y, w, h, 0, 0, 1, 1, color, menu::register_material(shader, 7)); // background
        }

        float menu::get_text_width(std::string text, float scale, bool half)
        {
            if (half)
                return (game::render::get_text_width(text.c_str(), scale) / 2.f) * scale;

            return game::render::get_text_width(text.c_str(), scale) * scale;
        }

        void menu::render_text(std::string text, menu::Font_s* font, float x, float y, float scale, float rotation, float* color, int style, float* glowcolor)
        {
            common::memory::invoke<void>(0x8263F278, text.data(), text.size(), font, x, y, scale, scale, scale, rotation, color, style, glowcolor, font->material, font->glowMaterial, 0, 0, 0, 0);
        }

        void menu::Drawline(float x, float y, float x2, float y2, float* color, float size)
        {
            float delta[2];
            delta[0] = x - x2;
            delta[1] = y - y2;

            float angle = atan2(delta[1], delta[0]) * (180.0f / 3.141592654f);
            float length = sqrtf(delta[0] * delta[0] + delta[1] * delta[1]);

            float coords[2];
            coords[0] = x2 + ((delta[0] - length) / 2.0f);
            coords[1] = y2 + (delta[1] / 2.0f);

            common::memory::invoke<void>(
                0x821B86A8,
                (void*)0x82A06718,
                coords[0],
                coords[1],
                length,
                size,
                angle,
                color,
                menu::register_material("white", 7)
            );
        }

        void menu::draw_check(float x, float y, float w, float h, float* color)
        {
            Drawline(x + 2.0f, y + (h / 1.95f), x + (w / 2.0f), y + h - 2.0f, color, 2.0f);
            Drawline(x + (w / 2.0f), y + h - 2.0f, x + w - 2.0f, y - 2.0f, color, 2.0f);
        }

        void menu::draw_arrow(float x, float y, float w, float h, float* color)
        {
            float midY = y + (h / 2.0f);
            float tipX = x + w;
            Drawline(tipX, midY, tipX - (w * 0.45f), y, color, 2.0f);
            Drawline(tipX, midY, tipX - (w * 0.45f), y + h, color, 2.0f);
        }

        void menu::AddVoid(const char* text, const char* desc, VoidCallback function, bool submenu)
        {
            menu::max_scroll++;
            bool hovered = false;
            auto font = menu::register_font("fonts/normalfont");
            if (menu::scroll <= menu::max_options && menu::max_scroll <= menu::max_options)
            {
                if (menu::scroll == menu::max_scroll)
                {
                    common::memory::invoke<void>(0x8263EA68,
                        (menu::get_screen_width() / 2) - 250.f,
                        205.5f + (menu::max_scroll * (menu::get_pixel_height(font) * 0.65f)),
                        484.f,
                        21.5f,
                        0, 0, 1, 1,
                        game::render::maincolor,
                        menu::register_material("white", 7)
                    );
                    hovered = true;
                }
                if (submenu)
				    draw_arrow(((menu::get_screen_width() / 2.0f) + 227.0f) - 15.0f, 211.0f + (menu::max_scroll * (menu::get_pixel_height(font) * 0.65f)), 10.f, 8.f, hovered ? game::render::maincolordarker : game::render::white);
                
                render_text(text, font, hovered ? (menu::get_screen_width() / 2) - 235.f : (menu::get_screen_width() / 2) - 245.f, 226.f + (menu::max_scroll * (menu::get_pixel_height(font) * 0.65f)), 0.55f, 0.0f, hovered ? game::render::maincolordarker : game::render::white, 0, NULL);
            }
            else if ((menu::max_scroll > (scroll - menu::max_options)) && menu::max_scroll <= scroll)
            {
                if (menu::scroll == menu::max_scroll)
                {
                    common::memory::invoke<void>(0x8263EA68,
                        (menu::get_screen_width() / 2) - 250.f,
                        203.5f + ((menu::max_scroll - (scroll - menu::max_options)) * (menu::get_pixel_height(font) * 0.65f)),
                        484.f,
                        21.5f,
                        0, 0, 1, 1,
                        game::render::maincolor,
                        menu::register_material("white", 7)
                    );
                    hovered = true;
                }

                if (submenu)
                    draw_arrow(((menu::get_screen_width() / 2.0f) + 227.0f) - 15.0f, 211.0f + ((menu::max_scroll - (menu::scroll - menu::max_options)) * (menu::get_pixel_height(font) * 0.65f)), 10.f, 8.f, hovered ? game::render::maincolordarker : game::render::white);

				render_text(text, font, hovered ? (menu::get_screen_width() / 2) - 235.f : (menu::get_screen_width() / 2) - 245.f, 226.f + ((menu::max_scroll - (scroll - menu::max_options)) * (menu::get_pixel_height(font) * 0.65f)), 0.55f, 0.0f, hovered ? game::render::maincolordarker : game::render::white, 0, NULL);
            }

            if (hovered)
            {
                menu::function = function;
                menu::description = desc;
            }
        }

        void menu::AddInt(const char* text, int min, int max, int step, int& var, const char* desc, VoidCallback function)
        {
            menu::max_scroll++;
            bool hovered = false;

            Font_s* font = menu::register_font("fonts/normalfont");

            char var_text[32];
            sprintf(var_text, "%i", var);

            if (menu::scroll <= menu::max_options && menu::max_scroll <= menu::max_options)
            {
                if (menu::scroll == menu::max_scroll)
                {
                    common::memory::invoke<void>(
                        0x8263EA68,
                        (menu::get_screen_width() / 2.0f) - 250.0f,
                        203.5f + (menu::max_scroll * (menu::get_pixel_height(font) * 0.65f)),
                        484.0f,
                        23.5f,
                        0, 0, 1, 1,
                        game::render::maincolor,
                        menu::register_material("white", 7)
                    );
                    hovered = true;
                }

                render_text(var_text, font, (menu::get_screen_width() / 2.0f) + 227.0f - game::render::get_text_width(var_text, 0.65f), 226.0f + (menu::max_scroll * (menu::get_pixel_height(font) * 0.65f)), 0.55f, 0.0f, hovered ? game::render::maincolordarker : game::render::white, 0, NULL);
                render_text(text, font, hovered ? (menu::get_screen_width() / 2) - 235.f : (menu::get_screen_width() / 2) - 245.f, 226.f + (menu::max_scroll * (menu::get_pixel_height(font) * 0.65f)), 0.55f, 0.0f, hovered ? game::render::maincolordarker : game::render::white, 0, NULL);
            }

            else if ((menu::max_scroll > (menu::scroll - menu::max_options)) && menu::max_scroll <= menu::scroll)
            {
                if (menu::scroll == menu::max_scroll)
                {
                    common::memory::invoke<void>(
                        0x8263EA68,
                        (menu::get_screen_width() / 2.0f) - 250.0f,
                        203.5f + ((menu::max_scroll - (menu::scroll - menu::max_options)) * (menu::get_pixel_height(font) * 0.65f)),
                        484.0f,
                        23.5f,
                        0, 0, 1, 1,
                        game::render::maincolor,
                        menu::register_material("white", 7)
                    );
                    hovered = true;
                }

                common::memory::invoke<void>(
                    0x8263F018,
                    text,
                    strlen(text),
                    font,
                    hovered ? (menu::get_screen_width() / 2.0f) - 235.0f : (menu::get_screen_width() / 2.0f) - 245.0f,
                    226.0f + ((menu::max_scroll - (menu::scroll - menu::max_options)) * (menu::get_pixel_height(font) * 0.65f)),
                    0.55f,
                    0.55f,
                    0.0f,
                    game::render::white,
                    0
                );

                render_text(text, font, hovered ? (menu::get_screen_width() / 2) - 235.f : (menu::get_screen_width() / 2) - 245.f, 226.f + ((menu::max_scroll - (scroll - menu::max_options)) * (menu::get_pixel_height(font) * 0.65f)), 0.55f, 0.0f, hovered ? game::render::maincolordarker : game::render::white, 0, NULL);
                render_text(var_text, font, (menu::get_screen_width() / 2.0f) + 227.0f - game::render::get_text_width(var_text, 0.65f), 226.0f + (menu::max_scroll * (menu::get_pixel_height(font) * 0.65f)), 0.55f, 0.0f, hovered ? game::render::maincolordarker : game::render::white, 0, NULL);
            }

            if (hovered)
            {
                menu::description = desc;
                menu::function = function;
            }
        }

        void menu::AddBoolean(const char* text, bool& var, const char* desc, VoidCallback function)
        {
            menu::max_scroll++;
            bool hovered = false;
            Font_s* font = menu::register_font("fonts/normalFont");

            if (menu::scroll <= menu::max_options && menu::max_scroll <= menu::max_options)
            {
                if (menu::scroll == menu::max_scroll)
                {
                    common::memory::invoke<void>(
                        0x8263EA68,
                        (menu::get_screen_width() / 2.0f) - 250.0f,
                        203.5f + (menu::max_scroll * (menu::get_pixel_height(font) * 0.65f)),
                        484.0f,
                        23.5f,
                        0, 0, 1, 1,
                        game::render::maincolor,
                        menu::register_material("white", 7)
                    );
                    hovered = true;
                }

                common::memory::invoke<void>(
                    0x8263EA68,
                    ((menu::get_screen_width() / 2.0f) + 227.0f) - 15.0f,
                    208.0f + (menu::max_scroll * (menu::get_pixel_height(font) * 0.65f)),
                    15.0f,
                    15.0f,
                    0, 0, 1, 1,
                    game::render::black,
                    menu::register_material("white", 7)
                );

                if (var)
                {
                    menu::draw_check(
                        ((menu::get_screen_width() / 2.0f) + 227.0f) - 15.0f,
                        208.0f + (menu::max_scroll * (menu::get_pixel_height(font) * 0.65f)),
                        15.0f,
                        15.0f,
                        game::render::maincolor
                    );
                }
                render_text(text, font, hovered ? (menu::get_screen_width() / 2) - 235.f : (menu::get_screen_width() / 2) - 245.f, 226.f + (menu::max_scroll * (menu::get_pixel_height(font) * 0.65f)), 0.55f, 0.0f, hovered ? game::render::maincolordarker : game::render::white, 0, NULL);
            }
            else if ((menu::max_scroll > (menu::scroll - menu::max_options)) && menu::max_scroll <= menu::scroll)
            {
                if (menu::scroll == menu::max_scroll)
                {
                    common::memory::invoke<void>(
                        0x8263EA68,
                        (menu::get_screen_width() / 2.0f) - 250.0f,
                        203.5f + ((menu::max_scroll - (menu::scroll - menu::max_options)) * (menu::get_pixel_height(font) * 0.65f)),
                        484.0f,
                        23.5f,
                        0, 0, 1, 1,
                        game::render::maincolor,
                        menu::register_material("white", 7)
                    );
                    hovered = true;
                }

                common::memory::invoke<void>(
                    0x8263EA68,
                    ((menu::get_screen_width() / 2.0f) + 227.0f) - 15.0f,
                    208.0f + ((menu::max_scroll - (menu::scroll - menu::max_options)) * (menu::get_pixel_height(font) * 0.65f)),
                    15.0f,
                    15.0f,
                    0, 0, 1, 1,
                    game::render::black,
                    menu::register_material("white", 7)
                );

                if (var)
                {
                    menu::draw_check(
                        ((menu::get_screen_width() / 2.0f) + 227.0f) - 15.0f,
                        208.0f + ((menu::max_scroll - (menu::scroll - menu::max_options)) * (menu::get_pixel_height(font) * 0.65f)),
                        15.0f,
                        15.0f,
                        game::render::maincolor
                    );
                }
                render_text(text, font, hovered ? (menu::get_screen_width() / 2) - 235.f : (menu::get_screen_width() / 2) - 245.f, 226.f + ((menu::max_scroll - (scroll - menu::max_options)) * (menu::get_pixel_height(font) * 0.65f)), 0.55f, 0.0f, hovered ? game::render::maincolordarker : game::render::white, 0, NULL);
            }

            if (hovered)
            {
                menu::description = desc;
                menu::function = function;
            }
        }


        void menu::AddString(const char* text, std::vector<std::string>& var, int& index, const char* desc, VoidCallback function)
        {
            menu::max_scroll++;
            bool hovered = false;

            Font_s* font = menu::register_font("fonts/normalfont");
            const char* current_str = var[index].c_str();

            char var_text[32];
            sprintf(var_text, "%i", var);

            if (menu::scroll <= menu::max_options && menu::max_scroll <= menu::max_options)
            {
                if (menu::scroll == menu::max_scroll)
                {
                    common::memory::invoke<void>(
                        0x8263EA68,
                        (menu::get_screen_width() / 2.0f) - 250.0f,
                        203.5f + (menu::max_scroll * (menu::get_pixel_height(font) * 0.65f)),
                        484.0f,
                        23.5f,
                        0, 0, 1, 1,
                        game::render::maincolor,
                        menu::register_material("white", 7)
                    );
                    hovered = true;
                }

                render_text(current_str, font, (menu::get_screen_width() / 2.0f) + 227.0f - menu::get_text_width(current_str, .65f, false), 226.0f + (menu::max_scroll * (menu::get_pixel_height(font) * 0.65f)), 0.55f, 0.0f, hovered ? game::render::maincolordarker : game::render::white, 0, NULL);
                render_text(text, font, hovered ? (menu::get_screen_width() / 2) - 235.f : (menu::get_screen_width() / 2) - 245.f, 226.f + (menu::max_scroll * (menu::get_pixel_height(font) * 0.65f)), 0.55f, 0.0f, hovered ? game::render::maincolordarker : game::render::white, 0, NULL);
            }

            else if ((menu::max_scroll > (menu::scroll - menu::max_options)) && menu::max_scroll <= menu::scroll)
            {
                if (menu::scroll == menu::max_scroll)
                {
                    common::memory::invoke<void>(
                        0x8263EA68,
                        (menu::get_screen_width() / 2.0f) - 250.0f,
                        203.5f + ((menu::max_scroll - (menu::scroll - menu::max_options)) * (menu::get_pixel_height(font) * 0.65f)),
                        484.0f,
                        23.5f,
                        0, 0, 1, 1,
                        game::render::maincolor,
                        menu::register_material("white", 7)
                    );
                    hovered = true;
                }

                common::memory::invoke<void>(
                    0x8263F018,
                    text,
                    strlen(text),
                    font,
                    hovered ? (menu::get_screen_width() / 2.0f) - 235.0f : (menu::get_screen_width() / 2.0f) - 245.0f,
                    226.0f + ((menu::max_scroll - (menu::scroll - menu::max_options)) * (menu::get_pixel_height(font) * 0.65f)),
                    0.55f,
                    0.55f,
                    0.0f,
                    game::render::white,
                    0
                );

                render_text(current_str, font, (menu::get_screen_width() / 2.0f) + 227.0f - menu::get_text_width(current_str, .65f, false), 226.0f + (menu::max_scroll * (menu::get_pixel_height(font) * 0.65f)), 0.55f, 0.0f, hovered ? game::render::maincolordarker : game::render::white, 0, NULL);
                render_text(text, font, hovered ? (menu::get_screen_width() / 2) - 235.f : (menu::get_screen_width() / 2) - 245.f, 226.f + ((menu::max_scroll - (scroll - menu::max_options)) * (menu::get_pixel_height(font) * 0.65f)), 0.55f, 0.0f, hovered ? game::render::maincolordarker : game::render::white, 0, NULL);
            }

            if (hovered)
            {
                menu::description = desc;
                menu::function = function;
            }
        }

        bool menu::KeyIsDown(XINPUT_STATE xState, short button)
        {
            return (xState.Gamepad.wButtons & button) ? true : false;
        }

        int buttonBuf = 0;
        void menu::button_monitor()
        {
            buttonBuf++;
            if (KeyIsDown(buttons, XINPUT_GAMEPAD_DPAD_UP))
            {
                if (buttonBuf > 30)
                {
					scroll--;
                    if (scroll < 1)
                        scroll = max_scroll;
					buttonBuf = 0;
                }
            }
            else if (KeyIsDown(buttons, XINPUT_GAMEPAD_DPAD_DOWN))
            {
                if (buttonBuf > 30)
                {
                    scroll++;
                    if (scroll > max_scroll)
                        scroll = 1;
                    buttonBuf = 0;
                }
            }
            else if (KeyIsDown(buttons, XINPUT_GAMEPAD_RIGHT_SHOULDER))
            {
                if (buttonBuf > 30)
                {
                    current++;
                    if (current > 3)
                        current = 0;
                    buttonBuf = 0;
                }
            }
            else if (KeyIsDown(buttons, XINPUT_GAMEPAD_LEFT_SHOULDER))
            {
                if (buttonBuf > 30)
                {
                    current--;
                    if (current < 0)
                        current = 3;
                    buttonBuf = 0;
                }
            }
        }
	}
}
