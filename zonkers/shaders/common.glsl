const float WORLD = 512.0;
const int NL = 24;
layout(set=0,binding=0) uniform View {
    mat4 vp;              // camera-relative
    mat4 sh;              // camera-relative to shadow map
    vec4 cam;             // xyz eye, w time
    vec4 right, up, fwd;  // w: tan half fov x, y, unused
    vec4 env;             // fog distance, night 0..1, how lit the lamps are 0..1, danger 0..1
    vec4 key;             // direction to whatever lights the world (sun or moon), w: how much the shadows take away
    vec4 keyCol, sky, gnd;
    vec4 sun, moon;       // directions, w: how visible
    vec4 hor, horSun, zen, cloudA, cloudB; // cloudA.w: how cloudy
    vec4 misc;            // rain 0..1, wind, player's height above ground, no world (studio)
    vec4 lp[NL], lc[NL];
} v;
layout(set=0,binding=3) uniform sampler2DShadow shadowMap;

uint hashu(uvec3 p) { uint h = p.x*0x27d4eb2du ^ p.y*0x165667b1u ^ p.z*0x9e3779b1u; h ^= h>>15; h *= 0x85ebca6bu; h ^= h>>13; h *= 0xc2b2ae35u; h ^= h>>16; return h; }
float hash(ivec3 p) { return float(hashu(uvec3(p)) >> 8) / 16777216.0; }
float vnoise(vec2 p, int sd) {
    ivec2 i = ivec2(floor(p)); vec2 f = p - vec2(i); f = f*f*(3.0-2.0*f);
    return mix(mix(hash(ivec3(i,sd)), hash(ivec3(i+ivec2(1,0),sd)), f.x), mix(hash(ivec3(i+ivec2(0,1),sd)), hash(ivec3(i+ivec2(1,1),sd)), f.x), f.y);
}
vec3 air(vec3 d) {        // sky without clouds, stars or discs: also the color of the haze
    float s = max(0.0, dot(d, v.sun.xyz))*v.sun.w, m = max(0.0, dot(d, v.moon.xyz))*v.moon.w;
    vec3 hor = mix(v.hor.rgb, v.horSun.rgb, pow(s, 2.5));
    vec3 c = mix(hor, v.zen.rgb, smoothstep(0.0, 0.60, max(d.y, 0.0)));
    c += v.horSun.rgb*pow(s, 24.0)*0.35 + vec3(0.30,0.42,0.60)*pow(m, 18.0)*0.16;
    return mix(c, c*vec3(1.35,0.62,0.66), v.env.w*0.55);
}
float haze(float d) { return 1.0 - exp(-pow(d/v.env.x, 1.7)); }
float shadow(vec3 rel, vec3 n) {
    vec3 p = (v.sh*vec4(rel + n*0.10, 1)).xyz; p.xy = p.xy*0.5 + 0.5;
    vec2 e = abs(p.xy - 0.5)*2.0; float edge = smoothstep(0.80, 0.98, max(e.x, e.y));
    if (edge >= 1.0 || p.z >= 1.0) return 1.0;
    float s = 0.0; const float t = 1.0/2048.0;
    for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) s += texture(shadowMap, vec3(p.xy + vec2(x,y)*t*1.2, p.z - 0.0006));
    return mix(s/9.0, 1.0, edge);
}
vec3 lights(vec3 rel, vec3 n) {
    vec3 s = vec3(0);
    for (int i = 0; i < NL; i++) {
        if (v.lp[i].w <= 0.0) break;
        vec3 d = v.lp[i].xyz - rel; float l = length(d), a = max(0.0, 1.0 - l/v.lp[i].w);
        s += v.lc[i].rgb*a*a*(0.25 + 0.75*max(0.0, dot(n, d/max(l,1e-3))));
    }
    return s / (1.0 + 0.45*max(0.0, max(s.r, max(s.g, s.b)) - 0.35));   // many at once must not burn the picture out
}
vec3 daylight(vec3 n, float sh) {
    return v.keyCol.rgb*max(dot(n, v.key.xyz), 0.0)*mix(1.0, sh, v.key.w) + mix(v.gnd.rgb, v.sky.rgb, n.y*0.5 + 0.5);
}
vec3 sway(vec3 p, vec3 lp, vec3 origin, float amount) {   // trees and bushes lean with the gusts, more the higher up
    float g = sin(v.cam.w*0.9 + origin.x*0.07 + origin.z*0.05)*0.6 + sin(v.cam.w*2.3 + origin.x*0.31)*0.25 + 0.35, h = max(lp.y, 0.0);
    float q = amount*(0.010*h*h/(1.0 + 0.10*h) + 0.004*h)*v.misc.y;
    return p + vec3(g*q, 0, g*q*0.6) + vec3(sin(v.cam.w*4.1 + lp.x*3.0 + lp.y*2.0 + origin.z), 0, cos(v.cam.w*3.7 + lp.z*3.0 + origin.x))*q*0.10;
}
