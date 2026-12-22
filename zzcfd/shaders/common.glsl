// Shared by every 3D shader. One View per portal the frame looks through.
struct View {
    mat4 vp;
    vec4 cam;       // xyz, time
    vec4 fog;       // rgb, density
    vec4 lamp;      // xyz of the lantern in this view's space, w = intensity
    vec4 lampCol;   // rgb, w = multiplier on the baked light (flicker)
    vec4 clip;      // plane of the doorway this view looks out of
    vec4 pc;        // doorway: bottom centre, w = half width
    vec4 pr;        // doorway: right axis, w = height
    vec4 misc;      // x lantern on, y fear, z sky kind, w how far open the doorway is (<0: not looking through one)
    vec4 right, up, fwd;
};
layout(set = 0, binding = 0, std430) readonly buffer VB { View views[]; };
layout(set = 0, binding = 1, std430) readonly buffer OB { uint occ[]; };
layout(push_constant) uniform PC { uint view; uint flag; float f0, f1; vec4 p; } pc;

float hash21(vec2 p) { p = fract(p * vec2(123.34, 345.45)); p += dot(p, p + 34.345); return fract(p.x * p.y); }
float hash31(vec3 p) { p = fract(p * vec3(0.1031, 0.11369, 0.13787)); p += dot(p, p.yzx + 19.19); return fract((p.x + p.y) * p.z); }
float vnoise(vec2 p) {
    vec2 i = floor(p), f = fract(p); f = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash21(i), hash21(i + vec2(1, 0)), f.x), mix(hash21(i + vec2(0, 1)), hash21(i + vec2(1, 1)), f.x), f.y);
}
float vnoise3(vec3 p) {
    vec3 i = floor(p), f = fract(p); f = f * f * (3.0 - 2.0 * f);
    float a = mix(mix(hash31(i), hash31(i + vec3(1, 0, 0)), f.x), mix(hash31(i + vec3(0, 1, 0)), hash31(i + vec3(1, 1, 0)), f.x), f.y);
    float b = mix(mix(hash31(i + vec3(0, 0, 1)), hash31(i + vec3(1, 0, 1)), f.x), mix(hash31(i + vec3(0, 1, 1)), hash31(i + vec3(1, 1, 1)), f.x), f.y);
    return mix(a, b, f.z);
}
