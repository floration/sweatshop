// What stands around the television: a wall, a desk, a mug and a rubber duck. Marched as distance fields, once for each window size.
const float WALL = -1.15, DESK = 1.115;
vec3 mugAt() { return vec3(-(m.qual.z - 0.155) / 1.069, 0.985, 0.45); }
vec3 duckAt() { return vec3((m.qual.z - 0.205) / 1.069, 0.985, 0.45); }

float melt(float a, float b, float k) { float h = clamp(0.5 + 0.5 * (b - a) / k, 0.0, 1.0); return mix(b, a, h) - k * h * (1.0 - h); }
float ball(vec3 p, vec3 r) { float k = length(p / r); return k * (k - 1.0) / max(length(p / (r * r)), 1e-4); }

vec2 things(vec3 q) {                                                        // distance, and what it is: 1 mug, 2 its stripe, 3 duck, 4 beak, 5 eye, 6 coffee
    vec2 o = vec2(1e3, 0);
    { vec3 p = q - mugAt(); float r = length(p.xz), wall_ = max(abs(r - 0.098) - 0.007, abs(p.y) - 0.130), floor_ = max(r - 0.10, abs(p.y - 0.115) - 0.015);
      vec2 t = vec2(length((p.xy - vec2(0.100, 0.0)) * vec2(1.0, 0.82)) - 0.062, p.z); float grip = max(length(t) - 0.014, 0.094 - r);
      float d = min(melt(wall_, grip, 0.014), floor_) - 0.004; o = vec2(d, p.y > 0.055 && p.y < 0.085 ? 2.0 : 1.0); float c = max(r - 0.093, abs(p.y + 0.085) - 0.004); if (c < o.x) o = vec2(c, 6.0); }
    { vec3 p = q - duckAt(); float d = ball(p - vec3(0.010, 0.035, 0.0), vec3(0.128, 0.080, 0.098)); d = melt(d, ball(p - vec3(0.112, -0.022, 0.0), vec3(0.050, 0.030, 0.045)), 0.050);
      d = melt(d, length(p - vec3(-0.052, -0.088, 0.012)) - 0.070, 0.030); vec3 w = p - vec3(0.022, 0.022, 0.082); d = melt(d, ball(w, vec3(0.064, 0.038, 0.026)), 0.012); if (d < o.x) o = vec2(d, 3.0);
      float b = ball(p - vec3(-0.128, -0.078, 0.022), vec3(0.036, 0.013, 0.030)); b = min(b, ball(p - vec3(-0.122, -0.064, 0.022), vec3(0.026, 0.009, 0.024))); if (b < o.x) o = vec2(b, 4.0);
      float e = length(p - vec3(-0.088, -0.106, 0.068)) - 0.0125; if (e < o.x) o = vec2(e, 5.0); }
    return o;
}
vec3 thingNormal(vec3 q) { vec2 e = vec2(0.0012, 0); return normalize(vec3(things(q + e.xyy).x - things(q - e.xyy).x, things(q + e.yxy).x - things(q - e.yxy).x, things(q + e.yyx).x - things(q - e.yyx).x)); }
float thingShadow(vec3 q, vec3 l, float far, float soft) { float s = 1.0, t = 0.012; for (int i = 0; i < 22 && t < far; i++) { float d = things(q + l * t).x; if (d < 0.0006) return 0.0; s = min(s, soft * d / t); t += clamp(d, 0.008, 0.10); } return s; }

// How much of each quarter of the screen arrives at a place in front of it: four points in each quarter, each with its own shadow
vec4 fromScreen(vec3 q, vec3 n, vec3 v, float gloss) {
    vec4 o = vec4(0);
    for (int k = 0; k < 16; k++) {
        vec2 s = (vec2(k & 3, k >> 2) + 0.5) * 0.5 - 1.0; vec3 at = vec3(s * vec2(ASP, 1.0), 0.0); at.z = -dot(at.xy, at.xy) * 0.5 / m.tube.x;
        vec3 l = at - q; float r2 = dot(l, l); l /= sqrt(r2); float c = max(dot(n, l), 0.0), e = max(dot(normalize(vec3(at.xy / m.tube.x, 1.0)), -l) + 0.06, 0.0);
        if (c * e <= 0.0) continue;
        float w = e / r2 * (ASP / 4.0) / PI * (c + gloss * shine(n, v, l, 0.34, 0.05) * PI) * clamp(thingShadow(q + n * 0.004, l, sqrt(r2) * 0.9, 9.0), 0.0, 1.0);
        o[(s.x > 0.0 ? 1 : 0) + (s.y > 0.0 ? 2 : 0)] += w;
    }
    return o;
}

struct Look { vec3 lit, color; float rim; vec4 lamps; };                     // light of the room on it; its own color; how much of the bezel light and of the four lamps it takes

bool thing(vec3 eye, vec3 dir, out Look o) {
    if (m.cab.w < 0.5) return false; float t = (m.tube.y - 0.62) / -dir.z, far = (m.tube.y - 0.20) / -dir.z; vec2 h = vec2(1.0, 0); int i = 0;
    vec3 q = eye + dir * t; if (abs(q.x) < abs(duckAt().x) - 0.20 || q.y < 0.72) return false;
    for (; i < 72 && t < far; i++) { h = things(eye + dir * t); if (h.x < 0.0005) break; t += h.x * 0.8; }
    if (h.x > 0.002) return false;
    q = eye + dir * t; vec3 n = thingNormal(q), v = -dir; float rough = 0.22, f0 = 0.05; o.color = vec3(0.80, 0.78, 0.72);
    if (h.y == 2.0) o.color = vec3(0.10, 0.20, 0.42); else if (h.y == 3.0) { o.color = vec3(0.93, 0.62, 0.035); rough = 0.42; } else if (h.y == 4.0) { o.color = vec3(0.86, 0.22, 0.025); rough = 0.42; } else if (h.y == 5.0) o.color = vec3(0.006); else if (h.y == 6.0) { o.color = vec3(0.035, 0.016, 0.008); rough = 0.12; }
    rough += 0.10 * noise(q.xy * 70.0 + q.z * 40.0);
    float s = clamp(thingShadow(q + n * 0.004, KEY, 0.6, 7.0), 0.0, 1.0), up = 0.5 - 0.5 * n.y, ao = 1.0; for (int k = 1; k <= 4; k++) { float r = 0.018 * float(k); ao -= max(r - things(q + n * r).x, 0.0) * 5.0 / float(k); } ao = clamp(ao, 0.15, 1.0);
    o.lit = o.color * (KEYCOLOR * max(dot(n, KEY), 0.0) * s * 0.50 + SKYCOLOR * mix(0.05, 0.13, up) * ao) * m.lamp.w;
    o.lit += (KEYCOLOR * shine(n, v, KEY, rough, f0) * s * 0.95 + SKYCOLOR * shine(n, v, SKY, rough * 0.8, f0) * 0.30 * ao) * m.lamp.w;
    o.rim = 0.0; o.lamps = fromScreen(q, n, v, 1.0) + 0.006 * ao; return true;
}
Look behind(vec3 eye, vec3 dir) {                                            // the wall, and the desk in front of it
    float tw = (WALL - eye.z) / dir.z, td = dir.y > 0.0 ? (DESK - eye.y) / dir.y : 1e3; bool desk = td < tw; vec3 q = eye + dir * min(tw, td); Look o;
    float beside = max(abs(q.x) - m.cab.x, 0.0), corner = 1.0 - 0.45 * exp(-beside * 7.0) - 0.30 * exp(-(desk ? q.z - WALL : DESK - q.y) * 9.0);   // dark where the cabinet and the wall keep the light away
    float front = desk && q.z > FACE ? exp(-(q.z - FACE) * 5.0) * smoothstep(0.10, -0.05, abs(q.x) - m.cab.x) : 0.0, near = desk && q.z > FACE ? 1.0 + 2.0 * exp(-(q.z - FACE) * 1.5) : 1.0; corner *= 1.0 - 0.75 * front;   // the desk in front of the cabinet: dark where they touch, and close to the screen
    if (desk) { float g = noise(vec2(q.x * 3.0, q.z * 46.0)) * 0.6 + noise(vec2(q.x * 11.0, q.z * 190.0)) * 0.4; o.color = mix(vec3(0.20, 0.095, 0.042), vec3(0.34, 0.175, 0.080), g); }
    else { float s = smoothstep(0.42, 0.46, abs(fract(q.x * 5.0) - 0.5)); o.color = mix(vec3(0.30, 0.33, 0.29), vec3(0.37, 0.39, 0.33), s) * (0.93 + 0.10 * noise(q.xy * 90.0)); }   // striped wallpaper
    float fall = exp(-dot(q.xy - vec2(-1.6, -0.9), q.xy - vec2(-1.6, -0.9)) * 0.22), side = 1.0 - 0.6 * smoothstep(0.0, 0.35, q.x - m.cab.x) * smoothstep(0.55, 0.15, q.x - m.cab.x);
    o.lit = o.color * (KEYCOLOR * 0.26 * fall * side + SKYCOLOR * 0.030) * corner * m.lamp.w; o.rim = 0.0;
    o.lamps = vec4(q.x < 0.0 ? 0.034 : 0.022, q.x < 0.0 ? 0.022 : 0.034, q.x < 0.0 ? 0.034 : 0.022, q.x < 0.0 ? 0.022 : 0.034) * corner * near;     // the screen lights the room in front of it, and the room lights the wall
    return o;
}
