#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
// a night sky over the bowl: deep blue at the top, the haze lit orange-white by the light towers near the horizon
layout(location=0) in vec2 ndc; layout(location=0) out vec4 o;
void main() {
    vec3 d = normalize(v.fwd.xyz + v.right.xyz*ndc.x*v.right.w - v.up.xyz*ndc.y*v.up.w);
    vec3 c = skyCol(d);
    float h = max(d.y, 0.0);
    // glow of the stadium lights in the haze
    c += vec3(1.0,0.75,0.45) * 0.16 * exp(-h*6.0);
    // stars
    vec2 sp = vec2(atan(d.x, d.z), asin(clamp(d.y,-1.0,1.0))) * 160.0; ivec2 si = ivec2(floor(sp)); float s = hash(ivec3(si, 11));
    vec2 sf = fract(sp) - 0.5; float st = step(0.9965, s) * smoothstep(0.35, 0.0, length(sf)) * smoothstep(0.08, 0.4, h);
    c += vec3(0.8,0.85,1.0) * st * (0.6 + 0.4*sin(v.cam.w*3.0 + s*90.0)) * 1.4;
    // a thin moon
    vec3 md = normalize(vec3(-0.5, 0.42, 0.75)); float mm = dot(d, md); c += vec3(1.0,0.97,0.9) * smoothstep(0.99955, 0.9997, mm) * 3.0 + vec3(0.4,0.45,0.6) * pow(max(mm,0.0), 800.0) * 0.4;
    // drifting cloud wisps
    float cl = fbm(d.xz/(d.y + 0.15)*1.6 + vec2(v.cam.w*0.01, 0.0)); c = mix(c, v.skyHor.rgb*0.9 + vec3(0.06,0.05,0.04), smoothstep(0.55, 0.85, cl) * 0.35 * smoothstep(0.02, 0.25, h));
    o = vec4(c, 1);
}
