// Screen looks: what the other projects do to their finished picture, done to the page instead.
// Each one starts with  //@ id|Name|Group|flags|project   (flags: A moves, H uses the previous frame, - neither)
// and is  vec3 look_id(vec2 f)  where f is the pixel (y down).
uniform sampler2D uScene, uHist;
uniform vec2 uRes;
uniform float uTime, uPx;      // uPx: size of one pattern pixel (1 at 100% display scaling, 2 at 200%)
out vec4 oCol;

const float B4[16] = float[16](0., 8., 2., 10., 12., 4., 14., 6., 3., 11., 1., 9., 15., 7., 13., 5.);
vec3 S(vec2 f) { return texture(uScene, f / uRes).rgb; }
vec3 P(vec2 f) { return texture(uHist, f / uRes).rgb; }
float luma(vec3 c) { return dot(c, vec3(0.299, 0.587, 0.114)); }
float h(vec2 q, float t) { uvec2 u = uvec2(ivec2(floor(q))); uint x = u.x * 1597334677u ^ u.y * 3812015801u ^ uint(int(t * 60.0)) * 2798796415u; x ^= x >> 15; x *= 0x85ebca6bu; x ^= x >> 13; return float(x >> 8) / 16777216.0; }
float hs(vec2 p) { return fract(sin(dot(p, vec2(12.9898, 78.233))) * 43758.5453); }
float vn(vec2 p) { vec2 i = floor(p), f = fract(p), u = f * f * (3.0 - 2.0 * f); return mix(mix(h(i, 0.0), h(i + vec2(1, 0), 0.0), u.x), mix(h(i + vec2(0, 1), 0.0), h(i + vec2(1, 1), 0.0), u.x), u.y); }
float fbm(vec2 p) { float s = 0.0, m = 0.5; for (int i = 0; i < 4; i++) { s += vn(p) * m; p = p * 2.03 + vec2(17.1, 9.7); m *= 0.5; } return s; }
float bay(vec2 f) { ivec2 i = ivec2(floor(f / uPx)) & 3; return (B4[i.y * 4 + i.x] + 0.5) / 16.0; }
float bayN(vec2 f, int n) { ivec2 q = ivec2(floor(f / uPx)); int v = 0; for (int i = 0; i < n; i++) { int x = (q.x >> i) & 1, y = (q.y >> i) & 1; v = v * 4 + 2 * (x ^ y) + y; } return (float(v) + 0.5) / float(1 << (2 * n)); }
vec3 g4(vec3 a, vec3 b, vec3 c, vec3 d, float t) { t = clamp(t, 0.0, 1.0) * 3.0; return t < 1.0 ? mix(a, b, t) : t < 2.0 ? mix(b, c, t - 1.0) : mix(c, d, t - 2.0); }
vec3 quant(vec3 c, float L, float t) { return min(floor(clamp(c, 0.0, 1.0) * L + t), vec3(L)) / L; }
float vig(vec2 f, float a, float b, float k) { vec2 q = f / uRes - 0.5; q.x *= min(uRes.x / uRes.y, 1.9) / 1.6; return 1.0 - smoothstep(a, b, length(q)) * k; }
vec3 sat(vec3 c, float k) { return mix(vec3(luma(c)), c, k); }
// bright things bleed into what's around them
vec3 glow(vec2 f, float r, float cut) { vec3 b = vec3(0.0); float w = 0.0; for (int i = 0; i < 28; i++) { float a = float(i) * 2.39996, q = sqrt((float(i) + 0.5) / 28.0) * r * uPx, k = 1.0 - 0.7 * q / (r * uPx); b += max(S(f + vec2(cos(a), sin(a)) * q) - cut, 0.0) * k; w += k; } return b / w; }
vec3 yuvOf(vec3 g) { float y = luma(g); return vec3(y, (g.b - y) * 0.565, (g.r - y) * 0.713); }
vec3 rgbOf(vec3 c) { float r = c.x + c.z * 1.403, b = c.x + c.y * 1.773; return vec3(r, (c.x - 0.299 * r - 0.114 * b) / 0.587, b); }
bool darkPage() { return luma(S(uRes - 3.0)) < 0.5; }
// a function that picks the nearest of a fixed set of colours, dithered between them
#define NEAREST(NAME, PAL, N, SPREAD) vec3 NAME(vec2 f, vec3 c) { c = c * 255.0 + (bay(f) - 0.5) * SPREAD; float bd = 1e9; vec3 q = PAL[0]; for (int i = 0; i < N; i++) { vec3 d = c - PAL[i]; float e = dot(d * d, vec3(0.30, 0.55, 0.15)); if (e < bd) { bd = e; q = PAL[i]; } } return q / 255.0; }

//@ ember|Ember|Color maps|-|murk
vec3 look_ember(vec2 f) { float t = luma(S(f)); vec3 a = vec3(0.020, 0.014, 0.030), b = vec3(0.155, 0.055, 0.130), c = vec3(0.62, 0.17, 0.07), d = vec3(0.98, 0.60, 0.13), e = vec3(1.0, 0.97, 0.84);
    return t < 0.22 ? mix(a, b, t / 0.22) : t < 0.50 ? mix(b, c, (t - 0.22) / 0.28) : t < 0.78 ? mix(c, d, (t - 0.50) / 0.28) : mix(d, e, (t - 0.78) / 0.22); }
//@ frost|Frost|Color maps|-|murk
vec3 look_frost(vec2 f) { return g4(vec3(0.02, 0.03, 0.08), vec3(0.10, 0.22, 0.45), vec3(0.45, 0.70, 0.90), vec3(0.95, 0.98, 1.00), luma(S(f))); }
//@ toxic|Toxic|Color maps|-|murk
vec3 look_toxic(vec2 f) { return g4(vec3(0.02, 0.04, 0.02), vec3(0.05, 0.25, 0.08), vec3(0.45, 0.85, 0.15), vec3(0.92, 1.00, 0.60), luma(S(f))); }
//@ sepia|Sepia|Color maps|-|murk
vec3 look_sepia(vec2 f) { return g4(vec3(0.08, 0.05, 0.03), vec3(0.35, 0.22, 0.12), vec3(0.72, 0.56, 0.38), vec3(0.98, 0.92, 0.80), luma(S(f))); }
//@ dusk|Dusk|Color maps|-|murk
vec3 look_dusk(vec2 f) { return g4(vec3(0.05, 0.02, 0.12), vec3(0.38, 0.08, 0.38), vec3(0.95, 0.38, 0.32), vec3(1.00, 0.88, 0.55), luma(S(f))); }
//@ blood|Blood|Color maps|-|murk
vec3 look_blood(vec2 f) { return g4(vec3(0.0), vec3(0.15, 0.0, 0.0), vec3(0.85, 0.10, 0.05), vec3(1.0, 0.95, 0.90), luma(S(f))); }
//@ greens|Four greens|Color maps|-|murk
vec3 look_greens(vec2 f) { float t = luma(S(f)) + (bay(f) - 0.5) * 0.16; return t < 0.25 ? vec3(0.06, 0.22, 0.06) : t < 0.5 ? vec3(0.19, 0.38, 0.19) : t < 0.75 ? vec3(0.55, 0.67, 0.06) : vec3(0.61, 0.74, 0.06); }
//@ greys|Four grays|Color maps|-|touch-grass
vec3 look_greys(vec2 f) { return vec3(quant(vec3(luma(S(f))), 3.0, bay(f)).r); }
//@ mono|Black and white|Color maps|-|murk
vec3 look_mono(vec2 f) { return vec3(luma(S(f))); }
//@ ironbow|Thermal scope|Color maps|A|multiplayer64
vec3 look_ironbow(vec2 f) { float t = luma(S(f) * 0.5 + glow(f, 7.0, 0.0) * 0.6) + (h(f / uPx, uTime) - 0.5) * 0.05 + (h(vec2(1.0, f.y / uPx), uTime) - 0.5) * 0.018; t = clamp(t, 0.0, 1.0);
    vec3 a = vec3(0.025, 0.010, 0.090), b = vec3(0.150, 0.060, 0.420), c = vec3(0.420, 0.090, 0.560), d = vec3(0.880, 0.270, 0.180), e = vec3(1.000, 0.580, 0.080), g = vec3(1.000, 0.950, 0.720);
    return t < 0.18 ? mix(a, b, t / 0.18) : t < 0.36 ? mix(b, c, (t - 0.18) / 0.18) : t < 0.55 ? mix(c, d, (t - 0.36) / 0.19) : t < 0.78 ? mix(d, e, (t - 0.55) / 0.23) : mix(e, g, (t - 0.78) / 0.22); }
//@ night|Night vision|Color maps|A|mindfuck-sp
vec3 look_night(vec2 f) { float t = luma(S(f) + glow(f, 6.0, 0.3) * 0.7); t = (t + (h(f / uPx, uTime) - 0.5) * 0.10) * vig(f, 0.25, 0.75, 0.7); return g4(vec3(0.02, 0.03, 0.02), vec3(0.06, 0.22, 0.08), vec3(0.30, 0.70, 0.25), vec3(0.85, 1.00, 0.70), t); }

//@ afr32|House palette, 32 colors|Palettes|-|multiplayer64
const vec3 PA[32] = vec3[32](vec3(236, 235, 231), vec3(203, 198, 193), vec3(178, 139, 120), vec3(132, 112, 102), vec3(105, 91, 89), vec3(79, 66, 64), vec3(53, 47, 46), vec3(114, 48, 18), vec3(132, 84, 37), vec3(167, 99, 67), vec3(220, 106, 54), vec3(246, 130, 191), vec3(215, 64, 96), vec3(197, 69, 43), vec3(176, 34, 34), vec3(141, 25, 49),
    vec3(106, 19, 37), vec3(62, 25, 9), vec3(64, 106, 59), vec3(118, 119, 29), vec3(147, 148, 70), vec3(211, 189, 70), vec3(153, 224, 168), vec3(57, 154, 77), vec3(32, 79, 26), vec3(15, 44, 12), vec3(26, 10, 1), vec3(20, 38, 106), vec3(25, 79, 128), vec3(32, 103, 167), vec3(73, 163, 180), vec3(29, 233, 222));
NEAREST(pickA, PA, 32, 14.0)
vec3 look_afr32(vec2 f) { return pickA(f, S(f)); }
//@ inks39|39 inks|Palettes|-|carland
const vec3 PC[39] = vec3[39](vec3(166, 136, 74), vec3(144, 108, 48), vec3(130, 83, 55), vec3(131, 71, 61), vec3(102, 53, 46), vec3(86, 41, 35), vec3(97, 38, 56), vec3(70, 51, 44), vec3(50, 50, 48), vec3(62, 64, 85), vec3(56, 45, 53), vec3(50, 59, 66), vec3(31, 45, 54), vec3(20, 31, 37), vec3(11, 16, 22),
    vec3(36, 82, 115), vec3(78, 116, 153), vec3(94, 126, 139), vec3(121, 138, 146), vec3(135, 158, 163), vec3(227, 221, 209), vec3(189, 187, 174), vec3(175, 158, 148), vec3(144, 124, 117), vec3(162, 159, 126), vec3(150, 147, 114), vec3(120, 115, 93), vec3(105, 99, 83), vec3(79, 73, 59), vec3(33, 37, 40),
    vec3(89, 92, 85), vec3(75, 78, 79), vec3(87, 86, 42), vec3(103, 95, 48), vec3(114, 114, 52), vec3(115, 128, 75), vec3(95, 123, 83), vec3(59, 109, 98), vec3(50, 83, 74));
NEAREST(pickC, PC, 39, 22.0)
vec3 look_inks39(vec2 f) { return pickC(f, S(f)); }
//@ realn32|Pastel 32|Palettes|-|realn
const vec3 PR[32] = vec3[32](vec3(47, 37, 86), vec3(88, 76, 132), vec3(130, 124, 175), vec3(174, 171, 211), vec3(206, 207, 240), vec3(255, 255, 255), vec3(201, 255, 191), vec3(120, 216, 183), vec3(52, 173, 161), vec3(37, 125, 155), vec3(37, 188, 198), vec3(160, 255, 240), vec3(132, 165, 148), vec3(207, 211, 175), vec3(255, 242, 209), vec3(255, 217, 174),
    vec3(255, 165, 130), vec3(255, 128, 126), vec3(255, 84, 112), vec3(152, 88, 104), vec3(183, 132, 130), vec3(221, 164, 159), vec3(224, 189, 193), vec3(119, 137, 239), vec3(94, 193, 255), vec3(186, 230, 255), vec3(226, 211, 255), vec3(190, 155, 255), vec3(153, 104, 226), vec3(255, 155, 182), vec3(255, 204, 220), vec3(255, 234, 246));
NEAREST(pickR, PR, 32, 4.0)
vec3 look_realn32(vec2 f) { return pickR(f, S(f)); }
//@ endesga|Bold 32 on an LCD|Palettes|-|fpts
const vec3 PE[32] = vec3[32](vec3(190, 74, 47), vec3(215, 118, 67), vec3(234, 212, 170), vec3(228, 166, 114), vec3(184, 111, 80), vec3(115, 62, 57), vec3(62, 39, 49), vec3(162, 38, 51), vec3(228, 59, 68), vec3(247, 118, 34), vec3(254, 174, 52), vec3(254, 231, 97), vec3(99, 199, 77), vec3(62, 137, 72), vec3(38, 92, 66), vec3(25, 60, 62),
    vec3(18, 78, 137), vec3(0, 153, 219), vec3(44, 232, 245), vec3(255, 255, 255), vec3(192, 203, 220), vec3(139, 155, 180), vec3(90, 105, 136), vec3(58, 68, 102), vec3(38, 43, 68), vec3(24, 20, 37), vec3(255, 0, 68), vec3(104, 56, 108), vec3(181, 80, 136), vec3(246, 117, 122), vec3(232, 183, 150), vec3(194, 133, 105));
NEAREST(pickE, PE, 32, 21.7)
vec3 look_endesga(vec2 f) { vec3 c = pickE(f, S(f)); vec2 g = mod(floor(f / uPx), 3.0); return (g.x < 1.0 || g.y < 1.0) ? c * 0.88 : c; }
//@ slick32|Vivid 32|Palettes|-|slickerz
const vec3 PS[32] = vec3[32](vec3(11, 10, 18), vec3(26, 26, 46), vec3(43, 45, 66), vec3(61, 64, 91), vec3(87, 90, 122), vec3(141, 143, 168), vec3(201, 203, 217), vec3(244, 244, 240), vec3(29, 43, 83), vec3(41, 88, 184), vec3(74, 140, 255), vec3(143, 211, 255), vec3(58, 26, 46), vec3(126, 37, 83), vec3(195, 38, 75), vec3(255, 84, 104),
    vec3(90, 42, 18), vec3(171, 82, 54), vec3(255, 138, 61), vec3(255, 207, 74), vec3(255, 243, 168), vec3(16, 51, 31), vec3(31, 107, 58), vec3(79, 184, 74), vec3(166, 227, 107), vec3(232, 183, 150), vec3(154, 106, 79), vec3(107, 63, 160), vec3(179, 122, 230), vec3(19, 74, 74), vec3(42, 161, 152), vec3(255, 119, 168));
NEAREST(pickS, PS, 32, 18.0)
vec3 look_slick32(vec2 f) { return pickS(f, S(f)); }
//@ poster|Posterized|Palettes|-|duel
vec3 look_poster(vec2 f) { vec3 c = S(f); float l = max(luma(c), 1e-4), q = floor(l * 3.0 + 0.5) / 3.0; return clamp(c * (q / l), 0.0, 1.0); }

//@ bayer2|Bayer 2x2|Dither|-|duel
vec3 look_bayer2(vec2 f) { return quant(S(f), 2.0, bayN(f, 1)); }
//@ bayer4|Bayer 4x4|Dither|-|duel
vec3 look_bayer4(vec2 f) { return quant(S(f), 2.0, bayN(f, 2)); }
//@ bayer8|Bayer 8x8|Dither|-|duel
vec3 look_bayer8(vec2 f) { return quant(S(f), 2.0, bayN(f, 3)); }
//@ dots|Clustered dots|Dither|-|duel
vec3 look_dots(vec2 f) { vec2 q = mat2(0.7071, -0.7071, 0.7071, 0.7071) * (f / uPx) * (3.14159 / 4.0); return quant(S(f), 2.0, 0.5 + 0.249 * (cos(q.x) + cos(q.y))); }
//@ lines|Lines|Dither|-|duel
vec3 look_lines(vec2 f) { return quant(S(f), 2.0, fract(floor(f.y / uPx) / 4.0) * 0.9375 + 0.03125); }
//@ diagonal|Diagonal lines|Dither|-|duel
vec3 look_diagonal(vec2 f) { vec2 p = floor(f / uPx); return quant(S(f), 2.0, fract((p.x + p.y) / 6.0) * 0.9 + 0.05); }
//@ hatch|Crosshatch|Dither|-|duel
vec3 look_hatch(vec2 f) { vec2 p = floor(f / uPx); return quant(S(f), 2.0, 1.998 * min(abs(fract((p.x + p.y) / 8.0) - 0.5), abs(fract((p.x - p.y) / 8.0) - 0.5))); }
//@ gradnoise|Gradient noise|Dither|-|duel
vec3 look_gradnoise(vec2 f) { return quant(S(f), 2.0, fract(52.9829189 * fract(dot(floor(f / uPx), vec2(0.06711056, 0.00583715))))); }
//@ bluish|Blue-ish noise|Dither|-|duel
vec3 look_bluish(vec2 f) { return quant(S(f), 2.0, fract(dot(floor(f / uPx), vec2(0.7548776662, 0.5698402910)) + 0.5)); }
//@ white|White noise|Dither|-|duel
vec3 look_white(vec2 f) { return quant(S(f), 2.0, h(f / uPx, 0.0)); }
//@ boiling|Boiling noise|Dither|A|duel
vec3 look_boiling(vec2 f) { return quant(S(f), 2.0, h(f / uPx, floor(uTime * 30.0))); }
//@ halftone|Print halftone|Dither|-|duel
vec3 look_halftone(vec2 f) { vec3 o, c = S(f) * 0.5 + (S(f + vec2(1, 1)) + S(f - vec2(1, 1))) * 0.25; float ang[3] = float[3](0.2618, 1.3090, 0.7854), sz = 3.0 * uPx;
    for (int k = 0; k < 3; k++) { float s = sin(ang[k]), co = cos(ang[k]); vec2 p = mat2(co, -s, s, co) * f / sz; float r = sqrt(clamp(c[k], 0.0, 1.0) / 3.14159) * 1.3, aa = 0.75 / sz; o[k] = smoothstep(r + aa, r - aa, length(fract(p) - 0.5)); } return o; }

//@ ps1|15-bit console|Consoles|-|crazy-bones
vec3 look_ps1(vec2 f) { float s = 2.0 * uPx; vec2 p = (floor(f / s) + 0.5) * s; vec3 c = (S(p + uPx * 0.5) + S(p - uPx * 0.5)) * 0.5; return quant(c, 12.0, bay(p * 0.5)); }
//@ vi|Cartridge blur|Consoles|-|carland
vec3 look_vi(vec2 f) { float s = 2.0 * uPx, x = f.x / s - 0.5, xb = floor(x), xf = floor(fract(x) * 32.0) / 32.0, y = (floor(f.y / s) + 0.5) * s; vec3 a = S(vec2((xb + 0.5) * s, y)), b = S(vec2((xb + 1.5) * s, y));
    return pow(mix(quant(a, 31.0, bay(vec2(xb + 0.5, y / s) * uPx)), quant(b, 31.0, bay(vec2(xb + 1.5, y / s) * uPx)), xf), vec3(1.0 / 1.15)); }
//@ ghosttrail|2001 glow and ghost trails|Consoles|AH|grap
vec3 look_ghosttrail(vec2 f) { vec3 c = S(f) + glow(f, 9.0, 0.5) * 1.2, g = P(f - (f - uRes * 0.5) * 0.004); c = max(mix(c, g, 0.25), g * 0.80); c *= vig(f, 0.3, 0.9, 0.12); c *= 1.0 - 0.05 * float((int(f.y / uPx) + int(uTime * 60.0)) & 1); return quant(sat(c, 1.06), 31.0, bay(f)); }
//@ tempo|Tempo warp|Consoles|A|jjquint
vec3 look_tempo(vec2 f) { vec2 q = f / uRes - 0.5; float r = length(q); vec2 u = (0.5 + q * (1.0 - 0.10 * sin(r * 14.0 - uTime * 6.0) * r)) * uRes; return quant(sat(S(u) + glow(u, 5.0, 0.8), 1.15) * vig(f, 0.45, 0.95, 0.3), 63.0, bay(f)); }
//@ inkline|Ink outlines|Consoles|-|flie
vec3 look_inkline(vec2 f) { vec3 c = S(f); float w = luma(c), e = 0.0; for (int i = 0; i < 8; i++) { float a = float(i) * 0.7854; e = max(e, abs(luma(S(f + vec2(cos(a), sin(a)) * 1.6 * uPx)) - w)); }
    c = mix(c, w > 0.5 ? vec3(0.0, 0.0, 0.02) : vec3(0.95, 0.72, 0.25), smoothstep(0.25, 0.6, e) * 0.85); return quant(c, 31.0, bay(f)); }
//@ handheld|Handheld camera|Consoles|-|touch-grass
vec3 look_handheld(vec2 f) { float s = 2.0 * uPx, l = 0.0; vec2 c = (floor(f / s) + 0.5) * s; for (int i = 0; i < 4; i++) l += luma(S(c + (vec2(i & 1, i >> 1) - 0.5) * 0.5 * s)); l = clamp(floor(l * 0.25 * 3.0 + bay(c * 0.5)), 0.0, 3.0);
    return l < 0.5 ? vec3(0.06, 0.22, 0.06) : l < 1.5 ? vec3(0.19, 0.38, 0.19) : l < 2.5 ? vec3(0.55, 0.67, 0.06) : vec3(0.61, 0.74, 0.06); }

//@ worntape|Worn tape on an old TV|Screens and tapes|A|multiplayer64
vec3 look_worntape(vec2 f) {
    float A = uRes.x / uRes.y, ft = floor(uTime * 30.0) / 30.0 + 0.004, lines = uRes.y / uPx; vec2 cc = f / uRes * 2.0 - 1.0; cc *= 1.0 + vec2(0.012, 0.018) * cc.yx * cc.yx; vec2 u = cc * 0.5 + 0.5, e = (1.0 - abs(cc)) * vec2(A, 1.0); float tube = smoothstep(0.0, 0.02, min(e.x, e.y));
    float line = floor(clamp(u.y, 0.0, 0.9999) * lines), x = u.x + (vn(vec2(line * 0.045 + uTime * 40.0, 7.0)) - 0.5) * 0.0025 + exp(-u.y * 26.0) * 0.006 * sin(uTime * 5.0 + u.y * 9.0), hd = smoothstep(lines * 0.985, lines, line); x += hd * (0.02 + 0.05 * h(vec2(line, 7.0), ft));
    float band = abs(fract(u.y - uTime * 0.11) - 0.5) * 2.0, trk = smoothstep(0.97, 1.0, band), Y = 0.0, wy = 0.0, yy = (line + 0.5) / lines; vec2 C = vec2(0.0); x += trk * 0.008 * (h(vec2(line, 11.0), ft) - 0.2);
    for (int i = -4; i <= 4; i++) { float s = float(i) * 0.5, w = exp(-0.5 * s * s); Y += yuvOf(S(vec2(x + s * 0.9 * uPx / uRes.x, yy) * uRes)).x * w; C += yuvOf(S(vec2(x + (s * 7.0 - 3.0) * uPx / uRes.x, yy) * uRes)).yz * w; wy += w; } Y /= wy; C /= wy;
    Y += (yuvOf(S(vec2(x - 0.018, yy) * uRes)).x - 0.35) * 0.05; float gr = h(vec2(floor(f.x / (2.0 * uPx)), line), ft); Y += (gr - 0.5) * 0.10; C += (vec2(h(vec2(floor(f.x / 30.0), line + 700.0), ft), h(vec2(floor(f.x / 30.0), line + 1900.0), ft)) - 0.5) * 0.06;
    float x0 = h(vec2(line, 21.0), ft); if (h(vec2(line, 20.0), ft) < 0.004 + 0.2 * trk && u.x > x0 && u.x < x0 + 0.02 + 0.08 * h(vec2(line, 22.0), ft)) { Y = 0.75 + 0.35 * gr; C *= 0.1; }
    vec3 c = clamp(rgbOf(vec3(Y, C * 1.1)), 0.0, 1.0); c = mix(c, vec3(gr * gr), hd * 0.65); c *= 1.0 - 0.14 * float(int(f.y / uPx) & 1); int m = int(f.x / uPx) % 3; c *= 0.95 + 0.10 * vec3(m == 0, m == 1, m == 2); c *= 0.97 + 0.03 * sin(u.y * 5.0 - uTime * 7.0);
    return clamp(c * 1.08 * (1.0 - 0.32 * smoothstep(0.55, 1.45, length(cc))), 0.0, 1.0) * tube; }
//@ hometape|Home video|Screens and tapes|A|touch-grass
vec3 look_hometape(vec2 f) { float line = floor(f.y / uPx), fr = floor(uTime * 25.0) / 60.0, H = uRes.y / uPx, x = f.x + uPx * ((vn(vec2(line * 0.045, uTime * 2.3)) - 0.5) * 3.0 + smoothstep(H * 0.985, H, line) * (14.0 + 24.0 * h(vec2(line, 7.0), fr))), Y = 0.0, w = 0.0; vec2 C = vec2(0.0);
    for (int i = -4; i <= 4; i++) { float s = float(i) * 0.5, k = exp(-0.5 * s * s); Y += yuvOf(S(vec2(x + s * 0.8 * uPx, f.y))).x * k; C += yuvOf(S(vec2(x + (s * 6.0 - 2.0) * uPx, f.y))).yz * k; w += k; } Y /= w; C /= w;
    Y += (h(vec2(f.x / (3.0 * uPx), line), fr) + h(vec2(f.x / (3.0 * uPx), line + 999.0), fr) - 1.0) * 0.06; C += (vec2(h(vec2(f.x / 40.0, line), fr + 1.0), h(vec2(f.x / 40.0, line), fr + 2.0)) - 0.5) * 0.05; return rgbOf(vec3(Y, C)); }
//@ static|Lightning static|Screens and tapes|A|multiplayer64
vec3 look_static(vec2 f) { vec3 c = S(f), tint = vec3(0.70, 1.0, 0.97); float z = 0.22 + 0.14 * vn(vec2(uTime * 6.0, 3.0)), s = h(f / (2.0 * uPx), uTime), l = step(1.0 - 0.10 * z, h(vec2(7.0, f.y / (2.0 * uPx)), uTime)); c = mix(c, c * 0.55 + tint * 0.6, z * 0.6); c += (vec3(s * s) * vec3(0.75, 1.0, 1.0) - 0.15) * z * 0.7 + tint * l * 0.3; return clamp(c, 0.0, 1.0); }
//@ watcher|Something is near|Screens and tapes|A|mindfuck-sp
vec3 look_watcher(vec2 f) { float gl = 0.35 + 0.35 * smoothstep(0.45, 0.8, vn(vec2(uTime * 0.7, 1.0))), t = floor(uTime * 20.0) / 60.0, line = floor(f.y / uPx), sh = (0.5 + gl * 1.5) * uPx; vec2 s = f; s.x += uPx * ((h(vec2(3.0, line), t) - 0.5) * gl * gl * 28.0 * step(1.0 - gl * 0.5, h(vec2(7.0, line / 6.0), t)) + sin(line * 0.05 + uTime * 2.0) * 0.6); if (abs(f.y / uRes.y - fract(uTime * 0.13)) < 0.02) s.x += 6.0 * gl * uPx;
    vec3 c = vec3(S(s + vec2(sh, 0.0)).r, S(s).g, S(s - vec2(sh, 0.0)).b); c = mix(c, vec3(h(f, uTime)), gl * gl * 0.35 * step(0.7, h(vec2(1.0, line / 3.0), t))); c *= vig(f, 0.22, 0.85, 0.6); return quant(c + (h(f, uTime) - 0.5) * 0.03, 36.0, bay(f)); }
//@ datamosh|Datamosh|Screens and tapes|AH|murk
vec3 look_datamosh(vec2 f) { float b = 8.0 * uPx, ph = fract(uTime / 5.0), k = floor(uTime / 5.0); vec2 id = floor(f / b); float n = h(id, floor(uTime * 4.0)); vec3 c = S(f); if (ph < 0.35) return c;
    vec2 mv = (vec2(vn(id * 0.09 + k * 13.0), vn(id * 0.09 + 40.0 + k * 7.0)) - 0.5) * 7.0 * uPx * step(0.33, n); return n < 0.985 ? P(floor(f - mv) + 0.5) : c; }
//@ tearing|Kitchen horror|Screens and tapes|A|cooking-hanma
vec3 look_tearing(vec2 f) { vec2 u = f / uRes; float band = floor(u.y * 40.0 + floor(uTime * 12.0) * 7.0), r = hs(vec2(band, floor(uTime * 20.0))), gl = smoothstep(0.55, 0.8, vn(vec2(uTime * 1.3, 5.0))) * 0.6; if (r > 1.0 - gl * 0.35) u.x += (hs(vec2(band, 3.0)) - 0.5) * gl * 0.08; vec2 d = u - 0.5; float k = dot(d, d) * 0.03;
    vec3 c = vec3(S((u - d * k) * uRes).r, S(u * uRes).g, S((u + d * k) * uRes).b); float l = luma(c); c = mix(c, vec3(l) * vec3(1.15, 0.82, 0.72) + vec3(0.0, 0.015, 0.0), 0.55); c = mix(c, c * c * 1.4, 0.2); c = mix(c, vec3(0.25, 0.0, 0.0), clamp(smoothstep(0.10, 0.45, dot(d, d)), 0.0, 0.8)); return c + (hs(f + fract(uTime * 7.3) * 100.0) - 0.5) * 0.06; }
//@ fear|Afraid of the dark|Screens and tapes|A|zzcfd
vec3 look_fear(vec2 f) { float fear = 0.5 + 0.3 * sin(uTime * 0.9); vec2 u = f / uRes, d = u - 0.5; float r2 = dot(d, d), tear = step(0.985 - fear * 0.03, hs(vec2(floor(u.y * 90.0), floor(uTime * 12.0)))) * fear, ca = (0.0008 + 0.003 * fear) * (0.3 + r2 * 4.0); u.x += tear * 0.01 * (hs(vec2(floor(uTime * 20.0), 2.0)) - 0.5) * 2.0; u += d * r2 * 0.04 * sin(uTime * 2.1) * fear;
    vec3 c = vec3(S((u + d * ca) * uRes).r, S(u * uRes).g, S((u - d * ca) * uRes).b); c = sat(c, 0.92 - 0.5 * fear) * mix(vec3(1.0), vec3(1.12, 0.86, 0.82), fear); c *= mix(0.45, 1.0, smoothstep(0.95, 0.18, length(d) * (1.0 + fear * 0.5))); return c + (hs(floor(f / 1.5) + fract(uTime * 7.13) * 91.7) - 0.5) * 0.06; }
//@ crt|Tube TV|Screens and tapes|-|twilight
vec3 look_crt(vec2 f) { vec2 q = f / uRes * 2.0 - 1.0; q *= 1.0 + dot(q, q) * 0.02; vec2 u = q * 0.5 + 0.5; if (u.x < 0.0 || u.y < 0.0 || u.x > 1.0 || u.y > 1.0) return vec3(0.0); vec2 g = u * uRes; vec3 c = S(g) + glow(g, 5.0, 0.4) * 0.5; c *= 1.0 - 0.28 * (0.5 + 0.5 * cos(floor(f.y / uPx) * 3.14159)); int m = int(f.x / uPx) % 3; c *= 0.92 + 0.16 * vec3(m == 0, m == 1, m == 2); return c * (1.0 - 0.17 * dot(q, q)) * 1.05; }

//@ oldfilm|Old film|Film and lenses|A|twilight
vec3 look_oldfilm(vec2 f) { float t = uTime, fr = floor(t * 18.0); vec2 u = f / uRes, q = f + (vec2(vn(vec2(t * 6.0, 1.7)), vn(vec2(t * 4.3 + 7.0, 1.7))) - 0.5) * 2.0 * uPx; float l = luma(S(q)); vec3 c = l * vec3(1.08, 0.95, 0.76); c = (c - 0.5) * 1.1 + 0.5; c *= 1.0 + (vn(vec2(t * 18.0, 2.0)) - 0.5) * 0.15;
    for (int k = 0; k < 3; k++) if (hs(vec2(fr, float(k))) < 0.35) { float w = abs(u.x - hs(vec2(fr * 1.3, float(k) + 5.0))) * uRes.x, on = step(hs(vec2(floor(f.y / 20.0), fr + float(k))), 0.8); c = mix(c, vec3(hs(vec2(float(k), fr)) > 0.4 ? 0.95 : 0.08), (1.0 - smoothstep(0.2, uPx * 1.2, w)) * 0.5 * on); }
    if (hs(floor(f / (2.0 * uPx)) + fr * 7.13) > 0.9995) c = vec3(hs(vec2(fr, 3.0)) > 0.5 ? 0.92 : 0.04); c += (hs(floor(f / uPx) + fract(t * 13.1) * 517.0) - 0.5) * 0.10; return c * vig(f, 0.3, 0.85, 0.55); }
//@ grain|Film grain|Film and lenses|A|touch-grass
vec3 look_grain(vec2 f) { vec3 c = pow(S(f), vec3(2.2)); float fr = floor(uTime * 24.0); vec2 g = f / (1.3 * uPx) + vec2(fract(fr * 0.6180339) * 517.0, fract(fr * 0.7548776) * 733.0); float n = (vn(g) - 0.5) * 2.4 + (vn(g * 2.13 + 9.1) - 0.5) * 1.2; c = (c + 0.004) * exp2(n * 0.55 * mix(1.6, 0.45, sqrt(clamp(luma(c), 0.0, 1.0)))); return pow(clamp(c, 0.0, 1.0), vec3(1.0 / 2.2)); }
//@ broadcast|2008 broadcast|Film and lenses|A|sportsball
vec3 look_broadcast(vec2 f) { vec3 c = S(f) + glow(f, 16.0, 0.55) * 0.9; c = sat(c, 1.12); float l = luma(c); c = c * vec3(0.97, 1.0, 1.04) + vec3(0.03, 0.015, -0.01) * smoothstep(0.4, 1.0, l); c *= vig(f, 0.35, 0.95, 0.45); return c + (hs(f + fract(uTime) * vec2(91.0, 37.0)) - 0.5) * 0.025; }
//@ jackpot|Jackpot bloom|Film and lenses|-|pinny
vec3 look_jackpot(vec2 f) { vec3 c = S(f); c += glow(f, 5.0, 0.35) * 0.9 + glow(f, 26.0, 0.35) * 0.8; float l = luma(c); c = sat(c, 1.25) * mix(vec3(1.0, 0.96, 1.04), vec3(1.04, 1.0, 0.95), smoothstep(0.1, 0.8, l)); return c * vig(f, 0.3, 0.9, 0.35); }
//@ photons|Light table|Film and lenses|-|caustica
vec3 look_photons(vec2 f) { vec3 s = S(f); bool dk = darkPage(); vec3 L = pow(dk ? s : 1.0 - s, vec3(1.6)), G = dk ? glow(f, 20.0, 0.1) : vec3(0.0); vec2 w = f / (32.0 * uPx), g = abs(fract(w + 0.5) - 0.5) * 32.0 * uPx, g2 = abs(fract(w / 4.0 + 0.5) - 0.5) * 128.0 * uPx; float a = 1.0 - smoothstep(0.0, 1.1, min(g.x, g.y)), b = 1.0 - smoothstep(0.0, 1.4, min(g2.x, g2.y));
    vec3 c = vec3(0.045, 0.055, 0.075) * (1.0 + a * 0.9 + b * 1.4); c += L * vec3(1.5, 1.6, 1.7) + G * 1.1; return pow(1.0 - exp(-c), vec3(0.8)); }
//@ noir|Noir|Film and lenses|-|carland
vec3 look_noir(vec2 f) { vec3 c = sat(S(f), 0.8); float l = luma(c); c = c * c * (3.0 - 2.0 * c) * 0.25 + c * 0.75; c *= mix(vec3(0.82, 0.98, 1.08), vec3(1.1, 0.98, 0.84), smoothstep(0.08, 0.7, l)); c = max(c - 0.012, 0.0) * 1.012; return c * vig(f, 0.25, 0.85, 0.6); }
//@ fringe|Color fringes|Film and lenses|-|muskism
vec3 look_fringe(vec2 f) { vec2 d = f - uRes * 0.5; float k = 0.004; return (vec3(S(f + d * k).r, S(f).g, S(f - d * k).b) - 0.5) * 1.05 + 0.5; }
//@ speed|Speed blur|Film and lenses|-|car
vec3 look_speed(vec2 f) { vec2 d = f - uRes * 0.5; float r = length(d / uRes * vec2(1.6, 1.0)), k = 0.022 * smoothstep(0.25, 0.8, r); vec3 c = vec3(0.0); for (int i = 0; i < 12; i++) c += S(uRes * 0.5 + d * (1.0 - k * float(i) / 3.0)); return c / 12.0 * (1.0 - 0.4 * smoothstep(0.45, 1.05, r)); }
//@ warpspeed|Flat out|Film and lenses|A|awalk
vec3 look_warpspeed(vec2 f) { vec2 m = uRes * vec2(0.5, 0.44), d = f - m; float r = length(d) / uRes.y, k = 0.30 * smoothstep(0.42, 1.10, r), j = hs(f + uTime), an = atan(d.y, d.x) * 46.0, ln = hs(vec2(floor(an), floor(uTime * 30.0))); vec3 c = vec3(0.0); for (int i = 0; i < 14; i++) c += S(m + d * (1.0 - (float(i) + j) / 14.0 * k * 0.21)); c /= 14.0;
    return c + (c * 0.8 + 0.12) * step(0.95, ln) * smoothstep(0.5, 0.1, abs(fract(an) - 0.5)) * smoothstep(0.45, 1.0, r); }
//@ scope|Surveyor's scope|Film and lenses|-|dingle
vec3 look_scope(vec2 f) { vec2 px = f - uRes * 0.5, c = px / uRes.y; float r = length(c) / min(1.0, uRes.x / uRes.y), ab = r * r * 0.004, R = 0.485, st = 0.06 * uRes.y, x = 0.0; vec2 dir = px / max(length(c), 1e-4); vec3 k = vec3(S(f + dir * ab).r, S(f).g, S(f - dir * ab).b); k = sat(k, 0.88) * vec3(0.96, 1.0, 1.03) * 0.97 + 0.015; k *= mix(0.55, 1.0, smoothstep(R - 0.002, R - 0.06, r));
    if (abs(px.x) < 0.8 * uPx && abs(px.y) > 6.0) x = 1.0; if (abs(px.y) < 0.8 * uPx && abs(px.x) > 6.0) x = 1.0; if (abs(abs(px.y) - st) < 0.8 * uPx && abs(px.x) < 0.03 * uRes.y) x = 1.0; k = mix(k, luma(k) > 0.5 ? vec3(0.02) : vec3(0.75), x * 0.5); return mix(k * 0.3, k, smoothstep(R, R - 0.008, r)); }
//@ leather|Leather bound|Film and lenses|-|shmup
vec3 look_leather(vec2 f) { vec2 d = f / uRes - 0.5, e = min(f, uRes - f); vec3 c = S(f) * mix(vec3(0.78, 0.66, 0.58), vec3(1.0, 0.985, 0.95), smoothstep(0.85, 0.35, length(d * vec2(1.0, 1.15)))); float m = min(e.x, e.y) / uPx, n = hs(floor(f / 3.0)); return m < 7.0 ? vec3(0.20, 0.10, 0.055) * (0.85 + 0.3 * n) * (m < 5.0 ? 1.0 : 0.5) : c; }

//@ underwater|Under water|Places|A|crabfox
vec3 look_underwater(vec2 f) { vec2 u = f / uRes, q = f / (34.0 * uPx) + 90.0; u += vec2(sin(u.y * 26.0 + uTime * 2.1), cos(u.x * 21.0 + uTime * 1.7)) * 0.0022; vec3 c = S(u * uRes) * vec3(0.55, 0.85, 1.0) + vec3(0.0, 0.03, 0.06); c += vec3(0.25, 0.5, 0.55) * pow(1.0 - abs(vn(q + uTime * 0.5) - vn(q * 1.1 - uTime * 0.4)), 14.0) * 0.28; return c * vig(f, 0.3, 0.9, 0.4); }
//@ lava|Under lava|Places|A|satisfy
vec3 look_lava(vec2 f) { vec2 u = f / uRes; u += vec2(sin(u.y * 24.0 + uTime * 2.0), cos(u.x * 20.0 + uTime * 1.7)) * 0.002; vec3 c = S(u * uRes); float n = fbm(f / (70.0 * uPx) + vec2(uTime * 0.10, uTime * 0.16)); return c * vec3(0.75, 0.55, 0.45) + mix(vec3(0.35, 0.05, 0.0), vec3(1.0, 0.45, 0.05), smoothstep(0.35, 0.7, n)) * 0.45; }
//@ dish|Petri dish|Places|-|globular
vec3 look_dish(vec2 f) { vec2 q = f - uRes * 0.5; float dk = darkPage() ? 1.0 : -1.0, r = length(q) / length(uRes * 0.5), cell = 30.0 * uPx, e = 1.2 * uPx, l = luma(S(f)), ink = dk > 0.0 ? l : 1.0 - l, sh = luma(S(f - vec2(2.0, 3.0) * uPx));
    vec3 b = vec3(0.955, 0.93, 0.865) * (1.035 - 0.13 * r * r); vec2 g = abs(fract(q / cell + 0.5) - 0.5) * cell, g2 = abs(fract(q / (cell * 4.0) + 0.5) - 0.5) * cell * 4.0; b *= 1.0 - 0.05 * (1.0 - smoothstep(0.35, 1.35, min(g.x, g.y))) - 0.08 * (1.0 - smoothstep(0.6, 1.6, min(g2.x, g2.y))); b *= 0.975 + 0.05 * fbm(f * 0.03 / uPx); b *= 1.0 - 0.17 * (dk > 0.0 ? sh : 1.0 - sh);
    vec2 gr = vec2(luma(S(f + vec2(e, 0.0))) - luma(S(f - vec2(e, 0.0))), luma(S(f + vec2(0.0, e))) - luma(S(f - vec2(0.0, e)))) * dk; vec3 tc = 0.5 + 0.5 * cos(6.2832 * (vn(f / (90.0 * uPx)) * 1.6 + vec3(0.0, 0.33, 0.67))), liq = b * pow(tc * 0.55 + 0.08, vec3(1.4)); liq += pow(max(dot(normalize(vec3(-gr * 2.0, 1.0)), normalize(vec3(-0.35, -0.5, 0.8))), 0.0), 30.0) * 0.6; return mix(b, liq, smoothstep(0.10, 0.55, ink)); }
//@ infection|Infection|Places|A|beamr
vec3 look_infection(vec2 f) { float gl = smoothstep(0.75, 0.9, vn(vec2(uTime * 2.0, 8.0))), band = floor(f.y / (6.0 + 30.0 * hs(vec2(floor(uTime * 13.0), 3.0)))); vec2 g = f; if (hs(vec2(band, floor(uTime * 17.0))) < gl * 0.3) g.x += (hs(vec2(band, 7.0)) - 0.5) * 30.0 * uPx * gl; vec3 c = S(g); vec2 p = f / (95.0 * uPx), e = min(f, uRes - f) / uRes.y; float w = fbm(p + fbm(p * 1.7 + uTime * 0.05) * 1.3), a = w + 0.22 - min(e.x, e.y) * 2.6 + 0.03 * sin(uTime * 2.4);
    float in_ = smoothstep(0.50, 0.54, a), rim = exp(-pow((a - 0.52) * 26.0, 2.0)), v = pow(1.0 - abs(vn(p * 5.0 + w * 2.0) * 2.0 - 1.0), 7.0) * (0.6 + 0.4 * sin(uTime * 3.0 + w * 20.0)); vec3 flesh = vec3(0.13, 0.01, 0.05) + vec3(0.65, 0.05, 0.16) * v; c = mix(c, flesh + c * 0.12, in_ * 0.92); return c + vec3(1.0, 0.35, 0.12) * rim * 0.9; }
//@ blueprint|Drafting table|Places|-|beamr
vec3 look_blueprint(vec2 f) { float i = luma(S(f)); if (!darkPage()) i = 1.0 - i; vec2 g = mod(floor(f / uPx), 16.0), g2 = mod(floor(f / uPx), 80.0); vec3 b = vec3(0.06, 0.20, 0.44) * (0.95 + 0.1 * vn(f / 60.0)); if (g.x < 1.0 || g.y < 1.0) b += 0.035; if (g2.x < 1.0 || g2.y < 1.0) b += 0.06; return mix(b, vec3(0.90, 0.95, 1.0), clamp((i - 0.14) * 1.3, 0.0, 1.0)); }
//@ afterimage|Afterimage|Places|AH|hearsay
vec3 look_afterimage(vec2 f) { vec3 c = S(f), p = P(f), n = (P(f + vec2(1, 0)) + P(f - vec2(1, 0)) + P(f + vec2(0, 1)) + P(f - vec2(0, 1))) * 0.25, o = mix(p, n, 0.35) * 0.955; o = mix(o, vec3(luma(o)) * vec3(0.42, 0.78, 1.0), 0.06); return max(c, o - 0.004); }
//@ hurt|Badly hurt|Places|A|hangtown
vec3 look_hurt(vec2 f) { vec3 c = S(f); float r = length((f / uRes - 0.5) * vec2(1.15, 1.0)), p = 0.75 + 0.25 * sin(uTime * 6.0); c = mix(c, vec3(luma(c)) * vec3(1.0, 0.92, 0.90), 0.45); c = mix(c, vec3(0.75, 0.05, 0.10), clamp(smoothstep(0.25, 0.75, r) * 0.75 * p, 0.0, 0.6)); return quant(c, 40.0, bay(f)); }
