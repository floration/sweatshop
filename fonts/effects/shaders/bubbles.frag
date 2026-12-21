#version 300 es
precision highp float;
precision highp int;
uniform sampler2D uSdf;   // signed distance to the letter edge in cap heights, positive inside (float texture, linear filter)
uniform vec4 uBox;        // area the texture covers, in cap heights: left, bottom, width, height
uniform float uPx, uW, uTime;
in vec2 vP;               // position in cap heights
out vec4 oCol;
float sd(vec2 p) { return texture(uSdf, (p - uBox.xy) / uBox.zw).r; }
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

vec4 fx_bubbles(vec2 p, float t) {
    float d = sd(p);
    vec4 r = lay(mix(vec3(1.0, 0.45, 0.72), vec3(0.45, 0.72, 1.0), clamp(p.y + 0.15 * sin(p.x * 2.0 + t), 0.0, 1.0)), ink(d) * 0.9);
    r = lit(r, vec3(0.8) * spec(nrm(p, 0.1), vec3(-0.5, 0.9, 0.6), 16.0) * ink(d));
    for (int i = 0; i < 3; i++) {
        float k = float(i), z = 1.7 + k * 1.1;
        vec2 q = vec2(p.x * z + 0.18 * sin(t * 2.0 + p.y * 2.0 + k * 2.0), p.y * z - t * (0.7 + 0.25 * k));
        q.y += 7.0 * h21(vec2(floor(q.x), k + 5.0));
        vec2 b = floor(q);
        float h = h21(b + vec2(k * 19.0, 4.0)), rad = 0.10 + 0.32 * h21(b + vec2(2.0, k * 23.0));
        vec2 o = q - b - vec2(0.5, 0.5);
        float l = length(o), e = uPx * z, on = step(0.74, h) * clamp((rad - l) / e + 0.5, 0.0, 1.0);
        vec3 film = hue(0.5 + 0.35 * o.y / rad + h + t * 0.15) * 0.5 + vec3(0.5);
        float hl = smoothstep(rad * 0.24, rad * 0.12, length(o - vec2(-0.35, 0.4) * rad));
        r = over(vec4(film * (smoothstep(rad * 0.62, rad, l) * 0.75 + 0.06) * on + vec3(hl * on), on * (0.10 + 0.35 * smoothstep(rad * 0.75, rad, l) + 0.5 * hl)), r);
    }
    return r;
}

void main() { oCol = fx_bubbles(vP, uTime); }
