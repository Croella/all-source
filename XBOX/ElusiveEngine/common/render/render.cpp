#include <stdafx.h>

#include "render.h"

#include "../memory.h"

namespace game
{
	float render::red[4] = { 1.f, 0.f, 0.f, 1.f };
	float render::pink[4] = { 1.f, 1.f, 0.f, 1.f };
	float render::pinkhalf[4] = { 1.f, 1.f, 0.f, .5f };
	float render::invisible[4] = { 0.f, 0.f, 0.f, 0.f };
	float render::redhalf[4] = { 1.f, 0.f, 0.f, 0.5f };
    float render::maincolor[4] = { 0.875f, 0.722f, 0.529f, 1.0f };
    float render::maincolordarker[4] = { maincolor[0] - .55f, maincolor[1] - .55f, maincolor[2] - .55f, 1.0f};
	float render::maincolorhalf[4] = { 1.f, .2f, 1.f, .5f };
	float render::maincolortintedquartered[4] = { .5f, .5f, 1.f, .25f };
	float render::white[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
	float render::grey1[4] = { 0.15, 0.15, 0.15, .75f };
	float render::grey2[4] = { 0.39, 0.39, 0.39, .75f };
	float render::grey3[4] = { 0.82, 0.82, 0.82, .75f };
	float render::lightgrey[4] = { .666f, .666f, .666f, .666f };
	float render::black[4] = { 0.f, 0.f, 0.f, 1.f };


    struct CharWidth
    {
        static const float widths[256];
    };

    const float CharWidth::widths[256] =
    {
        0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,  // 0-15
        0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,  // 16-31
        5,5,7,12,12,18,14,4,7,7,8,12,5,7,5,6,  // 32-47 (space, !, ", #, etc)
        12,12,12,12,12,12,12,12,12,12,5,5,12,12,12,12,  // 48-63 (0-9, etc)
        20,14,14,14,14,12,11,15,14,5,10,13,11,17,14,15,  // 64-79 (A-O)
        13,15,14,13,13,14,13,19,13,13,12,7,6,7,12,12,  // 80-95 (P-Z, etc)
        7,12,12,11,12,12,6,12,12,5,5,11,5,17,12,12,  // 96-111 (a-o)
        12,12,8,11,7,12,11,15,11,11,11,8,5,8,12,0,  // 112-127 (p-z, etc)
        0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,  // 128-143
        0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,  // 144-159
        0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,  // 160-175
        0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,  // 176-191
        0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,  // 192-207
        0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,  // 208-223
        0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,  // 224-239
        0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0   // 240-255
    };

    float render::get_text_width(const char* text, float scale)
    {
        if (!text)
            return 0.0f;

        float width = 0.0f;

        for (int i = 0; text[i] != '\0'; i++)
        {
            unsigned char c = (unsigned char)text[i];
            width += CharWidth::widths[c];
        }

        return width;
    }
}