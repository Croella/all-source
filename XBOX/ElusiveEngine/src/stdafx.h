// stdafx.h : include file for standard system include files,
// or project specific include files that are used frequently, but
// are changed infrequently
//


#pragma once

#include <xtl.h>
#include <string>
#include <vector>
#include <memory>
#include <queue>
#include <unordered_map>
#include <cstdint>
#include <fstream>
#include <sstream>
#include <functional>

#include <d3d9.h>
#include <cmath>
#include <ctime>

#include <map>
#include <iostream>
#include <cassert>
#include <string.h>

#include <XexUtils.h>

#define EXPORTNUM(n)

#ifdef __cplusplus
extern "C" {
#endif
    NTSYSAPI
    EXPORTNUM(1)
    VOID
    NTAPI
    DbgPrint(
        IN        const char* s,
        ...
    );
}

#include "..\security\XOR.h"

#include <loader\component_interface.h>
#include <loader\component_loader.h>
#include <loader\loader.h>

#include <json.h>
#include <scheduler\scheduler.h>

#include <auth\auth.h>
#include <utils.h>

#include <anti\anti.h>
#include <memory.h>
#include <render\render.h>