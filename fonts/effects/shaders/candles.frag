#version 300 es
precision highp float;
precision highp int;
uniform sampler2D uSdf;   // signed distance to the letter edge in cap heights, positive inside (float texture, linear filter)
uniform vec4 uBox;        // area the texture covers, in cap heights: left, bottom, width, height
uniform float uPx, uW, uTime;
in vec2 vP;               // position in cap heights
out vec4 oCol;
float sd(vec2 p) { return texture(uSdf, (p - uBox.xy) / uBox.zw).r; }
// Letter effects only: number of letters (no spaces) and for each one its left edge, right edge and how far right
// it is moved in uSdf. Their uSdf has the letters 0.6 cap heights further apart than the text, so shift = 0.6 * index.
uniform int uN;
uniform vec4 uL[24];
vec4 letter(int i) { return uL[i]; }
float ltr(int i, vec2 p) { vec4 l = uL[i]; return p.x < l.x - 0.28 || p.x > l.y + 0.28 ? -0.28 : sd(p + vec2(l.z, 0.0)); }
// Text effects. This one file is compiled three ways: as C++ (fontfx.cpp draws the previews), as WebGL2 (effects.html)
// and as the standalone shaders in effects/shaders. So: plain vec maths only, no swizzles, every number a float literal.
//
// p     position in cap heights: x from the left edge of the text, y 0 = baseline, 1 = cap line
// t     seconds
// sd(p) signed distance to the letter edge in cap heights, positive inside
// uPx   size of one pixel in cap heights, uW width of the text in cap heights
// Every effect returns premultiplied colour: blend with ONE, ONE_MINUS_SRC_ALPHA.

float h21(vec2 p) {
    float a = fract(p.x * 0.1031), b = fract(p.y * 0.1031), c = a;
    float k = a * (b + 33.33) + b * (c + 33.33) + c * (a + 33.33);
    a += k; b += k; c += k;
    return fract((a + b) * c);
}
float vn(vec2 p) {
    vec2 i = floor(p);
    vec2 f = p - i;
    float ux = f.x * f.x * (3.0 - 2.0 * f.x), uy = f.y * f.y * (3.0 - 2.0 * f.y);
    float a = h21(i), b = h21(i + vec2(1.0, 0.0)), c = h21(i + vec2(0.0, 1.0)), d = h21(i + vec2(1.0, 1.0));
    return mix(mix(a, b, ux), mix(c, d, ux), uy);
}
float fbm(vec2 p) {
    float s = 0.0, a = 0.5;
    for (int i = 0; i < 4; i++) { s += a * vn(p); p = vec2(p.x * 1.6 + p.y * 1.2 + 7.3, p.y * 1.6 - p.x * 1.2 + 3.1); a *= 0.5; }
    return s / 0.9375;
}
// nearest and second nearest cell distance, and a random number per cell
vec3 vor(vec2 p) {
    vec2 i = floor(p);
    float a = 9.0, b = 9.0, id = 0.0;
    for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) {
        vec2 c = i + vec2(float(x), float(y));
        vec2 q = c + vec2(h21(c), h21(c + vec2(37.0, 11.0))) - p;
        float d = length(q);
        if (d < a) { b = a; a = d; id = h21(c + vec2(5.0, 71.0)); } else if (d < b) b = d;
    }
    return vec3(a, b, id);
}
float ink(float d) { return clamp(d / uPx + 0.5, 0.0, 1.0); }
vec4 lay(vec3 c, float a) { return vec4(c * a, a); }
vec4 over(vec4 a, vec4 b) { return a + b * (1.0 - a.w); }
vec4 lit(vec4 a, vec3 c) { return a + vec4(c, 0.0); }
vec3 ramp3(vec3 a, vec3 b, vec3 c, float k) { return k < 0.5 ? mix(a, b, clamp(k * 2.0, 0.0, 1.0)) : mix(b, c, clamp(k * 2.0 - 1.0, 0.0, 1.0)); }
vec3 hue(float h) { return clamp(vec3(abs(fract(h) * 6.0 - 3.0) - 1.0, 2.0 - abs(fract(h) * 6.0 - 2.0), 2.0 - abs(fract(h) * 6.0 - 4.0)), 0.0, 1.0); }
vec2 grd(vec2 p) {
    float e = 0.012;
    return vec2(sd(p + vec2(e, 0.0)) - sd(p - vec2(e, 0.0)), sd(p + vec2(0.0, e)) - sd(p - vec2(0.0, e))) * (0.5 / e);
}
// surface direction of a rounded bevel w wide
vec3 nrm(vec2 p, float w) {
    float k = clamp(1.0 - sd(p) / w, 0.0, 1.0);
    vec2 g = grd(p);
    return normalize(vec3(-g.x * k * 1.3, -g.y * k * 1.3, 1.0));
}
float spec(vec3 n, vec3 l, float e) { return pow(max(dot(n, normalize(l)), 0.0), e); }
float smax(float a, float b, float k) { float h = max(k - abs(a - b), 0.0) / k; return max(a, b) + h * h * k * 0.25; }
// bright bar that sweeps across the text
float sweep(vec2 p, float t, float w) {
    float x = fract(t * 0.42) * (uW + 3.0) - 1.5;
    float d = (p.x + p.y * 0.5 - x) / w;
    return exp(-d * d);
}
// drips hanging from the lower edges, positive inside
float drip(vec2 p, float cw, float len, float t) {
    float best = -1.0;
    for (int j = -1; j <= 1; j++) {
        float c = floor(p.x / cw) + float(j), r = h21(vec2(c, 3.0));
        if (r < 0.3) continue;
        float cx = (c + 0.3 + 0.4 * h21(vec2(c, 7.0))) * cw;
        float l = len * (0.35 + 0.65 * h21(vec2(c, 9.0))) * (0.75 + 0.25 * sin(t + r * 40.0));
        float s0 = -1.0, u = 9.0, st = len / 14.0;
        for (int k = 0; k < 16; k++) {
            float s = sd(vec2(cx, p.y + float(k) * st));
            if (s > 0.015) { u = float(k) * st; if (k > 0) u -= st * (s - 0.015) / (s - s0); break; }
            s0 = s;
        }
        if (u > l) continue;
        float w = cw * (0.30 - 0.10 * u / l), dx = p.x - cx, rest = l - u;
        float v = w - abs(dx);
        if (rest < w) v = w - length(vec2(dx, w - rest));
        best = max(best, v);
    }
    return best;
}
vec3 heatRamp(float h) { return vec3(clamp(h * 2.3, 0.0, 1.0), clamp(h * 1.8 - 0.45, 0.0, 1.0), clamp(h * 2.4 - 1.6, 0.0, 1.0)); }
float glow(float d, float r) { return exp(-max(-d, 0.0) / r); }
float sq(float x) { return x * x; }
vec2 rot(vec2 v, float a) { return vec2(v.x * cos(a) + v.y * sin(a), v.y * cos(a) - v.x * sin(a)); }
// middle of letter i (letter effects only, see letter() and ltr() in the header)
vec2 mid(int i) { return vec2((letter(i).x + letter(i).y) * 0.5, 0.5); }
// letter distance shrunk by s, without the outside turning into "nearly inside" when s is small
float shrunk(float d, float s) { return d < -0.12 ? -1.0 : d * s; }
// plain two-colour letter with a dark outline
vec4 face(float d, float y, vec3 top, vec3 bot) {
    vec3 c = mix(bot, top, clamp(y, 0.0, 1.0)) + vec3(0.18) * smoothstep(0.03, 0.0, d);
    return over(lay(c, ink(d)), lay(bot * 0.16, ink(d + 0.05)));
}
// ring of n dots flying out from the origin, r = how far they got
float burst(vec2 o, float r, float n, float size, float seed) {
    float a = (atan(o.y, o.x) / 6.2831853 + 0.5) * n, id = floor(a), h = h21(vec2(id, seed)), k = ((id + 0.3 + 0.4 * h21(vec2(id, seed + 3.0))) / n - 0.5) * 6.2831853;
    return smoothstep(size, size * 0.3, length(o - vec2(cos(k), sin(k)) * (r * (0.4 + 0.6 * h))));
}
// ball of fire that cools to smoke as age goes 0 to 1
vec4 fireball(vec2 o, float r, float age, float t) {
    float n = fbm(o * (2.6 / r) + vec2(0.0, -t * 1.5)), h = 1.05 - length(o) / r + (n - 0.5) * 1.3, a = smoothstep(0.0, 0.30, h) * smoothstep(1.0, 0.45, age);
    vec3 c = mix(heatRamp(clamp(h * 1.3 + 0.35 - age * 1.1, 0.0, 1.0)), vec3(0.16, 0.13, 0.13) * (0.6 + n), smoothstep(0.25, 0.8, age + 0.25 - h * 0.3));
    return lay(c, a);
}
// text broken into triangles s wide that fly away from c. k = how far, fall = how far they dropped. Returns distance, random id, source position
vec4 shards(vec2 p, vec2 c, float k, float s, float fall) {
    vec4 r = vec4(-1.0, 0.0, p.x, p.y);
    vec2 b = floor((c + (p - c + vec2(0.0, fall)) / (1.0 + k)) / s);
    for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) for (int j = 0; j < 2; j++) {
        float f = float(j);
        vec2 q = b + vec2(float(x), float(y));
        float h = h21(q + vec2(f * 17.0, f * 5.0)), g = h21(q + vec2(3.0 + f * 9.0, 41.0));
        vec2 m = (q + vec2(0.333 + 0.334 * f, 0.667 - 0.334 * f)) * s;
        vec2 o = c + (m - c) * (1.0 + k) + vec2(h - 0.5, g - 0.5) * (s * 0.9 * k) - vec2(0.0, fall);
        vec2 v = m + rot(p - o, (h * 2.0 - 1.0) * k * 3.5);
        vec2 l = v / s - q;
        if (l.x < 0.0 || l.x > 1.0 || l.y < 0.0 || l.y > 1.0 || (l.x > l.y) != (j == 1)) continue;
        float d = sd(v);
        if (d > r.x) r = vec4(d, h, v.x, v.y);
    }
    return r;
}
// position in the 2.4 second loop, 0 to 1
float lp(float t) { return fract(t / 2.4); }
// letter with an outline w wide
vec4 plain(float d, vec3 c, vec3 edge, float w) { return over(lay(c, ink(d)), lay(edge, ink(d + w))); }
// distance inside a card that reaches m past the text
float card(vec2 p, float m) { return min(min(p.x + m, uW + m - p.x), min(p.y + m, 1.0 + m - p.y)); }
// soft window that fades to nothing m past the text
float zone(vec2 p, float m) { return smoothstep(-m, 0.0, p.x) * smoothstep(uW + m, uW, p.x) * smoothstep(-m, 0.0, p.y) * smoothstep(1.0 + m, 1.0, p.y); }
float gloss(vec2 p, float w) { return smoothstep(0.55, 0.85, spec(nrm(p, w), vec3(-0.5, 0.85, 0.65), 9.0)); }
float seg(vec2 p, vec2 a, vec2 b) { vec2 q = p - a; vec2 e = b - a; return length(q - e * clamp(dot(q, e) / (dot(e, e) + 0.00001), 0.0, 1.0)); }
// one thing per grid cell, drifting by v, z cells per cap height: offset from the cell middle and a random number
vec3 flake(vec2 p, float z, vec2 v, float s) {
    vec2 q = p * z - v;
    q.y += 7.0 * h21(vec2(floor(q.x), s));
    vec2 b = floor(q);
    return vec3(q.x - b.x - 0.5, q.y - b.y - 0.5, h21(b + vec2(s * 31.0, s)));
}
// hexagons: distance to the cell edge, random number, distance to the middle
vec3 hexa(vec2 p) {
    vec2 a = vec2(fract(p.x) - 0.5, (fract(p.y / 1.7320508) - 0.5) * 1.7320508);
    vec2 b = vec2(fract(p.x + 0.5) - 0.5, (fract(p.y / 1.7320508 + 0.5) - 0.5) * 1.7320508);
    vec2 g = dot(a, a) < dot(b, b) ? a : b;
    return vec3(0.5 - max(abs(g.x), abs(g.x) * 0.5 + abs(g.y) * 0.8660254), h21(floor((p - g) * 2.0 + vec2(0.5, 0.5))), length(g));
}
// four-pointed twinkle
float twk(vec2 o, float r) { return smoothstep(r, 0.0, length(o)) * min(r * r * 0.05 / (abs(o.x * o.y) + r * r * 0.012), 2.0); }
// heart about 1 high, positive inside
float heart(vec2 q) { float x = abs(q.x), y = q.y * 1.05 + 0.10 - 0.62 * sqrt(x) * 0.75; return 0.42 - length(vec2(x, y)); }
// flames licking up from the letters: heat, noise, distance
vec3 flame(vec2 p, float t) {
    float n = fbm(vec2(p.x * 3.0, p.y * 2.2 - t * 1.9)), m = vn(vec2(p.x * 7.0, p.y * 3.0 - t * 3.6)), h = 0.0;
    for (int i = 0; i < 14; i++) {
        float k = float(i) / 13.0;
        h = max(h, smoothstep(-0.05, 0.05, sd(p - vec2((n - 0.5) * 0.55 * k, k * 0.72))) * (1.0 - k) * (0.30 + 1.15 * m * (0.5 + n)));
    }
    return vec3(h, n, sd(p));
}

vec4 fx_candles(vec2 p, float t) {
    float d = -1.0, y = 0.0, f = 0.0, h = 0.0, wk = -1.0;
    vec3 g = vec3(0.0);
    for (int i = 0; i < uN; i++) {
        float e = ltr(i, p), top = 1.0, x = mid(i).x;
        if (e > d) { d = e; y = p.y; f = float(i); }
        if (abs(p.x - x) > 0.8) continue;
        for (int k = 0; k < 14; k++) { top = 1.12 - 0.08 * float(k); if (ltr(i, vec2(x, top)) > 0.0) break; }
        float s = 0.06 * sin(t * 7.8539816 + float(i) * 2.0) + 0.04 * sin(t * 13.0899694 + float(i)), v = (p.y - top - 0.10) / 0.46;
        wk = max(wk, min(0.013 - abs(p.x - x), min(p.y - top + 0.05, top + 0.16 - p.y)));
        float w = 0.115 * sqrt(clamp(v * 3.0, 0.0, 1.0)) * (1.0 - clamp(v, 0.0, 1.0)), q = abs(p.x - x - s * clamp(v, 0.0, 1.0) * 1.3);
        if (v > 0.0 && v < 1.0) h = max(h, smoothstep(w + 0.012, w * 0.25, q) * (1.15 - 0.5 * v));
        g += vec3(0.80, 0.36, 0.08) * exp(-length(p - vec2(x, top + 0.3)) * 4.2) * (0.75 + s);
    }
    float str = step(0.5, fract((p.x + p.y) * 3.0));
    vec4 r = face(d, y, mix(vec3(1.0, 0.97, 0.92), hue(f * 0.27 + 0.55) * 0.5 + vec3(0.48), str), mix(vec3(0.85, 0.80, 0.78), hue(f * 0.27 + 0.55) * 0.75 + vec3(0.1), str));
    r = over(lay(vec3(0.12, 0.08, 0.06), ink(wk)), r);
    return lit(over(vec4(heatRamp(h) * clamp(h * 1.6, 0.0, 1.0), clamp(h, 0.0, 1.0)), r), g * 0.8);
}
void main() { oCol = fx_candles(vP, uTime); }
