#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <vector>
#include "brush.h"

// Breakable glass (IW4 FxWorld glass system). A brush flagged breakableGlass() becomes one glass
// piece: the game draws it, cracks and shatters it, and ignores its clipMap brush once it's gone
// (cbrush_t.glassPieceIndex = piece + 1, contents CONTENTS_GLASS 0x10).
//
// Piece format, decoded from stock mp_highrise / boneyard (FxGlassInitPieceState + initGeoData):
//   - frame: quat (x y z w, standard rotation; local z = the pane normal) + origin = the pane's
//     area centroid on the brush's middle plane
//   - vertices: the pane outline in local x/y, int16 in 1/32 units, clockwise about local +z
//     (stock quads: (-x,-y) (-x,+y) (+x,+y) (+x,-y)); radius = farthest vertex, areaX2 = 2 * area
//   - FxGlassDef: halfThickness (half the brush's depth along the normal), texVecs[uv][axis] =
//     d(uv)/d(local axis) per 1/32 unit, material + shattered material + physPreset glass_chunk
//   - texCoordOrigin: the face's uv at the origin; supportMask: top vertCount bits (all edges held)
//   - pieceLimit = pieces + 1024, geoDataLimit = 8 * pieceLimit, pieceWordCount = ceil(limit / 32)
namespace glass {

struct Piece {
    float quat[4] = {0, 0, 0, 1};
    float origin[3] = {};
    float radius = 0;
    float areaX2 = 0;
    float texOrigin[2] = {};
    float texVecs[2][2] = {};
    float halfThickness = 0;
    std::vector<std::array<int16_t, 2>> verts;
    std::string material;  // the pane face's material (editor name, e.g. "com_glass_clear")
};

// The piece for a breakable-glass brush; false (with why) when it can't be one: no flat pane
// face, more than 64 vertices or wider than the int16 vertex range (2048 units).
bool makePiece(const ::Brush& b, Piece& out, std::string* why = nullptr);

// The FxWorld pieces of a document: every worldspawn brush flagged breakable that makes a valid
// piece, in brush order (the order clip and gfx also use).
bool isPiece(const ::Brush& b);

}  // namespace glass
