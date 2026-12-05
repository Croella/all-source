#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d11.h>
#include <dxgi.h>

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include <sl.h>
#include <sl_consts.h>
#include <sl_dlss.h>

#include "../t6sp/dlss_ipc.h"

#pragma comment(lib, "sl.interposer.lib")

static_assert(dlss_ipc::mode_off == static_cast<std::uint32_t>(sl::DLSSMode::eOff), "mode mismatch");
static_assert(dlss_ipc::mode_performance == static_cast<std::uint32_t>(sl::DLSSMode::eMaxPerformance), "mode mismatch");
static_assert(dlss_ipc::mode_balanced == static_cast<std::uint32_t>(sl::DLSSMode::eBalanced), "mode mismatch");
static_assert(dlss_ipc::mode_quality == static_cast<std::uint32_t>(sl::DLSSMode::eMaxQuality), "mode mismatch");
static_assert(dlss_ipc::mode_ultra_performance == static_cast<std::uint32_t>(sl::DLSSMode::eUltraPerformance), "mode mismatch");
static_assert(dlss_ipc::mode_dlaa == static_cast<std::uint32_t>(sl::DLSSMode::eDLAA), "mode mismatch");

namespace
{
    constexpr DWORD idle_wait_ms = 500;
    constexpr DWORD frame_wait_ms = 50;
    constexpr DWORD secondary_acquire_ms = 100;
    constexpr const char* project_id = "6f2c1d8e-4b7a-4e39-9a51-3c8d2f7b1e64";
    constexpr const wchar_t* window_class_name = L"t6sp_dlss_helper";

    struct opened_texture
    {
        ID3D11Texture2D* texture = nullptr;
        IDXGIKeyedMutex* mutex = nullptr;
    };

    struct helper_state
    {
        dlss_ipc::shared_block* shared = nullptr;
        HANDLE parent = nullptr;
        HANDLE configEvent = nullptr;
        std::wstring directory;
        FILE* log = nullptr;

        bool streamlineReady = false;
        HWND window = nullptr;
        ID3D11Device* device = nullptr;
        ID3D11DeviceContext* context = nullptr;
        IDXGISwapChain* swapChain = nullptr;
        LUID adapterLuid{};

        opened_texture color;
        opened_texture motion;
        opened_texture depth;
        opened_texture output;
        bool active = false;
        bool dlssAllocated = false;
        std::uint32_t displayWidth = 0;
        std::uint32_t displayHeight = 0;
        std::int32_t handledGeneration = 0;
    };

    helper_state g_helper;

    void log_line(const char* fmt, ...)
    {
        if (!g_helper.log)
            return;

        va_list args;
        va_start(args, fmt);
        vfprintf(g_helper.log, fmt, args);
        va_end(args);
        fputc('\n', g_helper.log);
        fflush(g_helper.log);
    }

    template <typename T>
    void release(T*& object)
    {
        if (object)
        {
            object->Release();
            object = nullptr;
        }
    }

    void close_texture(opened_texture& opened)
    {
        release(opened.mutex);
        release(opened.texture);
    }

    void close_textures()
    {
        close_texture(g_helper.output);
        close_texture(g_helper.depth);
        close_texture(g_helper.motion);
        close_texture(g_helper.color);
    }

    void set_status(dlss_ipc::helper_status status)
    {
        InterlockedExchange(reinterpret_cast<volatile LONG*>(&g_helper.shared->helperStatus), status);
    }

    bool open_texture(std::uint32_t handle, opened_texture& opened)
    {
        const HANDLE sharedHandle = reinterpret_cast<HANDLE>(static_cast<std::uintptr_t>(handle));
        if (FAILED(g_helper.device->OpenSharedResource(sharedHandle, __uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&opened.texture))))
            return false;
        return SUCCEEDED(opened.texture->QueryInterface(__uuidof(IDXGIKeyedMutex), reinterpret_cast<void**>(&opened.mutex)));
    }

    void log_streamline(sl::LogType type, const char* message)
    {
        if (type != sl::LogType::eInfo)
            log_line("streamline: %s", message);
    }

    bool init_streamline()
    {
        const wchar_t* pluginPaths[] = { g_helper.directory.c_str() };
        const sl::Feature features[] = { sl::kFeatureDLSS };

        sl::Preferences preferences{};
        preferences.showConsole = false;
        preferences.logLevel = sl::LogLevel::eDefault;
        preferences.pathsToPlugins = pluginPaths;
        preferences.numPathsToPlugins = 1;
        preferences.pathToLogsAndData = g_helper.directory.c_str();
        preferences.logMessageCallback = &log_streamline;
        preferences.flags = sl::PreferenceFlags::eDisableCLStateTracking | sl::PreferenceFlags::eUseFrameBasedResourceTagging;
        preferences.featuresToLoad = features;
        preferences.numFeaturesToLoad = 1;
        preferences.engine = sl::EngineType::eCustom;
        preferences.engineVersion = "t6sp";
        preferences.projectId = project_id;
        preferences.renderAPI = sl::RenderAPI::eD3D11;

        const sl::Result result = slInit(preferences, sl::kSDKVersion);
        if (result != sl::Result::eOk)
        {
            log_line("slInit failed: %d", static_cast<int>(result));
            return false;
        }
        return true;
    }

    bool create_window()
    {
        WNDCLASSW windowClass{};
        windowClass.lpfnWndProc = DefWindowProcW;
        windowClass.hInstance = GetModuleHandleW(nullptr);
        windowClass.lpszClassName = window_class_name;
        RegisterClassW(&windowClass);

        g_helper.window = CreateWindowExW(0, window_class_name, L"t6sp dlss", WS_OVERLAPPEDWINDOW, 0, 0, 16, 16,
            nullptr, nullptr, windowClass.hInstance, nullptr);
        return g_helper.window != nullptr;
    }

    dlss_ipc::helper_status create_device(const LUID& luid)
    {
        IDXGIFactory1* factory = nullptr;
        if (FAILED(CreateDXGIFactory1(__uuidof(IDXGIFactory1), reinterpret_cast<void**>(&factory))))
            return dlss_ipc::status_device_failed;

        IDXGIAdapter1* match = nullptr;
        IDXGIAdapter1* adapter = nullptr;
        for (UINT index = 0; !match && factory->EnumAdapters1(index, &adapter) != DXGI_ERROR_NOT_FOUND; ++index)
        {
            DXGI_ADAPTER_DESC1 desc{};
            if (SUCCEEDED(adapter->GetDesc1(&desc)) && desc.AdapterLuid.LowPart == luid.LowPart && desc.AdapterLuid.HighPart == luid.HighPart)
                match = adapter;
            else
                adapter->Release();
        }
        factory->Release();

        if (!match)
            return dlss_ipc::status_adapter_not_found;

        LUID adapterLuid = luid;
        sl::AdapterInfo adapterInfo{};
        adapterInfo.deviceLUID = reinterpret_cast<uint8_t*>(&adapterLuid);
        adapterInfo.deviceLUIDSizeInBytes = sizeof(adapterLuid);
        const sl::Result supported = slIsFeatureSupported(sl::kFeatureDLSS, adapterInfo);
        if (supported != sl::Result::eOk)
        {
            match->Release();
            log_line("DLSS not supported on this adapter: %d", static_cast<int>(supported));
            return dlss_ipc::status_dlss_unsupported;
        }

        if (!g_helper.window && !create_window())
        {
            match->Release();
            return dlss_ipc::status_device_failed;
        }

        DXGI_SWAP_CHAIN_DESC swapDesc{};
        swapDesc.BufferDesc.Width = 16;
        swapDesc.BufferDesc.Height = 16;
        swapDesc.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        swapDesc.SampleDesc.Count = 1;
        swapDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        swapDesc.BufferCount = 1;
        swapDesc.OutputWindow = g_helper.window;
        swapDesc.Windowed = TRUE;
        swapDesc.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

        const D3D_FEATURE_LEVEL levels[] = { D3D_FEATURE_LEVEL_11_1, D3D_FEATURE_LEVEL_11_0 };
        D3D_FEATURE_LEVEL created{};
        const HRESULT hr = D3D11CreateDeviceAndSwapChain(match, D3D_DRIVER_TYPE_UNKNOWN, nullptr, 0, levels,
            static_cast<UINT>(std::size(levels)), D3D11_SDK_VERSION, &swapDesc, &g_helper.swapChain, &g_helper.device, &created, &g_helper.context);
        match->Release();
        if (FAILED(hr))
        {
            log_line("D3D11CreateDeviceAndSwapChain failed: 0x%08lX", static_cast<unsigned long>(hr));
            return dlss_ipc::status_device_failed;
        }

        const sl::Result deviceResult = slSetD3DDevice(g_helper.device);
        if (deviceResult != sl::Result::eOk)
        {
            log_line("slSetD3DDevice failed: %d", static_cast<int>(deviceResult));
            return dlss_ipc::status_device_failed;
        }

        g_helper.adapterLuid = luid;
        return dlss_ipc::status_ok;
    }

    void free_dlss()
    {
        if (g_helper.dlssAllocated)
        {
            slFreeResources(sl::kFeatureDLSS, sl::ViewportHandle(0));
            g_helper.dlssAllocated = false;
        }
    }

    dlss_ipc::helper_status configure()
    {
        dlss_ipc::shared_block* const shared = g_helper.shared;
        g_helper.active = false;
        close_textures();

        if (shared->mode == dlss_ipc::mode_off)
        {
            free_dlss();
            return dlss_ipc::status_ok;
        }

        const LUID luid{ shared->adapterLuidLow, shared->adapterLuidHigh };
        if (!g_helper.device)
        {
            const dlss_ipc::helper_status status = create_device(luid);
            if (status != dlss_ipc::status_ok)
                return status;
        }
        else if (luid.LowPart != g_helper.adapterLuid.LowPart || luid.HighPart != g_helper.adapterLuid.HighPart)
        {
            log_line("game adapter changed; restart the helper with the dlss command");
            return dlss_ipc::status_bad_config;
        }

        if (shared->displayWidth == 0 || shared->displayHeight == 0)
            return dlss_ipc::status_bad_config;

        if (!open_texture(shared->colorHandle, g_helper.color) || !open_texture(shared->motionHandle, g_helper.motion) ||
            !open_texture(shared->depthHandle, g_helper.depth) || !open_texture(shared->outputHandle, g_helper.output))
        {
            close_textures();
            log_line("OpenSharedResource failed");
            return dlss_ipc::status_open_resource_failed;
        }

        const bool hdr = shared->colorIsHdr != 0;
        sl::DLSSOptions options{};
        options.mode = static_cast<sl::DLSSMode>(shared->mode);
        options.outputWidth = shared->displayWidth;
        options.outputHeight = shared->displayHeight;
        options.colorBuffersHDR = hdr ? sl::Boolean::eTrue : sl::Boolean::eFalse;
        options.useAutoExposure = hdr ? sl::Boolean::eTrue : sl::Boolean::eFalse;

        sl::DLSSOptimalSettings settings{};
        const sl::Result optimal = slDLSSGetOptimalSettings(options, settings);
        if (optimal != sl::Result::eOk || settings.optimalRenderWidth == 0 || settings.optimalRenderHeight == 0)
        {
            close_textures();
            log_line("slDLSSGetOptimalSettings failed: %d", static_cast<int>(optimal));
            return dlss_ipc::status_optimal_settings_failed;
        }

        const sl::Result setOptions = slDLSSSetOptions(sl::ViewportHandle(0), options);
        if (setOptions != sl::Result::eOk)
        {
            close_textures();
            log_line("slDLSSSetOptions failed: %d", static_cast<int>(setOptions));
            return dlss_ipc::status_optimal_settings_failed;
        }

        shared->renderWidth = settings.optimalRenderWidth;
        shared->renderHeight = settings.optimalRenderHeight;
        g_helper.displayWidth = shared->displayWidth;
        g_helper.displayHeight = shared->displayHeight;
        g_helper.active = true;
        g_helper.dlssAllocated = true;
        log_line("configured mode %u: render %ux%u -> %ux%u", shared->mode, settings.optimalRenderWidth, settings.optimalRenderHeight,
            shared->displayWidth, shared->displayHeight);
        return dlss_ipc::status_ok;
    }

    void copy_matrix(const float* source, sl::float4x4& destination)
    {
        for (int row = 0; row < 4; ++row)
            destination.row[row] = sl::float4(source[row * 4 + 0], source[row * 4 + 1], source[row * 4 + 2], source[row * 4 + 3]);
    }

    sl::float3 to_float3(const float* source)
    {
        return sl::float3(source[0], source[1], source[2]);
    }

    bool evaluate_frame(const dlss_ipc::frame_constants& frame)
    {
        if (frame.renderWidth == 0 || frame.renderHeight == 0 || frame.renderWidth > g_helper.displayWidth || frame.renderHeight > g_helper.displayHeight)
        {
            log_line("invalid render size %ux%u", frame.renderWidth, frame.renderHeight);
            return false;
        }

        const sl::ViewportHandle viewport(0);
        sl::FrameToken* token = nullptr;
        if (slGetNewFrameToken(token, &frame.frameIndex) != sl::Result::eOk || !token)
            return false;

        sl::Constants constants{};
        copy_matrix(frame.viewToClip, constants.cameraViewToClip);
        copy_matrix(frame.clipToView, constants.clipToCameraView);
        copy_matrix(frame.clipToPrevClip, constants.clipToPrevClip);
        copy_matrix(frame.prevClipToClip, constants.prevClipToClip);
        const float identity[16] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 };
        copy_matrix(identity, constants.clipToLensClip);
        constants.jitterOffset = sl::float2(frame.jitterOffset[0], frame.jitterOffset[1]);
        constants.mvecScale = sl::float2(frame.mvecScale[0], frame.mvecScale[1]);
        constants.cameraPinholeOffset = sl::float2(0.0f, 0.0f);
        constants.cameraPos = to_float3(frame.cameraPos);
        constants.cameraUp = to_float3(frame.cameraUp);
        constants.cameraRight = to_float3(frame.cameraRight);
        constants.cameraFwd = to_float3(frame.cameraFwd);
        constants.cameraNear = frame.cameraNear;
        constants.cameraFar = frame.cameraFar;
        constants.cameraFOV = frame.cameraFov;
        constants.cameraAspectRatio = frame.cameraAspect;
        constants.depthInverted = sl::Boolean::eTrue;
        constants.cameraMotionIncluded = sl::Boolean::eTrue;
        constants.motionVectors3D = sl::Boolean::eFalse;
        constants.reset = frame.reset ? sl::Boolean::eTrue : sl::Boolean::eFalse;
        constants.orthographicProjection = sl::Boolean::eFalse;
        constants.motionVectorsDilated = sl::Boolean::eFalse;
        constants.motionVectorsJittered = sl::Boolean::eFalse;

        if (slSetConstants(constants, *token, viewport) != sl::Result::eOk)
            return false;

        const sl::Extent renderExtent{ 0, 0, frame.renderWidth, frame.renderHeight };
        const sl::Extent displayExtent{ 0, 0, g_helper.displayWidth, g_helper.displayHeight };
        sl::Resource color(sl::ResourceType::eTex2d, g_helper.color.texture);
        sl::Resource motion(sl::ResourceType::eTex2d, g_helper.motion.texture);
        sl::Resource depth(sl::ResourceType::eTex2d, g_helper.depth.texture);
        sl::Resource output(sl::ResourceType::eTex2d, g_helper.output.texture);
        const sl::ResourceTag tags[] =
        {
            sl::ResourceTag(&color, sl::kBufferTypeScalingInputColor, sl::ResourceLifecycle::eValidUntilEvaluate, &renderExtent),
            sl::ResourceTag(&motion, sl::kBufferTypeMotionVectors, sl::ResourceLifecycle::eValidUntilEvaluate, &renderExtent),
            sl::ResourceTag(&depth, sl::kBufferTypeDepth, sl::ResourceLifecycle::eValidUntilEvaluate, &renderExtent),
            sl::ResourceTag(&output, sl::kBufferTypeScalingOutputColor, sl::ResourceLifecycle::eValidUntilEvaluate, &displayExtent),
        };

        if (slSetTagForFrame(*token, viewport, tags, static_cast<uint32_t>(std::size(tags)), g_helper.context) != sl::Result::eOk)
            return false;

        const sl::BaseStructure* inputs[] = { &viewport };
        const sl::Result result = slEvaluateFeature(sl::kFeatureDLSS, *token, inputs, static_cast<uint32_t>(std::size(inputs)), g_helper.context);
        if (result != sl::Result::eOk)
        {
            log_line("slEvaluateFeature failed: %d", static_cast<int>(result));
            return false;
        }

        g_helper.context->Flush();
        return true;
    }

    bool parent_alive()
    {
        return WaitForSingleObject(g_helper.parent, 0) == WAIT_TIMEOUT && g_helper.shared->shutdown == 0;
    }

    void pump_messages()
    {
        MSG message;
        while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE))
            DispatchMessageW(&message);
    }

    void process_frame()
    {
        const HRESULT colorResult = g_helper.color.mutex->AcquireSync(dlss_ipc::frame_key_helper, frame_wait_ms);
        if (colorResult == static_cast<HRESULT>(WAIT_TIMEOUT))
            return;
        if (colorResult != S_OK)
        {
            log_line("color AcquireSync failed: 0x%08lX", static_cast<unsigned long>(colorResult));
            g_helper.active = false;
            set_status(dlss_ipc::status_evaluate_failed);
            return;
        }

        const bool acquired =
            g_helper.motion.mutex->AcquireSync(dlss_ipc::frame_key_helper, secondary_acquire_ms) == S_OK &&
            g_helper.depth.mutex->AcquireSync(dlss_ipc::frame_key_helper, secondary_acquire_ms) == S_OK &&
            g_helper.output.mutex->AcquireSync(dlss_ipc::frame_key_game, secondary_acquire_ms) == S_OK;
        if (!acquired)
        {
            log_line("secondary AcquireSync failed");
            g_helper.active = false;
            set_status(dlss_ipc::status_evaluate_failed);
            return;
        }

        const dlss_ipc::frame_constants frame = g_helper.shared->frame;
        const bool evaluated = evaluate_frame(frame);
        if (!evaluated)
            set_status(dlss_ipc::status_evaluate_failed);

        g_helper.depth.mutex->ReleaseSync(dlss_ipc::frame_key_game);
        g_helper.motion.mutex->ReleaseSync(dlss_ipc::frame_key_game);
        g_helper.color.mutex->ReleaseSync(dlss_ipc::frame_key_game);
        g_helper.output.mutex->ReleaseSync(dlss_ipc::frame_key_helper);

        if (g_helper.swapChain)
            g_helper.swapChain->Present(0, 0);
        if (!evaluated)
            g_helper.active = false;
    }

    void shutdown()
    {
        close_textures();
        free_dlss();
        if (g_helper.streamlineReady)
            slShutdown();
        release(g_helper.swapChain);
        release(g_helper.context);
        release(g_helper.device);
        if (g_helper.window)
            DestroyWindow(g_helper.window);
        if (g_helper.log)
            fclose(g_helper.log);
    }

    std::wstring executable_directory()
    {
        wchar_t path[MAX_PATH]{};
        const DWORD length = GetModuleFileNameW(nullptr, path, MAX_PATH);
        if (length == 0 || length >= MAX_PATH)
            return {};

        std::wstring directory(path, length);
        const std::size_t separator = directory.find_last_of(L"\\/");
        return separator == std::wstring::npos ? std::wstring() : directory.substr(0, separator);
    }
}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, LPWSTR commandLine, int)
{
    const DWORD parentId = static_cast<DWORD>(std::wcstoul(commandLine, nullptr, 10));
    if (parentId == 0)
        return 1;

    g_helper.directory = executable_directory();
    if (g_helper.directory.empty())
        return 1;
    _wfopen_s(&g_helper.log, (g_helper.directory + L"\\t6sp-dlss.log").c_str(), L"w");

    g_helper.parent = OpenProcess(SYNCHRONIZE, FALSE, parentId);
    const std::wstring suffix = std::to_wstring(parentId);
    const HANDLE mapping = OpenFileMappingW(FILE_MAP_ALL_ACCESS, FALSE, (std::wstring(dlss_ipc::mapping_prefix) + suffix).c_str());
    g_helper.configEvent = OpenEventW(SYNCHRONIZE | EVENT_MODIFY_STATE, FALSE, (std::wstring(dlss_ipc::config_event_prefix) + suffix).c_str());
    if (!g_helper.parent || !mapping || !g_helper.configEvent)
    {
        log_line("could not attach to game process %lu", parentId);
        shutdown();
        return 1;
    }

    g_helper.shared = static_cast<dlss_ipc::shared_block*>(MapViewOfFile(mapping, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(dlss_ipc::shared_block)));
    if (!g_helper.shared || g_helper.shared->magic != dlss_ipc::magic || g_helper.shared->version != dlss_ipc::version)
    {
        log_line("shared block missing or version mismatch");
        shutdown();
        return 1;
    }

    g_helper.streamlineReady = init_streamline();
    if (!g_helper.streamlineReady)
    {
        set_status(dlss_ipc::status_streamline_init_failed);
        InterlockedExchange(reinterpret_cast<volatile LONG*>(&g_helper.shared->ackGeneration), g_helper.shared->configGeneration);
    }

    const HANDLE waitHandles[] = { g_helper.configEvent, g_helper.parent };
    while (parent_alive())
    {
        pump_messages();

        const std::int32_t generation = g_helper.shared->configGeneration;
        if (generation != g_helper.handledGeneration)
        {
            g_helper.handledGeneration = generation;
            set_status(g_helper.streamlineReady ? configure() : dlss_ipc::status_streamline_init_failed);
            InterlockedExchange(reinterpret_cast<volatile LONG*>(&g_helper.shared->ackGeneration), generation);
            continue;
        }

        if (!g_helper.active)
        {
            WaitForMultipleObjects(static_cast<DWORD>(std::size(waitHandles)), waitHandles, FALSE, idle_wait_ms);
            continue;
        }

        process_frame();
    }

    shutdown();
    UnmapViewOfFile(g_helper.shared);
    CloseHandle(mapping);
    CloseHandle(g_helper.configEvent);
    CloseHandle(g_helper.parent);
    return 0;
}
