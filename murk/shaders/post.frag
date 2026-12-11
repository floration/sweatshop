#version 450
layout(set=0,binding=0) uniform sampler2D scene; layout(set=0,binding=1) uniform sampler2D scope;
layout(push_constant) uniform P { vec4 a; vec4 b; vec4 c; } p; // a: scope cx,cy,radius,on   b: res, time, palette   c: death, flash, blackout, scope snow
layout(location=0) out vec4 o;
float h(vec2 q, float t) { uvec2 u = uvec2(q); uint x = u.x*1597334677u ^ u.y*3812015801u ^ uint(t*60.0)*2798796415u; x ^= x>>15; x *= 0x85ebca6bu; x ^= x>>13; return float(x>>8)/16777216.0; }
const float B[16] = float[](0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5);
vec3 ember(float t) { t = clamp(t,0.0,1.0);
    vec3 a = vec3(0.020,0.014,0.030), b = vec3(0.155,0.055,0.130), c = vec3(0.62,0.17,0.07), d = vec3(0.98,0.60,0.13), e = vec3(1.0,0.97,0.84);
    return t < 0.22 ? mix(a,b,t/0.22) : t < 0.50 ? mix(b,c,(t-0.22)/0.28) : t < 0.78 ? mix(c,d,(t-0.50)/0.28) : mix(d,e,(t-0.78)/0.22); }
void main() {
    vec2 f = gl_FragCoord.xy; ivec2 px = ivec2(f); float bay = (B[(px.y&3)*4 + (px.x&3)] + 0.5)/16.0 - 0.5;
    vec3 c = texelFetch(scene, px, 0).rgb;
    vec2 q = (f/p.b.xy - 0.5); q.x *= min(p.b.x/p.b.y, 1.9)/1.6; float vig = 1.0 - smoothstep(0.22, 0.85, length(q))*0.62;
    c *= vig; c += (h(f, p.b.z) - 0.5)*0.022; c += vec3(1.0,0.75,0.5)*p.c.y*0.12;
    float l = dot(c, vec3(0.3,0.59,0.11)); c = mix(c, vec3(l)*vec3(0.9,0.55,0.52), p.c.x*0.7) * (1.0 - 0.45*p.c.x);
    if (p.a.w > 0.5) {
        vec2 d = f - p.a.xy; float r = length(d), R = p.a.z;
        if (r < R) {
            float t = texelFetch(scope, ivec2(d + R), 0).r;
            float n = h(f, p.b.z) - 0.5, line = h(vec2(1.0, f.y), p.b.z) - 0.5;
            t += n*(0.055 + 0.5*p.c.w) + line*0.018; t *= 1.0 - 0.10*float(px.y & 1);
            if (p.b.w > 1.5) c = vec3(0.95,0.98,0.95)*clamp(0.92 - t*0.95, 0.0, 1.0); else if (p.b.w > 0.5) c = vec3(0.93,1.0,0.95)*clamp(t*1.05 - 0.02, 0.0, 1.0); else c = ember(t);
            c *= 1.0 - 0.85*smoothstep(R*0.80, R, r);
        } else if (r < R + 4.0) { float a = 0.5 + 0.5*dot(d/r, vec2(-0.6,-0.8)); c = vec3(0.035) + 0.11*a*smoothstep(R+4.0, R+1.0, r); }
        else c *= mix(0.45, 1.0, smoothstep(R+4.0, R+16.0, r));
    }
    c = floor(clamp(c,0.0,1.0)*36.0 + 0.5 + bay*0.95)/36.0;      // crushed colour depth with ordered dither: the fog breaks up instead of banding
    o = vec4(c*(1.0-p.c.z), 1);
}
