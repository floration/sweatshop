#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
// a layer of clouds that the tallest towers stick out of. Half the size of the picture. rgb: what it adds, a: what it lets through
layout(location = 0) in vec2 vUv;
layout(location = 0) out vec4 oC;
float dens(vec3 p, bool fine) {
    float h = (p.y - FR.cloud.x) / FR.cloud.y;
    if (h <= 0 || h >= 1) return 0;
    vec2 w = p.xz + FR.windv.xy;
    float big = textureLod(tNoise, vec3(w / 9000.0, .13), 0).r, a = textureLod(tNoise, vec3(w / 2600.0, h * .22 + .4), 0).r;
    float k = a * .75 + big * .55 - (1.02 - FR.cloud.z * .55) - .30 * h * h - .25 * max(.15 - h, 0.0) / .15;
    if (k <= -.12) return 0;
    if (fine) k -= (1 - textureLod(tNoise, vec3(w, p.y * 1.6) / 520.0, 0).r) * .26 + (1 - textureLod(tNoise, vec3(w, p.y) / 150.0, 0).r) * .10;
    return clamp(k * 5.0, 0.0, 1.0);
}
void main() {
    vec2 q = vUv * 2 - 1;
    vec3 v = FR.F.xyz + FR.R.xyz * q.x * FR.R.w - FR.U.xyz * q.y * FR.U.w;
    float vl = length(v), z = texelFetch(tDepth, ivec2(gl_FragCoord.xy) * 2, 0).r, most = z > 0 ? .1 / z * vl : 1e9;
    vec3 d = v / vl;
    oC = vec4(0, 0, 0, 1);
    if (FR.cloud.z <= 0) return;
    float y0 = FR.cloud.x, y1 = y0 + FR.cloud.y, cy = FR.cam.y, a, b;
    if (cy > y0 && cy < y1) { a = 0; b = abs(d.y) < 1e-3 ? 6000.0 : (d.y > 0 ? y1 - cy : y0 - cy) / d.y; }
    else { if (d.y == 0) return; a = (y0 - cy) / d.y; b = (y1 - cy) / d.y; if (a > b) { float s = a; a = b; b = s; } if (b < 0) return; }
    a = max(a, 0.0); b = min(min(b, most), min(a + 9000.0, 34000.0));
    if (a >= b) return;
    int N = int(clamp((b - a) / 45.0, 12.0, 40.0));
    float dt = (b - a) / N, t = a + dt * ign(gl_FragCoord.xy), T = 1, mu = dot(d, FR.sun.xyz), at = 0;
    vec3 sum = vec3(0);
    float phase = mix(.55, 1.0, pow(max(mu, 0.0), 2.0)) + 1.6 * pow(max(mu, 0.0), 14.0);
    for (int i = 0; i < N && T > .02; i++, t += dt) {
        vec3 p = FR.cam.xyz + d * t;
        float k = dens(p, true);
        if (k <= 0) continue;
        float s = dens(p + FR.sun.xyz * 40.0, false) * 40.0 + dens(p + FR.sun.xyz * 110.0, false) * 90.0 + dens(p + FR.sun.xyz * 260.0, false) * 150.0, h = (p.y - y0) / FR.cloud.y;
        vec3 l = FR.sunC.rgb * (exp(-s * .020) * .8 + exp(-s * .004) * .25) * phase * .55 + FR.amb.rgb * (.45 + .55 * h);
        l += NIGHT * vec3(.055, .034, .020) * (1 - h) * (FR.hall.w > 0.0 || abs(p.x - CITY.x * .5) < 3400.0 && abs(p.z - CITY.y * .5) < 4200.0 ? 1.0 : .25); // lit from below by the city
        float e = exp(-k * dt * .022);
        sum += T * (1 - e) * l;
        at += T * (1 - e) * t;
        T *= e;
    }
    if (T < .999) { at /= 1 - T; vec3 hz = haze0(vec3(0), d * at), hz1 = haze0(vec3(1), d * at) - hz; sum = sum * hz1 + hz * (1 - T); }
    oC = vec4(sum, T);
}
