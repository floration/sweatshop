#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
// puts the clouds over the picture and smooths it with the frames before. pc.m.x: which old frame, pc.m.y: 0 for a fresh start
layout(location = 0) in vec2 vUv;
layout(location = 0) out vec4 oC;
vec3 squeeze(vec3 c) { return c / (1 + max(c.r, max(c.g, c.b))); }
vec3 expand(vec3 c) { return c / max(1 - max(c.r, max(c.g, c.b)), 1e-3); }
vec4 cloudAt(ivec2 p, float z) { // the sample of the four around whose depth is most like ours
    vec2 h = (vec2(p) + .5) * .5 - .5;
    ivec2 b = ivec2(floor(h)), lim = textureSize(tCloud, 0) - 1;
    vec2 f = h - vec2(b);
    vec4 s = vec4(0);
    float w = 0;
    for (int i = 0; i < 4; i++) {
        ivec2 o = ivec2(i & 1, i >> 1), q = clamp(b + o, ivec2(0), lim);
        float d = texelFetch(tDepth, q * 2, 0).r, k = ((o.x == 1 ? f.x : 1 - f.x) * (o.y == 1 ? f.y : 1 - f.y) + .01) / (.02 + abs(d - z) / max(max(d, z), 1e-7));
        s += texelFetch(tCloud, q, 0) * k; w += k;
    }
    return s / w;
}
void main() {
    ivec2 p = ivec2(gl_FragCoord.xy), lim = textureSize(tScene, 0) - 1;
    float z = texelFetch(tDepth, p, 0).r;
    vec4 s = texelFetch(tScene, p, 0), cl = cloudAt(p, z);
    vec3 cur = squeeze(max(s.rgb * cl.a + cl.rgb, 0.0));
    if (pc.m.y < .5) { oC = vec4(expand(cur), 1); return; }
    vec3 m1 = vec3(0), m2 = vec3(0);
    float zn = z;
    for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) {
        ivec2 q = clamp(p + ivec2(x, y), ivec2(0), lim);
        vec3 c = squeeze(max(texelFetch(tScene, q, 0).rgb * cl.a + cl.rgb, 0.0));
        m1 += c; m2 += c * c;
        zn = max(zn, texelFetch(tDepth, q, 0).r);
    }
    m1 /= 9.0;
    vec3 sd = sqrt(max(m2 / 9.0 - m1 * m1, 0.0));
    vec2 q = vUv * 2 - 1;
    vec3 v = FR.F.xyz + FR.R.xyz * q.x * FR.R.w - FR.U.xyz * q.y * FR.U.w;
    vec3 rel = v * (zn > 0 ? .1 / zn : 1e6);
    vec4 o = FR.pvp * vec4(rel + FR.dcam.xyz, 1);
    vec2 uv = s.a < .25 ? vUv : o.xy / o.w * .5 + .5; // what you sit in does not move across the screen
    if (uv.x < 0 || uv.y < 0 || uv.x > 1 || uv.y > 1 || o.w <= 0) { oC = vec4(expand(cur), 1); return; }
    vec3 h = squeeze(max(textureLod(tHist[int(pc.m.x)], uv, 0).rgb, 0.0));
    float g = 1.25;
    h = clamp(h, m1 - sd * g, m1 + sd * g);
    oC = vec4(expand(mix(h, cur, s.a < .75 ? .28 : .10)), 1);
}
