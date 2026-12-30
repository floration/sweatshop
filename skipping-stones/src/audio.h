// audio.h - nothing is recorded. A stone rings with a few short modes whose pitch comes from its rock and size, water slaps and leaves a
// bubble that sings, and the mountains answer about a second later. Under it wind in the trees, the lake on the pebbles, and a loon.
#pragma once
#include "base.h"

struct Audio {
    static const int RATE = 48000, N = 480, BUFS = 4, MODES = 6, MAXV = 90, MAXN = 60;
    struct Voice { bool on; int n, delay, age, life; float a1[MODES], a2[MODES], g[MODES], y1[MODES], y2[MODES], plen, l, r, lp, zl; };
    struct Puff { bool on; int delay, age, life; float amp, atk, dec, f0, f1, q, z1, z2, l, r, lp, zl, sing, ph, s0, s1, sdec; };
    Voice v[MAXV]; Puff nv[MAXN]; std::mutex mx; HWAVEOUT dev = 0; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev = 0, th = 0; volatile bool quit = false; bool live = false; u32 seed = 77; float peak = 0; int blown = 0;
    vec3 ear = V(0, 1.6f, 0), right = V(1, 0, 0); volatile float volume = .8f, wind = 2, shoreD = 5, duck = 1;
    std::vector<float> echo, dl[4]; int ep = 0, dp[4] = {}; float dz[4] = {}, ez[3] = {}, fz[16] = {}, hx[2] = {}, hy[2] = {}, lim = 1, sW = 2, sS = 5; double lapT = 0; int loon = RATE * 14; float loonT = -1, loonP = 0, loonK = 1, loonPan = 0;

    // Voices of animals: a few notes that slide, with overtones, trembling and some hoarseness
    struct Note { float t, d, f0, f1, a, vib = 0, much = 0; }; static const int MAXS = 26, MAXK = 16; struct Song { bool on; int delay, age, life, n, at, nh; Note k[MAXK]; float ph, h[9], l, r, lp, zl, rasp, nz; }; Song sg[MAXS]; volatile float crick = 0, loonSide = 0; volatile bool loonUp = true; std::atomic<int> loonCalls{ 0 }; double crT = 0;
    void sing(vec3 p, float ref, float amp, const std::vector<Note>& notes, const std::vector<float>& over = {}, float rasp = 0, float pitch = 1) {
        std::lock_guard<std::mutex> g(mx); Song* s = 0; for (Song& x : sg) if (!x.on) { s = &x; break; } if (!s) return; *s = Song(); int de; place(p, ref, s->l, s->r, s->lp, de); s->delay = de; s->rasp = rasp; s->h[0] = 1; s->nh = 1; for (size_t i = 0; i < over.size() && i < 8; i++) s->h[s->nh++] = over[i]; float sum = 0; for (int i = 0; i < s->nh; i++) sum += fabsf(s->h[i]); for (int i = 0; i < s->nh; i++) s->h[i] /= sum;
        for (const Note& q : notes) if (s->n < MAXK) { Note& o = s->k[s->n++]; o = q; o.f0 *= pitch; o.f1 *= pitch; o.a *= amp; s->life = tmax(s->life, (int)((q.t + q.d) * RATE) + 200); } s->on = true;
    }
    float w() { return (rndu(seed) >> 8) * (2.f / 16777216.f) - 1; }
    float u(float a, float b) { return a + (b - a) * ((rndu(seed) >> 8) * (1.f / 16777216.f)); }
    void place(vec3 p, float ref, float& l, float& r, float& lp, int& delay) { vec3 t = p - ear; float d = len(t), g = ref / (ref + d), pan = d > .05f ? clampf(dot(t, right) / d, -1, 1) * smooth(.1f, 1.5f, d) : 0; l = g * sqrtf(.5f - .4f * pan); r = g * sqrtf(.5f + .4f * pan); lp = clampf(1.02f - d * .006f, .2f, 1); delay = (int)(d / 343 * RATE); }
    void ring(vec3 p, float ref, float f, float damp, float amp, float hard, float later = 0) {   // a stone struck
        std::lock_guard<std::mutex> g(mx); Voice* b = 0; for (Voice& x : v) if (!x.on) { b = &x; break; } if (!b) return; memset(b, 0, sizeof *b); int de; place(p, ref, b->l, b->r, b->lp, de); b->delay = de + (int)(later * RATE); b->plen = tmax(2.f, 9 - hard * 6); static const float K[MODES] = { 1, 1.63f, 2.31f, 3.07f, 4.18f, 5.5f };
        for (int i = 0; i < MODES; i++) { float fi = f * K[i] * u(.96f, 1.04f); if (fi > 17000) break; float tau = damp / (1 + i * .5f), r = expf(-1 / (tau * RATE)), w0 = TAU * fi / RATE; b->a1[i] = 2 * r * cosf(w0); b->a2[i] = -r * r; b->g[i] = amp * sinf(w0) * u(.5f, 1) * (i ? .8f / (1 + i * (1.3f - hard)) : 1); b->n++; b->life = tmax(b->life, (int)(tau * 7 * RATE)); } b->on = true;
    }
    void puff(vec3 p, float ref, float amp, float atk, float dec, float f0, float f1, float q, float sing = 0, float s0 = 0, float s1 = 0, float sdec = .05f, float later = 0) {
        std::lock_guard<std::mutex> g(mx); Puff* n = 0; for (Puff& x : nv) if (!x.on) { n = &x; break; } if (!n) return; memset(n, 0, sizeof *n); int de; place(p, ref, n->l, n->r, n->lp, de); n->delay = de + (int)(later * RATE); n->amp = amp; n->atk = tmax(atk, .0004f); n->dec = dec; n->f0 = f0; n->f1 = f1; n->q = q; n->sing = sing; n->s0 = s0; n->s1 = s1; n->sdec = sdec; n->life = (int)((atk + tmax(dec, sdec) * 7) * RATE); n->on = true;
    }
    static float tone(float pitch, float radius) { return 2350 * pitch * .042f / tmax(radius, .012f); }
    void skip(vec3 p, float pitch, float radius, float speed, float force, float mass) {   // the tick, the slap, the little bubble
        float k = clampf(speed / 20, .12f, 1.3f), hit = clampf(force / (mass * 1200), .15f, 1.2f), f = tone(pitch, radius) * (.88f + .20f * k); ring(p, 9, f, .010f + .010f / tmax(.5f, pitch), .34f * (.4f + .6f * k) * (.5f + .5f * hit), .45f + .4f * k); puff(p, 9, .30f * (.35f + .65f * hit) * (.5f + .5f * k), .0012f, .016f + .02f * radius / .04f, 5200, 1500, .7f, .16f * hit, 620 / (radius / .04f), 1250 / (radius / .04f), .035f);
    }
    void plunk(vec3 p, float radius, float speed, float mass) { float b = clampf(powf(mass / .1f, .33f), .5f, 2.4f), s = clampf(speed / 6, .25f, 1.6f); puff(p, 8, .48f * s * b, .002f, .05f * b, 3200, 700, .6f, 1.1f * tmin(1.4f, s * b), 250 / b, 520 / b, .075f * b, .012f); puff(p, 8, .14f * s * b, .02f, .16f * b, 2600, 900, .7f, .20f, 480 / b, 900 / b, .05f, .10f); (void)radius; }
    void drop(vec3 p, float k) { puff(p, 3, .02f * k, .0005f, .004f, 6000, 3000, .8f, .05f * k, u(1100, 2300), u(2400, 3600), .012f); }
    void knock(vec3 p, float pitch, float radius, float speed) { float s = clampf(speed / 6, .05f, 1.4f); ring(p, 5, tone(pitch, radius) * .9f, .012f, .5f * s, .8f); ring(p, 5, u(700, 1100), .008f, .35f * s, .5f); puff(p, 5, .12f * s, .0005f, .008f, 5000, 2000, .7f); }
    void step(vec3 p, float k, bool wade, bool wood) {
        if (wade) { puff(p, 3, .16f * k, .02f, .09f, 1800, 600, .6f, .12f * k, 260, 480, .06f); for (int i = 0; i < 3; i++) puff(p, 3, .05f * k, .003f, .02f, 3000, 1500, .8f, .06f * k, u(500, 900), u(900, 1500), .02f, u(.05f, .3f)); return; }
        if (wood) { puff(p, 3, .07f * k, .008f, .05f, 1500, 500, .6f, .10f * k, 95, 60, .04f); puff(p, 3, .04f * k, .01f, .04f, 5200, 2500, .7f, 0, 0, 0, .1f, .05f); return; }
        puff(p, 3, .11f * k, .004f, .05f, 2800, 1100, .6f, .10f * k, 130, 80, .025f); int n = 7 + (int)u(0, 5); for (int i = 0; i < n; i++) ring(p, 3, u(1900, 5200), .004f, .07f * k * u(.3f, 1), .8f, u(0, .10f)); puff(p, 3, .05f * k, .01f, .05f, 5200, 2600, .8f, 0, 0, 0, .1f, .06f);
    }
    void hollow(vec3 p, float k, float fill) { float f = lerpf(150, 105, fill); puff(p, 3, .10f * k, .001f, .03f, 1500, 500, .8f, .34f * k * (1.15f - fill), f, f * 1.5f, .06f); ring(p, 3, f * 3.7f, .018f, .16f * k * (1.2f - fill), .3f); }   // a plastic bucket is hit
    void wire(vec3 p, float k) { ring(p, 2, u(2300, 2700), .03f, .05f * k, .8f); ring(p, 2, u(1500, 1800), .02f, .05f * k, .6f, .05f); }
    void cloth(float k) { puff(ear, 1, .07f * k, .05f, .05f, 2400, 900, .9f); }
    void pick(float pitch, float radius) { ring(ear, 1, tone(pitch, radius), .010f, .10f, .6f); ring(ear, 1, u(1500, 2500), .005f, .08f, .6f, .02f); puff(ear, 1, .03f, .01f, .03f, 3000, 1500, .7f); }
    void whoosh(float speed) { puff(ear, 1, .12f * clampf(speed / 22, .2f, 1.2f), .06f, .06f, 700 + 40 * speed, 300, 1.4f); }
    void pencil() { puff(ear, 1, .05f, .015f, .03f, 5200, 3600, 1.2f); }

    static bool bad(float f) { u32 b; memcpy(&b, &f, 4); return (b & 0x7fffffff) > 0x4b000000; }
    void mix(short* out) {
        static float L[N], Q[N], S[N]; memset(L, 0, sizeof L); memset(Q, 0, sizeof Q); memset(S, 0, sizeof S); std::lock_guard<std::mutex> g(mx);
        for (Voice& x : v) { if (!x.on) continue; for (int i = 0; i < N; i++) { if (x.delay > 0) { x.delay--; continue; } float e = x.age < x.plen ? sinf(PI * (x.age + .5f) / x.plen) * 2 / sqrtf(x.plen) : 0, s = 0; for (int k = 0; k < x.n; k++) { float y = x.a1[k] * x.y1[k] + x.a2[k] * x.y2[k] + x.g[k] * e; x.y2[k] = x.y1[k]; x.y1[k] = y; s += y; } x.zl += (s - x.zl) * x.lp; L[i] += x.zl * x.l; Q[i] += x.zl * x.r; S[i] += x.zl * (x.l + x.r) * .5f; x.age++; } if (x.age > x.life || bad(x.zl)) x.on = false; }
        for (Puff& x : nv) { if (!x.on) continue; float f = 0, d = 1 / tmax(.3f, x.q); for (int i = 0; i < N; i++) { if (x.delay > 0) { x.delay--; continue; } float t = x.age / (float)RATE, en = t < x.atk ? t / x.atk : expf(-(t - x.atk) / x.dec); if ((x.age & 15) == 0 || f == 0) f = 2 * sinf(PI * tmin(.16f, (x.f1 + (x.f0 - x.f1) * expf(-t / x.dec)) / RATE)); float hp = w() - x.z1 * tmin(d, 1.7f / tmax(f, .02f) - f * .5f) - x.z2; x.z1 += f * hp; x.z2 += f * x.z1; float s = (x.z2 * .5f + x.z1) * x.amp * en;
            if (x.sing > 0) { x.ph += (x.s1 + (x.s0 - x.s1) * expf(-t / (x.sdec * .8f))) / RATE; s += sinf(TAU * x.ph) * x.sing * expf(-t / x.sdec) * tmin(1.f, t * 500); } x.zl += (s - x.zl) * x.lp; L[i] += x.zl * x.l; Q[i] += x.zl * x.r; S[i] += x.zl * (x.l + x.r) * .5f; x.age++; } if (x.age > x.life || bad(x.zl)) x.on = false; }
        for (Song& x : sg) { if (!x.on) continue; for (int i = 0; i < N; i++) { if (x.delay > 0) { x.delay--; continue; } float t = x.age++ / (float)RATE, s = 0; while (x.at < x.n - 1 && t >= x.k[x.at + 1].t) x.at++; const Note& q = x.k[x.at]; float a = (t - q.t) / q.d; if (a >= 0 && a <= 1) { float f = lerpf(q.f0, q.f1, a) + (q.vib > 0 ? sinf(TAU * q.vib * t) * q.much : 0); x.ph += f / RATE; if (x.ph > 1) x.ph -= floorf(x.ph); x.nz += (w() - x.nz) * .25f; for (int h = 0; h < x.nh && f * (h + 1) < 16000; h++) s += sinf(TAU * x.ph * (h + 1)) * x.h[h]; s = (s * (1 - x.rasp * .5f) + x.nz * x.rasp * (.4f + fabsf(s))) * q.a * tmin(1.f, (t - q.t) * 180) * smooth(1, .72f, a); } x.zl += (s - x.zl) * x.lp; L[i] += x.zl * x.l; Q[i] += x.zl * x.r; S[i] += x.zl * (x.l + x.r) * .4f; } if (x.age > x.life || bad(x.zl)) x.on = false; }
        for (int i = 0; i < N; i++) {
            if (crick > .001f) { crT += 1. / RATE; for (int k = 0; k < 3; k++) { float t = (float)fmod(crT * (1 + k * .043) + k * .31, .92 + k * .17), a = t < .13f ? tmax(0.f, sinf(PI * t / .0433f)) : 0; float s = sinf((float)fmod(crT * (4150. + k * 330.), 1.) * TAU) * a * a * crick * .012f; L[i] += s * (k == 0 ? 1.3f : .5f); Q[i] += s * (k == 1 ? 1.3f : .6f); } }
            if (bad(L[i]) || bad(Q[i]) || bad(S[i])) { L[i] = Q[i] = S[i] = 0; blown++; } sW += (wind - sW) * .00002f; sS += (shoreD - sS) * .0001f; float n = w(), n2 = w();
            fz[0] += (n - fz[0]) * .05f; fz[1] += (fz[0] - fz[1]) * .010f; fz[2] += (w() - fz[2]) * .00002f; fz[3] += (n2 - fz[3]) * .20f; fz[4] += (fz[3] - fz[4]) * .06f; float gust = clampf(.55f + fz[2] * 190, .15f, 1.6f), blow = (.05f + .035f * sW) * gust; float wa = (fz[0] - fz[1]) * blow * .55f, wb = (fz[3] - fz[4]) * blow * .22f;   // needles hiss above the low rush
            lapT += 1. / RATE; float lp = (float)fmod(lapT, 2.9), lq = (float)fmod(lapT * .83 + 1.3, 3.7); auto wash = [](float t) { return t < .35f ? t / .35f : expf(-(t - .35f) * 2.2f); }; fz[5] += (n - fz[5]) * .16f; fz[6] += (fz[5] - fz[6]) * .03f; float lap = (fz[5] - fz[6]) * (wash(lp) + .7f * wash(lq)) * (.03f + .010f * sW) * 5 / (3 + tmax(0.f, sS)); L[i] += wa + wb * .8f + lap; Q[i] += wa * .9f + (fz[3] - fz[4]) * blow * .20f + lap * .85f;
            if (--loon <= 0 && loonUp) { loonT = 0; loonCalls++; loonK = u(.94f, 1.06f); loonPan = loonSide; loon = (int)(u(38, 110) * RATE); } if (loonT >= 0) { float t = loonT, f = t < .5f ? lerpf(620, 700, t / .5f) : t < .75f ? lerpf(700, 1010, (t - .5f) / .25f) : t < 1.7f ? 1010 - 25 * (t - .75f) : lerpf(986, 660, (t - 1.7f) / .7f); float a = smooth(0, .25f, t) * smooth(2.45f, 1.9f, t) * .030f; loonP += f * loonK * (1 + .004f * sinf(t * 31)) / RATE; float s = (sinf(TAU * loonP) + .12f * sinf(TAU * loonP * 2)) * a; L[i] += s * (1 - loonPan) * .5f; Q[i] += s * (1 + loonPan) * .5f; S[i] += s * 1.8f; loonT += 1.f / RATE; if (t > 2.45f) loonT = -1; }
        }
        static const int DL[4] = { 2777, 3671, 4663, 5843 }; int en = (int)echo.size(); static const float TAP[3] = { 1.08f, 1.47f, 2.02f }, TG[3] = { .20f, .12f, .07f };
        for (int i = 0; i < N; i++) {   // the mountains: three far walls, each duller than the one before, smeared by a loose room
            echo[ep] = S[i]; float e = 0; for (int k = 0; k < 3; k++) { float q = echo[(ep - (int)(TAP[k] * RATE) + en) % en]; ez[k] += (q - ez[k]) * (.22f - .05f * k); e += ez[k] * TG[k]; } ep = (ep + 1) % en; float t[4], sum = 0; for (int k = 0; k < 4; k++) { dz[k] += (dl[k][dp[k]] - dz[k]) * .22f; t[k] = dz[k]; sum += t[k]; } float in = e * .9f + S[i] * .012f; for (int k = 0; k < 4; k++) { dl[k][dp[k]] = in + (t[k] - sum * .5f) * .74f; dp[k] = (dp[k] + 1) % DL[k]; }
            float ch[2] = { L[i] + e * .55f + (t[0] + t[2]) * .45f, Q[i] + e * .5f + (t[1] + t[3]) * .45f }; for (int k = 0; k < 2; k++) { float y = ch[k] - hx[k] + .9975f * hy[k]; hx[k] = ch[k]; hy[k] = y; ch[k] = y * volume * duck * 2.0f; } float pk = tmax(fabsf(ch[0]), fabsf(ch[1])), want = pk > .85f ? .85f / pk : 1; lim = want < lim ? want : lim + (1 - lim) * .0001f; for (int k = 0; k < 2; k++) { float y = ch[k] * lim; peak = tmax(peak, fabsf(y)); out[i * 2 + k] = (short)(clampf(y, -1, 1) * 32000); }
        }
    }
    void reset() { memset(v, 0, sizeof v); memset(nv, 0, sizeof nv); for (Song& s : sg) s = Song(); echo.assign(RATE * 5 / 2, 0); static const int DL[4] = { 2777, 3671, 4663, 5843 }; for (int k = 0; k < 4; k++) dl[k].assign(DL[k], 0); }
    static DWORD WINAPI thread(LPVOID p) { ((Audio*)p)->run(); return 0; }
    void run() { while (!quit) { WaitForSingleObject(ev, 50); for (int i = 0; i < BUFS && !quit; i++) if (hdr[i].dwFlags & WHDR_DONE) { mix(buf[i]); hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } } }
    void init() {
        reset(); WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4; ev = CreateEventA(0, FALSE, FALSE, 0); if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { LOG("audio: no output device, running silent"); return; }
        memset(hdr, 0, sizeof hdr); for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; memset(buf[i], 0, sizeof buf[i]); waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } live = true; th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL);
    }
    void shutdown() { if (!live) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutClose(dev); live = false; }
};
static Audio A;
