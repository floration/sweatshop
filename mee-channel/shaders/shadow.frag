#version 460
#include "common.glsl"
layout(location = 0) in vec2 uv;
void main() { if (pc.a.y > 0.5 && texture(atlas, uv).a < 0.45) discard; }
