#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec3 rel; layout(location = 1) in vec3 nrm; layout(location = 2) in vec4 col; layout(location = 3) in vec2 uv; layout(location = 4) flat in int mat; layout(location = 5) in vec3 wp; layout(location = 6) in float ao;
layout(location = 0) out vec4 o;
// materials: 0 plain, 1 asphalt, 2 terrain, 4 water, 5 emissive, 6 steel, 7 dirt road, 8 chevron sign, 9 bark, 10 rock, 12 checker banner, 13 tunnel wall, 14 showroom floor, 15 concrete, 16 lava, 17 planks, 18 shingles, 19 field stone,
// 20 brick, 22-25 building fronts, 26 cactus, 27 flagstone road, 28 roadside bank, 29 painted sign, 32 and up plant cards. Regions: 0 desert, 1 forest, 2 mountain, 3 coast, 4 canyon, 5 city, 6 volcano, 7 swamp
float line(float x, float w) { float f = fwidth(x); return sat((w - abs(x)) / max(f, 1e-4) + 0.5) * sat(w * 2.0 / max(f, 1e-4)); }
vec4 mt(vec2 p, float layer) { return texture(matTex, vec3(p, layer)); }
// a surface that never shows its repeat: up close as painted, further off a turned and much bigger copy takes over
vec4 broad(vec2 p, float size, float layer, float far) { vec4 a = mt(p / size, layer), b = mt(mat2(0.8, 0.6, -0.6, 0.8) * p / (size * 4.7) + 0.37, layer); return mix(a, b, 0.18 + 0.62 * far); }
vec2 onFace(vec3 n) { vec3 t = abs(n.y) > 0.99 ? vec3(1.0, 0.0, 0.0) : normalize(vec3(n.z, 0.0, -n.x)); return vec2(dot(wp, t), dot(wp, cross(n, t))); }     // flat coordinates on whatever face this is
vec4 ground(int region, vec2 p, float far) {
    vec4 nz = texture(noiseTex, p * 0.0061), n2 = texture(noiseTex, p * 0.037); float m = nz.r + (n2.a - 0.5) * 0.45; vec4 a, b; float lo = 0.44, hi = 0.56;
    if (region == 0) { a = broad(p, 5.0, M_SAND, far); b = broad(p, 5.0, M_DIRT, far); b.rgb *= vec3(1.10, 0.74, 0.46); lo = 0.56; hi = 0.66; }
    else if (region == 1) { a = broad(p, 4.0, M_LITTER, far); b = broad(p, 4.0, M_GRASS, far); a.rgb *= 1.15; b.rgb *= vec3(0.90, 0.95, 0.85); }
    else if (region == 2) { a = broad(p, 4.5, M_GRASS, far); b = broad(p, 4.5, M_DRY, far); a.rgb *= vec3(1.15, 1.10, 1.0); lo = 0.54; hi = 0.70; }
    else if (region == 3) { a = broad(p, 4.5, M_GRASS, far); b = broad(p, 4.5, M_DRY, far); a.rgb *= vec3(1.25, 1.08, 0.9); lo = 0.48; hi = 0.62; float sh = smoothstep(6.0, 2.5, wp.y + n2.r * 2.5); vec4 s = broad(p, 5.0, M_SAND, far); a = mix(a, s, sh); b = mix(b, s, sh); }
    else if (region == 4) { a = broad(p, 5.0, M_SAND, far); a.rgb *= vec3(1.06, 0.74, 0.62); b = broad(p, 5.0, M_DIRT, far); b.rgb *= vec3(1.10, 0.55, 0.33); lo = 0.50; hi = 0.62; }
    else if (region == 5) { a = broad(p, 5.0, M_CONC, far); a.rgb *= 0.45; b = broad(p, 4.0, M_GRASS, far); lo = 0.58; hi = 0.62; }
    else if (region == 6) { a = broad(p, 7.0, M_ASH, far); a.rgb *= vec3(0.30, 0.265, 0.26); b = broad(p, 5.0, M_DIRT, far); b.rgb *= vec3(0.32, 0.275, 0.26); }
    else { a = broad(p, 4.0, M_GRASS, far); a.rgb *= vec3(1.0, 0.90, 0.85); b = broad(p, 4.0, M_LITTER, far); lo = 0.46; hi = 0.60; float mud = smoothstep(2.2, 0.4, wp.y + n2.r * 1.6); vec4 s = broad(p, 5.0, M_DIRT, far); s.rgb *= vec3(0.24, 0.19, 0.11); a = mix(a, s, mud); b = mix(b, s, mud); }
    float k = smoothstep(lo, hi, m + (b.a - a.a) * 0.10); vec4 r = mix(a, b, k); r.rgb = mix(vec3(dot(r.rgb, vec3(0.3, 0.6, 0.1))), r.rgb, 0.86) * (region == 0 || region == 4 ? 0.66 : region == 5 || region == 6 ? 0.95 : 0.80) * (0.70 + 0.60 * texture(noiseTex, p.yx * 0.0021).a); return r;
}
void main() {
    vec3 n = normalize(nrm); float dist = length(rel); vec3 v = -rel / dist; vec3 fn = normalize(cross(dFdx(rel), dFdy(rel))); if (dot(fn, n) < 0.0) fn = -fn;
    vec3 a = col.rgb; float gloss = 24.0, spec = 0.05, refl = 0.0, alpha = 1.0, wet = u.misc.z; vec3 emi = vec3(0.0); float occ = ao; bool card = mat >= 32; float glassK = 0.0;
    int region = int(u.misc.x + 0.5); float snow = u.misc2.y;
    if (mat == 1 || mat == 27) {
        bool flag = mat == 27; float lat = uv.x, hw = 7.4, far = smoothstep(40.0, 220.0, dist); vec4 n2 = texture(noiseTex, uv * 0.31), n1 = texture(noiseTex, uv * vec2(0.035, 0.011));
        float lane = abs(fract(abs(lat) / 3.7) - 0.5) * 2.0, track = smoothstep(0.35, 0.75, lane);     // two darker wheel tracks in every lane
        vec4 t = flag ? mt(uv / 5.0, M_FLAG) : mt(uv / 3.0, M_ASPH); float h = t.a;
        if (flag) { vec4 t2 = mt(uv.yx / 23.0 + 0.3, M_FLAG); a = t.rgb * (region == 1 ? 0.86 : 0.50) * (0.72 + 0.9 * dot(t2.rgb, vec3(0.33))); a *= 0.80 + 0.26 * track; }
        else { vec4 w = mt(vec2(lat + 7.5, uv.y) / 15.0, M_WEAR), w2 = texture(matTex, vec3(vec2(uv.y, lat) / 61.0, M_WEAR), 5.0); a *= mix(t.rgb * 2.05, vec3(1.0), far * 0.6) * w.rgb * 2.05 * (0.62 + 0.78 * w2.r); a *= 0.84 + 0.20 * track; h = w.r * 1.3; }
        float wear = (0.45 + 0.55 * smoothstep(0.30, 0.55, h * 0.7 + n2.r * 0.35)) * (0.75 + 0.25 * smoothstep(0.2, 0.5, t.a));
        float dash = sat((3.0 - abs(mod(uv.y, 12.0) - 6.0)) / max(fwidth(uv.y), 1e-3) + 0.5); if (fwidth(uv.y) > 5.0) dash = 0.5;
        float white = max(line(abs(lat) - (hw - 0.35), 0.085), line(abs(lat) - 3.7, 0.075) * dash), yel = line(abs(lat) - 0.17, 0.075);
        if (flag) { white *= 0.55; yel = 0.0; white *= step(5.0, abs(lat)); }
        a = mix(a, vec3(0.74, 0.74, 0.70), white * wear); a = mix(a, vec3(0.80, 0.49, 0.06), yel * wear);
        if (!flag) {     // what traffic leaves: oil down the middle of the lanes, old skids, squares of newer tar, and the furniture set into it
            float fw = max(fwidth(uv.y), 1e-3), near = smoothstep(140.0, 40.0, dist); a *= 1.0 - 0.20 * smoothstep(0.30, 0.0, lane) * smoothstep(0.30, 0.60, n1.r + 0.2 * n2.a) * near;
            float ci = floor(uv.y / 43.0), h1 = fract(sin(ci * 12.9898 + 3.1) * 43758.5453), h2 = fract(h1 * 91.7), h3 = fract(h1 * 517.3), y = uv.y - ci * 43.0;
            if (h1 < 0.55 && snow < 0.01) { float yy = y - 6.0, c0 = (floor(h2 * 4.0) - 1.5) * 3.7 + (h3 - 0.5) * 4.0 * yy * yy / 700.0, x = abs(lat - c0) - 0.74, m = sat((0.105 - abs(x)) / max(fwidth(lat), 0.02) + 0.5) * smoothstep(0.0, 5.0, yy) * smoothstep(12.0 + 18.0 * h3, 8.0 + 10.0 * h3, yy); a *= 1.0 - 0.50 * m * (0.55 + 0.6 * n2.r) * near; }
            float cp = floor(uv.y / 61.0), q1 = fract(sin(cp * 78.233 + 1.7) * 43758.5453), q2 = fract(q1 * 133.1); vec2 pc = vec2(lat - (floor(q2 * 4.0) - 1.5) * 3.7, uv.y - cp * 61.0 - 14.0), hs = vec2(1.1 + 0.6 * q1, 1.6 + 5.0 * fract(q1 * 37.0)); float pd = min(hs.x - abs(pc.x), hs.y - abs(pc.y));
            if (q1 < 0.45) { a *= 1.0 - 0.34 * sat(pd / max(fwidth(pd), 0.01) + 0.5) * (1.0 - white) * (1.0 - yel); a *= 1.0 - 0.35 * sat((0.045 - abs(pd)) / max(fwidth(pd), 0.02) + 0.5) * near; }
            if (region == 5) { vec2 mh = vec2(abs(lat) - 1.85, mod(uv.y, 57.0) - 28.0 - (lat > 0.0 ? 13.0 : 0.0)); float d = 0.38 - length(mh), k = sat(d / max(fwidth(d), 0.004) + 0.5) * near; vec2 g = abs(fract(mh * 9.0) - 0.5); a = mix(a, vec3(0.10, 0.098, 0.095) * (0.55 + 0.9 * step(0.16, min(g.x, g.y))) * (d < 0.05 ? 1.5 : 1.0), k); }
            else if (region != 2) { float rs = step(hw - 0.24, abs(lat)) * step(abs(lat), hw + 0.10), nt = abs(fract(uv.y / 0.45) - 0.5) * 2.0; a *= 1.0 - 0.45 * rs * smoothstep(0.45, 0.70, nt) * smoothstep(0.35, 0.08, fw); }     // the strip that growls
            vec2 st = vec2(min(abs(abs(lat) - 3.7), abs(lat)), abs(mod(uv.y + 6.0, 12.0) - 6.0)); vec2 sf = vec2(0.055, 0.06), px = vec2(max(fwidth(lat), 1e-3), fw); vec2 sc = clamp((sf - st) / px + 0.5, 0.0, 1.0) * min(vec2(1.0), sf * 2.0 / px + 0.15); float sd = sc.x * sc.y; a = mix(a, vec3(0.55, 0.52, 0.42), sd * near); emi += (abs(lat) < 1.0 ? vec3(1.0, 0.55, 0.10) : vec3(1.0, 0.95, 0.85)) * sd * u.skyTop.w * 5.0 * smoothstep(170.0, 20.0, dist);     // cat's eyes
        }
        float edge = smoothstep(hw - 0.05, hw + 0.55, abs(lat) + n2.r * 0.8 - 0.4 + (n1.a - 0.5) * 0.5);                // the verge creeps over the edge
        vec3 verge = region == 1 ? vec3(0.17, 0.135, 0.08) : region == 2 ? vec3(0.24, 0.215, 0.18) : region == 3 ? vec3(0.36, 0.29, 0.185) : region == 4 ? vec3(0.46, 0.235, 0.14) : region == 5 ? vec3(0.23, 0.225, 0.215) : region == 6 ? vec3(0.105, 0.092, 0.088) : region == 7 ? vec3(0.16, 0.13, 0.075) : vec3(0.52, 0.36, 0.21);
        vec4 gv = region == 5 ? mt(wp.xz / 4.0, M_CONC) : mt(wp.xz / 4.0, M_DIRT); verge *= gv.rgb * 2.1; if (region != 5 && region != 6) { vec4 g = ground(region, wp.xz, 0.0); verge = mix(verge, g.rgb, smoothstep(9.0, 11.5, abs(lat) + (n1.r - 0.5) * 3.0 + g.a * 0.8)); } if (snow > 0.01) verge = mix(verge, mt(wp.xz / 4.0, M_SNOW).rgb, snow * 0.85);
        if (region == 5) emi += a * vec3(1.0, 0.68, 0.38) * u.skyTop.w * 1.5 * smoothstep(15.0, 0.0, length(vec2(max(abs(lat) - 8.5, 8.5 - abs(lat)), abs(mod(uv.y, 32.0) - 16.0))));     // under the street lights
        a = mix(a, verge, edge); a *= 1.0 - 0.30 * smoothstep(0.35, 0.0, abs(abs(lat) - hw - 0.1)) * (1.0 - snow);
        float pud = smoothstep(0.42, 0.60, n1.r + 0.12 * n2.r) * wet; n = normalize(n + vec3((n2.g - 0.5) * 0.12, 0.0, (n2.a - 0.5) * 0.10) * smoothstep(60.0, 5.0, dist) * (1.0 - pud));
        a *= mix(1.0, 0.55, wet); spec = mix(flag ? 0.16 : 0.10, 0.9, wet) * (1.0 - edge * 0.7) * (0.4 + 1.2 * t.a); gloss = mix(26.0, 160.0, wet); refl = wet * (0.35 + 0.65 * pud) * (1.0 - edge * 0.6);
        emi += a * vec3(1.0, 0.62, 0.28) * smoothstep(0.6, 0.1, ao) * (0.55 + 0.9 * smoothstep(3.5, 0.0, abs(mod(uv.y, 16.0) - 8.0)));            // tunnel lamps
    } else if (mat == 7) {
        vec4 d = mt(uv / 4.0, M_DIRT), d2 = mt(uv.yx / 17.0, M_DIRT), n1 = texture(noiseTex, uv * vec2(0.11, 0.025)); float ruts = smoothstep(0.6, 0.0, abs(abs(uv.x) - 1.1 + (n1.a - 0.5) * 0.5)); a *= d.rgb * 2.2 * (0.55 + 0.95 * d2.r) * (1.0 - 0.32 * ruts); vec4 g = ground(region, wp.xz, 0.0); a = mix(a, g.rgb, smoothstep(3.4, 5.4, abs(uv.x) + (n1.r - 0.5) * 3.0 + g.a * 0.5)); a *= mix(1.0, 0.6, wet);
    } else if (mat == 2) {
        float far = smoothstep(35.0, 260.0, dist); n = normalize(mix(n, fn, 0.72)); vec4 g = ground(region, wp.xz, far), n1 = texture(noiseTex, wp.xz * 0.013);
        float side = step(abs(fn.x), abs(fn.z)), size = region == 0 || region == 4 ? 26.0 : 15.0, lay = region == 0 || region == 4 ? M_STRATA : region == 6 ? M_ASH : M_ROCK; vec2 q = vec2(mix(wp.z, wp.x, side), -wp.y); vec4 r = broad(q, size, lay, far * 0.7); if (lay == M_STRATA) r = mix(mt(q / size, lay), mt(q / (size * 3.1) + 0.2, lay), 0.25 + 0.35 * far);
        vec3 tint = region == 4 ? vec3(0.80, 0.315, 0.165) : region == 0 ? vec3(0.74, 0.40, 0.23) : region == 2 ? vec3(0.36, 0.345, 0.335) : region == 3 ? vec3(0.62, 0.49, 0.35) : region == 5 ? vec3(0.8, 0.78, 0.74) : region == 6 ? vec3(0.26, 0.225, 0.215) : vec3(0.70, 0.64, 0.54); vec3 rock = r.rgb * tint * 1.25;
        float steep = smoothstep(0.84, 0.70, fn.y + (n1.r - 0.5) * 0.25 + (g.a - r.a) * 0.14);
        a = g.rgb; if (region == 6) { float ck = smoothstep(0.040, 0.0, abs(n1.b - 0.5)) * smoothstep(0.50, 0.60, texture(noiseTex, wp.xz * 0.0023).r) * (1.0 - steep) * smoothstep(320.0, 60.0, dist); emi += vec3(3.2, 0.75, 0.08) * ck * (0.2 + 1.6 * g.a); emi += vec3(0.9, 0.17, 0.02) * smoothstep(5.0, 0.0, wp.y) * (0.2 + g.a); }     // it shows through the cracks, and lights its own shore
        a = mix(a, rock, steep);
        if (snow > 0.01) { float s = snow * smoothstep(0.60, 0.74, fn.y + (n1.r - 0.5) * 0.2 + (0.4 - r.a) * 0.2) * smoothstep(0.24, 0.40, n1.r + 0.18); a = mix(a, broad(wp.xz, 5.0, M_SNOW, far).rgb, s); spec = mix(spec, 0.12, s); }
        occ *= 0.80 + 0.30 * n1.r; a *= mix(1.0, 0.68, wet);
    } else if (card) {
        int L = mat - 32; vec4 t = texture(cardTex, vec3(uv, float(L))); float lod = textureQueryLod(cardTex, uv).x; t.a *= 1.0 + max(lod, 0.0) * 0.28;
        if (L < 6 || (L > 7 && L < 11)) t.a *= smoothstep(0.10, 0.34, abs(dot(fn, v)));     // a card seen edge on gives itself away
        alpha = sat((t.a - 0.42) / max(fwidth(t.a), 0.06) + 0.5); if (alpha < 0.02) discard;
        a *= mix(vec3(dot(t.rgb, vec3(0.3, 0.6, 0.1))), t.rgb, 0.80) * 0.74; vec3 l = u.sun.xyz; float back = pow(max(dot(-v, l), 0.0), 3.0); emi = a * u.sunCol.rgb * (0.10 + 0.45 * back) * 0.35 * mix(1.0, shadowAt(rel, n), 0.8);
        if (snow > 0.01) { float s = snow * smoothstep(0.035, 0.13, t.g); a = mix(a, vec3(0.80, 0.85, 0.92), s * 0.70); }
        spec = 0.02;
    } else if (mat == 4) {
        float t = u.cam.w; vec4 w1 = texture(noiseTex, wp.xz * 0.021 + vec2(t * 0.011, t * 0.007)), w2 = texture(noiseTex, wp.xz * 0.063 - vec2(t * 0.016, -t * 0.02)), w3 = texture(noiseTex, wp.xz * 0.0041 + t * 0.002);
        vec2 g = (w1.ra - 0.5) * 0.5 + (w2.ra - 0.5) * 0.35; n = normalize(vec3(g.x, 1.6 + dist * 0.004, g.y));
        a = mix(vec3(0.008, 0.075, 0.095), vec3(0.02, 0.17, 0.17), w3.r); refl = 1.0; spec = 2.2; gloss = 260.0;
        float foam = smoothstep(0.62, 0.72, w1.r * 0.6 + w2.r * 0.4 + col.r * 0.28); a = mix(a, vec3(0.75), foam * (region == 3 ? 0.7 : region == 5 ? 0.25 : 0.0));
        if (region == 7) { n = normalize(vec3(g.x * 0.35, 1.6 + dist * 0.004, g.y * 0.35)); a = mix(vec3(0.020, 0.026, 0.012), vec3(0.045, 0.050, 0.020), w3.r); float weed = smoothstep(0.56, 0.60, texture(noiseTex, wp.xz * 0.017).r * 0.75 + texture(noiseTex, wp.xz * 0.21).a * 0.25); vec4 lf = broad(wp.xz, 3.0, M_GRASS, smoothstep(30.0, 200.0, dist)); a = mix(a, lf.rgb * vec3(1.0, 1.15, 0.8), weed); refl = 1.0 - 0.9 * weed; spec = mix(1.6, 0.05, weed); }     // still, black, and half covered in weed
    } else if (mat == 16) {     // a crust with the melt moving under it
        float t = u.cam.w; vec4 w1 = texture(noiseTex, wp.xz * 0.011 + vec2(t * 0.0011, t * 0.0006)), w2 = texture(noiseTex, wp.xz * 0.043 + w1.ra * 0.05 - t * 0.0013); float cr = smoothstep(0.13, 0.0, abs(w1.b - 0.5)) + 0.55 * smoothstep(0.08, 0.0, abs(w2.b - 0.5)); float hot = smoothstep(0.50, 0.66, w1.r * 0.7 + w2.r * 0.3), far = smoothstep(200.0, 1100.0, dist);
        a = vec3(0.16, 0.125, 0.115) * broad(wp.xz, 9.0, M_ASH, far).rgb; emi = (vec3(4.2, 0.95, 0.09) * cr + vec3(5.0, 1.5, 0.16) * hot + vec3(0.30, 0.045, 0.008)) * mix(1.0, 0.30, far); spec = 0.2;
    } else if (mat == 5) { emi = a * 6.0; a *= 0.2; }
    else if (mat == 6) { vec4 t = mt(onFace(n) / 2.5, M_STEEL); a *= t.rgb * 2.0; spec = 0.6 * t.a; gloss = 50.0; refl = 0.25 * t.a; }
    else if (mat == 8) { float c = abs(fract(uv.x * 1.0 + abs(uv.y - 0.5) * 0.9) - 0.5); a = mix(vec3(0.03), vec3(0.95, 0.62, 0.05), sat((0.25 - c) / max(fwidth(c), 1e-3) + 0.5)); float b = min(min(uv.x, 3.0 - uv.x), min(uv.y, 1.0 - uv.y)); if (b < 0.05) a = vec3(0.9); a *= mt(uv * 0.45, M_STEEL).rgb * 1.9; emi = a * 0.15; }
    else if (mat == 9) { a *= mt(vec2(uv.x, uv.y * 0.42), M_BARK).rgb * 2.6; }
    else if (mat == 10) { bool st = region == 0 || region == 4; vec2 q = onFace(n); q.y = -q.y; vec4 t = mt(q / 5.0, region == 6 ? M_ASH : M_ROCK); a *= t.rgb * (st ? vec3(2.5, 1.9, 1.45) : vec3(2.2)); if (snow > 0.01) a = mix(a, vec3(0.82, 0.86, 0.93), snow * smoothstep(0.35, 0.7, n.y)); }
    else if (mat == 12) { vec2 c = floor(uv * 1.0); a = mod(c.x + c.y, 2.0) < 0.5 ? vec3(0.03) : vec3(0.88); a *= mt(wp.xy * 0.3 + wp.z * 0.2, M_STEEL).rgb * 1.9; emi = a * 0.2; }
    else if (mat == 13) { a *= mt(vec2(uv.y, -uv.x) / 5.0, uv.x < 1.6 ? M_FIELD : M_CONC).rgb * 2.1; float j = line(mod(uv.y, 8.0) - 4.0, 0.05); a *= 1.0 - 0.5 * j;
        float lamp = smoothstep(2.6, 0.0, abs(mod(uv.y, 16.0) - 8.0)); emi = a * vec3(1.0, 0.62, 0.28) * (0.35 + 1.6 * lamp) * smoothstep(0.0, 1.0, uv.x / 6.0) * 1.2; }
    else if (mat == 14) { vec4 n1 = texture(noiseTex, wp.xz * 0.35); float r = length(wp.xz); a = vec3(0.15, 0.16, 0.195) * mt(wp.xz / 4.0, M_CONC).rgb;
        n = normalize(vec3((n1.r - 0.5) * 0.004, 1.0, (n1.a - 0.5) * 0.004)); refl = 0.8; float ring = line(r - 3.6, 0.02) + 0.5 * line(r - 3.75, 0.01); emi = vec3(1.6, 0.42, 0.08) * ring * 2.0; spec = 0.3; gloss = 90.0; }
    else if (mat == 15) { vec2 q = onFace(n); q.y = -q.y; a *= mt(q / 5.0, M_CONC).rgb * 2.05; if (snow > 0.01) a = mix(a, vec3(0.82, 0.86, 0.93), snow * smoothstep(0.6, 0.8, n.y)); }
    else if (mat == 17 || mat == 18) { vec4 t = mt(onFace(n) / 3.0, mat == 17 ? M_PLANK : M_SHINGLE); a *= t.rgb * 2.2; if (snow > 0.01 && mat == 18) a = mix(a, vec3(0.82, 0.86, 0.93), snow * 0.9); }
    else if (mat == 28) { a *= mt(uv * vec2(1.0, -1.0), region == 6 ? M_ASH : M_ROCK).rgb * (0.5 + 1.0 * mt(wp.xz / 13.0, M_DIRT).r) * 1.9; if (snow > 0.01) a = mix(a, vec3(0.82, 0.86, 0.93), snow * 0.8); }
    else if (mat == 19) { a *= mt(uv * vec2(1.0, -1.0), M_FIELD).rgb * 1.6; if (snow > 0.01) a = mix(a, vec3(0.82, 0.86, 0.93), snow * smoothstep(0.6, 0.8, n.y)); }
    else if (mat == 20) { vec2 q = onFace(n); a *= mt(q / 2.4, M_BRICK).rgb * 2.0; }
    else if (mat >= 22 && mat <= 25) {
        vec2 c = floor(uv); float id = dot(floor(col.rgb * 255.0 + 0.5), vec3(0.71, 0.37, 0.53)); vec2 of = floor(fract(vec2(id * 0.173, id * 0.311)) * 4.0) * 0.25; vec4 t = mt(uv * 0.25 + of, M_FRONT + float(mat - 22)); glassK = smoothstep(0.4, 0.7, t.a);
        a = mix(a * t.rgb * 2.2, t.rgb, glassK); a *= 0.80 + 0.40 * texture(noiseTex, vec2(wp.x + wp.z, wp.y * 0.3) * 0.031).r;
        float on = step(0.45, fract(sin(dot(c, vec2(12.9, 78.2)) + id) * 4375.5)); if (region == 5) on *= 0.45 + 0.55 * fract(on + dot(c, vec2(0.37, 0.73))); on = mix(on, 0.55, sat(max(fwidth(uv.x), fwidth(uv.y)) * 1.6 - 0.4));
        emi = vec3(1.0, 0.68, 0.32) * (0.55 + 2.2 * t.rgb) * glassK * on * (region == 5 ? 1.0 : 2.2) * u.skyTop.w; spec = mix(0.05, 0.6, glassK); gloss = mix(24.0, 120.0, glassK); refl = glassK * 0.9;
    }
    else if (mat == 26) { float r = abs(fract(uv.x * 9.0) - 0.5) * 2.0; vec4 n1 = texture(noiseTex, vec2(uv.x * 2.0, uv.y * 0.3)); a *= (0.55 + 0.75 * r) * (0.75 + 0.5 * n1.r); a = mix(a, vec3(0.62, 0.58, 0.40), smoothstep(0.86, 0.97, r) * smoothstep(0.35, 0.15, abs(fract(uv.y * 7.0) - 0.5)) * smoothstep(60.0, 15.0, dist)); }
    else if (mat == 29) { a *= 0.78 + 0.42 * mt(onFace(n) / 4.0, M_STEEL).r; emi = a * u.skyTop.w * 0.55; spec = 0.12; gloss = 40.0; }
    else { a *= 0.70 + 0.62 * mt(onFace(n) / 3.0, M_CONC).r; }
    float sh = shadowAt(rel, normalize(nrm)); float nl = max(dot(n, u.sun.xyz), 0.0);
    if (card) { nl = nl * 0.70 + 0.28; sh = mix(sh, 1.0, 0.30); }
    vec3 sp = vec3(0.0); vec3 ll = localLights(rel, n, v, gloss, sp);
    float tun = mat == 13 ? 0.0 : 1.0;
    vec3 L = hemi(n) * occ + u.sunCol.rgb * nl * sh * tun * (mat == 4 ? 0.4 : 1.0) * smoothstep(0.0, 0.35, occ) + ll;
    if (mat == 14) L = vec3(1.0);
    vec3 c = a * L + emi;
    vec3 h = normalize(u.sun.xyz + v); float fr = pow(1.0 - max(dot(n, v), 0.0), 5.0);
    c += u.sunCol.rgb * sh * spec * pow(max(dot(n, h), 0.0), gloss) * (0.25 + fr) * nl * tun * smoothstep(0.0, 0.35, occ); c += sp * spec;
    if (refl > 0.01) {
        vec3 r = reflect(-v, n); if (glassK < 0.01) r.y = abs(r.y); vec3 e = mat == 14 ? min(studio(r), vec3(0.45)) * smoothstep(9.0, 1.5, length(wp.xz)) * 0.5 : skyBase(r); float k = refl * (mat == 6 ? 0.5 : mat == 14 ? 0.12 + 0.5 * fr : glassK > 0.01 ? 0.16 + 0.8 * fr : 0.03 + 0.85 * fr);
        c = mix(c, e * (mat == 14 ? 1.0 : smoothstep(0.0, 0.5, occ)), k);
    }
    if (mat == 14) c = mix(vec3(0.016, 0.018, 0.025) + vec3(0.069, 0.074, 0.095) * exp(-abs(v.y) * 5.0), c, smoothstep(15.0, 4.5, length(wp.xz)));
    o = vec4(safe(fogged(c, rel), vec3(0.0, 0.0, 60.0)), alpha);
}
