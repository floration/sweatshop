struct View { mat4 vp, svp; vec4 eye, sun, sunC, amb, misc; };   // misc: time, 0 over the city .. 1 inside a job, how wide the shadow map is, 0
layout(std430, set = 0, binding = 0) readonly buffer B0 { View views[]; };
layout(std430, set = 0, binding = 1) readonly buffer B1 { vec4 lm[]; };   // lamps: lm[0].x is how many, then two each: place + reach, color. From 100 on: the street lamps, one over every crossing
layout(set = 0, binding = 2) uniform sampler2DShadow shadowTex;
layout(set = 0, binding = 3) uniform sampler2D sceneTex;
layout(set = 0, binding = 4) uniform sampler2D fontTex;
layout(set = 0, binding = 5) uniform sampler2D nearTex;
layout(set = 0, binding = 6) uniform sampler2D depthTex;
layout(push_constant) uniform PC { uint view; uint flag; vec2 f; vec4 p; };
vec3 tone(vec3 x) { x = max(x, 0.0); x = (x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14); return pow(clamp(x, 0.0, 1.0), vec3(1.0 / 2.2)); }
