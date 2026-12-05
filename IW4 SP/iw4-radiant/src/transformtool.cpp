// Blender-style move / rotate / scale for brushes and point entities: the G / R / S modal keys in
// any view and the camera view's gizmo. The math is in transform.h.
#include "app.h"
#include <imgui_internal.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "transform.h"

namespace {
constexpr double kPi = 3.14159265358979323846;
constexpr float kGizmoPixels = 90;  // axis length on screen
const ImU32 kAxisCol[3] = {IM_COL32(236, 72, 86, 255), IM_COL32(132, 204, 52, 255), IM_COL32(64, 136, 244, 255)};
const ImU32 kHotCol = IM_COL32(255, 222, 64, 255);
const char* kAxisName = "XYZ";

// Gizmo handles: move axis 0-2, move plane (normal k) 3-5, move free 6, rotate 7-9, scale 10-12, scale all 13.
enum { kMoveAxis = 0, kMovePlane = 3, kMoveFree = 6, kRotAxis = 7, kScaleAxis = 10, kScaleAll = 13 };

Vec3 unit(int k) {
    Vec3 v;
    v[k] = 1;
    return v;
}

ImU32 withAlpha(ImU32 c, float a) { return (c & 0x00FFFFFF) | (static_cast<ImU32>(a * 255) << 24); }

float segDist(ImVec2 p, ImVec2 a, ImVec2 b) {
    const float dx = b.x - a.x, dy = b.y - a.y, l2 = dx * dx + dy * dy;
    float t = l2 > 0 ? ((p.x - a.x) * dx + (p.y - a.y) * dy) / l2 : 0;
    t = std::clamp(t, 0.0f, 1.0f);
    return std::hypot(p.x - (a.x + dx * t), p.y - (a.y + dy * t));
}

bool insideConvex(ImVec2 p, const std::vector<ImVec2>& poly) {
    int sign = 0;
    for (size_t i = 0; i < poly.size(); i++) {
        const ImVec2 a = poly[i], b = poly[(i + 1) % poly.size()];
        const float c = (b.x - a.x) * (p.y - a.y) - (b.y - a.y) * (p.x - a.x);
        const int s = c > 0 ? 1 : (c < 0 ? -1 : 0);
        if (s && sign && s != sign) return false;
        if (s) sign = s;
    }
    return true;
}

bool rayPlane(const Vec3& o, const Vec3& d, const Vec3& p, const Vec3& n, Vec3& hit) {
    const double dn = dot(d, n);
    if (std::fabs(dn) < 1e-9) return false;
    const double s = dot(p - o, n) / dn;
    if (s < 0 || s > 1e6) return false;
    hit = o + d * s;
    return true;
}

// Parameter along the line p + a*t closest to the ray o + d*s (a and d unit length).
bool rayLineT(const Vec3& o, const Vec3& d, const Vec3& p, const Vec3& a, double& t) {
    const Vec3 w = p - o;
    const double b = dot(a, d), denom = 1 - b * b;
    if (denom < 1e-4) return false;
    t = (b * dot(d, w) - dot(a, w)) / denom;
    return std::fabs(t) < 1e6;
}

bool rayBox(const Vec3& o, const Vec3& d, const AABB& b, double& tOut) {
    double t0 = 0, t1 = 1e30;
    for (int k = 0; k < 3; k++) {
        if (std::fabs(d[k]) < 1e-12) {
            if (o[k] < b.mins[k] || o[k] > b.maxs[k]) return false;
            continue;
        }
        double a = (b.mins[k] - o[k]) / d[k], c = (b.maxs[k] - o[k]) / d[k];
        if (a > c) std::swap(a, c);
        t0 = std::max(t0, a);
        t1 = std::min(t1, c);
        if (t0 > t1) return false;
    }
    tOut = t0;
    return true;
}

double screenAngle(ImVec2 c, ImVec2 m) { return std::atan2(-(m.y - c.y), m.x - c.x); }

enum Style { kArrow, kQuad, kDot, kRing, kBoxLine };
struct Part {
    int handle;
    Style style;
    ImU32 col;
    std::vector<ImVec2> pts;
    std::vector<char> front;  // rings: per point, on the camera's side of the pivot
};

void buildParts(const App::ViewProj& vp, const Vec3& pivot, int mode, std::vector<Part>& out) {
    out.clear();
    ImVec2 c;
    if (!vp.toScreen(pivot, c)) return;
    const double L = kGizmoPixels * vp.worldPerPixel(pivot);
    auto proj = [&](const Vec3& p, ImVec2& s) { return vp.toScreen(p, s); };
    if (mode == 1 || mode == 3) {
        const double len = mode == 1 ? 1.0 : 0.85;
        for (int k = 0; k < 3; k++) {
            ImVec2 e;
            if (!proj(pivot + unit(k) * (L * len), e)) continue;
            if (std::hypot(e.x - c.x, e.y - c.y) < 12) continue;  // pointing at the viewer
            out.push_back({(mode == 1 ? kMoveAxis : kScaleAxis) + k, mode == 1 ? kArrow : kBoxLine, kAxisCol[k], {c, e}, {}});
        }
    }
    if (mode == 1) {
        for (int k = 0; k < 3; k++) {
            const int i = (k + 1) % 3, j = (k + 2) % 3;
            Part q{kMovePlane + k, kQuad, kAxisCol[k], {}, {}};
            const double a = 0.22 * L, b = 0.42 * L;
            const Vec3 corners[4] = {unit(i) * a + unit(j) * a, unit(i) * b + unit(j) * a, unit(i) * b + unit(j) * b, unit(i) * a + unit(j) * b};
            bool ok = true;
            for (const Vec3& cn : corners) {
                ImVec2 s;
                if (!(ok = proj(pivot + cn, s))) break;
                q.pts.push_back(s);
            }
            if (!ok) continue;
            // Skips planes seen edge-on (a sliver that would steal the axis arrows' clicks).
            float area = 0;
            for (size_t n = 0; n < 4; n++) area += q.pts[n].x * q.pts[(n + 1) % 4].y - q.pts[(n + 1) % 4].x * q.pts[n].y;
            if (std::fabs(area) * 0.5f < 40) continue;
            out.push_back(std::move(q));
        }
        out.push_back({kMoveFree, kDot, IM_COL32(235, 235, 235, 255), {c}, {}});
    }
    if (mode == 3) out.push_back({kScaleAll, kDot, IM_COL32(235, 235, 235, 255), {c}, {}});
    if (mode == 2) {
        const Vec3 toEye = vp.ortho ? -vp.viewDir() : normalize(vp.eye - pivot);
        for (int k = 0; k < 3; k++) {
            const Vec3 a = unit((k + 1) % 3), b = unit((k + 2) % 3);
            Part ring{kRotAxis + k, kRing, kAxisCol[k], {}, {}};
            for (int n = 0; n <= 64; n++) {
                const double t = 2 * kPi * n / 64;
                const Vec3 off = (a * std::cos(t) + b * std::sin(t)) * L;
                ImVec2 s;
                if (!proj(pivot + off, s)) {
                    ring.pts.clear();
                    break;
                }
                ring.pts.push_back(s);
                ring.front.push_back(dot(off, toEye) > -1e-6 * L);
            }
            if (ring.pts.size() > 2) out.push_back(std::move(ring));
        }
    }
}
}  // namespace

// ---- views ------------------------------------------------------------------------------------

bool App::ViewProj::toScreen(const Vec3& p, ImVec2& out) const {
    if (ortho) {
        out = {pos.x + size.x * 0.5f + static_cast<float>((p[au] - cu) * zoom), pos.y + size.y * 0.5f - static_cast<float>((p[av] - cv) * zoom)};
        return true;
    }
    const Vec3 d = p - eye;
    const double z = dot(d, f);
    if (z < 1) return false;
    out = {pos.x + static_cast<float>((dot(d, r) / (z * ys * aspect) + 1) * 0.5 * size.x),
           pos.y + static_cast<float>((1 - dot(d, u) / (z * ys)) * 0.5 * size.y)};
    return true;
}

void App::ViewProj::ray(ImVec2 s, const Vec3& pivot, Vec3& o, Vec3& d) const {
    if (ortho) {
        Vec3 p = pivot;
        p[au] = cu + (s.x - (pos.x + size.x * 0.5f)) / zoom;
        p[av] = cv - (s.y - (pos.y + size.y * 0.5f)) / zoom;
        d = viewDir();
        o = p - d * 65536.0;
        return;
    }
    const double nx = ((s.x - pos.x) / size.x * 2 - 1) * ys * aspect, ny = (1 - (s.y - pos.y) / size.y * 2) * ys;
    o = eye;
    d = normalize(f + r * nx + u * ny);
}

Vec3 App::ViewProj::viewDir() const {
    if (!ortho) return f;
    Vec3 eu, ev;
    eu[au] = 1;
    ev[av] = 1;
    return -cross(eu, ev);  // Top: looking down -Z
}

double App::ViewProj::worldPerPixel(const Vec3& at) const {
    if (ortho) return 1.0 / zoom;
    const double z = std::max(1.0, dot(at - eye, f));
    return 2 * z * ys / std::max(1.0f, size.y);
}

App::ViewProj App::viewProj(int view) const {
    ViewProj vp;
    if (view < 0) {
        vp.pos = cameraRect.pos;
        vp.size = cameraRect.size;
        vp.eye = camera.pos;
        vp.f = camera.forward();
        vp.r = camera.right();
        vp.u = camera.up();
        vp.ys = std::tan(70.0 * kPi / 360.0);
        vp.aspect = vp.size.y > 0 ? vp.size.x / vp.size.y : 1.0;
    } else if (view < 3) {
        vp.ortho = true;
        vp.pos = gridRects[view].pos;
        vp.size = gridRects[view].size;
        vp.au = views[view].u, vp.av = views[view].v, vp.aw = views[view].w;
        vp.cu = views[view].centerU, vp.cv = views[view].centerV, vp.zoom = views[view].zoom;
    }
    vp.ok = vp.size.x > 8 && vp.size.y > 8;
    return vp;
}

int App::hoveredView() const {
    const ImGuiWindow* w = ImGui::GetCurrentContext()->HoveredWindow;
    if (!w) return -2;
    const ImVec2 m = ImGui::GetIO().MousePos;
    if (!std::strcmp(w->Name, "Camera")) return viewProj(-1).contains(m) ? -1 : -2;
    for (int i = 0; i < 3; i++)
        if (!std::strcmp(w->Name, views[i].title)) return viewProj(i).contains(m) ? i : -2;
    return -2;
}

bool App::xformBusy() const { return xf.op != XformOp::None || xformEndFrame >= ImGui::GetFrameCount() - 1; }

Sel App::pickInCamera(const Vec3& origin, const Vec3& dir) {
    double bestT = 1e30;
    Sel best{-1, -1};
    for (size_t e = 0; e < doc.ents.size(); e++) {
        const Entity& ent = doc.ents[e];
        for (size_t b = 0; b < ent.brushes.size(); b++) {
            double t;
            int face;
            if (rayBrush(ent.brushes[b], origin, dir, t, face) && t < bestT) {
                bestT = t;
                best = {static_cast<int>(e), static_cast<int>(b)};
            }
        }
        double t;
        if (e != 0 && ent.brushes.empty() && rayBox(origin, dir, pointEntityBounds(ent), t) && t < bestT) {
            bestT = t;
            best = {static_cast<int>(e), -1};
        }
    }
    return best;
}

FaceSel App::pickFaceInCamera(const Vec3& origin, const Vec3& dir) {
    double bestT = 1e30;
    FaceSel best{-1, -1, -1};
    for (size_t e = 0; e < doc.ents.size(); e++) {
        const Entity& ent = doc.ents[e];
        for (size_t b = 0; b < ent.brushes.size(); b++) {
            double t;
            int face;
            if (rayBrush(ent.brushes[b], origin, dir, t, face) && face >= 0 && t < bestT) {
                bestT = t;
                best = {static_cast<int>(e), static_cast<int>(b), face};
            }
        }
    }
    return best;
}

// ---- the transform ----------------------------------------------------------------------------

void App::beginXform(XformOp op, bool modal, int view, int handle) {
    if (doc.sel.empty()) return;
    xf = XformState{};
    xf.op = op;
    xf.modal = modal;
    xf.view = view;
    xf.handle = handle;
    xf.startMouse = ImGui::GetIO().MousePos;
    xf.startBounds = doc.selectionBounds();
    if (doc.sel.size() == 1 && doc.sel[0].brush < 0) doc.ents[doc.sel[0].ent].origin(xf.pivot);
    else xf.pivot = xf.startBounds.center();
    for (const Sel& s : doc.sel) {
        if (s.ent < 0 || s.ent >= static_cast<int>(doc.ents.size())) continue;
        if (s.brush < 0 && s.ent == 0) continue;  // worldspawn itself never moves
        XformBase b{s, {}, {}};
        if (s.brush >= 0) b.brush = doc.ents[s.ent].brushes[s.brush];
        else b.ent = doc.ents[s.ent];
        xf.bases.push_back(std::move(b));
    }
    if (xf.bases.empty()) {
        xf.op = XformOp::None;
        return;
    }
    auto only = [&](int k) {
        xf.mask[0] = xf.mask[1] = xf.mask[2] = false;
        xf.mask[k] = true;
        xf.constraint = 1;
    };
    if (handle >= kMoveAxis && handle < kMoveAxis + 3) only(handle - kMoveAxis);
    else if (handle >= kMovePlane && handle < kMovePlane + 3) {
        xf.mask[0] = xf.mask[1] = xf.mask[2] = true;
        xf.mask[handle - kMovePlane] = false;
        xf.constraint = 2;
    } else if (handle >= kRotAxis && handle < kRotAxis + 3) only(handle - kRotAxis);
    else if (handle >= kScaleAxis && handle < kScaleAxis + 3) only(handle - kScaleAxis);
    else if (modal && op == XformOp::Rotate && view < 0) only(2);  // camera: turn about Z (Z again = the view axis)
}

void App::restoreXformBases() {
    for (const XformBase& b : xf.bases) {
        if (b.sel.brush >= 0) doc.ents[b.sel.ent].brushes[b.sel.brush] = b.brush;
        else doc.ents[b.sel.ent] = b.ent;
    }
    doc.touch();
}

void App::cancelXform() {
    if (xf.op == XformOp::None) return;
    if (xf.cloned) {
        doc.undo();  // back to before the copies (and their selection)
    } else if (xf.changed) {
        restoreXformBases();
        doc.dropLastUndo();
    }
    xf.op = XformOp::None;
    xformEndFrame = ImGui::GetFrameCount();
}

void App::commitXform() {
    if (xf.op == XformOp::None) return;
    if (xf.changed) {
        AABB b = doc.selectionBounds();
        if (b.valid()) {
            workMin = b.mins;
            workMax = b.maxs;
        }
    }
    xf.op = XformOp::None;
    xformEndFrame = ImGui::GetFrameCount();
}

bool App::applyXform() {
    const ViewProj vp = viewProj(xf.view);
    if (!vp.ok) return false;
    ImGuiIO& io = ImGui::GetIO();
    const ImVec2 mouse = io.MousePos;
    const bool snap = !io.KeyCtrl;
    const int nAxes = xf.mask[0] + xf.mask[1] + xf.mask[2];
    int firstAxis = 0;
    while (firstAxis < 2 && !xf.mask[firstAxis]) firstAxis++;
    char* endp = nullptr;
    const double typed = xf.typed.empty() ? 0 : std::strtod(xf.typed.c_str(), &endp);
    const bool hasTyped = !xf.typed.empty() && endp && *endp == 0;

    xform::Mat3 m;
    Vec3 move, scales{1, 1, 1};
    bool rotates = false;
    ImVec2 pivotS;
    const bool pivotOnScreen = vp.toScreen(xf.pivot, pivotS);

    if (xf.op == XformOp::Move) {
        if (hasTyped) {
            move[firstAxis] = typed;
        } else {
            Vec3 o0, d0, o1, d1;
            vp.ray(xf.startMouse, xf.pivot, o0, d0);
            vp.ray(mouse, xf.pivot, o1, d1);
            bool done = false;
            if (nAxes == 1) {
                const Vec3 a = unit(firstAxis);
                double t0, t1;
                if (length(cross(a, d1)) > 0.08 && rayLineT(o0, d0, xf.pivot, a, t0) && rayLineT(o1, d1, xf.pivot, a, t1)) {
                    move = a * (t1 - t0);
                } else {  // the axis points into the screen: vertical mouse motion moves along it
                    move = a * (-(mouse.y - xf.startMouse.y) * vp.worldPerPixel(xf.pivot));
                }
                done = true;
            } else if (nAxes == 2) {
                int k = 0;
                while (xf.mask[k]) k++;
                const Vec3 n = unit(k);
                Vec3 h0, h1;
                if (std::fabs(dot(n, d1)) > 0.12 && rayPlane(o0, d0, xf.pivot, n, h0) && rayPlane(o1, d1, xf.pivot, n, h1)) {
                    move = h1 - h0;
                    move[k] = 0;
                    done = true;
                }
            }
            if (!done) {  // free (or an edge-on plane): in the view plane through the pivot
                Vec3 h0, h1;
                const Vec3 n = vp.viewDir();
                if (rayPlane(o0, d0, xf.pivot, n, h0) && rayPlane(o1, d1, xf.pivot, n, h1)) move = h1 - h0;
                for (int k = 0; k < 3; k++)
                    if (!xf.mask[k]) move[k] = 0;
            }
            if (snap)
                for (int k = 0; k < 3; k++) move[k] = snapTo(move[k], gridSize);
        }
    } else if (xf.op == XformOp::Rotate) {
        rotates = true;
        Vec3 axis = nAxes == 1 ? unit(firstAxis) : -vp.viewDir();
        double deg;
        if (hasTyped) {
            deg = typed;
        } else {
            if (pivotOnScreen) {
                const double a = screenAngle(pivotS, mouse);
                if (!xf.angleInit) {
                    xf.lastAngle = screenAngle(pivotS, xf.startMouse);
                    xf.angleInit = true;
                }
                double d = a - xf.lastAngle;
                while (d > kPi) d -= 2 * kPi;
                while (d < -kPi) d += 2 * kPi;
                if (std::hypot(mouse.x - pivotS.x, mouse.y - pivotS.y) > 4) {  // too close to the pivot to tell
                    xf.angle += d;
                    xf.lastAngle = a;
                }
            } else {
                xf.angle = (mouse.x - xf.startMouse.x) * 0.01;
            }
            // Counter-clockwise on screen turns about the axis pointing out of the screen.
            const Vec3 toEye = vp.ortho ? -vp.viewDir() : normalize(vp.eye - xf.pivot);
            deg = xf.angle * 180 / kPi * (dot(axis, toEye) >= 0 ? 1 : -1);
            if (snap) deg = snapTo(deg, 15);
        }
        m = xform::rotation(axis, deg);
    } else if (xf.op == XformOp::Scale) {
        double f = 1;
        if (hasTyped) {
            f = typed;
        } else if (xf.handle == kScaleAll && !xf.modal) {
            f = std::max(0.01, 1 + ((mouse.x - xf.startMouse.x) - (mouse.y - xf.startMouse.y)) / 120.0);
        } else if (xf.handle >= kScaleAxis && xf.handle < kScaleAxis + 3 && pivotOnScreen) {
            ImVec2 e;
            if (vp.toScreen(xf.pivot + unit(firstAxis) * 10.0, e)) {
                const float dx = e.x - pivotS.x, dy = e.y - pivotS.y, l = std::hypot(dx, dy);
                if (l > 1e-3) {
                    const float s0 = ((xf.startMouse.x - pivotS.x) * dx + (xf.startMouse.y - pivotS.y) * dy) / l;
                    const float s1 = ((mouse.x - pivotS.x) * dx + (mouse.y - pivotS.y) * dy) / l;
                    f = std::max(0.01, static_cast<double>(s1) / std::max(8.0f, s0));
                }
            }
        } else if (pivotOnScreen) {
            const double d0 = std::max(8.0f, std::hypot(xf.startMouse.x - pivotS.x, xf.startMouse.y - pivotS.y));
            f = std::max(0.01, std::hypot(mouse.x - pivotS.x, mouse.y - pivotS.y) / d0);
        }
        const bool anyBrush = std::any_of(xf.bases.begin(), xf.bases.end(), [](const XformBase& b) { return b.sel.brush >= 0; });
        for (int k = 0; k < 3; k++) {
            if (!xf.mask[k]) continue;
            double fk = f;
            const double size = xf.startBounds.maxs[k] - xf.startBounds.mins[k];
            if (snap && !hasTyped) {
                // Brushes: the selection's size stays a multiple of the grid. Entities: 0.1 steps.
                if (anyBrush && size >= 1) fk = std::max(gridSize, snapTo(size * f, gridSize)) / size;
                else fk = std::max(0.1, snapTo(f, 0.1));
            }
            scales[k] = fk;
        }
        m = xform::scale(scales);
    }

    if (!xf.changed && m.identity() && move.x == 0 && move.y == 0 && move.z == 0) return true;
    // Everything from the starting copies, so nothing drifts; a brush that would collapse holds the last valid state.
    std::vector<Brush> brushes;
    for (const XformBase& b : xf.bases) {
        if (b.sel.brush < 0) continue;
        Brush nb = b.brush;
        if (!xform::transformBrush(nb, m, xf.pivot, move)) return false;
        brushes.push_back(std::move(nb));
    }
    if (!xf.changed) {
        doc.pushUndo();
        xf.changed = true;
    }
    size_t i = 0;
    for (const XformBase& b : xf.bases) {
        if (b.sel.brush >= 0) {
            doc.ents[b.sel.ent].brushes[b.sel.brush] = std::move(brushes[i++]);
        } else {
            Entity e = b.ent;
            xform::transformEntity(e, m, xf.pivot, move, rotates, scales);
            doc.ents[b.sel.ent] = std::move(e);
        }
    }
    doc.touch();
    return true;
}

void App::updateXform() {
    ImGuiIO& io = ImGui::GetIO();
    if (rmbBlocked && !ImGui::IsMouseDown(ImGuiMouseButton_Right)) rmbBlocked = false;
    if (xf.op == XformOp::None) return;
    // The selection changed under the tool (undo from a menu, a file opened...): drop it as is.
    bool stale = xf.bases.size() > doc.sel.size();
    for (const XformBase& b : xf.bases) {
        if (stale) break;
        stale = b.sel.ent >= static_cast<int>(doc.ents.size()) ||
                (b.sel.brush >= 0 && b.sel.brush >= static_cast<int>(doc.ents[b.sel.ent].brushes.size())) || !doc.isSelected(b.sel);
    }
    if (stale) {
        xf.op = XformOp::None;
        return;
    }

    if (xf.modal) {
        if (ImGui::IsKeyPressed(ImGuiKey_Escape, false)) return cancelXform();
        if (ImGui::IsMouseClicked(ImGuiMouseButton_Right)) {
            rmbBlocked = true;
            return cancelXform();
        }
        // G / R / S switch the operation (starting over from the original state).
        const struct { ImGuiKey key; XformOp op; } keys[] = {{ImGuiKey_G, XformOp::Move}, {ImGuiKey_R, XformOp::Rotate}, {ImGuiKey_S, XformOp::Scale}};
        for (const auto& k : keys) {
            if (!io.KeyCtrl && ImGui::IsKeyPressed(k.key, false) && k.op != xf.op) {
                const int view = xf.view;
                const ImVec2 start = xf.startMouse;
                const bool changed = xf.changed, cloned = xf.cloned;
                if (changed) restoreXformBases();
                beginXform(k.op, true, view, -1);
                xf.startMouse = start;
                xf.changed = changed;
                xf.cloned = cloned;
                break;
            }
        }
        for (int k = 0; k < 3; k++) {
            if (!ImGui::IsKeyPressed(static_cast<ImGuiKey>(ImGuiKey_X + k), false) || io.KeyCtrl) continue;
            const bool plane = io.KeyShift && xf.op != XformOp::Rotate;
            const bool same = plane ? (xf.constraint == 2 && !xf.mask[k]) : (xf.constraint == 1 && xf.mask[k]);
            for (int j = 0; j < 3; j++) xf.mask[j] = same ? true : (plane ? j != k : j == k);
            xf.constraint = same ? 0 : (plane ? 2 : 1);
        }
        // A typed value (the constrained axis, degrees, or a factor) replaces the mouse.
        for (ImWchar c : io.InputQueueCharacters) {
            if ((c >= '0' && c <= '9') || c == '.') xf.typed += static_cast<char>(c);
            else if (c == '-') xf.typed = (!xf.typed.empty() && xf.typed[0] == '-') ? xf.typed.substr(1) : "-" + xf.typed;
        }
        if (ImGui::IsKeyPressed(ImGuiKey_Backspace, true) && !xf.typed.empty()) xf.typed.pop_back();
    } else if (ImGui::IsKeyPressed(ImGuiKey_Escape, false) || ImGui::IsMouseClicked(ImGuiMouseButton_Right)) {
        if (ImGui::IsMouseClicked(ImGuiMouseButton_Right)) rmbBlocked = true;
        return cancelXform();
    }

    applyXform();

    if (xf.modal) {
        if (ImGui::IsMouseClicked(ImGuiMouseButton_Left) || ImGui::IsKeyPressed(ImGuiKey_Enter, false) ||
            ImGui::IsKeyPressed(ImGuiKey_KeypadEnter, false) || ImGui::IsKeyPressed(ImGuiKey_Space, false))
            commitXform();
    } else if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
        commitXform();
    }
}

// ---- drawing ----------------------------------------------------------------------------------

int App::gizmoHit(const ViewProj& vp, ImVec2 mouse) {
    if (gizmoMode == 0 || doc.sel.empty() || !vp.contains(mouse)) return -1;
    Vec3 pivot;
    if (doc.sel.size() == 1 && doc.sel[0].brush < 0) doc.ents[doc.sel[0].ent].origin(pivot);
    else pivot = doc.selectionBounds().center();
    std::vector<Part> parts;
    buildParts(vp, pivot, gizmoMode, parts);
    int best = -1;
    float bestD = 1e9f;
    for (const Part& p : parts) {
        float d = 1e9f;
        if (p.style == kDot) d = std::hypot(mouse.x - p.pts[0].x, mouse.y - p.pts[0].y) - 5;
        else if (p.style == kQuad) d = insideConvex(mouse, p.pts) ? 0.5f : 1e9f;
        else if (p.style == kRing) {
            for (size_t i = 0; i + 1 < p.pts.size(); i++) d = std::min(d, segDist(mouse, p.pts[i], p.pts[i + 1]) + (p.front[i] ? 0 : 2));
        } else {
            d = segDist(mouse, p.pts[0], p.pts[1]);
            d = std::min(d, std::hypot(mouse.x - p.pts[1].x, mouse.y - p.pts[1].y) - 4);  // the arrow head / box
        }
        if (d < 7 && d < bestD) {
            bestD = d;
            best = p.handle;
        }
    }
    return best;
}

void App::drawGizmo(ImDrawList* dl, const ViewProj& vp) {
    if (gizmoMode == 0 || doc.sel.empty()) return;
    const bool active = xf.op != XformOp::None;
    if (active && (xf.modal || xf.view != -1)) return;  // the overlay shows a modal transform
    Vec3 pivot = xf.pivot;
    if (!active) {
        if (doc.sel.size() == 1 && doc.sel[0].brush < 0) doc.ents[doc.sel[0].ent].origin(pivot);
        else pivot = doc.selectionBounds().center();
    }
    std::vector<Part> parts;
    buildParts(vp, pivot, gizmoMode, parts);
    const int hot = active ? xf.handle : gizmoHot;
    for (const Part& p : parts) {
        if (active && p.handle != hot && p.style != kDot) continue;  // while dragging: just the grabbed handle
        const bool isHot = p.handle == hot;
        const ImU32 col = isHot ? kHotCol : p.col;
        switch (p.style) {
        case kArrow: {
            const ImVec2 a = p.pts[0], b = p.pts[1];
            const float dx = b.x - a.x, dy = b.y - a.y, l = std::hypot(dx, dy), ux = dx / l, uy = dy / l;
            dl->AddLine(a, {b.x - ux * 10, b.y - uy * 10}, col, isHot ? 3.5f : 2.5f);
            dl->AddTriangleFilled({b.x + ux * 4, b.y + uy * 4}, {b.x - ux * 12 - uy * 6, b.y - uy * 12 + ux * 6}, {b.x - ux * 12 + uy * 6, b.y - uy * 12 - ux * 6}, col);
            break;
        }
        case kBoxLine: {
            const ImVec2 a = p.pts[0], b = p.pts[1];
            dl->AddLine(a, b, col, isHot ? 3.5f : 2.5f);
            dl->AddRectFilled({b.x - 5, b.y - 5}, {b.x + 5, b.y + 5}, col);
            break;
        }
        case kQuad:
            dl->AddConvexPolyFilled(p.pts.data(), 4, withAlpha(col, isHot ? 0.7f : 0.35f));
            dl->AddPolyline(p.pts.data(), 4, withAlpha(col, 0.9f), ImDrawFlags_Closed, 1.0f);
            break;
        case kDot:
            if (p.handle == kMoveFree) dl->AddCircle(p.pts[0], 7, isHot ? kHotCol : p.col, 20, isHot ? 3.0f : 2.0f);
            else dl->AddCircleFilled(p.pts[0], 6, isHot ? kHotCol : p.col, 16);
            break;
        case kRing:
            for (size_t i = 0; i + 1 < p.pts.size(); i++)
                dl->AddLine(p.pts[i], p.pts[i + 1], p.front[i] || isHot ? col : withAlpha(col, 0.3f), isHot ? 3.5f : (p.front[i] ? 2.5f : 1.5f));
            break;
        }
    }
}

void App::drawXformOverlay() {
    if (xf.op == XformOp::None) return;
    const ViewProj vp = viewProj(xf.view);
    if (!vp.ok) return;
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    dl->PushClipRect(vp.pos, {vp.pos.x + vp.size.x, vp.pos.y + vp.size.y}, true);
    // Constraint guide lines through the pivot.
    for (int k = 0; k < 3 && xf.constraint != 0; k++) {
        if (!xf.mask[k]) continue;
        const double L = 4000 * vp.worldPerPixel(xf.pivot);
        Vec3 pa = xf.pivot - unit(k) * L, pb = xf.pivot + unit(k) * L;
        if (!vp.ortho) {  // clip the ends to stay in front of the camera
            const double z0 = dot(xf.pivot - vp.eye, vp.f);
            for (Vec3* p : {&pa, &pb}) {
                const double z = dot(*p - vp.eye, vp.f);
                if (z < 2 && z0 > 2) *p = xf.pivot + (*p - xf.pivot) * ((z0 - 2) / (z0 - z));
            }
        }
        ImVec2 a, b;
        if (vp.toScreen(pa, a) && vp.toScreen(pb, b)) dl->AddLine(a, b, withAlpha(kAxisCol[k], 0.8f), 1.5f);
    }
    ImVec2 ps;
    if (xf.modal && xf.op != XformOp::Move && vp.toScreen(xf.pivot, ps)) {  // Blender's dashed line to the pivot
        const ImVec2 m = ImGui::GetIO().MousePos;
        const float l = std::hypot(m.x - ps.x, m.y - ps.y);
        for (float t = 0; t < l; t += 10) {
            const float t1 = std::min(l, t + 5);
            dl->AddLine({ps.x + (m.x - ps.x) * t / l, ps.y + (m.y - ps.y) * t / l}, {ps.x + (m.x - ps.x) * t1 / l, ps.y + (m.y - ps.y) * t1 / l},
                        IM_COL32(255, 255, 255, 200), 1.0f);
        }
        dl->AddCircleFilled(ps, 3, IM_COL32(255, 255, 255, 230));
    }

    // Status: what is happening and the current amount.
    std::string axes;
    if (xf.constraint == 1)
        for (int k = 0; k < 3; k++) axes += xf.mask[k] ? std::string(" along ") + kAxisName[k] : "";
    else if (xf.constraint == 2)
        for (int k = 0; k < 3; k++) axes += !xf.mask[k] ? std::string(" in the plane without ") + kAxisName[k] : "";
    char amount[96] = "";
    if (!xf.bases.empty()) {
        const XformBase& b0 = xf.bases[0];
        if (xf.op == XformOp::Move) {
            Vec3 now, was;
            if (b0.sel.brush >= 0) {
                now = doc.ents[b0.sel.ent].brushes[b0.sel.brush].bounds.mins;
                was = b0.brush.bounds.mins;
            } else {
                doc.ents[b0.sel.ent].origin(now);
                b0.ent.origin(was);
            }
            std::snprintf(amount, sizeof amount, "D: %g %g %g", now.x - was.x, now.y - was.y, now.z - was.z);
        } else if (xf.op == XformOp::Scale) {
            const AABB nb = doc.selectionBounds();
            const Vec3 s0 = xf.startBounds.maxs - xf.startBounds.mins, s1 = nb.maxs - nb.mins;
            std::snprintf(amount, sizeof amount, "size %g x %g x %g  (was %g x %g x %g)", s1.x, s1.y, s1.z, s0.x, s0.y, s0.z);
        }
    }
    const char* name = xf.op == XformOp::Move ? "Move" : xf.op == XformOp::Rotate ? "Rotate" : "Scale";
    char line[320];
    std::snprintf(line, sizeof line, "%s%s  %s%s%s", name, xf.op == XformOp::Rotate && xf.constraint != 1 ? " about the view axis" : axes.c_str(), amount,
                  xf.typed.empty() ? "" : "   typed: ", xf.typed.c_str());
    const char* help = xf.modal ? "X/Y/Z axis, Shift+X/Y/Z plane, type a value, Ctrl: no snap   LMB/Enter confirm, RMB/Esc cancel"
                                : "Ctrl: no snap   release to finish, RMB/Esc cancel";
    const ImVec2 at{vp.pos.x + 8, vp.pos.y + vp.size.y - 44};
    const ImVec2 sz = ImGui::CalcTextSize(help);
    dl->AddRectFilled({at.x - 4, at.y - 3}, {at.x + std::max(sz.x, ImGui::CalcTextSize(line).x) + 6, at.y + 38}, IM_COL32(0, 0, 0, 150), 3);
    dl->AddText(at, IM_COL32(255, 230, 120, 255), line);
    dl->AddText({at.x, at.y + 18}, IM_COL32(200, 200, 200, 255), help);
    dl->PopClipRect();
}
