// one card of foliage: seven leaves round a twig. uv -1..1, px = size of a pixel in uv. Returns how much of the pixel is covered
float leafCard(vec2 uv, float seed, float px) {
    float d = 9.0;
    for (int i = 0; i < 7; i++) {
        float a = float(i) * 0.8976 + seed * 6.28, r = i == 0 ? 0.10 : 0.52 + 0.10 * sin(seed * 40.0 + float(i) * 2.1); vec2 t = vec2(cos(a), sin(a)), q = uv - t * r;
        q = vec2(dot(q, t), dot(q, vec2(-t.y, t.x))); q.x *= 0.62; float w = 0.215 - 0.20 * max(q.x, 0.0); d = min(d, length(q) - w);
    }
    return mix(clamp(0.5 - d / max(px, 1e-4), 0.0, 1.0), 0.62, smoothstep(0.35, 0.9, px));
}
