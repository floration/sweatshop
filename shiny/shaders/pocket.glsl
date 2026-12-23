// A hollow inside a stone, shared by the traced picture, the photons and the quick view. The same rules run on the processor in src/pocket.h.
// It sits in the plane list right after the stone's own facets. at: where. Center and radius; (planes, nanometers, filling, its index);
// then an axis; a second axis; (the filling's Sellmeier curve if it has one, how rough the laser left it); a spare; then the planes of a faceted hole.
const int PK_BUBBLE = 1, PK_FACET = 2, PK_GAP = 3, PK_GRID = 4, PK_SHIFT = 5, PK_SHEET = 6, IN_WATER = 5, IN_RUBY = 6, IN_RUTILE = 7, IN_GOLD = 8;
bool wall(int at, int kind, vec3 p, vec3 d, bool ins, out float t, out vec3 m) {   // the next wall of the pocket, from the stone or from inside the hollow. m: across the wall, the way the ray is going
    vec4 c = pl[at * 2]; t = 1e9; m = d;
    if (kind == PK_GAP || kind == PK_SHEET) { vec3 ax = pl[at * 2 + 2].xyz; float dn = dot(d, ax); if (abs(dn) < 1e-6) return false; t = dot(c.xyz - p, ax) / dn; vec3 x = p + d * t - c.xyz; m = dn > 0. ? ax : -ax; return t > 1e-4 && dot(x, x) < c.w * c.w; }
    if (kind == PK_FACET) {
        int n = int(pl[at * 2 + 1].x + .5); float t0 = -1e9, t1 = 1e9; vec3 a = d, b = d; for (int i = 0; i < n; i++) { vec4 P = pl[(at + 3 + i) * 2]; float dn = dot(P.xyz, d), x = P.w - dot(P.xyz, p); if (abs(dn) < 1e-7) { if (x < 0. && !ins) return false; continue; } x /= dn; if (dn < 0.) { if (x > t0) { t0 = x; a = -P.xyz; } } else if (x < t1) { t1 = x; b = P.xyz; } }
        if (ins) { t = max(t1, 0.); m = b; return true; } t = t0; m = a; return t0 > 1e-4 && t0 < t1;
    }
    vec3 v = p - c.xyz; float b = dot(v, d), D = b * b - dot(v, v) + c.w * c.w; if (ins) { t = max(-b + sqrt(max(D, 0.)), 0.); m = normalize(v + d * t); return true; } if (D <= 0.) return false; t = -b - sqrt(D); m = -normalize(v + d * t); return t > 1e-4;
}
float fillN(int at, float l) { vec4 s = pl[at * 2 + 4]; float l2 = l * l * 1e-6; return s.x > 0. ? sqrt(max(1. + s.x * l2 / (l2 - s.y), .01)) : pl[at * 2 + 1].w; }   // l in nanometers
float fillBell(float l, float m, float s) { l = (l - m) / s; return exp(-.5 * l * l); }
float fillAbsorb(int f, float l) { return f == IN_RUBY ? 2.4 * fillBell(l, 415., 42.) + 2. * fillBell(l, 550., 42.) + 1.2 * fillBell(l, 480., 34.) : f == IN_RUTILE ? .5 * fillBell(l, 400., 32.) : 0.; }
float goldBack(float l, float ci) { return mix(mix(.36, .97, smoothstep(470., 590., l)), 1., pow(1. - ci, 5.)); }
vec2 film(float ci, float n, float ng, float nm, float l) {   // a flat gap thinner than a few waves: what the two walls send back together, for both polarizations. Past the critical angle light still leaks across if the gap is thin enough
    float kk = n * n * (1. - ci * ci), z = 6.2831853 * nm / l;
    if (kk < ng * ng) { float ct = sqrt(1. - kk / (ng * ng)), s = sin(z * ng * ct); vec2 a = vec2((n * ci - ng * ct) / (n * ci + ng * ct), (ng * ci - n * ct) / (ng * ci + n * ct)), R = a * a, f = 4. * R * s * s; return f / max((1. - R) * (1. - R) + f, 1e-9); }
    float w = sqrt(kk - ng * ng), e = exp(-2. * z * w); w /= n; vec2 c = cos(4. * vec2(atan(w, ci), atan(w, ng * ng / (n * n) * ci))); return (1. - e) * (1. - e) / max(1. - 2. * e * c + e * e, 1e-9);
}
vec3 lattice(int i, out float d) {   // the planes a cubic grid of holes can be sliced into, and how far apart they lie
    if (i < 3) { d = 1.; return vec3(i == 0, i == 1, i == 2); }
    if (i < 9) { d = .70710678; float s = (i & 1) == 1 ? d : -d; int a = (i - 3) / 2; return a == 0 ? vec3(d, s, 0.) : a == 1 ? vec3(d, 0., s) : vec3(0., d, s); }
    d = .57735027; return vec3((i & 1) == 1 ? d : -d, (i & 2) == 2 ? d : -d, d);
}
float spacing(int at, int kind, vec3 p) { return kind == PK_SHIFT ? 1. + .35 * dot(p - pl[at * 2].xyz, pl[at * 2 + 2].xyz) / pl[at * 2].w : 1.; }   // a rainbow grid is wider at the top than at the bottom
float grid(int at, vec3 k, float l, float pick, float wide, float scale, out vec3 h) {   // Bragg's law: each set of planes mirrors only the waves that fit its spacing. Returns how quickly this ray is mirrored away, and off which planes. wide: how strict the fit is; the quick view, with its three colors, has to be looser
    vec3 e3 = pl[at * 2 + 2].xyz, e1 = pl[at * 2 + 3].xyz, e2 = cross(e3, e1), c = vec3(dot(k, e1), dot(k, e2), dot(k, e3)); float nm = pl[at * 2 + 1].y * scale, r = pl[at * 2 + 4].z, sum = 0., w[13]; h = e3; const float most = 14. / (1. + 5. * r) * exp(-2.5 * r * r); wide *= 1. + 5. * r;   // wobbly holes smear the fit and weaken it
    for (int i = 0; i < 13; i++) { float d; vec3 n = lattice(i, d); float x = (2. * nm * d * abs(dot(c, n)) / l - 1.) / wide; w[i] = most * exp(-.5 * x * x); sum += w[i]; } pick *= sum;
    for (int i = 0; i < 13; i++) { pick -= w[i]; if (pick <= 0.) { float d; vec3 n = lattice(i, d); h = e1 * n.x + e2 * n.y + e3 * n.z; break; } } return sum;
}
