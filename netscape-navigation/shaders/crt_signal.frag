#version 450
#extension GL_GOOGLE_include_directive : require
// Pass 1, picture size: what comes out of the cable, turned into light by the gun. texA = the desktop.
// Everything in here is a fault of the cable and the electronics, so it happens to whole lines, before there is any light.
#include "crt_common.glsl"
layout(location = 0) out vec4 o;

vec3 at(float x, float y) { return texture(texA, vec2(x, y) / RES).rgb; }

void main() {
    vec2 f = gl_FragCoord.xy; float row = floor(f.y);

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

    o = vec4(pow(clamp(v, 0.0, 1.06), vec3(m.beam.w)), 1);
}
