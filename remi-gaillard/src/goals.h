// goals.h - with the word goals in obj\autotest: a reel of different strikes at goal, test_results\goals.mp4. A virtual player plays every kind of
// shot many times on the sticks, with the normal inaccuracy, and the nicest one of each is filmed. Nothing helps the ball on its way.
#pragma once
#include "film.h"

enum { STAND, JOG, SPRINT, VOLLEY, RUNVOLLEY, SPRINTVOLLEY };      // how it is played
enum { CLEAN, CURL, SWERVE, POST, BAR };             // what is looked for
enum { NONE_, BEHIND, NETCAM, CLOSE_, SIDE };        // the camera of the replay
struct Shot {
    const char* name; int lv; float x, z, tx; int kind; float ax, ay; int run, hold, want, cam;
    float yaw = 0, dy = 0, vy = 0, vs = 0; u32 luck = 1; int struck = -1, line = -1, metal = -1; float v = 0, rpm = 0, score = -1, bow = 0; vec3 from = { 0, 0, 0 }, hitAt = { 0, 0, 0 }, in = { 0, 0, 0 };      // found by trying
};
struct Goals : Film {
    std::vector<vec3> path; bool let = false, looks = false;      // looks: the head is left to the game
    Goals(Renderer& r, Game& g, Audio& a, const char* d) : Film(r, g, a, d) {}
    static float gz(int lv) { return lv ? -(Park::Z + 0.05f) : -(GOAL_Z + 0.06f); }
    static float gw(int lv) { return lv ? 1.5f : GOAL_W; }
    static float gh(int lv) { return lv ? 2.0f : GOAL_H; }
    void start(const Shot& T) {
        G.A = 0; G.pad = Pad(); const int was = G.level; if (have[T.lv]) { G.W = world[T.lv]; G.him = man[T.lv]; G.level = T.lv; } else { G.level = -1; G.enter(T.lv); world[T.lv] = G.W; man[T.lv] = G.him; have[T.lv] = true; } if (was != T.lv) G.newWorld = true;
        G.go(T.lv ? Game::firstOf(1) : 0); G.K = Feel(); clearBalls(G); G.lastFoot = 0; G.cool = G.power = G.pace = G.speedAmt = G.shown = 0; G.wish = V(0, 0, 0); G.charging = G.soling = G.view = G.planted = G.early = G.backward = false; G.luck = T.luck; G.phase = G.bobT = 0; G.now = 0; G.aimX = G.aimY = 0; G.haveHit = false;
        G.pos = G.ppos = V(T.x, 0, T.z); G.vel = V(0, 0, 0); G.yaw = G.pyaw = yawOf(V(T.tx, 0, gz(T.lv)) - G.pos) + T.yaw; G.pitch = G.ppitch = looks ? -0.50f : -0.22f; G.standStill(); const float R_ = (float)G.W.P.radius;
        if (T.kind == STAND) G.put(0, G.pos + G.fwd() * 0.66f + G.right() * (T.ax < -0.5f ? 0.16f : 0.13f) + V(0, R_, 0)); else if (T.kind < VOLLEY) G.place(0, 0.8f);
        else if (T.kind == SPRINTVOLLEY) { G.put(0, G.pos + G.fwd() * 46.0f + G.right() * 5.0f + V(0, 0.4f, 0)); const vec3 to = flat(G.pos + G.fwd() * 13.0f + G.right() * 0.15f - F(G.ball().p)); G.ball().v = D(norm(to) * T.vs + V(0, T.vy, 0)); G.W.setSpin(G.ball(), D(cross(V(0, 1, 0), norm(to)) * -35.0f)); G.ball().asleep = false; G.prev = G.W.balls; }      // a long ball out of the other half, with the backspin such a pass has
        else { G.put(0, G.pos + G.fwd() * 15.0f + G.right() * 2.0f + V(0, 1.0f, 0)); const vec3 to = flat(G.pos + G.right() * 0.15f - F(G.ball().p)); G.ball().v = D(norm(to) * 11.5f + V(0, 6.0f + T.vy, 0)); G.ball().asleep = false; G.prev = G.W.balls; }
        s0 = G.strikes; path.clear(); let = false;
    }
    void play(const Shot& T, int k) {
        Pad p; p.on = true; const bool gone = G.strikes > s0; bool hold_ = false;
        if (T.kind == STAND) hold_ = k >= 30 && k < 30 + Game::ticksFor(T.hold / 102.0f); else if (T.kind < VOLLEY) { if (k >= 20 && !gone) { p.ly = 1; p.lb = T.kind == SPRINT; } hold_ = k >= 20 + T.run && k < 20 + T.run + Game::ticksFor(T.hold / 102.0f); }
        else { if (T.kind == RUNVOLLEY && !gone) p.ly = 0.6f; if (T.kind == SPRINTVOLLEY && k >= 20) { p.ly = gone ? 0.5f : 1; p.lb = !gone; } if (!let && k > 60 && G.ballDist(G.ball()) - G.closing(G.ball()) * 0.12f < 0.95f) let = true; hold_ = k >= 30 && !let; }
        if (hold_) { p.rb = true; const float x = T.ax, y = clampf(T.ay + T.dy, -1, 1), l = sqrtf(x * x + y * y), d = (float)G.K.deadzone; if (l > 0.02f) { const float s = (d + tmin(l, 1.0f) * (0.96f - d)) / l; p.rx = x * s; p.ry = y * s; } }
        G.haveHit = false; G.tick(1 / 120.0f, p); if (looks) { G.label = 0; return; } G.pitch = damp(G.pitch, gone ? -0.08f : -0.20f, gone ? 5.0f : 20.0f, 1 / 120.0f); if (gone) { G.yaw += wrapAngle(yawOf(flat(F(G.ball().p) - G.pos)) - G.yaw) * 0.02f; } G.label = 0; if (G.strikes > s0) path.push_back(F(G.ball().p));
    }
    // plays it once. False: no goal, or not the kind that is wanted
    bool attempt(Shot& T) {
        start(T); T.struck = T.line = T.metal = -1; T.score = -1; const float Z = gz(T.lv), W_ = gw(T.lv), H_ = gh(T.lv); double wag = 0, head = 0; int ground = 0;
        for (int k = 0; k < 760; k++) {
            play(T, k); const Ball& b = G.ball(); const vec3 p = F(b.p); if (T.struck < 0) { if (k > 480) return false; if (G.strikes == s0) continue; T.struck = k; T.from = p; T.v = (float)len(b.v); T.rpm = (float)len(b.w) * 9.55f; head = atan2(b.v.x, -b.v.z); if (T.v < 14 || b.v.z > 0) return false; continue; }
            if (T.line >= 0) { if (k > T.line + 45) return score(T, wag, ground); if (p.z > Z - 0.05f) return false; continue; }
            if (G.haveHit && G.lastHit.surf == SF_METAL) { if (T.metal >= 0) return false; T.metal = k; T.hitAt = F(G.lastHit.p); } if (G.haveHit && G.lastHit.surf == SF_GRASS) ground++;
            if (T.metal < 0 && !b.touch) { const double h = atan2(b.v.x, -b.v.z); wag += fabs(remainder(h - head, 2 * PI)); head = h; } else head = atan2(b.v.x, -b.v.z);
            if (p.z < Z - 0.18f) { if (fabsf(p.x) > W_ - 0.05f || p.y > H_ - 0.05f) return false; T.line = k; T.in = p; } if (k - T.struck > 330) return false;
        }
        return false;
    }
    bool score(Shot& T, double wag, int ground) {
        const float W_ = gw(T.lv), H_ = gh(T.lv); const vec3 a = T.from, c = flat(T.in - a), u = norm(c), r = V(-u.z, 0, u.x); T.bow = 0; const int n = (T.metal >= 0 ? T.metal : T.line) - T.struck; for (int i = 0; i < n && i < (int)path.size(); i++) { const float d = dot(path[i] - a, r); if (fabsf(d) > fabsf(T.bow)) T.bow = d; }
        const bool hitBar = T.metal >= 0 && T.hitAt.y > H_ - 0.12f, hitPost = T.metal >= 0 && !hitBar; if (T.want == POST ? !hitPost : T.want == BAR ? !hitBar : T.metal >= 0) return false;
        T.score = 0.5f * fabsf(T.in.x) / W_ + 0.5f * T.in.y / H_ - 0.35f * ground + T.v * 0.008f; if (T.want == CURL) T.score += fabsf(T.bow) * 0.8f; if (T.want == SWERVE) T.score += (float)wag * 4 + fabsf(T.bow) - T.rpm * 0.01f; if (T.kind >= VOLLEY) T.score += tmin(T.from.y, 0.9f); return true;
    }
    bool search(Shot& T, u32& s) {
        Shot best = T; best.score = -1e9f; int goals = 0, n = 0; const int most = T.want >= POST ? 4000 : T.want == SWERVE ? 1500 : 400, enough = T.want >= POST ? 5 : T.want == SWERVE ? 150 : 40; const DWORD t0 = GetTickCount(); for (; n < most && goals < enough && GetTickCount() - t0 < 40000; n++) { Shot t = T; t.yaw = (rnd01(s) - 0.5f) * (T.want >= POST ? 0.10f : 0.12f); t.dy = (rnd01(s) - 0.5f) * 0.3f; t.vy = (rnd01(s) - 0.5f) * 2; t.luck = rnd32(s) | 1; if (attempt(t)) { goals++; if (t.score > best.score) best = t; } }
        if (!goals) { LOG("goals: %s: none of %d went in as wanted", T.name, n); g_bad++; return false; } T = best; Shot again_ = T; const bool same = attempt(again_) && again_.line == T.line && again_.metal == T.metal; check("goals: played again it is the same shot", same, 1, 1, "");
        LOG("  %s: %d of %d were what I want, %.1f s. From %.1f m at %.0f km/h, %.0f rpm, struck %.2f m up, bows %.2f m, in at %.2f %.2f%s, ticks %d %d %d", T.name, goals, n, (GetTickCount() - t0) / 1000.0, len(flat(T.in - T.from)), T.v * 3.6f, T.rpm, T.from.y, T.bow, T.in.x, T.in.y, T.metal < 0 ? "" : T.want == BAR ? " off the bar" : " off the post", T.struck, T.metal, T.line); return same;
    }
    void eye(vec3 at_, vec3 e, float fov) { f.ui.clear(); f.cam = e; f.f = norm(at_ - e); f.r = norm(cross(f.f, V(0, 1, 0))); f.u = cross(f.r, f.f); f.lens.on = false; f.ty = tanf(fov * PI / 360); f.tx = f.ty * R.W / R.H; }
    void show(const Shot& T, int cam, float al) {
        if (G.newWorld) showLevel(R, G); G.render(f, al, R.uiW, R.uiH); const vec3 b = mix(F(G.prev[0].p), F(G.W.balls[0].p), al), to = norm(flat(T.in - T.from)), rt = V(-to.z, 0, to.x);
        if (cam == BEHIND) { eye(T.from + to * 12.0f + V(0, 0.9f - T.from.y, 0), T.from - to * 4.6f + V(0, 1.9f - T.from.y, 0), 46); const vec3 ax[3] = { V(1, 0, 0), V(0, 1, 0), V(0, 0, 1) }; for (size_t i = 0; i + 2 < path.size(); i += 3) { const float d = tmax(0.012f, len(path[i] - f.cam) * 0.0016f); box(f.dyn, path[i], ax, V(d, d, d), V(1, 0.85f, 0.25f), M_UNLIT); } }
        if (cam == NETCAM) eye(mix(T.from, b, 0.35f) + V(0, 0.5f, 0), V(T.in.x * 0.35f, 1.25f, gz(T.lv) - 3.6f), 48);
        if (cam == CLOSE_) { const float s = T.hitAt.x > 0 ? -1.0f : 1.0f; if (T.want == BAR) eye(T.hitAt + V(0, -0.25f, 0), T.hitAt + V(s * 1.7f, -0.75f, 2.7f), 50); else eye(T.hitAt + V(s * 0.25f, 0, 0), T.hitAt + V(s * 1.5f, 0.35f, 2.8f), 50); }
        if (cam == SIDE) eye(T.from - to * 0.1f + V(0, 0.45f - T.from.y, 0), T.from + rt * 2.7f - to * 0.6f + V(0, 0.75f - T.from.y, 0), 50);
        Ui o; o.v = &f.ui; o.W = R.uiW; o.H = R.uiH; char s[128]; if (G.strikes > s0) snprintf(s, sizeof s, "%s   %.0f km/h", T.name, T.v * 3.6f); else snprintf(s, sizeof s, "%s", T.name); const float w = (float)Ui::width(s), x = floorf((R.uiW - w) / 2); o.rect(x - 6, 9, w + 12, 19, C(0.05f, 0.06f, 0.08f, 0.72f)); o.text(x, 14, s, C(0.96f, 0.96f, 0.93f)); if (cam) o.text(10, 14, "REPLAY", C(1, 0.82f, 0.30f));
        strcpy(R.shotPath, "*"); R.draw(f);
    }
    template<class S> void cut(const Shot& T, int a, int b, int cam, S speed) { roll(tmax(a, 0), b, [&] { start(T); }, [&](int k) { play(T, k); }, [&](float al, float) { show(T, cam, al); }, speed); }
    // one shot from 40 m: at a full sprint, out of the air, curled in off the post under the bar. Found by playing it over and over with other sticks
    bool probe(Shot& T, vec3& at_) {      // where it gets to the goal, whether it goes in or not. False: it bounced first, or never gets there
        start(T); T.struck = -1; const float Z = gz(T.lv); for (int k = 0; k < 760; k++) { play(T, k); const Ball& b = G.ball(); if (T.struck < 0) { if (G.strikes == s0) { if (k > 330 || G.misses || (k > 2 && b.touch)) return false; continue; } T.struck = k; T.from = F(b.p); T.v = (float)len(b.v); continue; } if (b.p.z < Z + 0.2) { at_ = F(b.p); return true; } if (k - T.struck > 330) return false; }
        return false;
    }
    void topBin() {
        Shot t = { "SPRINTING VOLLEY FROM 40 M", 0, 11.5f, 10.4f, -27.4f, SPRINTVOLLEY, 0.60f, -0.45f, 0, 0, POST, CLOSE_ }; u32 s = 407; vec3 p; float best = 9; int n = 0; const float Z = gz(0); std::vector<Shot> some; A.silent(0.85f);
        for (int i = 0; i < 3000; i++) { Shot q = t; q.vs = 13 + rnd01(s) * 9; q.vy = 6 + rnd01(s) * 7; G.misses = 0; if (!probe(q, p) && q.struck < 0) continue; n++; const float e = fabsf(q.from.y - 0.65f); if (e < 0.25f) some.push_back(q); if (e < best) { best = e; t.vs = q.vs; t.vy = q.vy; t.from = q.from; t.struck = q.struck; } }
        LOG("top bin: %d of 3000 long balls can be volleyed at a sprint, the best at %.2f m up: %.1f m/s, %.1f up, struck at tick %d", n, t.from.y, t.vs, t.vy, t.struck); if (best > 0.3f) { g_bad++; return; } LOG("  struck at %.2f %.2f", t.from.x, t.from.z);
        Shot top = t; top.score = -1e9f; int in = 0, tries = 0; const DWORD t0 = GetTickCount(); while (in < 25 && GetTickCount() - t0 < 60000) {
            const Shot& ball_ = some[rnd32(s) % some.size()]; Shot q = t; q.vs = ball_.vs; q.vy = ball_.vy; q.luck = rnd32(s) | 1; q.ax = 0.50f + rnd01(s) * 0.25f; const float tx_ = -(gw(0) - 0.02f - rnd01(s) * 0.14f), ty = 1.95f + rnd01(s) * 0.25f; bool near_ = false; for (int i = 0; i < 9; i++) { G.misses = 0; tries++; const bool ok_ = probe(q, p); if (!ok_) break; const float ex = tx_ - p.x, ey = ty - p.y; if (fabsf(ex) < 0.06f && fabsf(ey) < 0.2f) { near_ = true; break; } q.yaw += clampf(ex / 42, -0.15f, 0.15f); q.dy = clampf(q.dy - clampf(ey * 0.05f, -0.2f, 0.2f), -0.55f, 0.6f); } if (!near_) continue;
            for (int i = 0; i < 8; i++) { Shot c = q; c.yaw += (rnd01(s) - 0.5f) * 0.006f; tries++; if (!attempt(c) || c.hitAt.y < 1.75f || c.in.y < 1.4f || c.from.y < 0.5f || fabsf(len(flat(c.hitAt - c.from)) - 40.5f) > 1.0f) continue; in++; c.score = tmin(fabsf(c.bow), 3.0f) + c.hitAt.y; if (c.score > top.score) top = c; } }
        if (!in) { LOG("top bin: not one of %d", tries); g_bad++; return; } Shot again_ = top; const bool same = attempt(again_) && again_.line == top.line && again_.metal == top.metal; check("played again it is the same shot", same, 1, 1, "");
        LOG("top bin: %d of %d tries. From %.1f m at %.0f km/h, %.0f rpm, struck %.2f m up, bows %.2f m, hits the post %.2f m up, in at %.2f %.2f, ticks %d %d %d", in, tries, len(flat(top.hitAt - top.from)),top.v * 3.6f, top.rpm, top.from.y, top.bow, top.hitAt.y, top.in.x, top.in.y, top.struck, top.metal, top.line);
        std::wstring path_; { std::string q = std::string(dir) + "test_results\\topbin.mp4"; wchar_t w[MAX_PATH]; MultiByteToWideChar(CP_ACP, 0, q.c_str(), -1, w, MAX_PATH); path_ = w; } if (!mp.open(path_.c_str(), R.W, R.H, 30, 4500000)) return; const Shot& k = top;
        cut(k, 0, k.line + 110, NONE_, [](int) { return 1.0f; });
        for (int v : { 2, 0 }) roll(k.struck - 60, k.struck + 60, [&] { start(k); }, [&](int i) { play(k, i); }, [&](float al, float) { beside(k, al, v); }, [&](int i) { return i < k.struck - 26 ? 0.6f : i < k.struck + 36 ? 0.2f : 0.5f; });
        cut(k, k.struck - 80, k.line + 40, BEHIND, [](int) { return 0.6f; });
        cut(k, k.metal - 60, k.line + 60, CLOSE_, [&](int i) { return i < k.metal - 10 ? 0.5f : i < k.line + 16 ? 0.13f : 0.4f; });
        mp.close(); mp.look(path_.c_str(), R, dir);
    }
    // the boots with the ball at them: jogging, sprinting, turning, close control. Each once through the player's eyes, then from beside at a third of the speed
    void dribbles() {
        struct Run { const char* name; int len_; }; static const Run M[4] = { { "DRIBBLING, JOG", 420 }, { "DRIBBLING, SPRINT", 420 }, { "TURNS", 480 }, { "CLOSE CONTROL", 420 } }; A.silent(0.85f); looks = true; int m = 0; float way = 0;
        auto begin_ = [&] { Shot T = { M[m].name, 0, m == 1 ? -10.0f : -4.0f, 14, 0, JOG, 0, 0, 0, 0, CLEAN, NONE_ }; start(T); G.K.wild = 0; way = G.yaw; };
        auto play_ = [&](int k) { Pad p; p.on = true; const float s = k / 120.0f; if (k > 10) { if (m < 2) { p.ly = 1; p.lb = m == 1; p.lx = 0.12f * sinf(s * 1.5f); } else if (m == 2) { const int q = k / 75 % 4; p.ly = q == 1 || q == 3 ? 0.25f : 1.0f; p.lx = q == 1 ? 0.95f : q == 3 ? -0.95f : 0; } else { p.lt = 1; p.ly = 0.8f; p.lx = 0.3f * sinf(s * 2); p.rx = sinf(s * 4.2f); p.ry = 0.5f * sinf(s * 2.9f); } } G.haveHit = false; G.tick(1 / 120.0f, p); G.label = 0; way += wrapAngle(G.yaw - way) * 0.04f; };
        auto view = [&](float al, int v) { if (G.newWorld) showLevel(R, G); G.render(f, al, R.uiW, R.uiH); if (v) { const vec3 P = mix(G.ppos, G.pos, al), d = V(sinf(way), 0, -cosf(way)), r = V(-d.z, 0, d.x); f.ui.clear(); eye(P + d * 0.25f + V(0, 0.30f, 0), P + d * 0.35f + r * 2.3f + V(0, 0.55f, 0), 42); } Ui o; o.v = &f.ui; o.W = R.uiW; o.H = R.uiH; const float w = (float)Ui::width(M[m].name), x = floorf((R.uiW - w) / 2); o.rect(x - 6, 9, w + 12, 19, C(0.05f, 0.06f, 0.08f, 0.72f)); o.text(x, 14, M[m].name, C(0.96f, 0.96f, 0.93f)); strcpy(R.shotPath, "*"); R.draw(f); };
        for (m = 0; m < 4; m++) {      // sheets of pictures of it, 3 ticks apart
            const int tw = R.W / 4, th = R.H / 3; std::vector<u8> all(R.W * R.H * 4, 255); begin_(); int k = 0; for (; k < 220; k++) play_(k); for (int g = 0; g < 200 && !(G.sw.kind == Game::PUSH && G.sw.t < 0.01f); g++) play_(k++); for (int n = 0; n < 12; n++) { view(1, 1); const int z = 3; for (int y = 0; y < th; y++) for (int x = 0; x < tw; x++) { int c[3] = {}; for (int j = 0; j < z * z; j++) for (int q = 0; q < 3; q++) { const int sx = tmin(R.W - 1, R.W / 2 - tw * z / 2 + x * z + j % z), sy = tmin(R.H - 1, y * z + j / z); c[q] += R.readback.p[(sy * R.W + sx) * 4 + q]; } for (int q = 0; q < 3; q++) all[((n / 4 * th + y) * R.W + n % 4 * tw + x) * 4 + q] = (u8)(x < 2 || y < 2 ? 0 : c[q] / (z * z)); } for (int j = 0; j < 4; j++) play_(k++); }
            memcpy(R.readback.p, all.data(), all.size()); char p[MAX_PATH]; snprintf(p, MAX_PATH, "%stest_results\\d%d_dribble.png", dir, m); R.writePng(p); }
        std::wstring path_; { std::string q = std::string(dir) + "test_results\\dribbling.mp4"; wchar_t w[MAX_PATH]; MultiByteToWideChar(CP_ACP, 0, q.c_str(), -1, w, MAX_PATH); path_ = w; } if (!mp.open(path_.c_str(), R.W, R.H, 30, 3500000)) return;
        for (m = 0; m < 4; m++) { roll(20, M[m].len_, begin_, play_, [&](float al, float) { view(al, 0); }, [](int) { return 1.0f; }); roll(150, 330, begin_, play_, [&](float al, float) { view(al, 1); }, [](int) { return 0.33f; }); } mp.close(); mp.look(path_.c_str(), R, dir);
    }
    // the boots in different strikes, from the side and from the player's eyes: sheets of 12 pictures each, then a film
    void beside(const Shot& T, float al, int view) {      // view 0: from the side, 1: the player's eyes, 2: from behind
        if (G.newWorld) showLevel(R, G); G.render(f, al, R.uiW, R.uiH); if (view == 2) { const vec3 P = mix(G.ppos, G.pos, al), d = norm(V(T.tx - T.x, 0, gz(T.lv) - T.z)); eye(P + d * 0.4f + V(0, 0.42f, 0), P - d * 2.3f + V(0, 0.80f, 0), 38); }
        if (view == 0) { const vec3 P = mix(G.ppos, G.pos, al), d = norm(V(T.tx - T.x, 0, gz(T.lv) - T.z)), r = V(-d.z, 0, d.x); eye(P + d * 0.18f + V(0, 0.46f, 0), P + d * 0.02f + r * 2.3f + V(0, 0.62f, 0), 38); }
        Ui o; o.v = &f.ui; o.W = R.uiW; o.H = R.uiH; const float w = (float)Ui::width(T.name), x = floorf((R.uiW - w) / 2); o.rect(x - 6, 9, w + 12, 19, C(0.05f, 0.06f, 0.08f, 0.72f)); o.text(x, 14, T.name, C(0.96f, 0.96f, 0.93f)); strcpy(R.shotPath, "*"); R.draw(f);
    }
    void sheet(const Shot& T, const char* file, int own) {
        const int tw = R.W / 4, th = R.H / 3; std::vector<u8> all(R.W * R.H * 4, 255), shot(R.W * R.H * 4); start(T); int k = 0; static const int AT[12] = { -26, -20, -14, -10, -5, 0, 3, 8, 15, 25, 38, 56 };
        for (int n = 0; n < 12; n++) { for (; k <= T.struck + AT[n]; k++) play(T, k); beside(T, 1, own); memcpy(shot.data(), R.readback.p, shot.size()); for (int y = 0; y < th; y++) for (int x = 0; x < tw; x++) { int c[3] = {}; const int z = 3, x0 = R.W / 2 - tw * z / 2, y0 = 0; for (int j = 0; j < z * z; j++) for (int q = 0; q < 3; q++) c[q] += shot[((y0 + y * z + j / z) * R.W + x0 + x * z + j % z) * 4 + q]; for (int q = 0; q < 3; q++) all[((n / 4 * th + y) * R.W + n % 4 * tw + x) * 4 + q] = (u8)(x < 2 || y < 2 ? 0 : c[q] / (z * z)); } }
        memcpy(R.readback.p, all.data(), all.size()); char p[MAX_PATH]; snprintf(p, MAX_PATH, "%stest_results\\%s.png", dir, file); R.writePng(p);
    }
    void swings(bool back) {      // back: all of it from behind the player
        Shot t[] = {
            { "STANDING, SOFT PASS", 0, -4, -14, 0, STAND, 0.35f, 0, 0, 12, CLEAN, NONE_ }, { "STANDING, FULL POWER", 0, -4, -14, 0, STAND, 0.30f, -0.1f, 0, 102, CLEAN, NONE_ },
            { "JOGGING, FULL POWER", 0, -4, -4, 0, JOG, 0.30f, -0.1f, 60, 102, CLEAN, NONE_ }, { "SPRINTING, FULL POWER", 0, -4, 6, 0, SPRINT, 0.30f, -0.1f, 70, 102, CLEAN, NONE_ },
            { "INSIDE OF THE FOOT, CURLED", 0, 4, -14, 0, STAND, 0.75f, -0.35f, 0, 95, CURL, NONE_ }, { "OUTSIDE OF THE BOOT", 0, 4, -14, 0, STAND, -0.80f, -0.25f, 0, 95, CURL, NONE_ },
            { "DEAD CENTER, TIP OF THE BOOT", 0, 4, -14, 0, STAND, 0, 0.05f, 0, 102, SWERVE, NONE_ }, { "LOW ON THE BALL", 0, 0, -14, 0, STAND, 0.25f, -0.85f, 0, 85, CLEAN, NONE_ },
            { "HIGH ON THE BALL", 0, 0, -14, 0, STAND, 0.25f, 0.80f, 0, 85, CLEAN, NONE_ }, { "VOLLEY", 0, 1, -28, -2.0f, VOLLEY, 0.2f, -0.1f, 0, 0, CLEAN, NONE_ } };
        A.silent(0.85f); looks = true; std::vector<Shot> good; int n = 0; for (Shot& k : t) { k.luck = (n + 3) * 2654435769u; start(k); for (int i = 0; i < 480 && G.strikes == s0; i++) { play(k, i); k.struck = i; } if (G.strikes == s0) { LOG("swings: %s: not struck", k.name); g_bad++; continue; } LOG("  %s: struck at tick %d, %.0f km/h, spot %.2f %.2f, power %.2f", k.name, k.struck, len(G.ball().v) * 3.6, G.blow.x, G.blow.y, G.blow.pw); char s[64]; snprintf(s, 64, back ? "w%d_back" : "w%d_side", n); sheet(k, s, back ? 2 : 0); if (!back) { snprintf(s, 64, "w%d_eyes", n); sheet(k, s, 1); } n++; good.push_back(k); }
        std::wstring path_; { std::string q = std::string(dir) + (back ? "test_results\\swings_back.mp4" : "test_results\\swings.mp4"); wchar_t w[MAX_PATH]; MultiByteToWideChar(CP_ACP, 0, q.c_str(), -1, w, MAX_PATH); path_ = w; } if (!mp.open(path_.c_str(), R.W, R.H, 30, 3000000)) return;
        for (const Shot& k : good) { roll(tmax(0, k.struck - 60), k.struck + 90, [&] { start(k); }, [&](int i) { play(k, i); }, [&](float al, float) { beside(k, al, back ? 2 : 1); }, [](int) { return 1.0f; }); roll(k.struck - 32, k.struck + 72, [&] { start(k); }, [&](int i) { play(k, i); }, [&](float al, float) { beside(k, al, back ? 2 : 0); }, [&](int i) { return i < k.struck - 22 ? 0.5f : i < k.struck + 40 ? 0.2f : 0.5f; }); }
        mp.close(); mp.look(path_.c_str(), R, dir);
    }
    void reel() {
        Shot t[] = {
            { "STANDING, CURLED WITH THE INSIDE", 0, -6, -23, 2.7f, STAND, 0.53f, -0.53f, 0, 95, CURL, BEHIND },
            { "STANDING, DEAD CENTER", 0, 3, -20, -1.5f, STAND, 0, 0, 0, 102, SWERVE, BEHIND },
            { "JOGGING, LOW ON THE BALL", 0, 5, -15, -2.4f, JOG, 0.1f, -0.35f, 60, 75, CLEAN, NONE_ },
            { "SPRINTING, NOT AIMED", 0, -4, -9, 1.8f, SPRINT, 0, 0, 60, 80, CLEAN, NETCAM },
            { "VOLLEY, STANDING", 0, 1, -28, -2.0f, VOLLEY, 0, -0.1f, 0, 0, CLEAN, SIDE },
            { "VOLLEY ON THE RUN, CURLED", 0, -5, -21, 2.2f, RUNVOLLEY, 0.5f, -0.3f, 0, 0, CURL, BEHIND },
            { "SPRINTING, CURLED", 0, -9, -9, 2.6f, SPRINT, 0.55f, -0.45f, 60, 85, CURL, BEHIND },
            { "OUTSIDE OF THE BOOT", 0, 7, -25, -2.2f, STAND, -0.75f, -0.35f, 0, 95, CURL, BEHIND },
            { "SPRINTING, NEAR THE CENTER", 0, 2, -6, 0.5f, SPRINT, 0, 0.2f, 60, 90, SWERVE, BEHIND },
            { "PARK, CURLED ON THE RUN", 1, -4, 6, 0.6f, JOG, 0.55f, -0.40f, 50, 50, CURL, BEHIND },
            { "OFF THE POST AND IN", 0, -4, -24, 3.5f, STAND, 0.45f, -0.45f, 0, 95, POST, CLOSE_ },
            { "RUNNING, OFF THE BAR AND IN", 0, 3, -15, -0.8f, JOG, 0, -0.45f, 60, 90, BAR, CLOSE_ },
            { "VOLLEY, OFF THE POST AND IN", 0, 2, -28, -3.5f, VOLLEY, 0, -0.15f, 0, 0, POST, CLOSE_ } };
        A.silent(0.85f); u32 s = 1984; std::vector<Shot> good; for (Shot& k : t) if (search(k, s)) good.push_back(k); if (good.empty()) return;
        std::wstring path_; { std::string q = std::string(dir) + "test_results\\goals.mp4"; wchar_t w[MAX_PATH]; MultiByteToWideChar(CP_ACP, 0, q.c_str(), -1, w, MAX_PATH); path_ = w; } if (!mp.open(path_.c_str(), R.W, R.H, 30, 2100000)) return;
        for (const Shot& k : good) {
            cut(k, k.struck - (k.kind == STAND ? 80 : k.kind < VOLLEY ? 150 : 130), k.line + 65, NONE_, [](int) { return 1.0f; });
            const auto slow = [](int at_, int a, int b, float s_) { return [=](int q) { return q < at_ - a ? 0.6f : q < at_ + b ? s_ : 0.6f; }; };
            if (k.cam == BEHIND) cut(k, k.struck - 14, k.line + 24, BEHIND, [](int) { return 0.5f; }); if (k.cam == NETCAM) cut(k, k.struck - 14, k.line + 34, NETCAM, slow(k.line, 14, 24, 0.22f));
            if (k.cam == SIDE) cut(k, k.struck - 40, k.struck + 24, SIDE, slow(k.struck, 16, 10, 0.16f)); if (k.cam == CLOSE_) cut(k, k.metal - 34, k.line + 40, CLOSE_, slow(k.metal, 8, 14, 0.13f));
        }
        mp.close(); mp.look(path_.c_str(), R, dir);
    }
};
