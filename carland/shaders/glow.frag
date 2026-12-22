#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
// Blended effects: m 0..127 is an additive glow of strength m/16, m 128..255 is lit smoke/dust with alpha (m-128)/127.
layout(location=0) in vec3 rel; layout(location=1) in vec3 n; layout(location=2) in vec3 wp; layout(location=3) in vec3 c; layout(location=4) flat in int mat; layout(location=5) in vec4 sp;layout(location=0) out vec4 o;
void main() {
    float d = length(rel);
    float f = 1.0 - exp(-pow(d / v.fogCol.w, 1.6)); f = max(f, smoothstep(v.ground.w * 0.78, v.ground.w, d));
    if (mat < 128) {
        o = vec4(c * (float(mat) / 16.0) * (1.0 - f), 0.0);
    } else {
        // smoke: c.r carries the alpha (it interpolates, so puffs fade at the rim), c.g the grey level, c.b a warm tint
        // max: at a multisampled rim these come out a hair under zero, and a power of that is NaN, which the bloom blows up into a white blob
        vec3 g = pow(max(c, vec3(0.0)), vec3(1.0 / 2.2));
        float s = clamp(c.r, 0.0, 1.0), a = s * s * (3.0 - 2.0 * s) * float(mat - 128) / 127.0;   // soft all the way out, so the puff's eight corners never show
        vec3 tint = mix(vec3(g.g), vec3(0.75, 0.6, 0.42) * g.g * 1.3, g.b);
        vec3 light = v.sunCol.rgb * 0.14 + mix(v.fogCol.rgb, v.skyTop.rgb, 0.5) * v.sun.w * 0.7 + vec3(0.03);   // it isn't shadowed, so keep it dim enough not to glow in the shade
        vec3 col = mix(tint * light, horizonCol(rel / max(d, 1e-3)), f);
        o = vec4(col * a, a);
    }
}
