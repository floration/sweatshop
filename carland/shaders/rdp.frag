#version 450
// Pass at the internal resolution (360 lines): the N64 RDP writing to a 16-bit framebuffer. The same pass as crabfox's
// and carpet's: ported from "Updated N64 RDP Dither + VI Post-Process" (godotshaders.com, MIT, an approximation of
// angrylion-rdp-plus). 5 bits per channel with the magic-square dither, then the VI's anti-dither reconstruction over
// 3x3 and the divot filter (median of left / centre / right).
layout(set=0, binding=0) uniform sampler2D scene;
layout(push_constant) uniform P { vec4 a; } pc;   // a.z: 1 = normal graphics
layout(location=0) out vec4 o;

const int MAGIC[16] = int[16](0,6,1,7, 4,2,5,3, 3,5,2,4, 7,1,6,0);
const int SHIFT = 3;                                   // 8 - 5 bits
const int MASK = 0xFF & ~((1 << SHIFT) - 1);
const int NOISE = (1 << SHIFT) - 1;
const int CLAMPT = 255 - (1 << SHIFT) + 1;

int median3(int a, int b, int c) { return max(min(a, b), min(max(a, b), c)); }

int ditherChannel(int c, int m) {
    int rounded = (c & MASK) + (1 << SHIFT);
    rounded = c > CLAMPT ? 255 : rounded;
    int replace = (m - (c & NOISE)) >> 31;
    return c + ((rounded - c) & replace);
}

ivec3 rgb8(ivec2 p) {
    ivec2 sz = textureSize(scene, 0);
    vec3 rgb = texelFetch(scene, clamp(p, ivec2(0), sz - 1), 0).rgb;
    return ivec3(clamp(rgb, 0.0, 1.0) * 255.0 + 0.5);
}

ivec3 dithered(ivec2 p) {
    ivec3 c8 = rgb8(p);
    int m = MAGIC[((p.y & 3) << 2) | (p.x & 3)];
    return ivec3(ditherChannel(c8.r, m), ditherChannel(c8.g, m), ditherChannel(c8.b, m));
}

ivec3 antiDither(ivec2 p, ivec3 mid8) {
    ivec3 baseQ = mid8 >> SHIFT;
    ivec3 acc = ivec3(0);
    for (int y = -1; y <= 1; y++)
        for (int x = -1; x <= 1; x++) {
            ivec3 nb = (x == 0 && y == 0) ? mid8 : dithered(p + ivec2(x, y));
            acc += clamp((nb >> SHIFT) - baseQ, ivec3(-1), ivec3(1));
        }
    return clamp((mid8 & ivec3(MASK)) + acc, ivec3(0), ivec3(255));
}

ivec3 quantized(ivec2 p) { return antiDither(p, dithered(p)); }

// GRAPHICS: NORMAL has no 16-bit framebuffer; this pass smooths the edges instead (FXAA, the short console version)
vec3 at(vec2 uv) { return textureLod(scene, uv, 0.0).rgb; }
float lum(vec3 c) { return dot(c, vec3(0.299, 0.587, 0.114)); }
vec3 smoothEdges() {
    vec2 t = 1.0 / vec2(textureSize(scene, 0)), uv = gl_FragCoord.xy * t;
    vec3 cm = at(uv); float m = lum(cm), nw = lum(at(uv + vec2(-0.5, -0.5) * t)), ne = lum(at(uv + vec2(0.5, -0.5) * t)), sw = lum(at(uv + vec2(-0.5, 0.5) * t)), se = lum(at(uv + vec2(0.5, 0.5) * t));
    float lo = min(m, min(min(nw, ne), min(sw, se))), hi = max(m, max(max(nw, ne), max(sw, se)));
    if (hi - lo < max(0.025, hi * 0.08)) return cm;
    vec2 d = vec2((sw + se) - (nw + ne), (nw + sw) - (ne + se));
    float k = 1.0 / (min(abs(d.x), abs(d.y)) + max((nw + ne + sw + se) * 0.03125, 0.0078125)); d = clamp(d * k, vec2(-8.0), vec2(8.0)) * t;
    vec3 a = 0.5 * (at(uv - d / 6.0) + at(uv + d / 6.0)), b = a * 0.5 + 0.25 * (at(uv - d * 0.5) + at(uv + d * 0.5)); float l = lum(b);
    return l < lo || l > hi ? a : b;
}

void main() {
    if (pc.a.z > 0.5) { o = vec4(smoothEdges(), 1.0); return; }
    ivec2 p = ivec2(gl_FragCoord.xy);
    ivec3 m = quantized(p);
    ivec3 l = quantized(p + ivec2(-1, 0));
    ivec3 r = quantized(p + ivec2(1, 0));
    m = ivec3(median3(l.r, m.r, r.r), median3(l.g, m.g, r.g), median3(l.b, m.b, r.b));
    o = vec4(vec3(m) / 255.0, 1.0);
}
