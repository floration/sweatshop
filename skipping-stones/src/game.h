// game.h - walking, picking up, throwing, watching.
#pragma once
#include "world.h"
#include "flight.h"
#include "arm.h"
#include "audio.h"
#include "ui.h"
#include "../ggs/ubxsky.h"

struct MouseEv { double t; int dx, dy, btn; };   // btn: 1 left down, 2 left up, 4 right down, 8 right up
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

    // ---- keeping
    void save() { if (FILE* f = fopen((saveDir + "stones.sav").c_str(), "w")) { fprintf(f, "mouse %g\nreach %g\nline %g\nvolume %g\nfov %g\nscale %g\nguide %d\nwind %d\nlight %d\nvsync %d\nfull %d\nlearned %d\nthrown %d\n", set.mouse, set.reach, set.line, set.volume, set.fov, set.scale, set.guide, set.wind, set.light, set.vsync, set.full, set.learned, set.thrown); for (Best& b : set.book) fprintf(f, "throw %d,%g,%d\n", b.skips, b.dist, b.kind); fclose(f); } }
    void load() {
        FILE* f = fopen((saveDir + "stones.sav").c_str(), "r"); if (!f) return; char k[64], v[128]; while (fscanf(f, "%63s %127s", k, v) == 2) { std::string s = k; float x = (float)atof(v); int n = atoi(v); if (s == "mouse") set.mouse = clampf(x, .1f, 5); else if (s == "reach") set.reach = clampf(x, .2f, 4); else if (s == "line") set.line = clampf(x, .5f, 1.6f); else if (s == "volume") set.volume = clampf(x, 0, 1); else if (s == "fov") set.fov = clampf(x, 45, 85); else if (s == "scale") set.scale = clampf(x, .5f, 1.5f); else if (s == "guide") set.guide = clampi(n, 0, 2); else if (s == "wind") set.wind = clampi(n, 0, 2); else if (s == "light") set.light = clampi(n, 0, 2); else if (s == "vsync") set.vsync = n != 0; else if (s == "full") set.full = n != 0; else if (s == "learned") set.learned = tmax(0, n); else if (s == "thrown") set.thrown = tmax(0, n); else if (s == "throw") { Best b; if (sscanf(v, "%d,%f,%d", &b.skips, &b.dist, &b.kind) == 3) { b.kind = clampi(b.kind, 0, NKIND - 1); set.book.push_back(b); } } } fclose(f);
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
    void begin() { p.y = WD.land(p.x, p.z); rings.init([](float x, float z) { return WD.solid(x, z); }); setWind(set.wind); }

    Wet water(float x, float z, double t) const { Wet a = waves.waves(x, z, t), b = rings.sample(x, z); a.h += b.h; a.v += b.v; return a; }
    void axes(vec3& r, vec3& u, vec3& f) const { f = V(sinf(yaw) * cosf(pitch), sinf(pitch), -cosf(yaw) * cosf(pitch)); r = V(cosf(yaw), 0, sinf(yaw)); u = cross(r, f); }
    vec3 head() const { return p + V(0, eye + sinf(bob * PI) * .018f * clampf(len(vel), 0, 1.5f), 0); }

    // ---- stones in the hand and in the pouch
    void grab(int i) { if (i < 0 || pouch.size() >= 6) return; const Loose l = WD.loose[i]; const Shape& s = WD.shape[l.shape]; A.pick(ROCK[s.rock].pitch, s.radius); if (l.p.y < 0) rings.push(l.p.x, l.p.z, 1.5f); WD.loose.erase(WD.loose.begin() + i); looked = -1; pouch.insert(pouch.begin() + tmin((size_t)held, pouch.size()), l.shape); hold(); }
    void hold() { held = clampi(held, 0, tmax(0, (int)pouch.size() - 1)); int s = pouch.empty() ? -1 : pouch[held]; if (s != handShape && s >= 0) handMesh = WD.inHand(WD.shape[s]); handShape = s; handIn = 0; turn = Q(0, 0, 0, 1); }
    void lay() { if (handShape < 0) return; vec3 f = V(sinf(yaw), 0, -cosf(yaw)); const Shape& s = WD.shape[handShape]; Loose l; l.shape = handShape; vec3 q = p + f * .8f; l.p = V(q.x, WD.solid(q.x, q.z) + s.half.y * .8f, q.z); l.q = qfrom(World::lie(WD.slope(q.x, q.z), rnd(0, TAU))); l.wet = l.p.y < .02f; WD.loose.push_back(l); A.knock(l.p, ROCK[s.rock].pitch, s.radius, .8f); pouch.erase(pouch.begin() + held); hold(); }
    void toss(const Swing& w) {
        const Shape& s = WD.shape[handShape]; Fly y; y.shape = handShape; y.m = handMesh; float a = yaw + w.right * PI / 180, d = w.down * PI / 180; vec3 dir = V(sinf(a) * cosf(d), -sinf(d), -cosf(a) * cosf(d)), r = V(cosf(yaw), 0, sinf(yaw)), f = V(sinf(yaw), 0, -cosf(yaw)), at = p + f * .45f + r * .30f; at.y = tmax(p.y + eye * .54f, .32f); vec3 wd = V(sinf(waves.windDir), 0, -cosf(waves.windDir)) * (waves.wind * .6f);
        y.f.launch(&s, at, dir * w.speed, w.tilt * PI / 180, w.roll * PI / 180, w.spin, w.wobble, wd); fly.push_back(y); watch = (int)fly.size() - 1; watchFor = 0; follow = true; nudged = 0; tally = 0; tallyA = 0; tallyHold = 0; lastSwing = w; set.thrown++; A.whoosh(w.speed); pouch.erase(pouch.begin() + held); hold(); LOG("throw: %s %.0f g, %.1f m/s, spin %.0f, down %.1f, tilt %.1f, roll %.1f, wobble %.1f, right %.1f (err %.4f)", KIND[s.kind].name, s.mass * 1000, w.speed, w.spin, w.down, w.tilt, w.roll, w.wobble, w.right, w.err);
    }
    void splash(vec3 at, vec3 v, float k, int n) { for (int i = 0; i < n && drops.size() < 2500; i++) { Drop d; float a = rnd(0, TAU), o = rnd(.2f, 1); vec3 dir = norm(V(v.x, 0, v.z)); d.p = V(at.x + cosf(a) * .03f, .01f, at.z + sinf(a) * .03f); d.v = V(cosf(a) * o * .8f * k, rnd(.5f, 2.3f) * k, sinf(a) * o * .8f * k) + dir * (rnd(0, .28f) * len(v)); d.size = rnd(.0018f, .0055f) * (.7f + .4f * k); d.age = 0; drops.push_back(d); } }

    // ---- 120 times a second
    void tick() {
        const float dt = 1 / 120.f; auto W_ = [this](float x, float z, double t) { return water(x, z, t); }; auto gd = [](float x, float z) { return WD.solid(x, z); };
        for (Fly& y : fly) {
            Flight& f = y.f; if (f.done) continue; const Shape& s = WD.shape[y.shape]; const Rock& r = ROCK[s.rock];
            if (f.sunk && f.x.y < -.45f && r.density > 1000) {   // nothing left to find out: it sinks to the bed and lies down there
                f.t += dt; f.v = f.v * (1 - 1.8f * dt); f.v.y += (-1.05f - f.v.y) * dt * 3; f.x += f.v * dt; float g = gd(f.x.x, f.x.z) + s.half.y * .7f; if (f.x.y < g) { f.x.y = g; f.q = qfrom(World::lie(WD.slope(f.x.x, f.x.z), rnd(0, TAU))); f.done = true; } y.shove.clear(); continue; }
            if (y.plunked && r.density < 1000 && f.t > y.f.hits.back().t + 5) { f.done = true; continue; }
            f.tick(W_, gd, simT); float deep = tmax(0.f, -f.x.y); float n = clampf(f.pushN * expf(-deep / .06f), -60, 180); if (fabsf(n) > .002f) y.shove.push_back({ f.t, f.pushAt.x, f.pushAt.z, n });
            while (y.heard < f.hits.size() && (y.heard + 1 < f.hits.size() || !f.touching || f.t - f.hits[y.heard].t > .02f)) { Hit& h = f.hits[y.heard++]; if (h.speed > 1.6f && !y.plunked) { A.skip(h.x, r.pitch, s.radius, h.speed, h.force, s.mass); splash(h.x, f.v, clampf(.35f + h.down * .22f + s.mass, .3f, 1.5f), 10 + (int)(h.speed * .8f + s.mass * 40)); } }
            if (!y.plunked && !f.hits.empty() && (f.sunk || (f.touching && len(f.v) < 2.2f) || (f.touching && f.x.y < -.05f))) { y.plunked = true; float down = tmax(1.f, f.hits.back().down + len(f.v) * .3f); A.plunk(f.x, s.radius, down, s.mass); splash(f.x, f.v * .3f, clampf(.5f + s.mass * 1.5f + down * .08f, .5f, 1.8f), 26 + (int)(s.mass * 90)); }
            if (f.knock > .25f) { if (f.x.y > -.05f) A.knock(f.knockAt, r.pitch, s.radius, f.knock); else if (f.knock > .5f) A.knock(f.knockAt, r.pitch * .5f, s.radius, f.knock * .15f); }
        }
        if (++tickN & 1) { for (Fly& y : fly) { size_t k = 0; bool free_ = !y.f.touching || y.f.done; while (k < y.shove.size() && (free_ || y.f.t - y.shove[k].t > .06f)) { const Shove& s = y.shove[k++]; rings.push(s.x, s.z, s.n); } y.shove.erase(y.shove.begin(), y.shove.begin() + k); } rings.step(); }
        for (size_t i = 0; i < drops.size(); ) { Drop& d = drops[i]; d.v.y -= 9.81f * dt; d.v *= 1 - .6f * dt; d.p += d.v * dt; d.age += dt; bool end = d.p.y < 0 && d.v.y < 0; if (end && d.size > .004f && rnd() < .5f) rings.push(d.p.x, d.p.z, d.size * rnd(2, 9)); if (end && rnd() < .05f) A.drop(d.p, d.size * 200); if (end || d.age > 3) { d = drops.back(); drops.pop_back(); } else i++; }
        simT += dt;
    }
    void told(Fly& y) {   // the throw is over: into the notebook
        y.told = true; const Shape& s = WD.shape[y.shape]; Best b; b.skips = y.f.skips; b.dist = y.f.dist; b.kind = s.kind; lastBest = b; LOG("  %d skips, %.1f m", b.skips, b.dist); if (b.skips >= 4) set.learned++; if (b.skips > 0) { set.book.push_back(b); std::stable_sort(set.book.begin(), set.book.end(), [](const Best& a, const Best& c) { return a.skips != c.skips ? a.skips > c.skips : a.dist > c.dist; }); if (set.book.size() > 40) { size_t far = 0; for (size_t i = 1; i < set.book.size(); i++) if (set.book[i].dist > set.book[far].dist) far = i; set.book.erase(set.book.begin() + (far == set.book.size() - 1 ? set.book.size() - 2 : set.book.size() - 1)); } }
    }

    // ---- once a frame
    void mouse() {
        nudged *= .96f; const float K = .0021f * set.mouse * (ty / tanf(set.fov * PI / 360)); for (const MouseEv& e : in.ev) {
            if (e.dx || e.dy) { if (tracing) { float k = set.reach / 1800; TraceP q = trace.back(); q.t = e.t; q.x -= e.dx * k; q.y -= e.dy * k; trace.push_back(q); }
                else if (turning) { turn = qnorm(qaxis(V(0, 1, 0), e.dx * .008f) * qaxis(V(1, 0, 0), e.dy * .008f) * turn); }
                else if (e.t < still) {}   // the hand is still swinging out after a throw: that is not looking around
                else { nudged += fabsf((float)e.dx) + fabsf((float)e.dy); if (follow && nudged > 25) follow = false; if (!follow) { yaw += e.dx * K; pitch = clampf(pitch - e.dy * K, -1.45f, 1.35f); } } }
            if (e.btn & 1) { if (handShape >= 0) { if (!turning) { const Shape& s = WD.shape[handShape]; arm.lay(s.mass); trace.clear(); trace.push_back({ e.t, 0, 0 }); tracing = true; follow = false; } } else if (looked >= 0) grab(looked); }
            if ((e.btn & 2) && tracing) { trace.push_back({ e.t, trace.back().x, trace.back().y }); tracing = false; Swing w = arm.judge(trace, WD.shape[handShape].mass, grip); lastTrace = trace; lastA = 1; still = e.t + .45; if (w.ok) toss(w); }
            if (e.btn & 4) { if (tracing) tracing = false; else if (handShape >= 0) turning = true; } if (e.btn & 8) turning = false;
        }
    }
    void walk(float dt) {
        float s = sinf(yaw), c = cosf(yaw); vec3 w = V(0, 0, 0); if (!tracing) { if (in.key['W'] || in.key[VK_UP]) w += V(s, 0, -c); if (in.key['S'] || in.key[VK_DOWN]) w -= V(s, 0, -c); if (in.key['D'] || in.key[VK_RIGHT]) w += V(c, 0, s); if (in.key['A'] || in.key[VK_LEFT]) w -= V(c, 0, s); }
        float deep = tmax(0.f, -p.y); bool low = in.key[VK_CONTROL] || in.key['C']; float sp = (in.key[VK_SHIFT] ? 4.f : 1.9f) * (low ? .5f : 1) / (1 + deep * 2.2f); if (len2(w) > 0) { w = norm(w) * sp; if (follow) follow = false; } vel += (w - vel) * (1 - expf(-dt * 9)); eye += ((low ? .92f : 1.62f) - eye) * (1 - expf(-dt * 8));
        auto can = [&](float x, float z) { float h = WD.solid(x, z), sd = World::shore(x, z); if (h < -1.05f || x < -44 || x > 52 || sd > World::beachWide(x, z) + 7) return false; float dx = x - p.x, dz = z - p.z, l = sqrtf(dx * dx + dz * dz) + 1e-5f, ahead = WD.solid(x + dx / l * .22f, z + dz / l * .22f); return ahead - WD.solid(p.x, p.z) < .42f; };
        float nx = p.x + vel.x * dt, nz = p.z + vel.z * dt; if (can(nx, nz)) { p.x = nx; p.z = nz; } else if (can(nx, p.z)) p.x = nx, vel.z = 0; else if (can(p.x, nz)) p.z = nz, vel.x = 0; else vel = V(0, 0, 0); float g = WD.solid(p.x, p.z); p.y += (g - p.y) * (1 - expf(-dt * 14));
        float v = len(vel); walked += v * dt; bob += v * dt / .72f; if (walked > .72f) { walked = 0; bool wade = p.y < -.03f, wood = World::shore(p.x, p.z) > World::beachWide(p.x, p.z) + 1; A.step(p + V(0, .1f, 0), clampf(.55f + v * .16f, .5f, 1.2f), wade, wood); if (wade) { vec3 r = V(c, 0, s) * ((int)floorf(bob) & 1 ? .13f : -.13f); rings.push(p.x + r.x, p.z + r.z, 7); } }
    }
    void update(float dt) {
        clock += dt; takeLight(false); ui.H = ui.H > 0 ? ui.H : 1080; if (in.hit[VK_ESCAPE]) { if (mode == MODE_PLAY) { mode = MODE_PAUSE; tracing = turning = false; } else if (started) mode = MODE_PLAY; } if (in.hit[VK_TAB] && started) { mode = mode == MODE_BOOK ? MODE_PLAY : MODE_BOOK; tracing = turning = false; A.pencil(); } if (mode != MODE_PLAY) in.ev.clear();
        if (mode == MODE_PLAY) {
            mouse(); if (in.wheel) { grip = clampf(grip + in.wheel * 1.5f, -10, 50); } walk(dt); if ((in.hit['E'] || in.hit['F']) && !tracing) grab(looked); if (in.hit['Q'] && !pouch.empty() && !tracing) { held = (held + 1) % (int)pouch.size(); hold(); } if (in.hit['X'] && !tracing) lay(); for (int i = 0; i < 6; i++) if (in.hit['1' + i] && i < (int)pouch.size() && !tracing) { held = i; hold(); } }
        acc = tmin(acc + dt, .10f); while (acc >= 1 / 120.f) { acc -= 1 / 120.f; tick(); }
        // watching the stone
        float base = tanf(set.fov * PI / 360), want = base; if (watch >= 0 && watch < (int)fly.size()) {
            Fly& y = fly[watch]; tally = y.f.skips; if (y.f.skips > 0) tallyA = tmin(1.f, tallyA + dt * 6); bool over = y.f.over(); if (over) { if (!y.told) told(y); watchFor += dt; } float d = len(y.f.x - head()); if (follow && mode == MODE_PLAY) { if (!over || watchFor < 1.3f) { vec3 t = (y.f.x.y < 0 ? V(y.f.x.x, 0, y.f.x.z) : y.f.x) - head(); float a = atan2f(t.x, -t.z) - yaw, b = atan2f(t.y, sqrtf(t.x * t.x + t.z * t.z)) - pitch; a -= floorf((a + PI) / TAU) * TAU; if (d > 3) { float k = 1 - expf(-dt * 3.2f); yaw += a * k; pitch += b * k; } want = clampf(4.2f / tmax(d, 1.f), .13f, base); } }
            if (over && watchFor > 1.3f) { watch = -1; follow = false; tallyHold = 3.2f; }
        } else { tallyHold -= dt; if (tallyHold < 0) tallyA = tmax(0.f, tallyA - dt * .9f); }
        ty += (want - ty) * (1 - expf(-dt * (want < ty ? 1.7f : 3.5f)));
        for (size_t i = 0; i < fly.size(); ) { Fly& y = fly[i]; if (y.f.over() && !y.told) told(y); if (!y.f.done || (int)i == watch) { i++; continue; } Loose l; l.shape = y.shape; l.p = y.f.x; l.q = y.f.q; l.wet = y.f.x.y < .02f; WD.loose.push_back(l); fly.erase(fly.begin() + i); if (watch > (int)i) watch--; }
        // what is being looked at
        vec3 r, u, f; axes(r, u, f); looked = -1; if (mode == MODE_PLAY && !tracing && !turning && pouch.size() < 6 && watch < 0) { float best = .9945f; vec3 h = head(); for (size_t i = 0; i < WD.loose.size(); i++) { vec3 d = WD.loose[i].p - h; float l = len(d); if (l > 2.6f) continue; float c = dot(d, f) / l + WD.shape[WD.loose[i].shape].radius / l * .02f; if (c > best) { best = c; looked = (int)i; } } }
        handIn = tmin(1.f, handIn + dt * 3.5f); gripNow += (grip - gripNow) * (1 - expf(-dt * 14)); nearK += ((turning ? 1.f : 0.f) - nearK) * (1 - expf(-dt * 9)); if (!turning && nearK < .3f) { turn = qnorm(Q(turn.x * (1 - dt * 5), turn.y * (1 - dt * 5), turn.z * (1 - dt * 5), turn.w + (turn.w < 0 ? -1 : 1) * dt * 3)); } vec3 to = tracing ? V(-(trace.back().x - arm.len * .3f) * .30f, trace.back().y * .30f + .03f, -.05f) : V(0, 0, 0); handOff += (to - handOff) * (1 - expf(-dt * (tracing ? 30 : 9))); lastA = tmax(0.f, lastA - dt * 1.1f);
        A.ear = head(); A.right = r; A.shoreD = tmax(0.f, World::shore(p.x, p.z)); A.duck = mode == MODE_PAUSE ? .5f : 1;
    }

    // ---- the picture
    void frame(FrameDesc& F, float W, float H) {
        F.clear(); light(F); vec3 r, u, f; axes(r, u, f); F.cam = head(); F.r = r; F.u = u; F.f = f; F.ty = ty; float aspect = W / H; WD.show(F, looked, aspect);
        auto stone = [&](const Shape& s, const Mesh& m, const mat3& M, vec3 at, float k, float flags, bool own) { Inst n = instOf(M, at, k); rockLook(s.rock, n.x); n.x[3] = flags; u32 i = R.fixedInst + (u32)F.inst.size(); F.inst.push_back(n); Cmd c = { (u32)m.n, 1, (u32)m.at, i }; if (own) F.view.push_back(c); else { F.opaque.push_back(c); F.mOpaque.push_back(c); F.sh[0].push_back(c); F.sh[1].push_back(c); } };
        if (handShape >= 0) {
            const Shape& s = WD.shape[handShape]; float e = smooth(0, 1, handIn); vec3 rest = V(.200f + sinf(bob * PI) * .004f, -.150f - (1 - e) * .16f + fabsf(cosf(bob * PI)) * .004f, .42f), close = V(0, -.005f, tmax(.17f, s.radius * 3.6f)), o = rest + (close - rest) * nearK + handOff; mat3 view = transpose(M3(r, u, -f)); mat3 pose = rotX(gripNow * PI / 180 + .10f + .45f * nearK) * rotY(.5f + s.seed); stone(s, handMesh, view * qmat(turn) * pose, F.cam + r * o.x + u * o.y + f * o.z, 1, 1, true); }
        for (Fly& y : fly) { const Shape& s = WD.shape[y.shape]; vec3 at = y.f.done ? y.f.x : y.f.x + y.f.v * acc; float d = len(at - F.cam), k = tmax(1.f, d * F.ty * 2 / H * 1.5f / s.radius); stone(s, y.m, qmat(y.f.q), at, k, y.f.hits.empty() ? 0.f : 4.f, false); }
        for (Drop& d : drops) { PartG q = { { d.p.x, d.p.y, d.p.z, d.size }, { d.v.x * .006f, d.v.y * .006f, d.v.z * .006f, 0 }, { 1, 1, 1, .85f } }; F.parts.push_back(q); }
        F.dim = mode == MODE_PLAY ? 0 : .12f; ui.begin(F.ui, W, H); if (mode == MODE_PLAY) hud(); else if (mode == MODE_PAUSE) page(); else book();
    }
    static u32 chalk(float a) { return rgb(.97f, .95f, .90f, a); }
    static u32 lead(float a = .88f) { return rgb(.19f, .18f, .19f, a); }
    void swingLine(const std::vector<TraceP>& t, float guide, float a) {
        float S = .42f * ui.H * set.line, X0 = ui.W * .5f + arm.len * S * .5f, Y0 = ui.H * .60f, half = 1.6f * ui.k; if (guide > .01f) { for (int i = 0; i < ArmLine::N; i++) { float q = i / (float)ArmLine::N; ui.line(X0 - arm.px[i] * S, Y0 - arm.py[i] * S, X0 - arm.px[i + 1] * S, Y0 - arm.py[i + 1] * S, half * (.8f + 1.5f * q), chalk(guide * .62f)); } ui.box(X0 - 5 * ui.k, Y0 - 5 * ui.k, 10 * ui.k, 10 * ui.k, 5 * ui.k, chalk(guide * .8f)); float ex = X0 - arm.px[ArmLine::N] * S, ey = Y0 - arm.py[ArmLine::N] * S; ui.line(ex, ey - 13 * ui.k, ex, ey + 13 * ui.k, half, chalk(guide * .8f)); }
        for (size_t i = 1; i < t.size(); i++) ui.line(X0 - t[i - 1].x * S, Y0 - t[i - 1].y * S, X0 - t[i].x * S, Y0 - t[i].y * S, half * 1.5f, chalk(a), .3f);
    }
    void hud() {
        float g = set.guide == 1 ? 1.f : set.guide == 2 ? 0.f : clampf(1.15f - set.learned / 30.f, 0, 1); if (tracing) swingLine(trace, g, .95f); else if (lastA > .01f && !lastTrace.empty()) swingLine(lastTrace, g * lastA, lastA * .8f);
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
        static const char* T[] = { "W A S D  walk, Shift faster, Ctrl crouch", "E  pick up the stone you look at", "Right mouse  turn it over in your hand", "Mouse wheel  how far its front edge is up", "Q  next stone in the pouch, X  put it down", "Tab  notebook, F11  full screen", "", "To throw, go to the edge of the water, hold", "the left mouse button, follow the line from", "right to left and let go at its end.", "", "Speed along the line is the speed of the", "stone, and the flick at the end its spin.", "Leave the line and it wobbles. Let go early", "and it goes off to the right, let go high", "and it comes down steep." }; ly += 62 * k; for (const char* t : T) { if (*t) ui.text(lx, ly, t, 15.5f * k, lead(.82f)); ly += (*t ? 31 : 16) * k; }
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
