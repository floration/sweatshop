#version 450
#extension GL_GOOGLE_include_directive : require
// Sharp and blurred picture together, and slightly stronger colors, like a photo of a model
#include "common.glsl"
#include "lens.glsl"
layout(location = 0) out vec4 o;
void main() {
    vec3 c = texelFetch(sharpTex, ivec2(gl_FragCoord.xy), 0).rgb; if (u.dof.y <= 0.0) { o = vec4(c, 1); return; }
    vec2 size = vec2(textureSize(softTex, 0)), p = gl_FragCoord.xy * 0.5; vec4 s = vec4(0);
    for (int i = 0; i < 4; i++) { vec2 e = vec2(i & 1, i >> 1) - 0.5; vec4 t = texture(softTex, clamp(p + e, vec2(0.5), size - 0.5) / size); s += vec4(lin(t.rgb), t.a) * 0.25; }
    c = enc(mix(lin(c), s.rgb, s.a)); float g = dot(c, vec3(0.3, 0.59, 0.11)); o = vec4(clamp(g + (c - g) * 1.10, 0.0, 1.0), 1);
}
