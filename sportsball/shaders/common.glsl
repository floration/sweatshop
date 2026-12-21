// shared by the scene shaders.
// sun: key light direction (toward the light) + strength. fill: second bank of lights + strength.
// fog: x density, y camera-flash sparkle, z crowd excitement, w frame glow.  misc: x lamp glow bits, y time of night
layout(set=0,binding=0) uniform View { mat4 vp; vec4 cam, right, up, fwd, sun, sunCol, skyTop, skyHor, ground, fog, misc, fill; } v;

float hash(ivec3 p) { uvec3 u = uvec3(p); uint x = u.x*1597334677u ^ u.y*3812015801u ^ u.z*2798796415u; x ^= x>>15; x *= 0x85ebca6bu; x ^= x>>13; x *= 0xc2b2ae35u; x ^= x>>16; return float(x>>8)/16777216.0; }
float hash1(float f) { return hash(ivec3(int(f*7919.0), 17, 3)); }
float vnoise(vec2 p) { ivec2 i = ivec2(floor(p)); vec2 f = fract(p); f = f*f*(3.0-2.0*f);
    float a = hash(ivec3(i,7)), b = hash(ivec3(i+ivec2(1,0),7)), c = hash(ivec3(i+ivec2(0,1),7)), d = hash(ivec3(i+ivec2(1,1),7)); return mix(mix(a,b,f.x), mix(c,d,f.x), f.y); }
float fbm(vec2 p) { return vnoise(p)*0.5 + vnoise(p*2.03+3.1)*0.3 + vnoise(p*4.1+7.7)*0.2; }

vec3 skyCol(vec3 d) {
    float h = clamp(d.y, -0.2, 1.0);
    vec3 c = mix(v.skyHor.rgb, v.skyTop.rgb, pow(clamp(h,0.0,1.0), 0.55));
    return c;
}
vec3 applyFog(vec3 col, vec3 rel) { float d = length(rel); float f = 1.0 - exp(-d*v.fog.x); return mix(col, skyCol(normalize(rel)), clamp(f,0.0,1.0)*0.85); }

vec3 shade(vec3 alb, vec3 N, vec3 rel, float specK, float gloss, float wrap, float rimK) {
    vec3 Vd = normalize(-rel); vec3 L = normalize(v.sun.xyz), L2 = normalize(v.fill.xyz);
    float d1 = clamp((dot(N,L) + wrap)/(1.0 + wrap), 0.0, 1.0), d2 = clamp((dot(N,L2) + wrap)/(1.0 + wrap), 0.0, 1.0);
    vec3 hemi = mix(v.ground.rgb, v.skyTop.rgb*1.6 + vec3(0.05,0.06,0.08), N.y*0.5 + 0.5);
    vec3 c = alb * (hemi + v.sunCol.rgb * (d1 * v.sun.w + d2 * v.fill.w));
    vec3 H = normalize(L + Vd), H2 = normalize(L2 + Vd);
    float nrm = (gloss + 8.0) / 25.0;
    c += v.sunCol.rgb * specK * nrm * (pow(max(dot(N,H),0.0), gloss) * v.sun.w + pow(max(dot(N,H2),0.0), gloss) * v.fill.w) * step(0.0, dot(N, L) + 0.2);
    float fr = pow(1.0 - max(dot(N, Vd), 0.0), 4.0);
    c += (v.skyHor.rgb*0.6 + v.sunCol.rgb*0.25) * fr * rimK;
    return c;
}
