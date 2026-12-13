// Tiny synth over waveOut: one-shot voices with pitch glides, continuous ride noise (wind, rail rumble, wheel screech,
// booster hum) driven by the game, and a little procedural carnival-pop band (bass, arp, drums) whose key follows the
// biome and whose busyness follows your speed.
#pragma once
#include <mmsystem.h>

enum { W_SINE, W_TRI, W_SAW, W_NOISE, W_SQUARE, W_VOX };
struct Voice { float f0, f1, dur, t, vol, ph, lp, atk; int wave; bool on; };
static const int NVOICE = 64;
static Voice g_voices[NVOICE];
static CRITICAL_SECTION g_acs;
static const int SR = 44100;
static uint32_t g_noise = 0x1234567;
// game -> audio (written by the game thread, read by the mixer; races are harmless)
static volatile float g_aWind = 0, g_aRumble = 0, g_aScreech = 0, g_aBoost = 0, g_aMusic = 1, g_aInt = 0, g_aMaster = 0.85f;
static volatile int g_aKey = 0, g_aMinor = 0;

static void voiceStart(float f0, float f1, float dur, float vol, int wave, float atk) {
  int pick = 0; float oldest = -1;
  for (int i = 0; i < NVOICE; i++) {
    if (!g_voices[i].on) { pick = i; break; }
    float age = g_voices[i].t / g_voices[i].dur;
    if (age > oldest) { oldest = age; pick = i; }
  }
  g_voices[pick] = {f0, f1, dur, 0, vol, 0, 0, atk, wave, true};
}
static void sfx(float f0, float f1, float dur, float vol, int wave, float atk = 0.004f) {
  EnterCriticalSection(&g_acs);
  voiceStart(f0, f1, dur, vol, wave, atk);
  LeaveCriticalSection(&g_acs);
}
static inline float nrand() {
  g_noise ^= g_noise << 13; g_noise ^= g_noise >> 17; g_noise ^= g_noise << 5;
  return (g_noise >> 8) * (2.0f / 16777216.0f) - 1;
}
static inline float midiHz(float n) { return 440.0f * powf(2.0f, (n - 69) / 12.0f); }

// ---- music ----
static int g_step = 0;
static double g_stepAcc = 0;
static int g_bar = 0;
static const int PROG_MAJ[4][3] = {{0, 4, 7}, {7, 11, 14}, {9, 12, 16}, {5, 9, 12}};    // I V vi IV
static const int PROG_MIN[4][3] = {{0, 3, 7}, {8, 12, 15}, {3, 7, 10}, {10, 14, 17}};   // i VI III VII
static void musicStep() {
  if (g_aMusic < 0.5f) return;
  int s = g_step & 15;
  if (s == 0) g_bar++;
  const int (*prog)[3] = g_aMinor ? PROG_MIN : PROG_MAJ;
  const int* ch = prog[(g_bar >> 1) & 3];
  float root = 45.0f + g_aKey;
  float in = g_aInt;
  // drums
  if (s % 4 == 0) voiceStart(150, 42, 0.16f, 0.55f, W_SINE, 0.001f);
  if (s == 4 || s == 12) voiceStart(1800, 900, 0.12f, 0.16f + 0.1f * in, W_NOISE, 0.001f);
  if (s % 2 == 1 && in > 0.15f) voiceStart(9000, 8000, 0.035f, 0.05f + 0.05f * in, W_NOISE, 0.001f);
  // bass: root on the beat, fifth on the and
  static const int bpat[16] = {1, 0, 1, 0, 2, 0, 1, 0, 1, 0, 1, 2, 0, 2, 1, 0};
  if (bpat[s]) {
    float n = root + ch[0] - 12 + (bpat[s] == 2 ? 7 : 0);
    voiceStart(midiHz(n), midiHz(n), 0.2f, 0.32f, W_TRI, 0.004f);
  }
  // arp, busier with speed
  bool play = in > 0.55f ? true : in > 0.25f ? (s % 2 == 0) : (s % 4 == 0);
  if (play) {
    static const int ord[8] = {0, 1, 2, 1, 0, 2, 1, 2};
    int k = ord[(s + g_bar) & 7];
    float n = root + 24 + ch[k] + ((s & 8) && in > 0.4f ? 12 : 0);
    voiceStart(midiHz(n), midiHz(n), 0.14f, 0.07f + 0.05f * in, W_SQUARE, 0.003f);
  }
  // lead stabs on the chord change
  if (s == 0 && (g_bar & 1) == 0)
    for (int k = 0; k < 3; k++) voiceStart(midiHz(root + 12 + ch[k]), midiHz(root + 12 + ch[k]), 0.9f, 0.05f, W_SAW, 0.02f);
}

static const int ECHO_N = SR;
static float g_echo[ECHO_N];
static int g_echoPos = 0;
static float g_wlp = 0, g_wlp2 = 0, g_rlp = 0, g_rlp2 = 0, g_sph = 0, g_bph = 0, g_slp = 0;
static float g_sWind = 0, g_sRumble = 0, g_sScreech = 0, g_sBoost = 0;

static void mixAudio(short* out, int n) {
  EnterCriticalSection(&g_acs);
  const double stepLen = SR * 60.0 / 132.0 / 4.0;
  for (int s = 0; s < n; s++) {
    g_stepAcc += 1;
    if (g_stepAcc >= stepLen) { g_stepAcc -= stepLen; musicStep(); g_step++; }
    float acc = 0, mus = 0;
    for (auto& v : g_voices) {
      if (!v.on) continue;
      float k = v.t / v.dur;
      if (k >= 1) { v.on = false; continue; }
      float f = v.f0 * powf(v.f1 / v.f0, k);
      float env = (v.t < v.atk ? v.t / v.atk : 1.0f) * (1 - k) * (1 - k);
      if (v.wave == W_VOX) { f *= 1 + 0.035f * sinf(v.t * 34); env = (v.t < v.atk ? v.t / v.atk : 1.0f) * (1 - k); }
      v.ph += f / SR; v.ph -= floorf(v.ph);
      float x;
      switch (v.wave) {
        case W_SINE: x = sinf(v.ph * TAU); break;
        case W_TRI: x = 4 * fabsf(v.ph - 0.5f) - 1; break;
        case W_SAW: x = (v.ph * 2 - 1) * 0.6f; break;
        case W_SQUARE: x = v.ph < 0.5f ? 0.5f : -0.5f; break;
        case W_VOX: x = sinf(v.ph * TAU + 1.3f * sinf(v.ph * TAU * 2)) * 0.7f; break;
        default: {
          float w = nrand();
          float a = f / SR * 6.28f; if (a > 1) a = 1;
          v.lp += (w - v.lp) * a; x = v.lp * 2.0f;
        }
      }
      acc += x * env * v.vol;
    }
    for (auto& v : g_voices) if (v.on) v.t += 1.0f / SR;
    // continuous ride layers
    g_sWind += (g_aWind - g_sWind) * 0.0004f;
    g_sRumble += (g_aRumble - g_sRumble) * 0.0008f;
    g_sScreech += (g_aScreech - g_sScreech) * 0.002f;
    g_sBoost += (g_aBoost - g_sBoost) * 0.001f;
    float nz = nrand();
    if (g_sWind > 0.001f) {
      float c = 0.02f + g_sWind * 0.18f;
      g_wlp += (nz - g_wlp) * c; g_wlp2 += (g_wlp - g_wlp2) * c;
      acc += (g_wlp - g_wlp2 * 0.6f) * g_sWind * 0.9f;
    }
    if (g_sRumble > 0.001f) {
      g_rlp += (nz - g_rlp) * 0.012f; g_rlp2 += (g_rlp - g_rlp2) * 0.012f;
      g_bph += (38 + g_sRumble * 40) / SR; g_bph -= floorf(g_bph);
      acc += (g_rlp2 * 3.5f + sinf(g_bph * TAU) * 0.25f) * g_sRumble;
    }
    if (g_sScreech > 0.001f) {
      g_sph += (2300 + 300 * sinf(g_sph * 0.001f)) / SR; g_sph -= floorf(g_sph);
      g_slp += (nz - g_slp) * 0.3f;
      acc += ((g_sph * 2 - 1) * 0.25f + g_slp * 0.4f) * g_sScreech * 0.35f;
    }
    if (g_sBoost > 0.001f) {
      static float bp = 0; bp += (90 + g_sBoost * 60) / SR; bp -= floorf(bp);
      acc += ((bp * 2 - 1) * 0.3f + nz * 0.15f) * g_sBoost * 0.3f;
    }
    (void)mus;
    int rp = g_echoPos - (int)(SR * 0.19f); if (rp < 0) rp += ECHO_N;
    float e = g_echo[rp];
    g_echo[g_echoPos] = acc * 0.3f + e * 0.3f;
    g_echoPos = (g_echoPos + 1) % ECHO_N;
    acc += e * 0.3f;
    acc *= g_aMaster;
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
