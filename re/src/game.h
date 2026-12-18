// game.h - the test mode, and the pieces of the frame both modes share:
//   CameraSystem    fixed angles, zone (or visibility) based switching per floor, cut / fade transitions, camera-relative input
//   LightingSystem  scene point lights boiled down to the GTE's 3 directional lights per object, with a shadow check
//   Compositor      background -> draw buffer, character + shadow + particles through the OT, overlays, display
//   Door transitions: walking into a closed door fades out, plays the door-opening scene, and puts you on the other side
//   (or at the linked door, which can be on another floor).
#pragma once
#include "world.h"
#include "actor.h"
#include "crawler.h"
#include "worm.h"
#include "draw.h"
#include "sound.h"

struct Input { bool down[256] = {}, hit[256] = {}; int mx = 0, my = 0, wheel = 0; bool lb = false, rb = false, mb = false, lbHit = false, rbHit = false, lbUp = false, rbUp = false; std::string chars; };
static Input g_in;
static inline bool key(int k) { return g_in.down[k & 255]; }
static inline bool hit(int k) { return g_in.hit[k & 255]; }

struct Spark { vec3 p, v; float life; int kind = 0; };   // kind 0 muzzle spark (additive glow), 1 blood
struct ActorInst { Key pose; vec3 pos; float yaw; int look = 0; int st = 0; float t = 0, seed = 0, gait = 0; };   // an extra figure for this frame (zombies); look = ZK_ kind; st/t/seed/gait drive the procedural monsters
struct Pool { vec3 p; float r; float seed; };          // a blood pool on the floor

struct Engine {
    Scene sc; psx::Gpu gpu; psx::TexMgr tm; WorldMesh wm; Character chr, zom[ZK_COUNT]; Crawler crawler; Worm worm; psx::OT ot; std::vector<Background> bgs; int doorTex = 0, frameTex = 0;
    std::vector<ActorInst> extras; std::vector<Pool> pools;   // filled before frame(), cleared by it
    // areas: rooms joined by open doorways count as one place; a transition door (or stairs) separates two. In play only
    // the area you stand in is live - its enemies move, its items and (realtime) geometry are drawn; the rest is unloaded
    std::vector<int> roomArea; int liveArea = -1;   // liveArea -1: everything (the editor)
    void buildAreas() {
        roomArea.resize(sc.rooms.size()); for (size_t i = 0; i < roomArea.size(); i++) roomArea[i] = (int)i;
        auto root = [&](int a) { while (roomArea[a] != a) a = roomArea[a] = roomArea[roomArea[a]]; return a; };
        for (auto& o : sc.openings) { if (!o.door || o.type != DOOR_OPEN) continue; P2 d = sub2(o.b, o.a); float L = len2d(d); if (L < .01f) continue; P2 n = P(-d.z / L, d.x / L), mid = mul2(add2(o.a, o.b), .5f);
            int r0 = sc.roomAt(o.floor, add2(mid, mul2(n, o.depth * .5f + .2f))), r1 = sc.roomAt(o.floor, add2(mid, mul2(n, -(o.depth * .5f + .2f)))); if (r0 >= 0 && r1 >= 0) roomArea[root(r0)] = root(r1); }
        for (size_t i = 0; i < roomArea.size(); i++) roomArea[i] = root((int)i);
    }
    int areaAt(int f, P2 p, int fallback) const { int r = sc.roomAt(f, p); return r >= 0 && r < (int)roomArea.size() ? roomArea[r] : fallback; }
    bool roomLive(int r) const { return liveArea < 0 || r < 0 || r >= (int)roomArea.size() || roomArea[r] == liveArea; }
    std::vector<std::string> taken;                          // items picked up this play (not drawn)
    // the flashlight: a spot light carried by the player. Set before frame() (which turns it off again).
    // It lights the world mesh's vertices (gouraud, with a shadow ray per vertex); over a baked background those
    // lit polygons are added on top (textured, additive, depth-tested against the background's depth), so the
    // pre-rendered picture lights up where the beam falls.
    struct Flashlight { bool on = false; vec3 pos, dir; vec3 col = { 1.0f, .92f, .76f }; float range = 13, inner = .94f, outer = .80f, power = 2.4f, fall = .10f; } fl;
    // other live spot lights lit the same way (per vertex, shadowed, added over the background): the watchtower searchlight.
    // Filled each frame before frame() (which clears them).
    std::vector<Flashlight> spots;
    bool anySpot() const { return fl.on || !spots.empty(); }    std::vector<vec3> flashCols; int flashLit = 0;
    vec3 spotAt(const Flashlight& s, vec3 p, vec3 n) const {
        vec3 L = s.pos - p; float d = len(L); if (d > s.range || d < 1e-3f) return V(0, 0, 0); L = L * (1 / d); float lam = dot(n, L); if (lam <= 0) return V(0, 0, 0);
        float sp = smooth(s.outer, s.inner, -dot(L, s.dir)); if (sp <= 0) return V(0, 0, 0); float w = 1 - (d / s.range) * (d / s.range); float att = w * w * s.power / (1 + d * d * s.fall);
        if (sc.bvh.occluded(p + n * .03f, L, d - .08f)) return V(0, 0, 0); return s.col * (lam * sp * att);
    }
    vec3 flashAt(vec3 p, vec3 n) const { vec3 o = V(0, 0, 0); if (fl.on) o += spotAt(fl, p, n); for (auto& s : spots) o += spotAt(s, p, n); return o; }
    static bool spotNear(const Flashlight& s, vec3 c) { vec3 d = c - s.pos; float dl = len(d); return !(dl > s.range + .8f || (dl > 1.2f && dot(d, s.dir) < dl * (s.outer - .25f))); }
    void computeFlash(int floor) {
        const auto& P = wm.polys; flashCols.assign(P.size() * 4, V(0, 0, 0)); flashLit = 0;
        for (size_t pi = 0; pi < P.size(); pi++) { const RPoly& r = P[pi]; if (floor >= 0 && r.floor != floor) continue; vec3 c = (r.p[0] + r.p[r.n - 1]) * .5f;
            bool inCone = fl.on && spotNear(fl, c); for (auto& s : spots) inCone = inCone || spotNear(s, c); if (!inCone) continue; bool any = false;
            for (int i = 0; i < r.n; i++) { vec3 v = flashAt(r.p[i], r.nrm); flashCols[pi * 4 + i] = v; if (v.x + v.y + v.z > .01f) any = true; } if (r.n == 3) flashCols[pi * 4 + 3] = flashCols[pi * 4 + 2]; flashLit += any; }
    }
    // the additive pass over a baked background
    void flashPass(const psx::Gte& g0) {
        using namespace psx; Gte g = g0; g.setObject(mident(), V(0, 0, 0)); const auto& P = wm.polys;
        for (size_t pi = 0; pi < P.size(); pi++) { const RPoly& rp = P[pi]; const vec3* fc = &flashCols[pi * 4]; float tot = 0; for (int i = 0; i < 4; i++) tot += fc[i].x + fc[i].y + fc[i].z; if (tot < .01f) continue;
            if (dot(rp.nrm, g.camPos - rp.p[0]) <= 0) continue; Prim p; p.n = (u8)rp.n; bool ok = true; float zs = 0;
            for (int i = 0; i < rp.n && ok; i++) { if (!g.rtp(rp.p[i], p.v[i])) { ok = false; break; } zs += p.v[i].z; int s = S.gouraud ? i : 0;
                float keep = 1 - fogAtW(p.v[i].z, rp.p[i]);   // the added light fades into the fog like the picture under it
                p.v[i].r = (u8)tmin(255, (int)(fc[s].x * rp.pc[s][0] * keep)); p.v[i].g = (u8)tmin(255, (int)(fc[s].y * rp.pc[s][1] * keep)); p.v[i].b = (u8)tmin(255, (int)(fc[s].z * rp.pc[s][2] * keep)); p.v[i].u = rp.u[i]; p.v[i].v = rp.v[i]; }
            if (!ok) continue; p.flags = PF_GOUR | PF_3D | PF_SEMI | PF_ALLSEMI | PF_MASKPX; p.semi = 1; applyTex(p, wm.tex[rp.tex], true); p.maskZ = 0;
            int z = (int)(zs / rp.n); if (rp.kind == K_FLOOR && S.otSort) z = 65535; ot.add(z, p); }
    }
    // the beam on a figure: one more directional light in its rig
    void flashRig(psx::LightRig& L, vec3 c) const { if (fl.on) spotRig(fl, L, c); for (auto& s : spots) spotRig(s, L, c); }
    void spotRig(const Flashlight& fl, psx::LightRig& L, vec3 c) const {
        vec3 d = fl.pos - c; float dl = len(d); if (dl > fl.range || dl < .05f) return; vec3 ld = d * (1 / dl); float sp = smooth(fl.outer - tmin(.05f, (1 - fl.outer) * .5f), fl.inner, -dot(ld, fl.dir)); if (sp <= 0) return;
        if (sc.bvh.occluded(c, ld, dl - .1f)) return; float w = 1 - (dl / fl.range) * (dl / fl.range); vec3 col = fl.col * (sp * w * w * fl.power * 1.3f / (1 + dl * dl * fl.fall));
        int k = L.n < 3 ? L.n++ : 2; L.dir[k] = ld; L.col[k] = col;
    }
    void init() { gpu.init(); }
    void rebuild() {
        tm.reset(&gpu); std::fill(gpu.vram.begin(), gpu.vram.end(), 0); chr.build(tm); for (int k = 0; k < ZK_COUNT; k++) zom[k].buildZombieKind(tm, k, 320 + (k % 2) * 128, (k / 2) * 128); crawler.build(tm, 320, 256); worm.build(tm, 448, 256); wm.build(sc, tm);   // zombie atlases: 8-bit 256x128 pages at x320/448, y0/128
        Face d; d.mat = M_DOOR; d.col = V(.46f, .30f, .19f); doorTex = wm.texFor(tm, d, 0); Face p; p.mat = M_PLASTER; p.col = V(.55f, .52f, .46f); frameTex = wm.texFor(tm, p, 0);
    }
    void loadBgs() { bgs.assign(sc.cams.size(), Background()); for (size_t i = 0; i < sc.cams.size(); i++) loadBackground(bgs[i], bgPath(sc, sc.cams[i])); }
    bool fresh(int i) const { return i >= 0 && i < (int)bgs.size() && i < (int)sc.cams.size() && bgs[i].ok && bgs[i].hash == sc.camHash(sc.cams[i]); }

    // ---- distance fog: one setting for the whole frame (the game eases it to the room you are in). The live polygons get it
    // per vertex (GTE depth cue); the baked picture gets the same curve per pixel from a depth map of its camera, so the
    // two meet seamlessly. Changing fog never needs a rebake.
    struct Fog { float nearM = 7, farM = 18; vec3 col = { 0, 0, 0 }; } fog;
    void fogFromScene() { fog.nearM = sc.fogNear; fog.farM = sc.fogFar; fog.col = sc.fogCol; }
    float fogAt(float zmm) const { if (!psx::S.fog) return 0; return clampf((zmm - fog.nearM * 1000) / tmax(1.0f, (fog.farM - fog.nearM) * 1000), 0, 1); }
    // the flashlight pushes the fog back in its cone. The clearing trails the beam a little and fades in / out with the
    // switch, so the fog seems to drift away from the light rather than snap.
    vec3 beamPos = { 0, 0, 0 }, beamDir = { 0, 0, 1 }; float beamAmt = 0; bool beamInit = false;
    void updateBeam() {
        if (fl.on) { if (!beamInit || beamAmt <= .01f) { beamPos = fl.pos; beamDir = fl.dir; beamInit = true; } beamPos = mix(beamPos, fl.pos, .35f); beamDir = norm(mix(beamDir, fl.dir, .22f)); }
        beamAmt += ((fl.on ? 1.0f : 0.0f) - beamAmt) * (fl.on ? .12f : .2f);
    }
    void beamInto(psx::LightRig& L) const {
        L.beam = beamAmt > .01f; L.bPos = beamPos; L.bDir = beamDir; L.bCos0 = fl.outer - .1f; L.bCos1 = fl.inner + .02f; L.bReach = fl.range * 1.1f; L.bClear = .88f * beamAmt;
    }
    float fogAtW(float zmm, vec3 p) const { psx::LightRig L; beamInto(L); return fogAt(zmm) * (1 - psx::beamClear(L, p)); }
    std::vector<std::vector<float>> fogZ; std::vector<u32> fogZKey; std::vector<float> fpFogZ; std::vector<u16> fog555; std::vector<u32> fog888;
    // view depth (mm) of every pixel of a camera, ray cast against the scene (all cores; ~10 ms)
    static std::vector<float> depthMap(const Scene& sc, const psx::Gte& g) {
        using namespace psx; std::vector<float> z(SW * SH, 1e7f); vec3 f = V(g.camR.m[2][0], g.camR.m[2][1], g.camR.m[2][2]);
        int nt = tclamp((int)std::thread::hardware_concurrency(), 1, 16); std::vector<std::thread> th;
        for (int k = 0; k < nt; k++) th.emplace_back([&, k]() { for (int y = k; y < SH; y += nt) for (int x = 0; x < SW; x++) { vec3 d = camRay(g, x + .5f, y + .5f); float t = 200; if (sc.bvh.hit(g.camPos, d, t) >= 0) z[y * SW + x] = t * dot(d, f) * 1000; } });
        for (auto& t : th) t.join(); return z;
    }
    const std::vector<float>& camFogZ(int ci) {
        if ((int)fogZ.size() != (int)bgs.size()) { fogZ.assign(bgs.size(), {}); fogZKey.assign(bgs.size(), 0); }
        if (fogZ[ci].empty() || fogZKey[ci] != bgs[ci].hash) { fogZ[ci] = depthMap(sc, camGte(ci)); fogZKey[ci] = bgs[ci].hash; }
        return fogZ[ci];
    }
    // the baked picture with the fog laid over it (null when there is nothing to fog)
    bool fogBackground(const Background& bg, const std::vector<float>& z, const psx::Gte& g) {
        using namespace psx; if (!S.fog || z.size() != (size_t)SW * SH || fog.farM <= fog.nearM) return false;
        fog555 = bg.c555; fog888 = bg.c888; int fc[3] = { (int)(fog.col.x * 255), (int)(fog.col.y * 255), (int)(fog.col.z * 255) }; bool any = false;
        LightRig B; beamInto(B); vec3 fwd = V(g.camR.m[2][0], g.camR.m[2][1], g.camR.m[2][2]);
        for (int i = 0; i < SW * SH; i++) { if (z[i] >= 1e6f) continue; float f = fogAt(z[i]); if (f <= 0) continue;   // the open sky is beyond the fog
            if (B.beam && z[i] < 1e6f) { vec3 d = camRay(g, i % SW + .5f, i / SW + .5f); vec3 p = g.camPos + d * (z[i] * .001f / tmax(dot(d, fwd), .05f)); f *= 1 - beamClear(B, p); }   // the pixel's world point
            if (f <= 0) continue; any = true; int w = (int)(f * 256);
            auto mixc = [&](int c, int k) { return c + (((fc[k] - c) * w) >> 8); };
            if (i < (int)fog888.size()) { u32 c = fog888[i]; fog888[i] = RGBc(mixc(c & 255, 0), mixc(c >> 8 & 255, 1), mixc(c >> 16 & 255, 2)); }
            if (i < (int)fog555.size()) { u32 c = from555(fog555[i]); fog555[i] = rgb555(mixc(c & 255, 0), mixc(c >> 8 & 255, 1), mixc(c >> 16 & 255, 2)); } }
        return any;
    }

    psx::LightRig rigAt(vec3 c) const {
        psx::LightRig L; L.amb = sc.ambient * 2.6f + V(.10f, .10f, .10f); L.fogCol = fog.col; L.fogNear = fog.nearM * 1000; L.fogFar = fog.farM * 1000;
        beamInto(L); L.fogScale = 1 - psx::beamClear(L, c);   // a figure in the beam comes out of the fog with it
        struct Cand { float score, a; int i; }; std::vector<Cand> best;
        for (size_t i = 0; i < sc.lights.size(); i++) { const Light& l = sc.lights[i]; if (l.sentry) continue; float d = len(l.p - c); if (d > l.radius) continue; float w = 1 - (d / l.radius) * (d / l.radius); float att = w * w * 2.6f * l.power / (1 + d * d * .35f);
            vec3 dl = norm(l.p - c); float vis = sc.bvh.occluded(c, dl, d - .05f) ? .2f : 1.0f; Cand cd = { att * vis * (l.col.x + l.col.y + l.col.z), att * vis, (int)i }; best.push_back(cd); }
        std::sort(best.begin(), best.end(), [](const Cand& a, const Cand& b) { return a.score > b.score; });
        for (size_t k = 0; k < best.size() && L.n < 3; k++) { const Light& l = sc.lights[best[k].i]; L.dir[L.n] = norm(l.p - c); L.col[L.n] = l.col * (powf(tmin(best[k].a, 3.0f), .6f) * .9f); L.n++; }
        return L;
    }
    // the first-person view (camera index FP_CAM): a camera made on the spot, with a background baked on the spot
    static const int FP_CAM = -2; psx::Gte fpG; Background fpBg; int fpFloor = 0; vec3 fpPos;
    // the death screen (ORBIT_CAM): the world switched off, only the figures, seen from a camera circling the body
    static const int ORBIT_CAM = -3; psx::Gte orbitG; int orbitFloor = 0; bool noWorld = false, stageLight = false;
    // first person: your own forearms, hands and the gun, posed by the game each frame (world matrices), drawn in front of everything
    bool fpArms = false; mat3 fpArmR[B_COUNT]; vec3 fpArmP[B_COUNT]; unsigned fpArmMask = 0;
    // watchtower searchlights, filled by the game before frame() (live, never baked): the lamp, where the beam lands,
    // the laser sight and its dot, the siren beacon, a muzzle flash and a tracer when it fires
    struct Beam { vec3 head, spot, spotN = { 0, 1, 0 }; float spotR = 1; bool ground = false; bool laser = false; vec3 laserTo; float beacon = 0, muzzle = 0; bool tracer = false; vec3 tracerTo; int li = -1; };   // li: the scene light it comes from
    // a searchlight beam as a spot light: the cone's own angle with a soft edge, barely fading with distance (a big lamp)
    static Flashlight spotOf(const Beam& b) {
        Flashlight s; s.on = true; vec3 d = b.spot - b.head; float L = tmax(.5f, len(d)); s.pos = b.head; s.dir = d * (1 / L);
        float ang = atanf(b.spotR / L); s.inner = cosf(ang * .55f); s.outer = cosf(ang * 1.2f); s.range = L * 2 + 10; s.power = 3.6f; s.fall = .0004f; s.col = V(1.0f, .95f, .84f); return s; }
    std::vector<Beam> beams;
    // a figure's lights: the scene's, plus a searchlight it stands in (or the death screen's hard key light)
    psx::LightRig rigFor(vec3 c) const {
        if (noWorld && stageLight) { psx::LightRig L; L.amb = V(.30f, .30f, .32f); L.n = 2; L.dir[0] = norm(V(-.4f, .7f, -1)); L.col[0] = V(1.0f, .97f, .9f); L.dir[1] = norm(V(.9f, .2f, -.2f)); L.col[1] = V(.3f, .32f, .38f); L.fogNear = 1e6f; L.fogFar = 2e6f; return L; }   // a plain studio light, for test pictures
        if (noWorld) { psx::LightRig L; L.amb = V(.16f, .09f, .09f); L.n = 2; L.dir[0] = norm(V(.3f, 1, .4f)); L.col[0] = V(1.25f, 1.15f, 1.05f); L.dir[1] = norm(V(-.5f, .2f, -1)); L.col[1] = V(.7f, .08f, .06f); L.fogNear = 1e6f; L.fogFar = 2e6f; return L; }
        psx::LightRig L = rigAt(c);
        for (auto& b : beams) { vec3 d = b.spot - b.head; float bl = len(d); if (bl < .5f) continue; vec3 f = d * (1 / bl), to = c - b.head; float tl = len(to); if (tl < .5f) continue;
            float cosA = dot(to * (1 / tl), f), cosE = cosf(atanf(b.spotR / bl) * 1.25f); if (cosA < cosE) continue; float k = smooth(cosE, 1 - (1 - cosE) * .3f, cosA);
            int s = L.n < 3 ? L.n++ : 2; L.dir[s] = norm(b.head - c); L.col[s] = V(1.5f, 1.45f, 1.3f) * k; L.fogScale = tmin(L.fogScale, .35f); }
        return L;
    }
    // an additive glow sprite in a colour (0..255 per channel)
    void glowCol(const psx::Gte& g, vec3 w, float size, vec3 col, int bias = -60) {
        using namespace psx; float sx, sy, z; if (!g.project(w, sx, sy, z)) return; float r = tmax(.7f, size * g.H / (z / 1000) * .5f); float k = 1 - fogAt(z) * .5f;
        Prim p; p.n = 4; float xs[4] = { sx - r, sx + r, sx - r, sx + r }, ys[4] = { sy - r, sy - r, sy + r, sy + r }; u8 u[4] = { 160, 191, 160, 191 }, v[4] = { 0, 0, 31, 31 };
        for (int i = 0; i < 4; i++) { p.v[i].x = floorf(xs[i]); p.v[i].y = floorf(ys[i]); p.v[i].z = z; p.v[i].u = u[i]; p.v[i].v = v[i]; p.v[i].r = (u8)tclamp((int)(col.x * k * .5f), 0, 255); p.v[i].g = (u8)tclamp((int)(col.y * k * .5f), 0, 255); p.v[i].b = (u8)tclamp((int)(col.z * k * .5f), 0, 255); }
        p.flags = PF_SEMI | PF_3D | PF_MASKPX | PF_ALLSEMI; p.semi = 1; applyTex(p, chr.glow, false); p.maskZ = 0; ot.add((int)z + bias, p);
    }
    // the crawler's eyes: two red points burning in the sockets, each dragging a short glowing trail of where it just was.
    // When it dies they flicker and go out, and the trails shrink away with them.
    struct EyeTrail { vec3 p[2][9]; int n = 0, st = -1; DWORD last = 0; };
    std::map<int, EyeTrail> eyeTrails;
    void crawlerEyes(const psx::Gte& g0, const ActorInst& a) { monsterEyes(g0, a, crawler); }
    // the same burning eyes for every skull monster (crawler, bone worm): m holds where its eyes were drawn
    void monsterEyes(const psx::Gte& g0, const ActorInst& a, const Crawler& crawler) {
        psx::Gte g = g0; g.setObject(mident(), V(0, 0, 0));   // world space (the crawler leaves its last bone's matrix set)
        float on = 1; if (a.st == Z_DEAD) { on = tmax(0.0f, 1 - a.t * .9f); if (a.t > .3f) on *= .55f + .45f * (sinf(a.t * 37) > -.2f ? 1.0f : 0.0f); }   // a dying flicker
        EyeTrail& T = eyeTrails[(int)(a.seed * 977) * 8 + a.look];
        DWORD now = GetTickCount(); if (now - T.last > 150 || T.st != a.st || (T.n && len(T.p[0][0] - crawler.eye[0]) > .5f)) T.n = 0; T.st = a.st;   // a fresh look, or it jumped: no stale trail
        if (now - T.last >= 16 || T.n == 0) { T.last = now; int k = tmin(T.n, 8); for (int i = k; i > 0; i--) { for (int s = 0; s < 2; s++) T.p[s][i] = T.p[s][i - 1]; } for (int s = 0; s < 2; s++) T.p[s][0] = crawler.eye[s]; T.n = tmin(T.n + 1, 9); }
        else for (int s = 0; s < 2; s++) T.p[s][0] = crawler.eye[s];
        if (on <= .01f) return;
        for (int s = 0; s < 2; s++) {
            vec3 e = crawler.eye[s];
            for (int i = 0; i + 1 < T.n; i++) { float f = 1 - (float)i / 8; vec3 a0 = i == 0 ? e : T.p[s][i], a1 = T.p[s][i + 1]; if (len(a1 - a0) < .002f) continue;
                beamLine(g, a0, a1, V(255, 30, 10) * (f * f * .8f * on), 1.6f * f + .4f); }
            glowCol(g, e + crawler.eyeFwd * .012f, .13f * on, V(255, 60, 30) * on, -70); glowCol(g, e + crawler.eyeFwd * .014f, .035f * on, V(255, 230, 200) * on, -72);
        }
    }
    // a thin glowing line in the world (laser, tracer): cut into pieces so the part in front of the camera still draws
    // noMask: this many metres from a are drawn over everything (a laser leaving its lamp through the tower's own platform)
    void beamLine(const psx::Gte& g, vec3 a, vec3 b, vec3 col, float wpx, float noMask = 0) {
        using namespace psx; float L = len(b - a); int n = tclamp((int)(L / 1.5f) + 1, 1, 80);
        if (noMask > 0 && L > noMask + .05f) { vec3 m = a + (b - a) * (noMask / L); beamLineSeg(g, a, m, col, wpx, false); a = m; L = len(b - a); n = tclamp((int)(L / 1.5f) + 1, 1, 80); }
        else if (noMask > 0) { beamLineSeg(g, a, b, col, wpx, false); return; }
        beamLineSeg(g, a, b, col, wpx, true);
    }
    void beamLineSeg(const psx::Gte& g, vec3 a, vec3 b, vec3 col, float wpx, bool masked) {
        using namespace psx; float L = len(b - a); int n = tclamp((int)(L / 1.5f) + 1, 1, 80);
        for (int i = 0; i < n; i++) { vec3 p0 = mix(a, b, (float)i / n), p1 = mix(a, b, (float)(i + 1) / n); Vert v0, v1; bool o0 = g.rtp(p0, v0), o1 = g.rtp(p1, v1);
            if (!o0 && !o1) continue;
            if (o0 != o1) { vec3 good = o0 ? p0 : p1, bad = o0 ? p1 : p0; for (int it = 0; it < 14; it++) { vec3 m = (good + bad) * .5f; Vert vm; if (g.rtp(m, vm)) good = m; else bad = m; }   // clip at the near plane: the line runs right up to the camera
                if (o0) g.rtp(good, v1); else g.rtp(good, v0); }
            float dx = v1.x - v0.x, dy = v1.y - v0.y, dl = sqrtf(dx * dx + dy * dy); if (dl < .01f) { dx = 1; dy = 0; dl = 1; } float ww = wpx * tclamp(2500.0f / tmax(1.0f, (v0.z + v1.z) * .5f), 1.0f, 5.0f); float nx = -dy / dl * ww * .5f, ny = dx / dl * ww * .5f;   // thicker as it comes close
            Prim p; p.n = 4; Vert* q[4] = { &p.v[0], &p.v[1], &p.v[2], &p.v[3] }; *q[0] = v0; *q[1] = v1; *q[2] = v0; *q[3] = v1;
            p.v[0].x += nx; p.v[0].y += ny; p.v[1].x += nx; p.v[1].y += ny; p.v[2].x -= nx; p.v[2].y -= ny; p.v[3].x -= nx; p.v[3].y -= ny;
            for (int k = 0; k < 4; k++) { float f = 1 - fogAt(p.v[k].z) * .45f; p.v[k].r = (u8)tclamp((int)(col.x * f), 0, 255); p.v[k].g = (u8)tclamp((int)(col.y * f), 0, 255); p.v[k].b = (u8)tclamp((int)(col.z * f), 0, 255); }
            p.flags = PF_3D | PF_GOUR | PF_SEMI | PF_ALLSEMI | (masked ? PF_MASKPX : 0); p.semi = 1; p.maskZ = masked ? 0 : 0xffff; ot.add((int)((v0.z + v1.z) * .5f) - 30, p); }
    }
    // window glass, drawn live over the baked view: a tinted pane (half see-through), and when the flashlight is on it,
    // a sheen where the beam lands, a few streaks catching the light, and the torch's own reflection as a hot spot
    int glassLit = 0;   // panes lit by the torch this frame (for the tests)
    float torchAt(vec3 p) const { if (!fl.on) return 0; vec3 d = p - fl.pos; float l = len(d); if (l < .05f || l > fl.range) return 0; float c = dot(d * (1 / l), fl.dir); return smooth(fl.outer, fl.inner, c) * (1 - smooth(fl.range * .5f, fl.range, l)); }
    void drawGlass(const psx::Gte& g0, int cf) {
        using namespace psx; glassLit = 0; if (cf < 0) return; Gte g = g0; g.setObject(mident(), V(0, 0, 0));
        auto put = [&](Prim& p, int semi, int bias) { p.flags = PF_3D | PF_GOUR | PF_SEMI | PF_ALLSEMI | PF_MASKPX; p.semi = (u8)semi; p.maskZ = 0; float zs = 0; for (int i = 0; i < p.n; i++) zs += p.v[i].z; ot.add((int)(zs / p.n) + bias, p); };
        auto rgb = [&](Vert& v, vec3 c) { float f = 1 - fogAt(v.z) * .7f; v.r = (u8)tclamp((int)(c.x * f), 0, 255); v.g = (u8)tclamp((int)(c.y * f), 0, 255); v.b = (u8)tclamp((int)(c.z * f), 0, 255); };
        for (auto& o : sc.openings) {
            if (o.door || !o.glass || !o.paneOk || o.floor != cf) continue; P2 od = sub2(o.b, o.a); float ol = len2d(od); if (ol < .05f) continue; od = P(od.x / ol, od.z / ol); P2 on = P(-od.z, od.x);
            float E = sc.elev(o.floor); P2 a2 = add2(o.a, mul2(on, o.paneOff)), b2 = add2(o.b, mul2(on, o.paneOff)); vec3 A = V(a2.x, E + o.lo, a2.z), Bx = V(b2.x - a2.x, 0, b2.z - a2.z), Up = V(0, o.hi - o.lo, 0);
            vec3 n = V(on.x, 0, on.z); if (dot(n, g.camPos - A) < 0) n = n * -1.0f;
            const int GX = 6, GY = 6; vec3 P_[GX + 1][GY + 1]; float I[GX + 1][GY + 1]; float Isum = 0;
            for (int i = 0; i <= GX; i++) for (int j = 0; j <= GY; j++) { P_[i][j] = A + Bx * ((float)i / GX) + Up * ((float)j / GY) + n * .005f; I[i][j] = torchAt(P_[i][j]); Isum += I[i][j]; }
            vec3 tint = o.tint * 255;
            for (int i = 0; i < GX; i++) for (int j = 0; j < GY; j++) {
                Prim p; p.n = 4; if (!g.rtp(P_[i][j + 1], p.v[0]) || !g.rtp(P_[i + 1][j + 1], p.v[1]) || !g.rtp(P_[i][j], p.v[2]) || !g.rtp(P_[i + 1][j], p.v[3])) continue;
                // the glass: the outside seen through the tint (average blend), a little brighter at the edges
                Prim q = p; int ix[4] = { i, i + 1, i, i + 1 }, jy[4] = { j + 1, j + 1, j, j };
                for (int k = 0; k < 4; k++) { float edge = (ix[k] == 0 || ix[k] == GX || jy[k] == 0 || jy[k] == GY) ? 1.25f : 1.0f; rgb(q.v[k], tint * edge); } put(q, 0, -8);
                // the beam's sheen on it (additive)
                float mx = tmax(tmax(I[i][j], I[i + 1][j]), tmax(I[i][j + 1], I[i + 1][j + 1])); if (mx > .01f) { Prim s = p; for (int k = 0; k < 4; k++) rgb(s.v[k], fl.col * (I[ix[k]][jy[k]] * 70) + o.tint * (I[ix[k]][jy[k]] * 90)); put(s, 1, -9); }
            }
            if (Isum < .05f) continue; glassLit++; float Iavg = Isum / ((GX + 1) * (GY + 1));
            // streaks: thin diagonal bands of smeared glass catching the light
            for (int st = 0; st < 3; st++) { float u0 = .15f + st * .27f + .05f * sinf(st * 3.1f), w = .014f + .012f * st;
                vec3 c0 = A + Bx * u0, c1 = A + Bx * (u0 + w), c2 = A + Bx * (u0 + .35f) + Up, c3 = A + Bx * (u0 + .35f + w) + Up; float Ic = torchAt(A + Bx * (u0 + .2f) + Up * .5f) * .6f + Iavg * .4f;
                if (u0 + .35f + w > 1) continue; Prim p; p.n = 4; if (!g.rtp(c2 + n * .006f, p.v[0]) || !g.rtp(c3 + n * .006f, p.v[1]) || !g.rtp(c0 + n * .006f, p.v[2]) || !g.rtp(c1 + n * .006f, p.v[3])) continue;
                for (int k = 0; k < 4; k++) rgb(p.v[k], fl.col * (Ic * 42)); put(p, 1, -10); }
            // the torch reflected in the pane: mirror its position through the glass and see where the line from the eye to it crosses
            vec3 Lp = fl.pos - n * (2 * dot(fl.pos - A, n)); vec3 dv = Lp - g.camPos; float dn = dot(dv, n);
            if (fabsf(dn) > 1e-4f) { float s_ = dot(A - g.camPos, n) / dn; if (s_ > 0 && s_ < 1) { vec3 H = g.camPos + dv * s_; float u = dot(H - A, Bx) / dot(Bx, Bx), v = dot(H - A, Up) / dot(Up, Up);
                if (u > .02f && u < .98f && v > .02f && v < .98f) { vec3 toH = H - fl.pos; float k = torchAt(H) + smooth(.3f, .95f, dot(norm(toH), fl.dir)) * .5f; if (k > .02f) { float d = len(H - g.camPos) + len(H - fl.pos);
                    glowCol(g, H + n * .01f, tclamp(.9f / tmax(.6f, d * .25f), .12f, .9f), V(255, 245, 225) * tmin(1.0f, k * 1.3f), -12); glowCol(g, H + n * .01f, .06f, V(255, 255, 255) * tmin(1.0f, k * 1.5f), -13); } } } }
        }
    }
    void drawBeams(const psx::Gte& g0, const std::string& camName = "") {
        using namespace psx; Gte g = g0; g.setObject(mident(), V(0, 0, 0));
        auto put = [&](Prim& p, int mb) { p.flags = PF_3D | PF_GOUR | PF_SEMI | PF_ALLSEMI | PF_MASKPX; p.semi = 1; p.maskZ = (u16)mb; float zs = 0; for (int i = 0; i < p.n; i++) zs += p.v[i].z; ot.add((int)(zs / p.n) - 20, p); };
        auto col = [&](Vert& v, float I, float fogK) { float k = I * (1 - fogAt(v.z) * fogK); v.r = (u8)tclamp((int)(k * .92f), 0, 255); v.g = (u8)tclamp((int)(k * .92f), 0, 255); v.b = (u8)tclamp((int)(k * .82f), 0, 255); };
        // a world polygon (corners in order) cut at the camera's near plane, so the light runs right up to the lens instead of
        // whole pieces dropping out where a corner passes behind it
        vec3 cfw = V(g.camR.m[2][0], g.camR.m[2][1], g.camR.m[2][2]);
        auto poly = [&](const vec3* P, const float* I, int n, float fogK, int mb = 0) {   // mb: extra depth-mask bias in mm (the pool lies on bumpy mud / slab)
            const float nz = g.nearMM / 1000.0f + .03f; vec3 Q[10]; float J[10]; int m = 0;
            for (int i = 0; i < n; i++) { vec3 a = P[i], b = P[(i + 1) % n]; float da = dot(a - g.camPos, cfw) - nz, db = dot(b - g.camPos, cfw) - nz;
                if (da >= 0) { Q[m] = a; J[m++] = I[i]; } if ((da >= 0) != (db >= 0)) { float t = da / (da - db); Q[m] = mix(a, b, t); J[m++] = I[i] + (I[(i + 1) % n] - I[i]) * t; } }
            if (m < 3) return; Vert v[10]; for (int k = 0; k < m; k++) { if (!g.rtp(Q[k], v[k])) return; col(v[k], J[k] * (mb ? 1.0f : smooth(.15f, 2.5f, len(Q[k] - g.camPos))), fogK); }   // the beam thins out right at the lens: no hard cut
            for (int k = 1; k + 1 < m; k++) { Prim p; p.n = 3; p.v[0] = v[0]; p.v[1] = v[k]; p.v[2] = v[k + 1]; put(p, mb); } };
        for (auto& b : beams) {
            vec3 d = b.spot - b.head; float L = len(d);
            if (L > .5f) {
                vec3 f = d * (1 / L), u = norm(cross(f, fabsf(f.y) < .9f ? V(0, 1, 0) : V(1, 0, 0))), w = cross(f, u); const int N = 14, S = 12;
                // each edge of the cone runs from the lamp to exactly where it meets the ground, so cone and pool join up
                vec3 n = b.spotN; vec3 A[N + 1], Bp[N + 1];
                for (int i = 0; i <= N; i++) { float an = i * 2 * PI / N; vec3 off = u * cosf(an) + w * sinf(an); A[i] = b.head + off * .25f; vec3 aim = b.spot + off * b.spotR, dir = aim - A[i];
                    float dn = dot(dir, n); float s_ = b.ground && dn < -1e-3f ? dot(b.spot - A[i], n) / dn : 1.0f; Bp[i] = A[i] + dir * tclamp(s_, .2f, 3.0f);
                    if (b.ground) { vec3 q = Bp[i] - b.spot; float ql = len(q), mx = b.spotR * 1.5f; if (ql > mx) Bp[i] = b.spot + q * (mx / ql); } }   // a grazing beam's ellipse is kept from smearing far across the ground
                // the beam itself, always the whole way: even with the lamp off screen, behind the camera, or the lens inside the beam
                bool lampSeen = b.li < 0 || b.li >= (int)sc.lights.size() || sc.lights[b.li].coneIn(camName);   // the cone only shows in the light's chosen cameras
                // a real cone from the lamp to the ground, front faces only (no back faces, so the two sides never pile up).
                // Each corner is brighter the more squarely it faces you and fades at the silhouette, so it reads as a
                // volume of light rather than a hard-edged shell. Seen from inside the cone, nothing is drawn.
                if (lampSeen) {
                    for (int k = 0; k < S; k++) { float t0 = (float)k / S, t1 = (float)(k + 1) / S; float I0 = 85 * (1 - t0) * (1 - t0) + 22, I1 = 85 * (1 - t1) * (1 - t1) + 22;
                        vec3 c0 = mix(b.head, b.spot, t0), c1 = mix(b.head, b.spot, t1);
                        for (int i = 0; i < N; i++) {
                            vec3 Pq[4] = { mix(A[i], Bp[i], t0), mix(A[i + 1], Bp[i + 1], t0), mix(A[i + 1], Bp[i + 1], t1), mix(A[i], Bp[i], t1) };
                            vec3 mid = (Pq[0] + Pq[1] + Pq[2] + Pq[3]) * .25f, nr = cross(Pq[1] - Pq[0], Pq[3] - Pq[0]); if (dot(nr, mid - (c0 + c1) * .5f) < 0) nr = nr * -1.0f;   // pointing out of the cone
                            if (dot(nr, g.camPos - mid) <= 0) continue;   // a back face
                            float Iq[4]; for (int q = 0; q < 4; q++) { vec3 rad = Pq[q] - (q < 2 ? c0 : c1); float rl = len(rad); vec3 vw = g.camPos - Pq[q]; float vl = len(vw);
                                float face = rl > 1e-4f && vl > 1e-4f ? clampf(dot(rad * (1 / rl), vw * (1 / vl)), 0, 1) : 1; Iq[q] = (q < 2 ? I0 : I1) * 1.5f * powf(face, .8f); }
                            poly(Pq, Iq, 4, .55f); } } }
                // no pool decal: where it lands the beam lights the ground and walls per vertex, like the flashlight (see spotOf)
            }
            glowCol(g, b.head, 1.3f, V(255, 250, 225));   // the lamp's glare
            if (b.laser) { vec3 lo = b.head + V(0, -.25f, 0), dd = lo - g.camPos; float dl = len(dd), t = dl - 1.6f; bool seen = dl < 2.2f || sc.bvh.hit(g.camPos + dd * (.5f / dl), dd * (1 / dl), t) < 0;   // only when the lamp itself is in view
                beamLine(g, lo, b.laserTo, V(210, 14, 10), 1.1f, seen ? 3.5f : 0); glowCol(g, b.head + V(0, -.25f, 0), .18f, V(255, 40, 30), -90); glowCol(g, b.laserTo, .22f, V(255, 40, 30), -90); glowCol(g, b.laserTo, .07f, V(255, 220, 200), -95); }
            if (b.beacon > 0) glowCol(g, b.head + V(0, 1.7f, 0), .5f + 1.4f * b.beacon, V(255, 30, 20) * (.4f + .6f * b.beacon));
            if (b.muzzle > 0) glowCol(g, b.head + V(0, -.25f, 0), 3.5f * b.muzzle, V(255, 230, 170));
            if (b.tracer) beamLine(g, b.head + V(0, -.25f, 0), b.tracerTo, V(255, 210, 120), 1.6f);
        }
    }
    psx::Gte camGte(int ci) const { if (ci == FP_CAM) return fpG; if (ci == ORBIT_CAM) return orbitG; psx::Gte g; if (ci >= 0 && ci < (int)sc.cams.size()) g.setCamera(sc.cams[ci].pos, sc.cams[ci].tgt, sc.cams[ci].fov); else g.setCamera(V(0, 2, 5), V(0, 1, 0), 50); return g; }

    bool rtFrame = false;   // this frame draws the rooms as live polygons (not the baked pictures)
    void frame(int ci, bool realtime, bool withActor, const Key& pose, vec3 pos, float yaw, float breath, const std::vector<Spark>* sparks, float flash, float fade, vec3 muzzle) {
        rtFrame = realtime;
        using namespace psx; gpu.beginFrame(); ot.clear(); Gte g = camGte(ci);
        bool fp = ci == FP_CAM; bool useBg = !realtime && !noWorld && (fp ? fpBg.ok : fresh(ci)); int cf = fp ? fpFloor : ci == ORBIT_CAM ? orbitFloor : ci >= 0 && ci < (int)sc.cams.size() ? sc.cams[ci].floor : -1;
        if (noWorld) { fl.on = false; spots.clear(); }
        else for (auto& b : beams) spots.push_back(spotOf(b));   // each searchlight lights the world the flashlight's way
        bool lit = anySpot(); if (lit) computeFlash(cf);
        updateBeam();
        if (noWorld) { gpu.clearDraw(0); gpu.bgMask = 0; }
        else if (useBg) { const Background& bg = fp ? fpBg : bgs[ci];
            if (fogBackground(bg, fp ? fpFogZ : camFogZ(ci), g)) gpu.loadBackground(fog555.data(), fog888.empty() ? 0 : fog888.data()); else gpu.loadBackground(bg.c555.data(), bg.c888.data());
            gpu.bgMask = bg.depth.data(); if (lit) flashPass(g); }
        else { gpu.clearDraw(0); gpu.bgMask = 0; LightRig fr = rigAt(V(0, 0, 0)); wm.draw(ot, g, fr, -1, cf, lit ? &flashCols : 0, liveArea >= 0 ? &roomArea : 0, liveArea); }
        if (!noWorld) { drawBeams(g, ci >= 0 && ci < (int)sc.cams.size() ? sc.cams[ci].name : std::string("")); drawGlass(g, cf); }
        if (withActor) {
            LightRig L = rigFor(pos + V(0, 1.1f, 0)); for (auto& s : spots) spotRig(s, L, pos + V(0, 1.1f, 0));   /* caught in the searchlight */
            if (flash > 0 && L.n > 0) { int k = L.n < 3 ? L.n++ : 2; L.dir[k] = norm(muzzle - (pos + V(0, 1.1f, 0))); L.col[k] = V(1.6f, 1.3f, .8f) * flash; }
            chr.shadow(ot, g, pos, .85f); chr.draw(ot, g, L, pose, pos, yaw, breath);
            if (flash > 0) chr.glowAt(ot, g, muzzle, .45f * flash + .1f, 1);
        }
        for (auto& pl : pools) pool(g, pl);
        // items (pickup boxes) are never baked: drawn live, lit like the figures, with a slow glint so they can be spotted
        if (!noWorld) { Gte gg = g; gg.setObject(mident(), V(0, 0, 0)); float tt = GetTickCount() / 1000.0f;
          for (size_t bi = 0; bi < sc.boxes.size(); bi++) { const Box& b = sc.boxes[bi]; if (!b.pickup || (cf >= 0 && b.floor != cf) || (liveArea >= 0 && areaAt(b.floor, b.c, liveArea) != liveArea) || std::find(taken.begin(), taken.end(), b.name) != taken.end()) continue;
            float c = cosf(b.yaw * PI / 180), s = sinf(b.yaw * PI / 180); vec3 C = V(b.c.x, sc.elev(b.floor) + b.y + b.h * .5f, b.c.z);
            LightRig L = rigAt(C); flashRig(L, C); box(gg, L, C, V(c, 0, s) * (b.w * .5f), V(0, b.h * .5f, 0), V(-s, 0, c) * (b.d * .5f), b.col * 1.4f, -1);
            float ph = fmodf(tt * .7f + bi * .37f, 1.0f); if (ph < .18f) chr.glowAt(ot, gg, C + V(0, b.h * .5f + .02f, 0), .05f * sinf(ph / .18f * PI) + .01f, 1); } }
        if (fl.on) chr.glowAt(ot, g, fl.pos, .16f, 1);
        for (auto& a : extras) { LightRig L = rigFor(a.pos + V(0, 1.1f, 0)); flashRig(L, a.pos + V(0, 1.1f, 0)); if (flash > 0 && L.n > 0 && len(muzzle - a.pos) < 6) { int k = L.n < 3 ? L.n++ : 2; L.dir[k] = norm(muzzle - (a.pos + V(0, 1.1f, 0))); L.col[k] = V(1.6f, 1.3f, .8f) * flash; }
            if (a.look == ZK_CRAWLER) { chr.shadow(ot, g, a.pos, 2.3f); vec3 hp3 = crawler.draw(ot, g, L, a.pos, a.yaw, a.st, a.t, a.seed, a.gait);
                float pulse = .75f + .25f * sinf(a.t * 5.5f + a.seed); if (a.st == Z_DEAD) pulse *= tmax(0.0f, 1 - a.t * .5f); if (pulse > .02f) glowCol(g, hp3 + fwdOf(a.yaw) * .1f, .55f * pulse, V(190, 30, 10) * pulse);
                crawlerEyes(g, a); continue; }
            if (a.look == ZK_WORM) { chr.shadow(ot, g, a.pos + fwdOf(a.yaw) * -1.2f, 3.0f); vec3 m = worm.draw(ot, g, L, a.pos, a.yaw, a.st, a.t, a.seed, a.gait);
                monsterEyes(g, a, worm);   // the crawler's burning orange-red eyes and their trails
                if (a.st == Z_ATTACK && a.t > .3f && a.t < 1.05f) glowCol(g, m, .2f, V(90, 230, 50), -60);   // bile welling in the mouth
                continue; }
            chr.shadow(ot, g, a.pos, .85f); zom[tclamp(a.look, 0, ZK_COUNT - 1)].draw(ot, g, L, a.pose, a.pos, a.yaw, 0); }
        if (sparks) for (auto& s : *sparks) { if (s.kind == 1) blood(g, s.p, .035f + .02f * s.life);
            else if (s.kind == 2) { glowCol(g, s.p, .09f + .05f * tmin(1.0f, s.life), V(70, 200, 40), -20); glowCol(g, s.p, .035f, V(170, 255, 120), -22); }   // bile: a green glob with a hot core
            else chr.glowAt(ot, g, s.p, .05f + .05f * s.life, 1); }
        if (fp && fpArms) { vec3 c = fpArmP[B_GUN]; LightRig L = rigFor(c); flashRig(L, c); if (fl.on && L.n < 3) { L.dir[L.n] = norm(V(0, 1, 0) - (fl.dir * .3f)); L.col[L.n] = V(.25f, .24f, .22f); L.n++; }   /* the torch spills back onto your hands */
            if (flash > 0 && L.n > 0) { int k = L.n < 3 ? L.n++ : 2; L.dir[k] = norm(muzzle - c); L.col[k] = V(1.6f, 1.3f, .8f) * flash; }
            chr.drawParts(ot, g, L, fpArmR, fpArmP, 0, fpArmMask, 1); fpArms = false; }
        ot.draw(gpu); overlays(flash, fade); extras.clear(); pools.clear(); beams.clear(); spots.clear(); fl.on = false;
    }
    // a surface colour (sRGB albedo) lit the way the backgrounds are baked: the scene's lights with shadows, the ambient,
    // the exposure and the bake's tone curve, plus the flashlight on top the way its additive pass adds it
    vec3 litColor(vec3 p, vec3 n, vec3 alb) const {
        vec3 E = irradiance(sc, p + n * .02f, n, 0, 1, 0x2468u); vec3 c = V(s2l(alb.x), s2l(alb.y), s2l(alb.z)) * E * sc.bake.exposure;
        vec3 o = V(l2s(1 - expf(-c.x * 1.5f)), l2s(1 - expf(-c.y * 1.5f)), l2s(1 - expf(-c.z * 1.5f)));
        if (anySpot()) o += alb * flashAt(p, n);
        return V(clampf(o.x, 0, 1), clampf(o.y, 0, 1), clampf(o.z, 0, 1));
    }
    static void setRGB(psx::Vert& v, vec3 c) { v.r = (u8)(c.x * 255 + .5f); v.g = (u8)(c.y * 255 + .5f); v.b = (u8)(c.z * 255 + .5f); }
    // a blood droplet: a small flat dark-red square facing the camera, lit where it is
    void blood(const psx::Gte& g, vec3 w, float size) {
        using namespace psx; float sx, sy, z; if (!g.project(w, sx, sy, z)) return; float r = tmax(.6f, size * g.H / (z / 1000) * .5f); Prim p; p.n = 4;
        vec3 toCam = g.camPos - w; vec3 lc = noWorld ? V(.62f, .04f, .03f) : litColor(w, len(toCam) > 1e-4f ? norm(toCam) : V(0, 1, 0), V(.62f, .04f, .03f));
        float xs[4] = { sx - r, sx + r, sx - r, sx + r }, ys[4] = { sy - r, sy - r, sy + r, sy + r }; if (!noWorld) lc = mix(lc, fog.col, fogAtW(z, w)); for (int i = 0; i < 4; i++) { p.v[i].x = xs[i]; p.v[i].y = ys[i]; p.v[i].z = z; setRGB(p.v[i], lc); }
        p.flags = 0; p.maskZ = (u16)tclamp((int)z, 0, 65534); ot.add((int)z - 40, p);
    }
    // a blood pool: a ragged dark disc lying on the floor (a fan of quads)
    void pool(psx::Gte& g, const Pool& pl) {
        using namespace psx; g.setObject(mident(), V(0, 0, 0)); const int N = 10; vec3 c = pl.p + V(0, .01f, 0); vec3 rim[N];
        for (int i = 0; i < N; i++) { float a = i * 2 * PI / N; float rr = pl.r * (.75f + .35f * hashf(i, (int)(pl.seed * 100), 3)); rim[i] = c + V(cosf(a) * rr, 0, sinf(a) * rr); }
        // lit per vertex (gouraud), so a flashlight edge or a lamp's falloff runs across the pool like it does across the floor
        const vec3 alb = V(.42f, .02f, .02f), up = V(0, 1, 0); vec3 cc = noWorld ? V(.5f, .03f, .03f) : litColor(c, up, alb), rc[N]; for (int i = 0; i < N; i++) rc[i] = noWorld ? V(.3f, .015f, .015f) : litColor(rim[i], up, alb);
        for (int i = 0; i < N; i += 2) { vec3 q[4] = { c, rim[i], rim[(i + 1) % N], rim[(i + 2) % N] }; vec3 qc[4] = { cc, rc[i], rc[(i + 1) % N], rc[(i + 2) % N] }; Prim p; p.n = 4; float zs = 0; bool ok = true;
            int ord[4] = { 0, 1, 3, 2 }; float zmax = 0; for (int k = 0; k < 4; k++) { if (!g.rtp(q[ord[k]], p.v[k])) { ok = false; break; } zs += p.v[k].z; zmax = tmax(zmax, p.v[k].z); setRGB(p.v[k], noWorld ? qc[ord[k]] : mix(qc[ord[k]], fog.col, fogAtW(p.v[k].z, q[ord[k]]))); }
            if (!ok) continue; p.flags = PF_3D | PF_GOUR; int z = (int)(zs / 4); p.maskZ = (u16)tclamp(z, 0, 65534);
            // sorted by its FARTHEST corner: a body (or a limb) lying anywhere in the pool is always painted over it, not
            // under it - by its average a big pool sorted in front of the arm stretched out near its far edge. Live room
            // polygons sort by their average too, so there the old key stays (the floor must not cover the pool)
            ot.add(rtFrame && !noWorld ? z + 150 : (int)zmax + 60, p); }
    }
    void overlays(float flash, float fade) {
        using namespace psx;
        auto tile = [&](int c, int semi) { Prim p; p.n = 4; p.flags = PF_SEMI; p.semi = (u8)semi; float xs[4] = { 0, SW, 0, SW }, ys[4] = { 0, 0, SH, SH }; for (int i = 0; i < 4; i++) { p.v[i].x = xs[i]; p.v[i].y = ys[i]; p.v[i].z = 1; p.v[i].r = p.v[i].g = p.v[i].b = (u8)c; } gpu.draw(p); };
        if (flash > .5f) tile((int)(flash * 160), 3);
        if (fade > 0) tile((int)tclamp(fade * 255, 0.0f, 255.0f), 2);
    }
    // a lit, optionally textured world-space quad (Z order) straight into the OT
    void quad(const psx::Gte& g, const psx::LightRig& L, const vec3* p, vec3 n, vec3 col, int tex, float uvw = 31.9f) {
        using namespace psx; if (dot(n, g.camPos - p[0]) <= 0) return; Prim q; q.n = 4; float zs = 0; vec3 c = lightNormal(L, n) * col; u8 U[4] = { 0, (u8)uvw, 0, (u8)uvw }, Vv[4] = { 0, 0, (u8)uvw, (u8)uvw };
        for (int i = 0; i < 4; i++) { if (!g.rtp(p[i], q.v[i])) return; zs += q.v[i].z; q.v[i].r = (u8)tclamp((int)(c.x * 128), 0, 255); q.v[i].g = (u8)tclamp((int)(c.y * 128), 0, 255); q.v[i].b = (u8)tclamp((int)(c.z * 128), 0, 255); q.v[i].u = U[i]; q.v[i].v = Vv[i]; fogVert(L, q.v[i]); }
        q.flags = PF_GOUR | PF_3D; if (tex >= 0) applyTex(q, wm.tex[tex], true); ot.add((int)(zs / 4), q);
    }
    void box(const psx::Gte& g, const psx::LightRig& L, vec3 c, vec3 hx, vec3 hy, vec3 hz, vec3 col, int tex, int frontTex = -2) {
        vec3 ax[3] = { hx, hy, hz };
        for (int a = 0; a < 3; a++) for (int s = -1; s <= 1; s += 2) { vec3 n = ax[a] * (float)s, u = ax[(a + 1) % 3], v = ax[(a + 2) % 3]; vec3 o = c + n; vec3 p[4] = { o - u + v, o + u + v, o - u - v, o + u - v };
            if (s < 0) { std::swap(p[0], p[1]); std::swap(p[2], p[3]); } quad(g, L, p, norm(n), col, (a == 2 && frontTex != -2) ? frontTex : tex); }
    }
    // the door-opening scene (t 0..1): a door in the dark swinging away while the view pushes in
    // hingeRight: the hinge is on the viewer's right; pull: the door swings toward the viewer instead of away
    void doorScene(float t, bool stairs, bool hingeRight = false, bool pull = false) {
        using namespace psx; gpu.beginFrame(); ot.clear(); gpu.clearDraw(0); gpu.bgMask = 0;
        float e = smooth(0, 1, t), open = smooth(.22f, .85f, t); float camX = hingeRight ? -.12f : .12f; if (pull) camX = hingeRight ? -.2f : .2f;
        float camZ = 2.7f - (pull ? 1.0f : 1.5f) * e;   // a door swinging toward us leaves less room to push in
        Gte g; g.setCamera(V(camX, 1.25f, camZ), V(0, 1.05f, -2), 52); g.setObject(mident(), V(0, 0, 0));
        LightRig L; L.n = 1; L.dir[0] = norm(V(.35f, .55f, .8f)); L.col[0] = V(1.0f, .9f, .75f); L.amb = V(.12f, .11f, .1f); L.fogNear = 1500; L.fogFar = 5200;
        float W = 1.0f, H = 2.1f, T = .05f; float a = open * (pull ? 1.6f : 1.85f); float sx = hingeRight ? -1.0f : 1.0f, sz = pull ? -1.0f : 1.0f;
        vec3 hinge = V(-W / 2 * sx, 0, 0), along = V(cosf(a) * sx, 0, -sinf(a) * sz), thick = V(sinf(a) * sx * sz, 0, cosf(a));
        box(g, L, hinge + along * (W / 2) + V(0, H / 2, 0), along * (W / 2), V(0, H / 2, 0), thick * (T / 2), V(1, 1, 1), doorTex);
        vec3 fc = V(.6f, .55f, .5f);
        box(g, L, V(-W / 2 - .08f, H / 2 + .05f, 0), V(.08f, 0, 0), V(0, H / 2 + .05f, 0), V(0, 0, .12f), fc, frameTex);
        box(g, L, V(W / 2 + .08f, H / 2 + .05f, 0), V(.08f, 0, 0), V(0, H / 2 + .05f, 0), V(0, 0, .12f), fc, frameTex);
        box(g, L, V(0, H + .08f, 0), V(W / 2 + .16f, 0, 0), V(0, .08f, 0), V(0, 0, .12f), fc, frameTex);
        if (stairs) for (int i = 0; i < 8; i++) box(g, L, V(0, .09f + i * .18f, -.4f - i * .28f), V(.48f, 0, 0), V(0, .09f, 0), V(0, 0, .14f), V(.5f, .45f, .4f), frameTex);
        ot.draw(gpu); overlays(0, tclamp(1 - t * 8, 0.0f, 1.0f) + tclamp((t - .88f) * 8, 0.0f, 1.0f));
    }
};

struct Game {
    Engine* E = 0; int cam = 0, floor = 0; bool camLocked = false; float fadeT = 0; int transition = 0;
    vec3 pos = { 0, 0, 0 }; float yaw = 0, t = 0, animT = 0, flash = 0, fireCool = 0, pushT = 0, tpRecoil = 0; int anim = A_IDLE, lastAnim = A_IDLE; float blendT = 1; Key lastPose;
    bool torch = true;   // the flashlight (Q)
    bool realtime = false, showVram = false, showMask = false, showZones = false, camRel = false, help = false, holding = false; vec3 holdF, holdR;
    // door transition: phase 1 fade out, 2 door scene, 3 fade in at the destination
    int doorPhase = 0, doorIdx = -1; float doorT = 0; vec3 doorDest; float doorYaw = 0; int doorFloor = 0; bool doorStairs = false, doorHingeRight = false, doorPull = false;
    std::vector<Spark> sparks; std::string note; float noteT = 0; int frames = 0;
    // enemies: spawned from the scene's enemy lines at play start
    struct Zombie { std::string name; int floor = 0; vec3 pos; float yaw = 0; int hp = 5; int st = Z_IDLE; float stT = 0, seed = 0, cool = 0, blendT = 1, poolR = 0, stun = 0, stunAt = 2; bool aware = false, bit = false; Key from;
        std::vector<P2> path; float replan = 0; int look = 0; float gait = 0; int area = -1; float senseR = 3, quietR = 7, loudR = 14; };
    // noises the enemies can hear: NOISE_STEP (running feet) reaches the quiet ring, NOISE_LOUD (gunshots; later
    // firecrackers and such) the loud ring. Heard = aware of you.
    enum { NOISE_STEP = 1, NOISE_LOUD = 2 };
    void makeNoise(vec3 at, int level) { for (auto& z : zs) { if (!here(z) || z.st == Z_DEAD || z.aware) continue; vec3 d = at - z.pos; d.y = 0; if (len(d) < (level >= NOISE_LOUD ? z.loudR : z.quietR)) z.aware = true; } }   // area: the place it belongs to (it never leaves it)
    int myArea = -1;   // the area you stand in: only it is live
    bool here(const Zombie& z) const { return z.floor == floor && (z.area < 0 || myArea < 0 || z.area == myArea); }
    int areaFloor = -1;
    void updateArea() { if (areaFloor != floor) { myArea = -1; areaFloor = floor; } myArea = E->areaAt(floor, P(pos.x, pos.z), myArea); if (myArea < 0) { int c = cam >= 0 && cam < (int)E->sc.cams.size() ? E->areaAt(floor, P(E->sc.cams[cam].pos.x, E->sc.cams[cam].pos.z), -1) : -1; myArea = c; } E->liveArea = myArea; }
    bool nearTransition(int f, P2 p, float r) const { for (auto& o : E->sc.openings) if (o.door && o.type == DOOR_TRANSITION && o.floor == f && segDist(p, o.a, o.b) < r) return true; return false; }   // gait: the crawler's walk cycle, advanced as it moves   // path: waypoints around obstacles toward you (re-planned twice a second)
    // can something walk straight from a to b on this floor (the walk mask keeps a body's width off walls and boxes)
    bool clearLine(int f, P2 a, P2 b) const { const Scene& sc = E->sc; float L = len2d(sub2(b, a)); int n = (int)(L / .08f) + 1; for (int i = 1; i <= n; i++) { P2 p = add2(a, mul2(sub2(b, a), (float)i / n)); if (!sc.walk(f, p.x, p.z) && len2d(sub2(p, b)) > .3f) return false; } return true; }
    // A* over the walk mask in 25 cm cells (8 directions, no corner cutting), smoothed to the cell centres it passes
    std::vector<P2> findPath(int f, P2 a, P2 b) const {
        const Scene& sc = E->sc; std::vector<P2> out; if (f < 0 || f >= (int)sc.grids.size()) return out; const WalkGrid& G = sc.grids[f]; const float C = .25f;
        int nx = (int)(G.nx * G.cell / C) + 1, nz = (int)(G.nz * G.cell / C) + 1; if (nx <= 0 || nz <= 0) return out;
        auto ctr = [&](int i, int k) { return P(G.x0 + (i + .5f) * C, G.z0 + (k + .5f) * C); };
        std::vector<signed char> wk((size_t)nx * nz, -1); auto ok = [&](int i, int k) -> bool { if (i < 0 || k < 0 || i >= nx || k >= nz) return false; signed char& w = wk[(size_t)k * nx + i]; if (w < 0) { P2 c = ctr(i, k); w = sc.walk(f, c.x, c.z) ? 1 : 0; } return w == 1; };
        auto cellOf = [&](P2 p, int& i, int& k) { i = (int)floorf((p.x - G.x0) / C); k = (int)floorf((p.z - G.z0) / C);
            if (ok(i, k)) return true; for (int r = 1; r < 6; r++) for (int dk = -r; dk <= r; dk++) for (int di = -r; di <= r; di++) if (ok(i + di, k + dk)) { i += di; k += dk; return true; } return false; };
        int si, sk, gi, gk; if (!cellOf(a, si, sk) || !cellOf(b, gi, gk)) return out;
        std::vector<float> gc((size_t)nx * nz, 1e30f); std::vector<int> from((size_t)nx * nz, -1); typedef std::pair<float, int> QE; std::vector<QE> heap;
        auto hfn = [&](int i, int k) { float dx = (float)abs(i - gi), dz = (float)abs(k - gk); return (dx + dz) + (1.4142f - 2) * tmin(dx, dz); };
        int s = sk * nx + si, goal = gk * nx + gi; gc[s] = 0; heap.push_back(QE(-hfn(si, sk), s)); int exp = 0;
        while (!heap.empty() && exp++ < 60000) { std::pop_heap(heap.begin(), heap.end()); int c = heap.back().second; heap.pop_back(); if (c == goal) break; int ci = c % nx, ck = c / nx;
            for (int d = 0; d < 8; d++) { static const int DI[8] = { 1, -1, 0, 0, 1, 1, -1, -1 }, DK[8] = { 0, 0, 1, -1, 1, -1, 1, -1 }; int ni = ci + DI[d], nk = ck + DK[d]; if (!ok(ni, nk)) continue;
                if (d >= 4 && (!ok(ci + DI[d], ck) || !ok(ci, ck + DK[d]))) continue; float ng = gc[c] + (d >= 4 ? 1.4142f : 1.0f); int n = nk * nx + ni;
                if (ng < gc[n]) { gc[n] = ng; from[n] = c; heap.push_back(QE(-(ng + hfn(ni, nk)), n)); std::push_heap(heap.begin(), heap.end()); } } }
        if (from[goal] < 0 && goal != s) return out;
        for (int c = goal; c >= 0 && c != s; c = from[c]) out.push_back(ctr(c % nx, c / nx)); std::reverse(out.begin(), out.end()); out.push_back(b); return out;
    }
    std::vector<Zombie> zs; int hp = 100; float hurtT = 0, deadT = -1, dmgFlash = 0, aimTurnT = 0, aimYaw = 0; vec3 knock = { 0, 0, 0 }; bool wasAim = false; int shotsHit = 0, bites = 0;
    // dying: deathR is real time since death (deadT runs slowed down at first). Slow motion while you fall, a fade to
    // black, then the death screen: the world switched off, the camera circling your body as it bleeds out
    // poison (the worm's bile): POISON_T seconds of losing a point of health every POISON_TICK; it wears off, it never kills
    float poisonT = 0, poisonTick = 0, bileCool = 0; static constexpr float POISON_T = 30, POISON_TICK = 1.2f; int bileHits = 0;
    float deathR = -1, corpsePool = 0, dripT = 0; static constexpr float DEATH_SCREEN = 4.1f, DEATH_SLOW = 3.3f; /* slow motion until DEATH_SLOW, then the fade to the death screen */ int deathCause = 0;   // 1 bitten, 2 shot
    int respFloor = 0; vec3 respPos = { 0, 0, 0 }; float respYaw = 0;   // "try again" puts you back where you last came in
    // watchtower searchlights (lights marked sentry): 0 sweeping at random, 1 laser on you, 2 siren, 3 fired
    struct Sentry { int li = -1; vec3 spot, spotTgt, dot, dotTgt; float reT = 0, dotReT = 0, stT = 0, muzzle = 0, tracerT = 0; int st = 0; u32 rng = 1; };
    std::vector<Sentry> sentries;

    // ---- first-person shooting: Q close to a zombie. 1 fade out (the view is baked meanwhile on a worker thread),
    // 2 black until the bake is done, 3 fade in, 4 shooting with a screen-space crosshair, 5 fade out after the kill, 6 fade back in
    int fpPhase = 0, fpTarget = -1; float fpT = 0, fpKillT = -1, chX = 160, chY = 120, fpRecoil = 0, fpHitT = 0, fpBakeMs = 0, kickX = 0, kickY = 0, aimX = 160, aimY = 120;
    static constexpr float GUN_UP_T = .45f, GUN_DOWN_T = .35f, KICK_BACK = .9f; /* seconds to raise / lower the gun; how fast the kick creeps back (per s) */ int lastMx = -1, lastMy = -1; bool fpHead = false;
    std::thread fpThread; std::atomic<bool> fpDone{ false }; Background fpRes; std::vector<float> fpFogRes; psx::Gte fpNextG; bool fpTurning = false; static constexpr float FP_FADE = .35f, FP_RANGE = 5.0f;
    ~Game() { fpStop(); }
    void fpStop() { if (fpThread.joinable()) fpThread.join(); fpPhase = 0; }
    vec3 eye() const { return pos + V(0, 1.55f, 0); }
    // the closest standing zombie on this floor within reach that you can see
    int fpCandidate() const {
        const Scene& sc = E->sc; int best = -1; float bd = FP_RANGE;
        for (size_t i = 0; i < zs.size(); i++) { const Zombie& z = zs[i]; if (!here(z) || z.st == Z_DEAD) continue; vec3 d = z.pos - pos; d.y = 0; float dl = len(d); if (dl >= bd) continue;
            vec3 o = eye(), tc = z.pos + V(0, 1.3f, 0) - o; float tl = len(tc); if (tl > .3f && sc.bvh.occluded(o, tc * (1 / tl), tl - .35f)) continue; bd = dl; best = (int)i; }
        return best;
    }
    // Q: anywhere. Near a zombie the view aims at it (and leaves by itself once it is down); otherwise it looks the way you face
    void enterFp(int zi) {
        fpStop(); fpTarget = zi; fpKillT = -1; fpRecoil = fpHitT = 0; anim = lastAnim = A_IDLE; blendT = 1;
        if (zi >= 0) { vec3 d = zs[zi].pos - pos; yaw = atan2f(d.x, -d.z); fpLookAt(zs[zi].pos + V(0, 1.25f, 0)); }
        else { fpPitch = 1; fpLookAt(eye() + fwdOf(yaw) * 4 + V(0, PITCH_DY[1], 0)); }
        chX = aimX = psx::SW * .5f; chY = aimY = psx::SH * .5f; kickX = kickY = 0; gunUp = 0; lastMx = g_in.mx; lastMy = g_in.my;
    }
    // a new first-person camera: fade out, bake it on a worker thread, fade back in (also used to turn)
    void fpLookAt(vec3 tgt) {
        if (fpThread.joinable()) fpThread.join(); fpTurning = fpPhase != 0; fpPhase = 1; fpT = 0;
        Cam c; c.name = "_fp"; c.floor = floor; c.fov = 62; c.pos = eye(); c.tgt = tgt;
        fpNextG.setCamera(c.pos, c.tgt, c.fov); fpDone = false;   // swapped in once the bake is ready (a turn keeps showing the old view while it fades)
        psx::Gte ng = fpNextG; fpThread = std::thread([this, c, ng]() { DWORD t0 = GetTickCount(); fpRes = bakeCamera(E->sc, c, 0, false); fpFogRes = Engine::depthMap(E->sc, ng); fpBakeMs = (float)(GetTickCount() - t0); fpDone = true; });
    }
    int fpPitch = 1; static constexpr float PITCH_DY[3] = { 1.6f, -.45f, -3.2f };   // look up / ahead / down (height change over 4 m)
    void fpTurn(float dir, int pitchStep = 0) { yaw = wrapAngle(yaw + dir * PI / 4); fpPitch = tclamp(fpPitch + pitchStep, 0, 2); vec3 f = fwdOf(yaw); fpLookAt(eye() + f * 4 + V(0, PITCH_DY[fpPitch], 0)); }

    // ---- investigating (first person, not aiming): left click comments on what is under the cursor, notes it, picks items up ----
    std::vector<std::string> notes, inventory; bool showNotes = false, aiming = false; float invT = 0, gunUp = 0;
    struct Look { int kind = 0; int idx = -1; vec3 p; float t = 1e9f; };   // kind 0 nothing, 1 box, 2 zombie, 3 surface (idx = face), 4 door/window
    static bool rayBox(const Box& b, float elev, vec3 o, vec3 d, float pad, float& tOut) {
        float c = cosf(b.yaw * PI / 180), s = sinf(b.yaw * PI / 180); vec3 ax = V(c, 0, s), az = V(-s, 0, c), up = V(0, 1, 0); vec3 C = V(b.c.x, elev + b.y + b.h * .5f, b.c.z), oc = o - C;
        vec3 ol = V(dot(oc, ax), dot(oc, up), dot(oc, az)), dl = V(dot(d, ax), dot(d, up), dot(d, az)), hs = V(b.w * .5f + pad, b.h * .5f + pad, b.d * .5f + pad);
        float t0 = -1e9f, t1 = 1e9f; for (int k = 0; k < 3; k++) { float oo = k == 0 ? ol.x : k == 1 ? ol.y : ol.z, dd = k == 0 ? dl.x : k == 1 ? dl.y : dl.z, h = k == 0 ? hs.x : k == 1 ? hs.y : hs.z;
            if (fabsf(dd) < 1e-7f) { if (fabsf(oo) > h) return false; continue; } float a = (-h - oo) / dd, bb = (h - oo) / dd; if (a > bb) std::swap(a, bb); t0 = tmax(t0, a); t1 = tmin(t1, bb); if (t0 > t1) return false; }
        if (t1 < 0) return false; tOut = tmax(t0, 0.0f); return true;
    }
    bool taken(const std::string& n) const { return std::find(E->taken.begin(), E->taken.end(), n) != E->taken.end(); }
    Look fpLook() const {
        const Scene& sc = E->sc; Look L; vec3 o = E->fpG.camPos, d = camRay(E->fpG, chX + .5f, chY + .5f); float tw = 100; int ti = sc.bvh.hit(o, d, tw); float el = sc.elev(floor);
        if (ti >= 0) { L.kind = 3; L.idx = sc.bvh.tris[ti].face; L.t = tw; L.p = o + d * tw; }
        for (size_t i = 0; i < sc.boxes.size(); i++) { const Box& b = sc.boxes[i]; if (b.floor != floor || !b.pickup || taken(b.name)) continue; float t; if (rayBox(b, el, o, d, .06f, t) && t < L.t) { L.kind = 1; L.idx = (int)i; L.t = t; L.p = o + d * t; } }
        float tz; bool hd; int zi = fpPickAny(tz, hd); if (zi >= 0 && tz < L.t) { L.kind = 2; L.idx = zi; L.t = tz; L.p = o + d * tz; }
        if (L.kind == 3) {   // a baked surface: which box is it part of, or which door / window
            for (size_t i = 0; i < sc.boxes.size(); i++) { const Box& b = sc.boxes[i]; if (b.floor != floor || b.pickup) continue; float t; if (rayBox(b, el, o, d, .03f, t) && fabsf(t - L.t) < .08f) { L.kind = 1; L.idx = (int)i; break; } }
            if (L.kind == 3) for (size_t i = 0; i < sc.openings.size(); i++) { const Opening& op = sc.openings[i]; if (op.floor != floor) continue; float h = L.p.y - el; if (h < op.lo - .05f || h > op.hi + .05f) continue;
                if (segDist(P(L.p.x, L.p.z), op.a, op.b) < op.depth * .5f + .08f) { L.kind = 4; L.idx = (int)i; break; } } }
        return L;
    }
    // the zombie ray test, dead ones included (for looking)
    int fpPickAny(float& tHit, bool& head) const {
        vec3 o = E->fpG.camPos, d = camRay(E->fpG, chX + .5f, chY + .5f); int best = -1; tHit = 1e9f; head = false;
        for (size_t i = 0; i < zs.size(); i++) { const Zombie& z = zs[i]; if (!here(z)) continue; float hgt = z.st == Z_DEAD ? .35f : 1.8f, r = z.st == Z_DEAD ? .55f : .3f;
            vec3 zc = z.st == Z_DEAD ? z.pos - fwdOf(z.yaw) * .5f : z.pos;
            float ox = o.x - zc.x, oz = o.z - zc.z, a = d.x * d.x + d.z * d.z, b = 2 * (ox * d.x + oz * d.z), cc = ox * ox + oz * oz - r * r, disc = b * b - 4 * a * cc; if (a < 1e-8f || disc < 0) continue;
            float s = sqrtf(disc); for (float t : { (-b - s) / (2 * a), (-b + s) / (2 * a) }) { if (t <= .05f || t >= tHit) continue; float y = o.y + d.y * t - z.pos.y; if (y < -.05f || y > hgt) continue; tHit = t; best = (int)i; head = y > 1.48f; break; } }
        return best;
    }
    std::string surfaceLine(const Face& f) const {
        if (f.kind == K_FLOOR) switch (f.mat) { case M_CHECKER: case M_TILE: return "Cold tiles. Something was dragged across here."; case M_WOOD: return "The floorboards give a little under my weight."; case M_CARPET: return "Thin carpet, worn through to the threads."; default: return "Bare concrete, damp in the cracks."; }
        if (f.nrm.y < -.5f) return "Water stains spread across the ceiling.";
        switch (f.mat) { case M_PANEL: return "Wood panelling. It's warped where the damp got in."; case M_BRICK: return "Old brick. The mortar crumbles at a touch."; case M_PLASTER: return "Plaster, cracked and yellowed."; default: return "Nothing worth noting."; }
    }
    void addNote(const std::string& n) { if (std::find(notes.begin(), notes.end(), n) == notes.end()) notes.push_back(n); }
    void investigate() {
        const Scene& sc = E->sc; Look L = fpLook(); float dist = L.kind ? L.t : 1e9f;
        if (!L.kind) { say("Nothing there."); return; }
        if (dist > 6.5f && L.kind != 2) { say("Too far away to make out."); return; }
        if (L.kind == 1) { const Box& b = sc.boxes[L.idx]; std::string line = b.look.empty() ? "The " + b.name + ". Nothing special about it." : b.look;
            if (b.pickup) { if (dist > 2.6f) { say("I'd need to get closer to pick that up."); return; } E->taken.push_back(b.name); inventory.push_back(b.name); invT = 2.5f; addNote(b.name + " - " + line); say("Picked up the " + b.name + ". " + line); return; }
            if (!b.look.empty()) { bool fresh = std::find(notes.begin(), notes.end(), b.name + " - " + line) == notes.end(); addNote(b.name + " - " + line); say(line + (fresh ? "  (noted)" : "")); }
            else say(line); return; }
        if (L.kind == 2 && zs[L.idx].look == ZK_CRAWLER) { const Zombie& z = zs[L.idx]; say(z.st == Z_DEAD ? "A heap of bones. The red in its chest has gone out." : "Bones, walking on its hands. Something in its chest is glowing."); return; }
        if (L.kind == 2 && zs[L.idx].look == ZK_WORM) { const Zombie& z = zs[L.idx]; say(z.st == Z_DEAD ? "It's stopped moving. Green muck still runs out of the skull." : "A worm of bone plates, a man's skull on the end of it. It reeks of bile."); return; }
        if (L.kind == 2) { const Zombie& z = zs[L.idx]; say(z.st == Z_DEAD ? "It isn't moving any more. I'm not getting any closer." : dist < 2 ? "It's right on top of me - I need my gun!" : "It's coming this way. Slow, but it doesn't stop."); return; }
        if (L.kind == 4) { const Opening& op = sc.openings[L.idx]; say(op.door ? (op.type == DOOR_TRANSITION ? "The " + op.name + ". It isn't locked." : "An open doorway.") : "A window. Only dark sky outside."); return; }
        say(surfaceLine(sc.faces[L.idx]));
    }
    // the ray through the crosshair; returns the zombie it meets before any wall (t = distance, head = above the shoulders)
    int fpPick(float& tHit, bool& head) const {
        const Scene& sc = E->sc; vec3 o = E->fpG.camPos, d = camRay(E->fpG, chX + .5f, chY + .5f); float tw = 100; sc.bvh.hit(o, d, tw); int best = -1; tHit = tw; head = false;
        for (size_t i = 0; i < zs.size(); i++) { const Zombie& z = zs[i]; if (!here(z) || z.st == Z_DEAD) continue;
            float ox = o.x - z.pos.x, oz = o.z - z.pos.z, a = d.x * d.x + d.z * d.z, b = 2 * (ox * d.x + oz * d.z), cc = ox * ox + oz * oz - .3f * .3f, disc = b * b - 4 * a * cc; if (a < 1e-8f || disc < 0) continue;
            float s = sqrtf(disc), t0 = (-b - s) / (2 * a), t1 = (-b + s) / (2 * a);
            for (float t : { t0, t1 }) { if (t <= .05f || t >= tHit) continue; float y = o.y + d.y * t - z.pos.y; if (y < .05f || y > 1.8f) continue; tHit = t; best = (int)i; head = y > 1.48f; break; } }
        return best;
    }
    void fpShoot() {
        fireCool = .38f; flash = 1; fpRecoil = 1; makeNoise(pos, NOISE_LOUD);
        { float ky = -rnd(19.0f, 27.0f), kx = (rnd(0.0f, 1.0f) < .5f ? -1 : 1) * rnd(5.0f, 12.0f); kickX += kx; kickY += ky; chX += kx; chY += ky; }   /* the kick: up the screen, and off to one side */
        float t; bool head; int zi = fpPick(t, head); vec3 o = E->fpG.camPos, d = camRay(E->fpG, chX + .5f, chY + .5f); if (zi < 0) return;
        Zombie& z = zs[zi]; z.hp -= head ? 2 : 1; z.aware = true; shotsHit++; fpHitT = .25f; fpHead = head; vec3 hp3 = o + d * t;
        for (int i = 0; i < (head ? 26 : 16); i++) { Spark s; s.kind = 1; s.p = hp3; s.v = d * rnd(.4f, 2.4f) + V(rnd(-.8f, .8f), rnd(-.2f, 1.6f), rnd(-.8f, .8f)); s.life = rnd(.3f, .8f); sparks.push_back(s); }
        if (z.hp <= 0) { z.hp = 0; zSet(z, Z_DEAD); say(z.name + (head ? " - headshot" : " is down")); } else { addStun(z, STUN_PISTOL); if (head) say("headshot"); }
    }
    void updateFp(float dt) {
        fpT += dt; if (fireCool > 0) fireCool -= dt; fpRecoil = tmax(0.0f, fpRecoil - dt * 4.5f); fpHitT = tmax(0.0f, fpHitT - dt);
        for (auto& s : sparks) { s.p += s.v * dt; s.v.y -= 9.8f * dt; s.life -= dt; } sparks.erase(std::remove_if(sparks.begin(), sparks.end(), [](const Spark& s) { return s.life <= 0; }), sparks.end());
        if (hurtT > 0) hurtT -= dt;
        if (invT > 0) invT -= dt; gunUp = clampf(gunUp + (aiming ? dt / GUN_UP_T : -dt / GUN_DOWN_T), 0, 1);
        switch (fpPhase) {
        case 1: fadeT = tmax(fadeT, fpT / FP_FADE); if (fadeT >= 1) { fpPhase = 2; fpT = 0; } return;
        case 2: fadeT = 1; if (fpDone) { fpThread.join(); E->fpBg = std::move(fpRes); fpRes = Background(); E->fpFogZ = std::move(fpFogRes); fpFogRes.clear(); E->fpG = fpNextG; E->fpFloor = floor; E->fpPos = fpNextG.camPos; fpPhase = 3; fpT = 0; fpTurning = false; } return;
        case 3: fadeT = 1 - fpT / FP_FADE; if (fpT >= FP_FADE) { fpPhase = 4; fpT = 0; fadeT = 0; } break;
        case 5: fadeT = fpT / FP_FADE; updateZombies(dt);
            if (fpT >= FP_FADE) { fpPhase = 6; fpT = 0; anim = lastAnim = A_IDLE; animT = 0; blendT = 1; lastPose = E->chr.anims.sample(A_IDLE, 0); cam = pickCamera(cam); } return;
        case 6: fadeT = 1 - fpT / FP_FADE; if (fpT >= FP_FADE) { fpPhase = 0; fadeT = 0; } updateZombies(dt); return;
        }
        // phases 3 and 4: the mouse moves the cursor. Right mouse (or space / Z) raises the gun: click / ctrl / F fires.
        // Without it, a click investigates. A / D or left / right turn the view 45 degrees (a fresh bake), Tab: notes
        // the crosshair = where the mouse points + the recoil kick. The kick stays put while you move the mouse (you aim
        // on from the kicked spot), creeps back slowly, and is gone at once when you lower the gun
        if (g_in.mx != lastMx || g_in.my != lastMy) { aimX = (float)g_in.mx; aimY = (float)g_in.my; lastMx = g_in.mx; lastMy = g_in.my; }
        if (!aiming) kickX = kickY = 0; else { float k = expf(-dt * KICK_BACK); kickX *= k; kickY *= k; }
        chX = aimX + kickX; chY = aimY + kickY;
        chY = clampf(chY, 2, psx::SH - 3.0f); chX = clampf(chX, 2, psx::SW - 3.0f);
        aiming = g_in.rb || key(VK_SPACE) || key('Z');
        if (hit(VK_TAB)) showNotes = !showNotes;
        if (hit('F')) { torch = !torch; say(torch ? "flashlight on" : "flashlight off"); }
        if (fpPhase == 4) {
            bool fire = aiming && gunUp >= 1 && (g_in.lbHit || g_in.lb || key(VK_CONTROL));   /* only once the gun is all the way up */
            if (fire && fireCool <= 0 && hurtT <= 0) fpShoot();
            else if (!aiming && g_in.lbHit) investigate();
            if (hit(VK_LEFT) || hit('A')) { fpTurn(-1); return; } if (hit(VK_RIGHT) || hit('D')) { fpTurn(1); return; }
            if ((hit(VK_UP) || hit('W')) && fpPitch > 0) { fpTurn(0, -1); return; } if ((hit(VK_DOWN) || hit('S')) && fpPitch < 2) { fpTurn(0, 1); return; }
        }
        updateZombies(dt);
        bool targetDown = fpTarget >= 0 && (fpTarget >= (int)zs.size() || zs[fpTarget].st == Z_DEAD);
        if (targetDown) { if (fpKillT < 0) fpKillT = 0; else fpKillT += dt; }
        if ((targetDown && fpKillT > 1.1f) || hit('Q')) { fpPhase = 5; fpT = 0; showNotes = false; }
    }

    // the fog of the room you stand in (or the scene's), eased so walking through a door doesn't pop it
    void easeFog(float k) {
        const Scene& sc = E->sc; Engine::Fog tg; tg.nearM = sc.fogNear; tg.farM = sc.fogFar; tg.col = sc.fogCol;
        int r = sc.roomAt(floor, P(pos.x, pos.z)); if (r < 0 && cam >= 0 && cam < (int)sc.cams.size()) r = sc.roomAt(floor, P(sc.cams[cam].pos.x, sc.cams[cam].pos.z));
        if (r >= 0 && sc.rooms[r].fog) { tg.nearM = sc.rooms[r].fogNear; tg.farM = sc.rooms[r].fogFar; tg.col = sc.rooms[r].fogCol; }
        k = clampf(k, 0, 1); Engine::Fog& f = E->fog; f.nearM += (tg.nearM - f.nearM) * k; f.farM += (tg.farM - f.farM) * k; f.col = mix(f.col, tg.col, k);
    }
    void start(int f, P2 p, float y) { fpStop(); noteT = 0; E->taken.clear(); inventory.clear(); notes.clear(); showNotes = false; fpTurning = false; floor = f; pos = V(p.x, E->sc.elev(f), p.z); yaw = y; t = animT = 0; anim = lastAnim = A_IDLE; blendT = 1; sparks.clear(); flash = 0; doorPhase = 0; cam = pickCamera(-1); fadeT = 0; lastPose = E->chr.anims.sample(A_IDLE, 0);
        hp = 100; hurtT = 0; deadT = -1; dmgFlash = 0; aimTurnT = 0; wasAim = false; shotsHit = bites = 0; poisonT = poisonTick = bileCool = 0; bileHits = 0; zs.clear(); easeFog(1); E->buildAreas();
        deathR = -1; corpsePool = 0; deathCause = 0; respFloor = f; respPos = pos; respYaw = y; g_sfx.stop();
        sentries.clear(); for (size_t i = 0; i < E->sc.lights.size(); i++) if (E->sc.lights[i].sentry) { Sentry s; s.li = (int)i; s.rng = (u32)(i * 7919 + 13) | 1; const Light& l = E->sc.lights[i];
            s.spot = s.spotTgt = s.dot = s.dotTgt = V(l.p.x, E->sc.elev(l.floor), l.p.z + 20);
            for (auto& c : E->sc.cams) if (!l.scan.empty() && c.name == l.scan && c.zone.size() >= 3) { P2 m = P(0, 0); for (auto& p : c.zone) m = add2(m, p); m = mul2(m, 1.0f / c.zone.size()); s.spot = s.spotTgt = s.dot = s.dotTgt = V(m.x, E->sc.elev(l.floor), m.z); }   // already sweeping its zone
            sentries.push_back(s); }
        for (size_t i = 0; i < E->sc.enemies.size(); i++) { const Enemy& e = E->sc.enemies[i]; Zombie z; z.name = e.name; z.floor = e.floor; z.pos = V(e.p.x, E->sc.elev(e.floor), e.p.z); z.yaw = e.yaw; z.hp = e.hp; z.look = zombieKind(e.kind, (int)i); z.seed = hashf((int)i, 7, 3) * 6.28f; z.stT = z.seed; z.from = zPose(z); z.area = E->areaAt(e.floor, e.p, -1); z.senseR = e.senseR; z.quietR = e.quietR; z.loudR = e.loudR; rollStun(z); zs.push_back(z); }
        areaFloor = -1; updateArea(); E->liveArea = -1; }
    Key zPose(const Zombie& z) const { Key k = zombiePose(z.st, z.stT, z.seed); return z.blendT < 1 ? Anims::blend(z.from, k, z.blendT) : k; }
    void zSet(Zombie& z, int st) { z.from = zPose(z); z.blendT = 0; z.st = st; z.stT = 0; z.bit = false; }
    bool zombieAt(float x, float zz, float r = .55f) const { for (auto& z : zs) if (here(z) && z.st != Z_DEAD && len(V(x - z.pos.x, 0, zz - z.pos.z)) < r) return true; return false; }
    void zStep(Zombie& z, vec3 v) {
        const Scene& sc = E->sc; vec3 np = z.pos + v;   // stays in its own area: never into another room's doorway or through it
        auto ok = [&](float x, float q) { return sc.walk(z.floor, x, q) && len(V(x - pos.x, 0, q - pos.z)) >= .55f && (z.area < 0 || (E->areaAt(z.floor, P(x, q), z.area) == z.area && (!nearTransition(z.floor, P(x, q), .45f) || nearTransition(z.floor, P(z.pos.x, z.pos.z), .45f)))); };
        if (ok(np.x, np.z)) z.pos = np; else if (ok(np.x, z.pos.z)) z.pos.x = np.x; else if (ok(z.pos.x, np.z)) z.pos.z = np.z;
    }
    void hurtPlayer(const Zombie& z) {
        if (deadT >= 0) return; hp -= z.look == ZK_CRAWLER ? 40 : 25; bites++; lastPose = currentPose(); blendT = 0; dmgFlash = 1; vec3 away = pos - z.pos; away.y = 0; knock = len(away) > .01f ? norm(away) * 1.4f : V(0, 0, 0);
        vec3 neck = pos + V(0, 1.45f, 0); for (int i = 0; i < 14; i++) { Spark s; s.kind = 1; s.p = neck; s.v = V(rnd(-1, 1), rnd(.5f, 2.2f), rnd(-1, 1)); s.life = rnd(.3f, .7f); sparks.push_back(s); }
        if (hp <= 0) { hp = 0; deadT = 0; deathR = 0; deathCause = 1; hurtT = 0; noteT = 0; } else { hurtT = .7f; say(hp > 66 ? "bitten" : hp > 33 ? "bitten - caution" : "bitten - danger"); }
    }
    // one rifle shot from a tower: kills outright
    void shotDead(vec3 from) {
        if (deadT >= 0) return; vec3 chest = pos + V(0, 1.3f, 0), d = norm(chest - from);
        hp = 0; deadT = 0; deathR = 0; deathCause = 2; hurtT = 0; noteT = 0; dmgFlash = 1.2f; lastPose = currentPose(); blendT = 0; anim = lastAnim = A_IDLE;
        for (int i = 0; i < 34; i++) { Spark s; s.kind = 1; s.p = chest + V(rnd(-.08f, .08f), rnd(-.1f, .15f), rnd(-.08f, .08f)); s.v = d * rnd(.8f, 3.6f) + V(rnd(-1.1f, 1.1f), rnd(-.2f, 2.0f), rnd(-1.1f, 1.1f)); s.life = rnd(.4f, 1.1f); sparks.push_back(s); }
    }
    // where a ray from the lamp lands (wall, mud, a box), and that surface's normal; false = it goes off into the sky
    bool castFrom(vec3 o, vec3 to, vec3& hitP, vec3& hitN, float maxT = 200) const {
        const Scene& sc = E->sc; vec3 d = to - o; float L = len(d); if (L < 1e-3f) return false; d = d * (1 / L); float t = maxT; int ti = sc.bvh.hit(o + d * .5f, d, t);
        if (ti < 0) return false; hitP = o + d * (.5f + t); const Face& f = sc.faces[sc.bvh.tris[ti].face]; hitN = dot(f.nrm, d) > 0 ? -f.nrm : f.nrm; return true;
    }
    void updateSentries(float dt) {
        const Scene& sc = E->sc; bool alive = deadT < 0;
        for (auto& s : sentries) {
            if (s.li < 0 || s.li >= (int)sc.lights.size()) continue; const Light& l = sc.lights[s.li]; vec3 head = l.p; float E0 = sc.elev(l.floor);
            s.stT += dt; s.muzzle = tmax(0.0f, s.muzzle - dt * 7); s.tracerT -= dt;
            vec3 chest = pos + V(0, 1.25f, 0), headAim = pos + V(0, 1.62f, 0); float dH = len(V(pos.x - head.x, 0, pos.z - head.z)); bool seen = false;
            if (l.floor == floor && alive && dH < l.aimD) { vec3 dv = chest - head; float dl = len(dv); seen = !sc.bvh.occluded(head, dv * (1 / dl), dl - .45f); }
            int want = !seen ? 0 : dH < l.killD ? 3 : dH < l.warnD ? 2 : 1;
            if (s.st != 3) {
                if (want == 3) { s.st = 3; s.stT = 0; s.muzzle = 1; s.tracerT = .14f; g_sfx.play(g_sfx.shot); shotDead(head); }
                else if (want == 2 && s.st < 2) { s.st = 2; s.stT = 0; g_sfx.play(g_sfx.siren); say("A siren wails from the tower. It's warning me off."); }
                else if (want == 1 && s.st != 1) { if (s.st == 0) say("A red dot settles on my forehead."); s.st = 1; s.stT = 0; }
                else if (want == 0 && s.st != 0) { s.st = 0; s.stT = 0; s.reT = 0; }
            } else if (alive && s.stT > 1.0f) { s.st = 0; s.reT = 0; }   // a new life: it goes back to sweeping
            bool onYou = s.st >= 1 && (s.st != 3 || s.stT < 6);
            if (onYou) { s.spotTgt = V(pos.x, E0, pos.z); s.dotTgt = (s.st == 3 && !alive ? pos - fwdOf(yaw) * .5f + V(0, .25f, 0) : headAim) + V(sinf(t * 7.3f) * .03f, cosf(t * 5.1f) * .03f, 0); }   // the dot sits on your head
            else {   // sweeping: new random spots on the ground every second or two, nothing to do with you
                const std::vector<P2>* zone = 0; if (!l.scan.empty()) for (auto& c : sc.cams) if (c.name == l.scan && c.floor == l.floor && c.zone.size() >= 3) zone = &c.zone;   // only that camera's area
                auto pick = [&](float minD, float maxD) { for (int k = 0; k < 24; k++) { float a = rnd01(s.rng) * 2 * PI, dd = minD + (maxD - minD) * rnd01(s.rng); vec3 q = V(head.x + sinf(a) * dd, E0, head.z + cosf(a) * dd);
                        if (zone) { float x0 = 1e9f, x1 = -1e9f, z0 = 1e9f, z1 = -1e9f; for (auto& p : *zone) { x0 = tmin(x0, p.x); x1 = tmax(x1, p.x); z0 = tmin(z0, p.z); z1 = tmax(z1, p.z); }
                            q = V(x0 + (x1 - x0) * rnd01(s.rng), E0, z0 + (z1 - z0) * rnd01(s.rng)); if (!pointInPoly(*zone, P(q.x, q.z))) continue; }
                        vec3 hp3, hn; if (sc.roomAt(l.floor, P(q.x, q.z)) >= 0 && castFrom(head, q, hp3, hn) && len(hp3 - q) < .6f) return q; }   // a spot the beam can actually reach
                    return s.spotTgt; };
                if ((s.reT -= dt) <= 0) { s.spotTgt = pick(14, l.aimD * 1.4f); s.reT = 1.3f + 1.8f * rnd01(s.rng); }
                if ((s.dotReT -= dt) <= 0) { s.dotTgt = pick(14, l.aimD * 1.4f) + V(0, rnd01(s.rng) * 2.5f, 0); s.dotReT = .5f + 1.1f * rnd01(s.rng); }
            }
            s.spot = s.spot + (s.spotTgt - s.spot) * tmin(1.0f, dt * (onYou ? 3.5f : .85f)); s.dot = s.dot + (s.dotTgt - s.dot) * tmin(1.0f, dt * (onYou ? 12.0f : 2.2f));
        }
    }
    // this frame's searchlights for the engine
    void sentryBeams(bool fp = false) {
        const Scene& sc = E->sc;
        for (auto& s : sentries) { const Light& l = sc.lights[s.li]; if (l.floor != floor) continue; Engine::Beam b; b.head = l.p; b.li = s.li; vec3 hp3, hn;
            if (fp && s.st >= 1 && deadT < 0) {   // in first person the laser comes right at the camera: carry it on past your face so it runs off the screen
                vec3 lo = l.p + V(0, -.25f, 0), eye = E->fpG.camPos, dv = norm(eye - lo); vec3 side = norm(cross(dv, V(0, 1, 0)));
                b.head = l.p; b.laser = true; b.laserTo = eye + dv * .5f + side * .2f - V(0, .24f, 0);   // passing just past your cheek, out through the bottom of the frame
                if (castFrom(l.p, s.spot, hp3, hn)) { b.spot = hp3; b.spotN = hn; b.ground = true; } else { b.spot = l.p + norm(s.spot - l.p) * 60; b.ground = false; }
                b.spotR = tclamp(len(b.spot - b.head) * .075f, .6f, 5.0f); b.beacon = s.st == 2 ? .5f + .5f * sinf(s.stT * 18) : .15f + .1f * sinf(t * 2.0f); b.muzzle = s.muzzle; E->beams.push_back(b); continue; }
            if (castFrom(l.p, s.spot, hp3, hn)) { b.spot = hp3; b.spotN = hn; b.ground = true; } else { b.spot = l.p + norm(s.spot - l.p) * 60; b.ground = false; }
            b.spotR = tclamp(len(b.spot - b.head) * .075f, .6f, 5.0f);
            vec3 lo = l.p + V(0, -.25f, 0); b.laser = true;
            // the laser runs on until it meets something: a wall, the ground, a box - or you, when the dot is on you
            { vec3 body = s.dot - pos; bool onBody = deadT < 0 && len2d(P(body.x, body.z)) < .6f && body.y > -.1f && body.y < 2.0f; float dd = len(s.dot - lo);
              if (castFrom(lo, s.dot, hp3, hn, onBody ? dd + .05f : 400)) b.laserTo = hp3; else b.laserTo = onBody ? s.dot : lo + (s.dot - lo) * (400 / tmax(dd, .01f)); }
            if (s.st == 2) b.beacon = .5f + .5f * sinf(s.stT * 18); else b.beacon = .15f + .1f * sinf(t * 2.0f);
            b.muzzle = s.muzzle; if (s.tracerT > 0) { b.tracer = true; b.tracerTo = pos + V(0, 1.3f, 0); }
            E->beams.push_back(b); }
    }
    // the bone worm: slithers in to spitting range (it keeps its distance), rears back and sprays a stream of bile at you
    static constexpr float WORM_SPIT_FAR = 6.5f, WORM_KEEP = 4.0f;
    void wormAI(Zombie& z, float dt, float dist, float off, bool alive) {
        const Scene& sc = E->sc; auto turn = [&](float rate) { z.yaw = wrapAngle(z.yaw + clampf(off, -rate * dt, rate * dt)); };
        float mul = sc.speedOf(ZK_NAMES[z.look]), trn = sc.turnOf(ZK_NAMES[z.look]);
        vec3 m = Worm::mouth(z.pos, z.yaw, z.st, z.stT, z.seed, z.gait), chest = pos + V(0, 1.2f, 0); vec3 dv = chest - m; float dl = len(dv);
        bool sees = dl > .1f && !sc.bvh.occluded(m, dv * (1 / dl), dl - .3f);
        switch (z.st) {
        case Z_IDLE: z.gait += dt * .15f; if (z.aware && alive) zSet(z, Z_WALK); break;
        case Z_HURT: if (z.stT < .2f) zStep(z, fwdOf(z.yaw) * (-.6f * dt)); if (z.stT > .55f) zSet(z, alive ? Z_WALK : Z_IDLE); break;
        case Z_ATTACK: turn(1.2f * trn);
            if (z.stT > .45f && z.stT < 1.0f && alive) {   // the stream: a gob every frame, aimed to arc onto your chest, a little wild
                int n = tmax(1, (int)lroundf(dt * 50)); for (int i = 0; i < n; i++) { Spark s; s.kind = 2; s.p = m; vec3 tg = chest + V(rnd(-.35f, .35f), rnd(-.3f, .3f), rnd(-.35f, .35f)); float T = tclamp(len(tg - m) / 9.0f, .12f, 1.0f);
                    s.v = (tg - m) * (1 / T) + V(0, 4.9f * T, 0); s.life = T * 1.6f + .2f; sparks.push_back(s); } }
            if (z.stT > 1.5f) { zSet(z, alive ? Z_WALK : Z_IDLE); z.cool = 2.2f; } break;
        case Z_WALK: { if (!alive) { zSet(z, Z_IDLE); break; }
            P2 me = P(z.pos.x, z.pos.z), pl = P(pos.x, pos.z), tgt = pl; bool around = false;
            if (!clearLine(z.floor, me, pl)) { z.replan -= dt; if (z.replan <= 0 || z.path.empty()) { z.path = findPath(z.floor, me, pl); z.replan = .5f; }
                while (z.path.size() > 1 && len2d(sub2(z.path[0], me)) < .3f) z.path.erase(z.path.begin());
                if (!z.path.empty()) { int best = 0; for (int k = 0; k < (int)z.path.size() && k < 10; k++) if (clearLine(z.floor, me, z.path[k])) best = k; tgt = z.path[best]; around = true; } }
            else z.path.clear();
            float wy = atan2f(tgt.x - me.x, -(tgt.z - me.z)), wo = wrapAngle(wy - z.yaw); float rate = (around ? 2.0f : 1.0f) * trn; z.yaw = wrapAngle(z.yaw + clampf(wo, -rate * dt, rate * dt));
            float sp = .75f * mul; bool close = !around && sees && dist < WORM_KEEP;
            if (!close && !(around && fabsf(wo) > 1.2f)) { zStep(z, fwdOf(z.yaw) * (sp * dt)); z.gait += dt * .9f * mul; } else z.gait += dt * .25f;   // the body keeps rippling while it holds still
            if (dist < WORM_SPIT_FAR && sees && z.cool <= 0 && fabsf(off) < .35f) zSet(z, Z_ATTACK); break; }
        }
    }
    // bile in flight: a gob that reaches you poisons you (once per spray), the rest splash on the ground
    void bileStep(float dt) {
        if (bileCool > 0) bileCool -= dt; float gy = E->sc.elev(floor); bool alive = deadT < 0;
        for (auto& s : sparks) { if (s.kind != 2 || s.life <= 0) continue;
            vec3 d = s.p - pos; if (alive && len(V(d.x, 0, d.z)) < .38f && d.y > .1f && d.y < 1.85f) { s.life = 0; if (bileCool <= 0) bileHit(); continue; }
            if (s.p.y < gy + .02f) s.life = 0; }
        if (poisonT > 0 && alive) { poisonT -= dt; if ((poisonTick -= dt) <= 0) { poisonTick = POISON_TICK; if (hp > 1) hp--; } if (poisonT <= 0) { poisonT = 0; say("The poison has worn off."); } }
    }
    void bileHit() {
        bileCool = 1.0f; bileHits++; hp = tmax(1, hp - 8); dmgFlash = .6f; bool was = poisonT > 0; poisonT = POISON_T; poisonTick = POISON_TICK;
        say(was ? "More of it - it burns" : "Bile in my face - I'm poisoned");
    }
    void updateZombies(float dt) {
        const Scene& sc = E->sc; bool alive = deadT < 0;
        for (auto& z : zs) {
            z.stT += dt; z.blendT = tmin(1.0f, z.blendT + dt * 5); if (z.cool > 0) z.cool -= dt;
            if (!here(z)) continue;   // another room: not loaded, it waits where it is
            if (z.st == Z_DEAD) { if (z.stT > .9f) z.poolR = tmin(.8f, z.poolR + dt * .1f); continue; }
            z.stun = tmax(0.0f, z.stun - sc.stunOf(ZK_NAMES[z.look]).decay * dt);   /* the stun buildup drains */
            vec3 d = pos - z.pos; d.y = 0; float dist = len(d); float want = atan2f(d.x, -d.z); float off = wrapAngle(want - z.yaw);
            auto turn = [&](float rate) { z.yaw = wrapAngle(z.yaw + clampf(off, -rate * dt, rate * dt)); };
            if (!z.aware && alive && dist < z.senseR) z.aware = true;   /* the inner ring: it knows you're there, whatever you do */
            if (z.look == ZK_WORM) { wormAI(z, dt, dist, off, alive); continue; }
            switch (z.st) {
            case Z_IDLE: if (z.aware && alive) zSet(z, Z_WALK); break;
            case Z_HURT: if (z.stT < .2f) zStep(z, fwdOf(z.yaw) * (-.9f * dt)); if (z.stT > .55f) zSet(z, alive ? Z_WALK : Z_IDLE); break;
            case Z_ATTACK: turn(2.5f);
                if (!z.bit && z.stT > .55f) { z.bit = true; if (dist < (z.look == ZK_CRAWLER ? 1.9f : 1.1f) && fabsf(off) < .9f) hurtPlayer(z); }
                if (z.stT > 1.2f) { zSet(z, deadT < 0 ? Z_WALK : Z_IDLE); z.cool = 1.2f; } break;
            case Z_WALK: { if (!alive) { zSet(z, Z_IDLE); break; }
                // head straight for you when nothing is in the way; otherwise follow a path around pillars, boxes and walls
                P2 me = P(z.pos.x, z.pos.z), pl = P(pos.x, pos.z), tgt = pl; bool around = false;
                if (!clearLine(z.floor, me, pl)) { z.replan -= dt; if (z.replan <= 0 || z.path.empty()) { z.path = findPath(z.floor, me, pl); z.replan = .5f; }
                    while (z.path.size() > 1 && len2d(sub2(z.path[0], me)) < .3f) z.path.erase(z.path.begin());
                    if (!z.path.empty()) { int best = 0; for (int k = 0; k < (int)z.path.size() && k < 10; k++) if (clearLine(z.floor, me, z.path[k])) best = k; tgt = z.path[best]; around = true; } }
                else z.path.clear();
                { float wy = atan2f(tgt.x - me.x, -(tgt.z - me.z)); float wo = wrapAngle(wy - z.yaw); float rate = (around ? 3.2f : 1.5f) * sc.turnOf(ZK_NAMES[z.look]); /* the type's turning, set in the editor */ z.yaw = wrapAngle(z.yaw + clampf(wo, -rate * dt, rate * dt)); if (around && fabsf(wo) > 1.2f) break; }
                float ph = (z.stT / 1.7f + z.seed) * 2 * PI; float sp = .55f * (.4f + .6f * fabsf(sinf(ph)));   // surges with each lurch
                bool cr = z.look == ZK_CRAWLER; if (cr) sp = 1.15f;                                                 // the crawler scuttles, steady and fast
                float mul = sc.speedOf(ZK_NAMES[z.look]); sp *= mul;                                                 // the type's speed, set in the editor
                if (dist > (cr ? 1.35f : .8f)) { zStep(z, fwdOf(z.yaw) * (sp * dt)); z.gait += dt * 1.9f * mul; } else if (cr) z.gait += dt * .6f;
                if (dist < (cr ? 1.7f : 1.0f) && z.cool <= 0 && fabsf(off) < .6f) zSet(z, Z_ATTACK); break; }
            }
        }
        bileStep(dt);
        for (size_t i = 0; i < zs.size(); i++) for (size_t j = i + 1; j < zs.size(); j++) {   // zombies don't stand inside each other
            Zombie& a = zs[i]; Zombie& b = zs[j]; if (!here(a) || !here(b) || a.st == Z_DEAD || b.st == Z_DEAD) continue; vec3 d = b.pos - a.pos; d.y = 0; float l = len(d); if (l < .6f && l > 1e-4f) { vec3 p = d * ((.6f - l) * .5f / l); zStep(a, p * -1.0f); zStep(b, p); } }
    }
    // a shot: the nearest zombie standing in the line of fire (not behind a wall) takes it
    int shoot() {
        const Scene& sc = E->sc; vec3 f = fwdOf(yaw); vec3 o = pos + V(0, 1.35f, 0); int best = -1; float bt = 1e9f;
        for (size_t i = 0; i < zs.size(); i++) { const Zombie& z = zs[i]; if (!here(z) || z.st == Z_DEAD) continue; vec3 c = z.pos - pos; c.y = 0; float al = dot(c, f); if (al < .15f || al > 16) continue;
            if (len(c - f * al) > .42f) continue; vec3 tc = z.pos + V(0, 1.3f, 0) - o; float tl = len(tc); if (sc.bvh.occluded(o, tc * (1 / tl), tl - .35f)) continue; if (al < bt) { bt = al; best = (int)i; } }
        if (best < 0) return -1; Zombie& z = zs[best]; z.hp--; z.aware = true; shotsHit++;
        vec3 hp3 = z.pos + V(0, rnd(1.1f, 1.45f), 0) - f * .15f; for (int i = 0; i < 16; i++) { Spark s; s.kind = 1; s.p = hp3; s.v = f * rnd(.4f, 2.2f) + V(rnd(-.8f, .8f), rnd(-.2f, 1.6f), rnd(-.8f, .8f)); s.life = rnd(.3f, .8f); sparks.push_back(s); }
        if (z.hp <= 0) { zSet(z, Z_DEAD); say(z.name + " is down"); } else addStun(z, STUN_PISTOL); return best;
    }
    // stun: hidden buildup. Each hit adds the weapon's stun value; at the enemy's threshold it is stunned (knocked
    // back), the bar empties and a new threshold is rolled from its type's min..max. The bar drains over time.
    static constexpr float STUN_PISTOL = 1.0f;
    int stuns = 0;
    void rollStun(Zombie& z) { auto s = E->sc.stunOf(ZK_NAMES[z.look]); z.stunAt = s.mn + (s.mx - s.mn) * rnd(0.0f, 1.0f); }
    void addStun(Zombie& z, float v) { z.stun += v; if (z.stun >= z.stunAt - 1e-4f) { z.stun = 0; rollStun(z); zSet(z, Z_HURT); stuns++; } }
    // aiming turns toward the nearest zombie in front of you that you can see
    int aimTarget() const {
        const Scene& sc = E->sc; int best = -1; float bd = 1e9f;
        for (size_t i = 0; i < zs.size(); i++) { const Zombie& z = zs[i]; if (!here(z) || z.st == Z_DEAD) continue; vec3 d = z.pos - pos; d.y = 0; float dl = len(d); if (dl > 12 || dl < .05f) continue;
            if (fabsf(wrapAngle(atan2f(d.x, -d.z) - yaw)) > 1.25f) continue; vec3 o = pos + V(0, 1.35f, 0), tc = z.pos + V(0, 1.3f, 0) - o; float tl = len(tc); if (sc.bvh.occluded(o, tc * (1 / tl), tl - .35f)) continue; if (dl < bd) { bd = dl; best = (int)i; } }
        return best;
    }
    void say(const std::string& s) { note = s; noteT = 2.0f + s.size() * .045f; }

    int pickCamera(int cur) const {
        const Scene& sc = E->sc; P2 p = P(pos.x, pos.z); int n = (int)sc.cams.size(); if (!n) return -1;
        if (cur >= 0 && cur < n && sc.cams[cur].floor == floor && !sc.cams[cur].zone.empty() && pointInPoly(sc.cams[cur].zone, p)) return cur;
        for (int i = 0; i < n; i++) if (sc.cams[i].floor == floor && !sc.cams[i].zone.empty() && pointInPoly(sc.cams[i].zone, p)) return i;
        int best = -1; float bd = 1e9f; vec3 chest = pos + V(0, 1.2f, 0);
        for (int i = 0; i < n; i++) { if (!sc.cams[i].zone.empty() || sc.cams[i].floor != floor) continue; psx::Gte g = E->camGte(i); float sx, sy, z; if (!g.project(chest, sx, sy, z)) continue;
            if (sx < 16 || sx > psx::SW - 16 || sy < 8 || sy > psx::SH - 8) continue; vec3 d = chest - sc.cams[i].pos; float dl = len(d); if (sc.bvh.occluded(sc.cams[i].pos, d * (1 / dl), dl - .3f)) continue;
            float score = dl - (i == cur ? 3.0f : 0); if (score < bd) { bd = score; best = i; } }
        if (best >= 0) return best; if (cur >= 0 && cur < n && sc.cams[cur].floor == floor) return cur;
        for (int i = 0; i < n; i++) if (sc.cams[i].floor == floor) return i; return cur >= 0 ? cur : 0;
    }

    // where a transition door leads: the other side, or in front of the linked door
    bool doorTarget(int di, vec3& dst, float& dy, int& df) const {
        const Scene& sc = E->sc; const Opening& o = sc.openings[di]; int ti = di; if (!o.link.empty()) { int l = sc.doorByName(o.link); if (l >= 0) ti = l; }
        const Opening& d = sc.openings[ti]; P2 od = sub2(d.b, d.a); float ol = len2d(od); if (ol < 1e-4f) return false; od = mul2(od, 1 / ol); P2 n = P(-od.z, od.x);
        float mid = ti < (int)sc.doorMn.size() && sc.doorMn[ti] < 1e8f ? (sc.doorMn[ti] + sc.doorMx[ti]) * .5f : 0; P2 c = add2(mul2(add2(d.a, d.b), .5f), mul2(n, mid));
        float reach = (ti < (int)sc.doorMn.size() && sc.doorMn[ti] < 1e8f ? (sc.doorMx[ti] - sc.doorMn[ti]) * .5f : 0) + .6f;
        float side; if (ti == di) side = dot2(sub2(P(pos.x, pos.z), c), n) > 0 ? -1.0f : 1.0f; else side = sc.walk(d.floor, c.x + n.x * reach, c.z + n.z * reach) ? 1.0f : -1.0f;
        P2 p = add2(c, mul2(n, side * reach)); if (!sc.walk(d.floor, p.x, p.z)) { p = add2(c, mul2(n, -side * reach)); side = -side; } p = sc.nearestWalkable(d.floor, p);
        df = d.floor; dst = V(p.x, sc.elev(df), p.z); dy = atan2f(n.x * side, -(n.z * side)); return true;
    }

    void update(float dt) {
        const Scene& sc = E->sc; t += dt; frames++; if (noteT > 0) noteT -= dt; if (fireCool > 0) fireCool -= dt; flash = tmax(0.0f, flash - dt * 9);
        easeFog(dt * 2.5f);
        if (doorPhase) {
            doorT += dt;
            if (doorPhase == 1 && doorT >= .3f) { doorPhase = 2; doorT = 0; }
            else if (doorPhase == 2 && doorT >= 2.2f) { doorPhase = 3; doorT = 0; floor = doorFloor; pos = doorDest; yaw = doorYaw; anim = lastAnim = A_IDLE; animT = 0; blendT = 1; lastPose = E->chr.anims.sample(A_IDLE, 0); cam = pickCamera(-1); sparks.clear(); respFloor = floor; respPos = pos; respYaw = yaw; }
            else if (doorPhase == 3 && doorT >= .3f) { doorPhase = 0; }
            fadeT = doorPhase == 1 ? doorT / .3f : doorPhase == 3 ? 1 - doorT / .3f : 0; return;
        }
        dmgFlash = tmax(0.0f, dmgFlash - dt * 2.5f);
        if (fpPhase && deadT >= 0) { fpStop(); fadeT = 1; anim = lastAnim = A_IDLE; cam = pickCamera(cam); }   // bitten to death in first person: back to the room to fall
        if (fpPhase) { updateSentries(dt); updateFp(dt); return; }
        if (deadT >= 0) {   // dead: slow motion while you go down, then the death screen; Enter starts over where you last came in
            deathR += dt; float scale = deathR < DEATH_SLOW ? .28f : deathR < DEATH_SCREEN ? lerpf(.28f, 1.0f, (deathR - DEATH_SLOW) / (DEATH_SCREEN - DEATH_SLOW)) : 1.0f; float sdt = dt * scale;
            deadT += sdt; blendT = tmin(1.0f, blendT + sdt * 6); updateZombies(sdt); updateSentries(sdt);
            if (deadT > .8f) corpsePool = tmin(1.25f, corpsePool + sdt * (deathR > DEATH_SCREEN ? .16f : .3f));   // bleeding out
            if (deathR > DEATH_SCREEN && (dripT -= dt) <= 0) {   // blood still welling from the wound
                dripT = .12f + rnd(0, .25f); mat3 R[B_COUNT]; vec3 Pp[B_COUNT]; E->chr.skeleton(currentPose(), pos, yaw, R, Pp);
                Spark s; s.kind = 1; s.p = Pp[B_CHEST] + V(rnd(-.12f, .12f), .1f, rnd(-.12f, .12f)); s.v = V(rnd(-.3f, .3f), rnd(.2f, .9f), rnd(-.3f, .3f)); s.life = rnd(.35f, .7f); sparks.push_back(s); }
            for (auto& s : sparks) { s.p += s.v * sdt; s.v.y -= 9.8f * sdt; s.life -= sdt; } sparks.erase(std::remove_if(sparks.begin(), sparks.end(), [](const Spark& s) { return s.life <= 0; }), sparks.end());
            if (deathR > DEATH_SCREEN + 1.6f && (hit(VK_RETURN) || hit('E') || hit(VK_SPACE))) { int f = respFloor; vec3 p = respPos; float y = respYaw; start(f, P(p.x, p.z), y); fadeT = 1; }
            return;
        }
        if (hit(VK_F1) || hit('H')) help = !help;
        if (hit('1')) { psx::S.affine = !psx::S.affine; say(psx::S.affine ? "affine texture mapping" : "perspective-correct textures"); }
        if (hit('2')) { psx::S.snap = !psx::S.snap; say(psx::S.snap ? "GTE integer pipeline (jitter)" : "subpixel float vertices"); }
        if (hit('3')) { psx::S.dither = !psx::S.dither; say(psx::S.dither ? "dither on" : "dither off"); }
        if (hit('4')) { psx::S.rgb555 = !psx::S.rgb555; say(psx::S.rgb555 ? "15-bit framebuffer" : "24-bit framebuffer"); }
        if (hit('5')) { psx::S.otSort = !psx::S.otSort; say(psx::S.otSort ? "ordering table sort" : "z-buffer"); }
        if (hit('6')) { psx::S.maskMode = (psx::S.maskMode + 1) % 3; say(psx::S.maskMode == 0 ? "depth mask off" : psx::S.maskMode == 1 ? "depth mask per polygon" : "depth mask per pixel"); }
        if (hit('7')) { psx::S.gouraud = !psx::S.gouraud; say(psx::S.gouraud ? "gouraud" : "flat shading"); }
        if (hit('8')) { psx::S.fog = !psx::S.fog; say(psx::S.fog ? "depth cue fog on" : "fog off"); }
        if (hit('O')) { psx::S.video = !psx::S.video; say(psx::S.video ? "video filter on (blur, colour bleed, dither)" : "video filter off (sharp)"); }
        if (hit('9')) { psx::S.textures = !psx::S.textures; say(psx::S.textures ? "textures on" : "textures off"); }
        if (hit('0')) { psx::S.coarseVerts = !psx::S.coarseVerts; say(psx::S.coarseVerts ? "16mm vertex quantisation" : "1mm vertices"); }
        if (hit('P')) { psx::S.limits = !psx::S.limits; say(psx::S.limits ? "polygon size limits on" : "limits off"); }
        if (hit('N')) { psx::S.stepAnim = !psx::S.stepAnim; say(psx::S.stepAnim ? "stepped 15fps animation" : "blended animation"); }
        if (hit('R')) { realtime = !realtime; say(realtime ? "real-time room polygons" : "pre-rendered background"); }
        if (hit('V')) showVram = !showVram;
        if (hit('M')) showMask = !showMask;
        if (hit('K')) showZones = !showZones;
        if (hit('C')) { camRel = !camRel; say(camRel ? "camera-relative controls" : "tank controls"); }
        if (hit('T')) { transition = !transition; say(transition ? "fade between cameras" : "hard cuts"); }
        if (hit(VK_OEM_4) || hit(VK_OEM_6)) { int n = (int)sc.cams.size(); if (n) { for (int k = 0; k < n; k++) { cam = (cam + (hit(VK_OEM_6) ? 1 : n - 1)) % n; if (sc.cams[cam].floor == floor) break; } camLocked = true; say("camera locked ([ ] to cycle, L to unlock)"); } }
        if (hit('L')) { camLocked = false; say("automatic cameras"); }
        if (hit('Q')) { enterFp(fpCandidate()); return; }   // first person, aimed at a zombie if one is close
        if (hit('F')) { torch = !torch; say(torch ? "flashlight on" : "flashlight off"); }
        if (hit(VK_TAB)) showNotes = !showNotes;

        bool run = key(VK_SHIFT) || key('X'); bool aim = key(VK_SPACE) || key('Z') || g_in.rb; bool fire = (key(VK_CONTROL) || g_in.lb) && aim;   // right mouse aims too; left click fires (hold to keep firing)
        float fwdIn = (key(VK_UP) || key('W') ? 1.0f : 0) - (key(VK_DOWN) || key('S') ? 1.0f : 0), turnIn = (key(VK_RIGHT) || key('D') ? 1.0f : 0) - (key(VK_LEFT) || key('A') ? 1.0f : 0);
        float speed = 0; int want = A_IDLE;
        if (hurtT > 0) {   // bitten: knocked back, no control for a moment
            hurtT -= dt; aim = fire = false; fwdIn = turnIn = 0; vec3 np = pos + knock * dt; if (sc.walk(floor, np.x, np.z) && !zombieAt(np.x, np.z)) pos = np; knock = knock * tmax(0.0f, 1 - dt * 5);
            if (hurtT <= 0) { lastPose = currentPose(); blendT = 0; }
        }
        // aiming: on the press, turn to face the nearest zombie in front (if any)
        if (aim && !wasAim) { int ti = aimTarget(); if (ti >= 0) { vec3 d = zs[ti].pos - pos; aimYaw = atan2f(d.x, -d.z); aimTurnT = .35f; } }
        wasAim = aim; if (!aim) aimTurnT = 0;
        if (aimTurnT > 0) { aimTurnT -= dt; float dy = wrapAngle(aimYaw - yaw); yaw += clampf(dy, -dt * 9, dt * 9); if (fabsf(dy) < .01f) aimTurnT = 0; }
        if (hurtT > 0) {}
        else if (camRel && !aim) {
            if (fwdIn == 0 && turnIn == 0) holding = false;
            if (!holding && (fwdIn != 0 || turnIn != 0)) { psx::Gte g = E->camGte(cam); holdF = norm(V(g.camR.m[2][0], 0, g.camR.m[2][2])); holdR = norm(V(g.camR.m[0][0], 0, g.camR.m[0][2])); holding = true; }
            if (holding) { vec3 d = holdF * fwdIn + holdR * turnIn; if (len(d) > .1f) { float ty = atan2f(d.x, -d.z); float dy = wrapAngle(ty - yaw); yaw += clampf(dy, -dt * 9, dt * 9); speed = run ? 3.4f : 1.5f; want = run ? A_RUN : A_WALK; } }
        } else {
            yaw += turnIn * dt * (aim ? 2.2f : (run && fwdIn > 0 ? 2.4f : 2.8f));
            if (!aim) { if (fwdIn > 0) { speed = run ? 3.4f : 1.5f; want = run ? A_RUN : A_WALK; } else if (fwdIn < 0) { speed = -.9f; want = A_BACK; } else if (turnIn != 0) want = A_WALK; }
        }
        if (aim) want = A_AIM;
        yaw = wrapAngle(yaw);
        bool blocked = false;
        auto okAt = [&](float x, float z) { return sc.walk(floor, x, z) && !zombieAt(x, z); };
        if (speed != 0) { vec3 np = pos + fwdOf(yaw) * (speed * dt); if (okAt(np.x, np.z)) pos = np; else { blocked = true; if (okAt(np.x, pos.z)) pos.x = np.x; else if (okAt(pos.x, np.z)) pos.z = np.z; } }
        if (speed > 2.5f) makeNoise(pos, NOISE_STEP);   // running feet: heard inside an enemy's quiet ring
        updateArea(); E->liveArea = -1; updateZombies(dt); updateSentries(dt); if (deadT >= 0) return;
        // doors: press E facing one to go through
        pushT = 0; (void)blocked; bool act = hit('E');
        if (act) for (size_t i = 0; i < sc.openings.size(); i++) {
            const Opening& o = sc.openings[i]; if (!o.door || o.type != DOOR_TRANSITION || o.floor != floor) continue; P2 me = P(pos.x, pos.z); if (segDist(me, o.a, o.b) > .75f) continue;
            P2 c = mul2(add2(o.a, o.b), .5f); P2 to = sub2(c, me); vec3 f = fwdOf(yaw); P2 od = sub2(o.b, o.a); float ol = len2d(od); P2 n = P(-od.z / ol, od.x / ol); float toward = fabsf(dot2(P(f.x, f.z), n)); if (dot2(P(f.x, f.z), to) <= 0 || toward < .5f) continue;
            if (doorTarget((int)i, doorDest, doorYaw, doorFloor)) { doorIdx = (int)i; doorPhase = 1; doorT = 0; pushT = 0; doorStairs = doorFloor != floor;
                // which side we stand on decides how the door's swing looks: s = +1 on the right of A->B, where our right hand points toward B
                float s = dot2(sub2(me, c), n) > 0 ? 1.0f : -1.0f; doorHingeRight = o.hinge ? ((o.hinge == 2) == (s > 0)) : false; doorPull = o.hinge ? ((o.opens == 1 ? 1.0f : -1.0f) == s) : false;
                say(o.name); return; }
        }
        if (want != anim) { lastPose = currentPose(); lastAnim = anim; anim = want; blendT = 0; if (!(want == A_WALK && lastAnim == A_RUN) && !(want == A_RUN && lastAnim == A_WALK)) animT = 0; }
        blendT = tmin(1.0f, blendT + dt * 6); animT += dt;
        tpRecoil = tmax(0.0f, tpRecoil - dt * 4.0f);
        if (fire && fireCool <= 0) { fireCool = .45f; flash = 1; tpRecoil = 1; vec3 m = muzzle(); for (int i = 0; i < 10; i++) { Spark s; s.p = m; s.v = fwdOf(yaw) * rnd(1.5f, 4) + V(rnd(-1, 1), rnd(-.5f, 1.5f), rnd(-1, 1)); s.life = rnd(.2f, .5f); sparks.push_back(s); } shoot();
            makeNoise(pos, NOISE_LOUD); }   // gunshots carry
        for (auto& s : sparks) { s.p += s.v * dt; s.v.y -= 9.8f * dt; s.life -= dt; } sparks.erase(std::remove_if(sparks.begin(), sparks.end(), [](const Spark& s) { return s.life <= 0; }), sparks.end());
        if (!camLocked) { int nc = pickCamera(cam); if (nc != cam) { cam = nc; if (transition) fadeT = 1; } }
        if (fadeT > 0) fadeT = tmax(0.0f, fadeT - dt * 4);
    }
    Key currentPose() const {
        Key k; if (deadT >= 0) k = zombiePose(Z_DEAD, deadT, 0);
        else if (hurtT > 0) { k = E->chr.anims.sample(A_IDLE, 0); float r = sinf(clampf((.7f - hurtT) / .7f, 0, 1) * PI); k.rot[B_CHEST].x += .45f * r; k.rot[B_HEAD].x += .5f * r; k.rot[B_HEAD].z += .3f * r;
            k.rot[B_UARM_L].x += .9f * r; k.rot[B_UARM_R].x += .7f * r; k.rot[B_UARM_L].z -= .3f * r; k.rot[B_THIGH_R].x += .25f * r; k.rootY -= .04f * r; }
        else k = E->chr.anims.sample(anim, animT);
        if (deadT < 0 && hurtT <= 0 && tpRecoil > 0) { float r = tpRecoil * tpRecoil;   /* the kick: the gun flips up, the arms bounce, the shoulders rock back */
            k.rot[B_UARM_R].x += .38f * r; k.rot[B_UARM_L].x += .36f * r; k.rot[B_FARM_R].x += .2f * r; k.rot[B_FARM_L].x += .2f * r;
            k.rot[B_HAND_R].z += anim == A_AIM ? .4f * r : 0; k.rot[B_HAND_R].x += anim == A_AIM ? 0 : .35f * r;   /* aiming, the wrist is rolled thumb-up: the muzzle flips up about z */
            k.rot[B_CHEST].x -= .09f * r; k.rot[B_HEAD].x -= .07f * r; k.rootY -= .012f * r; }
        return blendT < 1 ? Anims::blend(lastPose, k, blendT) : k; }
    vec3 muzzle() const { mat3 R[B_COUNT]; vec3 Pp[B_COUNT]; E->chr.skeleton(currentPose(), pos, yaw, R, Pp); return Pp[B_GUN] + mvec(R[B_GUN], E->chr.gunMuzzle); }

    // first person with a laser sight on your face: the more you look into it, the more it blinds you -
    // a red star where it comes from, streaks across the lens, the whole view washed red
    void laserGlare(Canvas& cv, const psx::Gte& g) {
        using namespace psx; const Scene& sc = E->sc;
        for (auto& s : sentries) { if (s.st < 1 || deadT >= 0 || s.li < 0) continue; const Light& l = sc.lights[s.li]; if (l.floor != floor) continue;
            vec3 lo = l.p + V(0, -.25f, 0), to = lo - g.camPos; float dl = len(to); if (dl < .5f) continue; to = to * (1 / dl);
            vec3 hp3, hn; if (castFrom(g.camPos, lo, hp3, hn, dl - .5f)) continue;                                  // a wall between you and it
            vec3 fw = camRay(g, SW * .5f, SH * .5f); float face = dot(fw, to); float k = smooth(.55f, .98f, face) * (s.st == 2 ? 1.0f : .8f);
            float sx, sy, z; bool onS = g.project(lo, sx, sy, z);
            int wash = (int)(k * k * 200 + (onS ? 25 : 0)); if (wash > 0) cv.blend(0, 0, SW, SH, RGBc(255, 20, 10), tmin(235, wash));   // the whole view goes red
            if (!onS || k <= 0) continue; float R = 8 + 150 * k * k, fl = .8f + .2f * sinf(t * 31);
            for (int yy = (int)(sy - R); yy <= (int)(sy + R); yy++) for (int xx = (int)(sx - R); xx <= (int)(sx + R); xx++) { if (xx < 0 || yy < 0 || xx >= SW || yy >= SH) continue;
                float dx = xx - sx, dy = yy - sy, d = sqrtf(dx * dx + dy * dy) / R; if (d >= 1) continue; float core = powf(1 - d, 3), streak = (fabsf(dy) < 1.5f + 3 * k ? (1 - fabsf(dx) / R) * .9f : 0) + (fabsf(dx) < 1 + k ? (1 - fabsf(dy) / R) * .35f : 0);
                float a = clampf((core * 1.4f + streak * .7f) * fl, 0, 1); if (a <= .01f) continue; int w = (int)(255 * tmin(1.0f, core * 2)); cv.pblend(xx, yy, RGBc(255, tmin(255, 30 + w), tmin(255, 20 + w * 3 / 4)), (int)(a * 255)); }
        }
    }
    // shine the flashlight at a fixed camera and it blinds the lens: a hot white star where the torch is, streaks across
    // the glass and the whole view washed out - stronger the more squarely it points at the camera and the nearer it is
    float camFlash = 0;   // last frame's strength (the tests read it)
    void torchFlare(Canvas& cv, const psx::Gte& g, vec3 tp, vec3 td, float inner, float outer, float range) {
        using namespace psx; const Scene& sc = E->sc; camFlash = 0;
        vec3 to = g.camPos - tp; float dl = len(to); if (dl < .3f || dl > range * 1.6f) return; to = to * (1 / dl);
        float k = smooth(outer - .06f, inner + .03f, dot(td, to)); if (k <= 0) return;
        vec3 hp3, hn; if (castFrom(tp, g.camPos, hp3, hn, dl - .4f)) return;   // a wall or box between the torch and the lens
        k *= 1 - smooth(range * .45f, range * 1.6f, dl); if (k <= .01f) return; camFlash = k;
        float sx, sy, z; bool onS = g.project(tp, sx, sy, z);
        int wash = (int)(k * k * 105); if (wash > 0) cv.blend(0, 0, SW, SH, RGBc(255, 246, 225), tmin(120, wash));   // the lens floods with light
        if (!onS) return; float R = 10 + 170 * k * k, fl = .9f + .1f * sinf(t * 23);
        for (int yy = (int)(sy - R); yy <= (int)(sy + R); yy++) for (int xx = (int)(sx - R); xx <= (int)(sx + R); xx++) { if (xx < 0 || yy < 0 || xx >= SW || yy >= SH) continue;
            float dx = xx - sx, dy = yy - sy, d = sqrtf(dx * dx + dy * dy) / R; if (d >= 1) continue;
            float core = powf(1 - d, 2.6f), streak = (fabsf(dy) < 1.2f + 2.5f * k ? (1 - fabsf(dx) / R) * .85f : 0) + (fabsf(dx) < .8f + k ? (1 - fabsf(dy) / R) * .4f : 0)
                + (fabsf(fabsf(dx) - fabsf(dy)) < 1 ? (1 - d) * .25f * k : 0);   // a faint diagonal star too
            float a = clampf((core * 1.5f + streak * .75f) * fl * (.35f + .65f * k), 0, 1); if (a <= .01f) continue; int w = (int)(255 * tmin(1.0f, core * 2.2f));
            cv.pblend(xx, yy, RGBc(tmin(255, 200 + w), tmin(255, 190 + w), tmin(255, 160 + w)), (int)(a * 255)); }
        // a couple of ghost rings across the lens, mirrored through the centre of the frame
        for (int gi = 1; gi <= 3; gi++) { float f = -.35f * gi, gx = SW * .5f + (sx - SW * .5f) * f, gy = SH * .5f + (sy - SH * .5f) * f, gr = 6 + gi * 5 * k;
            for (int yy = (int)(gy - gr); yy <= (int)(gy + gr); yy++) for (int xx = (int)(gx - gr); xx <= (int)(gx + gr); xx++) { if (xx < 0 || yy < 0 || xx >= SW || yy >= SH) continue;
                float d = sqrtf((xx - gx) * (xx - gx) + (yy - gy) * (yy - gy)) / gr; if (d >= 1) continue; cv.pblend(xx, yy, gi == 2 ? RGBc(160, 200, 255) : RGBc(255, 220, 160), (int)(k * 60 * (1 - d) * (d > .6f ? 1.5f : .6f))); } }
    }
    // first-person arms: the aim pose's forearms, hands and Colt, posed in a frame whose forward is the crosshair ray, with
    // the eye at the camera, nudged down and right so the gun sits bottom right; lowered while the gun comes up, kicked by
    // each shot. Returns the muzzle (for the flash)
    static constexpr float FP_GUN_X = .17f, FP_GUN_Y = -.13f, FP_GUN_Z = .38f;   /* where the grip sits: right, down, ahead of the eye (m) */
    vec3 fpArmsPose(const psx::Gte& g, vec3 aimD, vec3 right, vec3 down) {
        Key k = E->chr.anims.sample(A_AIM, t * .3f); float r = fpRecoil * fpRecoil, lo = (1 - gunUp) * (1 - gunUp);
        mat3 R0[B_COUNT]; vec3 P0[B_COUNT]; E->chr.skeleton(k, V(0, 0, 0), 0, R0, P0);
        vec3 camUp = down * -1.0f, fwd = norm(cross(camUp, right));   /* the camera's forward */
        if (dot(fwd, aimD) < 0) fwd = fwd * -1.0f;
        vec3 gp = g.camPos + right * FP_GUN_X + camUp * (FP_GUN_Y - .3f * lo + sinf(t * 1.7f) * .003f) + fwd * (FP_GUN_Z - .07f * r);
        vec3 tgt = g.camPos + aimD * 12.0f; vec3 bar = norm(tgt - gp);                       /* the barrel points at what the crosshair is on */
        bar = norm(bar + camUp * (.45f * r - .9f * lo));                                       /* kicked up by a shot, down while the gun comes up */
        vec3 upW = norm(camUp - bar * dot(camUp, bar)); upW = norm(upW + right * -.12f); upW = norm(upW - bar * dot(upW, bar));   /* the slide's top, canted in a touch */
        vec3 zW = cross(upW, bar * -1.0f);
        mat3 Rw; for (int i = 0; i < 3; i++) { float a[3] = { upW.x, upW.y, upW.z }, b[3] = { -bar.x, -bar.y, -bar.z }, c[3] = { zW.x, zW.y, zW.z }; Rw.m[i][0] = a[i]; Rw.m[i][1] = b[i]; Rw.m[i][2] = c[i]; }
        mat3 GT; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) GT.m[i][j] = R0[B_GUN].m[j][i];   /* the gun's pose-space frame, inverted */
        mat3 X = mmul(Rw, GT);   /* pose space -> world, with the gun landing on (gp, Rw) */
        for (int b = 0; b < B_COUNT; b++) { E->fpArmR[b] = mmul(X, R0[b]); E->fpArmP[b] = gp + mvec(X, P0[b] - P0[B_GUN]); }
        E->fpArmMask = 1u << B_FARM_R | 1u << B_HAND_R | 1u << B_FARM_L | 1u << B_HAND_L | 1u << B_GUN | 1u << B_UARM_R | 1u << B_UARM_L; E->fpArms = true;
        return E->fpArmP[B_GUN] + mvec(E->fpArmR[B_GUN], E->chr.gunMuzzle);
    }
    void renderFp(Canvas& cv) {
        using namespace psx; const Gte& g = E->fpG;
        if (fpPhase == 2) { cv.resize(SW, SH); cv.fill(0, 0, SW, SH, RGBc(0, 0, 0)); return; }   // still baking
        for (auto& z : zs) if (here(z)) { if (z.poolR > .02f) E->pools.push_back({ z.pos - fwdOf(z.yaw) * .45f, z.poolR, z.seed }); E->extras.push_back({ zPose(z), z.pos, z.yaw, z.look, z.st, z.stT, z.seed, z.gait }); }
        vec3 aimD = camRay(g, chX + .5f, chY + .5f); vec3 r = V(g.camR.m[0][0], g.camR.m[0][1], g.camR.m[0][2]), dn = V(g.camR.m[1][0], g.camR.m[1][1], g.camR.m[1][2]);
        vec3 muz = g.camPos + aimD * .6f + r * .14f + dn * .16f;
        bool arms3d = E->chr.gunGlb; float fsx = 0, fsy = 0;
        if (arms3d) muz = fpArmsPose(g, aimD, r, dn);   // your arms and the Colt, out of the aim pose, hung off the camera
        if (torch) { E->fl.on = true; E->fl.pos = g.camPos + r * .12f + dn * .12f; E->fl.dir = aimD; }   // the beam follows the crosshair
        E->frame(Engine::FP_CAM, realtime, false, Key(), pos, yaw, 0, &sparks, flash, 0, muz);   // the fade goes on last, over the gun and crosshair too
        cv.resize(SW, SH); E->gpu.display(cv.px.data());
        if (arms3d) { float zz; if (flash > .3f && g.project(muz, fsx, fsy, zz)) { int fx = (int)fsx, fy = (int)fsy, R = 15; for (int yy = -R; yy <= R; yy++) for (int xx = -R; xx <= R; xx++) {
                float d = sqrtf((float)(xx * xx + yy * yy * 2)) / R; float spike = fabsf(sinf(atan2f((float)yy, (float)xx) * 3 + t * 40)) * .35f; float a = clampf(1 - d + spike * (1 - d * .5f), 0, 1); if (a <= 0) continue;
                cv.pblend(fx + xx, fy + yy, RGBc(255, 200 + (int)(55 * a), 90 + (int)(140 * a)), (int)(a * a * flash * 255)); } } }
        // (no Colt model: the old hand-drawn gun) seen from behind in both hands, bottom right, leaning toward the crosshair and kicking up on each shot
        else { int ky =(int)(-fpRecoil * fpRecoil * 26) +(int)(sinf(t * 1.7f) * 1.5f) + (int)((1 - gunUp) * (1 - gunUp) * 70); int gx = (int)(SW * .66f + (chX - SW / 2) * .18f), gy = SH - 50 + ky + (int)((chY - SH / 2) * .12f);
        u32 dark = RGBc(22, 22, 26), mid = RGBc(48, 48, 54), hi = RGBc(86, 86, 96), skin = RGBc(118, 84, 64), skinD = RGBc(80, 56, 42), sleeve = RGBc(40, 46, 58);
        for (int row = 0; row < 16; row++) { int w = 8 + row * 10 / 16; cv.fill(gx - w / 2, gy - 16 + row, w, 1, row < 2 ? hi : mid); }   // slide top, narrowing toward the muzzle
        cv.fill(gx - 1, gy - 19, 3, 3, dark);                                                                                     // front sight
        cv.fill(gx - 10, gy, 20, 15, mid); cv.fill(gx - 10, gy, 20, 2, hi); cv.fill(gx - 9, gy - 3, 6, 3, dark); cv.fill(gx + 3, gy - 3, 6, 3, dark);   // slide back, rear sight
        cv.fill(gx - 8, gy + 15, 16, 50, dark); cv.fill(gx - 3, gy + 15, 2, 50, mid);                                             // grip
        cv.fill(gx - 23, gy + 16, 17, 34, skin); cv.fill(gx + 6, gy + 16, 17, 34, skin); cv.fill(gx - 23, gy + 16, 17, 3, skinD); cv.fill(gx + 6, gy + 16, 17, 3, skinD);   // hands
        cv.fill(gx - 7, gy + 11, 6, 9, skin); cv.fill(gx + 1, gy + 11, 6, 9, skin); cv.fill(gx - 7, gy + 11, 6, 2, skinD); cv.fill(gx + 1, gy + 11, 6, 2, skinD);       // thumbs
        for (int k = 0; k < 4; k++) { cv.fill(gx - 23, gy + 22 + k * 7, 17, 1, skinD); cv.fill(gx + 6, gy + 22 + k * 7, 17, 1, skinD); }                              // fingers
        cv.fill(gx - 26, gy + 46, 52, 30, sleeve); cv.fill(gx - 26, gy + 46, 52, 2, RGBc(60, 68, 84));                          // cuffs
        if (flash > .3f) { int fx = gx, fy = gy - 24, R = 15; for (int yy = -R; yy <= R; yy++) for (int xx = -R; xx <= R; xx++) {   // a soft round flash with a few spikes
            float d = sqrtf((float)(xx * xx + yy * yy * 2)) / R; float spike = fabsf(sinf(atan2f((float)yy, (float)xx) * 3 + t * 40)) * .35f; float a = clampf(1 - d + spike * (1 - d * .5f), 0, 1); if (a <= 0) continue;
            cv.pblend(fx + xx, fy + yy, RGBc(255, 200 + (int)(55 * a), 90 + (int)(140 * a)), (int)(a * a * flash * 255)); } } }
        int x = (int)chX, y = (int)chY;
        if (aiming) {   // crosshair: red over a zombie, an X when a shot lands
            float th; bool hd; int over = fpPick(th, hd); u32 cc = over >= 0 ? (hd ? RGBc(255, 60, 40) : RGBc(255, 150, 60)) : RGBc(230, 230, 230); int gap = 3 + (int)(fpRecoil * 7);
            cv.fill(x - gap - 5, y, 5, 1, cc); cv.fill(x + gap + 1, y, 5, 1, cc); cv.fill(x, y - gap - 5, 1, 5, cc); cv.fill(x, y + gap + 1, 1, 5, cc); cv.fill(x, y, 1, 1, cc);
        } else {        // the investigate cursor: a small ring, brighter (with a dot) over something worth a look or an item
            Look L = fpLook(); const Scene& sc = E->sc; bool hot = (L.kind == 1 && (sc.boxes[L.idx].pickup || !sc.boxes[L.idx].look.empty()) && L.t < 6.5f) || L.kind == 2; bool item = L.kind == 1 && sc.boxes[L.idx].pickup;
            u32 cc = item ? RGBc(255, 220, 90) : hot ? RGBc(140, 220, 255) : RGBc(170, 170, 170); int r = hot ? 5 : 4;
            for (int a = 0; a < 24; a++) { float an = a * PI / 12; cv.fill(x + (int)lroundf(cosf(an) * r), y + (int)lroundf(sinf(an) * r), 1, 1, cc); } if (hot) cv.fill(x, y, 1, 1, cc);
            if (hot) { std::string nm = L.kind == 2 ? zs[L.idx].name : sc.boxes[L.idx].name; cv.text(x + 9, y - 6, nm.c_str(), cc); }
        }
        if (fpHitT > 0) { u32 hc = fpHead ? RGBc(255, 60, 40) : RGBc(255, 255, 255); for (int k = 3; k < 7; k++) { cv.fill(x - k, y - k, 1, 1, hc); cv.fill(x + k, y - k, 1, 1, hc); cv.fill(x - k, y + k, 1, 1, hc); cv.fill(x + k, y + k, 1, 1, hc); } }
        if (dmgFlash > 0) cv.blend(0, 0, SW, SH, RGBc(170, 0, 0), (int)(dmgFlash * 110));
        laserGlare(cv, g);
        if (!showNotes) drawHealth(cv);
        if (!showNotes && (fpPhase == 3 || (fpPhase == 4 && fpT < 3.0f))) { cv.text(5, 5, "click: look  right: gun", RGBc(200, 200, 200)); cv.text(5, 5 + TXT_LH, "A/D turn  W/S up/down", RGBc(200, 200, 200)); cv.text(5, 5 + 2 * TXT_LH, "Tab notes  Q back", RGBc(200, 200, 200)); }
        drawOverlays(cv);
        if (fadeT > 0) cv.blend(0, 0, SW, SH, RGBc(0, 0, 0), (int)(clampf(fadeT, 0, 1) * 255));
    }
    // the whole play frame, HUD and text included, goes through the same "TV" at the end
    void render(Canvas& cv) { GameFontScope gameFont; updateArea(); renderFrame(cv); E->liveArea = -1; if (psx::S.video && cv.w == psx::SW && cv.h == psx::SH) videoPass(cv); }
    // composite video into a CRT, as the PS1 was usually seen: luma softened over ~2 pixels, colour smeared wider
    // (chroma bleed), a touch of vertical blur, then back to the GPU's 15-bit colour with its 4x4 ordered dither
    static void videoPass(Canvas& cv) {
        using namespace psx; const int W = SW, H = SH; static std::vector<float> Y, I, Q, t0, t1, t2;
        Y.resize(W * H); I.resize(W * H); Q.resize(W * H); t0.resize(W * H); t1.resize(W * H); t2.resize(W * H);
        for (int i = 0; i < W * H; i++) { u32 c = cv.px[i]; float r = (float)(c & 255), g = (float)(c >> 8 & 255), b = (float)(c >> 16 & 255);
            Y[i] = .299f * r + .587f * g + .114f * b; I[i] = .596f * r - .274f * g - .322f * b; Q[i] = .211f * r - .523f * g + .312f * b; }
        for (int y = 0; y < H; y++) { const int o = y * W;   // horizontal: luma [1 2 1], chroma [1 2 3 3 2 1]-ish (lags a pixel to the right, like a cheap encoder)
            for (int x = 0; x < W; x++) { auto at = [&](const std::vector<float>& v, int dx) { return v[o + tclamp(x + dx, 0, W - 1)]; };
                t0[o + x] = (at(Y, -1) + 2 * at(Y, 0) + at(Y, 1)) * .25f;
                t1[o + x] = (at(I, -3) + 2 * at(I, -2) + 3 * at(I, -1) + 3 * at(I, 0) + 2 * at(I, 1) + at(I, 2)) / 12.0f;
                t2[o + x] = (at(Q, -3) + 2 * at(Q, -2) + 3 * at(Q, -1) + 3 * at(Q, 0) + 2 * at(Q, 1) + at(Q, 2)) / 12.0f; } }
        static const int DM[4][4] = { { -4, 0, -3, 1 }, { 2, -2, 3, -1 }, { -3, 1, -4, 0 }, { 3, -1, 2, -2 } };   // the GPU's dither table
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { int i = y * W + x, u = y > 0 ? i - W : i, d = y < H - 1 ? i + W : i;
            float yy = (t0[u] + 6 * t0[i] + t0[d]) * .125f, ii = (t1[u] + 2 * t1[i] + t1[d]) * .25f, qq = (t2[u] + 2 * t2[i] + t2[d]) * .25f;   // vertical softening
            float r = yy + .956f * ii + .621f * qq, g = yy - .272f * ii - .647f * qq, b = yy - 1.106f * ii + 1.703f * qq; int dd = DM[y & 3][x & 3];
            auto q5 = [&](float v) { int c = tclamp((int)lroundf(v) + dd, 0, 255) >> 3; return c << 3 | c >> 2; };
            cv.px[i] = RGBc(q5(r), q5(g), q5(b)); }
    }
    void renderFrame(Canvas& cv) {
        using namespace psx; GameFontScope gameFont;   // everything drawn in play uses the typewriter font
        if (doorPhase == 2) { E->doorScene(doorT / 2.2f, doorStairs, doorHingeRight, doorPull); cv.resize(SW, SH); E->gpu.display(cv.px.data()); return; }
        if (deadT >= 0 && deathR >= DEATH_SCREEN) { renderDeath(cv); return; }
        if ((fpPhase >= 2 && fpPhase <= 5) || (fpPhase == 1 && fpTurning)) { sentryBeams(true); renderFp(cv); return; }
        sentryBeams();
        for (auto& z : zs) if (here(z)) { if (z.poolR > .02f) E->pools.push_back({ z.pos - fwdOf(z.yaw) * .45f, z.poolR, z.seed }); E->extras.push_back({ zPose(z), z.pos, z.yaw, z.look, z.st, z.stT, z.seed, z.gait }); }
        if (torch && (deadT < 0 || deadT < .6f)) { vec3 f = fwdOf(yaw); vec3 r = V(-f.z, 0, f.x); E->fl.on = true; E->fl.pos = pos + V(0, 1.3f, 0) + f * .3f + r * .1f;
            float tilt = anim == A_AIM ? .08f : .2f; E->fl.dir = norm(f * cosf(tilt) + V(0, -sinf(tilt), 0)); }
        bool torchOn = E->fl.on; vec3 torchP = E->fl.pos, torchD = E->fl.dir; float torchIn = E->fl.inner, torchOut = E->fl.outer, torchR = E->fl.range;   // frame() clears fl
        float deathFade = deadT >= 0 ? clampf((deathR - (DEATH_SLOW - .1f)) / (DEATH_SCREEN - (DEATH_SLOW - .1f)), 0, 1) : 0;   // slow motion, then to black
        Key k = currentPose(); E->frame(cam, realtime, true, k, pos, yaw, deadT >= 0 ? 0 : sinf(t * 2.1f), &sparks, flash, tmax(fadeT, deathFade), muzzle());
        if (showVram) { cv.resize(VW, VH); for (int y = 0; y < VH; y++) for (int x = 0; x < VW; x++) cv.px[y * VW + x] = from555(E->gpu.vram[y * VW + x]); cv.text(6, 6, "VRAM 1024x512: framebuffers left, character page x640, room textures x704, CLUTs bottom rows", RGBc(255, 255, 120)); return; }
        cv.resize(SW, SH); E->gpu.display(cv.px.data());
        Gte g = E->camGte(cam);
        if (inSky()) rain(cv, 1 - deathFade);
        if (torchOn) torchFlare(cv, g, torchP, torchD, torchIn, torchOut, torchR);
        if (showMask && cam < (int)E->bgs.size() && E->bgs[cam].ok) for (int i = 0; i < SW * SH; i++) { u16 d = E->bgs[cam].depth[i]; if (d != 0xffff) cv.pblend(i % SW, i / SW, RGBc(255 - tmin(255, d / 40), 40, tmin(255, d / 40)), 110); }
        if (showZones) {
            const Scene& sc = E->sc; float ey = sc.elev(floor); auto ln3 = [&](vec3 a, vec3 b, u32 c) { for (int s = 0; s < 24; s++) { vec3 p0 = mix(a, b, s / 24.0f), p1 = mix(a, b, (s + 1) / 24.0f); float x0, y0, z0, x1, y1, z1; if (g.project(p0, x0, y0, z0) && g.project(p1, x1, y1, z1)) cv.line((int)x0, (int)y0, (int)x1, (int)y1, c); } };
            for (size_t i = 0; i < sc.cams.size(); i++) { if (sc.cams[i].floor != floor) continue; auto& z = sc.cams[i].zone; for (size_t j = 0; j < z.size(); j++) ln3(V(z[j].x, ey, z[j].z), V(z[(j + 1) % z.size()].x, ey, z[(j + 1) % z.size()].z), (int)i == cam ? RGBc(80, 255, 120) : RGBc(255, 160, 40)); }
            for (auto& s : sc.solid) if (s.floor == floor) ln3(V(s.a.x, ey, s.a.z), V(s.b.x, ey, s.b.z), RGBc(255, 60, 60));
        }
        char b[200];
        if (help) {
            cv.blend(0, 0, SW, SH, RGBc(0, 0, 0), 150); int y = 2; auto L = [&](const char* s, bool on) { cv.text(6, y, s, on ? RGBc(150, 255, 150) : RGBc(200, 200, 200)); y += TXT_LH; };
            snprintf(b, sizeof b, "CAM %s%s  %s", E->sc.cams.empty() ? "-" : E->sc.cams[cam].name.c_str(), camLocked ? " (locked)" : "", realtime ? "REAL-TIME ROOM" : (E->fresh(cam) ? "BAKED BG" : "NOT BAKED - real-time")); cv.text(6, y, b, RGBc(255, 230, 120)); y += TXT_LH;
            L("1 affine UVs", S.affine); L("2 GTE snapping", S.snap); L("3 dither", S.dither); L("4 15-bit colour", S.rgb555); L("5 OT sort (off: z-buf)", S.otSort);
            snprintf(b, sizeof b, "6 depth mask: %s", S.maskMode == 0 ? "off" : S.maskMode == 1 ? "polygon" : "pixel"); L(b, S.maskMode != 0);
            L("7 gouraud", S.gouraud); L("8 fog", S.fog); L("9 textures", S.textures); L("0 coarse verts", S.coarseVerts); L("P poly limits  N step anim", S.limits);
            L("R real-time room  V vram  M mask  K zones", realtime); L("O video filter (blur, bleed, dither)", S.video);
            snprintf(b, sizeof b, "%s  T %s  [ ] cams  H hide", camRel ? "C cam-relative" : "C tank controls", transition ? "fade" : "cut"); L(b, false);
            L("arrows move, shift run", false); L("space / right mouse aim, click / ctrl fire", false); L("E door   Q first person", false); L("F flashlight  Tab notes  Esc editor", torch);
        } else { snprintf(b, sizeof b, "%s  %s  H: help", E->sc.floors[tclamp(floor, 0, (int)E->sc.floors.size() - 1)].name.c_str(), E->sc.cams.empty() ? "-" : E->sc.cams[cam].name.c_str()); cv.text(5, 5, b, RGBc(220, 220, 220)); }
        if (dmgFlash > 0) cv.blend(0, 0, SW, SH, RGBc(170, 0, 0), (int)(dmgFlash * 110));
        if (!help) drawHealth(cv);
        drawOverlays(cv);
        if (deathFade > 0) cv.blend(0, 0, SW, SH, RGBc(0, 0, 0), (int)(deathFade * 255));   // the HUD goes to black with the world
    }
    bool inSky() const { const Scene& sc = E->sc; int r = sc.roomAt(floor, P(pos.x, pos.z)); return r >= 0 && sc.rooms[r].sky; }
    // rain in open-air rooms: thin slanted streaks over the frame, a few splashes low down
    void rain(Canvas& cv, float k) {
        using namespace psx; if (k <= 0) return; float tt = GetTickCount() % 1000000 / 1000.0f;
        for (int i = 0; i < 170; i++) { float h1 = hashf(i, 1, 301), h2 = hashf(i, 2, 303), h3 = hashf(i, 3, 305); float sp = 260 + 160 * h3, L = 5 + 7 * h3;
            float y = fmodf(h2 * (SH + 40) + tt * sp, (float)(SH + 40)) - 20, x = fmodf(h1 * (SW + 40) + y * .18f + tt * 12, (float)(SW + 40)) - 20; int a = (int)((26 + 40 * h3) * k);
            for (int s = 0; s < (int)L; s++) cv.pblend((int)(x - s * .18f), (int)(y - s), RGBc(170, 180, 195), a); }
        for (int i = 0; i < 26; i++) { float ph = fmodf(tt * 2.3f + hashf(i, 5, 307), 1.0f); if (ph > .25f) continue; int x = (int)(hashf(i, 6, 309 + (int)(tt * 2.3f + hashf(i, 5, 307))) * SW), y = SH - 70 + (int)(hashf(i, 7, 311 + (int)(tt * 2.3f)) * 66);
            int a = (int)(60 * k * (1 - ph * 4)); cv.pblend(x - 1, y, RGBc(180, 190, 200), a); cv.pblend(x + 1, y, RGBc(180, 190, 200), a); cv.pblend(x, y - 1, RGBc(180, 190, 200), a); }
    }
    // the death screen: nothing of the world left, only the figures, the camera slowly circling your body in its spreading blood
    void renderDeath(Canvas& cv) {
        using namespace psx; float tt = deathR - DEATH_SCREEN; Engine& e = *E;
        vec3 back = fwdOf(yaw) * -1.0f; vec3 c = pos + back * .55f + V(0, .25f, 0); float a = yaw + .8f + tt * .42f, R = 2.9f - .5f * smooth(0, 8, tt);
        vec3 eyeP = c + V(sinf(a) * R, 1.55f + .25f * sinf(tt * .37f), -cosf(a) * R); e.orbitG.setCamera(eyeP, c, 48); e.orbitFloor = floor; e.noWorld = true;
        e.pools.push_back({ pos + back * .5f, tmax(.05f, corpsePool), 3.3f });
        for (auto& z : zs) if (here(z) && len(z.pos - pos) < 9) { if (z.poolR > .02f) e.pools.push_back({ z.pos - fwdOf(z.yaw) * .45f, z.poolR, z.seed }); e.extras.push_back({ zPose(z), z.pos, z.yaw, z.look, z.st, z.stT, z.seed, z.gait }); }
        float fade = clampf(1 - tt / .9f, 0, 1);
        e.frame(Engine::ORBIT_CAM, false, true, currentPose(), pos, yaw, 0, &sparks, 0, fade, pos); e.noWorld = false;
        cv.resize(SW, SH); e.gpu.display(cv.px.data());
        deathTitle(cv, tt - .5f);
        if (tt > 1.6f) { const char* b2 = "Enter: try again   Esc: editor"; int al = (int)(clampf((tt - 1.6f) / .6f, 0, 1) * 255); cv.text(SW / 2 - Canvas::textW(b2) / 2, SH - 34, b2, RGBc(al * 190 / 255, al * 190 / 255, al * 190 / 255)); }
    }
    // "YOU JUST DIED" in big red letters, blood running down from them in drips that slow as they lengthen
    void deathTitle(Canvas& cv, float tt) {
        using namespace psx; if (tt <= 0) return; const char* s = "YOU JUST DIED"; int tw = Canvas::textW(s) + 2, th = TXT_LH + 2; Canvas m; m.resize(tw, th); m.fill(0, 0, tw, th, 0xff000000u); m.text(1, 1, s, RGBc(255, 255, 255), false);
        const int SC = 2; int ox = SW / 2 - tw * SC / 2, oy = 24; float ap = clampf(tt / .7f, 0, 1);
        auto lit = [&](int x, int y) { return x >= 0 && y >= 0 && x < tw && y < th && (m.px[(size_t)y * tw + x] & 255) > 100; };
        for (int y = 0; y < th; y++) for (int x = 0; x < tw; x++) if (lit(x, y)) { float g = (float)y / th; int r = (int)(205 - 70 * g), gg = (int)(18 - 10 * g);
            for (int j = 0; j < SC; j++) for (int i = 0; i < SC; i++) cv.pblend(ox + x * SC + i, oy + y * SC + j, RGBc(r, gg, gg / 2 + 4), (int)(ap * 255)); }
        for (int x = 0; x < tw; x++) { int yb = -1; for (int y = th - 1; y >= 0; y--) if (lit(x, y)) { yb = y; break; } if (yb < 0) continue;
            for (int sub = 0; sub < SC; sub++) { int col = x * SC + sub; float h0 = hashf(col, 1, 401); if (h0 > .3f) continue;
                float delay = .2f + hashf(col, 2, 403) * 2.2f, maxL = 8 + 95 * powf(hashf(col, 3, 405), 1.7f), sp = 14 + 30 * hashf(col, 4, 407); float run = tt - delay; if (run <= 0) continue;
                float Ln = maxL * (1 - expf(-run * sp / maxL)); int x0 = ox + col, y0 = oy + yb * SC + SC; int wdt = hashf(col, 5, 409) > .7f ? 2 : 1;
                for (int k = 0; k < (int)Ln; k++) { float f = (float)k / tmax(1.0f, Ln); int r = (int)(170 - 60 * f); for (int w2 = 0; w2 < wdt; w2++) cv.pblend(x0 + w2, y0 + k, RGBc(r, 6, 4), (int)(ap * 245)); }
                int by = y0 + (int)Ln; cv.pblend(x0 - 1, by, RGBc(150, 8, 6), (int)(ap * 200)); cv.pblend(x0 + wdt, by, RGBc(150, 8, 6), (int)(ap * 200)); for (int w2 = -1; w2 <= wdt; w2++) cv.pblend(x0 + w2, by + 1, RGBc(120, 6, 4), (int)(ap * 230));
                cv.pblend(x0, by + 2, RGBc(110, 5, 4), (int)(ap * 200)); } }
    }
    // condition (STABLE / INJURED / CRITICAL) with a sweeping ECG trace under it: faster and more ragged the worse it gets, flat when dead
    static float ecgWave(float p) {   // one heartbeat, p in [0,1): P wave, QRS spike, T wave
        auto gs = [](float x, float c, float w) { float d = (x - c) / w; return expf(-d * d); };
        return .16f * gs(p, .1f, .04f) - .18f * gs(p, .2f, .018f) + 1.0f * gs(p, .24f, .022f) - .35f * gs(p, .285f, .02f) + .3f * gs(p, .48f, .055f);
    }
    void drawHealth(Canvas& cv) {
        using namespace psx; GameFontScope gameFont;   // the typewriter font, wherever it's drawn from
        int lvl = hp > 66 ? 0 : hp > 33 ? 1 : 2; bool dead = hp <= 0;
        const char* cond = dead ? "DEAD" : lvl == 0 ? "STABLE" : lvl == 1 ? "INJURED" : "CRITICAL";
        int cr = lvl == 0 ? 80 : lvl == 1 ? 255 : 250, cg = lvl == 0 ? 235 : lvl == 1 ? 140 : 50, cb = lvl == 0 ? 110 : lvl == 1 ? 30 : 40; if (dead) { cr = 70; cg = 150; cb = 255; }
        else if (poisonT > 0) { cond = "POISON"; cr = 190; cg = 80; cb = 255; }   // poisoned: the same trace (it still follows your health), in purple
        // violence follows the damage continuously: 0 at full health, 1 at death's door
        float s = dead ? 0 : clampf(1 - hp / 100.0f, 0, 1), s2 = s * s;
        float bpm = 64 + 125 * powf(s, 1.3f), speed = 34 + 14 * s;   // pixels per second
        float now = (GetTickCount() % 600000) / 1000.0f;   // kept small so float time stays precise after long uptimes
        auto hsh = [](float x) { return fabsf(fmodf(sinf(x * 12.9898f + 78.233f) * 43758.5453f, 1.0f)); };
        auto val = [&](float tm) -> float { if (dead) return 0;
            float ph = tm * bpm / 60, beat = floorf(ph), p = ph - beat, h1 = hsh(beat), h2 = hsh(beat + 31.7f), h3 = hsh(beat + 77.1f);
            float noise = (hsh(floorf(tm * 260)) - .5f) * (.02f + .3f * s2) + sinf(tm * 2.3f) * .12f * s;   // hiss and wander
            if (s > .55f && h3 < (s - .55f) * 1.1f)   // fibrillation: a beat lost in chaotic squiggle
                return (sinf(tm * 47) * .5f + sinf(tm * 83 + h1 * 6) * .35f) * (.4f + .6f * s) + noise;
            if (h2 < s2 * .22f) return noise + .04f * sinf(p * 9);                 // a dropped beat
            p = clampf(p * (1 + (h1 - .5f) * .7f * s), 0, 1);                       // uneven timing
            float amp = (1 + .9f * s) * (1 - .45f * s * h1 + .45f * s * h2);       // wilder, uneven spikes
            float v = ecgWave(p) * amp;
            if (h1 > 1 - s2 * .5f) { float d = (p - .6f) / .05f; v -= 1.5f * s * expf(-d * d); }   // an ectopic kick, deep and wide
            if (p > .26f && p < .5f) v += .3f * s;                                  // the ST segment lifts
            return v + noise; };
        float kick = fabsf(val(now - 1.5f / speed)) > .7f ? 1.0f : 0.0f;   // the monitor jolts on each big spike
        int jx = 0, jy = 0; if (s > .3f && kick > 0) { jx = (int)lroundf((hsh(floorf(now * 30)) - .5f) * 5 * s2); jy = (int)lroundf((hsh(floorf(now * 30) + 9) - .5f) * 4 * s2); }
        const int W = 64, H = 22, x0 = SW - W - 6 + jx, y0 = 7 + TXT_LH + jy;
        bool blink = s > .66f && kick > 0;   // the label flashes white with the beat when critical
        if (*cond) cv.text(SW - Canvas::textW(cond) - 6 + jx, 5 + jy, cond, blink ? RGBc(255, 230, 220) : RGBc(cr, cg, cb));
        cv.blend(x0 - 1, y0 - 1, W + 2, H + 2, 0, 150);
        if (kick > 0 && s > .3f) cv.blend(x0 - 1, y0 - 1, W + 2, H + 2, RGBc(cr, cg, cb), (int)(40 * s));   // the screen flares on the spike
        for (int gx = 0; gx < W; gx += 8) for (int gy = 0; gy < H; gy += 2) cv.pblend(x0 + gx, y0 + gy, RGBc(cr, cg, cb), 30);   // faint grid
        float sweep = fmodf(now * speed, (float)W); int over = (int)(7 * s);   // the worse it gets, the further the trace punches out of the box
        int py = -1;   // dead: the label reads DEAD and the trace is a plain blue flatline
        for (int i = 0; i < W; i++) {
            float age = fmodf(sweep - i + W, (float)W);   // pixels since this column was drawn
            if (age > W - 7) { py = -1; continue; }       // the erase gap ahead of the pen
            float v = 0; for (int k = 0; k < 4; k++) { float sm = val(now - (age + k * .25f) / speed); if (fabsf(sm) > fabsf(v)) v = sm; }   // keep the peak inside the column
            int y = y0 + H - 7 - (int)lroundf(v * (H - 9)); y = tclamp(y, y0 - over, y0 + H - 1 + over / 2);
            float br = 1 - age / W * .75f; u32 c = RGBc((int)(cr * br), (int)(cg * br), (int)(cb * br));
            if (py >= 0) { cv.line(x0 + i - 1, py, x0 + i, y, c); if (s > .4f) cv.line(x0 + i - 1, py + 1, x0 + i, y + 1, c); }   // a heavier pen when hurt
            else cv.fill(x0 + i, y, 1, 1, c);
            if (age < 1.5f) cv.fill(x0 + i, y - 1, 2, 2, RGBc(255, 255, 255));
            py = y;
        }
    }
    // the spoken line (word-wrapped across the bottom), the item banner and the notebook (Tab)
    static std::vector<std::string> wrapText(const std::string& s, int wmax) {
        std::vector<std::string> out; std::string line, word; for (size_t i = 0; i <= s.size(); i++) { char ch = i < s.size() ? s[i] : ' ';
            if (ch == ' ') { if (word.empty()) continue; std::string tl = line.empty() ? word : line + " " + word; if (Canvas::textW(tl.c_str()) > wmax && !line.empty()) { out.push_back(line); line = word; } else line = tl; word.clear(); } else word += ch; }
        if (!line.empty()) out.push_back(line); return out;
    }
    void drawOverlays(Canvas& cv) {
        using namespace psx;
        if (noteT > 0 && !showNotes) { std::vector<std::string> ls = wrapText(note, SW - 24); int h = (int)ls.size() * TXT_LH + 6, y0 = SH - 6 - h; int w = 0; for (auto& l : ls) w = tmax(w, Canvas::textW(l.c_str()));
            cv.blend(SW / 2 - w / 2 - 5, y0, w + 10, h, 0, 170); for (size_t i = 0; i < ls.size(); i++) cv.text(SW / 2 - Canvas::textW(ls[i].c_str()) / 2, y0 + 3 + (int)i * TXT_LH, ls[i].c_str(), RGBc(255, 255, 255)); }
        if (invT > 0 && !inventory.empty()) { std::string b = "+ " + inventory.back(); int w = Canvas::textW(b.c_str()); cv.blend(SW - w - 14, 24, w + 10, TXT_LH + 4, 0, 160); cv.text(SW - w - 9, 26, b.c_str(), RGBc(255, 220, 90)); }
        if (showNotes) {
            cv.blend(0, 0, SW, SH, 0, 140); cv.fill(10, 10, SW - 20, SH - 20, RGBc(24, 20, 14)); cv.frame(10, 10, SW - 20, SH - 20, RGBc(120, 100, 70)); int y = 16;
            cv.text(18, y, "NOTES", RGBc(255, 220, 150)); y += TXT_LH + 2;
            if (notes.empty()) { cv.text(18, y, "Nothing yet. Look around (Q, then click).", RGBc(170, 160, 140)); y += TXT_LH; }
            for (auto& n : notes) for (auto& l : wrapText(n, SW - 44)) { if (y > SH - 60) break; cv.text(22, y, l.c_str(), RGBc(225, 215, 195)); y += TXT_LH; }
            y = tmax(y + 4, SH - 46); cv.text(18, y, "ITEMS", RGBc(255, 220, 150)); y += TXT_LH;
            std::string it; for (auto& s : inventory) it += (it.empty() ? "" : ", ") + s; cv.text(22, y, it.empty() ? "(none)" : it.c_str(), RGBc(225, 215, 195));
        }
    }
};
