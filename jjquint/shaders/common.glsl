// shared by the scene shaders. fog: x density, y white flash, z danger pulse, w light count
// sky0: zenith colour (w = sunburst spin), sky1: horizon colour (w = microgame hue seed)
layout(set=0,binding=0) uniform View { mat4 vp; vec4 cam, right, up, fwd, fog, moon, sky0, sky1; vec4 lp[8]; vec4 lc[8]; } v;

float hash(ivec3 p) { uvec3 u = uvec3(p); uint x = u.x*1597334677u ^ u.y*3812015801u ^ u.z*2798796415u; x ^= x>>15; x *= 0x85ebca6bu; x ^= x>>13; x *= 0xc2b2ae35u; x ^= x>>16; return float(x>>8)/16777216.0; }
float vnoise(vec2 p) { ivec2 i = ivec2(floor(p)); vec2 f = fract(p); f = f*f*(3.0-2.0*f);
    float a = hash(ivec3(i,7)), b = hash(ivec3(i+ivec2(1,0),7)), c = hash(ivec3(i+ivec2(0,1),7)), d = hash(ivec3(i+ivec2(1,1),7)); return mix(mix(a,b,f.x), mix(c,d,f.x), f.y); }

vec3 fogCol(vec3 d) {
    vec3 c = mix(v.sky1.rgb, v.sky0.rgb, pow(clamp(d.y, 0.0, 1.0), 0.6));
    if (d.y < 0.0) c = mix(v.sky1.rgb, v.sky1.rgb*0.55 + vec3(0.05,0.0,0.12), pow(clamp(-d.y*1.4,0.0,1.0),0.7));
    return c + vec3(1.0)*v.fog.y*0.4;
}
float fogAmt(vec3 rel) { float d = length(rel); float wy = rel.y + v.cam.y; float f = 1.0 - exp(-d*v.fog.x); return clamp(max(f*0.85, smoothstep(-4.0, -40.0, wy)), 0.0, 1.0); }

vec3 light(vec3 rel, vec3 N) {
    vec3 L = normalize(v.moon.xyz);
    vec3 c = mix(vec3(0.42,0.36,0.52), vec3(0.55,0.62,0.75), 0.5 + 0.5*N.y);   // soft hemisphere
    c += vec3(0.75,0.68,0.55) * max(dot(N,L),0.0);
    c += v.fog.y * vec3(0.6);
    c += vec3(1.0,0.1,0.1) * v.fog.z * 0.35;
    for (int i = 0; i < int(v.fog.w); i++) { vec3 d = v.lp[i].xyz - v.cam.xyz - rel; float l = length(d); float a = max(0.0, 1.0 - l/v.lp[i].w); c += v.lc[i].rgb * a*a * (0.3 + 0.7*max(dot(N, d/max(l,1e-3)),0.0)); }
    return c;
}
