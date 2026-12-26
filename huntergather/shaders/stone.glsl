// A flat river stone seen from above, for the interface. The perfect one is polished and has one clean ring of quartz, the ordinary one is lumpy and dull. y up, about 1 wide to each side.
float grit(vec2 p) { vec2 i = floor(p), f = fract(p); f = f * f * (3.0 - 2.0 * f); vec4 h = fract(sin(vec4(dot(i, vec2(127.1, 311.7)), dot(i + vec2(1, 0), vec2(127.1, 311.7)), dot(i + vec2(0, 1), vec2(127.1, 311.7)), dot(i + 1.0, vec2(127.1, 311.7)))) * 43758.55); return mix(mix(h.x, h.y, f.x), mix(h.z, h.w, f.x), f.y); }
vec4 riverStone(vec2 uv, float turn, float perfect) {
    vec2 p = turned(uv, turn); float a = atan(p.y, p.x), lump = (1.0 - perfect) * (0.050 * sin(a * 3.0 + 1.0) + 0.028 * sin(a * 5.0 + 0.4)); vec2 s = vec2(1.0, 0.80) * (1.0 + lump), q = p / s; float l = length(q), w = max(fwidth(length(uv)), 0.002) * 1.2;
    float in_ = clamp(0.5 - (l - 0.98) / w, 0.0, 1.0), e = min(l, 0.985); vec3 n = normalize(vec3(q / s * pow(e, 1.6) * 1.05, sqrt(max(1.0 - pow(e, 2.6), 0.0)) + 0.10));      // flat in the middle, round at the edge
    float g = grit(p * 9.0 + 3.0) * 0.6 + grit(p * 21.0) * 0.4; n = normalize(n + vec3(grit(p * 6.0) - 0.5, grit(p * 6.0 + 17.0) - 0.5, 0.0) * 0.30 * (1.0 - perfect)); n.xy = turned(n.xy, -turn);
    vec3 alb = mix(vec3(0.42, 0.40, 0.35) * (0.72 + 0.56 * g), vec3(0.13, 0.25, 0.34) * (0.92 + 0.16 * g), perfect); float v = abs(q.x + 0.30 * q.y * q.y - 0.34); alb = mix(alb, vec3(0.93, 0.92, 0.86), perfect * smoothstep(0.085 + w, 0.085 - w, v));
    v = abs(q.y - 0.28 * q.x + 0.15 + 0.05 * sin(q.x * 7.0)); alb = mix(alb, vec3(0.80, 0.77, 0.68), (1.0 - perfect) * 0.8 * smoothstep(0.050 + w, 0.030, v));
    vec3 L = normalize(vec3(-0.45, 0.65, 0.75)), H = normalize(L + vec3(0, 0, 1)); float d = clamp((dot(n, L) + 0.2) / 1.2, 0.0, 1.0); vec3 c = alb * (d * vec3(1.15, 1.10, 1.0) + (0.32 + 0.16 * n.y) * vec3(0.85, 0.95, 1.10));
    float k = max(dot(n, H), 0.0); c += perfect * (0.55 * pow(k, 70.0) + 0.16 * pow(k, 9.0)) + (1.0 - perfect) * 0.05 * pow(k, 8.0); c += mix(0.05, 0.22, perfect) * pow(1.0 - n.z, 3.0) * vec3(0.7, 0.9, 1.0);
    float sh = 0.38 * smoothstep(0.24, -0.10, length((uv - vec2(0.02, -0.12)) / vec2(1.0, mix(1.0, 0.86, abs(cos(turn))))) - 0.98), all = in_ + sh * (1.0 - in_); return vec4((pow(clamp(c, 0.0, 1.0), vec3(1.0 / 2.2)) * in_ + vec3(0.05, 0.14, 0.18) * sh * (1.0 - in_)) / max(all, 0.001), all);
}
