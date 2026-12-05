#pragma once

#define WIN32_LEAN_AND_MEAN             // Exclude rarely-used stuff from Windows headers
// Windows Header Files
#include <windows.h>
#include <unordered_map>
#include <iostream>
#include <fstream>
#include <filesystem>
#include <array>
#include <cstring>
#include <string>
#include <vector>

#include <shellapi.h>
#include <shlobj.h>

#include <d3d11.h>
#include <unordered_set>

#pragma comment(lib, "detours.lib")
#include "detour.h"
