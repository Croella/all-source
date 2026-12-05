#include "pch.h"
#include "fsr2_d3d11.h"

#include <cstdint>
#include <cstring>
#include <d3d11shader.h>
#include <d3dcompiler.h>

#include "fsr2/accumulate.h"
#include "fsr2/accumulate_sharpen.h"
#include "fsr2/autogen_reactive.h"
#include "fsr2/compute_luminance_pyramid.h"
#include "fsr2/depth_clip.h"
#include "fsr2/lock.h"
#include "fsr2/rcas.h"
#include "fsr2/reconstruct_previous_depth.h"
#include "fsr2/tcr_autogen.h"

namespace fsr2_d3d11
{
    constexpr std::uint32_t max_resources = 64;
    constexpr std::uint32_t max_mips = 16;
    constexpr std::uint32_t max_external_views = 8;
    constexpr std::uint32_t max_jobs = 32;
    constexpr std::uint32_t sampler_count = 2;
    constexpr std::uint32_t srv_slot_count = D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT;
    constexpr std::uint32_t uav_slot_count = D3D11_PS_CS_UAV_REGISTER_COUNT;
    constexpr UINT constant_buffer_bytes = FFX_MAX_CONST_SIZE * sizeof(std::uint32_t);
    constexpr std::uint32_t required_context_flags = FFX_FSR2_ENABLE_DEPTH_INVERTED;
    constexpr std::uint32_t unsupported_context_flags = FFX_FSR2_ENABLE_HIGH_DYNAMIC_RANGE | FFX_FSR2_ENABLE_DISPLAY_RESOLUTION_MOTION_VECTORS |
        FFX_FSR2_ENABLE_MOTION_VECTORS_JITTER_CANCELLATION | FFX_FSR2_ENABLE_TEXTURE1D_USAGE;
    constexpr DXGI_FORMAT typed_load_formats[] = { DXGI_FORMAT_R8_UNORM, DXGI_FORMAT_R16_FLOAT, DXGI_FORMAT_R32G32_FLOAT };

    using reflect_fn = decltype(&D3DReflect);

    struct resource_entry
    {
        ID3D11Resource* resource = nullptr;
        ID3D11ShaderResourceView* srv = nullptr;
        ID3D11UnorderedAccessView* uavs[max_mips]{};
        std::uint32_t uavCount = 0;
        FfxResourceDescription description{};
        bool owned = false;
    };

    struct external_views
    {
        ID3D11Resource* resource = nullptr;
        ID3D11ShaderResourceView* srv = nullptr;
        ID3D11UnorderedAccessView* uav = nullptr;
    };

    struct backend_context
    {
        ID3D11Device* device = nullptr;
        resource_entry resources[max_resources];
        std::uint32_t nextStatic = 1;
        std::uint32_t nextDynamic = max_resources - 1;
        external_views externals[max_external_views];
        std::uint32_t externalCount = 0;
        FfxGpuJobDescription jobs[max_jobs]{};
        std::uint32_t jobCount = 0;
        ID3D11SamplerState* samplers[sampler_count]{};
        ID3D11Buffer* constants[FFX_MAX_NUM_CONST_BUFFERS]{};
        FfxErrorCode error = FFX_OK;
    };

    struct saved_compute_state
    {
        ID3D11ComputeShader* shader = nullptr;
        ID3D11ShaderResourceView* srvs[srv_slot_count]{};
        ID3D11UnorderedAccessView* uavs[uav_slot_count]{};
        ID3D11Buffer* constants[FFX_MAX_NUM_CONST_BUFFERS]{};
        ID3D11SamplerState* samplers[sampler_count]{};
    };

    struct shader_blob
    {
        const void* data;
        SIZE_T size;
    };

    static backend_context s_backend;
    static const resource_entry s_nullEntry{};
    static reflect_fn s_reflect = nullptr;

    template <typename T>
    static void release(T*& object)
    {
        if (object)
        {
            object->Release();
            object = nullptr;
        }
    }

    static backend_context* context_of(FfxFsr2Interface* backendInterface)
    {
        return static_cast<backend_context*>(backendInterface->scratchBuffer);
    }

    static FfxErrorCode record(backend_context* backend, FfxErrorCode result)
    {
        if (result != FFX_OK && backend->error == FFX_OK)
            backend->error = result;
        return result;
    }

    static const resource_entry& entry_at(const backend_context* backend, FfxResourceInternal resource)
    {
        if (resource.internalIndex <= 0 || resource.internalIndex >= static_cast<std::int32_t>(max_resources))
            return s_nullEntry;
        return backend->resources[resource.internalIndex];
    }

    static DXGI_FORMAT to_dxgi(FfxSurfaceFormat format)
    {
        switch (format)
        {
        case FFX_SURFACE_FORMAT_R32G32B32A32_TYPELESS: return DXGI_FORMAT_R32G32B32A32_TYPELESS;
        case FFX_SURFACE_FORMAT_R32G32B32A32_FLOAT: return DXGI_FORMAT_R32G32B32A32_FLOAT;
        case FFX_SURFACE_FORMAT_R16G16B16A16_FLOAT: return DXGI_FORMAT_R16G16B16A16_FLOAT;
        case FFX_SURFACE_FORMAT_R16G16B16A16_UNORM: return DXGI_FORMAT_R16G16B16A16_UNORM;
        case FFX_SURFACE_FORMAT_R32G32_FLOAT: return DXGI_FORMAT_R32G32_FLOAT;
        case FFX_SURFACE_FORMAT_R32_UINT: return DXGI_FORMAT_R32_UINT;
        case FFX_SURFACE_FORMAT_R8G8B8A8_TYPELESS: return DXGI_FORMAT_R8G8B8A8_TYPELESS;
        case FFX_SURFACE_FORMAT_R8G8B8A8_UNORM: return DXGI_FORMAT_R8G8B8A8_UNORM;
        case FFX_SURFACE_FORMAT_R11G11B10_FLOAT: return DXGI_FORMAT_R11G11B10_FLOAT;
        case FFX_SURFACE_FORMAT_R16G16_FLOAT: return DXGI_FORMAT_R16G16_FLOAT;
        case FFX_SURFACE_FORMAT_R16G16_UINT: return DXGI_FORMAT_R16G16_UINT;
        case FFX_SURFACE_FORMAT_R16_FLOAT: return DXGI_FORMAT_R16_FLOAT;
        case FFX_SURFACE_FORMAT_R16_UINT: return DXGI_FORMAT_R16_UINT;
        case FFX_SURFACE_FORMAT_R16_UNORM: return DXGI_FORMAT_R16_UNORM;
        case FFX_SURFACE_FORMAT_R16_SNORM: return DXGI_FORMAT_R16_SNORM;
        case FFX_SURFACE_FORMAT_R8_UNORM: return DXGI_FORMAT_R8_UNORM;
        case FFX_SURFACE_FORMAT_R8_UINT: return DXGI_FORMAT_R8_UINT;
        case FFX_SURFACE_FORMAT_R8G8_UNORM: return DXGI_FORMAT_R8G8_UNORM;
        case FFX_SURFACE_FORMAT_R32_FLOAT: return DXGI_FORMAT_R32_FLOAT;
        default: return DXGI_FORMAT_UNKNOWN;
        }
    }

    static FfxSurfaceFormat from_dxgi(DXGI_FORMAT format)
    {
        switch (format)
        {
        case DXGI_FORMAT_R32G32B32A32_TYPELESS: return FFX_SURFACE_FORMAT_R32G32B32A32_TYPELESS;
        case DXGI_FORMAT_R32G32B32A32_FLOAT: return FFX_SURFACE_FORMAT_R32G32B32A32_FLOAT;
        case DXGI_FORMAT_R16G16B16A16_FLOAT: return FFX_SURFACE_FORMAT_R16G16B16A16_FLOAT;
        case DXGI_FORMAT_R16G16B16A16_UNORM: return FFX_SURFACE_FORMAT_R16G16B16A16_UNORM;
        case DXGI_FORMAT_R32G32_FLOAT: return FFX_SURFACE_FORMAT_R32G32_FLOAT;
        case DXGI_FORMAT_R32_UINT: return FFX_SURFACE_FORMAT_R32_UINT;
        case DXGI_FORMAT_R8G8B8A8_TYPELESS: return FFX_SURFACE_FORMAT_R8G8B8A8_TYPELESS;
        case DXGI_FORMAT_R8G8B8A8_UNORM: return FFX_SURFACE_FORMAT_R8G8B8A8_UNORM;
        case DXGI_FORMAT_R11G11B10_FLOAT: return FFX_SURFACE_FORMAT_R11G11B10_FLOAT;
        case DXGI_FORMAT_R16G16_FLOAT: return FFX_SURFACE_FORMAT_R16G16_FLOAT;
        case DXGI_FORMAT_R16G16_UINT: return FFX_SURFACE_FORMAT_R16G16_UINT;
        case DXGI_FORMAT_R16_FLOAT: return FFX_SURFACE_FORMAT_R16_FLOAT;
        case DXGI_FORMAT_R16_UINT: return FFX_SURFACE_FORMAT_R16_UINT;
        case DXGI_FORMAT_R16_UNORM: return FFX_SURFACE_FORMAT_R16_UNORM;
        case DXGI_FORMAT_R16_SNORM: return FFX_SURFACE_FORMAT_R16_SNORM;
        case DXGI_FORMAT_R8_UNORM: return FFX_SURFACE_FORMAT_R8_UNORM;
        case DXGI_FORMAT_R8_UINT: return FFX_SURFACE_FORMAT_R8_UINT;
        case DXGI_FORMAT_R8G8_UNORM: return FFX_SURFACE_FORMAT_R8G8_UNORM;
        case DXGI_FORMAT_R32_FLOAT: return FFX_SURFACE_FORMAT_R32_FLOAT;
        default: return FFX_SURFACE_FORMAT_UNKNOWN;
        }
    }

    static DXGI_FORMAT view_format(DXGI_FORMAT format)
    {
        switch (format)
        {
        case DXGI_FORMAT_R32G32B32A32_TYPELESS: return DXGI_FORMAT_R32G32B32A32_FLOAT;
        case DXGI_FORMAT_R8G8B8A8_TYPELESS: return DXGI_FORMAT_R8G8B8A8_UNORM;
        default: return format;
        }
    }

    static UINT bytes_per_pixel(FfxSurfaceFormat format)
    {
        switch (format)
        {
        case FFX_SURFACE_FORMAT_R32G32B32A32_TYPELESS:
        case FFX_SURFACE_FORMAT_R32G32B32A32_FLOAT:
            return 16;
        case FFX_SURFACE_FORMAT_R16G16B16A16_FLOAT:
        case FFX_SURFACE_FORMAT_R16G16B16A16_UNORM:
        case FFX_SURFACE_FORMAT_R32G32_FLOAT:
            return 8;
        case FFX_SURFACE_FORMAT_R32_UINT:
        case FFX_SURFACE_FORMAT_R8G8B8A8_TYPELESS:
        case FFX_SURFACE_FORMAT_R8G8B8A8_UNORM:
        case FFX_SURFACE_FORMAT_R11G11B10_FLOAT:
        case FFX_SURFACE_FORMAT_R16G16_FLOAT:
        case FFX_SURFACE_FORMAT_R16G16_UINT:
        case FFX_SURFACE_FORMAT_R32_FLOAT:
            return 4;
        case FFX_SURFACE_FORMAT_R16_FLOAT:
        case FFX_SURFACE_FORMAT_R16_UINT:
        case FFX_SURFACE_FORMAT_R16_UNORM:
        case FFX_SURFACE_FORMAT_R16_SNORM:
        case FFX_SURFACE_FORMAT_R8G8_UNORM:
            return 2;
        case FFX_SURFACE_FORMAT_R8_UNORM:
        case FFX_SURFACE_FORMAT_R8_UINT:
            return 1;
        default:
            return 0;
        }
    }

    static bool shader_for_pass(FfxFsr2Pass pass, shader_blob& blob)
    {
        switch (pass)
        {
        case FFX_FSR2_PASS_DEPTH_CLIP: blob = { g_fsr2_depth_clip, sizeof(g_fsr2_depth_clip) }; return true;
        case FFX_FSR2_PASS_RECONSTRUCT_PREVIOUS_DEPTH: blob = { g_fsr2_reconstruct_previous_depth, sizeof(g_fsr2_reconstruct_previous_depth) }; return true;
        case FFX_FSR2_PASS_LOCK: blob = { g_fsr2_lock, sizeof(g_fsr2_lock) }; return true;
        case FFX_FSR2_PASS_ACCUMULATE: blob = { g_fsr2_accumulate, sizeof(g_fsr2_accumulate) }; return true;
        case FFX_FSR2_PASS_ACCUMULATE_SHARPEN: blob = { g_fsr2_accumulate_sharpen, sizeof(g_fsr2_accumulate_sharpen) }; return true;
        case FFX_FSR2_PASS_RCAS: blob = { g_fsr2_rcas, sizeof(g_fsr2_rcas) }; return true;
        case FFX_FSR2_PASS_COMPUTE_LUMINANCE_PYRAMID: blob = { g_fsr2_compute_luminance_pyramid, sizeof(g_fsr2_compute_luminance_pyramid) }; return true;
        case FFX_FSR2_PASS_GENERATE_REACTIVE: blob = { g_fsr2_autogen_reactive, sizeof(g_fsr2_autogen_reactive) }; return true;
        case FFX_FSR2_PASS_TCR_AUTOGENERATE: blob = { g_fsr2_tcr_autogen, sizeof(g_fsr2_tcr_autogen) }; return true;
        default: return false;
        }
    }

    static void release_entry(resource_entry& entry)
    {
        if (entry.owned)
        {
            for (ID3D11UnorderedAccessView*& uav : entry.uavs)
                release(uav);
            release(entry.srv);
            release(entry.resource);
        }
        entry = {};
    }

    static void release_backend(backend_context& backend)
    {
        for (resource_entry& entry : backend.resources)
            release_entry(entry);
        for (std::uint32_t i = 0; i < backend.externalCount; ++i)
        {
            release(backend.externals[i].uav);
            release(backend.externals[i].srv);
            backend.externals[i].resource = nullptr;
        }
        for (ID3D11SamplerState*& sampler : backend.samplers)
            release(sampler);
        for (ID3D11Buffer*& buffer : backend.constants)
            release(buffer);
        release(backend.device);
        backend.externalCount = 0;
        backend.jobCount = 0;
        backend.error = FFX_OK;
        backend.nextStatic = 1;
        backend.nextDynamic = max_resources - 1;
    }

    static FfxErrorCode create_backend_context(FfxFsr2Interface* backendInterface, FfxDevice device)
    {
        backend_context* const backend = context_of(backendInterface);
        release_backend(*backend);

        ID3D11Device* const d3dDevice = static_cast<ID3D11Device*>(device);
        if (!d3dDevice)
            return FFX_ERROR_NULL_DEVICE;
        d3dDevice->AddRef();
        backend->device = d3dDevice;

        D3D11_SAMPLER_DESC samplerDesc{};
        samplerDesc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
        samplerDesc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
        samplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
        samplerDesc.MaxAnisotropy = 1;
        samplerDesc.ComparisonFunc = D3D11_COMPARISON_NEVER;
        samplerDesc.MaxLOD = D3D11_FLOAT32_MAX;
        samplerDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT;
        if (FAILED(d3dDevice->CreateSamplerState(&samplerDesc, &backend->samplers[0])))
            return FFX_ERROR_BACKEND_API_ERROR;
        samplerDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
        if (FAILED(d3dDevice->CreateSamplerState(&samplerDesc, &backend->samplers[1])))
            return FFX_ERROR_BACKEND_API_ERROR;

        D3D11_BUFFER_DESC constantsDesc{};
        constantsDesc.ByteWidth = constant_buffer_bytes;
        constantsDesc.Usage = D3D11_USAGE_DYNAMIC;
        constantsDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
        constantsDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        for (ID3D11Buffer*& buffer : backend->constants)
        {
            if (FAILED(d3dDevice->CreateBuffer(&constantsDesc, nullptr, &buffer)))
                return FFX_ERROR_BACKEND_API_ERROR;
        }
        return FFX_OK;
    }

    static FfxErrorCode get_device_capabilities(FfxFsr2Interface*, FfxDeviceCapabilities* capabilities, FfxDevice)
    {
        *capabilities = {};
        capabilities->minimumSupportedShaderModel = FFX_SHADER_MODEL_5_1;
        capabilities->waveLaneCountMin = 32;
        capabilities->waveLaneCountMax = 32;
        capabilities->fp16Supported = false;
        capabilities->raytracingSupported = false;
        return FFX_OK;
    }

    static FfxErrorCode destroy_backend_context(FfxFsr2Interface* backendInterface)
    {
        release_backend(*context_of(backendInterface));
        return FFX_OK;
    }

    static FfxErrorCode create_resource(FfxFsr2Interface* backendInterface, const FfxCreateResourceDescription* description, FfxResourceInternal* outResource)
    {
        backend_context* const backend = context_of(backendInterface);
        const FfxResourceDescription& resourceDescription = description->resourceDescription;
        const DXGI_FORMAT format = to_dxgi(resourceDescription.format);
        if (resourceDescription.type != FFX_RESOURCE_TYPE_TEXTURE2D || format == DXGI_FORMAT_UNKNOWN)
            return FFX_ERROR_INVALID_ARGUMENT;
        if (backend->nextStatic >= backend->nextDynamic)
            return FFX_ERROR_OUT_OF_RANGE;

        const bool unordered = (description->usage & FFX_RESOURCE_USAGE_UAV) != 0;
        D3D11_TEXTURE2D_DESC desc{};
        desc.Width = resourceDescription.width;
        desc.Height = resourceDescription.height;
        desc.MipLevels = resourceDescription.mipCount;
        desc.ArraySize = 1;
        desc.Format = format;
        desc.SampleDesc.Count = 1;
        desc.Usage = D3D11_USAGE_DEFAULT;
        desc.BindFlags = D3D11_BIND_SHADER_RESOURCE | (unordered ? D3D11_BIND_UNORDERED_ACCESS : 0u);

        D3D11_SUBRESOURCE_DATA initial{};
        const D3D11_SUBRESOURCE_DATA* initialData = nullptr;
        if (description->initData)
        {
            const UINT pitch = desc.Width * bytes_per_pixel(resourceDescription.format);
            if (desc.MipLevels != 1 || pitch == 0 || description->initDataSize < static_cast<std::uint64_t>(pitch) * desc.Height)
                return FFX_ERROR_INVALID_ARGUMENT;
            initial.pSysMem = description->initData;
            initial.SysMemPitch = pitch;
            initialData = &initial;
        }

        ID3D11Texture2D* texture = nullptr;
        if (FAILED(backend->device->CreateTexture2D(&desc, initialData, &texture)))
            return FFX_ERROR_BACKEND_API_ERROR;
        texture->GetDesc(&desc);

        const std::uint32_t index = backend->nextStatic++;
        resource_entry& entry = backend->resources[index];
        entry = {};
        entry.resource = texture;
        entry.owned = true;
        entry.description = resourceDescription;
        entry.description.mipCount = desc.MipLevels;
        outResource->internalIndex = static_cast<std::int32_t>(index);

        D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc{};
        srvDesc.Format = view_format(format);
        srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
        srvDesc.Texture2D.MipLevels = desc.MipLevels;
        if (FAILED(backend->device->CreateShaderResourceView(texture, &srvDesc, &entry.srv)))
            return FFX_ERROR_BACKEND_API_ERROR;

        if (unordered)
        {
            if (desc.MipLevels > max_mips)
                return FFX_ERROR_OUT_OF_RANGE;

            D3D11_UNORDERED_ACCESS_VIEW_DESC uavDesc{};
            uavDesc.Format = view_format(format);
            uavDesc.ViewDimension = D3D11_UAV_DIMENSION_TEXTURE2D;
            for (UINT mip = 0; mip < desc.MipLevels; ++mip)
            {
                uavDesc.Texture2D.MipSlice = mip;
                if (FAILED(backend->device->CreateUnorderedAccessView(texture, &uavDesc, &entry.uavs[mip])))
                    return FFX_ERROR_BACKEND_API_ERROR;
                entry.uavCount = mip + 1;
            }
        }
        return FFX_OK;
    }

    static const external_views* find_or_create_views(backend_context* backend, ID3D11Resource* resource)
    {
        for (std::uint32_t i = 0; i < backend->externalCount; ++i)
        {
            if (backend->externals[i].resource == resource)
                return &backend->externals[i];
        }

        if (backend->externalCount >= max_external_views)
            return nullptr;

        ID3D11Texture2D* texture = nullptr;
        if (FAILED(resource->QueryInterface(__uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&texture))))
            return nullptr;
        D3D11_TEXTURE2D_DESC desc{};
        texture->GetDesc(&desc);
        texture->Release();

        external_views views{};
        views.resource = resource;
        if (FAILED(backend->device->CreateShaderResourceView(resource, nullptr, &views.srv)))
            return nullptr;
        if ((desc.BindFlags & D3D11_BIND_UNORDERED_ACCESS) != 0 && FAILED(backend->device->CreateUnorderedAccessView(resource, nullptr, &views.uav)))
        {
            release(views.srv);
            return nullptr;
        }

        backend->externals[backend->externalCount] = views;
        return &backend->externals[backend->externalCount++];
    }

    static FfxErrorCode register_resource(FfxFsr2Interface* backendInterface, const FfxResource* inResource, FfxResourceInternal* outResource)
    {
        backend_context* const backend = context_of(backendInterface);
        ID3D11Resource* const resource = static_cast<ID3D11Resource*>(inResource->resource);
        if (!resource)
        {
            outResource->internalIndex = FFX_FSR2_RESOURCE_IDENTIFIER_NULL;
            return FFX_OK;
        }
        outResource->internalIndex = FFX_FSR2_RESOURCE_IDENTIFIER_NULL;
        if (backend->nextDynamic <= backend->nextStatic)
            return record(backend, FFX_ERROR_OUT_OF_RANGE);

        const external_views* const views = find_or_create_views(backend, resource);
        if (!views)
            return record(backend, FFX_ERROR_BACKEND_API_ERROR);

        const std::uint32_t index = backend->nextDynamic--;
        resource_entry& entry = backend->resources[index];
        entry = {};
        entry.resource = resource;
        entry.srv = views->srv;
        entry.uavs[0] = views->uav;
        entry.uavCount = views->uav ? 1u : 0u;
        entry.description = inResource->description;
        outResource->internalIndex = static_cast<std::int32_t>(index);
        return FFX_OK;
    }

    static FfxErrorCode unregister_resources(FfxFsr2Interface* backendInterface)
    {
        backend_context* const backend = context_of(backendInterface);
        for (std::uint32_t index = backend->nextDynamic + 1; index < max_resources; ++index)
            backend->resources[index] = {};
        backend->nextDynamic = max_resources - 1;
        return FFX_OK;
    }

    static FfxResourceDescription get_resource_description(FfxFsr2Interface* backendInterface, FfxResourceInternal resource)
    {
        return entry_at(context_of(backendInterface), resource).description;
    }

    static FfxErrorCode destroy_resource(FfxFsr2Interface* backendInterface, FfxResourceInternal resource)
    {
        backend_context* const backend = context_of(backendInterface);
        if (resource.internalIndex > 0 && resource.internalIndex < static_cast<std::int32_t>(max_resources) && backend->resources[resource.internalIndex].owned)
            release_entry(backend->resources[resource.internalIndex]);
        return FFX_OK;
    }

    static bool add_binding(FfxResourceBinding* bindings, std::uint32_t& count, std::uint32_t capacity, std::uint32_t slotLimit, const D3D11_SHADER_INPUT_BIND_DESC& bind)
    {
        if (count >= capacity || bind.BindPoint >= slotLimit || bind.BindCount != 1 || !bind.Name)
            return false;

        FfxResourceBinding& binding = bindings[count++];
        binding.slotIndex = bind.BindPoint;
        binding.resourceIdentifier = 0;
        std::size_t length = 0;
        while (bind.Name[length] && length + 1 < std::size(binding.name))
        {
            binding.name[length] = static_cast<wchar_t>(static_cast<unsigned char>(bind.Name[length]));
            ++length;
        }
        binding.name[length] = L'\0';
        return bind.Name[length] == '\0';
    }

    static bool reflect_bindings(const shader_blob& blob, FfxPipelineState& pipeline)
    {
        if (!s_reflect)
        {
            const HMODULE compiler = LoadLibraryW(L"d3dcompiler_47.dll");
            if (!compiler)
                return false;
            s_reflect = reinterpret_cast<reflect_fn>(GetProcAddress(compiler, "D3DReflect"));
            if (!s_reflect)
                return false;
        }

        ID3D11ShaderReflection* reflection = nullptr;
        if (FAILED(s_reflect(blob.data, blob.size, __uuidof(ID3D11ShaderReflection), reinterpret_cast<void**>(&reflection))))
            return false;

        D3D11_SHADER_DESC shaderDesc{};
        bool ok = SUCCEEDED(reflection->GetDesc(&shaderDesc));
        for (UINT i = 0; ok && i < shaderDesc.BoundResources; ++i)
        {
            D3D11_SHADER_INPUT_BIND_DESC bind{};
            if (FAILED(reflection->GetResourceBindingDesc(i, &bind)))
            {
                ok = false;
                break;
            }

            switch (bind.Type)
            {
            case D3D_SIT_CBUFFER:
                ok = add_binding(pipeline.cbResourceBindings, pipeline.constCount, FFX_MAX_NUM_CONST_BUFFERS, FFX_MAX_NUM_CONST_BUFFERS, bind);
                break;
            case D3D_SIT_TEXTURE:
                ok = add_binding(pipeline.srvResourceBindings, pipeline.srvCount, FFX_MAX_NUM_SRVS, srv_slot_count, bind);
                break;
            case D3D_SIT_UAV_RWTYPED:
                ok = add_binding(pipeline.uavResourceBindings, pipeline.uavCount, FFX_MAX_NUM_UAVS, uav_slot_count, bind);
                break;
            case D3D_SIT_SAMPLER:
                ok = bind.BindPoint < sampler_count && bind.BindCount == 1;
                break;
            default:
                ok = false;
                break;
            }
        }

        reflection->Release();
        return ok;
    }

    static FfxErrorCode create_pipeline(FfxFsr2Interface* backendInterface, FfxFsr2Pass pass, const FfxPipelineDescription* description, FfxPipelineState* outPipeline)
    {
        backend_context* const backend = context_of(backendInterface);
        *outPipeline = {};
        if ((description->contextFlags & required_context_flags) != required_context_flags || (description->contextFlags & unsupported_context_flags) != 0)
            return FFX_ERROR_INVALID_ARGUMENT;

        shader_blob blob{};
        if (!shader_for_pass(pass, blob))
            return FFX_ERROR_INVALID_ENUM;

        ID3D11ComputeShader* shader = nullptr;
        if (FAILED(backend->device->CreateComputeShader(blob.data, blob.size, nullptr, &shader)))
            return FFX_ERROR_BACKEND_API_ERROR;

        if (!reflect_bindings(blob, *outPipeline))
        {
            shader->Release();
            *outPipeline = {};
            return FFX_ERROR_BACKEND_API_ERROR;
        }

        outPipeline->pipeline = shader;
        return FFX_OK;
    }

    static FfxErrorCode destroy_pipeline(FfxFsr2Interface*, FfxPipelineState* pipeline)
    {
        if (pipeline && pipeline->pipeline)
        {
            static_cast<ID3D11ComputeShader*>(pipeline->pipeline)->Release();
            pipeline->pipeline = nullptr;
        }
        return FFX_OK;
    }

    static FfxErrorCode schedule_gpu_job(FfxFsr2Interface* backendInterface, const FfxGpuJobDescription* job)
    {
        backend_context* const backend = context_of(backendInterface);
        if (backend->jobCount >= max_jobs)
            return record(backend, FFX_ERROR_OUT_OF_RANGE);
        backend->jobs[backend->jobCount++] = *job;
        return FFX_OK;
    }

    static void save_compute_state(ID3D11DeviceContext* context, saved_compute_state& saved)
    {
        context->CSGetShader(&saved.shader, nullptr, nullptr);
        context->CSGetShaderResources(0, srv_slot_count, saved.srvs);
        context->CSGetUnorderedAccessViews(0, uav_slot_count, saved.uavs);
        context->CSGetConstantBuffers(0, FFX_MAX_NUM_CONST_BUFFERS, saved.constants);
        context->CSGetSamplers(0, sampler_count, saved.samplers);
    }

    static void unbind_compute_views(ID3D11DeviceContext* context)
    {
        ID3D11UnorderedAccessView* const nullUavs[uav_slot_count]{};
        ID3D11ShaderResourceView* const nullSrvs[srv_slot_count]{};
        context->CSSetUnorderedAccessViews(0, uav_slot_count, nullUavs, nullptr);
        context->CSSetShaderResources(0, srv_slot_count, nullSrvs);
    }

    static void restore_compute_state(ID3D11DeviceContext* context, saved_compute_state& saved)
    {
        unbind_compute_views(context);
        context->CSSetShader(saved.shader, nullptr, 0);
        context->CSSetShaderResources(0, srv_slot_count, saved.srvs);
        context->CSSetUnorderedAccessViews(0, uav_slot_count, saved.uavs, nullptr);
        context->CSSetConstantBuffers(0, FFX_MAX_NUM_CONST_BUFFERS, saved.constants);
        context->CSSetSamplers(0, sampler_count, saved.samplers);

        release(saved.shader);
        for (ID3D11ShaderResourceView*& view : saved.srvs)
            release(view);
        for (ID3D11UnorderedAccessView*& view : saved.uavs)
            release(view);
        for (ID3D11Buffer*& buffer : saved.constants)
            release(buffer);
        for (ID3D11SamplerState*& sampler : saved.samplers)
            release(sampler);
    }

    static FfxErrorCode run_compute(backend_context* backend, ID3D11DeviceContext* context, const FfxComputeJobDescription& job)
    {
        ID3D11ShaderResourceView* srvs[srv_slot_count]{};
        ID3D11UnorderedAccessView* uavs[uav_slot_count]{};
        ID3D11Buffer* constants[FFX_MAX_NUM_CONST_BUFFERS]{};

        const FfxPipelineState& pipeline = job.pipeline;
        if (!pipeline.pipeline || pipeline.srvCount > FFX_MAX_NUM_SRVS || pipeline.uavCount > FFX_MAX_NUM_UAVS || pipeline.constCount > FFX_MAX_NUM_CONST_BUFFERS)
            return FFX_ERROR_INVALID_ARGUMENT;

        for (std::uint32_t i = 0; i < pipeline.srvCount; ++i)
            srvs[pipeline.srvResourceBindings[i].slotIndex] = entry_at(backend, job.srvs[i]).srv;

        for (std::uint32_t i = 0; i < pipeline.uavCount; ++i)
        {
            const resource_entry& entry = entry_at(backend, job.uavs[i]);
            const std::uint32_t mip = job.uavMip[i];
            uavs[pipeline.uavResourceBindings[i].slotIndex] = mip < entry.uavCount ? entry.uavs[mip] : nullptr;
        }

        for (std::uint32_t i = 0; i < pipeline.constCount; ++i)
        {
            const std::uint32_t words = job.cbs[i].uint32Size < FFX_MAX_CONST_SIZE ? job.cbs[i].uint32Size : FFX_MAX_CONST_SIZE;
            D3D11_MAPPED_SUBRESOURCE mapped{};
            if (FAILED(context->Map(backend->constants[i], 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped)))
                return FFX_ERROR_BACKEND_API_ERROR;
            std::memcpy(mapped.pData, job.cbs[i].data, words * sizeof(std::uint32_t));
            context->Unmap(backend->constants[i], 0);
            constants[pipeline.cbResourceBindings[i].slotIndex] = backend->constants[i];
        }

        unbind_compute_views(context);
        context->CSSetShader(static_cast<ID3D11ComputeShader*>(pipeline.pipeline), nullptr, 0);
        context->CSSetConstantBuffers(0, FFX_MAX_NUM_CONST_BUFFERS, constants);
        context->CSSetSamplers(0, sampler_count, backend->samplers);
        context->CSSetShaderResources(0, srv_slot_count, srvs);
        context->CSSetUnorderedAccessViews(0, uav_slot_count, uavs, nullptr);
        context->Dispatch(job.dimensions[0], job.dimensions[1], job.dimensions[2]);
        return FFX_OK;
    }

    static FfxErrorCode execute_gpu_jobs(FfxFsr2Interface* backendInterface, FfxCommandList commandList)
    {
        backend_context* const backend = context_of(backendInterface);
        ID3D11DeviceContext* const context = static_cast<ID3D11DeviceContext*>(commandList);
        if (!context)
        {
            backend->jobCount = 0;
            return record(backend, FFX_ERROR_INVALID_POINTER);
        }

        saved_compute_state saved;
        save_compute_state(context, saved);

        FfxErrorCode result = FFX_OK;
        for (std::uint32_t i = 0; i < backend->jobCount && result == FFX_OK; ++i)
        {
            const FfxGpuJobDescription& job = backend->jobs[i];
            switch (job.jobType)
            {
            case FFX_GPU_JOB_CLEAR_FLOAT:
            {
                const resource_entry& target = entry_at(backend, job.clearJobDescriptor.target);
                if (target.uavCount == 0)
                {
                    result = FFX_ERROR_INVALID_ARGUMENT;
                    break;
                }
                unbind_compute_views(context);
                context->ClearUnorderedAccessViewFloat(target.uavs[0], job.clearJobDescriptor.color);
                break;
            }
            case FFX_GPU_JOB_COPY:
            {
                const resource_entry& source = entry_at(backend, job.copyJobDescriptor.src);
                const resource_entry& destination = entry_at(backend, job.copyJobDescriptor.dst);
                if (!source.resource || !destination.resource)
                {
                    result = FFX_ERROR_INVALID_ARGUMENT;
                    break;
                }
                unbind_compute_views(context);
                context->CopyResource(destination.resource, source.resource);
                break;
            }
            case FFX_GPU_JOB_COMPUTE:
                result = run_compute(backend, context, job.computeJobDescriptor);
                break;
            default:
                result = FFX_ERROR_INVALID_ENUM;
                break;
            }
        }

        backend->jobCount = 0;
        restore_compute_state(context, saved);
        return record(backend, result);
    }

    const char* check_device(ID3D11Device* device)
    {
        if (device->GetFeatureLevel() < D3D_FEATURE_LEVEL_11_0)
            return "FSR 2 needs a Direct3D feature level 11.0 GPU";

        D3D11_FEATURE_DATA_D3D11_OPTIONS2 options{};
        if (FAILED(device->CheckFeatureSupport(D3D11_FEATURE_D3D11_OPTIONS2, &options, sizeof(options))) || !options.TypedUAVLoadAdditionalFormats)
            return "FSR 2 needs Direct3D 11.3 typed UAV loads, which this GPU or driver does not report";

        for (const DXGI_FORMAT format : typed_load_formats)
        {
            D3D11_FEATURE_DATA_FORMAT_SUPPORT2 support{};
            support.InFormat = format;
            if (FAILED(device->CheckFeatureSupport(D3D11_FEATURE_FORMAT_SUPPORT2, &support, sizeof(support))) ||
                (support.OutFormatSupport2 & D3D11_FORMAT_SUPPORT2_UAV_TYPED_LOAD) == 0)
                return "FSR 2 needs typed UAV loads for R8, R16F and RG32F formats, which this GPU does not report";
        }
        return nullptr;
    }

    FfxFsr2Interface create_interface()
    {
        FfxFsr2Interface callbacks{};
        callbacks.fpCreateBackendContext = create_backend_context;
        callbacks.fpGetDeviceCapabilities = get_device_capabilities;
        callbacks.fpDestroyBackendContext = destroy_backend_context;
        callbacks.fpCreateResource = create_resource;
        callbacks.fpRegisterResource = register_resource;
        callbacks.fpUnregisterResources = unregister_resources;
        callbacks.fpGetResourceDescription = get_resource_description;
        callbacks.fpDestroyResource = destroy_resource;
        callbacks.fpCreatePipeline = create_pipeline;
        callbacks.fpDestroyPipeline = destroy_pipeline;
        callbacks.fpScheduleGpuJob = schedule_gpu_job;
        callbacks.fpExecuteGpuJobs = execute_gpu_jobs;
        callbacks.scratchBuffer = &s_backend;
        callbacks.scratchBufferSize = sizeof(s_backend);
        return callbacks;
    }

    FfxResource make_resource(ID3D11Texture2D* texture)
    {
        FfxResource resource{};
        resource.resource = static_cast<ID3D11Resource*>(texture);
        resource.state = FFX_RESOURCE_STATE_COMPUTE_READ;
        if (!texture)
            return resource;

        D3D11_TEXTURE2D_DESC desc{};
        texture->GetDesc(&desc);
        resource.description.type = FFX_RESOURCE_TYPE_TEXTURE2D;
        resource.description.format = from_dxgi(desc.Format);
        resource.description.width = desc.Width;
        resource.description.height = desc.Height;
        resource.description.depth = 1;
        resource.description.mipCount = desc.MipLevels;
        resource.description.flags = FFX_RESOURCE_FLAGS_NONE;
        return resource;
    }

    FfxErrorCode take_error()
    {
        const FfxErrorCode error = s_backend.error;
        s_backend.error = FFX_OK;
        return error;
    }
}
