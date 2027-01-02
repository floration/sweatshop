// app.h - you: keys to wishes, the camera, the deployment map, the marks on the glass, the menus.
#pragma once
#include "scene.h"
#include "ui.h"
#include "keys.h"
#include <string>
#include <functional>

struct Cfg {
    int key[KB_COUNT], aimSens = 100, holdAim = 1, holdRun = 1, holdCrouch = 1, fps = 0;
    float feel[FEELS]; // as Game::feel
    Cfg() {
        for (int i = 0; i < KB_COUNT; i++) key[i] = BIND[i].key;
        for (int i = 0; i < FEELS; i++) feel[i] = KNOB[i].set[FP_STANDARD];
        for (int i = 0; i < JOBS; i++) with[i][0] = i, with[i][1] = KD_CARBINE, with[i][2] = KD_LIGHT, gad[i][0] = gad[i][1] = -1;
    }
    int volume = 80, music = 50, sens = 100, fov = 90, invert = 0, fullscreen = 0, vsync = 1, crew = 1, credits = 0, ups = 0, army = 3000; // army: fighters on each side
    // of each of the 81 guns: how far its five parts are, as a number to the base 6; and its skins: bits 0 to 19 which are yours, from 20 the one it wears, 25 the gun itself
    int arms[KITS] = {}, looks[KITS] = {}, ammo = 0;
    int with[JOBS][3];          // the kinds of gun each class takes along: its own or its second one, one for everybody, a pistol
    int gad[JOBS][2], job = J_MEDIC; // the gadgets of each class, -1: gad0 and gad1, from when all classes had the same. The class you start as
    int xp = 0, parts = 0, sight = 0, barrel = 0, best = 0, minutes = 0, taught = 0; // parts: which are bought. taught: how far the first lessons got
    int all[8] = {}, todo[3] = {};                                                   // all: as Game::tally, but for ever. todo: kind, need and have in one number
    // ---- the classes, the vehicles, and what comes after level 50
    int call0 = B_SCAN, call1 = B_POD, gad0 = GD_FRAG, gad1 = GD_SMOKE,second = J_MEDIC, prestige = 0, goldLeft = 0, gore = 1, work = W_LOW, started = 0; // started: the war has begun
    int jobArmy[JOBS] = {}, craftArmy[MACHINES] = {};        // bits: the other armies' versions you have bought
    int jobLook[JOBS] = {}, craftLook[CREWS * MACHINES] = {}; // as `looks`: which are yours, from bit 24 on the one that is worn
    int vparts[MACHINES] = {}, perk[PICKS] = {}, counts[COUNTS] = {}, mates[MATES] = { J_MEDIC, J_HEAVY, J_ENGI, J_JUMP, J_RIFLE };
    int finals = 0, finalOn = 0, wrecks[9] = {}, tagCount = 0, tagN[24] = {}, tagT[24] = {}; // final skins: bought, worn. Trophies: giants, and the last name tags (who, and in which battle)
    // the war over ten maps: who holds which base (two bits each), and what it has come to
    int warMap = MAP_1, warHold[MAPS] = {}, warNo = 1, warClock = 9 * 60, warScore = 0 /* ten-second steps of this war so far */, warBattles = 0, warMinutes = 0, warKills = 0, warDeaths = 0, warFell = 0, warLog[48] = {}, warLogN = 0; // warLog: four numbers for every war that is over
    int score = 0, scoreN = 0; // your WAR score times 100, and over how many battles
};
enum { PG_TITLE, PG_PLAY, PG_SETTINGS, PG_UPGRADES, PG_RECORD, PG_WAR, PG_GARAGE, PG_BARRACKS, PG_REPORT, PG_TROPHIES };
static const int ARMY_LO = 100, ARMY_HI = 100000; // fighters on each side: from a skirmish to a slideshow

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
    int offered = -2; // the base the game proposes to arrive at, as long as you have not clicked one yourself
    int owners[SITES], page = PG_TITLE, from = PG_TITLE, job = J_MEDIC, pick = -1, ride = -1, lives = 0, seen[8] = {};
    float played = 0;
    bool quit = false, save = false, cfgDirty = false, paused = false, mapOpen = false, watch = true, newMap = true, mapSent = false, playing = false, tapFire = false, tapJump = false, hush = false;
    double cost[3] = {}; // milliseconds spent on the war, on posing it and on the interface: for the speed test
    int ticks = 0;
    float time = 0, acc = 0, yaw = 0, pitch = 0, fovNow = 90, camD = 0, warm = 0, lowT = 0, climb = 0, drift = 0; // climb, drift: how far the recoil has moved your aim and not yet given back
    Ctl my;

    // ---- getting ready
    void init(Renderer* r, World* world, models::Builder* m) {
        R = r, w = world, mb = m;
        makeShapes(*m);
        Stage::crowd(*m);
        R->setModels(*m);
        m->sheet = std::vector<Sheet>(); // the card has them now
        buildLand();
        letters.load();
        makeMap();
        for (int& o : owners) o = -2;
        f.clear();
    }
#include "ground.inl"
#include "campaign.inl"
#include "tutor.inl"
#include "hall.inl"
    void title() {
        page = PG_TITLE, paused = mapOpen = playing = false, watch = true, bunk = cfg.job;
        g.quiet = g.range = g.peace = false, g.tutor = g.weather = -1, hall = false;
        if (blocks) w->cut(blocks), blocks = 0;
        const int war = cfg.warNo;
        if (cfg.started) endWar(); // the other maps may have decided it while you were fighting
        if (cfg.warNo != war) warNote = warEnd;
        aimTarget(), back = -1;
        shape(false);
        g.start(*w, 777, tmin(cfg.army, 1500), -1); // only scenery: never more than the menu can carry
        newMap = true;
    }
    int back = -1;          // a page that sent you to another one, -1 for none: the way back leads there first, then to `from`
    int xp0 = 0, paid = 0;  // your points when this battle began, and the credits it has brought
    // ---- the testing range: no war, only targets and every number of how a gun feels
    bool panel = true;
    float copied = 0;
    size_t blocks = 0; // how many the basin has without the walls of the range
    void openRange() {
        g.quiet = false, g.range = true, g.rangeShoot = g.peace = false, g.tutor = -1, hall = false;
        if (g.rangeGun < 0) g.rangeGun = G_RIFLE0 + cfg.crew;
        if (blocks) w->cut(blocks);
        blocks = w->box.size();
        g.start(*w, 4242, 24, cfg.crew);
        for (const Hurdle& o : HURDLE) // the walls to climb are only there while you are
            for (int i = 0; i < o.n; i++) {
                const Block& b = o.b[i];
                const float co = cosf(g.rangeYaw), si = sinf(g.rangeYaw);
                w->addBox({ g.rangeSpot(o.far_, o.side) + V(b.x * co + b.z * si, b.y, -b.x * si + b.z * co), V(b.w, b.h, b.d) * .5f, g.rangeYaw, co, si, false });
            }
        arm(), page = PG_PLAY, paused = mapOpen = false, playing = panel = true, watch = false, newMap = true, lives = 1, my = Ctl();
        backToRange();
    }
    void backToRange() {
        g.rise(g.me, g.rangeAt, g.rangeYaw, J_MEDIC);
        yaw = g.rangeYaw, pitch = 0, climb = drift = camD = 0, held = Hold1(), slotWas = 0, aimOn = runOn = lowOn = false;
    }
    void setFeel(int preset) {
        for (int i = 0; i < FEELS; i++) cfg.feel[i] = KNOB[i].set[preset];
        save = true;
    }
    int presetNow() const { // which preset the numbers are, -1 once one of them was changed
        for (int p = 0; p < FPRESETS; p++) {
            bool same = true;
            for (int i = 0; i < FEELS; i++) same = same && fabsf(cfg.feel[i] - KNOB[i].set[p]) < .002f;
            if (same) return p;
        }
        return -1;
    }
    void copyFeel() { // as text, to be pasted into a message
        std::string s = "FEEL, ";
        char b[96];
        const int p = presetNow();
        s += p >= 0 ? FPNAME[p] : "MY OWN", s += ", ", s += GUN[g.gunOf(g.f[g.me], 0)].name, s += "\r\n";
        for (int i = 0; i < FEELS; i++) {
            char v[24];
            knobText(v, sizeof v, i, cfg.feel[i]);
            snprintf(b, sizeof b, "%s %s%s", KNOB[i].name, v, i + 1 < FEELS ? ", " : ""), s += b;
        }
        if (!OpenClipboard(0)) return;
        EmptyClipboard();
        if (HGLOBAL h = GlobalAlloc(GMEM_MOVEABLE, s.size() + 1)) {
            if (void* d = GlobalLock(h)) memcpy(d, s.c_str(), s.size() + 1), GlobalUnlock(h);
            if (!SetClipboardData(CF_TEXT, h)) GlobalFree(h);
            else copied = 2;
        }
        CloseClipboard();
    }
    static constexpr float PANELW = 560;
    void rangeMarks() { // how far each row is
        static const float ROW[5] = { 10, 25, 50, 100, 200 };
        char b[16];
        for (float d : ROW) {
            float x, y;
            if (!onGlass(g.rangeSpot(d, d == 200 ? -14.0f : d == 10 ? 5.0f : d == 25 ? 8.5f : d == 50 ? 11.0f : 14.0f) + V(0, .6f, 0), x, y) || (panel && x > u.W - PANELW - 50)) continue;
            snprintf(b, sizeof b, "%d m", (int)d), u.text(T_SMALL, x, y - 10, b, GOLD, .5f);
        }
    }
    bool rack = true;  // the panel shows the guns, or the numbers of how they feel
    int rackArmy = -1; // whose guns: an army, or 3 for the ten old ones
    bool cell(float x, float y, float w_, float h, const char* t, bool lit, Rgba hue = FOAM) { // a small button
        const bool hit = u.button(x, y, w_, h, "", true, hue, lit);
        u.fit(T_SMALL, x + w_ / 2, y + (h - 22) / 2, t, lit ? Rgba{ .05f, .07f, .08f, 1 } : INK, .5f, w_ - 10, !lit);
        return hit;
    }
    void grabGun(int gun) { // the range hands it to you, loaded
        Fighter& q = g.f[g.me];
        q.held = -1, g.rangeGun = gun, q.slot = 0, q.reload = q.tube = 0, q.salvo = 0, g.kept[0] = 0, g.load = false, q.swap = .34f * weight(gun), q.ammo[0] = g.magOf(q, 0);
        g.tell(S_SWAP, .5f);
    }
    void rackPage(float in_, float iw, float y) {
        Fighter& q = g.f[g.me];
        const int gun = g.gunOf(q, 0);
        const Gun& G = GUN[gun];
        char b[160];
        if (rackArmy < 0) rackArmy = G.kind >= 0 ? G.army : 3;
        static const char* const WHOSE[4] = { "HALDEN", "VERDANT", "ACCORD", "OLD TEN" };
        for (int a = 0; a < 4; a++) {
            const float bw = (iw - 24) / 4;
            if (!cell(in_ + a * (bw + 8), y, bw, 38, WHOSE[a], rackArmy == a, a < 3 ? rgba(CREWCOL[a]) : GOLD)) continue;
            rackArmy = a;
            if (a < 3) grabGun(G_KIT0 + tmax(0, G.kind) * 3 + a); // the same kind, made by the others
            else grabGun(G_RIFLE0 + cfg.crew);
            return;
        }
        y += 48;
        const Rgba hue = rackArmy < 3 ? rgba(CREWCOL[rackArmy]) : GOLD;
        for (int i = 0; i < (rackArmy < 3 ? (int)KINDS : (int)OLDONES); i++) {
            const int id = rackArmy < 3 ? G_KIT0 + i * 3 + rackArmy : OLDGUNS[i];
            const float bw = (iw - 12) / 3;
            if (cell(in_ + i % 3 * (bw + 6), y + i / 3 * 34, bw, 30, rackArmy < 3 ? KIND[i].name : GUN[id].name, gun == id, hue)) { grabGun(id); return; }
        }
        y += 9 * 34 + 6;
        u.fit(T_HEAD, in_, y, G.name, hue, 0, 300);
        if (G.kind >= 0) u.fit(T_SMALL, in_ + iw, y + 9, KIND[G.kind].who, DIM, 1, 200);
        y += 40;
        u.fit(T_SMALL, in_, y, G.kind >= 0 ? KIND[G.kind].text : "One of the ten first guns. Only here, to compare.", INK, 0, iw);
        y += 26;
        const float dmg = G.dmg * g.tune(q, gun, T_DMG) * cfg.feel[F_DMG], rate = G.rate * g.tune(q, gun, T_RATE) * cfg.feel[F_RATE], mag = g.magOf(q, 0);
        int n = 0;
        if (is(gun, TR_BATON)) n = snprintf(b, sizeof b, "%.0f damage, %.1f blows a second", dmg, rate);
        else if (mag > 1) n = snprintf(b, sizeof b, G.pellets > 1 ? "%.1f x%d damage, %.1f a second, %d shots, %.1f s reload" : "%.0f damage%.0d, %.1f a second, %d shots, %.1f s reload", dmg, G.pellets > 1 ? G.pellets : 0, rate, (int)mag, g.reloadOf(q, gun));
        else n = snprintf(b, sizeof b, "%.0f damage, one shot, %.1f s reload", dmg, g.reloadOf(q, gun));
        if (G.splash > 0 && n < (int)sizeof b) snprintf(b + n, sizeof b - n, ", burst %.0f", G.blast * g.tune(q, gun, T_DMG) * cfg.feel[F_DMG]);
        u.fit(T_SMALL, in_, y, b, GOLD, 0, iw);
        y += 34;
        // the five parts, each from 0 to 5
        for (int i = 0; i < GUNUPS; i++, y += 36) {
            const bool can = takesUp(gun, i);
            const int lv = g.lvl[gun][PARTOF[i][1]];
            u.fit(T_SMALL, in_, y + 4, GUNUP[i].name, can ? INK : DIM * .5f, 0, 110);
            u.fit(T_SMALL, in_ + 116, y + 4, can ? GUNUP[i].text : "Does not fit", can ? DIM : DIM * .5f, 0, 180);
            if (!can) continue;
            for (int k = 1; k <= TUNEMAX; k++) {
                snprintf(b, sizeof b, "%d", k);
                if (!cell(in_ + iw - (TUNEMAX + 1 - k) * 44, y, 40, 30, b, lv >= k, FOAM)) continue;
                const int to = lv == k ? k - 1 : k; // the highest one again takes it off
                for (int t : PARTOF[i]) g.lvl[gun][t] = (u8)to;
                q.ammo[0] = g.magOf(q, 0);
            }
        }
        y += 8;
        const bool fits = Game::takesParts(gun), tube = fits || is(gun, TR_SCOPED);
        static const char* const BAR[PARTS + 1] = { "NO MUZZLE", "", "SUPPRESSOR", "COMPENSATOR", "LONG BARREL" };
        const float bw = (iw - 16) / 3;
        if (fits && cell(in_, y, bw, 34, g.sight ? "SCOPE" : "RED DOT", g.sight != 0, GOLD)) g.sight = !g.sight;
        if (tube && cell(in_ + bw + 8, y, bw, 34, BAR[g.barrel], g.barrel != 0, GOLD)) g.barrel = g.barrel == 0 ? 2 : g.barrel >= PARTS ? 0 : g.barrel + 1;
        const int load_ = ammoFits(gun, g.ammoType) ? g.ammoType : 0;
        snprintf(b, sizeof b, "%s AMMO", AMMO[load_].name);
        if (cell(in_ + 2 * (bw + 8), y, bw, 34, b, load_ != 0, GOLD)) { // the next one that goes into this gun
            g.ammoType = load_;
            do g.ammoType = (g.ammoType + 1) % AMMOS; while (!ammoFits(gun, g.ammoType));
        }
        y += 42;
        if (G.kind >= 0) { // every skin, to try on
            u8& now = g.skinOf[gun];
            if (cell(in_, y, bw, 34, "< SKIN", false)) now = (u8)((now + ALLLOOKS - 1) % ALLLOOKS);
            if (cell(in_ + bw + 8, y, bw, 34, lookAt(G.kind, now).name, now != 0, now >= LOOKS ? GOLD : FOAM)) now = 0;
            if (cell(in_ + 2 * (bw + 8), y, bw, 34, "SKIN >", false)) now = (u8)((now + 1) % ALLLOOKS);
        }
        y += 42;
        for (int i = 0; i < THROWS; i++) {
            const float tw = (iw - 24) / 5;
            if (cell(in_ + i * (tw + 6), y, tw, 34, THROW[i].name, g.toss == i, GOLD)) g.toss = i;
        }
        y += 40;
        snprintf(b, sizeof b, "%s  throws it. %s", key(KB_NADE), THROW[g.toss].text), u.fit(T_SMALL, in_, y, b, DIM, 0, iw);
        y += 30;
        const float hw = (iw - 8) / 2;
        if (u.button(in_, y, hw, 42, g.rangeShoot ? "THEY SHOOT BACK" : "THEY HOLD FIRE", true, BAD, g.rangeShoot)) g.rangeShoot = !g.rangeShoot;
        int sum = 0;
        for (int t = 0; t < TUNES; t++) sum += g.lvl[gun][t];
        if (u.button(in_ + hw + 8, y, hw, 42, sum ? "TAKE ALL PARTS OFF" : "ALL PARTS TO 5", !is(gun, TR_BATON))) {
            for (int t = 0; t < TUNES; t++) g.lvl[gun][t] = sum || !tunes(gun, t) ? 0 : TUNEMAX;
            q.ammo[0] = g.magOf(q, 0);
        }
    }
    void rangePanel(const Keys& k) {
        const float x = u.W - PANELW - 16, w_ = PANELW, in_ = x + 20, iw = w_ - 40;
        float y = 14;
        char b[128];
        u.panel(x, y, w_, u.H - 28, { .04f, .08f, .10f, .93f });
        const int now = presetNow(), gun = g.gunOf(g.f[g.me], 0);
        for (int i = 0; i < 2; i++)
            if (u.button(in_ + i * (iw / 2 + 4), y + 8, iw / 2 - 4, 40, i ? "GUN FEEL" : "GUN RACK", true, GOLD, rack == !i)) rack = !i, grab = 0;
        y += 58;
        if (rack) { rackPage(in_, iw, y); return; }
        for (int i = 0; i < FPRESETS; i++) {
            const float bw = (iw - 24) / 4, bx = in_ + i % 4 * (bw + 8), by = y + i / 4 * 46;
            snprintf(b, sizeof b, "F%d  %s", i + 1, FPNAME[i]);
            if (u.button(bx, by, bw, 40, b, true, GOLD, now == i)) setFeel(i);
        }
        y += 100;
        snprintf(b, sizeof b, "In your hands: %s", GUN[gun].name), u.fit(T_TEXT, in_, y, b, FOAM, 0, iw);
        y += 30, u.fit(T_SMALL, in_, y, now >= 0 ? "These numbers count for every gun. Saved by itself." : "Your own mix, for every gun. Saved by itself.", DIM, 0, iw);
        y += 34;
        const char* tip = "Drag a number, then shoot: hold the left button beside this panel.";
        for (int i = 0; i < FEELS; i++, y += 27) {
            const Knob& K = KNOB[i];
            const float sx = in_ + 190, sw = iw - 190 - 84;
            const bool hot = u.in(in_, y, iw, 27), on = grab == 200 + i;
            if (!k.mb[0]) grab = 0;
            else if (u.in(sx - 10, y, sw + 20, 27) && u.click) grab = 200 + i, u.click = false;
            if (grab == 200 + i) {
                const float step = K.unit == 's' || K.unit == '%' ? .01f : K.unit == 'n' ? .1f : .05f;
                cfg.feel[i] = clampf(floorf((K.lo + (K.hi - K.lo) * clampf((u.mx - sx) / sw, 0, 1)) / step + .5f) * step, K.lo, K.hi), save = true;
            }
            const float v = cfg.feel[i], t = (v - K.lo) / (K.hi - K.lo), t0 = (K.set[FP_STANDARD] - K.lo) / (K.hi - K.lo);
            u.over = u.over || hot;
            if (hot || on) tip = K.tip;
            u.fit(T_SMALL, in_, y + 3, K.name, hot || on ? GOLD : INK, 0, 180);
            u.bar(sx, y + 11, sw, 7, t, GOLD, { .22f, .30f, .32f, 1 }), u.rect(sx + sw * t0 - 1, y + 7, 2, 15, DIM), u.disc(sx + sw * t, y + 14.5f, hot || on ? 9.0f : 7.0f, INK);
            knobText(b, sizeof b, i, v), u.text(T_SMALL, in_ + iw, y + 3, b, INK, 1);
        }
        y += 6;
        u.fit(T_SMALL, in_, y, tip, FOAM, 0, iw);
        y += 26;
        const Gun& G = GUN[gun];
        const float rate = G.rate * cfg.feel[F_RATE], dmg = G.dmg * G.pellets * cfg.feel[F_DMG];
        const int n = tmax(1, (int)ceilf(160 / dmg - .001f)), nh = tmax(1, (int)ceilf(160 / (dmg * cfg.feel[F_HEAD]) - .001f));
        if (G.splash > 0) snprintf(b, sizeof b, "Bursts: %.0f more damage around the hit.", G.blast * cfg.feel[F_DMG]);
        else snprintf(b, sizeof b, "To kill up close: body %d hits, %.2f s.  Head %d hits, %.2f s.", n, (n - 1) / rate, nh, (nh - 1) / rate);
        u.fit(T_SMALL, in_, y, b, GOLD, 0, iw);
        y += 32;
        const float bw = (iw - 8) / 2;
        if (u.button(in_, y, bw, 42, g.rangeShoot ? "THEY SHOOT BACK" : "THEY HOLD FIRE", true, BAD, g.rangeShoot)) g.rangeShoot = !g.rangeShoot;
        if (u.button(in_ + bw + 8, y, bw, 42, copied > 0 ? "COPIED" : "COPY AS TEXT", true, GOLD, copied > 0)) copyFeel();
    }
    void play(int crew) {
        g.range = g.peace = false, g.tutor = g.weather = -1, hall = false;
        if (blocks) w->cut(blocks), blocks = 0;
        cfg.crew = crew, save = true;
        g.xp = cfg.xp, grant(crew), arm(), shape(true), warNote = 0;
        for (int& k : g.kit) k = -1;
        job = jobOpen(cfg.job) ? cfg.job : J_RIFLE;
        begin(cfg.army, crew);
    }
    void begin(int per, int crew) {
        g.start(*w, (u32)(time * 1000) * 2654435761u + 17, per, crew);
        xp0 = cfg.xp, paid = 0, back = -1;
        g.credits = 0, benchArmy = -1, warT = 0, g.calls = callBits();
        for (int i = 0; i < 3; i++) {
            const int t = cfg.todo[i];
            g.todo[i] = { t / 10000 % O_KINDS, t / 100 % 100, t % 100 };
            if (!g.canDo(g.todo[i].kind)) g.todo[i].need = 0; // it cannot be done yet: another one
            if (!g.todo[i].need) g.newOrder(i);
        }
        for (int& s : seen) s = 0;
        page = PG_PLAY, paused = false, mapOpen = false, playing = true, watch = false, newMap = true, lives = 0;
        pick = -1, ride = -1, yaw = 0, pitch = 0, my = Ctl();
    }
    bool alive() const { return g.me >= 0 && g.f[g.me].alive; }
    bool deploying() const { return page == PG_PLAY && !alive(); }
    bool dying() const { return page == PG_PLAY && !alive() && lives && g.respawn > 3.6f; } // a moment to see what got you, before the map comes up
    bool over() const { return page == PG_PLAY && !g.range && g.winner >= 0 && g.over < 17; } // the battle is decided: three more seconds to look at it, then the report
    bool captured() const { return page == PG_PLAY && !paused && !mapOpen && !over() && go < 0 && !(g.range && panel && !hall) && (alive() || dying()); }
    const char* key(int b) const { return keyName(cfg.key[b]); }
    void bank() { // everything earned goes into the box at once, so nothing is lost by quitting
        if (g.range) return;
        int n = (int)g.credits;
        if (n > 0) cfg.credits += n, g.credits -= n, paid += n;
        if (rankOf(g.xp) > rankOf(cfg.xp)) cfg.xp = g.xp, grant(cfg.crew), g.calls = callBits(), save = true;
        cfg.xp = g.xp, cfg.best = tmax(cfg.best, g.bestStreak), cfg.warClock = (int)fmod(g.dayClock, 1440.0 * 64);
        if (g.tutor >= 0) return;
        memcpy(cfg.counts, g.count, sizeof cfg.counts);
        keepTrophies(), keepWar();
        for (int i = 0; i < 8; i++) cfg.all[i] += tmax(0, g.tally[i] - seen[i]), seen[i] = g.tally[i];
        for (int i = 0; i < 3; i++) cfg.todo[i] = g.todo[i].kind * 10000 + g.todo[i].need * 100 + g.todo[i].have;
    }

    // ---- your flashlight, and the headlights of what you drive
    bool torch = false, torchKnown = false; // torchKnown: you have used it, the hint is not needed any more
    void shine(View& v, float a) const {
        const Fighter& q = g.f[g.me];
        auto& t = v.torch;
        if (q.ride < 0) { // beside your eye; running, it swings with the gun
            const float run = held.run, s = sinf(q.stride);
            t.p = v.cam + v.r * .16f - v.u * .14f + v.f * .2f, t.d = norm(v.f - v.u * (.20f * run) + v.r * (.07f * s * run)), t.col = V(1, .96f, .86f) * (8 + 3 * g.sky.wx[1][2]), t.reach = 100, t.edge = .905f, t.core = .985f;
            return;
        }
        if (q.chair) return;
        const Machine& m = g.m[q.ride];
        const Craft& K = CRAFT[m.kind];
        const float yaw_ = m.oldYaw + wrapAngle(m.yaw - m.oldYaw) * a;
        const bool big = isGiant(m.kind), air = isAir(m.kind) || (big && m.p.y - w->heightAt(m.p.x, m.p.z) > 20);
        t.p = mul(aimXf(mix(m.old, m.p, a), yaw_, m.pitch, m.roll), V(0, big ? 0 : K.mid, K.half.z + .1f));
        t.d = air ? norm(aimDir(yaw_, m.pitch) - V(0, .42f, 0)) : aimDir(yaw_, m.pitch - (big ? .12f : .05f)); // in the air it searches the ground ahead
        t.col = V(1, .97f, .90f) * (air || big ? 14.0f : 9.0f), t.reach = air || big ? 260.0f : 130.0f, t.edge = air ? .93f : .84f, t.core = air ? .985f : .975f;
    }
    // ---- your wishes
    int slotWas = 0;
    float seatT = 0; // the list of seats says how to change them for a while
    bool aimOn = false, runOn = false, lowOn = false; // for who presses once instead of holding
    void wishes(const Keys& k_, float dt) {
        const Fighter& q = g.f[g.me];
        Keys k = k_;
        if (wheelOpen() && k.down[cfg.key[KB_TEAM]]) { // the mouse is for the wheel now
            for (int i = 0; i < GROUPS; i++) if (k.wheel && i < g.command_ && i == wheelWho + (k.wheel < 0 ? 1 : -1)) { wheelWho = i; break; }
            k.mx = k.my = 0, k.wheel = 0, memset(k.mb, 0, sizeof k.mb), memset(k.mbHit, 0, sizeof k.mbHit);
        }
        auto D = [&](int b) { return k.down[cfg.key[b]]; };
        auto T = [&](int b) { return k.hit[cfg.key[b]]; };
        const bool in = q.ride >= 0;
        const int kind = in ? g.m[q.ride].kind : -1;
        const float zoom = tanf(fovNow * PI / 360) / tanf(cfg.fov * PI / 360), s = .0021f * cfg.sens / 100 * zoom * (in ? 1 : lerpf(1, cfg.aimSens / 100.0f, held.aim));
        const float turn = -k.mx * s, lift = -k.my * s * (cfg.invert ? -1 : 1);
        yaw = wrapAngle(yaw + turn), pitch = clampf(pitch + lift, in && isAir(kind) ? -1.25f : -1.5f, in && isAir(kind) ? 1.15f : 1.5f);
        if (in && !isAir(kind)) pitch = clampf(pitch, -.6f, .85f);
        // what the shots did to your aim: a quick shove, and most of it comes back once you let go. What you pulled down yourself does not come back again
        const float e = 1 - expf(-dt * 42);
        pitch = clampf(pitch + g.kickP * e, -1.5f, 1.5f), yaw += g.kickY * e, climb += g.kickP * e, drift += g.kickY * e, g.kickP *= 1 - e, g.kickY *= 1 - e;
        if (lift < 0) climb = tmax(0.0f, climb + lift);
        if (turn * drift < 0) drift = fabsf(turn) > fabsf(drift) ? 0 : drift + turn;
        if (g.sinceShot > .11f) {
            const float b = 1 - expf(-dt * 10);
            pitch = clampf(pitch - climb * b * g.feel[F_BACK], -1.5f, 1.5f), yaw -= drift * b * g.feel[F_BACK], climb -= climb * b, drift -= drift * b;
        }
        bool c = true; // C crouches as well, until it is given to something else
        for (int b : cfg.key) c = c && b != 'C';
        const bool low = D(KB_CROUCH) || (c && k.down['C']), lowHit = T(KB_CROUCH) || (c && k.hit['C']);
        my.fwd = (float)D(KB_FWD) - (float)D(KB_BACK), my.side = (float)D(KB_RIGHT) - (float)D(KB_LEFT);
        my.up = (float)D(KB_JUMP) - (float)low;
        if (k.mbHit[1]) aimOn = !aimOn;
        if (T(KB_RUN)) runOn = !runOn, lowOn = lowOn && !runOn;
        if (lowHit) lowOn = !lowOn;
        if (T(KB_JUMP)) lowOn = false;
        if (my.fwd <= 0 || k.mb[1] || k.mb[0]) runOn = false; // you stopped, or wanted to shoot
        if (in || q.slot != slotWas) aimOn = false;
        if (in) lowOn = false;
        slotWas = q.slot;
        const bool aims = cfg.holdAim ? k.mb[1] : aimOn;
        my.yaw = yaw, my.pitch = pitch, my.aim = aims && !in, my.alt = k.mb[1] && in;
        if (!k.mb[0]) hush = false; // the click that sent you here is not a shot
        tapFire = tapFire || (k.mbHit[0] && !hush), tapJump = tapJump || T(KB_JUMP); // a tap shorter than a tick still counts
        my.fire = (k.mb[0] && !hush) || tapFire, my.jump = D(KB_JUMP) || tapJump, my.sprint = cfg.holdRun || in ? D(KB_RUN) : runOn, my.crouch = cfg.holdCrouch ? low : lowOn;
        my.reload = my.reload || T(KB_RELOAD), my.power = my.power || T(KB_POWER), my.nade = my.nade || T(KB_NADE), my.knife = my.knife || T(KB_KNIFE), my.under = my.under || T(KB_UNDER);
        my.nade2 = my.nade2 || (T(KB_NADE2) && !g.range), my.spot = my.spot || T(KB_SPOT), my.hold = D(KB_USE);
        if (T(KB_NADE2) && g.range) g.toss = (g.toss + 1) % THROWS, g.tell(S_AIM, .5f);
        if (T(KB_TORCH) && (!in || q.chair == 0)) torch = !torch, torchKnown = true, g.tell(S_TICK, .9f, torch ? 1.1f : .9f);
        if (!g.range) {
            orderWheel(D(KB_TEAM), T(KB_TEAM), k_, dt);
            for (int i = 0; i < CALLS; i++)
                if (T(KB_CALL1 + i)) g.call(i);
            if (T(KB_WORK) && q.job == J_MASON) g.work = cfg.work = (g.work + 1) % WORKS, save = true, g.tell(S_TICK, .6f);
            if (T(KB_STRIKE)) g.strikeTower();
            if (in && kind == C_TRUCK && g.m[q.ride].owner == g.me && T(KB_WORK) && g.m[q.ride].load <= 0) { // what the truck carries
                Machine& o = g.m[q.ride];
                if (len(o.v) < 2 && o.riders() <= 1) o.back_ = (o.back_ + 1) % BACKS, g.tell(S_MAGIN, .6f);
                else g.tell(S_NO, .5f);
            }
        }
        for (int i = 0; i < SLOTS; i++)
            if (T(KB_GUN1 + i) && !in) { if (g.has(q, i)) my.slot = i; else g.tell(S_NO, .4f); }
        if (k.wheel && !in) {
            int at = q.slot;
            for (int i = 0; i < SLOTS; i++) {
                at = (at + (k.wheel < 0 ? 1 : SLOTS - 1)) % SLOTS;
                if (g.has(q, at)) break;
            }
            my.slot = at;
        }
        seatT -= dt;
        if (in && !g.range) { // another seat: its number, or the wheel of the mouse through all of them
            const Machine& o = g.m[q.ride];
            int to = -1;
            for (int i = 0; i < SLOTS; i++) if (T(KB_GUN1 + i)) to = i;
            if (k.wheel)
                for (int i = 1, n = g.seatsOf(o); i < n && to < 0; i++) { const int c_ = (q.chair + (k.wheel < 0 ? i : n - i)) % n; if (g.mayTake(o, c_)) to = c_; }
            if (to >= 0 && to != q.chair) {
                if (g.swapTo(g.me, to)) yaw = q.yaw, pitch = clampf(q.pitch, -1.2f, 1.1f), camD = 0, hush = true, tapFire = false, my.fire = false, seatT = 6, g.tell(S_MAGIN, .6f);
                else g.tell(S_NO, .5f);
            }
        }
        if (T(KB_USE) && !hall) {
            if (in) {
                g.leave(g.me), pitch = 0;
            } else {
                const int m = g.range ? -1 : g.within(g.me), d = g.lying(q);
                if (m < 0 && d >= 0) g.take(g.me, d), rackArmy = -1;
                if (m >= 0) {
                    g.climbIn(g.me, m), yaw = g.m[m].yaw, pitch = 0, camD = 0, seatT = 6, g.tell(S_MAGIN, .6f);
                }
            }
        }
    }
    // ---- orders: a short press sends your fireteam where you look, or calls it back. Held down, a wheel: to the sides the order, and with the wheel of the mouse who it is for
    float wheelT = 0, wheelX = 0, wheelY = 0;
    int wheelWho = 0, wheelAt = -1;
    void orderWheel(bool down, bool hit, const Keys& k, float dt) {
        if (hit) wheelT = 0, wheelX = wheelY = 0, wheelAt = -1;
        if (down) {
            wheelT += dt;
            if (wheelT < .22f) return;
            wheelX = clampf(wheelX + k.mx, -160, 160), wheelY = clampf(wheelY + k.my, -160, 160);
            wheelAt = len(V(wheelX, wheelY, 0)) < 40 ? -1 : (int)(wrapAngle(atan2f(wheelX, -wheelY)) / (2 * PI) * OR_KINDS + OR_KINDS + .5f) % OR_KINDS;
            return;
        }
        if (wheelT > 0) {
            if (wheelT < .22f) g.order_(0);
            else if (wheelAt >= 0) g.give(wheelWho, wheelAt);
        }
        wheelT = 0;
    }
    bool wheelOpen() const { return wheelT >= .22f; }
    void drawWheel() {
        const float mx = u.W / 2, my_ = u.H / 2, R_ = 210;
        u.disc(mx, my_, R_ + 66, { .02f, .04f, .05f, .72f }), u.ring(mx, my_, R_ + 66, LINE);
        for (int i = 0; i < OR_KINDS; i++) {
            const float a = i * 2 * PI / OR_KINDS, x = mx + sinf(a) * R_ * .86f, y = my_ - cosf(a) * R_ * .86f;
            const bool on = wheelAt == i;
            if (on) u.arc(mx, my_, R_ + 52, 12, a - PI / OR_KINDS + .04f - PI / 2, a + PI / OR_KINDS - .04f - PI / 2, GOLD);
            u.fit(T_TEXT, x, y - 14, ORDERNAME[i], on ? GOLD : INK, .5f, 190);
        }
        u.disc(mx + wheelX * .5f, my_ + wheelY * .5f, 6, GOLD);
        for (int i = 0; i < GROUPS; i++) {
            const bool can = i < g.command_, on = wheelWho == i;
            const float x = mx - 300 + i * 200, y = my_ + R_ + 92;
            u.rect(x - 92, y, 184, 44, on ? Rgba{ .30f, .24f, .10f, .95f } : Rgba{ .03f, .06f, .07f, .9f });
            char b[40];
            if (can) snprintf(b, sizeof b, "%s", GROUPNAME[i]);
            else snprintf(b, sizeof b, "RANK %d", GROUPLEVEL[i]);
            u.fit(T_TEXT, x, y + 8, b, on ? GOLD : can ? INK : DIM * .6f, .5f, 170);
        }
        u.text(T_SMALL, mx, my_ + R_ + 146, "Mouse wheel: who it is for", DIM, .5f);
    }
    bool eager = false;
    static const int PODPICK = 1 << 20;
    vec3 podAt = { 0, 0, 0 };
    int cargo = BK_TROOPS; // what a truck you call carries
    bool podFits(vec3 p) const {
        if (cfg.prestige < 6 || fabsf(p.x) > World::HALF - 60 || fabsf(p.z) > World::HALF - 60) return false;
        float own = 1e9f;
        for (int i = 0; i < w->sites; i++) {
            const float d = flat(w->site[i].p - p);
            if (g.hold[i].owner == cfg.crew) own = tmin(own, d);
            else if (w->site[i].home >= 0 && d < 220) return false;
        }
        return own < 500 && w->normalAt(p.x, p.z).y > .75f;
    }
    void standUp() { // a medic was there, and you said yes
        g.stand();
        if (alive()) eager = false, my = Ctl(), my.yaw = yaw;
    }
    void deploy() {
        Fighter& q = g.f[g.me];
        if (pick < 0) return;
        if (g.respawn > 0) { eager = !eager; return; } // asked for early: you go as soon as you can
        eager = false;
        vec3 p;
        float y = 0;
        int site = -1;
        if (pick == PODPICK) { // the sixth prestige: anywhere within 500 m of your own ground
            p = podAt, p.y = w->floorAt(p + V(0, 60, 0), .5f), y = aimYaw(w->site[g.aim_[q.crew][0]].p - p);
        } else if (pick < SITES) {
            if (!g.spawnsAt(q.crew, pick)) { g.tell(S_NO, .6f); return; }
            p = g.spawnSpot(pick, q.crew), y = aimYaw(w->site[pick].p - p), site = pick;
        } else {
            const Machine& m = g.m[pick - SITES];
            if (!m.alive || !m.parked || m.crew != q.crew) return;
            if (!g.beside(m, p)) { g.announce(q.crew, "NO ROOM BESIDE IT"), g.tell(S_NO, .6f); return; }
            y = aimYaw(w->site[g.aim_[q.crew][0]].p - p);
        }
        int o = -1;
        if (ride >= 0 && site >= 0) {
            const float c = g.costOf(ride, q.crew, true);
            if (g.hold[site].store < c) { g.tell(S_NO, .6f); return; }
            if (isGiant(ride)) {
                if (site != w->bases + q.crew || g.giantUsed[q.crew] >= g.giantsMay(q.crew)) { g.tell(S_NO, .6f); return; }
            } else {
                o = g.buildAt(ride, q.crew, site, p, true);
                if (o < 0) { g.announce(q.crew, "ALL PADS ARE FULL HERE"), g.tell(S_NO, .6f); return; }
                if (ride == C_TRUCK) g.m[o].back_ = cargo;
            }
            g.hold[site].store -= c;
        }
        arm();
        for (int i = 0; i < 3; i++) g.kit[i] = G_KIT0 + chosen(job, i) * 3 + q.crew;
        if (!g.war()) g.gad[0] = wantGad(job, 0);
        else if (g.tutor < 0 && cfg.job != job) cfg.job = job, save = true; // next time you start as this one
        g.rise(g.me, p, y, job);
        if (g.war() && g.tutor < 0 && told != job) told = job, toldAt = time; // a new class: what it can do, for 10 seconds
        if (pick == PODPICK) for (int i = 0; i < 40; i++) g.spark(p + V(0, .3f, 0), V(g.R(-6, 6), g.R(0, 3), g.R(-6, 6)), 1.4f, .6f, 2.6f, V(.5f, .45f, .4f), .7f, 3, 0, 2);
        yaw = y, pitch = 0, camD = 0;
        if (o < 0 && ride >= 0 && isGiant(ride)) o = g.callGiant(q.crew, ride, g.me);
        else if (o >= 0) g.board(g.me, o);
        if (o >= 0) yaw = g.m[o].yaw, seatT = 6;
        ride = -1, lives++, my = Ctl(), my.yaw = yaw, held = Hold1(), climb = drift = 0, aimOn = runOn = lowOn = false, slotWas = 0;
    }

    // ---- where you look from
    int told = -1; // the class whose ability was explained last, and when
    float toldAt = -99;
    int seenBy = -1, watchAt = 0, watchWar = -1;
    float lostT = 0, watchT = 0;
    vec3 look = { 0, 0, 1 };
    void camera(float a, float dt) {
        View& v = f.view;
        if (alive()) lostT = 0;
        float want = (float)cfg.fov;
        v.zn = .05f, v.zf = 14000;
        vec3 p, d;
        float roll = 0;
        if (page != PG_PLAY && watch) { // a slow flight around the busiest base, behind the menus
            const float t = time * .035f + .9f;
            if (watchT <= 0 || g.wars != watchWar) {
                watchT = 60, watchWar = g.wars, watchAt = 0;
                float b = -1;
                for (int i = 0; i < w->bases; i++) {
                    float v = .5f * World::vn(time + i * 7.7f, 3, 9);
                    for (float q : g.hold[i].timer) v += q * 4;
                    const int* n = g.hold[i].count;
                    v += tmin(20, n[0] + n[1] + n[2] - tmax(n[0], tmax(n[1], n[2]))) * .2f;
                    if (v > b) b = v, watchAt = i;
                }
            }
            watchT -= dt;
            const vec3 c = w->site[watchAt].p;
            p = c + V(sinf(t) * 170, 0, cosf(t) * 170);
            p.y = tmax(w->heightAt(p.x, p.z) + 26, c.y + 46 + 10 * sinf(time * .05f));
            d = norm(c + V(0, 10, 0) - p);
            want = 70;
        } else {
            const Fighter& q = g.f[g.me];
            if (q.alive && q.ride >= 0) {
                const Machine& m = g.m[q.ride];
                const Craft& K = CRAFT[m.kind];
                const bool big = isGiant(m.kind);
                const float back_ = big ? K.half.z * 2.1f + 10 : isAir(m.kind) ? K.half.z * 2.3f + 5 : 3.2f + K.half.z * 1.75f, up_ = big ? K.half.y * 2.3f + 4 : isAir(m.kind) ? 1.6f + K.half.y : K.mid * 2 + 1.5f;
                vec3 c = mix(m.old, m.p, a) + V(0, up_, 0);
                d = aimDir(yaw, pitch);
                if (q.chair == 1 && g.hasGun2(m) && !big) { // at the second gun: from its own place
                    c = mix(m.old - m.p, V(0, 0, 0), a) + g.muzzle2(m) - aimDir(m.gyaw, 0) * 1.6f + V(0, .75f, 0), p = c;
                } else {
                    float t = w->cast(c, d * -back_) * back_ - .4f;
                    camD = camD <= 0 ? t : tmin(t, damp(camD, t, 6, dt));
                    p = c - d * tmax(.5f, camD);
                    p.y = tmax(p.y, w->heightAt(p.x, p.z) + .4f);
                }
                want = my.alt && !isAir(m.kind) ? want * .7f : tmin(118.0f, want + len(m.v) * (m.kind == C_INTER ? .10f : .16f));
                if (big) roll += .002f * sinf(time * 1.7f);
            } else if (q.alive) {
                p = mix(q.old, q.p, a) + V(0, 1.62f - q.crouch * .55f, 0);
                d = aimDir(yaw, pitch);
                float z = g.zoomOf(q);
                want = lerpf(want, 2 * atanf(tanf(cfg.fov * PI / 360) / z) * 180 / PI, held.aim);
                want += 4 * held.run + 6 * held.slid * (1 - held.aim);
                roll = .045f * held.slid * (1 - .6f * held.aim) - .05f * held.hang;
            } else { // over your own body, looking past it at whoever did it
                float t = time * .15f;
                const bool known = q.killer >= 0 && q.killer != g.me;
                const vec3 c = q.p + V(0, 1.1f, 0), to = known ? norm(g.f[q.killer].p + V(0, 1, 0) - c) : V(sinf(t), 0, cosf(t)), b = norm(V(-to.x, .55f, -to.z));
                p = c + b * tmax(.6f, w->cast(c, b * 4.6f) * 4.6f - .3f);
                p.y = tmax(p.y, w->heightAt(p.x, p.z) + .6f);
                const vec3 see = norm(known ? c + to * 6 - p : q.p + V(0, .5f, 0) - p);
                if (q.killer != seenBy || lostT <= 0) seenBy = q.killer, look = aimDir(yaw, pitch);
                look = norm(mix(look, see, 1 - expf(-dt * 7))), d = look, lostT = .1f; // turns there instead of jumping
                if (fabsf(d.y) > .98f) d = see;
                if (!lives) { // not born yet: look at the front you are asked to
                    const Site& s = w->site[g.aim_[q.crew][0]];
                    t = time * .05f, p = s.p + V(sinf(t) * 150, 52, cosf(t) * 150);
                    p.y = tmax(p.y, w->heightAt(p.x, p.z) + 14);
                    d = norm(s.p + V(0, 6, 0) - p);
                }
            }
            if (g.shake > 0) {
                float k = g.shake * g.shake * .05f;
                d = norm(d + V(sinf(time * 61), sinf(time * 73 + 1), sinf(time * 67 + 2)) * k), roll += sinf(time * 53) * k;
            }
        }
        fovNow = damp(fovNow, want, 18, dt);
        v.cam = p, v.f = d;
        v.r = norm(cross(d, V(0, 1, 0))), v.u = cross(v.r, d);
        if (roll != 0) v.r = rotAxis(v.r, d, roll), v.u = cross(v.r, d);
        v.x = v.y = 0, v.w = R->W, v.h = R->H;
        v.tx = tanf(clampf(fovNow, 8, 125) * PI / 360) * (page == PG_PLAY && alive() && g.f[g.me].ride < 0 ? 1 - .016f * held.punch : 1), v.ty = v.tx * R->H / tmax(1, R->W);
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
        if (names) u.fit(T_SMALL, x, y + s * 1.5f, w->site[i].name, INK, .5f, 176);
    }
    bool mapAll = false; // for pictures: the enemy's fighters and vehicles too
    void drawMap(float x, float y, float s, bool big) {
        const int crew = g.me >= 0 ? g.f[g.me].crew : cfg.crew;
        auto X = [&](float wx) { return x + mapU(wx) * s; };
        auto Y = [&](float wz) { return y + mapV(wz) * s; };
        u.quad(x, y, s, s, 0, 0, 1, 1, { 1, 1, 1, .97f }, 3);
        u.frame(x, y, s, s, LINE, 2);
        for (int i = 0; i < w->sites; i++)
            for (int k : w->site[i].link)
                if (k > i) {
                    int a = g.hold[i].owner, b = g.hold[k].owner;
                    Rgba c = a == b && a >= 0 ? rgba(CREWCOL[a], .9f) : Rgba{ 1, .97f, .9f, .55f };
                    u.line(X(w->site[i].p.x), Y(w->site[i].p.z), X(w->site[k].p.x), Y(w->site[k].p.z), a == b ? 3.0f : 2.0f, c);
                }
        const float dot_ = g.per > 400 ? 2.0f : 3.0f;
        for (size_t i = 0, every = mapAll ? 1 : 1 + g.f.size() / 9001; i < g.f.size(); i += every) { // of a huge war only some, or the dots alone would stop the game
            const Fighter& q = g.f[i];
            if (!q.alive || q.ride >= 0 || (q.crew != crew && q.loud <= 0 && !mapAll)) continue;
            if (big) u.rect(X(q.p.x) - dot_ / 2 - 1, Y(q.p.z) - dot_ / 2 - 1, dot_ + 2, dot_ + 2, { .02f, .03f, .04f, .75f }); // or green dots vanish on green land
            u.rect(X(q.p.x) - dot_ / 2, Y(q.p.z) - dot_ / 2, dot_, dot_, rgba(CREWCOL[q.crew], q.crew == crew ? .8f : 1));
        }
        for (size_t i = 0; i < g.m.size(); i++) {
            const Machine& m = g.m[i];
            if (!m.alive || (m.crew != crew && m.shown <= 0 && !isGiant(m.kind) && !mapAll)) continue;
            float px = X(m.p.x), py = Y(m.p.z);
            const float mr = isGiant(m.kind) ? 8.0f : 3.0f;
            u.rect(px - mr - 1, py - mr - 1, 2 * mr + 2, 2 * mr + 2, { .03f, .05f, .06f, 1 }), u.rect(px - mr, py - mr, 2 * mr, 2 * mr, rgba(CREWCOL[m.crew]));
            if (big && m.crew == crew && Game::opensRamp(m.kind) && m.parked) {
                bool sel = pick == (int)i + SITES, hot = u.in(px - 13, py - 13, 26, 26);
                u.over = u.over || hot;
                u.disc(px, py, 11, sel ? GOLD : hot ? INK : rgba(CREWCOL[crew])), u.arc(px, py, 3, 3, .8f, 6.6f, { .03f, .05f, .06f, 1 });
                if (hot && u.click) pick = (int)i + SITES, offered = -2, u.click = false, u.heard = true;
            }
        }
        float wide[SITES] = {}, line[SITES] = {};
        for (int i = 0; i < w->sites; i++) {
            float px = X(w->site[i].p.x), py = Y(w->site[i].p.z), r = big ? 15.0f : 9.0f;
            bool hot = big && u.in(px - 24, py - 24, 48, 48), own = g.spawnsAt(crew, i);
            if (g.hold[i].cut >= 1) u.line(px - r, py - r * 1.9f, px + r, py - r * 1.9f, 4, BAD); // no light, no deploying
            if (g.aim_[crew][0] == i) u.ring(px, py, r * 2.3f + 3 * sinf(time * 4), GOLD);
            if (big && pick == i) u.ring(px, py, r * 1.9f, INK);
            siteMark(px, py, hot && own ? r * 1.2f : r, i, false);
            if (big) { // the name below its base, or above it where another name is in the way
                const float half = tmin(176.0f, u.width(T_SMALL, w->site[i].name)) / 2 + 4;
                float at = py + r * 1.5f;
                for (int go = 0; go < 2; go++) {
                    bool free = true;
                    for (int k = 0; k < i; k++) free = free && (fabsf(px - X(w->site[k].p.x)) > half + wide[k] || fabsf(at - line[k]) > 22);
                    if (free) break;
                    at = go ? py + r * 1.5f : py - r * 1.5f - 26; // neither is free: below
                }
                wide[i] = half, line[i] = at;
                u.fit(T_SMALL, px, at, w->site[i].name, INK, .5f, 176);
            }
            u.over = u.over || (hot && own);
            if (hot && u.click) {
                u.click = false;
                if (own) pick = i, offered = -2, u.heard = true;
                else g.tell(S_NO, .5f);
            }
        }
        if (big && deploying() && cfg.prestige >= 6 && u.in(x, y, s, s)) { // the drop pod goes to any place near your own ground
            const vec3 at = V(World::HALF - (u.mx - x) / s * 2 * World::HALF, 0, World::HALF - (u.my - y) / s * 2 * World::HALF);
            const bool can = podFits(at);
            if (can) u.ring(u.mx, u.my, 12, FOAM);
            if (u.click && can) pick = PODPICK, podAt = at, u.click = false, u.heard = true;
        }
        if (big && pick == PODPICK) u.ring(X(podAt.x), Y(podAt.z), 13, GOLD), u.disc(X(podAt.x), Y(podAt.z), 5, GOLD);
        for (int i = 0; i < GROUPS; i++) // where your orders point
            if (g.me >= 0 && g.cmd[i].kind >= 0) {
                const vec3 p = g.cmd[i].site >= 0 ? w->site[g.cmd[i].site].p : g.cmd[i].at;
                u.ring(X(p.x), Y(p.z), (big ? 26.0f : 15.0f) + i * 5, { 1, .95f, .6f, .9f });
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
        const float S = tmin(900.0f, u.H - TOP - 104), x = EDGE, y = TOP + 30, px = x + S + 24, rx = px + 28, rw = u.W - rx - EDGE - 28;
        veil(.62f);
        u.panel(px, y, u.W - px - EDGE, S, SEA);
        if (u.button(u.W - EDGE - 210, y + S + 10, 210, 46, "MENU (ESC)")) { paused = true; return; }
        if (g.getUp == 1 && q.body > 0) { // a medic has been there
            char s[96];
            snprintf(s, sizeof s, "%s  GET UP WHERE YOU FELL  %d", key(KB_USE), (int)ceilf(q.body));
            if (u.button(x, y + S + 8, S, 54, s, true, FOAM, true)) { standUp(); return; }
        } else u.fit(T_SMALL, x, y + S + 18, cfg.prestige >= 6 ? "Click a base of your color, or any place within 500 m of one. White ring: you arrive here. Gold ring: your army pushes here. Red line: no power, no way in." : "Click a base of your color. White ring: you arrive here. Gold ring: your army pushes here. Red line: no power, no way in.", INK, 0, u.W - 2 * EDGE - 240);
        if (pick != PODPICK && (pick < 0 || pick == offered || (pick < SITES ? !g.spawnsAt(q.crew, pick) : !g.m[pick - SITES].alive || !g.m[pick - SITES].parked || g.m[pick - SITES].crew != q.crew))) { // the closest one to the fighting
            float b = 1e9f;
            vec3 to = w->site[g.aim_[q.crew][0]].p;
            const int was = pick;
            for (int i = 0; i < w->sites; i++) {
                if (!g.spawnsAt(q.crew, i)) continue;
                int foes = 0;
                for (int c = 0; c < CREWS; c++) if (c != q.crew) foes += g.hold[i].count[c];
                const float d = flat(w->site[i].p - to) + (foes > 20 && foes > g.hold[i].count[q.crew] * 1.5f ? 1e5f : 0) - (i == was ? 250.0f : 0); // not into a base that is being overrun, unless you click it
                if (d < b) b = d, pick = i;
            }
            offered = pick;
        }
        drawMap(x, y, S, true);
        // three choices, top to bottom: who, with what, and how you arrive. Then one button
        const Rgba hue = rgba(CREWCOL[q.crew]), dark = { .04f, .06f, .07f, 1 };
        auto cell = [&](float bx, float by, float w_, float h_, bool on, bool can) { // true when it was clicked
            const bool hot = u.in(bx, by, w_, h_);
            u.panel(bx, by, w_, h_, on ? hue * .9f : hot && can ? Rgba{ .24f, .36f, .38f, .97f } : can ? Rgba{ .14f, .22f, .245f, .95f } : Rgba{ .025f, .05f, .06f, .95f });
            u.over = u.over || (hot && can && !on);
            if (!hot || !u.click) return false;
            u.click = false;
            if (!can) g.tell(S_NO, .5f);
            else u.heard = true;
            return can;
        };
        char b[200];
        float yy = y + 14;
        const float bw = (rw - 4 * 8) / 5;
        auto loadout = [&](int p) { from = page, page = p, trying = -1, benchPage = 0; if (p == PG_BARRACKS) bunk = job; };
        auto head = [&](const char* t, const char* to, int p) { // a headline, and the way to the page where it is changed
            u.text(T_TEXT, rx, yy + 2, t, GOLD);
            if (to && u.button(rx + rw - 150, yy - 2, 150, 32, "")) loadout(p);
            if (to) u.fit(T_SMALL, rx + rw - 75, yy + 2, to, INK, .5f, 140);
            yy += 36;
        };
        head("CLASS", "LOADOUT", PG_BARRACKS);
        int who = job;
        for (int i = 0; i < JOBS; i++) {
            const int j = jobByRank(i);
            const float bx = rx + i % 5 * (bw + 8), by = yy + i / 5 * 46;
            const bool can = jobOpen(j);
            if (u.in(bx, by, bw, 42)) who = j;
            if (cell(bx, by, bw, 42, j == job, true)) { if (can) job = j; else if (jobRank(j)) loadout(PG_BARRACKS), bunk = j; else g.tell(S_NO, .5f); }
            u.fit(T_SMALL, bx + bw / 2, by + (can ? 10 : 1), TRADE[j].name, j == job ? dark : can ? INK : DIM * .7f, .5f, bw - 14, j != job);
            if (!can) { if (jobRank(j)) snprintf(b, sizeof b, "%s", num(CLASSCOST)); else snprintf(b, sizeof b, "RANK %d", opensAt(jobLevel(j), cfg.prestige)); u.fit(T_SMALL, bx + bw / 2, by + 20, b, jobRank(j) ? GOLD : DIM * .7f, .5f, bw - 14); }
        }
        yy += 95;
        arm();
        { // what the class you point at can do
            const Trade& T = TRADE[who];
            float tx = rx + keyCap(rx, yy, 28, key(KB_POWER), GOLD) + 10;
            tx += u.text(T_TEXT, tx, yy - 1, T.power, GOLD);
            if (T.also) tx += 26, tx += keyCap(tx, yy, 28, alsoKey(who), FOAM) + 10, tx += u.text(T_TEXT, tx, yy - 1, T.also, FOAM);
            powerTimes(who, q.crew, b, sizeof b), u.fit(T_SMALL, rx + rw, yy + 3, b, DIM, 1, rx + rw - tx - 16), yy += 31;
            powerText(who, q.crew, b, sizeof b), u.fit(T_SMALL, rx, yy, b, INK, 0, rw), yy += 23;
            u.fit(T_SMALL, rx, yy, T.how, DIM, 0, rw), yy += 27;
        }
        int info = chosen(job, 0);
        head("WEAPONS", "ARMORY", PG_UPGRADES);
        for (int slot = 0; slot < 3; slot++) { // its own two, one for everybody, a pistol
            int n = 0;
            const float cw = (rw - 16) / 3;
            for (int i = 0; i < KINDS; i++) {
                const int kind = byRank(i), id = kind * 3 + q.crew;
                if (!fitsSlot(job, slot, kind)) continue;
                const float bx = rx + n % 3 * (cw + 8), by = yy;
                const bool open = opened(kind), may = open && owns(id), on = chosen(job, slot) == kind;
                if (n++ >= 3) break;
                if (u.in(bx, by, cw, 36)) info = kind;
                if (cell(bx, by, cw, 36, on, open)) {
                    if (may) cfg.with[job][slot] = kind, save = true;
                    else from = page, page = PG_UPGRADES, lay(kind, q.crew); // open, but this army's own has to be bought
                }
                const Rgba ink = on ? dark : may ? INK : DIM * (open ? .9f : .55f);
                if (!open) snprintf(b, sizeof b, cw > 240 ? "RANK %d" : "%d", opensAt(KINDLEVEL[kind], cfg.prestige));
                else snprintf(b, sizeof b, "%s", num(UNLOCK));
                u.fit(T_SMALL, bx + 12, by + 7, KIND[kind].name, ink, 0, cw - (may ? 24 : cw > 240 ? 128 : 64), !on);
                if (!may) u.text(T_SMALL, bx + cw - 12, by + 7, b, open ? GOLD : ink, 1);
            }
            yy += 38;
        }
        {
            const int gun = G_KIT0 + info * 3 + q.crew;
            const size_t n = snprintf(b, sizeof b, "%s: ", GUN[gun].name);
            if (!opened(info)) snprintf(b + n, sizeof b - n, "opens at rank %d", opensAt(KINDLEVEL[info], cfg.prestige));
            else if (!owns(info * 3 + q.crew)) snprintf(b + n, sizeof b - n, "%s credits in the armory", num(UNLOCK));
            else about_(b + n, sizeof b - n, gun);
            u.fit(T_SMALL, rx, yy, b, DIM, 0, rw), yy += 32;
        }
        head("GADGET", 0, 0);
        int belt = gadOf(job, 0);
        for (int i = 0; i < GADGETS; i++) {
            const float bx = rx + i * (bw + 8);
            const bool can = opensAt(GADGET[i].level, cfg.prestige) <= rankOf(cfg.xp), one = gadOf(job, 0) == i, two = cfg.prestige >= 1 && gadOf(job, 1) == i;
            if (u.in(bx, yy, bw, 36)) belt = i;
            if (cell(bx, yy, bw, 36, one || two, can)) pickGad(job, i);
            if (can) { u.fit(T_SMALL, bx + bw / 2, yy + 7, GADGET[i].name, one || two ? dark : INK, .5f, bw - 14, !(one || two)); continue; }
            snprintf(b, sizeof b, "R %d", opensAt(GADGET[i].level, cfg.prestige));
            const char* last = strrchr(GADGET[i].name, ' '); // the last word is enough beside the rank
            u.fit(T_SMALL, bx + 10, yy + 7, last ? last + 1 : GADGET[i].name, DIM * .55f, 0, bw - 68), u.text(T_SMALL, bx + bw - 8, yy + 7, b, DIM * .55f, 1);
        }
        yy += 42, u.fit(T_SMALL, rx, yy, GADGET[belt].text, DIM, 0, rw), yy += 32;
        {
            const int n = callsAt(cfg.prestige), bits = callBits();
            const float cw = (rw - 16) / 3, hy = yy;
            snprintf(b, sizeof b, n == 1 ? "Pick 1. Prestige 1 gives you 2, prestige 5 all 3" : n == 2 ? "Pick 2. Prestige 5 gives you all 3" : "You have all 3");
            head("SUPPORT", 0, 0);
            for (int i = 0; i < CALLS; i++) {
                const int k = i == 0 ? B_SCAN : i == 1 ? B_POD : B_SHELLS; // as they open
                const float bx = rx + i * (cw + 8);
                const bool can = callRank(k), on = bits >> k & 1;
                if (cell(bx, yy, cw, 36, on, can)) pickCall(k);
                if (u.in(bx, yy, cw, 36)) snprintf(b, sizeof b, "%s. %d supply", CALL[k].text, CALL[k].cost);
                char s[24];
                if (can) snprintf(s, sizeof s, "%d", CALL[k].cost);
                else snprintf(s, sizeof s, "RANK %d", opensAt(CALL[k].rank, cfg.prestige));
                const Rgba ink = on ? dark : can ? INK : DIM * .55f;
                u.fit(T_SMALL, bx + 12, yy + 7, CALL[k].name, ink, 0, cw - 110, !on), u.text(T_SMALL, bx + cw - 12, yy + 7, s, on ? dark : can ? GOLD : ink, 1, !on);
            }
            u.fit(T_SMALL, rx + rw, hy + 4, b, DIM, 1, rw - 150), yy += 46;
        }
        const int store = pick >= 0 && pick < w->sites ? (int)g.hold[pick].store : 0;
        snprintf(b, sizeof b, "%s supply here", num(store));
        u.text(T_SMALL, rx + rw - 166, yy + 4, b, INK, 1);
        head("ARRIVE BY", "GARAGE", PG_GARAGE);
        int about = ride;
        const bool home = pick == w->bases + q.crew;
        for (int i = -1; i < CRAFTS + (home ? 3 : 0); i++) {
            const int kind = i < CRAFTS ? i : giantOf(q.crew, i - CRAFTS), n = i + 1;
            const float cw = n < 10 ? bw : (rw - 16) / 3, bx = rx + (n < 10 ? n % 5 * (bw + 8) : (n - 10) * (cw + 8)), by = yy + n / 5 * 44, c = i < 0 ? 0 : g.costOf(kind, q.crew, true);
            const bool open = i < 0 || craftOpen(kind), can = i < 0 || (open && store >= c && pick < SITES && (!isGiant(kind) || g.giantUsed[q.crew] < g.giantsMay(q.crew))), on = ride == (i < 0 ? -1 : kind);
            if (u.in(bx, by, cw, 40)) about = i < 0 ? -1 : kind;
            if (cell(bx, by, cw, 40, on, can)) ride = i < 0 ? -1 : kind;
            const Rgba ink = on ? dark : can ? INK : DIM * .55f;
            u.fit(T_SMALL, bx + (i < 0 ? cw / 2 : 10), by + 9, i < 0 ? "ON FOOT" : i < CRAFTS ? CRAFTTYPE[i] : craftName(kind, q.crew), ink, i < 0 ? .5f : 0, i < 0 ? cw - 20 : cw - 76, !on);
            if (i >= 0) {
                if (!open) snprintf(b, sizeof b, craftRank(kind) ? "BUY" : "R %d", opensAt(CRAFT[kind].level, cfg.prestige));
                else snprintf(b, sizeof b, "%d", (int)c);
                u.text(T_SMALL, bx + cw - 8, by + 9, b, on ? dark : can ? GOLD : ink, 1, !on);
            }
        }
        if (ride >= 0 && (pick >= SITES || store < g.costOf(ride, q.crew, true) || (isGiant(ride) && !home))) ride = -1;
        yy += home ? 130 : 90;
        if (ride == C_TRUCK) {
            for (int i = 0; i < BACKS; i++) {
                if (cell(rx + i * 150, yy, 142, 32, cargo == i, true)) cargo = i;
                u.fit(T_SMALL, rx + i * 150 + 71, yy + 5, BACKNAME[i], cargo == i ? dark : INK, .5f, 130, cargo != i);
            }
        } else if (about >= 0 && isGiant(about) && g.giantUsed[q.crew] >= g.giantsMay(q.crew)) u.fit(T_SMALL, rx, yy, g.giantsMay(q.crew) ? "Your army has already used its giant in this battle." : "No giants while your home fortress is lost.", BAD, 0, rw);
        else if (about >= 0) snprintf(b, sizeof b, "%s: %s", craftName(about, q.crew), CRAFT[about].text), u.fit(T_SMALL, rx, yy, b, DIM, 0, rw);
        else if (q.killer >= 0 && lives && q.killer != g.me) {
            snprintf(b, sizeof b, "%s of the %s got you.%s", g.nameOf(q.killer), CREW[g.f[q.killer].crew], q.body > 1 && !g.getUp ? " A medic can still reach you." : "");
            u.fit(T_SMALL, rx, yy, b, rgba(CREWCOL[g.f[q.killer].crew]), 0, rw);
        } else u.fit(T_SMALL, rx, yy, home ? "Giants roll out of your landing, one a battle, for 3000 of its supply." : "The gold numbers are supply. The base you arrive at pays, not you.", DIM, 0, rw);
        const char* at = pick == PODPICK ? "THE DROP POD" : pick >= SITES ? craftName(g.m[pick - SITES].kind, g.m[pick - SITES].make) : pick >= 0 ? w->site[pick].name : "";
        const float by = y + S - 70 - 16;
        if (g.respawn > 0) snprintf(b, sizeof b, eager ? "%s IN %d" : "%s, READY IN %d", at, (int)ceilf(g.respawn)), u.bar(rx, by - 14, rw, 6, 1 - g.respawn / 5, GOLD);
        else snprintf(b, sizeof b, "DEPLOY AT %s", at);
        if (u.button(rx, by, rw, 70, b, true, GOLD, g.respawn <= 0 || eager)) deploy();
    }
    void deathScreen() { // what got you, for as long as it takes to read it
        const Fighter& q = g.f[g.me];
        const float in = smooth(5, 4.75f, g.respawn), pw = 760, x = u.W / 2 - pw / 2, y = 120;
        char b[128];
        u.rect(0, 0, u.W, u.H, { .10f, .02f, .01f, .22f * in });
        u.panel(x, y, pw, 150, { .03f, .06f, .07f, .88f * in });
        const bool known = q.killer >= 0 && q.killer != g.me;
        u.text(T_HEAD, u.W / 2, y + 20, known ? "KILLED BY" : "YOU DIED", INK * in, .5f);
        if (known) {
            const Fighter& e = g.f[q.killer];
            u.fit(T_HEAD, u.W / 2, y + 58, g.nameOf(q.killer), rgba(CREWCOL[e.crew], in), .5f, pw - 60);
            snprintf(b, sizeof b, "%s%s   %d m", g.lostGun >= 0 ? GUN[g.lostGun].name : CREW[e.crew], g.lostHead ? ", head shot" : "", (int)g.lostFar);
            u.fit(T_TEXT, u.W / 2, y + 102, b, (g.lostHead ? GOLD : DIM) * in, .5f, pw - 60);
        } else u.text(T_TEXT, u.W / 2, y + 78, q.killer == g.me ? "By your own hand" : "The land got you", DIM * in, .5f);
    }
    float orders(float x, float y, float w_) { // the three things asked of you
        char b[96];
        for (const Order& o : g.todo) {
            if (o.need <= 0) continue;
            snprintf(b, sizeof b, ORDER[o.kind].text, o.need);
            if (o.need == 1 && b[0] && b[strlen(b) - 1] == 's') b[strlen(b) - 1] = 0;
            u.fit(T_SMALL, x, y, b, INK, 0, w_ - 66);
            snprintf(b, sizeof b, "%d / %d", o.have, o.need);
            u.text(T_SMALL, x + w_, y, b, o.have ? GOLD : DIM, 1);
            u.bar(x, y + 25, w_, 5, (float)o.have / o.need, GOLD), y += 38;
        }
        return y;
    }
    void rankBar(float x, float y, float w_) {
        const int r = rankOf(cfg.xp), a = xpFor(r), b_ = xpFor(r + 1);
        char b[64];
        snprintf(b, sizeof b, w_ > 600 ? "RANK %d  %s" : "%d  %s", r, rankName(r));
        const float left = w_ - u.width(T_TEXT, b) - 14;
        u.text(T_TEXT, x, y, b, INK);
        if (r < RANKS) snprintf(b, sizeof b, w_ > 600 ? "%s points to rank %d" : "%s to go", num(b_ - cfg.xp), r + 1);
        else snprintf(b, sizeof b, "highest rank");
        u.fit(T_SMALL, x + w_, y + 4, b, DIM, 1, left);
        u.bar(x, y + 32, w_, 7, r < RANKS ? (float)(cfg.xp - a) / (b_ - a) : 1, GOLD);
    }
#include "report.inl"
    void lessons(float mid, float y) { // one thing at a time, once ever
        char L[5][160];
        snprintf(L[0], 160, "%s %s %s %s  move     %s  run     %s  jump", key(KB_FWD), key(KB_LEFT), key(KB_BACK), key(KB_RIGHT), key(KB_RUN), key(KB_JUMP));
        snprintf(L[1], 160, "Follow the gold mark. Stand within 10 m of a control point to turn it");
        snprintf(L[2], 160, "From rank 5 on %s sends your fireteam where you look. Hold it for more orders", key(KB_TEAM));
        size_t n = 0;
        L[4][0] = 0;
        for (int i = 0; i < CALLS; i++) if (g.calls >> i & 1) n += snprintf(L[4] + n, 160 - n, "%s  %s     ", key(KB_CALL1 + i), i == B_SHELLS ? "artillery" : i == B_SCAN ? "scan" : "supply pod");
        snprintf(L[4] + n, 160 - n, "Paid with the supply of your base");
        snprintf(L[3], 160, "%s  ability     %s  gadget     %s  mark an enemy     %s  vehicles     %s  map", key(KB_POWER), key(KB_NADE), key(KB_SPOT), key(KB_USE), key(KB_MAP));
        static vec3 from;
        static int at = -1;
        static float t = 0, last = 0;
        const float dt = clampf(time - last, 0, .1f);
        last = time;
        if (cfg.taught >= 5 || g.tutor >= 0 || (cfg.taught == 4 && !g.calls)) return; // the last one waits until there is something to call
        const Fighter& q = g.f[g.me];
        if (at != cfg.taught) at = cfg.taught, t = 0, from = q.p;
        t += dt;
        const bool done = at == 0 ? flat(q.p - from) > 25 : at == 1 ? g.tally[3] > 0 || t > 240 : at == 2 ? g.order != 0 || t > 60 : at == 4 ? g.callWait > 0 || t > 60 : t > 14;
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
        float fog = 0; // inside a cloud of smoke
        for (const Cloud& o : g.cloud) fog = tmax(fog, smooth(4.2f, 2.2f, len(f.view.cam - o.p - V(0, 1.2f, 0))) * smooth(0, .8f, o.t) * smooth(8, 7, o.t));
        if (fog > 0) u.rect(0, 0, W, H, { .62f, .63f, .62f, .90f * fog });
        if (g.blind > 0) u.rect(0, 0, W, H, { 1, 1, .97f, tmin(1.0f, g.blind) });
        if (!m && g.glass(q) && held.aim > .75f) { // through the scope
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
            float x, y, best = 240;
            int named = 0; // one name at a time, of whoever is closest to where you look
            for (int k = 1; k <= MATES; k++) {
                const Fighter& e = g.f[g.me + k];
                if (e.alive && e.ride < 0 && len(e.p - q.p) < 14 && onGlass(e.p + V(0, 2.15f, 0), x, y) && fabsf(x - W / 2) < best) best = fabsf(x - W / 2), named = k;
            }
            for (int k = 1; k <= MATES; k++) {
                const Fighter& e = g.f[g.me + k];
                const float d = len(e.p - q.p);
                if (g.winner >= 0 || (!m && g.glass(q) && held.aim > .75f)) break; // nothing on the black around a scope
                if (!e.alive || e.ride >= 0 || d > 140 || !onGlass(e.p + V(0, 2.15f, 0), x, y)) continue;
                const float s = d < 40 ? 7.0f : 5.0f;
                if (fabsf(x - W / 2) < 60 && fabsf(y - H / 2) < 60) continue; // never over what you aim at
                u.tri(x - s - 2, y - s - 1, x + s + 2, y - s - 1, x, y + s + 1, { 0, 0, 0, .6f }), u.tri(x - s, y - s, x + s, y - s, x, y + s - 1, GOLD);
                if (k == named) u.text(T_SMALL, x, y - 34, g.nameOf(g.me + k), INK, .5f);
            }
            if (g.order && onGlass(g.orderAt + V(0, .6f, 0), x, y)) u.ring(x, y, 14, GOLD), u.disc(x, y, 4, GOLD);
            if (g.order && onGlass(g.orderAt + V(0, .6f, 0), x, y) && !(fabsf(x - W / 2) < 200 && fabsf(y + 20 - H / 2) < 70)) { // no word where you aim, nor on the name of the base
                float bx, by;
                if (!onGlass(w->site[g.aim_[q.crew][0]].p + V(0, 30, 0), bx, by) || fabsf(bx - x) > 230 || fabsf(by - y) > 44) u.text(T_SMALL, x, y + 18, "FIRETEAM", GOLD, .5f);
            }
            int marks = 0;
            if (g.scan > 0)
                for (const Fighter& e : g.f)
                    if (marks < 500 && e.alive && e.ride < 0 && e.crew != q.crew && flat(e.p - q.p) < 130 && onGlass(e.p + V(0, 1, 0), x, y)) marks++, u.rect(x - 4, y - 4, 8, 8, { 0, 0, 0, .55f }), u.rect(x - 3, y - 3, 6, 6, rgba(CREWCOL[e.crew]));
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
        for (int i = 0; i < w->sites; i++)
            if (flat(q.p - w->site[i].p) < 130) here = i;
        float x, y;
        bool back;
        if (here != to && !g.range) {
            vec3 p = w->site[to].p + V(0, 30, 0);
            onGlass(p, x, y, &back);
            if (back) x = x < W / 2 ? W - 60 : 60, y = H * .5f;
            x = clampf(x, 530, W - 170), y = clampf(y, x > W - 760 && g.feed.size() ? 116 + 26.0f * g.feed.size() : 150, H - 260); // below the list of kills
            siteMark(x, y, 13, to, false);
            snprintf(b, sizeof b, "%s  %d m", w->site[to].name, (int)flat(q.p - w->site[to].p));
            const bool over = fabsf(x - W / 2) < 260 && y > H / 2 - 75 && y < H / 2 + 20; // the name goes above its mark where you aim
            u.text(T_SMALL, clampf(x, 170, W - 170), over ? y - 46 : y + 22, b, GOLD, .5f);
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
            else if (h.owner != q.crew && !g.reach(q.crew, here)) u.fit(T_SMALL, px + 18, py + 48, "Not next to your ground: cannot be taken yet", DIM, 0, pw - 36);
            else {
                snprintf(b, sizeof b, "Here now:");
                float tx = px + 18 + u.text(T_SMALL, px + 18, py + 48, b, DIM) + 14;
                for (int c = 0; c < CREWS; c++) snprintf(b, sizeof b, "%d", h.count[c]), u.rect(tx, py + 54, 10, 10, rgba(CREWCOL[c])), tx += 18 + u.text(T_SMALL, tx + 15, py + 48, b, INK) + 14;
            }
        }
        // your rank and orders top left, your fireteam above the small map, support above what you hold
        if (!g.range) u.panel(28, 14, 354, 184, SEA * .55f), rankBar(40, 24, 330), orders(40, 82, 330);
        if (!g.range && g.command_ > 0) {
            float yy = H - 128 - 264 - 34 - MATES * 25;
            u.panel(28, yy - 12, 354, MATES * 25 + 40, SEA * .55f);
            const int ord = g.cmd[0].kind;
            snprintf(b, sizeof b, "FIRETEAM: %s", ord >= 0 ? ORDERNAME[ord] : "ON YOU");
            u.text(T_SMALL, 40, yy - 4, b, GOLD), yy += 26;
            for (int k = 1; k <= MATES; k++, yy += 25) {
                const Fighter& e = g.f[g.me + k];
                u.bar(40, yy + 8, 46, 8, e.alive ? e.hp / g.hpMax(e) : 0, e.hp < 35 ? BAD : FOAM);
                snprintf(b, sizeof b, "%s", g.nameOf(g.me + k));
                u.fit(T_SMALL, 96, yy, b, e.alive ? INK : DIM * .6f, 0, 152);
                if (e.alive) u.fit(T_SMALL, 372, yy, JOBN(e.job), DIM, 1, 112);
                else u.text(T_SMALL, 372, yy, e.body > 0 ? "DOWN" : m ? "WAITING" : "COMING", e.body > 0 ? BAD : DIM * .6f, 1);
            }
        }
        if (!g.range) {
            int n = 0, at = 0; // only what you picked
            for (int k = 0; k < CALLS; k++) n += g.calls >> k & 1;
            const float yy = H - 128 - (n ? 84 : 14);
            snprintf(b, sizeof b, "SUPPLY %d", (int)g.supply);
            u.text(T_SMALL, W - 40, yy - 28, b, INK, 1);
            for (int k = 0; k < CALLS; k++) {
                if (!(g.calls >> k & 1)) continue;
                const float bx = W - 440 + (CALLS - n + at++) * 136;
                const bool can = g.called(k);
                u.panel(bx, yy, 128, 70, SEA);
                u.fit(T_TEXT, bx + 14, yy + 4, key(KB_CALL1 + k), can ? GOLD : DIM, 0, 44);
                snprintf(b, sizeof b, "%d", CALL[k].cost);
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
        if (g.streak > 2 && !g.range) snprintf(b, sizeof b, "%d in a row", g.streak), u.text(T_SMALL, W / 2 - 256, 26, b, GOLD, 1);
        // the campaign: bases held by each side
        if (!g.range) {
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
        const int mgun = !m ? -1 : q.chair == 0 ? CRAFT[m->kind].gun : q.chair == 1 && g.hasGun2(*m) ? CRAFT[m->kind].gun2 : -1; // what your seat fires
        if (m) {
            if (mgun >= 0 && !isGiant(m->kind) && m->kind != C_ARTY) {
                const bool air = m->kind == C_SHIP || m->kind == C_INTER;
                vec3 e = q.chair ? g.muzzle2(*m) : g.muzzle(*m), d = (q.chair ? aimDir(m->gyaw, m->gpitch) : air ? aimDir(m->yaw, m->pitch) : aimDir(m->tyaw, m->tpitch)) * 420.0f;
                e = e + d * w->cast(e, d);
                if (onGlass(e, x, y)) u.ring(x, y, 17, hair), u.disc(x, y, 2.4f, hair);
            } else if (mgun >= 0 && onGlass(m->aim, x, y)) u.ring(x, y, 22, hair), u.ring(x, y, 9, hair), snprintf(b, sizeof b, "%d m", (int)flat(m->aim - m->p)), u.text(T_SMALL, x, y + 26, b, INK, .5f);
            u.disc(mid, mh, 2, hair * .5f);
        } else if (held.aim < .5f || is(gun, TR_TWIN | TR_BATON)) {
            if (gun == G_TOOL || is(gun, TR_BATON)) u.ring(mid, mh, 20, hair), u.disc(mid, mh, 2, hair);
            else {
                const float sp = g.spreadOf(q, gun, false), k =tanf(sp * PI / 180) / f.view.tx * W / 2 + 3;
                Rgba sh = { 0, 0, 0, .5f };
                for (int pass = 0; pass < 2; pass++) {
                    float o = pass ? 0 : 1.2f;
                    Rgba c = pass ? hair : sh;
                    u.rect(mid - k - 11 - o, mh - 1.2f - o, 11 + 2 * o, 2.4f + 2 * o, c), u.rect(mid + k - o, mh - 1.2f - o, 11 + 2 * o, 2.4f + 2 * o, c), u.rect(mid - 1.2f - o, mh - k - 11 - o, 2.4f + 2 * o, 11 + 2 * o, c), u.rect(mid - 1.2f - o, mh + k - o, 2.4f + 2 * o, 11 + 2 * o, c);
                }
                u.disc(mid, mh, 1.6f, hair);
            }
        }
        if (!m && is(gun, TR_LOCK) && g.lockOn >= 0 && onGlass(g.m[g.lockOn].p + V(0, 1.4f, 0), x, y)) { // the launcher closes its frame around a vehicle
            const bool on = g.lockT >= 1;
            const float r = 74 - 34 * g.lockT;
            for (int i = 0; i < 4; i++) u.arc(x, y, r, 5, i * PI / 2 + .35f, (i + 1) * PI / 2 - .35f, on ? BAD : GOLD);
            u.text(T_SMALL, x, y + r + 12, on ? "LOCKED" : "HOLD STILL", on ? BAD : GOLD, .5f);
        }
        if (!m && q.rest > .5f) u.text(T_SMALL, mid, mh + 104, "RESTED", FOAM, .5f);
        if (g.hitMark > 0 || g.killMark > 0) {
            Rgba c = g.killMark > 0 ? BAD : g.headMark > 0 ? GOLD : INK;
            c.a = clampf(tmax(g.hitMark * 9, g.killMark * 4), 0, 1);
            const float pop = clampf(tmax(g.hitMark / HITTIME, g.killMark / .5f * 1.4f), 0, 1.4f), a = 9 + 10 * pop, z = a + (g.killMark > 0 ? 26 : g.headMark > 0 ? 21 : 17); // jumps out and closes again
            for (int pass = 0; pass < 2; pass++)
                for (int sx = -1; sx <= 1; sx += 2)
                    for (int sy = -1; sy <= 1; sy += 2) {
                        const float o = pass ? 0 : 1.6f;
                        u.line(mid + sx * (a - o), mh + sy * (a - o), mid + sx * (z + o), mh + sy * (z + o), pass ? 4.5f : 8.5f, pass ? c : Rgba{ 0, 0, 0, c.a * .6f });
                    }
            if (g.killMark > 0) u.arc(mid, mh, 34 + 14 * pop, 4, 0, 2 * PI, c);
        }
        // over whoever you hit: what it took off them so far, and what they have left
        for (const Mark& e : g.mark) {
            vec3 p = e.p + V(0, 2.25f, 0);
            float left = -1;
            if (e.kind == 0) {
                const Fighter& z = g.f[e.id];
                if (!e.dead && z.alive && z.ride < 0) p = mix(z.old, z.p, clampf(acc / DT, 0, 1)) + V(0, 2.25f - z.crouch * .5f, 0), left = (z.hp + z.shield) / (g.hpMax(z) + g.maxShield(z));
            } else if (e.kind == 1) {
                const Machine& z = g.m[e.id];
                p = e.p + V(0, isGiant(z.kind) ? 1 : 3.8f, 0);
                if (!e.dead && z.alive && !isGiant(z.kind)) p = mix(z.old, z.p, clampf(acc / DT, 0, 1)) + V(0, 3.8f, 0);
                if (!e.dead && z.alive) left = z.hp / g.hpOf(z);
            } else {
                p = e.p + V(0, 1.5f, 0);
                if (!e.dead && g.s[e.id].alive) left = g.s[e.id].hp / 260;
            }
            if (!onGlass(p, x, y)) continue;
            if (fabsf(x - mid) < 90 && y > mh - 62 && y < mh + 60) y = mh - 62; // far away it would lie on the cross
            const float a = clampf((1.1f - e.t) * 4, 0, 1);
            Rgba c = e.dead ? BAD : e.head ? GOLD : INK;
            c.a = a;
            if (left >= 0) u.rect(x - 42, y - 12, 84, 11, { 0, 0, 0, .65f * a }), u.rect(x - 40, y - 10, 80 * clampf(left, 0, 1), 7, { BAD.r, BAD.g, BAD.b, a });
            snprintf(b, sizeof b, "%d", tmax(1, (int)(e.n + .5f)));
            const float k = 1 + .45f * e.pop;
            u.text(T_HEAD, x, y - 50 - 12 * (k - 1) - (e.dead ? 26 * e.t : 0), b, c, .5f, true, k);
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
            const float most = g.hpOf(*m);
            snprintf(b, sizeof b, "%d", (int)ceilf(m->hp));
            u.fit(T_HEAD, 58, by + 4, craftName(m->kind, m->make), mine, 0, 350 - u.width(T_HEAD, b));
            u.text(T_HEAD, 422, by + 4, b, INK, 1);
            u.bar(58, by + 48, 364, 22, m->hp / most, m->hp < most * .3f ? BAD : INK);
        } else {
            u.fit(T_HEAD, 58, by + 4, JOBN(q.job), mine, 0, 280);
            snprintf(b, sizeof b, "%d", (int)ceilf(q.hp));
            u.text(T_HEAD, 422, by + 4, b, q.hp < 35 ? BAD : INK, 1);
            u.bar(58, by + 44, 364, 11, q.shield / g.maxShield(q), FOAM), u.bar(58, by + 60, 364, 18, q.hp / g.hpMax(q), q.hp < 35 ? BAD : INK);
        }
        u.panel(W - 440, by, 400, 92, SEA);
        if (m) {
            const float k = mgun < 0 ? 0 : clampf(1 - (q.chair ? m->gcool : m->cool) * GUN[mgun].rate, 0, 1);
            u.fit(T_HEAD, W - 422, by + 4, mgun >= 0 ? GUN[mgun].name : q.chair ? "PASSENGER" : "NO GUN", mgun >= 0 ? INK : DIM, 0, 364);
            if (mgun >= 0) u.bar(W - 422, by + 50, 364, 10, k, GOLD);
            b[0] = 0;
            if (m->kind == C_BUGGY || m->kind == C_QUAD) u.bar(W - 422, by + 66, 364, 10, m->boost, FOAM);
            else if (isAir(m->kind) && !isGiant(m->kind)) snprintf(b, sizeof b, "%d m up   %d km/h   power %d%%", (int)(m->p.y - w->heightAt(m->p.x, m->p.z)), (int)(len(m->v) * 3.6f), (int)(m->power * 100));
            else if (Game::opensRamp(m->kind)) snprintf(b, sizeof b, m->parked ? "Your side can deploy here" : "Stand still and your side can deploy here");
            else if (m->kind == C_TRUCK) snprintf(b, sizeof b, m->back_ == BK_SUPPLY ? "%d supply on board" : m->back_ == BK_FLAK ? "Flak in the back" : "Room for twelve", (int)m->load);
            else if (m->kind == C_ARTY) snprintf(b, sizeof b, "%d rockets. Stand still to fire", (int)m->ammo);
            if (b[0]) u.fit(T_SMALL, W - 422, by + 62, b, m->parked ? FOAM : DIM, 0, 364);
            // the seats: yours in gold, those with somebody of your side in your color, the empty ones dark
            const int seats = g.seatsOf(*m);
            if (seats > 1) {
                const float cell = tmin(46.0f, 400.0f / seats), top = by - (g.range ? 46.0f : g.calls ? 154.0f : 84.0f); // above the supply
                for (int i = 0; i < seats; i++) {
                    const float sx = W - 40 - (seats - i) * cell;
                    const bool yours = i == q.chair, taken = g.inSeat(*m, i) >= 0;
                    u.rect(sx + 3, top, cell - 6, 34, yours ? GOLD : taken ? mine * .75f : Rgba{ .02f, .04f, .05f, .8f }), u.frame(sx + 3, top, cell - 6, 34, yours ? GOLD : LINE, 2);
                    snprintf(b, sizeof b, "%d", i + 1), u.text(T_SMALL, sx + cell / 2, top + 5, b, yours || taken ? Rgba{ .02f, .03f, .04f, 1 } : DIM, .5f);
                }
                const char* who = q.chair == 0 ? "Driver" : q.chair == 1 && g.hasGun2(*m) ? "Gunner" : "Passenger";
                const int last = tmin(seats, (int)SLOTS) - 1;
                if (seatT > 0) snprintf(b, sizeof b, "%s.  %s %s %s or mouse wheel: another seat", who, key(KB_GUN1), last > 1 ? "to" : "", key(KB_GUN1 + last));
                else snprintf(b, sizeof b, "%s", who);
                u.fit(T_SMALL, W - 43, top - 28, b, INK, 1, 400);
            }
        } else {
            u.fit(T_TEXT, W - 422, by + 10, GUN[gun].name, INK, 0, 250);
            if (is(gun, TR_TUBE)) { // the grenade under it
                snprintf(b, sizeof b, q.tube > 0 ? "%s  grenade in %.0f" : "%s  grenade ready", key(KB_UNDER), ceilf(q.tube));
                u.text(T_SMALL, W - 52, by - 30, b, q.tube > 0 ? DIM : FOAM, 1);
            } else if (q.held == gun && q.slot == 0) snprintf(b, sizeof b, q.clips > 0 ? "Picked up, %d more magazines" : "Picked up, the last magazine", q.clips), u.text(T_SMALL, W - 52, by - 30, b, GOLD, 1);
            if (gun != G_TOOL && !is(gun, TR_BATON)) {
                snprintf(b, sizeof b, "%d", (int)q.ammo[q.slot]);
                u.text(T_TITLE, W - 58, by - 4, b, q.reload > 0 ? DIM : q.ammo[q.slot] < g.magOf(q, q.slot) * .25f ? BAD : INK, 1);
                if (q.reload > 0) u.bar(W - 422, by + 42, 210, 8, 1 - q.reload / g.reloadOf(q, gun), GOLD);
                else if (g.ammoType && ammoFits(gun, g.ammoType)) u.fit(T_SMALL, W - 422, by + 35, AMMO[g.ammoType].name, rgba(AMMO[g.ammoType].color), 0, 210);
            }
            auto belt_ = [&](float gx, float gw, int k_, const char* name, int n) { // the key, what it throws, and how many you have
                const int dots = tmin(4, n);
                const float kw = u.fit(T_SMALL, gx, by + 58, key(k_), n ? GOLD : DIM, 0, 40) + 10;
                u.fit(T_SMALL, gx + kw, by + 58, name, n ? INK : DIM, 0, gw - kw - dots * 16 - 8);
                for (int i = 0; i < dots; i++) u.disc(gx + gw - 6 - i * 16, by + 70, 5, mine);
            };
            const bool two = q.gad2 >= 0;
            belt_(W - 422, two ? 176.0f : 364.0f, KB_NADE, g.range ? THROW[g.toss].name : GADGET[q.gad].name, q.nades);
            if (two) belt_(W - 234, 176, KB_NADE2, GADGET[q.gad2].name, q.nades2);
            if (q.job == J_JUMP && q.fuel < 1) u.bar(mid - 60, mh + 90, 120, 6, q.fuel, FOAM);
        }
        if (!m || q.job == J_CREWMAN) { // your ability: its key, its name, and whether it is ready, running or coming back
            const float ax = W - 732, all = TRADE[q.job].last * ARMY[q.crew].last, left = q.power / (TRADE[q.job].wait * ARMY[q.crew].wait);
            const bool runs = q.active > 0 && all > 0, ready = q.power <= 0;
            const Rgba c = runs ? GOLD : ready ? FOAM : DIM;
            u.panel(ax, by, 280, 92, SEA);
            const float tx = ax + 16 + keyCap(ax + 16, by + 20, 44, key(KB_POWER), c) + 14, tw = ax + 264 - tx;
            u.fit(T_TEXT, tx, by + 8, TRADE[q.job].power, runs || ready ? INK : DIM, 0, tw);
            if (runs) snprintf(b, sizeof b, "ON FOR %d S", (int)ceilf(q.active));
            else if (ready) snprintf(b, sizeof b, "READY");
            else snprintf(b, sizeof b, "READY IN %d S", tmax(1, (int)ceilf(left * waitOf(q.job, q.crew))));
            u.fit(T_SMALL, tx, by + 38, b, c, 0, tw), u.bar(tx, by + 68, tw, 9, runs ? q.active / all : 1 - left, c);
        }
        if (!m && g.tutor < 0 && told == q.job && time - toldAt < 10 && q.power <= 0) { // you have just become this
            const float bw = tmin(900.0f, W - 80);
            powerCard(mid - bw / 2, H * .70f, bw, q.job, q.crew, false);
        }
        // the ground around you
        if (!g.range) {
            const float s = 250, ox = 40, oy = by - s - 14, z = m && isAir(m->kind) ? .16f : .065f;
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
            for (int k = 1; k <= MATES; k++)
                if (g.f[g.me + k].alive && g.f[g.me + k].ride < 0) dot_(g.f[g.me + k].p, 4, GOLD, false, false);
            for (size_t i = 0, every = 1 + g.per / 5000; i < g.f.size(); i += every) {
                const Fighter& e = g.f[i];
                if ((int)i == g.me || e.mate || !e.alive || e.ride >= 0 || (e.crew != q.crew && e.loud <= 0 && !(g.scan > 0 && flat(e.p - q.p) < 130))) continue;
                if (g.per <= 400) { dot_(e.p, 3.2f, rgba(CREWCOL[e.crew]), false, false); continue; }
                const float px = (mapU(e.p.x) - cu) / z * s, py = (mapV(e.p.z) - cv) / z * s; // hundreds around you: plain small squares
                if (fabsf(px) < s / 2 - 2 && fabsf(py) < s / 2 - 2) u.rect(ox + s / 2 + px - 1.5f, oy + s / 2 + py - 1.5f, 3, 3, rgba(CREWCOL[e.crew]));
            }
            for (const Machine& e : g.m)
                if (e.alive && (e.crew == q.crew || e.shown > 0 || e.flash > 0 || isGiant(e.kind) || (e.driver >= 0 && flat(e.p - q.p) < 160))) dot_(e.p, isGiant(e.kind) ? 9.0f : 5.0f, rgba(CREWCOL[e.crew]), true, false);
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
            const char* what = e.gun >= 0 ? GUN[e.gun].name : "THE LAND";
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
            u.fit(T_HEAD, mid, fy, e.s, (e.crew >= 0 ? rgba(CREWCOL[e.crew]) : INK) * a, .5f, clampf(W - 1290, 520, 880)), fy += 38; // never into the list of kills beside it
        }
        if (m) {
            char t[200];
            const std::string drives = std::string(key(KB_FWD)) + " " + key(KB_LEFT) + " " + key(KB_BACK) + " " + key(KB_RIGHT), out = std::string(key(KB_USE)) + (isAir(m->kind) ? "  jump out" : "  climb out");
            if (q.chair) snprintf(t, sizeof t, "%s%s", mgun >= 0 ? "MOUSE  turn and fire the gun    " : "", out.c_str());
            else if (m->kind == C_SHIP || m->kind == C_DROP) snprintf(t, sizeof t, "%s  tilt    %s / %s  more and less power    MOUSE  turn    %s%s", drives.c_str(), key(KB_JUMP), key(KB_CROUCH), m->kind == C_SHIP ? "RIGHT MOUSE  rockets    " : "", out.c_str());
            else if (m->kind == C_INTER) snprintf(t, sizeof t, "%s / %s  more and less power    MOUSE  steer    %s  afterburner    %s", key(KB_FWD), key(KB_BACK), key(KB_RUN), out.c_str());
            else if (m->kind == C_ARTY) snprintf(t, sizeof t, "Stand still, look where it should land, 120 to 900 m, and hold the left button    %s", out.c_str());
            else if (isGiant(m->kind)) snprintf(t, sizeof t, "%s  move    MOUSE  aim    %s  what only this one can do    %s", drives.c_str(), key(KB_POWER), out.c_str());
            else if (m->kind == C_TRUCK) snprintf(t, sizeof t, "%s  drive    %s  troops, supply or flak    %s", drives.c_str(), key(KB_WORK), out.c_str());
            else if (m->kind == C_TANK) snprintf(t, sizeof t, "%s  drive    MOUSE  turret    %s  smoke    %s", drives.c_str(), key(KB_POWER), out.c_str());
            else if (m->kind == C_APC) snprintf(t, sizeof t, "%s  drive    Stand still and the ramp comes down    %s", drives.c_str(), out.c_str());
            else snprintf(t, sizeof t, "%s  drive    %s  boost    %s", drives.c_str(), key(KB_RUN), out.c_str());
            if (m->age < 20 && g.tutor < 0) u.fit(T_TEXT, mid, q.job == J_CREWMAN ? H - 180 : H - 84, t, INK, .5f, W - 940);
        } else {
            const int k = g.range ? -1 : g.within(g.me), d = g.lying(q);
            if (k < 0 && d >= 0) snprintf(b, sizeof b, "%s  pick up the %s", key(KB_USE), GUN[g.drop[d].gun].name), u.text(T_TEXT, mid, H * .64f, b, INK, .5f);
            if (k >= 0) snprintf(b, sizeof b, "%s  climb into the %s%s", key(KB_USE), craftName(g.m[k].kind, g.m[k].make), g.m[k].driver < 0 ? "" : g.freeSeat(g.m[k]) >= 0 ? ", there is a seat left" : ", a bot makes room"), u.text(T_TEXT, mid, H * .64f, b, INK, .5f);
            else if (!g.range && g.stealAt >= 0 && g.stealAt < (int)g.m.size()) {
                const Machine& o = g.m[g.stealAt];
                snprintf(b, sizeof b, "Hold %s  %s the %s", key(KB_USE), o.riders() ? "throw them out of" : "steal", craftName(o.kind, o.make)), u.text(T_TEXT, mid, H * .64f, b, GOLD, .5f);
                if (g.stealT > 0) u.bar(mid - 130, H * .64f + 34, 260, 9, g.stealT, GOLD);
            }
        }
        if (!torchKnown && !g.range && g.dark() > .5f && (!m || q.chair == 0)) snprintf(b, sizeof b, "%s  %s", key(KB_TORCH), m ? "headlights" : "flashlight"), u.text(T_TEXT, mid, H * .59f, b, INK, .5f); // until you have used it once
        if (!g.range) warMarks(mid, mh, here);
        if (g.tutor >= 0) tutorPanel(mid, H - 262);
        else if (!m && !g.range) lessons(mid, H - 190);
        if (wheelOpen()) drawWheel();
    }
    void warMarks(float mid, float mh, int here) { // what the new trades of the war have to tell
        const Fighter& q = g.f[g.me];
        const Machine* m = q.ride >= 0 ? &g.m[q.ride] : 0;
        char b[128];
        float x, y;
        // the giants, wherever they are, and the pieces of the one in front of you
        for (size_t i = 0; i < g.m.size(); i++) {
            const Machine& o = g.m[i];
            if (!o.alive || !isGiant(o.kind) || (int)i == q.ride) continue;
            const float d = flat(o.p - q.p);
            if (onGlass(o.p + V(0, CRAFT[o.kind].half.y * 2 + 8, 0), x, y)) snprintf(b, sizeof b, "%s  %d m", craftName(o.kind, o.make), (int)d), u.text(T_SMALL, x, y - 20, b, rgba(CREWCOL[o.crew]), .5f);
            if (d > 320 || o.crew == q.crew) continue;
            const Xf t = aimXf(o.p, o.yaw, o.pitch, o.roll);
            const Piece* P = PIECE[o.kind - C_GIANT];
            bool others = false;
            for (int k = 0; k < GPARTS; k++) others = others || (P[k].name && P[k].what != GP_HEART && o.part[k] > 0);
            for (int k = 0; k < GPARTS; k++) {
                if (!P[k].name || o.part[k] <= 0 || !onGlass(mul(t, P[k].c), x, y)) continue;
                const bool heart = P[k].what == GP_HEART;
                if (heart && others) continue; // nobody can hurt that yet
                const float all = CRAFT[o.kind].hp * P[k].share;
                u.ring(x, y, 9, heart ? BAD : GOLD), u.bar(x - 32, y + 13, 64, 6, o.part[k] / all, heart ? BAD : GOLD);
                if (len(V(x - mid, y - mh, 0)) < 120) u.text(T_SMALL, x, y + 20, P[k].name, INK, .5f);
            }
        }
        for (const Fighter& e : g.f) // pointed out by your side
            if (e.alive && e.shown > 0 && e.ride < 0 && e.crew != q.crew && flat(e.p - q.p) < 260 && onGlass(e.p + V(0, 2.1f, 0), x, y)) u.tri(x - 6, y - 10, x + 6, y - 10, x, y - 1, rgba(CREWCOL[e.crew]));
        for (const Machine& e : g.m)
            if (e.alive && e.shown > 0 && e.crew != q.crew && !isGiant(e.kind) && onGlass(e.p + V(0, 4, 0), x, y)) u.tri(x - 9, y - 14, x + 9, y - 14, x, y, rgba(CREWCOL[e.crew]));
        for (int i = 0; i < GROUPS; i++) { // where you sent them
            const Game::Cmd& c = g.cmd[i];
            if (c.kind < 0 || (i == 0 && g.order)) continue;
            if (onGlass((c.site >= 0 ? w->site[c.site].p + V(0, 24, 0) : c.at + V(0, 1, 0)), x, y)) u.ring(x, y, 12, { 1, .95f, .6f, 1 }), u.text(T_SMALL, x, y + 14, GROUPNAME[i], { 1, .95f, .6f, 1 }, .5f);
        }
        // the lights of this base
        if (here >= 0 && here < w->bases && w->site[here].lit && g.hold[here].owner >= 0) {
            const Hold& h = g.hold[here];
            const bool own = h.owner == q.crew;
            if (len(q.p - w->site[here].power) < 3.6f && !m) {
                snprintf(b, sizeof b, own ? (h.cut >= 1 ? "Repairing the power" : "The power switch. Keep them away from it") : h.cut >= 1 ? "The power is off. Keep them away from it" : "Cutting the power");
                u.text(T_TEXT, mid, mh + 150, b, own == (h.cut >= 1) || !own ? GOLD : INK, .5f);
                if (h.work > 0) u.bar(mid - 150, mh + 186, 300, 10, h.work, own ? FOAM : GOLD);
            } else if ((own && (h.cut >= 1 || h.work > 0)) || (!own && h.cut < 1)) {
                if (onGlass(w->site[here].power + V(0, 1.2f, 0), x, y)) { const Rgba c = own ? BAD : GOLD; u.tri(x + 3, y - 13, x - 8, y + 3, x + 2, y + 2, c), u.tri(x - 3, y + 13, x + 8, y - 3, x - 2, y - 2, c), u.text(T_SMALL, x, y + 15, "POWER", c, .5f); }
            }
        }
        if (here >= 0 && g.hold[here].cut >= 1) u.text(T_SMALL, mid, 162, "NO POWER: NOBODY DEPLOYS HERE", BAD, .5f);
        if (g.coreBy >= 0) snprintf(b, sizeof b, "%s HOLDS THE CORE  %d:%02d", CREW[g.coreBy], (int)tmax(0.0f, COREHOLD - g.coreT) / 60, (int)tmax(0.0f, COREHOLD - g.coreT) % 60), u.text(T_SMALL, mid, 66, b, rgba(CREWCOL[g.coreBy]), .5f);
        // a mason's next piece
        if (q.job == J_MASON && !m) {
            const Work& k = WORK[g.work];
            snprintf(b, sizeof b, "%s  %s, %d material", key(KB_WORK), k.name, (int)k.stuff);
            u.panel(u.W - 440, u.H - 128 - 168, 400, 44, SEA), u.fit(T_SMALL, u.W - 424, u.H - 128 - 160, b, g.stuff >= k.stuff ? INK : BAD, 0, 250), u.bar(u.W - 160, u.H - 128 - 150, 106, 9, g.stuff / 100, FOAM);
            if (q.slot == SL_TOOL) u.text(T_SMALL, mid, mh + 120, g.workOk ? "Left button: begin here, hold to build" : "No room here", g.workOk ? FOAM : BAD, .5f);
        }
        // the hour and the sky
        {
            const int min_ = (int)fmod(g.dayClock, 1440);
            snprintf(b, sizeof b, "%02d:%02d  %s", min_ / 60, min_ % 60, WEATHER[g.sky.now].name);
            u.text(T_SMALL, u.W - 40, 52, b, DIM, 1);
        }
        if (g.medalT > 0 && g.medalNew >= 0) { // a medal, for all to see
            const float a = clampf(g.medalT, 0, 1) * clampf((6 - g.medalT) * 4, 0, 1), px = u.W / 2 - 230, py = u.H * .24f;
            u.panel(px, py, 460, 104, { .03f, .06f, .07f, .92f * a }), medal(px + 62, py + 64, 26, a > .5f ? g.medalNewStep : 0);
            u.text(T_SMALL, px + 118, py + 14, g.medalNewStep == 3 ? "GOLD MEDAL" : g.medalNewStep == 2 ? "SILVER MEDAL" : "BRONZE MEDAL", GOLD * a), u.fit(T_HEAD, px + 118, py + 42, MEDAL[g.medalNew].name, INK * a, 0, 320);
        }
    }
    void scores() {
        const float pw = 1140, x = u.W / 2 - pw / 2, y = 180;
        u.rect(0, 0, u.W, u.H, { .02f, .05f, .06f, .72f });
        u.text(T_TITLE, x, y - 88, "SCORES", INK);
        for (int c = 0; c < CREWS; c++) {
            std::vector<int> o;
            for (size_t i = 0; i < g.f.size(); i++)
                if (g.f[i].crew == c) o.push_back((int)i);
            std::partial_sort(o.begin(), o.begin() + 16, o.end(), [&](int a, int b) { return g.f[a].score > g.f[b].score; });
            float cx = x + c * 385, cw = 370;
            u.panel(cx, y, cw, 670, SEA);
            u.text(T_SMALL, cx + cw - 110, y + 82, "K / D", GOLD, 1), u.text(T_SMALL, cx + cw - 18, y + 82, "POINTS", GOLD, 1);
            u.text(T_HEAD, cx + 18, y + 10, CREW[c], rgba(CREWCOL[c]));
            char b[64];
            snprintf(b, sizeof b, "%d bases here, %d map%s", g.owned(c), mapsOf(c), mapsOf(c) == 1 ? "" : "s");
            u.text(T_SMALL, cx + 18, y + 48, b, DIM);
            bool shown = false;
            for (int k = 0; k < 16; k++) {
                int i = o[k];
                if (k == 15 && !shown && g.me >= 0 && g.f[g.me].crew == c) i = g.me;
                shown = shown || i == g.me;
                Rgba col = i == g.me ? GOLD : INK;
                float yy = y + 116 + k * 33;
                u.fit(T_SMALL, cx + 18, yy, g.nameOf(i), col, 0, 178);
                snprintf(b, sizeof b, "%d / %d", g.f[i].kills, g.f[i].deaths);
                u.text(T_SMALL, cx + cw - 110, yy, b, col, 1);
                snprintf(b, sizeof b, "%d", (int)g.f[i].score);
                u.text(T_SMALL, cx + cw - 18, yy, b, col, 1);
            }
        }
    }
    // ---- the menus. A strip on top with four tabs is the same everywhere; under it one page at a time
    static constexpr float TOP = 84, EDGE = 50;
    int bench = 0, grab = 0;                     // the kind of gun on the bench, KINDS for your own gear; the slider that is being dragged
    int benchArmy = -1, benchPage = 0, trying = -1; // whose version; its parts or its skins; the skin you look at but do not wear
    void lay(int kind, int army) { bench = kind, benchArmy = army, trying = -1; }
    // ---- what is yours. id: kind times 3 plus army
    bool opened(int kind) const { return rankOf(cfg.xp) >= opensAt(KINDLEVEL[kind], cfg.prestige) || (kind < JOBS && jobOpen(kind)); } // a class keeps its gun
    bool owns(int id) const { return KINDLEVEL[id / 3] <= 1 || (cfg.looks[id] >> 25 & 1) || (id / 3 < JOBS && jobOwned(id / 3, id % 3)); } // what is there from the start, everybody has in all three armies
    void grant(int crew) { // your army's version of what your rank has opened is free, unless one of the three is yours already
        grantMore(crew);
        for (int k = 0; k < KINDS; k++)
            if (opened(k) && !owns(k * 3) && !owns(k * 3 + 1) && !owns(k * 3 + 2)) cfg.looks[k * 3 + crew] |= 1 << 25, save = true;
    }
    int levelOf(int id, int part) const {
        int v = cfg.arms[id];
        while (part--) v /= TUNEMAX + 1;
        return v % (TUNEMAX + 1);
    }
    void raise(int id, int part) {
        int one = 1;
        while (part--) one *= TUNEMAX + 1;
        cfg.arms[id] += one;
    }
    int chosen(int job_, int slot) const { // the kind this class takes along: what you picked, if your army's is yours
        const int k = cfg.with[job_][slot];
        return k >= 0 && k < KINDS && fitsSlot(job_, slot, k) && opened(k) && owns(k * 3 + cfg.crew) ? k : slot == 0 ? job_ : slot == 1 ? KD_CARBINE : KD_LIGHT;
    }
#include "shop.inl"
    static int byRank(int i) { // the kinds in the order they open
        static int o[KINDS];
        static const bool made = [] {
            for (int k = 0; k < KINDS; k++) o[k] = k;
            std::stable_sort(o, o + KINDS, [](int a, int b) { return KINDLEVEL[a] < KINDLEVEL[b]; });
            return true;
        }();
        (void)made;
        return o[i];
    }
    void about_(char* b, size_t n, int gun) const { // its numbers as it is upgraded now
        const Gun& G = GUN[gun];
        const u8* l = g.lvl[gun];
        const float dmg = G.dmg * tuned(T_DMG, l[T_DMG]), rate = G.rate * tuned(T_RATE, l[T_RATE]), again = G.reload * (g.ups[U_HANDS] ? .75f : 1) * tuned(T_RELOAD, l[T_RELOAD]);
        if (is(gun, TR_BATON)) snprintf(b, n, "%.0f damage, %.1f blows a second", dmg, rate);
        else if (G.pellets > 1) snprintf(b, n, "%.1f x%d damage, %.1f a second, %d shots, %.1f s reload", dmg, G.pellets, rate, (int)g.myMag(gun, l[T_MAG]), again);
        else if (G.mag > 1) snprintf(b, n, "%.0f damage, %.1f a second, %d shots, %.1f s reload", dmg, rate, (int)g.myMag(gun, l[T_MAG]), again);
        else snprintf(b, n, "%.0f damage, one shot, %.1f s reload", dmg, again);
    }
    static const char* num(int v) { // 100,000
        static char s[4][24];
        static int k = 0;
        k = (k + 1) & 3;
        if (v >= 1000000) snprintf(s[k], 24, "%d,%03d,%03d", v / 1000000, v / 1000 % 1000, v % 1000);
        else if (v >= 1000) snprintf(s[k], 24, "%d,%03d", v / 1000, v % 1000);
        else snprintf(s[k], 24, "%d", v);
        return s[k];
    }
    void veil(float a) { u.rect(0, TOP, u.W, u.H - TOP, { .02f, .045f, .055f, a }); }
    void tabs() {
        static const int TABS = 6;
        static const char* const NAME[TABS] = { "WAR", "LOADOUT", "ARMORY", "GARAGE", "RECORD", "SETTINGS" };
        static const int PAGE[TABS] = { PG_TITLE, PG_BARRACKS, PG_UPGRADES, PG_GARAGE, PG_RECORD, PG_SETTINGS };
        int now = 0;
        for (int i = 1; i < TABS; i++) if (page == PAGE[i]) now = i;
        u.rect(0, 0, u.W, TOP, { .03f, .06f, .07f, .96f }), u.rect(0, TOP - 2, u.W, 2, LINE);
        // rank and credits at the right end. What is left of the width is for the tabs, which shrink in a narrow window
        const int r = rankOf(cfg.xp), a = xpFor(r), b_ = xpFor(r + 1);
        char b[64];
        snprintf(b, sizeof b, "%s credits", num(cfg.credits));
        const float right = u.W - EDGE - u.fit(T_HEAD, u.W - EDGE, 25, b, GOLD, 1, 330) - 44;
        if (cfg.prestige) snprintf(b, sizeof b, "P%d  Rank %d", cfg.prestige, r);
        else snprintf(b, sizeof b, u.W > 1800 ? "Rank %d  %s" : "Rank %d", r, rankName(r));
        const float w2 = u.width(T_TEXT, b);
        u.text(T_TEXT, right - w2, 18, b, INK), u.bar(right - w2, 54, w2, 6, r < RANKS ? (float)(cfg.xp - a) / (b_ - a) : 1, GOLD, { .24f, .32f, .34f, 1 });
        const bool inWar = playing && !g.range; // the first tab is then the way back into it
        auto label = [&](int i) { return i || !inWar ? NAME[i] : "BATTLE"; };
        float all = 0;
        for (int i = 0; i < TABS; i++) all += u.width(T_HEAD, label(i)) + 40;
        const float fit_ = tmin(1.0f, (right - w2 - 24 - EDGE) / all);
        float w_ = 0;
        for (float x = EDGE, i_ = 0; i_ < TABS; i_++, x += w_ + 4) {
            const int i = (int)i_;
            w_ = (u.width(T_HEAD, label(i)) + 40) * fit_ - 4;
            const bool hot = u.in(x, 0, w_, TOP);
            if (i == now) u.rect(x, 0, w_, TOP - 2, { .10f, .16f, .18f, 1 }), u.rect(x, TOP - 6, w_, 6, GOLD);
            u.fit(T_HEAD, x + w_ / 2, 25, label(i), i == now ? INK : hot ? GOLD : !i && inWar ? FOAM : DIM, .5f, w_ - 36 * fit_ + 1);
            u.over = u.over || (hot && i != now);
            if (hot && u.click && i != now) {
                u.click = false, u.heard = true;
                if (!now) from = page;
                page = i ? PAGE[i] : from, trying = back = -1;
            }
        }
    }
    bool drag(int id, float x, float y, float w_, float& t, const Keys& k) { // t from 0 to 1; true while it is being moved
        const bool hot = u.in(x - 18, y - 10, w_ + 36, 44);
        if (!k.mb[0]) grab = 0;
        else if (hot && u.click) grab = id, u.click = false;
        u.over = u.over || hot;
        if (grab == id) t = clampf((u.mx - x) / w_, 0, 1);
        u.bar(x, y + 6, w_, 12, t, GOLD), u.disc(x + w_ * t, y + 12, hot || grab == id ? 17.0f : 14.0f, INK);
        return grab == id;
    }
    void slider(int id, float x, float y, float w_, const char* name, int& v, int lo, int hi, const Keys& k) {
        float t = (float)(v - lo) / (hi - lo);
        u.text(T_HEAD, x, y, name, INK);
        u.text(T_HEAD, x + w_, y, num(v), GOLD, 1);
        if (drag(id, x + 4, y + 48, w_ - 8, t, k)) v = lo + (int)(t * (hi - lo) + .5f), save = true;
    }
    void army(float x, float y, float w_, const Keys& k) { // from 100 to 100,000 on each side; every third of the way is ten times as many
        float t = logf(cfg.army / (float)ARMY_LO) / logf(ARMY_HI / (float)ARMY_LO);
        char b[128];
        u.text(T_HEAD, x, y, "ARMY SIZE", INK);
        snprintf(b, sizeof b, "%s on each side", num(cfg.army));
        u.text(T_HEAD, x + w_, y, b, GOLD, 1);
        if (drag(99, x + 4, y + 48, w_ - 8, t, k)) {
            const float v = ARMY_LO * powf(ARMY_HI / (float)ARMY_LO, t), step = powf(10, floorf(log10f(v) + 1e-4f) - 1);
            cfg.army = tmin(ARMY_HI, tmax(ARMY_LO, (int)(floorf(v / step + .5f) * step + .5f))), save = true;
        }
        static const int MARK[4] = { 100, 1000, 10000, 100000 };
        for (int i = 0; i < 4; i++) u.text(T_SMALL, x + 4 + (w_ - 8) * i / 3, y + 78, num(MARK[i]), DIM, i / 3.0f);
        snprintf(b, sizeof b, "%s fighters on the map.%s%s", num(cfg.army * CREWS), cfg.army > 30000 ? " This will be a slideshow." : cfg.army > 10000 ? " This will run slow." : cfg.army > 3000 ? " Needs a fast PC." : "", playing ? " Counts from your next battle." : "");
        u.text(T_SMALL, x, y + 106, b, cfg.army > 30000 ? BAD : cfg.army > 3000 ? GOLD : DIM);
    }
    void titleScreen(const Keys& k) {
        // left the ten maps, right your army, the map you picked, and the way there
        const float H = u.H, s = tmin(940.0f, u.H - TOP - 100), x0 = EDGE, y0 = TOP + 26, rx = x0 + s + 40, rw = u.W - rx - EDGE;
        char b[160];
        veil(.52f);
        u.panel(x0, y0, s, H - y0 - 40, SEA * .9f), warMap(x0 + 62, y0 + 52, s - 124);
        snprintf(b, sizeof b, "WAR %d", cfg.warNo), u.text(T_HEAD, x0 + 24, y0 + 14, b, GOLD);
        u.fit(T_SMALL, x0 + s - 24, y0 + 20, "The last army that still holds a map wins the war.", DIM, 1, s - 220);
        u.fit(T_SMALL, x0 + 24, H - 74, "Click a map to pick it. Its ring shows who holds the bases. It pulses while they fight there.", INK, 0, s - 48);
        u.text(T_LOGO, rx + rw / 2, y0 - 14, "LAST ASCENT", INK, .5f, true, tmin(1.0f, rw / tmax(1.0f, u.width(T_LOGO, "LAST ASCENT"))));
        if (warNote) snprintf(b, sizeof b, warNote == 1 ? "YOUR ARMY WON WAR %d.  +%s CREDITS. A new war begins." : "YOUR ARMY LOST WAR %d.  +%s CREDITS. A new war begins.", cfg.warNo - 1, num(warPay));
        const bool fresh = cfg.taught < 5 && !cfg.counts[N_BATTLE]; // nobody has shown you anything yet
        u.fit(T_TEXT, rx + rw / 2, y0 + 142, warNote ? b : fresh ? "New here? The first mission shows you how it works, in about 5 minutes." : "Three armies, ten maps, one broken tower, and a last ride up.", warNote == 1 ? GOLD : warNote ? BAD : INK, .5f, rw);
        float y = y0 + 190;
        const float cw = (rw - 20) / 3;
        for (int c = 0; c < CREWS; c++) {
            const float x = rx + c * (cw + 10);
            const bool hot = u.in(x, y, cw, 132), on = cfg.crew == c, gone = outOf(c);
            u.panel(x, y, cw, 132, on ? Rgba{ .11f, .18f, .20f, .96f } : hot ? Rgba{ .09f, .15f, .17f, .94f } : SEA);
            u.rect(x + 14, y, cw - 14, on ? 9.0f : 4.0f, rgba(CREWCOL[c], on ? 1 : .6f));
            u.fit(T_HEAD, x + 18, y + 18, CREW[c], rgba(CREWCOL[c]), 0, cw - 36);
            snprintf(b, sizeof b, "%.0f health, speed x%.2f", 100 * ARMY[c].hp, ARMY[c].speed), u.fit(T_SMALL, x + 18, y + 58, b, on ? INK : DIM, 0, cw - 36);
            if (gone) snprintf(b, sizeof b, "No map left");
            else snprintf(b, sizeof b, "%d map%s%s", mapsOf(c), mapsOf(c) == 1 ? "" : "s", ownerOf(c) == c ? "" : ", home lost");
            u.fit(T_SMALL, x + 18, y + 80, b, gone || ownerOf(c) != c ? BAD : DIM, 0, cw - 36);
            u.fit(T_SMALL, x + 18, y + 102, on ? "YOUR ARMY" : gone ? "" : "Click to join", on ? rgba(CREWCOL[c]) : DIM, 0, cw - 36);
            u.over = u.over || (hot && !on && !gone);
            if (hot && u.click && !gone) cfg.crew = c, save = true, u.click = false, u.heard = true, hangarArmy = benchArmy = -1, aimTarget();
        }
        y += 148;
        const int m = target, own = ownerOf(m);
        u.panel(rx, y, rw, 196, SEA);
        u.fit(T_TITLE, rx + 24, y + 12, MAPDEF[m].name, INK, 0, rw - 48), u.fit(T_TEXT, rx + 24, y + 76, MAPDEF[m].text, DIM, 0, rw - 48);
        int held[CREWS + 1] = {};
        for (int i = 0; i < basesOn(m); i++) held[baseOf(m, i) < 0 ? CREWS : baseOf(m, i)]++;
        if (fought(m)) snprintf(b, sizeof b, "Fought over. Halden %d, Verdant %d, Accord %d, nobody %d of %d bases", held[0], held[1], held[2], held[3], basesOn(m));
        else snprintf(b, sizeof b, "Quiet. All %d bases belong to %s", basesOn(m), own >= 0 ? CREW[own] : "nobody");
        u.fit(T_TEXT, rx + 24, y + 110, b, own >= 0 ? rgba(CREWCOL[own]) : INK, 0, rw - 48);
        static const char* const GOAL[4] = { "The fortress falls last, after the 7 bases around it. 30 minutes.", "7 bases win the battle. 30 minutes.", "7 bases win the battle. 30 minutes.", "Hold 3 bases beside the core, take it, and keep it for 5 minutes." };
        u.fit(T_SMALL, rx + 24, y + 146, GOAL[MAPDEF[m].design], INK, 0, rw - 48);
        y += 210;
        const bool can = canFight(cfg.crew, m);
        const float part = fresh ? (rw - 10) / 2 : 0; // the first time the mission stands first
        if (fresh && u.button(rx, y, part, 84, "FIRST MISSION", true, GOLD, true)) { leaveFor(MAP_1, 1); return; }
        if (u.button(rx + (fresh ? part + 10 : 0), y, fresh ? part : rw, 84, can ? (own == cfg.crew ? "DEFEND THIS MAP" : fought(m) ? "JOIN THE BATTLE" : "ATTACK THIS MAP") : own == cfg.crew ? "YOURS, AND QUIET" : m < 3 ? "HOLD BOTH MAPS BESIDE IT FIRST" : "NOT NEXT TO A MAP OF YOURS", can, GOLD, can && !fresh)) { leaveFor(m); return; }
        y += 98;
        u.panel(rx, y, rw, 148, SEA), army(rx + 24, y + 10, rw - 48, k), y += 162;
        const float bw = (rw - 20 - 110) / 2;
        if (!fresh && u.button(rx, y, bw, 64, "FIRST MISSION", true, FOAM, cfg.taught < 5)) { leaveFor(MAP_1, 1); return; }
        if (u.button(fresh ? rx : rx + bw + 10, y, fresh ? 2 * bw + 10 : bw, 64, "TESTING RANGE", true, FOAM)) { openRange(); return; }
        if (u.button(rx + 2 * (bw + 10), y, 110, 64, "QUIT")) quit = true;
    }
    void settings(const Keys& k) {
        veil(.80f);
        const float w_ = 640, x = u.W / 2 - w_ - 30, x2 = u.W / 2 + 30, y = 196, h = 690;
        for (int i = 0; i < 2; i++) // two halves of the page
            if (u.button(x + i * 244, 118, 230, 56, i ? "KEYS" : "GENERAL", true, GOLD, keys_ == (i == 1))) keys_ = i == 1, asking = -1;
        u.panel(x, y, w_, h, SEA), u.panel(x2, y, w_, h, SEA);
        char b[96];
        if (keys_) {
            if (asking >= 0)
                for (int c = 0; c < 256; c++)
                    if (k.hit[c] && bindable(c)) { // whoever had that key gets the old one, so nothing is ever without
                        for (int& o : cfg.key)
                            if (o == c) o = cfg.key[asking];
                        cfg.key[asking] = c, asking = -1, save = u.heard = true;
                        break;
                    }
            for (int i = 0; i < KB_COUNT; i++) {
                const int rows = (KB_COUNT + 1) / 2;
                const float bx = (i < rows ? x : x2) + 34, yy = y + 12 + i % rows * tmin(47.0f, (h - 16) / rows);
                u.text(T_TEXT, bx, yy + 5, BIND[i].name, INK);
                if (u.button(bx + w_ - 68 - 240, yy, 240, 40, asking == i ? "PRESS A KEY" : key(i), true, GOLD, asking == i)) asking = asking == i ? -1 : i;
            }
            const bool on = sure == 8 && sureT > 0; // below the list, and it asks first
            if (u.button(x2 + w_ - 400, y + h + 24, 400, 62, on ? "SURE? CLICK AGAIN" : "RESET ALL KEYS", true, BAD, on)) {
                if (on) for (int i = 0; i < KB_COUNT; i++) cfg.key[i] = BIND[i].key, asking = -1, save = true, sureT = 0;
                else sure = 8, sureT = 4;
            }
            u.fit(T_SMALL, x, y + h + 24, "Click a key, then press the new one. Escape cancels.", INK, 0, 2 * w_ + 60 - 430);
            u.fit(T_SMALL, x, y + h + 52, "Left mouse fires, right mouse aims, the wheel changes weapons.", DIM, 0, 2 * w_ + 60 - 430);
            return;
        }
        slider(1, x + 34, y + 26, w_ - 68, "VOLUME", cfg.volume, 0, 100, k), slider(2, x + 34, y + 156, w_ - 68, "MUSIC", cfg.music, 0, 100, k);
        slider(3, x + 34, y + 286, w_ - 68, "MOUSE SPEED", cfg.sens, 10, 300, k), slider(5, x + 34, y + 416, w_ - 68, "MOUSE SPEED, AIMING", cfg.aimSens, 10, 300, k), slider(4, x + 34, y + 546, w_ - 68, "FIELD OF VIEW", cfg.fov, 65, 115, k);
        int row = 0;
        auto flip = [&](const char* n, const char* what, int& v, const char* on = "ON", const char* off = "OFF") {
            const float yy = y + 20 + row++ * 83;
            u.text(T_HEAD, x2 + 34, yy, n, INK), u.text(T_SMALL, x2 + 34, yy + 36, what, DIM);
            if (u.button(x2 + w_ - 34 - 170, yy, 170, 58, v ? on : off, true, GOLD, v != 0)) v ^= 1, save = cfgDirty = true;
        };
        flip("FULLSCREEN", "F11 does the same", cfg.fullscreen), flip("VSYNC", "No tearing, slower to react", cfg.vsync), flip("SHOW FPS", "Pictures a second, top right", cfg.fps), flip("INVERT MOUSE", "Pull back to look up", cfg.invert);
        flip("AIM", "Right mouse: hold, or press once", cfg.holdAim, "HOLD", "TOGGLE");
        snprintf(b, sizeof b, "%s: hold it, or press once", key(KB_RUN)), flip("RUN", b, cfg.holdRun, "HOLD", "TOGGLE");
        snprintf(b, sizeof b, "%s: hold it, or press once", key(KB_CROUCH)), flip("CROUCH", b, cfg.holdCrouch, "HOLD", "TOGGLE");
        flip("GORE", "Blood and lost limbs", cfg.gore);
        const bool on = sure == 3 && sureT > 0; // the first click only asks
        const bool hit = u.button(x, y + h + 24, 420, 62, on ? "SURE? CLICK AGAIN" : "RESET SAVE", true, BAD, on);
        u.text(T_SMALL, x + 448, y + h + 30, wiped > 0 ? "Done. You start from nothing." : "Deletes your rank, credits, upgrades, orders and record for good.", wiped > 0 ? GOLD : INK);
        u.text(T_SMALL, x + 448, y + h + 58, playing ? "Ends this war. Settings and keys stay." : "Settings and keys stay.", DIM);
        if (hit && on) sureT = 0, wipe();
        else if (hit) sure = 3, sureT = 4, wiped = 0;
    }
    float wiped = 0;
    void wipe() { // everything earned is gone, everything set stays
        const Cfg old = cfg, fresh;
        cfg = fresh;
        memcpy(cfg.key, old.key, sizeof cfg.key), memcpy(cfg.feel, old.feel, sizeof cfg.feel);
        cfg.gore = old.gore, cfg.aimSens = old.aimSens, cfg.holdAim = old.holdAim, cfg.holdRun = old.holdRun, cfg.holdCrouch = old.holdCrouch, cfg.fps = old.fps;
        cfg.volume = old.volume, cfg.music = old.music, cfg.sens = old.sens, cfg.fov = old.fov, cfg.invert = old.invert, cfg.fullscreen = old.fullscreen, cfg.vsync = old.vsync, cfg.crew = old.crew, cfg.army = old.army;
        newWar(), g.tags.clear(), g.wrecks.clear();
        title(); // the war under way knows your old rank and would write it back
        g.xp = 0, g.credits = 0, g.bestStreak = 0, played = 0, job = J_MEDIC, bench = 0, arm();
        from = PG_TITLE, page = PG_SETTINGS, wiped = 5, save = true;
    }
    bool keys_ = false; // the settings show the keys
    int asking = -1, sure = 0; // the action that waits for its new key; what has been clicked once and needs a second click
    float sureT = 0;
    void arm() { // everything bought and chosen, given to the war
        for (int i = 0; i < UPS; i++) g.ups[i] = cfg.ups >> i & 1;
        for (int i = 0; i < KITS; i++) {
            for (int k = 0; k < GUNUPS; k++)
                for (int t : PARTOF[k]) g.lvl[G_KIT0 + i][t] = (u8)levelOf(i, k);
            g.skinOf[G_KIT0 + i] = (u8)wornIn(cfg.looks[i]);
        }
        armMore();
        g.sight = cfg.sight, g.barrel = cfg.barrel;
        if (!g.range) g.ammoType = cfg.ammo && cfg.parts >> (PARTS + cfg.ammo - 1) & 1 ? cfg.ammo : 0;
        if (g.range) { // the plain gun, so that the numbers mean the same for everybody
            g.sight = g.barrel = 0, memset(g.lvl, 0, sizeof g.lvl);
            for (bool& b : g.ups) b = false;
        }
    }
    int poor = 0; // so many credits were missing
    float poorT = 0;
    bool price(float x, float y, float w_, float h, int cost) { // a button that says what it costs. Too dear: it can still be pressed, and tells you what is missing
        const bool can = cfg.credits >= cost;
        char b[32];
        u.fit(T_SMALL, x + w_ / 2, y + h + 1, "CREDITS", can ? GOLD : DIM * .7f, .5f, w_);
        snprintf(b, sizeof b, "%s", num(cost));
        const bool hit = u.button(x, y, w_, h, "", can);
        u.fit(T_HEAD, x + w_ / 2, y + h / 2 - 18, b, can ? INK : DIM * .6f, .5f, w_ - 20);
        if (can) return hit && pay(cost);
        if (u.in(x, y, w_, h) && u.click) u.click = false, pay(cost);
        return false;
    }
    bool pay(int cost) {
        if (cfg.credits < cost) { g.tell(S_NO, .5f), poor = cost - cfg.credits, poorT = 2.5f; return false; }
        cfg.credits -= cost, save = true, g.tell(S_BUY, .8f);
        return true;
    }
    void tuneText(char* b, size_t n, int gun, int t, int level) const { // what it really comes to
        const Gun& G = GUN[gun];
        const float k = tuned(t, level);
        if (t == T_DMG) snprintf(b, n, G.pellets > 1 ? "%.1f x%d damage" : "%.1f damage", G.dmg * k, G.pellets);
        else if (t == T_RATE) snprintf(b, n, "%.1f a second", G.rate * k);
        else if (t == T_MAG) snprintf(b, n, "%d shots", (int)g.myMag(gun, level));
        else if (t == T_RELOAD) snprintf(b, n, "%.2f s reload", G.reload * (g.ups[U_HANDS] ? .75f : 1) * k);
        else if (t == T_HANDLE) snprintf(b, n, "%.2f s to swap", .34f * weight(gun) * k);
        else snprintf(b, n, "x%.2f", k);
    }
    void carry(float x, float y, float w_) { // who takes the gun on the bench along, and a button to hand it over without a trip to LOADOUT
        char b[96];
        const int j = bench < KD_ROCKET && bench % KD_TUBED < JOBS && carries(bench % KD_TUBED, bench) == SL_CLASS ? bench % KD_TUBED : cfg.job;
        int slot = 0;
        while (slot < 3 && !fitsSlot(j, slot, bench)) slot++;
        if (benchArmy != cfg.crew) snprintf(b, sizeof b, "You carry it when you fight for the %s.", CREW[benchArmy]);
        else if (bench == KD_ROCKET) {
            const int want = opensAt(GADGET[GD_ROCKET].level, cfg.prestige);
            if (want > rankOf(cfg.xp)) snprintf(b, sizeof b, "You can carry it from rank %d on, as your gadget.", want);
            else snprintf(b, sizeof b, "Pick ROCKET LAUNCHER as the gadget in LOADOUT.");
        } else if (!jobOpen(j)) snprintf(b, sizeof b, "Only a %s carries it, and yours is not open yet.", TRADE[j].name);
        else if (slot > 2) return;
        else if (chosen(j, slot) == bench) { snprintf(b, sizeof b, "YOUR %s CARRIES IT", TRADE[j].name), u.fit(T_HEAD, x + w_ / 2, y + 18, b, FOAM, .5f, w_); return; }
        else {
            snprintf(b, sizeof b, "GIVE IT TO YOUR %s", TRADE[j].name);
            if (u.button(x, y, w_, 72, b, true, GOLD)) cfg.with[j][slot] = bench, save = true, arm();
            return;
        }
        u.wrap(T_SMALL, x, y + 8, w_, b, INK);
    }
    void armory() {
        const float W = u.W, lw = 330, rw = 500, rx = W - EDGE - rw, mx = EDGE + lw + 30, mw = rx - 30 - mx, y = 116;
        const bool gear = bench >= KINDS;
        if (benchArmy < 0) benchArmy = cfg.crew;
        const Rgba hue = rgba(CREWCOL[benchArmy]);
        char b[128];
        grant(cfg.crew), arm();
        if (gear) veil(.86f);
        // left: whose guns, and the 27 kinds in the order they open
        static const char* const WHOSE[3] = { "HALDEN", "VERDANT", "ACCORD" };
        for (int a = 0; a < 3; a++)
            if (cell(EDGE + a * (lw + 6) / 3, y, (lw - 12) / 3, 36, WHOSE[a], !gear && benchArmy == a, rgba(CREWCOL[a]))) lay(gear ? 0 : bench, a);
        for (int i = 0; i <= KINDS; i++) {
            const int kind = i < KINDS ? byRank(i) : (int)KINDS, id = kind * 3 + benchArmy;
            const float yy = y + 44 + i * 30 + (i == KINDS ? 8 : 0);
            const bool on = bench == kind, hot = u.in(EDGE, yy, lw, 28), open = i == KINDS || opened(kind), own = i == KINDS || owns(id);
            u.rect(EDGE, yy, lw, 28, on ? hue * .9f : hot ? Rgba{ .16f, .26f, .28f, .95f } : SEA);
            const Rgba ink = on ? Rgba{ .04f, .06f, .07f, 1 } : own && open ? INK : DIM * .75f;
            u.fit(T_SMALL, EDGE + 12, yy + 3, i < KINDS ? KIND[kind].name : "SOLDIER GEAR", ink, 0, lw - 128, !on);
            b[0] = 0;
            int sum = 0;
            if (i < KINDS)
                for (int k = 0; k < GUNUPS; k++) sum += levelOf(id, k);
            if (!open) snprintf(b, sizeof b, "RANK %d", opensAt(KINDLEVEL[kind], cfg.prestige));
            else if (!own) snprintf(b, sizeof b, "%s", num(UNLOCK));
            else if (sum) snprintf(b, sizeof b, "+%d", sum);
            u.text(T_SMALL, EDGE + lw - 12, yy + 3, b, on ? ink : !open ? DIM * .75f : own ? FOAM : GOLD, 1, !on);
            u.over = u.over || (hot && !on);
            if (hot && u.click) lay(kind, benchArmy), u.click = false, u.heard = true;
        }
        if (poorT > 0) snprintf(b, sizeof b, "%s credits short of that.", num(poor)), u.text(T_TEXT, EDGE, u.H - 56, b, BAD);
        else u.text(T_SMALL, EDGE, u.H - 52, "1 credit for every 7 points, plus 25 for an order and 100 for a rank. What you buy stays yours.", INK);
        if (gear) { // what helps you with any gun
            const float cw = (W - EDGE - mx - 24) / 2;
            for (int i = 0; i < UPS; i++) {
                const float bx = mx + (i & 1) * (cw + 24), by = y + (i / 2) * 150;
                const bool have = cfg.ups >> i & 1;
                u.panel(bx, by, cw, 130, SEA);
                u.fit(T_HEAD, bx + 26, by + 22, UP[i].name, have ? FOAM : INK, 0, cw - 220), u.fit(T_TEXT, bx + 26, by + 74, UP[i].text, DIM, 0, cw - (have ? 52 : 190));
                if (have) u.text(T_HEAD, bx + cw - 26, by + 22, "YOURS", FOAM, 1);
                else if (price(bx + cw - 26 - 130, by + 16, 130, 48, UP[i].cost)) cfg.ups |= 1 << i, arm();
            }
            return;
        }
        const int id = bench * 3 + benchArmy, gun = G_KIT0 + id;
        const bool open = opened(bench), own = open && owns(id);
        for (int i = 0; i < 2; i++)
            if (u.button(rx + i * (rw + 8) / 2, y, (rw - 8) / 2, 44, i ? "SKINS" : "PARTS", true, GOLD, benchPage == i)) benchPage = i, trying = -1;
        // the middle: the gun itself is drawn by onBench(), its name above it, what there is to do with it below
        u.fit(T_TITLE, mx + mw / 2, y, GUN[gun].name, INK, .5f, mw);
        snprintf(b, sizeof b, "%s, for %s", KIND[bench].name, bench < KD_ROCKET && bench % KD_TUBED < JOBS && (bench < JOBS || bench >= KD_TUBED) ? JOBN(bench % KD_TUBED) : bench == KD_ROCKET ? "every class, as the gadget" : "every class");
        u.fit(T_TEXT, mx + mw / 2, y + 64, b, DIM, .5f, mw), u.fit(T_TEXT, mx + mw / 2, y + 94, KIND[bench].text, DIM, .5f, mw);
        about_(b, sizeof b, gun), u.fit(T_TEXT, mx + mw / 2, y + 126, b, GOLD, .5f, mw);
        const float bw = tmin(460.0f, mw);
        float yy = 640;
        if (!own) {
            if (!open) snprintf(b, sizeof b, "OPENS AT RANK %d", opensAt(KINDLEVEL[bench], cfg.prestige)), u.text(T_HEAD, mx + mw / 2, yy + 20, b, GOLD, .5f), u.fit(T_TEXT, mx + mw / 2, yy + 92, "The version of the army you fight for then is free.", DIM, .5f, mw);
            else {
                if (bigBuy(mx + mw / 2, yy, bw, "BUY THIS GUN", UNLOCK)) cfg.looks[id] |= 1 << 25, arm();
                snprintf(b, sizeof b, "Yours for good. You carry it when you fight for the %s.", CREW[benchArmy]), u.fit(T_TEXT, mx + mw / 2, yy + 92, b, DIM, .5f, mw);
            }
        }
        if (benchPage) { // right: its skins. A click only shows one, nothing is paid before the button under the gun
            const int now = skinPanel(rx, y + 58, rw, SPECIAL[bench], cfg.looks[id], benchArmy, "ONLY FOR THIS GUN", "The last two add a piece to the gun. Skins change nothing but the looks, and only guns you arrive with wear them.");
            if (own) skinButton(mx + mw / 2, yy, bw, SPECIAL[bench], cfg.looks[id], now);
            return;
        }
        // right: its five parts
        for (int i = 0; i < GUNUPS; i++) {
            const int lv = levelOf(id, i);
            const float py = y + 58 + i * 128;
            const bool can = takesUp(gun, i);
            u.panel(rx, py, rw, 118, SEA);
            u.text(T_HEAD, rx + 24, py + 10, GUNUP[i].name, can ? INK : DIM * .6f);
            if (!can) { u.text(T_TEXT, rx + 24, py + 50, "Does not fit this one.", DIM * .7f); continue; }
            float ty = py + 47;
            for (int j = 0; j < 2; j++) {
                const int t = PARTOF[i][j];
                if (!tunes(gun, t) || (j && t == PARTOF[i][0])) continue;
                char now[48], next[32];
                const int k = t == T_KICK ? snprintf(now, sizeof now, "Recoil ") : t == T_SPREAD ? snprintf(now, sizeof now, "Spread ") : 0;
                tuneText(now + k, sizeof now - k, gun, t, lv), tuneText(next, sizeof next, gun, t, tmin(TUNEMAX, lv + 1));
                if (char* c = lv < TUNEMAX ? strchr(now + k, ' ') : 0) *c = 0; // the unit once is enough
                const float tx = rx + 24 + u.text(T_SMALL, rx + 24, ty, now, lv ? FOAM : DIM);
                if (lv < TUNEMAX) u.tri(tx + 10, ty + 7, tx + 10, ty + 19, tx + 19, ty + 13, GOLD), u.text(T_SMALL, tx + 28, ty, next, GOLD);
                ty += 24;
            }
            for (int k = 0; k < TUNEMAX; k++) u.rect(rx + 24 + k * 62, py + 101, 56, 7, k < lv ? FOAM : Rgba{ .20f, .26f, .28f, 1 });
            if (lv >= TUNEMAX) { u.text(T_HEAD, rx + rw - 24, py + 30, "MAX", FOAM, 1); continue; }
            if (!own) u.text(T_HEAD, rx + rw - 24, py + 30, num(PARTCOST[lv]), DIM * .7f, 1);
            else if (price(rx + rw - 24 - 120, py + 22, 120, 52, PARTCOST[lv])) raise(id, i), arm();
        }
        if (back >= 0 && u.button(rx, 916, rw, 60, "BACK TO LOADOUT")) { page = back, back = -1, trying = -1; return; }
        if (!own) return;
        carry(rx, 824, rw);
        const bool fits = Game::takesParts(gun), tubes_ = fits || is(gun, TR_SCOPED);
        const char* tip = "Sights, muzzles and ammo are bought once, for every gun they fit.";
        auto part = [&](float bx, float w_, const char* n, int k, bool on, bool can, auto set) { // k: which part it takes, -1 for none
            const int cost = k >= PARTS ? AMMO[k - PARTS + 1].cost : PART[tmax(0, k)].cost;
            const bool have = k < 0 || (cfg.parts >> k & 1), lit = on && can && have;
            if (u.button(bx, yy, w_, 56, "", can, hue, lit) && (have || pay(cost))) {
                if (k >= 0) cfg.parts |= 1 << k;
                set(), save = true, arm();
            }
            const Rgba ink = lit ? Rgba{ .05f, .07f, .08f, 1 } : can ? INK : DIM * .5f;
            u.fit(T_TEXT, bx + w_ / 2, yy + (have ? 15 : 4), n, ink, .5f, w_ - 20, !lit);
            if (!have) snprintf(b, sizeof b, "%d credits", cost), u.fit(T_SMALL, bx + w_ / 2, yy + 30, b, cfg.credits >= cost ? GOLD : DIM, .5f, w_ - 20);
            if (u.in(bx, yy, w_, 56)) tip = k >= PARTS ? AMMO[k - PARTS + 1].text : k >= 0 ? PART[k].text : n[0] == 'R' ? "A red dot. Zoom 1.35x or less" : n[0] == 'N' ? "Nothing on the muzzle" : AMMO[0].text;
        };
        const float half = (mw - 10) / 2, third = (mw - 20) / 3, fourth = (mw - 30) / 4;
        yy -= 4, u.text(T_TEXT, mx, yy, "SIGHT", GOLD), yy += 29;
        part(mx, half, "RED DOT", -1, cfg.sight == 0, fits, [&] { cfg.sight = 0; }), part(mx + half + 10, half, "SCOPE", A_SCOPE, cfg.sight == 1, fits, [&] { cfg.sight = 1; });
        yy += 62, u.text(T_TEXT, mx, yy, "MUZZLE", GOLD), yy += 29;
        static const char* const BAR[4] = { "NONE", "SUPPRESSOR", "COMPENSATOR", "LONG BARREL" };
        for (int i = 0; i < 4; i++) part(mx + i * (fourth + 10), fourth, BAR[i], i - 1 + (i > 0), cfg.barrel == (i ? i + 1 : 0), tubes_, [&] { cfg.barrel = i ? i + 1 : 0; });
        yy += 62, u.text(T_TEXT, mx, yy, "AMMO TYPE", GOLD), yy += 29;
        const int loaded = ammoFits(gun, cfg.ammo) ? cfg.ammo : 0;
        for (int i = 0; i < AMMOS; i++) {
            part(mx + i % 3 * (third + 10), third, AMMO[i].name, i ? PARTS + i - 1 : -1, loaded == i, ammoFits(gun, i) && !is(gun, TR_BATON), [&] { cfg.ammo = i; });
            if (i == 2) yy += 62;
        }
        u.fit(T_TEXT, mx + mw / 2, yy + 62, tip, INK, .5f, mw);
    }
    void onBench(Stage& st) { // the gun in front of the camera, in the middle of its page
        View& v = f.view;
        const int id = bench * 3 + tmax(0, benchArmy < 0 ? cfg.crew : benchArmy), gun = G_KIT0 + id;
        const Fit& F = FIT[GUN[gun].mesh];
        const float tip = F.tip.z, back = F.handy ? .05f : F.tube ? .45f : .30f, size = tip + back + (F.handy ? .32f : .22f);
        const float x0 = EDGE + 330 + 30, x1 = u.W - EDGE - 500 - 30, cx = (x0 + x1) / u.W - 1, cy = 2 * 418 / u.H - 1;
        v.tx = .36f, v.ty = v.tx * v.h / v.w, v.zn = .02f, v.zf = 100;
        const float D = tmax(size * u.W / (x1 - x0), size * .55f) / (2 * v.tx) * 1.02f;
        v.f = aimDir(-PI / 2 + .55f * sinf(time * .45f), -.10f + .07f * sinf(time * .31f)), v.r = norm(cross(v.f, V(0, 1, 0))), v.u = cross(v.r, v.f);
        v.cam = V(0, .03f, (tip - back) / 2) - v.f * D - v.r * (cx * v.tx * D) + v.u * (cy * v.ty * D);
        f.shape = 3, f.sun = norm(v.r * -.35f + V(0, .75f, 0) - v.f * .6f), f.sunCol = V(1.35f, 1.25f, 1.12f);
        st.list = v.hands;
        Hold1::gear(st, aimXf(V(0, 0, 0), 0), gun, cfg.sight == 1 && Game::takesParts(gun), Game::takesParts(gun) || is(gun, TR_SCOPED) ? cfg.barrel : 0, false, paintCol(GUN[gun].army), 0, g.lvl[gun], ammoFits(gun, g.ammoType) ? g.ammoType : 0, trying >= 0 ? trying : wornIn(cfg.looks[id]));
    }
    void pauseScreen() {
        veil(.66f);
        const float x = u.W / 2 - 640;
        float y = 220;
        const bool lesson = g.tutor >= 0;
        u.text(T_TITLE, x, y - 96, hall ? "THE TROPHY HALL" : g.range ? "THE TESTING RANGE" : lesson ? "THE FIRST MISSION WAITS" : "THE BATTLE WAITS", INK);
        u.panel(x + 450, y, 830, 38 + (KB_COUNT + 1) / 2 * 46, SEA);
        for (int i = 0; i < KB_COUNT; i++) {
            const int rows = (KB_COUNT + 1) / 2;
            const float kx = x + 476 + i / rows * 405, ky = y + 18 + i % rows * 46;
            u.fit(T_TEXT, kx, ky, key(i), GOLD, 0, 120), u.fit(T_TEXT, kx + 132, ky, BIND[i].name, INK, 0, 260);
        }
        if (u.button(x, y, 420, 84, g.range || lesson ? "GO ON" : "BACK TO THE BATTLE", true, GOLD, true)) paused = false;
        y += 100;
        if (u.button(x, y, 420, 66, "REDEPLOY", alive() && !hall && !lesson)) paused = false, g.die(g.me, -1, -1, false), g.respawn = 3, g.getUp = 2;
        y += 82;
        if (u.button(x, y, 420, 66, "CHANGE KEYS")) from = page, page = PG_SETTINGS, keys_ = true;
        y += 122;
        if (g.range || lesson) { // nothing is lost by leaving
            if (u.button(x, y, 420, 66, hall ? "LEAVE THE HALL" : lesson ? "LEAVE THE MISSION" : "LEAVE THE RANGE", true, BAD)) bank(), save = true, title();
            return;
        }
        auto twice = [&](int id, const char* n, const char* ask) { // the battle is over with it, so it asks once
            const bool on = sure == id && sureT > 0;
            const bool hit = u.button(x, y, 420, 66, on ? ask : n, true, BAD, on);
            y += 82;
            if (hit && !on) sure = id, sureT = 4;
            return hit && on;
        };
        if (twice(1, "LEAVE THE BATTLE", "LEAVE? CLICK AGAIN")) { sureT = 0, bank(), save = true, title(); return; }
        if (twice(2, "QUIT THE GAME", "QUIT? CLICK AGAIN")) bank(), save = true, quit = true;
        u.wrap(T_SMALL, x, y + 4, 420, "Everything you earned is kept, and so is who holds which base. The war goes on from there.", DIM);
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
    float fpsNow = 60;
    void frame(float dt, const Keys& k, int pw, int ph) {
        time += dt;
        f.clear();
        u.o = &f.ui, u.l = &letters;
        u.s = tmin(ph / 1080.0f, pw / 1500.0f), u.W = pw / u.s, u.H = ph / u.s;
        if (fabsf(letters.made - u.s) > .001f) letters.make(u.s), R->setTex(R->font, Letters::SW, Letters::SH, VK_FORMAT_R8_UNORM, letters.pix.data(), 1);
        u.mx = k.cx / u.s, u.my = k.cy / u.s, u.click = k.mbHit[0], u.heard = u.over = false;
        sureT -= dt, poorT -= dt, wiped -= dt, fpsNow = lerpf(fpsNow, 1 / tmax(dt, 1e-4f), .05f);
        if (page != PG_SETTINGS) asking = -1;
        if (go >= 0) { // on the way to another map: only the words, and nothing behind them
            View& v = f.view;
            f.men = 0, v.x = v.y = 0, v.w = pw, v.h = ph, v.zn = .05f, v.zf = 100;
            v.cam = V(0, 0, 0), v.f = V(0, 0, 1), v.r = V(-1, 0, 0), v.u = V(0, 1, 0), v.ty = .5f, v.tx = .5f * pw / tmax(1.0f, (float)ph), v.hurt = 0;
            f.shape = 3, f.time = time, f.sun = V(0, 1, 0), f.sunCol = V(1, 1, 1);
            traveling();
            return;
        }
        if (k.hit[VK_ESCAPE]) {
            if (asking >= 0) asking = -1;
            else if (page != PG_PLAY && page != PG_TITLE) page = back >= 0 ? back : from, back = trying = -1;
            else if (page == PG_PLAY && mapOpen) mapOpen = false;
            else if (page == PG_PLAY) paused = !paused;
        }
        memcpy(g.feel, cfg.feel, sizeof g.feel), copied -= dt;
        const bool testing = g.range && !hall && page == PG_PLAY && !paused && alive();
        if (testing) {
            if (k.hit[cfg.key[KB_SCORES]]) panel = !panel, grab = 0;
            for (int i = 0; i < FPRESETS; i++)
                if (k.hit[VK_F1 + i]) setFeel(i), g.news.clear(), g.announce(-1, "%s", FPNAME[i]);
        }
        if (page == PG_PLAY && !g.range && alive() && !paused && k.hit[cfg.key[KB_MAP]]) mapOpen = !mapOpen;
        if (!alive()) mapOpen = false;
        const bool still = playing && (paused || page != PG_PLAY); // the war waits for you
        const float y0 = yaw, p0 = pitch;
        if (captured() && alive()) {
            wishes(k, dt), warm += dt;
            if (hall) my.fire = my.aim = my.reload = my.power = my.nade = my.nade2 = my.knife = my.under = my.spot = tapFire = false, my.slot = -1; // only to look at
        } else if (testing) { // the panel is open: the mouse is free, but beside the panel its buttons still fire and aim
            Keys t = k;
            const bool off = grab || u.mx > u.W - PANELW - 16;
            t.mx = t.my = 0, t.wheel = 0;
            if (off) memset(t.mb, 0, sizeof t.mb), memset(t.mbHit, 0, sizeof t.mbHit);
            wishes(t, dt);
        } else {
            Ctl z;
            z.yaw = yaw, z.pitch = pitch, my = z;
            tapFire = tapJump = false, hush = true;
        }
        const double c0 = clockMs();
        if (!still) {
            acc = tmin(acc + dt, .10f);
            while (acc >= DT) {
                g.step(my), acc -= DT, ticks++;
                my.reload = my.power = my.nade = my.knife = my.under = my.nade2 = my.spot = tapFire = tapJump = false, my.slot = -1;
                if (clockMs() - c0 > 30) { // a war too big for this PC runs slow instead of standing still
                    acc = tmin(acc, DT * .99f);
                    break;
                }
            }
        }
        if (playing && !hall) {
            if (!still) tutorStep(dt);
            if (!still && !g.range && g.tutor < 0 && g.winner < 0 && (warT += dt) > 10) warT -= 10, warStep(w->map);
            bank();
            if (!still && (played += dt) > 60) played -= 60, cfg.minutes++, save = true;
        }
        if (g.range && page == PG_PLAY && !paused && !alive() && g.respawn < 3.9f) { if (hall) hallStand(); else backToRange(); }
        const double c1 = clockMs();
        const float a = still ? 1 : clampf(acc / DT, 0, 1);
        camera(a, dt);
        f.time = time;
        f.sun = g.sky.sun, f.sunCol = g.sky.sunCol, f.disc = g.sky.disc, f.moon = g.sky.moon;
        memcpy(f.pal, g.sky.pal, sizeof f.pal), memcpy(f.wx, g.sky.wx, sizeof f.wx);
        Stage st;
        st.v = &f.view, st.time = time;
        const bool first = playing && alive() && g.f[g.me].ride < 0;
        const bool shown = page == PG_UPGRADES && bench < KINDS; // the armory has its own picture
        const bool studio = shown || page == PG_BARRACKS || page == PG_GARAGE;
        if (shown) onBench(st);
        else if (studio) onShow(st);
        else {
            st.muzzleOff = held.off;
            crowd(a, first ? g.me : -1);
            st.war(g, a, first ? g.me : -1), f.close = st.close;
            if (hall) hallDraw(st);
        }
        if (torch && playing && !studio && !hall && page == PG_PLAY && alive()) shine(f.view, a);
        if (first && !studio && !hall) held.draw(st, g, g.f[g.me], dt, wrapAngle(yaw - y0), pitch - p0);
        f.view.hurt = playing && alive() ? .7f * tmin(1.0f, g.hurt + (g.f[g.me].hp < 35 && g.f[g.me].ride < 0 ? .35f : 0)) : 0;
        const double c2 = clockMs();
        tintMap();
        const bool strip = page != PG_PLAY || (paused && !hall) || (deploying() && !dying() && !over());
        if (deploying() && lives && g.respawn > 3.3f && g.respawn <= 3.6f) u.click = false; // you were still shooting when the map came up
        if (page == PG_TITLE) titleScreen(k);
        else if (page == PG_SETTINGS) settings(k);
        else if (page == PG_UPGRADES) armory();
        else if (page == PG_RECORD) record();
        else if (page == PG_BARRACKS) barracks();
        else if (page == PG_GARAGE) garage();
        else if (paused) pauseScreen();
        else if (over()) battleEnd();
        else if (dying()) deathScreen();
        else if (deploying()) deployScreen();
        else if (mapOpen) {
            u.rect(0, 0, u.W, u.H, { .02f, .05f, .06f, .72f });
            const float S = tmin(900.0f, u.H - 180), mx = u.W / 2 - S / 2 - 150, tx = mx + S + 36;
            int keep = pick;
            u.click = false, drawMap(mx, 90, S, true), pick = keep;
            char b[64];
            const int crew = g.f[g.me].crew;
            u.text(T_TITLE, tx, 84, "MAP", INK);
            float yy = 170;
            for (int c = 0; c < CREWS; c++, yy += 36) snprintf(b, sizeof b, "%d bases", g.owned(c)), u.rect(tx, yy + 7, 16, 16, rgba(CREWCOL[c])), u.text(T_TEXT, tx + 30, yy, CREW[c], c == crew ? INK : DIM), u.text(T_TEXT, tx + 384, yy, b, INK, 1);
            yy += 24, u.ring(tx + 9, yy + 15, 13, GOLD), u.text(T_TEXT, tx + 34, yy, "Your army pushes here", INK), yy += 36;
            u.tri(tx + 9, yy + 4, tx + 18, yy + 26, tx, yy + 26, INK), u.text(T_TEXT, tx + 34, yy, "You", INK), yy += 36;
            u.rect(tx + 4, yy + 10, 10, 10, rgba(CREWCOL[crew])), u.text(T_TEXT, tx + 34, yy, "A vehicle of yours", INK), yy += 36;
            u.rect(tx + 7, yy + 13, 4, 4, rgba(CREWCOL[crew])), u.text(T_TEXT, tx + 34, yy, "One of your fighters", INK), yy += 60;
            snprintf(b, sizeof b, "%s closes it. The war goes on.", key(KB_MAP)), u.fit(T_SMALL, tx, yy, b, DIM, 0, u.W - tx - 20);
        } else {
            const bool tab = k.down[cfg.key[KB_SCORES]] && !g.range;
            if (hall) hallMarks();
            else if (!tab) hud();
            if (g.range && !hall) {
                rangeMarks();
                char b[160];
                const int p = presetNow();
                snprintf(b, sizeof b, "%s     F1 to F7  change the feel     %s  %s     ESC  leave", p >= 0 ? FPNAME[p] : "YOUR OWN MIX", key(KB_SCORES), panel ? "hide the panel and play" : "guns and numbers");
                u.text(T_TEXT, panel ? (u.W - PANELW) / 2 : u.W / 2, 22, b, INK, .5f);
                if (panel) rangePanel(k);
                else {
                    const std::string j = key(KB_JUMP), c = key(KB_CROUCH);
                    snprintf(b, sizeof b, "%s at a wall: climb     %s while you run: slide", j.c_str(), c.c_str());
                    u.text(T_SMALL, u.W / 2, 60, b, DIM, .5f);
                }
            }
            if (tab) scores();
            if (cfg.fps) { char b[16]; snprintf(b, sizeof b, "%d FPS", (int)(fpsNow + .5f)), u.text(T_SMALL, u.W - 40, 20, b, INK, 1); }
        }
        if (strip) tabs();
        if (page == PG_PLAY && deploying() && !dying() && !paused && (k.hit[VK_RETURN] || (eager && g.respawn <= 0))) deploy();
        else if (deploying() && !dying() && !paused && g.getUp == 1 && k.hit[cfg.key[KB_USE]]) standUp();
        if (!deploying()) eager = false;
        if (u.heard) g.tell(S_CLICK, .5f);
        cost[0] += c1 - c0, cost[1] += c2 - c1, cost[2] += clockMs() - c2;
    }
};
