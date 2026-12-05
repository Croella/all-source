#include <stdafx.h>

namespace component
{
	std::string auth::get_cpu_key()
	{
		uint64_t fuse4 = XexUtils::Hypervisor::Peek<uint64_t>(0x8000020000020000ULL + ((4 * 0x40) << 3));
		uint64_t fuse6 = XexUtils::Hypervisor::Peek<uint64_t>(0x8000020000020000ULL + ((6 * 0x40) << 3));
		char output[64];
		sprintf(output, XORSTR("%llX%llX"), fuse4, fuse6);
		return output;
	}
	
	std::string auth::get_auth_key()
	{
		std::ifstream file(XORSTR("hdd:\\elusive\\_key.txt"));
		if (!file.is_open())
			return "";

		std::string line;
		if (std::getline(file, line))
		{
			file.close();
			return line;
		}
		else
		{
			file.close();
			return "";
		}
	}

	std::string auth::generate_session_id()
	{
		uint64_t fuse4 = XexUtils::Hypervisor::Peek<uint64_t>(0x8000020000020000ULL + ((4 * 0x40) << 3));
		uint64_t fuse6 = XexUtils::Hypervisor::Peek<uint64_t>(0x8000020000020000ULL + ((6 * 0x40) << 3));
    
		DWORD timestamp = GetTickCount();
    
		DWORD hash1 = 0x811C9DC5;
		DWORD hash2 = 0x811C9DC5;
    
		for (int i = 0; i < 8; i++)
		{
			BYTE byte = (fuse4 >> (i * 8)) & 0xFF;
			hash1 ^= byte;
			hash1 *= 0x01000193;
		}
    
		for (int i = 0; i < 8; i++)
		{
			BYTE byte = (fuse6 >> (i * 8)) & 0xFF;
			hash2 ^= byte;
			hash2 *= 0x01000193;
		}
    
		hash1 ^= timestamp;
		hash2 ^= (timestamp >> 16);
    
		srand(timestamp ^ hash1 ^ hash2);
		DWORD random1 = ((rand() & 0xFFFF) << 16) | (rand() & 0xFFFF);
		DWORD random2 = ((rand() & 0xFFFF) << 16) | (rand() & 0xFFFF);
    
		char session_id[33];
		sprintf(session_id, XORSTR("%08X%08X%08X%08X"), hash1, hash2, random1, random2);
		session_id[32] = '\0';
    
		return std::string(session_id);
	}

	//void auth::heartbeat()
	//{
	//	DWORD currentTime = GetTickCount();
	//   
	//	// Heartbeat every 30 seconds
	//	if ((currentTime - _last_heartbeat) > 30000)
	//	{
	//		_last_heartbeat = currentTime;
	//		// TODO:
	//		////if (!VerifySession())
	//		////{
	//		////	// Session invalid - shut down menu
	//		////	_is_valid = false;
	//		////	XexUtils::Xam::XNotify("Lost Server Connection... Reboot your console!");
	//		////}
	//	}
	//}

	void auth::pre_start()
	{
        DbgPrint(XORSTR("[%s] Component starting...\n"), get_name());
#ifdef _DEBUG
		DbgPrint("[%s] CPU KEY: %s\n", get_name(), get_cpu_key());
#endif
        std::string auth_key = get_auth_key();
        if (!auth_key.empty())
        {
            DbgPrint(XORSTR("[%s] Auth key loaded: %s\n"), get_name(), auth_key.c_str());
        }
        else
        {
            DbgPrint(XORSTR("[%s] No auth key found\n"), get_name());

        }
	}

	//void auth::post_load()
	//{
		//if(strcmp(_session_id.c_str(), "")) // strcmp returns 1 if false
		//{
		//	strcpy((char*)_session_id.c_str(), ""); // invalidate session id
		//	_session_id = auth::generate_session_id(); // regenerate session id

		//	//
		//	// TODO: WRITE TO SERVER AND HEARTBEAT
		//	//
		//}
	//}

	bool component::auth::load_module_from_cfg()
	{
		// Read path from txt file
		FILE* f = fopen("hdd:\\elusive\\stealth.txt", "r");
		if (!f)
		{
			DbgPrint("[Loader] Failed to open stealth.txt\n");
			return NULL;
		}
    
		char path[256] = {0};
		if (!fgets(path, sizeof(path), f))
		{
			DbgPrint("[Loader] Failed to read stealth.txt\n");
			fclose(f);
			return NULL;
		}
		fclose(f);
    
		// Strip newline
		path[strcspn(path, "\r\n")] = '\0';
    
		// Load module
		HRESULT hModule = XexLoadImage(
			path,
			_XEX_LOADING_FLAG::XEX_LOADING_FLAG_DLL,
			0,
			NULL
		);
    
		if (!hModule)
		{
			DbgPrint("[Loader] Failed to load: %s\n", path);
			return false;
		}
    
		DbgPrint("[Loader] Loaded: %s\n", path);
		return true;
	}
}

REGISTER_COMPONENT(component::auth)