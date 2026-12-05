#pragma once
// BO7 (build 29269900) GfxImage and the texture description the renderer makes one from, mapped from the code that
// fills them in BO7_RE_Kit\dump\cod25-cod_dump.exe. BO7_RE_Kit\IMAGES.md lists the functions behind every field.
//
// One layout for both kinds of image: the asset (type 0xe, 0x40 bytes in the asset info table at 0xb4ab740) and the
// renderer's 116 built-in images (array at 0x10ca8660, names at 0xb5a67f0: $raw, $font_cache, ..., $telescope_0-14,
// $dynamic_image_0-31). Unknown bytes are named by offset. Static analysis only.

#include <cstddef>
#include <cstdint>

// GfxImage::flags / GfxTextureDesc::flags
enum : uint32_t
{
    GFX_IMAGE_RUNTIME     = 0x00000001, // set on every image made at run time (telescope, dynamic); 0x84cf990 checks it  [name guessed]
    GFX_IMAGE_SINGLE_MIP  = 0x00000002, // create makes one mip whatever levelCount says (0x84d17a6)
    GFX_IMAGE_STREAMED    = 0x00000004, // the streamer's residency check (0x2e30f90) and requests (0xa835690) only look at these
    GFX_IMAGE_STREAMED_8  = 0x00000008, // with STREAMED, 0xa835690 treats (flags & 0xc) == 0xc apart
    GFX_IMAGE_REMAP_FMT   = 0x00000010, // create first maps format through 0xafe41a0  [name guessed]
    GFX_IMAGE_KIND_MASK   = 0x00003800, // faces per mip: 0x1800 6, 0x2000 arraySize, 0x2800 arraySize * 6, else 1
    GFX_IMAGE_KIND_2D     = 0x00000800, // what every runtime image uses
    GFX_IMAGE_KIND_3D     = 0x00001000, // uploads go through 0x84d1b20 instead  [name guessed]
    GFX_IMAGE_KIND_CUBE   = 0x00001800,
    GFX_IMAGE_KIND_ARRAY  = 0x00002000,
    GFX_IMAGE_KIND_CUBE_ARRAY = 0x00002800,
    GFX_IMAGE_UNKNOWN4000 = 0x00004000, // set on every runtime image
    GFX_IMAGE_DYNAMIC     = 0x00040000, // set on the $dynamic_image ones (0x3bc458b: 0x44803)  [name guessed]
    GFX_IMAGE_UNKNOWN20000000 = 0x20000000, // with it, 0x88206c0 makes a placeholder unless 0x8661860() is true
    GFX_IMAGE_USAGE_MASK  = 0xC0000000, // when set, 0x88206c0 derives the desc's usage from these instead of 0x8c0
};

// GfxPixelFormat, the values 0xb5928d0 (format -> DXGI_FORMAT, 0x38 entries) gives a name to. 0xb6bc680 is bytes per
// pixel (0 for block-compressed); 0x29-0x35 are BC.
enum : uint8_t
{
    GFX_PF_R8G8B8A8_UNORM      = 0x06, // DXGI 28
    GFX_PF_R8G8B8A8_UNORM_SRGB = 0x07, // DXGI 29; what the game's PNG/JPEG decode uploads as
    GFX_PF_B8G8R8A8_UNORM      = 0x08, // DXGI 87
    GFX_PF_B8G8R8A8_UNORM_SRGB = 0x09, // DXGI 91
    GFX_PF_BC1_UNORM           = 0x29, // DXGI 71
    GFX_PF_BC1_UNORM_SRGB      = 0x2a,
    GFX_PF_BC2_UNORM           = 0x2b,
    GFX_PF_BC2_UNORM_SRGB      = 0x2c,
    GFX_PF_BC3_UNORM           = 0x2d,
    GFX_PF_BC3_UNORM_SRGB      = 0x2e,
    GFX_PF_BC4_UNORM           = 0x2f,
    GFX_PF_BC5_UNORM           = 0x30,
    GFX_PF_BC5_SNORM           = 0x31,
    GFX_PF_BC6H_UF16           = 0x32,
    GFX_PF_BC6H_SF16           = 0x33,
    GFX_PF_BC7_UNORM           = 0x34,
    GFX_PF_BC7_UNORM_SRGB      = 0x35,
    GFX_PF_BUFFER              = 0x49, // not a texture: size comes from GfxTextureDesc::bufferSize
};

#pragma pack(push, 1)

struct GfxImage
{
    uint64_t name;        // +0x00 asset name hash (0x29ece90; built-ins hash "$name"); 0x84d1210 sets it
    uint8_t unknown08[8]; // +0x08
    uint32_t texture;     // +0x10 renderer texture handle: 0x8820060 / 0x8820c00 make it, 0x8821b00 resolves it,
                          //       0x84cfc30 frees it (0x8821110) and zeroes it
    uint32_t flags;       // +0x14 GFX_IMAGE_*
    uint32_t size;        // +0x18 bytes of every mip and face, rounded up to 16
    uint32_t unknown1c;   // +0x1c
    uint16_t width;       // +0x20
    uint16_t height;      // +0x22
    uint16_t depth;       // +0x24
    uint16_t arraySize;   // +0x26
    uint8_t unknown28[2]; // +0x28
    uint8_t format;       // +0x2a GFX_PF_*
    uint8_t category;     // +0x2b low nibble: category 0-0xe (0x84cf990 switches on it, 0xb is special to the
                          //       streamer); high nibble from the built-in init (4 for the runtime images)  [name guessed]
    uint8_t levelCount;   // +0x2c mips
    uint8_t unknown2d;    // +0x2d from the built-in init (0 for the runtime images)
    uint8_t unknown2e[10];// +0x2e
    uint64_t unknown38;   // +0x38 cleared when the texture is made
};
static_assert(sizeof(GfxImage) == 0x40);
static_assert(offsetof(GfxImage, texture) == 0x10);
static_assert(offsetof(GfxImage, flags) == 0x14);
static_assert(offsetof(GfxImage, size) == 0x18);
static_assert(offsetof(GfxImage, width) == 0x20);
static_assert(offsetof(GfxImage, arraySize) == 0x26);
static_assert(offsetof(GfxImage, format) == 0x2a);
static_assert(offsetof(GfxImage, category) == 0x2b);
static_assert(offsetof(GfxImage, levelCount) == 0x2c);
static_assert(offsetof(GfxImage, unknown38) == 0x38);

// What 0x84d1700 (R_CreateImage) copies into a GfxImage before it makes the texture.
struct GfxTextureDesc
{
    uint32_t width;        // +0x00
    uint32_t height;       // +0x04
    uint32_t depth;        // +0x08
    uint32_t arraySize;    // +0x0c
    uint32_t levelCount;   // +0x10 0 = the whole chain (ignored with GFX_IMAGE_SINGLE_MIP)
    uint32_t flags;        // +0x14 GFX_IMAGE_*
    uint8_t format;        // +0x18 GFX_PF_*
    uint8_t unknown19[7];  // +0x19
    uint32_t bufferSize;   // +0x20 only read for GFX_PF_BUFFER
    uint32_t usage;        // +0x24 0x8c0 for every runtime image; also the upload's last argument  [name guessed]
    uint8_t unknown28[0x18]; // +0x28
};
static_assert(sizeof(GfxTextureDesc) == 0x40);
static_assert(offsetof(GfxTextureDesc, flags) == 0x14);
static_assert(offsetof(GfxTextureDesc, format) == 0x18);
static_assert(offsetof(GfxTextureDesc, usage) == 0x24);

#pragma pack(pop)

// Renderer functions on images (RVAs)
inline constexpr uintptr_t rva_builtin_images = 0x10ca8660; // GfxImage[116]
inline constexpr uintptr_t rva_builtin_names = 0xb5a67f0;   // const char*[116]
inline constexpr uintptr_t rva_r_get_builtin_image = 0x84d1d60; // (index, category hi nibble, lo nibble) -> GfxImage*, cleared and named
inline constexpr uintptr_t rva_r_create_image = 0x84d1700;  // (GfxImage*, const GfxTextureDesc*) -> true
inline constexpr uintptr_t rva_r_upload_image = 0x84d1cb0;  // (GfxImage*, slice, mip, const void* pixels), tightly packed
inline constexpr uintptr_t rva_r_release_image = 0x84cfc30; // (GfxImage*)
inline constexpr uintptr_t rva_r_find_image = 0x84d16e0;    // (name hash) -> DB_FindXAssetHeader(0xe, hash, 1)
inline constexpr uintptr_t rva_dxgi_formats = 0xb5928d0;    // u32 DXGI_FORMAT per GfxPixelFormat

// How an image asset gets its texture (the game's Image_Setup and the asset's init)
inline constexpr uintptr_t rva_image_create_texture = 0x88206c0; // (GfxImage*, const void* pixels): desc from the image's
                                                                 // fields, every mip and face packed in pixels, largest
                                                                 // first; stores the handle at +0x10. No pixels: a placeholder
inline constexpr uintptr_t rva_image_load_texture = 0x3a40410;   // (loader, const void** pixels, GfxImage*): from the
                                                                 // fastfile load (0x3852c26); 0x88206c0 unless streamed
inline constexpr uintptr_t rva_image_init = 0x3a3bf50;           // (GfxImage*, int): entry 0xe of the asset init table
                                                                 // 0xb4a8f90 (run by 0x3a3cc10 when an asset is linked);
                                                                 // streamed: registers it with the streamer (0xa7c5d50)
                                                                 // and gives it a placeholder texture (0x8820a50)
