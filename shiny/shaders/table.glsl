// The things around the stone in the lab's table view, and the lamp that lights them. Include after optics.glsl.
// u.lamp: which way the lamp is, and how far. u.tab: on, view (0 everything, 1 the bare light coming in, 2 only what the stone throws), left of this pixel is view 1
const int T_NONE = 0, T_TABLE = 1, T_CARD = 2, T_PLASTER = 3, T_STEEL = 4, T_PAINT = 5;
const vec4 BALLS[3] = vec4[3](vec4(1.62, .38, .30, .38), vec4(-1.42, .30, .80, .30), vec4(.92, .22, 1.30, .22));
struct Hit { float t; int id; vec3 n; };
Hit things(vec3 p, vec3 d) {
    Hit h = Hit(1e9, T_NONE, vec3(0)); if (d.y < -1e-5) { float t = -p.y / d.y; if (t > 1e-4) h = Hit(t, T_TABLE, vec3(0, 1, 0)); }
    if (abs(d.z) > 1e-5) { float t = (-1.9 - p.z) / d.z; vec2 x = p.xy + d.xy * t; if (t > 1e-4 && t < h.t && abs(x.x) < 2.1 && x.y > 0. && x.y < 1.75) h = Hit(t, T_CARD, vec3(0, 0, -sign(d.z))); }
    for (int i = 0; i < 3; i++) { vec3 o = p - BALLS[i].xyz; float r = BALLS[i].w, b = dot(o, d), c = dot(o, o) - r * r, D = b * b - c; if (D <= 0.) continue; float t = -b - sqrt(D); if (t > 1e-4 && t < h.t) h = Hit(t, T_PLASTER + i, (o + d * t) / r); }
    return h;
}
bool blocked(vec3 p, vec3 d, float far) { return things(p, d).t < far; }
vec3 paint(int id, vec3 X) {
    if (id == T_PLASTER) return vec3(.78, .76, .72); if (id == T_PAINT) return vec3(.05, .26, .42); if (id == T_CARD) return vec3(.80);
    if (abs(X.x) < 2.85 && X.z < 1.95) { vec2 c = abs(fract(X.xz * 2. + .5) - .5) * .5; float ink = 1. - smoothstep(.004, .008, min(c.x, c.y)); return vec3(.74, .73, .71) * (1. - .04 * vnoise(X * 40.)) * mix(vec3(1), vec3(.72, .84, .92), ink); }   // squared paper
    float gr = vnoise(vec3(X.x * .9, 3., X.z * 9.)) * .6 + vnoise(vec3(X.x * 3., 7., X.z * 40.)) * .4; return mix(vec3(.10, .052, .030), vec3(.19, .105, .060), gr);   // the bench
}
// ---- the lamp
float lampAng() { return mode == 1 ? .0047 : mode == 2 ? .03 : .022; }   // how big it looks from the stone, as a radius in radians: the sun really is that small
float lampE() { return mode == 2 ? 6. : mode == 4 ? 11. : 7.5; }
float spot(vec3 X) { vec3 v = X - center(); float r = q.sell.w * q.info.w * 1.06; return 1. - smoothstep(r, r + .30, length(v - u.lamp.xyz * dot(v, u.lamp.xyz))); }   // a hood keeps the light on the stone, so what the stone throws falls in the dim around it
float lampSpec() { return mode == 1 ? planck(5500.) : mode == 2 ? planck(1900.) : mode == 4 ? uvLamp() : planck(4300.); }
float fillSpec() { return mode == 1 ? .055 * planck(9500.) : mode == 2 ? .032 * planck(1900.) : mode == 4 ? .045 * uvLamp() : .055 * planck(5200.); }
vec3 lampPoint(vec2 r) { float a = 2. * PI * r.x, s = sqrt(r.y) * lampAng() * u.lamp.w; vec3 x = perp(u.lamp.xyz); return vec3(0, .6, 0) + u.lamp.xyz * u.lamp.w + (x * cos(a) + cross(u.lamp.xyz, x) * sin(a)) * s; }
vec3 lampRGB, fillRGB; void loadLamp() { vec3 a = vec3(0), b = vec3(0); for (int i = 0; i < 38; i++) { setLam(385. + float(i) * 10.); vec3 c = cmf(lam) * 10. / 106.857; a += c * lampSpec(); b += c * fillSpec(); } lampRGB = toRGB(a); fillRGB = toRGB(b); }
float lampDisc(vec3 d) { const float a = .15; return dot(d, u.lamp.xyz) > 1. - .5 * a * a ? .18 * lampE() * lampSpec() / (PI * a * a) : 0.; }   // the lamp as seen in a facet, for the picture of the stone only: widened, or it would be a speck, and dimmed, or it would blind you
bool stoneAt(vec3 X, vec3 d) { vec3 o = toLocal(X - center()) / q.info.w; d = toLocal(d); if (dot(o, d) > 0. && dot(o, o) > q.sell.w * q.sell.w) return false; if (length(cross(o, d)) > q.sell.w) return false; float t; return enter(o, d, t) >= 0; }
vec3 lit(int id, vec3 X, vec3 N, vec3 lampP, bool stone, bool direct) {   // plain light on a matte thing. Where the stone is in the way there is none: whatever gets past it arrives as photons instead
    if (!direct) return vec3(0); vec3 v = lampP - X; float r2 = dot(v, v), r = sqrt(r2), c = dot(N, v) / r, sh = 0., sp = spot(X); v /= r; if (c > 0. && sp > 0. &&!blocked(X + N * 1e-3, v, r) && !(stone && stoneAt(X, v))) sh = sp * c * lampE() * u.lamp.w * u.lamp.w / (r2 * PI);
    float ao = 1.; for (int i = 0; i < 3; i++) if (id != T_PLASTER + i) { vec3 w = BALLS[i].xyz - X; float d2 = dot(w, w); ao *= 1. - .9 * max(dot(N, w) / sqrt(d2), 0.) * min(BALLS[i].w * BALLS[i].w / d2, 1.); }
    vec3 L = lampRGB * sh + fillRGB * ao; return L * paint(id, X);
}
bool onScreen(vec3 X, vec3 N, out vec2 ndc) {   // can the camera see this point? The stone itself does not count: it is laid over the picture later
    vec3 v = X - u.cam.xyz; float z = dot(v, u.camF.xyz), l = length(v); ndc = vec2(9); if (z < .1 || dot(N, v) >= 0.) return false; ndc = vec2(dot(v, u.camR.xyz) / (z * u.camR.w), -dot(v, u.camU.xyz) / (z * u.camU.w)); return max(abs(ndc.x), abs(ndc.y)) < 1. && !blocked(X + N * 1e-3, -v / l, l);
}
