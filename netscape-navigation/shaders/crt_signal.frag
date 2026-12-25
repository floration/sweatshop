#version 450
#extension GL_GOOGLE_include_directive : require
// Pass 1, picture size: what comes out of the cable, turned into light by the gun. texA = the desktop.
// Everything in here is a fault of the cable and the electronics, so it happens to whole lines, before there is any light.
#include "crt_common.glsl"
layout(location = 0) out vec4 o;

vec3 at(float x, float y) { return texture(texA, vec2(x, y) / RES).rgb; }

vec2 erf2(vec2 x) { return sign(x) * sqrt(1.0 - exp(-x * x * 1.2732)); }

// Switched off (src/crt_power.h): the coils lose their current, so the same beam paints a smaller and smaller picture. What lands on a
// place is the picture under the round spot, and it gets brighter by as much as the picture gets smaller, until the phosphor is full.
vec3 falling(vec2 f) {
    const float FULL = 6.0;                                                 // the most light a phosphor gives, in whites
    vec2 shape = vec2(ASP, 1.0), p = (f / RES - 0.5) * shape, half_ = 0.5 * shape * m.scan.xy;
    float s = m.scan.z * 1.4142;
    vec2 hit = 0.5 * (erf2((p + half_) / s) - erf2((p - half_) / s)) / m.scan.xy;
    if (hit.x * hit.y < 1e-7) return vec3(0);
    vec2 under = min(max(s / (2.0 * half_), 0.5 / (RES * m.scan.xy)), 0.5), mid = clamp(0.5 + p / (2.0 * half_), under, 1.0 - under);
    vec3 c = vec3(0);
    for (int i = 0; i < 32; i++) {
        vec2 q = fract(0.5 + float(i) * vec2(0.754878, 0.569840)) * 2.0 - 1.0;
        c += pow(textureLod(texA, mid + q * under, 0.0).rgb, vec3(m.beam.w));
    }
    c *= hit.x * hit.y * m.guns.rgb / 32.0;
    return mix(c, 1.0 + (FULL - 1.0) * (1.0 - exp(-(c - 1.0) / (FULL - 1.0))), greaterThan(c, vec3(1.0)));
}

void main() {
    vec2 f = gl_FragCoord.xy; float row = floor(f.y);
    if (m.scan.w > 0.5) { o = vec4(m.scan.w > 1.5 ? vec3(0) : falling(f), 1); return; }
    f = (f - 0.5 * RES) / m.scan.xy + 0.5 * RES;

    // The deflection starts every line a little too early or too late. After the jump back to the top it needs a few lines to settle.
    float late = (hash(vec2(row, 13.0 + m.seed.x * 977.0)) - 0.5) * 2.0 * m.sync.x
               + (sin(row * 0.0123 + m.sync.w) + 0.6 * sin(row * 0.0317 - m.sync.w * 2.0)) * 0.62 * m.sync.y
               + exp(-row / 7.0) * m.sync.z;
    float x = f.x - late;
    vec3 v = at(x, f.y);

    // the amplifier swings over a little after every edge
    v += (v - at(x - 1.6, f.y)) * m.sig.w;

    // part of the signal runs up and down the cable once more, or twice
    v = v * (1.0 - 1.35 * m.sig.y) + at(x - m.sig.z, f.y) * m.sig.y + at(x - m.sig.z * 2.1, f.y) * m.sig.y * 0.35;

    // noise: fine in brightness, broad in color, and stretched along the line because the beam moves while it changes
    vec2 s = m.seed.yz * 811.0; float q = f.x / 1.7, i = floor(q), t = fract(q);
    float n = mix(hash(vec2(i, row) + s), hash(vec2(i + 1.0, row) + s), t) + hash(f + s.yx) - 1.0;
    q = f.x / 9.0; i = floor(q); t = fract(q); vec3 c;
    for (int k = 0; k < 3; k++) { vec2 z = s + float(k) * 37.0; c[k] = mix(hash(vec2(i, row) + z), hash(vec2(i + 1.0, row) + z), t) - 0.5; }
    v += (n + (c - dot(c, vec3(0.3333))) * 0.8) * m.sig.x;

    o = vec4(pow(clamp(v, 0.0, 1.06), vec3(m.beam.w)) * m.guns.rgb, 1);
}
