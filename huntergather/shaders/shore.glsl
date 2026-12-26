// Where the water meets the land. The ground and the water both ask this for the same place, so what is painted on the sand runs on under the
// water without a line in between. d: how deep it is there, below zero on dry land.
// x: foam, y: a thin film of water on the sand, z: how wet the sand is
vec3 shore(vec2 p, float d) {
    float t = u.cam.w, w = max(fwidth(d) * 1.5, 0.014); vec2 r = ripple(p);
    float breath = 0.026 * sin(t * 0.62 + 2.4 * sin(p.x * 0.19 + p.y * 0.13) + 0.8 * sin(p.y * 0.41 - p.x * 0.23)), e = d + breath + (vn(p * 0.9 + 3.0) - 0.5) * 0.045 + (vn(p * 3.1) - 0.5) * 0.018 + r.x * 0.008;      // slowly up the beach and back, never as a straight line
    float bub = texture(fx, vec3(p * 0.62 + r * 0.05 + vec2(t * 0.010, 0.0), 1.0)).b, lace = 0.25 + 0.75 * smoothstep(0.05, 0.85, bub), front = smoothstep(-w, w + 0.012, e), foam = front * (1.0 - smoothstep(0.0, 0.130, e)) * mix(lace, 1.0, 0.65 * (1.0 - smoothstep(0.0, 0.05, e))) * 0.80;
    float row = fract(t * 0.10 + 0.5 * sin(p.x * 0.17 + p.y * 0.14)), at_ = mix(0.44, 0.09, row), k = (e - at_) / (0.035 + w); foam = max(foam, exp(-k * k) * (0.25 + 0.75 * lace) * 0.42 * smoothstep(0.0, 0.35, row) * smoothstep(1.0, 0.7, row));      // a small wave on its way in
    return vec3(foam, smoothstep(-w, 0.05 + w, e), smoothstep(-0.20, -0.015, e));
}
