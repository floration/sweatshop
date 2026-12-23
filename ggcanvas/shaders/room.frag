#version 460
// room.frag - the little 3D view of the studio: the canvas on its easel, and the lights where they really stand.
// Same space as the canvas: units from its middle, x right, y down, z out of it. S is the width of a landscape sheet.
#include "common.glsl"
#include "look.glsl"
layout(location = 0) out vec4 o;
layout(push_constant) uniform PC { vec4 eye, ax, ay, az; } pc; // where the viewer stands and looks; w: tangent across, tangent down, picture height, S
float S; vec2 E; float yf, zw;
bool slab(vec3 p, vec3 d, vec3 lo, vec3 hi, out float t, out vec3 n) { vec3 v = 1.0 / d, a = (lo - p) * v, b = (hi - p) * v, l = min(a, b), h = max(a, b); t = max(l.x, max(l.y, l.z)); n = -sign(d) * vec3(greaterThanEqual(l, vec3(t))); return t < min(h.x, min(h.y, h.z)) && t > 1e-3; }
bool rod(vec3 p, vec3 d, vec3 a, vec3 b, float r, inout float t, inout vec3 n) {
    vec3 ba = b - a, oa = p - a; float l = dot(ba, ba), bd = dot(ba, d), bo = dot(ba, oa), A = l - bd * bd, B = l * dot(d, oa) - bo * bd, C = l * dot(oa, oa) - bo * bo - r * r * l, h = B * B - A * C; if (h < 0.0) return false;
    float q = (-B - sqrt(h)) / A, y = bo + q * bd; if (q < 1e-3 || q > t || y < 0.0 || y > l) return false; t = q; n = (oa + d * q - ba * y / l) / r; return true;
}
bool ball(vec3 p, vec3 d, vec3 c, float r, inout float t, inout vec3 n) { vec3 q = p - c; float b = dot(q, d), h = b * b - dot(q, q) + r * r; if (h < 0.0) return false; float k = -b - sqrt(h); if (k < 1e-3 || k > t) return false; t = k; n = (q + d * k) / r; return true; }
// the shadow of the canvas; its edge is as soft as the light is wide
float clear_(vec3 p, vec3 L, float far_, float ang) { if (p.z >= 0.0 || L.z <= 0.0) return 1.0; const float k = -p.z / L.z; if (k > far_) return 1.0; const vec2 q = abs(p.xy + L.xy * k) - E; const float w = max(k * ang, 0.001 * S); return smoothstep(-w, w, max(q.x, q.y)); }
vec3 lit(vec3 p, vec3 n, vec3 alb) {
    vec3 s = 0.42 * g.rm.rgb * (0.8 - 0.2 * n.y);
    for (int i = 0; i < int(g.rm.w); i++) { vec3 L; float a; const bool away = g.lt[i * 3].w < 0.5; vec3 e = fromLight(i, p, L, a) * (away ? 1.4 : 1.0); s += 0.58 * min(e, vec3(6)) * max(dot(n, L), 0.0) * clear_(p + n * 0.002 * S, L, away ? 1e9 : length(g.lt[i * 3].xyz - p), a); }
    return alb * s;
}
vec3 look(vec3 p, vec3 d) {
    float t = 1e9, k; vec3 n = vec3(0, 0, 1), m, col = vec3(0.02); int what = 0;
    if (d.y > 1e-4) { k = (yf - p.y) / d.y; if (k > 0.0 && k < t) { t = k; n = vec3(0, -1, 0); what = 1; } } if (d.z < -1e-4) { k = (zw - p.z) / d.z; if (k > 0.0 && k < t) { t = k; n = vec3(0, 0, 1); what = 2; } }
    // easel: two legs in front, one behind, a ledge and a mast
    // the deeper the bars of the canvas, the further back all of it stands
    const float D = framed() ? max(g.fr[1].y, 0.004 * S) : 0.02 * S, back = max(D - 0.02 * S, 0.0), r = 0.011 * S, z = -0.035 * S - back, fz = 0.06 * S - back; const vec3 top = vec3(0, -E.y - 0.10 * S, z); if (rod(p, d, top, vec3(-0.30 * S, yf, fz), r, t, n)) what = 3; if (rod(p, d, top, vec3(0.30 * S, yf, fz), r, t, n)) what = 3; if (rod(p, d, top, vec3(0, yf, -0.45 * S), r, t, n)) what = 3; if (rod(p, d, vec3(-0.34 * S, E.y + 0.012 * S, -0.005 * S - 0.5 * back), vec3(0.34 * S, E.y + 0.012 * S, -0.005 * S - 0.5 * back), r * 1.1, t, n)) what = 3;
    if (slab(p, d, vec3(-E, -D), vec3(E, 0.0), k, m) && k < t) { t = k; n = m; what = 4; }
    vec3 glow = vec3(0); for (int i = 0; i < int(g.rm.w); i++) {
        const vec4 a = g.lt[i * 3], b = g.lt[i * 3 + 1], c = g.lt[i * 3 + 2]; if (a.w < 0.5) continue; const vec3 ax = normalize(vec3(c.xy, 0) - a.xyz), hue = b.rgb / max(max(b.r, max(b.g, b.b)), 1e-3);
        if (a.w < 1.5) { if (ball(p, d, a.xyz, max(b.w, 0.022 * S), t, n)) { what = 5; glow = hue; } }
        else if (a.w < 2.5) { k = dot(a.xyz - p, ax) / dot(d, ax); vec3 q = p + d * k - a.xyz, u = normalize(cross(ax, vec3(0.001, 1, 0))), v = cross(ax, u); if (k > 1e-3 && k < t && max(abs(dot(q, u)), abs(dot(q, v))) < b.w) { t = k; if (dot(d, ax) < 0.0) { what = 5; glow = hue; } else { what = 6; n = -ax; } } }
        else { if (rod(p, d, a.xyz - ax * 0.09 * S, a.xyz, 0.028 * S, t, n)) what = 6; if (ball(p, d, a.xyz, 0.025 * S, t, n)) { what = 5; glow = hue; } }
    }
    const vec3 at = p + d * t;
    if (what == 1) { vec2 q = at.xz / (0.16 * S); float w = t / S * 0.01; q = abs(fract(q) - 0.5); col = lit(at, n, vec3(0.66, 0.50, 0.45) * (1.0 - 0.14 * smoothstep(0.485 - w, 0.5, max(q.x, q.y)))); col *= mix(1.0, 0.6,smoothstep(2.0, 5.0, length(at.xz) / S)); }
    else if (what == 2) { col = lit(at, n, mix(vec3(0.52, 0.50, 0.66), vec3(0.72, 0.55, 0.52), clamp(at.y / S + 0.5, 0.0, 1.0))); col *= mix(1.0, 0.6,smoothstep(2.0, 5.0, length(at.xy) / S)); } else if (what == 3) col = lit(at, n, vec3(0.38, 0.24, 0.13)); else if (what == 5) col = glow * 1.15; else if (what == 6) col = lit(at, n, vec3(0.04)) + 0.01;
    else if (what == 4) {
        const float px = t * 2.0 * pc.ay.w / pc.az.w * 0.6; if (n.z > 0.5) { lean(at.xy + E); col = area((at.xy + E) * Z + vec2(g.reg[0].xy), 0, px * Z); }
        else if (framed() && n.z > -0.5) { vec3 own = ground(), m2; if (mod(g.fr[2].w, 2.0) > 0.5) { lod = 0.0; lim_ = vec4(g.reg[0]); own = S_((clamp(at.xy - n.xy * (2.0 - at.z), -E + 1.0, E - 1.0) + E) * Z + vec2(g.reg[0].xy)).rgb; } own = sideOf(at, n.xy, px, own, m2); col = lit(at, m2, own); }
        else col = lit(at, n, vec3(0.7, 0.66, 0.58)); }
    // the cone of a spot shows faintly in the air
    for (int i = 0; i < int(g.rm.w); i++) if (g.lt[i * 3].w > 2.5) { float l = min(t, 5.0 * S); vec3 s = vec3(0); for (int j = 0; j < 14; j++) { vec3 L; float a; s += min(fromLight(i, p + d * l * (float(j) + 0.5) / 14.0, L, a), vec3(5)); } col += s * l / S / 14.0 * 0.018; }
    return col;
}
void main() {
    S = pc.eye.w; E = 0.5 * vec2(g.reg[0].zw - g.reg[0].xy) / Z; yf = 0.375 * S + 0.55 * S; zw = -0.75 * S; const float h = pc.az.w; const vec2 mid = 0.5 * vec2(h * pc.ax.w / pc.ay.w, h); vec3 s = vec3(0);
    for (int i = 0; i < 4; i++) { vec2 q = (gl_FragCoord.xy + (vec2(i & 1, i >> 1) - 0.5) * 0.5 - mid) / mid * vec2(pc.ax.w, pc.ay.w); s += min(look(pc.eye.xyz, normalize(pc.az.xyz + pc.ax.xyz * q.x + pc.ay.xyz * q.y)), vec3(1.2)); }
    o = vec4(encode(s / 4.0) + (hash2(ivec2(gl_FragCoord.xy)) - 0.5) / 255.0, 1.0);
}
