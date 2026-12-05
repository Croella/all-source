#pragma once

#include "ffx_fsr2.h"

namespace fsr2_d3d11
{
    const char* check_device(ID3D11Device* device);
    FfxFsr2Interface create_interface();
    FfxResource make_resource(ID3D11Texture2D* texture);
    FfxErrorCode take_error();
}
