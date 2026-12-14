layout(set=0,binding=0) uniform View {
    mat4 vp;            // camera-relative: no translation in here
    mat4 shadow;        // absolute world -> sun clip space
    vec4 cam;           // xyz eye, w time
    vec4 camR, camU, camF;   // w: tan half fov x, tan half fov y, -
    vec4 fogCol;        // rgb horizon / fog, w: fog distance
    vec4 skyTop;        // rgb zenith, w: night 0..1
    vec4 sun;           // xyz direction to the sun (or moon), w: ambient level
    vec4 sunCol;        // rgb, w: shadow strength
    vec4 ground;        // rgb bounce light from below, w: theme
    vec4 misc;          // x: cloud amount, y: -, z: width, w: height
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

vec3 skyCol(vec3 d) {
    float night = v.skyTop.w; float h = d.y;
    vec3 hor = v.fogCol.rgb, zen = v.skyTop.rgb;
    vec3 c = h > 0.0 ? mix(hor, zen, pow(smoothstep(0.0, 0.75, h), 0.7)) : hor * mix(1.0, 0.75, smoothstep(0.0, 0.3, -h));
    float sd = dot(d, v.sun.xyz);
    if (night < 0.5) {
        c += v.sunCol.rgb * (pow(max(sd, 0.0), 8.0) * 0.18 + pow(max(sd, 0.0), 120.0) * 0.5);
        if (sd > 0.9993) c = mix(c, vec3(1.0, 0.98, 0.9) * 2.0, smoothstep(0.9993, 0.9996, sd));
        if (h > 0.02) {   // fat cartoon clouds drifting along
            vec2 q = d.xz / (h + 0.18) * 1.3 + vec2(v.cam.w * 0.012, v.cam.w * 0.004);
            float n = vnoise(q, 11) * 0.55 + vnoise(q * 2.1, 12) * 0.28 + vnoise(q * 4.3, 13) * 0.17;
            float cl = smoothstep(0.52 - v.misc.x * 0.12, 0.66 - v.misc.x * 0.1, n) * smoothstep(0.02, 0.25, h);
            vec3 cc = mix(vec3(1.0), v.fogCol.rgb * 1.05, 0.25) + v.sunCol.rgb * 0.12 * max(sd, 0.0);
            c = mix(c, cc, cl * 0.92);
        }
    } else {
        if (h > 0.0) {   // stars
            vec2 q = d.xz / (h + 0.35) * 90.0; ivec2 cell = ivec2(floor(q)); float r = hash(ivec3(cell, 5));
            if (r > 0.985) { vec2 f = fract(q) - 0.5; float s = smoothstep(0.18, 0.0, length(f)) * (0.5 + 0.5 * sin(v.cam.w * (1.0 + r * 4.0) + r * 60.0)); c += vec3(0.9, 0.9, 1.0) * s * smoothstep(0.0, 0.2, h); }
        }
        if (sd > 0.9985) { vec2 m = vec2(dot(d, normalize(cross(v.sun.xyz, vec3(0,1,0)))), d.y - v.sun.y) * 600.0; float crater = vnoise(m * 0.08, 21); c = mix(c, vec3(0.95, 0.94, 0.85) * (0.85 + 0.2 * crater), smoothstep(0.9985, 0.9989, sd)); }
        c += vec3(0.5, 0.55, 0.8) * pow(max(sd, 0.0), 30.0) * 0.08;
    }
    return c;
}
