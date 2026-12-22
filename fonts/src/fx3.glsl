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
