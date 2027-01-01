// fresh.h - dice with a memory. A wall is no longer a hundred blind throws: every slot is thrown a few times, and the throw that looks least like what is already on the wall, or was on the last walls, gets it. Included by app.h.
#pragma once
#include <unordered_map>

static u64 textKey(const std::string& s) { u64 h = 1469598103934665603ull; for (char c : s) h = (h ^ (u8)c) * 1099511628211ull; return h; }
struct Fresh {
    struct Seen { std::unordered_map<u64, float> n; }; std::vector<Seen> by; int tries = 9;
    // how much it bothers people to meet the same value again; things bother most, technical knobs not at all
    static float care(const Recipe& r, int f) {
        switch (f) { case R_KIND: case R_SIZE: case R_SEED: case R_FRAMES: case R_DELAY: case R_COLORS: case R_PALM: case R_DITHER: case R_HALO: case R_PIX: return 0; case R_MOTIF: case R_MOTIF2: case R_OBJ: case R_OBJ2: case R_FAN: return 4; }
        const int n = fieldCount(r, f); if (n < 8 || n >= 100000) return 0;
        switch (f) { case R_TREND: return 1.6f; case R_PAL: return 1.3f; case R_BG: return 2.2f; case R_FONT: return 1.1f; case R_FILL: case R_LOOK: return .9f; case R_SCENE: case R_SOLID: return 1; case R_BORDER: case R_DECO: case R_MOTION: case R_ARR: case R_TINT: return .25f; case R_LAYOUT: return .8f; }
        return std::min(1.6f, .3f + n / 50.f);
    }
    template <class F> static void parts(const Recipe& r, F f) {
        for (int i = 0; i < R_N; i++) { if (!fieldUsed(r, i)) continue; const float w = care(r, i); if (w <= 0) continue; const int same = i == R_MOTIF2 ? R_MOTIF : i == R_OBJ2 ? R_OBJ : i, k = i == R_LAYOUT || i >= R_X0 ? r[R_KIND] + 1 : 0; f((u64)same << 40 | (u64)k << 24 | (u32)(r[i] & 0xFFFFFF), (i == R_MOTIF && (r[R_KIND] == KD_TILE)) ? 0 : w); }
        if (!r.text.empty()) f(textKey(r.text) | 1ull << 63, r.text.size() > 2 ? 2.5f : .5f);
    }
    Seen& seen(int mode) { if ((int)by.size() <= mode) by.resize(mode + 1); return by[mode]; }
    void begin(int mode) { auto& n = seen(mode).n; for (auto i = n.begin(); i != n.end();) { i->second *= .45f; if (i->second < .08f) i = n.erase(i); else ++i; } }
    void add(int mode, const Recipe& r) { auto& n = seen(mode).n; parts(r, [&](u64 k, float w) { if (w > 0) n[k] += 1; }); }
    float tired(int mode, const Recipe& r) { auto& n = seen(mode).n; float s = 0; parts(r, [&](u64 k, float w) { auto i = n.find(k); if (i != n.end()) s += w * i->second; }); return s; }
    Recipe roll(const RollOpts& o, Rng& g) {   // the kind of the first throw stays, so the mix of kinds on a wall is what it always was
        Recipe best = rollRecipe(o, g); bool lk[R_N + 1] = {}; lk[R_KIND] = true; float b = tired(o.mode, best); const Recipe first = best;
        for (int i = 1; i < tries && b > 0; i++) { const Recipe q = rollRecipe(o, g, &first, lk); const float s = tired(o.mode, q); if (s < b) { b = s; best = q; } } add(o.mode, best); return best;
    }
};
