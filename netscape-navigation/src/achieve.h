// achieve.h - achievements: what a game calls, the popup, the window with all of them, and keeping Steam up to date.
// The list is in achieve_list.h. Everything is remembered in doorways97.sav first, so it also works without Steam; what Steam has not
// heard yet it is told as soon as it is there, and what was earned on another computer comes back from it.
#pragma once
#include "achieve_list.h"
#include "steam.h"

static struct {
    std::vector<int> queue; double since = 0;                // popups that wait, the first one is on the screen since then
    bool quiet = false;                                      // no popups: the self test plays games all day
    bool told[ACH_COUNT] = {}, asked[ACH_COUNT] = {}, store = false; int stat[ACH_COUNT] = {}; double next = 0;   // what Steam knows
} ACH;

static AchSave& achOf(int a) { return GS.ach[ACH_ROWS[a].id]; }
static bool achieved(int a) { const auto it = GS.ach.find(ACH_ROWS[a].id); return it != GS.ach.end() && it->second.when; }
static int achieveHas(int a) { const auto it = GS.ach.find(ACH_ROWS[a].id); return it == GS.ach.end() ? 0 : it->second.n; }
static int achievedAll() { int n = 0; for (int a = 0; a < ACH_COUNT; a++) n += achieved(a); return n; }

// ---- the two things a game needs. Both can be called as often as one likes
static void achieve(Ach a) {
    if (achieved(a)) return;
    AchSave& s = achOf(a); s.when = (long long)time(0); s.n = std::max(s.n, ACH_ROWS[a].goal);
    ACH.next = 0; if (!ACH.quiet) ACH.queue.push_back(a); saveState();
}
static void achieveCount(Ach a, int n) {                     // so many of them now. It may go down again
    const int goal = ACH_ROWS[a].goal; if (achieved(a) || achieveHas(a) == n) return;
    achOf(a).n = clampv(n, 0, goal); if (n >= goal) { achieve(a); return; }
    if (n > 0) STEAM.progress(ACH_ROWS[a].id, n, goal); ACH.next = 0; saveState();
}

// ---- Steam. Once a second at most, and only while there is something it has not confirmed
static str achStat(int a) { return "STAT" + str(ACH_ROWS[a].id + 3); }   // ACH_WL_THREE_WINS counts in STAT_WL_THREE_WINS
static void achieveSync(double now) {
    if (!STEAM.on) return;
    STEAM.frame(); if (now < ACH.next) return; ACH.next = now + 1000;
    for (int a = 0; a < ACH_COUNT; a++) {
        const char* id = ACH_ROWS[a].id; bool there = false;
        if (!ACH.asked[a] && STEAM.unlocked(id, there)) {
            ACH.asked[a] = true; ACH.told[a] = there;
            if (there && !achieved(a)) { AchSave& s = achOf(a); s.when = (long long)time(0); s.n = ACH_ROWS[a].goal; saveState(); }   // no popup: that was long ago
        }
        if (!ACH.asked[a]) continue;
        if (ACH_ROWS[a].goal && ACH.stat[a] != achieveHas(a) && STEAM.stat(achStat(a).c_str(), achieveHas(a))) { ACH.stat[a] = achieveHas(a); ACH.store = true; }
        if (achieved(a) && !ACH.told[a] && STEAM.unlock(id)) ACH.told[a] = ACH.store = true;
    }
    if (ACH.store && STEAM.store()) ACH.store = false;
}
static bool achieveStart(const std::wstring& dir) { return STEAM.start(dir, STEAM_APP_ID); }   // false: Steam starts the game again

// ---- pictures
// The icon of its game. Without color while nobody has earned it
static void achIcon(int a, bool got, int X, int Y) {
    const u32* p = ico98(ACH_ROWS[a].game); if (!p) return;
    for (int i = 0; i < 1024; i++) {
        u32 c = p[i]; if (c == INO) continue;
        if (!got) { const int l = ((c >> 16 & 255) * 3 + (c >> 8 & 255) * 6 + (c & 255)) / 10; c = l < 50 ? 0x707070 : l < 110 ? 0x989898 : l < 200 ? 0xC0C0C0 : 0xE8E8E8; }
        dot1(X + i % 32, Y + i / 32, c);
    }
}
static str achWhen(long long when) {
    static const char* const M[] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
    const time_t t = (time_t)when; const tm* d = localtime(&t); return d ? str(M[d->tm_mon]) + " " + num(d->tm_mday) + ", 1997" : str();
}

// ---- the popup: comes down at the top right, stays for a while, goes back up. It waits for a screen saver to end
static void achievePopup(double now, bool asleep) {
    static const int H = 48, IN_MS = 220, STAY = 5200;
    if (ACH.queue.empty() || asleep) { ACH.since = 0; return; }
    if (!ACH.since) { ACH.since = now; const float at = .12f; int i = 0; for (int n : { 72, 76, 79, 84 }) { sfx(midiHz(n), midiHz(n), i == 3 ? .7f : .25f, .11f, WV_FM, i * at); i++; } }
    const float t = (float)(now - ACH.since), k = std::min({ 1.f, t / IN_MS, (STAY - t) / IN_MS });
    if (t >= STAY) { ACH.queue.erase(ACH.queue.begin()); ACH.since = 0; return; }
    const AchRow& r = ACH_ROWS[ACH.queue[0]]; const int w = std::max(170, textW(UIB(), r.title) + 62), x = SW - w - 6, y = (int)(-H + (H + 6) * std::max(0.f, k));
    bevel(x, y, w, H, false); achIcon(ACH.queue[0], true, x + 8, y + 8);
    ut(x + 50, y + 9, "Achievement", 0x606060); ut(x + 50, y + 26, r.title, U_INK, true);
}

// ---- the window with all of them
struct AchWin : Win {
    static const int ROW = 48; int sc = 0;
    AchWin() { title = "Achievements"; icon = "trophy"; w = 470; h = 420; sizable = true; }
    void run(Box c, bool) override {
        const int n = achievedAll(); ut(c.x + 10, c.y + 10, num(n) + " of " + num((int)ACH_COUNT), U_INK, true);
        const Box bar = { c.x + 76, c.y + 7, c.w - 86, 18 }; bevel(bar.x, bar.y, bar.w, bar.h, true, U_PAPER);
        const int full = (bar.w - 6) * n / ACH_COUNT; for (int i = 0; i + 8 <= full; i += 10) fillB(bar.x + 4 + i, bar.y + 4, 8, 10, U_SEL);
        const Box a = { c.x + 4, c.y + 32, c.w - 8, c.h - 36 }; bevel(a.x, a.y, a.w, a.h, true, U_PAPER);
        if (hot(a)) sc -= IN_.wheel * ROW; scrollbar({ a.x + a.w - 18, a.y + 2, 16, a.h - 4 }, ACH_COUNT * ROW, sc, this);
        const Box in = { a.x + 2, a.y + 2, a.w - 20, a.h - 4 }; ClipTo k(in);
        for (int i = 0; i < ACH_COUNT; i++) {
            const int y = in.y + i * ROW - sc; if (y > in.y + in.h || y < in.y - ROW) continue;
            const AchRow& r = ACH_ROWS[i]; const bool got = achieved(i); const u32 ink = got ? U_INK : 0x808080;
            achIcon(i, got, in.x + 8, y + 8); ut(in.x + 50, y + 10, r.title, ink, true); ut(in.x + 50, y + 27, fitText(UI(), r.how, in.w - 58), ink);
            const str side = got ? achWhen(achOf(i).when) : r.goal ? num(achieveHas(i)) + " of " + num(r.goal) : str();
            ut(in.x + in.w - 8 - textW(UI(), side), y + 10, side, 0x808080); if (i + 1 < ACH_COUNT) fillB(in.x + 6, y + ROW - 1, in.w - 12, 1, 0xD8D8D8);
        }
    }
};
