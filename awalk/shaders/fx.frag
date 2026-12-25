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
    else { a = smoothstep(0.12, 0.0, abs(r - 0.85)) * col.a; c *= 3.0; }
    if (a < 0.003) discard; float f = exp(-pow(dist * u.horizon.w, 1.35)); a *= mix(0.25, 1.0, f);
    o = vec4(c * a, a * (1.0 - uv.w));
}
