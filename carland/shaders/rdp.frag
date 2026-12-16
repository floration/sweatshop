#version 450
// Pass at the internal resolution (360 lines): the N64 RDP writing to a 16-bit framebuffer. The same pass as crabfox's
// and carpet's: ported from "Updated N64 RDP Dither + VI Post-Process" (godotshaders.com, MIT, an approximation of
// angrylion-rdp-plus). 5 bits per channel with the magic-square dither, then the VI's anti-dither reconstruction over
// 3x3 and the divot filter (median of left / centre / right).
layout(set=0, binding=0) uniform sampler2D scene;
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

void main() {
    ivec2 p = ivec2(gl_FragCoord.xy);
    ivec3 m = quantized(p);
    ivec3 l = quantized(p + ivec2(-1, 0));
    ivec3 r = quantized(p + ivec2(1, 0));
    m = ivec3(median3(l.r, m.r, r.r), median3(l.g, m.g, r.g), median3(l.b, m.b, r.b));
    o = vec4(vec3(m) / 255.0, 1.0);
}
