// The look of style 2F, ported from tools/wii.py: painted textures, one warm sun, blue sky light, a soft rim, a gentle shoulder.
layout(set = 0, binding = 0) uniform U { mat4 vp, svp; vec4 cam, camR, camU, camF, sun, who, sh, dof, mood, spot; } u;   // cam.w time, camR.w camU.w tan of the half angles, camF.w 1 = inside the museum, who: the player, sh.x shadow texel
layout(set = 0, binding = 1) uniform sampler2DArray tex;
layout(set = 0, binding = 2) uniform sampler2DShadow shadowMap;
layout(set = 0, binding = 3) uniform sampler2D skyTex;
const float WL = -0.35;
const int L_GRASS = 0, L_PATH = 1, L_SAND = 2, L_SOIL = 3, L_WATER = 4, L_CARD = 5;
vec3 lin(vec3 c) { return mix(c / 12.92, pow((c + 0.055) / 1.055, vec3(2.4)), step(0.04045, c)); }
vec3 enc(vec3 c) { c = clamp(c, 0.0, 1.0); return mix(c * 12.92, 1.055 * pow(c, vec3(1.0 / 2.4)) - 0.055, step(0.0031308, c)); }
float h21(vec2 p) { uvec2 q = uvec2(ivec2(p)) * uvec2(1597334677u, 3812015801u); uint n = (q.x ^ q.y) * 1597334677u; n ^= n >> 15; return float(n >> 8) / 16777216.0; }   // whole numbers only: float versions round differently from cell to cell and leave steps
float vn(vec2 p) { vec2 i = floor(p), f = fract(p); f = f * f * (3.0 - 2.0 * f); return mix(mix(h21(i), h21(i + vec2(1, 0)), f.x), mix(h21(i + vec2(0, 1)), h21(i + vec2(1, 1)), f.x), f.y); }
float fb(vec2 p) { return vn(p) * 0.55 + vn(p * 2.1 + 7.0) * 0.28 + vn(p * 4.3 + 3.0) * 0.17; }
float shadow(vec3 p, vec3 n) {
    vec4 q = u.svp * vec4(p + n * 0.045, 1); vec3 c = q.xyz; vec2 uv = c.xy * 0.5 + 0.5; vec2 e = abs(c.xy); float edge = smoothstep(0.86, 0.98, max(e.x, e.y)); if (edge >= 1.0) return 1.0;
    float s = 0.0; for (int y = -1; y <= 2; y++) for (int x = -1; x <= 2; x++) s += texture(shadowMap, vec3(uv + (vec2(x, y) - 0.5) * u.sh.x * 1.25, c.z - 0.0006)); return mix(s / 16.0, 1.0, edge);
}
// albedo is linear. rim: how much of the soft light at the edges of things
vec3 lit(vec3 alb, vec3 n, vec3 p, float ao, float gloss, float rim, float sh) {
    vec3 v = normalize(u.cam.xyz - p), l = u.sun.xyz; float in_ = u.camF.w, nl = max(dot(n, l), 0.0), nv = abs(dot(n, v)); float amb = mix(0.45, 1.0, ao);
    vec3 sky = mix(vec3(0.66, 0.82, 1.0) * 0.85, vec3(1.0, 0.95, 0.86) * 0.92, in_), sun = mix(vec3(1.0, 0.93, 0.78) * 1.4, vec3(1.0, 0.92, 0.78) * 0.85, in_);
    sky *= mix(vec3(1), u.mood.rgb, in_); sun *= mix(vec3(1), u.mood.rgb, in_);   // every wing has its own light, and a lamp over what it shows
    vec3 c = alb * (sun * nl * sh + sky * ao * (0.86 + 0.14 * n.y) + vec3(0.10, 0.12, 0.06) * max(-n.y, 0.0) * ao);
    if (in_ > 0.5 && u.spot.w > 0.0) { vec3 d = u.spot.xyz - p; c += alb * vec3(1.0, 0.86, 0.62) * (u.spot.w * (0.25 + 0.75 * max(dot(n, normalize(d)), 0.0)) / (1.0 + dot(d, d) * 0.45) * (0.4 + 0.6 * ao)); }
    c += (alb + vec3(0.02, 0.025, 0.03)) * (0.06 + rim * (1.0 - pow(nv, 0.56))) * amb;
    if (gloss > 0.0) { vec3 h = normalize(l + v); float r = 0.55 - 0.4 * gloss, e = 2.0 / (r * r * r * r + 0.0005), f = 0.04 + 0.5 * pow(1.0 - nv, 5.0); c += sun * sh * nl * pow(max(dot(n, h), 0.0), min(e, 900.0)) * min(e, 900.0) * 0.006 * gloss; vec3 rr = reflect(-v, n); c += mix(vec3(0.42, 0.52, 0.40), vec3(0.80, 0.93, 1.1), smoothstep(-0.2, 0.35, rr.y)) * f * gloss * ao; }
    return c;
}
vec3 haze(vec3 c, vec3 p) { float d = length(p - u.cam.xyz); return mix(c, vec3(0.50, 0.76, 0.92), (1.0 - u.camF.w) * 0.62 * smoothstep(35.0, 260.0, d)); }
vec3 tone(vec3 c) { c *= 0.76; c = c * (1.0 + c * 0.22) / (1.0 + c * 0.60) * 1.2; c = enc(c); float g = dot(c, vec3(0.3, 0.59, 0.11)); return clamp(g + (c - g) * 1.13, 0.0, 1.0); }
