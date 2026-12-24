// All sound is made here: blips, alien voices, a slow year 2000 tune, and the numbers for the spectrum display.
#pragma once
#include <mmsystem.h>
static const int SR = 44100;
enum { W_SINE, W_TRI, W_SAW, W_NOISE, W_SQR, W_FM };
struct Voice { float f0, f1, dur, vol, atk, t, ph, lp; int wave; float form; bool on; };
static Voice VO[40]; static CRITICAL_SECTION ACS;
static volatile float volMaster = .7f, volMusic = .6f; static volatile int musicMood = 0;      // 0 = app, 1 = date
static float SPEC[24]; static float RING[1024]; static volatile int ringAt = 0;
static uint32_t anoise = 77777;
static inline float nrnd() { anoise ^= anoise << 13; anoise ^= anoise >> 17; anoise ^= anoise << 5; return (anoise >> 8) * (2.f / 16777216.f) - 1; }
static void sfx(float f0, float f1, float dur, float vol, int wave, float atk = .004f, float delay = 0, float form = 0) {
  if (g_quiet) return; EnterCriticalSection(&ACS); int p = 0; float old = -1; for (int i = 0; i < 40; i++) { if (!VO[i].on) { p = i; break; } float a = VO[i].t / VO[i].dur; if (a > old) { old = a; p = i; } }
  VO[p] = {f0, f1, dur, vol, atk, -delay, 0, 0, wave, form, true}; LeaveCriticalSection(&ACS);
}
static void sClick() { sfx(1900, 900, .03f, .16f, W_SQR); sfx(180, 90, .05f, .25f, W_TRI); }
static void sHover() { sfx(2600, 2600, .012f, .05f, W_SQR); }
static void sNotch() { sfx(700, 500, .02f, .1f, W_TRI); }
static void sSend() { sfx(500, 1400, .09f, .14f, W_SQR); sfx(1400, 1900, .08f, .08f, W_SINE, .004f, .07f); }
static void sPass() { sfx(500, 90, .22f, .22f, W_SAW); sfx(900, 200, .18f, .1f, W_NOISE); }
static void sLike() { sfx(520, 780, .12f, .2f, W_SINE); sfx(780, 1170, .16f, .2f, W_SINE, .004f, .09f); }
static void sBeam() { for (int i = 0; i < 6; i++) sfx(300.f + i * 160, 700.f + i * 220, .3f, .1f, W_SINE, .02f, i * .06f); sfx(4000, 300, .7f, .05f, W_NOISE, .2f); }
static void sMatch() { static const float n[] = {523, 659, 784, 988, 1319, 1568}; for (int i = 0; i < 6; i++) { sfx(n[i], n[i], .5f, .15f, W_FM, .004f, i * .075f); sfx(n[i] * .5f, n[i] * .5f, .4f, .08f, W_TRI, .004f, i * .075f); } }
static void sGood() { sfx(660, 660, .12f, .13f, W_FM); sfx(990, 990, .22f, .13f, W_FM, .004f, .08f); }
static void sBad() { sfx(220, 150, .3f, .2f, W_SQR); sfx(233, 160, .3f, .16f, W_SQR); }
static void sDoom() { sfx(120, 28, 1.6f, .5f, W_SAW, .01f); sfx(1200, 60, 1.2f, .3f, W_NOISE, .01f); }
static void sSleep() { for (int i = 0; i < 5; i++) sfx(700.f - i * 110, 640.f - i * 110, .4f, .12f, W_SINE, .02f, i * .13f); }
static void sModem() { sfx(2100, 2100, .25f, .05f, W_SINE); sfx(1300, 1300, .2f, .05f, W_SQR, .01f, .25f); for (int i = 0; i < 12; i++) sfx(900.f + (i * 733 % 1600), 900.f + (i * 577 % 1600), .06f, .05f, i & 1 ? W_SQR : W_NOISE, .002f, .45f + i * .05f); }
static void sBabble(float pitch, u32 k) { static const float v[] = {1, 1.12f, .89f, 1.26f, .94f, 1.33f, .8f}; float f = 170 * pitch * v[k * 2654435761u >> 16 & 0xFFFF ? (k * 2654435761u >> 20) % 7 : 0]; sfx(f, f * ((k >> 3 & 1) ? 1.12f : .9f), .085f, .2f, W_SAW, .008f, 0, 500 + 1300 * (float)((k * 7919) % 97) / 97 * (.6f + pitch * .4f)); }

struct Tune {
  double t = 0; int step = -1; float pad[8] = {}, lp1 = 0, lp2 = 0, bph = 0, bf = 55, benv = 0, blp = 0, kt = 9, st = 9, ht = 9, hv = 0, arp[4] = {}, ae[4] = {}, af[4] = {}, slp = 0, hlp = 0, thp = 0, th = 0, thf = 440; int an = 0; u32 r = 12345;
  std::vector<float> echo = std::vector<float>(SR); int ep = 0;
  u32 rnd() { r ^= r << 13; r ^= r >> 17; r ^= r << 5; return r; }
  float next() {
    static const float CH[4][4] = {{220, 261.63f, 329.63f, 493.88f}, {174.61f, 261.63f, 329.63f, 440}, {146.83f, 261.63f, 349.23f, 440}, {164.81f, 246.94f, 293.66f, 440}}; static const float PEN[7] = {440, 523.25f, 587.33f, 659.25f, 783.99f, 880, 1046.5f};
    double spb = SR * 60.0 / (musicMood ? 72 : 88) / 4; double sw = ((int)(t / spb) & 1) ? .0 : .0; (void)sw; int s = (int)(t / spb); if (s >= 128) { t -= 128 * spb; s = 0; } bool nw = s != step; step = s; int bar = s / 16, in = s & 15; const float* c = CH[(bar / 2) & 3];
    if (nw) {
      static const char K[] = "x.....x...x.....", S[] = "....x.......x..x", H[] = "x.xxx.x.x.xxx.xx"; if (!musicMood) { if (K[in] == 'x') kt = 0; if (S[in] == 'x' && !(in == 15 && bar % 4 != 3)) st = 0; if (H[in] == 'x') { ht = 0; hv = .5f + .5f * (rnd() % 100) / 100; } } else { if (in == 0) kt = 0; if (in == 8) st = .02f; }
      if (in == 0 || in == 6 || in == 11) { bf = c[0] / 2 * (in == 11 ? 1.5f : 1); benv = 1; }
      if (rnd() % 100 < (musicMood ? 30u : 42u)) { an = (an + 1) & 3; af[an] = PEN[rnd() % 7] * (rnd() % 4 == 0 ? 2 : 1); ae[an] = .8f; arp[an] = 0; }
      if ((bar & 7) >= 6 && in % 8 == 0) thf = PEN[rnd() % 7] * .5f;
    }
    t += 1; const float d = 1.f / SR; float pd = 0; for (int i = 0; i < 8; i++) { float f = c[i & 3] * (i < 4 ? .997f : 1.004f); pad[i] += f * d; pad[i] -= floorf(pad[i]); pd += pad[i] * 2 - 1; }
    float cut = .035f + .025f * sinf((float)(t / SR) * .5f); lp1 += (pd - lp1) * cut; lp2 += (lp1 - lp2) * cut; float out = lp2 * .085f;
    bph += bf * d; bph -= floorf(bph); benv *= .99993f; float b = (bph < .5f ? 1.f : -1.f); blp += (b - blp) * (.012f + .05f * benv * benv); out += blp * benv * .2f;
    kt += d; st += d; ht += d; if (kt < .3f) out += sinf(6.283f * (45 * kt + 7 * (1 - expf(-kt * 40)))) * expf(-kt * 12) * .42f; float n = nrnd(); if (st < .3f) { slp += (n - slp) * .5f; out += (slp * .24f + sinf(6.283f * 190 * st) * .12f * expf(-st * 25)) * expf(-st * 17); } if (ht < .1f) { float h = n - hlp; hlp = n; out += h * .035f * hv * expf(-ht * 70); }
    float bell = 0; for (int i = 0; i < 4; i++) { arp[i] += af[i] * d; ae[i] *= .99988f; bell += sinf(6.283f * arp[i] + sinf(6.283f * arp[i] * 3.01f) * ae[i] * 1.6f) * ae[i]; }
    bool lead = ((int)(t / spb) / 16 & 7) >= 6; th += ((lead ? .05f : 0) - th) * .0001f; static float tf = 440; tf += (thf - tf) * .0004f; thp += tf * (1 + .012f * sinf((float)t / SR * 34)) * d; thp -= floorf(thp); bell += sinf(6.283f * thp) * th * 9;
    int r1 = ep - (int)(spb * 3); while (r1 < 0) r1 += SR; float e = echo[r1 % SR]; echo[ep] = bell * .5f + e * .5f; ep = (ep + 1) % SR; out += (bell * .5f + e * .6f) * .085f; return out;
  }
};
static void mixAudio(short* o, int n) {
  static Tune tune; EnterCriticalSection(&ACS);
  for (int s = 0; s < n; s++) {
    float acc = tune.next() * volMusic * 1.5f, fx = 0;
    for (auto& v : VO) {
      if (!v.on) continue; v.t += 1.f / SR; if (v.t < 0) continue; float k = v.t / v.dur; if (k >= 1) { v.on = false; continue; } float f = v.f0 * powf(v.f1 / v.f0, k), env = (v.t < v.atk ? v.t / v.atk : 1.f) * (1 - k) * (1 - k); v.ph += f / SR; float p = v.ph - floorf(v.ph), x;
      switch (v.wave) { case W_SINE: x = sinf(p * 6.2832f); break; case W_TRI: x = 4 * fabsf(p - .5f) - 1; break; case W_SAW: x = (p * 2 - 1) * .7f; break; case W_SQR: x = p < .5f ? .5f : -.5f; break; case W_FM: x = sinf(v.ph * 6.2832f + 2.2f * (1 - k) * sinf(v.ph * 12.6f)); break; default: { float a = std::min(1.f, f / SR * 6.28f); v.lp += (nrnd() - v.lp) * a; x = v.lp * 2; } }
      if (v.form > 0) { float a = std::min(1.f, v.form / SR * 6.28f); v.lp += (x - v.lp) * a; x = v.lp * (1 + .6f * sinf(v.t * v.form * 6.2832f)); }
      fx += x * env * v.vol;
    }
    acc = (acc + fx) * volMaster; RING[ringAt] = acc; ringAt = (ringAt + 1) & 1023; acc = acc / (1 + fabsf(acc)); o[s * 2] = o[s * 2 + 1] = (short)(acc * 30000);
  }
  LeaveCriticalSection(&ACS);
}
static DWORD WINAPI audioThread(LPVOID) {
  WAVEFORMATEX wf = {WAVE_FORMAT_PCM, 2, SR, SR * 4, 4, 16, 0}; HANDLE ev = CreateEventA(0, FALSE, FALSE, 0); HWAVEOUT wo; if (waveOutOpen(&wo, WAVE_MAPPER, &wf, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) return 0;
  const int NBUF = 4, LEN = 900; static short buf[NBUF][LEN * 2]; static WAVEHDR hd[NBUF]; for (int i = 0; i < NBUF; i++) { hd[i].lpData = (LPSTR)buf[i]; hd[i].dwBufferLength = LEN * 4; waveOutPrepareHeader(wo, &hd[i], sizeof(WAVEHDR)); mixAudio(buf[i], LEN); waveOutWrite(wo, &hd[i], sizeof(WAVEHDR)); }
  for (;;) { WaitForSingleObject(ev, 20); for (int i = 0; i < NBUF; i++) if (hd[i].dwFlags & WHDR_DONE) { mixAudio(buf[i], LEN); waveOutWrite(wo, &hd[i], sizeof(WAVEHDR)); } }
}
static void audioInit() { InitializeCriticalSection(&ACS); if (!g_quiet) CreateThread(0, 0, audioThread, 0, 0, 0); }
static void spectrum(float dt) {      // 24 bands off the last 1024 samples
  static float w[1024]; int a = ringAt; for (int i = 0; i < 1024; i++) w[i] = RING[(a + i) & 1023] * (.5f - .5f * cosf(6.2832f * i / 1024));
  for (int b = 0; b < 24; b++) { float f = 45 * powf(1.27f, (float)b), k = 6.2832f * f / SR, c = 2 * cosf(k), s1 = 0, s2 = 0; for (int i = 0; i < 1024; i++) { float s0 = w[i] + c * s1 - s2; s2 = s1; s1 = s0; } float p = sqrtf(std::max(0.f, s1 * s1 + s2 * s2 - c * s1 * s2)) / 256; float v = std::min(1.f, sqrtf(p) * (1.1f + b * .07f)); SPEC[b] = std::max(v, SPEC[b] - dt * 1.9f); }
}
