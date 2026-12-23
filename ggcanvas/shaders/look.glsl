// look.glsl - how the painting looks under the lights of the scene, from its real height map. Shared by the view, the room and the camera.
layout(binding = 7) uniform sampler2D surf;
layout(binding = 8) uniform sampler2D hgt;
layout(std430, binding = 15) readonly buffer TB { uint here[]; }; // for each chunk of 128 x 128 cells: is its full size picture in memory?
layout(binding = 16) uniform sampler2D surfM; // the picture at a quarter of the size and less, always complete
layout(binding = 17) uniform sampler2D hgtM;
#define SZ g.grid.zw
#include "frame.glsl"
// Seen from far off, a pixel covers many cells of a very fine grid; then smaller copies of the picture are looked at (lod).
float lod = 0.0, big = 1.0;
vec4 lim_ = vec4(0); // the region being looked at
vec3 eyeP = vec3(0); bool eyeOn = false; // a camera at a real place, in units from the middle of the canvas; otherwise a viewer far in front
bool have(ivec2 k) { return here[k.y * g.use.w + k.x] != 0u; }
// a smooth lookup touches two cells each way, which can lie in different chunks
bool full(vec2 c) { if (lod > 0.0) return false; if (g.use.z == 0) return true; ivec2 a = ivec2(max(c - 0.5, vec2(0))) >> 7, b = min(ivec2(c + 0.5), ivec2(SZ) - 1) >> 7; return have(a) && (a == b || (have(b) && have(ivec2(a.x, b.y)) && have(ivec2(b.x, a.y)))); }
vec2 small(vec2 c) { return clamp(c, lim_.xy + 2.0, lim_.zw - 2.0) / SZ; }
vec4 S_(vec2 c) { return full(c) ? textureLod(surf, c / SZ, 0.0) : textureLod(surfM, small(c), max(lod - 2.0, 0.0)); }
vec4 H_(vec2 c) { return full(c) ? textureLod(hgt, c / SZ, 0.0) : textureLod(hgtM, small(c), max(lod - 2.0, 0.0)); }
float H(vec2 c, vec4 lim) { return H_(clamp(c, lim.xy + 0.5 * big, lim.zw - 0.5 * big)).x; }
// Seen from very close, one cell covers many pixels, and what lies between the cells is worked out here (near runs from 0 to 1).
// First the direction of the edge that passes by is found, then the 36 cells around are averaged far along it but hardly across it,
// so a slanted edge comes out as a line and not as a staircase. At last the edge is drawn as sharp as before, by moving the color
// towards what lies on its own side. Only the view and enlarged pictures do this: the paint itself stays on its cells.
float near = 0.0;
bool wide(vec2 c) { if (g.use.z == 0) return true; ivec2 q = ivec2(floor(c - 0.5)), a = clamp(q - 2, ivec2(lim_.xy), ivec2(lim_.zw) - 1) >> 7, b = clamp(q + 3, ivec2(lim_.xy), ivec2(lim_.zw) - 1) >> 7; return have(a) && (a == b || (have(b) && have(ivec2(a.x, b.y)) && have(ivec2(b.x, a.y)))); }
void between(vec2 c, out vec4 s, out vec4 hh, out vec2 sl) {
    vec4 S[36], T[36]; const ivec2 q = ivec2(floor(c - 0.5)) - 2; const vec2 d0 = vec2(q) + 0.5 - c;
    for (int i = 0; i < 36; i++) { ivec2 p = clamp(q + ivec2(i % 6, i / 6), ivec2(lim_.xy), ivec2(lim_.zw) - 1); S[i] = texelFetch(surf, p, 0); S[i].rgb = sqrt(max(S[i].rgb, vec3(0))); T[i] = texelFetch(hgt, p, 0); }
    // which way does the color change, on the whole
    vec3 J = vec3(0); for (int y = 1; y < 5; y++) for (int x = 1; x < 5; x++) { int i = y * 6 + x; vec2 d = d0 + vec2(x, y), k = max(1.0 - d * d / 4.0, vec2(0)); vec3 gx = S[i + 1].rgb - S[i - 1].rgb + 0.5 * (S[i + 7].rgb - S[i + 5].rgb + S[i - 5].rgb - S[i - 7].rgb), gy = S[i + 6].rgb - S[i - 6].rgb + 0.5 * (S[i + 7].rgb - S[i - 5].rgb + S[i + 5].rgb - S[i - 7].rgb); J += k.x * k.y * vec3(dot(gx, gx), dot(gx, gy), dot(gy, gy)); }
    float t = J.x + J.z, e = length(vec2(J.x - J.z, 2.0 * J.y)), one = e / (t + 0.004); // 1: one clean edge, 0: change in every direction, or none
    vec2 u = vec2(J.x - J.z + e, 2.0 * J.y); if (dot(u, u) < 1e-12) u = J.x >= J.z ? vec2(1, 0) : vec2(0, 1); u = normalize(u);
    float across = 1.0 / (2.0 * 0.55 * 0.55), al = mix(0.6, 2.2, one * one), along = 1.0 / (2.0 * al * al);
    mat2 M = mat2(along) + (across - along) * outerProduct(u, u); vec4 a = vec4(0), b = vec4(0); float n = 0.0, w[36]; vec2 nd = vec2(0), hd = vec2(0); vec3 a2 = vec3(0); const float h0 = T[14].x;
    for (int i = 0; i < 36; i++) { vec2 d = d0 + vec2(i % 6, i / 6), k = max(1.0 - d * d / 9.0, vec2(0)), m = M * d; float v = exp(-dot(d, m)) * k.x * k.x * k.y * k.y; w[i] = v; n += v; a += v * S[i]; b += v * vec4(T[i].x - h0, T[i].yzw); vec2 dw = v * (2.0 * m + 4.0 * d / max(9.0 - d * d, vec2(1e-3))); nd += dw; hd += dw * (T[i].x - h0); }
    a /= n; b /= n; sl = (hd - b.x * nd) / n; hh = vec4(b.x + h0, b.yzw);
    // the color on either side of the edge, and how far this point is from one to the other
    const vec3 Y = vec3(0.3, 0.6, 0.1); float l = dot(a.rgb, Y), dev = 0.0; n = 0.0; for (int i = 0; i < 36; i++) { vec2 d = d0 + vec2(i % 6, i / 6), k = max(1.0 - d * d / 9.0, vec2(0)); w[i] = k.x * k.x * k.y * k.y; float z = dot(S[i].rgb, Y) - l; dev += w[i] * z * z; n += w[i]; }
    dev = sqrt(dev / n); vec4 lo = vec4(0), hi = vec4(0); float nl = 1e-5, nh = 1e-5; for (int i = 0; i < 36; i++) { float z = clamp(0.5 + (dot(S[i].rgb, Y) - l) / (dev + 1e-4), 0.0, 1.0); lo += w[i] * (1.0 - z) * S[i]; nl += w[i] * (1.0 - z); hi += w[i] * z * S[i]; nh += w[i] * z; }
    lo /= nl; hi /= nh; float L = dot(hi.rgb - lo.rgb, Y), f = clamp((l - dot(lo.rgb, Y)) / max(L, 1e-4), 0.0, 1.0); s = mix(a, mix(lo, hi, smoothstep(0.22, 0.78, f)), smoothstep(0.04, 0.2, L) * one * 0.9); s.rgb *= s.rgb;
}
// flakes of metal: scattered patches with straight sides, about a cell wide
vec2 flake(vec2 c) { if (near <= 0.0) return vec2(hash2(ivec2(c / big)), hash2(ivec2(c / big) + 555)); ivec2 q = ivec2(floor(c)), at = q; float m = 9.0; for (int i = 0; i < 9; i++) { ivec2 k = q + ivec2(i % 3, i / 3) - 1; vec2 d = vec2(k) + vec2(hash2(k + 91), hash2(k + 333)) - c; if (dot(d, d) < m) { m = dot(d, d); at = k; } } return vec2(hash2(at), hash2(at + 555)); }

// Light number i of the scene as it arrives at p, in units from the middle of the canvas, z pointing out of it. L is the way to it, ang
// how wide it looks from there (radius over distance). A far light is as strong everywhere; the others fall off with the square of the
// distance, a softbox shines forward only and a spot in a cone.
vec3 fromLight(int i, vec3 p, out vec3 L, out float ang) {
    const vec4 a = g.lt[i * 3], b = g.lt[i * 3 + 1], c = g.lt[i * 3 + 2]; if (a.w < 0.5) { L = a.xyz; ang = b.w; return b.rgb; }
    vec3 d = a.xyz - p; float q = max(dot(d, d), 1.0), l = sqrt(q); L = d / l; ang = b.w / l; float k = c.w / (q + b.w * b.w), s = dot(L, normalize(a.xyz - vec3(c.xy, 0.0)));
    if (a.w > 2.5) k *= smoothstep(c.z, mix(c.z, 1.0, 0.45), s); else if (a.w > 1.5) k *= max(s, 0.0); return b.rgb * k;
}
// How much of the room the spot at c still sees between the ridges around it. Looks 0.3, 0.9 and 2 mm away, each in its own directions;
// a slope like that of bare weave does not count.
float sky(vec2 c, float h0, vec4 lim) {
    float s = 0.0; for (int i = 0; i < 12; i++) { const float a = float(i) * 2.0944 + float(i / 3) * 0.5236 + 0.2, l = max(i < 4 ? 1.5 * Z : i < 8 ? 4.5 * Z : 10.0 * Z, 1.5 * big), m = max((H(c + vec2(cos(a), sin(a)) * l, lim) - h0) / (l * CELL_UM) - 0.10, 0.0); s += m * m / (1.0 + m * m); }
    return 1.0 - s / 12.0;
}
float soften = 1.0; // cells to a pixel: detail finer than that is left out
// Relief too small for the grid: dust, dried skin, the grain of the pigment. Three sizes that share no common step; mean zero, as a slope.
vec2 micro(vec2 u) {
    vec2 s = vec2(0); float f = 0.31, k = 1.0; for (int i = 0; i < 3; i++) { const float on = clamp(1.5 - 2.5 * f * soften / Z, 0.0, 1.0); if (on > 0.0) s += on * k * (vec2(vnoise(u * f + 13.0), vnoise(u.yx * f * 1.13 + 71.0)) - 0.5); f *= 3.37; k *= 0.72; u = vec2(0.8 * u.x + 0.6 * u.y, 0.8 * u.y - 0.6 * u.x); } return s;
}
// A highlight on a surface combed in one direction: narrow along the furrows, wide across them (GGX). ax, ay: how rough each way.
float gleam(vec3 n, vec3 X, vec3 Y, vec3 L, vec3 V, float ax, float ay) {
    const float nl = dot(n, L), nv = max(dot(n, V), 0.08); if (nl <= 0.0) return 0.0; const vec3 h = normalize(L + V); const float x = dot(h, X) / ax, y = dot(h, Y) / ay, z = max(dot(h, n), 0.0), q = x * x + y * y + z * z, D = 1.0 / (PI * ax * ay * q * q);
    const float a = 0.5 * (ax + ay), F = 0.04 + 0.96 * pow(1.0 - max(dot(h, V), 0.0), 5.0); return D * F * nl * 0.5 / max(mix(2.0 * nl * nv, nl + nv, a), 1e-3);
}
#ifdef WEAR
#include "wear.glsl"
#endif
vec3 shade(vec2 c, int r) {
    vec4 lim = vec4(g.reg[r]); lim_ = lim; c = clamp(c, lim.xy + 0.5 * big, lim.zw - 0.5 * big);
    vec4 s = S_(c), hh = H_(c), s2, h2; vec2 sl2; const bool fine = near > 0.0 && wide(c); if (fine) { between(c, s2, h2, sl2); s = mix(s, s2, near); hh = mix(hh, h2, near); } float metal = clamp(s.a - 1.0, 0.0, 1.0); s.a = min(s.a, 1.0);
    // light wanders a little inside the paint before it comes back out, so the very finest relief is softened
    float e = max(0.8, 0.4 * sqrt(2.0 * Z)); const float skin = metal > 0.0 ? 0.0 : smoothstep(0.975, 0.998, s.a); e *= 1.0 + 1.3 * skin; if (lod > 0.0) e = max(e, 0.8 * big);
    vec2 sl = vec2(H(c + vec2(e, 0), lim) - H(c - vec2(e, 0), lim), H(c + vec2(0, e), lim) - H(c - vec2(0, e), lim)) / (2.0 * e * CELL_UM); if (fine) sl = mix(sl, sl2 / CELL_UM, near * (1.0 - 0.8 * skin));
#ifdef WEAR
    shine_ = 0.0; worn(c, lim, s, sl);
#endif
    float held = 1.0; if (r == 0) { sl += fsl; held = focc; }
    // The same spot a third of a millimeter wide: how it leans, how much it bulges, and which way the furrows run
    const float body = smoothstep(70.0, 450.0, hh.x - 400.0) * (1.0 - metal), E2 = max(1.7 * Z, 1.5 * big); vec2 slM = vec2(0), way = vec2(0); float bulge = 0.0, all = 0.0;
    for (int i = 0; i < 8; i++) { const float w = float(i) * 0.7854, q = H(c + vec2(cos(w), sin(w)) * E2, lim) - hh.x; slM += vec2(cos(w), sin(w)) * q; way += vec2(cos(2.0 * w), sin(2.0 * w)) * q * q; bulge -= q / 8.0; all += q * q; }
    slM /= 4.0 * E2 * CELL_UM; if (r == 0) slM += fsl; bulge = clamp(bulge / 90.0, -1.0, 1.0); const float comb = body * clamp(2.0 * length(way) / (all + 1500.0), 0.0, 1.0), turn = 0.5 * atan(way.y, way.x + 1e-6);
    if (body > 0.0) sl = mix(sl, slM, 0.22 * body) + micro(c / Z) * 0.075 * body * (1.0 - 0.7 * skin);
    // Red light gets furthest inside paint before it comes out again, blue hardly moves: each color sees a relief of its own softness
    const vec3 deepIn = body * (0.25 + 0.75 * sqrt(clamp(s.rgb, vec3(0), vec3(1)))); const vec3 blur_ = deepIn * vec3(0.60, 0.38, 0.22), wrap = deepIn * vec3(0.30, 0.20, 0.13);
    vec3 n = normalize(vec3(-sl, 1.0)); const vec3 nM = normalize(vec3(-slM, 1.0)); const vec3 at =vec3((c - 0.5 * (lim.xy + lim.zw)) / Z, 0.0);
    vec3 V = eyeOn ? normalize(eyeP - at) : normalize(vec3((c - 0.5 * (lim.xy + lim.zw)) * -0.00025 / Z * min(1.0, 1536.0 * Z / (lim.z - lim.x)), 1.0));
    // in a hollow, light bounces from wall to wall, so the darkness there is deep in dark paint and warm with color in a bright one
    const float ao = sky(c, hh.x, lim); const vec3 deep = ao / (1.0 - clamp(s.rgb, vec3(0), vec3(0.95)) * (1.0 - ao));
    // The room is not the same all round: a little more of its light comes in low from one side, at a right angle to the lamp, and grazes the
    // ridges the lamp runs along. Crests stand in more of it than hollows.
    const vec2 key = g.light.xy / max(length(g.light.xy), 1e-3); const float graze = dot(mix(n.xy, nM.xy, 0.5), vec2(-key.y, key.x));
    // how smooth the film is: a thick one levels better and shines more, crests are rubbed smooth, and here and there it has sunk in
    const float patchy = vnoise(c / Z * 0.045 + 7.0) * 0.6 + vnoise(c / Z * 0.21 + 31.0) * 0.4 - 0.5, gl = clamp(s.a + body * smoothstep(0.12, 0.4, s.a) * (0.26 + 0.45 * patchy + 0.08 * bulge), 0.0, 1.0);
    const vec2 cu_ = vec2(cos(turn), sin(turn)); const vec3 nC = normalize(mix(n, nM, 0.55 * body)), X = normalize(vec3(cu_, 0.0) - nC * dot(nC.xy, cu_)), Y = cross(nC, X), X1 = normalize(vec3(cu_, 0.0) - n * dot(n.xy, cu_)), Y1 = cross(n, X1);
    float amb = 0.42 + 0.08 * n.z; vec3 dif = amb * (1.0 + body * (0.55 * graze + 0.07 * bulge)) * g.rm.rgb * deep, spec = vec3(0), mir = vec3(0), pearl = vec3(0), m = vec3(0, 0, 1), R = m; float open = 0.0; const int N = int(g.rm.w);
    if (metal > 0.0) { vec2 j = flake(c) - 0.5; m = normalize(vec3(-sl * 0.8 + j * 0.22, 1.0)); R = reflect(-V, m); }
    for (int i = 0; i < N; i++) {
        // the glass palette stands to the side, and is lit like the spot each light points at
        vec3 L; float ang; const bool away = g.lt[i * 3].w < 0.5; vec3 E = fromLight(i, r == 0 ? at : vec3(g.lt[i * 3 + 2].xy, 0.0), L, ang); if (L.z < 0.01) { open += 1.0; continue; } if (!away) E *= L.z;
        // full light is what falls on flat canvas; a slope that faces the lamp gets more, but it levels off gently instead of burning out
        const float nl0 = dot(n, L), nl1 = dot(nM, L); vec3 lit = max(mix(vec3(nl0), vec3(nl1), blur_) + wrap, vec3(0)) / (L.z + wrap); const float most = mix(0.45, 0.9, body); lit = mix(lit, 1.0 + most * (1.0 - exp(-(lit - 1.0) / most)), step(vec3(1.0), lit)); lit = min(lit, vec3(mix(1.0 + 3.0 * exp(-4.0 * length(slM)), 9.0, body))); /* bare cloth at the foot of a stroke is not a slope, the paint beside it is */ float sh = 1.0, lx = length(L.xy);
        // ridges throw shadows; the edge of a shadow is as soft as the light is wide
        if (lx > 0.05) { vec2 d = L.xy / lx; float rise = L.z / lx * CELL_UM, far_ = clamp(0.9 * lx / L.z, 1.0, 3.5); const int M = 12 + int(4.0 * (far_ - 1.0)); for (int i = 1; i <= M; i++) { float t = Z * 11.0 * far_ * pow(float(i) / float(M), 1.3), soft = max(60.0 + 50.0 * body, 1.6 * t * CELL_UM * max(ang, 0.16)); sh = min(sh, 1.0 - clamp((H(c + d * t, lim) - hh.x - t * rise) / soft + 0.5 * (1.0 - 60.0 / soft), 0.0, 1.0)); } sh = mix(sh, sh * sh * (3.0 - 2.0 * sh), 0.7); }
        // some light crosses the edge of a shadow inside the paint, and some comes through a ridge to its far side: both in the color of the paint
        const vec3 shC = mix(vec3(sh), vec3(sqrt(sh)), 0.55 * deepIn); const float far_side = max(-dot(nM.xy, L.xy), 0.0) * (0.6 + 0.4 * bulge);
        open += sh; dif += (1.0 - amb) * (lit * mix(0.35 * deep, vec3(1), shC) + 0.30 * deepIn * s.rgb * far_side) * E;
        // highlight: a big soft window for glossy films, a broad dull sheen for matte ones
        vec3 h = normalize(L + V); float a = min(mix(0.62, 0.24, s.a) + 0.5 * ang, 1.0); a *= a; float nh = max(dot(n, h), 0.0), dn = nh * nh * (a * a - 1.0) + 1.0, D = a * a / (PI * dn * dn); float sp = min(D * 0.04 * 0.25, 0.4);
        // On paint with a body it follows the stroke: a broad sheen from the furrows the hairs left, and over it the glint of the skin of oil,
        // which is smoother than the paint below and bridges the finest of them
        if (body > 0.0) { float w = min(mix(0.60, 0.30, gl) + 0.4 * ang, 1.0); w *= w; const float wide = min(w * (1.0 + 0.9 * comb), 1.0), slim = w * (1.0 - 0.45 * comb), v = mix(0.10, 0.045, gl) + 0.25 * ang * ang;
            float q = 2.4 * gleam(n, X1, Y1, L, V, wide, slim) + 3.4 *smoothstep(0.22, 0.75, gl) * gleam(nC, X, Y, L, V, v * (1.0 + 1.2 * comb), v * (1.0 - 0.3 * comb)); /* a dark color next to its glint would look like frost from far off, where many share a pixel */ const float top = mix(0.34, 0.62, clamp(1.6 - soften * 1.2, 0.0, 1.0)); sp = mix(sp, q / (1.0 + q / top), body); }
        spec += sp * sh * E;
        // a thick wet skin of enamel is smooth enough to mirror the light as a tall window with an edge: a glint all along a run
        if (skin > 0.0) { const vec2 m = reflect(-V, n).xy, w = (m - L.xy * vec2(1.0, 0.5)) / vec2(0.17, 0.5); spec += skin * 0.5 * (1.0 - smoothstep(0.55, 1.0, sqrt(length(w * w)))) * smoothstep(0.12, 0.35, length(m)) * sh * E; }
        // flakes and leaf are small mirrors: they show the lamps and the bright and dark of the room, tinted by the metal
        if (metal > 0.0) mir += (0.55 * smoothstep(-0.5, 0.6, dot(R.xy, normalize(L.xy + 1e-3))) + 1.5 * pow(max(dot(R, L), 0.0), 9.0)) * mix(0.6, 1.0, sh) * E;
        if (hh.w > 0.01) { float q = dot(reflect(-V, n), L); vec3 tint = 0.5 + 0.5 * cos(6.2831 * (vec3(0.0, 0.33, 0.67) + q * 1.4 + 0.1)); pearl += tint * (0.06 + 0.34 * pow(max(q, 0.0), 5.0)) * sh * E; }
    }
    dif *= held; vec3 col = s.rgb * dif; float win = exp(-pow(length(reflect(-V, nC).xy - vec2(-0.35, -0.5)) / mix(0.28, 0.36, body), mix(4.0, 2.4, body))) * gl * gl * mix(1.0, ao, body);
    // seen along the surface, any film mirrors the room
    win += body * 1.6 * pow(1.0 - max(dot(nC, V), 0.0), 5.0) * gl * ao;
    if (metal > 0.0) col = mix(col, s.rgb * (0.30 * g.rm.rgb * mix(0.6, 1.0, N > 0 ? open / float(N) : 1.0) + mir) * mix(0.25, 1.0, g.light.w), metal);
    col += hh.w * pearl * g.light.w; col += (spec + win * mix(0.05, 0.11, skin) * g.rm.rgb) * g.light.w * (1.0 - metal);
#ifdef WEAR
    col += mirrored(c, lim, n, V, s.a);
#endif
    if (g.scr.z > 0.5) { float w = clamp(log2(1.0 + hh.y) / 9.0, 0.0, 1.0), q = clamp(hh.z / 60.0, 0.0, 1.0); col = mix(vec3(dot(col, vec3(0.3, 0.6, 0.1))) * 0.35, mix(vec3(0.75, 0.35, 0.05), vec3(0.05, 0.35, 0.85), q), hh.y > 0.05 || hh.z > 0.3 ? 0.25 + 0.65 * max(w, q * 0.5) : 0.0); }
    return col;
}
vec3 area(vec2 c, int r, float px) {
    lod = 0.0; big = 1.0; soften = px; near = g.cv.w > 0.5 ? 0.0 : clamp((0.85 - px) / 0.35, 0.0, 1.0); if (px < 1.15) return shade(c, r);
    // enough samples that no cell under the pixel is skipped
    int n = clamp(int(ceil(px / 1.7)), 2, 4); if (g.use.z > 0 && px > 4.5) { n = 2; lod = clamp(log2(px / 2.0), 2.0, 4.0); big = exp2(ceil(lod)); } vec3 s = vec3(0); for (int i = 0; i < n * n; i++) s += shade(c + ((vec2(i % n, i / n) + 0.5) / float(n) - 0.5) * px, r); return s / float(n * n);
}
// Seen from the side, ridges stand in front of what lies behind them. The ray d reaches the plane of the canvas at c (in units from its
// middle); this follows it down through the relief to the paint it meets first. px: cells to a pixel.
vec2 relief(vec2 c, vec3 d, float px, int r, out float up) {
    const float TOP = 14.0, LOW = -1.5; const vec2 tn = d.xy / -d.z; up = 0.0; if (length(tn) * 4.0 * Z < px) return c;
    lod = 0.0; big = 1.0; if (px > 4.5 && g.use.z > 0) { lod = clamp(log2(px / 2.0), 2.0, 4.0); big = exp2(ceil(lod)); } const vec4 lim = vec4(g.reg[r]); lim_ = lim; const vec2 mid = 0.5 * (lim.xy + lim.zw);
    const int N = int(clamp(length(tn) * (TOP - LOW) * Z / max(px, 1.0) / 1.2, 10.0, 90.0)); const float dz = (TOP - LOW) / float(N); float was = 1.0, z = TOP;
    for (int i = 0; i <= N; i++) { z = TOP - dz * float(i); const float over = z - (H(mid + (c - tn * z) * Z, lim) - 400.0) / 200.0; if (over <= 0.0) { z += i > 0 ? dz * over / (over - was) : 0.0; break; } was = over; }
    // where exactly, or the steps would show as terraces on a steep ridge
    float a = z - 0.5 * dz, b = z + 0.5 * dz; for (int i = 0; i < 5; i++) { const float m = 0.5 * (a + b); if (m - (H(mid + (c - tn * m) * Z, lim) - 400.0) / 200.0 > 0.0) b = m; else a = m; } z = 0.5 * (a + b);
    up = z; return c - tn * z;
}
vec3 encode(vec3 col) { col = clamp(col, 0.0, 1.0); return mix(col * 12.92, 1.055 * pow(col, vec3(1.0 / 2.4)) - 0.055, step(0.0031308, col)); }
