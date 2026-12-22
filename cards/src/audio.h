#pragma once
// Synthesised card sounds and a small waveOut mixer, so quick deals can overlap.
enum { S_CARD, S_PICK, S_FLIP, S_HOME, S_RUN, S_WIN, S_NO, S_SHUFFLE, S_CLICK, S_N };
static const int RATE = 44100, ABUF = 512, ANUM = 5;
static std::vector<float> g_snd[S_N];
struct Voice { int id; double pos; float vol, pitch; };
static std::vector<Voice> g_voices; static CRITICAL_SECTION g_acs; static bool g_audioOn = false, g_sound = true;

static void addTone(std::vector<float>& b, float at, float f, float len, float vol, float bright = .3f) {
    size_t o = (size_t)(at * RATE), n = (size_t)(len * RATE); if (b.size() < o + n) b.resize(o + n);
    for (size_t i = 0; i < n; i++) { float t = i / (float)RATE, e = expf(-t * 5 / len) * tmin(1.f, t * 400) * tmin(1.f, (n - i) / 200.f), p = 6.28318f * f * t; b[o + i] += vol * e * (sinf(p) + bright * sinf(p * 2) * expf(-t * 12) + bright * .5f * sinf(p * 3) * expf(-t * 20)); }
}
// a piece of card stock: a short puff of filtered noise with a soft knock under it
static void addCard(std::vector<float>& b, float at, float len, float vol, float cut, float knock) {
    size_t o = (size_t)(at * RATE), n = (size_t)(len * RATE); if (b.size() < o + n) b.resize(o + n); float lp = 0, lp2 = 0;
    for (size_t i = 0; i < n; i++) { float t = i / (float)RATE, e = expf(-t * 6 / len) * tmin(1.f, t * 900) * tmin(1.f, (n - i) / 100.f); lp += (frnd(-1, 1) - lp) * cut; lp2 += (lp - lp2) * .08f; b[o + i] += vol * e * ((lp - lp2) * 1.6f + knock * sinf(6.28318f * 170 * t)); }
}
static void makeSounds() {
    addCard(g_snd[S_CARD], 0, .07f, .5f, .45f, .5f); addCard(g_snd[S_PICK], 0, .04f, .28f, .6f, .1f); addCard(g_snd[S_FLIP], 0, .03f, .3f, .7f, 0); addCard(g_snd[S_FLIP], .035f, .05f, .4f, .4f, .4f);
    addTone(g_snd[S_HOME], 0, 523.25f, .3f, .22f); addTone(g_snd[S_HOME], .05f, 783.99f, .35f, .18f); addCard(g_snd[S_HOME], 0, .06f, .3f, .4f, .4f);
    const float run[] = { 523.25f, 587.33f, 659.25f, 783.99f, 880, 1046.5f }; for (int i = 0; i < 6; i++) { addTone(g_snd[S_RUN], i * .06f, run[i], .4f, .16f); addCard(g_snd[S_RUN], i * .06f, .05f, .25f, .5f, .2f); }
    const float win[] = { 392, 523.25f, 659.25f, 783.99f, 659.25f, 783.99f, 1046.5f }; const float at[] = { 0, .12f, .24f, .36f, .54f, .66f, .78f };
    for (int i = 0; i < 7; i++) { addTone(g_snd[S_WIN], at[i], win[i], i == 6 ? 1.4f : .5f, .2f); addTone(g_snd[S_WIN], at[i], win[i] / 2, i == 6 ? 1.4f : .5f, .12f); }
    addTone(g_snd[S_WIN], .78f, 659.25f, 1.4f, .12f); addTone(g_snd[S_WIN], .78f, 783.99f, 1.4f, .12f);
    addTone(g_snd[S_NO], 0, 150, .11f, .35f, .6f); addTone(g_snd[S_NO], .07f, 120, .14f, .35f, .6f);
    for (int i = 0; i < 16; i++) addCard(g_snd[S_SHUFFLE], i * .028f + frnd(0, .008f), .045f, .2f + .012f * i, .55f, .15f);
    addTone(g_snd[S_CLICK], 0, 900, .03f, .18f, .5f);
}
static DWORD WINAPI audioThread(void*) {
    static short buf[ANUM][ABUF * 2]; static WAVEHDR hd[ANUM]; HWAVEOUT wo = 0; HANDLE ev = CreateEventA(0, FALSE, FALSE, 0);
    WAVEFORMATEX wf = {}; wf.wFormatTag = WAVE_FORMAT_PCM; wf.nChannels = 2; wf.nSamplesPerSec = RATE; wf.wBitsPerSample = 16; wf.nBlockAlign = 4; wf.nAvgBytesPerSec = RATE * 4;
    if (waveOutOpen(&wo, WAVE_MAPPER, &wf, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) return 0;
    for (int i = 0; i < ANUM; i++) { hd[i].lpData = (LPSTR)buf[i]; hd[i].dwBufferLength = sizeof buf[i]; waveOutPrepareHeader(wo, &hd[i], sizeof(WAVEHDR)); hd[i].dwFlags |= WHDR_DONE; }
    for (;;) {
        for (int b = 0; b < ANUM; b++) {
            if (!(hd[b].dwFlags & WHDR_DONE)) continue; float mixb[ABUF] = {};
            EnterCriticalSection(&g_acs);
            for (auto& v : g_voices) { const std::vector<float>& s = g_snd[v.id]; for (int i = 0; i < ABUF && v.pos + 1 < s.size(); i++) { size_t k = (size_t)v.pos; float f = (float)(v.pos - k); mixb[i] += (s[k] * (1 - f) + s[k + 1] * f) * v.vol; v.pos += v.pitch; } }
            g_voices.erase(std::remove_if(g_voices.begin(), g_voices.end(), [](const Voice& v) { return v.pos + 1 >= g_snd[v.id].size(); }), g_voices.end());
            LeaveCriticalSection(&g_acs);
            for (int i = 0; i < ABUF; i++) { short o = (short)(tanhf(mixb[i]) * 26000); buf[b][i * 2] = buf[b][i * 2 + 1] = o; }
            waveOutWrite(wo, &hd[b], sizeof(WAVEHDR));
        }
        WaitForSingleObject(ev, 50);
    }
}
static void initAudio() { InitializeCriticalSection(&g_acs); makeSounds(); g_audioOn = true; CloseHandle(CreateThread(0, 0, audioThread, 0, 0, 0)); }
static void sfx(int id, float pitch = 1, float vol = 1) {
    if (!g_audioOn || !g_sound) return; EnterCriticalSection(&g_acs); if (g_voices.size() < 24) g_voices.push_back({ id, 0, vol, pitch }); LeaveCriticalSection(&g_acs);
}
