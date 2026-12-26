#version 450
// Everything looks printed: flat inks, and shade is a second ink laid over them as a dot screen.
layout(push_constant) uniform PC { mat4 vp; vec4 cam; vec4 fog; vec4 ink; vec4 res; } U;
layout(location = 0) in vec3 vCol;
layout(location = 1) in vec2 vUv;
layout(location = 2) in vec3 vNrm;
layout(location = 3) in vec3 vWorld;
layout(location = 4) flat in int vMat;
layout(location = 0) out vec4 o;

float hash(vec2 p) { vec3 q = fract(vec3(p.xyx) * 0.1031); q += dot(q, q.yzx + 33.33); return fract((q.x + q.y) * q.z); }
float noise(vec2 p) { vec2 i = floor(p), f = fract(p); f = f * f * (3.0 - 2.0 * f); return mix(mix(hash(i), hash(i + vec2(1, 0)), f.x), mix(hash(i + vec2(0, 1)), hash(i + vec2(1, 1)), f.x), f.y); }
float screenDots(float tone, float turn) {      // how much ink of the dot screen lands on this pixel for a tone from 0 to 1
    float cell = max(U.res.y / 190.0, 3.5), c = cos(turn), s = sin(turn); vec2 q = mat2(c, -s, s, c) * gl_FragCoord.xy / cell * 6.2832;
    float v = 0.5 + 0.25 * (cos(q.x) + cos(q.y)), w = 1.3 / cell; return clamp((v - (1.0 - tone)) / w + 0.5, 0.0, 1.0) * step(0.02, tone);
}
float band(float x, float period, float width) { float f = abs(fract(x / period + 0.5) - 0.5) * period, w = fwidth(x) + 1e-4; return clamp((width - f) / w + 0.5, 0.0, 1.0) * clamp(period / w * 0.35 - 0.3, 0.0, 1.0); }

void main() {
    vec3 c = vCol, n = normalize(vNrm), d = vWorld - U.cam.xyz; float dist = length(d); d /= dist;
    float grain = 1.0 - 0.06 * hash(floor(gl_FragCoord.xy * 0.7)) - 0.05 * noise(gl_FragCoord.xy * 0.03);
    if (vMat == 8) {                     // sky: the paper, with the sky ink fading in upwards, and clouds left blank
        float t = smoothstep(0.0, 0.75, d.y) * 0.8; vec2 p = d.xz / (abs(d.y) + 0.18);
        float k = noise(p * 1.6 + U.cam.w * 0.01) * 0.6 + noise(p * 4.1) * 0.3 + noise(p * 9.0) * 0.1; t *= 1.0 - smoothstep(0.52, 0.62, k) * U.res.z;
        t = max(t, smoothstep(0.0, -0.8, d.y) * 0.6); o = vec4(mix(U.fog.rgb, c, screenDots(t, 0.3)) * grain, 1.0); return;
    }
    if (vMat == 3) { o = vec4(c * grain, 1.0); return; }      // plain ink
    if (vMat == 4) { if (screenDots(vUv.x, 0.785) < 0.5) discard; o = vec4(c * grain, 1.0); return; }      // see-through ink: only its dots
    float tone = 0.62 - 0.75 * dot(n, normalize(vec3(0.42, 0.80, 0.30)));
    if (vMat == 1) {                     // road. uv: meters from the middle, meters along
        float x = abs(vUv.x), a = vUv.y + x * 0.9; c = mix(c, U.ink.rgb, 0.16 * band(vUv.y, 6.0, 0.25)); c = mix(c, vec3(0.97, 0.94, 0.86), 0.55 * band(a, 24.0, 0.9) * step(x, 4.0)); tone = 0.06 + 0.10 * noise(vWorld.xz * 0.12);
    } else if (vMat == 2) {              // tunnel
        float r = band(vUv.y, 12.0, 0.8), h = step(0.5, fract(vUv.y / 24.0)); c = mix(c, c * vec3(0.80, 0.74, 0.86), h); c = mix(c, vec3(0.99, 0.95, 0.86), r); c = mix(c, U.ink.rgb, 0.35 * band(vUv.x, 0.25, 0.012)); tone = 0.42 - 0.5 * dot(n, normalize(vec3(0.42, 0.80, 0.30)));
    } else if (vMat == 5) {              // sea: rows of short strokes that travel
        vec2 p = vWorld.xz; float t = U.cam.w; float row = floor(p.y / 7.0), x = p.x + sin(row * 12.9) * 40.0 + t * (1.5 + fract(row * 0.37)); float y = fract(p.y / 7.0) - 0.5 + 0.12 * sin(x * 0.35);
        float s = step(0.55, noise(vec2(x * 0.09, row * 3.1))) * clamp((0.07 - abs(y)) / (fwidth(p.y) / 7.0 + 1e-4) + 0.5, 0.0, 1.0) * smoothstep(700.0, 200.0, dist); c = mix(c, vec3(0.93, 0.95, 0.92), s * 0.8); tone = 0.12 + 0.30 * smoothstep(0.35, 0.7, noise(p * 0.02 + t * 0.03));
    } else if (vMat == 6) {              // ground
        vec2 p = vWorld.xz; tone = 0.10 + 0.34 * smoothstep(0.45, 0.62, noise(p * 0.035) * 0.7 + noise(p * 0.12) * 0.3);
    } else if (vMat == 7) {              // barber stripes
        c = mix(c, vec3(0.97, 0.94, 0.86), step(0.5, fract(vUv.x + vUv.y)));
    }
    c = mix(c, c * U.ink.rgb, screenDots(clamp(tone, 0.0, 0.95), 0.785) * 0.8);
    float f = 1.0 - exp(-pow(dist * U.fog.a, 1.6)); o = vec4(mix(c, U.fog.rgb, f) * grain, 1.0);
}
