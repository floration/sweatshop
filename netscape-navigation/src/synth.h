// synth.h - plays MIDI with the instruments every Windows PC has had since 1996: the file gm.dls in the system folder, the sound of
// the Microsoft GS Wavetable Synth. It is read from there when the first song plays and never copied. If it is missing there is a
// small set of plain waves, made here. Only the sound thread calls MusicBox::render; everybody else talks to it through atomics.
#pragma once
#include "midifile.h"
#include <atomic>
#include <memory>

// ------------------------------------------------------------------ the instruments
struct GmWave { std::vector<int16_t> s; int rate = 22050, unity = 60, fine = 0; float gain = 0; bool loop = false; int a = 0, n = 0; };   // gain in dB; the loop starts at a and is n long
struct GmArt {                                               // times in timecents: 1200 is twice as long, 0 is a second
    float attack = -32768, decay = -32768, sustain = 100, release = -32768, velAttack = 0, keyDecay = 0;                         // loudness
    float attack2 = -32768, decay2 = -32768, sustain2 = 100, release2 = -32768, velAttack2 = 0, keyDecay2 = 0, bend2 = 0;        // pitch, in cents
    float lfoHz = 5, lfoWait = .01f, lfoPitch = 0, lfoPitchMod = 0, lfoLoud = 0, lfoLoudMod = 0, pan = 0;
};
struct GmRegion { int lo = 0, hi = 127, vlo = 0, vhi = 127, group = 0, wave = -1; bool twice = false, own = false; int unity = 60, fine = 0; float gain = 0; bool loop = false; int a = 0, n = 0; bool art = false; GmArt eg; };
struct GmInst { bool drum = false; int bank = 0, prog = 0; std::vector<GmRegion> r; };

class GmSet {
    static uint32_t u32le(const uint8_t* p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
    static int u16le(const uint8_t* p) { return p[0] | p[1] << 8; }
    static constexpr uint32_t tag(const char* s) { return (uint8_t)s[0] | (uint8_t)s[1] << 8 | (uint8_t)s[2] << 16 | (uint32_t)(uint8_t)s[3] << 24; }
    // every piece of a RIFF list: what it is called, what is in it, and where it starts
    template <class F> static void pieces(const uint8_t* d, size_t n, F f) {
        for (size_t p = 0; p + 8 <= n;) {
            const size_t len = std::min((size_t)u32le(d + p + 4), n - p - 8);
            if (u32le(d + p) == tag("LIST") && len >= 4) f(u32le(d + p + 8), d + p + 12, len - 4, p); else f(u32le(d + p), d + p + 8, len, p);
            p += 8 + len + (len & 1);
        }
    }
    template <class T> static void wsmp(const uint8_t* d, size_t n, T& o) {
        if (n < 20) return;
        o.unity = u16le(d + 4); o.fine = (int16_t)u16le(d + 6); o.gain = (int32_t)u32le(d + 8) / 655360.f; o.loop = false;
        const size_t at = u32le(d); if (u32le(d + 16) && at + 16 <= n) { o.loop = true; o.a = (int)u32le(d + at + 8); o.n = (int)u32le(d + at + 12); }
    }
    static void art(const uint8_t* d, size_t n, GmArt& o) {
        if (n < 8) return;
        size_t p = u32le(d); for (uint32_t k = u32le(d + 4); k-- && p + 12 <= n; p += 12) {
            const int src = u16le(d + p), ctl = u16le(d + p + 2), dst = u16le(d + p + 4); const int32_t raw = (int32_t)u32le(d + p + 8); const float v = raw == INT32_MIN ? -32768.f : raw / 65536.f;
            enum { NONE, LFO, VEL, KEY, EG1, EG2, MOD = 0x81 };
            if (src == NONE) switch (dst) {
                case 0x104: o.lfoHz = 440 * powf(2, (v - 6900) / 1200); break; case 0x105: o.lfoWait = secs(v); break; case 4: o.pan = v / 1000; break;
                case 0x206: o.attack = v; break; case 0x207: o.decay = v; break; case 0x209: o.release = v; break; case 0x20A: o.sustain = v / 10; break;
                case 0x30A: o.attack2 = v; break; case 0x30B: o.decay2 = v; break; case 0x30D: o.release2 = v; break; case 0x30E: o.sustain2 = v / 10; break; }
            if (src == VEL && dst == 0x206) o.velAttack = v;
            if (src == VEL && dst == 0x30A) o.velAttack2 = v;
            if (src == KEY && dst == 0x207) o.keyDecay = v;
            if (src == KEY && dst == 0x30B) o.keyDecay2 = v;
            if (src == EG2 && dst == 3) o.bend2 = v;
            if (src == LFO && dst == 3) (ctl == MOD ? o.lfoPitchMod : o.lfoPitch) = v;
            if (src == LFO && dst == 1) (ctl == MOD ? o.lfoLoudMod : o.lfoLoud) = v / 10;
        }
    }
    void wave(const uint8_t* d, size_t n) {
        GmWave w; int bits = 16, chans = 1;
        pieces(d, n, [&](uint32_t id, const uint8_t* q, size_t k, size_t) {
            if (id == tag("fmt ") && k >= 16) { chans = std::max(1, u16le(q + 2)); w.rate = (int)u32le(q + 4); bits = u16le(q + 14); }
            if (id == tag("wsmp")) wsmp(q, k, w);
            if (id == tag("data")) { const size_t by = bits / 8 * chans; if (!by) return; w.s.resize(k / by); for (size_t i = 0; i < w.s.size(); i++) w.s[i] = bits == 8 ? (int16_t)((q[i * by] - 128) * 256) : (int16_t)u16le(q + i * by); }
        });
        waves.push_back(std::move(w));
    }
    void spare();
public:
    std::vector<GmWave> waves; std::vector<GmInst> inst; bool real = false;
    static float secs(float tc) { return tc <= -32000 ? 0 : powf(2, std::min(tc, 9000.f) / 1200); }
    bool read(const std::vector<uint8_t>& f) {
        waves.clear(); inst.clear(); if (f.size() < 12 || memcmp(f.data(), "RIFF", 4) || memcmp(&f[8], "DLS ", 4)) return false;
        std::map<uint32_t, int> at; std::vector<uint32_t> cue;   // where each wave starts, and which one a region means
        pieces(&f[12], f.size() - 12, [&](uint32_t id, const uint8_t* d, size_t n, size_t) {
            if (id == tag("ptbl") && n >= 8) for (size_t p = u32le(d), k = u32le(d + 4); k-- && p + 4 <= n; p += 4) cue.push_back(u32le(d + p));
            if (id == tag("wvpl")) pieces(d, n, [&](uint32_t, const uint8_t* q, size_t k, size_t p) { at[(uint32_t)p] = (int)waves.size(); wave(q, k); });
            if (id == tag("lins")) pieces(d, n, [&](uint32_t, const uint8_t* q, size_t k, size_t) {
                GmInst in; GmArt all; bool has = false;
                pieces(q, k, [&](uint32_t id2, const uint8_t* e, size_t m, size_t) {
                    if (id2 == tag("insh") && m >= 12) { const uint32_t b = u32le(e + 4); in.drum = b >> 31; in.bank = b & 0x7F7F; in.prog = e[8] & 127; }
                    if (id2 == tag("lart")) pieces(e, m, [&](uint32_t, const uint8_t* g, size_t l, size_t) { art(g, l, all); has = true; });
                    if (id2 == tag("lrgn")) pieces(e, m, [&](uint32_t, const uint8_t* g, size_t l, size_t) {
                        GmRegion r; pieces(g, l, [&](uint32_t id3, const uint8_t* h, size_t z, size_t) {
                            if (id3 == tag("rgnh") && z >= 12) { r.lo = u16le(h); r.hi = u16le(h + 2); r.vlo = u16le(h + 4); r.vhi = u16le(h + 6); r.twice = u16le(h + 8) & 1; r.group = u16le(h + 10); if (!r.vhi) r.vhi = 127; }
                            if (id3 == tag("wsmp")) { wsmp(h, z, r); r.own = true; }
                            if (id3 == tag("wlnk") && z >= 12) r.wave = (int)u32le(h + 8);
                            if (id3 == tag("lart")) pieces(h, z, [&](uint32_t, const uint8_t* y, size_t x, size_t) { art(y, x, r.eg); r.art = true; });
                        });
                        in.r.push_back(r);
                    });
                });
                if (has) for (auto& r : in.r) if (!r.art) r.eg = all;
                inst.push_back(std::move(in));
            });
        });
        for (auto& in : inst) { for (auto& r : in.r) finish(r, r.wave >= 0 && r.wave < (int)cue.size() && at.count(cue[r.wave]) ? at[cue[r.wave]] : -1); in.r.erase(std::remove_if(in.r.begin(), in.r.end(), [](const GmRegion& r) { return r.wave < 0; }), in.r.end()); }
        return real = !waves.empty() && find(0, false) && find(0, true);
    }
    void finish(GmRegion& r, int w) {
        r.wave = w; if (w < 0) return;
        const GmWave& q = waves[w]; const int len = (int)q.s.size(); if (len < 2) { r.wave = -1; return; }
        if (!r.own) { r.unity = q.unity; r.fine = q.fine; r.gain = q.gain; r.loop = q.loop; r.a = q.a; r.n = q.n; }
        if (r.a < 0 || r.n < 2 || r.a + r.n > len) r.loop = false;
    }
    const GmInst* find(int prog, bool drum) const {
        const GmInst* any = nullptr;
        for (auto& i : inst) if (i.drum == drum && !i.r.empty()) { if (i.prog == prog && !i.bank) return &i; if (!any && !i.prog) any = &i; }
        return any;
    }
    // where Windows keeps it. Always leaves something that can be played
    void load(bool plain = false) {
        std::vector<uint8_t> f; wchar_t dir[MAX_PATH] = {}; GetSystemDirectoryW(dir, MAX_PATH - 32);
        if (!plain) if (FILE* h = _wfopen((std::wstring(dir) + L"\\drivers\\gm.dls").c_str(), L"rb")) { fseek(h, 0, SEEK_END); const long n = ftell(h); fseek(h, 0, SEEK_SET); if (n > 0 && n < 64 << 20) { f.resize((size_t)n); f.resize(fread(f.data(), 1, f.size(), h)); } fclose(h); }
        if (!read(f)) spare();
    }
};
// one wave per family of instruments, and a drum kit out of noise
inline void GmSet::spare() {
    waves.clear(); inst.clear(); real = false; uint32_t seed = 9; auto noise = [&] { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return (seed >> 8) / 8388608.f - 1; };
    for (int k = 0; k < 4; k++) {                            // round, hollow, sharp, bell
        GmWave w; w.unity = 69; w.loop = true; w.n = 2205; w.s.resize(2205); w.gain = k == 2 ? -4.f : 0;
        for (int i = 0; i < 2205; i++) { float v = 0; const float p = 6.2831853f * 440 * i / 22050; for (int h = 1; h < 14; h++) v += sinf(p * h) * (k == 0 ? (h == 1 ? 1.f : h == 2 ? .3f : h == 3 ? .1f : 0) : k == 1 ? (h & 1 ? 1.f / h : 0) : k == 2 ? 1.f / h : (h == 1 ? 1.f : h == 4 ? .5f : h == 9 ? .2f : 0)); w.s[i] = (int16_t)(v * 13000); }
        waves.push_back(w);
    }
    for (int k = 0; k < 4; k++) {                            // kick, snare, hat, cymbal
        GmWave w; const int n = k == 0 ? 6000 : k == 1 ? 5000 : k == 2 ? 1400 : 22050; w.s.resize(n); float was = 0;
        for (int i = 0; i < n; i++) { const float t = i / 22050.f, e = expf(-t * (k == 0 ? 14 : k == 1 ? 20 : k == 2 ? 80 : 4)), r = noise(), hi = r - was; was = r; w.s[i] = (int16_t)(26000 * e * (k == 0 ? sinf(6.2831853f * (48 * t + 5 * (1 - expf(-t * 40)))) : k == 1 ? r * .6f + .4f * sinf(1200 * t) : hi * .4f)); }
        waves.push_back(w);
    }
    for (int p = 0; p < 128; p++) {
        static const int FAM[16] = { 0, 3, 1, 2, 0, 2, 0, 2, 1, 0, 2, 0, 2, 3, 3, 0 }; const int f = p / 8; const bool rings = f < 2 || f == 3 || f == 4 || f == 13 || f == 14;
        GmInst in; in.prog = p; GmRegion r; r.eg.attack = f == 6 || f == 11 ? -3000.f : -9000.f; r.eg.decay = rings ? 3400.f : -32768.f; r.eg.sustain = rings ? 0.f : 100.f; r.eg.release = f == 11 ? 600.f : -400.f; r.eg.lfoPitchMod = 50; finish(r, FAM[f]); in.r.push_back(r); inst.push_back(in);
    }
    GmInst kit; kit.drum = true;
    for (int k = 27; k < 88; k++) { GmRegion r; r.lo = r.hi = k; r.eg.release = 1200; const bool hat = k == 42 || k == 44 || k == 46; if (hat) r.group = 1; finish(r, k == 35 || k == 36 || k == 41 || k == 43 || k == 45 || k == 47 || k == 48 || k == 50 ? 4 : k == 49 || k == 51 || k == 52 || k == 55 || k == 57 || k == 59 || k == 46 ? 7 : hat || k == 70 || k == 69 || k == 82 ? 6 : 5); r.unity = r.wave == 4 && k > 36 ? k - (k - 36) / 2 : k; kit.r.push_back(r); }
    inst.push_back(kit);
}

// ------------------------------------------------------------------ the synthesizer: 16 channels, 96 notes at once
class Synth {
    static const int RATE = 48000, NV = 96;
    struct Chan { int prog = 0, rpnL = 127, rpnM = 127; float vol = .62f, pan = .5f, expr = 1, mod = 0, bend = 0, range = 2; bool pedal = false; const GmInst* ins = nullptr; };
    struct Note {
        bool on = false, pedal = false; const GmRegion* r = nullptr; const GmWave* w = nullptr; int ch = 0, key = 0, st = 0, st2 = 0;   // st: 0 attack, 1 decay, 2 release
        double at = 0; float lvl = 0, db = 0, bend = 0, amp = 0, gl = 0, gr = 0, age = 0, attack = 0, decay = 0, release = 0, attack2 = 0, decay2 = 0, release2 = 0; bool fresh = false;
        float lastL = 0, lastR = 0;
    };
    Chan c[16]; Note v[NV]; const GmSet* set = nullptr; float cutL = 0, cutR = 0;
    static float speed(float s, float dt) { return s < .002f ? 1e3f : dt / s; }
    void instrument(int ch) { c[ch].ins = set ? set->find(c[ch].prog, ch == 9) : nullptr; }
    void off(Note& n) { if (n.st == 2) return; n.db = n.st == 0 ? 20 * log10f(std::max(n.lvl, 1e-5f)) : n.db; n.st = n.st2 = 2; }
    void choke(Note& n) { off(n); n.release = std::min(n.release, .08f); }
    void on(int ch, int key, int vel) {
        const GmInst* in = c[ch].ins; if (!in) return;
        const GmRegion* r = nullptr; for (auto& q : in->r) if (key >= q.lo && key <= q.hi && vel >= q.vlo && vel <= q.vhi) { r = &q; break; }
        if (!r) return;
        for (auto& n : v) if (n.on && n.ch == ch && ((n.key == key && !r->twice) || (r->group && n.r->group == r->group))) { if (n.key == key && ch != 9) off(n); else choke(n); }
        Note* p = nullptr; float worst = 1e9f;               // a free one, or the one that is missed least
        for (auto& n : v) { if (!n.on) { p = &n; break; } const float s = std::max(n.gl, n.gr) * (n.st == 2 ? .2f : 1.f) - n.age * .0004f; if (s < worst) { worst = s; p = &n; } }
        if (p->on) { cutL += p->lastL; cutR += p->lastR; }
        const GmArt& e = r->eg; const float kv = vel / 128.f, kk = key / 128.f; Note n; n.on = n.fresh = true; n.r = r; n.w = &set->waves[r->wave]; n.ch = ch; n.key = key; n.amp = vel * vel / 16129.f;
        n.attack = GmSet::secs(e.attack + (e.attack > -32000 ? e.velAttack * kv : 0)); n.decay = GmSet::secs(e.decay + (e.decay > -32000 ? e.keyDecay * kk : 0)); n.release = GmSet::secs(e.release);
        n.attack2 = GmSet::secs(e.attack2 + (e.attack2 > -32000 ? e.velAttack2 * kv : 0)); n.decay2 = GmSet::secs(e.decay2 + (e.decay2 > -32000 ? e.keyDecay2 * kk : 0)); n.release2 = GmSet::secs(e.release2);
        *p = n;
    }
public:
    void start(const GmSet* s) { set = s; reset(); }
    void quiet() { for (auto& n : v) if (n.on) { off(n); n.release = std::min(n.release, .06f); } }
    void reset() { quiet(); for (int i = 0; i < 16; i++) { c[i] = Chan(); instrument(i); } }
    int sounding() const { int k = 0; for (auto& n : v) k += n.on; return k; }
    void event(int st, int a, int b, bool notes = true) {
        const int ch = st & 15; Chan& k = c[ch];
        switch (st & 0xF0) {
        case 0x90:
            if (!notes) break;
            if (b) { on(ch, a, b); break; }
            for (auto& n : v) if (n.on && n.st != 2 && n.ch == ch && n.key == a && !n.pedal) { if (k.pedal) n.pedal = true; else off(n); break; }
            break;
        case 0xC0: k.prog = a; instrument(ch); break;
        case 0xE0: k.bend = ((a | b << 7) - 8192) / 8192.f; break;
        case 0xB0:
            if (a == 1) k.mod = b / 127.f;
            if (a == 6 && !k.rpnL && !k.rpnM) k.range = (float)b;
            if (a == 7) k.vol = b * b / 16129.f;
            if (a == 10) k.pan = std::clamp((b - 1) / 126.f, 0.f, 1.f);
            if (a == 11) k.expr = b * b / 16129.f;
            if (a == 64) { k.pedal = b >= 64; if (!k.pedal) for (auto& n : v) if (n.on && n.ch == ch && n.pedal) { n.pedal = false; off(n); } }
            if (a == 100) k.rpnL = b;
            if (a == 101) k.rpnM = b;
            if (a == 120 || a == 123) for (auto& n : v) if (n.on && n.ch == ch) off(n);
            break;
        }
    }
    // adds n samples, at most 64
    void render(float* L, float* R, int count) {
        const float dt = count / (float)RATE;
        for (auto& n : v) {
            if (!n.on) continue;
            const GmArt& e = n.r->eg; const Chan& k = c[n.ch]; n.age += dt;
            if (n.st == 0) { n.lvl += speed(n.attack, dt); if (n.lvl >= 1) { n.lvl = 1; n.st = 1; n.db = 0; } }
            else if (n.st == 1) { const float low = (e.sustain - 100) * .96f; n.db = std::max(low, n.db - 96 * speed(n.decay, dt)); }
            else n.db -= 96 * speed(std::max(n.release, .02f), dt);
            if (n.st2 == 0) { n.bend += speed(n.attack2, dt); if (n.bend >= 1) { n.bend = 1; n.st2 = 1; } }
            else if (n.st2 == 1) n.bend = std::max(e.sustain2 / 100, n.bend - speed(n.decay2, dt));
            else n.bend = std::max(0.f, n.bend - speed(n.release2, dt));
            const float lfo = n.age > e.lfoWait ? sinf(6.2831853f * e.lfoHz * (n.age - e.lfoWait)) : 0, db = (n.st ? n.db : 0) + n.r->gain + lfo * (e.lfoLoud + e.lfoLoudMod * k.mod);
            const bool last = n.st && n.db < -90; const float g = last ? 0 : (n.st ? 1 : n.lvl) * powf(10, db / 20) * n.amp * k.vol * k.expr;
            const float pan = std::clamp(k.pan + e.pan, 0.f, 1.f) * 1.5707963f, gl = g * cosf(pan), gr = g * sinf(pan);
            if (n.fresh) { n.fresh = false; if (n.attack < .003f) { n.gl = gl; n.gr = gr; } }   // a drum starts at once, everything else without a step
            const float cents = (n.key - n.r->unity) * 100.f + n.r->fine + k.bend * k.range * 100 + n.bend * e.bend2 + lfo * (e.lfoPitch + e.lfoPitchMod * k.mod);
            const double step = n.w->rate / (double)RATE * pow(2, cents / 1200); const int16_t* s = n.w->s.data(); const int len = (int)n.w->s.size(), stop = n.r->loop ? n.r->a + n.r->n : len;
            const float dl = (gl - n.gl) / count, dr = (gr - n.gr) / count; bool over = false;
            for (int i = 0; i < count; i++) {
                while (n.at >= stop) { if (!n.r->loop) { over = true; break; } n.at -= n.r->n; }
                if (over) break;
                const int p = (int)n.at, q = p + 1 < stop ? p + 1 : n.r->loop ? n.r->a : p; const float f = (float)(n.at - p), x = (s[p] + (s[q] - s[p]) * f) / 32768.f;
                n.gl += dl; n.gr += dr; n.lastL = x * n.gl; n.lastR = x * n.gr; L[i] += n.lastL; R[i] += n.lastR; n.at += step;
            }
            if (over) { cutL += n.lastL; cutR += n.lastR; }
            if (over || last) n.on = false;
        }
        for (int i = 0; i < count; i++) { L[i] += cutL; R[i] += cutR; cutL *= .99f; cutR *= .99f; }
    }
};

// ------------------------------------------------------------------ the room around it. DIRECT is no room at all
struct RoomKind { const char* name; float size, secs, wet, dull; };
static const RoomKind ROOMKIND[] = { { "DOME", 1.5f, 3.6f, .42f, .22f }, { "HALL", 1.15f, 2.1f, .34f, .30f }, { "CHURCH", 1.9f, 5.2f, .46f, .42f }, { "STUDIO", .42f, .5f, .26f, .20f }, { "DIRECT", 1, 0, 0, 0 } };
enum { ROOM_DIRECT = 4, NROOMKIND = 5 };
class Reverb {
    static const int LINES = 8, MASK = 8191; std::vector<float> d[LINES]; int at = 0, len[LINES] = {}, kind = ROOM_DIRECT; float low[LINES] = {}, back[LINES] = {}, wet = 0;
public:
    void run(float* L, float* R, int n, int want) {
        const bool leave = want != kind; const float to = leave ? 0 : ROOMKIND[kind].wet;
        if (leave && wet < .002f) {
            kind = want; static const int B[LINES] = { 1117, 1361, 1619, 1877, 2131, 2423, 2711, 3067 };
            for (int i = 0; i < LINES; i++) { d[i].assign(MASK + 1, 0); low[i] = 0; len[i] = std::min((int)MASK, (int)(B[i] * ROOMKIND[kind].size)); back[i] = ROOMKIND[kind].secs > 0 ? powf(10, -3.f * len[i] / 48000 / ROOMKIND[kind].secs) : 0; }
        }
        if (kind == ROOM_DIRECT) return;
        const float dull = ROOMKIND[kind].dull;
        for (int i = 0; i < n; i++, at++) {
            wet += (to - wet) * .0008f; float o[LINES], sum = 0;
            for (int k = 0; k < LINES; k++) { low[k] += (d[k][(at - len[k]) & MASK] - low[k]) * (1 - dull); o[k] = low[k] * back[k]; sum += o[k]; }
            const float mono = (L[i] + R[i]) * .25f; sum *= 2.f / LINES;
            for (int k = 0; k < LINES; k++) d[k][at & MASK] = o[k] - sum + (k & 1 ? R[i] * .3f : L[i] * .3f) + mono * .3f;
            L[i] = L[i] * (1 - wet * .4f) + (o[0] - o[2] + o[4] - o[6]) * wet; R[i] = R[i] * (1 - wet * .4f) + (o[1] - o[3] + o[5] - o[7]) * wet;
        }
    }
};

// ------------------------------------------------------------------ the player that the sound thread runs
class MusicBox {
    Synth y; Reverb hall; const Song* s = nullptr; size_t i = 0; double t = 0; float amp = 0, lim = 1; int tail = 0;
    void jump(double to) { y.reset(); i = 0; t = to; while (i < s->ev.size() && s->ev[i].t < to) { const SongEv& e = s->ev[i++]; y.event(e.st, e.a, e.b, false); } tail = 0; }
public:
    // from the window to the sound thread
    std::atomic<const GmSet*> set{ nullptr }; std::atomic<const Song*> next{ nullptr }; std::atomic<double> seek{ -1 }; std::atomic<bool> play{ false }; std::atomic<int> room{ ROOM_DIRECT };
    // and back
    std::atomic<double> pos{ 0 }; std::atomic<int> voices{ 0 }; std::atomic<const Song*> done{ nullptr };
    static const int SCOPE = 4096; float wave[SCOPE] = {}; std::atomic<unsigned> waveAt{ 0 };
    static constexpr float LOUD = .5f;
    // writes n samples, at most 64. false: there is nothing to hear
    bool render(float* L, float* R, int n) {
        for (int k = 0; k < n; k++) L[k] = R[k] = 0;
        if (const Song* q = next.exchange(nullptr)) { s = q; y.start(set.load()); jump(0); pos = 0; done = nullptr; lim = 1; }
        if (!s) return false;
        const double to = seek.exchange(-1); if (to >= 0) { jump(std::min(to, s->len)); pos = t; done = nullptr; }
        const bool on = play; if (!on && amp < .0005f) { amp = 0; return false; }
        if (on) {                                            // a pause stops the clock and the notes together
            t += n / 48000.0; while (i < s->ev.size() && s->ev[i].t <= t) { const SongEv& e = s->ev[i++]; y.event(e.st, e.a, e.b); }
            if (i >= s->ev.size() && t >= s->len) { if (!tail) y.quiet(); tail += n; if (tail > 48000 * (room == ROOM_DIRECT ? 1 : 4)) done = s; }
            pos = std::min(t, s->len);
        }
        y.render(L, R, n); const int where = room; hall.run(L, R, n, where); voices = y.sounding();
        float top = 0; const float loud = LOUD * s->gain; for (int k = 0; k < n; k++) { L[k] *= loud; R[k] *= loud; top = std::max({ top, fabsf(L[k]), fabsf(R[k]) }); }
        const float want = std::min(1.f, .8f / std::max(top, .01f)), from = lim; lim = want < lim ? want : lim + (want - lim) * .0015f; const float d = (lim - from) / n; float g = from;
        for (int k = 0; k < n; k++) { g += d; amp += ((on ? 1.f : 0.f) - amp) * .006f; L[k] *= g * amp; R[k] *= g * amp; }
        unsigned w = waveAt.load(std::memory_order_relaxed); for (int k = 0; k < n; k++) wave[w++ % SCOPE] = (L[k] + R[k]) * .5f; waveAt.store(w, std::memory_order_release);
        return true;
    }
};
// A piano alone is far softer than a drum kit with everything. This listens to three places of a song and says how much louder it
// should be, so that nobody has to run to the volume knob. Soft music stays a little softer than loud music
static float songLevel(Song s, const GmSet& set) {
    std::unique_ptr<MusicBox> b(new MusicBox); s.gain = 1; b->set = &set; b->next = &s; b->play = true; float L[64], R[64], top = 0; double sum = 0; int n = 0; b->render(L, R, 64);
    for (double at : { .1, .45, .75 }) { b->seek = s.len * at; for (int i = 0; i < 5 * 750; i++) { b->render(L, R, 64); for (int k = 0; k < 64; k++) { sum += L[k] * L[k] + R[k] * R[k]; top = std::max({ top, fabsf(L[k]), fabsf(R[k]) }); } n += 128; } }
    return std::clamp(powf(.07f / std::max(1e-4f, (float)sqrt(sum / n)), .8f), .4f, std::max(1.f, std::min(14.f, 2 / std::max(top, .01f))));
}
