#version 450
#extension GL_EXT_samplerless_texture_functions : require
// the little window's glass: the helmet camera's wide picture bent like a fisheye does it, and the snow of a bad TV signal while the window changes cameras
layout(set = 0, binding = 0) uniform texture2D pic;
layout(push_constant) uniform P {
    vec4 rect;   // the window in pixels: left, top, width, height
    vec4 lens;   // tan of half the angle across and up in pic, half the angle across in the window (radians), 1 when pic is to be shown
    vec4 tv;     // how much snow, time
} A;
layout(location = 0) out vec4 o;

float h(uvec2 q, uint s) { uint x = q.x * 73856093u ^ q.y * 19349663u ^ s * 83492791u; x ^= x >> 13; x *= 0x5bd1e995u; x ^= x >> 15; return float(x & 0xffffu) / 65535.0; }

void main() {
    vec2 at = gl_FragCoord.xy - A.rect.xy;
    uint tick = uint(A.tv.y * 30.0), row = uint(at.y);
    float snow = A.tv.x, tear = snow * (h(uvec2(row / 5u, 3u), tick) - 0.5) * 46.0 * step(0.45, h(uvec2(row / 9u, 7u), tick));
    vec4 c = vec4(0.0);
    if (A.lens.w > 0.5) {
        vec2 p = (at + vec2(tear, 0.0) - A.rect.zw * 0.5) / (A.rect.z * 0.5);
        float r = length(p), a = r * A.lens.z;
        c = vec4(0.02, 0.02, 0.03, 1.0);
        if (a < 1.45) {
            vec2 q = r > 1e-4 ? p / r * tan(a) / A.lens.xy : vec2(0.0);
            if (all(lessThan(abs(q), vec2(1.0)))) { ivec2 n = textureSize(pic, 0); c.rgb = texelFetch(pic, clamp(ivec2((q * 0.5 + 0.5) * vec2(n)), ivec2(0), n - 1), 0).rgb * (1.0 - 0.45 * smoothstep(0.75, 1.15, r)); }
        }
    }
    if (snow > 0.0) {
        float g = h(uvec2(at), tick), band = 0.75 + 0.25 * sin(at.y * 0.16 - A.tv.y * 40.0), k = step(h(uvec2(at) + 91u, tick + 5u), snow * 1.1);
        vec3 s = vec3(floor(g * g * band * 15.0 + 0.5) / 15.0) * vec3(0.94, 0.98, 1.0);
        c = c.a > 0.5 ? vec4(mix(c.rgb, s, k), 1.0) : vec4(s, k);
    }
    o = c;
}
