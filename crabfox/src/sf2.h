// sf2.h - a small SoundFont 2 reader and sampler: presets -> instruments -> sample zones, looping, a volume envelope.
// Enough of the spec for game music: key/velocity ranges, root key and tuning, loop modes, attenuation, pan, the DAHDSR
// volume envelope and the low-pass cutoff, with preset-level generators added on top of the instrument's. No libraries.
#pragma once
#include "base.h"
#include <vector>
#include <string>
#include <cstring>

struct SF2 {
    struct Zone {   // one playable region, with preset and instrument generators already merged
        int lo = 0, hi = 127, vlo = 0, vhi = 127, sample = -1, root = -1, mode = 0;
        int startOfs = 0, endOfs = 0, loopSOfs = 0, loopEOfs = 0;
        float tune = 0, atten = 0, pan = 0, attack = .001f, hold = 0, decay = .001f, sustain = 1, release = .05f, cutoff = 20000;
    };
    struct Sample { std::string name; u32 start, end, ls, le, rate; int pitch, corr, type; };
    struct Preset { std::string name; int prog, bank; std::vector<Zone> zones; };
    std::vector<short> data; std::vector<Sample> samples; std::vector<Preset> presets; bool ok = false;

    static u32 rd32(const u8* p) { return p[0] | (p[1] << 8) | (p[2] << 16) | ((u32)p[3] << 24); }
    static u16 rd16(const u8* p) { return (u16)(p[0] | (p[1] << 8)); }
    static float tc2s(int tc) { return tc <= -12000 ? 0.0f : powf(2.0f, tc / 1200.0f); }   // timecents to seconds

    bool load(const u8* b, size_t n) {
        ok = false; if (n < 12 || memcmp(b, "RIFF", 4) || memcmp(b + 8, "sfbk", 4)) return false;
        const u8 *phdr = 0, *pbag = 0, *pgen = 0, *inst = 0, *ibag = 0, *igen = 0, *shdr = 0; u32 nphdr = 0, npbag = 0, npgen = 0, ninst = 0, nibag = 0, nigen = 0, nshdr = 0;
        size_t p = 12;
        while (p + 8 <= n) {
            u32 sz = rd32(b + p + 4); const u8* c = b + p + 8; if (p + 8 + sz > n) break;
            if (!memcmp(b + p, "LIST", 4)) {
                size_t q = 4; while (q + 8 <= sz) { u32 s2 = rd32(c + q + 4); const u8* d = c + q + 8; const u8* id = c + q; if (q + 8 + s2 > sz) break;
                    if (!memcmp(id, "smpl", 4)) { data.resize(s2 / 2); memcpy(data.data(), d, (s2 / 2) * 2); }
                    else if (!memcmp(id, "phdr", 4)) { phdr = d; nphdr = s2 / 38; } else if (!memcmp(id, "pbag", 4)) { pbag = d; npbag = s2 / 4; }
                    else if (!memcmp(id, "pgen", 4)) { pgen = d; npgen = s2 / 4; } else if (!memcmp(id, "inst", 4)) { inst = d; ninst = s2 / 22; }
                    else if (!memcmp(id, "ibag", 4)) { ibag = d; nibag = s2 / 4; } else if (!memcmp(id, "igen", 4)) { igen = d; nigen = s2 / 4; }
                    else if (!memcmp(id, "shdr", 4)) { shdr = d; nshdr = s2 / 46; }
                    q += 8 + s2 + (s2 & 1); }
            }
            p += 8 + sz + (sz & 1);
        }
        if (!phdr || !pbag || !pgen || !inst || !ibag || !igen || !shdr || data.empty()) return false;
        for (u32 i = 0; i + 1 < nshdr; i++) { const u8* s = shdr + i * 46; Sample S; S.name.assign((const char*)s, strnlen((const char*)s, 20));
            S.start = rd32(s + 20); S.end = rd32(s + 24); S.ls = rd32(s + 28); S.le = rd32(s + 32); S.rate = rd32(s + 36); S.pitch = s[40]; S.corr = (signed char)s[41]; S.type = rd16(s + 44); samples.push_back(S); }
        // generator lists: [first, last) per bag
        struct G { int v[61]; bool has[61]; void clear() { memset(has, 0, sizeof has); } };
        auto gens = [&](const u8* gen, u32 ngen, u32 g0, u32 g1, G& out) { for (u32 k = g0; k < g1 && k < ngen; k++) { int op = rd16(gen + k * 4); if (op < 61) { out.v[op] = (short)rd16(gen + k * 4 + 2); out.has[op] = true; } } };
        auto range = [](const G& g, int op, int& lo, int& hi) { if (g.has[op]) { lo = g.v[op] & 255; hi = (g.v[op] >> 8) & 255; } };
        for (u32 pi = 0; pi + 1 < nphdr; pi++) {
            const u8* ph = phdr + pi * 38; Preset P; P.name.assign((const char*)ph, strnlen((const char*)ph, 20)); P.prog = rd16(ph + 20); P.bank = rd16(ph + 22);
            u32 b0 = rd16(ph + 24), b1 = rd16(ph + 38 + 24); G pglob; pglob.clear();
            for (u32 bi = b0; bi < b1 && bi + 1 < npbag; bi++) {
                G pg; pg.clear(); gens(pgen, npgen, rd16(pbag + bi * 4), rd16(pbag + (bi + 1) * 4), pg);
                if (!pg.has[41]) { if (bi == b0) pglob = pg; continue; }
                G pz = pglob; for (int k = 0; k < 61; k++) if (pg.has[k]) { pz.v[k] = pg.v[k]; pz.has[k] = true; }
                int ii = pz.v[41]; if (ii < 0 || (u32)ii + 1 >= ninst) continue;
                int plo = 0, phi = 127, pvlo = 0, pvhi = 127; range(pz, 43, plo, phi); range(pz, 44, pvlo, pvhi);
                u32 ib0 = rd16(inst + ii * 22 + 20), ib1 = rd16(inst + (ii + 1) * 22 + 20); G iglob; iglob.clear();
                for (u32 bj = ib0; bj < ib1 && bj + 1 < nibag; bj++) {
                    G ig; ig.clear(); gens(igen, nigen, rd16(ibag + bj * 4), rd16(ibag + (bj + 1) * 4), ig);
                    if (!ig.has[53]) { if (bj == ib0) iglob = ig; continue; }
                    G z = iglob; for (int k = 0; k < 61; k++) if (ig.has[k]) { z.v[k] = ig.v[k]; z.has[k] = true; }
                    Zone Z; range(z, 43, Z.lo, Z.hi); range(z, 44, Z.vlo, Z.vhi);
                    Z.lo = tmax(Z.lo, plo); Z.hi = tmin(Z.hi, phi); Z.vlo = tmax(Z.vlo, pvlo); Z.vhi = tmin(Z.vhi, pvhi); if (Z.lo > Z.hi) continue;
                    Z.sample = z.v[53]; if (Z.sample < 0 || Z.sample >= (int)samples.size()) continue;
                    auto add = [&](int op, int def) { return (z.has[op] ? z.v[op] : def) + (pz.has[op] ? pz.v[op] : 0); };
                    Z.root = z.has[58] ? z.v[58] : -1; Z.mode = z.has[54] ? z.v[54] & 3 : 0;
                    Z.startOfs = (z.has[0] ? z.v[0] : 0) + (z.has[4] ? z.v[4] * 32768 : 0); Z.endOfs = (z.has[1] ? z.v[1] : 0) + (z.has[12] ? z.v[12] * 32768 : 0);
                    Z.loopSOfs = (z.has[2] ? z.v[2] : 0) + (z.has[45] ? z.v[45] * 32768 : 0); Z.loopEOfs = (z.has[3] ? z.v[3] : 0) + (z.has[50] ? z.v[50] * 32768 : 0);
                    Z.tune = add(51, 0) + add(52, 0) / 100.0f; Z.atten = add(48, 0) / 10.0f; Z.pan = clampf(add(17, 0) / 500.0f, -1, 1);
                    Z.attack = tc2s(add(34, -12000)); Z.hold = tc2s(add(35, -12000)); Z.decay = tc2s(add(36, -12000)); Z.release = tc2s(add(38, -12000));
                    Z.sustain = powf(10.0f, -clampf(add(37, 0) / 10.0f, 0, 144) / 20.0f);
                    Z.cutoff = 8.176f * powf(2.0f, add(8, 13500) / 1200.0f);
                    P.zones.push_back(Z);
                }
            }
            presets.push_back(P);
        }
        ok = !presets.empty(); return ok;
    }
    const Preset* find(int bank, int prog) const { for (const Preset& p : presets) if (p.bank == bank && p.prog == prog) return &p; return nullptr; }
    const Preset* findName(const char* sub) const { for (const Preset& p : presets) if (strstr(p.name.c_str(), sub)) return &p; return nullptr; }

    // ---- a voice: one zone of one note
    struct Voice {
        const SF2* sf = nullptr; const Zone* z = nullptr; double pos = 0, inc = 0; double s0 = 0, s1 = 0, l0 = 0, l1 = 0;
        float gain = 0, env = 0, t = 0, relT = -1, relFrom = 0, panL = 1, panR = 1, lp = 0, lpg = 1; bool loop = false, on = false; int note = 0, id = 0;
        int stage = 0; float atkInc = 1, dd = 0, kd = 0, kr = 0;   // envelope: 0 attack, 1 hold, 2 decay/sustain; per-sample multipliers, no exp() per sample
    };
    // start a voice for each zone matching the note; returns how many were started
    int noteOn(std::vector<Voice>& vs, const Preset* p, int note, int vel, float gain, float pan, int outRate, int id) const {
        if (!p) return 0; int n = 0;
        for (const Zone& z : p->zones) {
            if (note < z.lo || note > z.hi || vel < z.vlo || vel > z.vhi) continue;
            const Sample& s = samples[z.sample]; Voice v; v.sf = this; v.z = &z; v.note = note; v.id = id;
            int root = z.root >= 0 ? z.root : s.pitch; float semis = note - root + z.tune + s.corr / 100.0f;
            v.inc = (double)s.rate / outRate * pow(2.0, semis / 12.0);
            v.s0 = (double)s.start + z.startOfs; v.s1 = (double)s.end + z.endOfs; v.l0 = (double)s.ls + z.loopSOfs; v.l1 = (double)s.le + z.loopEOfs;
            if (v.s1 > data.size()) v.s1 = (double)data.size(); v.loop = (z.mode == 1 || z.mode == 3) && v.l1 > v.l0 + 2 && v.l1 <= v.s1 + 1; v.pos = v.s0;
            float vg = (vel / 127.0f); vg *= vg;
            v.gain = gain * vg * powf(10.0f, -z.atten / 20.0f * .4f);   // soundfonts' attenuation is commonly scaled down (as in many players)
            float pp = clampf(pan + z.pan, -1, 1); v.panL = sqrtf(.5f * (1 - pp)) * 1.41f; v.panR = sqrtf(.5f * (1 + pp)) * 1.41f;
            v.lpg = 1 - expf(-2 * PI * tmin(z.cutoff, outRate * .45f) / outRate); v.on = true;
            float dt = 1.0f / outRate; v.atkInc = z.attack > 1e-4f ? dt / z.attack : 1.0f; v.env = 0; v.stage = 0;
            v.kd = expf(-6.9f * dt / tmax(z.decay, 1e-3f)); v.kr = expf(-6.9f * dt / tmax(z.release, .01f));   // -60 dB over the decay / release time
            vs.push_back(v); n++;
        }
        return n;
    }
    static void noteOff(std::vector<Voice>& vs, int id) { for (Voice& v : vs) if (v.id == id && v.relT < 0) { v.relT = 0; v.relFrom = v.env; } }
    // render one sample of every voice; dead voices are removed
    void render(std::vector<Voice>& vs, float& L, float& R, float dt) const {
        for (size_t i = 0; i < vs.size();) {
            Voice& v = vs[i]; const Zone& z = *v.z; v.t += dt; float e = v.env;
            if (v.relT >= 0) { v.relT += dt; e *= v.kr; }
            else if (v.stage == 0) { e += v.atkInc; if (e >= 1) { e = 1; v.stage = 1; } }
            else if (v.stage == 1) { if (v.t >= z.attack + z.hold) { v.stage = 2; v.dd = 1 - z.sustain; } }
            else { v.dd *= v.kd; e = z.sustain + v.dd; }
            v.env = e;
            size_t ip = (size_t)v.pos; bool dead = e < 1e-4f && (v.relT >= 0 || v.stage == 2);
            if (!dead && ip + 1 < data.size() && v.pos < v.s1) {
                float fr = (float)(v.pos - ip), x = (data[ip] + (data[ip + 1] - data[ip]) * fr) * (1.0f / 32768.0f);
                v.lp += (x - v.lp) * v.lpg; float o = v.lp * e * v.gain; L += o * v.panL; R += o * v.panR;
                v.pos += v.inc; if (v.loop && v.pos >= v.l1 && (z.mode == 1 || v.relT < 0)) v.pos -= (v.l1 - v.l0);
            } else dead = true;
            if (dead) { vs[i] = vs.back(); vs.pop_back(); } else i++;
        }
    }
};
