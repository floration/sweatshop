// Tiny synth over waveOut: a handful of voices (sine / square / filtered noise) with pitch glides and decay.
#pragma once
#include <mmsystem.h>

enum { W_SINE, W_SQUARE, W_NOISE, W_TRI };
struct Voice { float f0, f1, dur, t, vol, ph, lp; int wave; bool on; };
static Voice g_voices[32];
static CRITICAL_SECTION g_acs;
static bool g_audioOn = false;
static const int SR = 44100;
static uint32_t g_noise = 0x1234567;

static void sfx(float f0, float f1, float dur, float vol, int wave) {
  if (!g_audioOn) return;
  EnterCriticalSection(&g_acs);
  int pick = 0; float oldest = -1;
  for (int i = 0; i < 32; i++) {
    if (!g_voices[i].on) { pick = i; break; }
    float age = g_voices[i].t / g_voices[i].dur;
    if (age > oldest) { oldest = age; pick = i; }
  }
  g_voices[pick] = {f0, f1, dur, 0, vol, 0, 0, wave, true};
  LeaveCriticalSection(&g_acs);
}

static void mixAudio(short* out, int n) {
  EnterCriticalSection(&g_acs);
  for (int s = 0; s < n; s++) {
    float acc = 0;
    for (auto& v : g_voices) {
      if (!v.on) continue;
      float k = v.t / v.dur;
      if (k >= 1) { v.on = false; continue; }
      float f = v.f0 * powf(v.f1 / v.f0, k);
      float env = (v.t < 0.003f ? v.t / 0.003f : 1.0f) * (1 - k) * (1 - k);
      v.ph += f / SR; v.ph -= floorf(v.ph);
      float x;
      switch (v.wave) {
        case W_SINE: x = sinf(v.ph * 6.2831853f); break;
        case W_SQUARE: x = v.ph < 0.5f ? 0.6f : -0.6f; break;
        case W_TRI: x = 4 * fabsf(v.ph - 0.5f) - 1; break;
        default: {
          g_noise ^= g_noise << 13; g_noise ^= g_noise >> 17; g_noise ^= g_noise << 5;
          float w = (g_noise >> 8) * (2.0f / 16777216.0f) - 1;
          float a = f / SR * 6.28f; if (a > 1) a = 1;
          v.lp += (w - v.lp) * a; x = v.lp * 2.0f;
        }
      }
      acc += x * env * v.vol;
      v.t += 1.0f / SR;
    }
    acc = acc / (1 + fabsf(acc));
    out[s] = (short)(acc * 26000);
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
  g_audioOn = true;
  CreateThread(0, 0, audioThread, 0, 0, 0);
}
