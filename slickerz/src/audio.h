// Tiny crunchy synth over waveOut: sine / square / saw / filtered-noise voices with pitch glides and decay, a
// procedural cop-show funk loop that thickens with the action, and a bit-crusher (sample-and-hold + 6-bit) on the mix.
#pragma once
#include <mmsystem.h>

enum { W_SINE, W_SQUARE, W_NOISE, W_TRI, W_SAW };
struct Voice { float f0, f1, dur, t, vol, ph, lp; int wave; bool on; };
static Voice g_voices[40];
static Voice g_mvoices[20];
static CRITICAL_SECTION g_acs;
static const int SR = 44100;
static uint32_t g_noise = 0x1234567;
static volatile float g_musicI = 0.2f;   // 0..1 how busy the music is, <0 = silent
static volatile float g_sfxVol = 1.0f, g_musVol = 1.0f;

static void startVoice(Voice* pool, int n, float f0, float f1, float dur, float vol, int wave, float delay) {
  int pick = 0; float oldest = -1;
  for (int i = 0; i < n; i++) {
    if (!pool[i].on) { pick = i; break; }
    float age = pool[i].t / pool[i].dur;
    if (age > oldest) { oldest = age; pick = i; }
  }
  pool[pick] = {f0, f1, dur, -delay, vol, 0, 0, wave, true};
}
static void sfx(float f0, float f1, float dur, float vol, int wave, float delay = 0) {
  EnterCriticalSection(&g_acs);
  startVoice(g_voices, 40, f0, f1, dur, vol, wave, delay);
  LeaveCriticalSection(&g_acs);
}

static inline float renderVoice(Voice& v) {
  if (!v.on) return 0;
  if (v.t < 0) { v.t += 1.0f / SR; return 0; }
  float k = v.t / v.dur;
  if (k >= 1) { v.on = false; return 0; }
  float f = v.f0 * powf(v.f1 / v.f0, k);
  float env = (v.t < 0.003f ? v.t / 0.003f : 1.0f) * (1 - k) * (1 - k);
  v.ph += f / SR; v.ph -= floorf(v.ph);
  float x;
  switch (v.wave) {
    case W_SINE: x = sinf(v.ph * 6.2831853f); break;
    case W_SQUARE: x = v.ph < 0.5f ? 0.6f : -0.6f; break;
    case W_TRI: x = 4 * fabsf(v.ph - 0.5f) - 1; break;
    case W_SAW: x = (2 * v.ph - 1) * 0.6f; break;
    default: {
      g_noise ^= g_noise << 13; g_noise ^= g_noise >> 17; g_noise ^= g_noise << 5;
      float w = (g_noise >> 8) * (2.0f / 16777216.0f) - 1;
      float a = f / SR * 6.28f; if (a > 1) a = 1;
      v.lp += (w - v.lp) * a; x = v.lp * 2.0f;
    }
  }
  v.t += 1.0f / SR;
  return x * env * v.vol;
}

// ---- music: 16-step bars, A minor, i - VII - VI - VII with a second section, procedural lead phrases.
static float midiHz(float m) { return 440.0f * powf(2.0f, (m - 69) / 12.0f); }
static double g_mPos = 0;
static int g_mStep = -1;
static uint32_t g_mRng = 777;
static int g_lead[32];
static void musicStep(int step) {
  float I = g_musicI;
  if (I < 0) return;
  int s = step & 15, bar = (step >> 4);
  static const int rootsA[4] = {33, 31, 29, 31}, rootsB[4] = {33, 36, 31, 28};
  bool secB = ((bar >> 3) & 1) && I > 0.5f;
  int root = secB ? rootsB[bar & 3] : rootsA[bar & 3];
  if ((step & 31) == 0) {  // new two-bar lead phrase
    static const int pent[7] = {0, 3, 5, 7, 10, 12, 15};
    g_mRng = g_mRng * 1664525u + 1013904223u + (uint32_t)bar;
    uint32_t r = g_mRng;
    for (int i = 0; i < 32; i++) {
      r = r * 1103515245u + 12345u;
      g_lead[i] = ((r >> 16) % 100) < 42 ? pent[(r >> 8) % 7] : -1;
      if (i & 1) g_lead[i] = ((r >> 20) % 100) < 25 ? g_lead[i] : -1;
    }
  }
  Voice* M = g_mvoices;
  const int N = 20;
  float sp = 60.0f / 116 / 4;
  // drums
  bool kick = s == 0 || s == 7 || s == 8 || (I > 0.4f && s == 14) || (I > 0.75f && s == 3);
  if (kick) { startVoice(M, N, 140, 38, 0.2f, 0.75f, W_SINE, 0); startVoice(M, N, 400, 60, 0.03f, 0.25f, W_NOISE, 0); }
  if (s == 4 || s == 12 || (I > 0.7f && s == 15)) startVoice(M, N, 3200, 1400, 0.14f, 0.32f, W_NOISE, 0);
  if (I > 0.08f && ((s & 1) == 0 || I > 0.55f)) startVoice(M, N, 9000, 7000, (s & 3) == 2 ? 0.07f : 0.03f, (s & 1) ? 0.06f : 0.1f, W_NOISE, 0);
  // bass
  static const int bass[16] = {0, -1, 0, 12, -1, 0, 7, -1, 0, -1, 12, 10, -1, 7, -1, 5};
  if (bass[s] >= 0 && I > 0.0f) startVoice(M, N, midiHz((float)(root + bass[s])), midiHz((float)(root + bass[s])) * 0.98f, sp * 1.7f, 0.3f, W_SQUARE, 0);
  // stabs: minor chord on the off-beat
  if (I > 0.3f && (s == 2 || s == 10)) {
    int ch[3] = {root + 24, root + 27, root + 31};
    for (int i = 0; i < 3; i++) startVoice(M, N, midiHz((float)ch[i]), midiHz((float)ch[i]), sp * 1.2f, 0.06f, W_SAW, 0);
  }
  // lead
  int ln = g_lead[step & 31];
  if (I > 0.5f && ln >= 0) startVoice(M, N, midiHz((float)(33 + 36 + ln)), midiHz((float)(33 + 36 + ln)), sp * 2.2f, 0.07f, W_SQUARE, 0);
  if (I > 0.85f && (s & 3) == 0) startVoice(M, N, midiHz((float)(root + 48)), midiHz((float)(root + 47)), sp * 0.9f, 0.04f, W_SQUARE, 0);
}

static float g_hold = 0;
static int g_holdN = 0;
static void mixAudio(short* out, int n) {
  EnterCriticalSection(&g_acs);
  double stepLen = SR * 60.0 / 116 / 4;
  for (int s = 0; s < n; s++) {
    g_mPos += 1;
    if (g_mStep < 0 || g_mPos >= stepLen) { g_mPos = 0; g_mStep++; musicStep(g_mStep); }
    float a = 0, m = 0;
    for (auto& v : g_voices) a += renderVoice(v);
    for (auto& v : g_mvoices) m += renderVoice(v);
    float acc = a * g_sfxVol + m * 0.55f * g_musVol;
    acc = acc / (1 + fabsf(acc));
    // bit-crush: hold every 3rd sample (~14.7 kHz) and quantise to 6 bits
    if (g_holdN-- <= 0) { g_holdN = 2; g_hold = floorf(acc * 32.0f + 0.5f) / 32.0f; }
    out[s] = (short)(g_hold * 29000);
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
