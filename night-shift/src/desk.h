// desk.h - the night desk: calls come in, you pick one, the camera flies there and back. Knows nothing about the puzzles beyond struct Job.
#pragma once
#include "city.h"
#include "job_ware.h"
#include "job_gas.h"
#include "job_cable.h"
#include "puzzles.h"
#include <set>

static std::unique_ptr<Job> makeJob(int kind) { if (kind == 0) return std::unique_ptr<Job>(new WareJob()); if (kind == 1) return std::unique_ptr<Job>(new GasJob()); if (kind == 2) return std::unique_ptr<Job>(new CableJob()); return std::unique_ptr<Job>(); }

struct Desk {
    enum { TITLE, TABLE, JOB, EVENT, INTRO }; static const int NIGHTS = 6, ENOUGH = 4;
    Renderer* r = 0; Audio* a = 0; FrameIn fi; UI ui; Input in; World w; City city; std::vector<Puzzle> pz; std::string wrong; int st = TITLE, night = 1, cur = -1, card = -1, drag = 0; bool quit = false, wantFull = false, isFull = false, menu = false, sure = false, armed = false, muted = false; float zoom = 0, stT = 0, wonT = -1, callT = 0, pickT = 9, saveT = 0, vol = .7f; double time = 0; char savePath[600] = "";
    float shot = 0; vec3 shotEye = { 0, 0, 0 }, shotAt = { 0, 0, 0 };   // for pictures: a camera of its own
    void play(int id, float g = .5f, float rate = 1) { if (a) a->play(id, g, rate); }

    bool init(Renderer* R, Audio* A) { r = R; a = A; for (const char* t : PUZZLES) { Puzzle p; if (!readPuzzle(t, p)) { wrong = "can't read the puzzle " + p.name; return false; } for (const Puzzle& o : pz) if (o.name == p.name) { wrong = "two puzzles are called " + p.name; return false; } pz.push_back(p); } if (!city.settle(pz, makeJob)) { wrong = "the puzzles don't fit into the town"; return false; } w.fi = &fi; w.ui = &ui; w.in = &in; w.a = A; w.rn.s = 777; load(); return true; }
    // ---- which calls are open: the next one of every job, and whatever earlier nights left behind
    int solvedIn(int n) const { int k = 0; for (size_t i = 0; i < pz.size(); i++) k += pz[i].night == n && city.site[i].done; return k; } int solvedAll() const { int k = 0; for (auto& s : city.site) k += s.done; return k; }
    void wait() { for (Site& s : city.site) { const Puzzle& p = pz[s.pz]; if (p.night > night) { s.open = false; continue; } if (p.night < night) { s.open = true; continue; } bool first = !s.done; for (size_t i = 0; i < pz.size() && first; i++) if (pz[i].night == night && pz[i].job == p.job && (int)i < s.pz && !city.site[i].done) first = false; s.ring = first ? s.ring : 0; if (s.done) s.open = true; else if (!first) s.open = false; } }
    void ringNext() { if (callT > 0) return; for (Site& s : city.site) { const Puzzle& p = pz[s.pz]; if (p.night != night || s.done || s.open) continue; bool first = true; for (int i = 0; i < s.pz && first; i++) if (pz[i].night == night && pz[i].job == p.job && !city.site[i].done) first = false; if (!first) continue; s.open = true; s.ring = 9; callT = 2.6f; return; } }
    int ringing() const { int b = -1; float t = 0; for (auto& s : city.site) if (s.ring > t && !s.done) { t = s.ring; b = s.pz; } return b; }
    void go(int k) { city.site[k].ring = 0; card = -1; cur = k; st = JOB; stT = 0; wonT = -1; armed = false; pickT = 0; play(S_PICKUP, .5f); play(S_CARPASS, .10f, 1.7f); }
    void hangUp() { if (st != JOB) return; st = TABLE; stT = 0; play(S_PICKUP, .4f, .85f); wait(); save(); }
    void setDone(int k) { Site& s = city.site[k]; if (s.done) return; s.done = true; }
    void newNight(int n) { night = n; st = INTRO; stT = 0; card = -1; callT = 1.6f; city.vanAt = -1; for (Site& s : city.site) if (pz[s.pz].night == n) s.open = false; wait(); save(); }
    void clockOff() { st = EVENT; stT = 0; card = -1; std::vector<int> v; for (Site& s : city.site) if (pz[s.pz].night == night && s.done) v.push_back(s.pz); city.vanPast(v); city.vanAt = 0; play(S_CARPASS, .3f); for (Site& s : city.site) s.ring = 0; }
    void startOver() { for (Site& s : city.site) { s.done = s.open = false; s.lit = s.gone = s.ring = 0; s.job->load(pz[s.pz]); } cur = -1; zoom = 0; menu = sure = false; city.elevLit = 0; newNight(1); }
    std::string clockText() const { int m = 22 * 60 + 10 + solvedIn(night) * 62; return fmt("%d:%02d", m / 60 % 24, m % 60); }

    // ---- saved by the names of the puzzles
    std::string pack() const { std::string s = fmt("night-shift 1\nnight %d\nvol %.2f\nfull %d\n", night, vol, (int)isFull); for (auto& t : city.site) { const Puzzle& p = pz[t.pz]; if (t.done) s += "done " + p.name + "\n"; std::string k = t.job->pack(); if (k.find_first_not_of("0 /") != std::string::npos) s += "part " + p.name + " " + k + "\n"; } return s; }
    void unpack(const std::string& t) {
        for (Site& s : city.site) { s.done = false; s.job->load(pz[s.pz]); } size_t i = 0; std::set<int> had; while (i < t.size()) { size_t e = t.find('\n', i); if (e == std::string::npos) e = t.size(); std::string l = t.substr(i, e - i); i = e + 1; size_t q = l.find(' '); std::string k = l.substr(0, q), v = q == std::string::npos ? "" : l.substr(q + 1); if (k == "night") night = (int)clampf((float)atoi(v.c_str()), 1, NIGHTS); if (k == "vol") vol = clampf((float)atof(v.c_str()), 0, 1); if (k == "full") wantFull = atoi(v.c_str()) != 0; if (k != "done" && k != "part") continue; size_t c = v.find(' '); std::string n = v.substr(0, c); for (Site& s : city.site) if (pz[s.pz].name == n) { if (k == "done") s.done = true; else if (c != std::string::npos) { s.job->unpack(v.substr(c + 1)); had.insert(s.pz); } } }
        for (Site& s : city.site) { s.lit = s.done ? 1.f : 0.f; s.gone = s.lit; if (s.done && !had.count(s.pz)) s.job->finish(); if (pz[s.pz].night == night) s.open = s.done; } city.elevLit = solvedAll() == (int)pz.size() ? 1.f : 0.f; wait();
    }
    void save() { if (!savePath[0]) return; std::string s = pack(), t = std::string(savePath) + ".new"; FILE* f = fopen(t.c_str(), "wb"); if (!f) return; bool ok = fwrite(s.data(), 1, s.size(), f) == s.size(); ok &= !fclose(f); if (ok) MoveFileExA(t.c_str(), savePath, MOVEFILE_REPLACE_EXISTING); }
    void load() { if (!savePath[0]) return; FILE* f = fopen(savePath, "rb"); if (!f) return; std::string s; char b[4096]; size_t n; while ((n = fread(b, 1, sizeof b, f)) > 0) s.append(b, n); fclose(f); unpack(s); }

    // ---- the camera: over the desk, or over one block, and all the way in between
    float ease() const { float t = zoom; return t * t * t * (t * (t * 6 - 15) + 10); }
    void camera(float asp) {
        const float e = ease(), FOV = .52f, H = tanf(FOV / 2); const float d0 = 208 * tmax(1.0f, 1.70f / asp); float d1 = 20; vec3 to = V(0, 0, 0); if (cur >= 0) { const Site& s = city.site[cur]; float bw, bd; s.job->extent(bw, bd); const bool W = pz[cur].job == 0; if (W) { bw -= .6f; bd -= .2f; } d1 = tmax((bd + 1.2f) * .93f / (2 * H), (bw + 1.2f) / (2 * H * asp * .70f)) + (W ? .4f : 1.2f); to = s.c + V(-d1 * H * asp * .17f, 0, -.05f); }
        const float dist = expf(lerpf(logf(d0), logf(d1), e)), k = (dist - d1) / (d0 - d1), pit = lerpf(.99f, 1.10f, e); vec3 at = mixv(to, V(0, 0, 15.0f), cur >= 0 ? k : 1.0f), eye = at + V(0, sinf(pit), cosf(pit)) * dist; float fov = FOV; if (shot > 0) { eye = shotEye; at = shotAt; fov = shot; }
        vec3 F = norm(at - eye), R = norm(cross(F, V(0, 1, 0))), U = cross(R, F); const float D = shot > 0 ? len(at - eye) : dist; fi.zn = D * .06f; fi.zf = D * 4 + 60; fi.fov = fov; fi.look = shot > 0 ? .30f : lerpf(2.2f, .34f, e); w.vp = mul44(persp44(fov, asp, fi.zn, fi.zf), look44(eye, R, U, F)); const float half = shot > 0 ? tmax(7.0f, D * .55f) : expf(lerpf(logf(96), logf(tmax(8.0f, d1 * .62f)), e));
        ViewU& v = fi.main; memset(&v, 0, sizeof v); v.vp = w.vp; v.eye[0] = eye.x; v.eye[1] = eye.y; v.eye[2] = eye.z; vec3 S = norm(V(-.52f, 1, .30f)); v.sun[0] = S.x; v.sun[1] = S.y; v.sun[2] = S.z; const int j = cur >= 0 ? pz[cur].job : 0; const vec3 moon = V(.40f, .52f, .78f) * .72f, work = j == 0 ? V(.95f, .84f, .70f) * .46f : j == 1 ? V(.70f, .86f, .84f) * .50f : V(.72f, .82f, .98f) * .50f, sc = mixv(moon, work, e), am = mixv(V(.105f, .135f, .185f), V(.125f, .148f, .178f), e); v.sunC[0] = sc.x; v.sunC[1] = sc.y; v.sunC[2] = sc.z; v.amb[0] = am.x; v.amb[1] = am.y; v.amb[2] = am.z; v.misc[0] = (float)fmod(time, 600); v.misc[1] = e; v.misc[2] = half;
        vec3 fz = -S, rx = norm(cross(fz, V(0, 1, 0))), uy = cross(rx, fz); const float back = tmax(45.0f, half * 1.6f); v.svp = mul44(ortho44(half, half, 1, back * 2), look44(at + S * back, rx, uy, fz));
        // where the mouse points: on the ground, or a little above it where crates stand
        const float mx = (in.mx / fi.W * 2 - 1) * H * asp, my = (1 - in.my / 720 * 2) * H; vec3 d = norm(F + R * mx + U * my); const float y = cur >= 0 && pz[cur].job == 0 ? .26f : 0; w.pointing = d.y < -.01f && !ui.over && !menu; w.mouse = eye + d * ((y - eye.y) / (d.y < -.01f ? d.y : -.01f));
    }
    void lampsOut() { fi.lm.assign(LMW * LMH * 4, 0); auto put = [&](int i, float x, float y, float z, float q) { float* p = &fi.lm[i * 4]; p[0] = x; p[1] = y; p[2] = z; p[3] = q; }; int n = tmin((int)w.lamps.size(), 49); put(0, (float)n, 0, 0, 0); for (int i = 0; i < n; i++) { const Lamp& l = w.lamps[i]; put(1 + i * 2, l.p.x, l.p.y, l.p.z, l.reach); put(2 + i * 2, l.c.x, l.c.y, l.c.z, 0); } vec3 o = City::crossing(0, 0); put(100, o.x, o.z, City::PX, City::PZ); put(101, City::NX, City::NZ, 0, 4.2f); for (int j = 0; j <= City::NZ; j++) for (int i = 0; i <= City::NX; i++) put(102 + j * (City::NX + 1) + i, city.street(i, j), 0, 0, 0); }

    // ---- what lies on the desk
    static vec3 phoneAt() { return V(69, City::DESK, 63); }
    void things() {
        const int q = ringing(); const float cyc = (float)fmod(time, 2.9), sh = q >= 0 && st == TABLE && cyc < 1.05f ? 1.f : 0.f; M34 P = mT(phoneAt().x, phoneAt().y, phoneAt().z) * mRY(-.30f) * mS(14.0f); w.put(M_PHONE, P, HEX(0x7a2a22)); M34 h = P * mT(sh * .012f * sinf((float)time * 90), .79f + sh * .018f * fabsf(sinf((float)time * 70)), -.19f) * mRZ(sh * .035f * sinf((float)time * 80)); if (pickT < .5f) h = h * mT(0, sinf(pickT / .5f * PI) * .5f, 0); w.put(M_HANDSET, h, HEX(0x7a2a22)); if (sh > 0) w.put(M_MARK, mT(phoneAt().x, City::DESK + .05f, phoneAt().z) * mS(52), HEX(0xffb04a, .35f), KPOOL, 1);
        w.put(M_DLAMP, mT(-93, City::DESK, -44) * mRY(.75f) * mS(27), HEX(0x2f5a50)); w.lamps.push_back({ V(-84, 44, -34), 150, V(1, .66f, .34f) * 1.15f }); w.put(M_BOOK, mT(-46, City::DESK, 65) * mRY(.10f) * mS(17), ~0u); w.put(M_MUG, mT(-79, City::DESK, 64) * mRY(-.6f) * mS(13), HEX(0x4f7a78)); w.put(M_MARK, mT(-79, City::DESK + 6.4f, 64) * mS(8), HEX(0xffe0c0, .10f), KPOOL, 1);
    }
    void sites(float dt) { for (Site& s : city.site) { if (s.ring > 0 && !muted) s.ring = tmax(.01f, s.ring - dt * .02f); if (zoom > .04f || !s.done) continue; if (s.lit < .01f) { play(S_LIGHTS, .4f); if (s.gone == 0) play(S_CARPASS, .35f, 1.3f); } s.lit = approach(s.lit, 1, dt * .55f); s.gone = approach(s.gone, 1, dt * .26f); } if (solvedAll() == (int)pz.size()) city.elevLit = approach(city.elevLit, 1, dt * .2f); }

    // ---- everything flat
    void who(float x, float y, const Puzzle& p, bool big) { ui.rr(x, y, 44, 44, 22, withA(JOBC[p.job], .16f)); ui.rr(x, y, 44, 44, 22, withA(JOBC[p.job], .7f), 0, true); ui.sign(x + 22, y + 22, 11, p.job, JOBC[p.job]); ui.text(x + 56, y + 6, p.who, big ? 20.f : 18.f, INK, 0, 1); ui.text(x + 56, y + 29, JOBTITLE[p.job], 14, DIMC); }
    void pins() {
        if (st != TABLE || zoom > .30f) return; const float A = 1 - zoom / .30f; int hover = -1; for (Site& s : city.site) {
            float x, y; if (!s.open || !w.project(s.c + V(0, 5, 0), x, y)) continue; const Puzzle& p = pz[s.pz]; const bool old = p.night < night, near1 = !ui.over && (in.mx - x) * (in.mx - x) + (in.my - y) * (in.my - y) < 22 * 22; if (s.done) { if (near1) hover = s.pz; continue; }
            const float jig = s.ring > 0 && fmod(time, 2.9) < 1.05 ? sinf((float)time * 60) * 2.2f : 0, R = (old ? 13.f : 17.f) + (near1 || card == s.pz ? 3 : 0), pu = (float)fmod(time * .8 + s.pz * .37, 1.0); if (!old) ui.rr(x - R - pu * 14, y - R - pu * 14, 2 * (R + pu * 14), 2 * (R + pu * 14), R + pu * 14, withA(JOBC[p.job], (1 - pu) * .7f * A), 0, true); ui.rr(x - R + jig, y - R, 2 * R, 2 * R, R, withA(HEX(0x10171b), .96f * A)); ui.rr(x - R + jig, y - R, 2 * R, 2 * R, R, withA(JOBC[p.job], A), 0, true); ui.sign(x + jig, y, R * .56f, p.job, withA(JOBC[p.job], A)); if (near1) hover = s.pz; }
        if (hover >= 0) { float x, y; Site& s = city.site[hover]; w.project(s.c + V(0, 5, 0), x, y); const std::string t = pz[hover].who + (s.done ? ": solved" : ""); const float tw = ui.width(t, 15) + 22; ui.rr(x - tw / 2, y - 50, tw, 25, 7, withA(PANEL, .92f)); ui.text(x, y - 43, t, 15, s.done ? DIMC : INK, 1); if (in.lh && !ui.used) { ui.used = true; if (card == hover) go(hover); else { card = hover; s.ring = 0; pickT = 0; play(S_PICKUP, .5f); } } }
    }
    void callCard() { if (card < 0 || st != TABLE || zoom > .05f) return; Site& s = city.site[card]; const Puzzle& p = pz[card]; const float X = 26, Wd = 420, h = 76 + ui.para(0, 0, Wd - 40, s.done ? p.done : p.ask, 18, INK, false) + 66, Y = 720 - h - 26; ui.panel(X, Y, Wd, h); who(X + 18, Y + 16, p, true); ui.para(X + 20, Y + 76, Wd - 40, s.done ? p.done : p.ask, 18, INK); if (ui.btn(X + 18, Y + h - 56, 150, 40, s.done ? "Look again" : "Go there", true)) { go(card); return; } if (ui.btn(X + 180, Y + h - 56, 100, 40, s.done ? "Close" : "Later")) card = -1; }
    void hud() {
        if (st != JOB || zoom < .80f) return; Job& j = *city.site[cur].job; const Puzzle& p = pz[cur]; const float k = smooth(.8f, 1, zoom); (void)k; const bool won = wonT >= 0; const std::string& t = won && wonT > .5f ? p.done : p.ask; const float Wd = 300, h = 74 + ui.para(0, 0, Wd - 36, t, 17, INK, false) + 14 + (won && wonT > .5f ? 52 : 0); ui.panel(20, 20, Wd, h); if (won) ui.rr(20, 20, Wd, h, 12, withA(AMB, .8f), 0, true); who(36, 34, p, false); ui.para(38, 92, Wd - 36, t, 17, INK); if (won && wonT > .5f && ui.btn(38, 20 + h - 52, Wd - 36, 38, "Back to the desk", true)) { hangUp(); return; }
        const float y = 720 - 62; if (ui.btn(20, y, 92, 42, "Undo", false, 16, j.canUndo() && !won)) { j.undo(); wonT = -1; } if (ui.btn(120, y, 92, 42, "Restart", false, 16, j.canUndo() || j.solved())) { j.restart(); wonT = -1; } if (!won && ui.btn(220, y, 100, 42, "Hang up", false, 16)) hangUp();
    }
    void table() {
        if (st != TABLE || zoom > .3f) return; const float W = fi.W; ui.panel(W - 190, 20, 170, 58); ui.text(W - 174, 31, fmt("Night %d", night), 15, DIMC); ui.text(W - 174, 51, fmt("%d of 6", solvedIn(night)), 15, INK); ui.text(W - 36, 36, clockText(), 28, AMB, 2, 1); if (ui.btn(W - 260, 28, 60, 42, "Menu", false, 15)) menu = true;
        const int n = solvedIn(night); if (n >= ENOUGH && city.site[0].pz == 0 && zoom < .02f) { bool lights = false; for (Site& s : city.site) lights |= s.done && s.lit < 1; if (!lights) { if (n >= 6) { if (ui.btn(W / 2 - 110, 28, 220, 46, "Clock off", true, 19)) clockOff(); } else if (ui.btn(W / 2 - 110, 28, 220, 42, "Clock off early", false, 17)) clockOff(); } }
        float x, y; const int q = ringing(); if (w.project(phoneAt() + V(0, 9, 0), x, y) && q >= 0 && zoom < .02f) { const bool hv = fabsf(in.mx - x) < 80 && fabsf(in.my - y) < 60; if (hv && in.lh && !ui.used && !ui.over) { ui.used = true; card = q; city.site[q].ring = 0; pickT = 0; play(S_PICKUP, .5f); } if (hv) ui.text(x, y - 74, "Pick up", 16, AMB, 1); }
    }
    void event() {
        const float W = fi.W; if (st == INTRO) { const float al = smooth(0, .5f, stT) * (1 - smooth(2.6f, 3.2f, stT)); ui.text(W / 2, 280, fmt("Night %d", night), 60, withA(INK, al), 1, 0); ui.text(W / 2, 362, NIGHTLINE[night - 1], 20, withA(INK, al * .85f), 1); if (stT > 3.2f || (stT > .5f && in.lh)) { in.lh = false; st = TABLE; stT = 0; } return; }
        if (st != EVENT) return; const std::string t = NIGHTEND[night - 1]; const float Wd = 560, h = 58 + ui.para(0, 0, Wd - 56, t, 19, INK, false) + 74, X = W / 2 - Wd / 2, Y = 720 - h - 30, al = smooth(.8f, 1.4f, stT); if (al < .5f) return; ui.panel(X, Y, Wd, h); ui.text(X + 28, Y + 24, night == NIGHTS ? "The last night of the week" : fmt("%s in the morning", night & 1 ? "Five" : "Half past four"), 15, AMB); ui.para(X + 28, Y + 54, Wd - 56, t, 19, INK); if (ui.btn(X + 28, Y + h - 60, 220, 42, night == NIGHTS ? "Back to the desk" : "Come back tomorrow", true)) { if (night < NIGHTS) newNight(night + 1); else { st = TABLE; stT = 0; city.vanAt = -1; save(); } }
    }
    void title() {
        if (st != TITLE) return; const float W = fi.W, fl = fmod(time, 7.3) < .10 || (time > .3 && time < .42) ? .35f : 1.f, tw = ui.width("NIGHT SHIFT", 92, 0); ui.rr(W / 2 - tw / 2 - 70, 196, tw + 140, 320, 30, HEX(0x05080a, .62f), 50); ui.neon(W / 2 - tw / 2, 236, "NIGHT SHIFT", 92, AMB, HEX(0xfff0d0), fl * smooth(0, .5f, stT)); const bool old = solvedAll() > 0 || night > 1; ui.text(W / 2, 348, "Somebody has to pick up the phone.", 19, INK, 1);
        if (ui.btn(W / 2 - 120, 396, 240, 50, "Clock in", true, 21)) { if (old) { st = TABLE; stT = 0; callT = 1; wait(); } else newNight(1); } if (ui.btn(W / 2 - 120, 456, 116, 40, "Menu", false, 16)) menu = true; if (ui.btn(W / 2 + 4, 456, 116, 40, "Quit", false, 16)) quit = true;
    }
    void menus() {
        if (!menu) return; const float W = fi.W, X = W / 2 - 170, Y = 170; ui.rect(0, 0, W, 720, HEX(0x04070a, .55f)); ui.panel(X, Y, 340, 372); ui.text(W / 2, Y + 26, "Menu", 28, INK, 1, 1); ui.text(X + 30, Y + 86, "Volume", 17, DIMC); vol = ui.slider(X + 120, Y + 81, 188, vol, 1, drag); if (ui.btn(X + 30, Y + 124, 280, 44, isFull ? "Window" : "Full screen")) wantFull = true; if (ui.btn(X + 30, Y + 178, 280, 44, sure ? "Really? This forgets everything" : "Start over", false, sure ? 15.f : 17.f)) { if (sure) startOver(); else sure = true; } if (ui.btn(X + 30, Y + 232, 280, 44, "Quit")) { save(); quit = true; } if (ui.btn(X + 30, Y + 300, 280, 48, "Back", true)) { menu = sure = false; save(); }
    }
    // one frame. W, H: the window in pixels, and the mouse too
    void update(float dt, float W, float H) {
        time += dt; stT += dt; pickT += dt; const float S = H / 720, rx = in.mx, ry = in.my; in.mx /= S; in.my /= S; fi.clear(); fi.W = W / S; fi.H = 720; w.lamps.clear(); w.time = time; w.dt = dt; const bool was = ui.over; ui.begin(&fi.ui, r ? &r->font : 0, &in, fi.W, S); if (a) a->vol = vol;
        if (in.hit[VK_ESCAPE]) { if (menu) { menu = sure = false; } else if (st == JOB) hangUp(); else if (card >= 0) card = -1; else if (st == TABLE || st == TITLE) menu = true; }
        zoom = approach(zoom, st == JOB ? 1.f : 0.f, dt / 1.45f); if (st != JOB && zoom <= 0) cur = -1; callT -= dt; if (st == TABLE && zoom <= 0) { ringNext(); const int q = ringing(); if (q >= 0) { const double c0 = fmod(time - dt, 2.9), c1 = fmod(time, 2.9); if (c1 < c0 && !menu) play(S_PHONE, .28f); } } if (st == EVENT && city.vanAt >= 0) city.vanAt = tmin(city.vanAt + dt * 17, city.vanLen()); sites(dt);
        ui.over = was; camera(W / H); ui.over = false;   // the mouse is on a panel if it was on one a moment ago
        if (cur >= 0) { Job& j = *city.site[cur].job; if (st == JOB && zoom >= .97f && !menu) { if (wonT < 0) { if (in.hit['Z'] || in.hit[VK_BACK]) j.undo(); if (in.hit['R']) j.restart(); const bool block = !w.pointing; const bool lh = in.lh; if (block) in.lh = in.rh = false; j.input(w); in.lh = lh; } } w.pointing = w.pointing && zoom > .97f && wonT < 0; j.tick(w); if (st == JOB) { armed |= !j.solved(); if (armed && wonT < 0 && j.solved() && j.settled()) { wonT = 0; armed = false; setDone(cur); play(S_WIN, .5f); save(); } if (wonT >= 0) wonT += dt; } }
        const float e = ease(); city.draw(w, cur, cur >= 0 ? e : 0, (float)time); if (e < .5f) things(); lampsOut();
        if (r) { if (!menu) { title(); pins(); callCard(); hud(); table(); event(); } else { fi.ui.clear(); menus(); } } if (ui.clicked) play(S_CLICK, .35f);
        fi.tilt = menu ? 1.f : 0; fi.fade = st == TITLE ? 1 - smooth(0, .9f, stT) : 0; saveT += dt; if (saveT > 20) { saveT = 0; if (st == JOB) save(); }
        in.mx = rx; in.my = ry; memset(in.hit, 0, sizeof in.hit); in.lh = in.rh = false; in.wheel = 0;
    }
};
