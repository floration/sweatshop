// show.h - the broadcast: stadium, players, cameras, replays, commentary captions and everything drawn over the picture.
#pragma once
#include "people.h"
#include "audio.h"

struct Scene { Actor act[16]; int n; vec3 ball; bool ballOn, ballHand; int ballHolder; int runSt, lamp; float t, hurlT; int side0; bool play; };
struct Part { vec3 p, v; float life, max, size, grow, drag, grav; Col c; int shape; bool add; };
struct Fan { vec3 p; float c, s, r; };
struct Camera { vec3 p, look; float ty; };

struct Show {
    FrameDesc* F; Renderer* R; Audio* A; Match* m; int mySide; bool canStrike, canHurl; float T;
    std::vector<Fan> fans; std::vector<Part> parts; std::vector<vec3> trail; Camera cam, want; bool cut; vec3 cr, cu, cf; float tx, ty;
    float excite, flash, frameFlash, lampFlash[4], shake; bool frameGood;
    char cap[160]; float capT; char big[64], sub[96]; Col bigC; float bigT; char fb1[48], fb2[48]; Col fbC; float fbT; float cardT; char speed[48]; float speedT; vec3 mark; float markT; bool markGood;
    std::vector<Scene> rec; float contactAt, lastDialAt; bool replayOn, replayWant; float replayT; vec3 playDir; bool allowReplay; Match* lastM; int lastHour; float lastErrN; float exitKmh;
    bool backdropOn; float aimX, aimY; int meter; float meterV, meterPow; int pick; u32 rs;

    void init(FrameDesc* f, Renderer* r, Audio* a) {
        F = f; R = r; A = a; m = 0; T = 0; rs = 77; mySide = 1; canStrike = canHurl = false; excite = .2f; flash = frameFlash = shake = 0; memset(lampFlash, 0, sizeof lampFlash); frameGood = false; reset(); cam.p = V(0, 24, -52); cam.look = V(0, 4, 0); cam.ty = .45f; want = cam; cut = true;
        u32 s = 4711; for (int j = 0; j < 19; j++) { float rr = 66 + j * 2.2f + 1.15f, y = 2 + j * 1.6f; int n = (int)(2 * PI * rr / .66f); for (int i = 0; i < n; i++) { float a_ = 2 * PI * (i + .5f) / n; int seg = (int)(a_ / (2 * PI) * 150); if (seg % 10 == 0 || rnd01(s) > .92f - j * .008f) continue; Fan f_; f_.p = V(sinf(a_) * rr, y, cosf(a_) * rr); f_.c = cosf(a_); f_.s = sinf(a_); f_.r = rnd01(s); fans.push_back(f_); } }
        LOG("crowd: %d", (int)fans.size());
    }
    void reset() { parts.clear(); trail.clear(); rec.clear(); cap[0] = big[0] = sub[0] = fb1[0] = fb2[0] = speed[0] = 0; capT = bigT = fbT = speedT = markT = 0; cardT = 99; replayOn = replayWant = false; replayT = 0; contactAt = lastDialAt = -99; playDir = V(0, 0, 1); allowReplay = true; lastM = 0; aimX = 0; aimY = .85f; meter = 0; meterV = meterPow = 0; pick = 0; lastHour = 6; exitKmh = 0; lastErrN = 0; mark = V(0, 0, 0); markGood = false; cut = true; }
    float rr(float a, float b) { return a + (b - a) * rnd01(rs); }
    vec3 rd() { return norm(V(rr(-1, 1), rr(-1, 1), rr(-1, 1)) + V(0, .001f, 0)); }

    // ------------------------------------------------------------------ words
    void say(const char* f, ...) { va_list a; va_start(a, f); vsnprintf(cap, sizeof cap, f, a); va_end(a); capT = 4.2f; }
    void splash(const char* b, const char* s, Col c, float t = 2.6f) { snprintf(big, sizeof big, "%s", b); snprintf(sub, sizeof sub, "%s", s); bigC = c; bigT = t; }
    int any(int n) { return rndi(rs, n); }
    static const char* ord(int n) { static const char* W[10] = { "OPENING", "SECOND", "THIRD", "FOURTH", "FIFTH", "SIXTH", "SEVENTH", "EIGHTH", "NINTH", "EXTRA" }; return n >= 1 && n <= 10 ? W[n == 1 ? 0 : n - 1] : "EXTRA"; }
    float pan(vec3 p) { vec3 d = p - cam.p; return clampf(dot(d, cr) / tmax(6.0f, len(d)), -1, 1) * .6f; }
    void puff(vec3 p, int n, Col c, float sp, float size, bool add = false, float life = .7f) { for (int i = 0; i < n; i++) { Part q = { p, rd() * rr(.2f, 1) * sp + V(0, sp * .5f, 0), life * rr(.6f, 1.2f), 0, size * rr(.6f, 1.3f), add ? 0 : size * 1.5f, 1.5f, add ? 3.f : 1.5f, c, 0, add }; q.max = q.life; if (parts.size() < 2500) parts.push_back(q); } }

    void onEvent(const MEv& e) {
        Match& g = *m; const Player* pl = 0; if (e.type == E_STRIKER || e.type == E_CONTACT || e.type == E_TALLY || e.type == E_DIAL || e.type == E_BOUNDER || e.type == E_GIFT || e.type == E_SNARED || e.type == E_LATCHED || e.type == E_CATCH || e.type == E_DROP) pl = &g.P(e.a & 1, e.b % 7);
        char s[96]; bool mine = e.a == mySide;
        switch (e.type) {
        case E_INTRO: say("GOOD EVENING FROM UNDER THE LIGHTS. %s %s AT %s %s.", g.tm[0]->city, g.tm[0]->name, g.tm[1]->city, g.tm[1]->name); A->play(S_ORGAN, .3f, 1, 0, 1.2f); excite = .5f; break;
        case E_STRIKER: { cardT = 0; const Line& l = g.st[e.a & 1][e.b % 7]; if (l.stands > 1 || l.tallies) say("NUMBER %d, %s %s. %d TALL%s TODAY.", pl->num, pl->first, pl->last, l.tallies, l.tallies == 1 ? "Y" : "IES"); else say("NOW STRIKING: NUMBER %d, %s %s.", pl->num, pl->first, pl->last); if (any(3) == 0) A->play(S_ORGAN, .22f); break; }
        case E_HURLSTART: markT = 0; fbT = 0; break;
        case E_RELEASE: snprintf(speed, sizeof speed, "%s  %d KM/H", HURL_NAME[g.hp.type % H_COUNT], (int)(g.hp.kmh + .5f)); speedT = 3.2f; A->play(S_WHOOSH, .25f, 1.2f); trail.clear(); break;
        case E_SKIP: A->play(S_SKIP, e.a ? .5f : .35f, e.a ? rr(.95f, 1.05f) : .7f, pan(e.p)); puff(e.p, 10, e.a ? C(.55f, .57f, .62f, .5f) : C(.5f, .38f, .25f, .6f), 1.6f, .10f); break;
        case E_SWING: A->play(S_WHOOSH, .5f, 1.0f); break;
        case E_POP: A->play(S_POP, .55f, rr(.92f, 1.08f)); break;
        case E_LOCK: { A->play(S_FRAME, .4f); frameFlash = 1; frameGood = true; excite = tmax(excite, .4f); markSet(true); static const char* L[4] = { "THROUGH THE FRAME. LOCK %d.", "LOOKED AT IT ALL THE WAY IN. LOCK %d.", "PERFECT SKIP, RIGHT THROUGH THE FRAME. THAT'S LOCK %d.", "NO OFFER, AND THAT'S A LOCK. NUMBER %d." }; say(L[any(4)], tmin(3, g.locks)); if (g.locks >= 3 || g.lastRes == 1) lockedOut(); break; }
        case E_WHIFF: { bool ok = e.g > .5f; excite = tmax(excite, .4f); markSet(g.hp.inFrame); static const char* L[3] = { "SWUNG ON AND MISSED.", "CUT RIGHT THROUGH IT.", "NOTHING BUT NIGHT AIR." }; say("%s LOCK %d.", L[any(3)], tmin(3, tmax(1, g.locks))); if (canStrike) { if (ok) feedback("MISSED THE BALL", "TIMING WAS FINE, AIM WAS OFF", AMBER); else { snprintf(s, sizeof s, "%d MS %s", (int)(fabsf(e.f) * 1000), e.f < 0 ? "TOO SOON" : "TOO LATE"); feedback(e.f < 0 ? "WAY EARLY" : "WAY LATE", s, RED); } } if (g.lastRes == 1 && g.phase == PH_DEAD) lockedOut(); break; }
        case E_DEAD: { markSet(false); if (!e.a) { static const char* L[2] = { "MISSED THE SLATE. DEAD HURL.", "OFF THE STONE, INTO THE DIRT. DEAD." }; say("%s", L[any(2)]); } else { static const char* L[3] = { "WIDE OF THE FRAME. DEAD HURL.", "JUST OUTSIDE, GOOD EYE.", "STAYED OFF IT. DEAD HURL." }; say("%s", L[any(3)]); } break; }
        case E_GIFT: splash("GIFT TALLY", "FOUR DEAD HURLS", CYAN); say("FOUR DEAD HURLS. %s TAKES THE GIFT.", pl->last); A->play(S_CHIME, .4f); excite = .5f; break;
        case E_CONTACT: { float en = e.f; lastErrN = en; exitKmh = e.g * 3.6f; bool hard = e.g > 22; A->play(hard ? S_CRACK : S_CLANK, hard ? .95f : .7f, rr(.94f, 1.06f)); puff(e.p, 14, C(1, .8f, .4f, .9f), 5, .035f, true, .3f); excite = tmax(excite, hard ? .7f : .45f); shake = hard ? .5f : .2f; contactAt = T; vec3 v = g.fb.v; v.y = 0; if (g.phase != PH_PLAY || len(v) < 1) { int hs = pl->hand ? -1 : 1; float ph = -hs * en * 175 * PI / 180; v = V(sinf(ph), 0, cosf(ph)); } playDir = norm(v); trail.clear(); cut = true;
            if (canStrike) { snprintf(s, sizeof s, "%s   %d KM/H OFF THE PADDLE", HOUR_WORD[hourOf(playDir)], (int)exitKmh); feedback(fabsf(en) < .12f ? "ON TIME" : en < 0 ? (en < -.6f ? "VERY EARLY" : "EARLY") : (en > .6f ? "VERY LATE" : "LATE"), s, fabsf(en) < .12f ? GREEN : GOLD); }
            say("%s %s TOWARD %s...", e.g > 30 ? "CRUSHED" : hard ? "STRUCK WELL" : "A SOFT TOUCH", fabsf(en) < .3f ? "STRAIGHT BACK" : en < 0 ? "OUT EARLY AND SWEPT" : "LATE AND PUSHED", HOUR_WORD[hourOf(playDir)]); break; }
        case E_BOUNCE: A->play(S_THUD, clampf(e.f / 30, .05f, .4f), 1.3f, pan(e.p)); puff(e.p, 5, C(.35f, .42f, .22f, .5f), 1.2f, .12f); break;
        case E_WALL: A->play(S_THUD, .7f, .8f, pan(e.p)); say("OFF THE RIM AND BACK INTO PLAY."); excite = tmax(excite, .6f); break;
        case E_CATCH: A->play(S_POP, .35f, .9f, pan(e.p)); break;
        case E_DROP: A->play(S_THUD, .5f, 1, pan(e.p)); say("%s CAN'T HOLD IT! IT'S LOOSE!", pl->last); excite = .7f; A->play(S_AWW, .3f); break;
        case E_THROW: A->play(S_WHOOSH, .3f, .9f, pan(e.p)); break;
        case E_LATCHCATCH: A->play(S_POP, .7f); break;
        case E_LAMP: A->play(S_CHIME, .35f, 1.2f); lampFlash[e.a & 3] = 1; break;
        case E_RUNGO: say(e.c ? "TURNING FOR HOME..." : "THE STRIKER GOES!"); excite = tmax(excite, .6f); break;
        case E_TALLY: A->play(S_CHEER, mine ? .5f : .3f); A->play(S_CHIME, .5f); snprintf(s, sizeof s, "%s BEATS THE THROW", pl->last); splash(e.c > 1 ? "AND ANOTHER!" : "TALLY!", s, GREEN, 2.0f); say("SAFE AT THE PIN! %s", e.c > 1 ? "AND THEY COULD GO AGAIN!" : "THAT'S A TALLY."); excite = .9f; break;
        case E_DIAL: { int h = e.c; lastHour = h; A->play(S_HORN, .4f); A->play(S_CHEER, .85f); A->play(S_CHEER, .5f, .87f, .3f, .3f); snprintf(s, sizeof s, "%s O'CLOCK   +%d TALLIES", h == 12 ? "TWELVE" : HOUR_WORD[h], (int)e.f); splash(h == 12 ? "MIDNIGHT!" : "DIALED!", s, h == 12 ? CYAN : GOLD, 3.2f); static const char* L[4] = { "IT IS HIGH, IT IS GONE, OVER THE RIM AT %s!", "GOODNIGHT! %s O'CLOCK AND ALL IS WELL!", "WAY OUT OF HERE AT %s!", "THAT ONE'S IN THE SEATS AT %s!" }; if (h == 12) say("STRAIGHT BEHIND THE PIN! THAT IS MIDNIGHT! SIX TALLIES FOR %s!", pl->last); else say(L[any(4)], HOUR_WORD[h]); excite = 1.3f; flash = .25f; lastDialAt = T; if (allowReplay) replayWant = true; break; }
        case E_BOUNDER: A->play(S_CHEER, .4f); splash("BOUNDER", "ONE HOP OVER THE RIM   +1", CYAN, 2.2f); say("ONE HOP AND OVER THE RIM. A BOUNDER, WORTH ONE."); excite = .7f; break;
        case E_SNARED: A->play(S_POP, .8f, .85f); A->play(mine ? S_CHEER : S_AWW, .5f); snprintf(s, sizeof s, "CAUGHT BY %s %s", pl->first, pl->last); splash("SNARED", s, mine ? GREEN : RED); say("%s HAS IT! SNARED ON THE FLY.", pl->last); excite = .8f; break;
        case E_LATCHED: A->play(mine ? S_AWW : S_CHEER, .5f); splash("LATCHED!", "CAUGHT BETWEEN THE CIRCLES", mine ? RED : GREEN); say("THE BALL BEATS %s TO THE PIN! LATCHED!", pl->last); excite = .8f; break;
        case E_STILL: if (g.lastRes == 1 || e.a >= 3) { lockedOut(); say("NOWHERE TO RUN, AND THAT'S THE THIRD LOCK."); } else say("STAYED HOME. A STILL BALL COUNTS AS LOCK %d.", e.a); break;
        case E_SAFEHOLD: break;
        case E_SIDEOUT: if (e.b) { splash("CURFEW", "TWELVE TALLIES IN A TURN, SIDES CHANGE", CYAN); say("THAT'S CURFEW! THE %s HAVE DONE ENOUGH DAMAGE FOR ONE TURN.", g.tm[e.a & 1]->name); } else say("THREE DOWN. THAT RETIRES THE %s IN THE %s TURN.", g.tm[e.a & 1]->name, ord(g.turn)); break;
        case E_GAMEOVER: A->play(S_HORN, .4f, .8f); A->play(S_CHEER, .8f); excite = 1.2f; if (e.a < 2) { snprintf(s, sizeof s, "%d - %d", tmax(g.score[0], g.score[1]), tmin(g.score[0], g.score[1])); char b[64]; snprintf(b, sizeof b, "%s WIN", g.tm[e.a]->name); splash(b, s, GOLD, 5); say("AND THAT IS THE BALLGAME! %s %s TAKE IT!", g.tm[e.a]->city, g.tm[e.a]->name); } else splash("DEAD EVEN", "THE CLOCK RUNS OUT", GOLD, 5); break;
        default: break;
        }
    }
    void lockedOut() { splash("LOCKED OUT", "THREE LOCKS", canHurl ? GREEN : canStrike ? RED : GOLD); A->play(S_CHEER, .35f); excite = .7f; }
    void feedback(const char* a, const char* b, Col c) { snprintf(fb1, sizeof fb1, "%s", a); snprintf(fb2, sizeof fb2, "%s", b); fbC = c; fbT = 2.4f; }
    void markSet(bool good) { mark = m->hp.at(m->hp.tf); markT = 2.6f; markGood = good; }

    // ------------------------------------------------------------------ world
    Scene grab() const {
        Scene s; const Match& g = *m; memcpy(s.act, g.act, sizeof s.act); s.n = g.nAct; s.ball = g.bp; s.ballHand = g.bst == B_HAND; s.ballOn = g.bst != B_NONE && g.bst != B_GONE; s.ballHolder = g.bst == B_HELD ? g.holder : g.bst == B_HAND ? 0 : -1; s.runSt = g.runSt; s.lamp = g.lamp; s.t = T; s.hurlT = g.ht; s.side0 = g.off(); s.play = g.phase == PH_PLAY || g.phase == PH_DEAD; if (g.phase == PH_SWITCH || g.phase == PH_INTRO || g.phase == PH_OVER) { s.ballOn = false; }
        if (g.phase == PH_PREHURL) { s.ballHand = true; s.ballHolder = 0; } return s;
    }
    Look lookOf(int side, int slot) const {
        Look L; memset(&L, 0, sizeof L); L.num = -1; L.cap = true; L.h = 1; if (side > 1) { L.shirt = C(.07f, .07f, .08f); L.trim = C(.9f, .9f, .9f); L.pants = C(.3f, .31f, .34f); L.skin = C3(SKIN[2]); return L; }
        const Team& t = *m->tm[side]; const Player& p = t.p[slot]; bool swap = side == 0 && m->tm[0] == m->tm[1]; L.shirt = C3(swap ? t.c2 : t.c1); L.trim = C3(swap ? t.c1 : t.c2); L.pants = side == 1 ? C(.86f, .86f, .84f) : C(.46f, .48f, .52f); L.skin = C3(SKIN[p.skin % 6]); L.h = p.height; L.mirror = p.hand != 0; L.num = p.num; L.seed = side * 7.0f + slot * 1.3f; return L;
    }
    void quad(vec3 p, float s, Col c, bool add, int shape) { vec3 rel = p - cam.p, r = cr * s, u = cu * s; float a = add ? 0 : c.a; vec3 P[4] = { rel - r - u, rel + r - u, rel + r + u, rel - r + u }; static const float U[4] = { -1, 1, 1, -1 }, W[4] = { -1, -1, 1, 1 }; push4(P, U, W, C(c.r * c.a, c.g * c.a, c.b * c.a, a), shape); }
    void push4(const vec3* P, const float* U, const float* W, Col pc, int shape) { static const int ix[6] = { 0, 1, 2, 0, 2, 3 }; for (int k = 0; k < 6; k++) { int i = ix[k]; FxV v = { P[i], U[i], W[i], (float)shape, pc.r, pc.g, pc.b, pc.a }; F->fx.push_back(v); } }
    void flat(vec3 p, float sx, float sz, Col c, int shape, bool add = false) { vec3 rel = p - cam.p; vec3 P[4] = { rel + V(-sx, 0, -sz), rel + V(sx, 0, -sz), rel + V(sx, 0, sz), rel + V(-sx, 0, sz) }; static const float U[4] = { -1, 1, 1, -1 }, W[4] = { -1, -1, 1, 1 }; push4(P, U, W, C(c.r * c.a, c.g * c.a, c.b * c.a, add ? 0 : c.a), shape); }
    void streak(vec3 a, vec3 b, float w, Col c) { vec3 ra = a - cam.p, rb = b - cam.p; if (len(rb - ra) < 1e-4f) return; vec3 sd = norm(cross(rb - ra, ra)) * w; vec3 P[4] = { ra - sd, ra + sd, rb + sd, rb - sd }; static const float U[4] = { -1, 1, 1, -1 }, W[4] = { 0, 0, 0, 0 }; push4(P, U, W, C(c.r * c.a, c.g * c.a, c.b * c.a, 0), 1); }

    void stadium() {
        m3 I = ident3(); vec3 one = V(1, 1, 1), z = V(0, 0, 0); FrameDesc& f = *F; const Team& h = *m->tm[1]; const Team& w = *m->tm[0];
        putInst(f, M_GROUND, I, one, z, WHITE, 1); putInst(f, M_STANDS, I, one, z, WHITE, 7); putInst(f, M_ROOF, I, one, z, WHITE, 8); putInst(f, M_RIM, I, one, z, WHITE, 6); putInst(f, M_NUMERALS, I, one, z, C(1, .86f, .45f), 4, .2f); putInst(f, M_SLATE, I, one, z, WHITE, 9); putInst(f, M_TOE, I, one, V(0, 0, TOE_Z), WHITE, 7);
        putInst(f, M_FRAME, I, one, V(0, 0, FRAME_Z), WHITE, 8); Col g = mixc(C(.25f, .75f, 1), frameGood ? C(.3f, 1, .4f) : C(1, .3f, .2f), frameFlash); putInst(f, M_FRAMEGLOW, I, one, V(0, 0, FRAME_Z), g, 4, .5f + 3 * frameFlash);
        for (int i = 0; i < 4; i++) { vec3 p = lampPos(i); putInst(f, M_LAMP, I, one, p, WHITE, 8); putInst(f, M_LAMPHEAD, I, one, p, C(1, .55f, .15f), 4, .1f + 4 * lampFlash[i]); quad(p + V(0, 2.55f, 0), .55f + .5f * lampFlash[i], C(1, .5f, .15f, .35f + .5f * lampFlash[i]), true, 0); }
        for (int i = 0; i < 8; i++) { float a = (i + .5f) * PI / 4; vec3 d = V(sinf(a), 0, cosf(a)); m3 M; M.c[0] = V(d.z, 0, -d.x); M.c[1] = V(0, 1, 0); M.c[2] = d; vec3 p = d * 106.0f + V(0, 45, 0); putInst(f, M_TOWER, M, one, p, WHITE, 8); putInst(f, M_LIGHTBANK, M, one, p, C(1, .97f, .88f), 4, 5); quad(p + V(0, 19.7f, 0) - d * 1.5f, 13, C(1, .93f, .8f, .22f), true, 0); }
        float ex = clampf(excite, 0, 1.3f); Col hc = C3(h.c1), hc2 = C3(h.c2), wc = C3(w.c1), wc2 = C3(w.c2); vec3 half = V(R->W > 0 ? tx : 1, ty, 0);
        for (size_t i = 0; i < fans.size(); i++) { const Fan& a = fans[i]; vec3 rel = a.p - cam.p; float zd = dot(rel, cf); if (zd < 1 || fabsf(dot(rel, cr)) > zd * half.x + 2 || fabsf(dot(rel, cu)) > zd * half.y + 2) continue; bool away = a.r * 97 - floorf(a.r * 97) < .22f; float hop = tmax(0.0f, sinf(T * (6 + a.r * 4) + a.r * 60)) * tmax(0.0f, ex - .35f) * .55f; Inst k; memset(&k, 0, sizeof k);
            k.r[0] = -a.c; k.r[2] = -a.s; k.r[3] = a.p.x; k.r[5] = 1; k.r[7] = a.p.y + hop; k.r[8] = a.s; k.r[10] = -a.c; k.r[11] = a.p.z; Col c1 = away ? wc : hc, c2 = away ? wc2 : hc2; k.tint[0] = c1.r; k.tint[1] = c1.g; k.tint[2] = c1.b; k.misc[0] = 5; k.misc[3] = a.r; k.ext[0] = c2.r; k.ext[1] = c2.g; k.ext[2] = c2.b; f.inst[M_FAN].push_back(k); }
        // camera flashes in the seats
        if (fans.size()) for (int i = 0; i < (int)(1 + ex * 6); i++) if (rnd01(rs) < .12f + ex * .5f) { const Fan& a = fans[rndi(rs, (int)fans.size())]; quad(a.p + V(0, .9f, 0), .5f, C(1, 1, 1, .9f), true, 0); }
        m3 B; B.c[0] = V(-1, 0, 0); B.c[1] = V(0, 1, 0); B.c[2] = V(0, 0, -1); vec3 bc = V(0, 21, 82); const float bs = .6f; if (backdropOn) return; putInst(f, M_BOARD, B, one * bs, bc, WHITE, 8); char l[3][24]; snprintf(l[0], 24, "%s %3d", w.abbr, m->score[0]); snprintf(l[1], 24, "%s %3d", h.abbr, m->score[1]); snprintf(l[2], 24, "TURN %d", m->turn);
        for (int r = 0; r < 3; r++) { float cs = .78f; int tw = -1; for (const char* c = l[r]; *c; c++) tw += g_font.get(*c).skW + 1; float x = -tw * cs * .5f; Col c = r == 0 ? C(1, .75f, .3f) : r == 1 ? C(1, .75f, .3f) : C(.4f, .9f, 1); for (const char* p = l[r]; *p; p++) { const FontGlyph& gl = g_font.get(*p); for (int cy = 0; cy < 7; cy++) for (int cx = 0; cx < gl.skW; cx++) if (gl.sk[cy] >> cx & 1) putInst(f, M_BULB, B, V(cs * .8f, cs * .8f, .2f) * bs, bc + mul(B, V(x + (cx + .5f) * cs, 8.6f - r * 6.2f - (cy + .5f) * cs, 1.1f) * bs), c, 4, .8f); x += (gl.skW + 1) * cs; } }
    }
    void people(const Scene& s) {
        for (int i = 0; i < s.n; i++) { const Actor& a = s.act[i]; Look L = lookOf(a.side, a.slot); bool def = i < 7; L.mitt = def; L.paddle = i == 7 && !(s.play && (a.anim == A_RUN || s.runSt != RU_PIN)); int an = a.anim; if (def && i == 0 && an == A_IDLE) L.mitt = true; if (i == 7) L.cap = true;
            if (m->phase == PH_OVER && !replayOn && a.side < 2) an = a.side == m->winner ? A_CHEER : A_SAD; float t = a.at; if (an == A_READY || an == A_IDLE || an == A_RUN || an == A_CHEER || an == A_STANCE || an == A_CROUCH) t = s.t;
            Pose p = posePerson(an, t, L.seed); vec3 pos = a.p; if (i == 0 && len(V(pos.x, 0, pos.z - TOE_Z)) < 1.7f) pos.y = .15f; Hands H = drawPerson(*F, pos, a.yaw, p, L); flat(V(pos.x + .12f, pos.y + .035f, pos.z + .15f), .62f, .62f, C(0, 0, 0, .55f), 4); flat(V(pos.x - .55f, .03f, pos.z + .65f), .9f, .9f, C(0, 0, 0, .20f), 4);
            if (s.ballOn && s.ballHolder == i) ball(i == 0 && s.ballHand ? H.r : H.l, BALL_R, false); }
        if (s.ballOn && s.ballHolder < 0) ball(s.ball, BALL_R, true);
    }
    void ball(vec3 p, float r, bool fly) { float d = len(p - cam.p); float k = fly ? clampf(d * (m->phase == PH_HURL ? .0062f : .0048f), r * 1.25f, .30f) : r; m3 M = mm(rx(T * 17), rz(T * 9)); putInst(*F, M_BALL, M, V(k, k, k), p, WHITE, 10); if (fly) { quad(p, k * 2.6f, C(1, .6f, .2f, .35f), true, 0); flat(V(p.x, .045f, p.z), k * 1.6f + p.y * .01f, k * 1.6f + p.y * .01f, C(0, 0, 0, clampf(.65f - p.y * .012f, .2f, .65f)), 4); } }
    void drawTrail(bool hurl) { for (size_t i = 1; i < trail.size(); i++) { float a = (float)i / trail.size(); streak(trail[i - 1], trail[i], (hurl ? .035f : clampf(len(trail[i] - cam.p) * .003f, .04f, .16f)) * a, hurl ? C(1, .75f, .4f, .45f * a) : C(1, .8f, .45f, .6f * a)); } }
    void particles(float dt) { for (size_t i = 0; i < parts.size();) { Part& p = parts[i]; p.life -= dt; if (p.life <= 0) { parts[i] = parts.back(); parts.pop_back(); continue; } p.v = p.v * expf(-p.drag * dt); p.v.y -= p.grav * dt; p.p += p.v * dt; if (p.p.y < .02f) p.p.y = .02f; p.size += p.grow * dt; quad(p.p, p.size, fade(p.c, p.life / p.max), p.add, p.shape); i++; } }

    // ------------------------------------------------------------------ cameras
    static Camera duelCam() { Camera c; c.p = DUEL_CAM; c.look = V(0, 1.08f, .5f); c.ty = .285f; return c; }
    void setView(const Camera& c, float aspect) { cam = c; vec3 p = c.p; if (shake > 0) p += V(rr(-1, 1), rr(-1, 1), 0) * (shake * .035f); cam.p = p; cf = norm(c.look - p); vec3 up = V(0, 1, 0); cr = norm(cross(cf, up)); cu = cross(cr, cf); ty = c.ty; tx = c.ty * aspect; ViewDesc& v = F->view; v.cam = p; v.r = cr; v.u = cu; v.f = cf; v.tx = tx; v.ty = ty; v.zn = .12f; v.zf = 500; }
    void orbit(float a, float r, float h, vec3 look, float t) { want.p = V(sinf(a) * r, h, cosf(a) * r); want.look = look; want.ty = t; }
    // where on the frame's plane a point of the screen is, seen from the duel camera
    static void screenToFrame(float nx, float ny, float aspect, float& x, float& y) { Camera c = duelCam(); vec3 f = norm(c.look - c.p), r = norm(cross(f, V(0, 1, 0))), u = cross(r, f); vec3 d = f + r * (nx * c.ty * aspect) - u * (ny * c.ty); float t = (FRAME_Z - c.p.z) / d.z; vec3 p = c.p + d * t; x = p.x; y = p.y; }
    bool toUi(vec3 p, const Ui& u, float& x, float& y) const { vec3 rel = p - cam.p; float z = dot(rel, cf); if (z < .1f) return false; x = (dot(rel, cr) / z / tx * .5f + .5f) * u.W; y = (-dot(rel, cu) / z / ty * .5f + .5f) * Ui::H; return true; }

    void direct(float dt) {   // picks the shot
        Match& g = *m; float k = 4; bool snap = cut; cut = false; static int lastPh = -1; if (g.phase != lastPh) { if (!(g.phase == PH_HURL && lastPh == PH_PREHURL) && !(g.phase == PH_PREHURL && lastPh == PH_HURL) && g.phase != PH_DEAD) snap = true; lastPh = g.phase; }
        static bool wasCard = false; bool card = g.phase == PH_PREHURL && cardT < 1.75f; if (card != wasCard) snap = true; wasCard = card;
        switch (g.phase) {
        case PH_INTRO: { float u = ss(0, 6, g.phaseT); orbit(-1.2f + u * 2.6f, lerpf(58, 20, u), lerpf(34, 5, u), V(0, lerpf(12, 1.5f, u), 0), .46f); break; }
        case PH_PREHURL: case PH_HURL: if (card) { const Actor& a = g.act[7]; float sx = a.p.x > 0 ? -1.0f : 1.0f; want.p = a.p + V(sx * (3.0f - .25f * cardT), 1.35f, 1.9f + .2f * cardT); want.look = a.p + V(sx * -.9f, 1.15f, -.1f); want.ty = .33f; } else want = duelCam(); k = 30; break;
        case PH_PLAY: case PH_DEAD: { if (g.phase == PH_DEAD && (g.lastRes == 1 || g.lastRes == 2) && T - contactAt > g.phaseT + 9) { const Actor& a = g.act[7]; float sx = a.p.x > 0 ? -1.0f : 1.0f; want.p = a.p + V(sx * 3.6f, 1.7f, 2.6f); want.look = a.p + V(0, 1.2f, 0); want.ty = .33f; if (g.phaseT < dt * 1.5f) snap = true; break; }
            if (T - contactAt > 60) { want = duelCam(); break; }
            vec3 b = g.bp; b.y *= .7f; bool home = g.bst == B_THROWN || (g.bst == B_HELD && g.holder == 1) || (g.bst == B_HELD && g.runSt != RU_PIN); float bd = len(V(b.x, 0, b.z)); want.p = playDir * (-27 + bd * .28f) + V(0, 15 + bd * .06f, 0); want.look = home ? mix(b, g.rp, .6f) * .75f : mix(V(0, 0, 0), b, clampf(.35f + bd * .011f, 0, .95f)); want.ty = lerpf(.42f, .30f, clampf(bd / 60, 0, 1)); if (g.runSt != RU_PIN && !home) { want.p = playDir * -37.0f + V(0, 24, 0); want.look = mix(want.look, g.rp, .5f); want.ty = .42f; } k = 5; break; }
        case PH_SWITCH: orbit(T * .12f, 50, 22, V(0, 5, 0), .46f); break;
        default: orbit(T * .15f, 26, 7, V(0, 2, 0), .42f); break;
        }
        if (snap) cam = want; else { float a = 1 - expf(-k * dt); cam.p = mix(cam.p, want.p, a); cam.look = mix(cam.look, want.look, a); cam.ty = lerpf(cam.ty, want.ty, a); }
    }
    // ---- replays: the last few seconds are always on tape
    void record() { if (rec.size() > 1500) rec.erase(rec.begin(), rec.begin() + 500); rec.push_back(grab()); }
    bool startReplay() { replayWant = false; if (rec.size() < 30 || rec.back().t - contactAt > 14) return false; replayOn = true; replayT = contactAt - .75f; A->play(S_WHOOSH, .5f, .6f); cut = true; trail.clear(); return true; }
    const Scene* replayFrame(float dt, float aspect) {
        float since = replayT - contactAt; replayT += dt * (since < .35f ? .32f : .8f); size_t i = 0; while (i + 1 < rec.size() && rec[i + 1].t <= replayT) i++; if (replayT > rec.back().t || since > 5.5f) { replayOn = false; cut = true; return 0; }
        const Scene& s = rec[i]; vec3 side = V(-playDir.z, 0, playDir.x); Camera c; if (since < .3f) { float sx = s.act[7].p.x > 0 ? -1.0f : 1.0f; c.p = V(sx * 3.2f, .9f, 2.4f) ; c.look = V(0, 1.0f, .2f); c.ty = .36f; if (cut) cam = c; cut = false; } else { vec3 b = s.ball; c.p = b - playDir * 7.0f + side * 2.2f + V(0, 1.6f, 0); c.p.y = tmax(c.p.y, .8f); float r = len(V(c.p.x, 0, c.p.z)); c.p.y = tmax(c.p.y, standY(r) + 1.5f); c.look = b + playDir * 3.0f; c.ty = .42f; float a = 1 - expf(-7 * dt); if (len(cam.p - c.p) > 30) a = 1; c.p = mix(cam.p, c.p, a); c.look = mix(cam.look, c.look, a); }
        setView(c, aspect); return &s;
    }

    // ------------------------------------------------------------------ one frame of the world
    void frame(float dt, float aspect, bool backdrop) {
        backdropOn = backdrop; T += dt; cardT += dt; excite = damp(excite, m->phase == PH_PLAY ? .45f : .18f, .55f, dt); flash = tmax(0.0f, flash - dt * .8f); frameFlash = tmax(0.0f, frameFlash - dt * 1.4f); for (int i = 0; i < 4; i++) lampFlash[i] = tmax(m->phase == PH_PLAY && m->runSt == RU_LAMP && m->lamp == i ? .8f : 0.0f, lampFlash[i] - dt * .7f); shake = tmax(0.0f, shake - dt * 1.6f);
        capT -= dt; bigT -= dt; fbT -= dt; speedT -= dt; markT -= dt; F->clear(); F->time = T; F->flash = flash;
        const Scene* rp = 0; if (replayOn) rp = replayFrame(dt, aspect);
        Scene now = grab();
        if (!rp) { if (backdrop) { cut = false; orbit(T * .06f + 2.4f, 47, 21, V(0, 6, 0), .45f); cam = want; } else direct(dt); setView(cam, aspect); if (!backdrop && (m->phase == PH_PREHURL || m->phase == PH_HURL || m->phase == PH_PLAY || (m->phase == PH_DEAD && m->phaseT < 4.2f))) record(); }
        const Scene& s = rp ? *rp : now; if (s.ballOn && s.ballHolder < 0) { trail.push_back(s.ball); size_t mx = s.play ? 40 : 14; if (trail.size() > mx) trail.erase(trail.begin(), trail.begin() + (trail.size() - mx)); } else if (trail.size()) trail.erase(trail.begin());
        stadium(); people(s); drawTrail(!s.play); particles(dt); F->replay = rp ? 1.0f : 0.0f;
        if (!rp && m->phase == PH_PLAY && m->bst == B_FREE && m->chaser >= 0) { flat(V(m->chaseP.x, .05f, m->chaseP.z), 1.4f, 1.4f, m->chaseFly ? C(1, .35f, .2f, .8f) : C(1, .9f, .4f, .5f), 3); }
        A->excite = clampf(excite, 0, 1);
    }

    // ------------------------------------------------------------------ graphics over the picture
    static Col ink(Col bg) { return lum(bg) > .55f ? INK : WHITE; }
    void scorebug(Ui& u) {
        Match& g = *m; float x = 34, y = 26; u.rect(x - 6, y - 6, 330, 84, C(.02f, .03f, .06f, .72f), 14);
        for (int s = 0; s < 2; s++) { const Team& t = *g.tm[s]; float yy = y + s * 37; Col c = C3(t.c1); u.plate(x + (1 - s) * 6, yy, 104, 34, c, 6); u.text(x + 18 + (1 - s) * 6, yy + 7, t.abbr, ink(c), 1.5f); u.plate(x + 108 + (1 - s) * 6, yy, 58, 34, C(.10f, .12f, .17f), 6); u.textf(x + 140 + (1 - s) * 6, yy + 7, WHITE, 1.5f, 1, "%d", g.score[s]); if (g.off() == s && g.phase != PH_OVER) { u.disc(x + 9 + (1 - s) * 6, yy + 17, 4, ink(c)); } }
        float cx = x + 186; u.textf(cx, y + 1, GOLD, 1, 0, "%s %d", g.half ? "~" : "^", g.turn); u.textf(cx + 44, y + 1, GRAY, 1, 0, "OF %d", tmax(g.turns, g.turn));
        const char* nm[3] = { "DEAD", "LOCK", "OUT" }; int v[3] = { g.deads, g.locks, g.outs }, mx[3] = { 3, 2, 2 }; Col pc[3] = { CYAN, GOLD, RED };
        for (int i = 0; i < 3; i++) { float yy = y + 20 + i * 17.5f; u.text(cx, yy, nm[i], GRAY, 1); for (int k = 0; k <= mx[i]; k++) { u.disc(cx + 66 + k * 15, yy + 7, 5.5f, C(0, 0, 0, .7f)); u.disc(cx + 66 + k * 15, yy + 7, 4.2f, k < v[i] ? pc[i] : C(.22f, .25f, .32f)); } }
    }
    void dialMap(Ui& u, bool values) {
        Match& g = *m; float r = 84, cx = u.W - r - 38, cy = r + 34; u.disc(cx, cy, r + 9, C(.02f, .03f, .06f, .72f), 48); u.disc(cx, cy, r - 12, C(.08f, .24f, .10f, .85f), 48); u.ring(cx, cy, r - 12, 2, C(.9f, .9f, .85f, .8f), 48); float k = (r - 12) / RIM_R;
        for (int h = 1; h <= 12; h++) { vec3 d = hourDir((float)h); int v = DIAL_VALUE[h]; Col c = v >= 6 ? CYAN : v == 5 ? GOLD : v == 4 ? AMBER : v == 3 ? WHITE : GRAY; float px = cx - d.x * (r - 1), py = cy - d.z * (r - 1); u.textf(px, py - 7, c, 1, 1, "%d", values ? v : h); u.line(cx - d.x * (r - 16), cy - d.z * (r - 16), cx - d.x * (r - 20), cy - d.z * (r - 20), 2, C(1, 1, 1, .5f)); }
        for (int i = 0; i < 4; i++) { vec3 p = lampPos(i); u.disc(cx - p.x * k, cy - p.z * k, 3, AMBER); } u.disc(cx, cy, 3, WHITE); u.rect(cx - .8f * k - 1, cy - SLATE_Z1 * k, 3, 6 * k, GRAY);
        Col dc = C3(g.tm[g.def()]->c1); if (lum(dc) < .18f) dc = C3(g.tm[g.def()]->c2); for (int i = 0; i < 7; i++) { vec3 p = g.act[i].p; u.disc(cx - p.x * k, cy - p.z * k, 4.2f, INK, 12); u.disc(cx - p.x * k, cy - p.z * k, 3.2f, dc, 12); }
        if (g.phase == PH_PLAY || g.phase == PH_DEAD) { vec3 p = g.rp; u.disc(cx - p.x * k, cy - p.z * k, 4.5f, WHITE, 12); vec3 b = g.bp; if (len(V(b.x, 0, b.z)) < 80) u.disc(cx - b.x * k, cy - b.z * k, 3.6f, C(1, .45f, .05f), 12); }
        u.text(cx, cy + r + 14, values ? "TALLIES BY HOUR" : "THE DIAL", GRAY, 1, 1);
    }
    void nameplate(Ui& u, float x, float y, int side, int slot, const char* role, bool right) {
        Match& g = *m; const Team& t = *g.tm[side]; const Player& p = t.p[slot]; const Line& l = g.st[side][slot]; Col c = C3(t.c1); float w = 292; u.rect(x, y, w, 56, C(.02f, .03f, .06f, .74f), right ? -8.f : 8.f); u.plate(x + 6, y + 6, 46, 44, c, 4); u.textf(x + 31, y + 17, ink(c), 1.5f, 1, "%d", p.num); char n[40]; snprintf(n, sizeof n, "%c. %s", p.first[0], p.last); u.fit(x + 66, y + 8, n, WHITE, 1.5f, 0, w - 78);
        if (slot == 0 && side == g.def()) { float st = 1 - g.fatigue() / .8f; u.textf(x + 66, y + 34, GRAY, 1, 0, "%s  %d HURL%s", role, g.hurlCount[side], g.hurlCount[side] == 1 ? "" : "S"); u.rect(x + 238, y + 37, 42, 7, C(0, 0, 0, .8f)); u.rect(x + 239, y + 38, 40 * st, 5, st > .5f ? GREEN : st > .25f ? GOLD : RED); }
        else u.textf(x + 66, y + 34, GRAY, 1, 0, "%s  %d TALL%s", role, l.tallies, l.tallies == 1 ? "Y" : "IES");
    }
    void hud(Ui& u, bool guestOrHuman) {
        Match& g = *m; float W = u.W, H = Ui::H; (void)guestOrHuman;
        if (replayOn) { u.plate(34, 30, 150, 38, C(.75f, .08f, .06f), 8); u.text(56, 39, "REPLAY", WHITE, 1.5f); u.text(W * .5f, H - 40, "SPACE TO SKIP", GRAY, 1, 1); captions(u); return; }
        if (g.phase == PH_INTRO) { intro(u); return; }
        if (g.phase == PH_SWITCH || g.phase == PH_OVER) { captions(u); if (g.phase == PH_SWITCH) linescore(u, 170); splashes(u); return; }
        scorebug(u); dialMap(u, g.phase != PH_PLAY || g.playT < 1.0f);
        bool duel = g.phase == PH_PREHURL || g.phase == PH_HURL;
        if (duel && cardT < 1.75f && g.phase == PH_PREHURL) { card(u); captions(u); return; }
        if (duel) { nameplate(u, 30, H - 150, g.def(), 0, "HURLER", false); nameplate(u, W - 322, H - 150, g.off(), g.strikerSlot(), "STRIKER", true); if (canStrike) strikeUi(u); if (canHurl) hurlUi(u); }
        if (speedT > 0 && g.phase != PH_PLAY) { float a = clampf(speedT * 2, 0, 1); u.rect(30, H - 188, 292, 30, C(.02f, .03f, .06f, .74f * a), 5); u.text(46, H - 180, speed, fade(GOLD, a), 1); }
        if (markT > 0 && duel) { float x, y; if (toUi(mark, u, x, y)) { Col c = fade(markGood ? GREEN : CYAN, clampf(markT, 0, 1)); u.ring(x, y, 11, 3, c, 24); u.disc(x, y, 4, c); } }
        if (fbT > 0) { float a = clampf(fbT * 2, 0, 1); u.text(W * .5f, 96, fb1, fade(fbC, a), 2, 1); u.text(W * .5f, 130, fb2, fade(WHITE, a), 1, 1); }
        if (g.phase == PH_PLAY) runUi(u);
        if (!(canHurl && g.phase == PH_PREHURL)) captions(u); splashes(u);
    }
    void captions(Ui& u) { if (capT <= 0) return; float a = clampf(capT * 2, 0, 1), w = Ui::width(cap, 1) + 60; w = tmin(w, u.W - 40); u.rect(u.W * .5f - w * .5f, Ui::H - 70, w, 32, C(.02f, .03f, .06f, .78f * a), 8); u.rect(u.W * .5f - w * .5f, Ui::H - 38, w, 2, fade(AMBER, a)); u.fit(u.W * .5f + 4, Ui::H - 61, cap, fade(WHITE, a), 1, 1, w - 30); }
    void splashes(Ui& u) { if (bigT <= 0) return; float a = clampf(bigT * 3, 0, 1); static float in = 0; in = bigT > 1.8f ? tmin(1.0f, in + .12f) : in; float y = 214, w = tmax(Ui::width(big, 5) + 150, Ui::width(sub, 1.5f) + 120); u.gradH(u.W * .5f - w * .5f, y, w * .5f, 122, C(bigC.r * .2f, bigC.g * .2f, bigC.b * .2f, 0), C(.02f, .03f, .06f, .85f * a)); u.gradH(u.W * .5f, y, w * .5f, 122, C(.02f, .03f, .06f, .85f * a), C(.02f, .03f, .06f, 0)); u.gradH(u.W * .5f - w * .4f, y + 2, w * .8f, 2, fade(bigC, a), fade(bigC, a)); u.gradH(u.W * .5f - w * .4f, y + 118, w * .8f, 2, fade(bigC, a), fade(bigC, a)); u.fit(u.W * .5f, y + 16, big, fade(bigC, a), 4, 1, u.W - 80); u.text(u.W * .5f, y + 88, sub, fade(WHITE, a), 1.5f, 1); }
    void card(Ui& u) {
        Match& g = *m; int side = g.off(), slot = g.strikerSlot(); const Team& t = *g.tm[side]; const Player& p = t.p[slot]; float a = ss(0, .25f, cardT) * (1 - ss(1.55f, 1.75f, cardT)), x = u.W - 520 + (1 - a) * 120, y = 330; Col c = C3(t.c1); u.rect(x, y, 480, 214, C(.02f, .03f, .06f, .82f * a), 20); u.plate(x + 16, y, 464, 52, C(c.r, c.g, c.b, a), 5); char n[40]; snprintf(n, sizeof n, "%s %s", p.first, p.last); u.fit(x + 38, y + 14, n, fade(ink(c), a), 2, 0, 360); u.textf(x + 462, y + 14, fade(ink(c), a), 2, 2, "%d", p.num);
        u.textf(x + 30, y + 64, fade(GRAY, a), 1, 0, "%s   %s   SWINGS %s", t.name, POS_NAME[p.pos % 3], p.hand ? "LEFT" : "RIGHT"); int r[4] = { R_STRIKE, R_POWER, R_EYE, R_SPEED }; for (int i = 0; i < 4; i++) { float yy = y + 90 + i * 28; u.text(x + 28 - i * 2, yy, RATING_NAME[r[i]], fade(WHITE, a), 1); u.rect(x + 130, yy + 2, 270, 11, C(0, 0, 0, .7f * a)); u.gradH(x + 130, yy + 2, 270 * p.rf(r[i]), 11, fade(mixc(c, WHITE, .2f), a), fade(GOLD, a)); u.textf(x + 450, yy, fade(WHITE, a), 1, 2, "%d", p.r[r[i]]); }
    }
    void intro(Ui& u) {
        Match& g = *m; float a = ss(.4f, 1.0f, g.phaseT), W = u.W; for (int s = 0; s < 2; s++) { const Team& t = *g.tm[s]; Col c = C3(t.c1); float x = s ? W * .5f + 40 + (1 - a) * 400 : W * .5f - 480 - (1 - a) * 400; u.plate(x, 250, 440, 120, C(c.r, c.g, c.b, .94f), 26); u.text(x + 40, 270, t.city, ink(c), 1.5f); u.fit(x + 30, 304, t.name, ink(c), 3.5f, 0, 380); }
        u.plate(W * .5f - 40, 278, 80, 64, C(.08f, .09f, .13f, 1), 14); u.text(W * .5f + 5, 296, "AT", GOLD, 2, 1); u.text(W * .5f, 206, "TONIGHT ON DIALBALL", fade(GOLD, a), 2, 1); u.textf(W * .5f, 392, fade(WHITE, a), 1.5f, 1, "%d TURNS   THREE OUTS A SIDE", g.turns); u.text(W * .5f, Ui::H - 100, "SPACE TO SKIP", GRAY, 1, 1); captions(u);
    }
    void linescore(Ui& u, float y) {
        Match& g = *m; int n = tmax(g.turns, g.turn); n = tmin(n, 12); float cw = 46, w = 220 + n * cw + 90, x = u.W * .5f - w * .5f; u.rect(x, y, w, 128, C(.02f, .03f, .06f, .84f), 10); for (int i = 0; i < n; i++) u.textf(x + 220 + i * cw + cw * .5f, y + 12, i + 1 == g.turn ? GOLD : GRAY, 1, 1, "%d", i + 1); u.text(x + w - 46, y + 12, "T", GOLD, 1, 1);
        for (int s = 0; s < 2; s++) { const Team& t = *g.tm[s]; Col c = C3(t.c1); float yy = y + 36 + s * 42; u.plate(x + 10, yy, 196, 36, c, 6); u.fit(x + 26, yy + 8, t.name, ink(c), 1.5f, 0, 168); for (int i = 0; i < n; i++) { bool pl = i + 1 < g.turn || (i + 1 == g.turn && (s == 0 || g.half == 1 || g.phase == PH_OVER)); if (pl) u.textf(x + 220 + i * cw + cw * .5f, yy + 8, WHITE, 1.5f, 1, "%d", g.perTurn[s][i]); else u.text(x + 220 + i * cw + cw * .5f, yy + 8, "-", GRAY, 1.5f, 1); } u.textf(x + w - 46, yy + 5, GOLD, 2, 1, "%d", g.score[s]); }
    }
    // ---- the player's own instruments
    void strikeUi(Ui& u) {
        Match& g = *m; float x, y; const Player& p = g.striker(); float k = .8f + .4f * p.rf(R_STRIKE); if (!toUi(V(aimX, aimY, FRAME_Z), u, x, y)) return; float px, py; toUi(V(aimX, aimY + 1, FRAME_Z), u, px, py); float ppm = fabsf(py - y); bool sw = g.sw.has; Col c = sw ? GOLD : WHITE;
        u.ring(x, y, RET_R[0] * k * ppm, 3, fade(c, .95f), 36); u.ring(x, y, RET_R[1] * k * ppm, 2, fade(RED, .7f), 30); u.ring(x, y, RET_R[2] * k * ppm, 1.5f, fade(CYAN, .45f), 40); u.line(x - 5, y, x + 5, y, 2, c); u.line(x, y - 5, x, y + 5, 2, c);
        if (g.phase == PH_PREHURL) { bool l = p.hand != 0; u.rect(u.W * .5f - 312, Ui::H - 124, 624, 46, C(.02f, .03f, .06f, .74f), 8); u.text(u.W * .5f, Ui::H - 118, "LEFT CLICK SWING   RIGHT CLICK POWER   E TAP", WHITE, 1, 1); u.text(u.W * .5f, Ui::H - 98, l ? "EARLY GOES RIGHT, LATE GOES LEFT, ON TIME GOES STRAIGHT" : "EARLY GOES LEFT, LATE GOES RIGHT, ON TIME GOES STRAIGHT", GRAY, 1, 1); }
    }
    void hurlUi(Ui& u) {
        Match& g = *m; const Player& h = g.hurler(); if (g.phase == PH_HURL || g.hurlReady) return; float x, y; if (toUi(V(aimX, aimY, FRAME_Z), u, x, y)) { float r = 15 + sinf(T * 6) * 2; u.ring(x, y, r, 3, AMBER, 30); u.disc(x, y, 3.5f, AMBER); }
        float bx = u.W * .5f - 250, by = Ui::H - 152; for (int i = 0; i < h.nh; i++) { bool on = i == pick; Col c = on ? C(.95f, .5f, .08f) : C(.10f, .13f, .20f, .9f); u.plate(bx + i * 127, by, 119, 40, c, 6); u.textf(bx + i * 127 + 12, by + 6, on ? INK : GRAY, 1, 0, "%d", i + 1); u.text(bx + i * 127 + 70, by + 6, HURL_NAME[h.hurl[i]], on ? INK : WHITE, 1, 1); float gr = h.grade[i] / 99.0f; u.rect(bx + i * 127 + 14, by + 27, 92, 5, C(0, 0, 0, .6f)); u.rect(bx + i * 127 + 14, by + 27, 92 * gr, 5, on ? INK : GOLD); }
        float mx = u.W * .5f - 230, my = Ui::H - 98, mw = 460; u.rect(mx - 8, my - 8, mw + 16, 38, C(.02f, .03f, .06f, .8f), 6); u.gradH(mx, my, mw, 22, C(.12f, .16f, .26f), C(.45f, .12f, .08f)); u.rect(mx + mw * .92f, my, mw * .08f, 22, C(.9f, .2f, .12f, .8f)); float sl = mx + mw * .15f; u.rect(sl - mw * .045f, my, mw * .09f, 22, C(.2f, .75f, .3f, .55f)); u.rect(sl - 2, my - 4, 4, 30, WHITE); if (meter == 2) u.rect(mx + mw * meterPow - 1.5f, my - 2, 3, 26, GOLD); if (meter) { float v = mx + mw * meterV; u.rect(v - 3, my - 6, 6, 34, AMBER); }
        u.rect(u.W * .5f - 262, my + 35, 524, meter == 0 ? 44.f : 24.f, C(.02f, .03f, .06f, .74f), 6); u.text(u.W * .5f, my + 40, meter == 0 ? "KEYS 1-4 PICK A HURL. AIM, THEN CLICK TO START" : meter == 1 ? "CLICK TO SET POWER" : "CLICK ON THE WHITE LINE", WHITE, 1, 1); if (meter == 0) u.text(u.W * .5f, my + 60, HURL_TIP[h.hurl[pick % tmax(1, (int)h.nh)]], GRAY, 1, 1);
    }
    void runUi(Ui& u) {
        Match& g = *m; if (!canStrike) return; const char* a = 0; const char* b = 0; if (g.runSt == RU_PIN && g.bst != B_OVER) { a = "SPACE: RUN FOR THE LAMP"; } else if (g.runSt == RU_OUT) { a = g.runQueue ? "ROUNDING THE LAMP..." : "SPACE: ROUND THE LAMP"; b = "S: TURN BACK"; } else if (g.runSt == RU_LAMP) a = "SPACE: RUN HOME"; else if (g.runSt == RU_HOME) a = "GET TO THE PIN!"; if (!a) return;
        float w = Ui::width(a, 1.5f) + 50; u.rect(u.W * .5f - w * .5f, Ui::H - 124, w, 36, C(.02f, .03f, .06f, .8f), 8); u.text(u.W * .5f + 4, Ui::H - 116, a, GOLD, 1.5f, 1); if (b) u.text(u.W * .5f, Ui::H - 144, b, WHITE, 1, 1);
        float x, y; if (toUi(g.rp + V(0, 2.4f, 0), u, x, y)) { float X[4] = { x - 9, x + 9, x, x }, Y[4] = { y - 12, y - 12, y, y }; Col c[4] = { GOLD, GOLD, GOLD, GOLD }; u.q4(X, Y, c); }
    }
};
