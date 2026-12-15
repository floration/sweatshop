// world.h - the test lot: static colliders (ground plane, oriented boxes, vertical cylinders), knockable cones,
// painted markings, and the queries the other modules use (sphere contacts, ground height under a point).
// Nothing in here knows about cars.
#pragma once
#include "render.h"

struct Box { V3 c; M3 m; V3 h; Col4 col; };          // oriented box: centre, axes, half extents
struct Cyl { V3 base; float r, h; Col4 col, top; };   // vertical cylinder standing on base
struct Cone { V3 home, p, v; float tip, tipVel, tipYaw; bool down; };
struct Paint { V3 a, b, c, d; Col4 col; };            // flat quad just above the ground

struct World {
    float half = 260;                                  // the lot is [-half, half] in x and z, walled in
    std::vector<Box> boxes; std::vector<Cyl> cyls; std::vector<Cone> cones; std::vector<Paint> paint;
};
static World g_world;

static void addBox(V3 c, V3 h, float yaw, Col4 col, float pitch = 0, float roll = 0) {
    M3 m = rotAxis(v3(0, 1, 0), yaw);
    if (pitch != 0) m = mulm(m, rotAxis(v3(1, 0, 0), pitch));
    if (roll != 0) m = mulm(m, rotAxis(v3(0, 0, 1), roll));
    g_world.boxes.push_back({ c, m, h, col });
}
// a kicker ramp: rises along its local forward (-z) from ground level to height h over length l
static void addRamp(V3 start, float yaw, float l, float w, float h, Col4 col) {
    float ang = atanf(h / l); float th = 0.6f;                 // slab thickness
    M3 m = mulm(rotAxis(v3(0, 1, 0), yaw), rotAxis(v3(1, 0, 0), ang));
    float sl = sqrtf(l * l + h * h);
    V3 top0 = start, fw = mulv(m, v3(0, 0, -1));               // along the slope surface
    V3 c = top0 + fw * (sl * 0.5f) - m.y * th;
    g_world.boxes.push_back({ c, m, v3(w * 0.5f, th, sl * 0.5f), col });
    // the block under the high end, so the ramp has a body
    V3 hi = start + fwdOf(yaw) * l;
    M3 my = rotAxis(v3(0, 1, 0), yaw);
    float bh = (h - 0.3f) * 0.5f;
    if (bh > 0.05f) g_world.boxes.push_back({ hi - fwdOf(yaw) * 1.2f + v3(0, bh, 0), my, v3(w * 0.5f - 0.02f, bh, 1.0f), rgba(col.r * 0.8f, col.g * 0.8f, col.b * 0.8f) });
}
// a shaped ramp built from n slabs along its local forward: pitch and sideways roll (deg) blend from start to end,
// so it can curl up (backflip kicker) or twist (corkscrew / barrel-roll kicker). Returns the top end point.
static V3 addRampPath(V3 start, float yaw, float len, float w, float pitch0, float pitch1, float roll0, float roll1, int n, Col4 col) {
    float th = 0.5f, ds = len / n; V3 p = start;
    M3 my = rotAxis(v3(0, 1, 0), yaw);
    Col4 dark = rgba(col.r * 0.72f, col.g * 0.72f, col.b * 0.72f);
    for (int i = 0; i < n; i++) {
        float u = (i + 0.5f) / n;
        float pa = lerpf(pitch0, pitch1, u) * DEG, ra = lerpf(roll0, roll1, u) * DEG;
        M3 m = mulm(my, mulm(rotAxis(v3(1, 0, 0), pa), rotAxis(v3(0, 0, 1), ra)));
        V3 fw = mulv(m, v3(0, 0, -1));
        g_world.boxes.push_back({ p + fw * (ds * 0.5f) - m.y * th, m, v3(w * 0.5f, th, ds * 0.5f + 0.06f), (i & 1) ? col : rgba(col.r * 0.9f, col.g * 0.9f, col.b * 0.9f) });
        V3 pe = p + fw * ds;
        float top = std::min(p.y, pe.y) - w * 0.5f * fabsf(sinf(ra)) - th * 2.2f;
        if (top > 0.15f) { V3 mid = (p + pe) * 0.5f; g_world.boxes.push_back({ v3(mid.x, top * 0.5f, mid.z), my, v3(w * 0.45f * cosf(ra), top * 0.5f, ds * 0.5f * cosf(pa)), dark }); }
        p = pe;
    }
    return p;
}
// up ramp, flat table, down ramp to land on
static void addTableTop(V3 start, float yaw, float upLen, float upPitch, float flat, float downLen, float w, Col4 col) {
    V3 top = addRampPath(start, yaw, upLen, w, upPitch, upPitch, 0, 0, 3, col);
    V3 f = fwdOf(yaw); M3 my = rotAxis(v3(0, 1, 0), yaw);
    g_world.boxes.push_back({ top + f * (flat * 0.5f) - v3(0, top.y * 0.5f, 0), my, v3(w * 0.5f, top.y * 0.5f, flat * 0.5f + 0.05f), col });
    float dp = asinf(clampf(top.y / downLen, 0, 0.9f)) / DEG;
    V3 farEnd = top + f * (flat + downLen * cosf(dp * DEG)); farEnd.y = 0;
    addRampPath(farEnd, yaw + PI, downLen, w, dp, dp, 0, 0, 4, col);
}
static void addRing(V3 c, float r, float w, Col4 col, int seg = 72) {
    for (int i = 0; i < seg; i++) {
        float a0 = i * 2 * PI / seg, a1 = (i + 1) * 2 * PI / seg;
        V3 d0 = v3(cosf(a0), 0, sinf(a0)), d1 = v3(cosf(a1), 0, sinf(a1));
        g_world.paint.push_back({ c + d0 * (r - w * 0.5f), c + d1 * (r - w * 0.5f), c + d1 * (r + w * 0.5f), c + d0 * (r + w * 0.5f), col });
    }
}
static void addStripe(V3 a, V3 b, float w, Col4 col) {
    V3 d = norm(b - a); V3 s = v3(-d.z, 0, d.x) * (w * 0.5f);
    g_world.paint.push_back({ a - s, b - s, b + s, a + s, col });
}

static void buildWorld() {
    World& W = g_world; W.boxes.clear(); W.cyls.clear(); W.cones.clear(); W.paint.clear();
    Col4 concrete = rgba(0.62f, 0.6f, 0.56f), barrier = rgba(0.8f, 0.78f, 0.72f), red = rgba(0.75f, 0.16f, 0.12f), blue = rgba(0.18f, 0.32f, 0.62f), tire = rgba(0.12f, 0.12f, 0.13f);
    Col4 white = rgba(0.92f, 0.92f, 0.88f, 0.85f), yellow = rgba(0.95f, 0.78f, 0.15f, 0.85f);
    float H = W.half;
    // perimeter wall
    addBox(v3(0, 1.2f, -H - 1), v3(H + 2, 1.2f, 1), 0, barrier); addBox(v3(0, 1.2f, H + 1), v3(H + 2, 1.2f, 1), 0, barrier);
    addBox(v3(-H - 1, 1.2f, 0), v3(1, 1.2f, H + 2), 0, barrier); addBox(v3(H + 1, 1.2f, 0), v3(1, 1.2f, H + 2), 0, barrier);
    // start box markings
    addStripe(v3(-6, 0, 8), v3(6, 0, 8), 0.4f, white);
    for (int i = -2; i <= 2; i++) addStripe(v3(i * 3.0f, 0, 8), v3(i * 3.0f, 0, 2), 0.15f, white);
    // slalom: a cone line straight ahead
    for (int i = 0; i < 10; i++) { V3 p = v3(0, 0, -30.0f - i * 14.0f); W.cones.push_back({ p, p, v3(0, 0, 0), 0, 0, 0, false }); }
    addStripe(v3(-12, 0, -20), v3(-12, 0, -170), 0.2f, white); addStripe(v3(12, 0, -20), v3(12, 0, -170), 0.2f, white);
    // drift circle to the right with a pillar in the middle
    { V3 c = v3(70, 0, -60); addRing(c, 20, 0.35f, yellow); addRing(c, 12, 0.25f, white); W.cyls.push_back({ c, 2.2f, 3.0f, red, rgba(0.9f, 0.9f, 0.85f) });
      for (int i = 0; i < 12; i++) { float a = i * 2 * PI / 12; V3 p = c + v3(cosf(a), 0, sinf(a)) * 28.0f; W.cones.push_back({ p, p, v3(0, 0, 0), 0, 0, 0, false }); } }
    // figure eight to the left: two pillars with rings
    for (int k = 0; k < 2; k++) { V3 c = v3(-70, 0, -40.0f - k * 44.0f); addRing(c, 18, 0.3f, white); W.cyls.push_back({ c, 1.6f, 2.4f, blue, rgba(0.9f, 0.9f, 0.85f) }); }
    // kicker ramps
    addRamp(v3(30, 0, 40), 0, 14, 8, 1.6f, concrete);
    addRamp(v3(-30, 0, 60), PI, 20, 10, 3.2f, concrete);
    addRamp(v3(120, 0, 80), PI * 0.5f, 18, 9, 2.4f, concrete);
    // ---- ramp park (east): every lane runs toward -z, start from the far +z end
    Col4 orange = rgba(0.92f, 0.45f, 0.12f), purple = rgba(0.48f, 0.3f, 0.72f), teal = rgba(0.15f, 0.6f, 0.58f), yel = rgba(0.9f, 0.75f, 0.15f);
    addRampPath(v3(170, 0, 215), 0, 14, 8, 6, 42, 0, 0, 9, orange);           // curl kicker: backflips
    addRampPath(v3(195, 0, 215), 0, 16, 8, 12, 20, 0, 28, 8, purple);         // corkscrew: barrel roll left
    addRampPath(v3(220, 0, 215), 0, 16, 8, 12, 20, 0, -28, 8, teal);          // corkscrew: barrel roll right
    addRampPath(v3(244, 0, 215), 0, 18, 7, 18, 30, 0, 22, 9, purple);         // steep twister: flip + roll
    for (int i = 0; i < 4; i++) addStripe(v3(158 + i * 25.0f, 0, 228), v3(158 + i * 25.0f, 0, 100), 0.2f, white);
    addTableTop(v3(175, 0, 70), 0, 12, 15, 10, 18, 10, concrete);             // table top with a landing slope
    addRampPath(v3(212, 0, 75), 0, 12, 8, 14, 24, 0, 0, 5, yel);              // gap jump: kicker ...
    addRampPath(v3(212, 0, 25), PI, 18, 10, 11, 11, 0, 0, 4, yel);            // ... and a landing ramp ~20 m on
    addRampPath(v3(240, 0, 70), 0, 8, 6, 10, 34, -16, 16, 8, orange);         // the washing machine
    // ---- west: the mega kicker and a row of little roll bumps
    addRampPath(v3(-215, 0, 235), 0, 34, 12, 4, 20, 0, 0, 10, orange);
    addStripe(v3(-215, 0, 240), v3(-215, 0, 40), 0.3f, yellow);
    for (int i = 0; i < 6; i++) addRampPath(v3(-175, 0, 225 - i * 26.0f), 0, 6, 6, 10, 16, 0, (i & 1) ? 11.0f : -11.0f, 4, i & 1 ? teal : purple);
    // a couple of random kickers dotted around the open middle
    addRampPath(v3(40, 0, 110), PI * 0.25f, 9, 6, 8, 26, 0, 0, 6, orange);
    addRampPath(v3(-40, 0, 110), -PI * 0.25f, 9, 6, 8, 26, 0, 0, 6, orange);
    addRampPath(v3(0, 0, 250), 0, 12, 8, 10, 18, 0, 20, 6, purple);
    // speed bumps: boxes turned 45 degrees around their long axis, mostly sunk into the ground
    for (int i = 0; i < 6; i++) addBox(v3(-130, -0.12f, 40.0f + i * 7.0f), v3(8, 0.26f, 0.26f), 0, rgba(0.85f, 0.7f, 0.15f), PI * 0.25f);
    // pillar forest
    for (int i = 0; i < 26; i++) {
        float x = 130 + hashf(i, 1, 7) * 90 - 45, z = -150 + hashf(i, 2, 7) * 80 - 40;
        W.cyls.push_back({ v3(x, 0, z), 0.6f + hashf(i, 3, 7) * 0.6f, 4.0f, rgba(0.55f, 0.55f, 0.58f), rgba(0.75f, 0.75f, 0.78f) });
    }
    // containers / blocks to bump into
    for (int i = 0; i < 8; i++) {
        float x = -150 + hashf(i, 4, 9) * 100, z = -160 + hashf(i, 5, 9) * 60; Col4 c = i % 3 == 0 ? red : i % 3 == 1 ? blue : rgba(0.25f, 0.5f, 0.3f);
        addBox(v3(x, 1.3f, z), v3(1.25f, 1.3f, 3.0f), hashf(i, 6, 9) * PI, c);
    }
    // tyre stacks along a loose oval track on the open side
    for (int i = 0; i < 40; i++) { float a = i * 2 * PI / 40; V3 p = v3(cosf(a) * 95, 0, 170 + sinf(a) * 55); W.cyls.push_back({ p, 0.55f, 0.9f, tire, rgba(0.2f, 0.2f, 0.2f) }); }
    for (int i = 0; i < 24; i++) { float a = i * 2 * PI / 24; V3 p = v3(cosf(a) * 55, 0, 170 + sinf(a) * 20); W.cyls.push_back({ p, 0.55f, 0.9f, tire, rgba(0.2f, 0.2f, 0.2f) }); }
}
static void resetCones() { for (auto& c : g_world.cones) { c.p = c.home; c.v = v3(0, 0, 0); c.tip = c.tipVel = 0; c.down = false; } }

// ---- queries
struct Contact { V3 n; float pen; };
// closest point on an oriented box to p
static V3 boxClosest(const Box& b, V3 p, bool& inside, V3& faceN, float& faceDepth) {
    V3 d = p - b.c; float l[3] = { dot(d, b.m.x), dot(d, b.m.y), dot(d, b.m.z) }; float he[3] = { b.h.x, b.h.y, b.h.z };
    inside = true; float best = 1e9f; int bi = 0; float bs = 1;
    for (int i = 0; i < 3; i++) {
        if (l[i] < -he[i]) { l[i] = -he[i]; inside = false; } else if (l[i] > he[i]) { l[i] = he[i]; inside = false; }
        float dd = he[i] - fabsf(l[i]); if (dd < best) { best = dd; bi = i; bs = l[i] >= 0 ? 1.0f : -1.0f; }
    }
    V3 ax[3] = { b.m.x, b.m.y, b.m.z }; faceN = ax[bi] * bs; faceDepth = best;
    return b.c + b.m.x * l[0] + b.m.y * l[1] + b.m.z * l[2];
}
// every contact of a sphere with the static world
static void sphereContacts(V3 p, float r, std::vector<Contact>& out) {
    out.clear();
    if (p.y < r) out.push_back({ v3(0, 1, 0), r - p.y });
    for (auto& b : g_world.boxes) {
        bool inside; V3 fn; float fd; V3 cp = boxClosest(b, p, inside, fn, fd);
        if (inside) { out.push_back({ fn, r + fd }); continue; }
        V3 d = p - cp; float dl = len(d); if (dl < r && dl > 1e-6f) out.push_back({ d * (1 / dl), r - dl });
    }
    for (auto& c : g_world.cyls) {
        if (p.y - r > c.base.y + c.h) continue;
        V3 d = v3(p.x - c.base.x, 0, p.z - c.base.z); float dl = len(d);
        if (p.y > c.base.y + c.h) {   // over the top: treat the rim/cap
            V3 rim = dl > c.r ? c.base + d * (c.r / dl) + v3(0, c.h, 0) : v3(p.x, c.base.y + c.h, p.z);
            V3 e = p - rim; float el = len(e); if (el < r && el > 1e-6f) out.push_back({ e * (1 / el), r - el });
            continue;
        }
        if (dl < c.r + r && dl > 1e-6f) out.push_back({ d * (1 / dl), c.r + r - dl });
    }
}
// ground height under (x, z), searching down from y0; returns the surface normal too
static float groundAt(float x, float z, float y0, V3* nOut = 0) {
    float best = 0; V3 bn = v3(0, 1, 0);
    V3 o = v3(x, y0, z), dir = v3(0, -1, 0);
    for (auto& b : g_world.boxes) {
        // ray vs oriented box (slabs)
        V3 d = o - b.c; float lo = -1e9f, hi = 1e9f; V3 ax[3] = { b.m.x, b.m.y, b.m.z }; float he[3] = { b.h.x, b.h.y, b.h.z }; V3 nn = v3(0, 1, 0); bool ok = true;
        for (int i = 0; i < 3 && ok; i++) {
            float e = dot(ax[i], d), f = dot(ax[i], dir);
            if (fabsf(f) < 1e-7f) { if (fabsf(e) > he[i]) ok = false; continue; }
            float t1 = (-e - he[i]) / f, t2 = (-e + he[i]) / f; V3 n1 = ax[i] * -1.0f; if (t1 > t2) { std::swap(t1, t2); n1 = ax[i]; }
            if (t1 > lo) { lo = t1; nn = n1; } if (t2 < hi) hi = t2; if (lo > hi) ok = false;
        }
        if (ok && lo >= 0) { float y = y0 - lo; if (y > best) { best = y; bn = nn; } }
    }
    for (auto& c : g_world.cyls) {
        float dx = x - c.base.x, dz = z - c.base.z; float top = c.base.y + c.h;
        if (dx * dx + dz * dz < c.r * c.r && top < y0 && top > best) { best = top; bn = v3(0, 1, 0); }
    }
    if (nOut) *nOut = bn; return best;
}

// ---- cones: tiny dynamic props the car can scatter
static void updateCones(float dt, V3 carP, V3 carV, float carR) {
    for (auto& c : g_world.cones) {
        V3 d = v3(c.p.x - carP.x, 0, c.p.z - carP.z); float dl = len(d);
        if (dl < carR + 0.3f && fabsf(c.p.y + 0.35f - carP.y) < carR + 0.5f) {
            V3 n = dl > 1e-4f ? d * (1 / dl) : v3(1, 0, 0);
            float sp = len(carV);
            c.v = carV * 1.15f + n * (2.0f + sp * 0.3f) + v3(0, 1.5f + sp * 0.12f, 0);
            c.p = c.p + n * (carR + 0.3f - dl);
            c.tipVel = 6 + sp * 0.6f; c.tipYaw = atan2f(c.v.x, c.v.z); c.down = true;
        }
        if (!c.down) continue;
        c.v.y -= 20 * dt; c.p += c.v * dt;
        if (c.p.y < 0) { c.p.y = 0; c.v.y = -c.v.y * 0.3f; c.v.x *= 0.8f; c.v.z *= 0.8f; }
        if (c.p.y < 0.05f) { float k = expf(-dt * 2.5f); c.v.x *= k; c.v.z *= k; }
        c.tip = std::min(c.tip + c.tipVel * dt, PI * 0.5f); if (c.tip >= PI * 0.5f) c.tipVel = 0;
        c.p.x = clampf(c.p.x, -g_world.half + 0.5f, g_world.half - 0.5f); c.p.z = clampf(c.p.z, -g_world.half + 0.5f, g_world.half - 0.5f);
    }
}

// ---- drawing
static void drawWorld(V3 camPos) {
    std::vector<WV>& O = g_opaque;
    // sky dome (vertex gradient), centred on the camera
    {
        Col4 hor = rgba(g_clear[0], g_clear[1], g_clear[2]), zen = rgba(0.28f, 0.45f, 0.72f);
        int seg = 32; float R = 1500;
        for (int i = 0; i < seg; i++) for (int k = 0; k < 6; k++) {
            float a0 = i * 2 * PI / seg, a1 = (i + 1) * 2 * PI / seg; float e0 = k * (PI * 0.5f / 6), e1 = (k + 1) * (PI * 0.5f / 6);
            auto P = [&](float a, float e) { return camPos + v3(cosf(a) * cosf(e), sinf(e), sinf(a) * cosf(e)) * R; };
            auto Cc = [&](float e) { float t = powf(sinf(e), 0.6f); return rgba(lerpf(hor.r, zen.r, t), lerpf(hor.g, zen.g, t), lerpf(hor.b, zen.b, t)); };
            V3 n = v3(0, 1, 0);
            wvtx(O, P(a0, e0), n, 0, 0, Cc(e0), 7); wvtx(O, P(a1, e0), n, 0, 0, Cc(e0), 7); wvtx(O, P(a1, e1), n, 0, 0, Cc(e1), 7);
            wvtx(O, P(a0, e0), n, 0, 0, Cc(e0), 7); wvtx(O, P(a1, e1), n, 0, 0, Cc(e1), 7); wvtx(O, P(a0, e1), n, 0, 0, Cc(e1), 7);
        }
    }
    // ground: the lot plus a darker apron outside the wall
    {
        float H = g_world.half + 2, F = 1400; Col4 asphalt = rgba(0.3f, 0.3f, 0.31f), apron = rgba(0.34f, 0.38f, 0.28f);
        int n = 8; float s = 2 * H / n;
        for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) {
            float x0 = -H + i * s, z0 = -H + j * s;
            quad(O, v3(x0, 0, z0), v3(x0, 0, z0 + s), v3(x0 + s, 0, z0 + s), v3(x0 + s, 0, z0), asphalt, 4, v3(0, 1, 0));
        }
        quad(O, v3(-F, -0.02f, -F), v3(-F, -0.02f, -H), v3(F, -0.02f, -H), v3(F, -0.02f, -F), apron, 1, v3(0, 1, 0));
        quad(O, v3(-F, -0.02f, H), v3(-F, -0.02f, F), v3(F, -0.02f, F), v3(F, -0.02f, H), apron, 1, v3(0, 1, 0));
        quad(O, v3(-F, -0.02f, -H), v3(-F, -0.02f, H), v3(-H, -0.02f, H), v3(-H, -0.02f, -H), apron, 1, v3(0, 1, 0));
        quad(O, v3(H, -0.02f, -H), v3(H, -0.02f, H), v3(F, -0.02f, H), v3(F, -0.02f, -H), apron, 1, v3(0, 1, 0));
    }
    for (auto& b : g_world.boxes) boxMesh(O, b.c, b.m, b.h, b.col, 1);
    for (auto& c : g_world.cyls) cylMesh(O, c.base, c.r, c.h, 16, c.col, c.top, 1);
    for (auto& p : g_world.paint) { V3 up = v3(0, 0.012f, 0); quad(g_alpha, p.a + up, p.b + up, p.c + up, p.d + up, p.col, 1, v3(0, 1, 0)); }
    // cones
    for (const auto& c0 : g_world.cones) {
        Cone c = c0; c.p.y += sinf(c.tip) * 0.25f;   // lying cones rest on their side, not half in the ground
        M3 m = m3id();
        if (c.tip > 0) { V3 axis = v3(cosf(c.tipYaw), 0, -sinf(c.tipYaw)); m = rotAxis(axis, c.tip); }
        int seg = 10; float r0 = 0.25f, hgt = 0.7f; Col4 org = rgba(1.0f, 0.42f, 0.08f), wht = rgba(0.95f, 0.95f, 0.95f);
        V3 tip = c.p + mulv(m, v3(0, hgt, 0));
        for (int i = 0; i < seg; i++) {
            float a0 = i * 2 * PI / seg, a1 = (i + 1) * 2 * PI / seg;
            V3 d0 = mulv(m, v3(cosf(a0), 0, sinf(a0))), d1 = mulv(m, v3(cosf(a1), 0, sinf(a1)));
            V3 p0 = c.p + d0 * r0 + mulv(m, v3(0, 0.03f, 0)), p1 = c.p + d1 * r0 + mulv(m, v3(0, 0.03f, 0));
            V3 n0 = norm(d0 + m.y * 0.35f), n1 = norm(d1 + m.y * 0.35f);
            V3 q0 = lerp3(p0, tip, 0.45f), q1 = lerp3(p1, tip, 0.45f), s0 = lerp3(p0, tip, 0.65f), s1 = lerp3(p1, tip, 0.65f);
            wvtx(O, p0, n0, 0, 0, org, 1); wvtx(O, p1, n1, 0, 0, org, 1); wvtx(O, q1, n1, 0, 0, org, 1); wvtx(O, p0, n0, 0, 0, org, 1); wvtx(O, q1, n1, 0, 0, org, 1); wvtx(O, q0, n0, 0, 0, org, 1);
            wvtx(O, q0, n0, 0, 0, wht, 1); wvtx(O, q1, n1, 0, 0, wht, 1); wvtx(O, s1, n1, 0, 0, wht, 1); wvtx(O, q0, n0, 0, 0, wht, 1); wvtx(O, s1, n1, 0, 0, wht, 1); wvtx(O, s0, n0, 0, 0, wht, 1);
            wvtx(O, s0, n0, 0, 0, org, 1); wvtx(O, s1, n1, 0, 0, org, 1); wvtx(O, tip, m.y, 0, 0, org, 1);
        }
        V3 bx = mulv(m, v3(0.34f, 0, 0)), bz = mulv(m, v3(0, 0, 0.34f)), lift = mulv(m, v3(0, 0.03f, 0));
        if (c.tip < 0.3f) quad(O, c.p - bx - bz + lift, c.p - bx + bz + lift, c.p + bx + bz + lift, c.p + bx - bz + lift, org, 1, m.y);
    }
}
