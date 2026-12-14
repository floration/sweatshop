#version 450
// right/up/fwd: camera axes, .w of right/up = tan of the half field of view, fwd.w = time.
// A gradient, a slow sunburst, puffy toon clouds drifting on a plane above, and two rows of pastel hills on the horizon.
layout(push_constant) uniform PC { vec4 right; vec4 up; vec4 fwd; vec4 top; vec4 hor; vec4 sun; } pc;
layout(location = 0) in vec2 vNdc;
layout(location = 0) out vec4 outC;
float hash(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }
float vnoise(vec2 p) { vec2 i = floor(p), f = fract(p); f = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash(i), hash(i + vec2(1, 0)), f.x), mix(hash(i + vec2(0, 1)), hash(i + vec2(1, 1)), f.x), f.y); }
float fbm(vec2 p) { float s = 0.0, a = 0.5; for (int i = 0; i < 5; i++) { s += a * vnoise(p); p = p * 2.03 + vec2(1.7, 9.2); a *= 0.5; } return s; }
float aa(float e, float x) { float w = fwidth(x) + 1e-5; return smoothstep(e - w, e + w, x); }
void main() {
    vec3 d = normalize(pc.fwd.xyz + pc.right.xyz * vNdc.x * pc.right.w - pc.up.xyz * vNdc.y * pc.up.w);
    float t = pc.fwd.w;
    float h = clamp(d.y, 0.0, 1.0);
    vec3 hor = pc.hor.rgb, top = pc.top.rgb;
    vec3 c = mix(hor, top, pow(h, 0.55));
    vec3 sd = normalize(pc.sun.xyz);
    float a = atan(dot(d, normalize(cross(sd, vec3(0, 1, 0)))), dot(d, vec3(0, 1, 0) - sd * sd.y));
    float sdot = max(dot(d, sd), 0.0);
    float rays = smoothstep(-0.2, 0.2, sin(a * 14.0 + t * 0.15)) * 0.05 * pow(sdot, 3.0);
    c += rays * vec3(1.0, 0.95, 0.7);
    c = mix(c, vec3(1.0, 0.97, 0.78), smoothstep(0.9975, 0.9985, sdot));
    c += pow(sdot, 40.0) * 0.3 * vec3(1.0, 0.85, 0.6);
    // clouds
    if (d.y > 0.0) {
        vec2 cp = d.xz / (d.y + 0.12) * 1.3 + vec2(t * 0.012, t * 0.005);
        float n = fbm(cp * 0.55);
        float n2 = fbm(cp * 0.55 + vec2(0.06, 0.09));
        float cov = aa(0.56, n) * smoothstep(0.0, 0.1, d.y);
        vec3 shadeC = mix(mix(hor, vec3(0.85, 0.8, 1.0), 0.5), vec3(1.0, 0.99, 1.0), aa(0.6, n2 + 0.05));
        c = mix(c, shadeC, cov * 0.95);
    }
    // hills, far then near
    float az = atan(d.x, d.z);
    float h1 = 0.045 + 0.03 * sin(az * 3.0 + 1.0) + 0.016 * sin(az * 7.0 + 2.0) + 0.008 * sin(az * 17.0);
    float h2 = 0.022 + 0.017 * sin(az * 5.0 + 4.0) + 0.01 * sin(az * 11.0 + 0.5) + 0.004 * sin(az * 29.0);
    vec3 farC = mix(hor, vec3(0.72, 0.7, 0.95), 0.3), nearC = mix(hor, vec3(0.6, 0.78, 0.8), 0.42);
    // the little world curves away, so its edge sits below eye level (sun.w): the hills stand on that edge
    float y = d.y + pc.sun.w;
    c = mix(c, hor, smoothstep(0.0, -0.15, d.y) * 0.5);
    c = mix(c, farC, 1.0 - aa(h1 * 1.6, y));
    c = mix(c, nearC, 1.0 - aa(h2 * 1.4, y));
    float h3 = 0.012 + 0.01 * sin(az * 4.0 + 2.5) + 0.006 * sin(az * 9.0 + 1.0) + 0.003 * sin(az * 23.0);
    vec3 lowC = mix(hor, vec3(0.62, 0.84, 0.72), 0.45);
    c = mix(c, lowC, 1.0 - aa(h3, y));
    c = mix(c, hor, smoothstep(0.03, -0.01, y) * 0.6);
    outC = vec4(c, 1.0);
}
