// sun, shadows and surfaces. Everything that stands still is in one shadow map, drawn once when a level loads; the balls and the
// player are spheres and capsules, whose soft shadows are worked out exactly
struct Caster { vec4 a, b, c, d; };   // see render.h
layout(set = 0, binding = 1, std430) readonly buffer Cast { uvec4 n; vec4 body, guy; Caster s[]; } C;      // the balls come first (up to n.y), then the player (up to n.z), then the man with the book (up to n.x). body, guy: a sphere round all of the player, all of him
layout(set = 0, binding = 2) uniform sampler2DShadow shMap;

float shTap(vec3 q, vec2 o) { return textureLod(shMap, vec3(q.xy + o * U.sh.x, q.z), 0.0); }
float mapVis(vec3 p, vec3 n, bool fine) {
    vec4 c = U.svp * vec4(p + n * U.sh.y * 1.8 + U.sun.xyz * 0.02, 1.0); vec3 q = vec3(c.xy * 0.5 + 0.5, c.z);
    if (any(lessThan(q, vec3(0.0))) || any(greaterThan(q, vec3(1.0)))) return deckVis(p);
    if (!fine) return (shTap(q, vec2(-0.7, 0.4)) + shTap(q, vec2(0.7, -0.4))) * 0.5;
    float r = max(1.4, 0.022 / U.sh.y), v = 0.0; for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) v += shTap(q, vec2(x, y) * r) * (x == 0 ? 2.0 : 1.0) * (y == 0 ? 2.0 : 1.0);
    return v / 16.0;
}
const float SOFT = 0.022;      // how wide the sun is
// worn: the boots sit inside the player's own capsules, so only what is well above them counts
float blobVis(vec3 q, float r, bool worn) { vec3 L = U.sun.xyz; float t = dot(q, L), d = length(q - L * t), w = max(t * SOFT, 0.003); return 1.0 - (1.0 - smoothstep(r - w, r + w, d)) * (worn ? smoothstep(r * 0.85, r * 1.35, t) : smoothstep(0.0, r * 0.25, t)); }
float oneVis(int i, vec3 p, bool worn) {
    vec3 L = U.sun.xyz; Caster k = C.s[i]; vec3 q = k.a.xyz - p;
    if (k.b.w > 0.5) { vec3 u = k.c.xyz - k.a.xyz; float uu = dot(u, u), uL = dot(u, L), D = uu - uL * uL; q += u * clamp(D > 1e-6 ? (uL * dot(L, q) - dot(u, q)) / D : 0.0, 0.0, 1.0); }
    return blobVis(q, k.a.w, worn);
}
bool inWay(vec4 s, vec3 p) { vec3 q = s.xyz - p; float t = dot(q, U.sun.xyz), r = s.w + max(t, 0.0) * SOFT + 0.01; return t > -s.w && dot(q, q) - t * t < r * r; }
float bodyVis(vec3 p, int skip, bool worn) {
    float v = 1.0; for (int i = 0; i < int(C.n.y); i++) if (i != skip) v *= oneVis(i, p, worn);
    if (C.n.z > C.n.y && inWay(C.body, p)) for (int i = int(C.n.y); i < int(C.n.z); i++) v *= oneVis(i, p, worn);
#ifndef OWN_GUY
    if (C.n.x > C.n.z && inWay(C.guy, p)) for (int i = int(C.n.z); i < int(C.n.x); i++) v *= oneVis(i, p, false);
#endif
    return v;
}
float bodyVis(vec3 p, int skip) { return bodyVis(p, skip, false); }
// how much of the sky the balls and boots hide from here: the dark spot right under them
float oneAO(int i, vec3 p, vec3 n, float w) {
    Caster k = C.s[i]; vec3 q = k.a.xyz - p; if (k.b.w > 0.5) { vec3 u = k.c.xyz - k.a.xyz; q += u * clamp(-dot(u, q) / max(dot(u, u), 1e-6), 0.0, 1.0); }
    if (k.d.x > 0.5) w *= mix(0.6, 1.5, smoothstep(k.a.w * 0.9, k.a.w, length(q)));      // a trash can: light falls in, and little gets under it
    float d = max(length(q), k.a.w), h = k.a.w / d; return 1.0 - min(0.9 * w * clamp(dot(n, q / d) * 0.8 + 0.2, 0.0, 1.0) * h * h, 0.92);
}
float bodyAO(vec3 p, vec3 n, int skip) {
    float a = 1.0, near = 1.0 - smoothstep(C.body.w + 0.6, C.body.w + 1.4, distance(p, C.body.xyz)); for (int i = 0; i < int(C.n.y); i++) if (i != skip) a *= oneAO(i, p, n, 1.0);
    if (near > 0.0) for (int i = int(C.n.y); i < int(C.n.z); i++) a *= oneAO(i, p, n, near);
#ifndef OWN_GUY
    if (C.n.x > C.n.z) { near = 1.0 - smoothstep(C.guy.w + 0.5, C.guy.w + 1.2, distance(p, C.guy.xyz)); if (near > 0.0) for (int i = int(C.n.z); i < int(C.n.x); i++) a *= oneAO(i, p, n, near * 0.8); }
#endif
    return a;
}
float sunVis(vec3 p, vec3 n) { return mapVis(p, n, true) * bodyVis(p, -1); }

struct Surf { vec3 alb, n; float rough, spec, ao, wrap; };
vec3 light(Surf s, vec3 p, float vis) {
    float open = decks(p, s.n); vec3 amb = mix(vec3(0.40, 0.375, 0.335) * U.sun.w, ambient(s.n), open) * s.ao; s.ao *= open;      // below the bridges what is missing from the sky comes back off the sunny floor beside them
    vec3 V = normalize(U.cam.xyz - p), L = U.sun.xyz, H = normalize(L + V); float nl = dot(s.n, L), nv = max(dot(s.n, V), 1e-3), nh = max(dot(s.n, H), 0.0), vh = max(dot(V, H), 0.0), a = s.rough * s.rough, a2 = a * a;
    float d = nh * nh * (a2 - 1.0) + 1.0, D = a2 / (3.14159 * d * d), l = max(nl, 0.0), G = 0.5 / max(l * sqrt(nv * nv * (1.0 - a2) + a2) + nv * sqrt(l * l * (1.0 - a2) + a2), 1e-4), F = 0.04 + 0.96 * pow(1.0 - vh, 5.0);
    vec3 c = s.alb * (U.sunCol.rgb * vis * max((nl + s.wrap) / (1.0 + s.wrap), 0.0) + amb);
    c += U.sunCol.rgb * vis * l * min(D * G * F, 12.0) * s.spec;
    vec4 r = s.rough * vec4(-1.0, -0.0275, -0.572, 0.022) + vec4(1.0, 0.0425, 1.04, -0.04); float k = min(r.x * r.x, exp2(-9.28 * nv)) * r.x + r.y; vec2 E = vec2(-1.04, 1.04) * k + r.zw;
    return c + around(reflect(-V, s.n), s.rough) * (0.04 * E.x + E.y) * s.spec * s.ao * mix(0.55, 1.0, vis);
}
