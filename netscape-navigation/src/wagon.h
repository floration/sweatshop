// wagon.h - The Wagon Queen: 2,000 miles to Gravyland in a station wagon, with Dad. The window, its pages and its sounds.
// The rules are in wagon_trip.h, everything that is said is in wagon_words.h, the pictures are in wagon_art.h.
#pragma once
#include "wagon_trip.h"
#include "wagon_art.h"

struct WagonWin : Win {
    enum Page { TITLE, JOB, NAMES, SHOP, STOP, ROAD, PACE, SNACKS, FAMILY, NOTE, RESULT, BUFFET, STONE, EPITAPH, POINTS };
    static constexpr float HOUR = 1.15f; static const int LINE = 14, EPI = 46;   // seconds for an hour on the road; how many letters fit on a stone
    std::vector<u32> px = std::vector<u32>((size_t)WG_W * WG_H); WgTrip t; std::unique_ptr<WgBuffet> b; Box at_ = {};
    Page page = TITLE; float pageT = 0, time = 0, scroll = 0, clock_ = 0, puff = 0; int sel = 0, focus = 0, bought[WG_WARES] = {}, start_ = 0; str result, typed, names[4]; bool touched[4] = {}, ate = false, looked = false, stopNow = false, record = false, act_ = false;
    struct Bark { str s; int who; float t; }; std::vector<Bark> bark; WgGrave stone; bool ofTrip = false;
    struct Tone { int n; float len; }; std::vector<Tone> song; size_t songAt = 0; float songT = 0;

    WagonWin() { title = "The Wagon Queen"; icon = "wagon"; w = WG_W * 2 + 8; h = WG_H * 2 + 48; to(TITLE); }
    void to(Page p) { page = p; pageT = 0; sel = 0; if (p == TITLE) play({ { 67, 1 }, { 64, 1 }, { 60, 2 }, { 62, 1 }, { 64, .5f }, { 62, .5f }, { 60, 1 }, { 55, 2 }, { 0, 1 }, { 67, 1 }, { 69, 1 }, { 67, 2 }, { 64, 1 }, { 65, .5f }, { 64, .5f }, { 62, 3 } }); }
    static void beep(float a, float z, float secs, float vol = .08f, float later = 0) { sfx(a, z, secs, vol, WV_SQR, later); }
    void play(std::vector<Tone> s) { song = std::move(s); songAt = 0; songT = 0; }
    void speaker(float dt) { if (songAt >= song.size()) return; songT -= dt; if (songT > 0) return; const Tone& n = song[songAt++]; songT += n.len * .26f; if (n.n && GS.music) beep(midiHz(n.n), midiHz(n.n), n.len * .24f, .07f); }

    // ---- what comes next
    void begin() {
        for (int i = 0; i < 4; i++) { names[i] = WG_NAMES[i][DR.i(6)]; touched[i] = false; } start_ = 0; focus = 0; bark.clear(); song.clear(); to(JOB);
    }
    void leaveHome() { t.start(start_, { names[0], names[1], names[2], names[3] }, GS.wgGraves, (u64)DR.next() << 20 ^ DR.next()); GS.wgRuns++; saveState(); ate = looked = false; std::fill_n(bought, (int)WG_WARES, 0); to(SHOP); }
    void go() {                                              // the next thing that has to be shown, or the road
        stopNow = false;
        if (t.notes.empty()) { to(t.here >= 0 ? STOP : t.over ? POINTS : ROAD); clock_ = 0; return; }
        const WgNote& n = t.notes.front();
        if (n.kind == WgNote::STONE) { stone = n.stone; beep(330, 330, .3f); beep(294, 294, .5f, .08f, .32f); to(STONE); return; }
        if (n.kind == WgNote::THERE) { won(); return; }
        if (n.kind == WgNote::STOP) { ate = looked = false; std::fill_n(bought, (int)WG_WARES, 0); beep(520, 520, .1f); beep(660, 660, .16f, .08f, .11f); }
        else if (n.kind == WgNote::DIED) play({ { 60, 1.5f }, { 60, 1 }, { 60, .5f }, { 60, 1.5f }, { 63, 1 }, { 62, .5f }, { 62, 1 }, { 60, .5f }, { 60, 1 }, { 59, .5f }, { 60, 2 } });
        else if (n.kind == WgNote::TURNED) { sfx(900, 300, .7f, .12f, WV_NOISE); play({ { 60, 1 }, { 59, 1 }, { 58, 1 }, { 57, 3 } }); }
        else beep(440, 440, .08f);
        to(NOTE);
    }
    void noted() {                                           // the front note has been read
        const WgNote n = t.notes.front(); t.notes.pop_front();
        if (n.kind == WgNote::DIED || n.kind == WgNote::TURNED) { stone = n.stone; ofTrip = n.kind == WgNote::TURNED; typed.clear(); to(EPITAPH); return; }
        go();
    }
    void chisel() {
        stone.line = trim(typed); if (stone.line.empty()) stone.line = ofTrip ? "WE WERE NOT THERE YET" : "ASK DAD"; GS.wgGraves.push_back(stone); if ((int)GS.wgGraves.size() > WG_GRAVES) GS.wgGraves.erase(GS.wgGraves.begin()); saveState();
        for (int i = 0; i < 5; i++) sfx(1800, 700, .05f, .1f, WV_NOISE, i * .13f); if (!ofTrip) { go(); return; } helperEvent("wagon", "turned"); song.clear(); to(POINTS);
    }
    void won() { t.notes.clear(); const int p = t.score(); record = p > GS.wgBest; GS.wgBest = std::max(GS.wgBest, p); GS.wgWins++; saveState(); helperEvent("wagon", "won"); to(POINTS); play({ { 60, .5f }, { 60, .5f }, { 60, .5f }, { 64, 1 }, { 67, 1 }, { 64, .5f }, { 67, .5f }, { 72, 2 }, { 71, .5f }, { 72, .5f }, { 74, .5f }, { 76, 3 } }); }

    // ---- the parts of a page
    bool goOn() const {                                      // a click, Enter or Space
        if (!act_ || pageT < .3f) return false; if (IN_.press && IN_.mx >= 0) return true;
        for (int k : IN_.keys) if (k == VK_RETURN || k == VK_SPACE) return true; return false;
    }
    static void panel(int y) { fillB(0, y, WG_W, WG_H - y, 0x101018); fillB(0, y, WG_W, 1, 0xD8C890); }
    int say(int x, int y, const str& s, u32 c = 0xF0F0E8, int wide = 304) { for (auto& l : wrapText(UI(), s, wide)) { ut(x, y, l, c); y += LINE; } return y; }
    static void hint(const str& s) { ut(WG_W - 8 - textW(UI(), s), WG_H - 14, s, 0x908C80); }
    // rows with numbers. The one that was chosen, or -1. off: rows that can not be chosen
    int menu(int x, int y, int wide, int cols, const std::vector<str>& v, u32 off = 0) {
        const int n = (int)v.size(), per = (n + cols - 1) / cols; int hit = -1;
        if (act_) {
            if (keyHit(VK_DOWN)) sel = (sel + 1) % n; if (keyHit(VK_UP)) sel = (sel + n - 1) % n; if (cols > 1 && keyHit(VK_RIGHT) && sel + per < n) sel += per; if (cols > 1 && keyHit(VK_LEFT) && sel >= per) sel -= per;
            for (char c : IN_.ch) if (c >= '1' && c < '1' + n) hit = c - '1'; if (pageT > .25f && keyHit(VK_RETURN)) hit = sel;
        }
        for (int i = 0; i < n; i++) {
            const Box r = { x + i / per * wide, y + i % per * LINE, wide - 4, LINE }; const bool no = off >> i & 1; if (hot(r) && act_) { sel = i; if (IN_.press && pageT > .15f) hit = i; }
            if (i == sel) fillB(r.x, r.y, r.w, r.h, 0x384890); ut(r.x + 4, r.y + 1, num(i + 1), 0xF0C850); ut(r.x + 16, r.y + 1, fitText(UI(), v[i], wide - 22), no ? 0x787870 : 0xF8F8F0);
        }
        if (hit >= 0 && off >> hit & 1) { beep(180, 150, .12f); hit = -1; } if (hit >= 0) { IN_.press = false; IN_.ch.clear(); sClick(); } return hit;
    }
    static void bar(int x, int y, int wide, float v, u32 c) { fillB(x, y, wide, 7, 0x383840); fillB(x + 1, y + 1, (int)((wide - 2) * sat(v)), 5, v < .25f && fmodf((float)(g_now / 1000), .6f) < .3f ? 0xF8F8F8 : c); }
    str clockText() const { const int h12 = (t.hour + 11) % 12 + 1; return "Day " + num(t.day) + ", " + num(h12) + (t.hour >= 12 ? " PM" : " AM"); }
    void things(int y) {                                     // what is left, in two lines
        const struct { const char* s; int n; } V[] = { { "Gas", (int)t.gas }, { "Snacks", (int)t.snacks }, { "Patience", (int)t.patience }, { "Underwear", t.underwear }, { "Tires", t.tires } }; int x = 8;
        for (auto& v : V) { x = ut(x, y, v.s, 0xA8A498) + 4; x = ut(x, y, num(v.n), v.n ? 0xF8F8F0 : 0xF86050, true) + 9; }
    }
    void bubble(int x, int y, const str& s) { const int tw = textW(UI(), s) + 10; x = clampv(x - tw / 2, 2, WG_W - tw - 2); fillB(x + 1, y, tw - 2, 17, 0x101010); fillB(x, y + 1, tw, 15, 0x101010); fillB(x + 1, y + 1, tw - 2, 15, 0xFFFFFF); ut(x + 5, y + 3, s, 0x101010); for (int i = 0; i < 5; i++) { fillB(x + tw / 2 - 2, y + 16 + i, 6 - i, 1, 0x101010); if (i < 4) fillB(x + tw / 2 - 1, y + 15 + i, 4 - i, 1, 0xFFFFFF); } }

    // ---- the pages
    void drawTitle() {
        const WgLand l = wgLand(1500); wgSky(l, 1, time * 9); wgHills(time * 3, 46, 80, 40, 0x885068, 0xB06870, 21); fillB(0, 78, WG_W, WG_H - 78, 0xB87850); wgHills(time * 14, 70, 96, 22, 0x9C5C44, 0xC07850, 22);
        for (int i = (int)(time * 40 / 130); i < (int)(time * 40 / 130) + 4; i++) wgCactus((int)(i * 130 - time * 40) + 40, 108, 1);
        fillB(0, 106, WG_W, 62, 0x58505C); fillB(0, 106, WG_W, 2, 0xD8B890); for (int x = -(int)(time * 110) % 60; x < WG_W; x += 60) fillB(x, 154, 34, 3, 0xF0D060); WgCar c; c.k = 2; c.roll = time * 7; c.bounce = fmodf(time, .5f) < .1f; wgWagon(54, 158, c);
        fillB(0, 168, WG_W, 32, 0x101018); const char* const NAME = "THE WAGON QUEEN"; const int nw = wgWide(NAME, 4); wgLetters(160 - nw / 2 + 2, 10, NAME, 0x401830, 4); wgLetters(160 - nw / 2, 8, NAME, 0xF8E8A0, 4);
        auto mid = [](int y, const str& s, u32 k) { ut(160 - textW(UI(), s) / 2, y, s, k); }; mid(172, "2,000 miles to Gravyland. Dad knows the way.", 0xF0F0E8); if (fmodf(time, 1.2f) < .85f) mid(185, "Press Enter or click", 0xF0C850);
        if (goOn()) begin();
    }
    void drawJob() {
        wgStopPicture(0, t, time); panel(WG_PH); ut(8, 113, "What does Dad do when he is not on vacation?", 0xF0C850); const int n = menu(8, 128, 304, 1, { WG_JOBS[0].name, WG_JOBS[1].name, WG_JOBS[2].name });
        ut(8, 172, WG_JOBS[sel].line, 0xD0D0C8); ut(8, 185, "Points at the end: x " + num(WG_JOBS[sel].factor), 0x908C80); if (n >= 0) { start_ = n; to(NAMES); }
    }
    void drawNames() {
        wgStopPicture(0, t, time); panel(WG_PH); ut(8, 113, "Dad drives. Who else is in the car?", 0xF0C850); static const char* const SEAT[] = { "In front", "Behind Dad", "The hump", "The way back" };
        for (int i = 0; i < 4; i++) {
            const Box r = { 8, 129 + i * 14, 230, 13 }; if (IN_.press && hot(r)) focus = i; if (focus == i) fillB(r.x, r.y, r.w, r.h, 0x384890); ut(r.x + 4, r.y + 1, SEAT[i], 0xA8A498);
            if (act_ && focus == i && !IN_.ch.empty()) { if (!touched[i] && IN_.ch[0] >= 32) names[i].clear(); touched[i] = true; typeIn(names[i], 21); } ut(r.x + 78, r.y + 1, names[i] + (focus == i && fmodf(time, .8f) < .5f ? "_" : ""), 0xF8F8F0);
        }
        hint("Type a name, Enter goes on"); if (!act_) return; if (keyHit(VK_UP)) focus = (focus + 3) % 4; if (keyHit(VK_DOWN) || keyHit(VK_TAB)) focus = (focus + 1) % 4;
        if (pageT > .2f && keyHit(VK_RETURN)) { sClick(); if (trim(names[focus]).empty()) names[focus] = WG_NAMES[focus][DR.i(6)]; if (++focus > 3) { focus = 0; for (int i = 0; i < 4; i++) if (trim(names[i]).empty()) names[i] = WG_NAMES[i][0]; leaveHome(); } }
    }
    void drawShop() {
        fillB(0, 0, WG_W, WG_H, 0x182818); for (int x = 0; x < WG_W; x += 20) { fillB(x, 0, 10, 14, 0xD83830); fillB(x + 10, 0, 10, 14, 0xF0F0E8); disc(x + 5.f, 14, 5, 3, 0xD83830); disc(x + 15.f, 14, 5, 3, 0xF0F0E8); }
        ut(8, 22, t.here > 0 ? fitText(UIB(), WG_STOPS[t.here].name, 190) : "Before you leave", 0xF0C850, true); const str cash = "$" + num(t.cash); ut(312 - textW(UIB(), cash), 22, cash, 0xA0F090, true); ut(150, 40, "in the car", 0x90A890); ut(222, 40, "price", 0x90A890);
        int buy = -1, back = -1;
        if (act_) { if (keyHit(VK_DOWN)) sel = (sel + 1) % WG_WARES; if (keyHit(VK_UP)) sel = (sel + WG_WARES - 1) % WG_WARES; if (keyHit(VK_RIGHT) || keyHit(VK_RETURN)) buy = sel; if (keyHit(VK_LEFT)) back = sel; for (char c : IN_.ch) if (c >= '1' && c < '1' + WG_WARES) buy = sel = c - '1'; }
        for (int i = 0; i < WG_WARES; i++) {
            const WgWare& q = WG_SHOP[i]; const int y = 55 + i * 18; const Box r = { 6, y, 308, 17 }, plus = { 290, y + 2, 20, 13 }, minus = { 268, y + 2, 20, 13 }; if (hot(r)) sel = i; if (i == sel) fillB(r.x, r.y, r.w, r.h, 0x2C5038);
            ut(12, y + 3, num(i + 1), 0xF0C850); ut(26, y + 3, q.name, 0xF8F8F0); ut(150, y + 3, num(t.owned(i)) + " " + q.unit, t.owned(i) ? 0xF8F8F0 : 0xF86050); ut(208, y + 3, "$" + num(t.price(i)) + " for " + num(q.step), 0xD0D0C8);
            for (int k = 0; k < 2; k++) { const Box z = k ? plus : minus; const bool can = k ? t.cash >= t.price(i) && t.owned(i) + q.step <= q.most : bought[i] > 0; wgRect(z.x, z.y, z.w, z.h, can ? hot(z) ? 0xF0C850 : 0xC8C8B8 : 0x506050, 0x101010); const u32 ink = can ? 0x101010 : 0x384838; fillB(z.x + 7, z.y + 6, 6, 1, ink); if (k) fillB(z.x + 9, z.y + 4, 2, 5, ink); if (IN_.press && hot(z)) (k ? buy : back) = i; }
        }
        if (buy >= 0) { if (t.buy(buy)) { bought[buy]++; beep(880, 1100, .05f); } else beep(180, 150, .12f); }
        if (back >= 0) { if (bought[back] > 0) { bought[back]--; t.cash += t.price(back); float whole; float& a = t.amount(back, whole); a -= WG_SHOP[back].step; if (back == WS_TIRES) t.tires = (int)a; if (back == WS_UNDERWEAR) t.underwear = (int)a; beep(700, 500, .05f); } else beep(180, 150, .12f); }
        ut(8, 152, WG_SHOP[sel].say, 0xC8D8C0); const Box done = { 226, 174, 86, 18 }; wgRect(done.x, done.y, done.w, done.h, hot(done) ? 0xF0C850 : 0xC8C8B8, 0x101010); ut(done.x + 43 - textW(UI(), "That is all") / 2, done.y + 4, "That is all", 0x101010); ut(8, 178, "Right buys, Left puts back, Space is done", 0x90A890);
        if (act_ && ((IN_.press && hot(done)) || keyHit(VK_SPACE) || keyHit(VK_ESCAPE))) { sClick(); to(STOP); }
    }
    void drawStop() {
        const int here = t.here; if (here >= 0) wgStopPicture(here, t, time); else wgOnRoad(t, scroll, time, false); panel(WG_PH);
        ut(8, 112, here >= 0 ? WG_STOPS[here].name : "At the side of the road", 0xF0C850, true); const str r = clockText() + "   $" + num(t.cash); ut(312 - textW(UI(), r), 112, r, 0xA8A498);
        std::vector<str> v; std::vector<int> id; u32 off = 0; auto row = [&](int i, const str& s, bool can = true) { if (!can) off |= 1u << v.size(); v.push_back(s); id.push_back(i); };
        enum { DRIVE, BUY, EAT, LOOK, PEOPLE, SPEED, FOOD, REST, TRASH };
        row(DRIVE, here ? "Drive on" : "Leave"); if (here >= 0 && WG_STOPS[here].price) row(BUY, "Buy things"); if (here >= 0 && WG_STOPS[here].buffet) row(EAT, ate ? "You are not allowed back in" : "The buffet, $6", !ate && t.cash >= WgBuffet::PRICE);
        row(PEOPLE, "How is everybody?"); row(SPEED, "Speed: " + str(WG_PACENAME[t.pace])); row(FOOD, "Snacks"); if (here != 0) row(REST, "Rest for 4 hours"); if (here >= 0) { row(LOOK, "Look around"); row(TRASH, "Ask the trash can"); }
        const int n = menu(8, 127, 154, 2, v, off); if (act_ && n < 0 && here < 0 && keyHit(VK_ESCAPE)) { go(); return; } if (n < 0) return;
        switch (id[n]) {
        case DRIVE: if (here >= 0) t.leave(); if (t.notes.empty()) { to(ROAD); clock_ = 0; beep(90, 140, .5f, .07f); sfx(200, 700, .5f, .08f, WV_NOISE); } else go(); break;
        case BUY: to(SHOP); break; case PEOPLE: to(FAMILY); break; case SPEED: to(PACE); sel = t.pace; break; case FOOD: to(SNACKS); sel = t.eat; break;
        case EAT: ate = true; t.cash -= WgBuffet::PRICE; b.reset(new WgBuffet(DR.next())); to(BUFFET); break;
        case REST: t.rest(); tell("Everybody lies down. The hood is warm. Dad does not lie down, he looks at the engine from various sides."); break;
        case LOOK: if (!looked) { looked = true; t.mood(2); } tell(WG_STOPS[here].look); break;
        case TRASH: { static int last = -1; int k; do k = DR.i((int)(sizeof WG_BINNY / sizeof *WG_BINNY)); while (k == last); last = k; sfx(1900, 1500, .09f, .05f, WV_FM); sfx(640, 560, .16f, .06f, WV_FM); tell("The trash can says: \"" + str(WG_BINNY[k]) + "\""); break; }
        }
    }
    void tell(const str& s) { result = s; to(RESULT); }
    void drawChoice(const char* q, const char* const* names_, const char* const* what, int& value) {
        if (t.here >= 0) wgStopPicture(t.here, t, time); else wgOnRoad(t, scroll, time, false); panel(WG_PH); ut(8, 113, q, 0xF0C850); const int n = menu(8, 130, 304, 1, { names_[0], names_[1], names_[2] }); ut(8, 180, what[sel], 0xA8A498);
        if (n >= 0) { value = n; to(STOP); } else if (act_ && keyHit(VK_ESCAPE)) to(STOP);
    }
    void drawFamily() {
        fillB(0, 0, WG_W, WG_H, 0x182038); ut(8, 8, "How is everybody?", 0xF0C850, true); ut(200, 8, "Morale", 0xA8A498); bar(240, 11, 72, t.morale / 100, 0x60C860);
        for (int i = 0; i < WG_FAMILY; i++) {
            const WgPerson& p = t.who[i]; const int y = 26 + i * 30; wgFace(10, y, i, p); ut(44, y + 1, p.name, 0xF8F8F0, true); str s = i == 0 ? str("knows the way") : !p.alive ? str("is no longer in the car") : p.ill ? "has " + str(WG_ILLS[p.ill].name) : p.hp > 75 ? str("is fine") : p.hp > 45 ? str("is all right") : p.hp > 20 ? str("is looking at nothing") : str("does not complain anymore");
            ut(44, y + 14, s, p.ill && p.alive ? 0xC8E868 : 0xA8A498); if (i && p.alive) bar(240, y + 6, 72, p.hp / 100, p.hp > 45 ? 0x60C860 : 0xE8A030);
        }
        things(180); if (goOn() || (act_ && keyHit(VK_ESCAPE))) to(STOP);
    }
    void drawNote() {
        const WgNote& n = t.notes.front(); const bool ask = n.kind == WgNote::ASK, stop = n.kind == WgNote::STOP;
        if (n.kind == WgNote::TURNED) wgTurned(t, time); else if (stop || t.here >= 0) wgStopPicture(stop ? n.stop : t.here, t, time); else wgOnRoad(t, scroll, time, false); panel(WG_PH);
        if (stop) { ut(8, 115, "Mile " + num(WG_STOPS[n.stop].mile), 0xA8A498); ut(8, 131, WG_STOPS[n.stop].name, 0xF0C850, true); say(8, 149, WG_STOPS[n.stop].line); hint("Enter"); if (goOn()) noted(); return; }
        const int y = say(8, 113, n.text, n.kind == WgNote::DIED ? 0xF8A090 : 0xF0F0E8) + 3; if (!ask) { hint("Enter"); if (goOn()) noted(); return; }
        if (!*n.ev->opts[0].label) { hint("Enter"); if (goOn()) answer(0); return; }
        std::vector<str> v; u32 off = 0; for (auto& o : n.ev->opts) { if (!t.can(o)) off |= 1u << v.size(); v.push_back(t.say(o.label, n.who, n.other)); } const int k = menu(8, y, 304, 1, v, off); if (k >= 0) answer(k);
    }
    void answer(int k) { const str s = t.answer(k); if (s.empty()) go(); else tell(s); }
    void drawResult() { if (t.here >= 0) wgStopPicture(t.here, t, time); else wgOnRoad(t, scroll, time, false); panel(WG_PH); say(8, 114, result); hint("Enter"); if (goOn()) go(); }
    void drawRoad(float dt) {
        if (act_) {
            scroll += dt * (110 + t.pace * 34); clock_ += dt; puff -= dt; if (puff <= 0) { puff = .28f; sfx(70.f + t.pace * 8, 60, .07f, .035f, WV_SAW); } if (goOn() || keyHit(VK_ESCAPE)) stopNow = true;
            if (clock_ >= HOUR) { clock_ = 0; t.drive(); for (int i = 0, last = -1; i < t.barks; i++) { int q = t.someone(last); last = q; bark.push_back({ WG_BARKS[DR.i((int)(sizeof WG_BARKS / sizeof *WG_BARKS))], q, .25f * i }); beep(620.f + q * 90, 760.f + q * 90, .07f, .05f, .25f * i); beep(760.f + q * 90, 560.f + q * 90, .09f, .05f, .25f * i + .07f); } if (!t.notes.empty()) { bark.clear(); drawTheRoad(); go(); return; } if (stopNow) { stopNow = false; bark.clear(); to(STOP); return; } }
        }
        drawTheRoad(); for (size_t i = 0; i < bark.size();) { bark[i].t -= act_ ? dt : 0; if (bark[i].t < -HOUR) { bark.erase(bark.begin() + i); continue; } if (bark[i].t < 0) { static const int AT[] = { 0, 150, 138, 124, 112 }; bubble(AT[bark[i].who], 8 + (int)(bark[i].who % 3) * 13, bark[i].s); } i++; }
    }
    void drawTheRoad() {
        wgOnRoad(t, scroll, time, true); panel(WG_PH); ut(8, 113, clockText(), 0xF0C850, true); const str r = "$" + num(t.cash); ut(312 - textW(UI(), r), 113, r, 0xA0F090); ut(120, 113, num((int)t.miles) + " miles", 0xF0F0E8);
        ut(8, 129, num(t.toGo()) + " to " + WG_STOPS[t.next].name, 0xD0D0C8); ut(200, 129, "Morale", 0xA8A498); bar(240, 132, 72, t.morale / 100, t.morale > 45 ? 0x60C860 : 0xE8A030); things(146);
        fillB(8, 168, 304, 1, 0x686878); for (int i = 0; i < WG_NSTOP; i++) disc(8 + 304.f * WG_STOPS[i].mile / WG_ALL, 168, 2, 2, WG_STOPS[i].mile <= t.miles ? 0xF0C850 : 0x9090A0); const int x = 8 + (int)(304 * t.miles / WG_ALL); fillB(x - 5, 161, 10, 4, 0x6C9C48); fillB(x - 4, 159, 6, 2, 0x98C468); dot1(x - 3, 165, 0xF0F0F0); dot1(x + 3, 165, 0xF0F0F0);
        ut(8, 182, stopNow ? "Dad is looking for a good place to stop." : WG_PACENAME[t.pace], 0x908C80); if (!stopNow) hint("Space stops");
    }
    void drawBuffet(float dt) {
        if (act_ && pageT > 1.2f) {
            static float kx = 160, ky = 100; static int px_ = 0, py_ = 0; if (pageT < 1.3f) { kx = 160; ky = 100; } if (IN_.mx >= 0 && (IN_.mx != px_ || IN_.my != py_)) { kx = (float)(px_ = IN_.mx); ky = (float)(py_ = IN_.my); }
            bool grab = IN_.press; const float v = 190 * dt; if (HELD[VK_LEFT]) kx -= v; if (HELD[VK_RIGHT]) kx += v; if (HELD[VK_UP]) ky -= v; if (HELD[VK_DOWN]) ky += v; if (keyHit(VK_SPACE) || keyHit(VK_RETURN)) grab = true; kx = clampv(kx, 6.f, 314.f); ky = clampv(ky, 50.f, 156.f);
            const int man = b->man, e = b->step(dt, kx, ky, grab); if (man != b->man && b->man == WgBuffet::RUSTLES) sfx(3000, 1800, .3f, .09f, WV_NOISE);
            if (e == WgBuffet::GOT) beep(700, 1000, .06f); else if (e == WgBuffet::BAD) { beep(300, 220, .12f); sfx(400, 200, .1f, .06f, WV_NOISE); } else if (e == WgBuffet::CAUGHT) { sErr(); } else if (e == WgBuffet::MISSED) sfx(2400, 1800, .03f, .06f, WV_FM);
            if (b->done()) { const str s = b->finish(t); b.reset(); tell(s); drawResult(); return; }
        }
        wgBuffetPicture(*b, time); g_cursor = 0; ut(8, 168, "Time " + num(std::max(0, (int)ceilf(b->SECONDS - b->t))), 0xF0C850, true); ut(70, 168, num((int)b->lb) + " lb", 0xF8F8F0, true); if (b->caught) ut(120, 168, "Fine $" + num(b->caught * (int)WgBuffet::FINE), 0xF86050, true);
        ut(8, 183, b->man == WgBuffet::LOOKS ? "He is looking. Hold still." : b->man == WgBuffet::RUSTLES ? "The newspaper moves..." : "Grab what goes by. Green things are green.", b->man == WgBuffet::LOOKS ? 0xF86050 : 0xD0D0C8); if (pageT < 1.2f) { wgRect(100, 84, 120, 28, 0xF0E8D0, 0x101010); ut(160 - textW(UIB(), "ALL YOU CAN") / 2, 92, "ALL YOU CAN", 0xA01818, true); }
    }
    void drawEpitaph() {
        if (act_) { typeIn(typed, EPI); for (char& c : typed) c = (char)toupper((unsigned char)c); } wgStone(stone, typed, true, time); ut(8, 184, "What should be on it?", 0xF0C850); hint("Type, then Enter"); if (act_ && pageT > .4f && keyHit(VK_RETURN)) chisel();
    }
    void drawPoints() {
        if (t.won) {
            wgStopPicture(WG_NSTOP - 1, t, time); panel(88); ut(8, 92, record ? "YOU ARE THERE! It is a record." : "YOU ARE THERE!", 0xF0C850, true); int y = 106; for (auto& l : t.points()) { ut(8, y, l.what, 0xD0D0C8); const str s = num(l.points); ut(180 - textW(UI(), s), y, s, 0xF8F8F0); y += 13; }
            ut(196, 106, str(WG_JOBS[t.job].name) + ":", 0xA8A498); ut(196, 119, "times " + num(WG_JOBS[t.job].factor), 0xF8F8F0); ut(196, 138, "Points", 0xA8A498); text(face(TF_UI, 24, true), 196, 150, num(t.score()), 0xF0C850); ut(8, 186, "The line for the fountain is 3 hours. Everybody has to go.", 0x908C80);
        } else {
            wgTurned(t, time); panel(WG_PH); ut(8, 113, "You are not there yet.", 0xF0C850, true); say(8, 129, "You got " + num((int)t.miles) + " of 2,000 miles, in " + num(t.day) + (t.day == 1 ? " day." : " days.") + " The way back is quiet and takes no time at all. The stone stays where it is. You will pass it again."); if (GS.wgBest) ut(8, 178, "Best: " + num(GS.wgBest), 0xA8A498);
        }
        if (pageT > 1) hint("Enter"); if (pageT > 1 && goOn()) to(TITLE);
    }
    void run(Box c, bool act) override {
        const float dt = std::min(g_dt, .1f); act_ = act; int nx; at_ = { c.x, c.y + 20, WG_W * 2, WG_H * 2 }; auto me = [] { return findW<WagonWin>(); };
        if (barWord(c.x + 2, c.y + 1, "Game", nx)) openMenu(c.x + 2, c.y + 19, { { "New vacation (F2)", [me] { if (auto* m = me()) m->begin(); } }, { "-" }, { "Close", [me] { if (auto* m = me()) m->dead = true; } } });
        helpWord(nx, c.y + 1, "wagon", "The Wagon Queen", "Get the family to Gravyland, 2,000 miles away. Dad drives.\n\nBuy gas, snacks, patience and clean underwear. Every \"are we there yet?\" takes patience. When it is gone, it takes morale. When that is gone, Dad really does turn the car around.\n\nChoose with the numbers, the arrows and Enter, or the mouse. Space stops the car.\n\nAt the buffet, grab food with a click or Space, but not while the man is looking.", nx);
        if (act) { time += dt; pageT += dt; speaker(dt); if (keyHit(VK_F2)) begin(); }
        const Inp real = IN_; const bool in = hot(at_); IN_.mx = in ? (real.mx - at_.x) / 2 : -1; IN_.my = in ? (real.my - at_.y) / 2 : -1; if (!in || !act) IN_.press = false;
        Surf s = { px.data(), WG_W, WG_H, { 0, 0, WG_W, WG_H } }, *was = SF; SF = &s;
        switch (page) {
        case TITLE: drawTitle(); break; case JOB: drawJob(); break; case NAMES: drawNames(); break; case SHOP: drawShop(); break; case STOP: drawStop(); break; case ROAD: drawRoad(dt); break;
        case PACE: { static const char* const WHAT[] = { "45 miles an hour. She needs more patience than gas.", "55 miles an hour. Dad calls that slow.", "68 miles an hour. More gas, more things that happen." }; drawChoice("How fast?", WG_PACENAME, WHAT, t.pace); break; }
        case SNACKS: { static const char* const WHAT[] = { "Everybody is happy and there are crumbs.", "It is fair. Nobody likes it.", "They look out of the window at other people's food." }; drawChoice("What do they get?", WG_EATNAME, WHAT, t.eat); break; }
        case FAMILY: drawFamily(); break; case NOTE: drawNote(); break; case RESULT: drawResult(); break; case BUFFET: drawBuffet(dt); break; case EPITAPH: drawEpitaph(); break; case POINTS: drawPoints(); break;
        case STONE: wgStone(stone, stone.line, false, time); hint("Enter"); if (goOn()) noted(); break;
        }
        SF = was; if (act) IN_.ch.clear(); { std::vector<int> left = IN_.keys; const str ch = IN_.ch; IN_ = real; IN_.keys = left; IN_.ch = ch; }
        const Box q = meet(at_, SF->c); for (int y = q.y; y < q.y + q.h; y++) { const u32* from = &px[(size_t)((y - at_.y) / 2) * WG_W]; u32* o = SF->p + (size_t)y * SF->w; for (int x = q.x; x < q.x + q.w; x++) o[x] = from[(x - at_.x) / 2]; }
        if (!act) ditherB(at_.x, at_.y, at_.w, at_.h, 0);
    }
};
