#version 450
#include "common.glsl"
layout(location = 0) in vec3 vRel;
layout(location = 1) in vec3 vN;
layout(location = 2) in vec4 vC;
layout(location = 3) in vec2 vUV;
layout(location = 4) flat in uvec4 vM;
layout(location = 5) in vec3 vW;
layout(location = 0) out vec4 o;

float shadowAt(vec3 w, vec3 N) {
    if (U.sunCol.w <= 0.0) return 1.0;
    vec4 s = U.shadow * vec4(w + N * 0.05, 1.0); vec2 uv = s.xy * 0.5 + 0.5;
    if (uv.x < 0.0 || uv.y < 0.0 || uv.x > 1.0 || uv.y > 1.0 || s.z > 1.0) return 1.0;
    float z = s.z - 0.0012, tx = 1.0 / 2048.0, a = 0.0;
    for (int i = -1; i <= 1; i++) for (int j = -1; j <= 1; j++) a += texture(shadowMap, vec3(uv + vec2(i, j) * tx * 1.25, z));
    return mix(1.0, a / 9.0, U.sunCol.w);
}

void main() {
    uint mi = vM.x; vec4 m0 = U.mat[mi * 4u], m1 = U.mat[mi * 4u + 1u], m2 = U.mat[mi * 4u + 2u], m3 = U.mat[mi * 4u + 3u];
    int model = int(m2.x + 0.5); float t = U.cam.w; bool trans = (vM.z & 1u) != 0u;
    vec4 base = vC * m0;
    if (vM.y > 0u) {
        uint s = vM.y - 1u; vec2 org = s < 32u ? vec2(float(s % 16u), float(s / 16u)) * 64.0 : vec2(float(s % 32u) * 64.0, 1856.0 + float(s / 32u - 1u) * 64.0);
        vec2 uv = fract(vUV * max(m3.x, 0.01));
        base *= texelFetch(atlasN, ivec2(org + min(uv * 64.0, vec2(63.0))), 0);
    }
    if (!trans && base.a < 0.5) discard;
    vec3 N = normalize(vN); vec3 V = normalize(-vRel); float dist = length(vRel);
    float edge = 0.0;
    if (m3.y > 0.001) { float n = n3(vW * 3.0) * 0.7 + n3(vW * 9.0) * 0.3; if (n < m3.y) discard; edge = 1.0 - smoothstep(0.0, 0.05, n - m3.y); }
    if (model == 8) N = normalize(N + vec3(sin(vW.x * 3.0 + t * 2.0) + sin(vW.z * 5.0 - t * 1.3) * 0.5, 0.0, cos(vW.z * 2.7 + t * 1.7) + cos(vW.x * 4.1 + t) * 0.5) * 0.1);
    float sh = shadowAt(vW, N);
    vec3 L = U.sun.xyz; float ndl = max(dot(N, L), 0.0);
    if (model == 2) { float st = max(m3.z, 1.0); ndl = floor(ndl * st + 0.5) / st; sh = step(0.5, sh); }
    vec3 hemi = mix(U.ambCol.rgb * 0.45, U.ambCol.rgb, N.y * 0.5 + 0.5) * U.sun.w;
    vec3 diff = hemi + U.sunCol.rgb * ndl * sh;
    float gl = max(m1.y, 1.0), norm = (gl + 8.0) / 25.0;
    vec3 spec = U.sunCol.rgb * pow(max(dot(N, normalize(L + V)), 0.0), gl) * m1.x * sh * norm;
    for (int i = 0; i < 16; i++) {
        vec4 lp = U.lp[i]; if (lp.w <= 0.0) continue;
        vec3 d = lp.xyz - vRel; float dd = length(d); float at = clamp(1.0 - dd / lp.w, 0.0, 1.0); at *= at; if (at <= 0.0) continue;
        vec3 l = d / dd; float nl = max(dot(N, l), 0.0); if (model == 2) nl = step(0.3, nl);
        diff += U.lc[i].rgb * nl * at; spec += U.lc[i].rgb * pow(max(dot(N, normalize(l + V)), 0.0), gl) * m1.x * at * norm;
    }
    if (U.spotCol.w > 0.0) {
        vec3 d = U.spotPos.xyz - vRel; float dd = length(d); vec3 l = d / max(dd, 0.001);
        float cone = smoothstep(U.spotDir.w, U.spotDir.w + 0.06, dot(-l, U.spotDir.xyz)); float at = clamp(1.0 - dd / U.spotPos.w, 0.0, 1.0); at *= at * cone;
        diff += U.spotCol.rgb * max(dot(N, l), 0.0) * at; spec += U.spotCol.rgb * pow(max(dot(N, normalize(l + V)), 0.0), gl) * m1.x * at * norm;
    }
    vec3 col = base.rgb * diff + spec;
    float fres = pow(1.0 - max(dot(N, V), 0.0), 3.0);
    float alpha = base.a;
    if (model == 1) col = base.rgb;
    if (model == 3) { col = base.rgb * (0.3 + diff * 0.3) + base.rgb * fres * 2.5; alpha = base.a * (0.15 + fres * 0.85); }
    if (model == 4) { vec3 r = reflect(-V, N); vec3 env = skyCol(r) + vec3(step(0.0, sin(r.y * 14.0)) * 0.12); col = mix(col, env * base.rgb * 1.6 + spec, clamp(m3.w, 0.0, 1.0)); }
    if (model == 5) { vec3 r = reflect(-V, N); col = skyCol(r) * 0.5 * base.rgb + spec * 2.0 + base.rgb * fres; alpha = mix(base.a * 0.3, 1.0, fres * 0.8); }
    if (model == 6) col = base.rgb * (1.0 + m1.z * 2.0);
    if (model == 7) { float sl = 0.5 + 0.5 * sin(gl_FragCoord.y * 1.6 - t * 8.0); col = base.rgb * (0.6 + fres * 2.0) * (0.6 + 0.6 * sl); alpha = base.a * (0.35 + 0.4 * sl) * (0.85 + 0.15 * sin(t * 30.0)); }
    if (model == 8) { vec3 r = reflect(-V, N); col = mix(col, skyCol(r), 0.45 + fres * 0.4) + spec; alpha = mix(base.a, 1.0, fres); }
    if (model == 9) { float s = h3(vec3(floor(gl_FragCoord.xy * 0.5), floor(t * 24.0))); col = vec3(s) * base.rgb * 1.4; }
    if (model == 10) col = base.rgb * diff * 0.6 + base.rgb * pow(fres, 1.5) * 1.6 + spec;
    if (model == 11) col = base.rgb * (hemi * 1.3 + vec3(ndl * sh * 0.7));
    if (model == 0 && m3.w > 0.0) { vec3 r = reflect(-V, N); col = mix(col, skyCol(r) * base.rgb + spec, m3.w * (0.3 + 0.7 * fres)); }
    col += base.rgb * m1.z * (model == 6 ? 0.0 : 1.0);
    col += fres * m1.w;
    col += edge * vec3(2.0, 1.5, 0.9);
    float fd = U.fogCol.w;
    if (fd > 0.0) { float hf = exp(-max(vW.y - U.fogP.x, 0.0) * U.fogP.y); float f = 1.0 - exp(-dist * fd * (0.35 + 0.65 * hf)); col = mix(col, U.fogCol.rgb, clamp(f, 0.0, 1.0)); }
    o = trans ? vec4(col, clamp(alpha, 0.0, 1.0)) : vec4(col, dist);
}
