#pragma once
#include <string>
#include "document.h"

// Rotations / scales for brushes and point entities (the Blender-style move / rotate / scale tool,
// App::*Xform in transformtool.cpp).
namespace xform {

// Row-major 3x3: m[r][c]. Columns are where the world axes go.
struct Mat3 {
    double m[3][3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
    Vec3 operator*(const Vec3& v) const {
        return {m[0][0] * v.x + m[0][1] * v.y + m[0][2] * v.z, m[1][0] * v.x + m[1][1] * v.y + m[1][2] * v.z,
                m[2][0] * v.x + m[2][1] * v.y + m[2][2] * v.z};
    }
    Mat3 operator*(const Mat3& o) const;
    double det() const;
    bool identity() const;
};
Mat3 rotation(const Vec3& axis, double degrees);  // right-handed about a unit axis
Mat3 scale(const Vec3& s);

// p -> pivot + m * (p - pivot) + move, for every plane point (kept clockwise when m mirrors).
// False, leaving the brush unchanged, if the result is degenerate.
bool transformBrush(Brush& b, const Mat3& m, const Vec3& pivot, const Vec3& move);
// A point entity: the origin as above; "angles" turned by the rotation part, "modelscale" by a
// uniform scale, trigger_radius "radius"/"height" by the scale. Pure moves only touch the origin.
void transformEntity(Entity& e, const Mat3& m, const Vec3& pivot, const Vec3& move, bool rotates, const Vec3& scales);

// CoD angles (pitch yaw roll, degrees) <-> axis columns forward, left, up.
Mat3 anglesToAxis(const Vec3& angles);
Vec3 axisToAngles(const Mat3& axis);

}  // namespace xform
