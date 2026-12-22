#pragma once
#include "game.h"
#include <xmmintrin.h>
static void noDenormals() { _mm_setcsr(_mm_getcsr() | 0x8040); }  // an echo fading to nothing would otherwise crawl through denormal floats
// A toy band, synthesized live: glockenspiel, toy piano, kazoo, tuba, toy snare. Nothing is sampled.
static const int SR = 44100;
enum { W_SINE, W_TRI, W_SAW, W_NOISE, W_BELL, W_PIANO, W_KAZOO, W_TUBA, W_RASP, W_SQ };
struct Vo { int w; float f0, f1, dur, vol, pan, delay, curve; float t = 0, ph = 0, ph2 = 0, lp = 0, bp = 0; uint32_t ns = 0x1357; bool mus = false; };
static CRITICAL_SECTION g_acs; static std::vector<Vo> g_pend, a_vo; static bool g_audioOk = false, g_csOk = false;
static volatile float g_volSfx = 0.8f, g_volMus = 0.5f;
static float g_pan = 0;
// wave, start Hz, end Hz, seconds, volume, delay, decay curve (higher = snappier)
static void vo(int w, float f0, float f1, float dur, float vol, float delay = 0, float curve = 3) {
    Vo v = {w, f0, f1, dur, vol, g_pan, delay, curve}; v.ns = 0x1357 + (uint32_t)(f0 * 131 + delay * 9999) * 2 + 1; g_pend.push_back(v);
}
static float hz(float n) { return 440 * powf(2, (n - 69) / 12); }

static void sfxVoices(int id, float p) {
    switch (id) {
    // the pop: a tiny skin snap plus a blip whose pitch climbs with the layer. Kept under 80 ms, it plays thousands of times.
    case SFX_POP: vo(W_NOISE, 5200, 1200, 0.045f, 0.30f, 0, 4); vo(W_SINE, 420 * p, 900 * p, 0.055f, 0.34f, 0, 2); break;
    case SFX_TINK: vo(W_BELL, 2900, 2900, 0.11f, 0.26f, 0, 5); vo(W_NOISE, 9000, 9000, 0.014f, 0.2f); break;
    case SFX_PINATA: vo(W_NOISE, 1800, 500, 0.12f, 0.42f); vo(W_TRI, 190, 90, 0.10f, 0.40f); for (int i = 0; i < 4; i++) vo(W_NOISE, 6500 - i * 800.f, 4000, 0.03f, 0.12f, 0.04f + i * 0.028f); break;
    case SFX_WHOOPEE: vo(W_RASP, 128, 58, 0.62f, 0.55f, 0, 1.2f); vo(W_NOISE, 900, 300, 0.5f, 0.12f, 0, 1.5f); break;
    case SFX_CASTLE: vo(W_NOISE, 2400, 250, 0.9f, 0.42f, 0, 1.6f); vo(W_RASP, 96, 40, 0.9f, 0.40f, 0.05f, 1.2f); vo(W_SINE, 120, 38, 0.5f, 0.6f); break;
    case SFX_SCREAM: vo(W_KAZOO, 700, 1650, 0.75f, 0.26f, 0, 0.8f); break;
    case SFX_HONK: vo(W_KAZOO, 330 * p, 300 * p, 0.17f, 0.50f, 0, 0.7f); vo(W_KAZOO, 247 * p, 220 * p, 0.34f, 0.55f, 0.19f, 0.8f); break;
    case SFX_VANISH: for (int i = 0; i < 6; i++) vo(W_BELL, hz(90 - i * 3.f), hz(90 - i * 3.f), 0.25f, 0.13f, i * 0.05f); break;
    case SFX_INHALE: vo(W_NOISE, 300, 3800, 0.5f, 0.36f, 0, -1); vo(W_SINE, 90, 260, 0.5f, 0.35f, 0, -1); break;
    case SFX_SKIN: vo(W_SAW, 110, 440, 0.35f, 0.18f, 0, 1); vo(W_BELL, 660, 660, 0.7f, 0.25f, 0.25f); vo(W_BELL, 990, 990, 0.7f, 0.2f, 0.32f); break;
    case SFX_BOSSDIE: vo(W_SINE, 160, 30, 1.2f, 0.85f, 0, 2); vo(W_NOISE, 3500, 200, 1.4f, 0.5f, 0, 2); vo(W_RASP, 150, 34, 1.5f, 0.4f, 0.15f, 1); for (int i = 0; i < 8; i++) vo(W_BELL, hz(72 + i * 3.f), hz(72 + i * 3.f), 0.5f, 0.16f, 0.5f + i * 0.07f); break;
    case SFX_LEAK: vo(W_NOISE, 700, 180, 0.22f, 0.50f, 0, 2); vo(W_SINE, 110, 260, 0.10f, 0.55f, 0, 0.6f); vo(W_SINE, 230, 70, 0.22f, 0.60f, 0.12f, 2); break;  // a gulp: up, then down
    case SFX_LOSE: { static const float n[] = {67, 65, 63, 60}; for (int i = 0; i < 4; i++) vo(W_KAZOO, hz(n[i]), hz(n[i] - (i == 3 ? 3.f : 0.3f)), i == 3 ? 1.2f : 0.32f, 0.42f, i * 0.34f, 0.8f); } break;
    case SFX_WIN: { static const float n[] = {67, 67, 67, 72, 76, 79, 76, 79, 84}, d[] = {0, 0.11f, 0.22f, 0.33f, 0.48f, 0.63f, 0.80f, 0.92f, 1.04f}; for (int i = 0; i < 9; i++) { vo(W_PIANO, hz(n[i]), hz(n[i]), 0.6f, 0.30f, d[i]); vo(W_BELL, hz(n[i] + 12), hz(n[i] + 12), 0.8f, 0.14f, d[i]); } vo(W_KAZOO, hz(72), hz(72), 0.9f, 0.18f, 1.04f, 0.7f); vo(W_KAZOO, hz(76), hz(76), 0.9f, 0.16f, 1.04f, 0.7f); } break;
    // shots sit low in the mix, each toy in its own band
    case SFX_DART: vo(W_NOISE, 3200 * p, 1500 * p, 0.04f, 0.13f); vo(W_TRI, 520 * p, 260 * p, 0.05f, 0.13f); break;
    case SFX_SPRING: for (int i = 0; i < 4; i++) vo(W_TRI, 260 + i * 90.f, 380 + i * 90.f, 0.05f, 0.15f, i * 0.028f); break;
    case SFX_YOYO: vo(W_TRI, 300, 620, 0.18f, 0.18f, 0, 0.8f); vo(W_TRI, 620, 300, 0.2f, 0.14f, 0.2f, 0.8f); break;
    case SFX_CANNON: vo(W_TRI, 360, 150, 0.09f, 0.42f); vo(W_NOISE, 2000, 600, 0.06f, 0.24f); break;
    case SFX_BOOM: vo(W_NOISE, 1700 * p, 130, 0.24f, 0.34f); vo(W_SINE, 130 * p, 42, 0.22f, 0.45f); break;
    case SFX_SNOW: vo(W_NOISE, 8000, 5200, 0.16f, 0.07f, 0, 1); vo(W_BELL, 2093, 2093, 0.2f, 0.05f); vo(W_BELL, 2637, 2637, 0.2f, 0.04f, 0.05f); break;
    case SFX_GLUE: vo(W_SINE, 480, 130, 0.11f, 0.26f, 0, 1); vo(W_NOISE, 700, 300, 0.10f, 0.16f); break;
    case SFX_PEA: vo(W_NOISE, 2600 * p, 500 * p, 0.07f, 0.24f); vo(W_TRI, 880 * p, 180 * p, 0.07f, 0.20f); break;
    case SFX_QUACK: vo(W_KAZOO, 520, 380, 0.075f, 0.15f, 0, 1); break;
    case SFX_PLANE: vo(W_NOISE, 4200, 7000, 0.08f, 0.18f, 0, 1); break;
    case SFX_MAGIC: vo(W_BELL, 1175, 1568, 0.16f, 0.17f); break;
    case SFX_ZAP: vo(W_SAW, 1900, 240, 0.09f, 0.14f); vo(W_NOISE, 7000, 3000, 0.08f, 0.13f); break;
    case SFX_FIRE: vo(W_NOISE, 500, 1500, 0.20f, 0.46f, 0, 1.2f); break;
    case SFX_BRICK: for (int i = 0; i < 3; i++) vo(W_PIANO, 1500 + i * 370.f, 1500 + i * 370.f, 0.05f, 0.11f, i * 0.035f); break;
    case SFX_LASER: vo(W_SQ, 1500, 500, 0.06f, 0.11f); break;
    case SFX_STOMP: vo(W_SINE, 95, 30, 0.35f, 0.75f); vo(W_NOISE, 500, 90, 0.25f, 0.35f); break;
    case SFX_SLING: vo(W_NOISE, 3800, 1800, 0.015f, 0.2f); vo(W_TRI, 420, 1000, 0.05f, 0.18f, 0, 1); break;
    case SFX_TANTRUM: vo(W_KAZOO, 520, 880, 0.35f, 0.42f, 0, 0.5f); vo(W_KAZOO, 880, 430, 0.8f, 0.42f, 0.33f, 0.8f); vo(W_SINE, 90, 32, 0.6f, 0.7f, 0.1f); break;
    case SFX_SUGAR: for (int i = 0; i < 10; i++) vo(W_PIANO, hz(72 + i * 2.f), hz(72 + i * 2.f), 0.15f, 0.2f, i * 0.04f); break;
    case SFX_LEVEL: { static const float n[] = {72, 76, 79, 84}; for (int i = 0; i < 4; i++) vo(W_BELL, hz(n[i]), hz(n[i]), 0.4f, 0.2f, i * 0.07f); } break;
    case SFX_PLACE: vo(W_TRI, 330, 160, 0.08f, 0.36f); vo(W_NOISE, 1200, 500, 0.05f, 0.18f); vo(W_PIANO, 784, 784, 0.18f, 0.16f, 0.04f); break;
    case SFX_UPGRADE: vo(W_PIANO, 587 * p, 587 * p, 0.18f, 0.24f); vo(W_PIANO, 880 * p, 880 * p, 0.3f, 0.26f, 0.08f); break;
    case SFX_SELL: vo(W_BELL, 1760, 1760, 0.2f, 0.17f); vo(W_BELL, 2349, 2349, 0.3f, 0.17f, 0.07f); break;
    case SFX_CLICK: vo(W_PIANO, 1047, 1047, 0.06f, 0.17f); break;
    case SFX_NO: vo(W_KAZOO, 175, 165, 0.09f, 0.26f, 0, 1); vo(W_KAZOO, 147, 139, 0.14f, 0.26f, 0.10f, 1); break;
    case SFX_START: { static const float n[] = {67, 72, 76}; for (int i = 0; i < 3; i++) vo(W_KAZOO, hz(n[i]), hz(n[i]), i == 2 ? 0.28f : 0.10f, 0.26f, i * 0.11f, 0.8f); } break;
    case SFX_ROUND: { static const float n[] = {79, 76, 84}; for (int i = 0; i < 3; i++) vo(W_PIANO, hz(n[i]), hz(n[i]), 0.35f, 0.22f, i * 0.09f); } break;
    }
}
static double g_lastSfx[SFX_COUNT];
static double nowSec() { static LARGE_INTEGER f = {}; if (!f.QuadPart) QueryPerformanceFrequency(&f); LARGE_INTEGER c; QueryPerformanceCounter(&c); return (double)c.QuadPart / f.QuadPart; }
static void sfxPlay(int id, float x, float pitch) {
    if (!g_audioOk) return; double n = nowSec();
    float gap = id == SFX_POP ? 0.028f : id == SFX_TINK ? 0.09f : id == SFX_LASER || id == SFX_DART ? 0.055f : id >= SFX_DART && id <= SFX_SLING ? 0.045f : id == SFX_LEAK ? 0.12f : id == SFX_PINATA ? 0.05f : 0.08f;
    if (n - g_lastSfx[id] < gap) return; g_lastSfx[id] = n;
    EnterCriticalSection(&g_acs); g_pan = tclamp((x - 500) / 900, -0.6f, 0.6f); if (g_pend.size() < 90) sfxVoices(id, pitch); LeaveCriticalSection(&g_acs);
}

// ---------------------------------------------------------------- tunes. One token per eighth note: a note, '-' to hold it, '.' for a rest
struct Tune { const char* chords; const char* mel; int bar; };
static const Tune TUNES[] = {
    {"C G F G C Am G C F C G C F C G C",
     "G5 . E5 . G5 . C6 . B5 . A5 . G5 - - . A5 . F5 . A5 . D6 . C6 . B5 . G5 - - . E6 . C6 . G5 . E5 . A5 . B5 . C6 - - . D6 . C6 . B5 . D6 . C6 - - - . . . . "
     "F5 A5 C6 A5 F5 . A5 . E5 G5 C6 G5 E5 . G5 . D5 G5 B5 G5 D5 . G5 . C6 . B5 . C6 - - . A5 C6 F6 C6 A5 . C6 . G5 C6 E6 C6 G5 . E5 . F5 . A5 . B5 . D6 . C6 . G5 . C6 - - .", 8},
    {"Dm Dm C C Bb Bb A A Dm F C Gm Bb A Dm Dm",
     "D5 . F5 . A5 . F5 . G5 F5 D5 . F5 - - . C5 . E5 . G5 . E5 . F5 E5 C5 . E5 - - . D5 . F5 . A#5 . A5 . G5 . F5 . D5 - - . C#5 . E5 . A5 . G5 . E5 - - . A5 . . . "
     "D6 . A5 . F5 . A5 . C6 . A5 . F5 - - . G5 . E5 . C5 . E5 . G5 . A#5 . D6 - - . D6 C6 A#5 . F5 . A#5 . A5 . G5 . E5 . C#5 . D5 . F5 . A5 . D6 . D6 - - - . . . .", 8},
    {"F Dm Gm C F Dm Gm C Bb F Gm C F Dm C F",
     "A5 - . C6 - . A5 . F5 - - - . D5 F5 . G5 - . A#5 - . G5 . E5 - - - . . C5 . A5 - . C6 - . F6 . D6 - - - . C6 A5 . A#5 - . G5 - . D5 . C5 - - - . . . . "
     "D6 - . A#5 - . F5 . C6 - . A5 - . F5 . G5 A5 A#5 . D6 . A#5 . C6 - - - . . C6 . A5 - . F5 - . C5 . D5 F5 A5 . D6 - - . E5 G5 A#5 . C6 . E5 . F5 - - - . . . .", 8},
    {"Am Am F E Am Am Dm E F G Am Am Dm Am E E",
     "A4 . A4 C5 . A4 E5 . D#5 . D5 . C5 B4 A4 . F4 . A4 C5 . F5 E5 . E5 . D5 . B4 . G#4 . A5 . A5 G5 . E5 C5 . D5 . D#5 . E5 - - . F5 . D5 . A4 . D5 . E5 F5 E5 D5 B4 - - . "
     "C6 . A5 . F5 . A5 . B5 . G5 . D5 . G5 . A5 B5 C6 . E6 - - . D#6 . E6 . A5 - - . F5 . A5 . D6 . A5 . E5 . A5 . C6 . A5 . B5 . G#5 . E5 . D5 . E5 - - - G#4 . B4 .", 8},
    {"G G C D G Em Am D C G Am D G Em D G",
     "D5 - B5 - A5 - G5 - - - D5 - E5 - C6 - B5 - A5 - - - - - B5 - D6 - B5 - G5 - - - E5 - C6 - B5 - A5 - D5 - - - - - "
     "E6 - - D6 C6 - D6 - - B5 G5 - C6 - B5 - A5 - F#5 - - - D5 - D5 - B5 - A5 - G5 - E5 - G5 - A5 - F#5 - A5 - G5 - - - - -", 6},
};
struct Song { std::vector<int> mel, hold; std::vector<int> root; std::vector<bool> minor; int bar = 8; float bpm = 120; int key = 0, lead = 0, tune = -1; };
static Song a_song; static volatile int g_wantTune = 4, g_wantKey = 0, g_wantLead = 1; static volatile float g_wantBpm = 150; static volatile bool g_busy = false, g_songDirty = true;
static int noteNum(const char* s) { static const int b[] = {9, 11, 0, 2, 4, 5, 7}; int n = b[s[0] - 'A']; s++; if (*s == '#') { n++; s++; } else if (*s == 'b') { n--; s++; } return n + 12 * (*s >= '0' && *s <= '9' ? *s - '0' + 1 : 0); }
static void songLoad(Song& g, int tune, float bpm, int key, int lead) {
    g = Song(); g.tune = tune; g.bpm = bpm; g.key = key; g.lead = lead; g.bar = TUNES[tune].bar; char buf[8];
    for (const char* p = TUNES[tune].mel; *p;) { while (*p == ' ') p++; if (!*p) break; int n = 0; while (*p && *p != ' ' && n < 7) buf[n++] = *p++; buf[n] = 0; if (buf[0] == '-') { g.mel.push_back(-1); int k = (int)g.mel.size() - 2; while (k > 0 && g.mel[k] < 0) k--; if (k >= 0) g.hold[k]++; g.hold.push_back(0); } else { g.mel.push_back(buf[0] == '.' ? -1 : noteNum(buf)); g.hold.push_back(1); } }
    for (const char* p = TUNES[tune].chords; *p;) { while (*p == ' ') p++; if (!*p) break; int n = 0; while (*p && *p != ' ' && n < 7) buf[n++] = *p++; buf[n] = 0; g.minor.push_back(strchr(buf, 'm') != 0); if (char* m = strchr(buf, 'm')) *m = 0; g.root.push_back(noteNum(buf) % 12); }
}
static void music(int tune, float bpm, int key, int lead) { if (g_wantTune == tune && g_wantBpm == bpm && g_wantKey == key) return; g_wantTune = tune; g_wantBpm = bpm; g_wantKey = key; g_wantLead = lead; g_songDirty = true; }
static double a_beat = 0; static int a_step = 0; static float a_full = 0;
static void mv(int w, float n, float dur, float vol, float pan, float curve = 3) { Vo v = {w, hz(n), hz(n), dur, vol, pan, 0, curve}; v.mus = true; v.ns = 77 + (uint32_t)(n * 991) * 2 + 1; a_vo.push_back(v); }
static void songStep() {
    Song& s = a_song; int i = a_step % (int)s.mel.size(), pass = a_step / (int)s.mel.size(), bar = i / s.bar % (int)s.root.size(), st = i % s.bar; float e = 60 / s.bpm / 2;
    bool full = g_busy || s.tune == 4; a_step++;
    if (s.mel[i] >= 0) {
        float n = (float)s.mel[i] + s.key, d = e * s.hold[i]; int L = (s.lead + pass) % 3;  // the lead changes hands every time round
        if (!full) mv(W_BELL, n + 12, tmax(0.5f, d * 1.5f), 0.10f, 0.15f);
        else if (L == 0) { mv(W_BELL, n + 12, tmax(0.5f, d * 1.6f), 0.15f, 0.15f); mv(W_PIANO, n, 0.3f, 0.10f, -0.1f); }
        else if (L == 1) mv(W_PIANO, n, tmax(0.4f, d * 1.5f), 0.24f, 0.1f);
        else mv(W_KAZOO, n - 12, d * 0.92f, 0.17f, 0.12f, 0.5f);
    }
    float r = (float)(s.root[bar] + s.key); while (r < 0) r += 12; while (r >= 12) r -= 12; float third = s.minor[bar] ? 3.f : 4.f;
    bool on = s.bar == 6 ? st == 0 : st % 4 == 0, off = s.bar == 6 ? (st == 2 || st == 4) : st % 4 == 2;
    if (on) mv(W_TUBA, 36 + r + (st == 4 ? 7 - (r > 5 ? 12 : 0) : 0), e * 1.5f, full ? 0.30f : 0.14f, -0.1f, 1);
    if (off) for (int k = 0; k < 3; k++) mv(W_PIANO, 60 + fmodf(r + (k == 0 ? 0 : k == 1 ? third : 7), 12), 0.16f, full ? 0.075f : 0.045f, -0.35f + k * 0.1f, 4);
    if (full && s.tune != 4) {
        if (st == 0 || (s.tune == 3 && st == 4) || st == 5) { Vo v = {W_SINE, 120, 45, 0.13f, 0.34f, 0, 0, 3}; v.mus = true; a_vo.push_back(v); }
        if (st % 4 == 2 || (bar % 4 == 3 && st >= 5)) { Vo v = {W_NOISE, 4200, 2600, 0.08f, 0.13f, 0.1f, 0, 3}; v.mus = true; v.ns = 9 + a_step * 2; a_vo.push_back(v); }
        if (st % 2 == 1 || s.tune == 3) { Vo v = {W_NOISE, 11000, 11000, 0.025f, 0.05f, 0.3f, 0, 3}; v.mus = true; v.ns = 5 + a_step * 2; a_vo.push_back(v); }
    }
}
static float voSample(Vo& v) {
    float k = v.t / v.dur, f = v.f0 == v.f1 ? v.f0 : v.f0 * powf(v.f1 / v.f0, k), s = 0; float inc = f / SR;
    switch (v.w) {
    case W_SINE: v.ph += inc; s = sinf(v.ph * TAU); break;
    case W_TRI: v.ph += inc; s = 4 * fabsf(v.ph - floorf(v.ph) - 0.5f) - 1; break;
    case W_SAW: v.ph += inc; s = 2 * (v.ph - floorf(v.ph)) - 1; v.lp += (s - v.lp) * 0.35f; s = v.lp; break;
    case W_SQ: v.ph += inc; s = v.ph - floorf(v.ph) < 0.4f ? 1.f : -1.f; v.lp += (s - v.lp) * 0.4f; s = v.lp; break;
    case W_NOISE: { v.ns ^= v.ns << 13; v.ns ^= v.ns >> 17; v.ns ^= v.ns << 5; float n = (v.ns & 0xFFFF) / 32768.0f - 1, g = tmin(1.2f, 2 * sinf(PI * tmin(f, 11000.f) / SR)); v.lp += g * v.bp; float hp = n - v.lp - 0.9f * v.bp; v.bp += g * hp; s = (v.lp * 0.4f + v.bp) * 1.1f; } break;
    case W_BELL: v.ph += inc; s = sinf(v.ph * TAU + sinf(v.ph * TAU * 3.51f) * 1.1f * expf(-v.t * 11)) * 0.9f + sinf(v.ph * TAU * 2.756f) * 0.16f * expf(-v.t * 16); break;
    case W_PIANO: v.ph += inc; s = sinf(v.ph * TAU + sinf(v.ph * TAU * 2.0f) * 0.7f * expf(-v.t * 14)) * 0.85f + sinf(v.ph * TAU * 5.4f) * 0.22f * expf(-v.t * 40); break;
    case W_KAZOO: { v.ph += inc * (1 + 0.012f * sinf(v.t * 36)); float x = v.ph - floorf(v.ph), b = x < 0.22f ? 1.f : -0.28f; v.lp += (b - v.lp) * tmin(0.9f, f * 5.5f / SR * 2.5f); v.bp += (v.lp - v.bp) * tmin(0.5f, f * 0.7f / SR * 6); s = (v.lp - v.bp) * 1.15f + sinf(v.ph * TAU) * 0.25f; } break;
    case W_TUBA: v.ph += inc; s = sinf(v.ph * TAU + sinf(v.ph * TAU) * 0.8f) * 0.8f + sinf(v.ph * TAU * 2) * 0.22f; break;
    case W_RASP: { v.ph += inc * (1 + 0.55f * v.bp); if (v.ph >= 1) { v.ph -= 1; v.ns ^= v.ns << 13; v.ns ^= v.ns >> 17; v.ns ^= v.ns << 5; v.bp = (v.ns & 0xFFFF) / 65536.0f - 0.4f; } float x = v.ph < 0.35f ? sinf(v.ph / 0.35f * PI) : -0.15f; v.lp += (x - v.lp) * 0.16f; s = v.lp * 1.6f; } break;
    }
    if (v.ph > 4096) v.ph -= 4096;
    float env = v.curve >= 0 ? expf(-v.curve * k * 1.4f) : k; env *= tmin(1.f, v.t * 700) * tmin(1.f, (1 - k) * v.dur * 300);
    return s * env * v.vol;
}
// a small room, so the dry toys don't sound glued to the speaker
static float a_rv[4][2400]; static int a_ri[4]; static const int RL[4] = {1327, 1733, 2011, 2351};
static void audioRender(float* L, float* Rr, int n, bool withMusic = true) {
    if (g_csOk) EnterCriticalSection(&g_acs);
    a_vo.insert(a_vo.end(), g_pend.begin(), g_pend.end()); g_pend.clear();
    if (g_csOk) LeaveCriticalSection(&g_acs);
    if (g_songDirty) { g_songDirty = false; songLoad(a_song, g_wantTune, g_wantBpm, g_wantKey, g_wantLead); a_step = 0; a_beat = 0; }
    double stepLen = SR * 60.0 / a_song.bpm / 2;
    for (int i = 0; i < n; i++) {
        if (withMusic) { a_beat -= 1; if (a_beat <= 0) { a_beat += stepLen; songStep(); } }
        float l = 0, r = 0;
        for (auto& v : a_vo) {
            if (v.delay > 0) { v.delay -= 1.0f / SR; continue; } if (v.t >= v.dur) continue;
            float s = voSample(v) * (v.mus ? g_volMus * 1.5f : g_volSfx); v.t += 1.0f / SR; l += s * (1 - v.pan) * 0.8f; r += s * (1 + v.pan) * 0.8f;
        }
        float in = (l + r) * 0.09f, o[4];
        for (int k = 0; k < 4; k++) { o[k] = a_rv[k][a_ri[k]]; a_rv[k][a_ri[k]] = in + o[k] * 0.62f; if (++a_ri[k] >= RL[k]) a_ri[k] = 0; }
        l += o[0] + o[2] * 0.8f; r += o[1] + o[3] * 0.8f;
        L[i] = l / (1 + fabsf(l) * 0.55f); Rr[i] = r / (1 + fabsf(r) * 0.55f);
        if ((i & 255) == 0) a_vo.erase(std::remove_if(a_vo.begin(), a_vo.end(), [](const Vo& v) { return v.delay <= 0 && v.t >= v.dur; }), a_vo.end());
    }
}
static HWAVEOUT g_wo; static const int ABUF = 1024, NBUF = 4; static WAVEHDR g_hdr[NBUF]; static int16_t g_ab[NBUF][ABUF * 2]; static HANDLE g_aev;
static void fillBuf(int b) {
    static float l[ABUF], r[ABUF]; audioRender(l, r, ABUF);
    for (int i = 0; i < ABUF; i++) { g_ab[b][i * 2] = (int16_t)(tclamp(l[i], -1.f, 1.f) * 30000); g_ab[b][i * 2 + 1] = (int16_t)(tclamp(r[i], -1.f, 1.f) * 30000); }
    waveOutWrite(g_wo, &g_hdr[b], sizeof(WAVEHDR));
}
static volatile bool g_audioQuit = false; static HANDLE g_athr = 0;
static void audioStop() { if (!g_audioOk) return; g_audioQuit = true; WaitForSingleObject(g_athr, 1000); waveOutReset(g_wo); g_audioOk = false; }
static DWORD WINAPI audioThread(LPVOID) { noDenormals(); for (int b = 0; b < NBUF; b++) fillBuf(b); while (!g_audioQuit) { WaitForSingleObject(g_aev, 100); for (int b = 0; b < NBUF; b++) if (g_hdr[b].dwFlags & WHDR_DONE) fillBuf(b); } return 0; }
static void audioInit() {
    InitializeCriticalSection(&g_acs); g_csOk = true; g_sfx = sfxPlay;
    WAVEFORMATEX wf = {}; wf.wFormatTag = WAVE_FORMAT_PCM; wf.nChannels = 2; wf.nSamplesPerSec = SR; wf.wBitsPerSample = 16; wf.nBlockAlign = 4; wf.nAvgBytesPerSec = SR * 4;
    g_aev = CreateEventA(0, FALSE, FALSE, 0); if (waveOutOpen(&g_wo, WAVE_MAPPER, &wf, (DWORD_PTR)g_aev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) return;
    for (int b = 0; b < NBUF; b++) { g_hdr[b] = {}; g_hdr[b].lpData = (LPSTR)g_ab[b]; g_hdr[b].dwBufferLength = ABUF * 4; waveOutPrepareHeader(g_wo, &g_hdr[b], sizeof(WAVEHDR)); }
    g_audioOk = true; g_athr = CreateThread(0, 0, audioThread, 0, 0, 0);
}
