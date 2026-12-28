// app.h - every page of the game: the title, who goes out and where, the shed, what you see during a night. No windows in here,
// so the test pictures are drawn by exactly this.
#pragma once
#include "scene.h"
#include "ui.h"

struct Cfg {
    int volume = 80, music = 60, sens = 50, fov = 95, fullscreen = 1, vsync = 1, lines = 720, shake = 100, numbers = 1;
};
enum Page { PG_TITLE, PG_PEOPLE, PG_PLACES, PG_SHED, PG_CHORES, PG_GUIDE, PG_OPTIONS, PG_HELP, PG_PLAY, PG_PAUSE, PG_OVER };

struct App {
    Game g;
    Meta m;
    Cfg cfg;
    Ui u;
    Scene s;
    FrameDesc f;
    int page = PG_TITLE, back = PG_TITLE;
    int person = 0, place = 0, guide = 0;
    float t = 0, pageT = 0, overT = 0, fade = 1, shown[3] = {}, mouseYaw = 0, mousePitch = 0;
    bool wantQuit = false, landDirty = true, wantSave = false, freshCfg = false, clearing = false;
    int sounds[16], nSounds = 0;
    u32 seed = 1;
    std::vector<float> packed;

    void play(int snd) {
        if (nSounds < 16) sounds[nSounds++] = snd;
    }
    void go(int p) {
        if (p != page) {
            page = p;
            pageT = 0;
            u.open();
        }
    }
    void init(u32 sd) {
        seed = sd;
        m.reset();
        u.build();
        g.meta = &m;
        newLand(0);
    }
    void newLand(int st) {
        g.land.generate(seed, st);
        g.stage = st;
        s.enter(g.land);
        landDirty = true;
        titleYaw = 0;
        float best = 0;
        for (int k = 0; k < 16; k++) {
            Hit h;
            float a = k * PI / 8, d = g.land.cast(g.land.start + V(0, 2.4f, 0), dirFrom(a, .02f), 80, h) ? h.t : 80;
            if (d > best) best = d, titleYaw = a;
        }
    }
    float titleYaw = 0;
    void startNight() {
        seed = seed * 1664525u + 1013904223u;
        g.begin(&m, place, person, seed);
        s.enter(g.land);
        landDirty = true;
        mouseYaw = g.me.yaw;
        mousePitch = 0;
        overT = 0;
        fade = 1;
        go(PG_PLAY);
    }

    // ---------------------------------------------------------------- one frame. dt: real time, in: what the hands do, if there are any
    void frame(float dt, Input in, int w, int h, float uw, float uh, bool simulate = true) {
        t += dt;
        pageT += dt;
        nSounds = 0;
        f.clear();
        f.time = t;
        u.begin(&f.ui, uw, uh, t);
        fade = tmax(0.0f, fade - dt * 1.7f);
        bool inNight = page == PG_PLAY || page == PG_PAUSE || page == PG_OVER || ((page == PG_OPTIONS || page == PG_HELP) && back == PG_PAUSE);
        if (inNight) {
            if (page == PG_PLAY && simulate) {
                g.update(dt, in);
                if (g.mode == MD_DEAD) {
                    overT += dt;
                    g.effects(dt);
                    if (overT > 2.0f) finish();
                }
                if (g.bank) g.bank = false, wantSave = true;
                s.live(g.land, g.me.pos, len(g.me.vel), dt, g.bang);
                g.bang = 0;
            }
            float danger = g.bosses.empty() ? 0 : .6f;
            f.air = airAt(g.nightT(), g.rain, danger);
            if (g.darkT > 0) {
                float k = smooth(0, 1.5f, g.darkT) * smooth(38, 37, g.darkT);
                f.air.lamps *= 1 - k * (hash2((int)(t * 13), 0, 4) % 100 < 5 ? .6f : 1);
                f.air.sky = f.air.sky * (1 - .30f * k);
            }
            if (g.skyFlash > 0) { // lightning
                float k = g.skyFlash * (hash2((int)(t * 30), 1, 6) % 3 ? 1 : .4f);
                f.air.sky += V(.55f, .65f, .95f) * k;
                f.air.zen += V(.25f, .30f, .50f) * k;
                f.air.hor += V(.35f, .40f, .60f) * k;
            }
            f.air.feet = g.me.pos.y;
            float shakeWas = g.shake;
            g.shake *= cfg.shake / 100.0f;
            s.camera(f, g, dt, (float)cfg.fov * .72f, w, h, page == PG_PLAY && g.mode == MD_PLAY);
            g.shake = shakeWas;
            if (g.mode == MD_DEAD) { // over you go
                float k = smooth(0, 1.1f, overT);
                s.look(f, canon(g.me.pos + V(0, lerpf(1.5f, .35f, k), 0)), g.me.yaw, g.me.pitch + k * .3f, k * 1.25f, 1.2f, w, h);
                f.grey = k * .8f;
            }
            s.world(f, g.land);
            s.night(f, g);
            if (g.mode != MD_DEAD && page != PG_OVER) s.gear(f, g);
            s.D.motes(f, g.land);
            f.hurt = g.me.hurt;
            f.low = g.mode == MD_DEAD ? 0 : smooth(.38f, .1f, g.me.hp / tmax(1.0f, g.me.maxHp));
            f.speed = clampf(s.fovK, 0, 1) * .7f;
            if (g.dawnT > 0) f.flash = V(.16f, .11f, .05f) * smooth(4, 5, g.dawnT);
            if (page == PG_OVER) g.effects(dt); // let the smoke clear
            bool over = page != PG_PLAY || g.mode == MD_CARDS || g.mode == MD_BOX;
            if (over) f.blur = .85f;
            if (page == PG_PLAY) {
                hud();
                if (g.mode == MD_CARDS) cards();
                if (g.mode == MD_BOX) boxPage(dt);
            }
        } else if (page == PG_GUIDE)
            studio(w, h);
        else {
            if (g.stage != g.land.theme || g.land.things.empty()) newLand(g.stage);
            s.live(g.land, g.land.start, 0, dt);
            f.air = airAt(.16f + .03f * sinf(t * .05f));
            vec3 c = g.land.start;
            float a = titleYaw + .10f * sinf(t * .13f);
            vec3 eye = c + V(0, 2.1f, 0);
            s.look(f, canon(eye), a, .10f, 0, 1.12f, w, h);
            s.world(f, g.land);
            parade();
            s.D.motes(f, g.land);
            if (page != PG_TITLE) f.blur = .8f;
        }
        switch (page) {
        case PG_TITLE: title(); break;
        case PG_PEOPLE: people(); break;
        case PG_PLACES: places(); break;
        case PG_SHED: shed(); break;
        case PG_CHORES: chores(); break;
        case PG_GUIDE: guidePage(); break;
        case PG_OPTIONS: options(); break;
        case PG_HELP: help(); break;
        case PG_PAUSE: pause(); break;
        case PG_OVER: over(); break;
        }
        s.D.pickLights(f);
        f.fade = fade;
        if (u.sound == 1) play(S_UI);
        u.click = u.rclick = u.enter = u.moved = false;
        u.dx = u.dy = 0;
    }
    void finish() {
        g.settle();
        wantSave = true;
        go(PG_OVER);
    }
    void parade() { // round and round in the middle of the street
        static const int WHO[9] = { E_GNASHER, E_POPPER, E_CONE, E_RINGER, E_HOOVER, E_GNASHER, E_TV, E_WASHER, E_GNOME };
        const Land& l = g.land;
        vec3 c = l.start + dirFrom(titleYaw, 0) * 10.5f;
        auto one = [&](int kind, vec3 p, float yaw, float size, int i) {
            Puppet q = {};
            q.kind = kind;
            p.y += l.ground(p.x, p.z);
            q.pos = canon(p);
            q.yaw = yaw;
            q.size = size;
            q.t = t + i * 1.7f;
            q.walk = t * (kind == E_CONE ? 5.0f : 7.0f) + i;
            q.n = 3;
            q.fat = .5f;
            s.D.creature(f, q, 6);
        };
        for (int i = 0; i < 9; i++) {
            float a = t * .22f + i * 2 * PI / 9;
            one(WHO[i], V(c.x + sinf(a) * 5.2f, 0, c.z - cosf(a) * 5.2f), a + PI * .5f, 1.25f, i);
        }
        one(E_LAMPER, V(c.x, 0, c.z), titleYaw + PI + sinf(t * .4f) * .8f, 1.1f, 20);
        for (int i = 0; i < 3; i++) one(E_BOOKBAT, V(c.x + sinf(t * .7f + i * 2.1f) * 3.5f, 3.4f + sinf(t * 1.3f + i) * .5f, c.z + cosf(t * .7f + i * 2.1f) * 3.5f), -(t * .7f + i * 2.1f) + PI * .5f, 1.4f, i);
        s.D.light(f, delta(V(c.x, l.ground(c.x, c.z) + 3.5f, c.z), f.view.cam), 14, V(1.3f, .95f, .55f));
    }

    // ---------------------------------------------------------------- during a night
    bool project(vec3 p, float& x, float& y) {
        const ViewDesc& v = f.view;
        vec3 r = delta(p, v.cam);
        float z = dot(r, v.f);
        if (z < .1f) return false;
        x = (dot(r, v.r) / (z * v.tx) * .5f + .5f) * u.W;
        y = (.5f - dot(r, v.u) / (z * v.ty) * .5f) * u.H;
        return x > -20 && y > -20 && x < u.W + 20 && y < u.H + 20;
    }
    void bar(float x, float y, float w, float h, float k, vec3 c, vec3 dark) {
        u.rect(x - 2, y - 2, w + 4, h + 4, INK, .9f);
        u.rect(x, y, w, h, dark, 1);
        float q = floorf(w * clampf(k, 0, 1));
        u.rect(x, y, q, h, c, 1);
        u.rect(x, y, q, 2, mix(c, WHITE, .45f), 1);
        u.rect(x, y + h - 2, q, 2, mix(c, INK, .3f), 1);
    }
    void clockText(char* b, size_t n) {
        float h = g.day() ? 30 + (g.lapT() - NIGHT) / DAY * 14 : 20 + g.lapT() / NIGHT * 10;
        int mm = (int)(h * 60), hh = (mm / 60) % 24;
        snprintf(b, n, "%d:%02d", (hh + 11) % 12 + 1, mm % 60);
    }
    void hud() {
        const Game::Player& p = g.me;
        const float W = u.W, H = u.H, cx = W * .5f;
        if (g.mode == MD_PLAY && s.scoped(g)) scope(cx, H * .5f);
        for (const Shout& q : g.shouts) { // the neighbors
            float x, y, a = smooth(0, .15f, q.age) * smooth(4.2f, 3.7f, q.age);
            if (!project(q.p, x, y)) continue;
            float w = u.width(q.s) + 18;
            x = clampf(x, w * .5f + 8, W - w * .5f - 8), y = clampf(y, 80, H - 120);
            u.tri(x - 7, y + 8, x + 5, y + 8, x - 9, y + 20, PAPER, a);
            u.sheet(x - w * .5f, y - 10, w, 20, PAPER, (int)q.p.x & 63, 0, a);
            u.text(x, y - 4, q.s, INK, 1, 1, 0, a);
        }
        // damage numbers first, everything else goes on top of them
        if (cfg.numbers)
            for (const Num& n : g.nums) {
                float x, y;
                if (!project(n.p + V(0, n.age * 1.3f, 0), x, y)) continue;
                bool heal = n.kind == 3, crit = n.kind == 1;
                char b[16];
                snprintf(b, sizeof b, "%s%.0f", heal ? "+" : "", tmax(1.0f, n.v));
                float d = len(delta(n.p, f.view.cam));
                u.text(x, y - 6, b, heal ? V(.5f, 1, .5f) : n.kind == 4 ? V(1, .45f, .36f) : crit ? MUSTARD : WHITE, (crit || n.kind == 4) && d < 30 ? 2 : 1, 1, .8f, smooth(.7f, .4f, n.age));
            }
        // experience, all the way across
        u.rect(0, 0, W, 9, INK, .85f);
        float xk = p.xp / (float)tmax(1, p.need);
        u.rect(0, 0, floorf(W * xk), 7, V(.30f, .72f, 1.0f));
        u.rect(0, 0, floorf(W * xk), 2, V(.72f, .92f, 1.0f));
        u.textf(W - 10, 14, WHITE, 2, 2, 1, "LV %d", p.level);
        // the hour
        char b[128];
        clockText(b, sizeof b);
        u.text(cx, 14, b, g.day() ? MUSTARD : PAPER, 3, 1, 1);
        u.textf(cx, 47, PAPER, 1, 1, 1, "%s %d   %d:%02d", g.day() ? "day" : "night", g.lap() + 1, (int)g.now / 60, (int)g.now % 60);
        // the wave: its name, and how much of it is left
        if (g.wave) {
            const float w = 190;
            if (g.clearT > 0 || g.lull > 0) {
                if (g.lull > 0 && g.lull < 1e3f) u.textf(cx, 62, g.clearT > 0 ? LEAF : PAPER, 1, 1, 1, "wave %d in %.0f", g.wave + 1, ceilf(g.lull));
            } else {
                u.textf(cx, 62, SKYB, 1, 1, 1, g.part > 1 ? "wave %d  %s, PART %d" : "wave %d  %s", g.wave, g.waveNow().name, g.part);
                bar(cx - w * .5f, 78, w, 5, clampf(g.waveKills / (float)tmax(1, g.waveNeed), 0, 1), SKYB, V(.14f, .16f, .26f));
                int left = tmax(0, g.waveNeed - g.waveKills);
                u.textf(cx + w * .5f + 8, 74, PAPER, 1, 0, 1, "%d", left);
                if (g.now > GRUDGE_FROM) { // how long they will put up with it
                    int s_ = (int)ceilf(tmax(0.0f, g.patience() - g.waveT));
                    u.textf(cx - w * .5f - 8, 74, s_ > 20 ? PAPER : s_ % 2 ? TOMATO : MUSTARD, 1, 2, 1, "%d s", s_);
                }
            }
        }
        if (g.grudge) { // a red mark for each, on the other side of the hour
            const int n = tmin(g.grudge, 12);
            const float x0 = cx - 92;
            u.textf(x0, 20, TOMATO, 1, 2, 1, "grudge  +%d%% speed", (int)(g.fury() * 100 - 99.5f));
            for (int i = 0; i < n; i++) {
                float q = g.grudgeT > 0 && i == n - 1 ? 1.5f + .5f * sinf(t * 14) : 1;
                u.rect(x0 - 7 - i * 9, 39 - 2 * q, 6, 7 * q, TOMATO);
            }
        }
        // kills and coins
        u.textf(10, 14,PAPER, 2, 0, 1, "%d", p.kills);
        u.icon(I_COIN, 8, 40, 1, 1, true);
        u.textf(32, 42, MUSTARD, 2, 0, 1, "%d", p.coins);
        // health
        float hx = 14, hy = H - 30, hw = 210;
        float k = p.hp / tmax(1.0f, p.maxHp);
        shown[0] = shown[0] < k ? k : lerpf(k, shown[0], .92f);
        bar(hx, hy, hw, 14, shown[0], V(.95f, .80f, .70f), V(.22f, .10f, .13f));
        u.rect(hx, hy, floorf(hw * clampf(k, 0, 1)), 14, k < .3f && fmodf(t, .5f) < .25f ? V(1, .5f, .4f) : TOMATO);
        u.rect(hx, hy, floorf(hw * clampf(k, 0, 1)), 3, V(1, .52f, .42f));
        u.textf(hx + hw * .5f, hy + 2, WHITE, 1, 1, 1, "%.0f / %.0f", ceilf(tmax(0.0f, p.hp)), p.maxHp);
        // dashes
        for (int i = 0; i < g.st.dashes; i++) {
            float x = hx + 2 + i * 30, y = hy - 13;
            bool on = i < p.dashes;
            u.rect(x - 2, y - 2, 28, 9, INK, .85f);
            float q = on ? 1 : i == p.dashes ? 1 - clampf(p.dashCd / 1.5f, 0, 1) : 0;
            u.rect(x, y, floorf(24 * q), 5, on ? MUSTARD : FADED);
        }
        // what you carry
        float x = cx - (SLOTS * 30) * .5f;
        for (int i = 0; i < SLOTS && g.mode != MD_BOX; i++, x += 30) {
            u.rect(x, H - 62, 27, 27, INK, .55f);
            u.rect(x, H - 32, 27, 27, INK, .55f);
            if (i < (int)g.guns.size()) {
                const WSlot& w = g.guns[i];
                if (w.evo) u.rect(x, H - 62, 27, 27, V(.55f, .35f, .08f), .9f);
                u.icon(WEAPS[w.id].mesh, x + 3, H - 60 - w.kick * 3, 1, 1, true);
                for (int q = 0; q < w.lvl; q++) u.rect(x + 2 + q * 3, H - 38, 2, 2, w.evo ? WHITE : MUSTARD);
            }
            int n = 0;
            for (int q = 0; q < PS_COUNT; q++)
                if (g.pass[q] && n++ == i) {
                    u.icon(PASSES[q].mesh, x + 3, H - 31, 1, 1, true);
                    for (int j = 0; j < g.pass[q]; j++) u.rect(x + 3 + j * 4, H - 8, 3, 2, SKYB);
                }
        }
        // the middle of the screen
        if (g.mode == MD_PLAY) {
            float c2 = H * .5f;
            sights(cx, c2);
            float hk = 1 - clampf(p.hookCd / 2.4f, 0, 1);
            if (!s.scoped(g)) u.arc(cx, c2, 10, 12, 0, 2 * PI * hk, hk >= 1 ? WHITE : FADED, hk >= 1 ? .55f : .8f);
            // who is coming from behind
            struct Side {
                float d;
            } near_[12];
            for (Side& q : near_) q.d = 9;
            for (const Mob& e : g.mobs) {
                if (e.dead) continue;
                vec3 d = delta(e.p, p.pos);
                float L = Game::gap(e, p.pos + V(0, 1, 0)), a = wrapAngle(yawOf(d) - p.yaw);
                if (L > 8 || fabsf(a) < .85f) continue;
                int i = (int)((a + PI) / (2 * PI) * 12) % 12;
                near_[i].d = tmin(near_[i].d, L);
            }
            for (int i = 0; i < 12; i++)
                if (near_[i].d < 8) {
                    float a = (i + .5f) / 12 * 2 * PI - PI, q = 1 - near_[i].d / 8;
                    u.arc(cx, c2, 86, 90 + 5 * q, a - .2f, a + .2f, mix(MUSTARD, TOMATO, q), .25f + .6f * q);
                }
        }
        radar(W - 62, 100);
        if (g.mode == MD_CARDS || g.mode == MD_BOX) return;
        armory(W, H);
        // the boss
        float by = 90;
        for (int i : g.bosses) {
            if (i >= (int)g.mobs.size() || g.mobs[i].dead || g.mobs[i].kind < BOSS0) continue;
            const Mob& e = g.mobs[i];
            float w = tmin(420.0f, W - 420);
            u.text(cx, by, FOES[e.kind].name, WHITE, 2, 1, 1);
            bar(cx - w * .5f, by + 28, w, 9, e.hp / e.max, V(.95f, .35f, .55f), V(.24f, .08f, .16f));
            by += 46;
        }
        // what is being said
        if (g.sayT > 0) {
            float a = smooth(0, .5f, g.sayT);
            int size = u.width(g.say, 4) < W - 60 ? 4 : u.width(g.say, 3) < W - 60 ? 3 : 2;
            u.text(cx, H * .26f, g.say, MUSTARD, size, 1, 1, a, 2);
        }
        if (g.saySmallT > 0) u.text(cx, H * .26f + 50, g.saySmall, PAPER, 1, 1, 1, smooth(0, .4f, g.saySmallT));
        if (g.dare >= 0) {
            if (g.dare == 1)
                snprintf(b, sizeof b, "not a scratch   %.0f s", ceilf(g.dareT));
            else
                snprintf(b, sizeof b, g.dare == 0 ? "stop them  %d / %d   %.0f s" : "pick up gems  %d / %d   %.0f s", g.dareHave, g.dareNeed, ceilf(g.dareT));
            u.sheet(cx - 100, H * .70f, 200, 22, SKYB, 5);
            u.text(cx, H * .70f + 5, b, INK, 1, 1);
        }
        if (g.nearSpot >= 0 && g.mode == MD_PLAY) {
            const Spot& q = g.spots[g.nearSpot];
            if (q.kind == SP_VEND)
                snprintf(b, sizeof b, "E   buy something, %d coins (%d left)", g.vendPrice(), q.state);
            else
                snprintf(b, sizeof b, "E   pick up the phone");
            float w = u.width(b) + 28;
            u.sheet(cx - w * .5f, H * .62f, w, 22, MUSTARD, 6);
            u.text(cx, H * .62f + 5, b, INK, 1, 1);
        }
        // somebody new
        if (g.meet >= 0 && g.meetT > 0) {
            float in = smooth(6, 5.6f, g.meetT) * smooth(0, .4f, g.meetT), x0 = W - 238 * in;
            float y0 = H - 196;
            u.sheet(x0, y0, 222, 74, PAPER, 9, .02f);
            u.tape(x0 + 30, y0, 44, -.3f, MUSTARD);
            u.text(x0 + 12, y0 + 10, FOES[g.meet].name, TOMATO, 2);
            u.para(x0 + 12, y0 + 38, 200, FOES[g.meet].about, INK);
            for (const Mob& e : g.mobs) { // and that is the one
                float x, y;
                if (e.dead || e.id != g.debutId || !project(e.p + V(0, FOES[e.kind].tall * e.size + .45f, 0), x, y)) continue;
                float w = u.width(FOES[e.kind].name) + 16;
                y -= 22 + 3 * sinf(t * 5);
                u.tri(x - 6, y + 17, x + 6, y + 17, x, y + 26, PAPER, in);
                u.sheet(x - w * .5f, y, w, 18, PAPER, 4, 0, in);
                u.text(x, y + 5, FOES[e.kind].name, TOMATO, 1, 1, 0, in);
            }
        }
        // the first two nights somebody explains things
        if (m.nights < 2 && g.now < 80 && g.mode == MD_PLAY) {
            static const char* TIP[10] = { "The slingshot is yours: hold LEFT MOUSE, let go. Everything else fires by itself.", "Aim high. Most of them have a spot they do not like being hit on.", "SPACE jumps, and jumps again in the air. Land on heads.", "SHIFT dashes through anything.",
                                           "RIGHT MOUSE hooks onto walls, roofs and trees.", "CTRL slides downhill. In the air it slams.", "Blue gems are experience. Go get them.", "Stop enough of them yourself and somebody sends you a better gun.", "Lamps, cars, drums, grills: shoot them when there is a crowd.",
                                           "F or the middle button zooms in." };
            int i = (int)(g.now / 8);
            if (i < 10) {
                float w = u.width(TIP[i]) + 28;
                u.sheet(cx - w * .5f, H * .78f, w, 22, PAPER, i);
                u.text(cx, H * .78f + 5, TIP[i], INK, 1, 1);
            }
        }
    }
    void scope(float cx, float cy) {
        const float R = u.H * .45f, W = u.W;
        u.arc(cx, cy, R, W, 0, 2 * PI, V(.01f, .01f, .015f), 1);
        u.arc(cx, cy, R - 5, R, 0, 2 * PI, V(.02f, .02f, .03f), .55f);
        vec3 c = g.hand.aim == 2 ? TOMATO : INK;
        u.rect(cx - R, cy - .5f, R - 7, 1, c), u.rect(cx + 7, cy - .5f, R - 7, 1, c);
        u.rect(cx - .5f, cy - R, 1, R - 7, c), u.rect(cx - .5f, cy + 7, 1, R - 7, c);
        u.rect(cx - R, cy - 2, R * .55f, 4, c), u.rect(cx + R * .45f, cy - 2, R * .55f, 4, c), u.rect(cx - 2, cy + R * .45f, 4, R * .55f, c);
        for (int k = 1; k < 5; k++) u.rect(cx - 4, cy + k * R * .09f, 8, 1, c);
    }
    void sights(float cx, float cy) { // the middle of the screen, for whatever gun is up
        const Hand& h = g.hand;
        const ADef& a = ARMS[h.at];
        vec3 c = h.aim == 2 ? V(1, .40f, .32f) : h.aim == 1 ? MUSTARD : WHITE;
        u.rect(cx - 2, cy - 2, 4, 4, INK, .7f);
        u.rect(cx - 1, cy - 1, 2, 2, c);
        if (h.aim == 2) u.arc(cx, cy, 5, 7, 0, 2 * PI, c, .9f);
        if (h.at == AR_SLING) {
            if (h.draw > 0) u.arc(cx, cy, 15, 19, 0, 2 * PI * h.draw, h.draw >= 1 ? MUSTARD : PAPER, .9f);
        } else if (!s.scoped(g)) {
            float o = floorf(16 + (a.spread * (1 + 1.6f * h.bloom) + .02f * h.kick) * u.H * .7f);
            for (int k = 0; k < 4; k++) {
                float x = k == 0 ? -o - 6 : k == 1 ? o : -1, y = k == 2 ? -o - 6 : k == 3 ? o : -1, w = k < 2 ? 6.0f : 2.0f, hh = k < 2 ? 2.0f : 6.0f;
                u.rect(cx + x - 1, cy + y - 1, w + 2, hh + 2, INK, .55f);
                u.rect(cx + x, cy + y, w, hh, c, .95f);
            }
        }
        if (h.hit > 0) { // got it
            vec3 q = h.hitKind == 2 ? TOMATO : h.hitKind == 1 ? V(1, .55f, .35f) : WHITE;
            float o = 7 + (h.hitKind ? 5 : 3) * (1 - h.hit);
            for (int k = 0; k < 4; k++)
                for (int j = 0; j < (h.hitKind ? 5 : 3); j++) u.rect(floorf(cx + (k & 1 ? 1 : -1) * (o + j * 1.6f)) - 1, floorf(cy + (k & 2 ? 1 : -1) * (o + j * 1.6f)) - 1, 2, 2, q, tmin(1.0f, h.hit * 2));
        }
        if (h.load > 0) { // press again in the light part
            float w = 132, x = floorf(cx - w * .5f), y = floorf(cy + 34), k = 1 - h.load / tmax(.01f, h.loadT);
            u.rect(x - 2, y - 2, w + 4, 11, INK, .85f);
            u.rect(x, y, w, 7, V(.30f, .24f, .30f));
            if (!h.tried) u.rect(floorf(x + w * SWEET0), y, floorf(w * (SWEET1 - SWEET0)), 7, k >= SWEET0 && k <= SWEET1 ? WHITE : LEAF);
            u.rect(floorf(x + w * k) - 1, y - 3, 3, 13, h.tried ? TOMATO : MUSTARD);
        } else if (h.good > 4.2f)
            u.text(cx, cy + 32, "PERFECT", LEAF, 1, 1, 1);
        else if (h.at != AR_SLING && h.mag[h.at] * 4 <= a.mag && h.frenzy <= 0)
            u.textf(cx, cy + 32, TOMATO, 1, 1, 1, "%d left", h.mag[h.at]);
    }
    void armory(float W, float H) { // bottom right: my own guns. under the radar: how zonkers it is getting
        const Hand& h = g.hand;
        char b[64];
        for (int i = 0; i < h.have; i++) {
            float x = W - 14 - (h.have - i) * 32;
            u.rect(x, H - 40, 30, 30, INK, .6f);
            if (i == h.at) u.rect(x, H - 40, 30, 30, MUSTARD, .85f), u.rect(x + 2, H - 38, 26, 26, INK, .75f);
            u.icon(ARMS[i].mesh, x + 5, H - 35, 1, i == h.at ? 1 : .6f, true);
            if (ARMS[i].mag) {
                float k = h.mag[i] / (float)ARMS[i].mag;
                u.rect(x + 3, H - 14, floorf(24 * k), 2, k > .25f ? PAPER : TOMATO);
            }
        }
        float y = H - 66;
        if (h.frenzy > 0)
            u.text(W - 14, y, "no reloading", fmodf(t, .3f) < .15f ? MUSTARD : TOMATO, 2, 2, 1);
        else if (h.at == AR_SLING)
            u.text(W - 14, y + 6, "pockets full of pebbles", PAPER, 1, 2, 1);
        else {
            snprintf(b, sizeof b, " / %d", ARMS[h.at].mag);
            u.text(W - 14, y + 8, b, PAPER, 1, 2, 1);
            u.textf(W - 14 - u.width(b), y, h.mag[h.at] * 4 <= ARMS[h.at].mag ? TOMATO : WHITE, 3, 2, 1, "%d", h.mag[h.at]);
        }
        if (h.have < AR_COUNT) {
            float w = 120, x = W - 14 - w, yy = H - 80;
            if (h.sent)
                u.text(W - 14, yy - 6, "your delivery is out there", fmodf(t, .6f) < .3f ? WHITE : SKYB, 1, 2, 1);
            else {
                u.textf(W - 14, yy - 12, PAPER, 1, 2, 1, "next: %s", ARMS[h.have].name);
                bar(x, yy + 1, w, 4, h.step / (float)tmax(1, ARMS[h.have - 1].need), SKYB, V(.14f, .16f, .26f));
            }
        }
        if (h.style <= 0 && h.frenzy <= 0) return;
        float w = 100, x = W - 14 - w, sy = 156;
        if (h.frenzy > 0) {
            static const vec3 C[4] = { TOMATO, MUSTARD, LEAF, SKYB };
            u.text(W - 14, sy, "ZONKERS!", C[(int)(t * 9) & 3], 3, 2, 1);
            bar(x, sy + 30, w, 5, h.frenzy / 9, C[(int)(t * 9 + 1) & 3], V(.2f, .1f, .2f));
            return;
        }
        vec3 c = h.rank == 0 ? PAPER : h.rank == 1 ? SKYB : h.rank == 2 ? MUSTARD : TOMATO;
        if (h.rank) u.text(W - 14, sy, RANK_SAY[h.rank], c, h.sayT > .9f ? 3 : 2, 2, 1);
        float lo = h.rank ? g.rankNeed(h.rank - 1) : 0;
        bar(x, sy + 30, w, 5, (h.style - lo) / (g.rankNeed(tmin(h.rank, RANKS - 1)) - lo), c, V(.16f, .12f, .18f));
    }
    void radar(float x, float y) {
        const float R = 44, range = 46;
        u.disc(x, y, R + 2, INK, .60f);
        u.arc(x, y, R, R + 2, 0, 2 * PI, PAPER, .55f);
        float c = cosf(g.me.yaw), s_ = sinf(g.me.yaw);
        auto dot_ = [&](vec3 p, float r, vec3 col, bool stay) {
            vec3 d = delta(p, g.me.pos);
            float rx = (d.x * c + d.z * s_) / range * R, ry = (-d.x * s_ + d.z * c) / range * R, L = sqrtf(rx * rx + ry * ry);
            if (L > R - 3) {
                if (!stay) return;
                rx *= (R - 3) / L, ry *= (R - 3) / L;
            }
            u.rect(floorf(x + rx - r), floorf(y + ry - r), r * 2, r * 2, col);
        };
        for (const Mob& e : g.mobs)
            if (!e.dead && e.kind == E_MIMIC && e.alt) dot_(e.p, 3, fmodf(t, .4f) < .2f ? WHITE : MUSTARD, true); // the map believes it too
            else if (!e.dead && e.kind < BOSS0 && !e.elite) dot_(e.p, 1, V(.95f, .42f, .34f), false);
        for (const Spot& q : g.spots) {
            if (q.kind == SP_VEND && q.state) dot_(q.p, 2, V(.95f, .30f, .30f), false), dot_(q.p + V(0, 0, 0), 1, WHITE, false);
            if (q.kind == SP_PHONE && !q.state) dot_(q.p, 2, SKYB, false);
        }
        for (const Mob& e : g.mobs)
            if (!e.dead && (e.elite || e.kind >= BOSS0)) dot_(e.p, e.kind >= BOSS0 ? 4.0f : 3.0f, e.kind >= BOSS0 ? V(1, .3f, .6f) : MUSTARD, true);
        for (const Pick& q : g.picks) {
            if (q.kind == PK_BOX) dot_(q.p, 3, fmodf(t, .4f) < .2f ? WHITE : MUSTARD, true);
            if (q.kind == PK_BURGER) dot_(q.p, 2, V(.4f, .9f, .4f), false);
            if (q.kind == PK_MAGNET) dot_(q.p, 2, V(1, .4f, .9f), false);
            if (q.kind == PK_CASE) dot_(q.p, 4, fmodf(t, .4f) < .2f ? WHITE : SKYB, true);
        }
        u.tri(x, y - 5, x + 4, y + 4, x - 4, y + 4, WHITE, 1);
    }

    static void stepText(const WDef& w, const Step& st, char* o, size_t n) {
        o[0] = 0;
        for (int k = 0; k < 2; k++) {
            char a = k ? st.b : st.a, b[64] = "";
            float x = k ? st.y : st.x;
            int pc = (int)(x * 100 + .5f), i = (int)x;
            if (a == 'd') snprintf(b, sizeof b, "damage +%d%%", pc);
            if (a == 'c') snprintf(b, sizeof b, "ready %d%% sooner", pc);
            if (a == 'r') snprintf(b, sizeof b, "reach and size +%d%%", pc);
            if (a == 't') snprintf(b, sizeof b, "lasts %d%% longer", pc);
            if (a == 'v') snprintf(b, sizeof b, "speed +%d%%", pc);
            if (a == 'p') snprintf(b, sizeof b, "goes through %d more", i);
            if (a == 'n') snprintf(b, sizeof b, "%s more %s%s", i == 1 ? "one" : i == 2 ? "two" : "three", w.unit, i > 1 ? "s" : "");
            if (!b[0]) continue;
            size_t L = strlen(o);
            snprintf(o + L, n - L, "%s%s", L ? "\n" : "", b);
        }
    }
    void cards() {
        const float W = u.W, H = u.H, cw = 178, ch = 250, gap = 16;
        int n = (int)g.cards.size();
        float in = smooth(0, .25f, cardT), x = W * .5f - (n * cw + (n - 1) * gap) * .5f, y = H * .5f - ch * .5f + 6 + (1 - in) * 60;
        cardT += 1 / 60.0f;
        if (lastOwed != g.owed * 100 + g.me.level) lastOwed = g.owed * 100 + g.me.level, cardT = 0, u.open();
        u.text(W * .5f, y - 66, "WHAT HAVE WE HERE", MUSTARD, 4, 1, 1, 1, 2);
        int take_ = -1, kill_ = -1;
        for (int i = 0; i < n; i++, x += cw + gap) {
            const Card& c = g.cards[i];
            bool p, h = u.hot(x, y, cw, ch, p);
            float yy = y - (h ? 7 : 0);
            vec3 band = c.type == 0 ? TOMATO : c.type == 1 ? TEAL : MUSTARD;
            u.sheet(x, yy, cw, ch, h ? mix(PAPER, WHITE, .5f) : PAPER, i * 31 + 3, h ? 0 : (i - (n - 1) * .5f) * .012f);
            u.rect(x + 9, yy + 9, cw - 18, 82, band);
            u.rect(x + 9, yy + 87, cw - 18, 4, mix(band, INK, .35f));
            u.tape(x + cw * .5f, yy + 1, 46, (i & 1 ? .09f : -.12f), V(.93f, .88f, .62f));
            const char *name = "", *what = "";
            char lv[64] = "", desc[160] = "";
            int mesh = I_COIN, pair = -1;
            if (c.type == 0) {
                const WDef& w = WEAPS[c.id];
                const WSlot* s_ = g.gun(c.id);
                name = w.name, mesh = w.mesh, pair = PASSES[w.pair].mesh;
                if (s_) {
                    snprintf(lv, sizeof lv, "LEVEL %d", s_->lvl + 1);
                    stepText(w, w.up[s_->lvl - 1], desc, sizeof desc);
                    what = desc;
                } else
                    snprintf(lv, sizeof lv, "NEW WEAPON"), what = w.what;
            } else if (c.type == 1) {
                const PDef& w = PASSES[c.id];
                name = w.name, mesh = w.mesh, what = w.what;
                for (const WSlot& q : g.guns)
                    if (WEAPS[q.id].pair == c.id) pair = WEAPS[q.id].mesh;
                if (g.pass[c.id])
                    snprintf(lv, sizeof lv, "LEVEL %d", g.pass[c.id] + 1);
                else
                    snprintf(lv, sizeof lv, "NEW JUNK");
            } else if (c.type == 4) {
                name = OVERS[c.id].name, mesh = OVERS[c.id].mesh, what = OVERS[c.id].what;
                snprintf(lv, sizeof lv, "OVERTIME %d", g.over[c.id] + 1);
            } else if (c.type == 2)
                name = "POCKET CHANGE", what = "A few more coins.";
            else
                name = "A BURGER", what = "Heals you some.", mesh = I_BURGER;
            u.icon(mesh, x + cw * .5f - 32 + 3, yy + 20 + 3, 2, 1, false, true);
            u.icon(mesh, x + cw * .5f - 32, yy + 18 - (h ? fabsf(sinf(t * 6)) * 5 : 0), 2);
            u.text(x + cw * .5f, yy + 101, name, INK, 1, 1);
            u.text(x + cw * .5f, yy + 117, lv, band, 1, 1);
            u.para(x + 14, yy + 139, cw - 28, what, INK, 1);
            if (pair >= 0) {
                bool have = c.type == 1 || g.pass[WEAPS[c.id].pair] > 0;
                u.text(x + 14, yy + ch - 26, have ? "goes with your" : "goes well with", FADED);
                u.icon(pair, x + cw - 40, yy + ch - 32, 1, 1, true, !have);
            }
            u.disc(x + 18, yy + 20, 9, PAPER);
            u.textf(x + 18, yy + 15, INK, 1, 1, 0, "%d", i + 1);
            if (p) take_ = i;
            if (h && u.rclick) kill_ = i;
        }
        float by = y + ch + 18, bw = 156;
        char b[64];
        snprintf(b, sizeof b, "reroll (%d)", g.rerolls);
        bool rr = u.button(W * .5f - bw * 1.5f - 14, by, bw, b, SKYB, 1, g.rerolls > 0) || keyR;
        snprintf(b, sizeof b, "skip (%d)", g.skips);
        bool sk = u.button(W * .5f - bw * .5f, by, bw, b, SKYB, 1, g.skips > 0) || keyF;
        snprintf(b, sizeof b, clearing ? "click a card" : "throw out (%d)", g.banishes);
        if (u.button(W * .5f + bw * .5f + 14, by, bw, b, clearing ? TOMATO : SKYB, 1, g.banishes > 0)) clearing = !clearing;
        if (keyN >= 0 && keyN < n) take_ = keyN;
        if (cardT < .55f) return; // no picking by accident: the button was for shooting a moment ago
        if (take_ >= 0 && clearing) kill_ = take_, take_ = -1;
        if (kill_ >= 0) {
            play(g.banish(kill_) ? S_SMASH : S_NO);
            clearing = false;
        } else if (take_ >= 0) {
            play(S_PICK);
            g.choose(take_);
        } else if (rr)
            play(g.reroll() ? S_PLATE : S_NO);
        else if (sk)
            play(g.skip() ? S_WHOOSH : S_NO);
    }
    float cardT = 0, boxT = 0;
    int lastOwed = -1, keyN = -1;
    bool keyR = false, keyF = false, boxOpen = false;
    void boxPage(float dt) {
        if (!boxOpen) boxOpen = true, boxT = 0;
        float was = boxT;
        boxT += dt;
        const float W = u.W, H = u.H, cx = W * .5f;
        int n = (int)g.box.size();
        u.text(cx, H * .16f, "LOST AND FOUND", MUSTARD, 4, 1, 1, 1, 2);
        float sh = boxT < 1 ? sinf(boxT * 60) * 5 * boxT : 0;
        for (int i = 0; i < 14; i++) { // light coming out
            float a = i * PI / 7 + t * .5f, q = smooth(.9f, 1.3f, boxT) * 420;
            u.tri(cx, H * .60f, cx + sinf(a - .07f) * q, H * .60f + cosf(a - .07f) * q, cx + sinf(a + .07f) * q, H * .60f + cosf(a + .07f) * q, i & 1 ? MUSTARD : V(1, .55f, .3f), .18f);
        }
        u.icon(I_BOX, cx - 64 + sh, H * .60f - 40, 4);
        float w = 170, x = cx - (n * w + (n - 1) * 14) * .5f;
        for (int i = 0; i < n; i++, x += w + 14) {
            float q = smooth(1 + i * .35f, 1.35f + i * .35f, boxT);
            if (q <= 0) continue;
            if (was < 1 + i * .35f) play(g.box[i].evo ? S_EVOLVE : S_PICK);
            const BoxItem& b = g.box[i];
            float y = lerpf(H * .5f, H * .28f, q);
            u.sheet(x, y, w, 118, b.evo ? MUSTARD : PAPER, i + 60);
            int mesh = b.type ? PASSES[b.id].mesh : WEAPS[b.id].mesh;
            u.icon(mesh, x + w * .5f - 32, y + 8, 2);
            u.text(x + w * .5f, y + 78, b.evo ? WEAPS[b.id].evo : b.type ? PASSES[b.id].name : WEAPS[b.id].name, INK, 1, 1);
            if (b.evo)
                u.textf(x + w * .5f, y + 94, TOMATO, 1, 1, 0, "was: %s", WEAPS[b.id].name), u.para(x, y + 124, w, WEAPS[b.id].evoWhat, WHITE, 1, 1, true, 1);
            else
                u.textf(x + w * .5f, y + 94, TEAL, 1, 1, 0, "LEVEL %d", b.type ? g.pass[b.id] : g.gun(b.id) ? g.gun(b.id)->lvl : 1);
        }
        if (boxT > 1) u.textf(cx, H * .60f + 92, MUSTARD, 2, 1, 1, "and %d coins", g.boxCoins);
        if (boxT > 1.1f + n * .35f && u.button(cx - 80, H - 58, 160, "TAKE IT", LEAF)) {
            boxOpen = false;
            g.closeBox();
            if (g.owed > 0) g.deal(), g.mode = MD_CARDS;
        }
    }

    // ---------------------------------------------------------------- around a night
    void purse(float x, float y) {
        u.icon(I_COIN, x - 26, y - 3, 1, 1, true);
        u.textf(x, y, MUSTARD, 2, 0, 1, "%d", m.coins);
    }
    void logo(float x, float y, int size) {
        static const char* L = "ZONKERS";
        static const vec3 C[7] = { TOMATO, MUSTARD, PAPER, SKYB, MUSTARD, V(.95f, .55f, .68f), PAPER };
        for (int i = 0; L[i]; i++) {
            char b[2] = { L[i], 0 };
            float k = sinf(t * 2.2f + i * .9f) * size * .5f + ((i * 5) % 4 - 1.5f) * size * .7f;
            u.text(x + size * .8f, y + k + size * .9f, b, INK, size, 0, 1, .55f);
            u.text(x, y + k, b, C[i], size, 0, 1);
            x += u.width(b, size) + size * .9f;
        }
    }
    void title() {
        const float H = u.H;
        logo(46, H * .10f, 8);
        u.text(52, H * .10f + 92, "an endless night in the suburbs", PAPER, 2, 0, 1);
        static const char* N[7] = { "GO OUT", "THE SHED", "CHORES", "FIELD GUIDE", "HOW TO", "OPTIONS", "QUIT" };
        static const int P[7] = { PG_PEOPLE, PG_SHED, PG_CHORES, PG_GUIDE, PG_HELP, PG_OPTIONS, -1 };
        float y = H * .10f + 138;
        for (int i = 0; i < 7; i++, y += 39)
            if (u.button(52 + (i % 3) * 5, y, i ? 190.0f : 220.0f, N[i], i ? PAPER : MUSTARD)) {
                play(S_PICK);
                if (P[i] < 0)
                    wantQuit = true;
                else {
                    back = PG_TITLE;
                    go(P[i]);
                    return;
                }
            }
        purse(u.W - 110, 16);
        if (m.nights) u.textf(u.W - 14, H - 24, PAPER, 1, 2, 1, "%d night%s, %d things stopped", m.nights, m.nights == 1 ? "" : "s", m.kills);
    }
    bool backButton() {
        bool b = u.button(28, u.H - 46, 110, "BACK", PAPER);
        if (b) play(S_WHOOSH);
        return b;
    }
    void people() {
        const float W = u.W;
        u.text(W * .5f, 20, "WHO IS STILL UP?", MUSTARD, 4, 1, 1, 1, 2);
        purse(W - 110, 16);
        const float cw = 168, ch = 168, x0 = W * .5f - (4 * cw + 3 * 14) * .5f;
        for (int i = 0; i < CHARS; i++) {
            const CDef& c = PEOPLE[i];
            float x = x0 + (i % 4) * (cw + 14) + (i / 4) * (cw + 14) * .5f, y = 80 + (i / 4) * (ch + 16);
            bool p, have = m.person[i], h = u.hot(x, y, cw, ch, p), sel = person == i && have;
            u.sheet(x, y - (h ? 4 : 0), cw, ch, have ? (sel ? mix(PAPER, MUSTARD, .55f) : PAPER) : mix(PAPER, FADED, .6f), i + 90, (i % 3 - 1) * .01f);
            float yy = y - (h ? 4 : 0);
            u.icon(WEAPS[c.weapon].mesh, x + cw * .5f - 32, yy + 8, 2, 1, false, !have);
            u.text(x + cw * .5f, yy + 78, c.name, INK, 1, 1);
            u.para(x + 10, yy + 95, cw - 20, have ? c.what : c.how, have ? GRAPE : TOMATO, 1);
            if (!p) continue;
            if (have) {
                person = i;
                play(S_PICK);
                go(PG_PLACES);
                return;
            }
            if (c.cost && m.coins >= c.cost) {
                m.coins -= c.cost;
                m.person[i] = true;
                wantSave = true;
                play(S_BUY);
            } else
                play(S_NO);
        }
        if (backButton()) go(PG_TITLE);
    }
    void places() {
        const float W = u.W;
        u.text(W * .5f, 20, "WHERE TO?", MUSTARD, 4, 1, 1, 1, 2);
        const float cw = tmin(290.0f, (W - 60) / 3), ch = 150, x0 = W * .5f - (3 * cw + 2 * 14) * .5f;
        static const vec3 C[6] = { V(.45f, .66f, .32f), V(.76f, .42f, .30f), V(.24f, .46f, .34f), V(.52f, .50f, .54f), V(.40f, .36f, .66f), V(.70f, .50f, .40f) };
        for (int i = 0; i < STAGES; i++) {
            const SDef& c = PLACES[i];
            float x = x0 + (i % 3) * (cw + 14), y = 84 + (i / 3) * (ch + 18);
            bool p, have = m.place[i], h = u.hot(x, y, cw, ch, p);
            float yy = y - (h ? 4 : 0);
            u.sheet(x, yy, cw, ch, have ? PAPER : mix(PAPER, FADED, .6f), i + 130, (i % 2 ? .01f : -.01f));
            stamp(x + 10, yy + 10, cw - 20, 62, i, have ? C[i] : FADED);
            u.text(x + 14, yy + 80, c.name, INK, u.width(c.name, 2) < cw - 24 ? 2 : 1);
            u.text(x + 14, yy + 106, have ? c.what : c.how, have ? GRAPE : TOMATO);
            char b[64];
            int best = (int)m.best[i];
            if (have) {
                snprintf(b, sizeof b, "danger +%d%%  coins +%d%%", (int)(c.hard * 100 - 99.5f), (int)(c.pay * 100 - 99.5f));
                u.text(x + 14, yy + 124, i ? b : "a good place to start", FADED);
                if (best) u.textf(x + cw - 14, yy + 106, m.dawn[i] ? TOMATO : GRAPE, 1, 2, 0, m.wave[i] ? "best %d:%02d, wave %d" : "best %d:%02d", best / 60, best % 60, m.wave[i]);
            }
            if (!p) continue;
            if (have) {
                place = i;
                play(S_GONG);
                startNight();
                return;
            }
            play(S_NO);
        }
        if (backButton()) go(PG_PEOPLE);
    }
    void stamp(float x, float y, float w, float h, int i, vec3 c) { // a skyline cut from paper
        u.rect(x, y, w, h, mix(c, V(.16f, .14f, .34f), .55f));
        u.disc(x + w - 28, y + 20, 11, V(.98f, .92f, .72f));
        for (int k = 0; k < 13; k++) {
            float q = (hash2(k, i, 8) & 255) / 255.0f, bw = w / 13, bx = x + k * bw, tall = i == 0 ? 12 + q * 8 : i == 1 ? 18 + q * 14 : i == 2 ? 14 + q * 24 : i == 3 ? 12 + q * 34 : i == 4 ? 20 + q * 34 : 10 + q * 36, by = y + h;
            vec3 d = mix(c, INK, .25f + .3f * (k % 3) * .5f);
            if (i == 2 || i == 5)
                u.tri(bx - 4, by, bx + bw + 4, by, bx + bw * .5f, by - tall, d, 1);
            else {
                u.rect(bx, by - tall, i == 3 && k % 3 == 0 ? 6 : bw - 1, tall, d);
                if (i < 2) u.tri(bx - 2, by - tall, bx + bw + 1, by - tall, bx + bw * .5f, by - tall - 8, mix(d, TOMATO, .4f), 1);
                for (int j = 0; j < (int)(tall / 9); j++)
                    if (hash2(k, j, i) % 3 == 0) u.rect(bx + 4 + (j % 2) * 6, by - tall + 4 + j * 8, 3, 4, MUSTARD);
            }
        }
    }
    int shedAt = 0;
    int perkCost(int i) const { return (int)(PERKS[i].cost * 1.3f * powf(PERKS[i].grow, (float)m.perk[i]) / 5 + .5f) * 5; }
    void shed() {
        const float W = u.W, H = u.H;
        u.text(W * .5f, 18, "THE SHED", MUSTARD, 4, 1, 1, 1, 2);
        u.text(W * .5f, 62, "what goes in here stays in here", PAPER, 1, 1, 1);
        purse(W - 110, 16);
        const int cols = 8;
        const float cw = 84, ch = 92, x0 = W * .5f - (cols * cw + (cols - 1) * 8) * .5f;
        for (int i = 0; i < K_COUNT; i++) {
            const KDef& k = PERKS[i];
            int row = i / cols;
            float x = x0 + (i % cols) * (cw + 8) + (row == 2 ? (cw + 8) : 0), y = 86 + row * (ch + 10);
            bool p, h = u.hot(x, y, cw, ch, p), full = m.perk[i] >= k.max;
            if (h) shedAt = i;
            int cost = perkCost(i);
            u.sheet(x, y - (h ? 4 : 0), cw, ch, full ? mix(PAPER, LEAF, .45f) : h ? mix(PAPER, WHITE, .5f) : m.coins >= cost ? PAPER : mix(PAPER, FADED, .35f), i + 200);
            float yy = y - (h ? 4 : 0);
            u.icon(k.mesh, x + cw * .5f - 16, yy + 8);
            float pw = (float)k.max * 10;
            for (int j = 0; j < k.max; j++) {
                u.rect(x + cw * .5f - pw * .5f + j * 10, yy + 48, 8, 8, INK);
                u.rect(x + cw * .5f - pw * .5f + j * 10 + 2, yy + 50, 4, 4, j < m.perk[i] ? MUSTARD : FADED);
            }
            if (full)
                u.text(x + cw * .5f, yy + 66, "all of it", TEAL, 1, 1);
            else
                u.textf(x + cw * .5f, yy + 66, m.coins >= cost ? TOMATO : FADED, 1, 1, 0, "%d", cost);
            if (!p) continue;
            if (!full && m.coins >= cost) {
                m.coins -= cost;
                m.perk[i]++;
                wantSave = true;
                play(S_BUY);
            } else
                play(S_NO);
        }
        const KDef& k = PERKS[shedAt];
        u.sheet(W * .5f - 250, H - 112, 500, 54, PAPER, 77);
        u.text(W * .5f, H - 106, k.name, TOMATO, 2, 1);
        u.textf(W * .5f, H - 80, INK, 1, 1, 0, "%s   (%d of %d)", k.what, m.perk[shedAt], k.max);
        int spent = 0;
        for (int i = 0; i < K_COUNT; i++)
            for (int j = 0; j < m.perk[i]; j++) spent += (int)(PERKS[i].cost * 1.3f * powf(PERKS[i].grow, (float)j) / 5 + .5f) * 5;
        if (u.button(W - 210, H - 46, 182, "TAKE IT ALL BACK", PAPER, 1, spent > 0)) {
            m.coins += spent;
            memset(m.perk, 0, sizeof m.perk);
            wantSave = true;
            play(S_COIN);
        }
        if (backButton()) go(PG_TITLE);
    }
    void chores() {
        const float W = u.W;
        u.text(W * .5f, 18, "CHORES", MUSTARD, 4, 1, 1, 1, 2);
        const float cw = tmin(306.0f, (W - 28) / 3), ch = 36, x0 = W * .5f - cw * 1.5f - 6;
        int n = 0;
        for (int i = 0; i < H_COUNT; i++) {
            float x = x0 + (i % 3) * (cw + 6), y = 62 + (i / 3) * (ch + 5);
            bool d = m.chore[i];
            n += d;
            u.sheet(x, y, cw, ch, d ? mix(PAPER, LEAF, .35f) : PAPER, i + 300);
            u.rect(x + 9, y + 8, 15, 15, INK);
            u.rect(x + 11, y + 10, 11, 11, PAPER);
            if (d) u.text(x + 11, y + 5, "x", TOMATO, 2);
            u.text(x + 34, y + 4, CHORES[i].name, d ? TEAL : INK);
            u.text(x + 34, y + 19, CHORES[i].what, FADED);
            u.textf(x + cw - 10, y + 4, d ? FADED : TOMATO, 1, 2, 0, "%d", CHORES[i].pay);
        }
        u.textf(W * .5f, u.H - 34, PAPER, 2, 1, 1, "%d of %d", n, (int)H_COUNT);
        if (backButton()) go(PG_TITLE);
    }
    void studio(int w, int h) {
        f.air = airStudio();
        f.ground = f.grass = false;
        float tall = FOE_TALL[guide], wide = tmax(foeWide(guide), tall * 1.05f), dist = tmax(tall, wide * .8f) * 1.75f;
        float side = dist * .36f;
        bool flies = hovers(guide);
        s.look(f, V(100 + side, tall * .5f + dist * .10f, 100 + dist), 0, -.09f, 0, .95f, w, h);
        Puppet p = {};
        p.kind = guide;
        p.size = 1;
        p.pos = V(100, flies ? tall * (guide == E_BOOMLOON ? .8f : .45f) : 0, 100);
        p.yaw = PI + sinf(t * .5f) * .9f;
        p.t = t;
        p.walk = t * (guide >= BOSS0 ? 2.0f : 5.0f);
        p.act = tmax(0.0f, sinf(t * .8f)) * .8f;
        p.n = 3;
        p.fat = .5f + .5f * sinf(t * .7f);
        p.alt = guide == E_SLOUCH && p.act > .6f;
        if (guide == E_MIMIC) p.alt = fmodf(t, 5) < 1.6f;
        if (m.seen[guide]) s.D.creature(f, p, 30);
    }
    void guidePage() {
        const float W = u.W, H = u.H;
        u.text(W - 30, 18, "FIELD GUIDE", MUSTARD, 4, 2, 1, 1, 2);
        const FDef& d = FOES[guide];
        bool seen = m.seen[guide] > 0;
        float x = W - 380;
        u.sheet(x, H * .30f, 350, 196, PAPER, 11, .01f);
        u.tape(x + 60, H * .30f, 60, -.2f, MUSTARD);
        u.text(x + 18, H * .30f + 16, seen ? d.name : "?", TOMATO, u.width(d.name, 3) < 314 ? 3 : 2);
        u.para(x + 18, H * .30f + 58, 314, seen ? d.about : "You have not met this one. It has probably seen you.", INK);
        if (seen) {
            const char* L[3] = { "TOUGH", "FAST", "MEAN" };
            float v[3] = { logf(d.hp / 5) / 8.3f, d.speed / 11, d.dmg / 34 };
            for (int i = 0; i < 3; i++) {
                float y = H * .30f + 112 + i * 18;
                u.text(x + 18, y, L[i], GRAPE);
                u.rect(x + 80, y, 160, 9, mix(PAPER, FADED, .5f));
                u.rect(x + 80, y, floorf(160 * clampf(v[i], .05f, 1)), 9, i == 0 ? TEAL : i == 1 ? MUSTARD : TOMATO);
            }
            u.textf(x + 18, H * .30f + 170, FADED, 1, 0, 0, "met %d time%s", m.seen[guide], m.seen[guide] == 1 ? "" : "s");
        }
        if (u.button(x, H * .30f + 214, 90, "<", MUSTARD)) guide = (guide + E_COUNT - 1) % E_COUNT, play(S_WHOOSH);
        u.textf(x + 175, H * .30f + 222, PAPER, 2, 1, 1, "%d / %d", guide + 1, (int)E_COUNT);
        if (u.button(x + 260, H * .30f + 214, 90, ">", MUSTARD)) guide = (guide + 1) % E_COUNT, play(S_WHOOSH);
        if (backButton()) go(PG_TITLE);
    }
    void options() {
        const float W = u.W;
        u.text(W * .5f, 24, "OPTIONS", MUSTARD, 4, 1, 1, 1, 2);
        struct Row {
            const char* name;
            int* v;
            int lo, hi, step;
        } R[9] = { { "Sound", &cfg.volume, 0, 100, 10 }, { "Music", &cfg.music, 0, 100, 10 }, { "Mouse speed", &cfg.sens, 5, 200, 5 }, { "Field of view", &cfg.fov, 70, 120, 5 }, { "Shaking", &cfg.shake, 0, 100, 25 },
                   { "Damage numbers", &cfg.numbers, 0, 1, 1 }, { "Sharpness", &cfg.lines, 540, 1080, 180 }, { "Full screen", &cfg.fullscreen, 0, 1, 1 }, { "Wait for the screen", &cfg.vsync, 0, 1, 1 } };
        float x = W * .5f - 230, y = 82;
        u.sheet(x, y, 460, 9 * 38 + 16, PAPER, 12);
        for (int i = 0; i < 9; i++) {
            float yy = y + 14 + i * 38;
            u.text(x + 24, yy + 6, R[i].name, INK, 2);
            char b[32];
            if (R[i].hi == 1)
                snprintf(b, sizeof b, "%s", *R[i].v ? "yes" : "no");
            else
                snprintf(b, sizeof b, "%d", *R[i].v);
            u.text(x + 356, yy + 6, b, TOMATO, 2, 1);
            int d = 0;
            if (u.button(x + 290, yy, 30, "<", MUSTARD, 1)) d = -1;
            if (u.button(x + 396, yy, 30, ">", MUSTARD, 1)) d = 1;
            if (d) {
                int n = *R[i].v + d * R[i].step;
                if (R[i].hi == 1) n = !*R[i].v;
                n = tmin(R[i].hi, tmax(R[i].lo, n));
                *R[i].v = n;
                freshCfg = wantSave = true;
                play(S_PICK);
            }
        }
        if (backButton()) go(back);
    }
    void help() {
        const float W = u.W;
        u.text(W * .5f, 24, "HOW TO", MUSTARD, 4, 1, 1, 1, 2);
        static const char* K[12][2] = { { "W A S D", "run" }, { "LEFT MOUSE", "your own gun. The slingshot: hold, then let go" }, { "R", "reload. Press again in the green part: done at once" }, { "F or MIDDLE MOUSE", "zoom in" }, { "SPACE","jump, and once more in the air" }, { "SHIFT", "dash straight through anything" }, { "RIGHT MOUSE", "hook onto walls, roofs, trees. Hold to reel in" }, { "CTRL or C", "slide on the ground, slam from the air" },
                                       { "E", "vending machines and ringing phones" }, { "1 2 3 4, WHEEL", "change guns. When there are cards: take one" }, { "R / F", "when there are cards: reroll, skip" }, { "ESC", "stop for a second" } };
        float x = W * .5f - 310, y = 72;
        u.sheet(x, y, 620, 412, PAPER, 13);
        for (int i = 0; i < 12; i++) {
            u.text(x + 160, y + 14 + i * 17, K[i][0], TOMATO, 1, 2);
            u.text(x + 180, y + 14 + i * 17, K[i][1], INK);
        }
        u.para(x + 24, y + 228, 572,
               "You aim one gun yourself; the rest of what you carry fires by itself. Pick up gems, choose something, last as long as you can. It never ends: every sunrise pays, and every night is worse than the one before.\n"
               "Stop enough of them by hand and a better gun comes down on a balloon: revolver, hunting rifle, MP9. Every one of them has a weak spot, mostly at the top.\n"
               "Street lamps, drums, grills, hydrants and parked cars can be shot too, and it is best done in company.\n"
               "A weapon at level 8 turns into its best self when you open a LOST AND FOUND box while carrying the junk that goes with it. Whoever wears a crown has a box.\n"
               "They come in waves. Clear one and there are coins, a moment of quiet, and every fifth time a box. Leave one standing for too long and they start a grudge: everybody gets faster, until you clear waves again. Red circles are where something lands.\n"
               "Coins go to the shed, and the shed is forever.",
               INK);
        if (backButton()) go(back);
    }
    void pause() {
        const float W = u.W, H = u.H;
        u.text(W * .5f, 40, "HOLD ON", MUSTARD, 6, 1, 1, 1, 3);
        static const char* N[4] = { "KEEP GOING", "OPTIONS", "HOW TO", "GO HOME" };
        for (int i = 0; i < 4; i++)
            if (u.button(W * .5f - 320, H * .34f + i * 46, 210, N[i], i == 3 ? TOMATO : PAPER)) {
                play(S_PICK);
                back = PG_PAUSE;
                if (i == 0) go(PG_PLAY);
                if (i == 1) go(PG_OPTIONS);
                if (i == 2) go(PG_HELP);
                if (i == 3) finish();
                return;
            }
        gearList(W * .5f - 70, H * .32f);
    }
    void gearList(float x, float y) {
        u.sheet(x, y, 400, 278, PAPER, 21);
        for (int i = -1; i < (int)g.guns.size(); i++) {
            const WSlot& w = i < 0 ? g.handW : g.guns[i];
            float yy = y + 12 + (i + 1) * 26;
            u.icon(i < 0 ? ARMS[g.hand.at].mesh : WEAPS[w.id].mesh, x + 10, yy, 1, 1, true);
            u.text(x + 38, yy + 5, i < 0 ? ARMS[g.hand.at].name : w.evo ? WEAPS[w.id].evo : WEAPS[w.id].name, w.evo ? TOMATO : INK);
            if (i < 0)
                u.textf(x + 226, yy + 5, TEAL, 1, 1, 0, "%d by hand", g.hand.kills);
            else
                u.textf(x + 226, yy + 5, TEAL, 1, 1, 0, w.evo ? "best" : "level %d", w.lvl);
            char b[32];
            if (w.dealt >= 10000)
                snprintf(b, sizeof b, "%.1fk", w.dealt / 1000);
            else
                snprintf(b, sizeof b, "%.0f", w.dealt);
            u.text(x + 386, yy + 5, b, GRAPE, 1, 2);
        }
        u.text(x + 386, y + 200, "damage done", FADED, 1, 2);
        if (g.overs()) u.textf(x + 14, y + 200, TEAL, 1, 0, 0, "overtime cards: %d", g.overs());
        int n = 0, all = 0;
        for (int i = 0; i < PS_COUNT; i++) all += g.pass[i] > 0;
        float gap = all > 1 ? tmin(62.0f, floorf(344.0f / (all - 1))) : 62;
        for (int i = 0; i < PS_COUNT; i++)
            if (g.pass[i]) {
                float xx = x + 12 + n++ * gap;
                u.icon(PASSES[i].mesh, xx, y + 220);
                u.textf(xx + 16, y + 256, TEAL, 1, 1, 0, "%d", g.pass[i]);
            }
    }
    void over() {
        const float W = u.W, H = u.H;
        u.text(W * .5f, 22, g.mode == MD_DEAD ? "YOU WENT ZONKERS" : "HOME AGAIN", g.mode == MD_DEAD ? TOMATO : MUSTARD, u.W > 900 ? 6 : 4, 1, 1, 1, 3);
        char b[128], c[200];
        if (g.mode == MD_DEAD && g.killer >= 0 && g.grudge)
            snprintf(b, sizeof b, "%s got you, with a grudge (+%d%% speed)", FOES[g.killer].name, (int)(g.fury() * 100 - 99.5f));
        else if (g.mode == MD_DEAD && g.killer >= 0)
            snprintf(b, sizeof b, "%s got you", FOES[g.killer].name);
        else if (g.mode == MD_DEAD)
            snprintf(b, sizeof b, "That was a car. You stood next to it.");
        else
            snprintf(b, sizeof b, "Locked the door. Twice.");
        bool record = g.now > g.bestWas;
        if (record)
            snprintf(c, sizeof c, "%s   LONGEST YET", b);
        else
            snprintf(c, sizeof c, "%s   longest here: %d:%02d", b, (int)g.bestWas / 60, (int)g.bestWas % 60);
        u.text(W * .5f, 86, c, record ? MUSTARD : PAPER, 1, 1, 1);
        float x = W * .5f - 330, y = 112;
        u.sheet(x, y, 236, 278, PAPER, 22);
        char ck[48];
        snprintf(ck, sizeof ck, "%d:%02d, %s %d", (int)g.now / 60, (int)g.now % 60, g.day() ? "day" : "night", g.lap() + 1);
        const char* L[7] = { "lasted", "level", "stopped", "coins", "heads stomped", "damage taken", "waves cleared" };
        for (int i = 0; i < 7; i++) {
            float yy = y + 12 + i * 21;
            u.text(x + 14, yy, L[i], INK);
            if (i == 0) u.text(x + 222, yy, ck, TOMATO, 1, 2);
            if (i == 6) {
                u.textf(x + 222, yy, TOMATO, 1, 2, 0, "%d of %d", g.clears, g.wave);
                break;
            }
            int v = i == 1 ? g.me.level : i == 2 ? g.me.kills : i == 3 ? g.me.coins : i == 4 ? g.stomps : (int)g.dealtMe;
            if (i) u.textf(x + 222, yy, TOMATO, 1, 2, 0, "%d", v);
        }
        int n = 0;
        for (int i = 0; i < H_COUNT; i++)
            if (g.newChore[i] && n < 5) u.textf(x + 14, y + 166 + n++ * 15, TEAL, 1, 0, 0, "done: %s", CHORES[i].name);
        if (!n) u.text(x + 14, y + 166, "no new chores done", FADED);
        gearList(x + 260, y);
        float by = H - 100;
        if (u.button(W * .5f - 100, by, 200, "ONCE MORE", LEAF)) {
            play(S_GONG);
            startNight();
            return;
        }
        if (u.button(W * .5f + 130, by, 200, "THE SHED", PAPER)) {
            play(S_PICK);
            leave(PG_SHED);
            return;
        }
        if (u.button(W * .5f - 70, by + 44, 140, "HOME", PAPER)) {
            play(S_PICK);
            leave(PG_TITLE);
        }
        purse(W - 110, H - 40);
    }
    void leave(int p) {
        g.mode = MD_PLAY;
        g.mobs.clear();
        g.bosses.clear();
        fade = .6f;
        titleYaw = g.me.yaw;
        go(p);
    }
    void escape() {
        if (page == PG_PLAY && (g.mode == MD_PLAY || g.mode == MD_CARDS)) {
            back = PG_PAUSE;
            go(PG_PAUSE);
        } else if (page == PG_PAUSE)
            go(PG_PLAY);
        else if (page == PG_OPTIONS || page == PG_HELP)
            go(back);
        else if (page == PG_PLACES)
            go(PG_PEOPLE);
        else if (page != PG_TITLE && page != PG_PLAY && page != PG_OVER)
            go(PG_TITLE);
    }
};
