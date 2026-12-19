#pragma once
// waveOut synth: sound effects plus a procedural chiptune sequencer. Everything is generated, no samples.
static const int SR = 44100;
enum { WV_SQUARE, WV_TRI, WV_SAW, WV_NOISE, WV_KICK, WV_SINE };
struct Voice { int wave; float f0, f1, dur, t, vol, duty, ph, delay; uint32_t ns; float lp; };

static CRITICAL_SECTION g_acs;
static std::vector<Voice> g_pending;
static bool g_audioOk = false;
static float g_sfxVol = 0.8f;
static float g_musVol = 0.5f;
static volatile bool g_musicOn = true;

struct MusicReq { bool play; uint32_t seed; float bpm; int root; int style; };
static MusicReq g_musReq = { false, 1, 120, 45, 0 };
static volatile bool g_musDirty = false;

static void tone(int wave, float f0, float f1, float dur, float vol, float delay = 0, float duty = 0.5f) {
    if (!g_audioOk) return;
    Voice v = { wave, f0, f1, dur, 0, vol, duty, 0, delay, 0x12345u + (uint32_t)(f0 * 77), 0 };
    EnterCriticalSection(&g_acs); g_pending.push_back(v); LeaveCriticalSection(&g_acs);
}
static float noteHz(float n) { return 440.0f * powf(2.0f, (n - 69) / 12.0f); }

enum { SFX_CLICK, SFX_HOVER, SFX_HIT, SFX_GEM, SFX_PERK, SFX_LAP, SFX_BEEP, SFX_GO, SFX_SHIELD, SFX_BOSSHIT, SFX_BOSSDIE,
       SFX_SHOOT, SFX_LASERWARN, SFX_LASER, SFX_CLEAR, SFX_FAIL, SFX_CORE, SFX_SCRAPE, SFX_PHASE };
static void sfx(int id) {
    switch (id) {
    case SFX_CLICK: tone(WV_SQUARE, 880, 660, 0.05f, 0.25f, 0, 0.25f); break;
    case SFX_HOVER: tone(WV_SQUARE, 1320, 1320, 0.025f, 0.10f, 0, 0.25f); break;
    case SFX_HIT: tone(WV_NOISE, 900, 200, 0.30f, 0.45f); tone(WV_SQUARE, 220, 55, 0.30f, 0.35f, 0, 0.4f); break;
    case SFX_SCRAPE: tone(WV_NOISE, 3000, 2000, 0.04f, 0.08f); break;
    case SFX_GEM: tone(WV_SQUARE, 1568, 1568, 0.05f, 0.18f, 0, 0.25f); tone(WV_SQUARE, 2093, 2093, 0.08f, 0.18f, 0.05f, 0.25f); break;
    case SFX_PERK: for (int i = 0; i < 4; i++) tone(WV_SQUARE, noteHz(72.0f + i * 4), noteHz(72.0f + i * 4), 0.08f, 0.2f, i * 0.06f, 0.3f); break;
    case SFX_LAP: tone(WV_SQUARE, noteHz(76), noteHz(76), 0.09f, 0.25f, 0, 0.5f); tone(WV_SQUARE, noteHz(79), noteHz(79), 0.09f, 0.25f, 0.09f); tone(WV_SQUARE, noteHz(84), noteHz(84), 0.22f, 0.25f, 0.18f); break;
    case SFX_BEEP: tone(WV_SQUARE, 660, 660, 0.15f, 0.3f, 0, 0.5f); break;
    case SFX_GO: tone(WV_SQUARE, 1320, 1320, 0.35f, 0.3f, 0, 0.5f); tone(WV_TRI, 660, 660, 0.35f, 0.3f); break;
    case SFX_SHIELD: tone(WV_TRI, 1200, 300, 0.25f, 0.35f); tone(WV_NOISE, 4000, 800, 0.2f, 0.2f); break;
    case SFX_BOSSHIT: tone(WV_NOISE, 1500, 100, 0.35f, 0.5f); tone(WV_SAW, 160, 40, 0.35f, 0.4f); break;
    case SFX_BOSSDIE: tone(WV_NOISE, 2000, 50, 1.6f, 0.6f); tone(WV_SAW, 120, 20, 1.6f, 0.4f); tone(WV_NOISE, 800, 40, 1.0f, 0.4f, 0.4f); break;
    case SFX_SHOOT: tone(WV_SQUARE, 700, 300, 0.07f, 0.12f, 0, 0.3f); break;
    case SFX_LASERWARN: tone(WV_SINE, 300, 900, 0.9f, 0.18f); break;
    case SFX_LASER: tone(WV_SAW, 120, 110, 0.45f, 0.3f); tone(WV_NOISE, 1200, 1200, 0.45f, 0.18f); break;
    case SFX_CLEAR: { float n[] = { 72, 76, 79, 84, 79, 84, 88 }; for (int i = 0; i < 7; i++) tone(WV_SQUARE, noteHz(n[i]), noteHz(n[i]), i == 6 ? 0.5f : 0.1f, 0.25f, i * 0.1f, 0.5f); } break;
    case SFX_FAIL: { float n[] = { 67, 63, 60, 55 }; for (int i = 0; i < 4; i++) tone(WV_SAW, noteHz(n[i]), noteHz(n[i] - 1), i == 3 ? 0.6f : 0.18f, 0.25f, i * 0.18f); } break;
    case SFX_CORE: tone(WV_TRI, 400, 1600, 0.25f, 0.35f); tone(WV_SQUARE, 1600, 2400, 0.15f, 0.12f, 0.1f, 0.25f); break;
    case SFX_PHASE: tone(WV_SAW, 80, 40, 1.0f, 0.4f); tone(WV_NOISE, 300, 3000, 1.0f, 0.2f); break;
    }
}
static void musicPlay(uint32_t seed, float bpm, int root, int style) {
    g_musReq = { true, seed, bpm, root, style }; g_musDirty = true;
}
static void musicStop() { g_musReq.play = false; g_musDirty = true; }

// ---- synthesis (audio thread only below) ----
static std::vector<Voice> a_voices;
static float voiceSample(Voice& v) {
    float k = v.t / v.dur;
    float f = v.f0 * powf(v.f1 / v.f0, k);
    v.ph += f / SR; if (v.ph >= 1) v.ph -= floorf(v.ph);
    float s = 0;
    switch (v.wave) {
    case WV_SQUARE: s = v.ph < v.duty ? 1.0f : -1.0f; break;
    case WV_TRI: s = 4 * fabsf(v.ph - 0.5f) - 1; break;
    case WV_SAW: s = 2 * v.ph - 1; break;
    case WV_SINE: s = sinf(v.ph * TAU); break;
    case WV_KICK: s = sinf(v.ph * TAU); break;
    case WV_NOISE: {
        // sample-and-hold noise: f sets how often a new value is drawn
        v.lp += f / SR;
        if (v.lp >= 1) { v.lp -= 1; v.ns ^= v.ns << 13; v.ns ^= v.ns >> 17; v.ns ^= v.ns << 5; }
        s = (v.ns & 0xFFFF) / 32768.0f - 1; } break;
    }
    float env = (1 - k); env *= env;
    float att = tmin(1.0f, v.t * 400);
    return s * env * att * v.vol;
}

struct Seq {
    bool play = false; float bpm = 120; int root = 45; int style = 0; uint32_t seed = 1;
    int bass[64], arp[64], lead[64]; uint8_t drum[64];
    double stepAcc = 0; int step = 0;
};
static Seq a_seq;
static void seqBuild(Seq& q) {
    uint32_t s = q.seed * 2654435761u + 7; if (!s) s = 1;
    static const int scales[3][7] = { { 0, 2, 3, 5, 7, 8, 10 }, { 0, 2, 3, 5, 7, 9, 10 }, { 0, 1, 3, 5, 7, 8, 10 } };
    static const int progs[5][4] = { { 0, 5, 2, 6 }, { 0, 3, 4, 4 }, { 0, 6, 5, 6 }, { 0, 2, 5, 4 }, { 0, 5, 3, 4 } };
    const int* sc = scales[q.style % 3];
    const int* pg = progs[xrand(s) % 5];
    auto deg = [&](int d) { int o = d / 7; d %= 7; return sc[d] + o * 12; };
    int bassPat = xrand(s) % 3, arpPat = xrand(s) % 3;
    for (int i = 0; i < 64; i++) {
        int bar = i / 16, st = i % 16, ch = pg[bar];
        q.bass[i] = -1; q.arp[i] = -1; q.lead[i] = -1; q.drum[i] = 0;
        // bass: eighths, octave bounce on some offbeats
        if (st % 2 == 0) {
            bool oct = bassPat == 0 ? (st % 4 == 2) : bassPat == 1 ? (st == 6 || st == 14) : (st % 8 == 4);
            q.bass[i] = q.root + deg(ch) + (oct ? 12 : 0);
        }
        int tones[3] = { deg(ch), deg(ch + 2), deg(ch + 4) };
        int a = arpPat == 0 ? st % 3 : arpPat == 1 ? (st % 4 == 3 ? 1 : st % 4 % 3) : 2 - st % 3;
        q.arp[i] = q.root + 24 + tones[a] + ((st / 8) % 2 ? 12 : 0);
        if (frand(s) < 0.22f && st % 2 == 0) q.lead[i] = q.root + 36 + deg(ch + (int)(xrand(s) % 5));
        // drums: bit0 kick, bit1 snare, bit2 hat
        if (st % 4 == 0) q.drum[i] |= 1;
        if (q.style == 2 && st == 10) q.drum[i] |= 1;
        if (st == 4 || st == 12) q.drum[i] |= 2;
        if (st % 2 == 1) q.drum[i] |= 4;
    }
}
static void seqStep(Seq& q) {
    int i = q.step % 64;
    float stepDur = 60.0f / q.bpm / 4;
    auto push = [&](int wave, float f0, float f1, float dur, float vol, float duty) {
        Voice v = { wave, f0, f1, dur, 0, vol * g_musVol, duty, 0, 0, 0xBEEF + (uint32_t)i * 31, 0 }; a_voices.push_back(v);
    };
    if (q.bass[i] >= 0) push(WV_TRI, noteHz((float)q.bass[i]), noteHz((float)q.bass[i]), stepDur * 1.8f, 0.42f, 0.5f);
    if (q.bass[i] >= 0) push(WV_SQUARE, noteHz((float)q.bass[i]), noteHz((float)q.bass[i]), stepDur * 1.2f, 0.08f, 0.5f);
    if (q.arp[i] >= 0) push(WV_SQUARE, noteHz((float)q.arp[i]), noteHz((float)q.arp[i]), stepDur * 0.9f, 0.07f, 0.25f);
    if (q.lead[i] >= 0) push(WV_SQUARE, noteHz((float)q.lead[i]), noteHz((float)q.lead[i]) * 0.995f, stepDur * 3.5f, 0.10f, 0.5f);
    if (q.drum[i] & 1) push(WV_KICK, 150, 40, 0.16f, 0.55f, 0.5f);
    if (q.drum[i] & 2) { push(WV_NOISE, 5000, 2000, 0.14f, 0.22f, 0.5f); push(WV_TRI, 220, 160, 0.08f, 0.2f, 0.5f); }
    if (q.drum[i] & 4) push(WV_NOISE, 14000, 12000, 0.03f, 0.07f, 0.5f);
    q.step++;
}
static void audioRender(int16_t* out, int n) {
    EnterCriticalSection(&g_acs);
    for (auto& v : g_pending) { v.vol *= g_sfxVol; a_voices.push_back(v); }
    g_pending.clear();
    if (g_musDirty) {
        g_musDirty = false;
        bool same = a_seq.play && g_musReq.play && a_seq.seed == g_musReq.seed;
        if (!same) {
            a_seq.play = g_musReq.play; a_seq.seed = g_musReq.seed; a_seq.bpm = g_musReq.bpm; a_seq.root = g_musReq.root; a_seq.style = g_musReq.style;
            a_seq.step = 0; a_seq.stepAcc = 0; seqBuild(a_seq);
        }
    }
    LeaveCriticalSection(&g_acs);
    double stepLen = SR * 60.0 / a_seq.bpm / 4;
    for (int i = 0; i < n; i++) {
        if (a_seq.play && g_musicOn) {
            a_seq.stepAcc -= 1;
            if (a_seq.stepAcc <= 0) { a_seq.stepAcc += stepLen; seqStep(a_seq); }
        }
        float mix = 0;
        for (auto& v : a_voices) {
            if (v.delay > 0) { v.delay -= 1.0f / SR; continue; }
            if (v.t < v.dur) { mix += voiceSample(v); v.t += 1.0f / SR; }
        }
        mix = mix / (1 + fabsf(mix) * 0.6f);
        out[i] = (int16_t)tclamp((int)(mix * 26000), -32767, 32767);
        if ((i & 255) == 0) a_voices.erase(std::remove_if(a_voices.begin(), a_voices.end(), [](const Voice& v) { return v.delay <= 0 && v.t >= v.dur; }), a_voices.end());
    }
}

static HWAVEOUT g_wo;
static const int ABUF = 1024, NBUF = 4;
static WAVEHDR g_hdr[NBUF];
static int16_t g_abuf[NBUF][ABUF];
static HANDLE g_aev;
static DWORD WINAPI audioThread(LPVOID) {
    for (int b = 0; b < NBUF; b++) { audioRender(g_abuf[b], ABUF); waveOutWrite(g_wo, &g_hdr[b], sizeof(WAVEHDR)); }
    for (;;) {
        WaitForSingleObject(g_aev, 100);
        for (int b = 0; b < NBUF; b++) if (g_hdr[b].dwFlags & WHDR_DONE) { audioRender(g_abuf[b], ABUF); waveOutWrite(g_wo, &g_hdr[b], sizeof(WAVEHDR)); }
    }
    return 0;
}
static void audioInit() {
    InitializeCriticalSection(&g_acs);
    WAVEFORMATEX wf = {}; wf.wFormatTag = WAVE_FORMAT_PCM; wf.nChannels = 1; wf.nSamplesPerSec = SR; wf.wBitsPerSample = 16;
    wf.nBlockAlign = 2; wf.nAvgBytesPerSec = SR * 2;
    g_aev = CreateEventA(0, FALSE, FALSE, 0);
    if (waveOutOpen(&g_wo, WAVE_MAPPER, &wf, (DWORD_PTR)g_aev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) return;
    for (int b = 0; b < NBUF; b++) {
        g_hdr[b] = {}; g_hdr[b].lpData = (LPSTR)g_abuf[b]; g_hdr[b].dwBufferLength = ABUF * 2;
        waveOutPrepareHeader(g_wo, &g_hdr[b], sizeof(WAVEHDR));
    }
    g_audioOk = true;
    CreateThread(0, 0, audioThread, 0, 0, 0);
}
