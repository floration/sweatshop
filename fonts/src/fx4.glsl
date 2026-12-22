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
