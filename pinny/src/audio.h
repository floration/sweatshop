// Stereo synth over waveOut: one-shot voices (sine / triangle / square / saw / noise) with pitch glides and an
// optional start delay (for fanfares), a rolling-ball rumble per ball, and a little step-sequenced soundtrack whose
// intensity follows the game (attract, play, multiball).
#pragma once

enum { W_SINE, W_TRI, W_SQUARE, W_NOISE, W_SAW };
struct Voice { float f0, f1, dur, t, vol, ph, lp, atk, pl, pr, delay; int wave; bool on; };
static const int NVOICE = 96;
static Voice g_voices[NVOICE];
static CRITICAL_SECTION g_acs;
static const int SR = 44100;
static uint32_t g_noise = 0x1234567;
static float g_master = 0.8f;
static bool gSilent = false;   // selftest: no sound at all
struct Roll { float tvol, vol, tcut, cut, lp, lp2, pan; };
static Roll g_roll[4];
static int g_musLevel = 0;      // 0 attract, 1 play, 2 multiball
static bool g_musOn = true;
static float g_musVol = 0;

static inline float nrand() {
  g_noise ^= g_noise << 13; g_noise ^= g_noise >> 17; g_noise ^= g_noise << 5;
  return (g_noise >> 8) * (2.0f / 16777216.0f) - 1;
}

// caller holds g_acs
static void addVoice(float f0, float f1, float dur, float vol, int wave, float pan, float atk, float delay) {
  float pl = sqrtf(0.5f * (1 - pan)), pr = sqrtf(0.5f * (1 + pan));
  int pick = -1; float oldest = -1;
  for (int i = 0; i < NVOICE; i++) {
    if (!g_voices[i].on) { pick = i; break; }
    if (g_voices[i].delay > 0) continue;
    float age = g_voices[i].t / g_voices[i].dur;
    if (age > oldest) { oldest = age; pick = i; }
  }
  if (pick < 0) return;
  g_voices[pick] = {f0, f1, dur, 0, vol, 0, 0, atk, pl, pr, delay, wave, true};
}
static void sfxPan(float f0, float f1, float dur, float vol, int wave, float pan, float atk = 0.003f, float delay = 0) {
  if (gSilent) return;
  EnterCriticalSection(&g_acs);
  addVoice(f0, f1, dur, vol, wave, pan, atk, delay);
  LeaveCriticalSection(&g_acs);
}
static void sfx(float f0, float f1, float dur, float vol, int wave, float atk = 0.003f, float delay = 0) {
  sfxPan(f0, f1, dur, vol, wave, 0, atk, delay);
}
// table x (0..52) to stereo pan
static inline float panX(float x) { return clampf((x - 26) / 30.0f, -0.9f, 0.9f); }

// ---- soundtrack: 16 steps per bar, 4 bars (Am F C G), all from the voices above ------------------------------------
static int g_step = 0;
static double g_stepAcc = 0;
static inline float midiHz(int n) { return 440.0f * powf(2.0f, (n - 69) / 12.0f); }
static void musicStep() {
  if (!g_musOn || gSilent) return;
  int bar = (g_step / 16) & 3, s = g_step & 15;
  static const int roots[4] = {45, 41, 48, 43};               // A2 F2 C3 G2
  static const int chord[4][3] = {{57, 60, 64}, {53, 57, 60}, {55, 60, 64}, {55, 59, 62}};
  int lv = g_musLevel;
  float mv = 0.55f;
  // bass: driving eighths with an octave hop
  if ((s & 1) == 0) {
    int n = roots[bar] + ((s & 6) == 6 ? 12 : 0);
    addVoice(midiHz(n), midiHz(n) * 0.995f, 0.2f, 0.22f * mv, W_TRI, -0.1f, 0.004f, 0);
    if (lv >= 1) addVoice(midiHz(n), midiHz(n), 0.12f, 0.05f * mv, W_SAW, -0.1f, 0.004f, 0);
  }
  if (lv >= 1) {
    if (s % 4 == 0) { addVoice(140, 42, 0.22f, 0.5f * mv, W_SINE, 0, 0.001f, 0); }
    if (s == 4 || s == 12) { addVoice(3000, 900, 0.16f, 0.2f * mv, W_NOISE, 0.1f, 0.001f, 0); addVoice(210, 160, 0.08f, 0.12f * mv, W_TRI, 0, 0.001f, 0); }
  }
  if (s & 1) addVoice(9000, 7000, 0.035f, (lv >= 1 ? 0.07f : 0.04f) * mv, W_NOISE, 0.35f, 0.001f, 0);
  // arpeggio
  if (lv >= 1 || (s % 4 == 2)) {
    int n = chord[bar][(s / (lv >= 2 ? 1 : 2)) % 3] + ((s / 6) % 2 ? 12 : 0);
    float v = lv >= 2 ? 0.07f : lv == 1 ? 0.045f : 0.03f;
    addVoice(midiHz(n), midiHz(n), lv >= 2 ? 0.1f : 0.16f, v * mv, W_SQUARE, (s & 2) ? 0.4f : -0.4f, 0.003f, 0);
  }
  // multiball lead: a hooky line over the top
  if (lv >= 2) {
    static const int lead[16] = {76, -1, 74, 76, -1, 79, -1, 76, 74, -1, 72, -1, 71, 72, 74, -1};
    int n = lead[s];
    if (n > 0) addVoice(midiHz(n - (bar == 1 ? 4 : bar == 3 ? 2 : 0)), midiHz(n - (bar == 1 ? 4 : bar == 3 ? 2 : 0)), 0.14f, 0.06f * mv, W_SAW, 0.2f, 0.006f, 0);
  }
  g_step++;
}

static void mixAudio(short* out, int n) {
  EnterCriticalSection(&g_acs);
  float bpm = g_musLevel >= 2 ? 140.0f : 124.0f;
  double stepLen = 60.0 / bpm / 4.0;
  float musTarget = g_musOn ? (g_musLevel == 0 ? 0.6f : 1.0f) : 0.0f;
  for (int s = 0; s < n; s++) {
    g_stepAcc += 1.0 / SR;
    if (g_stepAcc >= stepLen) { g_stepAcc -= stepLen; musicStep(); }
    g_musVol += (musTarget - g_musVol) * 0.0002f;
    float l = 0, r = 0;
    for (auto& v : g_voices) {
      if (!v.on) continue;
      if (v.delay > 0) { v.delay -= 1.0f / SR; continue; }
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
    for (auto& rl : g_roll) {
      rl.vol += (rl.tvol - rl.vol) * 0.002f;
      rl.cut += (rl.tcut - rl.cut) * 0.002f;
      if (rl.vol < 0.0005f) continue;
      float a = clampf(rl.cut / SR * 6.28f, 0.001f, 1);
      rl.lp += (nrand() - rl.lp) * a;
      rl.lp2 += (rl.lp - rl.lp2) * a;
      float x = rl.lp2 * rl.vol * 3.0f;
      l += x * sqrtf(0.5f * (1 - rl.pan)); r += x * sqrtf(0.5f * (1 + rl.pan));
    }
    l *= g_master; r *= g_master;
    l = l / (1 + fabsf(l)); r = r / (1 + fabsf(r));
    out[s * 2] = (short)(l * 30000);
    out[s * 2 + 1] = (short)(r * 30000);
  }
  (void)g_musVol;
  LeaveCriticalSection(&g_acs);
}

static DWORD WINAPI audioThread(LPVOID) {
  WAVEFORMATEX wf = {WAVE_FORMAT_PCM, 2, SR, SR * 4, 4, 16, 0};
  HANDLE ev = CreateEventA(0, FALSE, FALSE, 0);
  HWAVEOUT wo;
  if (waveOutOpen(&wo, WAVE_MAPPER, &wf, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) return 0;
  const int NB = 4, LEN = 512;
  static short buf[NB][LEN * 2];
  static WAVEHDR hdr[NB];
  for (int i = 0; i < NB; i++) {
    hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = LEN * 4;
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
  if (!gSilent) CreateThread(0, 0, audioThread, 0, 0, 0);
}
static void setRoll(int i, float vol, float cut, float pan) {
  if (i < 0 || i > 3) return;
  g_roll[i].tvol = gSilent ? 0 : vol; g_roll[i].tcut = cut; g_roll[i].pan = pan;
}

// ---- the table's sounds ---------------------------------------------------------------------------------------------
static void sndFlipUp(float x) { float p = panX(x); sfxPan(1800, 500, 0.06f, 0.45f, W_NOISE, p, 0.001f); sfxPan(110, 55, 0.09f, 0.5f, W_SINE, p, 0.001f); }
static void sndFlipDown(float x) { float p = panX(x); sfxPan(900, 400, 0.04f, 0.18f, W_NOISE, p, 0.001f); }
static void sndBumper(float x) {
  float p = panX(x);
  sfxPan(190, 70, 0.16f, 0.6f, W_SINE, p, 0.001f); sfxPan(3500, 900, 0.07f, 0.4f, W_NOISE, p, 0.001f);
  sfxPan(1046, 1040, 0.25f, 0.09f, W_SQUARE, p, 0.002f);
}
static void sndSling(float x) { float p = panX(x); sfxPan(4200, 1200, 0.05f, 0.5f, W_NOISE, p, 0.001f); sfxPan(150, 70, 0.08f, 0.45f, W_SINE, p, 0.001f); }
static void sndHit(float x, float k) { sfxPan(2600, 1500, 0.025f, 0.12f * k, W_NOISE, panX(x), 0.001f); }
static void sndRubber(float x, float k) { sfxPan(500, 300, 0.05f, 0.2f * k, W_TRI, panX(x), 0.001f); }
static void sndDrop(float x) { float p = panX(x); sfxPan(700, 250, 0.1f, 0.3f, W_SQUARE, p, 0.001f); sfxPan(2000, 600, 0.08f, 0.3f, W_NOISE, p, 0.001f); }
static void sndSpin(float x) { sfxPan(2800, 2400, 0.02f, 0.12f, W_SQUARE, panX(x), 0.001f); }
static void sndLane(float x) { sfxPan(1568, 1568, 0.18f, 0.18f, W_SINE, panX(x), 0.002f); sfxPan(2093, 2093, 0.22f, 0.12f, W_SINE, panX(x), 0.002f, 0.06f); }
static void sndSaucer() { sfx(160, 60, 0.25f, 0.6f, W_SINE, 0.001f); sfx(1200, 300, 0.15f, 0.2f, W_NOISE, 0.001f); }
static void sndKick() { sfx(120, 300, 0.12f, 0.5f, W_SAW, 0.001f); sfx(3000, 500, 0.1f, 0.4f, W_NOISE, 0.001f); }
static void sndRampEnter() { sfx(300, 900, 0.5f, 0.15f, W_SAW, 0.01f); }
static void sndRampMade() { for (int i = 0; i < 4; i++) sfx(midiHz(72 + i * 4), midiHz(72 + i * 4), 0.14f, 0.16f, W_SQUARE, 0.004f, i * 0.07f); }
static void sndPlungerPull() { sfx(220, 160, 0.3f, 0.12f, W_NOISE, 0.05f); }
static void sndLaunch(float k) { sfx(2400, 400, 0.12f, 0.35f * k + 0.1f, W_NOISE, 0.001f); sfx(150, 60, 0.12f, 0.45f, W_SINE, 0.001f); }
static void sndDrain() { sfx(500, 55, 1.1f, 0.35f, W_SAW, 0.01f); sfx(260, 40, 1.2f, 0.3f, W_SQUARE, 0.01f); }
static void sndTilt() { sfx(90, 85, 0.9f, 0.5f, W_SQUARE, 0.01f); }
static void sndNudge() { sfx(80, 50, 0.12f, 0.5f, W_SINE, 0.001f); }
static void sndBallSave() { for (int i = 0; i < 3; i++) sfx(midiHz(84), midiHz(84), 0.08f, 0.15f, W_SQUARE, 0.002f, i * 0.12f); }
static void sndJackpot() {
  static const int n[] = {60, 64, 67, 72, 67, 72, 76, 79, 84};
  for (int i = 0; i < 9; i++) {
    sfx(midiHz(n[i]), midiHz(n[i]), 0.22f, 0.2f, W_SQUARE, 0.004f, i * 0.075f);
    sfx(midiHz(n[i] - 12), midiHz(n[i] - 12), 0.22f, 0.15f, W_SAW, 0.004f, i * 0.075f);
  }
  sfx(4000, 200, 1.2f, 0.25f, W_NOISE, 0.001f, 0.6f);
}
static void sndMultiball() {
  for (int i = 0; i < 6; i++) sfx(400, 1600, 0.25f, 0.18f, W_SAW, 0.005f, i * 0.25f);
  sfx(80, 40, 1.0f, 0.5f, W_SINE, 0.001f);
}
static void sndLock() { sfx(330, 330, 0.12f, 0.2f, W_SQUARE, 0.002f); sfx(440, 440, 0.12f, 0.2f, W_SQUARE, 0.002f, 0.12f); sfx(660, 660, 0.3f, 0.2f, W_SQUARE, 0.002f, 0.24f); }
static void sndBonus(int i) { sfx(midiHz(60 + (i % 12) * 2), midiHz(60 + (i % 12) * 2), 0.07f, 0.15f, W_SQUARE, 0.002f); }
static void sndAward() { sfx(880, 880, 0.1f, 0.18f, W_SQUARE, 0.002f); sfx(1320, 1320, 0.2f, 0.18f, W_SQUARE, 0.002f, 0.1f); }
static void sndSkill() {
  static const int n[] = {72, 76, 79, 84, 88};
  for (int i = 0; i < 5; i++) sfx(midiHz(n[i]), midiHz(n[i]), 0.16f, 0.18f, W_TRI, 0.003f, i * 0.06f);
}
static void sndStart() { for (int i = 0; i < 4; i++) sfx(midiHz(64 + i * 5), midiHz(64 + i * 5), 0.15f, 0.2f, W_SQUARE, 0.003f, i * 0.1f); }
static void sndExtraBall() {
  for (int k = 0; k < 2; k++) for (int i = 0; i < 4; i++) sfx(midiHz(67 + i * 3 + k * 12), midiHz(67 + i * 3 + k * 12), 0.12f, 0.18f, W_SQUARE, 0.003f, (k * 4 + i) * 0.08f);
}
