#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "model/xanimexport.h"
#include "zone/modelbuild.h"

// xanim_export -> XAnimParts data, in the encoding the anim evaluator reads (iw4mp 0x2b4d30, for
// numframes < 256; verified against stock juggernaut anims): bones ordered by rotation type
// (boneCount[0..4]: no-quat, half-quat, full-quat, half-quat-no-size, full-quat-no-size), then
// translation parts referencing them by index (boneCount[5..8]: small-trans, trans,
// trans-no-size, no-trans). Keyed bones store a key count - 1 (dataShort), key frame numbers
// 0..numframes (dataByte) and keys (randomDataShort: int16 quats /32767, u16 translations as
// min + key * size with min/size floats in dataInt). Constant bones store their value directly.
//
// xanim_export poses are model space; local (parent-relative) poses use the skeleton of the
// zone_source model that has the anim's bones (parents missing from the anim use its bind pose).
namespace animbuild {

struct Anim {
    std::string name;
    uint16_t numframes = 1;  // frames - 1
    float framerate = 30, frequency = 30;
    uint8_t flags = 0;  // 1 = looping
    uint8_t boneCount[10] = {};
    std::vector<std::string> names;  // part names, in rotation-type order
    std::vector<uint8_t> dataByte;
    std::vector<int16_t> dataShort;
    std::vector<float> dataInt;
    std::vector<int16_t> randomDataShort;
    std::vector<uint8_t> randomDataByte;
    // Notetracks (XAnimNotifyInfo: script string + time 0..1), sorted by time. Always ends with
    // "end" at 1.0 like every stock anim: weapon code reads notify[] without checking the count
    // (iw4sp 0x29c970 / 0x29d225).
    std::vector<std::pair<std::string, float>> notes;
};

// loop: the anim repeats (XAnimParts flag 1); see loopsByName / kLoopingMarker.
// skeletons: zone_source models in order of preference; each part's parent comes from the first
// one that has the bone (so hands + gun anims find both rigs). Anims longer than 256 frames are
// resampled to 256 (framerate scaled to keep the length).
//
// gunOnTagWeapon: the game attaches a weapon's gun model to the view hands' tag_weapon, so the gun's
// root bone (j_gun) is animated relative to it. Real xanim_exports (BO1/WaW/CoD4/MW2 tools, and our
// exporter since kGunModelSpaceMarker) store j_gun in true model space, so with this set a root bone
// of a model without tag_weapon gets tag_weapon (part or hands-rig bone) as its parent. False for the
// older iw4-radiant exports, which wrote j_gun already relative to tag_weapon.
bool build(const xanimexport::Anim& src, const std::string& name, const std::vector<const modelbuild::Model*>& skeletons,
           bool loop, Anim& out, std::string& error, bool gunOnTagWeapon = true);

// Header line our exporter writes on anims whose gun root is in model space; anims "exported by
// iw4-radiant" without it are the older tag_weapon-relative kind.
inline constexpr const char* kGunModelSpaceMarker = "gun root: model space";

// Header comment ("// looping") that makes an anim repeat: our exporter writes it for stock anims
// with the looping flag (roof vents, fans, flags in the wind...); add it to your own exports too.
// "// not looping" forces a one-shot even for a _loop / _idle name.
inline constexpr const char* kLoopingMarker = "looping";
inline constexpr const char* kNotLoopingMarker = "not looping";
// Names ending in _loop or _idle repeat.
inline bool loopsByName(const std::string& stem) {
    return stem.size() > 5 && (stem.compare(stem.size() - 5, 5, "_loop") == 0 || stem.compare(stem.size() - 5, 5, "_idle") == 0);
}
// Whether an .xanim_export compiles as looping: its "// looping" / "// not looping" header comment
// (first 12 lines), else loopsByName(stem).
bool loops(const std::string& path, const std::string& stem);

}  // namespace animbuild
