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

struct Spark { vec3 p, v; float life; };

struct Engine {
    Scene sc; psx::Gpu gpu; psx::TexMgr tm; WorldMesh wm; Character chr; psx::OT ot; std::vector<Background> bgs; int doorTex = 0, frameTex = 0;
    void init() { gpu.init(); }
    void rebuild() {
        tm.reset(&gpu); std::fill(gpu.vram.begin(), gpu.vram.end(), 0); chr.build(tm); wm.build(sc, tm);
        Face d; d.mat = M_DOOR; d.col = V(.46f, .30f, .19f); doorTex = wm.texFor(tm, d, 0); Face p; p.mat = M_PLASTER; p.col = V(.55f, .52f, .46f); frameTex = wm.texFor(tm, p, 0);
    }
    void loadBgs() { bgs.assign(sc.cams.size(), Background()); for (size_t i = 0; i < sc.cams.size(); i++) loadBackground(bgs[i], bgPath(sc, sc.cams[i])); }
    bool fresh(int i) const { return i >= 0 && i < (int)bgs.size() && i < (int)sc.cams.size() && bgs[i].ok && bgs[i].hash == sc.camHash(sc.cams[i]); }

    psx::LightRig rigAt(vec3 c) const {
        psx::LightRig L; L.amb = sc.ambient * 2.6f + V(.10f, .10f, .10f); L.fogCol = sc.fogCol; L.fogNear = sc.fogNear * 1000; L.fogFar = sc.fogFar * 1000;
        struct Cand { float score, a; int i; }; std::vector<Cand> best;
        for (size_t i = 0; i < sc.lights.size(); i++) { const Light& l = sc.lights[i]; float d = len(l.p - c); if (d > l.radius) continue; float w = 1 - (d / l.radius) * (d / l.radius); float att = w * w * 2.6f * l.power / (1 + d * d * .35f);
            vec3 dl = norm(l.p - c); float vis = sc.bvh.occluded(c, dl, d - .05f) ? .2f : 1.0f; Cand cd = { att * vis * (l.col.x + l.col.y + l.col.z), att * vis, (int)i }; best.push_back(cd); }
        std::sort(best.begin(), best.end(), [](const Cand& a, const Cand& b) { return a.score > b.score; });
        for (size_t k = 0; k < best.size() && L.n < 3; k++) { const Light& l = sc.lights[best[k].i]; L.dir[L.n] = norm(l.p - c); L.col[L.n] = l.col * (powf(tmin(best[k].a, 3.0f), .6f) * .9f); L.n++; }
        return L;
    }
    psx::Gte camGte(int ci) const { psx::Gte g; if (ci >= 0 && ci < (int)sc.cams.size()) g.setCamera(sc.cams[ci].pos, sc.cams[ci].tgt, sc.cams[ci].fov); else g.setCamera(V(0, 2, 5), V(0, 1, 0), 50); return g; }

    void frame(int ci, bool realtime, bool withActor, const Key& pose, vec3 pos, float yaw, float breath, const std::vector<Spark>* sparks, float flash, float fade, vec3 muzzle) {
        using namespace psx; gpu.beginFrame(); ot.clear(); Gte g = camGte(ci);
        bool useBg = !realtime && fresh(ci);
        if (useBg) { gpu.loadBackground(bgs[ci].c555.data(), bgs[ci].c888.data()); gpu.bgMask = bgs[ci].depth.data(); }
        else { gpu.clearDraw(0); gpu.bgMask = 0; LightRig fl = rigAt(V(0, 0, 0)); wm.draw(ot, g, fl, -1, ci >= 0 && ci < (int)sc.cams.size() ? sc.cams[ci].floor : -1); }
        if (withActor) {
            LightRig L = rigAt(pos + V(0, 1.1f, 0));
            if (flash > 0 && L.n > 0) { int k = L.n < 3 ? L.n++ : 2; L.dir[k] = norm(muzzle - (pos + V(0, 1.1f, 0))); L.col[k] = V(1.6f, 1.3f, .8f) * flash; }
            chr.shadow(ot, g, pos, .85f); chr.draw(ot, g, L, pose, pos, yaw, breath);
            if (flash > 0) chr.glowAt(ot, g, muzzle, .45f * flash + .1f, 1);
        }
        if (sparks) for (auto& s : *sparks) chr.glowAt(ot, g, s.p, .05f + .05f * s.life, 1);
        ot.draw(gpu); overlays(flash, fade);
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
    bool realtime = false, showVram = false, showMask = false, showZones = false, camRel = false, help = false, holding = false; vec3 holdF, holdR;
    // door transition: phase 1 fade out, 2 door scene, 3 fade in at the destination
    int doorPhase = 0, doorIdx = -1; float doorT = 0; vec3 doorDest; float doorYaw = 0; int doorFloor = 0; bool doorStairs = false, doorHingeRight = false, doorPull = false;
    std::vector<Spark> sparks; std::string note; float noteT = 0; int frames = 0;

    void start(int f, P2 p, float y) { floor = f; pos = V(p.x, E->sc.elev(f), p.z); yaw = y; t = animT = 0; anim = lastAnim = A_IDLE; blendT = 1; sparks.clear(); flash = 0; doorPhase = 0; cam = pickCamera(-1); fadeT = 0; lastPose = E->chr.anims.sample(A_IDLE, 0); }
    void say(const std::string& s) { note = s; noteT = 2.0f; }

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
        if (doorPhase) {
            doorT += dt;
            if (doorPhase == 1 && doorT >= .3f) { doorPhase = 2; doorT = 0; }
            else if (doorPhase == 2 && doorT >= 2.2f) { doorPhase = 3; doorT = 0; floor = doorFloor; pos = doorDest; yaw = doorYaw; anim = lastAnim = A_IDLE; animT = 0; blendT = 1; lastPose = E->chr.anims.sample(A_IDLE, 0); cam = pickCamera(-1); sparks.clear(); }
            else if (doorPhase == 3 && doorT >= .3f) { doorPhase = 0; }
            fadeT = doorPhase == 1 ? doorT / .3f : doorPhase == 3 ? 1 - doorT / .3f : 0; return;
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

        bool run = key(VK_SHIFT) || key('X'); bool aim = key(VK_SPACE) || key('Z'); bool fire = (key(VK_CONTROL) || hit('F')) && aim;
        float fwdIn = (key(VK_UP) || key('W') ? 1.0f : 0) - (key(VK_DOWN) || key('S') ? 1.0f : 0), turnIn = (key(VK_RIGHT) || key('D') ? 1.0f : 0) - (key(VK_LEFT) || key('A') ? 1.0f : 0);
        float speed = 0; int want = A_IDLE;
        if (camRel && !aim) {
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
        if (speed != 0) { vec3 np = pos + fwdOf(yaw) * (speed * dt); if (sc.walk(floor, np.x, np.z)) pos = np; else { blocked = true; if (sc.walk(floor, np.x, pos.z)) pos.x = np.x; else if (sc.walk(floor, pos.x, np.z)) pos.z = np.z; } }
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
        if (fire && fireCool <= 0) { fireCool = .45f; flash = 1; vec3 m = muzzle(); for (int i = 0; i < 10; i++) { Spark s; s.p = m; s.v = fwdOf(yaw) * rnd(1.5f, 4) + V(rnd(-1, 1), rnd(-.5f, 1.5f), rnd(-1, 1)); s.life = rnd(.2f, .5f); sparks.push_back(s); } }
        for (auto& s : sparks) { s.p += s.v * dt; s.v.y -= 9.8f * dt; s.life -= dt; } sparks.erase(std::remove_if(sparks.begin(), sparks.end(), [](const Spark& s) { return s.life <= 0; }), sparks.end());
        if (!camLocked) { int nc = pickCamera(cam); if (nc != cam) { cam = nc; if (transition) fadeT = 1; } }
        if (fadeT > 0) fadeT = tmax(0.0f, fadeT - dt * 4);
    }
    Key currentPose() const { Key k = E->chr.anims.sample(anim, animT); return blendT < 1 ? Anims::blend(lastPose, k, blendT) : k; }
    vec3 muzzle() const { mat3 R[B_COUNT]; vec3 Pp[B_COUNT]; E->chr.skeleton(currentPose(), pos, yaw, R, Pp); return Pp[B_GUN] + mvec(R[B_GUN], V(0, .015f, -.21f)); }

    void render(Canvas& cv) {
        using namespace psx;
        if (doorPhase == 2) { E->doorScene(doorT / 2.2f, doorStairs, doorHingeRight, doorPull); cv.resize(SW, SH); E->gpu.display(cv.px.data()); return; }
        Key k = currentPose(); E->frame(cam, realtime, true, k, pos, yaw, sinf(t * 2.1f), &sparks, flash, fadeT, muzzle());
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
            cv.blend(0, 0, SW, 229, RGBc(0, 0, 0), 150); int y = 4; auto L = [&](const char* s, bool on) { cv.text(6, y, s, on ? RGBc(150, 255, 150) : RGBc(200, 200, 200)); y += TXT_LH; };
            snprintf(b, sizeof b, "CAM %s%s  %s", E->sc.cams.empty() ? "-" : E->sc.cams[cam].name.c_str(), camLocked ? " (locked)" : "", realtime ? "REAL-TIME ROOM" : (E->fresh(cam) ? "BAKED BG" : "NOT BAKED - real-time")); cv.text(6, y, b, RGBc(255, 230, 120)); y += TXT_LH;
            L("1 affine UVs", S.affine); L("2 GTE snapping", S.snap); L("3 dither", S.dither); L("4 15-bit colour", S.rgb555); L("5 OT sort (off: z-buf)", S.otSort);
            snprintf(b, sizeof b, "6 depth mask: %s", S.maskMode == 0 ? "off" : S.maskMode == 1 ? "polygon" : "pixel"); L(b, S.maskMode != 0);
            L("7 gouraud", S.gouraud); L("8 fog", S.fog); L("9 textures", S.textures); L("0 coarse verts", S.coarseVerts); L("P poly limits  N step anim", S.limits);
            L("R real-time room  V vram  M mask  K zones", realtime);
            snprintf(b, sizeof b, "%s  T %s  [ ] cams  H hide", camRel ? "C cam-relative" : "C tank controls", transition ? "fade" : "cut"); L(b, false);
            L("arrows move, shift run, space aim, ctrl fire", false); L("walk into a door (or E) to go through", false); L("Esc: back to the editor", false);
        } else { snprintf(b, sizeof b, "%s  %s  H: help", E->sc.floors[tclamp(floor, 0, (int)E->sc.floors.size() - 1)].name.c_str(), E->sc.cams.empty() ? "-" : E->sc.cams[cam].name.c_str()); cv.text(5, 5, b, RGBc(220, 220, 220)); }
        if (noteT > 0) { int w = Canvas::textW(note.c_str()); cv.blend(SW / 2 - w / 2 - 4, SH - 22, w + 8, 16, 0, 160); cv.text(SW / 2 - w / 2, SH - 18, note.c_str(), RGBc(255, 255, 255)); }
    }
};
