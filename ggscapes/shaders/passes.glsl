// For everything that is done to the finished scene before it is developed: ao, glow, mix and taa.frag
#include "common.glsl"
layout(set=1,binding=0) uniform sampler2D T0;
layout(set=1,binding=1) uniform sampler2D T1;
layout(set=1,binding=2) uniform sampler2D T2;
layout(set=1,binding=3) uniform sampler2D T3;
layout(set=1,binding=4) uniform sampler2D T4;
layout(set=1,binding=5) uniform sampler2D T5;
layout(set=1,binding=6) uniform sampler2D T6;
layout(set=1,binding=7) uniform sampler2D T7;
layout(push_constant) uniform Q {
    vec4 size;   // of what is drawn, of the scene
    vec4 a, b;   // each pass has its own
    vec4 now;    // how much the picture is shifted this time, number of the frame, how many frames went into the picture so far
} q;
const float NEAR = 0.15;
float zOf(float d) { return NEAR/max(d, 1e-9); } // meters ahead
vec3 rayAt(vec2 uv) { vec2 n = uv*2.0 - 1.0 - q.now.xy; return v.fwd.xyz + v.right.xyz*(n.x*v.right.w) - v.up.xyz*(n.y*v.up.w); } // 1 m ahead
vec2 uvOf(vec3 rel, out float z) { vec4 c = v.vp*vec4(rel, 1); z = c.w; return c.xy/c.w*0.5 + 0.5; }
float ign(vec2 p) { return fract(52.9829189*fract(dot(p, vec2(0.06711056, 0.00583715)))); }
