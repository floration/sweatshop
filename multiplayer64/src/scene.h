// scene.h - turns game state into a FrameDesc: posing bodies, tracers, glow, culling.
#pragma once
#include "ui.h"
#include "pose.h"

static Inst makeInst(const Xf& m, vec3 tint, float heat, float barrel, float eyes, float texel, float sway) { Inst i = { { m.x.x, m.y.x, m.z.x, m.t.x, m.x.y, m.y.y, m.z.y, m.t.y, m.x.z, m.y.z, m.z.z, m.t.z }, { tint.x, tint.y, tint.z, heat }, { barrel, eyes, texel, sway } }; return i; }
#include <algorithm>
static float g_ropeGap = .05f;   // metres between the rope's beads (settings)
static const vec3 HAND = { 1.25f, 1.25f, 1.25f }, GEAR = { 1.15f, 1.15f, 1.15f };   // your own hands, and what's in them, are lit a little brighter than other people's
// Where something is from the eye, as the picture sees it: the ski run tilted back down the hill, the potark cube's nearest copy.
static int g_shotsOf = -1;   // panoptik: the one player whose shots are drawn (you, or whoever you're watching)
static int g_hideWho = -1;  // the body the camera is inside (spectating through someone's eyes); -1: your own
static float g_cubeL = 0; static bool g_billTrees = false; static float g_fogStart = 0;
static vec3 g_copyOff = { 0, 0, 0 };   // potark: which copy of the cube is being drawn
static bool g_desert = false;          // freight: the desert sliding past the train
static bool g_lot = false;             // poplot: the parking lot's lamps, balloons and knives
static bool g_jungle = false;          // canopy: the dark trees over the void
static int g_handWho = 0;             // whose hands the first-person view shows
static vec3 playerCol_(int i);
static float g_hot = 0;             // punchbowl's sudden death: how hot the gloves glow, 0..1
static Inst gloveInst(const Xf& m, int who) { return makeInst(m, mix(playerCol_(who) * .8f + V(.12f, .12f, .12f), playerCol_(who) * .7f + V(.95f, .42f, .10f), g_hot), .3f, 0, g_hot > .02f ? -5.0f - g_hot : 0.0f, 30, 0); }   // clay in its player's colour, until sudden death heats it up
static Inst discInst(const Xf& m, int who) { return makeInst(m, playerCol_(who) * .85f + V(.16f, .16f, .16f), 0, 0, 0, 60, 0); }   // moons: a frisbee, clay in its thrower's colour
// punchbowl: the glove at rest, from the eye's axes (x right, y up, z back). g: 0 hovering by the shoulder, 1 up in front, blocking. Matches Game::fistHome
// third: seen from outside, a block brings it right up in front of the face (in your own view it stays lower, or you couldn't see past it)
static Xf gloveXf(const Xf& C, float g, float t, bool third = false) { vec3 o = mix(V(.34f, -.30f, -.85f), third ? V(0, -.09f, -.42f) : V(0, -.42f, -.75f), g); o.y += sinf(t * 2.4f) * .014f; Xf G = C; G.t = mul(C, o); float a = g * 1.3f; G.y = rotAxis(C.y, C.x, a); G.z = rotAxis(C.z, C.x, a); return G; }
static bool g_moon = false;           // moons: tiny worlds, men standing on them at every angle
static bool g_bodyXfOn = false; static Xf g_bodyXf;   // moons: a body posed upright at the origin, then stood on its moon by this
static float g_far = 78;               // how far men and props are drawn (the fog decides)
static bool g_hell = false; static vec3 g_hellC = { 256, 0, 256 }; static float g_hellR = 30;   // spires: hell, its middle and the ring of towers' radius
// the players' colours, in slot order: red, teal, green, magenta, yellow, blue, orange, purple
static vec3 playerCol(int i) { static const vec3 C[8] = { {1,0,0}, {0,1,.8f}, {0,1,0}, {1,0,1}, {1,1,0}, {0,.15f,1}, {1,.5f,0}, {.55f,0,1} }; if (g_ctfOn && i >= 0 && i < 8) return g_teamOf[i] ? C[0] : C[2]; return i >= 0 ? C[i & 7] : V(1, .15f, .1f); }
static vec3 playerCol_(int i) { return playerCol(i); }
static int eyeSlot(int who) { return g_ctfOn && who >= 0 && who < 8 ? (g_teamOf[who] ? 0 : 2) : who; }   // ctf: the shader's eye colour, red or green by team
static vec3 vrel(vec3 p, vec3 cam) {
    if (g_cubeL > 0) { vec3 d = p - cam; float L = g_cubeL; d.x -= L * floorf(d.x / L + .5f); d.y -= L * floorf(d.y / L + .5f); d.z -= L * floorf(d.z / L + .5f); return d + g_copyOff; }
    vec3 d = delta(p, cam); d.y -= g_tilt * d.z; return d;
}
static inline vec3 tiltv(vec3 d) { d.y -= g_tilt * d.z; return d; }


struct Scene {
    float fogCpu(const ViewDesc& v, float d, float k) { return v.thermal ? expf(-powf(d / (FOG_THERMAL * WORLD / 512), 6)) : expf(-powf(tmax(0.0f, d - g_fogStart) / (g_fogD * k), 1.7f)); }
    static void tri(std::vector<FxV>& o, vec3 a, vec3 b, vec3 c, vec3 ca, vec3 cb, vec3 cc, float aa, float ab, float ac) { FxV q[3] = { {a,0,0,2,ca.x,ca.y,ca.z,aa},{b,0,0,2,cb.x,cb.y,cb.z,ab},{c,0,0,2,cc.x,cc.y,cc.z,ac} }; for (int i = 0; i < 3; i++) o.push_back(q[i]); }
    static void line(std::vector<FxV>& o, vec3 a, vec3 b, float wa, float wb, vec3 ca, vec3 cb, float aa, float ab) {   // premultiplied, so dark things show
        vec3 s = norm(cross(b - a, (a + b) * .5f)); FxV q[4] = { {a - s * wa,-1,0,1,ca.x * aa,ca.y * aa,ca.z * aa,aa},{a + s * wa,1,0,1,ca.x * aa,ca.y * aa,ca.z * aa,aa},{b + s * wb,1,0,1,cb.x * ab,cb.y * ab,cb.z * ab,ab},{b - s * wb,-1,0,1,cb.x * ab,cb.y * ab,cb.z * ab,ab} }; int ix[6] = { 0,1,2,0,2,3 }; for (int i = 0; i < 6; i++) o.push_back(q[ix[i]]); }
    static void quad(std::vector<FxV>& o, vec3 a, vec3 b, vec3 c, vec3 d, float shape, vec3 col, float al) { FxV q[4] = { {a,-1,-1,shape,col.x,col.y,col.z,al},{b,1,-1,shape,col.x,col.y,col.z,al},{c,1,1,shape,col.x,col.y,col.z,al},{d,-1,1,shape,col.x,col.y,col.z,al} }; int ix[6] = { 0,1,2,0,2,3 }; for (int i = 0; i < 6; i++) o.push_back(q[ix[i]]); }
    static void disc(std::vector<FxV>& o, const ViewDesc& v, vec3 rel, float r, float shape, vec3 col, float al) { vec3 x = v.r * r, y = v.u * r; quad(o, rel - x - y, rel + x - y, rel + x + y, rel - x + y, shape, col, al); }
    static void streak(std::vector<FxV>& o, vec3 a, vec3 b, float wa, float wb, vec3 ca, vec3 cb) { vec3 d = b - a, m = (a + b) * .5f, s = norm(cross(d, m)); FxV q[4] = { {a - s * wa,-1,0,1,ca.x,ca.y,ca.z,0},{a + s * wa,1,0,1,ca.x,ca.y,ca.z,0},{b + s * wb,1,0,1,cb.x,cb.y,cb.z,0},{b - s * wb,-1,0,1,cb.x,cb.y,cb.z,0} }; int ix[6] = { 0,1,2,0,2,3 }; for (int i = 0; i < 6; i++) o.push_back(q[ix[i]]); }
    bool visible(const ViewDesc& v, vec3 rel, float rad) { float z = dot(rel, v.f); if (z < -rad) return false; float x = fabsf(dot(rel, v.r)), y = fabsf(dot(rel, v.u)); return x - rad * sqrtf(1 + v.tx * v.tx) < z * v.tx + .01f && y - rad * sqrtf(1 + v.ty * v.ty) < z * v.ty + .01f; }

    // eye trails: where each man's eyes were over the last moment, so a quick turn or a dash smears two short red lines
    enum { TRAIL_N = 12 }; struct EyeTrail { vec3 p[2][TRAIL_N]; float t[TRAIL_N], face[TRAIL_N]; int n; } trail[MAXP] = {};
    void eyeTrail(FrameDesc& f, int who, vec3 eL, vec3 eR, vec3 fwd) {
        const ViewDesc& v = f.view[0]; EyeTrail& T = trail[who]; float now = f.time, TL = .16f;
        if (T.n && (now - T.t[0] > .25f || now < T.t[0] || len(delta(eL, T.p[0][0])) > 3)) T.n = 0;   // stale or teleported: start over
        if (!T.n || now - T.t[0] > 1 / 90.0f) { for (int k = tmin(T.n, (int)TRAIL_N - 1); k > 0; k--) { T.p[0][k] = T.p[0][k - 1]; T.p[1][k] = T.p[1][k - 1]; T.t[k] = T.t[k - 1]; T.face[k] = T.face[k - 1]; } T.n = tmin(T.n + 1, (int)TRAIL_N); }
        T.p[0][0] = eL; T.p[1][0] = eR; T.t[0] = now; vec3 e0 = vrel(eL, v.cam); T.face[0] = clampf((-dot(fwd, e0) / tmax(len(e0), .01f) - .05f) * 1.6f, 0, 1);
        for (int s = 0; s < 2; s++) for (int k = 0; k + 1 < T.n; k++) {
            float a0 = (now - T.t[k]) / TL, a1 = (now - T.t[k + 1]) / TL; if (a1 >= 1) break; vec3 r0 = vrel(T.p[s][k], v.cam), r1 = vrel(T.p[s][k + 1], v.cam); float d0 = len(r0), d1 = len(r1); if (d0 < .3f) continue;
            float f0 = (1 - a0) * T.face[k] * fogCpu(v, d0, FOG_EYES), f1 = (1 - a1) * T.face[k + 1] * fogCpu(v, d1, FOG_EYES); if (f0 + f1 < .01f) continue;
            float w0 = tmax(.018f, d0 * v.ty / (H_ * .5f) * .7f) * (1 - a0 * .6f), w1 = tmax(.018f, d1 * v.ty / (H_ * .5f) * .7f) * (1 - a1 * .6f);
            vec3 ec = playerCol(who) * 1.3f; streak(f.fx[0], r0, r1, w0, w1, ec * f0, ec * f1); }
    }
    // a ragdoll: the soldier's parts laid along the sticks of the simulated skeleton
    void ragBody(FrameDesc& f, int vi, const Rag& r, float sink, float heat, float pheat, float eyes, int col = -1) {
        if (eyes > 0 && col >= 0) eyes = 1.0f + col;
        const ViewDesc& v = f.view[vi]; vec3 s = V(0, -sink, 0), P[RAG_N]; for (int i = 0; i < RAG_N; i++) P[i] = r.p[i] + s; vec3 rel = vrel(P[0], v.cam); float far_ = vi ? 250.0f : g_far; if (len(rel) > far_ || !visible(v, rel, 2.2f)) return;
        vec3 up = norm(P[1] - P[0]), sx = P[12] - P[9], x = sx - up * dot(sx, up); x = len(x) > 1e-4f ? norm(x) : norm(cross(up, V(0, 0, 1))); vec3 z = cross(x, up), fwd = -z;
        Pose o; o.n = 0; Xf T = { x, up, z, P[0] + up * .06f }, Pl = { x, up, z, P[0] }; o.add(M_PELVIS, Pl); o.add(M_TORSO, T); coatTail(o, -1, Pl, .10f); coatTail(o, 1, Pl, .04f);
        vec3 hy = norm(P[2] - P[1]), hx = x - hy * dot(x, hy); hx = len(hx) > 1e-4f ? norm(hx) : x; Xf H = { hx, hy, cross(hx, hy), P[1] }; o.add(M_HEAD, H);
        hangLeg(o, -1, P[3], P[4], P[5], fwd, .45f); hangLeg(o, 1, P[6], P[7], P[8], fwd, .30f); hangArm(o, -1, P[9], P[10], P[11], fwd); hangArm(o, 1, P[12], P[13], P[14], fwd);
        for (int i = 0; i < o.n; i++) f.inst[vi][o.mesh[i]].push_back(makeInst(o.part[i], V(1, 1, 1), heat, pheat * heat, eyes, 21.0f, 0));
    }
    void gib(FrameDesc& f, int vi, const Gib& q, vec3 mid) {   // one torn-off piece round its middle. A forearm still has its hand on, a shin its boot
        float L = q.mesh == M_UARM ? .28f : q.mesh == M_LARM ? .34f : q.mesh == M_THIGH ? .43f : q.mesh == M_SHIN ? .46f : 0; Xf m = q.m; m.t = mid + m.y * (L * .5f);
        auto put = [&](int mesh, const Xf& x) { f.inst[vi][mesh].push_back(makeInst(x, V(1, 1, 1), tmax(0.0f, 1 - q.age / 25), 0, 0, 21, 0)); };
        put(q.mesh, m); if (q.mesh == M_LARM) { m.t = m.t - m.y * FOREARM; put(M_PALM, m); } else if (q.mesh == M_SHIN) { m.t = m.t - m.y * .44f; pitchXf(m, -.4f); put(M_BOOT, m); }
    }
    void body(FrameDesc& f, int vi, const World& w, const Player& p, float fall, float heat, float eyes, int who = -1, int col = -2) {
        /* eyes: 1 the lenses glow, .5 they're only coloured glass (blackout, the ctf sniper), 0 dead: grey glass. The shader gets 1 + the colour slot, a sixteenth of that, or 0 */
        if (col == -2) col = who; float eyesV = eyes > 0 && col >= 0 ? (1.0f + col) * (eyes < 1 ? 1 / 16.0f : 1.0f) : eyes; vec3 ec = g_ctfOn ? (col == 2 ? V(0, 1, 0) : V(1, 0, 0)) : playerCol(col);   /* ctf: col is already a colour slot */
        const ViewDesc& v = f.view[vi]; vec3 rel = vrel(p.pos, v.cam); float d = len(rel), far_ = vi ? 250.0f : g_far; if (!g_bodyXfOn && (d > far_ || !visible(v, rel + V(0, .9f, 0), 2.2f))) return; Pose o; poseSoldier(w, p, fall, o);
        if (g_bodyXfOn) { const Xf& B = g_bodyXf; for (int i = 0; i < o.n; i++) o.part[i] = mul(B, o.part[i]); o.eyeL = mul(B, o.eyeL); o.eyeR = mul(B, o.eyeR); o.eyeFwd = rot(B, o.eyeFwd); o.muzzle = mul(B, o.muzzle); for (int k = 0; k < 2; k++) o.foot[k] = mul(B, o.foot[k]); }
        if (g_tilt > 0 && fall <= 0 && p.alive && p.skiing) {   // skis: a 3D ski under each boot, lying along the snow (the true, tilted slope), in the player's colour
            vec3 n = V(0, 1, 0); if (p.grounded) { vec3 n0 = w.surfNormal(p.pos + V(0, .2f, 0)); float ny = tmax(n0.y, .05f); n = norm(V(n0.x / ny, 1, n0.z / ny + g_tilt)); }
            vec3 hd = V(sinf(p.skiYaw), 0, -cosf(p.skiYaw)), fwd = norm(hd - n * dot(hd, n)); Xf m; m.y = n; m.z = -fwd; m.x = cross(fwd, n); vec3 tint = playerCol(col) * .75f + V(.25f, .25f, .25f);
            for (int k = 0; k < 2; k++) { m.t = o.foot[k] - V(0, .02f, 0); f.inst[vi][M_SKI].push_back(makeInst(m, tint, heat * .2f, 0, 0, 40, 0)); }
        }
        if (!vi && who >= 0 && eyes >= 1) eyeTrail(f, who, o.eyeL, o.eyeR, o.eyeFwd);
        for (int i = 0; i < o.n; i++) if (o.mesh[i] == M_DISC) f.inst[vi][M_DISC].push_back(discInst(o.part[i], col)); else { bool gun = isGear(o.mesh[i]);f.inst[vi][o.mesh[i]].push_back(makeInst(o.part[i], V(1, 1, 1), gun ? 0 : heat, p.heat * (fall > 0 ? heat : 1), eyesV, gun ? 40.0f : 21.0f, 0)); }
        if (!vi && eyes >= 1) for (int k = 0; k < 2; k++) {   // lamps bleed into the fog, so they show just before the man does
            vec3 e = vrel(k ? o.eyeR : o.eyeL, v.cam); float L = len(e), face = clampf((-dot(o.eyeFwd, e) / tmax(L, .01f) - .05f) * 1.6f, 0, 1); if (face <= 0) continue; float px = L * v.ty / (H_ * .5f), a = fogCpu(v, L, FOG_EYES) * face; e = e * (1 - .12f / tmax(L, .2f));
            float cr = a * smooth(.5f, 5, L); disc(f.fx[0], v, e, tmax(.026f, px * .85f), 0, ec * cr, cr); /* covers rather than adds, or orange turns yellow and purple turns pink */ disc(f.fx[0], v, e, .055f + L * .0050f, 0, ec * (.55f * a * .42f), 0);
        }
    }
    // the title screen: all eight on their backs in a ring, heads in, making snow angels, each at their own pace
    void snowAngels(FrameDesc& f, const World& w, vec3 C, float t) {
        const ViewDesc& v = f.view[0]; const vec3 up = V(0, 1, 0); static const float SPD[8] = { .9f, 1.45f, .62f, 1.9f, 1.12f, .5f, 1.6f, .78f };
        auto gy = [&](vec3 p, float h) { p.y = w.height(p.x, p.z) + h; return p; };
        for (int i = 0; i < 8; i++) {
            float a = 2 * PI * i / 8 + .2f; vec3 rad = V(cosf(a), 0, sinf(a)), d = rad * -1.0f;   // d: feet to head, toward the middle
            float s = .5f - .5f * cosf(t * SPD[i] + i * 1.7f); vec3 pc = gy(C + rad * 2.4f, .13f), ec = playerCol(i);
            Xf T; T.y = d; T.z = V(0, -1, 0); T.x = cross(T.y, T.z); T.t = pc + d * .06f; Xf PW = T; PW.t = pc;
            Pose o; o.n = 0; o.add(M_PELVIS, PW); o.add(M_TORSO, T); coatTail(o, -1, PW, .25f); coatTail(o, 1, PW, .25f);
            Xf H = T; H.t = mul(T, V(0, .54f, 0)); float roll = .3f * sinf(t * SPD[i] * .41f + i * 2.3f); H.x = rotAxis(H.x, H.y, roll); H.z = rotAxis(H.z, H.y, roll); o.add(M_HEAD, H);
            vec3 eye[2] = { mul(H, V(-.042f, .118f, -.178f)), mul(H, V(.042f, .118f, -.178f)) };
            for (int k = 0; k < 2; k++) {
                float sd = k ? 1.0f : -1.0f; vec3 lat = T.x * sd;
                vec3 hip = mul(PW, V(sd * .095f, -.04f, 0)); float ph = lerpf(.06f, .44f, s); vec3 ft = gy(hip + (rad * cosf(ph) + lat * sinf(ph)) * .86f, .08f);   // legs open and shut
                vec3 kn = bend(hip, ft, .43f, .44f, up); hangLeg(o, sd, hip, kn, ft, up, .25f);
                vec3 sh = mul(T, V(sd * .215f, .42f, 0)); float th = lerpf(.25f, 2.8f, s); vec3 hd = gy(sh + (rad * cosf(th) + lat * sinf(th)) * .50f, .09f);   // arms sweep from the hips to over the head
                vec3 el = bend(sh, hd, .28f, FOREARM, up); hangArm(o, sd, sh, el, hd, up);
                // the angel pressed into the snow: the fans the arms and legs have swept
                vec3 sc = V(.30f, .34f, .46f) * .2f; for (int q = 0; q < 6; q++) { float a0 = lerpf(.25f, 2.8f, q / 6.0f), a1 = lerpf(.25f, 2.8f, (q + 1) / 6.0f); vec3 b = gy(sh, .015f);
                    tri(f.fx[0], vrel(b, v.cam), vrel(gy(sh + (rad * cosf(a0) + lat * sinf(a0)) * .62f, .015f), v.cam), vrel(gy(sh + (rad * cosf(a1) + lat * sinf(a1)) * .62f, .015f), v.cam), sc, sc, sc, .2f, .2f, .2f); }
                { vec3 b = gy(hip, .015f); for (int q = 0; q < 3; q++) { float a0 = lerpf(.06f, .44f, q / 3.0f), a1 = lerpf(.06f, .44f, (q + 1) / 3.0f);
                    tri(f.fx[0], vrel(b, v.cam), vrel(gy(hip + (rad * cosf(a0) + lat * sinf(a0)) * .95f, .015f), v.cam), vrel(gy(hip + (rad * cosf(a1) + lat * sinf(a1)) * .95f, .015f), v.cam), sc, sc, sc, .2f, .2f, .2f); } }
            }
            for (int n = 0; n < o.n; n++) f.inst[0][o.mesh[n]].push_back(makeInst(o.part[n], V(1, 1, 1), 1, 0, 1.0f + i, 21.0f, 0));
            for (int k = 0; k < 2; k++) {   // the eye lamps, looking at the sky
                vec3 e = vrel(eye[k], v.cam); float L = len(e); if (L < .2f) continue; float px = L * v.ty / (H_ * .5f), al = fogCpu(v, L, FOG_EYES); e = e * (1 - .12f / L);
                float cr = al * smooth(.5f, 5, L); disc(f.fx[0], v, e, tmax(.026f, px * .85f), 0, ec * cr, cr); disc(f.fx[0], v, e, .055f + L * .005f, 0, ec * (.55f * al * .42f), 0); }
        }
    }
    int H_;
    // skiibal: white trails. Each skier leaves two lines in the snow (fainter in the air) that fade over a few seconds
    enum { SKI_N = 110 }; struct SkiTrail { vec3 p[2][SKI_N]; float t[SKI_N]; bool air[SKI_N], cut[SKI_N]; int n; float last; } ski[MAXP] = {};
    void skiTrails(FrameDesc& f, Game& g) {
        const ViewDesc& v = f.view[0]; float now = f.time, LIFE = 3.6f;
        for (int i = 0; i < MAXP; i++) {
            SkiTrail& T = ski[i]; const Player& p = g.pl[i]; if (T.n && (now < T.t[0] || now - T.t[0] > LIFE + 1)) T.n = 0;
            if (p.used && p.alive && p.skiing && now - T.last >= 1 / 30.0f) {
                vec3 hd = V(sinf(p.skiYaw), 0, -cosf(p.skiYaw)), sd = V(-hd.z, 0, hd.x); auto flat = [&](vec3 d) { return V(d.x, d.y + g_tilt * d.z, d.z); };
                vec3 a = p.pos + flat(sd * -.13f + hd * .55f) + V(0, .04f, 0), b = p.pos + flat(sd * .13f + hd * .55f) + V(0, .04f, 0);   // from the tails of the skis
                bool cut = !T.n || len(delta(a, T.p[0][0])) > 4;
                for (int k = tmin(T.n, (int)SKI_N - 1); k > 0; k--) { T.p[0][k] = T.p[0][k - 1]; T.p[1][k] = T.p[1][k - 1]; T.t[k] = T.t[k - 1]; T.air[k] = T.air[k - 1]; T.cut[k] = T.cut[k - 1]; }
                T.p[0][0] = a; T.p[1][0] = b; T.t[0] = now; T.air[0] = !p.grounded; T.cut[0] = cut; T.n = tmin(T.n + 1, (int)SKI_N); T.last = now;
            }
            for (int s = 0; s < 2; s++) for (int k = 0; k + 1 < T.n; k++) {
                if (T.cut[k]) continue; float a0 = (now - T.t[k]) / LIFE, a1 = (now - T.t[k + 1]) / LIFE; if (a1 >= 1) break;
                vec3 r0 = vrel(T.p[s][k], v.cam), r1 = vrel(T.p[s][k + 1], v.cam); float d0 = len(r0), d1 = len(r1); if (d0 > g_far || d0 < .4f || !visible(v, r0, 1)) continue;
                float k0 = (1 - a0) * (T.air[k] ? .3f : 1.0f) * fogCpu(v, d0, 1.6f), k1 = (1 - a1) * (T.air[k + 1] ? .3f : 1.0f) * fogCpu(v, d1, 1.6f);
                float w0 = tmax(.035f, d0 * v.ty / (H_ * .5f) * .6f), w1 = tmax(.035f, d1 * v.ty / (H_ * .5f) * .6f); vec3 c = V(1.15f, 1.17f, 1.2f);
                line(f.fx[0], r0, r1, w0, w1, c, c, k0, k1); }
        }
    }

    // CTF: a flag on a pole, the cloth in strips that ripple, and a faint beam up into the sky so you can find it in the murk
    void ctfFlag(FrameDesc& f, const ViewDesc& v, vec3 rel, int team, float tN, float beacon) {
        float d = len(rel); if (d < .2f) return; vec3 col = team ? V(1, .12f, .08f) : V(.15f, 1, .2f); float e = fogCpu(v, d, 1.6f), px = d * v.ty / (H_ * .5f); vec3 top = rel + V(0, 3.0f, 0);
        if (beacon > 0) { float eb = fogCpu(v, d, 7.0f) * beacon; streak(f.fx[0], top, top + V(0, 70, 0), tmax(.12f, px * 2.5f), tmax(.4f, px * 3), col * (.5f * eb), V(0, 0, 0)); disc(f.fx[0], v, top, .8f + d * .01f, 0, col * (.35f * eb), 0); }
        if (e < .01f) return; vec3 pc = V(.14f, .12f, .1f); line(f.fx[0], rel, top, tmax(.035f, px * .6f), tmax(.035f, px * .6f), pc, pc, e, e);
        vec3 wd = norm(V(cosf(tN * .23f) + 1.4f, 0, sinf(tN * .31f))), sd = norm(cross(wd, V(0, 1, 0))); const int N = 6;
        for (int s = 0; s < N; s++) { float u0 = s / (float)N, u1 = (s + 1) / (float)N, w0 = sinf(tN * 5 - u0 * 7) * .18f * u0, w1 = sinf(tN * 5 - u1 * 7) * .18f * u1;
            vec3 a0 = top + wd * (u0 * 1.5f) + sd * w0, a1 = top + wd * (u1 * 1.5f) + sd * w1, b0 = a0 - V(0, .95f - u0 * .1f, 0), b1 = a1 - V(0, .95f - u1 * .1f, 0); float sh = .75f + .25f * (s & 1);
            quad(f.fx[0], b0, b1, a1, a0, 4, col * (e * sh), e); }
        disc(f.fx[0], v, top + wd * .7f - V(0, .45f, 0), 1.2f + d * .004f, 0, col * (.25f * e), 0);
    }
    void ctfWorld(FrameDesc& f, int vi, Game& g, float far_) {
        const ViewDesc& v = f.view[vi]; vec3 cam = v.cam; float tN = f.time;
        if (!vi) {
            const Player& vw = g.pl[g_hideWho >= 0 ? g_hideWho : g.me]; float c = WORLD * .5f, hy = g.world.height(c, c);
            for (int ox = -1; ox <= 1; ox++) for (int oz = -1; oz <= 1; oz++) { int par = Game::parOf(vw.tx + ox, vw.tz + oz); vec3 rel = V(c + ox * WORLD - cam.x, hy - cam.y, c + oz * WORLD - cam.z);
                float L = len(rel); if (L > 400) continue; disc(f.fx[0], v, rel + V(0, .05f, 0), 3.2f, 0, (par ? V(.5f, .05f, .03f) : V(.05f, .5f, .08f)) * (.35f * fogCpu(v, L, 1.4f)), 0);   // the ring you stand in to take it, or to bring theirs home
                if (g.flagSt[par] == 0) ctfFlag(f, v, rel, par, tN + ox * 3 + oz * 7, 1); }
            for (int t = 0; t < 2; t++) {
                if (g.flagSt[t] == 2) ctfFlag(f, v, vrel(g.flagAt[t], cam), t, tN, 1);
                else if (g.flagSt[t] == 1 && g.flagBy[t] >= 0 && g.flagBy[t] < MAXP) { const Player& cr = g.pl[g.flagBy[t]]; if (g.flagBy[t] == (g_hideWho >= 0 ? g_hideWho : g.me)) continue; ctfFlag(f, v, vrel(cr.pos - dirFrom(cr.yaw, 0) * .3f, cam) + V(0, -.6f, 0), t, tN, .6f); }
            }
            for (size_t i = 0; i < g.rails.size(); i++) { const Rail& rl = g.rails[i]; vec3 a = vrel(rl.a, cam); float t = rl.age / .9f, fade_ = (1 - t) * (1 - t); vec3 pc = playerCol(rl.owner);   // the tank's rail: a white line with a glow in its team's colour
                int segs = tmax(1, (int)(rl.len / 6)); for (int s = 0; s < segs; s++) { vec3 p0 = a + rl.d * (rl.len * s / segs), p1 = a + rl.d * (rl.len * (s + 1) / segs); float d0 = len(p0), d1 = len(p1); if (d0 < .3f && d1 < .3f) continue;
                    float e0 = fogCpu(v, d0, 2.5f) * fade_, e1 = fogCpu(v, d1, 2.5f) * fade_, w0 = tmax(.03f, d0 * v.ty / (H_ * .5f) * .9f) + t * .25f, w1 = tmax(.03f, d1 * v.ty / (H_ * .5f) * .9f) + t * .25f;
                    streak(f.fx[0], p0, p1, w0, w1, V(1.6f, 1.7f, 1.9f) * e0, V(1.6f, 1.7f, 1.9f) * e1); streak(f.fx[0], p0, p1, w0 * 5 + .2f, w1 * 5 + .2f, pc * (e0 * .4f), pc * (e1 * .4f)); } }
        }
        for (size_t i = 0; i < g.knives.size(); i++) { const Knife& q = g.knives[i]; vec3 r = vrel(q.p, cam); float d = len(r); if (d > far_ || !visible(v, r, .5f)) continue;
            vec3 dir = len(q.v) > .01f ? norm(q.v) : V(0, 0, -1); Xf m = xfLook(V(0, 0, 0), yawOf(dir), pitchOf(dir) + (q.live ? -q.age * 26 : 0)); m.t = q.p + m.z * (q.live ? .2f : .4f); scaleXf(m, 1.35f); f.inst[vi][M_KNIFE].push_back(makeInst(m, V(1, 1, 1), 0, 0, 0, 40, 0));
            if (!vi && q.live && d > .8f) { float px = d * v.ty / (H_ * .5f), e = fogCpu(v, d, 1.5f); streak(f.fx[0], r, r - dir * 1.4f, tmax(.01f, px * .7f), tmax(.004f, px * .2f), V(.35f, .36f, .4f) * e, V(0, 0, 0)); } }
    }
    // PUNCHBOWL: everyone's floating glove, and the acid: a green glow up the shore, bubbles swelling and bursting, haze and motes coming off it
    void fistWorld(FrameDesc& f, int vi, Game& g, float far_, bool hideMe) {
        const ViewDesc& v = f.view[vi]; vec3 cam = v.cam, C = V(Game::FIST_C, 0, Game::FIST_C); float tN = f.time, R = g.isleR; int eyes = hideMe ? (g_hideWho >= 0 ? g_hideWho : g.me) : -1;
        for (int i = 0; i < MAXP; i++) { const Player& p = g.pl[i]; if (!p.used || !p.alive || (i == eyes && p.fistS == 0)) continue;   // your own is drawn with your hands until it leaves
            Xf m = gloveXf(xfLook(g.eye(p), p.yaw, p.pitch), p.guardF, tN + i, true);
            if (p.fistS) { vec3 d = p.fistS == 1 ? p.fistD : norm(delta(p.fistP, g.eye(p))); m = xfLook(p.fistP, yawOf(d), pitchOf(d)); if (p.fistS == 1) m.z = m.z * 1.15f; }
            vec3 r = vrel(m.t, cam); float dd = len(r); if (dd > far_ || !visible(v, r, .6f)) continue; f.inst[vi][M_GLOVE].push_back(gloveInst(m, i));
            if (!vi && g_hot > 0) {   // sudden death: a halo round it and light thrown on whatever's near, pulsing
                float pu = g_hot * (.75f + .25f * sinf(tN * 11 + i * 2)), e = fogCpu(v, dd, 2.2f), nr = smooth(.5f, 3, dd); vec3 hc = playerCol(i) * 1.2f;
                disc(f.fx[0], v, r, .85f, 0, hc * (e * pu * .55f * nr), 0); disc(f.fx[0], v, r, 1.9f, 0, hc * (e * pu * .20f * nr), 0);
                if (dd < 40 && f.lights[0].size() < 3) { Light l = { r, 9, hc * (1.6f * pu) }; f.lights[0].push_back(l); } }
            if (!vi && p.fistS == 1 && dd > .8f) { float px = dd * v.ty / (H_ * .5f), e = fogCpu(v, dd, 1.6f), L = tmin(3.0f, p.fistGo); vec3 pc = playerCol(i) * (1 + 1.5f * g_hot); streak(f.fx[0], r + m.z * .2f, r + m.z * (.2f + L * (1 + g_hot)), tmax(.13f + .1f * g_hot, px), .01f, pc * (e * .55f), V(0, 0, 0)); } }
        if (vi) return;
        for (int k = 0; k < 6 && f.lights[0].size() < 8; k++) { float a = k * PI / 3 + .4f; vec3 r = vrel(C + V(cosf(a) * (R + 2.5f), .5f, sinf(a) * (R + 2.5f)), cam); Light l = { r, R * .75f, V(.22f, .80f, .10f) * (.8f + .2f * sinf(tN * 1.3f + k * 2)) }; f.lights[0].push_back(l); }
        for (int k = 0; k < 190; k++) {   // bubbles
            u32 h2 = hash2(k, 5, 71); float per = 1.6f + (h2 & 255) / 255.0f * 2.6f, ph = tN / per + ((h2 >> 16) & 1023) / 1023.0f; int cyc = (int)floorf(ph); float q = ph - cyc; u32 h = hash2(k, cyc, 23);   // a new spot every time
            float a = (h & 0xffff) / 65535.0f * 2 * PI, rr = R + (h >> 16) / 65535.0f * 30, sz = .06f + ((h2 >> 8) & 255) / 255.0f * .24f; vec3 b = C + V(cosf(a) * rr, 0, sinf(a) * rr); if (g.world.height(b.x, b.z) > -.15f) continue;
            vec3 r = vrel(b, cam); float d = len(r); if (d > far_ || d < .5f || !visible(v, r, 1)) continue; float e = fogCpu(v, d, 1.2f);
            if (q < .85f) { float s = sz * sqrtf(q / .85f); disc(f.fx[0], v, r + V(0, s * .35f, 0), tmax(s, d * v.ty / (H_ * .5f)), 3, V(.38f, .92f, .14f) * e, e); }
            else { float t = (q - .85f) / .15f; for (int j = 0; j < 5; j++) { float ja = j * 2 * PI / 5 + k; disc(f.fx[0], v, r + V(cosf(ja) * sz * (1 + t * 2), (t - t * t) * 1.6f * sz + .05f, sinf(ja) * sz * (1 + t * 2)), tmax(.03f, d * v.ty / (H_ * .5f) * .8f), 0, V(.5f, 1.2f, .2f) * (e * (1 - t)), 0); } } }
        for (int k = 0; k < 46; k++) {   // haze lying on it
            u32 h = hash2(k, 3, 19); float a = (h & 0xffff) / 65535.0f * 2 * PI + tN * .012f, rr = R + 2 + sqrtf((h >> 16) / 65535.0f) * 30; vec3 r = vrel(C + V(cosf(a) * rr, .7f + .3f * sinf(tN * .5f + k), sinf(a) * rr), cam); float d = len(r); if (d < 3 || d > far_ || !visible(v, r, 4)) continue;
            disc(f.fx[0], v, r, 3.4f, 0, V(.055f, .16f, .03f) * (fogCpu(v, d, 1.2f) * smooth(3, 8, d)), 0); }
        const float P = 36, Hh = 14;
        for (int k = 0; k < 170; k++) {   // motes drifting up
            u32 h = hash2(k, 7, 99), h2 = hash2(k, 13, 5); float bx = (h & 0xffff) / 65535.0f * P, bz = (h >> 16) / 65535.0f * P, ph = (h2 & 0xffff) / 65535.0f, x = cam.x + fmodf(fmodf(bx - cam.x, P) + P, P) - P * .5f, z = cam.z + fmodf(fmodf(bz - cam.z, P) + P, P) - P * .5f, y = fmodf(ph * Hh + tN * (.35f + ph * .5f), Hh);
            x += sinf(tN * .8f + k) * .5f; z += cosf(tN * .7f + k * 1.7f) * .5f; vec3 r = V(x, y, z) - cam; float d = len(r); if (d < .5f) continue; float px = d * v.ty / (H_ * .5f); disc(f.fx[0], v, r, tmax(.022f, px * .9f), 0, V(.35f, 1.0f, .18f) * (fogCpu(v, d, 1.3f) * (1 - y / Hh) * (.5f + .4f * sinf(tN * 3 + k * 2.1f))), 0); }
    }
    // PANOPTIK: the cages (nothing but their twelve neon edges), the shots, their telegraphs and aim lines. The room is white, so everything
    // that glows is painted in its own solid colour with a soft stain of it around, not added to the light: adding to white shows nothing
    static vec3 neonCol(int i) { static const vec3 C[8] = { { 1, .04f, .10f }, { 0, .78f, .70f }, { .05f, .80f, .12f }, { 1, .05f, .80f }, { 1, .72f, 0 }, { .05f, .25f, 1 }, { 1, .42f, 0 }, { .50f, .06f, 1 } }; return C[i & 7]; }
    void neon(FrameDesc& f, const ViewDesc& v, vec3 a, vec3 b, vec3 col, float al, float w, float halo) {
        const int N = 8; vec3 hot = mix(col, V(1, 1, 1), .72f * tmin(1.0f, halo * 2)); for (int s = 0; s < N; s++) {
            vec3 p = mix(a, b, s / (float)N), q = mix(a, b, (s + 1) / (float)N); float dp = len(p), dq = len(q); if (dp > g_far * 1.2f || (dot(p, v.f) < 0 && dot(q, v.f) < 0)) continue;
            float ep = fogCpu(v, dp, 1.5f) * al, eq = fogCpu(v, dq, 1.5f) * al, pp = dp * v.ty / (H_ * .5f), pq = dq * v.ty / (H_ * .5f);
            if (halo > 0) { line(f.fx[0], p, q, tmax(w * 9, pp * 4), tmax(w * 9, pq * 4), col, col, ep * halo * .45f, eq * halo * .45f); line(f.fx[0], p, q, tmax(w * 3.2f, pp * 2), tmax(w * 3.2f, pq * 2), col, col, ep * halo, eq * halo); }
            line(f.fx[0], p, q, tmax(w, pp * 1.1f), tmax(w, pq * 1.1f), col, col, ep, eq); line(f.fx[0], p, q, tmax(w * .45f, pp * .4f), tmax(w * .45f, pq * .4f), hot, hot, ep, eq); }
    }
    // blackout: the lights that matter this frame, everyone who can stand in their way, and the four lamps on the ceiling
    void darkWorld(FrameDesc& f, Game& g) {
        const ViewDesc& v = f.view[0]; Game::DLight L[8]; int n = g.darkLights(L, 8); f.lights[0].clear(); for (int i = 0; i < n; i++) { Light l = { vrel(L[i].p, v.cam), L[i].r, L[i].c }; f.lights[0].push_back(l); }
        for (int i = 0, k = 0; i < MAXP && k < 8; i++) if (g.pl[i].used && g.pl[i].alive) { vec3 r = vrel(g.pl[i].pos, v.cam); f.men[k][0] = r.x; f.men[k][1] = r.y; f.men[k][2] = r.z; f.men[k++][3] = eyeHeight(g.pl[i].stanceF) + .20f; }
        float hs = g.darkHouse(); int pn; float pk = g.darkPulse(pn);
        for (int k = 0; k < 4; k++) { vec3 p = g.darkLamp(k); Xf m = xfLook(p + V(0, .14f, 0), 0, 0); m.x = m.x * .75f; m.y = m.y * .16f; m.z = m.z * .16f; f.inst[0][M_BLOCK].push_back(makeInst(m, V(.55f, .57f, .55f), 0, 0, 0, 30, 0));
            bool red = pn >= 0 && (pn & 3) == k; float on = red ? pk : hs; if (on < .02f) continue; vec3 c = red ? V(1.8f, .25f, .15f) : V(.95f, 1.05f, .98f), r = vrel(p, v.cam); float d = len(r); if (d < .3f) continue;
            for (int q = -3; q <= 3; q++) disc(f.fx[0], v, r + V(q * .2f, .06f, 0), .16f, 0, c * (on * .8f), 0); disc(f.fx[0], v, r, 1.1f, 0, c * (on * .22f), 0); }
    }
    // canopy: the trunks and branches, and everything growing on them. All the greenery is a hash of the tree or branch it's on, so nothing is stored
    void jungleWorld(FrameDesc& f, int vi, Game& g, float far_) {
        const ViewDesc& v = f.view[vi]; vec3 cam = v.cam; float tN = f.time, vy = g.voidY(), top = T(T_J_DROP); auto u01 = [](u32 h, int s) { return ((h >> s) & 255) / 255.0f; }; Light nl[3]; float nd[3] = { 1e9f, 1e9f, 1e9f };
        auto put = [&](int mesh, vec3 at, float yaw, vec3 sc, vec3 tint, float rad, vec3 mid, float barrel, float eyes, float sway) { vec3 r = vrel(at, cam) + mid; if (len(r) > far_ + rad || !visible(v, r, rad)) return false; Xf m = xfLook(at, yaw, 0); m.x = m.x * sc.x; m.y = m.y * sc.y; m.z = m.z * sc.z; f.inst[vi][mesh].push_back(makeInst(m, tint, 0, barrel, eyes, 9, sway)); return true; };
        for (size_t k = 0; k < g.trees.size(); k++) {
            const Game::Tree& t = g.trees[k]; vec3 r = vrel(t.c, cam); if (r.x * r.x + r.z * r.z > (far_ + 8) * (far_ + 8)) continue; u32 h0 = hash2((int)k, 3, 61); float s = t.r / 1.5f, br = .85f + .3f * u01(h0, 0);
            for (float y = floorf(vy / 12) * 12; y < top + 26; y += 12) put(M_TRUNK, V(t.c.x, y, t.c.z), t.yaw, V(s, 1, s), V(br, br, br * (.92f + .16f * u01(h0, 8))), 7.5f, V(0, 6, 0), 0, 0, -4);
            for (int q = 0; q < 9; q++) { u32 h = hash2((int)k, q, 62); float a = q * 2.4f + t.yaw, o = t.r + u01(h, 0) * 3; put(M_LEAVES, V(t.c.x + cosf(a) * o, top + 7 + u01(h, 8) * 14, t.c.z + sinf(a) * o), a, V(1, 1, 1) * (3.4f + 2.6f * u01(h, 16)), V(.8f, .8f, .8f), 10, V(0, 0, 0), 0, 0, 0); }   // the crown
            for (int q = 0; q < 4; q++) { u32 h = hash2((int)k, q, 63); float a = u01(h, 0) * 2 * PI, y = 5 + (q + u01(h, 8)) * (top - 14) / 4, sc = 1.0f + u01(h, 16) * .9f; if (y < vy) continue; vec3 o = V(cosf(a), 0, sinf(a)), at = V(t.c.x, y, t.c.z) + o * (t.r * .97f); if (!put(M_FUNGUS, at, atan2f(-o.x, o.z), V(sc, sc, sc), V(1, 1, 1), 1.5f, V(0, 0, 0), 0, 9.75f + .12f * sinf(tN * .7f + k + q), 0) || vi) continue;
                vec3 rl = vrel(at + o * .7f, cam); float d = len(rl), e = fogCpu(v, d, 1.4f); disc(f.fx[0], v, rl, 1.5f * sc, 0, V(.03f, .10f, .075f) * e, 0); Light l = { rl, 6.5f, V(.10f, .36f, .27f) }; int w = 0; for (int j = 1; j < 3; j++) if (nd[j] > nd[w]) w = j; if (d < nd[w]) { nd[w] = d; nl[w] = l; } } }
        if (!vi) for (int j = 0; j < 3; j++) if (nd[j] < 45 && f.lights[0].size() < 4) f.lights[0].push_back(nl[j]);
        for (size_t k = 0; k < g.limbs.size(); k++) {
            const Game::Limb& l = g.limbs[k]; vec3 d = Game::limbDir(l), sd = V(d.z, 0, -d.x), r = vrel(l.a, cam); if (dot(r, r) > (far_ + 16) * (far_ + 16)) continue; u32 h0 = hash2((int)k, 5, 64); float s = l.r / .7f, br = .85f + .3f * u01(h0, 0);
            put(M_LIMB, l.a, l.yaw, V(s, s, l.len / 10), V(br, br, br), l.len * .5f + 2.5f, d * (l.len * .5f), 1, 0, -4);
            for (int q = 0; q < 6; q++) { u32 h = hash2((int)k, q, 65); float z = l.len * (.35f + .75f * u01(h, 0)), side = (q & 1 ? 1.0f : -1.0f) * (l.r * .7f + u01(h, 8) * 1.1f), sc = .55f + .60f * u01(h, 16), g2 = .7f + .7f * u01(h, 24); put(M_LEAVES, l.a + d * z + sd * side + V(0, -.15f - l.r * .5f, 0), u01(h, 4) * 6.28f, V(sc, sc, sc), V(g2, g2, g2), 2.3f * sc, V(0, 0, 0), 0, 0, 1); }   // sprays of leaves off the sides, below the walking surface
            for (int q = 0; q < 3; q++) { u32 h = hash2((int)k, q, 66); if (u01(h, 24) < .3f) continue; float z = l.len * (.2f + .75f * u01(h, 0)), L = .35f + .95f * u01(h, 8); put(M_VINE, l.a + d * z + sd * ((u01(h, 16) - .5f) * l.r) - V(0, l.r * .7f, 0), u01(h, 4) * 6.28f, V(1, L, 1), V(1, 1, 1), 4 * L + 1, V(0, -4 * L, 0), 0, 0, .25f); } }
        if (vi) return; const float PI2 = 2 * PI;
        auto wrapTo = [](float b, float c, float P) { return c + fmodf(fmodf(b - c, P) + P, P) - P * .5f; };
        for (int k = 0; k < 90; k++) {   // fireflies, few and far between, blinking
            u32 h = hash2(k, 7, 99), h2 = hash2(k, 13, 5); vec3 q = V(wrapTo((h & 0xffff) / 65535.0f * 64, cam.x, 64), wrapTo((h >> 16) / 65535.0f * 40 + tN * .12f, cam.y, 40), wrapTo((h2 & 0xffff) / 65535.0f * 64, cam.z, 64)); q = q + V(sinf(tN * .5f + k), sinf(tN * .8f + k * 2), cosf(tN * .4f + k * 1.7f)) * .9f; vec3 r = q - cam; float d = len(r); if (d < 1.5f || q.y < vy + 3 || !visible(v, r, .3f)) continue;
            float bl = tmax(0.0f, sinf(tN * (.6f + u01(h2, 16)) + k * 1.3f)); bl *= bl; float e = fogCpu(v, d, 1.4f) * bl, px = d * v.ty / (H_ * .5f); disc(f.fx[0], v, r, tmax(.022f, px * .8f), 0, V(.75f, 1.0f, .35f) * e, 0); disc(f.fx[0], v, r, .20f + d * .006f, 0, V(.10f, .14f, .04f) * e, 0); }
        for (int k = 0; k < 46; k++) {   // dark mist coming up off the void in slow curls
            u32 h = hash2(k, 3, 19), h2 = hash2(k, 9, 23); float ph = fmodf(tN * (.05f + .05f * u01(h2, 16)) + u01(h2, 0), 1.0f), a = ph * PI2 * .5f + k; vec3 q = V(wrapTo((h & 0xffff) / 65535.0f * 80, cam.x, 80) + cosf(a) * 2, vy - 1 + ph * 11, wrapTo((h >> 16) / 65535.0f * 80, cam.z, 80) + sinf(a) * 2), r = q - cam; float d = len(r); if (d < 6 || !visible(v, r, 5)) continue;
            float al = sinf(ph * PI) * .42f * fogCpu(v, d, 1.0f) * smooth(6, 12, d); disc(f.fx[0], v, r, 2.5f + 3 * ph, 0, V(.010f, .015f, .014f) * al, al); }
    }
    static vec3 litBy(const FrameDesc& f, vec3 r) { vec3 s = V(.0f, .0f, .0f); for (size_t i = 0; i < f.lights[0].size(); i++) { float a = tmax(0.0f, 1 - len(f.lights[0][i].rel - r) / f.lights[0][i].radius); s = s + f.lights[0][i].col * (a * a * 1.6f); } s = s + V(1, 1, 1) * (f.storm * .16f); return V(tmin(s.x, 1.5f), tmin(s.y, 1.5f), tmin(s.z, 1.5f)); }   // blackout: smoke, dust and blood only show in somebody's light
    void cageWorld(FrameDesc& f, Game& g) {
        const ViewDesc& v = f.view[0]; vec3 cam = v.cam; float tN = f.time, h = g.cageS * .5f, H = g.cageH, sd = smooth(0, 1.2f, g.suddenT());
        auto ground = [&](vec3 at, float r, vec3 col, float al) { vec3 q = vrel(at, cam); float d = len(q); if (d > g_far || !visible(v, q, r)) return; al *= fogCpu(v, d, 1.2f); q.y = -cam.y + .012f; quad(f.fx[0], q + V(-r, 0, -r), q + V(r, 0, -r), q + V(r, 0, r), q + V(-r, 0, r), 0, col * al, al); };
        for (int i = 0; i < MAXP; i++) if (g.pl[i].used && g.pl[i].alive) { float up = g.pl[i].pos.y; ground(g.pl[i].pos, .55f + up * .15f, V(.10f, .12f, .15f), .55f / (1 + up)); }   // soft shadows: the only thing tying anybody to a white floor
        for (int k = 0; k < g.cageN; k++) {
            int who = -1; for (int i = 0; i < MAXP; i++) if (g.pl[i].used && g.pl[i].inRound && g.cageOf[i] == k) who = i;
            bool on = who >= 0 && g.pl[who].alive; float dead = on || who < 0 ? 0.0f : clampf(g.pl[who].deadT / .7f, 0, 1), flick = dead > 0 && dead < 1 && fmodf(g.pl[who].deadT, .12f) < .06f ? .25f : 1.0f;   // a lost cage stutters and goes out
            vec3 col = who < 0 ? V(.62f, .66f, .70f) : mix(neonCol(who), V(.62f, .66f, .70f), dead); float al = (on ? 1.0f : lerpf(1, .55f, who < 0 ? 1.0f : dead)) * flick, halo = on ? .20f + .10f * sd * (.5f + .5f * sinf(tN * 10)) : 0.0f, w = .022f;
            vec3 c[8]; for (int q = 0; q < 8; q++) c[q] = vrel(g.cageOut(k, V((q & 1) ? h : -h, (q & 2) ? H : .03f, (q & 4) ? h : -h)), cam);
            for (int q = 0; q < 8; q++) for (int b = 1; b < 8; b <<= 1) if (!(q & b)) neon(f, v, c[q], c[q | b], col, al, w, halo);
            if (on) { vec3 m = vrel(g.cageOut(k, V(0, 0, 0)), cam); if (len(m) < g_far) for (int e = 0; e < 4; e++) {   // the bottom tubes light the floor either side of them
                static const int E[4][2] = { { 0, 1 }, { 1, 5 }, { 5, 4 }, { 4, 0 } }; vec3 a = c[E[e][0]], b = c[E[e][1]], o = norm(cross(V(0, 1, 0), b - a)) * .75f; float aa = .20f * fogCpu(v, len((a + b) * .5f), 1.2f); a.y = b.y = -cam.y + .01f;
                for (int s = -1; s <= 1; s += 2) { vec3 oo = o * (float)s, cc = col * aa; tri(f.fx[0], a, b, b + oo, cc, cc, V(0, 0, 0), aa, aa, 0); tri(f.fx[0], a, b + oo, a + oo, cc, V(0, 0, 0), V(0, 0, 0), aa, 0, 0); } } }
        }
        if (g_shotsOf >= 0 && g_shotsOf < MAXP) {   // the balls, after every cage and far to near, so nothing behind one is painted over it. Only yours: nobody sees anyone else's
            int k = g.cageOf[g_shotsOf]; const std::vector<Game::CShot>& L = g.cshots[g_shotsOf]; float T0 = g.cageT;
            static std::vector<std::pair<float, int>> ord; ord.clear(); for (size_t j = 0; j < L.size(); j++) ord.push_back(std::make_pair(-len(vrel(g.cageOut(k, Game::shotAt(L[j], T0)), cam)), (int)j)); std::sort(ord.begin(), ord.end());
            for (size_t j = 0; j < ord.size(); j++) {
                const Game::CShot& s = L[ord[j].second]; if (T0 < s.t0 - s.warn) continue; vec3 lp = Game::shotAt(s, T0), wp = g.cageOut(k, lp), r = vrel(wp, cam); float d = len(r); if (d > g_far || d < .12f) continue;
                const vec3 sc = V(1, .05f, .04f); float e = fogCpu(v, d, 1.4f), px = d * v.ty / (H_ * .5f), R = tmax(s.r, px * 1.3f);
                if (s.out >= 0) { float q = 1 - clampf((T0 - s.out) / .16f, 0, 1); disc(f.fx[0], v, r, s.r + (1 - q) * .45f, 0, sc * (q * .5f * e), q * .5f * e); continue; }   // swallowed by the wall
                if (T0 < s.t0) {   // the telegraph: a stain of its colour soaking into the wall and a bead swelling in the middle of it
                    float q = 1 - (s.t0 - T0) / s.warn, a = e * (.25f + .5f * q); if (visible(v, r, .8f)) { disc(f.fx[0], v, r, .65f - .30f * q, 0, sc * a, a); disc(f.fx[0], v, r, tmax(R * q, px), 3, sc * e, e); }
                    if (s.aim) {   // and the line it's going to take: thin while it follows you, solid once it has made up its mind
                        vec3 u = norm(s.v); float t = 1e9f; if (fabsf(u.x) > 1e-4f) t = tmin(t, ((u.x > 0 ? h : -h) - s.p.x) / u.x); if (fabsf(u.z) > 1e-4f) t = tmin(t, ((u.z > 0 ? h : -h) - s.p.z) / u.z); if (u.y < -1e-4f) t = tmin(t, -s.p.y / u.y); t = clampf(t, 0, 40);
                        vec3 b = vrel(g.cageOut(k, s.p + u * t), cam); const int N = 6; float la = s.locked ? .95f : .20f + .35f * q, lw = s.locked ? .022f : .010f;
                        for (int n = 0; n < N; n++) { vec3 a0 = mix(r, b, n / (float)N), a1 = mix(r, b, (n + 1) / (float)N); if (dot(a0, v.f) < 0 && dot(a1, v.f) < 0) continue; float d0 = len(a0), d1 = len(a1), e0 = fogCpu(v, d0, 1.3f) * la, e1 = fogCpu(v, d1, 1.3f) * la; line(f.fx[0], a0, a1, tmax(lw, d0 * v.ty / (H_ * .5f) * .55f), tmax(lw, d1 * v.ty / (H_ * .5f) * .55f), sc, sc, e0, e1); } }
                    continue; }
                if (d < 32) ground(wp, .30f, sc * .55f, .50f / (1 + lp.y * .35f));   // each one's spot on the floor says exactly where it is
                if (!visible(v, r, .8f)) continue; vec3 r1 = vrel(g.cageOut(k, Game::shotAt(s, tmax(s.t0, T0 - .075f))), cam);
                if (len(r1 - r) > .02f && len(r1) > .15f) line(f.fx[0], r1, r, R * .15f, R * .8f, sc, sc, 0, e * .6f);
                disc(f.fx[0], v, r, R * 2.3f, 0, sc * (e * .42f), e * .42f); disc(f.fx[0], v, r, R, 3, sc * (e * 1.15f), e); disc(f.fx[0], v, r * (1 - .02f), R * .62f, 0, V(1, .95f, .97f) * (e * .85f), e * .85f);
            }
        }
    }
    // BULLSEYE: the pads, the lines of light strung between them, the slice borders and the rim, the beam over the goal, rocks hanging in the void, drifting motes.
    // Every pad is the same blue whether you can reach it or not; only the start pads (green) and the goal (gold) differ
    void ringWorld(FrameDesc& f, int vi, Game& g, float far_) {
        const ViewDesc& v = f.view[vi]; vec3 cam = v.cam; float tN = f.time; const World& W = g.world; const int S = g.ringS, NI = Game::RING_SL * S; if (S <= 0 || (int)W.isl.size() <= NI) return;
        const vec3 BLUE = V(.13f, .42f, 1.0f), GREEN = V(.15f, 1.0f, .30f), GOLD = V(1.0f, .55f, .10f), C = V(Game::RING_C, 0, Game::RING_C);
        for (int i = 0; i <= NI; i++) {
            const Island& s = W.isl[i]; vec3 rel = vrel(s.pos, cam); float d = len(rel), gone = g.ringGone(i); if (d > far_ + 20 || gone > 9 || !visible(v, rel - V(0, 8, 0), 9 + s.r)) continue;
            int j = i == NI ? S : i % S; vec3 col = i == NI ? GOLD : j == 0 ? GREEN : BLUE; Xf m = xfLook(s.pos, i == NI ? 0.0f : yawOf(V(C.x - s.pos.x, 0, C.z - s.pos.z)), 0); m.x = m.x * s.r; m.z = m.z * s.r;
            f.inst[vi][M_PAD].push_back(makeInst(m, col, 0, gone > 0 ? 1.0f : 0.0f, i == NI ? 2.0f : j == 0 ? 1.0f : 0.0f, 9, -5));
            if (!vi && d > 1.5f && d < 120 && gone < 1.2f) disc(f.fx[0], v, rel + V(0, .15f, 0), s.r * (i == NI ? 2.3f : 1.9f), 0, col * (fogCpu(v, d, 1.0f) * (i == NI ? .17f : .065f)), 0);   // a soft bloom round each
        }
        if (vi) return;
        auto glowLine = [&](vec3 a, vec3 b, vec3 col, float w, float al) {   // a thread of light with a faint halo, never thinner than a pixel
            if (dot(a, v.f) < 0 && dot(b, v.f) < 0) return; float da = len(a), db = len(b); if (tmin(da, db) > far_) return; float ea = fogCpu(v, da, 1.0f) * al, eb = fogCpu(v, db, 1.0f) * al, pa = da * v.ty / (H_ * .5f), pb = db * v.ty / (H_ * .5f);
            streak(f.fx[0], a, b, tmax(w, pa * .7f), tmax(w, pb * .7f), col * ea, col * eb); streak(f.fx[0], a, b, tmax(w * 5, pa * 2.2f), tmax(w * 5, pb * 2.2f), col * (ea * .20f), col * (eb * .20f)); };
        for (int k = 0; k < Game::RING_SL; k++) for (size_t q = 0; q < g.rlink.size(); q++) {   // pad to pad, rim to rim
            int a = g.ringIsl(k, g.rlink[q].first), b = g.ringIsl(k, g.rlink[q].second); if (g.ringGone(a) > 1.2f || g.ringGone(b) > 1.2f) continue; const Island& A = W.isl[a], & B = W.isl[b];
            vec3 e = V(B.pos.x - A.pos.x, 0, B.pos.z - A.pos.z); float L = len(e); if (L < .1f) continue; e = e * (1 / L); vec3 pa = vrel(A.pos + e * A.r - V(0, .08f, 0), cam), pb = vrel(B.pos - e * B.r - V(0, .08f, 0), cam); if (tmin(len(pa), len(pb)) > 120) continue;
            glowLine(pa, pb, BLUE, .016f, .50f); }
        float sd = g.suddenT() - 2, R1 = g.ringR0 + 5, gr = W.isl[NI].r + .4f, Rr = sd > 0 ? clampf(g.ringR0 + 4 - sd * tmax(.1f, T(T_G_FALL)), gr, R1) : R1, y0 = Game::RING_Y - 1.2f; vec3 rimC = sd > 0 ? V(1.0f, .16f, .12f) : BLUE;   // sudden death: the rim turns red and closes in, and what's outside it falls
        for (int k = 0; k < Game::RING_SL; k++) { float a = 2 * PI * (k + .5f) / Game::RING_SL; vec3 u = V(cosf(a), 0, sinf(a)); const int N = 10; for (int s = 0; s < N; s++) { float r0 = lerpf(gr, Rr, s / (float)N), r1 = lerpf(gr, Rr, (s + 1) / (float)N); glowLine(vrel(C + u * r0 + V(0, y0, 0), cam), vrel(C + u * r1 + V(0, y0, 0), cam), BLUE, .03f, .42f); } }   // the borders between the slices
        { const int N = 96; for (int s = 0; s < N; s++) { float a0 = 2 * PI * s / N, a1 = 2 * PI * (s + 1) / N; glowLine(vrel(C + V(cosf(a0) * Rr, y0, sinf(a0) * Rr), cam), vrel(C + V(cosf(a1) * Rr, y0, sinf(a1) * Rr), cam), rimC, .05f, sd > 0 ? .9f : .6f); } }
        { vec3 gb = vrel(W.isl[NI].pos, cam); float d = len(gb), e = fogCpu(v, d, 1.6f), pu = .85f + .15f * sinf(tN * 2.2f);   // the goal: a column of light you can see from the rim
          streak(f.fx[0], gb + V(0, .1f, 0), gb + V(0, 70, 0), 2.6f, .6f, GOLD * (e * .16f * pu), V(0, 0, 0)); streak(f.fx[0], gb + V(0, .1f, 0), gb + V(0, 46, 0), .7f, .12f, V(1, .8f, .45f) * (e * .30f * pu), V(0, 0, 0));
          if (d < 70 && f.lights[0].size() < 6) { Light l = { gb + V(0, 2.5f, 0), 16, GOLD * 1.1f }; f.lights[0].push_back(l); } }
        for (int k = 0; k < 34; k++) {   // rocks adrift: violet, slowly turning, out beyond the rim and under the ring
            u32 h = hash2(k, 21, 37), h2 = hash2(k, 9, 53); float a = (h & 0xffff) / 65535.0f * 2 * PI + tN * .004f * ((k & 1) ? 1.0f : -1.0f), rr = 26 + (h >> 16) / 65535.0f * 150, sc = 2.2f + ((h2 >> 8) & 255) / 255.0f * 7.5f, yy = ((h2 >> 16) & 255) / 255.0f;
            float y = rr < g.ringR0 + 12 ? Game::RING_Y - 20 - yy * 26 : Game::RING_Y - 34 + yy * 74; vec3 p = C + V(cosf(a) * rr, y + sinf(tN * .13f + k) * 1.2f, sinf(a) * rr), rel = vrel(p, cam); if (len(rel) > far_ + sc || !visible(v, rel, sc * 1.3f)) continue;
            Xf m = xfLook(p, tN * .03f * (1 + (k & 3)) + k, .4f * sinf(k * 1.7f)); scaleXf(m, sc); m.y = m.y * (.55f + .5f * (h2 & 255) / 255.0f); float br = .75f + .5f * ((h >> 8) & 255) / 255.0f; f.inst[0][M_ROCK0 + (k & 1)].push_back(makeInst(m, V(2.1f, 1.35f, 3.3f) * br, 0, 0, 0, 3, 0)); }
        auto wrapTo = [](float b, float c, float P) { return c + fmodf(fmodf(b - c, P) + P, P) - P * .5f; };
        for (int k = 0; k < 150; k++) {   // motes of light drifting up out of the dark
            u32 h = hash2(k, 7, 99), h2 = hash2(k, 13, 5); vec3 q = V(wrapTo((h & 0xffff) / 65535.0f * 70, cam.x, 70), wrapTo((h >> 16) / 65535.0f * 44 + tN * (.25f + .3f * ((h2 >> 16) & 255) / 255.0f), cam.y, 44), wrapTo((h2 & 0xffff) / 65535.0f * 70, cam.z, 70));
            q = q + V(sinf(tN * .5f + k), 0, cosf(tN * .4f + k * 1.7f)) * .7f; vec3 r = q - cam; float d = len(r); if (d < 1.5f || !visible(v, r, .3f)) continue;
            float e = fogCpu(v, d, .6f) * (.55f + .45f * sinf(tN * (1 + (k & 3) * .4f) + k * 2.1f)), px = d * v.ty / (H_ * .5f); disc(f.fx[0], v, r, tmax(.02f, px * .8f), 0, V(.45f, .70f, 1.3f) * e, 0); }
    }
    void world(FrameDesc& f, Game& g, bool hideMe, float scopeZoomTan) {
        (void)scopeZoomTan; g_poseT = f.time; if (g_tilt > 0) skiTrails(f, g);
        for (int vi = 0; vi < (f.scope ? 2 : 1); vi++) {
            const ViewDesc& v = f.view[vi]; float far_ = vi ? 250.0f : g_far - 4;
            const World& W = g.world; bool frost = W.map == MAP_FROST; float tN = f.time;
            for (size_t i = 0; i < W.props.size(); i++) { const Prop& p = W.props[i]; if (p.mesh >= M_COUNT) continue; vec3 rel = vrel(p.pos, v.cam); if (fabsf(rel.x) > far_ + p.bound || fabsf(rel.z) > far_ + p.bound || dot(rel, rel) > (far_ + p.bound * .5f) * (far_ + p.bound * .5f) || !visible(v, rel + V(0, p.bound * .4f, 0), p.bound * 1.1f)) continue;
                if (g_billTrees && p.mesh >= M_TREE0 && p.mesh <= M_TREE2) {   // skiibal's forest: flat cards that turn to face you
                    vec3 rt = norm(cross(V(0, 1, 0), rel)); if (len(V(rel.x, 0, rel.z)) < .05f) rt = v.r; float w = 1.75f * p.scale, h = 8.2f * p.scale, sd = (float)(i % 97) / 97.0f, sh = .85f + .3f * sd; vec3 b0 = rel - V(0, .3f, 0), t0 = b0 + V(0, h, 0);
                    FxV q[4] = { { b0 - rt * w, -1, -1, sd, sh, sh, sh, 1 }, { b0 + rt * w, 1, -1, sd, sh, sh, sh, 1 }, { t0 + rt * w, 1, 1, sd, sh, sh, sh, 1 }, { t0 - rt * w, -1, 1, sd, sh, sh, sh, 1 } }; int ix[6] = { 0, 1, 2, 0, 2, 3 }; for (int k = 0; k < 6; k++) f.bill[vi].push_back(q[ix[k]]); continue;
                }
                Xf m = xfLook(p.pos, p.yaw, 0); if (p.tilt != 0) { m.y = rotAxis(m.y, m.x, p.tilt); m.z = rotAxis(m.z, m.x, p.tilt); }
                if (p.mesh == M_TOWER) {   // a spire in hell: dark red stone, skulls and spikes up the sides, a grated lava pit on top
                    float Ht = p.half.y * 2, hw = p.half.x; Xf b = m; vec3 top = p.pos + V(0, Ht, 0), stone = V(.66f, .42f, .38f);
                    m.x = m.x * hw; m.y = m.y * (Ht - .7f); m.z = m.z * p.half.z; f.inst[vi][M_TOWER].push_back(makeInst(m, stone, 0, 0, 0, 2.5f, 0));
                    Xf c = b; c.t = top; c.x = c.x * hw; c.z = c.z * p.half.z; f.inst[vi][M_CROWN].push_back(makeInst(c, stone, 0, 0, 0, 9, 0)); f.inst[vi][M_GRATE].push_back(makeInst(c, V(1, 1, 1), 0, 0, 0, 30, 0)); f.inst[vi][M_LAVA].push_back(makeInst(c, V(1, 1, 1), 0, 0, -1, 4, 0));
                    for (int fc = 0; fc < 4; fc++) {
                        vec3 nr = fc == 0 ? b.x : fc == 1 ? b.x * -1.0f : fc == 2 ? b.z : b.z * -1.0f, tg = cross(V(0, 1, 0), nr);
                        for (int row = 0; row < 14; row++) { float y = Ht - 4.0f - row * 4.2f; if (y < 1) break; vec3 at = p.pos + V(0, y, 0) + nr * (hw * .95f); if (at.y < W.height(at.x, at.z) + 1) break;
                            u32 hh = hash2((int)i * 4 + fc, row, 77); int n = 1 + (int)(hh % 2);
                            for (int s = 0; s < n; s++) { float lat = n == 1 ? ((int)((hh >> 4) % 3) - 1) * hw * .45f : (s ? 1.0f : -1.0f) * hw * .48f; vec3 q = at + tg * lat + V(0, ((hh >> (8 + s)) & 1) * 1.3f, 0);
                                vec3 rq = vrel(q, v.cam); if (len(rq) > far_ || !visible(v, rq, 2)) continue; Xf k;
                                if (((hh >> (12 + s * 3)) % 3) == 0) { k.z = nr * -1.0f; k.y = V(0, 1, 0); k.x = cross(k.y, k.z); k.t = q - nr * .05f; scaleXf(k, 1.9f); f.inst[vi][M_WSKULL].push_back(makeInst(k, V(1, 1, 1), 0, 0, 7, 30, 0)); }   // 7: orange sockets
                                else { vec3 dir = norm(nr + V(0, -.3f, 0) + tg * (((hh >> (16 + s)) & 1) ? .2f : -.2f)); k.z = dir * -1.0f; k.y = norm(V(0, 1, 0) - dir * dir.y); k.x = cross(k.y, k.z); k.t = q - nr * .05f; scaleXf(k, 1.5f); f.inst[vi][M_SPIKE].push_back(makeInst(k, V(1, 1, 1), 0, 0, 0, 30, 0)); } } } }
                    continue; }
                if (p.mesh == M_BLOCK) { m.x = m.x * p.half.x; m.y = m.y * (p.half.y * 2); m.z = m.z * p.half.z; f.inst[vi][M_BLOCK].push_back(makeInst(m, V(1, 1, 1), 0, 0, 0, 8, -1)); continue; }   // blackout's walls and pillars. sway -1: concrete
                if (p.mesh == M_RAMP) { m.x = m.x * p.half.x; m.y = m.y * p.h; m.z = m.z * p.half.z; if (g_tilt > 0) { m.x.y -= g_tilt * m.x.z; m.y.y -= g_tilt * m.y.z; m.z.y -= g_tilt * m.z.z; } } else scaleXf(m, p.scale); bool reeds = p.mesh == M_REEDS0 || p.mesh == M_REEDS1; vec3 tint = frost && (p.mesh == M_WALL || p.mesh == M_ROCK0 || p.mesh == M_ROCK1) ? V(3.0f, 3.25f, 3.7f) : V(1, 1, 1);
                if (p.mesh == M_SEDAN || p.mesh == M_HATCH) { static const vec3 PAINT[8] = { { .9f, .9f, .92f }, { .12f, .13f, .15f }, { .55f, .08f, .07f }, { .15f, .22f, .45f }, { .5f, .52f, .55f }, { .2f, .32f, .22f }, { .7f, .6f, .42f }, { .32f, .1f, .14f } }; tint = PAINT[hash2((int)i, 5, 11) % 8]; }   // poplot: every car its own paint
                if (p.mesh >= M_CAR_FLAT && p.mesh <= M_CAR_HOP) { m.x = m.x * CAR_WIDE; static const vec3 LIV[6] = { { 1, 1, 1 }, { 1.2f, .85f, .7f }, { .8f, .9f, 1.05f }, { 1.15f, 1.1f, .75f }, { .75f, .72f, .7f }, { .95f, 1.05f, .85f } }; tint = LIV[hash2((int)i, 3, 9) % 6]; }   // every car its own faded livery
                f.inst[vi][p.mesh].push_back(makeInst(m, tint, 0, 0, p.mesh == M_LAMP ? 11.5f : 0, p.mesh == M_WALL || p.mesh == M_TRUCK ? 9.0f : 7.0f, reeds ? 1.0f : g_dark && p.mesh == M_CRATE ? -2.0f : 0)); }   // 11.5: the lantern head lit from inside
            if (g_desert) {   // freight: the train is a ring, so it's drawn again a train-length ahead and behind, as far as you can see, and never ends
                float RL = g.trainZ1 - g.trainZ0; int K = RL > 1 ? tmin(8, (int)(far_ / RL) + 1) : 0;
                for (size_t i = 0; i < W.props.size(); i++) { const Prop& p = W.props[i]; if (p.mesh >= M_COUNT) continue;
                    for (int c = -K; c <= K; c++) { if (!c) continue; vec3 pos = p.pos + V(0, 0, c * RL), rel = vrel(pos, v.cam); if (dot(rel, rel) > (far_ + p.bound) * (far_ + p.bound) || !visible(v, rel + V(0, p.bound * .4f, 0), p.bound * 1.1f)) continue;
                        Xf m = xfLook(pos, p.yaw, 0); scaleXf(m, p.scale); vec3 tint = V(1, 1, 1);
                        if (p.mesh >= M_CAR_FLAT && p.mesh <= M_CAR_HOP) { m.x = m.x * CAR_WIDE;  static const vec3 LIV[6] = { { 1, 1, 1 }, { 1.2f, .85f, .7f }, { .8f, .9f, 1.05f }, { 1.15f, 1.1f, .75f }, { .75f, .72f, .7f }, { .95f, 1.05f, .85f } }; tint = LIV[hash2((int)i, 3, 9) % 6]; }
                        f.inst[vi][p.mesh].push_back(makeInst(m, tint, 0, 0, 0, 7.0f, 0)); } }
            }
            if (g_ring) ringWorld(f, vi, g, far_); else
            for (size_t i = 0; i < W.isl.size(); i++) { const Island& s = W.isl[i]; vec3 rel = delta(s.pos, v.cam); float b = tmax(s.r, s.h); if (dot(rel, rel) > (far_ + b) * (far_ + b) || !visible(v, rel - V(0, s.h * .4f, 0), b * 1.25f)) continue; Xf m = xfLook(s.pos, s.yaw, 0); m.x = m.x * s.r; m.y = m.y * s.h; m.z = m.z * s.r; f.inst[vi][M_ISLAND].push_back(makeInst(m, V(1, 1, 1), 0, 0, 0, s.r * 2.2f, 0)); }
            for (size_t i = 0; i < W.wires.size(); i++) { const Wire& w = W.wires[i]; vec3 rel = delta(w.a, v.cam); if (dot(rel, rel) > (far_ + 3) * (far_ + 3)) continue; vec3 d = delta(w.b, w.a); Xf m = { norm(cross(V(0, 1, 0), d)), V(0, 1, 0), -d, w.a }; f.inst[vi][M_WIRE].push_back(makeInst(m, V(1, 1, 1), 0, 0, 0, 30, 0)); }
            for (size_t i = 0; i < W.pools.size(); i++) {   // acid follows the ground it lies in
                const Pool& o = W.pools[i]; vec3 rel = delta(o.pos, v.cam); float dd = len(rel); if (dd > far_ + o.r || !visible(v, rel, o.r + 1)) continue; const int RG = 5, SG = 20; vec3 pt[RG + 1][SG]; float al[RG + 1];
                for (int j = 0; j <= RG; j++) { float rr = o.r * j / RG; al[j] = j == RG ? 0.0f : 1.0f - .25f * j / RG; for (int k = 0; k < SG; k++) { float a = 2 * PI * k / SG; vec3 q = o.pos + V(cosf(a) * rr, 0, sinf(a) * rr); q.y = W.height(q.x, q.z) + .045f; pt[j][k] = q - o.pos + rel; } }
                float e = fogCpu(v, dd, 1.2f), pulse = .85f + .15f * sinf(tN * 2.3f + i); vec3 c = vi ? V(.55f, .55f, .55f) : V(.16f, .42f, .04f) * pulse;
                for (int j = 0; j < RG; j++) for (int k = 0; k < SG; k++) { int k2 = (k + 1) % SG; float a0 = al[j] * e * .92f, a1 = al[j + 1] * e * .92f; tri(f.fx[vi], pt[j][k], pt[j][k2], pt[j + 1][k2], c * a0, c * a0, c * a1, a0, a0, a1); tri(f.fx[vi], pt[j][k], pt[j + 1][k2], pt[j + 1][k], c * a0, c * a1, c * a1, a0, a1, a1); }
            }
            for (size_t i = 0; i < g.drones.size(); i++) {
                const Drone& d = g.drones[i]; vec3 rel = delta(d.pos, v.cam); float dd = len(rel); if (dd > far_ + 5 || !visible(v, rel, 1)) continue; vec3 dir = d.vel; if (d.mode == 1 && d.target >= 0 && d.target < MAXP) dir = delta(g.pl[d.target].pos, d.pos);
                float yaw = yawOf(dir), pit = d.mode == 2 ? pitchOf(dir) : -clampf(sqrtf(d.vel.x * d.vel.x + d.vel.z * d.vel.z) * .03f, 0, .3f); Xf m = xfLook(d.pos, yaw, pit); scaleXf(m, 1.6f); f.inst[vi][M_DRONE].push_back(makeInst(m, V(1, 1, 1), .8f, .6f, 1, 40, 0));
                for (int k = 0; k < 4; k++) { Xf q = m; q.t = mul(m, V((k & 1) ? .2f : -.2f, .04f, (k & 2) ? .2f : -.2f)); float a = d.spin * ((k == 0 || k == 3) ? 1 : -1) + k; q.x = rotAxis(m.x, norm(m.y), a); q.z = rotAxis(m.z, norm(m.y), a); f.inst[vi][M_ROTOR].push_back(makeInst(q, V(1, 1, 1), .3f, 0, 0, 40, 0)); }
                if (!vi) { float blink = d.mode ? (fmodf(tN * 9, 1) < .5f ? 1.0f : .2f) : .6f, px = dd * v.ty / (H_ * .5f); disc(f.fx[0], v, delta(mul(m, V(0, .005f, -.16f)), v.cam), tmax(.03f, px), 0, V(1.6f, .2f, .1f) * (blink * fogCpu(v, dd, FOG_EYES)), 0); disc(f.fx[0], v, rel, .5f + dd * .006f, 0, V(.5f, .04f, .02f) * (blink * .5f * fogCpu(v, dd, FOG_EYES)), 0); }
            }
            for (int i = 0; i < MAXP; i++) {   // ropes
                const Player& p = g.pl[i]; if (!p.used || !p.alive || !(p.hooked || p.flying)) continue; bool mine = i == (g_hideWho >= 0 ? g_hideWho : g.me) && hideMe; vec3 a = mine ? v.r * .16f - v.u * .14f + v.f * .35f : delta(p.pos + V(0, 1.25f, 0), v.cam), b = delta(p.anchor, v.cam);
                if (p.flying) { float k = clampf(p.hookFly * HOOK_SPEED / tmax(p.hookDist, .1f), 0, 1); b = mix(a, b, k); disc(f.fx[vi], v, b, tmax(.05f, len(b) * v.ty / (H_ * .5f) * 1.2f), 0, V(.5f, .45f, .35f) * fogCpu(v, len(b), 1.2f), 1); } float la = len(a), lb = len(b);
                float pa = la * v.ty / (H_ * .5f), pb = lb * v.ty / (H_ * .5f), ea = fogCpu(v, la, 1.4f), eb = fogCpu(v, lb, 1.4f); vec3 col = vi ? V(.35f, .35f, .35f) : V(.045f, .04f, .035f);
                // a string of beads: billboard spheres every g_ropeGap metres, each a dark ball with a pale catch-light on top
                float L = len(b - a); int N = tmin(2400, (int)(L / tmax(.05f, g_ropeGap)) + 1); (void)ea; (void)eb;
                // the beads are opaque, so draw far to near. Distance to the eye along a straight line falls then rises, so the farthest bead left is always at one end
                int lo = 0, hi = N; auto at = [&](int k) { return mix(a, b, N ? k / (float)N : 1.0f); };
                while (lo <= hi) { int k; if (len(at(lo)) >= len(at(hi))) k = lo++; else k = hi--; float t = N ? k / (float)N : 1; vec3 q = at(k); float dq = len(q), px = lerpf(pa, pb, t), e = fogCpu(v, dq, 1.4f), r = tmax(tmin(.028f, dq * .04f), px * .9f); if (dq < .3f) continue;   // right against the lens a bead would fill the screen
                    disc(f.fx[vi], v, q, r, 3, (vi ? V(.55f, .55f, .55f) : V(.34f, .29f, .24f)) * e, e); }   // desaturated brown
            }
            for (size_t i = 0; i < g.bolts.size(); i++) {   // lightning: the fork itself, and the ground lighting up under it
                const Bolt& b = g.bolts[i]; vec3 rel = delta(b.pos, v.cam); float dd = len(rel);
                if (b.t < 0) { if (!vi && dd < 60 && f.lights[0].size() < 5) { float fl = .3f + .7f * (rnd() < .5f ? 1.0f : .2f); Light l = { rel + V(0, .4f, 0), BOLT_R * 1.5f, V(.25f, .3f, .7f) * (fl * (1 + b.t / BOLT_WARN) * .8f + .1f) }; f.lights[0].push_back(l); } continue; }
                if (b.t > .4f) continue; float fl = (b.t < .07f || (b.t > .12f && b.t < .17f) || (b.t > .25f && b.t < .29f)) ? 1.0f : .25f; u32 s = b.seed | 1; vec3 p = rel, prev = p; float e = fogCpu(v, dd, 5.0f) * fl;
                if (!vi && f.lights[0].size() < 8) { Light l = { rel + V(0, 3, 0), 55, V(2.5f, 2.6f, 3.4f) * fl }; f.lights[0].push_back(l); }
                for (int k = 1; k <= 18; k++) { float h = k * 13.0f; vec3 q = rel + V((rnd01(s) - .5f) * 7 * tmin(1.0f, k * .3f), h, (rnd01(s) - .5f) * 7 * tmin(1.0f, k * .3f)); float dq = len(q), px = dq * v.ty / (H_ * .5f);
                    streak(f.fx[vi], prev, q, tmax(.08f, px * 1.2f), tmax(.08f, px * 1.2f), V(2.2f, 2.3f, 3.0f) * e, V(2.2f, 2.3f, 3.0f) * e); streak(f.fx[vi], prev, q, tmax(.9f, px * 5), tmax(.9f, px * 5), V(.25f, .27f, .45f) * e, V(.25f, .27f, .45f) * e);
                    if (rnd01(s) < .3f) { vec3 br = q + V((rnd01(s) - .5f) * 12, -rnd01(s) * 10, (rnd01(s) - .5f) * 12); streak(f.fx[vi], q, br, tmax(.05f, px), .02f, V(1.2f, 1.3f, 1.8f) * e, V(0, 0, 0)); } prev = q; }
            }
            if (g_desert) {   // the desert going by: telegraph poles along the line, saguaros, rocks and scrub, all sliding toward +z with the ground
                float sc = fmodf(tN * TRAIN_SPEED, WORLD);
                auto place = [&](int mesh, float x, float z0, float yaw, float scale, vec3 tint) { vec3 pos = V(x, 0, wrapPos(z0 + sc)), rel = vrel(pos, v.cam); if (dot(rel, rel) > (far_ + 8) * (far_ + 8) || !visible(v, rel + V(0, 2.5f * scale, 0), 5 * scale)) return; Xf m = xfLook(pos, yaw, 0); scaleXf(m, scale); f.inst[vi][mesh].push_back(makeInst(m, tint, 0, 0, 0, 7, 0)); };
                const int NP = 12; for (int k = 0; k < NP; k++) { float z = k * (WORLD / NP); place(M_TPOLE, TRAIN_X + 6.5f, z, 0, 1, V(1, 1, 1));
                    if (!vi) for (int s = -1; s <= 1; s += 2) {   // the wires, sagging between the crossarms
                        vec3 a = vrel(V(TRAIN_X + 6.5f + s * .9f, 7.25f, wrapPos(z + sc)), v.cam), b = a + V(0, 0, WORLD / NP), m = (a + b) * .5f - V(0, .5f, 0); float da = len(a), db = len(b), dm = len(m); if (tmin(da, db) > far_) continue;
                        vec3 c = V(.06f, .045f, .035f); float ea = fogCpu(v, da, 1.2f), eb = fogCpu(v, db, 1.2f), em = fogCpu(v, dm, 1.2f), pa = tmax(.012f, da * v.ty / (H_ * .5f) * .6f), pb = tmax(.012f, db * v.ty / (H_ * .5f) * .6f), pm = tmax(.012f, dm * v.ty / (H_ * .5f) * .6f);
                        line(f.fx[0], a, m, pa, pm, c * ea, c * em, ea, em); line(f.fx[0], m, b, pm, pb, c * em, c * eb, em, eb); } }
                for (int k = 0; k < 300; k++) { u32 h = hash2(k, 13, 29); float side = (h & 1) ? 1.0f : -1.0f, dx = 5.0f + ((h >> 1) % 1000) / 1000.0f * 95, x = TRAIN_X + side * dx, z = ((h >> 11) % 4096) / 4096.0f * WORLD, yaw = (h >> 5) * .013f, sz = ((h >> 16) & 255) / 255.0f; int kind = (int)((h >> 24) % 10);
                    if (dx < 8 && kind < 5) continue;   // keep the big stuff off the ballast
                    if (kind < 4) place(M_CACTUS, x, z, yaw, .7f + sz * .6f, V(1, 1, 1));
                    else if (kind < 8) place(M_ROCK0 + (kind & 1), x, z, yaw, .4f + sz * 1.8f, V(2.3f, 1.5f, .95f));
                    else place(M_REEDS0 + (kind & 1), x, z, yaw, .8f + sz * .5f, V(1.9f, 1.4f, .75f)); }   // dry scrub
                if (!vi) for (int k = 0; k < 140; k++) {   // dust and grit whipping past, low over the ground
                    u32 h = hash2(k, 7, 41); float sp = TRAIN_SPEED * (1.05f + ((h >> 3) & 63) / 63.0f * .3f), z = wrapPos(((h >> 9) % 4096) / 4096.0f * WORLD + tN * sp); vec3 pos = V(v.cam.x + (((h >> 1) & 255) / 255.0f - .5f) * 70, .15f + ((h >> 20) & 255) / 255.0f * (((h >> 28) & 1) ? 6.0f : 1.5f), z);
                    vec3 r0 = vrel(pos, v.cam); float d = len(r0); if (d > 45 || d < 1 || !visible(v, r0, 2)) continue; float e = fogCpu(v, d, 1.3f) * .5f, px = tmax(.015f, d * v.ty / (H_ * .5f) * .7f); vec3 c = V(.62f, .45f, .3f) * e;
                    streak(f.fx[0], r0, r0 + V(0, 0, 1.6f), px, px * .5f, c, c * .2f); }
            }
            if (g_lot) {   // poplot: light falling from the lanterns, the balloons on their strings, knives in the air and in the ground
                std::pair<float, vec3> nl[8]; int nn = 0;
                for (int li = 0; li < 16; li++) for (int lj = 0; lj < 16; lj++) {
                    vec3 hp = V(li * 32.0f, 8.84f, lj * 32.0f + 5.5f - 1.55f), h = vrel(hp, v.cam); float d = len(h);
                    if (!vi) { vec3 lr = h - V(0, 2.8f, 0); float dl = len(lr); if (nn < 6) nl[nn++] = std::make_pair(dl, lr); else { int w = 0; for (int q = 1; q < 6; q++) if (nl[q].first > nl[w].first) w = q; if (dl < nl[w].first) nl[w] = std::make_pair(dl, lr); } }
                    if (vi || d > far_ + 10 || !visible(v, h - V(0, 4.4f, 0), 6)) continue;
                    float e = fogCpu(v, d, 1.5f), px = d * v.ty / (H_ * .5f); vec3 base = h - V(0, 8.84f, 0);
                    {   // the cone of light, hazy in the grey: a soft core plus a ring of rays out to a circle on the ground, so it reads as a cone from any side, fading out before it lands
                        vec3 low = base + V(0, .6f, 0); streak(f.fx[0], h, low, tmax(.12f, px), 1.6f, V(.075f, .064f, .044f) * e, V(0, 0, 0));
                        const int NR = 10; const float RR = 3.3f; for (int k = 0; k < NR; k++) { float a = k * 2 * PI / NR + li * .7f + lj * 1.3f; vec3 g = low + V(cosf(a) * RR, 0, sinf(a) * RR);
                            streak(f.fx[0], h, g, tmax(.05f, px * .6f), .55f, V(.05f, .043f, .03f) * e, V(0, 0, 0)); }
                    }
                    disc(f.fx[0], v, h - V(0, .1f, 0), 1.1f + d * .01f, 0, V(.5f, .42f, .28f) * (e * .6f), 0); disc(f.fx[0], v, h - V(0, .06f, 0), tmax(.25f, px * 2), 0, V(1.3f, 1.15f, .85f) * e, 0); }
                for (int q = 0; q < nn && f.lights[0].size() < 8; q++) { Light l = { nl[q].second, 15, V(1.0f, .82f, .55f) * .8f }; f.lights[0].push_back(l); }
                static const vec3 BC[4] = { { .95f, .95f, .95f }, { 1.0f, .09f, .07f }, { 0, .8f, .75f }, { 1.3f, .95f, .32f } };
                for (size_t i = 0; i < g.balloons.size(); i++) { const Balloon& b = g.balloons[i]; if (!b.alive) continue; vec3 pos = g.balloonPos(b), r = vrel(pos, v.cam); float d = len(r); if (d > far_ + 2 || !visible(v, r - V(0, .6f, 0), 1.2f)) continue;
                    bool gold = b.kind == BAL_GOLD; Xf m = xfLook(pos, b.ph + tN * .1f, sinf(tN * .7f + b.ph) * .08f); scaleXf(m, gold ? 1.3f : 1); f.inst[vi][M_BALLOON].push_back(makeInst(m, BC[b.kind], 0, 0, gold ? -3.6f : -2.0f, 30, 0));
                    if (vi) continue; float e = fogCpu(v, d, 1.1f);
                    if (d < 45) { float px = d * v.ty / (H_ * .5f), sw = sinf(tN * 1.3f + b.ph) * .12f; vec3 a = r - V(0, gold ? .7f : .54f, 0), mid = a + V(sw, -.7f, sw * .5f), end = a + V(-sw * .5f, -1.5f, 0); float w = tmax(.006f, px * .45f); vec3 sc = V(.62f, .62f, .6f);
                        line(f.fx[0], a, mid, w, w, sc, sc, e * .8f, e * .8f); line(f.fx[0], mid, end, w, w, sc, sc, e * .8f, e * .6f); }
                    if (gold) {   // shiny and sparkly: glints popping on and off all over it, a warm glow round it, and light on whatever's under it
                        float eg = fogCpu(v, d, 2.5f); disc(f.fx[0], v, r, 1.8f, 0, V(.5f, .38f, .1f) * (eg * .45f), 0);
                        for (int k = 0; k < 16; k++) { float ph = tN * 1.9f + k * .37f; int cyc = (int)floorf(ph); float fr = ph - cyc; u32 hh = hash2(k, cyc, 5); vec3 o = V(((hh & 255) / 255.0f - .5f), (((hh >> 8) & 255) / 255.0f - .5f) * 1.2f, (((hh >> 16) & 255) / 255.0f - .5f)) * 1.3f;
                            float tw = sinf(fr * PI); disc(f.fx[0], v, r + o, (.05f + .09f * tw) * (1 + d * .02f), 0, V(1.8f, 1.5f, .7f) * (eg * tw), 0); }
                        if (f.lights[0].size() < 8 && d < 70) { Light l = { r, 7, V(1.2f, .9f, .3f) }; f.lights[0].push_back(l); } } }
                for (size_t i = 0; i < g.knives.size(); i++) { const Knife& q = g.knives[i]; vec3 r = vrel(q.p, v.cam); float d = len(r); if (d > far_ || !visible(v, r, .5f)) continue;
                    vec3 dir = len(q.v) > .01f ? norm(q.v) : V(0, 0, -1); Xf m = xfLook(V(0, 0, 0), yawOf(dir), pitchOf(dir) + (q.live ? -q.age * 26 : 0)); m.t = q.p + m.z * (q.live ? .2f : .4f); scaleXf(m, 1.35f); f.inst[vi][M_KNIFE].push_back(makeInst(m, V(1, 1, 1), 0, 0, 0, 40, 0));
                    if (!vi && q.live && d > .8f) { float px = d * v.ty / (H_ * .5f), e = fogCpu(v, d, 1.5f); streak(f.fx[0], r, r - dir * 1.4f, tmax(.01f, px * .7f), tmax(.004f, px * .2f), V(.35f, .36f, .4f) * e, V(0, 0, 0)); } }   // a faint glint trail so you can follow it
            }
            for (size_t i = 0; i < g.balls.size(); i++) {   // skiibal's sudden death: giant snowballs, rolling the way they're going (the shader tilts the spot down the hill)
                const Game::Ball& b = g.balls[i]; float R = Game::ballR(b, b.age); vec3 rel = vrel(b.p, v.cam); if (len(rel) > far_ + R || !visible(v, rel, R * 1.2f)) continue;
                const vec3 ax = V(1, 0, 0); Xf m; m.x = ax; m.y = rotAxis(V(0, 1, 0), ax, b.roll); m.z = rotAxis(V(0, 0, 1), ax, b.roll); scaleXf(m, R); m.t = v.cam + delta(b.p, v.cam); f.inst[vi][M_SNOWBALL].push_back(makeInst(m, V(1.05f, 1.08f, 1.14f), 0, 0, 0, 14, 0)); }
            if (g_fist) fistWorld(f, vi, g, far_, hideMe);
            if (!vi && g_hell) {   // hell: flames licking up off the lava all around the spires, and embers rising past you
                vec3 cam = v.cam;
                for (int k = 0; k < 320; k++) {
                    u32 h = hash2(k, 31, 17), h2 = hash2(k, 5, 71); float a = (h & 0xffff) / 65535.0f * 2 * PI, rr = sqrtf((h >> 16) / 65535.0f) * (g_hellR + 45);
                    vec3 b = canon(g_hellC + V(cosf(a) * rr, 0, sinf(a) * rr)); b.y = W.height(b.x, b.z); float per = .9f + (h2 & 255) / 255.0f * 1.1f, sz = 1.0f + ((h2 >> 8) & 255) / 255.0f * 2.2f;
                    float ph = fmodf(tN / per + ((h2 >> 16) & 1023) / 1023.0f, 1.0f); vec3 r0 = vrel(b, cam); float d = len(r0); if (d > g_far + 10 || !visible(v, r0 + V(0, sz * 2, 0), sz * 3)) continue;
                    float e = fogCpu(v, d, 1.9f); if (e < .01f) continue;
                    for (int j = 0; j < 3; j++) { float q = fmodf(ph + j * .33f, 1.0f), up = q * sz * 2.6f, s = sz * (1 - q * .75f) * .7f; vec3 col = q < .3f ? V(1.9f, 1.2f, .35f) : q < .65f ? V(1.6f, .55f, .1f) : V(.8f, .15f, .03f);
                        disc(f.fx[0], v, r0 + V(sinf(tN * 3 + k + j) * .2f * q * sz, up, cosf(tN * 2.3f + k) * .2f * q * sz), s, 0, col * (e * (1 - q) * .8f), 0); }
                }
                const float P = 40, Hh = 26;
                for (int k = 0; k < 450; k++) {
                    u32 h = hash2(k, 7, 99), h2 = hash2(k, 13, 5); float bx = (h & 0xffff) / 65535.0f * P, bz = (h >> 16) / 65535.0f * P, ph = (h2 & 0xffff) / 65535.0f;
                    float x = cam.x + fmodf(fmodf(bx - cam.x, P) + P, P) - P * .5f, z = cam.z + fmodf(fmodf(bz - cam.z, P) + P, P) - P * .5f, yb = ph * Hh + tN * 2.2f, y = cam.y + fmodf(fmodf(yb - cam.y, Hh) + Hh, Hh) - Hh * .5f;
                    x += sinf(tN * 1.3f + k) * .6f; z += cosf(tN * 1.1f + k * 1.7f) * .6f; vec3 r = V(x, y, z) - cam; float d = len(r); if (d < .3f) continue; float px = d * v.ty / (H_ * .5f), fl = .5f + .5f * sinf(tN * 9 + k * 3.1f);
                    disc(f.fx[0], v, r, tmax(.025f, px * 1.0f), 0, V(1.5f, .55f, .1f) * (fogCpu(v, d, 1.3f) * (.4f + .6f * fl)), 0); }
            }
            else if (!vi && !g_cage && !g_dark && !g_jungle && !g_ring) {   // weather: rain on the hills, snow on frost. Nothing is stored; every flake is a hash of its slot and the clock
                float st = frost ? 0.0f : f.storm; int n = frost ? 900 : st > 0 ? 1700 : 700; float P = frost ? 34.0f : 40.0f, Hh = frost ? 20.0f : 14.0f; vec3 cam = v.cam;
                for (int k = 0; k < n; k++) {
                    u32 h = hash2(k, 7, 99), h2 = hash2(k, 13, 5); float bx = (h & 0xffff) / 65535.0f * P, bz = (h >> 16) / 65535.0f * P, ph = (h2 & 0xffff) / 65535.0f;
                    float x = cam.x + fmodf(fmodf(bx - cam.x, P) + P, P) - P * .5f, z = cam.z + fmodf(fmodf(bz - cam.z, P) + P, P) - P * .5f;
                    auto wy = [&](float speed) { float b = ph * Hh - tN * speed; return cam.y + fmodf(fmodf(b - cam.y, Hh) + Hh, Hh) - Hh * .5f; };   // flakes live in world height, wrapped around the camera, so climbing doesn't drag them up
                    if (frost) { float y = wy(1.3f); x += sinf(tN * .7f + k) * .4f; z += cosf(tN * .5f + k * 1.3f) * .4f; vec3 r = V(x, y, z) - cam; float d = len(r); if (d < .3f) continue; float px = d * v.ty / (H_ * .5f); disc(f.fx[0], v, r, tmax(.03f, px * 1.1f), 0, V(.75f, .78f, .82f) * fogCpu(v, d, 1.1f), 0); }
                    else { float y = wy(15), sl = .45f * st; x += (cam.y - y) * sl; z += (cam.y - y) * sl * .5f; vec3 r = V(x, y, z) - cam; float d = len(r); if (d < .3f) continue; float px = d * v.ty / (H_ * .5f), e = fogCpu(v, d, 1.4f) * g.rainAmt * (k < 700 ? 1.0f : st);   /* the storm: more of it, driven sideways by the wind */ vec3 c = V(.10f, .105f, .115f) * e + V(.4f, .4f, .5f) * (e * g.envFlash); streak(f.fx[0], r, r + V(.06f + sl * .7f, -.55f - st * .2f, .02f + sl * .35f), tmax(.006f, px * .5f), tmax(.006f, px * .5f), c, c); }
                }
            }
            for (int i = 0; i < MAXP; i++) if (g.pl[i].used && g.pl[i].alive && !(i == (g_hideWho >= 0 ? g_hideWho : g.me) && hideMe)) { bool cold = (g_ctfOn && g.pl[i].cls == CL_SNIPER) || (g_dark && g.darkHouse() < .5f); /* blackout: the eyes go out with the lights, or they'd give everyone away */ body(f, vi, g.world, g.pl[i], 0, cold ? 0.0f : 1.0f, cold ? .5f : 1.0f, i, eyeSlot(i)); }   // ctf: the sniper has no glowing eyes and is cold in the thermal
            if (g_desert) {   // freight: everyone on the ring is seen again a train-length ahead and behind (you too: look down the train and there's your back)
                float RL = g.trainZ1 - g.trainZ0; int K = RL > 1 ? tmin(8, (int)(far_ / RL) + 1) : 0;
                for (int i = 0; i < MAXP; i++) { if (!g.pl[i].used || !g.pl[i].alive) continue; for (int c = -K; c <= K; c++) { if (!c) continue; Player q = g.pl[i]; q.pos.z += c * RL; body(f, vi, g.world, q, 0, 1, 1, -1, i); } }
            }
            if (g_cage && !vi) cageWorld(f, g);
            if (g_dark && !vi) darkWorld(f, g);
            if (g_jungle) jungleWorld(f, vi, g, far_);
            if (g_ctfOn) ctfWorld(f, vi, g, far_);
            for (size_t i = 0; i < g.corpses.size(); i++) { const Corpse& c = g.corpses[i]; float t = clampf(c.age / .55f, 0, 1), sink = smooth(34, 40, c.age); Player p = c.pl; p.pos.y -= sink * .6f; p.alive = false;
                if (c.rag.on) ragBody(f, vi, c.rag, sink * .6f, tmax(0.0f, 1 - c.age / 30), p.heat, 0, eyeSlot(c.who)); else body(f, vi, g.world, p, t * t * (1.6f - .6f * t), tmax(0.0f, 1 - c.age / 30), 0, -1, eyeSlot(c.who)); }   // the lamps go out the moment you die
            for (size_t i = 0; i < g.grens.size(); i++) { const Gren& q = g.grens[i]; vec3 r = vrel(q.p, v.cam); float d = len(r); if (d > far_ || !visible(v, r, .3f)) continue;   // grenades: a dark shell with a hot fuse light
                if (q.rocket) {   // a rocket: the body pointing along its flight, a white-hot motor and a short flame out the back
                    // point it along its path as the picture shows it (the run is drawn tilted), and hand the shader the untilted spot: it tilts positions itself
                    vec3 tv = tiltv(q.v), vd = len(tv) > .01f ? norm(tv) : V(0, 0, -1); Xf m = xfLook(V(0, 0, 0), yawOf(vd), pitchOf(vd)); m.t = v.cam + delta(q.p, v.cam); f.inst[vi][M_ROCKET].push_back(makeInst(m, V(1, 1, 1), .9f, 0, 0, 40, 0));
                    if (!vi) { float px = d * v.ty / (H_ * .5f), e = fogCpu(v, d, 2.5f), fl = .7f + .3f * ((u32)(q.age * 97) % 3) / 2.0f; vec3 tail = r - vd * .47f;   // the nozzle: the mesh's back end (nose is at -z, i.e. along vd)
                        disc(f.fx[0], v, tail, tmax(.08f, px * 1.6f), 0, V(1.6f, 1.2f, .7f) * e, 0); streak(f.fx[0], tail, tail - vd * (1.1f * fl), tmax(.05f, px * 1.2f), tmax(.01f, px * .3f), V(1.5f, .8f, .3f) * e, V(.8f, .2f, .05f) * (e * .3f)); }
                    if (!vi && g_jungle && d < 60 && f.lights[0].size() < 7) { Light l = { r, 13, V(1.1f, .60f, .24f) }; f.lights[0].push_back(l); }   // canopy: it lights up the bark it passes
                    continue; }
                Xf m = xfLook(V(0, 0, 0), q.age * 9, q.age * 7); m.t = v.cam + r; f.inst[vi][M_GREN].push_back(makeInst(m, V(1, 1, 1), .9f, 0, 0, 40, 0));
                if (!vi) disc(f.fx[0], v, r, tmax(.06f, d * v.ty / (H_ * .5f) * 1.2f), 0, playerCol(q.owner) * (1.4f * fogCpu(v, d, 2.5f) * (fmodf(q.age * 10, 1) < .5f ? 1.0f : .4f)), 0); }
            for (size_t i = 0; i < g.gibs.size(); i++) { const Gib& q = g.gibs[i]; vec3 rel = vrel(q.p, v.cam); if (dot(rel, rel) > far_ * far_ || !visible(v, rel, .5f)) continue; gib(f, vi, q, q.p - V(0, smooth(34, 40, q.age) * .3f, 0)); }

            // tracers: a hot head, a cooling tail, and a line of smoke that hangs there long enough to give you away
            for (size_t i = 0; i < g.bullets.size(); i++) {
                const Bullet& b = g.bullets[i]; float rf = b.weapon == W_RIFLE ? 1.0f : .75f; vec3 org = v.cam + delta(b.path[0].p, v.cam), sh = org - b.path[0].p; float tnow = b.age + b.deadAge; vec3 headp = b.live ? b.pos + b.visOff * tmax(0.0f, 1 - b.dist / 30) : b.path[b.np - 1].p;
                for (int k = 0; k < b.np; k++) { bool last = k == b.np - 1; if (last && !b.live) break; vec3 p0 = b.path[k].p, p1 = last ? headp : b.path[k + 1].p; float t0 = b.path[k].t, t1 = last ? b.age : b.path[k + 1].t; float a0 = tnow - t0, a1 = tnow - t1; vec3 r0 = tiltv(p0 + sh - v.cam), r1 = tiltv(p1 + sh - v.cam); float d0 = len(r0), d1 = len(r1); if (d0 < .05f || d1 < .05f) continue;
                    float e0 = fogCpu(v, d0, 4.6f), e1 = fogCpu(v, d1, 4.6f), px0 = d0 * v.ty / (H_ * .5f), px1 = d1 * v.ty / (H_ * .5f); auto glow = [&](float a, float e) { float hot = expf(-a * 26), smk = g_dark ? 0.0f : tmax(0.0f, 1 - a / 1.3f); smk *= smk; return (V(1.6f, 1.05f, .45f) * hot + V(.42f, .25f, .13f) * smk * .75f) * (e * rf); }; vec3 c0 = glow(a0, e0), c1 = glow(a1, e1); if (vi) { c0 = V(1, 1, 1) * c0.x * .6f; c1 = V(1, 1, 1) * c1.x * .6f; }
                    streak(f.fx[vi], r0, r1, tmax(tmin(.012f + a0 * .05f, d0 * .0035f), px0 * .75f), tmax(tmin(.012f + a1 * .05f, d1 * .0035f), px1 * .75f), c0, c1); }
                if (b.live) { vec3 r = tiltv(headp + sh - v.cam); float d = len(r), e = fogCpu(v, d, 4.6f), px = d * v.ty / (H_ * .5f); if (d > 2) { disc(f.fx[vi], v, r, tmax(.05f, px * 1.5f), 0, (vi ? V(1, 1, 1) : V(1.7f, 1.2f, .6f)) * e, 0); if (!vi) disc(f.fx[vi], v, r, .9f, 0, V(.40f, .24f, .10f) * e, 0); } }
            }
            for (size_t i = 0; i < g.flashes.size(); i++) { const Flash& q = g.flashes[i]; vec3 r = vrel(q.p, v.cam); float d = len(r), k = expf(-q.age * 30) * q.size, sl = expf(-q.age * 11) * q.size; if (vi) { disc(f.fx[1], v, r, .25f * q.size, 0, V(1, 1, 1) * (k * fogCpu(v, d, 1)), 0); continue; }
                if (q.age < .05f) disc(f.fx[0], v, r * (1 - .1f / tmax(d, .3f)), .20f * q.size, 0, V(2.0f, 1.5f, .8f) * (k * fogCpu(v, d, 4)), 0); float gl = clampf(d / 6, .12f, 1); disc(f.fx[0], v, r, 1.4f + 3.2f * gl * q.size, 0, V(.62f, .42f, .20f) * (sl * gl * fogCpu(v, d, 4.2f)), 0); if (!g_dark && f.lights[0].size() < 8) { Light l = { r, 15 * q.size, V(1.5f, 1.0f, .55f) * (g_jungle && d < 3 ? k * .16f : g_jungle ? k * .7f : k) }; if (d < 80) f.lights[0].push_back(l); } }
            std::vector<std::pair<float, int>> dust;
            for (size_t i = 0; i < g.parts.size(); i++) { const Part& p = g.parts[i]; vec3 r = vrel(p.p, v.cam); float d = len(r); if (d > far_ || d < .15f) continue; float t = p.age / p.life, al = p.a * (1 - t) * fogCpu(v, d, 1), s = tmax(p.size + p.grow * t * .5f, d * v.ty / (H_ * .5f) * .5f); if (p.chunky) { dust.push_back(std::make_pair(d, (int)i)); continue; }
                if (p.kind == 3) { vec3 tl = vrel(p.p - p.v * .035f, v.cam); float w = tmax(p.size, d * v.ty / (H_ * .5f) * .7f); vec3 ec = (vi ? V(1, 1, 1) * p.heat : p.col) * al; streak(f.fx[vi], tl, r, w * .4f, w, ec * .3f, ec); continue; }   // an ember: a short hot streak
                if (vi) { disc(f.fx[1], v, r, s, p.add > 0 ? 2.0f : 0.0f, V(1, 1, 1) * (p.heat * (1 - t) * al), al); continue; } if (p.add > 0) disc(f.fx[0], v, r, s, 2, p.col * al, 0); else { vec3 pc = p.col; if (g_jungle) pc = pc * .4f; if (g_dark) { vec3 lt = litBy(f, r); pc = V(pc.x * lt.x, pc.y * lt.y, pc.z * lt.z); } disc(f.fx[0], v, r, s, p.grow > .3f ? 0.0f : 2.0f, pc * al, al); } }
            std::sort(dust.begin(), dust.end(), [](const std::pair<float, int>& x, const std::pair<float, int>& y) { return x.first > y.first; });   // opaque, so far to near
            for (size_t j = 0; j < dust.size(); j++) { const Part& p = g.parts[dust[j].second]; float d = dust[j].first, t = p.age / p.life, e = fogCpu(v, d, 1), sz = (p.size + p.grow * t * .5f) * (1 - t * t); if (sz < .01f) continue; vec3 rr = vrel(p.p, v.cam), pc = (vi ? V(.3f, .3f, .3f) : p.col) * (g_jungle ? e * .5f : e); if (g_dark) { vec3 lt = litBy(f, rr); pc = V(pc.x * lt.x, pc.y * lt.y, pc.z * lt.z); }
                if (p.kind == 5) {   // a bit of paper turning over and over as it flutters down, then lying flat where it lands
                    float s5 = tmax(p.size * (1 - smooth(.8f, 1, t)), d * v.ty / (H_ * .5f) * .55f), a = p.rot + p.rotV * p.age, b = p.rot * 7; vec3 x = V(cosf(b), 0, sinf(b)), z = V(-x.z, 0, x.x), y = p.rotV == 0 ? z : z * cosf(a) + V(0, sinf(a), 0);
                    float sh = p.rotV == 0 ? 1.0f : .72f + .4f * fabsf(cosf(a)); x = x * s5; y = y * (s5 * .62f); quad(f.fx[vi], rr - x - y, rr + x - y, rr + x + y, rr - x + y, 2, pc * sh, e); continue; }
                if (p.kind == 1 || p.kind == 2) { float th = p.rot + p.rotV * p.age, cs = cosf(th), sn = sinf(th); vec3 ax = v.r * cs + v.u * sn, ay = v.u * cs - v.r * sn;   // billboards turning in the view plane
                    if (p.kind == 2) { vec3 x = ax * (sz * 1.35f), y = ay * (sz * .75f); quad(f.fx[vi], rr - x - y, rr + x - y, rr + x + y, rr - x + y, 4, pc, e); continue; }   // a flattened clump of snow
                    float L = sz, w = tmax(L * .07f, d * v.ty / (H_ * .5f) * .6f); auto stick = [&](vec3 a, vec3 b, float wd, vec3 c) { vec3 dd = b - a, pp = norm(cross(dd, a + b)) * wd; quad(f.fx[vi], a - pp, a + pp, b + pp, b - pp, 2, c, e); };
                    vec3 bark = vi ? pc : V(.26f, .18f, .11f) * e; stick(rr - ax * L, rr + ax * L, w, bark);   // the branch, with needled twigs off it
                    for (int tw = 0; tw < 3; tw++) { float u = -.5f + tw * .5f, sd = tw & 1 ? 1.0f : -1.0f; vec3 o = rr + ax * (L * u), tip = o + (ax * .55f + ay * (.8f * sd)) * (L * .55f); stick(o, tip, w * 1.8f, pc); stick(o, o + (ax * .55f - ay * (.8f * sd)) * (L * .45f), w * 1.8f, pc); }
                    continue; }
                disc(f.fx[vi], v, rr, sz, 4, pc, e); }
        }
    }

    // POTARK: the cube and everything in it, drawn again in every copy of the cube around you. Only the real one can hit you.
    void cubeWorld(FrameDesc& f, Game& g, bool hideMe) {
        const ViewDesc& v = f.view[0]; float L = g.cubeL, far_ = g_fogD * 2.6f; g_poseT = f.time; int n = g_moon ? 0 : (int)T(T_P_COPIES); /* moons: there's only the one */ vec3 cam = v.cam;
        auto copies = [&](vec3 rel, float rad, auto fn) { for (int x = -n; x <= n; x++) for (int y = -n; y <= n; y++) for (int z = -n; z <= n; z++) { vec3 r = rel + V(x * L, y * L, z * L); float d = len(r); if (d > far_ + rad || !visible(v, r, rad)) continue; fn(r, d); } };
        for (size_t i = 0; i < g.orbs.size(); i++) { const Orb& o = g.orbs[i]; copies(vrel(o.c, cam), o.r * 1.2f, [&](vec3 r, float) { Xf m = xfLook(V(0, 0, 0), g_moon ? 0.0f : o.yaw, 0); scaleXf(m, o.r); m.t = cam + r; f.inst[0][o.mesh].push_back(makeInst(m, o.tint, 0, 0, 0, g_moon ? 220.0f : 2.5f * o.r, g_moon ? -3.0f : 0.0f)); }); }
        if (g_moon) {   // moons: no lattice, a field of stars far off instead, the same every round
            const auto H = g.heavens(); { const vec3 q[6] = { H.giant, H.small_, H.ring, H.plane, H.core, H.sun }; const float w[6] = { H.rg, H.rs, (float)H.scheme, 0, 0, 0 }; for (int k = 0; k < 6; k++) { f.men[k][0] = q[k].x; f.men[k][1] = q[k].y; f.men[k][2] = q[k].z; f.men[k][3] = w[k]; } }   /* sky.frag paints the planets and the galaxy from these (blackout's slots, free here) */
            auto covered = [&](vec3 d) { if (dot(d, H.giant) > sqrtf(1 - H.rg * H.rg) || dot(d, H.small_) > sqrtf(1 - H.rs * H.rs)) return true; float dn = dot(d, H.ring); if (fabsf(dn) < 1e-3f) return false; float t = dot(H.giant, H.ring) / dn; if (t <= 0) return false; float rr = len(d * t - H.giant) / H.rg; return rr > 1.3f && rr < 2.15f; };   // no stars in front of a planet or its rings
            float D = far_ * .55f; u32 sr = 4242; for (int k = 0; k < 420; k++) { vec3 dir = norm(V(rnd01(sr) * 2 - 1, rnd01(sr) * 2 - 1, rnd01(sr) * 2 - 1)); float br = rnd01(sr); br = .25f + br * br * br * 1.6f; float tint = rnd01(sr);
                vec3 rel = dir * D; if (!visible(v, rel, 1) || covered(dir)) continue; float px = D * v.ty / (H_ * .5f); vec3 col = V(.85f + tint * .3f, .9f, 1.15f - tint * .3f) * br; disc(f.fx[0], v, rel, px * (br > 1 ? 1.4f : .9f), 2, col, 0); }
        } else {   // the lattice: the cube's edges, faint, so the wrap reads as a place
            vec3 c0 = vrel(V(0, 0, 0), cam); vec3 ax[3] = { V(L, 0, 0), V(0, L, 0), V(0, 0, L) };
            copies(c0, L * .9f, [&](vec3 r, float) { for (int k = 0; k < 3; k++) { const int S = 6; for (int s = 0; s < S; s++) { vec3 a = r + ax[k] * (s / (float)S), b = r + ax[k] * ((s + 1) / (float)S); float da = len(a), db = len(b); if (da < .5f || db < .5f) continue;
                float ea = fogCpu(v, da, 1.3f), eb = fogCpu(v, db, 1.3f), pa = da * v.ty / (H_ * .5f), pb = db * v.ty / (H_ * .5f); vec3 col = V(.55f, .42f, .85f); streak(f.fx[0], a, b, tmax(.03f, pa * .8f), tmax(.03f, pb * .8f), col * (ea * .5f), col * (eb * .5f)); } } });
        }
        g_far = far_;
        for (int i = 0; i < MAXP; i++) { const Player& p = g.pl[i]; if (!p.used || !p.alive || (i == (g_hideWho >= 0 ? g_hideWho : g.me) && hideMe)) continue; vec3 base = vrel(p.pos, cam);   // the same men as everywhere else, floating, one per copy
            for (int x = -n; x <= n; x++) for (int y = -n; y <= n; y++) for (int z = -n; z <= n; z++) { vec3 off = V(x * L, y * L, z * L), r = base + off; float d = len(r); if (d > far_ + 2 || !visible(v, r + V(0, .9f, 0), 2)) continue;
                vec3 fw = dirFrom(p.yaw, 0), rt = V(cosf(p.yaw), 0, sinf(p.yaw)), upb = V(0, 1, 0);
                if (g_moon) {   // stood on its moon: posed upright at the origin, then turned onto the body's own axes
                    upb = p.upV; rt = p.ori.x; fw = cross(upb, rt); Xf B; B.x = rt; B.y = upb; B.z = -fw; B.t = cam + r - upb * .9f;
                    Player q = p; q.pos = V(0, 0, 0); q.yaw = 0; q.pitch = asinf(clampf(dot(-p.ori.z, upb), -1, 1)); q.grounded = false; q.vel = V(dot(p.vel, rt), dot(p.vel, upb), dot(p.vel, B.z)); q.leanV = V(dot(p.leanV, rt), 0, dot(p.leanV, B.z)); if (!p.grounded) q.vel = q.leanV = V(0, q.vel.y, 0);
                    g_bodyXf = B; g_bodyXfOn = true; g_copyOff = off; body(f, 0, g.world, q, 0, 1, 1, (x | y | z) ? -1 : i, i); g_copyOff = V(0, 0, 0); g_bodyXfOn = false;
                } else { Player q = p; q.pos = cam + r - V(0, .9f, 0); q.grounded = false; q.vel = q.leanV = V(0, 0, 0); q.airF = 1; g_copyOff = off; body(f, 0, g.world, q, 0, 1, 1, (x | y | z) ? -1 : i, i); g_copyOff = V(0, 0, 0); }
                if (!g_moon) {   // the jetpack: two nozzles on the back between the shoulder blades, each with a glow and a flame blown out opposite the thrust
                    float e = fogCpu(v, d, 1.6f), px = d * v.ty / (H_ * .5f), th = len(p.thrustV), fl = (g_moon ? .05f : .2f) + th, ft; { static u32 fk; fk++; ft = ((fk * 2654435761u) >> 16 & 255) / 255.0f; }   // flicker
                    vec3 back = r - upb * .9f + upb * 1.18f - fw * .24f;
                    vec3 out = th > .05f ? p.thrustV * (-1 / th) : upb * -1.0f; out = norm(out * .7f - upb * .5f - fw * .2f);
                    for (int s = -1; s <= 1; s += 2) { vec3 nz = back + rt * (.09f * s);
                        disc(f.fx[0], v, nz, tmax(.06f, px * 1.2f), 0, V(1.3f, .75f, .35f) * (e * fl), 0);
                        float L = .18f + .55f * th * (.8f + .4f * ft);
                        streak(f.fx[0], nz, nz + out * L, tmax(.03f, px * .9f) * (.8f + .4f * ft), tmax(.01f, px * .3f), V(1.4f, .9f, .5f) * (e * fl), V(.9f, .25f, .05f) * (e * fl * .3f)); } } } }
        for (size_t i = 0; i < g.corpses.size(); i++) { const Corpse& c = g.corpses[i]; if (!c.rag.on) continue; Rag rr = c.rag; vec3 sh = cam + vrel(rr.p[0], cam) - rr.p[0]; for (int k = 0; k < RAG_N; k++) rr.p[k] = rr.p[k] + sh; ragBody(f, 0, rr, 0, tmax(0.0f, 1 - c.age / 30), c.pl.heat, 0, c.who); }
        for (size_t i = 0; i < g.gibs.size(); i++) { const Gib& q = g.gibs[i]; vec3 rel = vrel(q.p, cam); if (dot(rel, rel) > far_ * far_ || !visible(v, rel, .5f)) continue; gib(f, 0, q, cam + rel); }
        for (size_t i = 0; i < g.rails.size(); i++) { const Rail& rl = g.rails[i]; vec3 a = vrel(rl.a, cam); float t = rl.age / .9f, fade_ = (1 - t) * (1 - t); vec3 pc = playerCol(rl.owner);
            int segs = tmax(1, (int)(rl.len / 6)); for (int s = 0; s < segs; s++) { vec3 p0 = a + rl.d * (rl.len * s / segs), p1 = a + rl.d * (rl.len * (s + 1) / segs); float d0 = len(p0), d1 = len(p1); if (d0 < .3f && d1 < .3f) continue;
                float e0 = fogCpu(v, d0, 2.5f) * fade_, e1 = fogCpu(v, d1, 2.5f) * fade_, w0 = tmax(.03f, d0 * v.ty / (H_ * .5f) * .9f) + t * .25f, w1 = tmax(.03f, d1 * v.ty / (H_ * .5f) * .9f) + t * .25f;
                streak(f.fx[0], p0, p1, w0, w1, V(1.6f, 1.7f, 1.9f) * e0, V(1.6f, 1.7f, 1.9f) * e1); streak(f.fx[0], p0, p1, w0 * 5 + .2f, w1 * 5 + .2f, pc * (e0 * .4f), pc * (e1 * .4f)); } }
        for (size_t i = 0; i < g.flashes.size(); i++) { const Flash& q = g.flashes[i]; vec3 r = vrel(q.p, cam); float d = len(r), k = expf(-q.age * 14) * q.size; disc(f.fx[0], v, r, 1.0f + 2.5f * q.size, 0, V(1.3f, .9f, .5f) * (k * fogCpu(v, d, 3)), 0); }
        if (g_moon && !g.orbs.empty()) {   // the frisbees, everybody's shadow (so you can see how high things are), and pebbles, so you can see yourself move
            const Orb& o = g.orbs[0]; vec3 oc = vrel(o.c, cam); float R = o.r; auto hidden = [&](vec3 r, float up) { float d = len(r), b = dot(oc, r) / tmax(d, .01f); return b > 0 && d > b && dot(oc, oc) - b * b < (R - up) * (R - up); };   // behind the moon
            auto shade = [&](vec3 at, float rad, float al) { vec3 q = at - oc, u = norm(q); vec3 x = norm(cross(u, fabsf(u.y) < .9f ? V(0, 1, 0) : V(1, 0, 0))), y = cross(u, x), c = oc + u * (R + .045f); if (!visible(v, c, rad)) return; quad(f.fx[0], c - x * rad - y * rad, c + x * rad - y * rad, c + x * rad + y * rad, c - x * rad + y * rad, 0, V(0, 0, 0), al * fogCpu(v, len(c), 1)); };
            { u32 sr = g.roundSeed * 2654435761u + 99u; if (!sr) sr = 1; for (int i = 0; i < 1000; i++) { vec3 u = norm(V(rnd01(sr) * 2 - 1, rnd01(sr) * 2 - 1, rnd01(sr) * 2 - 1)); float s = rnd01(sr), yw = rnd01(sr) * 6.28f, sh = 2.0f + rnd01(sr) * .7f; s = .04f + s * s * s * .22f; vec3 r = oc + u * (R - s * .15f); if (len(r) > 60 || !visible(v, r, .4f) || hidden(r, .5f)) continue;
                Xf m; m.y = u; m.x = rotAxis(norm(cross(u, fabsf(u.y) < .9f ? V(0, 1, 0) : V(1, 0, 0))), u, yw); m.z = cross(m.x, m.y); scaleXf(m, s); m.t = cam + r; f.inst[0][M_ROCK0 + (i & 1)].push_back(makeInst(m, o.tint * sh * .85f, 0, 0, 0, 5, 0)); } }
            for (int i = 0; i < MAXP; i++) if (g.pl[i].used && g.pl[i].alive) { vec3 r = vrel(g.pl[i].pos, cam); float h = tmax(0.0f, len(r - oc) - R - .9f); if (!hidden(r, 1)) shade(r, .55f + h * .08f, .55f / (1 + h * .5f)); }
            for (size_t i = 0; i < g.discs.size(); i++) { const Disc& q = g.discs[i]; vec3 w = g.discAt(q), r = vrel(w, cam); float d = len(r); if (d > far_ || hidden(r, .3f)) continue; vec3 u = norm(r - oc), go = cross(q.n, u), pc = playerCol(q.owner);
                if (visible(v, r, .5f)) { Xf m; m.y = norm(u + q.n * .16f); m.x = norm(go - m.y * dot(go, m.y)); m.x = rotAxis(m.x, m.y, -q.age * 19); m.z = cross(m.x, m.y); scaleXf(m, 1.35f); m.t = cam + r; f.inst[0][M_DISC].push_back(discInst(m, q.owner)); shade(r, .24f, .45f); }
                float LT = tmin(5.0f,q.age * T(T_O_KSPEED)); vec3 a = r; float da = d; for (int s = 1; s <= 6; s++) { vec3 b = vrel(g.discAt(q, LT * s / 6), cam); float db = len(b); if (da > .5f && db > .5f && (visible(v, a, .6f) || visible(v, b, .6f))) {   // a ribbon of its colour, bending round the moon behind it
                    float k0 = 1 - (s - 1) / 6.0f, k1 = 1 - s / 6.0f, px = v.ty / (H_ * .5f), e = fogCpu(v, da, 1.5f) * .8f; streak(f.fx[0], a, b, tmax(.09f * k0, da * px * .6f), tmax(.09f * k1, db * px * .4f), pc * (e * k0 * k0), pc * (e * k1 * k1)); } a = b; da = db; } } }
        for (size_t i = 0; i < g.parts.size(); i++) { const Part& p = g.parts[i]; vec3 r = vrel(p.p, cam); float d = len(r); if (d > far_ || d < .15f) continue; float t = p.age / p.life, al = p.a * (1 - t) * fogCpu(v, d, 1.5f), s = tmax(p.size + p.grow * t * .5f, d * v.ty / (H_ * .5f) * .5f);
            if (p.add > 0) disc(f.fx[0], v, r, s, 2, p.col * al, 0); else disc(f.fx[0], v, r, s, 0, p.col * al, al); }
    }

    // first person: a hand closed round a bar that runs through h along `axis` (toward the thumb), the elbow somewhere toward `elbow`. Camera space, like everything in hands()
    static Xf grip(vec3 h, vec3 axis, vec3 elbow, float side) { Xf A; A.t = h; A.y = norm(axis); vec3 b = elbow - h; A.z = norm(b - A.y * dot(b, A.y)); A.x = cross(A.y, A.z) * side; return A; }
    void hands(FrameDesc& f, const Player& p, vec3 cam, float bobT, float bobA, float lagY, float lagP, float aimF, bool side) {
        if (g_cage || g_ring) return;   // panoptik, bullseye: nothing in your hands, nothing in the way
        if (g_fist) {   // punchbowl: your glove hovering at your right, or up in front of you when you block. Out on a punch, it's in the world instead
            if (p.fistS) return; const ViewDesc& v = f.view[0]; Xf C = { v.r, v.u, -v.f, cam }; Xf G = gloveXf(C, p.guardF, f.time); G.t = G.t + C.x * (sinf(bobT) * .02f * bobA - lagY * .4f) + C.y * (-fabsf(cosf(bobT)) * .022f * bobA + lagP * .35f);
            f.inst[2][M_GLOVE].push_back(gloveInst(G, g_handWho)); return; }
        if (g_bat) {   // freight: the bat in your hands. At rest it's up past your right ear; a swing whips it out in front and across to the left
            const ViewDesc& v = f.view[0]; Xf C = { v.r, v.u, -v.f, cam };
            float s = p.kickAnim > 0 ? 1 - p.kickAnim : 0, e = s * s * (3 - 2 * s); bool sw = p.kickAnim > 0;
            vec3 rest = norm(V(.42f, 1, .08f)), mid = norm(V(.05f, .12f, -1)), endD = norm(V(-1, -.12f, -.3f));   // camera space: x right, y up, -z ahead
            vec3 d = sw ? (e < .5f ? norm(mix(rest, mid, e * 2)) : norm(mix(mid, endD, e * 2 - 1))) : rest;
            vec3 o = sw ? (e < .5f ? mix(V(.34f, -.40f, -.56f), V(.12f, -.26f, -.46f), e * 2) : mix(V(.12f, -.26f, -.46f), V(-.22f, -.3f, -.40f), e * 2 - 1)) : V(.34f, -.40f, -.56f);
            o.x += sinf(bobT) * .012f * bobA - lagY * .25f; o.y += -fabsf(cosf(bobT)) * .014f * bobA + lagP * .2f;
            Xf G; G.z = d * -1.0f; vec3 ref = norm(V(.3f, .5f, .8f)); G.y = norm(cross(G.z, ref)); G.x = cross(G.y, G.z); G.t = o; Xf Wb = mul(C, G);
            f.inst[2][M_BAT].push_back(makeInst(Wb, GEAR, 0,p.heat, 0, 70, 0));
            for (int k = 0; k < 2; k++) f.inst[2][M_VARM].push_back(makeInst(mul(C, grip(mul(G, V(0, 0, k ? -.05f : -.145f)), d + V(0, 0, .45f), V(k ? .42f : -.20f, -.60f, .30f), k ? 1.0f : -1.0f)), HAND, 1, 0, 0, 60, 0));
            return; }
        if (g_disc) {   // moons: a frisbee held level by its rim. A throw is a backhand: the arm whips out to the right, and the next one comes up from below
            const ViewDesc& v = f.view[0]; Xf C = { v.r, v.u, -v.f, cam }; float s = p.kickAnim; bool show = s <= .55f; vec3 h, rest = V(.365f, -.325f, -.60f);
            if (!show) { float e = (1 - s) / .45f; e = 1 - (1 - e) * (1 - e); h = mix(V(-.02f, -.27f, -.58f), V(.46f, -.24f, -.60f), e); } else { float e = 1 - s / .55f; e = e * e * (3 - 2 * e); h = mix(V(.36f, -.74f, -.46f), rest, e); }
            h.x += sinf(bobT) * .012f * bobA - lagY * .25f; h.y += -fabsf(cosf(bobT)) * .014f * bobA + lagP * .2f;
            vec3 N = norm(V(.06f, 1, .30f)), in = V(-.86f, 0, -.50f); in = norm(in - N * dot(in, N)); if (show) { Xf D; D.y = N; D.x = in; D.z = cross(D.x, D.y); D.t = h + in * .132f; f.inst[2][M_DISC].push_back(discInst(mul(C, D), g_handWho)); }
            f.inst[2][M_VARM].push_back(makeInst(mul(C, grip(h, cross(N, in), V(.46f, -.72f, .12f), 1)), HAND, 1, 0, 0, 60, 0)); return; }
        if (p.weapon == W_KNIFE) {   // ctf's sniper: a throwing knife in the right fist, blade up. A throw whips the arm through; the next knife comes up from below
            const ViewDesc& v = f.view[0]; Xf C = { v.r, v.u, -v.f, cam }; float s = p.kickAnim; vec3 rest = V(.21f, -.22f, -.40f);
            vec3 o; bool show = true; if (s > .55f) { float e = (1 - s) / .45f; o = mix(V(.12f, -.12f, -.62f), V(.02f, -.42f, -.48f), e); show = false; } else { float e = 1 - s / .55f; e = e * e * (3 - 2 * e); o = mix(V(.25f, -.62f, -.30f), rest, e); }
            o.x += sinf(bobT) * .012f * bobA - lagY * .25f; o.y += -fabsf(cosf(bobT)) * .014f * bobA + lagP * .2f;
            vec3 d = norm(V(-.24f, 1, -.20f)); Xf G; G.z = d * -1.0f; vec3 ref = V(0, 1, 0); G.x = norm(cross(ref, G.z)); G.y = cross(G.z, G.x); G.t = o;
            if (show) f.inst[2][M_KNIFE].push_back(makeInst(mul(C, G), GEAR, 0, 0, 0, 70, 0));
            f.inst[2][M_VARM].push_back(makeInst(mul(C, grip(mul(G, V(0, 0, -.05f)), d + V(0, 0, .50f), V(.34f, -.62f, .40f), 1)), HAND, 1, 0, 0, 60, 0));
            return; }
        float scopeF = aimF * aimF * (3 - 2 * aimF); lagY *= 1 - .85f * scopeF; lagP *= 1 - .85f * scopeF; float kz = 1 - .6f * scopeF;
        const ViewDesc& v = f.view[0]; Xf C = { v.r, v.u, -v.f, cam }; bool rifle = g_rpg || g_gl || g_railgun || p.weapon == W_RIFLE || p.weapon == W_ROCKET || p.weapon == W_RAIL; float sw = p.switchT > .21f ? (0.42f - p.switchT) / .21f : p.switchT / .21f, rl = p.reloadT > 0 ? sinf(PI * clampf(1 - p.reloadT / WPN[p.weapon].reload, 0, 1)) : 0; sw = p.switchT > 0 ? sw : 0; rl = powf(rl, .35f);
        vec3 o = rifle ? mix(V(.200f, -.255f, -.46f), side ? V(.225f, -.215f, -.42f) : V(0, -.128f, -.40f), scopeF) : mix(p.weapon == W_MP5 ? V(.125f, -.165f, -.46f) : V(.110f, -.140f, -.42f), V(0, -.0675f, -.43f), scopeF); o.x += sinf(bobT) * .012f * bobA - lagY * .25f; o.y += -fabsf(cosf(bobT)) * .014f * bobA + lagP * .2f - sw * .25f - rl * (rifle ? .05f : -.015f); if (!rifle) o.z -= rl * .07f; o.z += p.kickAnim * p.kickAnim * (rifle ? .11f : .075f); o.y += p.kickAnim * p.kickAnim * (rifle || p.weapon == W_MP5 ? .01f : .03f);
        if (p.weapon == W_RIFLE && p.boltT > .12f && p.boltT < .7f) { float b = sinf((p.boltT - .12f) / .58f * PI) * (1 - scopeF); o = o + V(-.045f, .010f, -.13f) * b; }   // pushed out in front so the hand on the bolt is in view
        Xf G = xfLook(o, .03f * (1 - scopeF) * (rifle ? -1.0f : -1.0f) + lagY * .8f - rl * (rifle ? .22f : .50f), (rifle ? .015f : .01f) * (1 - scopeF) + p.kickAnim * p.kickAnim * (rifle ? .12f : p.weapon == W_MP5 ? .05f : .42f) * kz - sw * .9f + rl * (rifle ? .08f : .28f) + lagP * .5f); float roll = rl * (rifle ? -.35f : -.45f) + /* reloading, the gun is held up and turned to show its left side and the magazine */ (rifle && p.boltT > .12f && p.boltT < .7f ? sinf((p.boltT - .12f) / .58f * PI) * .14f : 0); G.x = rotAxis(G.x, G.z, roll); G.y = rotAxis(G.y, G.z, roll); Xf W = mul(C, G);
        GunKit k; gunKit(p, W, k, false); for (int i = 0; i < k.n; i++) f.inst[2][k.mesh[i]].push_back(makeInst(k.part[i], GEAR, 0, p.heat, 0, 70, 0));   // the pieces of the gun, then the hands sculpted round them
        f.inst[2][M_GUNR].push_back(makeInst(k.R, HAND, 1, 0, 0, 60, 0)); f.inst[2][k.support ? M_GUNP : M_GUNL].push_back(makeInst(k.L, HAND, 1, 0, 0, 60, 0));
    }
};
