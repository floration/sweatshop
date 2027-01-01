#pragma once
// The music: a slow, dark loop of 64 seconds, made from nothing when the game starts, on a thread of its own. A drone on D, chords that
// don't resolve, a forge somewhere below, a heartbeat, a few bells and something that breathes. Everything is written around the end of
// the loop into its beginning, and the drone fits into it a whole number of times, so one can't hear where it starts over
static const int SONG_HZ = 22050, SONG_N = SONG_HZ * 64;
struct Song {
    std::vector<float> dry, wet; uint32_t r = 4711;   // wet: what goes into the big room as well
    float noise() { return frand(r) * 2 - 1; } static float note(float n) { return 440 * powf(2, (n - 69) / 12); }
    template <class F> void play(float at, float len, float room, F f) { int a = (int)(at * SONG_HZ) + SONG_N, n = (int)(len * SONG_HZ); for (int i = 0; i < n; i++) { float v = f(i / (float)SONG_HZ, i / (float)n); int k = (a + i) % SONG_N; dry[k] += v * (1 - room * .6f); wet[k] += v * room; } }
    void drone() {
        static const float F[5] = { 36.71f, 36.84f, 55.f, 73.4f, 77.9f }, G[5] = { .30f, .26f, .11f, .07f, .025f };   // D, D, A, D and a little of a D sharp
        for (int k = 0; k < 5; k++) { double w = floor(F[k] * 64 + .5) / 64 / SONG_HZ, ph = k * .21; for (int i = 0; i < SONG_N; i++) { float p = (float)((ph += w) - floor(ph)) * TAU, t = i / (float)SONG_N * TAU, open = .5f + .3f * sinf(t * 3 + k) + .2f * sinf(t * 7 + k * 2), v = sinf(p) + open * (.5f * sinf(p * 2) + .28f * sinf(p * 3) + .12f * open * sinf(p * 5)); dry[i] += v * G[k] * .55f; } }
    }
    void chords() {
        static const signed char C[8][4] = { { 50, 53, 57, 0 }, { 50, 53, 56, 0 }, { 46, 50, 53, 0 }, { 46, 49, 53, 0 }, { 43, 50, 51, 58 }, { 50, 53, 57, 60 }, { 51, 55, 58, 0 }, { 45, 49, 51, 55 } };
        for (int b = 0; b < 8; b++) for (int q = 0; q < 4; q++) if (C[b][q]) for (int d = -1; d <= 1; d += 2) { float w = note(C[b][q]) * (1 + d * .0028f) * TAU, in = q * .5f; play(b * 8 - 1.f + in, 10.5f - in, .75f, [&](float t, float u) { float e = sinf(u * PI), x = w * t; return e * e * .034f * (sinf(x) + .42f * e * sinf(x * 2 + .3f) + .20f * e * sinf(x * 3) + .07f * sinf(x * 4.01f)); }); }
    }
    void anvil(float at, float pitch, float vol) { static const float P[6] = { 1, 2.32f, 3.86f, 5.43f, 7.1f, 9.2f }; float lp = 0; play(at, 3.2f, .8f, [&](float t, float) { float v = 0; for (int k = 0; k < 6; k++) v += sinf(TAU * pitch * P[k] * t) * expf(-t * (1.5f + k * 1.7f)) / (1 + k * .5f); lp += (noise() - lp) * .5f; return vol * (.34f * v + lp * 1.1f * expf(-t * 38)); }); }
    void thud(float at, float vol) { float lp = 0; play(at, 1.1f, .35f, [&](float t, float) { lp += (noise() - lp) * .09f; return vol * (sinf(TAU * (41 * t + 2.6f * (1 - expf(-t * 22)))) * expf(-t * 4.2f) + lp * 1.5f * expf(-t * 15)); }); }
    void bell(float at, int n, float vol) { static const float P[4] = { 1, 2.01f, 2.76f, 5.4f }; float f = note((float)n); play(at, 5, .9f, [&](float t, float) { float v = 0; for (int k = 0; k < 4; k++) v += sinf(TAU * f * P[k] * t) * expf(-t * (.8f + k * 1.1f)) / (1 + k); return vol * v * tmin(1.f, t * 90); }); }
    void breath(float at, float len, float hz, float vol) { float lo = 0, band = 0; play(at, len, .9f, [&](float t, float u) { float e = sinf(u * PI), f = 2 * sinf(PI * hz * (1 + .35f * sinf(u * 5)) / SONG_HZ); lo += f * band; band += f * (noise() - lo - .14f * band); return vol * e * e * e * band * (.75f + .25f * sinf(t * 9)); }); }
    void room() {   // eight echoes that feed themselves. Twice around, so that the end is still heard at the beginning
        static const int L[8] = { 1557, 1617, 1491, 1422, 1277, 1356, 1188, 1116 }; std::vector<float> buf[8]; float lp[8] = {}; for (int k = 0; k < 8; k++) buf[k].assign(L[k] * 2, 0); std::vector<float> ap(1124, 0); int q = 0;
        for (int go = 0; go < 2; go++) for (int i = 0; i < SONG_N; i++) { float o = 0; for (int k = 0; k < 8; k++) { int j = (int)((go * (size_t)SONG_N + i) % buf[k].size()); float v = buf[k][j]; o += v; lp[k] += (v - lp[k]) * .48f; buf[k][j] = wet[i] + lp[k] * .895f; } float d = ap[q], x = o * .15f - d * .5f; ap[q] = x; if (++q == 1124) q = 0; if (go) dry[i] += d + x * .5f; }
    }
    std::vector<short>* make() {
        dry.assign(SONG_N, 0); wet.assign(SONG_N, 0); drone(); chords();
        for (int i = 0; i < 16; i++) { thud(i * 4.f, .50f); thud(i * 4 + .34f, .27f); if (i % 4 == 3) thud(i * 4 + 2.f, .36f); if (i > 3 && i % 2) anvil(i * 4 + 2.f, i % 4 == 1 ? 196.f : 174.6f, .15f); if (i > 7 && i % 4 == 2) { anvil(i * 4 + 3.f, 233.f, .09f); anvil(i * 4 + 3.5f, 233.f, .06f); } }
        static const float B[9][2] = { { 6, 74 }, { 7.5f, 75 }, { 21, 69 }, { 30, 68 }, { 31.5f, 69 }, { 38, 74 }, { 45, 77 }, { 46.5f, 75 }, { 54, 68 } }; for (auto& b : B) bell(b[0], (int)b[1], .055f); for (int i = 0; i < 6; i++) breath(i * 10.7f + 3, 6 + i % 3 * 1.5f, 420 + i * 37 % 5 * 210.f, .05f);
        room(); double mean = 0; for (float v : dry) mean += v; mean /= SONG_N; float most = .01f; for (float& v : dry) { v = tanhf((v - (float)mean) * 1.15f); most = tmax(most, fabsf(v)); } auto* out = new std::vector<short>(SONG_N); for (int i = 0; i < SONG_N; i++) (*out)[i] = (short)(dry[i] / most * 24000); return out;
    }
};
static std::atomic<std::vector<short>*> g_song{ nullptr };   // there once it is made, and never deleted
static DWORD WINAPI songThread(void*) { SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_LOWEST); Song* s = new Song; auto* v = s->make(); delete s; g_song = v; return 0; }
