// Stereo synth over waveOut: one-shot notes (struck bell, plucked string, soft sine, noise, paper), and a slow generative
// score: a four-note pad that walks through chords, with a harp picking notes out of whichever chord is sounding.
// The story steers it: life makes it brighter and busier, strife darkens the chords and adds a low pulse.
#pragma once
#include <mmsystem.h>
#include "base.h"

enum { W_BELL, W_PLUCK, W_SINE, W_NOISE, W_PAPER };
static const int SR = 44100, NVOICE = 40;
struct Voice { int wave; float f0, f1, dur, vol, pan, atk; float t, ph, ph2, ph3, lp, bp; bool on; };
static Voice g_voices[NVOICE];
static CRITICAL_SECTION g_acs;
static bool g_audioUp = false;
static volatile bool g_mute = false;
static volatile float g_life = 0, g_strife = 0, g_play = 0;  // set by the game every frame
static uint32_t g_ns = 0x1234567;
static inline float nrand() { g_ns ^= g_ns << 13; g_ns ^= g_ns >> 17; g_ns ^= g_ns << 5; return (g_ns >> 8) * (2.0f / 16777216.0f) - 1; }

static void addVoice(int wave, float f0, float f1, float dur, float vol, float pan, float atk) {
  int pick = 0; float oldest = -1;
  for (int i = 0; i < NVOICE; i++) {
    if (!g_voices[i].on) { pick = i; break; }
    float age = g_voices[i].t / g_voices[i].dur;
    if (age > oldest) { oldest = age; pick = i; }
  }
  Voice v = {}; v.wave = wave; v.f0 = f0; v.f1 = f1; v.dur = dur; v.vol = vol; v.pan = pan; v.atk = atk; v.on = true;
  g_voices[pick] = v;
}
static void sfx(int wave, float f0, float f1, float dur, float vol, float pan = 0, float atk = 0.003f) {
  if (!g_audioUp || g_mute) return;
  EnterCriticalSection(&g_acs);
  addVoice(wave, f0, f1, dur, vol, pan, atk);
  LeaveCriticalSection(&g_acs);
}
static float midi(float n) { return 440.0f * powf(2.0f, (n - 69) / 12.0f); }

static void sndHover(int i) { sfx(W_PAPER, 2600 + i * 180.0f, 1900, 0.06f, 0.10f, -0.4f + i * 0.2f); }
static void sndDeal(int i) { sfx(W_PAPER, 1800 + i * 150.0f, 900, 0.13f, 0.20f, -0.4f + i * 0.2f); }
static void sndPlay(int tag) {
  static const float root[6] = {62, 57, 50, 69, 45, 64};
  sfx(W_PAPER, 1500, 500, 0.22f, 0.30f);
  sfx(W_BELL, midi(root[tag]), midi(root[tag]), 2.6f, 0.24f, -0.15f);
  sfx(W_BELL, midi(root[tag] + 7), midi(root[tag] + 7), 2.2f, 0.13f, 0.25f, 0.02f);
  if (tag == 0) sfx(W_NOISE, 300, 1800, 0.9f, 0.20f, 0, 0.25f);
  if (tag == 1) sfx(W_SINE, 420, 900, 0.25f, 0.14f, 0.3f);
  if (tag == 2) sfx(W_SINE, 90, 42, 0.8f, 0.42f);
  if (tag == 4) { sfx(W_SINE, 70, 38, 0.6f, 0.5f); sfx(W_BELL, midi(46), midi(46), 1.6f, 0.13f, 0.2f); }
  if (tag == 5) sfx(W_BELL, 2100, 2080, 0.5f, 0.09f, 0.4f);
}
static void sndReact(int i) { static const float n[5] = {74, 77, 81, 84, 88}; sfx(W_PLUCK, midi(n[i % 5]), midi(n[i % 5]), 1.2f, 0.26f, 0.35f - 0.15f * i); }
static void sndCombo() { for (int i = 0; i < 4; i++) sfx(W_BELL, midi(74.0f + i * 5), midi(74.0f + i * 5), 2.4f, 0.12f, -0.4f + 0.27f * i, 0.01f + i * 0.08f); }
static void sndAge() { sfx(W_SINE, 60, 33, 2.4f, 0.6f, 0, 0.01f); sfx(W_BELL, midi(38), midi(38), 5, 0.34f, -0.2f); sfx(W_BELL, midi(50), midi(50), 4, 0.18f, 0.2f, 0.03f); sfx(W_NOISE, 200, 2400, 1.8f, 0.10f, 0, 0.8f); }
static void sndClick() { sfx(W_PLUCK, midi(69), midi(69), 0.5f, 0.20f); }
static void sndEnd(bool good) {
  sfx(W_SINE, 55, 27, 4, 0.7f, 0, 0.02f);
  if (good) { static const float n[6] = {50, 57, 62, 66, 69, 74}; for (int i = 0; i < 6; i++) sfx(W_BELL, midi(n[i]), midi(n[i]), 6, 0.17f, -0.5f + i * 0.2f, 0.02f + i * 0.16f); }
  else { static const float n[4] = {38, 45, 50, 53}; for (int i = 0; i < 4; i++) sfx(W_BELL, midi(n[i]), midi(n[i]), 6, 0.21f, -0.4f + i * 0.27f, 0.02f + i * 0.2f); }
}

struct Delay { std::vector<float> b; int i = 0; float lp = 0; };
static Delay g_comb[2][5], g_all[2][2];
static float g_padPh[4][3], g_padF[4], g_padLp[2], g_beatT = 0, g_level = 0, g_pulse = 0;
static int g_step = 0, g_chord = 0;

// chords as midi notes; calm ones first, uneasy ones second
static const int CALM[6][4] = {{50, 57, 62, 66}, {47, 54, 62, 69}, {43, 55, 59, 66}, {45, 52, 61, 64}, {42, 57, 61, 66}, {43, 50, 59, 69}};
static const int DARK[6][4] = {{50, 57, 62, 65}, {46, 53, 62, 65}, {43, 55, 58, 65}, {45, 52, 58, 61}, {41, 53, 60, 65}, {46, 50, 58, 64}};

static void mixAudio(short* out, int n) {
  EnterCriticalSection(&g_acs);
  float life = g_life, strife = g_strife;
  const int* ch = strife > 0.5f ? DARK[g_chord] : CALM[g_chord];
  for (int s = 0; s < n; s++) {
    // the conductor: sixteen steps to a chord
    g_beatT += 1.0f / SR;
    float stepLen = 0.52f - 0.12f * life;
    if (g_beatT >= stepLen) {
      g_beatT -= stepLen; g_step++;
      if ((g_step & 15) == 0) { g_chord = (g_chord + 1 + (int)(fabsf(nrand()) * 2)) % 6; ch = strife > 0.5f ? DARK[g_chord] : CALM[g_chord]; }
      float busy = 0.20f + 0.35f * life;
      if (!g_mute && g_level > 0.2f && fabsf(nrand()) < ((g_step & 1) ? busy * 0.5f : busy)) {
        int k = (int)(fabsf(nrand()) * 3.99f), o = fabsf(nrand()) < 0.4f ? 24 : 12;
        float f = midi((float)(ch[k] + o));
        addVoice(fabsf(nrand()) < 0.25f ? W_BELL : W_PLUCK, f, f, 2.6f, 0.085f + 0.05f * fabsf(nrand()), nrand() * 0.7f, 0.003f);
      }
      if (!g_mute && strife > 0.45f && (g_step & 7) == 0) g_pulse = strife;
    }
    float L = 0, Rr = 0;
    for (auto& v : g_voices) {
      if (!v.on) continue;
      float k = v.t / v.dur;
      if (k >= 1) { v.on = false; continue; }
      float f = v.f0 + (v.f1 - v.f0) * k, x = 0, env = v.t < v.atk ? v.t / v.atk : 1;
      v.ph += f / SR; v.ph -= floorf(v.ph);
      switch (v.wave) {
        case W_BELL:
          v.ph2 += f * 2.756f / SR; v.ph2 -= floorf(v.ph2); v.ph3 += f * 5.404f / SR; v.ph3 -= floorf(v.ph3);
          x = sinf(v.ph * TAU) * expf(-k * 4) + 0.42f * sinf(v.ph2 * TAU) * expf(-k * 9) + 0.2f * sinf(v.ph3 * TAU) * expf(-k * 18); break;
        case W_PLUCK: x = (sinf(v.ph * TAU) + 0.45f * sinf(v.ph * TAU * 2) * expf(-k * 9) + 0.25f * sinf(v.ph * TAU * 3) * expf(-k * 16)) * expf(-k * 6); break;
        case W_SINE: x = sinf(v.ph * TAU) * (1 - k) * (1 - k); break;
        case W_NOISE: { float a = clampf(f / SR * 6.28f, 0, 1); v.lp += (nrand() - v.lp) * a; x = v.lp * 1.6f * (1 - k); } break;
        case W_PAPER: { float a = clampf(f / SR * 6.28f, 0, 0.9f); float nn = nrand(); v.lp += a * v.bp; float hp = nn - v.lp - 0.9f * v.bp; v.bp += a * hp; x = v.bp * (1 - k) * (1 - k); } break;
      }
      x *= env * v.vol * std::min(1.0f, (1 - k) * 20);
      L += x * (1 - std::max(0.0f, v.pan)); Rr += x * (1 + std::min(0.0f, v.pan));
      v.t += 1.0f / SR;
    }
    // pad
    g_level += ((g_mute ? 0.0f : g_play) - g_level) * 0.00002f;
    float pl = 0, pr = 0;
    for (int i = 0; i < 4; i++) {
      float want = midi((float)ch[i]);
      if (g_padF[i] <= 0) g_padF[i] = want;
      g_padF[i] += (want - g_padF[i]) * 0.00006f;
      for (int d = 0; d < 3; d++) {
        float& p = g_padPh[i][d];
        p += g_padF[i] * (1 + (d - 1) * 0.0032f) / SR; p -= floorf(p);
        float x = 4 * fabsf(p - 0.5f) - 1;
        if (d != 0) pr += x; if (d != 2) pl += x;
      }
    }
    float cut = 0.018f + 0.035f * life;
    g_padLp[0] += (pl - g_padLp[0]) * cut; g_padLp[1] += (pr - g_padLp[1]) * cut;
    L += g_padLp[0] * 0.028f * g_level; Rr += g_padLp[1] * 0.028f * g_level;
    if (g_pulse > 0.001f) { static float pp = 0; pp += 49.0f / SR; pp -= floorf(pp); float x = sinf(pp * TAU) * g_pulse * 0.30f * g_level; L += x; Rr += x; g_pulse *= 0.99985f; }
    // room
    float in = (L + Rr) * 0.5f, wet[2];
    for (int c = 0; c < 2; c++) {
      float w = 0;
      for (auto& d : g_comb[c]) { float y = d.b[d.i]; d.lp += (y - d.lp) * 0.42f; d.b[d.i] = in + d.lp * 0.87f; if (++d.i >= (int)d.b.size()) d.i = 0; w += y; }
      w *= 0.2f;
      for (auto& d : g_all[c]) { float y = d.b[d.i], z = w + y * 0.5f; d.b[d.i] = z; w = y - z * 0.5f; if (++d.i >= (int)d.b.size()) d.i = 0; }
      wet[c] = w;
    }
    L = L * 0.85f + wet[0] * 0.75f; Rr = Rr * 0.85f + wet[1] * 0.75f;
    out[s * 2] = (short)(tanhf(L) * 29000); out[s * 2 + 1] = (short)(tanhf(Rr) * 29000);
  }
  LeaveCriticalSection(&g_acs);
}
static void audioBuffers() {
  InitializeCriticalSection(&g_acs);
  static const int cl[5] = {1687, 1931, 2053, 2251, 2399}, al[2] = {556, 341};
  for (int c = 0; c < 2; c++) { for (int i = 0; i < 5; i++) g_comb[c][i].b.assign(cl[i] + c * 37, 0.0f); for (int i = 0; i < 2; i++) g_all[c][i].b.assign(al[i] + c * 23, 0.0f); }
}
static DWORD WINAPI audioThread(LPVOID) {
  WAVEFORMATEX wf = {WAVE_FORMAT_PCM, 2, SR, SR * 4, 4, 16, 0};
  HANDLE ev = CreateEventA(0, FALSE, FALSE, 0);
  HWAVEOUT wo;
  if (waveOutOpen(&wo, WAVE_MAPPER, &wf, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) return 0;
  const int NB = 4, LEN = 1024;
  static short buf[NB][LEN * 2];
  static WAVEHDR hdr[NB];
  for (int i = 0; i < NB; i++) {
    hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = LEN * 4;
    waveOutPrepareHeader(wo, &hdr[i], sizeof(WAVEHDR));
    mixAudio(buf[i], LEN); waveOutWrite(wo, &hdr[i], sizeof(WAVEHDR));
  }
  for (;;) {
    WaitForSingleObject(ev, 20);
    for (auto& h : hdr) if (h.dwFlags & WHDR_DONE) { mixAudio((short*)h.lpData, LEN); waveOutWrite(wo, &h, sizeof(WAVEHDR)); }
  }
}
static void audioInit() {
  audioBuffers();
  g_audioUp = true;
  CreateThread(0, 0, audioThread, 0, 0, 0);
}
