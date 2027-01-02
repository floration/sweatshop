struct View { mat4 vp, sa, sb; vec4 eye, sun, sunC, misc, shad; };   // misc: time, is there a picture of the room yet, 0, 0. shad: half size of the near shadow picture, its depth range, half size of the far one
layout(std430, set = 0, binding = 0) readonly buffer B0 { View views[]; };
layout(set = 0, binding = 1) uniform sampler2DArray artTex;
layout(set = 0, binding = 2) uniform sampler2DShadow shadA;
layout(set = 0, binding = 3) uniform sampler2D sceneTex;
layout(set = 0, binding = 4) uniform sampler2D fontTex;
layout(set = 0, binding = 5) uniform sampler2D nearTex;
layout(set = 0, binding = 6) uniform sampler2D depthTex;
layout(set = 0, binding = 7) uniform sampler2DShadow shadB;
layout(set = 0, binding = 8) uniform samplerCube envTex;
layout(set = 0, binding = 9) uniform sampler2D rawA;
layout(push_constant) uniform PC { uint view; uint flag; vec2 f; vec4 p; };
vec3 tone(vec3 x) { x = max(x, 0.0); x = (x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14); return pow(clamp(x, 0.0, 1.0), vec3(1.0 / 2.2)); }
