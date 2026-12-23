#pragma once
#include "game.h"
#include <xmmintrin.h>
static void noDenormals() { _mm_setcsr(_mm_getcsr() | 0x8040); }  // an echo fading to nothing would otherwise crawl through denormal floats
// Music for a crypt, synthesized live: pipe organ, a choir, low strings, lute, horns, a tolling bell and war drums, in a stone hall. Nothing is sampled.
static const int SR = 44100;
enum { W_SINE, W_TRI, W_SAW, W_NOISE, W_BELL, W_MARIMBA, W_BRASS, W_BASS, W_RASP, W_SQ, W_FLUTE, W_CONGA, W_ORGAN, W_CHOIR, W_STRING, W_LUTE, W_TOLL };
struct Vo { int w; float f0, f1, dur, vol, pan, delay, curve; float t = 0, ph = 0, ph2 = 0, lp = 0, bp = 0; uint32_t ns = 0x1357; bool mus = false; float st[6] = {}; };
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
    // a flowerpot: a hollow knock, then the shards
    case SFX_CLAY: vo(W_MARIMBA, 310, 250, 0.09f, 0.46f); vo(W_NOISE, 2600, 900, 0.10f, 0.40f); for (int i = 0; i < 4; i++) vo(W_BELL, 1500 + (i * 577 % 900), 1400, 0.05f, 0.09f, 0.03f + i * 0.026f, 5); break;
    // a church window: one bright crack, then splinters falling. And a coffin lid: a dull thump, two nails pulled, wood giving way
    case SFX_GLASS: vo(W_NOISE, 8200, 3600, 0.07f, 0.30f, 0, 4); for (int i = 0; i < 6; i++) vo(W_BELL, 2300 + (i * 811 % 1900), 2200 + (i * 811 % 1900), 0.09f, 0.10f, 0.012f + i * 0.03f, 5); break;
    case SFX_COFFIN: vo(W_CONGA, 120, 62, 0.2f, 0.5f, 0, 2); vo(W_NOISE, 900, 260, 0.14f, 0.36f, 0, 2); for (int i = 0; i < 2; i++) vo(W_RASP, 260 + i * 90.f, 180, 0.07f, 0.2f, 0.05f + i * 0.08f, 2); break;
    // blimps: an engine for the small one, a groan and a long tear for the big ones, a jet for the fast one
    case SFX_MINNOW: vo(W_SAW, 74, 58, 0.6f, 0.34f, 0, 1.2f); vo(W_RASP, 96, 62, 0.55f, 0.34f, 0, 1.2f); vo(W_NOISE, 1500, 260, 0.45f, 0.34f, 0, 2); break;
    case SFX_WHALE: vo(W_NOISE, 2600, 220, 0.9f, 0.42f, 0, 1.6f); vo(W_BRASS, 98, 55, 0.9f, 0.42f, 0.03f, 1); vo(W_SINE, 120, 36, 0.5f, 0.62f); break;
    case SFX_SCREAM: vo(W_NOISE, 1200, 6800, 0.45f, 0.36f, 0, -1); vo(W_NOISE, 6800, 900, 0.5f, 0.36f, 0.44f, 1.5f); vo(W_SAW, 320, 1250, 0.45f, 0.13f, 0, -1); break;
    case SFX_HORN: for (int i = 0; i < 2; i++) { vo(W_BRASS, 98 * p, 98 * p, 0.42f, 0.44f, i * 0.5f, 0.4f); vo(W_BRASS, 147 * p, 146 * p, 0.42f, 0.32f, i * 0.5f, 0.4f); } break;
    case SFX_VANISH: vo(W_FLUTE, 880, 390, 0.5f, 0.26f, 0, 1); vo(W_FLUTE, 933, 415, 0.5f, 0.2f, 0.04f, 1); vo(W_NOISE, 5000, 900, 0.5f, 0.12f, 0, 1); break;
    case SFX_INHALE: vo(W_NOISE, 300, 3800, 0.5f, 0.36f, 0, -1); vo(W_SINE, 90, 260, 0.5f, 0.35f, 0, -1); break;
    case SFX_SKIN: vo(W_SAW, 110, 440, 0.35f, 0.18f, 0, 1); vo(W_BRASS, hz(57), hz(57), 0.7f, 0.26f, 0.25f, 1); vo(W_BRASS, hz(64), hz(64), 0.7f, 0.24f, 0.25f, 1); break;
    case SFX_BOSSDIE: vo(W_SINE, 160, 30, 1.2f, 0.85f, 0, 2); vo(W_NOISE, 3500, 200, 1.4f, 0.5f, 0, 2); vo(W_BRASS, 130, 40, 1.4f, 0.34f, 0.15f, 1); for (int i = 0; i < 8; i++) vo(W_MARIMBA, hz(60 + i * 3.f), hz(60 + i * 3.f), 0.5f, 0.2f, 0.5f + i * 0.07f); break;
    // a life lost: wood breaking and a low drum
    case SFX_LEAK: vo(W_CONGA, 170, 70, 0.3f, 0.75f, 0, 2); vo(W_NOISE, 1900, 350, 0.12f, 0.36f); vo(W_MARIMBA, 196, 185, 0.12f, 0.3f, 0.05f); break;
    // the organ steps down into the grave and a bell tolls; a win is the same minor walk that ends on a major chord
    case SFX_LOSE: { static const float n[] = {62, 60, 58, 57}; for (int i = 0; i < 4; i++) { float e = i == 3 ? 1.7f : 0.42f; vo(W_ORGAN, hz(n[i]), hz(n[i]), e, 0.26f, i * 0.40f); vo(W_ORGAN, hz(n[i] - 12), hz(n[i] - 12), e, 0.24f, i * 0.40f); vo(W_CHOIR, hz(n[i] + 3 + (i == 3)), hz(n[i] + 3 + (i == 3)), e, 0.20f, i * 0.40f); } vo(W_TOLL, hz(45), hz(45), 3.0f, 0.42f, 1.2f); } break;
    case SFX_WIN: { static const float n[] = {62, 65, 67, 69, 74}; for (int i = 0; i < 5; i++) { float e = i == 4 ? 1.7f : 0.26f; vo(W_BRASS, hz(n[i]), hz(n[i]), e, 0.24f, i * 0.24f, 0.7f); vo(W_ORGAN, hz(n[i] - 12), hz(n[i] - 12), e, 0.16f, i * 0.24f); vo(W_CONGA, 110, 60, 0.3f, 0.34f, i * 0.24f); } static const float c[] = {62, 66, 69, 78}; for (float k : c) vo(W_CHOIR, hz(k), hz(k), 1.9f, 0.14f, 0.96f); vo(W_TOLL, hz(62), hz(62), 2.4f, 0.28f, 0.96f); } break;
    // shots sit low in the mix, each tower in its own band
    case SFX_DART: vo(W_NOISE, 3400 * p, 1700 * p, 0.05f, 0.17f, 0, 2); vo(W_TRI, 520 * p, 260 * p, 0.04f, 0.11f); break;
    case SFX_TACKS: for (int i = 0; i < 4; i++) vo(W_NOISE, 5200 - i * 500.f, 3000, 0.022f, 0.17f, i * 0.02f); vo(W_CONGA, 330, 220, 0.07f, 0.20f); break;
    case SFX_RANG: for (int i = 0; i < 4; i++) vo(W_NOISE, 900 + i * 260.f, 1500 + i * 200.f, 0.07f, 0.24f - i * 0.03f, i * 0.085f, 1); break;
    case SFX_CANNON: vo(W_CONGA, 210, 70, 0.14f, 0.55f); vo(W_NOISE, 1800, 400, 0.08f, 0.28f); break;
    case SFX_BOOM: vo(W_NOISE, 1700 * p, 130, 0.24f, 0.34f); vo(W_SINE, 130 * p, 42, 0.22f, 0.45f); break;
    case SFX_SNOW: vo(W_NOISE, 2600, 5600, 0.24f, 0.11f, 0, 1); vo(W_BELL, 2093, 2093, 0.2f, 0.04f, 0.04f); break;
    case SFX_SAP: vo(W_SINE, 480, 130, 0.11f, 0.26f, 0, 1); vo(W_NOISE, 700, 300, 0.10f, 0.16f); break;
    case SFX_SNIPE: vo(W_NOISE, 4200 * p, 500 * p, 0.09f, 0.32f); vo(W_CONGA, 240 * p, 80 * p, 0.10f, 0.28f); vo(W_NOISE, 1600 * p, 700 * p, 0.22f, 0.07f, 0.07f); break;
    case SFX_BOAT: for (int i = 0; i < 2; i++) { vo(W_CONGA, 190, 85, 0.08f, 0.24f, i * 0.05f); vo(W_NOISE, 1400, 500, 0.05f, 0.14f, i * 0.05f); } break;
    case SFX_PLANE: vo(W_NOISE, 4200, 7000, 0.07f, 0.13f, 0, 1); vo(W_SAW, 118, 104, 0.12f, 0.10f, 0, 1); break;
    case SFX_MAGIC: vo(W_BELL, 1175, 1568, 0.16f, 0.12f); vo(W_FLUTE, 784, 1175, 0.12f, 0.12f, 0, 1); break;
    case SFX_ZAP: vo(W_SAW, 1900, 240, 0.09f, 0.14f); vo(W_NOISE, 7000, 3000, 0.08f, 0.13f); break;
    case SFX_FIRE: vo(W_NOISE, 500, 1500, 0.20f, 0.46f, 0, 1.2f); break;
    case SFX_SPIKES: for (int i = 0; i < 3; i++) vo(W_BELL, 1900 + i * 430.f, 1900 + i * 430.f, 0.05f, 0.08f, i * 0.035f, 5); vo(W_MARIMBA, 420, 380, 0.05f, 0.15f); break;
    case SFX_LASER: vo(W_SQ, 1500, 500, 0.06f, 0.11f); break;
    case SFX_STOMP: vo(W_SINE, 95, 30, 0.35f, 0.75f); vo(W_NOISE, 500, 90, 0.25f, 0.35f); break;
    case SFX_SLING: vo(W_NOISE, 3800, 1800, 0.015f, 0.2f); vo(W_TRI, 420, 1000, 0.05f, 0.18f, 0, 1); break;
    // Dread Horn: a blown horn that rises, over one big drum hit. Blood Oath: a drum roll, then men's voices and low horns on one bare fifth.
    case SFX_CRY: vo(W_BRASS, 196, 294, 0.3f, 0.42f, 0, 0.3f); vo(W_BRASS, 294, 294, 0.75f, 0.42f, 0.28f, 0.9f); vo(W_BRASS, 392, 392, 0.75f, 0.30f, 0.28f, 0.9f); vo(W_CONGA, 130, 40, 0.5f, 0.75f, 0.28f); break;
    case SFX_RALLY: for (int i = 0; i < 7; i++) vo(W_CONGA, 110 + (i & 1) * 40.f, 65, 0.16f, 0.22f + i * 0.05f, i * 0.055f); for (int i = 0; i < 3; i++) { float n = i == 0 ? 50.f : i == 1 ? 57.f : 62.f; vo(W_CHOIR, hz(n), hz(n), 0.9f, 0.26f, 0.38f); vo(W_BRASS, hz(n), hz(n), 0.7f, 0.18f, 0.38f, 0.8f); } break;
    case SFX_LEVEL: { static const float n[] = {62, 65, 69, 74}; for (int i = 0; i < 4; i++) vo(W_LUTE, hz(n[i]), hz(n[i]), 0.9f, 0.34f, i * 0.08f); vo(W_TOLL, hz(74), hz(74), 1.4f, 0.20f, 0.24f); } break;
    case SFX_PLACE: vo(W_CONGA, 220, 110, 0.12f, 0.44f); vo(W_NOISE, 1200, 500, 0.05f, 0.18f); vo(W_MARIMBA, 523, 523, 0.16f, 0.2f, 0.04f); break;
    case SFX_UPGRADE: vo(W_BELL, 1240, 1240, 0.12f, 0.16f, 0, 5); vo(W_NOISE, 2600, 1400, 0.03f, 0.2f); vo(W_LUTE, 294 * p, 294 * p, 0.5f, 0.34f, 0.05f); vo(W_LUTE, 440 * p, 440 * p, 0.6f, 0.34f, 0.12f); break;  // a hammer on iron, then a fifth
    case SFX_SELL: vo(W_BELL, 1760, 1760, 0.2f, 0.17f); vo(W_BELL, 2349, 2349, 0.3f, 0.17f, 0.07f); break;
    case SFX_CLICK: vo(W_MARIMBA, 784, 784, 0.06f, 0.24f); break;
    case SFX_NO: vo(W_MARIMBA, 196, 190, 0.09f, 0.4f); vo(W_MARIMBA, 147, 142, 0.14f, 0.42f, 0.10f); break;
    case SFX_START: vo(W_CONGA, 95, 45, 0.4f, 0.55f); vo(W_CONGA, 95, 45, 0.5f, 0.6f, 0.22f); for (int i = 0; i < 2; i++) vo(W_BRASS, hz(50 + i * 7.f), hz(50 + i * 7.f), 0.8f, 0.30f, 0.22f, 0.8f); break;  // two drums and a war horn
    // the specials: a crackle, a soft whump, a wet blip, two rising notes, a hiss that climbs
    case SFX_SHOCK: for (int i = 0; i < 3; i++) { vo(W_SAW, 2600 - i * 500.f, 300, 0.05f, 0.15f, i * 0.045f); vo(W_NOISE, 8000, 3500, 0.03f, 0.16f, i * 0.045f); } vo(W_SINE, 110, 60, 0.18f, 0.3f); break;
    case SFX_PUFF: vo(W_NOISE, 900, 260, 0.35f, 0.40f, 0, 1.4f); vo(W_SINE, 150, 70, 0.14f, 0.3f); break;
    case SFX_BUBBLE: vo(W_SINE, 620 * p, 1500 * p, 0.07f, 0.26f, 0, 1); vo(W_SINE, 900 * p, 2100 * p, 0.05f, 0.16f, 0.05f, 1); break;
    case SFX_HEAL: vo(W_FLUTE, 659, 659, 0.12f, 0.18f, 0, 1); vo(W_FLUTE, 988, 988, 0.2f, 0.18f, 0.09f, 1); break;
    case SFX_FUSE: vo(W_NOISE, 1500, 7000, 0.45f, 0.30f, 0, 0.4f); vo(W_SAW, 180, 620, 0.4f, 0.10f, 0, 0.4f); break;
    // the modifiers: coins on stone, a wet burst, a growl, links pulling tight, two low voices a half step apart
    case SFX_GOLD: for (int i = 0; i < 4; i++) vo(W_BELL, 2100 + (i * 613 % 900), 2100 + (i * 613 % 900), 0.12f, 0.26f, i * 0.055f, 4); break;
    case SFX_BURST: vo(W_NOISE, 1300, 180, 0.22f, 0.44f, 0, 2); vo(W_SINE, 260, 60, 0.16f, 0.42f, 0, 1.5f); for (int i = 0; i < 3; i++) vo(W_SINE, 380 - i * 70.f, 160, 0.05f, 0.18f, 0.09f + i * 0.05f, 1); break;
    case SFX_RAGE: vo(W_RASP, 92, 150, 0.32f, 0.34f, 0, 0.8f); vo(W_SAW, 61, 98, 0.32f, 0.20f, 0, 0.8f); vo(W_NOISE, 500, 1300, 0.25f, 0.14f, 0, 1); break;
    case SFX_CHAIN: for (int i = 0; i < 5; i++) vo(W_BELL, 640 + (i * 379 % 420), 600 + (i * 379 % 420), 0.07f, 0.28f, i * 0.04f, 4); vo(W_NOISE, 2400, 1100, 0.16f, 0.20f, 0, 1); break;
    case SFX_CURSE: vo(W_CHOIR, hz(50), hz(47), 0.8f, 0.30f); vo(W_CHOIR, hz(51), hz(46), 0.8f, 0.26f); vo(W_SINE, 90, 50, 0.4f, 0.3f); break;
    // the late game: earth closing over something, a shovel and a lid, one long breath in and out, a bell and a choir on a bare fifth
    case SFX_DIVE: vo(W_NOISE, 700 * p, 160 * p, 0.4f, 0.44f, 0, 1.2f); vo(W_SINE, 140 * p, 48 * p, 0.35f, 0.42f, 0, 1.2f); break;
    case SFX_DIG: for (int i = 0; i < 2; i++) { vo(W_NOISE, 3200, 900, 0.12f, 0.34f, i * 0.3f, 2); vo(W_NOISE, 700, 200, 0.2f, 0.4f, 0.1f + i * 0.3f, 2); } vo(W_MARIMBA, 130, 110, 0.3f, 0.5f, 0.62f); vo(W_CONGA, 100, 45, 0.3f, 0.5f, 0.62f); break;
    case SFX_BREATH: vo(W_NOISE, 300, 2200, 0.8f, 0.34f, 0, -1); vo(W_NOISE, 1800, 180, 1.0f, 0.42f, 0.8f, 1); vo(W_CHOIR, hz(38), hz(37), 1.6f, 0.34f, 0.2f); vo(W_CHOIR, hz(44), hz(43), 1.6f, 0.26f, 0.2f); break;
    // rope creaking tight, then a tug
    case SFX_KNOT: for (int i = 0; i < 5; i++) vo(W_NOISE, (420 + i * 90) * p, (260 + i * 60) * p, 0.09f, 0.34f, i * 0.085f, 2.5f); vo(W_SINE, 70 * p, 118 * p, 0.55f, 0.42f, 0, 1); vo(W_CONGA, 120 * p, 52 * p, 0.4f, 0.55f, 0.5f); vo(W_CHOIR, hz(33), hz(32), 1.2f, 0.24f, 0.45f); break;
    case SFX_LEGEND: vo(W_TOLL, hz(50), hz(50), 2.6f, 0.40f); vo(W_CONGA, 90, 40, 0.5f, 0.6f); for (int i = 0; i < 3; i++) { float n = i == 0 ? 50.f : i == 1 ? 57.f : 62.f; vo(W_CHOIR, hz(n), hz(n), 1.6f, 0.22f, 0.15f + i * 0.12f); vo(W_ORGAN, hz(n), hz(n), 1.4f, 0.14f, 0.15f + i * 0.12f); } break;
    // what missions bring: two barks, a sigh of many voices, a rope going out with iron on the end, the biggest upgrade, the thing that should not be, a lock opening, something being eaten
    case SFX_HOUND: for (int i = 0; i < 2; i++) { vo(W_RASP, 250 * p, 105 * p, 0.09f, 0.28f, i * 0.13f, 1.6f); vo(W_NOISE, 1500 * p, 500 * p, 0.07f, 0.20f, i * 0.13f, 2); } break;
    case SFX_SOULS: vo(W_CHOIR, hz(62), hz(69), 0.7f, 0.24f, 0, 1); vo(W_CHOIR, hz(65), hz(74), 0.7f, 0.18f, 0.05f, 1); vo(W_NOISE, 900, 3600, 0.5f, 0.12f, 0, 1); break;
    case SFX_HOOK: vo(W_NOISE, 1400 * p, 4200 * p, 0.16f, 0.20f, 0, 1); for (int i = 0; i < 3; i++) vo(W_BELL, 820 + i * 170.f, 780 + i * 170.f, 0.06f, 0.20f, 0.12f + i * 0.045f, 4); vo(W_CONGA, 180, 90, 0.10f, 0.26f, 0.12f); break;
    case SFX_FIFTH: vo(W_BELL, 620, 620, 0.3f, 0.26f, 0, 4); vo(W_NOISE, 3200, 900, 0.10f, 0.32f); vo(W_CONGA, 105, 42, 0.5f, 0.6f, 0.06f); for (int i = 0; i < 3; i++) { float n = i == 0 ? 50.f : i == 1 ? 57.f : 65.f; vo(W_BRASS, hz(n), hz(n), 1.1f, 0.22f, 0.12f + i * 0.10f, 0.7f); } vo(W_TOLL, hz(62), hz(62), 2.0f, 0.26f, 0.4f); break;
    case SFX_HORROR: vo(W_SINE, 70, 26, 1.9f, 0.80f, 0, 1.4f); vo(W_RASP, 48, 88, 1.5f, 0.42f, 0.1f, 0.5f); vo(W_NOISE, 200, 1600, 1.0f, 0.34f, 0, -1); vo(W_NOISE, 2600, 160, 0.9f, 0.40f, 1.0f, 1.4f); for (int i = 0; i < 4; i++) { float n = 38 + i * 6.f + (i & 1); vo(W_CHOIR, hz(n), hz(n - 1), 1.9f, 0.20f, 0.2f + i * 0.09f); } vo(W_TOLL, hz(38), hz(38), 2.6f, 0.44f, 1.0f); break;
    case SFX_UNLOCK: vo(W_BELL, 1500, 1500, 0.05f, 0.24f, 0, 5); vo(W_CONGA, 260, 150, 0.08f, 0.40f, 0.09f); { static const float n[] = {57, 62, 66, 69, 74}; for (int i = 0; i < 5; i++) vo(W_LUTE, hz(n[i]), hz(n[i]), 1.1f, 0.32f, 0.22f + i * 0.09f); } vo(W_TOLL, hz(74), hz(74), 1.8f, 0.24f, 0.62f); vo(W_CHOIR, hz(62), hz(62), 1.2f, 0.16f, 0.62f); break;
    case SFX_TOLL: for (int i = 0; i < 3; i++) vo(W_NOISE, 1700 - i * 400.f, 260, 0.11f, 0.42f, i * 0.13f, 2); vo(W_SINE, 90, 34, 0.7f, 0.6f, 0, 1.5f); vo(W_MARIMBA, 150, 110, 0.2f, 0.4f, 0.05f); vo(W_CHOIR, hz(41), hz(38), 1.0f, 0.28f, 0.3f); break;
    // the other heroes: a coin flicked, iron turning over in the air, one tick, ash coming down with embers in it, a psalm, a purse
    // dropped on a coffin lid, a blade that falls and stops, a clock whose spring lets go
    // an iron gate let go: chain running, then the ground. A dry creak and a whisper. One stroke of a big bell with its hum. A gulp from under water.
    // Boards giving way. And somebody nodding off
    case SFX_GATE: for (int i = 0; i < 4; i++) vo(W_BELL, (900 + i * 331 % 500) * p, (860 + i * 331 % 500) * p, 0.05f, 0.16f, i * 0.032f, 4); vo(W_CONGA, 130 * p, 48 * p, 0.32f, 0.5f, 0.15f, 2); vo(W_BELL, 330 * p, 318 * p, 0.34f, 0.24f, 0.15f, 3); vo(W_NOISE, 2200 * p, 300 * p, 0.14f, 0.34f, 0.15f, 2); break;
    case SFX_OMEN: vo(W_RASP, 210 * p, 330 * p, 0.34f, 0.15f, 0, 0.8f); vo(W_NOISE, 3200, 5200, 0.30f, 0.10f, 0.10f, 1); vo(W_CHOIR, hz(56), hz(55), 0.5f, 0.12f, 0.05f, 1); break;
    case SFX_BELL: vo(W_TOLL, hz(45) * p, hz(45) * p, 3.4f, 0.46f, 0, 2.2f); vo(W_TOLL, hz(57) * p, hz(57) * p, 2.2f, 0.18f); vo(W_SINE, hz(33) * p, hz(33) * p, 2.4f, 0.34f, 0, 1.6f); vo(W_NOISE, 1800, 500, 0.05f, 0.24f); break;
    case SFX_GULP: vo(W_SINE, 110 * p, 330 * p, 0.09f, 0.42f, 0, 0.8f); vo(W_SINE, 300 * p, 74 * p, 0.17f, 0.46f, 0.08f, 1.2f); vo(W_NOISE, 700 * p, 180 * p, 0.20f, 0.30f, 0.05f, 1.6f); for (int i = 0; i < 2; i++) vo(W_SINE, (420 + i * 130) * p, (820 + i * 150) * p, 0.05f, 0.13f, 0.24f + i * 0.07f, 1); break;
    case SFX_ROT: for (int i = 0; i < 4; i++) { vo(W_RASP, 300 - i * 40.f, 150, 0.07f, 0.22f, i * 0.08f, 2); vo(W_NOISE, 2300 - i * 380.f, 420, 0.09f, 0.32f, 0.03f + i * 0.09f, 2); } vo(W_MARIMBA, 160, 120, 0.2f, 0.4f, 0.32f); vo(W_NOISE, 480, 110, 0.4f, 0.32f, 0.34f, 1.4f); break;
    case SFX_SLEEP: vo(W_CHOIR, hz(64), hz(57), 1.0f, 0.20f, 0, 1); vo(W_CHOIR, hz(60), hz(52), 1.1f, 0.16f, 0.15f, 1); vo(W_FLUTE, 660, 330, 0.9f, 0.12f, 0.05f, 1); break;
    case SFX_COIN: vo(W_BELL, 2637, 2637, 0.09f, 0.16f, 0, 4); vo(W_NOISE, 4200, 2600, 0.02f, 0.14f); break;
    case SFX_AXE: for (int i = 0; i < 3; i++) vo(W_NOISE, 620 + i * 90.f, 1100 + i * 90.f, 0.08f, 0.30f - i * 0.06f, i * 0.09f, 1); vo(W_CONGA, 150, 80, 0.10f, 0.24f); break;
    case SFX_TICK: vo(W_MARIMBA, 1319, 1250, 0.03f, 0.30f, 0, 5); vo(W_BELL, 3100, 3100, 0.03f, 0.10f, 0, 6); vo(W_MARIMBA, 880, 840, 0.04f, 0.24f, 0.16f, 5); break;
    case SFX_ASH: vo(W_NOISE, 2400 * p, 300 * p, 1.1f, 0.34f, 0, 1); for (int i = 0; i < 9; i++) vo(W_NOISE, (1500 + i * 797 % 2600) * p, 900 * p, 0.05f, 0.28f, 0.08f + i * 0.09f, 4); vo(W_CHOIR, hz(45) * p, hz(44) * p, 1.1f, 0.24f, 0.1f); break;
    case SFX_VIGIL: { static const float n[] = {50, 57, 62, 65}; for (int i = 0; i < 4; i++) vo(W_CHOIR, hz(n[i]) * p, hz(n[i]) * p, 1.6f, 0.20f, i * 0.10f); vo(W_BELL, 1175 * p, 1175 * p, 0.8f, 0.14f, 0.1f, 2); vo(W_ORGAN, hz(38) * p, hz(38) * p, 1.4f, 0.16f); } break;
    case SFX_DEBT: vo(W_CONGA, 140, 70, 0.22f, 0.5f); for (int i = 0; i < 7; i++) { float f = (1700 + i * 811 % 1300) * p; vo(W_BELL, f, f, 0.14f, 0.20f, 0.04f + i * 0.045f, 4); } break;
    case SFX_DROP: vo(W_NOISE, 900 * p, 4600 * p, 0.20f, 0.26f, 0, -1); vo(W_SINE, 120 * p, 36 * p, 0.6f, 0.75f, 0.2f, 1.5f); vo(W_BELL, 540 * p, 520 * p, 0.6f, 0.30f, 0.2f, 3); vo(W_NOISE, 2600 * p, 300 * p, 0.18f, 0.44f, 0.2f, 2); break;
    case SFX_CLOCK: vo(W_TOLL, hz(50) * p, hz(50) * p, 2.0f, 0.42f); for (int i = 0; i < 8; i++) { float d = 0.05f + 0.10f * i * (1 + i * 0.09f); vo(W_MARIMBA, (1319 - i * 70) * p, (1240 - i * 70) * p, 0.03f, 0.26f - i * 0.02f, d, 5); } vo(W_FLUTE, 740 * p, 370 * p, 1.0f, 0.16f, 0.05f, 1); break;
    case SFX_ROUND: vo(W_TOLL, hz(62), hz(62), 2.2f, 0.34f); vo(W_TOLL, hz(57), hz(57), 2.4f, 0.30f, 0.5f); break;  // the bell says it's over, for now
    }
}
static double g_lastSfx[SFX_COUNT];
static double nowSec() { static LARGE_INTEGER f = {}; if (!f.QuadPart) QueryPerformanceFrequency(&f); LARGE_INTEGER c; QueryPerformanceCounter(&c); return (double)c.QuadPart / f.QuadPart; }
static void sfxPlay(int id, float x, float pitch) {
    if (!g_audioOk) return; double n = nowSec();
    float gap = id == SFX_POP ? 0.028f : id == SFX_TINK ? 0.09f : id == SFX_LASER || id == SFX_DART ? 0.055f : id >= SFX_DART && id <= SFX_SLING ? 0.045f : id == SFX_LEAK ? 0.12f : id == SFX_CLAY || id == SFX_GLASS ? 0.05f : id == SFX_RAGE || id == SFX_CHAIN ? 0.45f : id == SFX_CURSE ? 0.3f : 0.08f;
    if (n - g_lastSfx[id] < gap) return; g_lastSfx[id] = n;
    EnterCriticalSection(&g_acs); g_pan = tclamp((x - 500) / 900, -0.6f, 0.6f); if (g_pend.size() < 90) sfxVoices(id, pitch); LeaveCriticalSection(&g_acs);
}

// ---------------------------------------------------------------- tunes. One token per eighth note: a note, '-' to hold it, '.' for a rest. One line per two bars.
struct Tune { const char* chords; const char* mel; int bar; };
static const Tune TUNES[] = {
    {"Am Am F E Am Dm E E F C Dm Am F E Am Am",  // 0 the clearing and the fork: a slow procession carrying something heavy
     "A4 - - . C5 - B4 A4  E5 - - - D5 - C5 .  "
     "C5 - - . A4 - F4 A4  B4 - - - G#4 - E4 .  "
     "A4 - - . C5 - D5 C5  F5 - - - E5 - D5 .  "
     "E5 - D5 - B4 - G#4 -  B4 - - - - . E4 G#4  "
     "A4 - - C5 F5 - E5 C5  G4 - - - C5 - E5 .  "
     "D5 - - F5 A5 - G5 F5  E5 - - - C5 - A4 .  "
     "F5 - E5 - C5 - A4 -  E5 - - D5 B4 - G#4 .  "
     "A4 - - - - - B4 G#4  A4 - - - - . . .", 8},
    {"Dm Eb Dm Cm Dm Eb Cm Dm Gm Dm Eb Dm Gm Eb Cm Dm",  // 1 the canyon and the crypt: that half step above home never lets go
     "D5 - D#5 D5 - C5 A4 .  G4 - A#4 - D#5 - D5 A#4  "
     "A4 - - D5 F5 - D#5 D5  C5 - - - D#5 D5 C5 .  "
     "D5 - F5 D5 - D#5 F5 .  G5 - F5 D#5 - D5 D#5 .  "
     "C5 - D#5 - G5 - D#5 C5  D5 - - - - . A4 C5  "
     "D5 - - G5 A#5 - A5 G5  A5 - - - F5 - D5 .  "
     "A#5 - G5 - D#5 - F5 G5  F5 - - D#5 D5 - . .  "
     "G5 - F5 D5 A#4 - D5 .  D#5 - - - G5 F5 D#5 D5  "
     "C5 - D#5 C5 - A#4 G4 .  D5 - - - - . . .", 8},
    {"Em Em C B Em Am B B G D Am Em C Am B Em",  // 2 the lagoon and the Hellmouth: a waltz for the dead, slow in the water, fast over the fire
     "E5 - G5 - F#5 E5  B4 - - - - .  C5 - E5 - D5 C5  B4 - D#5 - F#5 -  "
     "G5 - F#5 - E5 B4  C5 - E5 - A5 -  F#5 - - - D#5 -  B4 - - - D5 D#5  "
     "D5 - G5 - B5 -  A5 - F#5 - D5 .  C5 - E5 - A5 G5  G5 - - E5 B4 -  "
     "E5 - - G5 C6 B5  A5 - E5 - C5 -  B4 - D#5 - F#5 A5  E5 - - - . .", 6},
    {"Am Am G E Am F Dm E F E Dm Am Bb Dm E E",  // 3 a boss: a gallop that opens with the shape of the old Dies irae chant
     "C5 C5 B4 B4 C5 - A4 .  C5 - B4 - A4 A4 . A4  "
     "B4 - G4 - A4 - A4 .  B4 - - G#4 E5 - D5 B4  "
     "A4 A4 . A4 E5 - D5 C5  C5 - A4 - F5 - E5 C5  "
     "D5 - F5 - A5 - G#5 F5  E5 - - - G#5 - B5 .  "
     "A5 A5 . A5 C6 - B5 A5  G#5 - E5 - B5 - G#5 .  "
     "F5 - D5 - A5 - F5 D5  E5 - C5 - A4 - C5 E5  "
     "F5 F5 . F5 D5 - A#4 D5  F5 - E5 - D5 - F5 A5  "
     "G#5 - - B5 - - D6 B5  E5 - - - G#4 - B4 .", 8},
    {"Dm Dm Bb A Dm Gm A A F C Gm Dm Bb Gm A Dm",  // 4 the title: a hymn on a great organ, nobody in the pews
     "D5 - - - F5 - E5 D5  A5 - - - F5 - D5 .  "
     "D5 - - F5 A#5 - A5 G5  A5 - - - E5 - C#5 .  "
     "D5 - - A4 D5 - E5 F5  G5 - - - A#5 - A5 G5  "
     "E5 - - G5 F5 - E5 C#5  A4 - - - - . A4 C#5  "
     "F5 - - - A5 - G5 F5  E5 - - - G5 - C5 .  "
     "D5 - G5 - A#5 - D6 -  A5 - - - F5 - D5 .  "
     "A#5 - A5 - F5 - D5 -  G5 - - F5 D5 - A#4 .  "
     "C#5 - - E5 A5 - G5 E5  D5 - - - - - . .", 8},
};
struct Song { std::vector<int> mel, hold; std::vector<int> root; std::vector<bool> minor; int bar = 8; float bpm = 120; int key = 0, lead = 0, tune = -1; };
static Song a_song; static volatile int g_wantTune = 4, g_wantKey = 0, g_wantLead = 1; static volatile float g_wantBpm = 72; static volatile bool g_busy = false, g_songDirty = true;
static int noteNum(const char* s) { static const int b[] = {9, 11, 0, 2, 4, 5, 7}; int n = b[s[0] - 'A']; s++; if (*s == '#') { n++; s++; } else if (*s == 'b') { n--; s++; } return n + 12 * (*s >= '0' && *s <= '9' ? *s - '0' + 1 : 0); }
static void songLoad(Song& g, int tune, float bpm, int key, int lead) {
    g = Song(); g.tune = tune; g.bpm = bpm; g.key = key; g.lead = lead; g.bar = TUNES[tune].bar; char buf[8];
    for (const char* p = TUNES[tune].mel; *p;) { while (*p == ' ') p++; if (!*p) break; int n = 0; while (*p && *p != ' ' && n < 7) buf[n++] = *p++; buf[n] = 0; if (buf[0] == '-') { g.mel.push_back(-1); int k = (int)g.mel.size() - 2; while (k > 0 && g.mel[k] < 0) k--; if (k >= 0) g.hold[k]++; g.hold.push_back(0); } else { g.mel.push_back(buf[0] == '.' ? -1 : noteNum(buf)); g.hold.push_back(1); } }
    for (const char* p = TUNES[tune].chords; *p;) { while (*p == ' ') p++; if (!*p) break; int n = 0; while (*p && *p != ' ' && n < 7) buf[n++] = *p++; buf[n] = 0; g.minor.push_back(strchr(buf, 'm') != 0); if (char* m = strchr(buf, 'm')) *m = 0; g.root.push_back(noteNum(buf) % 12); }
}
static void music(int tune, float bpm, int key, int lead) { if (g_wantTune == tune && g_wantBpm == bpm && g_wantKey == key) return; g_wantTune = tune; g_wantBpm = bpm; g_wantKey = key; g_wantLead = lead; g_songDirty = true; }
static double a_beat = 0; static int a_step = 0;
static float a_loud = 1;  // evens out the tunes: the organ ones measured quieter than the rest
static void mv(int w, float n, float dur, float vol, float pan, float curve = 3) { Vo v = {w, hz(n), hz(n), dur, vol * a_loud, pan, 0, curve}; v.mus = true; v.ns = 77 + (uint32_t)(n * 991) * 2 + 1; a_vo.push_back(v); }
static void hit(int w, float f0, float f1, float dur, float vol, float pan) { Vo v = {w, f0, f1, dur, vol, pan, 0, 3}; v.mus = true; v.ns = 9 + (a_step * 7 + (int)f0) * 2; a_vo.push_back(v); }
static void songStep() {
    Song& s = a_song; int i = a_step % (int)s.mel.size(), pass = a_step / (int)s.mel.size(), bar = i / s.bar % (int)s.root.size(), st = i % s.bar; float e = 60 / s.bpm / 2;
    bool boss = s.tune == 3, title = s.tune == 4, full = g_busy || title; a_step++; a_loud = boss ? 1.4f : title ? 1.35f : 1;
    if (s.mel[i] >= 0) {
        float n = (float)s.mel[i] + s.key, d = e * s.hold[i]; int L = boss ? 2 : (s.lead + pass) % 3;  // the lead changes hands every time round
        if (title) { mv(W_ORGAN, n, d + 0.1f, 0.15f, 0.05f); mv(W_ORGAN, n - 12, d + 0.1f, 0.07f, -0.1f); if (pass & 1) mv(W_CHOIR, n, d + 0.15f, 0.13f, 0.2f); }
        else if (boss) { mv(W_BRASS, n - 12, d * 0.95f, 0.17f, 0.15f, 0.7f); mv(W_ORGAN, n, d * 0.95f, 0.10f, -0.1f); if (pass & 1) mv(W_CHOIR, n, d + 0.05f, 0.13f, 0.1f); }
        else if (!full) mv(W_CHOIR, n, d + 0.2f, 0.14f, 0.15f);  // between rounds one voice sings alone
        else if (L == 0) { mv(W_LUTE, n, tmax(1.0f, d * 1.6f), 0.30f, 0.12f); mv(W_STRING, n - 12, d + 0.1f, 0.07f, -0.2f); }
        else if (L == 1) { mv(W_CHOIR, n, d + 0.15f, 0.20f, 0.1f); mv(W_ORGAN, n - 12, d, 0.045f, -0.15f); }
        else { mv(W_BRASS, n - 12, d * 0.98f, 0.17f, 0.12f, 0.6f); mv(W_STRING, n - 12, d + 0.1f, 0.08f, -0.15f); }
    }
    float r = (float)(s.root[bar] + s.key); while (r < 0) r += 12; while (r >= 12) r -= 12; float third = s.minor[bar] ? 3.f : 4.f, tone[4] = {0, third, 7, 12}, whole = e * s.bar + 0.15f; bool waltz = s.bar == 6;
    if (st == 0) {
        // a chord held under the whole bar, and a drone under that
        for (int k = 0; k < 3; k++) mv(title || boss ? W_ORGAN : full ? W_STRING : W_CHOIR, 48 + fmodf(r + tone[k], 12), whole, title ? 0.055f : boss ? 0.045f : 0.06f, -0.4f + k * 0.4f);
        if (!boss) { mv(title ? W_ORGAN : W_STRING, 36 + r, whole, title ? 0.16f : full ? 0.15f : 0.10f, 0); if (title) mv(W_CHOIR, 48 + r, whole, 0.09f, -0.2f); }
        if (bar % 4 == 0) mv(W_TOLL, 48 + r, 4.5f, full && !boss ? 0.17f : 0.11f, 0.25f);
    }
    if (boss && st != 2 && st != 6) mv(W_STRING, 36 + r + (st == 7 ? 7 - (r > 5 ? 12 : 0) : 0), e * 0.7f, 0.19f, -0.05f);  // low bows at a gallop: long, short short
    if (!title && !boss && (full || (bar & 1))) { static const int ar[2][8] = {{0, 2, 3, 1, 2, 3, 1, 2}, {0, 2, 3, 2, 1, 2, 0, 0}}; mv(W_LUTE, 48 + r + tone[ar[waltz][st]], 0.9f, full ? 0.10f : 0.06f, -0.3f); }
    if (title) { if (st == 0 && bar % 2 == 0) hit(W_CONGA, 78, 40, 0.8f, 0.30f, 0); }
    else if (full) {
        // 2 a great drum, 1 a smaller one behind it
        static const int dr[4][8] = {{2, 0, 0, 1, 2, 0, 1, 0}, {2, 0, 1, 0, 1, 0, 0, 0}, {2, 0, 1, 1, 2, 0, 1, 1}, {2, 0, 1, 1, 2, 1, 1, 1}}; int c = dr[boss ? bar % 4 == 3 ? 3 : 2 : waltz][st];
        if (c == 2) { hit(W_CONGA, 88, 42, 0.55f, 0.42f, -0.05f); hit(W_NOISE, 260, 90, 0.10f, 0.22f, 0); }
        if (c == 1) hit(W_CONGA, 135, 84, 0.26f, boss ? 0.24f : 0.17f, 0.25f);
        if (st == (waltz ? 3 : 4) && (boss || bar % 2 == 1)) hit(W_BELL, 1370, 1340, 0.22f, 0.05f, -0.35f);  // a hammer on an anvil, far off
    }
}
static float voSample(Vo& v) {
    float k = v.t / v.dur, f = v.f0 == v.f1 ? v.f0 : v.f0 * powf(v.f1 / v.f0, k), s = 0; float inc = f / SR;
    auto rnd = [&]() { v.ns ^= v.ns << 13; v.ns ^= v.ns >> 17; v.ns ^= v.ns << 5; return (v.ns & 0xFFFF) / 32768.0f - 1; };
    switch (v.w) {
    case W_SINE: v.ph += inc; s = sinf(v.ph * TAU); break;
    case W_TRI: v.ph += inc; s = 4 * fabsf(v.ph - floorf(v.ph) - 0.5f) - 1; break;
    case W_SAW: v.ph += inc; s = 2 * (v.ph - floorf(v.ph)) - 1; v.lp += (s - v.lp) * 0.35f; s = v.lp; break;
    case W_SQ: v.ph += inc; s = v.ph - floorf(v.ph) < 0.4f ? 1.f : -1.f; v.lp += (s - v.lp) * 0.4f; s = v.lp; break;
    case W_NOISE: { float n = rnd(), g = tmin(1.2f, 2 * sinf(PI * tmin(f, 11000.f) / SR)); v.lp += g * v.bp; float hp = n - v.lp - 0.9f * v.bp; v.bp += g * hp; s = (v.lp * 0.4f + v.bp) * 1.1f; } break;
    case W_BELL: v.ph += inc; s = sinf(v.ph * TAU + sinf(v.ph * TAU * 3.51f) * 1.1f * expf(-v.t * 11)) * 0.9f + sinf(v.ph * TAU * 2.756f) * 0.16f * expf(-v.t * 16); break;
    case W_MARIMBA: v.ph += inc; s = sinf(v.ph * TAU) * 0.92f + sinf(v.ph * TAU * 3.93f) * 0.34f * expf(-v.t * 26) + sinf(v.ph * TAU * 9.8f) * 0.13f * expf(-v.t * 70); break;  // a wooden bar: the 4th partial dies first
    case W_BRASS: { v.ph += inc * (1 + 0.004f * sinf(v.t * 32) * tmin(1.f, v.t * 4)); float x = 2 * (v.ph - floorf(v.ph)) - 1, g = tmin(0.7f, TAU * f * (2.2f + 4.5f * tmin(1.f, v.t * 22) * expf(-v.t * 3)) / SR); v.lp += (x - v.lp) * g; v.bp += (v.lp - v.bp) * g; s = v.bp * 1.5f; } break;  // the tone opens up after the attack
    case W_BASS: v.ph += inc; s = sinf(v.ph * TAU + sinf(v.ph * TAU) * 1.3f * expf(-v.t * 7)) * 0.85f + sinf(v.ph * TAU * 2) * 0.24f; break;
    case W_FLUTE: { v.ph += inc * (1 + 0.006f * sinf(v.t * 33) * tmin(1.f, v.t * 5)); float n = rnd(), g = tmin(1.f, TAU * f * 2 / SR); v.lp += (n - v.lp) * g; v.bp += (v.lp - v.bp) * g * 0.3f; s = sinf(v.ph * TAU) * 0.9f + sinf(v.ph * TAU * 2) * 0.14f + (v.lp - v.bp) * (0.10f + 0.5f * expf(-v.t * 40)); s *= tmin(1.f, v.t * 45); } break;  // breath first, then the note
    case W_CONGA: v.ph += inc; s = sinf(v.ph * TAU) * 0.95f + sinf(v.ph * TAU * 1.59f) * 0.25f * expf(-v.t * 28) + rnd() * 0.45f * expf(-v.t * 190); break;
    case W_RASP: { v.ph += inc * (1 + 0.55f * v.bp); if (v.ph >= 1) { v.ph -= 1; v.bp = rnd() * 0.5f + 0.1f; } float x = v.ph < 0.35f ? sinf(v.ph / 0.35f * PI) : -0.15f; v.lp += (x - v.lp) * 0.16f; s = v.lp * 1.6f; } break;
    case W_ORGAN: { v.ph += inc; float p = v.ph * TAU; s = (sinf(p) + 0.55f * sinf(p * 2.002f) + 0.30f * sinf(p * 3) + 0.34f * sinf(p * 4.003f) + 0.14f * sinf(p * 6) + 0.10f * sinf(p * 8)) * 0.45f + rnd() * 0.10f * expf(-v.t * 60); } break;  // ranks of pipes, each a hair out of tune, and a chuff of air
    case W_CHOIR: {  // several throats on one note: two rough saws through the three resonances of an "ah"
        float vb = 1 + 0.007f * sinf(v.t * 31) * tmin(1.f, v.t * 2); v.ph += inc * vb * 1.004f; v.ph2 += inc * (2 - vb) * 0.995f; if (v.ph2 > 4096) v.ph2 -= 4096;
        float x = (v.ph - floorf(v.ph)) + (v.ph2 - floorf(v.ph2)) - 1 + rnd() * 0.05f; static const float F[3] = {620, 1060, 2500}, A[3] = {0.60f, 0.34f, 0.10f};
        for (int j = 0; j < 3; j++) { float g = TAU * F[j] / SR, &lp = v.st[j * 2], &bp = v.st[j * 2 + 1]; lp += g * bp; bp += g * (x - lp - 0.22f * bp); s += bp * A[j]; } s = s * 0.75f + sinf(v.ph * TAU) * 0.35f;
    } break;
    case W_STRING: { v.ph += inc * 1.003f; v.ph2 += inc * 0.997f; if (v.ph2 > 4096) v.ph2 -= 4096; float x = (v.ph - floorf(v.ph)) + (v.ph2 - floorf(v.ph2)) - 1 + rnd() * 0.06f, g = tmin(0.5f, TAU * (f * 3 + 300) / SR); v.lp += (x - v.lp) * g; v.bp += (v.lp - v.bp) * g; s = v.bp * 1.7f; } break;
    case W_LUTE: { v.ph += inc; for (int h = 1; h <= 6; h++) s += sinf(v.ph * TAU * h) * (h == 3 ? 0.5f : 0.8f) / h * expf(-v.t * (0.8f + h * 1.7f)); } break;  // gut strings: the high partials die first
    case W_TOLL: { static const float R[6] = {0.5f, 1, 1.19f, 1.5f, 2, 2.67f}, A[6] = {0.35f, 0.40f, 0.30f, 0.16f, 0.30f, 0.14f}; for (int j = 0; j < 6; j++) s += sinf(v.t * f * R[j] * TAU) * A[j] * expf(-v.t * (0.35f + R[j] * 0.75f)); } break;  // a church bell, with the minor third they all have
    }
    if (v.ph > 4096) v.ph -= 4096;
    if (v.w >= W_ORGAN) {  // held sounds: swell in, stay, let go
        float a = v.w == W_CHOIR ? 0.11f : v.w == W_STRING ? 0.07f : v.w == W_ORGAN ? 0.018f : 0.002f, rel = v.w == W_LUTE || v.w == W_TOLL ? 0.08f : 0.13f; a = tmin(a, v.dur * 0.3f); rel = tmin(rel, v.dur * 0.4f);
        return s * tmin(1.f, v.t / a) * tclamp((v.dur - v.t) / rel, 0.f, 1.f) * v.vol;
    }
    float env = v.curve >= 0 ? expf(-v.curve * k * 1.4f) : k; env *= tmin(1.f, v.t * 700) * tmin(1.f, (1 - k) * v.dur * 300);
    return s * env * v.vol;
}
// a small room, so the dry drums don't sound glued to the speaker
static float a_rv[4][2400]; static int a_ri[4]; static const int RL[4] = {1327, 1733, 2011, 2351};
// and a stone hall for the music alone: four long echoes that lose their highs, smeared by two short ones on each side
static float a_hall[4][3700], a_hlp[4], a_ap[4][620]; static int a_hi[4], a_api[4]; static const int HL[4] = {2657, 3011, 3323, 3631}, AL[4] = {223, 557, 241, 601};
static void hall(float in, float& l, float& r) {
    static float low = 0; low += (in - low) * 0.022f; in -= low;  // no deep bass into the hall: it piled up into a boom
    float w[2] = {0, 0};
    for (int k = 0; k < 4; k++) { float o = a_hall[k][a_hi[k]]; a_hlp[k] += (o - a_hlp[k]) * 0.42f; a_hall[k][a_hi[k]] = in + a_hlp[k] * 0.84f; if (++a_hi[k] >= HL[k]) a_hi[k] = 0; w[k & 1] += o; }
    for (int k = 0; k < 4; k++) { float& x = w[k >> 1]; float o = a_ap[k][a_api[k]], y = o - 0.55f * x; a_ap[k][a_api[k]] = x + 0.55f * y; if (++a_api[k] >= AL[k]) a_api[k] = 0; x = y; }
    l += w[0]; r += w[1];
}
static void audioRender(float* L, float* Rr, int n, bool withMusic = true) {
    if (g_csOk) EnterCriticalSection(&g_acs);
    a_vo.insert(a_vo.end(), g_pend.begin(), g_pend.end()); g_pend.clear();
    if (g_csOk) LeaveCriticalSection(&g_acs);
    if (g_songDirty) { g_songDirty = false; songLoad(a_song, g_wantTune, g_wantBpm, g_wantKey, g_wantLead); a_step = 0; a_beat = 0; }
    double stepLen = SR * 60.0 / a_song.bpm / 2;
    for (int i = 0; i < n; i++) {
        if (withMusic) { a_beat -= 1; if (a_beat <= 0) { a_beat += stepLen; songStep(); } }
        float l = 0, r = 0, send = 0;
        for (auto& v : a_vo) {
            if (v.delay > 0) { v.delay -= 1.0f / SR; continue; } if (v.t >= v.dur) continue;
            float s = voSample(v) * (v.mus ? g_volMus * 1.5f : g_volSfx); v.t += 1.0f / SR; if (v.mus || v.w >= W_ORGAN) send += s; l += s * (1 - v.pan) * 0.8f; r += s * (1 + v.pan) * 0.8f;
        }
        float in = (l + r) * 0.09f, o[4];
        for (int k = 0; k < 4; k++) { o[k] = a_rv[k][a_ri[k]]; a_rv[k][a_ri[k]] = in + o[k] * 0.62f; if (++a_ri[k] >= RL[k]) a_ri[k] = 0; }
        l += o[0] + o[2] * 0.8f; r += o[1] + o[3] * 0.8f; hall(send * 0.13f, l, r);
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
