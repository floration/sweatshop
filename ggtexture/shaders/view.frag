#version 450
// Draws the texture being edited, the tile preview, or a corridor built from the whole set, with the UI on top.
layout(location = 0) out vec4 o;
layout(set = 0, binding = 0) uniform sampler2D ui;
layout(set = 0, binding = 1) uniform sampler2D tx[42];   // per texture: color + occlusion, normal + rough + metal, glow + height
// slots: 0 to 7 the corridor's wall, tech wall, floor, ceiling, graphic, trim, pillar, lights; 8 the texture being edited; 9, 10 almost clean walls; 11 clean; 12, 13 a second wall and tech wall
layout(push_constant) uniform PC {
    vec4 vp; vec2 pan; float zoom, ang; vec2 size; int mode, map; int slot, flags, count, uik; vec4 cam; float pitch, fov;
} pc;

struct Mat { vec3 al; float ao; vec3 n; float ro, me; vec3 em; float h; };

vec3 env(vec3 r) {
    float y = r.y; vec3 sky = mix(vec3(.42, .46, .54), vec3(1.05, 1.07, 1.1), smoothstep(0., .85, y)), gnd = mix(vec3(.05, .05, .07), vec3(.42, .4, .4), smoothstep(0., .9, -y));
    return mix(gnd, sky, smoothstep(-.05, .05, y));
}
Mat unpackM(vec4 a, vec4 b, vec4 c) {
    Mat m; m.al = a.rgb * a.rgb; m.ao = a.a; m.n.xy = b.xy * 2. - 1.; m.n.z = sqrt(max(.02, 1. - dot(m.n.xy, m.n.xy))); m.n = normalize(m.n); m.ro = b.z; m.me = b.w; m.em = c.rgb * c.rgb; m.h = c.a; return m;
}
#define S(i) unpackM(textureGrad(tx[i * 3], uv, dx, dy), textureGrad(tx[i * 3 + 1], uv, dx, dy), textureGrad(tx[i * 3 + 2], uv, dx, dy))
Mat sampleSlot(int s, vec2 uv, vec2 dx, vec2 dy) {
    if (s == 0) return S(0); if (s == 1) return S(1); if (s == 2) return S(2); if (s == 3) return S(3);
    if (s == 4) return S(4); if (s == 5) return S(5); if (s == 6) return S(6); if (s == 7) return S(7);
    if (s == 9) return S(9); if (s == 10) return S(10); if (s == 11) return S(11); if (s == 12) return S(12); return S(13);
}
float ggx(float nh, float ro) { float a2 = ro * ro; a2 *= a2; float d = nh * nh * (a2 - 1.) + 1.; return min(6., a2 / (4. * d * d + 1e-4)); }

vec3 envStudio(vec3 r) { return mix(vec3(.17, .18, .2), vec3(1., 1.02, 1.06), smoothstep(0., 1., (r.y * .5 + .38) / .85)); }
// ---- relief: heights in texture units from the height map; directions that do not tile end in nothing
Mat sampleCur(vec2 uv, vec2 dx, vec2 dy) { return S(8); }
float heightAt(vec2 p, float lod) {
    vec2 uv = p / pc.size; if (((pc.flags & 1) == 0 && (uv.x < 0. || uv.x > 1.)) || ((pc.flags & 2) == 0 && (uv.y < 0. || uv.y > 1.))) return -200.;
    return (textureLod(tx[26], uv, lod).a - .50196) * 128.;
}
float shadow(vec2 p, float h, vec3 L, float lod) {   // L: x right, y up, z out of the wall
    vec2 d = vec2(L.x, -L.y) / max(length(L.xy), 1e-3); float k = L.z / max(length(L.xy), 1e-3), occ = 0., r = 1.6;
    for (int i = 0; i < 18; i++) { occ = max(occ, (heightAt(p + d * r, lod) - h - r * k - .4) / (1.5 + r * .3)); r = r * 1.2 + .6; } return 1. - clamp(occ, 0., 1.);
}
vec3 flatLit(Mat m, float sh) {
    vec3 L = normalize(vec3(cos(pc.ang) * .75, sin(pc.ang) * .75, .8)), V = vec3(0, 0, 1), H = normalize(L + V); float nl = max(0., dot(m.n, L));
    vec3 F = mix(vec3(.04), m.al, m.me), r = m.n * (2. * m.n.z) - V;
    vec3 c = m.al * (1. - m.me) * (.4 * m.ao * (1. + .45 * m.n.y) + .92 * nl * sh * mix(1., m.ao, .35)) + F * ggx(max(0., dot(m.n, H)), m.ro) * nl * sh + envStudio(r) * F * (m.ao * (.4 + .6 * sh) * (1.25 - m.ro * .6)) + m.em * 1.25;
    return sqrt(clamp(c, 0., 1.));
}
// ---- the texture as an endless wall seen at an angle, with real depth: the view ray is walked through the height map
vec3 wall(vec2 fc) {
    vec2 q = (fc - pc.vp.xy - pc.vp.zw * .5) / pc.vp.w; float cy = cos(pc.cam.x), sy = sin(pc.cam.x), cp = cos(pc.cam.y), sp = sin(pc.cam.y), dist = pc.cam.z;
    vec3 back = vec3(sy * cp, sp, cy * cp), tg = vec3(pc.pan.x, -pc.pan.y, 0), eye = tg + back * dist, ri = normalize(cross(vec3(0, 1, 0), back)), up = cross(back, ri), rd = normalize(-back + (ri * q.x - up * q.y) * pc.fov);
    vec3 bg = vec3(.12, .125, .135); if (rd.z > -.02) return bg;
    const float TOPH = 40., LOWH = -50.; const int N = 36; vec3 p = eye + rd * ((TOPH - eye.z) / rd.z), st = rd * ((LOWH - TOPH) / rd.z / float(N)); float t0 = length(p - eye), px = t0 * pc.fov / pc.vp.w * .6, cs = abs(rd.z), lod = log2(max(1., px / sqrt(cs)));
    float hp = 0., zp = TOPH; vec3 a = p; int i = 0; for (; i < N; i++) { float h = heightAt(vec2(p.x, -p.y), lod); if (h >= p.z) { hp = h; break; } a = p; zp = p.z - h; p += st; }
    if (i > 0 && i < N) { vec3 lo = a, hi = p; for (int k = 0; k < 5; k++) { vec3 m = (lo + hi) * .5; if (heightAt(vec2(m.x, -m.y), lod) >= m.z) hi = m; else lo = m; } p = hi; }
    vec2 tp = vec2(p.x, -p.y), uv = tp / pc.size; if (((pc.flags & 1) == 0 && (uv.x < 0. || uv.x > 1.)) || ((pc.flags & 2) == 0 && (uv.y < 0. || uv.y > 1.))) return bg;
    vec3 g = abs(rd - vec3(0, 0, rd.z)) / cs; vec2 w = vec2(px) * (1. + vec2(g.x, g.y)) / pc.size; Mat m = sampleCur(uv, vec2(w.x, 0), vec2(0, w.y));
    vec3 V = -rd, N3 = m.n, lp = tg + normalize(vec3(cos(pc.ang) * .8, sin(pc.ang) * .8, .85)) * dist * .95, ld = lp - p, L = normalize(ld), H = normalize(L + V); float nl = max(0., dot(N3, L)), at = 1.45 / (.45 + dot(ld, ld) / (dist * dist) * .75), sh = shadow(tp, p.z, L, lod);
    vec3 F0 = mix(vec3(.04), m.al, m.me), F = F0 + (max(vec3(1. - m.ro), F0) - F0) * pow(1. - max(0., dot(N3, V)), 5.), R = reflect(rd, N3);
    vec3 c = m.al * (1. - m.me) * (.26 * m.ao * (1. + .5 * N3.y) + .8 * nl * sh * at * mix(1., m.ao, .3)) + F * ggx(max(0., dot(N3, H)), max(m.ro, .14)) * nl * sh * at * 1.3 + envStudio(R) * F * m.ao * (1.2 - m.ro * .7) * mix(.35, 1., at / 1.8) + m.em * 1.35;
    float r2 = length(p - eye) / dist; c = mix(c, c * .25 + bg * bg * .4, smoothstep(1.6, 5., r2)); return sqrt(clamp(c / (1. + c * .18) * 1.1, 0., 1.));
}
vec3 view2d(vec2 fc) {
    vec3 bg = vec3(.135, .142, .138); vec2 p = pc.pan + (fc - pc.vp.xy - pc.vp.zw * .5) / pc.zoom, uv = p / pc.size; vec2 g = vec2(1. / pc.zoom) / pc.size;
    bool tx_ = (pc.flags & 1) != 0, ty_ = (pc.flags & 2) != 0; float dim = 1.; ivec2 c = ivec2(floor(uv));
    vec2 grid = abs(fract(fc / 32.) - .5); bg += step(.484, max(grid.x, grid.y)) * .014;
    if (!tx_ && c.x != 0) return bg; if (!ty_ && c.y != 0) return bg;
    if (pc.mode == 0) { if (c != ivec2(0)) dim = .34; } else if (pc.count > 0 && (c.x < 0 || c.y < 0 || c.x >= pc.count || c.y >= pc.count)) return bg;
    if (!tx_) uv.x = clamp(uv.x, .5 / pc.size.x, 1. - .5 / pc.size.x); if (!ty_) uv.y = clamp(uv.y, .5 / pc.size.y, 1. - .5 / pc.size.y);
    Mat m = sampleCur(uv, vec2(g.x, 0), vec2(0, g.y)); vec3 r;
    if (pc.map == 0) r = flatLit(m, shadow(uv * pc.size, (m.h - .50196) * 128., normalize(vec3(cos(pc.ang) * .75, sin(pc.ang) * .75, .8)), log2(max(1., 1. / pc.zoom)))); else if (pc.map == 1) r = sqrt(m.al); else if (pc.map == 2) r = m.n * .5 + .5; else if (pc.map == 3) r = vec3(m.h); else if (pc.map == 4) r = vec3(m.ro); else if (pc.map == 5) r = vec3(m.me); else if (pc.map == 6) r = vec3(m.ao); else r = sqrt(m.em);
    return mix(bg, r, dim);
}

// ---- a corridor made of the set: 4 m wide, 5 m high, walls + trim band, floor, ceiling with lights, pillars and graphic end walls
const float HW = 2.6, HH = 5., HL = 20.;
// one entry per 4 m of wall. Pillars stand on every other joint; the rest are joints between equal walls or between clean and almost clean ones
const int WL[10] = int[10](11, 0, 0, 11, 9, 1, 1, 10, 11, 12), WR[10] = int[10](9, 11, 10, 13, 13, 9, 11, 0, 0, 10);
bool box(vec3 ro, vec3 rd, vec3 c, vec3 h, inout float t, out vec3 n) {
    vec3 k = 1. / rd, a = (c - ro) * k - abs(k) * h, b = (c - ro) * k + abs(k) * h; float tn = max(max(a.x, a.y), a.z), tf = min(min(b.x, b.y), b.z); if (tn > tf || tn < 0. || tn > t) return false; t = tn; n = -sign(rd) * step(a.yzx, a.xyz) * step(a.zxy, a.xyz); return true;
}
vec3 corridor(vec2 fc) {
    vec2 q = (fc - pc.vp.xy - pc.vp.zw * .5) / pc.vp.w; float cy = cos(pc.cam.w), sy = sin(pc.cam.w), cp = cos(pc.pitch), sp = sin(pc.pitch);
    vec3 fw = vec3(sy * cp, sp, cy * cp), ri = vec3(cy, 0, -sy), up = cross(fw, ri); vec3 rd = normalize(fw + ri * q.x * pc.fov - up * q.y * pc.fov), ro = pc.cam.xyz;
    if (abs(rd.x) < 1e-5) rd.x = 1e-5; if (abs(rd.y) < 1e-5) rd.y = 1e-5; if (abs(rd.z) < 1e-5) rd.z = 1e-5;
    vec3 k = vec3(((rd.x > 0. ? HW : -HW) - ro.x) / rd.x, ((rd.y > 0. ? HH : 0.) - ro.y) / rd.y, ((rd.z > 0. ? HL : -HL) - ro.z) / rd.z);
    float t = min(k.x, min(k.y, k.z)); vec3 n = t == k.x ? vec3(-sign(rd.x), 0, 0) : t == k.y ? vec3(0, -sign(rd.y), 0) : vec3(0, 0, -sign(rd.z)); bool pil = false; vec3 bn;
    for (int i = -2; i <= 2; i++) for (int s = -1; s <= 1; s += 2) if (box(ro, rd, vec3(float(s) * HW, HH * .5, float(i) * 8.), vec3(.32, HH * .5, .5), t, bn)) { n = bn; pil = true; }
    vec3 p = ro + rd * t; vec3 T, B; vec2 m; int s;   // T, B: directions of texture right and up; m: meters along them
    if (abs(n.y) > .5) { T = vec3(1, 0, 0); B = vec3(0, 0, n.y > 0. ? 1 : -1); m = vec2(p.x + 2., p.z * B.z); s = 2; if (n.y < 0.) { s = 3; if (abs(p.x) < 1. && mod(p.z + 100., 8.) > 2. && mod(p.z + 100., 8.) < 6.) { s = 7; m.x = p.x + 1.; } } }
    else { T = abs(n.x) > .5 ? vec3(0, 0, n.x > 0. ? 1 : -1) : vec3(n.z > 0. ? -1 : 1, 0, 0); B = vec3(0, 1, 0); m = vec2(dot(p, T), p.y); int k4 = clamp(int(floor(p.z / 4.)) + 5, 0, 9); s = p.x < 0. ? WL[k4] : WR[k4]; if (abs(n.z) > .5) { s = 4; m.x += 2.; } if (p.y > 4.) s = 5; if (pil) { s = 6; m.x = abs(n.x) > .5 ? (p.z - floor(p.z / 8. + .5) * 8.) * T.z + .5 : clamp(HW - abs(p.x), 0., .32) + .34; if (abs(n.z) > .5 && p.x * T.x > 0.) m.x = 1. - m.x; } }
    vec2 sc = s == 5 ? vec2(4, 1) : s == 6 ? vec2(1, 4) : s == 7 ? vec2(2, 2) : vec2(4, 4); vec2 uv = vec2(m.x, -m.y) / sc;
    float cs = max(.06, abs(dot(n, rd))), px = t * pc.fov / pc.vp.w; vec2 w = vec2(px * .5) / sc; /* half a pixel: there are four samples */ vec3 g = abs(rd - n * dot(rd, n)) / cs; w *= 1. + vec2(abs(dot(g, T)), abs(dot(g, B))); if (s == 6) uv.x = clamp(uv.x, .004, .996); if (s == 5) uv.y = clamp(uv.y - floor(uv.y), .004, .996);
    Mat a = sampleSlot(s, uv, vec2(w.x, 0), vec2(0, w.y)); vec3 N = normalize(T * a.n.x + B * a.n.y + n * a.n.z), V = -rd; vec3 F0 = mix(vec3(.04), a.al, a.me), F = F0 + (max(vec3(1. - a.ro), F0) - F0) * pow(1. - max(0., dot(N, V)), 5.);
    float edge = mix(.55, 1., smoothstep(0., .8, abs(n.y) > .5 ? HW - abs(p.x) : min(p.y, HH - p.y)));
    vec3 c = a.al * (1. - a.me) * .16 * a.ao * edge;
    for (int i = -2; i <= 2; i++) { vec3 lp = vec3(0, HH - .15, float(i) * 8. + 4.), d = lp - p; float l2 = dot(d, d); vec3 L = d / sqrt(l2), H = normalize(L + V); float nl = max(0., dot(N, L)); float at = 7.5 / (1. + l2) * (abs(n.y) > .5 && n.y < 0. ? .0 : 1.) * smoothstep(-.1, .5, L.y + .3); c += (a.al * (1. - a.me) + F * ggx(max(0., dot(N, H)), max(a.ro, .12))) * nl * at * mix(1., a.ao, .5) * vec3(1., .98, .95); }
    vec3 R = reflect(rd, N); c += env(R) * F * a.ao * (1. - a.ro * .65) * .75 * edge + a.em * 1.35; c *= mix(1., .55, smoothstep(10., 34., t)); return sqrt(clamp(c / (1. + c * .22) * 1.15, 0., 1.));
}
void main() {
    vec2 fc = gl_FragCoord.xy; vec3 c = vec3(0); vec4 u = texelFetch(ui, ivec2(fc) / pc.uik, 0); vec2 l = fc - pc.vp.xy;
    if (u.a < 1. && l.x >= 0. && l.y >= 0. && l.x < pc.vp.z && l.y < pc.vp.w) {
        if (pc.mode == 2) c = (corridor(fc + vec2(-.25, -.12)) + corridor(fc + vec2(.12, -.25)) + corridor(fc + vec2(.25, .12)) + corridor(fc + vec2(-.12, .25))) * .25; else if (pc.mode == 3) c = (wall(fc + vec2(-.25, -.12)) + wall(fc + vec2(.12, -.25)) + wall(fc + vec2(.25, .12)) + wall(fc + vec2(-.12, .25))) * .25; else c = view2d(fc);
    }
    o = vec4(mix(c, u.rgb, u.a), 1);
}
