#include <t6sp/sdk.hpp>

namespace
{
    int seconds_to_ms(float seconds)
    {
        return seconds > 0.0f ? static_cast<int>(seconds * 1000.0f) : 0;
    }

    void __cdecl killcam_start()
    {
        t6sp::killcam::start(seconds_to_ms(t6sp::get_float(0)));
    }

    void __cdecl killcam_stop()
    {
        t6sp::killcam::stop();
    }

    void __cdecl killcam_queue()
    {
        t6sp::killcam::queue();
    }

    void __cdecl killcam_pending()
    {
        t6sp::return_int(t6sp::killcam::pending() ? 1 : 0);
    }

    void __cdecl killcam_resume()
    {
        t6sp::return_int(t6sp::killcam::resume(seconds_to_ms(t6sp::get_float(0)), seconds_to_ms(t6sp::get_float(1))));
    }

    void __cdecl killcam_track(t6sp::entref self)
    {
        t6sp::killcam::track(self);
    }

    void __cdecl killcam_untrack(t6sp::entref self)
    {
        t6sp::killcam::untrack(self);
    }

    void __cdecl killcam_focus(t6sp::entref self)
    {
        t6sp::killcam::focus(self);
    }
}

bool t6sp::on_load()
{
    const bool registered = t6sp::add_function("killcam_start", &killcam_start, 1, 1)
        && t6sp::add_function("killcam_stop", &killcam_stop, 0, 0)
        && t6sp::add_function("killcam_queue", &killcam_queue, 0, 0)
        && t6sp::add_function("killcam_pending", &killcam_pending, 0, 0)
        && t6sp::add_function("killcam_resume", &killcam_resume, 2, 2)
        && t6sp::add_method("killcam_track", &killcam_track, 0, 0)
        && t6sp::add_method("killcam_untrack", &killcam_untrack, 0, 0)
        && t6sp::add_method("killcam_focus", &killcam_focus, 0, 0);

    t6sp::print(registered ? "[mod] loaded" : "[mod] failed to register killcam builtins");
    return registered;
}
