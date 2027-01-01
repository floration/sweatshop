#pragma once
// Small synth: every sound is a sweep plus filtered noise with a decay, mixed on its own thread through waveOut. The music (music.h) goes on below
#include "music.h"
enum { S_BOOM, S_BIGBOOM, S_DIG, S_JUMP, S_LAND, S_SHOOT, S_SHOTGUN, S_BOUNCE, S_ROPE, S_EAT, S_TICK, S_TURN, S_HURT, S_DIE, S_SPLASH, S_CLICK, S_DRILL, S_PACK, S_WIN, S_ALERT, S_SPIT, S_REVEAL, S_RAIL, S_HEAL, SOUNDS };
struct Snd { float dur, f0, f1, tone, noise, lp0, lp1, vol; int square; };
static const Snd SND[SOUNDS] = {
    { 0.7f, 120, 32, .8f, 1.0f, .30f, .02f, .60f, 0 }, { 1.4f, 90, 22, 1.f, 1.0f, .30f, .01f, .85f, 0 }, { .07f, 160, 90, .15f, .8f, .22f, .08f, .22f, 0 },
    { .13f, 260, 520, .5f, 0, 1, 1, .22f, 0 }, { .08f, 130, 60, .7f, .4f, .2f, .05f, .30f, 0 }, { .28f, 420, 110, .4f, .7f, .5f, .06f, .35f, 0 },
    { .32f, 180, 50, .6f, 1.f, .8f, .05f, .55f, 0 }, { .06f, 520, 340, .6f, .1f, .5f, .2f, .25f, 0 }, { .12f, 300, 900, .4f, .2f, .5f, .5f, .22f, 0 },
    { .22f, 330, 880, .5f, .15f, .4f, .4f, .28f, 1 }, { .05f, 1200, 1200, .4f, 0, 1, 1, .14f, 0 }, { .25f, 520, 780, .5f, 0, 1, 1, .20f, 0 },
    { .20f, 700, 260, .5f, .1f, .5f, .3f, .25f, 1 }, { .55f, 640, 90, .5f, .1f, .5f, .1f, .28f, 1 }, { .6f, 200, 90, .1f, 1.f, .35f, .04f, .5f, 0 },
    { .04f, 800, 600, .5f, 0, 1, 1, .16f, 0 }, { .09f, 110, 130, .5f, .6f, .5f, .4f, .16f, 1 }, { .06f, 110, 70, .5f, .6f, .12f, .05f, .25f, 0 }, { .9f, 440, 880, .5f, 0, 1, 1, .26f, 1 },
    { .22f, 380, 720, .5f, .5f, .5f, .3f, .32f, 1 }, { .14f, 700, 240, .4f, .8f, .7f, .2f, .28f, 0 }, { 1.3f, 74, 52, .9f, .7f, .04f, .01f, .6f, 0 },
    { .55f, 1900, 70, .7f, .6f, .9f, .05f, .50f, 1 }, { .7f, 90, 360, .8f, .25f, .1f, .3f, .42f, 0 },
};
struct Voice { int id = -1; float t = 0, ph = 0, lp = 0, pitch = 1, vol = 1; };
static struct { HWAVEOUT h = 0; HANDLE ev = 0, th = 0; CRITICAL_SECTION cs; Voice v[24]; WAVEHDR hd[4]; short buf[4][512]; volatile bool on = false; volatile float sound = .8f, music = .5f, panic = 0; } A;   // the two sliders in the settings, 0 to 1. panic: how close to death you are, 0 to 1
// The heartbeat over the music when there is little health left: the closer to death, the louder and the faster
struct Pulse {
    float t = 9, lvl = 0; int beats = 0;
    static float thud(float u) { if (u < 0) return 0; float x = TAU * (46 * u + 2.6f * (1 - expf(-u * 22))); return (sinf(x) + .5f * sinf(x * 2) + .2f * sinf(x * 3)) * expf(-u * 7); }
    float step(float want) { lvl += (want - lvl) * .0001f; if (want <= 0 && lvl < .004f) { lvl = 0; t = 9; return 0; } const float every = lerpf(1.1f, .5f, lvl); if ((t += 1 / 44100.f) >= every) { t = 0; beats++; } return lvl * (thud(t) + .65f * thud(t - every * .3f)) * tmin(1.f, (every - t) * 25); }
};

static DWORD WINAPI audioThread(void*) {
    uint32_t r = 0x1234567; size_t at = 0; Pulse pulse; float vs = A.sound, vm = 0;  // vs, vm: the volumes glide, so that nothing crackles
    while (A.on) {
        for (int b = 0; b < 4; b++) {
            if (!(A.hd[b].dwFlags & WHDR_DONE)) continue;
            float mix[512] = {};
            EnterCriticalSection(&A.cs);
            for (auto& v : A.v) {
                if (v.id < 0) continue; const Snd& s = SND[v.id];
                for (int i = 0; i < 512; i++) {
                    float u = v.t / s.dur; if (u >= 1) { v.id = -1; break; }
                    v.ph += s.f0 * powf(s.f1 / s.f0, u) * v.pitch / 44100; v.ph -= floorf(v.ph); v.t += 1 / 44100.f;
                    float o = s.square ? (v.ph < 0.5f ? 0.6f : -0.6f) : sinf(v.ph * TAU), n = frand(r) * 2 - 1; v.lp += (n - v.lp) * lerpf(s.lp0, s.lp1, u);
                    mix[i] += (o * s.tone + v.lp * s.noise * 2) * (1 - u) * (1 - u) * tmin(1.f, v.t * 600) * s.vol * v.vol;
                }
            }
            LeaveCriticalSection(&A.cs);
            const std::vector<short>* song = g_song; const float ts = A.sound * A.sound * 1.5625f, tm = song ? A.music * A.music * 1.6f : 0;   // squared, because that is how loudness feels; 80% is as loud as it always was
            for (int i = 0; i < 512; i++) { vs += (ts - vs) * .002f; vm += (tm - vm) * .0001f; float m = 0; if (song) { size_t k = at >> 1, n = song->size(); m = (*song)[k]; if (at & 1) m = (m + (*song)[k + 1 < n ? k + 1 : 0]) * .5f; if (++at >= n * 2) at = 0; } A.buf[b][i] = (short)(tanhf(mix[i] * vs + (m / 32768 + pulse.step(A.panic) * .9f) * vm) * 26000); }
            waveOutWrite(A.h, &A.hd[b], sizeof(WAVEHDR));
        }
        WaitForSingleObject(A.ev, 50);
    }
    return 0;
}
static void audioInit() {
    InitializeCriticalSection(&A.cs); A.ev = CreateEventA(0, 0, 0, 0);
    WAVEFORMATEX f = { WAVE_FORMAT_PCM, 1, 44100, 88200, 2, 16, 0 };
    if (waveOutOpen(&A.h, WAVE_MAPPER, &f, (DWORD_PTR)A.ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) return;
    for (int b = 0; b < 4; b++) { A.hd[b] = {}; A.hd[b].lpData = (LPSTR)A.buf[b]; A.hd[b].dwBufferLength = sizeof A.buf[b]; waveOutPrepareHeader(A.h, &A.hd[b], sizeof(WAVEHDR)); A.hd[b].dwFlags |= WHDR_DONE; }
    A.on = true; A.th = CreateThread(0, 0, audioThread, 0, 0, 0); if (HANDLE h = CreateThread(0, 0, songThread, 0, 0, 0)) CloseHandle(h);
}
static void audioQuit() { if (!A.on) return; A.on = false; SetEvent(A.ev); WaitForSingleObject(A.th, 500); waveOutReset(A.h); }
static void sfx(int id, float vol = 1, float pitch = 1) {
    if (!A.on) return; EnterCriticalSection(&A.cs);
    Voice* best = &A.v[0]; for (auto& v : A.v) { if (v.id < 0) { best = &v; break; } if (v.t > best->t) best = &v; }
    *best = Voice(); best->id = id; best->vol = vol; best->pitch = pitch * (0.94f + (GetTickCount() * 37 % 13) * 0.01f);
    LeaveCriticalSection(&A.cs);
}
