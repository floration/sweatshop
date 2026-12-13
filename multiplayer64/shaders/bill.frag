#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
// A snowy pine, cut out of a flat card: a trunk and four stacked tiers, snow on the top of each tier.
// uv.xy runs -1..1 across and bottom to top, uv.z is a per-tree seed, c.rgb a tint, c.a how much snow.
layout(location=0) in vec3 uv; layout(location=1) in vec4 c; layout(location=2) in vec3 r;
layout(location=0) out vec4 o;
void main() {
    float x = uv.x, t = uv.y * 0.5 + 0.5, seed = uv.z;
    float px = floor(x * 14.0) / 14.0, pt = floor(t * 30.0) / 30.0;   // chunky pixels on the card itself
    bool trunk = pt < 0.16 && abs(px) < 0.09;
    float ft = (pt - 0.12) / 0.88, tiers = 4.0, k = fract(ft * tiers), w = (1.0 - ft) * (0.55 + 0.45 * (1.0 - k)) * 0.98;
    w += (hash(ivec3(int(pt * 30.0), int(seed * 97.0), 3)) - 0.5) * 0.08;
    bool leaf = ft > 0.0 && ft < 1.0 && abs(px) < w;
    if (!trunk && !leaf) discard;
    vec3 col; float snowy = 0.0;
    if (leaf) { snowy = smoothstep(0.55, 0.85, 1.0 - k) * c.a + step(0.93, ft) * c.a; float sh = 0.75 + 0.35 * (px * 0.5 + 0.5) + 0.15 * hash(ivec3(int(px * 14.0), int(pt * 30.0), 7));
        col = mix(vec3(0.060, 0.115, 0.085) * c.rgb, vec3(0.78, 0.83, 0.90), snowy) * sh; }
    else col = vec3(0.12, 0.09, 0.07);
    float d = length(r);
    if (thermal()) { o = vec4(vec3(mix(0.13 + 0.03 * snowy, 0.10, fogAmt(r, 1.0))), 1); return; }
    col *= 1.0 + v.env.y * 0.8;
    o = vec4(mix(col, skyCol(r / d), fogAmt(r, 1.0)), 1);
}
