// shout.h - everything the game has to say in the middle of a run comes through here, one thing at a time, in one spot over the crosshair.
// Whatever turns up while something is being said waits its turn; the more there is waiting, the quicker they slam past, like the frames
// of a punch. A warning doesn't wait. Anything that has waited too long to matter is dropped. main.cpp draws it (drawShout).
#pragma once

enum { SH_SCORE, SH_TIP, SH_CALL, SH_HIT, SH_BIG, SH_WARN };   // what for: points, something to know, something that happened, that hurt (or paid), a banner, get out of the way. The later goes first
struct Shout { char s[64], sub[72]; int kind; long long pts; int n; float age, wait; vec3 col; u32 id; };
static std::vector<Shout> SHOUTS; static Shout g_sh = {}; static bool g_shOn = false; static u32 g_shId = 0; static int g_shSaid = 0, g_shLate = 0;   // (the last two for the test: how many were said, how many came too late)
static void resetShouts() { SHOUTS.clear(); g_shOn = false; }

static float shoutMin(const Shout& h) { static const float M[6] = { 0.24f, 0.85f, 0.40f, 0.50f, 0.80f, 0.60f }; return M[h.kind] + (h.kind == SH_SCORE ? 0 : 0.014f * strlen(h.sub)) + (h.kind == SH_TIP ? 0.018f * strlen(h.s) : 0); }   // with others waiting
static float shoutMax(const Shout& h) { static const float M[6] = { 0.95f, 1.30f, 1.10f, 1.20f, 1.50f, 1.00f }; return M[h.kind] + (h.kind == SH_SCORE ? 0 : 0.030f * strlen(h.sub)) + (h.kind == SH_TIP ? 0.030f * strlen(h.s) : 0); }   // with nothing else to say
static float shoutLife(int kind) { static const float M[6] = { 1.8f, 6.0f, 2.5f, 2.5f, 6.0f, 0.8f }; return M[kind]; }

static void shout(int kind, const char* s, vec3 col, const char* sub = "", long long pts = 0) {
    if (g_attract || !s[0]) return;
    auto more = [&](Shout& h) { h.pts += pts; h.n++; if (sub[0]) snprintf(h.sub, sizeof h.sub, "%s", sub); };   // the same again: one line that counts, not two lines
    if (g_shOn && !strcmp(g_sh.s, s)) { more(g_sh); if (g_sh.age > 0.3f) g_sh.age = 0; return; }
    for (auto& h : SHOUTS) if (!strcmp(h.s, s)) { more(h); h.wait = 0; return; }
    Shout h = {}; snprintf(h.s, sizeof h.s, "%s", s); snprintf(h.sub, sizeof h.sub, "%s", sub); h.kind = kind; h.col = col; h.pts = pts; h.n = 1; h.id = ++g_shId;
    size_t at = 0; while (at < SHOUTS.size() && SHOUTS[at].kind >= kind) at++; SHOUTS.insert(SHOUTS.begin() + at, h); if (SHOUTS.size() > 10) { SHOUTS.pop_back(); g_shLate++; }
}
static void shoutStep(float dt) {
    if (g_shOn) g_sh.age += dt;
    for (size_t i = 0; i < SHOUTS.size();) { SHOUTS[i].wait += dt; if (SHOUTS[i].wait > shoutLife(SHOUTS[i].kind)) { SHOUTS.erase(SHOUTS.begin() + i); g_shLate++; } else i++; }
    if (g_shOn) { const bool cut = !SHOUTS.empty() && SHOUTS[0].kind == SH_WARN && (g_sh.kind != SH_WARN || g_sh.age > 0.35f); if (cut || g_sh.age > shoutMax(g_sh) || (!SHOUTS.empty() && g_sh.age > shoutMin(g_sh))) g_shOn = false; }
    if (!g_shOn && !SHOUTS.empty()) { g_sh = SHOUTS[0]; g_sh.age = 0; SHOUTS.erase(SHOUTS.begin()); g_shOn = true; g_shSaid++; }
}
// a card is explaining it already: the tips that were waiting can go
static void shoutHush() { for (size_t i = 0; i < SHOUTS.size();) if (SHOUTS[i].kind == SH_TIP) SHOUTS.erase(SHOUTS.begin() + i); else i++; if (g_shOn && g_sh.kind == SH_TIP) g_shOn = false; }

static int shoutKind(const char* s, int size) {
    static const char* NOW[] = { "JUMP!", "TRAIN!", "GO!", "ICICLE!", "ROCK!", "INCOMING", "LOOK OUT", "TAKING AIM", "COMING UP", "JUMP THE SNOW", "FROST BREATH", "HOOKED!" }; for (const char* w : NOW) if (strstr(s, w)) return SH_WARN;
    return size > 1 ? SH_HIT : strlen(s) > 20 ? SH_TIP : SH_CALL;
}
static void popLog(const char* s, vec3 col, int size = 1) { if (!g_attract) LOG("  %s", s); Popup p; snprintf(p.s, sizeof p.s, "%s", s); p.t = 0; p.col = col; p.size = size; POPS.insert(POPS.begin(), p); if (POPS.size() > 7) POPS.pop_back(); }   // what was said lately (nothing draws it: the tests read it)
static void popup(const char* s, vec3 col, int size = 1) { popLog(s, col, size); shout(shoutKind(s, size), s, col); }
// the big ones, with a line under it if there's something to add
static void banner(const char* s, vec3 col, const char* sub = "") { snprintf(g_banner, sizeof g_banner, "%s", s); g_bannerT = 0; g_bannerCol = col; if (sub[0]) popLog(sub, col); shout(SH_BIG, s, col, sub); }
