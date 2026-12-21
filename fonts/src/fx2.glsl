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
