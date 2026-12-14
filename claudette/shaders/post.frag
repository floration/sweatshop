#version 450
// Ink outlines from depth (second difference of 1/z, so flat floors never get lines), a gentle grade,
// vignette, and an ordered dither down to 5 bits a channel for the chunky look.
layout(set=0,binding=0) uniform sampler2D img;
layout(push_constant) uniform P { vec4 a; vec4 b; vec4 c; vec4 d; } p;   // a: W H time fade   b: outline dither vignette saturation   c: flash rgb, amount   d: iris x y r, -
layout(location=0) out vec4 o;
float wAt(ivec2 q) { ivec2 m = ivec2(p.a.xy) - 1; float z = texelFetch(img, clamp(q, ivec2(0), m), 0).a; return 1.0 / max(z, 0.05); }
void main() {
    ivec2 px = ivec2(gl_FragCoord.xy);
    vec4 s = texelFetch(img, px, 0); vec3 col = s.rgb;
    float w = wAt(px), wl = wAt(px + ivec2(-1, 0)), wr = wAt(px + ivec2(1, 0)), wu = wAt(px + ivec2(0, -1)), wd = wAt(px + ivec2(0, 1));
    float e = (max(0.0, -(wl + wr - 2.0 * w)) + max(0.0, -(wu + wd - 2.0 * w))) / w;
    float edge = smoothstep(0.12, 0.35, e) * p.b.x;
    col *= 1.0 - 0.55 * edge;
    // grade
    float l = dot(col, vec3(0.299, 0.587, 0.114)); col = mix(vec3(l), col, p.b.w);
    col = col / (1.0 + max(col - 0.85, 0.0) * 0.8);
    vec2 uv = gl_FragCoord.xy / p.a.xy; vec2 dv = uv - 0.5; col *= 1.0 - p.b.z * dot(dv, dv) * 1.6;
    col = mix(col, p.c.rgb, p.c.a);
    // iris wipe (hole transitions)
    if (p.d.z < 2.0) { vec2 q = (gl_FragCoord.xy - p.d.xy * p.a.xy) / p.a.y; if (length(q) > p.d.z) col = vec3(0.04, 0.03, 0.06); }
    col *= 1.0 - p.a.w;
    if (p.b.y > 0.5) {
        const float bayer[16] = float[16](0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5);
        float th = (bayer[(px.y & 3) * 4 + (px.x & 3)] + 0.5) / 16.0 - 0.5;
        col = floor(clamp(col, 0.0, 1.0) * 31.0 + 0.5 + th) / 31.0;
    }
    o = vec4(clamp(col, 0.0, 1.0), 1.0);
}
