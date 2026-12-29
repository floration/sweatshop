// Shared by every shader: the per-frame uniforms, the voxel window and the light volume.
layout(set = 0, binding = 0) uniform U {
    mat4 vp;        // rotation + projection only: positions are made camera-relative first
    vec4 cam;       // xyz, time
    vec4 right;     // already scaled by tan(fov)
    vec4 up;
    vec4 fwd;       // xyz, znear
    vec4 win;       // lowest valid y, highest valid y, ground y, zfar
    vec4 sun;       // direction, daylight 0..1
    vec4 fog;       // rgb, density
    vec4 target;    // block under the crosshair, crack 0..1 (negative = none)
    vec4 amb;       // rgb, camera medium (0 air, 1 water, 2 lava)
    vec4 skyA;      // zenith rgb, hurt flash
    vec4 skyB;      // horizon rgb, lamp radius
    vec4 post;      // width, height, fade, bloom
    vec4 lp[16];    // point lights: position, radius
    vec4 lc[16];
    uvec4 info[256]; // per block: packed texture layers, flags, emission, height of running liquid in 16ths (0 = a whole block, 256 = bottom slab, 512 = top slab)
} u;
layout(set = 0, binding = 1) uniform usampler3D vol;
layout(set = 0, binding = 2) uniform usampler3D coarse;
layout(set = 0, binding = 3) uniform sampler3D lightVol;
layout(set = 0, binding = 4) uniform sampler2DArray tex;

const uint F_SOLID = 1u, F_RAY = 2u, F_CUT = 4u, F_LIQ = 8u, F_MODEL = 16u, F_OPAQUE = 32u, F_ORE = 64u;

float h31(vec3 p) { p = fract(p * vec3(.1031, .1030, .0973)); p += dot(p, p.yxz + 33.33); return fract((p.x + p.y) * p.z); }

vec3 skyColor(vec3 d) {
    float h = d.y; vec3 c = mix(u.skyB.rgb, u.skyA.rgb, pow(clamp(h, 0.0, 1.0), 0.55));
    float s = max(dot(d, u.sun.xyz), 0.0); float day = u.sun.w;
    c += vec3(1.0, 0.75, 0.45) * (pow(s, 12.0) * 0.22) * smoothstep(-0.1, 0.15, u.sun.y);
    // square sun and moon, to suit the blocks
    vec3 sx = normalize(cross(u.sun.xyz, vec3(0, 0, 1))), sy = cross(sx, u.sun.xyz); vec2 q = vec2(dot(d, sx), dot(d, sy));
    float inSun = step(max(abs(q.x), abs(q.y)), 0.055);
    if (dot(d, u.sun.xyz) > 0.0) c = mix(c, vec3(2.6, 2.2, 1.5), inSun); else { float m = step(max(abs(q.x), abs(q.y)), 0.04); vec2 cr = floor(q * 100.0); c = mix(c, vec3(0.85, 0.9, 1.0) * (h31(vec3(cr, 3.0)) > 0.8 ? 0.75 : 1.0), m); }
    if (h > 0.0) { vec3 g = floor(d * 150.0); float st = step(0.9975, h31(g)); c += vec3(st) * (1.0 - day) * (0.5 + 0.5 * sin(u.cam.w * 2.0 + g.x)); }
    if (h > 0.03) { vec2 p = floor((d.xz / h * 5.0 + u.cam.w * 0.02 + u.cam.xz * 0.004) * 2.0); float n = h31(vec3(floor(p / 5.0), 1.0)) * 0.6 + h31(vec3(floor(p / 2.0), 2.0)) * 0.3 + h31(vec3(p, 5.0)) * 0.1; c = mix(c, u.skyB.rgb * 0.5 + vec3(0.55) * (0.12 + 0.88 * day), smoothstep(0.58, 0.62, n) * smoothstep(0.03, 0.2, h) * 0.55); }
    // far hills past the edge of the plot
    float hill = 0.02 + 0.03 * sin(atan(d.x, d.z) * 7.0) + 0.018 * sin(atan(d.x, d.z) * 17.0 + 1.0); if (h < hill) c = mix(c, vec3(0.20, 0.30, 0.24) * (0.08 + 0.92 * day), 0.55);
    return c;
}
vec3 pointLights(vec3 rel, vec3 n) {
    vec3 s = vec3(0); for (int i = 0; i < 16; i++) { float r = u.lp[i].w; if (r <= 0.0) break; vec3 d = u.lp[i].xyz - rel; float q = length(d); if (q >= r) continue; float a = 1.0 - q / r; s += u.lc[i].rgb * a * a * (0.45 + 0.55 * max(dot(n, d / max(q, 0.01)), 0.0)); }
    return s;
}
// light at an absolute position: rgb is lamps and lava, a is the sky
vec3 volumeLight(vec3 wp) {
    vec4 L = texture(lightVol, wp / 256.0); vec3 b = L.rgb * L.rgb * 1.75;
    float dep = max(u.win.z - wp.y, 0.0); float sk = L.a * L.a * exp(-dep / 260.0);
    return b + sk * (u.skyA.rgb * 0.55 + u.skyB.rgb * 0.45) * 0.85;
}
vec3 applyFog(vec3 c, float t) { return mix(u.fog.rgb, c, exp(-t * u.fog.a)); }
