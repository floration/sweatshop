// Tiny sample mixer over waveOut. Every sound is synthesised at startup.
#pragma once
#include "base.h"

enum { S_FIRE, S_HIT, S_BOOM, S_QUAKE, S_RAISE, S_DIE, S_CAST, S_JUMP, S_WHOOSH, S_BAA, S_PAINT, S_CHIME, S_LEVEL, S_COUNT };
static std::vector<float> SND[S_COUNT];
struct Voice { int id; float pos, rate, vol; };
static std::vector<Voice> g_voices;
static CRITICAL_SECTION g_audioCs;
static const int SR = 44100;
static float g_master = 0.6f;
static volatile bool g_audioQuit = false;

static void synth() {
  uint32_t s = 12345;
  auto nz = [&]() { return (xs32(s) >> 8) * (2.0f / 16777216.0f) - 1; };
  auto mk = [&](int id, float sec) { SND[id].assign((size_t)(sec * SR), 0.0f); return (int)SND[id].size(); };
  // fireball: whoosh + falling tone
  {
    int n = mk(S_FIRE, 0.28f); float lp = 0, ph = 0;
    for (int i = 0; i < n; i++) {
      float t = i / (float)SR, e = expf(-t * 14) * std::min(1.0f, t * 200);
      lp += (nz() - lp) * 0.25f;
      ph += (700 - 500 * t / 0.28f) / SR;
      SND[S_FIRE][i] = (lp * 0.7f + sinf(ph * 2 * PI) * 0.35f) * e;
    }
  }
  // hit: thump + crackle
  {
    int n = mk(S_HIT, 0.2f); float ph = 0;
    for (int i = 0; i < n; i++) {
      float t = i / (float)SR;
      ph += (140 - 300 * t) / SR;
      SND[S_HIT][i] = sinf(ph * 2 * PI) * expf(-t * 22) * 0.9f + nz() * expf(-t * 60) * 0.4f;
    }
  }
  // meteor impact
  {
    int n = mk(S_BOOM, 1.6f); float lp = 0, lp2 = 0, ph = 0;
    for (int i = 0; i < n; i++) {
      float t = i / (float)SR;
      lp += (nz() - lp) * 0.08f; lp2 += (lp - lp2) * 0.2f;
      ph += (60 - 25 * t) / SR;
      SND[S_BOOM][i] = (lp2 * 2.2f + sinf(ph * 2 * PI) * 0.8f) * expf(-t * 2.8f) * std::min(1.0f, t * 400);
    }
  }
  // earthquake rumble
  {
    int n = mk(S_QUAKE, 2.0f); float lp = 0, lp2 = 0;
    for (int i = 0; i < n; i++) {
      float t = i / (float)SR;
      lp += (nz() - lp) * 0.03f; lp2 += (lp - lp2) * 0.05f;
      float trem = 0.6f + 0.4f * sinf(t * 2 * PI * 9);
      float env = std::min(1.0f, t * 8) * (1 - sstep(1.2f, 2.0f, t));
      SND[S_QUAKE][i] = lp2 * 9 * trem * env + nz() * 0.06f * env;
    }
  }
  // land grind (raise / lower, retriggered while held)
  {
    int n = mk(S_RAISE, 0.22f); float lp = 0;
    for (int i = 0; i < n; i++) {
      float t = i / (float)SR;
      lp += (nz() - lp) * 0.06f;
      float sq = fmodf(t * 55, 1) < 0.5f ? 1.0f : -1.0f;
      float env = sinf(PI * t / 0.22f);
      SND[S_RAISE][i] = (lp * 2.5f + sq * 0.12f) * env * 0.7f;
    }
  }
  // death: falling saw
  {
    int n = mk(S_DIE, 0.9f); float ph = 0;
    for (int i = 0; i < n; i++) {
      float t = i / (float)SR;
      ph += (420 * expf(-t * 2.2f)) / SR;
      float saw = fmodf(ph, 1) * 2 - 1;
      SND[S_DIE][i] = saw * 0.35f * expf(-t * 2.5f);
    }
  }
  // spell cast shimmer
  {
    int n = mk(S_CAST, 0.5f); float p1 = 0, p2 = 0;
    for (int i = 0; i < n; i++) {
      float t = i / (float)SR;
      p1 += (880 + 40 * sinf(t * 40)) / SR; p2 += (1320 + 60 * sinf(t * 33)) / SR;
      SND[S_CAST][i] = (sinf(p1 * 2 * PI) + 0.6f * sinf(p2 * 2 * PI)) * 0.25f * expf(-t * 6) * std::min(1.0f, t * 100);
    }
  }
  // jump puff
  {
    int n = mk(S_JUMP, 0.3f); float lp = 0;
    for (int i = 0; i < n; i++) {
      float t = i / (float)SR;
      lp += (nz() - lp) * (0.05f + t * 0.5f);
      SND[S_JUMP][i] = lp * sinf(PI * t / 0.3f) * 1.2f;
    }
  }
  // sheep: nasal bleat, a buzzy tone with a fast wobble
  {
    int n = mk(S_BAA, 0.55f); float ph = 0, lp = 0;
    for (int i = 0; i < n; i++) {
      float t = i / (float)SR;
      float f = 320 + 30 * sinf(t * 2 * PI * 22) - 60 * t;
      ph += f / SR;
      float saw = fmodf(ph, 1) * 2 - 1;
      lp += (saw - lp) * 0.35f;
      float env = std::min(1.0f, t * 30) * (1 - sstep(0.3f, 0.55f, t));
      SND[S_BAA][i] = lp * 0.5f * env * (0.7f + 0.3f * sinf(t * 2 * PI * 22));
    }
  }
  // paint splat
  {
    int n = mk(S_PAINT, 0.18f); float lp = 0, ph = 0;
    for (int i = 0; i < n; i++) {
      float t = i / (float)SR;
      lp += (nz() - lp) * 0.4f;
      ph += (900 - 3000 * t) / SR;
      SND[S_PAINT][i] = (lp * 0.5f + sinf(ph * 2 * PI) * 0.4f) * expf(-t * 25);
    }
  }
  // mana ball delivered: bright two-note chime
  {
    int n = mk(S_CHIME, 0.5f); float p1 = 0, p2 = 0;
    for (int i = 0; i < n; i++) {
      float t = i / (float)SR;
      p1 += 1047.0f / SR; p2 += (t < 0.08f ? 0 : 1568.0f) / SR;
      SND[S_CHIME][i] = (sinf(p1 * 2 * PI) * expf(-t * 9) + sinf(p2 * 2 * PI) * expf(-(t - 0.08f) * 7) * (t > 0.08f)) * 0.3f;
    }
  }
  // level up: rising arpeggio
  {
    int n = mk(S_LEVEL, 1.0f); float ph = 0;
    const float notes[5] = {523, 659, 784, 1047, 1319};
    for (int i = 0; i < n; i++) {
      float t = i / (float)SR;
      int k = std::min(4, (int)(t / 0.12f));
      ph += notes[k] / SR;
      float tri = fabsf(fmodf(ph, 1) * 4 - 2) - 1;
      SND[S_LEVEL][i] = tri * 0.3f * expf(-(t - k * 0.12f) * 5) * (1 - sstep(0.8f, 1.0f, t));
    }
  }
  // meteor falling whistle
  {
    int n = mk(S_WHOOSH, 1.0f); float lp = 0, ph = 0;
    for (int i = 0; i < n; i++) {
      float t = i / (float)SR;
      lp += (nz() - lp) * 0.15f;
      ph += (1400 - 1000 * t) / SR;
      SND[S_WHOOSH][i] = (lp * 0.6f + sinf(ph * 2 * PI) * 0.15f) * std::min(1.0f, t * 3) * (1 - sstep(0.85f, 1.0f, t));
    }
  }
}

static void playSnd(int id, float vol, float pitch = 1.0f) {
  if (vol < 0.01f) return;
  EnterCriticalSection(&g_audioCs);
  if (g_voices.size() < 48) g_voices.push_back({id, 0, pitch, vol});
  LeaveCriticalSection(&g_audioCs);
}

static void mix(int16_t* out, int n) {
  static std::vector<float> acc;
  acc.assign(n, 0.0f);
  EnterCriticalSection(&g_audioCs);
  for (size_t vi = 0; vi < g_voices.size();) {
    Voice& v = g_voices[vi];
    const std::vector<float>& s = SND[v.id];
    for (int i = 0; i < n; i++) {
      size_t p = (size_t)v.pos;
      if (p + 1 >= s.size()) { v.pos = 1e30f; break; }
      float f = v.pos - p;
      acc[i] += (s[p] + (s[p + 1] - s[p]) * f) * v.vol;
      v.pos += v.rate;
    }
    if (v.pos >= (float)s.size() - 1) { g_voices[vi] = g_voices.back(); g_voices.pop_back(); }
    else vi++;
  }
  LeaveCriticalSection(&g_audioCs);
  for (int i = 0; i < n; i++) {
    float x = acc[i] * g_master;
    x = x / (1 + fabsf(x) * 0.5f);  // soft clip
    out[i] = (int16_t)clampf(x * 30000, -32767, 32767);
  }
}

static DWORD WINAPI audioThread(LPVOID) {
  HANDLE ev = CreateEventA(0, FALSE, FALSE, 0);
  WAVEFORMATEX wf = {};
  wf.wFormatTag = WAVE_FORMAT_PCM; wf.nChannels = 1; wf.nSamplesPerSec = SR; wf.wBitsPerSample = 16;
  wf.nBlockAlign = 2; wf.nAvgBytesPerSec = SR * 2;
  HWAVEOUT wo;
  if (waveOutOpen(&wo, WAVE_MAPPER, &wf, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) return 0;
  const int NB = 4, LEN = 1024;
  static int16_t buf[NB][LEN];
  WAVEHDR hdr[NB] = {};
  for (int i = 0; i < NB; i++) {
    hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = LEN * 2;
    mix(buf[i], LEN);
    waveOutPrepareHeader(wo, &hdr[i], sizeof(WAVEHDR));
    waveOutWrite(wo, &hdr[i], sizeof(WAVEHDR));
  }
  while (!g_audioQuit) {
    WaitForSingleObject(ev, 50);
    for (int i = 0; i < NB; i++)
      if (!g_audioQuit && (hdr[i].dwFlags & WHDR_DONE)) { mix(buf[i], LEN); waveOutWrite(wo, &hdr[i], sizeof(WAVEHDR)); }
  }
  waveOutReset(wo);
  for (int i = 0; i < NB; i++) waveOutUnprepareHeader(wo, &hdr[i], sizeof(WAVEHDR));
  waveOutClose(wo);
  return 0;
}

static HANDLE g_audioThread = 0;
static void audioInit() {
  InitializeCriticalSection(&g_audioCs);
  synth();
  g_audioThread = CreateThread(0, 0, audioThread, 0, 0, 0);
}
static void audioShutdown() {
  g_audioQuit = true;
  if (g_audioThread) WaitForSingleObject(g_audioThread, 500);
}
