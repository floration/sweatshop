#version 450
#extension GL_GOOGLE_include_directive : enable
#define NO_DEEP
#include "passes.glsl"
// a.x 0: what is bright, and in alpha where the sky is seen (T0 the scene, T1 its depth)   1: half as large (T0)   2: the sun's rays between things (T0)
layout(location=0) out vec4 o;
void main() {
    vec2 uv = gl_FragCoord.xy*q.size.xy, px = q.size.zw;
    if (q.a.x > 1.5) {
        vec2 step_ = (q.b.xy - uv)*0.92/24.0;
        float s = 0.0, w = 1.0, all = 0.0, j = ign(gl_FragCoord.xy + q.now.z*5.588238);
        for (int i = 0; i < 24; i++) {
            vec2 t = uv + step_*(float(i) + j);
            vec2 e = smoothstep(vec2(0.0), vec2(0.04), t)*smoothstep(vec2(1.0), vec2(0.96), t);
            s += textureLod(T0, clamp(t, 0.0, 1.0), 0.0).a*w*e.x*e.y;
            all += w;
            w *= 0.955;
        }
        o = vec4(s/all);
        return;
    }
    vec4 s = vec4(0);
    for (int i = 0; i < 4; i++) {
        vec2 t = uv + (vec2(i&1, i>>1)*2.0 - 1.0)*px;
        vec4 c = min(textureLod(T0, t, 0.0), vec4(6.0));
        if (q.a.x < 0.5) {
            float m = max(c.r, max(c.g, c.b)), d = textureLod(T1, t, 0.0).r;
            c.rgb = max(c.rgb, vec3(0));
            c.rgb = c.rgb*c.rgb*smoothstep(0.62, 1.15, m)/(1.0 + 0.35*m); // small very bright dots would flicker
            c.a = d <= 0.0 ? smoothstep(0.25, 0.85, m) : 0.0;
        }
        s += c*0.25;
    }
    o = s;
}
