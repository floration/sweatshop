// simp.h - SimpCity 2027: the city is finished, so all that is left to do is to give money to streamers. The window and its sheets.
// The words are in simp_words.h, the rules in simp_town.h, the pictures in simp_faces.h, simp_city.h and simp_paper.h.
#pragma once
#include "simp_town.h"
#include "simp_faces.h"
#include "simp_city.h"
#include "simp_paper.h"
#include "simp_title.h"

// What has to be painted before one can play. A thread does it while the window says so. The portraits stay for the next time.
struct ScArt {
    static const int ALL = SC_GIRLS + 3;                     // the title takes as long as three portraits
    ScCity city; std::atomic<int> done{ 0 }; std::atomic<bool> ok{ false }; double ms = 0, titleMs = 0;
    static std::vector<ScPortrait>& faces() { static std::vector<ScPortrait> f(SC_GIRLS); return f; }
    static ScTitlePic& title() { static ScTitlePic t; return t; }
};
static std::shared_ptr<ScArt> scPaintAll(const ScTown& t) {
    auto a = std::make_shared<ScArt>();
    a->city.make(t);
    std::thread([a] {
        static std::mutex one; static bool had = false; { std::lock_guard<std::mutex> l(one); const double t0 = nowMs(); if (!had) for (int i = 0; i < SC_GIRLS; i++) { ScArt::faces()[i] = scPortrait(i); a->done = i + 1; } const double t1 = nowMs(); if (!had) ScArt::title() = scTitle(); had = true; a->ms = t1 - t0; a->titleMs = nowMs() - t1; }
        a->done = ScArt::ALL; a->ok = true;
    }).detach();
    return a;
}

struct SimpWin : Win {
    enum Page { LOAD, TITLE, CITY }; enum Sheet { NONE, PAPER, GIVE, SELL, BOOKS, NOTE };
    static constexpr int BOX = 74, FOOT = 20; static const Box view() { return { BOX, 0, SC_W - BOX, SC_H - FOOT }; }
    std::vector<u32> px = std::vector<u32>((size_t)SC_W * SC_H); Box at_ = {}; Page page = LOAD; Sheet sheet = NONE;
    ScTown t; std::shared_ptr<ScArt> art; std::unique_ptr<ScPage> news; Rng g{ DR.next() };
    float clock = 0, life = 0, camX = 0, camY = 0, newsT = 0, thanksT = 9, lift = -1; int speed = 1, who = 0, tool = -1, over = -1; bool drag = false, moved = false; int dx = 0, dy = 0, hover = -1;
    str status = "Everything is built.", thanks, noteHead, noteText; const char* noteIcon = "simp";
    struct Car { bool alongX; int road; float at, speed; u32 color; }; std::vector<Car> cars; struct Heart { float x, y, vx, vy, t; int kind; }; std::vector<Heart> hearts;

    SimpWin() {
        title = "SimpCity 2027"; icon = "simp"; w = SC_W + 8; h = SC_H + 48; t.unpack(GS.simp); art = scPaintAll(t); look(16, 14);
        static const u32 C[] = { 0xD03028, 0xF0F0F0, 0x3868C0, 0xE8C030, 0x484850, 0x38A060 }; for (int i = 0; i < 34; i++) cars.push_back({ g.ch(.5f), g.i(7), g.r(0, 31), g.r(1.1f, 2.6f) * (g.ch(.5f) ? 1 : -1), C[g.i(6)] });
    }
    static float dayLength(int s) { return s == 0 ? 45.f : s == 1 ? 22.f : 10.f; }
    void look(float x, float y) { const PV p = ScCity::spot(x, y); camX = p.x - view().w / 2.f; camY = p.y - view().h / 2.f; hold(); }
    void hold() { camX = clampv(camX, 60.f, (float)ScCity::W - view().w - 60); camY = clampv(camY, 40.f, (float)ScCity::H - view().h - 10); }
    void save() { GS.simp = t.pack(); saveState(); }
    bool live(int i) const { return !t.left && hash2(t.day * 4 + (int)(clock * 4), i, 50) % 4 != 0; }
    static void sSheet() { for (int i = 0; i < 4; i++) sfx(900.f + i * 300, 500, .05f, .06f, WV_NOISE, i * .045f); }
    static void sDuck(int n) { for (int i = 0; i < n; i++) { sfx(620, 330, .13f, .13f, WV_SAW, i * .17f); sfx(1240, 700, .11f, .06f, WV_SQR, i * .17f); } }   // the alert for a donation
    static void sCoin(int n) { for (int i = 0; i < n; i++) { sfx(1980, 1980, .05f, .06f, WV_SQR, i * .06f); sfx(2640, 2640, .16f, .06f, WV_SQR, i * .06f + .04f); } }

    // ---- what one can do
    void note(const str& a, const str& b, const char* i = "simp") { noteHead = a; noteText = b; noteIcon = i; sheet = NOTE; sClick(); }
    void restart() { t = ScTown(); clock = 0; lift = -1; art->city.make(t); sheet = NONE; page = CITY; look(16, 14); save(); }
    void openGive(int i) { who = i; sheet = GIVE; thanks.clear(); hearts.clear(); sSheet(); }
    void give(int dollars) {
        if (t.left) { thanks = "(She has left the planet.)"; return; }
        if (dollars <= 0 || dollars > t.money) { thanks = t.money ? "(You have " + scDollars(t.money) + ". You look at it for a while.)" : "(There is nothing in there. You look again.)"; sfx(150, 110, .18f, .12f, WV_SQR); return; }
        const bool there = live(who), all = dollars == t.money; const int was = t.stage(who); const bool up = t.give(who, dollars);
        thanks = !there ? pick("(She is offline. The money is not.)|(It was sent to an empty chair.)|(A lamp thanks you.)", g) : pick(dollars < 20 ? SC_CAST[who].little : SC_CAST[who].much, g);
        if (up) { thanks += str(" ") + "(She now lives in " + SC_HOME[t.stage(who)] + ".)"; rebuild(who); sfx(523, 523, .1f, .1f, WV_SQR); sfx(659, 659, .1f, .1f, WV_SQR, .1f); sfx(784, 784, .1f, .1f, WV_SQR, .2f); sfx(1047, 1047, .3f, .1f, WV_SQR, .3f); }
        thanksT = 0; sCoin(dollars < 20 ? 1 : dollars < 100 ? 2 : 4); if (there) sDuck(dollars < 20 ? 1 : dollars < 100 ? 2 : 3);
        for (int i = 0; i < std::min(40, 3 + dollars / 12); i++) hearts.push_back({ 98 + g.r(-60, 60), 250, g.r(-14, 14), g.r(-95, -50), -g.r(0, .7f), g.i(3) });
        if (all && dollars >= 100) helperEvent("simp", "broke"); else if (was == 0 && up) helperEvent("simp", "home");
        if (t.ready()) { t.left = 1; lift = 0; art->city.make(t); }   // she is not the only one who has seen enough
        save();
    }
    void rebuild(int i) { for (int r = 0; r < SC_LOTS; r++) for (int c = 0; c < SC_LOTS; c++) if (scGirl(SC_PLAN[r][c]) == i) art->city.put(ScCity::draw(r, c, t), r, c); }
    void sell(int i) { if (!t.has_(i)) return; t.sell(i); status = SC_STUFF[i].said; sCoin(2); for (int r = 0; r < SC_LOTS; r++) for (int c = 0; c < SC_LOTS; c++) if (SC_PLAN[r][c] == '@') art->city.put(ScCity::draw(r, c, t), r, c); save(); }
    void sleep() {
        const bool gone = t.left != 0; t.sleep(); clock = 0; lift = -1; if (gone) art->city.make(t); news.reset(new ScPage(t.paper, GS.nick, ScArt::faces().data(), &art->city)); newsT = 0; sheet = PAPER; sSheet();
        if (t.rentDay()) status = "The rent is due tomorrow."; else status = t.day % SC_WEEK == 0 ? "The rent has been paid: $280." : "Your pay has arrived: $160."; save();
    }
    void query(char c, int lot) {
        const int i = scGirl(c); if (i >= 0) { if (t.left) note("An empty lot", "It is still warm."); else openGive(i); return; }
        for (auto& q : SC_QUERY) if (q[0][0] == c) {
            const auto v = split(q[1], '|'); str s = v[1 + hash2(lot, t.day, 3) % (v.size() - 1)];
            if (c == '@') s = t.homeless() ? "What is still in here: " + num(SC_THINGS - t.homeless()) + " of " + num(SC_THINGS) + " things. " + SC_STUFF[g.i(SC_THINGS)].said : s;
            static const char* const LAND[] = { "low", "her", "high", "gone" }, *const MOOD[] = { "refreshing", "watching", "unpaid", "lying down" };
            note(v[0], s + "\n\nLand value: " + LAND[hash2(lot, 1, 1) % 4] + "\nMood: " + MOOD[hash2(lot, 2, 1) % 4] + "\nBuilt: yes"); return;
        }
    }

    // ---- time
    void tick(float dt) {
        life += dt; thanksT += dt; newsT += dt; const float cd = std::min(dt, .05f);
        for (auto& c : cars) { c.at += c.speed * cd; if (c.at > 31) { c.at = 31; c.speed = -c.speed; } if (c.at < 0) { c.at = 0; c.speed = -c.speed; } }
        for (size_t i = 0; i < hearts.size();) { Heart& q = hearts[i]; q.t += dt; if (q.t > 0) { q.x += (q.vx + 14 * sinf(life * 5 + i)) * dt; q.y += q.vy * dt; } if (q.t > 2.4f) { hearts[i] = hearts.back(); hearts.pop_back(); } else i++; }
        if (page != CITY || sheet != NONE) return;
        if (lift >= 0) { lift += dt; const int k = (int)(lift / .7f); if (k < SC_GIRLS && (int)((lift - dt) / .7f) != k) sfx(60, 240, 2.2f, .20f, WV_NOISE); if (lift > 13) { lift = -1; status = "It is quiet. One can hear people."; helperEvent("simp", "left"); } return; }
        const float was = clock; clock += dt / dayLength(speed); if ((int)(was * 3) != (int)(clock * 3) && clock < 1) status = SC_NEWS[g.i(sizeof SC_NEWS / sizeof *SC_NEWS)];
        if (clock >= 1) sleep();
    }

    // ---- small things that are painted often
    bool btn(int x, int y, int bw, int bh, const str& s, bool on = true, bool held = false) { const bool r = button(x, y, bw, bh, s, on, held); if (r) sClick(); return r; }
    void copy(const std::vector<u32>& s, int n, int x, int y) const { for (int j = 0; j < n; j++) for (int i = 0; i < n; i++) dot1(x + i, y + j, s[(size_t)j * n + i]); }
    static void liveSign(int x, int y, bool on, bool blink) {   // 23 x 9
        static const char* const L[] = { "X...X.X.X.XXX", "X...X.X.X.X..", "X...X.X.X.XX.", "X...X.X.X.X..", "XXX.X..X..XXX" }; fillB(x, y, 23, 9, on ? 0xD01020 : 0x686870); lineB(x, y, 23, 9, on ? 0xFF8080 : 0x909098); if (!on || blink) { disc(x + 4.f, y + 4.f, 1.6f, 1.6f, on ? 0xFFFFFF : 0xA0A0A0); } for (int j = 0; j < 5; j++) for (int i = 0; i < 13; i++) if (L[j][i] == 'X') dot1(x + 8 + i, y + 2 + j, on ? 0xFFFFFF : 0xC0C0C0);
    }
    static void heart(int x, int y, u32 c) { static const char* const H[] = { ".XX.XX.", "XWXXXXX", "XXXXXXX", ".XXXXX.", "..XXX..", "...X..." }; for (int j = 0; j < 6; j++) for (int i = 0; i < 7; i++) if (H[j][i] != '.') dot1(x + i, y + j, H[j][i] == 'W' ? 0xFFFFFF : c); }

    // ---- the city
    void cityDot(int x, int y, float z, u32 c) const { if (x < 0 || y < 0 || x >= ScCity::W || y >= ScCity::H || art->city.near_[(size_t)y * ScCity::W + x] > z) return; dot1(BOX + x - (int)camX, y - (int)camY, c); }
    void lively() const {
        for (auto& c : cars) {
            const float side = SC_EDGE + c.road * 5 + .5f + (c.speed > 0 ? .17f : -.17f) * (c.alongX ? 1 : -1), a = SC_EDGE + c.at; const float X = c.alongX ? a : side, Y = c.alongX ? side : a; const PV p = ScCity::spot(X, Y); const int s = c.alongX ? 1 : -1;
            for (int i = -4; i <= 4; i++) { const int y = (int)floorf(p.y + s * i * .5f); for (int k = 0; k < 4; k++) cityDot((int)p.x + i, y - k, X + Y, k == 0 ? (abs(i) == 3 ? 0x101010 : 0x303038) : k == 3 ? mixu(c.color, 0xFFFFFF, .4f) : c.color); if (abs(i) < 3) for (int k = 4; k < 6; k++) cityDot((int)p.x + i, y - k, X + Y, k == 5 ? mixu(c.color, 0xFFFFFF, .5f) : 0x284058); }
        }
        for (int r = 0; r < SC_LOTS; r++) for (int c = 0; c < SC_LOTS; c++) if (SC_PLAN[r][c] == 'P' || SC_PLAN[r][c] == 'i') {   // smoke
            const bool big = SC_PLAN[r][c] == 'P'; for (int k = 0; k < (big ? 3 : 1); k++) { const PV p = ScCity::spot(scLotAt(c) + (big ? .35f + k * .42f : 1.65f), scLotAt(r) + (big ? .3f : .5f), big ? 76.f : 46.f); for (int q = 0; q < 6; q++) { const float a = fmodf(life * .35f + q / 6.f + k * .13f + c * .3f, 1), rr = 2.5f + a * 8, x = BOX + p.x - (int)camX + a * 26 + 2 * sinf(a * 9 + k), y = p.y - (int)camY - a * 38; for (int j = (int)-rr; j <= rr; j++) for (int i = (int)-rr; i <= rr; i++) if (i * i + j * j < rr * rr && shadeOf(.9f - a * .85f, { 0u, 1u }, (int)x + i, (int)y + j)) dot1((int)x + i, (int)y + j, i + j < -rr * .5f ? 0xD0C8C8 : 0x989098); } }
        }
        if (lift >= 0) for (int i = 0; i < SC_GIRLS; i++) towerUp(i);
        {   // something is always floating over the city
            const float x = fmodf(life * 13, ScCity::W + 200.f) - 100, y = 210 + 90 * sinf(life * .05f); const int X = BOX + (int)x - (int)camX, Y = (int)y - (int)camY; for (int j = -4; j <= 4; j++) for (int i = -26; i <= 26; i++) if (i * i / 676.f + j * j / 16.f < 1 && ((i + j) & 1)) dot1(X + i + 30, Y + 130 + j, 0x282830);
            area({ { X - 26.f, (float)Y }, { X - 42.f, Y - 11.f }, { X - 38.f, (float)Y }, { X - 42.f, Y + 11.f } }, 0x982038); oval((float)X, (float)Y, 34, 13, [](float u, float v, int i, int j) { return shadeOf(ballLight(u, v) * 1.05f, { 0x581028, 0xD83860, 0xFFB0C0 }, i, j); }); fillB(X - 9, Y + 12, 18, 5, 0x404048); fillB(X - 7, Y + 13, 14, 2, 0xA0E0FF); const str s = "FOLLOW"; ut(X - textW(UIB(), s) / 2, Y - 6, s, 0xFFFFFF, true);
        }
    }
    void towerUp(int i) const {
        const float a = lift - i * .7f; int row = 0, col = 0; for (int r = 0; r < SC_LOTS; r++) for (int c = 0; c < SC_LOTS; c++) if (scGirl(SC_PLAN[r][c]) == i) { row = r; col = c; } const float z = a < 0 ? 0 : a * a * 46; if (z > 900) return;
        static std::map<int, ScSprite> had; auto it = had.find(i); if (it == had.end()) { ScSprite s; { ScPaint b(s.p, SB_W, SB_H); scHome(SC_STAGES - 1, i); } it = had.emplace(i, s).first; }
        const PV p = ScCity::spot((float)scLotAt(col), (float)scLotAt(row)); const int X = BOX + (int)p.x - (int)camX - SB_OX, Y = (int)p.y - (int)camY - SB_OY - (int)z;
        if (a > 0) for (int k = 0; k < 46; k++) { const float q = k / 46.f, r = (1 - q) * 15 + 2 * sinf(k * 1.7f + life * 40); for (int e = (int)-r; e <= r; e++) if (shadeOf(1.15f - q, { 0u, 1u }, X + e, k)) dot1(X + SB_OX + e, Y + SB_OY + 26 + k, fabsf((float)e) < r * .4f ? 0xFFFFE0 : q < .5f ? 0xFFC040 : 0xE05020); }
        for (int y = 0; y < SB_H; y++) for (int x = 0; x < SB_W; x++) { const u32 c = it->second.p[(size_t)y * SB_W + x]; if (c != INO && !(y > SB_OY + 8 && c == 0x9890A0)) dot1(X + x, Y + y, c); }
    }
    void signs() {                                           // who is live, over the roofs
        hover = -1; for (int r = 0; r < SC_LOTS; r++) for (int c = 0; c < SC_LOTS; c++) {
            const char k = SC_PLAN[r][c]; const int i = scGirl(k); if ((i < 0 && k != '@' && k != 'G') || (i >= 0 && t.left)) continue; static const int TOP[] = { 24, 40, 42, 76, 178 }; const PV p = ScCity::spot(scLotAt(c) + 1.f, scLotAt(r) + 1.f, i >= 0 ? TOP[t.stage(i)] + 6.f : k == 'G' ? 66 : 64); const int X = BOX + (int)p.x - (int)camX, Y = (int)p.y - (int)camY - 9; const str n = i >= 0 ? SC_CAST[i].name : k == 'G' ? "Gary" : "You"; const int nw = textW(UI(), n) + 6;
            if (i >= 0) liveSign(X - 11, Y, live(i), fmodf(life, 1) < .6f); if (i < 0 || hot({ X - 14, Y - 4, 28, 60 })) { const int y = i < 0 ? Y - 4 : Y - 15; fillB(X - nw / 2, y, nw, 13, i < 0 ? 0xFFFFE1 : 0xFFFFFF); lineB(X - nw / 2, y, nw, 13, 0); ut(X - nw / 2 + 3, y, n); } if (i >= 0 && hot({ X - 12, Y - 1, 25, 12 })) hover = i; }
    }
    void map(bool act, float dt) {
        const Box v = view(); ClipTo k(v); const int X = (int)camX, Y = (int)camY; for (int y = 0; y < v.h; y++) std::copy_n(&art->city.px[(size_t)(y + Y) * ScCity::W + X], v.w, SF->p + (size_t)(v.y + y) * SF->w + v.x);
        lively(); signs(); if (!act || sheet != NONE || lift >= 0) { drag = false; return; }
        float mx = 0, my = 0; auto held = [](int a, int b) { return HELD[a] || HELD[b]; }; if (held(VK_LEFT, 'A')) mx--; if (held(VK_RIGHT, 'D')) mx++; if (held(VK_UP, 'W')) my--; if (held(VK_DOWN, 'S')) my++; if (mx || my) { camX += mx * 380 * dt; camY += my * 300 * dt; hold(); }
        if (hot(v) && IN_.press) { drag = true; moved = false; dx = IN_.mx; dy = IN_.my; }
        if (drag && IN_.mx >= 0) { if (abs(IN_.mx - dx) + abs(IN_.my - dy) > 4) moved = true; if (moved) { camX -= IN_.mx - dx; camY -= IN_.my - dy; dx = IN_.mx; dy = IN_.my; hold(); g_cursor = CU_HAND; } }
        if (hover >= 0 && !drag) g_cursor = CU_HAND;
        if (drag && !IN_.down) { drag = false; if (!moved && hot(v)) { if (hover >= 0) { openGive(hover); return; } const int a = IN_.mx - BOX + X, b = IN_.my + Y; const short id = a >= 0 && b >= 0 && a < ScCity::W && b < ScCity::H ? art->city.lot[(size_t)b * ScCity::W + a] : (short)-1; if (id >= 0) query(SC_PLAN[id / 100][id % 100], id); else { float x, y; const bool in = ScCity::tileAt((float)a, (float)b, x, y); query(in ? scTile((int)x, (int)y) : '*', in ? (int)x * 50 + (int)y : 0); } } }
    }
    void toolbox(bool act) {                                 // everything one could do if there was something left to do
        static const char* const IC[][10] = {
            { "............", "....YYYY....", "....YSSY....", "..YYYYYYY.D.", ".YYYYYYYYDD.", ".OOOOOOOODD.", "KKKKKKKKK.DD", "KSKSKSKSK.DD", "KKKKKKKKK...", "............" }, { "....GG......", "...GGEE.....", "..GGGEEE....", "..GEEEEE....", "...EEEE.....", "....MM..EE..", "....MM.GEEE.", "....MM..EE..", "....MM..M...", "............" }, { "............", "....RRRR....", "...RWRRRM...", "...RWRRRM...", "...RRRRRM...", "..DDDDDDDD..", "..DSSSSSSK..", "..DKKKKKKK..", "............", "............" },
            { "......YY....", ".....YYO....", "....YYO.....", "...YYYYYY...", "......YO....", ".....YO.....", "....YO......", "...YO.......", "...O........", "............" }, { ".....BB.....", ".....BB.....", "....BBBB....", "...BBBBBB...", "...BCBBBN...", "..BCBBBBNN..", "..BCBBBBNN..", "...BBBBNN...", "....NNNN....", "............" }, { "..YYYYYYYY..", "..YWYYYYOY..", "...YYYYOO...", "....YYOO....", ".....YO.....", ".....YO.....", "....MMMM....", "...MMMMMM...", "............", "............" },
            { "............", "KDDDDDDDDDDK", "KDDDDDDDDDDK", "KDDDDDDDDDDK", "KYYDDYYDDYYK", "KDDDDDDDDDDK", "KDDDDDDDDDDK", "KDDDDDDDDDDK", "............", "............" }, { ".D.D.D.D.D..", "SSSSSSSSSSSS", ".M.M.M.M.M..", ".M.M.M.M.M..", ".M.M.M.M.M..", "SSSSSSSSSSSS", ".D.D.D.D.D..", "............", "............", "............" }, { ".....W......", ".....WS.....", "W....WS.....", "WS..WWWSSS..", ".WWWWWWWWWW.", "WS..WWWSSS..", "W....WS.....", ".....WS.....", ".....W......", "............" },
            { ".....RR.....", "....RRRR....", "...RRRRRR...", "..RRRRRRRR..", ".RRRRRRRRRR.", "...WWWWWW...", "...WBWMMW...", "...WWWMMW...", "............", "............" }, { "..BBBBBBBB..", "..BCCBCCBB..", "..BBBBBBBB..", "..BCCBCCBB..", "..BBBBBBBB..", "..BCCBCCBB..", "..BBBKKBBB..", "............", "............", "............" }, { ".S..........", ".SS.S.......", ".DD.S.......", ".DD.DD......", ".DDODDODDO..", ".DOODOODOO..", ".OOOOOOOOO..", ".OYOOYOOYO..", ".OOOOOOOOO..", "............" },
            { ".....KK.....", "...KKKKKK...", ".KKKKKKKKKK.", "...KKKKKKO..", "...KKKKKKO..", "....KKKK.O..", ".........Y..", "............", "............", "............" }, { "....RRR.....", "....RRR.....", ".RRRRRRRRR..", ".RRRRRRRRR..", ".RRRRRRRRR..", "....RRR.....", "....RRR.....", "............", "............", "............" }, { "..WWWWWWWW..", "..WKKWKKKW..", "..WWWWWWWW..", "..WKKKKWKW..", "..WWWWWWWW..", ".....DD.....", ".....DD.....", ".....DD.....", "............", "............" },
        };
        bevel(0, 0, BOX, SC_H - FOOT, false); const bool can = act && sheet == NONE; if (!can) IN_.press = false; int now_ = -1;
        for (int i = 0; i < 15; i++) { const int x = 4 + i % 3 * 22, y = 4 + i / 3 * 20; const Box b = { x, y, 22, 20 }; bevel(x, y, 22, 20, tool == i); for (int r = 0; r < 10; r++) for (int c = 0; c < 12; c++) if (IC[i][r][c] != '.') dot1(x + 5 + c, y + 5 + r, Pen98::code(IC[i][r][c])); if (hot(b)) { if (over != i) status = SC_TOOLS[i].name; now_ = i; if (IN_.press) { tool = i; status = SC_TOOLS[i].says; sfx(180, 140, .09f, .12f, WV_SQR); } } }
        over = now_;
        if (tool >= 0 && !IN_.down) tool = -1;
        int y = 108; { const Box b = { 4, y, BOX - 8, 46 }; const bool o = hot(b); bevel(b.x, b.y, b.w, b.h, o && IN_.down, 0xF0B8C8); const int k = fmodf(life, 1.f) < .12f || (fmodf(life, 1.f) > .24f && fmodf(life, 1.f) < .36f) ? 4 : 3; for (int j = -22; j < 22; j++) for (int i = -22; i < 22; i++) { const float u = i / (k * 3.4f), v = -j / (k * 3.4f), q = u * u + v * v - 1; if (q * q * q - u * u * v * v * v < 0) dot1(BOX / 2 + i, y + 17 + j, u + v * -1 < -.75f ? 0xFF9090 : u - v > .8f ? 0x980818 : 0xE01828); } ut(BOX / 2 - textW(UIB(), "DONATE") / 2, y + 32, "DONATE", U_INK, true); if (o) { status = "The only thing that still works."; g_cursor = CU_HAND; } if (o && IN_.press) openGive(who); }
        y += 50; if (btn(4, y, BOX - 8, 20, "Sell things")) { sheet = SELL; sSheet(); } y += 22; if (btn(4, y, BOX - 8, 20, "Accounts")) { sheet = BOOKS; sSheet(); } y += 22; if (btn(4, y, BOX - 8, 20, "Newspaper", news != nullptr)) { sheet = PAPER; sSheet(); } y += 22; if (btn(4, y, BOX - 8, 20, "Go to bed") && lift < 0) sleep(); y += 26;
        ut(6, y, "Speed"); y += 13; static const char* const S[] = { "Turtle", "Hamster", "Simp" }; for (int i = 0; i < 3; i++) if (btn(4, y + i * 18, BOX - 8, 18, S[i], true, speed == i)) speed = i; y += 60;
        ut(6, y, "Today"); sink(4, y + 14, BOX - 8, 10); fillB(5, y + 15, (int)((BOX - 10) * sat(clock)), 8, 0x3868C8);
    }
    void footer() const {
        const int y = SC_H - FOOT; bevel(0, y, SC_W, FOOT, false); const str a = scDollars(t.money); sink(3, y + 3, 78, 14); ut(78 - textW(UIB(), a), y + 4, a, t.money < 20 ? 0xC00000 : 0x006000, true); sink(84, y + 3, 78, 14); ut(88, y + 4, scDate(t.day)); sink(165, y + 3, SC_W - 168, 14); ut(170, y + 4, fitText(UI(), status, SC_W - 182));
    }

    // ---- the sheets that lie over the city
    static Box frame(int sw, int sh, const str& s) { const Box b = { (SC_W - sw) / 2, (SC_H - sh) / 2, sw, sh }; for (int j = 0; j < sh; j++) for (int i = 0; i < sw; i++) if ((i >= sw - 6 || j >= sh - 6) && ((i + j) & 1)) dot1(b.x + i + 6, b.y + j + 6, 0); bevel(b.x, b.y, sw, sh, false); fillB(b.x + 4, b.y + 4, sw - 8, 16, 0x000080); ut(b.x + sw / 2 - textW(UIB(), s) / 2, b.y + 6, s, 0xFFFFFF, true); return b; }
    void giveSheet() {
        frame(616, 384, "Donations"); const int X = 16; const ScStreamer& s = SC_CAST[who]; const auto& F = ScArt::faces();
        for (int i = 0; i < SC_GIRLS; i++) { const int x = X + i * 50, y = 32; const Box b = { x - 1, y - 1, SC_THUMB + 2, SC_THUMB + 14 }; fillB(x - 2, y - 2, SC_THUMB + 4, SC_THUMB + 4, i == who ? 0xF8D030 : 0x606060); copy(F[i].small_, SC_THUMB, x, y); liveSign(x + 11, y + SC_THUMB + 4, live(i), fmodf(life, 1) < .6f); if (hot(b)) { g_cursor = CU_HAND; if (IN_.press) { who = i; thanks.clear(); hearts.clear(); sClick(); } } }
        const int py = 100, hop = thanksT < .5f ? (int)(5 * fabsf(sinf(thanksT * 25)) * (1 - thanksT * 2)) : 0; fillB(X, py, SC_FACE + 8, SC_FACE + 8, 0x181410); lineB(X, py, SC_FACE + 8, SC_FACE + 8, 0xE8C060); lineB(X + 1, py + 1, SC_FACE + 6, SC_FACE + 6, 0x906820); lineB(X + 2, py + 2, SC_FACE + 4, SC_FACE + 4, 0x503808); { ClipTo k({ X + 4, py + 4, SC_FACE, SC_FACE }); copy(F[who].big, SC_FACE, X + 4, py + 4 - hop); static const u32 C[] = { 0xF02848, 0xFF80A0, 0xF8D030 }; for (auto& q : hearts) if (q.t > 0) heart((int)q.x, (int)q.y, C[q.kind]); }
        int x = X + 182, y = 96; Face& big = face(TF_UI, 24, true); text(big, x, y, s.name, U_INK); liveSign(x + textW(big, s.name) + 8, y + 8, live(who), fmodf(life, 1) < .6f); y += 30;
        auto row = [&](const char* a, const str& b) { ut(x, y, a, 0x606060); ut(x + 62, y, b); y += 15; }; row("Age", num(s.age)); row("Does", s.does); row("Wants", s.wants); row("Lives in", t.left ? "space" : SC_HOME[t.stage(who)]); y += 4;
        const int st = t.stage(who), miss = t.missing(who); sink(x, y, 404, 16); fillB(x + 1, y + 1, 402, 14, 0xFFFFFF); const float f = miss ? (float)(t.given[who] - SC_STEP[st]) / (SC_STEP[st + 1] - SC_STEP[st]) : 1; for (int i = 0; i < (int)(402 * f); i += 8) fillB(x + 1 + i, y + 2, 6, 12, 0xE03060); { const str q = miss ? scDollars(miss) + " more and she lives in " + SC_HOME[st + 1] : "She has everything. She needs more."; const int tw = textW(UI(), q); fillB(x + 202 - tw / 2 - 3, y + 2, tw + 6, 12, 0xFFFFFF); ut(x + 202 - tw / 2, y + 2, q); } y += 24;
        ut(x, y, "Top donors", U_INK, true); y += 15; const int mine = t.given[who]; ut(x, y, "1. Gary"); ut(x + 90, y, scDollars(mine + 1)); y += 13; ut(x, y, "2. You"); ut(x + 90, y, scDollars(mine)); if (thanksT < 3 && mine) ut(x + 170, y - 13, "Gary has given one dollar more.", 0xC00000); y += 18;
        // what she says
        const Box b = { X + 182, y, 404, 40 }; fillB(b.x, b.y, b.w, b.h, 0xFFFFFF); lineB(b.x, b.y, b.w, b.h, 0); area({ { b.x - 9.f, b.y + 18.f }, { b.x + 1.f, b.y + 11.f }, { b.x + 1.f, b.y + 25.f } }, 0xFFFFFF); path({ { b.x + 0.f, b.y + 11.f }, { b.x - 9.f, b.y + 18.f }, { b.x + 0.f, b.y + 25.f } }, 0); const auto l = wrapText(UI(), thanks.empty() ? (live(who) ? "..." : "(She is not there right now.)") : thanks, b.w - 16); int q = b.y + 20 - (int)l.size() * 7; for (auto& i : l) { ut(b.x + 8, q, i, thanks.empty() ? 0x808080 : 0x000000); q += 14; }
        y = 306; ut(X, y + 6, "You have"); text(big, X + 60, y, scDollars(t.money), t.money < 20 ? 0xC00000 : 0x006000); static const int A[] = { 5, 20, 100, 500 }; for (int i = 0; i < 4; i++) if (btn(x + i * 74, y, 70, 26, "$" + num(A[i]), t.money >= A[i] && !t.left)) give(A[i]); if (btn(x + 4 * 74, y, 108, 26, "All of it", t.money > 0 && !t.left)) give(t.money);
        groove(X - 4, 341, 608); ut(X, 358, "Her platform keeps half. Gary keeps count."); if (btn(SC_W - 16 - 90, 352, 90, 24, "Done")) { sheet = NONE; hearts.clear(); if (lift >= 0) look(18, 18); }
    }
    void sellSheet() {
        const Box b = frame(470, 262, "Things you still have"); for (int i = 0; i < SC_THINGS; i++) { const int x = b.x + 12 + i / 7 * 228, y = b.y + 28 + i % 7 * 26; const bool there = t.has_(i); ut(x, y + 5, SC_STUFF[i].name, there ? U_INK : U_LO); if (!there) fillB(x, y + 11, textW(UI(), SC_STUFF[i].name), 1, U_LO); if (btn(x + 168, y, 48, 22, there ? "$" + num(SC_STUFF[i].price) : "gone", there)) sell(i); }
        groove(b.x + 8, b.y + 216, b.w - 16); ut(b.x + 12, b.y + 232, fitText(UI(), t.homeless() ? status : str("The pawn shop is open. It is always open."), 330)); if (btn(b.x + b.w - 102, b.y + 226, 90, 24, "Done")) sheet = NONE;
    }
    void bookSheet() {                                       // as in the annual budget of a real city
        const Box b = frame(560, 330, "Annual budget, " + scDate(t.day)); const int C[] = { b.x + 12, b.x + 170, b.x + 256, b.x + 342 }; static const char* const H[] = { "Paid to", "You", "Gary", "For" }; for (int i = 0; i < 4; i++) ut(C[i], b.y + 26, H[i], U_INK, true); groove(b.x + 8, b.y + 40, b.w - 16); int y = b.y + 45; auto right = [](int x, int yy, const str& s, u32 c) { ut(x - textW(UI(), s), yy, s, c); };
        for (int i = 0; i < SC_GIRLS; i++, y += 15) { if (i & 1) fillB(b.x + 8, y - 1, b.w - 16, 15, 0xCCCCCC); ut(C[0], y, SC_CAST[i].name); right(C[1] + 50, y, scDollars(t.given[i]), 0x0000A0); right(C[2] + 50, y, scDollars(t.given[i] + 1), 0xC00000); ut(C[3], y, t.left ? "a seat in space" : SC_HOME[t.stage(i)]); }
        groove(b.x + 8, y + 2, b.w - 16); y += 8; ut(C[0], y, "Work, per day"); right(C[1] + 50, y, "$160", 0x006000); ut(C[2], y, "Rent, every 7 days"); right(b.x + b.w - 100, y, "$280", 0xC00000); y += 15; ut(C[0], y, "Food"); right(C[1] + 50, y, "$0", 0); ut(C[2], y, "Friends"); right(b.x + b.w - 100, y, "$0", 0); y += 15; ut(C[0], y, "Given in all your life"); right(C[1] + 50, y, scDollars(t.all), 0xC00000); ut(C[2], y, "Received"); right(b.x + b.w - 100, y, "1 duck", 0); if (btn(b.x + b.w - 90, b.y + b.h - 34, 78, 24, "Done")) sheet = NONE;
    }
    void noteSheet() { const auto l = wrapText(UI(), noteText, 310); const Box b = frame(400, 86 + (int)l.size() * 15, noteHead); drawIco(noteIcon, b.x + 16, b.y + 30, 1); int y = b.y + 32; for (auto& s : l) { ut(b.x + 66, y, s); y += 15; } if (btn(b.x + b.w / 2 - 40, b.y + b.h - 34, 80, 24, "OK")) sheet = NONE; }

    // ---- the screen
    void bulbs() const {                                     // around the billboard: yellow, red, and one that is out
        int n = 0; for (auto& b : ScArt::title().bulbs) { const int k = (n++ + (int)(life * 6)) % 3; static const u32 C[] = { 0xF8D820, 0xE81830, 0x501810 }, LOW[] = { 0xB06808, 0x700818, 0x200808 }; disc(b.x, b.y + .5f, b.r + .8f, b.r + .8f, 0x100408); disc(b.x, b.y, b.r, b.r, LOW[k]); disc(b.x - .5f, b.y - .6f, b.r * .74f, b.r * .74f, C[k]); dot1((int)(b.x - b.r * .35f), (int)(b.y - b.r * .45f), k == 2 ? 0xB09088 : 0xFFFFFF); if (k < 2) dot1((int)(b.x - b.r * .35f) + 1, (int)(b.y - b.r * .45f), 0xFFFFFF); }
    }
    void paint(bool act, float dt) {
        if (page == LOAD) { fillB(0, 0, SC_W, SC_H, 0x000018); const str a = "Reticulating streamers"; ut((SC_W - textW(UI(), a)) / 2, 180, a, 0xC0C8F0); sink(216, 200, 200, 14); fillB(217, 201, 198 * art->done / ScArt::ALL, 12, 0xE03060); return; }
        if (page == TITLE) { px = ScArt::title().px; bulbs(); auto say = [](int x, int y, const str& a, u32 c) { for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) ut(x + i, y + j, a, 0, true); ut(x, y, a, c, true); }; say(238, SC_H - 17, "(C)1997 MAXED OUT", 0xC0C0D0); if (fmodf(life, 1.2f) < .8f) { const str a = "Press any key"; say(SC_W - 8 - textW(UIB(), a), SC_H - 17, a, 0xFFFFFF); } return; }
        const Inp real = IN_; if (sheet != NONE || !act) IN_.press = false; map(act, dt); toolbox(act); if (sheet == NONE) footer(); IN_ = real; if (!act) IN_.press = false;
        if (sheet == GIVE) giveSheet(); else if (sheet == SELL) sellSheet(); else if (sheet == BOOKS) bookSheet(); else if (sheet == NOTE) noteSheet();
        if (sheet == PAPER && news) { const float k = sat(newsT / .22f); if (k >= 1) px = news->px; else { const int nw = (int)(SC_W * k), nh = (int)(SC_H * k); for (int y = 0; y < nh; y++) for (int x = 0; x < nw; x++) dot1((SC_W - nw) / 2 + x, (SC_H - nh) / 2 + y, news->px[(size_t)(y * SC_H / nh) * SC_W + x * SC_W / nw]); } }
        if (sheet != NONE && sheet != PAPER && sheet != GIVE) footer();
    }
    void keys() {
        bool any_ = IN_.press && hot({ 0, 0, SC_W, SC_H }); for (int k : IN_.keys) any_ |= k != VK_CONTROL && k != VK_MENU && k != VK_SHIFT; if (page == TITLE) { if (any_ && life > .4f) { page = CITY; IN_.press = false; IN_.keys.clear(); sClick(); if (!t.day && !t.all) note("Welcome to SimpCity","The city is finished. There is nothing to build, nothing to zone and nothing to fix.\n\nTwelve people in it have a camera. You can give them money.", "simp"); } return; }
        if (page != CITY) return;
        if (sheet == PAPER) { if (any_ && newsT > .4f) { sheet = NONE; IN_.press = false; IN_.keys.clear(); sSheet(); } return; }
        if (sheet != NONE) { if (keyHit(VK_ESCAPE) || (sheet == NOTE && keyHit(VK_RETURN))) { sheet = NONE; if (lift >= 0) look(18, 18); } else if (sheet == GIVE) { if (keyHit(VK_LEFT)) { who = (who + SC_GIRLS - 1) % SC_GIRLS; thanks.clear(); } if (keyHit(VK_RIGHT)) { who = (who + 1) % SC_GIRLS; thanks.clear(); } } }
    }
    void run(Box c, bool act) override {
        const float dt = std::min(g_dt, .1f); int nx; at_ = { c.x, c.y + 20, SC_W, SC_H }; auto me = [] { return findW<SimpWin>(); }; if (page == LOAD && art->ok) { page = TITLE; life = 0; } const bool play = page == CITY;
        if (barWord(c.x + 2, c.y + 1, "Game", nx)) openMenu(c.x + 2, c.y + 19, { { "New city (it is the same one)", play ? std::function<void()>([me] { if (auto* m = me()) m->restart(); }) : nullptr }, { "Donate", play ? std::function<void()>([me] { if (auto* m = me()) m->openGive(m->who); }) : nullptr }, { "-" }, { "Close", [me] { if (auto* m = me()) m->dead = true; } } });
        helpWord(nx, c.y + 1, "simp", "SimpCity 2027", "The city is already built. You give money to streamers, that is the whole game.\n\nClick a LIVE sign on the map, or the heart on the left. Drag the map or use the arrow keys to look around. A click on a house tells you about it.\n\nYou get $160 every day and the rent is $280 every seven days. When you run out you can sell your things.\n\nHer home gets better. There is a newspaper every morning, and it has seen you.", nx);
        title = play ? scDate(t.day) + " <SimpCity 2027> " + scDollars(t.money) : "SimpCity 2027";
        const Inp real = IN_; const bool in = hot(at_) && real.mx >= 0; IN_.mx = in ? real.mx - at_.x : -1; IN_.my = in ? real.my - at_.y : -1; if (!in || !act) IN_.press = false;
        { ScPaint b(px, SC_W, SC_H); if (act) { keys(); tick(dt); } paint(act, dt); } const bool eaten = real.keys.size() != IN_.keys.size(); const auto left_ = IN_.keys; IN_ = real; if (eaten) IN_.keys = left_;
        const Box q = meet(at_, SF->c); for (int y = q.y; y < q.y + q.h; y++) std::copy_n(&px[(size_t)(y - at_.y) * SC_W + q.x - at_.x], q.w, SF->p + (size_t)y * SF->w + q.x);
        if (!act) ditherB(at_.x, at_.y, SC_W, SC_H, 0);
    }
};
