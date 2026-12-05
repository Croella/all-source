#pragma once

namespace game
{
	class render
	{
	public:
		static float red[4];
		static float pink[4];
		static float pinkhalf[4];
		static float invisible[4];
		static float redhalf[4];
		static float maincolor[4];
		static float maincolordarker[4];
		static float maincolorhalf[4];
		static float maincolortintedquartered[4];
		static float white[4];
		static float grey1[4];
		static float grey2[4];
		static float grey3[4];
		static float lightgrey[4];
		static float black[4];

		static float get_text_width(const char* text, float scale);
	};
}