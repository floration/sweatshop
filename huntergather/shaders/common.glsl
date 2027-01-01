// The look of style 2F, ported from tools/wii.py: painted textures, one warm sun, blue sky light, a soft rim, a gentle shoulder.
layout(set = 0, binding = 0) uniform U { mat4 vp, svp; vec4 cam, camR, camU, camF, sun, who, sh, dof, mood, spot,
    sunC, skyC, hazeC, skyA, skyB, seas, wx, misc, moon, lamp[16], trail[12]; /* where the player walked: x, z, seconds ago, how much */
    vec4 rip[40], body[8], pool[4]; /* the water of the swamp, see swamp.glsl. rip: x, z, age, strength. body: x, z, radius, how fast */ mat4 svp2; /* the wide shadow map */ } u;  // the hour, the weather, the season: sunC.w how much the lamps shine, skyC.w how bright it is, hazeC.w fog, skyA horizon and cloud cover, skyB zenith and stars, seas spring summer autumn winter, wx rain snow wet wind, misc.x low sun .z night, moon.w how much of it, lamp: place and strength, below zero green
// cam.w time, camR.w camU.w tan of the half angles, camF.w 1 = inside the museum, who: the player, sh.x shadow texel, sh.z how thick the air on the slides is, 0 elsewhere, sh.w how much glows below them
layout(set = 0, binding = 1) uniform sampler2DArray tex;
layout(set = 0, binding = 2) uniform sampler2DShadow shadowMap; layout(set = 0, binding = 14) uniform sampler2DShadow shadowWide;
layout(set = 0, binding = 3) uniform sampler2D skyTex;
#include "fx.glsl"
const int L_GRASS = 0, L_PATH = 1, L_SAND = 2, L_SOIL = 3, L_WATER = 4, L_CARD = 5;
vec3 lin(vec3 c) { return mix(c / 12.92, pow((c + 0.055) / 1.055, vec3(2.4)), step(0.04045, c)); }
vec3 enc(vec3 c) { c = clamp(c, 0.0, 1.0); return mix(c * 12.92, 1.055 * pow(c, vec3(1.0 / 2.4)) - 0.055, step(0.0031308, c)); }
vec3 pal(uint h) { return lin(vec3(h >> 16 & 255u, h >> 8 & 255u, h & 255u) / 255.0); }      // a color of src\palette.h
vec3 hue(uint h) { vec3 c = pal(h); return c / dot(c, vec3(0.21, 0.72, 0.07)); }      // the same without its brightness, to tint something with
float h21(vec2 p) { uvec2 q = uvec2(ivec2(p)) * uvec2(1597334677u, 3812015801u); uint n = (q.x ^ q.y) * 1597334677u; n ^= n >> 15; return float(n >> 8) / 16777216.0; }   // whole numbers only: float versions round differently from cell to cell and leave steps
float vn(vec2 p) { vec2 i = floor(p), f = fract(p); f = f * f * (3.0 - 2.0 * f); return mix(mix(h21(i), h21(i + vec2(1, 0)), f.x), mix(h21(i + vec2(0, 1)), h21(i + vec2(1, 1)), f.x), f.y); }
float fb(vec2 p) { return vn(p) * 0.55 + vn(p * 2.1 + 7.0) * 0.28 + vn(p * 4.3 + 3.0) * 0.17; }
float shadow(vec3 p, vec3 n) {
    // around the player the sharp map, which goes over into the wide one. Its edge lies where the haze is thick
    vec3 c = (u.svp * vec4(p + n * 0.045, 1)).xyz; vec2 uv = c.xy * 0.5 + 0.5; vec2 e = abs(c.xy); float edge = smoothstep(0.66, 0.97, max(e.x, e.y)), s = 0.0, w = 0.0;
    if (edge < 1.0) for (int y = -1; y <= 2; y++) for (int x = -1; x <= 2; x++) s += textureLod(shadowMap, vec3(uv + (vec2(x, y) - 0.5) * u.sh.x * 1.25, c.z - 0.0006), 0.0);
    if (edge <= 0.0) return s / 16.0;
    c = (u.svp2 * vec4(p + n * 0.13, 1)).xyz; uv = c.xy * 0.5 + 0.5; e = abs(c.xy); float end = smoothstep(0.86, 0.99, max(e.x, e.y)); if (end < 1.0) for (int y = 0; y <= 1; y++) for (int x = 0; x <= 1; x++) w += textureLod(shadowWide, vec3(uv + (vec2(x, y) - 0.5) * u.sh.x * 1.1, c.z - 0.0004), 0.0);
    return mix(s / 16.0, mix(w / 4.0, 1.0, end), edge);
}
// misc.w: which place, see pack.h
bool isAt(int place) { return u.camF.w < 0.5 && abs(u.misc.w - float(place)) < 0.5; }
const int DESERT = 2, JUNGLE = 3, SNOWY = 4, VOLCANO = 5, CITY = 6, REEF = 7, SWAMP = 8, CAVE = 9;
// The desert goes on at its other side. pool[0].xy: how far it has gone past since one came, so that every pattern in the sand goes on too. pool[1]: the sand storm 0 to 1, how thick the air is per meter, where the wind blows to
vec2 drift() { return isAt(DESERT) ? u.pool[0].xy : vec2(0.0); }
#define CUT if (u.sh.y > 0.0 && vP.y < u.sh.y) discard      /* the mirrored picture for the puddles leaves out what is under water */
// albedo is linear. rim: how much of the soft light at the edges of things
vec3 lit(vec3 alb, vec3 n, vec3 p, float ao, float gloss, float rim, float sh) {
    vec3 v = normalize(u.cam.xyz - p), l = u.sun.xyz; float in_ = u.camF.w, nl = max(dot(n, l), 0.0), nv = abs(dot(n, v)); float amb = mix(0.45, 1.0, ao); bool cv = isAt(CAVE);
    float day = mix(u.skyC.w, 1.0, in_); vec3 sky = mix(u.skyC.rgb, vec3(1.0, 0.95, 0.86) * 0.92, in_), sun = mix(u.sunC.rgb, vec3(1.0, 0.92, 0.78) * 0.85, in_);
    sky *= mix(vec3(1), u.mood.rgb, in_); sun *= mix(vec3(1), u.mood.rgb, in_); if (isAt(REEF) || (in_ < 0.5 && u.sh.z > 0.0 && abs(u.mood.w - 6.0) < 0.5)) sun *= 0.50 + 1.5 * caustic(p.xz + p.y * 0.35); else if (in_ < 0.5 && !cv) sun *= 1.0 - (isAt(DESERT) ? 0.05 : 0.34) * cloudShade(p.xz + drift() + p.y * 0.6); /* the shadows of clouds slide over the land */  // every wing has its own light, and a lamp over what it shows
    vec3 c = alb * (sun * nl * sh + sky * ao * (0.86 + 0.14 * n.y) + vec3(0.10, 0.12, 0.06) * day * max(-n.y, 0.0) * ao + vec3(1.5, 0.42, 0.10) * (u.sh.w * (0.25 + 0.75 * ao) * (1.0 - smoothstep(-0.8, 0.55, n.y))));
    if (in_ < 0.5 && u.sunC.w > 0.01) for (int i = 0; i < 16; i++) { vec4 q = u.lamp[i]; if (q.w == 0.0) break; vec3 d = q.xyz - p; float dd = dot(d, d), R = q.w < 0.0 ? (cv ? 56.0 : 9.0) : 100.0; if (dd > R) continue; float k = 1.0 - dd / R; c += alb * (q.w < 0.0 ? (cv ? vec3(0.30, 0.95, 0.90) : vec3(0.62, 1.0, 0.22)) : vec3(1.0, 0.70, 0.36)) * (abs(q.w) * u.sunC.w * k * k * (0.35 + 0.65 * max(dot(n, d / sqrt(dd + 0.001)), 0.0)) / (1.0 + dd * (q.w < 0.0 && !cv ? 5.0 : 0.16)) * (0.5 + 0.5 * ao)); }
    if (in_ > 0.5 && u.spot.w > 0.0) { vec3 d = u.spot.xyz - p; c += alb * vec3(1.0, 0.86, 0.62) * (u.spot.w * (0.25 + 0.75 * max(dot(n, normalize(d)), 0.0)) / (1.0 + dot(d, d) * 0.45) * (0.4 + 0.6 * ao)); }
    c += (alb + vec3(0.02, 0.025, 0.03)) * (0.06 + rim * (1.0 - pow(nv, 0.56))) * amb * day;
    if (gloss > 0.0) { vec3 h = normalize(l + v); float r = 0.55 - 0.4 * gloss, e = 2.0 / (r * r * r * r + 0.0005), f = 0.04 + 0.5 * pow(1.0 - nv, 5.0); c += sun * sh * nl * pow(max(dot(n, h), 0.0), min(e, 900.0)) * min(e, 900.0) * 0.006 * gloss; vec3 rr = reflect(-v, n); c += mix(vec3(0.42, 0.52, 0.40), vec3(0.80, 0.93, 1.1), smoothstep(-0.2, 0.35, rr.y)) * f * gloss * ao * day; }
    return c;
}
// the light that hangs in the air around lamps and fireflies, on the way from the camera to p
vec3 halo(vec3 p) {
    if (u.camF.w > 0.5 || u.sunC.w < 0.01) return vec3(0); vec3 v = p - u.cam.xyz, s = vec3(0); float D = length(v), air = 1.0 + 2.5 * max(u.hazeC.w, u.wx.x * 0.5); v /= D;
    for (int i = 0; i < 16; i++) { vec4 q = u.lamp[i]; if (q.w == 0.0) break; if (q.w > 0.0 && (q.w < 0.9 || q.w > 1.3)) continue; /* windows and the player have none */ vec3 l = q.xyz - u.cam.xyz; float t = dot(l, v); if (t < 0.0) continue; float r = sqrt(max(dot(l, l) - t * t, 0.0)), seen = smoothstep(-0.25, 0.10, D - t); if (q.w < 0.0 && isAt(CAVE)) s += vec3(0.20, 0.80, 0.75) * (exp(-r * 1.9) * 0.10 * -q.w * seen); else if (q.w < 0.0) s += vec3(0.60, 1.0, 0.18) * (exp(-r * 9.0) * 0.9 * smoothstep(0.35, 1.1, -q.w) * seen); else s += vec3(1.0, 0.66, 0.30) * (exp(-r * 2.6 / sqrt(air)) * 0.16 * air * seen); }
    return s * u.sunC.w; }
vec3 far_(vec3 d) { if (isAt(DESERT)) { float s = max(dot(normalize(d.xz + 1e-5), normalize(u.sun.xz)), 0.0); return u.hazeC.rgb * (0.92 + 0.42 * s * s * s * (1.0 - u.misc.z) * (1.0 - 0.7 * u.pool[1].x)); } return u.hazeC.rgb * (u.sh.z > 0.0 ? mix(0.35, 1.9, smoothstep(-0.75, 0.75, normalize(d).y * (1.0 - 2.0 * u.sh.w))) : 1.0); }      // on the slides light falls in from above, and it gets dark below
vec3 haze(vec3 c, vec3 p) { c += halo(p) * (1.0 - 0.7 * u.hazeC.w * smoothstep(10.0, 40.0, length(p - u.cam.xyz))); float d = length(p - u.cam.xyz), f = max(0.62 * smoothstep(35.0, 260.0, d), u.hazeC.w * 0.97 * (1.0 - exp(-max(d - 5.0, 0.0) * 0.042 * (0.4 + 0.6 * u.hazeC.w)))); if (isAt(REEF)) { c *= mix(vec3(1), vec3(0.42, 0.88, 1.0), smoothstep(2.0, 24.0, d)); f = 0.97 * (1.0 - exp(-max(d - 6.0, 0.0) * 0.050)); } if (isAt(DESERT)) { f = 1.0 - exp(-max(d - 8.0, 0.0) * u.pool[1].y); f = mix(f, 1.0, smoothstep(210.0, 315.0, d)); } if (isAt(JUNGLE)) f = max(f, 0.75 * smoothstep(12.0, 90.0, d)); if (isAt(CAVE)) f = 0.96 * (1.0 - exp(-max(d - 9.0, 0.0) * (u.sh.z > 0.0 ? u.sh.z : 0.045))); return mix(c, far_(p - u.cam.xyz), (1.0 - u.camF.w) * f); }
float island(vec3 p) { return smoothstep(62.0, 80.0, p.x) * step(p.z, 500.0); }   // always summer there
// rings from falling drops, for water and wet ground
float rings(vec2 p, float t) { float s = 0.0; for (int i = 0; i < 2; i++) { vec2 q = p * (i == 0 ? 2.3 : 3.1) + float(i) * 17.3, c = floor(q); float k = t * 1.5 + h21(c + 40.0) * 7.0, n = floor(k), f = k - n; vec2 m = c + 0.5 + (vec2(h21(c + n * 3.0), h21(c + n * 5.0 + 9.0)) - 0.5) * 0.4; float d = length(q - m); s += smoothstep(0.05, 0.0, abs(d - f * 0.30)) * (1.0 - f) * step(h21(c + n + 77.0), 0.75); } return s; }
vec3 tone(vec3 c) { c *= 0.76; c = c * (1.0 + c * 0.22) / (1.0 + c * 0.60) * 1.2; c = enc(c); float g = dot(c, vec3(0.3, 0.59, 0.11)); return clamp(g + (c - g) * 1.13, 0.0, 1.0); }
