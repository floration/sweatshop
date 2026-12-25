#version 450
#extension GL_GOOGLE_include_directive : require
// The screen: the phosphor on the inside of the tube. texA = the phosphor's light, texB = halation, texC = the four lamps.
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
    if (n < 1.5) {                                                      // a line for every row of the desktop
        for (int i = -1; i <= 1; i++) {
            vec3 at = l + float(i), t = at / RES.y, v = guns(vec2(r.x, t.r), vec2(g.x, t.g), vec2(b.x, t.b));
            c += v * spot(y - at, w, v);
        }
    } else {                                                            // fewer lines than rows: keep the rows readable
        vec3 v = guns(r, g, b);
        for (int i = -1; i <= 1; i++) c += v * spot(y - l - float(i), w, v);
    }
    return c;
}

// The mask is fixed to the glass and to the dots of the desktop: group q.x, q.y covers m.mask.y of them each way, begins with red where
// they begin, and has one scan line through its middle. So the lines, the mask and the desktop can never drift against each other.
// What can drift is the monitor this is seen on, so the pattern is made of waves and those too fine for the monitor are left out.
// w = groups for each window dot, across and down. The average is 1.
float seen(float f) { return 1.0 - smoothstep(0.36, 0.5, f); }          // f = waves for each window dot. Half a wave is the finest there is
float turns(float x) { return clamp(1.27 * sin(PI * x), -1.0, 1.0); }   // 1 in the even groups, -1 in the odd ones, with soft borders
vec3 mask(vec2 q, vec2 w) {
    vec3 at = 2.0 * PI * (q.x - vec3(0.5, 1.5, 2.5) / 3.0);             // three stripes in a group, each a third of it wide
    float side = m.mask.x < 0.5 ? turns(q.y) : 1.0;                     // dots: every other row is moved by half a group
    vec3 c = 1.0 + 1.654 * seen(w.x) * side * cos(at) + 0.827 * seen(2.0 * w.x) * cos(2.0 * at);
    if (m.mask.x > 1.5) c *= 1.0 - 0.5 * seen(w.y) * turns(q.x) * cos(2.0 * PI * q.y);   // slots: bridges, next to each other at different heights
    return max(c, 0.0);
}
void main() {
    vec2 p = fromMiddle(gl_FragCoord.xy), b = tubeAt(p), uv = b * 0.5 + 0.5; float d = glassEdge(b);
    vec2 group = uv * RES / m.mask.y, gx = dFdx(group), gy = dFdy(group);
    if (d > 0.02) { o = vec4(0, 0, 0, 1); return; }
    vec2 e = (1.0 - abs(b)) * m.pic.xy * 0.5; float in_ = clamp(min(e.x, e.y) + 0.5, 0.0, 1.0);   // the edge of the picture, one window dot soft
    // The red and the blue gun are adjusted for the middle and drift apart toward the corners. On top of that the thick glass bends
    // blue more than red, which pulls the colors apart along the line to the middle.
    float far = dot(b, b); vec2 lens = (uv - 0.5) * m.arc.w * far, miss = vec2(0.18 + 0.41 * far) / RES;
    vec3 c = beam(clamp(uv + m.conv.xy * miss + lens, 0.0, 1.0), clamp(uv, 0.0, 1.0), clamp(uv + m.conv.zw * miss - lens, 0.0, 1.0)) * in_;

    // Bright phosphor fills its hole in the mask and spills over, so the mask is deepest in the middle grays
    vec3 k = mask(group, vec2(length(vec2(gx.x, gy.x)), length(vec2(gx.y, gy.y)))), depth = m.mask.z * (1.0 - 0.52 * clamp(c, 0.0, 1.0));
    c *= mix(vec3(1.0), k, depth);
    if (m.mask.w > 0.5) {                                               // the two wires that hold the grille
        float w = 2.0 / m.pic.y, y = min(abs(b.y + 0.34), abs(b.y - 0.34));
        c *= 1.0 - m.look.y * smoothstep(w * 1.3, w * 0.4, y);
    }

    // light that runs around in the glass before it gets out
    c = c * (1.0 - m.glow.x) + texture(texB, clamp(uv, 0.0, 1.0)).rgb * m.glow.x * (0.45 + 0.55 * in_);

    // The power supply: it flickers, the mains wander through the picture as a faint bar, and a white screen pulls it down a little.
    // Toward the corners the beam lands at an angle and is weaker
    float load = m.lamp.z > 0.5 ? texture(texC, vec2(0.5)).a : 0.4;
    float supply = m.power.x * (1.0 + m.power.y * sin((uv.y - m.power.z) * 6.28318)) * (1.0 + m.look.z * (0.5 - load));
    c *= supply * (1.0 - m.look.x * far);
    o =vec4(c * m.beam.z * m.power.w, 1);
}
