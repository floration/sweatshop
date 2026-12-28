#version 450
#include "common.glsl"
layout(location = 0) in vec2 vNdc;
layout(location = 0) out vec4 o;

float h21(vec2 t) {
    uvec2 q = uvec2(ivec2(t) + 32768);
    uint h = q.x * 73856093u ^ q.y * 19349663u; h ^= h >> 13; h *= 0x5bd1e995u; h ^= h >> 15;
    return float(h & 0xffffu) / 65535.0;
}

void main() {
    vec3 d = normalize(U.camF.xyz + U.camR.xyz * (vNdc.x * U.camR.w) - U.camU.xyz * (vNdc.y * U.camU.w));
    float y = d.y;
    vec3 c = mix(U.skyHor.rgb, U.skyTop.rgb, pow(clamp(y, 0.0, 1.0), 0.55));
    // banded gradient, the way a 15-bit palette would draw it
    float s = max(dot(d, U.sun.xyz), 0.0);
    c += U.sunCol.rgb * (pow(s, 12.0) * 0.25 + pow(s, 400.0) * 1.5);
    if (s > 0.9985) c = mix(c, vec3(1.0, 0.97, 0.85), 0.9);
    // stars at night
    if (U.skyHor.w > 0.3 && y > 0.05) {
        vec2 sp = floor(vec2(atan(d.x, d.z) * 180.0, y * 160.0));
        float st = h21(sp);
        if (st > 0.996) c += vec3(0.7) * U.skyHor.w * (st - 0.996) * 250.0;
    }
    if (U.mist.x > 0.0) c = mix(U.fogCol.rgb, mix(U.skyHor.rgb, U.skyTop.rgb, clamp(y, 0.0, 1.0)) + U.sunCol.rgb * pow(s, 9.0) * 0.16, smoothstep(0.0, 0.75, y)); else
    c = mix(U.fogCol.rgb, c, smoothstep(-0.12, 0.06, y));
    o = vec4(psx(c, gl_FragCoord.xy), 1.0);
}
