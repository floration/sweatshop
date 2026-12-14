layout(set=0,binding=0) uniform View {
    mat4 vp;            // camera-relative: no translation in here
    vec4 cam;           // xyz eye, w time
    vec4 camR, camU, camF;   // w: tan half fov x, tan half fov y, -
    vec4 fogCol;        // rgb, w: fog distance
    vec4 skyTop;        // rgb, w: underground (1) or not
    vec4 sun;           // xyz direction to the light, w: ambient level
    vec4 torch;         // xyz torch direction, w: torch on 0..1
    vec4 misc;          // x: dread 0..1, y: night 0..1, z: sea level, w: power on 0..1
    vec4 lp[16];        // light pos relative to the eye, w radius
    vec4 lc[16];        // colour, w flicker
} v;

uint hashu(uvec3 p) { uint h = p.x*0x27d4eb2du ^ p.y*0x165667b1u ^ p.z*0x9e3779b1u; h ^= h>>15; h *= 0x85ebca6bu; h ^= h>>13; h *= 0xc2b2ae35u; h ^= h>>16; return h; }
float hash(ivec3 p) { return float(hashu(uvec3(p)) >> 8) / 16777216.0; }
float vnoise(vec2 p, int sd) {
    ivec2 i = ivec2(floor(p)); vec2 f = p - vec2(i); f = f*f*(3.0-2.0*f);
    float a = hash(ivec3(i.x, i.y, sd)), b = hash(ivec3(i.x+1, i.y, sd)), c = hash(ivec3(i.x, i.y+1, sd)), d = hash(ivec3(i.x+1, i.y+1, sd));
    return mix(mix(a,b,f.x), mix(c,d,f.x), f.y);
}
bool under() { return v.skyTop.w > 0.5; }

vec3 skyCol(vec3 d) {
    if (under()) return v.fogCol.rgb;
    float h = d.y;
    vec3 hor = v.fogCol.rgb, zen = v.skyTop.rgb, low = v.fogCol.rgb*0.8;
    vec3 c = h > 0.0 ? mix(hor, zen, smoothstep(0.02, 0.8, h)) : mix(hor, low, smoothstep(0.0, 0.5, -h));
    if (h > 0.03) {
        vec2 q = d.xz / (h + 0.22) * 2.2 + vec2(v.cam.w*0.010, v.cam.w*0.006);
        float n = vnoise(q, 91)*0.6 + vnoise(q*2.3, 92)*0.3 + vnoise(q*5.1, 93)*0.15;
        c += (n - 0.52) * 0.12 * smoothstep(0.03, 0.4, h);
    }
    return c;
}
float fogAmt(vec3 rel, float scale) {
    float d = length(rel);
    float dens = 1.0;
    if (!under()) {   // banks of fog rolling in off the sea, thicker low down
        vec2 w = v.cam.xz + rel.xz*0.5; float t = v.cam.w;
        float bank = sin(w.x*0.021 + t*0.07) * sin(w.y*0.017 - t*0.05) + 0.5*sin((w.x+w.y)*0.043 + t*0.11);
        dens = mix(1.18, 0.85, smoothstep(-2.0, 22.0, v.cam.y + rel.y*0.5)) * (1.0 + 0.12*bank);
    }
    return 1.0 - exp(-pow(d * dens / (v.fogCol.w * scale), 1.7));
}
vec3 lights(vec3 rel, vec3 n) {
    vec3 s = vec3(0);
    for (int i = 0; i < 16; i++) { if (v.lp[i].w <= 0.0) break; vec3 d = v.lp[i].xyz - rel; float l = length(d); float a = max(0.0, 1.0 - l/v.lp[i].w); s += v.lc[i].rgb * a*a * (0.30 + 0.70*max(0.0, dot(n, d/max(l,1e-3)))); }
    return s;
}
vec3 torchLight(vec3 rel, vec3 n) {
    if (v.torch.w <= 0.0) return vec3(0);
    float d = length(rel); vec3 dir = rel / max(d, 1e-3);
    float cone = smoothstep(0.86, 0.965, dot(dir, v.torch.xyz));
    float ring = 0.85 + 0.15*smoothstep(0.93, 0.95, dot(dir, v.torch.xyz));
    float fall = 1.0 / (1.0 + d*d*0.010);
    return vec3(1.0, 0.92, 0.78) * cone * ring * fall * v.torch.w * (0.25 + 0.75*max(0.0, dot(n, -dir))) * 1.7;
}
