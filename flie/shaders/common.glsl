layout(set=0,binding=0) uniform View {
    mat4 vp;            // camera-relative: no translation in here
    mat4 shadow;        // absolute world -> sun clip space
    vec4 cam;           // xyz eye, w time
    vec4 camR, camU, camF;   // w: tan half fov x, tan half fov y, -
    vec4 fogCol;        // rgb horizon / fog, w: fog distance
    vec4 skyTop;        // rgb zenith, w: night 0..1
    vec4 sun;           // xyz direction to the sun, w: ambient level
    vec4 sunCol;        // rgb, w: shadow strength
    vec4 ground;        // rgb bounce light from below
    vec4 misc;          // x: cloud cover, y: shadow radius, z: width, w: height
    vec4 lp[16];        // light pos relative to the eye, w radius
    vec4 lc[16];        // colour
} v;

uint hashu(uvec3 p) { uint h = p.x*0x27d4eb2du ^ p.y*0x165667b1u ^ p.z*0x9e3779b1u; h ^= h>>15; h *= 0x85ebca6bu; h ^= h>>13; h *= 0xc2b2ae35u; h ^= h>>16; return h; }
float hash(ivec3 p) { return float(hashu(uvec3(p)) >> 8) / 16777216.0; }
float vnoise(vec2 p, int sd) {
    ivec2 i = ivec2(floor(p)); vec2 f = p - vec2(i); f = f*f*(3.0-2.0*f);
    float a = hash(ivec3(i.x, i.y, sd)), b = hash(ivec3(i.x+1, i.y, sd)), c = hash(ivec3(i.x, i.y+1, sd)), d = hash(ivec3(i.x+1, i.y+1, sd));
    return mix(mix(a,b,f.x), mix(c,d,f.x), f.y);
}

const float CLOUD_Y = 1900.0;
// The cumulus layer: a thin sheet at CLOUD_Y. Returns rgb + coverage for a ray from the eye that crosses it.
vec4 cloudAt(vec2 xz, float fromBelow, float dist) {
    vec2 q = xz / 1700.0 + vec2(v.cam.w * 0.0012, v.cam.w * 0.0005);
    float n = vnoise(q, 11) * 0.5 + vnoise(q * 2.3, 12) * 0.3 + vnoise(q * 5.1, 13) * 0.2;
    float cover = v.misc.x;
    float c = smoothstep(0.62 - cover * 0.25, 0.70 - cover * 0.22, n);
    float puff = vnoise(q * 9.0, 14);
    vec3 top = vec3(1.0, 0.99, 0.96) * (0.9 + 0.15 * puff), bot = mix(vec3(0.62, 0.66, 0.74), v.fogCol.rgb, 0.3) * (0.85 + 0.15 * puff);
    vec3 col = mix(top, bot, fromBelow) * (v.sunCol.rgb * 0.55 + vec3(0.5));
    c *= 1.0 - smoothstep(16000.0, 30000.0, dist);
    return vec4(col, c * 0.95);
}
vec4 cloudRay(vec3 rel) {   // rel: eye -> point (or a far point along a sky ray)
    float ey = v.cam.y, py = ey + rel.y;
    if ((ey - CLOUD_Y) * (py - CLOUD_Y) > 0.0) return vec4(0);
    float t = (CLOUD_Y - ey) / rel.y; vec3 h = v.cam.xyz + rel * t;
    return cloudAt(h.xz, ey < CLOUD_Y ? 1.0 : 0.0, length(rel * t));
}

vec3 skyCol(vec3 d) {
    float h = d.y;
    vec3 hor = v.fogCol.rgb, zen = v.skyTop.rgb;
    vec3 c = h > 0.0 ? mix(hor, zen, pow(smoothstep(0.0, 0.7, h), 0.6)) : hor * mix(1.0, 0.8, smoothstep(0.0, 0.3, -h));
    float sd = dot(d, v.sun.xyz);
    c += v.sunCol.rgb * (pow(max(sd, 0.0), 8.0) * 0.16 + pow(max(sd, 0.0), 150.0) * 0.6);
    if (sd > 0.9994) c = mix(c, vec3(1.0, 0.98, 0.9) * 2.2, smoothstep(0.9994, 0.9997, sd));
    // a high, slow cirrus veil
    if (h > 0.0) { vec2 q = d.xz / (h + 0.1) * 0.6 + vec2(v.cam.w * 0.002, 0); float ci = vnoise(q * vec2(1.0, 4.0), 31) * vnoise(q * 3.0, 32); c = mix(c, vec3(1.0), smoothstep(0.25, 0.6, ci) * 0.25 * smoothstep(0.0, 0.2, h)); }
    return c;
}
