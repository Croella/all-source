#pragma once

// Custom images, from files under dir (relative to the game's exe directory), two ways:
//
// For the LUI, through the game's own dynamic images (LUI.UIDynamicImage, RegisterDynamicImage): when the source path
// names a file under dir, the file is read from disk and handed to the game's decoder (stb_image: PNG, JPEG) as if it
// had been downloaded. The game makes the image and its material and the element gets "dynamicImageLoaded".
//
//   local image = LUI.UIDynamicImage.new() -- module 61e91da4b926d177 (ui/LUIDynamicImage.lua)
//   image:SetAnchorsAndPosition(0, 1, 0, 1, 20, 276, 20, 276)
//   parent:addElement(image)
//   image:setSourcePath("logo.png") -- redux\images\logo.png
//
// In place of the game's own images (image_override.cpp, like h1-mod's images/<name>.png): a file named after an image
// asset replaces it everywhere it's drawn (menus, emblems, the world), as its fastfile loads. Named by the asset's
// name (ui/emblems/foo.png is the image "ui/emblems/foo") or by its hash ("ximage_<hex>", "0x<hex>", "#x4<hex>" or 16
// hex digits). PNG, JPEG, BMP, GIF, TIFF (made RGBA8 with mips) or DDS (RGBA8, BGRA8, BC1-7, with its own mips).
// Console: imageLog logs every image as it loads (to find hashes), imageReload looks at the folder again and puts the
// overrides on the images already loaded.
//
// Usage and layouts: BO7_RE_Kit\IMAGES.md, gfx_image.h.
namespace images
{
    inline constexpr char dir[] = "redux\\images";

    // Hooks the dynamic image fetcher and makes sure the manager is up, and hooks the image loads for the overrides.
    // Call once the game's code is unpacked.
    void install();

    // image_override.cpp
    void install_overrides();
    void reload();     // imageReload
    void toggle_log(); // imageLog
}
