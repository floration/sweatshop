// audio.h - all sound is made here: the modem, the beeps, and a different MIDI file for every page that deserves one
#pragma once
#include "gfx.h"
#include <mmsystem.h>
#include "synth.h"
static MusicBox g_box;                                       // what the Music Player plays, see player.h
static const int SR = 48000;                                 // what nearly every sound card runs at, so nothing has to be converted
enum { WV_SINE, WV_TRI, WV_SAW, WV_NOISE, WV_SQR, WV_FM, WV_DUAL };
struct SfxNote { float f0, f1, dur, vol, atk, t, ph, lp; int wave; bool on, room; float now; };   // room: made by the television itself, not by its loudspeakers. now: where the wave is
static volatile bool g_speakers = true;                    // they are in the television, so they go off with it
static const int VOICES = 96; static SfxNote g_vo[VOICES]; static CRITICAL_SECTION g_acs; static volatile float g_vol = .6f; static volatile u64 g_tune = 0; static volatile int g_tuneStyle = 0; static bool g_mute = false;
static u32 g_an = 77777; static inline float nrnd() { g_an ^= g_an << 13; g_an ^= g_an >> 17; g_an ^= g_an << 5; return (g_an >> 8) * (2.f / 16777216.f) - 1; }
static void sfx(float f0, float f1, float dur, float vol, int wave, float delay = 0, float atk = .003f, bool room = false);
// New sounds wait in a ring until the mixer picks them up. The mixer never waits for anybody: the lock is only for those who put something in.
static struct { SfxNote v[256]; std::atomic<u32> in{ 0 }, out{ 0 }; } SQUEUE;
static void sfxPut(const SfxNote& v) {
    if (g_quiet) return;
    EnterCriticalSection(&g_acs); const u32 i = SQUEUE.in.load(std::memory_order_relaxed);
    if (i - SQUEUE.out.load(std::memory_order_acquire) < 256) { SQUEUE.v[i & 255] = v; SQUEUE.in.store(i + 1, std::memory_order_release); }
    LeaveCriticalSection(&g_acs);
}
static void sfx(float f0, float f1, float dur, float vol, int wave, float delay, float atk, bool room) { sfxPut({ f0, f1, dur, vol, atk, -delay, 0, 0, wave, true, room, 0 }); }
static float midiHz(int n) { return 440 * powf(2, (n - 69) / 12.f); }
static void hush() { sfxPut({}); }                           // a voice that is not on: silence, please
// A wave that is cut off in the middle is a click. So what was there is kept here and dies away in a few milliseconds.
static float g_cut = 0;
static void sfxTake() {
    for (u32 i = SQUEUE.out.load(std::memory_order_relaxed); i != SQUEUE.in.load(std::memory_order_acquire); SQUEUE.out.store(++i, std::memory_order_release)) {
        const SfxNote& n = SQUEUE.v[i & 255];
        if (!n.on) { for (auto& v : g_vo) if (v.on) { g_cut += v.now; v.on = false; } continue; }
        SfxNote* p = nullptr; float old = -1e9f;               // a free one, or the one that is nearest to its end
        for (auto& v : g_vo) { if (!v.on) { p = &v; break; } const float a = v.t / v.dur; if (a > old) { old = a; p = &v; } }
        if (p->on) g_cut += p->now;
        *p = n;
    }
}
static void sClick() { sfx(1500, 700, .018f, .1f, WV_SQR); sfx(3000, 900, .012f, .08f, WV_NOISE); }
static void sPower(bool on) {   // the switch, and what the tube does after it
    auto room = [](float f0, float f1, float dur, float vol, int wave, float delay, float atk = .002f) { sfx(f0, f1, dur, vol, wave, delay, atk, true); };
    room(2600, 700, .022f, .34f, WV_NOISE, 0);
    room(340, 130, .035f, .20f, WV_SQR, 0);
    room(1900, 600, .016f, .16f, WV_NOISE, .085f);
    if (on) {   // the coil around the tube that takes old magnetism away: a thump, and a hum that dies down
        room(95, 42, .20f, .62f, WV_SINE, .16f);
        room(120, 119, 1.25f, .26f, WV_TRI, .16f, .01f);
        room(60, 60, 1.0f, .34f, WV_SINE, .16f, .01f);
    } else {    // the voltage leaves the glass: a soft crackle, and the line transformer runs down
        room(6500, 1800, .55f, .13f, WV_NOISE, .04f, .02f);
        room(9000, 1500, .22f, .012f, WV_SINE, .01f);
        room(70, 45, .09f, .22f, WV_SINE, .02f);
    }
}
static void sDing() { sfx(880, 880, .5f, .16f, WV_FM); sfx(1108, 1108, .45f, .08f, WV_SINE, .01f); }
static void sErr() { sfx(196, 190, .35f, .2f, WV_FM); sfx(207, 200, .35f, .12f, WV_TRI); }
static void sMail() { sfx(784, 784, .18f, .14f, WV_FM); sfx(1046, 1046, .18f, .14f, WV_FM, .12f); sfx(1318, 1318, .4f, .14f, WV_FM, .24f); }
static void sChat() { sfx(1200, 1600, .05f, .07f, WV_SINE); }
static void sKey() { static const float n[] = { 523, 659, 784, 1046, 1318, 1568, 2093 }; for (int i = 0; i < 7; i++) sfx(n[i], n[i], .5f, .12f, WV_FM, i * .07f); }
static void sBoot() { static const float n[] = { 261.6f, 392, 523.3f, 659.3f, 784, 987.8f }; for (int i = 0; i < 6; i++) { sfx(n[i], n[i], 2.4f - i * .2f, .09f, WV_SINE, .1f + i * .13f, .2f); sfx(n[i] * 1.004f, n[i] * 1.004f, 1.8f, .05f, WV_TRI, .1f + i * .13f, .1f); } }
static void sDial() {   // the whole thing: dial tone, the number, the ring, and the two machines screaming at each other
    static const float LO[] = { 941, 697, 697, 697, 770, 770, 770, 852, 852, 852 }, HI[] = { 1336, 1209, 1336, 1477, 1209, 1336, 1477, 1209, 1336, 1477 }; static const int NUMB[] = { 5, 5, 5, 0, 1, 9, 9 }; sfx(350, 350, .7f, .1f, WV_DUAL); float t = .75f; for (int d : NUMB) { sfx(LO[d], LO[d], .11f, .12f, WV_DUAL, t); sfx(HI[d], HI[d], .11f, .12f, WV_DUAL, t); t += .13f; }
    t += .25f; sfx(440, 440, .5f, .08f, WV_DUAL, t); sfx(480, 480, .5f, .08f, WV_DUAL, t); t += .75f; sfx(2100, 2100, .55f, .09f, WV_DUAL, t); t += .55f; sfx(1200, 1200, .3f, .07f, WV_DUAL, t); sfx(2250, 2250, .3f, .06f, WV_DUAL, t + .12f); t += .4f; for (int i = 0; i < 10; i++) { sfx(600.f + (i * 733 % 1500), 600.f + (i * 577 % 1700), .09f, .06f, i % 3 ? WV_DUAL : WV_SAW, t); sfx(1800, 1500, .1f, .1f, WV_NOISE, t); t += .075f; } sfx(3000, 1100, 1.1f, .14f, WV_NOISE, t); sfx(1650, 1650, .9f, .04f, WV_DUAL, t); sfx(980, 980, .9f, .04f, WV_DUAL, t + .1f);
}
// a small orchestra from a sound card: lead, chords, bass and drums, all decided by one number
struct Midi {
    float soft[8] = {}, kick = 0, snare = 0, cut = 0;        // soft: the loudness of each note without the jump at its start. cut: the end of a drum that was hit again
    u64 id = 0; double t = 0; int step = -1; float bpm = 120, amp = 0, ph[8] = {}, fr[8] = {}, en[8] = {}, kt = 9, st = 9, ht = 9, hp = 0; int prog[8] = {}, scale = 0, root = 57, inst = 0, mel[64] = {}, bassS = 0, drumS = 0;
    void load(u64 n) {
        id = n; Rng r(n); bpm = r.r(84, 168); scale = r.i(4); root = 50 + r.i(12); inst = r.i(4); bassS = r.i(4); drumS = r.i(5); static const int P[6][4] = { { 0, 4, 5, 3 }, { 0, 5, 3, 4 }, { 0, 3, 4, 4 }, { 5, 3, 0, 4 }, { 0, 0, 3, 4 }, { 0, 6, 5, 4 } }; int a = r.i(6), b = r.i(6); for (int i = 0; i < 8; i++) prog[i] = P[i < 4 ? a : b][i & 3];
        int cur = 7; for (int i = 0; i < 64; i++) { if (i >= 16 && i < 32 && r.ch(.7f)) { mel[i] = mel[i - 16]; continue; } if (r.ch(i % 4 == 0 ? .8f : i % 2 == 0 ? .5f : .2f)) { cur = clampv(cur + r.i(7) - 3, 2, 14); mel[i] = cur; } else mel[i] = -1; } t = 0; step = -1; for (float& e : en) e = 0;
    }
    float note(int deg, int oct) { static const int S[4][7] = { { 0, 2, 4, 5, 7, 9, 11 }, { 0, 2, 3, 5, 7, 8, 10 }, { 0, 2, 4, 5, 7, 9, 10 }, { 0, 2, 3, 5, 7, 9, 10 } }; int o = deg / 7, d = deg % 7; return 440 * powf(2, (root + S[scale][d] + 12 * (o + oct) - 69) / 12.f); }
    float next() {
        u64 want = g_tune; amp += ((want == id && id ? 1.f : 0.f) - amp) * .0004f; if (want != id && amp < .01f) { if (want) load(want); else { id = 0; return 0; } } if (!id) return 0;
        double spb = SR * 60.0 / bpm / 4; int s = (int)(t / spb); if (s >= 128) { t -= 128 * spb; s = 0; } bool nw = s != step; step = s; t += 1; const float d = 1.f / SR; int bar = s / 16, in = s & 15, c = prog[bar & 7];
        if (nw) { int m = mel[s & 63]; if (m >= 0) { fr[0] = note(m, 0); en[0] = 1; fr[1] = fr[0] * 1.005f; } if (in % 4 == 0 || (inst & 1 && in % 4 == 2)) for (int k = 0; k < 3; k++) { fr[2 + k] = note(c + k * 2, 0); en[2 + k] = .7f; } static const char* BS[] = { "x...x...x...x...", "x..x..x.x..x..x.", "x.....x...x.....", "x.x.x.x.x.x.x.x." }; if (BS[bassS][in] == 'x') { fr[5] = note(c + (in >= 8 && bassS != 3 ? 4 : 0), -2); en[5] = 1; }
            static const char *K[] = { "x...x...x...x...", "x.....x.x.....x.", "x.......x.......", "x..x..x...x.....", "................" }, *N[] = { "....x.......x...", "....x.......x..x", "....x.......x...", "....x..x.x..x...", "................" }, *H[] = { "..x...x...x...x.", "x.x.x.x.x.x.x.x.", "..x...x...x...x.", "xxxxxxxxxxxxxxxx", "........x......." }; if (K[drumS][in] == 'x') { kt = 0; cut += kick; } if (N[drumS][in] == 'x') { st = 0; cut += snare; } if (H[drumS][in] == 'x') ht = 0; }
        for (int i = 0; i < 6; i++) { ph[i] += fr[i] * d; ph[i] -= floorf(ph[i]); en[i] *= i == 0 ? .99992f : i == 5 ? .99990f : .99984f; soft[i] += (en[i] - soft[i]) * .012f; } auto osc = [&](float p, int k) { switch (k) { case 0: return sinf(6.283f * p + 1.6f * sinf(12.566f * p)); case 1: return p < .25f ? .7f : -.35f; case 2: return 4 * fabsf(p - .5f) - 1; default: return sinf(6.283f * p) * .7f + sinf(18.85f * p) * .3f; } };
        float o = osc(ph[0], inst) * soft[0] * .16f; for (int i = 2; i < 5; i++) o += osc(ph[i], (inst + 2) & 3) * soft[i] * .05f; o += (4 * fabsf(ph[5] - .5f) - 1) * soft[5] * .2f;
        kt += d; st += d; ht += d; const float n = nrnd();
        kick = kt < .4f ? sinf(6.283f * (50 * kt + 6 * (1 - expf(-kt * 45)))) * expf(-kt * 16) * .3f : 0; snare = st < .3f ? sinf(6.283f * 200 * st) * .08f * expf(-st * 22) : 0;
        o += kick + snare + cut; cut *= .995f; if (st < .3f) o += n * .13f * expf(-st * 22); if (ht < .07f) { float h = n - hp; hp = n; o += h * .03f * expf(-ht * 80); } return o * amp;
    }
};
static void mixAudio(float* o, int n) {   // only the sound thread calls this
    static Midi M; static float speakers = 1, gain = 0; sfxTake();
    float ml[64], mr[64]; bool music = false;                // the Music Player, in stereo
    auto knee = [](float x) { const float a = fabsf(x); return a < .7f ? x : (x < 0 ? -1 : 1) * (.7f + .3f * tanhf((a - .7f) / .3f)); };
    for (int s = 0; s < n; s++) {
        if (!(s & 63)) music = g_box.render(ml, mr, std::min(64, n - s));
        speakers += ((g_speakers ? 1.f : 0.f) - speakers) * .001f; gain += ((g_mute ? 0.f : g_vol * 1.4f) - gain) * .002f;   // no steps, those click too
        float acc = M.next() * .62f * speakers + g_cut; g_cut *= .995f; for (auto& v : g_vo) { if (!v.on) continue; v.t += 1.f / SR; if (v.t < 0) continue; float k = v.t / v.dur; if (k >= 1) { v.on = false; continue; } float f = v.f0 * powf(v.f1 / v.f0, k), env = v.wave == WV_DUAL ? std::min(1.f, std::min(v.t, v.dur - v.t) * 200) : (v.t < v.atk ? v.t / v.atk : 1.f) * (1 - k) * (1 - k), x; v.ph += f / SR; float p = v.ph - floorf(v.ph); switch (v.wave) { case WV_SINE: case WV_DUAL: x = sinf(p * 6.2832f); break; case WV_TRI: x = 4 * fabsf(p - .5f) - 1; break; case WV_SAW: x = (p * 2 - 1) * .7f; break; case WV_SQR: x = p < .5f ? .5f : -.5f; break; case WV_FM: x = sinf(v.ph * 6.2832f + 2.2f * (1 - k) * sinf(v.ph * 12.6f)); break; default: v.lp += (nrnd() - v.lp) * std::min(1.f, f / SR * 6.28f); x = v.lp * 2; } v.now = x * env * v.vol * (v.room ? 1 : speakers); acc += v.now; }
        acc *= gain; acc = acc / (1 + fabsf(acc)); o[s * 2] = o[s * 2 + 1] = acc * .915f;
        if (music) { const float k = gain * speakers; o[s * 2] = knee(o[s * 2] + ml[s & 63] * k); o[s * 2 + 1] = knee(o[s * 2 + 1] + mr[s & 63] * k); }
    }
}
#include "audio_out.h"
