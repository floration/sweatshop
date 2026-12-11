#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
// a loud party sky: gradient, a spinning sunburst behind everything, drifting polka dots and puffy clouds
layout(location=0) in vec2 ndc; layout(location=0) out vec4 o;
void main() {
    vec3 d = normalize(v.fwd.xyz + v.right.xyz*ndc.x*v.right.w - v.up.xyz*ndc.y*v.up.w); float T = v.cam.w;
    vec3 c = fogCol(d);
    // sunburst rays around the sun direction
    vec3 S = normalize(v.moon.xyz); vec3 sx = normalize(cross(S, vec3(0,1,0))), sy = cross(sx, S);
    float ang = atan(dot(d, sy), dot(d, sx)); float k = dot(d, S);
    float rays = step(0.0, sin(ang*12.0 + v.sky0.w)); c = mix(c, c*1.18 + vec3(0.04), rays * smoothstep(-0.3, 0.6, k) * 0.7);
    c += vec3(1.0,0.95,0.7) * smoothstep(0.985, 0.995, k) * 1.2 + vec3(1.0,0.8,0.5) * pow(max(k,0.0), 40.0) * 0.4;
    // polka dots on a slowly turning sphere
    vec3 q = d * 9.0 + vec3(T*0.15, 0.0, T*0.07); vec3 cell = floor(q); float h = hash(ivec3(cell));
    vec3 f = fract(q) - 0.5; float dot_ = smoothstep(0.2, 0.17, length(f)) * step(0.55, h);
    c = mix(c, c*1.25 + vec3(0.08), dot_ * 0.5 * smoothstep(-0.1, 0.25, d.y));
    // clouds below the horizon line, puffy and white
    if (d.y < 0.12) { vec2 p = d.xz / max(0.18 - d.y, 0.05); float n = vnoise(p*2.0 + vec2(T*0.05, 0.0))*0.6 + vnoise(p*5.0 - vec2(0.0, T*0.07))*0.4;
        float cl = smoothstep(0.5, 0.62, n) * smoothstep(0.12, -0.05, d.y); c = mix(c, vec3(1.0,0.97,1.0)*0.95 + v.sky1.rgb*0.1, cl*0.9); }
    o = vec4(c, 1);
}
