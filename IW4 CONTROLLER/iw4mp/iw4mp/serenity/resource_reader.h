#pragma once

#include <map>

// Ported from simasce_carrera-iw4_controller's ResourceReader.h/.cpp --
// pure Win32 resource API, no engine RE involved. Serves an embedded
// BINARY resource (see resources.h/iw4mp.rc) through a stdio-FILE*-shaped
// interface (Read/Seek/Tell/GetSize). Used directly by
// runtime_materials.cpp to read embedded .iwi texture bytes into
// runtime-built D3D9 textures/materials -- no engine file-I/O redirect
// involved anymore (an earlier approach hooked the engine's own file
// functions to serve these; abandoned this session, see
// runtime_materials.cpp's own comment for why).
class ResourceReader
{
private:
	struct ResInfo_t
	{
		void* resource_pointer;
		size_t size;
	};

	static std::map<int, ResInfo_t> LoadedResources;
	static void* LoadResource(int res_id, size_t* outSize);

	unsigned char* ResourcePointer = nullptr;
	size_t Index = 0;
	size_t Size = 0;

public:
	// Set once at DLL load (post_startup) to this module's own HMODULE --
	// FindResourceA/LoadResource/LockResource all need it to look inside
	// THIS DLL's own resource section, not the host process's.
	static HMODULE CurrentModule;

	explicit ResourceReader(int res_id);
	~ResourceReader();

	size_t Read(void* buffer, size_t size);
	size_t GetSize() const;
	void Seek(long offset, int origin);
	long Tell() const;
};
