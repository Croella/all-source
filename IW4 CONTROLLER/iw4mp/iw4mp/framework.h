#pragma once

#define WIN32_LEAN_AND_MEAN             // Exclude rarely-used stuff from Windows headers
#define NOMINMAX                        // Don't let windows.h define min()/max() macros that clobber std::min/std::max
// Windows Header Files
#include <windows.h>
#include <xinput.h>
#pragma comment(lib, "xinput.lib")

#include <functional>
#include <array>
#include <string>
#include <cstdint>
#include <stdint.h>
#include <stdexcept>
#include <chrono>
#include <vector>
#include <thread>
#include <mutex>
#include <cassert>
#include <algorithm>
#include <cstdio>
#include <typeinfo>
#include <memory>
#include <limits>
#include <filesystem>
#include <fstream>
#include <cmath>
#include <cstring>
#include <winsock2.h>

#include <d3d9.h>
#pragma comment(lib, "d3d9.lib")

#include <detours.h>
#pragma comment(lib, "detours.lib")

using namespace std::literals;