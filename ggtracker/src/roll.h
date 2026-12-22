// roll.h - ROLL A BEAT: picks sounds that fit a mood and writes a four bar starting point with them. It counts what it has handed
// out and always takes from the sounds used least, so combinations don't come back until everything has had a turn.
#pragma once
#include "demo.h"

static u16 g_rolled[NPRE];
static u32 g_rollRng = 0x51F15EEDu;

struct MoodDef { float bpm; int bass[2], chords[3], tune[4], air[3], extra[2]; int stabs; };
static const MoodDef MOODS[M_COUNT] = {
    { 150, { CAT_808, CAT_808 }, { CAT_APAD, CAT_SYNTH, CAT_SYNTH }, { CAT_ALEAD, CAT_CHIME, CAT_PLK, CAT_PNO }, { CAT_ATMO, CAT_VOICE, CAT_ATMO }, { CAT_BELL, CAT_BELL }, 0 },
    { 142, { CAT_808, CAT_808 }, { CAT_APAD, CAT_EPNO, CAT_SYNTH }, { CAT_CHIME, CAT_PLK, CAT_GTR, CAT_ALEAD }, { CAT_VOICE, CAT_ATMO, CAT_FIG }, { CAT_FINGER, CAT_FINGER }, 0 },
    { 128, { CAT_808, CAT_ABASS }, { CAT_EPNO, CAT_PNO, CAT_EPNO }, { CAT_ALEAD, CAT_GTR, CAT_CHIME, CAT_PLK }, { CAT_FIG, CAT_VOICE, CAT_ATMO }, { CAT_FINGER, CAT_FINGER }, 0 },
    { 136, { CAT_ABASS, CAT_808 }, { CAT_SYNTH, CAT_EPNO, CAT_SYNTH }, { CAT_GTR, CAT_PLK, CAT_ALEAD, CAT_CHIME }, { CAT_FIG, CAT_ATMO, CAT_VOICE }, { CAT_BELL, CAT_FINGER }, 1 },
    { 122, { CAT_808, CAT_ABASS }, { CAT_APAD, CAT_APAD, CAT_SYNTH }, { CAT_PNO, CAT_CHIME, CAT_GTR, CAT_ALEAD }, { CAT_ATMO, CAT_VOICE, CAT_ATMO }, { CAT_FINGER, CAT_BELL }, 0 },
    { 146, { CAT_ABASS, CAT_808 }, { CAT_SYNTH, CAT_APAD, CAT_EPNO }, { CAT_PLK, CAT_CHIME, CAT_PLK, CAT_ALEAD }, { CAT_FIG, CAT_ATMO, CAT_VOICE }, { CAT_FINGER, CAT_BELL }, 1 },
};
static int rnd(int n) { return (int)(rnd32(g_rollRng) >> 8) % n; }
// one of the least used sounds of this drawer that fit the mood
static int rollPick(int mood, int cat) {
    int least = 1 << 30, n = 0, pick = -1; for (int i = 0; i < NPRE; i++) if (PRE[i].cat == cat && LOOK.mood[i] >> mood & 1) { if (g_rolled[i] < least) { least = g_rolled[i]; n = 0; } if (g_rolled[i] == least && rnd(++n) == 0) pick = i; }
    if (pick >= 0) g_rolled[pick]++; return pick;
}
// a note deg steps up from the tonic, moved by octaves until it lies on the circle's rings
static int onRings(const Project& P, const Circle& c, int deg, int span = 24) { int t = degNote(P, tonicNear(P, 57), deg); while (t > c.lo + tmin(span, (int)c.range)) t -= 12; while (t < c.lo) t += 12; return t; }

// writes into sequence s, which should be empty, and returns the circles it made. -1 in made[] is a role the mood has nothing for
static bool rollBeat(Project& P, int mood, int s, int made[8]) {
    const MoodDef& M = MOODS[mood]; int room = MAXC - (int)P.c.size(); for (const Circle& c : P.c) room += !c.used; if (room < 8) return false;
    float x0 = 0; bool any = false; for (const Circle& c : P.c) if (c.used) { x0 = any ? tmax(x0, c.x + c.r) : c.x + c.r; any = true; } if (any) x0 += 90;
    const int cats[8] = { M.bass[rnd(2)], CAT_TKICK, CAT_TSNARE, CAT_THAT, M.extra[rnd(2)], M.chords[rnd(3)], M.tune[rnd(4)], M.air[rnd(3)] }; static const float VOL[8] = { 0.80f, 0.78f, 0.68f, 0.50f, 0.42f, 0.52f, 0.55f, 0.40f }; Seq& S = P.seq[s];
    for (int i = 0; i < 8; i++) {
        made[i] = -1; const int inst = rollPick(mood, cats[i]); if (inst < 0) continue; int k = 0; while (k < (int)P.c.size() && P.c[k].used) k++; if (k == (int)P.c.size()) P.c.push_back(newCircle(P, 0, 0, 0));
        const bool top = i == 0 || i >= 5; const int col = i == 0 ? 0 : i >= 5 ? i - 4 : i - 1; P.c[k] = newCircle(P, inst, x0 + 180 + col * 365.0f, top ? 0.0f : 330.0f); P.c[k].vol = VOL[i]; if (!top && P.c[k].poly) P.c[k].r = 140; for (Seq& q : P.seq) q.pat[k] = -1; S.pat[k] = 0; made[i] = k;
    }
    static const int PROG[7][4] = { { 0, 5, 2, 6 }, { 0, 3, 5, 4 }, { 0, 0, 5, 4 }, { 0, 5, 3, 4 }, { 5, 6, 0, 0 }, { 0, 2, 5, 3 }, { 0, 0, 3, 5 } }, LOW[6][4] = { { 0, 3, 6, -1 }, { 0, 5, -1, -1 }, { 0, 3, 5, 7 }, { 0, 6, 7, -1 }, { 0, 2, 5, -1 }, { 0, 1, 6, -1 } }; const int* pr = PROG[rnd(7)];
    auto slow = [&](Circle& c) { c.p[0].div = 32; c.p[0].turn = 7; };          // 32 eighths: four bars
    const int l1 = rnd(6), l2 = rnd(6); const bool lazy = mood == M_ATMOS || mood == M_CHILL;
    if (made[0] >= 0) { Circle& c = P.c[made[0]]; slow(c); for (int b = 0; b < 4; b++) { const int* L = LOW[b & 1 ? l2 : l1]; for (int j = 0; j < (lazy ? 2 : 4); j++) if (L[j] >= 0) put(c, 0, b * 8 + L[j], j ? 78 : 90, onRings(P, c, pr[b] + (j == 3 ? 4 : 0), 11), j ? 1.0f : 2.0f); } }
    if (made[1] >= 0) { Circle& c = P.c[made[1]]; slow(c); for (int b = 0; b < 4; b++) { const int* L = LOW[b & 1 ? l2 : l1]; for (int j = 0; j < 3; j++) if (L[j] >= 0 && (!j || rnd(3))) put(c, 0, b * 8 + L[j], j ? 74 : 92); } }
    if (made[2] >= 0) { Circle& c = P.c[made[2]]; if (M.stabs && rnd(2)) { put(c, 0, 4, 84); put(c, 0, 12, 88); } else put(c, 0, 8, 90); if (rnd(2)) { Node& n = put(c, 0, 15, 40); n.chance = 50; } }
    if (made[3] >= 0) { Circle& c = P.c[made[3]]; c.p[0].div = 32; const int by = mood == M_ATMOS ? 4 : 2; for (int i = 0; i < 32; i += by) put(c, 0, i, i % 8 ? 58 + rnd(16) : 80).pan = (i8)(i % 4 ? 18 : -12); for (int k = lazy ? 1 : 2 + rnd(3); k > 0; k--) { Node& n = c.p[0].s[rnd(32 / by) * by]; n.rep = (u8)(2 + rnd(mood == M_HYPE ? 4 : 2)); } if (!lazy) put(c, 0, 13 + 16 * rnd(2), 50); }
    if (made[4] >= 0) { Circle& c = P.c[made[4]]; c.p[0].div = 32; static const int AT[4][4] = { { 6, 14, 22, 27 }, { 3, 11, 19, 30 }, { 10, 13, 26, 29 }, { 7, 12, 23, 28 } }; const int* a = AT[rnd(4)]; for (int i = 0; i < (lazy ? 2 : 4); i++) put(c, 0, a[i], 62 + rnd(20), c.poly ? onRings(P, c, pr[0] + (i & 1 ? 4 : 0)) : 60).chance = (u8)(i & 1 ? 75 : 100); }
    if (made[5] >= 0) {
        Circle& c = P.c[made[5]]; slow(c); static const int HIT[4][3] = { { 0, 3, 6 }, { 1, 4, 7 }, { 0, 3, 5 }, { 2, 3, 6 } }; const int* h = HIT[rnd(4)]; const bool stab = M.stabs && PRE[c.inst].a < 0.1f, seventh = rnd(2) == 1;
        for (int b = 0; b < 4; b++) for (int j = 0; j < (stab ? 3 : 1); j++) for (int q = 0; q < (seventh ? 4 : 3); q++) put(c, 0, b * 8 + (stab ? h[j] : 0), stab ? 74 - 6 * j : 74, onRings(P, c, pr[b] + q * 2), stab ? 1.0f : 7.5f);
    }
    if (made[6] >= 0) {     // a two bar phrase that wanders by small steps around the first chord and comes home
        Circle& c = P.c[made[6]]; c.p[0].div = 32; static const int RH[6][9] = { { 0, 3, 6, 10, 12, 16, 19, 24, -1 }, { 0, 6, 8, 14, 16, 22, 26, -1, -1 }, { 2, 4, 7, 12, 18, 20, 23, 28, -1 }, { 0, 4, 10, 16, 20, 26, 30, -1, -1 }, { 0, 2, 3, 8, 11, 16, 18, 19, 27 }, { 4, 7, 12, 15, 20, 28, -1, -1, -1 } }; const int* r = RH[rnd(6)]; int d = 4 - 2 * rnd(3); const int most = lazy ? 6 : 9;
        for (int i = 0; i < most && r[i] >= 0; i++) { const bool end = i + 1 >= most || r[i + 1] < 0; if (end) d = rnd(2) ? 0 : 4; const int gap = (end ? 32 : r[i + 1]) - r[i]; put(c, 0, r[i], i % 3 ? 66 + rnd(12) : 84, onRings(P, c, d), tmin((float)gap, 6.0f) * 0.9f); d += rnd(5) - 2; if (d > 8) d -= 3; if (d < -2) d += 3; }
    }
    if (made[7] >= 0) { Circle& c = P.c[made[7]]; c.p[0].div = 8; c.p[0].turn = 5; const bool fig = LOOK.fig[c.inst] != 0; for (int b = 0; b < 4; b += fig ? 1 : 2) put(c, 0, b * 2 + (fig && rnd(3) == 0), 64, onRings(P, c, pr[b] + (rnd(2) ? 4 : 0)), fig ? 1.0f : 3.8f); }
    return true;
}
