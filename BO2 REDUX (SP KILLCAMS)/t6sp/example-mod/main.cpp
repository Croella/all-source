#include <string>

#include <t6sp/sdk.hpp>

namespace
{
    void __cdecl example_add()
    {
        if (t6sp::arg_type(0) == t6sp::value_type::float_ || t6sp::arg_type(1) == t6sp::value_type::float_)
            t6sp::return_float(t6sp::get_float(0) + t6sp::get_float(1));
        else
            t6sp::return_int(t6sp::get_int(0) + t6sp::get_int(1));
    }

	void __cdecl example_greet()
	{
		if (t6sp::arg_count() == 0)
			t6sp::return_string("Hello, world!");
		else
            t6sp::return_string((std::string("Hello, ") + t6sp::scr::get_string(0) + "!").c_str());
	}

    void __cdecl example_scale()
    {
        float value[3];
        t6sp::scr::get_vector(0, value);
        const float scale = t6sp::scr::get_float(1);
        const float scaled[3] = { value[0] * scale, value[1] * scale, value[2] * scale };
        t6sp::scr::add_vector(scaled);
    }

    void __cdecl example_info()
    {
        t6sp::scr::make_array();
        t6sp::scr::add_string("t6sp");
        t6sp::scr::add_array_string_indexed("name");
        t6sp::scr::add_int(t6sp::api()->version);
        t6sp::scr::add_array_string_indexed("sdk_version");
        t6sp::scr::add_bool(true);
        t6sp::scr::add_array();
    }
}

bool t6sp::on_load()
{
    const bool registered = t6sp::add_function("example_add", &example_add, 2, 2)
        && t6sp::add_function("example_greet", &example_greet, 0, 1)
        && t6sp::add_function("example_scale", &example_scale, 2, 2)
        && t6sp::add_function("example_info", &example_info, 0, 0);

    t6sp::print(registered ? "[example-mod] loaded" : "[example-mod] failed to register builtins");
    return registered;
}
