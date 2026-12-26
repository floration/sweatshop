// leaders.h - World Leaders: two heads of state on two roofs throw exploding poop at each other. The window, the pictures and the
// sounds of it. A game for DOS: 640 x 400, a handful of colors, 80 x 25 letters, and everything moves 24 times a second.
// The rules, and how the other one aims and types, are in leaders_play.h.
#pragma once
#include "leaders_play.h"

// ------------------------------------------------------------------ the cast. Nobody you know
struct WlLeader { const char* name; u32 suit, tie, hair; std::vector<const char*> top; };   // top: hair, hats and beards, 14 wide, from 3 dots above the head
static const std::vector<WlLeader>& wlCast() {
    static const std::vector<WlLeader> v = {
        { "President Blunt", 0x000000, 0xAA0000, 0x555555, {
            "", "....HHHHHH....", "..HHHHHHHHHH..", ".HHHHHHHHHHHH.", ".HHHHHHH...HH.", ".HH.........H.", ".H..........H." } },
        { "Chancellor Wurm", 0x555555, 0x00AA00, 0xFFFFFF, {
            "", "", "", "", "", "", ".H..........H.", "HH..........HH", "HH..........HH", "HH..........HH", ".H..........H.", "...HHHHHHHH...", "..HH......HH.." } },
        { "Premier Bolzov", 0xAA0000, 0xFFFF55, 0x555555, {
            "...DDDDDDDD...", "..DDDDDDDDDD..", ".DDDDDTTDDDDD.", "HHHHHTTTTHHHHH", "HHHHHHTTHHHHHH", "HH..........HH", "HH..........HH", "HH..........HH", "HH..........HH", "HH..........HH", "HH..........HH", ".H..........H." } },
        { "Minister Plonk", 0xAA00AA, 0xFFFFFF, 0xFFFF55, {
            "", "....HHHHHH....", "..HHHHHHHHHH..", ".HHHHHHHHHHHH.", "HHHHHHHHHHHHHH", "HHHHH....HHHHH", "HHH........HHH", "HH..........HH", "HH..........HH", "HH..........HH", "HH..........HH", "HH..........HH", "HHH........HHH", ".HH........HH." } },
        { "General Smog", 0x00AA00, 0x000000, 0x000000, {
            "", "", "", "", "", "", "", ".HHHHHHHHHHHH.", "..HHHH..HHHH..", "...HH....HH..." } },
        { "King Bogumil", 0xAAAAAA, 0xAA00AA, 0xAA0000, {
            "..Y..Y..Y..Y..", "..YY.YYYY.YY..", "..YYYYYYYYYY..", ".HHHHHHHHHHHH.", ".HH........HH.", ".H..........H.", ".H..........H.", ".H..........H.", ".H..........H.", ".H..........H.", ".HH........HH.", ".HHHHHHHHHHHH.", ".HHHH....HHHH.", "..HHHHHHHHHH..", "...HHHHHHHH...", "....HHHHHH...." } },
        { "Senator Slick", 0xFFFFFF, 0x000000, 0x000000, {
            "...HHHHHHHH...", "..HHHHHHHHHHH.", ".HHHHHHHHHHHHH", ".HHHHHHHHHHHH.", ".HHH......HHH.", ".HH........HH.", ".H..........H.", ".H..........H.", ".H..........H." } },
        { "Baron von Pfand", 0x000000, 0xFFFF55, 0xFFFFFF, {
            "...DDDDDDDD...", "...DDDDDDDD...", "...TTTTTTTT...", ".DDDDDDDDDDDD.", "", "", ".H..........H.", ".H..........H.", ".H..........H.", ".H..........H.", ".HH........HH.", ".HHHHHHHHHHHH.", "..HH......HH.." } },
    };
    return v;
}
enum { WA_DOWN, WA_LEFT, WA_RIGHT, WA_BOTH };                // which arm is up, as we see it
// One leader, 36 x 40 dots. 0 is a dot one can see through
struct WlFigure {
    static const int W = 36, H = 40; u32 p[W * H] = {};
    void at(int x, int y, u32 c) { if (x >= 0 && y >= 0 && x < W && y < H) p[y * W + x] = c | 0xFF000000; }
    void rc(int x, int y, int w, int h, u32 c) { for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) at(x + i, y + j, c); }
    void rows(int x, int y, const std::vector<const char*>& r, const WlLeader& l) {
        const u32 fold = l.suit == 0x000000 || l.suit == 0x00AA00 ? 0x555555 : l.suit == 0xFFFFFF ? 0xAAAAAA : l.suit == 0xAAAAAA ? 0x555555 : 0x000000;
        for (size_t j = 0; j < r.size(); j++) for (int i = 0; r[j][i]; i++) {
            const char c = r[j][i]; if (c == '.') continue;
            at(x + i, y + (int)j, c == 'S' ? WL_LIGHT : c == 'N' ? 0xAA5500 : c == 'W' ? 0xFFFFFF : c == 'R' ? 0xAA0000 : c == 'Y' ? WL_YELLOW : c == 'G' ? l.suit : c == 'F' ? fold : c == 'T' ? l.tie : c == 'H' ? l.hair : c == 'D' ? 0x000000 : 0x000000);
        }
    }
    void arm(int side, bool up, const WlLeader& l) {         // side: -1 the left one, 1 the right one
        auto box = [&](int out, int y, int w, int h, u32 c) { rc(side < 0 ? 11 - out - w : 25 + out, y, w, h, c); };   // out: how far from the shoulder
        if (up) { box(0, 17, 3, 5, l.suit); box(2, 15, 4, 5, l.suit); box(4, 7, 4, 11, l.suit); box(4, 6, 4, 1, 0xFFFFFF); box(4, 2, 4, 4, WL_LIGHT); box(3, 3, 1, 2, WL_LIGHT); }
        else { box(0, 17, 3, 5, l.suit); box(1, 19, 4, 5, l.suit); box(2, 23, 3, 3, l.suit); box(0, 25, 4, 2, l.suit); box(-1, 25, 1, 2, 0xFFFFFF); box(-4, 24, 3, 3, WL_LIGHT); }   // fists on his hips
    }
    WlFigure(const WlLeader& l, int pose) {
        static const std::vector<const char*> HEAD = { "...SSSSSS...", "..SSSSSSSS..", ".SSSSSSSSSS.", ".SSSSSSSSSS.", "SSKKSSSSKKSS", "SSWKSSSSKWSS", "SSSSSSSSSSSS", ".SSSSNNSSSS.", ".SSSSNNSSSS.", ".SSSRRRRSSS.", "..SSSSSSSS..", "...SSSSSS..." };
        static const std::vector<const char*> SUIT = { "...GGWSSWGG...", ".GGGFWTTWFGGG.", "GGGGFWTTWFGGGG", "GGGGGFTTFGGGGG", "GGGGGFTTFGGGGG", "GGGGGFTTFGGGGG", ".GGGGFTTFGGGG.", ".GGGGGFFGGGGG.", ".GGGGGFYGGGGG.", ".GGGGGFGGGGGG.", ".GGGGGFYGGGGG.", ".GGGGGFGGGGGG." };
        static const std::vector<const char*> LEGS = { ".GGGGGFFGGGGG.", ".GGGGG..GGGGG.", ".GGGGG..GGGGG.", ".GGGGG..GGGGG.", ".GGGG....GGGG.", ".GGGG....GGGG.", ".GGGG....GGGG.", ".GGGG....GGGG.", ".DDDD....DDDD.", "DDDDD....DDDDD", "DDDDD....DDDDD" };
        rows(11, 17, SUIT, l); rows(11, 29, LEGS, l); arm(-1, pose == WA_LEFT || pose == WA_BOTH, l); arm(1, pose == WA_RIGHT || pose == WA_BOTH, l); rows(12, 5, HEAD, l); rows(11, 2, l.top, l);
    }
};

// ------------------------------------------------------------------ the window
struct LeadersWin : Win {
    enum Page { INTRO, STARS, GAME }; enum Phase { ASK, FLY, BOOM, FALL, WON }; static constexpr float TICK = 1 / 24.f;
    struct Drop { float x, y, vx, vy; int r, life; bool big; };
    std::vector<u32> px = std::vector<u32>((size_t)WL_W * WL_H), back = px; WlCity city; Rng g{ DR.next() };
    int row = 0;                                             // how many games were won one after the other before this one
    std::vector<u8> mess[2];                               // what a leader has on his suit
    Page page = INTRO; Phase phase = ASK; int cast[2] = { 0, 1 }, wins[2] = {}, turn = 0, thrown[2] = {}, field = 0, beat = 0, phaseT = 0, winner = -1;
    float acc = 0, pageT = 0; str num_[2]; bool shock = false, bigOne = false; Box at_ = {};
    WlShot shot_; int bx = 0, by = 0, radius = 0; std::vector<Drop> drops; WlAim aim; WlHand hand; WlAim::Try last = {}, now_ = {}; bool planned = false;
    struct Note { int n; float len; }; std::vector<Note> song; size_t songAt = 0; float songT = 0;

    LeadersWin() { title = "World Leaders"; icon = "leaders"; w = WL_W + 8; h = WL_H + 48; city.build(g); newPair(); }
    static Face& F() { return face(TF_DOS, 16); }
    const WlLeader& who(int s) const { return wlCast()[cast[s]]; }
    void newPair() { const int n = (int)wlCast().size(); cast[0] = g.i(n); cast[1] = (cast[0] + 1 + g.i(n - 1)) % n; wins[0] = wins[1] = 0; }
    void to(Page p) { page = p; pageT = 0; beat = 0; song.clear(); if (p == STARS) play({ { 60, 1 }, { 60, .5f }, { 64, .5f }, { 67, 1 }, { 67, 1 }, { 65, .5f }, { 64, .5f }, { 62, .5f }, { 65, .5f }, { 64, 2 }, { 55, 1 }, { 55, .5f }, { 59, .5f }, { 62, 1 }, { 65, 1 }, { 64, .5f }, { 62, .5f }, { 59, .5f }, { 55, .5f }, { 60, 2 } }); }
    void phaseTo(Phase p) { phase = p; phaseT = 0; }
    void round() {
        city.build(g); drops.clear(); for (auto& m : mess) m.assign(WlFigure::W * WlFigure::H, 0);
        thrown[0] = thrown[1] = 0; winner = -1; turn = 0; bigOne = false; to(GAME); ask(0);
    }
    void restart() { newPair(); to(STARS); }
    void ask(int s) { turn = s; field = 0; num_[0].clear(); num_[1].clear(); shock = false; aim = WlAim(); planned = false; phaseTo(ASK); }

    // ---- the little speaker
    static void beep(float a, float b, float secs, float vol = .10f) { sfx(a, b, secs, vol, WV_SQR); }
    void play(std::vector<Note> s) { song = std::move(s); songAt = 0; songT = 0; }
    void speaker() {
        if (songAt >= song.size()) return;
        songT -= TICK; if (songT > 0) return;
        const Note& n = song[songAt++]; songT += n.len * .25f; if (n.n && GS.music) beep(midiHz(n.n + 12), midiHz(n.n + 12), n.len * .21f, .08f);
    }

    // ---- a throw
    void type(char c) {
        str& s = num_[field];
        if (c >= '0' && c <= '9') { if (s.size() < 3) s += c; }
        else if (c == '\b') { if (!s.empty()) s.pop_back(); }
        else if (c == '\n') { if (s.empty()) { beep(200, 200, .08f); return; } if (field++) throwIt(); }
    }
    void throwIt() {
        field = 1; shot_ = WlShot(city, turn, atoi(num_[0].c_str()) % 360, atoi(num_[1].c_str())); thrown[turn]++; phaseTo(FLY); beep(300, 900, .22f);
        if (turn == 0 && thrown[0] == 1) { row = achieveHas(ACH_WL_THREE_WINS); achieveCount(ACH_WL_THREE_WINS, 0); }   // who leaves now has lost
    }
    void splash(int n, float power, bool big) {
        for (int i = 0; i < n; i++) {
            const float a = g.r(0, TAU), v = power * sqrtf(g.r(.05f, 1));
            drops.push_back({ (float)bx, (float)by, v * cosf(a), v * sinf(a) - power * .45f, big ? (g.ch(.12f) ? 4 + g.i(4) : g.i(4)) : g.i(3), big ? 5 + g.i(40) : 200, big });
        }
    }
    void explode(int end) {
        bigOne = end >= WL_MAN0; phaseTo(BOOM);
        if (bigOne) { const int s = end - WL_MAN0; winner = 1 - s; bx = city.man[s].x; by = city.man[s].y - WL_TALL / 2; city.man[s].there = false; }
        else { bx = (int)shot_.x; by = std::min((int)shot_.y, WL_STREET); }
        radius = 0; splash(bigOne ? 420 : 34, bigOne ? 17.f : 7.f, bigOne);
        sfx(bigOne ? 500.f : 700.f, 60, bigOne ? 1.1f : .32f, bigOne ? .34f : .22f, WV_NOISE); beep(bigOne ? 160.f : 220.f, 40, bigOne ? .9f : .25f, .14f);
        if (bigOne) for (int i = 0; i < 7; i++) sfx(g.r(300, 700), g.r(80, 200), .12f, .10f, WV_NOISE, .3f + i * g.r(.09f, .16f));   // it comes down again
    }
    void moveDrops() {
        for (size_t i = 0; i < drops.size();) {
            Drop& d = drops[i]; bool over = false;
            for (int k = 0; k < 4 && !over; k++) {
                d.x += d.vx / 4; d.y += d.vy / 4; const int x = (int)d.x, y = (int)d.y;
                for (int s = 0; s < 2 && !over; s++) if (city.man[s].there) over = dirty(s, x, y, d.r);
                if (!over && city.solid(x, y)) { city.blob(x, y, d.r, g, false); over = true; }
            }
            d.vy += .8f; over |= d.x < -9 || d.x > WL_W + 9 || d.y > WL_STREET;
            if (!over && --d.life <= 0) { if (d.big) city.blob((int)d.x, (int)d.y, d.r + 1, g, true); over = true; }   // on the glass of the screen
            if (over) { drops[i] = drops.back(); drops.pop_back(); } else i++;
        }
    }
    bool dirty(int s, int x, int y, int r) {                 // onto his suit, if there is suit
        const int u = x - city.man[s].x + WlFigure::W / 2, v = y - city.man[s].y + WlFigure::H; if (u < 0 || v < 0 || u >= WlFigure::W || v >= WlFigure::H) return false;
        const WlFigure f(who(s), WA_DOWN); if (!f.p[v * WlFigure::W + u]) return false;
        for (int j = -r; j <= r; j++) for (int i = -r; i <= r; i++) if (u + i >= 0 && v + j >= 0 && u + i < WlFigure::W && v + j < WlFigure::H && i * i + j * j <= r * r + 1) mess[s][(size_t)(v + j) * WlFigure::W + u + i] = 1;
        return true;
    }
    bool falling() {                                         // a leader without a roof goes down to the next one
        bool any_ = false;
        for (int s = 0; s < 2; s++) for (int k = 0; k < 4 && city.man[s].there && !city.stands(s); k++) { city.man[s].y++; any_ = true; }
        return any_;
    }
    void think() {
        aim.think(city, 5); if (!aim.done()) return;
        if (!planned) { planned = true; const WlAim::Try* was = thrown[1] ? &last : nullptr; now_ = aim.choose(thrown[1] + 1, was, g); hand.plan(now_, was, g); last = now_; }
        if (const char c = hand.tick(TICK)) type(c);
    }
    void tick() {                                            // 24 times a second
        beat++; phaseT++; speaker(); if (page != GAME) return;
        moveDrops();
        switch (phase) {
        case ASK: if (turn == 1) think(); break;
        case FLY: {
            int end = WL_FLIES; for (float t = 0; t < 5.2f * TICK && end == WL_FLIES; t += shot_.dt) end = shot_.step(city);
            if (hypotf(shot_.x - 320, shot_.y - 28) < 24) shock = true;
            if (end == WL_GONE) ask(1 - turn); else if (end != WL_FLIES) explode(end);
            break; }
        case BOOM: {
            const int most = bigOne ? WL_BIGHOLE : WL_HOLE, grow = bigOne ? 5 : 3; radius = std::min(most, phaseT * grow);
            if (radius == most && phaseT * grow - grow < most) city.blast(bx, by, most, g);
            if (phaseT > most / grow + (bigOne ? 34 : 9)) phaseTo(FALL);
            break; }
        case FALL:
            if (falling()) { if (phaseT % 3 == 1) beep(900.f - phaseT * 14, 860.f - phaseT * 14, .05f, .06f); break; }
            if (winner < 0) { ask(1 - turn); break; }
            wins[winner]++; (winner ? GS.wlLost : GS.wlWon)++; saveState(); helperEvent("leaders", winner ? "lost" : "won"); phaseTo(WON);
            if (!winner) { achieveCount(ACH_WL_THREE_WINS, row + 1); if (turn == 0 && thrown[0] == 1) achieve(ACH_WL_FIRST_THROW); }
            play({ { 67, .5f }, { 67, .5f }, { 67, .5f }, { 72, 1.5f }, { 67, .5f }, { 72, .5f }, { 76, 1.5f }, { 72, .5f }, { 76, .5f }, { 79, 2 }, { 76, .5f }, { 79, 2.5f } }); break;
        case WON: break;
        }
    }

    // ---- pictures
    void put(int col, int row, const str& s, u32 c, int ground = -1) const { if (ground >= 0) fillB(col * 8, row * 16, (int)s.size() * 8, 16, (u32)ground); text(F(), col * 8, row * 16, s, c); }
    void mid(int row, const str& s, u32 c, int ground = -1) const { put((80 - (int)s.size()) / 2, row, s, c, ground); }
    void leader(int s, int x, int feet, int pose) const {
        const WlFigure f(who(s), pose); const bool stained = !mess[s].empty();
        for (int j = 0; j < f.H; j++) for (int i = 0; i < f.W; i++) if (const u32 c = f.p[j * f.W + i]) dot1(x - f.W / 2 + i, feet - f.H + j, stained && mess[s][(size_t)j * f.W + i] ? WL_POOP : c & 0xFFFFFF);
    }
    static void pile(int x, int y, int quarter) {            // four pictures of it, a quarter turn each
        static const char* const P[] = { ".....BB....", "....BLB....", "...BBBB....", "..BLLBBBB..", "..BBBBBBB..", ".BLLLBBBBB.", ".BBBBBBBBB.", "BLLLBBBBBBB", "BBBBBBBBBBB", ".BBBBBBBBB." }; const int W = 11, H = 10;
        for (int j = 0; j < H; j++) for (int i = 0; i < W; i++) {
            if (P[j][i] == '.') continue;
            int u = i - W / 2, v = j - H / 2; for (int k = 0; k < (quarter & 3); k++) { const int q = u; u = -v; v = q; }
            dot1(x + u, y + v, P[j][i] == 'L' ? WL_LIGHT : WL_POOP);
        }
    }
    void sun() const {
        const int cx = 320, cy = 28; const u32 c = WL_YELLOW;
        for (int k = 0; k < 16; k++) { const float a = k * TAU / 16, r = k & 1 ? 19.f : 22.f; for (float q = 14; q < r; q += .5f) dot1(cx + (int)roundf(q * cosf(a)), cy + (int)roundf(q * .9f * sinf(a)), c); }
        for (int j = -12; j <= 12; j++) for (int i = -13; i <= 13; i++) if (i * i * .85f + j * j < 125) dot1(cx + i, cy + j, c);
        fillB(cx - 5, cy - 4, 3, 2, WL_BLUE); fillB(cx + 3, cy - 4, 3, 2, WL_BLUE);
        if (shock) { for (int j = -3; j <= 3; j++) for (int i = -3; i <= 3; i++) if (i * i + j * j < 11) dot1(cx + i, cy + 5 + j, WL_BLUE); }
        else for (int i = -6; i <= 6; i++) dot1(cx + i, cy + 6 - i * i / 12, WL_BLUE);
    }
    void arrow() const {                                     // the wind
        if (!city.wind) return;
        const u32 c = 0xFF0055; const int d = city.wind > 0 ? 1 : -1, n = abs(city.wind) * 4, y = 391, x = 320 - d * n / 2, tip = x + d * n;
        for (int i = 0; i <= n; i++) fillB(x + d * i, y, 1, 2, c);
        for (int i = 1; i <= 4; i++) { fillB(tip - d * i, y - i, 1, 2, c); fillB(tip - d * i, y + i, 1, 2, c); }
    }
    void intro() const {
        fillB(0, 0, WL_W, WL_H, 0); mid(3, "W O R L D   L E A D E R S", 0xFFFFFF); mid(5, "Copyright (C) GGsoft Corporation 1990", WL_GRAY);
        static const char* const L[] = { "The talks have failed. Hit the other leader with an exploding", "pile of poop. You pick the angle and the velocity of the throw,", "the wind and the skyline have a say in it too. The arrow at the", "bottom points where the wind goes. A long arrow is a lot of wind.", "", "You are the one on the left." };
        for (int i = 0; i < 6; i++) mid(7 + i, L[i], WL_GRAY);
        mid(23, "Press any key to continue", WL_GRAY);
        // one asterisk in every five cells of the frame. Each step they all move on by one cell, clockwise
        const int RIGHT = 79, DOWN = 21, all = 2 * (RIGHT + DOWN), step = beat / 2;
        for (int k = 0; k < all; k++) {
            if (imod(k - step, 5)) continue;
            const int x = k < RIGHT ? k : k < RIGHT + DOWN ? RIGHT : k < 2 * RIGHT + DOWN ? 2 * RIGHT + DOWN - k : 0, y = k < RIGHT ? 0 : k < RIGHT + DOWN ? k - RIGHT : k < 2 * RIGHT + DOWN ? DOWN : all - k;
            put(x, y, "*", 0xAA0000);
        }
    }
    void stars() const {
        fillB(0, 0, WL_W, WL_H, WL_BLUE); mid(1, "W O R L D   L E A D E R S", 0xFFFFFF); mid(4, "STARRING:", 0xFFFFFF); mid(6, str(who(0).name) + " AND " + who(1).name, 0xFFFFFF);
        const bool a = beat / 7 & 1; leader(0, 290, 235, a ? WA_LEFT : WA_RIGHT); leader(1, 350, 235, a ? WA_RIGHT : WA_LEFT);
    }
    void repaint() {                                         // the city without the people, only when something has changed
        city.changed = false; Surf s = { back.data(), WL_W, WL_H, { 0, 0, WL_W, WL_H } }, *was = SF; SF = &s; fillB(0, 0, WL_W, WL_H, WL_BLUE); SF = was;
        for (int y = 0; y < WL_H; y++) for (int x = 0; x < WL_W; x++) if (city.solid(x, y)) back[(size_t)y * WL_W + x] = city.paint[(size_t)y * WL_W + x];
    }
    void game() {
        if (city.changed) repaint();
        px = back; sun(); for (size_t i = 0; i < px.size(); i++) if (city.dirt[i]) px[i] = city.dirt[i] == 2 ? WL_LIGHT : WL_POOP;
        arrow(); mid(22, num(wins[0]) + ">Score<" + num(wins[1]), 0xFFFFFF, WL_BLUE);
        for (int s = 0; s < 2; s++) {
            int pose = WA_DOWN; if (phase == FLY && s == turn && phaseT < 9) pose = s ? WA_LEFT : WA_RIGHT;
            if (phase == WON && s == winner) pose = beat / 5 & 1 ? WA_LEFT : WA_RIGHT;
            if (city.man[s].there) leader(s, city.man[s].x, city.man[s].y, pose);
        }
        if (phase == BOOM) { const int m = bigOne ? WL_BIGHOLE : WL_HOLE, grow = bigOne ? 5 : 3, r = radius < m ? radius : std::max(0, m - (phaseT - m / grow) * grow); for (int j = -r; j <= r; j++) for (int i = -r; i <= r; i++) { const int d = i * i + j * j; if (d <= r * r) dot1(bx + i, by + j, d > r * r * 3 / 4 ? WL_POOP : d > r * r / 3 ? WL_LIGHT : WL_YELLOW); } }
        for (auto& d : drops) fillB((int)d.x - d.r / 2, (int)d.y - d.r / 2, d.r + 2, d.r + 2, WL_POOP);
        if (phase == FLY && shot_.y > -8) pile((int)shot_.x, (int)shot_.y, phaseT / 2);
        for (int s = 0; s < 2; s++) {
            const int col = s ? 80 - 16 : 0; put(col, 0, who(s).name, 0xFFFFFF, WL_BLUE); if (phase != ASK || s != turn) continue;
            put(col, 1, "Angle: " + num_[0] + (field ? "" : "_"), 0xFFFFFF, WL_BLUE); if (field) put(col, 2, "Velocity: " + num_[1] + "_", 0xFFFFFF, WL_BLUE);
        }
        if (phase == WON) { mid(6, " " + upper(who(winner).name) + " WINS ", 0xFFFFFF, WL_BLUE); if (phaseT > 48 && phaseT % 24 < 17) mid(8, " Press any key ", 0xFFFFFF, WL_BLUE); }
    }
    bool anyKey() const {
        if (IN_.press && hot(at_)) return true;
        for (int k : IN_.keys) if (k != VK_CONTROL && k != VK_MENU && k != VK_SHIFT && k != VK_F2) return true;
        return false;
    }
    void run(Box c, bool act) override {
        const float dt = std::min(g_dt, .1f); int nx; at_ = { c.x, c.y + 20, WL_W, WL_H }; auto me = [] { return findW<LeadersWin>(); };
        if (barWord(c.x + 2, c.y + 1, "Game", nx)) openMenu(c.x + 2, c.y + 19, { { "New leaders (F2)", [me] { if (auto* m = me()) m->restart(); } }, { "-" }, { "Close", [me] { if (auto* m = me()) m->dead = true; } } });
        helpWord(nx, c.y + 1, "leaders", "World Leaders", "You are the leader on the left. Hit the one on the right.\n\nType an angle and press Enter, then a velocity and press Enter. 45 is halfway up, 90 is straight up and comes back. 60 is a normal velocity.\n\nThe arrow at the bottom is the wind. Houses are in the way until they are not.\n\nHe is a bad shot, but he learns. Do not give him a fourth throw.", nx);
        if (act) {
            pageT += dt; const bool any_ = anyKey();
            if (keyHit(VK_F2)) restart();
            else if (page == INTRO) { if (any_ && pageT > .3f) to(STARS); }
            else if (page == STARS) { if ((any_ && pageT > .3f) || pageT > 8) round(); }
            else if (phase == WON) { if (any_ && phaseT > 24) round(); }
            else if (phase == ASK && turn == 0) { for (char q : IN_.ch) type(q); while (phase == ASK && keyHit(VK_RETURN)) type('\n'); }
            IN_.ch.clear(); acc += dt; while (acc >= TICK) { acc -= TICK; tick(); }
        }
        Surf s = { px.data(), WL_W, WL_H, { 0, 0, WL_W, WL_H } }, *was = SF; SF = &s; if (page == INTRO) intro(); else if (page == STARS) stars(); else game(); SF = was;
        const Box q = meet(at_, SF->c); for (int y = q.y; y < q.y + q.h; y++) std::copy_n(&px[(size_t)(y - at_.y) * WL_W + q.x - at_.x], q.w, SF->p + (size_t)y * SF->w + q.x);
        if (!act) ditherB(at_.x, at_.y, WL_W, WL_H, 0);
    }
};
