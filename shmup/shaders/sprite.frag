#version 450
// Modes (vex.x):
//  0 flat colour            1 atlas sprite / font          2 round bullet (uv -1..1)     3 soft additive glow
//  4 sheriff-star bullet    5 cartridge bullet (x = along) 6 additive ring (vex.y = thickness)
//  7 desert ground (uv = playfield px)   8 wood panel (uv = px)   9 spell-card sunburst (uv -1..1)
//  10 the title's sunset (uv 0..1)
// Output is premultiplied alpha; alpha 0 with colour = additive.
layout(location = 0) in vec2 vuv;
layout(location = 1) in vec4 vcol;
layout(location = 2) flat in vec2 vex;
layout(location = 3) in vec2 vpos;
layout(set = 0, binding = 0) uniform sampler2D atlas;
layout(push_constant) uniform PC { vec2 res; float time; float stage; float scroll; float flash; float p0; float p1; } pc;
layout(location = 0) out vec4 o;

// an integer hash: the same cell always gets the same value, however the compiler fuses the arithmetic
// (a float hash left square seams in the noise where neighbouring cells disagreed)
float hash(vec2 p) {
    uvec2 q = uvec2(ivec2(floor(p)));
    uint h = q.x * 1597334677u ^ q.y * 3812015801u;
    h ^= h >> 16; h *= 0x7feb352du; h ^= h >> 15; h *= 0x846ca68bu; h ^= h >> 16;
    return float(h & 0xffffffu) / 16777216.0;
}
float vnoise(vec2 p) {
    vec2 i = floor(p), f = fract(p); f = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash(i), hash(i + vec2(1, 0)), f.x), mix(hash(i + vec2(0, 1)), hash(i + vec2(1, 1)), f.x), f.y);
}
float fbm(vec2 p) { float s = 0.0, a = 0.5; for (int i = 0; i < 4; i++) { s += a * vnoise(p); p = p * 2.03 + vec2(1.7, 9.2); a *= 0.5; } return s; }

// stages: 0 the trail, 1 the ghost town, 2 the silver mine, 3 the storm plains, 4 the burning mesa, 5 the bone flats (extra)
vec3 groundStage(vec2 w, vec2 p, int s, float t) {
    vec2 wp = floor(w);                                  // pixel-art: everything is worked out per whole pixel
    float n = fbm(wp * 0.011);
    float dune = sin(wp.y * 0.05 + sin(wp.x * 0.021) * 2.2 + n * 5.0) * 0.5 + 0.5;
    float grain = hash(wp);
    float crack = smoothstep(0.022, 0.0, abs(fbm(wp * 0.018 + 3.0) - 0.5));
    vec3 sandA, sandB, crackC, wallA, wallB, rut;
    if (s == 0)      { sandA = vec3(0.95, 0.73, 0.45); sandB = vec3(0.82, 0.55, 0.32); crackC = vec3(0.58, 0.35, 0.20); wallA = vec3(0.78, 0.40, 0.22); wallB = vec3(0.56, 0.26, 0.15); rut = vec3(0.66, 0.44, 0.27); }
    else if (s == 1) { sandA = vec3(0.60, 0.42, 0.44); sandB = vec3(0.44, 0.29, 0.36); crackC = vec3(0.27, 0.16, 0.24); wallA = vec3(0.40, 0.22, 0.32); wallB = vec3(0.25, 0.12, 0.22); rut = vec3(0.35, 0.22, 0.30); }
    else if (s == 2) { sandA = vec3(0.40, 0.36, 0.36); sandB = vec3(0.24, 0.21, 0.23); crackC = vec3(0.12, 0.10, 0.12); wallA = vec3(0.30, 0.25, 0.23); wallB = vec3(0.15, 0.12, 0.12); rut = vec3(0.20, 0.17, 0.17); }
    else if (s == 3) { sandA = vec3(0.42, 0.48, 0.30); sandB = vec3(0.25, 0.31, 0.20); crackC = vec3(0.17, 0.15, 0.11); wallA = vec3(0.36, 0.34, 0.30); wallB = vec3(0.20, 0.20, 0.19); rut = vec3(0.24, 0.22, 0.16); }
    else if (s == 4) { sandA = vec3(0.32, 0.13, 0.10); sandB = vec3(0.17, 0.06, 0.07); crackC = vec3(1.00, 0.42, 0.08); wallA = vec3(0.24, 0.09, 0.08); wallB = vec3(0.11, 0.04, 0.05); rut = vec3(0.12, 0.05, 0.05); }
    else             { sandA = vec3(0.46, 0.50, 0.60); sandB = vec3(0.27, 0.29, 0.39); crackC = vec3(0.16, 0.16, 0.25); wallA = vec3(0.32, 0.32, 0.43); wallB = vec3(0.15, 0.15, 0.24); rut = vec3(0.22, 0.23, 0.32); }
    vec3 c = mix(sandB, sandA, clamp(dune * 0.55 + n * 0.6, 0.0, 1.0));
    if (s == 3) c = mix(c, sandA * 1.15, step(0.72, hash(vec2(wp.x, floor(wp.y / 3.0)))) * 0.5);   // prairie grass
    c *= 0.94 + 0.09 * grain;
    if (s == 4) { float pulse = 0.55 + 0.45 * sin(t * 2.6 + wp.y * 0.04 + wp.x * 0.02); c = mix(c, crackC * (0.7 + pulse * 0.7), crack); }
    else c = mix(c, crackC, crack * 0.75);
    // wagon ruts wander down the middle
    float tx = 192.0 + 70.0 * sin(wp.y * 0.006) + 20.0 * sin(wp.y * 0.017);
    float r = min(abs(wp.x - (tx - 16.0)), abs(wp.x - (tx + 16.0)));
    if (s == 0 || s == 1 || s == 3) c = mix(c, rut, step(r, 2.0) * 0.6);
    // the railroad through the ghost town, and the ore-cart track down the mine
    if (s == 1 || s == 2) {
        float rx = s == 1 ? 112.0 + 26.0 * sin(wp.y * 0.004) : 192.0 + 40.0 * sin(wp.y * 0.003);
        float tie = step(abs(wp.x - rx), 17.0) * step(mod(wp.y, 14.0), 4.0);
        c = mix(c, s == 1 ? vec3(0.30, 0.18, 0.14) : vec3(0.32, 0.20, 0.12), tie);
        float rail = step(abs(abs(wp.x - rx) - 11.0), 1.0);
        c = mix(c, vec3(0.62, 0.60, 0.66), rail);
    }
    // bones half-buried on the flats
    if (s == 5) { vec2 cell = floor(wp / 40.0); vec2 o = wp - cell * 40.0 - 20.0; float h = hash(cell + 31.0);
        if (h > 0.6) { float a = h * 12.0; vec2 q = vec2(o.x * cos(a) - o.y * sin(a), o.x * sin(a) + o.y * cos(a));
            if ((abs(q.y) < 1.5 && abs(q.x) < 7.0) || length(vec2(abs(q.x) - 7.0, q.y)) < 2.2) c = vec3(0.80, 0.80, 0.84) * (0.85 + 0.15 * grain); } }
    // canyon walls, in strata, with a shadow line where they meet the floor
    float eL = 34.0 + 40.0 * fbm(vec2(0.0, wp.y * 0.008)), eR = 34.0 + 40.0 * fbm(vec2(7.0, wp.y * 0.008));
    float dL = eL - wp.x, dR = wp.x - (384.0 - eR);
    float d = max(dL, dR);
    if (d > 0.0) {
        float strata = floor((d + 6.0 * vnoise(vec2(wp.y * 0.05, 0.0))) / 6.0);
        vec3 wc = mix(wallB, wallA, 0.35 + 0.4 * mod(strata, 2.0) + 0.25 * fbm(wp * 0.06));
        wc *= 0.92 + 0.08 * grain;
        if (d < 3.0) wc *= 1.25;                       // a lit rim
        if (s == 2 && hash(wp * 0.5 + 7.0) > 0.992) wc = vec3(0.86, 0.90, 1.0) * (0.7 + 0.3 * sin(t * 3.0 + wp.x));   // silver in the rock
        c = wc;
    } else if (d > -7.0) c *= 0.72;                     // shade at the foot of the wall
    // the mine: timber props across the tunnel every so often, each with a lantern
    if (s == 2) {
        float by = mod(wp.y, 190.0);
        if (by < 9.0) { vec3 wood = mix(vec3(0.30, 0.17, 0.08), vec3(0.45, 0.27, 0.13), fbm(vec2(wp.x * 0.08, wp.y * 0.6))); c = wood * ((by < 1.0 || by > 7.0) ? 0.6 : 1.0); }
        float ly = wp.y - (floor(wp.y / 190.0) * 190.0 + 4.0);
        for (int k = 0; k < 2; k++) { float lx = k == 0 ? 58.0 : 326.0; float dd = length(vec2(wp.x - lx, ly));
            c += vec3(1.0, 0.62, 0.25) * 0.55 * exp(-dd / 26.0) * (0.85 + 0.15 * sin(t * 9.0 + float(k) * 2.0)); }
        c *= 0.85;
    }
    if (s == 4) c += vec3(0.25, 0.05, 0.0) * (0.5 + 0.5 * sin(t * 1.3)) * fbm(wp * 0.01 + t * 0.05);
    if (s == 5) c += vec3(0.20, 0.30, 0.32) * smoothstep(0.55, 0.85, fbm(wp * 0.012 + vec2(t * 0.08, -t * 0.03)));   // ghost mist
    // rain over the plains, in screen space so it falls whatever the scroll
    if (s == 3) {
        vec2 rp = floor(vec2(p.x / 3.0, (p.y + t * 520.0 - p.x * 0.35) / 12.0));
        if (hash(rp + 5.0) > 0.975) c = mix(c, vec3(0.70, 0.76, 0.85), 0.55);
        c *= 0.82;
    }
    return c;
}

vec3 ground(vec2 p) {
    vec2 w = vec2(p.x, p.y - pc.scroll);
    float st = pc.stage; int s0 = int(floor(st)); float f = fract(st);
    vec3 c = groundStage(w, p, s0, pc.time);
    if (f > 0.001) c = mix(c, groundStage(w, p, min(s0 + 1, 5), pc.time), f);
    return floor(c * 28.0 + 0.5) / 28.0;
}

float sdStar5(vec2 p, float r, float rf) {
    const vec2 k1 = vec2(0.809016994375, -0.587785252292);
    const vec2 k2 = vec2(-k1.x, k1.y);
    p.x = abs(p.x);
    p -= 2.0 * max(dot(k1, p), 0.0) * k1;
    p -= 2.0 * max(dot(k2, p), 0.0) * k2;
    p.x = abs(p.x);
    p.y -= r;
    vec2 ba = rf * vec2(-k1.y, k1.x) - vec2(0, 1);
    float h = clamp(dot(p, ba) / dot(ba, ba), 0.0, r);
    return length(p - ba * h) * sign(p.y * ba.x - p.x * ba.y);
}

void main() {
    int m = int(vex.x + 0.5);
    if (m == 0) { o = vec4(vcol.rgb * vcol.a, vcol.a); return; }
    if (m == 1) { vec4 t = texture(atlas, vuv) * vcol; o = vec4(t.rgb * t.a, t.a); return; }
    if (m == 2) {   // a bullet: white-hot core, coloured body, dark rim
        float d = length(vuv); if (d > 1.0) discard;
        float core = smoothstep(0.52, 0.40, d), body = smoothstep(1.0, 0.86, d);
        vec3 c = mix(vcol.rgb * 0.25, vcol.rgb, smoothstep(0.98, 0.78, d));
        c = mix(c, vec3(1.0), core * 0.92);
        o = vec4(c, 1.0) * body * vcol.a; return;
    }
    if (m == 3) { float d = length(vuv); float a = clamp(1.0 - d, 0.0, 1.0); a *= a; o = vec4(vcol.rgb * a * vcol.a, 0.0); return; }
    if (m == 4) {   // a sheriff's star: dark edge, coloured body, white middle
        float d = sdStar5(vec2(vuv.x, -vuv.y), 0.95, 0.45);
        if (d > 0.0) discard;
        float body = smoothstep(0.0, -0.06, d);
        vec3 c = mix(vcol.rgb * 0.3, vcol.rgb, smoothstep(-0.02, -0.14, d));
        c = mix(c, vec3(1.0), smoothstep(-0.22, -0.34, d) * 0.9);
        o = vec4(c, 1.0) * body * vcol.a; return;
    }
    if (m == 5) {   // a cartridge: lead nose forward (+x), brass case behind
        float x = vuv.x, y = abs(vuv.y);
        float w = x < 0.1 ? 0.62 : 0.62 * sqrt(max(0.0, (1.0 - x) / 0.9));
        if (y > w || x < -1.0) discard;
        float e = y / max(w, 0.01);
        vec3 c = x < 0.1 ? vcol.rgb : mix(vcol.rgb, vec3(1.0), 0.45);
        c *= 1.0 - 0.6 * smoothstep(0.55, 1.0, e);
        c = mix(c, vec3(1.0), smoothstep(0.25, 0.0, abs(vuv.y + w * 0.35)) * 0.6);
        if (abs(x - 0.1) < 0.06) c *= 0.6;
        o = vec4(c, 1.0) * vcol.a; return;
    }
    if (m == 6) {   // additive ring
        float d = length(vuv), th = vex.y;
        float a = smoothstep(th, 0.0, abs(d - (1.0 - th)));
        o = vec4(vcol.rgb * a * vcol.a, 0.0); return;
    }
    if (m == 7) { o = vec4(ground(vuv), 1.0); return; }
    if (m == 8) {   // old wooden boards, nailed down
        vec2 p = floor(vuv);
        float plank = floor(p.y / 22.0), ly = p.y - plank * 22.0;
        float g = fbm(vec2((p.x + plank * 57.0) * 0.035, p.y * 0.45 + plank * 3.1));
        vec3 c = mix(vec3(0.24, 0.13, 0.07), vec3(0.50, 0.30, 0.16), g);
        c *= 0.92 + 0.08 * hash(p);
        if (ly < 1.0) c *= 0.45;
        if (ly == 1.0) c *= 1.2;
        float nx = mod(p.x + plank * 53.0, 96.0);
        if (nx >= 4.0 && nx < 6.0 && ly >= 10.0 && ly < 12.0) c = vec3(0.55, 0.55, 0.6);
        c *= vcol.rgb;
        o = vec4(floor(c * 32.0 + 0.5) / 32.0, 1.0) * vcol.a; return;
    }
    if (m == 9) {   // the spell-card sunburst behind a boss
        float r = length(vuv), a = atan(vuv.y, vuv.x);
        float rays = smoothstep(-0.15, 0.15, sin(a * 12.0 + pc.time * 0.6));
        float k = smoothstep(1.0, 0.15, r);
        vec3 c = mix(vcol.rgb * 0.45, vcol.rgb, rays);
        o = vec4(c, 1.0) * k * vcol.a; return;
    }
    if (m == 10) {  // the title: a sunset over the mesas
        vec2 uv = vuv; vec2 px = floor(uv * vec2(640.0, 480.0) / 2.0);
        vec2 q = px / vec2(320.0, 240.0);
        vec3 top = vec3(0.16, 0.06, 0.22), mid = vec3(0.86, 0.30, 0.20), low = vec3(1.0, 0.72, 0.34);
        vec3 c = q.y < 0.45 ? mix(top, mid, q.y / 0.45) : mix(mid, low, clamp((q.y - 0.45) / 0.2, 0.0, 1.0));
        vec2 sc = vec2(0.5, 0.60); float sr = length((q - sc) * vec2(1.333, 1.0));
        if (sr < 0.20) {   // the sun, cut by thin bands of heat haze on its lower half
            float cut = q.y > 0.58 ? step(fract(q.y * 30.0), (q.y - 0.58) * 4.0) : 0.0;
            if (cut < 0.5) c = mix(vec3(1.0, 0.90, 0.50), vec3(1.0, 0.50, 0.22), clamp((q.y - 0.40) / 0.22, 0.0, 1.0));
        }
        c += vec3(1.0, 0.5, 0.2) * 0.25 * smoothstep(0.45, 0.0, sr);
        float hz = 0.66 - 0.10 * floor(fbm(vec2(px.x * 0.012, 1.0)) * 4.0) / 4.0;
        if (q.y > hz) c = vec3(0.20, 0.07, 0.12) * (0.9 + 0.1 * hash(px));
        float hz2 = 0.76 - 0.05 * floor(fbm(vec2(px.x * 0.02, 5.0)) * 3.0) / 3.0;
        if (q.y > hz2) c = vec3(0.11, 0.04, 0.08);
        if (q.y > 0.84) c = mix(vec3(0.30, 0.13, 0.10), vec3(0.18, 0.07, 0.06), hash(px) * 0.3 + (q.y - 0.84) * 3.0);
        o = vec4(floor(c * 28.0 + 0.5) / 28.0, 1.0); return;
    }
    o = vcol;
}
