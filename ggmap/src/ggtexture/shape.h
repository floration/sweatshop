// shape.h - the silhouettes hard surface panels are cut from: outlines with straight, chamfered or rounded corners,
// measured as exact distances so that every bevel around them has an even width.
#pragma once
#include "base.h"

enum ShapeKind { SH_BOX, SH_PILL, SH_SHOULDER, SH_WAIST, SH_TRI, SH_WEDGE, SH_ARCH, SH_CROSS, SH_ELL, SH_KEYED, SH_FRAME, SH_PIPE, SH_CYBER, SH_COUNT };
static const char* SHAPE_NAME[SH_COUNT] = { "Block", "Pill", "Shoulder", "Waist", "Triangle", "Wedge", "Arch", "Cross", "Bracket", "Keyed plate", "Ring frame", "Pipe", "Cyber plate" };
// what the two free sliders of each kind mean; null: not used
static const char* SHAPE_A[SH_COUNT] = { "Corner cut", nullptr, "Middle", "Middle", nullptr, "Top width", "Arch", "Arm width", "Thickness", "Tooth depth", "Thickness", "Pipe width", "Corner cut" };
static const char* SHAPE_B[SH_COUNT] = { nullptr, nullptr, "End height", "Waist height", nullptr, "Foot", nullptr, "Arm height", "Corner cut", "Tooth size", "Corner cut", "Bend at", "Notches" };
enum ShapeOp { OP_LEVEL, OP_RELIEF, OP_LINE, OP_COUNT };
static const char* OP_NAME[OP_COUNT] = { "Flat at a height", "Raise or sink", "Cut line" };
enum EdgeKind { EG_CHAMFER, EG_ROUND, EG_SOFT, EG_STEP, EG_COVE, EG_COUNT };
static const char* EDGE_NAME[EG_COUNT] = { "Chamfer", "Rounded", "Soft", "Step", "Cove" };

// 0 at the outline, 1 once d is a bevel width inside
static float edgeP(float d, float b, int kind) {
    if (d >= 0) return 0; float x = -d / std::max(b, .01f); if (x >= 1.12f) return 1;
    auto cham = [](float v) { const float k = .12f; if (v < k) return v < -k ? 0.f : (v + k) * (v + k) / (4 * k); if (v > 1 - k) { float u = 1 + k - v; return u < 0 ? 1.f : 1 - u * u / (4 * k); } return v; };
    switch (kind) {
    case EG_ROUND: { float u = 1 - sat(x); return sqrtf(std::max(0.f, 1 - u * u)); }
    case EG_SOFT: return smooth01(x);
    case EG_STEP: return .62f * smooth01(-d / 1.6f) + .38f * cham(x);
    case EG_COVE: { float u = sat(x); return 1 - sqrtf(std::max(0.f, 1 - u * u)); }
    default: return cham(x);
    }
}

struct Poly {
    struct P { float x, y, r; }; struct Seg { float ax, ay, dx, dy, il; }; struct Arc { float cx, cy, r, bx, by, cs, ux, uy, vx, vy; };
    std::vector<P> p; std::vector<Seg> s; std::vector<Arc> a; bool pill = false, ring = false, stroke = false; float hx = 0, hy = 0, th = 0;
    void add(float x, float y, float r) { if (!p.empty() && fabsf(p.back().x - x) + fabsf(p.back().y - y) < .02f) return; p.push_back({ x, y, r }); }
    void close() {   // rounds corners: every corner becomes an arc that shortens its two sides
        while (p.size() > 1 && fabsf(p.back().x - p[0].x) + fabsf(p.back().y - p[0].y) < .02f) p.pop_back(); int n = (int)p.size(); std::vector<P> in(n), out(n);
        for (int i = 0; i < n; i++) {
            P A = p[(i + n - 1) % n], B = p[i], C = p[(i + 1) % n]; in[i] = out[i] = B; float ux = A.x - B.x, uy = A.y - B.y, vx = C.x - B.x, vy = C.y - B.y, lu = len2(ux, uy), lv = len2(vx, vy); if (lu < .01f || lv < .01f) continue; ux /= lu; uy /= lu; vx /= lv; vy /= lv;
            float c = clampf(ux * vx + uy * vy, -1, 1), half = acosf(c) * .5f; if (B.r < .3f || half > 1.55f || half < .02f) continue; float tn = tanf(half), t = std::min(B.r / tn, std::min(lu, lv) * .498f), r = t * tn; float bx = ux + vx, by = uy + vy, bl = len2(bx, by); if (bl < 1e-4f) continue; bx /= bl; by /= bl; float k = r / sinf(half);
            Arc q; q.cx = B.x + bx * k; q.cy = B.y + by * k; q.r = r; q.bx = -bx; q.by = -by; q.cs = sinf(half); in[i] = { B.x + ux * t, B.y + uy * t, 0 }; out[i] = { B.x + vx * t, B.y + vy * t, 0 };
            q.ux = (in[i].x - q.cx) / r; q.uy = (in[i].y - q.cy) / r; q.vx = (out[i].x - q.cx) / r; q.vy = (out[i].y - q.cy) / r; a.push_back(q);
        }
        for (int i = 0; i < n; i++) { P A = out[i], B = in[(i + 1) % n]; float dx = B.x - A.x, dy = B.y - A.y, l = dx * dx + dy * dy; s.push_back({ A.x, A.y, dx, dy, l > 1e-6f ? 1 / l : 0 }); }
    }
    void path(float half) {   // the points are the middle line of a pipe instead of an outline; bends are rounded by their radius
        stroke = true; th = half; std::vector<P> q; int n = (int)p.size();
        for (int i = 0; i < n; i++) {
            if (i == 0 || i == n - 1 || p[i].r < .5f) { q.push_back(p[i]); continue; } P A = p[i - 1], B = p[i], C = p[i + 1]; float la = len2(A.x - B.x, A.y - B.y), lb = len2(C.x - B.x, C.y - B.y), R = std::min(B.r, std::min(la, lb) * .49f); if (R < .5f) { q.push_back(B); continue; }
            float ax = B.x + (A.x - B.x) * R / la, ay = B.y + (A.y - B.y) * R / la, cx = B.x + (C.x - B.x) * R / lb, cy = B.y + (C.y - B.y) * R / lb; for (int k = 0; k <= 8; k++) { float t = k / 8.f, u = 1 - t; q.push_back({ ax * u * u + 2 * B.x * u * t + cx * t * t, ay * u * u + 2 * B.y * u * t + cy * t * t, 0 }); }
        }
        for (size_t i = 0; i + 1 < q.size(); i++) { float dx = q[i + 1].x - q[i].x, dy = q[i + 1].y - q[i].y, l = dx * dx + dy * dy; s.push_back({ q[i].x, q[i].y, dx, dy, l > 1e-6f ? 1 / l : 0 }); }
    }
    float dist(float x, float y) const {
        if (pill) { float r = std::min(hx, hy), qx = std::max(fabsf(x) - hx + r, 0.f), qy = std::max(fabsf(y) - hy + r, 0.f); return len2(qx, qy) + std::min(std::max(fabsf(x) - hx + r, fabsf(y) - hy + r), 0.f) - r; }
        float m = 1e30f; bool in = false; for (auto& q : s) { float px = x - q.ax, py = y - q.ay, t = sat((px * q.dx + py * q.dy) * q.il), ex = px - q.dx * t, ey = py - q.dy * t; m = std::min(m, ex * ex + ey * ey); }
        if (stroke) return sqrtf(m) - th;
        for (size_t i = 0, j = p.size() - 1; i < p.size(); j = i++) if ((p[i].y > y) != (p[j].y > y) && x < (p[j].x - p[i].x) * (y - p[i].y) / (p[j].y - p[i].y) + p[i].x) in = !in;
        m = sqrtf(m);
        for (auto& q : a) { float vx = x - q.cx, vy = y - q.cy, l = len2(vx, vy); if (vx * q.bx + vy * q.by < q.cs * l - .01f) continue; m = std::min(m, fabsf(l - q.r)); if (in && l > q.r && vx * q.ux + vy * q.uy < q.r + .01f && vx * q.vx + vy * q.vy < q.r + .01f) in = false; else if (!in && l > q.r && vx * q.ux + vy * q.uy < q.r - .01f && vx * q.vx + vy * q.vy < q.r - .01f) in = true; }
        float d = in ? -m : m; if (ring) d = std::max(d, -d - th); return d;
    }
};
// runX, runY: the shape crosses the whole tile that way, so its ends go on past the edge instead of closing
static Poly makePoly(int kind, float w, float h, float A, float B, float round, int teeth, bool runX = false, bool runY = false) {
    Poly P; float hx = w / 2, hy = h / 2, m = std::min(hx, hy), r = round; P.hx = hx; P.hy = hy;
    auto box = [&](float c) { if (c < .5f) { P.add(-hx, -hy, r); P.add(hx, -hy, r); P.add(hx, hy, r); P.add(-hx, hy, r); } else { P.add(-hx + c, -hy, r); P.add(hx - c, -hy, r); P.add(hx, -hy + c, r); P.add(hx, hy - c, r); P.add(hx - c, hy, r); P.add(-hx + c, hy, r); P.add(-hx, hy - c, r); P.add(-hx, -hy + c, r); } };
    switch (kind) {
    case SH_PILL: P.pill = true; return P;
    case SH_SHOULDER: { float e = hy * clampf(B, .04f, 1), c = hx * A, k = std::min(hy - e, hx - c); P.add(-hx, -e, r); P.add(-c - k, -e, r); P.add(-c, -hy, r); P.add(c, -hy, r); P.add(c + k, -e, r); P.add(hx, -e, r); P.add(hx, e, r); P.add(c + k, e, r); P.add(c, hy, r); P.add(-c, hy, r); P.add(-c - k, e, r); P.add(-hx, e, r); break; }
    case SH_WAIST: { float e = hy * clampf(B, .04f, 1), c = hx * A * .9f, k = std::min(hy - e, hx - c); P.add(-hx, -hy, r); P.add(-c - k, -hy, r); P.add(-c, -e, r); P.add(c, -e, r); P.add(c + k, -hy, r); P.add(hx, -hy, r); P.add(hx, hy, r); P.add(c + k, hy, r); P.add(c, e, r); P.add(-c, e, r); P.add(-c - k, hy, r); P.add(-hx, hy, r); break; }
    case SH_TRI: P.add(-hx, -hy, r); P.add(hx, hy, r); P.add(-hx, hy, r); break;
    case SH_WEDGE: { float t = hx * A, f = hy - 2 * hy * B * .9f; P.add(-t, -hy, r); P.add(t, -hy, r); P.add(hx, f, r); P.add(hx, hy, r); P.add(-hx, hy, r); P.add(-hx, f, r); break; }
    case SH_ARCH: { float k = lerpf(r, std::min(hy, 2 * hx) * .998f, A); P.add(-hx, -hy, r); P.add(hx, -hy, k); P.add(hx, hy, k); P.add(-hx, hy, r); break; }
    case SH_CROSS: { float a = hx * clampf(A, .04f, 1), b = hy * clampf(B, .04f, 1); P.add(-a, -hy, r); P.add(a, -hy, r); P.add(a, -b, r); P.add(hx, -b, r); P.add(hx, b, r); P.add(a, b, r); P.add(a, hy, r); P.add(-a, hy, r); P.add(-a, b, r); P.add(-hx, b, r); P.add(-hx, -b, r); P.add(-a, -b, r); break; }
    case SH_ELL: { float t = std::max(3.f, m * clampf(A, .02f, .95f)), c = m * B, k = std::max(0.f, c - t * .586f); P.add(-hx, hy, r); P.add(-hx, -hy + c, r); P.add(-hx + c, -hy, r); P.add(hx, -hy, r); P.add(hx, -hy + t, r); P.add(-hx + t + k, -hy + t, r); P.add(-hx + t, -hy + t + k, r); P.add(-hx + t, hy, r); break; }
    case SH_KEYED: {   // teeth along the left and right sides
        int n = std::max(1, std::min(teeth, 8)); float t = hx * A * .5f, s = h / n, g = s * lerpf(.15f, .6f, B) * .5f, k = std::min(t * .5f, g * .5f);
        P.add(-hx, -hy, r); P.add(hx, -hy, r); for (int i = 0; i < n; i++) { float c = -hy + (i + .5f) * s; P.add(hx, c - g, r); P.add(hx - t, c - g + k, r); P.add(hx - t, c + g - k, r); P.add(hx, c + g, r); }
        P.add(hx, hy, r); P.add(-hx, hy, r); for (int i = n - 1; i >= 0; i--) { float c = -hy + (i + .5f) * s; P.add(-hx, c + g, r); P.add(-hx + t, c + g - k, r); P.add(-hx + t, c - g + k, r); P.add(-hx, c - g, r); } break; }
    case SH_PIPE: {   // teeth picks the route: 1 a slanted jog, 2 a square jog, 3 one elbow
        float R = std::max(1.f, m * clampf(A, .02f, 1)), y = hy - R, bx = lerpf(-hx, hx, clampf(B, .05f, .95f)); if (y < .5f) { P.add(-hx, 0, 0); P.add(hx, 0, 0); }
        else if (teeth >= 3) { float x1 = hx - R; P.add(-hx, -y, 0); P.add(x1, -y, r); P.add(x1, hy, 0); } else { float k = teeth == 2 ? 0 : std::min(y, std::min(bx + hx, hx - bx) * .95f); P.add(-hx, -y, 0); P.add(bx - k, -y, r); P.add(bx + k, y, r); P.add(hx, y, 0); }
        if (runX) { P.p.front().x -= 96; P.p.back().x += 96; } P.path(R); return P; }
    case SH_CYBER: {   // a plate with uneven corner cuts, notches and steps grown from the number in teeth
        Rng q((u32)teeth * 7919u + 11); float cut[4], v = 0; for (float& c : cut) { float k = q.f(); c = m * A * (k < .4f ? .22f : k < .75f ? .5f : 1.f) * .9f; } static const float DX[4] = { 1, 0, -1, 0 }, DY[4] = { 0, 1, 0, -1 }; const float OX[4] = { -hx, hx, hx, -hx }, OY[4] = { -hy, -hy, hy, hy };
        for (int i = 0; i < 4; i++) {
            float L = i & 1 ? h : w, a = cut[(i + 3) & 3] + v, b = L - cut[i], len = b - a, dp = std::min(m * B * q.range(.08f, .24f), len * .16f); auto at = [&](float u, float in) { P.add(OX[i] + DX[i] * u - DY[i] * in, OY[i] + DY[i] * u + DX[i] * in, r); }; v = 0; at(a, 0); float k = q.f(), p0 = a + len * q.range(.15f, .5f), wd = std::max(dp * 2.6f, len * q.range(.12f, .32f));
            if (dp > 1.5f && len > dp * 5) { if (k < .5f) { at(p0, 0); at(p0 + dp, dp); at(p0 + wd - dp, dp); at(p0 + wd, 0); } else if (k < .8f && i < 3 && b - dp > a) { at(p0, 0); at(p0 + dp, dp); v = dp; } } at(b, v);
        } break; }
    case SH_FRAME: box(m * B); P.ring = true; P.th = std::max(2.f, m * A); break;
    default: box(m * A * .998f); break;
    }
    if (runX || runY) for (auto& q : P.p) { if (runX && fabsf(q.x) > hx - .02f) q.x += q.x < 0 ? -96.f : 96.f; if (runY && fabsf(q.y) > hy - .02f) q.y += q.y < 0 ? -96.f : 96.f; }
    P.close(); return P;
}
