// game.h - 55 GALLONS. Nineteen drums, nineteen tables, six tools. Table measures are millimeters from the middle of the table top; the room is in meters.
#pragma once
#include "ui.h"
#include "audio.h"

enum { ST_TITLE, ST_WALK, ST_WORK, ST_YARD, ST_DIG };   /* ST_YARD: on foot in the yard; ST_DIG: in an excavator */ enum { T_VAC, T_SCOOP, T_MAG, T_SCRAPE, T_SIEVE, T_TWEEZ, T_N };
static const char* const TOOLN[T_N] = { "VACUUM", "SCOOP", "MAGNET", "SCRAPER", "SIEVE", "TWEEZERS" };
static const char* const TOOLH[T_N] = { "HOLD ON THE TABLE OR IN THE DRUM TO PICK UP ONE KIND, LET GO TO DROP IT", "HOLD ON THE DRUM OR THE TABLE TO FILL, LET GO TO TIP.  WHEEL: SIZE", "HOLD TO SWITCH ON, LET GO TO DROP", "HOLD AND PUSH", "HOLD TO LIFT, WITH THE RIGHT BUTTON TOO: TIP OVER.  SPACE: SHAKE.  WHEEL: MESH.  5: PUT AWAY", "HOLD ON ONE PIECE TO PICK IT UP, ALSO OUT OF A BIN OR THE DRUM.  LET GO TO SET IT DOWN" };
static const float HX = TW * 500, HZ = TD * 500, FAR_Z = -HZ - BD * 1000, BM = BD * 500, LIFT = 25, H120 = 1 / 120.f; static const vec3 DC = { DX * 1000, 0, DZ * 1000 };
struct Held { int i; vec3 l, from; quat q; float t; };

struct Station {
    static const int G = 24; World w; int id = 0, rem[9] = {}, total = 0, good[9] = {}, bad[9] = {}, out = 0; float level = 1, dent[G][G] = {}; bool done = false, stale = true; std::vector<u8> hide, shade; std::vector<Bat> bats;
    // what lies buried in a bin is no longer a body: it is counted (bankG right, bankB wrong, bankK by kind) and becomes part of a grid of heights
    static const int CX = 87, CZ = 27; float fill[CZ][CX]; int bankG[9] = {}, bankB[9] = {}, bankK[9] = {}, swapped = -1;
    static int cxOf(float x) { return tmax(0, tmin(CX - 1, (int)floorf((x + HX) / 10))); } static int czOf(float z) { return tmax(0, tmin(CZ - 1, (int)floorf((z - FAR_Z) / 10))); }
    void put(int i) { const Body& b = w.b[i]; int q = binOf(b.x); if (q < 0) q = tmax(0, tmin(DRUM[id].kn - 1, (int)((b.x.x + HX) / binW()))); (b.kind - DRUM[id].k0 == q ? bankG : bankB)[q]++; bankK[b.kind - DRUM[id].k0]++; }
    int left() const { int n = 0; for (int k = 0; k < DRUM[id].kn; k++) n += rem[k]; return n; }
    int inBins() const { int n = 0; for (int k = 0; k < DRUM[id].kn; k++) n += good[k] + bad[k]; return n; } int wrong() const { int n = 0; for (int k = 0; k < DRUM[id].kn; k++) n += bad[k]; return n; }
    float purity() const { int n = inBins(); return n ? 100.f * (n - wrong()) / n : 100; }
    float binW() const { return 2 * HX / DRUM[id].kn; } static bool overBin(vec3 p) { return p.z < -HZ + 1; }
    int binOf(vec3 p) const { return !overBin(p) || p.y > 12 ? -1 : tmax(0, tmin(DRUM[id].kn - 1, (int)((p.x + HX) / binW()))); }
    vec3 binClamp(vec3 p, float m) const { int b = tmax(0, tmin(DRUM[id].kn - 1, (int)((p.x + HX) / binW()))); float x0 = -HX + b * binW(), k = tmin(m, binW() / 2 - 3); p.x = clampf(p.x, x0 + k, x0 + binW() - k); p.z = clampf(p.z, FAR_Z + tmin(m, 125.f), -HZ - tmin(m, 125.f)); return p; }
    static float surf(float lev) { return (.02f + lev * (.9f * DH - .02f) - TY) * 1000; }
    void reset(int i, Crew* c) {
        id = i; const Drum& d = DRUM[i]; total = d.portion * SCOOPS; for (int k = 0; k < 9; k++) { rem[k] = k < d.kn ? total / d.kn + (k < total % d.kn) : 0; good[k] = bad[k] = 0; } out = 0; level = 1; done = false; stale = true; w = World(); w.st = STUFF.data(); w.crew = c; hide.clear(); shade.clear(); for (auto& r : fill) for (float& f : r) f = -BH * 1000; memset(bankG, 0, sizeof bankG); memset(bankB, 0, sizeof bankB); memset(bankK, 0, sizeof bankK); swapped = -1; w.hf = &fill[0][0]; w.hnx = CX; w.hnz = CZ; w.hx0 = -HX; w.hz0 = FAR_Z; w.hmin = -BH * 1000 + .5f;
        for (int z = 0; z < G; z++) for (int x = 0; x < G; x++) dent[z][x] = (noise3(V(x * .22f + i * 9, z * .22f, 1), 3) - .5f) * 16; auto box = [&](float x, float y, float z, float a, float b, float e) { Box q = { V(x, y, z), V(a, b, e) }; w.env.push_back(q); };
        box(0, -10, 0, HX, 10, HZ); for (int s = -1; s <= 1; s += 2) { box(s * (HX + 7), -2, 0, 7, 20, HZ + 7); box(s * (HX + 7), -45, FAR_Z + BM, 7, 75, BM + 5); } box(0, -2, HZ + 7, HX + 14, 20, 7); box(0, -BH * 1000 - 20, FAR_Z + BM, HX, 20, BM); box(0, -45, FAR_Z - 15, HX + 14, 75, 15); box(0, -68, -HZ + 3, HX, 50, 3); for (int b = 1; b < d.kn; b++) box(-HX + b * binW(), -56, FAR_Z + BM, 1.5f, 54, BM);
        w.kin[0].on = w.kin[1].on = false;
    }
    float dentAt(float x, float z) const { float u = clampf((x - DC.x) / 600 + .5f, 0, .999f) * (G - 1), v = clampf((z - DC.z) / 600 + .5f, 0, .999f) * (G - 1); int a = (int)u, b = (int)v; u -= a; v -= b; return lerpf(lerpf(dent[b][a], dent[b][a + 1], u), lerpf(dent[b + 1][a], dent[b + 1][a + 1], u), v); }
    void dig(vec3 p, float r, float d) { for (int z = 0; z < G; z++) for (int x = 0; x < G; x++) { float X = (x / (G - 1.f) - .5f) * 600 + DC.x - p.x, Z = (z / (G - 1.f) - .5f) * 600 + DC.z - p.z; dent[z][x] -= d * expf(-(X * X + Z * Z) / (r * r)); } float n[G][G], m = 0; for (int z = 0; z < G; z++) for (int x = 0; x < G; x++) { auto at = [&](int a, int b) { return dent[tmax(0, tmin(G - 1, b))][tmax(0, tmin(G - 1, a))]; }; n[z][x] = dent[z][x] * .6f + .1f * (at(x - 1, z) + at(x + 1, z) + at(x, z - 1) + at(x, z + 1)); m += n[z][x] / (G * G); } for (int z = 0; z < G; z++) for (int x = 0; x < G; x++) dent[z][x] = n[z][x] - m; }
    float deepest() const { float m = 0; for (auto& r : dent) for (float f : r) m = tmin(m, f); return m; }
    // what lies where; what is buried so deep in a bin that nobody can see it
    void count(bool freeze = false) {
        memcpy(good, bankG, sizeof good); memcpy(bad, bankB, sizeof bad); out = 0; const int kn = DRUM[id].kn, k0 = DRUM[id].k0; const size_t n = w.b.size(); hide.assign(n, 0); shade.assign(n, 255); static float top[CZ][CX]; memcpy(top, fill, sizeof top); std::vector<int> ix; const float FLOOR = -BH * 1000;
        auto cx = [&](float x) { return cxOf(x); }; auto cz = [&](float z) { return czOf(z); };
        for (size_t i = 0; i < n; i++) { const Body& b = w.b[i]; int q = b.st == 2 ? -1 : binOf(b.x); if (q < 0) { out++; continue; } (b.kind - k0 == q ? good : bad)[q]++; float R = STUFF[b.kind].sh.R; int r = tmin(2, (int)(R / 10 + .5f)); for (int z = tmax(0, cz(b.x.z) - r); z <= tmin(CZ - 1, cz(b.x.z) + r); z++) for (int x = tmax(0, cx(b.x.x) - r); x <= tmin(CX - 1, cx(b.x.x) + r); x++) top[z][x] = tmax(top[z][x], b.x.y); }
        for (size_t i = 0; i < n; i++) { const Body& b = w.b[i]; if (b.st == 2 || binOf(b.x) < 0) continue; float R = STUFF[b.kind].sh.R, lo = 1e9f; int X = cx(b.x.x), Z = cz(b.x.z); for (int z = tmax(0, Z - 1); z <= tmin(CZ - 1, Z + 1); z++) for (int x = tmax(0, X - 1); x <= tmin(CX - 1, X + 1); x++) lo = tmin(lo, top[z][x]); hide[i] = b.st == 1 && b.x.y < lo - 2.6f * R - 3; shade[i] = (u8)(255 * clampf(1.08f - (top[Z][X] - b.x.y) / (R * 5), .3f, 1) * clampf(1 + (b.x.y - 10) / 420, .5f, 1)); if (freeze && b.st == 1 && b.x.y < lo - 1.3f * R - 3) ix.push_back((int)i); }
        if (!freeze) return; bool any = !ix.empty();
        auto bury = [&](int i) { const Body& b = w.b[i]; const Shape& s = STUFF[b.kind].sh; const M34 R = qmat(b.q); const float up = mdir(R, supp(s, tdir(R, V(0, 1, 0)))).y + s.r; const int X = cx(b.x.x), Z = cz(b.x.z), r = (int)(s.R / 10 + .5f); put(i); for (int z = tmax(0, Z - r); z <= tmin(CZ - 1, Z + r); z++) for (int x = tmax(0, X - r); x <= tmin(CX - 1, X + r); x++) { const float dx = -HX + (x + .5f) * 10 - b.x.x, dz = FAR_Z + (z + .5f) * 10 - b.x.z; if (x == X && z == Z) fill[z][x] = tmax(fill[z][x], b.x.y + up); else if (dx * dx + dz * dz < s.R * s.R) fill[z][x] = tmax(fill[z][x], b.x.y); } };
        for (int i : ix) bury(i);
        // whatever now has its middle inside the buried pile is buried with it, awake or not: left in there it would be squeezed out at the top and keep the whole pile creeping
        if (any) { std::vector<u8> gone(n, 0); for (int i : ix) gone[i] = 1; for (int pass = 0, more = 1; more && pass < 8; pass++) { more = 0; for (size_t i = 0; i < n; i++) { if (gone[i]) continue; const Body& b = w.b[i]; if (b.st == 2 || binOf(b.x) < 0 || b.x.y > fill[cz(b.x.z)][cx(b.x.x)] - 1) continue; bury((int)i); gone[i] = 1; ix.push_back((int)i); more = 1; } } }
        if (any) drop(ix);
        // a bin that is full to the brim is swapped for an empty one; what was in it stays counted
        for (int q = 0; q < kn; q++) { float sum = 0; int c = 0, high = 0; const int x0 = (int)ceilf(q * binW() / 10 - .5f), x1 = tmin(CX, (int)ceilf((q + 1) * binW() / 10 - .5f)); for (int z = 0; z < CZ - 1; z++) for (int x = x0; x < x1; x++) { sum += top[z][x]; c++; high += top[z][x] > -6; } if (!c || (sum / c < FLOOR * .27f && high * 3 < c)) continue;
            ix.clear(); for (int i = 0; i < (int)w.b.size(); i++) if (w.b[i].st < 2 && binOf(w.b[i].x) == q) { put(i); ix.push_back(i); } drop(ix); for (int z = 0; z < CZ; z++) for (int x = x0; x < x1; x++) fill[z][x] = FLOOR; swapped = q; any = true; }
        if (any) { stale = true; count(false); }
    }
    float topAt(float x, float z, float r, float base = 0) const { float t = base; for (const Body& b : w.b) if (b.st < 2) { float R = STUFF[b.kind].sh.R, dx = b.x.x - x, dz = b.x.z - z, q = r + R * .6f; if (dx * dx + dz * dz < q * q) t = tmax(t, b.x.y + R * .5f); } return t; }
    void drop(std::vector<int> ix) { w.take(ix); hide.clear(); shade.clear(); }
};
#include "yard.h"

struct Game {
    Renderer* r = 0; Audio* a = 0; Crew crew; Station s[DRUMS]; std::vector<Pile> pile; FrameIn fi; UI ui; Input in, uin; Rng rn; char savePath[MAX_PATH] = ""; bool quit = false, paused = false, isFull = false, wantFull = false, sure = false; int st = ST_TITLE, cur = 0; float time = 0, W = 1280, S = 1, vol = .8f, sens = 1; int drag = 0;
    vec3 ps = { .2f, 0, .1f }; float yaw = 0, pitch = -.16f, walk = 0, blend = 0, zoom = 0, px = 640, py = 400; int near_ = -1; vec3 eye, fwd, rgt, upv; float fov = .9f, asp = 16 / 9.f; vec3 pan = { 0, 0, 0 };
    bool dry = false;   // a test without pictures
    bool shot = false; vec3 shotE = { 0,0,0 }, shotA = { 0,0,0 }; float shotF = .7f;
    // the hand
    int tool = T_SCOOP, size = 1, mode = 0; float mt = 0, acc = 0, blow = 0, tipA = 0, take = 0, cnt = 0; vec3 P = { 0,0,0 }, tp = { 0,150,0 }, tv = { 0,0,0 }, lock = { 0,0,0 }; quat tq = { 0,0,0,1 }; bool onDrum = false, onCard = false; std::vector<Held> held; int heldKind = -1; float heldVol = 0;
    bool svOn = false, svUp = false; int svM = 0; vec3 svX = { 60, LIFT, 0 }, svOff = { 0,0,0 }; float svA = 0, shake = 0, syaw = 0; float msgT = 0, doneT = 0; std::string msg; float stepMs = 0; bool scoopBack = false; int bigCard = -1;

    bool capture() const { return st != ST_TITLE && !paused; } Station& c() { return s[cur]; }
    vec3 worldP(int i, vec3 p) const { return stationAt(i) + V(p.x * .001f, TY + p.y * .001f, p.z * .001f); }
    void snd(int id, float g, float rate = 1) { if (a) a->play(id, g, rate); } void say(const std::string& m, float t = 2.2f) { msg = m; msgT = t; }

    void init(Renderer* R, Audio* A) {
        r = R; a = A; makeKinds(); pile = loadPiles(); if (pile.size() != PILES) fatal("The pile data is missing from the exe"); crew.start(tmax(2, tmin(6, (int)std::thread::hardware_concurrency() / 2))); rn.s = 20260; for (int i = 0; i < DRUMS; i++) s[i].reset(i, &crew); for (int j = 0; j < SETS; j++) ys[j].reset(j, &crew); load(); for (Station& q : s) q.count(); for (Site& q : ys) q.count(false);
    }
#include "dig.h"
    // ---- saving
    struct Pk { float x[3]; i16 q[4]; u8 kind, seed; u8 pad[2]; };
    void save() { if (!savePath[0]) return; std::string tmpn = std::string(savePath) + ".new"; FILE* f = fopen(tmpn.c_str(), "wb"); if (!f) return; putHeld(); u32 m = 0x33455241; fwrite(&m, 4, 1, f); fwrite(&vol, 4, 1, f); fwrite(&sens, 4, 1, f); for (Station& q : s) { u32 n = (u32)q.w.b.size(), d = q.done; fwrite(q.rem, 4, 9, f); fwrite(q.bankG, 4, 9, f); fwrite(q.bankB, 4, 9, f); fwrite(q.bankK, 4, 9, f); fwrite(q.fill, 4, Station::CX * Station::CZ, f); fwrite(&d, 4, 1, f); fwrite(&n, 4, 1, f); for (const Body& b : q.w.b) { Pk k = {}; k.x[0] = b.x.x; k.x[1] = b.x.y; k.x[2] = b.x.z; enq(b.q, k.q); k.kind = b.kind; k.seed = b.seed; fwrite(&k, sizeof k, 1, f); } } saveYard(f); bool ok = !ferror(f); ok = fclose(f) == 0 && ok; if (ok) MoveFileExA(tmpn.c_str(), savePath, MOVEFILE_REPLACE_EXISTING); }
    bool load() {
        if (!savePath[0]) return false; FILE* f = fopen(savePath, "rb"); if (!f) return false; u32 m = 0; bool ok = fread(&m, 4, 1, f) == 1 && m == 0x33455241 && fread(&vol, 4, 1, f) == 1 && fread(&sens, 4, 1, f) == 1; vol = clampf(vol, 0, 1); sens = clampf(sens, .2f, 3);
        for (int i = 0; i < DRUMS && ok; i++) { Station& q = s[i]; int rem[9], bk[27]; static float fl[Station::CX * Station::CZ]; u32 d = 0, n = 0; ok = fread(rem, 4, 9, f) == 9 && fread(bk, 4, 27, f) == 27 && fread(fl, 4, Station::CX * Station::CZ, f) == (size_t)(Station::CX * Station::CZ) && fread(&d, 4, 1, f) == 1 && fread(&n, 4, 1, f) == 1 && n <= (u32)q.total; long long sum = (long long)n, in = 0; for (int k = 0; k < 9 && ok; k++) { ok = rem[k] >= 0 && (k < DRUM[i].kn || !rem[k]) && bk[k] >= 0 && bk[9 + k] >= 0 && bk[18 + k] >= 0 && bk[18 + k] <= q.total; sum += rem[k] + bk[18 + k]; in += (long long)bk[k] + bk[9 + k] - bk[18 + k]; } ok = ok && sum == q.total && in == 0; for (float& h : fl) h = std::isfinite(h) ? clampf(h, -BH * 1000, 20) : -BH * 1000; if (ok) { memcpy(q.bankG, bk, 36); memcpy(q.bankB, bk + 9, 36); memcpy(q.bankK, bk + 18, 36); memcpy(q.fill, fl, sizeof fl); } if (!ok) break; std::vector<Body> v; for (u32 k = 0; k < n && ok; k++) { Pk p; ok = fread(&p, sizeof p, 1, f) == 1 && p.kind >= DRUM[i].k0 && p.kind < DRUM[i].k0 + DRUM[i].kn && std::isfinite(p.x[0] + p.x[1] + p.x[2]); if (!ok) break; Body b = {}; b.x = V(p.x[0], p.x[1], p.x[2]); b.q = qnorm(unq(p.q)); b.kind = p.kind; b.seed = p.seed; b.st = binOfKeep(q, b.x) ? 1 : 0; v.push_back(b); } if (ok) { memcpy(q.rem, rem, sizeof rem); q.w.b = v; q.done = d != 0; q.level = q.left() / (float)q.total; } }
        if (ok) loadYard(f); fclose(f); if (!ok) LOG("save: not readable, starting fresh from the broken drum on"); return ok;
    }
    static bool binOfKeep(Station& q, vec3 x) { return q.binOf(x) >= 0; }

    // ---- pieces in the hand
    void putHeld() { for (Held& h : held) { Body& b = c().w.b[h.i]; if (b.st == 2) { b.st = 0; b.still = 0; b.v = V(0, -50, 0); b.w = V(0, 0, 0); if (b.x.x < -HX) b.x = V(rn.f(-150, 150), 60 + rn.f(0, 60), rn.f(-100, 100)); } } held.clear(); heldVol = 0; heldKind = -1; mode = 0; }
    void toDrum(std::vector<int>& ix) { Station& q = c(); for (int i : ix) q.rem[q.w.b[i].kind - DRUM[cur].k0]++; q.drop(ix); q.done = false; held.clear(); heldVol = 0; heldKind = -1; snd(S_SCOOP, .25f, 1.2f); }
    float scl() const { return size == 0 ? .8f : size == 1 ? 1 : size == 2 ? 1.3f : 1.65f; } int portion() const { int p = DRUM[cur].portion; return size == 0 ? p / 2 : size == 1 ? p : size == 2 ? p * 2 : p * 4; }
    static float bowl(float z, float sc) { float R = 45 * sc; return R - sqrtf(tmax(0.f, R * R - z * z)); }
    void fillScoop() {   // cut a heap out of the settled pile and lay it into the bowl
        Station& q = c(); const Pile& pl = pile[cur]; const float sc = scl(), A = tmin(56 * sc, pl.tile * .5f), B = tmin(37 * sc, pl.tile * .5f); int n = tmin(portion(), q.left()); if (n <= 0) { say("THIS DRUM IS EMPTY"); return; } float cx = rn.f(0, pl.tile), cz = rn.f(0, pl.tile); struct Cand { float k; vec3 p; quat q; int kind; }; std::vector<Cand> v;
        for (int L = 0; L < 8 && (int)v.size() < n * 2; L++) for (const PileP& p : pl.p) { float x = p.x - cx, z = p.z - cz; x -= pl.tile * roundf(x / pl.tile); z -= pl.tile * roundf(z / pl.tile); float m = x * x / (A * A) + z * z / (B * B); if (m > 1) continue; Cand k; k.p = V(x, p.y + pl.top * (L + 1), z); k.k = k.p.y + m * 24 * sc; k.q = unq(p.q); k.kind = p.kind; v.push_back(k); }
        std::sort(v.begin(), v.end(), [](const Cand& x, const Cand& y) { return x.k < y.k; }); n = tmin(n, (int)v.size()); float low = 1e9f; for (int i = 0; i < n; i++) low = tmin(low, v[i].p.y - STUFF[v[i].kind].sh.r * .8f); const Drum& D = DRUM[cur];
        for (int i = 0; i < n; i++) { int k = v[i].kind - D.k0; { int same = 0, pick[9]; for (int j = 0; j < D.kn; j++) if (KINDS[D.k0 + j].mesh == KINDS[v[i].kind].mesh && q.rem[j] > 0) pick[same++] = j; if (same) { int tot = 0; for (int j = 0; j < same; j++) tot += q.rem[pick[j]]; int w = rn.i(tot); for (int j = 0; j < same; j++) { w -= q.rem[pick[j]]; if (w < 0) { k = pick[j]; break; } } } else { int b = 0; for (int j = 0; j < D.kn; j++) if (q.rem[j] > q.rem[b]) b = j; k = b; } } if (q.rem[k] <= 0) break; q.rem[k]--; Held h; h.l = v[i].p; h.l.y += bowl(h.l.z, sc) + 1.5f - low; h.q = v[i].q; h.t = 1; h.from = h.l; h.i = q.w.add(D.k0 + k, h.l, h.q); q.w.b[h.i].seed = (u8)rn.i(256); q.w.b[h.i].st = 2; held.push_back(h); }
        q.hide.clear(); q.shade.clear(); q.done = false; snd(S_SCOOP, .7f, rn.f(.9f, 1.1f) / sqrtf(sc));
    }
    void gatherScoop(vec3 p) {   // from the table
        Station& q = c(); const float sc = scl(); struct Near { float d; int i; }; std::vector<Near> v; for (int i = 0; i < (int)q.w.b.size(); i++) { const Body& b = q.w.b[i]; if (b.st > 1) continue; float dx = b.x.x - p.x, dz = b.x.z - p.z, d = dx * dx + dz * dz; if (d < sq(62 * sc)) { Near e = { d - b.x.y * 30, i }; v.push_back(e); } } if (v.empty()) { snd(S_CLICK, .2f); return; }
        std::sort(v.begin(), v.end(), [](const Near& x, const Near& y) { return x.d < y.d; }); int n = tmin((int)v.size(), portion()); float lo = 1e9f; for (int i = 0; i < n; i++) lo = tmin(lo, q.w.b[v[i].i].x.y - STUFF[q.w.b[v[i].i].kind].sh.R * .6f); quat iq = qconj(qaxis(V(0, 1, 0), -.6f)); for (int i = 0; i < n; i++) { Body& b = q.w.b[v[i].i]; Held h; h.i = v[i].i; vec3 l = qrot(iq, b.x - V(p.x, 0, p.z)); l.x = clampf(l.x * .88f, -56 * sc, 56 * sc); l.z = clampf(l.z * .58f, -36 * sc, 36 * sc); l.y = b.x.y - lo + bowl(l.z, sc) + 2; h.l = l; h.q = iq * b.q; h.from = b.x; h.t = 0; b.st = 2; held.push_back(h); } q.w.rouse(V(p.x, 0, p.z), 90 * sc + 30); snd(S_SCOOP, .5f, 1.1f);
    }
    static float sq(float x) { return x * x; }
    vec3 chamber(int i, float R, float& y) const { float g = i * 2.39996f, q = tmax(0.f, 22.5f - R) * sqrtf(fmodf(i * .618034f + .5f, 1.f)); return V(q * cosf(g), y, q * sinf(g)); }

    // the kind that shows in the drum right under the nozzle (the same layout the drum is drawn with)
    int under() {
        Station& q = c(); const Pile& pl = pile[cur]; const Drum& D = DRUM[cur]; const float kx = P.x - DC.x, kz = P.z - DC.z; int best = -1; float bd = 1e9f;
        for (size_t n = 0; n < pl.p.size(); n++) { const PileP& p = pl.p[n]; if (!p.vis) continue; float dx = p.x - .5f * pl.tile - kx, dz = p.z - .5f * pl.tile - kz; const float tx = -roundf(dx / pl.tile), tz = -roundf(dz / pl.tile); dx += tx * pl.tile; dz += tz * pl.tile; const float d = dx * dx + dz * dz; if (d >= bd) continue; u32 h = hash3((int)tx, (int)tz, (int)n, 77 + cur); int same = 0, pick[9]; for (int j = 0; j < D.kn; j++) if (KINDS[D.k0 + j].mesh == KINDS[p.kind].mesh && q.rem[j] > 0) pick[same++] = j; if (!same) continue; bd = d; best = D.k0 + pick[h % same]; }
        if (best < 0) for (int j = 0; j < D.kn; j++) if (q.rem[j] > 0) best = D.k0 + j;
        return best;
    }
    // the vacuum held into the drum: one kind, straight out of the pile
    void drumVac(float dt, size_t most = 600) {
        Station& q = c(); const Drum& D = DRUM[cur]; if (q.left() <= 0) { if (held.empty()) say("THIS DRUM IS EMPTY"); return; } take += dt * 170; int n = tmin(6, (int)take), got = 0; take -= (int)take;
        for (int k = 0; k < n; k++) {
            if (heldVol > 45000 || held.size() >= most) { if (fmodf(time, .5f) < dt) snd(S_CLICK, .3f, .7f); break; } const int kd = heldKind >= 0 ? heldKind : under(); if (kd < D.k0 || kd >= D.k0 + D.kn || q.rem[kd - D.k0] <= 0) break; const float R = STUFF[kd].sh.R; if (R > 23 && !held.empty()) break;
            heldKind = kd; q.rem[kd - D.k0]--; Held h; h.from = tp + V(rn.f(-7, 7), -tmin(R, 12.f), rn.f(-7, 7)); h.q = R > 23 ? qaxis(V(0, 1, 0), PI / 2) * qaxis(V(1, 0, 0), rn.f(-.15f, .15f)) : qaxis(V(0, 1, 0), rn.f(0, 2 * PI)) * qaxis(V(1, 0, 0), rn.f(0, 2 * PI)); h.t = 0; float y = R > 23 ? -STUFF[kd].sh.r : 64 + R + heldVol / (PI * 23 * 23 * .55f); h.l = R > 23 ? V(0, y, 0) : chamber((int)held.size(), R, y); h.l.y = tmin(h.l.y, 138 - R);
            h.i = q.w.add(kd, h.from, h.q); q.w.b[h.i].seed = (u8)rn.i(256); q.w.b[h.i].st = 2; held.push_back(h); heldVol += STUFF[kd].sh.vol; got++; if (k < 2) snd(KINDS[kd].s.snd, .10f, rn.f(1.1f, 1.4f));
        } if (got) { q.dig(P, 45, 15.f * got / D.portion); q.hide.clear(); q.shade.clear(); q.done = false; }
    }
    // the tweezers: the one piece right under the tips, wherever it lies
    void pickOne() {
        Station& q = c(); int best = -1; float bd = 1e9f; for (int i = 0; i < (int)q.w.b.size(); i++) { const Body& b = q.w.b[i]; if (b.st > 1) continue; float R = STUFF[b.kind].sh.R, dx = b.x.x - tp.x, dz = b.x.z - tp.z, d = dx * dx + dz * dz; if (d > sq(5 + R * .8f) || b.x.y < tp.y - 12 - R * 2 || b.x.y > tp.y + 40) continue; d += sq(b.x.y - tp.y) * .6f; if (d < bd) { bd = d; best = i; } }
        if (best < 0) return; Body& b = q.w.b[best]; const float R = STUFF[b.kind].sh.R; heldKind = b.kind; Held h; h.i = best; h.from = b.x; h.q = b.q; h.t = 0; h.l = V(0, -tmin(R * .3f, 4.f), 0); b.st = 2; held.push_back(h); heldVol = STUFF[b.kind].sh.vol; q.w.rouse(tp, 24 + R); snd(S_CLICK, .2f, 1.7f);
    }
    float twA = .07f;   // how far the tweezers stand open
    bool vacBin() const { return P.z < -HZ - 14; }   // pieces right at the edge still belong to the table
    void pickVac(float dt) {
        Station& q = c(); bool bin = vacBin(); if (onDrum) { drumVac(dt); return; } if (bin && !held.empty()) return; take += dt * 170; int n = tmin(6, (int)take); take -= (int)take; float tipR = 10; bool any = false;
        for (int k = 0; k < n; k++) {
            if (heldVol > 45000 || held.size() >= 600) { if (fmodf(time, .5f) < dt) snd(S_CLICK, .3f, .7f); break; } int best = -1; float bd = 1e9f; for (int i = 0; i < (int)q.w.b.size(); i++) { const Body& b = q.w.b[i]; if (b.st > 1 || (heldKind >= 0 && b.kind != heldKind)) continue; float R = STUFF[b.kind].sh.R, dx = b.x.x - tp.x, dz = b.x.z - tp.z, d = dx * dx + dz * dz; if (d > sq(tipR + R * .8f) || b.x.y < tp.y - 12 - R * 2 || b.x.y > tp.y + 40) continue; d += sq(b.x.y - tp.y) * .6f; if (d < bd) { bd = d; best = i; } }
            if (best < 0) break; Body& b = q.w.b[best]; if (heldKind >= 0 && !held.empty() && STUFF[b.kind].sh.R > 23) break; heldKind = b.kind; Held h; h.i = best; h.from = b.x; h.q = b.q; h.t = 0; if (STUFF[b.kind].sh.R > 23) h.q = qaxis(V(0, 1, 0), PI / 2) * qaxis(V(1, 0, 0), rn.f(-.15f, .15f));   /* long things hang level and point into the bin */ float R = STUFF[b.kind].sh.R, y = R > 23 ? -STUFF[b.kind].sh.r : 64 + R + heldVol / (PI * 23 * 23 * .55f); h.l = R > 23 ? V(0, y, 0) : chamber((int)held.size(), R, y); h.l.y = tmin(h.l.y, 138 - R); b.st = 2; held.push_back(h); heldVol += STUFF[b.kind].sh.vol; any = true; if (k < 2) snd(KINDS[b.kind].s.snd, .10f, rn.f(1.1f, 1.4f));
        } if (any) q.w.rouse(V(tp.x, tp.y, tp.z), 34);
    }
    void let(Held& h, vec3 x, vec3 v) { Body& b = c().w.b[h.i]; b.x = x; b.v = v; b.w = V(rn.f(-6, 6), rn.f(-6, 6), rn.f(-6, 6)); b.st = 0; b.still = 0; }

    void sieveKin() { Kin& k = c().w.kin[0]; k.on = svOn; if (!svOn) return; k.box.clear(); for (int q = -1; q <= 1; q += 2) { Box A = { V(0, 20.5f, q * 103.f), V(106, 24.5f, 3) }, B = { V(q * 103.f, 20.5f, 0), V(3, 24.5f, 106) }; k.box.push_back(A); k.box.push_back(B); } k.open = MESH[svM]; k.wire = WIRE[svM]; k.half = SVH; k.reach = 160; k.mu = .3f; }
    bool inSieve(vec3 p, float m = 0) const { return svOn && !svUp && fabsf(p.x - svX.x) < SVH + m && fabsf(p.z - svX.z) < SVH + m; }
    bool sieveFull() { for (const Body& b : c().w.b) if (b.st < 2 && fabsf(b.x.x - svX.x) < SVH && fabsf(b.x.z - svX.z) < SVH && b.x.y > svX.y) return true; return false; }

    // one 120th of a second of whatever pushes things around
    void moveTools(float h) {
        World& w = c().w; Kin& sv = w.kin[0]; if (svOn) {
            vec3 to = svX; if (svUp) { to = V(P.x + svOff.x, 78 + sinf(tmin(1.f, fabsf(svA)) * PI * .5f) * 40, P.z + svOff.z); to.x = clampf(to.x, -HX + 60, HX - 60); to.z = clampf(to.z, FAR_Z + 95, HZ - 90); } else { to.x = clampf(to.x, -HX + 108, HX - 108); to.z = clampf(to.z, -HZ + 108, HZ - 108); to.y = LIFT; }
            vec3 d = to - svX; float l = len(d), m = tmin(l * 11 * h, (svUp ? 900.f : 420.f) * h); vec3 x = l > 1e-3f ? svX + d * (m / l) : to; float aw = svUp && in.rd ? -2.6f : 0, na = approach(svA, aw, 3.4f * h); bool sh = in.key[VK_SPACE] && tool == T_SIEVE && !paused; shake = approach(shake, sh ? 1.f : 0.f, h * 8); vec3 o = V(sinf(time2 * 57) * 4, sinf(time2 * 71) * 1.4f, cosf(time2 * 49) * 2) * shake, nx = x + o; if (svUp) o.y = 0; time2 += h; sv.v = (nx - sv.x) * (1 / h); float vl = len(sv.v); if (vl > 1500) sv.v = V(0, 0, 0); sv.xn = nx; sv.w = V((na - svA) / h, 0, 0); sv.qn = qaxis(V(1, 0, 0), na); svX = x; svA = na;
        }
        Kin& k = w.kin[1]; bool on = (tool == T_SCRAPE || tool == T_MAG) && mode == 1; vec3 to = toolTarget(); float mx = 1100 * h; vec3 d = (to - tp) * (1 - expf(-26 * h)); float l = len(d); if (l > mx && on) d = d * (mx / l); vec3 nx = tp + d; tv = d * (1 / h);
        if (tool == T_SCRAPE && mode == 1) { vec3 m = V(tv.x, 0, tv.z); float sp = len(m), wr = 0; if (sp > 70) { float a = atan2f(m.x, m.z), e = wrapAngle(a - syaw); if (e > PI / 2) e -= PI; if (e < -PI / 2) e += PI; float t = clampf(e * (1 - expf(-9 * h)), -3.5f * h, 3.5f * h); syaw = wrapAngle(syaw + t); wr = t / h; } k.w = V(0, wr, 0); k.qn = qaxis(V(0, 1, 0), syaw); } else if (tool == T_SCRAPE) k.w = V(0, 0, 0);
        if (on && !k.on) { k.box.clear(); if (tool == T_SCRAPE) { Box b = { V(0, 22, 0), V(85, 21.6f, 2.5f) }; k.box.push_back(b); k.reach = 96; k.mu = .12f; } else { Box b = { V(0, 16, 0), V(20, 15.5f, 20) }; k.box.push_back(b); k.reach = 40; k.mu = .5f; k.qn = qI(); k.w = V(0, 0, 0); } k.open = 0; k.x = tp; k.q = k.qn; }
        k.on = on; tp = nx; k.xn = tp; k.v = tv; w.magOn = on && tool == T_MAG; w.magX = tp; w.magV = tv; w.magR = 22;
        if (w.magOn) for (Body& b : w.b) if (b.st == 1 && STUFF[b.kind].mag) { vec3 e = b.x - tp; if (dot(e, e) < 78 * 78) { b.st = 0; b.still = 0; } }
    }
    float time2 = 0, hovY = 0;
    vec3 toolTarget() {
        const bool bin = Station::overBin(P); const float over = inSieve(P, 20) ? 78.f : 0; vec3 q = P;
        switch (tool) {
        case T_VAC: if (mode == 2) { q = lock; return q; } if (onDrum) { const float y = Station::surf(c().level) + c().dentAt(P.x, P.z); return V(P.x, in.ld && !onCard ? y + 5 : tmax(60.f, y + 50), P.z); } q.y = (in.ld && !onCard ? 2.f : 16.f) + hovY; if (vacBin()) { if (!held.empty()) q.y = 16; return c().binClamp(q, 14); } q.z = tmax(q.z, -HZ + 1); return q;
        case T_TWEEZ: { const bool dn = in.ld && !onCard; if (onDrum) { const float y = Station::surf(c().level) + c().dentAt(P.x, P.z); return V(P.x, held.empty() && dn ? y + 3 : tmax(60.f, y + 45), P.z); } const float R = held.empty() ? 0 : STUFF[heldKind].sh.R; q.y = hovY + (held.empty() ? (dn ? 1.5f : 18.f) : 10 + R); if (vacBin()) return c().binClamp(q, held.empty() ? 6 : tmin(R, 40.f) + 4); q.z = tmax(q.z, -HZ + 1); return q; }
        case T_SCOOP: if (mode == 3) return lock; if (onDrum) { float y = Station::surf(c().level) + c().dentAt(P.x, P.z); float d = mode == 1 ? sinf(clampf(mt / .5f, 0, 1) * PI) : 0; return V(P.x, y + lerpf(held.empty() ? 55.f : 90.f, -6, d), P.z); } q.y = tmax(over, 0.f) + (held.empty() ? 30 : 62); if (mode == 1 && held.empty()) q.y = 3; return q;
        case T_MAG: q.y = mode == 1 ? (bin || P.z < -HZ + 30 ? 46.f : 15.f) : 50; if (over > 0) q.y += 28; return q;
        case T_SCRAPE: q.x = clampf(q.x, -HX + 10, HX - 10); q.z = clampf(q.z, -HZ - 14, HZ - 8); q.y = mode == 1 ? .5f : 45; return q;
        } return V(P.x, 150, P.z);
    }
    void pickTool(int t) {
        if (mode || !held.empty()) return; if (t == T_SIEVE && tool == T_SIEVE && svOn) { if (sieveFull()) { say("THE SIEVE STILL HAS SOMETHING IN IT"); return; } svOn = false; c().w.kin[0].on = false; c().w.rouse(svX, 220); snd(S_TIN, .2f, 1.2f); tool = T_SCOOP; return; }
        if (t == T_SIEVE && !svOn) { svOn = true; svUp = false; svX = V(110, LIFT + 60, 0); svA = 0; c().w.kin[0].x = c().w.kin[0].xn = svX; c().w.kin[0].q = qI(); sieveKin(); snd(S_TIN, .3f); } if (t != tool) { snd(S_CLICK, .25f); tool = t; take = 0; c().w.kin[1].on = false; }
    }
    void useTool(float dt) {
        Station& q = c(); bool dn = in.lh && !onCard && !onDrum, up = !in.ld; mt += dt; if (in.hit['1']) pickTool(0); if (in.hit['2']) pickTool(1); if (in.hit['3']) pickTool(2); if (in.hit['4']) pickTool(3); if (in.hit['5']) pickTool(4);
        if (in.wheel != 0 && !mode && held.empty()) { int d = in.wheel > 0 ? 1 : -1; if (tool == T_SCOOP) { int z = size; size = tmax(0, tmin(3, size + d)); if (z != size) snd(S_CLICK, .2f, 1.2f); } if (tool == T_SIEVE && svOn) { int z = tmax(0, tmin(4, svM + d)); if (z != svM) { if (sieveFull()) say("THE SIEVE STILL HAS SOMETHING IN IT"); else { svM = z; sieveKin(); snd(S_TIN, .2f, 1.3f); } } } }
        hovY = 0; if (tool == T_VAC && !onDrum) hovY = vacBin() ? q.topAt(P.x, P.z, 3, -BH * 1000) : q.topAt(P.x, P.z, 3, inSieve(P) ? svX.y : 0);
        if (in.hit['6']) pickTool(T_TWEEZ); if (tool == T_TWEEZ) {
            if (!onDrum) hovY = vacBin() ? q.topAt(P.x, P.z, 3, tmax(-BH * 1000, q.fill[Station::czOf(P.z)][Station::cxOf(P.x)])) : q.topAt(P.x, P.z, 3, inSieve(P) ? svX.y : 0);
            if (mode == 0 && in.lh && !onCard) mode = 1;
            if (mode == 1) { if (held.empty() && in.ld && len(tp - toolTarget()) < 5) { if (onDrum) { take = 1; drumVac(0, 1); if (!held.empty()) { held[0].l = V(0, -2, 0); snd(S_CLICK, .2f, 1.7f); } } else pickOne(); }
                if (up) { if (!held.empty()) { if (onDrum) { std::vector<int> ix; for (Held& h : held) ix.push_back(h.i); toDrum(ix); } else { Held h = held[0]; Body& b = q.w.b[h.i]; let(h, b.x, V(0, -30, 0)); b.w = V(0, 0, 0); held.clear(); heldKind = -1; heldVol = 0; snd(S_CLICK, .15f, 1.4f); } } mode = 0; } }
            float g = .07f; if (!held.empty()) { const float R = STUFF[heldKind].sh.R; g = (R > 23 ? 3.f : clampf(R * .8f, .5f, 9)) / 128; } else if (mode == 1) g = .045f; twA = approach(twA, g, dt * .6f);
        }
        if (tool == T_VAC) {
            if (mode == 0 && in.ld && !onCard && (in.lh || mt > 0)) { if (in.lh) { mode = 1; take = 1; } } if (mode == 1) { vec3 d = tp - toolTarget(); if (len(d) < 14 || !held.empty()) pickVac(dt); if (up) { if (held.empty()) mode = 0; else if (onDrum) { std::vector<int> ix; for (Held& h : held) ix.push_back(h.i); toDrum(ix); mode = 0; } else { mode = 2; mt = 0; blow = 0; lock = Station::overBin(P) ? q.binClamp(P, STUFF[heldKind].sh.R + 8) : V(clampf(P.x, -HX + 30, HX - 30), 0, clampf(P.z, -HZ + 30, HZ - 30)); lock.y = Station::overBin(P) ? 14 : q.topAt(lock.x, lock.z, 12, inSieve(P) ? svX.y : 0) + 14; } } }
            if (mode == 2) { float R = STUFF[heldKind].sh.R; const bool big = R > 23; lock.y = tmax(lock.y, Station::overBin(lock) ? 14.f : q.topAt(lock.x, lock.z, 8) + (big ? 24 : R) + 6); blow += dt * tmin(260.f, 1100 / R); vec3 e = tp - lock; while (blow >= 1 && !held.empty() && len(V(e.x, 0, e.z)) < 12) { blow -= 1; Held h = held.back(); held.pop_back(); float an = rn.f(0, 2 * PI), rr = rn.f(0, 1) * (big ? 3 : 8 + R * .5f); let(h, tp + V(rr * cosf(an), -(big ? 5 : R) - rn.f(0, 3) - blow * 7, rr * sinf(an)), V(rn.f(-30, 30), big ? -200.f : -520.f, rn.f(-30, 30))); if (big) c().w.b[h.i].w = V(0, 0, 0); } blow = tmin(blow, 4.f); if (held.empty()) { mode = 0; heldVol = 0; heldKind = -1; } }
        }
        if (tool == T_SCOOP) {
            if (mode == 0 && held.empty() && in.lh && !onCard) { mode = 1; mt = 0; scoopBack = false; lock = P; } if (mode == 1) { if (held.empty() && mt > .24f && !scoopBack) { scoopBack = true; if (onDrum) { fillScoop(); if (!held.empty()) { q.dig(P, 62 * scl(), 15); } } else if (P.x > -HX - 20) gatherScoop(P); } if (mt > .5f) mode = held.empty() ? (up ? 0 : 1) : 2; }
            if (mode == 2 && up) { if (onDrum) { std::vector<int> ix; for (Held& h : held) ix.push_back(h.i); toDrum(ix); mode = 0; } else { mode = 3; mt = 0; bool bin = Station::overBin(P); vec3 m = bin ? q.binClamp(P, 46 * scl()) : inSieve(P, 30) ? V(svX.x + clampf(P.x - svX.x, -30, 30), 0, svX.z + clampf(P.z - svX.z, -30, 30)) : V(clampf(P.x, -HX + 75 * tmax(1.f, scl() * .85f), HX - 75 * tmax(1.f, scl() * .85f)), 0, clampf(P.z, -HZ + 55 * tmax(1.f, scl() * .85f), HZ - 55 * tmax(1.f, scl() * .85f))); float sc = scl(); vec3 ax = qrot(qaxis(V(0, 1, 0), -.6f), V(1, 0, 0)); lock = m + ax * (38 * sc); lock.y = bin ? 42.f : 30 * sc + 14 + (inSieve(P, 30) ? 72.f : tmin(40.f, q.topAt(m.x, m.z, 25) * .8f)); } }
            if (mode == 3 && tipA < .01f && len(tp - lock) > 22) mt = 0;
            if (mode == 3) { tipA = smooth(.05f, .55f, mt) * 1.32f; for (size_t i = 0; i < held.size();) { Held& h = held[i]; float at = .42f + .62f * (h.l.x / (65 * scl()) + 1) * .5f; if (tipA > at) { quat Q = scoopQ(); vec3 dr = qrot(Q, V(-1, 0, 0)); let(h, tp + qrot(Q, h.l), dr * 130 + V(0, -60, 0)); held[i] = held.back(); held.pop_back(); } else i++; } if (held.empty() && mt > .75f) { mode = 0; } } else tipA = approach(tipA, 0, dt * 5);
        }
        if (tool == T_MAG || tool == T_SCRAPE) { if (mode == 0 && dn) { mode = 1; if (tool == T_MAG) snd(S_CLICK, .4f, .6f); } if (mode == 1 && up) { mode = 0; if (tool == T_MAG) { snd(S_CLICK, .4f, .5f); } } }
        if (tool == T_SIEVE && svOn) { if (!svUp && dn) { vec3 o = svX - P; if (fabsf(o.x) < 125 + (o.x > 0 ? 130 : 0) && fabsf(o.z) < 125) { svUp = true; mode = 1; svOff = V(o.x, 0, o.z); snd(S_TIN, .15f, 1.5f); } } if (svUp && up && svA > -.05f) { svUp = false; mode = 0; snd(S_TIN, .2f, 1.1f); } }
        if (tool == T_SIEVE && !svOn) tool = T_SCOOP;
    }
    quat scoopQ() const { return qaxis(V(0, 1, 0), -.6f) * qaxis(V(0, 0, 1), tipA); }
    quat vacQ() const { return qaxis(V(1, 0, 0), .16f) * qaxis(V(0, 0, 1), -.12f); }
    void carry(float dt) { if (held.empty()) return; World& w = c().w; quat Q = tool == T_SCOOP ? scoopQ() : tool == T_TWEEZ ? qI() : vacQ(); for (Held& h : held) { Body& b = w.b[h.i]; h.t = tmin(1.f, h.t + dt * (tool == T_VAC ? 7 : 6)); vec3 to = tp + qrot(Q, h.l); if (h.t < 1) { if (tool == T_VAC) { vec3 tip = tp + V(0, 2, 0); b.x = h.t < .6f ? mixv(h.from, tip, sq(h.t / .6f)) : mixv(tip, to, (h.t - .6f) / .4f); } else b.x = mixv(h.from, to, smooth(0, 1, h.t)); } else b.x = to; b.q = Q * h.q; b.v = b.w = V(0, 0, 0); } }

    void physics(float dt) {
        World& w = c().w; acc = tmin(acc + dt, (stepMs > 9 ? 2 : 4) * H120);   /* when the PC cannot keep up, time at the table runs slower instead of the picture stuttering */ float hv[SN_N] = {}, hr[SN_N] = {}; int hn[SN_N] = {}; float tb = 0, tn = 0; double t0 = World::now();
        while (acc >= H120) { acc -= H120; moveTools(H120); w.step(H120); for (Kin& k : w.kin) { k.x = k.xn; k.q = k.qn; } for (const Hit& h : w.hits) { int k = KINDS[h.kind].s.snd; float R = STUFF[h.kind].sh.R, g = h.v * powf(R, .8f); if (g > hv[k]) { hv[k] = g; hr[k] = R; } hn[k]++; if (h.with < 0 && h.x.y < 20) { if (h.x.z < -HZ) tn = tmax(tn, g); else tb = tmax(tb, g); } }
            for (Body& b : w.b) if (b.st == 0 && (!std::isfinite(b.x.x + b.x.y + b.x.z) || b.x.y < -400 || fabsf(b.x.x) > HX + 120 || b.x.z > HZ + 90 || b.x.z < FAR_Z - 70)) { b.x = V(rn.f(-150, 150), 60 + rn.f(0, 30), rn.f(-60, 60)); b.v = b.w = V(0, 0, 0); b.q = qI(); } }
        stepMs = lerpf(stepMs, (float)(World::now() - t0), .1f); if (!a) return; static const float BASE[SN_N] = { 2, 4, 9, 6, 12, 15, 3.5f, 4.5f, 8 }; for (int k = 0; k < SN_N; k++) if (hn[k]) { int m = tmin(3, 1 + hn[k] / 12); for (int i = 0; i < m; i++) a->play(k, clampf(hv[k] * .00016f, 0, .42f) * (i ? .6f : 1), powf(BASE[k] / tmax(.5f, hr[k]), .55f) * rn.f(.88f, 1.14f), rn.f(-.35f, .35f)); } if (tb > 300 && rn.f() < .6f) a->play(S_TABLE, clampf(tb * .00006f, 0, .25f), rn.f(.9f, 1.3f)); if (tn > 300 && rn.f() < .6f) a->play(S_TIN, clampf(tn * .00007f, 0, .25f), rn.f(.85f, 1.25f));
    }
    void leave() { if (st != ST_WORK) return; if (mode == 2 || mode == 3 || !held.empty()) putHeld(); mode = 0; svUp = false; svOn = false; c().w.kin[0].on = c().w.kin[1].on = false; c().w.magOn = false; c().w.rouse(svX, 220); st = ST_WALK; vec3 o = stationAt(cur); ps = V(o.x - .25f, 0, o.z + .72f); yaw = 0; pitch = -.45f; c().stale = true; save(); }
    void enter(int i) { if (cur != i) { settle(); } cur = i; st = ST_WORK; c().stale = true; px = W * .5f; py = 420; tp = V(-500, 200, 100); mode = 0; doneT = 0; held.clear(); heldKind = -1; heldVol = 0; svOn = svUp = false; tool = c().w.b.empty() ? (int)T_SCOOP : tool == T_SIEVE ? (int)T_SCOOP : tool; snd(S_CLICK, .3f); }
    void settle() { World& w = c().w; for (int i = 0; i < 240 && w.nAct; i++) w.step(H120); c().count(); c().stale = true; }

    // ---- where the eye is
    void setCam(vec3 e, vec3 f, float fv) { eye = e; fwd = norm(f); rgt = norm(cross(fwd, V(0, 1, 0))); upv = cross(rgt, fwd); fov = fv; }
    vec3 ray(float x, float y) const { float t = tanf(fov / 2); return norm(fwd + rgt * ((x / W * 2 - 1) * t * asp) + upv * ((1 - y / 360) * t)); }
    void workCam(vec3& e, vec3& f, float& fv) { vec3 o = stationAt(cur); vec3 aim = V(-.285f, .845f, -.12f), ey = V(-.27f, 1.66f, .60f); vec3 t = V(P.x * .001f, TY, P.z * .001f); aim = aim + (t - aim) * (.10f + .80f * zoom); ey = ey + (V(t.x, 1.38f, t.z + .36f) - ey) * (zoom * .8f); pan = aim; e = o + ey; f = o + aim - e; float wide = tmin(1.f, asp / 1.777f); fv = 2 * atanf(tanf(.43f) / wide) * (1 - .32f * zoom); }
    void aimP() { vec3 d = ray(px, py), o = stationAt(cur), e = (eye - o) * 1000; e.y -= TY * 1000; auto at = [&](float y) { float t = d.y < -.02f ? (y - e.y) / d.y : 4000; return e + d * t; }; vec3 p = at((DH - TY) * 1000); vec3 k = p - DC; onDrum = k.x * k.x + k.z * k.z < sq(DR * 1000); if (onDrum) { float l = sqrtf(k.x * k.x + k.z * k.z), m = tmin(l * .8f, 205.f) / tmax(1.f, l); P = V(DC.x + k.x * m, 0, DC.z + k.z * m); return; } p = at(0); if (inSieve(p, 10)) { vec3 q = at(svX.y); if (inSieve(q)) p = q; } P = V(clampf(p.x, -HX - 60, HX), 0, clampf(p.z, FAR_Z, HZ)); }

    void walkStep(float dt) {
        yaw += in.rx * .0021f * sens; pitch = clampf(pitch - in.ry * .0021f * sens, -1.35f, 1.3f); vec3 f = V(sinf(yaw), 0, -cosf(yaw)), R = V(cosf(yaw), 0, sinf(yaw)), m = V(0, 0, 0); if (in.key['W'] || in.key[VK_UP]) m = m + f; if (in.key['S'] || in.key[VK_DOWN]) m = m - f; if (in.key['D'] || in.key[VK_RIGHT]) m = m + R; if (in.key['A'] || in.key[VK_LEFT]) m = m - R; float l = len(m), sp = in.key[VK_SHIFT] ? 3.6f : 2.0f; if (l > .1f) { ps = ps + m * (sp * dt / l); float w0 = walk; walk += sp * dt * 4.1f; if ((int)(walk / PI) != (int)(w0 / PI)) snd(S_STEP, .16f, rn.f(.9f, 1.1f)); }
        const float q = .26f; for (int i = 0; i < SLOTS; i++) { vec3 o = stationAt(i); float x0 = o.x - 1.10f - q, x1 = o.x + .45f + q, z0 = o.z - .52f - q, z1 = o.z + .30f + q; if (ps.x > x0 && ps.x < x1 && ps.z > z0 && ps.z < z1) { float e[4] = { ps.x - x0, x1 - ps.x, ps.z - z0, z1 - ps.z }; int b = 0; for (int k = 1; k < 4; k++) if (e[k] < e[b]) b = k; if (b == 0) ps.x = x0; if (b == 1) ps.x = x1; if (b == 2) ps.z = z0; if (b == 3) ps.z = z1; } } ps.x = clampf(ps.x, -RX + 1.05f, RX - 1.5f); ps.z = clampf(ps.z, RZ0 + 1.05f, RZ1 - 1.5f);
        near_ = -1; float best = .70f; vec3 e = V(ps.x, 1.66f, ps.z), look = V(cosf(pitch) * sinf(yaw), sinf(pitch), -cosf(pitch) * cosf(yaw)); for (int i = 0; i < DRUMS; i++) { vec3 d = stationAt(i) + V(-.3f, .9f, 0) - e; if (len(V(d.x, 0, d.z)) > 1.9f) continue; float k = dot(norm(d), look); if (k > best) { best = k; near_ = i; } } ydoor = near_ < 0 && fabsf(ps.x - DOORX) < 1.5f && ps.z < RZ0 + 2.4f && look.z < -.4f; if (ydoor && (in.hit['E'] || in.lh)) { toYard(); in.lh = false; in.ld = false; return; } if (near_ >= 0 && (in.hit['E'] || in.lh)) { enter(near_); in.lh = false; in.ld = false; }
    }

    void update(float dt, float pw, float ph) {
        S = ph / 720; W = pw / S; asp = pw / ph; time += dt; msgT = tmax(0.f, msgT - dt); doneT = tmax(0.f, doneT - dt); fi.clear(); fi.W = W; fi.H = 720; uin = in; uin.mx = in.mx / S; uin.my = in.my / S; ui.begin(&fi.ui, &r->font, &uin, W, S);
        if (in.hit[VK_ESCAPE]) { if (st == ST_WORK && !paused) leave(); else if (st == ST_DIG && !paused) climbOut(); else if (st != ST_TITLE) { paused = !paused; sure = false; } } if (!paused && in.hit['Q']) { if (st == ST_WORK) leave(); else if (st == ST_DIG) climbOut(); }
        const bool play = st != ST_TITLE && !paused; if (a) { a->eng = !play ? 0.f : st == ST_DIG ? 1.f : st == ST_YARD ? .22f : 0.f; a->load = play && st == ST_DIG ? y().effort : 0.f; a->vol = vol; a->vac = play && st == ST_WORK && tool == T_VAC && mode ? .8f : 0; a->suck = held.empty() || tool == T_TWEEZ ? 0.f : .6f; a->hum = play && mode == 1 && tool == T_MAG ? 1.f : 0; a->rub = play && mode == 1 && tool == T_SCRAPE ? clampf(len(tv) / 700, 0, 1) * .6f : shake * .5f; }
        if (play && st == ST_WALK) walkStep(dt); else if (play && st == ST_YARD) yardWalk(dt); else if (play && st == ST_DIG) digStep(dt); else if (play) {
            px = clampf(px + in.rx * .62f * sens * (1 - .5f * zoom), 2, W - 2); py = clampf(py + in.ry * .62f * sens * (1 - .5f * zoom), 2, 718); onCard = false; for (int i = 0; i < T_N; i++) if (px >= cardX(i) && px < cardX(i) + 112 && py > 662) { onCard = true; if (in.lh) pickTool(i); }
            zoom = approach(zoom, in.rd && !svUp && tool != T_SIEVE ? 1.f : 0.f, dt * 3.2f);
        }
        blend = approach(blend, st == ST_WORK ? 1.f : 0.f, dt * 2.2f); vec3 e0, f0; float v0 = .98f; if (st == ST_TITLE) { float t = time * .045f; e0 = V(-.6f + 1.9f * sinf(t), 1.52f, .45f + .15f * sinf(t * 1.7f)); f0 = V(-.18f + .35f * sinf(t * .8f), -.30f, -1); v0 = .80f; blend = 0; } else { e0 = V(ps.x, 1.66f + sinf(walk) * .012f, ps.z); f0 = V(cosf(pitch) * sinf(yaw), sinf(pitch), -cosf(pitch) * cosf(yaw)); } if (blend > 0) { vec3 e1, f1; float v1; workCam(e1, f1, v1); float k = smooth(0, 1, blend); e0 = mixv(e0, e1, k); f0 = norm(mixv(norm(f0), norm(f1), k)); v0 = lerpf(v0, v1, k); } if (st >= ST_YARD) { blend = 0; yardCam(e0, f0, v0); } setCam(e0, f0, v0);
        if (play && st == ST_WORK && blend > .7f) { aimP(); useTool(dt); }
        if (st >= ST_YARD) { if (!paused && (st == ST_DIG || y().w.nAct)) yardPhysics(dt); if (!paused) yardTick(dt); if (st >= ST_YARD) { yardCam(e0, f0, v0); setCam(e0, f0, v0); } if (shot) setCam(shotE, shotA - shotE, shotF); if (!dry) { drawYard(); hud(); } in.used(); return; }
        if (!paused && st != ST_TITLE && (st == ST_WORK || c().w.nAct)) physics(dt); if (st == ST_WORK) carry(dt);
        Station& q = c(); cnt -= dt; if (cnt <= 0 || q.hide.size() != q.w.b.size()) { cnt = .2f; q.count(st == ST_WORK && held.empty()); if (q.swapped >= 0) { if (st == ST_WORK) { say(fmt("THE FULL BIN OF %s WAS SWAPPED FOR AN EMPTY ONE", KINDS[DRUM[cur].k0 + q.swapped].name), 3.5f); snd(S_TIN, .45f, .7f); } q.swapped = -1; } if (st == ST_WORK && !q.done && q.left() == 0 && q.out == 0 && !q.w.nAct) { q.done = true; doneT = 7; snd(S_DONE, .5f); q.stale = true; } } float lv = q.left() / (float)q.total; if (q.level != lv) { q.level = approach(q.level, lv, dt * .12f); q.stale = true; }
        if (shot) setCam(shotE, shotA - shotE, shotF); if (!dry) { draw(); hud(); } in.used();
    }

    // ---- pictures
    static int meshOf(int kind, int seed) { int m = KINDS[kind].mesh; return m == ME_PEB0 || m == ME_GEM0 ? m + seed % 3 : m; }
    static Inst look(int kind, vec3 p, quat q, int seed, int ao) { const Kind& k = KINDS[kind]; return FrameIn::mk(p, q, k.scale, k.col, k.var, seed, ao); }
    void bakeStill(int i) {   // the top of the drum, and the bins of tables nobody works at
        static std::vector<Inst> by[2][ME_ITEMS]; for (auto& x : by) for (auto& v : x) v.clear(); Station& q = s[i]; const Drum& D = DRUM[i]; const Pile& pl = pile[i]; const bool act = i == cur && st == ST_WORK; const float R0 = DR * 1000 - 2, y0 = Station::surf(q.level), bot = (.022f - TY) * 1000; const int T = (int)ceilf(R0 / pl.tile) + 1;
        if (q.level > 0) for (int tz = -T; tz <= T; tz++) for (int tx = -T; tx <= T; tx++) { float ox = (tx - .5f) * pl.tile, oz = (tz - .5f) * pl.tile; for (size_t n = 0; n < pl.p.size(); n++) { const PileP& p = pl.p[n]; if (!p.vis) continue; float R = STUFF[p.kind].sh.R, x = p.x + ox, z = p.z + oz; if (R > 20) { const vec3 ax = qrot(unq(p.q), V(1, 0, 0)) * (R - 3); const float in = R0 - thick(STUFF[p.kind].sh) - 2; if (sq(x + ax.x) + sq(z + ax.z) > in * in || sq(x - ax.x) + sq(z - ax.z) > in * in) continue; }   /* long things: both ends have to be inside the drum */ else if (x * x + z * z > sq(R0 - R * .9f)) continue; float y = y0 + p.y + q.dentAt(DC.x + x, DC.z + z); if (y - tmin(R, 20.f) < bot) continue; u32 h = hash3(tx, tz, (int)n, 77 + i); int k = p.kind - D.k0; { int same = 0, pick[9]; for (int j = 0; j < D.kn; j++) if (KINDS[D.k0 + j].mesh == KINDS[p.kind].mesh && q.rem[j] > 0) pick[same++] = j; if (same) k = pick[h % same]; else for (int j = 0; j < D.kn; j++) if (q.rem[j] > 0) k = j; } int sd = (h >> 8) & 255, rim = (int)(p.ao * (.55f + .45f * smooth(0, 60, R0 - sqrtf(x * x + z * z)))); int kd = D.k0 + k; by[STUFF[kd].sh.R < (act ? 3.5f : 7.f)][meshOf(kd, sd)].push_back(look(kd, worldP(i, V(DC.x + x, y, DC.z + z)), unq(p.q), sd, rim)); } }
        if (!act) { if (q.hide.size() != q.w.b.size()) q.count(); for (size_t n = 0; n < q.w.b.size(); n++) { const Body& b = q.w.b[n]; if (!q.hide[n]) by[STUFF[b.kind].sh.R < 9 || q.binOf(b.x) >= 0][meshOf(b.kind, b.seed)].push_back(look(b.kind, worldP(i, b.x), b.q, b.seed, q.shade[n])); } }
        const u32 cap = Renderer::SCAP, at = cap * i; std::vector<Inst> all; q.bats.clear(); for (int l = 0; l < 2; l++) for (int m = 0; m < ME_ITEMS; m++) { auto& v = by[l][m]; if (v.empty()) continue; if (all.size() + v.size() > cap) { LOG("drum %d: too many pieces to draw", i); break; } Bat b = { m, l != 0, true, at + (u32)all.size(), (u32)v.size(), false }; q.bats.push_back(b); all.insert(all.end(), v.begin(), v.end()); } r->still(at, all); q.stale = false;
    }
    void furniture() {
        fi.put(MS_ROOM, V(0, 0, 0)); fi.put(MS_PROPS, V(0, 0, 0)); for (int i = DRUMS; i < SLOTS; i++) fi.put(MS_LAMP, stationAt(i) + V(0, LAMPY, -.05f)); for (int i = 0; i < DRUMS; i++) { vec3 o = stationAt(i); fi.put(s[i].done && !(i == cur && st == ST_WORK) ? MS_LID : MS_DRUM, o + V(DX, 0, DZ), qaxis(V(0, 1, 0), 0), HEX(DRUM[i].paint), i * 23 + 7); fi.put(MS_TABLE, o, qI(), ~0u, i * 31 + 3); fi.put(MS_LABEL0 + i, o, qI(), ~0u, i * 17); fi.put(MS_LAMP, o + V(0, LAMPY, -.05f));
            static const u32 UNDER[DRUMS] = { 0x8a4a2a, 0x4a3a36, 0x2a3016, 0x4a443c, 0x4a463e, 0x4a423a, 0x3a3c40, 0x5a3c46, 0x3a3630, 0x3a3030, 0x5a4034, 0x4a2420, 0x34343a, 0x5a4a30, 0x40404a, 0x44484e, 0x26282c, 0x34363a, 0x36383c };
            { const Station& q = s[i]; u32 tint[9]; for (int k = 0; k < DRUM[i].kn; k++) { u32 c = KINDS[DRUM[i].k0 + k].tint; tint[k] = (c & 0xffffff) == 0xffffff ? HEX(UNDER[i]) : 0xff000000u | ((c >> 16 & 255) * 4 / 5) << 16 | ((c >> 8 & 255) * 4 / 5) << 8 | (c & 255) * 4 / 5; } for (int z = 0; z < Station::CZ; z++) for (int x = 0; x < Station::CX; x++) if (q.fill[z][x] > -BH * 1000 + .5f) fi.put(MS_FILL, worldP(i, V(-HX + (x + .5f) * 10, q.fill[z][x] - 1, FAR_Z + (z + .5f) * 10)), qI(), tint[tmax(0, tmin(DRUM[i].kn - 1, (int)((x + .5f) * 10 / q.binW())))]); }
            if (s[i].level > .004f) { fi.put(MS_CORE, o + V(DX, TY + tmax(-.836f, (Station::surf(s[i].level) + s[i].deepest() - pile[i].top - 3) * .001f), DZ), qI(), HEX(UNDER[i])); } }
    }
    void lights() {
        ViewU& v = fi.main; fi.zn = .04f; fi.zf = 40; v.misc[2] = 0; v.shad[3] = 0; M44 pj = persp44(fov, asp, .04f, 40); v.vp = mul44(pj, look44(eye, rgt, upv, fwd)); v.eye[0] = eye.x; v.eye[1] = eye.y; v.eye[2] = eye.z; v.eye[3] = 1; vec3 L = norm(V(-.35f, 1, -.45f)), f = -L, rr = norm(cross(f, V(0, 1, 0))), uu = cross(rr, f); v.sun[0] = L.x; v.sun[1] = L.y; v.sun[2] = L.z; v.sunC[0] = 2.35f; v.sunC[1] = 2.20f; v.sunC[2] = 1.98f; v.misc[0] = time; v.misc[1] = 1;
        vec3 fo = blend > .5f ? stationAt(cur) + V(-.28f, .8f, -.10f) : eye + norm(V(fwd.x, 0, fwd.z)) * 1.3f - V(0, .8f, 0); if (shot) fo = stationAt(cur) + V(-.28f, .8f, -.10f); float half = blend > .5f || shot ? .86f : 1.9f, rng = 4.4f, tx = 2 * half / Renderer::SHA; float X = roundf(dot(fo, rr) / tx) * tx, Y = roundf(dot(fo, uu) / tx) * tx, Z = dot(fo, f); vec3 cc = rr * X + uu * Y + f * Z, le = cc + L * (rng * .5f); v.sa = mul44(ortho44(half, half, 0, rng), look44(le, rr, uu, f)); vec3 mid = V(0, .5f, (RZ0 + RZ1) / 2), l2 = mid + L * 11; v.sb = mul44(ortho44(11, 11, 0, 22), look44(l2, rr, uu, f)); v.shad[0] = half; v.shad[1] = rng; v.shad[2] = 11;
    }
    void photo() { furniture(); setCam(V(.2f, 1.45f, -.35f), V(0, -.1f, -1), 1); lights(); fi.main.misc[1] = 0; r->capture(fi, V(.2f, 1.45f, -.35f)); fi.clear(); }
    void draw() {
        const float wide = atanf(tanf(fov * .5f) * sqrtf(1 + asp * asp));   /* half the angle from corner to corner of the picture */
        for (int i = 0; i < DRUMS; i++) { if (s[i].stale) bakeStill(i); vec3 o = stationAt(i) - eye; const bool away = o.x * o.x + o.z * o.z > 1.9f * 1.9f; const vec3 m = o + V(-.33f, .7f, -.1f); const float d = len(m); if (d > 2.4f && acosf(clampf(dot(m, fwd) / d, -1, 1)) > wide + asinf(tmin(1.f, 1.2f / d))) continue;   /* what is behind the eye is not drawn */ for (Bat t : s[i].bats) { t.less = t.less || away; fi.still.push_back(t); } } furniture(); lights(); Station& q = c(); const bool work = st == ST_WORK;
        if (work || q.w.nAct) { if (!work && !q.stale) q.stale = true; if (work) for (size_t n = 0; n < q.w.b.size(); n++) { const Body& b = q.w.b[n]; if (n < q.hide.size() && q.hide[n] && b.st == 1) continue; Inst v = look(b.kind, worldP(cur, b.x), b.q, b.seed, n < q.shade.size() ? q.shade[n] : 255); bool less = STUFF[b.kind].sh.R < 3.5f && Station::overBin(b.x); (less ? fi.away : fi.inst)[meshOf(b.kind, b.seed)].push_back(v); } }
        if (work) { vec3 t = worldP(cur, tp); if (svOn) { const Kin& k = q.w.kin[0]; fi.put(MS_SIEVE0 + svM, worldP(cur, k.x), k.q); }
            if (tool == T_TWEEZ) { const quat Qt = qaxis(V(1, 0, 0), .38f) * qaxis(V(0, 1, 0), .6f); const vec3 J = V(0, 128, 0); for (int s = 0; s < 2; s++) { const quat Qb = Qt * qaxis(V(0, 1, 0), s ? PI : 0.f) * qaxis(V(0, 0, 1), twA); fi.put(MS_TWEEZ, t + (qrot(Qt, J) - qrot(Qb, J)) * .001f, Qb); } }
            if (tool == T_VAC) fi.put(MS_WAND, t, vacQ()); if (tool == T_SCOOP) fi.inst[MS_SCOOP].push_back(FrameIn::mk(t, scoopQ(), scl())); if (tool == T_MAG) fi.put(MS_MAGNET, t, qI()); if (tool == T_SCRAPE) fi.put(MS_SCRAPER, t, qaxis(V(0, 1, 0), syaw) * qaxis(V(1, 0, 0), mode == 1 ? 0 : .25f)); }
        fi.fov = fov; fi.blur = paused ? 1.f : 0; fi.expo = .96f;
    }
    float cardX(int i) const { return W / 2 - 3 * 118 + 3 + i * 118; }
    static std::string num(int v) { std::string m = money(v); return m.substr(1); }
    void hud() {
        if (shot) { fi.ui.clear(); return; } Station& q = c(); const Drum& D = DRUM[cur];
        if (st == ST_TITLE) {
            ui.over(64, 74, "55 GALLONS", 104, WHITE); ui.over(70, 170, "NINETEEN DRUMS. EVERYTHING IS MIXED UP. SORT IT.", 22, WHITE); ui.over(70, 200, "AND FIVE CONTAINERS OUT IN THE YARD, WITH AN EXCAVATOR EACH.", 15, WHITE); ui.card(64, 470, 300, 176); bool any = false; for (Station& z : s) any |= z.left() < z.total; if (ui.btn(88, 494, 252, 56, any ? "GO ON SORTING" : "START SORTING", true, 22)) { st = ST_WALK; snd(S_CLICK, .5f); } if (ui.btn(88, 566, 252, 54, "QUIT", false, 20)) quit = true; return;
        }
        if (paused) {
            float w = 420, x = (W - w) / 2, y = 130; ui.card(x, y, w, 460); ui.text(x + 32, y + 36, "ON A BREAK", 38, INK, 0, .4f); float Y = y + 96; if (ui.btn(x + 32, Y, w - 64, 46, "KEEP SORTING", true)) { paused = false; } ui.text(x + 32, Y + 68, "VOLUME", 15, INK); vol = ui.slider(x + 180, Y + 63, w - 222, vol, 1, drag); ui.text(x + 32, Y + 104, "MOUSE SPEED", 15, INK); sens = .2f + 2.3f * ui.slider(x + 180, Y + 99, w - 222, clampf((sens - .2f) / 2.3f, 0, 1), 2, drag);
            if (ui.btn(x + 32, Y + 136, w - 64, 42, isFull ? "WINDOW" : "FULL SCREEN")) wantFull = true; int i = near_; const int j = st == ST_DIG ? ycur : st == ST_YARD ? ynear : -1;
            if (st >= ST_YARD) { if (j >= 0 && ys[j].left() < ys[j].total && ui.btn(x + 32, Y + 188, w - 64, 42, sure ? "REALLY? CLICK AGAIN" : fmt("FILL CONTAINER %d UP AGAIN", j + 1))) { if (sure) { ys[j].reset(j, &crew); ys[j].count(false); sure = false; paused = false; save(); } else sure = true; } } else if (i >= 0 && s[i].left() < s[i].total) { if (ui.btn(x + 32, Y + 188, w - 64, 42, sure ? "REALLY? CLICK AGAIN" : fmt("FILL DRUM %d UP AGAIN", i + 1))) { if (sure) { s[i].reset(i, &crew); s[i].count(); sure = false; paused = false; save(); } else sure = true; } } if (ui.btn(x + 32, Y + 240, w - 64, 42, "SAVE AND QUIT")) quit = true; ui.text(W / 2, y + 430, "EVERYTHING IS SAVED WHEN YOU STEP AWAY FROM A TABLE", 11, INK, 1); return;
        }
        if (hudYard()) return;
        if (st == ST_WALK) {
            ui.disc(W / 2, 360, 2.6f, HEX(0, .5f)); ui.disc(W / 2, 360, 1.8f, WHITE); if (ydoor) ui.over(W / 2, 574, "E  OUT TO THE YARD", 17, AMBER, 1); else if (near_ >= 0) { Station& n = s[near_]; ui.over(W / 2, 500, fmt("%02d  %s", near_ + 1, DRUM[near_].name), 34, WHITE, 1); std::string t = n.done ? fmt("DONE, %.1f%% CLEAN", n.purity()) : n.left() == n.total && n.w.b.empty() ? std::string("FULL, NOT STARTED") : fmt("%d%% SORTED", (int)(100.f * n.inBins() / n.total)); ui.over(W / 2, 540, t, 19, n.done ? GREEN : WHITE, 1); ui.over(W / 2, 574, "E  STEP UP", 17, AMBER, 1); } else { int d = 0; for (Station& z : s) d += z.done; ui.over(W / 2, 678, fmt("%d OF %d DRUMS DONE", d, DRUMS), 15, WHITE, 1, .8f); } return;
        }
        // ---- at the table
        ui.over(30, 28, fmt("%02d  %s", cur + 1, D.name), 27, WHITE); ui.over(30, 60, fmt("%s LEFT IN THE DRUM", num(q.left()).c_str()), 15, WHITE); ui.over(30, 82, fmt("%s OF %s SORTED", num(q.inBins()).c_str(), num(q.total).c_str()), 15, WHITE); if (q.wrong()) ui.over(30, 104, fmt("%s IN THE WRONG BIN", num(q.wrong()).c_str()), 15, AMBER);
        for (int k = 0; k < D.kn; k++) if (q.bad[k]) { vec3 p = worldP(cur, V(-HX + (k + .5f) * q.binW(), 92, FAR_Z - 20)) - eye; float z = dot(p, fwd), t = tanf(fov / 2); if (z < .1f) continue; float x = (dot(p, rgt) / (z * t * asp) + 1) * W / 2, y = (1 - dot(p, upv) / (z * t)) * 360; ui.over(x, y, fmt("%d WRONG", q.bad[k]), 13, AMBER, 1); }
        for (int i = 0; i < T_N; i++) { float x = cardX(i); bool on = i == tool; ui.rr(x, 668, 112, 40, 4, on ? PAPER : HEX(0x14181a, .62f)); ui.text(x + 10, 679, fmt("%d", i + 1), 15, on ? RED : DIMC, 0, .6f); std::string n = TOOLN[i]; ui.text(x + 28, 680, n, 13.5f, on ? INK : WHITE, 0, on ? .5f : 0); std::string sub = i == T_SCOOP ? (size == 0 ? "SMALL" : size == 1 ? "MEDIUM" : size == 2 ? "BIG" : "HUGE") : i == T_SIEVE ? MESHN[svM] : ""; ui.text(x + 28, 695, sub, 9.5f, on ? INK : DIMC); }
        ui.over(W / 2, 646, TOOLH[tool], 12.5f, WHITE, 1, .9f); if (!held.empty()) { int k = heldKind; std::string t = tool == T_TWEEZ && k >= 0 ? std::string(KINDS[k].name) : tool == T_VAC && k >= 0 ? fmt("%d %s", (int)held.size(), KINDS[k].name) : fmt("%d PIECES", (int)held.size()); ui.over(px + 26, py - 26, t, 14, WHITE); }
        ui.disc(px, py, 3.4f, HEX(0, .55f)); ui.disc(px, py, 2.3f, WHITE); if (msgT > 0) ui.over(W / 2, 560, msg, 20, AMBER, 1, clampf(msgT * 2, 0, 1));
        if (doneT > 0) { float k = smooth(0, .5f, 7 - doneT) * clampf(doneT * 2, 0, 1), w = 430, x = (W - w) / 2, y = lerpf(-150, 120, k); ui.card(x, y, w, 128); ui.text(W / 2, y + 30, fmt("DRUM %d IS EMPTY", cur + 1), 34, INK, 1, .5f); int wr = q.wrong(); ui.text(W / 2, y + 78, wr ? fmt("%.1f%% CLEAN, %d IN THE WRONG BIN", q.purity(), wr) : std::string("100% CLEAN. NOT ONE PIECE WRONG."), 17, wr ? INK : RED, 1, .3f); }
    }
};
