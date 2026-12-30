// game.h - the plates on screen: camera, keys, drawing with the pen, menus.
#pragma once
#include "levels.h"
#include "pen.h"
#include "audio.h"

struct Input { bool key[256] = {}, hit[256] = {}; bool click = false; float mx = 0, my = 0, dx = 0, dy = 0; };
enum { ST_TITLE, ST_PLAY, ST_PAUSE, ST_DEAD, ST_WON, ST_END };

struct Game {
    Sim s; Input in; FrameIn fi; Audio* a = 0; Pen pen; int st = ST_TITLE, lv = 0, done = 0, pick = 0; float best[16] = {}; bool quit = false, wantFull = false; char savePath[512] = "";
    float W = 1280, H = 720, k = 1, yaw = 0.6f, pitch = 0.42f, stT = 0, clock = 0, sens = 1, wink = 0; vec3 eye, R, U, F; float foc = 1, cx = 0, cy = 0, fx0, fy0, fx1, fy1; static constexpr float DIST = 14, NEARZ = 2, FARZ = 40;
    vec3 mUp = { 0, 1, 0 }, mFw = { 0, 0, 1 }; bool latched = false; float latchT = 0; int keysWas = 0; float stepAt = 0, slipT = 9, nodeT = 9; bool newBest = false; vec3 headAt; float zoom = 0;

    bool captured() const { return st == ST_PLAY; }
    void sound(int id, float g = 0.5f, float r = 1) { if (a) a->play(id, g, r); }
    void go(int n) { st = n; stT = 0; if (n == ST_TITLE) { camera(); s.hd[0].d = s.hd[0].gaze[0] = -F; s.hd[0].up = U; } }
    void load(int i) { lv = i; s.start(LV[i]); yaw = LV[i].yaw; pitch = LV[i].pitch; latched = false; mUp = s.up(s.me); mFw = s.heading(); stepAt = 0; slipT = nodeT = 9; newBest = false; }
    void init(Audio* au) { a = au; FILE* f = savePath[0] ? fopen(savePath, "rb") : 0; if (f) { int d = 0; float b[16]; if (fread(&d, 4, 1, f) == 1 && fread(b, sizeof b, 1, f) == 1) { done = tmax(0, tmin(d, NLV)); memcpy(best, b, sizeof best); } fclose(f); } pick = tmin(done, NLV - 1); load(2); go(ST_TITLE); }
    void save() { FILE* f = savePath[0] ? fopen(savePath, "wb") : 0; if (f) { fwrite(&done, 4, 1, f); fwrite(best, sizeof best, 1, f); fclose(f); } }

    void camera() {
        k = tmin(H / 720, W / 1100); float side = 648 * k; cx = W / 2; cy = H / 2 + 22 * k; fx0 = W / 2 - side / 2; fx1 = fx0 + side; fy0 = H / 2 - side / 2; fy1 = fy0 + side; foc = 318 * k * DIST / 3.9f; if (st == ST_TITLE) { foc *= 0.86f; cy -= 14 * k; }
        F = V(-sinf(yaw) * cosf(pitch), -sinf(pitch), -cosf(yaw) * cosf(pitch)); R = norm(cross(F, V(0, 1, 0))); U = cross(R, F); eye = F * -DIST;
    }
    vec3 proj(vec3 p) const { p = p - eye; float d = tmax(dot(p, F), 0.5f); return V(cx + foc * dot(p, R) / d, cy - foc * dot(p, U) / d, FARZ / (FARZ - NEARZ) * (d - NEARZ) / d); }
    float scaleAt(vec3 p) const { return foc / tmax(dot(p - eye, F), 0.5f); }

    // the keys mean directions on the screen; this finds the direction on the sheet that looks like it
    vec2 steer(vec2 key) const { const Sheet& sh = s.sh[s.me.s]; float ax = dot(sh.u, R), ay = dot(sh.u, U), bx = dot(sh.v, R), by = dot(sh.v, U); float g0 = ax * key.x + ay * key.y, g1 = bx * key.x + by * key.y, m00 = ax * ax + ay * ay + 0.03f, m11 = bx * bx + by * by + 0.03f, m01 = ax * bx + ay * by, det = m00 * m11 - m01 * m01; vec2 d = V2((g0 * m11 - g1 * m01) / det, (g1 * m00 - g0 * m01) / det); float l = sqrtf(d.x * d.x + d.y * d.y); return l < 0.05f ? V2(0, 0) : V2(d.x / l, d.y / l); }

    void update(float dt, float w, float h) {
        W = w; H = h; clock += dt; stT += dt; const bool ok = in.hit[VK_RETURN] || in.hit[VK_SPACE] || in.click; vec2 d = V2(0, 0); bool slip = false; int keys = 0;
        if (in.hit['M'] && a) a->vol = a->vol > 0 ? 0.0f : 0.8f;
        if (st == ST_TITLE) {
            yaw += dt * 0.10f; pitch = 0.34f + 0.10f * sinf(clock * 0.21f); int o = pick, top = NLV - 1; if (in.hit[VK_RIGHT] || in.hit['D']) pick++; if (in.hit[VK_LEFT] || in.hit['A']) pick--; pick = tmax(0, tmin(pick, top)); int m = plateAt(in.mx, in.my); if (m >= 0 && m <= top) pick = m; if (o != pick) sound(SN_TICK, 0.3f);
            camera(); vec3 p = eye + F * (DIST - 4.5f) + R * ((in.mx - cx) / foc * (DIST - 4.5f)) + U * ((cy - in.my) / foc * (DIST - 4.5f)); s.hd[0].turn = 1.4f; s.turnHeads(dt, p, V(0, 0, 0)); s.t += dt;
            if (in.hit[VK_ESCAPE]) quit = true; else if (ok) { sound(SN_NODE, 0.4f); load(pick); go(ST_PLAY); }
        } else if (st == ST_PLAY) {
            if (in.hit[VK_ESCAPE]) { go(ST_PAUSE); sound(SN_TICK, 0.4f); } else {
                if (in.hit['R']) load(lv); yaw -= in.dx * 0.0032f * sens; pitch = clampf(pitch + in.dy * 0.0032f * sens, -1.35f, 1.35f); camera(); vec2 key = V2(0, 0);
                if (in.key['D'] || in.key[VK_RIGHT]) { key.x += 1; keys |= 1; } if (in.key['A'] || in.key[VK_LEFT]) { key.x -= 1; keys |= 2; } if (in.key['W'] || in.key[VK_UP]) { key.y += 1; keys |= 4; } if (in.key['S'] || in.key[VK_DOWN]) { key.y -= 1; keys |= 8; }
                if (keys != keysWas) latched = false; keysWas = keys;
                if (key.x || key.y) { d = steer(key); if (latched) { latchT += dt; if (latchT > 0.25f && d.x * s.dir.x + d.y * s.dir.y > 0.75f) latched = false; } if (latched) d = s.dir; }
                slip = in.hit[VK_SPACE]; tick(dt, d, slip);
            }
        } else if (st == ST_PAUSE) { if (in.hit[VK_ESCAPE] || ok) go(ST_PLAY); else if (in.hit['Q']) { load(2); go(ST_TITLE); } else if (in.hit['R']) { load(lv); go(ST_PLAY); } }
        else if (st == ST_DEAD) { if (stT > 2.1f || (stT > 0.6f && ok)) { load(lv); go(ST_PLAY); } }
        else if (st == ST_WON) { yaw += dt * 0.25f; if (stT > 0.8f && ok) { if (lv + 1 < NLV) { load(lv + 1); go(ST_PLAY); } else go(ST_END); } else if (stT > 0.8f && in.hit['R']) { load(lv); go(ST_PLAY); } }
        else if (st == ST_END) { yaw += dt * 0.12f; if (stT > 1 && (ok || in.hit[VK_ESCAPE])) { load(2); go(ST_TITLE); } }
        if (a) { a->hum = st == ST_PAUSE ? 0.3f : 1.0f; a->expo = st == ST_PLAY ? s.expo : 0; a->trace = st == ST_PLAY && s.tracing >= 0 ? s.node[s.tracing] : 0; }
        // the little person tumbles over corners rather than snapping
        pose(dt); slipT += dt; nodeT += dt;
        in.click = false; in.dx = in.dy = 0; memset(in.hit, 0, sizeof in.hit); draw();
    }
    void pose(float dt) {
        vec3 up = s.up(s.me), fw = s.heading(); if (!s.moving || st != ST_PLAY) { vec3 v = eye - s.pos(); v = v - up * dot(v, up); if (len(v) > 1.5f) fw = norm(v); }   // standing around, they face you
        if (dot(up, mUp) < -0.98f) mUp = norm(mUp + mFw * 0.3f); if (dot(fw, mFw) < -0.98f) mFw = norm(mFw + cross(up, mFw) * 0.3f); float e = 1 - expf(-dt * 16); mUp = norm(mUp + (up - mUp) * e); mFw = norm(mFw + (fw - mFw) * e);
    }
    void tick(float dt, vec2 d, bool slip) {
s.step(dt, d, slip); if (s.evTurn) { latched = true; latchT = 0; sound(SN_TURN, 0.35f); } if (s.evSlip) { slipT = 0; sound(SN_SLIP, 0.5f); } if (s.evSeen) sound(SN_SEEN, 0.28f); if (s.evNode) { nodeT = 0; int n = 0; for (int i = 0; i < s.nn; i++) n += s.node[i] >= 1; sound(SN_NODE, 0.5f, powf(2, (n - 1) / 6.0f)); }
        if (s.walked > stepAt) { stepAt = s.walked + 0.30f; sound(SN_STEP, 0.25f, 0.9f + 0.2f * hash1((int)(s.walked * 10), 3)); }
        if (s.dead) { go(ST_DEAD); sound(SN_DEAD, 0.8f); } if (s.won) { go(ST_WON); sound(SN_WIN, 0.6f); newBest = best[lv] == 0 || s.t < best[lv]; if (newBest) best[lv] = s.t; done = tmax(done, lv + 1); save(); }
    }

    // ---- drawing
    int hidden(vec3 p, int a, int b) const { int n = 0; vec3 q = p + norm(eye - p) * 0.02f; for (int j = 0; j < s.ns; j++) if (j != a && j != b && Sim::blocks(s.sh[j], eye, q)) n++; return n; }
    // a pen line through space: it wobbles, swells, and breaks up where a sheet lies over it
    void line3(vec3 a, vec3 b, float r, u32 seed, int s0 = -1, int s1 = -1, float dash = 0, float grow = 1) {
        float l = len(b - a); int n = tmax(2, (int)(l * 14)); vec3 p0 = proj(a); float w0 = r; bool on0 = false; vec3 e = proj(b); vec2 nr = V2(-(e.y - p0.y), e.x - p0.x); float nl = sqrtf(nr.x * nr.x + nr.y * nr.y); if (nl < 1) return; nr.x /= nl; nr.y /= nl;
        for (int i = 0; i <= n; i++) {
            float t = i / (float)n, m = t * l; if (t > grow) break; vec3 w = mixv(a, b, t), p = proj(w); float j = (noise1(m * 2.3f, seed) - 0.5f) * 3.0f * k * smooth(0, 0.12f, t) * smooth(1, 0.88f, t); p.x += nr.x * j; p.y += nr.y * j;
            float rr = r * (0.72f + 0.62f * noise1(m * 3.1f, seed + 7)); int hid = s0 >= -1 && r > 1.2f * k ? hidden(w, s0, s1) : 0; bool on = true; if (hid) { rr *= 0.72f; on = noise1(m * 3.4f, seed + 13) > 0.36f; } else if (noise1(m * 1.9f, seed + 31) > 0.955f) on = false; if (dash > 0) on = fmodf(m, dash) < dash * 0.55f;
            p.z -= 0.0006f; if (i && on && on0) pen.seg(p0.x, p0.y, p.x, p.y, w0, rr, 1, p0.z, p.z); if (on) pen.disc(p.x, p.y, rr, 1, p.z); p0 = p; w0 = rr; on0 = on;
        }
    }
    void person() {
        vec3 P = s.pos(), up = mUp, f = norm(mFw - up * dot(mFw, up)), r = cross(up, f); const Sheet& sh = s.sh[s.me.s]; bool front = dot(sh.n, eye - P) * s.me.side > 0; float ph = s.walked * 8.5f, sw = s.moving && st == ST_PLAY ? 1.0f : 0.0f, wd = 1.5f - 0.5f * sw; float bob = 0.012f * fabsf(sinf(ph)) * sw, u = scaleAt(P); const float big = 1.32f; auto q = [&](float x, float y, float z) { return P + (r * x + up * (y + bob) + f * z) * big; }; u *= big;
        struct C { vec3 a, b; float ra, rb; }; C c[9]; int n = 0; float a = sinf(ph) * 0.13f * sw, b = -a, la = tmax(0.0f, cosf(ph)) * 0.05f * sw, lb = tmax(0.0f, -cosf(ph)) * 0.05f * sw; vec3 hip = q(0, 0.27f, 0), nk = q(0, 0.47f, 0.02f * sw);
        c[n++] = { hip, nk, 0.056f, 0.074f }; c[n++] = { q(0, 0.60f, 0.03f * sw), q(0, 0.61f, 0.035f * sw), 0.076f, 0.076f };
        c[n++] = { q(0.035f, 0.26f, 0), q(0.042f * wd, 0.14f, a * 0.55f + 0.03f * sw), 0.032f, 0.027f }; c[n++] = { q(0.042f * wd, 0.14f, a * 0.55f + 0.03f * sw), q(0.050f * wd, 0.02f + la, a), 0.027f, 0.030f }; c[n++] = { q(-0.035f, 0.26f, 0), q(-0.042f * wd, 0.14f, b * 0.55f + 0.03f * sw), 0.032f, 0.027f }; c[n++] = { q(-0.042f * wd, 0.14f, b * 0.55f + 0.03f * sw), q(-0.050f * wd, 0.02f + lb, b), 0.027f, 0.030f };
        bool reach = s.tracing >= 0 && st == ST_PLAY; c[n++] = { q(0.075f, 0.45f, 0), q(reach ? 0.24f : 0.135f, reach ? 0.60f : 0.27f, b * 0.8f), 0.026f, 0.022f }; c[n++] = { q(-0.075f, 0.45f, 0), q(reach ? -0.24f : -0.135f, reach ? 0.60f : 0.27f, a * 0.8f), 0.026f, 0.022f };
        // on your side of the sheet: solid ink with a gap around it. On the far side: only an outline
        float z[9][2]; vec3 pa[9], pb[9]; for (int i = 0; i < n; i++) { pa[i] = proj(c[i].a); pb[i] = proj(c[i].b); z[i][0] = pa[i].z - 0.0012f; z[i][1] = pb[i].z - 0.0012f; } const float o = 1.6f * k;
        for (int pass = 0; pass < 3; pass++) { if (pass == 2 && front) break; float g = pass == 0 ? (front ? 2.6f * k : 3.4f * k) : pass == 1 ? (front ? 0.3f * k : o) : -0.2f * k, ink = pass == 1 ? 1.0f : 0.0f; for (int i = 0; i < n; i++) { float ra = c[i].ra * u + g, rb = c[i].rb * u + g; if (ra <= 0 || rb <= 0) continue; pen.disc(pa[i].x, pa[i].y, ra, ink, z[i][0]); pen.disc(pb[i].x, pb[i].y, rb, ink, z[i][1]); pen.seg(pa[i].x, pa[i].y, pb[i].x, pb[i].y, ra, rb, ink, z[i][0], z[i][1]); } }
    }
    int plateAt(float x, float y) const { for (int i = 0; i < NLV; i++) { vec2 c = plate(i); if (fabsf(x - c.x) < 24 * k && fabsf(y - c.y) < 24 * k) return i; } return -1; }
    vec2 plate(int i) const { return V2(W / 2 + (i - (NLV - 1) * 0.5f) * 62 * k, fy1 - 70 * k); }
    static std::string clockText(float t) { int c = (int)(t * 100); return fmt("%d:%02d.%02d", c / 6000, c / 100 % 60, c % 100); }

    void draw() {
        camera(); fi.world.clear(); fi.over.clear(); fi.heads.clear(); Globals& g = fi.g; memset(&g, 0, sizeof g); auto put = [](float* d, vec3 v, float w) { d[0] = v.x; d[1] = v.y; d[2] = v.z; d[3] = w; };
        const bool dead = st == ST_DEAD, close = dead && stT > 0.12f; bool flip = dead && stT < 2.0f && (stT > 0.16f); vec3 green = V(0, 1, 0.055f), dark = V(0.102f, 0.102f, 0.102f); put(g.fg, flip ? dark : green, 1); put(g.bg, flip ? green : dark, 1);
        { float a = 2 * foc / W, b = 2 * foc / H, ox = 2 * cx / W - 1, oy = 2 * cy / H - 1, zz = FARZ / (FARZ - NEARZ); vec3 rx = R * a + F * ox, ry = U * -b + F * oy, rz = F * zz; const vec3 row[4] = { rx, ry, rz, F }; for (int i = 0; i < 4; i++) { g.vp[i] = row[i].x; g.vp[4 + i] = row[i].y; g.vp[8 + i] = row[i].z; g.vp[12 + i] = -dot(row[i], eye); } g.vp[14] -= zz * NEARZ; }
        put(g.cam, eye, 1); put(g.right, R, 0); put(g.up, U, 0); g.misc[0] = clock; g.misc[1] = st == ST_PLAY || st == ST_PAUSE ? s.expo : 0; g.misc[2] = W; g.misc[3] = H; g.frame[0] = fx0; g.frame[1] = fy0; g.frame[2] = fx1; g.frame[3] = fy1; fi.creep = g.misc[1] > 0.01f; fi.pen = 3.4f * k;
        for (int i = 0; i < s.ns && !close; i++) { const Sheet& q = s.sh[i]; put(g.shC[i], q.c, 0); put(g.shU[i], q.u, q.hu); put(g.shV[i], q.v, q.hv); } g.cnt[0] = close ? 0 : s.ns;
        const bool asleep = st == ST_WON || st == ST_END; wink = fmodf(clock, 4.3f);
        for (int i = 0; i < s.nh; i++) {
            const Head& h = s.hd[i]; vec3 z = h.d, y = h.up, c = h.c; float sc = 1; if (close) { if (i) continue; float t = smooth(0.12f, 0.42f, stT); z = norm(mixv(h.d, -F, tmin(1.0f, t * 2))); y = norm(U - z * dot(U, z)); c = mixv(h.c, eye + F * 7.2f - U * 0.12f, t); sc = lerpf(1, 1.55f, t); }
            vec3 x = cross(y, z); float* m = g.head[i]; put(m, x * sc, 0); put(m + 4, y * sc, 0); put(m + 8, z * sc, 0); put(m + 12, c, 1);
            for (int f = 0; f < h.faces; f++) { float sg = f ? -1.0f : 1.0f; vec3 gz = h.gaze[f]; HeadDraw d = { i, f, asleep || (st == ST_TITLE && wink < 0.13f), close ? 0.0f : dot(gz, x) * sg, close ? 0.0f : dot(gz, y) }; fi.heads.push_back(d); if (!asleep && !dead && st != ST_TITLE) { Eye e = s.eye(i, f); int n = g.cnt[1]++; put(g.eyeP[n], e.p, cosf(CONE)); put(g.eyeD[n], e.d, 1); } }
        }
        if (st == ST_TITLE) { Eye e = s.eye(0, 0); g.cnt[1] = 1; put(g.eyeP[0], e.p, cosf(CONE)); put(g.eyeD[0], e.d, 1); }
        pen.o = &fi.world;
        if (!close) {
            for (int i = 0; i < s.ns; i++) { const Sheet& q = s.sh[i]; vec3 c[4]; for (int j = 0; j < 4; j++) c[j] = q.c + q.u * (j == 0 || j == 3 ? -q.hu : q.hu) + q.v * (j < 2 ? -q.hv : q.hv); for (int j = 0; j < 4; j++) { line3(c[j], c[(j + 1) & 3], 2.3f * k, i * 10 + j + 1, i); vec3 p = proj(c[j]); pen.disc(p.x, p.y, 3.4f * k, 1, p.z - 0.0006f); } }
            for (int i = 0; i < s.ns; i++) for (int j = i + 1; j < s.ns; j++) { vec3 p, q; if (Sim::crossing(s.sh[i], s.sh[j], p, q)) line3(p, q, 1.6f * k, 200 + i * 10 + j, i, j); }
        }
        if (st != ST_TITLE && !close) {
            for (int i = 0; i < s.nn; i++) {
                vec3 N = s.nodeAt(i), n = s.sh[s.L->nd[i].s].n; float f = s.node[i], u = scaleAt(N); bool is = f >= 1; const Head* h = &s.hd[0]; for (int j = 1; j < s.nh; j++) if (len(s.hd[j].c - N) < len(h->c - N)) h = &s.hd[j];
                if (is) { bool last = nodeT < 0.5f && s.nn; line3(N, h->c + norm(N - h->c) * 0.70f, 1.0f * k, 300 + i, -2, -2, 0, last ? 1.0f : 1.0f); }
                // a ring lying on the sheet, a pin through it, and its letter
                const Sheet& q = s.sh[s.L->nd[i].s]; int M = 40; for (int j = 0; j < M; j++) { float a0 = 2 * PI * j / M, a1 = 2 * PI * (j + 1) / M; bool ink = j / (float)M < f; vec3 a = proj(N + (q.u * cosf(a0) + q.v * sinf(a0)) * NODE_R), b = proj(N + (q.u * cosf(a1) + q.v * sinf(a1)) * NODE_R); if (ink || is) { pen.seg(a.x, a.y, b.x, b.y, 2.4f * k, 2.4f * k, 1, a.z - 0.001f, b.z - 0.001f); pen.disc(a.x, a.y, 2.4f * k, 1, a.z - 0.001f); pen.disc(b.x, b.y, 2.4f * k, 1, b.z - 0.001f); } else if (j & 1) pen.seg(a.x, a.y, b.x, b.y, 1.1f * k, 1.1f * k, 1, a.z - 0.001f, b.z - 0.001f); }
                vec3 a = proj(N + n * 0.16f), b = proj(N - n * 0.16f), c = proj(N); pen.seg(a.x, a.y, b.x, b.y, 1.2f * k, 1.2f * k, 1, a.z - 0.001f, b.z - 0.001f); float rr = 0.085f * u; pen.disc(c.x, c.y, rr + 2.5f * k, 0, c.z - 0.0012f); pen.disc(c.x, c.y, rr, 1, c.z - 0.0013f); if (!is) pen.disc(c.x, c.y, rr - 2 * k, 0, c.z - 0.0014f);
            }
            if (st == ST_PLAY || st == ST_PAUSE || dead) { for (int i = 0; i < s.nh; i++) for (int f = 0; f < s.hd[i].faces; f++) if (s.hd[i].sees[f]) line3(s.eye(i, f).p, s.body(s.me) + mUp * 0.35f, (0.9f + 1.6f * s.expo) * k, 400 + (int)(clock * 14), -2, -2, 0.16f); }
            person();
        }
        pen.o = &fi.over; ui(dead);
    }
    void ui(bool dead) {
        const float m = W / 2, L0 = tmax(18 * k, fx0 - 268 * k), R0 = fx1 + 34 * k; pen.box(fx0, fy0, fx1 - fx0, fy1 - fy0, tmax(1.0f, floorf(1.6f * k)));
        auto head = [&](const std::string& t, float sz = 19, float y = 30) { float w = Pen::width(t, sz * k); pen.rect(m - w / 2 - 12 * k, fy0 + (y - 9) * k, w + 24 * k, (sz + 18) * k, 0); pen.text(m, fy0 + y * k, t, sz * k, 0.5f); };
        auto foot = [&](const std::string& t, float sz = 13) { float w = Pen::width(t, sz * k); pen.rect(m - w / 2 - 12 * k, fy1 - 42 * k, w + 24 * k, 30 * k, 0); pen.text(m, fy1 - 34 * k, t, sz * k, 0.5f); };
        if (st == ST_TITLE) {
            head("BLIND SIDE", 40, 34); for (int i = 0; i < NLV; i++) { vec2 c = plate(i); bool open = true, on = i == pick; float r = 21 * k; pen.rect(c.x - r, c.y - r, 2 * r, 2 * r, on ? 1.0f : 0.0f); if (!on && open) pen.box(c.x - r, c.y - r, 2 * r, 2 * r, 1.5f * k); if (open) pen.text(c.x, c.y - 8 * k, fmt("%d", i + 1), 16 * k, 0.5f, on ? 0.0f : 1.0f); else pen.disc(c.x, c.y, 2.5f * k); if (on) { pen.rect(c.x - r + 2.5f * k, c.y - r + 2.5f * k, 2 * r - 5 * k, 2 * r - 5 * k, 1); pen.text(c.x, c.y - 8 * k, fmt("%d", i + 1), 16 * k, 0.5f, 0); } }
            foot(LV[pick].title); pen.text(L0, fy0, "YOU ARE THE\nSMALL ONE.\n\nTRACE EVERY RING.\n\nDO NOT BE\nLOOKED AT.", 14 * k); pen.text(R0, fy0, "WASD   WALK\nMOUSE  TURN IT\nSPACE  SLIP\n       THROUGH\nR      AGAIN\nESC    STOP\nF11    FULL", 14 * k); if (best[pick] > 0) pen.text(R0, fy1 - 60 * k, "BEST\n" + clockText(best[pick]), 14 * k); return;
        }
        if (st == ST_END) { head("NOBODY SAW YOU", 26); foot("CLICK"); float t = 0; std::string l; for (int i = 0; i < NLV; i++) { t += best[i]; l += fmt("%d  ", i + 1) + clockText(best[i]) + "\n"; } pen.text(R0, fy0, l + "\nALL OF IT\n" + clockText(t), 14 * k); return; }
        if (dead) { if (stT > 0.45f) { float w = Pen::width("OBSERVED", 44 * k); pen.rect(m - w / 2 - 18 * k, fy1 - 92 * k, w + 36 * k, 74 * k, 1); pen.text(m, fy1 - 77 * k, "OBSERVED", 44 * k, 0.5f, 0); } return; }
        head(LV[lv].title); pen.text(L0, fy0, fmt("PLATE %d", lv + 1), 22 * k); pen.text(L0, fy0 + 60 * k, LV[lv].note, 14 * k); int n = 0; for (int i = 0; i < s.nn; i++) n += s.node[i] >= 1;
        for (int i = 0; i < s.nn; i++) { float x = L0 + (12 + i * 32) * k, y = fy1 - 14 * k; pen.arc(x, y, 9 * k, 1.1f * k, 0, 1); if (s.node[i] >= 1) pen.disc(x, y, 9 * k); else if (s.node[i] > 0) pen.arc(x, y, 9 * k, 2.8f * k, 0, s.node[i]); } pen.text(L0, fy1 - 62 * k, clockText(s.t), 14 * k);
        // how much it has seen of you
        float x = R0 + 10 * k, y0 = fy0 + 44 * k, y1 = fy1; pen.text(R0, fy0, "ATTENTION", 14 * k); for (int i = 0; i <= 20; i++) { float y = lerpf(y1, y0, i / 20.0f); pen.rect(x + 22 * k, y - 0.7f * k, (i % 5 ? 8 : 16) * k, 1.5f * k, 1); } pen.box(x, y0, 16 * k, y1 - y0, 1.5f * k); float e = s.expo * (y1 - y0 - 8 * k); pen.rect(x + 4 * k, y1 - 4 * k - e, 8 * k, e, 1);
        // slipping through takes a moment to come back
        if (s.cd > 0 && st == ST_PLAY) { vec3 p = proj(s.pos() + mUp * 0.3f); pen.arc(p.x, p.y, 40 * k, 1.3f * k, 0, 1 - s.cd / SLIP_CD); }
        // if the head is in the way, a ring shows where you are
        if (st == ST_PLAY) { vec3 b = s.pos() + mUp * 0.3f, v = b - eye; bool hid = false; for (int i = 0; i < s.nh; i++) { vec3 c = s.hd[i].c - eye; float t = dot(c, v) / dot(v, v); if (t > 0 && t < 1 && len(c - v * t) < 0.85f) hid = true; } if (hid) { vec3 p = proj(b); for (int i = 0; i < 8; i++) pen.arc(p.x, p.y, 25 * k, 3.4f * k, i / 8.0f, i / 8.0f + 0.07f, 0); for (int i = 0; i < 8; i++) pen.arc(p.x, p.y, 25 * k, 1.8f * k, i / 8.0f, i / 8.0f + 0.07f); pen.disc(p.x, p.y, 5.5f * k, 0); pen.disc(p.x, p.y, 3.5f * k); } }
        if (st == ST_WON) { foot(lv + 1 < NLV ? "NOT OBSERVED. CLICK FOR THE NEXT PLATE" : "NOT OBSERVED. CLICK", 13); pen.text(R0 + 66 * k, fy0 + 44 * k, newBest ? "BEST\nTIME" : "BEST\n" + clockText(best[lv]), 14 * k); }
        if (st == ST_PAUSE) { float w = 300 * k, h = 190 * k; pen.rect(m - w / 2, H / 2 - h / 2, w, h, 0); pen.box(m - w / 2, H / 2 - h / 2, w, h, 1.6f * k); pen.text(m, H / 2 - 66 * k, "STOPPED", 26 * k, 0.5f); pen.text(m - 118 * k, H / 2 - 4 * k, "CLICK  GO ON\nR      AGAIN\nQ      ALL PLATES", 14 * k); }
        else if (st == ST_PLAY && lv == 0 && s.t < 9 && !n) foot(s.t < 4.5f ? "WASD TO WALK. MOUSE TURNS THE PLATE" : "SPACE SLIPS TO THE OTHER SIDE");
    }
};
