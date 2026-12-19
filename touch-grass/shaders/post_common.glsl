// Shared by the post stages 6-12. Each stage reads the previous stage's image (inColor) and writes its own.
// sceneDist is the view distance from the scene pass (for depth of field, distance-based effects).
#include "common.glsl"
layout(set = 1, binding = 0) uniform sampler2D inColor;
layout(set = 1, binding = 1) uniform sampler2D sceneDist;
layout(location = 0) in vec2 vUV;
layout(location = 0) out vec4 outC;

vec2 texel() { return 1.0 / u.fogP.yz; }
float luma(vec3 c) { return dot(c, vec3(0.2126, 0.7152, 0.0722)); }
