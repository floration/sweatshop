#version 450
#extension GL_GOOGLE_include_directive : enable
// Station materials. Lighting is the sun (GGX specular, PCF shadow map) plus image based light from the UniverseBox
// backdrop: diffuse from a blurry mip in the normal direction (so the planet below lights undersides blue) and a
// reflection whose blur follows roughness. Detail is procedural, in metric object space so it never stretches:
// hull plating, solar cells, gold foil, windows, radiators, hazard stripes, conveyor chevrons, open trusses...
#include "common.glsl"
layout(location = 0) in vec3 vW;
layout(location = 1) in vec3 vN;
layout(location = 2) in vec4 vC;
layout(location = 3) in vec4 vP;
layout(location = 4) in vec3 vS;
layout(location = 5) in vec3 vLN;
layout(location = 0) out vec4 outC;

const float PI = 3.14159265;

// face coordinates in metres: pick the two object axes across the dominant local normal
vec2 faceUV(out int ax) {
    vec3 a = abs(vLN);
    if (a.x > a.y && a.x > a.z) { ax = 0; return vS.zy; }
    if (a.y > a.z) { ax = 1; return vS.xz; }
    ax = 2; return vS.xy;
}
float lineAA(float d, float w) { float fw = fwidth(d) + 1e-4; return 1.0 - smoothstep(w - fw, w + fw, d); }

float shadowAt(vec3 w, vec3 n) {
    vec4 lc = g.lvp * vec4(w + n * 0.04 + g.sun.xyz * 0.02, 1.0);
    vec3 s = lc.xyz / lc.w;
    vec2 uv = s.xy * 0.5 + 0.5;
    if (uv.x < 0.0 || uv.x > 1.0 || uv.y < 0.0 || uv.y > 1.0 || s.z > 1.0) return 1.0;
    float t = g.misc.y, sum = 0.0;
    for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) sum += texture(shadowMap, vec3(uv + vec2(x, y) * t * 1.2, s.z - 0.0015));
    return sum / 9.0;
}

void main() {
    int pat = int(vP.y + 0.5);
    int mode = int(pc.mode.x + 0.5);
    int ax; vec2 uv = faceUV(ax);

    if (pat == 10) {   // open truss: square frame plus one diagonal per bay, the rest is empty space
        vec2 q = uv / 0.5; vec2 cell = fract(q); float e = 0.13;
        bool frame = cell.x < e || cell.x > 1.0 - e || cell.y < e || cell.y > 1.0 - e;
        bool diag = abs(cell.x - (mod(floor(q.x) + floor(q.y), 2.0) < 1.0 ? cell.y : 1.0 - cell.y)) < e * 0.75;
        if (!frame && !diag) discard;
    }
    if (mode == 1) { outC = vec4(0); return; }   // shadow pass: depth only (with cut-outs)

    if (mode == 3) {   // additive glow sprite
        float r2 = dot(vS.xz, vS.xz);
        float a = exp(-r2 * 7.0) * 0.8 + exp(-r2 * 40.0) * 1.2;
        a *= smoothstep(1.0, 0.7, sqrt(r2));
        outC = vec4(vC.rgb * a * vP.z, 0.0);
        return;
    }
    if (mode == 2) {   // hologram ghost
        vec3 n = normalize(vN); vec3 v = normalize(g.cam.xyz - vW);
        float fr = pow(1.0 - abs(dot(n, v)), 2.0);
        float scan = 0.75 + 0.25 * sin(vW.y * 40.0 - g.misc2.z * 6.0);
        if (pat == 8) {   // build grid lines on the station plane
            vec2 p = vW.xz; vec2 f = abs(fract(p) - 0.5); float d = 0.5 - max(f.x, f.y);
            float l = lineAA(d, 0.018);
            float fade = clamp(1.0 - length(p - vC.xy) / vC.z, 0.0, 1.0);
            outC = vec4(vec3(0.35, 0.75, 1.0), l * fade * fade * g.misc2.y);
            return;
        }
        float a = clamp((0.18 + fr * 0.7) * scan * vC.a, 0.0, 1.0);
        outC = vec4(vC.rgb * (0.7 + fr), a);
        return;
    }

    vec3 base = vC.rgb; float metal = vC.a, rough = vP.x, emis = vP.z;
    vec3 emit = vec3(0.0);
    vec3 n = normalize(vN);
    vec3 v = normalize(g.cam.xyz - vW);
    float ao = 1.0;
    float t = g.cam.w;

    if (pat == 1) {   // hull plating
        vec2 q = uv / vec2(0.5, 0.5);
        vec2 cid = floor(q); vec2 f = fract(q);
        float seam = 1.0 - lineAA(min(min(f.x, 1.0 - f.x), min(f.y, 1.0 - f.y)), 0.025);
        float tone = hash12(cid + vP.w * 13.0);
        base *= mix(0.9, 1.07, tone);
        rough = clamp(rough + (tone - 0.5) * 0.18, 0.05, 1.0);
        vec2 rc = abs(f - 0.5); float riv = lineAA(length(rc - vec2(0.41)), 0.018);
        base *= mix(0.55, 1.0, seam) * (1.0 - riv * 0.25);
        ao *= mix(0.6, 1.0, seam);
    } else if (pat == 2) {   // solar cells
        vec2 q = uv / vec2(0.16, 0.16); vec2 f = fract(q);
        float grid = 1.0 - lineAA(min(min(f.x, 1.0 - f.x), min(f.y, 1.0 - f.y)), 0.05);
        float fine = lineAA(abs(fract(q.y * 4.0) - 0.5), 0.04) * 0.25;
        vec3 cell = vec3(0.025, 0.045, 0.13) * (0.85 + 0.3 * hash12(floor(q)));
        base = mix(vec3(0.62, 0.64, 0.68), cell, grid) + fine * 0.05;
        metal = mix(0.9, 0.15, grid); rough = mix(0.35, 0.12, grid);
    } else if (pat == 3) {   // multi-layer insulation foil
        vec3 p = vS * 6.0;
        float nz = vnoise3(p) * 0.6 + vnoise3(p * 2.7) * 0.3 + vnoise3(p * 7.0) * 0.1;
        vec3 dn = vec3(vnoise3(p + 11.0), vnoise3(p + 23.0), vnoise3(p + 37.0)) - 0.5;
        n = normalize(n + dn * 0.4);
        rough = 0.32 + nz * 0.3;
        base *= 0.85 + nz * 0.3;
    } else if (pat == 4) {   // panel with lit windows
        vec2 q = uv; float row = abs(q.y - vP.w);
        float cx = fract(q.x / 0.32);
        float win = lineAA(row, 0.07) * lineAA(abs(cx - 0.5), 0.3);
        float lit = step(0.25, hash12(floor(vec2(q.x / 0.32, 3.0)) + floor(vW.xz)));
        vec3 wc = mix(vec3(1.0, 0.78, 0.5), vec3(0.6, 0.85, 1.0), hash12(floor(vec2(q.x / 0.32, 7.0))));
        emit += wc * win * lit * emis * 2.2;
        base = mix(base, vec3(0.03), win);
        rough = mix(rough, 0.05, win);
        vec2 f = fract(uv / 0.5); float seam = 1.0 - lineAA(min(min(f.x, 1.0 - f.x), min(f.y, 1.0 - f.y)), 0.02);
        base *= mix(0.6, 1.0, seam);
    } else if (pat == 5) {   // radiator
        float ch = abs(fract(uv.x / 0.12) - 0.5);
        float l = lineAA(ch, 0.08);
        base = mix(base, base * 0.7, l);
        n = normalize(n + (ax == 1 ? vec3(1, 0, 0) : vec3(0, 0, 1)) * (fract(uv.x / 0.12) - 0.5) * 0.4);
        emit += vec3(1.0, 0.35, 0.12) * emis * (0.5 + 0.5 * sin(uv.y * 3.0 + t)) * 0.3;
    } else if (pat == 6) {   // hazard stripes
        float s = step(0.5, fract((uv.x + uv.y) / 0.25));
        base = mix(vec3(0.9, 0.62, 0.05), vec3(0.04), s); rough = 0.5; metal = 0.0;
    } else if (pat == 7) {   // conveyor track: chevrons flowing along +X
        float along = vS.x, across = abs(vS.z);
        float c = fract(along * 2.0 - across * 1.2 - t * vP.w);
        float chev = lineAA(abs(c - 0.5), 0.12) * step(across, 0.28);
        base = mix(base, vec3(0.05, 0.06, 0.07), 0.3);
        emit += vec3(0.25, 0.8, 1.0) * chev * emis * 1.6;
    } else if (pat == 11) {   // console screen
        float sl = 0.6 + 0.4 * sin(uv.y * 90.0);
        float blink = step(0.5, hash12(floor(uv * vec2(10.0, 14.0)) + floor(t * 2.0)));
        emit += vC.rgb * emis * sl * (0.4 + 0.6 * blink);
        base = vec3(0.02);
    } else if (pat == 12) {   // grow lights and plants
        vec2 q = uv / 0.18; float leaf = vnoise3(vec3(q * 2.0, vP.w)) ;
        float plant = smoothstep(0.45, 0.6, leaf);
        base = mix(vec3(0.05, 0.05, 0.06), vec3(0.08, 0.5, 0.12), plant);
        emit += mix(vec3(0.85, 0.2, 0.9), vec3(0.2, 1.0, 0.3), plant) * emis * (0.4 + 0.6 * plant);
    } else if (pat == 13) {   // a planet in the system map
        vec3 d = normalize(vLN);
        float nz = vnoise3(d * 3.0 + vP.w) * 0.55 + vnoise3(d * 7.0 + vP.w) * 0.3 + vnoise3(d * 17.0) * 0.15;
        float bands = sin(d.y * 14.0 + nz * 5.0 + vP.w);
        base = mix(base * 0.6, base * 1.25, nz) * (emis > 0.5 ? (0.85 + 0.15 * bands) : 1.0);
        // system map: lit by the star at the origin, not by the station's sun
        vec3 Ls = normalize(-vW);
        float rim = pow(1.0 - max(dot(n, v), 0.0), 3.0);
        outC = vec4(base * (max(dot(n, Ls), 0.0) * 2.2 + 0.025) + vC.rgb * rim * 0.6 * max(dot(n, Ls) + 0.3, 0.0), 1.0);
        return;
    } else if (pat == 14) {   // a star
        vec3 d = normalize(vLN);
        float nz = vnoise3(d * 6.0 + t * 0.3) * 0.6 + vnoise3(d * 18.0 - t * 0.5) * 0.4;
        emit += base * (2.0 + nz * 2.0); base = vec3(0.0);
    } else if (pat == 15) {   // asteroid
        float nz = vnoise3(vS * 3.0 + vP.w) * 0.6 + vnoise3(vS * 9.0) * 0.4;
        base *= 0.7 + nz * 0.5; rough = 0.9;
        float glint = step(0.93, vnoise3(vS * 14.0 + vP.w));
        base = mix(base, vec3(0.7, 0.65, 0.5), glint * 0.5); metal = glint * 0.7;
    } else if (pat == 16) {   // plain emissive (lights, engine bells, beacons)
        emit += base * emis; base *= 0.2;
    }
    if (pat != 11 && pat != 16 && pat != 4 && pat != 7 && pat != 12) emit += base * emis;

    // ---- lighting ----
    float ndv = max(dot(n, v), 1e-3);
    vec3 L = g.sun.xyz;
    float ndl = max(dot(n, L), 0.0);
    float sh = ndl > 0.0 ? shadowAt(vW, normalize(vN)) : 0.0;
    vec3 F0 = mix(vec3(0.04), base, metal);
    vec3 H = normalize(L + v);
    float ndh = max(dot(n, H), 0.0), vdh = max(dot(v, H), 0.0);
    float a = max(rough * rough, 0.002), a2 = a * a;
    float dd = ndh * ndh * (a2 - 1.0) + 1.0;
    float D = a2 / (PI * dd * dd);
    float k = (rough + 1.0) * (rough + 1.0) / 8.0;
    float G = (ndv / (ndv * (1.0 - k) + k)) * (ndl / (ndl * (1.0 - k) + k));
    vec3 F = F0 + (1.0 - F0) * pow(1.0 - vdh, 5.0);
    vec3 spec = D * G * F / max(4.0 * ndv * ndl, 1e-3);
    vec3 diff = (1.0 - F) * (1.0 - metal) * base / PI;
    vec3 sunL = g.sunCol.rgb * g.sun.w;
    vec3 direct = (diff + spec) * ndl * sunL * sh;

    float maxLod = g.misc2.w;
    vec3 irr = skyAt(n, maxLod - 1.5) * 0.7 + skyAt(n, maxLod) * 0.3;
    vec3 Fr = F0 + (max(vec3(1.0 - rough), F0) - F0) * pow(1.0 - ndv, 5.0);
    vec3 R = reflect(-v, n);
    vec3 env = skyAt(R, clamp(rough * maxLod * 0.9, 0.0, maxLod));
    vec3 fill = vec3(0.012, 0.014, 0.02);   // station floodlights so the night side is never pitch black
    vec3 ambient = (irr * g.misc.z + fill) * base * (1.0 - metal) * ao + env * Fr * g.misc.w * ao * mix(1.0, 0.6, rough);
    vec3 c = direct + ambient + emit;
    outC = vec4(c, 1.0);
}
