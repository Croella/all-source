#include "glass.h"
#include <algorithm>
#include <cctype>
#include <cmath>

namespace glass {

namespace {

std::string lowerName(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    if (s.rfind("wc/", 0) == 0) s = s.substr(3);
    return s;
}

double polyArea(const std::vector<Vec3>& w, const Vec3& n) {
    Vec3 acc{};
    for (size_t i = 0; i < w.size(); i++) acc = acc + cross(w[i], w[(i + 1) % w.size()]);
    return std::fabs(dot(acc, n)) * 0.5;
}

// Rotation matrix with columns x, y, z (local -> world) to a quaternion (x y z w).
void toQuat(const Vec3& x, const Vec3& y, const Vec3& z, float q[4]) {
    const double m00 = x.x, m10 = x.y, m20 = x.z;
    const double m01 = y.x, m11 = y.y, m21 = y.z;
    const double m02 = z.x, m12 = z.y, m22 = z.z;
    const double tr = m00 + m11 + m22;
    double qx, qy, qz, qw;
    if (tr > 0) {
        const double s = std::sqrt(tr + 1.0) * 2;
        qw = 0.25 * s, qx = (m21 - m12) / s, qy = (m02 - m20) / s, qz = (m10 - m01) / s;
    } else if (m00 > m11 && m00 > m22) {
        const double s = std::sqrt(1.0 + m00 - m11 - m22) * 2;
        qw = (m21 - m12) / s, qx = 0.25 * s, qy = (m01 + m10) / s, qz = (m02 + m20) / s;
    } else if (m11 > m22) {
        const double s = std::sqrt(1.0 + m11 - m00 - m22) * 2;
        qw = (m02 - m20) / s, qx = (m01 + m10) / s, qy = 0.25 * s, qz = (m12 + m21) / s;
    } else {
        const double s = std::sqrt(1.0 + m22 - m00 - m11) * 2;
        qw = (m10 - m01) / s, qx = (m02 + m20) / s, qy = (m12 + m21) / s, qz = 0.25 * s;
    }
    q[0] = static_cast<float>(qx), q[1] = static_cast<float>(qy), q[2] = static_cast<float>(qz), q[3] = static_cast<float>(qw);
}

}  // namespace

bool makePiece(const ::Brush& src, Piece& out, std::string* why) {
    auto fail = [&](const char* w) {
        if (why) *why = w;
        return false;
    };
    ::Brush b = src;
    if (!b.rebuild()) return fail("degenerate brush");
    // The pane: the biggest face, preferring non-caulk (glass) faces.
    int best = -1;
    double bestArea = 0;
    for (int pass = 0; pass < 2 && best < 0; pass++)
        for (size_t i = 0; i < b.faces.size(); i++) {
            const Face& f = b.faces[i];
            if (f.winding.size() < 3) continue;
            const std::string n = lowerName(f.material);
            if (pass == 0 && (n.find("caulk") != std::string::npos || n.find("nodraw") != std::string::npos)) continue;
            const double a = polyArea(f.winding, f.normal);
            if (a > bestArea) bestArea = a, best = static_cast<int>(i);
        }
    if (best < 0 || bestArea < 1) return fail("no pane face");
    const Face& pane = b.faces[best];
    const Vec3 z = normalize(pane.normal);
    // Depth along the normal: the brush's extent.
    double lo = 1e30, hi = -1e30;
    for (const Face& f : b.faces)
        for (const Vec3& p : f.winding) lo = std::min(lo, dot(p, z)), hi = std::max(hi, dot(p, z));
    const double mid = (lo + hi) * 0.5;
    out.halfThickness = static_cast<float>(std::max(0.03125, (hi - lo) * 0.5));
    // Outline on the middle plane.
    std::vector<Vec3> poly;
    for (const Vec3& p : pane.winding) poly.push_back(p - z * (dot(p, z) - mid));
    if (poly.size() > 64) return fail("more than 64 vertices");
    // Local x along the longest edge, y = z x x (right-handed, as stock).
    Vec3 x{};
    double longest = 0;
    for (size_t i = 0; i < poly.size(); i++) {
        const Vec3 e = poly[(i + 1) % poly.size()] - poly[i];
        if (length(e) > longest) longest = length(e), x = e;
    }
    x = normalize(x - z * dot(x, z));
    const Vec3 y = normalize(cross(z, x));
    // Area centroid.
    Vec3 c{};
    double area = 0;
    for (size_t i = 1; i + 1 < poly.size(); i++) {
        const double a = length(cross(poly[i] - poly[0], poly[i + 1] - poly[0])) * 0.5;
        c = c + (poly[0] + poly[i] + poly[i + 1]) * (a / 3);
        area += a;
    }
    if (area < 1) return fail("pane too small");
    c = c * (1 / area);
    // Vertices in 1/32 units, clockwise about +z.
    std::vector<std::array<double, 2>> lv;
    for (const Vec3& p : poly) lv.push_back({dot(p - c, x), dot(p - c, y)});
    double signedArea = 0;
    for (size_t i = 0; i < lv.size(); i++) {
        const auto& a = lv[i];
        const auto& bb = lv[(i + 1) % lv.size()];
        signedArea += a[0] * bb[1] - bb[0] * a[1];
    }
    if (signedArea > 0) std::reverse(lv.begin(), lv.end());
    out.verts.clear();
    double radius = 0;
    for (const auto& v : lv) {
        const double px = std::round(v[0] * 32), py = std::round(v[1] * 32);
        if (std::fabs(px) > 32767 || std::fabs(py) > 32767) return fail("wider than 2048 units");
        out.verts.push_back({static_cast<int16_t>(px), static_cast<int16_t>(py)});
        radius = std::max(radius, std::sqrt(v[0] * v[0] + v[1] * v[1]));
    }
    // The first vertex where stock starts: (-x, -y) corner first for quads.
    toQuat(x, y, z, out.quat);
    out.origin[0] = static_cast<float>(c.x), out.origin[1] = static_cast<float>(c.y), out.origin[2] = static_cast<float>(c.z);
    out.radius = static_cast<float>(radius);
    out.areaX2 = static_cast<float>(area * 2);
    // Texture mapping from the pane face's projection.
    float u0, v0, ux, vx, uy, vy;
    faceUV(pane, c, u0, v0);
    faceUV(pane, c + x, ux, vx);
    faceUV(pane, c + y, uy, vy);
    out.texOrigin[0] = u0 - std::floor(u0);
    out.texOrigin[1] = v0 - std::floor(v0);
    out.texVecs[0][0] = (ux - u0) / 32, out.texVecs[0][1] = (uy - u0) / 32;
    out.texVecs[1][0] = (vx - v0) / 32, out.texVecs[1][1] = (vy - v0) / 32;
    out.material = pane.material;
    return true;
}

bool isPiece(const ::Brush& b) {
    if (!b.breakableGlass()) return false;
    Piece p;
    return makePiece(b, p);
}

}  // namespace glass
