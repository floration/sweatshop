layout(set=0,binding=0) uniform View {
    mat4 vp;            // camera-relative: no translation in here
    mat4 shadow;        // camera-relative -> sun clip space
    vec4 cam;           // xyz camera position wrapped for texturing, w time
    vec4 camR, camU, camF;   // w: tan half fov x, tan half fov y, wet roads 0..1
    vec4 fogCol;        // rgb horizon / fog, w: fog distance
    vec4 skyTop;        // rgb zenith, w: night 0..1
    vec4 sun;           // xyz direction to the sun (or moon), w: ambient level
    vec4 sunCol;        // rgb, w: shadow strength
    vec4 ground;        // rgb bounce light from below, w: draw distance
    vec4 misc;          // x: cloud amount, y: shadow radius, z: width, w: height
    vec4 hlp[2];        // headlights, relative to the eye, w: on
    vec4 hld[2];        // headlight directions; hld[0].w: snow lying on the ground 0..1
    vec4 lp[16];        // point lights relative to the eye, w radius
    vec4 lc[16];        // colour
} v;

uint hashu(uvec3 p) { uint h = p.x*0x27d4eb2du ^ p.y*0x165667b1u ^ p.z*0x9e3779b1u; h ^= h>>15; h *= 0x85ebca6bu; h ^= h>>13; h *= 0xc2b2ae35u; h ^= h>>16; return h; }
float hash(ivec3 p) { return float(hashu(uvec3(p)) >> 8) / 16777216.0; }
float vnoise(vec2 p, int sd) {
    ivec2 i = ivec2(floor(p)); vec2 f = p - vec2(i); f = f*f*(3.0-2.0*f);
    float a = hash(ivec3(i.x, i.y, sd)), b = hash(ivec3(i.x+1, i.y, sd)), c = hash(ivec3(i.x, i.y+1, sd)), d = hash(ivec3(i.x+1, i.y+1, sd));
    return mix(mix(a,b,f.x), mix(c,d,f.x), f.y);
}
float fbm3(vec2 p, int sd) { return vnoise(p, sd) * 0.55 + vnoise(p * 2.07, sd + 1) * 0.28 + vnoise(p * 4.3, sd + 2) * 0.17; }

// the horizon colour in a direction: the fog colour, warmed toward the sun
vec3 horizonCol(vec3 d) {
    float sd = max(dot(normalize(vec3(d.x, 0.0, d.z) + vec3(0.0, 0.001, 0.0)), normalize(vec3(v.sun.x, 0.0, v.sun.z) + vec3(0.0, 0.001, 0.0))), 0.0);
    float low = 1.0 - smoothstep(0.0, 0.45, v.sun.y);
    return v.fogCol.rgb + v.sunCol.rgb * pow(sd, 6.0) * (0.12 + 0.35 * low) * (1.0 - v.skyTop.w);
}

vec3 skyCol(vec3 d, bool detail) {
    float night = v.skyTop.w; float h = d.y;
    vec3 hor = horizonCol(d), zen = v.skyTop.rgb;
    vec3 c = h > 0.0 ? mix(hor, zen, pow(smoothstep(0.0, 0.8, h), 0.6)) : mix(hor, v.ground.rgb * 0.6 + hor * 0.4, smoothstep(0.0, 0.25, -h));
    float sd = dot(d, v.sun.xyz);
    if (night < 0.5) {
        c += v.sunCol.rgb * (pow(max(sd, 0.0), 10.0) * 0.25 + pow(max(sd, 0.0), 200.0) * 1.2);
        if (sd > 0.9995) c += vec3(1.0, 0.95, 0.85) * 30.0 * smoothstep(0.9995, 0.9998, sd);
    } else {
        if (sd > 0.9992) { vec2 m = vec2(dot(d, normalize(cross(v.sun.xyz, vec3(0,1,0)))), d.y - v.sun.y) * 600.0; float crater = vnoise(m * 0.08, 21); c = mix(c, vec3(0.95, 0.94, 0.85) * (2.5 + 0.8 * crater), smoothstep(0.9992, 0.9995, sd)); }
        c += vec3(0.5, 0.55, 0.8) * pow(max(sd, 0.0), 30.0) * 0.1;
    }
    if (detail && h > 0.0) {
        if (night > 0.0) {   // stars
            vec2 q = d.xz / (h + 0.35) * 140.0; ivec2 cell = ivec2(floor(q)); float r = hash(ivec3(cell, 5));
            if (r > 0.982) { vec2 f = fract(q) - 0.5; float s = smoothstep(0.2, 0.0, length(f)) * (0.6 + 0.4 * sin(v.cam.w * (1.0 + r * 4.0) + r * 60.0)); c += vec3(0.9, 0.9, 1.0) * s * smoothstep(0.0, 0.25, h) * night * 1.5; }
        }
        // drifting clouds, lit from the sun side
        vec2 q = d.xz / (h + 0.12) * 0.9 + vec2(v.cam.w * 0.004, v.cam.w * 0.0015);
        float n = fbm3(q, 11) * 0.75 + vnoise(q * 9.0, 14) * 0.25;
        float cl = smoothstep(0.55 - v.misc.x * 0.25, 0.8 - v.misc.x * 0.2, n) * smoothstep(0.0, 0.2, h);
        vec3 lit = mix(vec3(1.0), v.sunCol.rgb, 0.35) * (night < 0.5 ? 1.0 : 0.08) * (0.75 + 0.5 * pow(max(sd, 0.0), 4.0));
        vec3 cc = mix(hor * 0.85, lit, 0.6 + 0.4 * h);
        c = mix(c, cc, cl * 0.85);
    }
    return c;
}

vec3 applyFog(vec3 col, vec3 rel) {
    float d = length(rel); vec3 dir = rel / max(d, 1e-3);
    float f = 1.0 - exp(-pow(d / v.fogCol.w, 1.6));
    float hf = exp(-max(rel.y + 30.0, 0.0) * 0.004);           // a little more haze low down
    f = clamp(f * (0.8 + 0.4 * hf), 0.0, 1.0);
    f = max(f, smoothstep(v.ground.w * 0.78, v.ground.w, d));   // fade out before the edge of the loaded world
    return mix(col, horizonCol(dir), f);
}
