#version 450
#extension GL_GOOGLE_include_directive : enable
// Texture (greyscale detail) x surface colour x light, then fog towards whatever the sky is doing in that direction.
// Kinds: 0 lit, 1 plain (billboards: the light around it, no direction), 2 glowing (shines by itself, colour / 3),
//        3 far mountains (alpha = haze), 4 snow (alpha = how much of the sun reaches it). For 0..2 alpha scales the fog.
// Alpha out is how much a pixel glows (see bloom.frag).
#include "sky.glsl"
layout(set = 0, binding = 0) uniform sampler2DArray tex;
layout(push_constant) uniform PC { mat4 vp; vec4 fog; vec4 cam; vec4 extra; } pc;
layout(location = 0) in vec2 uv;
layout(location = 1) flat in uvec2 lk;
layout(location = 2) in vec4 col;
layout(location = 3) in vec3 rel;
layout(location = 4) in vec3 nrm;
layout(location = 0) out vec4 o;
void main() {
    uint kind = lk.y; float dist = length(rel); vec3 dir = rel / max(dist, 1e-4);
    vec3 c = texture(tex, vec3(uv, float(lk.x))).rgb * col.rgb; float glow = 0.0, fogA = kind >= 3u ? 1.0 : col.a;
    if (kind == 2u) {
        c *= 3.0; float m = max(c.r, max(c.g, c.b)); glow = clamp(m - 0.55, 0.0, 1.0) * mix(0.35, 0.85, g.amb.w); fogA *= 0.55;   // lights carry through the haze
    } else {
        vec3 n = normalize(nrm + vec3(0.0, 1e-4, 0.0)), L;
        float vis = kind == 4u ? col.a : 1.0;
        if (kind == 1u) L = (g.amb.rgb * 0.92 + g.keyCol.rgb * 0.45 + g.aur.rgb) / vec3(0.739, 0.785, 0.897);
        else {
            float wave = 0.75 + 0.25 * sin(g.misc.x * 0.6 + (rel.x + pc.cam.x) * 0.03 + (rel.z + pc.cam.z) * 0.021);
            L = g.amb.rgb * (0.55 + 0.45 * (0.5 + 0.5 * n.y)) + g.keyCol.rgb * max(dot(n, g.key.xyz), 0.0) * vis + g.aur.rgb * (0.35 + 0.65 * max(n.y, 0.0)) * wave;
        }
        if (kind != 3u) {
            for (int i = 0; i < int(g.misc.z); i++) {
                vec3 v = g.lp[i].xyz - rel; float r = g.lp[i].w, d2 = dot(v, v); if (d2 > r * r) continue;
                float d = sqrt(d2), a = 1.0 - d / r; L += g.lc[i].rgb * (a * a * (kind == 1u ? 0.7 : 0.35 + 0.65 * max(dot(n, v / max(d, 1e-3)), 0.0)));
            }
            // the lamp on your helmet
            float cone = smoothstep(0.80, 0.975, dot(dir, g.camF.xyz)), reach = 1.0 / (1.0 + dist * dist / 900.0);
            L += vec3(1.0, 0.93, 0.80) * g.aur.w * cone * reach * smoothstep(0.7, 3.0, dist) * (kind == 1u ? 0.5 : 0.45 + 0.55 * abs(dot(n, dir)));
        }
        if (kind == 4u) L *= 1.08;
        c *= L;
        // snow glitters where the light catches it
        if (kind == 4u && dist < 40.0) { vec3 w = floor((rel + pc.cam.xyz) * 14.0); float s = hash12(w.xz + floor(dot(dir, vec3(31.0, 17.0, 23.0)))); if (s > 0.9965) { float k = (1.0 - dist / 40.0) * vis; c += g.keyCol.rgb * k * 1.1 + g.aur.rgb * k; } }
    }
    vec3 fc = hazeCol(dir) + g.sunCol.rgb * 0.22 * exp(-acos(clamp(dot(dir, g.sun.xyz), -1.0, 1.0)) * 4.5) * smoothstep(-3.0, 0.5, g.sun.w);
    float d = dist * pc.fog.w, f = kind == 3u ? col.a : (1.0 - exp(-d * d)) * fogA;
    c = mix(c, fc, f); c += (hash12(gl_FragCoord.xy + fract(g.misc.x) * 61.0) - 0.5) / 220.0;
    o = vec4(clamp(c, 0.0, 1.0), glow * (1.0 - f * 0.5));
}
