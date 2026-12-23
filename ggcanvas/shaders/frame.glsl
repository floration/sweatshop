// frame.glsl - the canvas on its stretcher (see src\stretch.h, which works out the cloth). Here: where a spot of the picture lies on the cloth,
// its uneven outline, and how the cloth leans at the edges, in the corners and in its wrinkles, for the light to fall on.
// Everything is in units (0.2 mm), counted from the corner of the canvas.
layout(std430, binding = 29) readonly buffer FB { vec4 knot[]; };
vec2 fsl = vec2(0); // lean of the cloth here, on top of the relief of the paint
float focc = 1.0;   // how much of the room it still sees, down in a fold
bool framed() { return g.fr[0].x > 0.5; }
bool onBars() { return g.fr[0].w < 0.5; }
vec2 sheetE() { return vec2(g.reg[0].zw - g.reg[0].xy) / Z; }
void spline(float f, out vec4 k, out vec4 d) { const float e = 1.0 - f; k = vec4(e * e * e, 3.0 * f * f * f - 6.0 * f * f + 4.0, 3.0 * e * e * e - 6.0 * e * e + 4.0, f * f * f) / 6.0; d = vec4(-e * e, 3.0 * f * f - 4.0 * f, -3.0 * e * e + 4.0 * e, f * f) * 0.5; }
// how far the cloth has moved, its height, and how that changes
vec3 cloth(vec2 q, out vec2 dz) {
    const ivec2 n = ivec2(g.fr[0].yz); const vec2 k = vec2(n) / sheetE(), u = clamp(q * k, vec2(0), vec2(n)); const ivec2 i = min(ivec2(u), n - 1); vec4 a, b, da, db; spline(u.x - float(i.x), a, da); spline(u.y - float(i.y), b, db); vec3 o = vec3(0); dz = vec2(0);
    for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) { const vec3 p = knot[(i.y + y) * (n.x + 3) + i.x + x].xyz; o += a[x] * b[y] * p; dz += vec2(da[x] * b[y], a[x] * db[y]) * p.z; } dz *= k; return o;
}
vec2 onSheet(vec2 p) { if (!framed()) return p; vec2 dz, q = p; for (int i = 0; i < 3; i++) q = p - cloth(q, dz).xy; return q; }
// Distance to the edge of the canvas, negative inside, and the way out. On the left and right the cloth is folded over at the corners, and stands out there.
float rimOf(vec2 q, out vec2 way) {
    const vec2 e = 0.5 * sheetE(), c = q - e, s = vec2(c.x < 0.0 ? -1.0 : 1.0, c.y < 0.0 ? -1.0 : 1.0); const float rc = framed() ? g.fr[1].w : 0.0; const vec2 a = abs(c) - e + rc; const vec2 m = max(a, vec2(0)); const float l = length(m);
    way = l > 1e-4 ? m / l * s : a.x > a.y ? vec2(s.x, 0) : vec2(0, s.y); float d = l + min(max(a.x, a.y), 0.0) - rc; if (!framed() || !onBars() || g.fr[1].z <= 0.0) return d;
    const float v = e.y - abs(c.y), w = 0.85 * g.fr[1].y * (0.8 + 0.4 * hash3(ivec2(s), uint(g.fr[2].z))); return d - 3.4 * g.fr[1].z * (1.0 - 0.45 * clamp(v / w, 0.0, 1.0)) * (1.0 - smoothstep(0.62 * w, 1.25 * w, v)) * smoothstep(-9.0, 1.0, a.x - a.y);
}
float stapleAt(float u, int side) { const float q = u / g.fr[2].x; return cos(6.2831853 * (q + 0.5 + 0.13 * sin(q * 1.7 + float(side) * 2.1 + mod(g.fr[2].z, 97.0)))); }
// Creases run out of each corner like a fan, and the cloth is drawn a little towards every staple; what the brush pushes in comes on top.
float crease(vec2 q) {
    const vec2 E = sheetE(), c = q - 0.5 * E; float h = 0.0;
    if (onBars()) {
        const vec2 l = 0.5 * E - abs(c); const float size = clamp(min(E.x, E.y) / 1150.0, 0.45, 1.6), F = g.fr[1].z; if (F > 0.0 && dot(l, l) < 360000.0 * size * size) {
            const ivec2 k = ivec2(sign(c)); for (int i = 0; i < 6; i++) {
                const uint sd = uint(g.fr[2].z) * 31u + uint(i); const float r1 = hash3(k, sd), r2 = hash3(k + 7, sd), r3 = hash3(k + 17, sd), a = (float(i) + 0.5 + 0.8 * (r1 - 0.5)) / 6.0 * 1.5708; const vec2 d = vec2(cos(a), sin(a)); const float along = dot(l, d); if (along <= 0.0) continue;
                const float bend = 0.00035 * (r3 - 0.5) * along * along, x = (l.x * d.y - l.y * d.x + bend) / (3.5 + (0.05 + 0.05 * r3) * along); h += F * (0.6 + 1.6 * r2 * r2) * 2.5 * (r1 > 0.62 ? 1.0 : -1.0) * (exp(-x * x) - 0.45 * exp(-x * x * 0.3)) * smoothstep(1.0, 26.0, along) * exp(-along / (size * (45.0 + 190.0 * r2)));
            } }
        const float far_ = 0.28 * g.fr[2].x, A = g.fr[2].y; const vec2 q2 = E - q;
        h += A * (stapleAt(q.x / 1.0, 0) * exp(-max(q.y, 0.0) / far_) + stapleAt(q.x, 1) * exp(-max(q2.y, 0.0) / far_) + stapleAt(q.y, 2) * exp(-max(q.x, 0.0) / far_) + stapleAt(q.y, 3) * exp(-max(q2.x, 0.0) / far_));
    }
    if (g.fr[3].z > 0.0) { const vec2 d = (q - g.fr[3].xy) / g.fr[3].w; h -= g.fr[3].z * exp(-dot(d, d)); }
    return h;
}
// Sets fsl and focc for a spot of the cloth
void lean(vec2 q) {
    fsl = vec2(0); focc = 1.0; if (!framed()) return; vec2 dz, way; cloth(q, dz); const float e = 0.6, h = crease(q); fsl = dz + vec2(crease(q + vec2(e, 0)) - crease(q - vec2(e, 0)), crease(q + vec2(0, e)) - crease(q - vec2(0, e))) / (2.0 * e); focc -= clamp(-h * 0.055, 0.0, 0.35);
    // the cloth turns over the rounded edge of the bars
    const float R = g.fr[1].x, d = rimOf(q, way); if (d > -R) { const float t = clamp((R + d) / R, 0.0, 0.93); fsl -= way * t / sqrt(1.0 - t * t); focc *= 1.0 - 0.22 * t * t; }
}
// Bare ground of the canvas, as it comes on the sides
vec3 ground() { const vec4 a = g.supR[0], b = g.supR[1]; return max(vec3(dot(g.W[0], a) + dot(g.W[1], b), dot(g.W[2], a) + dot(g.W[3], b), dot(g.W[4], a) + dot(g.W[5], b)), vec3(0)); }
// The side of the canvas, p in units from the middle of it and z below 0: its color, and what the cloth does there to the direction it faces.
// The corners are folded like a parcel: a flap comes down over the left and right sides along a slanted edge.
vec3 sideOf(vec3 p, vec2 way, float px, vec3 own, out vec3 n) {
    const vec2 E = 0.5 * sheetE(); const bool lr = abs(way.x) > abs(way.y); const float D = g.fr[1].y, u = lr ? p.y : p.x, z = -p.z, U = (lr ? E.y : E.x), v = U - abs(u); const vec3 t = lr ? vec3(0, 1, 0) : vec3(1, 0, 0); n = vec3(way, 0); vec3 col = own; if (!onBars()) return col;
    const float fine = clamp(1.6 - px / 6.0, 0.0, 1.0); const vec2 w = vec2(u, z) * 1.4; const float th = 0.5 + 0.25 * (cos(w.x) + cos(w.y)); col *= 1.0 - 0.10 * fine * th; n += t * 0.10 * fine * sin(w.x) + vec3(0, 0, 0.10 * fine * sin(w.y));
    // it comes over the round edge
    const float R = g.fr[1].x; if (z < R) n.z += (1.0 - z / R) * 0.9;
    const int side = lr ? (p.x < 0.0 ? 2 : 3) : (p.y < 0.0 ? 0 : 1); const float k = stapleAt(u + U, side); n.z += 0.10 * k * smoothstep(0.1 * D, 0.6 * D, z) * g.fr[2].y; n += t * 0.12 * sin(6.2831 * (u + U) / g.fr[2].x) * smoothstep(0.0, 0.5 * D, z) * min(g.fr[2].y, 1.5);
    const float F = g.fr[1].z; if (lr && F > 0.0) { // the flap
        const float edge = (0.18 + 0.75 * z / D) * D * 0.95 + 1.5 * sin(z * 0.11), d = edge - v, a = max(px * 0.6, 0.7); const float s = sign(u); col *= 1.0 - ((0.30 + 0.30 * F) * exp(min(d, 0.0) / (2.5 + a)) + 0.22 * F * exp(min(d, 0.0) / (12.0 + a))) * step(d, 0.0); if (d > 0.0) { n += t * -s * 0.9 * F * exp(-d / 5.0); col *= 1.0 + 0.12 * F * exp(-d / 5.0); n += t * s * 0.2 * F * sin(d * 0.16 + z * 0.05) * exp(-d / 40.0); col *= 1.0 - 0.45 * F * exp(-abs(v - 0.35 * edge) / a) * 0.5; } }
    else if (!lr && F > 0.0) { const float d = v - 0.5 * z; col *= 1.0 - 0.3 * F * exp(-abs(d) / max(px, 1.5)); n += t * sign(u) * 0.35 * F * exp(-d * d / 60.0) * sign(d); }
    if (g.fr[2].w > 1.5) { // staples, 11 mm wide, right where the cloth is drawn to
        const float a = max(px, 0.6), x = (1.0 - k) * 0.5; const float half_ = 27.0 / g.fr[2].x * 3.14159; const float in_ = 1.0 - smoothstep(-0.25, 0.25, abs(acos(clamp(k, -1.0, 1.0))) - half_), zz = abs(z - 0.72 * D); col *= 1.0 - 0.45 * in_ * (1.0 - smoothstep(2.0, 5.0 + a, abs(z - 0.72 * D - 2.0))); col = mix(col, vec3(0.62, 0.63, 0.66), in_ * (1.0 - smoothstep(1.6, 1.6 + a, zz))); if (zz < 2.0 && in_ > 0.5) n.z += -0.6 * (z - 0.72 * D) / 2.0; }
    n = normalize(n); return col * (1.0 - 0.35 * smoothstep(0.75, 1.0, z / D));
}
// What the canvas leaves of a light on the wall D behind it. p from the corner; ang: how wide the light looks
float leaves(vec2 p, vec3 L, float ang) { const float D = g.fr[1].y; if (L.z <= 0.02) return 0.0; const vec2 to = L.xy / L.z * D; vec2 w; float a = 0.0, b = 1.0; for (int i = 0; i < 9; i++) { const float m = mix(a, b, 0.36), n = mix(a, b, 0.64); if (rimOf(p + to * m, w) < rimOf(p + to * n, w)) b = n; else a = m; } const float o = rimOf(p + to * 0.5 * (a + b), w); /* the closest the way to the light comes to the canvas */ const float s = 5.0 + 0.10 * D + D / L.z * ang; return smoothstep(-s, s, o + s * 0.4); }
