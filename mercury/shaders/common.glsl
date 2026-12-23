// Shared by every scene shader. Positions are in the board's own space; u.rot turns a direction from there into the room.
layout(push_constant) uniform PC { vec4 a, b; } pc;
struct Tile { vec4 h; vec4 s; };   // h: floor height, slope x, slope z, highest mercury   s: type, state, direction or ice, color mask
layout(std430, set = 0, binding = 0) readonly buffer UB { mat4 vp; mat4 rot; vec4 cam, dim, thA, thB, thC, sun, misc; } u;   // dim: board size, picture size   misc: time, backdrop, how much of it   rot's last column: the point the board tilts about
layout(std430, set = 0, binding = 1) readonly buffer TB { Tile t[]; } tb;
layout(set = 0, binding = 2) uniform sampler2D blobTex;

const int T_VOID = 0, T_FLOOR = 1, T_WALL = 2, T_POST = 3, T_GRATE = 4, T_COMB = 5, T_DYE = 6, T_WASH = 7, T_COLD = 8, T_HEAT = 9, T_PAD = 10, T_DOOR = 11, T_GATE = 12, T_BELT = 13, T_GOAL = 14, T_RAMP = 15, T_PORTAL = 16, T_MAGNET = 17, T_CRUMBLE = 18, T_SPRING = 19;
vec3 doorColor(float id) { return id < 0.5 ? vec3(1, .55, .05) : id < 1.5 ? vec3(.7, .3, 1) : id < 2.5 ? vec3(.2, 1, .5) : id < 3.5 ? vec3(.25, .65, 1) : vec3(1, .28, .42); }   // 3 and 4 are the shutters
const float PI = 3.14159265;

float hash(vec2 p) { vec3 q = fract(vec3(p.xyx) * 0.1031); q += dot(q, q.yzx + 33.33); return fract((q.x + q.y) * q.z); }
float noise(vec2 p) { vec2 i = floor(p), f = fract(p); f = f * f * (3 - 2 * f); return mix(mix(hash(i), hash(i + vec2(1, 0)), f.x), mix(hash(i + vec2(0, 1)), hash(i + vec2(1, 1)), f.x), f.y); }
vec3 maskColor(int m) { const vec3 C[8] = vec3[8](vec3(.80, .86, .92), vec3(1, .05, .035), vec3(.05, .85, .13), vec3(1, .62, .02), vec3(.035, .18, 1), vec3(1, .06, .62), vec3(.03, .80, .95), vec3(1, 1, 1)); return C[m & 7]; }
vec3 toRoom(vec3 d) { return mat3(u.rot) * d; }

float box2(vec2 p, vec2 c, vec2 h, float s) { vec2 d = smoothstep(h + s, h - s, abs(p - c)); return d.x * d.y; }
// The room: a dark studio with soft boxes overhead, a strip light on each side, and the menu's silk wave wrapped round the horizon.
vec3 env(vec3 d, float rough) {
    float s = 0.03 + rough * 0.7, y = d.y;
    vec3 c = mix(u.thB.rgb * 0.9, u.thA.rgb * 1.5, smoothstep(-0.1, 0.75, abs(y)));
    c += u.thB.rgb * exp(-abs(y - 0.06) * (9 - 5 * rough)) * 1.3;
    if (y < 0) c *= exp(y * 1.4);
    float az = atan(d.x, d.z);
    for (int i = 0; i < 3; i++) { float w = 0.16 + 0.10 * float(i) + 0.07 * sin(az * 2 + u.misc.x * 0.22 + float(i) * 1.7) + 0.03 * sin(az * 5 - u.misc.x * 0.31 + float(i)); c += u.thC.rgb * exp(-abs(y - w) * mix(70, 10, rough)) * mix(0.55, 0.12, rough); }
    if (y > 0.02) {
        vec2 p = d.xz / (y + 0.12);
        float fade = 1 / (1 + rough * 3.0);
        vec2 q = p - vec2(-0.55, -0.55); float panes = max(smoothstep(0.03 + s, 0.0, abs(abs(q.x) - 0.14)), smoothstep(0.03 + s, 0.0, abs(q.y))) * (1 - rough);   // a window: three by two panes
        c += vec3(1.0, 0.98, 0.95) * (box2(q, vec2(0), vec2(0.42, 0.30), s) * (1 - 0.93 * panes) * 3.4 * (0.65 + 0.6 * smoothstep(-0.4, 0.4, -q.x - q.y)) + box2(p, vec2(0.75, -0.2), vec2(0.13, 0.75), s) * 4.0) * fade;
        c += (u.thC.rgb * 0.7 + 0.3) * box2(p, vec2(0.0, 1.35), vec2(1.1, 0.10), s) * 3.0 * fade;
    }
    return c;
}

vec4 blobAt(vec2 xz) { return textureLod(blobTex, ((xz + 1.0) * 10.0 + 0.5) / 208.0, 0); }
int tileIx(ivec2 c) { return (c.x < 0 || c.y < 0 || c.x >= int(u.dim.x) || c.y >= int(u.dim.y)) ? -1 : c.y * int(u.dim.x) + c.x; }
float topAt(vec2 xz) { int i = tileIx(ivec2(floor(xz))); if (i < 0) return -50; Tile t = tb.t[i]; if (int(t.s.x) == T_GRATE) return -50; return t.h.x + dot(t.h.yz, fract(xz) - 0.5); }

struct Hit { float t; vec3 n; int kind, tile; vec3 col; };   // kind: 0 nothing, 1 top, 2 side, 3 mercury, 4 splitter
// March the board tile by tile. Tops and sides are exact, mercury is stepped through its height map.
Hit trace(vec3 ro, vec3 rd, float tmax, bool inBlob) {
    Hit h; h.t = tmax; h.n = vec3(0, 1, 0); h.kind = 0; h.tile = -1; h.col = vec3(1);
    vec2 r2 = vec2(abs(rd.x) < 1e-5 ? 1e-5 : rd.x, abs(rd.z) < 1e-5 ? 1e-5 : rd.z), inv = 1 / r2, D = u.dim.xy;
    vec2 a = -ro.xz * inv, b = (D - ro.xz) * inv, mn = min(a, b), mx = max(a, b);
    float t = max(max(mn.x, mn.y), 0), te = min(min(mx.x, mx.y), tmax); if (t >= te) return h;
    ivec2 c = clamp(ivec2(floor(ro.xz + r2 * (t + 1e-4))), ivec2(0), ivec2(D) - 1), st = ivec2(sign(r2)); vec2 dt = abs(inv), nx = (vec2(c) + max(vec2(st), 0) - ro.xz) * inv;
    vec3 en = mn.x > mn.y ? vec3(-st.x, 0, 0) : vec3(0, 0, -st.y); bool first = t <= 0;
    for (int i = 0; i < 40; i++) {
        int ti = c.y * int(D.x) + c.x; Tile T = tb.t[ti]; int ty = int(T.s.x); float t1 = min(min(nx.x, nx.y), te), y0 = ro.y + rd.y * t, best = t1; int kind = 0; vec3 n = en;
        if (ty != T_VOID && ty != T_GRATE) {
            vec2 p0 = ro.xz + r2 * t - vec2(c) - 0.5; float top = T.h.x + dot(T.h.yz, p0);
            if (!first && y0 < top - 1e-3) { if (y0 > top - 1.2) { h.t = t; h.n = en; h.kind = 2; h.tile = ti; return h; } }
            else { float sl = rd.y - dot(T.h.yz, r2); if (sl < 0) { float q = t + max(0, (top - y0) / sl); if (q < best) { best = q; kind = 1; n = normalize(vec3(-T.h.y, 1, -T.h.z)); } } }
            if (ty == T_POST) {
                int di = int(T.s.z); vec2 sx = di == 2 ? vec2(0, 1) : di == 0 ? vec2(0, -1) : di == 1 ? vec2(1, 0) : vec2(-1, 0), lx = vec2(sx.y, sx.x); vec2 o = ro.xz - vec2(c) - 0.5; float s0 = dot(o, sx), s1 = dot(r2, sx), l0 = dot(o, lx), l1 = dot(r2, lx);
                float ta = t, tb2 = best; vec3 wn = en; for (int k = 0; k < 3; k++) { float f0, f1; vec3 pn; if (k < 2) { float sg = k == 0 ? 1 : -1; f0 = sg * l0 - s0 * 0.5 - 0.25; f1 = sg * l1 - s1 * 0.5; vec2 q = normalize(lx * sg - sx * 0.5); pn = vec3(q.x, 0, q.y); } else { f0 = ro.y - T.h.x - 0.6; f1 = rd.y; pn = vec3(0, 1, 0); }
                    if (abs(f1) < 1e-6) { if (f0 > 0) tb2 = -1; continue; } float q = -f0 / f1; if (f1 < 0) { if (q > ta) { ta = q; wn = pn; } } else tb2 = min(tb2, q); }
                if (ta < tb2 && !(first && ta <= t + 1e-4)) { best = ta; kind = 4; n = wn; }
            }
        }
        if (T.h.w > min(y0, ro.y + rd.y * best)) { // mercury somewhere in this tile
            float ds = (best - t) / 9, pd = 1; for (int k = 0; k <= 9; k++) { float q = t + ds * float(k); vec3 p = ro + rd * q; vec4 m = blobAt(p.xz); float d = p.y - m.x; if (inBlob) { if (d > 0.01) inBlob = false; pd = d; continue; }
                if (d < 0 && d > -1.5) { if (k > 0) q -= ds * (-d) / max(pd - d, 1e-4); p = ro + rd * q; float e = 0.05; vec2 g = vec2(blobAt(p.xz + vec2(e, 0)).x - blobAt(p.xz - vec2(e, 0)).x, blobAt(p.xz + vec2(0, e)).x - blobAt(p.xz - vec2(0, e)).x) / (2 * e); h.t = q; h.n = normalize(vec3(-g.x, 1, -g.y)); h.kind = 3; h.tile = ti; h.col = m.yzw; return h; } pd = d; }
        }
        if (kind != 0) { h.t = best; h.n = n; h.kind = kind; h.tile = ti; return h; }
        if (t1 >= te) return h; first = false;
        if (nx.x < nx.y) { t = nx.x; nx.x += dt.x; c.x += st.x; en = vec3(-st.x, 0, 0); } else { t = nx.y; nx.y += dt.y; c.y += st.y; en = vec3(0, 0, -st.y); }
        if (c.x < 0 || c.y < 0 || c.x >= int(D.x) || c.y >= int(D.y)) return h;
    }
    return h;
}

float shadow(vec3 p, vec3 n, vec2 px) {   // a small area light: eight rays, turned a little differently in each pixel
    float s = 0, r0 = fract(52.9829189 * fract(dot(px, vec2(0.06711056, 0.00583715)))) * 6.2831853; vec3 o = p + n * 0.012;
    for (int i = 7; i >= 0; i--) { if (i == 3 && (s < 0.01 || s > 0.49)) return s * 2; // the outer four agree: not on a shadow's edge
        float a = float(i) * 2.39996 + r0, r = sqrt((float(i) + 0.5) / 8.0) * 0.085; s += trace(o, normalize(u.sun.xyz + vec3(cos(a) * r, 0, sin(a) * r)), 6, false).kind == 0 ? 0.125 : 0.0; }
    return s;
}
float contact(vec3 p, vec3 n) {   // how much of the sky is hidden by walls and mercury close by
    float o = 0, a0 = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.00583715, 0.06711056)))) * 2.4; for (int i = 0; i < 12; i++) { float a = float(i) * 2.39996 + a0, r = 0.06 + 0.46 * float(i) / 11.0; vec2 q = p.xz + vec2(cos(a), sin(a)) * r + n.xz * 0.05; float h = max(topAt(q), blobAt(q).x) - p.y - 0.01; o += clamp(h / r, 0, 1.6) * (1 - r * 1.2); }
    return exp(-o * 0.34);
}

struct Surf { vec3 alb, emi; float gloss, metal; vec3 bump; };
float edgeLine(float d, float w) { float a = fwidth(d) + 1e-4; return smoothstep(w + a, w - a, d); }
// What a tile's top looks like at p (0..1 across the tile). same: bits for neighbors of the same kind, so patterns join up.
Surf tileTop(Tile T, ivec2 c, vec2 f, int same, bool cheap) {
    Surf s; int ty = int(T.s.x), mask = int(T.s.w); vec2 g = f - 0.5; float seam = 0.5 - max(abs(g.x), abs(g.y)), time = u.misc.x, st = T.s.y;
    s.alb = vec3(0.37, 0.385, 0.41) * (mod(float(c.x + c.y), 2.0) < 0.5 ? 1.0 : 0.84); s.emi = vec3(0); s.gloss = 0.88; s.metal = 0; s.bump = vec3(0, 1, 0);
    if (!cheap) s.alb *= 0.97 + 0.03 * noise(vec2(c * 7) + f * vec2(3, 60));
    float line = cheap ? smoothstep(0.03, 0.01, seam) : edgeLine(seam, 0.012); s.alb *= 1 - 0.65 * line; s.gloss *= 1 - 0.7 * line;
    // distance to the outline of a patch of same tiles: north 1, east 2, south 4, west 8
    float d = 9; if ((same & 1) == 0) d = min(d, f.y); if ((same & 2) == 0) d = min(d, 1 - f.x); if ((same & 4) == 0) d = min(d, 1 - f.y); if ((same & 8) == 0) d = min(d, f.x);
    vec2 w = vec2(c) + f;
    if (!cheap && (ty == T_FLOOR || ty == T_WALL)) {   // small workmanship: pins in some corners, an engraved ring or a hatch here and there
        float h = hash(vec2(c) + 3.7), r = length(g), aa = fwidth(f.x) + 1e-4; vec2 pn = abs(g) - 0.41; float pin = smoothstep(0.024 + aa, 0.024 - aa, length(pn)) * step(0.45, h), dot0 = smoothstep(0.010 + aa, 0.010 - aa, length(pn - 0.006)) * step(0.45, h);
        if (ty == T_FLOOR) { float ring = smoothstep(0.006 + aa, 0.004, abs(r - 0.30)) + smoothstep(0.005 + aa, 0.003, abs(r - 0.25)) * step(0.3, fract(atan(g.y, g.x) / PI * 6)), hatch = smoothstep(0.10, 0.0, abs(fract((f.x + f.y) * 9) - 0.5) - 0.1) * smoothstep(0.17, 0.165, max(abs(g.x + 0.20), abs(g.y - 0.20))); float cut = h > 0.90 ? ring : h < 0.07 ? hatch : 0; s.alb *= 1 - 0.20 * clamp(cut, 0, 1); }
        s.alb *= 1 - 0.45 * pin; s.alb += 0.25 * dot0 * (ty == T_FLOOR ? 1.0 : 0.3); }
    if (ty == T_WALL) { s.alb = vec3(0.022, 0.024, 0.030); s.gloss = 0.95; float wd = cheap ? 0.02 : max(0.02, fwidth(d) * 1.3), q = smoothstep(wd, 0.0, abs(d - 0.13)); float run = pow(0.5 + 0.5 * sin((w.x + w.y) * 0.55 - time * 1.1), 10); s.emi = u.thC.rgb * q * (0.75 + 1.3 * run) * (0.02 / wd * 0.6 + 0.4); }   // a pulse of light runs along the trim
    else if (ty == T_DOOR) { s.alb = vec3(0.05); float q = smoothstep(0.1, 0.0, abs(fract((w.x + w.y) * 2.0) - 0.5) - 0.2); vec3 k = doorColor(T.s.z); s.alb = mix(s.alb, k * 0.7, q); s.emi = k * q * 0.25; }
    else if (ty == T_DYE || ty == T_WASH) {
        vec3 k = ty == T_WASH ? vec3(.75, .9, 1) : maskColor(mask); float in1 = smoothstep(0.08, 0.10, d), rim = smoothstep(0.03, 0.0, abs(d - 0.09));
        float rip = sin(w.x * 7 + time * 1.6 + 1.6 * sin(w.y * 5 + time)) * sin(w.y * 8 - time * 1.3); if (ty == T_WASH) rip = sin(length(fract(w * 0.5) - 0.5) * 34 - time * 5) * 0.8;
        s.alb = mix(s.alb, k * 0.55, in1); s.emi = k * in1 * (0.20 + 0.10 * rip) + k * rim * 1.6; s.bump = normalize(vec3(rip * 0.05 * in1, 1, rip * 0.05 * in1)); s.gloss = 0.95; }
    else if (ty == T_COLD) {
        float in1 = smoothstep(0.05, 0.08, d), v = 1 - abs(2 * noise(w * 3.1 + 4) - 1), v2 = 1 - abs(2 * noise(w * 8.3) - 1); float cr = pow(v, 9) + 0.6 * pow(v2, 12); s.alb = mix(s.alb, vec3(.55, .80, .92) + cr * 0.35, in1); s.emi = vec3(.12, .5, .8) * in1 * (0.10 + 0.5 * cr) + vec3(.3, .85, 1) * smoothstep(0.03, 0.0, abs(d - 0.06)) * 1.6; s.gloss = 0.6; }
    else if (ty == T_HEAT) {
        float in1 = smoothstep(0.05, 0.08, d), cz = sin(w.y * PI * 8 + 1.5 * sin(w.x * PI)); float coil = smoothstep(0.35, 0.85, cz); float p = 0.8 + 0.2 * sin(time * 2.3 + w.x); s.alb = mix(s.alb, vec3(0.05, 0.04, 0.04), in1); s.emi = (vec3(1, .17, .015) * coil * 3.0 * p + vec3(1, .25, .03) * 0.10) * in1; s.gloss = mix(s.gloss, 0.4, in1); }
    else if (ty == T_PAD) {
        vec3 k = doorColor(T.s.z); float in1 = smoothstep(0.05, 0.07, d); float r1 = smoothstep(0.03, 0.0, abs(d - 0.17)); s.alb = mix(s.alb, vec3(0.09, 0.095, 0.10), in1); s.emi = k * (r1 * (0.7 + 2.0 * st) + in1 * 0.18 * st); }
    else if (ty == T_BELT) {
        int di = int(T.s.z); vec2 q = di == 0 ? vec2(f.x, 1 - f.y) : di == 1 ? vec2(f.y, f.x) : di == 2 ? vec2(f.x, f.y) : vec2(f.y, 1 - f.x); float ch = fract(q.y * 2 - time * 3.0 + abs(q.x - 0.5) * 1.3); float a = smoothstep(0.0, 0.08, ch) * smoothstep(0.42, 0.34, ch) * smoothstep(0.48, 0.40, abs(q.x - 0.5)); s.alb = mix(vec3(0.07, 0.075, 0.085), u.thC.rgb, a * 0.6); s.emi = u.thC.rgb * a * 0.55; s.gloss = 0.55; }
    else if (ty == T_GATE) { vec3 k = maskColor(mask); s.alb = mix(s.alb, k * 0.5, 0.65); s.emi = k * 0.12; }
    else if (ty == T_GOAL) {
        vec3 k = maskColor(mask); float pr = min(st, 1), done = st > 1.5 ? 1.0 : 0.0; float r1 = smoothstep(0.045, 0.0, abs(d - 0.10)), pulse = 0.65 + 0.35 * sin(time * 3 - min(d, 1.0) * 9); s.alb = mix(vec3(0.045, 0.05, 0.06), k * 0.5, 0.25 + 0.5 * done);
        float rings = smoothstep(0.35, 0.5, abs(fract(min(d, 1.0) * 5 - time * 0.6) - 0.5)); s.emi = k * (r1 * (1.6 + 2.0 * pr) + rings * (0.10 + 0.5 * pr) * pulse + done * 0.9); if (mask == 0) s.emi *= vec3(.75, .9, 1.1); s.gloss = 0.92; }
    else if (ty == T_COMB) { s.alb *= 0.55; }
    else if (ty == T_PORTAL) {   // a whirl round the middle of its two by two patch
        vec2 v = f - vec2((same & 2) != 0 ? 1 : 0, (same & 4) != 0 ? 1 : 0); float r = length(v) + 1e-3, in1 = smoothstep(0.05, 0.08, d); vec3 k = T.s.z < 0.5 ? vec3(.5, .32, 1) : vec3(1, .5, .12);
        float arm = 0.5 + 0.5 * sin(atan(v.y, v.x) * 3 + 7 * log(r + 0.12) + time * 4); arm = pow(arm, 3); s.alb = mix(s.alb, vec3(0.012, 0.012, 0.02), in1); s.emi = k * in1 * (arm * smoothstep(1.15, 0.2, r) * 1.3 + 0.9 * exp(-r * r * 14)) * (0.35 + 0.65 * st) + k * smoothstep(0.035, 0.0, abs(d - 0.08)) * 1.8; s.gloss = 0.9; }
    else if (ty == T_MAGNET) {   // rings run inward for a pull, outward for a push, with a minus or a plus in the middle
        bool push = T.s.z > 0.5; vec3 k = push ? vec3(1, .30, .10) : vec3(.45, .80, 1); float r = length(g), disc = smoothstep(0.47, 0.45, r), q = 0.5 + 0.5 * cos((r * 5 - (push ? time : -time) * 1.3) * 2 * PI); q = pow(q, 4) * smoothstep(0.17, 0.24, r) * smoothstep(0.47, 0.36, r);
        float bars = smoothstep(0.12, 0.11, abs(g.x)) * smoothstep(0.035, 0.025, abs(g.y)); if (push) bars = max(bars, smoothstep(0.12, 0.11, abs(g.y)) * smoothstep(0.035, 0.025, abs(g.x))); s.alb = mix(s.alb, vec3(0.03), disc); s.emi = k * (q * 0.9 + bars * 2.2 + smoothstep(0.025, 0.0, abs(r - 0.445)) * 1.2); }
    else if (ty == T_CRUMBLE) {   // sandy plates; the cracks open up and glow before it goes
        vec2 q = w * 2.6; q += 0.35 * vec2(noise(q * 1.3), noise(q * 1.3 + 9)); vec2 i0 = floor(q), fr = fract(q); float d1 = 9, d2 = 9; for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) { vec2 o = vec2(x, y); float e = length(o + vec2(hash(i0 + o), hash(i0 + o + 31)) - fr); if (e < d1) { d2 = d1; d1 = e; } else d2 = min(d2, e); }
        float cr = smoothstep(0.05 + 0.14 * st, 0.01, d2 - d1); s.alb = vec3(0.40, 0.30, 0.19) * (0.75 + 0.35 * hash(i0)) * (1 - 0.85 * cr) * (1 - 0.35 * st); s.emi = vec3(1, .35, .06) * cr * st * 1.6; s.gloss = 0.25; s.alb *= 1 - 0.5 * line; }
    else if (ty == T_SPRING) {   // a plate with chevrons that close in on its middle, and a flash when it fires
        vec3 k = vec3(1, .78, .12); vec2 v = f - vec2((same & 2) != 0 ? ((same & 8) != 0 ? 0.5 : 1.0) : (same & 8) != 0 ? 0.0 : 0.5, (same & 4) != 0 ? ((same & 1) != 0 ? 0.5 : 1.0) : (same & 1) != 0 ? 0.0 : 0.5); float r = max(abs(v.x), abs(v.y)), in1 = smoothstep(0.05, 0.08, d), q = fract(r * 3.2 + time * 1.1);
        float a = smoothstep(0.0, 0.10, q) * smoothstep(0.42, 0.32, q); s.alb = mix(s.alb, vec3(0.07, 0.065, 0.05) + k * a * 0.35, in1); s.emi = k * in1 * (a * 0.55 + 2.2 * st) + k * smoothstep(0.03, 0.0, abs(d - 0.07)) * (1.3 + 3.0 * st); s.gloss = 0.7; }
    else if (ty == T_RAMP) { vec2 k = abs(T.h.y) > abs(T.h.z) ? vec2(f.x, sign(T.h.y)) : vec2(f.y, sign(T.h.z)); float q = smoothstep(0.08, 0.02, abs(fract(k.x * 4) - 0.5) - 0.02); s.alb *= 1 - 0.35 * q; }
    return s;
}
vec3 light(vec3 p, vec3 n, vec3 alb, float sh, float ao) { vec3 up = toRoom(n); vec3 amb = mix(u.thB.rgb * 0.55 + 0.08, u.thC.rgb * 0.17 + vec3(0.36), up.y * 0.5 + 0.5); return alb * (amb * ao + vec3(1.0, 0.96, 0.90) * max(dot(n, u.sun.xyz), 0) * sh * 1.15); }
// Color of whatever a reflected ray met
vec3 shadeHit(vec3 ro, vec3 rd, Hit h, float rough) {
    if (h.kind == 0) return env(toRoom(rd), rough);
    vec3 p = ro + rd * h.t; if (h.kind == 3) { vec3 r = reflect(rd, h.n); return env(toRoom(r), 0.15) * h.col + h.col * 0.04; }
    Tile T = tb.t[h.tile]; ivec2 c = ivec2(floor(p.xz - h.n.xz * 0.01)); vec3 alb, emi; int ty = int(T.s.x);
    if (h.kind == 1) { int same = 0; ivec2 cc = ivec2(h.tile % int(u.dim.x), h.tile / int(u.dim.x)); const ivec2 O[4] = ivec2[4](ivec2(0, -1), ivec2(1, 0), ivec2(0, 1), ivec2(-1, 0)); for (int k = 0; k < 4; k++) { int q = tileIx(cc + O[k]); if (q >= 0 && int(tb.t[q].s.x) == ty && tb.t[q].s.w == T.s.w) same |= 1 << k; } Surf s = tileTop(T, cc, clamp(p.xz - vec2(cc), 0, 1), same, true); alb = s.alb; emi = s.emi; }
    else { alb = ty == T_WALL || ty == T_POST ? vec3(0.03) : ty == T_DOOR ? vec3(0.06) : vec3(0.35); emi = vec3(0); }
    float ao = contact(p, h.n), sh = dot(h.n, u.sun.xyz) > 0 && trace(p + h.n * 0.01, u.sun.xyz, 5, false).kind == 0 ? 1 : 0; vec3 col = light(p, h.n, alb, sh, ao) + emi; vec3 r = reflect(rd, h.n); float f = pow(1 - clamp(-dot(rd, h.n), 0, 1), 5); return col + env(toRoom(r), 0.3) * (0.04 + 0.5 * f) * ao;
}
