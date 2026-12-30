// desert.h - THE COVER: a pulp magazine that somebody cut up. You are the saucer; the pieces go back into their holes.
// Rules that come from the picture: everything is flat. A piece only fits from its printed side, and what is alive only
// sees what is on its printed side, so it runs from your shadow there and never notices it from behind.
#pragma once
#include "pen.h"

enum { K_CACTUS, K_CAR, K_PERSON, K_SIGN, K_TRAILER, K_PUMP, K_COW, K_MESA, K_BUSH, K_DEVIL };
static const float KTALL[10] = { 3.55f, 1.65f, 2.45f, 3.5f, 1.8f, 2.4f, 1.9f, 2.6f, 0.75f, 3.4f };
struct Place { int kind; float x, z, yaw; };
struct Page { const char* title; const char* note; int n, devils; Place hole[8], piece[8]; };
static const int NPG = 3;
static const Page PG[NPG] = {
    { "CUT ALONG THE LINE", "SOMEBODY CUT UP\nTHE COVER.\nPUT IT BACK.", 3, 0,
      { { K_CACTUS, -5.5f, 1, 0.3f }, { K_SIGN, 0.5f, -5, -0.2f }, { K_PUMP, 5.5f, 1.5f, -0.6f } },
      { { K_CACTUS, 7, -7, 2.0f }, { K_SIGN, -9, -6, 1.2f }, { K_PUMP, -3, 8, 2.8f } } },
    { "THEY SEE YOUR SHADOW", "THE LIVING RUN FROM\nYOUR SHADOW.\nTHEY CANNOT SEE IT\nFROM BEHIND.", 4, 0,
      { { K_TRAILER, 5.5f, -4.5f, -0.5f }, { K_COW, -5.5f, -2.5f, 0.5f }, { K_PERSON, 1, 3.5f, 0.1f }, { K_CACTUS, -1, -8, 0 } },
      { { K_TRAILER, -8, 6, 2.2f }, { K_COW, 8, 5, 0.4f }, { K_PERSON, -9, -7, 1.4f }, { K_CACTUS, 10, -2, -1.2f } } },
    { "WIND", "THE WIND TAKES\nWHAT YOU CARRY.\nTHE CAR WILL\nNOT WAIT.", 7, 2,
      { { K_SIGN, -7.5f, -5, 0.5f }, { K_TRAILER, 0.5f, -7.5f, 0 }, { K_CACTUS, 8, -4.5f, -0.4f }, { K_CAR, -4.5f, 4, 0.35f }, { K_PERSON, 1.5f, 1, 0 }, { K_COW, 6.5f, 2.5f, -0.7f }, { K_PUMP, -3.5f, -2.5f, 0.2f } },
      { { K_SIGN, 10, 7, 2.6f }, { K_TRAILER, 11, -9, -1.8f }, { K_CACTUS, -11, 2, 1.0f }, { K_CAR, -12, 5, 0 }, { K_PERSON, -8, -11, 0.7f }, { K_COW, 2, 10, 2.9f }, { K_PUMP, -5, 10.5f, -2.2f } } },
};
static inline float angDiff(float a, float b) { float d = fmodf(a - b, 2 * PI); if (d > PI) d -= 2 * PI; if (d < -PI) d += 2 * PI; return d; }

struct Desert {
    static constexpr float ALT = 5.2f, AREA = 14, GRAB = 1.55f, SPEED = 7.5f, SHX = 1.9f, SHZ = 1.05f; enum { STAND, LIFT, FALL, DONE };
    struct Cut { int kind, st; float x, z, y, yaw, vx, vz, vy, scare, walk, t, tx, tz; }; struct Devil { float x, z, tx, tz; };
    const Page* P = &PG[0]; std::vector<Cut> cut; std::vector<Devil> dev; bool full[8]; Rng rng; float x, z, vx, vz, t, beam, dizzy, wrongT; int held, placed; bool won, evGrab, evDrop, evPlace, evWind, evRun, evWrong;

    void start(int page, u32 seed = 7) {
        P = &PG[page]; rng.s = seed * 7919 + 1; cut.clear(); dev.clear(); memset(full, 0, sizeof full); x = 0; z = 9; vx = vz = t = beam = dizzy = 0; wrongT = 9; held = -1; placed = 0; won = false; clearEv();
        for (int i = 0; i < P->n; i++) { const Place& p = P->piece[i]; Cut c = {}; c.kind = p.kind; c.x = c.tx = p.x; c.z = c.tz = p.z; c.yaw = p.yaw; c.t = 1 + i; cut.push_back(c); }
        for (int i = 0; i < P->devils; i++) { Devil d = { i ? 9.0f : -9.0f, i ? -10.0f : -2.0f, 0, 0 }; dev.push_back(d); }
    }
    void clearEv() { evGrab = evDrop = evPlace = evWind = evRun = evWrong = false; }
    static bool alive(int k) { return k == K_PERSON || k == K_COW; }
    static float road(float x) { return -0.35f * x - 2.2f * sinf(x * 0.11f); }
    static float hang(int k) { return ALT - 0.4f - KTALL[k]; }
    int holeFor(const Cut& c, float r) const { int b = -1; for (int i = 0; i < P->n; i++) if (!full[i] && P->hole[i].kind == c.kind) { float d = hypotf(c.x - P->hole[i].x, c.z - P->hole[i].z); if (d < r) { r = d; b = i; } } return b; }
    int under(float r) const { int b = -1; for (int i = 0; i < (int)cut.size(); i++) if (cut[i].st == STAND || cut[i].st == FALL) { float d = hypotf(cut[i].x - x, cut[i].z - z); if (d < r) { r = d; b = i; } } return b; }
    // profiles go right side first; the paper turns so that its right edge points where it is going
    static void stroll(Cut& c, float dx, float dz, float sp, float dt) { float l = hypotf(dx, dz); if (l < 1e-3f) return; dx /= l; dz /= l; c.yaw += clampf(angDiff(atan2f(-dz, dx), c.yaw), -5 * dt, 5 * dt); c.x += dx * sp * dt; c.z += dz * sp * dt; c.walk += sp * dt; float r = hypotf(c.x, c.z); if (r > AREA) { c.x *= AREA / r; c.z *= AREA / r; } }

    void step(float dt, vec2 mv, bool on, float face) {
        clearEv(); if (won) { beam = approach(beam, 0, dt * 4); return; } t += dt; wrongT += dt; dizzy = tmax(0.0f, dizzy - dt); if (dizzy > 0.5f) on = false;
        float e = 1 - expf(-3.2f * dt), sp = held >= 0 ? SPEED * 0.85f : SPEED; vx += (mv.x * sp - vx) * e; vz += (mv.y * sp - vz) * e; x += vx * dt; z += vz * dt; float r = hypotf(x, z); if (r > AREA) { x *= AREA / r; z *= AREA / r; } beam = approach(beam, on ? 1.0f : 0.0f, dt * 6);
        if (on && held < 0) { int i = under(GRAB); if (i >= 0) { held = i; cut[i].st = LIFT; cut[i].vy = 0; evGrab = true; } }
        if (!on && held >= 0) { Cut& c = cut[held]; c.st = FALL; c.vy = 0; c.vx = vx * 0.4f; c.vz = vz * 0.4f; held = -1; evDrop = true; }
        for (Cut& c : cut) {
            if (c.st == LIFT) { c.y = approach(c.y, hang(c.kind), dt * 5); float q = 1 - expf(-9 * dt); c.x += (x - c.x) * q; c.z += (z - c.z) * q; c.yaw += angDiff(face, c.yaw) * (1 - expf(-6 * dt)); }
            else if (c.st == FALL) {
                c.vy = tmax(c.vy - 14 * dt, -5.5f); c.y += c.vy * dt; c.x += c.vx * dt; c.z += c.vz * dt; float rr = hypotf(c.x, c.z); if (rr > AREA) { c.x *= AREA / rr; c.z *= AREA / rr; } int h = holeFor(c, 1.8f); if (h >= 0) { float q = 1 - expf(-5 * dt); c.x += (P->hole[h].x - c.x) * q; c.z += (P->hole[h].z - c.z) * q; }
                if (c.y <= 0) {
                    c.y = 0; c.st = STAND; c.tx = c.x; c.tz = c.z; c.t = 1.5f; h = holeFor(c, 1.4f);
                    if (h >= 0) { if (cosf(c.yaw - P->hole[h].yaw) > 0.6f) { c.st = DONE; full[h] = true; c.x = P->hole[h].x; c.z = P->hole[h].z; c.yaw = P->hole[h].yaw; placed++; evPlace = true; won = placed == P->n; } else { evWrong = true; wrongT = 0; } }
                }
            } else if (c.st == STAND) {
                if (alive(c.kind)) {
                    float sx = x + SHX - c.x, sz = z + SHZ - c.z, d = hypotf(sx, sz); bool sees = d < 4.4f && sx * sinf(c.yaw) + sz * cosf(c.yaw) > 0.15f; if (sees) { if (c.scare <= 0) evRun = true; c.scare = 0.9f; c.tx = -sx / tmax(d, 0.1f); c.tz = -sz / tmax(d, 0.1f); }
                    if (c.scare > 0) { c.scare -= dt; if (c.scare <= 0) { c.t = 2; c.vx = 0; } stroll(c, c.tx, c.tz, 3.6f, dt); } else { c.t -= dt; if (c.t < 0) { c.t = rng.f(2.5f, 5); float a = rng.f(0, 2 * PI); c.vx = cosf(a); c.vz = sinf(a); if (rng.f() < 0.4f) c.vx = c.vz = 0; } if (c.t < 1.4f && (c.vx || c.vz)) stroll(c, c.vx, c.vz, 0.8f, dt); }
                } else if (c.kind == K_CAR) { float dir = c.scare >= 0 ? 1.0f : -1.0f; if (c.x * dir > 11) { c.scare = -dir; dir = -dir; } float nx = c.x + dir * 1.5f; stroll(c, nx - c.x, road(nx) - c.z, 2.3f, dt); }
            }
        }
        for (Devil& d : dev) {
            float dx = d.tx - d.x, dz = d.tz - d.z, l = hypotf(dx, dz); if (l < 0.6f) { float a = rng.f(0, 2 * PI), q = rng.f(3, 12); d.tx = cosf(a) * q; d.tz = sinf(a) * q; } else { d.x += dx / l * 2.7f * dt; d.z += dz / l * 2.7f * dt; }
            float ox = x - d.x, oz = z - d.z, o = hypotf(ox, oz); if (o < 1.7f && dizzy <= 0) { dizzy = 1.6f; evWind = true; ox /= tmax(o, 0.1f); oz /= tmax(o, 0.1f); vx = ox * 9; vz = oz * 9; if (held >= 0) { Cut& c = cut[held]; c.st = FALL; c.vy = 5; c.vx = -oz * 6; c.vz = ox * 6; held = -1; } }
        }
    }

    // ---- drawing. cy: which way the camera looks at it
    void draw(FrameIn& fi, float clock, float camYaw, vec3 eye, bool cover) const {
        fi.world3 = 1; fi.pulp.clear(); auto add = [&](int m, int k, int hole, int call, vec3 p, float w, float tx, float tz, float s, float a, int n, bool write) { PulpDraw d = { { m, k, hole, call }, { p.x, p.y, p.z, w }, { tx, tz, s, a }, n, write }; fi.pulp.push_back(d); };
        add(0, 0, 0, 0, V(0, 0, 0), 0, 0, 0, 1, 1, 6, false); add(1, 0, 0, 0, V(0, 0, 0), 0, 0, 0, 1, 1, 6, true); struct D { float far_; PulpDraw d; }; std::vector<D> v; auto put = [&](int k, int hole, int call, float px, float py, float pz, float yaw, float tx, float tz, float s) { D q = { hypotf(px - eye.x, pz - eye.z), { { 2, k, hole, call }, { px, py, pz, yaw }, { tx, tz, s, 1 }, 6, true } }; v.push_back(q); };
        for (int i = 0; i < 9; i++) { float a = 2 * PI * i / 9 + 0.5f * hash1(i, 5), r = 38 + 14 * hash1(i, 6); put(K_MESA, 0, 0, sinf(a) * r, 0, cosf(a) * r, a + PI + 0.5f * (hash1(i, 7) - 0.5f), 0, 0, 2.6f + 1.8f * hash1(i, 8)); }
        for (int i = 0; i < 22; i++) { float a = 2 * PI * hash1(i, 15), r = 6 + 17 * hash1(i, 16), px = sinf(a) * r, pz = cosf(a) * r; bool ok = fabsf(pz - road(px)) > 1.6f; for (int j = 0; j < P->n; j++) ok = ok && hypotf(px - P->hole[j].x, pz - P->hole[j].z) > 2.2f; if (ok) put(K_BUSH, 0, 0, px, 0, pz, (hash1(i, 17) - 0.5f) * 2, 0, 0, 0.8f + 0.7f * hash1(i, 18)); }
        int kind = held >= 0 ? cut[held].kind : -1, hot = held < 0 && !won ? under(GRAB) : -1; for (int i = 0; i < P->n; i++) if (!full[i]) put(P->hole[i].kind, 1, P->hole[i].kind == kind, P->hole[i].x, 0, P->hole[i].z, P->hole[i].yaw, 0, 0, 1);
        for (int i = 0; i < (int)cut.size(); i++) { const Cut& c = cut[i]; float nx = sinf(c.yaw), nz = cosf(c.yaw), w = 0, y = c.y; if (c.st == LIFT) w = -0.10f * (vx * nx + vz * nz) / SPEED * 2 + 0.06f * sinf(clock * 5); else if (c.st == FALL) w = 0.28f * sinf(clock * 9); else if (i == hot) w = 0.10f * sinf(clock * 22); else if (c.st == STAND && c.walk > 0) y += 0.10f * fabsf(sinf(c.walk * 3.2f)); put(c.kind, 0, 0, c.x, y, c.z, c.yaw, nx * w, nz * w, 1); }
        if (!cover) for (const Devil& d : dev) put(K_DEVIL, 0, 0, d.x, 0, d.z, camYaw, 0, 0, 1);
        std::sort(v.begin(), v.end(), [](const D& a, const D& b) { return a.far_ > b.far_; }); for (const D& q : v) if (q.d.i[1] != K_MESA) { PulpDraw s = q.d; s.i[0] = 3; s.write = false; fi.pulp.push_back(s); } const float big = cover ? 1.9f : 1.0f; add(6, 0, 0, 0, V(x, 0, z), 0, 0, 0, big, 1, 6, false);
        for (const D& q : v) fi.pulp.push_back(q.d); float wob = dizzy > 0 ? 0.25f * dizzy * sinf(clock * 14) : 0; vec3 S = V(x, ALT + (cover ? 2.0f : 0.0f) + 0.10f * sinf(clock * 1.7f), z); add(4, 0, 0, 0, S, 0, clampf(-vx * 0.028f, -0.25f, 0.25f) + wob, clampf(-vz * 0.028f, -0.25f, 0.25f), big, beam, 10 * 72 * 6, true); if (beam > 0.02f) add(5, 0, 0, 0, S, 0, 0, 0, 1, beam, 48 * 6, false);
    }
};

// the bot of the self test: go to a piece without showing the living ones a shadow, carry it to its hole, let go
struct DesertBot {
    void think(const Desert& d, vec2& mv, bool& on, float& face) {
        mv = V2(0, 0); on = false; float gx = d.x, gz = d.z; face = 0;
        if (d.held >= 0) { const Desert::Cut& c = d.cut[d.held]; int h = d.holeFor(c, 99); if (h < 0) return; gx = d.P->hole[h].x; gz = d.P->hole[h].z; face = d.P->hole[h].yaw; on = hypotf(gx - d.x, gz - d.z) > 0.6f || cosf(c.yaw - face) < 0.95f || c.y < Desert::hang(c.kind) - 0.2f; }
        else { float b = 1e9f; for (const Desert::Cut& c : d.cut) { if (c.st != Desert::STAND) continue; float r = hypotf(c.x - d.x, c.z - d.z); if (r < b) { b = r; gx = c.x; gz = c.z; } } on = b < 1.2f; }
        for (const Desert::Devil& v : d.dev) { float ox = d.x - v.x, oz = d.z - v.z, o = hypotf(ox, oz); if (o < 3.6f) { gx = d.x + ox / o * 3 - oz / o; gz = d.z + oz / o * 3 + ox / o; } }
        float dx = gx - d.x, dz = gz - d.z, l = hypotf(dx, dz); if (l > 0.05f) { float s = tmin(1.0f, l / 1.5f); mv = V2(dx / l * s, dz / l * s); }
    }
};
