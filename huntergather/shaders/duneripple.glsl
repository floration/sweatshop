// The ripples in the sand of the desert. They run along with the crests of the dunes, because they are counted with the same two waves the dunes are made of
// (dunes() in src\desertland.h): on a side that belongs to the one family they follow that one, where the two meet they fade out. Low and soft, none at all on
// the steep sides, where the sand runs down smooth, and large patches have hardly any.
void duneWave(vec2 p, vec2 k, float ph, float amp, inout float a, inout vec2 g) { vec2 w = k * (6.2831853 / 800.0); float x = dot(w, p) + ph; a += amp * sin(x); g += amp * cos(x) * w; }
// one family: how high (x) and how steep (yz) its ripples are. The number of ripples doubles where the dunes stretch, so they are always about as wide
vec3 rippleTrain(float a, vec2 g, float wob) {
    float l = clamp(log2(1.25 / max(length(g), 1e-4)), 2.0, 11.0), f = floor(l), m = smoothstep(0.30, 0.70, l - f), n = exp2(f); float t0 = 6.2831853 * fract(a * n) + wob, t1 = 6.2831853 * fract(a * n * 2.0) + wob * 1.3 + 2.0;
    return vec3(cos(t0) + 0.16 * cos(2.0 * t0 - 0.7), -(sin(t0) + 0.32 * sin(2.0 * t0 - 0.7)) * 6.2831853 * n * g) * (1.0 - m) + vec3(cos(t1) + 0.16 * cos(2.0 * t1 - 0.7), -(sin(t1) + 0.32 * sin(2.0 * t1 - 0.7)) * 12.5663706 * n * g) * m;
}
// p: meters from the middle of the desert, W: the same without the jump at the edge, n: which way the dune looks there. xy: how steep, z: how high, -1 to 1
vec3 duneRipples(vec2 p, vec2 W, vec3 n) {
    float flat_ = smoothstep(0.875, 0.935, n.y); if (flat_ <= 0.0) return vec3(0);
    float a = (11.0 * p.x + 4.0 * p.y) / 800.0, b = (-4.0 * p.x + 9.0 * p.y) / 800.0; vec2 ga = vec2(11.0, 4.0) / 800.0, gb = vec2(-4.0, 9.0) / 800.0;
    duneWave(p, vec2(-1, 3), 0.4, 0.33, a, ga); duneWave(p, vec2(-2, 5), 1.9, 0.19, a, ga); duneWave(p, vec2(-3, 8), 5.1, 0.085, a, ga); duneWave(p, vec2(2, 1), 2.6, 0.30, b, gb); duneWave(p, vec2(5, 2), 0.9, 0.17, b, gb); duneWave(p, vec2(7, 3), 3.3, 0.08, b, gb);
    vec2 s = n.xz / max(n.y, 0.2); float wa = dot(s, normalize(ga)), wb = dot(s, normalize(gb)), m = smoothstep(0.35, 0.65, wb * wb / (wa * wa + wb * wb + 0.006)), wob = (vn(mat2(0.283, 0.131, -0.131, 0.283) * W) - 0.5) * 4.0 + (vn(mat2(0.071, -0.097, 0.097, 0.071) * W + 9.0) - 0.5) * 8.0;      // turned, or one sees the squares of the noise
    vec3 r = rippleTrain(a, ga, wob) * (1.0 - m) + (m > 0.0 ? rippleTrain(b, gb, wob) * m : vec3(0)); return r.yzx * flat_ * mix(0.10, 1.0, smoothstep(0.35, 0.72, vn(W * 0.055 + 17.0) * 0.75 + 0.25 * vn(W * 0.21)));
}
