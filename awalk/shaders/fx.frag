#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec3 rel; layout(location = 1) in vec4 col; layout(location = 2) in vec4 uv; layout(location = 0) out vec4 o;
// kinds: 0 soft smoke, 1 glow, 2 streak (spark, rain), 3 skid mark, 4 flame, 5 flat arrow/marker, 6 contact shadow, 7 speed ring
void main() {
    int k = int(uv.z + 0.5); vec2 p = uv.xy * 2.0 - 1.0; float r = length(p), a = 0.0; vec3 c = col.rgb; float dist = length(rel);
    if (k == 0) { float n = texture(noiseTex, uv.xy * 0.35 + col.a * 0.7 + fract(col.r * 7.0)).r; a = smoothstep(1.0, 0.15, r + (n - 0.5) * 0.9) * col.a; c *= hemi(vec3(0.0, 1.0, 0.0)) * 1.1 + u.sunCol.rgb * 0.32; vec3 sp = vec3(0.0); c += col.rgb * localLights(rel, vec3(0.0, 1.0, 0.0), vec3(0.0, 1.0, 0.0), 1.0, sp) * 0.5; }
    else if (k == 1) { a = pow(max(1.0 - r, 0.0), 2.6) * col.a; c *= 4.0; }
    else if (k == 2) { a = smoothstep(1.0, 0.1, abs(p.x)) * smoothstep(1.0, 0.3, abs(p.y)) * col.a; }
    else if (k == 3) { float n = texture(noiseTex, rel.xz * 0.0 + uv.xy * vec2(0.3, 1.0)).g; a = smoothstep(1.0, 0.6, abs(p.x)) * col.a * (0.55 + 0.6 * n); c = vec3(0.012); }
    else if (k == 4) { a = pow(max(1.0 - r, 0.0), 1.5) * col.a; c = mix(c, vec3(1.0, 0.95, 0.9), smoothstep(0.6, 0.0, r)) * 7.0; }
    else if (k == 5) { a = col.a; c *= 1.6; }
    else if (k == 6) { vec2 q = max(abs(p) - 0.45, 0.0) / 0.55; a = smoothstep(1.0, 0.0, length(q)) * col.a; c = vec3(0.0); }
    else if (k == 8) {     // a jet of burning nitro: uv.y runs from the nozzle to where it has burnt out
        float n = texture(noiseTex, vec2(uv.x * 0.22 + col.g, uv.y * 1.1 - u.cam.w * 3.7)).r, w = abs(p.x) + (n - 0.5) * 0.9 * uv.y;
        float core = smoothstep(0.55, 0.0, w) * smoothstep(0.55, 0.0, uv.y); a = pow(clamp(1.0 - w, 0.0, 1.0), 1.4) * pow(1.0 - uv.y, 1.5) * (0.55 + 0.9 * n) * col.a; c = mix(c * vec3(0.55, 0.75, 1.0), mix(c, vec3(0.8, 0.95, 1.0), 0.6), core * core) * mix(2.6, 6.0, core * core); }
    else if (k == 9) { a = pow(max(1.0 - abs(p.x), 0.0), 1.6) * pow(1.0 - uv.y, 1.4) * col.a; c *= 3.5; }     // what a flashing light leaves behind
    else if (k == 10) {    // a heat line on the asphalt: two tire tracks with embers crawling along them. uv.y is distance along the road
        float n = texture(noiseTex, vec2(uv.x * 0.30, uv.y * 0.21)).r, m = texture(noiseTex, vec2(uv.x * 0.17 + 0.4, uv.y * 0.09 + u.cam.w * 0.22)).g, x = abs(p.x);
        float track = smoothstep(0.14, 0.03, abs(x - 0.58) + (n - 0.5) * 0.10), haze = pow(1.0 - x, 0.8) * 0.34, g = 0.55 + 0.9 * m; a = clamp(track * (0.65 + 0.5 * n) + haze, 0.0, 1.0) * col.a;
        c = mix(c, vec3(1.0, 0.55, 0.16), track * smoothstep(0.50, 0.85, m) * 0.60) * mix(1.2, 3.4, track) * g; }
    else if (k == 11) {    // a wall of water. uv.x runs along the road, uv.y from the foot of the wave to its lip
        float t = u.cam.w; vec4 w1 = texture(noiseTex, vec2(uv.x * 0.55 + uv.y * 0.12, uv.y * 0.85 - t * 0.55)), w2 = texture(noiseTex, vec2(uv.x * 1.9 - t * 0.05, uv.y * 2.3 - t * 1.05)), w3 = texture(noiseTex, vec2(uv.x * 6.0, uv.y * 4.0 - t * 2.1)); float foam = smoothstep(0.50, 0.74, w1.r * 0.62 + w2.a * 0.42 + 0.30 * smoothstep(0.55, 1.0, uv.y) - 0.04 + 0.12 * (w3.g - 0.5)); foam = max(foam, smoothstep(0.78, 0.93, uv.y + (w2.r - 0.5) * 0.45)); foam = max(foam, 0.18 * smoothstep(0.06, 0.02, abs(w1.b - 0.5)) * smoothstep(0.2, 0.7, uv.y));
        vec3 n = normalize(cross(dFdx(rel), dFdy(rel)) + 1e-6), v = normalize(rel); if (dot(n, v) > 0.0) n = -n; n = normalize(n + (w2.rgb - 0.5) * 0.55 + (w3.rgb - 0.5) * 0.25); float nl = max(dot(n, u.sun.xyz), 0.0), through = max(dot(v, u.sun.xyz), 0.0); vec3 sk = skyBase(reflect(v, n)); float fr = 0.03 + 0.6 * pow(1.0 - max(-dot(n, v), 0.0), 4.0);
        vec3 lit = hemi(n) * 1.2 + u.sunCol.rgb * (nl * 0.55 + 0.25), body = mix(vec3(0.004, 0.026, 0.040), vec3(0.030, 0.135, 0.140), smoothstep(0.25, 0.95, uv.y)) * (lit * 0.8 + u.sunCol.rgb * through * 0.35) * (0.45 + 1.1 * w1.a); vec3 sp = vec3(0.0); vec3 ll = localLights(rel, n, -v, 60.0, sp);
        c = body * 1.5 + sk * fr + sp * 0.4 + body * ll; c = mix(c, vec3(0.62, 0.70, 0.72) * (lit * 0.85 + ll * 0.6), foam * 0.92); a = col.a * mix(0.93, 1.0, foam); }
    else if (k == 12) {    // a lump of a dust or snow cloud, lit like something round. The fraction of the kind says which lump
        float s = fract(uv.z) * 7.3, t = u.cam.w * 0.05; vec2 q = uv.xy; vec4 n1 = texture(noiseTex, q * 0.42 + vec2(s, s * 1.7) + t * 0.4), n2 = texture(noiseTex, q * 1.25 + vec2(s * 2.1, -s) - t); float e = r + (n1.r - 0.5) * 1.05 + (n2.a - 0.5) * 0.42; a = smoothstep(1.0, 0.28, e) * col.a; if (a < 0.003) discard;
        float z = sqrt(max(1.0 - min(r * r, 1.0), 0.0)); vec2 g = vec2(texture(noiseTex, (q + vec2(0.05, 0.0)) * 0.42 + vec2(s, s * 1.7) + t * 0.4).r - n1.r, texture(noiseTex, (q + vec2(0.0, 0.05)) * 0.42 + vec2(s, s * 1.7) + t * 0.4).r - n1.r) * 7.0 + vec2(texture(noiseTex, (q + vec2(0.02, 0.0)) * 1.25 + vec2(s * 2.1, -s) - t).a - n2.a, texture(noiseTex, (q + vec2(0.0, 0.02)) * 1.25 + vec2(s * 2.1, -s) - t).a - n2.a) * 5.0; float an = fract(uv.z) / 0.45 * 6.2831853; vec2 l = p * 0.75 - g; vec2 sc = vec2(l.x * cos(an) - l.y * sin(an), l.x * sin(an) + l.y * cos(an));
        vec3 n = normalize(u.camR.xyz * sc.x + u.camU.xyz * sc.y - u.camF.xyz * (z * 0.7 + 0.25)); float nl = dot(n, u.sun.xyz); vec3 sp = vec3(0.0); c *= 1.0 + 0.9 * smoothstep(0.35, 0.8, col.g); c *= hemi(n) * (0.70 + 0.55 * n2.a) + u.sunCol.rgb * (max(nl, 0.0) * 0.42 + 0.05) + localLights(rel, n, n, 1.0, sp) * 0.6; }
    else if (k == 13) {    // the wall of a twister: a turning tube, painted on a flat strip. uv.y is height
        float x = clamp(p.x, -1.0, 1.0), an = asin(x) / PI, t = u.cam.w; vec2 q = vec2(an * 0.8 + t * 0.55 + uv.y * 0.22, uv.y * 0.62 - an * 0.55 + t * 0.12); vec4 n1 = texture(noiseTex, q), n2 = texture(noiseTex, q * vec2(2.1, 2.9) + vec2(0.3 + t * 0.2, 0.3)); float d = n1.r * 0.65 + n2.a * 0.45, z = sqrt(max(1.0 - x * x, 0.0)); a = smoothstep(1.0, 0.72, abs(x) + (d - 0.5) * 0.55) * col.a * (0.70 + 0.5 * d);
        vec3 n = normalize(u.camR.xyz * x - u.camF.xyz * (z + 0.05) + u.camU.xyz * (n2.r - 0.5)); c *= (hemi(n) + u.sunCol.rgb * (max(dot(n, u.sun.xyz), 0.0) * 0.42 + 0.06)) * mix(0.30, 1.35, smoothstep(0.32, 0.72, d)); }
    else if (k == 14) {    // stripes across lanes that are about to be shut. uv in meters
        float s = fract((uv.x + uv.y) * 0.28), f_ = fwidth((uv.x + uv.y) * 0.28); a = (smoothstep(0.0, f_ + 0.02, s) * smoothstep(0.52 + f_, 0.50, s) + 0.10) * col.a * smoothstep(0.8, 0.2, f_ * 1.2); c *= 2.4; }
    else { a = smoothstep(0.12, 0.0, abs(r - 0.85)) * col.a; c *= 3.0; }
    if (a < 0.003) discard; float f = exp(-pow(dist * u.horizon.w, 1.35)); if (k >= 11 && k <= 13) c = mix(hazeAt(rel / max(dist, 1e-3)), c, f); else a *= mix(0.25, 1.0, f);
    a = isnan(a) ? 0.0 : min(a, 1.0); o = vec4(safe(c * a, vec3(60.0, 0.0, 60.0)), a * (1.0 - uv.w));
}
