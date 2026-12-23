// stone.glsl - noise for the pastel marble and granite of the interface, and a trace of grain.
// Colors here are as they go to the screen, not linear light.
float sHash(ivec2 p) { uvec2 q = uvec2(p) * uvec2(1597334673u, 3812015801u); uint n = (q.x ^ q.y) * 1597334673u; n ^= n >> 15; n *= 2246822519u; return float(n >> 8) / 16777215.0; }
float sNoise(vec2 p) { ivec2 i = ivec2(floor(p)); vec2 f = fract(p); f = f * f * (3.0 - 2.0 * f); return mix(mix(sHash(i), sHash(i + ivec2(1, 0)), f.x), mix(sHash(i + ivec2(0, 1)), sHash(i + ivec2(1, 1)), f.x), f.y); }
float sFbm(vec2 p) { float v = 0.0, a = 0.5; for (int i = 0; i < 4; i++) { v += a * sNoise(p); p = mat2(1.62, 1.18, -1.18, 1.62) * p + 11.3; a *= 0.5; } return v / 0.9375; }
float grain(vec2 px) { return (sHash(ivec2(px)) + sHash(ivec2(px) + 7919) - 1.0) * 0.016; }
