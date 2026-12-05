#pragma once
#include <cstdint>

namespace dlss_ipc
{
    constexpr std::uint32_t magic = 0x53534C44;
    constexpr std::uint32_t version = 1;
    constexpr const wchar_t* mapping_prefix = L"Local\\t6sp_dlss_";
    constexpr const wchar_t* config_event_prefix = L"Local\\t6sp_dlss_cfg_";
    constexpr std::uint32_t frame_key_game = 0;
    constexpr std::uint32_t frame_key_helper = 1;

    enum mode : std::uint32_t
    {
        mode_off = 0,
        mode_performance = 1,
        mode_balanced = 2,
        mode_quality = 3,
        mode_ultra_performance = 4,
        mode_dlaa = 6,
    };

    enum helper_status : std::int32_t
    {
        status_ok = 0,
        status_starting = 1,
        status_streamline_init_failed = -1,
        status_adapter_not_found = -2,
        status_device_failed = -3,
        status_dlss_unsupported = -4,
        status_open_resource_failed = -5,
        status_optimal_settings_failed = -6,
        status_evaluate_failed = -7,
        status_bad_config = -8,
    };

    struct frame_constants
    {
        float viewToClip[16];
        float clipToView[16];
        float clipToPrevClip[16];
        float prevClipToClip[16];
        float jitterOffset[2];
        float mvecScale[2];
        float cameraPos[3];
        float cameraUp[3];
        float cameraRight[3];
        float cameraFwd[3];
        float cameraNear;
        float cameraFar;
        float cameraFov;
        float cameraAspect;
        std::uint32_t renderWidth;
        std::uint32_t renderHeight;
        std::uint32_t reset;
        std::uint32_t frameIndex;
    };

    struct shared_block
    {
        std::uint32_t magic;
        std::uint32_t version;
        volatile std::int32_t shutdown;
        volatile std::int32_t configGeneration;
        std::uint32_t adapterLuidLow;
        std::int32_t adapterLuidHigh;
        std::uint32_t mode;
        std::uint32_t displayWidth;
        std::uint32_t displayHeight;
        std::uint32_t colorFormat;
        std::uint32_t colorIsHdr;
        std::uint32_t colorHandle;
        std::uint32_t motionHandle;
        std::uint32_t depthHandle;
        std::uint32_t outputHandle;
        volatile std::int32_t ackGeneration;
        volatile std::int32_t helperStatus;
        std::uint32_t renderWidth;
        std::uint32_t renderHeight;
        frame_constants frame;
    };

    static_assert(sizeof(frame_constants) == 352, "frame_constants layout must match across x86 and x64");
    static_assert(sizeof(shared_block) == 428, "shared_block layout must match across x86 and x64");
}
