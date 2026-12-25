#version 450
#extension GL_GOOGLE_include_directive : require
// Baked once for every size of the window, at half its size: the surface of the glass. rgb = the light it sends to the eye by itself
// (the room as a reflection, and the gray of the phosphor behind it), a = how much of the screen gets through.
#include "crt_common.glsl"
#include "crt_solid.glsl"
layout(location = 0) out vec4 o;

const float GLASS = 1.52;                                                    // how strongly glass bends light
const vec2 WINDOW_AT = vec2(0.47, -0.40), LAMP_AT = vec2(-0.58, -0.44);      // where they are reflected: the same directions as SKY and KEY

float soft(vec2 p, vec2 h, float s) { vec2 a = smoothstep(-h - s, -h + s, p) * smoothstep(h + s, h - s, p); return a.x * a.y; }
float glazingBar(float d, float w) { return 1.0 - 0.55 * (1.0 - smoothstep(0.0, w, abs(d))) * min(1.0, 0.016 / w + 0.3); }

// What is behind you, as the glass sees it. s = how much it is blurred by the roughness of the glass
vec3 room(vec3 r, float s) {
    vec2 q = r.xy / max(r.z, 0.2), a = q - WINDOW_AT, l = q - LAMP_AT;
    float pane = soft(a, vec2(0.15, 0.19), s) * glazingBar(a.x, 0.010 + s * 0.35) * glazingBar(a.y, 0.010 + s * 0.35);
    float shade = exp(-dot(l, l) * 60.0 / (1.0 + s * 6.0)), b = 0.00018 + s * s * 0.045, bulb = exp(-dot(l, l) / b) * 0.0030 / (b + 0.0004);
    vec3 walls = mix(vec3(0.010, 0.0095, 0.0095), vec3(0.032, 0.030, 0.028), 0.5 - 0.5 * r.y);
    return walls * bounced() + m.pane.rgb * pane * 0.38 + (vec3(1.0, 0.72, 0.42) * shade * 0.42 + vec3(1.0, 0.86, 0.64) * bulb) * m.room.x;
}
float openSky(vec2 p, float z) {                                             // how much of the room the bezel leaves open
    float hid = 0.0;
    for (int i = 0; i < 12; i++) {
        float a = float(i) * 2.39996, r = 0.012 + 0.13 * float(i) / 12.0;
        hid += clamp((height(p + vec2(cos(a), sin(a)) * r) - z) / r, 0.0, 1.5);
    }
    return clamp(1.0 - hid / 12.0 * 1.6, 0.1, 1.0);
}
void main() {
    vec3 light = vec3(0);
    float through = 0.0;
    for (int k = 0; k < 4; k++) {
        vec2 p = fromMiddle((gl_FragCoord.xy - 0.5 + (vec2(k & 1, k >> 1) + 0.5) * 0.5) * 2.0), b = tubeAt(p);
        float d = glassEdge(b), inside = max(-d, 0.0);
        if (d > 0.03) { through += 1.0; continue; }

        // fingers, a dry cloth and dust: nothing to see from the front, but reflections get softer there
        float smear = smoothstep(0.25, 0.90, noise(p * vec2(1.7, 2.6) + 3.0) * 0.75 + noise(p * vec2(4.1, 6.3)) * 0.25) * m.wear.z;
        float rough = 0.030 + 0.022 * smear;

        vec3 n = onGlass(p), at = n * m.tube.x - vec3(0, 0, m.tube.x), v = normalize(vec3(0, 0, m.tube.y) - at);
        n = normalize(n + vec3(noise(p * 3.0) - 0.5, noise(p * 3.0 + 40.0) - 0.5, 0) * 0.006);                            // blown glass is never quite even
        vec3 r = reflect(-v, n);
        float c = clamp(dot(n, v), 0.0, 1.0), into = sqrt(1.0 - (1.0 - c * c) / (GLASS * GLASS));
        float fresnel = (0.043 + 0.957 * pow(1.0 - c, 5.0)) * m.look.w;

        // near the edge the glass sees the bezel in itself instead of the room, and the bezel keeps the light of the lamp away
        float deep = max(FACE - at.z, 0.002), sees = inside * r.z / max(length(r.xy), 0.02);
        float bezel = 1.0 - smoothstep(deep * 0.5, deep * 1.1 + 0.004, sees), sh = lampShadow(p, at.z + 0.001), ao = openSky(p, at.z);
        vec3 direct = vec3(m.room.x * sh) + skyLight() * 0.12 * m.sky.w * skyShadow(p, at.z + 0.001);                      // lamp and daylight that get to this place
        vec3 seen = mix(room(r, rough), vec3(0.20, 0.17, 0.13) * (0.25 * (1.0 - sh) * bounced() + direct), bezel * 0.75);
        vec3 back = room(normalize(r + vec3(p * 0.030, 0.0)), rough * 1.6);                                                // the inside of the glass reflects once more, a little shifted

        // The way through the glass: thicker and seen flatter toward the edge. Light from the room goes in and out again, so it is dimmed twice
        float way = (1.0 + 0.28 * dot(b, b)) / into - 1.0;
        float pass = (1.0 - fresnel) * exp(-m.glow.w * way) * mix(0.42, 1.0, smoothstep(0.0, 0.040, inside)) * mix(0.80, 1.0, ao);
        light += seen * fresnel + back * fresnel * 0.30 * pass * pass;
        light += m.glow.z * vec3(0.95, 1.0, 0.97) * (0.25 * bounced() + 0.75 * direct) * ao * pass;                       // unlit phosphor is gray
        light += vec3(0.55) * smear * 0.0011 * direct;
        through += pass;
    }
    o = vec4(light, through) * 0.25;
}
