// compose.h - turns a Tex into pixels: color, height, roughness, metal and glow, then normals and occlusion worked out from the height.
// Everything is evaluated on a torus in the directions that tile, so the edges meet by construction.
#pragma once
#include "doc.h"

struct Px { vec3 col; float h, ro, me; vec3 em; float gap; };   // gap: 1 between plates, where paint does not reach
// a: color + occlusion, b: normal xy + roughness + metal, c: glow + height
struct Maps { int w = 0, h = 0; std::vector<u32> a, b, c; std::vector<float> height; bool tx = true, ty = true; float S = 1; };
static const float HEIGHT_RANGE = 64;   // height maps cover -64..64 units, 0.5 is the plate surface

static float boxD(float x, float y, float hx, float hy, float c, int style) {
    float ax = fabsf(x), ay = fabsf(y); c = clampf(c, 0, std::min(hx, hy));
    if (style == CS_ROUND) { float qx = ax - hx + c, qy = ay - hy + c; return len2(std::max(qx, 0.f), std::max(qy, 0.f)) + std::min(std::max(qx, qy), 0.f) - c; }
    float qx = ax - hx, qy = ay - hy, d = len2(std::max(qx, 0.f), std::max(qy, 0.f)) + std::min(std::max(qx, qy), 0.f);
    if (style == CS_NOTCH) return std::max(d, std::min(c + qx, c + qy));
    if (style == CS_DIAGONAL && x * y < 0) return d;
    return std::max(d, (ax + ay - (hx + hy - c)) * .70711f);
}
static inline float bevelP(float d, float b) { float t = sat(-d / std::max(b, .01f)); return lerpf(t, t * t * (3 - 2 * t), .6f); }

struct Ctx { float S = 1; const Pal* pal = nullptr; float W = 0, H = 0; };
static inline float cov(const Ctx& c, float d) { return sat(.5f - d * c.S); }
static inline void put(Px& p, vec3 col, float a, float ro, float me = 0) { p.col = mix(p.col, col, a); p.ro = lerpf(p.ro, ro, a); p.me = lerpf(p.me, me, a); p.em = p.em * (1 - a); }

static void screwAt(const Ctx& c, Px& p, float x, float y, float r, vec3 col) {
    float d = len2(x, y) - r; if (d > 2.5f) return; p.h -= 1.5f * sat(1 - fabsf(d) / 2.f); float a = cov(c, d); if (a <= 0) return;
    float m = 0; for (int i = 0; i < 3; i++) m = std::max(m, fabsf(x * cosf(i * PI / 3) + y * sinf(i * PI / 3))); float hx = m - r * .45f, ha = cov(c, hx);
    put(p, col * (1 - .45f * ha), a, .34f, .75f); p.h += a * (1.6f * bevelP(d, r * .5f) - 2.2f * ha * sat(-hx));
}
static vec3 metalC(const Ctx& c) { return mix(c.pal->c[C_ALT], vec3(.55f, .57f, .6f), .6f); }

// rainbow foil: a fan of color around the middle of squarish pieces, slanted streaks along the others
static vec3 holoC(const Elem& e, float x, float y) {
    float m = std::max(e.w, e.h), u = x / m, v = y / m, t, s; if (m < 1.7f * std::min(e.w, e.h)) { t = atan2f(v + .06f, u - .04f) / (2 * PI) * 2; s = .5f + .5f * sinf(2 * PI * (t * 2 + .15f)); } else { t = u * 1.5f + v * 1.1f; s = .5f + .5f * sinf(2 * PI * (t * 1.6f + .1f)); }
    vec3 k(.5f + .5f * cosf(2 * PI * t), .5f + .5f * cosf(2 * PI * (t - .33f)), .5f + .5f * cosf(2 * PI * (t - .67f))); return mix(vec3(.56f, .55f, .6f), k * .62f + vec3(.3f), .2f + .75f * s * s);
}
// paint, carve, raise, chrome, light or gloss a shape given by a distance
static void finish(const Ctx& c, const Elem& e, Px& p, float d, float maxIn, float halo, float soft, float lx = 0, float ly = 0) {
    vec3 col = c.pal->c[e.color]; float a = cov(c, d); if (e.color == C_GLOW && e.finish == FI_PAINT) col = mix(col, vec3(.92f, .92f, .9f), .94f);   // as paint, the glow color is a near white
    // solid shapes bridge seams, steps and gaps in the plating instead of sagging into them; inside a deep inset they stay down there
    if ((e.finish == FI_CHROME || e.finish == FI_RAISE) && a > 0 && fabsf(p.h) < 8) { p.h *= 1 - a; p.gap *= 1 - a; }
    switch (e.finish) {
    case FI_PAINT: a *= 1 - .92f * p.gap; if (a > 0) put(p, col, a, .42f); break;
    case FI_ENGRAVE: if (a > 0) { put(p, col, a, .6f); p.h -= e.depth * bevelP(d, e.bevel); } break;
    case FI_RAISE: if (d < 2 && d > 0) p.col = p.col * (1 - .25f * (1 - d / 2)); if (a > 0) { put(p, col, a, .36f); p.h += e.depth * bevelP(d, e.bevel); } break;
    case FI_CHROME: {
        if (d < 3 && d > 0) { p.col = p.col * (1 - .55f * (1 - d / 3)); p.h -= 1.2f * (1 - d / 3); } if (a <= 0) break;
        float r = std::max(1.f, std::min(maxIn, e.bevel * 5)), k = sat(-soft / r), dome = sqrtf(std::max(0.f, 1 - (1 - k) * (1 - k))); put(p, mix(vec3(.9f, .91f, .94f), col, .16f), a, .07f, 1); p.h += (e.depth * 1.6f) * dome * a; break; }
    case FI_GLOW: { if (d > 0 && halo > 0) { float g = sat(1 - d / halo); p.em = p.em + col * (g * g * g * .3f); } if (a > 0) { put(p, mix(col, vec3(1), .25f), a, .3f); p.em = p.em + mix(col, vec3(1), .18f) * a; p.h -= e.depth * .4f * bevelP(d, e.bevel); } break; }
    case FI_SATIN: if (a > 0) { p.col = p.col * (1 - .055f * a); p.ro = lerpf(p.ro, .12f, a); } break;
    case FI_HOLO: a *= 1 - .92f * p.gap; if (a > 0) { put(p, holoC(e, lx, ly), a, .2f, .3f); p.h += .4f * a; } break;
    }
}

static void shadePanel(const Ctx& c, const Elem& e, Px& p, float x, float y) {
    float hx = e.w / 2, hy = e.h / 2, d = boxD(x, y, hx, hy, e.corner, e.style); vec3 col = c.pal->c[e.color];
    if (e.kind == PK_OUTLINE) { float g = fabsf(d + 2) - 2, a = cov(c, g); put(p, c.pal->c[C_RECESS], a * .85f, .7f); p.h -= e.depth * a * .7f; return; }
    if (d > 0 && d < 3) { float k = 1 - fabsf(d - 1.5f) / 1.5f; p.h -= 2.5f * k; p.col = mix(p.col, c.pal->c[C_RECESS], .7f * k); }
    float a = cov(c, d); if (a <= 0) return; put(p, col, a, .45f, c.pal->m[e.color]); p.gap *= 1 - a; float h = e.depth * bevelP(d, e.bevel);
    if (e.kind == PK_STEPPED) { float d2 = d + std::max(8.f, e.rim * 2); h += e.depth * .8f * bevelP(d2, e.bevel); if (d2 > 0 && d2 < 1.5f) p.col = p.col * .86f; }
    if (e.kind == PK_HATCH) {
        float d2 = fabsf(d + 14) - 1.5f, g = cov(c, d2); h -= 2.5f * g; p.col = mix(p.col, c.pal->c[C_RECESS], .75f * g);
        float hw = std::min(hx * .5f, 56.f), hh = std::min(hy * .28f, 16.f), dh = boxD(x, y - hy * .5f, hw, hh, hh * .6f, CS_ROUND), ha = cov(c, dh); if (ha > 0) { p.col = mix(p.col, c.pal->c[C_RECESS], ha); h -= 7 * bevelP(dh, 4); float db = boxD(x, y - hy * .5f, hw * .8f, hh * .32f, hh * .3f, CS_ROUND); float ba = cov(c, db); if (ba > 0) { put(p, c.pal->c[C_ACCENT], ba, .4f); h += 8 * bevelP(db, 3); } }
    }
    p.h = lerpf(p.h, h, a);
    if (e.kind == PK_HATCH && hx > 40 && hy > 40) screwAt(c, p, fabsf(x) - hx + 26, fabsf(y) - hy + 26, 5, metalC(c));
}

// a silhouette that sets a level, lifts or sinks the surface, or only scores its outline into it
static void shadeShape(const Ctx& c, const Elem& e, Px& p, float d) {
    const Pal& P = *c.pal; vec3 rec = P.c[C_RECESS];
    if (e.op == OP_LINE) { float g = fabsf(d) - std::max(.6f, e.rim / 2), a = cov(c, g); if (a <= 0) return; p.h -= e.depth * a; if (!e.bare) { p.col = mix(p.col, P.c[e.color], .72f * a); p.ro = lerpf(p.ro, .7f, a); } return; }
    if (e.rim > 0 && d > -.6f && d < e.rim + 1) { float k = sat(std::min(d + .6f, e.rim + 1 - d)); p.h -= 5 * k; p.col = mix(p.col, rec, .7f * k); p.me *= 1 - .7f * k; }
    float a = cov(c, d); if (a <= 0) return;
    if (!e.bare) put(p, P.c[e.color], a, lerpf(.46f, .36f, P.m[e.color]), P.m[e.color]);
    float t = edgeP(d - .3f, e.bevel, e.edge);
    if (e.op == OP_LEVEL && e.kind == SH_PIPE) { p.gap *= 1 - a; p.h = lerpf(p.h, std::max(p.h, e.depth - e.bevel * (1 - t)), a); }   // round whatever it runs over
    else if (e.op == OP_LEVEL) { p.gap *= 1 - a; p.h = lerpf(p.h, e.depth, t); } else p.h += e.depth * t;
}
// vents cut straight into whatever surface they lie on
static void shadeCuts(const Ctx& c, const Elem& e, Px& p, float x, float y) {
    float hx = e.w / 2, hy = e.h / 2; if (fabsf(x) > hx || fabsf(y) > hy) return; float n = (float)std::max(1, e.count), s = 2 * hx / n, i = clampf(floorf((x + hx) / s), 0, n - 1), cx = x + hx - (i + .5f) * s, d;
    if (e.kind == IK_GRATE) { float rows = std::max(1.f, floorf(hy / (s * 1.9f) + .5f)), rh = 2 * hy / rows, j = clampf(floorf((y + hy) / rh), 0, rows - 1), cy = y + hy - (j + .5f) * rh, w = s * lerpf(.14f, .4f, e.weight); d = len2(cx, std::max(fabsf(cy) - rh * .5f + s * .3f + w, 0.f)) - w; }
    else if (e.kind == IK_HOLES) { float rows = std::max(1.f, floorf(2 * hy / (s * .88f))), rh = 2 * hy / rows, j = clampf(floorf((y + hy) / rh), 0, rows - 1), cy = y + hy - (j + .5f) * rh, o = ((int)j & 1) ? s * .75f : s * .25f, k = clampf(floorf((x + hx - o) / s + .5f), 0, n - 1); d = len2(x + hx - o - k * s, cy) - std::min(s, rh) * lerpf(.2f, .46f, e.weight); }
    else { bool full = !((int)i & 1); float w = s * lerpf(.18f, .4f, e.weight); d = std::max(fabsf(cx) - w, full ? std::max(fabsf(y) - hy, hy * .045f - fabsf(y)) : fabsf(y) - hy * .9f); }
    if (d > 1.5f) return; if (d > 0) p.h -= .8f * (1 - d / 1.5f); float a = cov(c, d); if (a <= 0) return; put(p, c.pal->c[e.color], a, .7f); p.h -= e.depth * edgeP(d, 2.2f, EG_STEP);
}

static void shadeInset(const Ctx& c, const Elem& e, Px& p, float x, float y) {
    if (e.kind >= IK_GRATE) { shadeCuts(c, e, p, x, y); return; }
    float hx = e.w / 2, hy = e.h / 2, d = boxD(x, y, hx, hy, e.corner, e.style); if (d > 2.5f) return; const Pal& P = *c.pal;
    if (d > 0) { p.h -= 1.8f * (1 - d / 2.5f); p.col = mix(p.col, P.c[C_RECESS], .55f * (1 - d / 2.5f)); }
    float a = cov(c, d); if (a <= 0) return; float rim = std::min(e.rim, std::min(hx, hy) * .45f), ix = hx - rim, iy = hy - rim, di = boxD(x, y, ix, iy, std::max(0.f, e.corner - rim * (e.style == CS_ROUND ? 1.f : .586f)), e.style), t = bevelP(di, e.bevel), ia = cov(c, di);
    const float D = e.depth; vec3 col = P.c[e.color], face = P.c[C_ALT], hole = P.c[C_RECESS]; float n = (float)std::max(1, e.count);
    put(p, face, a, .4f, std::max(.1f, P.m[C_ALT])); p.gap *= 1 - a; float h = 2 * bevelP(d, 1.5f) - (2 + D) * t; float in = sat((-di - e.bevel * .6f) * .5f);
    if (ia > 0) {
        vec3 k = col; float ro = .6f, me = 0, dh = 0; vec3 em(0);
        switch (e.kind) {
        case IK_SLATS: { float f = fractf((y + iy) / (2 * iy) * n), w = 2 * iy / n; float s = sat(f / .72f), gapA = sat((f - .74f) * w * c.S + .5f) * sat((1 - f) * w * c.S + .5f); k = mix(face * lerpf(1.02f, .86f, s), hole, gapA); dh = D * lerpf(.95f, .35f, s) * (1 - gapA); ro = .42f; break; }
        case IK_RIBS: { float f = fractf((x + ix) / (2 * ix) * n) * 2 - 1, w = ix / n, q = sat((.78f - fabsf(f)) * w * c.S + .5f), z = sqrtf(std::max(0.f, 1 - (f / .8f) * (f / .8f))); k = mix(hole, face, q); dh = D * .85f * z; ro = .4f; break; }
        case IK_PERF: { float s = 2 * ix / n; float v = y / (s * .866f), j = roundf(v), u = x / s + (((int)j & 1) ? .5f : 0) + (e.count & 1 ? .5f : 0); float dd = len2((u - floorf(u) - .5f) * s, (v - j) * s * .866f) - s * (.18f + e.weight * .24f); float q = cov(c, dd) * in; k = mix(face, hole, q); dh = D * .75f * (1 - bevelP(dd, 2.f) * in); ro = .42f; break; }
        case IK_HEX: { float s = 2 * ix / n, X = x / s, Y = y / s; const float r3 = 1.7320508f; float ax = X - roundf(X), ay = Y - roundf(Y / r3) * r3, bx = X - .5f - roundf(X - .5f), by = Y - r3 / 2 - roundf((Y - r3 / 2) / r3) * r3; if (ax * ax + ay * ay > bx * bx + by * by) { ax = bx; ay = by; } ax = fabsf(ax); ay = fabsf(ay); float dd = (std::max(ax, ax * .5f + ay * r3 / 2) - .5f + .04f + e.weight * .16f) * s; float q = cov(c, dd); k = mix(P.c[C_DARK], hole, q); dh = D * .7f * (1 - bevelP(dd, 2.f)); ro = .5f; break; }
        case IK_LIGHT: { float f = fractf((x + ix) / (2 * ix) * n), w = 2 * ix / n, q = n > 1 ? sat((std::min(f, 1 - f) * w - 2.5f) * c.S + .5f) : 1; float fall = .82f + .18f * sat(-di / 18); k = mix(P.c[C_DARK], mix(col, vec3(1), .35f), q); em = mix(col, vec3(1), .22f) * (q * fall * sat(.5f - (di + 1) * c.S)); dh = D * .35f * (1 - q); ro = .25f; break; }
        case IK_SCREEN: { float u = (x + ix) / (2 * ix), v = (y + iy) / (2 * iy); k = P.c[C_RECESS] * .6f; float g = std::max(.0f, 1 - fabsf(fractf(u * n + .5f) - .5f) / n * 2 * ix * c.S) + std::max(0.f, 1 - fabsf(fractf(v * n * iy / ix + .5f) - .5f) / n * 2 * ix * c.S); float wv = .5f - .28f * sinf(u * 2 * PI * 2) * sinf(u * PI) - .1f * sinf(u * 2 * PI * 7), lw = fabsf(v - wv) * 2 * iy; float sl = std::max(1.f, 1 + .0f); float L = sat(2.2f - lw / sl) + .3f * sat(1 - lw / 14); em = col * (std::min(g, 1.f) * .16f + L * .9f + .05f) * in; ro = .12f; break; }
        case IK_FAN: { float R = std::min(ix, iy), r = len2(x, y) / R, an = atan2f(y, x), f = fractf(an / (2 * PI) * n - r * .55f), hub = cov(c, (r - .24f) * R), bl = sat((.72f - f) * r * R * 2 * PI / n * c.S + .5f) * sat((.95f - r) * R * c.S); k = mix(hole, P.c[C_DARK], bl); dh = D * .7f * bl * (1 - f * .9f); k = mix(k, face, hub); dh = lerpf(dh, D * .85f * bevelP((r - .24f) * R, 5), hub); float ring = std::min(fabsf(r - .5f), fabsf(r - .78f)) * R - 1.6f, bar = std::max(std::min(fabsf(x), fabsf(y)) - 1.6f, (.24f - r) * R), g = cov(c, std::min(ring, bar)); k = mix(k, face, g); dh = lerpf(dh, D * .95f, g); ro = .4f; me = .3f; break; }
        case IK_FINS: { float f = fractf((x + ix) / (2 * ix) * n), w = 2 * ix / n, up = sat((.31f - fabsf(f - .5f)) * w * c.S + .5f), tilt = sat((f - .19f) / .62f); k = mix(hole, mix(face, vec3(.78f, .79f, .8f), .5f), up); dh = D * (.35f + .6f * tilt) * up; ro = .28f; me = .75f * up; break; }
        case IK_ROLL: {   // a cylinder with end caps lying in the recess, along its longer side
            bool v = iy > ix; float u = v ? y : x, q = v ? x : y, l = (v ? iy : ix) - 4, R = (v ? ix : iy) * .84f, cap = std::min(R * .7f, l * .2f), z = sqrtf(std::max(0.f, 1 - q * q / (R * R))), g = cov(c, std::max(fabsf(q) - R, fabsf(u) - l)), ring = cov(c, fabsf(fabsf(u) - (l - cap)) - 1.6f), end = sat((l - fabsf(u)) / 4); bool capz = fabsf(u) > l - cap;
            k = mix(mix(hole, P.c[C_DARK] * 1.35f, g), hole, ring * .8f * g); dh = (D * 1.15f * z * lerpf(.55f, 1.f, end) * (capz ? 1.f : .93f) - 2 * ring) * g; ro = capz ? .3f : .36f; me = .35f * g; break; }
        case IK_CABLES: { float v = (y + iy) / (2 * iy) * n, f = fractf(v) * 2 - 1, z = sqrtf(std::max(0.f, 1 - (f / .92f) * (f / .92f))), q = sat((.92f - fabsf(f)) * iy / n * c.S + .5f), low = hashf((int)floorf(v), 3, 9); k = mix(hole, mix(P.c[C_DARK], hole, .25f + .4f * low), q); dh = D * (.3f + .3f * low + .3f * z) * q; ro = .4f; break; }
        default: break;
        }
        put(p, k, ia, ro, me); p.em = p.em + em * ia; h += dh * (e.kind == IK_LIGHT ? 1 : in) * ia;
    }
    p.h = lerpf(p.h, h, a);
}

static void shadeTrim(const Ctx& c, const Elem& e, Px& p, float u, float v, float L) {
    float th = e.h / 2, d = fabsf(v) - th; if (d > 2.5f) return; int n = std::max(1, e.count); if (e.kind == TK_TICKS) n = std::max(5, (n + 2) / 5 * 5); float cell = L / n, f = fractf(u / cell), cu = (f - .5f) * cell, a = cov(c, d), t = bevelP(d, e.bevel); const Pal& P = *c.pal; vec3 col = P.c[e.color], rec = P.c[C_RECESS]; const float D = e.depth;
    bool solid = e.kind != TK_STRIPE && e.kind != TK_TWIN && e.kind != TK_HAZARD && e.kind != TK_CHEVRONS && e.kind != TK_TICKS;
    if (solid && d > 0 && e.kind != TK_TEETH) { p.h -= 1.6f * (1 - d / 2.5f); p.col = mix(p.col, rec, .5f * (1 - d / 2.5f)); }
    if (a <= 0) return; if (solid) { if (e.kind != TK_TEETH) p.gap *= 1 - a; } else a *= 1 - .92f * p.gap;
    if (e.flip) v = -v; const float mt = solid ? P.m[e.color] * a : 0;
    auto rail = [&](float dd, vec3 k, float hh, float me) { float q = cov(c, dd); if (q > 0) { put(p, k, q * a, .32f, me); p.h = lerpf(p.h, hh * bevelP(dd, std::min(e.bevel, th * .3f)) - D * .5f, q); } };
    switch (e.kind) {
    case TK_GROOVE: put(p, col, a, .6f); p.h = lerpf(p.h, -D * t, a); break;
    case TK_RIDGE: put(p, col, a, .4f); p.h = lerpf(p.h, D * t, a); break;
    case TK_RAILS: put(p, rec, a, .6f); p.h = lerpf(p.h, -D * t, a); rail(fabsf(fabsf(v) - th * .58f) - th * .24f, col, D * 1.3f, .1f); break;
    case TK_PIPE: { put(p, rec, a, .6f); p.h = lerpf(p.h, -D * t, a); float r = th * .66f, q = cov(c, fabsf(v) - r), z = sqrtf(std::max(0.f, 1 - v * v / (r * r))); if (q > 0) { put(p, col, q, .22f, .35f); p.h = lerpf(p.h, -D + r * z, q); } float cd = std::max(fabsf(cu) - 9, fabsf(v) - r - 4), ca = cov(c, cd); if (ca > 0) { put(p, P.c[C_DARK], ca, .4f, .2f); p.h = lerpf(p.h, -D + r * z + 4 * bevelP(cd, 2.5f), ca); } break; }
    case TK_STRIPE: put(p, col, a, .42f); p.h += .25f * a; break;
    case TK_TWIN: { float q = std::max(cov(c, std::max(v - th * .25f, -v - th)), cov(c, fabsf(v - th * .78f) - th * .22f)) * a; put(p, col, q, .42f); p.h += .25f * q; break; }
    case TK_HAZARD: { float g = fractf((u + v) / cell), w = cell * .7071f, q = sat((.25f - fabsf(g - .5f)) * w * c.S + .5f); put(p, mix(P.c[C_DARK] * .8f, col, q), a, .42f); p.h += .25f * a; break; }
    case TK_CHEVRONS: { float g = fractf((u + fabsf(v)) / cell), q = sat((e.weight * .5f - fabsf(g - .5f)) * cell * .7071f * c.S + .5f) * a; put(p, col, q, .42f); p.h += .25f * q; break; }
    case TK_LED: { put(p, rec, a, .5f); p.h = lerpf(p.h, -D * t, a); float dd = boxD(cu, v, cell * (.18f + e.weight * .32f) - .5f, th * .42f, th * .42f, e.style), q = cov(c, dd); if (e.weight > .98f) { dd = fabsf(v) - th * .42f; q = cov(c, dd); } p.em = p.em + col * (.32f * sat(1 - std::max(dd, 0.f) / (th * .6f)) * (1 - q) * a); if (q > 0) { put(p, mix(col, vec3(1), .3f), q, .25f); p.em = p.em + mix(col, vec3(1), .2f) * q; p.h = lerpf(p.h, -D * .5f, q); } break; }
    case TK_TICKS: { int k = (int)floorf(wrapf(u, L) / cell); float ln = k % 5 == 0 ? 1.9f : k % 5 == 0 ? 1.4f : .95f, q = std::max(cov(c, std::max(fabsf(cu) - (k % 5 == 0 ? 2.f : 1.1f), v + th - ln * th)), cov(c, v + th - 2.5f)) * a; put(p, col, q, .45f); break; }
    case TK_TEETH: { float bar = std::max(fabsf(v + th * .5f) - th * .5f, -1e3f), tooth = std::max(fabsf(cu) - cell * (.14f + e.weight * .24f), fabsf(v) - th), sl = std::max(tooth, (fabsf(cu) - cell * (.14f + e.weight * .24f) + v - th * .55f) * .7071f), dd = std::min(bar, sl), q = cov(c, dd); if (dd > 0 && dd < 3) p.col = mix(p.col, rec, .5f * (1 - dd / 3)); put(p, col, q, .4f); p.h = lerpf(p.h, D * bevelP(dd, e.bevel), q); break; }
    case TK_RIVETS: put(p, col, a, .4f); p.h = lerpf(p.h, D * t, a); screwAt(c, p, cu, v, std::max(2.f, std::min(th * .42f, 8.f)), metalC(c)); break;
    case TK_SLOTS: { put(p, col, a, .4f); float dd = boxD(cu, v, cell * (.15f + e.weight * .3f), th * .36f, th * .36f, e.style), q = cov(c, dd); put(p, rec, q, .7f); p.h = lerpf(p.h, D * t - (D + 5) * bevelP(dd, 3), a); break; }
    }
    p.me = std::max(p.me, mt);
}

static void shadeBolts(const Ctx& c, const Elem& e, Px& p, float x, float y) {
    float r = std::max(2.f, e.rim), hx = std::max(0.f, e.w / 2 - r - 2), hy = std::max(0.f, e.h / 2 - r - 2); vec3 m = mix(metalC(c), c.pal->c[e.color], .5f); int n = std::max(1, e.count);
    if (e.kind == BK_ROW) { float s = n > 1 ? 2 * hx / (n - 1) : 1, k = n > 1 ? clampf(roundf((x + hx) / s), 0, (float)n - 1) : 0; screwAt(c, p, n > 1 ? x + hx - k * s : x, y, r, m); }
    else if (e.kind == BK_CORNERS) screwAt(c, p, fabsf(x) - hx, fabsf(y) - hy, r, m);
    else { float s = 2 * PI / n, k = roundf(atan2f(y / std::max(hy, 1.f), x / std::max(hx, 1.f)) / s) * s; screwAt(c, p, x - cosf(k) * hx, y - sinf(k) * hy, r, m); }
}
static float lineD(const Elem& e, float x, float y) {
    float t = std::max(.5f, e.rim / 2), hx = e.w / 2, hy = e.h / 2;
    switch (e.kind) {
    case LK_PLAIN: return boxD(x, y, hx, t, 0, CS_ROUND);
    case LK_DOTS: { float r = std::min(hy, t * 3.2f); return std::min(boxD(x, y, hx - r, t, 0, CS_ROUND), std::min(len2(x + hx - r, y) - r, fabsf(len2(x - hx + r, y) - r + t) - t)); }
    case LK_DASHED: { float s = e.w / std::max(1, e.count), f = (fractf((x + hx) / s) - .5f) * s; return std::max(boxD(x, y, hx, t, 0, CS_ROUND), fabsf(f) - s * .3f); }
    case LK_ELBOW: { float k = std::min(2 * (hy - t), e.w * .6f), yt = -hy + t, yb = yt + k; float r = t * 2.6f; float a = segD(x, y, -hx + r, yb, -hx + r + hx * .3f, yb) - t, b = segD(x, y, -hx + r + hx * .3f, yb, -hx + r + hx * .3f + k, yt) - t, g = segD(x, y, -hx + r + hx * .3f + k, yt, hx - t, yt) - t; return std::min(std::min(a, b), std::min(g, len2(x + hx - r, y - yb) - r)); }
    case LK_FRAME: { float d = boxD(x, y, hx, hy, e.corner, e.style); return std::max(d, -d - 2 * t); }
    case LK_HAZARD: { float s = e.w / std::max(1, e.count), f = fractf((x + hx + y) / s); return std::max(boxD(x, y, hx, hy, e.corner, e.style), (fabsf(f - .5f) - .25f) * s * .7071f); }
    default: return boxD(x, y, hx, hy, e.corner, e.style);
    }
}

struct Draw { const Elem* e; StampP st; std::shared_ptr<Poly> poly; float x, y, cs, sn, ex, ey, halo, mx, my; bool runX, runY; };
static float elemMargin(const Elem& e) { return e.type == ET_SHAPE ? e.rim + 3 : e.finish == FI_GLOW ? 28.f : 4.f; }
static bool evenShape(const Elem& e, int axes) {   // does it look the same when mirrored left-right (1), up-down (2) or both (3) in place?
    if (e.type == ET_TEXT || e.type == ET_SYMBOL || e.type == ET_TRIM) return true; if (wrapf(e.rot + .5f, 90) >= 1) return axes == 3 || (e.type == ET_SHAPE && e.kind == SH_PILL && fabsf(e.w - e.h) < .5f); if (e.type != ET_SHAPE) return true;
    bool turned = fabsf(wrapf(e.rot, 180) - 90) < 1; int local = axes == 3 || !turned ? axes : 3 - axes; if (e.kind == SH_TRI || e.kind == SH_ELL || e.kind == SH_PIPE || e.kind == SH_CYBER) return false; return e.kind == SH_WEDGE ? local == 1 : e.kind == SH_ARCH ? local == 2 : true;
}

static void boxBlur(const std::vector<float>& in, std::vector<float>& out, int w, int h, int r, bool wx, bool wy) {
    r = std::max(1, std::min(r, std::min(w, h) / 2 - 1)); std::vector<float> tmp(in.size()); out.resize(in.size()); float k = 1.f / (2 * r + 1); auto ix = [](int i, int n, bool wr) { return wr ? (i % n + n) % n : i < 0 ? 0 : i >= n ? n - 1 : i; };
    parallelFor(h, 32, [&](int a, int b) { for (int y = a; y < b; y++) { const float* s = &in[(size_t)y * w]; float* o = &tmp[(size_t)y * w]; double m = 0; for (int i = -r; i <= r; i++) m += s[ix(i, w, wx)]; for (int x = 0; x < w; x++) { o[x] = (float)m * k; m += s[ix(x + r + 1, w, wx)] - s[ix(x - r, w, wx)]; } } });
    parallelFor(w, 64, [&](int a, int b) { std::vector<double> m(b - a, 0.0); for (int i = -r; i <= r; i++) { const float* s = &tmp[(size_t)ix(i, h, wy) * w]; for (int x = a; x < b; x++) m[x - a] += s[x]; } for (int y = 0; y < h; y++) { const float* p = &tmp[(size_t)ix(y + r + 1, h, wy) * w]; const float* q = &tmp[(size_t)ix(y - r, h, wy) * w]; float* o = &out[(size_t)y * w]; for (int x = a; x < b; x++) { o[x] = (float)m[x - a] * k; m[x - a] += p[x] - q[x]; } } });
}

// ox, oy slide the whole texture around its torus (the self test uses that to prove the seams are clean)
static void compose(const Tex& t, const Pal& pal, float S, Maps& M, float ox = 0, float oy = 0) {
    const int w = (int)(t.w * S + .5f), h = (int)(t.h * S + .5f); Ctx c; c.S = S; c.pal = &pal; c.W = (float)t.w; c.H = (float)t.h; std::vector<Px> px((size_t)w * h);
    const int kx0 = t.tileX ? -1 : 0, kx1 = t.tileX ? 1 : 0, ky0 = t.tileY ? -1 : 0, ky1 = t.tileY ? 1 : 0;
    std::vector<Draw> dr;
    for (auto& e : t.el) {
        Draw d; d.e = &e; d.mx = d.my = 1; d.runX = d.runY = false; float r = e.type == ET_TRIM ? 0 : e.rot * PI / 180; d.cs = cosf(r); d.sn = sinf(r); d.x = t.tileX ? wrapf(e.x - ox, c.W) : e.x; d.y = t.tileY ? wrapf(e.y - oy, c.H) : e.y; float m = elemMargin(e), hx = e.w / 2 + m, hy = e.h / 2 + m; d.ex = fabsf(d.cs) * hx + fabsf(d.sn) * hy; d.ey = fabsf(d.sn) * hx + fabsf(d.cs) * hy; d.halo = m;
        if (e.type == ET_SYMBOL || (e.type == ET_TEXT && e.text[0])) { StampKey k; k.text = e.type == ET_TEXT; k.kind = k.text ? e.face : e.kind; k.n = k.text ? 0 : e.count; k.w = e.weight; k.gap = k.text ? e.gap : 0; k.asp = e.w / e.h; k.res = (int)(std::max(e.w, e.h) * S); if (k.text) k.s = e.text; d.st = getStamp(k); }
        if (e.type == ET_SHAPE) {
            bool turned = fabsf(wrapf(e.rot, 180) - 90) < .5f, flat = wrapf(e.rot + .5f, 180) < 1; if (flat) { d.runX = t.tileX && e.w > t.w - 1; d.runY = t.tileY && e.h > t.h - 1; } if (turned) { d.runX = t.tileY && e.w > t.h - 1; d.runY = t.tileX && e.h > t.w - 1; }
            d.poly = std::make_shared<Poly>(makePoly(e.kind, e.w, e.h, e.weight, e.gap, e.corner, e.count, d.runX, d.runY));
        }
        // the element and its mirror images around the middle of the texture; an image that lands on an identical one is left out
        int done[4], nd = 0;
        for (int m = 0; m < 4; m++) {
            if (m & ~e.mirror) continue; Draw q = d; float X = m & 1 ? t.w - e.x : e.x, Y = m & 2 ? t.h - e.y : e.y; bool twin = false;
            for (int i = 0; i < nd; i++) { float X2 = done[i] & 1 ? t.w - e.x : e.x, Y2 = done[i] & 2 ? t.h - e.y : e.y, dx = fabsf(X - X2), dy = fabsf(Y - Y2); if (t.tileX) dx = std::min(dx, fabsf(c.W - dx)); if (t.tileY) dy = std::min(dy, fabsf(c.H - dy)); if (dx + dy < .5f && evenShape(e, m ^ done[i])) twin = true; }
            if (twin) continue; done[nd++] = m; q.x = t.tileX ? wrapf(X - ox, c.W) : X; q.y = t.tileY ? wrapf(Y - oy, c.H) : Y; if (e.type != ET_TEXT && e.type != ET_SYMBOL) { q.mx = m & 1 ? -1.f : 1.f; q.my = m & 2 ? -1.f : 1.f; } dr.push_back(q);
        }
    }
    const vec3 rec = pal.c[C_RECESS]; const float iS = 1 / S;
    parallelFor(h, 16, [&](int ya, int yb) {
        for (int y = ya; y < yb; y++) for (int x = 0; x < w; x++) { Px& p = px[(size_t)y * w + x]; p.col = rec; p.h = -7; p.ro = .7f; p.me = 0; p.em = vec3(0); p.gap = 1; }
        for (auto& P : t.plates) {
            float X = t.tileX ? wrapf(P.x - ox, c.W) : P.x, Y = t.tileY ? wrapf(P.y - oy, c.H) : P.y, hx = (P.w - t.gap) / 2, hy = (P.h - t.gap) / 2, cx = X + P.w / 2, cy = Y + P.h / 2; float pm = pal.m[P.tone]; vec3 col = pal.c[P.tone] * (1 + P.shade), mc = metalC(c);
            for (int ky = ky0; ky <= ky1; ky++) {
                int y0 = std::max(ya, (int)floorf((Y + ky * c.H) * S)), y1 = std::min(yb, (int)ceilf((Y + ky * c.H + P.h) * S)); if (y0 >= y1) continue;
                for (int kx = kx0; kx <= kx1; kx++) {
                    int x0 = std::max(0, (int)floorf((X + kx * c.W) * S)), x1 = std::min(w, (int)ceilf((X + kx * c.W + P.w) * S));
                    for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) {
                        float lx = (x + .5f) * iS - cx - kx * c.W, ly = (y + .5f) * iS - cy - ky * c.H, d = boxD(lx, ly, hx, hy, t.corner, t.style), a = cov(c, d); if (a <= 0) continue;
                        Px& p = px[(size_t)y * w + x]; put(p, col, a, lerpf(.46f, .36f, pm), pm); p.gap *= 1 - a; float H = P.lift * bevelP(d, t.bevel) - 7 * (1 - bevelP(d, t.bevel));
                        if (P.detail == PD_LINE || P.detail == PD_LINESCREWS) { float d2 = boxD(lx, ly, hx - 14, hy - 14, std::max(0.f, t.corner - 4), t.style), g = cov(c, fabsf(d2) - 1.1f); H -= 2 * g; p.col = mix(p.col, rec, .5f * g); }
                        if (P.detail == PD_STEP) { float d2 = boxD(lx, ly, hx - 20, hy - 20, std::max(0.f, t.corner - 4), t.style); H += 3 * bevelP(d2, 4); if (d2 > 0 && d2 < 1.5f) p.col = p.col * .88f; }
                        if (P.detail == PD_PINSTRIPE) { float d2 = boxD(lx, ly, hx - 12, hy - 12, std::max(0.f, t.corner - 4), t.style), g = cov(c, fabsf(d2 + 2) - 2); put(p, pal.c[C_ACCENT], g, .42f); }
                        p.h = lerpf(p.h, H, a);
                        if (P.detail == PD_SCREWS || P.detail == PD_LINESCREWS) { float in = P.detail == PD_SCREWS ? 17.f : 28.f; screwAt(c, p, fabsf(lx) - hx + in, fabsf(ly) - hy + in, 4.5f, mc); }
                    }
                }
            }
        }
        for (auto& d : dr) {
            const Elem& e = *d.e;
            if (e.type == ET_TRIM) {
                float at = e.vert ? d.x : d.y, len = trimLen(e, t.w, t.h), th = e.h / 2 + 3; bool wr = e.vert ? t.tileX : t.tileY; float per = e.vert ? c.W : c.H;
                for (int k = wr ? -1 : 0; k <= (wr ? 1 : 0); k++) {
                    float A = at + k * per; int y0 = ya, y1 = yb, x0 = 0, x1 = w; if (e.vert) { x0 = std::max(0, (int)floorf((A - th) * S)); x1 = std::min(w, (int)ceilf((A + th) * S)); } else { y0 = std::max(ya, (int)floorf((A - th) * S)); y1 = std::min(yb, (int)ceilf((A + th) * S)); }
                    for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) { float X = (x + .5f) * iS, Y = (y + .5f) * iS; shadeTrim(c, e, px[(size_t)y * w + x], e.vert ? Y + oy : X + ox, e.vert ? X - A : Y - A, len); }
                }
                continue;
            }
            for (int ky = ky0; ky <= ky1; ky++) {
                float cy = d.y + ky * c.H; int y0 = std::max(ya, (int)floorf((cy - d.ey) * S)), y1 = std::min(yb, (int)ceilf((cy + d.ey) * S)); if (y0 >= y1) continue;
                for (int kx = kx0; kx <= kx1; kx++) {
                    float cx = d.x + kx * c.W; int x0 = std::max(0, (int)floorf((cx - d.ex) * S)), x1 = std::min(w, (int)ceilf((cx + d.ex) * S));
                    for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) {
                        float X = ((x + .5f) * iS - cx) * d.mx, Y = ((y + .5f) * iS - cy) * d.my, lx = X * d.cs + Y * d.sn, ly = -X * d.sn + Y * d.cs; if (e.flip) lx = -lx; Px& p = px[(size_t)y * w + x];
                        float chip = 0; const vec3 c0 = p.col; const float r0 = p.ro, m0 = p.me;   // worn paint: flakes where the surface below shows again
                        if (t.wear > .05f && e.finish == FI_PAINT && (e.type == ET_SYMBOL || e.type == ET_TEXT || e.type == ET_LINE)) { float U = (x + .5f) * iS + ox, V = (y + .5f) * iS + oy, nz = tnoise(U / 4, V / 4, t.w / 4, t.h / 4, 41) * .45f + tnoise(U / 32, V / 32, t.w / 32, t.h / 32, 42) * .55f; chip = sat((nz - .98f + t.wear * .8f) * 14) * .9f; }
                        switch (e.type) {
                        case ET_SHAPE: { if (fabsf(lx) > e.w / 2 + (d.runX ? 0 : d.halo) || fabsf(ly) > e.h / 2 + (d.runY ? 0 : d.halo)) break; float dd = d.poly->dist(lx, ly); if (dd < d.halo) shadeShape(c, e, p, dd); break; }
                        case ET_PANEL: shadePanel(c, e, p, lx, ly); break;
                        case ET_INSET: shadeInset(c, e, p, lx, ly); break;
                        case ET_BOLTS: shadeBolts(c, e, p, lx, ly); break;
                        case ET_LINE: finish(c, e, p, lineD(e, lx, ly), std::max(1.f, e.kind == LK_BLOCK ? std::min(e.w, e.h) / 2 : e.rim / 2), d.halo, lineD(e, lx, ly), lx, ly); break;
                        default: if (d.st) {
                            const Stamp& s = *d.st; float u = e.w / (s.w - 2 * s.pad), v = e.h / (s.h - 2 * s.pad), sx = (lx + e.w / 2) / u + s.pad, sy = (ly + e.h / 2) / v + s.pad; if (sx < 0 || sy < 0 || sx > s.w || sy > s.h) break;
                            float q = std::min(u, v); finish(c, e, p, stampAt(s, s.d, sx, sy) * q, s.maxIn * q, std::min(d.halo, s.pad * q * .95f), e.finish == FI_CHROME ? stampAt(s, s.soft, sx, sy) * q : 0, lx, ly); } break;
                        }
                        if (chip > 0) { p.col = mix(p.col, c0, chip); p.ro = lerpf(p.ro, r0, chip); p.me = lerpf(p.me, m0, chip); }
                    }
                }
            }
        }
    });
    // height based passes
    size_t N = (size_t)w * h; M.w = w; M.h = h; M.tx = t.tileX; M.ty = t.tileY; M.S = S; M.height.resize(N); for (size_t i = 0; i < N; i++) M.height[i] = px[i].h;
    static const float RAD[6] = { 2, 5, 11, 22, 42, 74 }; float DIRX[16], DIRY[16]; for (int k = 0; k < 16; k++) { DIRX[k] = cosf((k + .5f) * PI / 8); DIRY[k] = sinf((k + .5f) * PI / 8); }
    std::vector<float> b0, b1;boxBlur(M.height, b0, w, h, std::max(1, (int)(2 * S + .5f)), t.tileX, t.tileY); boxBlur(M.height, b1, w, h, std::max(1, (int)(7 * S + .5f)), t.tileX, t.tileY);    M.a.resize(N); M.b.resize(N); M.c.resize(N); const float wear = t.wear; const int nx = std::max(1, t.w / 8), ny = std::max(1, t.h / 8);
    parallelFor(h, 32, [&](int ya, int yb) { for (int y = ya; y < yb; y++) for (int x = 0; x < w; x++) {
        size_t i = (size_t)y * w + x; Px& p = px[i]; auto at = [&](int X, int Y) { X = t.tileX ? (X + w) % w : std::max(0, std::min(w - 1, X)); Y = t.tileY ? (Y + h) % h : std::max(0, std::min(h - 1, Y)); return M.height[(size_t)Y * w + X]; };
        float gx = (at(x + 1, y) - at(x - 1, y)) * .5f * S, gy = (at(x, y + 1) - at(x, y - 1)) * .5f * S, il = 1 / sqrtf(gx * gx + gy * gy + 1);
        // how much of the sky each point sees: the steepest thing in sixteen directions, looked up in blurred relief further out
        float occ = 0; for (int k = 0; k < 16; k++) {
            float best = 0; for (int q = k & 1; q < 6; q += 2) { float R = RAD[q] * (k & 2 ? 1.f : .8f); int X = x + (int)floorf(DIRX[k] * R * S + .5f), Y = y + (int)floorf(DIRY[k] * R * S + .5f); if (t.tileX) X = ((X % w) + w) % w; else X = std::max(0, std::min(w - 1, X)); if (t.tileY) Y = ((Y % h) + h) % h; else Y = std::max(0, std::min(h - 1, Y)); const std::vector<float>& B = q < 2 ? M.height : q < 4 ? b0 : b1; best = std::max(best, (B[(size_t)Y * w + X] - p.h) / R); }
            occ += best / sqrtf(1 + best * best); }
        float ao = 1 - clampf(occ / 16 * 1.25f, 0, .92f);
        float U = (x + .5f) * iS + ox, V = (y + .5f) * iS + oy, big = tnoise(U / 64, V / 64, t.w / 64, t.h / 64, 11), mid = tnoise(U / 8, V / 8, nx, ny, 23), fine = hashf((int)floorf(wrapf(U, c.W)), (int)floorf(wrapf(V, c.H)), 5) - .5f;
        float edge = sat((p.h - b0[i]) * 1.1f - .15f); vec3 col = p.col; float ro = p.ro + (big - .5f) * .05f + fine * .03f * (1 - p.me);
        if (wear > 0) { float s = edge * sat((mid * .45f + big * .8f - .85f + wear) * 3.5f) * std::min(1.f, wear * 2); col = mix(col, vec3(.72f, .72f, .7f), s * .55f * (1 - p.me)); ro = lerpf(ro, .3f, s); float g = sat((1 - ao) * 1.8f) * wear * (.4f + big) + wear * wear * .35f * sat(big * 1.6f - .5f) * mid; col = mix(col, vec3(.13f, .12f, .11f), sat(g) * .7f); ro += sat(g) * .3f; }
        // uneven gloss: broad smeared patches, strongest on bare metal
        float pat = smooth01((tnoise(U / 128, V / 128, t.w / 128, t.h / 128, 51) * .42f + tnoise(U / 64, V / 32, t.w / 64, t.h / 32, 52) * .26f + tnoise(U / 32, V / 16, t.w / 32, t.h / 16, 54) * .17f + tnoise(U / 8, V / 8, nx, ny, 53) * .1f + tnoise(U / 2, V / 2, t.w / 2, t.h / 2, 55) * .05f - .5f) * 1.9f + .5f) - .5f, ps = std::min(1.f, .4f + wear * 3);
        ro += pat * (.06f + .12f * p.me) * ps; col = col * (1 + pat * (.02f + .02f * p.me) * ps + (big - .5f) * .01f + fine * .014f);
        M.a[i] = packRGBA(col.x, col.y, col.z, ao); M.b[i] = packRGBA(-gx * il * .5f + .5f, gy * il * .5f + .5f, clampf(ro, .04f, 1), p.me); M.c[i] = packRGBA(p.em.x, p.em.y, p.em.z, p.h / (2 * HEIGHT_RANGE) + .5f); } });
}

// ---- the same lighting as shaders/view.frag, for thumbnails and the baked "lit" export
static vec3 envStudio(vec3 r) { return mix(vec3(.17f, .18f, .2f), vec3(1.0f, 1.02f, 1.06f), smooth01((r.y * .5f + .38f) / .85f)); }
// walks from a point toward the light over the height map; 1: lit, 0: in shadow
static float shadowAt(const Maps& m, int x, int y, float ang) {
    float dx = cosf(ang), dy = -sinf(ang), h = m.height[(size_t)y * m.w + x], occ = 0, r = 1.6f;
    for (int i = 0; i < 18; i++, r = r * 1.2f + .6f) { int X = x + (int)floorf(dx * r * m.S + .5f), Y = y + (int)floorf(dy * r * m.S + .5f); if (m.tx) X = ((X % m.w) + m.w) % m.w; else if (X < 0 || X >= m.w) break; if (m.ty) Y = ((Y % m.h) + m.h) % m.h; else if (Y < 0 || Y >= m.h) break; occ = std::max(occ, (m.height[(size_t)Y * m.w + X] - h - r * 1.0667f) / (1.5f + r * .3f)); }
    return 1 - sat(occ);
}
static vec3 litPixel(u32 a, u32 b, u32 c, float ang, float sh) {
    auto ch = [](u32 v, int s) { return (v >> s & 255) / 255.f; }; vec3 al(ch(a, 0), ch(a, 8), ch(a, 16)); al = al * al; float ao = ch(a, 24), nx = ch(b, 0) * 2 - 1, ny = ch(b, 8) * 2 - 1, ro = ch(b, 16), me = ch(b, 24); vec3 n(nx, ny, sqrtf(std::max(.02f, 1 - nx * nx - ny * ny))); n = norm(n); vec3 em(ch(c, 0), ch(c, 8), ch(c, 16)); em = em * em;
    vec3 L = norm(vec3(cosf(ang) * .75f, sinf(ang) * .75f, .8f)), V(0, 0, 1), H = norm(L + V); float nl = std::max(0.f, dot(n, L)), nh = std::max(0.f, dot(n, H)), a2 = ro * ro; a2 *= a2; float dn = nh * nh * (a2 - 1) + 1, sp = std::min(6.f, a2 / (4 * dn * dn + 1e-4f)); vec3 F = mix(vec3(.04f), al, me), r = n * (2 * n.z) - V;
    vec3 o = al * (1 - me) * (.4f * ao * (1 + .45f * n.y) + .92f * nl * sh * lerpf(1, ao, .35f)) + F * (sp * nl * sh) + envStudio(r) * F * (ao * (.4f + .6f * sh) * (1.25f - ro * .6f)) + em * 1.25f; return vec3(sqrtf(sat(o.x)), sqrtf(sat(o.y)), sqrtf(sat(o.z)));
}
static u32 litPacked(const Maps& m, size_t i, float ang) { vec3 v = litPixel(m.a[i], m.b[i], m.c[i], ang, shadowAt(m, (int)(i % m.w), (int)(i / m.w), ang)); return packRGBA(v.x, v.y, v.z, 1); }
