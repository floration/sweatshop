// common.glsl - what every shader shares: buffers, the frame constants and the shapes of the solid things.
// World units are grid cells: x right, y up, 384 x 216.
#define GW 384
#define GH 216
#define NN (GW * GH)
#define PV 0.25              // area one particle stands for
struct P { vec2 x, v; vec4 C, b, K; float r, z, seed, ang; uint mat; float wet, age, pad; };
struct E { vec2 x, v; vec4 K; uint mat; float z, seed, pad; };
struct Q { vec4 rect, a, col, b; };
layout(std140, binding = 0) uniform UB {
  vec4 grav;                 // gx, gy, substep dt, time
  vec4 tool;                 // x, y, radius, kind
  vec4 toolv;                // vx, vy, strength, frame dt
  vec4 view;                 // where the box sits in the window, pixels
  vec4 res;                  // window w, h, ui scale, backdrop
  ivec4 cnt;                 // particles, things, floor open, flags
  vec4 mats[252];            // 36 materials x 7
  vec4 things[96];           // 32 things x 3
} U;
#ifndef ACC
#define ACC readonly
#endif
layout(std430, binding = 1) ACC buffer B1 { P ps[]; };
layout(std430, binding = 2) ACC buffer B2 { int gi[]; };       // mass, momentum x y, volume
layout(std430, binding = 3) ACC buffer B3 { vec4 gv[]; };      // velocity, fullness, mass
layout(std430, binding = 4) ACC buffer B4 { vec4 sol[]; };     // distance to solid, its velocity
layout(std430, binding = 5) ACC buffer B5 { float wal[]; };    // hand-drawn walls
layout(std430, binding = 6) ACC buffer B6 { int mi[]; };       // per frame splat, 12 numbers a node
layout(std430, binding = 7) ACC buffer B7 { vec4 mf[]; };      // [0] color+temp [1] wet,relief,volume,chi [2] groups [3] groups blurred [4] outside field, chi [5] field [6] potential
layout(std430, binding = 8) ACC buffer B8 { int st[]; };
layout(std430, binding = 9) readonly buffer B9 { E em[]; };
layout(std430, binding = 10) readonly buffer B10 { Q uq[]; };
layout(push_constant) uniform PC { ivec4 i; vec4 f; } pc;

#define MA(m) U.mats[(m) * 7u]
#define MB(m) U.mats[(m) * 7u + 1u]
#define MC(m) U.mats[(m) * 7u + 2u]
#define MD(m) U.mats[(m) * 7u + 3u]
#define ML(m) U.mats[(m) * 7u + 4u]
#define MM(m) U.mats[(m) * 7u + 5u]
#define MG(m) U.mats[(m) * 7u + 6u]
// the substances that turn into something else; same order as in app.h
#define SNOW 16u
#define FLOUR 17u
#define FIZZ 19u
#define BOOM 20u
#define SUGAR 21u
#define GLOW 22u
#define CONFETTI 27u
#define CORN 30u
#define COAL 31u
#define POPPED 32u
#define FIRE 33u
#define FROTH 34u
#define CARAMEL 35u
// Beads, pebbles and other big grains are one particle each, with a real radius.
float brad(uint m, float seed) { vec4 g = MG(m); return g.x * (1.0 + g.y * (seed * 2.0 - 1.0)); }

float seg(vec2 p, vec2 a, vec2 b, float r) { vec2 d = b - a; return length(p - a - d * clamp(dot(p - a, d) / dot(d, d), 0.0, 1.0)) - r; }
float rbox(vec2 p, vec2 h, float r) { vec2 q = abs(p) - h + r; return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r; }
float smin(float a, float b, float k) { float h = max(k - abs(a - b), 0.0) / k; return min(a, b) - h * h * k * 0.25; }
float star5(vec2 p, float r, float rf) {
  const vec2 k1 = vec2(0.809016994375, -0.587785252292), k2 = vec2(-k1.x, k1.y);
  p.x = abs(p.x); p -= 2.0 * max(dot(k1, p), 0.0) * k1; p -= 2.0 * max(dot(k2, p), 0.0) * k2; p.x = abs(p.x); p.y -= r;
  vec2 ba = rf * vec2(-k1.y, k1.x) - vec2(0, 1); float h = clamp(dot(p, ba) / dot(ba, ba), 0.0, r);
  return length(p - ba * h) * sign(p.y * ba.x - p.x * ba.y);
}
// Cross sections of the things you can put in the box, at size 1.
float shape(int t, vec2 p) {
  vec2 q = vec2(abs(p.x), p.y);
  if (t == 0) return length(p) - 1.0;                                    // the poking finger
  if (t == 1) return length(p) - 13.0;                                   // ball
  if (t == 2) return rbox(p, vec2(15.0, 9.0), 3.0);                      // block
  if (t == 3) return min(seg(q, vec2(15.0, 17.0), vec2(12.0, -15.0), 2.2), seg(q, vec2(0.0, -15.0), vec2(12.0, -15.0), 2.2)); // cup
  if (t == 4) { vec2 c = p - vec2(0.0, 9.0); return (c.y < 0.0 ? abs(length(c) - 20.0) : length(vec2(abs(c.x) - 20.0, c.y))) - 2.2; } // bowl
  if (t == 5) {                                                          // duck
    float d = smin(length(p - vec2(-1.0, -6.0)) - 11.5, length(p - vec2(-9.0, -5.0)) - 8.0, 5.0); d = smin(d, length(p - vec2(6.0, -6.0)) - 10.0, 5.0);
    d = smin(d, length(p - vec2(8.0, 10.0)) - 8.2, 4.0); d = smin(d, seg(p, vec2(-13.0, 0.0), vec2(-19.0, 6.0), 2.3), 4.0); return min(d, seg(p, vec2(15.0, 9.0), vec2(19.5, 8.0), 2.3)); }
  if (t == 6) return min(seg(q, vec2(19.0, 13.0), vec2(5.6, -3.0), 1.9), seg(q, vec2(5.6, -3.0), vec2(5.6, -13.0), 1.9)); // funnel
  if (t == 7) return seg(p, vec2(-28.0, 0.0), vec2(28.0, 0.0), 2.3);     // shelf
  if (t == 8) return min(length(p) - 4.5, min(seg(p, vec2(-18.0, 0.0), vec2(18.0, 0.0), 2.1), seg(p, vec2(0.0, -18.0), vec2(0.0, 18.0), 2.1))); // mixer
  if (t == 9) return star5(p, 15.0, 0.5) - 2.0;                          // star
  if (t == 10) { float d = seg(p, vec2(0.0, -36.0), vec2(0.0, 30.0), 2.6); d = smin(d, seg(q, vec2(0.0, 30.0), vec2(11.0, 23.0), 1.9), 2.0); d = smin(d, seg(q, vec2(0.0, 9.0), vec2(20.0, -1.0), 1.9), 2.0); return smin(d, seg(q, vec2(0.0, -14.0), vec2(30.0, -28.0), 1.9), 2.0); } // fountain
  if (t == 11) return rbox(p, vec2(13.0, 5.0), 1.2);                     // magnet
  if (t == 12) return min(rbox(p - vec2(0.0, 4.0), vec2(7.0, 3.6), 2.0), rbox(p, vec2(3.6, 4.0), 1.0)); // tap
  return rbox(p, vec2(20.0, 3.0), 1.5);                                  // hot plate
}
vec2 toLocal(int k, vec2 p, float back) { vec4 a = U.things[k * 3], b = U.things[k * 3 + 1]; vec2 q = p - (a.xy - b.xy * back); float g = a.z - b.z * back, c = cos(g), s = sin(g); return vec2(c * q.x + s * q.y, -s * q.x + c * q.y) / b.w; }
float thing(int k, vec2 p, float back) { return shape(int(U.things[k * 3].w), toLocal(k, p, back)) * U.things[k * 3 + 1].w; }
float boxd(vec2 p) { return min(min(p.x - 2.0, float(GW) - 3.0 - p.x), min(U.cnt.z != 0 ? 99.0 : p.y - 2.0, float(GH) - 3.0 - p.y)); }
float h1(float n) { return fract(sin(n * 127.1) * 43758.5453); }
