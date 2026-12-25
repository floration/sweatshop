// What stands around the television: a wall, a desk, a mug and a rubber duck. Marched as distance fields, once for each window size.
const float WALL = -1.15, DESK = 1.115;
vec3 mugAt() { return vec3(-(m.qual.z - 0.155) / 1.069, 0.985, 0.45); }
vec3 duckAt() { return vec3((m.qual.z - 0.205) / 1.069, 0.985, 0.45); }

float melt(float a, float b, float k) { float h = clamp(0.5 + 0.5 * (b - a) / k, 0.0, 1.0); return mix(b, a, h) - k * h * (1.0 - h); }
float ball(vec3 p, vec3 r) { float k = length(p / r); return k * (k - 1.0) / max(length(p / (r * r)), 1e-4); }

// ------------------------------------------------------------------ the shapes. x = distance, y = what it is
const float IS_MUG = 1.0, IS_STRIPE = 2.0, IS_DUCK = 3.0, IS_BEAK = 4.0, IS_EYE = 5.0, IS_COFFEE = 6.0;
vec2 mug(vec3 p) {
    float r = length(p.xz), side = max(abs(r - 0.098) - 0.007, abs(p.y) - 0.130), bottom = max(r - 0.10, abs(p.y - 0.115) - 0.015);
    vec2 ring = vec2(length((p.xy - vec2(0.100, 0.0)) * vec2(1.0, 0.82)) - 0.062, p.z);
    float grip = max(length(ring) - 0.014, 0.094 - r), d = min(melt(side, grip, 0.014), bottom) - 0.004;
    float coffee = max(r - 0.093, abs(p.y + 0.085) - 0.004);
    return coffee < d ? vec2(coffee, IS_COFFEE) : vec2(d, p.y > 0.055 && p.y < 0.085 ? IS_STRIPE : IS_MUG);
}
vec2 duck(vec3 p) {
    float d = ball(p - vec3(0.010, 0.035, 0.0), vec3(0.128, 0.080, 0.098));                                  // body
    d = melt(d, ball(p - vec3(0.112, -0.022, 0.0), vec3(0.050, 0.030, 0.045)), 0.050);                       // tail
    d = melt(d, length(p - vec3(-0.052, -0.088, 0.012)) - 0.070, 0.030);                                     // head
    d = melt(d, ball(p - vec3(0.022, 0.022, 0.082), vec3(0.064, 0.038, 0.026)), 0.012);                      // wing
    float beak = min(ball(p - vec3(-0.128, -0.078, 0.022), vec3(0.036, 0.013, 0.030)), ball(p - vec3(-0.122, -0.064, 0.022), vec3(0.026, 0.009, 0.024)));
    float eye = length(p - vec3(-0.088, -0.106, 0.068)) - 0.0125;
    vec2 o = beak < d ? vec2(beak, IS_BEAK) : vec2(d, IS_DUCK);
    return eye < o.x ? vec2(eye, IS_EYE) : o;
}
vec2 things(vec3 q) { vec2 a = mug(q - mugAt()), b = duck(q - duckAt()); return b.x < a.x ? b : a; }
vec3 thingNormal(vec3 q) {
    vec2 e = vec2(0.0012, 0);
    return normalize(vec3(things(q + e.xyy).x - things(q - e.xyy).x, things(q + e.yxy).x - things(q - e.yxy).x, things(q + e.yyx).x - things(q - e.yyx).x));
}
float thingShadow(vec3 q, vec3 l, float far, float soft) {
    float s = 1.0, t = 0.012;
    for (int i = 0; i < 22 && t < far; i++) {
        float d = things(q + l * t).x;
        if (d < 0.0006) return 0.0;
        s = min(s, soft * d / t);
        t += clamp(d, 0.008, 0.10);
    }
    return s;
}

// How much of each quarter of the screen arrives at a place in front of it: four points in each quarter, each with its own shadow
vec4 fromScreen(vec3 q, vec3 n, vec3 v, float gloss) {
    vec4 o = vec4(0);
    for (int k = 0; k < 16; k++) {
        vec2 s = (vec2(k & 3, k >> 2) + 0.5) * 0.5 - 1.0;
        vec3 at = vec3(s * vec2(ASP, 1.0), 0.0);
        at.z = -dot(at.xy, at.xy) * 0.5 / m.tube.x;
        vec3 l = at - q;
        float r2 = dot(l, l);
        l /= sqrt(r2);
        float c = max(dot(n, l), 0.0), e = max(dot(normalize(vec3(at.xy / m.tube.x, 1.0)), -l) + 0.06, 0.0);
        if (c * e <= 0.0) continue;
        float open = clamp(thingShadow(q + n * 0.004, l, sqrt(r2) * 0.9, 9.0), 0.0, 1.0);
        o[(s.x > 0.0 ? 1 : 0) + (s.y > 0.0 ? 2 : 0)] += e / r2 * (ASP / 4.0) / PI * (c + gloss * shine(n, v, l, 0.34, 0.05) * PI) * open;
    }
    return o;
}

struct Look { vec3 lit, color; float rim; vec4 lamps; };                     // light of the room on it; its own color; how much of the bezel light and of the four lamps it takes

vec3 thingColor(float what, out float rough) {
    rough = 0.22;
    if (what == IS_STRIPE) return vec3(0.10, 0.20, 0.42);
    if (what == IS_EYE) return vec3(0.006);
    if (what == IS_COFFEE) { rough = 0.12; return vec3(0.035, 0.016, 0.008); }
    if (what == IS_MUG) return vec3(0.80, 0.78, 0.72);
    rough = 0.42;                                                            // rubber
    return what == IS_DUCK ? vec3(0.93, 0.62, 0.035) : vec3(0.86, 0.22, 0.025);
}
bool thing(vec3 eye, vec3 dir, out Look o) {
    if (m.cab.w < 0.5) return false;                                         // no room for them
    float t = (m.tube.y - 0.62) / -dir.z, far = (m.tube.y - 0.20) / -dir.z;
    vec3 q = eye + dir * t;
    if (abs(q.x) < abs(duckAt().x) - 0.20 || q.y < 0.72) return false;
    vec2 h = vec2(1.0, 0);
    for (int i = 0; i < 72 && t < far; i++) { h = things(eye + dir * t); if (h.x < 0.0005) break; t += h.x * 0.8; }
    if (h.x > 0.002) return false;

    q = eye + dir * t;
    vec3 n = thingNormal(q), v = -dir;
    float rough;
    o.color = thingColor(h.y, rough);
    rough += 0.10 * noise(q.xy * 70.0 + q.z * 40.0);
    float s = clamp(thingShadow(q + n * 0.004, KEY, 0.6, 7.0), 0.0, 1.0), up = 0.5 - 0.5 * n.y, ao = 1.0;
    for (int k = 1; k <= 4; k++) { float r = 0.018 * float(k); ao -= max(r - things(q + n * r).x, 0.0) * 5.0 / float(k); }
    ao = clamp(ao, 0.15, 1.0);
    o.lit = o.color * (keyLight() * max(dot(n, KEY), 0.0) * s * 0.50 + skyLight() * mix(0.05, 0.13, up) * ao);
    o.lit += keyLight() * shine(n, v, KEY, rough, 0.05) * s * 0.95 + skyLight() * shine(n, v, SKY, rough * 0.8, 0.05) * 0.30 * ao;
    o.rim = 0.0;
    o.lamps = fromScreen(q, n, v, 1.0) + 0.006 * ao;
    return true;
}

// ------------------------------------------------------------------ the wall, and the desk in front of it
vec3 woodColor(vec3 q) {
    float g = noise(vec2(q.x * 3.0, q.z * 46.0)) * 0.6 + noise(vec2(q.x * 11.0, q.z * 190.0)) * 0.4;
    return mix(vec3(0.20, 0.095, 0.042), vec3(0.34, 0.175, 0.080), g);
}
vec3 wallpaperColor(vec3 q) {
    float s = smoothstep(0.42, 0.46, abs(fract(q.x * 5.0) - 0.5));
    return mix(vec3(0.30, 0.33, 0.29), vec3(0.37, 0.39, 0.33), s) * (0.93 + 0.10 * noise(q.xy * 90.0));
}
Look behind(vec3 eye, vec3 dir) {
    float tw = (WALL - eye.z) / dir.z, td = dir.y > 0.0 ? (DESK - eye.y) / dir.y : 1e3;
    bool desk = td < tw;
    vec3 q = eye + dir * min(tw, td);
    Look o;
    o.color = desk ? woodColor(q) : wallpaperColor(q);

    // dark where the cabinet and the wall keep the light away
    float out_ = q.x - m.cab.x, beside = max(abs(q.x) - m.cab.x, 0.0);
    float open = 1.0 - 0.45 * exp(-beside * 7.0) - 0.30 * exp(-(desk ? q.z - WALL : DESK - q.y) * 9.0), near = 1.0;
    if (desk && q.z > FACE) {                                                // the desk in front of the cabinet: dark where they touch, and close to the screen
        near = 1.0 + 2.0 * exp(-(q.z - FACE) * 1.5);
        open *= 1.0 - 0.75 * exp(-(q.z - FACE) * 5.0) * smoothstep(0.10, -0.05, abs(q.x) - m.cab.x);
    }
    vec2 toLamp = q.xy - vec2(-1.6, -0.9);
    float fall = exp(-dot(toLamp, toLamp) * 0.22), side = 1.0 - 0.6 * smoothstep(0.0, 0.35, out_) * smoothstep(0.55, 0.15, out_);
    o.lit = o.color * (keyLight() * 0.26 * fall * side + skyLight() * 0.030) * open;
    o.rim = 0.0;
    o.lamps = (q.x < 0.0 ? vec2(0.034, 0.022) : vec2(0.022, 0.034)).xyxy * open * near;                      // the screen lights the room in front of it, and the room lights the wall
    return o;
}
