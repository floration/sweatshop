//# module skies
// Skies, space and weather out of the other projects. p is the direction you look in, length 1, y up.
// Full skies return alpha 1; layers (clouds, stars, planets, lights) are premultiplied and can be laid over any sky.

const float PI = 3.14159265;
const float TAU = 6.2831853;

// ---- random numbers and noise
uint hashU(uvec3 p) {
    uint h = p.x * 0x27d4eb2du ^ p.y * 0x165667b1u ^ p.z * 0x9e3779b1u;
    h ^= h >> 15u; h *= 0x85ebca6bu;
    h ^= h >> 13u; h *= 0xc2b2ae35u;
    h ^= h >> 16u;
    return h;
}
float hs(ivec3 p) { return float(hashU(uvec3(p)) >> 8u) / 16777216.0; }
float hs2(vec2 c, int k) { return hs(ivec3(ivec2(floor(c)), k)); }
float vn2(vec2 p, int sd) {
    ivec2 i = ivec2(floor(p));
    vec2 f = p - vec2(i);
    f = f * f * (3.0 - 2.0 * f);
    float a = hs(ivec3(i, sd)), b = hs(ivec3(i + ivec2(1, 0), sd)), c = hs(ivec3(i + ivec2(0, 1), sd)), d = hs(ivec3(i + ivec2(1, 1), sd));
    return mix(mix(a, b, f.x), mix(c, d, f.x), f.y);
}
float vn3(vec3 p) {
    ivec3 i = ivec3(floor(p));
    vec3 f = p - vec3(i);
    f = f * f * (3.0 - 2.0 * f);
    vec4 a = vec4(hs(i), hs(i + ivec3(1, 0, 0)), hs(i + ivec3(0, 1, 0)), hs(i + ivec3(1, 1, 0)));
    vec4 b = vec4(hs(i + ivec3(0, 0, 1)), hs(i + ivec3(1, 0, 1)), hs(i + ivec3(0, 1, 1)), hs(i + ivec3(1, 1, 1)));
    vec4 m = mix(a, b, f.z);
    vec2 n = mix(m.xy, m.zw, f.y);
    return mix(n.x, n.y, f.x);
}
float fb2(vec2 p, int n) {
    float s = 0.0, a = 0.5;
    for (int i = 0; i < n; i++) { s += vn2(p, 7) * a; a *= 0.5; p = mat2(1.6, 1.2, -1.2, 1.6) * p + 7.3; }
    return s;
}
float fbPlain(vec2 p) {
    float s = 0.0, a = 0.5;
    for (int i = 0; i < 5; i++) { s += a * vn2(p, 7); p = p * 2.03 + vec2(1.7, 9.2); a *= 0.5; }
    return s;
}
float fb3(vec3 p, int n) {
    float s = 0.0, a = 0.5;
    for (int i = 0; i < n; i++) { s += a * vn3(p); p = p * 2.03 + 11.7; a *= 0.5; }
    return s;
}
// noise that repeats every 1 in x, for things that run once round the horizon
float tileN(vec2 p, float n) {
    vec2 q = p * n, i = floor(q), f = q - i;
    f = f * f * (3.0 - 2.0 * f);
    int x0 = int(mod(i.x, n)), x1 = int(mod(i.x + 1.0, n)), y0 = int(i.y), s = int(n);
    return mix(mix(hs(ivec3(x0, y0, s)), hs(ivec3(x1, y0, s)), f.x), mix(hs(ivec3(x0, y0 + 1, s)), hs(ivec3(x1, y0 + 1, s)), f.x), f.y);
}
float tileF(vec2 p) { return tileN(p, 6.0) * 0.52 + tileN(p, 12.0) * 0.26 + tileN(p, 24.0) * 0.14 + tileN(p, 48.0) * 0.08; }

// ---- directions
float sq(float x) { return x * x; }
vec3 dirOf(float azDeg, float elDeg) {
    float a = radians(azDeg), e = radians(elDeg);
    return vec3(sin(a) * cos(e), sin(e), -cos(a) * cos(e));
}
vec3 sideOf(vec3 v) { return normalize(cross(v, abs(v.y) < 0.999 ? vec3(0.0, 1.0, 0.0) : vec3(1.0, 0.0, 0.0))); }
vec3 seenFrom(vec3 d, vec3 f) { // x right, y up, z towards f
    vec3 r = sideOf(f), u = cross(r, f);
    return vec3(dot(d, r), dot(d, u), dot(d, f));
}
float angleTo(vec3 d, vec3 f) { return atan(length(cross(d, f)), dot(d, f)); }
vec2 cubeUV(vec3 d) { // flat cells on the six sides of a cube: no pinching at the poles
    vec3 a = abs(d);
    if (a.x > a.y && a.x > a.z) return d.yz / a.x + vec2(d.x > 0.0 ? 3.0 : 13.0);
    if (a.y > a.z) return d.xz / a.y + vec2(d.y > 0.0 ? 23.0 : 33.0);
    return d.xy / a.z + vec2(d.z > 0.0 ? 43.0 : 53.0);
}
mat2 rot2(float a) { float c = cos(a), s = sin(a); return mat2(c, s, -s, c); }
float edgeAt(float e, float x, float w) { return smoothstep(e - w, e + w, x); }
float max3(vec3 c) { return max(c.r, max(c.g, c.b)); }
vec4 glow4(vec3 c) { return vec4(c, clamp(max3(c), 0.0, 1.0) * 0.6); }
vec4 put(vec4 c, vec3 col, float a) { return vec4(mix(c.rgb, col, a), mix(c.a, 1.0, a)); }
vec3 softTop(vec3 c, float lim, float room) { float m = max3(c); return m <= lim ? c : c * ((lim + room * (1.0 - exp(-(m - lim) / room))) / m); }

// ==================================================================================== plain and physical skies

//# node gradient_sky | Gradient sky | Sky | touch-grass
//# about A clean sky that runs from the horizon color up to the overhead color, with a glow around the sun.
//# use sky
//# color zenith Overhead 0.16 0.34 0.78
//# color horizon Horizon 0.62 0.74 0.86
//# color ground Below 0.30 0.34 0.30
//# color sunCol Sun 1 0.93 0.80
//# knob curve Curve 0.2 2 0.55
//# knob glow Sun_glow 0 3 1
//# knob disc Sun_disc 0 40 4
vec4 gradient_sky(vec3 p, vec3 zenith, vec3 horizon, vec3 ground, vec3 sunCol, float curve, float glow, float disc) {
    float y = p.y;
    vec3 c = y >= 0.0 ? mix(horizon, zenith, pow(clamp(y, 0.0, 1.0), curve)) : mix(horizon, ground, pow(clamp(-y, 0.0, 1.0), 0.45));
    float s = max(dot(p, sunDir), 0.0);
    c += sunCol * (pow(s, 12.0) * 0.18 + pow(s, 200.0) * 0.6) * glow;
    c += sunCol * smoothstep(0.99965, 0.9998, s) * disc;
    return vec4(c, 1.0);
}

const float R_BOT = 6360.0;
const float R_TOP = 6460.0;
const vec3 RAY_S = vec3(0.005802, 0.013558, 0.0331);
const vec3 OZONE_A = vec3(0.000650, 0.001881, 0.000085);
const float MIE_EXT = 0.00444;
float raySphere(float r, float mu, float R) {
    float b = r * mu, c = r * r - R * R, d = b * b - c;
    if (d < 0.0) return -1.0;
    float s = sqrt(d), t0 = -b - s, t1 = -b + s;
    return t0 >= 0.0 ? t0 : (t1 >= 0.0 ? t1 : -1.0);
}
vec3 airLoss(float h, vec3 much) { // light lost per km at this height
    return RAY_S * exp(-h / 8.0) * much.x + vec3(MIE_EXT * exp(-h / 1.2) * much.y) + OZONE_A * max(0.0, 1.0 - abs(h - 25.0) / 15.0) * much.z;
}
vec3 sunThrough(vec3 q, vec3 s, vec3 much) { // how much sunlight gets to this point
    float r = length(q), mu = dot(q, s) / r;
    if (raySphere(r, mu, R_BOT) > 0.0) return vec3(0.0);
    float len = raySphere(r, mu, R_TOP);
    vec3 sum = vec3(0.0);
    for (int i = 0; i < 5; i++) {
        float a = float(i) / 5.0, b = float(i + 1) / 5.0, t0 = len * a * a, t1 = len * b * b;
        sum += airLoss(max(length(q + s * (0.5 * (t0 + t1))) - R_BOT, 0.0), much) * (t1 - t0);
    }
    return exp(-sum);
}

//# node real_air | Real atmosphere | Sky | touch-grass
//# about The sky as real air makes it: blue by day, red when the sun is low.
//# use sky
//# knob airK Air 0 4 1
//# knob hazeK Haze 0 10 1
//# knob ozoneK Ozone 0 4 1
//# knob spread Haze_glow 0 0.95 0.8
//# knob high Height_in_km 0 60 0.2
//# knob bright Brightness 1 60 16
//# knob disc Sun_disc 0 4 1
//# knob count Steps 8 32 18 1
vec4 real_air(vec3 p, float airK, float hazeK, float ozoneK, float spread, float high, float bright, float disc, float count) {
    vec3 much = vec3(airK, hazeK, ozoneK), s = normalize(sunDir);
    float r0 = R_BOT + high + 0.05;
    float tG = raySphere(r0, p.y, R_BOT), tT = raySphere(r0, p.y, R_TOP);
    float len = tG > 0.0 ? tG : tT;
    float c = dot(p, s), g2 = spread * spread;
    float pR = 3.0 / (16.0 * PI) * (1.0 + c * c);
    float pM = 3.0 / (8.0 * PI) * (1.0 - g2) * (1.0 + c * c) / ((2.0 + g2) * pow(max(1.0 + g2 - 2.0 * spread * c, 0.0001), 1.5));
    int n = int(count + 0.5);
    vec3 L = vec3(0.0), T = vec3(1.0);
    for (int i = 0; i < n; i++) {
        float a = float(i) / float(n), b = float(i + 1) / float(n);
        float t0 = len * a * a, t1 = len * b * b, dt = t1 - t0;
        vec3 q = vec3(0.0, r0, 0.0) + p * (0.5 * (t0 + t1));
        float h = max(length(q) - R_BOT, 0.0);
        vec3 scatR = RAY_S * exp(-h / 8.0) * airK, ext = max(airLoss(h, much), vec3(0.0000001));
        float scatM = MIE_EXT * 0.9 * exp(-h / 1.2) * hazeK;
        vec3 S = sunThrough(q, s, much) * (scatR * pR + vec3(scatM * pM) + (scatR + vec3(scatM)) * 0.055);
        vec3 keep = exp(-ext * dt);
        L += T * S * (1.0 - keep) / ext;
        T *= keep;
    }
    vec3 o = L * bright;
    if (tG <= 0.0) o += T * smoothstep(0.99996, 0.99999, c) * disc * 20.0;
    return vec4(vec3(1.0) - exp(-o), 1.0);
}

//# node broken_cumulus | Broken cumulus | Sky | breakit
//# about A clear late afternoon with broken heaps of cloud, bright on the side of the sun.
//# use sky
//# color zen Overhead 0.075 0.19 0.50
//# color hor Horizon 0.50 0.66 0.88
//# color lit Lit_cloud 1.65 1.52 1.34
//# color shade Cloud_shade 0.50 0.56 0.66
//# knob cover Clouds 0 1 0.5
//# knob size Cloud_size 0.3 3 1
//# knob drift Drift 0 5 0
//# knob disc Sun_disc 0 40 8
vec4 broken_cumulus(vec3 p, vec3 zen, vec3 hor, vec3 lit, vec3 shade, float cover, float size, float drift, float disc) {
    vec3 s = sunDir;
    float mu = max(dot(p, s), 0.0), h = max(p.y, 0.0);
    vec3 c = mix(hor, zen, pow(h, 0.42)) * 1.35;
    c += vec3(1.0, 0.62, 0.30) * pow(mu, 6.0) * 0.30 * (1.0 - h);
    c += vec3(1.0, 0.80, 0.55) * (pow(mu, 60.0) * 0.7 + pow(mu, 500.0) * 3.0);
    c += vec3(1.0, 0.9, 0.75) * smoothstep(0.99985, 0.99995, mu) * disc;
    if (p.y > 0.015) {
        vec2 q = p.xz / (p.y + 0.10) * 1.15 / size + vec2(3.1, 1.7) + vec2(0.012, 0.005) * time * drift;
        vec2 q2 = q + s.xz * 0.16;
        float n = fbPlain(q) + 0.35 * fbPlain(q * 3.7 + 9.0) - 0.17;
        float n2 = fbPlain(q2) + 0.35 * fbPlain(q2 * 3.7 + 9.0) - 0.17;
        float th = 0.70 - 0.40 * cover, cov = smoothstep(th, th + 0.24, n);
        float l = clamp(0.62 + (n - n2) * 3.2, 0.0, 1.0);
        vec3 cl = mix(shade, lit, l);
        cl += vec3(1.0, 0.85, 0.6) * pow(mu, 8.0) * (1.0 - cov) * 1.2;
        float hz = smoothstep(0.015, 0.16, p.y);
        c = mix(c, mix(hor * 1.4, cl, hz), cov * (0.30 + 0.62 * hz));
    }
    if (p.y < 0.0) c = mix(c, vec3(0.20, 0.20, 0.19), smoothstep(0.0, -0.08, p.y));
    return vec4(c, 1.0);
}

//# node bryce_sky | Dream landscape sky | Sky | portark
//# about The deep blue sky with soft white clouds of an old landscape program.
//# use sky
//# color zen Overhead 0.08 0.18 0.58
//# color hor Horizon 0.60 0.72 0.90
//# color ground Below 0.42 0.40 0.52
//# color cloud Clouds 1 0.98 0.95
//# knob cover Cloud_amount 0 1 0.5
//# knob size Cloud_size 0.3 3 1
//# knob speed Change 0 20 1
vec4 bryce_sky(vec3 p, vec3 zen, vec3 hor, vec3 ground, vec3 cloud, float cover, float size, float speed) {
    float y = p.y, s = max(dot(p, sunDir), 0.0);
    vec3 c = y > 0.0 ? mix(hor, zen, pow(y, 0.55)) : mix(hor, ground, pow(-y, 0.6));
    c += vec3(1.0, 0.78, 0.45) * pow(s, 8.0) * 0.35;
    if (y > 0.02) {
        vec2 q = p.xz / (y + 0.12) * 1.6 / size;
        float th = 0.68 - 0.40 * cover;
        float cl = smoothstep(th, th + 0.27, fb3(vec3(q, time * 0.01 * speed), 5));
        float l = 0.75 + 0.25 * fb3(vec3(q * 1.7 + sunDir.xz, 3.0), 5);
        c = mix(c, cloud * l, cl * smoothstep(0.02, 0.25, y) * 0.85);
    }
    c += vec3(1.0, 0.9, 0.7) * smoothstep(0.9993, 0.9997, s) * 4.0;
    return vec4(c, 1.0);
}

// ==================================================================================== the horizon (awalk)

float ridgeAt(float az, float k, float row) { return tileF(vec2(az * k, row)) * 0.65 + tileF(vec2(az * k * 4.0, row + 0.37)) * 0.26 + tileN(vec2(az * k * 13.0, row + 0.11), 48.0) * 0.09; }

//# node far_ranges | Far mountains | Sky | awalk
//# about Three rows of mountains fading into the haze, to lay over any sky.
//# use sky
//# choice kind Kind Mountains|Mesas|Snowy_peaks|Green_hills 0
//# knob high Height 0.2 3 1
//# knob hazeK Haze 0 1.5 1
//# knob light Light 0 2 1
//# color hazeCol Haze_color 0.52 0.66 0.84
//# color sunCol Sunlight 1 0.9 0.75
vec4 far_ranges(vec3 p, float kind, float high, float hazeK, float light, vec3 hazeCol, vec3 sunCol) {
    int m = int(kind + 0.5);
    float az = atan(p.x, -p.z) / TAU, el = p.y / max(length(p.xz), 0.001);
    float H = (m == 2 ? 0.26 : (m == 3 ? 0.11 : 0.10)) * high;
    vec4 c = vec4(0.0);
    for (int i = 0; i < 3; i++) {
        float fi = float(i), k = 2.0 + fi, row = 0.13 + fi * 0.29;
        float r0 = ridgeAt(az, k, row), r = r0, base = H * (1.0 - fi * 0.27);
        if (m == 1) r = mix(r, floor(r * 6.0 + 0.5) / 6.0, 0.72);
        float top = base * (r * 1.7 - 0.36);
        float a = smoothstep(top + px * 1.2, top, el) * smoothstep(0.0, 0.010, top);
        if (a <= 0.0) continue;
        vec3 rock = m == 1 ? vec3(0.50, 0.30, 0.20) : (m == 3 ? vec3(0.09, 0.14, 0.10) : vec3(0.23, 0.24, 0.28));
        if (m == 2) rock = mix(rock, vec3(0.85, 0.89, 0.97), smoothstep(-0.01, 0.05, el - top * 0.45 + (tileF(vec2(az * 40.0, el * 6.0)) - 0.5) * 0.09));
        float sl = ridgeAt(az + 0.004, k, row) - r0;
        float spots = (tileF(vec2(az * k * 5.0 + el * 1.5, el * 3.5 + fi * 0.3)) - 0.5) * 1.5;
        vec3 lt = (vec3(0.45, 0.50, 0.60) + sunCol * clamp(0.35 + sl * 3.0 + spots, 0.0, 1.0) * 2.4) * light;
        float hz = mix(1.0, 0.80 - fi * 0.17, smoothstep(-0.03, max(top * 0.7, 0.02), el));
        c = put(c, mix(rock * lt, hazeCol, clamp(hz * hazeK, 0.0, 1.0)), a);
    }
    return c;
}

//# node city_line | City skyline | Sky | awalk
//# about Rows of far off towers with lit windows, to lay over a night sky.
//# use sky
//# knob high Height 0.2 3 1
//# knob windows Lit_windows 0 1 0.38
//# knob bright Window_light 0 3 1
//# knob hazeK Haze 0 1.5 1
//# color wall Walls 0.045 0.047 0.055
//# color lamp Window_color 0.85 0.55 0.28
//# color hazeCol Haze_color 0.105 0.070 0.075
vec4 city_line(vec3 p, float high, float windows, float bright, float hazeK, vec3 wall, vec3 lamp, vec3 hazeCol) {
    float az = atan(p.x, -p.z) / TAU, el = p.y / max(length(p.xz), 0.001);
    vec4 c = vec4(0.0);
    for (int i = 0; i < 3; i++) {
        float fi = float(i), k = 2.0 + fi, base = 0.13 * high * (1.0 - fi * 0.27);
        float r = ridgeAt(az, k, 0.13 + fi * 0.29), cell = floor((az + 0.5) * k * 70.0), hh = hs(ivec3(int(cell), i, 41));
        r = 0.24 + r * 0.45 * step(0.12, hh) + 0.34 * hh * hh;
        float top = base * (r * 1.7 - 0.36);
        float a = smoothstep(top + px * 1.2, top, el) * smoothstep(0.0, 0.010, top);
        float hz = mix(1.0, 0.80 - fi * 0.17, smoothstep(-0.03, max(top * 0.7, 0.02), el));
        c = put(c, mix(wall, hazeCol, clamp(hz * hazeK, 0.0, 1.0)), a);
        vec2 w = vec2(az * k * 280.0, el * 260.0 / high), fw = fract(w);
        float on = step(1.0 - windows, hs2(w, 43 + i)) * step(0.0, el);
        c.rgb += lamp * on * step(0.25, fw.x) * step(0.35, fw.y) * a * 0.32 * bright;
    }
    return c;
}

//# node volcano | Volcano | Sky | awalk
//# about A volcano on the horizon with lava running down its side and smoke pouring out of the top.
//# use sky
//# knob where Direction -180 180 0
//# knob high Height 0.3 4 1.5
//# knob lava Lava 0 3 1
//# knob smoke Smoke 0 1.5 1
//# knob speed Speed 0 10 1
//# color rock Rock 0.085 0.070 0.068
//# color hot Lava_color 2.6 0.60 0.07
//# color hazeCol Haze_color 0.42 0.20 0.12
vec4 volcano(vec3 p, float where, float high, float lava, float smoke, float speed, vec3 rock, vec3 hot, vec3 hazeCol) {
    float az = atan(p.x, -p.z), el = p.y / max(length(p.xz), 0.001) / high;
    float da = (mod(az - radians(where) + PI, TAU) - PI) / high, t = time * speed;
    float r = ridgeAt(az / TAU, 2.0, 0.13), base = 0.17 * (r * 1.7 - 0.36), ad = abs(da);
    float top = max(base, min(0.245 + (r - 0.5) * 0.02, 0.03 + 0.275 * exp(-ad * 2.9) + (r - 0.5) * 0.04));
    float m = smoothstep(top + px * 1.2 / high, top, el) * smoothstep(0.0, 0.010, top);
    vec4 c = vec4(0.0);
    // what comes out of the top
    float up = max(el - 0.225, 0.0), wide = 0.10 + up * 0.75;
    float body = smoothstep(wide, wide * 0.25, abs(da - up * 0.55 + (tileF(vec2(0.7, el * 0.9 - t * 0.004)) - 0.5) * 0.22)) * smoothstep(0.0, 0.03, up) * smoothstep(1.5, 0.5, up);
    float puff = tileF(vec2(da * 0.55, el * 0.7 - t * 0.006)) * 0.7 + tileF(vec2(da * 1.9, el * 2.1 - t * 0.010)) * 0.3;
    vec3 sm = hazeCol * 0.42 * (0.55 + puff * 0.8) + hot * 0.5 * exp(-up * 16.0) * 0.6 * lava;
    c = put(c, sm, clamp(body * smoothstep(0.30, 0.55, puff) * 0.92 * smoke, 0.0, 1.0));
    // the mountain, with the lava on it
    float spots = (tileF(vec2(az / TAU * 10.0 + el * 1.5, el * 3.5)) - 0.5) * 1.5;
    vec3 lt = vec3(0.45, 0.50, 0.60) + vec3(2.0, 1.4, 1.0) * clamp(0.35 + spots, 0.0, 1.0);
    float hz = mix(1.0, 0.55, smoothstep(-0.03, max(top * 0.7, 0.02), el));
    c = put(c, mix(rock * lt, hazeCol, hz), m);
    float wob = (tileF(vec2(0.31, el * 1.7)) - 0.5) * 0.16 * smoothstep(0.25, 0.05, el);
    float run = smoothstep(0.007, 0.0, abs(da - wob)) + smoothstep(0.005, 0.0, abs(da + 0.035 + wob * 1.6)) * step(el, 0.19);
    c.rgb += hot * run * m * smoothstep(0.02, 0.10, el) * lava;
    return c;
}

// ==================================================================================== leaving the ground (muskism)

float starCells(vec2 q, float keep, int k) {
    vec2 c = floor(q), f = fract(q) - 0.5;
    vec2 off = vec2(hs2(c, k + 1), hs2(c, k + 2)) - 0.5;
    return step(keep, hs2(c, k)) * smoothstep(0.18, 0.0, length(f - off * 0.6)) * (0.4 + 0.9 * hs2(c, k + 3));
}

//# node leaving_air | Edge of space | Sky | muskism
//# about Climb from a hazy blue day through thin air into colored deep space.
//# use sky
//# knob alt Altitude 1 6.6 3.7
//# knob starK Stars 0 3 1
//# knob nebula Space_clouds 0 3 1
//# knob sunK Sun 0 2 1
//# color low Air_overhead 0.20 0.45 0.92
//# color hazy Horizon 0.84 0.90 0.97
//# color dark Space 0.004 0.006 0.02
vec4 leaving_air(vec3 p, float alt, float starK, float nebula, float sunK, vec3 low, vec3 hazy, vec3 dark) {
    float m = pow(10.0, alt), sp = smoothstep(2400.0, 9000.0, m);
    vec3 zen = mix(low, vec3(0.04, 0.08, 0.30), smoothstep(400.0, 3000.0, m));
    vec3 hor = mix(hazy, vec3(0.42, 0.62, 0.95), smoothstep(700.0, 3200.0, m));
    vec3 c = mix(hor, zen, smoothstep(-0.05, 0.8, p.y));
    float sd = angleTo(p, sunDir);
    c += vec3(1.0, 0.72, 0.42) * 0.22 * exp(-sd * 2.2) * (1.0 - sp) * sunK;
    c = mix(c, dark, sp);
    vec3 tint = vec3(0.02, 0.05, 0.12) * smoothstep(3.8, 4.4, alt);
    tint += vec3(0.30, 0.06, 0.02) * smoothstep(4.8, 5.15, alt) * (1.0 - smoothstep(5.45, 5.6, alt));
    tint += vec3(0.30, 0.17, 0.04) * smoothstep(5.45, 5.6, alt) * (1.0 - smoothstep(5.9, 6.05, alt));
    tint += vec3(0.22, 0.06, 0.34) * smoothstep(5.9, 6.1, alt) * (1.0 - smoothstep(6.3, 6.45, alt));
    tint += vec3(0.40, 0.28, 0.02) * smoothstep(6.3, 6.47, alt);
    vec2 q = vec2(p.x + p.z * 0.6, p.y + p.z * 0.3) * 2.6;
    float n = sin(q.x * 1.7 + sin(q.y * 2.3 + time * 0.05)) * sin(q.y * 1.3 + sin(q.x * 1.9 - time * 0.03)) * 0.5 + 0.5;
    float n2 = sin(q.x * 4.1 + n * 3.0) * sin(q.y * 3.7 - n * 2.0) * 0.5 + 0.5;
    c += tint * sp * (0.3 + 0.9 * n * n + 0.4 * n2 * n) * nebula;
    vec2 u = cubeUV(p);
    float st = starCells(u * 90.0, 0.965, 11) + starCells(u * 40.0, 0.975, 21) * 1.4 + starCells(u * 150.0, 0.985, 31) * 0.8;
    float tw = 0.75 + 0.25 * sin(time * 3.0 + u.x * 94.0 + u.y * 50.0);
    c += vec3(st * tw) * mix(vec3(0.85, 0.92, 1.0), vec3(1.0, 0.88, 0.7), n) * sp * 1.6 * starK;
    c += vec3(1.0, 0.93, 0.8) * (smoothstep(0.032, 0.0272, sd) * (3.0 + 3.0 * sp) + exp(-sd / 0.05) * (0.35 + 0.6 * sp)) * sunK;
    return vec4(c, 1.0);
}

// ==================================================================================== karamati

//# node candy_day | Candy hills day | Sky | karamati
//# about A toy-like sunny day with puffy clouds, slow sun rays and three rows of pastel hills.
//# use sky
//# color top Overhead 0.431 0.784 1
//# color hor Horizon 1 0.894 0.949
//# color hillCol Hills 0.62 0.84 0.72
//# knob cover Clouds 0 1 0.5
//# knob speed Cloud_speed 0 10 1
//# knob rayK Sun_rays 0 5 1
//# knob hills Hill_height 0 4 1
vec4 candy_day(vec3 p, vec3 top, vec3 hor, vec3 hillCol, float cover, float speed, float rayK, float hills) {
    float t = time, h = clamp(p.y, 0.0, 1.0);
    vec3 c = mix(hor, top, pow(h, 0.55)), sd = sunDir;
    float a = atan(dot(p, sideOf(sd)), dot(p, vec3(0.0, 1.0, 0.0) - sd * sd.y)), s = max(dot(p, sd), 0.0);
    c += smoothstep(-0.2, 0.2, sin(a * 14.0 + t * 0.15)) * 0.05 * pow(s, 3.0) * vec3(1.0, 0.95, 0.7) * rayK;
    c = mix(c, vec3(1.0, 0.97, 0.78), smoothstep(0.9975, 0.9985, s));
    c += pow(s, 40.0) * 0.3 * vec3(1.0, 0.85, 0.6);
    if (p.y > 0.0) {
        vec2 q = (p.xz / (p.y + 0.12) * 1.3 + vec2(t * 0.012, t * 0.005) * speed) * 0.55;
        float th = 0.76 - 0.40 * cover, n = fbPlain(q), n2 = fbPlain(q + vec2(0.06, 0.09));
        vec3 k = mix(mix(hor, vec3(0.85, 0.8, 1.0), 0.5), vec3(1.0, 0.99, 1.0), edgeAt(th + 0.04, n2 + 0.05, 0.012));
        c = mix(c, k, edgeAt(th, n, 0.012) * smoothstep(0.0, 0.1, p.y) * 0.95);
    }
    float az = atan(p.x, p.z), w = px * 1.2 + 0.0002, y = p.y;
    float h1 = 0.045 + 0.03 * sin(az * 3.0 + 1.0) + 0.016 * sin(az * 7.0 + 2.0) + 0.008 * sin(az * 17.0);
    float h2 = 0.022 + 0.017 * sin(az * 5.0 + 4.0) + 0.01 * sin(az * 11.0 + 0.5) + 0.004 * sin(az * 29.0);
    float h3 = 0.012 + 0.01 * sin(az * 4.0 + 2.5) + 0.006 * sin(az * 9.0 + 1.0) + 0.003 * sin(az * 23.0);
    c = mix(c, hor, smoothstep(0.0, -0.15, y) * 0.5);
    c = mix(c, mix(hor, vec3(0.72, 0.7, 0.95), 0.3), 1.0 - edgeAt(h1 * 1.6 * hills, y, w));
    c = mix(c, mix(hor, vec3(0.6, 0.78, 0.8), 0.42), 1.0 - edgeAt(h2 * 1.4 * hills, y, w));
    c = mix(c, mix(hor, hillCol, 0.45), 1.0 - edgeAt(h3 * hills, y, w));
    c = mix(c, hor, smoothstep(0.03, -0.01, y) * 0.6);
    return vec4(c, 1.0);
}

//# node toy_space | Toy space | Sky | karamati
//# about Cheerful cartoon space with a big ringed planet, a little blue one and soft colored clouds.
//# use sky
//# color top Overhead 0.040 0.031 0.125
//# color hor Horizon 0.227 0.165 0.416
//# color ball Planet 0.95 0.60 0.35
//# color ring Ring 1 0.9 0.7
//# knob where Planet_direction -180 180 20
//# knob high Planet_height -60 80 25
//# knob size Planet_size 0.3 3 1
//# knob starK Stars 0 0.5 0.1
//# knob nebula Space_clouds 0 3 1
vec4 toy_space(vec3 p, vec3 top, vec3 hor, vec3 ball, vec3 ring, float where, float high, float size, float starK, float nebula) {
    float w = px * 1.2;
    vec3 c = mix(hor, top, pow(clamp(p.y, 0.0, 1.0), 0.55));
    c += (vec3(0.35, 0.12, 0.45) * smoothstep(0.45, 0.8, fb3(p * 2.2 + 4.0, 5)) * 0.7 + vec3(0.1, 0.25, 0.45) * smoothstep(0.5, 0.85, fb3(p * 3.2 + 11.0, 5)) * 0.5) * nebula;
    vec2 q = cubeUV(p) * 50.0, i = floor(q);
    float h = hs2(i, 5);
    vec2 o = fract(q) - 0.5 - (vec2(hs2(i, 6), hs2(i, 7)) - 0.5) * 0.6;
    float star = (1.0 - smoothstep(0.02, 0.09 + 0.08 * step(0.97, h), length(o))) * step(1.0 - starK, h) * (0.6 + 0.4 * sin(time * (1.0 + h * 3.0) + h * 40.0));
    c += star * vec3(1.0, 0.95, 0.85);
    vec3 pd = dirOf(where, high), e = p - pd, sd = sideOf(pd);
    float pa = angleTo(p, pd), pl = 1.0 - edgeAt(0.16 * size, pa, w);
    vec3 lt = normalize(vec3(0.0, 1.0, 0.0) - sd);
    vec3 pc = mix(ball, vec3(1.0, 0.85, 0.55), sin(dot(p, vec3(0.0, 1.0, 0.3)) * 70.0 / size) * 0.5 + 0.5) * (0.65 + 0.35 * dot(e, lt) * 6.0 / size);
    c = mix(c, pc, pl);
    vec3 rn = normalize(vec3(0.15, 1.0, -0.2));
    float rd = dot(e, rn), rr = length(e - rn * rd);
    float band = (1.0 - edgeAt(0.004 * size, abs(rd), w)) * edgeAt(0.2 * size, rr, w) * (1.0 - edgeAt(0.29 * size, rr, w)) * (pl > 0.5 && e.y > 0.0 ? 0.0 : 1.0) * step(0.0, dot(p, pd));
    c = mix(c, ring, band * 0.8);
    vec3 bd = dirOf(where - 65.0, high - 8.0);
    c = mix(c, mix(vec3(0.3, 0.6, 1.0), vec3(0.5, 0.9, 0.6), step(0.55, fb3(p * 40.0, 4))), 1.0 - edgeAt(0.05 * size, angleTo(p, bd), w));
    return vec4(c, 1.0);
}

//# node candy_burst | Candy sunburst | Sky | karamati
//# about Big candy colored rays turning slowly around a bright spot.
//# use sky
//# color top Ray_color 1 0.722 0.878
//# color hor Second_color 1 0.957 0.784
//# knob where Direction -180 180 0
//# knob high Height -80 80 14
//# knob count Rays 2 40 12 1
//# knob speed Speed -10 10 1
//# knob spot Bright_spot 0 1 0.12
vec4 candy_burst(vec3 p, vec3 top, vec3 hor, float where, float high, float count, float speed, float spot) {
    vec3 q = seenFrom(p, dirOf(where, high));
    float ang = atan(q.y, q.x), rr = atan(length(q.xy), q.z);
    float ray = edgeAt(0.0, sin(ang * count + time * 0.25 * speed), clamp(px * count / max(sin(rr), 0.001), 0.001, 1.0));
    vec3 c = mix(mix(top, hor, 0.35), top, ray);
    c = mix(c, vec3(1.0, 0.98, 0.9), (1.0 - edgeAt(spot, rr, px * 1.2)) * 0.9 * step(0.001, spot));
    c = mix(c, c * 0.8 + vec3(0.1, 0.05, 0.15) * 0.2, smoothstep(0.5, 1.4, rr) * 0.5);
    return vec4(c, 1.0);
}

// ==================================================================================== the star atlas (plannet)

const vec3 INK = vec3(0.043, 0.060, 0.105);
const vec3 ICE = vec3(0.74, 0.80, 0.80);
float engrave(float x, float tone, float w) { // one engraved line per whole step of x, covering tone of the gap
    float f = abs(fract(x) - 0.5) * 2.0;
    w = clamp(w * 2.0, 0.002, 1.0);
    float a = smoothstep(1.0 - tone - w, 1.0 - tone + w, f);
    a = mix(a, tone, smoothstep(0.5, 1.0, w));
    return a * smoothstep(0.0, 0.06, tone);
}
float thinLine(float d, float w) { return clamp(w - abs(d) + 0.5, 0.0, 1.0); }
float discPx(float d) { return clamp(0.5 - d, 0.0, 1.0); }

//# node engraved_galaxy | Engraved galaxy | Sky | plannet
//# about A spiral galaxy drawn in engraved lines and dots, like a plate from an old star atlas.
//# use sky
//# knob where Direction -180 180 0
//# knob high Height -80 80 25
//# knob size Size 0.1 1.5 0.5
//# knob order Tidiness 0 1 0.7
//# knob speed Turning -10 10 1
//# color paper Line_color 0.93 0.875 0.75
//# color hot Core_color 0.86 0.63 0.25
//# color red Dots 0.80 0.26 0.15
vec4 engraved_galaxy(vec3 p, float where, float high, float size, float order, float speed, vec3 paper, vec3 hot, vec3 red) {
    vec3 v = seenFrom(p, dirOf(where, high));
    if (v.z < 0.05) return vec4(0.0);
    float U = size / max(px, 0.00001), t = time * speed;
    vec2 q = v.xy / v.z / size, g = rot2(-0.42) * q;
    g.y *= 1.75;
    float gr = length(g);
    if (gr > 1.6) return vec4(0.0);
    float ga = atan(g.y, g.x) - t * 0.035;
    float wob = (fb3(vec3(g * 3.0, 4.0), 5) - 0.48) * mix(2.2, 0.35, order);
    float arm = 0.5 + 0.5 * cos(2.0 * ga + 6.2 * log(gr + 0.09) + wob * 2.0);
    float tone = (exp(-gr * 5.0) * 1.1 + exp(-gr * 0.9) * pow(arm, 3.0) * 0.95 + 0.07) * (1.0 - smoothstep(0.75, 1.2, gr - arm * 0.12));
    float ln = engrave(gr * 30.0 + ga / TAU * 4.0 + wob * 0.8, clamp(tone, 0.0, 0.92), 30.0 * 1.75 / U);
    vec4 c = put(vec4(0.0), mix(mix(paper, ICE, 0.4), hot, smoothstep(0.85, 0.1, gr)), ln * 0.92);
    vec2 cg = rot2(t * 0.035) * g * 17.0, id = floor(cg), cf = fract(cg) - 0.5 - (vec2(hs2(id, 1), hs2(id, 2)) - 0.5) * 0.6;
    float dotr = 0.10 + 0.12 * hs2(id, 3);
    float dd = clamp((dotr - length(cf)) / 17.0 * U + 0.5, 0.0, 1.0) * step(hs2(id, 4), tone * 0.95);
    return put(c, hs2(id, 5) > 0.72 ? red : hot, dd);
}

//# node engraved_world | Engraved planet | Sky | plannet
//# about A turning planet with seas, land and clouds, shaded with engraved lines.
//# use sky
//# knob where Direction -180 180 0
//# knob high Height -80 80 25
//# knob size Size 2 60 20
//# knob sea Sea 0 1 0.5
//# knob life Green 0 1 0.6
//# knob speed Turning -10 10 1
//# color land Land 0.74 0.56 0.36
//# color water Water 0.20 0.36 0.48
//# toggle rings Rings 1
vec4 engraved_world(vec3 p, float where, float high, float size, float sea, float life, float speed, vec3 land, vec3 water, float rings) {
    const vec3 PAPER = vec3(0.93, 0.875, 0.75), GOLD = vec3(0.86, 0.63, 0.25), VERD = vec3(0.30, 0.54, 0.44);
    vec3 v = seenFrom(p, dirOf(where, high));
    if (v.z < 0.05) return vec4(0.0);
    float R = 0.60, unit = tan(radians(size) * 0.5) / R, U = unit / max(px, 0.00001);
    vec2 q = v.xy / v.z / unit;
    q.y = -q.y;
    float r = length(q);
    if (r > 1.25) return vec4(0.0);
    vec4 c = vec4(0.0);
    vec2 oq = rot2(0.22) * q;
    float front = step(0.0, oq.y);
    oq.y *= 3.4;
    float od = length(oq);
    float band = smoothstep(0.80, 0.81, od) * (1.0 - smoothstep(1.12, 1.13, od)) * (1.0 - smoothstep(0.93, 0.935, od) * (1.0 - smoothstep(0.96, 0.965, od)));
    float ringA = engrave(od * 46.0, 0.62, 46.0 * 2.2 / U) * band * rings * 0.9;
    if (front < 0.5 && r > R) c = put(c, GOLD, ringA);
    float ball = discPx((r - R) * U);
    if (ball > 0.0) {
        vec2 n2 = q / R;
        float z = sqrt(max(0.0, 1.0 - dot(n2, n2)));
        vec3 n = vec3(n2, z), m = n;
        m.xy = rot2(0.32) * m.xy;
        m.xz = rot2(time * 0.045 * speed) * m.xz;
        float hgt = fb3(m * 2.1 + 7.0, 5) + 0.35 * (vn3(m * 1.3 + 3.0) - 0.5), lvl = mix(0.30, 0.56, sea);
        float gw = 2.5 / (U * R) / max(z, 0.2), on = clamp((hgt - lvl) / gw + 0.5, 0.0, 1.0);
        float green = smoothstep(0.62, 0.30, fb3(m * 3.7 + 5.0, 5) + 0.30 - life * 0.62);
        vec3 lc = mix(land, VERD, green), sc = mix(water, water * vec3(0.75, 1.25, 1.0), life * 0.5);
        sc = mix(sc, mix(sc, PAPER, 0.55), engrave(m.y * 26.0 + (vn3(m * 5.0) - 0.5) * 1.1, 0.30, 26.0 / (U * R) * 1.6));
        vec3 bc = mix(sc, lc, on);
        float contour = thinLine((hgt - lvl) / gw, 1.0) + 0.45 * on * engrave((hgt - lvl) * 16.0, 0.12, gw * 16.0);
        bc = mix(bc, INK, clamp(contour, 0.0, 1.0) * 0.8);
        bc = mix(bc, mix(ICE, PAPER, 0.5), smoothstep(0.0, 0.03, abs(m.y) + (hgt - 0.5) * 0.35 - 0.92));
        float cl = fb3(m * vec3(2.4, 4.2, 2.4) + vec3(time * 0.02 * speed, 9.0, 0.0), 5);
        bc = mix(bc, PAPER, smoothstep(0.60, 0.62, cl + sea * 0.05) * 0.78);
        float lit = dot(n, normalize(vec3(-0.80, -0.36, 0.46)));
        float hatch = engrave(n2.y * 24.0 + n2.x * 3.0 + z * 4.0, smoothstep(0.62, -0.10, lit) * 1.05, 26.0 / (U * R));
        c = put(c, mix(bc, INK * 0.9, max(hatch * 0.82, smoothstep(0.02, -0.16, lit) * 0.94)), ball);
    }
    c = put(c, PAPER, thinLine((r - R - 0.004) * U, 0.9) * 0.85);
    if (front > 0.5) c = put(c, GOLD, ringA);
    return c;
}

// ==================================================================================== old console (divers)

const float BAYER[16] = float[16](0.0, 8.0, 2.0, 10.0, 12.0, 4.0, 14.0, 6.0, 3.0, 11.0, 1.0, 9.0, 15.0, 7.0, 13.0, 5.0);

//# node console_dusk | Old console dusk | Sky | divers
//# about A dusk sky in very few colors with a dither pattern and blocky stars, like a game from 1997.
//# use sky
//# color top Overhead 0.07 0.06 0.22
//# color hor Horizon 0.92 0.38 0.36
//# color fogCol Fog_below 0.40 0.22 0.32
//# color sunCol Sun 1 0.55 0.35
//# knob starK Stars 0 1 0.6
//# knob shades Shades 3 64 31 1
//# knob dither Dither 0 4 1
//# knob dots Dot_size 1 8 2
vec4 console_dusk(vec3 p, vec3 top, vec3 hor, vec3 fogCol, vec3 sunCol, float starK, float shades, float dither, float dots) {
    vec3 c = mix(hor, top, pow(clamp(p.y, 0.0, 1.0), 0.55));
    float s = max(dot(p, sunDir), 0.0);
    c += sunCol * (pow(s, 12.0) * 0.25 + pow(s, 400.0) * 1.5);
    if (s > 0.9985) c = mix(c, vec3(1.0, 0.97, 0.85), 0.9);
    if (p.y > 0.05) {
        float st = hs2(vec2(atan(p.x, p.z) * 180.0, p.y * 160.0), 3);
        if (st > 0.996) c += vec3(0.7) * starK * (st - 0.996) * 250.0;
    }
    c = mix(fogCol, c, smoothstep(-0.12, 0.06, p.y));
    ivec2 b = ivec2(floor(cubeUV(p) / max(px * dots, 0.00001))) & 3;
    c = clamp(c + (BAYER[b.y * 4 + b.x] / 16.0 - 0.47) / 24.0 * dither * 31.0 / shades, 0.0, 1.0);
    return vec4(floor(c * shades + 0.5) / shades, 1.0);
}

// ==================================================================================== the altars (grap)

vec3 altarAir(vec3 d, vec3 hor, vec3 top, vec3 pit) {
    return d.y > 0.0 ? mix(hor, top, pow(clamp(d.y, 0.0, 1.0), 0.42)) : mix(hor, pit, pow(clamp(-d.y * 1.5, 0.0, 1.0), 0.75));
}
vec3 altarStars(vec3 d, vec3 tint, float amt) {
    vec3 s = d * 160.0, f = fract(s) - 0.5;
    float h = hs(ivec3(floor(s)));
    if (h <= 0.986 || d.y <= 0.0) return vec3(0.0);
    return tint * smoothstep(0.32, 0.0, length(f)) * (h - 0.986) * 70.0 * amt * (0.6 + 0.4 * sin(time * 2.0 + h * 90.0)) * smoothstep(0.05, 0.3, d.y);
}
float altarCloud(vec3 d, float spd) {
    vec2 q = d.xz / (d.y + 0.12);
    return vn2(q * 1.3 + vec2(time * 0.02 * spd, 0.0), 7) * 0.6 + vn2(q * 3.1 - vec2(time * 0.035 * spd, time * 0.01), 7) * 0.4;
}
vec3 altarPit(vec3 d, out float n, out float vein) { // x, y: the spot down there. z: how deep you look
    vec2 q = d.xz / max(-d.y, 0.04) * 40.0;
    n = vn2(q * 0.07 + vec2(time * 0.03, -time * 0.02), 7) * 0.65 + vn2(q * 0.21 - vec2(time * 0.05, time * 0.04), 7) * 0.35;
    vein = pow(1.0 - abs(vn2(q * 0.11 + vec2(-time * 0.02, time * 0.03), 7) - 0.5) * 2.0, 8.0);
    return vec3(q, smoothstep(0.02, 0.4, -d.y));
}

//# node burning_horizon | Burning horizon | Sky | grap
//# about A hellish sky with a black moon ringed in fire above a sea of cracked lava.
//# use sky
//# color hor Horizon 0.26 0.035 0.04
//# color top Overhead 0.018 0.008 0.03
//# color halo Moon_fire 1 0.30 0.12
//# color cloud Clouds 0.16 0.02 0.03
//# color lo Lava_dark 0.07 0.008 0.01
//# color hi Lava_bright 0.95 0.32 0.06
//# knob size Moon_size 1 30 11
//# knob starK Stars 0 4 1
//# knob glow Lava_glow 0 3 1
vec4 burning_horizon(vec3 p, vec3 hor, vec3 top, vec3 halo, vec3 cloud, vec3 lo, vec3 hi, float size, float starK, float glow) {
    vec3 c = altarAir(p, hor, top, vec3(0.55, 0.12, 0.03) * glow);
    if (p.y > 0.0) {
        c += altarStars(p, vec3(0.9, 0.75, 0.7), starK);
        c = mix(c, cloud, smoothstep(0.45, 0.85, altarCloud(p, 1.0)) * smoothstep(0.55, 0.05, p.y) * 0.8);
    }
    float a = angleTo(p, sunDir), R = radians(size) * 0.5;
    if (a < R) c = vec3(0.012, 0.0, 0.004) + vec3(0.25, 0.03, 0.02) * smoothstep(R * 0.7, R, a);
    else { float k = a - R; c += halo * exp(-k * 20.0) * 0.9 + vec3(1.0, 0.85, 0.6) * exp(-k * 110.0) * 1.4; }
    if (p.y < 0.0) {
        float n, vein;
        vec3 q = altarPit(p, n, vein);
        float crack = smoothstep(0.6, 0.78, n) * 0.7 + vein * 0.8;
        vec3 ab = mix(lo, hi, clamp(crack, 0.0, 1.0)) + vec3(1.0, 0.8, 0.4) * smoothstep(0.82, 0.92, n) * 0.6;
        c = mix(c * (1.0 - q.z * 0.6), ab * glow, q.z * 0.92);
    }
    return vec4(c, 1.0);
}

//# node frozen_night | Frozen night | Sky | grap
//# about A cold night with a pale moon, green curtains of light and black cracked ice far below.
//# use sky
//# color hor Horizon 0.30 0.38 0.50
//# color top Overhead 0.03 0.05 0.12
//# color curtainA Curtain_low 0.1 0.9 0.6
//# color curtainB Curtain_high 0.4 0.3 1
//# color hi Ice_cracks 0.40 0.78 1
//# knob aurK Curtains 0 4 1
//# knob starK Stars 0 4 1
//# knob size Moon_size 1 30 11
vec4 frozen_night(vec3 p, vec3 hor, vec3 top, vec3 curtainA, vec3 curtainB, vec3 hi, float aurK, float starK, float size) {
    float T = time;
    vec3 c = altarAir(p, hor, top, vec3(0.16, 0.30, 0.48));
    if (p.y > 0.0) {
        c += altarStars(p, vec3(0.8, 0.85, 1.0), starK);
        c = mix(c, hor * 0.6 + top, smoothstep(0.45, 0.85, altarCloud(p, 1.0)) * smoothstep(0.55, 0.05, p.y) * 0.8);
        float x = atan(p.z, p.x), band = vn2(vec2(x * 3.0 + T * 0.05, T * 0.03), 7);
        float curtain = smoothstep(0.08, 0.2, p.y) * smoothstep(0.55, 0.22, p.y + band * 0.12);
        float ray = 0.5 + 0.5 * sin(x * 60.0 + vn2(vec2(x * 8.0, T * 0.2), 7) * 6.0);
        c += mix(curtainA, curtainB, smoothstep(0.15, 0.4, p.y)) * curtain * ray * band * 0.45 * aurK;
    }
    float a = angleTo(p, sunDir), R = radians(size) * 0.5;
    if (a < R) c = vec3(0.85, 0.9, 1.0) * (0.85 + 0.15 * vn3(p * 90.0));
    else c += vec3(0.4, 0.6, 1.0) * exp(-(a - R) * 20.0) * 0.5;
    if (p.y < 0.0) {
        float n, vein;
        vec3 q = altarPit(p, n, vein);
        float crack = pow(1.0 - abs(vn2(q.xy * 0.05, 7) - 0.5) * 2.0, 18.0) * 0.55 + vein * 0.12;
        vec3 ab = mix(vec3(0.008, 0.015, 0.04), hi, clamp(crack, 0.0, 1.0)) + vec3(0.6, 0.7, 0.8) * pow(vn2(q.xy * 0.9, 7), 6.0) * 0.15;
        c = mix(c * (1.0 - q.z * 0.6), ab, q.z * 0.92);
    }
    return vec4(c, 1.0);
}

//# node watching_eye | Watching eye | Sky | grap
//# about A purple starry void where a huge slitted eye hangs in the place of the moon and looks around.
//# use sky
//# color hor Horizon 0.10 0.025 0.18
//# color top Overhead 0.008 0 0.025
//# color iris Iris 0.9 0.25 1
//# color inner Inner_iris 1 0.85 0.4
//# color glow Glow 0.80 0.30 1
//# knob size Eye_size 4 60 23
//# knob wide How_open 0 1 0.7
//# knob starK Stars 0 5 2
vec4 watching_eye(vec3 p, vec3 hor, vec3 top, vec3 iris, vec3 inner, vec3 glow, float size, float wide, float starK) {
    float T = time;
    vec3 c = altarAir(p, hor, top, vec3(0.18, 0.04, 0.32));
    if (p.y > 0.0) {
        c += altarStars(p, vec3(0.9, 0.75, 0.7), starK);
        c = mix(c, hor * 0.6 + top, smoothstep(0.45, 0.85, altarCloud(p, 1.0)) * smoothstep(0.55, 0.05, p.y) * 0.25);
    }
    if (p.y < 0.0) {
        float n, vein;
        vec3 q = altarPit(p, n, vein);
        vec2 s = q.xy * 0.25;
        float h = hs2(s, 3);
        vec3 hi = vec3(0.60, 0.30, 1.0);
        vec3 ab = vec3(0.004, 0.0, 0.015) + hi * smoothstep(0.25, 0.0, length(fract(s) - 0.5)) * step(0.93, h) * (0.6 + 0.4 * sin(T * 3.0 + h * 50.0)) + hi * 0.25 * sqrt(vein) * smoothstep(0.5, 0.9, n);
        c = mix(c * (1.0 - q.z * 0.6), ab, q.z * 0.92);
    }
    vec3 v = seenFrom(p, sunDir);
    if (v.z > 0.0) {
        vec2 e = v.xy / sin(radians(size) * 0.5);
        float le = length(e), slit = mix(0.0, 0.62, max(wide, smoothstep(0.96, 1.0, sin(T * 0.37)) * 0.9));
        if (le < 1.0 && abs(e.y) < sqrt(max(0.0, 1.0 - e.x * e.x)) * slit) {
            vec2 look = vec2(sin(T * 0.21), sin(T * 0.13) * 0.5) * 0.12, g = e - look;
            float r = length(g);
            vec3 ic = mix(iris, inner, smoothstep(0.3, 0.0, r)) * (0.6 + 0.4 * vn2(vec2(atan(g.y, g.x) * 8.0, r * 10.0), 7));
            vec3 white = vec3(0.35, 0.25, 0.4) + vec3(0.6, 0.05, 0.1) * pow(vn2(e * 14.0, 7), 3.0);
            c = r < 0.42 ? (abs(g.x) < 0.06 * (1.0 - r * 1.5) ? vec3(0.0) : ic) : white;
        } else c += glow * exp(-max(le - 1.0, 0.0) * 6.0) * 0.35;
    }
    return vec4(c, 1.0);
}

//# node drowned_sky | Drowned moon storm | Sky | grap
//# about Fast gray storm clouds over a black sea, with a moon drowned behind them and flashes of lightning.
//# use sky
//# color hor Horizon 0.17 0.20 0.24
//# color top Overhead 0.04 0.05 0.07
//# color hi Waves 0.30 0.42 0.50
//# color flashCol Lightning 0.45 0.50 0.75
//# knob bolts Flashes 0 1 0.35
//# knob speed Cloud_speed 0 20 4
//# knob moonK Moon 0 4 1
vec4 drowned_sky(vec3 p, vec3 hor, vec3 top, vec3 hi, vec3 flashCol, float bolts, float speed, float moonK) {
    float T = time, id = floor(T * 1.3), f = fract(T * 1.3);
    float fl = step(1.0 - bolts, hs(ivec3(int(id), 5, 9))) * (exp(-f * 7.0) + 0.6 * exp(-abs(f - 0.28) * 22.0));
    vec3 c = altarAir(p, hor, top, vec3(0.07, 0.09, 0.12)) + flashCol * fl * 0.35;
    if (p.y > 0.0) {
        float cl = altarCloud(p, speed);
        c = mix(c, hor * 0.55 + flashCol * fl * 0.66, clamp(smoothstep(0.25, 0.85, cl) * smoothstep(0.55, 0.05, p.y) + smoothstep(0.1, 0.6, p.y) * 0.6 * cl, 0.0, 1.0));
    }
    c += vec3(0.8, 0.85, 0.9) * exp(-max(angleTo(p, sunDir) - 0.095, 0.0) * 12.0) * 0.25 * moonK;
    if (p.y < 0.0) {
        float n, vein;
        vec3 q = altarPit(p, n, vein);
        float wv = vn2(q.xy * 0.18 + vec2(T * 0.25, T * 0.1), 7) * 0.6 + vn2(q.xy * 0.5 - vec2(T * 0.4, 0.0), 7) * 0.4;
        vec3 ab = mix(vec3(0.008, 0.012, 0.018), hi * 0.5, smoothstep(0.35, 0.8, wv)) + vec3(0.8, 0.9, 1.0) * smoothstep(0.78, 0.86, wv) * 0.25 + flashCol * fl * 0.6;
        c = mix(c * (1.0 - q.z * 0.6), ab, q.z * 0.92);
    }
    return vec4(c, 1.0);
}

// ==================================================================================== lights in the night

//# node northern_lights | Northern lights | Sky | skiibal
//# about Tall winding curtains of light with rays running along them, to lay over a night sky.
//# use sky
//# color low Hem 0.10 1 0.42
//# color mid Middle 0.20 0.55 0.95
//# color tip Top 0.75 0.18 0.80
//# knob bright Brightness 0 4 1
//# knob speed Speed 0 10 1
//# knob bends Winding 0 6 3.4
//# knob rayK Rays 0 2 1
//# knob turnK Direction -180 180 0
//# knob count Steps 8 48 32 1
vec4 northern_lights(vec3 p, vec3 low, vec3 mid, vec3 tip, float bright, float speed, float bends, float rayK, float turnK, float count) {
    if (p.y < 0.03) return vec4(0.0);
    float t = time * speed, j = hs(ivec3(floor(p * 2500.0)));
    vec2 dz = rot2(radians(turnK)) * p.xz;
    vec3 acc = vec3(0.0);
    int N = int(count + 0.5);
    for (int i = 0; i < N; i++) {
        float k = (float(i) + j) / float(N), h = 1.0 + 1.25 * k;
        vec2 q = dz * h / (p.y + 0.10);
        q.y -= 1.4;
        vec2 w = q * 0.55 + vec2(t * 0.020, -t * 0.012);
        float bend = (fb2(w, 3) - 0.45) * bends, y = q.y * 0.85 + bend;
        float cell = fract(y * 0.62 + 0.5) - 0.5;
        float line = exp(-cell * cell * 380.0) + 0.22 * exp(-cell * cell * 40.0);
        float rays = mix(0.875, 0.25 + 1.25 * vn2(vec2(q.x * 7.0 + bend * 2.0 + t * 0.35, floor(y * 0.62 + 0.5) * 9.0 + t * 0.10), 7), rayK);
        float patchy = 0.12 + 0.88 * smoothstep(0.20, 0.50, fb2(q * 0.33 + vec2(-t * 0.016, 4.0), 2));
        float fade = exp(-k * 2.6) * smoothstep(0.0, 0.06, k + 0.02);
        vec3 c = mix(low, mid, smoothstep(0.10, 0.45, k));
        c = mix(c, tip, smoothstep(0.35, 0.90, k));
        acc += c * line * max(rays, 0.0) * patchy * fade;
    }
    acc *= 13.0 / float(N) * smoothstep(0.03, 0.22, p.y);
    return glow4(softTop(acc * bright, 0.30, 0.50));
}

//# node shooting_star | Shooting star | Sky | skiibal
//# about Now and then a bright streak falls across the sky.
//# use sky
//# knob every Seconds_between 1 20 5
//# knob chance Chance 0 1 0.65
//# knob speed Speed 0.1 3 0.75
//# knob tail Tail 0.02 0.6 0.16
//# knob wide Width 0.5 5 1
//# knob bright Brightness 0 4 1
//# color tint Color 0.85 0.95 1
vec4 shooting_star(vec3 p, float every, float chance, float speed, float tail, float wide, float bright, vec3 tint) {
    float k = floor(time / every), f = fract(time / every) * every;
    int i = int(k);
    if (f > 0.7 || hs(ivec3(i, 3, 1)) > chance) return vec4(0.0);
    float a = hs(ivec3(i, 5, 1)) * TAU;
    vec3 fw = vec3(sin(a), 0.0, cos(a)), p0 = normalize(fw + vec3(0.0, 0.45 + 0.5 * hs(ivec3(i, 7, 1)), 0.0));
    vec3 go = normalize(sideOf(fw) * (hs(ivec3(i, 9, 1)) - 0.5) + vec3(0.0, -0.45, 0.0) + fw * 0.1);
    vec3 h = normalize(p0 + go * f * speed), tl = normalize(p0 + go * max(0.0, f * speed - tail)), ab = h - tl;
    float q = clamp(dot(p - tl, ab) / max(dot(ab, ab), 0.000001), 0.0, 1.0);
    float m = smoothstep(0.0035 * wide, 0.0010 * wide, length(p - tl - ab * q)) * q * (1.0 - f / 0.7);
    return glow4(tint * m * bright);
}

//# node fine_stars | Fine stars | Sky | touch-grass
//# about Tiny sharp stars, a few bright and many faint, that twinkle most near the horizon.
//# use sky
//# knob amount Amount 0 8 1
//# knob bright Brightness 0 8 1.6
//# knob size Size 0.5 6 1.2
//# knob faint Faint_ones 0.5 8 3
//# knob twinkle Twinkle 0 2 0.6
//# color warm Warm_stars 1 0.8 0.62
//# color cool Cool_stars 0.75 0.85 1
//# toggle below Below_the_horizon_too 1
vec4 fine_stars(vec3 p, float amount, float bright, float size, float faint, float twinkle, vec3 warm, vec3 cool, float below) {
    if (below < 0.5 && p.y < 0.0) return vec4(0.0);
    vec3 cell = floor(p * 260.0);
    ivec3 i = ivec3(cell);
    float h = hs(i), part = 0.015 * amount;
    if (h <= 1.0 - part) return vec4(0.0);
    vec3 off = vec3(hs(i + ivec3(1001, 0, 0)), hs(i + ivec3(0, 1001, 0)), hs(i + ivec3(0, 0, 1001))) - 0.5;
    vec3 sp = normalize(cell + 0.5 + off * 0.7);
    float a = length(p - sp) / max(px * size, 0.000001), mag = pow((h - 1.0 + part) / part, faint);
    float tw = 1.0 + twinkle * 0.5 * sin(time * (7.0 + 9.0 * hs(i + ivec3(77, 5, 3))) + h * 6000.0) * (1.0 - abs(p.y));
    vec3 c = mix(warm, cool, hs(i + ivec3(9, 88, 7))) * bright * mag * tw * exp(-a * a * 1.4);
    if (below < 0.5) c *= smoothstep(0.0, 0.12, p.y);
    return glow4(c);
}

// zonkers: from eight in the evening to six in the morning
const float HR_T[8] = float[8](0.0, 0.07, 0.13, 0.24, 0.55, 0.80, 0.90, 1.0);
const float HR_N[8] = float[8](0.0, 0.25, 0.60, 1.0, 1.0, 1.0, 0.50, 0.0);
const vec3 HR_HOR[8] = vec3[8](vec3(0.92, 0.62, 0.48), vec3(0.82, 0.42, 0.42), vec3(0.48, 0.27, 0.42), vec3(0.15, 0.18, 0.34), vec3(0.12, 0.17, 0.32), vec3(0.22, 0.19, 0.36), vec3(0.62, 0.38, 0.46), vec3(1.05, 0.70, 0.50));
const vec3 HR_SUN[8] = vec3[8](vec3(1.45, 0.80, 0.32), vec3(1.40, 0.55, 0.24), vec3(0.95, 0.38, 0.30), vec3(0.20, 0.18, 0.34), vec3(0.12, 0.17, 0.32), vec3(0.34, 0.22, 0.36), vec3(1.05, 0.46, 0.34), vec3(1.60, 0.95, 0.45));
const vec3 HR_ZEN[8] = vec3[8](vec3(0.26, 0.36, 0.64), vec3(0.17, 0.22, 0.48), vec3(0.09, 0.12, 0.32), vec3(0.035, 0.05, 0.15), vec3(0.025, 0.04, 0.13), vec3(0.04, 0.05, 0.16), vec3(0.12, 0.17, 0.40), vec3(0.30, 0.46, 0.78));
const vec3 HR_CA[8] = vec3[8](vec3(0.56, 0.40, 0.52), vec3(0.38, 0.25, 0.42), vec3(0.20, 0.15, 0.30), vec3(0.09, 0.10, 0.20), vec3(0.07, 0.09, 0.18), vec3(0.10, 0.10, 0.20), vec3(0.26, 0.20, 0.36), vec3(0.60, 0.44, 0.54));
const vec3 HR_CB[8] = vec3[8](vec3(1.35, 0.82, 0.56), vec3(1.20, 0.54, 0.42), vec3(0.58, 0.30, 0.42), vec3(0.26, 0.30, 0.46), vec3(0.24, 0.30, 0.46), vec3(0.30, 0.28, 0.44), vec3(0.78, 0.42, 0.46), vec3(1.50, 0.98, 0.70));
float nightFb(vec2 p) { return vn2(p, 1) * 0.52 + vn2(p * 2.3 + 7.0, 2) * 0.26 + vn2(p * 5.1 + 3.0, 3) * 0.14 + vn2(p * 11.0, 4) * 0.08; }

//# node passing_night | Passing night | Sky | zonkers
//# about A whole night from sunset to sunrise on one slider, with moon, stars and lit clouds.
//# use sky
//# knob hour Hour 0 1 0.10
//# knob auto_ Runs_by_itself 0 1 0
//# knob cover Clouds 0 1 0.35
//# knob wind Cloud_speed 0 10 1
//# knob starK Stars 0 4 1
//# knob moonK Moon 0 2 1
//# knob danger Red_danger 0 1 0
vec4 passing_night(vec3 p, float hour, float auto_, float cover, float wind, float starK, float moonK, float danger) {
    float t = fract(hour * 0.9999 + time * auto_ * 0.05);
    int i = 0;
    for (int k = 1; k < 7; k++) if (t > HR_T[k]) i = k;
    float k = smoothstep(HR_T[i], HR_T[i + 1], t);
    vec3 horA = mix(HR_HOR[i], HR_HOR[i + 1], k), horB = mix(HR_SUN[i], HR_SUN[i + 1], k), zen = mix(HR_ZEN[i], HR_ZEN[i + 1], k);
    vec3 cA = mix(HR_CA[i], HR_CA[i + 1], k), cB = mix(HR_CB[i], HR_CB[i + 1], k);
    float night = mix(HR_N[i], HR_N[i + 1], k);
    bool morning = t > 0.5;
    float se = clamp(morning ? mix(-0.28, 0.30, (t - 0.85) / 0.15) : mix(0.26, -0.26, t / 0.16), -0.5, 0.5);
    vec3 S = morning ? normalize(vec3(0.92, se, -0.38)) : normalize(vec3(-0.90, se, 0.42));
    float sv = smoothstep(-0.26, 0.02, se), mt = (t - 0.10) / 0.82, ma = mix(0.12, PI - 0.12, clamp(mt, 0.0, 1.0));
    vec3 M = normalize(vec3(cos(ma) * 0.85, sin(ma) * 0.95 + 0.03, 0.46));
    float mv = smoothstep(-0.02, 0.10, mt) * (1.0 - smoothstep(0.92, 1.02, mt)) * moonK;
    float s0 = dot(p, S), s = max(0.0, s0) * sv, m = max(0.0, dot(p, M)), up = smoothstep(0.0, 0.2, p.y);
    vec3 c = mix(mix(horA, horB, pow(s, 2.5)), zen, smoothstep(0.0, 0.60, max(p.y, 0.0)));
    c += horB * pow(s, 24.0) * 0.35 + vec3(0.30, 0.42, 0.60) * pow(m, 18.0) * 0.16 * mv;
    c = mix(c, c * vec3(1.35, 0.62, 0.66), danger * 0.55);
    if (night > 0.2 && p.y > 0.0) {
        vec2 q = cubeUV(p) * 90.0;
        ivec2 ci = ivec2(floor(q));
        float h = hs(ivec3(ci, 7));
        vec2 f = fract(q) - vec2(0.3 + 0.4 * hs(ivec3(ci, 8)), 0.3 + 0.4 * hs(ivec3(ci, 9)));
        float tw = 0.7 + 0.3 * sin(time * (2.0 + 5.0 * h) + h * 90.0);
        c += mix(vec3(0.7, 0.8, 1.0), vec3(1.0, 0.85, 0.65), hs(ivec3(ci, 10))) * step(0.90, h) * smoothstep(0.11, 0.0, length(f)) * tw * (h - 0.88) * 9.0 * (night - 0.2) * up * starK;
        float band = exp(-sq(dot(p, normalize(vec3(0.5, 0.35, 0.8))) * 3.2));
        c += vec3(0.20, 0.22, 0.34) * band * nightFb(p.xz * 4.0 + p.y * 3.0) * 0.35 * night * up * starK;
    }
    c = mix(c, vec3(1.9, 1.3, 0.75), smoothstep(0.9986, 0.9990, s0) * sv);
    if (dot(p, M) > 0.9985 && mv > 0.0) {
        vec2 q = seenFrom(p, M).xy / 0.050;
        float l = length(q);
        vec3 kc = vec3(1.15, 1.12, 0.98) * (0.78 + 0.32 * nightFb(q * 2.2 + 9.0)) * (1.0 - 0.25 * l * l);
        c = mix(c, kc, clamp(smoothstep(1.0, 0.95, l) * mv, 0.0, 1.0));
    }
    if (p.y > 0.015) {
        vec3 key = (t < 0.13 || t > 0.90) ? S : M;
        vec2 q = p.xz / (p.y + 0.10) * 1.5 + vec2(0.010, 0.006) * time * wind;
        float a = nightFb(q), b = nightFb(q + key.xz * 0.22);
        float cov = smoothstep(0.62 - 0.30 * cover, 0.80 - 0.18 * cover, a) * step(0.001, cover), l = clamp(0.5 + (a - b) * 3.2, 0.0, 1.0);
        c = mix(c, mix(cA, cB, l), cov * 0.86 * smoothstep(0.015, 0.16, p.y));
    }
    return vec4(c, 1.0);
}

//# node silk_ribbons | Silk ribbons | Sky | mercury
//# about A deep dark backdrop with slow shining silk lines wrapped around the horizon and drifting dust.
//# use sky
//# color dark Dark 0.004 0.010 0.030
//# color mid Middle 0.020 0.085 0.26
//# color shine Line_color 0.30 0.62 1
//# knob count Lines 1 14 7 1
//# knob speed Speed 0 6 1
//# knob wave Wave 0 3 1
//# knob bright Brightness 0 5 1
//# knob dust Dust 0 4 1
vec4 silk_ribbons(vec3 p, vec3 dark, vec3 mid, vec3 shine, float count, float speed, float wave, float bright, float dust) {
    float t = time * speed, x = atan(p.x, -p.z), v = 0.5 - p.y * 0.75;
    vec3 c = mix(mid * 1.15, dark, smoothstep(0.0, 1.0, length(p - dirOf(12.0, 15.0)) * 0.7));
    c += shine * 0.05 * exp(-sq((v - 0.42) * 2.6) - sq(x * 1.2));
    int n = int(count + 0.5);
    for (int i = 0; i < n; i++) {
        float k = float(i);
        float y = 0.60 + 0.012 * k + ((0.075 + 0.006 * k) * sin(x * 3.0 + t * 0.21 + k * 0.23) + 0.035 * sin(x * 6.0 - t * 0.33 + k * 0.42) + 0.012 * sin(x * 13.0 + t * 0.5 + k * 0.9)) * wave;
        float d = v - y, th = 0.0016 + 0.0012 * (1.0 + sin(x * 4.0 + k * 1.3 + t * 0.4)), crest = 0.45 + 0.55 * sin(x * 3.0 - t * 0.27 + k * 0.8);
        c += shine * exp(-abs(d) / th) * 0.10 * crest * bright;
        c += shine * (d > 0.0 ? exp(-d * 13.0) : exp(d * 90.0)) * 0.020 * (0.6 + 0.4 * crest) * bright;
    }
    for (int i = 0; i < 2; i++) {
        vec2 q = cubeUV(p) * (6.0 + 5.0 * float(i)) + vec2(t * 0.09, t * (0.05 + 0.03 * float(i))), id = floor(q);
        float h = hs2(id, 61 + i);
        vec2 off = (vec2(hs2(id, 65), hs2(id, 69)) - 0.5) * 0.7;
        c += shine * smoothstep(0.045, 0.0, length(fract(q) - 0.5 - off)) * step(0.80, h) * (0.5 + 0.5 * sin(t * (0.6 + h) + h * 60.0)) * 0.35 * dust;
    }
    return vec4(max(c, vec3(0.0)), 1.0);
}

//# node doors_dark | Doors in the dark | Sky | zzcfd
//# about Nothing but black mist, with far away doors standing ajar in it and warm light behind them.
//# use sky
//# knob amount Doors 0 1 0.17
//# knob wide How_far_open 0 5 1
//# knob bright Brightness 0 4 1
//# knob speed Speed 0 10 1
//# color warm Light 1 0.62 0.28
//# color rare Rare_light 0.9 0.08 0.05
//# color mist Mist 0.020 0.028 0.036
vec4 doors_dark(vec3 p, float amount, float wide, float bright, float speed, vec3 warm, vec3 rare, vec3 mist) {
    float t = time * speed;
    float n = vn3(p * 3.0 + vec3(0.0, t * 0.02, 0.0)) * 0.6 + vn3(p * 7.0 - vec3(t * 0.03)) * 0.4;
    vec3 c = mix(mist * 0.2, mist, smoothstep(0.35, 0.8, n));
    for (int L = 0; L < 2; L++) {
        float s = L == 0 ? 9.0 : 17.0;
        vec2 a = vec2(atan(p.x, -p.z) / TAU * s * 2.0, p.y * s * 0.62), id = floor(a);
        float h = hs2(id, 31 * L + 2);
        if (h <= 1.0 - amount) continue;
        vec2 q = fract(a) - 0.5 - (vec2(hs2(id, 5), hs2(id, 8)) - 0.5) * 0.4;
        float w = (0.035 + 0.02 * sin(t * 0.2 + h * 40.0)) * wide;
        vec2 r = abs(q) / vec2(max(w, 0.004), 0.16);
        vec3 tint = h > 0.97 ? rare : warm;
        if (max(r.x, r.y) < 1.0) c += tint * (L == 0 ? 0.55 : 0.25) * (1.0 - 0.5 * abs(p.y)) * bright;
        c += tint * exp(-dot(q, q) * 90.0) * 0.03 * bright;
    }
    return vec4(c, 1.0);
}

// ==================================================================================== crabfox

//# node low_sunset | Low sunset | Sky | crabfox
//# about A warm sunset with long thin clouds and a soft glow low in the sky.
//# use sky
//# color hor Horizon 0.98 0.70 0.55
//# color zen Overhead 0.25 0.30 0.62
//# color cloudA Cloud_color 0.55 0.22 0.42
//# color cloudB Clouds_by_the_sun 1 0.55 0.45
//# knob glow Glow 0 3 1
//# knob cover Clouds 0 1 0.5
//# knob speed Cloud_speed 0 20 1
vec4 low_sunset(vec3 p, vec3 hor, vec3 zen, vec3 cloudA, vec3 cloudB, float glow, float cover, float speed) {
    float h = p.y, a = max(dot(p, sunDir), 0.0);
    vec3 c = mix(hor, zen, smoothstep(0.0, 0.5, h));
    c += (vec3(1.0, 0.42, 0.30) * exp(-abs(h) * 16.0) * 0.30 + vec3(1.0, 0.50, 0.25) * pow(a, 30.0) * 0.40) * glow;
    if (h > 0.0) {
        float ih = 1.0 / (h + 0.06), th = 0.75 - 0.40 * cover;
        vec2 q = vec2(p.x * ih * 0.9 + time * 0.004 * speed, ih * 0.5);
        float n = vn2(q * vec2(1.0, 7.0), 7) * 0.65 + vn2(q * vec2(2.7, 15.0), 8) * 0.35;
        float m = smoothstep(th, th + 0.23, n) * smoothstep(0.0, 0.08, h) * (1.0 - smoothstep(0.35, 0.7, h));
        c = mix(c, mix(cloudA, cloudB, pow(a, 6.0)), m * 0.75);
    }
    return vec4(c, 1.0);
}

const vec3 GAL_D[4] = vec3[4](vec3(-0.55, 0.30, -0.78), vec3(0.62, 0.18, -0.76), vec3(0.20, -0.42, -0.88), vec3(-0.35, -0.25, -0.90));
const vec3 GAL_C[4] = vec3[4](vec3(0.75, 0.55, 1.0), vec3(1.0, 0.65, 0.45), vec3(0.45, 0.80, 1.0), vec3(1.0, 0.55, 0.85));
const float GAL_S[4] = float[4](0.15, 0.10, 0.12, 0.07);

//# node galaxy_night | Stars and galaxies | Sky | crabfox
//# about Black space with two layers of twinkling stars, veils of color and four little spiral galaxies.
//# use sky
//# color dark Space 0.004 0 0.018
//# color rim Horizon_glow 0.10 0.20 0.75
//# color veilA Veil 0.35 0.08 0.45
//# color veilB Second_veil 0.05 0.30 0.45
//# knob starK Stars 0 3 1
//# knob veil Veils 0 3 1
//# knob galaxies Galaxies 0 3 1
//# knob size Galaxy_size 0.3 3 1
//# knob speed Turning -10 10 1
vec4 galaxy_night(vec3 p, vec3 dark, vec3 rim, vec3 veilA, vec3 veilB, float starK, float veil, float galaxies, float size, float speed) {
    vec3 c = dark;
    for (int L = 0; L < 2; L++) {
        vec3 q = p * (L == 0 ? 55.0 : 120.0);
        ivec3 ip = ivec3(floor(q));
        vec3 f = q - vec3(ip);
        float h = hs(ivec3(ip.x, ip.y, ip.z + L * 977));
        if (h > (L == 0 ? 0.93 : 0.95)) {
            vec3 sp = vec3(hs(ip + ivec3(7, 0, 0)), hs(ip + ivec3(0, 7, 0)), hs(ip + ivec3(0, 0, 7))) * 0.6 + 0.2;
            float tw = 0.55 + 0.45 * sin(time * (2.0 + h * 3.0) + h * 400.0);
            c += mix(vec3(0.7, 0.8, 1.0), vec3(1.0, 0.7, 0.95), fract(h * 37.0)) * smoothstep(0.28, 0.0, length(f - sp)) * tw * (L == 0 ? 1.3 : 0.7) * starK;
        }
    }
    c += rim * exp(-abs(p.y + 0.02) * 18.0) * 0.55;
    float nb = vn2(vec2(p.x * 2.6 + p.z * 1.3, p.y * 3.1) + 3.0, 21) * 0.6 + vn2(vec2(p.x * 6.0 - p.z, p.y * 7.0) + 9.0, 22) * 0.4;
    c += mix(veilA, veilB, vn2(vec2(p.x * 1.5, p.y * 1.5) + 17.0, 23)) * smoothstep(0.5, 0.95, nb) * 0.35 * veil;
    for (int i = 0; i < 4; i++) {
        float fi = float(i);
        vec3 cn = normalize(GAL_D[i]);
        if (dot(p, cn) < 0.3) continue;
        vec3 rx = normalize(cross(vec3(0.3, 1.0, 0.2), cn)), ry = cross(cn, rx);
        vec2 q = vec2(dot(p, rx), dot(p, ry)) / (GAL_S[i] * size);
        float ca = cos(0.6 + fi), sa = sin(0.6 + fi);
        q = vec2(q.x * ca - q.y * sa, (q.x * sa + q.y * ca) / (0.45 + 0.12 * fi));
        float r = length(q);
        if (r > 1.4) continue;
        float a = atan(q.y, q.x) - time * 0.03 * speed;
        float arms = pow(0.5 + 0.5 * cos(2.0 * a + log(r + 0.03) * 5.5), 2.5);
        float disc = exp(-r * 3.2) * (0.25 + 0.75 * arms) * (0.7 + 0.5 * vn2(q * 9.0 + fi * 5.0, 24 + i)) * smoothstep(1.4, 1.1, r);
        c += (GAL_C[i] * disc * 0.9 + vec3(1.0, 0.95, 0.85) * exp(-r * r * 40.0) * 1.3) * galaxies;
    }
    return vec4(c, 1.0);
}

//# node cloud_island | Among the clouds | Sky | crabfox
//# about Bright white cloud all around you, with soft heaps rolling past.
//# use sky
//# color low Low 0.93 0.94 0.99
//# color high High 0.62 0.74 0.96
//# color shade Cloud_shade 0.82 0.83 0.93
//# color lit Cloud 1 1 1
//# knob cover Cloud_amount 0 1 0.5
//# knob speed Speed 0 20 1
//# knob storm Storm 0 1 0
vec4 cloud_island(vec3 p, vec3 low, vec3 high, vec3 shade, vec3 lit, float cover, float speed, float storm) {
    vec3 c = mix(low, high, smoothstep(-0.1, 0.8, p.y));
    float th = 0.62 - 0.40 * cover;
    for (int L = 0; L < 2; L++) {
        vec2 q = vec2(p.x / (abs(p.y + 0.25) + 0.35), p.y * 1.5) * (L == 0 ? 1.6 : 3.4) + vec2(time * speed * (L == 0 ? 0.015 : 0.03), float(L) * 7.0);
        float n = vn2(q, 31 + L) * 0.6 + vn2(q * 2.3, 33 + L) * 0.3 + vn2(q * 5.1, 35 + L) * 0.1;
        c = mix(c, mix(shade, lit, smoothstep(0.5, 0.85, n)), smoothstep(th, th + 0.28, n) * (L == 0 ? 0.85 : 0.6));
    }
    c = mix(c, c * mix(vec3(0.42, 0.45, 0.50), vec3(0.62, 0.65, 0.70), smoothstep(-0.1, 0.5, p.y)), storm);
    return vec4(c, 1.0);
}

//# node under_sea | Under the sea | Sky | crabfox
//# about The water around you as seen by a diver, dark below, bright above, with rays fanning down.
//# use sky
//# color level Level_with_you 0.05 0.30 0.46
//# color deep Below 0.005 0.03 0.08
//# color surface Surface 0.28 0.72 0.84
//# color rayCol Rays 0.40 0.80 0.85
//# knob rayK Ray_strength 0 4 1
//# knob speed Speed 0 6 1
//# knob dark Darkness 0 1 0
vec4 under_sea(vec3 p, vec3 level, vec3 deep, vec3 surface, vec3 rayCol, float rayK, float speed, float dark) {
    float h = p.y, t = time * speed;
    vec3 c = mix(level, deep, smoothstep(0.0, -0.55, h));
    c = mix(c, mix(surface, vec3(0.20, 0.32, 0.78), dark), smoothstep(0.04, 0.75, h));
    float a = p.x / (1.25 - h);
    float r = vn2(vec2(a * 7.0 + t * 0.12, t * 0.15), 3) * 0.6 + vn2(vec2(a * 19.0 - t * 0.22, 3.0 + t * 0.1), 4) * 0.4;
    r = smoothstep(0.45, 0.9, r) * smoothstep(-0.35, 0.45, h);
    c += mix(rayCol, vec3(0.35, 0.45, 0.95), dark) * r * 0.32 * (1.0 - 0.6 * dark) * rayK;
    return vec4(c * (1.0 - 0.58 * dark), 1.0);
}

// ==================================================================================== hangtown: nine moods of one sky

const vec3 HT_HOR[9] = vec3[9](vec3(0.74, 0.75, 0.74), vec3(0.66, 0.63, 0.62), vec3(0.62, 0.67, 0.58), vec3(0.56, 0.50, 0.46), vec3(0.24, 0.22, 0.36), vec3(0.56, 0.38, 0.38), vec3(0.60, 0.55, 0.74), vec3(0.27, 0.31, 0.35), vec3(0.20, 0.16, 0.26));
const vec3 HT_SUN[9] = vec3[9](vec3(1.0, 0.82, 0.56), vec3(1.0, 0.70, 0.44), vec3(1.0, 0.84, 0.52), vec3(0.98, 0.60, 0.34), vec3(0.92, 0.44, 0.36), vec3(1.0, 0.50, 0.28), vec3(1.0, 0.74, 0.74), vec3(1.0, 0.62, 0.36), vec3(0.70, 0.36, 0.62));
const vec3 HT_ZEN[9] = vec3[9](vec3(0.24, 0.44, 0.53), vec3(0.20, 0.36, 0.43), vec3(0.17, 0.33, 0.31), vec3(0.22, 0.26, 0.29), vec3(0.06, 0.09, 0.19), vec3(0.20, 0.15, 0.25), vec3(0.19, 0.20, 0.43), vec3(0.04, 0.07, 0.11), vec3(0.03, 0.02, 0.07));
const vec3 HT_LOW[9] = vec3[9](vec3(0.72, 0.63, 0.62), vec3(0.62, 0.47, 0.50), vec3(0.53, 0.56, 0.49), vec3(0.48, 0.39, 0.38), vec3(0.21, 0.18, 0.33), vec3(0.44, 0.26, 0.31), vec3(0.53, 0.44, 0.66), vec3(0.19, 0.19, 0.24), vec3(0.14, 0.10, 0.18));
const vec3 HT_DISC[9] = vec3[9](vec3(1.0, 0.97, 0.84), vec3(1.0, 0.93, 0.74), vec3(1.0, 0.97, 0.76), vec3(1.0, 0.80, 0.52), vec3(1.0, 0.70, 0.46), vec3(1.0, 0.80, 0.52), vec3(1.0, 0.95, 0.96), vec3(0.03, 0.03, 0.05), vec3(0.95, 0.70, 1.0));
const vec3 HT_CA[9] = vec3[9](vec3(0.52, 0.49, 0.58), vec3(0.43, 0.36, 0.47), vec3(0.37, 0.42, 0.42), vec3(0.33, 0.28, 0.31), vec3(0.13, 0.12, 0.25), vec3(0.29, 0.17, 0.26), vec3(0.36, 0.31, 0.53), vec3(0.10, 0.10, 0.15), vec3(0.09, 0.07, 0.14));
const vec3 HT_CB[9] = vec3[9](vec3(1.0, 0.90, 0.77), vec3(1.0, 0.80, 0.63), vec3(0.95, 0.90, 0.70), vec3(0.86, 0.64, 0.50), vec3(0.52, 0.38, 0.50), vec3(0.92, 0.52, 0.42), vec3(1.0, 0.82, 0.86), vec3(0.62, 0.45, 0.38), vec3(0.42, 0.30, 0.50));
const float HT_N[9] = float[9](0.0, 0.0, 0.0, 0.2, 0.9, 0.3, 0.4, 0.8, 0.9);

//# node cloud_sea | Sea of clouds | Sky | hangtown
//# about A hazy sky with a big sun above and an endless floor of lit clouds below, in nine moods.
//# use sky
//# choice mood Mood Afternoon|Golden_hour|Pollen|Smoke|After_sundown|Red|Before_dawn|Eclipse|The_hollow 1
//# knob high Height_above_clouds 20 800 179
//# knob wind Wind 0 10 1
//# knob sunSize Sun_size 0.1 3 1
//# knob starK Stars 0 3 1
//# knob danger Red_danger 0 1 0
//# color tint Tint 1 1 1
vec4 cloud_sea(vec3 p, float mood, float high, float wind, float sunSize, float starK, float danger, vec3 tint) {
    int k = clamp(int(mood + 0.5), 0, 8);
    vec3 S = sunDir;
    float s0 = dot(p, S), s = max(0.0, s0), night = HT_N[k];
    vec3 hor = mix(HT_HOR[k], HT_SUN[k], pow(s, 2.5));
    vec3 c = p.y > 0.0 ? mix(hor, HT_ZEN[k], smoothstep(0.0, 0.55, p.y)) : mix(hor, HT_LOW[k], smoothstep(0.0, 0.35, -p.y));
    c += HT_SUN[k] * vec3(1.0, 0.75, 0.55) * pow(s, 24.0) * 0.24;
    c = mix(c, c * vec3(1.0, 0.74, 0.74), danger * 0.45);
    c += HT_SUN[k] * vec3(1.0, 0.8, 0.65) * 0.18 * smoothstep(0.96, 1.0, s0);
    float sz = sunSize * sunSize;
    if (k == 7) c += HT_SUN[k] * 0.9 * exp(-max(length(cross(p, S)) / (0.0838 * sunSize) - 1.0, 0.0) * 1.9) * step(0.0, s0);
    float disc = smoothstep(1.0 - 0.0038 * sz, 1.0 - 0.0032 * sz, s0);
    c = mix(c, HT_DISC[k], disc);
    if (night > 0.3 && p.y > 0.02) c += vec3(0.8, 0.85, 1.0) * step(0.9972, hs(ivec3(floor(p * 210.0)) + 700)) * (night - 0.3) * smoothstep(0.02, 0.2, p.y) * starK * (1.0 - disc);
    if (p.y < -0.004) {
        float t = max(-high / p.y, 1.0);
        vec2 q = p.xz * t + vec2(3.0, 1.7) * time * wind, q2 = q - S.xz * 16.0;
        float a = vn2(q / 95.0, 1) * 0.52 + vn2(q / 41.0, 2) * 0.26 + vn2(q / 17.0, 3) * 0.14 + vn2(q / 7.0, 4) * 0.08 * smoothstep(500.0, 100.0, t);
        float b = vn2(q2 / 95.0, 1) * 0.52 + vn2(q2 / 41.0, 2) * 0.26 + vn2(q2 / 17.0, 3) * 0.14;
        float l = clamp(0.5 + (b - a + 0.04) * -3.4, 0.0, 1.0);
        vec3 kc = mix(HT_CA[k], HT_CB[k], clamp(smoothstep(0.30, 0.66, a) * 0.62 + l * 0.42, 0.0, 1.0));
        kc = mix(kc, kc * vec3(1.0, 0.70, 0.70), danger * 0.45);
        c = mix(c, kc, exp(-t / 520.0 * min(1.0, 179.0 / high)));
    }
    return vec4(c * tint, 1.0);
}

// ==================================================================================== ggscapes: clouds and rainbow

float heapAt(vec2 p, float amount, bool big) { // how high the clouds reach here, 0 to 1 of their thickness
    p /= big ? 2.1 : 1.0;
    float a = vn2(p / 150.0, 1) * 0.58 + vn2(p / 62.0, 2) * 0.28 + vn2(p / 26.0, 3) * 0.14, th = mix(0.74, 0.20, amount);
    float k = clamp((a - th) / (big ? 0.34 : 0.30), 0.0, 1.0);
    return big ? k * k * (3.0 - 2.0 * k) : sqrt(k) * 0.95;
}

//# node puffy_clouds | Puffy clouds | Sky | ggscapes
//# about Real heaps of cloud with depth, lit by the sun, to lay over any sky.
//# use sky
//# color lit Lit_side 1 0.90 0.77
//# color shade Shaded_side 0.52 0.49 0.58
//# color rimCol Edge_glow 1 0.97 0.84
//# toggle towers Towers 0
//# knob amount Amount 0 1 0.5
//# knob level Height 40 600 179
//# knob thick Thickness 20 500 110
//# knob wind Wind 0 20 1
//# knob count Steps 12 48 40 1
vec4 puffy_clouds(vec3 p, vec3 lit, vec3 shade, vec3 rimCol, float towers, float amount, float level, float thick, float wind, float count) {
    if (p.y < 0.002) return vec4(0.0);
    vec3 S = sunDir;
    bool tall = towers > 0.5;
    float big = tall ? 1.0 : 0.0, H = thick, a = level / p.y, b = (level + thick) / p.y;
    b = min(min(b, a + H * 5.0 + 320.0), 4200.0);
    if (b <= a) return vec4(0.0);
    int N = int(count + 0.5);
    float ds = min((b - a) / float(N), (6.0 + H * 0.045) * (1.0 + a / 700.0) * 40.0 / float(N));
    float t = a + ds * hs(ivec3(floor(p * 3000.0))), T = 1.0, s = max(dot(p, S), 0.0);
    vec2 o = vec2(3.0, 1.7) * time * wind;
    vec3 lc = mix(lit, vec3(max3(lit)), 0.45) * 1.05, dark = mix(shade, lc, 0.10), sum = vec3(0.0), rim = rimCol * (pow(s, 10.0) * 0.30 + pow(s, 80.0) * 0.5);
    for (int i = 0; i < N; i++) {
        if (T < 0.02) break;
        vec3 w = p * t;
        t += ds;
        float h = (w.y - level) / H, top = heapAt(w.xz + o, amount, tall);
        if (top <= h || h <= 0.0) continue;
        vec3 q = vec3(w.x + o.x, w.y, w.z + o.y);
        float n = vn3(q / (27.0 + 21.0 * big)) * 0.55 + vn3(q / (11.0 + 5.0 * big) + 7.0) * 0.30 + vn3(q / 4.6 + 3.0) * 0.15 * smoothstep(900.0, 300.0, t);
        float den = clamp(((top - h) * 2.4 - (1.0 - n) * 1.75 + 0.42) * (2.2 + big), 0.0, 1.0) * smoothstep(0.0, 0.05, h - 0.05 * n);
        if (den <= 0.0) continue;
        float above = heapAt(w.xz + o + S.xz * 40.0, amount, tall) - h - max(S.y, 0.0) * 40.0 / H, sun = exp(-2.4 * max(above, 0.0));
        vec3 k = mix(dark, lc, clamp(sun * 0.60 + h * 0.45 + (n - 0.5) * 0.55, 0.0, 1.0)) + rim * (1.0 - den) * sun;
        float al = (1.0 - exp(-den * ds * 0.075)) * exp(-t / 1700.0);
        sum += k * al * T;
        T *= 1.0 - al;
    }
    return vec4(sum, 1.0 - T);
}

//# node thin_clouds | High thin clouds | Sky | ggscapes
//# about Feathery wisps, fine ripples or a gray blanket high above, to lay over any sky.
//# use sky
//# choice kind Kind Wisps|Ripples|Gray_blanket 0
//# color lit Light 1 0.90 0.77
//# color shade Shade 0.52 0.49 0.58
//# color sunCol Glow_by_the_sun 1 0.97 0.84
//# knob amount Amount 0 1 0.6
//# knob level Height 60 1000 300
//# knob wind Wind 0 40 1
vec4 thin_clouds(vec3 p, float kind, vec3 lit, vec3 shade, vec3 sunCol, float amount, float level, float wind) {
    if (p.y < 0.004) return vec4(0.0);
    float t = level / p.y, s = max(dot(p, sunDir), 0.0);
    vec2 w = vec2(3.0, 1.7) * time * wind + p.xz * t;
    if (kind > 1.5) {
        float a = vn2(w / 210.0, 1) * 0.5 + vn2(w / 90.0, 2) * 0.3 + vn2(w / 34.0, 3) * 0.14 + vn2(w / 12.0, 4) * 0.06 * smoothstep(900.0, 200.0, t);
        vec3 k = mix(shade, lit, clamp(smoothstep(0.24, 0.74, a) * 0.62 + 0.10, 0.0, 1.0)) + sunCol * pow(s, 14.0) * 0.16;
        return lay(k, smoothstep(1.0 - amount * 1.25, 1.24 - amount * 1.25, a) * exp(-t / 3200.0));
    }
    vec3 l = lit + sunCol * (pow(s, 8.0) * 0.16 + pow(s, 60.0) * 0.25);
    if (kind > 0.5) {
        float n = vn2(w / 60.0, 3), fine = 1.0 - smoothstep(900.0, 3000.0, t);
        float a = (0.5 + 0.5 * sin(w.x / 9.0 + w.y / 31.0 + 8.0 * n)) * 0.45 + vn2(w / vec2(12.0, 15.0), 4) * 0.55;
        float here = smoothstep(0.86 - amount * 0.62, 1.12 - amount * 0.62, vn2(w / 260.0, 1) * 0.6 + vn2(w / 95.0, 2) * 0.4 + 0.12);
        float k = mix(0.45, smoothstep(0.36, 0.68, a), fine);
        return lay(mix(shade, l, 0.45 + 0.55 * k), k * here * 0.92 * exp(-t / 3000.0));
    }
    vec2 q = vec2(dot(w, vec2(0.86, 0.51)), dot(w, vec2(-0.51, 0.86)));
    q.y += 90.0 * vn2(q / 240.0, 5);
    float a = vn2(q / vec2(360.0, 52.0), 1) * 0.50 + vn2(q / vec2(150.0, 19.0), 2) * 0.30 + vn2(q / vec2(70.0, 7.0), 3) * 0.20 * smoothstep(2500.0, 600.0, t);
    float e = vn2(w / 350.0, 6);
    return lay(mix(shade, l, 0.85), smoothstep(0.66 - amount * 0.42, 1.0 - amount * 0.42, a * 0.72 + e * 0.36) * 0.80 * exp(-t / 3600.0));
}

//# node rainbow | Rainbow | Sky | ggscapes
//# about A rainbow with its fainter second bow, to lay over any sky.
//# use sky
//# knob strength Strength 0 3 1
//# knob second Second_bow 0 3 1
//# knob size Size 0.2 1.6 1
//# knob wide Width 0.3 4 1
//# toggle follow Opposite_the_sun 0
//# knob where Direction -180 180 0
//# knob high Center_height -60 40 -15
vec4 rainbow(vec3 p, float strength, float second, float size, float wide, float follow, float where, float high) {
    vec3 A = follow > 0.5 ? -sunDir : dirOf(where, high), c = vec3(0.0);
    float a = degrees(angleTo(p, A)) / size;
    for (int two = 0; two < 2; two++) {
        float x = two == 0 ? (a - 41.3) / (3.4 * wide) + 0.5 : (51.9 - a) / (5.0 * wide) + 0.5;
        vec3 k = vec3(exp(-sq((x - 0.80) / 0.17)) + 0.35 * exp(-sq((x - 0.12) / 0.10)), exp(-sq((x - 0.55) / 0.17)), exp(-sq((x - 0.26) / 0.15)));
        c += k * (two == 0 ? 0.25 : 0.07 * second);
    }
    c = (c + 0.035 * smoothstep(40.5, 34.0, a)) * strength * smoothstep(-0.30, 0.04, p.y);
    return glow4(c);
}

// ==================================================================================== ggscapes: suns, planets and moons

float fbFine(vec3 p, float fw) { // fw: how much of it one pixel covers. What is finer than that is left out
    float s = 0.0, a = 0.5, f = 1.0;
    for (int i = 0; i < 5; i++) {
        float k = 1.0 - smoothstep(0.3, 0.8, fw * f);
        s += a * (k > 0.0 ? mix(0.5, vn3(p * f + float(i) * 17.3), k) : 0.5);
        a *= 0.5;
        f *= 2.07;
    }
    return s / 0.96875;
}
void craters(vec3 p, float f, float fw, int sd, inout vec3 n, inout vec3 q) {
    float keep = 1.0 - smoothstep(0.08, 0.30, fw * f);
    if (keep <= 0.0) return;
    p *= f;
    ivec3 b = ivec3(floor(p - 0.5));
    for (int i = 0; i < 8; i++) {
        ivec3 c = b + ivec3(i & 1, (i >> 1) & 1, i >> 2), h = c + ivec3(sd * 31, sd * 17, sd * 7);
        if (hs(h + 401) > 0.7) continue;
        float r = 0.10 + 0.25 * hs(h);
        vec3 w = p - vec3(c) - vec3(hs(h + 101), hs(h + 211), hs(h + 307));
        float l = length(w), d = l / r;
        if (d > 1.4) continue;
        w /= max(l, 0.0001);
        float bowl = 1.0 - smoothstep(0.85, 1.05, d), thrown = smoothstep(0.85, 1.05, d) * (1.4 - d) / 0.4;
        n += w * keep * (0.40 * thrown - 0.62 * bowl * smoothstep(0.05, 0.85, d));
        q *= 1.0 + keep * (0.09 * thrown - 0.16 * bowl);
    }
}
vec3 groundOf(int k, vec3 a, vec3 b, vec3 s, float fw, int sd, out vec3 ember, inout vec3 n, out float wet) {
    vec3 o = s + vec3(float(sd % 97), float(sd % 89), float(sd % 83)) * 1.37, q = a;
    ember = vec3(0.0);
    wet = 0.0;
    if (k == 2) {
        q = mix(b, a, smoothstep(0.40, 0.58, fbFine(o * 1.7, fw * 1.7))) * (0.86 + 0.28 * fbFine(o * 9.0, fw * 9.0));
        craters(o, 1.7, fw, sd, n, q);
        craters(o, 4.3, fw, sd + 3, n, q);
        craters(o, 10.0, fw, sd + 5, n, q);
    } else if (k == 3) {
        float e = hs(ivec3(sd, 5, 1)), wob = fbFine(vec3(o.x * 2.0, o.y * 7.0, o.z * 2.0), fw * 4.0) - 0.5, y = s.y * (5.0 + 4.0 * e) + float(sd) + wob * 1.1;
        float t = vn3(vec3(y, 3.0, 1.0)) * 0.65 + vn3(vec3(y * 2.7, 9.0, 4.0)) * 0.35, fine = fbFine(vec3(o.x * 5.0, o.y * 30.0 + wob * 5.0, o.z * 5.0), fw * 18.0);
        q = mix(b, a, smoothstep(0.30, 0.70, t)) * (0.86 + 0.28 * fine);
        float lo = TAU * hs(ivec3(sd, 7, 2)), la = -0.42 + 0.30 * hs(ivec3(sd, 7, 3));
        vec3 at = vec3(cos(lo) * sqrt(1.0 - la * la), la, sin(lo) * sqrt(1.0 - la * la)), w = s - at;
        float r = length(vec3(w.x, w.y * 1.9, w.z)) / 0.30, sw = vn3(vec3(r * 7.0 - wob * 4.0, 1.0, 1.0));
        q = mix(q, mix(b * vec3(1.15, 0.80, 0.70), a, sw * 0.55), (1.0 - smoothstep(0.75, 1.0, r)) * 0.85);
        q *= 1.0 - 0.18 * smoothstep(0.75, 1.0, abs(s.y));
    } else if (k == 4) {
        float h = fbFine(o * 1.9, fw * 1.9), g = fbFine(o * 6.0 + 3.0, fw * 6.0), e = max(fw * 2.0, 0.012), land = smoothstep(0.52 - e, 0.52 + e, h);
        vec3 dry = mix(b, vec3(0.70, 0.60, 0.40), smoothstep(0.35, 0.05, abs(s.y) + 0.25 * (g - 0.4)) * 0.8);
        q = mix(a * (0.75 + 1.1 * smoothstep(0.42, 0.52, h)), dry * (0.70 + 0.6 * g), land);
        float ice = smoothstep(0.80, 0.86, abs(s.y) + 0.16 * (g - 0.5));
        q = mix(q, vec3(0.93, 0.95, 0.97), ice);
        float cloud = smoothstep(0.52, 0.70, fbFine(vec3(o.x, o.y * 1.7, o.z) * 2.3 + (g - 0.5) * 1.1 + 11.0, fw * 2.6));
        q = mix(q, vec3(0.97), cloud * 0.92);
        wet = (1.0 - land) * (1.0 - ice) * (1.0 - cloud);
    } else {
        float g = fbFine(o * 4.0, fw * 4.0), r1 = abs(fbFine(o * 2.4 + (g - 0.5) * 0.9, fw * 2.4) - 0.5), r2 = abs(fbFine(o * 5.5 + 9.0, fw * 5.5) - 0.5);
        float hot = max(1.0 - smoothstep(0.0, 0.035 + fw, r1), 0.6 * (1.0 - smoothstep(0.0, 0.03 + fw, r2)));
        hot = max(hot, smoothstep(0.60, 0.68, fbFine(o * 1.4 + 21.0, fw * 1.4)));
        q = b * (0.6 + 0.8 * g);
        ember = mix(a * 0.8, a + vec3(0.25, 0.30, 0.12), hot) * hot;
    }
    return q;
}
// One planet as a layer. k: 2 moon, 3 gas giant, 4 living world, 5 lava world. shape: tilt, leaning to you, turned (degrees), rings (0 none)
vec4 planetOf(vec3 d, int k, vec3 P, float r, vec3 a, vec3 b, int sd, vec4 shape, float airK, float night) {
    float R = sin(r), cs = dot(d, P), ang = angleTo(d, P), tl = radians(shape.x), lean = radians(shape.y), rings = shape.w;
    if (ang > max(r * 1.6, atan(R * max(rings, 1.0) * 1.5)) + 0.01) return vec4(0.0);
    vec3 side = sideOf(P), upw = cross(side, P);
    vec3 A = normalize((upw * cos(tl) + side * sin(tl)) * cos(lean) - P * sin(lean));
    vec3 S = normalize(sunDir - P * 0.95 * smoothstep(0.08, 0.38, length(sunDir - P)));
    float e = 1.0 - smoothstep(r - px * 0.7, r + px * 0.7, ang), fw = px / max(R, 0.0001);
    float near_ = cs - sqrt(max(cs * cs - 1.0 + R * R, 0.0));
    vec3 g = normalize(d * near_ - P), X = sideOf(A), Z = cross(X, A);
    float mu = max(dot(g, -d), 0.0), ct = cos(radians(shape.z)), st = sin(radians(shape.z));
    mat3 B = mat3(X * ct + Z * st, A, Z * ct - X * st);
    vec3 s = g * B;
    vec4 c = vec4(0.0);
    vec3 hz = k == 4 ? vec3(0.45, 0.68, 1.0) : mix(a, vec3(0.8), 0.3);
    if (e < 1.0 && airK > 0.0) {
        vec3 outw = normalize(d - P * cs + 0.000001);
        vec3 gl = hz * airK * 0.55 * exp(-max(ang - r, 0.0) / (r * 0.045 + 0.00001)) * smoothstep(-0.35, 0.5, dot(outw - P * 0.35, S)) * (1.0 - e);
        c = glow4(gl);
    }
    if (e > 0.0) {
        vec3 ember, m = s;
        float wet;
        vec3 q = groundOf(k, a, b, s, fw / max(mu, 0.25), sd, ember, m, wet);
        vec3 N = normalize(B * m);
        float day = dot(g, S), l = smoothstep(-0.05, 0.12, day) * pow(max(dot(N, S), 0.0), 0.75);
        if (rings > 1.25) { // the shadow of its rings
            float sa = dot(S, A), to = -dot(g, A) / (abs(sa) > 0.001 ? sa : 0.001), u = (length(g + S * to) - 1.25) / (rings - 1.25);
            if (to > 0.0) l *= 1.0 - 0.6 * smoothstep(0.0, 0.06, u) * (1.0 - smoothstep(0.94, 1.0, u));
        }
        q *= l + 0.02;
        q += vec3(wet * pow(max(dot(reflect(S, g), d), 0.0), 40.0) * 0.5 * l);
        q = mix(q, hz * l, clamp(airK * 0.75 * pow(1.0 - mu, 2.5), 0.0, 1.0)) + ember;
        float seen = clamp(smoothstep(0.0, 0.45, smoothstep(-0.05, 0.40, day) + 0.02) + max(ember.r, ember.g), 0.0, 1.0);
        c = c * (1.0 - e) + lay(q, 1.0) * e * mix(seen, 1.0, night);
    }
    float dn = dot(d, A);
    if (rings > 1.25 && abs(dn) > 0.0001) {
        float t = dot(P, A) / dn;
        vec3 q = d * t - P;
        float u = (length(q) / R - 1.25) / (rings - 1.25), w = min(fw / abs(dn) / (rings - 1.25), 0.5);
        if (t > 0.0 && u > -w && u < 1.0 + w) {
            float kk = 1.0 - smoothstep(0.010, 0.05, w), f = mix(0.55, vn3(vec3(u * 34.0, float(sd), 2.0)) * 0.6 + vn3(vec3(u * 11.0, float(sd), 5.0)) * 0.5, kk);
            float al = smoothstep(-w, w, u) * (1.0 - smoothstep(1.0 - w, 1.0 + w, u)) * clamp(0.25 + f * 0.9, 0.0, 1.0);
            al *= 1.0 - 0.85 * kk * smoothstep(0.018, 0.010, abs(u - 0.64));
            al *= 1.0 - e * step(near_, t);
            float along = dot(q, S), miss = length(q - S * along), dark = along < 0.0 ? smoothstep(R * 0.96, R * 1.04, miss) : 1.0;
            vec3 col = mix(b, a, 0.35 + 0.65 * f) * ((0.45 + 0.55 * sqrt(abs(dot(S, A)))) * mix(0.22, 1.0, dark) + 0.02);
            c = put(c, col, al * mix(0.6, 1.0, dark));
        }
    }
    return c;
}

//# node big_sun | Boiling sun | Sky | ggscapes
//# about A sun with a boiling surface and a wide glow, to lay over any sky.
//# use sky
//# color hot Middle 1 0.914 0.753
//# color edge Edge 1 0.565 0.251
//# knob size Size 0.5 90 12
//# knob glow Glow 0 2 0.5
//# knob speed Boiling 0 10 1
//# toggle follow At_the_sun 1
//# knob where Direction -180 180 0
//# knob high Height -80 80 20
vec4 big_sun(vec3 p, vec3 hot, vec3 edge, float size, float glow, float speed, float follow, float where, float high) {
    vec3 P = follow > 0.5 ? sunDir : dirOf(where, high);
    float r = radians(size) * 0.5, R = sin(r), ang = angleTo(p, P), cs = dot(p, P), h = ang / r, fw = px / R;
    if (h > 6.0) return vec4(0.0);
    vec4 c = glow4(hot * glow * 0.75 * exp(-max(h - 1.0, 0.0) * 1.5) * (1.0 - smoothstep(3.5, 6.0, h)));
    float e = 1.0 - smoothstep(r - px * 0.7, r + px * 0.7, ang);
    if (e <= 0.0) return c;
    vec3 g = normalize(p * (cs - sqrt(max(cs * cs - 1.0 + R * R, 0.0))) - P), s = g;
    s.xz = rot2(time * 0.0175 * speed) * s.xz;
    float mu = max(dot(g, -p), 0.0), lift = time * 0.03 * speed;
    float t = fbFine(s * 5.0 + vec3(3.0, 3.0 + lift, 3.0), fw * 5.0) * 0.6 + fbFine(s * 14.0 - vec3(0.0, lift * 2.0, 0.0), fw * 14.0) * 0.4;
    vec3 q = mix(edge, hot, smoothstep(0.05, 0.80, mu + 0.9 * (t - 0.5)));
    return put(c, q + 0.10 * hot * mu, e);
}

//# node crater_moon | Cratered moon | Sky | ggscapes
//# about A gray moon full of craters, lit from the side of the sun, to lay over any sky.
//# use sky
//# color light Light_ground 0.784 0.776 0.753
//# color dark Dark_ground 0.502 0.494 0.486
//# knob where Direction -180 180 0
//# knob high Height -80 80 25
//# knob size Size 0.5 90 12
//# knob turned Turned -180 180 0
//# knob seed Seed 1 999 7 1
//# knob night Solid_night_side 0 1 0
vec4 crater_moon(vec3 p, vec3 light, vec3 dark, float where, float high, float size, float turned, float seed, float night) {
    return planetOf(p, 2, dirOf(where, high), radians(size) * 0.5, light, dark, int(seed + 0.5), vec4(0.0, 0.0, turned, 0.0), 0.0, night);
}

//# node gas_giant | Ringed gas giant | Sky | ggscapes
//# about A huge striped planet with a storm and rings, to lay over any sky.
//# use sky
//# color bandA Bands 0.910 0.824 0.659
//# color bandB Second_bands 0.659 0.392 0.235
//# knob where Direction -180 180 0
//# knob high Height -80 80 22
//# knob size Size 1 90 26
//# knob tilt Tilt -90 90 24
//# knob ring Rings 1 3 2.1
//# knob spin Spin -20 20 1
//# knob seed Seed 1 999 12 1
vec4 gas_giant(vec3 p, vec3 bandA, vec3 bandB, float where, float high, float size, float tilt, float ring, float spin, float seed) {
    return planetOf(p, 3, dirOf(where, high), radians(size) * 0.5, bandA, bandB, int(seed + 0.5), vec4(tilt, 16.0, mod(time * spin, 360.0), ring), 0.25, 0.0);
}

//# node living_world | Living world | Sky | ggscapes
//# about A blue planet with land, ice caps, clouds and glowing air, to lay over any sky.
//# use sky
//# color sea Sea 0.110 0.310 0.549
//# color land Land 0.361 0.518 0.267
//# knob where Direction -180 180 0
//# knob high Height -80 80 25
//# knob size Size 1 90 20
//# knob tilt Tilt -90 90 20
//# knob spin Spin -20 20 0.5
//# knob airK Air 0 2 0.7
//# knob seed Seed 1 999 7 1
vec4 living_world(vec3 p, vec3 sea, vec3 land, float where, float high, float size, float tilt, float spin, float airK, float seed) {
    return planetOf(p, 4, dirOf(where, high), radians(size) * 0.5, sea, land, int(seed + 0.5), vec4(tilt, 8.0, mod(time * spin, 360.0), 0.0), airK, 0.0);
}

//# node lava_world | Lava world | Sky | ggscapes
//# about A dark burnt planet with glowing cracks and lakes of lava, to lay over any sky.
//# use sky
//# color hot Lava 1 0.416 0.110
//# color crust Crust 0.173 0.133 0.125
//# knob where Direction -180 180 0
//# knob high Height -80 80 25
//# knob size Size 1 90 18
//# knob spin Spin -20 20 0.3
//# knob airK Air 0 2 0.4
//# knob seed Seed 1 999 7 1
//# knob night Solid_night_side 0 1 0.5
vec4 lava_world(vec3 p, vec3 hot, vec3 crust, float where, float high, float size, float spin, float airK, float seed, float night) {
    return planetOf(p, 5, dirOf(where, high), radians(size) * 0.5, hot, crust, int(seed + 0.5), vec4(8.0, 0.0, mod(time * spin, 360.0), 0.0), airK, night);
}

// ==================================================================================== more whole skies

//# node stadium_night | Stadium night | Sky | sportsball
//# about A deep blue night over a stadium, with the haze near the horizon lit by the floodlights.
//# use sky
//# color top Overhead 0.012 0.022 0.065
//# color hor Horizon 0.10 0.085 0.12
//# color lamp Floodlights 1 0.75 0.45
//# knob glow Haze_glow 0 4 1
//# knob starK Stars 0 4 1
//# knob cover Cloud_wisps 0 2 1
//# knob speed Cloud_speed 0 20 1
vec4 stadium_night(vec3 p, vec3 top, vec3 hor, vec3 lamp, float glow, float starK, float cover, float speed) {
    float h = max(p.y, 0.0);
    vec3 c = mix(hor, top, pow(clamp(p.y, 0.0, 1.0), 0.55));
    c += lamp * 0.16 * exp(-h * 6.0) * glow;
    vec2 q = cubeUV(p) * 130.0;
    float s = hs2(q, 11), st = step(0.9965, s) * smoothstep(0.35, 0.0, length(fract(q) - 0.5)) * smoothstep(0.08, 0.4, h);
    c += vec3(0.8, 0.85, 1.0) * st * (0.6 + 0.4 * sin(time * 3.0 + s * 9000.0)) * 1.4 * starK;
    float mm = dot(p, sunDir);
    c += vec3(1.0, 0.97, 0.9) * smoothstep(0.99955, 0.9997, mm) * 3.0 + vec3(0.4, 0.45, 0.6) * pow(max(mm, 0.0), 800.0) * 0.4;
    if (p.y > 0.0) {
        vec2 w = p.xz / (p.y + 0.15) * 1.6 + vec2(time * 0.01 * speed, 0.0);
        float cl = vn2(w, 7) * 0.5 + vn2(w * 2.03 + 3.1, 7) * 0.3 + vn2(w * 4.1 + 7.7, 7) * 0.2;
        c = mix(c, hor * 0.9 + vec3(0.06, 0.05, 0.04), clamp(smoothstep(0.55, 0.85, cl) * 0.35 * smoothstep(0.02, 0.25, h) * cover, 0.0, 1.0));
    }
    return vec4(c, 1.0);
}

//# node party_sky | Party sky | Sky | jjquint
//# about A loud sky with a spinning sunburst, drifting polka dots and puffy clouds below.
//# use sky
//# color top Overhead 0.3 0.5 0.95
//# color hor Horizon 1 0.7 0.8
//# knob rays Rays 2 40 12 1
//# knob spin Spin -5 5 0.5
//# knob dots Polka_dots 0 2 1
//# knob dotSize Dot_size 0.05 0.5 0.2
//# knob cover Clouds_below 0 1 0.9
vec4 party_sky(vec3 p, vec3 top, vec3 hor, float rays, float spin, float dots, float dotSize, float cover) {
    float T = time;
    vec3 c = p.y >= 0.0 ? mix(hor, top, pow(clamp(p.y, 0.0, 1.0), 0.6)) : mix(hor, hor * 0.55 + vec3(0.05, 0.0, 0.12), pow(clamp(-p.y * 1.4, 0.0, 1.0), 0.7));
    vec3 v = seenFrom(p, sunDir);
    float k = v.z, w = clamp(px * rays / max(length(v.xy), 0.001), 0.001, 1.0);
    float ray = smoothstep(-w, w, sin(atan(v.y, v.x) * rays + T * spin));
    c = mix(c, c * 1.18 + vec3(0.04), ray * smoothstep(-0.3, 0.6, k) * 0.7);
    c += vec3(1.0, 0.95, 0.7) * smoothstep(0.985, 0.995, k) * 1.2 + vec3(1.0, 0.8, 0.5) * pow(max(k, 0.0), 40.0) * 0.4;
    vec3 q = p * 9.0 + vec3(T * 0.15, 0.0, T * 0.07);
    float d = smoothstep(dotSize, dotSize * 0.85, length(fract(q) - 0.5)) * step(0.55, hs(ivec3(floor(q))));
    c = mix(c, c * 1.25 + vec3(0.08), clamp(d * 0.5 * smoothstep(-0.1, 0.25, p.y) * dots, 0.0, 1.0));
    if (p.y < 0.12) {
        vec2 g = p.xz / max(0.18 - p.y, 0.05);
        float n = vn2(g * 2.0 + vec2(T * 0.05, 0.0), 7) * 0.6 + vn2(g * 5.0 - vec2(0.0, T * 0.07), 7) * 0.4;
        c = mix(c, vec3(1.0, 0.97, 1.0) * 0.95 + hor * 0.1, smoothstep(0.5, 0.62, n) * smoothstep(0.12, -0.05, p.y) * cover);
    }
    return vec4(c, 1.0);
}

float meatN(vec3 p) { return vn3(p) * 2.0 - 1.0; }
float meatFb(vec3 p) { float s = 0.0, a = 0.5; for (int i = 0; i < 4; i++) { s += meatN(p) * a; p = p * 2.07 + vec3(1.7, 9.2, 3.1); a *= 0.5; } return s; }

//# node living_membrane | Living membrane | Sky | johnjohn
//# about A sky of red flesh with veins and a heartbeat, where the sun can open like an eye.
//# use sky
//# color zen Overhead 0.10 0.01 0.02
//# color hor Horizon 0.50 0.12 0.10
//# color vein Veins 0.30 0.02 0.05
//# color glow Sun 1 0.25 0.2
//# knob open Eye_open 0 1 0
//# knob beats Beats_per_minute 0 180 60
//# knob pulseK Beat_strength 0 2 0.6
//# knob fever Fever 0 1 0
//# knob speed Drift 0 10 1
vec4 living_membrane(vec3 p, vec3 zen, vec3 hor, vec3 vein, vec3 glow, float open, float beats, float pulseK, float fever, float speed) {
    float t = time * speed, ph = fract(time * beats / 60.0), pu = (exp(-ph * 7.0) + 0.6 * exp(-abs(ph - 0.28) * 14.0)) * pulseK * step(0.5, beats);
    float h = clamp(p.y, -1.0, 1.0);
    vec3 zn = mix(zen, vec3(0.03, 0.0, 0.0), fever * 0.7), hr = mix(hor, vec3(0.62, 0.05, 0.02), fever * 0.6);
    vec3 col = h < 0.0 ? mix(hr, vec3(0.18, 0.02, 0.03), clamp(-h * 3.0, 0.0, 1.0)) : mix(hr, zn, pow(h, 0.55));
    if (h > 0.02) {
        vec2 q = p.xz / (h + 0.15) * 1.6;
        float v = abs(meatFb(vec3(q * 0.9, t * 0.02))), v2 = abs(meatN(vec3(q * 2.4 + 5.0, 1.0)));
        float lines = smoothstep(0.06, 0.0, v) * 0.9 + smoothstep(0.05, 0.0, v2) * 0.5;
        col = mix(col, vein * (1.0 + pu * 1.2 + fever * 1.5), clamp(lines * smoothstep(0.02, 0.25, h) * (0.75 + fever * 0.2), 0.0, 1.0));
        float cl = meatFb(vec3(q * 0.35 + vec2(t * 0.01, 0.0), 3.0));
        col += vec3(0.25, 0.06, 0.05) * smoothstep(0.0, 0.5, cl) * smoothstep(0.0, 0.3, h);
    }
    vec3 e3 = seenFrom(p, sunDir);
    float s = max(e3.z, 0.0), beat = pu * (1.0 + fever);
    col += glow * pow(s, 60.0) * (1.2 + beat * 1.5) + vec3(0.6, 0.12, 0.1) * pow(s, 6.0) * (0.35 + beat * 0.4) + vec3(0.2, 0.02, 0.02) * beat * 0.3;
    if (open > 0.01 && s > 0.6) {
        vec2 q = vec2(-e3.x, e3.y) / s / 0.56;
        float ax = abs(q.x), e = abs(q.y + meatN(vec3(q * 2.5, t * 0.15)) * 0.05) - open * 0.60 * max(1.0 - q.x * q.x, 0.0);
        float rim = smoothstep(0.42, 0.02, e) * smoothstep(1.45, 0.85, ax) * min(open * 2.0, 1.0);
        vec3 lid = mix(vec3(0.34, 0.03, 0.05), vec3(0.72, 0.20, 0.17), 0.5 + 0.5 * sin(e * 46.0 + meatN(vec3(q * 3.0, 2.0)) * 3.0));
        lid = mix(lid, vec3(0.20, 0.0, 0.05), smoothstep(0.06, 0.0, abs(meatN(vec3(q * 4.0, 7.0)))) * 0.7);
        col = mix(col, lid * (0.7 + beat * 0.4), rim);
        if (e < 0.0) {
            vec2 g = q - vec2(0.06 * sin(floor(t * 1.3) * 2.1), -0.09 + 0.04 * sin(floor(t * 0.9) * 1.7));
            float r = length(g), an = atan(g.y, g.x), lp = length(q), RI = 0.43;
            vec3 c = mix(vec3(0.95, 0.82, 0.68), vec3(0.62, 0.12, 0.10), smoothstep(0.30, 1.0, lp));
            c = mix(c, vec3(0.50, 0.0, 0.02), smoothstep(0.07, 0.0, abs(meatN(vec3(q * 4.0, 3.0)) + 0.35 * meatN(vec3(q * 11.0, 5.0)))) * smoothstep(0.35, 0.75, lp));
            if (r < RI) {
                float fb = meatN(vec3(cos(an) * 9.0, sin(an) * 9.0, r * 5.0)) * 0.6 + meatN(vec3(cos(an) * 22.0, sin(an) * 22.0, r * 9.0)) * 0.4;
                c = mix(vec3(1.0, 0.62, 0.10), vec3(0.42, 0.05, 0.01), clamp(smoothstep(0.14, RI, r) + fb * 0.55, 0.0, 1.0));
                c *= 1.0 - 0.85 * smoothstep(RI - 0.06, RI, r);
            }
            c = mix(vec3(0.01, 0.0, 0.0), c, smoothstep(0.0, 0.03, r - (0.15 + 0.03 * pu + 0.025 * meatN(vec3(cos(an) * 3.0, sin(an) * 3.0, t * 0.7)))));
            c += vec3(0.8) * smoothstep(0.07, 0.03, length(q - vec2(-0.16, 0.17)));
            col = c * (0.25 + 0.75 * smoothstep(0.0, -0.20, e));
        }
    }
    return vec4(col, 1.0);
}

//# node block_sky | Block world sky | Sky | satisfy
//# about A sky for a world of blocks, with a square sun, a square moon and square clouds.
//# use sky
//# color top Overhead 0.20 0.46 0.92
//# color hor Horizon 0.66 0.82 0.96
//# color sunCol Sun 2.6 2.2 1.5
//# knob day Daylight 0 1 1
//# knob cover Clouds 0 1 0.5
//# knob speed Cloud_speed 0 20 1
//# knob size Sun_size 0.2 4 1
//# knob hills Far_hills 0 1 0.55
vec4 block_sky(vec3 p, vec3 top, vec3 hor, vec3 sunCol, float day, float cover, float speed, float size, float hills) {
    float h = p.y, s = dot(p, sunDir);
    vec3 zn = mix(vec3(0.022, 0.034, 0.085), top, day), hr = mix(vec3(0.06, 0.09, 0.18), hor, day);
    vec3 c = mix(hr, zn, pow(clamp(h, 0.0, 1.0), 0.55));
    c += vec3(1.0, 0.75, 0.45) * pow(max(s, 0.0), 12.0) * 0.22 * smoothstep(-0.1, 0.15, sunDir.y);
    if (h > 0.0) {
        vec3 g = floor(p * 150.0);
        c += vec3(step(0.9975, hs(ivec3(g)))) * (1.0 - day) * (0.5 + 0.5 * sin(time * 2.0 + g.x));
    }
    vec2 q = seenFrom(p, sunDir).xy / size;
    float m = max(abs(q.x), abs(q.y));
    if (s > 0.0) c = mix(c, sunCol, step(m, 0.055));
    else c = mix(c, vec3(0.85, 0.9, 1.0) * (hs2(floor(q * 100.0), 3) > 0.8 ? 0.75 : 1.0), step(m, 0.04));
    if (h > 0.03) {
        vec2 g = floor((p.xz / h * 5.0 + time * 0.02 * speed) * 2.0);
        float n = hs2(g / 5.0, 1) * 0.6 + hs2(g / 2.0, 2) * 0.3 + hs2(g, 5) * 0.1, th = 0.83 - 0.50 * cover;
        c = mix(c, hr * 0.5 + vec3(0.55) * (0.12 + 0.88 * day), smoothstep(th, th + 0.04, n) * smoothstep(0.03, 0.2, h) * 0.55);
    }
    float az = atan(p.x, p.z), hill = 0.02 + 0.03 * sin(az * 7.0) + 0.018 * sin(az * 17.0 + 1.0);
    if (h < hill) c = mix(c, vec3(0.20, 0.30, 0.24) * (0.08 + 0.92 * day), hills);
    return vec4(c, 1.0);
}

//# node falling_rain | Falling rain | Sky | cooking-hanma
//# about Thin streaks of rain falling all around, to lay over any sky.
//# use sky
//# color tint Color 0.25 0.28 0.35
//# knob amount Amount 0 1 0.4
//# knob bright Brightness 0 4 1
//# knob speed Speed 0 40 9
//# knob tail Streak_length 0.02 0.6 0.08
//# knob columns Fineness 10 300 90
//# knob slant Slant -2 2 0
vec4 falling_rain(vec3 p, vec3 tint, float amount, float bright, float speed, float tail, float columns, float slant) {
    vec2 q = vec2((atan(p.x, -p.z) + p.y * slant) * columns, p.y * 14.0 + time * speed);
    float r = hs(ivec3(int(floor(q.x)), 0, 7)), s = fract(q.y + r * 13.0);
    vec3 c = tint * smoothstep(1.0 - tail, 1.0, s) * step(1.0 - amount, r) * bright * smoothstep(1.0, 0.85, abs(p.y));
    return glow4(c);
}

//# node thunderstorm | Thunderstorm | Sky | multiplayer64
//# about A gray overcast that turns into torn black clouds with lightning going off inside them.
//# use sky
//# knob storm Storm 0 1 1
//# knob bolts Lightning 0 3 1
//# knob often How_often 0 1 0.55
//# knob speed Cloud_speed 0 5 1
//# color hor Horizon 0.455 0.458 0.440
//# color zen Overhead 0.225 0.232 0.235
//# color low Below 0.300 0.302 0.288
//# color flashCol Lightning_color 0.50 0.55 0.85
vec4 thunderstorm(vec3 p, float storm, float bolts, float often, float speed, vec3 hor, vec3 zen, vec3 low, vec3 flashCol) {
    float h = p.y, t = time * speed;
    vec3 hr = mix(hor, vec3(0.200, 0.215, 0.225), storm), zn = mix(zen, vec3(0.040, 0.045, 0.062), storm), lw = mix(low, vec3(0.120, 0.125, 0.130), storm);
    vec3 c = h > 0.0 ? mix(hr, zn, smoothstep(0.02, 0.75, h)) : mix(hr, lw, smoothstep(0.0, 0.5, -h));
    if (h > 0.03) {
        vec2 q = p.xz / (h + 0.22) * 2.2 + vec2(t * 0.012, t * 0.007);
        float n = vn2(q, 91) * 0.6 + vn2(q * 2.3, 92) * 0.3 + vn2(q * 5.1, 93) * 0.15;
        c += (n - 0.52) * 0.15 * smoothstep(0.03, 0.4, h) * (1.0 - 0.7 * storm);
        float up = smoothstep(0.03, 0.28, h);
        vec2 s = p.xz / (h + 0.16) * 1.6 + t * vec2(0.34, 0.19);
        float a = vn2(s, 94), b = vn2(s * 2.1 + vec2(a, -a) * 2.6 - t * vec2(0.25, -0.31), 95), m = a * 0.5 + b * 0.35 + vn2(s * 4.9 + b * 2.2, 96) * 0.22;
        c *= mix(1.0, 0.22 + 1.75 * smoothstep(0.28, 0.80, m), storm * up);
        for (int k = 0; k < 2; k++) {
            float T = time * (1.9 + float(k) * 1.3) + float(k) * 0.37, f = fract(T);
            int id = int(floor(T));
            if (hs(ivec3(id, k, 77)) > often) continue;
            vec3 L = normalize(vec3(hs(ivec3(id, k, 78)) - 0.5, 0.10 + 0.35 * hs(ivec3(id, k, 79)), hs(ivec3(id, k, 80)) - 0.5));
            float pulse = exp(-f * 7.0) + 0.6 * exp(-abs(f - 0.28) * 22.0);
            c += storm * up * pulse * pow(max(dot(p, L), 0.0), 9.0) * flashCol * (0.15 + 1.1 * m) * bolts;
        }
    }
    return vec4(c, 1.0);
}

//# node corrupted_sky | Corrupted sky | Sky | pevil
//# about A mild day whose clouds and air turn to blood as the corruption spreads.
//# use sky
//# color hor Horizon 0.74 0.76 0.74
//# color zen Overhead 0.32 0.48 0.66
//# color blood Blood 0.50 0.08 0.08
//# knob corrupt Corruption 0 1 0.6
//# knob cover Clouds 0 2 1
//# knob speed Cloud_speed 0 20 1
vec4 corrupted_sky(vec3 p, vec3 hor, vec3 zen, vec3 blood, float corrupt, float cover, float speed) {
    vec3 hr = mix(hor, blood * 1.3, corrupt * 0.7), zn = mix(zen, blood * 0.45, corrupt * 0.7);
    vec3 c = mix(hr, zn, smoothstep(0.0, 0.5, p.y));
    float s = max(dot(p, sunDir), 0.0);
    c += vec3(1.0, 0.75, 0.5) * pow(s, 8.0) * 0.25 + vec3(1.0, 0.9, 0.7) * smoothstep(0.9985, 0.9993, s);
    if (p.y > 0.0) {
        vec2 q = p.xz / (p.y + 0.15) * 1.5 + vec2(time * 0.01 * speed, 0.0);
        float cl = smoothstep(0.55, 0.85, vn2(q, 61) * 0.65 + vn2(q * 2.7, 62) * 0.35);
        c = mix(c, mix(vec3(0.95, 0.93, 0.9), blood, corrupt), clamp(cl * 0.55 * cover * smoothstep(0.0, 0.25, p.y), 0.0, 1.0));
    }
    return vec4(c, 1.0);
}

//# node acid_night | Purple fog night | Sky | multiplayer64
//# about Deep blue above, with glowing purple fog rising into it from the horizon.
//# use sky
//# color fogCol Fog 0.200 0.055 0.340
//# color low Blue_low 0.030 0.075 0.420
//# color top Blue_high 0.012 0.030 0.230
//# knob high Fog_height 0.05 1 0.34
//# knob rough Unevenness 0 5 1
//# knob speed Speed 0 20 1
vec4 acid_night(vec3 p, vec3 fogCol, vec3 low, vec3 top, float high, float rough, float speed) {
    vec2 q = p.xz / (max(p.y, 0.0) + 0.25) * 2.0 + vec2(time * 0.010, time * 0.006) * speed;
    float n = vn2(q, 91) * 0.65 + vn2(q * 2.4, 92) * 0.35;
    vec3 blue = mix(low, top, smoothstep(0.25, 0.95, p.y)) * (0.85 + 0.3 * n);
    vec3 mist = mix(fogCol, fogCol * vec3(0.75, 0.82, 0.88), smoothstep(0.0, 0.5, abs(p.y)));
    return vec4(mix(mist, blue, smoothstep(0.03, high, p.y + (n - 0.5) * 0.10 * rough)), 1.0);
}
