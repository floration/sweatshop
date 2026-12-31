#version 450
#extension GL_GOOGLE_include_directive : require
// Sharp and blurred picture together, and slightly stronger colors, like a photo of a model. Hot air and deep water push the finished picture around a little
#include "common.glsl"
#include "lens.glsl"
layout(location = 0) out vec4 o;
void main() {
    vec2 full = vec2(textureSize(sharpTex, 0)), push = vec2(0); float hot = isAt(VOLCANO) ? 1.0 : isAt(DESERT) ? 0.8 * smoothstep(0.55, 0.95, u.skyC.w) * (1.0 - u.wx.z) : 0.0; bool deep = isAt(REEF); if (u.camF.w < 0.5 && u.sh.z > 0.0) { if (abs(u.mood.w - 5.0) < 0.5) hot = 1.0; if (abs(u.mood.w - 6.0) < 0.5) deep = true; } float dim = u.sh.z > 0.0 && u.camF.w < 0.5 ? 1.0 - 0.42 * smoothstep(0.42, 1.05, length((gl_FragCoord.xy / full - 0.5) * vec2(1.55, 1.30))) : 1.0;      // on the slides it gets darker toward the corners
    if (hot > 0.01 || deep) {
        float z = depthAt(gl_FragCoord.xy), t = u.cam.w; vec2 q = gl_FragCoord.xy / full.y; vec2 a = texture(fx, vec3(q * vec2(2.3, 1.1) + vec2(0.0, t * (deep ? 0.03 : 0.16)), 0.0)).rg + texture(fx, vec3(q.yx * vec2(1.7, 2.9) + vec2(t * (deep ? -0.025 : 0.11), 0.03 * t), 0.0)).gr - 1.0;
        push = a * vec2(1.0, 0.6) * full.y * (deep ? 0.0016 * smoothstep(3.0, 12.0, z) : 0.0024 * hot * smoothstep(9.0, 34.0, z) * smoothstep(400.0, 120.0, z)); if (depthAt(clamp(gl_FragCoord.xy + push, vec2(0.5), full - 0.5)) < z * 0.7) push = vec2(0);      // never drags in what stands in front
    }
    vec2 at = clamp(gl_FragCoord.xy + push, vec2(0.5), full - 0.5); vec3 c = push == vec2(0) ? texelFetch(sharpTex, ivec2(gl_FragCoord.xy), 0).rgb : textureLod(sharpTex, at / full, 0.0).rgb; if (u.dof.y <= 0.0) { o = vec4(c * dim, 1); return; }
    vec2 size = vec2(textureSize(softTex, 0)), p = at * 0.5; vec4 s = vec4(0);
    for (int i = 0; i < 4; i++) { vec2 e = vec2(i & 1, i >> 1) - 0.5; vec4 t = texture(softTex, clamp(p + e, vec2(0.5), size - 0.5) / size); s += vec4(lin(t.rgb), t.a) * 0.25; }
    c = enc(mix(lin(c), s.rgb, s.a)); float g = dot(c, vec3(0.3, 0.59, 0.11)); o = vec4(clamp(g + (c - g) * 1.10, 0.0, 1.0) * dim, 1);
}
