#version 460
#extension GL_GOOGLE_include_directive : require
#define FRAG
#include "common.glsl"
layout(location = 0) in vec3 vP;
layout(location = 1) in vec3 vN;
layout(location = 2) in vec3 vW;
layout(location = 3) in vec2 vC;
layout(location = 0) out vec4 o;
// A photocopied face: full ink in the dark, blots in between, nothing in the light.
void main() {
    vec3 n = normalize(vN), v = normalize(g.cam.xyz - vW);
    if (pc.i.x == 1) { if (dot(n, v) > 0.0) discard; o = g.fg; return; }
    vec3 l = normalize(g.right.xyz * -0.62 + g.up.xyz * 0.62 + v * 0.62);
    float light = dot(n, l), rough = vnoise(vP * 13.0) * 0.6 + vnoise(vP * 31.0) * 0.4 - 0.5;
    float dark = 0.30 - light * 0.62 + vC.x * 1.15 + rough * 0.34;
    // blots, fixed to the skin
    vec3 q = vP * 23.0, c = floor(q); float d = 9.0;
    for (int z = -1; z <= 1; z++) for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) { vec3 k = c + vec3(x, y, z), r = h3(k); d = min(d, length(q - k - r) - 0.55 * r.x); }
    float solid = 0.36 - dark, mid = max(d * 0.35 + 0.02, 0.22 - dark - 0.12 * vnoise(vP * 4.0));
    float ink = max(inkAA(solid), inkAA(mid));
    if (vC.y > 0.5 && length(vec3(abs(vP.x), vP.yz) - vec3(0.255, 0.02, 0.575)) < 0.1475) {
        // the eye: empty, with a pupil that follows
        vec2 e = vP.xy - vec2(sign(vP.x) * 0.255, 0.02) - pc.f.yz * 0.085; float r = length(e);
        ink = max(inkAA(r - 0.036), inkAA(abs(r - 0.064) - 0.007));
    }
    if (vC.y > 0.5) {
        // the rims of the lids are drawn, not shaded: a heavy line above, a light one below
        vec3 e = vec3(abs(vP.x), vP.yz) - vec3(0.255, 0.02, 0.575); float s = e.y + e.x * 0.10, x = e.x + 0.005, top = 0.048 - 3.0 * x * x, low = -0.060 + 2.6 * x * x;
        if (length(e) < 0.19 && e.z > 0.02 && abs(x) < 0.150) {
            if ((s > top || s < low) && s > -0.068 && s < 0.050) ink = 0.0;
            float t = smoothstep(0.150, 0.110, abs(x)); ink = max(ink, max(inkAA(abs(s - top) - 0.012 * t + 0.002), inkAA(abs(s - low) - 0.0065 * t + 0.002)));
        }
    }
    o = mix(g.bg, g.fg, ink);
}
