// Tiny synth over waveOut: one-shot voices (sine / triangle / square / noise) with pitch glides, a short room echo,
// and a little looping chip tune for the menus (bass + arpeggio + a melody over a four-chord loop).
#pragma once
#include <mmsystem.h>

enum { W_SINE, W_TRI, W_SQUARE, W_NOISE, W_SAW };
struct Voice { float f0, f1, dur, t, vol, ph, lp, atk; int wave; bool on; };
static Voice g_voices[40];
static CRITICAL_SECTION g_acs;
static const int SR = 44100;
static uint32_t g_noise = 0x1234567;
static volatile bool g_music = false;
static float g_musicVol = 0;
static float g_master = 0.7f;

static void sfx(float f0, float f1, float dur, float vol, int wave, float atk = 0.003f) {
  EnterCriticalSection(&g_acs);
  int pick = 0; float oldest = -1;
  for (int i = 0; i < 40; i++) {
    if (!g_voices[i].on) { pick = i; break; }
    float age = g_voices[i].t / g_voices[i].dur;
    if (age > oldest) { oldest = age; pick = i; }
  }
  g_voices[pick] = {f0, f1, dur, 0, vol, 0, 0, atk, wave, true};
  LeaveCriticalSection(&g_acs);
}
static inline float midiF(float n) { return 440.0f * powf(2.0f, (n - 69) / 12.0f); }
static void note(float n, float dur, float vol, int wave = W_SQUARE) { sfx(midiF(n), midiF(n), dur, vol, wave); }

// common sounds
static void sClick() { sfx(1200, 900, 0.04f, 0.18f, W_SQUARE); }
static void sTick() { sfx(1800, 1800, 0.02f, 0.10f, W_SQUARE); }
static void sGood() { sfx(880, 1320, 0.09f, 0.22f, W_SQUARE); sfx(1320, 1760, 0.12f, 0.12f, W_TRI); }
static void sBad() { sfx(220, 110, 0.25f, 0.3f, W_SQUARE); }
static void sCoin() { sfx(988, 988, 0.06f, 0.2f, W_SQUARE); sfx(1319, 1319, 0.25f, 0.18f, W_SQUARE, 0.06f); }
static void sBoom() { sfx(900, 40, 0.7f, 0.9f, W_NOISE); sfx(120, 30, 0.6f, 0.5f, W_SINE); }
static void sPop() { sfx(500, 1400, 0.07f, 0.25f, W_SINE); }
static void sFlip() { sfx(2400, 600, 0.05f, 0.12f, W_NOISE); }
static void jingle(const int* notes, int n, float step, int wave = W_SQUARE) {
  // notes are played by a tiny scheduler in the mixer
  extern void scheduleNotes(const int*, int, float, int);
  scheduleNotes(notes, n, step, wave);
}
static void jWin() { static const int n[] = {72, 76, 79, 84, 0, 84}; jingle(n, 6, 0.09f); }
static void jLose() { static const int n[] = {67, 63, 60, 55}; jingle(n, 4, 0.16f, W_TRI); }
static void jClear() { static const int n[] = {67, 72, 76, 79, 76, 79, 84}; jingle(n, 7, 0.08f); }

static inline float nrand() {
  g_noise ^= g_noise << 13; g_noise ^= g_noise >> 17; g_noise ^= g_noise << 5;
  return (g_noise >> 8) * (2.0f / 16777216.0f) - 1;
}

// note scheduler (for jingles)
struct Sched { int notes[16]; int n, i, wave; float step, t; bool on; };
static Sched g_sched;
void scheduleNotes(const int* notes, int n, float step, int wave) {
  EnterCriticalSection(&g_acs);
  if (n > 16) n = 16;
  memcpy(g_sched.notes, notes, n * sizeof(int));
  g_sched.n = n; g_sched.i = 0; g_sched.step = step; g_sched.t = 0; g_sched.wave = wave; g_sched.on = true;
  LeaveCriticalSection(&g_acs);
}

static void startVoiceLocked(float f, float dur, float vol, int wave) {
  int pick = 0; float oldest = -1;
  for (int i = 0; i < 40; i++) {
    if (!g_voices[i].on) { pick = i; break; }
    float age = g_voices[i].t / g_voices[i].dur;
    if (age > oldest) { oldest = age; pick = i; }
  }
  g_voices[pick] = {f, f, dur, 0, vol, 0, 0, 0.004f, wave, true};
}

// menu music: 8th-note sequencer
static float g_mt = 0; static int g_mstep = 0;
static void musicStep() {
  static const int chords[4][3] = {{60, 64, 67}, {57, 60, 64}, {65, 69, 72}, {67, 71, 74}};  // C Am F G
  static const int mel[32] = {76, 0, 79, 76, 74, 0, 72, 0, 72, 0, 76, 72, 69, 0, 0, 0,
                              77, 0, 76, 74, 72, 0, 74, 0, 74, 0, 71, 72, 74, 0, 79, 0};
  int bar = (g_mstep / 8) % 4, s = g_mstep % 8;
  const int* ch = chords[bar];
  float v = g_musicVol;
  if (s % 2 == 0) startVoiceLocked(midiF(ch[0] - 24 + (s == 4 ? 12 : 0)), 0.2f, 0.16f * v, W_TRI);
  startVoiceLocked(midiF(ch[s % 3] + 12), 0.09f, 0.035f * v, W_SQUARE);
  int m = mel[g_mstep % 32];
  if (m) startVoiceLocked(midiF(m), 0.22f, 0.06f * v, W_SQUARE);
  if (s % 4 == 2) { int k = 0; for (; k < 40 && g_voices[k].on; k++); if (k < 40) g_voices[k] = {7000, 3000, 0.04f, 0, 0.05f * v, 0, 0, 0.001f, W_NOISE, true}; }
  g_mstep++;
}

static const int ECHO_N = SR;
static float g_echo[ECHO_N];
static int g_echoPos = 0;

static void mixAudio(short* out, int n) {
  EnterCriticalSection(&g_acs);
  for (int s = 0; s < n; s++) {
    // schedulers advance per sample
    if (g_sched.on) {
      g_sched.t -= 1.0f / SR;
      if (g_sched.t <= 0) {
        if (g_sched.i >= g_sched.n) g_sched.on = false;
        else {
          int nn = g_sched.notes[g_sched.i++];
          if (nn) startVoiceLocked(midiF(nn), g_sched.step * 1.8f, 0.17f, g_sched.wave);
          g_sched.t += g_sched.step;
        }
      }
    }
    g_musicVol += ((g_music ? 1.0f : 0.0f) - g_musicVol) * 0.0002f;
    if (g_musicVol > 0.01f) {
      g_mt -= 1.0f / SR;
      if (g_mt <= 0) { musicStep(); g_mt += 0.15f; }
    }
    float acc = 0;
    for (auto& v : g_voices) {
      if (!v.on) continue;
      float k = v.t / v.dur;
      if (k >= 1) { v.on = false; continue; }
      float f = v.f0 * powf(v.f1 / v.f0, k);
      float env = (v.t < v.atk ? v.t / v.atk : 1.0f) * (1 - k) * (1 - k * 0.5f);
      v.ph += f / SR; v.ph -= floorf(v.ph);
      float x;
      switch (v.wave) {
        case W_SINE: x = sinf(v.ph * 6.2831853f); break;
        case W_TRI: x = 4 * fabsf(v.ph - 0.5f) - 1; break;
        case W_SAW: x = (v.ph * 2 - 1) * 0.6f; break;
        case W_SQUARE: x = v.ph < 0.5f ? 0.5f : -0.5f; break;
        default: {
          float w = nrand();
          float a = f / SR * 6.28f; if (a > 1) a = 1;
          v.lp += (w - v.lp) * a; x = v.lp * 2.0f;
        }
      }
      acc += x * env * v.vol;
      v.t += 1.0f / SR;
    }
    int rp = g_echoPos - (int)(SR * 0.16f); if (rp < 0) rp += ECHO_N;
    float e = g_echo[rp];
    g_echo[g_echoPos] = acc * 0.4f + e * 0.3f;
    g_echoPos = (g_echoPos + 1) % ECHO_N;
    acc += e * 0.3f;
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
  const int NB = 4, LEN = 768;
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
