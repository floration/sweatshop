#version 450
#include "common.glsl"
layout(location = 0) in vec2 vUv;
layout(location = 1) in float vFog;
layout(location = 2) flat in uvec2 vId;
layout(location = 0) out vec4 o;
layout(set = 0, binding = 1, std430) readonly buffer Spr { uint pal[256]; uint px[]; } S;   // every view at 128, 64 and 32 pixels, a byte each. pal[0] is how many views

void main() {
    int n = 128 >> vId.y;
    ivec2 t = ivec2(floor(vUv * float(n)));
    if (any(lessThan(t, ivec2(0))) || any(greaterThanEqual(t, ivec2(n)))) discard;
    uint at = S.pal[0] * (vId.y == 0u ? 0u : vId.y == 1u ? 16384u : 20480u) + (vId.x * uint(n) + uint(t.y)) * uint(n) + uint(t.x);
    uint i = S.px[at >> 2] >> ((at & 3u) * 8u) & 255u;
    if (i == 0u) discard;
    uint c = S.pal[i];
    vec3 rgb = vec3(c & 255u, c >> 8 & 255u, c >> 16 & 255u) / 255.0;
    // the tracking suit: the orange cloth is dyed blue. Skin has far less color in it and stays
    if (U.cloud.z > 0.5) {
        float dye = smoothstep(0.30, 0.42, (rgb.r - rgb.b) / max(rgb.r, 0.02)) * step(rgb.b, rgb.g + 0.05) * smoothstep(0.12, 0.2, rgb.r);
        float l = dot(rgb, vec3(0.45, 0.45, 0.10));
        rgb = mix(rgb, l * vec3(0.42, 0.76, 1.22), dye);
    }
    o = vec4(psx(mix(rgb, U.fogCol.rgb, vFog), gl_FragCoord.xy), 1.0);
}
