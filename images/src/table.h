// table.h - THE TABLE: three black cards whose silver lines are gone, and a cat asleep next to them.
// Follow the lines with the pen. Fast lines are loud. When the ears twitch, lift the pen: an open eye and a pen on the
// card means a paw, and the paw takes the last lines with it.
#pragma once
#include "pen.h"

struct Line { std::vector<vec2> p; std::vector<float> at; float ink = 1; float len() const { return at.empty() ? 0 : at.back(); } };
// cards are 1.276 wide and 2 high, the middle is 0,0 and y goes down
struct Card {
    std::vector<Line> trace, deco; const char* name = "";
    static Line fin(const std::vector<vec2>& q) { Line l; float s = 0; for (size_t i = 0; i < q.size(); i++) { if (!i) { l.p.push_back(q[0]); l.at.push_back(0); continue; } float d = hypotf(q[i].x - q[i - 1].x, q[i].y - q[i - 1].y); int n = tmax(1, (int)(d / 0.02f)); for (int k = 1; k <= n; k++) { float t = k / (float)n; l.p.push_back(V2(lerpf(q[i - 1].x, q[i].x, t), lerpf(q[i - 1].y, q[i].y, t))); l.at.push_back(s + d * t); } s += d; } return l; }
    static std::vector<vec2> arc(float x, float y, float rx, float ry, float a, float b) { std::vector<vec2> v; int n = tmax(20, (int)(fabsf(b - a) * tmax(rx, ry) * 45)); for (int i = 0; i <= n; i++) { float t = lerpf(a, b, i / (float)n); v.push_back(V2(x + cosf(t) * rx, y + sinf(t) * ry)); } return v; }
    static std::vector<vec2> bez(vec2 a, vec2 b, vec2 c, vec2 d) { std::vector<vec2> v; for (int i = 0; i <= 28; i++) { float t = i / 28.0f, u = 1 - t, w0 = u * u * u, w1 = 3 * u * u * t, w2 = 3 * u * t * t, w3 = t * t * t; v.push_back(V2(a.x * w0 + b.x * w1 + c.x * w2 + d.x * w3, a.y * w0 + b.y * w1 + c.y * w2 + d.y * w3)); } return v; }
    void tr(const std::vector<vec2>& v) { trace.push_back(fin(v)); }
    void de(const std::vector<vec2>& v, float ink = 0.8f) { deco.push_back(fin(v)); deco.back().ink = ink; }
    void circle(float x, float y, float r, float ink = 0.8f) { de(arc(x, y, r, r, 0, 2 * PI), ink); }
    void star(float x, float y, float r) { for (int i = 0; i < 4; i++) { float a = PI * i / 4, q = i & 1 ? r * 0.45f : r; de({ V2(x - cosf(a) * q, y - sinf(a) * q), V2(x + cosf(a) * q, y + sinf(a) * q) }); } }
    static std::vector<vec2> leaf(float x, float y, float a, float l, float w) { std::vector<vec2> v; for (int i = 0; i <= 32; i++) { float t = i / 32.0f, u = t < 0.5f ? t * 2 : 2 - t * 2, s = (t < 0.5f ? 1 : -1) * w * sinf(PI * powf(u, 0.8f)); v.push_back(V2(x + cosf(a) * u * l - sinf(a) * s, y + sinf(a) * u * l + cosf(a) * s)); } return v; }
    void words(const std::string& s, float y, float size, float ink = 0.9f) {
        float u = size / 6, px = -Pen::width(s, size) / 2; for (char c : s) { const char* g = Pen::glyph(c); std::vector<vec2> v; for (;; g++) { if (*g == ' ' || !*g) { if (v.size() > 1) de(v, ink); v.clear(); if (!*g) break; continue; } v.push_back(V2(px + (g[0] - '0') * u, y + (g[1] - '0') * u)); g++; } px += 6.1f * u; }
    }
    void build(int k) {
        if (k == 0) {
            name = "SEVEN OF BLADES"; words("VII", -0.90f, 0.09f); tr({ V2(-0.055f, 0.42f), V2(-0.055f, -0.50f), V2(0, -0.68f), V2(0.055f, -0.50f), V2(0.055f, 0.42f) }); tr(bez(V2(-0.24f, 0.36f), V2(-0.12f, 0.50f), V2(0.12f, 0.50f), V2(0.24f, 0.36f))); { std::vector<vec2> v = { V2(0, 0.48f), V2(0, 0.66f) }, c = arc(0, 0.72f, 0.06f, 0.06f, -PI / 2, 1.5f * PI); v.insert(v.end(), c.begin(), c.end()); tr(v); }
            tr({ V2(-0.52f, -0.70f), V2(-0.36f, -0.50f), V2(-0.45f, -0.30f), V2(-0.23f, -0.08f), V2(-0.36f, 0.14f), V2(-0.20f, 0.30f), V2(-0.40f, 0.52f), V2(-0.30f, 0.76f) }); std::vector<vec2> stem = bez(V2(0.16f, 0.80f), V2(0.56f, 0.45f), V2(0.12f, 0.10f), V2(0.42f, -0.24f)); tr(stem);
            for (int i = 0; i < 3; i++) { vec2 p = stem[7 + i * 7]; tr(leaf(p.x, p.y, i & 1 ? -0.1f : -2.4f, i & 1 ? 0.19f : 0.17f, 0.055f)); }
            for (int i = 0; i < 6; i++) { float x = 0.17f + 0.068f * i, a = -PI / 2 + 0.05f * i; vec2 b = V2(x, -0.40f), t = V2(x + cosf(a) * 0.32f, -0.40f + sinf(a) * 0.32f); de({ b, t }); de({ V2(b.x - 0.024f, b.y - 0.07f), V2(b.x + 0.028f, b.y - 0.066f) }); }
            de({ V2(0, 0.40f), V2(0, -0.52f) }, 0.45f); for (int i = 0; i < 46; i++) { float y = -0.74f + i * 0.033f, x1 = -0.52f; const vec2 C[8] = { V2(-0.52f, -0.70f), V2(-0.36f, -0.50f), V2(-0.45f, -0.30f), V2(-0.23f, -0.08f), V2(-0.36f, 0.14f), V2(-0.20f, 0.30f), V2(-0.40f, 0.52f), V2(-0.30f, 0.76f) }; for (int j = 0; j < 7; j++) if (y >= C[j].y && y < C[j + 1].y) x1 = lerpf(C[j].x, C[j + 1].x, (y - C[j].y) / (C[j + 1].y - C[j].y)); if (x1 - 0.02f > -0.54f) de({ V2(-0.55f, y), V2(x1 - 0.02f, y) }, 0.45f); }
            for (int i = 0; i < 5; i++) { vec2 a = V2(-0.23f - 0.03f * (i & 1), -0.08f + 0.1f * i); de({ a, V2(a.x + 0.10f, a.y - 0.05f + 0.03f * i) }, 0.6f); }
        } else if (k == 1) {
            name = "ACE OF VINES"; words("I", -0.90f, 0.09f); tr(arc(0, 0.76f, 0.50f, 0.50f, PI, 2 * PI)); tr(arc(0, 0.76f, 0.28f, 0.28f, 2 * PI, PI)); tr(bez(V2(0, 0.26f), V2(0.16f, 0.06f), V2(-0.16f, -0.04f), V2(0, -0.24f)));
            { std::vector<vec2> v; for (int i = 0; i <= 160; i++) { float a = PI / 2 + 2 * PI * i / 160, r = 0.25f * (0.62f + 0.38f * cosf(6 * (a - PI / 2))); v.push_back(V2(cosf(a) * r, -0.48f + sinf(a) * r)); } tr(v); }
            for (int s = -1; s <= 1; s += 2) { std::vector<vec2> v = bez(V2(0.02f * s, 0.16f), V2(0.22f * s, 0.26f), V2(0.54f * s, 0.16f), V2(0.53f * s, -0.06f)); for (int i = 1; i <= 110; i++) { float t = i / 110.0f, a = -t * 4.2f * PI * 0.8f, r = 0.19f * (1 - 0.86f * t); v.push_back(V2((0.34f + cosf(a) * r) * s, -0.06f + sinf(a) * r)); } tr(v); }
            circle(0, -0.48f, 0.07f); circle(0, -0.48f, 0.03f); for (int i = 0; i < 6; i++) { float a = PI / 2 + PI / 3 * i; de({ V2(cosf(a) * 0.08f, -0.48f + sinf(a) * 0.08f), V2(cosf(a) * 0.20f, -0.48f + sinf(a) * 0.20f) }, 0.5f); } for (int i = 0; i < 24; i++) { float a = 2 * PI * i / 24; de({ V2(cosf(a) * 0.285f, -0.48f + sinf(a) * 0.285f), V2(cosf(a) * (i & 1 ? 0.31f : 0.34f), -0.48f + sinf(a) * (i & 1 ? 0.31f : 0.34f)) }, 0.6f); }
            for (int i = 0; i < 13; i++) { float a = PI + PI * (i + 0.5f) / 13; vec2 c = V2(cosf(a) * 0.39f, 0.76f + sinf(a) * 0.39f); circle(c.x, c.y, 0.036f, 0.7f); if (i < 12) { a = PI + PI * (i + 1) / 13; de({ V2(cosf(a) * 0.29f, 0.76f + sinf(a) * 0.29f), V2(cosf(a) * 0.49f, 0.76f + sinf(a) * 0.49f) }, 0.6f); } } for (int i = 0; i < 7; i++) { float a = PI + PI * (i + 0.5f) / 7; de(leaf(cosf(a) * 0.07f, 0.76f + sinf(a) * 0.07f, a, 0.19f, 0.035f), 0.7f); } de(arc(0, 0.76f, 0.07f, 0.07f, PI, 2 * PI)); de({ V2(-0.52f, 0.76f), V2(0.52f, 0.76f) });
            for (int s = -1; s <= 1; s += 2) for (int i = 0; i < 4; i++) { static const float X[4] = { 0.17f, 0.33f, 0.52f, 0.46f }, Y[4] = { 0.21f, 0.19f, 0.03f, -0.21f }, A[4] = { -1.2f, 1.1f, 0.9f, -0.9f }; float a = s > 0 ? A[i] : PI - A[i]; de(leaf(X[i] * s, Y[i], a, i > 1 ? 0.07f : 0.11f, 0.026f)); } for (int s = -1; s <= 1; s += 2) { star(0.44f * s, -0.70f, 0.05f); star(0.47f * s, -0.42f, 0.03f); }
        } else {
            name = "THE MOON"; words("XVIII", -0.90f, 0.09f); tr(arc(0, -0.50f, 0.25f, 0.25f, -PI / 2, 1.5f * PI)); { std::vector<vec2> v, a = bez(V2(0.02f, -0.745f), V2(-0.08f, -0.68f), V2(-0.08f, -0.60f), V2(-0.05f, -0.565f)), b = bez(V2(-0.05f, -0.565f), V2(-0.09f, -0.53f), V2(-0.13f, -0.49f), V2(-0.12f, -0.47f)), c = bez(V2(-0.12f, -0.47f), V2(-0.03f, -0.46f), V2(-0.12f, -0.42f), V2(-0.08f, -0.40f)), d = bez(V2(-0.08f, -0.40f), V2(-0.10f, -0.34f), V2(-0.05f, -0.28f), V2(0.02f, -0.255f)); for (auto* q : { &a, &b, &c, &d }) v.insert(v.end(), q->begin(), q->end()); tr(v); }
            for (int s = -1; s <= 1; s += 2) { std::vector<vec2> v = { V2(-0.50f, 0.20f), V2(-0.47f, -0.16f), V2(-0.52f, -0.16f), V2(-0.52f, -0.26f), V2(-0.46f, -0.26f), V2(-0.46f, -0.22f), V2(-0.41f, -0.22f), V2(-0.41f, -0.26f), V2(-0.35f, -0.26f), V2(-0.35f, -0.22f), V2(-0.30f, -0.22f), V2(-0.30f, -0.26f), V2(-0.25f, -0.26f), V2(-0.25f, -0.16f), V2(-0.30f, -0.16f), V2(-0.27f, 0.20f) }; if (s > 0) for (vec2& p : v) p.x = -p.x; tr(v); }
            vec2 L[4] = { V2(-0.03f, 0.02f), V2(-0.30f, 0.20f), V2(0.18f, 0.28f), V2(-0.20f, 0.54f) }, R[4] = { V2(0.03f, 0.02f), V2(-0.16f, 0.20f), V2(0.44f, 0.28f), V2(0.20f, 0.54f) }; tr(bez(L[0], L[1], L[2], L[3])); tr(bez(R[0], R[1], R[2], R[3]));
            for (int s = -1; s <= 1; s += 2) { std::vector<vec2> v; for (int i = 0; i <= 70; i++) { float a = PI + 2 * PI * i / 70 - 0.0f; v.push_back(V2(s * 0.115f * (cosf(a) - sinf(a) * sinf(a) * 0.707f + 0.2f), 0.68f + s * 0.056f + 0.095f * cosf(a) * sinf(a))); } tr(v); }
            circle(0, 0.68f, 0.148f); circle(0, 0.68f, 0.160f, 0.5f); circle(0, -0.50f, 0.265f, 0.5f); for (int i = 0; i < 32; i++) { float a = 2 * PI * i / 32, r = i & 1 ? 0.31f : 0.35f; vec2 q = V2(cosf(a), sinf(a)); if (-0.5f + q.y * r > -0.16f || -0.5f + q.y * r < -0.79f) continue; de({ V2(q.x * 0.28f, -0.50f + q.y * 0.28f), V2(q.x * r, -0.50f + q.y * r) }, 0.7f); } de(arc(-0.02f, -0.56f, 0.030f, 0.014f, 0, 2 * PI)); de(arc(-0.02f, -0.585f, 0.045f, 0.018f, PI, 2 * PI)); circle(0.10f, -0.62f, 0.028f, 0.5f); circle(0.13f, -0.44f, 0.04f, 0.5f); circle(0.06f, -0.36f, 0.018f, 0.5f);
            static const float SX[8] = { -0.45f, -0.50f, -0.36f, 0.46f, 0.50f, 0.37f, -0.47f, 0.44f }, SY[8] = { -0.72f, -0.52f, -0.40f, -0.74f, -0.50f, -0.38f, -0.36f, -0.62f }; for (int i = 0; i < 8; i++) star(SX[i], SY[i], i % 3 ? 0.028f : 0.05f);
            for (int s = -1; s <= 1; s += 2) { de({ V2(0.42f * s, 0.20f), V2(0.42f * s, 0.10f), V2(0.385f * s, 0.06f), V2(0.35f * s, 0.10f), V2(0.35f * s, 0.20f) }); de({ V2(0.385f * s, -0.12f), V2(0.385f * s, -0.04f) }); for (int i = 0; i < 4; i++) { float x = (0.18f + 0.11f * i) * s, y = 0.42f + 0.05f * (i & 1) + (i == 0 ? 0.24f : 0), h = 0.16f; if (i == 0) x = 0.30f * s; de({ V2(x - 0.045f, y), V2(x, y - h), V2(x + 0.045f, y), V2(x - 0.045f, y) }); de({ V2(x, y - h), V2(x, y + 0.035f) }, 0.6f); for (int j = 1; j < 4; j++) de({ V2(x, y - h + j * 0.04f), V2(x + 0.0113f * j, y - h + j * 0.04f + 0.02f) }, 0.5f); } de({ V2(0.55f * s, 0.20f), V2(0.24f * s, 0.20f) }); }
            for (int i = 0; i < 13; i++) { float t = (i + 0.5f) / 13; auto q = [&](vec2* b) { float u = 1 - t; return V2(b[0].x * u * u * u + 3 * b[1].x * u * u * t + 3 * b[2].x * u * t * t + b[3].x * t * t * t, b[0].y * u * u * u + 3 * b[1].y * u * u * t + 3 * b[2].y * u * t * t + b[3].y * t * t * t); }; vec2 a = q(L), b = q(R); de({ V2(lerpf(a.x, b.x, 0.25f), a.y), V2(lerpf(a.x, b.x, 0.45f), a.y) }, 0.6f); de({ V2(lerpf(a.x, b.x, 0.58f), a.y + 0.014f), V2(lerpf(a.x, b.x, 0.78f), a.y + 0.014f) }, 0.6f); }
        }
        words(name, 0.865f, 0.055f);
    }
};

struct Table {
    enum { SLEEP, STIR, LOOK, STRIKE }; Card c[3]; int card = 0, cur = 0, cat = SLEEP, hits = 0; float prog = 0, t = 0, wake = 0, catT = 0, lookFor = 1.5f, spd = 0, doneT = -1, breath = 0, eye = 0, twitch = 0; bool won = false, evLine, evCard, evStir, evHit, evLook; Rng rng; vec4f pos[3]; float lift[3] = {};
    Table() { for (int i = 0; i < 3; i++) c[i].build(i); start(3); settle(true); }
    void start(u32 seed) { card = cur = hits = 0; cat = SLEEP; prog = t = catT = spd = eye = twitch = 0; wake = 0.1f; doneT = -1; won = false; rng.s = seed * 977 + 5; clearEv(); }
    void clearEv() { evLine = evCard = evStir = evHit = evLook = false; }
    const Line* line() const { return !won && doneT < 0 && cur < (int)c[card].trace.size() ? &c[card].trace[cur] : 0; }
    static vec2 along(const Line& l, float s) { size_t i = std::lower_bound(l.at.begin(), l.at.end(), s) - l.at.begin(); if (i == 0) return l.p[0]; if (i >= l.p.size()) return l.p.back(); float f = (s - l.at[i - 1]) / tmax(l.at[i] - l.at[i - 1], 1e-6f); return V2(lerpf(l.p[i - 1].x, l.p[i].x, f), lerpf(l.p[i - 1].y, l.p[i].y, f)); }
    vec4f goal(int i, bool fan) const { static const vec4f F[3] = { { 0.17f, 0.09f, -0.24f, 0.31f }, { 0.44f, 0.00f, 0.02f, 0.33f }, { 0.69f, 0.10f, 0.27f, 0.31f } }; if (fan) return F[i]; if (i == card) return { 0.42f, 0.02f, 0.035f, 0.435f }; return i < card ? vec4f{ 0.13f + 0.05f * i, 0.20f, -0.28f, 0.25f } : vec4f{ 0.72f - 0.03f * (i - card), 0.17f, 0.30f, 0.27f }; }
    void settle(bool fan, float dt = 9) { float e = 1 - expf(-7 * dt); for (int i = 0; i < 3; i++) { vec4f g = goal(i, fan); pos[i].x += (g.x - pos[i].x) * e; pos[i].y += (g.y - pos[i].y) * e; pos[i].z += (g.z - pos[i].z) * e; pos[i].w += (g.w - pos[i].w) * e; lift[i] += ((!fan && i == card ? 1.0f : 0.0f) - lift[i]) * e; } }
    void rest(float dt) { breath += dt * 1.15f; eye = approach(eye, 0, dt * 4); twitch = approach(twitch, 0, dt * 4); }

    // q: where the pen is, on the card
    void step(float dt, vec2 q, bool down) {
        clearEv(); if (won) { rest(dt); return; } t += dt; catT += dt; float moved = 0;
        if (doneT >= 0) { doneT += dt; if (doneT > 2.4f) { doneT = -1; cur = 0; prog = 0; if (++card >= 3) { card = 2; won = true; return; } } down = false; }
        const Line* l = line(); if (l && down && cat != STRIKE) { float best = 0.075f, to = prog; for (float s = prog; s <= tmin(prog + 0.16f, l->len()); s += 0.01f) { vec2 p = along(*l, s); float d = hypotf(p.x - q.x, p.y - q.y) - (s - prog) * 0.3f; if (d < best) { best = d; to = s; } } if (l->len() - to < 0.025f) to = l->len(); moved = to - prog; prog = to; if (prog >= l->len()) { cur++; prog = 0; evLine = true; if (cur >= (int)c[card].trace.size()) { doneT = 0; evCard = true; cat = SLEEP; catT = 0; wake = 0; } } }
        spd += (tmin(moved / dt, 6.0f) - spd) * (1 - expf(-10 * dt)); breath += dt * (cat == SLEEP ? 1.15f + 2.4f * wake : 0.0f);
        if (cat == SLEEP) { if (doneT < 0) wake += dt * (down && spd > 0.02f ? 0.045f + 0.10f * spd + 0.05f * spd * spd : -0.05f); wake = tmax(wake, 0.0f); if (wake >= 1) { cat = STIR; catT = 0; evStir = true; } }
        else if (cat == STIR) { if (catT > 0.85f) { cat = LOOK; catT = 0; lookFor = rng.f(1.1f, 2.3f); evLook = true; } }
        else if (cat == LOOK) { if (down && catT > 0.10f && line()) { cat = STRIKE; catT = 0; hits++; evHit = true; } else if (catT > lookFor) { cat = SLEEP; catT = 0; wake = rng.f(0, 0.45f); } }
        else { if (catT > 0.30f && catT - dt <= 0.30f) { cur = tmax(0, cur - 2); prog = 0; } if (catT > 0.95f) { cat = SLEEP; catT = 0; wake = 0; } }
        twitch = approach(twitch, cat == STIR ? 1.0f : 0.0f, dt * 8); eye = approach(eye, cat == LOOK || cat == STRIKE ? 1.0f : cat == STIR && catT > 0.6f ? 0.15f : 0.0f, dt * 7);
    }

    // ---- between the table and the screen
    float W = 1280, H = 720, zoom = 1, k = 1; void view(float w, float h) { W = w; H = h; zoom = tmin(1.0f, W / H / 1.74f); k = tmin(H / 720, W / 1100); }
    vec2 toScreen(int i, vec2 q) const { const vec4f& c4 = pos[i]; float x = q.x * c4.w, y = q.y * c4.w, cs = cosf(c4.z), sn = sinf(c4.z); return V2(W / 2 + (c4.x + cs * x - sn * y) * zoom * H, H / 2 + (c4.y + sn * x + cs * y) * zoom * H); }
    vec2 toCard(int i, float mx, float my) const { const vec4f& c4 = pos[i]; float x = (mx - W / 2) / (zoom * H) - c4.x, y = (my - H / 2) / (zoom * H) - c4.y, cs = cosf(c4.z), sn = sinf(c4.z); return V2((cs * x + sn * y) / c4.w, (-sn * x + cs * y) / c4.w); }
    // the lines of a card, but not where another card or the paw lies on it
    void lines(Pen& pen, int i, const Line& l, float from, float to, float r, float ink, const int* over, int no) const {
        vec2 a = V2(0, 0); bool was = false; for (size_t j = 0; j < l.p.size(); j++) { if (l.at[j] < from - 0.02f || l.at[j] > to + 0.001f) { was = false; continue; } vec2 s = toScreen(i, l.p[j]); bool on = true; for (int o = 0; o < no; o++) { vec2 q = toCard(over[o], s.x, s.y); if (fabsf(q.x) < 0.645f && fabsf(q.y) < 1.007f) on = false; } if (on && pawAt().z > 0.5f) on = !underPaw(s); if (on && was) pen.seg(a.x, a.y, s.x, s.y, r, r, ink); if (on) pen.disc(s.x, s.y, r, ink); a = s; was = on; }
    }
    vec4f pawAt() const { if (cat != STRIKE) return { 0, 0, 0, 0 }; float a = smooth(0, 0.28f, catT), b = smooth(0.5f, 0.95f, catT); return { lerpf(lerpf(-0.30f, 0.62f, a), -0.30f, b), lerpf(lerpf(-0.16f, 0.20f, a), -0.16f, b) + 0.10f * sinf(catT * 9) * a * (1 - b), 1, 0 }; }
    bool underPaw(vec2 s) const { vec4f p = pawAt(); float x = (s.x - W / 2) / (zoom * H), y = (s.y - H / 2) / (zoom * H), ax = p.x - 0.75f, ay = p.y - 0.30f, h = clampf(((x - ax) * 0.75f + (y - ay) * 0.30f) / (0.75f * 0.75f + 0.09f), 0, 1); return hypotf(x - ax - 0.75f * h, y - ay - 0.30f * h) < lerpf(0.085f, 0.055f, h); }
    void draw(FrameIn& fi, Pen& pen, bool fan) const {
        Globals& g = fi.g; fi.world3 = 2; g.tab[0] = g.tab[1] = 0; g.tab[2] = zoom; g.tab[3] = eye; vec4f pw = pawAt(); g.paw[0] = pw.x; g.paw[1] = pw.y; g.paw[2] = pw.z; g.paw[3] = 0; g.cardX[3][0] = twitch; g.cardX[3][1] = sinf(breath);
        int ord[3] = { 0, 1, 2 }; if (!fan) { ord[2] = card; int n = 0; for (int i = 0; i < 3; i++) if (i != card) ord[n++] = i; } for (int j = 0; j < 3; j++) { int i = ord[j]; const vec4f& p = pos[i]; g.card[j][0] = p.x; g.card[j][1] = p.y; g.card[j][2] = p.z; g.card[j][3] = p.w; g.cardX[j][0] = lift[i]; }
        for (int j = 0; j < 3; j++) {
            int i = ord[j]; const int* over = ord + j + 1; int no = 2 - j; float r = tmax(0.55f, 1.35f * k * pos[i].w / 0.435f); bool all = won || fan || i < card; float rev = all ? 9 : i == card && doneT >= 0 ? doneT * 1.2f - 1 : -9;
            for (int f = 0; f < 2; f++) { float x = f ? 0.575f : 0.595f, y = f ? 0.935f : 0.955f; Line b = Card::fin({ V2(-x, -y), V2(x, -y), V2(x, y), V2(-x, y), V2(-x, -y) }); lines(pen, i, b, 0, 99, r * 0.55f, f ? 0.40f : 0.75f, over, no); }
            for (const Line& l : c[i].deco) if (l.p[0].y < rev) lines(pen, i, l, 0, 99, r * 0.62f, l.ink * 0.85f, over, no);
            for (int q = 0; q < (int)c[i].trace.size(); q++) { const Line& l = c[i].trace[q]; if (all || (i == card && (doneT >= 0 || q < cur))) lines(pen, i, l, 0, 99, r, 1, over, no); else if (i == card) { bool now = q == cur; if (now) { lines(pen, i, l, prog, 99, r * 0.8f, 0.42f, over, no); lines(pen, i, l, 0, prog, r, 1, over, no); vec2 s = toScreen(i, along(l, prog)); float b = 6.5f + 1.5f * sinf(t * 6); if (!(pw.z > 0.5f && underPaw(s))) { pen.arc(s.x, s.y, b * k, 1.1f * k, 0, 1); pen.disc(s.x, s.y, 2.2f * k); } } else lines(pen, i, l, 0, 99, r * 0.6f, 0.17f, over, no); } }
        }
    }
};
