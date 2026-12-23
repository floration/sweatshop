#version 460
// lens.frag - first step of a capture: the light that reaches each point of the picture, and how far out of focus it is (alpha).
#include "common.glsl"
#include "photo.glsl"
#define WEAR
#include "look.glsl"
layout(location = 0) out vec4 o;
// from a pixel of the picture to a place on the canvas, in units from its middle. False when the ray misses the wall.
bool toCanvas(vec2 p, out vec2 c, out float depth) {
    vec2 f = p / pc.win.zw * 2.0 - 1.0; f *= (1.0 + ph.az.w * dot(f, f) * 0.5) / (1.0 + ph.az.w); depth = 0.0;
    if (ph.eye.w < 0.5) { c = ph.fram.xy + f * ph.fram.zw; return true; }
    vec3 d = ph.az.xyz + ph.ax.xyz * (f.x * ph.ax.w) + ph.ay.xyz * (f.y * ph.ay.w); if (d.z > -1e-3) { c = vec2(0); return false; } depth = -ph.eye.z / d.z; c = ph.eye.xy + d.xy * depth; return true;
}
// The light on something that is not the face of the canvas, by the same measure as in shade()
vec3 lightOn(vec3 p, vec3 n, bool wall) {
    vec3 e = 0.46 * g.rm.rgb * (wall ? 1.0 : 0.85); for (int i = 0; i < int(g.rm.w); i++) { vec3 L; float a; const bool away = g.lt[i * 3].w < 0.5; vec3 k = fromLight(i, p, L, a); if (L.z < 0.01) continue; k *= min(max(dot(n, L), 0.0) / (away ? L.z : 1.0), 1.7); if (wall) k *= leaves(p.xy + 0.5 * sheetE(), L, a); e += 0.54 * k; }
    return e;
}
// What there is beside the face of the canvas: its sides, and the wall it hangs on. The ray goes on from c, in the plane of the face.
vec3 beside(vec2 c, float px, inout float z) {
    const vec2 E = 0.5 * sheetE(); const float D = g.fr[1].y; vec2 w, dz; if (eyeOn) {
        const vec3 d = vec3(c, 0.0) - eyeP; const vec2 tn = d.xy / -d.z; const vec2 a = c, b = c + tn * D, lo = min(a, b), hi = max(a, b); const float len = length(d) / eyeP.z;
        if (all(lessThan(lo, E + 8.0)) && all(greaterThan(hi, -E - 8.0))) { const int N = 28; float was = 1.0; for (int i = 1; i <= N; i++) {
            const float t = D * float(i) / float(N); vec2 q = c + tn * t + E; q -= cloth(q, dz).xy; const float s = rimOf(q, w); if (s <= 0.0) {
                const float h = t - D / float(N) * (1.0 - clamp(was / max(was - s, 1e-4), 0.0, 1.0)); const vec3 p = vec3(c + tn * h, -h); vec3 n, own = ground(); rimOf(p.xy + E - cloth(p.xy + E, dz).xy, w);
                if (mod(g.fr[2].w, 2.0) > 0.5) { vec2 m = p.xy; if (abs(w.x) > abs(w.y)) m.x = sign(w.x) * (E.x - h - 2.0); else m.y = sign(w.y) * (E.y - h - 2.0); lim_ = vec4(g.reg[0]); own = S_((clamp(m, -E + 1.0, E - 1.0) + E) * Z + vec2(g.reg[0].xy)).rgb; }
                own = sideOf(p, w, px / Z, own, n); z += h * len; return own * lightOn(p, n, false);
            } was = s; } }
        z += D * len; c = b;
    }
    const vec2 o_ = max(abs(c) - E, vec2(0)); return vec3(0.50, 0.475, 0.46) * lightOn(vec3(c, -D), vec3(0, 0, 1), true) * (1.0 - 0.35 * exp(-length(o_) / (4.0 + 0.2 * D)));
}
void main() {
    vec2 p = gl_FragCoord.xy + pc.win.xy, c, cx, cy, f = p / pc.win.zw * 2.0 - 1.0; float z, q; const vec2 E = 0.5 * vec2(g.reg[0].zw - g.reg[0].xy) / Z; if (!toCanvas(p, c, z)) { o = vec4(0.02, 0.02, 0.02, 0.0); return; }
    toCanvas(p + vec2(1, 0), cx, q); toCanvas(p + vec2(0, 1), cy, q); const float px = clamp(max(length(cx - c), length(cy - c)) * Z, 0.01, 64.0); eyeOn = ph.eye.w > 0.5; eyeP = ph.eye.xyz;
    const vec2 out_ = abs(c) - E; float cover = ph.rad.w > 0.5 ? 1.0 : clamp(0.5 - max(out_.x, out_.y) * Z / px, 0.0, 1.0); vec3 col = vec3(0);
    // on its stretcher it has an uneven edge, sides, and a wall some way behind it. A flat scan of nothing but canvas stays true to every cell.
    const bool real = framed() && (eyeOn || ph.rad.w < 0.5); const vec2 c0 = c; const float z0 = z; if (real) { vec2 w; c = onSheet(c + E) - E; cover = clamp(0.5 - rimOf(c + E, w) * Z / px, 0.0, 1.0); }
    if (cover > 0.0 && eyeOn) { float up; const vec3 d = vec3(c, 0.0) - eyeP; c = clamp(relief(c, d, px, 0, up), -E, E); z *= 1.0 - up / eyeP.z; }
    aaMM = max(px / (5.0 * Z), 0.01); if (cover > 0.0) { lean(c + E); col = area((c + E) * Z + vec2(g.reg[0].xy), 0, px); }
    if (cover < 1.0 && real) {
        // sides and wall meet in slanted lines, so four looks for each point; the lens is where the first of them ends
        vec3 s = vec3(0); float zz = z0; const int n = eyeOn ? 4 : 1; for (int i = 0; i < n; i++) { const vec2 k = n == 1 ? vec2(0) : vec2(i & 1, i >> 1) * 0.5 - 0.25; float zi = z0; s += beside(c0 + (cx - c0) * k.x + (cy - c0) * k.y, px, zi); if (i == 0) zz = zi; } col = mix(s / float(n), col, cover); if (cover < 0.5) z = zz;
    } else if (cover < 1.0) { vec3 e = 0.5 * g.rm.rgb; for (int i = 0; i < int(g.rm.w); i++) { vec3 L; float a; const bool away = g.lt[i * 3].w < 0.5; vec3 k = fromLight(i, vec3(c, 0), L, a); e += 0.5 * k * (away ? 1.0 : max(L.z, 0.0)); } const vec2 d = max(out_ - 12.0, vec2(0)); col = mix(vec3(0.165, 0.163, 0.16) * e * (1.0 - 0.5 * exp(-length(d) / 30.0)), col, cover); }
    col *= badLight(f);
    // a real lens: what is not at the distance in focus spreads over a disc, and the corners are softer than the middle
    float blur = eyeOn ? ph.foc.x * abs(1.0 - ph.foc.y / max(z, 1.0)) : 0.0; const float r2 = dot(f, f) * 0.5; blur += ph.foc.w * r2 * r2; o = vec4(min(col, vec3(64)), min(blur, ph.foc.z));
}
