#version 460
// glow.frag - light scattered inside the lens: the bright parts of a very small copy of the whole picture, spread wide.
#include "photo.glsl"
layout(binding = 27) uniform sampler2D src;
layout(location = 0) out vec4 o;
void main() {
    const vec2 S = vec2(textureSize(src, 0)), p = gl_FragCoord.xy; vec3 a = vec3(0); float w = 0.0;
    for (int i = 0; i < 160; i++) { const vec2 q = spiral(i, 160); const float k = exp(-dot(q, q) * 3.5); const vec2 at = p + q * 0.10 * S.x; if (any(lessThan(at, vec2(0))) || any(greaterThan(at, S))) continue; const vec3 c = textureLod(src, at / S, 0.0).rgb; a += k * (max(c - 0.45, vec3(0)) * 1.2 + 0.12 * c); w += k; }
    o = vec4(a / max(w, 1e-4), 1);
}
