#version 450
// The ball's materials, worked out once when the game starts, one side of a cube at a time: color, normal, roughness, occlusion and
// height. A stitched 32-panel leather ball: 12 pentagons and 20 hexagons, puffed up between the seams, waxed thread in the seams,
// creased and grained leather, print on top.
layout(push_constant) uniform PC { vec4 k; } pc;      // x: which side, y: its size in pixels
layout(set = 0, binding = 5) uniform sampler2D texPrint;      // the lettering, four rows
layout(location = 0) out vec4 oCol;      // color, occlusion
layout(location = 1) out vec4 oNrm;      // normal in the ball's own space, roughness
layout(location = 2) out float oHgt;     // height: 0.5 is the ball's radius, the whole range is a tenth of it

const float G = 1.6180340, HP = 2.3274384, HH = 2.2672843;      // how far the pentagons and hexagons are from the middle, edges 1 long
vec3 center(int i) {      // 0..11 pentagons, 12..31 hexagons
    if (i < 12) { int a = i / 4; float s = (i & 1) != 0 ? -1.0 : 1.0, t = (i & 2) != 0 ? -G : G; return normalize(a == 0 ? vec3(0.0, s, t) : a == 1 ? vec3(s, t, 0.0) : vec3(t, 0.0, s)); }
    i -= 12; if (i < 8) return normalize(vec3((i & 1) != 0 ? -1.0 : 1.0, (i & 2) != 0 ? -1.0 : 1.0, (i & 4) != 0 ? -1.0 : 1.0));
    i -= 8; int a = i / 4; float s = (i & 1) != 0 ? -G : G, t = (i & 2) != 0 ? -1.0 / G : 1.0 / G; return normalize(a == 0 ? vec3(0.0, s, t) : a == 1 ? vec3(t, 0.0, s) : vec3(s, t, 0.0));
}
float inv(int i) { return 1.0 / (i < 12 ? HP : HH); }
int panel(vec3 d) { int b = 0; float m = -1.0; for (int i = 0; i < 32; i++) { float v = dot(d, center(i)) * inv(i); if (v > m) { m = v; b = i; } } return b; }

uvec3 pcg3(uvec3 v) { v = v * 1664525u + 1013904223u; v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y; v ^= v >> 16u; v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y; return v; }
vec3 h33(vec3 p) { return vec3(pcg3(uvec3(ivec3(p) + 4096))) * (1.0 / 4294967296.0); }
float noise(vec3 p) { vec3 i = floor(p), f = p - i; f = f * f * (3.0 - 2.0 * f); float r = 0.0; for (int k = 0; k < 8; k++) { vec3 o = vec3(k & 1, (k >> 1) & 1, k >> 2), w = mix(1.0 - f, f, o); r += h33(i + o).x * w.x * w.y * w.z; } return r; }
vec2 cells(vec3 p) { vec3 i = floor(p); vec2 r = vec2(9.0); for (int z = -1; z <= 1; z++) for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) { vec3 c = i + vec3(x, y, z); float d = distance(c + h33(c), p); if (d < r.x) r = vec2(d, r.x); else if (d < r.y) r.y = d; } return r; }

struct At { float seam, soft, along, crease, h; };      // seam: angle to the nearest seam. soft: the same with round corners
At at(vec3 d, int id) {
    At r; r.seam = 9.0; float sum = 0.0; vec3 c = center(id), m = c, side = c;
    for (int j = 0; j < 32; j++) { if (j == id) continue; vec3 s = center(j), k = normalize(c * inv(id) - s * inv(j)); float e = asin(clamp(dot(d, k), -1.0, 1.0)); sum += exp(-e * 55.0); if (e < r.seam) { r.seam = e; side = s; m = k; } }
    r.soft = max(-log(sum) / 55.0, 0.0); vec3 t = normalize(cross(c, side)), mid = cross(t, m); r.along = atan(dot(d, t), dot(d, mid)); if (dot(mid, c) < 0.0) r.along = atan(dot(d, t), -dot(d, mid));
    // the leather: long creases, each panel cut from the hide in its own direction, over a fine grain
    vec3 a = normalize(h33(vec3(float(id) * 3.0, 7.0, 1.0)) - 0.5), q = d - a * dot(d, a) * 0.72; q += (vec3(noise(d * 9.0), noise(d * 9.0 + 20.0), noise(d * 9.0 + 40.0)) - 0.5) * 0.10;
    vec2 k1 = cells(q * 34.0 + float(id) * 5.0), k2 = cells(d * 88.0); float big = 1.0 - smoothstep(0.0, 0.26, k1.y - k1.x), fine = 1.0 - smoothstep(0.0, 0.34, k2.y - k2.x);
    float where = smoothstep(0.015, 0.06, r.seam) * mix(0.45, 1.0, smoothstep(0.30, 0.62, noise(d * 4.5 + 3.0))) * mix(1.0, 0.55, smoothstep(0.16, 0.34, r.soft)); r.crease = big * where;
    float puff = 1.0 - pow(1.0 - clamp(r.soft / 0.125, 0.0, 1.0), 2.4), h = -0.030 + 0.030 * puff + 0.004 * smoothstep(0.08, 0.36, r.soft);
    h -= 0.010 * exp(-pow(r.seam / 0.0065, 2.0)); float st = pow(0.5 + 0.5 * cos(r.along * 6.2831853 / 0.036), 3.0); h -= 0.0024 * st * exp(-pow((r.seam - 0.012) / 0.008, 2.0));      // the thread pulls a dent into the edge at every stitch
    h -= 0.0019 * big * where + 0.0007 * fine * smoothstep(0.008, 0.03, r.seam); r.h = h; return r;
}
// the valve, off to one side of one hexagon
const int VALVE = 17; vec3 valveAt() { vec3 c = center(VALVE); return normalize(c + normalize(cross(c, vec3(0.3, 1.0, 0.2))) * 0.085); }
float valveH(float v) { return 0.0045 * exp(-pow((v - 0.026) / 0.007, 2.0)) - 0.014 * (1.0 - smoothstep(0.010, 0.015, v)); }

vec3 dirOf(vec2 p) { int f = int(pc.k.x); return f == 0 ? vec3(1.0, -p.y, -p.x) : f == 1 ? vec3(-1.0, -p.y, p.x) : f == 2 ? vec3(p.x, 1.0, p.y) : f == 3 ? vec3(p.x, -1.0, -p.y) : f == 4 ? vec3(p.x, -p.y, 1.0) : vec3(-p.x, -p.y, -1.0); }
float hgt(vec3 d) { return at(d, panel(d)).h + valveH(acos(clamp(dot(d, valveAt()), -1.0, 1.0))); }

void main() {
    vec3 d = normalize(dirOf(gl_FragCoord.xy / pc.k.y * 2.0 - 1.0)); int id = panel(d); At a = at(d, id); vec3 c = center(id); float va = acos(clamp(dot(d, valveAt()), -1.0, 1.0)), h = a.h + valveH(va);
    // the print. On a hexagon: three arms that reach for the other hexagons, cut out by circles round the three pentagons, a thin white line along each
    float ink = 0.0; const float aa = 0.0016;
    if (id >= 12) {
        float n = 9.0; for (int i = 0; i < 12; i++) n = min(n, acos(clamp(dot(d, center(i)), -1.0, 1.0)));
        float wob = (noise(d * 160.0) - 0.5) * 0.0016; n += wob; ink = smoothstep(0.478 - aa, 0.478 + aa, n); ink *= 1.0 - smoothstep(0.511 - aa, 0.511 + aa, n) * (1.0 - smoothstep(0.525 - aa, 0.525 + aa, n)); ink *= smoothstep(0.036 - aa, 0.036 + aa, a.seam + wob);
    } else {
        vec3 nb = vec3(0.0); float m = -1.0; for (int i = 12; i < 32; i++) { float v = dot(c, center(i)); if (v > m + 1e-3) { m = v; nb = center(i); } }
        vec3 up = -normalize(nb - c * dot(nb, c)), rt = cross(up, c); vec2 p = vec2(dot(d, rt), dot(d, up)) / dot(d, c); int row = id % 4; if (row < 3) { vec2 q = vec2(p.x / 0.50 + 0.5, 0.5 - p.y / 0.25); if (all(greaterThan(q, vec2(0.01))) && all(lessThan(q, vec2(0.99)))) ink = smoothstep(0.35, 0.65, textureLod(texPrint, vec2(q.x, (q.y + float(row)) / 4.0), 0.0).r); }
    }
    ink *= 1.0 - 0.35 * smoothstep(0.80, 0.92, noise(d * 60.0)) * a.crease;      // worn thin on a few creases
    vec3 col = vec3(0.80, 0.785, 0.735) * (0.95 + 0.08 * noise(d * 5.0)) * (1.0 - 0.10 * a.crease); col = mix(col, vec3(0.60, 0.49, 0.31), 0.55 * (1.0 - smoothstep(0.004, 0.030, a.soft)));      // yellowed by the seams
    float stitch = (1.0 - smoothstep(0.0030, 0.0055, a.seam)) * smoothstep(0.25, 0.5, 0.5 + 0.5 * cos(a.along * 6.2831853 / 0.018)); col = mix(col, vec3(0.70, 0.56, 0.33), stitch);
    float rough = mix(0.37, 0.52, a.crease) + 0.07 * (noise(d * 24.0) - 0.5); col = mix(col, vec3(0.012, 0.013, 0.019), ink); rough = mix(rough, 0.27 + 0.12 * a.crease, ink); rough = mix(rough, 0.80, 1.0 - smoothstep(0.004, 0.012, a.seam));
    float rubber = 1.0 - smoothstep(0.019, 0.021, va); col = mix(col, vec3(0.020), rubber); rough = mix(rough, 0.6, rubber);
    float ao = mix(0.30, 1.0, smoothstep(-0.004, 0.055, a.soft)) * (1.0 - 0.22 * a.crease) * mix(1.0, 0.3, 1.0 - smoothstep(0.008, 0.014, va));
    // the normal from the height next door
    vec3 t = normalize(cross(d, abs(d.y) < 0.9 ? vec3(0, 1, 0) : vec3(1, 0, 0))), b = cross(d, t); float e = 1.6 / pc.k.y; float dx = hgt(normalize(d + t * e)) - hgt(normalize(d - t * e)), dy = hgt(normalize(d + b * e)) - hgt(normalize(d - b * e)); vec3 n = normalize(d - (t * dx + b * dy) / (2.0 * e));
    oCol = vec4(col, ao); oNrm = vec4(n * 0.5 + 0.5, rough); oHgt = clamp(0.5 + h * 10.0, 0.0, 1.0);
}
