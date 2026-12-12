// shared by the scene shaders. fog: x density, y lightning, z pit glow, w light count
// th: 0 horizon (w = theme id), 1 sky top, 2 pit fog, 3 moonlight, 4 underlight, 5 accent, 6 abyss dark, 7 abyss bright
layout(set=0,binding=0) uniform View { mat4 vp; vec4 cam, right, up, fwd, fog, moon; vec4 lp[8]; vec4 lc[8]; vec4 th[8]; } v;

float hash(ivec3 p) { uvec3 u = uvec3(p); uint x = u.x*1597334677u ^ u.y*3812015801u ^ u.z*2798796415u; x ^= x>>15; x *= 0x85ebca6bu; x ^= x>>13; x *= 0xc2b2ae35u; x ^= x>>16; return float(x>>8)/16777216.0; }
float vnoise(vec2 p) { ivec2 i = ivec2(floor(p)); vec2 f = fract(p); f = f*f*(3.0-2.0*f);
    float a = hash(ivec3(i,7)), b = hash(ivec3(i+ivec2(1,0),7)), c = hash(ivec3(i+ivec2(0,1),7)), d = hash(ivec3(i+ivec2(1,1),7)); return mix(mix(a,b,f.x), mix(c,d,f.x), f.y); }
int themeId() { return int(v.th[0].w + 0.5); }

vec3 fogCol(vec3 d) {
    vec3 hor = v.th[0].rgb, top = v.th[1].rgb, pit = v.th[2].rgb*v.fog.z;
    vec3 c = d.y > 0.0 ? mix(hor, top, pow(clamp(d.y,0.0,1.0),0.42)) : mix(hor, pit, pow(clamp(-d.y*1.5,0.0,1.0),0.75));
    return c + vec3(0.45,0.5,0.75)*v.fog.y*0.35;
}
float fogAmt(vec3 rel) { float d = length(rel); float wy = rel.y + v.cam.y; float f = 1.0 - exp(-d*v.fog.x); return clamp(max(f, smoothstep(-1.0, -15.0, wy)), 0.0, 1.0); }

vec3 light(vec3 rel, vec3 N) {
    vec3 L = normalize(v.moon.xyz); float wy = rel.y + v.cam.y;
    vec3 c = v.th[1].rgb*2.0 + vec3(0.07,0.05,0.08);
    c += v.th[3].rgb * max(dot(N,L),0.0);
    c += v.th[4].rgb * max(-N.y,0.0) * (0.5 + 0.9*smoothstep(0.0,-8.0,wy)) * v.fog.z;
    c += v.th[0].rgb * (0.5 - 0.5*N.y) * 0.65;
    c += v.fog.y * vec3(0.7,0.75,1.0) * (0.5 + 0.5*N.y);
    for (int i = 0; i < int(v.fog.w); i++) { vec3 d = v.lp[i].xyz - v.cam.xyz - rel; float l = length(d); float a = max(0.0, 1.0 - l/v.lp[i].w); c += v.lc[i].rgb * a*a * (0.3 + 0.7*max(dot(N, d/max(l,1e-3)),0.0)); }
    return c;
}
