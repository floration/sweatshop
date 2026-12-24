#pragma once
// Everything the editor can change: palettes, tiles, sprites, actors, rooms and settings, plus the
// text format they are saved in. Shared by the game and by tools\bake.cpp, so nothing here draws or plays.
#include <cstdint>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <map>
#include <algorithm>
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32;

// ---- art: an 8x8 tile holds 0 (see-through) or 1-4 (a slot in its palette) ----
struct Pal { u32 c[4] = { 0, 0, 0, 0 }; std::string name; bool dirty = false; };   // 0xRRGGBB
struct Tile { u8 px[64] = {}; u16 pal = 0; u8 col = 0, kind = 255; bool dirty = false; };   // kind: 255 is what kinds.h says
struct SCell { u8 px[64] = {}; u16 pal = 0; };
static const int PAL_MAX = 1000, PACK_PAL = 254;   // the later packs' palettes start at 254: worlds saved before them may hold their own up to 253
struct Sprite {
    std::string name; int fw = 2, fh = 2;      // frame size in 8x8 tiles
    int ox = 8, oy = 16;                       // the point of the frame that sits on the actor's feet
    int delay = 8; bool loop = true, dirty = false; int frames = 1;
    std::vector<SCell> cells;                  // frames * fh * fw
    SCell& at(int f, int x, int y) { return cells[(size_t)(f * fh + y) * fw + x]; }
    const SCell& at(int f, int x, int y) const { return cells[(size_t)(f * fh + y) * fw + x]; }
    int get(int f, int x, int y) const { return at(f, x >> 3, y >> 3).px[(y & 7) * 8 + (x & 7)]; }
};
struct Sheet { const char* name; int first, cols, rows; };
// tile 0 is "nothing"
// new sheets go at the end, so the tile numbers in saved worlds stay right
enum { SH_FIELD, SH_ICE, SH_EXTRA, SH_ISLE, SH_INDOOR, SH_MOVING, SH_GREEN, SH_GB200, SH_CABIN, SH_WOODS, SH_GOODS, SH_AGES, SH_AGEGB, SH_BASIC, SH_MEUS, SH_MONO, SH_SHADE, SHEET_N };
static const Sheet SHEETS[SHEET_N] = { { "FIELD", 1, 100, 54 }, { "ICE", 5401, 80, 48 }, { "EXTRA", 9241, 32, 64 }, { "ISLE", 11289, 44, 40 }, { "INDOOR", 13049, 34, 42 }, { "MOVING", 14477, 16, 20 }, { "GREEN", 14797, 30, 88 },
    { "GB200", 17437, 40, 40 }, { "CABIN", 19037, 50, 20 }, { "WOODS", 20037, 44, 34 }, { "GOODS", 21533, 42, 14 }, { "AGES", 22121, 50, 202 }, { "AGEGB", 32221, 48, 72 },
    { "BASIC", 35677, 20, 18 }, { "MEUS", 36037, 50, 24 }, { "MONO", 37237, 36, 16 }, { "SHADE", 37813, 12, 18 } };
static const int TILE_N = 37813 + 12 * 18;
static const int PIT_TILES = 9241 + 32 * 63;   // 16 pit tiles in the last row of EXTRA, by which sides are ground: 1 N, 2 S, 4 E, 8 W
struct TileAnim { int first = 0, w = 1, h = 1, frames = 2, step = 1, delay = 12; };   // step: how many tile ids to the next frame

// ---- world ----
enum { C_OPEN, C_SOLID, C_NW, C_NE, C_SW, C_SE, C_WATER, C_PIT, C_GRASS, C_STAIRS, C_ICE, C_LEDGE_S, C_LEDGE_N, C_LEDGE_E, C_LEDGE_W, C_BUSH, C_N };
static const char* COL_NAME[C_N] = { "OPEN", "SOLID", "SLOPE NW", "SLOPE NE", "SLOPE SW", "SLOPE SE", "WATER", "PIT", "GRASS", "STAIRS", "ICE", "LEDGE S", "LEDGE N", "LEDGE E", "LEDGE W", "BUSH" };
enum { F_FLIPX = 1, F_FLIPY = 2, F_KEY = 4 };   // F_KEY: palette slot 1 is see-through
struct Cell { u16 t = 0, pal = 0; u8 fl = 0; bool operator==(const Cell& o) const { return t == o.t && pal == o.pal && fl == o.fl; } bool operator!=(const Cell& o) const { return !(*this == o); } };   // pal 0: the tile's own, else palette pal-1
enum { DIR_S, DIR_N, DIR_E, DIR_W };
static const char* DIR_NAME[4] = { "SOUTH", "NORTH", "EAST", "WEST" };
enum { O_ACTOR, O_SIGN, O_WARP, O_START, O_N };
static const char* OBJ_NAME[O_N] = { "ACTOR", "SIGN", "WARP", "START" };
struct Obj {
    int type = O_ACTOR, x = 0, y = 0, w = 16, h = 16;   // actors: x,y is the feet; the rest: a box from its top left corner
    int def = 0, dir = 0; std::string text;
    std::string room; int tx = 0, ty = 0, style = 0;    // warp target
};
struct Room {
    std::string name; int map = 0, x = 0, y = 0, w = 32, h = 16;   // in 8x8 cells; 32 x 16 is one screen
    std::vector<Cell> L[3]; std::vector<u8> col; std::vector<Obj> objs;
    void size(int W, int H) {
        Room o = *this; w = W; h = H;
        for (int l = 0; l < 3; l++) L[l].assign((size_t)w * h, Cell());
        col.assign((size_t)w * h, 0);
        for (int yy = 0; yy < std::min(o.h, h); yy++) for (int xx = 0; xx < std::min(o.w, w); xx++) {
            size_t a = (size_t)yy * w + xx, b = (size_t)yy * o.w + xx;
            if (b < o.col.size()) { for (int l = 0; l < 3; l++) L[l][a] = o.L[l][b]; col[a] = o.col[b]; }
        }
    }
    bool in(int cx, int cy) const { return cx >= 0 && cy >= 0 && cx < w && cy < h; }
};
enum { K_NPC, K_ENEMY, K_ITEM, K_PROP, K_N };
static const char* KIND_NAME[K_N] = { "NPC", "ENEMY", "ITEM", "PROP" };
enum { AI_STILL, AI_FACE, AI_WANDER, AI_HOP, AI_CHASE, AI_FLY, AI_N };
static const char* AI_NAME[AI_N] = { "STAND", "FACE PLAYER", "WANDER", "HOP", "CHASE", "FLY" };
struct Actor {
    std::string name; int kind = K_NPC, ai = AI_STILL;
    std::string spr[4];                        // by direction: S N E W
    float speed = 0.5f; int hp = 2, dmg = 2, bw = 12, bh = 10, pal = 0;   // pal: 0 keeps the sprite's own colours
    std::string text;
};

// frames for text boxes, in the order of goochie's sheet: 4 of 48 px, 39 of 32 px, 100 of 24 px. FRAME_PAGE: the page with a folded corner
static const int FRAME_N = 143, FRAME_AT[4] = { 0, 4, 43, FRAME_N }, FRAME_PX[3] = { 48, 32, 24 }, FRAME_PAGE = 21;
static const int FRAME_DEF[3] = { 70, 101, 27 };   // people, signs, the bag. The editor counts from 1, so there these are 71, 102 and 28

// ---- settings: every number the player and the screen use ----
struct Settings {
    float moveSpeed = 1, jumpSpeed = 1, attackSpeed = 1;   // times the numbers below: all walking and swimming, the jump, the swing
    float walk = 1.5f, diag = 1.0f, slow = 1.25f, slowDiag = 0.83f, stairs = 0.6875f, swim = 0.75f, iceSpeed = 2;
    float boxW = 12, boxH = 10, nudge = 8, gridAssist = 0;
    float dash = 4, dashCharge = 30, bonkTime = 36, bonkBack = 51;
    float swing1 = 4, swing2 = 5, swing3 = 7, swordReach = 15, swordWide = 28, swordDmg = 1;
    float knock = 3, knockTime = 10, iframes = 60, hearts = 3, ledgeWait = 20;
    float slide = 5, warpTime = 24, textSpeed = 2, talkReach = 10, animWalk = 7;
    float jumpDist = 24, jumpTime = 16, jumpHigh = 13, raftSpeed = 1, hoverTime = 60, startAt = 2;
    float shotSpeed = 3, shotRange = 96, shotWait = 20, shotDmg = 1, shotDrift = .6f, shotPush = 1.5f;
    // paper and ink here are the light and the dark color of the frame sheet. The editor calls the inside of a frame PAPER and its lines and text INK, see paperOf
    float paper = 0xEDEDED, ink = 0x111111, frameTalk = (float)FRAME_DEF[0], frameSign = (float)FRAME_DEF[1], frameBag = (float)FRAME_DEF[2], frameFlip = 0;
};
struct SetDef { const char* key; float Settings::* p; float lo, hi, step; const char* label; };
static const SetDef SETS[] = {
    { "movespeed", &Settings::moveSpeed, .25f, 4, .05f, "PLAYER SPEED, TIMES" }, { "jumpspeed", &Settings::jumpSpeed, .25f, 4, .05f, "JUMP SPEED, TIMES" }, { "attackspeed", &Settings::attackSpeed, .25f, 4, .05f, "ATTACK SPEED, TIMES" },
    { "walk", &Settings::walk, .25f, 6, .0625f, "WALK SPEED" }, { "diag", &Settings::diag, .25f, 6, .0625f, "DIAGONAL, PER AXIS" },
    { "slow", &Settings::slow, .1f, 6, .0625f, "GRASS SPEED" }, { "slowdiag", &Settings::slowDiag, .1f, 6, .01f, "GRASS DIAGONAL" },
    { "stairs", &Settings::stairs, .1f, 6, .0625f, "STAIRS SPEED" }, { "swim", &Settings::swim, .1f, 6, .0625f, "SWIM SPEED" }, { "icespeed", &Settings::iceSpeed, .25f, 6, .125f, "ICE SPEED" },
    { "boxw", &Settings::boxW, 4, 16, 1, "BODY WIDTH" }, { "boxh", &Settings::boxH, 4, 16, 1, "BODY HEIGHT" },
    { "nudge", &Settings::nudge, 0, 16, 1, "CORNER NUDGE, PX" }, { "grid", &Settings::gridAssist, 0, 1, 1, "HALF GRID ASSIST" },
    { "dash", &Settings::dash, 1, 8, .25f, "DASH SPEED" }, { "dashcharge", &Settings::dashCharge, 0, 60, 1, "DASH CHARGE" },
    { "bonktime", &Settings::bonkTime, 0, 90, 1, "BONK TIME" }, { "bonkback", &Settings::bonkBack, 0, 90, 1, "BONK RECOIL, PX" },
    { "swing1", &Settings::swing1, 1, 30, 1, "SWING FRAME 1" }, { "swing2", &Settings::swing2, 1, 30, 1, "SWING FRAME 2" }, { "swing3", &Settings::swing3, 1, 30, 1, "SWING FRAME 3" },
    { "reach", &Settings::swordReach, 4, 40, 1, "SWORD REACH" }, { "wide", &Settings::swordWide, 4, 48, 1, "SWORD WIDTH" }, { "sworddmg", &Settings::swordDmg, 1, 20, 1, "SWORD DAMAGE" },
    { "knock", &Settings::knock, 0, 8, .25f, "KNOCKBACK SPEED" }, { "knocktime", &Settings::knockTime, 0, 40, 1, "KNOCKBACK TIME" }, { "iframes", &Settings::iframes, 0, 180, 5, "SAFE TIME AFTER HIT" },
    { "hearts", &Settings::hearts, 1, 10, 1, "HEARTS" }, { "ledge", &Settings::ledgeWait, 0, 60, 1, "LEDGE HOP WAIT" },
    { "slide", &Settings::slide, 1, 32, .5f, "ROOM SLIDE SPEED" }, { "warptime", &Settings::warpTime, 1, 120, 1, "DOOR FADE TIME" },
    { "textspeed", &Settings::textSpeed, 1, 12, 1, "TEXT, FRAMES/LETTER" }, { "talkreach", &Settings::talkReach, 2, 32, 1, "TALK REACH" }, { "animwalk", &Settings::animWalk, 1, 30, 1, "WALK ANIM DELAY" },
    { "jumpdist", &Settings::jumpDist, 4, 96, 1, "JUMP LENGTH, PX" }, { "jumptime", &Settings::jumpTime, 4, 60, 1, "JUMP TIME" }, { "jumphigh", &Settings::jumpHigh, 0, 40, 1, "JUMP HEIGHT, PX" },
    { "raftspeed", &Settings::raftSpeed, .125f, 4, .125f, "RAFT SPEED" }, { "hovertime", &Settings::hoverTime, 1, 600, 1, "CLOUD TIME" },
    { "startat", &Settings::startAt, 0, 2, 1, "START MAP" },   /* was "devstart" before the world map; old files' value is left out on purpose */
    { "shotspeed", &Settings::shotSpeed, .5f, 10, .25f, "BALL SPEED" }, { "shotrange", &Settings::shotRange, 8, 400, 4, "BALL RANGE, PX" }, { "shotwait", &Settings::shotWait, 1, 120, 1, "BALL WAIT" },
    { "shotdmg", &Settings::shotDmg, 1, 20, 1, "BALL DAMAGE" }, { "shotdrift", &Settings::shotDrift, 0, 2, .05f, "BALL DRIFT, TIMES" }, { "shotpush", &Settings::shotPush, 0, 8, .25f, "BALL PUSH" },
    { "paper", &Settings::paper, 0, 16777215, 1, 0 }, { "ink", &Settings::ink, 0, 16777215, 1, 0 },
    { "frametalk", &Settings::frameTalk, 0, FRAME_N - 1, 1, 0 }, { "framesign", &Settings::frameSign, 0, FRAME_N - 1, 1, 0 }, { "framebag", &Settings::frameBag, 0, FRAME_N - 1, 1, 0 }, { "frameflip", &Settings::frameFlip, 0, 1, 1, 0 },   /* no label: these have a tab of their own */
};
static const int SET_N = sizeof SETS / sizeof SETS[0];

struct Project {
    std::vector<Pal> pals; std::vector<Tile> tiles; std::vector<TileAnim> anims; std::vector<Sprite> sprites;
    std::vector<Actor> actors; std::vector<Room> rooms; Settings set;
    int sprite(const std::string& n) const { for (size_t i = 0; i < sprites.size(); i++) if (sprites[i].name == n) return (int)i; return -1; }
    int actor(const std::string& n) const { for (size_t i = 0; i < actors.size(); i++) if (actors[i].name == n) return (int)i; return -1; }
    int room(const std::string& n) const { for (size_t i = 0; i < rooms.size(); i++) if (rooms[i].name == n) return (int)i; return -1; }
    int roomAt(int map, int cx, int cy) const { for (size_t i = 0; i < rooms.size(); i++) { const Room& r = rooms[i]; if (r.map == map && r.in(cx - r.x, cy - r.y)) return (int)i; } return -1; }
};

// ---- text format: one item a line, words split by spaces, %XX inside words ----
static std::string enc(const std::string& s) {
    if (s.empty()) return "-";
    if (s == "-") return "%2D";
    std::string o; char b[4]; for (unsigned char c : s) { if (c <= 32 || c == '%' || c >= 127) { snprintf(b, 4, "%%%02X", c); o += b; } else o += (char)c; } return o;
}
static std::string dec(const std::string& s) {
    if (s == "-") return "";
    std::string o; for (size_t i = 0; i < s.size(); i++) if (s[i] == '%' && i + 2 < s.size()) { o += (char)strtol(s.substr(i + 1, 2).c_str(), 0, 16); i += 2; } else o += s[i]; return o;
}
static std::string sf(const char* f, ...) {
    va_list a, b; va_start(a, f); va_copy(b, a);
    int n = vsnprintf(nullptr, 0, f, a); std::vector<char> t((size_t)std::max(0, n) + 1); vsnprintf(t.data(), t.size(), f, b);
    va_end(a); va_end(b); return t.data();
}
static std::string pxText(const u8* px) {
    bool any = false; for (int i = 0; i < 64; i++) any |= px[i] != 0;
    if (!any) return ".";
    std::string s(64, '0'); for (int i = 0; i < 64; i++) s[i] = (char)('0' + px[i]); return s;
}
static void pxRead(const std::string& s, u8* px) { for (int i = 0; i < 64; i++) px[i] = s.size() == 64 && s[i] >= '0' && s[i] <= '4' ? s[i] - '0' : 0; }

static std::string saveText(const Project& P) {
    std::string o = "link1\n";
    for (auto& d : SETS) o += sf("set %s %.8g\n", d.key, (double)(P.set.*d.p));
    for (size_t i = 0; i < P.pals.size(); i++) if (P.pals[i].dirty) o += sf("pal %d %s %06X %06X %06X %06X\n", (int)i, enc(P.pals[i].name).c_str(), P.pals[i].c[0], P.pals[i].c[1], P.pals[i].c[2], P.pals[i].c[3]);
    for (size_t i = 0; i < P.tiles.size(); i++) if (P.tiles[i].dirty) o += sf("tile %d %d %d ", (int)i, P.tiles[i].pal, P.tiles[i].col) + pxText(P.tiles[i].px) + "\n";
    for (size_t i = 0; i < P.tiles.size();) { size_t j = i; while (j < P.tiles.size() && P.tiles[j].kind == P.tiles[i].kind) j++; if (P.tiles[i].kind != 255) o += sf("kind %d %d %d\n", (int)i, (int)(j - i), P.tiles[i].kind); i = j; }
    for (auto& a : P.anims) o += sf("anim %d %d %d %d %d %d\n", a.first, a.w, a.h, a.frames, a.step, a.delay);
    for (auto& s : P.sprites) if (s.dirty) {
        o += sf("sprite %s %d %d %d %d %d %d %d", enc(s.name).c_str(), s.fw, s.fh, s.ox, s.oy, s.delay, (int)s.loop, s.frames);
        for (auto& c : s.cells) o += sf(" %d ", c.pal) + pxText(c.px);
        o += "\n";
    }
    for (auto& a : P.actors) o += sf("actor %s %d %d %s %s %s %s %.4g %d %d %d %d %d %s\n", enc(a.name).c_str(), a.kind, a.ai, enc(a.spr[0]).c_str(), enc(a.spr[1]).c_str(), enc(a.spr[2]).c_str(), enc(a.spr[3]).c_str(), a.speed, a.hp, a.dmg, a.bw, a.bh, a.pal, enc(a.text).c_str());
    for (auto& r : P.rooms) {
        o += sf("room %s %d %d %d %d %d\n", enc(r.name).c_str(), r.map, r.x, r.y, r.w, r.h);
        for (int l = 0; l < 3; l++) {
            bool any = false; for (auto& c : r.L[l]) any |= c != Cell();
            if (!any) continue;
            o += sf("cells %d", l);
            for (size_t i = 0; i < r.L[l].size();) { size_t j = i; while (j < r.L[l].size() && r.L[l][j] == r.L[l][i]) j++; const Cell& c = r.L[l][i]; o += sf(" %d", c.t); if (c.pal || c.fl) o += sf(".%d.%d", c.pal, c.fl); if (j - i > 1) o += sf("*%d", (int)(j - i)); i = j; }
            o += "\n";
        }
        o += "col"; for (size_t i = 0; i < r.col.size();) { size_t j = i; while (j < r.col.size() && r.col[j] == r.col[i]) j++; o += sf(" %d", r.col[i]); if (j - i > 1) o += sf("*%d", (int)(j - i)); i = j; } o += "\n";
        for (auto& b : r.objs) o += sf("obj %d %d %d %d %d %s %d %s %s %d %d %d\n", b.type, b.x, b.y, b.w, b.h, enc(b.type == O_ACTOR && b.def >= 0 && b.def < (int)P.actors.size() ? P.actors[b.def].name : "").c_str(), b.dir, enc(b.text).c_str(), enc(b.room).c_str(), b.tx, b.ty, b.style);
    }
    return o;
}

// Loads on top of the baked art already in P. Rooms, actors and animations are replaced. False when the text isn't ours.
static bool loadText(Project& P, const std::string& t) {
    if (t.compare(0, 5, "link1") != 0) return false;
    P.rooms.clear(); P.actors.clear(); P.anims.clear();
    size_t p = 0; std::vector<std::string> w; Room* R = nullptr;
    auto I = [&](size_t i) { return i < w.size() ? atoi(w[i].c_str()) : 0; };
    auto S = [&](size_t i) { return i < w.size() ? dec(w[i]) : std::string(); };
    auto U8 = [&](size_t i) { return (u8)std::min(255, std::max(0, I(i))); };
    auto PN = [&](size_t i) { return (u16)std::min(PAL_MAX, std::max(0, I(i))); };
    while (p < t.size()) {
        size_t e = t.find('\n', p); if (e == std::string::npos) e = t.size();
        w.clear(); for (size_t i = p; i < e;) { while (i < e && (t[i] == ' ' || t[i] == '\r')) i++; size_t j = i; while (j < e && t[j] != ' ' && t[j] != '\r') j++; if (j > i) w.push_back(t.substr(i, j - i)); i = j; }
        p = e + 1; if (w.empty()) continue;
        const std::string& k = w[0];
        if (k == "set" && w.size() > 2 && w[1].compare(0, 5, "frame") == 0 && I(2) >= FRAME_N) continue;   // there was a frame 144 for a while: back to the usual one
        if (k == "set" && w.size() > 2) { for (auto& d : SETS) if (w[1] == d.key) P.set.*d.p = std::min(d.hi, std::max(d.lo, (float)atof(w[2].c_str()))); }
        else if (k == "pal" && w.size() > 6) { int i = I(1); if (i < 0 || i >= PAL_MAX) continue; if (i >= (int)P.pals.size()) P.pals.resize(i + 1); P.pals[i].name = S(2); for (int c = 0; c < 4; c++) P.pals[i].c[c] = (u32)strtoul(w[3 + c].c_str(), 0, 16) & 0xFFFFFF; P.pals[i].dirty = true; }
        else if (k == "tile" && w.size() > 4) { int i = I(1); if (i < 1 || i >= (int)P.tiles.size()) continue; Tile& T = P.tiles[i]; T.pal = PN(2); T.col = U8(3) < C_N ? U8(3) : 0; pxRead(w[4], T.px); T.dirty = true; }
        else if (k == "kind" && w.size() > 3) { for (int i = std::max(1, I(1)), e2 = std::min((int)P.tiles.size(), I(1) + std::min(TILE_N, I(2))); i < e2; i++) P.tiles[i].kind = U8(3); }
        else if (k == "anim" && w.size() > 6) { TileAnim a; a.first = I(1); a.w = std::max(1, I(2)); a.h = std::max(1, I(3)); a.frames = std::max(1, I(4)); a.step = I(5); a.delay = std::max(1, I(6)); P.anims.push_back(a); }
        else if (k == "sprite" && w.size() > 8) {
            Sprite s; s.name = S(1); s.fw = std::min(16, std::max(1, I(2))); s.fh = std::min(16, std::max(1, I(3))); s.ox = I(4); s.oy = I(5); s.delay = std::max(1, I(6)); s.loop = I(7) != 0; s.frames = std::min(64, std::max(1, I(8))); s.dirty = true;
            s.cells.resize((size_t)s.fw * s.fh * s.frames);
            for (size_t i = 0; i < s.cells.size() && 10 + i * 2 < w.size(); i++) { s.cells[i].pal = PN(9 + i * 2); pxRead(w[10 + i * 2], s.cells[i].px); }
            int i = P.sprite(s.name); if (i < 0) P.sprites.push_back(s); else P.sprites[i] = s;
        }
        else if (k == "actor" && w.size() > 13) {
            Actor a; a.name = S(1); a.kind = std::min(K_N - 1, std::max(0, I(2))); a.ai = std::min(AI_N - 1, std::max(0, I(3))); for (int d = 0; d < 4; d++) a.spr[d] = S(4 + d);
            a.speed = (float)atof(w[8].c_str()); a.hp = I(9); a.dmg = I(10); a.bw = std::max(2, I(11)); a.bh = std::max(2, I(12)); a.pal = PN(13); a.text = S(14); P.actors.push_back(a);
        }
        else if (k == "room" && w.size() > 6) { Room r; r.name = S(1); r.map = I(2); r.x = I(3); r.y = I(4); r.size(std::min(256, std::max(4, I(5))), std::min(256, std::max(4, I(6)))); P.rooms.push_back(r); R = &P.rooms.back(); }
        else if ((k == "cells" || k == "col") && R) {
            size_t at = 0, n = R->col.size(); int l = k == "cells" ? std::min(2, std::max(0, I(1))) : 0;
            for (size_t i = k == "cells" ? 2 : 1; i < w.size() && at < n; i++) {
                int a = 0, b = 0, c = 0, m = 1; const char* s = w[i].c_str(); a = atoi(s);
                if (const char* q = strchr(s, '.')) { b = atoi(q + 1); if (const char* z = strchr(q + 1, '.')) c = atoi(z + 1); }
                if (const char* q = strchr(s, '*')) m = std::max(1, atoi(q + 1));
                for (; m-- && at < n; at++) if (k == "col") R->col[at] = (u8)(a < C_N ? a : 0); else { Cell& x = R->L[l][at]; x.t = (u16)(a >= 0 && a < TILE_N ? a : 0); x.pal = (u16)std::min(PAL_MAX, std::max(0, b)); x.fl = (u8)c; }
            }
        }
        else if (k == "obj" && R && w.size() > 12) {
            Obj b; b.type = std::min(O_N - 1, std::max(0, I(1))); b.x = I(2); b.y = I(3); b.w = std::max(1, I(4)); b.h = std::max(1, I(5)); b.def = P.actor(S(6)); if (b.def < 0) b.def = 0;
            b.dir = I(7) & 3; b.text = S(8); b.room = S(9); b.tx = I(10); b.ty = I(11); b.style = I(12); R->objs.push_back(b);
        }
    }
    // palette numbers past the end fall back to the first one
    auto fix = [&](u16& v) { if (v >= P.pals.size()) v = 0; };
    for (auto& T : P.tiles) fix(T.pal);
    for (auto& s : P.sprites) for (auto& c : s.cells) fix(c.pal);
    for (auto& a : P.actors) if (a.pal > (int)P.pals.size()) a.pal = 0;
    for (auto& r : P.rooms) for (auto& L : r.L) for (auto& c : L) if (c.pal > P.pals.size()) c.pal = 0;
    return !P.rooms.empty();
}

// ---- the baked art blob: run-length coded bytes ----
static std::vector<u8> rlePack(const std::vector<u8>& d) {
    std::vector<u8> o; size_t i = 0;
    while (i < d.size()) {
        size_t j = i; while (j < d.size() && d[j] == d[i] && j - i < 127) j++;
        if (j - i >= 3) { o.push_back((u8)(128 | (j - i))); o.push_back(d[i]); i = j; continue; }
        size_t s = i; while (i < d.size() && i - s < 127) { if (i + 2 < d.size() && d[i] == d[i + 1] && d[i] == d[i + 2]) break; i++; }
        o.push_back((u8)(i - s)); o.insert(o.end(), d.begin() + s, d.begin() + i);
    }
    return o;
}
static std::vector<u8> rleUnpack(const u8* p, size_t n) {
    std::vector<u8> o; size_t i = 0;
    while (i < n) { int c = p[i++]; if (c & 128) { o.insert(o.end(), c & 127, p[i]); i++; } else { o.insert(o.end(), p + i, p + i + c); i += c; } }
    return o;
}
// a frame off goochie's sheet: n x n, stretched by repeating what lies between its corners. px: 0 outside, 1 light, 2 dark
struct Frame { int n = 0, c = 8; bool dark = false; std::vector<u8> px; };   // dark: its inside is, so the text on it is light
struct FontArt { u8 rows[256][9] = {}; Frame frames[FRAME_N]; };
struct Wr { std::vector<u8> d; void b(int v) { d.push_back((u8)v); } void w(u32 v) { b(v); b(v >> 8); b(v >> 16); b(v >> 24); } void s(const std::string& t) { b((int)t.size()); d.insert(d.end(), t.begin(), t.end()); } void px(const u8* p) { for (int i = 0; i < 64; i += 2) b(p[i] | p[i + 1] << 4); } };
struct Rd { const std::vector<u8>& d; size_t p = 0; int b() { return p < d.size() ? d[p++] : 0; } u32 w() { u32 v = b(); v |= b() << 8; v |= b() << 16; v |= (u32)b() << 24; return v; } u16 h() { int v = b(); return (u16)(v | b() << 8); } std::string s() { int n = b(); std::string t; while (n--) t += (char)b(); return t; } void px(u8* o) { for (int i = 0; i < 64; i += 2) { int v = b(); o[i] = v & 15; o[i + 1] = v >> 4; } } };
static std::vector<u8> packArt(const Project& P, const FontArt& F) {
    Wr w; w.w((u32)P.pals.size()); for (auto& p : P.pals) { w.s(p.name); for (u32 c : p.c) w.w(c); }
    w.w((u32)P.tiles.size()); for (auto& t : P.tiles) { w.b(t.pal); w.b(t.pal >> 8); w.b(t.col); w.px(t.px); }
    w.w((u32)P.sprites.size()); for (auto& s : P.sprites) { w.s(s.name); w.b(s.fw); w.b(s.fh); w.w((u32)s.ox); w.w((u32)s.oy); w.b(s.delay); w.b(s.loop); w.b(s.frames); for (auto& c : s.cells) { w.b(c.pal); w.b(c.pal >> 8); w.px(c.px); } }
    for (auto& r : F.rows) for (u8 v : r) w.b(v);
    for (auto& f : F.frames) { w.b(f.n); w.b(f.c); w.b(f.dark); for (u8 v : f.px) w.b(v); }
    return rlePack(w.d);
}
static void unpackArt(Project& P, FontArt& F, const u8* p, size_t n) {
    std::vector<u8> d = rleUnpack(p, n); Rd r{ d };
    P.pals.resize(r.w()); for (auto& q : P.pals) { q.name = r.s(); for (u32& c : q.c) c = r.w(); q.dirty = false; }
    P.tiles.resize(r.w()); for (auto& t : P.tiles) { t.pal = r.h(); t.col = r.b(); r.px(t.px); t.dirty = false; }
    P.sprites.resize(r.w()); for (auto& s : P.sprites) { s.name = r.s(); s.fw = r.b(); s.fh = r.b(); s.ox = (int)r.w(); s.oy = (int)r.w(); s.delay = r.b(); s.loop = r.b() != 0; s.frames = r.b(); s.dirty = false; s.cells.resize((size_t)s.fw * s.fh * s.frames); for (auto& c : s.cells) { c.pal = r.h(); r.px(c.px); } }
    for (auto& q : F.rows) for (u8& v : q) v = r.b();
    for (auto& f : F.frames) { f.n = r.b(); f.c = r.b(); f.dark = r.b() != 0; f.px.resize((size_t)f.n * f.n); for (u8& v : f.px) v = r.b(); }
}
