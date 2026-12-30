layout(std430, set = 0, binding = 0) readonly buffer B {
    mat4 vp; vec4 cam, right, up, fg, bg, misc;      // misc: time, attention, width, height
    vec4 eyeP[4], eyeD[4];                           // eyeP.w: cosine of the cone, eyeD.w: how strong
    vec4 shC[8], shU[8], shV[8];                     // w of U and V: half sizes
    mat4 head[2]; vec4 gaze[4]; ivec4 cnt;           // cnt: sheets, eyes
    vec4 frame;                                      // the drawn frame on screen, in pixels; in the desert: middle of the view and its focal length
    vec4 fwd, tab, paw, card[4], cardX[4];           // the desert's view; the table (see table.frag)
} g;
#ifdef WIDE
layout(push_constant) uniform P { ivec4 i; vec4 f; vec4 h; } pc;
#else
layout(push_constant) uniform P { ivec4 i; vec4 f; } pc;
#endif

float h1(vec3 p) { p = fract(p * vec3(0.1031, 0.1030, 0.0973)); p += dot(p, p.yxz + 33.33); return fract((p.x + p.y) * p.z); }
vec2 h2(vec2 p) { vec3 a = fract(vec3(p.xyx) * vec3(0.1031, 0.1030, 0.0973)); a += dot(a, a.yzx + 33.33); return fract((a.xx + a.yz) * a.zy); }
vec3 h3(vec3 p) { p = fract(p * vec3(0.1031, 0.1030, 0.0973)); p += dot(p, p.yxz + 33.33); return fract((p.xxy + p.yxx) * p.zyx); }
float vnoise(vec3 p) {
    vec3 i = floor(p), f = fract(p); f = f * f * (3 - 2 * f);
    return mix(mix(mix(h1(i), h1(i + vec3(1,0,0)), f.x), mix(h1(i + vec3(0,1,0)), h1(i + vec3(1,1,0)), f.x), f.y),
               mix(mix(h1(i + vec3(0,0,1)), h1(i + vec3(1,0,1)), f.x), mix(h1(i + vec3(0,1,1)), h1(i + vec3(1,1,1)), f.x), f.y), f.z);
}
// ink blots on paper: p in cells, amount 0..1. Returns the distance to the nearest blot's rim (negative inside)
float blots(vec2 p, float amount, float seed) {
    p += (vec2(vnoise(vec3(p * 1.7, seed)), vnoise(vec3(p * 1.7, seed + 9.0))) - 0.5) * 0.55;
    vec2 c = floor(p); float d = 9;
    for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) {
        vec2 k = c + vec2(x, y), r = h2(k + seed * 17.0), s = h2(k * 1.3 + seed * 5.0 + 40.0); if (s.x > amount * 1.15) continue;
        d = min(d, length(p - k - 0.15 - 0.7 * r) - (0.10 + 0.42 * amount * (0.35 + 0.65 * s.y)));
    }
    return d;
}
#ifdef FRAG
// the same as ink, but the width of a pixel comes from the paper, because blots jump from cell to cell
float blotInk(float d, vec2 p) { float w = max(0.5 * (length(dFdx(p)) + length(dFdy(p))), 1e-5); return clamp(0.5 - d / w, 0.0, 1.0); }
float inkAA(float d) { float w = max(fwidth(d), 1e-5); return clamp(0.5 - d / w, 0.0, 1.0); }
#endif
