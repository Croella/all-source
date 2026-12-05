#include "transform.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace xform {
namespace {
constexpr double kPi = 3.14159265358979323846;

// Rotating by 90 degrees leaves 1e-14 noise; keep integer coordinates integer.
double clean(double v) {
    const double r = std::round(v);
    if (std::fabs(v - r) < 1e-6) return r == 0 ? 0.0 : r;
    const double r4 = std::round(v * 1e4) / 1e4;
    return std::fabs(v - r4) < 1e-9 ? r4 : v;
}

std::string fmt3(const Vec3& v) {
    char buf[96];
    std::snprintf(buf, sizeof buf, "%.6g %.6g %.6g", clean(v.x), clean(v.y), clean(v.z));
    return buf;
}

std::string fmt1(double v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.6g", clean(v));
    return buf;
}
}  // namespace

Mat3 Mat3::operator*(const Mat3& o) const {
    Mat3 r;
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++) r.m[i][j] = m[i][0] * o.m[0][j] + m[i][1] * o.m[1][j] + m[i][2] * o.m[2][j];
    return r;
}

double Mat3::det() const {
    return m[0][0] * (m[1][1] * m[2][2] - m[1][2] * m[2][1]) - m[0][1] * (m[1][0] * m[2][2] - m[1][2] * m[2][0]) +
           m[0][2] * (m[1][0] * m[2][1] - m[1][1] * m[2][0]);
}

bool Mat3::identity() const {
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            if (std::fabs(m[i][j] - (i == j ? 1.0 : 0.0)) > 1e-12) return false;
    return true;
}

Mat3 rotation(const Vec3& a, double degrees) {
    const double t = degrees * kPi / 180, c = std::cos(t), s = std::sin(t), k = 1 - c;
    Mat3 r;
    r.m[0][0] = c + a.x * a.x * k, r.m[0][1] = a.x * a.y * k - a.z * s, r.m[0][2] = a.x * a.z * k + a.y * s;
    r.m[1][0] = a.y * a.x * k + a.z * s, r.m[1][1] = c + a.y * a.y * k, r.m[1][2] = a.y * a.z * k - a.x * s;
    r.m[2][0] = a.z * a.x * k - a.y * s, r.m[2][1] = a.z * a.y * k + a.x * s, r.m[2][2] = c + a.z * a.z * k;
    for (auto& row : r.m)
        for (double& v : row) v = clean(v);
    return r;
}

Mat3 scale(const Vec3& s) {
    Mat3 r;
    r.m[0][0] = s.x, r.m[1][1] = s.y, r.m[2][2] = s.z;
    return r;
}

bool transformBrush(Brush& b, const Mat3& m, const Vec3& pivot, const Vec3& move) {
    if (m.identity()) {
        b.translate(move);
        return true;
    }
    Brush next = b;
    const bool mirrors = m.det() < 0;
    for (Face& f : next.faces) {
        for (Vec3& p : f.p) {
            Vec3 q = pivot + m * (p - pivot) + move;
            p = {clean(q.x), clean(q.y), clean(q.z)};
        }
        if (mirrors) std::swap(f.p[1], f.p[2]);
    }
    if (!next.rebuild()) return false;
    b = std::move(next);
    return true;
}

Mat3 anglesToAxis(const Vec3& ang) {
    const double p = ang.x * kPi / 180, y = ang.y * kPi / 180, ro = ang.z * kPi / 180;
    const double sp = std::sin(p), cp = std::cos(p), sy = std::sin(y), cy = std::cos(y), sr = std::sin(ro), cr = std::cos(ro);
    const Vec3 fwd{cp * cy, cp * sy, -sp};
    const Vec3 left{sr * sp * cy - cr * sy, sr * sp * sy + cr * cy, sr * cp};
    const Vec3 up{cr * sp * cy + sr * sy, cr * sp * sy - sr * cy, cr * cp};
    Mat3 r;
    for (int i = 0; i < 3; i++) r.m[i][0] = fwd[i], r.m[i][1] = left[i], r.m[i][2] = up[i];
    return r;
}

Vec3 axisToAngles(const Mat3& a) {
    const Vec3 fwd{a.m[0][0], a.m[1][0], a.m[2][0]}, left{a.m[0][1], a.m[1][1], a.m[2][1]}, up{a.m[0][2], a.m[1][2], a.m[2][2]};
    Vec3 r;
    const double h = std::hypot(fwd.x, fwd.y);
    if (h > 1e-6) {
        r.y = std::atan2(fwd.y, fwd.x);
        r.x = std::atan2(-fwd.z, h);
        r.z = std::atan2(left.z, up.z);
    } else {  // straight up / down: the roll folds into the yaw
        r.y = std::atan2(-left.x, left.y);
        r.x = fwd.z > 0 ? -kPi / 2 : kPi / 2;
        r.z = 0;
    }
    return r * (180 / kPi);
}

void transformEntity(Entity& e, const Mat3& m, const Vec3& pivot, const Vec3& move, bool rotates, const Vec3& scales) {
    Vec3 o;
    e.origin(o);
    e.setOrigin(pivot + m * (o - pivot) + move);
    // The origin string through the same cleanup as the angles (no 1e-14 noise after rotating).
    Vec3 n;
    if (e.origin(n)) e.set("origin", fmt3(n));
    if (rotates) {
        Vec3 ang;
        if (const std::string* s = e.find("angles")) std::sscanf(s->c_str(), "%lf %lf %lf", &ang.x, &ang.y, &ang.z);
        else if (const std::string* y = e.find("angle")) ang.y = std::atof(y->c_str());
        // The rotation alone (a mirrored or scaled matrix isn't an orientation).
        const Vec3 out = axisToAngles(m * anglesToAxis(ang));
        if (e.find("angle") && !e.find("angles") && std::fabs(clean(out.x)) < 1e-6 && std::fabs(clean(out.z)) < 1e-6) {
            e.set("angle", fmt1(out.y));
        } else {
            e.kv.erase(std::remove_if(e.kv.begin(), e.kv.end(), [](const KeyValue& k) { return k.key == "angle"; }), e.kv.end());
            e.set("angles", fmt3(out));
        }
    }
    const bool scaled = scales.x != 1 || scales.y != 1 || scales.z != 1;
    if (!scaled) return;
    if (const std::string* model = e.find("model"); model && !model->empty() && (*model)[0] != '*') {
        // Models only scale uniformly: an axis / plane scale uses the factor that changed the most
        // (S then Z makes the model bigger instead of being ignored).
        double k = 1.0;
        for (int i = 0; i < 3; i++) {
            const double f = std::fabs(scales[i]);
            if (f > 0 && std::fabs(std::log(f)) > std::fabs(std::log(k))) k = f;
        }
        const std::string* s = e.find("modelscale");
        double cur = s ? std::atof(s->c_str()) : 1.0;
        if (!(cur > 0)) cur = 1.0;
        const double next = std::max(0.001, cur * k);
        if (std::fabs(next - 1.0) < 1e-6) e.kv.erase(std::remove_if(e.kv.begin(), e.kv.end(), [](const KeyValue& kv) { return kv.key == "modelscale"; }), e.kv.end());
        else e.set("modelscale", fmt1(next));
    }
    if (e.classname() == "trigger_radius") {
        const std::string* r = e.find("radius");
        const std::string* h = e.find("height");
        const double rad = r ? std::atof(r->c_str()) : 64, ht = h ? std::atof(h->c_str()) : 128;
        e.set("radius", fmt1(std::max(1.0, std::round(rad * std::max(std::fabs(scales.x), std::fabs(scales.y))))));
        e.set("height", fmt1(std::max(1.0, std::round(ht * std::fabs(scales.z)))));
    }
}

}  // namespace xform
