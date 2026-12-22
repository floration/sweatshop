// demo.h - a small song with every kind of circle in it, which the self test plays and edits. The program itself opens blank.
#pragma once
#include "model.h"

static Node& put(Circle& c, int pat, int step, int vel, int note = 60, float len = 1) {
    Node& n = c.p[pat].s[step]; if (!n.on) { n = emptyNode(); n.on = 1; n.n = 0; n.vel = (u8)vel; n.len = len; } if (n.n < NOTES) n.note[n.n++] = (u8)note; return n;
}
static void setFx(Fx& f, int type, int a = -1, int b = -1, int c = -1) { memset(&f, 0, sizeof f); f.type = (u8)type; int v[3] = { a, b, c }; for (int i = 0; i < 3; i++) f.p[i] = (u8)(v[i] < 0 ? FXD[type].def[i] : v[i]); }

static void demoProject(Project& P) {
    blankProject(P); P.bpm = 112; P.swing = 0.12f;
    auto add = [&](const char* n, float x, float y, float vol) { P.c.push_back(newCircle(P, findPre(n), x, y)); P.c.back().vol = vol; };
    add("KICK", -375, 215, 0.80f); add("CLAP", -125, 215, 0.60f); add("HAT", 125, 215, 0.50f); add("RIM", 375, 215, 0.45f);
    add("SUB BASS", -370, -95, 0.72f); add("POLY SAW", 0, -95, 0.55f); add("KALIMBA", 370, -95, 0.62f);
    Circle &kick = P.c[0], &clap = P.c[1], &hat = P.c[2], &rim = P.c[3], &bass = P.c[4], &saw = P.c[5], &kal = P.c[6];

    for (int i = 0; i < 4; i++) { put(kick, 0, i * 4, 90); put(kick, 1, i * 4, 90); } put(kick, 1, 14, 55); put(kick, 1, 7, 45);
    put(clap, 0, 4, 80); put(clap, 0, 12, 80); setFx(clap.fx[0], FX_REVERB, 90, 120, 60); Node& e = put(clap, 1, 15, 45); setFx(e.fx[0], FX_DELAY, 180, 120, 120); put(clap, 1, 4, 80); put(clap, 1, 12, 80);
    for (int i = 0; i < 16; i++) { Node& n = put(hat, 0, i, i % 4 == 2 ? 85 : i % 2 ? 35 : 55); n.chance = i % 2 ? 60 : 100; n.pan = i % 2 ? 30 : -20; } hat.p[0].s[14].rep = 3; for (int i = 2; i < 16; i += 4) put(hat, 1, i, 75);
    rim.p[0].div = 12; rim.p[0].turn = 11; rim.unlocked = 1; for (int i : { 0, 3, 5, 8, 10 }) put(rim, 0, i, i % 3 ? 55 : 75).pan = (i8)(i * 12 - 60); setFx(rim.fx[0], FX_DELAY, 140, 100, 70);

    static const int ROOT[4] = { 33, 41, 36, 43 }, TRI[4][3] = { { 57, 60, 64 }, { 57, 60, 65 }, { 60, 64, 67 }, { 59, 62, 67 } };
    for (Circle* c : { &bass, &saw }) for (int i = 0; i < 2; i++) { bool fine = (c == &saw) == (i == 1); c->p[i].div = fine ? 32 : 4; c->p[i].turn = fine ? 7 : 4; }      // 32 eighths, or 4 whole bars
    for (int b = 0; b < 4; b++) {
        put(bass, 0, b * 8, 85, ROOT[b], 2); put(bass, 0, b * 8 + 3, 75, ROOT[b], 1); put(bass, 0, b * 8 + 6, 80, ROOT[b], 1); put(bass, 1, b, 80, ROOT[b], 1);
        for (int k = 0; k < 3; k++) { put(saw, 0, b, 70, TRI[b][k], 1); for (int s : { 1, 4, 7 }) put(saw, 1, b * 8 + s, 78, TRI[b][k], 1); }
    }
    bass.glide = 0.2f; setFx(saw.fx[0], FX_PUMP, 90, 150, 110); setFx(saw.fx[1], FX_CHORUS); setFx(saw.fx[2], FX_REVERB, 180, 90, 80);
    kal.p[0].div = 12; kal.p[0].turn = 11; kal.unlocked = 1; static const int AR[12] = { 69, 76, 81, 72, 76, 84, 69, 79, 81, 74, 76, 88 }; for (int i = 0; i < 12; i++) if (i != 4 && i != 9) put(kal, 0, i, i % 3 ? 55 : 78, AR[i], 1).chance = i % 3 ? 75 : 100;
    setFx(kal.fx[0], FX_DELAY, 115, 130, 90); setFx(kal.fx[1], FX_REVERB, 200, 80, 90);

    P.seq.clear(); static const struct { const char* n; int p[7]; } Q[4] = { { "Intro", { -1, -1, 1, -1, 1, 0, 0 } }, { "Groove", { 0, 0, 0, -1, 0, 0, -1 } }, { "Lift", { 1, 1, 0, 0, 0, 1, 0 } }, { "Break", { -1, -1, -1, 0, 1, 0, 0 } } };
    for (auto& q : Q) { Seq s = newSeq(q.n, 4); for (int i = 0; i < 7; i++) s.pat[i] = (i8)q.p[i]; P.seq.push_back(s); }
    static const int T[6][2] = { { 0, 1 }, { 1, 2 }, { 2, 2 }, { 3, 1 }, { 2, 2 }, { 0, 1 } }; for (auto& t : T) { Block b = { (u8)t[0], (u8)t[1] }; P.track.push_back(b); }
}
