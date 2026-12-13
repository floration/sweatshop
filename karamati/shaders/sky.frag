#version 450
// right/up/fwd: camera axes, .w of right/up = tan of the half field of view, fwd.w = time.
layout(push_constant) uniform PC { vec4 right; vec4 up; vec4 fwd; vec4 top; vec4 hor; vec4 sun; } pc;
layout(location = 0) in vec2 vNdc;
layout(location = 0) out vec4 outC;
void main() {
    vec3 d = normalize(pc.fwd.xyz + pc.right.xyz * vNdc.x * pc.right.w - pc.up.xyz * vNdc.y * pc.up.w);
    float t = pc.fwd.w;
    float h = clamp(d.y, 0.0, 1.0);
    vec3 c = mix(pc.hor.rgb, pc.top.rgb, pow(h, 0.6));
    // a slow sunburst, the sun itself, then big soft polka dots drifting across the top of the sky
    vec3 sd = normalize(pc.sun.xyz);
    float a = atan(dot(d, normalize(cross(sd, vec3(0, 1, 0)))), dot(d, vec3(0, 1, 0) - sd * sd.y));
    float sdot = max(dot(d, sd), 0.0);
    float rays = smoothstep(-0.2, 0.2, sin(a * 14.0 + t * 0.15)) * 0.06 * pow(sdot, 3.0);
    c += rays * vec3(1.0, 0.95, 0.7);
    float sunDisk = smoothstep(0.9975, 0.9985, sdot);
    float glow = pow(sdot, 40.0) * 0.35;
    c = mix(c, vec3(1.0, 0.97, 0.75), sunDisk);
    c += glow * vec3(1.0, 0.85, 0.6);
    vec2 sp = vec2(atan(d.x, d.z) * 4.0 + t * 0.02, d.y * 9.0);
    vec2 cell = fract(sp) - 0.5;
    float pd = 1.0 - smoothstep(0.1, 0.13, length(cell));
    c = mix(c, c * 1.06 + vec3(0.03), pd * smoothstep(0.15, 0.5, d.y) * 0.6);
    if (d.y < 0.0) c = pc.hor.rgb;
    outC = vec4(c, 1.0);
}
