// guy.h - the man who only wants to read. How he sits, holds things and looks at you, what he does when, and what becomes of his book and
// his drink when a ball hits him. His shape is in sculpt.h, his lines in voice.h.
#pragma once
#include "sculpt.h"
#include "park.h"
#include "audio.h"
#include "voice.h"

static inline M34 frame(vec3 y, vec3 z, vec3 p = V(0, 0, 0)) { M34 r; r.y = norm(y); r.z = norm(z - r.y * dot(z, r.y)); r.x = cross(r.y, r.z); r.p = p; return r; }
static inline M34 inv(const M34& m) { M34 r = { V(m.x.x, m.y.x, m.z.x), V(m.x.y, m.y.y, m.z.y), V(m.x.z, m.y.z, m.z.z), V(0, 0, 0) }; r.p = -turn(r, m.p); return r; }
static inline M34 blend(const M34& a, const M34& b, float t) { return frame(mix(a.y, b.y, t), mix(a.z, b.z, t), mix(a.p, b.p, t)); }

// a hand's fingers: how far each joint is bent, how they spread, and which way the thumb goes and its pad faces. All for a left hand
struct Grip { float a[5][3], splay[4]; vec3 dir, pad; };
static M34 knuckle(const Grip& g, int f, float k) { using namespace guy; if (f < 4) return mTo(V(ROOT[f].x * k, ROOT[f].y, ROOT[f].z)) * rotZ(g.splay[f] * k); return frame(V(-g.dir.x * k, -g.dir.y, -g.dir.z), V(g.pad.x * k, g.pad.y, g.pad.z), V(THUMB.x * k, THUMB.y, THUMB.z)); }
static Grip hold(float a, float b, float c, float thumb, vec3 dir, vec3 pad, float spread = 1) { Grip g; const float S[4] = { 0.10f, 0.02f, -0.06f, -0.15f }; for (int f = 0; f < 4; f++) { g.a[f][0] = a; g.a[f][1] = b; g.a[f][2] = c; g.splay[f] = S[f] * spread; } g.a[4][0] = 0; g.a[4][1] = thumb; g.a[4][2] = thumb * 0.8f; g.dir = norm(dir); g.pad = pad; return g; }
// closes every finger, joint after joint, until it touches the thing
template<class F> static void close(Grip& g, F thing, const float (*lim)[2], const float (*thumb)[2]) {
    using namespace guy; for (int f = 0; f < 5; f++) { M34 m = knuckle(g, f, 1); for (int j = 0; j < 3; j++) { const float lo = f < 4 ? lim[j][0] : thumb[j][0], hi = f < 4 ? lim[j][1] : thumb[j][1], L = PHAL[f][j]; float a = lo; for (; a < hi; a += 0.015f) { M34 t = m * rotX(-a); bool hit = false; for (float u : { 0.4f, 0.6f, 0.8f, 1.0f }) if (thing(at(t, V(0, -L * u, 0))) < lerpf(THICK[f][j], THICK[f][j + 1], u) * 1.10f) hit = true; if (hit) break; } g.a[f][j] = a; m = m * rotX(-a) * mTo(V(0, -L, 0)); } }
}

struct Loose { bool on = false, asleep = false; M34 m; vec3 v, w; float still = 0, age = 0, vee = 0, juice = 0; bool puddle = false; };      // something that has left his hands
struct Drop { vec3 p, v; float r; };
struct Stain { static const int RIM = 16; vec3 p, n, x, z; float r, age, grow, seed, rim[RIM]; };
struct Heard { int id; float gain, rate; vec3 p; };

struct Guy {
    enum State { READ, GLARE, BAG, BOX };
    M34 place = mTo(V(0, 0, 0)), bone[B_COUNT], old[B_COUNT], hand[2]; Grip grip[2], gBook, gCan, gRest, gOpen, gFinger, gFist; int state = READ; float t = 0, clock = 0, lookT = 0, stillT = 0, calm = 0, flinch = 0, lapT = 0, shove = 0; bool hasBook = true, hasCan = true, finger = false, ready = false; int iBook = -1, iCan = -1, bk = 0, cn = 0;
    float lean = 0.05f, headY = 0, headP = 0.5f, eyeY = 0, eyeP = 0.3f, tilt = 0, anger = 0, lid = 0, blink = 2, vee = 0.16f, page = 9, pageT = -1, sip = 6, sipT = -1; vec3 eyeMid = V(0, 0, 0), browAt = V(0, 0, 0);
    Loose book[4], can[4]; std::vector<Drop> drops; std::vector<Stain> stains; std::vector<Heard> heard; Voices voice; int line = -1, last[3] = { -1, -1, -1 }, sayNow = -1, hits = 0, quips = 0; float talk = 0, talkLen = 0; u32 rs = 4711;

    static constexpr float CAN_Y = -0.0745f, CAN_Z = 0.0425f, CAN_TURN = 0.9f;
    static M34 bookIn() { M34 r = { V(-1, 0, 0), V(0, -1, 0), V(0, 0, 1), V(0, -0.050f - guy::BOOK_H, 0.0115f) }; return r; }      // where the book is in the left hand
    static M34 canIn() { const float c = cosf(CAN_TURN), s = sinf(CAN_TURN); M34 r = { V(0, s, -c), V(-1, 0, 0), V(0, c, s), V(0, CAN_Y, CAN_Z) }; return r; }      // and the can in the right one
    // the poses of his hands, in his own space
    M34 reading() const { const vec3 c = V(0.055f + 0.002f * sinf(clock * 0.7f), 0.850f + 0.003f * sinf(clock * 1.3f), 0.365f), to = norm(V(0, guy::EYE_Y - 0.03f, guy::EYE_Z + 0.03f) - c); return frame(V(0, 1, 0.3f) - to * dot(V(0, 1, 0.3f), to), to, c) * inv(bookIn()); }
    static M34 aim(vec3 p, vec3 fingers, vec3 palm) { return frame(-fingers, palm, p); }
    M34 resting(int s) const { const float k = s ? -1.0f : 1.0f; return aim(V(k * 0.128f, 0.578f + 0.002f * sinf(clock * 1.3f), 0.185f), V(k * -0.10f, -0.06f, 1), V(0, -1, -0.06f)); }
    M34 drinking(const M34& head) const { const float T = 0.80f; const vec3 u = V(0, cosf(T), -sinf(T)), z = V(0, -sinf(T), -cosf(T)); M34 c = frame(u, z); c.p = guy::MOUTH + V(0, -0.006f, 0.011f) - u * 0.0565f - z * 0.030f; return head * c * inv(canIn()); }

    void init() {
        using namespace guy; const vec3 out = V(0.62f, -0.76f, 0.20f), in = V(-0.45f, -0.55f, 0.70f); gRest = hold(0.16f, 0.24f, 0.14f, 0.15f, out, in); gOpen = hold(0.02f, 0.14f, 0.10f, 0.02f, V(0.85f, -0.48f, 0.20f), in, 2.2f); gFist = hold(1.45f, 1.62f, 0.95f, 0.75f, V(0.25f, -0.62f, 0.74f), V(-0.80f, -0.35f, -0.10f), 0.3f); gFinger = gFist; gFinger.a[1][0] = 0.04f; gFinger.a[1][1] = 0.05f; gFinger.a[1][2] = 0.03f;
        const float C[3][2] = { { 0, 1.4f }, { 0, 1.5f }, { 0, 1.2f } }, CT[3][2] = { { -0.35f, 0.9f }, { 0, 1.3f }, { 0, 1.5f } }; gCan = hold(0, 0, 0, 0, V(0.06f, -0.22f, 0.95f), V(-0.10f, -1, -0.24f), 0.7f); close(gCan, [](vec3 p) { return sqrtf((p.y - CAN_Y) * (p.y - CAN_Y) + (p.z - CAN_Z) * (p.z - CAN_Z)) - CAN_R; }, C, CT);
        const float B[3][2] = { { -0.10f, 0.25f }, { 0, 0.2f }, { 0, 0.2f } }, BT[3][2] = { { 0, 0.01f }, { 0, 1.3f }, { -0.1f, 0.5f } }; gBook = hold(0, 0, 0, 0, V(0.08f, -0.70f, 0.70f), V(-0.35f, -0.65f, -0.61f), 2.0f); close(gBook, [](vec3 p) { vec3 q = p - V(0, -0.050f - BOOK_H, 0.0115f + 0.0058f); return rbox(q, V(BOOK_W, BOOK_H, 0.0060f), 0.001f); }, B, BT);
        for (int i = 0; i < 1; i++) { vec3 p = V(0.029f, 1.2175f, 0.2f); for (int k = 0; k < 80; k++) { float d = face(p); if (d < 0.0002f) break; p.z -= d * 0.8f; } browAt = p + V(0, 0, 0.0005f); } ready = true;
    }
    static M34 seat(int level) { return mTo(level ? V(Park::SEAT + Park::DEEP + 0.27f, Park::STEP, -2.4f) : V(36.2f, 0, 10)) * rotY(-PI / 2); }
    // he takes his place: what the ball and you run into
    void sit(Phys& W, int level) {
        using namespace guy; if (!ready) init(); place = seat(level); const vec3 no = V(1, 1, 1); auto P = [&](float x, float y, float z) { return at(place, V(x, y, z)); }; auto rod = [&](vec3 a, vec3 b, float r) { Yard::addPost(W, a, b, r, SF_GUY, no).mat = -1; };
        rod(P(0, 0.55f, 0), P(0, 0.84f, -0.008f), 0.165f); rod(P(-0.13f, 0.915f, -0.01f), P(0.13f, 0.915f, -0.01f), 0.080f); rod(P(0, 1.13f, 0.015f), P(0, 1.25f, -0.008f), 0.098f);
        for (int s = 0; s < 2; s++) { const float k = s ? -1.0f : 1.0f, az = s ? 0.410f : 0.500f; rod(P(k * 0.09f, 0.470f, 0.03f), P(k * 0.135f, 0.478f, 0.43f), 0.078f); rod(P(k * 0.135f, 0.478f, 0.43f), P(k * 0.135f, 0.10f, az), 0.060f); rod(P(k * 0.135f, 0.048f, az - 0.01f), P(k * 0.145f, 0.040f, az + 0.12f), 0.042f); rod(P(k * 0.19f, 0.90f, 0), P(k * 0.25f, 0.68f, 0.06f), 0.052f); rod(P(k * 0.25f, 0.68f, 0.06f), P(k * (s ? 0.21f : 0.10f), 0.70f, 0.24f), 0.042f); }
        auto crate = [&](vec3 c, vec3 h) { Shape& b = Yard::addBox(W, at(place, c), h, SF_BODY, no, -1); b.ax[0] = D(place.x); b.ax[1] = D(place.y); b.ax[2] = D(place.z); }; crate(V(0.52f, SEAT_H + 0.155f, -0.01f), V(0.135f, 0.155f, 0.095f)); crate(V(-0.53f, SEAT_H + 0.115f, -0.02f), V(0.165f, 0.113f, 0.115f));
        M34 b = place * reading() * bookIn(); Shape& q = Yard::addBox(W, at(b, V(0, 0, 0.006f)), V(BOOK_H, BOOK_W, 0.010f), SF_GUY, no, -1); q.ax[0] = D(b.y); q.ax[1] = D(b.x); q.ax[2] = D(b.z); iBook = (int)W.shapes.size() - 1; const M34 c = place * canRest() * canIn(); rod(at(c, V(0, -0.035f, 0)), at(c, V(0, 0.035f, 0)), CAN_R); iCan = (int)W.shapes.size() - 1; reset();
    }
    void reset() {      // as if nothing had happened to him yet
        hasBook = hasCan = true; state = READ; t = lookT = stillT = calm = flinch = lapT = shove = talk = talkLen = 0; line = -1; sipT = pageT = -1; for (int i = 0; i < 4; i++) book[i] = can[i] = Loose(); drops.clear(); stains.clear(); heard.clear(); hand[0] = reading(); hand[1] = canRest(); grip[0] = gBook; grip[1] = gCan; bk = cn = 0; memset(bone, 0, sizeof bone); pose(); memcpy(old, bone, sizeof bone);
    }
    M34 canRest() const { return aim(V(-0.228f, 0.648f + 0.002f * sinf(clock * 1.3f), 0.200f), V(0.30f, 0.02f, 1), V(1, 0.10f, -0.30f)); }
    float rn(float a, float b) { return a + (b - a) * rnd01(rs); }
    void sound(int id, float g, float rate, vec3 p) { if (heard.size() < 16) heard.push_back({ id, g, rate, p }); }

    // ------------------------------------------------------------------ the ball has hit him
    void hit(vec3 n, float speed, bool lap = false) {
        hits++; flinch = tmax(flinch, clampf(0.45f + speed * 0.06f, 0, 1)); if (calm > 0) return; calm = 0.9f; const bool b = hasBook, c = hasCan; vec3 push = n * (-0.10f * tmin(speed, 25.0f));
        if (!lap) { if (hasBook) { Loose& l = book[bk]; l = Loose(); l.on = true; l.m = place * hand[0] * bookIn(); l.v = turn(place, V(rn(0.5f, 1.3f), rn(2.3f, 3.0f), rn(1.1f, 1.9f))) + push; l.w = turn(place, V(rn(-9, -4), rn(-5, 5), rn(-6, 6))); l.vee = vee; hasBook = false; sound(S_PAGE, 0.7f, 0.8f, l.m.p); }
            if (hasCan) { Loose& l = can[cn]; l = Loose(); l.on = true; l.m = place * hand[1] * canIn(); l.v = turn(place, V(rn(-1.3f, -0.4f), rn(2.0f, 2.8f), rn(1.0f, 1.8f))) + push; l.w = turn(place, V(rn(5, 11), rn(-4, 4), rn(-7, 7))); l.juice = 1; hasCan = false; sound(S_CAN, 0.6f, 1, l.m.p); sound(S_SPLASH, 0.8f, 1, l.m.p); for (int i = 0; i < 26; i++) spurt(l, 1.5f); }
            state = GLARE; t = 0; sipT = pageT = -1; }
        int pick[NQUIPS], np = 0; for (int i = 0; i < NQUIPS; i++) { const int q = QUIPS[i].need; if (i == last[0] || i == last[1] || i == last[2]) continue; if (lap ? q == 4 : q == 0 || (q == 1 && b) || (q == 2 && c) || (q == 3 && !b && !c)) pick[np++] = i; } if (!np) pick[np++] = last[2];
        line = pick[(int)(rnd01(rs) * 0.9999f * np)]; last[2] = last[1]; last[1] = last[0]; last[0] = line; sayNow = line; quips++; finger = QUIPS[line].finger && !lap; talk = 0; talkLen = voice.secs(line); if (talkLen <= 0) talkLen = 0.4f + 0.062f * strlen(QUIPS[line].s);
    }
    bool talking() const { return line >= 0 && talk < talkLen + 1.0f; }
    void spurt(const Loose& l, float k) { if (drops.size() >= 120) return; vec3 up = l.m.y; Drop d; d.p = at(l.m, V(0, 0.058f, 0.012f)); d.v = l.v * 0.8f + (up * rn(0.5f, 1.6f) + V(rn(-1, 1), rn(-0.2f, 1), rn(-1, 1)) * 0.75f) * k; d.r = rn(0.0025f, 0.0065f); drops.push_back(d); }

    // ------------------------------------------------------------------ what flies, falls and spills
    static float nearest(const Phys& W, vec3 p, vec3& n, float reach, int& surf) {
        float best = p.y; n = V(0, 1, 0); surf = SF_CONCRETE; for (const Shape& s : W.shapes) { if (!s.solid) continue; d3 o = D(p) - s.c; double far = s.bound + reach; if (dot(o, o) > far * far) continue; d3 m; float d = (float)Phys::distTo(s, D(p), m); if (d < best) { best = d; n = F(m); surf = s.surf; } } return best;
    }
    void stain(const Phys& W, vec3 p, vec3 n, float r, float grow) {
        Stain s; vec3 ax[3]; axesFor(n, ax); s.n = n; s.x = ax[0]; s.z = ax[2]; s.p = p; s.r = r; s.age = 0; s.grow = grow; s.seed = rnd01(rs); for (int i = 0; i < Stain::RIM; i++) { const float a = i * 2 * PI / Stain::RIM; const vec3 d = s.x * cosf(a) + s.z * sinf(a); float k = 0; for (int j = 1; j <= 8; j++) { vec3 m; int sf; if (fabsf(nearest(W, p + d * (r * j / 8.0f), m, 0.1f, sf)) > 0.004f) break; k = j / 8.0f; } s.rim[i] = k; }      // it ends where the board ends
        if (stains.size() >= 90) stains.erase(stains.begin()); stains.push_back(s);
    }
    void fall(Loose& l, bool isCan, const Phys& W, const vec3* feet, float dt) {
        if (!l.on) return; l.age += dt; const float R = (float)W.P.radius, own = isCan ? 0.045f : 0.075f;
        for (int k = 0; k < (int)W.balls.size() + 2; k++) { const bool ft = k >= (int)W.balls.size(); const int i = k - (int)W.balls.size(); vec3 c = ft ? feet[i] : F(W.balls[k].p), bv = ft ? V(0, 0, 0) : F(W.balls[k].v); vec3 d = l.m.p - c; float g = len(d) - (ft ? 0.09f : R) - own; if (g > 0 || (!ft && W.balls[k].asleep)) continue; vec3 n = norm(d + V(0, 0.02f, 0)); float vn = dot(l.v - bv, n); if (vn < 0.3f) { l.v += n * tmin(0.5f - vn, 9.0f); l.w += cross(V(0, 1, 0), n) * 5; l.asleep = false; l.still = 0; } }
        if (l.asleep) return; bool touch = false; const float h = dt / 2, I = isCan ? 0.00095f : 0.0060f; static const int NB = 12; vec3 pt[24]; int np = 0;
        if (isCan) { for (int i = 0; i < 10; i++) for (int s = -1; s <= 1; s += 2) { float a = i * 2 * PI / 10; pt[np++] = V(cosf(a) * guy::CAN_R, s * 0.052f, sinf(a) * guy::CAN_R); } } else { for (int i = 0; i < NB; i++) { const float X[NB] = { -1, 1, -1, 1, 0, 0, -1, 1, -1, 1, 0, 0 }, Y[NB] = { -1, -1, 1, 1, -1, 1, -1, -1, 1, 1, -1, 1 }; float x = X[i] * guy::BOOK_W; pt[np++] = V(x * cosf(l.vee), Y[i] * guy::BOOK_H, (i < 6 ? 0 : 0.0118f) + fabsf(x) * sinf(l.vee)); } }
        for (int it = 0; it < 2; it++) { l.v.y -= 9.81f * h; const float dv = expf(-(isCan ? 0.15f : 0.9f) * h), dw = expf(-(isCan ? 0.4f : 1.2f) * h); l.v = l.v * dv; l.w = l.w * dw; l.m.p += l.v * h; l.m = frame(l.m.y + cross(l.w, l.m.y) * h, l.m.z + cross(l.w, l.m.z) * h, l.m.p);
            vec3 shift = V(0, 0, 0); for (int i = 0; i < np; i++) { vec3 r = turn(l.m, pt[i]), n; int sf; float d = nearest(W, l.m.p + r, n, 0.02f, sf); if (d >= 0) continue; if (d < -0.05f) d = -0.05f; touch = true; if (n.y < 0.5f || -d > -dot(shift, n)) shift += n * tmax(0.0f, -d - dot(shift, n)); vec3 u = l.v + cross(l.w, r); float vn = dot(u, n); if (vn >= 0) continue; vec3 rn_ = cross(r, n); const float e = vn < -0.9f ? (isCan ? 0.38f : 0.12f) : 0, j = -(1 + e) * vn / (1 + dot(rn_, rn_) / I); l.v += n * j; l.w += rn_ * (j / I); if (vn < -0.8f && l.age - l.still > 0) { sound(isCan ? S_CAN : S_SOFT, clampf(-vn * 0.16f, 0, 0.7f), isCan ? 0.9f + 0.2f * rnd01(rs) : 1.5f, l.m.p); }
                u = l.v + cross(l.w, r); vec3 th = u - n * dot(u, n); float sl = len(th); if (sl > 1e-4f) { th = th * (1 / sl); vec3 rt = cross(r, th); float jt = tmin(sl / (1 + dot(rt, rt) / I), (isCan ? 0.35f : 0.6f) * j); l.v = l.v - th * jt; l.w = l.w - rt * (jt / I); } }
            l.m.p += shift * 0.6f; if (touch) { l.w = l.w * expf(-(isCan ? 1.6f : 5.0f) * h); l.v = l.v * expf(-(isCan ? 0.8f : 3.0f) * h); } }
        if (!isCan) l.vee = damp(l.vee, touch ? 0.03f : 0.30f + 0.25f * sinf(l.age * 19), touch ? 9.0f : 12.0f, dt); else if (l.juice > 0) { l.juice -= dt * 0.9f; spurt(l, 0.6f); }
        if (touch && len(l.v) < 0.10f && len(l.w) < 0.9f) l.still += dt; else l.still = tmax(0.0f, l.still - dt * 2); if (l.still > 0.35f || l.age > 9) { l.asleep = true; l.v = l.w = V(0, 0, 0); }
        if (isCan && !l.puddle && touch && l.age > 0.9f && len(l.v) < 0.35f) { l.puddle = true; vec3 p = at(l.m, V(0, 0.075f, 0)), n; int sf; float d = nearest(W, p, n, 0.2f, sf); if (d < 0.12f && n.y > 0.8f) stain(W, p - n * d, n, 0.15f, 0.9f); }
    }
    void spill(const Phys& W, float dt) {
        for (size_t i = 0; i < drops.size();) { Drop& d = drops[i]; d.v.y -= 9.81f * dt; d.p += d.v * dt; vec3 n; int sf; float g = nearest(W, d.p, n, 0.1f, sf); if (g < 0.001f || d.p.y < -1) { if (sf != SF_GUY && sf != SF_FENCE && sf != SF_HEDGE && g > -0.08f) stain(W, d.p - n * g, n, d.r * rn(2.2f, 4.2f), 30); drops[i] = drops.back(); drops.pop_back(); } else i++; }
        for (size_t i = 0; i < stains.size();) { stains[i].age += dt; if (stains[i].age > 70) stains.erase(stains.begin() + i); else i++; }      // dry
    }

    // ------------------------------------------------------------------ one tick
    void tick(float dt, Phys& W, vec3 you, const vec3* feet) {
        memcpy(old, bone, sizeof bone); clock += dt; t += dt; calm = tmax(0.0f, calm - dt); flinch = tmax(0.0f, flinch - dt * 1.7f); shove = tmax(0.0f, shove - dt * 2.2f); talk += dt; lookT = tmax(0.0f, lookT - dt);
        // is a ball too close for comfort, or on its way here? One that just lies there stops being interesting
        const vec3 me = at(place, V(0, 0.75f, 0.2f)); bool close_ = false, moving = false, lap = false; for (Ball& b : W.balls) { vec3 r = me - F(b.p), v = F(b.v); float d = len(r), sp = len(v); if (d < 2.6f || (d < 9 && sp > 5 && dot(r, v) > 0.94f * d * sp)) { close_ = true; if (sp > 0.25f) moving = true; } if (len(at(place, V(0, 0.68f, 0.24f)) - F(b.p)) < 0.36f && sp < 0.5f) { lap = true; if (lapT > 1.1f) { lapT = 0; lap = false; shove = 1; b.v = D(turn(place, V(rn(-0.6f, 0.6f), 2.6f, 4.6f))); b.asleep = false; b.still = 0; hit(V(0, 1, 0), 1, true); lookT = 2.5f; } } }
        lapT = lap ? lapT + dt : 0; stillT = close_ && !moving ? stillT + dt : 0; if (close_ && stillT < 4) lookT = tmax(lookT, 1.5f); const bool look = lookT > 0 || state == GLARE;

        M34 goal[2] = { hasBook ? reading() : resting(0), hasCan ? canRest() : resting(1) }; const Grip* g[2] = { hasBook ? &gBook : &gRest, hasCan ? &gCan : &gRest }; float k = 7; vec3 mine = V(0, 0, 0); bool atMine = false; const vec3 YOU = into(place, you);
        if (state == READ) {      // a page now and then, a sip now and then
            if (look) { sipT = sipT > 0.9f ? sipT : -1; if (page < 2) page = 2; if (sip < 2) sip = 2; } else { if (sipT < 0) page -= dt; if (pageT < 0) sip -= dt; if (page <= 0 && sipT < 0) { pageT = 0; page = rn(9, 15); } if (sip <= 0 && pageT < 0) { sipT = 0; sip = rn(11, 19); } }
            if (pageT >= 0) { if (pageT < 0.25f && pageT + dt >= 0.25f) sound(S_PAGE, 0.30f, 1, at(place * hand[0], bookIn().p)); pageT += dt; if (pageT > 1.0f) pageT = -1; } if (sipT >= 0) { sipT += dt; if (sipT > 2.9f) sipT = -1; else if (sipT < 2.1f) { goal[1] = drinking(headM()); k = 5.5f; } }
        } else if (state == GLARE) {
            const float a = clampf(atan2f(YOU.x, YOU.z), -0.9f, 0.9f); if (t < 0.40f) { for (int s = 0; s < 2; s++) { const float m = s ? -1.0f : 1.0f; goal[s] = aim(V(m * 0.20f, 1.02f, 0.27f), V(m * -0.25f, 1, 0.05f), V(m * -0.15f, 0, 1)); g[s] = &gOpen; } k = 20; }
            else if (finger && t < 3.2f) { M34 r = rotY(a * 0.8f); goal[1] = aim(at(about(r, V(-0.178f, 0.9f, 0)), V(-0.215f, 0.985f + 0.012f * sinf(clock * 7), 0.33f)), V(0.03f, 1, 0.12f), turn(r, V(0.10f, 0.1f, -1))); g[1] = &gFinger; k = 10; }
            else if (!finger && t < 2.4f) { for (int s = 0; s < 2; s++) { const float m = s ? -1.0f : 1.0f; goal[s] = aim(V(m * 0.31f, 0.80f + 0.012f * sinf(clock * 8), 0.27f), V(m * 0.62f, 0.25f, 0.75f), V(m * -0.12f, 1, -0.22f)); g[s] = &gOpen; } k = 9; }
            if (t > 4.6f && !talking()) { state = BAG; t = 0; }
        } else if (state == BAG) {
            if (hasBook) { state = BOX; t = 0; } else { atMine = t > 0.15f; mine = V(0.50f, 0.62f, 0); const bool in = t > 0.75f; goal[0] = aim(V(0.492f, in ? 0.752f : 0.90f, -0.045f), V(0.03f, -1, 0), V(0, 0, 1)); g[0] = &gRest; k = 6; if (t > 1.55f) { bk = (bk + 1) & 3; book[bk] = Loose(); hasBook = true; vee = 1.45f; g[0] = &gBook; grip[0] = gBook; } }
        } else {
            if (hasCan) { if (t > 0.45f) { state = READ; page = rn(7, 12); sip = rn(2.5f, 5); lookT = 0; } } else { if (t < 0.45f) goal[0] = aim(V(0.42f, 0.98f, 0.10f), V(-0.1f, -0.75f, 0.65f), V(0, 0.6f, 0.75f)); else { atMine = true; mine = V(-0.52f, 0.52f, 0); const bool in = t > 1.25f; goal[1] = aim(V(-0.505f, in ? 0.690f : 0.84f, -0.02f), V(-0.03f, -1, 0), V(0, 0, 1)); g[1] = &gRest; k = 6; if (t > 2.0f) { cn = (cn + 1) & 3; can[cn] = Loose(); hasCan = true; t = 0; grip[1] = gCan; g[1] = &gCan; sound(S_CAN, 0.25f, 1.1f, at(place, mine)); } } }
        }
        if (shove > 0.3f) { for (int s = 0; s < 2; s++) if (!(s ? hasCan : hasBook)) goal[s].p += V(0, 0.12f, 0.2f); }
        if (iBook >= 0 && iBook < (int)W.shapes.size()) { W.shapes[iBook].solid = hasBook && state == READ; W.shapes[iCan].solid = hasCan && state == READ; }
        for (int s = 0; s < 2; s++) { hand[s] = blend(hand[s], goal[s], 1 - expf(-k * dt)); const float q = 1 - expf(-14 * dt); for (int f = 0; f < 5; f++) for (int j = 0; j < 3; j++) grip[s].a[f][j] = lerpf(grip[s].a[f][j], g[s]->a[f][j], q); for (int f = 0; f < 4; f++) grip[s].splay[f] = lerpf(grip[s].splay[f], g[s]->splay[f], q); grip[s].dir = norm(mix(grip[s].dir, g[s]->dir, q)); grip[s].pad = norm(mix(grip[s].pad, g[s]->pad, q)); }
        vee = damp(vee, hasBook && hand[0].p.y > 0.70f && hand[0].p.x < 0.42f ? 0.16f : 1.45f, 7, dt);

        // where he looks: the head does most of it, the eyes the rest and sooner
        vec3 to = look && !atMine ? YOU : atMine ? mine : at(hand[0] * bookIn(), V(0.045f * (fmodf(clock, 1.7f) / 1.7f * 2 - 1) + (fmodf(clock, 27.2f) < 13.6f ? -0.055f : 0.055f), 0.06f - 0.12f * fmodf(clock, 13.6f) / 13.6f, 0)); if (state == GLARE && t > 3.9f) to = V(0.35f, 0.2f, 0.9f); const bool sips = sipT >= 0 && sipT < 2.3f; const M34 ch = chestM(); vec3 d = to - at(ch, V(0, guy::EYE_Y, guy::EYE_Z)); d = V(dot(d, ch.x), dot(d, ch.y), dot(d, ch.z)); const float yw = atan2f(d.x, d.z), pt = atan2f(-d.y, sqrtf(d.x * d.x + d.z * d.z));
        headY = damp(headY, sips ? 0 : clampf(yw * 0.80f, -1.15f, 1.15f), look ? 8.0f : 5.0f, dt); headP = damp(headP, sips ? -0.30f : clampf(pt * 0.60f, -0.45f, 0.52f) - 0.28f * flinch, look || flinch > 0 ? 9.0f : 5.0f, dt); tilt = damp(tilt, state == GLARE && !finger ? 0.10f : 0, 5, dt); eyeY = damp(eyeY, clampf(yw - headY, -0.55f, 0.55f), 22, dt); eyeP = damp(eyeP, sips ? 0.30f : clampf(pt - headP, -0.35f, 0.50f), 22, dt);
        lean = damp(lean, (state == GLARE ? 0.10f : atMine ? 0.04f : 0.05f) - 0.34f * flinch, 11, dt); anger = damp(anger, state == GLARE ? 1.0f : state != READ ? 0.6f : look ? 0.30f : 0, 9, dt); blink -= dt; if (blink < -0.13f) blink = rn(2.2f, 5.5f); const float shut = blink < 0 ? 1 : flinch > 0.55f ? 1 : 0; lid = damp(lid, shut > 0 ? 0.46f : (look ? -0.56f : -0.42f) + 0.12f * anger + eyeP * 0.60f, shut > 0 ? 45.0f : 28.0f, dt);
        for (int i = 0; i < 4; i++) { if (i != bk || !hasBook) fall(book[i], false, W, feet, dt); if (i != cn || !hasCan) fall(can[i], true, W, feet, dt); } spill(W, dt); pose();
    }

    // ------------------------------------------------------------------ his bones
    M34 chestM() const { return about(rotX(lean + 0.006f * sinf(clock * 1.3f)), guy::WAIST); }
    M34 headM() const { return chestM() * about(rotY(headY) * rotX(headP) * rotZ(tilt), guy::NECK); }
    void arm(int s, const M34& ch, M34 h) {
        using namespace guy; const float k = s ? -1.0f : 1.0f; const vec3 sh = at(ch, V(SHOULDER.x * k, SHOULDER.y, SHOULDER.z)); vec3 d = h.p - sh; float l = len(d); if (l > 0.520f) { h.p = sh + d * (0.520f / l); l = 0.520f; d = h.p - sh; } const vec3 u = d * (1 / l), pole = V(k * 0.62f, -0.75f, -0.30f), w = norm(pole - u * dot(pole, u)); const float x = (ARM1 * ARM1 - ARM2 * ARM2 + l * l) / (2 * l), y = sqrtf(tmax(0.0f, ARM1 * ARM1 - x * x)); const vec3 el = sh + u * x + w * y;
        { const vec3 f = norm(h.p - el), e = -h.y; const float c = dot(e, f), C = 0.60f; if (c < C) { h = frame(-(f * C + norm(e - f * c) * sqrtf(1 - C * C)), h.z, h.p); } }      // a wrist bends only so far
        bone[B_ARM + s] = place * frame(sh - el, cross(sh - el, V(k, 0, 0.2f)), sh); bone[B_FORE + s] = place * frame(el - h.p, h.z, el); bone[B_HAND + s] = place * h; hand[s].p = h.p;
        for (int f = 0; f < 5; f++) { M34 m = place * h * knuckle(grip[s], f, k); for (int j = 0; j < 3; j++) { float a = grip[s].a[f][j]; if (f == 4 && s == 0 && pageT >= 0 && hasBook) a -= (j == 0 ? 0.55f : 0.25f) * smooth(0, 0.2f, pageT) * smooth(1.0f, 0.75f, pageT); m = m * rotX(-a); bone[B_FINGER + s * 15 + f * 3 + j] = m; m = m * mTo(V(0, -PHAL[f][j], 0)); } }
    }
    void bookBones(int i, const M34& b, float v, float turned) { const float off = 0.0122f * sinf(v); bone[B_BOOK + i * 3] = b * mTo(V(-off, 0, 0)) * rotY(v); bone[B_BOOK + i * 3 + 1] = b * mTo(V(off, 0, 0)) * rotY(-v); bone[B_BOOK + i * 3 + 2] = b * mTo(V(0, 0, 0.0121f)) * rotY(-(v + 0.02f + turned * (PI - 2 * v - 0.04f))); }
    void pose() {
        using namespace guy; const M34 ch = chestM(), hd = headM(), H = place * hd; bone[B_BASE] = place; bone[B_CHEST] = place * ch; bone[B_HEAD] = H; float open = 0; if (line >= 0 && talk < talkLen) { open = 0.035f + 0.15f * fabsf(sinf(talk * 15)) * (0.65f + 0.35f * sinf(talk * 6.1f)); } else if (sipT > 0.7f && sipT < 2.1f) open = 0.05f; bone[B_JAW] = H * about(rotX(open - 0.060f), V(0, 1.165f, 0));
        for (int s = 0; s < 2; s++) { const float k = s ? -1.0f : 1.0f; bone[B_EYE + s] = H * mTo(V(k * EYE_X, EYE_Y, EYE_Z)) * rotY(eyeY) * rotX(eyeP); bone[B_BROW + s] = H * mTo(V(k * browAt.x, browAt.y - 0.0035f * anger, browAt.z)) * rotZ(k * 0.30f * anger); arm(s, ch, hand[s]); } bone[B_LID] = H * mTo(V(0, EYE_Y, EYE_Z)) * rotX(lid); eyeMid = at(H, V(0, EYE_Y, EYE_Z));
        for (int i = 0; i < 4; i++) { if (i == bk && hasBook) bookBones(i, bone[B_HAND] * bookIn(), vee, pageT < 0 ? 0 : smooth(0.15f, 0.85f, pageT)); else if (book[i].on) bookBones(i, book[i].m, book[i].vee, 0.5f - 0.5f * cosf(tmin(book[i].age, PI / 3) * 9)); else memset(&bone[B_BOOK + i * 3], 0, 3 * sizeof(M34)); if (i == cn && hasCan) bone[B_CAN + i] = bone[B_HAND + 1] * canIn(); else if (can[i].on) bone[B_CAN + i] = can[i].m; else memset(&bone[B_CAN + i], 0, sizeof(M34)); }
    }

    // ------------------------------------------------------------------ for the picture
    void draw(FrameDesc& f, float al) const {
        for (int i = 0; i < B_COUNT; i++) { M34 m = bone[i]; const M34& o = old[i]; if (len(o.p - m.p) < 0.4f && len(o.x) > 0.5f) { m.x = mix(o.x, m.x, al); m.y = mix(o.y, m.y, al); m.z = mix(o.z, m.z, al); m.p = mix(o.p, m.p, al); } const float r[12] = { m.x.x, m.y.x, m.z.x, m.p.x, m.x.y, m.y.y, m.z.y, m.p.y, m.x.z, m.y.z, m.z.z, m.p.z }; memcpy(f.bone[i * 3], r, sizeof r); }
        const size_t n0 = f.cast.size(); auto cap = [&](int b, vec3 a, vec3 c, float r) { Caster k; memset(&k, 0, sizeof k); a = at(bone[b], a); c = at(bone[b], c); k.a[0] = a.x; k.a[1] = a.y; k.a[2] = a.z; k.a[3] = r; k.b[3] = 2; k.c[0] = c.x; k.c[1] = c.y; k.c[2] = c.z; f.cast.push_back(k); };
        cap(B_CHEST, V(0, 0.54f, 0), V(0, 0.82f, -0.005f), 0.150f); cap(B_CHEST, V(-0.12f, 0.915f, -0.01f), V(0.12f, 0.915f, -0.01f), 0.078f); cap(B_HEAD, V(0, 1.14f, 0.012f), V(0, 1.255f, -0.010f), 0.090f); for (int s = 0; s < 2; s++) { cap(B_ARM + s, V(0, 0, 0), V(0, -guy::ARM1, 0), 0.052f); cap(B_FORE + s, V(0, 0, 0), V(0, -0.225f, 0), 0.042f); cap(B_HAND + s, V(0, -0.01f, 0), V(0, -0.10f, 0.01f), 0.030f); }
        if (hasBook) for (int i = 0; i < 4; i++) { const float y = -0.072f + i * 0.048f; for (int s = 0; s < 2; s++) cap(B_BOOK + bk * 3 + s, V(0, y, 0.006f), V(s ? 0.092f : -0.092f, y, 0.006f), 0.0235f); } for (int i = 0; i < 4; i++) if ((i == cn && hasCan) || (can[i].on && len(can[i].m.p - place.p) < 3)) cap(B_CAN + i, V(0, -0.026f, 0), V(0, 0.026f, 0), guy::CAN_R);
        f.nGuy = (int)(f.cast.size() - n0); f.guyAt = at(place, V(0, 0.6f, 0.2f));
        const vec3 JUICE = V(0.95f, 0.50f, 0.12f), WET = V(0.60f, 0.36f, 0.13f); for (const Drop& d : drops) sphere(f.dyn, [&](vec3 q) { vec3 v = norm(d.v); return d.p - d.v * ((1 - al) / 120) + q * d.r + v * (dot(q, v) * d.r * tmin(1.6f, len(d.v) * 0.3f)); }, [](vec3 q) { return q; }, JUICE, M_FLAT, 8, 6);
        int si = 0; for (const Stain& s : stains) { const float g = s.r * (1 - 0.8f * expf(-s.age * s.grow)) * smooth(70, 60, s.age); const vec3 c = s.p + s.n * (0.0016f + 0.00003f * (si++ % 40)); for (int i = 0; i < Stain::RIM; i++) { auto P = [&](int j) { j %= Stain::RIM; const float a = j * 2 * PI / Stain::RIM, l = tmin(g, s.rim[j] * s.r); const vec3 d = s.x * cosf(a) + s.z * sinf(a); return vtx(c + d * l, V(cosf(a) * l / g, sinf(a) * l / g, s.seed), WET, M_WET, s.n); }; if (g < 1e-4f) break; f.dyn.push_back(vtx(c, V(0, 0, s.seed), WET, M_WET, s.n)); f.dyn.push_back(P(i)); f.dyn.push_back(P(i + 1)); } }
    }
    // his legs, shoes, bag and cool box never move, so their shadows go into the level's map
    void still(const Mesh& body, Mesh& o) const { for (const Vtx& v : body) if ((int)(v.u + 0.5f) == B_BASE) { vec3 p = at(place, V(v.x, v.y, v.z)); o.push_back(vtx(p, V(0, 0, 0), V(1, 1, 1), M_FLAT, V(0, 1, 0))); } }
};
