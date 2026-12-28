#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
// Sprites. The enemies: quads built on the CPU, positions relative to the eye; uvt: across, down (0..1), which picture. Your gun: positions already on the screen (-1..1),
// uvt: across, down in its own pixels, where its picture starts. col.a says whose palette: 0 the enemies', 1.. the guns'
layout(location=0) in vec3 rel; layout(location=1) in vec3 uvt; layout(location=2) in vec4 col;
layout(location=0) out vec2 uv; layout(location=1) flat out vec4 c; layout(location=2) out vec3 r; layout(location=3) flat out float pic;
void main() { uv = uvt.xy; pic = uvt.z; c = col; r = rel; gl_Position = col.a > 0.5 ? vec4(rel.xy, 0.0, 1.0) : proj(rel); }
