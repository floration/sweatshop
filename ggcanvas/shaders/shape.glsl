// shape.glsl - footprint of each brush in its own frame: x across the hairs, y along the stroke, 1 = brush radius.
// Returns how firmly the hairs press here (0 = no contact, 1 = middle of the brush).
const int T_ROUND = 0, T_FLAT = 1, T_FILBERT = 2, T_FAN = 3, T_RIGGER = 4, T_MOP = 5, T_KNIFE = 6, T_SPONGE = 7, T_RAG = 8, T_SPRAY = 9, T_DRYER = 10, T_TUBE = 11;
float shape(int t, vec2 q, float P) {
    float a = g.br0.y;
    if (t == T_ROUND) return 1.0 - dot(q, q) / pow(mix(0.2, 1.0, pow(P, 0.8)), 2.0);
    if (t == T_RIGGER) return 1.0 - dot(q, q) / pow(mix(0.45, 1.0, P), 2.0);
    if (t == T_MOP) return 1.0 - dot(q, q) / pow(mix(0.5, 1.0, sqrt(P)), 2.0);
    if (t == T_RAG) return 1.0 - dot(q, q) / 0.95 + 0.25 * (vnoise(q * 5.0) - 0.5);
    if (t == T_SPONGE) return 1.0 - dot(q, q) / pow(mix(0.7, 1.0, P), 2.0) + 0.5 * (vnoise(q * 4.0 + 9.0) - 0.5);
    if (t == T_FAN) { q.y += 0.3 * q.x * q.x - 0.1; float y = q.y / (a * mix(0.5, 1.0, P)); return max(1.0 - pow(abs(q.x), 8.0), 0.0) * max(1.0 - y * y, 0.0); }
    float y = q.y / (a * mix(0.4, 1.0, P));
    if (t == T_FILBERT) { float x = q.x / mix(0.75, 1.0, P); return 1.0 - pow(abs(x), 3.0) - y * y; }
    if (t == T_KNIFE) return 1.0 - pow(abs(q.x), 7.0) - y * y;
    return max(1.0 - pow(abs(q.x), 14.0), 0.0) * max(1.0 - y * y, 0.0);
}
float bristle(int t, vec2 u) {
    vec2 q = u / g.br0.w; if (t == T_FLAT || t == T_FILBERT || t == T_FAN) q.y *= 0.25;
    float n = vnoise(q + 60.0) * 0.6 + vnoise(q * 2.3 + 117.0) * 0.4; n = clamp((n - 0.5) * 2.1 + 0.5, 0.0, 1.0);
    if (t == T_FAN) n = mix(n, smoothstep(0.25, 0.6, vnoise(vec2(u.x / g.br0.w * 0.28 + 5.0, 3.0))) * 0.2 + 0.8, 1.0 - smoothstep(0.35, 0.6, vnoise(vec2(u.x / g.br0.w * 0.4 + 5.0, 3.0))));
    return n;
}
