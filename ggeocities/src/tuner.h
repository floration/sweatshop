// tuner.h - a tune you can edit: notes, instruments, the sound of it, a real .mod file and a code to paste. The window for it is in musictab.h.
#pragma once

namespace ed {
static const char* const IN_NAMES[] = { "square", "pulse", "thin pulse", "saw", "super saw", "triangle", "sine", "bell", "electric piano", "organ", "pluck", "acid", "brass", "strings", "flute", "guitar", "marimba", "harpsichord", "choir", "sitar", "deep bass", "slap bass", "growling bass", "steel drum", "accordion", "piano" }; static_assert(cnt(IN_NAMES) == IN_PIANO + 1, "an instrument has no name");
static const char* const KT_NAMES[] = { "chip", "techno box", "deep box", "breakbeat", "distorted", "soft" }; static_assert(cnt(KT_NAMES) == KT_SOFT + 1, "a drum kit has no name");
static const char* const DR_NAMES[] = { "kick", "snare", "hat", "clap", "rim", "open hat", "high tom", "mid tom", "low tom", "cowbell", "high conga", "low conga", "shaker", "crash" }; static const int NDRUM = 14;
static const char* const VO_NAMES[] = { "Lead", "Chords", "Bass", "Drums" };
static bool same(const Note& a, const Note& b) { return a.at == b.at && a.len == b.len && a.key == b.key && a.voice == b.voice; }

struct Song {
    std::string name = "untitled"; float bpm = 125; int in[3] = { IN_SQUARE, IN_PULSE, IN_TRI }, kit = KT_CHIP; std::vector<Note> n; static constexpr float BEATS = 32;
    bool operator==(const Song& o) const { return name == o.name && sounds(o); }
    bool sounds(const Song& o) const { return bpm == o.bpm && !memcmp(in, o.in, sizeof in) && kit == o.kit && n.size() == o.n.size() && std::equal(n.begin(), n.end(), o.n.begin(), same); }
    int drums() const { return kit; }
};
static Song fromTune(const Tune& t) {
    Song s; s.bpm = t.bpm; if (t.style >= TN_TABLE) { const TuneDef& T = TUNE_DEFS[clampv(t.style - TN_TABLE, 0, cnt(TUNE_DEFS) - 1)]; s.in[0] = T.il; s.in[1] = T.ic; s.in[2] = T.ib; s.kit = T.kit; }
    const float L = t.beats >= 1 ? t.beats : Song::BEATS; for (float o = 0; o < Song::BEATS - .01f; o += L) for (Note q : t.n) { q.at += o; if (q.at < 0) q.at += Song::BEATS; if (q.at >= Song::BEATS - .01f) continue; q.len = clampv(q.len, .05f, 16.f); q.key = q.voice == 3 ? clampv(q.key, 0, NDRUM - 1) : clampv(q.key, 12, 115); s.n.push_back(q); } return s;   // a short ring tone goes around until the eight bars are full
}
static Song roll(int style, Rng& g) {
    static const char* const A[] = { "Midnight", "Turbo", "Plastic", "Velvet", "Lost", "Electric", "Tiny", "Broken", "Golden", "Neon", "Soggy", "Cosmic", "Rusty", "Secret", "Second", "Furious" }, * const B[] = { "Elevator", "Porridge", "Modem", "Goose", "Staircase", "Holiday", "Toaster", "Horizon", "Parade", "Fax", "Dolphin", "Basement", "Sunday", "Ferry", "Carpet", "Moon" };
    const int st = style > 0 ? style : 1 + g.i(TN_COUNT - 1); Song s = fromTune(makeTune(st, g.i(100000))); const int a = g.i(cnt(A)), b = g.i(cnt(B)); s.name = std::string(A[a]) + " " + B[b]; return s;
}

// ---- the sound, 16 bits and stereo, voices a little apart. The end of the last notes runs into the beginning, so it loops without a seam
static void note(const Song& s, const Note& n, std::vector<float>& m, int R) {
    const int N = (int)m.size(); const float spb = 60 / s.bpm; const int a = (int)(n.at * spb * R), in = n.voice < 3 ? s.in[n.voice] : 0; TnVoice v; v.lf = 0x7FFF + n.key * 77 + a; const int len = n.voice == 3 ? (n.key == 13 ? R : n.key == 0 && s.kit == KT_808 ? R / 2 : R * 3 / 10) : (int)(n.len * spb * R), rel = n.voice == 3 ? R / 50 : std::max(1, (int)(tnTail(in) * R)), late = (int)(.75f * spb * R);
    const float f = 440 * powf(2, (n.key - 69) / 12.f), g = n.voice == 0 ? .27f : n.voice == 1 ? .125f : n.voice == 2 ? .36f : 1; for (int i = 0; i < len + rel; i++) { const float t = (float)i / R, e = i < len ? 1 : 1 - (float)(i - len) / rel, x = (n.voice == 3 ? tnDrum(s.kit, n.key, t, v, R) : tnInst(in, f, t, v, R)) * e * g; m[(size_t)(a + i) % N] += x; if (!n.voice) m[(size_t)(a + i + late) % N] += x * .26f; }
}
static void render(const Song& s, int mask, std::vector<short>& pcm) {
    const int R = demo::Song::R, N = std::max(1, (int)(Song::BEATS * 60 / s.bpm * R)); std::vector<float> m[4]; std::vector<std::thread> th; for (int v = 0; v < 4; v++) th.emplace_back([&, v] { const demo::NoTiny quick; m[v].assign(N, 0.f); if (mask >> v & 1) for (auto& n : s.n) if (n.voice == v) note(s, n, m[v], R); }); for (auto& t : th) t.join();
    static const float PAN[4] = { .38f, .65f, .5f, .5f }; pcm.resize((size_t)N * 2); auto q = [](float a) { a *= 2.1f; return (short)(a / (1 + fabsf(a) * .45f) * 26000); }; for (int i = 0; i < N; i++) { float l = 0, r = 0; for (int v = 0; v < 4; v++) { l += m[v][i] * (1 - PAN[v]); r += m[v][i] * PAN[v]; } pcm[(size_t)i * 2] = q(l); pcm[(size_t)i * 2 + 1] = q(r); }
}

// ---- a module for the players of the time: six channels (lead, chords as arpeggios, bass, kick, snare and friends, hats), samples made on the spot
static std::vector<u8> mod(const Song& s) {
    // as many rows to a beat as the rhythm needs; the speed makes up for it, so the tempo stays
    static const int RPB[] = { 4, 3, 8, 6 }; int rpb = 4; float best = 1e9f; for (int c : RPB) { float e = 0; for (auto& n : s.n) { const float x = n.at * c; e += fabsf(x - roundf(x)) / c; } e += c * .0004f * s.n.size(); if (e < best - 1e-4f) { best = e; rpb = c; } }
    const int speed = 24 / rpb, rows = (int)(Song::BEATS * rpb), pats = (rows + 63) / 64, bpm = clampv((int)(s.bpm + .5f), 32, 255); struct Cell { int smp = 0, per = 0, fx = 0, arg = 0; }; std::vector<Cell> c((size_t)pats * 64 * 6);
    // a sample each for the pitched voices, pitched so that the whole voice fits into the three octaves of the format
    struct Smp { std::string name; std::vector<signed char> d; int vol; }; std::vector<Smp> sm; int base[3], id[3] = {}, drum[NDRUM] = {}; const int R = 16574;
    auto add = [&](const std::string& nm, int len, int vol, const std::function<float(float, TnVoice&)>& f) { const demo::NoTiny quick; TnVoice v; v.lf = 0x7FFF; std::vector<float> w(len); float pk = .01f; for (int i = 0; i < len; i++) { const float e = std::min(1.f, (len - i) / 400.f); w[i] = f((float)i / R, v) * e; pk = std::max(pk, fabsf(w[i])); } Smp q; q.name = nm; q.vol = vol; for (float x : w) q.d.push_back((signed char)clampv((int)roundf(x / pk * 118), -127, 127)); q.d[0] = q.d[1] = 0; sm.push_back(q); return (int)sm.size(); };
    for (int v = 0; v < 3; v++) { int hi = 0, lo = 200; for (auto& n : s.n) if (n.voice == v) { hi = std::max(hi, n.key); lo = std::min(lo, n.key); } if (!hi) continue; base[v] = clampv((hi + lo) / 2 + 6, hi - 11, std::max(hi - 11, lo + 24)); const float f = 440 * powf(2, (base[v] - 69) / 12.f); const int in = s.in[v]; static const int VOL[] = { 44, 30, 56 }; id[v] = add(std::string(VO_NAMES[v]) + ", " + IN_NAMES[in], (int)(R * 3.6f), VOL[v], [=](float t, TnVoice& q) { return tnInst(in, f, t, q, R); }); }
    for (auto& n : s.n) if (n.voice == 3) { const int k = clampv(n.key, 0, NDRUM - 1); if (!drum[k]) { static const int VOL[] = { 64, 54, 20, 46, 40, 24, 50, 50, 50, 30, 40, 40, 18, 28 }; drum[k] = add(DR_NAMES[k], k == 13 ? R : k == 0 && s.kit == KT_808 ? R / 2 : R * 3 / 10, VOL[k], [&, k](float t, TnVoice& q) { return tnDrum(s.kit, k, t, q, R); }); } }
    static const int PER[36] = { 856, 808, 762, 720, 678, 640, 604, 570, 538, 508, 480, 453, 428, 404, 381, 360, 339, 320, 302, 285, 269, 254, 240, 226, 214, 202, 190, 180, 170, 160, 151, 143, 135, 127, 120, 113 }; auto per = [&](int key, int b) { int k = key - b + 24; while (k < 0) k += 12; while (k > 35) k -= 12; return PER[k]; }; auto row = [&](float at_) { return ((int)floorf(at_ * rpb + .5f)) % rows; }; auto cell = [&](int r, int ch) -> Cell& { return c[(size_t)(r % rows) * 6 + ch]; };
    for (int v = 0; v < 3; v++) {   // one note at a time; notes that start together become an arpeggio
        std::map<int, std::vector<Note>> by; for (auto& n : s.n) if (n.voice == v) by[row(n.at)].push_back(n); for (auto it = by.begin(); it != by.end(); ++it) { auto nx = std::next(it); const int from = it->first, until = nx == by.end() ? rows + by.begin()->first : nx->first; auto& g = it->second; std::sort(g.begin(), g.end(), [](const Note& a, const Note& b) { return a.key < b.key; }); float len = 0; for (auto& n : g) len = std::max(len, n.len); const int hold = std::max(1, (int)floorf(len * rpb + .4f)), root = v ? g[0].key : g.back().key; int arp = 0; if (v && g.size() > 1) { const int a = g[1].key - root, b = g.size() > 2 ? g[2].key - root : 0; if (a > 0 && a < 16 && b >= 0 && b < 16) arp = a << 4 | b; } Cell& q = cell(from, v); q.smp = id[v]; q.per = per(root, base[v]); for (int k = 0; k < hold && from + k < until && from + k < rows; k++) if (arp) { cell(from + k, v).fx = 0; cell(from + k, v).arg = arp; } if (from + hold < until && from + hold < rows) { Cell& e = cell(from + hold, v); e.fx = 0xC; e.arg = 0; } }
    }
    for (auto& n : s.n) if (n.voice == 3) { const int k = clampv(n.key, 0, NDRUM - 1), ch = k == 0 ? 3 : k == 2 || k == 5 || k == 12 || k == 13 ? 5 : 4; Cell& q = cell(row(n.at), ch); if (q.smp && ch == 4 && k != 1 && k != 3) continue; q.smp = drum[k]; q.per = PER[24]; }
    // speed and tempo go into the first row, wherever there is no effect yet; the last row jumps back early when a pattern is not full
    { int put_ = 0; for (int ch = 3; ch < 6 && put_ < 2; ch++) { Cell& q = cell(0, ch); q.fx = 0xF; q.arg = put_ ? bpm : speed; put_++; } if (rows % 64) { Cell& q = c[(size_t)(rows - 1) * 6 + 5]; q.fx = 0xB; q.arg = 0; } }
    std::vector<u8> f; auto str = [&](const std::string& t, size_t n) { for (size_t i = 0; i < n; i++) f.push_back(i < t.size() ? (u8)t[i] : 0); }; auto w16 = [&](int v) { f.push_back((u8)(v >> 8)); f.push_back((u8)v); }; str(s.name.substr(0, 19), 20); for (int i = 0; i < 31; i++) { const bool on = i < (int)sm.size(); if (on && (sm[i].d.size() & 1)) sm[i].d.push_back(0); str(on ? sm[i].name.substr(0, 21) : i == 30 ? "made with ggeocities" : "", 22); w16(on ? (int)sm[i].d.size() / 2 : 0); f.push_back(0); f.push_back(on ? (u8)sm[i].vol : 0); w16(0); w16(on ? 1 : 0); }
    f.push_back((u8)pats); f.push_back(127); for (int i = 0; i < 128; i++) f.push_back(i < pats ? (u8)i : 0); str("6CHN", 4); for (auto& q : c) { f.push_back((u8)((q.smp & 0xF0) | (q.per >> 8))); f.push_back((u8)q.per); f.push_back((u8)((q.smp & 15) << 4 | q.fx)); f.push_back((u8)q.arg); } for (auto& q : sm) f.insert(f.end(), (const u8*)q.d.data(), (const u8*)q.d.data() + q.d.size()); return f;
}

// ---- as text: GT1- and then the same letters recipe codes use
static const char TAG[] = "GT1-";
static std::string code(const Song& s) {
    std::vector<u8> o; auto num = [&](u32 v) { while (v > 127) { o.push_back((u8)(v | 128)); v >>= 7; } o.push_back((u8)v); }; num((u32)s.name.size()); o.insert(o.end(), s.name.begin(), s.name.end()); num((u32)(s.bpm * 10 + .5f)); for (int v : s.in) num(v); num(s.kit); num((u32)s.n.size()); for (auto& n : s.n) { num((u32)(n.at * 192 + .5f)); num((u32)(n.len * 192 + .5f)); num(n.key); num(n.voice); }
    const u32 c = crc32(o.data(), o.size()); o.push_back((u8)c); o.push_back((u8)(c >> 8)); std::string t = TAG; u32 a = 0; int b = 0; for (u8 q : o) { a = a << 8 | q; b += 8; while (b >= 6) { b -= 6; t += B64[a >> b & 63]; } } if (b) t += B64[a << (6 - b) & 63]; return t;
}
static bool read(const std::string& t, Song& s) {
    const size_t p = t.find(TAG); if (p == std::string::npos) return false; std::vector<u8> d; u32 a = 0; int b = 0; for (size_t i = p + 4; i < t.size() && t[i]; i++) { const char* q = strchr(B64, t[i]); if (!q) break; a = a << 6 | (u32)(q - B64); b += 6; if (b >= 8) { b -= 8; d.push_back((u8)(a >> b)); } } if (d.size() < 12 || d.size() > 60000) return false; size_t e = d.size() - 2; auto good = [&](size_t n) { const u32 c = crc32(d.data(), n); return d[n] == (u8)c && d[n + 1] == (u8)(c >> 8); }; if (!good(e)) { if (good(e - 1)) e--; else return false; }
    size_t at_ = 0; bool ok = true; auto num = [&]() -> u32 { u32 v = 0; for (int k = 0; k < 35; k += 7) { if (at_ >= e) { ok = false; return 0; } const u8 q = d[at_++]; v |= (u32)(q & 127) << k; if (!(q & 128)) break; } return v; }; Song o; const u32 ln = num(); if (!ok || ln > e - at_ || ln > 200) return false; o.name.assign((const char*)&d[at_], ln); at_ += ln; for (char& c : o.name) if ((u8)c < 32 || (u8)c > 126) c = ' '; o.bpm = clampv(num() / 10.f, 40.f, 255.f); for (int& v : o.in) v = clampv<int>((int)num(), 0, IN_PIANO); o.kit = clampv<int>((int)num(), 0, KT_SOFT); const u32 n = num(); if (!ok || n > 6000) return false; for (u32 i = 0; i < n; i++) { Note q; q.at = clampv(num() / 192.f, 0.f, Song::BEATS - .01f); q.len = clampv(num() / 192.f, .05f, 16.f); q.key = (int)num(); q.voice = clampv<int>((int)num(), 0, 3); q.key = q.voice == 3 ? clampv(q.key, 0, NDRUM - 1) : clampv(q.key, 12, 115); if (!ok) return false; o.n.push_back(q); } s = o; return true;
}
}
