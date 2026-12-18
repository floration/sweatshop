// game.h - the test mode, and the pieces of the frame both modes share:
//   CameraSystem    fixed angles, zone (or visibility) based switching per floor, cut / fade transitions, camera-relative input
//   LightingSystem  scene point lights boiled down to the GTE's 3 directional lights per object, with a shadow check
//   Compositor      background -> draw buffer, character + shadow + particles through the OT, overlays, display
//   Door transitions: walking into a closed door fades out, plays the door-opening scene, and puts you on the other side
//   (or at the linked door, which can be on another floor).
#pragma once
#include "world.h"
#include "actor.h"
#include "draw.h"

struct Input { bool down[256] = {}, hit[256] = {}; int mx = 0, my = 0, wheel = 0; bool lb = false, rb = false, mb = false, lbHit = false, rbHit = false, lbUp = false, rbUp = false; std::string chars; };
static Input g_in;
static inline bool key(int k) { return g_in.down[k & 255]; }
static inline bool hit(int k) { return g_in.hit[k & 255]; }

struct Spark { vec3 p, v; float life; int kind = 0; };   // kind 0 muzzle spark (additive glow), 1 blood
struct ActorInst { Key pose; vec3 pos; float yaw; };     // an extra figure for this frame (zombies)
struct Pool { vec3 p; float r; float seed; };          // a blood pool on the floor

struct Engine {
    Scene sc; psx::Gpu gpu; psx::TexMgr tm; WorldMesh wm; Character chr, zom; psx::OT ot; std::vector<Background> bgs; int doorTex = 0, frameTex = 0;
    std::vector<ActorInst> extras; std::vector<Pool> pools;   // filled before frame(), cleared by it
    std::vector<std::string> taken;                          // items picked up this play (not drawn)
    // the flashlight: a spot light carried by the player. Set before frame() (which turns it off again).
    // It lights the world mesh's vertices (gouraud, with a shadow ray per vertex); over a baked background those
    // lit polygons are added on top (textured, additive, depth-tested against the background's depth), so the
    // pre-rendered picture lights up where the beam falls.
    struct Flashlight { bool on = false; vec3 pos, dir; vec3 col = { 1.0f, .92f, .76f }; float range = 13, inner = .94f, outer = .80f, power = 2.4f; } fl;
    std::vector<vec3> flashCols; int flashLit = 0;
    vec3 flashAt(vec3 p, vec3 n) const {
        vec3 L = fl.pos - p; float d = len(L); if (d > fl.range || d < 1e-3f) return V(0, 0, 0); L = L * (1 / d); float lam = dot(n, L); if (lam <= 0) return V(0, 0, 0);
        float sp = smooth(fl.outer, fl.inner, -dot(L, fl.dir)); if (sp <= 0) return V(0, 0, 0); float w = 1 - (d / fl.range) * (d / fl.range); float att = w * w * fl.power / (1 + d * d * .10f);
        if (sc.bvh.occluded(p + n * .03f, L, d - .08f)) return V(0, 0, 0); return fl.col * (lam * sp * att);
    }
    void computeFlash(int floor) {
        const auto& P = wm.polys; flashCols.assign(P.size() * 4, V(0, 0, 0)); flashLit = 0;
        for (size_t pi = 0; pi < P.size(); pi++) { const RPoly& r = P[pi]; if (floor >= 0 && r.floor != floor) continue; vec3 c = (r.p[0] + r.p[r.n - 1]) * .5f; vec3 d = c - fl.pos; float dl = len(d);
            if (dl > fl.range + .8f || (dl > 1.2f && dot(d, fl.dir) < dl * (fl.outer - .25f))) continue; bool any = false;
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
    void flashRig(psx::LightRig& L, vec3 c) const {
        if (!fl.on) return; vec3 d = fl.pos - c; float dl = len(d); if (dl > fl.range || dl < .05f) return; vec3 ld = d * (1 / dl); float sp = smooth(fl.outer - .05f, fl.inner, -dot(ld, fl.dir)); if (sp <= 0) return;
        if (sc.bvh.occluded(c, ld, dl - .1f)) return; float w = 1 - (dl / fl.range) * (dl / fl.range); vec3 col = fl.col * (sp * w * w * fl.power * 1.3f / (1 + dl * dl * .10f));
        int k = L.n < 3 ? L.n++ : 2; L.dir[k] = ld; L.col[k] = col;
    }
    void init() { gpu.init(); }
    void rebuild() {
        tm.reset(&gpu); std::fill(gpu.vram.begin(), gpu.vram.end(), 0); chr.build(tm); zom.buildZombie(tm); wm.build(sc, tm);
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
        for (int i = 0; i < SW * SH; i++) { float f = fogAt(z[i]); if (f <= 0) continue;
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
        for (size_t i = 0; i < sc.lights.size(); i++) { const Light& l = sc.lights[i]; float d = len(l.p - c); if (d > l.radius) continue; float w = 1 - (d / l.radius) * (d / l.radius); float att = w * w * 2.6f * l.power / (1 + d * d * .35f);
            vec3 dl = norm(l.p - c); float vis = sc.bvh.occluded(c, dl, d - .05f) ? .2f : 1.0f; Cand cd = { att * vis * (l.col.x + l.col.y + l.col.z), att * vis, (int)i }; best.push_back(cd); }
        std::sort(best.begin(), best.end(), [](const Cand& a, const Cand& b) { return a.score > b.score; });
        for (size_t k = 0; k < best.size() && L.n < 3; k++) { const Light& l = sc.lights[best[k].i]; L.dir[L.n] = norm(l.p - c); L.col[L.n] = l.col * (powf(tmin(best[k].a, 3.0f), .6f) * .9f); L.n++; }
        return L;
    }
    // the first-person view (camera index FP_CAM): a camera made on the spot, with a background baked on the spot
    static const int FP_CAM = -2; psx::Gte fpG; Background fpBg; int fpFloor = 0; vec3 fpPos;
    psx::Gte camGte(int ci) const { if (ci == FP_CAM) return fpG; psx::Gte g; if (ci >= 0 && ci < (int)sc.cams.size()) g.setCamera(sc.cams[ci].pos, sc.cams[ci].tgt, sc.cams[ci].fov); else g.setCamera(V(0, 2, 5), V(0, 1, 0), 50); return g; }

    void frame(int ci, bool realtime, bool withActor, const Key& pose, vec3 pos, float yaw, float breath, const std::vector<Spark>* sparks, float flash, float fade, vec3 muzzle) {
        using namespace psx; gpu.beginFrame(); ot.clear(); Gte g = camGte(ci);
        bool fp = ci == FP_CAM; bool useBg = !realtime && (fp ? fpBg.ok : fresh(ci)); int cf = fp ? fpFloor : ci >= 0 && ci < (int)sc.cams.size() ? sc.cams[ci].floor : -1;
        if (fl.on) computeFlash(cf);
        updateBeam();
        if (useBg) { const Background& bg = fp ? fpBg : bgs[ci];
            if (fogBackground(bg, fp ? fpFogZ : camFogZ(ci), g)) gpu.loadBackground(fog555.data(), fog888.empty() ? 0 : fog888.data()); else gpu.loadBackground(bg.c555.data(), bg.c888.data());
            gpu.bgMask = bg.depth.data(); if (fl.on) flashPass(g); }
        else { gpu.clearDraw(0); gpu.bgMask = 0; LightRig fr = rigAt(V(0, 0, 0)); wm.draw(ot, g, fr, -1, cf, fl.on ? &flashCols : 0); }
        if (withActor) {
            LightRig L = rigAt(pos + V(0, 1.1f, 0));
            if (flash > 0 && L.n > 0) { int k = L.n < 3 ? L.n++ : 2; L.dir[k] = norm(muzzle - (pos + V(0, 1.1f, 0))); L.col[k] = V(1.6f, 1.3f, .8f) * flash; }
            chr.shadow(ot, g, pos, .85f); chr.draw(ot, g, L, pose, pos, yaw, breath);
            if (flash > 0) chr.glowAt(ot, g, muzzle, .45f * flash + .1f, 1);
        }
        for (auto& pl : pools) pool(g, pl);
        // items (pickup boxes) are never baked: drawn live, lit like the figures, with a slow glint so they can be spotted
        { Gte gg = g; gg.setObject(mident(), V(0, 0, 0)); float tt = GetTickCount() / 1000.0f;
          for (size_t bi = 0; bi < sc.boxes.size(); bi++) { const Box& b = sc.boxes[bi]; if (!b.pickup || (cf >= 0 && b.floor != cf) || std::find(taken.begin(), taken.end(), b.name) != taken.end()) continue;
            float c = cosf(b.yaw * PI / 180), s = sinf(b.yaw * PI / 180); vec3 C = V(b.c.x, sc.elev(b.floor) + b.y + b.h * .5f, b.c.z);
            LightRig L = rigAt(C); flashRig(L, C); box(gg, L, C, V(c, 0, s) * (b.w * .5f), V(0, b.h * .5f, 0), V(-s, 0, c) * (b.d * .5f), b.col * 1.4f, -1);
            float ph = fmodf(tt * .7f + bi * .37f, 1.0f); if (ph < .18f) chr.glowAt(ot, gg, C + V(0, b.h * .5f + .02f, 0), .05f * sinf(ph / .18f * PI) + .01f, 1); } }
        if (fl.on) chr.glowAt(ot, g, fl.pos, .16f, 1);
        for (auto& a : extras) { LightRig L = rigAt(a.pos + V(0, 1.1f, 0)); flashRig(L, a.pos + V(0, 1.1f, 0)); if (flash > 0 && L.n > 0 && len(muzzle - a.pos) < 6) { int k = L.n < 3 ? L.n++ : 2; L.dir[k] = norm(muzzle - (a.pos + V(0, 1.1f, 0))); L.col[k] = V(1.6f, 1.3f, .8f) * flash; }
            chr.shadow(ot, g, a.pos, .85f); zom.draw(ot, g, L, a.pose, a.pos, a.yaw, 0); }
        if (sparks) for (auto& s : *sparks) { if (s.kind == 1) blood(g, s.p, .035f + .02f * s.life); else chr.glowAt(ot, g, s.p, .05f + .05f * s.life, 1); }
        ot.draw(gpu); overlays(flash, fade); extras.clear(); pools.clear(); fl.on = false;
    }
    // a surface colour (sRGB albedo) lit the way the backgrounds are baked: the scene's lights with shadows, the ambient,
    // the exposure and the bake's tone curve, plus the flashlight on top the way its additive pass adds it
    vec3 litColor(vec3 p, vec3 n, vec3 alb) const {
        vec3 E = irradiance(sc, p + n * .02f, n, 0, 1, 0x2468u); vec3 c = V(s2l(alb.x), s2l(alb.y), s2l(alb.z)) * E * sc.bake.exposure;
        vec3 o = V(l2s(1 - expf(-c.x * 1.5f)), l2s(1 - expf(-c.y * 1.5f)), l2s(1 - expf(-c.z * 1.5f)));
        if (fl.on) o += alb * flashAt(p, n);
        return V(clampf(o.x, 0, 1), clampf(o.y, 0, 1), clampf(o.z, 0, 1));
    }
    static void setRGB(psx::Vert& v, vec3 c) { v.r = (u8)(c.x * 255 + .5f); v.g = (u8)(c.y * 255 + .5f); v.b = (u8)(c.z * 255 + .5f); }
    // a blood droplet: a small flat dark-red square facing the camera, lit where it is
    void blood(const psx::Gte& g, vec3 w, float size) {
        using namespace psx; float sx, sy, z; if (!g.project(w, sx, sy, z)) return; float r = tmax(.6f, size * g.H / (z / 1000) * .5f); Prim p; p.n = 4;
        vec3 toCam = g.camPos - w; vec3 lc = litColor(w, len(toCam) > 1e-4f ? norm(toCam) : V(0, 1, 0), V(.62f, .04f, .03f));
        float xs[4] = { sx - r, sx + r, sx - r, sx + r }, ys[4] = { sy - r, sy - r, sy + r, sy + r }; lc = mix(lc, fog.col, fogAtW(z, w)); for (int i = 0; i < 4; i++) { p.v[i].x = xs[i]; p.v[i].y = ys[i]; p.v[i].z = z; setRGB(p.v[i], lc); }
        p.flags = 0; p.maskZ = (u16)tclamp((int)z, 0, 65534); ot.add((int)z - 40, p);
    }
    // a blood pool: a ragged dark disc lying on the floor (a fan of quads)
    void pool(psx::Gte& g, const Pool& pl) {
        using namespace psx; g.setObject(mident(), V(0, 0, 0)); const int N = 10; vec3 c = pl.p + V(0, .01f, 0); vec3 rim[N];
        for (int i = 0; i < N; i++) { float a = i * 2 * PI / N; float rr = pl.r * (.75f + .35f * hashf(i, (int)(pl.seed * 100), 3)); rim[i] = c + V(cosf(a) * rr, 0, sinf(a) * rr); }
        // lit per vertex (gouraud), so a flashlight edge or a lamp's falloff runs across the pool like it does across the floor
        const vec3 alb = V(.42f, .02f, .02f), up = V(0, 1, 0); vec3 cc = litColor(c, up, alb), rc[N]; for (int i = 0; i < N; i++) rc[i] = litColor(rim[i], up, alb);
        for (int i = 0; i < N; i += 2) { vec3 q[4] = { c, rim[i], rim[(i + 1) % N], rim[(i + 2) % N] }; vec3 qc[4] = { cc, rc[i], rc[(i + 1) % N], rc[(i + 2) % N] }; Prim p; p.n = 4; float zs = 0; bool ok = true;
            int ord[4] = { 0, 1, 3, 2 }; for (int k = 0; k < 4; k++) { if (!g.rtp(q[ord[k]], p.v[k])) { ok = false; break; } zs += p.v[k].z; setRGB(p.v[k], mix(qc[ord[k]], fog.col, fogAtW(p.v[k].z, q[ord[k]]))); }
            if (!ok) continue; p.flags = PF_3D | PF_GOUR; int z = (int)(zs / 4); p.maskZ = (u16)tclamp(z, 0, 65534); ot.add(z + 150, p); }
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
    vec3 pos = { 0, 0, 0 }; float yaw = 0, t = 0, animT = 0, flash = 0, fireCool = 0, pushT = 0; int anim = A_IDLE, lastAnim = A_IDLE; float blendT = 1; Key lastPose;
    bool torch = true;   // the flashlight (Q)
    bool realtime = false, showVram = false, showMask = false, showZones = false, camRel = false, help = false, holding = false; vec3 holdF, holdR;
    // door transition: phase 1 fade out, 2 door scene, 3 fade in at the destination
    int doorPhase = 0, doorIdx = -1; float doorT = 0; vec3 doorDest; float doorYaw = 0; int doorFloor = 0; bool doorStairs = false, doorHingeRight = false, doorPull = false;
    std::vector<Spark> sparks; std::string note; float noteT = 0; int frames = 0;
    // enemies: spawned from the scene's enemy lines at play start
    struct Zombie { std::string name; int floor = 0; vec3 pos; float yaw = 0; int hp = 5; int st = Z_IDLE; float stT = 0, seed = 0, cool = 0, blendT = 1, poolR = 0; bool aware = false, bit = false; Key from; };
    std::vector<Zombie> zs; int hp = 100; float hurtT = 0, deadT = -1, dmgFlash = 0, aimTurnT = 0, aimYaw = 0; vec3 knock = { 0, 0, 0 }; bool wasAim = false; int shotsHit = 0, bites = 0;

    // ---- first-person shooting: Q close to a zombie. 1 fade out (the view is baked meanwhile on a worker thread),
    // 2 black until the bake is done, 3 fade in, 4 shooting with a screen-space crosshair, 5 fade out after the kill, 6 fade back in
    int fpPhase = 0, fpTarget = -1; float fpT = 0, fpKillT = -1, chX = 160, chY = 120, fpRecoil = 0, fpHitT = 0, fpBakeMs = 0; int lastMx = -1, lastMy = -1; bool fpHead = false;
    std::thread fpThread; std::atomic<bool> fpDone{ false }; Background fpRes; std::vector<float> fpFogRes; psx::Gte fpNextG; bool fpTurning = false; static constexpr float FP_FADE = .35f, FP_RANGE = 5.0f;
    ~Game() { fpStop(); }
    void fpStop() { if (fpThread.joinable()) fpThread.join(); fpPhase = 0; }
    vec3 eye() const { return pos + V(0, 1.55f, 0); }
    // the closest standing zombie on this floor within reach that you can see
    int fpCandidate() const {
        const Scene& sc = E->sc; int best = -1; float bd = FP_RANGE;
        for (size_t i = 0; i < zs.size(); i++) { const Zombie& z = zs[i]; if (z.floor != floor || z.st == Z_DEAD) continue; vec3 d = z.pos - pos; d.y = 0; float dl = len(d); if (dl >= bd) continue;
            vec3 o = eye(), tc = z.pos + V(0, 1.3f, 0) - o; float tl = len(tc); if (tl > .3f && sc.bvh.occluded(o, tc * (1 / tl), tl - .35f)) continue; bd = dl; best = (int)i; }
        return best;
    }
    // Q: anywhere. Near a zombie the view aims at it (and leaves by itself once it is down); otherwise it looks the way you face
    void enterFp(int zi) {
        fpStop(); fpTarget = zi; fpKillT = -1; fpRecoil = fpHitT = 0; anim = lastAnim = A_IDLE; blendT = 1;
        if (zi >= 0) { vec3 d = zs[zi].pos - pos; yaw = atan2f(d.x, -d.z); fpLookAt(zs[zi].pos + V(0, 1.25f, 0)); }
        else { fpPitch = 1; fpLookAt(eye() + fwdOf(yaw) * 4 + V(0, PITCH_DY[1], 0)); }
        chX = psx::SW * .5f; chY = psx::SH * .5f; lastMx = g_in.mx; lastMy = g_in.my;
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
        for (size_t i = 0; i < zs.size(); i++) { const Zombie& z = zs[i]; if (z.floor != floor) continue; float hgt = z.st == Z_DEAD ? .35f : 1.8f, r = z.st == Z_DEAD ? .55f : .3f;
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
        if (L.kind == 2) { const Zombie& z = zs[L.idx]; say(z.st == Z_DEAD ? "It isn't moving any more. I'm not getting any closer." : dist < 2 ? "It's right on top of me - I need my gun!" : "It's coming this way. Slow, but it doesn't stop."); return; }
        if (L.kind == 4) { const Opening& op = sc.openings[L.idx]; say(op.door ? (op.type == DOOR_TRANSITION ? "The " + op.name + ". It isn't locked." : "An open doorway.") : "A window. Only dark sky outside."); return; }
        say(surfaceLine(sc.faces[L.idx]));
    }
    // the ray through the crosshair; returns the zombie it meets before any wall (t = distance, head = above the shoulders)
    int fpPick(float& tHit, bool& head) const {
        const Scene& sc = E->sc; vec3 o = E->fpG.camPos, d = camRay(E->fpG, chX + .5f, chY + .5f); float tw = 100; sc.bvh.hit(o, d, tw); int best = -1; tHit = tw; head = false;
        for (size_t i = 0; i < zs.size(); i++) { const Zombie& z = zs[i]; if (z.floor != floor || z.st == Z_DEAD) continue;
            float ox = o.x - z.pos.x, oz = o.z - z.pos.z, a = d.x * d.x + d.z * d.z, b = 2 * (ox * d.x + oz * d.z), cc = ox * ox + oz * oz - .3f * .3f, disc = b * b - 4 * a * cc; if (a < 1e-8f || disc < 0) continue;
            float s = sqrtf(disc), t0 = (-b - s) / (2 * a), t1 = (-b + s) / (2 * a);
            for (float t : { t0, t1 }) { if (t <= .05f || t >= tHit) continue; float y = o.y + d.y * t - z.pos.y; if (y < .05f || y > 1.8f) continue; tHit = t; best = (int)i; head = y > 1.48f; break; } }
        return best;
    }
    void fpShoot() {
        fireCool = .38f; flash = 1; fpRecoil = 1; for (auto& z : zs) if (z.floor == floor && len(z.pos - pos) < 14) z.aware = true;
        float t; bool head; int zi = fpPick(t, head); vec3 o = E->fpG.camPos, d = camRay(E->fpG, chX + .5f, chY + .5f); if (zi < 0) return;
        Zombie& z = zs[zi]; z.hp -= head ? 2 : 1; z.aware = true; shotsHit++; fpHitT = .25f; fpHead = head; vec3 hp3 = o + d * t;
        for (int i = 0; i < (head ? 26 : 16); i++) { Spark s; s.kind = 1; s.p = hp3; s.v = d * rnd(.4f, 2.4f) + V(rnd(-.8f, .8f), rnd(-.2f, 1.6f), rnd(-.8f, .8f)); s.life = rnd(.3f, .8f); sparks.push_back(s); }
        if (z.hp <= 0) { z.hp = 0; zSet(z, Z_DEAD); say(z.name + (head ? " - headshot" : " is down")); } else { zSet(z, Z_HURT); if (head) say("headshot"); }
    }
    void updateFp(float dt) {
        fpT += dt; if (fireCool > 0) fireCool -= dt; fpRecoil = tmax(0.0f, fpRecoil - dt * 6); fpHitT = tmax(0.0f, fpHitT - dt);
        for (auto& s : sparks) { s.p += s.v * dt; s.v.y -= 9.8f * dt; s.life -= dt; } sparks.erase(std::remove_if(sparks.begin(), sparks.end(), [](const Spark& s) { return s.life <= 0; }), sparks.end());
        if (hurtT > 0) hurtT -= dt;
        if (invT > 0) invT -= dt; gunUp = clampf(gunUp + (aiming ? dt : -dt) * 6, 0, 1);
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
        if (g_in.mx != lastMx || g_in.my != lastMy) { chX = (float)g_in.mx; chY = (float)g_in.my; lastMx = g_in.mx; lastMy = g_in.my; }
        chY = clampf(chY, 2, psx::SH - 3.0f); chX = clampf(chX, 2, psx::SW - 3.0f);
        aiming = g_in.rb || key(VK_SPACE) || key('Z');
        if (hit(VK_TAB)) showNotes = !showNotes;
        if (hit('G')) { torch = !torch; say(torch ? "flashlight on" : "flashlight off"); }
        if (fpPhase == 4) {
            bool fire = aiming && (g_in.lbHit || g_in.lb || key(VK_CONTROL) || hit('F'));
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
        hp = 100; hurtT = 0; deadT = -1; dmgFlash = 0; aimTurnT = 0; wasAim = false; shotsHit = bites = 0; zs.clear(); easeFog(1);
        for (size_t i = 0; i < E->sc.enemies.size(); i++) { const Enemy& e = E->sc.enemies[i]; Zombie z; z.name = e.name; z.floor = e.floor; z.pos = V(e.p.x, E->sc.elev(e.floor), e.p.z); z.yaw = e.yaw; z.hp = e.hp; z.seed = hashf((int)i, 7, 3) * 6.28f; z.stT = z.seed; z.from = zPose(z); zs.push_back(z); } }
    Key zPose(const Zombie& z) const { Key k = zombiePose(z.st, z.stT, z.seed); return z.blendT < 1 ? Anims::blend(z.from, k, z.blendT) : k; }
    void zSet(Zombie& z, int st) { z.from = zPose(z); z.blendT = 0; z.st = st; z.stT = 0; z.bit = false; }
    bool zombieAt(float x, float zz, float r = .55f) const { for (auto& z : zs) if (z.floor == floor && z.st != Z_DEAD && len(V(x - z.pos.x, 0, zz - z.pos.z)) < r) return true; return false; }
    void zStep(Zombie& z, vec3 v) {
        const Scene& sc = E->sc; vec3 np = z.pos + v; auto ok = [&](float x, float q) { return sc.walk(z.floor, x, q) && len(V(x - pos.x, 0, q - pos.z)) >= .55f; };
        if (ok(np.x, np.z)) z.pos = np; else if (ok(np.x, z.pos.z)) z.pos.x = np.x; else if (ok(z.pos.x, np.z)) z.pos.z = np.z;
    }
    void hurtPlayer(const Zombie& z) {
        if (deadT >= 0) return; hp -= 25; bites++; lastPose = currentPose(); blendT = 0; dmgFlash = 1; vec3 away = pos - z.pos; away.y = 0; knock = len(away) > .01f ? norm(away) * 1.4f : V(0, 0, 0);
        vec3 neck = pos + V(0, 1.45f, 0); for (int i = 0; i < 14; i++) { Spark s; s.kind = 1; s.p = neck; s.v = V(rnd(-1, 1), rnd(.5f, 2.2f), rnd(-1, 1)); s.life = rnd(.3f, .7f); sparks.push_back(s); }
        if (hp <= 0) { hp = 0; deadT = 0; hurtT = 0; say("YOU DIED"); } else { hurtT = .7f; say(hp > 66 ? "bitten" : hp > 33 ? "bitten - caution" : "bitten - danger"); }
    }
    void updateZombies(float dt) {
        const Scene& sc = E->sc; bool alive = deadT < 0;
        for (auto& z : zs) {
            z.stT += dt; z.blendT = tmin(1.0f, z.blendT + dt * 5); if (z.cool > 0) z.cool -= dt;
            if (z.floor != floor) continue;
            if (z.st == Z_DEAD) { if (z.stT > .9f) z.poolR = tmin(.8f, z.poolR + dt * .1f); continue; }
            vec3 d = pos - z.pos; d.y = 0; float dist = len(d); float want = atan2f(d.x, -d.z); float off = wrapAngle(want - z.yaw);
            auto turn = [&](float rate) { z.yaw = wrapAngle(z.yaw + clampf(off, -rate * dt, rate * dt)); };
            if (!z.aware && alive && dist < 10) { vec3 eye = z.pos + V(0, 1.5f, 0), tgt = pos + V(0, 1.2f, 0); vec3 dv = tgt - eye; float dl = len(dv);
                if (dist < 4 || (fabsf(off) < 1.9f && !sc.bvh.occluded(eye, dv * (1 / dl), dl - .3f))) z.aware = true; }
            switch (z.st) {
            case Z_IDLE: if (z.aware && alive) zSet(z, Z_WALK); break;
            case Z_HURT: if (z.stT < .2f) zStep(z, fwdOf(z.yaw) * (-.9f * dt)); if (z.stT > .55f) zSet(z, alive ? Z_WALK : Z_IDLE); break;
            case Z_ATTACK: turn(2.5f);
                if (!z.bit && z.stT > .55f) { z.bit = true; if (dist < 1.1f && fabsf(off) < .9f) hurtPlayer(z); }
                if (z.stT > 1.2f) { zSet(z, deadT < 0 ? Z_WALK : Z_IDLE); z.cool = 1.2f; } break;
            case Z_WALK: { if (!alive) { zSet(z, Z_IDLE); break; } turn(1.5f);
                float ph = (z.stT / 1.7f + z.seed) * 2 * PI; float sp = .55f * (.4f + .6f * fabsf(sinf(ph)));   // surges with each lurch
                if (dist > .8f) zStep(z, fwdOf(z.yaw) * (sp * dt));
                if (dist < 1.0f && z.cool <= 0 && fabsf(off) < .6f) zSet(z, Z_ATTACK); break; }
            }
        }
        for (size_t i = 0; i < zs.size(); i++) for (size_t j = i + 1; j < zs.size(); j++) {   // zombies don't stand inside each other
            Zombie& a = zs[i]; Zombie& b = zs[j]; if (a.floor != b.floor || a.st == Z_DEAD || b.st == Z_DEAD) continue; vec3 d = b.pos - a.pos; d.y = 0; float l = len(d); if (l < .6f && l > 1e-4f) { vec3 p = d * ((.6f - l) * .5f / l); zStep(a, p * -1.0f); zStep(b, p); } }
    }
    // a shot: the nearest zombie standing in the line of fire (not behind a wall) takes it
    int shoot() {
        const Scene& sc = E->sc; vec3 f = fwdOf(yaw); vec3 o = pos + V(0, 1.35f, 0); int best = -1; float bt = 1e9f;
        for (size_t i = 0; i < zs.size(); i++) { const Zombie& z = zs[i]; if (z.floor != floor || z.st == Z_DEAD) continue; vec3 c = z.pos - pos; c.y = 0; float al = dot(c, f); if (al < .15f || al > 16) continue;
            if (len(c - f * al) > .42f) continue; vec3 tc = z.pos + V(0, 1.3f, 0) - o; float tl = len(tc); if (sc.bvh.occluded(o, tc * (1 / tl), tl - .35f)) continue; if (al < bt) { bt = al; best = (int)i; } }
        if (best < 0) return -1; Zombie& z = zs[best]; z.hp--; z.aware = true; shotsHit++;
        vec3 hp3 = z.pos + V(0, rnd(1.1f, 1.45f), 0) - f * .15f; for (int i = 0; i < 16; i++) { Spark s; s.kind = 1; s.p = hp3; s.v = f * rnd(.4f, 2.2f) + V(rnd(-.8f, .8f), rnd(-.2f, 1.6f), rnd(-.8f, .8f)); s.life = rnd(.3f, .8f); sparks.push_back(s); }
        if (z.hp <= 0) { zSet(z, Z_DEAD); say(z.name + " is down"); } else zSet(z, Z_HURT); return best;
    }
    // aiming turns toward the nearest zombie in front of you that you can see
    int aimTarget() const {
        const Scene& sc = E->sc; int best = -1; float bd = 1e9f;
        for (size_t i = 0; i < zs.size(); i++) { const Zombie& z = zs[i]; if (z.floor != floor || z.st == Z_DEAD) continue; vec3 d = z.pos - pos; d.y = 0; float dl = len(d); if (dl > 12 || dl < .05f) continue;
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
            else if (doorPhase == 2 && doorT >= 2.2f) { doorPhase = 3; doorT = 0; floor = doorFloor; pos = doorDest; yaw = doorYaw; anim = lastAnim = A_IDLE; animT = 0; blendT = 1; lastPose = E->chr.anims.sample(A_IDLE, 0); cam = pickCamera(-1); sparks.clear(); }
            else if (doorPhase == 3 && doorT >= .3f) { doorPhase = 0; }
            fadeT = doorPhase == 1 ? doorT / .3f : doorPhase == 3 ? 1 - doorT / .3f : 0; return;
        }
        dmgFlash = tmax(0.0f, dmgFlash - dt * 2.5f);
        if (fpPhase && deadT >= 0) { fpStop(); fadeT = 1; anim = lastAnim = A_IDLE; cam = pickCamera(cam); }   // bitten to death in first person: back to the room to fall
        if (fpPhase) { updateFp(dt); return; }
        if (deadT >= 0) {   // dead: fall, the zombies lose interest, Enter (after a moment) starts over at the spawn
            deadT += dt; blendT = tmin(1.0f, blendT + dt * 6); updateZombies(dt);
            for (auto& s : sparks) { s.p += s.v * dt; s.v.y -= 9.8f * dt; s.life -= dt; } sparks.erase(std::remove_if(sparks.begin(), sparks.end(), [](const Spark& s) { return s.life <= 0; }), sparks.end());
            if (deadT > 2.0f && (hit(VK_RETURN) || hit('E') || hit(VK_SPACE))) { const Scene& s2 = E->sc; start(s2.spawnFloor, s2.spawn, s2.spawnYaw); fadeT = 1; }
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
        if (hit('G')) { torch = !torch; say(torch ? "flashlight on" : "flashlight off"); }
        if (hit(VK_TAB)) showNotes = !showNotes;

        bool run = key(VK_SHIFT) || key('X'); bool aim = key(VK_SPACE) || key('Z') || g_in.rb; bool fire = (key(VK_CONTROL) || hit('F') || g_in.lb) && aim;   // right mouse aims too; left click fires (hold to keep firing)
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
        updateZombies(dt); if (deadT >= 0) return;
        // doors: push into a closed one (or press E / Enter facing it) to go through
        pushT = (speed > 0 && blocked) ? pushT + dt : 0; bool act = hit('E') || hit(VK_RETURN);
        if (pushT > .15f || act) for (size_t i = 0; i < sc.openings.size(); i++) {
            const Opening& o = sc.openings[i]; if (!o.door || o.type != DOOR_TRANSITION || o.floor != floor) continue; P2 me = P(pos.x, pos.z); if (segDist(me, o.a, o.b) > .75f) continue;
            P2 c = mul2(add2(o.a, o.b), .5f); P2 to = sub2(c, me); vec3 f = fwdOf(yaw); P2 od = sub2(o.b, o.a); float ol = len2d(od); P2 n = P(-od.z / ol, od.x / ol); float toward = fabsf(dot2(P(f.x, f.z), n)); if (dot2(P(f.x, f.z), to) <= 0 || toward < .5f) continue;
            if (doorTarget((int)i, doorDest, doorYaw, doorFloor)) { doorIdx = (int)i; doorPhase = 1; doorT = 0; pushT = 0; doorStairs = doorFloor != floor;
                // which side we stand on decides how the door's swing looks: s = +1 on the right of A->B, where our right hand points toward B
                float s = dot2(sub2(me, c), n) > 0 ? 1.0f : -1.0f; doorHingeRight = o.hinge ? ((o.hinge == 2) == (s > 0)) : false; doorPull = o.hinge ? ((o.opens == 1 ? 1.0f : -1.0f) == s) : false;
                say(o.name); return; }
        }
        if (want != anim) { lastPose = currentPose(); lastAnim = anim; anim = want; blendT = 0; if (!(want == A_WALK && lastAnim == A_RUN) && !(want == A_RUN && lastAnim == A_WALK)) animT = 0; }
        blendT = tmin(1.0f, blendT + dt * 6); animT += dt;
        if (fire && fireCool <= 0) { fireCool = .45f; flash = 1; vec3 m = muzzle(); for (int i = 0; i < 10; i++) { Spark s; s.p = m; s.v = fwdOf(yaw) * rnd(1.5f, 4) + V(rnd(-1, 1), rnd(-.5f, 1.5f), rnd(-1, 1)); s.life = rnd(.2f, .5f); sparks.push_back(s); } shoot();
            for (auto& z : zs) if (z.floor == floor && len(z.pos - pos) < 14) z.aware = true; }   // gunshots carry
        for (auto& s : sparks) { s.p += s.v * dt; s.v.y -= 9.8f * dt; s.life -= dt; } sparks.erase(std::remove_if(sparks.begin(), sparks.end(), [](const Spark& s) { return s.life <= 0; }), sparks.end());
        if (!camLocked) { int nc = pickCamera(cam); if (nc != cam) { cam = nc; if (transition) fadeT = 1; } }
        if (fadeT > 0) fadeT = tmax(0.0f, fadeT - dt * 4);
    }
    Key currentPose() const {
        Key k; if (deadT >= 0) k = zombiePose(Z_DEAD, deadT, 0);
        else if (hurtT > 0) { k = E->chr.anims.sample(A_IDLE, 0); float r = sinf(clampf((.7f - hurtT) / .7f, 0, 1) * PI); k.rot[B_CHEST].x += .45f * r; k.rot[B_HEAD].x += .5f * r; k.rot[B_HEAD].z += .3f * r;
            k.rot[B_UARM_L].x += .9f * r; k.rot[B_UARM_R].x += .7f * r; k.rot[B_UARM_L].z -= .3f * r; k.rot[B_THIGH_R].x += .25f * r; k.rootY -= .04f * r; }
        else k = E->chr.anims.sample(anim, animT);
        return blendT < 1 ? Anims::blend(lastPose, k, blendT) : k; }
    vec3 muzzle() const { mat3 R[B_COUNT]; vec3 Pp[B_COUNT]; E->chr.skeleton(currentPose(), pos, yaw, R, Pp); return Pp[B_GUN] + mvec(R[B_GUN], V(0, .015f, -.21f)); }

    void renderFp(Canvas& cv) {
        using namespace psx; const Gte& g = E->fpG;
        if (fpPhase == 2) { cv.resize(SW, SH); cv.fill(0, 0, SW, SH, RGBc(0, 0, 0)); return; }   // still baking
        for (auto& z : zs) if (z.floor == floor) { if (z.poolR > .02f) E->pools.push_back({ z.pos - fwdOf(z.yaw) * .45f, z.poolR, z.seed }); E->extras.push_back({ zPose(z), z.pos, z.yaw }); }
        vec3 aimD = camRay(g, chX + .5f, chY + .5f); vec3 r = V(g.camR.m[0][0], g.camR.m[0][1], g.camR.m[0][2]), dn = V(g.camR.m[1][0], g.camR.m[1][1], g.camR.m[1][2]);
        vec3 muz = g.camPos + aimD * .6f + r * .14f + dn * .16f;
        if (torch) { E->fl.on = true; E->fl.pos = g.camPos + r * .12f + dn * .12f; E->fl.dir = aimD; }   // the beam follows the crosshair
        E->frame(Engine::FP_CAM, realtime, false, Key(), pos, yaw, 0, &sparks, flash, 0, muz);   // the fade goes on last, over the gun and crosshair too
        cv.resize(SW, SH); E->gpu.display(cv.px.data());
        // the gun seen from behind in both hands, bottom right, leaning toward the crosshair and kicking up on each shot
        int ky = (int)(-fpRecoil * 12) + (int)(sinf(t * 1.7f) * 1.5f) + (int)((1 - gunUp) * (1 - gunUp) * 70); int gx = (int)(SW * .66f + (chX - SW / 2) * .18f), gy = SH - 50 + ky + (int)((chY - SH / 2) * .12f);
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
            cv.pblend(fx + xx, fy + yy, RGBc(255, 200 + (int)(55 * a), 90 + (int)(140 * a)), (int)(a * a * flash * 255)); } }
        int x = (int)chX, y = (int)chY;
        if (aiming) {   // crosshair: red over a zombie, an X when a shot lands
            float th; bool hd; int over = fpPick(th, hd); u32 cc = over >= 0 ? (hd ? RGBc(255, 60, 40) : RGBc(255, 150, 60)) : RGBc(230, 230, 230); int gap = 3 + (int)(fpRecoil * 4);
            cv.fill(x - gap - 5, y, 5, 1, cc); cv.fill(x + gap + 1, y, 5, 1, cc); cv.fill(x, y - gap - 5, 1, 5, cc); cv.fill(x, y + gap + 1, 1, 5, cc); cv.fill(x, y, 1, 1, cc);
        } else {        // the investigate cursor: a small ring, brighter (with a dot) over something worth a look or an item
            Look L = fpLook(); const Scene& sc = E->sc; bool hot = (L.kind == 1 && (sc.boxes[L.idx].pickup || !sc.boxes[L.idx].look.empty()) && L.t < 6.5f) || L.kind == 2; bool item = L.kind == 1 && sc.boxes[L.idx].pickup;
            u32 cc = item ? RGBc(255, 220, 90) : hot ? RGBc(140, 220, 255) : RGBc(170, 170, 170); int r = hot ? 5 : 4;
            for (int a = 0; a < 24; a++) { float an = a * PI / 12; cv.fill(x + (int)lroundf(cosf(an) * r), y + (int)lroundf(sinf(an) * r), 1, 1, cc); } if (hot) cv.fill(x, y, 1, 1, cc);
            if (hot) { std::string nm = L.kind == 2 ? zs[L.idx].name : sc.boxes[L.idx].name; cv.text(x + 9, y - 6, nm.c_str(), cc); }
        }
        if (fpHitT > 0) { u32 hc = fpHead ? RGBc(255, 60, 40) : RGBc(255, 255, 255); for (int k = 3; k < 7; k++) { cv.fill(x - k, y - k, 1, 1, hc); cv.fill(x + k, y - k, 1, 1, hc); cv.fill(x - k, y + k, 1, 1, hc); cv.fill(x + k, y + k, 1, 1, hc); } }
        if (dmgFlash > 0) cv.blend(0, 0, SW, SH, RGBc(170, 0, 0), (int)(dmgFlash * 110));
        if (!showNotes) drawHealth(cv);
        if (!showNotes && (fpPhase == 3 || (fpPhase == 4 && fpT < 3.0f))) { cv.text(5, 5, "click: look  right: gun", RGBc(200, 200, 200)); cv.text(5, 5 + TXT_LH, "A/D turn  W/S up/down", RGBc(200, 200, 200)); cv.text(5, 5 + 2 * TXT_LH, "Tab notes  Q back", RGBc(200, 200, 200)); }
        drawOverlays(cv);
        if (fadeT > 0) cv.blend(0, 0, SW, SH, RGBc(0, 0, 0), (int)(clampf(fadeT, 0, 1) * 255));
    }
    // the whole play frame, HUD and text included, goes through the same "TV" at the end
    void render(Canvas& cv) { renderFrame(cv); if (psx::S.video && cv.w == psx::SW && cv.h == psx::SH) videoPass(cv); }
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
        if ((fpPhase >= 2 && fpPhase <= 5) || (fpPhase == 1 && fpTurning)) { renderFp(cv); return; }
        for (auto& z : zs) if (z.floor == floor) { if (z.poolR > .02f) E->pools.push_back({ z.pos - fwdOf(z.yaw) * .45f, z.poolR, z.seed }); E->extras.push_back({ zPose(z), z.pos, z.yaw }); }
        if (torch && (deadT < 0 || deadT < .6f)) { vec3 f = fwdOf(yaw); vec3 r = V(-f.z, 0, f.x); E->fl.on = true; E->fl.pos = pos + V(0, 1.3f, 0) + f * .3f + r * .1f;
            float tilt = anim == A_AIM ? .08f : .2f; E->fl.dir = norm(f * cosf(tilt) + V(0, -sinf(tilt), 0)); }
        float deathFade = deadT >= 0 ? clampf((deadT - 1.2f) / 1.5f, 0, .4f) : 0;
        Key k = currentPose(); E->frame(cam, realtime, true, k, pos, yaw, deadT >= 0 ? 0 : sinf(t * 2.1f), &sparks, flash, tmax(fadeT, deathFade), muzzle());
        if (showVram) { cv.resize(VW, VH); for (int y = 0; y < VH; y++) for (int x = 0; x < VW; x++) cv.px[y * VW + x] = from555(E->gpu.vram[y * VW + x]); cv.text(6, 6, "VRAM 1024x512: framebuffers left, character page x640, room textures x704, CLUTs bottom rows", RGBc(255, 255, 120)); return; }
        cv.resize(SW, SH); E->gpu.display(cv.px.data());
        Gte g = E->camGte(cam);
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
            L("arrows move, shift run", false); L("space / right mouse aim, click / ctrl fire", false); L("door: walk in / E   Q first person", false); L("G flashlight  Tab notes  Esc editor", torch);
        } else { snprintf(b, sizeof b, "%s  %s  H: help", E->sc.floors[tclamp(floor, 0, (int)E->sc.floors.size() - 1)].name.c_str(), E->sc.cams.empty() ? "-" : E->sc.cams[cam].name.c_str()); cv.text(5, 5, b, RGBc(220, 220, 220)); }
        if (dmgFlash > 0) cv.blend(0, 0, SW, SH, RGBc(170, 0, 0), (int)(dmgFlash * 110));
        if (!help) drawHealth(cv);
        if (deadT > 1.5f) { const char* a = "YOU DIED"; cv.text(SW / 2 - Canvas::textW(a) / 2, SH / 2 - 14, a, RGBc(200, 30, 24)); if (deadT > 2.0f) { const char* b2 = "Enter: try again   Esc: editor"; cv.text(SW / 2 - Canvas::textW(b2) / 2, SH / 2 + 4, b2, RGBc(190, 190, 190)); } }
        drawOverlays(cv);
    }
    // condition (STABLE / INJURED / CRITICAL) with a sweeping ECG trace under it: faster and more ragged the worse it gets, flat when dead
    static float ecgWave(float p) {   // one heartbeat, p in [0,1): P wave, QRS spike, T wave
        auto gs = [](float x, float c, float w) { float d = (x - c) / w; return expf(-d * d); };
        return .16f * gs(p, .1f, .04f) - .18f * gs(p, .2f, .018f) + 1.0f * gs(p, .24f, .022f) - .35f * gs(p, .285f, .02f) + .3f * gs(p, .48f, .055f);
    }
    void drawHealth(Canvas& cv) {
        using namespace psx;
        int lvl = hp > 66 ? 0 : hp > 33 ? 1 : 2; bool dead = hp <= 0;
        const char* cond = dead ? "" : lvl == 0 ? "STABLE" : lvl == 1 ? "INJURED" : "CRITICAL";
        int cr = lvl == 0 ? 80 : lvl == 1 ? 255 : 250, cg = lvl == 0 ? 235 : lvl == 1 ? 140 : 50, cb = lvl == 0 ? 110 : lvl == 1 ? 30 : 40; if (dead) { cr = 200; cg = 40; cb = 30; }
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
        int py = -1;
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
