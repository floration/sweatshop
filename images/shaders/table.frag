#version 460
#extension GL_GOOGLE_include_directive : require
#define FRAG
#include "common.glsl"
layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 o;
// The table: white fur, a black cat asleep, a glass ball and three cards. One dark, cold photograph.
// tab: focus x, y, zoom, how far the eye is open.  paw: tip x, y, 1 = visible.  card: x, y, angle, half height.  cardX: lift

vec2 rot(vec2 p, float a) { float c = cos(a), s = sin(a); return vec2(c * p.x + s * p.y, -s * p.x + c * p.y); }
float n2(vec2 p, float s) { return vnoise(vec3(p, s)); }
float ell(vec2 p, vec2 r) { float k0 = length(p / r), k1 = length(p / (r * r)); return k0 * (k0 - 1.0) / max(k1, 1e-4); }
float cap(vec2 p, vec2 a, vec2 b, float ra, float rb) { vec2 q = p - a, d = b - a; float h = clamp(dot(q, d) / dot(d, d), 0.0, 1.0); return length(q - d * h) - mix(ra, rb, h); }
float smin(float a, float b, float k) { float h = max(k - abs(a - b), 0.0) / k; return min(a, b) - h * h * k * 0.25; }

// hair: grain smeared along a field of directions, once fine for the strands (x) and once coarse for the locks (y)
vec2 comb(vec2 p, float base, float wild) { float a = base + wild * (3.4 * (n2(p * 2.3, 5.0) - 0.5) + 2.4 * (n2(p * 8.5, 6.0) - 0.5) + 1.9 * (n2(p * 24.0, 7.0) - 0.5)); return vec2(cos(a), sin(a)); }
vec2 hair(vec2 p, float base, float wild, float len, float fine) {
    vec2 a = p, b = p, v = vec2(n2(p * fine, 1.0), n2(p * fine * 0.23, 2.0)); float w = 1.0;
    for (int i = 1; i <= 9; i++) {
        float k = 1.0 - float(i) / 10.0; a += comb(a, base, wild) * len; b -= comb(b, base, wild) * len;
        v += k * vec2(n2(a * fine, 1.0) + n2(b * fine, 1.0), n2(a * fine * 0.23, 2.0) + n2(b * fine * 0.23, 2.0)); w += 2.0 * k;
    }
    return clamp((v / w - 0.5) * vec2(3.6, 2.9) + 0.5, 0.0, 1.0);
}
float fur(vec2 p, vec2 h) { return (0.24 + 0.44 * h.y + 0.46 * (h.x - 0.35) * (0.45 + h.y)) * (0.62 + 0.66 * n2(p * 3.2, 8.0)); }
float catShape(vec2 p, float breath) {
    float d = ell(p - vec2(-0.83, -0.35), vec2(0.50, 0.31) * (1.0 + 0.014 * breath));
    d = smin(d, ell(p - vec2(-0.70, -0.08), vec2(0.21, 0.20)), 0.12);
    d = smin(d, ell(rot(p - vec2(-0.605, 0.125), -0.35), vec2(0.160, 0.142)), 0.05);
    d = smin(d, ell(rot(p - vec2(-0.475, 0.070), -0.45), vec2(0.080, 0.058)), 0.05);
    d = smin(d, cap(p, vec2(-0.62, -0.24), vec2(-0.27, -0.165), 0.085, 0.046), 0.06);
    d = smin(d, ell(rot(p - vec2(-0.235, -0.158), 0.2), vec2(0.056, 0.043)), 0.02);
    return d;
}
float tri(vec2 p, vec2 a, vec2 b, vec2 c) { vec2 e0 = b - a, e1 = c - b, e2 = a - c, v0 = p - a, v1 = p - b, v2 = p - c; vec2 q0 = v0 - e0 * clamp(dot(v0, e0) / dot(e0, e0), 0.0, 1.0), q1 = v1 - e1 * clamp(dot(v1, e1) / dot(e1, e1), 0.0, 1.0), q2 = v2 - e2 * clamp(dot(v2, e2) / dot(e2, e2), 0.0, 1.0); float s = sign(e0.x * e2.y - e0.y * e2.x); vec2 d = min(min(vec2(dot(q0, q0), s * (v0.x * e0.y - v0.y * e0.x)), vec2(dot(q1, q1), s * (v1.x * e1.y - v1.y * e1.x))), vec2(dot(q2, q2), s * (v2.x * e2.y - v2.y * e2.x))); return -sqrt(d.x) * sign(d.y); }
// short hair along an edge
float fringe(vec2 p, float a, float amount) { vec2 q = rot(p, a); return ((n2(q * vec2(40.0, 420.0), 3.0) - 0.5) + (n2(q * vec2(25.0, 90.0), 4.0) - 0.5)) * amount * 0.6; }

void main() {
    vec2 p = uv / g.tab.z + g.tab.xy; float aa = 1.0 / (g.misc.w * g.tab.z), breath = g.cardX[3].y;
    float edge = fringe(p, 0.6, 0.022), cat = catShape(p, breath) + edge;
    float tw = 0.03 * g.cardX[3].x * sin(g.misc.x * 38.0);                                   // the ears twitch before it wakes
    float ear1 = tri(p, vec2(-0.745, 0.205), vec2(-0.605, 0.240), vec2(-0.690 + tw, 0.352)) - 0.022, ear2 = tri(p, vec2(-0.600, 0.235), vec2(-0.500, 0.190), vec2(-0.530 - tw, 0.325)) - 0.018; float ears = min(ear1, ear2) + edge * 0.5;
    float all = min(cat, ears);
    vec2 bc = vec2(-0.135, -0.335); float br = 0.098, bd = length(p - bc) - br;
    // what lies on the fur throws a soft shadow on it, and presses it down
    vec2 pt = g.paw.xy; float pd = 9.0; if (g.paw.z > 0.5) { pd = cap(p, pt + vec2(-0.75, -0.30), pt, 0.085, 0.040); pd = smin(pd, ell(rot(p - pt, 0.35), vec2(0.056, 0.048)), 0.02) + fringe(p, 0.38, 0.012); }
    bool onPaw = pd < 0.0, onCat = all < 0.0; vec2 hh = hair(p, onPaw ? 0.38 : onCat ? 0.45 : 0.9, onPaw ? 0.25 : onCat ? 0.40 : 1.0, onPaw || onCat ? 0.0024 : 0.0030, onPaw || onCat ? 380.0 : 290.0);   // one call: it is the slow part to compile
    float f = fur(p, hh); float sh = smoothstep(0.10, -0.02, catShape(p - vec2(0.02, 0.03), breath)); sh = max(sh, 0.8 * smoothstep(0.05, -0.05, length((p - bc - vec2(0.03, 0.045)) * vec2(1.0, 1.15)) - br));
    for (int i = 0; i < 3; i++) { vec4 c = g.card[i]; float up = g.cardX[i].x; vec2 q = rot(p - c.xy - vec2(0.010, 0.016) * (1.0 + up * 2.0), c.z), b = c.w * vec2(0.638, 1.0); vec2 e = abs(q) - b; float d = length(max(e, 0.0)) + min(max(e.x, e.y), 0.0); sh = max(sh, (0.85 - 0.25 * up) * smoothstep(0.030 + 0.03 * up, -0.012, d)); }
    vec3 col = vec3(0.86, 0.93, 0.95) * f * mix(1.0, 0.16, sh);
    // the ball: the room upside down in dark glass
    if (bd < aa) {
        vec2 q = (p - bc) / br; float r2 = dot(q, q), z = sqrt(max(0.0, 1.0 - r2)); vec2 inner = bc - q * (0.10 + 0.22 * r2); float in1 = 0.0; { vec2 w = inner * 1.0; in1 = 0.10 + 0.20 * n2(w * 30.0, 2.0) * smoothstep(0.2, 0.9, r2); }
        vec3 b = vec3(0.10, 0.11, 0.115) * (0.5 + in1 * 3.0) * smoothstep(1.05, 0.55, r2 * 0.9) + vec3(0.16, 0.18, 0.18) * pow(r2, 6.0);
        vec2 w = (q - vec2(0.26, -0.30)) * (1.0 + 0.5 * dot(q - vec2(0.26, -0.30), q - vec2(0.26, -0.30))); w = rot(w, 0.25); vec2 pane = abs(w) - vec2(0.27, 0.36); float bars = min(abs(w.x), min(abs(w.y - 0.12), abs(w.y + 0.12))); float arch = length(vec2(w.x, min(w.y + 0.10, 0.0)) ) - 0.27;
        float win = smoothstep(0.02, -0.02, max(max(pane.x, pane.y), arch)) * smoothstep(0.012, 0.030, bars); b += vec3(0.66, 0.74, 0.76) * win * (0.55 + 0.45 * n2(w * 9.0, 4.0)); b += vec3(0.5) * smoothstep(0.10, 0.0, abs(length(q - vec2(-0.05, 0.06)) - 0.80)) * smoothstep(0.1, 0.8, q.y - q.x * 0.6) * 0.32;
        col = mix(col, b, clamp(0.5 - bd / aa, 0.0, 1.0));
    }
    // the cat: nearly nothing but black, with a little light along the hair
    if (all < 0.02) {
        float hv = hh.x * (0.35 + 0.65 * hh.y); float rim = smoothstep(-0.09, 0.0, all); vec3 b = vec3(0.012, 0.014, 0.015) + vec3(0.150, 0.166, 0.170) * hv * hv * (0.30 + 0.75 * rim + 0.9 * smoothstep(0.45, 0.8, n2(p * 4.5, 9.0)));
        // inside of the near ear, pale
        float in2 = tri(p, vec2(-0.722, 0.232), vec2(-0.645, 0.250), vec2(-0.688 + tw, 0.338)) + edge * 0.4; b = mix(b, vec3(0.50, 0.53, 0.54) * (0.45 + 0.8 * n2(rot(p, 1.4) * vec2(30.0, 240.0), 5.0)), smoothstep(0.004, -0.010, in2));
        // face: nose, mouth, the eye
        vec2 h = rot(p - vec2(-0.560, 0.105), -0.40); float lid = abs(h.y + 0.55 * h.x * h.x * 14.0 - 0.012) - 0.0016; if (abs(h.x) < 0.030) b += vec3(0.16) * smoothstep(0.002, 0.0, lid) * (1.0 - g.tab.w);
        float eye = max(length(h - vec2(0.0, 0.026)) - 0.036, length(h - vec2(0.0, -0.026)) - 0.036); vec3 ic = mix(vec3(0.62, 0.72, 0.52), vec3(0.20, 0.27, 0.18), smoothstep(0.0, 0.022, length(h))); ic *= smoothstep(0.0015, 0.004, abs(h.x) - 0.004 * smoothstep(0.024, 0.0, abs(h.y))); ic += smoothstep(0.004, 0.002, length(h - vec2(0.007, -0.008))) * 0.8; b = mix(b, ic, smoothstep(0.0015, -0.0015, eye + 0.026 * (1.0 - g.tab.w)) * step(0.01, g.tab.w));
        vec2 no = rot(p - vec2(-0.408, 0.038), -0.45); b += vec3(0.10, 0.105, 0.11) * smoothstep(0.004, -0.003, ell(no, vec2(0.014, 0.010))); b += vec3(0.06) * smoothstep(0.0025, 0.0, abs(no.y - 0.012 - 0.35 * no.x) - 0.0008) * step(abs(no.x + 0.016), 0.03);
        for (int i = 0; i < 3; i++) b += vec3(0.055) * smoothstep(0.004, 0.0, abs(cap(p, vec2(-0.212, -0.176 + 0.016 * float(i)), vec2(-0.194, -0.174 + 0.016 * float(i)), 0.006, 0.005)));
        col = mix(col, b, smoothstep(0.004, -0.004, all));
    }
    // the cards
    for (int i = 0; i < 3; i++) {
        vec4 c = g.card[i]; vec2 q = rot(p - c.xy, c.z), b = c.w * vec2(0.638, 1.0); vec2 e = abs(q) - b + 0.010; float d = length(max(e, 0.0)) + min(max(e.x, e.y), 0.0) - 0.010; if (d > aa) continue;
        float sheen = 0.5 + 0.5 * n2(q * 5.0 + float(i) * 7.0, 2.0) - (q.x + q.y) * 0.9; vec3 k = vec3(0.022, 0.036, 0.034) * (0.75 + 0.7 * sheen) + 0.006 * (h1(vec3(floor(q * 900.0), 3.0)) - 0.5); k += vec3(0.10, 0.12, 0.12) * smoothstep(0.0022, 0.0, abs(d + 0.0012)) * (0.4 + g.cardX[i].x); col = mix(col, k, clamp(0.5 - d / aa, 0.0, 1.0));
    }
    // a paw that clears the card
    if (g.paw.z > 0.5) { vec2 t = pt; float d = pd; vec3 b = vec3(0.012, 0.014, 0.015) + vec3(0.105, 0.116, 0.119) * hh.x * (0.25 + smoothstep(-0.05, 0.0, d)) * (1.0 - 0.8 * smoothstep(0.35, 0.75, length(p - t))); vec2 u = rot(p - t, 0.35); for (int i = -1; i <= 1; i++) b += vec3(0.05) * smoothstep(0.003, 0.0, abs(length(u - vec2(0.036, 0.022 * float(i))) - 0.013)); col *= mix(1.0, 0.35, smoothstep(0.05, 0.0, d)); col = mix(col, b, smoothstep(0.003, -0.003, d)); }
    float vig = 1.0 - 0.55 * smoothstep(0.35, 1.05, length(uv)); col = pow(max(col, 0.0), vec3(1.06)) * vig; col += (h1(vec3(gl_FragCoord.xy, 1.0)) - 0.5) * 0.012; o = vec4(col * (1.0 - g.paw.w), 1);
}
