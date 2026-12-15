// audio.h - synthesized engine, tyre squeal and impact thumps through waveOut on its own thread.
// The game thread only writes a few target numbers; the audio thread smooths and renders them.
#pragma once
#include "tweak.h"
#include <mmsystem.h>

struct AudioParams { float master = 0.7f, engine = 0.8f, tyres = 0.7f, impacts = 0.8f; };
static AudioParams g_ap;
static void registerAudioTweaks() {
    const char* P = "AUDIO";
    tw(P, "master", &g_ap.master, 0, 1, 0.05f, "Master volume.");
    tw(P, "engine", &g_ap.engine, 0, 1, 0.05f, "Engine volume.");
    tw(P, "tyres", &g_ap.tyres, 0, 1, 0.05f, "Tyre squeal volume.");
    tw(P, "impacts", &g_ap.impacts, 0, 1, 0.05f, "Wall hit / landing thump volume.");
}

struct AudioIn { volatile float rpm = 900, load = 0, skid = 0, impact = 0, boom = 0, engineOn = 1; volatile bool quit = false; };
static AudioIn g_ain;

static DWORD WINAPI audioThread(void*) {
    const int SR = 44100, N = 1024, NB = 4;
    WAVEFORMATEX wf = {}; wf.wFormatTag = WAVE_FORMAT_PCM; wf.nChannels = 1; wf.nSamplesPerSec = SR; wf.wBitsPerSample = 16; wf.nBlockAlign = 2; wf.nAvgBytesPerSec = SR * 2;
    HWAVEOUT wo; if (waveOutOpen(&wo, WAVE_MAPPER, &wf, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) return 0;
    static short buf[NB][N]; WAVEHDR hdr[NB] = {};
    for (int i = 0; i < NB; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 2; waveOutPrepareHeader(wo, &hdr[i], sizeof(WAVEHDR)); hdr[i].dwFlags |= WHDR_DONE; }
    float rpm = 900, load = 0, skid = 0, ph = 0, ph2 = 0, lp = 0, lp2 = 0, bp1 = 0, bp2 = 0, sq = 0, imp = 0, impLp = 0; u32 rng = 777;
    float boom = 0, boomPh = 0, boomT = 10, boomLp = 0, boomLp2 = 0, engGain = 1;
    auto noise = [&]() { rng = rng * 1664525u + 1013904223u; return ((rng >> 9) / 4194304.0f) - 1.0f; };
    while (!g_ain.quit) {
        bool did = false;
        for (int b = 0; b < NB; b++) {
            if (!(hdr[b].dwFlags & WHDR_DONE)) continue;
            did = true;
            float tr = g_ain.rpm, tl = g_ain.load, ts = g_ain.skid;
            if (g_ain.impact > 0) { imp = std::max(imp, (float)g_ain.impact); g_ain.impact = 0; }
            if (g_ain.boom > 0) { boom = 1; boomPh = 0; boomT = 0; g_ain.boom = 0; }
            float engTarget = g_ain.engineOn;
            for (int i = 0; i < N; i++) {
                rpm += (tr - rpm) * 0.0009f; load += (tl - load) * 0.002f; skid += (ts - skid) * 0.0015f;
                float f = rpm / 60.0f * 2.0f;                       // 4 cylinders: two firings per revolution
                ph += f / SR; if (ph > 1) ph -= 1;
                ph2 += f * 0.5f / SR; if (ph2 > 1) ph2 -= 1;
                float s = 0; for (int k = 1; k <= 6; k++) s += sinf(2 * PI * ph * k + k * 0.7f) / (k * (k > 2 ? 1.6f : 1.0f));
                s += 0.5f * sinf(2 * PI * ph2) + noise() * (0.15f + load * 0.25f);
                float cut = 0.05f + load * 0.18f + rpm / 9000.0f * 0.12f;
                lp += (s - lp) * cut; lp2 += (lp - lp2) * cut;
                float eng = lp2 * (0.22f + load * 0.28f) * g_ap.engine;
                // tyre squeal: band-passed noise plus a wobbling tone
                float nn = noise(); const float fc = 0.15f;              // state-variable band-pass around 1 kHz
                bp2 += fc * bp1; float hp = nn - bp2 - 0.3f * bp1; bp1 += fc * hp;
                sq += (850 + 60 * sinf(ph2 * 6.28f * 3)) / SR; if (sq > 1) sq -= 1;
                float tyre = (bp1 * 0.35f + sinf(2 * PI * sq) * 0.12f) * skid * g_ap.tyres;
                // impact thump
                float ii = noise() * imp; impLp += (ii - impLp) * 0.08f; imp *= 0.9993f;
                // explosion: a crack of noise, a low-passed rumble and a falling sub thump
                engGain += (engTarget - engGain) * 0.0004f;
                float bn = noise();
                boomLp += (bn - boomLp) * (0.02f + 0.25f * expf(-boomT * 30)); boomLp2 += (boomLp - boomLp2) * 0.05f;
                boomPh += (38 + 70 * expf(-boomT * 6)) / SR; if (boomPh > 1) boomPh -= 1;
                float bm = (bn * expf(-boomT * 40) * 0.6f + boomLp2 * 5.0f + sinf(2 * PI * boomPh) * 0.9f * expf(-boomT * 3)) * boom;
                boom *= 0.99995f; boomT += 1.0f / SR;
                float out = (eng * engGain + tyre * engGain + impLp * 2.5f * g_ap.impacts + bm * g_ap.impacts) * g_ap.master;
                out = out / (1 + fabsf(out));
                buf[b][i] = (short)(clampf(out, -1, 1) * 30000);
            }
            waveOutWrite(wo, &hdr[b], sizeof(WAVEHDR));
        }
        if (!did) Sleep(2);
    }
    waveOutReset(wo); for (int i = 0; i < NB; i++) waveOutUnprepareHeader(wo, &hdr[i], sizeof(WAVEHDR)); waveOutClose(wo);
    return 0;
}
static HANDLE g_audioThread = 0;
static void audioStart() { g_audioThread = CreateThread(0, 0, audioThread, 0, 0, 0); }
static void audioStop() { g_ain.quit = true; if (g_audioThread) { WaitForSingleObject(g_audioThread, 500); } }

// game side: fake gearbox for the engine note
static void audioFeed(float speed, float throttle, float wheelspin, bool grounded, float skid, float impact) {
    static const float gears[] = { 0, 12, 21, 31, 42, 54, 70 };
    float v = fabsf(speed); int g = 1; while (g < 6 && v > gears[g]) g++;
    float lo = gears[g - 1] * 0.7f, hi = gears[g];
    float r = clampf((v - lo) / std::max(hi - lo, 1.0f), 0, 1);
    float rpm = 1100 + r * 5800;
    if (!grounded) rpm = lerpf(rpm, 1100 + throttle * 6500, 0.6f);
    rpm += wheelspin * 2500;
    g_ain.rpm = std::min(rpm, 7600.0f); g_ain.load = throttle; g_ain.skid = clampf(skid, 0, 1);
    if (impact > 0) g_ain.impact = clampf(impact, 0, 1);
}
