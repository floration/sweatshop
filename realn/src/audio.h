// Tiny synth over waveOut: one-shot voices (sine / tri / saw / square / filtered noise) with pitch glides, a short
// room echo, and a generative score (pads, bass, plucked arpeggios, drums when a boss is near) that changes key and
// scale with the zone you are in.
#pragma once
#include <mmsystem.h>

enum { W_SINE, W_TRI, W_SAW, W_NOISE, W_SQUARE };
struct Voice { float f0, f1, dur, t, vol, ph, lp, atk; int wave; bool on, music; };
static const int NVOICE = 64;
static Voice g_voices[NVOICE];
static CRITICAL_SECTION g_acs;
static const int SR = 44100;
static uint32_t g_noise = 0x1234567;
static float g_sfxVol = 0.8f, g_musVol = 0.55f;
static volatile int g_mood = 0;        // 0 title, 1 haven, 2+biome (2..9), 10+dungeon type
static volatile float g_tension = 0;   // 0 calm .. 1 boss fight

static void voiceAdd(float f0, float f1, float dur, float vol, int wave, float atk, bool music) {
  int pick = 0; float oldest = -1;
  for (int i = 0; i < NVOICE; i++) {
    if (!g_voices[i].on) { pick = i; oldest = 2; break; }
    float age = g_voices[i].t / g_voices[i].dur + (g_voices[i].music ? 0.3f : 0);
    if (age > oldest) { oldest = age; pick = i; }
  }
  g_voices[pick] = {f0, f1, dur, 0, vol, 0, 0, atk, wave, true, music};
}
static void sfx(float f0, float f1, float dur, float vol, int wave, float atk = 0.004f) {
  EnterCriticalSection(&g_acs);
  voiceAdd(f0, f1, dur, vol, wave, atk, false);
  LeaveCriticalSection(&g_acs);
}

static inline float nrand() {
  g_noise ^= g_noise << 13; g_noise ^= g_noise >> 17; g_noise ^= g_noise << 5;
  return (g_noise >> 8) * (2.0f / 16777216.0f) - 1;
}

// ---- generative music ----
static const int SC_MINOR[7] = {0, 2, 3, 5, 7, 8, 10}, SC_DORIAN[7] = {0, 2, 3, 5, 7, 9, 10}, SC_MAJOR[7] = {0, 2, 4, 5, 7, 9, 11},
                 SC_LYDIAN[7] = {0, 2, 4, 6, 7, 9, 11}, SC_PHRYG[7] = {0, 1, 3, 5, 7, 8, 10};
static double g_musT = 0;
static int g_step = 0;
static inline float semis(int s) { return powf(2.0f, s / 12.0f); }
static void musicMood(int mood, int& root, const int*& sc, int prog[4], float& bpm, int& wave) {
  static const int P1[4] = {0, 5, 3, 4}, P2[4] = {0, 3, 5, 4}, P3[4] = {0, 6, 5, 4}, P4[4] = {0, 4, 5, 3};
  const int* p = P1; root = 0; sc = SC_DORIAN; bpm = 84; wave = W_TRI;
  switch (mood) {
    case 0: root = 2; sc = SC_LYDIAN; p = P4; bpm = 70; break;           // title
    case 1: root = 7; sc = SC_MAJOR; p = P4; bpm = 76; break;            // haven
    case 2: root = 5; sc = SC_MAJOR; p = P1; bpm = 88; break;            // shore
    case 3: root = 0; sc = SC_MAJOR; p = P2; bpm = 92; break;            // meadow
    case 4: root = 3; sc = SC_DORIAN; p = P2; bpm = 80; break;           // marsh
    case 5: root = 2; sc = SC_DORIAN; p = P1; bpm = 86; break;           // forest
    case 6: root = 4; sc = SC_PHRYG; p = P3; bpm = 90; wave = W_SAW; break;  // desert
    case 7: root = 9; sc = SC_MINOR; p = P2; bpm = 74; wave = W_SINE; break; // tundra
    case 8: root = 1; sc = SC_MINOR; p = P3; bpm = 96; break;            // badlands
    case 9: root = 6; sc = SC_PHRYG; p = P1; bpm = 104; wave = W_SAW; break; // ashlands
    default: root = 10 + (mood - 10) * 3; sc = mood == 13 ? SC_PHRYG : SC_MINOR; p = P3; bpm = 96; wave = W_SQUARE; break;
  }
  for (int i = 0; i < 4; i++) prog[i] = p[i];
}
static void musicStep(int s) {
  int root, prog[4], wave; const int* sc; float bpm;
  musicMood(g_mood, root, sc, prog, bpm, wave);
  int bar = s / 16, st = s % 16;
  int deg = prog[bar % 4];
  auto note = [&](int d, int oct) { int o = d / 7 + (d < 0 ? -1 : 0); int dd = ((d % 7) + 7) % 7; return 110.0f * semis(root + sc[dd] + 12 * (o + oct)); };
  float mv = g_musVol;
  if (mv <= 0.001f) return;
  float tens = g_tension;
  if (st == 0) {
    for (int k = 0; k < 3; k++) voiceAdd(note(deg + k * 2, 1), note(deg + k * 2, 1), 60.0f / bpm * 4.4f, 0.028f * mv, W_SINE, 0.5f, true);
    voiceAdd(note(deg, -1), note(deg, -1), 60.0f / bpm * 1.6f, 0.11f * mv, W_TRI, 0.01f, true);
  }
  if (st == 8 || (tens > 0.5f && (st == 6 || st == 14))) voiceAdd(note(deg, -1), note(deg, -1), 60.0f / bpm * 0.8f, 0.09f * mv, W_TRI, 0.01f, true);
  uint32_t h = hash3(s, g_mood, 77);
  bool play = (st % 2 == 0 && (h & 3) != 0) || (tens > 0.5f && (h & 7) == 1);
  if (play) {
    int tone = deg + ((h >> 3) % 3) * 2 + (((h >> 6) & 1) ? 7 : 0);
    float f = note(tone, 1);
    voiceAdd(f, f, 0.38f, (wave == W_SAW ? 0.022f : wave == W_SQUARE ? 0.02f : 0.045f) * mv, wave, 0.005f, true);
  }
  if (tens > 0.3f) {
    if (st % 4 == 0) voiceAdd(140, 38, 0.16f, 0.32f * mv * tens, W_SINE, 0.001f, true);
    if (st % 2 == 1) voiceAdd(7000, 7000, 0.05f, 0.025f * mv * tens, W_NOISE, 0.001f, true);
    if (st == 4 || st == 12) voiceAdd(1800, 1200, 0.14f, 0.08f * mv * tens, W_NOISE, 0.001f, true);
  }
}

static const int ECHO_N = SR;
static float g_echo[ECHO_N];
static int g_echoPos = 0;

static void mixAudio(short* out, int n) {
  EnterCriticalSection(&g_acs);
  for (int s = 0; s < n; s++) {
    {
      int root, prog[4], wave; const int* sc; float bpm;
      musicMood(g_mood, root, sc, prog, bpm, wave);
      if (g_tension > 0.5f) bpm *= 1.25f;
      double stepLen = 60.0 / bpm / 4.0;
      g_musT += 1.0 / SR;
      if (g_musT >= stepLen) { g_musT -= stepLen; musicStep(g_step++); }
    }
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
      acc += x * env * v.vol * (v.music ? 1.0f : g_sfxVol);
      v.t += 1.0f / SR;
    }
    int rp = g_echoPos - (int)(SR * 0.19f); if (rp < 0) rp += ECHO_N;
    float e = g_echo[rp];
    g_echo[g_echoPos] = acc * 0.4f + e * 0.3f;
    g_echoPos = (g_echoPos + 1) % ECHO_N;
    acc += e * 0.3f;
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
