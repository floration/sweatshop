// app.h - you: keys to wishes, the camera, the deployment map, the marks on the glass, the menus.
#pragma once
#include "scene.h"
#include "ui.h"

struct Keys {
    bool down[256] = {}, hit[256] = {}, mb[3] = {}, mbHit[3] = {};
    float mx = 0, my = 0, cx = 0, cy = 0;
    int wheel = 0;
    void next() { memset(hit, 0, sizeof hit), memset(mbHit, 0, sizeof mbHit), mx = my = 0, wheel = 0; }
};
struct Cfg {
    int volume = 80, music = 50, sens = 100, fov = 90, invert = 0, fullscreen = 0, vsync = 1, crew = 1, credits = 0, ups = 0, size = 4;
    int xp = 0, parts = 0, sight = 0, barrel = 0, best = 0, minutes = 0, taught = 0; // parts: which are bought. taught: how far the first lessons got
    int all[8] = {}, todo[3] = {}, prim[JOBS] = {};                                  // all: as Game::tally, but for ever. todo: kind, need and have in one number
};
enum { PG_TITLE, PG_PLAY, PG_SETTINGS, PG_UPGRADES, PG_RECORD };
static const int PERS[5] = { 100, 500, 1000, 2000, 3000 }; // fighters in every crew

struct App {
    Cfg cfg;
    World* w = 0;
    models::Builder* mb = 0;
    Renderer* R = 0;
    Game g;
    FrameDesc f;
    Letters letters;
    Pen u;
    Hold1 held;
    std::vector<u32> base, map; // the bare map, and the one with the crews' colors
    int owners[SITES], page = PG_TITLE, from = PG_TITLE, job = J_MEDIC, pick = -1, ride = -1, lives = 0, seen[8] = {};
    float played = 0;
    bool quit = false, save = false, cfgDirty = false, paused = false, mapOpen = false, watch = true, newMap = true, mapSent = false, playing = false, tapFire = false, tapJump = false, hush = false;
    double cost[3] = {}; // milliseconds spent on the war, on posing it and on the interface: for the speed test
    int ticks = 0;
    float time = 0, acc = 0, yaw = 0, pitch = 0, fovNow = 90, camD = 0, warm = 0, lowT = 0;
    Ctl my;

    // ---- getting ready
    void init(Renderer* r, World* world, models::Builder* m) {
        R = r, w = world, mb = m;
        Land l;
        const int N = World::HN, V1 = N + 1;
        l.v.resize((size_t)V1 * V1);
        auto q = [](float x) { return (u8)(sqrtf(clampf(x, 0, 1)) * 255 + .5f); };
        for (int j = 0; j <= N; j++)
            for (int i = 0; i <= N; i++) {
                size_t k = (size_t)j * V1 + i;
                float y = w->h[k], wet = smooth(World::WATER + 1.3f, World::WATER + .2f, y);
                auto H = [&](int a, int b) { return w->h[(size_t)tmin(N, tmax(0, b)) * V1 + tmin(N, tmax(0, a))]; };
                vec3 n = norm(V(H(i - 1, j) - H(i + 1, j), 2 * World::CELL, H(i, j - 1) - H(i, j + 1))), c = w->color[k];
                l.v[k] = { { i * World::CELL - World::HALF, y, j * World::CELL - World::HALF }, { (int8_t)(n.x * 127), (int8_t)(n.y * 127), (int8_t)(n.z * 127), 0 }, { q(c.x), q(c.y), q(c.z), (u8)(wet * 255) } };
            }
        const int C = 32;
        for (int cj = 0; cj < N / C; cj++)
            for (int ci = 0; ci < N / C; ci++) {
                Chunk k;
                k.first = (u32)l.ix.size();
                float lo = 1e9f, hi = -1e9f;
                for (int j = cj * C; j < cj * C + C; j++)
                    for (int i = ci * C; i < ci * C + C; i++) {
                        u32 a = j * V1 + i, b = a + 1, c = a + V1, d = c + 1; // folded from a to d, as World::heightAt has it
                        u32 t[6] = { a, b, d, a, d, c };
                        l.ix.insert(l.ix.end(), t, t + 6);
                        lo = tmin(lo, tmin(w->h[a], w->h[d])), hi = tmax(hi, tmax(w->h[a], w->h[d]));
                    }
                k.count = (u32)l.ix.size() - k.first;
                float half = C * World::CELL / 2;
                k.c = V(ci * C * World::CELL - World::HALF + half, (lo + hi) / 2, cj * C * World::CELL - World::HALF + half);
                k.r = sqrtf(half * half * 2 + (hi - lo) * (hi - lo) / 4) + 12;
                l.chunk.push_back(k);
            }
        l.waterFirst = (u32)l.ix.size();
        std::vector<int> at((size_t)V1 * V1, -1);
        for (int j = 0; j < N; j++)
            for (int i = 0; i < N; i++) {
                u32 a = j * V1 + i, c[4] = { a, a + 1, a + V1, a + V1 + 1 };
                bool wet = false;
                for (u32 k : c) wet = wet || w->h[k] < World::WATER;
                if (!wet || flat(V(l.v[a].p[0], 0, l.v[a].p[2])) < 330) continue; // the middle ran dry
                u32 e[4];
                for (int k = 0; k < 4; k++) {
                    if (at[c[k]] < 0) {
                        at[c[k]] = (int)l.v.size();
                        TV t = l.v[c[k]];
                        t.p[1] = World::WATER, t.c[3] = (u8)(clampf((World::WATER - w->h[c[k]]) / 3, 0, 1) * 255);
                        l.v.push_back(t);
                    }
                    e[k] = at[c[k]];
                }
                u32 t[6] = { e[0], e[1], e[3], e[0], e[3], e[2] };
                l.ix.insert(l.ix.end(), t, t + 6);
            }
        l.waterCount = (u32)l.ix.size() - l.waterFirst;
        Stage::crowd(*m);
        R->setModels(*m);
        m->sheet = std::vector<Sheet>(); // the card has them now
        R->setLand(l);
        letters.load();
        makeMap();
        for (int& o : owners) o = -2;
        f.clear();
    }
    static float mapU(float x) { return (World::HALF - x) / (2 * World::HALF); }
    static float mapV(float z) { return (World::HALF - z) / (2 * World::HALF); }
    void makeMap() {
        const int S = Renderer::MAPW;
        base.resize(S * S), map.resize(S * S);
        for (int y = 0; y < S; y++)
            for (int x = 0; x < S; x++) {
                float wx = World::HALF - (x + .5f) / S * 2 * World::HALF, wz = World::HALF - (y + .5f) / S * 2 * World::HALF;
                float h = w->heightAt(wx, wz);
                vec3 n = w->normalAt(wx, wz), c = w->color[(size_t)tmin(World::HN, (int)((wz + World::HALF) / World::CELL)) * (World::HN + 1) + tmin(World::HN, (int)((wx + World::HALF) / World::CELL))];
                c = mix(c, V(.42f, .28f, .21f), smooth(.12f, .3f, 1 - n.y));
                float li = clampf(.55f + .75f * dot(n, norm(V(.55f, .6f, .55f))) - .25f, .25f, 1.25f);
                c = c * li;
                if (h < World::WATER && flat(V(wx, 0, wz)) > 330) c = V(.12f, .42f, .44f);
                float k = fabsf(h / 14 - floorf(h / 14 + .5f)) * 14 / tmax(1 - n.y, .02f);
                if (k < 22) c = c * .86f;
                auto q = [](float v) { return (u32)(sqrtf(clampf(v, 0, 1)) * 235); };
                base[(size_t)y * S + x] = q(c.x) | q(c.y) << 8 | q(c.z) << 16 | 0xff000000u;
            }
    }
    void tintMap() { // wash each stronghold's ground in its crew's color
        bool same = true;
        for (int i = 0; i < SITES; i++) same = same && owners[i] == g.hold[i].owner;
        if (same && !newMap) {
            if (!mapSent) f.map = map.data(); // the last picture that carried it was never drawn
            return;
        }
        newMap = mapSent = false;
        for (int i = 0; i < SITES; i++) owners[i] = g.hold[i].owner;
        const int S = Renderer::MAPW;
        for (int y = 0; y < S; y++)
            for (int x = 0; x < S; x++) {
                float wx = World::HALF - (x + .5f) / S * 2 * World::HALF, wz = World::HALF - (y + .5f) / S * 2 * World::HALF, a = 1e9f, b = 1e9f;
                int at = 0, at2 = 0;
                for (int i = 0; i < SITES; i++) {
                    float d = flat(V(wx, 0, wz) - w->site[i].p) + (World::vn(wx / 90, wz / 90, 3) - .5f) * 40;
                    if (d < a) b = a, at2 = at, a = d, at = i;
                    else if (d < b) b = d, at2 = i;
                }
                u32 c = base[(size_t)y * S + x];
                vec3 k = V((c & 255) / 255.0f, (c >> 8 & 255) / 255.0f, (c >> 16 & 255) / 255.0f);
                float out = smooth(1330, 1400, sqrtf(wx * wx + wz * wz));
                int own = owners[at];
                if (own >= 0) k = mix(k, V(k.y, k.y, k.y) * .25f + CREWCOL[own] * (.25f + .55f * k.y), .62f * (1 - out));
                if (b - a < 13 && owners[at2] != own) k = mix(k, V(1, .97f, .9f), .7f * (1 - out));
                k = mix(k, k * .45f, out);
                auto q = [](float v) { return (u32)(clampf(v, 0, 1) * 255); };
                map[(size_t)y * S + x] = q(k.x) | q(k.y) << 8 | q(k.z) << 16 | 0xff000000u;
            }
        f.map = map.data();
    }
    void title() {
        page = PG_TITLE, paused = mapOpen = playing = false, watch = true;
        g.quiet = false;
        g.start(*w, 777, PERS[cfg.size], -1);
        newMap = true;
    }
    void play(int crew) {
        cfg.crew = crew, save = true;
        g.start(*w, (u32)(time * 1000) * 2654435761u + 17, PERS[cfg.size], crew);
        for (int i = 0; i < UPS; i++) g.ups[i] = cfg.ups >> i & 1;
        g.credits = 0, g.xp = cfg.xp, g.sight = cfg.sight, g.barrel = cfg.barrel;
        for (int i = 0; i < 3; i++) {
            const int t = cfg.todo[i];
            g.todo[i] = { t / 10000 % O_KINDS, t / 100 % 100, t % 100 };
            if (!g.todo[i].need) g.newOrder(i);
        }
        for (int& s : seen) s = 0;
        page = PG_PLAY, paused = false, mapOpen = false, playing = true, watch = false, newMap = true, lives = 0;
        pick = -1, ride = -1, yaw = 0, pitch = 0, my = Ctl();
    }
    bool alive() const { return g.me >= 0 && g.f[g.me].alive; }
    bool deploying() const { return page == PG_PLAY && !alive(); }
    bool captured() const { return page == PG_PLAY && !paused && alive() && !mapOpen; }
    void bank() { // everything earned goes into the box at once, so nothing is lost by quitting
        int n = (int)g.credits;
        if (n > 0) cfg.credits += n, g.credits -= n;
        cfg.xp = g.xp, cfg.best = tmax(cfg.best, g.bestStreak);
        for (int i = 0; i < 8; i++) cfg.all[i] += tmax(0, g.tally[i] - seen[i]), seen[i] = g.tally[i];
        for (int i = 0; i < 3; i++) cfg.todo[i] = g.todo[i].kind * 10000 + g.todo[i].need * 100 + g.todo[i].have;
    }

    // ---- your wishes
    void wishes(const Keys& k, float dt) {
        const Fighter& q = g.f[g.me];
        const bool in = q.ride >= 0;
        const int kind = in ? g.m[q.ride].kind : -1;
        const float zoom = tanf(fovNow * PI / 360) / tanf(cfg.fov * PI / 360), s = .0021f * cfg.sens / 100 * zoom;
        yaw = wrapAngle(yaw - k.mx * s), pitch = clampf(pitch - k.my * s * (cfg.invert ? -1 : 1), kind == C_SHIP ? -1.25f : -1.5f, kind == C_SHIP ? 1.15f : 1.5f);
        if (in && kind != C_SHIP) pitch = clampf(pitch, -.6f, .85f);
        float e = 1 - expf(-dt * 24); // what the shots did to your aim
        pitch = clampf(pitch + g.kickP * e, -1.5f, 1.5f), yaw += g.kickY * e, g.kickP *= 1 - e, g.kickY *= 1 - e;
        my.fwd = (float)k.down['W'] - (float)k.down['S'], my.side = (float)k.down['D'] - (float)k.down['A'];
        my.up = (float)k.down[VK_SPACE] - (float)(k.down[VK_CONTROL] || k.down['C']);
        my.yaw = yaw, my.pitch = pitch, my.aim = k.mb[1] && !in, my.alt = k.mb[1] && in;
        if (!k.mb[0]) hush = false; // the click that sent you here is not a shot
        tapFire = tapFire || (k.mbHit[0] && !hush), tapJump = tapJump || k.hit[VK_SPACE]; // a tap shorter than a tick still counts
        my.fire = (k.mb[0] && !hush) || tapFire, my.jump = k.down[VK_SPACE] || tapJump, my.sprint = k.down[VK_SHIFT], my.crouch = k.down[VK_CONTROL] || k.down['C'];
        my.reload = my.reload || k.hit['R'], my.power = my.power || k.hit['F'], my.nade = my.nade || k.hit['G'], my.knife = my.knife || k.hit['V'];
        if (k.hit['Q']) g.point();
        for (int i = 0; i < CALLS; i++)
            if (k.hit['4' + i]) g.call(i);
        for (int i = 0; i < 3; i++)
            if (k.hit['1' + i]) my.slot = i;
        if (k.wheel && !in) {
            int n = g.slots(q);
            my.slot = (q.slot + (k.wheel < 0 ? 1 : n - 1)) % n;
        }
        if (k.hit['E']) {
            if (in) {
                g.leave(g.me);
            } else {
                int m = g.within(g.me);
                if (m >= 0) g.board(g.me, m), yaw = g.m[m].yaw, pitch = 0, camD = 0, g.tell(S_RELOADED, .6f);
            }
        }
    }
    void deploy() {
        Fighter& q = g.f[g.me];
        if (pick < 0 || g.respawn > 0) return;
        vec3 p;
        float y = 0;
        int site = -1;
        if (pick < SITES) {
            if (g.hold[pick].owner != q.crew) return;
            const Site& s = w->site[pick];
            p = s.spawn[(size_t)(g.R() * s.spawn.size()) % s.spawn.size()], y = aimYaw(s.p - p), site = pick;
        } else {
            const Machine& m = g.m[pick - SITES];
            if (!m.alive || !m.parked || m.crew != q.crew) return;
            float a = g.R() * 2 * PI;
            p = m.p + V(sinf(a) * 5, 0, cosf(a) * 5), y = aimYaw(w->site[g.aim_[q.crew][0]].p - p);
            p.y = w->floorAt(p + V(0, 1, 0), .4f);
        }
        int o = -1;
        if (ride >= 0 && site >= 0) {
            float c = g.costOf(ride, q.crew, true);
            if (g.supply < c) { g.tell(S_NO, .6f); return; }
            o = g.buildAt(ride, q.crew, site, p, true);
            if (o < 0) { g.announce(q.crew, "ALL PADS ARE FULL HERE"), g.tell(S_NO, .6f); return; }
            g.supply -= c;
        }
        q.primary = rankOf(g.xp) >= PRIMRANK[job][cfg.prim[job]] ? cfg.prim[job] : 0;
        g.sight = cfg.sight, g.barrel = cfg.barrel;
        g.rise(g.me, p, y, job);
        yaw = y, pitch = 0, camD = 0;
        if (o >= 0) g.board(g.me, o), yaw = g.m[o].yaw;
        ride = -1, lives++, my = Ctl(), my.yaw = yaw, held = Hold1();
    }

    // ---- where you look from
    void camera(float a, float dt) {
        View& v = f.view;
        float want = (float)cfg.fov;
        v.zn = .05f, v.zf = 6000;
        vec3 p, d;
        float roll = 0;
        if (page != PG_PLAY && watch) { // a slow flight around the plug, behind the menus
            float t = time * .035f + .9f;
            p = V(sinf(t) * 150, 0, cosf(t) * 150);
            p.y = tmax(w->heightAt(p.x, p.z) + 22, w->site[0].p.y + 34 + 8 * sinf(time * .05f));
            d = norm(V(0, w->site[0].p.y + 26, 0) - p);
            want = 70;
        } else {
            const Fighter& q = g.f[g.me];
            if (q.alive && q.ride >= 0) {
                const Machine& m = g.m[q.ride];
                static const float BACK[CRAFTS] = { 9.5f, 8, 13, 11 }, UPW[CRAFTS] = { 4.4f, 3.3f, 2.8f, 4.9f };
                vec3 c = mix(m.old, m.p, a) + V(0, UPW[m.kind], 0);
                d = aimDir(yaw, pitch);
                float t = w->cast(c, d * -BACK[m.kind]) * BACK[m.kind] - .4f;
                camD = camD <= 0 ? t : tmin(t, damp(camD, t, 6, dt));
                p = c - d * tmax(.5f, camD);
                p.y = tmax(p.y, w->heightAt(p.x, p.z) + .4f);
                want = my.alt && m.kind != C_SHIP ? want * .7f : want + len(m.v) * .16f;
            } else if (q.alive) {
                p = mix(q.old, q.p, a) + V(0, 1.62f - q.crouch * .55f, 0);
                d = aimDir(yaw, pitch);
                float z = g.zoomOf(q);
                want = lerpf(want, 2 * atanf(tanf(cfg.fov * PI / 360) / z) * 180 / PI, held.aim);
                if (q.c.sprint && q.pace > 6) want += 4;
            } else { // over your own body
                float t = time * .15f;
                p = q.p + V(sinf(t) * 5, 3.6f, cosf(t) * 5);
                p.y = tmax(p.y, w->heightAt(p.x, p.z) + 1);
                d = norm(q.p + V(0, .5f, 0) - p);
                if (!lives) { // not born yet: look at the front you are asked to
                    const Site& s = w->site[g.aim_[q.crew][0]];
                    t = time * .05f, p = s.p + V(sinf(t) * 120, 48, cosf(t) * 120);
                    p.y = tmax(p.y, w->heightAt(p.x, p.z) + 12);
                    d = norm(s.p + V(0, 6, 0) - p);
                }
            }
            if (g.shake > 0) {
                float k = g.shake * g.shake * .05f;
                d = norm(d + V(sinf(time * 61), sinf(time * 73 + 1), sinf(time * 67 + 2)) * k), roll = sinf(time * 53) * k;
            }
        }
        fovNow = damp(fovNow, want, 18, dt);
        v.cam = p, v.f = d;
        v.r = norm(cross(d, V(0, 1, 0))), v.u = cross(v.r, d);
        if (roll != 0) v.r = rotAxis(v.r, d, roll), v.u = cross(v.r, d);
        v.x = v.y = 0, v.w = R->W, v.h = R->H;
        v.tx = tanf(clampf(fovNow, 8, 125) * PI / 360) * tmin(1.0f, 1.0f), v.ty = v.tx * R->H / tmax(1, R->W);
        g.ear = p;
    }
    bool onGlass(vec3 p, float& x, float& y, bool* behind = 0) const {
        vec3 d = p - f.view.cam;
        float z = dot(d, f.view.f);
        if (behind) *behind = z < .1f;
        float q = tmax(fabsf(z), .01f);
        x = (dot(d, f.view.r) / q / f.view.tx * .5f + .5f) * u.W, y = (-dot(d, f.view.u) / q / f.view.ty * .5f + .5f) * u.H;
        return z > .1f && x > 0 && x < u.W && y > 0 && y < u.H;
    }

    // ---- marks
    void siteMark(float x, float y, float s, int i, bool names) { // a stronghold on a map
        const Hold& h = g.hold[i];
        Rgba c = rgba(crewCol(h.owner));
        const int k = w->site[i].kind;
        u.disc(x, y, s * 1.25f, { .03f, .06f, .07f, .85f });
        if (k == K_HOME) u.tri(x - s * .8f, y + s * .6f, x + s * .8f, y + s * .6f, x, y - s * .9f, c);
        else if (k == K_PLUG) u.disc(x, y, s * .95f, c), u.disc(x, y, s * .45f, { .03f, .06f, .07f, 1 });
        else if (k == K_LIGHT) u.rect(x - s * .28f, y - s * .8f, s * .56f, s * 1.6f, c), u.rect(x - s * .7f, y + s * .45f, s * 1.4f, s * .35f, c);
        else if (k == K_WRECK) u.rect(x - s * .75f, y - s * .65f, s * 1.5f, s * .52f, c), u.rect(x - s * .75f, y + s * .13f, s * 1.5f, s * .52f, c); // a depot's two halls
        else u.rect(x - s * .65f, y - s * .65f, s * 1.3f, s * 1.3f, c);
        for (int e = 0; e < CREWS; e++)
            if (h.timer[e] > 0) u.arc(x, y, s * 1.3f, s * .3f, 0, h.timer[e] * 2 * PI, rgba(CREWCOL[e]));
        if (names) u.text(T_SMALL, x, y + s * 1.5f, w->site[i].name, INK, .5f);
    }
    void drawMap(float x, float y, float s, bool big) {
        const int crew = g.me >= 0 ? g.f[g.me].crew : cfg.crew;
        auto X = [&](float wx) { return x + mapU(wx) * s; };
        auto Y = [&](float wz) { return y + mapV(wz) * s; };
        u.quad(x, y, s, s, 0, 0, 1, 1, { 1, 1, 1, .97f }, 3);
        u.frame(x, y, s, s, LINE, 2);
        for (int i = 0; i < SITES; i++)
            for (int k : w->site[i].link)
                if (k > i) {
                    int a = g.hold[i].owner, b = g.hold[k].owner;
                    Rgba c = a == b && a >= 0 ? rgba(CREWCOL[a], .9f) : Rgba{ 1, .97f, .9f, .55f };
                    u.line(X(w->site[i].p.x), Y(w->site[i].p.z), X(w->site[k].p.x), Y(w->site[k].p.z), a == b ? 3.0f : 2.0f, c);
                }
        const float dot_ = g.per > 400 ? 2.0f : 3.0f;
        for (const Fighter& q : g.f)
            if (q.alive && q.ride < 0 && (q.crew == crew || q.loud > 0)) u.rect(X(q.p.x) - dot_ / 2, Y(q.p.z) - dot_ / 2, dot_, dot_, rgba(CREWCOL[q.crew], q.crew == crew ? .8f : 1));
        for (size_t i = 0; i < g.m.size(); i++) {
            const Machine& m = g.m[i];
            if (!m.alive || m.crew != crew) continue;
            float px = X(m.p.x), py = Y(m.p.z);
            u.rect(px - 4, py - 4, 8, 8, { .03f, .05f, .06f, 1 }), u.rect(px - 3, py - 3, 6, 6, rgba(CREWCOL[crew]));
            if (big && m.kind == C_APC && m.parked) {
                bool sel = pick == (int)i + SITES, hot = u.in(px - 13, py - 13, 26, 26);
                u.over = u.over || hot;
                u.disc(px, py, 11, sel ? GOLD : hot ? INK : rgba(CREWCOL[crew])), u.arc(px, py, 3, 3, .8f, 6.6f, { .03f, .05f, .06f, 1 });
                if (hot && u.click) pick = (int)i + SITES, u.click = false, u.heard = true;
            }
        }
        for (int i = 0; i < SITES; i++) {
            float px = X(w->site[i].p.x), py = Y(w->site[i].p.z), r = big ? 15.0f : 9.0f;
            bool hot = big && u.in(px - 24, py - 24, 48, 48), own = g.hold[i].owner == crew;
            if (g.aim_[crew][0] == i) u.ring(px, py, r * 2.3f + 3 * sinf(time * 4), GOLD);
            if (big && pick == i) u.ring(px, py, r * 1.9f, INK);
            siteMark(px, py, hot && own ? r * 1.2f : r, i, big);
            u.over = u.over || (hot && own);
            if (hot && u.click) {
                u.click = false;
                if (own) pick = i, u.heard = true;
                else g.tell(S_NO, .5f);
            }
        }
        if (g.me >= 0 && alive()) {
            const Fighter& q = g.f[g.me];
            float px = X(q.p.x), py = Y(q.p.z), a = -yaw, c = cosf(a), n = sinf(a), k = big ? 13.0f : 10.0f;
            auto P = [&](float qx, float qy, float& ox, float& oy) { ox = px + (qx * c - qy * n) * k, oy = py + (qx * n + qy * c) * k; };
            float A[8];
            P(0, -1.2f, A[0], A[1]), P(.8f, .9f, A[2], A[3]), P(0, .45f, A[4], A[5]), P(-.8f, .9f, A[6], A[7]);
            u.tri(A[0], A[1], A[2], A[3], A[4], A[5], INK), u.tri(A[0], A[1], A[4], A[5], A[6], A[7], INK);
        }
    }
    void deployScreen() {
        Fighter& q = g.f[g.me];
        const float S = 900, x = 60, y = 110, rx = x + S + 50, rw = tmin(700.0f, u.W - rx - 50);
        u.rect(0, 0, u.W, u.H, { .02f, .05f, .06f, .55f });
        u.text(T_TITLE, x, 34, "CHOOSE WHERE TO DEPLOY", INK);
        if (pick < 0 || (pick < SITES ? g.hold[pick].owner != q.crew : !g.m[pick - SITES].alive || !g.m[pick - SITES].parked || g.m[pick - SITES].crew != q.crew)) { // the closest one to the fighting
            float b = 1e9f;
            vec3 to = w->site[g.aim_[q.crew][0]].p;
            for (int i = 0; i < SITES; i++)
                if (g.hold[i].owner == q.crew && flat(w->site[i].p - to) < b) b = flat(w->site[i].p - to), pick = i;
        }
        drawMap(x, y, S, true);
        float yy = y;
        u.text(T_HEAD, rx, yy, "CLASS", GOLD), yy += 38;
        const float bw = (rw - 4 * 8) / 5;
        for (int i = 0; i < JOBS; i++) {
            float bx = rx + i * (bw + 8);
            bool hot = u.in(bx, yy, bw, 62);
            u.panel(bx, yy, bw, 62, i == job ? rgba(CREWCOL[q.crew], .9f) : hot ? Rgba{ .16f, .26f, .28f, .95f } : SEA);
            u.fit(T_TEXT, bx + bw / 2, yy + 18, JOB[i], i == job ? Rgba{ .04f, .06f, .07f, 1 } : INK, .5f, bw - 22, i != job);
            u.over = u.over || hot;
            if (hot && u.click) job = i, u.click = false, u.heard = true;
        }
        yy += 70, yy += u.wrap(T_TEXT, rx, yy, rw, JOBTEXT[job], INK) + 10;
        Fighter t = q;
        t.job = job, t.slot = 0;
        char b[128];
        const int rank = rankOf(g.xp);
        const Rgba hue = rgba(CREWCOL[q.crew]);
        u.text(T_HEAD, rx, yy, "WEAPON", GOLD), yy += 38;
        const char* tip = 0;
        static char tips[128];
        for (int i = 0; i < 3; i++) {
            t.primary = i;
            const Gun& G = GUN[g.gunOf(t, 0)];
            const bool may = rank >= PRIMRANK[job][i];
            const float bx = rx + i * (rw + 8) / 3, bw2 = (rw - 16) / 3;
            if (may) snprintf(b, sizeof b, "%s", G.name);
            else snprintf(b, sizeof b, "RANK %d", PRIMRANK[job][i]);
            if (u.button(bx, yy, bw2, 50, b, may, hue, may && cfg.prim[job] == i)) cfg.prim[job] = i, save = true;
            if (u.in(bx, yy, bw2, 50)) snprintf(tips, sizeof tips, "%s: %g damage%s, %g shots a second, %d in the magazine", G.name, G.dmg, G.pellets > 1 ? " x9" : "", G.rate, (int)G.mag), tip = tips;
        }
        yy += 58;
        t.primary = cfg.prim[job];
        const int now = g.gunOf(t, 0);
        const bool fits = Game::takesParts(now), tubes = fits || now == G_LONG;
        auto part = [&](float bx, float bw2, const char* n, int k, bool on, bool can, auto set) { // k: which part it takes, -1 for none
            const bool have = k < 0 || (cfg.parts >> k & 1);
            const bool open = can && (have || cfg.credits >= PART[k].cost), hit = u.button(bx, yy, bw2, 48, "", open, hue, on && can);
            const Rgba ink = on && can ? Rgba{ .05f, .07f, .08f, 1 } : open ? INK : DIM * .7f;
            u.fit(T_SMALL, bx + bw2 / 2, yy + (have ? 12 : 3), n, ink, .5f, bw2 - 12, !(on && can));
            if (!have) snprintf(b, sizeof b, "%d", PART[k].cost), u.text(T_SMALL, bx + bw2 / 2, yy + 22, b, open ? GOLD : ink, .5f);
            if (hit) {
                if (!have) cfg.credits -= PART[k].cost, cfg.parts |= 1 << k, g.tell(S_BUY, .8f);
                set(), save = true;
            }
            if (k >= 0 && u.in(bx, yy, bw2, 42)) tip = PART[k].text;
        };
        const float cell = (rw - 40) / 6;
        part(rx, cell, "RED DOT", -1, cfg.sight == 0, fits, [&] { cfg.sight = 0; }), part(rx + cell + 8, cell, "SCOPE", A_SCOPE, cfg.sight == 1, fits, [&] { cfg.sight = 1; });
        static const char* const BAR[4] = { "STANDARD", "SUPPRESS", "COMPENS", "LONG" };
        for (int i = 0; i < 4; i++) part(rx + (i + 2) * (cell + 8), cell, BAR[i], i - 1 + (i > 0), cfg.barrel == (i ? i + 1 : 0), tubes, [&] { cfg.barrel = i ? i + 1 : 0; });
        yy += 53;
        if (!tip) snprintf(tips, sizeof tips, "Sight and barrel. Numbers are prices: you have %d credits.", cfg.credits), tip = tips;
        u.fit(T_SMALL, rx, yy, tip, DIM, 0, rw), yy += 32;
        snprintf(b, sizeof b, "VEHICLE    SUPPLY %d", (int)g.supply);
        u.text(T_HEAD, rx, yy, b, GOLD), yy += 38;
        int about = ride;
        for (int i = 0; i < CRAFTS; i++) {
            float bx = rx + (i & 1) * (rw / 2 + 4), by = yy + (i / 2) * 62, bw2 = rw / 2 - 4;
            float c = g.costOf(i, q.crew, true);
            bool can = g.supply >= c && pick < SITES, hot = u.in(bx, by, bw2, 54);
            if (hot) about = i;
            u.panel(bx, by, bw2, 54,ride == i ? rgba(CREWCOL[q.crew], .9f) : hot && can ? Rgba{ .16f, .26f, .28f, .95f } : SEA);
            Rgba ink = ride == i ? Rgba{ .04f, .06f, .07f, 1 } : can ? INK : DIM * .55f;
            u.fit(T_HEAD, bx + 16, by + 9, CRAFT[i].name, ink, 0, bw2 - 135, ride != i);
            snprintf(b, sizeof b, "%d", (int)c);
            u.text(T_HEAD, bx + bw2 - 16, by + 9, b, ink, 1, ride != i);
            u.over = u.over || (hot && can);
            if (hot && u.click) {
                u.click = false;
                if (can) ride = ride == i ? -1 : i, u.heard = true;
                else g.tell(S_NO, .5f);
            }
        }
        if (ride >= 0 && (pick >= SITES || g.supply < g.costOf(ride, q.crew, true))) ride = -1;
        yy += 124;
        u.fit(T_TEXT, rx, yy, about >= 0 ? CRAFT[about].text : "Pick one to arrive in it, or go on foot.", about >= 0 ? INK : DIM, 0, rw);
        yy += 50;
        const char* at = pick >= SITES ? "CARAVAN APC" : pick >= 0 ? w->site[pick].name : "";
        if (g.respawn > 0) snprintf(b, sizeof b, "READY IN %d", (int)ceilf(g.respawn));
        else snprintf(b, sizeof b, "GO: %s", at);
        if (u.button(rx, yy, rw, 78, b, g.respawn <= 0, GOLD, g.respawn <= 0)) deploy();
        yy += 96;
        if (q.killer >= 0 && lives && q.killer != g.me) {
            snprintf(b, sizeof b, "%s of the %s got you", g.nameOf(q.killer), CREW[g.f[q.killer].crew]);
            u.text(T_TEXT, rx, yy, b, rgba(CREWCOL[g.f[q.killer].crew])), yy += 30;
            if (q.body > 1) u.text(T_SMALL, rx, yy, "A medic nearby can still get you up.", DIM);
            yy += 34;
        } else if (!lives) yy += u.wrap(T_SMALL, rx, yy, rw, "Stand by control points to turn them. Hold more than half of a base's points and it falls. Only bases next to yours can be taken. 7 bases win the campaign.", DIM) + 12;
        u.text(T_TEXT, rx, yy, "YOUR ORDERS", GOLD), yy += 32;
        orders(rx, yy, rw);
    }
    float orders(float x, float y, float w_) { // the three things asked of you
        char b[96];
        for (const Order& o : g.todo) {
            if (o.need <= 0) continue;
            snprintf(b, sizeof b, ORDER[o.kind].text, o.need);
            if (o.need == 1 && b[0] && b[strlen(b) - 1] == 's') b[strlen(b) - 1] = 0;
            u.text(T_SMALL, x, y, b, INK);
            snprintf(b, sizeof b, "%d / %d", o.have, o.need);
            u.text(T_SMALL, x + w_, y, b, o.have ? GOLD : DIM, 1);
            u.bar(x, y + 25, w_, 5, (float)o.have / o.need, GOLD), y += 38;
        }
        return y;
    }
    void rankBar(float x, float y, float w_) {
        const int r = rankOf(cfg.xp), a = xpFor(r), b_ = xpFor(r + 1);
        char b[64];
        snprintf(b, sizeof b, "%d  %s", r, rankName(r));
        u.text(T_TEXT, x, y, b, INK);
        if (r < RANKS) snprintf(b, sizeof b, "%d to go", b_ - cfg.xp);
        else snprintf(b, sizeof b, "highest rank");
        u.text(T_SMALL, x + w_, y + 4, b, DIM, 1);
        u.bar(x, y + 32, w_, 7, r < RANKS ? (float)(cfg.xp - a) / (b_ - a) : 1, GOLD);
    }
    void campaignEnd() { // over the last picture of the campaign, until the next one begins
        const Fighter& q = g.f[g.me];
        const float pw = 1000, x = u.W / 2 - pw / 2, y = 150;
        char b[96];
        u.panel(x, y, pw, 640, { .03f, .06f, .07f, .93f });
        u.text(T_TITLE, u.W / 2, y + 22, g.winner == q.crew ? "CAMPAIGN WON" : "CAMPAIGN LOST", g.winner == q.crew ? GOLD : INK, .5f);
        snprintf(b, sizeof b, "%s holds the basin", CREW[g.winner]);
        u.text(T_HEAD, u.W / 2, y + 96, b, rgba(CREWCOL[g.winner]), .5f);
        for (int c = 0; c < CREWS; c++) {
            const float bx = x + 40 + c * 310;
            u.rect(bx, y + 152, 300, 4, rgba(CREWCOL[c]));
            u.fit(T_TEXT, bx, y + 166, CREW[c], rgba(CREWCOL[c]), 0, 172);
            snprintf(b, sizeof b, "%d bases", g.owned(c));
            u.text(T_TEXT, bx + 300, y + 166, b, INK, 1);
        }
        static const char* const N[7] = { "Kills", "Deaths", "Head shots", "Points turned", "Bases taken", "Revives", "Vehicles destroyed" };
        u.text(T_HEAD, x + 40, y + 224, "YOU", GOLD), u.text(T_HEAD, x + 540, y + 224, "BEST IN THE BASIN", GOLD);
        for (int i = 0; i < 7; i++) {
            const float yy = y + 272 + i * 38;
            snprintf(b, sizeof b, "%d", g.tally[i]);
            u.text(T_TEXT, x + 40, yy, N[i], INK), u.text(T_TEXT, x + 420, yy, b, INK, 1);
        }
        int top[7], n = 0;
        for (size_t i = 0; i < g.f.size(); i++) {
            int k = n < 7 ? n++ : 6;
            if (k == 6 && n == 7 && i >= 7 && g.f[i].score <= g.f[top[6]].score) continue;
            for (top[k] = (int)i; k > 0 && g.f[top[k]].score > g.f[top[k - 1]].score; k--) std::swap(top[k], top[k - 1]);
        }
        for (int i = 0; i < n; i++) {
            const float yy = y + 272 + i * 38;
            const Fighter& e = g.f[top[i]];
            snprintf(b, sizeof b, "%d", (int)e.score);
            u.fit(T_TEXT, x + 540, yy, g.nameOf(top[i]), rgba(CREWCOL[e.crew]), 0, 300), u.text(T_TEXT, x + pw - 40, yy, b, INK, 1);
        }
        snprintf(b, sizeof b, "The next campaign begins in %d", (int)ceilf(tmax(0.0f, g.over)));
        u.text(T_TEXT, u.W / 2, y + 584, b, DIM, .5f);
    }
    void lessons(float mid, float y) { // one thing at a time, once ever
        static const char* const L[5] = { "WASD  move     SHIFT  run     SPACE  jump     CTRL  crouch", "Follow the gold mark. Stand within 10 m of a control point to turn it", "Q  sends your fireteam where you look. Q again calls them back", "4  artillery     5  scan     6  supply pod.  They cost supply", "F  ability     G  grenade     V  rifle butt     E  vehicles     M  map" };
        static vec3 from;
        static int at = -1;
        static float t = 0;
        if (cfg.taught >= 5) return;
        const Fighter& q = g.f[g.me];
        if (at != cfg.taught) at = cfg.taught, t = 0, from = q.p;
        t += 1 / 60.0f;
        const bool done = at == 0 ? flat(q.p - from) > 25 : at == 1 ? g.tally[3] > 0 || t > 240 : at == 2 ? g.order != 0 || t > 60 : at == 3 ? g.callWait > 0 || t > 60 : t > 14;
        if (done && t > 3) { cfg.taught++, save = true; return; }
        const float w_ = u.width(T_TEXT, L[at]) + 60;
        u.panel(mid - w_ / 2, y, w_, 48, SEA), u.text(T_TEXT, mid, y + 10, L[at], INK, .5f);
    }
    void hud() {
        const Fighter& q = g.f[g.me];
        const Machine* m = q.ride >= 0 ? &g.m[q.ride] : 0;
        const float W = u.W, H = u.H;
        const Rgba mine = rgba(CREWCOL[q.crew]);
        char b[96];
        const int gun = g.gunOf(q, q.slot);
        if (!m && (gun == G_LONG || g.scoped(q)) && held.aim > .75f) { // through the scope
            const float r = H * .43f, sx = W / 2, sy = H / 2;
            u.arc(sx, sy, r, W, 0, 2 * PI, { 0, 0, 0, 1 });
            u.arc(sx, sy, r - 4, 5, 0, 2 * PI, { .05f, .05f, .05f, 1 });
            Rgba k = { .02f, .02f, .02f, .9f };
            u.rect(sx - r, sy - 1, r - 16, 2, k), u.rect(sx + 16, sy - 1, r - 16, 2, k), u.rect(sx - 1, sy + 16, 2, r - 16, k), u.rect(sx - 1, sy - r, 2, r - 16, k);
            u.disc(sx, sy, 2.4f, { 1, .25f, .15f, 1 });
            for (int i = 1; i < 5; i++) u.rect(sx - 7, sy + i * 34, 14, 2, k);
        }
        // marks in the world: people first
        {
            float x, y;
            for (int k = 1; k <= MATES; k++) {
                const Fighter& e = g.f[g.me + k];
                const float d = len(e.p - q.p);
                if (g.winner >= 0 || (!m && (gun == G_LONG || g.scoped(q)) && held.aim > .75f)) break; // nothing on the black around a scope
                if (!e.alive || e.ride >= 0 || d > 140 || !onGlass(e.p + V(0, 2.15f, 0), x, y)) continue;
                const float s = d < 40 ? 7.0f : 5.0f;
                if (fabsf(x - W / 2) < 60 && fabsf(y - H / 2) < 60) continue; // never over what you aim at
                u.tri(x - s - 2, y - s - 1, x + s + 2, y - s - 1, x, y + s + 1, { 0, 0, 0, .6f }), u.tri(x - s, y - s, x + s, y - s, x, y + s - 1, GOLD);
                if (d < 14) u.text(T_SMALL, x, y - 34, g.nameOf(g.me + k), INK, .5f);
            }
            if (g.order && onGlass(g.orderAt + V(0, .6f, 0), x, y)) u.ring(x, y, 14, GOLD), u.disc(x, y, 4, GOLD), u.text(T_SMALL, x, y + 18, "FIRETEAM", GOLD, .5f);
            if (g.scan > 0)
                for (const Fighter& e : g.f)
                    if (e.alive && e.ride < 0 && e.crew != q.crew && flat(e.p - q.p) < 130 && onGlass(e.p + V(0, 1, 0), x, y)) u.rect(x - 4, y - 4, 8, 8, { 0, 0, 0, .55f }), u.rect(x - 3, y - 3, 6, 6, rgba(CREWCOL[e.crew]));
            if (q.job == J_MEDIC && !m)
                g.eachOf(q.crew, q.p, 40, [&](const Game::Body& z) {
                    const Fighter& e = g.f[z.k];
                    if (e.alive || e.body < 1 || flat(e.p - q.p) > 40 || !onGlass(e.p + V(0, .8f, 0), x, y)) return;
                    u.rect(x - 9, y - 3, 18, 6, BAD), u.rect(x - 3, y - 9, 6, 18, BAD), u.arc(x, y, 15, 3, 0, 2 * PI * clampf(e.body / 14, 0, 1), INK);
                });
        }
        // where to go, and the control points once you are there
        const int to = g.aim_[q.crew][0];
        int here = -1;
        for (int i = 0; i < SITES; i++)
            if (flat(q.p - w->site[i].p) < 130) here = i;
        float x, y;
        bool back;
        if (here != to) {
            vec3 p = w->site[to].p + V(0, 30, 0);
            onGlass(p, x, y, &back);
            if (back) x = x < W / 2 ? W - 60 : 60, y = H * .5f;
            x = clampf(x, 90, W - 90), y = clampf(y, 150, H - 260);
            siteMark(x, y, 13, to, false);
            snprintf(b, sizeof b, "%s  %d m", w->site[to].name, (int)flat(q.p - w->site[to].p));
            u.text(T_SMALL, clampf(x, 170, W - 170), y + 22, b, GOLD, .5f);
        }
        if (here >= 0 && w->site[here].home < 0) {
            const Site& s = w->site[here];
            for (int i = 0; i < s.beacons; i++) {
                const Post& p = g.post[s.beacon0 + i];
                if (onGlass(w->beacon[s.beacon0 + i] + V(0, 5.4f, 0), x, y) && !q.c.aim) {
                    Rgba c = rgba(crewCol(p.owner));
                    u.disc(x, y, 15, { .03f, .06f, .07f, .7f }), u.arc(x, y, 12, 4, 0, 2 * PI * p.hold, c);
                    b[0] = 'A' + i, b[1] = 0;
                    u.text(T_SMALL, x, y - 12, b, INK, .5f);
                }
            }
            const Hold& h = g.hold[here]; // the state of this place, top middle
            const float pw = 480, px = W / 2 - pw / 2, py = 74;
            u.panel(px, py, pw, 84, SEA);
            u.fit(T_HEAD, px + 18, py + 6, s.name, rgba(crewCol(h.owner)), 0, pw - 74 - s.beacons * 42);
            for (int i = 0; i < s.beacons; i++) {
                const Post& p = g.post[s.beacon0 + i];
                float cx = px + pw - 30 - (s.beacons - 1 - i) * 42, cy = py + 25;
                u.disc(cx, cy, 16, { .02f, .04f, .05f, 1 }), u.arc(cx, cy, 11, 5, 0, 2 * PI * p.hold, rgba(crewCol(p.owner)));
                b[0] = 'A' + i, b[1] = 0;
                u.text(T_SMALL, cx, cy - 11, b, INK, .5f);
            }
            int who = -1;
            for (int c = 0; c < CREWS; c++)
                if (h.timer[c] > 0 && (who < 0 || h.timer[c] > h.timer[who])) who = c;
            if (who >= 0) u.bar(px + 18, py + 54, pw - 36, 14, h.timer[who], rgba(CREWCOL[who]));
            else if (h.owner != q.crew && !g.reach(q.crew, here)) u.text(T_SMALL, px + 18, py + 48, "Not next to your ground: cannot be taken yet", DIM);
            else {
                snprintf(b, sizeof b, "Here now:");
                float tx = px + 18 + u.text(T_SMALL, px + 18, py + 48, b, DIM) + 14;
                for (int c = 0; c < CREWS; c++) snprintf(b, sizeof b, "%d", h.count[c]), u.rect(tx, py + 54, 10, 10, rgba(CREWCOL[c])), tx += 18 + u.text(T_SMALL, tx + 15, py + 48, b, INK) + 14;
            }
        }
        // your rank and orders top left, your fireteam above the small map, support above what you hold
        u.panel(28, 14, 354, 184, SEA * .55f), rankBar(40, 24, 330), orders(40, 82, 330);
        {
            float yy = H - 128 - 264 - 34 - MATES * 25;
            u.panel(28, yy - 12, 354, MATES * 25 + 40, SEA * .55f);
            u.text(T_SMALL, 40, yy - 4, g.order ? "FIRETEAM: AT THE MARK" : "FIRETEAM: ON YOU", GOLD), yy += 26;
            for (int k = 1; k <= MATES; k++, yy += 25) {
                const Fighter& e = g.f[g.me + k];
                u.bar(40, yy + 8, 46, 8, e.alive ? e.hp / 100 : 0, e.hp < 35 ? BAD : FOAM);
                snprintf(b, sizeof b, "%s", g.nameOf(g.me + k));
                u.fit(T_SMALL, 96, yy, b, e.alive ? INK : DIM * .6f, 0, 162);
                if (e.alive) u.text(T_SMALL, 372, yy, JOB[e.job], DIM, 1);
                else u.text(T_SMALL, 372, yy, e.body > 0 ? "DOWN" : m ? "WAITING" : "COMING", e.body > 0 ? BAD : DIM * .6f, 1);
            }
        }
        {
            const float yy = H - 128 - 84;
            snprintf(b, sizeof b, "SUPPLY %d", (int)g.supply);
            u.text(T_SMALL, W - 40, yy - 28, b, INK, 1);
            for (int k = 0; k < CALLS; k++) {
                const float bx = W - 440 + k * 136;
                const bool rank = rankOf(g.xp) >= CALL[k].rank, can = g.called(k);
                u.panel(bx, yy, 128, 70, SEA);
                snprintf(b, sizeof b, "%d", 4 + k);
                u.text(T_TEXT, bx + 14, yy + 4, b, can ? GOLD : DIM);
                if (rank) snprintf(b, sizeof b, "%d", CALL[k].cost);
                else snprintf(b, sizeof b, "RANK %d", CALL[k].rank);
                u.text(T_SMALL, bx + 114, yy + 8, b, can ? INK : DIM, 1);
                u.fit(T_SMALL, bx + 14, yy + 38, CALL[k].name, can ? INK : DIM * .7f, 0, 100);
            }
            if (g.scan > 0) snprintf(b, sizeof b, "SCAN %d", (int)ceilf(g.scan)), u.text(T_SMALL, W - 440, yy - 28, b, FOAM);
        }
        if (g.alert >= 0) {
            const int t = tmax(0, (int)g.alertT);
            snprintf(b, sizeof b, "ALERT: %s  x2 points  %d:%02d", w->site[g.alert].name, t / 60, t % 60);
            u.text(T_SMALL, W / 2 + 256, 26, b, GOLD);
        }
        if (g.streak > 2) snprintf(b, sizeof b, "%d in a row", g.streak), u.text(T_SMALL, W / 2 - 256, 26, b, GOLD, 1);
        // the campaign: bases held by each side
        {
            float cx = W / 2 - 150;
            u.panel(W / 2 - 240, 14, 480, 48, SEA);
            for (int c = 0; c < CREWS; c++) {
                snprintf(b, sizeof b, "%d", g.owned(c));
                u.text(T_HEAD, cx + c * 100, 20, b, rgba(CREWCOL[c]), .5f);
                if (c == q.crew) u.rect(cx + c * 100 - 22, 57, 44, 3, INK);
            }
            int left = tmax(0, (int)(TIDE - g.clock));
            snprintf(b, sizeof b, "%d:%02d", left / 60, left % 60);
            u.text(T_TEXT, W / 2 + 222, 24, b, DIM, 1);
        }
        // crosshair, or for machines a mark where the barrel really points
        const float mid = W / 2, mh = H / 2;
        Rgba hair = { 1, .98f, .92f, .92f };
        if (m) {
            vec3 e = g.muzzle(*m), d = aimDir(m->tyaw, m->tpitch) * 420.0f;
            e = e + d * w->cast(e, d);
            if (onGlass(e, x, y)) u.ring(x, y, 17, hair), u.disc(x, y, 2.4f, hair);
            u.disc(mid, mh, 2, hair * .5f);
        } else if (held.aim < .5f) {
            if (gun == G_TOOL) u.ring(mid, mh, 20, hair), u.disc(mid, mh, 2, hair);
            else {
                const Gun& G = GUN[gun];
                float sp = G.hip + q.bloom + (q.pace > 2 ? .45f : 0) + (q.ground ? 0 : .8f), k = tanf(sp * PI / 180) / f.view.tx * W / 2 + 3;
                Rgba sh = { 0, 0, 0, .5f };
                for (int pass = 0; pass < 2; pass++) {
                    float o = pass ? 0 : 1.2f;
                    Rgba c = pass ? hair : sh;
                    u.rect(mid - k - 11 - o, mh - 1.2f - o, 11 + 2 * o, 2.4f + 2 * o, c), u.rect(mid + k - o, mh - 1.2f - o, 11 + 2 * o, 2.4f + 2 * o, c), u.rect(mid - 1.2f - o, mh - k - 11 - o, 2.4f + 2 * o, 11 + 2 * o, c), u.rect(mid - 1.2f - o, mh + k - o, 2.4f + 2 * o, 11 + 2 * o, c);
                }
                u.disc(mid, mh, 1.6f, hair);
            }
        }
        if (g.hitMark > 0 || g.killMark > 0) {
            Rgba c = g.killMark > 0 ? BAD : g.headMark > 0 ? GOLD : INK;
            c.a = clampf(tmax(g.hitMark * 8, g.killMark * 4), 0, 1);
            float a = 9, z = g.killMark > 0 ? 26.0f : 20.0f;
            for (int sx = -1; sx <= 1; sx += 2)
                for (int sy = -1; sy <= 1; sy += 2) u.line(mid + sx * a, mh + sy * a, mid + sx * z, mh + sy * z, 3, c);
        }
        if (g.hurt > .1f) {
            vec3 d = g.hurtFrom - q.p;
            float a = wrapAngle(yaw - aimYaw(d));
            u.arc(mid, mh, 150, 11, a - .28f, a + .28f, { 1, .25f, .15f, tmin(1.0f, g.hurt * 1.4f) });
        }
        // your body, bottom left; what you hold, bottom right
        const float by = H - 128;
        u.panel(40, by, 400, 92, SEA);
        if (m) {
            const Craft& K = CRAFT[m->kind];
            u.fit(T_HEAD, 58, by + 4, K.name, mine, 0, 262);
            snprintf(b, sizeof b, "%d", (int)ceilf(m->hp));
            u.text(T_HEAD, 422, by + 4, b, INK, 1);
            u.bar(58, by + 48, 364, 22, m->hp / K.hp, m->hp < K.hp * .3f ? BAD : INK);
        } else {
            u.text(T_HEAD, 58, by + 4, JOB[q.job], mine);
            snprintf(b, sizeof b, "%d", (int)ceilf(q.hp));
            u.text(T_HEAD, 422, by + 4, b, q.hp < 35 ? BAD : INK, 1);
            u.bar(58, by + 44, 364, 11, q.shield / g.maxShield(q), FOAM), u.bar(58, by + 60, 364, 18, q.hp / 100, q.hp < 35 ? BAD : INK);
        }
        u.panel(W - 440, by, 400, 92, SEA);
        if (m) {
            float k = clampf(1 - m->cool * GUN[CRAFT[m->kind].gun].rate, 0, 1);
            u.text(T_HEAD, W - 422, by + 4, GUN[CRAFT[m->kind].gun].name, INK);
            u.bar(W - 422, by + 50, 364, 10, k, GOLD);
            if (m->kind == C_BUGGY) u.bar(W - 422, by + 66, 364, 10, m->boost, FOAM);
            if (m->kind == C_APC) u.text(T_SMALL, W - 422, by + 62, m->parked ? "Ramp down: your side can deploy here" : "Stand still to lower the ramp", m->parked ? FOAM : DIM);
            if (m->kind == C_SHIP) snprintf(b, sizeof b, "%d m above the ground", (int)(m->p.y - w->heightAt(m->p.x, m->p.z))), u.text(T_SMALL, W - 422, by + 62, b, DIM);
        } else {
            u.text(T_TEXT, W - 422, by + 10, GUN[gun].name, INK);
            if (gun != G_TOOL) {
                snprintf(b, sizeof b, "%d", (int)q.ammo[q.slot]);
                u.text(T_TITLE, W - 58, by - 4, b, q.reload > 0 ? DIM : q.ammo[q.slot] < g.magOf(q, q.slot) * .25f ? BAD : INK, 1);
                if (q.reload > 0) u.bar(W - 422, by + 42, 210, 8, 1 - q.reload / (GUN[gun].reload * (g.ups[U_HANDS] ? .75f : 1)), GOLD);
            }
            static const float WAIT[JOBS] = { 22, 9, 20, 30, 26 };
            float k = 1 - q.power / WAIT[q.job];
            u.text(T_SMALL, W - 422, by + 58, "F", k >= 1 ? FOAM : DIM), u.bar(W - 402, by + 66, 120, 9, k, k >= 1 ? FOAM : DIM);
            u.text(T_SMALL, W - 262, by + 58, "G", q.nades ? INK : DIM);
            for (int i = 0; i < q.nades; i++) u.disc(W - 234 + i * 18, by + 70, 6, mine);
            if (q.job == J_JUMP && q.fuel < 1) u.bar(mid - 60, mh + 90, 120, 6, q.fuel, FOAM);
        }
        // the ground around you
        {
            const float s = 250, ox = 40, oy = by - s - 14, z = .115f;
            float cu = mapU(q.p.x), cv = mapV(q.p.z);
            u.rect(ox - 3, oy - 3, s + 6, s + 6, { .02f, .04f, .05f, .8f });
            u.quad(ox, oy, s, s, cu - z / 2, cv - z / 2, cu + z / 2, cv + z / 2, { 1, 1, 1, .95f }, 3);
            auto dot_ = [&](vec3 p, float r, Rgba c, bool sq, bool edge) {
                float px = (mapU(p.x) - cu) / z * s, py = (mapV(p.z) - cv) / z * s, lim = s / 2 - r;
                if (fabsf(px) > lim || fabsf(py) > lim) {
                    if (!edge) return;
                    float k = lim / tmax(fabsf(px), fabsf(py));
                    px *= k, py *= k;
                }
                px += ox + s / 2, py += oy + s / 2;
                if (sq) u.rect(px - r - 1, py - r - 1, 2 * r + 2, 2 * r + 2, { 0, 0, 0, .7f }), u.rect(px - r, py - r, 2 * r, 2 * r, c);
                else u.disc(px, py, r + 1, { 0, 0, 0, .6f }), u.disc(px, py, r, c);
            };
            for (size_t i = 0; i < w->beacon.size(); i++) dot_(w->beacon[i], 7, rgba(crewCol(g.post[i].owner)), true, false);
            for (size_t i = 0; i < g.f.size(); i++) {
                const Fighter& e = g.f[i];
                if ((int)i == g.me || !e.alive || e.ride >= 0 || (e.crew != q.crew && e.loud <= 0 && !(g.scan > 0 && flat(e.p - q.p) < 130))) continue;
                if (e.mate) { dot_(e.p, 4, GOLD, false, false); continue; }
                if (g.per <= 400) { dot_(e.p, 3.2f, rgba(CREWCOL[e.crew]), false, false); continue; }
                const float px = (mapU(e.p.x) - cu) / z * s, py = (mapV(e.p.z) - cv) / z * s; // hundreds around you: plain small squares
                if (fabsf(px) < s / 2 - 2 && fabsf(py) < s / 2 - 2) u.rect(ox + s / 2 + px - 1.5f, oy + s / 2 + py - 1.5f, 3, 3, rgba(CREWCOL[e.crew]));
            }
            for (const Machine& e : g.m)
                if (e.alive && (e.crew == q.crew || e.driver >= 0)) dot_(e.p, 5, rgba(CREWCOL[e.crew]), true, false);
            if (here != to) dot_(w->site[to].p, 6, GOLD, false, true);
            float px = ox + s / 2, py = oy + s / 2, c = cosf(-yaw), n = sinf(-yaw);
            auto T = [&](float qx, float qy) { return P2{ px + (qx * c - qy * n) * 9, py + (qx * n + qy * c) * 9 }; };
            P2 A = T(0, -1.2f), B = T(.8f, .9f), C = T(-.8f, .9f);
            u.tri(A.x, A.y, B.x, B.y, C.x, C.y, INK);
            u.frame(ox, oy, s, s, LINE, 2);
        }
        // what just happened
        float fy = 90;
        for (const Feed& e : g.feed) {
            Rgba fade = { 1, 1, 1, clampf(6 - e.t, 0, 1) };
            const char* what = e.gun >= 0 ? GUN[e.gun].name : "THE BASIN";
            Rgba cb = rgba(CREWCOL[g.f[e.b].crew], fade.a);
            float tx = W - 40;
            tx -= u.text(T_SMALL, tx, fy, g.nameOf(e.b), cb, 1) + 12;
            tx -= u.text(T_SMALL, tx, fy, what, (e.head ? GOLD : DIM) * fade.a, 1) + 12;
            if (e.a >= 0) u.text(T_SMALL, tx, fy, g.nameOf(e.a), rgba(CREWCOL[g.f[e.a].crew], fade.a), 1);
            fy += 26;
        }
        fy = mh + 120;
        for (const Pop& e : g.pop) {
            float a = clampf(3 - e.t, 0, 1);
            snprintf(b, sizeof b, "%s  +%d", e.s, e.n);
            u.text(T_TEXT, mid, fy, b, GOLD * a, .5f), fy += 28;
        }
        fy = 176;
        for (const News& e : g.news) {
            float a = clampf(6 - e.t, 0, 1) * clampf(e.t * 5, 0, 1);
            u.text(T_HEAD, mid, fy, e.s, (e.crew >= 0 ? rgba(CREWCOL[e.crew]) : INK) * a, .5f), fy += 38;
        }
        if (m) {
            static const char* const TIP[CRAFTS] = { "WASD  drive    MOUSE  turret    E  climb out", "WASD  drive    SHIFT  boost    E  climb out", "SPACE / CTRL  up and down    RIGHT MOUSE  rockets    E  jump out", "Stand still to lower the ramp    E  climb out" };
            if (m->age < 14) u.text(T_TEXT, mid, H - 90, TIP[m->kind], INK, .5f);
        } else {
            int k = g.within(g.me);
            if (k >= 0) snprintf(b, sizeof b, "E  climb into the %s", CRAFT[g.m[k].kind].name), u.text(T_TEXT, mid, H * .64f, b, INK, .5f);
        }
        if (!m) lessons(mid, H - 100);
    }
    void scores() {
        const float pw = 1140, x = u.W / 2 - pw / 2, y = 180;
        u.rect(0, 0, u.W, u.H, { .02f, .05f, .06f, .5f });
        for (int c = 0; c < CREWS; c++) {
            std::vector<int> o;
            for (size_t i = 0; i < g.f.size(); i++)
                if (g.f[i].crew == c) o.push_back((int)i);
            std::sort(o.begin(), o.end(), [&](int a, int b) { return g.f[a].score > g.f[b].score; });
            float cx = x + c * 385, cw = 370;
            u.panel(cx, y, cw, 640, SEA);
            u.text(T_HEAD, cx + 18, y + 10, CREW[c], rgba(CREWCOL[c]));
            char b[64];
            snprintf(b, sizeof b, "%d bases, %d campaigns won", g.owned(c), g.wins[c]);
            u.text(T_SMALL, cx + 18, y + 48, b, DIM);
            bool shown = false;
            for (int k = 0; k < 16; k++) {
                int i = o[k];
                if (k == 15 && !shown && g.me >= 0 && g.f[g.me].crew == c) i = g.me;
                shown = shown || i == g.me;
                Rgba col = i == g.me ? GOLD : INK;
                float yy = y + 86 + k * 33;
                u.fit(T_SMALL, cx + 18, yy, g.nameOf(i), col, 0, 178);
                snprintf(b, sizeof b, "%d / %d", g.f[i].kills, g.f[i].deaths);
                u.text(T_SMALL, cx + cw - 110, yy, b, col, 1);
                snprintf(b, sizeof b, "%d", (int)g.f[i].score);
                u.text(T_SMALL, cx + cw - 18, yy, b, col, 1);
            }
        }
    }
    void titleScreen() {
        const float W = u.W, H = u.H;
        u.rect(0, 0, W, H, { .02f, .05f, .07f, .30f });
        u.text(T_LOGO, W / 2, 60, "LOW WATER", INK, .5f);
        u.text(T_HEAD, W / 2, 262, "The water is gone. Three armies want what was under it.", INK, .5f);
        const float cw = 420, gap = 30, x0 = W / 2 - (cw * 3 + gap * 2) / 2, y = 380;
        for (int c = 0; c < CREWS; c++) {
            float x = x0 + c * (cw + gap);
            bool hot = u.in(x, y, cw, 330);
            u.panel(x, y, cw, 330, hot ? Rgba{ .11f, .19f, .21f, .94f } : SEA);
            u.rect(x + 14, y, cw - 14, 7, rgba(CREWCOL[c]));
            u.text(T_TITLE, x + 26, y + 36, CREW[c], rgba(CREWCOL[c]), 0, true, tmin(1.0f, (cw - 52) / tmax(u.width(T_TITLE, CREW[0]), tmax(u.width(T_TITLE, CREW[1]), u.width(T_TITLE, CREW[2])))));
            u.wrap(T_TEXT, x + 26, y + 98, cw - 52, CREWTEXT[c], INK);
            char b[64];
            snprintf(b, sizeof b, "Carries the %s", GUN[G_RIFLE0 + c].name);
            u.text(T_SMALL, x + 26, y + 224, b, DIM);
            u.over = u.over || hot;
            if (u.button(x + 26, y + 258, cw - 52, 54, "JOIN", true, rgba(CREWCOL[c]), hot)) { play(c); return; }
        }
        char b[64];
        snprintf(b, sizeof b, "UPGRADES  %d CREDITS", cfg.credits);
        if (u.button(W / 2 - 500, 770, 390, 62, b)) from = PG_TITLE, page = PG_UPGRADES;
        snprintf(b, sizeof b, "RECORD  RANK %d", rankOf(cfg.xp));
        if (u.button(W / 2 - 100, 770, 250, 62, b)) from = PG_TITLE, page = PG_RECORD;
        if (u.button(W / 2 + 160, 770, 180, 62, "SETTINGS")) from = PG_TITLE, page = PG_SETTINGS;
        if (u.button(W / 2 + 350, 770, 150, 62, "QUIT")) quit = true;
        snprintf(b, sizeof b, "%d fighters in one basin. Everyone but you is a bot.", PERS[cfg.size] * CREWS);
        u.text(T_TEXT, W / 2, 870, b, DIM, .5f);
    }
    void slider(float x, float y, const char* name, int& v, int lo, int hi, const Keys& k, const char* unit = "") {
        const float bx = x + 330, bw = 420;
        u.text(T_HEAD, x, y, name, INK);
        u.bar(bx, y + 14, bw, 12, (float)(v - lo) / (hi - lo), GOLD);
        u.disc(bx + bw * (v - lo) / (hi - lo), y + 20, 13, INK);
        char b[32];
        snprintf(b, sizeof b, "%d%s", v, unit);
        u.text(T_HEAD, bx + bw + 34, y, b, DIM);
        if (u.in(bx - 16, y - 4, bw + 32, 48)) {
            u.over = true;
            if (k.mb[0]) v = lo + (int)(clampf((u.mx - bx) / bw, 0, 1) * (hi - lo) + .5f), save = true;
        }
    }
    void settings(const Keys& k) {
        u.rect(0, 0, u.W, u.H, { .02f, .05f, .06f, .72f });
        const float x = u.W / 2 - 440;
        float y = 130;
        u.text(T_TITLE, x, y, "SETTINGS", INK), y += 110;
        slider(x, y, "VOLUME", cfg.volume, 0, 100, k), y += 64;
        slider(x, y, "MUSIC", cfg.music, 0, 100, k), y += 64;
        slider(x, y, "MOUSE SPEED", cfg.sens, 10, 300, k), y += 64;
        slider(x, y, "FIELD OF VIEW", cfg.fov, 65, 115, k), y += 84;
        auto flip = [&](const char* n, int& v) {
            u.text(T_HEAD, x, y + 8, n, INK);
            if (u.button(x + 330, y, 160, 50, v ? "ON" : "OFF", true, GOLD, v != 0)) v ^= 1, save = cfgDirty = true;
            y += 66;
        };
        flip("INVERT MOUSE", cfg.invert), flip("FULLSCREEN", cfg.fullscreen), flip("VSYNC", cfg.vsync);
        u.text(T_HEAD, x, y + 8, "WAR SIZE", INK);
        for (int i = 0; i < 5; i++) {
            char b[32];
            snprintf(b, sizeof b, "%d", PERS[i]);
            if (u.button(x + 330 + i * 112, y, 104, 50, b, true, GOLD, cfg.size == i) && cfg.size != i) {
                cfg.size = i, save = true;
                if (!playing) title(), page = PG_SETTINGS; // the war behind the menu changes at once, yours with the next one
            }
        }
        u.text(T_SMALL, x + 330, y + 58, playing ? "Fighters on each side. Counts from your next war." : "Fighters on each side. Fewer is easier on the PC.", DIM), y += 84;
        if (u.button(x, y + 20, 260, 62, "BACK")) page = from;
    }
    void upgrades() {
        u.rect(0, 0, u.W, u.H, { .02f, .05f, .06f, .72f });
        const float x = u.W / 2 - 610;
        char b[64];
        snprintf(b, sizeof b, "%d CREDITS", cfg.credits);
        u.text(T_TITLE, x, 70, "UPGRADES", INK), u.text(T_TITLE, x + 1220, 70, b, GOLD, 1);
        u.fit(T_TEXT, x, 146, "1 credit for every 10 points, plus 25 for an order and 100 for a rank. What you buy stays yours.", DIM, 0, 1220);
        for (int i = 0; i < UPS + PARTS; i++) {
            const bool gear = i >= UPS;
            const int k = gear ? i - UPS : i;
            const Up& U = gear ? PART[k] : UP[k];
            int& own = gear ? cfg.parts : cfg.ups;
            float bx = x + (i & 1) * 620, by = 200 + (i / 2) * 108 + (gear ? 34 : 0);
            if (i == UPS) u.text(T_TEXT, x, by - 32, "WEAPON PARTS: put them on where you deploy", GOLD);
            bool have = own >> k & 1, can = !have && cfg.credits >= U.cost;
            u.panel(bx, by, 600, 98, SEA);
            u.text(T_HEAD, bx + 24, by + 10, U.name, have ? FOAM : INK), u.fit(T_TEXT, bx + 24, by + 54, U.text, DIM, 0, 552);
            snprintf(b, sizeof b, "%d", U.cost);
            if (have) u.text(T_HEAD, bx + 576, by + 10, "YOURS", FOAM, 1);
            else if (u.button(bx + 456, by + 8, 120, 44, b, can)) {
                cfg.credits -= U.cost, own |= 1 << k, save = true, g.tell(S_BUY, .8f);
                if (!gear) g.ups[k] = true;
            }
        }
        if (u.button(x, 900, 260, 62, "BACK")) page = from;
    }
    void record() { // everything you ever did
        u.rect(0, 0, u.W, u.H, { .02f, .05f, .06f, .72f });
        const float x = u.W / 2 - 610;
        char b[96];
        u.text(T_TITLE, x, 90, "SERVICE RECORD", INK);
        rankBar(x, 190, 1220);
        static const char* const N[8] = { "Kills", "Deaths", "Head shots", "Points turned", "Bases taken", "Revives", "Vehicles destroyed", "Campaigns won" };
        u.panel(x, 256, 600, 480, SEA), u.panel(x + 620, 256, 600, 480, SEA);
        for (int i = 0; i < 8; i++) {
            snprintf(b, sizeof b, "%d", cfg.all[i]);
            u.text(T_TEXT, x + 28, 276 + i * 44, N[i], INK), u.text(T_TEXT, x + 572, 276 + i * 44, b, GOLD, 1);
        }
        snprintf(b, sizeof b, "%d", cfg.best);
        u.text(T_TEXT, x + 28, 628, "Most kills without dying", INK), u.text(T_TEXT, x + 572, 628, b, GOLD, 1);
        snprintf(b, sizeof b, "%d h %02d min", cfg.minutes / 60, cfg.minutes % 60);
        u.text(T_TEXT, x + 28, 672, "Time in the basin", INK), u.text(T_TEXT, x + 572, 672, b, GOLD, 1);
        u.text(T_HEAD, x + 648, 272, "UNLOCKED BY RANK", GOLD);
        float y = 326;
        const int r = rankOf(cfg.xp);
        for (int want = 2; want <= 8; want++) {
            for (int j = 0; j < JOBS; j++)
                for (int i = 0; i < 3; i++)
                    if (PRIMRANK[j][i] == want) {
                        const int gun = PRIM[j][i];
                        snprintf(b, sizeof b, "%s for %s", GUN[gun].name, JOB[j]);
                        u.text(T_TEXT, x + 700, y, b, r >= want ? INK : DIM), snprintf(b, sizeof b, "%d", want), u.text(T_TEXT, x + 648, y, b, r >= want ? FOAM : DIM), y += 38;
                    }
            for (int k = 0; k < CALLS; k++)
                if (CALL[k].rank == want) snprintf(b, sizeof b, "%s", CALL[k].name), u.text(T_TEXT, x + 700, y, b, r >= want ? INK : DIM), snprintf(b, sizeof b, "%d", want), u.text(T_TEXT, x + 648, y, b, r >= want ? FOAM : DIM), y += 38;
        }
        if (u.button(x, 780, 260, 62, "BACK")) page = from;
    }
    void pauseScreen() {
        u.rect(0, 0, u.W, u.H, { .02f, .05f, .06f, .62f });
        const float x = u.W / 2 - 500;
        float y = 270;
        u.text(T_TITLE, x, y - 110, "LOW WATER", INK);
        static const char* const KEY[16][2] = { { "WASD", "move or drive" }, { "SHIFT", "run, boost" }, { "SPACE / CTRL", "jump / crouch" }, { "MOUSE", "fire, aim" }, { "R", "reload" }, { "1 2 3", "weapons" }, { "F", "class ability" }, { "G", "grenade" }, { "V", "rifle butt" }, { "E", "get in or out" }, { "Q", "send the fireteam" }, { "4", "artillery" }, { "5", "scan" }, { "6", "supply pod" }, { "M / TAB", "map / scores" }, { "F11 / F12", "fullscreen / picture" } };
        u.panel(x + 470, y, 530, 558, SEA);
        for (int i = 0; i < 16; i++) u.text(T_TEXT, x + 498, y + 16 + i * 33, KEY[i][0], GOLD), u.text(T_TEXT, x + 700, y + 16 + i * 33, KEY[i][1], INK);
        if (u.button(x, y, 420, 66, "BACK TO THE WAR")) paused = false;
        y += 82;
        if (alive() && u.button(x, y, 420, 66, "REDEPLOY")) paused = false, g.die(g.me, -1, -1, false), g.respawn = 3;
        y += 82;
        if (u.button(x, y, 420, 66, "SERVICE RECORD")) from = PG_PLAY, page = PG_RECORD;
        y += 82;
        if (u.button(x, y, 420, 66, "UPGRADES")) from = PG_PLAY, page = PG_UPGRADES;
        y += 82;
        if (u.button(x, y, 420, 66, "SETTINGS")) from = PG_PLAY, page = PG_SETTINGS;
        y += 82;
        if (u.button(x, y, 420, 66, "LEAVE THE WAR")) bank(), save = true, title();
    }

    std::vector<Man> men;
    u64 menKey = 0;
    void crowd(float a, int hide) {
        const u64 key = (u64)g.tick << 24 ^ (u64)g.wars << 14 ^ (u64)(hide + 1) ^ (u64)1 << 63;
        if (key != menKey) menKey = key, Stage::men(g, hide, men);
        f.men = &men, f.menKey = key, f.mixed = a;
    }
    void draw() {
        R->draw(f);
        if (f.map) mapSent = true;
    }

    // ---- one picture
    void frame(float dt, const Keys& k, int pw, int ph) {
        time += dt;
        f.clear();
        u.o = &f.ui, u.l = &letters;
        u.s = tmin(ph / 1080.0f, pw / 1500.0f), u.W = pw / u.s, u.H = ph / u.s;
        if (fabsf(letters.made - u.s) > .001f) letters.make(u.s), R->setTex(R->font, Letters::SW, Letters::SH, VK_FORMAT_R8_UNORM, letters.pix.data(), 1);
        u.mx = k.cx / u.s, u.my = k.cy / u.s, u.click = k.mbHit[0], u.heard = u.over = false;
        if (k.hit[VK_ESCAPE]) {
            if (page == PG_SETTINGS || page == PG_UPGRADES || page == PG_RECORD) page = from;
            else if (page == PG_PLAY && mapOpen) mapOpen = false;
            else if (page == PG_PLAY) paused = !paused;
        }
        if (page == PG_PLAY && alive() && !paused && k.hit['M']) mapOpen = !mapOpen;
        if (!alive()) mapOpen = false;
        const bool still = playing && (paused || page != PG_PLAY); // the war waits for you
        const float y0 = yaw, p0 = pitch;
        if (captured()) wishes(k, dt), warm += dt;
        else {
            Ctl z;
            z.yaw = yaw, z.pitch = pitch, my = z;
            tapFire = tapJump = false, hush = true;
        }
        const double c0 = clockMs();
        if (!still) {
            acc = tmin(acc + dt, .10f);
            while (acc >= DT) {
                g.step(my), acc -= DT, ticks++;
                my.reload = my.power = my.nade = my.knife = tapFire = tapJump = false, my.slot = -1;
            }
        }
        if (playing) {
            bank();
            if (g.winner >= 0 && g.over > 19.9f) save = true;
            if (!still && (played += dt) > 60) played -= 60, cfg.minutes++, save = true;
        }
        const double c1 = clockMs();
        const float a = still ? 1 : clampf(acc / DT, 0, 1);
        camera(a, dt);
        f.time = time;
        f.sun = norm(V(.52f, .50f, .62f)), f.sunCol = V(1.30f, 1.06f, .80f);
        Stage st;
        st.v = &f.view, st.time = time;
        const bool first = playing && alive() && g.f[g.me].ride < 0;
        crowd(a, first ? g.me : -1);
        st.war(g, a, first ? g.me : -1);
        if (first) held.draw(st, g, g.f[g.me], dt, wrapAngle(yaw - y0), pitch - p0);
        f.view.hurt = playing && alive() ? .7f * tmin(1.0f, g.hurt + (g.f[g.me].hp < 35 && g.f[g.me].ride < 0 ? .35f : 0)) : 0;
        const double c2 = clockMs();
        tintMap();
        if (page == PG_TITLE) titleScreen();
        else if (page == PG_SETTINGS) settings(k);
        else if (page == PG_UPGRADES) upgrades();
        else if (page == PG_RECORD) record();
        else if (paused) pauseScreen();
        else if (deploying()) deployScreen();
        else if (mapOpen) {
            u.rect(0, 0, u.W, u.H, { .02f, .05f, .06f, .5f });
            int keep = pick;
            drawMap(u.W / 2 - 470, 70, 940, true), pick = keep;
        } else {
            if (g.winner < 0) hud();
            if (k.down[VK_TAB]) scores();
            else if (g.winner >= 0) campaignEnd();
        }
        if (page == PG_PLAY && deploying() && k.hit[VK_RETURN] && !paused) deploy();
        if (u.heard) g.tell(S_CLICK, .5f);
        cost[0] += c1 - c0, cost[1] += c2 - c1, cost[2] += clockMs() - c2;
    }
};
