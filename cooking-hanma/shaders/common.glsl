layout(set=0,binding=0) uniform View {
    mat4 vp;            // camera-relative: no translation in here
    mat4 shadow;        // absolute world -> key light clip space
    vec4 cam;           // xyz eye, w time
    vec4 camR, camU, camF;   // w: tan half fov x, tan half fov y, -
    vec4 fogCol;        // rgb fog, w: fog distance
    vec4 skyTop;        // rgb outside zenith, w: night 0..1
    vec4 sun;           // xyz direction to the key light, w: ambient level
    vec4 sunCol;        // rgb, w: shadow strength
    vec4 ground;        // rgb bounce light from below, w: -
    vec4 misc;          // x: rain, y: horror 0..1, z: width, w: height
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
float fbm(vec2 p, int sd) { return vnoise(p, sd) * 0.5 + vnoise(p * 2.03, sd + 1) * 0.3 + vnoise(p * 4.1, sd + 2) * 0.2; }
vec3 toLin(vec3 c) { return pow(max(c, vec3(0.0)), vec3(2.2)); }

// what is outside the window: a sunny garden sky by day, rain and a bruised sky at night
vec3 skyCol(vec3 d) {
    float night = v.skyTop.w; float h = d.y; float t = v.cam.w;
    vec3 hor = toLin(v.fogCol.rgb) * 0.0 + mix(vec3(0.95, 0.85, 0.7), vec3(0.05, 0.05, 0.09), night);
    vec3 zen = toLin(v.skyTop.rgb);
    vec3 c = mix(hor, zen, smoothstep(-0.05, 0.6, h));
    if (night < 0.5) {
        vec2 q = d.xz / (abs(h) + 0.25) * 1.6 + vec2(t * 0.01, 0.0);
        float cl = smoothstep(0.5, 0.75, fbm(q, 11)); c = mix(c, vec3(1.3, 1.25, 1.15), cl * 0.7 * smoothstep(-0.1, 0.2, h));
        if (h < 0.05) c = mix(c, vec3(0.25, 0.5, 0.18) * (0.8 + 0.3 * vnoise(d.xz * 40.0, 3)), smoothstep(0.05, -0.02, h));   // hedge line
        c *= 2.2;
    } else {
        float fl = v.misc.x;   // lightning
        c += vec3(0.5, 0.55, 0.8) * fl * 2.0;
        if (h < 0.0) c = mix(c, vec3(0.01, 0.015, 0.012), smoothstep(0.0, -0.05, h));
    }
    if (night > 0.5) {   // rain streaks
        vec2 q = vec2(atan(d.x, -d.z) * 90.0, h * 14.0 + t * 9.0);
        float col = floor(q.x); float r = hash(ivec3(int(col), 0, 7));
        float s = fract(q.y + r * 13.0); c += vec3(0.25, 0.28, 0.35) * smoothstep(0.92, 1.0, s) * step(0.6, r);
    }
    return c;
}
// a cheap environment for reflections: bright ceiling, the window behind the cook, dark floor
vec3 envCol(vec3 d) {
    vec3 a = mix(toLin(v.ground.rgb) * 0.5, toLin(v.fogCol.rgb) * 1.2, smoothstep(-0.4, 0.7, d.y));
    a += toLin(v.sunCol.rgb) * pow(max(dot(d, v.sun.xyz), 0.0), 40.0) * 2.0;
    a += skyCol(d) * 0.6 * smoothstep(0.75, 0.95, -d.z) * smoothstep(-0.1, 0.1, d.y);
    return a * (1.0 - v.misc.y * 0.6);
}
