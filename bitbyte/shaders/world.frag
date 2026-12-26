#version 460
// A dark office. Up to 16 lamps and screens light it; every computer and table is also a box that rays are tested against, which
// gives the shadows. The air itself glows a little around each light. Material numbers: enum Mat in render.h.
#extension GL_EXT_buffer_reference : require
struct Light { vec4 p, c; };      // place, reach / color, how much the air glows
struct Box { vec4 c, h; };        // middle, yaw / half size, id
layout(buffer_reference, std430) readonly buffer Scene { vec4 fog; vec4 amb; ivec4 n; Light L[16]; Box B[64]; };
layout(push_constant) uniform PC { mat4 vp; vec4 cam; vec4 obj; vec4 misc; Scene S; vec2 res; } U;      // misc: mood, flash, tilt, id
layout(location = 0) in vec3 vCol;
layout(location = 1) in vec2 vUv;
layout(location = 2) in vec3 vNrm;
layout(location = 3) in vec3 vWorld;
layout(location = 4) in float vAo;
layout(location = 5) flat in int vMat;
layout(location = 0) out vec4 o;

float hash(vec2 p) { vec3 q = fract(vec3(p.xyx) * 0.1031); q += dot(q, q.yzx + 33.33); return fract((q.x + q.y) * q.z); }
float noise(vec2 p) { vec2 i = floor(p), f = fract(p); f = f * f * (3.0 - 2.0 * f); return mix(mix(hash(i), hash(i + vec2(1, 0)), f.x), mix(hash(i + vec2(0, 1)), hash(i + vec2(1, 1)), f.x), f.y); }
vec3 toBox(vec3 v, float a) { float c = cos(a), s = sin(a); return vec3(v.x * c + v.z * s, v.y, -v.x * s + v.z * c); }

float shadow(vec3 p, vec3 l, float dist) {      // rays that only graze a box are let through in part, which softens the edges
    float s = 1.0;
    for (int i = 0; i < U.S.n.y; i++) {
        Box b = U.S.B[i]; if (b.h.w == U.misc.w) continue;
        vec3 q = p - b.c.xyz, r = l; float along = dot(b.c.xyz - p, l); if (along < -1.5 || along > dist + 1.5) continue;
        q = toBox(q, b.c.w); r = toBox(r, b.c.w); vec3 inv = 1.0 / (r + vec3(1e-5)), k = abs(inv) * b.h.xyz, m = -inv * q; vec3 a = m - k, c = m + k;
        float n = max(max(a.x, a.y), max(a.z, 0.0)), f = min(min(c.x, c.y), min(c.z, dist)); s *= 1.0 - smoothstep(0.0, 0.03 + 0.10 * n, f - n); if (s < 0.02) return 0.0;
    }
    return s;
}
float contact(vec3 p) { float s = 1.0; for (int i = 0; i < U.S.n.y; i++) { Box b = U.S.B[i]; vec3 q = abs(toBox(p - b.c.xyz, b.c.w)) - b.h.xyz; s *= 1.0 - 0.6 * exp(-length(max(q, 0.0)) * 11.0); } return s; }

vec3 screenFace(vec2 uv, vec3 phos) {      // drawn on a coarse grid, like the characters of an old terminal
    float mood = U.misc.x, t = U.cam.w; int m = int(mood + 0.5); vec2 g = vec2(40.0, 30.0), c = floor(uv * g), p = c - vec2(19.5, 14.0); float on = 0.0; vec3 bg = phos * 0.10;
    if (m == 4) return vec3(0.004, 0.006, 0.007);
    vec2 e = vec2(abs(p.x) - 8.0, p.y + 3.0); float blink = step(0.97, fract(t * 0.23 + U.misc.w * 0.37));
    if (m == 0) {                         // working late: lines of text
        float row = floor(c.y / 2.0), l = 6.0 + floor(hash(vec2(row + floor(t * 1.5), U.misc.w)) * 28.0); on = step(mod(c.y, 2.0), 0.5) * step(3.0, c.x) * step(c.x, l) * step(0.25, hash(vec2(c.x, row + floor(t * 1.5)))) * step(2.0, c.y) * step(c.y, 27.0);
    } else if (m == 1) {                  // it has seen you
        vec2 q = e + vec2(sin(t * 31.0) * 0.6, 0.0); on = step(length(q), 4.6) * step(1.9, length(q - vec2(0.0, 0.4))) * (1.0 - blink); vec2 k = p - vec2(0.0, 9.0); on = max(on, step(abs(k.y - sin(k.x * 1.3 + t * 9.0) * 1.2), 0.8) * step(abs(k.x), 7.0));
    } else if (m == 2 || m == 3) {        // about to bite back
        on = step(length(e), 4.6) * step(-p.x * sign(p.x) * 0.55 + 1.6, e.y - 0.6 + 2.2) * step(1.2, length(e - vec2(-1.0, 1.2))); vec2 k = p - vec2(0.0, 8.5); on = max(on, step(abs(k.x), 10.0) * step(abs(k.y), 2.6) * step(0.5, abs(mod(k.x + (k.y > 0.0 ? 2.0 : 0.0), 4.0) - 1.5) + 0.2 - abs(k.y) * 0.1));
        phos = m == 3 ? mix(vec3(1.0, 0.95, 0.85), phos, step(0.5, fract(t * 9.0))) : vec3(1.0, 0.16, 0.07); bg = phos * (m == 3 ? 0.35 : 0.12);
    } else {                              // stunned: crosses for eyes
        on = step(abs(abs(e.x) - abs(e.y)), 0.8) * step(abs(e.x), 3.6); vec2 k = p - vec2(0.0, 9.0); on = max(on, step(abs(k.y), 0.6) * step(abs(k.x), 5.0));
    }
    vec2 f = abs(fract(uv * g) - 0.5); float dot_ = smoothstep(0.62, 0.30, max(f.x, f.y)); float scan = 0.85 + 0.15 * sin(uv.y * 190.0 - t * 14.0); vec2 v = uv * 2.0 - 1.0; float vig = 1.0 - 0.45 * dot(v, v) * 0.5;
    return (bg + phos * on * (0.35 + 0.65 * dot_) * 2.3) * scan * vig;
}

void main() {
    vec3 n = normalize(vNrm), ray = vWorld - U.cam.xyz, c = vCol, glow = vec3(0); float D = length(ray), gloss = 0.0, ao = clamp(vAo, 0.0, 1.0), t = U.cam.w; ray /= D; ao = 0.18 + 0.82 * ao; bool vox = vUv.x >= 0.0;
    if (vMat <= 3 && vox) { vec2 q = fract(vUv), w = fwidth(vUv); float e = min(min(q.x, 1.0 - q.x), min(q.y, 1.0 - q.y)), far = clamp(1.6 - max(w.x, w.y) * 4.0, 0.0, 1.0); c *= 1.0 + (hash(floor(vUv) + n.xy * 17.0) - 0.5) * 0.30; c *= 1.0 - 0.30 * far * (1.0 - smoothstep(0.02, 0.10, e)); }
    if (vMat == 1) gloss = 0.7;
    else if (vMat == 2) gloss = 1.4;
    else if (vMat == 3) { glow = c * 1.8; }
    else if (vMat == 4) { glow = screenFace(vUv, c); c = vec3(0.01); gloss = 1.0; }
    else if (vMat == 5) {                 // carpet tiles, each laid a quarter turn from the next
        vec2 q = vWorld.xz / 0.5, i = floor(q), f = fract(q); float turn_ = mod(i.x + i.y, 2.0), fine = clamp(1.3 - fwidth(q.x) * 26.0, 0.0, 1.0); float pile = noise((turn_ > 0.5 ? f.yx * vec2(9.0, 60.0) : f * vec2(9.0, 60.0)) + i * 7.0); c *= 0.82 + 0.16 * turn_ + 0.40 * (pile - 0.5) * fine; vec2 e = min(f, 1.0 - f); c *= 0.75 + 0.25 * smoothstep(0.0, 0.02, min(e.x, e.y)); c *= 0.8 + 0.4 * noise(vWorld.xz * 1.7); ao *= contact(vWorld);
    } else if (vMat == 6) { c *= 0.90 + 0.12 * noise(vUv * 2.3) + 0.06 * hash(floor(vUv * 90.0)); ao *= contact(vWorld); c = mix(c, c * 0.35, step(vWorld.y, 0.10)); }
    else if (vMat == 7) {                 // window: the city, a few people still up
        vec2 q = vUv * vec2(1.0, 1.0) + ray.xz * 0.6; float top = 0.35 + 0.9 * hash(vec2(floor(q.x * 1.6), 3.0)), sky = clamp(vUv.y * 0.5, 0.0, 1.0); glow = mix(vec3(0.030, 0.045, 0.085), vec3(0.008, 0.012, 0.035), sky);
        if (vUv.y < top) { vec2 w = vec2(q.x * 14.0, vUv.y * 16.0), i = floor(w), f = fract(w); float lit = step(0.80, hash(i + 5.0)); glow = vec3(0.004, 0.006, 0.012) + lit * step(0.25, f.x) * step(0.3, f.y) * mix(vec3(0.55, 0.33, 0.12), vec3(0.20, 0.30, 0.42), hash(i)) * 0.9; }
        c = vec3(0.01); gloss = 1.0;
    } else if (vMat == 8) { gloss = 1.6; ao = 1.0; glow = c * 0.20; }      // teeth
    else if (vMat == 9) { gloss = 1.0; ao = 1.0; glow = c * 0.05; c *= 0.85 + 0.3 * noise(vUv * 30.0); }
    else if (vMat == 10) { float h = t * 0.35 + vWorld.y * 0.9 + U.misc.w * 0.21; glow = (0.5 + 0.5 * cos(6.2832 * (h + vec3(0.0, 0.33, 0.67)))) * (U.misc.x > 3.5 && U.misc.x < 4.5 ? 0.0 : 1.7); c = vec3(0.05); }
    else if (vMat == 11) { vec2 f = fract(vWorld.xz / 0.6), e = min(f, 1.0 - f); c *= 0.7 + 0.3 * smoothstep(0.0, 0.03, min(e.x, e.y)); c *= 0.92 + 0.16 * step(0.6, noise(vWorld.xz * 70.0)); }
    else if (vMat == 12) { o = vec4(1.0 - exp(-c * 3.0 * (0.7 + 0.3 * sin(t * 40.0))), 1.0); o.rgb = pow(o.rgb, vec3(1.0 / 2.2)); return; }      // sparks and warnings

    vec3 lit = c * mix(U.S.amb.rgb * 0.55, U.S.amb.rgb, n.y * 0.5 + 0.5) * ao, air = vec3(0);
    for (int i = 0; i < U.S.n.x; i++) {
        Light L = U.S.L[i]; vec3 v = L.p.xyz - vWorld; float d = length(v), win = clamp(1.0 - pow(d / L.p.w, 4.0), 0.0, 1.0); vec3 l = v / max(d, 1e-3); float nl = dot(n, l), a = win * win / (0.04 + d * d);
        if (vMat == 9) nl = nl * 0.6 + 0.4;
        if (nl > 0.0 && a > 0.002) { float s = vMat == 8 || vMat == 9 ? 1.0 : shadow(vWorld + n * 0.012, l, d); if (s > 0.0) { vec3 h = normalize(l - ray); float sp = gloss * pow(max(dot(n, h), 0.0), 60.0) * 0.6; lit += L.c.rgb * a * s * (c * nl + sp) * mix(1.0, ao, 0.6); } }
        vec3 q = U.cam.xyz - L.p.xyz; float b = dot(ray, q), k = 1.0 / sqrt(max(dot(q, q) - b * b, 0.0) + 0.02); air += L.c.rgb * L.c.w * k * (atan((D + b) * k) - atan(b * k));      // light scattered towards the eye along the whole ray
    }
    lit += glow; lit = mix(lit, vec3(1.0, 0.75, 0.45) * 2.0, clamp(U.misc.y, 0.0, 1.0) * 0.6);
    float f = vMat == 8 || vMat == 9 ? 0.0 : 1.0 - exp(-D * U.S.fog.a); lit = mix(lit, U.S.fog.rgb, f); if (vMat != 8 && vMat != 9) lit += air;
    vec2 sc = gl_FragCoord.xy / U.res * 2.0 - 1.0; lit *= 1.0 - 0.22 * dot(sc, sc);
    lit = 1.0 - exp(-lit * 1.7); lit = pow(lit, vec3(1.0 / 2.2)); o = vec4(lit + (hash(gl_FragCoord.xy + fract(t) * 91.0) - 0.5) * 0.018, 1.0);
}
