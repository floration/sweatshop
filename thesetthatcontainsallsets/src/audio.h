// Synthesis, console sound-chip limits (ADPCM, sample rates, 4-bit volume), WAV and SoundFont writers.
#pragma once
#include "common.h"
#include "audio_data.h"
typedef vector<float> Snd;
static const float TAU = 6.2831853f;

static int conRate(int c) { static const int r[NCON] = { 32000, 44100, 32000, 22050, 48000, 22050, 48000, 48000, 11025, 44100, 32000, 44100, 44100, 44100, 44100, 22050, 44100, 44100, 32000, 48000, 48000, 48000, 48000, 48000, 48000, 48000, 44100, 44100, 22050, 22050, 44100, 48000 }; return r[c]; }
static bool conStereo(int c) { return c == WII || c == PS2 || c == PS3 || c == DC || c == GCN || c == XBX || c == PCW || modern(c); }
static bool conChip(int c) { return c == NES || c == GB || c == A26 || c == SMS || c == VB || c == PCC; }
// The Atari can only divide its clock by whole numbers, so most notes come out a little sharp or flat. That is the charm of it.
static float tiaPitch(float f) { float best = 0, bd = 99; for (float base : { 15720.f, 5240.f, 1014.2f }) for (int d = 1; d <= 32; d++) { float q = fabsf(log2f(base / d / std::max(1.f, f))); if (q < bd) { bd = q; best = base / d; } } return best; }

struct Layer { string type; float t0 = 0, dur = 1, f0 = 1, f1 = 1, amp = 1; KV k; vector<float> arp; };
static vector<Layer> parseLayers(const string& s, bool inst) {
    vector<Layer> r; for (auto& part : split(s, ';')) {
        auto w = words(part); Layer l; l.type = w[0]; size_t i = 1; auto fr = [&](const string& q) { size_t g = q.find('>'); l.f0 = (float)atof(q.c_str()); l.f1 = g == string::npos ? l.f0 : (float)atof(q.c_str() + g + 1); };
        if (inst) { fr(w[1]); l.amp = (float)atof(w[2].c_str()); i = 3; } else { l.t0 = (float)atof(w[1].c_str()); l.dur = (float)atof(w[2].c_str()); fr(w[3]); l.amp = (float)atof(w[4].c_str()); i = 5; }
        string rest; for (; i < w.size(); i++) rest += w[i] + " "; l.k = KV(rest); string a = l.k.s("arp"); if (a.size()) for (auto& q : split(a, ',')) l.arp.push_back((float)atof(q.c_str())); r.push_back(l);
    } return r;
}
struct SVF { float a = 0, b = 0; void run(float x, float fc, float q, float sr, float& lp, float& bp, float& hp) { float g = tanf(3.14159f * clampf(fc, 20, sr * .45f) / sr), k = 1 / q, a1 = 1 / (1 + g * (g + k)), a2 = g * a1, a3 = g * a2, v3 = x - b, v1 = a1 * a + a2 * v3, v2 = b + a2 * a + a3 * v3; a = 2 * v1 - a; b = 2 * v2 - b; lp = v2; bp = v1; hp = x - k * v1 - v2; } };
static float blep(float t, float dt) { if (t < dt) { t /= dt; return t + t - t * t - 1; } if (t > 1 - dt) { t = (t - 1) / dt; return t * t + t + t + 1; } return 0; }

// Adds one layer into out. inst: held note of length hold seconds, then release
static void addLayer(Snd& out, const Layer& L, int con, float sr, bool inst, float note, float hold, float rel, u32 seed) {
    const KV& k = L.k; const string& T = L.type; float dur = inst ? hold + rel : L.dur; int s0 = inst ? 0 : (int)(L.t0 * sr), n = (int)(dur * sr); if ((int)out.size() < s0 + n) out.resize(s0 + n, 0.f);
    float f0 = inst ? L.f0 * note : L.f0, f1 = inst ? L.f1 * note : L.f1; float a = k.f("a", inst ? .004f : .0015f), c = k.f("c", 1.5f), d = k.f("d", 0), s = k.f("s", d > 0 ? 0.f : 1.f), g = k.f("g", dur), v = k.f("v", 0), vr = k.f("vr", 6), tm = k.f("tm", 0), tr = k.f("tr", 6);
    float lp = k.f("lp", 0), lp2 = k.f("lp2", lp), lt = k.f("lt", inst ? .2f : dur * .5f), q = k.f("q", T == "nz" ? 1.f : .8f), dr = k.f("dr", 0), ar = k.f("ar", 10); int U = k.i("u", 1); float dt = k.f("dt", 10); bool chip = conChip(con);
    float duty = k.f("p", 50) / 100; if (duty > .1f && duty < .13f) duty = .125f; if (con == A26 || con == SMS || con == PCC) duty = .5f; bool tia = con == A26 && T == "pu"; float r = k.f("r", 1), idx = k.f("i", 1), id = k.f("id", 0), fb = k.f("fb", 0); int wn = k.i("n", 0), wv = k.i("w", 0); float bright = k.f("b", .6f);
    static const float FMT[5][3] = { { 800,1150,2900 },{ 400,1700,2600 },{ 300,2250,3000 },{ 450,800,2830 },{ 325,700,2700 } }; static const float FG[3] = { 1.f, .55f, .3f };
    for (int u = 0; u < U; u++) {
        float det = U > 1 ? powf(2, dt * ((float)u / (U - 1) * 2 - 1) / 1200) : 1, ph = U > 1 ? rnd(u, seed, 3) : 0, ph2 = 0, last = 0; SVF f, fo[3], nf; u32 lfsr = 1, rs = seed * 7919u + u * 131 + 1; float nh = 0, nph = 0; vector<float> pl; size_t pp = 0; float plp = 0, prate = 1, pfr = 1, pa = 0, pb = 0; float volHold = 0, fHold = f0; int tick = -1;
        if (T == "pk") { float lag = .5f * (1 - bright * .5f); int N = std::max(2, (int)floorf(sr / (f0 * det) - lag)); prate = f0 * det * (N + lag) / sr; pl.resize(N); float z = 0; for (auto& x : pl) { rs = rs * 1664525u + 1013904223u; float w = (float)(rs >> 8) / 8388608.f - 1; z += (w - z) * (.15f + .85f * bright); x = z; } float m = 0; for (float x : pl) m += x; m /= N; float pk = 1e-6f; for (auto& x : pl) { x -= m; pk = std::max(pk, fabsf(x)); } for (auto& x : pl) x /= pk; }
        float dm = k.f("dm", .25f), kfb = T == "pk" ? powf(.001f, 1 / (f0 * std::max(.05f, dm * 3.2f))) : 0;
        for (int i = 0; i < n; i++) {
            float t = i / sr, e;
            if (inst) { e = t < a ? t / a : d > 0 ? s + (1 - s) * expf(-(t - a) / d) : 1; if (t > hold) e *= std::max(0.f, 1 - (t - hold) / rel); }
            else { e = t < a ? t / a : powf(std::max(0.f, 1 - (t - a) / std::max(.001f, dur - a)), c == 0 ? .0001f : c * 1.6f); if (dur - t < .004f) e *= (dur - t) / .004f; }
            float fr = inst ? f0 : f0 * powf(f1 / f0, sat(t / g)); if (L.arp.size()) { int st = (int)(t * ar); int ai = inst ? st % (int)L.arp.size() : std::min(st, (int)L.arp.size() - 1); fr *= powf(2, L.arp[ai] / 12); if (!inst && T != "pk" && c > 0 && conChip(con) == false) e *= .55f + .45f * expf(-(t - st / ar) * 9); }
            if (v) fr *= powf(2, v * sinf(TAU * vr * t) * (inst ? sat((t - .15f) * 4) : 1) / 12); if (tm) e *= 1 - tm * (.5f - .5f * cosf(TAU * tr * t));
            if (chip) { int tk = (int)(t * 60); if (tk != tick) { tick = tk; fHold = tia ? tiaPitch(fr) : fr; volHold = floorf(e * 15 + .5f) / 15; if (T == "tr") volHold = e > .02f ? 1.f : 0.f; if (con == PCC) volHold = e > .12f ? 1.f : 0.f; } fr = L.arp.size() && ar > 30 ? fr : fHold; if (i > 2) e = volHold; }
            fr *= det; float inc = fr / sr, x = 0;
            if (T == "pu") { float p2 = fract(ph + 1 - duty); x = (ph < duty ? 1.f : -1.f) + blep(ph, inc) - blep(p2, inc); x -= 2 * duty - 1; x *= .8f; }
            else if (T == "sa") x = 2 * ph - 1 - blep(ph, inc);
            else if (T == "si") x = sinf(TAU * ph);
            else if (T == "tr") { int st = (int)(ph * 32) & 31; x = ((st < 16 ? st : 31 - st) - 7.5f) / 7.5f; }
            else if (T == "wt") { int st = (int)(ph * 32) & 31; float z = st / 32.f, w = wn == 0 ? .5f * sinf(TAU * z) + .3f * sinf(TAU * 2 * z) + .25f * sinf(TAU * 4 * z) : wn == 1 ? (z < .5f ? z * 4 - 1 : 3 - z * 4) : wn == 2 ? .5f * sinf(TAU * z) + .45f * sinf(TAU * 5 * z) * (z < .5f) : (z < .3f ? 1 - z * 2 : -z); x = floorf((sat(w * .5f + .5f)) * 15 + .5f) / 7.5f - 1; }
            else if (T == "nl" || T == "ns") { nph += fr / sr; while (nph >= 1) { nph -= 1; u32 bit = T == "nl" ? ((lfsr ^ (lfsr >> 1)) & 1) : ((lfsr ^ (lfsr >> 6)) & 1); lfsr = (lfsr >> 1) | (bit << 14); nh = (lfsr & 1) ? 1.f : -1.f; } x = nh; }
            else if (T == "nz") { rs = rs * 1664525u + 1013904223u; float w = (float)(rs >> 8) / 8388608.f - 1, l, b, h; nf.run(w, fr, q, sr, l, b, h); x = b * (1.1f + q * .35f) * powf(clampf(3000 / std::max(100.f, fr), .4f, 6), .35f); }
            else if (T == "fm") { float I = id > 0 ? idx * expf(-t / id) : idx; if (!inst && id == 0) I *= .35f + .65f * e; x = sinf(TAU * ph + I * sinf(TAU * ph2 + fb * last * 3)); last = x; ph2 = fract(ph2 + inc * r); }
            else if (T == "pk") { pfr += prate; while (pfr >= 1) { pfr -= 1; float y = pl[pp]; size_t nx = (pp + 1) % pl.size(); float av = .5f * (y + pl[nx]); av = mixf(av, y, bright * .5f); pl[pp] = av * kfb; pp = nx; pa = pb; pb = y; } x = mixf(pa, pb, pfr); if (!inst && L.arp.size()) { int st = (int)(t * ar), pr = (int)((t - 1 / sr) * ar); if (st != pr && st < (int)L.arp.size()) { int N = std::max(2, (int)(sr / fr)); pl.assign(N, 0); for (auto& z : pl) { rs = rs * 1664525u + 1013904223u; z = ((float)(rs >> 8) / 8388608.f - 1) * .8f; } pp = 0; } } plp += (x - plp) * .9f; x = plp; }
            else if (T == "bl") { static const float R[6] = { 1, 2.0f, 2.76f, 4.07f, 5.4f, 8.1f }, A[6] = { 1, .5f, .45f, .28f, .2f, .1f }; float bd = d > 0 && inst ? d : .5f; for (int j = 0; j < 6; j++) if (fr * R[j] < sr * .45f) x += A[j] * sinf(TAU * fract(ph2 * R[j])) * expf(-t * j * .5f / bd); ph2 += inc; if (ph2 > 100000) ph2 -= 100000; x *= .5f; }
            else if (T == "pn") { float bd = d > 0 ? d : .7f; for (int j = 1; j <= 9; j++) { float fj = fr * j * sqrtf(1 + .0004f * j * j); if (fj > sr * .45f) break; x += powf(bright, (j - 1) * .7f) / (1 + j * .25f) * sinf(TAU * fract(ph2 * j * sqrtf(1 + .0004f * j * j))) * expf(-t * (j - 1) * .7f / bd); } ph2 += inc; e = inst ? (t < .002f ? t / .002f : expf(-t / bd)) * (t > hold ? std::max(0.f, 1 - (t - hold) / rel) : 1) : e; x *= .5f; }
            else if (T == "vx") { float src = 2 * ph - 1 - blep(ph, inc), l, b, h; float sc = fr > 500 ? powf(fr / 500, .4f) : 1; for (int j = 0; j < 3; j++) { fo[j].run(src, std::max(FMT[wv][j] * sc, j == 0 ? fr * 1.02f : 0), 7, sr, l, b, h); x += b * FG[j] * .5f; } }
            ph = fract(ph + inc); if (lp > 0) { float fc = lp2 + (lp - lp2) * expf(-t / lt), l, b, h; f.run(x, fc, q, sr, l, b, h); x = l; } if (dr > 0) x = tanhf(x * dr) / tanhf(dr) * .9f;
            out[s0 + i] += x * e * L.amp / sqrtf((float)U);
        }
    }
}

// ---------------------------------------------------------------- sample compression the real machines used
static void blockAdpcm(Snd& x, int B, bool brr) {                          // SNES BRR (16) and PlayStation / N64 style (28 / 16)
    static const float K[5][2] = { { 0,0 },{ .9375f,0 },{ 1.796875f,-.8125f },{ 1.53125f,-.859375f },{ 1.90625f,-.9375f } }; float p1 = 0, p2 = 0;
    for (size_t o = 0; o < x.size(); o += B) {
        int n = (int)std::min<size_t>(B, x.size() - o); float be = 1e30f, b1 = 0, b2 = 0; vector<float> best(n), cur(n);
        for (int f = 0; f < (brr ? 4 : 5); f++) for (int sh = 0; sh <= 12; sh++) { float a = p1, b = p2, e = 0, st = (float)(1 << sh) / 32768.f; for (int i = 0; i < n; i++) { float pr = a * K[f][0] + b * K[f][1], q = clampf(roundf((x[o + i] - pr) / st), -8, 7), y = clampf(pr + q * st, -1, 1); e += (y - x[o + i]) * (y - x[o + i]); cur[i] = y; b = a; a = y; if (e > be) break; } if (e < be) { be = e; best = cur; b1 = a; b2 = b; } }
        for (int i = 0; i < n; i++) x[o + i] = best[i]; p1 = b1; p2 = b2;
    }
}
static void imaAdpcm(Snd& x) { static const int ix[8] = { -1,-1,-1,-1,2,4,6,8 }; float p = 0; int s = 0; for (auto& v : x) { float st = 7 * powf(1.1f, (float)s) / 32768.f; float d = v - p; int sg = d < 0; int q = (int)clampf(floorf(fabsf(d) / st * 4), 0, 7); float y = (q + .5f) / 4 * st; p = clampf(p + (sg ? -y : y), -1, 1); s = (int)clampf((float)(s + ix[q]), 0, 88); v = p; } }
static void normalize(Snd& x, float to) { float m = 1e-6f, dc = 0; for (float v : x) dc += v; dc /= std::max<size_t>(1, x.size()); for (float& v : x) { v -= dc; m = std::max(m, fabsf(v)); } for (float& v : x) v *= to / m; }
static void codec(Snd& x, int con) {
    switch (con) {
    case SNES: { blockAdpcm(x, 16, true); float a = 0, b = 0; for (auto& v : x) { float y = .25f * b + .5f * a + .25f * v; b = a; a = v; v = y; } break; }
    case N64: blockAdpcm(x, 16, false); break; case PS1: blockAdpcm(x, 28, false); break;
    case PSX: { u32 r = 9; for (auto& v : x) { r = r * 1664525u + 1013904223u; v = floorf(clampf(tanhf(v * 1.5f) / .905f, -1, 1) * 60 + ((r >> 20) / 4096.f)) / 60; } blockAdpcm(x, 28, false); break; }
    case GEN: for (auto& v : x) v = floorf(v * 256 + .5f) / 256; break;
    case PCV: case PCD: case GBA: for (auto& v : x) v = floorf(clampf(v, -1, 1) * 127 + .5f) / 127; break;      // 8-bit mixing hiss
    case GCN: blockAdpcm(x, 14, false); break;
    case DS: case DC: case XBX: imaAdpcm(x); break;
    case ARCADE: for (auto& v : x) v = floorf(v * 512 + .5f) / 512; break;
    }
}
struct Verb { vector<float> d[8]; size_t p[8] = {}; float lp[8] = {}; float fb, damp; Verb(float sr, float size, float f, float dm) : fb(f), damp(dm) { static const int L[8] = { 1116,1277,1422,1617,1188,1356,1491,1557 }; for (int i = 0; i < 8; i++) d[i].assign((size_t)(L[i] * size * sr / 44100) + 8, 0.f); }
    void run(float x, float& l, float& r) { l = r = 0; for (int i = 0; i < 8; i++) { float y = d[i][p[i]]; lp[i] += (y - lp[i]) * damp; d[i][p[i]] = x + lp[i] * fb; if (++p[i] >= d[i].size()) p[i] = 0; (i & 1 ? r : l) += (i & 2 ? -y : y); } l *= .25f; r *= .25f; } };
static Verb conVerb(int con, float sr) { switch (con) { case SNES: return Verb(sr, 1.6f, .55f, .5f); case PS1: return Verb(sr, 1.5f, .84f, .45f); case PSX: return Verb(sr, 2.2f, .88f, .3f); case N64: return Verb(sr, 1.0f, .7f, .45f); case SAT: return Verb(sr, 1.3f, .78f, .5f); case PS4: case PS5: case PCU: return Verb(sr, 2.1f, .88f, .45f); case NSW: case SW2: return Verb(sr, 1.3f, .78f, .4f); case PS2: case PS3: case XBX: case XB1: case XSX: case PCW: return Verb(sr, 1.7f, .86f, .5f); default: return Verb(sr, 1.f, .74f, .6f); } }

static void put32(vector<u8>& b, u32 v) { for (int i = 0; i < 4; i++) b.push_back((u8)(v >> (i * 8))); }
static void put16(vector<u8>& b, int v) { b.push_back((u8)v); b.push_back((u8)(v >> 8)); }
static void tag(vector<u8>& b, const char* t) { for (int i = 0; i < 4; i++) b.push_back(t[i]); }
static int s16(float v) { return (int)lroundf(clampf(v, -1, 1) * 32767); }
static void saveWav(const string& path, const Snd& l, const Snd* r, int sr) {
    int ch = r ? 2 : 1; vector<u8> b; u32 n = (u32)l.size() * ch * 2; tag(b, "RIFF"); put32(b, 36 + n); tag(b, "WAVE"); tag(b, "fmt "); put32(b, 16); put16(b, 1); put16(b, ch); put32(b, sr); put32(b, sr * ch * 2); put16(b, ch * 2); put16(b, 16); tag(b, "data"); put32(b, n);
    for (size_t i = 0; i < l.size(); i++) { put16(b, s16(l[i])); if (r) put16(b, s16((*r)[i])); } writeFile(path, b.data(), b.size());
}
static void trimEnd(Snd& l, Snd* r) { size_t n = l.size(); while (n > 200 && fabsf(l[n - 1]) < .0012f && (!r || fabsf((*r)[n - 1]) < .0012f)) n--; l.resize(n); if (r) r->resize(n); size_t f = std::min<size_t>(200, n); for (size_t i = 0; i < f; i++) { float k = (float)i / f; l[n - 1 - i] *= k; if (r) (*r)[n - 1 - i] *= k; } }

struct SndStat { string name; float dur, peak, rms; };
static SndStat stat(const string& n, const Snd& x, int sr) { double e = 0; float p = 0; for (float v : x) { e += v * v; p = std::max(p, fabsf(v)); } return { n, (float)x.size() / sr, p, (float)sqrt(e / std::max<size_t>(1, x.size())) }; }

static Snd renderShot(int con, const string& recipe, int seed, Snd* right) {
    float sr = (float)conRate(con); Snd dry, wet; auto ls = parseLayers(recipe, false); float maxrv = 0;
    for (size_t i = 0; i < ls.size(); i++) { addLayer(dry, ls[i], con, sr, false, 0, 0, 0, seed * 31 + (u32)i); float rv = ls[i].k.f("rv", 0); if (rv > 0) { addLayer(wet, ls[i], con, sr, false, 0, 0, 0, seed * 31 + (u32)i); maxrv = std::max(maxrv, rv); } }
    if (right) *right = dry;
    if (maxrv > 0) { size_t tail = (size_t)(sr * (con == SNES ? .6f : .4f + maxrv)); dry.resize(dry.size() + tail, 0.f); if (right) right->resize(dry.size(), 0.f); wet.resize(dry.size(), 0.f); Verb v = conVerb(con, sr); for (size_t i = 0; i < dry.size(); i++) { float l, r; v.run(wet[i] * maxrv, l, r); if (right) { dry[i] += l; (*right)[i] += r; } else dry[i] += (l + r) * .7f; } }
    float m = 1e-6f; for (float x : dry) m = std::max(m, fabsf(x)); if (right) for (float x : *right) m = std::max(m, fabsf(x)); for (float& x : dry) x *= .88f / m; if (right) for (float& x : *right) x *= .88f / m;
    codec(dry, con); if (right) codec(*right, con); if (con == PCD) for (size_t i = 1; i < dry.size(); i += 2) dry[i] = dry[i - 1];      // sound files were 11 kHz
    trimEnd(dry, right); return dry;
}

// ---------------------------------------------------------------- instruments
struct Sample { string name; Snd x; int root = 60, loopA = 0, loopB = 0; bool loop = false; };
static bool isDrum(int slot) { return slot >= 10; }
static Sample renderNoteR(int con, int slot, const string& rec, int midi, bool codecOn) {
    auto p = split(rec, '|'); Sample s; s.name = p[0]; float sr = (float)conRate(con); s.root = isDrum(slot) ? 60 : midi;
    if (isDrum(slot)) { s.x = renderShot(con, p[1], slot + 40, 0); return s; }
    auto ls = parseLayers(p[1], true); float f = 440 * powf(2, (midi - 69) / 12.f); bool hold = false; for (auto& l : ls) { bool dec = l.type == "pk" || l.type == "pn" || (l.k.f("d", 0) > 0 && l.k.f("s", 0) == 0); hold |= !dec; }
    float len = hold ? 1.35f : 1.7f; for (size_t i = 0; i < ls.size(); i++) addLayer(s.x, ls[i], con, sr, true, f, len, .01f, slot * 100 + midi + (u32)i); s.x.resize((size_t)(len * sr)); normalize(s.x, .8f);
    if (codecOn) codec(s.x, con); int N = (int)s.x.size();
    if (hold) { float per = sr / f; int cyc = (int)(.5f * sr / per); const Layer& a = ls[0]; if (a.arp.size()) cyc = (int)(f / (a.k.f("ar", 60) / a.arp.size())) * 6; int LL = (int)lroundf(cyc * per), A = N - LL; if (A < 200) A = 200, LL = N - 200; int X = std::min(LL / 2, A - 10); for (int i = 0; i < X; i++) { float t = (float)i / X; s.x[N - X + i] = mixf(s.x[N - X + i], s.x[A - X + i], t); } s.loop = true; s.loopA = A; s.loopB = N; }
    else trimEnd(s.x, 0);
    return s;
}
static Sample renderNote(int con, int slot, int midi, bool codecOn) { return renderNoteR(con, slot, INSTR[con][slot], midi, codecOn); }
// How far a sample is from its note, in cents, by autocorrelation around the expected period (or 999 if it has no clear pitch)
static float tuning(const Snd& x, int midi, float sr) {
    float per = sr / (440 * powf(2, (midi - 69) / 12.f)); int st = (int)(.12f * sr), n = (int)(.3f * sr); int m = std::max(1, (int)(sr * .02f / per)); float bl = 0, best = -9;
    if ((int)x.size() < st + n + (int)(per * m * 1.1f) + 4) { st = (int)(.02f * sr); n = (int)x.size() - st - (int)(per * m * 1.1f) - 4; if (n < sr * .05f) return 999; }
    double e0 = 1e-9; for (int i = 0; i < n; i++) e0 += x[st + i] * x[st + i];
    for (float c = -90; c <= 90; c += 3) { float lag = per * m * powf(2, -c / 1200); int k = (int)lag; float fr = lag - k; double s = 0, e = 1e-9; for (int i = 0; i < n; i++) { float y = mixf(x[st + i + k], x[st + i + k + 1], fr); s += y * x[st + i]; e += y * y; } float r = (float)(s / sqrt(e * e0)) - fabsf(c) * .0012f; if (r > best) { best = r; bl = c; } }
    return best < .5f ? 999 : bl;
}
static void gen(vector<u8>& b, int op, int v) { put16(b, op); put16(b, v); }
static void name20(vector<u8>& b, const string& s) { for (int i = 0; i < 20; i++) b.push_back(i < (int)s.size() && i < 19 ? s[i] : 0); }
static void saveSF2(const string& path, int con, const vector<vector<Sample>>& in) {
    int sr = conRate(con); vector<u8> smpl, shdr, phdr, pbag, pgen, inst, ibag, igen; vector<int> sid; int sn = 0; vector<vector<int>> ids(16);
    for (int i = 0; i < 16; i++) for (auto& s : in[i]) { u32 st = (u32)smpl.size() / 2; for (float v : s.x) put16(smpl, s16(v)); u32 en = (u32)smpl.size() / 2; for (int k = 0; k < 46; k++) put16(smpl, 0); string nm = s.name.substr(0, 15) + " " + std::to_string(s.root); name20(shdr, nm); put32(shdr, st); put32(shdr, en); put32(shdr, st + (s.loop ? s.loopA : 8)); put32(shdr, s.loop ? st + s.loopB : en - 8); put32(shdr, sr); shdr.push_back((u8)s.root); shdr.push_back(0); put16(shdr, 0); put16(shdr, 1); ids[i].push_back(sn++); }
    name20(shdr, "EOS"); for (int i = 0; i < 26; i++) shdr.push_back(0);
    int ig = 0, ib = 0, pg = 0;
    for (int i = 0; i <= 16; i++) {                                         // 16 presets and a drum kit
        string nm = i < 16 ? in[i][0].name : string(CON_NAME[con]) + " kit"; name20(phdr, nm); put16(phdr, i < 16 ? i : 0); put16(phdr, i < 16 ? 0 : 128); put16(phdr, i); put32(phdr, 0); put32(phdr, 0); put32(phdr, 0); put16(pbag, pg); put16(pbag, 0); gen(pgen, 41, i); pg++;
        name20(inst, nm); put16(inst, ib); auto zone = [&](int lo, int hi, int id, bool loop, int rel, int root) { put16(ibag, ig); put16(ibag, 0); gen(igen, 43, lo | hi << 8); ig++; gen(igen, 38, rel); ig++; if (root >= 0) { gen(igen, 58, root); ig++; } gen(igen, 54, loop ? 1 : 0); ig++; gen(igen, 53, id); ig++; ib++; };
        if (i < 16) { int n = (int)ids[i].size(); for (int z = 0; z < n; z++) { int lo = z ? (in[i][z - 1].root + in[i][z].root) / 2 + 1 : 0, hi = z + 1 < n ? (in[i][z].root + in[i][z + 1].root) / 2 : 127; zone(lo, hi, ids[i][z], in[i][z].loop, i == 3 || i == 7 || i == 8 ? -1200 : -3000, -1); } }
        else { static const int key[6] = { 36,38,42,49,45,39 }; int ord[6] = { 0,1,5,2,4,3 }; for (int o : ord) zone(key[o], key[o], ids[10 + o][0], false, 1200, key[o]); }
    }
    name20(phdr, "EOP"); put16(phdr, 0); put16(phdr, 0); put16(phdr, 17); for (int i = 0; i < 12; i++) phdr.push_back(0); put16(pbag, pg); put16(pbag, 0); gen(pgen, 0, 0); name20(inst, "EOI"); put16(inst, ib); put16(ibag, ig); put16(ibag, 0); gen(igen, 0, 0);
    auto chunk = [](vector<u8>& o, const char* t, const vector<u8>& d) { tag(o, t); put32(o, (u32)d.size()); o.insert(o.end(), d.begin(), d.end()); if (d.size() & 1) o.push_back(0); }; vector<u8> info, sdta, pdta, body, file, z10(10, 0), ver; put16(ver, 2); put16(ver, 1); auto str = [](string s) { if (s.size() & 1) s += '\0'; else s += string(2, '\0'); return vector<u8>(s.begin(), s.end()); };
    tag(info, "INFO"); chunk(info, "ifil", ver); chunk(info, "isng", str("EMU8000")); chunk(info, "INAM", str(string(CON_NAME[con]) + " set")); tag(sdta, "sdta"); chunk(sdta, "smpl", smpl); tag(pdta, "pdta"); chunk(pdta, "phdr", phdr); chunk(pdta, "pbag", pbag); chunk(pdta, "pmod", z10); chunk(pdta, "pgen", pgen); chunk(pdta, "inst", inst); chunk(pdta, "ibag", ibag); chunk(pdta, "imod", z10); chunk(pdta, "igen", igen); chunk(pdta, "shdr", shdr);
    tag(body, "sfbk"); chunk(body, "LIST", info); chunk(body, "LIST", sdta); chunk(body, "LIST", pdta); chunk(file, "RIFF", body); writeFile(path, file.data(), file.size());
    if (phdr.size() != 18 * 38 || shdr.size() != (size_t)(sn + 1) * 46 || igen.size() != (size_t)(ig + 1) * 4 || ibag.size() != (size_t)(ib + 1) * 4 || inst.size() != 18 * 22) fail("soundfont tables " + path);
}

// ---------------------------------------------------------------- the demo loop
static int noteNum(const string& s) { static const int b[7] = { 9,11,0,2,4,5,7 }; int n = b[s[0] - 'a'], i = 1; if (s[i] == '#') { n++; i++; } else if (s[i] == 'b' && s.size() > 2) { n--; i++; } return n + 12 * (s[i] - '0' + 1); }
static bool songStereo(int con) { return conStereo(con) || con == PS1 || con == SNES || con == DS || con == GEN || con == GBA || con == SAT || con == PCV || con == PCD; }
static void songPCM(int con, const string& song, const vector<string>& insts, Snd& L, Snd& R) {
    auto p = split(song, '|'); float bpm = (float)atof(p[0].c_str()), sr = (float)conRate(con), s16th = 60 / bpm / 4; auto ch = words(p[1]); auto mel = words(p[2]); if (mel.size() != 32) fail(string("melody length ") + CON_DIR[con] + " " + std::to_string(mel.size())); int bars = 8; size_t N = (size_t)((bars * 16 * s16th + 1.6f) * sr); L.assign(N, 0.f); R.assign(N, 0.f); Snd W(N, 0.f);
    std::map<std::pair<int, int>, vector<Layer>> cache; vector<vector<Layer>> lay(16); vector<Snd> drums(16); for (int i = 0; i < 16; i++) { auto q = split(insts[i], '|'); if (i < 10) lay[i] = parseLayers(q[1], true); else drums[i] = renderShot(con, q[1], i + 40, 0); }
    static const float vol[16] = { .34f,.20f,.38f,.13f,.17f,.13f,.15f,.13f,.14f,.15f,.62f,.42f,.17f,.22f,.4f,.2f }, pan[16] = { 0,.25f,0,-.2f,-.35f,.4f,.1f,.3f,-.1f,.2f,0,0,.25f,-.3f,.15f,-.25f }, send[16] = { .25f,.3f,0,.35f,.2f,.4f,.2f,.35f,.45f,.3f,0,.12f,.03f,.12f,.1f,.15f };
    vector<Snd> lane; if (con == PCC) lane.assign(16, Snd(N, 0.f));
    auto mix = [&](const Snd& x, float t, int slot, float g) { size_t o = (size_t)(t * sr); if (lane.size()) { for (size_t i = 0; i < x.size() && o + i < N; i++) lane[slot][o + i] += x[i]; return; } float pn = songStereo(con) ? pan[slot] : 0; g *= vol[slot]; for (size_t i = 0; i < x.size() && o + i < N; i++) { L[o + i] += x[i] * g * (1 - std::max(0.f, pn)); R[o + i] += x[i] * g * (1 + std::min(0.f, pn)); W[o + i] += x[i] * g * send[slot]; } };
    auto play = [&](int slot, int midi, float t, float dur, float g = 1) { Snd x; float f = 440 * powf(2, (midi - 69) / 12.f); for (size_t i = 0; i < lay[slot].size(); i++) addLayer(x, lay[slot][i], con, sr, true, f, dur, slot == 3 || slot == 8 || slot == 7 ? .25f : .05f, slot * 77 + midi + (u32)i); if (!conChip(con)) codec(x, con == PSX ? PS1 : con); mix(x, t, slot, g); };
    for (int bar = 0; bar < bars; bar++) {
        const string& c = ch[bar % 4]; float t0 = bar * 16 * s16th; bool minor = c.back() == 'm'; string rt = c; if (minor) rt.pop_back(); rt[0] = (char)tolower(rt[0]); int root = noteNum(rt + "3") % 12; int tri[3] = { 0, minor ? 3 : 4, 7 }; int base = 48 + root; bool second = bar >= 4;
        for (int i = 0; i < 16; i++) { char b = p[3][i]; float t = t0 + i * s16th; if (b != '.') { int len = 1; while (i + len < 16 && p[3][i + len] == '.' && len < 6) len++; play(2, 36 + (root > 7 ? root - 12 : root) + (b == 'o' ? 12 : b == '5' ? 7 : 0), t, len * s16th * .85f); } if (p[4][i] == 'x') mix(drums[10], t, 10, 1); if (p[5][i] == 'x') mix(drums[11], t, 11, 1); if (p[6][i] == 'x') mix(drums[12], t, 12, i % 4 == 0 ? 1.f : .7f); if (second && i % 4 == 2) mix(drums[15], t, 15, .7f); }
        if (bar % 4 == 0) mix(drums[13], t0, 13, 1); if (bar == 3 || bar == 7) for (int k = 0; k < 3; k++) mix(drums[14], t0 + (12 + k * 1.33f) * s16th, 14, .8f);
        bool chipc = conChip(con); if (chipc) { play(3, base + 12, t0, 16 * s16th * .95f, 1.f); } else for (int k = 0; k < 3; k++) { play(second ? 7 : 3, base + tri[k] + (root > 7 ? 0 : 12), t0, 16 * s16th * .95f); if (con != PSX && second) play(8, base + tri[k] + (root > 7 ? 0 : 12), t0, 16 * s16th * .9f, .6f); }
        if (con == PSX) { for (int i = 0; i < 16; i += 4) play(4, base + 12 + tri[(i / 4) % 3] + (i == 12 ? 1 : 0), t0 + i * s16th, 3 * s16th, 1.4f); } else for (int i = 0; i < 16; i += 2) play(4, base + 12 + tri[(i / 2 * 2) % 3] + ((i / 2) % 4 == 3 ? 12 : 0), t0 + i * s16th, 1.7f * s16th);
        if (second && !chipc) for (int k = 0; k < 3; k++) { play(6, base + 12 + tri[k], t0 + 6 * s16th, 1.5f * s16th); if (con == ARCADE || con == DC || con == PS1 || con == GEN || con == SAT) play(6, base + 12 + tri[k], t0 + 14 * s16th, 1.2f * s16th); }
        if (second) play(5, base + 24 + tri[bar % 3], t0, 4 * s16th);
        for (int i = 0; i < 8; i++) { const string& m = mel[(size_t)(bar % 4) * 8 + i]; if (m == "." || m == "-") continue; int len = 1; while ((bar % 4) * 8 + i + len < 32 && mel[(size_t)(bar % 4) * 8 + i + len] == "." && len < 8) len++; int nn = noteNum(m); float t = t0 + i * 2 * s16th; int lead = second && !conChip(con) && bar % 2 == 1 ? 9 : con == PSX ? 5 : 0; if (con == PSX) { play(5, nn, t, len * 2 * s16th * .9f, 2.2f); if (second) play(1, nn - 12, t, len * 2 * s16th * .9f, 1.f); continue; } play(lead, nn, t, len * 2 * s16th * .9f, lead == 9 ? 1.9f : 1.f); if (second) play(1, nn - (chipc ? 12 : 0) + (chipc ? 0 : -12), t + (chipc ? .5f * s16th : 0), len * 2 * s16th * .85f); }
    }
    if (lane.size()) {                                                      // the PC speaker has one voice: a drum if there is one, or else up to three parts taking turns 70 times a second
        size_t T = (size_t)(sr / 70); static const int order[16] = { 10,11,14,13,12,15,0,2,9,4,1,5,6,7,8,3 }; for (size_t t = 0, k = 0; t < N; t += T, k++) { int on[3], n = 0; bool drum = false; for (int s : order) { if (n == 3 || (s < 10 && drum)) break; float e = 0; for (size_t i = t; i < std::min(N, t + T); i += 4) e = std::max(e, fabsf(lane[s][i])); if (e < .1f) continue; on[n++] = s; if (isDrum(s)) { drum = true; break; } } if (!n) continue; const Snd& a = lane[on[k % n]]; for (size_t i = t; i < std::min(N, t + T); i++) L[i] = R[i] = clampf(a[i], -.8f, .8f); }
    }
    if (!conChip(con) && con != PCE && con != PCD) { Verb v = conVerb(con, sr); for (size_t i = 0; i < N; i++) { float l, r; v.run(W[i], l, r); L[i] += l; R[i] += r; } } float m = 1e-6f; for (size_t i = 0; i < N; i++) { L[i] = tanhf(L[i] * 1.1f); R[i] = tanhf(R[i] * 1.1f); m = std::max(m, std::max(fabsf(L[i]), fabsf(R[i]))); } for (size_t i = 0; i < N; i++) { float f = i > N - sr * .4f ? (N - i) / (sr * .4f) : 1; L[i] *= .9f / m * f; R[i] *= .9f / m * f; }
}
static void renderSong(int con, const string& path, SndStat& st) {
    Snd L, R; songPCM(con, SONGS[con], vector<string>(INSTR[con], INSTR[con] + 16), L, R); saveWav(path, L, songStereo(con) ? &R : 0, conRate(con)); st = stat("demo", L, conRate(con));
}
