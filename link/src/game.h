#pragma once
// The game: one room at a time, 60 steps a second, whole-pixel positions.
struct Pad { bool up = 0, down = 0, left = 0, right = 0, a = 0, b = 0, ap = 0, bp = 0, inv = 0, sp[3] = {}; int aim = -1; };   // a: attack / talk, b: dash; ap, bp, inv, sp (the item slots): pressed this step; aim: the way you shoot, -1 for not
static Pad g_pad;

enum { M_PLAY, M_TALK, M_SLIDE, M_WARP, M_FALL, M_DEAD, M_INV, M_WIN };
static const int DEV_MAP = 99;   // the map number the item test rooms are on
static const int WORLD_MAP = 10;   // and the real world's, which starts at the beach (tools\world_map.h)
struct Ent {
    int def = 0, kind = 0; int x = 0, y = 0, dir = 0, hp = 1, t = 0, wait = 0, mode = 0; float ax = 0, ay = 0;   // ax, ay: fractions of a pixel owed
    float vx = 0, vy = 0, z = 0; int kb = 0, inv = 0, life = -1; bool moving = false, dead = false; std::string text;
};
struct Fx { int spr; float x, y, vx, vy; int t, life; };
struct Player {
    int x = 128, y = 100, dir = DIR_S; float ax = 0, ay = 0, vx = 0, vy = 0; int lastIn = 0;
    int hp = 12, inv = 0, kb = 0, kdx = 0, kdy = 0, swing = 0, anim = 0, ruby = 0; bool moving = false, swim = false;
    int charge = 0, dash = 0, bonk = 0, ledge = 0, hop = 0, hopLen = 0, hopDir = 0; float z = 0;
    int hover = 0;                  // steps left on the cloud
    int slx = 0, sly = 0;           // the way you were last moving, each -1 to 1: ice keeps you going that way
    int safeX = 128, safeY = 100, safeRoom = 0;   // where falling in a hole or drowning puts you back: the last ground you stood on
    int air = 0, airLen = 1, airN = 0, airX = 0, airY = 0, airDx = 0, airDy = 0, buf[3] = {}, dropX = 0, dropY = 0; bool bounce = false, drop = false;   // drop: the bounce ends on the ground at dropX, dropY; a jump: airN px from airX, airY; buf: slot presses waiting for a landing
    std::vector<int> hits;
    float mvx = 0, mvy = 0;         // how you have really been moving lately, pixels a step: balls take some of it along
    int shot = 0, want = 0, wantT = 0, aimWas = -1, look = 0, lookDir = 0, eye = 1;   // shot: steps until the next ball; want: an early press, kept for wantT steps; look: steps you still face lookDir after shooting
};
struct Ball { float x = 0, y = 0, z = 0, vx = 0, vy = 0; int dir = 0, t = 0, life = 1; bool dead = false; };   // x,y: over the ground, z: how high
struct Plank { int a, b, at, from, t; bool ns, on, held; };   // lies over the pit pixels a..b, its middle at at; from: the end it slides out of; held: you are on it
struct Raft { int x = 0, y = 0, dir = 0, t = 0; bool on = false, held = false, go = false, done = false, grip = true; float acc = 0; };   // x,y: its top left corner; held: you have been on it; done: it reached the end; grip: you still hold the way you boarded
struct SayFx { int frame = 0, every = 0; };   // from a tag like :143/16: the frame, counted from 1, and how many ticks until it inverts; 0: the usual one, never
struct Game {
    int mode = M_PLAY, room = 0, t = 0; Room R, old; int oldRoom = -1;
    std::vector<Ent> ents; std::vector<Plank> planks; std::vector<Fx> fx; std::vector<Ball> balls; Player p;
    float camX = 0, camY = 0;          // world pixels
    float sx0 = 0, sy0 = 0, sx1 = 0, sy1 = 0; int px0 = 0, py0 = 0, px1 = 0, py1 = 0, slideLen = 1;
    Obj warp; std::string say; std::vector<std::string> lines; std::vector<SayFx> sayFx; unsigned sayAt = 0 /* when this box opened */; int line = 0, shown = 0, sayT = 0; bool sayTop = false, saySign = false;
    int shake = 0; bool walked = true, dry = true, drown = false;   // drown: M_FALL is into water; walked: on foot since you last touched the ground; dry: on land a step ago
    Raft raft;
};
static Game G;
static std::map<std::string, int> g_sprId;
static int spr(const std::string& n) { auto f = g_sprId.find(n); if (f != g_sprId.end() && f->second < (int)P.sprites.size() && (f->second < 0 || P.sprites[f->second].name == n)) return f->second; int i = P.sprite(n); g_sprId[n] = i; return i; }
static const int DX[4] = { 0, 0, 1, -1 }, DY[4] = { 1, -1, 0, 0 };
static int opposite(int d) { return d ^ 1; }

// ---- what blocks what ----
static int colAt(const Room& r, int px, int py) { int cx = px >> 3, cy = py >> 3; return r.in(cx, cy) ? r.col[(size_t)cy * r.w + cx] : C_SOLID; }
enum { WHO_PLAYER, WHO_WALKER, WHO_FLYER, WHO_AIR };   // WHO_AIR: the player in a jump
static bool blocks(int c, int who) {
    if (who == WHO_AIR) return c == C_SOLID || c == C_BUSH;
    if (who == WHO_FLYER) return false;
    if (c == C_SOLID || c == C_BUSH || (c >= C_LEDGE_S && c <= C_LEDGE_W)) return true;
    return who == WHO_WALKER && (c == C_WATER || c == C_PIT || c == C_STAIRS);
}
// box [x0,x1) x [y0,y1) in room pixels against the collision layer, slopes included
static bool boxHits(const Room& r, int x0, int y0, int x1, int y1, int who) {
    for (int cy = y0 >> 3; cy <= (y1 - 1) >> 3; cy++) for (int cx = x0 >> 3; cx <= (x1 - 1) >> 3; cx++) {
        if (!r.in(cx, cy)) { if (who != WHO_PLAYER) return true; continue; }
        int c = r.col[(size_t)cy * r.w + cx]; if (blocks(c, who)) return true;
        if (c >= C_NW && c <= C_SE && who != WHO_FLYER) {   // the solid corner is named; test the box pixel nearest to it
            int l = tmax(x0 - cx * 8, 0), t = tmax(y0 - cy * 8, 0), rr = tmin(x1 - 1 - cx * 8, 7), b = tmin(y1 - 1 - cy * 8, 7);
            int d = c == C_NW ? l + t : c == C_NE ? (7 - rr) + t : c == C_SW ? l + (7 - b) : (7 - rr) + (7 - b);
            if (d < 7) return true;
        }
    }
    return false;
}
static bool entSolid(const Ent& e) { return !e.dead && (e.kind == K_NPC || e.kind == K_PROP); }
static bool playerFits(const Room& r, int x, int y, bool ents = true, int who = WHO_PLAYER) {
    int w = (int)P.set.boxW, h = (int)P.set.boxH, x0 = x - w / 2, y0 = y - h; if (boxHits(r, x0, y0, x0 + w, y, who)) return false;
    if (ents) for (auto& e : G.ents) if (entSolid(e)) { const Actor& a = P.actors[e.def]; int ex = e.x - a.bw / 2, ey = e.y - a.bh; auto over = [&](int px, int py) { return px < ex + a.bw && px + w > ex && py < ey + a.bh && py + h > ey; }; if (over(x0, y0) && !over(G.p.x - w / 2, G.p.y - h)) return false; }
    return true;
}
static bool entFits(const Ent& e, int x, int y) {
    const Actor& a = P.actors[e.def]; int x0 = x - a.bw / 2, y0 = y - a.bh; if (x0 < 0 || y0 < 0 || x0 + a.bw > G.R.w * 8 || y > G.R.h * 8) return false;
    if (boxHits(G.R, x0, y0, x0 + a.bw, y, a.ai == AI_FLY ? WHO_FLYER : WHO_WALKER)) return false;
    if (e.kind == K_NPC) { int w = (int)P.set.boxW, h = (int)P.set.boxH; if (x0 < G.p.x + w / 2 + 1 && x0 + a.bw > G.p.x - w / 2 - 1 && y0 < G.p.y + 1 && y > G.p.y - h - 1) return false; }
    return true;
}

// ---- rooms ----
static void camTarget(const Room& r, int px, int py, float& cx, float& cy) {
    int rw = r.w * 8, rh = r.h * 8; cx = (float)(r.x * 8 + (rw <= GW ? -(GW - rw) / 2 : tclamp(px - GW / 2, 0, rw - GW))); cy = (float)(r.y * 8 + (rh <= PH ? -(PH - rh) / 2 : tclamp(py - 8 - PH / 2, 0, rh - PH)));   // the camera's corner is the one under the bar
}
static Ent spawn(int def, int x, int y) { Ent e; e.def = def; const Actor& a = P.actors[def]; e.kind = a.kind; e.x = x; e.y = y; e.hp = a.hp; e.wait = rnd(60); e.t = rnd(100); return e; }
static void loadRoom(int id) {
    G.room = tclamp(id, 0, (int)P.rooms.size() - 1); G.R = P.rooms[G.room]; G.ents.clear(); G.fx.clear(); G.balls.clear(); G.planks.clear(); G.raft = Raft();
    for (auto& o : G.R.objs) if (o.type == O_ACTOR && o.def >= 0 && o.def < (int)P.actors.size()) { Ent e = spawn(o.def, o.x, o.y); e.dir = o.dir; e.text = o.text.empty() ? P.actors[o.def].text : o.text; G.ents.push_back(e); }
}
static bool firm(int x, int y) { int c = colAt(G.R, x, y - 3); return c != C_PIT && c != C_WATER; }
// the ground nearest to x,y in this room becomes the place to come back to
static void setSafe(int x, int y) {
    Player& p = G.p; p.safeRoom = G.room; p.safeX = x; p.safeY = y; if (firm(x, y)) return; int w = (int)P.set.boxW, h = (int)P.set.boxH, best = 99999;
    for (int b = h; b <= G.R.h * 8; b += 2) for (int a = w / 2; a <= G.R.w * 8 - w / 2; a += 2) { int e = abs(a - x) + abs(b - y); if (e < best && firm(a, b) && playerFits(G.R, a, b, false)) { best = e; p.safeX = a; p.safeY = b; } }
}
static void enterAt(int room, int x, int y, int dir) { loadRoom(room); Player& p = G.p; p.x = x; p.y = y; p.dir = dir; setSafe(x, y); p.swim = false; p.ax = p.ay = p.vx = p.vy = 0; p.dash = p.charge = p.bonk = p.hop = p.kb = p.swing = p.ledge = p.air = p.hover = p.slx = p.sly = p.shot = p.wantT = p.look = 0; p.z = p.mvx = p.mvy = 0; camTarget(G.R, x, y, G.camX, G.camY); G.mode = M_PLAY; G.t = 0; }
static void toSafe() { Player& p = G.p; if (p.safeRoom != G.room) enterAt(p.safeRoom, p.safeX, p.safeY, p.dir); else { p.x = p.safeX; p.y = p.safeY; } }
static void newGame() {
    G = Game(); G.p.hp = (int)P.set.hearts * 4;
    auto wanted = [](int map) { int at = map == DEV_MAP ? 1 : map == WORLD_MAP ? 2 : 0; return at == (int)P.set.startAt; };
    for (int any = 0; any < 2; any++) for (size_t i = 0; i < P.rooms.size(); i++) for (auto& o : P.rooms[i].objs) if (o.type == O_START && (any || wanted(P.rooms[i].map))) { enterAt((int)i, o.x + o.w / 2, o.y + o.h - 2, o.dir); return; }
    enterAt(0, P.rooms[0].w * 4, P.rooms[0].h * 4, DIR_S);
}
static void addFx(const char* s, float x, float y, float vx = 0, float vy = 0, int life = 0) { int i = spr(s); if (i < 0) return; G.fx.push_back({ i, x, y, vx, vy, 0, life ? life : P.sprites[i].frames * P.sprites[i].delay }); }

// ---- talking ----
static std::vector<std::string> wrap(const std::string& s, size_t cols) {
    std::vector<std::string> v; std::string line, word; auto flush = [&] { while (word.size() > cols) { if (!line.empty()) { v.push_back(line); line.clear(); } v.push_back(word.substr(0, cols)); word.erase(0, cols); } if (word.empty()) return; if (!line.empty() && line.size() + 1 + word.size() > cols) { v.push_back(line); line.clear(); } if (!line.empty()) line += ' '; line += word; word.clear(); };
    for (char c : s) { if (c == ' ' || c == '\n') { flush(); if (c == '\n') { v.push_back(line); line.clear(); } } else word += c; }
    flush(); if (!line.empty() || v.empty()) v.push_back(line); return v;
}
static const int SAY_COLS = 27, SAY_ROWS = 3;
// a line break starts a new page. Every page is filled up to whole boxes of SAY_ROWS lines; blank pages are left out
// a page that starts with :143/16: is in frame 143 and trades light and dark every 16 frames; :143: is just the frame.
// Returns the length of the tag, 0 without one
static size_t fxTag(const std::string& pg, SayFx& f) {
    f = SayFx(); size_t i = pg.find_first_not_of(' '); if (i == std::string::npos || pg[i] != ':') return 0; i++;
    auto number = [&](int& n) { size_t a = i; n = 0; while (i < pg.size() && i < a + 4 && pg[i] >= '0' && pg[i] <= '9') n = n * 10 + pg[i++] - '0'; return i > a; };
    if (!number(f.frame)) return 0; if (i < pg.size() && pg[i] == '/') { i++; if (!number(f.every)) return 0; }
    return i < pg.size() && pg[i] == ':' ? i + 1 : 0;
}
// fx: the tag of every box. One with a frame there isn't stays in the text
static std::vector<std::string> sayLines(const std::string& s, std::vector<SayFx>* fx = 0) {
    std::vector<std::string> v; size_t a = 0; if (fx) fx->clear();
    while (a <= s.size()) {
        size_t e = tmin(s.find('\n', a), s.size()); std::string pg = s.substr(a, e - a); a = e + 1; SayFx n; size_t len = fxTag(pg, n); if (!len || n.frame < 1 || n.frame > FRAME_N) n = SayFx(); else pg.erase(0, len);
        if (pg.find_first_not_of(' ') == std::string::npos) continue; for (auto& l : wrap(pg, SAY_COLS)) v.push_back(l); while (v.size() % SAY_ROWS) v.push_back(""); if (fx) fx->resize(v.size() / SAY_ROWS, n);
    }
    if (v.empty()) v.resize(SAY_ROWS); return v;
}
static SayFx sayFx() { size_t b = G.line / SAY_ROWS; return b < G.sayFx.size() ? G.sayFx[b] : SayFx(); }
static int sayFrame() { int n = sayFx().frame; return n ? n - 1 : (int)(G.saySign ? P.set.frameSign : P.set.frameTalk); }
static bool sayInvert() { int n = sayFx().every; return n > 0 && ((g_tick - G.sayAt) / n & 1); }
static void startTalk(const std::string& s, bool sign = false) { G.say = s; G.sayAt = g_tick; G.saySign = sign; G.lines = sayLines(s, &G.sayFx); G.line = 0; G.shown = 0; G.sayT = 0; G.mode = M_TALK; G.p.moving = false; float cx, cy; camTarget(G.R, G.p.x, G.p.y, cx, cy); G.sayTop = G.R.y * 8 + G.p.y - cy > 78; sfx(SFX_PAGE); }
static int pageLen() { int n = 0; for (int i = 0; i < SAY_ROWS && G.line + i < (int)G.lines.size(); i++) n += (int)G.lines[G.line + i].size(); return n; }
// the reach goes over one counter, like it should
static bool tryTalk() {
    Player& p = G.p; int cx = p.x, cy = p.y - (int)P.set.boxH / 2, best = -1, bd = 999;
    int half = (int)(p.dir <= DIR_N ? P.set.boxH : P.set.boxW) / 2, reach = half + (int)P.set.talkReach; if (blocks(colAt(G.R, cx + DX[p.dir] * (half + 4), cy + DY[p.dir] * (half + 4)), WHO_PLAYER)) reach += 16;
    int x0 = cx + (DX[p.dir] > 0 ? 0 : DX[p.dir] < 0 ? -reach : -5), x1 = cx + (DX[p.dir] > 0 ? reach : DX[p.dir] < 0 ? 0 : 5), y0 = cy + (DY[p.dir] > 0 ? 0 : DY[p.dir] < 0 ? -reach : -5), y1 = cy + (DY[p.dir] > 0 ? reach : DY[p.dir] < 0 ? 0 : 5);
    for (size_t i = 0; i < G.ents.size(); i++) { Ent& e = G.ents[i]; if (e.kind != K_NPC || e.text.empty()) continue; const Actor& a = P.actors[e.def]; if (e.x + a.bw / 2 > x0 && e.x - a.bw / 2 < x1 && e.y > y0 && e.y - a.bh < y1) { int d = abs(e.x - cx) + abs(e.y - cy); if (d < bd) { bd = d; best = (int)i; } } }
    if (best >= 0) { if (P.actors[G.ents[best].def].ai != AI_STILL) G.ents[best].dir = opposite(p.dir); startTalk(G.ents[best].text); return true; }
    for (auto& o : G.R.objs) if (o.type == O_SIGN && !o.text.empty() && o.x + o.w > x0 && o.x < x1 && o.y + o.h > y0 && o.y < y1 && p.dir != DIR_S) { startTalk(o.text, true); return true; }
    return false;
}

// ---- hurting ----
// the last frame of picture 0, 1 or 2 of the sword's swing; 2 is the whole swing
static int swingEnd(int i) { const Settings& S = P.set; float t = S.swing1 + (i > 0 ? S.swing2 : 0) + (i > 1 ? S.swing3 : 0); return tmax(i + 1, (int)roundf(t / S.attackSpeed)); }
static void hurtPlayer(int dmg, int dx, int dy) {
    Player& p = G.p; if (p.inv > 0 || dmg <= 0 || p.hop || p.air) return;
    p.hp -= dmg; p.inv = (int)P.set.iframes; p.kb = (int)P.set.knockTime; p.kdx = dx; p.kdy = dy; p.swing = 0; p.dash = p.charge = 0; G.shake = 6; sfx(SFX_HURT);
}
static void drop(int x, int y, int luck) {
    int r = rnd(100); const char* n = r < luck ? "RUBY" : r < luck * 2 ? "HEART" : 0; int d = n ? P.actor(n) : -1; if (d < 0) return;
    Ent e = spawn(d, x, y); e.life = 480; e.z = 6; G.ents.push_back(e);
}
static void hurtEnt(int i, int dmg, int dx, int dy, bool ball = false) {   // every ball counts, and pushes less than the sword
    Ent& e = G.ents[i]; if (e.dead || (e.inv > 0 && !ball)) return; e.hp -= dmg; e.inv = ball ? 8 : tclamp(swingEnd(2) - 1, 1, 14); /* the next swing counts, however fast */ e.kb = ball ? tmin((int)P.set.knockTime, 5) : (int)P.set.knockTime; float k = ball ? P.set.shotPush : P.set.knock; e.vx = dx * k; e.vy = dy * k;
    if (e.hp > 0) { sfx(SFX_HIT); return; }
    e.dead = true; int x = e.x, y = e.y; addFx("EnemyExplosion", (float)x, (float)y); sfx(SFX_KILL); drop(x, y, 35);
}
static bool hitRect(int& x0, int& y0, int& x1, int& y1) {   // the sword, by facing
    Player& p = G.p; int cy = p.y - 8, r = (int)P.set.swordReach, w = (int)P.set.swordWide / 2;
    if (p.dir <= DIR_N) { x0 = p.x - w; x1 = p.x + w; y0 = p.dir == DIR_S ? cy + 4 : cy - 8 - r; y1 = p.dir == DIR_S ? cy + 8 + r : cy - 4; }
    else { y0 = cy - w; y1 = cy + w; x0 = p.dir == DIR_E ? p.x + 4 : p.x - 8 - r; x1 = p.dir == DIR_E ? p.x + 8 + r : p.x - 4; }
    return true;
}
// a bush turns into the 16x16 tile to the right of it in its sheet
static bool cutBush(int cx, int cy) {
    if (!G.R.in(cx, cy)) return false; size_t k = (size_t)cy * G.R.w + cx; if (G.R.col[k] != C_BUSH) return false;
    int l = -1, t = 0, s = 0; for (int q = 1; q >= 0; q--) { t = G.R.L[q][k].t; if (t && P.tiles[t].col == C_BUSH) { l = q; break; } }
    if (l < 0) { G.R.col[k] = C_OPEN; return true; }
    for (int q = 0; q < SHEET_N; q++) if (t >= SHEETS[q].first) s = q;
    int rel = t - SHEETS[s].first, ox = cx - rel % SHEETS[s].cols % 2, oy = cy - rel / SHEETS[s].cols % 2;
    for (int y = oy; y < oy + 2; y++) for (int x = ox; x < ox + 2; x++) if (G.R.in(x, y)) { size_t j = (size_t)y * G.R.w + x; if (G.R.col[j] != C_BUSH) continue; int n = G.R.L[l][j].t + 2; if (n < TILE_N) { G.R.L[l][j].t = (u16)n; G.R.col[j] = P.tiles[n].col == C_BUSH ? (u8)C_OPEN : P.tiles[n].col; } }
    float fx = ox * 8 + 8.f, fy = oy * 8 + 12.f; for (int i = 0; i < 4; i++) addFx("GrassParticle", fx + (i & 1 ? 4 : -4), fy + (i & 2 ? 3 : -5), (i & 1 ? .7f : -.7f), (i & 2 ? .2f : -.9f), 22);
    drop((int)fx, (int)fy + 2, 14); return true;
}
static void swordHits() {
    int x0, y0, x1, y1; hitRect(x0, y0, x1, y1); Player& p = G.p; bool cut = false;
    for (int cy = y0 >> 3; cy <= (y1 - 1) >> 3; cy++) for (int cx = x0 >> 3; cx <= (x1 - 1) >> 3; cx++) cut |= cutBush(cx, cy);
    if (cut) sfx(SFX_CUT);
    for (size_t i = 0; i < G.ents.size(); i++) { Ent& e = G.ents[i]; if (e.dead) continue; const Actor& a = P.actors[e.def]; if (e.x + a.bw / 2 <= x0 || e.x - a.bw / 2 >= x1 || e.y <= y0 || e.y - a.bh - 2 >= y1) continue;
        if (e.kind == K_ITEM && e.life >= 0) { e.x += (p.x > e.x) - (p.x < e.x); continue; }
        if (e.kind != K_ENEMY || std::find(p.hits.begin(), p.hits.end(), (int)i) != p.hits.end()) continue; p.hits.push_back((int)i); hurtEnt((int)i, (int)P.set.swordDmg, DX[p.dir], DY[p.dir]); }
}

#include "items.h"
#include "weapons.h"

// ---- walking ----
static bool startSlide(int d) {
    Player& p = G.p; int w = (int)P.set.boxW, h = (int)P.set.boxH; const Room& r = G.R; int mx = p.x + r.x * 8, my = p.y - h / 2 + r.y * 8;
    int ex = d == DIR_E ? r.w * 8 : d == DIR_W ? -1 : p.x, ey = d == DIR_S ? r.h * 8 : d == DIR_N ? -1 : p.y - h / 2;
    int cx = ex + r.x * 8, cy = ey + r.y * 8; int n = P.roomAt(r.map, cx >> 3, cy >> 3); if (n < 0 || n == G.room) return false;
    const Room& q = P.rooms[n]; int nx = mx - q.x * 8, ny = my + h / 2 - q.y * 8;
    if (d == DIR_E) nx = w / 2 + 3; if (d == DIR_W) nx = q.w * 8 - w / 2 - 3; if (d == DIR_S) ny = h + 3; if (d == DIR_N) ny = q.h * 8 - 3;
    nx = tclamp(nx, w / 2, q.w * 8 - w / 2); ny = tclamp(ny, h, q.h * 8);
    int found = -99; for (int k = 0; k <= 8 && found == -99; k++) for (int s = -1; s <= 1; s += 2) if (playerFits(q, nx + (d <= DIR_N ? k * s : 0), ny + (d > DIR_N ? k * s : 0), false)) { found = k * s; break; }
    if (found == -99) return false;
    if (d <= DIR_N) nx += found; else ny += found;
    G.old = G.R; G.oldRoom = G.room; int ox = r.x * 8 + p.x, oy = r.y * 8 + p.y; G.sx0 = G.camX; G.sy0 = G.camY; Raft raft = G.raft; bool ride = onRaft(p.x, p.y - 3); loadRoom(n);
    if (ride) for (int k = 0; k < 2 && !G.raft.on; k++) {   // it comes along, unless that would put it on the shore
        Raft t = raft; t.x += nx - p.x - (k && d <= DIR_N ? found : 0); t.y += ny - p.y - (k && d > DIR_N ? found : 0); if (afloat(t.x, t.y)) G.raft = t;
    }
    p.x = nx; p.y = ny; if (firm(nx, ny)) setSafe(nx, ny);   // over a hole or on water you still belong to the room you came from
    camTarget(G.R, nx, ny, G.sx1, G.sy1); G.px0 = ox; G.py0 = oy; G.px1 = G.R.x * 8 + nx; G.py1 = G.R.y * 8 + ny;
    float dist = tmax(fabsf(G.sx1 - G.sx0), fabsf(G.sy1 - G.sy0)); G.slideLen = tmax(8, (int)(dist / P.set.slide)); G.t = 0; G.mode = M_SLIDE; p.moving = true; p.swing = 0; return true;
}
// one pixel; false when something is in the way (or the room changed)
static bool stepPx(int dx, int dy) {
    Player& p = G.p; int w = (int)P.set.boxW, h = (int)P.set.boxH, nx = p.x + dx, ny = p.y + dy;
    int d = -1; if (nx - w / 2 < 0) d = DIR_W; if (nx - w / 2 + w > G.R.w * 8) d = DIR_E; if (ny - h < 0) d = DIR_N; if (ny > G.R.h * 8) d = DIR_S;
    if (d >= 0) { if (p.kb || p.bonk || p.hop) return false; startSlide(d); return false; }
    if (!walkFits(nx, ny)) return false; p.x = nx; p.y = ny; return true;
}
// round corners: pushing straight into something whose edge is close slides you 1 px a frame along it
static bool cornerNudge(int d) {
    Player& p = G.p; int n = (int)P.set.nudge, sx = DX[d], sy = DY[d]; if (offPlank(p.x + sx, p.y + sy)) return false;
    for (int k = 1; k <= n; k++) for (int s = -1; s <= 1; s += 2) { int ox = sy ? s : 0, oy = sx ? s : 0; if (playerFits(G.R, p.x + ox * k + sx, p.y + oy * k + sy) && walkFits(p.x + ox, p.y + oy)) { p.x += ox; p.y += oy; return true; } }
    return false;
}
static void addWalk(float& acc, float v, int dx, int dy, bool straight, bool& stuck) {
    acc += fabsf(v); int n = (int)acc; acc -= n; int room = G.room;
    for (int i = 0; i < n; i++) if (raftEdge(dx, dy)) break; else if (!stepPx(dx, dy)) { if (G.mode != M_PLAY || G.room != room) return; if (straight && i == 0) stuck = !cornerNudge(dx > 0 ? DIR_E : dx < 0 ? DIR_W : dy > 0 ? DIR_S : DIR_N); break; }
}
static void die() { G.mode = M_DEAD; G.t = 0; sfx(SFX_DEAD); }
static void playerTick() {
    Player& p = G.p; const Settings& S = P.set; int h = (int)S.boxH;
    if (p.inv > 0) p.inv--;
    for (int i = 0; i < SLOT_N; i++) if (g_pad.sp[i]) p.buf[i] = 6; else if (p.buf[i] > 0) p.buf[i]--;
    if (p.hover > 0) p.hover--;
    if (p.air) { airTick(); return; }
    if (p.hp <= 0 && !p.kb) { die(); return; }
    int under = colAt(G.R, p.x, p.y - 3);
    if (p.hop) {   // in the air off a ledge
        p.hop++; float t = p.hop / (float)p.hopLen; p.z = sinf(tmin(t, 1.f) * 3.14159f) * 10; int d = p.hopDir; p.slx = DX[d]; p.sly = DY[d]; if (p.hop & 1) { p.x += DX[d]; p.y += DY[d]; } p.x += DX[d]; p.y += DY[d];
        if (p.hop >= p.hopLen) { p.hop = 0; p.z = 0; for (int k = 0; k < 16 && !playerFits(G.R, p.x, p.y, false); k++) { p.x += DX[d]; p.y += DY[d]; } if (!playerFits(G.R, p.x, p.y, false)) toSafe(); }
        return;
    }
    if (p.kb > 0) { p.kb--; p.slx = p.kdx; p.sly = p.kdy; for (int i = 0; i < (int)S.knock; i++) { if (p.kdx) stepPx(p.kdx, 0); if (p.kdy) stepPx(0, p.kdy); } return; }
    if (p.bonk > 0) { p.slx = -DX[p.dir]; p.sly = -DY[p.dir]; int n = (int)S.bonkTime, i = n - p.bonk, m = (int)(S.bonkBack * (i + 1) / tmax(1, n)) - (int)(S.bonkBack * i / tmax(1, n)); p.z = sinf((i + 1) / (float)tmax(1, n) * 3.14159f) * 14; for (int k = 0; k < m; k++) stepPx(-DX[p.dir], -DY[p.dir]); if (--p.bonk == 0) p.z = 0; return; }
    bool over = p.hover && (under == C_PIT || under == C_WATER); if (over || (p.hover && (under == C_ICE || under == C_GRASS))) under = C_OPEN;
    if (under == C_PIT && !onPlank(p.x, p.y - 3)) plankTick();
    if (under == C_PIT && onPlank(p.x, p.y - 3)) under = C_OPEN;
    if (under == C_PIT) { G.mode = M_FALL; G.t = 0; G.drown = false; p.swing = p.dash = p.charge = 0; p.x = (p.x >> 3) * 8 + 4; sfx(SFX_FALL); return; }
    bool raft = under == C_WATER && onRaft(p.x, p.y - 3); if (raft) under = C_OPEN;
    if (under == C_WATER && !equipped(IT_WINGS)) { G.mode = M_FALL; G.t = 0; G.drown = true; p.swim = p.moving = false; p.swing = p.dash = p.charge = 0; sfx(SFX_SPLASH); return; }
    bool sw = under == C_WATER; if (sw != p.swim) { p.swim = sw; addFx("WaterSplash", (float)p.x, (float)p.y); sfx(SFX_SPLASH); p.dash = p.charge = 0; }
    if (!sw && !raft && !over && under != C_ICE && !p.dash) { bool clear = true; for (int i = 0; i < 4; i++) clear &= colAt(G.R, p.x + (i & 1 ? 9 : -9), p.y - 4 + (i & 2 ? 9 : -9)) != C_PIT && colAt(G.R, p.x + (i & 1 ? 5 : -5), p.y - 3 + (i & 2 ? 5 : -5)) != C_WATER; if (clear) { p.safeX = p.x; p.safeY = p.y; p.safeRoom = G.room; } }

    int ix = (int)g_pad.right - (int)g_pad.left, iy = (int)g_pad.down - (int)g_pad.up, in = (ix + 1) * 3 + iy + 1;
    // items on the slots; a press during a swing or a jump waits a moment for its turn
    if (!sw && !p.swing) for (int i = 0; i < SLOT_N; i++) if (p.buf[i] > 0 && useItem(i, ix, iy)) return;
    // sword: you stand still for it
    if (p.swing > 0) { swordHits(); if (++p.swing > swingEnd(2)) p.swing = 0; p.moving = false; if (under != C_ICE) { p.lastIn = -1; return; } ix = iy = 0; }
    else if (g_pad.ap) { p.dash = p.charge = 0; if (tryTalk()) return; if (g_inv.weapon == WP_BALL) { p.want = p.dir; p.wantT = 10; } /* one the way you face */ else if (!sw) { p.swing = 1; p.hits.clear(); p.moving = false; sfx(SFX_SWORD); if (under != C_ICE) return; } }
    // dash: hold to charge, then run until something stops you
    if (p.dash) {
        if ((ix || iy) && !(ix == DX[p.dir] && iy == DY[p.dir])) p.dash = 0;
        else {
            p.dash++; p.slx = DX[p.dir]; p.sly = DY[p.dir]; p.moving = true; p.anim += 3; float v = under == C_GRASS ? S.dash * .75f : S.dash; p.ax += v; int n = (int)p.ax; p.ax -= n; int room = G.room; if (p.dash % 8 == 1) { addFx("DirtShockWave", (float)p.x - DX[p.dir] * 6, (float)p.y, 0, 0, 9); sfx(SFX_DASH); }
            p.hits.clear(); swordHits();
            for (int i = 0; i < n; i++) if (!stepPx(DX[p.dir], DY[p.dir])) { if (G.mode != M_PLAY || G.room != room) return; if (offPlank(p.x + DX[p.dir], p.y + DY[p.dir])) p.dash = 0; else if (!cornerNudge(p.dir)) { p.dash = 0; p.bonk = (int)S.bonkTime; G.shake = 10; sfx(SFX_BONK); } break; }
            return;
        }
    }
    if (g_pad.b && !sw && under != C_ICE) { if (ix || iy) p.dir = iy > 0 ? DIR_S : iy < 0 ? DIR_N : ix > 0 ? DIR_E : DIR_W; p.moving = true; p.anim += 3; if (++p.charge % 8 == 1) { addFx("DirtShockWave", (float)p.x - DX[p.dir] * 6, (float)p.y, 0, 0, 9); sfx(SFX_DASH); } if (p.charge > S.dashCharge) { p.dash = 1; p.charge = 0; p.ax = 0; } return; }
    p.charge = 0;
    // turning: keep facing the way you were while that key is still down
    if (ix || iy) { bool keep = (DX[p.dir] && DX[p.dir] == ix) || (DY[p.dir] && DY[p.dir] == iy); if (!keep) p.dir = iy > 0 ? DIR_S : iy < 0 ? DIR_N : ix > 0 ? DIR_E : DIR_W; }
    p.moving = ix || iy; if (p.moving) p.anim++; else p.anim = 0;
    if (under == C_ICE) {   // ice: you slide the way you came on until there is ground under you. The keys only turn you; stopped by something, they push you off again
        if (!p.slx && !p.sly) { p.slx = ix; p.sly = iy; }
        p.moving = false; p.anim = 0; p.lastIn = -1; if (!p.slx && !p.sly) { p.ax = 0; return; }
        p.ax += p.slx && p.sly ? S.iceSpeed * .7071f : S.iceSpeed; int n = (int)p.ax, room = G.room; p.ax -= n;
        for (int i = 0; i < n && colAt(G.R, p.x, p.y - 3) == C_ICE; i++) {
            bool one = !p.slx || !p.sly; int d = p.sly > 0 ? DIR_S : p.sly < 0 ? DIR_N : p.slx > 0 ? DIR_E : DIR_W;
            if (p.slx && !stepPx(p.slx, 0)) { if (G.mode != M_PLAY || G.room != room) return; if (one && cornerNudge(d)) return; p.slx = 0; }
            if (p.sly && !stepPx(0, p.sly)) { if (G.mode != M_PLAY || G.room != room) return; if (one && cornerNudge(d)) return; p.sly = 0; }
        }
        return;
    }
    p.slx = ix; p.sly = iy;
    p.vx = ix * S.walk * S.moveSpeed; p.vy = iy * S.walk * S.moveSpeed;
    // the 2,1,2,1 step of the original: north and west start on the long step, south and east on the short one, and a change of direction starts over
    if (in != p.lastIn) { p.lastIn = in; p.ax = ix < 0 ? .5f : 0; p.ay = iy < 0 ? .5f : 0; if (ix && iy) p.ax = p.ay = 0; }
    if (!p.moving) { p.ledge = 0; return; }
    bool dg = ix && iy; float v = sw ? S.swim * (dg ? .75f : 1) : under == C_STAIRS ? S.stairs : under == C_GRASS ? (dg ? S.slowDiag : S.slow) : dg ? S.diag : S.walk; v *= S.moveSpeed; bool stuck = false;
    if (ix) { addWalk(p.ax, v, ix, 0, !dg, stuck); if (G.mode != M_PLAY) return; }
    if (iy) { addWalk(p.ay, v, 0, iy, !dg, stuck); if (G.mode != M_PLAY) return; }
    // the first game's rule: while walking, drift 1 px at a time onto the 8 px half grid
    if (S.gridAssist > 0 && !dg && !stuck) { int c = iy ? p.x : p.y, o = ((c % 8) + 8) % 8; if (o && (g_tick & 1)) { int s = o < 4 ? -1 : 1; if (walkFits(p.x + (iy ? s : 0), p.y + (iy ? 0 : s))) { if (iy) p.x += s; else p.y += s; } } }
    plankEase();
    // ledges: push against one for a moment and hop down
    int fd = p.dir, c = colAt(G.R, p.x + DX[fd] * ((int)S.boxW / 2 + 2), p.y - h / 2 + DY[fd] * (h / 2 + 2)); static const int LD[4] = { C_LEDGE_S, C_LEDGE_N, C_LEDGE_E, C_LEDGE_W };
    if (stuck && c == LD[fd]) { if (++p.ledge > S.ledgeWait) { int n = 1; while (n < 96 && (n < 12 || !playerFits(G.R, p.x + DX[fd] * n, p.y + DY[fd] * n, false))) n++; if (n < 96) { p.hopLen = tmax(8, n * 2 / 3); p.hop = 1; p.hopDir = fd; sfx(SFX_HOP); } p.ledge = 0; } } else p.ledge = 0;
    // doors
    for (auto& o : G.R.objs) if (o.type == O_WARP && p.x >= o.x && p.x < o.x + o.w && p.y - 3 >= o.y && p.y - 3 < o.y + o.h) { G.warp = o; G.mode = o.style == 3 ? M_WIN : M_WARP; G.t = 0; p.swing = 0; sfx(o.style == 3 ? SFX_WIN : SFX_DOOR); return; }
}

// ---- everyone else ----
static void entMove(Ent& e, float vx, float vy, bool& hit) {
    e.ax += vx; e.ay += vy; hit = false;
    while (fabsf(e.ax) >= 1) { int s = e.ax > 0 ? 1 : -1; e.ax -= s; if (entFits(e, e.x + s, e.y)) e.x += s; else { hit = true; e.ax = 0; } }
    while (fabsf(e.ay) >= 1) { int s = e.ay > 0 ? 1 : -1; e.ay -= s; if (entFits(e, e.x, e.y + s)) e.y += s; else { hit = true; e.ay = 0; } }
}
static void entTick(Ent& e) {
    const Actor& a = P.actors[e.def]; Player& p = G.p; e.t++; bool hit = false; if (e.inv > 0) e.inv--;
    if (e.life > 0 && --e.life == 0) { e.dead = true; return; }
    int dx = p.x - e.x, dy = p.y - e.y, ad = tmax(abs(dx), abs(dy));
    if (e.kind == K_ITEM) {
        if (e.z > 0) e.z = tmax(0.f, e.z - .5f);
        if (abs(dx) < (a.bw + (int)P.set.boxW) / 2 && abs(dy) < (a.bh + (int)P.set.boxH) / 2 + 2) { e.dead = true; if (a.name == "HEART" || a.dmg > 1) { p.hp = tmin(p.hp + a.dmg, (int)P.set.hearts * 4); sfx(SFX_HEART); } else { p.ruby += tmax(1, a.dmg); sfx(SFX_RUBY); } }
        return;
    }
    if (e.kb > 0) { e.kb--; entMove(e, e.vx, e.vy, hit); return; }
    float v = a.speed; e.moving = false;
    switch (a.ai) {
    case AI_FACE: if (ad < 48) e.dir = abs(dx) > abs(dy) ? (dx > 0 ? DIR_E : DIR_W) : (dy > 0 ? DIR_S : DIR_N); break;
    case AI_CHASE: if (ad < 80) { int d = abs(dx) > abs(dy) ? (dx > 0 ? DIR_E : DIR_W) : (dy > 0 ? DIR_S : DIR_N); if (e.wait > 0 && e.mode == 2) { e.wait--; d = e.dir; } else { e.mode = 1; e.dir = d; } e.moving = true; entMove(e, DX[d] * v, DY[d] * v, hit); if (hit) { e.mode = 2; e.wait = 24; e.dir = abs(dx) > abs(dy) ? (dy > 0 ? DIR_S : DIR_N) : (dx > 0 ? DIR_E : DIR_W); } break; }   // else wander
    case AI_WANDER:
        if (--e.wait <= 0) { e.mode = e.mode == 1 ? 0 : 1; e.wait = 30 + rnd(70); if (e.mode == 1) e.dir = rnd(4); }
        if (e.mode == 1) { e.moving = true; entMove(e, DX[e.dir] * v, DY[e.dir] * v, hit); if (hit) { e.dir = rnd(4); if (e.kind == K_NPC) { e.mode = 0; e.wait = 40; } } } break;
    case AI_HOP:
        if (e.mode != 1) { if (--e.wait <= 0) { e.mode = 1; e.wait = 26; float l = tmax(1.f, sqrtf((float)(dx * dx + dy * dy))); if (ad < 96) { e.vx = dx / l * v; e.vy = dy / l * v; } else { e.vx = (rnd(3) - 1) * v; e.vy = (rnd(3) - 1) * v; } } }
        else { e.moving = true; e.z = sinf((26 - e.wait) / 26.f * 3.14159f) * 9; entMove(e, e.vx, e.vy, hit); if (--e.wait <= 0) { e.mode = 0; e.z = 0; e.wait = 30 + rnd(40); } } break;
    case AI_FLY: { e.moving = true; e.z = 8 + sinf(e.t * .1f) * 3; float l = tmax(1.f, sqrtf((float)(dx * dx + dy * dy))); bool near_ = ad < 110; entMove(e, (near_ ? dx / l * v * .6f : 0) + cosf(e.t * .05f) * v * .7f, (near_ ? dy / l * v * .6f : 0) + sinf(e.t * .037f) * v * .7f, hit); break; }
    }
    if (e.kind == K_ENEMY && !e.dead && abs(dx) < (a.bw + (int)P.set.boxW) / 2 - 1 && abs(dy) < (a.bh + (int)P.set.boxH) / 2 - 1) { int kx = 0, ky = 0; if (abs(dx) > abs(dy)) kx = dx > 0 ? 1 : -1; else ky = dy > 0 ? 1 : -1; hurtPlayer(a.dmg, kx, ky); }
}

static const int WIN_SHUT = 40, WIN_MIN = 120, WIN_MAX = 480;   // frames: the screen is shut, a press moves on, it moves on by itself
static void gameTick() {
    Player& p = G.p; G.t++; if (G.shake > 0) G.shake--;
    if (P.rooms.empty()) return;
    if (G.mode != M_PLAY) memset(p.buf, 0, sizeof p.buf);   // a press from before a fall, a door or a talk is forgotten
    switch (G.mode) {
    case M_PLAY: {
        if (g_pad.inv) { openInv(); break; }
        int wasX = p.x, wasY = p.y, room = G.room; playerTick(); if (G.mode != M_PLAY) break; plankTick(); raftTick(); if (G.mode != M_PLAY) break;
        { int dx = p.x - wasX, dy = p.y - wasY; if (room == G.room && abs(dx) <= 12 && abs(dy) <= 12) { p.mvx += (dx - p.mvx) * .25f; p.mvy += (dy - p.mvy) * .25f; if (fabsf(p.mvx) < .05f) p.mvx = 0; if (fabsf(p.mvy) < .05f) p.mvy = 0; } }
        shootTick(); ballTick();
        for (size_t i = 0; i < G.ents.size(); i++) entTick(G.ents[i]);
        for (auto& f : G.fx) { f.t++; f.x += f.vx; f.y += f.vy; if (f.vy) f.vy += .06f; }
        G.fx.erase(std::remove_if(G.fx.begin(), G.fx.end(), [](const Fx& f) { return f.t >= f.life; }), G.fx.end());
        if (!p.swing && !p.dash) { p.hits.clear(); G.ents.erase(std::remove_if(G.ents.begin(), G.ents.end(), [](const Ent& e) { return e.dead; }), G.ents.end()); }   // hits holds places in ents, so only tidy up between swings
        camTarget(G.R, p.x, p.y, G.camX, G.camY); break; }
    case M_TALK: {
        int n = pageLen(); if (G.shown < n) { if (++G.sayT >= P.set.textSpeed) { G.sayT = 0; if (++G.shown % 2 == 0) sfx(SFX_TEXT); } if (g_pad.ap && G.t > 6 && G.shown > 1) G.shown = n; }
        else if (g_pad.ap || g_pad.bp) { G.line += SAY_ROWS; G.shown = 0; G.sayAt = g_tick; if (G.line >= (int)G.lines.size()) { G.mode = M_PLAY; g_pad.ap = false; p.lastIn = -1; } else sfx(SFX_PAGE); }
        break; }
    case M_INV: invTick(); break;
    case M_SLIDE: { float k = tmin(1.f, G.t / (float)G.slideLen); G.camX = G.sx0 + (G.sx1 - G.sx0) * k; G.camY = G.sy0 + (G.sy1 - G.sy0) * k; if (G.t % 2 == 0) p.anim++; if (G.t >= G.slideLen) { G.mode = M_PLAY; G.oldRoom = -1; p.lastIn = -1; G.camX = G.sx1; G.camY = G.sy1; } break; }
    case M_WARP: {
        int n = G.warp.style == 2 ? 1 : (int)P.set.warpTime;
        if (G.t == n) { int r = P.room(G.warp.room); if (r < 0) r = G.room; int hp = p.hp; enterAt(r, G.warp.tx, G.warp.ty, G.warp.dir); p.hp = hp; G.mode = M_WARP; G.t = n; p.moving = false; p.swim = colAt(G.R, p.x, p.y - 3) == C_WATER; }
        if (G.t >= n * 2) { G.mode = M_PLAY; p.lastIn = -1; } break; }
    // the screen closes, YOU WON, and it opens again where the warp leads, with every heart back. Rubies and the bag stay
    case M_WIN: if (G.t > WIN_MAX || (G.t > WIN_MIN && (g_pad.ap || g_pad.bp))) {
        int r = P.room(G.warp.room); if (r < 0) r = G.room; enterAt(r, G.warp.tx, G.warp.ty, G.warp.dir); p.hp = (int)P.set.hearts * 4; p.inv = 0; p.moving = false; G.warp.style = 0; G.mode = M_WARP; G.t = (int)P.set.warpTime; } break;
    case M_FALL: if (!G.raft.on && G.raft.t > 0) G.raft.t--;
        if (G.drown && G.t <= 9) { auto wet = [&](int dx, int dy) { return colAt(G.R, p.x + dx, p.y - 3 + dy) == C_WATER; }; p.x += (wet(9, 0) && !wet(-9, 0)) - (wet(-9, 0) && !wet(9, 0)); p.y += (wet(0, 9) && !wet(0, -9)) - (wet(0, -9) && !wet(0, 9)); }   // clear of the shore
        if (G.t > 40) { G.mode = M_PLAY; toSafe(); p.hp -= G.drown ? 2 : 1; /* quarter hearts */ p.inv = (int)P.set.iframes; p.lastIn = -1; p.ax = p.ay = p.vx = p.vy = p.z = 0; p.swing = p.dash = p.charge = p.kb = p.bonk = p.ledge = p.hop = p.air = p.anim = 0; p.bounce = p.moving = false; } break;
    case M_DEAD: if (G.t > 150) { int ruby = p.ruby; newGame(); G.p.ruby = ruby; } break;
    }
}

// ---- drawing ----
static void drawEnt(const Ent& e, int ox, int oy) {
    if (e.dead || (e.life > 0 && e.life < 90 && (e.life >> 2 & 1))) return;
    const Actor& a = P.actors[e.def]; std::string n = a.spr[e.dir & 3]; int id = -1; if (a.ai == AI_HOP && e.mode == 1) { size_t k = n.find("Idle"); if (k != std::string::npos) id = spr(n.substr(0, k) + "Jump"); }
    if (id < 0) id = spr(n); if (id < 0) return; const Sprite& s = P.sprites[id];
    bool walks = a.ai == AI_WANDER || a.ai == AI_CHASE; int f = a.ai == AI_HOP && e.mode == 1 ? tmin(s.frames - 1, (26 - e.wait) * s.frames / 26) : walks && !e.moving ? 0 : a.ai == AI_FACE ? (int)(g_tick / 24 % s.frames) : (int)(g_tick / tmax(1, a.ai == AI_STILL && s.delay < 12 && a.kind == K_NPC ? 16 : s.delay) % s.frames);
    if (e.z > 1 && a.kind != K_ITEM) fill(ox + e.x - 4, oy + e.y - 2, 8, 2, 0x000000);
    drawSprite(id, f, ox + e.x, oy + e.y - (int)e.z, 1, a.pal, e.inv > 0 && (e.inv >> 1 & 1) ? 0xFFFFFF : 0);
}
static void drawPlayer(int x, int y) {
    const Player& p = G.p; if (p.inv > 0 && (g_tick >> 1 & 1) && G.mode == M_PLAY) return; static const char D[] = "SNEW"; std::string d(1, D[p.look > 0 && G.mode != M_FALL ? p.lookDir : p.dir]); const Settings& S = P.set; int w = tmax(1, (int)roundf(S.animWalk / S.moveSpeed));
    if (G.mode == M_DEAD) { int id = spr("ZinkDeath"); if (id >= 0) drawSprite(id, tmin(G.t / 10, P.sprites[id].frames - 1), x, y); return; }
    if (G.mode == M_FALL && G.drown) {   // a splash, a struggle, and under
        int id = spr("ZinkSwim" + d), sp = spr("WaterSplash"), k = tmax(0, G.t - 14); if (id >= 0 && k < 20) { Clip c(x - 24, y - 40, 48, 40); drawSprite(id, G.t / 4 % P.sprites[id].frames, x + (G.t >> 2 & 1), y + k); }
        for (int s = 0; s < 2 && sp >= 0; s++) { int t = G.t - s * 22, f = t / tmax(1, P.sprites[sp].delay); if (t >= 0 && f < P.sprites[sp].frames) drawSprite(sp, f, x, y); } return;
    }
    if (G.mode == M_FALL) { int id = spr("ZinkFall"); if (id >= 0 && G.t < 36) drawSprite(id, tmin(G.t / 6, P.sprites[id].frames - 1), x, y); return; }
    if (p.z > 1) fill(x - 5, y - 2, 10, 2, 0x000000);
    if (p.hover) { int up = tmin(4, tmin(p.hover, (int)S.hoverTime - p.hover) / 2) + (g_tick >> 3 & 1); y -= up; if (p.hover > 20 || (g_tick >> 1 & 1)) drawSprite(spr("Cloud"), 0, x, y + 6 - (int)p.z); }   // it flickers when it's about to go
    if (p.swing) { int f = p.swing <= swingEnd(0) ? 0 : p.swing <= swingEnd(1) ? 1 : 2; drawSprite(spr("ZinkSwordAttack" + d), f, x, y); return; }
    if (p.air) { int id = spr("ZinkJump" + d); drawSprite(id, id < 0 ? 0 : tmin(P.sprites[id].frames - 1, p.air * P.sprites[id].frames / tmax(1, p.airLen)), x, y - (int)p.z); return; }
    if (p.hop || p.bonk) { drawSprite(spr("ZinkJump" + d), 0, x, y - (int)p.z); return; }
    int id = spr((p.swim ? "ZinkSwim" : "ZinkWalk") + d); if (id < 0) return; int n = P.sprites[id].frames;
    drawSprite(id, p.swim ? (int)(g_tick / 14 % n) : p.moving ? (p.anim / tmax(1, w)) % n : 0, x, y);
}
// the status bar: always there, over everything else, never over the world
static void drawBar() {
    fill(0, 0, GW, BAR, 0); std::string n = sf("%d", G.p.ruby); int x = SLOT_X - 6 - (int)n.size() * 8, id = spr("IconMiniRuby"), hid = spr("HUDHeartContainerMeter"), hearts = tmax(1, (int)P.set.hearts), step = tmin(16, (x - 30) / hearts);
    for (int i = 0; i < hearts; i++) if (hid >= 0) { const Sprite& s = P.sprites[hid]; drawSprite(hid, tclamp(G.p.hp - i * 4, 0, 4), 2 + s.ox + i * step, s.oy); }
    text8(x, 4, n, 0xFFFFFF); if (id >= 0) drawSprite(id, 0, x - 6, 5 + P.sprites[id].oy); drawSlots();
}
// the box people talk in; more: a blinking arrow under the last line. The editor's FRAMES tab draws it too
static const int SAY_BH = 48;
static void drawSay(int bx, int by, const std::vector<std::string>& lines, int line, int shown, bool more, int frame, bool invert = false) {
    const int bw = GW - 16; BoxInk b = frameBox(bx, by, bw, SAY_BH, frame, invert); int n = shown;
    for (int i = 0; i < SAY_ROWS && line + i < (int)lines.size(); i++) { const std::string& s = lines[line + i]; int k = tmin(n, (int)s.size()); text8(bx + 12, by + 9 + i * 10, s.substr(0, k), b.fg); n -= k; }
    if (more && (g_tick >> 4 & 1)) for (int j = 0; j < 3; j++) fill(bx + bw / 2 - 3 + j, by + SAY_BH - 10 + j, 6 - j * 2, 1, b.fg);
}
// black but for a circle round x0,y0; k 1 is all of the screen
static void iris(int x0, int y0, float k) { int r = (int)(k * 170) + (k >= 1 ? 200 : 0); for (int y = 0; y < GH; y++) for (int x = 0; x < GW; x++) if ((x - x0) * (x - x0) + (y - y0) * (y - y0) > r * r) FB[y * W + x] = 0; }
// letters k times their size, dropping in one after the other and then waving
static void bigText(const char* s, int y, int k, int t) {
    int n = (int)strlen(s), x = (GW - n * 8 * k) / 2; static const u32 GOLD[4] = { 0xFCFCFC, 0xF8D878, 0xF8B800, 0xF8D878 };
    for (int i = 0; i < n; i++) { int a = t - i * 4; if (a < 0) continue; int dy = a < 12 ? -(12 - a) * (12 - a) / 2 : (int)roundf(sinf((g_tick - i * 5) * .09f) * 2);
        for (int p = 0; p < 2; p++) for (int j = 0; j < 9; j++) for (int b = 0; b < 8; b++) if (g_font.rows[(u8)s[i]][j] >> (7 - b) & 1) fill(x + (i * 8 + b) * k + (p ? 0 : k), y + dy + j * k + (p ? 0 : k), k, k, p ? GOLD[tclamp((int)(t / 6 % 24) - i, 0, 3) % 3] : 0x501000); }
}
static void drawWin(int t) {
    Clip c(0, BAR, GW, GH - BAR); fill(0, BAR, GW, GH - BAR, 0);
    // bursts, each somewhere else, never on the words' middle for long
    static const char* F[3] = { "EnemyExplosion", "MagicExplosion", "RedEnemyExplosion" };
    for (int i = 0; i < 4; i++) { int at = t - 50 - i * 14, id = spr(F[i % 3]); if (at < 0 || id < 0) continue; const Sprite& s = P.sprites[id]; int n = at / 56, f = at % 56 / tmax(1, s.delay); if (f < s.frames) drawSprite(id, f, 24 + (n * 73 + i * 61) % (GW - 48), BAR + 24 + (n * 37 + i * 29) % (PH - 32)); }
    bigText("You won", BAR + 14, 3, t); bigText("the game!", BAR + 46, 3, t - 30);
    // and Zink with a ruby held up
    if (t > 60) { int id = spr("ZinkCarryS"), rb = spr("Ruby"), y = BAR + PH - 10, hop = t % 60 < 16 ? (int)(sinf(t % 60 / 16.f * 3.14159f) * 5) : 0; if (id >= 0) drawSprite(id, 0, GW / 2, y - hop); if (rb >= 0) drawSprite(rb, (int)(g_tick / tmax(1, P.sprites[rb].delay) % P.sprites[rb].frames), GW / 2, y - 18 - hop); }
}
static void drawGame() {
    refreshSwap();
    CX0 = CY0 = 0; CX1 = GW; CY1 = GH; fill(0, 0, GW, GH, 0); int cx = (int)floorf(G.camX), cy = (int)floorf(G.camY) - BAR; if (G.shake) cy += (G.shake >> 1 & 1) ? 1 : -1;
    int ox = G.R.x * 8 - cx, oy = G.R.y * 8 - cy; bool slide = G.mode == M_SLIDE;
    { Clip cl(slide ? 0 : ox, slide ? 0 : oy, slide ? GW : G.R.w * 8, slide ? GH : G.R.h * 8);
      for (int l = 0; l < 2; l++) { if (slide) drawLayer(G.old, l, G.old.x * 8 - cx, G.old.y * 8 - cy); drawLayer(G.R, l, ox, oy); }
      drawPlanks(ox, oy);
      int px = ox + G.p.x, py = oy + G.p.y; if (slide) { float k = tmin(1.f, G.t / (float)G.slideLen); px = (int)(G.px0 + (G.px1 - G.px0) * k) - cx; py = (int)(G.py0 + (G.py1 - G.py0) * k) - cy; }
      drawRaft(px - G.p.x, py - G.p.y);
      std::vector<std::pair<int, int>> ord; for (size_t i = 0; i < G.ents.size(); i++) ord.push_back({ G.ents[i].y + (P.actors[G.ents[i].def].ai == AI_FLY ? 200 : 0), (int)i }); ord.push_back({ G.p.y, -1 }); for (size_t i = 0; i < G.balls.size(); i++) ord.push_back({ (int)G.balls[i].y + 2, -2 - (int)i }); std::sort(ord.begin(), ord.end());
      for (auto& o : ord) if (o.second < -1) drawBall(G.balls[-2 - o.second], ox, oy); else if (o.second < 0) drawPlayer(px, py); else drawEnt(G.ents[o.second], ox, oy);
      for (auto& f : G.fx) drawSprite(f.spr, tmin(f.t / tmax(1, P.sprites[f.spr].delay), P.sprites[f.spr].frames - 1), ox + (int)f.x, oy + (int)f.y);
      if (slide) drawLayer(G.old, 2, G.old.x * 8 - cx, G.old.y * 8 - cy); drawLayer(G.R, 2, ox, oy); }
    if (G.mode == M_DEAD && G.t > 20) { static const int D[4] = { 0, 90, 170, 230 }; tint(0, 0, GW, GH, 0, D[tmin(3, (G.t - 20) / 24)]); int id = spr("ZinkDeath"); if (id >= 0) drawPlayer(ox + G.p.x, oy + G.p.y); }
    if (G.mode == M_INV) { int up = tmax(0, 8 - G.t); drawInv(8, BAR + (PH - INV_BH) / 2 + up * up * 2, (int)P.set.frameBag); }
    if (G.mode == M_TALK) drawSay(8, G.sayTop ? BAR + 2 : GH - SAY_BH - 2, G.lines, G.line, G.shown, G.shown >= pageLen() && G.line + SAY_ROWS < (int)G.lines.size(), sayFrame(), sayInvert());
    if (G.mode == M_WARP) {
        int n = tmax(1, (int)P.set.warpTime); float k = G.t <= n ? 1 - G.t / (float)n : (G.t - n) / (float)n;
        if (G.warp.style == 1) { int lv = (int)(k * 4.99f); tint(0, 0, GW, GH, 0, 256 - lv * 64); }
        else if (G.warp.style == 0) iris(ox + G.p.x, oy + G.p.y - 8, k);
    }
    if (G.mode == M_WIN) { if (G.t < WIN_SHUT) iris(ox + G.p.x, oy + G.p.y - 8, 1 - G.t / (float)WIN_SHUT); else drawWin(G.t - WIN_SHUT); }
    drawBar();
    if (g_swapSay) { if (g_tick - g_swapSaid > 100) g_swapSay = false; else { const std::string& n = g_masters[g_swap].name; int w = tmin(GW - 8, (int)n.size() * 8 + 16), x = (GW - w) / 2; Clip c(x, 0, w, GH); fill(x, GH - 48, w, 15, (u32)P.set.ink); text8(x + 8, GH - 45, n, (u32)P.set.paper); } }
    swapScreen(FB, W, GW, GH);
}
