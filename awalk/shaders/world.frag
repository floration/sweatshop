#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec3 rel; layout(location = 1) in vec3 nrm; layout(location = 2) in vec4 col; layout(location = 3) in vec2 uv; layout(location = 4) flat in int mat; layout(location = 5) in vec3 wp; layout(location = 6) in float ao;
layout(location = 0) out vec4 o;
// materials: 0 plain, 1 asphalt, 2 terrain, 3 foliage card, 4 water, 5 emissive, 6 steel rail, 7 dirt road, 8 chevron sign, 9 bark, 10 rock, 11 lit windows, 12 checker banner, 13 tunnel wall, 14 showroom floor, 15 concrete, 16 lava. Regions: 0 desert, 1 forest, 2 mountain, 3 coast, 4 canyon, 5 city, 6 volcano, 7 swamp
float line(float x, float w) { float f = fwidth(x); return sat((w - abs(x)) / max(f, 1e-4) + 0.5) * sat(w * 2.0 / max(f, 1e-4)); }
// noise with the tiling broken up: two turned copies at unrelated sizes, swapped by a slow mask, and coarser again far away so no repeat is ever small on screen
vec4 patchy(vec2 p) { vec2 q = mat2(0.8, 0.6, -0.6, 0.8) * p * 0.73 + vec2(0.37, 0.11); return mix(texture(noiseTex, p), texture(noiseTex, q), smoothstep(0.42, 0.58, texture(noiseTex, p.yx * 0.137).r)); }
vec4 ranged(vec2 p, float far) { return mix(patchy(p), patchy(p * 0.19 + 0.23), far); }
void main() {
    vec3 n = normalize(nrm); if (!gl_FrontFacing && mat == 3) n = n; float dist = length(rel); vec3 v = -rel / dist;
    vec3 a = col.rgb; float gloss = 24.0, spec = 0.05, refl = 0.0, alpha = 1.0, wet = u.misc.z; vec3 emi = vec3(0.0); float occ = ao;
    int region = int(u.misc.x + 0.5);
    if (mat == 1) {
        vec4 n1 = texture(noiseTex, uv * vec2(0.035, 0.011)), n2 = texture(noiseTex, uv * 0.31), n3 = texture(noiseTex, vec2(uv.x * 0.09, uv.y * 0.004));
        float lat = uv.x, hw = 7.4;
        a *= 0.80 + 0.34 * n1.r; a *= 0.86 + 0.30 * n2.g; a *= 1.0 - 0.22 * smoothstep(0.60, 0.72, n3.a);
        float lane = abs(fract(abs(lat) / 3.7) - 0.5) * 2.0; a *= 0.90 + 0.13 * smoothstep(0.35, 0.75, lane) ;            // two darker wheel tracks in every lane
        float crack = smoothstep(0.045, 0.0, abs(n1.b - 0.5) * (0.5 + n1.r)) * smoothstep(0.52, 0.66, n1.a); a *= 1.0 - 0.45 * crack * smoothstep(90.0, 20.0, dist);
        float wear = 0.62 + 0.38 * smoothstep(0.32, 0.55, n2.r * 0.6 + n1.a * 0.4);
        float dash = sat((3.0 - abs(mod(uv.y, 12.0) - 6.0)) / max(fwidth(uv.y), 1e-3) + 0.5);
        if (fwidth(uv.y) > 5.0) dash = 0.5;
        float white = max(line(abs(lat) - (hw - 0.35), 0.085), line(abs(lat) - 3.7, 0.075) * dash), yel = line(abs(lat) - 0.17, 0.075);
        a = mix(a, vec3(0.80, 0.80, 0.76), white * wear); a = mix(a, vec3(0.86, 0.55, 0.07), yel * wear);
        float edge = smoothstep(hw - 0.05, hw + 0.7, abs(lat) + n2.r * 0.5 - 0.25);                                       // the verge creeps over the asphalt edge
        vec3 verge = region == 1 ? vec3(0.17, 0.14, 0.085) : region == 2 ? mix(vec3(0.24, 0.22, 0.20), vec3(0.78, 0.82, 0.88), u.misc2.y) : region == 3 ? vec3(0.34, 0.28, 0.18) : region == 4 ? vec3(0.46, 0.22, 0.12) : region == 5 ? vec3(0.23, 0.225, 0.215) : region == 6 ? vec3(0.105, 0.092, 0.088) : region == 7 ? vec3(0.16, 0.14, 0.075) : vec3(0.52, 0.36, 0.21);
        if (region == 5) emi += a * vec3(1.0, 0.68, 0.38) * u.skyTop.w * 1.5 * smoothstep(15.0, 0.0, length(vec2(max(abs(lat) - 8.5, 8.5 - abs(lat)), abs(mod(uv.y, 32.0) - 16.0))));     // under the street lights
        a = mix(a, verge * (0.75 + 0.5 * n2.r), edge);
        float pud = smoothstep(0.42, 0.60, n1.r + 0.12 * n2.r) * wet; vec3 nn = vec3((n2.g - 0.5) * 0.12, 1.0, (n2.a - 0.5) * 0.10) ;
        n = normalize(mix(n + (nn - vec3(0, 1, 0)) * smoothstep(60.0, 5.0, dist) * (1.0 - pud), n, 0.0));
        a *= mix(1.0, 0.55, wet); spec = mix(0.10, 0.9, wet) * (1.0 - edge * 0.7); gloss = mix(26.0, 160.0, wet); refl = wet * (0.35 + 0.65 * pud) * (1.0 - edge * 0.6);
        emi += a * vec3(1.0, 0.62, 0.28) * smoothstep(0.6, 0.1, ao) * (0.55 + 0.9 * smoothstep(3.5, 0.0, abs(mod(uv.y, 16.0) - 8.0)));            // tunnel lamps
    } else if (mat == 7) {
        vec4 n1 = texture(noiseTex, uv * vec2(0.11, 0.025)), n2 = texture(noiseTex, uv * 0.27);
        float ruts = smoothstep(0.5, 0.0, abs(abs(uv.x) - 1.1)); a *= (0.72 + 0.5 * n1.r) * (0.82 + 0.35 * n2.g) * (1.0 - 0.25 * ruts); a *= mix(1.0, 0.6, wet);
    } else if (mat == 2) {
        float far = smoothstep(90.0, 380.0, dist), side = smoothstep(0.35, 0.65, abs(n.x) / (abs(n.x) + abs(n.z) + 1e-3));
        vec4 n1 = ranged(wp.xz * 0.013, far * 0.8), n2 = ranged(wp.xz * 0.12, smoothstep(40.0, 200.0, dist)), n4 = texture(noiseTex, wp.xz * 0.0023);
        vec4 n3 = mix(ranged(vec2(wp.x, wp.y * 2.0) * 0.045, far), ranged(vec2(wp.z, wp.y * 2.0) * 0.045 + 0.5, far), side);
        float steep = smoothstep(0.86, 0.62, n.y + (n1.r - 0.5) * 0.35);
        vec3 rock = region == 4 ? mix(vec3(0.52, 0.21, 0.11), vec3(0.72, 0.42, 0.25), n3.r) : region == 0 ? mix(vec3(0.44, 0.24, 0.14), vec3(0.66, 0.43, 0.27), n3.r) : region == 2 ? mix(vec3(0.20, 0.20, 0.22), vec3(0.38, 0.36, 0.36), n3.r) : region == 3 ? mix(vec3(0.34, 0.27, 0.20), vec3(0.58, 0.48, 0.36), n3.r) : region == 5 ? mix(vec3(0.30, 0.29, 0.27), vec3(0.44, 0.43, 0.40), n3.r) : region == 6 ? mix(vec3(0.040, 0.036, 0.036), vec3(0.150, 0.125, 0.115), n3.r) : mix(vec3(0.17, 0.155, 0.13), vec3(0.32, 0.29, 0.25), n3.r);
        if (region == 4 || region == 0) { float st = texture(noiseTex, vec2(0.37, (wp.y + n1.r * 7.0) * 0.021)).r; rock *= 0.55 + 0.9 * st; rock = mix(rock, vec3(0.80, 0.60, 0.44), smoothstep(0.62, 0.70, st) * 0.5); }
        rock *= 0.7 + 0.6 * n3.g;
        a *= (0.62 + 0.76 * n1.r) * (0.78 + 0.44 * n2.r) * (0.88 + 0.24 * n4.r);
        if (region == 6) { float ck = smoothstep(0.040, 0.0, abs(n1.b - 0.5)) * smoothstep(0.50, 0.60, n4.r) * (1.0 - steep) * smoothstep(320.0, 60.0, dist); emi += vec3(3.2, 0.75, 0.08) * ck * (0.4 + 0.9 * n2.r); emi += vec3(0.9, 0.17, 0.02) * smoothstep(5.0, 0.0, wp.y) * (0.3 + n2.r); }     // it shows through the cracks, and lights its own shore
        if (region == 1 || region == 3 || region == 7) a = mix(a, a * vec3(1.35, 1.1, 0.7), smoothstep(0.5, 0.68, n4.a) * 0.6);
        a = mix(a, rock, steep);
        if (u.misc2.y > 0.01) { float s = u.misc2.y * smoothstep(0.58, 0.80, n.y + (n2.r - 0.5) * 0.3) * smoothstep(0.28, 0.48, n1.r + 0.18); a = mix(a, vec3(0.80, 0.85, 0.93) * (0.9 + 0.15 * n2.r), s); spec = mix(spec, 0.12, s); }
        n = normalize(n + vec3(n2.r - 0.5, 0.0, n2.a - 0.5) * 0.55 * smoothstep(160.0, 15.0, dist) + vec3(n3.r - 0.5, n3.a - 0.5, 0.0) * steep * 0.9);
        occ *= 0.75 + 0.35 * n1.r; a *= mix(1.0, 0.68, wet);
    } else if (mat == 3) {
        vec4 t = texture(leafTex, uv); vec2 g = fwidth(uv) * vec2(1024.0, 256.0); float m = max(g.x, g.y);
        alpha = sat((t.a - 0.42) / max(fwidth(t.a), 0.06) + 0.5); if (alpha < 0.02) discard;
        a *= t.rgb * 1.6; vec3 l = u.sun.xyz; float back = pow(max(dot(-v, l), 0.0), 3.0);
        emi = a * u.sunCol.rgb * (0.10 + 0.45 * back) * 0.35 * mix(1.0, shadowAt(rel, n), 0.8);
        if (u.misc2.y > 0.01) { float s = u.misc2.y * smoothstep(0.35, 0.75, t.r * 0.7 + n.y * 0.45); a = mix(a, vec3(0.80, 0.85, 0.92), s * 0.75); }
        n = dot(n, v) < -0.35 ? -n : n; spec = 0.02;
    } else if (mat == 4) {
        float t = u.cam.w; vec4 w1 = texture(noiseTex, wp.xz * 0.021 + vec2(t * 0.011, t * 0.007)), w2 = texture(noiseTex, wp.xz * 0.063 - vec2(t * 0.016, -t * 0.02)), w3 = texture(noiseTex, wp.xz * 0.0041 + t * 0.002);
        vec2 g = (w1.ra - 0.5) * 0.5 + (w2.ra - 0.5) * 0.35; n = normalize(vec3(g.x, 1.6 + dist * 0.004, g.y));
        a = mix(vec3(0.008, 0.075, 0.095), vec3(0.02, 0.17, 0.17), w3.r); refl = 1.0; spec = 2.2; gloss = 260.0;
        float foam = smoothstep(0.62, 0.72, w1.r * 0.6 + w2.r * 0.4 + col.r * 0.28); a = mix(a, vec3(0.75), foam * (region == 3 ? 0.7 : region == 5 ? 0.25 : 0.0));
        if (region == 7) { n = normalize(vec3(g.x * 0.35, 1.6 + dist * 0.004, g.y * 0.35)); a = mix(vec3(0.020, 0.026, 0.012), vec3(0.045, 0.050, 0.020), w3.r); float weed = smoothstep(0.56, 0.62, texture(noiseTex, wp.xz * 0.017).r * 0.75 + texture(noiseTex, wp.xz * 0.21).a * 0.25); a = mix(a, vec3(0.13, 0.18, 0.045) * (0.7 + 0.6 * texture(noiseTex, wp.xz * 0.5).g), weed); refl = 1.0 - 0.9 * weed; spec = mix(1.6, 0.05, weed); }     // still, black, and half covered in weed
    } else if (mat == 16) {     // a crust with the melt moving under it
        float t = u.cam.w; vec4 w1 = texture(noiseTex, wp.xz * 0.011 + vec2(t * 0.0011, t * 0.0006)), w2 = texture(noiseTex, wp.xz * 0.043 + w1.ra * 0.05 - t * 0.0013); float cr = smoothstep(0.13, 0.0, abs(w1.b - 0.5)) + 0.55 * smoothstep(0.08, 0.0, abs(w2.b - 0.5)); float hot = smoothstep(0.50, 0.66, w1.r * 0.7 + w2.r * 0.3), far = smoothstep(200.0, 1100.0, dist);
        a = vec3(0.035, 0.027, 0.025) * (0.6 + 0.9 * w2.g); emi = (vec3(4.2, 0.95, 0.09) * cr + vec3(5.0, 1.5, 0.16) * hot + vec3(0.30, 0.045, 0.008)) * mix(1.0, 0.30, far); spec = 0.2;
    } else if (mat == 5) { emi = a * 6.0; a *= 0.2; }
    else if (mat == 6) { vec4 n1 = texture(noiseTex, wp.xz * 0.07 + wp.y * 0.13); a *= 0.8 + 0.4 * n1.r; spec = 0.6; gloss = 50.0; refl = 0.25; }
    else if (mat == 8) { float c = abs(fract(uv.x * 1.0 + abs(uv.y - 0.5) * 0.9) - 0.5); a = mix(vec3(0.03), vec3(0.95, 0.62, 0.05), sat((0.25 - c) / max(fwidth(c), 1e-3) + 0.5)); emi = a * 0.15; float b = min(min(uv.x, 3.0 - uv.x) , min(uv.y, 1.0 - uv.y)); if (b < 0.05) a = vec3(0.9); }
    else if (mat == 9) { vec4 n1 = texture(noiseTex, vec2(uv.x * 0.6, uv.y * 0.05)); a *= 0.45 + 1.1 * n1.r; n = normalize(n + (n1.a - 0.5) * vec3(0.6, 0.0, 0.6)); }
    else if (mat == 10) { vec4 n1 = texture(noiseTex, wp.xz * 0.11 + wp.y * 0.07), n2 = texture(noiseTex, vec2(wp.x - wp.z, wp.y) * 0.31); a *= (0.55 + 0.7 * n1.r) * (0.75 + 0.5 * n2.g); n = normalize(n + (vec3(n1.r, n1.a, n2.r) - 0.5) * 0.8);
        if (u.misc2.y > 0.01) a = mix(a, vec3(0.82, 0.86, 0.93), u.misc2.y * smoothstep(0.35, 0.7, n.y)); }
    else if (mat == 11) { vec2 c = floor(uv), f = fract(uv); float w = step(0.2, f.x) * step(f.x, 0.8) * step(0.25, f.y) * step(f.y, 0.8); float on = step(0.45, fract(sin(dot(c, vec2(12.9, 78.2)) + dot(floor(col.rgb * 255.0 + 0.5), vec3(0.71, 0.37, 0.53))) * 4375.5)); if (region == 5) on *= 0.45 + 0.55 * fract(on + dot(c, vec2(0.37, 0.73))); float blur = sat(max(fwidth(uv.x), fwidth(uv.y)) * 1.6 - 0.4); w = mix(w, 0.36, blur); on = mix(on, 0.55, blur); if (region == 5) { vec4 n1 = texture(noiseTex, vec2(wp.x + wp.z, wp.y) * 0.05); a *= 0.8 + 0.35 * n1.r; }
        a = mix(a, vec3(0.05, 0.06, 0.08), w); emi = vec3(1.0, 0.68, 0.32) * w * on * (region == 5 ? 0.06 + 0.85 * u.skyTop.w : 0.15 + 2.4 * u.skyTop.w); spec = mix(0.05, 0.5, w); }
    else if (mat == 12) { vec2 c = floor(uv * 1.0); a = mod(c.x + c.y, 2.0) < 0.5 ? vec3(0.03) : vec3(0.92); emi = a * 0.25; }
    else if (mat == 13) { vec4 n1 = texture(noiseTex, uv * vec2(0.07, 0.05)); a *= 0.6 + 0.6 * n1.r; float j = line(mod(uv.y, 8.0) - 4.0, 0.05); a *= 1.0 - 0.5 * j;
        float lamp = smoothstep(2.6, 0.0, abs(mod(uv.y, 16.0) - 8.0)); emi = a * vec3(1.0, 0.62, 0.28) * (0.35 + 1.6 * lamp) * smoothstep(0.0, 1.0, uv.x / 6.0) * 1.2; }
    else if (mat == 14) { vec4 n1 = texture(noiseTex, wp.xz * 0.35), n2 = texture(noiseTex, wp.xz * 0.05); float r = length(wp.xz); a = vec3(0.075, 0.080, 0.098) * (0.8 + 0.4 * n2.r);
        n = normalize(vec3((n1.r - 0.5) * 0.004, 1.0, (n1.a - 0.5) * 0.004)); refl = 0.8; float ring = line(r - 3.6, 0.02) + 0.5 * line(r - 3.75, 0.01); emi = vec3(1.6, 0.42, 0.08) * ring * 2.0; spec = 0.3; gloss = 90.0; }
    else if (mat == 15) { vec4 n1 = texture(noiseTex, vec2(wp.x + wp.z, wp.y) * 0.09); a *= 0.7 + 0.5 * n1.r; }
    float sh = shadowAt(rel, normalize(nrm)); float nl = max(dot(n, u.sun.xyz), 0.0);
    if (mat == 3) nl = nl * 0.75 + 0.2;
    vec3 sp = vec3(0.0); vec3 ll = localLights(rel, n, v, gloss, sp);
    float tun = mat == 13 ? 0.0 : 1.0;
    vec3 L = hemi(n) * occ + u.sunCol.rgb * nl * sh * tun * (mat == 4 ? 0.4 : 1.0) * smoothstep(0.0, 0.35, occ) + ll;
    if (mat == 14) L = vec3(1.0);
    vec3 c = a * L + emi;
    vec3 h = normalize(u.sun.xyz + v); float fr = pow(1.0 - max(dot(n, v), 0.0), 5.0);
    c += u.sunCol.rgb * sh * spec * pow(max(dot(n, h), 0.0), gloss) * (0.25 + fr) * nl * tun * smoothstep(0.0, 0.35, occ); c += sp * spec;
    if (refl > 0.01) {
        vec3 r = reflect(-v, n); r.y = abs(r.y); vec3 e = mat == 14 ? min(studio(r), vec3(0.45)) * smoothstep(9.0, 1.5, length(wp.xz)) * 0.5 : skyBase(r); float k = refl * (mat == 6 ? 0.5 : mat == 14 ? 0.12 + 0.5 * fr : 0.03 + 0.85 * fr);
        c = mix(c, e * (mat == 14 ? 1.0 : smoothstep(0.0, 0.5, occ)), k);
    }
    if (mat == 14) c = mix(vec3(0.016, 0.018, 0.025) + vec3(0.069, 0.074, 0.095) * exp(-abs(v.y) * 5.0), c, smoothstep(15.0, 4.5, length(wp.xz)));
    o = vec4(fogged(c, rel), alpha);
}
