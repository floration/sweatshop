// audio.h - every sound is synthesised at startup, and the music is played live by a little synth in the mixer:
// 140 bpm, four-on-the-floor kick, offbeat hats, a rolling sixteenth bass and a bright arpeggio. waveOut, no libraries.
#pragma once
#include "base.h"
#include "sf2.h"
#include <windows.h>
#include <mmsystem.h>

// ---- "Coral Deep", the underwater theme: an original slow piece, 72 bpm, eight two-bar chords (~53 s a loop),
// played on goochie's DKC soundfont (sf2.h is the sampler). Winter Chill pads over Slow Strings, choir second time round,
// Acoustic Bass on the roots, an E-Piano figure whose six notes drift against the sixteen-step chords, Glockenspiel
// sparkles, a sparse Pan Flute lead, hushed Coral+Mines kit percussion, Droplet bubbles, a ping-pong echo. Stereo.
struct Deep {
    static const int RATE = 44100;
    static float mtof(float m) { return 440.0f * powf(2.0f, (m - 69) / 12.0f); }
    // the chords: sub root, then a four-note voicing. Dbmaj9, Bbm9, Gbmaj7#11, Ab sus(9), Fm9, Gbmaj9, Ebm11, then Amaj7#11 to drift back
    struct Ch { int sub; int v[4]; };
    static constexpr Ch CH[8] = { { 37, { 53, 56, 60, 63 } }, { 34, { 56, 60, 61, 65 } }, { 30, { 58, 60, 61, 65 } }, { 32, { 54, 58, 61, 63 } },
                       { 29, { 56, 60, 63, 67 } }, { 30, { 58, 61, 65, 68 } }, { 39, { 54, 58, 61, 68 } }, { 33, { 56, 61, 63, 64 } } };
    // the lead: chord, eighth step, note, length in eighths
    struct Mn { int ch, st, note, len; };
    static constexpr Mn MEL[23] = { { 0, 4, 68, 4 }, { 0, 8, 65, 2 }, { 0, 10, 63, 6 }, { 1, 2, 73, 3 }, { 1, 5, 72, 3 }, { 1, 8, 68, 8 },
                         { 2, 4, 65, 2 }, { 2, 6, 68, 2 }, { 2, 8, 72, 8 }, { 3, 2, 70, 4 }, { 3, 6, 68, 2 }, { 3, 8, 63, 8 },
                         { 4, 4, 67, 4 }, { 4, 8, 68, 2 }, { 4, 10, 72, 6 }, { 5, 2, 73, 3 }, { 5, 5, 77, 3 }, { 5, 8, 75, 8 },
                         { 6, 4, 73, 2 }, { 6, 6, 70, 2 }, { 6, 8, 68, 8 }, { 7, 4, 68, 4 }, { 7, 8, 75, 4 } };
    // the instruments, all from goochie's soundfont (the "Exp" DKC set), loaded once from the bytes baked into the exe
    static SF2& font() { static SF2 f; static bool tried = false; if (!tried) { tried = true; static const u8 B[] = {
#include "sf_deep.inc"
        }; f.load(B, sizeof B); LOG("deep soundfont: %s, %zu presets", f.ok ? "ok" : "MISSING", f.presets.size()); } return f; }
    const SF2::Preset *pPad = 0, *pStr = 0, *pChoir = 0, *pBass = 0, *pKeys = 0, *pGlock = 0, *pLead = 0, *pKit = 0, *pDrop = 0, *pAmb = 0;
    std::vector<SF2::Voice> dry, wet;   // wet ones also feed the echo
    double t = 0; int lastStep = -1; u32 r = 777; float leadOff = -1;
    std::vector<float> dL, dR; size_t iL = 0, iR = 0; float lpL = 0, lpR = 0;
    float bubWait = 3; int bubLeft = 0; float bubPan = 0;
    bool meter = false; double msq[6] = {};   // test only: per-part energy (dry, wet, echo, -, -, -)
    float rn() { return rnd01(r); }
    void init() {
        dL.assign((size_t)(RATE * 60.0 / 72 / 2 * 1.5), 0.0f); dR.assign((size_t)(RATE * 60.0 / 72), 0.0f);
        SF2& f = font(); if (!f.ok) return;
        pPad = f.findName("Winter Chill"); pStr = f.findName("Slow Strings"); pChoir = f.findName("Slow Choir"); pBass = f.findName("Acoustic Bass");
        pKeys = f.findName("E-Piano"); pGlock = f.findName("Glacial Glock"); pLead = f.findName("Pan Flute"); pKit = f.find(128, 10); pDrop = f.findName("Droplet"); pAmb = f.findName("Dark Ambience");
        const SF2::Preset* all[] = { pPad, pStr, pChoir, pBass, pKeys, pGlock, pLead, pKit, pDrop, pAmb }; int miss = 0; for (auto* p : all) if (!p) miss++;
        if (miss) LOG("deep soundfont: %d instruments missing", miss);
    }
    void on(std::vector<SF2::Voice>& v, const SF2::Preset* p, int note, int vel, float g, float pan, int id = 0) { font().noteOn(v, p, note, vel, g, pan, RATE, id); }
    enum { ID_PAD = 1, ID_BASS = 2, ID_LEAD = 3 };
    void sample(float& L, float& R, float inten) {
        L = R = 0; SF2& f = font(); if (!f.ok) return;
        const double E = 60.0 / 72.0 / 2.0; t += 1.0 / RATE; int step = (int)(t / E);
        int s = step & 15, ci = (step >> 4) & 7, loop = step >> 7; const Ch& c = CH[ci];
        if (step != lastStep) {
            lastStep = step;
            if (s == 0) {   // a new chord: pads swell in on the voicing, the bass lands on the root
                SF2::noteOff(dry, ID_PAD); SF2::noteOff(dry, ID_BASS);
                for (int i = 0; i < 4; i++) { float pan = (i - 1.5f) * .4f; on(dry, pPad, c.v[i], 78, .9f, pan, ID_PAD); on(dry, pStr, c.v[i] - 12, 64, .45f, -pan, ID_PAD); }
                if (loop & 1) for (int i = 2; i < 4; i++) on(dry, pChoir, c.v[i], 60, .5f, (i - 2.5f) * .6f, ID_PAD);
                on(dry, pBass, c.sub + 12, 96, 1.0f, 0, ID_BASS);
                if (s == 0 && ci == 0) on(dry, pAmb, 49, 70, .7f, 0);   // a dark swell at the top of every loop
            }
            if (s == 10) on(dry, pBass, c.sub + 12, 70, .8f, 0, ID_BASS);
            {   // the e-piano figure: up-and-back over the voicing, six long against sixteen, so it drifts against the chords
                static const int P[6] = { 0, 1, 2, 3, 2, 1 }; int k = step % 6; int n = c.v[P[k]] + 12;
                bool rest = (s == 15 && (ci & 1)) || (step < 16 && s < 8);
                if (!rest) on(wet, pKeys, n, (s & 3) == 0 ? 80 : 58, .8f, (k - 2.5f) * .25f);
                if ((loop & 1) && (s & 7) == 7) on(wet, pGlock, n + 12, 64, .5f, (k - 2.5f) * -.3f);   // second time round, a sparkle at the end of each bar
            }
            if (loop % 3 != 2) for (const Mn& m : MEL) if (m.ch == ci && m.st == s) { SF2::noteOff(wet, ID_LEAD); on(wet, pLead, m.note, 92, .9f, .05f, ID_LEAD); leadOff = (float)(t + m.len * E * .92); }
            // hushed percussion from the Coral+Mines kit: soft kick, low toms, offbeat hats, a tambourine now and then
            float pv = .5f + .5f * inten;
            if (s == 0) on(dry, pKit, 48, (int)(70 * pv + 20), .7f, 0);
            if (s == 6 || s == 11) on(dry, pKit, 55, (int)(60 * pv + 15), .6f, s == 6 ? -.3f : .3f);
            if (s & 1) on(dry, pKit, 54, (int)(((s & 3) == 3 ? 48 : 34) * pv + 10), .35f, .35f);
            if (s == 12 && (ci & 1)) on(dry, pKit, 51, 50, .3f, -.4f);
        }
        if (leadOff >= 0 && t >= leadOff) { SF2::noteOff(wet, ID_LEAD); leadOff = -1; }
        // bubbles: droplets, a few at a time
        bubWait -= 1.0f / RATE; if (bubWait <= 0) { if (bubLeft <= 0) { bubLeft = 2 + (int)(rn() * 4); bubPan = rn() * 1.6f - .8f; } bubLeft--;
            on(wet, pDrop, 66 + (int)(rn() * 18), 70, .5f, bubPan); bubWait = bubLeft > 0 ? .07f + rn() * .16f : 2.5f + rn() * 5; }
        float dl = 0, dr = 0, wl = 0, wr = 0; const float dt = 1.0f / RATE;
        f.render(dry, dl, dr, dt); f.render(wet, wl, wr, dt);
        // a ping-pong echo on the wet voices
        float send = (wl + wr) * .5f;
        float oL = dL[iL], oR = dR[iR]; lpL += (oL - lpL) * .25f; lpR += (oR - lpR) * .25f;
        dL[iL] = send + lpR * .46f; dR[iR] = lpL * .46f; if (++iL >= dL.size()) iL = 0; if (++iR >= dR.size()) iR = 0;
        float fadeIn = clampf((float)t / 2, 0, 1);
        L = (dl + wl + oL * .55f) * fadeIn; R = (dr + wr + oR * .55f) * fadeIn;
        if (meter) { msq[0] += dl * dl; msq[1] += wl * wl; msq[2] += oL * oL * .3f; }
    }
};

enum Snd { S_LASER, S_HIT, S_BOOM, S_BIGBOOM, S_ESHOT, S_HURT, S_GRAZE, S_ROLL, S_DIVE, S_CLEAR, S_HEAL, S_UI, S_START, S_OVER, S_WARN, S_BLIP, S_COUNT };

struct Audio {
    static const int RATE = 44100, N = 512, BUFS = 8;   // ~93 ms queued: enough slack that a slow frame never starves the device
    volatile long underruns = 0; volatile bool recording = false; std::vector<short> rec;   // F9 records exactly what goes to the speakers
    struct Voice { const std::vector<float>* s; double pos, rate; float l, r; };
    std::vector<float> snd[S_COUNT]; std::vector<Voice> voices; CRITICAL_SECTION cs; HWAVEOUT dev; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev, th; volatile bool quit; bool ok; volatile float volume, musicK, intensity, deep = 1;   // deep: 1 plays the underwater theme, 0 the sunset synthwave
    u32 r; Deep dp; float deepMix = 1;
    // the music synth
    double mt; int lastStep; float bassF, bassEnv, bassPh, bl1, bl2, kickEnv, kickPh, snEnv, hatEnv, hatOpen, arpF, arpEnv, arpPh, padPh[6], padLp, hp1;
    int chordNow;

    float n() { return rnd01(r) * 2 - 1; }
    template<class F> void make(int id, float secs, F f) { snd[id].resize((size_t)(secs * RATE)); for (size_t i = 0; i < snd[id].size(); i++) snd[id][i] = f(i / (float)RATE); float pk = 1e-6f; for (float x : snd[id]) pk = tmax(pk, fabsf(x)); size_t m = snd[id].size(); for (size_t i = 0; i < m; i++) { float e = tmin(1.0f, (m - i) / 300.0f); snd[id][i] *= e / pk; } }
    void synth() {
        r = 12345; float a = 0, b = 0, c = 0;
        c = 0; make(S_LASER, 0.16f, [&](float t) {   // a bright zap that drops in pitch
            float f = 2400 * expf(-t * 22) + 380; c += f / RATE; float sq = (c - floorf(c)) < .5f ? 1.0f : -1.0f; float tri = fabsf((c - floorf(c)) * 4 - 2) - 1;
            return (sq * .35f + tri * .65f) * expf(-t * 18) + n() * .08f * expf(-t * 60); });
        make(S_HIT, 0.07f, [&](float t) { return (sinf(2 * PI * 1600 * t) * .6f + n() * .5f) * expf(-t * 70); });
        a = b = 0; make(S_BOOM, 1.1f, [&](float t) {
            float x = n(); a += (x - a) * (0.25f * expf(-t * 3) + 0.03f); b += (a - b) * 0.08f;
            return a * expf(-t * 5) * 1.6f + b * expf(-t * 3) * 2.5f + sinf(2 * PI * (90 * expf(-t * 6) + 40) * t) * expf(-t * 7) * 1.2f; });
        a = b = 0; make(S_BIGBOOM, 2.8f, [&](float t) {
            float x = n(); a += (x - a) * (0.2f * expf(-t * 2) + 0.02f); b += (a - b) * 0.04f; float crackle = (rnd01(r) < 0.004f * expf(-t)) ? n() * 3 : 0;
            return a * expf(-t * 2.2f) * 1.5f + b * expf(-t * 1.2f) * 3.0f + sinf(2 * PI * (70 * expf(-t * 3) + 28) * t) * expf(-t * 2.5f) * 1.4f + crackle; });
        c = 0; make(S_ESHOT, 0.10f, [&](float t) { float f = 1100 - 4000 * t; c += f / RATE; return sinf(2 * PI * c) * expf(-t * 35); });
        a = b = 0; make(S_HURT, 0.7f, [&](float t) {
            float x = n(); a += (x - a) * 0.4f; c += (220 * expf(-t * 4) + 60) / RATE; float sq = (c - floorf(c)) < .5f ? 1.0f : -1.0f;
            return (x - a) * expf(-t * 14) * 1.2f + sq * .6f * expf(-t * 6) + a * expf(-t * 5); });
        make(S_GRAZE, 0.05f, [&](float t) { return sinf(2 * PI * 3200 * t) * expf(-t * 90); });
        a = b = 0; make(S_ROLL, 0.6f, [&](float t) {   // a whoosh that sweeps up then away
            float x = n(); float k = 0.02f + 0.25f * sinf(PI * t / 0.6f); a += (x - a) * k; b += (a - b) * k; return (a - b) * sinf(PI * t / 0.6f); });
        c = 0; make(S_DIVE, 0.6f, [&](float t) { float f = 300 + 1500 * t * t; c += f / RATE; float s = (c - floorf(c)) * 2 - 1; return s * .5f * smooth(0, .05f, t) * (1 - t / 0.6f) + sinf(2 * PI * c * .5f) * .3f; });
        make(S_CLEAR, 0.8f, [&](float t) { static const float F[4] = { 880, 1108.7f, 1318.5f, 1760 }; float v = 0; for (int i = 0; i < 4; i++) { float u = t - i * .07f; if (u > 0) v += sinf(2 * PI * F[i] * u) * expf(-u * 6); } return v; });
        make(S_HEAL, 0.9f, [&](float t) { static const float F[5] = { 523.3f, 659.3f, 784, 1046.5f, 1318.5f }; float v = 0; for (int i = 0; i < 5; i++) { float u = t - i * .09f; if (u > 0) v += (sinf(2 * PI * F[i] * u) + .3f * sinf(4 * PI * F[i] * u)) * expf(-u * 5); } return v; });
        make(S_UI, 0.06f, [&](float t) { return sinf(2 * PI * 660 * t) * expf(-t * 60); });
        c = 0; make(S_START, 1.0f, [&](float t) { float f = 200 + 1400 * t; c += f / RATE; return ((c - floorf(c)) * 2 - 1) * .5f * (1 - t) + sinf(2 * PI * c * 2) * .3f * (1 - t); });
        c = 0; make(S_OVER, 2.2f, [&](float t) { float f = 440 * expf(-t * 1.2f); c += f / RATE; float s = (c - floorf(c)) < .5f ? 1.0f : -1.0f; return s * .4f * expf(-t * 1.2f) + sinf(2 * PI * c * .5f) * .5f * expf(-t); });
        make(S_BLIP, 0.05f, [&](float t) { float s = fmodf(t * 520, 1.0f) < .5f ? 1.0f : -1.0f; return s * .6f * expf(-t * 40) + sinf(2 * PI * 1040 * t) * .3f * expf(-t * 60); });
        make(S_WARN, 1.2f, [&](float t) { float on = fmodf(t, .3f) < .18f ? 1.0f : 0.0f; float f = fmodf(t, .6f) < .3f ? 880.0f : 660.0f; return ((sinf(2 * PI * f * t) > 0) ? .5f : -.5f) * on; });
    }
    static DWORD WINAPI thread(LPVOID p) { ((Audio*)p)->run(); return 0; }
    void run() { while (!quit) { WaitForSingleObject(ev, 50); int nd = 0; for (int i = 0; i < BUFS; i++) if (hdr[i].dwFlags & WHDR_DONE) nd++; if (nd == BUFS) underruns++;   // every buffer had drained: the device ran dry
        for (int i = 0; i < BUFS && !quit; i++) if (hdr[i].dwFlags & WHDR_DONE) { mixInto(buf[i]); hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } } }
    static float mtof(float m) { return 440.0f * powf(2.0f, (m - 69) / 12.0f); }
    float music() {
        const double six = 60.0 / 140.0 / 4.0; mt += 1.0 / RATE; int step = (int)(mt / six);
        static const int ROOT[4] = { 45, 41, 36, 43 };   // A minor, F, C, G
        static const int THIRD[4] = { 3, 4, 4, 4 };
        static const int BASS[16] = { 0, 0, 12, 0, 0, 7, 0, 12, 0, 0, 12, 0, 10, 12, 7, 12 };
        if (step != lastStep) {
            lastStep = step; int s16 = step & 15, bar = step / 16; chordNow = bar & 3; int root = ROOT[chordNow];
            bassF = mtof((float)(root - 12 + BASS[s16])); bassEnv = 1;
            if ((s16 & 3) == 0) { kickEnv = 1; kickPh = 0; }
            if (s16 == 4 || s16 == 12) snEnv = 1;
            if ((s16 & 1) == 0) { hatEnv = (s16 & 3) == 2 ? 1.0f : .45f; hatOpen = (s16 & 3) == 2 ? 1.0f : 0.0f; }
            int arp[4] = { 0, THIRD[chordNow], 7, 12 }; int up = (bar / 4) & 1;
            if (intensity > .2f || up) { arpF = mtof((float)(root + 24 + arp[(s16 * 3 + (s16 >> 2)) & 3] + (s16 >= 8 && up ? 12 : 0))); arpEnv = 1; }
        }
        float sec = (float)(mt - step * six);
        bassPh += bassF / RATE; bassPh -= floorf(bassPh); float saw = bassPh * 2 - 1; bassEnv *= 0.99988f; float cut = 0.04f + 0.30f * expf(-sec * 14); bl1 += (saw - bl1) * cut; bl2 += (bl1 - bl2) * cut; float bass = bl2 * bassEnv;
        kickEnv *= 0.99955f; kickPh += (45 + 140 * kickEnv * kickEnv * kickEnv) / RATE; float kick = sinf(2 * PI * kickPh) * kickEnv * kickEnv * 1.4f;
        float x = n(); snEnv *= 0.99935f; float snare = (x * .8f + sinf(2 * PI * 190 * (float)mt) * .4f) * snEnv * snEnv;
        hp1 += (x - hp1) * .55f; hatEnv *= hatOpen > 0 ? 0.9996f : 0.9988f; float hat = (x - hp1) * hatEnv * .55f;
        arpPh += arpF / RATE; arpPh -= floorf(arpPh); arpEnv *= 0.99975f; float pul = arpPh < .3f ? 1.0f : -1.0f; float arp = (pul * .5f + sinf(2 * PI * arpPh) * .5f) * arpEnv * arpEnv * .5f;
        float pad = 0; int root = ROOT[chordNow]; int nt[3] = { root + 12, root + 12 + THIRD[chordNow], root + 19 };
        for (int i = 0; i < 3; i++) { float f = mtof((float)nt[i]); for (int k = 0; k < 2; k++) { float& ph = padPh[i * 2 + k]; ph += f * (k ? 1.005f : 0.995f) / RATE; ph -= floorf(ph); pad += ph * 2 - 1; } }
        padLp += (pad * .12f - padLp) * 0.02f;
        float drums = kick * .9f + snare * .45f + hat * .5f;
        return bass * .75f + drums * (.35f + .65f * intensity) + arp * (.25f + .45f * intensity) + padLp * .6f;
    }
    void mixInto(short* o) {
        static float m[N * 2];
        float mk = musicK;
        for (int i = 0; i < N; i++) {
            deepMix += (deep - deepMix) * .00003f; float l = 0, rr = 0;
            if (mk > .001f && deepMix < .999f) { float s = music() * (1 - deepMix); l += s; rr += s; }
            if (mk > .001f && deepMix > .001f) { float a, b; dp.sample(a, b, intensity); l += a * deepMix * 1.6f; rr += b * deepMix * 1.6f; }
            m[i * 2] = l * mk * .30f; m[i * 2 + 1] = rr * mk * .30f; }
        EnterCriticalSection(&cs);
        for (size_t k = 0; k < voices.size();) { Voice& v = voices[k]; const std::vector<float>& s = *v.s; bool done = false;
            for (int i = 0; i < N; i++) { size_t p = (size_t)v.pos; if (p + 1 >= s.size()) { done = true; break; } float fr = (float)(v.pos - p), xx = s[p] + (s[p + 1] - s[p]) * fr; m[i * 2] += xx * v.l; m[i * 2 + 1] += xx * v.r; v.pos += v.rate; }
            if (done) { voices[k] = voices.back(); voices.pop_back(); } else k++; }
        LeaveCriticalSection(&cs);
        float vol = volume; for (int i = 0; i < N * 2; i++) { float xx = m[i] * vol; xx = xx / (1 + fabsf(xx) * 0.5f) * 1.2f; o[i] = (short)(clampf(xx, -1, 1) * 32000); }
        if (recording && rec.size() < (size_t)RATE * 2 * 300) rec.insert(rec.end(), o, o + N * 2);
    }
    // write what was recorded to a .wav next to the exe
    bool saveRecording(const char* path) {
        recording = false; Sleep(120); if (rec.empty()) return false; FILE* f = fopen(path, "wb"); if (!f) return false;
        u32 data = (u32)rec.size() * 2; auto w32 = [&](u32 x) { fwrite(&x, 4, 1, f); }; auto w16 = [&](u16 x) { fwrite(&x, 2, 1, f); };
        fwrite("RIFF", 1, 4, f); w32(36 + data); fwrite("WAVEfmt ", 1, 8, f); w32(16); w16(1); w16(2); w32(RATE); w32(RATE * 4); w16(4); w16(16); fwrite("data", 1, 4, f); w32(data); fwrite(rec.data(), 2, rec.size(), f); fclose(f);
        LOG("audio: recorded %.1f s to %s", rec.size() / 2.0 / RATE, path); rec.clear(); return true;
    }
    void init(float vol) {
        ok = false; volume = vol; quit = false; musicK = 0; intensity = 0; resetMusic();
        InitializeCriticalSection(&cs); synth(); WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4;
        ev = CreateEventA(0, FALSE, FALSE, 0); if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { LOG("audio: no output device, running silent"); return; }
        memset(hdr, 0, sizeof hdr); for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; memset(buf[i], 0, sizeof buf[i]); waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); }
        ok = true; th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL); LOG("audio: on");
    }
    void resetMusic() {
        mt = 0; lastStep = -1; bassF = 55; bassEnv = 0; bassPh = bl1 = bl2 = 0; kickEnv = kickPh = snEnv = hatEnv = hatOpen = 0; arpF = 440; arpEnv = arpPh = 0; memset(padPh, 0, sizeof padPh); padLp = hp1 = 0; chordNow = 0; dp = Deep(); dp.init();
    }
    void shutdown() { if (!ok) return; LOG("audio: %ld underruns this session", underruns); quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutClose(dev); ok = false; }
    // pan -1 (left) .. 1 (right)
    void play(int id, float gain, float pan = 0, float rate = 1) { if (!ok) return; pan = clampf(pan, -1, 1); Voice v; v.s = &snd[id]; v.pos = 0; v.rate = rate; v.l = gain * sqrtf(.5f * (1 - pan)) * 1.41f; v.r = gain * sqrtf(.5f * (1 + pan)) * 1.41f;
        EnterCriticalSection(&cs); if (voices.size() < 40) voices.push_back(v); LeaveCriticalSection(&cs); }
};
