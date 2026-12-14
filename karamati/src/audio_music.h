// audio_music.h - the live music. Nine styles: na-na pop (the theme song), bossa lounge, polka, disco, mambo,
// chip march, waltz, space lounge and swing. Each has its own drums, bass, comping and a rotating cast of lead
// instruments, and most hand their choruses to a little synthesised choir that sings "na na na" in three-part
// harmony. Pop leans on the J-pop "royal road" progression (IV - V - iii - vi), brass stabs, glockenspiel doubling
// and a key change up every chorus. The theme song and swing have hand-written tunes; the other styles write their
// own melody from a seed (a motif, then variations landing on chord tones), so every level gets its own song.
// A small Schroeder reverb glues it together.
#pragma once

struct Music {
    static const int RATE = 44100;
    double beat = 0; int bar = -1; float bpm = 132; int bpb = 4;
    struct Ev { float t; int kind; int a; float b, c; };   // kind: 0 kick 1 clap 2 hat 3 shaker 4 bass 5 comp 6 lead 7 tamb 8 hey 9 rim 10 open hat 11 chip noise 12 bongo 13 woodblock
    std::vector<Ev> ev; size_t evAt = 0; int chorus = 0; u32 r = 777;
    int style = 0; u32 seed = 1;
    // voices
    struct Pluck { float f, ph, ph2, env, dec, amp, lp, mph, idx, ratio, t, len; int kind; bool on; } pl[32];
    struct Hit { int kind; float t, amp, a, b, c; bool on; } hits[24];
    struct Lead { float f, tf, ph, ph2, env, gate, t, len; int vow; SVF f1, f2, f3; int inst; float glph[3], glenv; } ld;
    float bassF = 0, bassPh = 0, bassEnv = 0, bassLen = 0, bassT = 0, bassLp = 0, bassSl = 0; int bassKind = 0;
    float n() { return rnd01(r) * 2 - 1; }
    int key = 0;
    float noteF(float semi) const { return 261.63f * powf(2.0f, (semi + 5 + key) / 12.0f); }   // home key F
    // chord qualities: 0 maj7 1 m7 2 dom7 3 m6 4 aug7 5 major 6 minor 7 sus
    static void chordTones(int q, int* t) { static const int Q[8][4] = { {0,4,7,11},{0,3,7,10},{0,4,7,10},{0,3,7,9},{0,4,8,10},{0,4,7,12},{0,3,7,12},{0,5,7,10} }; for (int i = 0; i < 4; i++) t[i] = Q[q][i]; }
    struct Ch { int root, q; };
    // lead instruments: 0 scat, 1 whistle + glock, 2 kazoo, 3 vibraphone, 4 brass, 5 clarinet, 6 steel drum, 7 chip square,
    // 8 accordion, 9 theremin, 10 the choir. choir: 0 never, 1 sings the B sections, 2 sings every other chorus.
    // syl: what the choir sings (0 "na", 1 "ba", 2 "aah"). brass: stabs at the ends of phrases
    struct Style { const char* name; float bpm, swing; int bpb; Ch A[8], B[8]; int bass, comp, lead[4], keyBase; float verb; int choir, syl; bool brass, keyUp; };
    enum { NSTYLES = 9 };
    static const Style& ST(int s) {
        static const Style S[NSTYLES] = {
            { "na-na pop", 128, 0.5f, 4, { {5,0},{7,2},{4,1},{9,1},{5,0},{7,2},{0,5},{0,0} }, { {2,1},{7,2},{0,0},{9,1},{5,0},{4,1},{2,1},{7,7} }, 8, 0, { 1, 4, 2, 7 }, 0, 0.2f, 1, 0, true, true },
            { "bossa lounge", 124, 0.5f, 4, { {0,0},{0,0},{2,2},{2,2},{2,1},{7,2},{0,0},{7,4} }, { {5,0},{7,2},{4,1},{9,1},{2,1},{7,2},{0,0},{7,2} }, 1, 1, { 3, 1, 5, 3 }, -2, 0.24f, 1, 1, false, false },
            { "polka", 152, 0.5f, 4, { {0,5},{0,5},{7,2},{7,2},{7,2},{7,2},{0,5},{0,5} }, { {5,5},{5,5},{0,5},{0,5},{2,2},{7,2},{0,5},{7,2} }, 2, 6, { 5, 8, 4, 2 }, 2, 0.1f, 2, 0, true, true },
            { "disco", 118, 0.5f, 4, { {9,1},{9,1},{2,1},{7,2},{9,1},{9,1},{5,0},{7,7} }, { {5,0},{7,2},{4,1},{9,1},{5,0},{7,2},{2,1},{7,2} }, 3, 4, { 4, 3, 0, 2 }, -3, 0.2f, 1, 0, true, true },
            { "mambo", 116, 0.52f, 4, { {0,5},{5,5},{7,2},{0,5},{0,5},{5,5},{7,2},{0,5} }, { {5,5},{5,5},{0,5},{0,5},{7,2},{7,2},{0,5},{7,2} }, 4, 1, { 6, 4, 6, 1 }, 0, 0.18f, 2, 1, true, false },
            { "chip march", 140, 0.5f, 4, { {0,5},{5,5},{7,5},{0,5},{9,6},{5,5},{7,2},{0,5} }, { {5,5},{7,5},{4,6},{9,6},{5,5},{7,5},{0,5},{7,5} }, 5, 5, { 7, 7, 1, 7 }, 3, 0.08f, 0, 0, false, true },
            { "waltz", 168, 0.5f, 3, { {0,5},{0,5},{7,2},{7,2},{7,2},{7,2},{0,5},{0,5} }, { {5,5},{5,5},{0,5},{0,5},{2,2},{7,2},{0,5},{7,2} }, 6, 0, { 5, 1, 3, 8 }, -4, 0.25f, 2, 2, false, false },
            { "space lounge", 92, 0.5f, 4, { {0,0},{5,0},{9,1},{5,0},{0,0},{8,0},{10,0},{7,7} }, { {8,0},{10,0},{0,0},{0,0},{5,0},{4,1},{2,1},{7,7} }, 7, 7, { 9, 3, 9, 1 }, 1, 0.45f, 1, 2, false, false },
            { "swing", 132, 0.64f, 4, { {0,0},{9,1},{2,1},{7,2},{0,0},{9,2},{2,1},{7,2} }, { {5,0},{5,3},{4,1},{9,2},{2,1},{7,2},{0,0},{7,4} }, 0, 0, { 1, 2, 3, 0 }, 0, 0.16f, 0, 1, true, false } };
        return S[(unsigned)s % NSTYLES];
    }
    // swing keeps its own tune; {eighth, semitone (C4 = 0), length in eighths}
    struct Nt { int e, s, l; };
    static const Nt* swingTune(int sec, int b, int& n) {
        static const Nt A[8][8] = {
            { {0,16,1},{1,19,1},{2,16,2},{5,12,1},{6,14,1},{7,16,1} }, { {0,19,2},{2,21,1},{3,19,1},{4,16,3} },
            { {0,17,1},{1,17,1},{2,21,2},{4,17,1},{5,14,1},{6,12,1},{7,14,1} }, { {0,11,1},{1,14,1},{2,19,1},{3,17,1},{4,14,1},{5,11,1},{6,7,2} },
            { {0,16,1},{1,19,1},{2,24,2},{4,23,1},{5,19,1},{6,16,2} }, { {0,19,1},{1,16,1},{2,13,1},{3,16,1},{4,21,3} },
            { {0,17,2},{2,16,1},{3,14,1},{4,9,1},{5,12,1},{6,14,2} }, { {0,17,1},{1,16,1},{2,14,1},{3,11,1},{4,12,3} } };
        static const int An[8] = { 6, 4, 7, 7, 6, 5, 6, 5 };
        static const Nt B[8][8] = {
            { {0,21,3},{3,19,1},{4,17,1},{5,21,1},{6,24,2} }, { {0,20,3},{3,19,1},{4,17,1},{5,14,1},{6,17,2} },
            { {0,19,1},{1,23,1},{2,19,1},{3,16,1},{4,14,2},{6,16,2} }, { {0,16,1},{1,19,1},{2,21,1},{3,25,1},{4,28,2} },
            { {0,26,1},{1,24,1},{2,21,1},{3,17,1},{4,21,2},{6,14,2} }, { {0,23,1},{1,21,1},{2,19,1},{3,17,1},{4,14,1},{5,11,1},{6,14,1},{7,17,1} },
            { {0,16,4},{4,19,1},{5,16,1},{6,12,2} }, { {0,14,1},{2,14,1},{4,14,1},{6,19,2} } };
        static const int Bn[8] = { 5, 5, 6, 5, 6, 8, 4, 4 };
        if (sec == 0) { n = An[b]; return A[b]; } n = Bn[b]; return B[b];
    }
    // the theme song (na-na pop): a bouncy verse over IV - V - iii - vi, then a chorus the choir sings
    static const Nt* themeTune(int sec, int b, int& n) {
        static const Nt A[8][8] = {
            { {0,9,1},{1,9,1},{2,7,1},{3,9,2},{6,12,2} }, { {0,11,1},{1,12,1},{2,14,2},{4,12,1},{5,11,1},{6,7,2} },
            { {0,7,1},{1,7,1},{2,4,1},{3,7,2},{6,11,2} }, { {0,9,3},{4,5,1},{5,7,1},{6,9,2} },
            { {0,9,1},{1,9,1},{2,7,1},{3,9,2},{6,14,2} }, { {0,16,2},{2,14,1},{3,12,1},{4,14,2},{6,11,2} },
            { {0,12,4},{4,7,1},{5,9,1},{6,12,2} }, { {0,12,4},{5,7,1},{6,9,1},{7,11,1} } };
        static const int An[8] = { 5, 6, 5, 4, 5, 5, 4, 4 };
        static const Nt B[8][8] = {
            { {0,14,1},{1,14,1},{2,12,1},{3,14,1},{4,17,2},{6,14,2} }, { {0,16,1},{1,14,1},{2,12,1},{3,10,1},{4,12,4} },
            { {0,9,1},{1,12,1},{2,16,2},{4,14,1},{5,12,1},{6,9,2} }, { {0,12,3},{3,9,1},{4,5,2},{6,9,2} },
            { {0,14,1},{1,14,1},{2,12,1},{3,14,1},{4,17,2},{6,21,2} }, { {0,19,1},{1,16,1},{2,12,1},{3,16,1},{4,19,4} },
            { {0,17,1},{1,16,1},{2,14,1},{3,12,1},{4,14,2},{6,10,2} }, { {0,12,2},{2,14,2},{4,7,4} } };
        static const int Bn[8] = { 6, 5, 6, 4, 6, 5, 6, 3 };
        if (sec == 0) { n = An[b]; return A[b]; } n = Bn[b]; return B[b];
    }
    // a generated tune: 2 sections x 8 bars, built once per style + seed
    Nt gen[2][8][8]; int genN[2][8];
    void writeTune() {
        const Style& S = ST(style); u32 h = seed * 2654435761u + style * 40503u + 17; auto R = [&](int m) { h = h * 1664525u + 1013904223u; return (int)((h >> 8) % (u32)m); };
        static const int R4[][8] = { {0,2,4,6,-1}, {0,1,2,4,6,-1}, {0,3,4,6,-1}, {0,2,3,4,5,6,-1}, {0,1,2,3,4,6,-1}, {0,3,6,-1}, {0,2,4,5,6,7,-1}, {1,2,4,6,-1} };
        static const int R3[][8] = { {0,2,4,-1}, {0,3,4,-1}, {0,1,2,4,-1}, {0,2,3,4,-1}, {0,4,-1} };
        static const int SC[7] = { 0, 2, 4, 5, 7, 9, 11 };
        int eighths = S.bpb * 2;
        for (int sec = 0; sec < 2; sec++) {
            int motif[4]; for (int k = 0; k < 4; k++) motif[k] = S.bpb == 3 ? R(5) : R(8);
            int prev = 14 + sec * 3;
            for (int b = 0; b < 8; b++) {
                const Ch& ch = (sec ? S.B : S.A)[b]; int ct[4]; chordTones(ch.q, ct);
                int rid = motif[b % 4]; if (b == 3 || b == 7) rid = -1;   // phrase ends hold a long note
                std::vector<int> on; if (rid < 0) { on.push_back(0); if (R(2)) on.push_back(S.bpb == 3 ? 2 : 4); }
                else { const int* rr = S.bpb == 3 ? R3[rid] : R4[rid]; for (int k = 0; rr[k] >= 0; k++) on.push_back(rr[k]); }
                int dir = R(2) ? 1 : -1; genN[sec][b] = 0;
                for (size_t k = 0; k < on.size() && k < 8; k++) {
                    bool strong = on[k] % (S.bpb == 3 ? 2 : 4) == 0 || k == 0; int note;
                    if (strong) {   // nearest chord tone to where the line already is
                        int best = prev, bd = 99; for (int o = 0; o < 3; o++) for (int i = 0; i < 4; i++) { int c = ch.root + ct[i] % 12 + 12 * o; int d = abs(c - prev) + (R(3) == 0 ? 2 : 0); if (d < bd && c >= 7 && c <= 28) { bd = d; best = c; } } note = best;
                    } else {        // a scale step on
                        int deg = 0, oct = prev / 12, pc = ((prev % 12) + 12) % 12; for (int i = 0; i < 7; i++) if (SC[i] <= pc) deg = i;
                        deg += dir * (1 + (R(4) == 0)); while (deg < 0) { deg += 7; oct--; } while (deg > 6) { deg -= 7; oct++; } note = SC[deg] + oct * 12;
                        if (note < 7 || note > 28) { dir = -dir; note = prev + dir * 2; }
                    }
                    if (R(5) == 0) dir = -dir;
                    int end = k + 1 < on.size() ? on[k + 1] : eighths; Nt& t = gen[sec][b][genN[sec][b]++]; t.e = on[k]; t.s = note; t.l = tmax(1, end - on[k]); prev = note;
                }
            }
        }
    }
    float swingT(float e) const { float b = floorf(e / 2); return b + (fmodf(e, 2.0f) >= 1 ? ST(style).swing : 0.0f); }   // eighth index -> beat
    void genBar() {
        bar++; ev.clear(); evAt = 0;
        const Style& S = ST(style); bpm = S.bpm; bpb = S.bpb; bassKind = S.bass;
        int sec, b; bool brk = false, intro = bar < 4;
        if (intro) { sec = 0; b = bar; }
        else { int k = (bar - 4) % 36; chorus = (bar - 4) / 36; if (k < 32) { int part = k / 8; sec = S.keyUp ? (part >= 2) : (part == 2); b = k % 8; }   /* pop: verse, verse, chorus, chorus */ else { sec = 0; b = 4 + (k - 32); brk = true; } }
        { static const int KEYS[4] = { 0, 2, -3, 3 }, UP[4] = { 0, 1, 3, -2 };   // pop styles go up a step each chorus
          key = S.keyBase + (intro ? 0 : (S.keyUp ? UP : KEYS)[chorus % 4]); }
        const Ch* CS = sec ? S.B : S.A; Ch ch = CS[b]; int nextRoot = b + 1 < 8 ? CS[b + 1].root : S.A[0].root;
        curRoot = ch.root; curQ = ch.q;
        auto add = [&](float t, int kind, int a, float bb, float cc) { Ev e; e.t = t; e.kind = kind; e.a = a; e.b = bb; e.c = cc; ev.push_back(e); };
        bool light = intro && bar < 2; int ct[4]; chordTones(ch.q, ct); int R0 = ch.root > 6 ? ch.root - 12 : ch.root;
        auto chordAt = [&](float t, float len, int kind, int lowest) { for (int i = 0; i < 4; i++) { int s = ch.root + ct[i]; while (s < lowest) s += 12; while (s > lowest + 12) s -= 12; add(t, 5, s, len, (float)kind + i * 0.001f); } };
        // ---- drums
        switch (style) {
        case 0: for (int q = 0; q < 4; q++) add((float)q, 0, 0, q == 0 ? 1.0f : 0.8f, 0); if (b % 4 == 3 && !light) add(3.5f, 0, 0, 0.6f, 0);
            if (!light) { add(1, 1, 0, 1, 0); add(3, 1, 0, 1, 0); for (int s = 0; s < 16; s++) add(s / 4.0f, 2, 0, (s % 4 == 2) ? 0.8f : 0.35f, 0); for (int q = 0; q < 4; q++) add(q + 0.5f, 7, 0, 0.45f, 0);
                if (b == 7) for (int s = 0; s < 4; s++) add(3 + s * 0.25f, 1, 0, 0.5f + s * 0.12f, 0); }
            break;
        case 8: add(0, 0, 0, 1, 0); add(2, 0, 0, 0.8f, 0); if (rnd01(r) < 0.4f && !light) add(2.64f, 0, 0, 0.55f, 0);
            if (!light) { add(1, 1, 0, 1, 0); add(3, 1, 0, 1, 0); for (int s = 0; s < 16; s++) add(s / 4.0f + ((s & 1) ? 0.08f : 0), 3, 0, (s % 4 == 0) ? 0.8f : 0.4f, 0); add(3.64f, 7, 0, 0.7f, 0); }
            for (int e = 0; e < 8; e++) add(swingT((float)e), 2, 0, (e & 1) ? 0.55f : 0.9f, 0); break;
        case 1: add(0, 0, 0, 0.7f, 0); add(1.5f, 0, 0, 0.45f, 0); add(2, 0, 0, 0.7f, 0); add(3.5f, 0, 0, 0.45f, 0);
            if (!light) { const float CL[5] = { 0, 0.75f, 1.5f, 2.5f, 3 }; for (float c : CL) add(c + ((bar & 1) ? 0.0f : 0.5f) * (c > 2 ? 1 : 0), 9, 0, 0.8f, 0); for (int s = 0; s < 16; s++) add(s / 4.0f, 3, 0, (s % 2 == 0) ? 0.7f : 0.35f, 0); }
            for (int e = 0; e < 8; e++) add(e * 0.5f, 2, 0, 0.35f, 0); break;
        case 2: add(0, 0, 0, 1, 0); add(2, 0, 0, 0.9f, 0); if (!light) { add(1, 1, 0, 0.8f, 0); add(3, 1, 0, 0.8f, 0); if (bar % 4 == 3) { add(3.5f, 1, 0, 0.6f, 0); add(3.75f, 1, 0, 0.7f, 0); } }
            for (int e = 0; e < 4; e++) add(e + 0.5f, 2, 0, 0.7f, 0); if (!light && (bar & 1)) add(3.5f, 7, 0, 0.6f, 0); break;
        case 3: for (int q = 0; q < 4; q++) add((float)q, 0, 0, 1, 0); if (!light) { add(1, 1, 0, 0.9f, 0); add(3, 1, 0, 0.9f, 0); for (int q = 0; q < 4; q++) add(q + 0.5f, 10, 0, 0.7f, 0); for (int s = 0; s < 16; s++) if (s % 2) add(s / 4.0f, 2, 0, 0.35f, 0); add(1.5f, 7, 0, 0.4f, 0); add(3.5f, 7, 0, 0.4f, 0); } break;
        case 4: add(0, 0, 0, 0.9f, 0); add(1.5f, 0, 0, 0.5f, 0); add(2, 0, 0, 0.9f, 0); add(3.5f, 0, 0, 0.5f, 0);
            if (!light) { for (int s = 0; s < 16; s++) add(s / 4.0f, 3, 0, (s % 4 == 2) ? 0.8f : 0.4f, 0); const float BG[6] = { 0.5f, 1, 1.75f, 2.5f, 3, 3.75f }; for (int i = 0; i < 6; i++) add(BG[i], 12, i & 1, 0.7f, 0);
                const float CL[5] = { 0, 0.75f, 1.5f, 2.5f, 3 }; for (float c : CL) add(c, 13, 0, 0.55f, 0); add(1, 9, 0, 0.6f, 0); add(3, 9, 0, 0.6f, 0); }
            if (brk && b == 6) add(2.0f, 8, 0, 1, 0); break;
        case 5: add(0, 0, 0, 0.9f, 1); add(2, 0, 0, 0.9f, 1); if (bar & 1) add(2.5f, 0, 0, 0.6f, 1); if (!light) { add(1, 11, 0, 0.9f, 0); add(3, 11, 0, 0.9f, 0); }
            for (int e = 0; e < 8; e++) add(e * 0.5f, 11, 1, 0.3f, 1); break;
        case 6: add(0, 0, 0, 0.8f, 0); if (!light) { add(1, 9, 0, 0.5f, 0); add(2, 9, 0, 0.5f, 0); } for (int e = 0; e < 6; e++) add(e * 0.5f, 3, 0, (e % 2) ? 0.25f : 0.45f, 0); if (b == 7) add(2, 7, 0, 0.6f, 0); break;
        case 7: add(0, 0, 0, 0.6f, 0); if (!light) { add(2.5f, 0, 0, 0.4f, 0); add(3, 9, 0, 0.35f, 0); for (int e = 0; e < 8; e++) add(e * 0.5f, 3, 0, 0.2f, 0); } break;
        }
        if (brk && (b == 5 || b == 7)) add((float)bpb - 1, 8, 0, 1, 0);
        // ---- bass
        switch (style) {
        case 0: { const float at[7] = { 0, 0.75f, 1.5f, 2, 2.5f, 3, 3.5f }; const int iv[7] = { 0, 12, 0, 7, 12, 0, ch.q == 1 ? 10 : 7 }; const float ln[7] = { 0.6f, 0.25f, 0.4f, 0.4f, 0.25f, 0.4f, 0.3f };
            for (int i = 0; i < 7; i++) add(at[i], 4, R0 - 24 + iv[i], 0.85f, ln[i]); break; }   // funky octave bass
        case 8: { int nt[4] = { R0, R0 + ct[2], R0 + ((bar & 1) ? 12 : ct[1]), nextRoot + ((nextRoot > R0 + 6) ? -12 : 0) + ((rnd01(r) < 0.5f) ? 1 : -1) }; if (nt[3] > R0 + 14) nt[3] -= 12;
            for (int i = 0; i < 4; i++) add((float)i, 4, nt[i] - 24, 0.8f, i == 3 ? 0.4f : 0.75f); if (!light && rnd01(r) < 0.5f) add(1.64f, 4, nt[1] - 24, 0.45f, 0.3f); break; }
        case 1: add(0, 4, R0 - 24, 0.8f, 1.3f); add(1.5f, 4, R0 + 7 - 24, 0.7f, 0.45f); add(2, 4, R0 + 7 - 24, 0.8f, 1.3f); add(3.5f, 4, R0 - 24, 0.7f, 0.45f); break;
        case 2: add(0, 4, R0 - 24, 0.9f, 0.6f); add(2, 4, R0 - 29, 0.9f, 0.6f); break;   // oom (root) - pah - oom (fifth below) - pah
        case 3: for (int e = 0; e < 8; e++) add(e * 0.5f, 4, R0 - 24 + ((e & 1) ? 12 : 0), 0.8f, 0.35f); break;
        case 4: add(0, 4, R0 - 24, 0.9f, 1.2f); add(1.5f, 4, R0 - 24, 0.8f, 0.4f); add(2, 4, R0 + 7 - 24, 0.8f, 0.9f); add(3, 4, R0 + 4 - 24, 0.7f, 0.4f); add(3.5f, 4, nextRoot - 1 - 24, 0.6f, 0.4f); break;
        case 5: { int arp[8] = { 0, 12, 7, 12, 0, 12, ct[1], 7 }; for (int e = 0; e < 8; e++) add(e * 0.5f, 4, R0 - 24 + arp[e], 0.8f, 0.4f); break; }
        case 6: add(0, 4, R0 - 24 + ((bar & 1) ? 7 : 0), 0.9f, 0.8f); break;
        case 7: add(0, 4, R0 - 24, 0.8f, 3.8f); break;
        }
        // ---- comping
        if (!light) switch (style) {
        case 0: for (int q = 0; q < 4; q++) chordAt(q + 0.5f, 0.22f, 0, 0); chordAt(0, 3.9f, 7, -5); break;   // offbeat e-piano over a soft pad
        case 8: { float at[3] = { 0, 1.64f, 3.0f }; float ln[3] = { 0.9f, 0.3f, 0.5f }; for (int h = 0; h < 3; h++) { if (h == 2 && (bar & 1)) continue; chordAt(at[h], ln[h], 0, -2); } break; }
        case 1: { float at[4] = { 0, 1.5f, 2.5f, 3.5f }; for (int h = 0; h < 4; h++) chordAt(at[h], 0.4f, 1, -1); break; }
        case 2: chordAt(1, 0.3f, 6, 0); chordAt(3, 0.3f, 6, 0); if (bar & 1) chordAt(3.5f, 0.25f, 6, 0); break;
        case 3: { float at[4] = { 0.5f, 1.75f, 2.5f, 3.25f }; for (float t : at) chordAt(t, 0.2f, 4, 2); chordAt(0, 3.9f, 7, -3); break; }
        case 4: for (int q = 0; q < 4; q++) chordAt(q + 0.5f, 0.25f, 4, 0); break;
        case 5: for (int s = 0; s < 16; s++) { int i = s % 4; int s2 = ch.root + ct[i == 3 ? 1 : i]; while (s2 < 7) s2 += 12; while (s2 > 19) s2 -= 12; add(s / 4.0f, 5, s2, 0.2f, 5); } break;
        case 6: chordAt(1, 0.45f, 0, 0); chordAt(2, 0.45f, 0, 0); break;
        case 7: chordAt(0, 3.9f, 7, -5); for (int e = 0; e < 8; e++) { int s2 = ch.root + ct[(e * 3) % 4] + 12; while (s2 > 26) s2 -= 12; add(e * 0.5f, 5, s2, 0.6f, 2); } break;
        }
        // ---- brass stabs at the end of every four bars ("bwaa-BAP!")
        if (S.brass && !light && b % 4 == 3 && bpb == 4) { chordAt(2.5f, 0.2f, 8, 3); chordAt(3.0f, 0.2f, 8, 3); chordAt(3.5f, 0.45f, 8, 3); }
        // ---- the lead: the choir takes the choruses in most styles
        if (!intro && !brk) { int inst = S.lead[chorus % 4];
            if ((S.choir == 1 && sec == 1) || (S.choir == 2 && (chorus & 1) && sec == 0)) inst = 10;
            int nn; const Nt* m; if (style == 8) m = swingTune(sec, b, nn); else if (style == 0) m = themeTune(sec, b, nn); else { m = gen[sec][b]; nn = genN[sec][b]; }
            int oct = (inst == 1 || inst == 7) ? 0 : -12;
            for (int i = 0; i < nn; i++) { float t0 = swingT((float)m[i].e), t1 = swingT((float)(m[i].e + m[i].l)); if (m[i].e + m[i].l >= bpb * 2) t1 = bpb + (m[i].e + m[i].l - bpb * 2) * 0.5f;
                add(t0, 6, m[i].s + oct, (t1 - t0) * 0.92f, (float)inst);
                if (style == 0 && (inst == 10 || sec == 0)) add(t0, 5, m[i].s + 12, 0.5f, 9.0f); } }   // glockenspiel doubling
        if (brk && b >= 6) for (int i = 0; i < bpb; i++) add((float)i, 6, 12 + (i == bpb - 1 ? 7 : 0), 0.3f, S.choir ? 10.0f : (float)S.lead[0]);
    }
    // ---- the choir: three voices, the tune on top and two chord tones under it, each singing a syllable
    int curRoot = 0, curQ = 0;
    struct Voice { float f, tf, ph; SVF a, b; } cv[3]; float cGate = 0, cT = 9, cLen = 0, cEnv = 0; int cCons = 0;
    void sing(float semi, float len) {
        int ct[4]; chordTones(curQ, ct); float n[3] = { semi, 0, 0 };
        for (int v = 1; v < 3; v++) {   // the nearest chord tone at least a third below the voice above
            float best = n[v - 1] - 3, bd = 99; for (int o = -3; o <= 3; o++) for (int i = 0; i < 4; i++) { float c = (float)(curRoot + ct[i] % 12 + 12 * o); float d = n[v - 1] - c; if (d >= 3 && d < bd) { bd = d; best = c; } } n[v] = best; }
        for (int v = 0; v < 3; v++) { cv[v].tf = noteF(n[v]); if (cEnv < 0.05f) cv[v].f = cv[v].tf; }
        cGate = 1; cT = 0; cLen = len; const Style& S = ST(style); cCons = S.syl == 2 ? -1 : (S.syl == 1 ? 1 : (rnd01(r) < 0.8f ? 0 : 2));
    }
    void choirSample(float& l, float& rr, float& wl, float& wr) {
        const float dt = 1.0f / RATE; cT += dt; if (cT > cLen) cGate = 0;
        cEnv += ((cGate > 0 ? 1.0f : 0.0f) - cEnv) * (cGate > 0 ? 0.006f : 0.0012f); if (cEnv < 0.0005f) return;
        // consonant: "n" (nasal, dull), "b" (a quick pop from closed lips), "d"; then the vowel "a" (or "aah" held open)
        float on = cCons < 0 ? 1.0f : tmin(1.0f, cT / 0.05f); float f1v = cCons < 0 ? 680 : 780, f2v = cCons < 0 ? 1100 : 1240;
        float f1c = cCons == 0 ? 280 : cCons == 1 ? 220 : 330, f2c = cCons == 0 ? 1600 : cCons == 1 ? 800 : 1750;
        float f1 = lerpf(f1c, f1v, on), f2 = lerpf(f2c, f2v, on), amp = cCons == 0 ? (0.45f + 0.55f * on) : (0.2f + 0.8f * on);
        for (int v = 0; v < 3; v++) { Voice& c = cv[v]; c.f += (c.tf - c.f) * 0.003f; float vib = 1 + sinf(cT * 2 * PI * (5.2f + v * 0.4f) + v) * 0.006f * tmin(1.0f, cT * 3);
            c.ph += c.f * vib * (1 + (v - 1) * 0.0015f) * dt; c.ph -= floorf(c.ph); float saw = c.ph * 2 - 1;
            float x = (c.a.run(saw, f1 * (1 + v * 0.04f), 0.13f, (float)RATE) + c.b.run(saw, f2 * (1 - v * 0.03f), 0.11f, (float)RATE) * 0.6f) * cEnv * amp * (v == 0 ? 0.13f : 0.09f);
            float pan = (v - 1) * 0.35f; l += x * (1 - pan); rr += x * (1 + pan); wl += x * 0.7f; wr += x * 0.7f; }
    }
    Pluck* freePluck() { for (int i = 0; i < 32; i++) if (!pl[i].on) return &pl[i]; return 0; }
    void pluck(int kind, float semi, float len, float amp) {
        Pluck* p = freePluck(); if (!p) return; memset(p, 0, sizeof *p); p->on = true; p->kind = kind; p->f = noteF(semi); p->ph = rnd01(r); p->env = 1; p->amp = amp; p->len = len * 60 / bpm; p->idx = 1.6f; p->ratio = 1;
        p->dec = 1.0f / (p->len + 0.08f);
        if (kind == 1) { p->idx = 2.2f; p->dec = 3.2f; }
        if (kind == 2) { p->dec = 0.9f; }
        if (kind == 3) { p->ratio = 1.5f; p->idx = 1.4f; p->dec = 2.2f; }
        if (kind == 4) { p->dec = 9; }
    }
    void trigger(const Ev& e) {
        if (e.kind <= 3 || (e.kind >= 7 && e.kind != 4 && e.kind != 5 && e.kind != 6)) { for (int i = 0; i < 24; i++) if (!hits[i].on) { Hit& h = hits[i]; h.on = true; h.kind = e.kind; h.t = 0; h.amp = e.b; h.a = h.b = 0; h.c = e.c + e.a * 10; return; } return; }
        if (e.kind == 4) { bassF = noteF((float)e.a); bassEnv = 1; bassLen = e.c * 60 / bpm; bassT = 0; bassSl = 1; return; }
        if (e.kind == 5) { int k = (int)e.c; static const float AMP[10] = { 0.16f, 0.15f, 0.14f, 0.1f, 0.1f, 0.05f, 0.07f, 0.045f, 0.075f, 0.09f }; if (k < 0 || k > 9) return; pluck(k, (float)e.a, e.b, AMP[k]); return; }
        if (e.kind == 6) { int inst = (int)e.c;
            if (inst == 10) { sing((float)e.a, e.b * 60 / bpm); return; }
            if (inst == 3) { pluck(2, (float)e.a + 12, e.b, 0.34f); return; }
            if (inst == 6) { pluck(3, (float)e.a + 12, e.b, 0.3f); return; }
            ld.tf = noteF((float)e.a); if (ld.gate <= 0 && ld.env < 0.05f) ld.f = ld.tf * (inst == 4 ? 0.9f : 0.94f); ld.gate = 1; ld.t = 0; ld.len = e.b * 60 / bpm;
            static const int seq[11] = { 0, 0, 2, 3, 0, 1, 4, 2, 0, 3, 5 }; ld.vow = seq[rnd32(r) % 11]; ld.inst = inst; ld.glenv = 1; return; }
    }
    // ---- reverb
    static const int NC = 4; float cb[2][NC][1800]; int cl[2][NC], ci[2][NC]; float cf[2][NC]; float ab[2][2][700]; int al[2][2], ai[2][2];
    void verbInit() { static const int CL[NC] = { 1557, 1617, 1491, 1422 }, AL[2] = { 556, 441 }; memset(cb, 0, sizeof cb); memset(ab, 0, sizeof ab); memset(cf, 0, sizeof cf);
        for (int c = 0; c < 2; c++) { for (int i = 0; i < NC; i++) { cl[c][i] = CL[i] + c * 23; ci[c][i] = 0; } for (int i = 0; i < 2; i++) { al[c][i] = AL[i] + c * 23; ai[c][i] = 0; } } }
    float verb(int c, float x) { float o = 0; for (int i = 0; i < NC; i++) { float& s = cb[c][i][ci[c][i]]; float y = s; cf[c][i] = y * 0.7f + cf[c][i] * 0.3f; s = x + cf[c][i] * 0.8f; if (++ci[c][i] >= cl[c][i]) ci[c][i] = 0; o += y; }
        o *= 0.25f; for (int i = 0; i < 2; i++) { float& s = ab[c][i][ai[c][i]]; float y = s - o * 0.5f; s = o + y * 0.5f; o = y; if (++ai[c][i] >= al[c][i]) ai[c][i] = 0; } return o; }
    void reset() { beat = 0; bar = -1; memset(pl, 0, sizeof pl); memset(hits, 0, sizeof hits); memset(&ld, 0, sizeof ld); memset(cv, 0, sizeof cv); cGate = cEnv = 0; cT = 9; bassEnv = 0; verbInit(); writeTune(); genBar(); }
    void setStyle(int s, u32 sd) { style = (unsigned)s % NSTYLES; seed = sd; reset(); }
    // one stereo sample
    void sample(float& L, float& R) {
        const float dt = 1.0f / RATE; float spb = 60.0f / bpm;
        beat += dt / spb; if (beat >= bpb) { beat -= bpb; genBar(); }
        while (evAt < ev.size() && ev[evAt].t <= beat) trigger(ev[evAt++]);
        float l = 0, rr = 0;
        for (int i = 0; i < 24; i++) { Hit& h = hits[i]; if (!h.on) continue; float t = h.t, x = 0; bool chip = h.c > 0.5f && h.c < 1.5f;
            switch (h.kind) {
            case 0: { if (chip) { float f = 40 + 200 * expf(-t * 30); h.a += f * dt; float tri = fabsf(fmodf(h.a, 1.0f) * 4 - 2) - 1; x = tri * expf(-t * 12) * 0.8f; }
                      else { float f = 52 + 110 * expf(-t * 28); h.a += 2 * PI * f * dt; x = sinf(h.a) * expf(-t * 9) * 0.9f + n() * expf(-t * 300) * 0.2f; }
                      if (t > 0.4f) h.on = false; x *= h.amp; l += x; rr += x; break; }
            case 1: { float y = n(); h.a += (y - h.a) * 0.45f; h.b += (h.a - h.b) * 0.12f; float bp = h.a - h.b; float e = (t < 0.03f ? (0.6f + 0.4f * sinf(t * 2 * PI * 100)) : 1) * expf(-t * 18); x = bp * e * 0.9f; if (t > 0.3f) h.on = false; x *= h.amp; l += x * 0.9f; rr += x; break; }
            case 2: { float y = n(); h.a += (y - h.a) * 0.6f; x = (y - h.a) * expf(-t * 55) * 0.22f; if (t > 0.12f) h.on = false; x *= h.amp; l += x * 0.7f; rr += x; break; }
            case 3: { float y = n(); h.a += (y - h.a) * 0.5f; x = (y - h.a) * sinf(PI * tmin(1.0f, t / 0.06f)) * 0.06f; if (t > 0.06f) h.on = false; x *= h.amp; l += x; rr += x * 0.6f; break; }
            case 7: { float y = n(); h.a += (y - h.a) * 0.7f; float jing = sinf(2 * PI * 6300 * t) * sinf(2 * PI * 8100 * t); x = (y - h.a) * (0.5f + jing) * expf(-t * 14) * 0.15f; if (t > 0.3f) h.on = false; x *= h.amp; l += x * 1.1f; rr += x * 0.5f; break; }
            case 8: { float f0 = 190 + 25 * sinf(t * 30); h.a += f0 * dt; float saw = (h.a - floorf(h.a)) * 2 - 1; float e = tmin(1.0f, t * 60) * expf(-t * 7);
                static SVF a1, a2; x = (a1.run(saw, 560, 0.12f, (float)RATE) + a2.run(saw, 1800, 0.12f, (float)RATE) * 0.6f + n() * 0.1f) * e * 0.12f; if (t > 0.5f) h.on = false; x *= h.amp; l += x; rr += x; break; }
            case 9: { x = (sinf(2 * PI * 1700 * t) * 0.6f + sinf(2 * PI * 820 * t) * 0.5f) * expf(-t * 70) * 0.35f; if (t > 0.08f) h.on = false; x *= h.amp; l += x * 0.6f; rr += x; break; }
            case 10: { float y = n(); h.a += (y - h.a) * 0.6f; x = (y - h.a) * expf(-t * 12) * 0.16f; if (t > 0.3f) h.on = false; x *= h.amp; l += x; rr += x * 0.8f; break; }
            case 11: { if (fmodf(t * 8000, 1.0f) < 0.2f) h.b = n(); x = h.b * expf(-t * (h.c > 10 ? 60 : 16)) * 0.25f; if (t > 0.25f) h.on = false; x *= h.amp; l += x; rr += x; break; }
            case 12: { float f = (h.c > 5 ? 310 : 230) * (1 + 0.4f * expf(-t * 40)); h.a += f * dt; x = sinf(2 * PI * h.a) * expf(-t * 22) * 0.4f; if (t > 0.25f) h.on = false; x *= h.amp; if (h.c > 5) { l += x * 0.5f; rr += x; } else { l += x; rr += x * 0.5f; } break; }
            case 13: { x = sinf(2 * PI * 1100 * t) * expf(-t * 50) * 0.4f; if (t > 0.1f) h.on = false; x *= h.amp; l += x; rr += x; break; }
            }
            h.t += dt; }
        // bass
        if (bassEnv > 0.0005f) { bassT += dt; bassSl *= 0.995f; float f = bassF * (1 - 0.03f * bassSl); bassPh += f * dt; bassPh -= floorf(bassPh); float x = 0, rel = bassT > bassLen ? expf(-(bassT - bassLen) * 40) : 1;
            switch (bassKind) {
            case 2: { float saw = bassPh * 2 - 1; bassEnv = tmin(1.0f, bassT * 60) * rel * expf(-bassT * 1.5f); x = saw * bassEnv * 0.3f; bassLp += (x - bassLp) * 0.08f; x = bassLp * 2.2f; break; }   // tuba
            case 3: { float saw = bassPh * 2 - 1; bassEnv = rel * expf(-bassT * 4); x = saw * bassEnv * 0.32f; bassLp += (x - bassLp) * (0.05f + 0.25f * expf(-bassT * 20)); x = bassLp * 1.6f; break; }   // synth bass
            case 5: { float tri = fabsf(bassPh * 4 - 2) - 1; bassEnv = rel; x = tri * bassEnv * 0.4f; break; }   // chip triangle
            case 7: { bassEnv = tmin(1.0f, bassT * 8) * rel * expf(-bassT * 0.6f); x = sinf(2 * PI * bassPh) * bassEnv * 0.45f; break; }   // deep space sine
            default: { float sq = sinf(2 * PI * bassPh) + 0.25f * sinf(4 * PI * bassPh) + 0.12f * sinf(6 * PI * bassPh); bassEnv = expf(-bassT * (bassKind == 1 ? 2.2f : 3.5f)) * rel; x = sq * bassEnv * 0.42f; bassLp += (x - bassLp) * 0.5f; x = bassLp; break; }
            }
            l += x; rr += x; }
        // comping and percussive leads
        float vl = 0, vr = 0;
        for (int i = 0; i < 32; i++) { Pluck& p = pl[i]; if (!p.on) continue; p.t += dt; p.ph += p.f * dt; p.ph -= floorf(p.ph); p.mph += p.f * p.ratio * dt; p.mph -= floorf(p.mph); float x = 0;
            switch (p.kind) {
            case 0: p.env *= 1 - p.dec * dt * 2.2f; p.idx *= 0.9997f; x = sinf(2 * PI * p.ph + p.idx * p.env * sinf(2 * PI * p.mph)) * p.env; break;   // e-piano
            case 1: p.env *= 1 - p.dec * dt; x = sinf(2 * PI * p.ph + p.idx * p.env * p.env * sinf(2 * PI * p.mph)) * p.env; break;   // nylon guitar
            case 2: p.env *= 1 - p.dec * dt; x = (sinf(2 * PI * p.ph) + 0.25f * sinf(8 * PI * p.ph) * p.env) * p.env * (1 + 0.3f * sinf(p.t * 2 * PI * 5.5f)) * tmin(1.0f, p.t * 600); break;   // vibraphone
            case 3: p.env *= 1 - p.dec * dt; x = sinf(2 * PI * p.ph + p.idx * p.env * sinf(2 * PI * p.mph)) * p.env * tmin(1.0f, p.t * 800) + 0.3f * sinf(4 * PI * p.ph) * p.env * p.env; break;   // steel drum
            case 4: { p.env *= 1 - p.dec * dt; float pu = p.ph < 0.28f ? 1.0f : -0.4f; p.lp += (pu - p.lp) * (0.1f + 0.5f * p.env); x = p.lp * p.env; break; }   // clav
            case 5: { float e = p.t < p.len ? 1 : expf(-(p.t - p.len) * 60); p.env = e; x = (p.ph < 0.5f ? 1.0f : -1.0f) * e * expf(-p.t * 3); break; }   // chip
            case 6: { float e = tmin(1.0f, p.t * 80) * (p.t < p.len ? 1 : expf(-(p.t - p.len) * 30)); p.env = e; p.ph2 += p.f * 1.006f * dt; p.ph2 -= floorf(p.ph2);
                      float s = (p.ph * 2 - 1) + (p.ph2 * 2 - 1); p.lp += (s - p.lp) * 0.25f; x = p.lp * e * (1 + 0.15f * sinf(p.t * 2 * PI * 6)); break; }   // accordion
            case 7: { float e = tmin(1.0f, p.t * 3) * (p.t < p.len ? 1 : expf(-(p.t - p.len) * 3)); p.env = e; p.ph2 += p.f * 1.008f * dt; p.ph2 -= floorf(p.ph2);
                      float s = (p.ph * 2 - 1) + (p.ph2 * 2 - 1); p.lp += (s - p.lp) * 0.04f; x = p.lp * e * 1.4f; break; }   // pad
            case 8: { float e = tmin(1.0f, p.t * 70) * (p.t < p.len ? 0.75f + 0.25f * expf(-p.t * 12) : expf(-(p.t - p.len) * 25)); p.env = e; p.ph2 += p.f * 1.005f * dt; p.ph2 -= floorf(p.ph2);
                      float s = (p.ph * 2 - 1) + (p.ph2 * 2 - 1); p.lp += (s - p.lp) * (0.04f + 0.35f * e * e); x = p.lp * e * 1.3f; break; }   // brass section
            case 9: { p.env *= 1 - 2.6f * dt; x = (sinf(2 * PI * p.ph) + 0.35f * sinf(2 * PI * p.ph * 2.76f) * p.env + 0.12f * sinf(2 * PI * p.ph * 5.4f) * p.env * p.env) * p.env * tmin(1.0f, p.t * 900); break; }   // glockenspiel
            }
            if (p.env < 0.002f && p.t > 0.02f) p.on = false; x *= p.amp; float pan = (i % 5) / 4.0f - 0.5f; l += x * (1 - pan * 0.4f); rr += x * (1 + pan * 0.4f); vl += x * 0.6f; vr += x * 0.6f; }
        // sustained lead
        { Lead& d = ld; d.t += dt; if (d.t > d.len) d.gate = 0; float target = d.gate > 0 ? 1.0f : 0.0f; float atk = d.inst == 9 ? 0.0015f : d.inst == 4 ? 0.006f : 0.004f; d.env += (target - d.env) * (d.gate > 0 ? atk : 0.0016f);
            d.f += (d.tf - d.f) * (d.inst == 9 ? 0.0006f : 0.0025f); float vd = d.inst == 9 ? 0.03f : d.inst == 7 ? 0.008f : 0.012f, vr2 = d.inst == 9 ? 4.5f : 5.6f;
            float vib = d.t > 0.14f ? sinf(d.t * 2 * PI * vr2) * vd * tmin(1.0f, (d.t - 0.14f) * 4) : 0; float f = d.f * (1 + vib);
            if (d.env > 0.0005f || d.glenv > 0.001f) {
                d.ph += f * dt; d.ph -= floorf(d.ph); float x = 0;
                switch (d.inst) {
                case 0: { float saw = d.ph * 2 - 1; float on = tmin(1.0f, d.t / 0.045f); int v = d.vow; float f1 = lerpf(250, VOW[v][0], on), f2 = lerpf(700, VOW[v][1], on), f3 = VOW[v][2];   // scat voice
                    x = (d.f1.run(saw, f1, 0.14f, (float)RATE) * 1.1f + d.f2.run(saw, f2, 0.12f, (float)RATE) * 0.7f + d.f3.run(saw, f3, 0.2f, (float)RATE) * 0.25f) * d.env * 0.14f * (0.75f + 0.25f * on); break; }
                case 1: { x = (sinf(2 * PI * d.ph) + n() * 0.04f) * d.env * 0.2f;   // whistle + glockenspiel
                    for (int k = 0; k < 3; k++) { static const float pr[3] = { 2, 5.52f, 10.8f }; d.glph[k] += f * pr[k] * dt; d.glph[k] -= floorf(d.glph[k]); }
                    d.glenv *= 0.99985f; x += (sinf(2 * PI * d.glph[0]) + 0.3f * sinf(2 * PI * d.glph[1]) * d.glenv + 0.1f * sinf(2 * PI * d.glph[2]) * d.glenv * d.glenv) * d.glenv * 0.1f; break; }
                case 2: { float saw = d.ph * 2 - 1; float buzz = saw + 0.35f * ((d.ph < 0.5f) ? 1 : -1) + n() * 0.15f;   // kazoo
                    x = (d.f1.run(buzz, 420, 0.1f, (float)RATE) * 1.2f + d.f2.run(buzz, 1100, 0.09f, (float)RATE) * 0.9f + d.f3.run(buzz, 2600, 0.15f, (float)RATE) * 0.4f) * d.env * 0.09f; break; }
                case 4: { float saw = d.ph * 2 - 1; d.f1.run(saw, 500 + 2600 * d.env * d.env, 0.5f, (float)RATE); x = d.f1.lo * d.env * 0.26f; break; }   // brass
                case 5: { float sq = (d.ph < 0.5f ? 1.0f : -1.0f) + n() * 0.05f; d.f1.run(sq, 1500, 0.7f, (float)RATE); x = d.f1.lo * d.env * 0.2f; break; }   // clarinet
                case 7: { float pu = d.ph < 0.25f ? 1.0f : -0.33f; x = pu * d.env * 0.13f; break; }   // chip square
                case 8: { d.ph2 += f * 1.007f * dt; d.ph2 -= floorf(d.ph2); float s = (d.ph * 2 - 1) + (d.ph2 * 2 - 1) + (d.ph < 0.5f ? 0.5f : -0.5f);   // accordion
                    x = d.f1.run(s, 1400, 0.3f, (float)RATE) * d.env * 0.16f * (1 + 0.2f * sinf(d.t * 2 * PI * 6)); break; }
                case 9: { x = sinf(2 * PI * d.ph) * d.env * 0.24f; break; }   // theremin
                default: break;
                }
                l += x * 0.9f; rr += x; vl += x * 0.5f; vr += x * 0.5f;
            } }
        choirSample(l, rr, vl, vr);
        float wet = ST(style).verb; float el = verb(0, vl + l * 0.15f), er = verb(1, vr + rr * 0.15f);
        L = l + el * wet * 1.4f; R = rr + er * wet * 1.4f;
    }
};
