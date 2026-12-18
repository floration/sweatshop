// Stereo synth over waveOut: one-shot voices (sine / triangle / square / saw / noise) with pitch glides, panned and
// faded by distance from the listener, plus two looping lightning-gun hums (one per player).
#pragma once

enum { W_SINE, W_TRI, W_SQUARE, W_NOISE, W_SAW };
struct Voice { float f0, f1, dur, t, vol, ph, lp, atk, pl, pr; int wave; bool on; };
static const int NVOICE = 64;
static Voice g_voices[NVOICE];
static CRITICAL_SECTION g_acs;
static const int SR = 44100;
static uint32_t g_noise = 0x1234567;
static float g_master = 0.7f;
static V3 g_lisPos = {0, 0, 0}, g_lisRight = {0, -1, 0};
struct Hum { bool on; float vol, ph, ph2, lp, pan, gain; };
static Hum g_hum[2];

static inline float nrand() {
  g_noise ^= g_noise << 13; g_noise ^= g_noise >> 17; g_noise ^= g_noise << 5;
  return (g_noise >> 8) * (2.0f / 16777216.0f) - 1;
}

static bool gSilent = false;  // set while the bot's route finder test-runs moves at load
static void sfxPan(float f0, float f1, float dur, float vol, int wave, float pan, float atk = 0.003f) {
  if (gSilent) return;
  float pl = sqrtf(0.5f * (1 - pan)), pr = sqrtf(0.5f * (1 + pan));
  EnterCriticalSection(&g_acs);
  int pick = 0; float oldest = -1;
  for (int i = 0; i < NVOICE; i++) {
    if (!g_voices[i].on) { pick = i; break; }
    float age = g_voices[i].t / g_voices[i].dur;
    if (age > oldest) { oldest = age; pick = i; }
  }
  g_voices[pick] = {f0, f1, dur, 0, vol, 0, 0, atk, pl, pr, wave, true};
  LeaveCriticalSection(&g_acs);
}
static void sfx(float f0, float f1, float dur, float vol, int wave, float atk = 0.003f) { sfxPan(f0, f1, dur, vol, wave, 0, atk); }
// a sound at a world position: quieter with distance, panned left/right
static void sfxAt(V3 p, float f0, float f1, float dur, float vol, int wave, float atk = 0.003f) {
  V3 d = p - g_lisPos;
  float dist = len(d);
  float att = 1.0f / (1.0f + dist / 500.0f);
  float pan = dist > 1 ? clampf(dot(d * (1 / dist), g_lisRight), -1, 1) * 0.8f : 0;
  sfxPan(f0, f1, dur, vol * att, wave, pan, atk);
}

// goochie: while you're dead (TV static on screen) every game sound is cut and only a quiet static hiss plays
static volatile bool gStaticAudio = false;
static float g_staticK = 0, g_staticLp = 0, g_staticHp = 0;
static void mixAudio(short* out, int n) {
  EnterCriticalSection(&g_acs);
  for (int s = 0; s < n; s++) {
    // a ~3 ms ramp so the cut doesn't click
    g_staticK += ((gStaticAudio ? 1.0f : 0.0f) - g_staticK) * 0.008f;
    float l = 0, r = 0;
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
      x *= env * v.vol;
      l += x * v.pl; r += x * v.pr;
      v.t += 1.0f / SR;
    }
    for (auto& h : g_hum) {
      float target = h.on ? 1.0f : 0.0f;
      h.vol += (target - h.vol) * 0.004f;
      if (h.vol < 0.001f) continue;
      h.ph += 92.0f / SR; h.ph -= floorf(h.ph);
      h.ph2 += 184.7f / SR; h.ph2 -= floorf(h.ph2);
      h.lp += (nrand() - h.lp) * 0.3f;
      float x = ((h.ph * 2 - 1) * 0.5f + (h.ph2 < 0.5f ? 0.15f : -0.15f) + h.lp * 0.5f) * h.vol * h.gain * 0.16f;
      float pl = sqrtf(0.5f * (1 - h.pan)), pr = sqrtf(0.5f * (1 + h.pan));
      l += x * pl; r += x * pr;
    }
    l *= 1 - g_staticK; r *= 1 - g_staticK;
    if (g_staticK > 0.001f) {
      // white noise, its rumble and its sharpest top end taken off, kept quiet
      float w = nrand();
      g_staticLp += (w - g_staticLp) * 0.7f;
      g_staticHp += (g_staticLp - g_staticHp) * 0.02f;
      float x = (g_staticLp - g_staticHp) * 0.09f * g_staticK;
      l += x; r += x;
    }
    l *= g_master; r *= g_master;
    l = l / (1 + fabsf(l)); r = r / (1 + fabsf(r));
    out[s * 2] = (short)(l * 30000);
    out[s * 2 + 1] = (short)(r * 30000);
  }
  LeaveCriticalSection(&g_acs);
}

static DWORD WINAPI audioThread(LPVOID) {
  WAVEFORMATEX wf = {WAVE_FORMAT_PCM, 2, SR, SR * 4, 4, 16, 0};
  HANDLE ev = CreateEventA(0, FALSE, FALSE, 0);
  HWAVEOUT wo;
  if (waveOutOpen(&wo, WAVE_MAPPER, &wf, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) return 0;
  // goochie heard the static hiss chop / pulse: the queue was 4 x 512 samples (46 ms), which waveOut underran, and
  // finished buffers were refilled in index order rather than play order (after a wrap, buffer 0 went in ahead of
  // buffer 3). Now: 8 x 512 (93 ms) refilled strictly in ring order, on a time-critical thread.
  SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);
  const int NB = 8, LEN = 512;
  static short buf[NB][LEN * 2];
  static WAVEHDR hdr[NB];
  for (int i = 0; i < NB; i++) {
    hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = LEN * 4;
    waveOutPrepareHeader(wo, &hdr[i], sizeof(WAVEHDR));
    mixAudio(buf[i], LEN);
    waveOutWrite(wo, &hdr[i], sizeof(WAVEHDR));
  }
  int next = 0;  // the oldest queued buffer: the next to finish
  for (;;) {
    WaitForSingleObject(ev, 5);
    while (hdr[next].dwFlags & WHDR_DONE) {
      mixAudio(buf[next], LEN);
      waveOutWrite(wo, &hdr[next], sizeof(WAVEHDR));
      next = (next + 1) % NB;
    }
  }
}

static void audioInit() {
  InitializeCriticalSection(&g_acs);
  CreateThread(0, 0, audioThread, 0, 0, 0);
}

// ---- the game's sounds --------------------------------------------------------------------------------------------
static void sndRail(V3 p) { sfxAt(p, 2600, 300, 0.55f, 0.35f, W_SAW); sfxAt(p, 5000, 400, 0.7f, 0.45f, W_NOISE); sfxAt(p, 180, 60, 0.4f, 0.4f, W_SINE); }
static void sndRocket(V3 p) { sfxAt(p, 1800, 250, 0.55f, 0.5f, W_NOISE, 0.01f); sfxAt(p, 220, 70, 0.3f, 0.4f, W_SINE); }
static void sndGrenade(V3 p) { sfxAt(p, 320, 90, 0.14f, 0.55f, W_SINE); sfxAt(p, 1500, 400, 0.12f, 0.3f, W_NOISE); }
static void sndBounce(V3 p) { sfxAt(p, 1100, 800, 0.06f, 0.18f, W_TRI); }
static void sndPlasma(V3 p) { sfxAt(p, 1500, 500, 0.09f, 0.2f, W_SQUARE); sfxAt(p, 900, 300, 0.1f, 0.2f, W_SINE); }
static void sndShotgun(V3 p) { sfxAt(p, 4000, 200, 0.4f, 0.8f, W_NOISE, 0.001f); sfxAt(p, 160, 40, 0.3f, 0.5f, W_SINE); }
static void sndPistol(V3 p) { sfxAt(p, 3200, 500, 0.12f, 0.55f, W_NOISE, 0.001f); sfxAt(p, 260, 90, 0.12f, 0.4f, W_SINE); }
// health regen starting: a rising two-tone chime that carries across the whole map (much gentler distance falloff
// than sfxAt's, so you hear the other player start healing from afar)
static void sndRegen(V3 p) {
  V3 d = p - g_lisPos;
  float dist = len(d);
  float att = 1.0f / (1.0f + dist / 4000.0f);
  float pan = dist > 1 ? clampf(dot(d * (1 / dist), g_lisRight), -1, 1) * 0.8f : 0;
  sfxPan(420, 840, 0.5f, 0.45f * att, W_SINE, pan, 0.02f);
  sfxPan(630, 1260, 0.6f, 0.3f * att, W_TRI, pan, 0.06f);
  sfxPan(840, 1680, 0.7f, 0.15f * att, W_SINE, pan, 0.12f);
}
static void sndBoom(V3 p) { sfxAt(p, 1200, 40, 0.8f, 0.9f, W_NOISE, 0.002f); sfxAt(p, 110, 30, 0.7f, 0.6f, W_SINE); }
static void sndPlasmaHit(V3 p) { sfxAt(p, 2500, 600, 0.12f, 0.15f, W_NOISE); }
static void sndJump(V3 p) { sfxAt(p, 260, 380, 0.09f, 0.12f, W_TRI); }
static void sndLand(V3 p, float k) { sfxAt(p, 400, 120, 0.07f, 0.15f * k, W_NOISE); }
static void sndPad(V3 p) { sfxAt(p, 180, 900, 0.4f, 0.35f, W_SINE); sfxAt(p, 600, 2400, 0.25f, 0.12f, W_SQUARE); }
static void sndPain(V3 p) { sfxAt(p, 420, 220, 0.16f, 0.3f, W_SAW); }
static void sndDeath(V3 p) { sfxAt(p, 520, 70, 0.7f, 0.45f, W_SAW); sfxAt(p, 900, 100, 0.5f, 0.4f, W_NOISE); }
static void sndGib(V3 p) { sfxAt(p, 600, 80, 0.35f, 0.5f, W_NOISE, 0.001f); }
static void sndSpawn(V3 p) { sfxAt(p, 300, 1200, 0.3f, 0.25f, W_SINE); sfxAt(p, 2000, 600, 0.3f, 0.12f, W_NOISE); }
static void sndPickup(V3 p, int kind) {
  if (kind == 0) { sfxAt(p, 700, 1300, 0.12f, 0.3f, W_SINE); }
  else if (kind == 1) { sfxAt(p, 500, 500, 0.08f, 0.25f, W_SQUARE); sfxAt(p, 750, 750, 0.25f, 0.25f, W_SQUARE, 0.08f); }
  else if (kind == 2) { sfxAt(p, 300, 1500, 0.5f, 0.35f, W_TRI); sfxAt(p, 600, 3000, 0.5f, 0.12f, W_SQUARE); }
  else { sfxAt(p, 1400, 1100, 0.07f, 0.25f, W_SQUARE); }
}
static void sndSwitch() { sfx(1300, 900, 0.03f, 0.12f, W_SQUARE); }
static void sndDry() { sfx(2000, 1800, 0.02f, 0.15f, W_SQUARE); }
// hit beep for the shooter: big hits are lower
static void sndHit(int dmg) {
  float f = dmg >= 75 ? 500.0f : dmg >= 50 ? 700.0f : dmg >= 25 ? 950.0f : 1250.0f;
  sfx(f, f, 0.06f, 0.28f, W_SQUARE);
}
static void sndFrag() { sfx(880, 880, 0.08f, 0.2f, W_SQUARE); sfx(1320, 1320, 0.18f, 0.2f, W_SQUARE, 0.08f); }
