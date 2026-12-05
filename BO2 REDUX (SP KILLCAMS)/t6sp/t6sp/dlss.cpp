#include "pch.h"
#include "dlss_ipc.h"
#include "fsr2_d3d11.h"

#include <atomic>
#include <cfloat>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <d3dcompiler.h>

namespace dlss
{
    constexpr std::uintptr_t d3d_device_addr = 0x32E4604;
    constexpr std::uintptr_t d3d_context_addr = 0x32E4608;
    constexpr std::uintptr_t resolved_scene_image_addr = 0x375CA54;
    constexpr std::uintptr_t floatz_image_addr = 0x375CA68;
    constexpr std::uintptr_t setup_view_parms_addr = 0x412A00;
    constexpr std::uintptr_t setup_view_parms_call_addr = 0x413C08;
    constexpr std::uintptr_t build_projection_addr = 0x73C0A0;
    constexpr std::uintptr_t build_projection_call_addr = 0x412B43;
    constexpr std::uintptr_t dvar_get_float_addr = 0x746FF0;
    constexpr std::uintptr_t scale_viewport_read_call_addr = 0x46C24B;
    constexpr std::uintptr_t draw_view_addr = 0x425DC0;
    constexpr std::uintptr_t draw_view_call_addrs[] = { 0x4269FB, 0x43794F };
    constexpr std::uintptr_t resolve_scene_addr = 0x42F170;
    constexpr std::uintptr_t resolve_scene_call_addr = 0x45FA3B;
    constexpr std::uintptr_t cmd_add_command_addr = 0x6D17B0;
    constexpr std::uintptr_t cmd_find_command_addr = 0x6D1760;
    constexpr std::uintptr_t com_printf_addr = 0x6D7400;
    constexpr std::uintptr_t sys_get_value_addr = 0x6E9A60;
    constexpr int cmd_args_value_index = 4;
    constexpr int cmd_args_argc_offset = 33;
    constexpr int cmd_args_argv_offset = 41;
    constexpr int console_channel = 0;

    constexpr std::size_t view_matrix_offset = 0;
    constexpr std::size_t projection_matrix_offset = 64;
    constexpr std::size_t view_origin_offset = 256;
    constexpr std::size_t view_axis_offset = 272;
    constexpr std::size_t view_znear_offset = 312;
    constexpr int projection_jitter_x = 8;
    constexpr int projection_jitter_y = 9;

    constexpr DWORD input_acquire_timeout_ms = 100;
    constexpr DWORD output_acquire_timeout_ms = 250;
    constexpr ULONGLONG helper_ack_timeout_ms = 15000;
    constexpr ULONGLONG history_gap_reset_ms = 250;
    constexpr double camera_cut_distance = 512.0;
    constexpr float camera_far_plane = 100000.0f;
    constexpr float default_viewmodel_depth = 8.0f;
    constexpr float default_fsr2_sharpness = 0.5f;
    constexpr float meters_per_world_unit = 0.0254f;
    constexpr float fallback_frame_time_ms = 1000.0f / 60.0f;
    constexpr const wchar_t* helper_relative_path = L"\\dlss\\t6sp-dlss.exe";

    using setup_view_parms_fn = int(__cdecl*)(void* refdef, float* viewParms);
    using build_projection_fn = int(__cdecl*)(float tanHalfFovX, float tanHalfFovY, float zNear, float* projection);
    using dvar_get_float_fn = float(__cdecl*)(const dvar_t* dvar);
    using draw_view_fn = void(__cdecl*)(void* viewInfo);
    using resolve_scene_fn = int(__cdecl*)(void* source, void* state, void* image);
    using cmd_add_command_fn = void*(__cdecl*)(const char* name, void* func, void* nodeStorage);
    using cmd_find_command_fn = void*(__cdecl*)(const char* name);
    using com_printf_fn = void(__cdecl*)(int channel, const char* fmt, ...);
    using sys_get_value_fn = int*(__cdecl*)(int valueIndex);

    enum class state : int
    {
        off,
        waiting_helper,
        active,
        failed,
    };

    enum class upscaler : int
    {
        dlss,
        fsr2,
    };

    struct motion_constants
    {
        float clipToPrevClip[16];
        float renderSize[2];
        float invRenderSize[2];
        float sourceOffset[2];
        float nearZ;
        float viewmodelDepth;
        float farZ;
        float padding[3];
    };
    static_assert(sizeof(motion_constants) == 112, "motion_constants must match the HLSL cbuffer layout");

    struct shared_texture
    {
        ID3D11Texture2D* texture = nullptr;
        IDXGIKeyedMutex* mutex = nullptr;
        std::uint32_t handle = 0;
    };

    struct gpu_resources
    {
        ID3D11Device* device = nullptr;
        ID3D11ShaderResourceView* sceneView = nullptr;
        ID3D11Texture2D* sceneTexture = nullptr;
        UINT width = 0;
        UINT height = 0;
        DXGI_FORMAT sceneFormat = DXGI_FORMAT_UNKNOWN;
        shared_texture color;
        shared_texture motion;
        shared_texture depth;
        shared_texture output;
        ID3D11RenderTargetView* motionTarget = nullptr;
        ID3D11RenderTargetView* depthTarget = nullptr;
        ID3D11VertexShader* vertexShader = nullptr;
        ID3D11PixelShader* pixelShader = nullptr;
        ID3D11Buffer* constants = nullptr;
        ID3D11RasterizerState* rasterizer = nullptr;
        ID3D11DepthStencilState* depthStencil = nullptr;
        ID3D11BlendState* blend = nullptr;
    };

    struct saved_state
    {
        ID3D11InputLayout* inputLayout = nullptr;
        D3D11_PRIMITIVE_TOPOLOGY topology = D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED;
        ID3D11VertexShader* vertexShader = nullptr;
        ID3D11PixelShader* pixelShader = nullptr;
        ID3D11GeometryShader* geometryShader = nullptr;
        ID3D11Buffer* vertexConstants = nullptr;
        ID3D11Buffer* pixelConstants = nullptr;
        ID3D11ShaderResourceView* pixelResource = nullptr;
        ID3D11RasterizerState* rasterizer = nullptr;
        UINT viewportCount = 0;
        D3D11_VIEWPORT viewports[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE]{};
        ID3D11RenderTargetView* renderTargets[D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT]{};
        ID3D11DepthStencilView* depthStencilView = nullptr;
        ID3D11BlendState* blend = nullptr;
        float blendFactor[4]{};
        UINT sampleMask = 0;
        ID3D11DepthStencilState* depthStencil = nullptr;
        UINT stencilRef = 0;
    };

    struct matrix4
    {
        double m[16];
    };

    struct frame_inputs
    {
        matrix4 projection;
        matrix4 inverseProjection;
        matrix4 viewProj;
        matrix4 clipToPrevClip;
        matrix4 prevClipToClip;
        const float* origin;
        const float* axis;
        float jitter[2];
        float nearZ;
        float fovY;
        float aspect;
        float frameTimeMs;
        UINT renderWidth;
        UINT renderHeight;
        UINT offsetX;
        UINT offsetY;
        bool reset;
    };

    static const char* const s_motionShaderSource = R"(
cbuffer motion_constants : register(b0)
{
    row_major float4x4 clip_to_prev_clip;
    float2 render_size;
    float2 inv_render_size;
    float2 source_offset;
    float near_z;
    float viewmodel_depth;
    float far_z;
    float3 padding;
};

Texture2D<float> floatz_texture : register(t0);

float4 vs_main(uint id : SV_VertexID) : SV_Position
{
    float2 uv = float2((id << 1) & 2, id & 2);
    return float4(uv * float2(2.0, -2.0) + float2(-1.0, 1.0), 0.0, 1.0);
}

struct motion_output
{
    float2 motion : SV_Target0;
    float depth : SV_Target1;
};

motion_output ps_main(float4 position : SV_Position)
{
    int2 pixel = int2(position.xy);
    float view_z = floatz_texture.Load(int3(pixel + int2(source_offset), 0));
    view_z = view_z > 0.0 ? min(view_z, far_z) : far_z;

    float2 uv = (float2(pixel) + 0.5) * inv_render_size;
    float2 ndc = float2(uv.x * 2.0 - 1.0, 1.0 - uv.y * 2.0);
    float device_z = near_z / max(view_z, near_z);
    float4 prev_clip = mul(float4(ndc * view_z, device_z * view_z, view_z), clip_to_prev_clip);

    motion_output output;
    output.motion = float2(0.0, 0.0);
    if (view_z >= viewmodel_depth && prev_clip.w > 0.0001)
    {
        float2 prev_ndc = prev_clip.xy / prev_clip.w;
        float2 prev_uv = float2(prev_ndc.x * 0.5 + 0.5, 0.5 - prev_ndc.y * 0.5);
        output.motion = (prev_uv - uv) * render_size;
    }
    output.depth = device_z;
    return output;
}
)";

    static std::atomic<int> s_requestedMode{ dlss_ipc::mode_off };
    static std::atomic<int> s_requestedUpscaler{ static_cast<int>(upscaler::dlss) };
    static std::atomic<float> s_fsr2Sharpness{ default_fsr2_sharpness };
    static std::atomic<int> s_resetRequest{ 0 };
    static std::atomic<int> s_state{ static_cast<int>(state::off) };
    static std::atomic<const char*> s_failReason{ "" };
    static std::atomic<bool> s_jitterActive{ false };
    static std::atomic<float> s_activeScale{ 1.0f };
    static std::atomic<UINT> s_displayWidth{ 0 };
    static std::atomic<UINT> s_displayHeight{ 0 };
    static std::atomic<bool> s_flipJitter{ false };
    static std::atomic<float> s_viewmodelDepth{ default_viewmodel_depth };
    static std::atomic<DXGI_FORMAT> s_sceneFormat{ DXGI_FORMAT_UNKNOWN };
    static std::atomic<DXGI_FORMAT> s_floatzFormat{ DXGI_FORMAT_UNKNOWN };
    static std::atomic<UINT> s_renderWidth{ 0 };
    static std::atomic<UINT> s_renderHeight{ 0 };
    static std::atomic<dlss_ipc::shared_block*> s_shared{ nullptr };
    static std::atomic<HANDLE> s_configEvent{ nullptr };

    static HANDLE s_mapping = nullptr;
    static HANDLE s_helperProcess = nullptr;

    static bool s_jitterThisView = false;
    static std::uint32_t s_jitterFrame = 0;

    static gpu_resources s_gpu;
    static pD3DCompile s_compile = nullptr;
    static int s_configuredMode = dlss_ipc::mode_off;
    static int s_configuredUpscaler = static_cast<int>(upscaler::dlss);
    static FfxFsr2Context s_fsr2Context{};
    static bool s_fsr2Created = false;
    static int s_seenResetRequest = 0;
    static std::int32_t s_configGeneration = 0;
    static ULONGLONG s_configSentTick = 0;
    static bool s_awaitingAck = false;
    static bool s_mainView = false;
    static bool s_upscaled = false;
    static void* s_viewInfo = nullptr;
    static const ID3D11ShaderResourceView* s_checkedFloatzView = nullptr;
    static float s_viewScale = 1.0f;
    static matrix4 s_prevViewProj{};
    static double s_prevOrigin[3]{};
    static bool s_prevValid = false;
    static UINT s_prevRenderWidth = 0;
    static UINT s_prevRenderHeight = 0;
    static ULONGLONG s_lastEvaluateTick = 0;
    static LONGLONG s_lastEvaluateCounter = 0;
    static LONGLONG s_counterFrequency = 0;
    static std::uint32_t s_frameIndex = 0;

    static utils::hook::call_hook s_setupViewParmsHook;
    static utils::hook::call_hook s_buildProjectionHook;
    static utils::hook::call_hook s_scaleViewportHook;
    static utils::hook::call_hook s_drawViewHooks[2];
    static utils::hook::call_hook s_resolveSceneHook;
    static std::uint8_t s_commandNode[32]{};
    static std::uint8_t s_fsr2CommandNode[32]{};

    static void print(const char* fmt, ...)
    {
        char text[512]{};
        va_list args;
        va_start(args, fmt);
        vsnprintf(text, sizeof(text), fmt, args);
        va_end(args);

        reinterpret_cast<com_printf_fn>(com_printf_addr)(console_channel, "%s", text);
        diag_log("%s", text);
    }

    template <typename T>
    static void release(T*& object)
    {
        if (object)
        {
            object->Release();
            object = nullptr;
        }
    }

    static void release_shared(shared_texture& shared)
    {
        release(shared.mutex);
        release(shared.texture);
        shared.handle = 0;
    }

    static void destroy_fsr2()
    {
        if (!s_fsr2Created)
            return;
        ffxFsr2ContextDestroy(&s_fsr2Context);
        s_fsr2Created = false;
    }

    static void release_frame_textures()
    {
        destroy_fsr2();
        release(s_gpu.depthTarget);
        release(s_gpu.motionTarget);
        release_shared(s_gpu.output);
        release_shared(s_gpu.depth);
        release_shared(s_gpu.motion);
        release_shared(s_gpu.color);
    }

    static void release_gpu()
    {
        release_frame_textures();
        release(s_gpu.blend);
        release(s_gpu.depthStencil);
        release(s_gpu.rasterizer);
        release(s_gpu.constants);
        release(s_gpu.pixelShader);
        release(s_gpu.vertexShader);
        release(s_gpu.sceneTexture);
        release(s_gpu.sceneView);
        release(s_gpu.device);
        s_gpu.width = 0;
        s_gpu.height = 0;
        s_gpu.sceneFormat = DXGI_FORMAT_UNKNOWN;
    }

    static const float* view_floats(const void* viewInfo, std::size_t offset)
    {
        return reinterpret_cast<const float*>(static_cast<const std::uint8_t*>(viewInfo) + offset);
    }

    static ID3D11ShaderResourceView* image_view(std::uintptr_t imageSlotAddr)
    {
        const void* const image = *reinterpret_cast<void* const*>(imageSlotAddr);
        return image ? *static_cast<ID3D11ShaderResourceView* const*>(image) : nullptr;
    }

    static matrix4 to_matrix(const float* source)
    {
        matrix4 result{};
        for (int i = 0; i < 16; ++i)
            result.m[i] = source[i];
        return result;
    }

    static matrix4 identity()
    {
        matrix4 result{};
        result.m[0] = result.m[5] = result.m[10] = result.m[15] = 1.0;
        return result;
    }

    static matrix4 multiply(const matrix4& a, const matrix4& b)
    {
        matrix4 result{};
        for (int row = 0; row < 4; ++row)
        {
            for (int column = 0; column < 4; ++column)
            {
                double sum = 0.0;
                for (int k = 0; k < 4; ++k)
                    sum += a.m[row * 4 + k] * b.m[k * 4 + column];
                result.m[row * 4 + column] = sum;
            }
        }
        return result;
    }

    static bool invert(const matrix4& source, matrix4& result)
    {
        const double* const m = source.m;
        double inv[16];

        inv[0] = m[5] * m[10] * m[15] - m[5] * m[11] * m[14] - m[9] * m[6] * m[15] + m[9] * m[7] * m[14] + m[13] * m[6] * m[11] - m[13] * m[7] * m[10];
        inv[4] = -m[4] * m[10] * m[15] + m[4] * m[11] * m[14] + m[8] * m[6] * m[15] - m[8] * m[7] * m[14] - m[12] * m[6] * m[11] + m[12] * m[7] * m[10];
        inv[8] = m[4] * m[9] * m[15] - m[4] * m[11] * m[13] - m[8] * m[5] * m[15] + m[8] * m[7] * m[13] + m[12] * m[5] * m[11] - m[12] * m[7] * m[9];
        inv[12] = -m[4] * m[9] * m[14] + m[4] * m[10] * m[13] + m[8] * m[5] * m[14] - m[8] * m[6] * m[13] - m[12] * m[5] * m[10] + m[12] * m[6] * m[9];
        inv[1] = -m[1] * m[10] * m[15] + m[1] * m[11] * m[14] + m[9] * m[2] * m[15] - m[9] * m[3] * m[14] - m[13] * m[2] * m[11] + m[13] * m[3] * m[10];
        inv[5] = m[0] * m[10] * m[15] - m[0] * m[11] * m[14] - m[8] * m[2] * m[15] + m[8] * m[3] * m[14] + m[12] * m[2] * m[11] - m[12] * m[3] * m[10];
        inv[9] = -m[0] * m[9] * m[15] + m[0] * m[11] * m[13] + m[8] * m[1] * m[15] - m[8] * m[3] * m[13] - m[12] * m[1] * m[11] + m[12] * m[3] * m[9];
        inv[13] = m[0] * m[9] * m[14] - m[0] * m[10] * m[13] - m[8] * m[1] * m[14] + m[8] * m[2] * m[13] + m[12] * m[1] * m[10] - m[12] * m[2] * m[9];
        inv[2] = m[1] * m[6] * m[15] - m[1] * m[7] * m[14] - m[5] * m[2] * m[15] + m[5] * m[3] * m[14] + m[13] * m[2] * m[7] - m[13] * m[3] * m[6];
        inv[6] = -m[0] * m[6] * m[15] + m[0] * m[7] * m[14] + m[4] * m[2] * m[15] - m[4] * m[3] * m[14] - m[12] * m[2] * m[7] + m[12] * m[3] * m[6];
        inv[10] = m[0] * m[5] * m[15] - m[0] * m[7] * m[13] - m[4] * m[1] * m[15] + m[4] * m[3] * m[13] + m[12] * m[1] * m[7] - m[12] * m[3] * m[5];
        inv[14] = -m[0] * m[5] * m[14] + m[0] * m[6] * m[13] + m[4] * m[1] * m[14] - m[4] * m[2] * m[13] - m[12] * m[1] * m[6] + m[12] * m[2] * m[5];
        inv[3] = -m[1] * m[6] * m[11] + m[1] * m[7] * m[10] + m[5] * m[2] * m[11] - m[5] * m[3] * m[10] - m[9] * m[2] * m[7] + m[9] * m[3] * m[6];
        inv[7] = m[0] * m[6] * m[11] - m[0] * m[7] * m[10] - m[4] * m[2] * m[11] + m[4] * m[3] * m[10] + m[8] * m[2] * m[7] - m[8] * m[3] * m[6];
        inv[11] = -m[0] * m[5] * m[11] + m[0] * m[7] * m[9] + m[4] * m[1] * m[11] - m[4] * m[3] * m[9] - m[8] * m[1] * m[7] + m[8] * m[3] * m[5];
        inv[15] = m[0] * m[5] * m[10] - m[0] * m[6] * m[9] - m[4] * m[1] * m[10] + m[4] * m[2] * m[9] + m[8] * m[1] * m[6] - m[8] * m[2] * m[5];

        const double determinant = m[0] * inv[0] + m[1] * inv[4] + m[2] * inv[8] + m[3] * inv[12];
        if (!(std::fabs(determinant) > 1e-30))
            return false;

        const double scale = 1.0 / determinant;
        for (int i = 0; i < 16; ++i)
            result.m[i] = inv[i] * scale;
        return true;
    }

    static void store(const matrix4& source, float* destination)
    {
        for (int i = 0; i < 16; ++i)
            destination[i] = static_cast<float>(source.m[i]);
    }

    static float halton(std::uint32_t index, std::uint32_t base)
    {
        float result = 0.0f;
        float fraction = 1.0f;
        while (index > 0)
        {
            fraction /= static_cast<float>(base);
            result += fraction * static_cast<float>(index % base);
            index /= base;
        }
        return result;
    }

    static int engine_scaled_extent(UINT extent, float scale)
    {
        const int scaled = static_cast<int>(static_cast<float>(extent) * scale);
        return scaled <= 1 ? 1 : scaled;
    }

    static int engine_scaled_offset(UINT extent, float scale)
    {
        return static_cast<int>(static_cast<float>(extent) * (1.0f - scale) * 0.5f);
    }

    static DXGI_FORMAT shareable_color_format(DXGI_FORMAT format, bool& hdr)
    {
        switch (format)
        {
        case DXGI_FORMAT_R8G8B8A8_TYPELESS:
        case DXGI_FORMAT_R8G8B8A8_UNORM:
        case DXGI_FORMAT_R8G8B8A8_UNORM_SRGB:
            hdr = false;
            return DXGI_FORMAT_R8G8B8A8_UNORM;
        case DXGI_FORMAT_B8G8R8A8_TYPELESS:
        case DXGI_FORMAT_B8G8R8A8_UNORM:
        case DXGI_FORMAT_B8G8R8A8_UNORM_SRGB:
            hdr = false;
            return DXGI_FORMAT_B8G8R8A8_UNORM;
        case DXGI_FORMAT_R10G10B10A2_TYPELESS:
        case DXGI_FORMAT_R10G10B10A2_UNORM:
            hdr = false;
            return DXGI_FORMAT_R10G10B10A2_UNORM;
        case DXGI_FORMAT_R11G11B10_FLOAT:
            hdr = true;
            return DXGI_FORMAT_R11G11B10_FLOAT;
        case DXGI_FORMAT_R16G16B16A16_TYPELESS:
        case DXGI_FORMAT_R16G16B16A16_FLOAT:
            hdr = true;
            return DXGI_FORMAT_R16G16B16A16_FLOAT;
        default:
            hdr = false;
            return DXGI_FORMAT_UNKNOWN;
        }
    }

    static const char* helper_status_reason(std::int32_t status)
    {
        switch (status)
        {
        case dlss_ipc::status_streamline_init_failed:
            return "Streamline failed to initialize (see dlss\\sl.log)";
        case dlss_ipc::status_adapter_not_found:
            return "helper could not find the game's GPU";
        case dlss_ipc::status_device_failed:
            return "helper could not create a D3D11 device";
        case dlss_ipc::status_dlss_unsupported:
            return "DLSS is not supported on this GPU (requires an NVIDIA RTX card)";
        case dlss_ipc::status_open_resource_failed:
            return "helper could not open the shared textures";
        case dlss_ipc::status_optimal_settings_failed:
            return "DLSS rejected the display size or mode";
        case dlss_ipc::status_bad_config:
            return "helper rejected the configuration";
        default:
            return "helper rejected the configuration (see dlss status)";
        }
    }

    static const char* upscaler_name(int which)
    {
        return which == static_cast<int>(upscaler::fsr2) ? "fsr2" : "dlss";
    }

    static void fail(const char* reason)
    {
        s_jitterActive.store(false, std::memory_order_release);
        s_activeScale.store(1.0f, std::memory_order_release);
        s_awaitingAck = false;
        s_prevValid = false;
        s_failReason.store(reason, std::memory_order_release);
        s_state.store(static_cast<int>(state::failed), std::memory_order_release);
        diag_log("%s: disabled: %s\n", upscaler_name(s_configuredUpscaler), reason);
    }

    static void deactivate()
    {
        s_jitterActive.store(false, std::memory_order_release);
        s_activeScale.store(1.0f, std::memory_order_release);
        s_prevValid = false;
    }

    static bool create_shared_texture(ID3D11Device* device, UINT width, UINT height, DXGI_FORMAT format, UINT bindFlags, bool crossProcess, shared_texture& shared)
    {
        D3D11_TEXTURE2D_DESC desc{};
        desc.Width = width;
        desc.Height = height;
        desc.MipLevels = 1;
        desc.ArraySize = 1;
        desc.Format = format;
        desc.SampleDesc.Count = 1;
        desc.Usage = D3D11_USAGE_DEFAULT;
        desc.BindFlags = bindFlags;
        desc.MiscFlags = crossProcess ? D3D11_RESOURCE_MISC_SHARED_KEYEDMUTEX : 0u;

        if (FAILED(device->CreateTexture2D(&desc, nullptr, &shared.texture)))
            return false;
        if (!crossProcess)
            return true;
        if (FAILED(shared.texture->QueryInterface(__uuidof(IDXGIKeyedMutex), reinterpret_cast<void**>(&shared.mutex))))
            return false;

        IDXGIResource* resource = nullptr;
        if (FAILED(shared.texture->QueryInterface(__uuidof(IDXGIResource), reinterpret_cast<void**>(&resource))))
            return false;

        HANDLE handle = nullptr;
        const HRESULT hr = resource->GetSharedHandle(&handle);
        resource->Release();
        if (FAILED(hr) || !handle)
            return false;

        shared.handle = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(handle));
        return true;
    }

    static bool compile_shader(const char* entry, const char* target, ID3DBlob*& blob)
    {
        if (!s_compile)
        {
            const HMODULE compiler = LoadLibraryW(L"d3dcompiler_47.dll");
            if (!compiler)
                return false;
            s_compile = reinterpret_cast<pD3DCompile>(GetProcAddress(compiler, "D3DCompile"));
            if (!s_compile)
                return false;
        }

        ID3DBlob* errors = nullptr;
        const HRESULT hr = s_compile(s_motionShaderSource, std::strlen(s_motionShaderSource), "t6sp_dlss_motion", nullptr, nullptr,
            entry, target, D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &blob, &errors);
        if (errors)
        {
            diag_log("dlss: %s compile output: %s\n", entry, static_cast<const char*>(errors->GetBufferPointer()));
            errors->Release();
        }
        return SUCCEEDED(hr) && blob;
    }

    static bool create_pipeline(ID3D11Device* device)
    {
        ID3DBlob* vertexBlob = nullptr;
        ID3DBlob* pixelBlob = nullptr;
        bool ok = compile_shader("vs_main", "vs_5_0", vertexBlob) && compile_shader("ps_main", "ps_5_0", pixelBlob);
        ok = ok && SUCCEEDED(device->CreateVertexShader(vertexBlob->GetBufferPointer(), vertexBlob->GetBufferSize(), nullptr, &s_gpu.vertexShader));
        ok = ok && SUCCEEDED(device->CreatePixelShader(pixelBlob->GetBufferPointer(), pixelBlob->GetBufferSize(), nullptr, &s_gpu.pixelShader));
        release(vertexBlob);
        release(pixelBlob);
        if (!ok)
            return false;

        D3D11_BUFFER_DESC constantsDesc{};
        constantsDesc.ByteWidth = sizeof(motion_constants);
        constantsDesc.Usage = D3D11_USAGE_DEFAULT;
        constantsDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
        if (FAILED(device->CreateBuffer(&constantsDesc, nullptr, &s_gpu.constants)))
            return false;

        D3D11_RASTERIZER_DESC rasterizerDesc{};
        rasterizerDesc.FillMode = D3D11_FILL_SOLID;
        rasterizerDesc.CullMode = D3D11_CULL_NONE;
        rasterizerDesc.DepthClipEnable = TRUE;
        if (FAILED(device->CreateRasterizerState(&rasterizerDesc, &s_gpu.rasterizer)))
            return false;

        D3D11_DEPTH_STENCIL_DESC depthDesc{};
        depthDesc.DepthEnable = FALSE;
        depthDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
        depthDesc.DepthFunc = D3D11_COMPARISON_ALWAYS;
        if (FAILED(device->CreateDepthStencilState(&depthDesc, &s_gpu.depthStencil)))
            return false;

        D3D11_BLEND_DESC blendDesc{};
        blendDesc.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
        blendDesc.RenderTarget[1].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
        blendDesc.IndependentBlendEnable = TRUE;
        return SUCCEEDED(device->CreateBlendState(&blendDesc, &s_gpu.blend));
    }

    static bool query_adapter_luid(ID3D11Device* device, LUID& luid)
    {
        IDXGIDevice* dxgiDevice = nullptr;
        if (FAILED(device->QueryInterface(__uuidof(IDXGIDevice), reinterpret_cast<void**>(&dxgiDevice))))
            return false;

        IDXGIAdapter* adapter = nullptr;
        const HRESULT hr = dxgiDevice->GetAdapter(&adapter);
        dxgiDevice->Release();
        if (FAILED(hr))
            return false;

        DXGI_ADAPTER_DESC desc{};
        const HRESULT descHr = adapter->GetDesc(&desc);
        adapter->Release();
        if (FAILED(descHr))
            return false;

        luid = desc.AdapterLuid;
        return true;
    }

    static bool track_scene(ID3D11Device* device, ID3D11ShaderResourceView* sceneView)
    {
        if (s_gpu.device == device && s_gpu.sceneView == sceneView)
            return true;

        release_gpu();
        s_configuredMode = dlss_ipc::mode_off;
        s_awaitingAck = false;
        deactivate();

        ID3D11Resource* resource = nullptr;
        sceneView->GetResource(&resource);
        if (!resource)
            return false;

        ID3D11Texture2D* texture = nullptr;
        const HRESULT hr = resource->QueryInterface(__uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&texture));
        resource->Release();
        if (FAILED(hr))
            return false;

        D3D11_TEXTURE2D_DESC desc{};
        texture->GetDesc(&desc);

        device->AddRef();
        sceneView->AddRef();
        s_gpu.device = device;
        s_gpu.sceneView = sceneView;
        s_gpu.sceneTexture = texture;
        s_gpu.width = desc.Width;
        s_gpu.height = desc.Height;
        s_gpu.sceneFormat = desc.Format;
        s_sceneFormat.store(desc.Format, std::memory_order_relaxed);
        s_displayWidth.store(desc.Width, std::memory_order_release);
        s_displayHeight.store(desc.Height, std::memory_order_release);
        return true;
    }

    static bool create_frame_textures(DXGI_FORMAT colorFormat, bool crossProcess)
    {
        ID3D11Device* const device = s_gpu.device;
        if (!s_gpu.vertexShader && !create_pipeline(device))
        {
            fail("could not build the motion vector pass");
            return false;
        }

        const UINT width = s_gpu.width;
        const UINT height = s_gpu.height;
        const bool created =
            create_shared_texture(device, width, height, colorFormat, D3D11_BIND_SHADER_RESOURCE, crossProcess, s_gpu.color) &&
            create_shared_texture(device, width, height, DXGI_FORMAT_R16G16_FLOAT, D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET, crossProcess, s_gpu.motion) &&
            create_shared_texture(device, width, height, DXGI_FORMAT_R32_FLOAT, D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET, crossProcess, s_gpu.depth) &&
            create_shared_texture(device, width, height, colorFormat, D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_UNORDERED_ACCESS, crossProcess, s_gpu.output) &&
            SUCCEEDED(device->CreateRenderTargetView(s_gpu.motion.texture, nullptr, &s_gpu.motionTarget)) &&
            SUCCEEDED(device->CreateRenderTargetView(s_gpu.depth.texture, nullptr, &s_gpu.depthTarget));
        if (!created)
        {
            fail(crossProcess ? "could not create shared textures" : "could not create upscaler textures");
            return false;
        }
        return true;
    }

    static float fsr2_upscale_ratio(int mode)
    {
        switch (mode)
        {
        case dlss_ipc::mode_quality: return ffxFsr2GetUpscaleRatioFromQualityMode(FFX_FSR2_QUALITY_MODE_QUALITY);
        case dlss_ipc::mode_balanced: return ffxFsr2GetUpscaleRatioFromQualityMode(FFX_FSR2_QUALITY_MODE_BALANCED);
        case dlss_ipc::mode_performance: return ffxFsr2GetUpscaleRatioFromQualityMode(FFX_FSR2_QUALITY_MODE_PERFORMANCE);
        case dlss_ipc::mode_ultra_performance: return ffxFsr2GetUpscaleRatioFromQualityMode(FFX_FSR2_QUALITY_MODE_ULTRA_PERFORMANCE);
        default: return 1.0f;
        }
    }

    static bool configure_fsr2(int mode)
    {
        release_frame_textures();
        s_configuredMode = mode;
        s_configuredUpscaler = static_cast<int>(upscaler::fsr2);
        s_awaitingAck = false;

        ID3D11Device* const device = s_gpu.device;
        if (const char* const reason = fsr2_d3d11::check_device(device))
        {
            fail(reason);
            return false;
        }

        bool hdr = false;
        const DXGI_FORMAT colorFormat = shareable_color_format(s_gpu.sceneFormat, hdr);
        if (colorFormat == DXGI_FORMAT_UNKNOWN || hdr)
        {
            fail("FSR 2 needs an 8-bit or 10-bit scene color format");
            return false;
        }

        if (!create_frame_textures(colorFormat, false))
            return false;

        FfxFsr2ContextDescription description{};
        description.flags = FFX_FSR2_ENABLE_DEPTH_INVERTED | FFX_FSR2_ENABLE_DEPTH_INFINITE | FFX_FSR2_ENABLE_AUTO_EXPOSURE;
        description.maxRenderSize = { s_gpu.width, s_gpu.height };
        description.displaySize = { s_gpu.width, s_gpu.height };
        description.callbacks = fsr2_d3d11::create_interface();
        description.device = device;
        const FfxErrorCode result = ffxFsr2ContextCreate(&s_fsr2Context, &description);
        if (result != FFX_OK)
        {
            ffxFsr2ContextDestroy(&s_fsr2Context);
            diag_log("fsr2: context creation returned 0x%08X\n", static_cast<unsigned>(result));
            fail("could not create the FSR 2 context");
            return false;
        }
        s_fsr2Created = true;

        const float ratio = fsr2_upscale_ratio(mode);
        const UINT renderWidth = (std::max)(1u, static_cast<UINT>(static_cast<float>(s_gpu.width) / ratio));
        const float scale = (std::min)(1.0f, (static_cast<float>(renderWidth) + 0.25f) / static_cast<float>(s_gpu.width));
        s_activeScale.store(scale, std::memory_order_release);
        s_jitterActive.store(true, std::memory_order_release);
        s_state.store(static_cast<int>(state::active), std::memory_order_release);
        diag_log("fsr2: active, render %dx%d -> %ux%u\n", engine_scaled_extent(s_gpu.width, scale), engine_scaled_extent(s_gpu.height, scale),
            s_gpu.width, s_gpu.height);
        return true;
    }

    static bool send_config(int mode)
    {
        dlss_ipc::shared_block* const shared = s_shared.load(std::memory_order_acquire);
        if (!shared)
            return false;

        release_frame_textures();
        s_configuredUpscaler = static_cast<int>(upscaler::dlss);

        bool hdr = false;
        const DXGI_FORMAT colorFormat = shareable_color_format(s_gpu.sceneFormat, hdr);
        if (colorFormat == DXGI_FORMAT_UNKNOWN)
        {
            fail("unsupported scene color format");
            return false;
        }

        if (!create_frame_textures(colorFormat, true))
            return false;

        ID3D11Device* const device = s_gpu.device;
        const UINT width = s_gpu.width;
        const UINT height = s_gpu.height;
        LUID luid{};
        if (!query_adapter_luid(device, luid))
        {
            fail("could not query the game's adapter");
            return false;
        }

        shared->adapterLuidLow = luid.LowPart;
        shared->adapterLuidHigh = luid.HighPart;
        shared->mode = static_cast<std::uint32_t>(mode);
        shared->displayWidth = width;
        shared->displayHeight = height;
        shared->colorFormat = static_cast<std::uint32_t>(colorFormat);
        shared->colorIsHdr = hdr ? 1u : 0u;
        shared->colorHandle = s_gpu.color.handle;
        shared->motionHandle = s_gpu.motion.handle;
        shared->depthHandle = s_gpu.depth.handle;
        shared->outputHandle = s_gpu.output.handle;
        s_configGeneration = InterlockedIncrement(reinterpret_cast<volatile LONG*>(&shared->configGeneration));

        if (const HANDLE configEvent = s_configEvent.load(std::memory_order_acquire))
            SetEvent(configEvent);

        s_configuredMode = mode;
        s_awaitingAck = true;
        s_configSentTick = GetTickCount64();
        s_state.store(static_cast<int>(state::waiting_helper), std::memory_order_release);
        return true;
    }

    static void poll_config()
    {
        const int resetRequest = s_resetRequest.load(std::memory_order_acquire);
        if (resetRequest != s_seenResetRequest)
        {
            s_seenResetRequest = resetRequest;
            release_gpu();
            s_configuredMode = dlss_ipc::mode_off;
            s_awaitingAck = false;
            deactivate();
            s_state.store(static_cast<int>(state::off), std::memory_order_release);
        }

        if (s_state.load(std::memory_order_acquire) == static_cast<int>(state::failed))
            return;

        const int desired = s_requestedMode.load(std::memory_order_acquire);
        const int desiredUpscaler = s_requestedUpscaler.load(std::memory_order_acquire);
        const bool switchingUpscaler = s_configuredMode != dlss_ipc::mode_off && s_configuredUpscaler != desiredUpscaler;
        if (desired == dlss_ipc::mode_off || switchingUpscaler)
        {
            if (s_configuredMode != dlss_ipc::mode_off || s_awaitingAck)
            {
                deactivate();
                release_gpu();
                dlss_ipc::shared_block* const shared = s_shared.load(std::memory_order_acquire);
                if (shared && s_configuredUpscaler == static_cast<int>(upscaler::dlss))
                {
                    shared->mode = dlss_ipc::mode_off;
                    s_configGeneration = InterlockedIncrement(reinterpret_cast<volatile LONG*>(&shared->configGeneration));
                    if (const HANDLE configEvent = s_configEvent.load(std::memory_order_acquire))
                        SetEvent(configEvent);
                }
                s_configuredMode = dlss_ipc::mode_off;
                s_awaitingAck = false;
                s_state.store(static_cast<int>(state::off), std::memory_order_release);
            }
            return;
        }

        ID3D11Device* const device = *reinterpret_cast<ID3D11Device* const*>(d3d_device_addr);
        ID3D11ShaderResourceView* const sceneView = image_view(resolved_scene_image_addr);
        if (!device || !sceneView)
            return;

        if (!track_scene(device, sceneView))
        {
            fail("could not read the resolved scene texture");
            return;
        }

        if (s_configuredMode != desired)
        {
            deactivate();
            if (desiredUpscaler == static_cast<int>(upscaler::fsr2))
                configure_fsr2(desired);
            else
                send_config(desired);
            return;
        }

        if (!s_awaitingAck)
            return;

        dlss_ipc::shared_block* const shared = s_shared.load(std::memory_order_acquire);
        if (shared->ackGeneration != s_configGeneration)
        {
            if (GetTickCount64() - s_configSentTick > helper_ack_timeout_ms)
                fail("helper did not respond");
            return;
        }

        s_awaitingAck = false;
        if (shared->helperStatus != dlss_ipc::status_ok || shared->renderWidth == 0 || shared->renderHeight == 0)
        {
            fail(helper_status_reason(shared->helperStatus));
            return;
        }

        const float scale = (std::min)(1.0f, (static_cast<float>(shared->renderWidth) + 0.25f) / static_cast<float>(s_gpu.width));
        s_activeScale.store(scale, std::memory_order_release);
        s_jitterActive.store(true, std::memory_order_release);
        s_state.store(static_cast<int>(state::active), std::memory_order_release);
        diag_log("dlss: active, render %ux%u -> %ux%u\n", shared->renderWidth, shared->renderHeight, s_gpu.width, s_gpu.height);
    }

    static void save_state(ID3D11DeviceContext* context, saved_state& saved)
    {
        context->IAGetInputLayout(&saved.inputLayout);
        context->IAGetPrimitiveTopology(&saved.topology);
        context->VSGetShader(&saved.vertexShader, nullptr, nullptr);
        context->PSGetShader(&saved.pixelShader, nullptr, nullptr);
        context->GSGetShader(&saved.geometryShader, nullptr, nullptr);
        context->VSGetConstantBuffers(0, 1, &saved.vertexConstants);
        context->PSGetConstantBuffers(0, 1, &saved.pixelConstants);
        context->PSGetShaderResources(0, 1, &saved.pixelResource);
        context->RSGetState(&saved.rasterizer);
        saved.viewportCount = 0;
        context->RSGetViewports(&saved.viewportCount, nullptr);
        saved.viewportCount = (std::min)(saved.viewportCount, static_cast<UINT>(D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE));
        if (saved.viewportCount > 0)
            context->RSGetViewports(&saved.viewportCount, saved.viewports);
        context->OMGetRenderTargets(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT, saved.renderTargets, &saved.depthStencilView);
        context->OMGetBlendState(&saved.blend, saved.blendFactor, &saved.sampleMask);
        context->OMGetDepthStencilState(&saved.depthStencil, &saved.stencilRef);
    }

    static void restore_state(ID3D11DeviceContext* context, saved_state& saved)
    {
        context->IASetInputLayout(saved.inputLayout);
        context->IASetPrimitiveTopology(saved.topology);
        context->VSSetShader(saved.vertexShader, nullptr, 0);
        context->PSSetShader(saved.pixelShader, nullptr, 0);
        context->GSSetShader(saved.geometryShader, nullptr, 0);
        context->VSSetConstantBuffers(0, 1, &saved.vertexConstants);
        context->PSSetConstantBuffers(0, 1, &saved.pixelConstants);
        context->PSSetShaderResources(0, 1, &saved.pixelResource);
        context->RSSetState(saved.rasterizer);
        context->RSSetViewports(saved.viewportCount, saved.viewports);
        context->OMSetRenderTargets(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT, saved.renderTargets, saved.depthStencilView);
        context->OMSetBlendState(saved.blend, saved.blendFactor, saved.sampleMask);
        context->OMSetDepthStencilState(saved.depthStencil, saved.stencilRef);

        release(saved.inputLayout);
        release(saved.vertexShader);
        release(saved.pixelShader);
        release(saved.geometryShader);
        release(saved.vertexConstants);
        release(saved.pixelConstants);
        release(saved.pixelResource);
        release(saved.rasterizer);
        for (ID3D11RenderTargetView*& target : saved.renderTargets)
            release(target);
        release(saved.depthStencilView);
        release(saved.blend);
        release(saved.depthStencil);
    }

    static void draw_motion_pass(ID3D11DeviceContext* context, ID3D11ShaderResourceView* floatzView, const motion_constants& constants, UINT renderWidth, UINT renderHeight)
    {
        saved_state saved;
        save_state(context, saved);

        context->UpdateSubresource(s_gpu.constants, 0, nullptr, &constants, 0, 0);

        ID3D11RenderTargetView* const targets[2] = { s_gpu.motionTarget, s_gpu.depthTarget };
        context->OMSetRenderTargets(2, targets, nullptr);
        context->OMSetBlendState(s_gpu.blend, nullptr, 0xFFFFFFFF);
        context->OMSetDepthStencilState(s_gpu.depthStencil, 0);

        D3D11_VIEWPORT viewport{};
        viewport.Width = static_cast<float>(renderWidth);
        viewport.Height = static_cast<float>(renderHeight);
        viewport.MaxDepth = 1.0f;
        context->RSSetViewports(1, &viewport);
        context->RSSetState(s_gpu.rasterizer);

        context->IASetInputLayout(nullptr);
        context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        context->VSSetShader(s_gpu.vertexShader, nullptr, 0);
        context->GSSetShader(nullptr, nullptr, 0);
        context->PSSetShader(s_gpu.pixelShader, nullptr, 0);
        context->PSSetConstantBuffers(0, 1, &s_gpu.constants);
        context->PSSetShaderResources(0, 1, &floatzView);
        context->Draw(3, 0);

        ID3D11ShaderResourceView* const nullView = nullptr;
        context->PSSetShaderResources(0, 1, &nullView);
        restore_state(context, saved);
    }

    static bool acquire_inputs()
    {
        if (s_gpu.color.mutex->AcquireSync(dlss_ipc::frame_key_game, input_acquire_timeout_ms) != S_OK)
            return false;
        if (s_gpu.motion.mutex->AcquireSync(dlss_ipc::frame_key_game, input_acquire_timeout_ms) != S_OK)
        {
            s_gpu.color.mutex->ReleaseSync(dlss_ipc::frame_key_game);
            return false;
        }
        if (s_gpu.depth.mutex->AcquireSync(dlss_ipc::frame_key_game, input_acquire_timeout_ms) != S_OK)
        {
            s_gpu.motion.mutex->ReleaseSync(dlss_ipc::frame_key_game);
            s_gpu.color.mutex->ReleaseSync(dlss_ipc::frame_key_game);
            return false;
        }
        return true;
    }

    static void release_inputs(std::uint32_t key)
    {
        s_gpu.depth.mutex->ReleaseSync(key);
        s_gpu.motion.mutex->ReleaseSync(key);
        s_gpu.color.mutex->ReleaseSync(key);
    }

    static bool prepare_frame(void* viewInfo, ID3D11ShaderResourceView* floatzView, frame_inputs& frame)
    {
        if (floatzView != s_checkedFloatzView)
        {
            D3D11_SHADER_RESOURCE_VIEW_DESC floatzDesc{};
            floatzView->GetDesc(&floatzDesc);
            s_floatzFormat.store(floatzDesc.Format, std::memory_order_relaxed);
            diag_log("dlss: floatz view format %d dimension %d, scene format %d\n", static_cast<int>(floatzDesc.Format),
                static_cast<int>(floatzDesc.ViewDimension), static_cast<int>(s_gpu.sceneFormat));
            if (floatzDesc.ViewDimension != D3D11_SRV_DIMENSION_TEXTURE2D)
            {
                fail("floatz is multisampled; turn anti-aliasing off");
                return false;
            }
            s_checkedFloatzView = floatzView;
        }

        frame.renderWidth = static_cast<UINT>(engine_scaled_extent(s_gpu.width, s_viewScale));
        frame.renderHeight = static_cast<UINT>(engine_scaled_extent(s_gpu.height, s_viewScale));
        frame.offsetX = s_viewScale < 1.0f ? static_cast<UINT>(engine_scaled_offset(s_gpu.width, s_viewScale)) : 0;
        frame.offsetY = s_viewScale < 1.0f ? static_cast<UINT>(engine_scaled_offset(s_gpu.height, s_viewScale)) : 0;
        if (frame.offsetX + frame.renderWidth > s_gpu.width || frame.offsetY + frame.renderHeight > s_gpu.height)
        {
            fail("render rectangle outside the scene texture");
            return false;
        }

        const float* const jitteredProjection = view_floats(viewInfo, projection_matrix_offset);
        frame.projection = to_matrix(jitteredProjection);
        frame.projection.m[projection_jitter_x] = 0.0;
        frame.projection.m[projection_jitter_y] = 0.0;
        frame.viewProj = multiply(to_matrix(view_floats(viewInfo, view_matrix_offset)), frame.projection);

        matrix4 inverseViewProj{};
        if (!invert(frame.viewProj, inverseViewProj) || !invert(frame.projection, frame.inverseProjection))
        {
            fail("view matrices are not invertible");
            return false;
        }

        frame.origin = view_floats(viewInfo, view_origin_offset);
        frame.axis = view_floats(viewInfo, view_axis_offset);

        frame.reset = !s_prevValid || frame.renderWidth != s_prevRenderWidth || frame.renderHeight != s_prevRenderHeight ||
            GetTickCount64() - s_lastEvaluateTick > history_gap_reset_ms;
        if (!frame.reset)
        {
            const double dx = frame.origin[0] - s_prevOrigin[0];
            const double dy = frame.origin[1] - s_prevOrigin[1];
            const double dz = frame.origin[2] - s_prevOrigin[2];
            frame.reset = dx * dx + dy * dy + dz * dz > camera_cut_distance * camera_cut_distance;
        }

        frame.clipToPrevClip = identity();
        frame.prevClipToClip = identity();
        if (!frame.reset)
        {
            matrix4 inversePrevViewProj{};
            frame.clipToPrevClip = multiply(inverseViewProj, s_prevViewProj);
            if (invert(s_prevViewProj, inversePrevViewProj))
                frame.prevClipToClip = multiply(inversePrevViewProj, frame.viewProj);
            else
                frame.reset = true;
        }

        const float jitterSign = s_flipJitter.load(std::memory_order_relaxed) ? -1.0f : 1.0f;
        frame.jitter[0] = jitterSign * jitteredProjection[projection_jitter_x] * static_cast<float>(frame.renderWidth) * 0.5f;
        frame.jitter[1] = jitterSign * -jitteredProjection[projection_jitter_y] * static_cast<float>(frame.renderHeight) * 0.5f;
        frame.nearZ = *view_floats(viewInfo, view_znear_offset);
        frame.fovY = 2.0f * std::atan(1.0f / jitteredProjection[5]);
        frame.aspect = jitteredProjection[5] / jitteredProjection[0];

        LARGE_INTEGER counter{};
        QueryPerformanceCounter(&counter);
        if (s_counterFrequency == 0)
        {
            LARGE_INTEGER frequency{};
            QueryPerformanceFrequency(&frequency);
            s_counterFrequency = frequency.QuadPart;
        }
        frame.frameTimeMs = s_prevValid && s_lastEvaluateCounter != 0 && s_counterFrequency > 0
            ? static_cast<float>(static_cast<double>(counter.QuadPart - s_lastEvaluateCounter) * 1000.0 / static_cast<double>(s_counterFrequency))
            : fallback_frame_time_ms;
        s_lastEvaluateCounter = counter.QuadPart;
        return true;
    }

    static void build_motion_constants(const frame_inputs& frame, motion_constants& constants)
    {
        store(frame.clipToPrevClip, constants.clipToPrevClip);
        constants.renderSize[0] = static_cast<float>(frame.renderWidth);
        constants.renderSize[1] = static_cast<float>(frame.renderHeight);
        constants.invRenderSize[0] = 1.0f / constants.renderSize[0];
        constants.invRenderSize[1] = 1.0f / constants.renderSize[1];
        constants.sourceOffset[0] = static_cast<float>(frame.offsetX);
        constants.sourceOffset[1] = static_cast<float>(frame.offsetY);
        constants.nearZ = frame.nearZ;
        constants.viewmodelDepth = s_viewmodelDepth.load(std::memory_order_relaxed);
        constants.farZ = camera_far_plane;
    }

    static void copy_scene_rect(ID3D11DeviceContext* context, const frame_inputs& frame)
    {
        const D3D11_BOX sourceBox{ frame.offsetX, frame.offsetY, 0, frame.offsetX + frame.renderWidth, frame.offsetY + frame.renderHeight, 1 };
        context->CopySubresourceRegion(s_gpu.color.texture, 0, 0, 0, 0, s_gpu.sceneTexture, 0, &sourceBox);
    }

    static bool submit_dlss(ID3D11DeviceContext* context, ID3D11ShaderResourceView* floatzView, const frame_inputs& frame, const motion_constants& constants)
    {
        dlss_ipc::shared_block* const shared = s_shared.load(std::memory_order_acquire);
        if (!shared || !s_gpu.output.mutex)
        {
            fail("renderer state unavailable");
            return false;
        }

        dlss_ipc::frame_constants& target = shared->frame;
        store(frame.projection, target.viewToClip);
        store(frame.inverseProjection, target.clipToView);
        store(frame.clipToPrevClip, target.clipToPrevClip);
        store(frame.prevClipToClip, target.prevClipToClip);
        target.jitterOffset[0] = frame.jitter[0];
        target.jitterOffset[1] = frame.jitter[1];
        target.mvecScale[0] = 1.0f / static_cast<float>(frame.renderWidth);
        target.mvecScale[1] = 1.0f / static_cast<float>(frame.renderHeight);
        for (int i = 0; i < 3; ++i)
        {
            target.cameraPos[i] = frame.origin[i];
            target.cameraFwd[i] = frame.axis[i];
            target.cameraRight[i] = -frame.axis[3 + i];
            target.cameraUp[i] = frame.axis[6 + i];
        }
        target.cameraNear = frame.nearZ;
        target.cameraFar = camera_far_plane;
        target.cameraFov = frame.fovY;
        target.cameraAspect = frame.aspect;
        target.renderWidth = frame.renderWidth;
        target.renderHeight = frame.renderHeight;
        target.reset = frame.reset ? 1u : 0u;
        target.frameIndex = s_frameIndex++;

        if (!acquire_inputs())
        {
            fail("timed out waiting for the helper to release inputs");
            return false;
        }

        copy_scene_rect(context, frame);
        draw_motion_pass(context, floatzView, constants, frame.renderWidth, frame.renderHeight);
        release_inputs(dlss_ipc::frame_key_helper);
        context->Flush();

        if (s_gpu.output.mutex->AcquireSync(dlss_ipc::frame_key_helper, output_acquire_timeout_ms) != S_OK)
        {
            fail("timed out waiting for the helper output");
            return false;
        }
        if (shared->helperStatus != dlss_ipc::status_ok)
        {
            s_gpu.output.mutex->ReleaseSync(dlss_ipc::frame_key_game);
            fail("helper failed to evaluate DLSS (see dlss status)");
            return false;
        }

        context->CopySubresourceRegion(s_gpu.sceneTexture, 0, 0, 0, 0, s_gpu.output.texture, 0, nullptr);
        s_gpu.output.mutex->ReleaseSync(dlss_ipc::frame_key_game);
        return true;
    }

    static bool submit_fsr2(ID3D11DeviceContext* context, ID3D11ShaderResourceView* floatzView, const frame_inputs& frame, const motion_constants& constants)
    {
        if (!s_fsr2Created)
        {
            fail("FSR 2 context unavailable");
            return false;
        }

        copy_scene_rect(context, frame);
        draw_motion_pass(context, floatzView, constants, frame.renderWidth, frame.renderHeight);

        const float sharpness = s_fsr2Sharpness.load(std::memory_order_relaxed);
        FfxFsr2DispatchDescription dispatch{};
        dispatch.commandList = context;
        dispatch.color = fsr2_d3d11::make_resource(s_gpu.color.texture);
        dispatch.depth = fsr2_d3d11::make_resource(s_gpu.depth.texture);
        dispatch.motionVectors = fsr2_d3d11::make_resource(s_gpu.motion.texture);
        dispatch.output = fsr2_d3d11::make_resource(s_gpu.output.texture);
        dispatch.jitterOffset = { frame.jitter[0], frame.jitter[1] };
        dispatch.motionVectorScale = { 1.0f, 1.0f };
        dispatch.renderSize = { frame.renderWidth, frame.renderHeight };
        dispatch.enableSharpening = sharpness > 0.0f;
        dispatch.sharpness = sharpness;
        dispatch.frameTimeDelta = frame.frameTimeMs;
        dispatch.preExposure = 1.0f;
        dispatch.reset = frame.reset;
        dispatch.cameraNear = FLT_MAX;
        dispatch.cameraFar = frame.nearZ;
        dispatch.cameraFovAngleVertical = frame.fovY;
        dispatch.viewSpaceToMetersFactor = meters_per_world_unit;

        FfxErrorCode result = ffxFsr2ContextDispatch(&s_fsr2Context, &dispatch);
        if (result == FFX_OK)
            result = fsr2_d3d11::take_error();
        if (result != FFX_OK)
        {
            diag_log("fsr2: dispatch returned 0x%08X\n", static_cast<unsigned>(result));
            fail("FSR 2 dispatch failed");
            return false;
        }

        context->CopySubresourceRegion(s_gpu.sceneTexture, 0, 0, 0, 0, s_gpu.output.texture, 0, nullptr);
        return true;
    }

    static bool evaluate(void* viewInfo)
    {
        ID3D11DeviceContext* const context = *reinterpret_cast<ID3D11DeviceContext* const*>(d3d_context_addr);
        ID3D11ShaderResourceView* const floatzView = image_view(floatz_image_addr);
        if (!context || !floatzView || !s_gpu.color.texture)
        {
            fail("renderer state unavailable");
            return false;
        }

        frame_inputs frame{};
        if (!prepare_frame(viewInfo, floatzView, frame))
            return false;

        motion_constants constants{};
        build_motion_constants(frame, constants);

        const bool submitted = s_configuredUpscaler == static_cast<int>(upscaler::fsr2)
            ? submit_fsr2(context, floatzView, frame, constants)
            : submit_dlss(context, floatzView, frame, constants);
        if (!submitted)
            return false;

        s_prevViewProj = frame.viewProj;
        s_prevOrigin[0] = frame.origin[0];
        s_prevOrigin[1] = frame.origin[1];
        s_prevOrigin[2] = frame.origin[2];
        s_prevValid = true;
        s_prevRenderWidth = frame.renderWidth;
        s_prevRenderHeight = frame.renderHeight;
        s_lastEvaluateTick = GetTickCount64();
        s_renderWidth.store(frame.renderWidth, std::memory_order_relaxed);
        s_renderHeight.store(frame.renderHeight, std::memory_order_relaxed);
        return true;
    }

    static int __cdecl setup_view_parms_hook(void* refdef, float* viewParms)
    {
        s_jitterThisView = s_jitterActive.load(std::memory_order_acquire);
        const int result = reinterpret_cast<setup_view_parms_fn>(setup_view_parms_addr)(refdef, viewParms);
        s_jitterThisView = false;
        return result;
    }

    static int __cdecl build_projection_hook(float tanHalfFovX, float tanHalfFovY, float zNear, float* projection)
    {
        const int result = reinterpret_cast<build_projection_fn>(build_projection_addr)(tanHalfFovX, tanHalfFovY, zNear, projection);
        if (!s_jitterThisView)
            return result;

        const UINT displayWidth = s_displayWidth.load(std::memory_order_acquire);
        const UINT displayHeight = s_displayHeight.load(std::memory_order_acquire);
        if (displayWidth == 0 || displayHeight == 0)
            return result;

        const float scale = s_activeScale.load(std::memory_order_acquire);
        const float renderWidth = static_cast<float>(engine_scaled_extent(displayWidth, scale));
        const float renderHeight = static_cast<float>(engine_scaled_extent(displayHeight, scale));
        const std::uint32_t phases = (std::max)(8u, static_cast<std::uint32_t>(std::ceil(8.0f / (scale * scale))));
        const std::uint32_t index = (s_jitterFrame++ % phases) + 1;
        const float jitterX = halton(index, 2) - 0.5f;
        const float jitterY = halton(index, 3) - 0.5f;

        projection[projection_jitter_x] += 2.0f * jitterX / renderWidth;
        projection[projection_jitter_y] -= 2.0f * jitterY / renderHeight;
        return result;
    }

    static float __cdecl scale_viewport_hook(const dvar_t* dvar)
    {
        if (s_mainView)
            return s_upscaled ? 1.0f : s_viewScale;
        return reinterpret_cast<dvar_get_float_fn>(dvar_get_float_addr)(dvar);
    }

    static void __cdecl draw_view_hook(void* viewInfo)
    {
        poll_config();

        s_mainView = viewInfo && s_jitterActive.load(std::memory_order_acquire) &&
            view_floats(viewInfo, projection_matrix_offset)[projection_jitter_y] != 0.0f;
        s_viewScale = s_mainView ? s_activeScale.load(std::memory_order_acquire) : 1.0f;
        s_viewInfo = s_mainView ? viewInfo : nullptr;
        s_upscaled = false;

        reinterpret_cast<draw_view_fn>(draw_view_addr)(viewInfo);

        s_mainView = false;
        s_upscaled = false;
        s_viewInfo = nullptr;
    }

    static int __cdecl resolve_scene_hook(void* source, void* cmdState, void* image)
    {
        const int result = reinterpret_cast<resolve_scene_fn>(resolve_scene_addr)(source, cmdState, image);
        if (s_mainView && !s_upscaled && s_viewInfo && s_state.load(std::memory_order_acquire) == static_cast<int>(state::active))
            s_upscaled = evaluate(s_viewInfo);
        return result;
    }

    static std::wstring module_directory()
    {
        HMODULE self = nullptr;
        if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCWSTR>(&module_directory), &self))
            return {};

        wchar_t path[MAX_PATH]{};
        const DWORD length = GetModuleFileNameW(self, path, MAX_PATH);
        if (length == 0 || length >= MAX_PATH)
            return {};

        std::wstring directory(path, length);
        const std::size_t separator = directory.find_last_of(L"\\/");
        return separator == std::wstring::npos ? std::wstring() : directory.substr(0, separator);
    }

    static bool ensure_shared_block()
    {
        if (s_shared.load(std::memory_order_acquire))
            return true;

        const std::wstring suffix = std::to_wstring(GetCurrentProcessId());
        s_mapping = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, sizeof(dlss_ipc::shared_block),
            (std::wstring(dlss_ipc::mapping_prefix) + suffix).c_str());
        if (!s_mapping)
            return false;

        auto* const shared = static_cast<dlss_ipc::shared_block*>(MapViewOfFile(s_mapping, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(dlss_ipc::shared_block)));
        const HANDLE configEvent = CreateEventW(nullptr, FALSE, FALSE, (std::wstring(dlss_ipc::config_event_prefix) + suffix).c_str());
        if (!shared || !configEvent)
        {
            if (shared)
                UnmapViewOfFile(shared);
            if (configEvent)
                CloseHandle(configEvent);
            CloseHandle(s_mapping);
            s_mapping = nullptr;
            return false;
        }

        std::memset(shared, 0, sizeof(*shared));
        shared->magic = dlss_ipc::magic;
        shared->version = dlss_ipc::version;
        shared->helperStatus = dlss_ipc::status_starting;
        s_configEvent.store(configEvent, std::memory_order_release);
        s_shared.store(shared, std::memory_order_release);
        return true;
    }

    static bool helper_running()
    {
        return s_helperProcess && WaitForSingleObject(s_helperProcess, 0) == WAIT_TIMEOUT;
    }

    static bool ensure_helper()
    {
        if (!ensure_shared_block())
        {
            print("dlss: could not create the shared memory block\n");
            return false;
        }

        if (helper_running())
            return true;

        if (s_helperProcess)
        {
            CloseHandle(s_helperProcess);
            s_helperProcess = nullptr;
        }

        const std::wstring directory = module_directory();
        const std::wstring path = directory + helper_relative_path;
        if (directory.empty() || GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES)
        {
            print("dlss: helper not found at %ls\n", path.c_str());
            return false;
        }

        dlss_ipc::shared_block* const shared = s_shared.load(std::memory_order_acquire);
        shared->helperStatus = dlss_ipc::status_starting;
        shared->ackGeneration = 0;

        std::wstring commandLine = L"\"" + path + L"\" " + std::to_wstring(GetCurrentProcessId());
        const std::wstring workingDirectory = path.substr(0, path.find_last_of(L"\\/"));
        STARTUPINFOW startup{};
        startup.cb = sizeof(startup);
        PROCESS_INFORMATION process{};
        if (!CreateProcessW(path.c_str(), commandLine.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr,
            workingDirectory.c_str(), &startup, &process))
        {
            print("dlss: could not start the helper (error %lu)\n", GetLastError());
            return false;
        }

        CloseHandle(process.hThread);
        s_helperProcess = process.hProcess;
        s_resetRequest.fetch_add(1, std::memory_order_acq_rel);
        return true;
    }

    static const char* mode_name(int which, int mode)
    {
        switch (mode)
        {
        case dlss_ipc::mode_dlaa: return which == static_cast<int>(upscaler::fsr2) ? "native" : "dlaa";
        case dlss_ipc::mode_quality: return "quality";
        case dlss_ipc::mode_balanced: return "balanced";
        case dlss_ipc::mode_performance: return "performance";
        case dlss_ipc::mode_ultra_performance: return "ultraperformance";
        default: return "off";
        }
    }

    static bool parse_mode(int which, const char* text, int& mode)
    {
        static const int modes[] =
        {
            dlss_ipc::mode_off,
            dlss_ipc::mode_dlaa,
            dlss_ipc::mode_quality,
            dlss_ipc::mode_balanced,
            dlss_ipc::mode_performance,
            dlss_ipc::mode_ultra_performance,
        };

        for (const int candidate : modes)
        {
            if (_stricmp(text, mode_name(which, candidate)) == 0)
            {
                mode = candidate;
                return true;
            }
        }
        return false;
    }

    static void print_status(const char* name)
    {
        static const char* const state_names[] = { "off", "waiting for helper", "active", "failed" };
        const int currentState = s_state.load(std::memory_order_acquire);
        const int requestedUpscaler = s_requestedUpscaler.load(std::memory_order_acquire);
        print("%s: requested %s %s, state %s%s%s\n", name, upscaler_name(requestedUpscaler),
            mode_name(requestedUpscaler, s_requestedMode.load(std::memory_order_acquire)),
            state_names[currentState], currentState == static_cast<int>(state::failed) ? ": " : "",
            currentState == static_cast<int>(state::failed) ? s_failReason.load(std::memory_order_acquire) : "");
        print("%s: display %ux%u, render %ux%u, scale %.3f, scene format %d, floatz format %d\n", name,
            s_displayWidth.load(), s_displayHeight.load(), s_renderWidth.load(), s_renderHeight.load(), s_activeScale.load(),
            static_cast<int>(s_sceneFormat.load()), static_cast<int>(s_floatzFormat.load()));
        print("%s: jitter %s, viewmodel depth %.2f, fsr2 sharpness %.2f, dlss helper %s (status %d)\n", name,
            s_flipJitter.load() ? "flipped" : "normal", s_viewmodelDepth.load(), s_fsr2Sharpness.load(),
            helper_running() ? "running" : "not running", s_shared.load() ? static_cast<int>(s_shared.load()->helperStatus) : 0);
    }

    static void upscaler_command(int which)
    {
        const int* const args = reinterpret_cast<sys_get_value_fn>(sys_get_value_addr)(cmd_args_value_index);
        const int argc = args[args[0] + cmd_args_argc_offset];
        const char* const* const argv = reinterpret_cast<const char* const*>(args[args[0] + cmd_args_argv_offset]);
        const char* const name = upscaler_name(which);
        const bool fsr2 = which == static_cast<int>(upscaler::fsr2);

        if (argc < 2 || !argv[1] || _stricmp(argv[1], "status") == 0)
        {
            print_status(name);
            if (fsr2)
                print("usage: fsr2 <off|native|quality|balanced|performance|ultraperformance|status|sharpness <0-1>|flipjitter|viewmodel <depth>>\n");
            else
                print("usage: dlss <off|dlaa|quality|balanced|performance|ultraperformance|status|flipjitter|viewmodel <depth>>\n");
            return;
        }

        if (_stricmp(argv[1], "flipjitter") == 0)
        {
            const bool flipped = !s_flipJitter.load();
            s_flipJitter.store(flipped);
            print("%s: jitter offset sign %s\n", name, flipped ? "flipped" : "normal");
            return;
        }

        if (_stricmp(argv[1], "viewmodel") == 0)
        {
            if (argc < 3 || !argv[2])
            {
                print("%s: viewmodel depth %.2f\n", name, s_viewmodelDepth.load());
                return;
            }
            const float depth = static_cast<float>(std::atof(argv[2]));
            s_viewmodelDepth.store(depth >= 0.0f ? depth : 0.0f);
            print("%s: viewmodel depth %.2f\n", name, s_viewmodelDepth.load());
            return;
        }

        if (fsr2 && _stricmp(argv[1], "sharpness") == 0)
        {
            if (argc >= 3 && argv[2])
            {
                const float sharpness = static_cast<float>(std::atof(argv[2]));
                s_fsr2Sharpness.store(sharpness < 0.0f ? 0.0f : (sharpness > 1.0f ? 1.0f : sharpness));
            }
            print("%s: sharpness %.2f\n", name, s_fsr2Sharpness.load());
            return;
        }

        int mode = dlss_ipc::mode_off;
        if (!parse_mode(which, argv[1], mode))
        {
            print("%s: unknown option '%s'\n", name, argv[1]);
            return;
        }

        if (mode != dlss_ipc::mode_off)
        {
            if (!fsr2 && !ensure_helper())
                return;
            Cbuf_AddText(0, "r_txaa 0\n");
        }
        if (s_state.load(std::memory_order_acquire) == static_cast<int>(state::failed))
            s_resetRequest.fetch_add(1, std::memory_order_acq_rel);

        s_requestedUpscaler.store(which, std::memory_order_release);
        s_requestedMode.store(mode, std::memory_order_release);
        print("%s: %s requested\n", name, mode_name(which, mode));
    }

    static void __cdecl dlss_command()
    {
        upscaler_command(static_cast<int>(upscaler::dlss));
    }

    static void __cdecl fsr2_command()
    {
        upscaler_command(static_cast<int>(upscaler::fsr2));
    }

    class component final : public component_interface
    {
    public:
        void post_startup() override
        {
            s_setupViewParmsHook.set(reinterpret_cast<void*>(setup_view_parms_call_addr), reinterpret_cast<void*>(&setup_view_parms_hook));
            s_buildProjectionHook.set(reinterpret_cast<void*>(build_projection_call_addr), reinterpret_cast<void*>(&build_projection_hook));
            s_scaleViewportHook.set(reinterpret_cast<void*>(scale_viewport_read_call_addr), reinterpret_cast<void*>(&scale_viewport_hook));
            for (std::size_t i = 0; i < std::size(draw_view_call_addrs); ++i)
                s_drawViewHooks[i].set(reinterpret_cast<void*>(draw_view_call_addrs[i]), reinterpret_cast<void*>(&draw_view_hook));
            s_resolveSceneHook.set(reinterpret_cast<void*>(resolve_scene_call_addr), reinterpret_cast<void*>(&resolve_scene_hook));

            scheduler::once([]()
            {
                const auto find = reinterpret_cast<cmd_find_command_fn>(cmd_find_command_addr);
                const auto add = reinterpret_cast<cmd_add_command_fn>(cmd_add_command_addr);
                if (!find("dlss"))
                    add("dlss", reinterpret_cast<void*>(&dlss_command), s_commandNode);
                if (!find("fsr2"))
                    add("fsr2", reinterpret_cast<void*>(&fsr2_command), s_fsr2CommandNode);
            }, scheduler::pipeline::main, 0ms);
        }

        void pre_shutdown() override
        {
            s_requestedMode.store(dlss_ipc::mode_off, std::memory_order_release);
            s_resolveSceneHook.restore();
            for (utils::hook::call_hook& hook : s_drawViewHooks)
                hook.restore();
            s_scaleViewportHook.restore();
            s_buildProjectionHook.restore();
            s_setupViewParmsHook.restore();

            if (dlss_ipc::shared_block* const shared = s_shared.load(std::memory_order_acquire))
            {
                InterlockedExchange(reinterpret_cast<volatile LONG*>(&shared->shutdown), 1);
                if (const HANDLE configEvent = s_configEvent.load(std::memory_order_acquire))
                    SetEvent(configEvent);
            }

            if (s_helperProcess)
            {
                CloseHandle(s_helperProcess);
                s_helperProcess = nullptr;
            }
        }
    };
}

REGISTER_COMPONENT(dlss::component)
