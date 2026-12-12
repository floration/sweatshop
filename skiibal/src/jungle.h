// jungle.h - writes and plays jungle, live. No samples on disk: the drum break is synthesised once per track, as if it had
// been recorded, then chopped into eighths and re-cut every bar the way it was done on an old sampler. Around it: a sub that
// slides, a reese, pads, rave stabs, and a solo instrument that belongs to the level (leads.h). The level picks a style (tempo,
// mode, darkness, who leads), the seed writes the tune within it, and threat decides how hard it goes.
#pragma once
#include "leads.h"

struct Jungle {
    static const int SR = 44100, STEPS = 32, SLICES = 16;
    // ---- controls, written by the game thread
    volatile float intensity, muffle, threat; volatile float tempoPush = 0, react = 1, calm = 0; volatile int wantStyle; volatile u32 wantSeed; volatile bool sting;   // intensity: how hot it is right now. threat 0..1: how far gone the run is
    volatile float boss = 0, tapeTarget = 1; volatile int killHits = 0, curRoot = 28;   // boss: a boss is up (half-time, reese). tapeTarget 0: wind the tape down (death). killHits: kills to land on the grid. curRoot: the key right now, for the game's sound effects
    // ---- glue state (audio thread): tape speed, smoothed tempo push, the fade around a new track, stings held for the beat
    float tape = 1, tpS = 0, echoBpm = 160, xf = 0, mfLast = -1, mfK = 1; bool pendSting = false, skipFill = false; int stingCd = 0, barsSinceBreak = 0;
    float kXf = 0, tXf = 0, lastKick = 0, lastTom = 0, crP[6] = {}, dcxL = 0, dcxR = 0, lp2L = 0, lp2R = 0;
    // ---- styles, one per level and the last for endless: tempo, mode, then how much of each player
    struct Style { float bpm; int mode; float pad, lead, stab, reese, cutUp, grit, half; }; Style sty;
    static const Style& styleOf(int i) { static const Style S[10] = {
        { 160, 1, 1.10f, 1.00f, 0.0f, 0.3f, 0.5f, 0.2f, 0.20f },    // neighbourhood: electric piano. sunny, lots of air, dorian
        { 163, 0, 0.80f, 1.00f, 0.0f, 0.4f, 0.8f, 0.5f, 0.15f },    // old town: accordion in the lanes
        { 160, 1, 1.25f, 1.00f, 0.0f, 0.4f, 0.9f, 0.3f, 0.45f },    // the park: flute. deep and drifting
        { 166, 0, 0.65f, 1.00f, 0.4f, 0.8f, 0.9f, 0.9f, 0.25f },    // the works: struck steel pipes
        { 170, 0, 0.75f, 1.00f, 0.9f, 0.6f, 1.1f, 0.7f, 0.15f },    // downtown: acid line and rave stabs
        { 166, 2, 0.75f, 1.00f, 0.0f, 1.1f, 1.1f, 1.0f, 0.45f },    // the teeth: war horn. phrygian, heavy
        { 168, 1, 1.15f, 1.00f, 0.0f, 0.7f, 1.3f, 0.3f, 0.30f },    // the loose end: harp. weightless but frantic
        { 173, 2, 0.55f, 1.00f, 0.4f, 1.3f, 1.5f, 1.0f, 0.20f },    // the root: pipe organ
        { 171, 0, 0.80f, 1.00f, 0.8f, 0.9f, 1.3f, 0.8f, 0.25f },
        { 164, 2, 1.30f, 1.00f, 0.0f, 1.2f, 0.9f, 0.6f, 0.55f } }; return S[i < 0 ? 0 : i > 9 ? 9 : i]; }   // the hollow: a choir, half-time, phrygian
    // ---- track
    int style; u32 seed, r; float bpm; int root; int scale[7]; int chords[4][4]; int subPat[2][16]; int chordDeg[4]; int stabPat[16]; std::vector<float> brk; int sliceLen; int sliceKind[SLICES]; bool sliceKick[SLICES], sliceSnare[SLICES];
    // ---- layers under the break so it hits full-range: a kick and a snare body that follow the chops, toms for fills, a sub that can dive
    float kT = 9, kG = 0, kP = 0, sT = 9, sG = 0, sP = 0, sN = 0, tT = 9, tG = 0, tF = 100, tP = 0, gLp = 0, riseLp = 0; int fillType = 0; bool fillSmall = false, fillLand = false, dive = false;
    double* meter = nullptr; int secCount[5] = {};   // offline analysis only
    // a retrigger while the last hit still rings would jump the waveform (a click): the old tail is carried over and faded in ~2 ms
    void kickHit(float g) { kXf = lastKick; kT = 0; kG = tmin(1.2f, g); kP = 0; }
    void snareHit(float g) { sT = 0; sG = tmin(1.0f, g); }
    void tomHit(float f, float g) { tXf = lastTom; tT = 0; tF = f; tG = g; tP = 0; }
    // ---- transport
    double pos; int step, bar, section, secBar; float heat, duck; bool dropIn;
    struct Cut { double p; float rate, gain, pan; int start, left, len; bool rev; } cut[4]; int cutAt;
    float subF, subT, subP, subE, subG; float rs1, rs2, rlp, rbp, reeseE; float padP[8], padF[4], padG, padL, padR; float stabE, stabP[8], stabF[4], stabLp; float hatE, hatLp, rideE, rideP, crashE, riseE; float out1, out2, hpL, hpR, lpL, lpR; Leads lead; float leadG; bool solo;   // solo: only the lead, for listening tests
    static const int DLY = 44100; float dl[DLY], dr[DLY]; int dp; static const int NC = 4; float comb[2][NC][2000]; int cp[2][NC]; float cl[2][NC]; float ap[2][2][700]; int app[2][2];

    float rn() { return rnd01(r); } float nz() { return rnd01(r) * 2 - 1; } static float hz(float n) { return 440 * powf(2, (n - 69) / 12); } static float sat(float x) { return x / (1 + fabsf(x)); }
    void reset() { roll = rollLen = rollSl = rollLeft = 0; rollRate = rollT = 0; pos = 0; step = -1; bar = section = secBar = 0; heat = .1f; duck = 1; dropIn = false; memset(cut, 0, sizeof cut); cutAt = 0; memset(&subF, 0, (char*)&out1 - (char*)&subF); out1 = out2 = hpL = hpR = lpL = lpR = 0; lead.silence(); leadG = 0; solo = false; memset(dl, 0, sizeof dl); memset(dr, 0, sizeof dr); dp = 0; memset(comb, 0, sizeof comb); memset(cp, 0, sizeof cp); memset(cl, 0, sizeof cl); memset(ap, 0, sizeof ap); memset(app, 0, sizeof app); intensity = .2f; muffle = threat = 0; wantSeed = 1; wantStyle = style = 0; seed = 0; sting = false; sty = styleOf(0);
        tape = 1; tpS = 0; echoBpm = 160; xf = 0; mfLast = -1; mfK = 1; pendSting = skipFill = false; stingCd = barsSinceBreak = 0; kXf = tXf = lastKick = lastTom = 0; memset(crP, 0, sizeof crP); dcxL = dcxR = lp2L = lp2R = 0; boss = 0; tapeTarget = 1; killHits = 0; }

    // ---------------------------------------------------------------- the break
    void hit(std::vector<float>& b, int at, int kind, float v) {   // 0 kick 1 snare 2 ghost 3 hat 4 open hat / ride
        float a = 0, c = 0, p = 0, q = 0; int n = (int)(SR * (kind == 0 ? .22f : kind == 1 ? .26f : kind == 2 ? .09f : kind == 3 ? .05f : .22f)); float tune = .94f + .12f * rn(); for (int i = 0; i < n; i++) { float t = i / (float)SR, x = nz(), o = 0;
            if (kind == 0) { p += (52 + 120 * expf(-t * 55)) * tune / SR; o = tanhf(sinf(2 * PI * p) * 1.8f) * expf(-t * 13) * 1.15f + sinf(4 * PI * p) * expf(-t * 30) * .25f; a += (x - a) * .25f; o += a * expf(-t * 150) * .6f; }
            if (kind == 1 || kind == 2) { p += (192 + 60 * expf(-t * 70)) * tune / SR; q += 331 * tune / SR; a += (x - a) * .62f; c += (a - c) * .10f; float body = (sinf(2 * PI * p) * .75f + sinf(2 * PI * q) * .35f) * expf(-t * (kind == 1 ? 27 : 55)); o = body + (a - c) * (expf(-t * (kind == 1 ? 15 : 45)) * .95f + expf(-t * 90) * .5f); }
            if (kind >= 3) { a += (x - a) * .55f; float m = 0; static const float F[4] = { 3187, 4211, 5403, 6790 }; for (int k = 0; k < 4; k++) m += sinf(2 * PI * F[k] * tune * t) > 0 ? .12f : -.12f; o = ((x - a) * .8f + m * .5f) * expf(-t * (kind == 3 ? 75 : 14)); }
            o *= v * tmin(1.0f, i / 12.0f) * tmin(1.0f, (n - i) / 200.0f); b[(at + i) % b.size()] += o; }
    }
    void makeBreak() {   // two bars, played by somebody with a loose wrist
        sliceLen = (int)(SR * 60 / bpm / 2); int len = sliceLen * SLICES; brk.assign(len, 0); float six = sliceLen / 2.0f, swing = .05f + .10f * rn(); int kick[32] = {}, snare[32] = {}, ghost[32] = {}; kick[0] = 1; snare[4] = snare[12] = snare[20] = snare[28] = 1; int kv = rnd32(r) % 4; static const int K[4][5] = { { 2, 10, 16, 19, 26 }, { 3, 10, 16, 18, 27 }, { 6, 10, 16, 22, 25 }, { 2, 11, 18, 23, 26 } }; for (int i = 0; i < 5; i++) kick[K[kv][i]] = 1; if (rn() < .6f) { snare[28] = 0; snare[30] = 1; } static const int GH[8] = { 7, 9, 15, 17, 23, 25, 29, 31 }; for (int i = 0; i < 8; i++) if (rn() < .62f) ghost[GH[i]] = 1;
        for (int s = 0; s < 32; s++) { int at = (int)(s * six + ((s & 1) ? swing * six : 0) + nz() * 45); if (at < 0) at = 0; if (kick[s]) hit(brk, at, 0, .85f + .15f * rn()); if (snare[s]) hit(brk, at, 1, .9f + .1f * rn()); else if (ghost[s]) hit(brk, at, 2, .28f + .2f * rn()); if ((s & 1) == 0) hit(brk, at, (s % 8 == 6 && rn() < .7f) ? 4 : 3, .30f + .12f * rn() + ((s & 3) == 0 ? .08f : 0)); else if (rn() < .25f) hit(brk, at, 3, .14f); }
        // print it to tape and sample it at a low rate: room, squash, grit
        std::vector<float> dry = brk; for (int i = 0; i < len; i++) brk[i] += .20f * dry[(i + len - 613) % len] + .13f * dry[(i + len - 1187) % len] + .08f * dry[(i + len - 1999) % len]; float env = 0, hold = 0, pk = 0; for (int pass = 0; pass < 2; pass++) for (int i = 0; i < len; i++) { float x = brk[i]; env = tmax(fabsf(x), env * .9994f); if (pass) { x = x / (.35f + env) * .8f; x = tanhf(x * 1.5f); int every = sty.grit > .6f ? 3 : 2; float lv = 900 - 700 * sty.grit; if (i % every == 0) hold = floorf(x * lv) / lv; float g = .22f + .38f * sty.grit; brk[i] = hold * g + x * (1 - g); } } for (int i = 0; i < len; i++) pk = tmax(pk, fabsf(brk[i])); for (int i = 0; i < len; i++) brk[i] /= tmax(pk, .01f);
        for (int s = 0; s < SLICES; s++) { sliceKind[s] = (snare[s * 2] || snare[s * 2 + 1]) ? 1 : (kick[s * 2] || kick[s * 2 + 1]) ? 0 : 2; sliceKick[s] = kick[s * 2] != 0; sliceSnare[s] = snare[s * 2] != 0; }
    }
    int deg(int d) const { int o = d >= 0 ? d / 7 : -((6 - d) / 7); return scale[((d % 7) + 7) % 7] + 12 * o; }
    void writeHarmony(u32& g) {   // a four-chord progression (two bars each) and how each chord is voiced
        static const int PR[6][4] = { { 0, 0, 5, 3 }, { 0, 5, 3, 6 }, { 0, 3, 5, 4 }, { 0, 6, 5, 6 }, { 0, 0, 3, 5 }, { 0, 2, 5, 3 } }; const int* p = PR[rnd32(g) % 6]; for (int c = 0; c < 4; c++) { int d = p[c]; chordDeg[c] = d > 3 ? d - 7 : d; static const int V4[3][4] = { { 0, 2, 4, 8 }, { 0, 4, 6, 9 }, { 0, 2, 6, 8 } }; const int* v = V4[rnd32(g) % 3]; for (int k = 0; k < 4; k++) { int n = deg(d + v[k]) + root + 24; while (n > root + 46) n -= 12; chords[c][k] = n; } }
    }
    void writeSub(u32& g) {   // two bars of sub rhythm
        for (int b = 0; b < 2; b++) { for (int s = 0; s < 16; s++) subPat[b][s] = -99; subPat[b][0] = 0; static const int ON[6] = { 3, 6, 7, 10, 11, 14 }; int n = 1 + rnd32(g) % 3; for (int i = 0; i < n; i++) { static const int DG[6] = { 0, 4, 6, 7, 2, 0 }; subPat[b][ON[rnd32(g) % 6]] = DG[rnd32(g) % 6]; } if (rnd01(g) < .5f) subPat[b][12] = -98; }
    }
    // every 32 bars the tune moves on: new chords, a new lead phrase; every 64 a key change (up a fourth or down a tone) and a new bassline.
    // The break stays - it's the record everything is built on.
    void newPhrase() {
        int ph = bar / 32; u32 g = seed * 2246822519u + (u32)ph * 3266489917u; if (!g) g = 5; for (int i = 0; i < 4; i++) rnd32(g);
        if ((ph & 1) == 0) { root += rnd01(g) < .5f ? 5 : -2; if (root > 37) root -= 12; if (root < 26) root += 12; curRoot = root; writeSub(g); }
        writeHarmony(g); lead.write(style, seed + (u32)ph * 7919u);
    }
    void compose(u32 sd) {
        seed = sd; r = sd * 2654435761u ^ 0x9e3779b9u; if (!r) r = 7; for (int i = 0; i < 5; i++) rnd32(r); sty = styleOf(style); bpm = sty.bpm + floorf(rn() * 4); root = 28 + rnd32(r) % 8; static const int SC[3][7] = { { 0,2,3,5,7,8,10 }, { 0,2,3,5,7,9,10 }, { 0,1,3,5,7,8,10 } }; memcpy(scale, SC[sty.mode], sizeof scale);
        curRoot = root; writeHarmony(r); writeSub(r);
        lead.silence(); lead.write(style, sd); for (int s = 0; s < 16; s++) stabPat[s] = 0; stabPat[3] = 1; stabPat[rn() < .5f ? 6 : 10] = 1; if (rn() < .4f) stabPat[14] = 1; makeBreak();
    }

    // ---------------------------------------------------------------- arrangement: every eight bars decide what happens next
    enum { INTRO, ROLL, DROP, HALF, DOWN }; 
    void nextSection() { secBar = 0; int s = section; float h = heat; if (calm > .5f) { section = DOWN; return; } /* peace: pads, the lead and a soft groove */
        if (boss > .5f) { section = s == HALF ? DROP : HALF; if (section == DROP) crashE = 1; return; }   // a boss: eight bars half-time with the reese wide open, eight bars of drop, round and round
        if (s == INTRO) section = h > .3f ? DROP : ROLL; else if (s == ROLL) section = h > .25f ? DROP : rn() < .4f ? DOWN : ROLL;
        else if (s == DROP) section = h < .2f ? ROLL : barsSinceBreak >= 24 ? (rn() < sty.half + .35f ? HALF : DOWN) /* never more than 32 bars of drop without a breath */ : rn() < sty.half ? HALF : rn() < .35f - .10f * threat ? DOWN : DROP;
        else if (s == HALF) section = DROP; else section = h > .2f ? DROP : ROLL; if (section == DROP && s != DROP) crashE = 1; }
    void playSlice(int sl, float rate, float gain, int len, bool rev, float pan) {
        if (!rev && rate > .8f && rate < 1.3f) { if (sliceKick[sl] && len > sliceLen / 3) kickHit(gain * (section == DROP ? 1.0f : .8f)); if (sliceSnare[sl]) snareHit(gain * (len > sliceLen / 3 ? 1.0f : .55f)); }
        Cut& c = cut[cutAt = (cutAt + 1) & 3]; for (int i = 0; i < 4; i++) if (&cut[i] != &c && cut[i].left > 90) cut[i].left = 90; c.start = sl * sliceLen; c.rate = rate; c.gain = gain; c.len = c.left = len; c.rev = rev; c.p = rev ? tmin((double)(sliceLen - 1), len * (double)rate) : 0; c.pan = pan; }
    void tick(int s) {   // one sixteenth
        if (s == 0 && calm > .5f && section != DOWN && section != INTRO && secBar < 7) secBar = 7;   // the fight's over: this bar becomes the closing fill, then the drums go
        if (s == 0) secCount[section]++;
        int b2 = bar & 1; float h = heat; bool drums = section == ROLL || section == DROP || section == HALF, full = section == DROP; float six = (float)SR * 60 / bpm / 4;
        // a sting (a special, the fight starting) lands on the next beat, not wherever it happened to arrive
        if (pendSting && (s & 3) == 0) { pendSting = false; crashE = 1; if (section != DROP && calm < .5f && boss < .5f) { section = DROP; secBar = 0; drums = full = true; } if (drums) kickHit(1.0f); }
        // kills hit the kit: a snare and an open hat on the next sixteenth
        if (killHits > 0) { killHits = 0; if (drums) { snareHit(.55f); hatE = tmax(hatE, .8f); } }
        // fills: a big one closing every eight-bar phrase (its kind picked at the start of that bar; about a third of them skipped), a short one half way
        if (s == 0 && secBar == 7) { skipFill = calm < .5f && rn() < .3f; fillType = full ? (int)(rnd32(r) % 4) : 0; dive = full && fillType == 3 && !skipFill; }
        if (s == 0 && secBar == 3) fillSmall = rn() < .6f;
        bool bigFill = secBar == 7 && s >= 8 && !skipFill, fill = bigFill || (secBar == 3 && fillSmall && s >= 12);
        if (s == 0 && fillLand) { fillLand = false; crashE = tmax(crashE, .8f); if (drums) kickHit(1.1f); dive = false; }   // every fill lands on the one
        if (bigFill && s == 15 && drums) fillLand = true;
        if (drums && bigFill && full && fillType == 1) {   // tom run down the kit, with the break's hats under it
            if ((s & 1) == 0 || s >= 12) { tomHit(hz((float)(root + 31 - (s - 8) * 1.6f)), .75f + .03f * (s - 8)); int k = 0; for (int t = 0; t < 16; t++) { k = rnd32(r) % SLICES; if (sliceKind[k] == 2) break; } if ((s & 1) == 0) playSlice(k, 1, .45f, (int)six, false, (s & 2) ? .3f : -.3f); }
        } else if (drums && bigFill && full && fillType == 2) {   // the one-shot stutter: the first hit re-triggered faster and faster, pitching up
            int k = 0; while (k < 15 && !sliceKick[k]) k++; int div = s < 12 ? 1 : s < 14 ? 2 : 4; roll = div; rollLen = (int)(six / div); rollSl = k; rollRate = 1 + (s - 8) * .05f; rollLeft = div - 1; rollT = (float)rollLen; playSlice(k, rollRate, .75f + .03f * (s - 8), rollLen, false, 0);
        } else if (drums && bigFill && full && fillType == 3 && s >= 14) {   // drop-out: the drums vanish for the last eighth, the sub dives, the riser takes it
        } else if (drums) {
            if (section == HALF) { if (s == 0) playSlice(0, 1, .95f, (int)(six * 4), false, 0); if (s == 8) { int k = 0; while (k < 15 && sliceKind[k] != 1) k++; playSlice(k, .84f, 1, (int)(six * 6), false, 0); } if (s == 14 && rn() < .6f) playSlice(3, 1, .6f, (int)(six * 2), false, .2f); }
            else if ((s & 1) == 0 || fill) {
                int sl = (b2 * 8 + (s >> 1)) % SLICES; float rate = 1, g = full ? 1.0f : .8f; int len = (int)(six * 2); bool rev = false; float wild = (full ? .12f + .22f * h + .30f * threat : .06f) * sty.cutUp;
                if ((s & 1) == 0 && rn() < wild) { int want = sliceKind[sl]; if (rn() < .7f) { for (int t = 0; t < 12; t++) { int q = rnd32(r) % SLICES; if (sliceKind[q] == want || want == 2) { sl = q; break; } } } else sl = rnd32(r) % SLICES; if (rn() < .22f) rate = rn() < .5f ? .84f : 1.19f; if (rn() < .08f) rev = true; }
                if (fill && (full || (bigFill && section == ROLL))) { roll = (secBar == 7 && s >= 12) ? (rn() < .6f ? 3 : 2) : (rn() < .35f ? 2 : 1); int k = 0; for (int t = 0; t < 16; t++) { k = rnd32(r) % SLICES; if (sliceKind[k] == 1) break; } sl = k; rate = secBar == 7 ? 1 + (s - 8) * .045f : 1; len = (int)(six / roll); rollLen = len; rollSl = sl; rollRate = rate; rollLeft = roll - 1; rollT = len; playSlice(sl, rate, g * (.65f + .04f * (s - 8)), len, false, 0); }
                else if ((s & 1) == 0) playSlice(sl, rate, g, len + 60, rev, 0);
            }
        }
        // the riser: noise sweeping up into whatever comes next - breakdown ends, the bar before a drop, and the drop-out fill
        bool riseBar = (section == DOWN && secBar >= 6 && calm < .5f) || ((section == ROLL || section == INTRO) && secBar == (section == INTRO ? 3 : 7) && h > .25f) || (full && bigFill && fillType == 3);
        if (riseBar) { riseE = tmin(1.0f, riseE + (section == DOWN ? .03f : .07f)); if (section == DOWN && secBar == 7 && (s & (s >= 8 ? 1 : 3)) == 0) { int k = 0; while (k < 15 && sliceKind[k] != 1) k++; playSlice(k, 1 + s * .03f, .35f + .035f * s, (int)six, false, 0); } } else riseE = 0;
        if ((full || section == ROLL) && (s & 3) == 2) hatE = full ? .9f : .5f; if ((full || (section == ROLL && h > .3f)) && (s & 1)) hatE = tmax(hatE, .3f + .25f * h);
        if (full && h * .6f + threat * .6f > .42f && (s & 1) == 0) rideE = .5f + .3f * ((s & 3) == 0);
        int ch = (bar >> 1) & 3, cr = chords[ch][0] - 24; while (cr > root + 9) cr -= 12; while (cr < root - 2) cr += 12; if (s == 0 && (bar & 1) == 0) for (int k = 0; k < 4; k++) padF[k] = hz((float)chords[ch][k]);
        if (full || section == HALF || section == ROLL || (section == INTRO && secBar >= 2)) { int d = subPat[b2][s]; if (d > -90) { subT = hz((float)(cr + (d == 0 ? 0 : deg(d) % 12))); if (d == 0 && s == 0) subP = 0; subG = section == INTRO ? .6f : 1; } else if (d == -98) subG = 0; } else subG = 0;
        if (dive && s >= 12) { subT = tmax(hz((float)(cr - 12)), 34.0f); subG = 1; }   // the sub falls an octave into the drop (never below what speakers can play)
        // before the fight: not silence but a soft groove - hats, a quiet snare on two and four, a short sub on the one
        if (section == DOWN && calm > .5f) {
            if (s == 0) subT = hz((float)cr); subG = s < 10 ? .45f : 0;
            if ((s & 1) == 0) hatE = tmax(hatE, (s & 3) == 2 ? .45f : .25f);
            if (s == 4 || s == 12) { int k = 0; while (k < 15 && sliceKind[k] != 1) k++; playSlice(k, 1, .3f, (int)(six * 2), false, 0); }
        }
        reeseE = full ? (.4f + .6f * smooth(.20f, .75f, h * .7f + threat * .6f)) * sty.reese : section == HALF && boss > .5f ? tmax(.9f, sty.reese) : section == ROLL && h > .3f ? .25f * sty.reese : 0; if (full && h + threat * .4f > .35f && sty.stab > .05f && (secBar & 2) && stabPat[s]) { stabE = 1; for (int k = 0; k < 4; k++) stabF[k] = hz((float)chords[ch][k] + 12); } playLead(s, ch, six);
    }
    int roll, rollLen, rollSl, rollLeft; float rollRate, rollT;
    // The lead opens the track alone, has the breakdowns to itself, and trades four bars on, four off in the drops until threat keeps it in.
    void playLead(int s, int ch, float six) {
        static const int OCT[L_COUNT] = { 24, 24, 36, 36, 12, 12, 24, 24, 24, 24 }; static const float ECHO_PAN[4] = { -.5f, .5f, -.2f, .2f }; bool always = style == L_ACID || style == L_PIPES, on = section != DROP || (secBar & 4) || always || threat > .5f; if (!on) return;
        if (always && (bar & 31) >= 24 && section != DOWN) return;   /* even the busy ones rest 8 bars in 32 */
        LeadNote n = lead.pat[(bar & 3) * 16 + s]; if (!n.on) { bool busy = style == L_PIPES || style == L_HARP; if (!busy || rn() > threat * .45f) return; n.on = true; n.deg = (signed char)((rnd32(r) % 3) * 2 + 7 * (rnd32(r) % 2)); n.len = 1; n.vel = .35f; n.chord = n.slide = false; }
        int gate = (int)(n.len * six * (style == L_ACID ? .62f : style == L_PIPES ? 1.0f : .90f)); int base = root + OCT[style]; if (n.chord) { for (int k = 0; k < 4; k++) lead.play(style, hz((float)chords[ch][k]), n.vel * (style == L_ORGAN ? .30f : .50f), gate, false, ECHO_PAN[k]); return; }
        float f = hz((float)(base + deg(chordDeg[ch] + n.deg))); lead.play(style, f, n.vel, gate, n.slide, style == L_HARP ? (n.deg - 8) * .08f : 0); if (style == L_ACCORDION) lead.play(style, hz((float)(base + deg(chordDeg[ch] + n.deg - 2))), n.vel * .6f, gate, false, .25f);
    }

    void render(float& L, float& R) {
        // a new track: fade the old one out over 40 ms, write the new one, fade it in over a quarter second (no hard cut)
        if (seed != wantSeed || style != wantStyle) {
            if (xf > 0) xf = tmax(0.0f, xf - 1.0f / (SR * .04f));
            else { style = wantStyle; compose(wantSeed); section = INTRO; secBar = bar = 0; pos = 0; step = -1; memset(cut, 0, sizeof cut); rollLeft = 0; leadG = 0; barsSinceBreak = 0; pendSting = false; }
        } else if (xf < 1) xf = tmin(1.0f, xf + 1.0f / (SR * .25f));
        const float dt = 1.0f / SR; heat += (intensity - heat) * .000012f * react;
        if (sting) { sting = false; if (stingCd <= 0) { pendSting = true; stingCd = 4 * SR; } } if (stingCd > 0) stingCd--;   // at most one every four seconds, and it waits for the beat
        // the tape: on death it winds down - tempo, pitch and level falling together - and comes back up when the music does
        { float tt = tapeTarget; if (tt < tape) tape = tmax(tt, tape - dt / 1.6f); else if (tt > tape) tape = tmin(tt, tape + dt / .3f); }
        tpS += (tempoPush - tpS) * .00002f;   // the tempo leans, it doesn't lurch
        pos += bpm * (1 + .035f * threat + tpS) / 60 * 4 * dt * tape; int st = (int)pos;
        if (st != step) { step = st; int s = st & 15; if (s == 0 && st > 0) { bar++; secBar++; if (section == DROP) barsSinceBreak++; else if (section == HALF || section == DOWN) barsSinceBreak = 0; if ((bar & 31) == 0) newPhrase(); if (secBar >= (section == INTRO ? 4 : 8)) nextSection(); } tick(s); }
        if (rollLeft > 0) { rollT -= 1; if (rollT <= 0) { rollT = (float)rollLen; rollLeft--; playSlice(rollSl, rollRate, .8f, rollLen, false, (rollLeft & 1) ? .35f : -.35f); } }
        float dL = 0, dR = 0, kickish = 0; for (int i = 0; i < 4; i++) { Cut& c = cut[i]; if (c.left <= 0) continue; int p = (int)c.p; if (p < 0 || c.start + p + 1 >= (int)brk.size()) { c.left = 0; continue; } float f = (float)(c.p - p), x = brk[c.start + p] + (brk[c.start + p + 1] - brk[c.start + p]) * f; x *= c.gain * tmin(1.0f, (c.len - c.left) / 24.0f) * tmin(1.0f, c.left / 90.0f); c.p += (c.rev ? -c.rate : c.rate) * tape; c.left--; dL += x * (1 - c.pan); dR += x * (1 + c.pan); kickish += fabsf(x); }
        out1 += (kickish - out1) * (kickish > out1 ? .02f : .0004f); duck = 1 - .42f * tmin(1.0f, out1 * 1.4f);
        // sub: a sine with a little dirt, gliding between notes
        subF += (subT - subF) * (dive ? .00012f : .0011f); subE += (subG - subE) * (subG > subE ? .004f : .0008f); subP += subF * tape * dt; subP -= floorf(subP);
        float s1 = sinf(2 * PI * subP), sub = (s1 + .18f * sinf(4 * PI * subP)) * .8f * subE;
        // the same note driven into a square and rounded off: its harmonics are what you hear of the bass on small speakers (kept under the sub, not over it)
        gLp += (tanhf(sinf(4 * PI * subP) * 3.0f + s1 * .8f) - gLp) * .09f; float bassMid = gLp * .18f * subE;
        // the layers under the chops: kick, snare body, toms (a retrigger carries the old tail over instead of jumping)
        float kick = kXf; kXf *= .985f; if (kT < .9f) { kP += (46 + 130 * expf(-kT * 32)) * tape * dt; kick += (tanhf(sinf(2 * PI * kP) * 2.2f) * expf(-kT * 7.5f) + nz() * expf(-kT * 400) * .25f) * kG * tmin(1.0f, kT * SR / 8); kT += dt; } lastKick = kick;
        float kduck = 1 - .55f * (kT < .4f ? expf(-kT * 8) * tmin(1.0f, kG) : 0);
        float snr = 0; if (sT < .4f) { sP += 190 * (1 + .3f * expf(-sT * 60)) * dt; float nn = nz(); sN += (nn - sN) * .35f; snr = (sinf(2 * PI * sP) * expf(-sT * 26) * .7f + (nn - sN) * expf(-sT * 16) * .6f) * sG; sT += dt; }
        float tom = tXf; tXf *= .985f; if (tT < .7f) { tP += tF * (1 + .6f * expf(-tT * 28)) * dt; tom += tanhf(sinf(2 * PI * tP) * 1.6f) * expf(-tT * 9) * tG; tT += dt; } lastTom = tom;
        // reese: two (band-limited) saws disagreeing, through a filter that breathes
        float i1 = subF * 2 * 1.006f * tape * dt, i2 = subF * 2 * .994f * tape * dt; rs1 += i1; rs1 -= floorf(rs1); rs2 += i2; rs2 -= floorf(rs2); float rz = (Leads::saw(rs1, i1) + Leads::saw(rs2, i2)) * .5f, fc = .035f + .05f * (.5f + .5f * sinf((float)pos * PI / 16)) * (.5f + heat); rlp += fc * rbp; float hi = rz - rlp - rbp * .7f; rbp += fc * hi; float reese = tanhf(rlp * 1.6f) * reeseE * subE * .42f;
        // pads
        float pg = section == INTRO || section == DOWN ? 1.0f : section == DROP ? .55f : .75f; padG += (pg - padG) * .00005f; float pl = 0, pr = 0; for (int k = 0; k < 4; k++) { float a = padF[k] * tape * dt, b = a * 1.0065f; padP[k] += a; padP[k] -= floorf(padP[k]); padP[k + 4] += b; padP[k + 4] -= floorf(padP[k + 4]); pl += Leads::saw(padP[k], a); pr += Leads::saw(padP[k + 4], b); } float pc = .06f + .03f * sinf((float)pos * PI / 64) + (section == DOWN ? .012f * secBar : 0) * .6f; padL += (pl - padL) * pc; padR += (pr - padR) * pc; float pq = .21f * duck * sty.pad * (1 - .35f * threat), padl = padL * padG * pq, padr = padR * padG * pq;
        // stab, the level's own instrument, tops
        stabE *= .99982f; float sx = 0; if (stabE > .01f) { for (int k = 0; k < 4; k++) { float a = stabF[k] * tape * dt; stabP[k] += a; stabP[k] -= floorf(stabP[k]); sx += Leads::saw(stabP[k], a); } stabLp += (sx - stabLp) * (.06f + .22f * stabE * stabE); sx = stabLp * stabE * stabE * .45f * sty.stab; } else stabE = 0;
        static const float TRIM[L_COUNT] = { .38f, .37f, .25f, .34f, .38f, .32f, .27f, .42f, .37f, .40f }, SEND[L_COUNT] = { .5f, .35f, .9f, .55f, .45f, .6f, .6f, .25f, .4f, .3f }, ROOM[L_COUNT] = { .5f, .45f, 1.1f, .9f, .25f, 1.3f, .9f, 1.5f, .35f, 1.6f }; float lv = section == DROP ? 1.0f : section == INTRO || section == DOWN ? .72f : .90f; leadG += (lv - leadG) * .0005f; float ll, lr; lead.render(style, threat, ll, lr); float lg = TRIM[style] * sty.lead * leadG * (.72f + .28f * duck) * tape; ll *= lg; lr *= lg; float ls = (ll + lr) * .5f * SEND[style], lroom = (ll + lr) * .5f * ROOM[style];
        float w = nz(); hatLp += (w - hatLp) * .6f; hatE *= .9993f; rideE *= .99965f; crashE *= .99994f; if (hatE < 1e-5f) hatE = 0; if (rideE < 1e-5f) rideE = 0; if (crashE < 1e-5f) crashE = 0;   // (no denormals)
        // the crash has its own voice: six inharmonic square partials (a cymbal's clang) over the noise
        float crash = 0; if (crashE > .002f && crashE < .999f) { static const float CF[6] = { 1423, 2131, 2937, 3811, 5077, 6803 }; for (int k = 0; k < 6; k++) { crP[k] += CF[k] * dt; crP[k] -= floorf(crP[k]); crash += crP[k] < .5f ? 1.0f : -1.0f; } crash = (crash * .06f + (w - hatLp) * .5f) * crashE * crashE * 1.1f; }
        float top = ((w - hatLp) * (hatE * hatE * 1.1f + rideE * rideE * .5f) + crash) * 1.6f; if (riseE > 0) { riseLp += (w - riseLp) * (.03f + .6f * riseE * riseE); top += riseLp * riseE * .45f; }   // tops up about 4 dB: the mix was dark
        // echo and room (the echo follows the tempo as it actually is, smoothed so it doesn't warble)
        echoBpm += (bpm * (1 + .035f * threat + tpS) - echoBpm) * .00002f; int dt3 = (int)(SR * 60 / echoBpm * .75f), dt2 = (int)(SR * 60 / echoBpm * .5f); float eL = dl[(dp + DLY - dt3) % DLY], eR = dr[(dp + DLY - dt2) % DLY]; dl[dp] = sx * .5f + ls * .75f + eR * .46f; dr[dp] = sx * .35f + ls * .55f + eL * .46f; dp = (dp + 1) % DLY; float rin = (dL + dR) * .05f + (padl + padr) * .55f + sx * .6f + lroom * .9f + (eL + eR) * .35f, rv[2]; static const int CL[4] = { 1557, 1617, 1491, 1422 }, AL[2] = { 556, 441 }; for (int c = 0; c < 2; c++) { float s = 0; for (int k = 0; k < NC; k++) { int n = CL[k] + c * 23; float y = comb[c][k][cp[c][k]]; cl[c][k] += (y - cl[c][k]) * .55f; comb[c][k][cp[c][k]] = rin + cl[c][k] * .83f; if (++cp[c][k] >= n) cp[c][k] = 0; s += y; } for (int k = 0; k < 2; k++) { float y = ap[c][k][app[c][k]], v = s + y * .5f; ap[c][k][app[c][k]] = v; s = y - v * .5f; if (++app[c][k] >= AL[k] + c * 23) app[c][k] = 0; } rv[c] = s * .16f; }
        float brkG = .8f, low = (sub * .5f + bassMid * 1.8f + reese * .7f) * kduck * (.65f + .35f * duck), hits = kick * .45f + snr * .34f;
        float l = dL * brkG + low + hits + tom * .45f + padl + sx * .9f + ll + top + eL * .7f + rv[0], rr = dR * brkG + low + hits + tom * .4f + padr + sx * .9f + lr + top * .9f + eR * .7f + rv[1];
        if (calm > 0) { float k = .45f * calm; l -= ll * k; rr -= lr * k; }   // in peace the lead sits back behind the pads
        if (solo) { l = ll; rr = lr; }
        if (meter) { float v[9] = { dL * brkG, low, hits, tom, padl, sx, ll, top, rv[0] + eL * .7f }; for (int i = 0; i < 9; i++) meter[i] += (double)v[i] * v[i]; }
        // muffle (pause, death, the scope, low health): two poles, down to ~400 Hz when paused, and quieter with it
        float mf = muffle; if (mf != mfLast) { mfLast = mf; mfK = mf > .01f ? powf(.03f, tmin(1.0f, mf)) : 1; }
        lpL += (l - lpL) * mfK; lpR += (rr - lpR) * mfK; lp2L += (lpL - lp2L) * mfK; lp2R += (lpR - lp2R) * mfK; float mg = 1 - .4f * tmin(1.0f, mf);
        // DC / rumble blocker (~25 Hz), then a gentle saturation at unity gain - the real limiter is on the master bus
        float xl = lp2L * mg, xr = lp2R * mg; hpL = xl - dcxL + .9965f * hpL; dcxL = xl; hpR = xr - dcxR + .9965f * hpR; dcxR = xr;
        float g = xf * (tape < 1 ? tape * tape * (3 - 2 * tape) : 1.0f); xl = hpL * .7f; xr = hpR * .7f;
        L = xl / (1 + fabsf(xl) * .3f) * g; R = xr / (1 + fabsf(xr) * .3f) * g;
    }
};
