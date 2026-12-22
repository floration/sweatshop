#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec2 ndc;
layout(location = 0) out vec4 o;
void main() {
    View v = views[pc.view]; float t = v.cam.w; int kind = int(v.misc.z + 0.5);
    vec3 d = normalize(v.fwd.xyz + v.right.xyz * ndc.x * v.right.w - v.up.xyz * ndc.y * v.up.w); vec3 c = v.fog.rgb;
    if (kind == 1) { // the Landing: nothing, with other people's doors standing ajar in it
        float n = vnoise3(d * 3.0 + vec3(0.0, t * 0.02, 0.0)) * 0.6 + vnoise3(d * 7.0 - vec3(t * 0.03)) * 0.4;
        c = mix(vec3(0.004, 0.005, 0.009), vec3(0.020, 0.028, 0.036), smoothstep(0.35, 0.8, n));
        for (int L = 0; L < 2; L++) {
            float s = L == 0 ? 9.0 : 17.0; vec2 a = vec2(atan(d.x, -d.z) / 6.2831853 * s * 2.0, d.y * s * 0.62); vec2 id = floor(a), f = fract(a) - 0.5; float h = hash21(id + float(L) * 31.0);
            if (h > 0.83) { vec2 q = f - (vec2(hash21(id + 5.0), hash21(id + 8.0)) - 0.5) * 0.4; float w = 0.035 + 0.02 * sin(t * 0.2 + h * 40.0); vec2 r = abs(q) / vec2(max(w, 0.004), 0.16);
                float g = exp(-dot(q, q) * 90.0); vec3 tint = h > 0.97 ? vec3(0.9, 0.08, 0.05) : vec3(1.0, 0.62, 0.28); float br = (L == 0 ? 0.55 : 0.25) * (1.0 - 0.5 * abs(d.y));
                if (max(r.x, r.y) < 1.0) c += tint * br; c += tint * g * 0.03; } }
    } else if (kind == 2) { // the Under
        float n = vnoise3(vec3(d.xz / (abs(d.y) + 0.25) * 1.6 + t * 0.03, t * 0.04)); c = mix(v.fog.rgb, v.fog.rgb * 0.35, clamp(d.y * 1.6, 0.0, 1.0)); c *= 0.8 + 0.4 * n;
        vec2 a = vec2(atan(d.x, -d.z) * 3.0, d.y * 9.0 - 3.6); float lid = abs(a.y - 0.3 * cos(a.x * 1.2)); if (abs(a.x) < 1.25 && d.y > 0.2) c *= 1.0 - 0.7 * smoothstep(0.10, 0.0, lid); // something asleep up there
    } else if (kind == 3) { // outside
        float h = clamp(d.y, 0.0, 1.0); c = mix(vec3(1.0, 0.62, 0.36), vec3(0.28, 0.42, 0.62), pow(h, 0.55)); c += vec3(1.0, 0.7, 0.35) * pow(max(dot(d, normalize(vec3(1.0, 0.14, 0.1))), 0.0), 40.0);
        c = mix(c, vec3(1.0, 0.8, 0.65), 0.35 * smoothstep(0.5, 0.8, vnoise(d.xz / (h + 0.12) * 0.9 + t * 0.01)) * smoothstep(0.0, 0.2, d.y));
    }
    o = vec4(c, 1.0);
}
