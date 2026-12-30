#version 450
#include "common.glsl"
layout(location = 0) in vec2 vUv;
layout(location = 1) in float vFog;
layout(location = 2) flat in uvec2 vId;
layout(location = 0) out vec4 o;
layout(set = 0, binding = 1, std430) readonly buffer Spr { uint pal[256]; uint px[]; } S;   // every view at 128, 64 and 32 pixels, a byte each. pal[0] is how many views

vec3 texel(ivec2 t, int n, uint lod) {   // black where he isn't
    if (any(lessThan(t, ivec2(0))) || any(greaterThanEqual(t, ivec2(n)))) return vec3(0.0);
    uint at = S.pal[0] * (lod == 0u ? 0u : lod == 1u ? 16384u : 20480u) + (vId.x * uint(n) + uint(t.y)) * uint(n) + uint(t.x);
    uint i = S.px[at >> 2] >> ((at & 3u) * 8u) & 255u, c = i == 0u ? 0u : S.pal[i];
    return vec3(c & 255u, c >> 8 & 255u, c >> 16 & 255u) / 255.0;
}
float cloth(vec3 rgb) { return smoothstep(0.30, 0.42, (rgb.r - rgb.b) / max(rgb.r, 0.02)) * step(rgb.b, rgb.g + 0.05) * smoothstep(0.12, 0.2, rgb.r); }

void main() {
    uint lod = vId.y & 3u;
    int n = 128 >> lod;
    ivec2 t = ivec2(floor(vUv * float(n)));
    if (any(lessThan(t, ivec2(0))) || any(greaterThanEqual(t, ivec2(n)))) discard;
    uint at = S.pal[0] * (lod == 0u ? 0u : lod == 1u ? 16384u : 20480u) + (vId.x * uint(n) + uint(t.y)) * uint(n) + uint(t.x);
    uint i = S.px[at >> 2] >> ((at & 3u) * 8u) & 255u;
    if (i == 0u) discard;
    uint c = S.pal[i];
    vec3 rgb = vec3(c & 255u, c >> 8 & 255u, c >> 16 & 255u) / 255.0;
    // the tracking suit: the orange cloth is dyed blue. Skin has far less color in it and stays
    if (U.cloud.z > 0.5) {
        float dye = cloth(rgb);
        // squashed clay is wet and full of pale highlights: reddish ones with orange cloth around them are cloth too. His face and soles have none around them
        if ((vId.y & 8u) != 0u && dye < 1.0 && rgb.r > rgb.g * 1.05) {
            float near1 = 0.0; for (int y = -2; y <= 2; y++) for (int x = -2; x <= 2; x++) near1 += step(0.9, cloth(texel(t + ivec2(x, y), n, lod)));
            dye = max(dye, smoothstep(3.0, 7.0, near1));
        }
        float l = dot(rgb, vec3(0.45, 0.45, 0.10));
        rgb = mix(rgb, l * vec3(0.42, 0.76, 1.22), dye);
    }
    // the light of the place he is in
    rgb = mix(vec3(dot(rgb, vec3(0.30, 0.55, 0.15))), rgb, U.him.w) * U.him.rgb;
    o = vec4(psx(mix(rgb, U.fogCol.rgb, vFog), gl_FragCoord.xy), 1.0);
}
