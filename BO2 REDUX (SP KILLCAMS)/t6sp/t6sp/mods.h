#pragma once

#include <string>
#include <vector>

namespace mods
{
    struct mod_info
    {
        std::string name;
        std::string version;
        std::string description;
        std::string changelog;
    };

    mod_info get_mod_info(const std::string& folder);
    const std::string& active_mod_name();
    const std::string& active_mod_root();
    std::vector<std::string> list_mods();
    bool level_zone_available();
    const char* level_zone_name();
    std::string launcher_path();
    bool restart_game();
}
