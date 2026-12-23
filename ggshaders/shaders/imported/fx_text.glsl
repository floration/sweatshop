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

//@ fire|Fire|Elements|Knockout|FIRE
vec4 fx_fire(vec2 p, float t) {
    float n = fbm(vec2(p.x * 3.0, p.y * 2.2 - t * 1.9)), m = vn(vec2(p.x * 7.0, p.y * 3.0 - t * 3.6)), heat = 0.0;
    for (int i = 0; i < 14; i++) {
        float k = float(i) / 13.0;
        vec2 q = p - vec2((n - 0.5) * 0.55 * k, k * 0.72);
        heat = max(heat, smoothstep(-0.05, 0.05, sd(q)) * (1.0 - k) * (0.30 + 1.15 * m * (0.5 + n)));
    }
    float a = clamp(heat * 1.7 - 0.12, 0.0, 1.0), d = sd(p);
    vec3 body = ramp3(vec3(1.0, 0.95, 0.55), vec3(1.0, 0.62, 0.08), vec3(0.85, 0.16, 0.02), clamp(p.y + (n - 0.5) * 0.9, 0.0, 1.0));
    vec4 c = vec4(heatRamp(heat) * a, a * 0.75);
    return lit(over(lay(body, ink(d)), c), vec3(0.45, 0.12, 0.01) * glow(d, 0.14) * (1.0 - ink(d)) * 0.7);
}
//@ ice|Ice|Elements|Glitchmarket|ICE
vec4 fx_ice(vec2 p, float t) {
    float d = sd(p), i = -1.0, cw = 0.115;
    for (int j = -1; j <= 1; j++) {
        float c = floor(p.x / cw) + float(j), l = 0.12 + 0.36 * h21(vec2(c, 2.0)), cx = (c + 0.5) * cw, s0 = -1.0;
        for (int k = 0; k < 14; k++) {
            float s = sd(vec2(cx, p.y + float(k) * 0.035));
            if (s > 0.01) {
                float u = float(k) * 0.035;
                if (k > 0) u -= 0.035 * (s - 0.01) / (s - s0);
                i = max(i, 0.05 * (1.0 - u / l) - abs(p.x - cx));
                break;
            }
            s0 = s;
        }
    }
    float a = max(ink(d), ink(i));
    vec3 v = vor(p * 5.0), n = nrm(p, 0.08);
    vec3 c = mix(vec3(0.16, 0.50, 0.85), vec3(0.80, 0.96, 1.0), clamp(p.y * 0.8 + 0.25 * v.z, 0.0, 1.0));
    c += vec3(0.55) * smoothstep(0.07, 0.0, v.y - v.x) + vec3(0.9) * spec(n, vec3(-0.6, 0.9, 0.6), 7.0);
    c += vec3(0.8) * smoothstep(0.80, 0.98, vn(p * 22.0)) * (0.5 + 0.5 * sin(t * 3.0 + v.z * 30.0));
    c = mix(c, vec3(0.75, 0.92, 1.0), ink(i) * (1.0 - ink(d)) * 0.7);
    return lit(lay(c, a), vec3(0.10, 0.32, 0.55) * glow(max(d, i), 0.10) * (1.0 - a) * 0.8);
}
//@ magma|Magma|Elements|Jersey Number|MAGMA
vec4 fx_magma(vec2 p, float t) {
    float d = sd(p), w = fbm(p * 4.0 + vec2(t * 0.25, 0.0));
    vec3 v = vor(p * 4.2 + vec2(w, w * 0.8));
    float e = v.y - v.x, pulse = 0.75 + 0.25 * sin(t * 2.6 + p.x * 1.5);
    vec3 rock = vec3(0.13, 0.09, 0.09) * (0.6 + 0.9 * fbm(p * 12.0)) + vec3(0.12) * spec(nrm(p, 0.07), vec3(-0.5, 0.8, 0.5), 3.0);
    vec3 c = mix(rock, heatRamp(0.95 - e * 2.2) * 1.1, smoothstep(0.24, 0.05, e) * pulse);
    c += vec3(0.9, 0.25, 0.02) * smoothstep(0.045, 0.0, d) * pulse;
    return lit(lay(c, ink(d)), vec3(0.9, 0.22, 0.02) * glow(d, 0.10) * (1.0 - ink(d)) * pulse * 0.7);
}
//@ water|Water|Elements|Jellybean|WATER
vec4 fx_water(vec2 p, float t) {
    vec2 q = p + vec2(sin(p.y * 9.0 + t * 2.6), cos(p.x * 7.0 + t * 2.2)) * 0.012;
    float d = sd(q), lvl = 0.66 + 0.06 * sin(p.x * 3.2 + t * 2.6) + 0.03 * sin(p.x * 7.0 - t * 5.2), under = ink(lvl - p.y);
    float ca = pow(abs(sin(p.x * 9.0 + 3.0 * vn(p * 4.0 + vec2(t, 0.0))) * sin(p.y * 10.0 + 3.0 * vn(p * 4.0 - vec2(0.0, t)))), 5.0);
    vec3 c = mix(vec3(0.02, 0.18, 0.55), vec3(0.10, 0.62, 0.92), clamp(p.y / 0.7, 0.0, 1.0)) + vec3(0.5, 0.8, 0.8) * ca * 0.6;
    c += vec3(0.7, 0.95, 1.0) * smoothstep(0.035, 0.0, abs(p.y - lvl + 0.015));
    vec2 b = vec2(p.x * 5.0, p.y * 5.0 - t * 1.6);
    float r = length(b - floor(b) - vec2(0.5, 0.5));
    c += vec3(0.6) * smoothstep(0.05, 0.0, abs(r - 0.17)) * step(0.72, h21(floor(b)));
    vec4 fill = lay(c, ink(d) * under);
    vec4 shell = lay(vec3(0.62, 0.86, 1.0), ink(d) * (0.16 + 0.84 * smoothstep(0.035, 0.015, d)));
    return lit(over(fill, shell), vec3(0.9) * spec(nrm(q, 0.09), vec3(-0.6, 0.9, 0.5), 14.0) * ink(d));
}
//@ storm|Storm|Elements|Breakline|STORM
vec4 fx_storm(vec2 p, float t) {
    float d = sd(p), st = floor(t * 14.0), arc = 0.0;
    for (int i = 0; i < 3; i++) {
        float s = st + float(i) * 17.0, n = fbm(p * 4.5 + vec2(s * 3.7, s * 1.3)) - 0.5, on = step(0.3, h21(vec2(s, 5.0)));
        float gate = smoothstep(0.42, 0.6, vn(vec2(p.x * 1.6 + s * 2.1, p.y + s)));
        arc += on * gate * 0.011 / (abs(d + 0.05 + n * 0.42) + 0.007);
    }
    float fl = step(0.86, h21(vec2(st, 9.0)));
    vec3 c = mix(vec3(0.10, 0.12, 0.30), vec3(0.32, 0.40, 0.80), clamp(p.y, 0.0, 1.0)) + vec3(0.7, 0.8, 1.0) * fl * 0.7;
    c += vec3(0.6, 0.75, 1.0) * smoothstep(0.03, 0.0, d);
    return lit(lay(c, ink(d)), vec3(0.45, 0.62, 1.0) * min(arc, 2.2) + vec3(0.12, 0.18, 0.5) * glow(d, 0.13) * (0.6 + fl));
}
//@ smoke|Smoke|Elements|Kingsmark|SMOKE
vec4 fx_smoke(vec2 p, float t) {
    float s = 0.0;
    for (int i = 0; i < 12; i++) {
        float k = float(i) / 11.0;
        vec2 w = vec2(fbm(vec2(p.x * 2.2, p.y * 1.8 - t * 0.8 - k)) - 0.5, 0.0) * 1.1 * k;
        s += smoothstep(-0.10 * k - 0.02, 0.06, sd(p - w - vec2(0.12 * k, k * 0.62))) * (1.0 - k) * 0.17;
    }
    s *= 0.35 + 1.1 * fbm(vec2(p.x * 3.5, p.y * 3.0 - t * 1.3));
    float a = ink(sd(p)) * (0.35 + 0.65 * smoothstep(0.95, 0.1, p.y + 0.5 * fbm(p * 4.0 - vec2(0.0, t * 0.7)) - 0.15));
    return over(lay(vec3(0.93, 0.93, 0.96), a), lay(vec3(0.60, 0.61, 0.67), clamp(s, 0.0, 0.85)));
}
//@ slime|Slime|Elements|Gumdrop|SLIME
vec4 fx_slime(vec2 p, float t) {
    float d = smax(sd(p), drip(p, 0.19, 0.55, t * 1.3), 0.05);
    float e = 0.012;
    vec2 g = vec2(smax(sd(p + vec2(e, 0.0)), drip(p + vec2(e, 0.0), 0.19, 0.55, t * 1.3), 0.05) - d, smax(sd(p + vec2(0.0, e)), drip(p + vec2(0.0, e), 0.19, 0.55, t * 1.3), 0.05) - d) * (1.0 / e);
    float k = clamp(1.0 - d / 0.09, 0.0, 1.0);
    vec3 n = normalize(vec3(-g.x * k * 1.4, -g.y * k * 1.4, 1.0));
    vec3 c = mix(vec3(0.12, 0.42, 0.02), vec3(0.62, 0.95, 0.12), clamp(0.35 + n.y * 0.6 + p.y * 0.35, 0.0, 1.0));
    vec3 v = vor(p * 6.0 + vec2(0.0, -t * 0.5));
    c = mix(c, vec3(0.80, 1.0, 0.42), smoothstep(0.03, 0.0, abs(v.x - 0.22 * v.z)) * step(0.45, v.z) * 0.8);
    c += vec3(1.0, 1.0, 0.85) * spec(n, vec3(-0.6, 0.9, 0.7), 26.0);
    return lit(lay(c, ink(d)), vec3(0.14, 0.38, 0.02) * glow(d, 0.09) * (1.0 - ink(d)) * 0.8);
}
//@ sand|Sand|Elements|Ruinstone|SAND
vec4 fx_sand(vec2 p, float t) {
    float edge = uW * 0.62 + 0.30 * sin(t * 1.3), g = 0.028, a = 0.0;
    vec3 c = vec3(0.0);
    for (int i = 0; i < 9; i++) {
        float k = float(i) / 8.0, sc = g * (1.0 + k * 0.5);
        vec2 q = p - vec2(k * 1.0, 0.24 * k * sin(p.x * 3.0 + k * 4.0) + 0.16 * k) - vec2(fract(t * 0.8) * 0.0, 0.0);
        vec2 cell = floor((q - vec2(t * 0.9 * k, 0.0)) / sc);
        float r = h21(cell + vec2(float(i) * 13.0, 0.0)), gone = smoothstep(edge - 0.6, edge + 0.9, q.x + (r - 0.5) * 0.8);
        float keep = i == 0 ? 1.0 - gone : gone * step(0.52 + 0.42 * k, r) * (1.0 - k * 0.6);
        float s = i == 0 ? ink(sd(q)) : step(0.0, sd(q));
        if (s * keep > a) { a = s * keep; c = mix(vec3(0.72, 0.50, 0.24), vec3(0.98, 0.86, 0.58), r * 0.55 + 0.45 * clamp(p.y, 0.0, 1.0)); }
    }
    return lay(c, clamp(a, 0.0, 1.0));
}
//@ moss|Moss|Elements|Dwarfhold|MOSS
vec4 fx_moss(vec2 p, float t) {
    float up = sd(p - vec2(0.0, 0.0)) - sd(p + vec2(0.0, 0.05));
    float n = fbm(p * 7.0), sway = 0.01 * sin(t * 2.6 + p.x * 5.0);
    float tuft = 0.045 * pow(vn(vec2(p.x * 34.0 + p.y * 5.0, 1.0)), 2.0);
    float top = sd(p - vec2(sway, 0.05 + tuft)), d = sd(p);
    vec3 st = vec3(0.42, 0.42, 0.40) * (0.65 + 0.6 * fbm(p * 11.0)) * (0.75 + 0.6 * spec(nrm(p, 0.06), vec3(-0.5, 0.8, 0.6), 2.0));
    st *= 1.0 - 0.5 * smoothstep(0.06, 0.0, vor(p * 3.0).y - vor(p * 3.0).x);
    float m = smoothstep(0.40, 0.54, n * 0.75 + up * 6.0 + 0.16 * p.y);
    vec3 gr = mix(vec3(0.12, 0.27, 0.06), vec3(0.52, 0.74, 0.20), clamp(vn(p * 30.0) * 0.7 + 0.35 * up * 12.0, 0.0, 1.0));
    float cap = ink(top) * (1.0 - ink(d));
    vec4 c = over(lay(mix(st, gr, m), ink(d)), lay(gr * 1.1, cap));
    vec2 f = p * 4.0;
    vec2 i = floor(f);
    float r = h21(i), fd = length(f - i - vec2(0.3 + 0.4 * r, 0.5));
    vec3 petal = r > 0.88 ? vec3(1.0, 0.75, 0.85) : vec3(1.0, 0.95, 0.75);
    return over(lay(mix(petal, vec3(1.0, 0.75, 0.1), step(fd, 0.05)), step(0.76, r) * m * ink(d - 0.02) * smoothstep(0.15, 0.12, fd)), c);
}
//@ snow|Snow|Elements|Cloudhop|SNOW
vec4 fx_snow(vec2 p, float t) {
    float d = sd(p), wob = 0.05 + 0.035 * vn(vec2(p.x * 6.0, 2.0));
    float cap = max(sd(p - vec2(0.0, wob)), sd(p - vec2(0.0, wob * 0.5)) - 0.0);
    float lower = sd(p + vec2(0.0, 0.07 + 0.05 * vn(vec2(p.x * 9.0, 7.0))));
    float s = max(ink(cap) * (1.0 - ink(d)), ink(d) * (1.0 - ink(lower)));
    vec3 c = mix(vec3(0.10, 0.22, 0.45), vec3(0.32, 0.55, 0.85), clamp(p.y, 0.0, 1.0));
    vec4 r = over(lay(mix(vec3(0.78, 0.88, 1.0), vec3(1.0), clamp(vn(p * 18.0) + 0.3, 0.0, 1.0)), s), lay(c, ink(d)));
    for (int i = 0; i < 3; i++) {
        float k = float(i), z = 3.0 + k * 1.7;
        vec2 q = vec2(p.x * z + 0.4 * sin(t * 1.3 + p.y * 3.0 + k), p.y * z + t * (1.5 + 0.4 * k));
        q.y += 7.0 * h21(vec2(floor(q.x), k + 3.0));
        vec2 b = floor(q);
        float h = h21(b + vec2(k * 31.0, 0.0));
        r = over(lay(vec3(1.0), step(0.55, h) * smoothstep(0.12, 0.05, length(q - b - vec2(0.2 + 0.6 * h, 0.5))) * 0.9), r);
    }
    return r;
}
//@ aurora|Aurora|Elements|Starlane|AURORA
vec4 fx_aurora(vec2 p, float t) {
    float d = sd(p), w = fbm(vec2(p.x * 1.1 + t * 0.35, 1.0 + t * 0.1)), c1 = 0.0;
    float base = -0.35 + 1.1 * w, y = p.y - base;
    c1 = smoothstep(0.0, 0.05, y) * exp(-max(y, 0.0) * 2.1) * (0.35 + 0.9 * vn(vec2(p.x * 9.0 + w * 9.0, t * 0.9)));
    vec3 col = ramp3(vec3(0.10, 1.0, 0.55), vec3(0.10, 0.65, 0.95), vec3(0.75, 0.20, 0.95), clamp(y, 0.0, 1.0));
    float fade = smoothstep(-0.75, 0.3, p.x) * smoothstep(uW + 0.75, uW - 0.3, p.x) * smoothstep(1.7, 1.2, p.y);
    vec4 c = vec4(col * c1 * 0.75 * fade, c1 * 0.3 * fade);
    vec3 in3 = mix(vec3(0.9, 1.0, 0.97), col * 1.3, 0.35 + 0.35 * sin(p.x * 2.0 - t * 2.6));
    return lit(over(lay(in3, ink(d + 0.012)), c), col * glow(d, 0.08) * 0.55);
}
//@ bubbles|Bubbles|Elements|Bouncy Castle|BUBBLES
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

//@ gold|Gold|Materials|Compass Rose|GOLD
vec4 fx_gold(vec2 p, float t) {
    float d = sd(p);
    vec3 n = nrm(p, 0.075);
    float r = n.y * 0.62 + n.x * 0.12 + 0.5 + 0.10 * sin(p.y * 7.0 + p.x * 1.2) + 0.03 * vn(p * 40.0);
    vec3 c = ramp3(vec3(0.28, 0.12, 0.01), vec3(0.88, 0.56, 0.10), vec3(1.0, 0.95, 0.60), clamp(r, 0.0, 1.0));
    c += vec3(1.0, 0.95, 0.75) * (spec(n, vec3(-0.7, 0.9, 0.5), 18.0) * 0.8 + sweep(p, t, 0.13) * 0.75);
    vec4 b = over(lay(c, ink(d)), lay(vec3(0.22, 0.09, 0.0), ink(d + 0.028)));
    vec2 q = p * 2.4;
    vec2 i = floor(q);
    vec2 o = q - i - vec2(0.5, 0.5);
    float tw = pow(max(sin(t * 2.6 + h21(i) * 30.0), 0.0), 12.0) * step(0.5, h21(i + vec2(3.0, 3.0)));
    float st = tw * max(0.0, 0.010 / (abs(o.x) + 0.012) * smoothstep(0.4, 0.0, abs(o.y)) + 0.010 / (abs(o.y) + 0.012) * smoothstep(0.4, 0.0, abs(o.x)) - 0.12);
    return lit(b, vec3(1.0, 0.92, 0.65) * st * ink(sd(p) + 0.03));
}
//@ chrome|Chrome|Materials|Chromejack|CHROME
vec4 fx_chrome(vec2 p, float t) {
    float d = sd(p);
    vec3 n = nrm(p, 0.06);
    float y = p.y + n.y * 0.55 + 0.05 * sin(p.x * 3.0 + t * 1.3) + 0.03 * vn(p * 4.0);
    vec3 sky = mix(vec3(0.92, 0.97, 1.0), vec3(0.10, 0.30, 0.72), clamp((y - 0.52) * 1.7, 0.0, 1.0));
    vec3 gnd = mix(vec3(0.12, 0.08, 0.12), vec3(0.86, 0.78, 0.82), clamp((0.5 - y) * 1.7, 0.0, 1.0));
    vec3 c = mix(gnd, sky, smoothstep(0.49, 0.51, y)) + vec3(1.0) * (sweep(p, t, 0.10) * 0.6 + spec(n, vec3(-0.6, 0.8, 0.5), 30.0));
    vec4 r = lay(c, ink(d));
    r = over(r, lay(vec3(0.05, 0.06, 0.14), ink(d + 0.03)));
    return over(r, lay(vec3(0.80, 0.86, 0.95), ink(d + 0.045)));
}
//@ rust|Rust|Materials|Siegeworks|RUST
vec4 fx_rust(vec2 p, float t) {
    float d = sd(p), a = fbm(p * 3.2 + vec2(3.0, 8.0)), b = fbm(p * 14.0);
    float cr = smoothstep(0.44, 0.60, a + 0.22 * (b - 0.5) + 0.05 * sin(t * 1.3));
    vec3 n = nrm(p, 0.05);
    vec3 met = vec3(0.42, 0.45, 0.48) * (0.75 + 0.5 * vn(vec2(p.x * 3.0, p.y * 90.0))) + vec3(0.5) * spec(n, vec3(-0.5, 0.9, 0.5), 9.0) + vec3(0.35) * sweep(p, t, 0.2);
    vec3 ru = ramp3(vec3(0.20, 0.07, 0.03), vec3(0.58, 0.24, 0.07), vec3(0.88, 0.50, 0.18), clamp(b * 1.15 - 0.05, 0.0, 1.0));
    vec3 c = mix(met, ru, cr) * (0.75 + 0.35 * n.y + 0.1);
    c *= 1.0 - 0.6 * smoothstep(0.74, 0.80, b) * cr;
    return over(lay(c, ink(d - 0.01 * b)), lay(vec3(0.10, 0.05, 0.03), ink(d + 0.02)));
}
//@ diamond|Diamond|Materials|Kickflare|DIAMOND
vec4 fx_diamond(vec2 p, float t) {
    float d = sd(p);
    vec3 v = vor(p * 5.5), w = vor(p * 9.0 + vec2(4.0, 4.0));
    float f = 0.5 + 0.5 * sin(v.z * 40.0 + t * 2.6 + p.x), g = 0.5 + 0.5 * sin(w.z * 50.0 - t * 2.6);
    vec3 c = mix(vec3(0.30, 0.58, 0.85), vec3(0.95, 1.0, 1.0), f * 0.65 + g * 0.35);
    c += (hue(v.z + t * 0.2 + p.x * 0.2) - vec3(0.4)) * 0.35 * g + vec3(1.0) * pow(f * g, 5.0);
    c += vec3(0.5) * smoothstep(0.05, 0.0, v.y - v.x) + vec3(0.6) * spec(nrm(p, 0.05), vec3(-0.6, 0.8, 0.4), 6.0);
    vec2 q = p * 2.0;
    vec2 i = floor(q);
    vec2 o = q - i - vec2(0.3 + 0.4 * h21(i), 0.5);
    float s = pow(max(sin(t * 2.6 + h21(i + vec2(9.0, 1.0)) * 40.0), 0.0), 10.0) * (0.008 / (abs(o.x * o.y) + 0.004)) * smoothstep(0.42, 0.0, length(o));
    return lit(over(lay(c, ink(d)), lay(vec3(0.10, 0.22, 0.45), ink(d + 0.025))), vec3(0.8, 0.95, 1.0) * s * 0.55 * smoothstep(-0.10, 0.03, d));
}
//@ stone|Stone|Materials|Citadel|STONE
vec4 fx_stone(vec2 p, float t) {
    float a = 0.7 + 0.35 * sin(t * 1.3), d = sd(p), n1 = fbm(p * 5.0), n2 = fbm(p * 22.0);
    vec3 l = vec3(cos(a) * -0.8, sin(a) * 1.0, 0.45);
    float slab = 0.9 + 0.0 * t, sl = min(min(p.x + 0.35, uW + 0.35 - p.x), min(p.y + 0.30, 1.30 - p.y)) - 0.05 * fbm(p * 6.0);
    vec3 base = vec3(0.47, 0.45, 0.41) * (0.55 + 0.6 * n1 + 0.35 * n2) * slab;
    vec2 g = grd(p);
    float cut = smoothstep(0.10, 0.0, d) * ink(d);
    float sh = dot(normalize(vec3(g.x, g.y, 0.55)), normalize(l));
    vec3 c = mix(base, base * (0.22 + 1.5 * max(-sh + 0.35, 0.0)), ink(d) * (0.55 + 0.45 * cut));
    c *= 1.0 - 0.35 * ink(d) + 0.0 * a;
    c += vec3(0.20) * smoothstep(0.025, 0.0, abs(d + 0.012)) * max(-(g.x * l.x + g.y * l.y), 0.0);
    return lay(c * (0.65 + 0.35 * smoothstep(0.0, 0.05, sl)), ink(sl));
}
//@ wood|Wood|Materials|Saloon Door|WOOD
vec4 fx_wood(vec2 p, float t) {
    float d = sd(p), k = vn(vec2(p.x * 1.4, p.y * 5.0));
    float ring = 0.5 + 0.5 * sin((p.y + 0.16 * fbm(vec2(p.x * 1.6, p.y * 3.0)) + 0.05 * k) * 62.0);
    vec3 c = mix(vec3(0.34, 0.17, 0.06), vec3(0.76, 0.47, 0.20), 0.25 + 0.5 * ring + 0.25 * vn(vec2(p.x * 6.0, p.y * 90.0)));
    vec3 n = nrm(p, 0.05);
    c = c * (0.85 + 0.45 * n.y) + vec3(0.9, 0.75, 0.5) * (spec(n, vec3(-0.5, 0.9, 0.6), 14.0) * 0.45 + sweep(p, t, 0.25) * 0.16);
    vec4 r = over(lay(c, ink(d)), lay(vec3(0.16, 0.07, 0.02), ink(d + 0.03)));
    return over(r, lay(vec3(0.0), 0.5 * smoothstep(-0.07, 0.02, sd(p - vec2(0.05, -0.06)))));
}
//@ glass|Stained glass|Materials|Elderglyph|Glass
vec4 fx_glass(vec2 p, float t) {
    float d = sd(p);
    vec3 v = vor(p * vec2(4.2, 3.4));
    float lead = smoothstep(0.10, 0.06, v.y - v.x), sun = 0.7 + 0.4 * vn(vec2(p.x * 1.2 - t * 0.8, p.y));
    vec3 c = (hue(floor(v.z * 7.0) / 7.0 + 0.02) * 0.85 + vec3(0.10)) * sun * (0.75 + 0.4 * vn(p * 14.0));
    c = mix(c, vec3(0.07, 0.07, 0.08) + vec3(0.25) * spec(nrm(p, 0.05), vec3(-0.5, 0.8, 0.5), 5.0), max(lead, smoothstep(0.035, 0.020, d)));
    vec3 g = hue(floor(v.z * 7.0) / 7.0 + 0.02) * glow(d, 0.16) * (1.0 - ink(d + 0.02)) * 0.32 * sun;
    return lit(over(lay(c, ink(d)), lay(vec3(0.05, 0.05, 0.06), ink(d + 0.025))), g);
}
//@ holofoil|Holo foil|Materials|Podium|HOLO
vec4 fx_holofoil(vec2 p, float t) {
    float d = sd(p);
    vec2 q = p * 11.0;
    vec2 i = floor(q);
    vec2 f = q - i;
    float tri = step(f.x, f.y), h = h21(i + vec2(tri * 57.0, 0.0));
    float ph = p.x * 0.45 + p.y * 0.7 - t * 0.4166 + h * 0.28;
    vec3 c = hue(ph) * 0.55 + vec3(0.42) + vec3(0.35) * pow(0.5 + 0.5 * sin((ph + h) * 12.566), 6.0);
    c += vec3(0.8) * sweep(p, t, 0.16);
    vec4 r = over(lay(c, ink(d)), lay(vec3(1.0), ink(d + 0.035)));
    return over(r, lay(vec3(0.12, 0.10, 0.22), ink(d + 0.065)));
}
//@ steel|Steel|Materials|Hardpoint|STEEL
vec4 fx_steel(vec2 p, float t) {
    float d = sd(p), br = vn(vec2(p.x * 5.0, p.y * 140.0));
    vec3 n = nrm(p, 0.035);
    float hl = pow(0.5 + 0.5 * sin(p.x * 1.7 + p.y * 1.1 - t * 2.6), 5.0);
    vec3 c = vec3(0.40, 0.44, 0.50) * (0.72 + 0.45 * br) + vec3(0.40, 0.43, 0.46) * hl + vec3(0.32) * n.y + vec3(0.6) * spec(n, vec3(-0.5, 0.9, 0.4), 12.0);
    vec2 q = p / 0.25;
    vec2 o = (q - floor(q) - vec2(0.5, 0.5)) * 0.25;
    float l = length(o), dc = sd(p - o), riv = step(0.075, dc);
    c = mix(c, vec3(0.62, 0.66, 0.72) * (0.75 + 9.0 * (o.y - o.x) ), riv * smoothstep(0.034, 0.030, l));
    c *= 1.0 - 0.5 * riv * smoothstep(0.010, 0.0, abs(l - 0.036));
    return over(lay(c, ink(d)), lay(vec3(0.07, 0.08, 0.10), ink(d + 0.028)));
}
//@ marble|Marble|Materials|Kingsmark|MARBLE
vec4 fx_marble(vec2 p, float t) {
    float d = sd(p), w = fbm(p * 2.6), v = abs(sin(p.x * 2.2 + p.y * 3.4 + w * 8.0)), v2 = abs(sin(p.x * 5.0 - p.y * 4.0 + w * 11.0));
    vec3 c = mix(vec3(0.44, 0.45, 0.50), vec3(0.95, 0.94, 0.92), smoothstep(0.0, 0.45, v) * (0.75 + 0.25 * smoothstep(0.0, 0.3, v2)));
    float au = smoothstep(0.09, 0.03, v2) * smoothstep(0.45, 0.6, vn(p * 2.0));
    vec3 gold = mix(vec3(0.62, 0.38, 0.06), vec3(1.0, 0.88, 0.45), clamp(0.4 + 0.5 * sin(p.x * 3.0 + p.y * 5.0 - t * 2.6), 0.0, 1.0));
    c = mix(c, gold, au) * (0.86 + 0.25 * nrm(p, 0.05).y) + vec3(0.7) * spec(nrm(p, 0.06), vec3(-0.5, 0.9, 0.5), 26.0);
    return over(lay(c, ink(d)), lay(gold, ink(d + 0.032)));
}
//@ leather|Stitched leather|Materials|Farmstead|LEATHER
vec4 fx_leather(vec2 p, float t) {
    float d = sd(p) + 0.035;
    vec3 v = vor(p * 24.0), n = nrm(p, 0.09);
    vec3 c = vec3(0.50, 0.25, 0.11) * (0.62 + 0.55 * smoothstep(0.0, 0.35, v.y - v.x)) * (0.85 + 0.35 * fbm(p * 3.0)) * (0.9 + 0.35 * n.y);
    c += vec3(0.8, 0.6, 0.4) * (0.16 * sweep(p, t, 0.3) + 0.25 * spec(n, vec3(-0.5, 0.9, 0.6), 12.0));
    vec2 g = grd(p);
    float along = p.x * -g.y + p.y * g.x, dash = smoothstep(0.30, 0.42, abs(fract(along * 9.0) - 0.5) * 1.0 + 0.12);
    float seam = smoothstep(0.013, 0.006, abs(d - 0.045));
    c *= 1.0 - 0.35 * smoothstep(0.03, 0.0, abs(d - 0.045));
    c = mix(c, vec3(0.95, 0.85, 0.62), seam * dash);
    return over(lay(c, ink(d)), lay(vec3(0.0), 0.55 * smoothstep(-0.06, 0.02, sd(p - vec2(0.03, -0.05)) + 0.035)));
}
//@ candy|Candy|Materials|Coin Hop|CANDY
vec4 fx_candy(vec2 p, float t) {
    float d = sd(p) + 0.015, s = fract((p.x + p.y) * 2.2 - t * 0.4166), e = uPx * 3.2;
    float a = smoothstep(0.0, e, s) - smoothstep(0.5, 0.5 + e, s);
    vec3 c = mix(vec3(1.0, 0.97, 0.95), vec3(0.93, 0.10, 0.22), a), n = nrm(p, 0.1);
    c = c * (0.80 + 0.30 * n.y + 0.1) + vec3(0.95) * smoothstep(0.90, 0.97, spec(n, vec3(-0.35, 0.75, 0.75), 3.0));
    return over(over(lay(c, ink(d)), lay(vec3(0.42, 0.02, 0.10), ink(d + 0.04))), lay(vec3(1.0, 0.78, 0.85), ink(d + 0.085)));
}

//@ neon|Neon|Light and digital|Nebula Soft|NEON
vec4 fx_neon(vec2 p, float t) {
    float d = sd(p), st = floor(t * 12.0), fl = 1.0 - 0.75 * step(0.93, h21(vec2(st, 2.0))) * step(uW * 0.5, p.x);
    float l = abs(d - 0.035), core = smoothstep(0.024, 0.008, l);
    vec3 pk = mix(vec3(1.0, 0.12, 0.62), vec3(0.15, 0.75, 1.0), smoothstep(uW * 0.35, uW * 0.65, p.x));
    vec3 g = pk * (exp(-l / 0.035) * 0.95 + exp(-l / 0.16) * 0.42) * fl;
    vec4 tube = lay(vec3(0.22, 0.18, 0.24), 0.9 * core * (1.0 - fl));
    return lit(tube, g + vec3(1.0, 0.92, 0.97) * core * fl);
}
//@ laser|Laser cut|Light and digital|Exo Panel|LASER
vec4 fx_laser(vec2 p, float t) {
    float d = sd(p), x = fract(t * 0.4166) * (uW + 0.8) - 0.4, l = abs(d), done = smoothstep(x + 0.02, x - 0.02, p.x);
    float age = clamp((x - p.x) / 1.1, 0.0, 1.0);
    vec3 hot = mix(vec3(1.0, 0.85, 0.5), vec3(0.95, 0.12, 0.05), age);
    vec4 r = lay(vec3(0.16, 0.17, 0.20) * (0.8 + 0.4 * p.y), ink(d) * (0.35 + 0.65 * done));
    r = lit(r, hot * done * (smoothstep(0.016, 0.004, l) * (1.25 - 0.55 * age) + exp(-l / 0.05) * (0.7 - 0.5 * age)));
    float bx = abs(p.x - x), beam = 0.006 / (bx + 0.005);
    r = lit(r, vec3(1.0, 0.18, 0.10) * min(beam, 1.4) * smoothstep(1.55, 1.2, p.y) * smoothstep(-0.55, -0.2, p.y));
    float sp = exp(-(bx * bx) / 0.006) * exp(-l / 0.03);
    vec2 q = vec2((p.x - x) * 14.0 + p.y * 3.0, p.y * 14.0 + t * 26.0);
    float dust = step(0.88, h21(floor(q))) * smoothstep(0.42, 0.0, bx) * smoothstep(-0.08, 0.02, sd(vec2(x, p.y)));
    return lit(r, vec3(1.0, 0.9, 0.7) * sp * 1.6 + vec3(1.0, 0.65, 0.2) * dust);
}
//@ hologram|Hologram|Light and digital|Voidrunner|HOLOGRAM
vec4 fx_hologram(vec2 p, float t) {
    float row = floor(p.y * 26.0), st = floor(t * 10.0), jit = step(0.92, h21(vec2(row, st))) * (h21(vec2(st, row)) - 0.5) * 0.22;
    vec2 q = p + vec2(jit, 0.0);
    float d = sd(q), sc = 0.62 + 0.38 * sin(p.y * 105.0 - t * 13.09), band = exp(-sq((fract(p.y * 0.55 + t * 0.4166) - 0.5) * 9.0));
    vec3 c = vec3(0.15, 0.85, 1.0);
    float a = ink(d) * (0.30 + 0.30 * p.y) + smoothstep(0.022, 0.004, abs(d)) * 0.9 + 0.35 * ink(sd(q + vec2(0.035, 0.0))) * (1.0 - ink(d));
    float cone = smoothstep(0.0, -0.35, p.y) * smoothstep(-0.75, -0.35, p.y) * smoothstep(uW * 0.62, uW * 0.25, abs(p.x - uW * 0.5));
    vec3 o = c * (a * sc * (0.85 + 0.9 * band) + 0.16 * glow(d, 0.10) + 0.22 * cone) * (0.86 + 0.14 * h21(vec2(st, 1.0)));
    return vec4(o, 0.25 * ink(d));
}
//@ arcane|Arcane|Light and digital|Runecarver|ARCANE
vec4 fx_arcane(vec2 p, float t) {
    float d = sd(p), n = fbm(p * 3.0 + vec2(t * 0.6, -t * 0.8)), l = abs(d + 0.03 + (n - 0.5) * 0.18);
    vec3 v = mix(vec3(0.55, 0.15, 1.0), vec3(0.10, 0.75, 1.0), clamp(n * 1.8 - 0.4, 0.0, 1.0));
    vec3 c = mix(vec3(0.10, 0.03, 0.22), v, 0.25 + 0.6 * smoothstep(0.35, 0.75, n)) + vec3(0.8, 0.7, 1.0) * smoothstep(0.022, 0.0, d);
    vec4 r = lit(lay(c, ink(d)), v * (0.45 * glow(d, 0.16) + 0.012 / (l + 0.012) * (1.0 - ink(d))));
    vec2 q = vec2(p.x * 5.0 + 0.5 * sin(t * 1.5 + p.y * 3.0), p.y * 5.0 - t * 1.6);
    vec2 i = floor(q);
    float h = h21(i), s = length(q - i - vec2(0.2 + 0.6 * h, 0.5));
    return lit(r, vec3(0.85, 0.75, 1.0) * step(0.72, h) * (0.012 / (s * s + 0.012)) * smoothstep(0.35, 0.0, s) * (0.6 + 0.4 * sin(t * 6.0 + h * 50.0)) * smoothstep(-0.45, -0.1, d));
}
//@ galaxy|Galaxy|Light and digital|Podium|GALAXY
vec4 fx_galaxy(vec2 p, float t) {
    float d = sd(p);
    vec2 q = p + vec2(t * 0.10, 0.0);
    float a = fbm(q * 1.9 + vec2(fbm(q * 2.5) * 1.6, 0.0)), b = fbm(q * 3.1 + vec2(9.0, 4.0));
    vec3 c = vec3(0.03, 0.02, 0.12) + vec3(0.75, 0.15, 0.75) * smoothstep(0.35, 0.85, a) + vec3(0.05, 0.40, 0.95) * smoothstep(0.42, 0.85, b) + vec3(1.0, 0.7, 0.4) * pow(a * b * 1.9, 4.0);
    for (int i = 0; i < 2; i++) {
        float z = 11.0 + 9.0 * float(i);
        vec2 s = q * z;
        vec2 j = floor(s);
        float h = h21(j + vec2(float(i) * 7.0, 0.0));
        c += vec3(1.0, 0.96, 0.9) * step(0.80, h) * smoothstep(0.24, 0.0, length(s - j - vec2(0.5, 0.5))) * (0.55 + 0.45 * sin(t * 5.2 + h * 60.0)) * 1.3;
    }
    c += vec3(0.55, 0.45, 1.0) * smoothstep(0.022, 0.0, d);
    return lit(lay(c, ink(d)), vec3(0.35, 0.15, 0.75) * glow(d, 0.11) * (1.0 - ink(d)) * 0.8);
}
//@ godrays|God rays|Light and digital|Citadel|RAYS
vec4 fx_godrays(vec2 p, float t) {
    vec2 c = vec2(uW * (0.5 + 0.38 * sin(t * 1.309 * 2.0)), 0.62);
    float s = 0.0, w = 1.0, sum = 0.0;
    for (int i = 0; i < 28; i++) {
        float k = float(i) / 28.0;
        s += w * smoothstep(-0.01, 0.02, sd(mix(p, c, k * 0.55)));
        sum += w; w *= 0.94;
    }
    s /= sum;
    float d = sd(p);
    vec3 g = vec3(1.0, 0.78, 0.38) * pow(s, 1.25) * 1.7 * smoothstep(1.8, 0.5, abs(p.y - 0.5));
    vec3 b = mix(vec3(1.0, 0.97, 0.85), vec3(1.0, 0.80, 0.42), clamp(abs(p.x - c.x) * 0.45, 0.0, 1.0));
    return lit(lay(b, ink(d)), g * (1.0 - 0.7 * ink(d)));
}
//@ glitch|Glitch|Light and digital|Strikeforce|GLITCH
vec4 fx_glitch(vec2 p, float t) {
    float st = floor(t * 10.0), on = step(0.45, h21(vec2(st, 3.0)));
    float r1 = floor(p.y * 9.0), r2 = floor(p.y * 23.0 + 5.0);
    float o = on * ((h21(vec2(r1, st)) - 0.5) * 0.5 * step(0.72, h21(vec2(st, r1 + 9.0))) + (h21(vec2(r2, st + 4.0)) - 0.5) * 0.14 * step(0.6, h21(vec2(st, r2))));
    float s = 0.022 + 0.05 * on * h21(vec2(st, 8.0));
    float r = ink(sd(p + vec2(o + s, 0.0))), g = ink(sd(p + vec2(o, 0.0))), b = ink(sd(p + vec2(o - s, 0.0)));
    vec2 c = vec2(floor(p.x * 3.0), floor(p.y * 14.0));
    float bl = on * step(0.965, h21(c + vec2(st * 7.0, st))) * step(-0.05, p.x) * step(p.x, uW + 0.05) * step(-0.1, p.y) * step(p.y, 1.1);
    vec3 col = vec3(r, g, b) * (0.86 + 0.14 * step(0.5, fract(p.y * 26.0)));
    return over(lay(hue(h21(c + vec2(st, 2.0))), bl), vec4(col, max(r, max(g, b))));
}
//@ arcade|CRT|Light and digital|Insert Coin|CRT MODE
vec4 fx_arcade(vec2 p, float t) {
    float px = 1.0 / 21.0;
    vec2 c = p - vec2(uW * 0.5, 0.5);
    vec2 q = p + c * (dot(c, c) * 0.004);
    float d = sd(q), sl = 0.55 + 0.45 * cos(q.y * 6.2832 * 21.0), roll = 0.12 * exp(-sq((fract(q.y * 0.5 + t * 0.4166) - 0.5) * 8.0));
    float m = fract(q.x / px);
    vec3 mask = vec3(0.65) + 0.6 * vec3(step(m, 0.333), step(0.333, m) * step(m, 0.667), step(0.667, m));
    vec3 col = mix(vec3(1.0, 0.75, 0.15), vec3(0.35, 1.0, 0.45), clamp(q.y, 0.0, 1.0));
    float a = smoothstep(-0.012, 0.012, d);
    float scr = min(min(q.x + 0.4, uW + 0.4 - q.x), min(q.y + 0.42, 1.42 - q.y));
    vec3 o = col * a * sl * mask * 1.15 + col * 0.28 * glow(d, 0.07) + vec3(0.03, 0.05, 0.07) * (0.6 + 0.4 * sl) + vec3(0.25, 0.3, 0.3) * roll;
    return lay(o, ink(scr));
}
//@ pixels|Pixel dissolve|Light and digital|Jersey Number|PIXELS
vec4 fx_pixels(vec2 p, float t) {
    float s = 0.085;
    vec2 i = floor(p / s);
    vec2 m = (i + vec2(0.5, 0.5)) * s;
    float w = (fract(t * 0.4166) * 1.5 - 0.25) * uW, r = h21(i), k = (m.x - w) / 0.9 + (r - 0.5) * 0.7;
    float solid = max(step(0.5, k), step(k, -0.9)), near2 = 1.0 - solid;
    float lift = near2 * (0.5 - abs(k + 0.2)) * 0.45 * r;
    vec2 q = p - vec2(0.0, lift);
    vec2 j = floor(q / s);
    vec2 mc = (j + vec2(0.5, 0.5)) * s;
    vec2 f = abs(q - mc) / s;
    float on = step(0.0, sd(mc)) * step(max(f.x, f.y), 0.46 * (0.55 + 0.45 * r)) * step(0.22, h21(j + vec2(3.0, floor(t * 6.0))));
    vec3 c = mix(vec3(0.20, 0.95, 0.80), vec3(0.45, 0.30, 1.0), clamp(p.x / uW, 0.0, 1.0));
    return over(lay(mix(vec3(1.0), c, r), on * near2), lay(c, ink(sd(p)) * solid));
}
//@ datarain|Data rain|Light and digital|Supply Line|DATA RAIN
vec4 fx_datarain(vec2 p, float t) {
    vec2 g = vec2(p.x * 13.0, p.y * 10.0);
    vec2 i = floor(g);
    vec2 f = g - i;
    float sp = 5.0 + 6.0 * h21(vec2(i.x, 1.0)), ph = h21(vec2(i.x, 4.0)) * 16.0, tr = fract((i.y + t * sp + ph) / 16.0);
    float gl = h21(i + vec2(floor(t * 3.0 + h21(i) * 5.0) * 7.0, 0.0));
    vec2 b = floor(vec2(f.x * 4.0, f.y * 5.0));
    float bit = step(0.48, h21(b + vec2(gl * 97.0, gl * 31.0))) * step(b.x, 2.5) * step(b.y, 3.5);
    float d = sd(p), v = pow(1.0 - tr, 2.2), in1 = ink(d);
    vec3 c = mix(vec3(0.05, 0.95, 0.35), vec3(0.85, 1.0, 0.9), step(tr, 0.07));
    float fade = smoothstep(-0.6, -0.1, p.y) * smoothstep(1.6, 1.1, p.y) * smoothstep(-0.5, 0.1, p.x) * smoothstep(uW + 0.5, uW - 0.1, p.x);
    vec3 o = c * bit * v * (0.20 * fade * (1.0 - in1) + 0.95 * in1);
    return vec4(o + vec3(0.10, 0.75, 0.30) * (smoothstep(0.018, 0.0, abs(d)) + 0.16 * in1), in1 * 0.8);
}
//@ vhs|VHS|Light and digital|Attract Mode|VHS TAPE
vec4 fx_vhs(vec2 p, float t) {
    float y = p.y, ln = floor(y * 60.0), st = floor(t * 14.0), tk = fract(y * 0.6 - t * 0.4166), band = smoothstep(0.10, 0.0, abs(tk - 0.5));
    float o = 0.012 * sin(y * 11.0 + t * 7.0) + (h21(vec2(ln, st)) - 0.5) * (0.012 + 0.30 * band);
    float s = 0.0;
    for (int i = 0; i < 5; i++) s += 0.2 * ink(sd(p + vec2(o + float(i) * 0.022, 0.0)));
    float r = ink(sd(p + vec2(o - 0.03, 0.008))), g = ink(sd(p + vec2(o, 0.0)));
    vec3 c = vec3(0.90 * r + 0.15 * s, 0.85 * g + 0.12 * s, 0.55 * g + 0.65 * s) * (0.80 + 0.20 * sin(y * 200.0));
    float nz = step(0.86, h21(vec2(floor(p.x * 14.0 + st * 3.0), ln + st))) * band * step(-0.3, p.x) * step(p.x, uW + 0.3) * step(-0.12, y) * step(y, 1.12);
    return over(lay(vec3(0.9), nz * 0.8), vec4(c, max(r, max(g, s * 0.7))));
}
//@ blueprint|Blueprint|Light and digital|Cityplanner|BLUEPRINT
vec4 fx_blueprint(vec2 p, float t) {
    float d = sd(p), x = fract(t * 0.4166) * (uW + 1.6) - 0.6, dr = step(p.x, x);
    vec2 g = abs(vec2(fract(p.x * 5.0 + 0.5), fract(p.y * 5.0 + 0.5)) - vec2(0.5, 0.5)) * 0.2;
    vec2 k = abs(vec2(fract(p.x + 0.5), fract(p.y + 0.5)) - vec2(0.5, 0.5));
    float gr = 0.13 * ink(uPx * 0.5 - min(g.x, g.y)) + 0.15 * ink(uPx * 0.7 - min(k.x, k.y));
    float pg = min(min(p.x + 0.4, uW + 0.4 - p.x), min(p.y + 0.42, 1.42 - p.y));
    float ln = ink(uPx * 0.9 - abs(d)) * dr, ht = ink(uPx * 0.5 - abs(fract((p.x + p.y) * 13.0) - 0.5) / 18.0) * ink(d - 0.015) * dr * 0.55;
    float gd = ink(uPx * 0.5 - min(abs(p.y), abs(p.y - 1.0))) * step(0.4, fract(p.x * 9.0)) * 0.55;
    float dot2 = smoothstep(0.045, 0.025, length(p - vec2(x, 0.5 + 0.5 * sin(x * 7.0))));
    vec3 c = vec3(0.05, 0.22, 0.52) + vec3(0.75, 0.88, 1.0) * min(gr + ln + ht + gd, 1.0) + vec3(1.0, 0.8, 0.3) * dot2;
    return lay(c, ink(pg));
}

//@ blood|Blood|Horror and fun|Bloodletter|BLOOD
vec4 fx_blood(vec2 p, float t) {
    float e = 0.012, a = sd(p) + 0.012 * (vn(p * 16.0) - 0.5), d = smax(a, drip(p, 0.15, 0.62, t * 0.9), 0.035);
    float up = smax(sd(p + vec2(0.0, e)), drip(p + vec2(0.0, e), 0.15, 0.62, t * 0.9), 0.035) - d;
    float k = clamp(1.0 - d / 0.06, 0.0, 1.0);
    vec3 n = normalize(vec3(-grd(p).x * k, -up / e * k, 0.9));
    vec3 c = mix(vec3(0.34, 0.0, 0.01), vec3(0.95, 0.04, 0.05), clamp(0.6 + n.y * 0.55 + 0.25 * fbm(p * 5.0) - 0.1, 0.0, 1.0));
    c += vec3(1.0, 0.75, 0.75) * spec(n, vec3(-0.5, 0.85, 0.6), 34.0) * 0.9;
    vec3 v = vor(p * 3.2 + vec2(2.0, 6.0));
    float sp = ink((0.13 * v.z * step(0.5, v.z) - v.x) / 3.2) * step(-0.5, sd(p)) * step(p.y, 1.25);
    return over(lay(c, ink(d)), lay(vec3(0.60, 0.01, 0.02), sp));
}
//@ ghost|Ghost|Horror and fun|Hollow Asylum|GHOST
vec4 fx_ghost(vec2 p, float t) {
    vec4 r = vec4(0.0);
    for (int i = 3; i >= 0; i--) {
        float k = float(i);
        vec2 q = p + vec2(0.035 * sin(p.y * 5.0 + t * 2.618 + k * 0.9) * (1.0 + k * 0.6), 0.05 * sin(t * 2.618 + p.x * 1.4 - k * 0.8) - 0.03 * k);
        float d = sd(q) + 0.02, fade = smoothstep(-0.15, 0.55, p.y + 0.35 * fbm(vec2(p.x * 3.0, p.y * 2.0 + t * 0.8)) - 0.1);
        r = over(lay(mix(vec3(0.55, 0.80, 0.85), vec3(0.93, 1.0, 1.0), k == 0.0 ? 1.0 : 0.0), smoothstep(-0.03 * k - 0.006, 0.02, d) * fade * (k == 0.0 ? 0.9 : 0.20)), r);
    }
    return lit(r, vec3(0.20, 0.50, 0.55) * glow(sd(p), 0.16) * (0.5 + 0.2 * sin(t * 2.618)));
}
//@ slashed|Slashed|Horror and fun|Uppercut|SLASHED
vec4 fx_slashed(vec2 p, float t) {
    float u = fract(t * 0.4166), op = smoothstep(0.12, 0.2, u) * smoothstep(1.0, 0.85, u), fl = exp(-sq((u - 0.13) * 26.0));
    float s = 0.0, off = 0.0, line = 0.0;
    for (int i = -1; i <= 1; i++) {
        float x = p.x - uW * 0.5 - float(i) * uW * 0.27, k = (x - (p.y - 0.5) * 0.62) / 1.18;
        float w = 0.060 * op * smoothstep(1.0, 0.2, abs(p.y - 0.5));
        s = max(s, ink(w - abs(k)));
        off += 0.055 * op * sign(k);
        line += 0.010 / (abs(k) + 0.006) * smoothstep(1.05, 0.55, abs(p.y - 0.5));
    }
    float d = sd(p + vec2(0.0, off));
    vec3 c = mix(vec3(0.50, 0.03, 0.05), vec3(0.95, 0.16, 0.12), clamp(p.y, 0.0, 1.0)) * (0.85 + 0.3 * nrm(p + vec2(0.0, off), 0.05).y);
    return lit(lay(c, ink(d) * (1.0 - s)), vec3(1.0, 0.9, 0.85) * min(line, 1.5) * fl);
}
//@ shadows|Shadow tendrils|Horror and fun|Nightcrawl|SHADOW
vec4 fx_shadows(vec2 p, float t) {
    float d = sd(p), a = 0.0;
    for (int i = 1; i < 4; i++) {
        float k = float(i), n = fbm(p * (1.7 + k * 0.9) + vec2(k * 7.0, -t * 0.5 * k)) - 0.5;
        float r = abs(n) * 4.2;
        a = max(a, smoothstep(0.55, 0.12, r) * smoothstep(-0.50 + 0.07 * k, -0.02, d));
    }
    vec3 c = vec3(0.30, 0.12, 0.42);
    vec4 au = lay(vec3(0.045, 0.02, 0.07), a);
    vec4 r = lit(over(lay(vec3(0.02, 0.01, 0.03), ink(d)), au), c * glow(d, 0.20) * 0.75 * (1.0 - ink(d)) * (1.0 - a * 0.65));
    r = lit(r, vec3(0.75, 0.45, 1.0) * smoothstep(0.02, 0.0, abs(d - 0.004)) * (0.5 + 0.35 * sin(t * 2.618 + p.x * 3.0)));
    vec2 q = vec2(p.x * 0.9, p.y * 2.0);
    vec2 i = floor(q);
    vec2 o = q - i - vec2(0.5, 0.45);
    float bl = step(0.12, fract(t * 0.4166 + h21(i))), ey = length(vec2((abs(o.x) - 0.10) * 1.1, o.y * 0.9 - (abs(o.x) - 0.1) * 0.35));
    return lit(r, vec3(1.0, 0.12, 0.08) * step(0.60, h21(i + vec2(8.0, 2.0))) * bl * smoothstep(0.055, 0.02, ey) * step(d, -0.04) * step(-0.38, d));
}
//@ comic|Comic|Horror and fun|Brawlhaus|POW!
vec4 fx_comic(vec2 p, float t) {
    float z = 1.0 + 0.045 * pow(abs(sin(t * 2.618)), 6.0);
    vec2 c = vec2(uW * 0.5, 0.5);
    vec2 q = c + (p - c) / z;
    float d = sd(q);
    vec2 g = vec2(q.x * 13.0 + q.y * 13.0, q.y * 13.0 - q.x * 13.0);
    vec2 o = g - floor(g) - vec2(0.5, 0.5);
    float dt = smoothstep(0.03, -0.03, length(o) - 0.55 * clamp(1.05 - q.y, 0.0, 1.0));
    vec3 col = mix(vec3(1.0, 0.86, 0.10), vec3(0.96, 0.26, 0.10), dt);
    vec4 r = over(lay(col, ink(d)), lay(vec3(0.04, 0.03, 0.05), max(ink(d + 0.055), ink(sd(q + vec2(-0.06, 0.07)) + 0.055))));
    vec2 b = p - c;
    float an = atan(b.y * 1.6, b.x), rad = length(vec2(b.x / (uW * 0.5 + 0.55), b.y / 0.95));
    float star = 0.84 + 0.16 * (abs(fract(an * 2.8648 + 0.02 * sin(t * 5.236)) - 0.5) * 4.0 - 1.0);
    vec4 bg = over(lay(vec3(1.0), ink((star - 0.10 - rad) * 0.8)), lay(vec3(0.10, 0.45, 0.95), ink((star - rad) * 0.8)));
    return over(r, bg);
}
//@ jelly|Jelly|Horror and fun|Pebble|JELLY
vec4 fx_jelly(vec2 p, float t) {
    float s = sin(t * 5.236), y = p.y;
    vec2 q = vec2((p.x - uW * 0.5) / (1.0 - 0.045 * s) + uW * 0.5 + 0.055 * y * sin(t * 5.236 + p.x * 2.5), y / (1.0 + 0.075 * s) + 0.02 * sin(p.x * 5.0 + t * 5.236));
    float d = sd(q) + 0.012;
    vec3 n = nrm(q, 0.10);
    vec3 c = mix(vec3(0.85, 0.05, 0.35), vec3(1.0, 0.45, 0.62), clamp(q.y * 0.7 + 0.35 * (1.0 - n.z) + 0.1, 0.0, 1.0));
    c += vec3(0.9, 0.35, 0.5) * smoothstep(0.0, 0.12, d) * 0.22 + vec3(1.0) * smoothstep(0.55, 0.8, spec(n, vec3(-0.5, 0.85, 0.65), 9.0));
    c += vec3(0.6, 0.2, 0.3) * max(-n.y, 0.0) * 0.7;
    vec4 r = lay(c, ink(d) * 0.93);
    return over(r, lay(vec3(0.35, 0.0, 0.14), 0.45 * smoothstep(-0.07, 0.02, sd(q - vec2(0.02, -0.07)))));
}
//@ longshadow|Long shadow|Horror and fun|Station Clock|LONG
vec4 fx_longshadow(vec2 p, float t) {
    float a = 0.785 + 0.35 * sin(t * 2.618), m = -1.0, far2 = 1.0;
    vec2 v = vec2(-cos(a), sin(a));
    for (int i = 1; i <= 34; i++) {
        float k = float(i) / 34.0, s = sd(p + v * (k * 1.05));
        if (s > m) { m = s; if (s > 0.0 && far2 > 0.99) far2 = k; }
    }
    float x = p.x / uW;
    vec3 c = ramp3(vec3(1.0, 0.42, 0.35), vec3(1.0, 0.72, 0.25), vec3(0.25, 0.80, 0.70), clamp(x, 0.0, 1.0));
    return over(lay(vec3(0.99, 0.98, 0.95), ink(sd(p))), lay(c * (0.80 - 0.45 * far2), ink(m) * (1.0 - 0.75 * far2)));
}
//@ extrude|3D block|Horror and fun|Uppercut|3D BLOCK
vec4 fx_extrude(vec2 p, float t) {
    float a = 0.9 * sin(t * 2.618), d = sd(p), hit = 0.0;
    vec2 v = vec2(-0.20 * a, 0.20);
    vec3 sc = vec3(0.0);
    for (int i = 1; i <= 26; i++) {
        float k = float(i) / 26.0;
        vec2 q = p + v * k;
        float s = ink(sd(q));
        if (s > hit) {
            vec2 g = grd(q);
            float l = clamp(0.40 - 0.35 * g.x * 1.0 + 0.45 * g.y * 0.0 + 0.12 * (1.0 - k), 0.0, 1.0);
            sc = mix(vec3(0.42, 0.06, 0.26), vec3(1.0, 0.42, 0.25), l) * (1.0 - 0.45 * k);
            hit = s;
        }
    }
    vec3 c = mix(vec3(1.0, 0.72, 0.15), vec3(1.0, 0.97, 0.55), clamp(p.y, 0.0, 1.0)) + vec3(0.5) * smoothstep(0.022, 0.010, d);
    vec4 r = over(lay(c, ink(d)), lay(sc, hit));
    return over(r, lay(vec3(0.0), 0.4 * smoothstep(-0.10, 0.05, sd(p + v * 1.35))));
}
//@ sticker|Sticker|Horror and fun|Toybox|STICKER
vec4 fx_sticker(vec2 p, float t) {
    float a = 0.045 * sin(t * 2.618);
    vec2 c = vec2(uW * 0.5, 0.5);
    vec2 q = c + vec2((p.x - c.x) * cos(a) + (p.y - c.y) * sin(a), (p.y - c.y) * cos(a) - (p.x - c.x) * sin(a));
    float d = sd(q), pat = step(0.5, fract(q.y * 4.0 + q.x * 0.0));
    vec3 col = mix(vec3(0.22, 0.72, 0.95), vec3(0.16, 0.62, 0.88), pat);
    col = mix(col, vec3(1.0), 0.65 * smoothstep(0.03, 0.02, abs(d - 0.05)) * step(0.45, q.y) * step(q.y, 0.93));
    vec4 r = over(lay(col, ink(d)), lay(vec3(0.08, 0.12, 0.30), ink(d + 0.03)));
    r = over(r, lay(vec3(1.0) - vec3(0.12) * smoothstep(0.3, -0.3, q.y), ink(d + 0.12)));
    r = lit(r, vec3(0.5) * sweep(q, t, 0.12) * ink(d + 0.12) * 0.6);
    return over(r, lay(vec3(0.0), 0.55 * smoothstep(-0.20, -0.07, sd(q - vec2(0.035, -0.055)))));
}
//@ rainbow|Rainbow|Horror and fun|Groove Machine|RAINBOW
vec4 fx_rainbow(vec2 p, float t) {
    vec4 r = vec4(0.0);
    for (int i = 7; i >= 0; i--) {
        float k = float(i);
        vec2 q = p + vec2(-0.030 * k, 0.038 * k + 0.035 * sin(t * 5.236 + p.x * 1.8 - k * 0.55));
        vec3 c = i == 0 ? vec3(1.0, 1.0, 0.97) : hue(k / 7.5 + 0.90 - t * 0.0) * 0.92 + vec3(0.06);
        r = over(lay(c, ink(sd(q))), r);
    }
    return r;
}
//@ chalk|Chalk|Horror and fun|Cozy Kitchen|CHALK
vec4 fx_chalk(vec2 p, float t) {
    float st = floor(t * 5.0), d = sd(p + (vec2(vn(p * 9.0 + vec2(st * 3.0, 0.0)), vn(p * 9.0 + vec2(0.0, st * 5.0))) - vec2(0.5, 0.5)) * 0.022);
    float gr = h21(floor(p * 85.0)), g2 = vn(p * 42.0);
    float hat = 0.5 + 0.5 * sin((p.x - p.y) * 78.0 + 5.0 * vn(p * 5.0 + vec2(st, 0.0)));
    float a = max(smoothstep(0.020, 0.008, abs(d - 0.012)), ink(d) * smoothstep(0.35, 0.8, hat) * 0.65) * smoothstep(0.16, 0.42, gr * 0.6 + g2 * 0.55);
    vec3 c = ramp3(vec3(1.0, 0.72, 0.78), vec3(1.0, 0.98, 0.88), vec3(0.68, 0.90, 1.0), clamp(p.x / uW, 0.0, 1.0));
    float bd = min(min(p.x + 0.4, uW + 0.4 - p.x), min(p.y + 0.42, 1.42 - p.y));
    vec3 board = vec3(0.10, 0.20, 0.16) * (0.85 + 0.5 * fbm(vec2(p.x * 1.3 + p.y, p.y * 3.0))) + vec3(0.05) * glow(d, 0.12);
    return over(lay(c, a), lay(mix(vec3(0.46, 0.28, 0.13), board, ink(bd - 0.05)), ink(bd)));
}
//@ speed|Speed|Horror and fun|Apex Line|SPEED
vec4 fx_speed(vec2 p, float t) {
    float d = sd(p), a = 0.0, ln = floor(p.y * 30.0), r = h21(vec2(ln, 2.0)), len = 0.25 + 1.1 * r;
    for (int i = 0; i < 16; i++) {
        float k = float(i) / 15.0;
        a = max(a, step(0.0, sd(p + vec2(k * len, 0.0))) * pow(1.0 - k, 1.6));
    }
    float br = step(0.30, vn(vec2(p.x * 2.2 + t * 11.0 * (0.6 + r), ln * 3.1)));
    vec3 tr = mix(vec3(1.0, 0.18, 0.08), vec3(1.0, 0.75, 0.12), r);
    vec2 q = p + vec2(0.0, 0.010 * sin(t * 52.36));
    float ds = sd(q);
    vec3 c = mix(vec3(1.0, 0.35, 0.10), vec3(1.0, 0.95, 0.75), smoothstep(0.25, 0.8, p.y)) + vec3(0.9) * sweep(p, t, 0.12) * 0.7;
    vec4 z = over(lay(c, ink(ds)), lay(vec3(0.22, 0.02, 0.02), ink(ds + 0.028)));
    float sx = fract(p.x * 0.18 + t * (0.8333 + 0.4166 * floor(r * 3.0)) + r * 9.0), wl = step(0.80, h21(vec2(ln, 6.0))) * smoothstep(0.0, 0.25, sx) * smoothstep(0.32, 0.25, sx);
    return over(z, lit(lay(tr, a * br * 0.9), vec3(0.45) * wl * smoothstep(-0.45, -0.2, p.y) * smoothstep(1.5, 1.2, p.y)));
}

//@ wave|Wave|Motion|Bouncy Castle|WAVY|L
vec4 fx_wave(vec2 p, float t) {
    float d = -1.0, y = 0.0, f = 0.0;
    for (int i = 0; i < uN; i++) {
        float a = t * 2.6179939 - float(i) * 0.8;
        vec2 q = mid(i) + rot(p - mid(i) - vec2(0.0, 0.24 * sin(a)), 0.16 * cos(a));
        float e = ltr(i, q);
        if (e > d) { d = e; y = q.y; f = float(i); }
    }
    return face(d, y, hue(0.52 + f * 0.05) * 0.5 + vec3(0.5), hue(0.60 + f * 0.05) * 0.85);
}
//@ bounce|Bounce|Motion|Coin Hop|BOUNCE|L
vec4 fx_bounce(vec2 p, float t) {
    float d = -1.0, y = 0.0, f = 0.0, sh = 0.0;
    for (int i = 0; i < uN; i++) {
        float h = abs(sin(t * 2.6179939 - float(i) * 0.55)), s = 1.0 - 0.30 * smoothstep(0.30, 0.0, h);
        vec2 m = mid(i);
        vec2 q = vec2(m.x + (p.x - m.x) * s, (p.y - 0.55 * h) / s);
        float e = ltr(i, q);
        if (e > d) { d = e; y = q.y; f = float(i); }
        vec2 o = vec2((p.x - m.x) / (0.42 - 0.18 * h), (p.y + 0.09) / 0.07);
        sh = max(sh, 0.6 * (1.0 - 0.6 * h) * smoothstep(1.0, 0.3, length(o)));
    }
    return over(face(d, y, hue(0.13 + f * 0.17) * 0.45 + vec3(0.55), hue(0.08 + f * 0.17) * 0.95), lay(vec3(0.0), sh));
}
//@ shake|Rage shake|Motion|Knockout|RAGE!|L
vec4 fx_shake(vec2 p, float t) {
    float st = floor(fract(t / 2.4) * 24.0 + 0.01), d = -1.0, g = -1.0, y = 0.0;
    for (int i = 0; i < uN; i++) {
        float a = h21(vec2(st, float(i))), b = h21(vec2(float(i) + 9.0, st)), c = h21(vec2(st + 4.0, float(i) + 3.0));
        vec2 q = mid(i) + rot(p - mid(i) - vec2(a - 0.5, b - 0.5) * 0.16, (c - 0.5) * 0.30) * (0.88 + 0.16 * b);
        float e = ltr(i, q);
        if (e > d) { d = e; y = q.y; }
        g = max(g, ltr(i, mid(i) + rot(p - mid(i) - vec2(b - 0.5, a - 0.5) * 0.34, (a - 0.5) * 0.4)));
    }
    return over(face(d, y, vec3(1.0, 0.45, 0.15), vec3(0.85, 0.02, 0.05)), lay(vec3(0.75, 0.05, 0.05), ink(g) * 0.35));
}
//@ typewriter|Typewriter|Motion|Supply Line|TYPING|L
vec4 fx_typewriter(vec2 p, float t) {
    float u = fract(t / 2.4), n = floor(min(u * 1.6, 1.0) * float(uN) + 0.01), d = -1.0, x = -0.02, al = smoothstep(1.0, 0.94, u);
    for (int i = 0; i < uN; i++) if (float(i) < n) { d = max(d, ltr(i, p)); x = letter(i).y; }
    float on = max(step(u, 0.625), step(fract(u * 8.0), 0.5));
    float cur = ink(min(min(p.x - x - 0.10, x + 0.20 - p.x), min(p.y + 0.06, 1.06 - p.y))) * on;
    vec4 r = lay(vec3(0.80, 1.0, 0.82), max(ink(d), cur));
    return lit(r, vec3(0.10, 0.55, 0.22) * glow(d, 0.09) * 0.8 * (1.0 - r.w)) * al;
}
//@ flip|Coin flip|Motion|Podium|FLIP|L
vec4 fx_flip(vec2 p, float t) {
    float u = fract(t / 2.4), d = -1.0, y = 0.0, sd0 = 1.0, sh = 0.0;
    for (int i = 0; i < uN; i++) {
        float a = 6.2831853 * smoothstep(0.0, 0.55, u - 0.40 * float(i) / float(uN)), c = cos(a);
        if (abs(c) < 0.03) continue;
        vec2 q = vec2(mid(i).x + (p.x - mid(i).x) / c, p.y + (p.y - 0.5) * (p.x - mid(i).x) * sin(a) * 0.35);
        float e = shrunk(ltr(i, q), abs(c));
        if (e > d) { d = e; y = q.y; sd0 = c; sh = pow(abs(sin(a)), 3.0); }
    }
    vec3 a = sd0 > 0.0 ? vec3(1.0, 0.92, 0.45) : vec3(0.75, 0.90, 1.0), b = sd0 > 0.0 ? vec3(0.95, 0.55, 0.08) : vec3(0.30, 0.45, 0.80);
    return lit(face(d, y, a, b), vec3(0.5) * sh * ink(d));
}
//@ popin|Pop in|Motion|Gumdrop|POP IN|L
vec4 fx_popin(vec2 p, float t) {
    float u = fract(t / 2.4), d = -1.0, y = 0.0, f = 0.0;
    for (int i = 0; i < uN; i++) {
        float k = clamp((u - 0.35 * float(i) / float(uN)) * 2.6, 0.0, 1.0);
        float s = (1.0 - exp(-5.0 * k) * cos(k * 15.0)) * smoothstep(0.0, 0.06, k) * smoothstep(1.0, 0.92, u);
        if (s < 0.03) continue;
        vec2 q = mid(i) + (p - mid(i)) / s;
        float e = shrunk(ltr(i, q), s);
        if (e > d) { d = e; y = q.y; f = float(i); }
    }
    return face(d, y, hue(0.90 - f * 0.07) * 0.4 + vec3(0.6), hue(0.88 - f * 0.07));
}
//@ swing|Swing|Motion|Toybox|SWING|L
vec4 fx_swing(vec2 p, float t) {
    float d = -1.0, y = 0.0, rope = -1.0;
    for (int i = 0; i < uN; i++) {
        vec2 v = vec2(mid(i).x, 1.45);
        vec2 q = v + rot(p - v, 0.30 * sin(t * 2.6179939 - float(i) * 0.7));
        float e = ltr(i, q);
        if (e > d) { d = e; y = q.y; }
        rope = max(rope, min(0.012 - abs(q.x - v.x), min(q.y - 0.5, 1.45 - q.y)));
        rope = max(rope, 0.035 - length(p - v));
    }
    return over(face(d, y, vec3(0.75, 1.0, 0.45), vec3(0.10, 0.62, 0.35)), lay(vec3(0.75, 0.68, 0.55), ink(rope)));
}
//@ drop|Drop in|Motion|Brawlhaus|DROP|L
vec4 fx_drop(vec2 p, float t) {
    float u = fract(t / 2.4), d = -1.0, y = 0.0, dust = 0.0;
    for (int i = 0; i < uN; i++) {
        float w = clamp((u - 0.30 * float(i) / float(uN)) / 0.40, 0.0, 1.0), k = max(u - 0.86, 0.0) / 0.14;
        float h = 2.0 * abs(cos(w * 7.8539816)) * pow(1.0 - w, 1.6) - 2.6 * k * k;
        float e = ltr(i, p - vec2(0.0, h));
        if (e > d) { d = e; y = p.y - h; }
        float a = (w - 0.2) * 2.4;
        if (a > 0.0 && a < 1.0) dust = max(dust, (1.0 - a) * step(-0.06, p.y) * burst(vec2(p.x - mid(i).x, (p.y + 0.04) * 2.0), 0.15 + 0.6 * a, 18.0, 0.10, float(i)));
    }
    return over(face(d, y, vec3(1.0, 0.85, 0.35), vec3(0.95, 0.35, 0.12)), lay(vec3(0.72, 0.68, 0.62), dust * 0.8));
}
//@ slam|Slam|Motion|Uppercut|SLAM
vec4 fx_slam(vec2 p, float t) {
    float u = fract(t / 2.4), s = mix(3.4, 1.0, smoothstep(0.0, 0.16, u)), v = max(u - 0.15, 0.0), hit = step(0.15, u), e = hit * exp(-v * 13.0);
    vec2 c = vec2(uW * 0.5, 0.5);
    vec2 q = c + (p - c - vec2(sin(u * 190.0), cos(u * 230.0)) * 0.09 * e) / s;
    float d = sd(q) * s, al = smoothstep(0.0, 0.10, u) * smoothstep(1.0, 0.92, u);
    vec2 g = vec2((p.x - c.x) / (uW * 0.5), (p.y - c.y) / 0.75);
    float l = length(g), an = floor(atan(g.y, g.x) * 9.0), r = 0.7 + v * 5.0;
    float ln = hit * step(0.45, h21(vec2(an, 3.0))) * smoothstep(r - 0.55, r, l) * step(l, r) * exp(-v * 7.0);
    vec4 z = face(d, q.y, mix(vec3(1.0, 0.95, 0.90), vec3(1.0), e), mix(vec3(0.95, 0.20, 0.18), vec3(1.0), e)) * al;
    return over(z, vec4(vec3(1.0, 0.85, 0.6) * ln, ln * 0.5));
}
//@ ticker|LED ticker|Motion|Jersey Number|TICKER
vec4 fx_ticker(vec2 p, float t) {
    float s = 0.066, sp = uW + 0.7, pg = min(min(p.x + 0.35, uW + 0.35 - p.x), min(p.y + 0.30, 1.30 - p.y));
    vec2 i = floor(p / s);
    vec2 m = (i + vec2(0.5, 0.5)) * s;
    float x = fract((m.x + 0.35) / sp + fract(t / 2.4)) * sp - 0.35, on = step(0.0, sd(vec2(x, m.y)));
    float l = length(p - m) / s, dt = smoothstep(0.46, 0.30, l);
    vec3 c = mix(vec3(0.10, 0.04, 0.02), vec3(1.0, 0.42, 0.06), on) * dt + vec3(1.0, 0.8, 0.4) * on * smoothstep(0.22, 0.0, l) + vec3(0.30, 0.09, 0.01) * on;
    return lay(mix(vec3(0.22, 0.22, 0.25), vec3(0.03, 0.03, 0.035) + c, ink(pg - 0.05)), ink(pg));
}
//@ heartbeat|Heartbeat|Motion|Pebble|HEART
vec4 fx_heartbeat(vec2 p, float t) {
    float u = fract(t / 1.2), b = exp(-sq((u - 0.18) * 11.0)) + 0.7 * exp(-sq((u - 0.42) * 11.0)), s = 1.0 + 0.16 * b;
    vec2 c = vec2(uW * 0.5, 0.5);
    float d = sd(c + (p - c) / s) * s, e = max(u - 0.18, 0.0), r = e * 0.75;
    vec4 z = face(d, p.y, vec3(1.0, 0.45, 0.55), vec3(0.85, 0.02, 0.20));
    float ring = smoothstep(0.035, 0.0, abs(d + r)) * step(0.02, e) * smoothstep(0.75, 0.1, e);
    return lit(z, vec3(1.0, 0.15, 0.30) * (ring * 0.8 + glow(d, 0.12) * (0.25 + 0.5 * b)) * (1.0 - z.w));
}
//@ scramble|Decode|Motion|Hardpoint|DECODE|L
vec4 fx_scramble(vec2 p, float t) {
    float u = fract(t / 2.4), st = floor(u * 24.0 + 0.01), d = -1.0, ok = 0.0, fl = 0.0;
    for (int i = 0; i < uN; i++) {
        float at = 0.12 + 0.55 * float(i) / float(uN), done = step(at, u) * step(u, 0.94);
        int j = i;
        if (done < 0.5) j = int(h21(vec2(float(i) * 3.0 + 1.0, st)) * float(uN) * 0.999);
        float e = ltr(j, vec2(p.x - mid(i).x + mid(j).x, p.y));
        if (e > d) { d = e; ok = done; fl = done * exp(-(u - at) * 16.0); }
    }
    vec3 c = mix(vec3(0.10, 0.75, 0.30) * (0.55 + 0.45 * step(0.5, fract(p.y * 13.0))), vec3(0.88, 1.0, 0.92), ok);
    return lit(lay(c + vec3(fl), ink(d)), vec3(0.10, 0.80, 0.40) * glow(d, 0.08) * (0.25 + 0.4 * ok + fl) * (1.0 - ink(d)));
}

//@ blast|Blast|Explosions|Knockout|BOOM
vec4 fx_blast(vec2 p, float t) {
    float u = fract(t / 2.4), a = max(u - 0.22, 0.0) / 0.60, on = step(0.22, u), k = 1.0 - exp(-a * 3.2);
    vec2 c = vec2(uW * 0.5, 0.42);
    float j = (1.0 - on) * smoothstep(0.02, 0.22, u);
    vec4 s = shards(p - vec2(sin(u * 260.0), cos(u * 310.0)) * 0.035 * j, c, k * 1.5, 0.21, a * a * 1.2);
    float hot = max(j, on * exp(-a * 2.5)), fade = max(1.0 - on, smoothstep(0.95, 0.55, a)), back = smoothstep(0.88, 1.0, u);
    vec3 col = mix(mix(vec3(0.80, 0.18, 0.05), vec3(1.0, 0.70, 0.20), clamp(s.w, 0.0, 1.0)), vec3(1.0, 0.95, 0.75), hot * 0.75);
    vec4 r = over(lay(col, ink(s.x) * fade), lay(vec3(0.10, 0.02, 0.01), ink(s.x + 0.03) * fade));
    vec2 g = vec2((p.x - c.x) / (0.55 + uW * 0.22), p.y - c.y);
    vec4 b = fireball(g, 0.25 + 1.05 * k, a, t) * on;
    float ring = on * smoothstep(0.10, 0.0, abs(length(g) - 0.3 - a * 2.2)) * smoothstep(0.7, 0.0, a);
    r = lit(over(r, b), vec3(1.0, 0.75, 0.4) * ring + vec3(1.0, 0.9, 0.7) * on * exp(-a * 16.0) * smoothstep(1.7, 0.0, length(g)));
    return over(lay(mix(vec3(0.80, 0.18, 0.05), vec3(1.0, 0.70, 0.20), clamp(p.y, 0.0, 1.0)), ink(sd(p)) * back), r);
}
//@ shatter|Shatter|Explosions|Podium|SHATTER
vec4 fx_shatter(vec2 p, float t) {
    float u = fract(t / 2.4), a = max(u - 0.25, 0.0) / 0.65, on = step(0.25, u), back = smoothstep(0.88, 1.0, u);
    vec2 c = vec2(uW * 0.5, 0.5);
    vec4 s = shards(p, c, 0.9 * (1.0 - exp(-a * 3.0)) + 0.02 * on, 0.25, a * a * 1.6);
    float fl = pow(0.5 + 0.5 * sin(s.y * 40.0 + u * 30.0 * on), 4.0), fade = max(1.0 - on, smoothstep(1.0, 0.6, a));
    vec3 col = mix(vec3(0.18, 0.55, 0.80), vec3(0.75, 0.95, 1.0), clamp(s.w * 0.6 + s.y * 0.4, 0.0, 1.0)) + vec3(0.7) * fl * on;
    vec4 r = lay(col, ink(s.x) * fade * (1.0 - 0.25 * on));
    float cr = (1.0 - on) * smoothstep(0.08, 0.22, u) * smoothstep(0.012, 0.0, min(abs(fract((p.x + p.y) * 2.9) - 0.5), abs(fract(p.x * 2.0 - p.y * 3.7) - 0.5)) / 4.0);
    r = lit(r, vec3(0.9) * cr * ink(s.x) + vec3(0.8, 0.95, 1.0) * on * exp(-a * 18.0) * glow(sd(p), 0.2));
    return over(lay(mix(vec3(0.18, 0.55, 0.80), vec3(0.75, 0.95, 1.0), clamp(p.y * 0.6 + 0.2, 0.0, 1.0)), ink(sd(p)) * back), r);
}
//@ letterbombs|Letter bombs|Explosions|Siegeworks|BOMBS|L
vec4 fx_letterbombs(vec2 p, float t) {
    float u = fract(t / 2.4), d = -1.0, y = 0.0, hot = 0.0;
    vec4 b = vec4(0.0);
    for (int i = 0; i < uN; i++) {
        float at = 0.12 + 0.55 * float(i) / float(uN), a = (u - at) / 0.24, w = smoothstep(-0.45, 0.0, a), back = smoothstep(0.90, 0.99, u);
        float s = a < 0.0 ? 1.0 + 0.22 * w : back;
        vec2 m = mid(i);
        if (s > 0.03) {
            vec2 q = m + (p - m - vec2(sin(u * 300.0) * 0.03 * w * step(a, 0.0), 0.0)) / s;
            float e = shrunk(ltr(i, q), s);
            if (e > d) { d = e; y = q.y; hot = a < 0.0 ? w : 0.0; }
        }
        if (a >= 0.0 && a < 1.0) {
            b = over(fireball(p - m, 0.30 + 0.45 * sqrt(a), a, t + float(i)), b);
            b = lit(b, vec3(1.0, 0.75, 0.25) * burst(p - m, 1.1 * sqrt(a), 14.0, 0.05, float(i)) * (1.0 - a));
        }
    }
    return over(b, face(d, y, mix(vec3(0.65, 0.68, 0.75), vec3(1.0, 0.95, 0.6), hot), mix(vec3(0.22, 0.24, 0.30), vec3(1.0, 0.30, 0.05), hot)));
}
//@ fireworks|Fireworks|Explosions|Citadel|HOORAY
vec4 fx_fireworks(vec2 p, float t) {
    float u = fract(t / 2.4), d = sd(p);
    vec3 g = vec3(0.0), amb = vec3(0.0);
    for (int i = 0; i < 7; i++) {
        float f = float(i), w = fract(u + f / 7.0), h = h21(vec2(f, 5.0));
        vec2 c = vec2(uW * (0.02 + 0.96 * fract(f * 0.382 + 0.1)), 0.1 + 1.0 * h);
        vec3 col = hue(f * 0.29 + 0.02) * 0.8 + vec3(0.2);
        float x = clamp((w - 0.18) / 0.6, 0.0, 1.0), br = step(0.18, w) * pow(1.0 - x, 1.4);
        for (int j = 0; j < 4; j++) {
            float r = 0.85 * (1.0 - exp(-4.0 * max(x - 0.035 * float(j), 0.0)));
            g += col * burst(p - c + vec2(0.0, 0.25 * x * x), r, 18.0, 0.075 - 0.012 * float(j), f) * br * (1.0 - 0.20 * float(j)) * 1.8;
        }
        g += (col + vec3(0.5)) * step(0.18, w) * exp(-x * 14.0) * exp(-length(p - c) * 6.0) + col * br * 0.35 * exp(-length(p - c) * 3.5);
        float ry = mix(-0.9, c.y, w / 0.18);
        g += vec3(1.0, 0.8, 0.5) * step(w, 0.18) * smoothstep(0.03, 0.0, abs(p.x - c.x)) * smoothstep(0.35, 0.0, abs(p.y - ry + 0.15));
        amb += col * br * exp(-length(p - c) * 1.6);
    }
    vec4 r = over(lay(vec3(0.20, 0.22, 0.42) + amb * 0.8 + vec3(0.3) * smoothstep(0.025, 0.0, d), ink(d)), lay(vec3(0.02, 0.02, 0.06), ink(d + 0.04) * 0.8));
    return lit(r, g * (1.0 - 0.6 * ink(d + 0.02)));
}
//@ confetti|Confetti|Explosions|Groove Machine|PARTY
vec4 fx_confetti(vec2 p, float t) {
    float u = fract(t / 2.4), a = clamp((u - 0.06) / 0.9, 0.0, 1.0), k = 0.10 + 1.25 * (1.0 - exp(-a * 5.0)), z = 1.0 + 0.30 * exp(-u * 9.0) * cos(u * 40.0) * smoothstep(1.0, 0.8, u);
    vec2 c = vec2(uW * 0.5, 0.45);
    vec4 r = vec4(0.0);
    for (int i = 0; i < 3; i++) {
        float f = float(i), s = 0.17 + 0.05 * f;
        vec2 g = p - c + vec2(0.0, (0.55 + 0.25 * f) * a * a - 0.25 * a);
        vec2 q = g / (k * s) + vec2(f * 13.0, f * 7.0);
        vec2 b = floor(q);
        float h = h21(b), h2 = h21(b + vec2(5.0, 9.0));
        vec2 o = rot((q - b - vec2(0.3 + 0.4 * h, 0.3 + 0.4 * h2)) * (k * s), h * 30.0 + a * 14.0 * (h2 - 0.5));
        float tw = abs(cos(a * 22.0 + h2 * 20.0)), l = length(vec2(g.x / (uW * 0.42 + 0.3), g.y));
        float x = min(0.045 - abs(o.x), 0.028 * (0.15 + 0.85 * tw) - abs(o.y));
        r = over(lay(hue(floor(h * 8.0) / 8.0) * (0.6 + 0.4 * tw) + vec3(0.12), ink(x) * step(0.35, h2) * step(l, 1.05 * k) * step(0.06, u) * smoothstep(1.0, 0.75, a)), r);
    }
    float d = sd(vec2(uW * 0.5, 0.5) + (p - vec2(uW * 0.5, 0.5)) / z) * z;
    return over(face(d, p.y, vec3(1.0), vec3(1.0, 0.80, 0.92)), r);
}
//@ vaporize|Vaporize|Explosions|Strikeforce|VAPORIZE
vec4 fx_vaporize(vec2 p, float t) {
    float u = fract(t / 2.4), x = (u * 1.55 - 0.15) * uW, best = 0.0, s = 0.045;
    vec3 c = vec3(0.0);
    for (int i = 1; i < 12; i++) {
        float k = float(i) / 11.0;
        vec2 q = p - vec2(0.55 * k * k, 0.75 * k * (0.35 + vn(vec2(p.x * 2.5, 3.0 + k * 2.0)) * 0.9 - 0.25));
        vec2 b = floor(q / s);
        vec2 m = (b + vec2(0.5, 0.5)) * s;
        float h = h21(b + vec2(float(i) * 3.0, 1.0)), a = (x - m.x) / 0.95, w = smoothstep(0.16, 0.05, abs(a - k)) * step(0.45 + 0.4 * k, h);
        float v = w * step(0.0, sd(m)) * smoothstep(0.55, 0.30, length(q - m) / s) * (1.0 - k * 0.7);
        if (v > best) { best = v; c = mix(vec3(1.0, 1.0, 0.85), vec3(0.15, 1.0, 0.55), k); }
    }
    float d = sd(p), solid = max(step(x, p.x + 0.05 * (vn(p * 14.0) - 0.5)), smoothstep(0.90, 1.0, u)), edge = exp(-sq((p.x - x) / 0.10));
    vec4 r = over(lay(c, best), lay(mix(vec3(0.08, 0.42, 0.32), vec3(0.55, 0.95, 0.75), clamp(p.y, 0.0, 1.0)) + vec3(0.9, 1.0, 0.7) * edge * step(u, 0.9), ink(d) * solid));
    return lit(r, vec3(0.10, 0.70, 0.35) * glow(d, 0.15) * edge * step(u, 0.9));
}
//@ blackhole|Black hole|Explosions|Hardpoint|COLLAPSE
vec4 fx_blackhole(vec2 p, float t) {
    float u = fract(t / 2.4), k = smoothstep(0.12, 0.66, u) * step(u, 0.72), v = max(u - 0.72, 0.0), bk = step(0.72, u);
    vec2 c = vec2(uW * 0.5, 0.5);
    vec2 g = p - c;
    float r = length(g), z = 1.0 + k * k * 5.0 / (r + 0.12), s = 1.0 - exp(-v * 30.0) * cos(v * 45.0);
    vec2 q = c + rot(g, k * k * 2.6 / (r + 0.35)) * z;
    float d = bk > 0.5 ? sd(c + g / max(s, 0.03)) * s : sd(q) / z;
    float R = 0.34 * smoothstep(0.10, 0.35, u) * smoothstep(0.73, 0.66, u);
    vec3 col = mix(mix(vec3(0.45, 0.30, 0.95), vec3(0.95, 0.88, 1.0), clamp(p.y, 0.0, 1.0)), vec3(1.0, 0.65, 0.25), k * smoothstep(1.4, 0.3, r));
    vec4 z4 = lay(col, ink(d));
    vec2 e = vec2(g.x, g.y * 2.6);
    float an = atan(e.y, e.x), disc = exp(-sq((length(e) - R * 2.1) / (0.02 + R * 0.55))) * (0.6 + 0.4 * sin(an * 3.0 + t * 7.8539816 + length(e) * 9.0));
    z4 = lit(z4, vec3(1.0, 0.55, 0.18) * disc * step(0.01, R) * 1.2);
    if (g.y > 0.0) z4 = over(lay(vec3(0.0), ink(R - r)), z4); else z4 = over(lay(vec3(0.0), ink(R - r) * (1.0 - clamp(disc * 1.5, 0.0, 1.0))), z4);
    z4 = lit(z4, vec3(1.0, 0.85, 0.6) * smoothstep(0.035, 0.0, abs(r - R)) * step(0.02, R));
    return lit(z4, vec3(0.8, 0.7, 1.0) * bk * (exp(-v * 22.0) * exp(-r * 0.8) + smoothstep(0.10, 0.0, abs(r - v * 12.0)) * exp(-v * 9.0)));
}
//@ shockwave|Shockwave|Explosions|Jersey Number|SHOCK
vec4 fx_shockwave(vec2 p, float t) {
    vec2 c = vec2(uW * 0.5, 0.5);
    vec2 g = p - c;
    float l = length(g) + 0.001, m = 0.0, w = 0.0;
    for (int i = 0; i < 2; i++) {
        float u = fract(t / 2.4 + 0.5 * float(i)), b = (l - u * (uW * 0.5 + 1.3)) / 0.17, f = (1.0 - 0.5 * u) * smoothstep(0.0, 0.06, u);
        m += exp(-b * b) * f; w += exp(-sq(b * 2.6 - 0.8)) * f;
    }
    vec2 q = p - g * (0.24 * m / l);
    float d = sd(q), s = 0.03 * m;
    vec3 a = vec3(ink(sd(q - g * (s / l))), ink(d), ink(sd(q + g * (s / l))));
    vec3 col = mix(vec3(0.10, 0.45, 0.95), vec3(0.55, 0.95, 1.0), clamp(q.y + m * 0.6, 0.0, 1.0));
    return lit(vec4(a * col + vec3(0.5) * m * a, max(a.x, max(a.y, a.z))), vec3(0.35, 0.65, 1.0) * w * 0.38 * smoothstep(1.7, 1.2, abs(g.y) + 0.4));
}
//@ splat|Paint splat|Explosions|Bouncy Castle|SPLAT
vec4 fx_splat(vec2 p, float t) {
    float u = fract(t / 2.4), al = smoothstep(1.0, 0.90, u);
    vec4 r = vec4(0.0);
    for (int i = 0; i < 8; i++) {
        float f = float(i), a = clamp((u - 0.07 * f) * 7.0, 0.0, 1.0), R = (0.26 + 0.18 * h21(vec2(f, 1.0))) * (1.0 - sq(1.0 - a)) ;
        vec2 g = p - vec2(uW * (0.06 + 0.88 * fract(f * 0.618 + 0.2)), 0.15 + 0.7 * h21(vec2(f, 8.0)));
        float an = atan(g.y, g.x), l = length(g), n = vn(vec2(cos(an) * 2.6 + f * 9.0, sin(an) * 2.6)), sp = pow(vn(vec2(cos(an) * 6.0 + f * 5.0, sin(an) * 6.0 + 4.0)), 3.0);
        float d = R * (0.65 + 0.6 * n + 1.1 * sp) - l;
        d = max(d, min(0.035 * a - abs(g.x - 0.12 * (n - 0.5) * 0.0 - 0.05), min(-g.y, g.y + R + 0.45 * max(u - 0.07 * f - 0.1, 0.0))));
        vec3 c = hue(f * 0.382 + 0.55) * 0.9 + vec3(0.08);
        if (a <= 0.0) continue;
        r = over(lay(c, burst(g, R * 2.0, 11.0, 0.05, f)), r);
        r = over(lay(c * (0.80 + 0.35 * smoothstep(0.0, 0.09, d)), ink(d)), r);
    }
    float d = sd(p);
    return over(over(lay(vec3(1.0), ink(d)), lay(vec3(0.07, 0.06, 0.10), ink(d + 0.055))), r * al);
}
//@ supernova|Supernova|Explosions|Kingsmark|NOVA
vec4 fx_supernova(vec2 p, float t) {
    float u = fract(t / 2.4), b = smoothstep(0.05, 0.32, u) * smoothstep(0.95, 0.34, u), s = 0.0, a = max(u - 0.32, 0.0);
    vec2 c = vec2(uW * 0.5, 0.5);
    vec2 g = p - c;
    for (int i = 0; i < 24; i++) { float k = float(i) / 24.0; s += smoothstep(-0.02, 0.02, sd(mix(p, c, k * 0.75 * b))) * (1.0 - k); }
    s /= 12.0;
    float d = sd(p), l = length(vec2(g.x / (0.6 + uW * 0.2), g.y));
    vec3 col = ramp3(vec3(0.35, 0.45, 1.0), vec3(1.0, 0.45, 0.85), vec3(1.0, 0.92, 0.7), clamp(b * 1.1 - 0.15 * l, 0.0, 1.0));
    float star = b * (0.025 / (abs(g.y) + 0.02) * exp(-abs(g.x) * 1.1) + 0.02 / (abs(g.x) + 0.02) * exp(-abs(g.y) * 2.2) + 0.5 * exp(-l * 2.6));
    float neb = step(0.001, a) * smoothstep(0.42, 0.0, abs(l - a * 3.2)) * fbm(g * 2.6 + vec2(0.0, 4.0)) * smoothstep(0.62, 0.05, a);
    vec3 o = col * s * b * 1.3 + vec3(1.0, 0.93, 0.85) * star * 0.8 + mix(vec3(0.95, 0.25, 0.55), vec3(0.20, 0.55, 1.0), clamp(l * 0.7, 0.0, 1.0)) * neb * 1.4;
    o += vec3(1.0, 0.9, 1.0) * burst(g, 0.3 + a * 4.0, 26.0, 0.045, 2.0) * step(0.001, a) * smoothstep(0.6, 0.1, a);
    return lit(lay(mix(vec3(0.55, 0.60, 1.0), vec3(1.0), clamp(p.y * 0.6 + b, 0.0, 1.0)), ink(d)), o);
}
//@ crumble|Crumble|Explosions|Ruinstone|CRUMBLE
vec4 fx_crumble(vec2 p, float t) {
    float u = fract(t / 2.4), s = 0.10, best = -1.0, sy = p.y, id = 0.0, fall = 0.0, cx = floor(p.x / s);
    for (int j = -4; j < 14; j++) {
        float h = h21(vec2(cx, float(j) + 20.0)), at = 0.10 + 0.42 * clamp(cx * s / uW, 0.0, 1.0) + 0.03 * float(j) * 0.4 + 0.10 * h, a = max(u - at, 0.0), f = a * a * 22.0;
        float y = p.y + f;
        if (floor(y / s) != float(j)) continue;
        float d = sd(vec2(p.x, y));
        if (d > best) { best = d; sy = y; id = h; fall = f; }
    }
    vec2 q = vec2(p.x, sy);
    vec3 c = mix(vec3(0.52, 0.45, 0.36), vec3(0.88, 0.80, 0.66), clamp(sy, 0.0, 1.0)) * (0.62 + 0.55 * fbm(q * 9.0)) * (0.85 + 0.3 * id);
    c *= 1.0 - 0.5 * smoothstep(0.035, 0.0, best);
    float fx = uW * (u - 0.14) / 0.42, dust = smoothstep(0.55, 0.0, abs(p.x - fx + 0.25)) * smoothstep(0.7, -0.4, p.y) * smoothstep(-0.8, -0.3, p.y) * fbm(p * 3.5 + vec2(0.0, u * 4.0)) * step(0.10, u) * smoothstep(0.85, 0.6, u);
    vec4 r = over(lay(c, ink(best) * smoothstep(-0.75, -0.4, p.y)), lay(vec3(0.62, 0.56, 0.48), clamp(dust * 1.1, 0.0, 0.8)));
    return over(lay(mix(vec3(0.52, 0.45, 0.36), vec3(0.88, 0.80, 0.66), clamp(p.y, 0.0, 1.0)) * (0.62 + 0.55 * fbm(p * 9.0)), ink(sd(p)) * smoothstep(0.88, 1.0, u)), r);
}
//@ balloon|Balloon pop|Explosions|Gumdrop|BALLOON|L
vec4 fx_balloon(vec2 p, float t) {
    float u = fract(t / 2.4), d = -1.0, f = 0.0, e0 = 0.015;
    vec2 g = vec2(0.0, 0.0);
    vec4 b = vec4(0.0);
    for (int i = 0; i < uN; i++) {
        float fi = float(i), at = 0.25 + 0.50 * fract(fi * 0.618 + 0.3), a = (u - at) / 0.16;
        vec3 c = hue(fi * 0.23);
        if (a < 0.0 || u > 0.90) {
            float gr = a < 0.0 ? 0.075 * smoothstep(at - 0.25, at, u) : -0.12 * smoothstep(1.0, 0.92, u);
            vec2 q = p - vec2(0.0, 0.05 * sin(t * 2.6179939 + fi) * step(a, 0.0) * smoothstep(0.0, 0.1, u));
            float e = ltr(i, q) + gr;
            if (e > d) { d = e; f = fi; g = vec2(ltr(i, q + vec2(e0, 0.0)) + gr - e, ltr(i, q + vec2(0.0, e0)) + gr - e) * (1.0 / e0); }
        } else if (a < 1.0) {
            float R = 0.25 + 0.55 * sqrt(a);
            b = over(lay(c, burst(p - mid(i), R, 13.0, 0.075, fi) * (1.0 - a)), b);
            b = lit(b, vec3(0.8) * smoothstep(0.05, 0.0, abs(length(p - mid(i)) - R * 1.1)) * (1.0 - a) * (1.0 - a));
        }
    }
    float k = clamp(1.0 - d / 0.16, 0.0, 1.0);
    vec3 n = normalize(vec3(-g.x * k, -g.y * k, 0.8)), c = hue(f * 0.23) * (0.62 + 0.45 * n.y) + vec3(0.10);
    c += vec3(0.95) * smoothstep(0.55, 0.8, spec(n, vec3(-0.5, 0.8, 0.7), 14.0));
    return over(b, lay(c, ink(d)));
}

//@ sunset|Sunset|Colors|Kingsmark|SUNSET
vec4 fx_sunset(vec2 p, float t) {
    float y = clamp(p.y + 0.10 * sin(p.x * 1.6 + t * 2.6179939), 0.0, 1.0) * 3.0;
    vec3 c = mix(vec3(0.24, 0.10, 0.45), vec3(0.88, 0.18, 0.48), smoothstep(0.0, 1.0, y));
    c = mix(mix(c, vec3(1.0, 0.48, 0.25), smoothstep(1.0, 2.0, y)), vec3(1.0, 0.86, 0.45), smoothstep(2.0, 3.0, y));
    float d = sd(p);
    return lit(lay(c + vec3(0.3) * smoothstep(0.02, 0.0, d), ink(d)), vec3(0.75, 0.22, 0.30) * glow(d, 0.13) * 0.55 * (1.0 - ink(d)));
}
//@ colorcycle|Color cycle|Colors|Podium|COLORS
vec4 fx_colorcycle(vec2 p, float t) {
    float d = sd(p);
    vec3 c = hue(p.x * 0.16 + p.y * 0.15 - t / 2.4);
    return over(lay(c * 0.85 + vec3(0.15) + vec3(0.25) * nrm(p, 0.05).y, ink(d)), lay(c * 0.28, ink(d + 0.05)));
}
//@ tiedye|Tie-dye|Colors|Groove Machine|TIE DYE
vec4 fx_tiedye(vec2 p, float t) {
    vec2 g = p - vec2(uW * 0.5, 0.5);
    float d = sd(p), l = length(g), n = fbm(p * 5.0), a = atan(g.y, g.x) / 6.2831853;
    float s = fract(a * 2.0 + l * 0.75 + n * 0.30 - t / 2.4), w = smoothstep(0.55, 0.85, vn(vec2(a * 25.0 + l * 12.0, l * 5.0)));
    vec3 c = mix(hue(floor(s * 6.0) / 6.0 + smoothstep(0.6, 1.0, fract(s * 6.0)) / 6.0), vec3(1.0, 0.98, 0.92), w * 0.6 + 0.08);
    return over(lay(c, ink(d)), lay(vec3(1.0, 0.98, 0.92), ink(d + 0.045)));
}
//@ camo|Camo|Colors|Hardpoint|CAMO
vec4 fx_camo(vec2 p, float t) {
    float d = sd(p), s = 0.12 * sin(t * 2.6179939);
    vec3 c = vec3(0.42, 0.45, 0.26);
    c = mix(c, vec3(0.62, 0.56, 0.37), smoothstep(0.52, 0.54, fbm(p * 2.6 + vec2(s, 3.0))));
    c = mix(c, vec3(0.22, 0.29, 0.15), smoothstep(0.54, 0.56, fbm(p * 2.9 + vec2(9.0, s))));
    c = mix(c, vec3(0.13, 0.12, 0.09), smoothstep(0.59, 0.61, fbm(p * 3.1 + vec2(4.0 - s, 17.0))));
    return over(lay(c * (0.92 + 0.35 * nrm(p, 0.04).y), ink(d)), lay(vec3(0.05, 0.05, 0.03), ink(d + 0.03)));
}
//@ heatmap|Thermal|Colors|Jersey Number|THERMAL
vec4 fx_heatmap(vec2 p, float t) {
    float d = sd(p), h = clamp(0.36 + d * 3.4 + 0.55 * (fbm(p * 2.2 + vec2(cos(t * 2.6179939), sin(t * 2.6179939)) * 0.5) - 0.5), 0.0, 1.0) * 4.0;
    vec3 c = mix(vec3(0.05, 0.02, 0.30), vec3(0.45, 0.05, 0.62), smoothstep(0.0, 1.0, h));
    c = mix(mix(mix(c, vec3(0.95, 0.25, 0.22), smoothstep(1.0, 2.0, h)), vec3(1.0, 0.75, 0.10), smoothstep(2.0, 3.0, h)), vec3(1.0, 1.0, 0.90), smoothstep(3.0, 4.0, h));
    return over(lay(c, ink(d)), lay(c, glow(d, 0.11) * 0.75));
}
//@ oilslick|Oil slick|Colors|Uppercut|OIL SLICK
vec4 fx_oilslick(vec2 p, float t) {
    vec2 w = vec2(cos(t * 2.6179939), sin(t * 2.6179939)) * 0.18;
    float d = sd(p), a = fbm(p * 1.8 + w), b = fbm(p * 2.4 + vec2(a * 2.5, a * 1.7) - w);
    vec3 n = nrm(p, 0.08), c = hue(b * 2.6 + a + n.y * 0.25) * 0.62 + vec3(0.10, 0.06, 0.18);
    c = c * (0.55 + 0.75 * smoothstep(0.25, 0.75, b)) + vec3(0.9) * spec(n, vec3(-0.5, 0.9, 0.5), 22.0);
    return over(lay(c, ink(d)), lay(vec3(0.02, 0.02, 0.05), ink(d + 0.04)));
}
//@ disco|Disco|Colors|Strikeforce|DISCO
vec4 fx_disco(vec2 p, float t) {
    float s = 0.082, st = floor(fract(t / 2.4) * 8.0 + 0.01), d = sd(p);
    vec2 i = floor(p / s);
    vec2 f = p / s - i;
    float h = h21(i + vec2(st * 5.0, 0.0)), e = min(min(f.x, 1.0 - f.x), min(f.y, 1.0 - f.y)), hi = step(0.86, h21(i + vec2(1.0, st * 3.0)));
    vec3 c = (hue(floor(h * 7.0) / 7.0 + i.x * 0.02) * 0.85 + vec3(0.12)) * (0.45 + 0.65 * h21(i + vec2(8.0, st))) + vec3(0.8) * hi + vec3(0.15) * (f.y - f.x);
    vec4 r = over(lay(c * smoothstep(0.0, 0.12, e), ink(d)), lay(vec3(0.75, 0.78, 0.90), ink(d + 0.035)));
    return lit(r, hue(p.x * 0.2 + st / 8.0) * glow(d, 0.20) * 0.45 * (1.0 - r.w));
}
//@ rgbedge|RGB edge|Colors|Strikeforce|RGB MODE
vec4 fx_rgbedge(vec2 p, float t) {
    float d = sd(p), l = abs(d - 0.01);
    vec3 c = hue(p.x * 0.14 - p.y * 0.12 - t / 2.4);
    return lit(lay(vec3(0.05, 0.05, 0.07) + vec3(0.06) * p.y, ink(d)), c * (smoothstep(0.022, 0.008, l) + 0.75 * exp(-l / 0.045) + 0.30 * exp(-l / 0.17)));
}
//@ police|Police lights|Colors|Jersey Number|POLICE
vec4 fx_police(vec2 p, float t) {
    float u = fract(t / 2.4) * 2.0, k = step(0.5, fract(u)), w = fract(fract(u) * 2.0), bl = smoothstep(0.0, 0.35, w) * smoothstep(1.0, 0.55, w), x = smoothstep(uW * 0.30, uW * 0.70, p.x), d = sd(p);
    vec3 rd = vec3(1.0, 0.06, 0.10), bu = vec3(0.10, 0.28, 1.0);
    vec3 c = rd * (1.0 - x) * (0.14 + 0.95 * bl * (1.0 - k)) + bu * x * (0.14 + 0.95 * bl * k);
    vec4 r = over(lay(vec3(0.62) * (0.35 + 0.2 * p.y) + c + c * 0.6, ink(d)), lay(vec3(0.02), ink(d + 0.04)));
    return lit(r, c * (glow(d, 0.10) * 0.7 + glow(d, 0.35) * 0.45) * (1.0 - r.w));
}
//@ cottoncandy|Cotton candy|Colors|Cloudhop|COTTON
vec4 fx_cottoncandy(vec2 p, float t) {
    vec2 w = vec2(cos(t * 2.6179939), sin(t * 2.6179939)) * 0.10;
    float n = fbm(p * 5.0 + w), f = fbm(p * 13.0 - w), d = sd(p) + 0.03 + 0.12 * (n - 0.5) + 0.07 * (f - 0.5);
    vec3 c = mix(vec3(1.0, 0.60, 0.80), vec3(0.55, 0.80, 1.0), smoothstep(0.25, 0.75, 0.5 + 0.5 * sin(p.x * 2.1 + p.y * 2.0 + n * 3.0 - t * 2.6179939)));
    c = mix(c * 0.86, vec3(1.0, 0.97, 1.0), clamp(f * 1.1 - 0.35 + 0.35 * p.y, 0.0, 0.8));
    return lay(c, smoothstep(-0.045, 0.030, d));
}
//@ watercolor|Watercolor|Colors|Cozy Kitchen|PAINTED
vec4 fx_watercolor(vec2 p, float t) {
    float u = fract(t / 2.4), wet = smoothstep(0.0, 0.55, u) * smoothstep(1.0, 0.9, u), n = fbm(p * 6.0), m = fbm(p * 1.7 + vec2(3.0, 0.0));
    float d = sd(p) + (n - 0.5) * 0.09 - 0.10 * (1.0 - wet) + 0.02, pg = min(min(p.x + 0.4, uW + 0.4 - p.x), min(p.y + 0.42, 1.42 - p.y)) - 0.03 * vn(p * 9.0);
    vec3 c = ramp3(vec3(0.10, 0.35, 0.75), vec3(0.55, 0.15, 0.60), vec3(0.95, 0.35, 0.25), clamp(p.x / uW + (m - 0.5) * 0.9, 0.0, 1.0));
    float a = ink(d) * (0.50 + 0.30 * n + 0.35 * smoothstep(0.035, 0.0, d)) + 0.16 * smoothstep(-0.22 * wet - 0.01, 0.0, d + (m - 0.5) * 0.2) * (1.0 - ink(d));
    vec3 paper = vec3(0.96, 0.94, 0.89) * (0.94 + 0.08 * vn(p * 60.0));
    return lay(mix(paper, c, clamp(a * smoothstep(0.0, 0.2, wet), 0.0, 0.95)), ink(pg));
}
//@ paintbox|Paint box|Colors|Toybox|PALETTE|L
vec4 fx_paintbox(vec2 p, float t) {
    float u = fract(t / 2.4) * 6.0, d = -1.0, f = 0.0;
    for (int i = 0; i < uN; i++) { float e = ltr(i, p); if (e > d) { d = e; f = float(i); } }
    float st = floor(u + 0.001), k = fract(u + 0.001), lv = smoothstep(0.0, 0.6, k) * 1.3 - 0.1 + 0.04 * sin(p.x * 14.0 + u * 9.0);
    float q = p.y < lv ? st + 1.0 : st;
    vec3 c = hue(fract((f + q) / 6.0) + 0.02) * 0.82 + vec3(0.14);
    return over(lay(c + vec3(0.35) * smoothstep(0.03, 0.0, abs(p.y - lv)) * step(lv, 1.05), ink(d)), lay(vec3(0.98), ink(d + 0.05)));
}

//@ bluefire|Blue fire|More fire|Knockout|BLUE FIRE
vec4 fx_bluefire(vec2 p, float t) {
    vec3 f = flame(p, t);
    float a = clamp(f.x * 1.7 - 0.12, 0.0, 1.0), d = f.z;
    vec4 c = vec4(vec3(clamp(f.x * 2.2 - 1.3, 0.0, 1.0), clamp(f.x * 1.9 - 0.45, 0.0, 1.0), clamp(f.x * 2.6, 0.0, 1.0)) * a, a * 0.7);
    vec3 b = ramp3(vec3(0.92, 1.0, 1.0), vec3(0.20, 0.70, 1.0), vec3(0.05, 0.16, 0.70), clamp(p.y + (f.y - 0.5) * 0.9, 0.0, 1.0));
    return lit(over(lay(b, ink(d)), c), vec3(0.02, 0.18, 0.55) * glow(d, 0.14) * (1.0 - ink(d)) * 0.8);
}
//@ witchfire|Witch fire|More fire|Runecarver|HEX
vec4 fx_witchfire(vec2 p, float t) {
    vec3 f = flame(p + vec2(0.05 * sin(p.y * 7.0 + t * 4.0), 0.0), t * 0.8);
    float a = clamp(f.x * 1.7 - 0.12, 0.0, 1.0), d = f.z;
    vec4 c = vec4(vec3(clamp(f.x * 2.0 - 0.9, 0.0, 1.0), clamp(f.x * 2.3, 0.0, 1.0), clamp(f.x * 1.2 - 0.35, 0.0, 1.0)) * a, a * 0.7);
    vec3 b = mix(vec3(0.10, 0.20, 0.05), vec3(0.75, 1.0, 0.35), smoothstep(0.25, 0.75, f.y)) + vec3(0.5, 1.0, 0.3) * smoothstep(0.03, 0.0, d);
    return lit(over(lay(b, ink(d)), c), vec3(0.12, 0.50, 0.05) * glow(d, 0.16) * (1.0 - ink(d)) * 0.8);
}
//@ shadowflame|Shadow flame|More fire|Nightcrawl|DOOM
vec4 fx_shadowflame(vec2 p, float t) {
    vec3 f = flame(p, t);
    float a = clamp(f.x * 2.2 - 0.15, 0.0, 1.0), d = f.z, rim = smoothstep(0.0, 0.25, a) * smoothstep(0.75, 0.25, a);
    vec4 c = over(vec4(vec3(0.85, 0.12, 0.75) * rim, 0.0), lay(vec3(0.05, 0.0, 0.08), a));
    vec4 r = over(lay(vec3(0.03, 0.0, 0.05) + vec3(0.60, 0.05, 0.50) * smoothstep(0.55, 0.85, f.y), ink(d)), c);
    return lit(r, vec3(1.0, 0.25, 0.85) * smoothstep(0.022, 0.0, abs(d - 0.005)) + vec3(0.35, 0.03, 0.35) * glow(d, 0.2) * (1.0 - r.w));
}
//@ dragonfire|Dragon breath|More fire|Citadel|DRAGON
vec4 fx_dragonfire(vec2 p, float t) {
    float u = fract(t / 2.4), x = u * 1.9 * (uW + 1.0) - 0.8, back = x - 0.95 * (uW + 1.0), d = sd(p);
    float n = fbm(vec2(p.x * 1.7 - t * 6.0, p.y * 3.2)), m = vn(vec2(p.x * 4.0 - t * 11.0, p.y * 7.0));
    float jet = smoothstep(x, x - 0.7, p.x) * smoothstep(back - 0.2, back + 0.7, p.x), w = 0.16 + 0.20 * clamp((p.x + 0.8) / uW, 0.0, 1.3) + 0.28 * n;
    float h = jet * clamp(1.15 - abs(p.y - 0.5) / (w * 1.35), 0.0, 1.0) * (0.45 + 0.9 * m * (0.4 + n)), al = clamp(h * 2.2 - 0.15, 0.0, 1.0);
    float hot = smoothstep(x + 0.1, x - 0.5, p.x) * smoothstep(1.0, 0.45, u);
    vec3 c = mix(vec3(0.24, 0.24, 0.28) + vec3(0.18) * p.y, heatRamp(0.55 + 0.6 * n), hot) + vec3(1.0, 0.45, 0.08) * smoothstep(0.03, 0.0, d) * hot;
    vec4 r = over(lay(c, ink(d)), vec4(heatRamp(h * 1.25) * al, al * 0.8));
    return lit(r, heatRamp(h * 1.1) * al * 0.30 * ink(d) + vec3(0.55, 0.14, 0.02) * glow(d, 0.10) * hot * (1.0 - r.w));
}
//@ inferno|Inferno|More fire|Siegeworks|INFERNO
vec4 fx_inferno(vec2 p, float t) {
    float n = fbm(vec2(p.x * 1.9, p.y * 1.5 - t * 1.9)), m = fbm(vec2(p.x * 4.5 + n, p.y * 2.8 - t * 3.2)), d = sd(p);
    float side = smoothstep(-0.75, 0.15, p.x) * smoothstep(uW + 0.75, uW - 0.15, p.x);
    float h = clamp((1.10 - max(p.y, 0.0) * 0.62) * (0.18 + 2.4 * n * m) * side, 0.0, 1.3) * smoothstep(-0.62, 0.15, p.y + 0.35 * (m - 0.5)), a = clamp(h * 2.3 - 0.35, 0.0, 1.0);
    vec4 bg = vec4(heatRamp(h * 1.05) * a, a * 0.85);
    vec3 c = vec3(0.05, 0.015, 0.01) + vec3(1.0, 0.42, 0.06) * smoothstep(0.045, 0.0, d) * (0.6 + 0.7 * m);
    return over(lay(c, ink(d)), bg);
}
//@ burnaway|Burn away|More fire|Kingsmark|BURNED
vec4 fx_burnaway(vec2 p, float t) {
    float u = fract(t / 2.4), th = fbm(p * 3.6) * 0.62 + 0.38 * clamp(p.x / uW, 0.0, 1.0) + 0.05 * vn(p * 22.0), e = th - (u * 1.05 - 0.02), d = sd(p), bk = smoothstep(0.92, 1.0, u);
    vec3 ppr = mix(vec3(0.80, 0.68, 0.46), vec3(0.98, 0.92, 0.76), clamp(p.y, 0.0, 1.0)) * (0.88 + 0.2 * vn(p * 24.0));
    vec3 c = mix(ppr, vec3(0.07, 0.03, 0.02), smoothstep(0.13, 0.045, e)) + vec3(1.0, 0.45, 0.06) * smoothstep(0.035, 0.0, e) * 1.2 + vec3(0.5, 0.5, 0.2) * smoothstep(0.012, 0.0, e);
    vec4 r = lay(c, ink(d) * step(0.0, e));
    float h = 0.0;
    for (int i = 0; i < 16; i++) {
        float k = float(i) / 15.0;
        vec2 q = p - vec2((vn(vec2(p.x * 5.0, p.y * 3.0 - t * 3.0)) - 0.5) * 0.35 * k, k * 0.46);
        float ee = fbm(q * 3.6) * 0.62 + 0.38 * clamp(q.x / uW, 0.0, 1.0) + 0.025 - (u * 1.05 - 0.02);
        h = max(h, smoothstep(-0.03, 0.03, sd(q)) * smoothstep(0.17, 0.03, abs(ee)) * (1.0 - k));
    }
    h *= 0.45 + 0.9 * vn(vec2(p.x * 9.0, p.y * 5.0 - t * 5.0));
    r = over(vec4(heatRamp(h * 1.2) * clamp(h * 2.0, 0.0, 1.0), clamp(h * 1.2, 0.0, 0.8)), r) * (1.0 - bk);
    return over(lay(ppr, ink(d) * bk), r);
}
//@ embers|Embers|More fire|Dwarfhold|EMBERS
vec4 fx_embers(vec2 p, float t) {
    float d = sd(p), n = fbm(p * 6.0), g = smoothstep(0.42, 0.72, fbm(p * 5.0 + vec2(4.0, -t * 0.35)) + 0.08 * sin(t * 2.6179939 + p.x * 3.0));
    vec3 c = vec3(0.13, 0.11, 0.11) * (0.5 + n) + heatRamp(g * 0.85) * g;
    c += vec3(1.0, 0.42, 0.08) * smoothstep(0.032, 0.0, d) * (0.6 + 0.6 * n);
    vec4 r = lit(lay(c, ink(d)), vec3(0.45, 0.11, 0.02) * glow(d, 0.09) * (1.0 - ink(d)) * (0.4 + 0.3 * n));
    for (int i = 0; i < 4; i++) {
        float f = float(i), z = 2.6 + f * 1.3;
        vec2 q = vec2(p.x * z + 0.45 * sin(p.y * 2.6 + t * 1.7 + f * 2.0), p.y * z - t * (1.7 + 0.5 * f));
        q.y += 7.0 * h21(vec2(floor(q.x), f + 2.0));
        vec2 b = floor(q);
        float h = h21(b + vec2(f * 17.0, 0.0)), l = length(q - b - vec2(0.25 + 0.5 * h, 0.5)) / z, up = smoothstep(1.7, 0.2, p.y) * smoothstep(-0.5, 0.0, p.y) * smoothstep(-0.7, 0.0, p.x) * smoothstep(uW + 0.7, uW, p.x);
        r = lit(r, (vec3(1.0, 0.80, 0.35) * smoothstep(0.022, 0.006, l) + vec3(0.9, 0.25, 0.03) * exp(-l / 0.022) * 0.7) * step(0.55, h) * up * (0.6 + 0.4 * sin(t * 9.0 + h * 40.0)) * smoothstep(0.24, 0.1, l * z * 0.5));
    }
    return r;
}
//@ fireballs|Fireballs|More fire|Uppercut|FIREBALL
vec4 fx_fireballs(vec2 p, float t) {
    float d = sd(p), light = 0.0, fr = 0.0, bk = 0.0;
    for (int j = 0; j < 2; j++) for (int i = 0; i < 28; i++) {
        float k = float(i) / 28.0, a = t * 2.6179939 + 3.1415927 * float(j) - k * 1.0;
        vec2 c = vec2(uW * 0.5 + (uW * 0.5 + 0.22) * cos(a), 0.5 + 0.62 * sin(a) + 0.18 * k * vn(vec2(k * 9.0, t * 6.0)));
        float l = length(p - c), r = 0.24 * (1.0 - k) + 0.04, v = smoothstep(r * 1.5, r * 0.2, l) * (1.0 - 0.75 * k) * (0.65 + 0.6 * vn(p * 11.0 - vec2(0.0, t * 7.0)));
        if (sin(a) < 0.0) fr = max(fr, v); else bk = max(bk, v);
        if (i == 0) light += exp(-l * 1.7);
    }
    vec4 r = vec4(heatRamp(bk * 1.2) * clamp(bk * 2.0, 0.0, 1.0), clamp(bk * 1.4, 0.0, 1.0));
    r = over(face(d, p.y, vec3(0.55, 0.20, 0.10) + vec3(1.0, 0.62, 0.22) * light, vec3(0.28, 0.05, 0.04) + vec3(1.0, 0.35, 0.05) * light), r);
    return over(vec4(heatRamp(fr * 1.2) * clamp(fr * 2.0, 0.0, 1.0), clamp(fr * 1.4, 0.0, 1.0)), r);
}
//@ candles|Candles|More fire|Pebble|WISH|L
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
//@ sparkler|Sparkler|More fire|Pebble|SPARKLE
vec4 fx_sparkler(vec2 p, float t) {
    float u = fract(t / 2.4), x = u * 1.35 * uW - 0.05, d = sd(p), a = clamp((x - p.x) / (uW * 0.9), 0.0, 1.0), on = step(p.x, x), st = floor(u * 24.0 + 0.01), al = smoothstep(1.0, 0.88, u);
    float n = h21(floor(p * 48.0) + vec2(st * 3.0, st)), l = abs(d - 0.03);
    vec3 c = mix(vec3(1.0, 0.95, 0.80), vec3(1.0, 0.55, 0.12), a);
    float ln = smoothstep(0.035, 0.005, l) * (0.55 + 0.45 * n) + 0.55 * exp(-l / 0.05) + step(0.965, n) * smoothstep(-0.16, 0.0, d);
    vec4 r = vec4(c * ln * on * al, 0.0);
    float cy = 0.5;
    for (int i = 0; i < 12; i++) if (sd(vec2(x, 0.5 + 0.42 * sin(x * 9.0) * (1.0 - float(i) / 12.0))) > 0.0) { cy = 0.5 + 0.42 * sin(x * 9.0) * (1.0 - float(i) / 12.0); break; }
    vec2 g = p - vec2(x, cy);
    float live = step(x, uW + 0.05), sp = 0.0;
    for (int i = 0; i < 4; i++) sp += burst(g, 0.12 + 0.17 * float(i), 17.0, 0.026, st * 4.0 + float(i)) * (1.0 - 0.2 * float(i));
    float an = atan(g.y, g.x) * 2.7056, ray = step(0.55, h21(vec2(floor(an), st))) * smoothstep(0.22, 0.0, abs(fract(an) - 0.5)) * smoothstep(0.55, 0.05, length(g));
    return lit(r, (vec3(1.0, 0.85, 0.5) * (sp + ray * 0.8) + vec3(1.0, 0.95, 0.85) * (0.035 / (length(g) + 0.03) * smoothstep(0.8, 0.1, length(g)))) * live);
}
//@ hotiron|Hot iron|More fire|Siegeworks|FORGED
vec4 fx_hotiron(vec2 p, float t) {
    float T = 0.5 - 0.5 * cos(t * 2.6179939), d = sd(p), n = fbm(p * 5.0), h = clamp(T * 1.25 + (n - 0.5) * 0.5 - 0.12 + 0.12 * smoothstep(0.0, 0.1, d), 0.0, 1.15);
    vec3 b = nrm(p, 0.05), m = vec3(0.24, 0.25, 0.28) * (0.65 + 0.7 * vn(p * 18.0)) * (0.85 + 0.6 * b.y) + vec3(0.35) * spec(b, vec3(-0.5, 0.9, 0.5), 9.0);
    float sc = smoothstep(0.58, 0.66, vn(p * 9.0 + vec2(7.0, 2.0)));
    vec3 c = m * (1.0 - 0.7 * T) + heatRamp(h * (1.0 - 0.35 * sc)) * smoothstep(0.05, 0.4, h);
    return lit(over(lay(c, ink(d)), lay(vec3(0.05, 0.03, 0.03), ink(d + 0.025))), vec3(0.95, 0.28, 0.04) * (glow(d, 0.08) + 0.5 * glow(d, 0.3)) * T * T * 0.8 * (1.0 - ink(d + 0.02)));
}
//@ ringfire|Ring of fire|More fire|Brawlhaus|RING
vec4 fx_ringfire(vec2 p, float t) {
    vec2 g = p - vec2(uW * 0.5, 0.45);
    float A = uW * 0.5 + 0.34, B = 0.80, l = length(vec2(g.x / A, g.y / B)), h = 0.0, d = sd(p);
    float n = fbm(vec2(p.x * 3.0, p.y * 2.4 - t * 2.2)), m = vn(vec2(p.x * 7.0, p.y * 4.0 - t * 4.5));
    for (int i = 0; i < 8; i++) {
        float k = float(i) / 7.0;
        vec2 q = g - vec2((n - 0.5) * 0.35 * k, 0.36 * k);
        float e = (length(vec2(q.x / A, q.y / B)) - 1.0) * B;
        h = max(h, smoothstep(0.11, 0.0, abs(e)) * (1.0 - k) * (0.45 + 1.0 * m * (0.5 + n)));
    }
    float a = clamp(h * 1.9 - 0.10, 0.0, 1.0);
    vec4 bg = lit(vec4(heatRamp(h * 1.05) * a, a * 0.8), vec3(0.30, 0.07, 0.01) * smoothstep(0.2, 1.0, l) * smoothstep(1.35, 1.0, l));
    return over(face(d, p.y, vec3(1.0, 0.88, 0.45), vec3(0.95, 0.30, 0.05)), bg);
}

//@ rain|Rain|Weather and nature|Common Ground|RAINY
vec4 fx_rain(vec2 p, float t) {
    float d = sd(p), z = zone(p, 0.45);
    vec3 c = mix(vec3(0.20, 0.30, 0.42), vec3(0.55, 0.68, 0.80), clamp(p.y, 0.0, 1.0)) + vec3(0.7) * gloss(p, 0.09);
    vec4 r = plain(d, c, vec3(0.06, 0.09, 0.14), 0.035);
    for (int i = 0; i < 3; i++) {
        float k = float(i);
        vec3 f = flake(vec2((p.x + p.y * 0.12) * 4.0, p.y), 1.4 + 0.5 * k, vec2(k * 0.3, -t * (4.0 + k)), k + 2.0);
        r = lit(r, vec3(0.55, 0.70, 0.85) * step(0.45, f.z) * smoothstep(0.07, 0.0, abs(f.x)) * smoothstep(0.35, 0.0, abs(f.y)) * z * (0.8 - 0.5 * ink(d)));
    }
    float cx = floor(p.x * 9.0), a = fract(t * 1.25 + h21(vec2(cx, 4.0))), x = (fract(p.x * 9.0) - 0.5) / 9.0;
    float top = smoothstep(0.0, 0.02, sd(p - vec2(0.0, 0.05 + 0.10 * a * (1.0 - a) * 4.0))) * step(d, 0.0);
    return lit(r, vec3(0.75, 0.88, 1.0) * top * smoothstep(0.014, 0.004, abs(abs(x) - 0.05 * a)) * (1.0 - a));
}
//@ fog|Fog|Weather and nature|Second Edition|Foggy
vec4 fx_fog(vec2 p, float t) {
    float d = sd(p), n = fbm(vec2(p.x * 1.3 - t * 0.35, p.y * 2.6)), m = fbm(vec2(p.x * 2.4 + t * 0.22, p.y * 4.0 + 5.0));
    float a = clamp((n * 0.75 + m * 0.5 - 0.30) * 1.9 - max(p.y - 0.35, 0.0) * 1.1, 0.0, 0.92) * zone(p, 0.5);
    vec4 r = lay(mix(vec3(0.75, 0.80, 0.86), vec3(0.95, 0.96, 0.98), p.y), ink(d) * 0.95);
    return over(lay(mix(vec3(0.38, 0.43, 0.50), vec3(0.66, 0.70, 0.76), m), a), r);
}
//@ autumn|Autumn leaves|Weather and nature|Old Orchard|Autumn
vec4 fx_autumn(vec2 p, float t) {
    float d = sd(p);
    vec3 c = ramp3(vec3(0.52, 0.12, 0.05), vec3(0.88, 0.40, 0.08), vec3(1.0, 0.78, 0.25), clamp(p.y + 0.5 * (fbm(p * 3.0) - 0.5), 0.0, 1.0));
    vec4 r = plain(d, c, vec3(0.20, 0.06, 0.03), 0.035);
    for (int i = 0; i < 3; i++) {
        float k = float(i), z = 2.0 + 0.5 * k;
        vec3 f = flake(p + vec2(0.12 * sin(t * 2.0 + p.y * 3.0 + k), 0.0), z, vec2(-t * 0.35, -t * (0.9 + 0.2 * k)), k + 3.0);
        vec2 o = rot(vec2(f.x, f.y), t * 2.0 + f.z * 40.0) / z;
        float s = 0.085 * cos(clamp(o.x / 0.11, -1.0, 1.0) * 1.5707963) * (0.75 + 0.25 * abs(sin(o.x * 90.0))) - abs(o.y), on = step(0.55, f.z) * zone(p, 0.4);
        vec3 lc = mix(ramp3(vec3(0.75, 0.15, 0.05), vec3(0.95, 0.50, 0.08), vec3(0.95, 0.80, 0.20), fract(f.z * 17.0)), vec3(0.35, 0.10, 0.03), smoothstep(0.010, 0.002, abs(o.y)) * 0.6);
        r = over(lay(lc, ink(s) * step(abs(o.x), 0.11) * on), r);
    }
    return r;
}
//@ blossom|Cherry blossom|Weather and nature|Silk Thread|Blossom
vec4 fx_blossom(vec2 p, float t) {
    float d = sd(p);
    vec4 r = lit(lay(mix(vec3(0.95, 0.45, 0.62), vec3(1.0, 0.92, 0.95), clamp(p.y, 0.0, 1.0)), ink(d + 0.01)), vec3(0.45, 0.12, 0.22) * glow(d, 0.12) * (1.0 - ink(d)) * 0.7);
    for (int i = 0; i < 4; i++) {
        float k = float(i), z = 2.4 + 0.7 * k;
        vec3 f = flake(p + vec2(0.10 * sin(t * 1.7 + p.y * 2.5 + k * 2.0), 0.0), z, vec2(t * 0.7, -t * (0.6 + 0.2 * k)), k + 8.0);
        vec2 o = rot(vec2(f.x, f.y), t * 1.6 + f.z * 50.0) / z;
        float s = 0.050 - length(vec2(o.x * (1.3 + 0.9 * abs(sin(t * 2.6 + f.z * 20.0))), o.y)) - 0.35 * max(o.y - 0.028 + abs(o.x), 0.0);
        r = over(lay(mix(vec3(1.0, 0.62, 0.76), vec3(1.0, 0.90, 0.94), clamp(o.y * 14.0 + 0.5, 0.0, 1.0)), ink(s) * step(0.50, f.z) * zone(p, 0.4)), r);
    }
    return r;
}
//@ grass|Grass|Weather and nature|Plainspoken|MEADOW
vec4 fx_grass(vec2 p, float t) {
    float d = sd(p), n = fbm(p * 6.0);
    vec4 r = plain(d, mix(vec3(0.30, 0.17, 0.08), vec3(0.45, 0.28, 0.14), n) * (0.7 + 0.5 * h21(floor(p * 40.0))), vec3(0.10, 0.05, 0.02), 0.02);
    float w = 0.034, best = 0.0, tone = 0.0;
    for (int j = -2; j <= 2; j++) for (int s = 0; s < 2; s++) {
        float c = floor(p.x / w) + float(j), h = h21(vec2(c, 5.0 + float(s))), x = (c + h) * w, len = 0.12 + 0.13 * h21(vec2(c, 9.0 + float(s)));
        for (int k = 0; k < 9; k++) {
            float b = p.y - float(k) * 0.035;
            if (sd(vec2(x, b)) > 0.0 && sd(vec2(x, b + 0.045)) < 0.012) {
                float v = clamp((p.y - b + 0.05) / len, 0.0, 1.0), lean = (h - 0.5) * 0.10 + 0.035 * sin(t * 2.6179939 + x * 3.0);
                float g = step(0.0, p.y - b + 0.05) * step(p.y - b + 0.05, len) * ink(0.016 * (1.0 - v) - abs(p.x - x - lean * v * v));
                if (g > best) { best = g; tone = 0.35 + 0.45 * v + 0.35 * (h - 0.5); }
                break;
            }
        }
    }
    float up = smoothstep(0.045, 0.0, sd(p) - sd(p + vec2(0.0, 0.05)) - 0.0) * 0.0;
    r = over(lay(vec3(0.25, 0.55, 0.12), up), r);
    return over(lay(mix(vec3(0.07, 0.30, 0.05), vec3(0.62, 0.90, 0.25), tone), best), r);
}
//@ vines|Vines|Weather and nature|Thornbush|Ivy
vec4 fx_vines(vec2 p, float t) {
    float d = sd(p), n = vn(p * 7.0), gr = 0.55 + 0.45 * sin(t * 1.309 - 1.5707963), on = smoothstep(gr * 1.6, gr * 1.6 - 0.25, p.y + 0.4 * vn(p * 2.0));
    vec4 r = plain(d, vec3(0.62, 0.60, 0.55) * (0.65 + 0.5 * fbm(p * 9.0)), vec3(0.16, 0.15, 0.13), 0.03);
    float v = abs(d - 0.02 - 0.09 * (n - 0.5));
    r = over(lay(vec3(0.20, 0.32, 0.08), ink(0.013 - v) * on), r);
    for (int i = 0; i < 2; i++) {
        float z = 7.0 + 2.0 * float(i);
        vec2 b = floor(p * z);
        float h = h21(b + vec2(float(i) * 9.0, 1.0)), h2 = h21(b + vec2(3.0, 7.0 + float(i)));
        vec2 m = (b + vec2(0.3 + 0.4 * h, 0.3 + 0.4 * h2)) / z;
        vec2 o = rot(p - m, h * 6.28 + 0.25 * sin(t * 2.6179939 + h2 * 6.0));
        float s = 0.040 * sqrt(max(1.0 - sq(o.x / 0.062), 0.0)) * (0.62 - 5.0 * o.x) - abs(o.y);
        r = over(lay(mix(vec3(0.10, 0.36, 0.08), vec3(0.45, 0.72, 0.20), h2) * (1.0 - 0.4 * smoothstep(0.008, 0.0, abs(o.y))), ink(s) * step(abs(o.x), 0.06) * step(abs(sd(m) - 0.01), 0.06) * step(0.25, h) * on), r);
    }
    return r;
}
//@ daybreak|Daybreak|Weather and nature|Northbound|SUNRISE
vec4 fx_daybreak(vec2 p, float t) {
    float a = 0.5 - 0.5 * cos(t * 2.6179939), d = sd(p), y = 0.05 + 0.75 * a, l = length(p - vec2(uW * 0.5, y)), z = zone(p, 0.5);
    vec3 sun = mix(vec3(1.0, 0.38, 0.15), vec3(1.0, 0.88, 0.50), a);
    vec4 r = vec4(sun * (exp(-l * 1.5) * 0.65 * z), 0.0);
    r = lit(r, sun * smoothstep(0.42, 0.36, l) * 0.8);
    vec3 c = mix(vec3(0.14, 0.09, 0.26), vec3(0.42, 0.22, 0.34), a) + sun * smoothstep(0.045, 0.0, d) * exp(-l * 0.8) * 1.3;
    return over(lay(c, ink(d)), r);
}
//@ ripples|Ripples|Weather and nature|Open Window|Ripples
vec4 fx_ripples(vec2 p, float t) {
    vec2 w = vec2(0.0, 0.0);
    float h = 0.0;
    for (int i = 0; i < 4; i++) {
        float f = float(i), u = fract(t / 2.4 + f * 0.25);
        vec2 g = p - vec2(uW * (0.10 + 0.80 * fract(f * 0.618 + 0.1)), 0.15 + 0.7 * fract(f * 0.381 + 0.2));
        float l = length(g) + 0.001, s = sin((l - u * 1.6) * 34.0) * smoothstep(0.26, 0.0, abs(l - u * 1.6)) * (1.0 - u);
        w = w + g * (0.035 * s / l);
        h += s;
    }
    vec2 q = p + w;
    float d = sd(q), pg = card(p, 0.32);
    vec3 pool = mix(vec3(0.02, 0.20, 0.32), vec3(0.05, 0.42, 0.52), clamp(p.y * 0.6 + 0.2 * h, 0.0, 1.0)) + vec3(0.35, 0.6, 0.6) * max(h, 0.0) * 0.5;
    return lay(mix(pool, vec3(0.88, 1.0, 0.96) + vec3(0.12) * h, ink(d)), ink(pg));
}
//@ tornado|Tornado|Weather and nature|Skyscraper|TWISTER
vec4 fx_tornado(vec2 p, float t) {
    float a = 0.5 - 0.5 * cos(t * 2.6179939), y = p.y - 0.5, cx = uW * 0.5, s = 1.0 + a * (0.75 - 1.1 * clamp(p.y, 0.0, 1.0));
    vec2 q = vec2(cx + (p.x - cx) * s + a * 0.14 * sin(p.y * 7.0 + t * 7.8539816), p.y);
    float d = sd(q), w = (uW * 0.5 + 0.15) / s, n = fbm(vec2((p.x - cx) * 1.6 / w + t * 5.2, p.y * 9.0 + (p.x - cx) * 0.8));
    float dust = a * smoothstep(w * 1.15, w * 0.6, abs(p.x - cx)) * smoothstep(0.50, 0.75, n) * smoothstep(-0.35, 0.0, p.y) * smoothstep(1.4, 1.1, p.y);
    vec4 r = plain(d, mix(vec3(0.42, 0.44, 0.40), vec3(0.88, 0.90, 0.82), clamp(p.y + 0.0 * y, 0.0, 1.0)), vec3(0.08, 0.09, 0.08), 0.035);
    return over(lay(vec3(0.62, 0.60, 0.52), dust * 0.6), r);
}
//@ deepsea|Deep sea|Weather and nature|Warm Milk|OCEAN
vec4 fx_deepsea(vec2 p, float t) {
    vec2 q = p + vec2(0.018 * sin(p.y * 6.0 + t * 2.6179939), 0.0);
    float d = sd(q), pg = card(p, 0.34), ray = pow(vn(vec2((p.x + p.y * 0.5) * 2.4 + 0.3 * sin(t * 1.309), 2.0)), 2.0) * smoothstep(-0.4, 1.3, p.y);
    vec3 v = vor(p * 3.5 + vec2(0.3 * sin(t * 1.309), t * 0.4));
    vec3 bg = mix(vec3(0.0, 0.05, 0.16), vec3(0.02, 0.32, 0.48), clamp(p.y * 0.8 + 0.1, 0.0, 1.0)) + vec3(0.10, 0.35, 0.40) * ray;
    vec3 c = mix(vec3(0.10, 0.45, 0.60), vec3(0.75, 1.0, 0.95), clamp(p.y, 0.0, 1.0)) + vec3(0.5, 0.7, 0.6) * smoothstep(0.10, 0.0, v.y - v.x) * 0.6;
    vec3 o = mix(bg, c, ink(d));
    for (int i = 0; i < 2; i++) {
        vec3 f = flake(p + vec2(0.05 * sin(p.y * 6.0 + t * 3.0), 0.0), 3.5 + 2.0 * float(i), vec2(0.0, t * (1.5 + float(i))), 4.0 + float(i));
        o += vec3(0.5, 0.8, 0.85) * step(0.72, f.z) * smoothstep(0.05, 0.0, abs(length(vec2(f.x, f.y)) - 0.17)) * 0.7;
    }
    return lay(o, ink(pg));
}

//@ chocolate|Chocolate|Food|Cast Iron|CHOCO
vec4 fx_chocolate(vec2 p, float t) {
    float d = sd(p);
    vec2 g = vec2(p.x * 3.2, p.y * 3.2);
    vec2 f = g - floor(g) - vec2(0.5, 0.5);
    float e = 0.5 - max(abs(f.x), abs(f.y)), bev = smoothstep(0.16, 0.06, e), side = abs(f.x) > abs(f.y) ? -sign(f.x) * 0.5 : sign(f.y);
    vec3 n = nrm(p, 0.05), c = vec3(0.47, 0.23, 0.11) * (1.0 + 0.40 * bev * side) * (0.85 + 0.35 * n.y);
    c = c * (1.0 - 0.45 * smoothstep(0.03, 0.0, e)) + vec3(0.9, 0.7, 0.55) * (0.22 * sweep(p, t, 0.18) + 0.35 * spec(n, vec3(-0.5, 0.9, 0.5), 14.0));
    return plain(d, c, vec3(0.12, 0.04, 0.02), 0.03);
}
//@ donut|Donut|Food|Marshmallow|Donut
vec4 fx_donut(vec2 p, float t) {
    float d = sd(p), e = d - 0.045 + 0.030 * sin(p.x * 21.0 + 5.0 * vn(p * 5.0)) * 0.6;
    vec3 dough = mix(vec3(0.62, 0.36, 0.14), vec3(0.92, 0.66, 0.32), clamp(0.4 + nrm(p, 0.1).y * 0.8, 0.0, 1.0)), ic = mix(vec3(0.93, 0.36, 0.60), vec3(1.0, 0.62, 0.78), clamp(p.y, 0.0, 1.0)) + vec3(0.8) * gloss(p, 0.13);
    vec4 r = over(lay(ic, ink(e)), plain(d, dough * (1.0 - 0.3 * smoothstep(-0.03, 0.0, e)), vec3(0.30, 0.14, 0.04), 0.02));
    vec2 b = floor(p * 11.0);
    float h = h21(b), h2 = h21(b + vec2(4.0, 9.0));
    vec2 m = (b + vec2(0.35 + 0.3 * h, 0.35 + 0.3 * h2)) / 11.0;
    vec2 o = rot(p - m, h * 6.28 + 0.5 * sin(t * 2.6179939 + h2 * 9.0));
    float s = 0.011 - length(vec2(max(abs(o.x) - 0.020, 0.0), o.y));
    return over(lay(hue(floor(h2 * 6.0) / 6.0 + 0.1) * 0.8 + vec3(0.2), ink(s) * step(0.25, h) * step(0.075, sd(m))), r);
}
//@ pizza|Pizza|Food|Dumpling|PIZZA
vec4 fx_pizza(vec2 p, float t) {
    float d = sd(p) + 0.012 * (vn(p * 9.0) - 0.5), n = fbm(p * 6.0);
    vec3 crust = mix(vec3(0.60, 0.32, 0.10), vec3(0.95, 0.70, 0.35), clamp(0.5 + 0.7 * nrm(p, 0.05).y + 0.3 * (n - 0.5), 0.0, 1.0));
    vec3 ch = mix(vec3(0.98, 0.72, 0.20), vec3(1.0, 0.92, 0.60), smoothstep(0.35, 0.65, n)) + vec3(0.35) * smoothstep(0.62, 0.75, vn(p * 10.0 + vec2(0.0, 0.4 * sin(t * 2.6179939))));
    vec3 c = mix(crust, vec3(0.80, 0.16, 0.05), smoothstep(0.030, 0.040, d));
    c = mix(c, ch, smoothstep(0.050, 0.060, d + 0.02 * (n - 0.5)));
    vec2 b = floor(p * 3.4);
    float h = h21(b);
    vec2 m = (b + vec2(0.35 + 0.3 * h, 0.35 + 0.3 * h21(b + vec2(2.0, 8.0)))) * (1.0 / 3.4);
    float l = length(p - m), pp = smoothstep(0.088, 0.080, l) * step(0.03, d);
    c = mix(c, vec3(0.72, 0.13, 0.06) + vec3(0.20) * step(0.72, vn(p * 45.0)) - vec3(0.25, 0.05, 0.03) * smoothstep(0.060, 0.080, l), pp * step(0.2, h));
    vec2 q = floor(p * 14.0);
    c = mix(c, vec3(0.12, 0.38, 0.08), step(0.90, h21(q)) * step(0.06, d) * smoothstep(0.42, 0.30, length(p * 14.0 - q - vec2(0.5, 0.5))));
    return plain(d, c, vec3(0.25, 0.10, 0.03), 0.02);
}
//@ watermelon|Watermelon|Food|Marshmallow|MELON
vec4 fx_watermelon(vec2 p, float t) {
    float d = sd(p) + 0.02;
    vec3 c = mix(vec3(0.95, 0.20, 0.28), vec3(1.0, 0.45, 0.45), clamp(p.y * 0.6 + 0.4 * vn(p * 9.0), 0.0, 1.0));
    c = mix(vec3(0.90, 1.0, 0.78), c, smoothstep(0.045, 0.075, d));
    c = mix(mix(vec3(0.05, 0.32, 0.10), vec3(0.25, 0.65, 0.20), step(0.5, fract(p.x * 5.0 + 0.5 * vn(p * 7.0)))), c, smoothstep(0.026, 0.032, d));
    vec2 b = floor(p * 7.5);
    float h = h21(b);
    vec2 o = rot(p * 7.5 - b - vec2(0.4 + 0.2 * h, 0.5), (h - 0.5) * 1.6);
    c = mix(c, vec3(0.10, 0.05, 0.04), step(0.35, h) * step(0.095, d) * smoothstep(0.17, 0.13, length(vec2(o.x * 1.7, o.y))));
    c += vec3(0.6) * sweep(p, t, 0.10) * 0.6;
    return plain(d, c, vec3(0.02, 0.14, 0.04), 0.015);
}
//@ icecream|Ice cream|Food|Marshmallow|Sundae
vec4 fx_icecream(vec2 p, float t) {
    float a = drip(p, 0.24, 0.42, t * 1.3), d = smax(sd(p), a, 0.06), e = 0.012, x = p.x / uW * 3.0 + 0.25 * sin(p.y * 4.0);
    float gx = smax(sd(p + vec2(e, 0.0)), drip(p + vec2(e, 0.0), 0.24, 0.42, t * 1.3), 0.06) - d, gy = smax(sd(p + vec2(0.0, e)), drip(p + vec2(0.0, e), 0.24, 0.42, t * 1.3), 0.06) - d, k = clamp(1.0 - d / 0.10, 0.0, 1.0);
    vec3 n = normalize(vec3(-gx / e * k, -gy / e * k, 1.0));
    vec3 c = mix(mix(vec3(1.0, 0.62, 0.72), vec3(1.0, 0.95, 0.80), smoothstep(0.9, 1.1, x)), vec3(0.48, 0.28, 0.18), smoothstep(1.9, 2.1, x));
    c = c * (0.78 + 0.35 * n.y + 0.12 * vn(p * 26.0)) + vec3(0.8) * spec(n, vec3(-0.5, 0.9, 0.7), 24.0);
    return plain(d, c, vec3(0.30, 0.12, 0.12), 0.02);
}
//@ cheese|Cheese|Food|Cast Iron|CHEESE
vec4 fx_cheese(vec2 p, float t) {
    float d = sd(p + vec2(0.0, 0.0)), side = -1.0;
    for (int i = 1; i < 9; i++) side = max(side, sd(p + vec2(-0.010, 0.014) * float(i)));
    vec2 b = floor(p * 4.6);
    vec2 g = p * 4.6 - b;
    float best = -1.0, sh = 0.0;
    for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) {
        vec2 c = vec2(float(x), float(y));
        float h = h21(b + c), r = 0.12 + 0.24 * h21(b + c + vec2(7.0, 1.0));
        vec2 o = g - c - vec2(0.25 + 0.5 * h, 0.5);
        float v = r - length(o);
        if (v > best) { best = v; sh = clamp(0.5 + 0.55 * (o.x - o.y) / r, 0.0, 1.0); }
    }
    vec3 c = mix(vec3(0.98, 0.70, 0.10), vec3(1.0, 0.88, 0.35), clamp(p.y, 0.0, 1.0)) + vec3(0.25) * sweep(p, t, 0.2);
    c = mix(c, mix(vec3(0.62, 0.34, 0.02), vec3(0.95, 0.70, 0.15), sh), ink(best / 4.6));
    return over(lay(c, ink(d)), lay(vec3(0.70, 0.42, 0.04), ink(side)));
}
//@ honey|Honey|Food|Pillow Fort|HONEY
vec4 fx_honey(vec2 p, float t) {
    float a = drip(p, 0.21, 0.55, t * 1.1), d = smax(sd(p), a, 0.05);
    vec3 h = hexa(p * 6.0), n = nrm(p, 0.10);
    vec3 c = mix(vec3(0.72, 0.32, 0.01), vec3(1.0, 0.76, 0.16), clamp(0.35 + 0.35 * p.y + 0.35 * h.y + 0.25 * n.y, 0.0, 1.0));
    c = mix(vec3(0.99, 0.86, 0.42), c, smoothstep(0.03, 0.09, h.x)) + vec3(0.95, 0.8, 0.45) * (gloss(p, 0.12) * 0.9 + 0.5 * sweep(p, t, 0.14));
    c = mix(c, vec3(0.95, 0.58, 0.05) + vec3(0.6, 0.5, 0.3) * smoothstep(0.02, 0.05, a), ink(a) * (1.0 - ink(sd(p) - 0.03)));
    return lit(plain(d, c, vec3(0.38, 0.14, 0.0), 0.02), vec3(0.40, 0.20, 0.02) * glow(d, 0.10) * (1.0 - ink(d + 0.02)) * 0.6);
}
//@ gummy|Gummy|Food|Bubble Wrap|GUMMY
vec4 fx_gummy(vec2 p, float t) {
    vec2 q = p + vec2(0.012 * sin(p.y * 9.0 + t * 5.2359878), 0.012 * sin(p.x * 8.0 + t * 5.2359878));
    float d = sd(q) + 0.045, x = p.x / uW;
    vec3 c = hue(floor(x * 5.0) / 5.0 * 0.85 + 0.98), n = nrm(q, 0.10);
    vec3 o = c * (0.55 + 0.75 * smoothstep(0.0, 0.10, d) * clamp(1.1 - p.y * 0.6, 0.0, 1.0)) + vec3(0.12) + vec3(0.9) * smoothstep(0.5, 0.8, spec(n, vec3(-0.5, 0.85, 0.65), 9.0));
    o += vec3(0.8) * step(0.955, h21(floor(p * 70.0)));
    return lit(lay(o, ink(d) * 0.92), c * 0.35 * glow(d, 0.09) * (1.0 - ink(d)));
}
//@ soda|Soda|Food|Rubber Duck|FIZZY
vec4 fx_soda(vec2 p, float t) {
    float d = sd(p), lvl = 0.80 + 0.03 * sin(p.x * 5.0 + t * 5.2359878), foam = lvl + 0.09 + 0.05 * vn(vec2(p.x * 9.0, t * 1.2));
    vec3 c = mix(vec3(0.55, 0.10, 0.02), vec3(0.95, 0.40, 0.05), clamp(p.y, 0.0, 1.0));
    for (int i = 0; i < 3; i++) {
        vec3 f = flake(p, 7.0 + 4.0 * float(i), vec2(0.0, t * (5.0 + 2.0 * float(i))), 2.0 + float(i));
        c += vec3(1.0, 0.75, 0.45) * step(0.45, f.z) * smoothstep(0.30, 0.12, length(vec2(f.x, f.y))) * 0.6;
    }
    vec3 v = vor(p * 17.0 + vec2(0.0, -t * 1.5));
    c = mix(c, vec3(1.0, 0.94, 0.82) * (0.80 + 0.3 * smoothstep(0.0, 0.3, v.y - v.x)), smoothstep(lvl - 0.01, lvl + 0.01, p.y));
    vec4 fill = lay(c, ink(d - 0.02) * ink(foam - p.y));
    vec4 shell = lay(vec3(0.85, 0.95, 1.0), ink(d) * max(0.14, smoothstep(0.022, 0.012, d) * 0.85));
    return lit(over(fill, shell), vec3(0.8) * gloss(p, 0.08) * ink(d));
}
//@ gingerbread|Gingerbread|Food|Cookie Cutter|GINGER
vec4 fx_gingerbread(vec2 p, float t) {
    float d = sd(p) + 0.01, w = 0.050 + 0.010 * sin((p.x - p.y) * 45.0);
    vec3 c = vec3(0.66, 0.36, 0.14) * (0.75 + 0.35 * fbm(p * 10.0)) * (0.9 + 0.35 * nrm(p, 0.05).y);
    c = c * (1.0 - 0.35 * smoothstep(0.022, 0.010, abs(d - w - 0.006)));
    c = mix(c, vec3(1.0, 0.98, 0.95), smoothstep(0.014, 0.008, abs(d - w)));
    vec2 b = floor(p * 5.0);
    float h = h21(b), k = 0.75 + 0.25 * sin(t * 2.6179939 + h * 30.0);
    vec2 m = (b + vec2(0.5, 0.5)) * 0.2;
    vec2 o = p - m;
    float on = step(0.45, h) * step(0.095, sd(m)), l = length(o);
    c = mix(c, hue(floor(h * 40.0) / 5.0) * 0.8 * k + vec3(0.15) + vec3(0.8) * smoothstep(0.014, 0.004, length(o - vec2(-0.010, 0.012))), on * smoothstep(0.034, 0.029, l));
    return plain(d, c, vec3(0.28, 0.12, 0.04), 0.022);
}

//@ polkadots|Polka dots|Patterns|Pillow Fort|DOTTY
vec4 fx_polkadots(vec2 p, float t) {
    vec2 q = rot(p, 0.7853982) * 6.0 + vec2(lp(t), 0.0);
    vec2 f = q - floor(q) - vec2(0.5, 0.5);
    float d = sd(p), k = smoothstep(0.30, 0.26, length(f));
    return over(plain(d, mix(vec3(0.95, 0.22, 0.35), vec3(1.0, 0.97, 0.90), k), vec3(1.0, 0.97, 0.90), 0.04), lay(vec3(0.35, 0.03, 0.12), ink(d + 0.07)));
}
//@ plaid|Plaid|Patterns|Freight Yard|PLAID
vec4 fx_plaid(vec2 p, float t) {
    float d = sd(p), x = p.x * 3.0 + 0.25 * sin(t * 2.6179939), y = p.y * 3.0, a = step(0.5, fract(x)), b = step(0.5, fract(y)), tw = 0.85 + 0.15 * step(0.5, fract((p.x + p.y) * 45.0));
    vec3 c = mix(mix(vec3(0.78, 0.10, 0.10), vec3(0.35, 0.03, 0.06), a * 0.6 + b * 0.4), vec3(0.03, 0.03, 0.05), a * b * 0.85);
    c = mix(c, vec3(0.98, 0.85, 0.35), 0.8 * max(smoothstep(0.04, 0.02, abs(fract(x) - 0.25)), smoothstep(0.04, 0.02, abs(fract(y) - 0.25))));
    c = mix(c, vec3(0.95), 0.55 * max(smoothstep(0.03, 0.01, abs(fract(x) - 0.75)), smoothstep(0.03, 0.01, abs(fract(y) - 0.75))));
    return plain(d, c * tw, vec3(0.12, 0.02, 0.03), 0.035);
}
//@ zebra|Zebra|Patterns|Common Ground|ZEBRA
vec4 fx_zebra(vec2 p, float t) {
    float d = sd(p), n = fbm(p * 2.0 + vec2(0.15 * sin(t * 2.6179939), 3.0)), s = sin((p.x * 1.3 + p.y * 0.35 + n * 1.5) * 22.0);
    return over(plain(d, mix(vec3(0.04, 0.04, 0.05), vec3(0.98, 0.97, 0.94), smoothstep(-0.12, 0.12, s)) * (0.9 + 0.2 * nrm(p, 0.05).y), vec3(0.04, 0.04, 0.05), 0.03), lay(vec3(0.98), ink(d + 0.055)));
}
//@ leopard|Leopard|Patterns|Velvet Rope|WILD
vec4 fx_leopard(vec2 p, float t) {
    float d = sd(p), a = fbm(p * 9.0);
    vec3 v = vor(p * vec2(6.5, 7.5) + vec2(a * 0.7, a * 0.7));
    float r = v.x + 0.10 * (vn(p * 22.0) - 0.5), ring = smoothstep(0.42, 0.37, r) * smoothstep(0.20, 0.25, r + 0.10 * step(0.7, v.z)) * step(0.30, vn(p * 16.0 + vec2(v.z * 9.0, 0.0)));
    vec3 c = mix(vec3(0.95, 0.70, 0.30), vec3(0.75, 0.42, 0.12), smoothstep(0.30, 0.20, r)) * (0.92 + 0.12 * vn(vec2(p.x * 60.0, p.y * 14.0)));
    c = mix(c, vec3(0.09, 0.05, 0.03), ring) + vec3(0.5, 0.4, 0.2) * sweep(p, t, 0.2) * 0.6;
    return plain(d, c, vec3(0.08, 0.04, 0.02), 0.03);
}
//@ checkers|Checkers|Patterns|Cast Iron|SKA
vec4 fx_checkers(vec2 p, float t) {
    float d = sd(p);
    vec2 q = p * 7.0 + vec2(lp(t) * 2.0, 0.35 * sin(p.x * 3.0 + t * 2.6179939));
    float k = abs(fract(floor(q.x) * 0.5) - fract(floor(q.y) * 0.5)) * 2.0;
    return over(plain(d, mix(vec3(0.03, 0.03, 0.04), vec3(1.0), k), vec3(0.03, 0.03, 0.04), 0.03), lay(vec3(1.0, 0.85, 0.10), ink(d + 0.07)));
}
//@ parquet|Parquet|Patterns|Bookshelf|PARQUET
vec4 fx_parquet(vec2 p, float t) {
    vec2 q = p * 3.6;
    vec2 b = floor(q);
    vec2 f = q - b;
    float d = sd(p), fl = step(0.25, abs(fract((b.x + b.y) * 0.5) - 0.0)), a = fl > 0.5 ? f.x : f.y, l = fl > 0.5 ? f.y : f.x, s = floor(a * 4.0), h = h21(b * 4.0 + vec2(s, fl));
    float e = min(min(fract(a * 4.0), 1.0 - fract(a * 4.0)) * 0.25, min(l, 1.0 - l));
    vec3 c = mix(vec3(0.45, 0.24, 0.10), vec3(0.85, 0.58, 0.30), h) * (0.82 + 0.28 * vn(vec2(a * 40.0 + b.x * 7.0, l * 3.0 + b.y * 5.0)));
    c = c * smoothstep(0.0, 0.03, e) * (0.88 + 0.3 * nrm(p, 0.04).y) + vec3(1.0, 0.9, 0.7) * sweep(p, t, 0.22) * 0.30;
    return plain(d, c, vec3(0.16, 0.07, 0.03), 0.035);
}
//@ opart|Op art|Patterns|Common Ground|DIZZY
vec4 fx_opart(vec2 p, float t) {
    float d = sd(p), a = 0.5 * sin(t * 2.6179939), k = ink(d), x = p.x + 0.04 * sin(p.y * 6.2831853 + t * 2.6179939), y = p.y + (0.05 + 0.02 * a) * sin(p.x * 3.0 + t * 2.6179939);
    float s = smoothstep(-0.35, 0.35, sin(mix(y * 48.0, x * 62.0, k))), pg = card(p, 0.30);
    vec3 c = mix(mix(vec3(0.03), vec3(0.98), s), mix(vec3(0.90, 0.05, 0.12), vec3(1.0, 0.93, 0.85), s), k);
    return lay(mix(c, vec3(0.03), smoothstep(0.022, 0.012, abs(d))), ink(pg));
}
//@ argyle|Argyle|Patterns|Paperweight|Argyle
vec4 fx_argyle(vec2 p, float t) {
    float d = sd(p), a = p.x * 2.6 + p.y * 1.7 + lp(t), b = p.x * 2.6 - p.y * 1.7 + lp(t), k = abs(fract(floor(a) * 0.5) - fract(floor(b) * 0.5)) * 2.0;
    vec3 c = mix(vec3(0.10, 0.35, 0.32), vec3(0.88, 0.82, 0.66), k);
    c = mix(c, vec3(0.75, 0.28, 0.18), step(0.5, k) * step(0.25, fract(floor(a + b) * 0.25)) * 0.9);
    float ln = min(abs(fract(a + 0.5) - 0.5), abs(fract(b + 0.5) - 0.5));
    c = mix(c, vec3(1.0, 0.96, 0.85), smoothstep(0.05, 0.03, min(abs(fract(a) - 0.5), abs(fract(b) - 0.5))) * step(0.35, fract((p.x + p.y * 0.3) * 16.0)));
    c = c * (0.85 + 0.15 * smoothstep(0.0, 0.05, ln)) * (0.92 + 0.12 * step(0.5, fract(p.y * 34.0)));
    return plain(d, c, vec3(0.05, 0.14, 0.13), 0.04);
}
//@ maze|Maze|Patterns|Tight Squeeze|MAZE
vec4 fx_maze(vec2 p, float t) {
    vec2 q = p * 11.0;
    vec2 b = floor(q);
    vec2 f = q - b;
    float d = sd(p), x = h21(b) > 0.5 ? f.x : 1.0 - f.x, l = min(abs(x - f.y), 1.0) * 0.7071, w = smoothstep(0.20, 0.13, l);
    float s = fract(b.x * 0.05 + b.y * 0.08 - t / 2.4), run = smoothstep(0.75, 1.0, s) * w;
    vec3 c = mix(vec3(0.06, 0.05, 0.20), vec3(0.30, 0.45, 1.0), w) + vec3(1.0, 0.75, 0.1) * run;
    return lit(plain(d, c, vec3(0.65, 0.75, 1.0), 0.025), vec3(0.10, 0.15, 0.50) * glow(d, 0.12) * (1.0 - ink(d + 0.025)));
}
//@ circuit|Circuit board|Patterns|Toolbox|CIRCUIT
vec4 fx_circuit(vec2 p, float t) {
    vec2 q = p * 8.0;
    vec2 b = floor(q);
    vec2 f = q - b - vec2(0.5, 0.5);
    float d = sd(p), h = h21(b), hz = step(0.45, h21(vec2(b.y, 3.0))), l = hz > 0.5 ? abs(f.y) : abs(f.x), along = hz > 0.5 ? p.x : p.y, lane = hz > 0.5 ? b.y : b.x;
    float tr = smoothstep(0.13, 0.09, l), pad = step(0.78, h), r = length(f), sg = smoothstep(0.88, 1.0, fract(along * 0.5 - t / 1.2 + h21(vec2(lane, 6.0))));
    vec3 c = mix(vec3(0.02, 0.24, 0.13), vec3(0.08, 0.50, 0.26), tr) * (0.9 + 0.2 * vn(p * 30.0)) + vec3(0.6, 1.0, 0.5) * sg * tr;
    c = mix(c, vec3(0.90, 0.72, 0.30), pad * smoothstep(0.34, 0.29, r) * smoothstep(0.13, 0.17, r));
    c = mix(c, vec3(0.02, 0.05, 0.04), pad * smoothstep(0.16, 0.12, r));
    return plain(d, c + vec3(0.35, 0.28, 0.10) * smoothstep(0.03, 0.02, d), vec3(0.85, 0.66, 0.25), 0.022);
}

//@ knitted|Knitted|Craft|Cast Iron|COZY
vec4 fx_knitted(vec2 p, float t) {
    float s = 0.062, cx = floor(p.x / s), x = p.x / s - cx - 0.5, y = p.y / s + abs(x) * -0.9 + 0.06 * sin(t * 2.6179939 + cx * 0.5), cy = floor(y), v = fract(y) - 0.5;
    vec2 m = vec2((cx + 0.5) * s, (cy + 0.8) * s);
    float l = length(vec2((abs(x) - 0.25) * 1.9, v * 1.0)), on = smoothstep(0.55, 0.44, l), d = sd(m) + 0.03, st = abs(fract(cy / 9.0) * 9.0 - 4.0);
    float z = step(0.0, d), pat = step(st + 1.0, 1.5) + step(abs(st - 3.0), 0.5) * step(0.4, fract(cx * 0.5));
    vec3 c = mix(vec3(0.78, 0.12, 0.16), vec3(0.98, 0.95, 0.88), clamp(pat, 0.0, 1.0)) * (0.55 + 0.55 * on) * (0.85 + 0.2 * sin((v + abs(x)) * 28.0));
    return over(lay(c, z * max(on, 0.85)), lay(vec3(0.25, 0.02, 0.05), 0.6 * smoothstep(-0.07, 0.03, sd(p - vec2(0.03, -0.04)))));
}
//@ crossstitch|Cross stitch|Craft|Cross Stitch|Home
vec4 fx_crossstitch(vec2 p, float t) {
    float s = 0.0715, pg = card(p, 0.30);
    vec2 b = floor(p / s);
    vec2 f = p / s - b - vec2(0.5, 0.5);
    vec2 m = (b + vec2(0.5, 0.5)) * s;
    float n = (b.x + b.y * 0.15) / (uW / s), u = lp(t), done = max(step(n, u * 1.7), step(0.95, u)), on = step(-0.02, sd(m)), a = abs(f.x - f.y) * 0.7071, c2 = abs(f.x + f.y) * 0.7071;
    vec3 bg = vec3(0.93, 0.89, 0.80) * (0.88 + 0.12 * smoothstep(0.02, 0.12, min(0.5 - abs(f.x), 0.5 - abs(f.y)))) * (1.0 - 0.35 * smoothstep(0.12, 0.05, length(vec2(0.5 - abs(f.x), 0.5 - abs(f.y)))));
    vec3 th = ramp3(vec3(0.80, 0.12, 0.20), vec3(0.95, 0.40, 0.45), vec3(0.20, 0.45, 0.55), clamp(p.y, 0.0, 1.0));
    float lo = smoothstep(0.17, 0.11, a), hi = smoothstep(0.17, 0.11, c2), k = on * done;
    vec3 o = mix(bg, th * (0.65 + 0.2 * smoothstep(0.15, 0.0, a)), lo * k);
    o = mix(o, th * (0.95 + 0.2 * smoothstep(0.15, 0.0, c2)), hi * k);
    return lay(o, ink(pg));
}
//@ papercut|Paper layers|Craft|Open Window|Layers
vec4 fx_papercut(vec2 p, float t) {
    float pg = card(p, 0.34);
    vec3 c = vec3(0.98, 0.93, 0.85);
    for (int i = 0; i < 5; i++) {
        float k = float(i), w = 0.12 - 0.034 * k + 0.010 * sin(t * 2.6179939 + k) + 0.018 * (vn(p * 5.0 + vec2(k * 7.0, 0.0)) - 0.5) * step(k, 3.5), d = sd(p) + w;
        vec3 lc = ramp3(vec3(0.98, 0.70, 0.35), vec3(0.85, 0.25, 0.40), vec3(0.18, 0.10, 0.35), k / 4.0);
        c = mix(c, lc, ink(d)) * (1.0 - 0.45 * ink(d) * smoothstep(0.045, 0.0, sd(p + vec2(-0.018, 0.024)) + w) );
    }
    return lay(c * (0.95 + 0.07 * vn(p * 70.0)), ink(pg));
}
//@ crayon|Crayon|Craft|Potato Stamp|CRAYON
vec4 fx_crayon(vec2 p, float t) {
    float st = floor(lp(t) * 6.0 + 0.01), pg = card(p, 0.32), d = sd(p + (vec2(vn(p * 7.0 + vec2(st * 4.0, 0.0)), vn(p * 7.0 + vec2(5.0, st * 3.0))) - vec2(0.5, 0.5)) * 0.03);
    float gr = vn(p * 58.0) * 0.6 + vn(p * 27.0) * 0.4, sc = 0.5 + 0.5 * sin((p.x + p.y * 0.8) * 60.0 + 4.0 * vn(p * 4.0 + vec2(st, 0.0)));
    float a = ink(d) * smoothstep(0.30, 0.52, gr + 0.30 * sc - 0.05), ol = smoothstep(0.024, 0.010, abs(d)) * smoothstep(0.25, 0.42, gr);
    vec3 c = hue(floor(clamp(p.x / uW, 0.0, 0.999) * 6.0) / 6.0 + 0.02) * 0.82 + vec3(0.06);
    vec3 o = mix(vec3(0.97, 0.95, 0.90) * (0.96 + 0.06 * gr), c, a * 0.92);
    return lay(mix(o, c * 0.55, ol * 0.9), ink(pg));
}
//@ graffiti|Graffiti|Craft|Fresh Paint|Graffiti
vec4 fx_graffiti(vec2 p, float t) {
    float pg = card(p, 0.36), d = sd(p) + 0.02, row = floor(p.y * 5.0), bx2 = fract(p.x * 2.4 + 0.5 * fract(row * 0.5) * 2.0), by = fract(p.y * 5.0);
    float mort = max(smoothstep(0.06, 0.03, min(bx2, 1.0 - bx2) * 2.0), smoothstep(0.10, 0.05, min(by, 1.0 - by)));
    vec3 w = mix(vec3(0.36, 0.17, 0.13) * (0.75 + 0.5 * h21(vec2(floor(p.x * 2.4 + 0.5 * fract(row * 0.5) * 2.0), row))), vec3(0.30, 0.28, 0.27), mort) * (0.8 + 0.4 * fbm(p * 14.0));
    float sp = smoothstep(-0.20, 0.05, d + 0.12 * (vn(p * 30.0) - 0.5)), dr = drip(p, 0.17, 0.42, t);
    vec3 c = ramp3(vec3(0.10, 0.85, 0.95), vec3(0.95, 0.20, 0.75), vec3(1.0, 0.85, 0.15), clamp(p.y + 0.2 * sin(p.x * 2.0 + t * 2.6179939), 0.0, 1.0)) + vec3(0.8) * gloss(p, 0.09);
    vec3 o = mix(w, vec3(0.20, 0.05, 0.35), sp * 0.65);
    o = mix(o, vec3(0.98), ink(d + 0.055));
    o = mix(o, vec3(0.05, 0.02, 0.10), ink(d + 0.028));
    o = mix(o, vec3(0.95, 0.20, 0.75), ink(dr + 0.01) * (1.0 - ink(sd(p) + 0.03)));
    return lay(mix(o, c, ink(d)), ink(pg));
}
//@ inkstamp|Rubber stamp|Craft|Loading Dock|APPROVED
vec4 fx_inkstamp(vec2 p, float t) {
    float u = lp(t), s = mix(1.7, 1.0, smoothstep(0.0, 0.14, u)), al = smoothstep(0.0, 0.10, u) * smoothstep(1.0, 0.92, u);
    vec2 c = vec2(uW * 0.5, 0.5);
    vec2 q = c + rot(p - c, 0.055) / s;
    float d = sd(q), b = card(q, 0.24), wear = smoothstep(0.30, 0.46, fbm(q * 7.0) * 0.55 + vn(q * 48.0) * 0.45 + 0.10);
    float a = max(ink(d), ink(0.032 - abs(b - 0.035)));
    a = max(a, ink(0.009 - abs(b - 0.105)));
    return lay(vec3(0.86, 0.10, 0.12), a * mix(1.0, wear, smoothstep(0.10, 0.16, u)) * al);
}
//@ sketch|Pencil sketch|Craft|Second Edition|Sketch
vec4 fx_sketch(vec2 p, float t) {
    float st = floor(lp(t) * 8.0 + 0.01), pg = card(p, 0.32), l = 0.0;
    for (int i = 0; i < 3; i++) {
        float k = float(i) * 5.0 + st;
        vec2 w = vec2(vn(p * 3.0 + vec2(k * 3.1, 0.0)), vn(p * 3.0 + vec2(0.0, k * 2.3))) - vec2(0.5, 0.5);
        l = max(l, smoothstep(0.012, 0.003, abs(sd(p + w * 0.055))) * (0.9 - 0.2 * float(i)));
    }
    float d = sd(p), h1 = smoothstep(0.35, 0.9, sin((p.x + p.y) * 70.0 + st * 2.0)) * ink(d), h2 = smoothstep(0.35, 0.9, sin((p.x - p.y) * 74.0 + st)) * ink(d) * smoothstep(0.65, 0.2, p.y);
    float a = max(l, max(h1, h2) * 0.55) * (0.65 + 0.5 * vn(p * 60.0));
    return lay(mix(vec3(0.96, 0.95, 0.91) * (0.96 + 0.05 * vn(p * 40.0)), vec3(0.18, 0.18, 0.22), clamp(a, 0.0, 1.0)), ink(pg));
}
//@ quilt|Quilt|Craft|Marrow|QUILT
vec4 fx_quilt(vec2 p, float t) {
    vec2 q = p * 3.3;
    vec2 b = floor(q);
    vec2 f = q - b;
    float d = sd(p), h = h21(b), tr = step(f.x, h > 0.5 ? f.y : 1.0 - f.y), id = h21(b + vec2(tr * 13.0, 2.0)), e = min(min(min(f.x, 1.0 - f.x), min(f.y, 1.0 - f.y)), abs(f.x - (h > 0.5 ? f.y : 1.0 - f.y)) * 0.7071);
    vec2 o = q * 4.0 - floor(q * 4.0) - vec2(0.5, 0.5);
    float pt = id < 0.35 ? smoothstep(0.25, 0.18, length(o)) : (id < 0.65 ? step(0.5, fract((q.x + q.y) * 3.0)) : 0.0);
    vec3 c = hue(floor(id * 9.0) / 9.0 + 0.02) * 0.55 + vec3(0.30);
    c = mix(c, vec3(1.0, 0.97, 0.90), pt * 0.7) * (0.60 + 0.45 * smoothstep(0.0, 0.16, e)) * (0.9 + 0.12 * sin(t * 2.6179939 + h * 9.0));
    c = mix(c, vec3(1.0, 0.98, 0.92), smoothstep(0.025, 0.012, abs(e - 0.08)) * step(0.4, fract((f.x + f.y) * 7.0)));
    return plain(d, c, vec3(0.35, 0.20, 0.28), 0.04);
}
//@ mosaic|Mosaic|Craft|Ocean Liner|MOSAIC
vec4 fx_mosaic(vec2 p, float t) {
    float pg = card(p, 0.32), s = 12.0;
    vec2 q = p * s;
    vec2 b = floor(q);
    vec2 m = (b + vec2(0.5, 0.5)) / s;
    float in1 = step(0.0, sd(m)), h = h21(b), a = (h - 0.5) * 0.35;
    vec2 f = rot(q - b - vec2(0.5, 0.5), a);
    float e = 0.42 - max(abs(f.x), abs(f.y)), gl = pow(0.5 + 0.5 * sin(t * 2.6179939 + h * 40.0), 8.0);
    vec3 gold = mix(vec3(0.82, 0.55, 0.12), vec3(1.0, 0.86, 0.45), h), blue = mix(vec3(0.04, 0.18, 0.38), vec3(0.10, 0.45, 0.62), h);
    vec3 c = mix(blue, gold, in1) + vec3(0.7) * gl * step(0.6, h) * (0.3 + 0.7 * in1) + vec3(0.12) * (f.y - f.x);
    return lay(mix(vec3(0.16, 0.14, 0.13), c, smoothstep(0.0, 0.05, e)), ink(pg));
}
//@ felt|Felt|Craft|Dumpling|Felt
vec4 fx_felt(vec2 p, float t) {
    float d = sd(p) + 0.025 + 0.012 * (vn(p * 60.0) - 0.5), n = vn(vec2(p.x * 70.0 + p.y * 30.0, p.y * 22.0)) * 0.5 + vn(vec2(p.x * 24.0, p.y * 75.0 - p.x * 30.0)) * 0.5, x = p.x / uW;
    vec3 c = mix(mix(vec3(0.20, 0.62, 0.55), vec3(0.95, 0.70, 0.25), step(0.34, x)), vec3(0.90, 0.38, 0.35), step(0.67, x)) * (0.72 + 0.5 * n);
    vec2 g = grd(p);
    float al = p.x * -g.y + p.y * g.x, st = smoothstep(0.35, 0.28, abs(fract(al * 11.0 + 0.10 * sin(t * 2.6179939)) - 0.5)) * smoothstep(0.012, 0.007, abs(d - 0.052));
    c = mix(c * (1.0 - 0.25 * smoothstep(0.03, 0.0, abs(d - 0.052))), vec3(1.0, 0.97, 0.88), st);
    return over(lay(c, ink(d)), lay(vec3(0.0), 0.5 * smoothstep(-0.05, 0.03, sd(p - vec2(0.025, -0.035)) + 0.02)));
}

//@ ruby|Ruby|Gems|Jewel Box|RUBY
vec4 fx_ruby(vec2 p, float t) {
    float d = sd(p);
    vec3 v = vor(p * 4.0), w = vor(p * 8.0 + vec2(3.0, 5.0)), n = nrm(p, 0.07);
    float f = 0.5 + 0.5 * sin(v.z * 44.0 + t * 2.6179939), g = 0.5 + 0.5 * sin(w.z * 60.0 - t * 2.6179939);
    vec3 c = mix(vec3(0.30, 0.0, 0.06), vec3(1.0, 0.10, 0.22), clamp(f * 0.6 + g * 0.4 + 0.2 * n.y, 0.0, 1.0)) + vec3(1.0, 0.65, 0.7) * pow(f * g, 4.0);
    c += vec3(0.7, 0.2, 0.3) * smoothstep(0.05, 0.0, v.y - v.x) + vec3(0.9) * spec(n, vec3(-0.6, 0.8, 0.5), 12.0);
    return lit(plain(d, c, vec3(0.95, 0.76, 0.35), 0.030), vec3(0.45, 0.02, 0.08) * glow(d, 0.10) * (1.0 - ink(d + 0.03)));
}
//@ emerald|Emerald|Gems|Penthouse|EMERALD
vec4 fx_emerald(vec2 p, float t) {
    float d = sd(p), k = floor(d / 0.024), b = clamp(d / 0.024 - k, 0.0, 1.0);
    vec2 g = grd(p);
    float l = 0.5 + 0.5 * sin((g.x * -0.7 + g.y) * 2.2 + k * 1.7 + t * 2.6179939), sh = smoothstep(0.55, 0.95, vn(vec2(p.x * 2.5 - p.y + t * 0.8, k)));
    vec3 c = mix(vec3(0.0, 0.18, 0.10), vec3(0.10, 0.85, 0.48), l) + vec3(0.75, 1.0, 0.85) * (sh * 0.55 + smoothstep(0.16, 0.0, b) * 0.35);
    return lit(plain(d, c, vec3(0.90, 0.95, 0.92), 0.022), vec3(0.02, 0.35, 0.18) * glow(d, 0.10) * (1.0 - ink(d + 0.022)));
}
//@ amethyst|Amethyst|Gems|Cast Iron|GEODE
vec4 fx_amethyst(vec2 p, float t) {
    float d = sd(p), e = d - 0.045 - 0.03 * (fbm(p * 7.0) - 0.5);
    vec3 v = vor(p * 11.0), rk = vec3(0.45, 0.42, 0.42) * (0.55 + 0.7 * fbm(p * 13.0));
    float f = 0.5 + 0.5 * sin(v.z * 50.0 + t * 2.6179939);
    vec3 c = mix(vec3(0.20, 0.03, 0.36), vec3(0.72, 0.42, 0.98), f * 0.8 + 0.2 * p.y) + vec3(1.0, 0.9, 1.0) * pow(f, 9.0) * 0.8 + vec3(0.4, 0.3, 0.5) * smoothstep(0.08, 0.0, v.y - v.x);
    c = mix(mix(rk, vec3(0.95, 0.90, 0.98), smoothstep(-0.016, -0.004, e)), c, smoothstep(0.0, 0.010, e));
    return lit(plain(d, c, vec3(0.12, 0.10, 0.12), 0.025), vec3(0.30, 0.10, 0.50) * glow(d, 0.09) * (1.0 - ink(d + 0.02)) * 0.7);
}
//@ opal|Opal|Gems|Ocean Liner|OPAL
vec4 fx_opal(vec2 p, float t) {
    vec2 w = vec2(cos(t * 2.6179939), sin(t * 2.6179939)) * 0.12;
    float d = sd(p), a = fbm(p * 2.2 + w), b = fbm(p * 5.0 - w);
    vec3 v = vor(p * 6.0 + vec2(a * 2.0, b * 2.0)), n = nrm(p, 0.08);
    vec3 c = mix(vec3(0.86, 0.92, 0.95), hue(v.z * 0.7 + a * 1.5) * 0.6 + vec3(0.45), smoothstep(0.42, 0.62, b + 0.15 * v.z)) * (0.82 + 0.25 * n.y) + vec3(0.9) * spec(n, vec3(-0.5, 0.85, 0.6), 18.0);
    return lit(plain(d, c, vec3(0.35, 0.40, 0.52), 0.022), vec3(0.18, 0.24, 0.30) * glow(d, 0.10) * (1.0 - ink(d + 0.02)));
}
//@ pearl|Pearl|Gems|Bubble Wrap|PEARLS
vec4 fx_pearl(vec2 p, float t) {
    float d = sd(p) + 0.004;
    vec3 n = nrm(p, 0.075);
    float k = n.x * 0.5 + n.y * 0.6;
    vec3 c = mix(vec3(0.62, 0.52, 0.58), vec3(1.0, 0.97, 0.94), clamp(0.55 + k, 0.0, 1.0)) + (hue(0.8 + k * 0.5 + 0.10 * sin(t * 2.6179939 + p.x)) - vec3(0.5)) * 0.14 + vec3(0.9) * spec(n, vec3(-0.45, 0.6, 0.7), 30.0);
    return over(lay(c, ink(d)), lay(vec3(0.08, 0.04, 0.10), 0.7 * smoothstep(-0.05, 0.03, sd(p - vec2(0.015, -0.03)))));
}
//@ obsidian|Obsidian|Gems|Tight Squeeze|OBSIDIAN
vec4 fx_obsidian(vec2 p, float t) {
    float d = sd(p);
    vec3 v = vor(p * vec2(3.0, 4.0)), w = vor(p * 9.0);
    float a = v.z * 6.28, l = 0.5 + 0.5 * sin((p.x * cos(a) + p.y * sin(a)) * 9.0 + v.z * 20.0 + t * 2.6179939), e = smoothstep(0.035, 0.0, v.y - v.x);
    vec3 c = vec3(0.03, 0.03, 0.05) + vec3(0.42, 0.40, 0.58) * pow(l, 5.0) + vec3(0.55, 0.55, 0.70) * e * 0.6 + vec3(0.3) * smoothstep(0.02, 0.0, w.y - w.x) * smoothstep(0.05, 0.0, d);
    c += vec3(0.7, 0.7, 0.9) * smoothstep(0.018, 0.0, d) * (0.4 + 0.6 * l);
    return lit(lay(c, ink(d)), vec3(0.22, 0.12, 0.35) * glow(d, 0.10) * (1.0 - ink(d)) * 0.8);
}
//@ copper|Old copper|Gems|Letterhead|Copper
vec4 fx_copper(vec2 p, float t) {
    float d = sd(p), n = fbm(p * 4.0), m = fbm(p * 15.0), pt = smoothstep(0.42, 0.62, n * 0.7 + m * 0.35 + 0.10 * smoothstep(0.05, 0.0, d));
    vec3 b = nrm(p, 0.06), cu = mix(vec3(0.42, 0.15, 0.06), vec3(1.0, 0.62, 0.38), clamp(0.45 + 0.6 * b.y + 0.12 * sin(p.y * 9.0), 0.0, 1.0)) + vec3(1.0, 0.75, 0.55) * (sweep(p, t, 0.14) * 0.6 + 0.6 * spec(b, vec3(-0.5, 0.9, 0.5), 16.0));
    vec3 c = mix(cu, mix(vec3(0.18, 0.45, 0.40), vec3(0.55, 0.85, 0.75), m) * (0.85 + 0.3 * b.y), pt);
    return plain(d, c, vec3(0.10, 0.10, 0.08), 0.028);
}
//@ carbon|Carbon fiber|Gems|Skyscraper|CARBON
vec4 fx_carbon(vec2 p, float t) {
    vec2 q = p * 15.0;
    vec2 b = floor(q);
    vec2 f = q - b;
    float d = sd(p), k = step(0.25, fract((b.x + b.y) * 0.5)), th = k > 0.5 ? f.x : f.y, ln = k > 0.5 ? f.y : f.x;
    float s = (0.25 + 0.75 * sin(ln * 3.1415927)) * (0.8 + 0.2 * sin(th * 25.0)), hl = pow(0.5 + 0.5 * sin(p.x * 1.6 - p.y * 1.2 - t * 2.6179939), 4.0);
    vec3 c = vec3(0.07, 0.075, 0.085) + vec3(0.20, 0.21, 0.24) * s * (0.30 + 0.35 * k + 0.9 * hl) + vec3(0.6) * spec(nrm(p, 0.04), vec3(-0.5, 0.9, 0.5), 14.0);
    return over(plain(d, c, vec3(0.75, 0.05, 0.08), 0.022), lay(vec3(0.02), ink(d + 0.045)));
}
//@ mercury|Mercury|Gems|Marshmallow|Mercury
vec4 fx_mercury(vec2 p, float t) {
    float e = 0.012, T = t * 2.6179939;
    float d = sd(p) + 0.030 + 0.022 * sin(p.x * 9.0 + T) * sin(p.y * 8.0 - T);
    vec2 g = vec2(0.0, 0.0);
    for (int i = 0; i < 7; i++) {
        float f = float(i), u = fract(t / 2.4 + f * 0.37);
        d = smax(d, 0.055 - length(p - vec2(uW * (0.08 + 0.14 * f), 0.5 + 0.72 * sin(6.2831853 * u) * (0.7 + 0.3 * h21(vec2(f, 1.0))))), 0.09);
    }
    g = grd(p);
    float k = clamp(1.0 - d / 0.075, 0.0, 1.0), y = g.y * k + 0.35 * sin(p.x * 3.0 + p.y * 4.0 + T);
    vec3 c = mix(vec3(0.12, 0.13, 0.18), vec3(0.92, 0.95, 1.0), smoothstep(-0.55, 0.55, y)) + vec3(0.6) * smoothstep(0.08, 0.0, abs(y - 0.25)) - vec3(0.35) * smoothstep(0.10, 0.0, abs(y + 0.10));
    return lit(lay(c, ink(d)), vec3(0.10, 0.12, 0.16) * glow(d, e * 7.0) * (1.0 - ink(d)));
}
//@ rosegold|Rose gold|Gems|Champagne Toast|Rose Gold
vec4 fx_rosegold(vec2 p, float t) {
    float d = sd(p) + 0.018, k = fract(p.x * 0.35 + p.y * 0.5 - t / 2.4), g = h21(floor(p * 75.0));
    vec3 c = ramp3(vec3(0.62, 0.30, 0.28), vec3(0.95, 0.66, 0.60), vec3(1.0, 0.93, 0.88), clamp(0.5 + 0.5 * sin(k * 6.2831853) + 0.25 * nrm(p, 0.04).y, 0.0, 1.0));
    c += vec3(1.0, 0.9, 0.85) * step(0.93, g) * (0.5 + 0.5 * sin(t * 5.2359878 + g * 900.0));
    vec3 f = flake(p, 2.2, vec2(0.0, 0.0), 6.0);
    float s = twk(vec2(f.x, f.y), 0.45) * pow(max(sin(t * 2.6179939 + f.z * 30.0), 0.0), 8.0) * step(0.4, f.z);
    return lit(lay(c, ink(d)), vec3(1.0, 0.75, 0.68) * (0.28 * glow(d, 0.08) * (1.0 - ink(d)) + s));
}

//@ handheld|Handheld|Screens|Blob Grid|HANDHELD
vec4 fx_handheld(vec2 p, float t) {
    float s = 0.036, pg = card(p, 0.32);
    vec2 b = floor(p / s);
    vec2 m = (b + vec2(0.5, 0.5)) * s;
    vec2 f = abs(p - m) / s;
    float g = smoothstep(0.50, 0.42, max(f.x, f.y)), d = sd(m), chk = abs(fract(b.x * 0.5) - fract(b.y * 0.5)) * 2.0, y = m.y + 0.25 * sin(t * 2.6179939 + m.x);
    float l = d > 0.0 ? (y > 0.65 ? 2.0 : (y > 0.4 ? 2.0 + chk : 3.0)) : (sd(m + vec2(-s * 2.0, s * 2.0)) > 0.0 ? 1.0 : 0.0);
    vec3 c = mix(vec3(0.62, 0.70, 0.20), vec3(0.08, 0.20, 0.10), l / 3.0);
    return lay(mix(vec3(0.55, 0.62, 0.20), c, 0.35 + 0.65 * g), ink(pg));
}
//@ dither|Dither|Screens|Common Ground|1-BIT
vec4 fx_dither(vec2 p, float t) {
    float s = 0.030;
    vec2 b = floor(p / s);
    vec2 m = (b + vec2(0.5, 0.5)) * s;
    float x = fract(b.x * 0.25) * 4.0, y = fract(b.y * 0.25) * 4.0, x1 = floor(x * 0.5), y1 = floor(y * 0.5), x0 = x - x1 * 2.0, y0 = y - y1 * 2.0;
    float th = (abs(x0 - y0) * 2.0 + y0 + (abs(x1 - y1) * 2.0 + y1) * 0.25 + 0.125) / 4.0;
    float d = sd(m), v = d > 0.0 ? 0.55 + 0.55 * sin(m.x * 1.8 + m.y * 3.0 - t * 2.6179939) : 0.0, on = step(th, v);
    float ed = step(0.0, d) * step(d, s * 1.1);
    return over(lay(vec3(1.0, 0.98, 0.92), max(on, ed) * step(0.0, d)), lay(vec3(0.10, 0.08, 0.16), step(-0.05, d)));
}
//@ terminal|Amber terminal|Screens|Index Card|READY.
vec4 fx_terminal(vec2 p, float t) {
    float d = sd(p), pg = card(p, 0.36), sl = 0.65 + 0.35 * sin(p.y * 150.0), roll = smoothstep(0.25, 0.0, fract(p.y * 0.4 + t / 2.4)), cur = min(min(p.x - uW - 0.08, uW + 0.24 - p.x), min(p.y, 0.95 - p.y));
    float a = max(ink(d), ink(cur) * step(0.5, fract(t / 1.2)));
    vec3 c = vec3(1.0, 0.62, 0.10) * (a * sl * (0.85 + 0.35 * roll) + 0.35 * glow(d, 0.07) + 0.05 + 0.05 * roll) + vec3(0.4, 0.25, 0.1) * a * sl;
    return lay(c * smoothstep(0.0, 0.25, pg + 0.05), ink(pg));
}
//@ scope|Oscilloscope|Screens|Glass Elevator|SIGNAL
vec4 fx_scope(vec2 p, float t) {
    float pg = card(p, 0.34), u = lp(t), x = u * (uW + 0.8) - 0.4, age = fract((x - p.x) / (uW + 0.8)), d = sd(p);
    float w = 0.018 * sin(p.x * 60.0 + t * 15.7079633) * smoothstep(0.25, 0.0, age), l = abs(sd(p + vec2(0.0, w)) - 0.015);
    vec2 g = abs(vec2(fract(p.x * 4.0) - 0.5, fract(p.y * 4.0) - 0.5));
    vec3 c = vec3(0.01, 0.06, 0.05) + vec3(0.04, 0.16, 0.13) * step(0.5 - uPx * 3.0, max(g.x, g.y));
    c += vec3(0.25, 1.0, 0.70) * (smoothstep(0.020, 0.004, l) + 0.40 * exp(-l / 0.035)) * (0.30 + 0.70 * exp(-age * 3.0));
    c += vec3(0.6, 1.0, 0.85) * smoothstep(0.012, 0.0, abs(p.x - x)) * (0.25 + 0.75 * ink(d + 0.02));
    return lay(c, ink(pg));
}
//@ radar|Radar|Screens|Skyscraper|RADAR
vec4 fx_radar(vec2 p, float t) {
    vec2 g = p - vec2(uW * 0.5, 0.5);
    float pg = card(p, 0.34), l = length(g), a = fract(atan(g.y, g.x) / 6.2831853 + t / 2.4), tail = pow(a, 3.0), d = sd(p);
    float rg = smoothstep(uPx * 1.5, 0.0, abs(fract(l * 2.5) - 0.5) / 2.5) * 0.35 + smoothstep(uPx * 1.2, 0.0, min(abs(g.x), abs(g.y))) * 0.35;
    vec3 c = vec3(0.01, 0.07, 0.03) + vec3(0.05, 0.55, 0.20) * (rg + tail * 0.45) + vec3(0.35, 1.0, 0.45) * ink(d) * (0.22 + 0.95 * tail);
    c += vec3(0.25, 0.9, 0.35) * smoothstep(0.02, 0.0, abs(d)) * 0.35 + vec3(0.7, 1.0, 0.7) * step(0.985, a);
    return lay(c, ink(pg));
}
//@ deadchannel|Dead channel|Screens|Common Ground|NO SIGNAL
vec4 fx_deadchannel(vec2 p, float t) {
    float st = floor(lp(t) * 24.0 + 0.01), pg = card(p, 0.32), tear = smoothstep(0.14, 0.0, abs(fract(p.y * 0.55 + t / 2.4) - 0.5));
    vec2 q = p + vec2(0.10 * tear * sin(p.y * 30.0), 0.0);
    float n = h21(floor(p * vec2(38.0, 55.0)) + vec2(st * 7.0, st * 13.0)), d = sd(q + vec2((n - 0.5) * 0.05, 0.0));
    float v = mix(n * 0.38 + 0.08, 0.60 + 0.38 * n, ink(d)) * (0.85 + 0.15 * sin(p.y * 180.0)) + 0.14 * tear;
    return lay(vec3(0.94, 0.98, 1.05) * v, ink(pg));
}
//@ wireframe|Wireframe|Screens|Tin Roof|VECTOR
vec4 fx_wireframe(vec2 p, float t) {
    float a = 0.12 * sin(t * 2.6179939), b = 0.10 + 0.04 * cos(t * 2.6179939), l1 = abs(sd(p)), l2 = abs(sd(p + vec2(a, -b))), g = 0.0;
    for (int i = 1; i < 6; i++) { float k = float(i) / 6.0; g = max(g, 0.30 * smoothstep(uPx * 1.6, 0.0, abs(sd(p + vec2(a, -b) * k)))); }
    vec3 c = vec3(0.20, 1.0, 0.85) * (smoothstep(uPx * 2.0, uPx * 0.4, l1) + 0.35 * exp(-l1 / 0.035)) + vec3(0.75, 0.25, 1.0) * (smoothstep(uPx * 1.8, uPx * 0.3, l2) * 0.8 + g);
    return vec4(c, 0.45 * ink(sd(p)));
}
//@ loading|Loading bar|Screens|Corner Office|LOADING
vec4 fx_loading(vec2 p, float t) {
    float u = lp(t), k = clamp(u * 1.25, 0.0, 1.0), d = sd(p), x = k * uW, on = step(p.x, x), s = step(0.5, fract((p.x + p.y) * 4.0 - t / 0.6));
    vec3 c = mix(vec3(0.16, 0.18, 0.24), mix(vec3(0.10, 0.62, 0.95), vec3(0.25, 0.78, 1.0), s), on);
    float bar = min(min(p.x, uW - p.x), min(p.y + 0.30, -0.18 - p.y));
    vec4 r = over(plain(d, c, vec3(0.75, 0.88, 1.0), 0.022), lay(vec3(0.75, 0.88, 1.0), ink(bar + 0.030) - ink(bar + 0.012)));
    r = over(r, lay(vec3(0.25, 0.80, 1.0), ink(bar - 0.004) * on));
    return lit(r, vec3(0.7, 0.9, 1.0) * exp(-abs(p.x - x) / 0.03) * ink(d) * step(u, 0.8) + vec3(0.6) * ink(d) * smoothstep(0.12, 0.0, abs(u - 0.84)));
}
//@ nightvision|Night vision|Screens|Carbon Copy|SCOUT
vec4 fx_nightvision(vec2 p, float t) {
    float st = floor(lp(t) * 24.0 + 0.01), d = sd(p), l = length(vec2((p.x - uW * 0.5) / (uW * 0.5 + 0.40), (p.y - 0.5) / 0.92)), n = h21(floor(p * 60.0) + vec2(st * 3.0, st * 5.0));
    float x = abs(p.x - uW * 0.5), y = abs(p.y - 0.5), v = 0.16 + 0.10 * fbm(p * 3.0) + 0.72 * smoothstep(-0.02, 0.05, d) + 0.22 * glow(d, 0.13) + 0.16 * (n - 0.5);
    float hair = max(smoothstep(uPx, 0.0, x) * step(0.60, y), smoothstep(uPx, 0.0, y) * step(uW * 0.5 + 0.08, x));
    vec3 c = vec3(0.22, 1.0, 0.35) * v * (0.88 + 0.12 * sin(p.y * 170.0)) + vec3(0.25, 0.3, 0.25) * smoothstep(0.75, 1.0, v) - vec3(0.2) * hair;
    return lay(clamp(c, 0.0, 1.0) * smoothstep(1.0, 0.82, l), smoothstep(1.02, 0.99, l));
}
//@ cmyk|Misprint|Screens|Newsprint|MISPRINT
vec4 fx_cmyk(vec2 p, float t) {
    float pg = card(p, 0.30), T = t * 2.6179939;
    vec3 o = vec3(0.96, 0.94, 0.88);
    for (int i = 0; i < 3; i++) {
        float f = float(i);
        vec2 s = vec2(cos(T + f * 2.1), sin(T + f * 2.1)) * 0.032;
        vec2 q = rot(p, 0.26 + f * 0.52) * 19.0;
        float k = sd(p + s), dt = 0.78 * clamp(0.55 + 0.45 * sin(p.y * 3.0 + f * 2.0), 0.35, 1.0) - length(q - floor(q) - vec2(0.5, 0.5));
        vec3 c = i == 0 ? vec3(0.05, 0.68, 0.92) : (i == 1 ? vec3(0.93, 0.10, 0.52) : vec3(1.0, 0.90, 0.10));
        o = o * mix(vec3(1.0), c, ink(k) * smoothstep(-0.06, 0.06, dt));
    }
    return lay(o, ink(pg));
}

//@ portal|Portal|Magic and space|Common Ground|PORTAL
vec4 fx_portal(vec2 p, float t) {
    vec2 g = vec2((p.x - uW * 0.5) / (uW * 0.5 + 0.35), (p.y - 0.5) / 0.95);
    float l = length(g), a = atan(g.y, g.x) / 6.2831853, s = fbm(vec2(fract(a + l * 0.9 - t / 2.4) * 7.0, l * 5.0)), e = l + 0.08 * (vn(vec2(a * 14.0 + 20.0, t * 2.0)) - 0.5), rim = smoothstep(0.16, 0.0, abs(e - 0.90)), d = sd(p);
    vec3 c = mix(vec3(0.03, 0.02, 0.16), vec3(0.10, 0.45, 0.95), smoothstep(0.40, 0.75, s) * smoothstep(0.0, 0.7, l));
    vec4 r = lit(lay(c, smoothstep(0.93, 0.90, e)), vec3(0.35, 0.75, 1.0) * rim + vec3(0.05, 0.15, 0.35) * smoothstep(1.35, 0.9, l) * step(0.9, e));
    return over(lit(plain(d, vec3(0.92, 0.98, 1.0), vec3(0.02, 0.05, 0.20), 0.045), vec3(0.0, 0.0, 0.0)), r);
}
//@ magiccircle|Summoning circle|Magic and space|Old Orchard|SUMMON
vec4 fx_magiccircle(vec2 p, float t) {
    vec2 g = vec2((p.x - uW * 0.5) / (uW * 0.5 + 0.32), (p.y - 0.42) / 0.88);
    float l = length(g), a = atan(g.y, g.x) / 6.2831853, T = t / 2.4, c = 0.0, w = 0.013;
    c += smoothstep(w, 0.0, abs(l - 0.98)) + smoothstep(w, 0.0, abs(l - 0.80));
    float n = (a + T / 12.0) * 24.0, id = floor(n);
    vec2 q = vec2((fract(n) - 0.5) * 1.6, (l - 0.89) / 0.075);
    c += step(abs(q.y), 0.75) * step(abs(q.x), 0.45) * max(smoothstep(0.20, 0.10, abs(q.x - (h21(vec2(id, 1.0)) - 0.5) * 0.5)), smoothstep(0.25, 0.12, abs(q.y - (h21(vec2(id, 4.0)) - 0.5) + q.x * (h21(vec2(id, 7.0)) - 0.5) * 3.0)));
    for (int i = 0; i < 6; i++) {
        float x = (float(i) / 6.0 - T / 6.0) * 6.2831853, y = x + 2.0943951;
        c += 0.7 * smoothstep(w, 0.0, seg(g, vec2(cos(x), sin(x)) * 0.79, vec2(cos(y), sin(y)) * 0.79));
    }
    float d = sd(p), pu = 0.75 + 0.25 * sin(t * 2.6179939);
    vec4 r = vec4(vec3(1.0, 0.45, 0.15) * (min(c, 1.2) * pu + 0.14 * smoothstep(1.1, 0.4, l)), 0.0);
    return over(plain(d, mix(vec3(1.0, 0.65, 0.25), vec3(1.0, 0.95, 0.80), clamp(p.y, 0.0, 1.0)), vec3(0.18, 0.03, 0.02), 0.055), r);
}
//@ warpspeed|Warp speed|Magic and space|Side Street|WARP
vec4 fx_warpspeed(vec2 p, float t) {
    vec2 c = vec2(uW * 0.5, 0.5);
    vec2 g = p - c;
    float l = length(g) + 0.001, an = atan(g.y, g.x) * 22.0, s = 0.0, d = sd(p), m = 0.0;
    for (int i = 0; i < 2; i++) {
        float id = floor(an * (1.0 + 0.5 * float(i))), h = h21(vec2(id, 3.0 + float(i))), u = fract(log(l + 0.05) * 0.45 + h * 5.0 - t / 1.2), w = abs(fract(an * (1.0 + 0.5 * float(i))) - 0.5);
        s += step(0.35, h) * smoothstep(0.55, 1.0, u) * smoothstep(0.45, 0.05, w) * smoothstep(0.10, 0.6, l) * smoothstep(uW * 0.5 + 0.55, uW * 0.4, l);
    }
    for (int i = 1; i < 14; i++) { float k = float(i) / 14.0; m = max(m, step(0.0, sd(c + g / (1.0 + 0.40 * k))) * (1.0 - k)); }
    vec4 r = vec4(vec3(0.65, 0.80, 1.0) * s + vec3(0.15, 0.35, 0.95) * m * 0.8, m * 0.4);
    return over(lay(mix(vec3(0.60, 0.80, 1.0), vec3(1.0), clamp(p.y, 0.0, 1.0)), ink(d)), r);
}
//@ fairydust|Fairy dust|Magic and space|Love Letter|Wishes
vec4 fx_fairydust(vec2 p, float t) {
    float u = lp(t), x = u * (uW + 1.4) - 0.5, y = 0.55 + 0.45 * sin(x * 2.6), d = sd(p), near2 = exp(-abs(p.x - x) * 1.8);
    vec4 r = lit(lay(mix(vec3(0.70, 0.55, 0.95), vec3(1.0, 0.92, 0.98), clamp(p.y, 0.0, 1.0)) + vec3(0.6, 0.5, 0.2) * near2, ink(d + 0.012)), vec3(0.35, 0.20, 0.50) * glow(d, 0.12) * 0.6 * (1.0 - ink(d)));
    for (int i = 0; i < 3; i++) {
        float z = 5.0 + 3.0 * float(i);
        vec3 f = flake(p, z, vec2(0.0, -t * 0.9), 3.0 + float(i));
        float a = (x - p.x) / 1.5, ty = abs(p.y - 0.55 - 0.45 * sin(p.x * 2.6) + 0.3 * clamp(a, 0.0, 1.0));
        r = lit(r, vec3(1.0, 0.88, 0.50) * twk(vec2(f.x, f.y), 0.45) * step(0.35, f.z) * step(0.0, a) * smoothstep(1.0, 0.0, a) * smoothstep(0.42, 0.05, ty) * (0.5 + 0.5 * sin(t * 15.0 + f.z * 60.0)));
    }
    return lit(r, vec3(1.0, 0.95, 0.75) * twk(p - vec2(x, y), 0.30) * 1.3);
}
//@ forcefield|Force field|Magic and space|Tin Roof|SHIELD
vec4 fx_forcefield(vec2 p, float t) {
    float d = sd(p), l = length(vec2((p.x - uW * 0.5) / (uW * 0.5 + 0.38), (p.y - 0.5) / 0.92));
    vec3 h = hexa(p * 5.0);
    float u = lp(t);
    vec2 hit = p - vec2(uW * 0.82, 0.85);
    float r0 = length(hit), w = exp(-sq((r0 - u * 3.2) * 4.0)) * (1.0 - u), e = smoothstep(0.07, 0.01, h.x), in1 = smoothstep(1.0, 0.98, l);
    float a = in1 * (0.10 + 0.55 * smoothstep(0.55, 1.0, l) + 0.9 * w * (0.4 + 0.6 * h.y)) * (0.25 + 0.75 * e);
    vec4 r = plain(d, mix(vec3(0.45, 0.52, 0.62), vec3(0.92, 0.96, 1.0), clamp(p.y, 0.0, 1.0)), vec3(0.05, 0.08, 0.14), 0.035);
    return lit(r, vec3(0.15, 0.80, 1.0) * (a + smoothstep(0.035, 0.0, abs(l - 0.99)) * 0.8) + vec3(0.8, 0.95, 1.0) * exp(-r0 * 7.0) * exp(-u * 7.0));
}
//@ plasma|Plasma|Magic and space|Jazz Cellar|PLASMA
vec4 fx_plasma(vec2 p, float t) {
    float T = t * 2.6179939, v = sin(p.x * 3.0 + T) + sin(p.y * 5.0 - T) + sin((p.x + p.y) * 3.5 + T) + sin(length(p - vec2(uW * 0.5 + sin(T), 0.5 + 0.5 * cos(T))) * 6.0), d = sd(p);
    vec3 c = vec3(0.5 + 0.5 * sin(v * 1.6), 0.35 + 0.35 * sin(v * 1.6 + 2.1), 0.6 + 0.4 * sin(v * 1.6 + 4.2));
    return lit(plain(d, c + vec3(0.25) * smoothstep(0.025, 0.0, d), vec3(0.06, 0.0, 0.15), 0.03), c * glow(d, 0.13) * 0.55 * (1.0 - ink(d + 0.03)));
}
//@ eclipse|Eclipse|Magic and space|Champagne Toast|ECLIPSE
vec4 fx_eclipse(vec2 p, float t) {
    float a = sin(t * 2.6179939), d = sd(p) + 0.012;
    vec2 s = p - vec2(uW * 0.5, 0.5);
    vec2 m = s - vec2(0.55 * a, 0.0);
    float l = length(s), k = smoothstep(0.55, 0.0, abs(a)), an = atan(s.y, s.x), ray = 0.65 + 0.5 * vn(vec2(an * 4.0 + 20.0, 1.0)) * vn(vec2(an * 9.0 + 40.0, t));
    vec4 r = vec4(vec3(1.0, 0.72, 0.35) * smoothstep(0.52, 0.50, l) * 0.95, 0.0);
    r = lit(r, vec3(1.0, 0.85, 0.65) * exp(-max(l - 0.5, 0.0) * 4.0) * step(0.5, l) * (0.25 + 0.75 * k) * ray);
    r = over(lay(vec3(0.02, 0.02, 0.04), smoothstep(0.515, 0.50, length(m))), r);
    r = lit(r, vec3(1.0) * k * twk(s - vec2(0.36, 0.36), 0.5) * 0.9);
    return over(lay(vec3(1.0, 0.95, 0.86), ink(d)), over(lay(vec3(0.02, 0.01, 0.03), 0.65 * smoothstep(-0.10, 0.0, d)), r));
}
//@ constellation|Constellation|Magic and space|Grand Lobby|ORION
vec4 fx_constellation(vec2 p, float t) {
    float s = 0.145, d = sd(p), g = 0.0, st = 0.0;
    vec2 b = floor(p / s);
    vec2 pt[9];
    float on[9];
    int n = 0;
    for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) {
        vec2 c = b + vec2(float(x), float(y));
        vec2 m = (c + vec2(0.5, 0.5)) * s;
        vec2 e = grd(m);
        pt[n] = m - e * (sd(m) - 0.02) * (1.0 / max(dot(e, e), 0.3));
        on[n] = step(abs(sd(m)), s * 0.62) * step(0.0, sd(pt[n]) + 0.02);
        float l = length(p - pt[n]), tw = 0.65 + 0.35 * sin(t * 5.2359878 + h21(c) * 40.0);
        st = max(st, on[n] * tw * (smoothstep(0.022, 0.008, l) + 0.5 * exp(-l / 0.022)));
        n++;
    }
    for (int i = 0; i < 9; i++) if (i != 4) g = max(g, on[4] * on[i] * smoothstep(uPx * 1.3, 0.0, seg(p, pt[4], pt[i])) * step(length(pt[4] - pt[i]), s * 1.35));
    vec3 f = flake(p, 6.0, vec2(0.0, 0.0), 2.0);
    float sky = step(0.75, f.z) * smoothstep(0.08, 0.02, length(vec2(f.x, f.y))) * zone(p, 0.4) * (0.4 + 0.3 * sin(t * 2.6179939 + f.z * 90.0));
    return lit(lay(vec3(0.14, 0.18, 0.45), 0.55 * smoothstep(-0.04, 0.03, d)), vec3(0.90, 0.95, 1.0) * (st * 1.2 + sky) + vec3(0.45, 0.60, 1.0) * g * 0.75);
}
//@ comet|Comet|Magic and space|Northbound|COMET
vec4 fx_comet(vec2 p, float t) {
    float a = t * 2.6179939, d = sd(p), tr = 0.0, hd = 0.0, li = 0.0;
    for (int i = 0; i < 30; i++) {
        float k = float(i) / 30.0, b = a - k * 2.2;
        vec2 c = vec2(uW * 0.5 + (uW * 0.5 + 0.28) * cos(b), 0.5 + 0.66 * sin(b));
        float l = length(p - c), w = 0.10 * (1.0 - k) + 0.02;
        tr = max(tr, smoothstep(w, 0.0, l) * (1.0 - k) * (0.6 + 0.5 * vn(p * 16.0 - vec2(t * 4.0, 0.0))));
        if (i == 0) { hd = exp(-l * 14.0) * 1.5 + twk(p - c, 0.35); li = exp(-l * 1.6); }
    }
    vec4 r = plain(d, mix(vec3(0.12, 0.15, 0.40), vec3(0.35, 0.42, 0.75), clamp(p.y, 0.0, 1.0)) + vec3(0.55, 0.75, 1.0) * li * (0.5 + smoothstep(0.05, 0.0, d)), vec3(0.03, 0.04, 0.12), 0.035);
    return lit(r, vec3(0.35, 0.70, 1.0) * tr + vec3(0.95, 1.0, 1.0) * hd);
}
//@ poison|Poison|Magic and space|Moth Wing|Poison
vec4 fx_poison(vec2 p, float t) {
    float d = sd(p), n = fbm(vec2(p.x * 2.2 + 0.3 * sin(t * 1.3), p.y * 2.0 - t * 0.9)), hz = smoothstep(0.42, 0.78, n) * smoothstep(-0.55, -0.03, d);
    vec3 c = mix(vec3(0.24, 0.05, 0.36), vec3(0.62, 0.95, 0.15), smoothstep(0.30, 0.70, fbm(p * 5.0 + vec2(0.0, -t * 0.7)))) + vec3(0.6, 0.9, 0.3) * smoothstep(0.03, 0.0, d);
    vec4 r = over(plain(d, c, vec3(0.08, 0.02, 0.12), 0.025), lay(vec3(0.38, 0.62, 0.10), hz * 0.55));
    for (int i = 0; i < 3; i++) {
        float z = 3.2 + 1.6 * float(i);
        vec3 f = flake(p + vec2(0.05 * sin(p.y * 7.0 + t * 3.0), 0.0), z, vec2(0.0, t * (1.2 + 0.5 * float(i))), 5.0 + float(i));
        float l = length(vec2(f.x, f.y)), R = 0.12 + 0.18 * fract(f.z * 13.0);
        r = over(lay(vec3(0.75, 1.0, 0.30), step(0.66, f.z) * zone(p, 0.4) * (0.25 * smoothstep(R, R - 0.03, l) + 0.75 * smoothstep(0.05, 0.02, abs(l - R)))), r);
    }
    return r;
}

//@ spinner|Spin|Letter moves|Poker Chip|SPIN|L
vec4 fx_spinner(vec2 p, float t) {
    float u = lp(t), d = -1.0, y = 0.0;
    for (int i = 0; i < uN; i++) {
        float k = clamp((u - 0.45 * float(i) / float(uN)) / 0.45, 0.0, 1.0), a = -6.2831853 * smoothstep(0.0, 1.0, k);
        vec2 q = mid(i) + rot(p - mid(i), a) * (1.0 + 0.35 * sin(k * 3.1415927));
        float e = ltr(i, q);
        if (e > d) { d = e; y = q.y; }
    }
    return face(d, y, vec3(1.0, 0.55, 0.45), vec3(0.75, 0.08, 0.18));
}
//@ domino|Dominoes|Letter moves|Skyscraper|DOMINO|L
vec4 fx_domino(vec2 p, float t) {
    float u = lp(t);
    vec4 r = vec4(0.0);
    for (int i = 0; i < uN; i++) {
        float f = float(i) / float(uN), a = 0.72 * smoothstep(0.0, 0.10, u - 0.08 - 0.32 * f) * (1.0 - smoothstep(0.0, 0.14, u - 0.62 - 0.18 * f));
        vec2 v = vec2(letter(i).y, 0.0);
        vec2 q = v + rot(p - v, -a);
        r = over(face(ltr(i, q), q.y, hue(0.55 + 0.09 * float(i)) * 0.35 + vec3(0.65), hue(0.55 + 0.09 * float(i)) * 0.8), r);
    }
    float fl = min(min(p.x + 0.35, uW + 0.6 - p.x), min(-0.05 - p.y, p.y + 0.085));
    return over(r, lay(vec3(0.35, 0.36, 0.45), ink(fl)));
}
//@ stretch|Stretch|Letter moves|Beanpole|Stretchy|L
vec4 fx_stretch(vec2 p, float t) {
    float d = -1.0, y = 0.0, f = 0.0;
    for (int i = 0; i < uN; i++) {
        float s = 1.0 + 0.42 * sin(t * 2.6179939 - float(i) * 0.75), w = 1.0 / (0.62 + 0.38 * s);
        vec2 q = vec2(mid(i).x + (p.x - mid(i).x) / w, p.y / s);
        float e = ltr(i, q) * min(s, 1.0);
        if (e > d) { d = e; y = q.y; f = float(i); }
    }
    return face(d, y, vec3(0.65, 1.0, 0.85), hue(0.45 + 0.02 * f) * 0.7);
}
//@ zoomwave|Zoom wave|Letter moves|Slow Sunday|ZOOMIES|L
vec4 fx_zoomwave(vec2 p, float t) {
    float u = lp(t) * (float(uN) + 3.0) - 2.0;
    vec4 r = vec4(0.0);
    for (int i = 0; i < uN; i++) {
        float k = exp(-sq((float(i) - u) * 0.9)), s = 1.0 + 0.55 * k;
        vec2 q = mid(i) + (p - mid(i)) / s;
        vec4 f = face(ltr(i, q) * s, q.y, mix(vec3(0.55, 0.65, 1.0), vec3(1.0, 1.0, 0.70), k), mix(vec3(0.20, 0.22, 0.70), vec3(1.0, 0.55, 0.10), k));
        if (float(i) < u + 0.5) r = over(f, r); else r = over(r, f);
    }
    return r;
}
//@ peek|Peekaboo|Letter moves|Rubber Duck|PEEK|L
vec4 fx_peek(vec2 p, float t) {
    float d = -1.0, y = 0.0, f = 0.0, gr = min(min(p.x + 0.35, uW + 0.35 - p.x), min(0.02 - p.y, p.y + 0.22));
    for (int i = 0; i < uN; i++) {
        float a = clamp(0.75 + 1.3 * sin(t * 2.6179939 - float(i) * 0.9), 0.0, 1.0), h = -1.15 * (1.0 - a * a * (3.0 - 2.0 * a));
        float e = ltr(i, p - vec2(0.0, h));
        if (e > d) { d = e; y = p.y - h; f = float(i); }
    }
    vec4 r = face(d, y, hue(0.12 + 0.13 * f) * 0.4 + vec3(0.6), hue(0.08 + 0.13 * f) * 0.9) * ink(p.y);
    float bl = 0.05 * abs(fract(p.x * 14.0) - 0.5) * 2.0;
    return over(lay(vec3(0.25, 0.62, 0.22) * (0.8 + 0.5 * step(-0.05, p.y)), max(ink(gr), step(-0.35, p.x) * step(p.x, uW + 0.35) * step(-0.01, p.y) * ink(bl - p.y + 0.02))), r);
}
//@ shuffle|Shuffle|Letter moves|Name Tile|SHUFFLE|L
vec4 fx_shuffle(vec2 p, float t) {
    float u = lp(t), k = smoothstep(0.05, 0.35, u) * (1.0 - smoothstep(0.60, 0.92, u)), d = -1.0, y = 0.0, top = -1.0;
    for (int i = 0; i < uN; i++) {
        int j = uN - 1 - i;
        float lift = sin(k * 3.1415927) * (i < j ? 0.62 : -0.62);
        if (i == j) lift = 0.0;
        vec2 m = mix(mid(i), mid(j), k) + vec2(0.0, lift);
        vec2 q = mid(i) + rot(p - m, 0.5 * lift);
        float e = ltr(i, q);
        if (e > -0.035) { d = e; y = q.y; top = 1.0; }
    }
    return top > 0.0 ? face(d, y, vec3(0.95, 0.98, 1.0), vec3(0.30, 0.62, 0.90)) : vec4(0.0);
}
//@ dance|Dance|Letter moves|Lollipop|Dance|L
vec4 fx_dance(vec2 p, float t) {
    float d = -1.0, y = 0.0, f = 0.0, T = t * 5.2359878;
    for (int i = 0; i < uN; i++) {
        float s = fract(float(i) * 0.5) > 0.2 ? 1.0 : -1.0, hop = abs(sin(T)) * 0.14, sq2 = 1.0 + 0.10 * cos(T * 2.0);
        vec2 v = vec2(mid(i).x, 0.0);
        vec2 q = rot(p - v - vec2(0.05 * s * sin(T), hop), 0.22 * s * sin(T));
        q = v + vec2(q.x * sq2 + 0.10 * s * sin(T) * q.y, q.y / sq2);
        float e = ltr(i, q);
        if (e > d) { d = e; y = q.y; f = s; }
    }
    return face(d, y, f > 0.0 ? vec3(1.0, 0.70, 0.90) : vec3(0.65, 0.95, 1.0), f > 0.0 ? vec3(0.88, 0.18, 0.55) : vec3(0.10, 0.50, 0.85));
}
//@ magnet|Magnet|Letter moves|Freight Yard|MAGNET|L
vec4 fx_magnet(vec2 p, float t) {
    float u = lp(t), v = max(u - 0.42, 0.0), k = u < 0.42 ? 1.0 - pow(u / 0.42, 4.0) : (0.22 * exp(-v * 11.0) * abs(sin(v * 38.0)) + smoothstep(0.88, 1.0, u)), hit = step(0.42, u) * exp(-v * 16.0), d = -1.0, y = 0.0;
    for (int i = 0; i < uN; i++) {
        float s = float(i) - 0.5 * float(uN - 1), a = (h21(vec2(float(i), 6.0)) - 0.5) * 1.6 * k;
        vec2 m = mid(i) + vec2(s * 0.34, (h21(vec2(float(i), 2.0)) - 0.5) * 0.7) * k;
        vec2 q = mid(i) + rot(p - m, a);
        float e = ltr(i, q);
        if (e > d) { d = e; y = q.y; }
    }
    float sp = burst(vec2((p.x - uW * 0.5) * 0.6, p.y - 0.5), 0.3 + v * 5.0, 22.0, 0.05, 3.0) * hit;
    return lit(face(d, y, vec3(0.95, 0.35, 0.30) + vec3(hit), vec3(0.62, 0.05, 0.08) + vec3(hit)), vec3(0.7, 0.85, 1.0) * sp * 1.5);
}
//@ slots|Slot machine|Letter moves|Common Ground|LUCKY|L
vec4 fx_slots(vec2 p, float t) {
    float u = lp(t), d = -1.0, y = 0.0, ok = 0.0, box = -1.0, bl = 0.0;
    for (int i = 0; i < uN; i++) {
        float st = 0.28 + 0.40 * float(i) / float(uN), k = clamp(u / st, 0.0, 1.0), pos = 7.0 * (1.0 - sq(1.0 - k)) * 1.0, w = (letter(i).y - letter(i).x) * 0.5 + 0.045, x = p.x - mid(i).x;
        float b = min(w - abs(x), 0.68 - abs(p.y - 0.5));
        box = max(box, b);
        if (b < 0.0) continue;
        float r = p.y + (7.0 - pos) * 1.4 + 0.2, n = floor(r / 1.4);
        int j = n < 0.5 ? i : int(h21(vec2(float(i), n)) * float(uN) * 0.999);
        d = ltr(j, vec2(x + mid(j).x, r - n * 1.4 - 0.2)); y = p.y; ok = step(0.99, k); bl = (1.0 - k);
    }
    float sh = 1.0 - 1.6 * sq(p.y - 0.5), fl = smoothstep(0.72, 0.76, u) * (0.5 + 0.5 * sin((u - 0.72) * 36.0)) * smoothstep(1.0, 0.94, u);
    vec3 c = mix(vec3(0.98, 0.96, 0.90), mix(vec3(0.80, 0.08, 0.10), vec3(1.0, 0.65, 0.05), fl), smoothstep(-0.02 - 0.12 * bl, 0.02 + 0.08 * bl, d)) * clamp(sh, 0.0, 1.0);
    return over(lay(c + vec3(0.0) * ok * y, ink(box)), lay(vec3(0.85, 0.62, 0.18), ink(card(p, 0.13) - 0.0) * step(abs(p.y - 0.5), 0.80)));
}
//@ leapfrog|Leapfrog|Letter moves|Beanpole|Ribbit|L
vec4 fx_leapfrog(vec2 p, float t) {
    float u = lp(t) * float(uN), d = -1.0, y = 0.0, g = 0.0;
    for (int i = 0; i < uN; i++) {
        float k = clamp(u - float(i), 0.0, 1.0), h = 4.0 * k * (1.0 - k), sqz = 1.0 - 0.28 * exp(-sq((u - float(i)) * 7.0)) - 0.28 * exp(-sq((u - float(i) - 1.0) * 7.0));
        vec2 m = mid(i);
        vec2 q = m + rot(p - m - vec2(0.0, 0.62 * h), -6.2831853 * smoothstep(0.1, 0.9, k));
        q = vec2(m.x + (q.x - m.x) * sqrt(sqz), q.y / sqz);
        float e = ltr(i, q);
        if (e > d) { d = e; y = q.y; g = h; }
    }
    return face(d, y, mix(vec3(0.70, 1.0, 0.40), vec3(1.0, 1.0, 0.65), g), vec3(0.10, 0.55, 0.20));
}

//@ curtain|Curtain|Reveals|Grand Lobby|SHOWTIME
vec4 fx_curtain(vec2 p, float t) {
    float a = smoothstep(-0.55, 0.75, -cos(t * 2.6179939)), w = (uW * 0.5 + 0.36) * (1.0 - 0.89 * a), x = min(p.x + 0.36, uW + 0.36 - p.x), pg = card(p, 0.36), d = sd(p), edge = w + 0.05 * sin(p.y * 4.0) * a - x;
    float f = 0.5 + 0.5 * sin(x / w * 32.0);
    vec3 cu = mix(vec3(0.28, 0.0, 0.03), vec3(0.85, 0.08, 0.12), f) * (0.75 + 0.3 * p.y), bg = vec3(0.05, 0.03, 0.06) + vec3(0.45, 0.36, 0.20) * exp(-sq((p.x - uW * 0.5) / (uW * 0.45))) * exp(-sq((p.y - 0.5) * 1.3));
    vec3 c = mix(mix(bg, vec3(1.0, 0.90, 0.60), ink(d + 0.01)), cu, ink(edge));
    float trim = 1.24 - 0.05 * abs(sin(p.x * 7.0));
    c = mix(c, vec3(0.95, 0.72, 0.25), step(trim, p.y));
    return lay(mix(c, vec3(0.55, 0.02, 0.06) * (0.7 + 0.3 * f), step(trim + 0.035, p.y)), ink(pg));
}
//@ iris|Iris|Reveals|Sunday Paper|The End
vec4 fx_iris(vec2 p, float t) {
    float a = 0.5 - 0.5 * cos(t * 2.6179939), R = (uW * 0.5 + 0.5) * smoothstep(0.05, 0.75, a) + 0.02, l = length(p - vec2(uW * 0.5, 0.5)), pg = card(p, 0.34), d = sd(p);
    float dust = step(0.9965, h21(floor(p * 45.0) + vec2(floor(t * 10.0), 3.0))), sc = smoothstep(0.004, 0.0, abs(p.x - uW * h21(vec2(floor(t * 5.0), 2.0))));
    vec3 c = mix(vec3(0.42, 0.38, 0.32), vec3(0.98, 0.95, 0.86), ink(d + 0.008)) + vec3(0.2) * (dust + sc * 0.6);
    return lay(mix(vec3(0.02, 0.02, 0.02), c * (1.0 - 0.4 * smoothstep(R - 0.35, R, l)), ink(R - l)), ink(pg));
}
//@ blinds|Blinds|Reveals|Venetian Blind|BLINDS
vec4 fx_blinds(vec2 p, float t) {
    float n = floor(p.y * 7.0), f = fract(p.y * 7.0) - 0.5, a = t * 2.6179939 - n * 0.35, c = 0.5 - 0.5 * cos(a), h = max(c, 0.04), k = abs(f) / (0.5 * h);
    vec2 q = vec2(p.x, (n + 0.5 + f / h) / 7.0);
    float d = sd(q), on = step(k, 1.0) * step(-0.001, p.y + 0.15);
    vec3 col = mix(vec3(0.95, 0.40, 0.22), vec3(1.0, 0.85, 0.40), clamp(q.y, 0.0, 1.0)) * (0.55 + 0.45 * c) + vec3(0.5) * smoothstep(0.5, 0.1, c) * smoothstep(0.02, 0.2, c);
    return lay(col, ink(d * h) * on);
}
//@ inkdrop|Ink bloom|Reveals|Silk Thread|Bloom
vec4 fx_inkdrop(vec2 p, float t) {
    float u = lp(t), pg = card(p, 0.34) - 0.02 * vn(p * 8.0), n = fbm(p * 4.0), m = fbm(p * 11.0), a = 0.0, d = sd(p);
    for (int i = 0; i < 5; i++) {
        float f = float(i), k = smoothstep(0.0, 0.75, u - 0.05 * f);
        a = max(a, smoothstep(0.0, 0.12, k * 0.85 - length(p - vec2(uW * (0.1 + 0.2 * f), 0.3 + 0.4 * h21(vec2(f, 3.0)))) + (n - 0.5) * 0.6 * k));
    }
    float bl = smoothstep(-0.14, 0.0, d + (m - 0.5) * 0.14) * a * 0.35 * smoothstep(1.0, 0.5, u), k2 = max(ink(d + (m - 0.5) * 0.025) * a, bl) * smoothstep(1.0, 0.92, u);
    return lay(mix(vec3(0.96, 0.94, 0.88) * (0.95 + 0.06 * vn(p * 50.0)), mix(vec3(0.05, 0.06, 0.20), vec3(0.15, 0.25, 0.55), m), k2), ink(pg));
}
//@ outline|Draw on|Reveals|Middle Name|Draw Me
vec4 fx_outline(vec2 p, float t) {
    float u = lp(t), d = sd(p), x = clamp(p.x / uW, 0.0, 1.0);
    vec2 g = grd(p);
    float an = atan(g.y, g.x) / 6.2831853 + 0.5, k = 0.55 * x + 0.40 * an, on = smoothstep(0.0, 0.02, u * 1.9 - k), l = abs(d - 0.012);
    float fill = smoothstep(0.55, 0.75, u - 0.10 * x) * smoothstep(1.0, 0.92, u), al = smoothstep(1.0, 0.92, u);
    vec4 r = lay(vec3(1.0, 0.82, 0.30), ink(d) * fill);
    r = over(lay(vec3(1.0, 0.95, 0.85), ink(0.012 - l) * on * al), r);
    return lit(r, vec3(1.0, 0.60, 0.20) * exp(-l / 0.03) * smoothstep(0.10, 0.0, abs(u * 1.9 - k)) * 1.2);
}
//@ focus|Focus|Reveals|Plainspoken|FOCUS
vec4 fx_focus(vec2 p, float t) {
    float b = 0.5 + 0.5 * cos(t * 2.6179939), w = uPx * 0.6 + 0.16 * smoothstep(0.15, 1.0, b), s = 0.05 * b;
    float r = smoothstep(-w, w, sd(p + vec2(s, 0.0))), g = smoothstep(-w, w, sd(p)), c = smoothstep(-w, w, sd(p - vec2(s, 0.0)));
    float x = abs(p.x - uW * 0.5) - uW * 0.5 - 0.28, y = abs(p.y - 0.5) - 0.78, fr = max(ink(0.012 - max(abs(x), y)) * step(0.55, abs(p.y - 0.5)), ink(0.012 - max(abs(y), x)) * step(uW * 0.5 + 0.05, abs(p.x - uW * 0.5)));
    return over(vec4(r, g, c, max(r, max(g, c))), lay(mix(vec3(0.25, 1.0, 0.35), vec3(0.75), smoothstep(0.05, 0.3, b)), fr * 0.9));
}
//@ doors|Sliding doors|Reveals|Loading Dock|ACCESS
vec4 fx_doors(vec2 p, float t) {
    float a = smoothstep(-0.35, 0.65, -cos(t * 2.6179939)), pg = card(p, 0.34), s = a * (uW * 0.5 + 0.30), sg = sign(p.x - uW * 0.5), op = abs(p.x - uW * 0.5) - s, d = sd(p);
    vec2 q = p - vec2(sg * s, 0.0);
    vec3 st = vec3(0.34, 0.37, 0.42) * (0.75 + 0.4 * vn(vec2(q.x * 3.0, q.y * 80.0)));
    st = mix(st, step(0.5, fract((q.x + q.y) * 4.0)) > 0.5 ? vec3(0.95, 0.75, 0.10) : vec3(0.08), step(op, 0.20));
    st = st * (1.0 - 0.6 * smoothstep(0.02, 0.0, abs(op - 0.21))) + vec3(0.3) * smoothstep(0.03, 0.0, abs(p.y - 1.05)) * 0.5;
    vec3 rm = vec3(0.03, 0.06, 0.09) + vec3(0.10, 0.45, 0.60) * glow(d, 0.16) + vec3(0.05, 0.20, 0.28) * p.y * 0.5;
    return lay(mix(mix(rm, vec3(0.80, 1.0, 1.0), ink(d)), st, ink(op)), ink(pg));
}
//@ spraypaint|Spray on|Reveals|Loading Dock|STENCIL
vec4 fx_spraypaint(vec2 p, float t) {
    float u = lp(t), x = u * 1.35 * (uW + 0.6) - 0.3, y = 0.5 + 0.42 * sin(x * 7.0), a = 0.0, d = sd(p), g = h21(floor(p * 75.0));
    for (int i = 0; i < 34; i++) {
        float xx = p.x + (float(i) / 33.0 - 0.5) * 1.1;
        if (xx < x) a += 0.30 * smoothstep(0.38, 0.0, length(p - vec2(xx, 0.5 + 0.42 * sin(xx * 7.0))));
    }
    a = clamp(a * 1.4, 0.0, 1.0) * smoothstep(1.0, 0.92, u);
    float on = smoothstep(g * 0.9, g * 0.9 + 0.25, a), mist = step(1.0 - 0.45 * a, g) * smoothstep(-0.14, -0.01, d) * (1.0 - ink(d)) * 0.7;
    vec4 r = lay(vec3(1.0, 0.45, 0.10) * (0.85 + 0.2 * g), max(ink(d) * on, mist));
    float l = length(p - vec2(x, y));
    return over(r, lay(vec3(1.0, 0.65, 0.35), 0.45 * smoothstep(0.32, 0.0, l) * step(0.45, h21(floor(p * 60.0) + vec2(floor(t * 10.0), 0.0))) * step(x, uW + 0.2)));
}
//@ filling|Fill up|Reveals|Soap Bubble|FILL UP
vec4 fx_filling(vec2 p, float t) {
    float a = 0.5 - 0.5 * cos(t * 2.6179939), lv = -0.10 + 1.22 * smoothstep(0.05, 0.95, a) + 0.035 * sin(p.x * 6.0 + t * 5.2359878) + 0.02 * sin(p.x * 13.0 - t * 5.2359878), d = sd(p) + 0.045, k = ink(lv - p.y);
    vec3 c = mix(vec3(0.48, 0.10, 0.85), vec3(1.0, 0.40, 0.75), clamp(p.y, 0.0, 1.0)) + vec3(0.7) * smoothstep(0.035, 0.0, abs(p.y - lv + 0.02));
    vec4 r = over(lay(c, ink(d - 0.022) * k), lay(vec3(0.95, 0.92, 1.0), ink(d) * max(0.10, smoothstep(0.022, 0.012, d))));
    return lit(r, vec3(0.7) * gloss(p, 0.10) * ink(d) + vec3(0.30, 0.08, 0.40) * glow(d, 0.10) * a * (1.0 - ink(d)));
}
//@ zipper|Zipper|Reveals|Common Ground|UNZIP
vec4 fx_zipper(vec2 p, float t) {
    float a = smoothstep(-0.75, 0.75, -cos(t * 2.6179939)), pg = card(p, 0.34), x = a * (uW + 0.9) - 0.45, k = max(x - p.x, 0.0), o = 0.80 * (1.0 - exp(-k * 1.5)), y = abs(p.y - 0.5) - o, d = sd(p);
    vec3 cl = vec3(0.12, 0.22, 0.45) * (0.75 + 0.25 * step(0.5, fract((p.x + p.y) * 24.0))), c = mix(vec3(1.0, 0.82, 0.15), vec3(0.90, 0.12, 0.35), ink(d));
    c = mix(c, cl, ink(y));
    float tt = step(0.45, fract(p.x * 13.0 + (p.y > 0.5 ? 0.5 : 0.0) * step(k, 0.001)));
    c = mix(c, vec3(0.80, 0.80, 0.84) * (0.7 + 0.3 * tt), ink(0.05 - abs(y - 0.02)) * max(tt, 0.0) * step(-0.03, y));
    c = mix(c, vec3(0.95, 0.60, 0.65), smoothstep(0.012, 0.006, abs(y - 0.13)) * step(0.4, fract(p.x * 9.0)));
    float pl = min(0.075 - abs(p.y - 0.5), 0.11 - abs(p.x - x)), tag = min(0.045 - abs(p.y - 0.5), 0.13 - abs(p.x - x - 0.21));
    c = mix(c, vec3(0.95, 0.80, 0.35) * (0.8 + 2.5 * (p.y - 0.5)), max(ink(pl), ink(tag)));
    return lay(c, ink(pg));
}

//@ hearts|Hearts|Moods|Heartstrings|LOVE
vec4 fx_hearts(vec2 p, float t) {
    float d = sd(p);
    vec4 r = over(plain(d, mix(vec3(0.92, 0.10, 0.38), vec3(1.0, 0.55, 0.70), clamp(p.y, 0.0, 1.0)) + vec3(0.6) * gloss(p, 0.09), vec3(1.0, 0.93, 0.95), 0.035), lay(vec3(0.45, 0.02, 0.18), ink(d + 0.06)));
    for (int i = 0; i < 3; i++) {
        float z = 2.2 + 0.8 * float(i);
        vec3 f = flake(p + vec2(0.07 * sin(p.y * 4.0 + t * 2.6179939 + float(i)), 0.0), z, vec2(0.0, t * (0.9 + 0.25 * float(i))), 3.0 + float(i));
        float s = 0.38 + 0.35 * fract(f.z * 11.0), h = heart(vec2(f.x, f.y) * (1.0 / s)) * s / z;
        r = over(lay(mix(vec3(1.0, 0.30, 0.50), vec3(1.0, 0.75, 0.82), fract(f.z * 23.0)), ink(h) * step(0.62, f.z) * zone(p, 0.42)), r);
    }
    return r;
}
//@ spotlight|Spotlights|Moods|Theater Row|STAGE
vec4 fx_spotlight(vec2 p, float t) {
    float T = t * 2.6179939, d = sd(p), pg = card(p, 0.36);
    vec3 l = vec3(0.0), b = vec3(0.0);
    for (int i = 0; i < 3; i++) {
        float f = float(i), x = uW * (0.5 + 0.42 * sin(T + f * 2.0943951)), y = 0.45 + 0.20 * cos(T + f * 2.0943951);
        vec3 c = i == 0 ? vec3(1.0, 0.45, 0.35) : (i == 1 ? vec3(0.40, 0.65, 1.0) : vec3(1.0, 0.90, 0.45));
        l += c * smoothstep(0.62, 0.42, length(p - vec2(x, y)));
        float s = uW * (0.5 + 0.30 * (f - 1.0)), k = clamp((1.5 - p.y) / (1.5 - y), 0.0, 1.0), w = 0.04 + 0.5 * k;
        b += c * smoothstep(w, w * 0.3, abs(p.x - mix(s, x, k))) * step(y, p.y) * 0.16;
    }
    vec3 o = (vec3(0.05, 0.05, 0.08) + l * 0.30) * (1.0 - ink(d)) + (vec3(0.16, 0.15, 0.20) + l * 0.95) * ink(d);
    return lay(o + b, ink(pg));
}
//@ lavalamp|Lava lamp|Moods|Marshmallow|Groovy
vec4 fx_lavalamp(vec2 p, float t) {
    float m = 0.0, d = sd(p);
    for (int i = 0; i < 9; i++) {
        float f = float(i), a = t * 2.6179939 + f * 2.4, r = 0.10 + 0.10 * h21(vec2(f, 2.0));
        vec2 c = vec2(uW * (0.06 + 0.11 * f) + 0.06 * sin(a), 0.5 + 0.55 * sin(a * (fract(f * 0.5) > 0.2 ? 1.0 : -1.0) + f));
        m += r * r / (dot(p - c, p - c) + 0.004);
    }
    m = m * 1.9;
    float k = smoothstep(0.85, 1.05, m);
    vec3 c = mix(mix(vec3(0.20, 0.02, 0.40), vec3(0.45, 0.08, 0.60), p.y), mix(vec3(1.0, 0.80, 0.15), vec3(1.0, 0.25, 0.30), clamp(p.y, 0.0, 1.0)) + vec3(0.25) * smoothstep(1.2, 2.5, m), k);
    return lit(plain(d, c + vec3(0.6) * gloss(p, 0.10), vec3(0.10, 0.0, 0.18), 0.03), vec3(0.50, 0.12, 0.40) * glow(d, 0.13) * 0.7 * (1.0 - ink(d + 0.03)));
}
//@ mirror|Reflection|Moods|Grand Lobby|MIRROR
vec4 fx_mirror(vec2 p, float t) {
    vec2 q = p - vec2(0.0, 0.22);
    float d = sd(q), y = q.y + 0.03, w = -y;
    vec3 c = mix(vec3(0.55, 0.65, 0.78), vec3(1.0), clamp(q.y, 0.0, 1.0)) + vec3(0.4) * sweep(q, t, 0.12);
    if (y > 0.0) return lay(c, ink(d));
    vec2 r = vec2(q.x + 0.05 * w * sin(w * 38.0 - t * 5.2359878) + 0.03 * w * sin(q.x * 9.0 + t * 2.6179939), -q.y - 0.06);
    float b = uPx * 0.5 + 0.05 * w, a = smoothstep(-b, b, sd(r)) * smoothstep(0.80, 0.0, w) * 0.65;
    return lay(mix(vec3(0.30, 0.55, 0.85), vec3(0.85, 0.95, 1.0), clamp(r.y, 0.0, 1.0)), a);
}
//@ bats|Bats|Moods|Thornbush|Dracula
vec4 fx_bats(vec2 p, float t) {
    float d = sd(p), l = length(p - vec2(uW * 0.78, 0.85));
    vec4 r = lit(lay(vec3(1.0, 0.92, 0.70) * (0.82 + 0.2 * vn(p * 7.0)), smoothstep(0.46, 0.45, l)), vec3(0.45, 0.35, 0.20) * exp(-max(l - 0.45, 0.0) * 4.0) * step(0.45, l) * 0.7);
    r = over(plain(d, mix(vec3(0.35, 0.02, 0.05), vec3(0.85, 0.10, 0.12), clamp(p.y, 0.0, 1.0)), vec3(0.05, 0.01, 0.04), 0.045), r);
    for (int i = 0; i < 6; i++) {
        float f = float(i), u = fract(t / 2.4 + f * 0.27), s = 0.22 + 0.12 * h21(vec2(f, 3.0));
        vec2 c = vec2(mix(-0.5, uW + 0.5, u), 0.15 + 0.85 * h21(vec2(f, 8.0)) + 0.12 * sin(u * 9.0 + f));
        vec2 o = (p - c) * (1.0 / s);
        float x = abs(o.x), fl = 0.55 * sin(t * 15.7079633 + f), top = 0.22 + fl * x * 0.8 - 0.35 * x * x, bot = -0.22 + fl * x * 0.8 + 0.22 * abs(sin(x * 6.5)) + 0.12 * x;
        float b = max(min(min(top - o.y, o.y - bot), 1.0 - x), min(0.30 - length(vec2(x * 1.6, o.y)), 1.0));
        b = max(b, min(0.10 - abs(x - 0.10) - 0.5 * max(o.y - 0.22, 0.0), min(o.y, 0.42 - o.y)));
        r = over(over(lay(vec3(0.04, 0.03, 0.07), ink(b * s)), lay(vec3(0.42, 0.30, 0.55), ink(b * s + 0.012))), r);
    }
    return r;
}
//@ cobweb|Cobwebs|Moods|Margin Notes|Attic
vec4 fx_cobweb(vec2 p, float t) {
    float d = sd(p), w = 0.0;
    vec4 r = plain(d, mix(vec3(0.38, 0.36, 0.42), vec3(0.75, 0.72, 0.76), clamp(p.y, 0.0, 1.0)) * (0.75 + 0.35 * fbm(p * 8.0)), vec3(0.09, 0.08, 0.12), 0.03);
    for (int i = 0; i < 2; i++) {
        vec2 c = i == 0 ? vec2(-0.32, 1.28) : vec2(uW + 0.32, 1.28);
        vec2 g = p - c;
        g.x = abs(g.x) + 0.02 * sin(t * 2.6179939 + g.y * 4.0) * length(g);
        float l = length(g), a = atan(-g.y, g.x) / 1.5707963 * 6.0, f = abs(fract(a) - 0.5) * 2.0, ring = l * (1.0 + 0.10 * (1.0 - f * f)) * 7.0;
        w = max(w, smoothstep(1.35, 1.0, l) * max(smoothstep(uPx * 1.2, 0.0, (1.0 - f) * 0.13 * l), smoothstep(uPx * 1.2, 0.0, abs(fract(ring) - 0.5) / 7.0)));
    }
    float y = 0.62 + 0.28 * sin(t * 2.6179939), x = uW * 0.62;
    vec2 s = p - vec2(x, y);
    r = lit(r, vec3(0.75, 0.78, 0.85) * (w * 0.65 + smoothstep(uPx, 0.0, abs(s.x)) * step(0.0, s.y) * step(p.y, 1.3) * 0.7));
    float leg = smoothstep(0.012, 0.004, abs(abs(s.y + 0.02) - 0.045 - 0.05 * sin(abs(s.x) * 32.0 + 0.6)) ) * step(abs(s.x), 0.115) * step(0.02, abs(s.x));
    return over(lay(vec3(0.10, 0.05, 0.10) + vec3(0.8, 0.1, 0.1) * smoothstep(0.018, 0.010, length(s + vec2(0.0, 0.035))), max(leg, max(ink(0.055 - length(s + vec2(0.0, 0.03))), ink(0.035 - length(s - vec2(0.0, 0.045)))))), r);
}
//@ rave|Rave|Moods|Lace Trim|RAVE
vec4 fx_rave(vec2 p, float t) {
    float d = sd(p), T = t * 2.6179939;
    vec3 b = vec3(0.0);
    for (int i = 0; i < 6; i++) {
        float f = float(i), a = 0.75 * sin(T + f * 1.1), x = uW * (0.1 + 0.16 * f);
        vec2 q = rot(p - vec2(x, -0.55), a);
        b += hue(f / 6.0 + 0.1) * (0.010 / (abs(q.x) + 0.010) + 0.12 * exp(-abs(q.x) * 9.0)) * step(0.0, q.y);
    }
    b = b * zone(p, 0.5);
    vec3 c = hue(p.x * 0.15 + lp(t)) * 0.8 + vec3(0.2);
    return lit(vec4(b * 0.8 * (1.0 - 0.6 * ink(d)), 0.0), c * (ink(d + 0.008) + 0.5 * glow(d, 0.08)) * (0.75 + 0.25 * cos(t * 5.2359878)));
}
//@ jackpot|Jackpot|Moods|Marrow|JACKPOT
vec4 fx_jackpot(vec2 p, float t) {
    float d = sd(p);
    vec4 r = over(plain(d, ramp3(vec3(0.75, 0.05, 0.08), vec3(0.95, 0.15, 0.10), vec3(1.0, 0.45, 0.20), clamp(p.y, 0.0, 1.0)), vec3(1.0, 0.85, 0.35), 0.035), lay(vec3(0.30, 0.02, 0.05), ink(d + 0.065)));
    for (int i = 0; i < 4; i++) {
        float z = 1.7 + 0.45 * float(i);
        vec3 f = flake(p, z, vec2(0.3 * float(i), -t * (1.4 + 0.4 * float(i))), 2.0 + float(i));
        float sp = cos(t * 7.8539816 + f.z * 40.0), w = max(abs(sp), 0.12), l = length(vec2(f.x / w, f.y)), R = 0.30, e = (R - l) * w / z;
        vec3 c = mix(vec3(0.85, 0.50, 0.05), vec3(1.0, 0.92, 0.45), clamp(0.5 + f.y * 2.0 + 0.3 * sp, 0.0, 1.0)) * (l > R * 0.72 ? 1.0 : 0.88);
        c = mix(c, vec3(0.60, 0.32, 0.02), smoothstep(0.05, 0.02, abs(f.x / w)) * step(abs(f.y), 0.13));
        r = over(over(lay(c, ink(e)), lay(vec3(0.35, 0.16, 0.0), ink(e + 0.012))) * (step(0.70, f.z) * zone(p, 0.42)), r);
    }
    return r;
}
//@ equalizer|Equalizer|Moods|Skyscraper|BASS DROP
vec4 fx_equalizer(vec2 p, float t) {
    float w = 0.115, i = floor(p.x / w), f = fract(p.x / w), h = 0.0, T = t * 2.6179939, d = sd(p);
    h = 0.15 + 0.95 * abs(sin(T * 1.0 + i * 0.9) * 0.55 + sin(T * 2.0 + i * 1.7) * 0.30 + sin(T * 3.0 - i * 0.6) * 0.20);
    float row = floor(p.y / 0.0834), gp = smoothstep(0.08, 0.14, min(f, 1.0 - f)) * smoothstep(0.10, 0.18, min(fract(p.y / 0.0834), 1.0 - fract(p.y / 0.0834))), on = step((row + 0.5) * 0.0834, h);
    vec3 c = ramp3(vec3(0.10, 0.90, 0.45), vec3(1.0, 0.85, 0.15), vec3(1.0, 0.15, 0.30), clamp(row * 0.0834, 0.0, 1.0));
    vec4 r = lay(mix(vec3(0.13, 0.13, 0.18), c, on * gp), ink(d));
    r = over(r, lay(vec3(0.85, 0.88, 0.95), ink(d + 0.022)));
    float bg = on * gp * step(-0.35, p.x) * step(p.x, uW + 0.35) * step(-0.01, p.y);
    return over(r, lay(c, bg * 0.28));
}
//@ fairylights|String lights|Moods|Warm Milk|Festive
vec4 fx_fairylights(vec2 p, float t) {
    float d = sd(p), wv = 0.016 * sin((p.x + p.y) * 14.0), l = abs(d + 0.055 + wv);
    vec4 r = plain(d, mix(vec3(0.80, 0.84, 0.92), vec3(1.0), clamp(p.y, 0.0, 1.0)), vec3(0.22, 0.26, 0.36), 0.022);
    r = over(r, lay(vec3(0.08, 0.30, 0.12), ink(0.009 - l)));
    vec2 b = floor(p * 6.5);
    for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) {
        vec2 c = b + vec2(float(x), float(y));
        vec2 m = (c + vec2(0.5, 0.5)) * (1.0 / 6.5);
        vec2 g = grd(m);
        float h = h21(c), q = sd(m) + 0.055;
        if (abs(q) > 0.075 || dot(g, g) < 0.3) continue;
        vec2 o = p - m + g * q;
        float k = 0.35 + 0.65 * smoothstep(-0.2, 0.5, sin(t * 2.6179939 + floor(h * 4.0) * 1.5707963)), s = length(o);
        vec3 col = hue(floor(h * 5.0) / 5.0 + 0.02) * 0.85 + vec3(0.15);
        r = lit(over(lay(col * k + vec3(0.6) * k * smoothstep(0.025, 0.0, s), ink(0.030 - s)), r), col * k * 0.5 * exp(-s / 0.045));
    }
    return r;
}
