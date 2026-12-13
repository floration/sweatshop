// Tiny synth over waveOut: one-shot voices (sine / tri / saw / filtered noise) with pitch glides, a continuous dread
// drone whose loudness follows the danger level, and a feedback echo that gives everything a cold, empty room.
#pragma once
#include <mmsystem.h>

enum { W_SINE, W_TRI, W_SAW, W_NOISE, W_SQUARE };
struct Voice { float f0, f1, dur, t, vol, ph, lp, pan, atk; int wave; bool on; };
static Voice g_voices[48];
static CRITICAL_SECTION g_acs;
static const int SR = 44100;
static uint32_t g_noise = 0x1234567;
static volatile float g_droneVol = 0, g_droneTarget = 0, g_dronePitch = 1;
static float g_master = 0.8f;

static void sfx(float f0, float f1, float dur, float vol, int wave, float atk = 0.004f) {
  EnterCriticalSection(&g_acs);
  int pick = 0; float oldest = -1;
  for (int i = 0; i < 48; i++) {
    if (!g_voices[i].on) { pick = i; break; }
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

static const int ECHO_N = SR * 2;
static float g_echo[ECHO_N];
static int g_echoPos = 0;
static float g_dph[4], g_dlp = 0, g_dlp2 = 0, g_dnoise = 0;

static void mixAudio(short* out, int n) {
  EnterCriticalSection(&g_acs);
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
    // drone: detuned low saws through a slow wobbling low-pass, plus breathy noise
    g_droneVol += (g_droneTarget - g_droneVol) * 0.00005f;
    if (g_droneVol > 0.001f) {
      static const float df[4] = {41.2f, 41.9f, 61.7f, 82.0f};
      float d = 0;
      for (int i = 0; i < 4; i++) { g_dph[i] += df[i] * g_dronePitch / SR; g_dph[i] -= floorf(g_dph[i]); d += g_dph[i] * 2 - 1; }
      static float lfo = 0; lfo += 0.13f / SR; if (lfo > 1) lfo -= 1;
      float cut = 0.006f + 0.004f * sinf(lfo * 6.2831853f) + g_droneVol * 0.01f;
      g_dlp += (d - g_dlp) * cut; g_dlp2 += (g_dlp - g_dlp2) * cut;
      g_dnoise += (nrand() - g_dnoise) * 0.02f;
      acc += (g_dlp2 * 0.5f + g_dnoise * 0.6f * g_droneVol) * g_droneVol;
    }
    // echo
    int rp = g_echoPos - (int)(SR * 0.27f); if (rp < 0) rp += ECHO_N;
    float e = g_echo[rp];
    g_echo[g_echoPos] = acc * 0.5f + e * 0.42f;
    g_echoPos = (g_echoPos + 1) % ECHO_N;
    acc += e * 0.45f;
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
