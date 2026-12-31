// quarter.h - After-Life (its first name was Quarter-Life, so the files, the icon and the saved week are still called quarter), the window: keys, sounds, what he sees and how badly, the desk, and the end of the day.
// The words are in quarter_words.h, the rules in quarter_play.h and quarter_things.h, the building in quarter_level.h, his hands in quarter_hand.h,
// the desk and the magnifying glass in quarter_desk.h, the colleagues in quarter_people.h, the title in quarter_title.h. The 3D engine is quad_view.h.
#pragma once
#include "quarter_title.h"
#include "quarter_cane.h"
#include "quarter_view.h"
#include "quarter_desk.h"

struct QlArt {
    int w, h, bar; std::vector<u32> title; QlSigns signs; QlLevel level; QlCane cane; QlDeskModels things; QlTop top; HvSpr folk[QC_ALL][5], run[QC_ALL][2], toward[QC_ALL][2], away[QC_ALL][2], laugh; std::vector<u32> space;   // run: from the side. toward, away: only for those who run in corridor A a lot
 std::atomic<int> done{ 0 }; int all; double ms = 0, msLevel = 0, msFolk = 0; std::atomic<bool> ok{ false };
    static int across(float k, int size) { return (int)(k * size); }
    QlArt(int W, int H, int B) : w(W), h(H), bar(B), all(H + 160 + 20 * QC_ALL) {}
    void make() {
        const double t0 = nowMs(); const float k = h / 198.f; level.make(signs); done += 60; things.make(); top.make(); cane.make(); done += 60;
        const float kp = std::min(k, 1.2f); msLevel = nowMs() - t0;   // kp: people were small pictures then, and they are softened when they come close
        done += 40; for (int i = 0; i < QC_ALL; i++) { for (int d = 0; d < 5; d++) folk[i][d] = qlPeoplePicture(i, 0, d, across(d ? kp : std::min(k, 1.9f), 104));   /* they look at him when they talk, so the front is finer */ for (int s = 0; s < 2; s++) { run[i][s] = qlPeoplePicture(i, 1 + s, 2, across(kp, 96)); if (i == QC_SUIT || i == QC_BALD || i == QC_CURLY || i == QC_MARINE || i == QC_KEVIN) { toward[i][s] = qlPeoplePicture(i, 1 + s, 0, across(std::min(k, 1.6f), 96)); away[i][s] = qlPeoplePicture(i, 1 + s, 4, across(kp, 80)); } } done += 20; } laugh = qlPeoplePicture(QC_SUIT, 3, 0, across(std::min(k, 1.9f), 104)); msFolk = nowMs() - t0;
        // where one is after Friday: nowhere, with colored clouds
        space.resize((size_t)w * h); for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
            const float u = x / k / 264, v = y / k / 198, a = pfbm(u * 3 + 9, v * 3 + 9, 4096, 4096, 585, 5), b = pfbm(u * 5 + 30, v * 5 + 30, 4096, 4096, 586, 5), s = hashf(x, y, 587); C4 c = mixc(hex(0x04040C), hex(0x502468), smooth(.44f, .72f, a)); c = mixc(c, hex(0x186868), .8f * smooth(.48f, .74f, b)); c = mixc(c, hex(0xE89858), .7f * smooth(.60f, .78f, a) * smooth(.4f, .6f, b)); if (s > .9965f) c = mixc(c, hex(0xFFFFFF), .4f + .6f * hashf(x, y, 588)); space[(size_t)y * w + x] = bDither(satc(c), x, y);
        }
        QlTitle(w, h).make(title, done); done = all; ms = nowMs() - t0; ok = true;
    }
};
static std::shared_ptr<QlArt> qlArt(int w, int h, int bar) {   // the last one made is kept
    static std::shared_ptr<QlArt> last; if (last && last->w == w && last->h == h) return last; auto a = last = std::make_shared<QlArt>(w, h, bar);
    std::thread([a] { SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_LOWEST); a->make(); }).detach(); return a;
}

struct QuarterWin : Win {
    // Everything, the words too, is painted into a picture of 320 x 240, as on a computer without a 3D card. Each of its dots is DOT x DOT dots on the
    // desktop. While paint() and the keys run, SF is that picture and the mouse is measured in it: see Inside. A desktop that is too small gets a larger mode (modeWanted)
    // LW x LH, also called VW x VH: the picture. OW x OH: how large it is on the desktop
    static const int DOT = 2, LW = 320, LH = 240, VW = LW, VH = LH, OW = LW * DOT, OH = LH * DOT; enum Page { TITLE, CARD, GAME, REPORT, THEEND }; const float k = LH / 198.f; const int ROOM = (int)(LH * .285f); int TOP = ROOM;   // ROOM: on the desk, so much is left for the room. TOP: how much it is now, he looks up when he has a visitor on Friday
    static constexpr float WIDE = PI_ / 2, ATDESK = 1.25f, HANDS = 1.22f;   // how wide he sees while he walks, and at the desk. The hands have their own lens, so that they stay as large as they are
    Dots low, old, half, blurA, blurB; std::vector<float> glasses; std::shared_ptr<QlArt> art; std::unique_ptr<QlGame> g; QlView view; QlPainter painter; std::vector<QlPart> parts; C4 caneLight = { 1, 1, 1, 1 }; Page page = TITLE; bool paused = false, front = true; int choice = 0;   // choice: the line of the menu on the title
    // the desk. nearView: the room through the glass, it is painted again and larger. hud2: the words at the top, twice as large. found: which of the secrets, one bit each
    QlDeskView table; QlView nearView; std::vector<u32> hud2; int found = 0; float peekT[QL_SECRETS] = {}; HvSpr suitFront, suitLaugh; static const int WALL_X = 236, WALL_Y = 84;   // where the scratches are, in nearView
    std::vector<u32> fell; float beat = 0, beatAt = 0, sirenAt = 0;   // for his heart, and for the sirens on Friday
    float t = 0, pageT = 0, fade = -1, sayT = 0, thinkAt = 0, hum = 0, alarmAt = 0, ringAt = 0, snore = 0, replyT = 0; str said, by, reply; const Box at_ = { 0, 0, LW, LH }; Box out = {}; /* where the picture is on the desktop */ struct Day { int good = 0, bad = 0, left = 0, steps = 0, naps = 0, pills = 0; } days[QL_DAYS];

    QuarterWin() { title = "After-Life"; icon = "quarter"; w = OW + 8; h = OH + 48; art = qlArt(LW, LH, ROOM); low.assign((size_t)LW * LH, 0); half = blurA = blurB = low; grind(); loadWeek(); Face& F = face(TF_IMPACT, 19); QD.stamp[0] = rmWord(F, "APPROVED"); QD.stamp[1] = rmWord(F, "DENIED"); QD.base.set(QL_MUGTEXT); QD.tag[0].set("APPROVED"); QD.tag[1].set("DENIED"); for (int i = 0; i < 12; i++) QD.key[i].set(i == 9 ? "*" : i == 10 ? "0" : i == 11 ? "#" : num(i + 1)); found = GS.desk.empty() ? 0 : GS.desk[0]; }
    ~QuarterWin() { memset(HELD, 0, sizeof HELD); if (g && page == GAME) { keepDesk(); saveState(); } }
    // ---- the desk stays as it is until the week is over: the secrets, the stamp on the suit, the stamps on three things, and then five numbers for every mark
    void keepDesk() { const QlThings& T = g->desk; GS.desk = { found, g->suitInk, T.ink[QP_MUG], T.ink[QP_PILLS], T.ink[QP_PHONE] }; for (auto& m : T.marks) for (int v : { m.kind, m.x, m.y, m.a, m.b }) GS.desk.push_back(v); }
    void setDesk(int day) {
        table.M = &art->things; if (table.top.bare.empty()) table.top = art->top; table.top.clean(); QD.cap.set(QL_CAPTEXT[day]); if (!day || GS.desk.size() < 5) { GS.desk = { found, 0, 0, 0, 0 }; } auto stampOf = [](int v) { return v == QH_YES || v == QH_NO ? v : 0; };
        const auto& D = GS.desk; QlThings& T = g->desk; g->suitInk = stampOf(D[1]); T.ink[QP_MUG] = stampOf(D[2]); T.ink[QP_PILLS] = stampOf(D[3]); T.ink[QP_PHONE] = stampOf(D[4]); for (size_t i = 5; i + 4 < D.size() && T.marks.size() < QlThings::MOST; i += 5) if (D[i] > 0 && D[i] < QK_ALL) T.marks.push_back({ D[i], clampv(D[i + 1], -100, 700), clampv(D[i + 2], -100, 400), clampv(D[i + 3], -100, 700), clampv(D[i + 4], -100, 1000) });
        suitFront = art->folk[QC_SUIT][0]; suitLaugh = art->laugh; if (day >= 3 && g->suitInk) for (HvSpr* s : { &suitFront, &suitLaugh }) { const int n = s->n; for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) { u32& c = s->c[(size_t)y * n + x]; if (c >> 24 && qdInk(g->suitInk, x - n * .49f, y - n * .36f, -.35f, n / 330.f, 78)) c = 0xFF000000u | mixu(c & 0xFFFFFF, g->suitInk == QH_YES ? 0x189848 : 0xE02028, .85f); } }   // it does not come out
    }

    // ---- what is kept: the day, how many weeks, and what was done on each day
    int today() const { return GS.quarter.empty() ? 0 : clampv(GS.quarter[0], 0, QL_DAYS - 1); } int weeks() const { return GS.quarter.size() < 2 ? 0 : GS.quarter[1]; }
    void loadWeek() { for (int d = 0; d < QL_DAYS; d++) { int* p = &days[d].good; for (int i = 0; i < 6; i++) { const size_t at = 2 + (size_t)d * 6 + i; p[i] = at < GS.quarter.size() ? std::max(0, GS.quarter[at]) : 0; } } }
    void keepWeek(int day, int week) { GS.quarter = { day, week }; for (auto& d : days) for (int v : { d.good, d.bad, d.left, d.steps, d.naps, d.pills }) GS.quarter.push_back(v); saveState(); }

    void say(const str& s, float secs = 0, const str& who = "") { said = s; sayT = secs > 0 ? secs : 1.8f + s.size() * .055f; by = who; }
    bool waits() const { return paused || (!front && page == GAME); }
    void turnTo(Page p) { old = low; fade = 0; page = p; pageT = 0; while (keyHit(VK_RETURN) || keyHit(VK_SPACE)) {} memset(HELD, 0, sizeof HELD); }
    void begin(int day) { if (!day) { for (auto& d : days) d = Day(); } keepWeek(day, weeks()); paused = false; said.clear(); sayT = replyT = beat = 0; TOP = ROOM; if (g && page == GAME && day) keepDesk(); g = std::make_unique<QlGame>(&art->level, day, (u64)DR.i(1 << 30) + 1); setDesk(day); memset(peekT, 0, sizeof peekT); turnTo(CARD); for (int i = 0; i < 3; i++) sfx(98, 98, 1.6f, .10f, WV_TRI, i * .02f, .2f); }
    void go() { thinkAt = 9; turnTo(GAME); if (!g->day) helperEvent("quarter", "start"); }

    // ---- what is heard and said
    static const char* called(int who) { static const char* const N[QC_ALL] = { "DR. FENWICK", "MARGARET", "DR. OATES", "BARRY", "SOMEBODY", "THE PLUMBER", "DR. OATES, MAYBE", "AN AUDITOR", "KEVIN", "A CHICKEN" }; return N[who]; }
    static void chime() { for (int i = 0; i < 3; i++) { sfx(233, 233, .16f, .05f, WV_SQR, i * .24f, .01f, true); sfx(349, 349, .16f, .04f, WV_SAW, i * .24f, .01f, true); } }   // the loudspeaker clears its throat
    void suitSays(const str& s) { for (int i = 0; i < 3; i++) sfx(1240, 1240, .07f, .045f, WV_SINE, i * .11f); say(s, 2.4f + s.size() * .05f, "SUIT"); }
    void think(const str& s) { if (sayT < .6f || by.empty()) say(s); }
    void news() {
        for (size_t i = 0; i < g->ev.size(); i++) {
            const QlNews e = g->ev[i]; switch (e.kind) {
            case QN_LINE: chime(); say(e.s, 7, "TRAM"); break; case QN_TANNOY: chime(); say(e.s, 7.5f, "SPEAKER"); break; case QN_THINK: say(e.s, 5); break;
            case QN_VOICE: suitSays(e.s); break; case QN_EMPTY: sfx(220, 180, .22f, .09f, WV_SQR); say(e.n ? "It is full. Lucky thing." : "The box is empty. I know the feeling.", 3); break;
            case QN_HEAL: case QN_POWER: for (int j = 0; j < 8; j++) sfx(e.kind == QN_HEAL ? 900.f + 40 * j : 300.f + 60 * j, e.kind == QN_HEAL ? 960.f + 40 * j : 340.f + 60 * j, .06f, .05f, e.kind == QN_HEAL ? WV_SINE : WV_SAW, j * .065f); suitSays(pick(e.kind == QN_HEAL ? QL_SUITHEAL : QL_SUITPOWER, DR)); break;
            case QN_TALK: { const bool wet = e.n >= QC_KEVIN || e.n == QC_HAT; const float f = e.n == QC_CRAB ? 700.f : e.n == QC_KEVIN ? 90.f : e.n == QC_BUN ? 240.f : 140.f; for (int j = 0; j < 6; j++) sfx(f * DR.r(.8f, 1.25f), f * DR.r(.75f, 1.2f), .09f, .08f, wet ? WV_SAW : WV_SQR, j * .11f); say(e.s, 2.2f + e.s.size() * .05f, called(e.n)); reply = pick(QL_REPLY[e.n], DR); replyT = sayT; break; }
            case QN_STEP: sfx(420, 160, .20f, .05f, WV_NOISE, 0, .05f); break;
            case QN_CANE: sfx(900, 300, .035f, .14f, WV_NOISE); sfx(1870, 1840, .16f, .035f, WV_TRI); sfx(420, 240, .05f, .12f, WV_TRI); break;   // steel on tiles
            case QN_DOOR: sfx(70, 110, 1.4f, .13f, WV_SAW, 0, .1f); sfx(500, 260, 1.4f, .06f, WV_NOISE, 0, .1f); break; case QN_ARRIVE: sfx(160, 60, .7f, .16f, WV_NOISE); sfx(90, 40, .5f, .16f, WV_TRI); say("Here I am. Now only the walk.", 4); break;
            case QN_SUIT: say(e.s, 5.5f); achieve(ACH_QL_SUIT); break;
            // the man in the suit: his trick, his lungs, his last words
            case QN_THROW: sfx(110, 104, 2, .08f, WV_SINE, 0, .3f); sfx(1500, 420, .5f, .045f, WV_SINE, .06f); break; case QN_POOF: sfx(1300, 160, .5f, .20f, WV_NOISE); sfx(110, 45, .22f, .22f, WV_TRI); sfx(2600, 900, 1.6f, .03f, WV_NOISE, .15f, .2f); break;
            case QN_COUGH: for (float a : { 0.f, .22f, .38f }) { sfx(620, 200, .12f, .13f, WV_NOISE, a, .01f); sfx(170, 95, .11f, .08f, WV_SAW, a, .01f); } for (int j = 0; j < 9; j++) sfx(500, 160, .05f, .10f - j * .009f, WV_NOISE, .6f + j * .15f); break;   // and off he runs
            case QN_LAST: for (size_t j = 0; j < e.s.size() / 7; j++) { const float f = DR.r(82, 128); sfx(f, f * DR.r(.8f, 1.3f), DR.r(.10f, .26f), .075f, WV_SAW, j * .27f, .03f); } replyT = 0; say(e.s, g->lineTime(g->lines - 1) + .2f, QL_MAN); break;
            // the telephone, when he is in it: everything is thin and far away. And what happens on the desk
            case QN_CALL: sfx(400, 250, .08f, .12f, WV_TRI); for (size_t j = 0; j < e.s.size() / 6; j++) { const float f = DR.r(300, 460); sfx(f, f * DR.r(.8f, 1.3f), DR.r(.08f, .2f), .040f, WV_SQR, .3f + j * .25f, .03f); } replyT = 0; say(e.s, QlGame::CALLPOP, called(QC_SUIT)); break;
            case QN_CALLPOP: sfx(2400, 700, .34f, .13f, WV_NOISE); sfx(420, 260, .12f, .10f, WV_SQR); sfx(3200, 1700, 2.6f, .028f, WV_NOISE, .15f, .2f); say("(pff)", 1.2f, called(QC_SUIT)); break;
            case QN_CALLCOUGH: for (float a : { 0.f, .22f, .38f, .8f, .95f }) { sfx(1500, 700, .11f, .07f, WV_NOISE, a, .01f); sfx(420, 300, .10f, .035f, WV_SQR, a, .01f); } break;
            case QN_CALLSTEPS: for (int j = 0; j < 14; j++) { const float a = e.n ? .02f + .012f * j : .10f - .007f * j; sfx(e.n ? 700.f : 1300.f, e.n ? 180.f : 500.f, .05f, std::max(.004f, a), WV_NOISE, j * .19f); if (e.n && j > 7) sfx(160, 70, .06f, a * .6f, WV_TRI, j * .19f); } break;
            case QN_HANGUP: sfx(520, 260, .06f, .14f, WV_TRI); sfx(300, 180, .07f, .12f, WV_NOISE, .05f); break;
            case QN_KNOCK: sfx(e.n == QP_MUG ? 1900.f : 1200.f, 700, .07f, .13f, WV_TRI); sfx(420, 160, .12f, .16f, WV_NOISE); if (e.n == QP_PILLS) for (int j = 0; j < 6; j++) sfx(2600, 1500, .03f, .06f, WV_NOISE, .05f + j * .05f); else for (int j = 0; j < 4; j++) sfx(240, 520, .10f, .05f, WV_SINE, .1f + j * .13f); break;
            case QN_SET: sfx(340, 180, .05f, .13f, WV_TRI); break; case QN_TUG: sfx(1900, 900, .12f, .09f, WV_NOISE, 0, .02f); break; case QN_TEAR: for (int j = 0; j < 5; j++) sfx(3400, 1500, .05f, .10f, WV_NOISE, j * .035f); break;
            case QN_DUD: for (int j = 0; j < 4; j++) sfx(2900, 2700, .02f, .045f - j * .008f, WV_TRI, j * .13f); break; case QN_TINYPOP: sfx(2600, 1200, .10f, .06f, WV_NOISE); for (float a : { .35f, .5f }) sfx(1900, 1300, .04f, .035f, WV_SAW, a); break;
            case QN_HEART: sfx(120, 45, .14f, .34f, WV_TRI); sfx(700, 200, .06f, .15f, WV_NOISE); sfx(90, 38, 1.8f, .20f, WV_SINE, .1f, .1f); say(QL_HEART, 3.2f); break; case QN_THUD: sfx(95, 32, .5f, .42f, WV_TRI); sfx(500, 90, .22f, .22f, WV_NOISE); sfx(1500, 500, .10f, .08f, WV_NOISE, .12f); break;
            case QN_SEQUEL: for (int j = 0; j < 9; j++) { const float f = j == 8 ? 74.f : DR.r(86, 120); sfx(f, f * .92f, j == 8 ? .6f : .2f, .085f, WV_SAW, j * .29f, .03f); } say(QL_SEQUEL, 3.7f, QL_MAN); break;
            case QN_LAUGH: for (int j = 0; j < 16; j++) { const float f = (j < 3 ? 130.f : 150.f + 9 * j) * (j & 1 ? .94f : 1), a = j < 3 ? j * .36f : .75f + j * .165f; sfx(f * 1.3f, f * .75f, .13f, .13f, WV_SAW, a, .012f); sfx(1300, 700, .10f, .05f, WV_NOISE, a, .01f); } say(QL_LAUGH, 3.6f, QL_MAN); break; case QN_FLAT: sfx(988, 988, 2.9f, .07f, WV_SINE); break;
            // and everybody else, far away
            case QN_SLAM: sfx(190, 60, .16f, .07f, WV_NOISE, 0, .003f, true); break; case QN_SCREAM: { const float f = e.n == QC_BUN ? 760.f : e.n == QC_CURLY ? 560.f : 430.f; sfx(f * .8f, f * 1.35f, .22f, .035f, WV_SAW, 0, .03f, true); sfx(f * 1.35f, f * .9f, .5f, .035f, WV_SAW, .21f, .02f, true); break; }
            case QN_SHOTS: if (!e.n) { sfx(420, 40, 1.8f, .26f, WV_NOISE, 0, .01f, true); sfx(52, 26, 1.5f, .24f, WV_TRI, 0, .01f, true); } else { const int n = e.n == 1 ? 2 : DR.i(5) + 5; const float gap = e.n == 1 ? .34f : .092f; for (int j = 0; j < n; j++) { sfx(1700, 180, .13f, .085f, WV_NOISE, j * gap, .002f, true); sfx(210, 70, .08f, .07f, WV_SQR, j * gap, .002f, true); } } break;
            case QN_STUCK: sfx(260, 120, .5f, .07f, WV_SAW, 0, .1f); suitSays(pick(QL_SUITKNEES, DR)); reply = pick(QL_KNEES, DR); replyT = sayT; break; case QN_WALL: say(pick(QL_WALLS, DR), 3); break; case QN_WIPE: for (int j = 0; j < 3; j++) sfx(1700, 2300, .16f, .03f, WV_NOISE, j * .42f, .05f); think(pick(QL_WIPE, DR)); break;
            case QN_SIT: sfx(200, 110, 1.1f, .08f, WV_SAW, .3f, .3f); say("Hhhnnnnnngh.", 2.8f); break; case QN_SEATED: sfx(140, 60, .3f, .14f, WV_NOISE); if (!g->day) say("The tray at the top left has the forms. One at a time.", 6); break;
            case QN_STAMP: sfx(120, 45, .14f, .34f, WV_TRI); sfx(700, 200, .06f, .15f, WV_NOISE); break; case QN_STAPLE: sfx(1500, 500, .04f, .16f, WV_NOISE); sfx(240, 120, .08f, .16f, WV_SQR); break; case QN_TAKE: sfx(300, 180, .05f, .08f, WV_TRI); break; case QN_PAPER: sfx(3200, 1400, .22f, .06f, WV_NOISE, 0, .04f); if (!g->day && g->took == 1) say("Too small to read. The glass: right mouse button, or Space.", 6); break;
            case QN_GOOD: sfx(2600, 1300, .2f, .05f, WV_NOISE, 0, .03f); sfx(784, 784, .10f, .07f, WV_TRI, .25f); sfx(1047, 1047, .20f, .07f, WV_TRI, .35f); think(pick(QL_DONE, DR)); break; case QN_BAD: sfx(2600, 1300, .2f, .05f, WV_NOISE, 0, .03f); sfx(150, 120, .35f, .10f, WV_SQR, .25f); say("It comes back. \"" + e.s + "\"", 4.5f); break;
            case QN_PILL: for (int j = 0; j < 4; j++) sfx(2400, 1500, .03f, .07f, WV_NOISE, j * .06f); if (e.n == 2) { suitSays("Painkillers administered."); reply = QL_PILLS[2]; replyT = sayT; } else say(QL_PILLS[e.n], 3.4f); break; case QN_COFFEE: for (int j = 0; j < 3; j++) sfx(300, 500, .09f, .07f, WV_SINE, j * .2f); say(pick(QL_COFFEE, DR), 3.5f); break; case QN_CRAMP: sfx(500, 180, .4f, .08f, WV_SAW, 0, .05f); suitSays(pick(QL_SUITCRAMP, DR)); reply = pick(QL_CRAMP, DR); replyT = sayT; break;
            case QN_REACH: say(pick(QL_REACH, DR), 2.4f); break; case QN_PHONE: sfx(400, 250, .08f, .12f, WV_TRI); say(QL_PHONE[g->day], 6.5f); break; case QN_MISSED: say(pick(QL_MISSED, DR), 4); break; case QN_RING: ringAt = 0; break; case QN_WAKE: say(pick(QL_WAKE, DR), 3); break; case QN_NAP: break;
            case QN_SHAKE: sfx(55, 28, 2.4f, .40f, WV_NOISE, 0, .1f); sfx(40, 25, 2.2f, .30f, WV_SAW, 0, .2f); break; case QN_FLASH: sfx(200, 1600, .8f, .10f, WV_FM, 0, .2f); sfx(1800, 90, 1.4f, .10f, WV_SAW, .5f); break; case QN_ALARM: alarmAt = 0; break; case QN_FIVE: finish(); g->ev.clear(); return;
            }
        }
        g->ev.clear();
    }
    void finish() {
        Day& d = days[g->day]; d.good = g->good; d.bad = g->bad; d.left = g->left(); d.steps = g->steps; d.naps = g->naps; d.pills = g->pills; const bool last = g->day == QL_DAYS - 1; if (d.good == g->total() - last && !d.bad) achieve(ACH_QL_PERFECT); if (!g->took || g->slept) achieve(ACH_QL_NAP);   // nobody can finish the last form
        if (!last) for (int i = 0; i < 5; i++) sfx(880, 860, .5f, .06f, WV_FM, i * .55f); keepWeek(last ? 0 : g->day + 1, weeks() + last); keepDesk(); if (last) GS.desk = { found, 0, 0, 0, 0 }; saveState(); if (last) { achieve(ACH_QL_WEEK); helperEvent("quarter", "done"); } turnTo(REPORT);
    }
    bool seated() const { return g->phase == QlGame::DESK || g->phase == QlGame::OVER || g->phase == QlGame::DYING; }
    void sounds(float dt) {                                  // what goes on by itself
        if ((hum -= dt) <= 0) { hum = .5f; if (g->phase == QlGame::TRAM) { sfx(62, 62, .7f, .10f, WV_SAW, 0, .15f); sfx(300, 280, .7f, .03f, WV_NOISE, 0, .15f); } else sfx(120, 120, .7f, .012f, WV_SQR, 0, .15f); }
        if (g->alarm && (alarmAt -= dt) <= 0) { alarmAt = 2.4f; sfx(420, 620, .9f, .028f, WV_SAW, 0, .1f, true); sfx(620, 420, .9f, .028f, WV_SAW, .9f, .1f, true); } if (g->ringing > 0 && g->reach <= 0 && (ringAt -= dt) <= 0) { ringAt = 3; for (int i = 0; i < 14; i++) sfx(i & 1 ? 1180.f : 1420.f, i & 1 ? 1180.f : 1420.f, .06f, .055f, WV_FM, i * .07f); }
        if (g->alarm && g->day == QL_DAYS - 1 && (sirenAt -= dt) <= 0) { sirenAt = 5.6f; sfx(310, 780, 2.6f, .030f, WV_SAW, 0, .4f, true); sfx(780, 310, 2.8f, .030f, WV_SAW, 2.6f, .1f, true); for (int i = 0; i < 3; i++) sfx(185, 178, .32f, .030f, WV_SQR, 1 + i * .5f, .02f, true); }
        beat = std::max(0.f, beat - dt * 2.2f); if (g->phase == QlGame::DYING && g->fallT >= 0 && g->fallT < QlGame::FLAT && (beatAt -= dt) <= 0) { beatAt = mixf(.46f, 2.1f, g->fallT / QlGame::FLAT); beat = 1; sfx(64, 40, .15f, .38f, WV_SINE); sfx(54, 34, .16f, .28f, WV_SINE, .19f); }
        if (g->nap && (snore -= dt) <= 0) { snore = 3.4f; sfx(70, 95, 1.3f, .10f, WV_SAW, 0, .5f); sfx(500, 900, 1.1f, .04f, WV_NOISE, 1.6f, .3f); }
        if (sayT <= 0 && !g->nap && (thinkAt -= dt) <= 0) { thinkAt = DR.r(16, 28); if (g->phase == QlGame::WALK) say(pick(QL_WALK, DR)); else if (g->phase == QlGame::DESK) say(pick(QL_IDLE, DR)); }
    }
    // what is only to be seen through the glass. It has to stay in the middle for a moment
    V2 wallAt() const { return { table.plane(WALL_X / QlDeskView::ABOVE, (float)table.back).x, QlThings::BACK - (table.back * QlDeskView::ABOVE - WALL_Y) }; }
    void peek(float dt) {
        if (g->phase != QlGame::DESK || !g->lens || shut > .3f) return; const V2 wall = wallAt(); for (int i = 0; i < QL_SECRETS; i++) {
            if (!table.finds(*g, i, wall)) { peekT[i] = 0; continue; } peekT[i] += dt; if (peekT[i] < .7f || found >> i & 1) continue; found |= 1 << i; const bool all = found == (1 << QL_SECRETS) - 1; for (int j = 0; j < 4; j++) sfx(620.f + 130 * j, 640.f + 130 * j, .14f, .035f, WV_SINE, j * .09f); say(QL_PEEK[i], 4.5f); keepDesk(); if (all) { achieve(ACH_QL_SMALLPRINT); reply = QL_ALLFOUND; replyT = sayT; } }
    }
    void aimStep() {                                        // the mouse aims the next step, a click takes it. At the edge of the picture he looks further around
        QlGame& G = *g; const float u = (IN_.mx - at_.x) / (float)VW, edge = u < .08f ? 1 - u / .08f : u > .92f ? -(1 - (1 - u) / .08f) : 0; G.aiming = true; G.aim = atanf((LW * .5f - IN_.mx) / view.f); g_cursor = CU_NONE;
        if (IN_.press) { G.tapKey = true; G.tapDir = G.yaw + G.aim; } if (edge != 0 && G.ready() && G.steer == 0) G.steer = edge * .8f;
    }
    void keys() {
        auto pressed = [](int q) { bool b = false; while (keyHit(q)) b = true; return b; }; auto on = [&](int a, int b) { const bool p = pressed(a), q = pressed(b); return HELD[a] || HELD[b] || p || q; }; QlGame& G = *g;
        const bool l = on(VK_LEFT, 'A'), r = on(VK_RIGHT, 'D'), legs = pressed(VK_UP) | pressed('W') | pressed(VK_DOWN) | pressed('S'); if (legs && G.phase == QlGame::WALK && sayT <= 0) say(pick(QL_FIRST, DR), 4); G.steer = (float)l - (float)r; G.aiming = false; const bool sp = pressed(VK_SPACE), e = pressed('E'); if (pressed('G')) G.wipeKey = true; if (pressed('F')) { sfx(900, 500, .03f, .10f, WV_NOISE); say(pick(QL_TORCH, DR), 4.5f); } for (int i = 0; i < 5; i++) if (pressed('1' + i)) G.slot(i);
        if (HELD[VK_SHIFT] && !G.hurry && G.phase == QlGame::WALK) { G.hurry = true; say(pick(QL_HURRY, DR), 2.5f); } if (!HELD[VK_SHIFT]) G.hurry = false; if (G.phase == QlGame::TRAM && pressed(VK_RETURN)) { G.arriveNow(); return; }
        if (G.phase == QlGame::DESK) { if (hot(at_) && table.W) { const V2 c = table.plane(IN_.mx + .5f, IN_.my + .5f); G.cx = c.x; G.cy = c.y; g_cursor = CU_NONE; } const bool in = hot(at_); if (sp || (in && IN_.rpress)) { G.lens = !G.lens; G.lx = G.hx; G.ly = G.hy; } if (in && IN_.press) G.click = true; G.down = in && IN_.down; }
        else if (G.phase == QlGame::DYING) { if (hot(at_)) g_cursor = CU_NONE; if (sp || (hot(at_) && IN_.press)) G.click = true; }
        else { if (e) G.use = true; if (hot(at_) && G.phase == QlGame::WALK) aimStep(); }
    }

    // ---- pictures. u, v: in the units of 264 x 198
    int X(float u) const { return (int)roundf(u * k); }
    V2 pointer(float x, float y) const { const V2 p = table.dot2(x, y); return { out.x + p.x * DOT, out.y + p.y * DOT }; }   // where a place on the desk is on the desktop
    Box shown(Box b) const { return { out.x + b.x * DOT, out.y + b.y * DOT, b.w * DOT, b.h * DOT }; }   // a part of the picture, on the desktop
    struct Inside {                                        // as long as this exists one paints into the picture, and the mouse is measured in it
        Surf s, *was; int mx, my; explicit Inside(QuarterWin& w) : s{ w.low.data(), LW, LH, { 0, 0, LW, LH } }, was(SF), mx(IN_.mx), my(IN_.my) { auto in = [](int a) { return (int)floorf(a / (float)DOT); }; SF = &s; IN_.mx = in(mx - w.out.x); IN_.my = in(my - w.out.y); } ~Inside() { SF = was; IN_.mx = mx; IN_.my = my; }
    };
    void picture() const { const Box q = meet(out, SF->c); for (int y = q.y; y < q.y + q.h; y++) { const u32* from = &low[(size_t)((y - out.y) / DOT) * LW]; u32* to = SF->p + (size_t)y * SF->w; for (int x = q.x; x < q.x + q.w; x++) to[x] = from[(x - out.x) / DOT]; } }
    // his glasses: for every dot how far it is from the middle of the nearer lens, less than 1 is inside. One row for each distance from the middle, up or down
    static constexpr float LENS_X = .234f, LENS_Y = .290f, LENS_AT = .250f; void grind() { glasses.resize((size_t)LW * (LH + 1)); for (int y = 0; y <= LH; y++) for (int x = 0; x < LW; x++) { const float u = (fabsf(x + .5f - LW * .5f) - LW * LENS_AT) / (LW * LENS_X), v = y / (LW * LENS_Y), a = fabsf(u); glasses[(size_t)y * LW + x] = powf(a * a * a + v * v * v, 1 / 3.f); } }
    u32 soft(int x, int y, int H) const {                    // the blurred picture is half as large
        const int W = LW / 2, h2 = H / 2, i = std::min(x >> 1, W - 1), j = std::min(y >> 1, h2 - 1), i1 = clampv(i + (x & 1 ? 1 : -1), 0, W - 1), j1 = clampv(j + (y & 1 ? 1 : -1), 0, h2 - 1); return QlView::mix4(blurB[(size_t)j * W + i], blurB[(size_t)j * W + i1], blurB[(size_t)j1 * W + i], blurB[(size_t)j1 * W + i1], 64, 64);
    }
    void blur(const std::vector<u32>& src, int H0, int R) {  // made half as large and softened twice, into blurB
        const int W = LW / 2, H = H0 / 2; for (int y = 0; y < H; y++) { const u32* s = &src[(size_t)y * 2 * LW]; for (int x = 0; x < W; x++) half[(size_t)y * W + x] = QlView::mix4(s[x * 2], s[x * 2 + 1], s[x * 2 + LW], s[x * 2 + LW + 1], 128, 128); } const std::vector<u32>* from = &half; auto pass = [&](const std::vector<u32>& a, std::vector<u32>& b, int n, int m, int step, int row) { for (int j = 0; j < m; j++) { const u32* s = &a[(size_t)j * row]; u32* o = &b[(size_t)j * row]; int c[3] = {}; auto add = [&](u32 q, int f) { c[0] += (int)(q >> 16 & 255) * f; c[1] += (int)(q >> 8 & 255) * f; c[2] += (int)(q & 255) * f; }; for (int i = -R; i <= R; i++) add(s[clampv(i, 0, n - 1) * step], 1); const int N = 2 * R + 1; for (int i = 0; i < n; i++) { o[i * step] = (u32)(c[0] / N) << 16 | (u32)(c[1] / N) << 8 | (u32)(c[2] / N); add(s[std::min(n - 1, i + R + 1) * step], 1); add(s[std::max(0, i - R) * step], -1); } } };
        for (int i = 0; i < 2; i++) { pass(*from, blurA, W, H, 1, W); pass(blurA, blurB, H, W, W, 1); from = &blurB; }
    }
    int sideOf(float x, float y, float a) const { return (int)roundf((atan2f(g->y - y, g->x - x) - a) / (PI_ / 4) + 64) & 7; }   // from where he sees somebody who looks along a: 0 the face, 4 the back
    void somebody(int who, float x, float y, float turn, u32 light, int H) { int d = sideOf(x, y, (turn - 90) * PI_ / 180); const bool flip = d > 4; if (flip) d = 8 - d; view.person(who == QC_SUIT && !d ? suitFront : art->folk[who][d], { x, y, 0 }, 2.02f, 0, H, light, flip); }
    void runs(int who, float x, float y, float dir, float gone, int H) {   // gone: how many meters, for the legs
        const int d = sideOf(x, y, dir), s = (int)(gone * 2.6f) & 1; const HvSpr* p = d == 0 ? &art->toward[who][s] : d == 4 ? &art->away[who][s] : nullptr; const bool side_ = !p || !p->n; if (side_) p = &art->run[who][s]; view.person(*p, { x, y, 0 }, 2.02f, 0, H, g->L->lightNear(x, y), side_ && dot(V3{ cosf(dir), sinf(dir), 0 }, view.right) > 0);
    }
    void suit(float x, float y, float turn, float act, int H) {   // act: how long ago he began his trick, below 0: he only stands there
        const u32 l = g->L->lightNear(x, y); if (act < 0) { somebody(QC_SUIT, x, y, turn, l, H); return; } if (act >= QlTrick::RUNS) { runs(QC_SUIT, x, y, turn * PI_ / 180, act * QlTrick::SPEED, H); return; }
        if (act < .28f) { view.person(suitLaugh, { x, y, 0 }, 2.02f, 0, H, l, false); return; } view.person(suitFront, { x, y, 0 }, 2.02f, 0, H, l, false); if (act < QlTrick::POOF) { const float f = (act - .28f) / (QlTrick::POOF - .28f); view.puff(V3{ x, y, 1.72f - 1.68f * f * f } + view.right * .40f - view.fwd * .12f, .045f, 0x181820, 1, H, true); }
    }
    void cloud(const QlSmoke& s, int H) {                    // not much of it, and it takes its time
        const float a = s.t / QlSmoke::LIFE, wide = smooth(0, .5f, s.t); const u32 c = QlView::lit(0xD4D0BC, g->L->lightNear(s.x, s.y)); if (s.t < .09f) view.puff(V3{ s.x, s.y, .12f } - view.fwd * .3f, .34f, 0xFFF4C0, 1, H);
        for (int i = 0; i < 22; i++) { auto h = [&](int n) { return hashf(i, n, 593); }; const float side_ = (h(1) - .5f) * (.35f + 1.05f * wide) + (h(2) - .5f) * .5f * a; view.puff(V3{ s.x, s.y, .10f + (1 - expf(-1.5f * s.t)) * (.12f + 1.15f * h(4) * h(3)) } + view.right * side_ - view.fwd * (.40f * h(5) - .05f), (.10f + .17f * h(6)) * (.5f + .5f * wide) + .12f * a, mixu(mixu(c, 0xC8C8B8, .35f), 0x606A58, .40f * h(7)), .92f * (1 - a * a) * (1 - .3f * h(8)), H); }
    }
    static void cord(QlView& v, const QlRunner& r, int H) {  // he runs with the receiver in his hand. The other end is somewhere far behind him
        const bool ahead = !((int)(r.gone * 2.6f) & 1);   /* the pictures of runs(): in one of them the hand without the case is in front of him */ const V3 hand = { r.x + (ahead ? .30f : -.24f) * cosf(r.dir), r.y + .22f, ahead ? 1.37f : 1.12f }, way = { cosf(r.dir), sinf(r.dir), 0 }; for (int i = 300; i >= 0; i--) { const float a = i * .0195f; v.puff(hand - way * a + V3{ 0, 0, .10f * sinf(a * 5 + r.gone * 3) * std::min(1.f, a) - .20f * std::min(1.f, a * .5f) }, .015f, 0x201C18, 1, H, true); } for (int i = -4; i <= 4; i++) v.puff(hand + V3{ 0, -.02f, i * .028f }, abs(i) > 2 ? .042f : .026f, 0xD8CCAC, 1, H, true);
    }
    float eyesAt() const { return TOP * .36f + 27; }         // the row of the horizon at the desk. Low enough that whoever is at the window has a head
    void world(int H, float dt) {                                   // what is there, and then what he sees of it
        QlGame& G = *g; const float walk = std::min(1.f, G.pace / .5f), lean = sinf(G.bob * PI_), jolt = G.shake > 0 ? G.shake * 1.6f * k * sinf(G.shake * 57) : G.phase == QlGame::TRAM ? .5f * k * sinf((float)G.t * 11) * (G.tram < -1) : 0; const bool desk = seated();
        scene(LW, H, (desk ? eyesAt() : H * .5f) + 2.6f * k * walk * fabsf(lean) + jolt, dt); if (desk && G.lens) { std::swap(view, nearView); const float a = QlDeskView::ABOVE; scene((int)(LW * a), (int)(H * a), (eyesAt() + jolt) * a, 0); std::swap(view, nearView); }   // for the glass
        glassesOn(H, jolt, walk * lean);
    }
    void scene(int W, int H, float horizon, float dt) {      // into view
        QlGame& G = *g; QlLevel& L = *G.L; const float walk = std::min(1.f, G.pace / .5f), lean = sinf(G.bob * PI_); const bool desk = seated();
        view.size(W, H, desk ? ATDESK : mixf(WIDE, ATDESK, smooth(.3f, 1, G.sit)), horizon); view.look(L.quads, L.tex, { { G.x, G.y, G.eye + .03f * walk * lean }, G.yaw + .018f * walk * lean, false }); hvSplit(6, [&](int i) { view.paint(L, H * i / 6, H * (i + 1) / 6); });
        if (W > LW) { Surf s{ view.px.data(), W, H, { 0, 0, W, H } }, *was = SF; SF = &s; QlDeskView::carve(WALL_X, WALL_Y, QL_WALLTEXT[G.day], 0x181410, 0xB0A890); SF = was; }   // too small for him, but it is there
        for (auto& p : G.folk) if (!p.gone && !(desk && p.s.y > 19)) { const float turn = p.said ? atan2f(G.y - p.s.y, G.x - p.s.x) * 180 / PI_ + 90 : p.s.turn; if (p.s.who == QC_SUIT) suit(p.s.x, p.s.y, turn, p.act, H); else somebody(p.s.who, p.s.x, p.s.y, turn, p.light, H); } for (auto& r : G.runs) { runs(r.who, r.x, r.y, r.dir, r.gone, H); if (r.cord) cord(view, r, H); }
        if (G.visitor == QC_SUIT && desk) suit(QlGame::MAN_X, QlGame::MAN_Y, 180, G.visitAct, H); else if (G.visitor >= 0 && desk) somebody(G.visitor, 5.9f, 21.75f, 180, L.hall[12], H);
        if (G.phase == QlGame::DYING && G.dieT > QlGame::COMES + .15f) {   // his last visitor
            if (G.fallT > QlGame::THROW) suit(G.manX, QlGame::MAN_Y, 0, G.fallT - QlGame::THROW, H); else if (G.fallT > QlGame::LAUGH) view.person(suitLaugh, { G.manX, QlGame::MAN_Y, .035f * fabsf(sinf(G.fallT * 19)) }, 2.02f, 0, H, L.lightNear(G.manX, QlGame::MAN_Y), false); else suit(G.manX, QlGame::MAN_Y, 180, -1, H);
        }
        for (auto& s : G.smoke) cloud(s, H);
        if (G.phase == QlGame::WALK || (G.phase == QlGame::SITTING && G.sit < .45f)) cane(dt);   // his hands are a part of what he sees: the lamps color them, his eyes blur them, and they are behind the glasses
        tint(view.px, 0, 1);
    }
    void tint(std::vector<u32>& px, size_t from, float much) const {   // the light, when something is wrong: red lamps that turn, or something green
        const QlGame& G = *g; const bool desk = seated(); const float red = G.alarm || (G.day == 3 && !desk) ? .5f + .5f * sinf(t * 2.6f) : 0, green = G.flash > 0 ? sat(G.flash / 1.6f) * (.55f + .45f * sinf(G.flash * 31)) : 0, dim = (G.day >= 3 ? .82f : 1) * (G.blink > 0 ? 1.45f : 1); if (dim > 1 ||red > 0 || green > 0 || dim < 1) { auto part = [&](float v) { return (int)mixf(256, v, much); }; const int r = part(256 * dim * (1 + .35f * red) + 330 * green * .3f), gg = part(256 * dim * (1 - .45f * red) + 500 * green), b = part(256 * dim * (1 - .45f * red) + 130 * green); for (size_t i = from; i < px.size(); i++) if (u32& c = px[i]; true) c = std::min(255u, (c >> 16 & 255) * r >> 8) << 16 | std::min(255u, (c >> 8 & 255) * gg >> 8) << 8 | std::min(255u, (c & 255) * b >> 8); }
    }
    void glassesOn(int H, float jolt, float sways) {         // from view to the picture: his eyes, and the glasses in front of them
        QlGame& G = *g; const bool desk = seated(); blur(view.px, H, std::max(1, (int)(1.15f * k))); const float fog = G.sharp > 0 ? 0 : G.fog; const bool off = G.wipe > 0; const int mist = (int)(256 * sat(fog * 1.05f));
        const float ry = LW * LENS_Y, rim = 2.4f / 100; const int cy = (int)(H * .5f + jolt + 2 * k * sways); auto put = [&](int y) { const float* lens = &glasses[(size_t)std::min(LH, abs(y - cy)) * LW]; for (int x = 0; x < LW; x++) {
            const size_t i = (size_t)y * LW + x; const u32 s = view.px[i]; const float a = desk || off ? 1 : lens[x]; if (a < 1 && mist < 2) { low[i] = s; continue; } const u32 f = soft(x, y, H); if (desk) { low[i] = off ? f : mixu(s, f, mist / 256.f); continue; } if (off) { low[i] = f; continue; }
            // between the glasses both eyes see past the frame, so whoever stands in front of him has a face
            if (a >= 1 && fabsf(x - LW * .5f) < LW * .08f && fabsf(y - cy) < ry * .80f) { const bool rim_ = a < 1 + rim * 1.9f || fabsf(y - cy + ry * .28f) < 2.2f * k; const u32 in_ = mixu(mixu(s, f, mist / 256.f), 0xD0D8D0, .22f * fog), out_ = mixu(f, 0, .22f); low[i] = mixu(mixu(in_, out_, smooth(.45f, .80f, fabsf(y - cy) / ry)), 0x281C14, rim_ ? mixf(.42f, 1, smooth(.40f, .80f, fabsf(y - cy) / ry)) : 0); continue; }
            if (a < 1) low[i] = mixu(mixu(s, f, mist / 256.f), 0xD0D8D0, .22f * fog); else if (a < 1 + rim * 1.9f || (fabsf(x - LW * .5f) < LW * .032f && fabsf(y - cy + ry * .28f) < 2.2f * k)) low[i] = a < 1 + rim * .6f ? 0x6C5038 : 0x281C14; else low[i] = mixu(f, 0, .22f); } };
        hvSplit(6, [&](int i) { for (int y = H * i / 6; y < H * (i + 1) / 6; y++) put(y); });
    }
    static void stamp(const HvSpr& s, int x, int y) { RoomWin::stamp(s, x, y); }
    static void shadow(const HvSpr& s, int x, int y) { for (int j = 0; j < s.n; j++) for (int i = 0; i < s.n; i++) if (s.c[(size_t)j * s.n + i] >> 24 && SF->c.in(x + i, y + j)) { u32& c = SF->p[(size_t)(y + j) * SF->w + x + i]; c = mixu(c, 0x080404, .42f); } }
    // ---- what lies over the picture. In the small picture's dots
    void glow(int x, int y, u32 c, float f = .72f) const { if (SF->c.in(x, y)) { u32& o = SF->p[(size_t)y * SF->w + x]; o = mixu(o, c, f); } }
    void hud() const {                                       // amber, at the bottom of what he sees. The names have a dark edge, because his left hand is behind them
        const int y = LH - X(25); Face &F = face(TF_IMPACT, X(15)), &S = UI();
        auto one = [&](float u, const str& name, int v) { const u32 c = v < 20 ? 0xF04020 : 0xF0A020; const str n = num(v); words(S, X(u), y - 6, name, c); text(F, X(u) + 1, y + X(5) + 1, n, 0x201000); text(F, X(u), y + X(5), n, c); };
        one(8, "KNEES", (int)g->knees); one(52, "EYES", (int)(100 * (1 - g->fog))); one(94, "HURRY", 0);
    }
    void crosshair() const {                                 // where the mouse is. It opens when the knees get worse, and it is dim until he is ready for the next step
        if (g->phase != QlGame::WALK || !g->aiming || waits()) return; const int cx = IN_.mx, cy = IN_.my, a = X(2 + 3 * (1 - g->knees / 100)), b = a + X(4); const bool on = g->ready();
        for (int pass = 0; pass < 2; pass++) for (int i = a; i <= b; i++) for (int s = -1; s <= 1; s += 2) for (int j = pass ? 0 : -1; j <= (pass ? 0 : 1); j++) { const u32 c = pass ? 0xFFB020 : 0x180C00; const float f = pass ? (on ? 1.f : .45f) : .5f; glow(cx + s * i, cy + j, c, f); glow(cx + j, cy + s * i, c, f); }
    }
    str clock() const { const int m = std::min(480, (int)g->minute), h_ = 9 + m / 60; return num((h_ + 11) % 12 + 1) + ":" + (m % 60 < 10 ? "0" : "") + num(m % 60) + (h_ < 12 ? " a.m." : " p.m."); }
    void desk() {                                            // the lower part, and whatever stands so high that it hides a bit of the room
        QlGame& G = *g; table.wide(low.data(), G, t); tint(low, (size_t)std::max(0, table.back) * LW, .45f);
        if (const float a = std::max(.94f * G.smoked, G.wipe > 0 ? .85f : 0.f); a > .02f) { blur(low, LH, 2); for (int y = 0; y < LH; y++) for (int x = 0; x < LW; x++) { u32& o = low[(size_t)y * LW + x]; o = mixu(o, mixu(soft(x, y, LH), 0xC4C8BC, .34f * G.smoked), a); } }   // smoke on the glasses, or no glasses
    }
    void glassNow() {                                        // the magnifying glass: a second picture, and then the frame and his left hand
        QlGame& G = *g; if (!G.lens || G.phase != QlGame::DESK) return; const int W2 = LW * 2, H2 = LH; QlBehind words_; if (table.dot2(G.lx, G.ly).y < table.back + table.R) { hud2.assign((size_t)W2 * H2, 0xFF000000u); Surf s{ hud2.data(), W2, H2, { 0, 0, W2, H2 } }, *was = SF; SF = &s; clockTexts(2); SF = was; words_ = { hud2.data(), W2, H2 }; }
        table.close(G, t, { nearView.px.data(), nearView.w, nearView.h }, words_, { &suitFront, { &art->run[QC_SUIT][0], &art->run[QC_SUIT][1] } }, G.took); tint(table.seen, 0, .3f); table.through(low.data(), G);
    }
    static void words(Face& F, int x, int y, const str& s, u32 c) { RoomWin::words(F, x, y, s, c); } static void wordsC(Face& F, int x, int y, const str& s, u32 c) { RoomWin::wordsC(F, x, y, s, c); }
    static Face& body() { return UI(); }
    void deskTexts() const {
        QlGame& G = *g; Face& F = UI(); auto under = [&](int p, const str& s) { const QlItem& q = G.desk.item[p]; const V2 a = table.dot2(q.x, q.y + q.d / 2.f); wordsC(F, std::min((int)a.x, LW - textW(F, s) / 2 - 3), (int)a.y - 11, s, 0xFFF0C0); }; for (int i = 0; i < 3; i++) under(QP_OUT0 + i, QL_TRAY[i]); under(QP_IN, "IN: " + num((int)G.queue.size() - G.took)); clockTexts(1);
    }
    void clockTexts(int z) const {                           // at the top right. z: how large, 2 is for the glass
        const QlGame& G = *g; const int VW = LW * z; str s = str(QL_DAY[G.day]) + "  " + clock(); Face& B = z > 1 ? face(TF_UI, 24) : body(); words(B, VW - textW(B, s) - 8 * z, 5 * z, s, 0xF0A020);
        // forms are counted like cartridges: done, and how many are left. Below: what the hand can hold, with the keys 1 to 5
        { Face& I = face(TF_IMPACT, X(16) * z); s = num(G.good) + " | " + num(G.left()); words(I, VW - textW(I, s) - 8 * z, 6 * z + B.h, s, 0xF0A018); if (z > 1) wordsC(UI(), VW - textW(I, s) - 74, 12 + B.h, "(or so)", 0xC08018); }   // nobody knows what time it is in here
        static const char* const NAME[5] = { "HAND", "PEN", "APPROVED", "DENIED", "STAPLER" }; const int a = B.h + 3 * z; int x = VW - 8 * z, y = TOP * z - a - 7 * z; for (int i = 4; i >= 0; i--) { const bool on = G.tool == QlGame::SLOT[i]; const str n = on ? num(i + 1) + " " + NAME[i] : num(i + 1); const int w_ = textW(B, n) + 9 * z; x -= w_; const Box q = meet({ x, y, w_, a }, SF->c); for (int j = q.y; j < q.y + q.h; j++) for (int l = q.x; l < q.x + q.w; l++) { u32& o = SF->p[(size_t)j * SF->w + l]; o = z > 1 ? (on ? 0x946410 : 0x282018) : mixu(o, on ? 0xF0A018 : 0x100800, on ? .55f : .5f); } for (int e = 0; e < z; e++) lineB(x + e, y + e, w_ - 2 * e, a - 2 * e, 0xB07010); text(B, x + 5 * z, y + z, n, on ? 0x201000 : 0xF0A018); x -= 3 * z; }
    }
    void speech(int room_) const { if (sayT <= 0) return; Face& B = body(); const bool beside = g->phase == QlGame::DYING;   /* next to the man in the suit, not over his face */ int y = at_.y + 6; const int x = beside ? at_.x + VW * 55 / 100 : at_.x + 8, wide = beside ? VW * 43 / 100 : room_; if (!by.empty()) { words(B, x, y, by, 0x80D0FF); y += B.h + 1; } for (auto& l : wrapText(B, said, wide)) { words(B, x, y, l, 0xFFF0B0); y += B.h + 1; } }
    void lids(float f) { const int e = (int)(LH * .5f * f); if (e <= 0) return; for (int y = 0; y < LH; y++) { const int in = std::min(y, LH - 1 - y); if (in < e) for (int x = 0; x < LW; x++) low[(size_t)y * LW + x] = in < e - 2 ? 0x180C0A : 0x3C2018; } }
    float shut = 0;

    void cane(float dt) {                                    // held in front of him. The hand goes up when it swings, sinks when he leans on it, and is never quite calm
        const QlGame& G = *g; const V3 tip = G.tip(); const float up = G.swing >= 0 ? std::max(sinf(G.swing * PI_), G.high0 * (1 - smooth(0, 1, G.swing))) : smooth(0, 1, G.lift), T = (float)G.t, away = smooth(0, .45f, G.sit), lean = clampv(tip.y - .55f, -.5f, .5f); auto shake = [&](int i) { return (bNoise(T * 7, (float)i * 3, 592) - .5f) * .006f; };
        const V3 at = { .175f + .05f * clampv(tip.x, -.8f, .8f) - .03f * G.turn + shake(1), .54f + .04f * up + .07f * lean, -.215f + .045f * up - .10f * lean * lean - .014f * sinf(G.thud / .16f * PI_) + shake(2) - .6f * away };
        // the lamps around him color his hands. They are seen through a lens of their own, so the crowbar is turned a bit: its tip has to be where the mouse is
        { const u32 c = art->level.light(G.x, G.y); const float f = std::min(1.f, 5 * dt); auto to = [&](float& o, int s) { o += (clampv((c >> s & 255) / 128.f, .42f, 1.10f) - o) * f; }; to(caneLight.r, 16); to(caneLight.g, 8); to(caneLight.b, 0); }
        const float own = LW * .5f / tanf(HANDS / 2), r = view.f / own; parts.clear(); qlHoldBar(parts, art->cane, at, V3{ tip.x * r, tip.y, tip.z * r } + V3{ shake(3), shake(4), 0 }, at + V3{ .17f, -.34f, -.23f });
        // the left one is empty. It sways against the step, pushes the button of a box, and wipes the glasses. In a mirror: x is to the left
        const float sway = sinf(G.bob * PI_) * std::min(1.f, G.pace / .5f), push_ = G.boxWait > 0 && G.boxNear() ? sinf(std::min(1.f, G.boxWait / .6f) * PI_) : 0, rub = G.wipe > 0 ? smooth(0, .3f, G.wipe) * smooth(1.5f, 1.2f, G.wipe) : 0;
        const V3 l = V3{ .265f + .03f * G.turn + shake(5), .56f + .05f * sway, -.205f - .02f * sway + shake(6) - .6f * away } + V3{ -.10f, .14f, .10f } * push_ + V3{ -.13f + .035f * sinf(T * 11), -.08f, .10f + .025f * cosf(T * 11) } * rub;
        qlFist(parts, art->cane, l, norm(V3{ -.30f, .35f, 1 }), l + V3{ .12f, -.33f, -.25f }, true); painter.paint(view.px.data(), LW, LH, own, parts, caneLight);
    }
    void backdrop(float f) { for (int i = 0; i < LW * LH; i++) low[i] = mixu(0, art->title[i], f); }
    void game(float dt) {
        QlGame& G = *g; const bool atDesk = seated(); TOP = G.dieT < 0 ? ROOM : (int)(LH * (.285f + .175f * smooth(0, 1.4f, G.dieT) + .10f * smooth(.6f, QlGame::THUD, G.fallT))); if (atDesk) table.aim(LW, LH, TOP - ROOM, dt, G, t); world(atDesk ? clampv(table.back + 3, 20, LH) : LH, dt); if (atDesk) desk(); else { hud(); crosshair(); }
        shut += ((G.nap ? .80f + .06f * sinf(t * 1.9f) : 0) - shut) * std::min(1.f, dt * (G.nap ? 1.2f : 9)); if (!atDesk) return;
    }
    void deskTop() { const QlGame& G = *g; if (G.dieT < 0) deskTexts(); else if (G.fallT >= 0) faint(); if (shut > .02f) glassNow(); }   // when he falls asleep his eyelids are in front of the glass
    void faint() {                                           // his head goes down on the desk. The picture turns around the window, loses its colors, and gets dark from the edge
        const QlGame& G = *g; const float f = G.fallT, down_ = powf(sat((f - .5f) / (QlGame::THUD - .5f)), 2.2f), hop = f > QlGame::THUD ? .07f * expf(-5 * (f - QlGame::THUD)) * sinf((f - QlGame::THUD) * 16) : 0, a = 1.16f * down_ + hop, size = mixf(1, .74f, down_), ca = cosf(a) * size, sa = sinf(a) * size, gray = .75f * smooth(1, 14, f), dark = smooth(13.5f, QlGame::END - .6f, f), red = beat * beat * .42f * (1 - dark);
        const float mx = VW * mixf(.5f, .47f, down_), my = VH * mixf(.5f, .30f, down_); const Box c = meet(at_, SF->c); fell.assign((size_t)VW * VH, 0x080404); for (int y = c.y; y < c.y + c.h; y++) std::copy(SF->p + (size_t)y * SF->w + c.x, SF->p + (size_t)y * SF->w + c.x + c.w, fell.begin() + (size_t)(y - at_.y) * VW + c.x - at_.x);
        hvSplit(6, [&](int part) { for (int y = c.y + c.h * part / 6; y < c.y + c.h * (part + 1) / 6; y++) for (int x = c.x; x < c.x + c.w; x++) {
            const float u = x - at_.x + .5f - VW * .5f, v = y - at_.y + .5f - VH * .5f; const int i = (int)floorf(mx + u * ca - v * sa), j = (int)floorf(my + u * sa + v * ca); u32 o = i >= 0 && j >= 0 && i < VW && j < VH ? fell[(size_t)j * VW + i] : 0x080404;
            const u32 l = ((o >> 16 & 255) * 5 + (o >> 8 & 255) * 9 + (o & 255) * 2) >> 4; o = mixu(o, l * 0x010101, gray); const float e = (u * u / (VW * VW) + v * v / (VH * VH)) * 2, w_ = sat(e * (.5f + 1.1f * down_) + dark * 1.25f - .1f); o = mixu(o, 0xA01008, sat(red * (.25f + e))); SF->p[(size_t)y * SF->w + x] = mixu(o, 0x040202, w_); } });
    }

    // ---- the pages around it
    void row(int y, const str& a, const str& b, u32 c) const { Face& B = body(); words(B, at_.x + VW * 14 / 100, y, a, 0xF0E0C0); words(B, at_.x + VW * 86 / 100 - textW(B, b), y, b, c); }
    void report() const {
        const int d = g->day; const Day& q = days[d]; Face &F = face(TF_UI, 24), &B = body(); const int cx = at_.x + VW / 2; int y = at_.y + VH * 5 / 100; wordsC(F, cx, y, str(QL_DAY[d]) + (d == QL_DAYS - 1 ? ", " + clock() : ", FIVE O'CLOCK"), 0xF0A020); y += VH * 13 / 100; const int up = (int)(pageT / .35f), h_ = B.h + 2;
        const str L[][2] = { { "Forms done", num(q.good) + " of " + num(QL_QUOTA[d]) }, { "Forms that came back", num(q.bad) }, { "Forms not looked at", num(q.left) }, { "Steps", num(q.steps) }, { "Naps", num(q.naps) }, { "Distance from the disaster", d < 2 ? "none yet" : d == 2 ? "two floors" : d == 3 ? "one window" : "none" } }; for (int i = 0; i < 6 && i < up; i++) { row(y, L[i][0], L[i][1], 0xF0A020); y += h_; } if (up < 7) return; y += h_ / 2;
        const int m = q.good + q.bad == 0 ? 0 : q.good == QL_QUOTA[d] ? 3 : q.good * 2 >= QL_QUOTA[d] ? 2 : 1; const char* const remark = d == QL_DAYS - 1 ? QL_REMARKLAST : QL_REMARK[m]; for (const char* s : { remark, QL_NEWS[d] }) { for (auto& l : wrapText(B, s, VW * 80 / 100)) { words(B, at_.x + VW * 14 / 100, y, l, s == remark ? 0xFFF0B0 : 0x80D0FF); y += B.h + 2; } y += B.h / 2; }
    }
    // letter by letter, as the machines there do it. Gives back whether all of it is there
    bool typed(int x0, int y, int wide, const str& s, float at, float speed, u32 c) const {   // a line that begins with > stands further to the right
        Face& B = body(); int n = std::max(0, (int)(at * speed)); for (auto& w_ : wrapText(B, s, wide)) { if (n <= 0) return false; const bool in = !w_.empty() && w_[0] == '>'; const str l = in ? w_.substr(1) : w_; const int x = x0 + (in ? B.h * 2 : 0); const str a = l.substr(0, n); words(B, x, y, a, c); if (n < (int)l.size()) { fillB(x + textW(B, a) + 2, y + 2, B.h / 2, B.h - 4, c); return false; } n -= (int)l.size() + 1; y += B.h + 1; } return true;
    }
    void theEnd() const {                                    // what is written about him
        Day s; for (auto& d : days) { s.good += d.good; s.bad += d.bad; s.steps += d.steps; s.naps += d.naps; }
        const str T = "SUBJECT: Dr. Elwood Pruitt\nSTATUS: Deceased\n>(not official. Form 65 was not complete)\nCAUSE: Stamp\nFORMS: " + num(s.good) + " good, " + num(s.bad) + " not\nSTEPS: " + num(s.steps) + "\nNAPS: " + num(s.naps) + ", and this one\nWEEKS WORKED: " + num(weeks() + 3016) + "\nREPLACEMENT:\n>Dr. Elwood Pruitt, from Monday, nine o'clock\nSEQUEL: See thumbs";
        typed(at_.x + VW * 7 / 100, at_.y + VH * 12 / 100, VW * 90 / 100, T, pageT - .4f, 34, 0xF0A018);
    }
    // the title: a list on the left, as plain as it was. The first line is always the one that goes on
    std::vector<str> lines_() const { std::vector<str> L = { "New week", "Hazard course", "Quit" }; if (today()) L.insert(L.begin(), str("Continue (") + QL_DAY[today()] + ")"); return L; }
    Box lineAt(int i) const { Face& F = UI(); return { at_.x + VW * 21 / 100, at_.y + VH * 78 / 100 + i * (F.h - 2), textW(F, lines_()[i]) + 8, F.h - 2 }; }
    void choose(int i) { switch (i + !today()) { case 0: begin(today()); break; case 1: begin(0); break; case 2: msg("Hazard course", str("Welcome to the hazard course. It is this window. ") + HELP, "quarter"); break; default: dead = true; } }
    void menu() const { Face& F = UI(); const auto L = lines_(); for (int i = 0; i < (int)L.size(); i++) { const Box b = lineAt(i); words(F, b.x, b.y, L[i], i == choice ? 0xFFE8A0 : 0xD88010); } }
    static constexpr const char* HELP = "You are Dr. Pruitt, 81. Take the tram, walk to your office, sit down, do the forms until Friday.\n\nAim the crowbar with the mouse. Click: it goes there, and he takes one step after it. Edge of the picture, or left and right: look around. G: wipe your glasses. E: use a box on the wall, white for the knees, brown for the suit. F: flashlight. Shift: hurry. Knees empty: stand still.\n\nAt the desk click IN for a form. Right mouse button or Space: the magnifying glass. The red print says what to do. Take a stamp, the pen or the stapler (or keys 1 to 5) and click on the paper, hold the button to write. Then click the right tray.\n\nThe desk is only a desk: it can be stamped, stapled and written on, and so can what stands on it. With the bare hand (1) hold the button to move the mug and the pills. A form that is stapled to the desk has to be pulled off, click on it. Some things can only be read through the glass.\n\nPills help the hand, after three tries. Coffee helps the eyes and shakes the hand. P: pause.";
    void paint(float dt) {
        const bool on = fmodf(t, 1.2f) < .85f; switch (page) { case TITLE: low = art->title; break; case CARD: std::fill(low.begin(), low.end(), 0); break; case GAME: game(dt); break; case THEEND: low = art->space; break; default: backdrop(.20f); break; }
        const bool desk_ = page == GAME && seated(); if (page == GAME && !desk_) lidsNow(); if (desk_) { deskTop(); if (shut > .02f) lidsOver(); }
        if (fade >= 0) { fade += dt; const float f = fade / .7f; if (f >= 1) fade = -1; else { for (size_t i = 0; i < low.size(); i++) low[i] = f < .5f ? mixu(old[i], 0, f * 2) : mixu(0, low[i], f * 2 - 1); if (f < .8f) return; } }
        Face &F = face(TF_UI, 24), &S = UI(); const int cx = at_.x + VW / 2; switch (page) {
        case TITLE: menu(); break;
        case CARD: if (!g->day) { typed(at_.x + VW * 20 / 100, at_.y + VH * 8 / 100, VW * 76 / 100, QL_SUBJECT, pageT - .4f, 34, 0xF0A018); break; } wordsC(F, cx, at_.y + VH * 40 / 100, QL_DAY[g->day], 0xF0A020); wordsC(body(), cx, at_.y + VH * 40 / 100 + 34, QL_DAYLINE[g->day], 0xFFF0B0); break;
        case GAME: if (const float q = (float)g->t - 1.2f; g->phase == QlGame::TRAM && q > 0 && q < 9) {   // the chapter: every letter lights up and cools down
                const str s = QL_CHAPTER[g->day]; Face& C = face(TF_IMPACT, VH / 13); int x = cx - textW(C, s) / 2; const int y = at_.y + VH * 60 / 100; for (size_t i = 0; i < s.size(); i++) { const float a = q - i * .07f; const str one(1, s[i]); if (a > 0 && q < 8.2f) words(C, x, y, one, mixu(0xFFFFE0, mixu(0xF0A018, 0x503004, smooth(7.0f, 8.2f, q)), sat(a * 2))); x += textW(C, one); } }
            speech(desk_ ? VW * 58 / 100 : VW * 84 / 100); if (desk_ && shut <= .02f) glassNow(); if (g->phase == QlGame::TRAM && on && g->t > 3) { const str m = "Enter: close your eyes until it stops"; words(S, at_.x + VW - textW(S, m) - 8, at_.y + VH - 52, m, 0xFFE8C0); } if (g->phase == QlGame::WALK && g->steps < 4 && on && g->swing < 0 && g->stepLeft <= 0) wordsC(body(), cx, at_.y + VH * 80 / 100, "Aim with the mouse. Click: one step", 0xFFE8A0); if (waits()) wordsC(F, cx, at_.y + VH / 2 - 12, "PAUSED", 0xFFC040); break;
        case REPORT: report(); if (pageT > 3 && on) wordsC(S, cx, at_.y + VH - 17, "Press Enter", 0xFFC040); break; case THEEND: theEnd(); break; }
    }
    void lidsNow() { if (shut > .02f) lids(shut); }
    void lidsOver() const { const int e = (int)(VH * .5f * shut); fillB(at_.x, at_.y, VW, e, 0x180C0A); fillB(at_.x, at_.y + VH - e, VW, e, 0x180C0A); fillB(at_.x, at_.y + e, VW, 3, 0x3C2018); fillB(at_.x, at_.y + VH - e - 3, VW, 3, 0x3C2018); if (shut > .6f) wordsC(face(TF_UI, 24), at_.x + VW / 2, at_.y + VH / 4, str("Z z z").substr(0, 1 + (int)(t * 1.5f) % 3 * 2), 0xF0A020); }
    void loading(const Box& c) const {
        fillB(c.x, out.y, c.w, OH, 0x000000); Face& F = face(TF_UI, 24); const float f = std::min(1.f, art->done / (float)std::max(1, art->all)); const int bw = 300, x = c.x + (c.w - bw) / 2, y = out.y + OH / 2 - 20; wordsC(F, c.x + c.w / 2, y - 14, QL_LOADING[std::min(4, (int)(f * 5))], 0xF0A020); lineB(x, y + 24, bw, 16, 0xF0A020); for (int i = 0; i < (int)((bw - 6) * f) / 10; i++) fillB(x + 4 + i * 10, y + 28, 7, 8, 0xF0A020); if (hot(out)) g_cursor = CU_BUSY;
    }
    void run(Box c, bool act) override {
        const float dt = std::min(g_dt, .1f); int nx; const int bar_ = c.y + 1; auto me = [] { return findW<QuarterWin>(); }; out = { c.x, c.y + 20, OW, OH }; front = act;
        if (barWord(c.x + 2, bar_, "Game", nx)) openMenu(c.x + 2, bar_ + 18, { { "New week (F2)", [me] { if (auto* m = me()) if (m->art->ok) m->begin(0); } }, { "Pause (P)", [me] { if (auto* m = me()) if (m->page == GAME) m->paused = !m->paused; } }, { "-" }, { "Close", [me] { if (auto* m = me()) m->dead = true; } } });
        helpWord(nx, bar_, "quarter", "After-Life", HELP, nx);
        if (!art->ok) { loading(c); return; }
        { Inside in_(*this); play(act, dt); } picture();
    }
    void play(bool act, float dt) {
        if (act) {
            const bool click_ = IN_.press && hot(at_), enter = page != GAME && (keyHit(VK_RETURN) || keyHit(VK_SPACE)), next = (enter || click_) && fade < 0; if (!(page == GAME && waits())) { t += dt; pageT += dt; }
            if (keyHit(VK_F2)) begin(0); else switch (page) {
            case TITLE: { const int n = (int)lines_().size(); while (keyHit(VK_DOWN)) choice = (choice + 1) % n; while (keyHit(VK_UP)) choice = (choice + n - 1) % n; bool on_ = false; for (int i = 0; i < n; i++) if (hot(lineAt(i))) { choice = i; on_ = true; } if (enter && fade < 0) choose(choice); else if (click_ && on_) choose(choice); break; }
            case CARD: if (pageT > (g->day ? 2.8f : 11.f) || (next && pageT > .8f)) go(); break;
            case GAME: if (keyHit('P')) paused = !paused; if (!paused) { sayT -= dt; if (sayT <= 0 && replyT > 0) { replyT = 0; say(reply); } if (fade < 0 || fade > .4f) { keys(); g->step(dt); sounds(dt); news(); if (page == GAME) peek(dt); } } break;
            case REPORT: if (next && pageT > .5f) { if (pageT < 3) pageT = 3; else if (g->day == QL_DAYS - 1) { choice = 0; turnTo(THEEND); } else begin(g->day + 1); } break;
            case THEEND: if (next && pageT > 1) { if (pageT < 12) pageT = 12; else turnTo(TITLE); } break; }   // the first key shows all of the text
            IN_.ch.clear();
        }
        paint(act ? dt : 0);
    }
};
// a game that needs the whole screen is in front, so Binny steps aside
static bool gameFront() { for (size_t i = WINS.size(); i-- > 0;) if (!WINS[i]->mini && !WINS[i]->dead) { Win* w = WINS[i].get(); return dynamic_cast<GlizzyWin*>(w) || dynamic_cast<MongWin*>(w) || dynamic_cast<BagWin*>(w) ||dynamic_cast<BoobyWin*>(w) || dynamic_cast<JugoWin*>(w) ||dynamic_cast<HooverWin*>(w) || dynamic_cast<RoomWin*>(w) || dynamic_cast<EpWin*>(w) || dynamic_cast<QuarterWin*>(w); } return false; }
