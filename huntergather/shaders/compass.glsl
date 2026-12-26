// The compass: a chunky toy bowl with a koi in it that always swims north, after the old compasses that were a magnetic fish floating in water. A red bead with an N rolls around on the rim.
// Really three dimensional, one ray for each point. The bowl has the radius 1, x right, y up, z to the viewer
struct Dish { float north, bend; };      // where north is, clockwise from up; how far the tail swings out
vec3 rimColor = vec3(1.00, 0.56, 0.055);      // another one with the color themes, see themes.h
vec2 turned(vec2 p, float a) { float x = cos(a), y = sin(a); return vec2(p.x * x - p.y * y, p.x * y + p.y * x); }
float egg(vec3 p, vec3 r) { float a = length(p / r), b = length(p / (r * r)); return a * (a - 1.0) / max(b, 1e-4); }
float melt(float a, float b, float k) { float h = max(k - abs(a - b), 0.0) / k; return min(a, b) - h * h * k * 0.25; }
float seg(vec2 p, vec2 a, vec2 b) { p -= a; b -= a; return length(p - b * clamp(dot(p, b) / dot(b, b), 0.0, 1.0)); }
vec3 koi(vec3 p, Dish m) { p.xy = turned(p.xy, m.north) * 1.10 - vec2(0.0, 0.045); float s = clamp(0.12 - p.y, 0.0, 0.8) / 0.6; p.x -= m.bend * s * s; p.z -= 0.075; return p; }      // into the fish's own space, nose up
vec2 toyMap(vec3 p, Dish m) {      // distance, what it is: 0 rim, 1 water, 2 the bead, 3 the small beads, 4 fish, 5 eyes
    float l = length(p.xy); vec2 o_ = vec2(length(vec2(l - 0.80, p.z)) - 0.20, 0.0); float d = max(max(l - 0.785, p.z + 0.015), -0.15 - p.z); if (d < o_.x) o_ = vec2(d, 1.0);
    vec3 q = vec3(turned(p.xy, m.north), p.z); d = egg(q - vec3(0, 0.785, 0.165), vec3(0.200, 0.200, 0.140)) * 0.7; if (d < o_.x) o_ = vec2(d, 2.0);
    vec2 e = q.y > abs(q.x) ? vec2(9) : abs(q.x) > abs(q.y) ? abs(q.xy) : abs(q.yx); d = length(vec3(e - vec2(0.785, 0.0), q.z - 0.195)) - 0.062; if (d < o_.x) o_ = vec2(d, 3.0);
    if (l < 0.70) {
        vec3 f = koi(p, m), g = f; g.x /= mix(0.52, 1.12, smoothstep(-0.36, 0.22, f.y)); d = egg(g - vec3(0, 0.07, 0), vec3(0.165, 0.36, 0.135)) * 0.75; g = vec3(abs(f.x), f.yz);
        vec3 t = g - vec3(0.080, -0.405, 0.0); t.xy = turned(t.xy, -0.50); d = melt(d, egg(t, vec3(0.062, 0.150, 0.040)) * 0.8, 0.07); t = g - vec3(0.205, 0.075, -0.02); t.xy = turned(t.xy, 0.95); d = melt(d, egg(t, vec3(0.050, 0.115, 0.034)) * 0.8, 0.05); if (d < o_.x) o_ = vec2(d, 4.0);
        d = length(g - vec3(0.098, 0.265, 0.080)) - 0.036; if (d < o_.x) o_ = vec2(d, 5.0); }
    return o_;
}
vec4 toyRay(vec2 uv, mat3 R, Dish m, float w) {
    vec3 ro = R * vec3(uv, 1.5), rd = R * vec3(0, 0, -1); float t = 0.6; vec2 h; for (int i = 0; i < 56; i++) { h = toyMap(ro + rd * t, m); if (h.x < 0.0015 || t > 2.8) break; t += h.x * 0.92; } if (h.x > 0.01) return vec4(0);
    vec3 p = ro + rd * t, n = vec3(0); for (int i = 0; i < 4; i++) { vec3 e = vec3((i + 3 >> 1) & 1, i >> 1, i & 1) * 2.0 - 1.0; n += e * toyMap(p + e * 0.003, m).x; } n = normalize(n);
    vec3 alb; int k = int(h.y + 0.5); vec2 q = turned(p.xy, m.north);
    if (k == 0) alb = rimColor;
    else if (k == 1) { float l = length(p.xy); alb = mix(vec3(0.10, 0.62, 0.68), vec3(0.055, 0.46, 0.58), smoothstep(0.30, 0.34, l)); }      // two flat blues, deeper toward the rim
    else if (k == 2) { vec2 c = p.xy - 0.785 * vec2(sin(m.north), cos(m.north)); float d = min(min(seg(c, vec2(-0.058, -0.075), vec2(-0.058, 0.075)), seg(c, vec2(0.058, -0.075), vec2(0.058, 0.075))), seg(c, vec2(-0.058, 0.075), vec2(0.058, -0.075))) - 0.026; alb = mix(vec3(0.86, 0.065, 0.050), vec3(1.0, 0.97, 0.92), clamp(0.5 - d / w, 0.0, 1.0)); }
    else if (k == 3) alb = vec3(1.0, 0.94, 0.82);
    else if (k == 4) { vec3 f = koi(p, m); float d = min(length((f.xy - vec2(0, 0.30)) * vec2(1.0, 0.95)) - 0.165, length((f.xy - vec2(0.045, -0.055)) * vec2(1.0, 0.85)) - 0.095); d = min(d, max(f.y + 0.40, -1.0)); alb = mix(vec3(1.0, 0.93, 0.84), vec3(0.93, 0.13, 0.045), clamp(0.5 - d / w, 0.0, 1.0)); }
    else alb = vec3(0.025, 0.02, 0.03);
    // soft studio light: one big lamp from the upper left, sky, a little light thrown back by the bowl
    vec3 L = R * normalize(vec3(-0.50, 0.70, 0.95)); float sh = 1.0, s = 0.03; for (int i = 0; i < 14; i++) { float d = toyMap(p + n * 0.01 + L * s, m).x; sh = min(sh, 0.5 + 0.5 * d / (0.16 * s)); s += clamp(d, 0.02, 0.10); if (sh < 0.0 || s > 1.0) break; } sh = smoothstep(0.0, 1.0, max(sh, 0.0));
    float ao = 0.0; for (int i = 1; i < 5; i++) { float d = 0.045 * float(i); ao += (d - toyMap(p + n * d, m).x) / float(i); } ao = clamp(1.0 - 3.2 * ao, 0.0, 1.0);
    float up = dot(n, R * vec3(0, 1, 0)), front = dot(n, -rd), wrap = clamp((dot(n, L) + 0.25) / 1.25, 0.0, 1.0); vec3 c = alb * (wrap * sh * vec3(1.02, 0.98, 0.90) + (0.36 + 0.16 * up) * mix(0.45, 1.0, ao) * vec3(0.90, 0.97, 1.08)) + alb * alb * 0.16 * (1.0 - ao);
    vec3 H = normalize(L - rd); c += vec3(1.0, 0.98, 0.94) * sh * (k == 5 ? 0.9 * pow(max(dot(n, H), 0.0), 60.0) : k == 1 ? 0.0 : 0.13 * pow(max(dot(n, H), 0.0), 26.0)); c += alb * 0.22 * pow(1.0 - clamp(front, 0.0, 1.0), 2.5);
    return vec4(pow(clamp(c, 0.0, 1.0), vec3(1.0 / 2.2)), 1.0);
}
vec4 compass(vec2 uv, float north, float tilt, float bend) {
    float w = max(fwidth(uv.x), fwidth(uv.y)); float a = 0.30, b = tilt * 2.2; mat3 R = mat3(1, 0, 0, 0, cos(a), sin(a), 0, -sin(a), cos(a)) * mat3(cos(b), 0, -sin(b), 0, 1, 0, sin(b), 0, cos(b));      // seen a little from below, and it really tips over when one turns
    Dish m = Dish(north, bend); vec4 s = vec4(0); if (dot(uv, uv) < 1.45) for (int i = 0; i < 4; i++) { vec4 q = toyRay(uv + w * (vec2(i & 1, i >> 1) * 0.5 - 0.25 + vec2(i >> 1, -(i & 1)) * 0.2), transpose(R), m, w); s += vec4(q.rgb * q.a, q.a) * 0.25; }
    float shade = 0.36 * smoothstep(0.20, -0.16, length((uv - vec2(0.03, -0.13)) * vec2(1.0, 1.03)) - 0.99), all = s.a + shade * (1.0 - s.a); return vec4((s.rgb + vec3(0.05, 0.14, 0.18) * shade * (1.0 - s.a)) / max(all, 0.001), all);
}
