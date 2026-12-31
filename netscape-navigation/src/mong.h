// mong.h - Mong: it is 1972 and you are in an argument. The window, the screens, the sounds and what the two of them say.
// The rules are in mong_play.h, the heads in mong_art.h.
#pragma once
#include "mong_play.h"

static const char* const MONG_HE = "THAT IS YOUR OPINION|SAYS WHO|I KNOW A GUY|SO YOU AGREE|NO, YOU|MY COUSIN IS A DOCTOR|WATER IS NOT WET|YOU ARE GETTING EMOTIONAL|I NEVER SAID THAT|THAT IS WHAT I SAID|LET ME FINISH|WHY ARE YOU YELLING|IT IS COMMON SENSE|THAT DEPENDS ON THE MONTH|THE MOON IS THE BACK OF THE SUN|I READ HALF OF IT|LOOK IT UP|THEN WHY ARE THERE STILL FISH|BOTH THINGS CAN BE ONE THING|I DO NOT NEED NUMBERS|YOU STARTED IT|IT WAS ON TELEVISION|WHAT ABOUT THE OTHER THING|I AM NOT EVEN ARGUING|A CIRCLE HAS TWO SIDES";
// what you say, while you are still cool, when you are not, and at the end
static const char* const MONG_YOU[3] = {
    "I SEE YOUR POINT|WITH ALL RESPECT|THAT IS NOT QUITE RIGHT|HAVE YOU CONSIDERED FACTS|LET US START AT THE BEGINNING|INTERESTING. NO|I UNDERSTAND WHY YOU THINK SO|I WOULD PUT IT DIFFERENTLY",
    "NO|WE HAVE BEEN OVER THIS|THAT IS NOT A WORD|MONTHS DO NOT DO THAT|I DID NOT SAY THAT|PLEASE STOP POINTING|WHAT OTHER THING|HE IS NOT A DOCTOR|FISH ARE NOT THE SUBJECT",
    "AAAAAAA|I AM CALM|NOTHING IS THE BACK OF THE SUN|I HAVE A DEGREE|STOP SAYING IT|WHO LET YOU VOTE|WATER IS THE WETTEST THING|I WILL DRAW YOU THE CIRCLE|I AM TAKING THE CHAIR WITH ME" };
static const char* const MONG_LOST = "HE IS TELLING EVERYBODY.|HE SAYS HE LIKES A GOOD TALK.|HE WILL BRING IT UP AT THE WEDDING.|YOU HAD NOTHING. HE HAD LESS. IT WAS ENOUGH.|YOU WILL THINK OF THE ANSWER IN THE SHOWER.";
static const char* const MONG_HELP = "You are the small head on the left. Move the mouse up and down and send back everything he says. He can not miss, he is as tall as the room.\n\nEvery bounce makes the argument faster, his and yours. Every answer costs you 1 cool. When all 100 are gone you have won. If one gets past you, he has.\n\nClick, Space or Enter: go on. P: pause. F2: start again.";

struct MongWin : Win {
    static const int VW = MongGame::W, BAR_H = 26, VH = MongGame::H + BAR_H; static constexpr double FLASH = .26;   // FLASH: how long he makes a face
    enum Page { INTRO, GAME }; Page page = INTRO; float t = 0, pageT = 0; bool paused = false, best = false, still_ = false; /* still_: hold everything, for a photo */ Box at_ = {}; std::unique_ptr<MongGame> g;
    int face_ = MG_IDLE, turn = 0; float faceT = 0, talkT = 0, hisT = 0, myT = 0; str his, mine, after;

    MongWin() { title = "Mong"; icon = "mong"; w = VW + 8; h = VH + 48; }
    static Face& F() { return face(TF_DOS, 16); }
    static void beep(float f, float secs, float vol = .10f, float later = 0) { sfx(f, f, secs, vol, WV_SQR, later); }
    int mood() const { return !g || g->cool > 66 ? MG_COOL : g->cool > 33 ? MG_CALM : MG_MAD; }
    void begin() { page = GAME; g = std::make_unique<MongGame>(DR.next()); follow(); face_ = MG_IDLE; faceT = talkT = hisT = myT = pageT = 0; turn = 0; his.clear(); mine.clear(); paused = best = false; }
    void follow() { if (g_ptrY != -1) g->you((float)(g_ptrY - at_.y - BAR_H)); }   // also when a fast hand has left the window
    void look(int f) { face_ = f; faceT = (float)FLASH; }
    // a sentence stays long enough to be read, however fast it gets
    void say(str& s, float& left, const char* from) { if (left > 0) return; const str was = s; do s = pick(from, DR); while (s == was); left = 1.5f; }
    void play(float dt) {
        const MongGame::St was = g->st; const int e = g->step(dt); faceT -= dt; talkT -= dt; hisT -= dt; myT -= dt; if (faceT <= 0) face_ = MG_IDLE;
        if (e & MongGame::WALL) beep(226, .02f);
        if (e & MongGame::HE) { look(MG_HIT); beep(330, .06f); say(his, hisT, MONG_HE); }
        if (e & MongGame::ME) { look(turn++ & 1 ? MG_ANGRY : MG_SHOCK); talkT = .16f; beep(459, .06f); say(mine, myT, MONG_YOU[mood()]); }
        if (g->st == was || g->st < MongGame::LOST) return;
        best = g->answers() > GS.mongTop; GS.mongTop = std::max(GS.mongTop, g->answers());
        if (g->st == MongGame::WON) { GS.mongWon++; sfx(500, 40, .7f, .3f, WV_NOISE); int i = 0; for (int n : { 60, 64, 67, 72, 76, 79, 84 }) beep(midiHz(n), .12f, .10f, .35f + .11f * i++); }
        else { beep(490, .26f); beep(120, .7f, .10f, .3f); after = pick(MONG_LOST, DR); face_ = MG_IDLE; }
        saveState(); helperEvent("mong", g->st == MongGame::WON ? "won" : "lost");
    }

    // ---- pictures. All of it is black and white, only what they say is gray
    static void head(const char* const* rows, int n, int X, int Y, int z) { for (int j = 0; j < n; j++) for (int i = 0; rows[j][i]; i++) if (rows[j][i] == '#') fillB(X + i * z, Y + j * z, z, z, 0xFFFFFF); }
    template <class V> static void features(const V& v, int X, int Y, int z) { for (auto& p : v) for (int i = 0; p.s[i]; i++) if (p.s[i] == '#') fillB(X + (p.x + i) * z, Y + p.y * z, z, z, 0x000000); }
    static void him(int f, float now) {                      // in the field, whose corner is at 0, BAR_H
        const int z = MongGame::CELL; if (f != MG_OUT) { head(MG_HEAD, MG_FH, MongGame::FACE, BAR_H, z); features(mgFace(f), MongGame::FACE, BAR_H, z); return; }
        const int X = VW - MG_KW * z; head(MG_KO, MG_FH, X, BAR_H, z); features(MG_KOFACE, X, BAR_H, z); const int s = (int)(now * 4) & 1;   // the stars take turns
        head(MG_STAR, 4, X + (2 + s) * z, BAR_H + z * (1 - s), z); head(MG_STAR, 4, X + (21 - s) * z, BAR_H + z * s, z); fillB(X + (s ? 0 : 1) * z, BAR_H + 6 * z, z, z, 0xFFFFFF); fillB(X + (s ? 25 : 24) * z, BAR_H + (s ? 6 : 5) * z, z, z, 0xFFFFFF);
    }
    static void small_(int mood, bool talks, int X, int Y, int z) { head(MG_YOU, MG_YH, X, Y, z); features(mgYou(mood, talks), X, Y, z); }
    static void put(int col, int row, const str& s, u32 c) { text(F(), col * 8, row * 16, s, c); }
    static void mid(int row, const str& s, u32 c) { put((80 - (int)s.size()) / 2, row, s, c); }
    // The frame is one long row of letters. Two loud spots start in the middle of the left and of the right side and go around until they meet:
    // the closer a letter is to one of them, the more ink it has. Where they meet, at the top and at the bottom, neither of them gives way
    static void frame(float now) {
        static const char INK[] = ".:-=+*%#@"; static const u32 LIGHT[] = { 0x383838, 0x484848, 0x606060, 0x787878, 0x909090, 0xA8A8A8, 0xC8C8C8, 0xE8E8E8, 0xFFFFFF }; const int R = 79, D = 24, half = R + D; const float beat = fmodf(now / 2.6f, 2), p = (beat < 1 ? beat : 2 - beat) * (half / 2.f + 3);   // out from both sides, a clash, and back again
        for (int k = 0; k < 2 * half; k++) {
            const int x = k < R ? k : k < R + D ? R : k < 2 * R + D ? 2 * R + D - k : 0, y = k < R ? 0 : k < R + D ? k - R : k < 2 * R + D ? D : 2 * half - k;
            const float side = (float)std::min(x, R - x), up = fabsf(y - D / 2.f), far_ = side > 0 ? D / 2.f + side : up, off = far_ - p; int n = (int)(8 - (off > 0 ? off * 2.2f : -off * .55f)); const bool clash = p > half / 2.f && far_ > half / 2.f - 7;
            n = clampv(n, 0, 8); if (clash) n = 4 + (hash2(k, (int)(now * 14), 72) % 5); put(x, y, str(1, clash && n > 6 ? '!' : INK[n]), LIGHT[n]);
        }
    }
    void intro() const {
        fillB(0, 0, VW, VH, 0); frame(t);
        static const char* const M[] = { "##   ##   #####   ##   ##   ##### ", "### ###  ##   ##  ###  ##  ##     ", "## # ##  ##   ##  ## # ##  ##  ###", "##   ##  ##   ##  ##  ###  ##   ##", "##   ##   #####   ##   ##   ##### " }; for (int i = 0; i < 5; i++) mid(2 + i, M[i], 0xFFFFFF);
        mid(8, "Copyright (C) GGsoft Corporation 1972", 0x909090);
        static const char* const L[] = { "You are in an argument with a not so bright individual.", "He has never been wrong, and he takes up a lot of room.", "", "Send back everything he says. Your head goes where the mouse goes,", "up and down. Every time somebody opens his mouth it gets faster.", "", "Every answer costs you 1 COOL. Lose all 100 and you win.", "Miss one and he does." }; for (int i = 0; i < 8; i++) mid(10 + i, L[i], 0xB8B8B8);
        const float hop = fmodf(t, 1.6f) / .8f, k = hop < 1 ? hop : 2 - hop; const int y = 19 * 16 + 12; small_(MG_COOL, k < .15f, 240, y - 4, 2); fillB(272 + (int)(94 * k), y + 8, 6, 6, 0xFFFFFF); head(MG_HEAD, 24, 376, y - 9, 2); features(mgFace(k > .85f ? MG_HIT : MG_IDLE), 376, y - 9, 2);
        if (fmodf(t, 1) < .7f) mid(23, " Press any key ", 0xFFFFFF);
    }
    void meter() const {
        text(F(), 8, 4, "COOL", 0xFFFFFF); lineB(46, 3, 304, 18, 0xFFFFFF); const bool low = g->cool <= 10 && fmodf(t, .3f) < .12f; if (!low) for (int i = 0; i < g->cool; i++) fillB(48 + i * 3, 5, 2 + (i % 10 != 9), 14, 0xFFFFFF);
        text(F(), 358, 4, num(g->cool), 0xFFFFFF); const str b = GS.mongWon ? "WON " + num(GS.mongWon) : !GS.mongTop ? str() : "BEST " + num(MongGame::COOL - GS.mongTop) + " LEFT"; text(F(), VW - 8 - (int)b.size() * 8, 4, b, 0x909090); fillB(0, BAR_H - 2, VW, 2, 0xFFFFFF);
    }
    void field() const {
        const MongGame& m = *g; fillB(0, 0, VW, VH, 0); meter(); ClipTo k({ 0, BAR_H, VW, MongGame::H }); const bool over = m.st >= MongGame::LOST;
        if (!over) for (int y = 4; y < MongGame::H; y += 18) fillB(222, BAR_H + y, 4, 9, 0x585858);
        if (hisT > 0 && !over) text(F(), MongGame::FACE - 8 - (int)his.size() * 8, BAR_H + 8, his, 0x707070); if (myT > 0 && !over) text(F(), 70, VH - 24, mine, 0x707070);
        him(m.st == MongGame::WON ? MG_OUT : face_, t); small_(mood(), talkT > 0 || (m.st == MongGame::WON && fmodf(t, .3f) < .15f), MongGame::PX, BAR_H + (int)(m.py - MongGame::PH / 2.f + .5f), MongGame::DOT);
        if (m.st <= MongGame::PLAY) fillB((int)roundf(m.x) - MongGame::BALL / 2, BAR_H + (int)roundf(m.y) - MongGame::BALL / 2, MongGame::BALL, MongGame::BALL, 0xFFFFFF);
        if (!over) return; const bool won = m.st == MongGame::WON; auto line = [&](int y, const str& s, u32 c, bool big = false) { Face& q = big ? face(TF_DOS, 32) : F(); text(q, 206 - textW(q, s) / 2, BAR_H + y, s, c); };
        if (won) { line(104, "YOU WIN", 0xFFFFFF, true); line(146, "You have lost all of your cool.", 0xB8B8B8); line(164, "He has lost the thread.", 0xB8B8B8); }
        else { line(104, "HE WINS", 0xFFFFFF, true); line(146, num(m.answers()) + (m.answers() == 1 ? " answer. " : " answers. ") + num(m.cool) + " cool left.", 0xB8B8B8); int y = 164; for (auto& l : wrapText(F(), after, 250)) { line(y, l, 0xB8B8B8); y += 18; } if (best) line(y + 8, "That is the furthest you ever got.", 0xFFFFFF); }
        if (m.t > .9f && fmodf(m.t, 1) < .7f) line(262, "Click to bring it up again", 0xFFFFFF);
    }
    bool anyKey() const { if (IN_.press && hot(at_)) return true; for (int k : IN_.keys) if (k == VK_SPACE || k == VK_RETURN || (page == INTRO && k != VK_CONTROL && k != VK_MENU && k != VK_SHIFT && k != VK_F2)) return true; return false; }
    void run(Box c, bool act) override {
        const float dt = std::min(g_dt, .05f); int nx; at_ = { c.x, c.y + 20, VW, VH }; auto me = [] { return findW<MongWin>(); };
        if (barWord(c.x + 2, c.y + 1, "Game", nx)) openMenu(c.x + 2, c.y + 19, { { "Start again (F2)", [me] { if (auto* m = me()) m->begin(); } }, { "Pause (P)", [me] { if (auto* m = me()) m->paused = m->page == GAME && !m->paused; } }, { "-" }, { "Close", [me] { if (auto* m = me()) m->dead = true; } } });
        helpWord(nx, c.y + 1, "mong", "Mong", MONG_HELP, nx); const bool still = MENU.open || still_;   // nobody loses because of a menu
        if (act && !still) {
            const bool go = anyKey(); t += dt; pageT += dt; if (keyHit(VK_F2)) begin(); if (keyHit('P') && page == GAME) paused ^= 1;
            if (page == INTRO) { if (go && pageT > .3f) { beep(459, .06f); begin(); } }
            else if (paused) { if (go) paused = false; }
            else { if (g->st < MongGame::LOST) { follow(); play(dt); if (hot(at_)) g_cursor = CU_NONE; } else { g->t += dt; if (go && g->t > .9f) begin(); } }
            keyHit(VK_SPACE); keyHit(VK_RETURN); IN_.ch.clear();
        }
        // painted on a sheet of its own, so nothing can stick out
        static std::vector<u32> px; px.resize((size_t)VW * VH); Surf s = { px.data(), VW, VH, { 0, 0, VW, VH } }, *was = SF; SF = &s; if (page == INTRO) intro(); else field();
        if (page == GAME && paused) { ditherB(0, BAR_H, VW, VH, 0); fillB(160, 190, 96, 24, 0); text(F(), 184, 194, "PAUSED", 0xFFFFFF); } SF = was;
        const Box q = meet(at_, SF->c); for (int y = q.y; y < q.y + q.h; y++) std::copy_n(&px[(size_t)(y - at_.y) * VW + q.x - at_.x], q.w, SF->p + (size_t)y * SF->w + q.x);
        if (!act) ditherB(at_.x, at_.y, VW, VH, 0);
    }
};
