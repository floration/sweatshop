#version 460
// view.frag - the studio: canvas and palette under a movable lamp, lit from their real height maps.
#include "common.glsl"
layout(binding = 7) uniform sampler2D surf;
layout(binding = 8) uniform sampler2D hgt;
layout(std430, binding = 15) readonly buffer TB { uint here[]; }; // for each chunk of 128 x 128 cells: is its full size picture in memory?
layout(binding = 16) uniform sampler2D surfM; // the picture at a quarter of the size and less, always complete
layout(binding = 17) uniform sampler2D hgtM;
layout(location = 0) out vec4 o;
layout(push_constant) uniform PC { vec4 a; } pc;
#define SZ g.grid.zw
// Seen from far off, a pixel covers many cells of a very fine grid; then smaller copies of the picture are looked at (lod).
float lod = 0.0, big = 1.0;
vec4 lim_ = vec4(0); // the region being looked at
bool have(ivec2 k) { return here[k.y * g.use.w + k.x] != 0u; }
// a smooth lookup touches two cells each way, which can lie in different chunks
bool full(vec2 c) { if (lod > 0.0) return false; if (g.use.z == 0) return true; ivec2 a = ivec2(max(c - 0.5, vec2(0))) >> 7, b = min(ivec2(c + 0.5), ivec2(SZ) - 1) >> 7; return have(a) && (a == b || (have(b) && have(ivec2(a.x, b.y)) && have(ivec2(b.x, a.y)))); }
vec2 small(vec2 c) { return clamp(c, lim_.xy + 2.0, lim_.zw - 2.0) / SZ; }
vec4 S_(vec2 c) { return full(c) ? textureLod(surf, c / SZ, 0.0) : textureLod(surfM, small(c), max(lod - 2.0, 0.0)); }
vec4 H_(vec2 c) { return full(c) ? textureLod(hgt, c / SZ, 0.0) : textureLod(hgtM, small(c), max(lod - 2.0, 0.0)); }
float H(vec2 c, vec4 lim) { return H_(clamp(c, lim.xy + 0.5 * big, lim.zw - 0.5 * big)).x; }
vec3 shade(vec2 c, int r) {
    vec4 lim = vec4(g.reg[r]); lim_ = lim; c = clamp(c, lim.xy + 0.5 * big, lim.zw - 0.5 * big);
    vec4 s = S_(c), hh = H_(c); float metal = clamp(s.a - 1.0, 0.0, 1.0); s.a = min(s.a, 1.0);
    // light wanders a little inside the paint before it comes back out, so the very finest relief is softened
    float e = max(0.8, 0.4 * sqrt(2.0 * Z)); if (lod > 0.0) e = max(e, 0.8 * big);
    vec2 sl = vec2(H(c + vec2(e, 0), lim) - H(c - vec2(e, 0), lim), H(c + vec2(0, e), lim) - H(c - vec2(0, e), lim)) / (2.0 * e * CELL_UM);
    vec3 n = normalize(vec3(-sl, 1.0)), L = g.light.xyz;
    float lit = max(dot(n, L), 0.0) / L.z, sh = 1.0, lx = length(L.xy);
    if (lx > 0.05) { vec2 d = L.xy / lx; float rise = L.z / lx * CELL_UM; for (int i = 1; i <= 12; i++) { float t = Z * 11.0 * pow(float(i) / 12.0, 1.3); sh = min(sh, 1.0 - clamp((H(c + d * t, lim) - hh.x - t * rise) / 60.0, 0.0, 1.0)); } }
    float amb = 0.42 + 0.08 * n.z; vec3 col = s.rgb * (amb + (1.0 - amb) * min(lit, 1.8) * mix(0.35, 1.0, sh));
    // highlight: a big soft window for glossy films, a broad dull sheen for matte ones
    vec3 V = normalize(vec3((c - 0.5 * (lim.xy + lim.zw)) * -0.00025 / Z * min(1.0, 1536.0 * Z / (lim.z - lim.x)), 1.0)), h = normalize(L + V); float a = mix(0.62, 0.24, s.a); a *= a;
    float nh = max(dot(n, h), 0.0), dn = nh * nh * (a * a - 1.0) + 1.0, D = a * a / (PI * dn * dn);
    float win = exp(-pow(length(reflect(-V, n).xy - vec2(-0.35, -0.5)) / 0.28, 4.0)) * s.a * s.a;
    if (metal > 0.0) {
        // flakes and leaf are small mirrors: they show the lamp and the bright and dark of the room, tinted by the metal
        vec2 j = vec2(hash2(ivec2(c / big)), hash2(ivec2(c / big) + 555)) - 0.5; vec3 m = normalize(vec3(-sl * 0.8 + j * 0.22, 1.0)), R = reflect(-V, m); float room = 0.30 + 0.55 * smoothstep(-0.5, 0.6, dot(R.xy, normalize(L.xy + 1e-3))) + 1.5 * pow(max(dot(R, L), 0.0), 9.0);
        col = mix(col, s.rgb * room * mix(0.6, 1.0, sh) * mix(0.25, 1.0, g.light.w), metal);
    }
    if (hh.w > 0.01) { float q = dot(reflect(-V, n), L); vec3 tint = 0.5 + 0.5 * cos(6.2831 * (vec3(0.0, 0.33, 0.67) + q * 1.4 + 0.1)); col += hh.w * tint * (0.06 + 0.34 * pow(max(q, 0.0), 5.0)) * sh * g.light.w; }
    col += (min(D * 0.04 * 0.25, 0.4) * sh + win * 0.05) * g.light.w * (1.0 - metal);
    if (g.scr.z > 0.5) { float w = clamp(log2(1.0 + hh.y) / 9.0, 0.0, 1.0), q = clamp(hh.z / 60.0, 0.0, 1.0); col = mix(vec3(dot(col, vec3(0.3, 0.6, 0.1))) * 0.35, mix(vec3(0.75, 0.35, 0.05), vec3(0.05, 0.35, 0.85), q), hh.y > 0.05 || hh.z > 0.3 ? 0.25 + 0.65 * max(w, q * 0.5) : 0.0); }
    return col;
}
vec3 area(vec2 c, int r, float px) {
    lod = 0.0; big = 1.0; if (px < 1.15) return shade(c, r);
    // enough samples that no cell under the pixel is skipped
    int n = clamp(int(ceil(px / 1.7)), 2, 4); if (g.use.z > 0 && px > 4.5) { n = 2; lod = clamp(log2(px / 2.0), 2.0, 4.0); big = exp2(ceil(lod)); } vec3 s = vec3(0); for (int i = 0; i < n * n; i++) s += shade(c + ((vec2(i % n, i / n) + 0.5) / float(n) - 0.5) * px, r); return s / float(n * n);
}
void main() {
    vec2 p = gl_FragCoord.xy; vec3 col; bool plain = pc.a.x > 0.5;
    if (plain) col = shade(p + vec2(g.reg[0].xy) + pc.a.yz, 0); // a strip of the picture for a PNG, starting at pc.a.yz
    else {
        vec2 c = (p - g.cv.yz) / g.cv.x, e = vec2(g.reg[0].zw - g.reg[0].xy) / Z, q = (p - g.pv.yz) / g.pv.x, pe = vec2(g.reg[1].zw - g.reg[1].xy) / Z;
        // neutral grey wall, the colour painters pick so it does not fool the eye
        col = vec3(0.165, 0.163, 0.16) * (1.0 - 0.25 * length(p / g.scr.xy - vec2(0.45, 0.4)));
        float f = pe.x / 512.0; vec2 d = max(abs(c - e * 0.5 - vec2(10.0, 14.0) * 1.2 * f) - e * 0.5, 0.0); col *= 1.0 - 0.55 * exp(-length(d) / (26.0 * f)); if (g.light.w < 0.5) col *= vec3(0.16, 0.10, 0.34);
        if (all(greaterThanEqual(c, vec2(0))) && all(lessThan(c, e))) col = area(c * Z + vec2(g.reg[0].xy), 0, Z / g.cv.x);
        if (all(greaterThanEqual(q, vec2(0))) && all(lessThan(q, pe))) col = area(q * Z + vec2(g.reg[1].xy), 1, Z / g.pv.x);
    }
    col = clamp(col, 0.0, 1.0); o = vec4(mix(col * 12.92, 1.055 * pow(col, vec3(1.0 / 2.4)) - 0.055, step(0.0031308, col)), 1.0);
    o.rgb += (hash2(ivec2(p)) - 0.5) / 255.0;
}
