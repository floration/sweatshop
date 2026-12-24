#version 460
// Light in the air: marches from the eye to what it sees and asks the shadow map at every step. This is where the sun shafts come from.
#include "common.glsl"
layout(set = 1, binding = 0) uniform sampler2D depthT;
layout(location = 0) in vec2 uv; layout(location = 0) out vec4 o;
float lit(vec3 p) { for (int c = 0; c < 2; c++) { vec4 h = S.sh[c] * vec4(p, 1); vec2 t = h.xy * 0.5 + 0.5; if (all(greaterThan(t, vec2(0.004))) && all(lessThan(t, vec2(0.996))) && h.z < 1) return texture(shadowT, vec3((t.x + c) * 0.5, t.y, h.z - 0.0006)); } return 0.6; }
void main() {
    float z = texelFetch(depthT, ivec2(gl_FragCoord.xy) * 2, 0).r; vec4 h = S.ivp * vec4(uv * 2 - 1, max(z, 1e-6), 1); vec3 e = h.xyz / h.w - S.cam.xyz; float L = min(length(e), 420.0); vec3 d = normalize(e);
    int N = int(S.wind.w); float j = ign(gl_FragCoord.xy), T = 1; vec3 I0 = vec3(0); float mu = dot(d, S.sunD.xyz), g = 0.72, ph = (1 - g * g) / pow(1 + g * g - 2 * g * mu, 1.5) * 0.30 + 0.20; float prev = 0;
    for (int i = 0; i < N; i++) {
        float f = (i + j) / N, t = L * f * f; f = (i + 1.0) / N; float ds = L * f * f - prev; prev = L * f * f; vec3 p = S.cam.xyz + d * t; float hgt = p.y - S.misc.w; float den = S.fogC.a * (0.25 + 1.0 * exp(-max(hgt, 0) / 16.0)) * (t < 60 ? 0.65 + 0.7 * noise(p * 0.22 + vec3(S.cam.w * 0.12, 0, 0)) : 1.0);
        float a = 1 - exp(-den * ds); I0 += T * a * (S.fogC.rgb + S.sunC.rgb * (lit(p) * ph)); T *= 1 - a;
    }
    o = vec4(I0, T);
}
