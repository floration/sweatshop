// wagon.h - The Wagon Queen: 2,000 miles to Gravyland in a station wagon, with Dad. The window, its pages and its sounds.
// The rules are in wagon_trip.h, everything that is said is in wagon_words.h, the pictures are in wagon_art.h, and the old home
// computer that shows them is in wagon_hires.h.
#pragma once
#include "wagon_trip.h"
#include "wagon_hires.h"
#include "wagon_art.h"
#include "wagon_rob.h"

// Who else has been there. The player's best trip is sorted in. Nobody beats Clark; the Kowalskis are a good trip with any job
static const struct { const char* name; int points; } WG_TOP[] = {
    { "Clark", 7650 }, { "The Kowalskis", 4500 }, { "Barb", 4120 }, { "Family of 9", 3740 }, { "Dale", 3310 }, { "Dale again", 2860 }, { "Uncle Ray", 2300 }, { "A Lamp", 1650 }, { "Todd (alone)", 900 }, { "Doug", 14 } };
static const char* wgRank(int points) { return points >= 4000 ? "Navigator" : points >= 2500 ? "Front seat" : points >= 1000 ? "Back seat" : "Luggage"; }

static const char* const WG_LEARN[] = {
    "Try taking a journey by station wagon across 2,000 miles of highway, corn and desert. Your family of five leaves home on July 1, 1990. Dad knows the way. Dad has always known the way.",
    "Every \"are we there yet?\" takes an ounce of patience. When the patience is gone, it takes morale. When the morale is gone, Dad turns the car around. He has said so for eleven years.",
    "Everybody needs clean underwear every morning. Everybody eats. If somebody is sick, stop and rest. If somebody dies, you may write on the stone. The stone stays there. You will pass it again." };
static const int WG_NLEARN = 3;

struct WagonWin : Win {
    enum Page { TITLE, LEARN, TOPTEN, JOB, NAMES, SHOP, LOADING, STOP, ROAD, PACE, SNACKS, SUPPLIES, FAMILY, MAP, NOTE, RESULT, BUFFET, STONE, EPITAPH, THERE, POINTS, HOLDUP, ROBBERY, EDGE, BEG, PHOTO };
    static constexpr float HOUR = 1.15f; static const int LINE = 8, EPI = 46;   // seconds for an hour on the road; how many letters fit on a stone
    std::vector<u32> px = std::vector<u32>((size_t)WG_W * WG_H), lit = px;      // the inks, and what the monitor makes of them
    WgTrip t; std::unique_ptr<WgBuffet> b; Box at_ = {};
    std::unique_ptr<WgRob> rob; bool posed = false; int shotFrom = 0, begged = 0, begger = 0; str hint, plea;   // the robbery; the photo at The Hole and how close it was
    Page page = TITLE; float pageT = 0, time = 0, scroll = 0, clock_ = 0, puff = 0;
    int sel = 0, focus = 0, bought[WG_WARES] = {}, start_ = 0, leaf = 0, lastX = -1, lastY = -1;
    str result, typed, nope, names[4];
    bool touched[4] = {}, ate = false, looked = false, stopNow = false, record = false, act_ = false, afloat = false, ofTrip = false;
    struct Bark { str s; int who; float t; }; std::vector<Bark> bark; WgGrave stone;
    struct Tone { int n; float len; }; std::vector<Tone> song; size_t songAt = 0; float songT = 0;

    // ---- the speaker. It has one voice, and it can be turned off on the first page
    static bool& mute() { static bool m = false; return m; }
    static void beep(float a, float z, float secs, float vol = .08f, float later = 0) { if (!mute()) sfx(a, z, secs, vol, WV_SQR, later); }
    static void hiss(float a, float z, float secs, float vol, float later = 0) { if (!mute()) sfx(a, z, secs, vol, WV_NOISE, later); }
    static void chirp(float a, float z, float secs, float vol) { if (!mute()) sfx(a, z, secs, vol, WV_FM); }
    static void refuse() { beep(180, 150, .12f); }
    void play(std::vector<Tone> s) { song = std::move(s); songAt = 0; songT = 0; }
    void speaker(float dt) {
        if (songAt >= song.size()) return; songT -= dt; if (songT > 0) return;
        const Tone& n = song[songAt++]; songT += n.len * .26f; if (n.n && GS.music) beep(midiHz(n.n), midiHz(n.n), n.len * .24f, .07f);
    }

    WagonWin() { title = "The Wagon Queen"; icon = "wagon"; w = WG_W * 2 + 8; h = WG_H * 2 + 48; to(TITLE); }
    void to(Page p) {
        const bool tune = p == TITLE && page != LEARN && page != TOPTEN; page = p; pageT = 0; sel = 0; nope.clear();
        if (tune) play({ { 67, 1 }, { 64, 1 }, { 60, 2 }, { 62, 1 }, { 64, .5f }, { 62, .5f }, { 60, 1 }, { 55, 2 }, { 0, 1 }, { 67, 1 }, { 69, 1 }, { 67, 2 }, { 64, 1 }, { 65, .5f }, { 64, .5f }, { 62, 3 } });
    }

    // ---- what comes next
    void begin() {
        for (int i = 0; i < 4; i++) { names[i] = WG_NAMES[i][DR.i(6)]; touched[i] = false; }
        start_ = 0; focus = 0; bark.clear(); song.clear(); to(JOB);
    }
    void leaveHome() {
        t.start(start_, { names[0], names[1], names[2], names[3] }, GS.wgGraves, (u64)DR.next() << 20 ^ DR.next()); GS.wgRuns++; saveState();
        ate = looked = posed = false; std::fill_n(bought, (int)WG_WARES, 0); to(SHOP);
    }
    void go() {                                              // the next thing that has to be shown, or the road
        stopNow = afloat = false;
        if (t.notes.empty() && !t.over && t.here >= 0 && t.here == t.robAt) {
            t.robAt = -1; rob.reset(new WgRob(DR.next())); hint.clear(); beep(1400, 1400, .07f); beep(1100, 1100, .12f, .08f, .09f); beep(140, 120, .5f, .08f, .4f); to(HOLDUP); return;
        }
        if (t.notes.empty()) { to(t.here >= 0 ? STOP : t.over ? POINTS : ROAD); clock_ = 0; return; }
        const WgNote& n = t.notes.front();
        if (n.kind == WgNote::STONE) { stone = n.stone; beep(330, 330, .3f); beep(294, 294, .5f, .08f, .32f); to(STONE); return; }
        if (n.kind == WgNote::THERE) { won(); return; }
        if (n.kind == WgNote::STOP) { ate = looked = false; std::fill_n(bought, (int)WG_WARES, 0); beep(520, 520, .1f); beep(660, 660, .16f, .08f, .11f); }
        else if (n.kind == WgNote::DIED) play({ { 60, 1.5f }, { 60, 1 }, { 60, .5f }, { 60, 1.5f }, { 63, 1 }, { 62, .5f }, { 62, 1 }, { 60, .5f }, { 60, 1 }, { 59, .5f }, { 60, 2 } });
        else if (n.kind == WgNote::TURNED) { hiss(900, 300, .7f, .12f); play({ { 60, 1 }, { 59, 1 }, { 58, 1 }, { 57, 3 } }); }
        else if (n.kind == WgNote::LOST) {
            if (n.stop == HOLE) { hiss(4000, 2500, .08f, .12f, .55f); chirp(1200, 1100, .05f, .03f); beep(1500, 130, 1.5f, .07f, 1.1f); hiss(300, 90, .4f, .14f, 2.7f); }
            else play({ { 48, 2 }, { 0, 1 }, { 48, 2 }, { 47, 4 } });
        } else beep(440, 440, .08f);
        to(NOTE);
    }
    void noted() {                                           // the front note has been read
        const WgNote n = t.notes.front(); t.notes.pop_front();
        if (n.kind == WgNote::DIED || n.kind == WgNote::TURNED || n.kind == WgNote::LOST) { stone = n.stone; ofTrip = n.kind != WgNote::DIED; typed.clear(); to(EPITAPH); return; }
        go();
    }
    void chisel() {
        stone.line = trim(typed); if (stone.line.empty()) stone.line = ofTrip ? "WE WERE NOT THERE YET" : "ASK DAD";
        GS.wgGraves.push_back(stone); if ((int)GS.wgGraves.size() > WG_GRAVES) GS.wgGraves.erase(GS.wgGraves.begin()); saveState();
        for (int i = 0; i < 5; i++) hiss(1800, 700, .05f, .1f, i * .13f);
        if (!ofTrip) { go(); return; } helperEvent("wagon", "turned"); song.clear(); to(POINTS);
    }
    void won() {
        t.notes.clear(); const int p = t.score(); record = p > GS.wgBest; GS.wgBest = std::max(GS.wgBest, p); GS.wgWins++; saveState(); helperEvent("wagon", "won"); to(THERE);
        play({ { 60, .5f }, { 60, .5f }, { 60, .5f }, { 64, 1 }, { 67, 1 }, { 64, .5f }, { 67, .5f }, { 72, 2 }, { 71, .5f }, { 72, .5f }, { 74, .5f }, { 76, 3 } });
    }

    // ---- the parts of a page
    bool goOn() const {                                      // a click, Enter or Space
        if (!act_ || pageT < .3f) return false; if (IN_.press && IN_.mx >= 0) return true;
        for (int k : IN_.keys) if (k == VK_RETURN || k == VK_SPACE) return true; return false;
    }
    bool foot() const { hiFoot("Press SPACE BAR to continue"); return goOn() || (act_ && keyHit(VK_ESCAPE)); }
    str blink(const char* c = "\x7F") const { return fmodf(time, .7f) < .45f ? c : " "; }
    // Rows with numbers and the question under them. The one that was chosen, or -1. off: rows that can not be paid
    int menu(int x, int y, int cols, const std::vector<str>& v, u32 off = 0) {
        const int n = (int)v.size(); int hit = -1; const bool moved = IN_.mx != lastX || IN_.my != lastY; lastX = IN_.mx; lastY = IN_.my;
        if (act_) {
            if (keyHit(VK_DOWN)) sel = (sel + 1) % n; if (keyHit(VK_UP)) sel = (sel + n - 1) % n;
            for (char c : IN_.ch) if (c >= '1' && c < '1' + n) hit = sel = c - '1'; if (pageT > .25f && keyHit(VK_RETURN)) hit = sel;
        }
        for (int i = 0; i < n; i++) {
            const int top = y; hiText(x, y, num(i + 1) + "."); y = hiSay(x + 21, y, v[i], cols - 3);
            if (act_ && hot({ x - 7, top, cols * 7 + 14, y - top })) { if (moved) sel = i; if (IN_.press && pageT > .15f) hit = sel = i; }
        }
        hiText(x, y + 8, nope.empty() ? "What is your choice? " + num(sel + 1) + blink() : nope);
        if (hit >= 0 && off >> hit & 1) { refuse(); nope = "You can not pay for that."; hit = -1; }
        if (hit >= 0) { IN_.press = false; IN_.ch.clear(); beep(1000, 1000, .03f, .05f); } return hit;
    }
    str date() const { const int d = t.day; return (d <= 31 ? "July " + num(d) : "August " + num(d - 31)) + ", 1990"; }
    str hourText() const { return num((t.hour + 11) % 12 + 1) + (t.hour >= 12 ? " PM" : " AM"); }
    static const char* how(float v) { return v > 75 ? "good" : v > 45 ? "fair" : v > 20 ? "poor" : "very poor"; }
    str moral() const { return t.morale < 25 && fmodf(time, .8f) < .4f ? "" : how(t.morale); }
    static void pair(int x, int y, const str& a, const str& c, bool black = false) { hiText(x - hiWide(a) - 7, y, a + ":", black); hiText(x + 4, y, c, black); }

    // ---- the pages
    void drawTitle() {
        wgTitle(8); wgRule(50); hiText(56, 66, "You may:");
        const int n = menu(70, 82, 29, { "Travel to Gravyland", "Learn about the trip", "See the Gravyland Top Ten", mute() ? "Turn sound on" : "Turn sound off" }); wgRule(150);
        hiMid(168, "Copyright 1990 by Dad"); hiMid(178, "2,000 miles. He knows the way.");
        if (n == 0) begin(); else if (n == 1) { leaf = 0; to(LEARN); } else if (n == 2) to(TOPTEN); else if (n == 3) { mute() = !mute(); beep(660, 660, .08f); }
    }
    void drawLearn() {
        wgRule(12); WgCar c; c.k = .78f; c.roll = -time * 4; wgWagon(101, 82, c); fillB(0, 83, WG_W, 2, HG); hiSay(14, 98, WG_LEARN[leaf], 36); wgRule(166);
        if (foot()) { if (++leaf < WG_NLEARN) to(LEARN); else to(TITLE); }
    }
    void drawTopTen() {
        wgRule(12); hiMid(26, "The Gravyland Top Ten"); hiText(14, 44, "Name"); hiText(133, 44, "Points"); hiText(196, 44, "Rating");
        std::vector<std::pair<int, str>> v; for (auto& q : WG_TOP) v.push_back({ q.points, q.name }); if (GS.wgBest) v.push_back({ GS.wgBest, "YOU" });
        std::stable_sort(v.begin(), v.end(), [](auto& a, auto& c) { return a.first > c.first; }); v.resize(10);
        for (int i = 0; i < 10; i++) { const int y = 58 + i * 10; hiText(14, y, v[i].second); const str p = num(v[i].first); hiText(175 - hiWide(p), y, p); hiText(196, y, wgRank(v[i].first)); }
        wgRule(168); if (foot()) to(TITLE);
    }
    void drawJob() {
        wgRule(12); hiSay(21, 28, "Many kinds of dads drive to Gravyland.", 34); hiText(21, 52, "He may:");
        const int n = menu(35, 66, 34, { "Be a dentist from Ohio", "Be a substitute teacher", "Be an inventor with a patent" }); hiSay(21, 120, WG_JOBS[sel].line, 34); hiText(21, 146, "Points at the end: " + wgTimes(sel)); wgRule(166);
        if (n >= 0) { start_ = n; to(NAMES); }
    }
    void drawNames() {
        WgCar c; c.k = .98f; wgWagon(6, 82, c); fillB(0, 83, WG_W, 2, HG); static const int AT[] = { 126, 164, 194, 220, 252 }; for (int i = 0; i < WG_FAMILY; i++) wgFigure(AT[i], 82, i, 1.12f);
        hiText(7, 92, "What are the first names of the"); hiText(7, 100, "four other members of your family?"); hiText(7, 116, "1. Dad");
        for (int i = 0; i < 4; i++) {
            const int y = 126 + i * 10; if (act_ && IN_.press && hot({ 0, y, WG_W, 10 })) focus = i;
            if (act_ && focus == i && !IN_.ch.empty()) { if (!touched[i] && IN_.ch[0] >= 32) names[i].clear(); touched[i] = true; typeIn(names[i], 21); }
            hiText(7, y, num(i + 2) + ". " + names[i] + (focus == i ? blink() : ""));
        }
        hiMid(176, "(Enter names or press Return)"); if (!act_) return;
        if (keyHit(VK_UP)) focus = (focus + 3) % 4; if (keyHit(VK_DOWN) || keyHit(VK_TAB)) focus = (focus + 1) % 4;
        if (pageT < .2f || !keyHit(VK_RETURN)) return;
        beep(1000, 1000, .03f, .05f); if (trim(names[focus]).empty()) names[focus] = WG_NAMES[focus][DR.i(6)]; if (++focus < 4) return;
        focus = 0; for (int i = 0; i < 4; i++) if (trim(names[i]).empty()) names[i] = WG_NAMES[i][0]; leaveHome();
    }
    void drawShop() {
        wgRule(8); hiMid(20, t.here > 0 ? WG_STOPS[t.here].name : "Dad's General Garage"); hiMid(30, date()); wgRule(44); hiText(217, 56, "You have");
        int buy = -1, back = -1; const bool moved = IN_.mx != lastX || IN_.my != lastY; lastX = IN_.mx; lastY = IN_.my;
        if (act_) {
            if (keyHit(VK_DOWN)) sel = (sel + 1) % WG_WARES; if (keyHit(VK_UP)) sel = (sel + WG_WARES - 1) % WG_WARES;
            if (keyHit(VK_RIGHT) || keyHit(VK_RETURN)) buy = sel; if (keyHit(VK_LEFT)) back = sel; for (char c : IN_.ch) if (c >= '1' && c < '1' + WG_WARES) buy = sel = c - '1';
        }
        for (int i = 0; i < WG_WARES; i++) {
            const WgWare& q = WG_SHOP[i]; const int y = 68 + i * 12; const Box plus = { 259, y - 2, 14, 12 }, minus = { 238, y - 2, 14, 12 }; if (moved && hot({ 0, y - 2, WG_W, 12 })) sel = i;
            hiText(7, y, num(i + 1) + ". " + q.name); const str p = "$" + num(t.price(i)); hiText(168 - hiWide(p), y, p); hiText(171, y, "for " + num(q.step)); const str own = num(t.owned(i)); hiText(231 - hiWide(own), y, own);
            hiText(minus.x + 4, y, "-", sel == i && bought[i] > 0); hiText(plus.x + 4, y, "+", sel == i); if (act_ && IN_.press && hot(plus)) buy = i; if (act_ && IN_.press && hot(minus)) back = i;
        }
        if (buy >= 0) { nope.clear(); if (t.buy(buy)) { bought[buy]++; beep(880, 1100, .05f); } else { refuse(); nope = t.cash < t.price(buy) ? "You can not pay for that." : "There is no more room in the car."; } }
        if (back >= 0) {
            if (bought[back] > 0) { bought[back]--; t.cash += t.price(back); float whole; float& a = t.amount(back, whole); a -= WG_SHOP[back].step; if (back == WS_TIRES) t.tires = (int)a; if (back == WS_UNDERWEAR) t.underwear = (int)a; beep(700, 500, .05f); }
            else refuse();
        }
        hiText(7, 134, "Amount you have:  $" + num(t.cash) + ".00"); hiSay(7, 148, nope.empty() ? WG_SHOP[sel].say : nope, 38);
        const Box out = { 0, WG_H - 22, WG_W, 22 }; hiText(7, 170, "Which item would you like to buy? " + blink()); hiFoot("Press SPACE BAR to leave store");
        if (act_ && ((IN_.press && hot(out)) || keyHit(VK_SPACE) || keyHit(VK_ESCAPE))) { beep(1000, 1000, .03f, .05f); to(t.here ? STOP : LOADING); }
    }
    void drawLoading() {
        fillB(0, WG_PIC, WG_W, WG_H - WG_PIC, HK); wgStopPicture(0, t, time); static const int AT[] = { 250, 104, 46, 270, 119 }; for (int i : { 0, 1, 3, 4 }) wgFigure(AT[i], 156 - i % 2 * 2, i, .95f, true);
        hiTell("Now loading the car...", 176); if (pageT > 3 || goOn()) to(STOP);
    }
    void drawStop() {
        const int here = t.here; if (here >= 0) { hiMid(4, WG_STOPS[here].name); hiMid(12, date()); } else { hiMid(4, "The side of the road"); hiMid(12, date()); }
        hiBox(35, 22, 210, 44); pair(133, 28, "Time", hourText()); pair(133, 36, "Morale", moral()); pair(133, 44, "Snacks", num((int)t.snacks) + " pounds"); pair(133, 52, "Money", "$" + num(t.cash) + ".00"); hiText(35, 72, "You may:");
        std::vector<str> v; std::vector<int> id; u32 off = 0; auto row = [&](int i, const str& s, bool can = true) { if (!can) off |= 1u << v.size(); v.push_back(s); id.push_back(i); };
        enum { DRIVE, THINGS, WAY, SPEED, FOOD, REST, LOOK, BUY, EAT, SELFIE };
        row(DRIVE, here ? "Continue on the road" : "Leave"); row(THINGS, "Check your supplies"); row(WAY, "Look at the map"); row(SPEED, "Change speed"); row(FOOD, "Change snacks"); if (here) row(REST, "Stop to rest");
        if (here >= 0) row(LOOK, looked ? "Ask the trash can" : "Look around"); if (here >= 0 && WG_STOPS[here].price) row(BUY, "Buy supplies"); if (here >= 0 && WG_STOPS[here].buffet && !ate) row(EAT, "Go to the buffet, $6", t.cash >= WgBuffet::PRICE);
        if (here == HOLE && !posed) row(SELFIE, "Take a selfie");
        const int n = menu(49, 84, 30, v, off); if (act_ && n < 0 && here < 0 && keyHit(VK_ESCAPE)) { go(); return; } if (n < 0) return;
        switch (id[n]) {
        case DRIVE: if (here >= 0) t.leave(); if (t.notes.empty()) { to(ROAD); clock_ = 0; beep(90, 140, .5f, .07f); hiss(200, 700, .5f, .08f); } else go(); break;
        case THINGS: to(SUPPLIES); break; case WAY: to(MAP); break; case SPEED: to(PACE); sel = t.pace; break; case FOOD: to(SNACKS); sel = t.eat; break; case BUY: to(SHOP); break;
        case EAT: ate = true; t.cash -= WgBuffet::PRICE; b.reset(new WgBuffet(DR.next())); to(BUFFET); break;
        case SELFIE: to(EDGE); break;
        case REST: t.rest(); tell("Everybody lies down. The hood is warm. Dad does not lie down, he looks at the engine from various sides."); break;
        case LOOK:
            if (!looked) { looked = true; t.mood(2); tell(WG_STOPS[here].look); break; }
            static int last = -1; int k; do k = DR.i((int)(sizeof WG_BINNY / sizeof *WG_BINNY)); while (k == last); last = k; chirp(1900, 1500, .09f, .05f); chirp(640, 560, .16f, .06f); tell("The trash can says: \"" + str(WG_BINNY[k]) + "\""); break;
        }
    }
    void tell(const str& s) { result = s; to(RESULT); }
    void drawChoice(const char* q, const char* now, const char* const* names_, const char* const* what, int& value) {
        wgRule(12); hiMid(28, q); hiMid(38, "(currently " + str(now) + ")");
        const int n = menu(28, 58, 34, { names_[0], names_[1], names_[2] }); hiSay(28, 112, what[sel], 32); wgRule(166); if (n >= 0) { value = n; to(STOP); } else if (act_ && keyHit(VK_ESCAPE)) to(STOP);
    }
    void drawSupplies() {
        hiMid(8, "Your Supplies"); static const char* const WHAT[] = { "gallons of gas", "pounds of snacks", "ounces of patience", "clean underwear", "spare tires" };
        for (int i = 0; i < WG_WARES; i++) { const str n = num(t.owned(i)); hiText(105, 28 + i * 11, WHAT[i]); hiText(273 - hiWide(n), 28 + i * 11, n); } const str c = "$" + num(t.cash) + ".00"; hiText(105, 88, "money left"); hiText(273 - hiWide(c), 88, c);
        wgThing(WS_GAS, 14, 58); wgThing(WS_TIRES, 54, 66); wgThing(WS_SNACKS, 16, 106); wgThing(WS_UNDERWEAR, 64, 128); wgThing(WS_PATIENCE, 18, 160); WgCar q; q.k = 1.1f; wgWagon(126, 170, q); if (foot()) to(FAMILY);
    }
    void drawFamily() {
        hiMid(6, "How is everybody?"); fillB(0, 77, WG_W, 2, HG); static const int AT[] = { 40, 92, 140, 184, 236 }; for (int i = 0; i < WG_FAMILY; i++) if (t.who[i].alive) wgFigure(AT[i], 76, i, 1.2f); else { fillB(AT[i] - 9, 58, 18, 18, HW); disc((float)AT[i], 58, 9, 7, HW); fillB(AT[i] - 5, 62, 10, 1, HK); fillB(AT[i] - 5, 66, 10, 1, HK); }
        for (int i = 0; i < WG_FAMILY; i++) {
            const WgPerson& p = t.who[i]; const int y = 88 + i * 17; hiText(14, y, p.name); const str h = !i ? str() : p.alive ? how(p.hp) : "-"; hiText(266 - hiWide(h), y, h);
            hiText(28, y + 8, i == 0 ? str("knows the way") : !p.alive ? str("is no longer in the car") : p.ill ? "has " + str(WG_ILLS[p.ill].name) : p.hp > 75 ? str("is fine") : p.hp > 45 ? str("is all right") : p.hp > 20 ? str("is looking at nothing") : str("does not complain anymore"));
        }
        if (foot()) to(STOP);
    }
    void drawMap() {
        hiMid(8, "Map of the way to Gravyland"); wgMap(t.miles, time); hiMid(152, t.next < WG_NSTOP ? num(t.toGo()) + " miles to the next stop:" : ""); hiMid(162, WG_STOPS[t.next].name); if (foot()) to(STOP);
    }
    // what is under the road: white paper with the state of things
    void drawPaper() {
        fillB(0, 110, WG_W, WG_H - 122, HTW); const int x = 133; pair(x, 113, "Date", date() + ", " + hourText(), true); pair(x, 121, "Morale", moral(), true); pair(x, 129, "Gas", num((int)t.gas) + " gallons", true); pair(x, 137, "Snacks", num((int)t.snacks) + " pounds", true);
        pair(x, 145, "Patience", num((int)t.patience) + " ounces", true); pair(x, 153, "Underwear", num(t.underwear) + (t.underwear == 1 ? " pair" : " pairs"), true); pair(x, 161, "Next landmark", num(t.toGo()) + " miles", true); pair(x, 169, "Miles traveled", num((int)t.miles) + " miles", true);
    }
    void drawRoadBox(const str& s) { wgOnRoad(t, scroll, time, false); drawPaper(); hiTell(s, 86); }
    void drawNote() {
        const WgNote& n = t.notes.front();
        if (n.kind == WgNote::STOP) { wgStopPicture(n.stop, t, time); wgCaption(WG_STOPS[n.stop].name, date()); if (goOn() && n.text.empty()) { arrive(n.stop); return; } hiFoot("Press SPACE BAR to continue"); return; }
        if (n.kind == WgNote::TURNED) { wgTurned(t, time); drawPaper(); hiTell(n.text, 86); if (foot()) noted(); return; }
        if (n.kind == WgNote::LOST) {                        // for the photo one has to wait until he has landed
            if (n.stop == HOLE) wgFall(t, pageT, time); else wgQuiet(t, n.stop, time);
            if (n.stop == HOLE && pageT < 3.1f) return;
            hiTell(n.text, n.stop == HOLE ? 30 : 34); if (foot()) noted(); return;
        }
        if (n.kind != WgNote::ASK) { drawRoadBox(n.text); if (foot()) noted(); return; }
        if (!*n.ev->opts[0].label) { drawRoadBox(n.text); if (foot()) answer(0); return; }
        wgOnRoad(t, scroll, time, false, 64); const int y = hiSay(14, 72, n.text, 36) + 6;
        std::vector<str> v; u32 off = 0; for (auto& o : n.ev->opts) { if (!t.can(o)) off |= 1u << v.size(); v.push_back(t.say(o.label, n.who, n.other)); } const int k = menu(21, y, 36, v, off); if (k >= 0) answer(k);
    }
    void arrive(int stop) { t.notes.pop_front(); if (t.notes.empty()) tell(WG_STOPS[stop].line); else go(); }   // first what it is, then what one can do there
    void answer(int k) { afloat = t.notes.front().ev == &WG_CROSS[WX_FLOOD] && k < 2; const str s = t.answer(k); if (s.empty()) go(); else tell(s); }
    void drawResult() {
        if (afloat) {                                        // seen from the air, like every crossing
            hiMid(4, WG_STOPS[5].name); hiMid(12, date()); fillB(40, 22, 200, 84, HTW); fillB(43, 24, 194, 80, HK); ClipTo k({ 44, 25, 192, 78 }); fillB(44, 25, 192, 78, HB); area({ { 44, 25 }, { 104, 25 }, { 44, 60 } }, HK); area({ { 236, 72 }, { 236, 103 }, { 176, 103 } }, HK);
            for (int i = 0; i < 16; i++) fillB(imod(hash2(i, 1, 8) % 220 - (int)(time * 14), 220) + 34, 28 + hash2(i, 2, 8) % 72, 10, 1, HW); const float f = std::min(1.f, pageT / 6); WgCar c; c.k = .5f; c.t = &t; const int x = (int)(150 - f * 62), y = (int)(82 - f * 20 + 1.6f * sinf(time * 3)); wgWagon(x, y, c); fillB(x - 4, y - 3, 60, 5, HB); fillB(x - 6, y - 4, 64, 1, HW);
        }
        if (afloat) hiSay(14, 116, result, 36);
        else if (t.here >= 0) { hiMid(4, WG_STOPS[t.here].name); hiMid(12, date()); wgRule(30); const auto v = hiWrap(result, 34); int y = 96 - (int)v.size() * 5; for (auto& l : v) { hiText(21, y, l); y += 10; } wgRule(162); }
        else drawRoadBox(result);
        if (foot()) go();
    }
    void drawRoad(float dt) {
        if (act_) {
            scroll += dt * (60 + t.pace * 20); clock_ += dt; puff -= dt; if (puff <= 0) { puff = .28f; beep(70.f + t.pace * 8, 60, .05f, .025f); } if (goOn() || keyHit(VK_ESCAPE)) stopNow = true;
            if (clock_ >= HOUR) {
                clock_ = 0; t.drive(); for (int i = 0, last = -1; i < t.barks; i++) { int q = t.someone(last); last = q; bark.push_back({ WG_BARKS[DR.i((int)(sizeof WG_BARKS / sizeof *WG_BARKS))], q, .25f * i }); beep(620.f + q * 90, 760.f + q * 90, .07f, .05f, .25f * i); beep(760.f + q * 90, 560.f + q * 90, .09f, .05f, .25f * i + .07f); }
                if (!t.notes.empty()) { bark.clear(); drawTheRoad(); go(); return; } if (stopNow) { stopNow = false; bark.clear(); to(STOP); return; }
            }
        }
        drawTheRoad(); int row = 0;
        for (size_t i = 0; i < bark.size();) {
            bark[i].t -= act_ ? dt : 0; if (bark[i].t < -HOUR) { bark.erase(bark.begin() + i); continue; }
            if (bark[i].t < 0) { const int wide = hiWide(bark[i].s) + 8, x = 172 - wide - row % 2 * 14, y = 2 + row * 14; fillB(x, y, wide, 12, HK); fillB(x + 1, y + 1, wide - 2, 10, HTW); hiText(x + 4, y + 2, bark[i].s, true); for (int k = 0; k < 4; k++) fillB(x + wide - 1 + k * 2, y + 5 + k, 2, 3, HTW); row++; } i++;
        }
    }
    void drawTheRoad() { wgOnRoad(t, scroll, time, true); drawPaper(); hiFoot(stopNow ? "Dad is looking for a place to stop" : "Press SPACE BAR to make Dad stop"); }
    void drawBuffet(float dt) {
        if (act_ && pageT > 1.2f) {
            static float kx = 140, ky = 100; static int px_ = 0, py_ = 0; if (pageT < 1.3f) { kx = 140; ky = 100; } if (IN_.mx >= 0 && (IN_.mx != px_ || IN_.my != py_)) { kx = (float)(px_ = IN_.mx); ky = (float)(py_ = IN_.my); }
            bool grab = IN_.press; const float v = 190 * dt; if (HELD[VK_LEFT]) kx -= v; if (HELD[VK_RIGHT]) kx += v; if (HELD[VK_UP]) ky -= v; if (HELD[VK_DOWN]) ky += v; if (keyHit(VK_SPACE) || keyHit(VK_RETURN)) grab = true; kx = clampv(kx, 6.f, WB_W - 6.f); ky = clampv(ky, 50.f, 152.f);
            const int man = b->man, e = b->step(dt, kx, ky, grab); if (man != b->man && b->man == WgBuffet::RUSTLES) hiss(3000, 1800, .3f, .09f);
            if (e == WgBuffet::GOT) beep(700, 1000, .06f); else if (e == WgBuffet::BAD) { beep(300, 220, .12f); hiss(400, 200, .1f, .06f); } else if (e == WgBuffet::CAUGHT) beep(196, 180, .4f); else if (e == WgBuffet::MISSED) chirp(2400, 1800, .03f, .06f);
            if (b->done()) { const str s = b->finish(t); b.reset(); tell(s); drawResult(); return; }
        }
        wgBuffetPicture(*b, time); g_cursor = 0; hiText(7, 162, "Time: " + num(std::max(0, (int)ceilf(b->SECONDS - b->t)))); hiText(84, 162, "Food: " + num((int)b->lb) + " pounds"); if (b->caught) hiText(203, 162, "Fine: $" + num(b->caught * (int)WgBuffet::FINE));
        hiFoot(b->man == WgBuffet::LOOKS ? "He is looking. Hold still." : b->man == WgBuffet::RUSTLES ? "The newspaper moves..." : "Grab food. Green things are green."); if (pageT < 1.2f) hiTell("ALL YOU CAN", 100);
    }
    // ---- the robbery: from the restroom to the counter, and out
    void drawHoldup() {
        wgRobPicture(*rob, time); hiTell("Dad comes out of the restroom. Two men with stockings on their heads are robbing the store. The car keys are on the counter. Get them, and get out. Stay out of their light: they do not like witnesses.", 86);
        if (foot()) to(ROBBERY);
    }
    void drawRobbery(float dt) {
        if (act_) {
            auto held = [](int a, int c) { return HELD[a] || HELD[c]; };
            float dx = (float)held(VK_RIGHT, 'D') - (float)held(VK_LEFT, 'A'), dy = (float)held(VK_DOWN, 'S') - (float)held(VK_UP, 'W');
            if (IN_.down && IN_.mx >= 0 && dx == 0 && dy == 0) { const PV d = rob->toward({ (float)IN_.mx, (float)IN_.my - WR_TOP }); dx = d.x; dy = d.y; }
            const int e = rob->step(dt, dx, dy);
            if (e == WgRob::KEYS) { beep(1300, 1300, .05f); beep(1700, 1700, .09f, .08f, .06f); hint = "You have the keys. Now the door!"; }
            else if (e == WgRob::LOCKED) { refuse(); hint = "Not without the car keys."; }
            else if (e == WgRob::SPOTTED) { beep(900, 1500, .09f); beep(1500, 1500, .16f, .08f, .1f); }
            else if (e == WgRob::BANG) { hiss(5000, 400, .35f, .2f); beep(160, 50, .3f, .1f); }
            else if (e == WgRob::LEFT) { beep(1400, 1400, .07f); beep(1100, 1100, .12f, .08f, .09f); }
            if (rob->state == WgRob::AWAY) { survived(); drawResult(); return; }
            if (rob->state == WgRob::SHOT && rob->over > 1) { rob.reset(); t.robbed(); go(); drawNote(); return; }
        }
        wgRobPicture(*rob, time); if (rob->state != WgRob::SHOT) hiMid(168, hint.empty() ? "The car keys are on the counter." : hint);
        hiFoot(rob->state == WgRob::SHOT ? "" : "Arrows: move.  Stay out of the light");
    }
    void survived() {
        const bool close_ = rob->man[0].chase || rob->man[1].chase; rob.reset(); t.said.clear(); t.does("h1 m6 s6", 0);
        tell(close_ ? "Dad runs to the car and drives twice around the block. When you come back, the two men are gone, and so is the clock. He still has 6 pounds of pretzels under his arm. He says he had a coupon."
                    : "Nobody has seen him. Dad sits down in the car with 6 pounds of pretzels and says that the service was slow. The two men leave. The man behind the counter has not blinked once.");
    }
    // ---- the photo at The Hole
    static const int HOLE = 7;
    void drawEdge() {
        wgEdge(t, sel < WG_NEDGE ? sel : 0, time); hiText(28, 92, "How close to the edge?"); std::vector<str> v; for (auto& e : WG_EDGE) v.push_back(e.label);
        v.push_back("No photo today"); const int n = menu(42, 104, 30, v); if (n == WG_NEDGE || (n < 0 && act_ && keyHit(VK_ESCAPE))) { to(STOP); return; }
        if (n >= 0) { shotFrom = n; begged = 0; beg(); }
    }
    void beg() {                                             // the next one who begs him, or the photo
        const auto& all = WG_BEG[shotFrom]; if (begged >= (int)all.size()) { pose(); return; }
        begger = t.someone(); const int other = t.someone(begger); str s = all[begged]; if (!other) s = swapAll(s, "{K}", "the trash can");
        plea = t.say(s, begger, other); beep(620.f + begger * 90, 820.f + begger * 90, .09f, .06f); beep(820.f + begger * 90, 520.f + begger * 90, .2f, .06f, .1f); to(BEG);
    }
    void drawBeg() {
        wgEdge(t, shotFrom, time, begger); hiSay(21, 94, plea, 34);
        const int n = menu(35, 136, 32, { "Listen to them", WG_STUBBORN[begged] }); if (n == 0 || (n < 0 && act_ && keyHit(VK_ESCAPE))) { const int was = shotFrom; to(EDGE); sel = was; return; }
        if (n == 1) { begged++; beg(); }
    }
    void pose() {
        const int n = shotFrom; posed = true; if (n == WG_NEDGE - 1) { t.fell(); go(); return; }
        hiss(4000, 2500, .08f, .12f); t.said.clear(); t.does(WG_EDGE[n].does, 0); result = t.say(WG_EDGE[n].line, t.someone(), 0); to(PHOTO);
    }
    void drawPhoto() { wgPhoto(shotFrom); if (pageT < .12f) fillB(0, 0, WG_W, WG_H, HW); else hiSay(21, 126, result, 34); if (foot()) go(); }
    void drawEpitaph() {
        if (act_) { typeIn(typed, EPI); for (char& c : typed) c = (char)toupper((unsigned char)c); } wgStone(stone, typed, true, time); hiMid(164, "What would you like on the stone?"); hiFoot("Type it and press RETURN"); if (act_ && pageT > .4f && keyHit(VK_RETURN)) chisel();
    }
    void drawPoints() {
        wgRule(12);
        if (t.won) {
            hiMid(26, "Points for arriving in Gravyland"); int y = 46; for (auto& l : t.points()) { hiText(28, y, l.what); const str s = num(l.points); hiText(245 - hiWide(s), y, s); y += 11; }
            const str f = wgTimes(t.job), s = num(t.score()); fillB(189, y, 56, 1, HW); hiText(28, y + 5, "Because Dad is Dad"); hiText(245 - hiWide(f), y + 5, f); hiText(28, y + 18, "Total"); hiText(245 - hiWide(s), y + 18, s); hiMid(150, record ? "It is a record." : "The line for the fountain is 3 hours.");
        } else {
            hiMid(30, "You are not there yet."); hiSay(21, 52, "You got " + num((int)t.miles) + " of 2,000 miles, in " + num(t.day) + (t.day == 1 ? " day." : " days.") + (t.who[0].alive ? " The way back is quiet and takes no time at all." : " The Wagon Queen is still parked there. The blinker is on.") + " The stone stays where it is. You will pass it again.", 34); if (GS.wgBest) hiText(21, 116, "Your best trip: " + num(GS.wgBest) + " points");
        }
        wgRule(168); if (pageT > 1) { if (foot()) to(t.won ? TOPTEN : TITLE); }
    }
    void run(Box c, bool act) override {
        const float dt = std::min(g_dt, .1f); act_ = act; int nx; at_ = { c.x, c.y + 20, WG_W * 2, WG_H * 2 }; auto me = [] { return findW<WagonWin>(); };
        if (barWord(c.x + 2, c.y + 1, "Game", nx)) openMenu(c.x + 2, c.y + 19, { { "New vacation (F2)", [me] { if (auto* m = me()) m->begin(); } }, { "-" }, { "Close", [me] { if (auto* m = me()) m->dead = true; } } });
        helpWord(nx, c.y + 1, "wagon", "The Wagon Queen", "Get the family to Gravyland, 2,000 miles away. Dad drives.\n\nBuy gas, snacks, patience and clean underwear. Every \"are we there yet?\" takes patience. When it is gone, it takes morale. When that is gone, Dad really does turn the car around.\n\nChoose with the numbers, the arrows and Enter, or the mouse. Space stops the car.\n\nAt the buffet, grab food with a click or Space, but not while the man is looking.\n\nIf a store is being robbed, move with the arrows or hold the mouse button where Dad should go. Get the keys, then the door, and stay out of the light.", nx);
        if (act) { time += dt; pageT += dt; speaker(dt); if (keyHit(VK_F2)) begin(); }
        const Inp real = IN_; const bool in = hot(at_); IN_.mx = in ? (real.mx - at_.x) / 2 : -1; IN_.my = in ? (real.my - at_.y) / 2 : -1; if (!in || !act) IN_.press = false;
        Surf s = { px.data(), WG_W, WG_H, { 0, 0, WG_W, WG_H } }, *was = SF; SF = &s; fillB(0, 0, WG_W, WG_H, HK);
        switch (page) {
        case TITLE: drawTitle(); break; case LEARN: drawLearn(); break; case TOPTEN: drawTopTen(); break; case JOB: drawJob(); break; case NAMES: drawNames(); break; case SHOP: drawShop(); break; case LOADING: drawLoading(); break; case STOP: drawStop(); break; case ROAD: drawRoad(dt); break;
        case PACE: { static const char* const WHAT[] = { "45 miles an hour. She needs more patience than gas.", "55 miles an hour. Dad calls that slow.", "68 miles an hour. More gas, more things that happen." }; drawChoice("Change speed", WG_PACENAME[t.pace], WG_PACENAME, WHAT, t.pace); break; }
        case SNACKS: { static const char* const WHAT[] = { "Everybody is happy and there are crumbs.", "It is fair. Nobody likes it.", "They look out of the window at other people's food." }; drawChoice("Change snacks", WG_EATNAME[t.eat], WG_EATNAME, WHAT, t.eat); break; }
        case SUPPLIES: drawSupplies(); break; case FAMILY: drawFamily(); break; case MAP: drawMap(); break; case NOTE: drawNote(); break; case RESULT: drawResult(); break; case BUFFET: drawBuffet(dt); break; case EPITAPH: drawEpitaph(); break; case POINTS: drawPoints(); break;
        case HOLDUP: drawHoldup(); break; case ROBBERY: drawRobbery(dt); break; case EDGE: drawEdge(); break; case BEG: drawBeg(); break; case PHOTO: drawPhoto(); break;
        case STONE: wgStone(stone, stone.line, false, time); hiMid(164, "Mile " + num(stone.mile)); if (foot()) noted(); break;
        case THERE: wgStopPicture(WG_NSTOP - 1, t, time); wgCaption("Gravyland. You are there!", date()); if (foot()) to(POINTS); break;
        }
        SF = was; if (act) IN_.ch.clear(); { std::vector<int> left = IN_.keys; const str ch = IN_.ch; IN_ = real; IN_.keys = left; IN_.ch = ch; }
        hiShow(px, lit); const Box q = meet(at_, SF->c); for (int y = q.y; y < q.y + q.h; y++) { const u32* from = &lit[(size_t)((y - at_.y) / 2) * WG_W]; u32* o = SF->p + (size_t)y * SF->w; for (int x = q.x; x < q.x + q.w; x++) o[x] = from[(x - at_.x) / 2]; }
        if (!act) ditherB(at_.x, at_.y, at_.w, at_.h, 0);
    }
};
