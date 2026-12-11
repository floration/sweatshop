#version 450
layout(set=0,binding=0) uniform sampler2D scene;
layout(push_constant) uniform P { vec4 a; vec4 b; vec4 c; } p; // a: res, time, speed 0..1   b: hurt, low health, fade, grey   c: flash rgb, unused
layout(location=0) out vec4 o;
float h(vec2 q, float t) { uvec2 u = uvec2(q); uint x = u.x*1597334677u ^ u.y*3812015801u ^ uint(t*60.0)*2798796415u; x ^= x>>15; x *= 0x85ebca6bu; x ^= x>>13; return float(x>>8)/16777216.0; }
const float B[16] = float[](0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5);
void main() {
    vec2 f = gl_FragCoord.xy, q = f/p.a.xy - 0.5; ivec2 px = ivec2(f), mx = ivec2(p.a.xy) - 1; float r = length(q*vec2(1.15,1.0)), k = p.a.w*smoothstep(0.22,0.75,r);
    vec3 c = texelFetch(scene, px, 0).rgb; if (k > 0.01) { for (int i = 1; i < 5; i++) c += texelFetch(scene, clamp(ivec2(f - q*p.a.xy*k*0.014*float(i)), ivec2(0), mx), 0).rgb; c /= 5.0; }
    c = c*(1.0 + 0.10*c) ; c *= 1.0 - smoothstep(0.35, 0.95, r)*0.42; float l = dot(c, vec3(0.3,0.59,0.11)); c = mix(c, vec3(l)*vec3(1.0,0.92,0.90), max(p.b.w, p.b.y*0.45));
    float pulse = 0.75 + 0.25*sin(p.a.z*6.0); c = mix(c, vec3(0.75,0.05,0.10), clamp(smoothstep(0.25,0.75,r)*(p.b.x*0.50 + p.b.y*0.38*pulse), 0.0, 0.6)); c += p.c.rgb; c += (h(f,p.a.z)-0.5)*0.012;
    float bay = (B[(px.y&3)*4 + (px.x&3)] + 0.5)/16.0 - 0.5; c = floor(clamp(c,0.0,1.0)*40.0 + 0.5 + bay*0.9)/40.0; o = vec4(c*(1.0-p.b.z), 1);
}
