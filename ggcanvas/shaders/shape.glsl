// shape.glsl - footprint of each brush in its own frame: x across the hairs, y along the stroke, 1 = brush radius.
// Returns how firmly the hairs press here (0 = no contact, 1 = middle of the brush).
// Up to T_STIPPLER they have hairs, up to T_FINGER they carry paint, from T_SPRAY on they never touch the surface. Same order as paint.h.
const int T_ROUND = 0, T_FLAT = 1, T_FILBERT = 2, T_FAN = 3, T_RIGGER = 4, T_MOP = 5, T_ANGLED = 6, T_HAKE = 7, T_STIPPLER = 8, T_KNIFE = 9, T_COMB = 10, T_SQUEEGEE = 11, T_ROLLER = 12, T_SPONGE = 13, T_FINGER = 14, T_RAG = 15, T_PASTEL = 16, T_SPRAY = 17, T_DRYER = 18, T_TUBE = 19, T_AIRBRUSH = 20, T_SPATTER = 21;
// From here on they are handled by craft.comp and warp.comp
const int T_PENCIL = 22, T_CHARCOAL = 23, T_CRAYON = 24, T_OILSTICK = 25, T_NIB = 26, T_MASK = 27, T_TAPE = 28, T_STENCIL = 29, T_PEEL = 30, T_SALT = 31, T_ALCOHOL = 32, T_POUR = 33, T_SAND = 34, T_SCRAPER = 35, T_SOLVENT = 36, T_VARNISH = 37, T_LEAF = 38, T_PASTE = 39, T_WAX = 40, T_HEAT = 41, T_STAMP = 42, T_PRESS = 43, T_PRINT = 44, T_FOLD = 45, T_STYLUS = 46;
// The spray can came last, but it belongs to the ones stroke.comp does
const int T_CAN = 47;
bool flatHead(int t) { return t == T_FLAT || t == T_FILBERT || t == T_FAN || t == T_ANGLED || t == T_HAKE; }
float shape(int t, vec2 q, float P) {
    float a = g.br0.y;
    if (t == T_STIPPLER) return 1.0 - pow(dot(q, q), 3.0) / pow(mix(0.8, 1.0, P), 6.0);
    if (t == T_FINGER) return 1.0 - dot(q, q) / pow(mix(0.6, 1.0, sqrt(P)), 2.0);
    if (t == T_PASTEL) return 1.0 - pow(dot(q, q), 2.0);
    if (t == T_ROLLER) { float y = q.y / a; return max(1.0 - pow(abs(q.x), 20.0), 0.0) * max(1.0 - y * y, 0.0); }
    if (t == T_COMB || t == T_SQUEEGEE) {
        float y = q.y / a, s = max(1.0 - pow(abs(q.x), 20.0), 0.0) * max(1.0 - y * y, 0.0); if (t == T_SQUEEGEE) return s;
        // teeth about 1.4 mm apart, half as wide as the gaps between them are open
        float n = clamp(round(2.0 * g.br0.x / Z / 7.0), 3.0, 40.0), f = abs(fract((q.x * 0.5 + 0.5) * n) - 0.5); return s * (1.0 - smoothstep(0.17, 0.27, f));
    }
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
    vec2 q = u / g.br0.w; if (flatHead(t)) q.y *= 0.25;
    float n = vnoise(q + 60.0) * 0.6 + vnoise(q * 2.3 + 117.0) * 0.4; n = clamp((n - 0.5) * 2.1 + 0.5, 0.0, 1.0);
    if (t == T_FAN) n = mix(n, smoothstep(0.25, 0.6, vnoise(vec2(u.x / g.br0.w * 0.28 + 5.0, 3.0))) * 0.2 + 0.8, 1.0 - smoothstep(0.35, 0.6, vnoise(vec2(u.x / g.br0.w * 0.4 + 5.0, 3.0))));
    return n;
}
