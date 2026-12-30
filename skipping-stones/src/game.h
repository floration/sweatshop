// game.h - walking, picking up, throwing, watching.
#pragma once
#include "world.h"
#include "bucket.h"
#include "flight.h"
#include "arm.h"
#include "audio.h"
#include "life.h"
#include "ui.h"
#include "../ggs/ubxsky.h"

struct MouseEv { double t; int dx, dy, btn, key; };   // btn: 1 left down, 2 left up, 4 right down, 8 right up. key: 1 back, 2 forward, 3 left, minus when it comes up
struct Input { bool key[256] = {}, hit[256] = {}, lhit = false; float mx = 0, my = 0; int wheel = 0; std::vector<MouseEv> ev; void next() { memset(hit, 0, sizeof hit); lhit = false; wheel = 0; ev.clear(); } void clear() { memset(key, 0, sizeof key); ev.clear(); } };
struct Best { int skips = 0; float dist = 0; int kind = 0; };
struct Settings { float mouse = 1, reach = 1, line = 1, volume = .8f, fov = 62, scale = 1; int guide = 0, wind = 1, light = 0, vsync = 1, full = 0, learned = 0, thrown = 0; std::vector<Best> book; };
enum { MODE_PAUSE, MODE_PLAY, MODE_BOOK };
struct Drop { vec3 p, v; float size, age; };
struct Shove { float t, x, z, n; };
// How the water gives way under a stone is already in the force on it. Its waves therefore reach the lake when it has left the spot (or after
// .06 s): otherwise it would ride on the wave it is just making.
struct Fly { int shape; Mesh m; Flight f; size_t heard = 0; bool plunked = false, told = false; std::vector<Shove> shove; };
struct SkyJob { std::thread th; std::atomic<bool> stop{ false }, ready{ false }; std::vector<float> rgb; UbxLight light; vec3 sun; int which = -1; };

struct Game {
    Input in; Settings set; int mode = MODE_PAUSE; bool started = false, wantQuit = false, wantFull = false; std::string saveDir; Waves waves; Ripples rings; double simT = 0; float acc = 0; int tickN = 0;
    vec3 p = V(0, 0, 5.2f), vel = V(0, 0, 0); float yaw = 0, pitch = -.30f, eye = 1.62f, walked = 0, bob = 0, ty = .6f, clock = 0; int looked = -1; std::vector<int> pouch; int held = 0; Mesh handMesh; int handShape = -1; float grip = 16, gripNow = 16, handIn = 0; quat turn = Q(0, 0, 0, 1); bool turning = false; float nearK = 0;
    ArmLine arm; std::vector<TraceP> trace; bool tracing = false; vec3 handOff = V(0, 0, 0); std::vector<TraceP> lastTrace; float lastA = 0;
    std::vector<Fly> fly; int watch = -1; float watchFor = 0; bool follow = false; float nudged = 0; double still = -1; int tally = 0; float tallyA = 0, tallyHold = 0; std::vector<Drop> drops; SkyJob job; vec3 sun = V(.5f, .5f, -.7f), sunCol = V(1, 1, 1); float sunI = 4.2f; Best lastBest; Ui ui; int hot = -1; Swing lastSwing;
    // the body in a throw: weight back, a step, the hips round. The eyes go along with it
    Body body, lastBody; double letGo = 0; bool sDown = false, lockKeys = false, keeping = false; float bLean = 0, bStep = 0, bTurn = 0, bHold = 0, footIn = -1, bodyShow = 0; Bucket bk; int lookedB = -1; std::vector<int> kept; vec3 bkP0 = V(0, 0, 0); quat bkQ0 = Q(0, 0, 0, 1); float bkGo = 1; vec3 velWas = V(0, 0, 0);

    // ---- keeping
    void save() { if (FILE* f = fopen((saveDir + "stones.sav").c_str(), "w")) { fprintf(f, "mouse %g\nreach %g\nline %g\nvolume %g\nfov %g\nscale %g\nguide %d\nwind %d\nlight %d\nvsync %d\nfull %d\nlearned %d\nthrown %d\n", set.mouse, set.reach, set.line, set.volume, set.fov, set.scale, set.guide, set.wind, set.light, set.vsync, set.full, set.learned, set.thrown); for (Best& b : set.book) fprintf(f, "throw %d,%g,%d\n", b.skips, b.dist, b.kind); for (int s : pouch) fprintf(f, "pouch %d\n", s); for (InBucket& b : bk.in) fprintf(f, "keep %d\n", b.shape); fclose(f); } }
    void load() {
        FILE* f = fopen((saveDir + "stones.sav").c_str(), "r"); if (!f) return; char k[64], v[128]; while (fscanf(f, "%63s %127s", k, v) == 2) { std::string s = k; float x = (float)atof(v); int n = atoi(v); if (s == "mouse") set.mouse = clampf(x, .1f, 5); else if (s == "reach") set.reach = clampf(x, .2f, 4); else if (s == "line") set.line = clampf(x, .5f, 1.6f); else if (s == "volume") set.volume = clampf(x, 0, 1); else if (s == "fov") set.fov = clampf(x, 45, 85); else if (s == "scale") set.scale = clampf(x, .5f, 1.5f); else if (s == "guide") set.guide = clampi(n, 0, 2); else if (s == "wind") set.wind = clampi(n, 0, 2); else if (s == "light") set.light = clampi(n, 0, 2); else if (s == "vsync") set.vsync = n != 0; else if (s == "full") set.full = n != 0; else if (s == "learned") set.learned = tmax(0, n); else if (s == "thrown") set.thrown = tmax(0, n); else if (s == "pouch") { if (n >= 0 && n < World::ALL && pouch.size() < 6) pouch.push_back(n); } else if (s == "keep") { if (n >= 0 && n < World::ALL) kept.push_back(n); } else if (s == "throw") { Best b; if (sscanf(v, "%d,%f,%d", &b.skips, &b.dist, &b.kind) == 3) { b.kind = clampi(b.kind, 0, NKIND - 1); set.book.push_back(b); } } } fclose(f);
    }
    // ---- weather
    void setWind(int k) { static const float S[3] = { .35f, 2.4f, 6.f }; set.wind = clampi(k, 0, 2); waves.setWind(S[set.wind], .55f); A.wind = S[set.wind]; }
    void askLight(int k) {
        if (job.th.joinable()) { job.stop = true; job.th.join(); } job.stop = false; job.ready = false; job.which = set.light = clampi(k, 0, 2); static const float AZ[3] = { 42, 118, -36 }, EL[3] = { 23, 52, 7 }; int w = job.which; job.th = std::thread([this, w] { SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_LOWEST); float u[UX_N]; memcpy(u, UBX_PRESETS[w == 2 ? 1 : 0].v, sizeof u); u[UX_AZ] = AZ[w]; u[UX_EL] = EL[w]; if (ubxBake(u, Renderer::SKYW, Renderer::SKYW / 2, 8, job.stop, job.rgb, job.light)) job.ready = true; }); float a = AZ[w] * PI / 180, e = EL[w] * PI / 180; job.sun = V(sinf(a) * cosf(e), sinf(e), -cosf(a) * cosf(e));
    }
    void takeLight(bool wait) {
        if (!job.th.joinable()) return; if (!wait && !job.ready) return; job.th.join(); if (!job.ready) return; job.ready = false; sun = job.sun; sunCol = V(job.light.sun[0], job.light.sun[1], job.light.sun[2]); sunI = 4.2f * job.light.strength; float top = 0; double sum = 0; for (float x : job.rgb) { top = tmax(top, x); sum += x; } FrameDesc f; light(f); R.setSky(job.rgb, f); LOG("light %d: sun %.2f %.2f %.2f strength %.2f, sky mean %.3f top %.1f", job.which, sunCol.x, sunCol.y, sunCol.z, job.light.strength, sum / job.rgb.size(), top);
    }
    void light(FrameDesc& f) { f.cam = V(0, 1, 0); f.r = V(1, 0, 0); f.u = V(0, 1, 0); f.f = V(0, 0, -1); f.sun = sun; f.sunCol = sunCol; f.sunI = sunI; f.cloud = set.wind == 0 ? .30f : set.wind == 1 ? .45f : .70f; f.hazeK = set.light == 0 ? 1.25f : set.light == 1 ? .8f : 1.3f; f.exposure = set.light == 0 ? 1.45f : set.light == 1 ? 1.15f : 2.1f; f.time = clock; f.lake = &waves; f.lakeTime = simT; }
    void begin() { p.y = WD.land(p.x, p.z); rings.init([](float x, float z) { return WD.solid(x, z); }); setWind(set.wind); L.rings = &rings; L.lake = &waves; L.splash = [this](vec3 at, vec3 v, float k, int n) { splash(at, v, k, n); }; L.make(); bk.make(); bk.p.y = WD.land(bk.p.x, bk.p.z) + .012f; bk.R = World::lie(WD.slope(bk.p.x, bk.p.z), bk.yaw); fillKept(); hold(); }
    void fillKept() { for (size_t i = 0; i < kept.size(); i++) if (!bk.settle(kept[i], (u32)bk.in.size())) LOG("PROBLEM: a stone did not fit back into the bucket"); kept.clear(); }

    Wet water(float x, float z, double t) const { Wet a = waves.waves(x, z, t), b = rings.sample(x, z); a.h += b.h; a.v += b.v; return a; }
    void axes(vec3& r, vec3& u, vec3& f) const { f = V(sinf(yaw) * cosf(pitch), sinf(pitch), -cosf(yaw) * cosf(pitch)); r = V(cosf(yaw), 0, sinf(yaw)); u = cross(r, f); }
    vec3 bodyOff() const { float s = smooth(0, 1, bStep), l = smooth(0, 1, bLean); return V(sinf(yaw), 0, -cosf(yaw)) * (.42f * s - .13f * l) + V(0, -.07f * s - .05f * l, 0); }
    vec3 head() const { return p + bodyOff() + V(0, eye + sinf(bob * PI) * .018f * clampf(len(vel), 0, 1.5f), 0); }

    // ---- stones in the hand and in the pouch
    void grab(int i) { if (i < 0 || pouch.size() >= 6) return; const Loose l = WD.loose[i]; const Shape& s = WD.shape[l.shape]; A.pick(ROCK[s.rock].pitch, s.radius); if (l.p.y < 0) rings.push(l.p.x, l.p.z, 1.5f); WD.loose.erase(WD.loose.begin() + i); looked = -1; pouch.insert(pouch.begin() + tmin((size_t)held, pouch.size()), l.shape); hold(); }
    void hold() { held = clampi(held, 0, tmax(0, (int)pouch.size() - 1)); int s = pouch.empty() ? -1 : pouch[held]; if (s != handShape && s >= 0) handMesh = WD.inHand(WD.shape[s]); handShape = s; handIn = 0; turn = Q(0, 0, 0, 1); }
    void lay() { if (handShape < 0) return; vec3 f = V(sinf(yaw), 0, -cosf(yaw)); const Shape& s = WD.shape[handShape]; Loose l; l.shape = handShape; vec3 q = p + f * .8f; l.p = V(q.x, WD.solid(q.x, q.z) + s.half.y * .8f, q.z); l.q = qfrom(World::lie(WD.slope(q.x, q.z), rnd(0, TAU))); l.wet = l.p.y < .02f; if (l.p.y < -.02f) { float k = powf(s.mass, .6f); rings.push(q.x, q.z, 90 * k); splash(V(q.x, 0, q.z), V(0, 0, 0), clampf(.3f + k, .3f, 1), 8 + (int)(30 * k)); A.plunk(V(q.x, 0, q.z), s.radius, 2, s.mass); } WD.loose.push_back(l); A.knock(l.p, ROCK[s.rock].pitch, s.radius, .8f); pouch.erase(pouch.begin() + held); hold(); }
    // ---- the bucket
    Xf bucketNow() const { if (bkGo >= 1) return bk.xf(); float t = smooth(0, 1, bkGo); quat a = bkQ0, b = qfrom(bk.R); if (a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w < 0) b = Q(-b.x, -b.y, -b.z, -b.w); return X(qmat(qnorm(Q(lerpf(a.x, b.x, t), lerpf(a.y, b.y, t), lerpf(a.z, b.z, t), lerpf(a.w, b.w, t)))), mix(bkP0, bk.p, t) + V(0, .10f * sinf(PI * t), 0)); }
    bool bucketNear() const { return bk.carried || len(V(bk.p.x - p.x, 0, bk.p.z - p.z)) < 1.9f; }
    void bucketMove() { Xf a = bucketNow(); bkP0 = a.t; bkQ0 = qfrom(a.R); bkGo = 0; }
    void bucketKey() {   // take it along, or set it down where it can stand
        if (!bk.carried) { if (!bucketNear()) return; bucketMove(); bk.carried = true; bk.sw = bk.swV = V(0, 0, 0); A.wire(bk.p, 1); A.hollow(bk.p, .35f, clampf(bk.kg / 12, 0, 1)); return; }
        static const float WAY[7][2] = { { -.65f, .66f }, { -1.2f, .62f }, { -.2f, .8f }, { .6f, .7f }, { -2.f, .65f }, { 2.f, .65f }, { 3.1f, .7f } }; for (auto& q : WAY) {
            float a = yaw + q[0], x = p.x + sinf(a) * q[1], z = p.z - cosf(a) * q[1], lo = 1e9f, hi = -1e9f; for (int i = 0; i < 8; i++) { float h = WD.solid(x + cosf(i * PI / 4) * .14f, z + sinf(i * PI / 4) * .14f); lo = tmin(lo, h); hi = tmax(hi, h); } if (WD.solid(x, z) < .02f || hi - lo > .11f || fabsf(WD.solid(x, z) - p.y) > .4f) continue;
            bucketMove(); bk.carried = false; bk.yaw = -yaw; bk.p = V(x, (lo + hi) * .5f + .012f, z); bk.R = World::lie(WD.slope(x, z), bk.yaw); A.hollow(bk.p, .9f, clampf(bk.kg / 12, 0, 1)); A.wire(bk.p, .8f); for (int i = 0; i < tmin(4, (int)bk.in.size()); i++) { const Shape& s = WD.shape[bk.in[i].shape]; A.knock(bk.p, ROCK[s.rock].pitch, s.radius, .5f); } return; }
    }
    void keep() {   // the stone in the hand goes into the bucket
        if (handShape < 0 || !bucketNear()) return; const Shape& s = WD.shape[handShape]; bool bare = bk.in.size() < 5; if (!bk.settle(handShape, (u32)bk.in.size())) { A.knock(bucketNow().t, ROCK[s.rock].pitch, s.radius, .4f); return; }   // full: it only clacks against the others
        vec3 at = bucketNow() * bk.in.back().p; if (bare) A.hollow(at, .7f, 0); A.knock(at, ROCK[s.rock].pitch, s.radius, bare ? .9f : 1.6f); pouch.erase(pouch.begin() + held); hold(); if (keeping) save();
    }
    // What the crosshair is on: the first stone the line of sight goes through, or else the closest one beside it.
    // tap: what it was on when the button went down
    int lookedP = -1, tapL = -1, tapB = -1, tapP = -1; double tapT = 0; static constexpr float REACH = 3.2f;
    void aim(vec3 f) {
        looked = lookedB = lookedP = -1; if (mode != MODE_PLAY || tracing || turning || (watch >= 0 && follow)) return; lookedB = bucketRay(f); if (lookedB >= 0) return; vec3 h = head(); float best = 1e9f;
        auto test = [&](vec3 c, vec3 half, float r, float extra, auto local) { vec3 d = c - h; float l = len(d), al = dot(d, f); if (l > REACH || al <= 0) return 1e9f; float off = len(d - f * al); if (off > r + .055f * l) return 1e9f; vec3 a = local(-d), b = local(f); a = V(a.x / half.x, a.y / half.y, a.z / half.z); b = V(b.x / half.x, b.y / half.y, b.z / half.z); float A_ = dot(b, b), B_ = dot(a, b), D_ = B_ * B_ - A_ * (dot(a, a) - 1); if (D_ >= 0) return (-B_ - sqrtf(D_)) / A_ - 100; float gap = tmax(0.f, off - r * .7f) / l; return gap < .045f ? gap + extra : 1e9f; };
        for (size_t i = 0; i < WD.loose.size(); i++) { const Loose& q = WD.loose[i]; if (fabsf(q.p.x - h.x) > REACH || fabsf(q.p.z - h.z) > REACH) continue; const Shape& s = WD.shape[q.shape]; float v = test(q.p, s.half, s.radius, 0, [&](vec3 x) { return tmul(qmat(q.q), x); }); if (v < best) { best = v; looked = (int)i; } }
        int x0 = (int)floorf(h.x - REACH), z0 = (int)floorf(h.z - REACH); for (int j = 0; j < 8; j++) for (int i = 0; i < 8; i++) { float x = x0 + i + .5f, z = z0 + j + .5f; if (x < -47 || z < -12 || x > World::CX - 47 || z > World::CZ - 12) continue; for (int k : WD.cell[World::cellOf(x, z)]) { const World::Pebble& q = WD.peb[k]; if (q.gone) continue; const Shape& s = WD.shape[q.shape]; float g = 1 / WD.grown[q.shape]; const Inst& n = q.in; float v = test(q.p(), s.half, s.radius, .010f, [&](vec3 x) { return V(n.r0[0] * x.x + n.r1[0] * x.y + n.r2[0] * x.z, n.r0[1] * x.x + n.r1[1] * x.y + n.r2[1] * x.z, n.r0[2] * x.x + n.r1[2] * x.y + n.r2[2] * x.z) * g; }); if (v < best) { best = v; lookedP = k; looked = -1; } } }
    }
    bool onStone() const { return looked >= 0 || lookedB >= 0 || lookedP >= 0; }
    void takeLooked() {
        if (lookedP >= 0 && pouch.size() < 6) { vec3 at = WD.peb[lookedP].p(); int s = WD.takePebble(lookedP); lookedP = -1; A.pick(ROCK[WD.shape[s].rock].pitch, WD.shape[s].radius); if (at.y < 0) rings.push(at.x, at.z, 1.5f); pouch.insert(pouch.begin() + tmin((size_t)held, pouch.size()), s); hold(); return; }
        if (lookedB < 0) { grab(looked); return; } if (pouch.size() >= 6) return; int s = bk.take(lookedB); lookedB = -1; A.pick(ROCK[WD.shape[s].rock].pitch, WD.shape[s].radius); if (!bk.in.empty()) A.knock(bk.p, 1, .04f, .5f); pouch.insert(pouch.begin() + tmin((size_t)held, pouch.size()), s); hold(); if (keeping) save(); }
    void bucketTick(float dt) {
        bkGo = tmin(1.f, bkGo + dt * 3.2f); bk.bail += ((bk.carried ? PI * .5f : -.65f) - bk.bail) * (1 - expf(-dt * 9)); if (bk.carried) {
            vec3 acc_ = (vel - velWas) * (1 / tmax(dt, 1e-4f)); int n = (int)ceilf(dt / .004f); float h = dt / n; for (int i = 0; i < n; i++) { bk.swV += (bk.sw * -24.f - bk.swV * 2.6f - acc_ * .9f) * h; bk.sw += bk.swV * h; } float l = len(bk.sw); if (l > .35f) bk.sw = bk.sw * (.35f / l);
            vec3 f = V(sinf(yaw), 0, -cosf(yaw)), r = V(cosf(yaw), 0, sinf(yaw)), up = norm(V(-bk.sw.x, 1, -bk.sw.z)), ax = cross(V(0, 1, 0), up); float s = len(ax); bk.R = (s > 1e-5f ? rotAxis(ax * (1 / s), asinf(clampf(s, 0, 1))) : ident()) * rotY(PI * .5f - yaw); vec3 grip_ = p + V(bodyOff().x, 0, bodyOff().z) - r * .37f + f * .16f + V(0, Bucket::EAR + Bucket::BAIL + .05f + .15f * clampf((eye - .92f) / .7f, 0, 1) + fabsf(sinf(bob * PI)) * .008f, 0); bk.p = grip_ - bk.R * V(0, Bucket::EAR + Bucket::BAIL, 0); }
        else for (Loose& l : WD.loose) { float x = l.p.x - bk.p.x, z = l.p.z - bk.p.z, d = sqrtf(x * x + z * z), k = .145f + WD.shape[l.shape].radius; if (d < k && l.p.y < bk.p.y + .3f) { if (d < 1e-3f) { x = 1; d = 1; } l.p.x = bk.p.x + x / d * k; l.p.z = bk.p.z + z / d * k; l.p.y = WD.solid(l.p.x, l.p.z) + WD.shape[l.shape].half.y * .8f; } }   // whatever lay there is pushed aside
        velWas = vel;
    }
    int bucketRay(vec3 f) const {   // the stone in the bucket that is looked at, through the opening
        if (bk.in.empty() || bkGo < 1) return -1; Xf x = bk.xf(); vec3 o = inv(x, head()), d = tmul(x.R, f); if (o.y < Bucket::TALL || d.y > -.05f) return -1; float t = (Bucket::TALL - o.y) / d.y; vec3 h = o + d * t; if (t > 2.4f || h.x * h.x + h.z * h.z > Bucket::R1 * Bucket::R1) return -1; int b = -1; float best = 1e9f;
        for (size_t i = 0; i < bk.in.size(); i++) { vec3 e = WD.shape[bk.in[i].shape].half; mat3 m = qmat(bk.in[i].q); vec3 a = tmul(m, o - bk.in[i].p), c = tmul(m, d); a = V(a.x / e.x, a.y / e.y, a.z / e.z); c = V(c.x / e.x, c.y / e.y, c.z / e.z); float A_ = dot(c, c), B_ = dot(a, c), D_ = B_ * B_ - A_ * (dot(a, a) - 1); if (D_ < 0) continue; float q = (-B_ - sqrtf(D_)) / A_; if (q > 0 && q < best) { best = q; b = (int)i; } } return b;
    }
    void toss(const Swing& w) {
        const Shape& s = WD.shape[handShape]; Fly y; y.shape = handShape; y.m = handMesh; float a = yaw + w.right * PI / 180, d = w.down * PI / 180; vec3 dir = V(sinf(a) * cosf(d), -sinf(d), -cosf(a) * cosf(d)), r = V(cosf(yaw), 0, sinf(yaw)), f = V(sinf(yaw), 0, -cosf(yaw)), at = p + f * (.45f + w.fwd) + r * .30f; at.y = tmax(p.y + eye * .54f, .32f); vec3 wd = V(sinf(waves.windDir), 0, -cosf(waves.windDir)) * (waves.wind * .6f);
        y.f.launch(&s, at, dir * w.speed, w.tilt * PI / 180, w.roll * PI / 180, w.spin, w.wobble, wd); fly.push_back(y); watch = (int)fly.size() - 1; watchFor = 0; follow = true; nudged = 0; tally = 0; tallyA = 0; tallyHold = 0; lastSwing = w; set.thrown++; A.whoosh(w.speed); pouch.erase(pouch.begin() + held); hold(); LOG("throw: %s %.0f g, %.1f m/s, spin %.0f, down %.1f, tilt %.1f, roll %.1f, wobble %.1f, right %.1f (err %.4f, uneven %.3f, shake %.4f, rough %.2f, back %.2f step %.2f hips %.2f, body %.2f)", KIND[s.kind].name, s.mass * 1000, w.speed, w.spin, w.down, w.tilt, w.roll, w.wobble, w.right, w.err, w.uneven, w.shake, w.rough, w.load, w.step, w.turn, w.drive);
    }
    void splash(vec3 at, vec3 v, float k, int n) { for (int i = 0; i < n && drops.size() < 2500; i++) { Drop d; float a = rnd(0, TAU), o = rnd(.2f, 1); vec3 dir = norm(V(v.x, 0, v.z)); d.p = V(at.x + cosf(a) * .03f, .01f, at.z + sinf(a) * .03f); d.v = V(cosf(a) * o * .8f * k, rnd(.5f, 2.3f) * k, sinf(a) * o * .8f * k) + dir * (rnd(0, .28f) * len(v)); d.size = rnd(.0018f, .0055f) * (.7f + .4f * k); d.age = 0; drops.push_back(d); } }

    // ---- legs in the water. Water piles up in front of a shin that moves and falls in behind it, about as high as the speed allows; the foot
    // that swings goes twice as fast as the body, the other one stands. That makes a bow wave and a wake without either being drawn.
    vec3 legWas[2] = {}; bool legIn[2] = {}; bool bkIn = false; vec3 bkWas = V(0, 0, 0);
    void wade() {
        float v = len(V(vel.x, 0, vel.z)), deep = -p.y; vec3 r = V(cosf(yaw), 0, sinf(yaw)), d = v > .05f ? V(vel.x, 0, vel.z) * (1 / v) : V(sinf(yaw), 0, -cosf(yaw)), b = V(bodyOff().x, 0, bodyOff().z); int n = (int)floorf(bob); float u = bob - n, go = smooth(.05f, .6f, v);
        for (int k = 0; k < 2; k++) {
            bool swing = (n & 1) == k; float s = lerpf(-.34f, .34f, u) * (swing ? 1 : -1) * go, lift = swing ? .10f * sinf(PI * u) * go : 0, under = tmax(0.f, deep - lift), up = clampf(under / .95f, 0, 1); vec3 q = p + b * (k ? .3f : 1.f) + r * (k ? -.11f : .11f) + d * (s * (1 - up)); bool in_ = under > .015f && WD.solid(q.x, q.z) < -.01f;
            if (in_) { vec3 w = legIn[k] ? (q - legWas[k]) * 60.f : V(0, 0, 0); w.y = 0; float f = len(w); if (f > 6) f = 0; if (f > .08f) { vec3 e = w * (1 / len(w)); float N = tmin(46.f, 11 * f * f + 3 * f) * smooth(0, .16f, under), a = .075f + .03f * up; rings.push(q.x + e.x * a, q.z + e.z * a, N); rings.push(q.x - e.x * a, q.z - e.z * a, -N * .6f); if (f > 2.6f && rnd() < (f - 2.2f) * .30f) splash(V(q.x + e.x * .06f, 0, q.z + e.z * .06f), w * .5f, clampf(f * .16f, .3f, .9f), 2); } }
            else if (legIn[k] && deep > .02f) rings.push(q.x, q.z, -5); if (in_ && !legIn[k]) { rings.push(q.x, q.z, 9 + 5 * v); splash(V(q.x, 0, q.z), d * v, clampf(.25f + .13f * v, .25f, .9f), 4 + (int)(v * 4)); } legIn[k] = in_; legWas[k] = q; }
        if (deep > .75f && v > .1f) { float N = tmin(60.f, 26 * v * v + 8 * v) * smooth(.68f, .9f, deep); rings.push(p.x + d.x * .15f, p.z + d.z * .15f, N); rings.push(p.x - d.x * .15f, p.z - d.z * .15f, -N * .6f); }
        vec3 c = bk.p; bool in_ = bk.carried && c.y < -.01f && WD.solid(c.x, c.z) < -.02f; if (in_) { vec3 w = bkIn ? (c - bkWas) * 60.f : V(0, 0, 0); w.y = 0; float f = tmin(3.f, len(w)); if (f > .08f) { vec3 e = norm(w); float N = tmin(26.f, 9 * f * f + 2 * f) * smooth(0, .12f, -c.y); rings.push(c.x + e.x * .13f, c.z + e.z * .13f, N); rings.push(c.x - e.x * .13f, c.z - e.z * .13f, -N * .85f); } if (!bkIn) rings.push(c.x, c.z, 30); } bkIn = in_; bkWas = c;
    }
    // ---- 120 times a second
    void tick() {
        const float dt = 1 / 120.f; auto W_ = [this](float x, float z, double t) { return water(x, z, t); }; auto gd = [](float x, float z) { return WD.solid(x, z); };
        for (Fly& y : fly) {
            Flight& f = y.f; if (f.done) continue; const Shape& s = WD.shape[y.shape]; const Rock& r = ROCK[s.rock];
            if (f.sunk && f.x.y < -.45f && r.density > 1000) {   // nothing left to find out: it sinks to the bed and lies down there
                f.t += dt; f.v = f.v * (1 - 1.8f * dt); f.v.y += (-1.05f - f.v.y) * dt * 3; f.x += f.v * dt; float g = gd(f.x.x, f.x.z) + s.half.y * .7f; if (f.x.y < g) { f.x.y = g; f.q = qfrom(World::lie(WD.slope(f.x.x, f.x.z), rnd(0, TAU))); f.done = true; } y.shove.clear(); continue; }
            if (y.plunked && r.density < 1000 && f.t > y.f.hits.back().t + 5) { f.done = true; continue; }
            f.tick(W_, gd, simT); float deep = tmax(0.f, -f.x.y); float n = clampf(f.pushN * expf(-deep / .06f), -60, 180); if (fabsf(n) > .002f) y.shove.push_back({ f.t, f.pushAt.x, f.pushAt.z, n });
            while (y.heard < f.hits.size() && (y.heard + 1 < f.hits.size() || !f.touching || f.t - f.hits[y.heard].t > .02f)) { Hit& h = f.hits[y.heard++]; if (h.speed > 1.6f && !y.plunked) { A.skip(h.x, r.pitch, s.radius, h.speed, h.force, s.mass); splash(h.x, f.v, clampf(.35f + h.down * .22f + s.mass, .3f, 1.5f), 10 + (int)(h.speed * .8f + s.mass * 40)); L.scare(h.x, 3.5f); } }
            if (!y.plunked && !f.hits.empty() && (f.sunk || (f.touching && len(f.v) < 2.2f) || (f.touching && f.x.y < -.05f))) { y.plunked = true; float down = tmax(1.f, f.hits.back().down + len(f.v) * .3f); A.plunk(f.x, s.radius, down, s.mass); splash(f.x, f.v * .3f, clampf(.5f + s.mass * 1.5f + down * .08f, .5f, 1.8f), 26 + (int)(s.mass * 90)); L.scare(f.x, clampf(4 + s.mass * 8, 4, 9)); }
            if (f.knock > 1.5f && f.x.y > -.1f) L.scare(f.x, 5); if (f.knock > .25f) { if (f.x.y > -.05f) A.knock(f.knockAt, r.pitch, s.radius, f.knock); else if (f.knock > .5f) A.knock(f.knockAt, r.pitch * .5f, s.radius, f.knock * .15f); }
        }
        if (++tickN & 1) { for (Fly& y : fly) { size_t k = 0; bool free_ = !y.f.touching || y.f.done; while (k < y.shove.size() && (free_ || y.f.t - y.shove[k].t > .06f)) { const Shove& s = y.shove[k++]; rings.push(s.x, s.z, s.n); } y.shove.erase(y.shove.begin(), y.shove.begin() + k); } wade(); L.press(); rings.step(); }
        for (size_t i = 0; i < drops.size(); ) { Drop& d = drops[i]; d.v.y -= 9.81f * dt; d.v *= 1 - .6f * dt; d.p += d.v * dt; d.age += dt; bool end = d.p.y < 0 && d.v.y < 0; if (end && d.size > .004f && rnd() < .5f) rings.push(d.p.x, d.p.z, d.size * rnd(2, 9)); if (end && rnd() < .05f) A.drop(d.p, d.size * 200); if (end || d.age > 3) { d = drops.back(); drops.pop_back(); } else i++; }
        simT += dt;
    }
    void told(Fly& y) {   // the throw is over: into the notebook
        y.told = true; const Shape& s = WD.shape[y.shape]; Best b; b.skips = y.f.skips; b.dist = y.f.dist; b.kind = s.kind; lastBest = b; LOG("  %d skips, %.1f m", b.skips, b.dist); if (b.skips >= 4) set.learned++; if (b.skips > 0) { set.book.push_back(b); std::stable_sort(set.book.begin(), set.book.end(), [](const Best& a, const Best& c) { return a.skips != c.skips ? a.skips > c.skips : a.dist > c.dist; }); if (set.book.size() > 40) { size_t far = 0; for (size_t i = 1; i < set.book.size(); i++) if (set.book[i].dist > set.book[far].dist) far = i; set.book.erase(set.book.begin() + (far == set.book.size() - 1 ? set.book.size() - 2 : set.book.size() - 1)); } }
    }

    // ---- once a frame
    void mouse() {
        nudged *= .96f; const float K = .0021f * set.mouse * (ty / tanf(set.fov * PI / 360)); for (const MouseEv& e : in.ev) {
            if (e.key == 1) { sDown = true; if (tracing) { body = Body(); body.back = e.t; footIn = -1; A.cloth(.6f); } }   // leaning back again starts the body over
            if (e.key == -1) { sDown = false; if (tracing && body.back >= 0 && body.step < 0) body.backEnd = e.t; }
            if (e.key == 2 && tracing && (body.step < 0 || e.t - body.step > .5)) { body.step = e.t; footIn = .20f; A.cloth(1); }
            if (e.key == 3 && tracing && (body.turn < 0 || e.t - body.turn > .5)) { body.turn = e.t; A.cloth(.8f); }
            if (e.dx || e.dy) { if (tracing) { float k = set.reach / 1800; TraceP q = trace.back(); q.t = e.t; q.x -= e.dx * k; q.y -= e.dy * k; trace.push_back(q); }
                else if (turning) { turn = qnorm(qaxis(V(0, 1, 0), e.dx * .008f) * qaxis(V(1, 0, 0), e.dy * .008f) * turn); }
                else if (e.t < still) {}   // the hand is still swinging out after a throw: that is not looking around
                else { nudged += fabsf((float)e.dx) + fabsf((float)e.dy); if (follow && nudged > 25) follow = false; if (!follow) { yaw += e.dx * K; pitch = clampf(pitch - e.dy * K, -1.45f, 1.35f); } } }
            if (e.btn & 1) { if (handShape >= 0) { if (!turning) { const Shape& s = WD.shape[handShape]; arm.lay(s.mass); tapL = looked; tapB = lookedB; tapP = lookedP; tapT = e.t; trace.clear(); trace.push_back({ e.t, 0, 0 }); tracing = true; follow = false; body = Body(); if (sDown) body.back = e.t; bHold = 0; footIn = -1; } } else takeLooked(); }
            if ((e.btn & 2) && tracing) { trace.push_back({ e.t, trace.back().x, trace.back().y }); tracing = false; Swing w = arm.judge(trace, WD.shape[handShape].mass, grip, body);
                if (!w.ok && e.t - tapT < .35 && fabsf(trace.back().x) + fabsf(trace.back().y) < .15f && (tapL >= 0 || tapB >= 0 || tapP >= 0)) { looked = tapL; lookedB = tapB; lookedP = tapP; takeLooked(); continue; }   // a short click on a stone was no throw: it picks the stone up
                lastTrace = trace; lastA = 1; still = e.t + .45; lockKeys = true; lastBody = body; letGo = e.t; if (w.ok) { bHold = 1.1f; bodyShow = 2.8f; toss(w); } }
            if (e.btn & 4) { if (tracing) { tracing = false; lockKeys = true; } else if (handShape >= 0) turning = true; } if (e.btn & 8) turning = false;
        }
    }
    void walk(float dt) {
        float s = sinf(yaw), c = cosf(yaw); vec3 w = V(0, 0, 0); if (lockKeys && !tracing) { lockKeys = false; for (int k : { (int)'W', (int)'A', (int)'S', (int)'D', VK_UP, VK_DOWN, VK_LEFT, VK_RIGHT }) if (in.key[k]) lockKeys = true; }   // the keys of the throw don't walk until they were let go
        if (!tracing && !lockKeys) { if (in.key['W'] || in.key[VK_UP]) w += V(s, 0, -c); if (in.key['S'] || in.key[VK_DOWN]) w -= V(s, 0, -c); if (in.key['D'] || in.key[VK_RIGHT]) w += V(c, 0, s); if (in.key['A'] || in.key[VK_LEFT]) w -= V(c, 0, s); }
        float deep = tmax(0.f, -p.y); bool low = in.key[VK_CONTROL] || in.key['C']; float sp = (in.key[VK_SHIFT] ? 4.f : 1.9f) * (low ? .5f : 1) / (1 + deep * 2.2f) / (bk.carried ? 1.06f + bk.kg / 30 : 1); if (len2(w) > 0) { w = norm(w) * sp; if (follow) follow = false; } vel += (w - vel) * (1 - expf(-dt * 9)); eye += ((low ? .92f : 1.62f) - eye) * (1 - expf(-dt * 8));
        auto can = [&](float x, float z) { float h = WD.solid(x, z), sd = World::shore(x, z); if (h < -1.05f || x < -44 || x > 52 || sd > World::beachWide(x, z) + 7) return false; if (!bk.carried) { float a = len(V(x - bk.p.x, 0, z - bk.p.z)); if (a < .36f && a < len(V(p.x - bk.p.x, 0, p.z - bk.p.z))) return false; } float dx = x - p.x, dz = z - p.z, l = sqrtf(dx * dx + dz * dz) + 1e-5f, ahead = WD.solid(x + dx / l * .22f, z + dz / l * .22f); return ahead - WD.solid(p.x, p.z) < .42f; };
        float nx = p.x + vel.x * dt, nz = p.z + vel.z * dt; if (can(nx, nz)) { p.x = nx; p.z = nz; } else if (can(nx, p.z)) p.x = nx, vel.z = 0; else if (can(p.x, nz)) p.z = nz, vel.x = 0; else vel = V(0, 0, 0); float g = WD.solid(p.x, p.z); p.y += (g - p.y) * (1 - expf(-dt * 14));
        float v = len(vel); walked += v * dt; bob += v * dt / .72f; if (walked > .72f) { walked = 0; bool wade = p.y < -.03f, wood = World::shore(p.x, p.z) > World::beachWide(p.x, p.z) + 1; A.step(p + V(0, .1f, 0), clampf(.55f + v * .16f, .5f, 1.2f), wade, wood); if (bk.carried) { A.wire(bk.p, .25f); if (bk.in.size() > 1) { const Shape& q = WD.shape[bk.in[rndi((int)bk.in.size())].shape]; A.knock(bk.p, ROCK[q.rock].pitch, q.radius, .3f); } } if (wade && v > 2.4f) L.scare(p, 5); }
    }
    void update(float dt) {
        clock += dt; takeLight(false); ui.H = ui.H > 0 ? ui.H : 1080; if (in.hit[VK_ESCAPE]) { if (mode == MODE_PLAY) { mode = MODE_PAUSE; tracing = turning = false; } else if (started) mode = MODE_PLAY; } if (in.hit[VK_TAB] && started) { mode = mode == MODE_BOOK ? MODE_PLAY : MODE_BOOK; tracing = turning = false; A.pencil(); } if (mode != MODE_PLAY) in.ev.clear();
        if (mode == MODE_PLAY) {
            mouse(); if (in.wheel) { grip = clampf(grip + in.wheel * 1.5f, -10, 50); } walk(dt); if ((in.hit['E'] || in.hit['F']) && !tracing) takeLooked(); if (in.hit['R'] && !tracing) keep(); if (in.hit['G'] && !tracing) bucketKey(); if (in.hit['Q'] && !pouch.empty() && !tracing) { held = (held + 1) % (int)pouch.size(); hold(); } if (in.hit['X'] && !tracing) lay(); for (int i = 0; i < 6; i++) if (in.hit['1' + i] && i < (int)pouch.size() && !tracing) { held = i; hold(); } }
        {   // the body goes where the keys sent it, stays there while the arm follows through, and comes back
            bHold -= dt; bodyShow -= dt; const Body& b = tracing ? body : lastBody; bool on = tracing || bHold > 0; auto go = [&](float& x, bool to, float up, float down) { x = clampf(x + (to ? dt / up : -dt / down), 0, 1); }; go(bLean, tracing && sDown && body.step < 0, ArmLine::LOAD, .22f); go(bStep, on && b.step >= 0, .26f, .8f); go(bTurn, on && b.turn >= 0, .14f, .8f);
            if (footIn > 0) { footIn -= dt; if (footIn <= 0) { vec3 q = p + V(sinf(yaw), 0, -cosf(yaw)) * .5f; float g = WD.solid(q.x, q.z); A.step(V(q.x, g + .1f, q.z), 1.15f, g < -.02f, false); if (g < -.02f) rings.push(q.x, q.z, 9); } } bucketTick(dt); }
        acc = tmin(acc + dt, .10f); while (acc >= 1 / 120.f) { acc -= 1 / 120.f; tick(); }
        L.t = simT; L.you = head(); L.youV = vel; L.feetY = p.y; L.light = set.light; L.stones.clear(); for (Fly& y : fly) if (!y.plunked && !y.f.done) L.stones.push_back({ y.f.x, y.f.v }); L.update(dt, mode == MODE_PLAY);
        // watching the stone
        float base = tanf(set.fov * PI / 360), want = base; if (watch >= 0 && watch < (int)fly.size()) {
            Fly& y = fly[watch]; tally = y.f.skips; if (y.f.skips > 0) tallyA = tmin(1.f, tallyA + dt * 6); bool over = y.f.over(); if (over) { if (!y.told) told(y); watchFor += dt; } float d = len(y.f.x - head()); if (follow && mode == MODE_PLAY) { if (!over || watchFor < 1.3f) { vec3 t = (y.f.x.y < 0 ? V(y.f.x.x, 0, y.f.x.z) : y.f.x) - head(); float a = atan2f(t.x, -t.z) - yaw, b = atan2f(t.y, sqrtf(t.x * t.x + t.z * t.z)) - pitch; a -= floorf((a + PI) / TAU) * TAU; if (d > 3) { float k = 1 - expf(-dt * 3.2f); yaw += a * k; pitch += b * k; } want = clampf(4.2f / tmax(d, 1.f), .13f, base); } }
            if (over && watchFor > 1.3f) { watch = -1; follow = false; tallyHold = 3.2f; }
        } else { tallyHold -= dt; if (tallyHold < 0) tallyA = tmax(0.f, tallyA - dt * .9f); }
        ty += (want - ty) * (1 - expf(-dt * (want < ty ? 1.7f : 3.5f)));
        for (size_t i = 0; i < fly.size(); ) { Fly& y = fly[i]; if (y.f.over() && !y.told) told(y); if (!y.f.done || (int)i == watch) { i++; continue; } Loose l; l.shape = y.shape; l.p = y.f.x; l.q = y.f.q; l.wet = y.f.x.y < .02f; WD.loose.push_back(l); fly.erase(fly.begin() + i); if (watch > (int)i) watch--; }
        // what is being looked at
        vec3 r, u, f; axes(r, u, f); aim(f); WD.lightPebble(lookedP);
        handIn = tmin(1.f, handIn + dt * 3.5f); gripNow += (grip - gripNow) * (1 - expf(-dt * 14)); nearK += ((turning ? 1.f : 0.f) - nearK) * (1 - expf(-dt * 9)); if (!turning && nearK < .3f) { turn = qnorm(Q(turn.x * (1 - dt * 5), turn.y * (1 - dt * 5), turn.z * (1 - dt * 5), turn.w + (turn.w < 0 ? -1 : 1) * dt * 3)); } vec3 to = tracing ? V(-(trace.back().x - arm.len * .3f) * .30f, trace.back().y * .30f + .03f, -.05f) : V(0, 0, 0); handOff += (to - handOff) * (1 - expf(-dt * (tracing ? 30 : 9))); lastA = tmax(0.f, lastA - dt * 1.1f);
        A.ear = head(); A.right = r; A.shoreD = tmax(0.f, World::shore(p.x, p.z)); A.duck = mode == MODE_PAUSE ? .5f : 1;
    }

    // ---- the picture
    void frame(FrameDesc& F, float W, float H) {
        F.clear(); light(F); vec3 r, u, f; axes(r, u, f); { float a = .040f * smooth(0, 1, bTurn) - .022f * smooth(0, 1, bLean); vec3 r2 = r * cosf(a) + u * sinf(a); u = u * cosf(a) - r * sinf(a); r = r2; } F.cam = head(); F.r = r; F.u = u; F.f = f; F.ty = ty; float aspect = W / H; WD.show(F, looked, aspect);
        auto stone = [&](const Shape& s, const Mesh& m, const mat3& M, vec3 at, float k, float flags, bool own) { Inst n = instOf(M, at, k); rockLook(s.rock, n.x, s.shade); n.x[3] = flags; u32 i = R.fixedInst + (u32)F.inst.size(); F.inst.push_back(n); Cmd c = { (u32)m.n, 1, (u32)m.at, i }; if (own) F.view.push_back(c); else { F.opaque.push_back(c); F.mOpaque.push_back(c); F.sh[0].push_back(c); F.sh[1].push_back(c); } };
        {
            Xf b = bucketNow(); auto part = [&](const Mesh& m, const Xf& x) { Inst n = instOf(x.R, x.t); u32 i = R.fixedInst + (u32)F.inst.size(); F.inst.push_back(n); Cmd c = { (u32)m.n, 1, (u32)m.at, i }; F.opaque.push_back(c); F.mOpaque.push_back(c); F.sh[0].push_back(c); F.sh[1].push_back(c); }; if (len(b.t - F.cam) * tmin(1.f, F.ty / .6f) < 60) { part(bk.body, b); part(bk.handle, b * X(rotX(PI * .5f - bk.bail), V(0, Bucket::EAR, 0))); for (size_t i = 0; i < bk.in.size(); i++) { const InBucket& q = bk.in[i]; stone(WD.shape[q.shape], WD.far_[q.shape], b.R * qmat(q.q), b * q.p, WD.grown[q.shape], (int)i == lookedB ? 2.f : 0, false); } } }
        if (handShape >= 0) {
            const Shape& s = WD.shape[handShape]; float e = smooth(0, 1, handIn); vec3 rest = V(.200f + sinf(bob * PI) * .004f, -.150f - (1 - e) * .16f + fabsf(cosf(bob * PI)) * .004f, .42f), close = V(0, -.005f, tmax(.17f, s.radius * 3.6f)), o = rest + (close - rest) * nearK + handOff; mat3 view = transpose(M3(r, u, -f)); mat3 pose = rotX(gripNow * PI / 180 + .10f + .45f * nearK) * rotY(.5f + s.seed); stone(s, handMesh, view * qmat(turn) * pose, F.cam + r * o.x + u * o.y + f * o.z, 1, 1, true); }
        for (Fly& y : fly) { const Shape& s = WD.shape[y.shape]; vec3 at = y.f.done ? y.f.x : y.f.x + y.f.v * acc; float d = len(at - F.cam), k = tmax(1.f, d * F.ty * 2 / H * 1.5f / s.radius); stone(s, y.m, qmat(y.f.q), at, k, y.f.hits.empty() ? 0.f : 4.f, false); }
        L.show(F, aspect, H); for (Drop& d : drops) { PartG q = { { d.p.x, d.p.y, d.p.z, d.size }, { d.v.x * .006f, d.v.y * .006f, d.v.z * .006f, 0 }, { 1, 1, 1, .85f } }; F.parts.push_back(q); }
        F.dim = mode == MODE_PLAY ? 0 : .12f; ui.begin(F.ui, W, H); if (mode == MODE_PLAY) hud(); else if (mode == MODE_PAUSE) page(); else book();
    }
    static u32 chalk(float a) { return rgb(.97f, .95f, .90f, a); }
    static u32 lead(float a = .88f) { return rgb(.19f, .18f, .19f, a); }
    void swingLine(const std::vector<TraceP>& t, float guide, float a) {
        float S = .42f * ui.H * set.line, X0 = ui.W * .5f + arm.len * S * .5f, Y0 = ui.H * .60f, half = 1.6f * ui.k; if (guide > .01f) { for (int i = 0; i < ArmLine::N; i++) { float q = i / (float)ArmLine::N; ui.line(X0 - arm.px[i] * S, Y0 - arm.py[i] * S, X0 - arm.px[i + 1] * S, Y0 - arm.py[i + 1] * S, half * (.8f + 1.5f * q), chalk(guide * .62f)); } ui.box(X0 - 5 * ui.k, Y0 - 5 * ui.k, 10 * ui.k, 10 * ui.k, 5 * ui.k, chalk(guide * .8f)); float ex = X0 - arm.px[ArmLine::N] * S, ey = Y0 - arm.py[ArmLine::N] * S; ui.line(ex, ey - 13 * ui.k, ex, ey + 13 * ui.k, half, chalk(guide * .8f)); }
        for (size_t i = 1; i < t.size(); i++) ui.line(X0 - t[i - 1].x * S, Y0 - t[i - 1].y * S, X0 - t[i].x * S, Y0 - t[i].y * S, half * 1.5f, chalk(a), .3f);
    }
    // The last .7 s before the hand let go, which is the tall mark on the right. Above the line the step, below it the hips: a short bar where
    // the moment was, a tick where it was hit. The thick piece on the line is the weight on the back foot.
    void bodyLine(float a) {
        float k = ui.k, sc = 640 * k, xe = ui.W * .5f + .35f * sc, y = ui.H * .80f; auto at = [&](double t) { return xe + tmax(-.72f, (float)(t - letGo)) * sc; }; ui.line(xe - .72f * sc, y, xe, y, 1.3f * k, chalk(a * .5f)); ui.line(xe, y - 17 * k, xe, y + 17 * k, 1.8f * k, chalk(a * .8f)); ui.line(xe - (ArmLine::STEP + .05f) * sc, y - 13 * k, xe - (ArmLine::STEP - .05f) * sc, y - 13 * k, 3.2f * k, chalk(a * .42f)); ui.line(xe - (ArmLine::TURN + .03f) * sc, y + 13 * k, xe - (ArmLine::TURN - .03f) * sc, y + 13 * k, 3.2f * k, chalk(a * .42f));
        const Body& b = lastBody; if (b.back >= 0) { double e = b.backEnd >= 0 ? b.backEnd : b.step >= 0 ? b.step : letGo; ui.line(at(b.back), y, at(e), y, 3.4f * k, chalk(a * .85f)); } if (b.step >= 0) ui.line(at(b.step), y - 4 * k, at(b.step), y - 24 * k, 2.4f * k, chalk(a)); if (b.turn >= 0) ui.line(at(b.turn), y + 4 * k, at(b.turn), y + 24 * k, 2.4f * k, chalk(a));
    }
    // A dot in the middle. On a stone it gets a ring, and the ring is struck through while the pouch is full.
    void crosshair() {
        if (tracing || turning || (watch >= 0 && follow)) return; float k = ui.k, x = floorf(ui.W * .5f), y = floorf(ui.H * .5f); auto disc = [&](float r, u32 c, float line = 0) { ui.box(x - r, y - r, r * 2, r * 2, r, c, line); }; bool on = onStone(), full = on && pouch.size() >= 6; disc(4.2f * k, rgb(0, 0, 0, .45f)); disc(2.7f * k, chalk(on ? 1 : .85f)); if (!on) return;
        disc(16.5f * k, rgb(0, 0, 0, .35f), 5 * k); disc(15 * k, chalk(.95f), 2.2f * k); if (full) ui.line(x - 13 * k, y + 13 * k, x + 13 * k, y - 13 * k, 1.8f * k, chalk(.95f), 0);
    }
    void hud() {
        crosshair();
        float g = set.guide == 1 ? 1.f : set.guide == 2 ? 0.f : clampf(1.15f - set.learned / 30.f, 0, 1); if (!tracing && bodyShow > 0 && g > .01f) bodyLine(g * clampf(bodyShow / .7f, 0, 1)); if (tracing) swingLine(trace, g, .95f); else if (lastA > .01f && !lastTrace.empty()) swingLine(lastTrace, g * lastA, lastA * .8f);
        if (tallyA > .01f && tally > 0) { int groups = (tally + 4) / 5; float s = ui.k * (groups > 14 ? .75f : 1), gw = 62 * s, x = ui.W * .5f - (groups * gw - 14 * s) * .5f, y = ui.H * .90f, hh = 30 * s; for (int i = 0; i < tally; i++) { int k = i % 5; float j = (hash1(i, 5) - .5f) * 3 * s, gx = x + (i / 5) * gw; if (k < 4) ui.line(gx + k * 11 * s + j, y - hh + j, gx + k * 11 * s - 2 * s, y + j, 1.7f * s, chalk(tallyA * .92f), .7f); else ui.line(gx - 7 * s, y - 6 * s + j, gx + 40 * s, y - hh + 7 * s, 1.7f * s, chalk(tallyA * .92f), .7f); } }
    }
    bool link(int id, float x, float y, float w, const char* t, float size, float align = 0) { float tw = ui.width(t, size), x0 = x - tw * align; bool over = in.mx > x0 - 8 && in.mx < x0 + tmax(tw, w) + 8 && in.my > y - size * 1.35f && in.my < y + size * .5f; ui.text(x, y, t, size, lead(), align); if (over) ui.line(x0, y + size * .34f, x0 + tw, y + size * .30f, 1.3f * ui.k, lead(.8f)); (void)id; if (over && in.lhit) { A.pencil(); return true; } return false; }
    bool slide(float x, float y, const char* name, float& v, float lo, float hi, bool curve = false) {
        float k = ui.k, sz = 17 * k, bx = x + COL * k, bw = 190 * k; ui.text(x, y, name, sz, lead()); float t = curve ? logf(v / lo) / logf(hi / lo) : (v - lo) / (hi - lo); ui.line(bx, y - 6 * k, bx + bw, y - 6 * k, 1.1f * k, lead(.55f)); ui.line(bx + bw * t, y - 17 * k, bx + bw * t, y + 5 * k, 2.6f * k, lead(), .3f); static const char* drag = 0; bool over = in.mx > bx - 12 * k && in.mx < bx + bw + 12 * k && in.my > y - 22 * k && in.my < y + 10 * k; if (over && in.lhit) drag = name; if (!in.key[VK_LBUTTON]) drag = 0;
        if (drag == name) { float q = clampf((in.mx - bx) / bw, 0, 1); v = curve ? lo * powf(hi / lo, q) : lo + (hi - lo) * q; return true; } return false;
    }
    bool pickOne(float x, float y, const char* name, int& v, const char* const* o, int n) { float k = ui.k, sz = 17 * k; ui.text(x, y, name, sz, lead()); if (link(0, x + COL * k, y, 0, o[v], sz)) { v = (v + 1) % n; return true; } return false; }
    static constexpr float COL = 236; float paper(float w, float h, float& x) { float k = ui.k; w *= k; h *= k; x = (ui.W - w) * .5f; float y = (ui.H - h) * .5f; ui.box(x + 6 * k, y + 9 * k, w, h, 4 * k, rgb(0, 0, 0, .30f)); ui.box(x, y, w, h, 3 * k, rgb(.93f, .90f, .82f, 1), 0, 2); return y; }
    void page() {
        float x, k = ui.k, y = paper(1240, 860, x); ui.text(x + 70 * k, y + 112 * k, "Skipping Stones", 56 * k, lead()); float lx = x + 70 * k, ly = y + 190 * k; if (link(0, lx, ly, 0, started ? "Back to the lake" : "Down to the lake", 27 * k)) { mode = MODE_PLAY; started = true; }
        static const char* T[] = { "W A S D  walk, Shift faster, Ctrl crouch", "Click or E  pick up a stone, six at most", "Right mouse  turn it over in your hand", "Mouse wheel  how far its front edge is up", "Q  next stone in the pouch, X  put it down", "G  take the bucket along or set it down", "R  drop the stone in your hand into it", "Tab  notebook, F11  full screen", "", "To throw, hold the left mouse button, follow", "the line from right to left in one smooth", "pull and let go at its end. A fast flick at", "the end makes it spin. A jittery hand costs", "speed and spin, and the stone wobbles.", "", "A real throw needs your body as well. While", "you hold the button: hold S to lean back,", "W to step, A to turn your hips, let go.", "Even beats: step, hips, hand. Afterwards the", "marks show your step above, hips below, and", "the bars where they should have been." }; ly += 54 * k; for (const char* t : T) { if (*t) ui.text(lx, ly, t, 15.5f * k, lead(.82f)); ly += (*t ? 28.5f : 14) * k; }
        float rx = x + 680 * k, ry = y + 190 * k, st = 41 * k; static const char* const WI[] = { "calm", "a breeze", "windy" }, *const LI[] = { "morning", "noon", "evening" }, *const GU[] = { "fades as you learn", "always", "off" }, *const ON[] = { "no", "yes" }; int a = set.wind; if (pickOne(rx, ry, "Wind", a, WI, 3)) setWind(a); ry += st; a = set.light; if (pickOne(rx, ry, "Light", a, LI, 3)) askLight(a); ry += st * 1.4f; pickOne(rx, ry, "Guide line", set.guide, GU, 3); ry += st; slide(rx, ry, "Mouse, looking", set.mouse, .2f, 4, true); ry += st; slide(rx, ry, "Mouse, throwing", set.reach, .25f, 4, true); ry += st; slide(rx, ry, "Size of the line", set.line, .5f, 1.6f); ry += st * 1.4f;
        slide(rx, ry, "Sound", set.volume, 0, 1); ry += st; slide(rx, ry, "Field of view", set.fov, 45, 85); ry += st; pickOne(rx, ry, "Full screen", a = set.full, ON, 2) ? (void)(wantFull = true) : (void)0; ry += st; pickOne(rx, ry, "Vertical sync", set.vsync, ON, 2); ry += st; static const char* const SC[] = { "half", "three quarters", "full", "extra sharp" }; static const float SV[] = { .5f, .75f, 1, 1.4f }; int q = 2; for (int i = 0; i < 4; i++) if (fabsf(SV[i] - set.scale) < .05f) q = i; if (pickOne(rx, ry, "Picture size", q, SC, 4)) set.scale = SV[q]; ry += st * 1.4f; if (link(1, rx, ry, 0, "Smooth the beach, new stones", 17 * k)) { WD.newStones(0); } ry += st * 1.25f; if (link(2, rx, ry, 0, "Go home", 21 * k)) wantQuit = true;
    }
    void book() {
        float x, k = ui.k, y = paper(820, 860, x), lx = x + 80 * k; char b[128]; ui.text(lx, y + 105 * k, "Notebook", 42 * k, lead()); snprintf(b, sizeof b, "%d stones thrown", set.thrown); ui.text(x + 740 * k, y + 105 * k, b, 16 * k, lead(.7f), 1); float ly = y + 185 * k; if (set.book.empty()) { ui.text(lx, ly, "Nothing has skipped yet.", 20 * k, lead(.8f)); return; }
        const Best* far = &set.book[0]; for (const Best& q : set.book) if (q.dist > far->dist) far = &q; ui.text(lx, ly, "Most skips", 17 * k, lead(.65f)); ly += 42 * k; for (size_t i = 0; i < set.book.size() && i < 11; i++) { const Best& q = set.book[i]; snprintf(b, sizeof b, "%d", q.skips); ui.text(lx + 60 * k, ly, b, 22 * k, lead(), 1); ui.text(lx + 95 * k, ly, KIND[q.kind].name, 18 * k, lead(.85f)); snprintf(b, sizeof b, "%.0f m", q.dist); ui.text(x + 740 * k, ly, b, 18 * k, lead(.85f), 1); ly += 43 * k; }
        ly = y + 780 * k; ui.line(lx, ly - 48 * k, x + 740 * k, ly - 46 * k, 1 * k, lead(.4f)); ui.text(lx, ly, "Farthest", 17 * k, lead(.65f)); snprintf(b, sizeof b, "%.0f m, %s, %d skips", far->dist, KIND[far->kind].name, far->skips); ui.text(x + 740 * k, ly, b, 18 * k, lead(), 1);
    }
};
static Game G;
