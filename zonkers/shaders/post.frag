#version 450
layout(set=0,binding=0) uniform sampler2D scene;
layout(push_constant) uniform P { vec4 a; vec4 b; vec4 c; } p; // a: res, time, speed 0..1   b: hurt, low health, fade, gray   c: flash rgb, blur behind menus
layout(location=0) out vec4 o;
float h(vec2 q, float t) { uvec2 u = uvec2(q); uint x = u.x*1597334677u ^ u.y*3812015801u ^ uint(t*60.0)*2798796415u; x ^= x>>15; x *= 0x85ebca6bu; x ^= x>>13; return float(x>>8)/16777216.0; }
const float B[16] = float[](0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5);
vec3 wide(vec2 uv, float l) { vec2 t = exp2(l)/p.a.xy*0.75; return 0.25*(textureLod(scene, uv+vec2(t.x,t.y), l).rgb + textureLod(scene, uv+vec2(-t.x,t.y), l).rgb + textureLod(scene, uv+vec2(t.x,-t.y), l).rgb + textureLod(scene, uv-t, l).rgb); }
void main() {
    vec2 f = gl_FragCoord.xy, uv = f/p.a.xy, q = uv - 0.5; float r = length(q*vec2(1.15,1.0)), k = p.a.w*smoothstep(0.22,0.75,r);
    vec3 c = textureLod(scene, uv, 0.0).rgb;
    if (k > 0.01) { for (int i = 1; i < 6; i++) c += textureLod(scene, uv - q*k*0.016*float(i), 0.0).rgb; c /= 6.0; }
    if (p.c.w > 0.0) c = mix(c, wide(uv, 2.0), p.c.w);
    vec3 b = wide(uv,1.0)*0.30 + wide(uv,2.0)*0.30 + wide(uv,3.0)*0.25 + wide(uv,4.0)*0.20 + wide(uv,5.0)*0.15;
    c += max(b - 0.55, 0.0)*0.55 + b*0.05;
    c *= 1.0 - smoothstep(0.35, 0.98, r)*0.40;
    float l = dot(c, vec3(0.3,0.59,0.11)); c = mix(c, vec3(l)*vec3(1.0,0.92,0.90), max(p.b.w, p.b.y*0.35));
    float pulse = 0.75 + 0.25*sin(p.a.z*6.0); c = mix(c, vec3(0.80,0.05,0.10), clamp(smoothstep(0.25,0.75,r)*(p.b.x*0.42 + p.b.y*0.24*pulse), 0.0, 0.5)); c += p.c.rgb;
    c = max(c, 0.0); c = c*1.06/(1.0 + c*0.22); c = mix(c, c*c*(3.0-2.0*c), 0.28*step(0.0,1.0-max(c.r,max(c.g,c.b))));
    c += (h(f,p.a.z)-0.5)*0.012; float bay = (B[(int(f.y)&3)*4 + (int(f.x)&3)] + 0.5)/16.0 - 0.5; c = floor(clamp(c,0.0,1.0)*56.0 + 0.5 + bay*0.9)/56.0;
    o = vec4(c*(1.0-p.b.z), 1);
}
