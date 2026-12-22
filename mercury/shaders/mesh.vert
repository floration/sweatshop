#version 460
layout(std430, set = 0, binding = 0) readonly buffer UB { mat4 vp; } u;   // the start of the block in common.glsl
layout(location = 0) in vec3 ip; layout(location = 1) in vec3 in_; layout(location = 2) in vec4 ic; layout(location = 3) in uint im;
layout(location = 0) centroid out vec3 p; layout(location = 1) centroid out vec3 n; layout(location = 2) centroid out vec4 c; layout(location = 3) flat out uint m;
void main() { p = ip; n = in_; c = ic; m = im; gl_Position = u.vp * vec4(ip, 1); }
