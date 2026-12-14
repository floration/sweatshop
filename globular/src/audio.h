// Tiny synth over waveOut. One-shot voices (sine / triangle / filtered noise / bell) with pitch glides, a slow
// ambient pad that drifts through four chords, and a small Schroeder reverb so everything sits in a quiet room.
// Merges are bubble "plips" (a sine that sweeps upward, the way real bubbles ring), pitched to a pentatonic scale.
#pragma once
#include <mmsystem.h>

enum { W_SINE, W_TRI, W_NOISE, W_BELL };
struct Voice { float f0, f1, dur, t, vol, ph, ph2, lp, atk; int wave; bool on; };
static const int NVOICE = 56;
static Voice g_voices[NVOICE];
static CRITICAL_SECTION g_acs;
static const int SR = 44100;
static uint32_t g_noise = 0x1234567;
static volatile float g_master = 0.8f, g_padTarget = 0.0f;
static volatile bool g_mute = false;
static volatile float g_swell = 0;  // finale swell 0..1

static void sfx(float f0, float f1, float dur, float vol, int wave, float atk = 0.003f) {
  if (g_mute || dur <= 0) return;
  EnterCriticalSection(&g_acs);
  int pick = 0; float oldest = -1;
  for (int i = 0; i < NVOICE; i++) {
    if (!g_voices[i].on) { pick = i; oldest = 2; break; }
    float age = g_voices[i].t / g_voices[i].dur;
    if (age > oldest) { oldest = age; pick = i; }
  }
  g_voices[pick] = {f0, f1, dur, 0, vol, 0, 0, 0, atk, wave, true};
  LeaveCriticalSection(&g_acs);
}

static inline float nrand() {
  g_noise ^= g_noise << 13; g_noise ^= g_noise >> 17; g_noise ^= g_noise << 5;
  return (g_noise >> 8) * (2.0f / 16777216.0f) - 1;
}

// pentatonic note: step 0 = C4, each step one note up the major pentatonic
static float pent(int step) {
  static const int st[5] = {0, 2, 4, 7, 9};
  int o = step >= 0 ? step / 5 : -((-step + 4) / 5);
  int k = step - o * 5;
  return 261.63f * powf(2.0f, o + st[k] / 12.0f);
}

// reverb: 4 combs + 2 allpasses
struct Comb { float* b; int n, i; float fb, lp; };
static float g_cb[4][1700], g_ab[2][600];
static Comb g_comb[4] = {{g_cb[0], 1557, 0, 0.80f, 0}, {g_cb[1], 1617, 0, 0.79f, 0}, {g_cb[2], 1491, 0, 0.81f, 0}, {g_cb[3], 1422, 0, 0.80f, 0}};
struct Allpass { float* b; int n, i; };
static Allpass g_allp[2] = {{g_ab[0], 556, 0}, {g_ab[1], 441, 0}};

static float reverb(float x) {
  float s = 0;
  for (auto& c : g_comb) {
    float y = c.b[c.i];
    c.lp = y * 0.6f + c.lp * 0.4f;
    c.b[c.i] = x + c.lp * c.fb;
    if (++c.i >= c.n) c.i = 0;
    s += y;
  }
  s *= 0.25f;
  for (auto& a : g_allp) {
    float y = a.b[a.i];
    float z = s + y * 0.5f;
    a.b[a.i] = z;
    s = y - z * 0.5f;
    if (++a.i >= a.n) a.i = 0;
  }
  return s;
}

static float g_padPh[8], g_padVol = 0, g_padLp = 0, g_padT = 0;

static void mixAudio(short* out, int n) {
  EnterCriticalSection(&g_acs);
  // chords for the pad: Cmaj9, Am7, Fmaj7, G6 (as frequencies)
  static const float chords[4][4] = {{130.8f, 196.0f, 246.9f, 293.7f}, {110.0f, 164.8f, 196.0f, 261.6f},
                                     {87.31f, 130.8f, 164.8f, 220.0f}, {98.0f, 146.8f, 196.0f, 246.9f}};
  for (int s = 0; s < n; s++) {
    float acc = 0;
    for (auto& v : g_voices) {
      if (!v.on) continue;
      float k = v.t / v.dur;
      if (k >= 1) { v.on = false; continue; }
      float f = v.f0 * powf(v.f1 / v.f0, k);
      float env = (v.t < v.atk ? v.t / v.atk : 1.0f) * (1 - k) * (1 - k);
      v.ph += f / SR; v.ph -= floorf(v.ph);
      float x;
      switch (v.wave) {
        case W_SINE: x = sinf(v.ph * 6.2831853f); break;
        case W_TRI: x = 4 * fabsf(v.ph - 0.5f) - 1; break;
        case W_BELL: v.ph2 += f * 2.76f / SR; v.ph2 -= floorf(v.ph2);
          x = sinf(v.ph * 6.2831853f) * 0.7f + sinf(v.ph2 * 6.2831853f) * 0.3f * (1 - k); break;
        default: {
          float a = f / SR * 6.28f; if (a > 1) a = 1;
          v.lp += (nrand() - v.lp) * a; x = v.lp * 2.0f;
        }
      }
      acc += x * env * v.vol;
      v.t += 1.0f / SR;
    }
    // ambient pad
    float padT = g_mute ? 0.0f : g_padTarget + g_swell * 0.6f;
    g_padVol += (padT - g_padVol) * 0.00003f;
    g_padT += 1.0f / SR;
    if (g_padT >= 36.0f * 7.0f) g_padT -= 36.0f * 7.0f;  // wrap: 7 rounds of 4 chords x 9 s, exactly 8 LFO turns, so a float clock stays precise
    if (g_padVol > 0.0005f) {
      float cyc = g_padT / 9.0f;
      int ci = ((int)cyc) & 3, cn = (ci + 1) & 3;
      float fr = cyc - floorf(cyc);
      float xf = smooth01((fr - 0.8f) / 0.2f);
      float p = 0;
      for (int i = 0; i < 4; i++) {
        float fa = chords[ci][i] * (1 - xf) + chords[cn][i] * xf;
        for (int d = 0; d < 2; d++) {
          float& ph = g_padPh[i * 2 + d];
          ph += fa * (d ? 1.004f : 0.997f) * (1 + g_swell) / SR; ph -= floorf(ph);
          p += 4 * fabsf(ph - 0.5f) - 1;
        }
      }
      float lfo = 0.5f + 0.5f * sinf(g_padT * (6.2831853f * 8.0f / 252.0f));
      g_padLp += (p - g_padLp) * (0.02f + 0.03f * lfo + 0.05f * g_swell);
      acc += g_padLp * 0.045f * g_padVol;
    }
    float wet = reverb(acc);
    acc = acc * 0.8f + wet * 0.55f;
    acc *= g_master;
    acc = acc / (1 + fabsf(acc));
    out[s] = (short)(acc * 30000);
  }
  LeaveCriticalSection(&g_acs);
}

static DWORD WINAPI audioThread(LPVOID) {
  WAVEFORMATEX wf = {WAVE_FORMAT_PCM, 1, SR, SR * 2, 2, 16, 0};
  HANDLE ev = CreateEventA(0, FALSE, FALSE, 0);
  HWAVEOUT wo;
  if (waveOutOpen(&wo, WAVE_MAPPER, &wf, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) return 0;
  const int NB = 4, LEN = 1024;
  static short buf[NB][LEN];
  static WAVEHDR hdr[NB];
  for (int i = 0; i < NB; i++) {
    hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = LEN * 2;
    waveOutPrepareHeader(wo, &hdr[i], sizeof(WAVEHDR));
    mixAudio(buf[i], LEN);
    waveOutWrite(wo, &hdr[i], sizeof(WAVEHDR));
  }
  for (;;) {
    WaitForSingleObject(ev, 20);
    for (int i = 0; i < NB; i++)
      if (hdr[i].dwFlags & WHDR_DONE) { mixAudio(buf[i], LEN); waveOutWrite(wo, &hdr[i], sizeof(WAVEHDR)); }
  }
}

static void audioInit() {
  InitializeCriticalSection(&g_acs);
  CreateThread(0, 0, audioThread, 0, 0, 0);
}
