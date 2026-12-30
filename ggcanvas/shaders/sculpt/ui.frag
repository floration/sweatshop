#version 460
#extension GL_GOOGLE_include_directive : enable
layout(binding = 22) uniform sampler2D font; layout(binding = 23) uniform sampler2D pics;
layout(location = 0) in vec2 vu; layout(location = 1) in vec4 vc; layout(location = 2) flat in vec4 vb;
layout(location = 0) out vec4 o;
layout(push_constant) uniform PC { vec4 a; } pc; // size of the screen, size of the interface
#include "../slab.glsl"
// A negative vb.x is no box: -1 a letter, -2 a picture of the Examples page, -3 the field of colors for the hue in vb.y, -4 the row of hues
vec3 hue(float h) { return clamp(abs(fract(h + vec3(0, 2, 1) / 3.0) * 6.0 - 3.0) - 1.0, 0.0, 1.0); }
void main() {
    if (vb.x < -3.5) { o = vec4(hue(vu.x), 1); return; }
    if (vb.x < -2.5) { o = vec4(mix(vec3(1), hue(vb.y), vu.x) * (1.0 - vu.y), 1); return; }
    if (vb.x < -1.5) { o = vec4(textureLod(pics, vu, 0.0).rgb, vc.a); return; }
    if (vb.x < 0.0) { o = vec4(vc.rgb, vc.a * textureLod(font, vu, 0.0).r); return; }
    o = slab();
}
