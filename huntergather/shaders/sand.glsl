// Wind ripples in dry sand: wide soft ridges that wander, fork and run out, never the same twice. They are worked out here and not in the painted
// picture of the sand, so nothing repeats. Two trains of waves that nearly agree are laid over each other; where they disagree a ridge splits
float sandRidge(vec2 p) {
    vec2 q = p + (vec2(vn(p * 0.55 + 11.0), vn(p * 0.55 + 31.0)) - 0.5) * 0.75; float a = dot(q, vec2(0.34, 0.94)) * 19.0 + (vn(p * 1.6 + 7.0) - 0.5) * 1.3, b = a + dot(p, vec2(2.7, -1.6)) + (vn(p * 0.8 + 50.0) - 0.5) * 5.0, m = smoothstep(0.25, 0.75, vn(p * 0.7 + 80.0));
    vec2 z = vec2(cos(a), sin(a)) * (1.0 - m) + vec2(cos(b), sin(b)) * m; float l = length(z); z /= max(l, 1e-4);
    float c = cos(0.45 * z.y) * z.x - sin(0.45 * z.y) * z.y;      // one side is steeper than the other
    return mix(0.30, pow(clamp(0.5 + 0.5 * c, 0.0, 1.0), 1.4), smoothstep(0.0, 0.55, l) * mix(0.35, 1.0, smoothstep(0.25, 0.65, vn(p * 0.38 + 60.0))));
}
// xy: how steep it is, z: how high, 0 to 1
vec3 sandRipples(vec2 p, float px) { float e = max(0.015, px), h = sandRidge(p); return vec3((sandRidge(p + vec2(e, 0)) - h) / e, (sandRidge(p + vec2(0, e)) - h) / e, h); }
