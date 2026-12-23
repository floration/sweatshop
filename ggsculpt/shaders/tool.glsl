// tool.glsl - one movement of a tool, and the shape the tool has. Shared by the pass that finds the bricks and the one that works them.
struct Op {
    vec4 pos;   // where it touches (mm), w: how far it moved to get there
    vec4 nrm;   // the surface it touches, w: how deep it goes (mm)
    vec4 dir;   // which way it moves, w: distance between teeth
    vec4 axis;  // from the tip to the handle, w: reach: nothing further away than this is touched
    vec4 side;  // across the tool, w: how round its edges are
    vec4 dim;   // half sizes across, along, up; w: depth of teeth or relief
    vec4 p0;    // share pushed aside, hardest thing it can cut, drag marks, raggedness (mm)
    vec4 p1;    // strength, grit (mm), finish it leaves, softness of the edge
    vec4 col;   // color, amount
    vec4 drag;  // for moving clay: how far, w: turn or squeeze
    ivec4 id;   // kind, shape, material, seed
    ivec4 fl;   // flags, pattern, coat, glaze
    ivec4 b0, b1; // bricks to look at
};
layout(std430, binding = 7) readonly buffer B7 { Op ops[]; };
layout(std430, binding = 8) buffer B8 { uint argE[4]; uint argN[4]; uint nE; uint nN; uint stVol; uint stArea; uint stSolid; uint stCount; uint stWet; uint pad8; uint sums[16]; uint list[]; };
layout(push_constant) uniform PC { int op, mode, x0, y0, z0, x1, y1, z1; } pc;
const int F_SPIN = 1, F_GROW = 2, F_CUT = 4, F_NEAR = 8, F_BUMPY = 16, F_ALL = 32, F_AWAY = 64;
const int K_ADD = 1, K_CUT = 2, K_WARP = 3, K_SMOOTH = 4, K_FLAT = 5, K_ABRADE = 6, K_COAT = 7, K_MELT = 8, K_REINIT = 9, K_DRY = 10, K_FIRE = 11, K_SLUMP = 12, K_GFLOW = 13, K_ERODE = 14, K_DETACH = 15, K_CRACK = 16, K_RINSE = 17, K_HEIGHT = 18;
// For loose sand that has slid: how high every column of it stood, and how high it stands now (mm). See Piece::settle.
layout(std430, binding = 21) readonly buffer B21 { vec2 hts[]; };
vec2 heightAt(Op o, vec2 xz) {
    vec2 q = (xz - U.org.xz) / o.dim.x - .5; ivec2 n = ivec2(o.dim.yz), i = ivec2(floor(q)); vec2 f = q - vec2(i); ivec2 a = clamp(i, ivec2(0), n - 1), b = clamp(i + 1, ivec2(0), n - 1);
    return mix(mix(hts[a.x + n.x * a.y], hts[b.x + n.x * a.y], f.x), mix(hts[a.x + n.x * b.y], hts[b.x + n.x * b.y], f.x), f.y);
}
const uint MAXL = 49152u;

float sdBox(vec3 p, vec3 b, float r) { r = min(r, min(b.x, min(b.y, b.z)) * .99); vec3 q = abs(p) - b + r; return length(max(q, 0.0)) + min(max(q.x, max(q.y, q.z)), 0.0) - r; }
float sdEll(vec3 p, vec3 r) { float k0 = length(p / r), k1 = length(p / (r * r)); return k0 < 1e-4 ? -min(r.x, min(r.y, r.z)) : k0 * (k0 - 1.0) / k1; }
float sdCyl(vec3 p, float r, float h, float e) { e = min(e, min(r, h) * .99); vec2 d = vec2(length(p.xy) - r, abs(p.z) - h) + e; return min(max(d.x, d.y), 0.0) + length(max(d, 0.0)) - e; }
float sdRCone(vec3 p, float r1, float r2, float h) { vec2 q = vec2(length(p.xy), p.z); float b = clamp((r1 - r2) / h, -.999, .999), a = sqrt(1.0 - b * b), k = dot(q, vec2(-b, a)); if (k < 0.0) return length(q) - r1; if (k > a * h) return length(q - vec2(0, h)) - r2; return dot(q, vec2(a, b)) - r1; }
float sdFrustum(vec3 p, float r1, float r2, float h) { // r1 at the bottom, r2 on top, h half height
    vec2 q = vec2(length(p.xy), p.z), k1 = vec2(r2, h), k2 = vec2(r2 - r1, 2.0 * h), ca = vec2(q.x - min(q.x, q.y < 0.0 ? r1 : r2), abs(q.y) - h), cb = q - k1 + k2 * clamp(dot(k1 - q, k2) / dot(k2, k2), 0.0, 1.0); return (cb.x < 0.0 && ca.y < 0.0 ? -1.0 : 1.0) * sqrt(min(dot(ca, ca), dot(cb, cb)));
}
// Reliefs for stamps and rollers: height 0 to 1 at a place given in stamp sizes
float relief(int k, vec2 u) {
    float r = length(u), a = atan(u.y, u.x);
    if (k == 0) return .5 + .5 * sin((u.x + u.y) * 14.0) * smoothstep(1.0, .8, abs(u.y));                       // rope
    if (k == 1) { vec2 q = vec2(abs(u.x), u.y); float w = .62 * sqrt(max(0.0, 1.0 - u.y * u.y)) * (1.0 - .25 * u.y); float vein = min(abs(q.x), abs(fract((q.y + q.x * .9) * 4.0) - .5) * .22); return smoothstep(0.0, .06, w - q.x) * (.55 + .45 * smoothstep(0.0, .05, vein)); } // leaf
    if (k == 2) { vec2 q = u * 3.0, c = floor(q); bool o = mod(c.x + c.y, 2.0) < .5; q = fract(q) - .5; float t = o ? q.x : q.y, s = o ? q.y : q.x; return sqrt(max(0.0, 1.0 - 4.0 * t * t)) * (.6 + .4 * cos(s * 3.14)); } // basket
    if (k == 3) { float p = .5 + .5 * cos(a * 8.0); return max(smoothstep(.28, .2, r), smoothstep(.0, .3, p * smoothstep(1.0, .75, r) - smoothstep(.3, .22, r)) * (.5 + .5 * p)); } // rosette
    if (k == 4) { vec2 q = u * 3.5; q.x += mod(floor(q.y), 2.0) * .5; vec2 f = fract(q) - vec2(.5, 0.0); return smoothstep(.62, .5, length(f)) * (1.0 - .6 * length(f)); } // scales
    if (k == 5) { vec2 q = u * 3.0; q.x *= 1.1547; q.y += mod(floor(q.x), 2.0) * .5; q = abs(fract(q) - .5); return smoothstep(0.0, .12, abs(max(q.x * 1.5 + q.y, q.y * 2.0) - 1.0)); } // honeycomb
    if (k == 6) return .5 + .25 * sin(u.x * 44.0) * sign(sin(u.y * 44.0)) + .25 * sin(u.y * 44.0);                 // cloth
    if (k == 7) return smoothstep(1.0, .9, r) * (.5 + .5 * sin(r * 26.0 - a));                                       // spiral
    float s = cos(a * 5.0) * .3 + .62; return smoothstep(0.0, .1, s - r);                                             // star
}
// With the wheel turning, every place on the ring passes the tool, so the ring is folded onto the tool's own side
vec3 fold(Op o, vec3 p) { if ((o.fl.x & F_SPIN) == 0) return p; float r = length(p.xz), t = length(o.pos.xz); vec2 d = t > 1e-3 ? o.pos.xz / t : vec2(0, 1); return vec3(d.x * r, p.y, d.y * r); }
vec3 toolSpace(Op o, vec3 p) {
    vec3 q = p - o.pos.xyz; q -= o.dir.xyz * clamp(dot(q, o.dir.xyz), -o.pos.w, 0.0); q += o.nrm.xyz * o.nrm.w;
    return vec3(dot(q, o.side.xyz), dot(q, cross(o.axis.xyz, o.side.xyz)), dot(q, o.axis.xyz));
}
// Distance to the tool in mm, negative inside it. Its tip is at height 0.
float toolSD(Op o, vec3 p) {
    p = fold(o, p); vec3 l = toolSpace(o, p), h = o.dim.xyz; float r = o.side.w, d; int s = o.id.y;
    if (o.dim.w > 0.0 && s == 1 && o.fl.y < 0) { float t = abs(fract(l.x / o.dir.w) - .5) * 2.0; l.z -= t * o.dim.w; }
    if (o.dim.w > 0.0 && o.fl.y >= 0) { vec2 uv = l.xy / h.xy; if (o.pos.w > 0.0 || o.p1.w > 1.5) uv = vec2(l.x, dot(p, o.dir.xyz)) / h.x; l.z += relief(o.fl.y, uv) * o.dim.w - o.dim.w; }
    vec3 c = l - vec3(0, 0, h.z);
    if (s == 0) d = sdEll(c, h);
    else if (s == 1) d = sdBox(c, h, r);
    else if (s == 2) d = sdCyl(c, h.x, h.z, r);
    else if (s == 3) { float t = atan(h.x, 2.0 * h.z); d = max(length(l.xy) * cos(t) - (l.z - r) * sin(t) - r, l.z - 2.0 * h.z); }
    else if (s == 4) { float t = atan(h.x, 2.0 * h.z); d = max(max(abs(l.x) * cos(t) - (l.z - r) * sin(t) - r, abs(l.y) - h.y), l.z - 2.0 * h.z); }
    else if (s == 5) d = sdCyl(c.yzx, h.z, h.x, r);
    else if (s == 6) d = sdFrustum(c, h.x, h.y, h.z);
    else if (s == 7) d = -l.z;
    else if (s == 8) d = max(abs(l.z) - h.z, length(l.xy) - o.axis.w);
    else if (s == 9) d = sdRCone(l, h.x, h.y, 2.0 * h.z);
    else if (s == 10) d = sdEll(c, h) + (fbm(p * (1.6 / h.x) + float(o.id.w), 5) - .5) * h.x * .5;
    else if (s == 11) { ivec3 id; vec3 w = (vec3(vnoise(p * .23), vnoise(p * .23 + 31.0), vnoise(p * .23 + 67.0)) - .5) * 1.6; float b = brickwork(p + w, id), bx = sdBox(c, h, r); d = max(bx, -max(b, -1.0) * .6 - .6 + (hash1(id) - .5) * 1.1 * step(0.0, b) - max(0.0, -bx - 2.5)); /* open joints only near the outside */ d = max(d, sdBox(c, h, r) + clamp(1.0 - b * .9, 0.0, 1.0) * 2.2); }
    else { vec2 q = vec2(length(c.xy) - h.x, c.z); d = length(q) - h.y; }                                            // ring
    if (o.p0.z > 0.0) d += (vnoise(vec3(l.x / max(.35, U.org.w * 2.0), 3.7, float(o.id.w) * .1)) - .5) * o.p0.z;
    if (o.p0.w > 0.0) d += (fbm(p * (.5 / max(o.p0.w, .15)) + float(o.id.w % 97), 4) - .5) * o.p0.w * 2.0;
    return d;
}
