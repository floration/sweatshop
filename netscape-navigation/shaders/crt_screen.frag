#version 450
#extension GL_GOOGLE_include_directive : require
// The screen: the phosphor on the inside of the tube. texA = the phosphor's light, texB = glow near by, texC = glow of the whole tube.
// Three things happen in the order of the real one: the beam writes lines, the mask cuts them into red, green and blue, and the
// light spreads in the thick glass. All of them keep the average, so a gray field is as bright as without them.
#include "crt_common.glsl"
layout(location = 0) out vec4 o;

vec3 light(vec2 uv) {   // sharp dots with soft seams
    vec2 p = uv * RES, k = max(m.pic.xy / RES, vec2(1.0)), f = fract(p) - 0.5, r = 0.5 - 0.5 / k;
    return texture(texA, (floor(p) + 0.5 + (f - clamp(f, -r, r)) * k) / RES).rgb;
}
vec3 erf3(vec3 x) { return sign(x) * sqrt(1.0 - exp(-x * x * 1.2732)); }

// How much of a beam of this brightness lands on a window dot that is d scan lines away and w scan lines high. More current makes
// a fatter spot: dark lines are thin with black between them, white ones melt together.
vec3 spot(vec3 d, float w, vec3 v) {
    vec3 s = 0.7071 / mix(vec3(m.beam.x), vec3(m.beam.y), sqrt(clamp(v, 0.0, 1.0)));
    return (erf3((d + w * 0.5) * s) - erf3((d - w * 0.5) * s)) * 0.5 / w;
}
// Three guns, and none of them hits quite the same place: r, g, b are the places on the picture that each one paints here
vec3 guns(vec2 r, vec2 g, vec2 b) { return vec3(light(r).r, light(g).g, light(b).b); }
vec3 beam(vec2 r, vec2 g, vec2 b) {
    float n = m.pic.z, w = max(RES.y / (m.pic.y * n), 0.02); vec3 y = vec3(r.y, g.y, b.y) * RES.y / n, l = floor(y) + 0.5, c = vec3(0);
    if (n < 1.5) for (int i = -1; i <= 1; i++) { vec3 at = l + float(i), t = at / RES.y, v = guns(vec2(r.x, t.r), vec2(g.x, t.g), vec2(b.x, t.b)); c += v * spot(y - at, w, v); }   // a line for every row of the desktop
    else { vec3 v = guns(r, g, b); for (int i = -1; i <= 1; i++) c += v * spot(y - l - float(i), w, v); }                                                                                // fewer lines than rows: keep the rows readable
    return c;
}

// How much of a stripe of width w around the middle c falls on the dot from x to x + 1, with a period of p
float stripe(float x, float c, float w, float p) {
    float d = mod(x + 0.5 - c + p * 0.5, p) - p * 0.5;
    return clamp(min(d + 0.5, w * 0.5) - max(d - 0.5, -w * 0.5), 0.0, 1.0);
}
vec3 mask(vec2 f) {                                                     // f = a whole number of window dots. The average is 1
    float p = m.mask.y, w = p / 3.0; vec3 c = vec3(0); f -= floor(m.win.zw);
    if (m.mask.x < 0.5) {                                               // three dots: every other row is moved by half a group
        float h = max(2.0, floor(p * 0.62 + 0.5)), row = floor(f.y / h), at = fract(f.y / h), sh = mod(row, 2.0) * floor(p * 0.5 + 0.5);
        for (int i = 0; i < 3; i++) c[i] = stripe(f.x + sh, (float(i) + 0.5) * w, w, p) * 3.0;
        float v = (at + 0.5 / h - 0.5) * 2.0; c *= h > 2.5 ? 1.22 * (1.0 - 0.55 * v * v) : 1.0;
    } else {
        for (int i = 0; i < 3; i++) c[i] = stripe(f.x, (float(i) + 0.5) * w, w, p) * 3.0;
        if (m.mask.x > 1.5) {                                           // slots: the stripes have bridges, next to each other at different heights
            float h = p * 2.0, s = mod(floor(f.x / p), 2.0) * p, at = mod(f.y + s, h); c *= at < 1.0 ? 0.35 : 1.0 + 0.65 / (h - 1.0);
        }
    }
    return c;
}
void main() {
    vec2 p = fromMiddle(gl_FragCoord.xy), b = tubeAt(p), uv = b * 0.5 + 0.5; float d = glassEdge(b);
    if (d > 0.02) { o = vec4(0, 0, 0, 1); return; }
    vec2 e = (1.0 - abs(b)) * m.pic.xy * 0.5; float in_ = clamp(min(e.x, e.y) + 0.5, 0.0, 1.0);   // the edge of the picture, one window dot soft
    // The red and the blue gun are adjusted for the middle and drift apart toward the corners. On top of that the thick glass bends
    // blue more than red, which pulls the colors apart along the line to the middle.
    float far = dot(b, b); vec2 lens = (uv - 0.5) * m.arc.w * far, miss = vec2(0.18 + 0.41 * far) / RES;
    vec3 c = beam(clamp(uv + m.conv.xy * miss + lens, 0.0, 1.0), clamp(uv, 0.0, 1.0), clamp(uv + m.conv.zw * miss - lens, 0.0, 1.0)) * in_;

    // Bright phosphor fills its hole in the mask and spills over, so the mask is deepest in the middle grays
    vec3 k = mask(floor(gl_FragCoord.xy)), depth = m.mask.z * (1.0 - 0.52 * clamp(c, 0.0, 1.0));
    c *= mix(vec3(1.0), k, depth);
    if (m.mask.w > 0.5) { float w = 2.0 / m.pic.y, y = min(abs(b.y + 0.34), abs(b.y - 0.34)); c *= 1.0 - 0.13 * smoothstep(w * 1.3, w * 0.4, y); }   // the two wires that hold the grille

    // light that runs around in the glass before it gets out
    vec2 q = clamp(uv, 0.0, 1.0); c = c * (1.0 - m.glow.x - m.glow.y) + texture(texB, q).rgb * m.glow.x * (0.35 + 0.65 * in_) + texture(texC, q).rgb * m.glow.y;

    // The power supply: it flickers, the mains wander through the picture as a faint bar, and a white screen pulls it down a little
    vec3 g = texture(texC, vec2(0.5)).rgb + texture(texC, vec2(0.2, 0.25)).rgb + texture(texC, vec2(0.8, 0.25)).rgb + texture(texC, vec2(0.2, 0.75)).rgb + texture(texC, vec2(0.8, 0.75)).rgb;
    c *= m.power.x * (1.0 + m.power.y * sin((uv.y - m.power.z) * 6.28318)) * (1.02 - 0.04 * dot(g, vec3(0.0425, 0.143, 0.0145)));
    o = vec4(c * m.beam.z * m.power.w + m.glow.z * vec3(0.95, 1.0, 0.97), 1);                    // and the phosphor itself is gray, not black
}
