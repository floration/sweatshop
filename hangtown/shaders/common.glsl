const float WORLD = 512.0;
layout(set=0,binding=0) uniform View {
    mat4 vp;              // camera-relative
    vec4 cam;             // xyz eye, w time
    vec4 right, up, fwd;  // w: tan half fov x, y, unused
    vec4 env;             // haze distance, street level (ceiling), cloud level, danger 0..1
    vec4 lp[8], lc[8];
    vec4 pal[10];         // horizon away / toward sun, overhead, below, sun disc, cloud shade / lit, sunlight, bounce, top light. pal[0].w: night
} v;
const vec3 SUN = vec3(0.4226, 0.0905, -0.9018);
uint hashu(uvec3 p) { uint h = p.x*0x27d4eb2du ^ p.y*0x165667b1u ^ p.z*0x9e3779b1u; h ^= h>>15; h *= 0x85ebca6bu; h ^= h>>13; h *= 0xc2b2ae35u; h ^= h>>16; return h; }
float hash(ivec3 p) { return float(hashu(uvec3(p)) >> 8) / 16777216.0; }
float vnoise(vec2 p, int sd) { ivec2 i = ivec2(floor(p)); vec2 f = p - vec2(i); f = f*f*(3.0-2.0*f);
    return mix(mix(hash(ivec3(i,sd)), hash(ivec3(i+ivec2(1,0),sd)), f.x), mix(hash(ivec3(i+ivec2(0,1),sd)), hash(ivec3(i+ivec2(1,1),sd)), f.x), f.y); }
vec3 air(vec3 d) {        // sky without clouds or sun disc: also the haze colour
    float s = max(0.0, dot(d, SUN)); vec3 hor = mix(v.pal[0].rgb, v.pal[1].rgb, pow(s, 2.5));
    vec3 c = d.y > 0.0 ? mix(hor, v.pal[2].rgb, smoothstep(0.0, 0.55, d.y)) : mix(hor, v.pal[3].rgb, smoothstep(0.0, 0.35, -d.y));
    c += v.pal[1].rgb*vec3(1.0,0.75,0.55)*pow(s, 24.0)*0.24; return mix(c, c*vec3(1.0,0.74,0.74), v.env.w*0.45);
}
vec3 skyCol(vec3 d) {
    vec3 c = air(d); float s = dot(d, SUN); c += v.pal[1].rgb*vec3(1.0,0.8,0.65)*0.18*smoothstep(0.96, 1.0, s); c = mix(c, v.pal[4].rgb, smoothstep(0.9962, 0.9968, s)); if (v.pal[0].w > 0.3 && d.y > 0.02) { vec3 q = floor(d*210.0); c += vec3(0.8,0.85,1.0)*step(0.9972, hash(ivec3(q)+700))*(v.pal[0].w-0.3)*smoothstep(0.02,0.2,d.y); }
    if (d.y < -0.004) {   // the cloud sea, with parallax, so falling looks like falling
        float t = max(v.env.z - v.cam.y, -1.0e5)/d.y; t = max(t, 1.0); vec2 p = v.cam.xz + d.xz*t + vec2(3.0,1.7)*v.cam.w; float a = vnoise(p/95.0,1)*0.52 + vnoise(p/41.0,2)*0.26 + vnoise(p/17.0,3)*0.14 + vnoise(p/7.0,4)*0.08*smoothstep(500.0,100.0,t);
        vec2 q = p - SUN.xz*16.0; float b = vnoise(q/95.0,1)*0.52 + vnoise(q/41.0,2)*0.26 + vnoise(q/17.0,3)*0.14; float l = clamp(0.5 + (b-a+0.04)*-3.4, 0.0, 1.0);
        vec3 k = mix(v.pal[5].rgb, v.pal[6].rgb, clamp(smoothstep(0.30,0.66,a)*0.62 + l*0.42, 0.0, 1.0)); k = mix(k, k*vec3(1.0,0.70,0.70), v.env.w*0.45); c = mix(c, k, exp(-t/520.0));
    }
    return c;
}
float haze(float d) { return 1.0 - exp(-pow(d/v.env.x, 2.3)); }
vec3 lights(vec3 rel, vec3 n) { vec3 s = vec3(0); for (int i = 0; i < 8; i++) { if (v.lp[i].w <= 0.0) break; vec3 d = v.lp[i].xyz - rel; float l = length(d), a = max(0.0, 1.0 - l/v.lp[i].w); s += v.lc[i].rgb*a*a*(0.3 + 0.7*max(0.0, dot(n, d/max(l,1e-3)))); } return s; }
vec3 daylight(vec3 n, float y) {   // warm light comes UP off the clouds; the tops of things are the shady side
    vec3 a = max(dot(n,SUN),0.0)*v.pal[7].rgb + (0.5-0.5*n.y)*v.pal[8].rgb + (0.5+0.5*n.y)*v.pal[9].rgb + vec3(0.10,0.11,0.13)*(v.pal[0].w < 0.0 ? 1.0+0.8*v.pal[0].w : 1.0-0.5*v.pal[0].w);
    return a * mix(0.70, 1.0, smoothstep(-6.0, 40.0, v.env.y - y));
}
