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
// How much of the room the spot at c still sees between the ridges around it. Looks 0.4 mm away along the grid and 1.2 mm away
// between; a slope like that of bare weave does not count.
float sky(vec2 c, float h0, vec4 lim) {
    float s = 0.0; for (int i = 0; i < 8; i++) { const float a = float(i) * 0.7854 + 0.2, l = max((i & 1) == 0 ? 2.0 * Z : 6.0 * Z, 1.5 * big), m = max((H(c + vec2(cos(a), sin(a)) * l, lim) - h0) / (l * CELL_UM) - 0.12, 0.0); s += m * m / (1.0 + m * m); }
    return 1.0 - s / 8.0;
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
    vec3 n = normalize(vec3(-sl, 1.0)); const vec3 at = vec3((c - 0.5 * (lim.xy + lim.zw)) / Z, 0.0);
    vec3 V = eyeOn ? normalize(eyeP - at) : normalize(vec3((c - 0.5 * (lim.xy + lim.zw)) * -0.00025 / Z * min(1.0, 1536.0 * Z / (lim.z - lim.x)), 1.0));
    // in a hollow, light bounces from wall to wall, so the darkness there is deep in dark paint and warm with color in a bright one
    const float ao = sky(c, hh.x, lim); const vec3 deep = ao / (1.0 - clamp(s.rgb, vec3(0), vec3(0.95)) * (1.0 - ao));
    float amb = 0.42 + 0.08 * n.z; vec3 dif = amb * g.rm.rgb * deep, spec = vec3(0), mir = vec3(0), pearl = vec3(0), m = vec3(0, 0, 1), R = m; float open = 0.0; const int N = int(g.rm.w);
    if (metal > 0.0) { vec2 j = flake(c) - 0.5; m = normalize(vec3(-sl * 0.8 + j * 0.22, 1.0)); R = reflect(-V, m); }
    for (int i = 0; i < N; i++) {
        // the glass palette stands to the side, and is lit like the spot each light points at
        vec3 L; float ang; const bool away = g.lt[i * 3].w < 0.5; vec3 E = fromLight(i, r == 0 ? at : vec3(g.lt[i * 3 + 2].xy, 0.0), L, ang); if (L.z < 0.01) { open += 1.0; continue; } if (!away) E *= L.z;
        float lit = max(dot(n, L), 0.0) / L.z, sh = 1.0, lx = length(L.xy);
        // ridges throw shadows; the edge of a shadow is as soft as the light is wide
        if (lx > 0.05) { vec2 d = L.xy / lx; float rise = L.z / lx * CELL_UM, far_ = clamp(0.9 * lx / L.z, 1.0, 3.5); const int M = 12 + int(4.0 * (far_ - 1.0)); for (int i = 1; i <= M; i++) { float t = Z * 11.0 * far_ * pow(float(i) / float(M), 1.3), soft = max(60.0, 1.6 * t * CELL_UM * ang); sh = min(sh, 1.0 - clamp((H(c + d * t, lim) - hh.x - t * rise) / soft + 0.5 * (1.0 - 60.0 / soft), 0.0, 1.0)); } }
        open += sh; dif += (1.0 - amb) * min(lit, 1.8) * mix(0.35 * deep, vec3(1), sh) * E;
        // highlight: a big soft window for glossy films, a broad dull sheen for matte ones
        vec3 h = normalize(L + V); float a = min(mix(0.62, 0.24, s.a) + 0.5 * ang, 1.0); a *= a; float nh = max(dot(n, h), 0.0), dn = nh * nh * (a * a - 1.0) + 1.0, D = a * a / (PI * dn * dn); spec += min(D * 0.04 * 0.25, 0.4) * sh * E;
        // a thick wet skin of enamel is smooth enough to mirror the light as a tall window with an edge: a glint all along a run
        if (skin > 0.0) { const vec2 m = reflect(-V, n).xy, w = (m - L.xy * vec2(1.0, 0.5)) / vec2(0.17, 0.5); spec += skin * 0.5 * (1.0 - smoothstep(0.55, 1.0, sqrt(length(w * w)))) * smoothstep(0.12, 0.35, length(m)) * sh * E; }
        // flakes and leaf are small mirrors: they show the lamps and the bright and dark of the room, tinted by the metal
        if (metal > 0.0) mir += (0.55 * smoothstep(-0.5, 0.6, dot(R.xy, normalize(L.xy + 1e-3))) + 1.5 * pow(max(dot(R, L), 0.0), 9.0)) * mix(0.6, 1.0, sh) * E;
        if (hh.w > 0.01) { float q = dot(reflect(-V, n), L); vec3 tint = 0.5 + 0.5 * cos(6.2831 * (vec3(0.0, 0.33, 0.67) + q * 1.4 + 0.1)); pearl += tint * (0.06 + 0.34 * pow(max(q, 0.0), 5.0)) * sh * E; }
    }
    dif *= held; vec3 col = s.rgb * dif; float win = exp(-pow(length(reflect(-V, n).xy - vec2(-0.35, -0.5)) / 0.28, 4.0)) * s.a * s.a;
    if (metal > 0.0) col = mix(col, s.rgb * (0.30 * g.rm.rgb * mix(0.6, 1.0, N > 0 ? open / float(N) : 1.0) + mir) * mix(0.25, 1.0, g.light.w), metal);
    col += hh.w * pearl * g.light.w; col += (spec + win * mix(0.05, 0.11, skin) * g.rm.rgb) * g.light.w * (1.0 - metal);
#ifdef WEAR
    col += mirrored(c, lim, n, V, s.a);
#endif
    if (g.scr.z > 0.5) { float w = clamp(log2(1.0 + hh.y) / 9.0, 0.0, 1.0), q = clamp(hh.z / 60.0, 0.0, 1.0); col = mix(vec3(dot(col, vec3(0.3, 0.6, 0.1))) * 0.35, mix(vec3(0.75, 0.35, 0.05), vec3(0.05, 0.35, 0.85), q), hh.y > 0.05 || hh.z > 0.3 ? 0.25 + 0.65 * max(w, q * 0.5) : 0.0); }
    return col;
}
vec3 area(vec2 c, int r, float px) {
    lod = 0.0; big = 1.0; near = g.cv.w > 0.5 ? 0.0 : clamp((0.85 - px) / 0.35, 0.0, 1.0); if (px < 1.15) return shade(c, r);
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
    up = z; return c - tn * z;
}
vec3 encode(vec3 col) { col = clamp(col, 0.0, 1.0); return mix(col * 12.92, 1.055 * pow(col, vec3(1.0 / 2.4)) - 0.055, step(0.0031308, col)); }
