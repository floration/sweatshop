// The puddles of the swamp, after the water of the early PlayStation 2 dungeon crawlers: a coarse net of points that goes up and down, with rings that run through it.
// The same sums are in src\swamp.inc, which lets the logs float on them.
// u.pool[0]: ripple radius, amplitude, damping, surface distortion   [1]: reflection, refraction, wave height, muddiness   [2]: highlights, level of the water, its own time (runs faster with the wave speed), how many rings   [3]: how many bodies
const vec2 WAVE_D[5] = vec2[5](vec2(0.86, 0.51), vec2(-0.42, 0.91), vec2(0.24, -0.97), vec2(-0.95, -0.31), vec2(0.62, 0.78));
const vec3 WAVE_K[5] = vec3[5](vec3(1.1, 1.0, 0.0150), vec3(1.9, 1.45, 0.0105), vec3(3.3, 2.1, 0.0062), vec3(5.2, 2.9, 0.0034), vec3(8.3, 3.9, 0.0019));      // waves per meter, how fast, how high
const float RUN = 1.15, RING = 10.5, MOST = 0.12;      // rings: meters a second, how tight, and the water never rises further than this
// height above the level, g: how steep. deep: of the water here, shallow water stays calmer
float swampWave(vec2 p, float deep, out vec2 g) {
    float t = u.pool[2].z, h = 0.0; g = vec2(0); float calm = smoothstep(0.0, 0.13, deep) * u.pool[1].z;
    for (int i = 0; i < 5; i++) { float a = dot(WAVE_D[i], p) * WAVE_K[i].x + t * WAVE_K[i].y + float(i) * 1.7; h += sin(a) * WAVE_K[i].z * calm; g += WAVE_D[i] * (cos(a) * WAVE_K[i].x * WAVE_K[i].z * calm); }
    // every ring is a damped wave of its own; where they meet they simply add up, so they pass through each other
    float s = 0.0, R = u.pool[0].x, edge = 0.30 + 0.70 * smoothstep(0.0, 0.09, deep); vec2 sg = vec2(0);
    for (int i = 0; i < int(u.pool[2].w); i++) {
        vec4 q = u.rip[i]; vec2 d = p - q.xy; float l = sqrt(dot(d, d) + 0.02), x = RUN * q.z - l; if (x < -0.55 || l > R) continue;
        float k = RING / (1.0 + 0.22 * q.z), e = x < 0.0 ? exp(-x * x * 14.0) : exp(-x * 1.5), a = q.w * 0.046 * exp(-u.pool[0].z * q.z) / sqrt(0.35 + l) * (1.0 - smoothstep(R * 0.55, R, l)) * smoothstep(0.0, 0.10, q.z), de = x < 0.0 ? -28.0 * x : -1.5;
        s += a * e * sin(k * x); sg -= d / l * (a * e * (k * cos(k * x) + de * sin(k * x)));
    }
    // the water piles up around whatever stands or moves in it
    for (int i = 0; i < int(u.pool[3].x); i++) { vec4 q = u.body[i]; vec2 d = p - q.xy; float l = length(d) + 0.001, x = (l - q.z) / 0.13; if (x > 3.0) continue; float a = q.w * 0.020 * exp(-x * x); s += a; sg += d / l * (a * -2.0 * x / 0.13); }
    s *= u.pool[0].y * edge; sg *= u.pool[0].y * edge; float w = tanh(s / MOST); h += MOST * w; g += sg * (1.0 - w * w); return h;
}
