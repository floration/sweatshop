#version 450
// Exposure, bloom, a radial speed blur, filmic tone map and a warm console-era grade.
layout(set=0,binding=0) uniform sampler2D img;
layout(set=0,binding=1) uniform sampler2D b0;
layout(set=0,binding=2) uniform sampler2D b1;
layout(set=0,binding=3) uniform sampler2D b2;
layout(set=0,binding=4) uniform sampler2D b3;
layout(push_constant) uniform P { vec4 a; vec4 b; vec4 c; vec4 d; } p;   // a: W H time fade   b: exposure bloom vignette saturation   c: flash rgb, amount   d: speed blur
layout(location=0) out vec4 o;
// goochie's base palette, 39 inks
const int NPAL = 39;
const vec3 PAL[39] = vec3[39](
    vec3(166,136,74), vec3(144,108,48), vec3(130,83,55), vec3(131,71,61), vec3(102,53,46),
    vec3(86,41,35), vec3(97,38,56), vec3(70,51,44), vec3(50,50,48), vec3(62,64,85),
    vec3(56,45,53), vec3(50,59,66), vec3(31,45,54), vec3(20,31,37), vec3(11,16,22),
    vec3(36,82,115), vec3(78,116,153), vec3(94,126,139), vec3(121,138,146), vec3(135,158,163),
    vec3(227,221,209), vec3(189,187,174), vec3(175,158,148), vec3(144,124,117), vec3(162,159,126),
    vec3(150,147,114), vec3(120,115,93), vec3(105,99,83), vec3(79,73,59), vec3(33,37,40),
    vec3(89,92,85), vec3(75,78,79), vec3(87,86,42), vec3(103,95,48), vec3(114,114,52),
    vec3(115,128,75), vec3(95,123,83), vec3(59,109,98), vec3(50,83,74));
vec3 aces(vec3 x) { const float A = 2.51, B = 0.03, C = 2.43, D = 0.59, E = 0.14; return clamp((x * (A * x + B)) / (x * (C * x + D) + E), 0.0, 1.0); }
vec3 tent(sampler2D s, vec2 uv) {
    vec2 t = 1.0 / vec2(textureSize(s, 0));
    return (texture(s, uv + vec2(-t.x, -t.y) * 0.5).rgb + texture(s, uv + vec2(t.x, -t.y) * 0.5).rgb + texture(s, uv + vec2(-t.x, t.y) * 0.5).rgb + texture(s, uv + vec2(t.x, t.y) * 0.5).rgb) * 0.25;
}
void main() {
    ivec2 px = ivec2(gl_FragCoord.xy); vec2 uv = gl_FragCoord.xy / p.a.xy; ivec2 mx = ivec2(p.a.xy) - 1;
    vec3 col = texelFetch(img, px, 0).rgb;
    if (p.d.x > 0.001) {   // speed blur: smear toward the centre, more at the edges
        vec2 dv = uv - vec2(0.5, 0.45); float k = p.d.x * smoothstep(0.08, 0.6, length(dv));
        vec3 acc = col; float w = 1.0;
        for (int i = 1; i < 8; i++) { vec2 q = uv - dv * k * float(i) * 0.03; acc += texelFetch(img, clamp(ivec2(q * p.a.xy), ivec2(0), mx), 0).rgb; w += 1.0; }
        col = acc / w;
    }
    col *= p.b.x;
    vec3 bl = tent(b0, uv) * 0.35 + tent(b1, uv) * 0.45 + tent(b2, uv) * 0.6 + tent(b3, uv) * 0.8;
    col += bl * p.b.y;
    col = aces(col);
    // grade: a touch of contrast, warm highlights, cool shadows
    float l = dot(col, vec3(0.299, 0.587, 0.114)); col = mix(vec3(l), col, p.b.w);
    col = col * col * (3.0 - 2.0 * col) * 0.25 + col * 0.75;
    if (p.d.z < 0.5) {   // the retro look only: normal graphics keep their true colours
        col *= mix(vec3(0.82, 0.98, 1.08), vec3(1.1, 0.98, 0.84), smoothstep(0.08, 0.7, l));   // noir: teal shadows, amber light
        col = max(col - 0.012, 0.0) * 1.012;                                                     // crush the blacks a touch
    }
    vec2 dv = uv - 0.5; col *= 1.0 - p.b.z * dot(dv, dv) * 1.6;
    col = mix(col, p.c.rgb, p.c.a);
    col *= 1.0 - p.a.w;
    col = pow(clamp(col, 0.0, 1.0), vec3(1.0 / 2.2));
    if (p.d.z > 0.5) col += (fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715)))) - 0.5) / 255.0;   // under one step of noise, so skies don't band
    if (p.d.y > 0.001) {   // the base palette: every pixel is printed in the nearest two of its inks, ordered-dithered between them
        float bd = 1e9, bd2 = 1e9; vec3 c1 = col, c2 = col;
        for (int i = 0; i < NPAL; i++) { vec3 q = PAL[i] / 255.0; vec3 e = (col - q) * vec3(0.30, 0.59, 0.11) * 3.0; vec3 e2 = col - q; float d = dot(e, e) + dot(e2, e2) * 0.35;
            if (d < bd) { bd2 = bd; c2 = c1; bd = d; c1 = q; } else if (d < bd2) { bd2 = d; c2 = q; } }
        // how far toward the second ink: by distance, then thresholded on a 4x4 Bayer matrix
        float t = sqrt(bd) / (sqrt(bd) + sqrt(bd2) + 1e-5);
        const float B[16] = float[16](0., 8., 2., 10., 12., 4., 14., 6., 3., 11., 1., 9., 15., 7., 13., 5.);
        float th = (B[(px.x & 3) + (px.y & 3) * 4] + 0.5) / 16.0; vec3 snapped = (t > th) ? c2 : c1;
        col = mix(col, snapped, p.d.y);
    }
    o = vec4(clamp(col, 0.0, 1.0), 1.0);   // no film grain: the RDP pass's 16-bit dither is the texture now
}
