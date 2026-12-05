#include <stdafx.h>
#include "t5.h"

#include "menu.h"
#include <memory.h>

namespace component 
{
	XexUtils::Detour* PMoveSingle = nullptr;
	void t5::pmove_single(pmove_t* pm)
	{
		if (pm->ps)
		{
			pm->tracemask &= ~CONTENTS_PLAYERCLIP;
			pm->tracemask |= CONTENTS_ITEMCLIP;
		}

		PMoveSingle->GetOriginal<decltype(&pmove_single)>()(pm);
	}

    void placeholder() {};

    XexUtils::Detour* R_EndFrame = nullptr;
    void t5::r_end_frame()
    {
        //float menu_height = 300.f;
        //float menu_width = 500.f;
        //float menu_x = float(menu::get_screen_width() / 2) - menu_width / 2.f;
        //float tab_size = menu_width / 4.f;
        //
        //auto font = menu::register_font("fonts/normalfont");
        //
        //float sizeHeight = (menu::max_scroll > menu::max_options) ? 184.f : 2.f + (menu::max_scroll * (font->pixelHeight * .65f));
        //
        //float y_state = (float)(menu::scroll - 1) / (float)((menu::max_scroll - 1));
        //
        //auto menu_text = "Elusive";

        //// main background elements
        //menu::render_shader(menu_x, 150.f, menu_width, (menu::max_scroll > menu::max_options) ? menu_height : 117.f + (menu::max_scroll * (font->pixelHeight * .65f)), game::render::grey1, "white");
        //menu::render_shader(menu_x, (menu::max_scroll > menu::max_options) ? 150.f + menu_height - 35.f : (267.f + (menu::max_scroll * (font->pixelHeight * .65f))) - 35, menu_width, 2, game::render::maincolor, "white");
        //menu::render_shader(menu_x, (menu::max_scroll > menu::max_options) ? 150.f + menu_height - 2.f : (267.f + (menu::max_scroll * (font->pixelHeight * .65f))) - 2, menu_width, 2, game::render::maincolor, "white");
        //menu::render_shader(menu_x, 150.f, menu_width, 2.f, game::render::maincolor, "white");
        //menu::render_shader(menu_x, 180.f, menu_width, 2.f, game::render::maincolor, "white");
        //menu::render_shader(menu_x, 220.f, menu_width, 2.f, game::render::maincolor, "white");

        //// scollerbar
        //menu::render_shader((menu_x)+(menu::current * tab_size), 180.f, tab_size, 40.f, game::render::maincolor, "white");
        //menu::render_shader((float(menu::get_screen_width() / 2) - 25.f) + 260.f, 226.f, 15.f, sizeHeight, game::render::grey2, "ui_scrollbar");
        //menu::render_shader(((float(menu::get_screen_width() / 2) - 25.f) + 260.f) + float(15 / 2) - 3.f, 229.f + (y_state * (sizeHeight - 20.f)), 6.f, 15.f, game::render::grey3, "ui_scrollbar");

        //// title and description
        //menu::render_text(menu_text, font, (menu_x) + 5.f, 175.f, .65f, 0.f, game::render::white, 0, game::render::maincolor);
        //menu::render_text(menu::description, font, float(menu::get_screen_width() / 2) - 245.f, (menu::max_scroll > menu::max_options) ? 445.f : 257.f + (menu::max_scroll * (font->pixelHeight * .65f)), .55f, .55f, game::render::white, 0, NULL);
        //
        //// tabs
        //menu::count = 0;
        //menu::render_text("Matchmaking", font, (menu_x - menu::get_text_width("Matchmaking", .55f, true)) + (tab_size / 2) + (menu::count++ * tab_size) - 5.f, 210.f, .55f, 0.f, (menu::current == menu::count) ? game::render::maincolordarker : game::render::white, 0, NULL);
        //menu::render_text("Game", font, (menu_x - menu::get_text_width("Game", .55f, true)) + (tab_size / 2) + (menu::count++ * tab_size), 210.f, .55f, 0.f, (menu::current == menu::count) ? game::render::maincolordarker : game::render::white, 0, NULL);
        //menu::render_text("Self", font, (menu_x - menu::get_text_width("Self", .55f, true)) + (tab_size / 2) + (menu::count++ * tab_size), 210.f, .55f, 0.f, (menu::current == menu::count) ? game::render::maincolordarker : game::render::white, 0, NULL);
        //menu::render_text("Players", font, (menu_x - menu::get_text_width("Players", .55f, true)) + (tab_size / 2) + (menu::count++ * tab_size), 210.f, .55f, 0.f, (menu::current == menu::count) ? game::render::maincolordarker : game::render::white, 0, NULL);

        //// main structure
        //menu::max_scroll = 0;
        //switch (menu::current)
        //{
        //case 0:
        //    menu::AddBoolean("Force Host", menu::force_host, "force yourself to host game lobbies.", placeholder);
        //    menu::AddBoolean("Disable DLC", menu::disable_dlc, "disable dlc for game lobbies.", placeholder);
        //    menu::AddString("Change Gamemode", menu::gamemode_options, menu::var_gamemode_options, "change gamemode to FFA/SND", placeholder);
        //    menu::AddInt("Team Difference", 1, 17, 1, menu::team_difference, "max team difference", placeholder);
        //    menu::AddInt("Maximum Players", 0, 17, 1, menu::max_players, "set maximunm players allowed public slots", placeholder);
        //    menu::AddInt("Minimum Players", 0, 17, 1, menu::min_players, "set minimum players allowed public slots", placeholder);
        //    break;
        //}

        common::memory::invoke<void>(0x8233E8D8, 0, "party_host 1;party_iamhost 1;party_connectToOthers 0;sv_MakeMeHost 1;onlinegame 1;party_matchedPlayerCount 0;onlinegameandhost 1;onlineunrankedgameandhost 1;party_minplayers 1;party_connecttimeout 1;cl_connecttimeout 1\n");

        //XInputGetState(0, &buttons);
        //menu::button_monitor();

        R_EndFrame->GetOriginal<decltype(&r_end_frame)>()();
    }

    struct checksum_t
    {
        int checksum;
        int programLength;
        int subtract;
    };

    checksum_t* checksums;
	XexUtils::Detour* Scr_LoadScript = nullptr;
    bool scr_load_script(int inst, const char* name)
    {
		bool result = Scr_LoadScript->GetOriginal<decltype(&scr_load_script)>()(inst, name);

        DbgPrint("[%s] '%s' found!", __FUNCTION__, name);
        if (!strcmp(name, "maps/mp/gametypes_clientids"))
        {
            checksums[inst].checksum = *(int32_t*)0x83EE93B8;
            checksums[inst].programLength = *(int32_t*)0x83C664E8;
            checksums[inst].subtract = *(const char*)0x83EE93CC - *(const char*)0x83EE93CC;
            DbgPrint("[%s] Checksum Stored!", __FUNCTION__);
        }

        return result;

    }

    XexUtils::Detour* Scr_GetChecksum = nullptr;
    void scr_get_checksum(checksum_t* checksum, int inst)
    {
        Scr_GetChecksum->GetOriginal<decltype(&scr_get_checksum)>()(checksum, inst);
        if (checksums[inst].checksum != 0)
        {
            *checksum = checksums[inst];
            memset(&checksums[inst], 0, sizeof(checksum_t));
        }
    }

    struct RawFile
    {
        const char* name;
        int len;
        const char* buffer;
    };

    union XAssetHeader
    {
        RawFile* rawfile;
    };
    
    // Get directory path from file path
    std::string get_directory_path(const std::string& file_path)
    {
        size_t pos = file_path.find_last_of("/\\");
        if (pos == std::string::npos)
        {
            return "";  // No directory component
        }
    
        return file_path.substr(0, pos);
    }
    
    // Check if file exists
    bool file_exists(const char* path)
    {
        DWORD attrs = GetFileAttributesA(path);
    
        // 0xFFFFFFFF means file/directory doesn't exist
        if (attrs == 0xFFFFFFFF)
            return false;
    
        // Make sure it's a file, not a directory
        return (attrs & FILE_ATTRIBUTE_DIRECTORY) == 0;
    }
    
    // Check if directory exists
    bool directory_exists(const char* path)
    {
        DWORD attrs = GetFileAttributesA(path);
    
        // 0xFFFFFFFF means doesn't exist
        if (attrs == 0xFFFFFFFF)
            return false;
    
        // Check if it's a directory
        return (attrs & FILE_ATTRIBUTE_DIRECTORY) != 0;
    }
    
    // Create single directory
    bool create_directory(const char* path)
    {
        // Try to create directory
        BOOL result = CreateDirectoryA(path, NULL);
    
        if (result)
            return true;
    
        // Check if it failed because it already exists
        DWORD error = GetLastError();
        return (error == ERROR_ALREADY_EXISTS);
    }
    
    // Create directories recursively
    bool create_directories_recursive(const std::string& path)
    {
        if (path.empty())
            return false;

        // Drive root (e.g. "Hdd:") - treat as existing
        if (path.back() == ':')
            return true;

        // Check if already exists
        if (directory_exists(path.c_str()))
            return true;

        // Find parent directory
        size_t pos = path.find_last_of("/\\");
    
        if (pos != std::string::npos)
        {
            // Get parent path
            std::string parent = path.substr(0, pos);
    
            // Recursively create parent
            if (!create_directories_recursive(parent))
                return false;
        }
    
        // Create this directory
        return create_directory(path.c_str());
    }
    
    // Write file with recursive directory creation (only if file doesn't exist)
    bool write_file(const std::string& file_path, RawFile* ptr)
    {
        XexUtils::Xam::MountHdd();

        if (!ptr || !ptr->buffer)
        {
            DbgPrint("Invalid RawFile pointer\n");
            return false;
        }
    
        // Check if file already exists
        if (file_exists(file_path.c_str()))
        {
            // DbgPrint("File already exists, skipping: %s\n", file_path.c_str());
            return false;  // Or return true if you want to consider this success
        }

        // Extract directory path
        std::string dir_path = get_directory_path(file_path);

        // Create directories if needed
        if (!dir_path.empty())
        {
            if (!create_directories_recursive(dir_path))
            {
                DbgPrint("Failed to create directories: %s\n", dir_path.c_str());
                return false;
            }
        }
    
        // Open file for writing
        std::ofstream file(file_path.c_str(), std::ios::binary | std::ios::ate);
        if (!file.is_open())
        {
            DbgPrint("Failed to open file for writing: %s\n", file_path.c_str());
            return false;
        }
    
        // Write buffer
        file.write(reinterpret_cast<const char*>(ptr->buffer), ptr->len);
    
        if (!file)
        {
            DbgPrint("Failed to write buffer to file\n");
            file.close();
            return false;
        }
    
        file.close();
    
        DbgPrint("File written successfully: %s (%u bytes)\n", file_path.c_str(), ptr->len);
        return true;
    }
    
    bool read_file(const std::string& file, std::string* data)
    {
        XexUtils::Xam::MountHdd();
        std::ifstream infile(file, std::ios::binary);
        if (!infile.is_open()) {
            DbgPrint("Failed to open the file: %s", file.data());
            return false;
        }
    
        infile.seekg(0, std::ios::end);
        std::streamsize size = infile.tellg();
        infile.seekg(0, std::ios::beg);
    
        data->resize(size);
    
        if (!infile.read(&(*data)[0], size)) {
            DbgPrint("Failed to read the file: %s", file.data());
            infile.close();
            return false;
        }
    
        infile.close();
        return true;
    }

    uint32_t extract(const std::string& buffer, int offset) {
        if (buffer.size() < offset)
        {
            XexUtils::Log::Print("Buffer is too short to contain a uint32_t value.\n");
            return 0;
        }

        uint32_t value;
        std::memcpy(&value, buffer.data(), sizeof(uint32_t) * offset);

        return value;
    }
#define DUMP_SCRIPTS 1
    XexUtils::Detour* DB_FindXAssetHeader = nullptr;
    RawFile* db_find_x_asset_header(int type, const char* name, bool errorIfMissing, int waitTime)
    {
        RawFile* result = DB_FindXAssetHeader->GetOriginal<decltype(&db_find_x_asset_header)>()(type, name, errorIfMissing, waitTime);

        std::string filename = name;
        if (type == 0x25)
        {
#ifdef DUMP_SCRIPTS
            std::string path = "hdd:\\Elusive\\dump\\" + filename;
            for (size_t i = 0; i < path.size(); i++)
                if (path[i] == '/') path[i] = '\\';
            write_file(path, result);
#endif
			if (filename == "maps/mp/gametypes/_clientids.gsc")
            {
                DbgPrint("Found '%s', overwriting...\n", filename.c_str());
                result->buffer = t5::gsc_data.data();
                result->len = *(int*)t5::gsc_data.data() + 4;
                return result;
            }
        }

        return result;
    }

	void t5::initiate()
	{
//        *(int64_t*)(0x823E2318) = 0x386000014E800020; // remove dvar protections
//
//#ifdef DUMP_SCRIPTS
//        *(int*)(0x8245D8EC) = 0x7F88E378; //Show Line Number On Script Errors
//        *(int*)(0x8245D8A8) = 0x60000000; //Show The Script Name The Error Occurred in
//        *(int*)(0x8245D8C4) = 0x60000000; //Show The Script Name The Error Occurred in
//#endif

		PMoveSingle = new XexUtils::Detour(0x82177BA0, &pmove_single);
		PMoveSingle->Install();

 /*       DB_FindXAssetHeader = new XexUtils::Detour(0x82286370, &db_find_x_asset_header);
        DB_FindXAssetHeader->Install();

        R_EndFrame = new XexUtils::Detour(0x82640350, &r_end_frame);
        R_EndFrame->Install();

        menu::weapon_options.push_back("hello world");

        menu::gamemode_options.push_back("SND");
        menu::gamemode_options.push_back("FFA");

        DbgPrint("%s called\n", __FUNCTION__);*/
	}

	void t5::uninitiate()
	{
		PMoveSingle->Remove();
		delete PMoveSingle;

  //      DB_FindXAssetHeader->Remove();
		//delete DB_FindXAssetHeader;

  //      R_EndFrame->Remove();
  //      delete R_EndFrame;

		//DbgPrint("%s called\n", __FUNCTION__);
	}
}
