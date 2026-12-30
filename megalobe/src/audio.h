// audio.h - all sound is synthesized: a dozen short sounds made at the start, and live the city, the wind, whatever you drive, and
// the towers, which groan when they lean.
#pragma once
#include "game.h"
#include <windows.h>
#include <mmsystem.h>

struct Audio {
    static const int RATE = 44100, N = 441, BUFS = 5;
    struct Voice { const std::vector<float>* s; double pos, rate; float g; };
    std::vector<float> snd[E_N]; std::vector<Voice> voices; CRITICAL_SECTION cs; HWAVEOUT dev = 0; WAVEHDR hdr[BUFS]; short buf[BUFS][N * 2]; HANDLE ev = 0, th = 0; volatile bool quit = false; bool ok = false; u32 r = 991;
    volatile float volume = .7f, city = 0, wind = 0, engine = 0, rpm = 0, rotor = 0, rotorV = 0, groan = 0, hall = 0, skid = 0, siren = 0, jet = 0, fan = 0, fanV = 0; // set every frame
    float n() { return rnd01(r) * 2 - 1; }
    template <class T> void make(int id, float secs, T f) { std::vector<float>& s = snd[id]; s.resize((size_t)(secs * RATE)); float pk = 1e-6f; for (size_t i = 0; i < s.size(); i++) s[i] = f(i / (float)RATE), pk = tmax(pk, fabsf(s[i])); for (size_t i = 0; i < s.size(); i++) s[i] *= tmin(1.0f, (s.size() - i) / 300.0f) / pk; }
    static float tone(float f, float t, float d) { return t < 0 ? 0 : sinf(2 * PI * f * t) * expf(-t * d); }
    void synth() {
        float a = 0, b = 0;
        make(E_STEP, .09f, [&](float t) { a += (n() - a) * .22f; return a * expf(-t * 60) + tone(95, t, 60) * .4f; });
        make(E_LAND, .22f, [&](float t) { a += (n() - a) * .15f; return a * expf(-t * 28) * 1.5f + tone(62, t, 24); });
        make(E_CRASH, .75f, [&](float t) { a += (n() - a) * .5f; float s = a * expf(-t * 9) + tone(58, t, 11) * 1.3f; for (int i = 0; i < 7; i++) s += .13f * tone(410 + 233 * i, t - .015f * i * i, 14); return s; });
        make(E_DOOR, .22f, [&](float t) { a += (n() - a) * .3f; return a * expf(-t * 60) + tone(130, t, 30) * .7f + (t > .09f ? tone(210, t - .09f, 50) + n() * expf(-(t - .09f) * 200) : 0); });
        make(E_ROOF, 1.0f, [&](float t) { return tone(1320, t, 9) + tone(1980, t - .09f, 6) + .5f * tone(2640, t - .18f, 5); });
        make(E_RADIO, .16f, [&](float t) { a += (n() - a) * .4f; return a * .5f * expf(-t * 18) + tone(1480, t - .03f, 45) * .5f + tone(990, t - .07f, 45) * .5f; }); // somebody presses the button
        make(E_WON, 2.4f, [&](float t) { static const float F[] = { 392, 494, 587, 784, 988 }; float s = 0; for (int k = 0; k < 5; k++) { const float u = t - (k < 4 ? .13f * k : .62f); s += tone(F[k], u, k < 3 ? 4.f : 2.2f) + .35f * tone(F[k] * 2, u, 6) + .12f * tone(F[k] * 3, u, 9); } return s; });
        make(E_LOST, 1.5f, [&](float t) { return tone(294, t, 4) + .4f * tone(588, t, 7) + tone(277, t - .22f, 4) + tone(196, t - .46f, 2.6f) + .4f * tone(392, t - .46f, 5); });
        make(E_PICK, .45f, [&](float t) { return tone(520, t, 14) + tone(780, t - .1f, 9); });
        make(E_HORN, .5f, [&](float t) { float s = 0; for (float f : { 392.f, 494.f }) for (int h = 1; h < 7; h++) s += sinf(2 * PI * f * h * t) / h; return s * smooth(0, .02f, t) * (1 - smooth(.42f, .5f, t)); });
        make(E_CHUTE, .7f, [&](float t) { a += (n() - a) * (.05f + .5f * smooth(0, .16f, t)); return a * smooth(0, .15f, t) * expf(-t * 5) + tone(70, t - .16f, 14) * 1.2f; });
        make(E_DING, 1.6f, [&](float t) { return tone(1046, t, 3) + .5f * tone(2093, t, 5) + .8f * tone(830, t - .32f, 3); });
        make(E_NOPE, .7f, [&](float t) { return tone(220, t, 5) + tone(165, t - .2f, 5); });
        make(E_CALL, .35f, [&](float t) { return tone(880, t, 16) + tone(1175, t - .12f, 14); });
        make(E_WEB, .34f, [&](float t) { a += (n() - a) * (.12f + .6f * smooth(0, .10f, t)); return a * (expf(-t * 13) + .9f * expf(-(t - .06f) * (t - .06f) * 2600)) + tone(1500 - 2600 * t, t, 26) * .22f; });
        make(E_SLIDE, .55f, [&](float t) { a += (n() - a) * .07f; return a * sinf(PI * clampf(t / .5f, 0, 1)) * 1.6f + tone(74, t - .44f, 40) * .5f; });
        make(E_BOOM, 1.8f, [&](float t) { a += (n() - a) * .06f; auto thud = [&](float u) { return u < 0 ? 0 : a * expf(-u * 7) * 3 + sinf(2 * PI * (46 - 14 * u) * u) * expf(-u * 5); }; return thud(t) + .9f * thud(t - .13f); });
        { std::vector<float> str(RATE / 196, 0.f); for (float& q : str) q = n(); size_t k = 0; float was = 0; make(E_PLUCK, 1.7f, [&](float) { const float q = str[k]; str[k] = .4985f * (q + str[(k + 1) % str.size()]); k = (k + 1) % str.size(); was += (q - was) * .5f; return was; }); } // a string: noise that runs round and round and loses its edges
        make(E_KICK, .26f, [&](float t) { return sinf(2 * PI * (48 * t + 4.2f * (1 - expf(-t * 30)))) * expf(-t * 15) + .2f * n() * expf(-t * 220); });
        make(E_HAT, .07f, [&](float t) { const float x = n(); a += (x - a) * .5f; return (x - a) * expf(-t * 70); });
        make(E_BOUNCE, .20f, [&](float t) { return tone(118 - 60 * t, t, 24) + tone(236, t, 40) * .4f + n() * .12f * expf(-t * 150); });
        make(E_BARK, .42f, [&](float t) { auto w = [&](float u) { if (u < 0 || u > .13f) return 0.f; const float f = 430 - 1500 * u, p = f * u; float s = 0; for (int h = 1; h < 9; h++) s += sinf(2 * PI * p * h) / (1 + fabsf(h - 2.5f)); return (s + n() * .8f) * sinf(PI * u / .13f); }; return w(t) + .8f * w(t - .22f); });
        make(E_WINGS, 1.3f, [&](float t) { a += (n() - a) * .3f; float s = 0; for (int k = 0; k < 4; k++) { const float q = fmodf(t * (12.5f + k * 1.7f) + k * .3f, 1); s += expf(-q * 9); } return a * s * expf(-t * 2.6f); });
        make(E_SPRAY, .9f, [&](float t) { const float x = n(); a += (x - a) * .35f; return (x - a) * smooth(0, .03f, t) * (1 - smooth(.75f, .9f, t)); });
        make(E_UI, .05f, [&](float t) { return tone(720, t, 80) + .3f * n() * expf(-t * 300); }); (void)b;
    }
    float s[16] = {}, ph[16] = {}, lp[16] = {};
    void mixInto(short* o) {
        static float L[N], R[N]; const float want[13] = { city, wind, engine, rpm, rotor, rotorV, groan, hall, skid, siren, jet, fan, fanV };
        for (int i = 0; i < N; i++) {
            for (int k = 0; k < 13; k++) s[k] += (want[k] - s[k]) * .0008f;
            auto phase = [&](int k, float f) { ph[k] += f / RATE; ph[k] -= floorf(ph[k]); return ph[k]; };
            const float x = n(), y = n();
            lp[0] += (x - lp[0]) * .012f; lp[1] += (lp[0] - lp[1]) * .012f; // far traffic
            const float slow = phase(0, .07f), hum = lp[1] * 9 * (.8f + .2f * sinf(2 * PI * slow)) + sinf(2 * PI * phase(1, 58)) * .015f;
            const float c = .02f + .10f * s[1]; lp[2] += (x - lp[2]) * c; lp[3] += (y - lp[3]) * c; lp[4] += (lp[2] - lp[4]) * .004f; lp[5] += (lp[3] - lp[5]) * .004f;
            const float w = .7f + .3f * sinf(2 * PI * phase(2, .23f)) * sinf(2 * PI * phase(3, .061f)), wl = (lp[2] - lp[4]) * 2.4f * s[1] * w, wr = (lp[3] - lp[5]) * 2.4f * s[1] * w;
            const float e = phase(4, 26 + 95 * s[3]), en = (e * 2 - 1) * .5f + (e < .25f ? .5f : -.17f); lp[6] += (en + x * .12f - lp[6]) * (.03f + .10f * s[3]);
            const float ro = phase(5, 11.5f * s[5]), chop = expf(-ro * 7); lp[7] += (x - lp[7]) * .09f; const float he = (lp[7] * 3.2f * (.25f + chop) + sinf(2 * PI * ro * 4) * chop * .9f + sinf(2 * PI * phase(6, 310 * s[5])) * .025f) * s[4];
            const float gr = phase(7, 31 + 9 * sinf(2 * PI * slow)); lp[8] += ((gr * 2 - 1) - lp[8]) * .012f; lp[9] += (y - lp[9]) * .003f; const float g = (lp[8] * .9f + lp[9] * 5) * s[6];
            lp[10] += (y - lp[10]) * .25f; const float sk = (lp[10] - lp[2]) * s[8];
            const float up = .5f - .5f * cosf(2 * PI * phase(8, .24f)), wa = sinf(2 * PI * phase(9, 620 + 720 * up)); lp[11] += (wa + .35f * wa * wa * wa - lp[11]) * .12f; // a siren, up and down
            lp[12] += (y - lp[12]) * .05f; lp[13] += (lp[12] - lp[13]) * .05f; const float je = (lp[13] * 5 + (lp[12] - lp[13]) * 1.2f + sinf(2 * PI * phase(10, 1900)) * .015f) * s[10];
            const float f1 = phase(11, 110 + 190 * s[12]), f2 = phase(12, 167 + 283 * s[12]); lp[14] += (x - lp[14]) * (.05f + .10f * s[12]); const float fa = (sinf(2 * PI * f1) * .30f + sinf(2 * PI * f2) * .20f + sinf(4 * PI * f1) * .10f + lp[14] * 1.1f) * s[11]; // ducted fans
            const float m = fa + hum * s[0] + lp[6] * s[2] + he + g + sk + lp[1] * 14 * s[7] + lp[11] * s[9] + je;
            L[i] = m + wl; R[i] = m + wr;
        }
        EnterCriticalSection(&cs); for (size_t k = 0; k < voices.size();) { Voice& v = voices[k]; bool done = false; for (int i = 0; i < N; i++) { size_t p = (size_t)v.pos; if (p + 1 >= v.s->size()) { done = true; break; } const float f = (float)(v.pos - p), x = ((*v.s)[p] * (1 - f) + (*v.s)[p + 1] * f) * v.g; L[i] += x; R[i] += x; v.pos += v.rate; } if (done) { voices[k] = voices.back(); voices.pop_back(); } else k++; } LeaveCriticalSection(&cs);
        for (int i = 0; i < N; i++) { float a = L[i] * volume, b = R[i] * volume; a = a / (1 + fabsf(a) * .6f); b = b / (1 + fabsf(b) * .6f); o[i * 2] = (short)(clampf(a, -1, 1) * 30000); o[i * 2 + 1] = (short)(clampf(b, -1, 1) * 30000); }
    }
    static DWORD WINAPI thread(LPVOID p) { Audio& a = *(Audio*)p; while (!a.quit) { WaitForSingleObject(a.ev, 50); for (int i = 0; i < BUFS && !a.quit; i++) if (a.hdr[i].dwFlags & WHDR_DONE) { a.mixInto(a.buf[i]); a.hdr[i].dwFlags &= ~WHDR_DONE; waveOutWrite(a.dev, &a.hdr[i], sizeof(WAVEHDR)); } } return 0; }
    void init() {
        InitializeCriticalSection(&cs); synth(); WAVEFORMATEX f = {}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 2; f.nSamplesPerSec = RATE; f.wBitsPerSample = 16; f.nBlockAlign = 4; f.nAvgBytesPerSec = RATE * 4; ev = CreateEventA(0, FALSE, FALSE, 0);
        if (waveOutOpen(&dev, WAVE_MAPPER, &f, (DWORD_PTR)ev, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) { LOG("audio: no output device, running silent"); return; }
        memset(hdr, 0, sizeof hdr); memset(buf, 0, sizeof buf); for (int i = 0; i < BUFS; i++) { hdr[i].lpData = (LPSTR)buf[i]; hdr[i].dwBufferLength = N * 4; waveOutPrepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutWrite(dev, &hdr[i], sizeof(WAVEHDR)); } ok = true; th = CreateThread(0, 0, thread, this, 0, 0); SetThreadPriority(th, THREAD_PRIORITY_TIME_CRITICAL);
    }
    void shutdown() { if (!ok) return; quit = true; SetEvent(ev); WaitForSingleObject(th, 1000); waveOutReset(dev); for (int i = 0; i < BUFS; i++) waveOutUnprepareHeader(dev, &hdr[i], sizeof(WAVEHDR)); waveOutClose(dev); ok = false; }
    void play(int id, float g, float rate = 1) { if (!ok || g < .01f) return; Voice v = { &snd[id], 0, rate, g }; EnterCriticalSection(&cs); if (voices.size() < 32) voices.push_back(v); LeaveCriticalSection(&cs); }

    void listen(Game& G, bool on, vec3 cam, float jet_) { // what is there to hear right now
        static const float LOUD[E_N] = { .16f, .4f, .8f, .4f, .35f, .4f, .14f, .6f, .3f, .4f, .3f, .3f, .4f, .22f, .9f, .3f, .4f, .2f, .4f, .4f, .5f, .3f, .16f, .42f, .4f };
        for (int e : G.ev) play(e, LOUD[e], .94f + .12f * rnd01(r));
        G.ev.clear();
        if (!on) { city = .25f; wind = .08f; engine = rotor = groan = hall = skid = siren = jet = fan = 0; return; }
        float near_ = 0; for (const RoadCar& c : G.T.car) if (c.siren) { const float q = 1 - len(c.pos - cam) / 420; near_ = tmax(near_, q); } siren = near_ * near_ * .16f; jet = jet_ * jet_ * .55f;
        const bool d = G.mode == DRIVE, f = G.mode == FLY; const vec3 v = G.mode == FOOT ? G.vel : G.veh[G.cur].vel; const float sp = len(v), y = cam.y;
        city = .75f * expf(-y / 450) + .03f; const float up = smooth(15, 1500, y);
        wind = clampf(.05f + up * .55f * G.wind + (G.mode == FOOT && !G.ground ? sp * .011f : sp * .004f), 0, 1); if (G.room) city *= .22f, wind *= .25f; // walls
        const Veh* ve = G.mode == FOOT ? 0 : &G.veh[G.cur]; const bool hum_ = ve && (ve->mesh == M_BIKE || ve->mesh == M_FLYCAR || ve->mesh == M_AIRTAXI), own_ = ve && ve->jet(); fan = hum_ ? .16f + .12f * clampf(sp / 60, 0, 1) : 0; fanV = clampf(sp / 90, 0, 1);
        if (own_) jet = tmax((float)jet, ve->spin * (.12f + .22f * smooth(0, 250, ve->air) + (ve->burn ? .34f : 0) + (ve->super() ? .08f + .14f * smooth(250, 1500, ve->air) : 0))); else if (ve && ve->guest) jet = ve->mesh == P_JET || ve->mesh == M_LINER ? .10f + .14f * smooth(4, 90, sp) : jet * .3f; if (ve && ve->guest && G.first) city *= .3f, wind *= .4f;
        engine = d && !hum_ ? .16f + .20f * clampf(sp / 25, 0, 1) : 0; if (d) { static const float GEAR[] = { 0, 9, 17, 27, 39, 54, 120 }; int g = 0; while (g < 5 && sp > GEAR[g + 1]) g++; rpm = .15f + .85f * (sp - GEAR[g] * .55f) / (GEAR[g + 1] - GEAR[g] * .55f); }
        skid = 0; if (d && !hum_) { const vec3 q = dirFrom(G.veh[G.cur].yaw, 0); const float side = fabsf(dot(v, cross(q, UP))); skid = G.veh[G.cur].down ? clampf((side - 2.5f) * .05f, 0, .3f) : 0; }
        const bool chop_ = f && G.veh[G.cur].heli(); rotor = chop_ ? .55f * G.veh[G.cur].spin : 0; rotorV = chop_ ? tmax(.05f, G.veh[G.cur].spin) : 0;
        const int b = G.C.nearBig(cam, 40); groan = 0; if (b) { const City::Sway& s_ = G.C.now[b]; const Bld& q = G.C.bld[b]; const float a = sqrtf(s_.ax * s_.ax + s_.az * s_.az) / tmax(.1f, q.amp); groan = clampf(a * .22f * smooth(40, 1200, y) + .03f, 0, .3f); }
        hall = fabsf(cam.x - HWY_X) < 29 && cam.y < 50 && cam.z > HALL_Z0 && cam.z < HALL_Z1 ? .5f : 0;
    }
};
