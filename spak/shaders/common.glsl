// Shared by every SPAK shader: one descriptor set (globals, the two baked UniverseBox cube maps, the sun's shadow map,
// the UI font atlas and the resolved HDR scene) and a 16 byte push constant that says which pass is drawing.
layout(set = 0, binding = 0) uniform Globals {
    mat4 vp;        // world -> clip
    mat4 lvp;       // world -> sun shadow clip
    vec4 cam;       // xyz camera position, w time (s)
    vec4 sun;       // xyz direction to the sun, w intensity
    vec4 sunCol;    // rgb sun colour, w night blend (0 day backdrop, 1 night backdrop)
    vec4 camR;      // xyz right, w tan(half fov x)
    vec4 camU;      // xyz up, w tan(half fov y)
    vec4 camF;      // xyz forward, w exposure
    vec4 misc;      // x sin(horizon dip), y shadow texel size, z ambient strength, w reflection strength
    vec4 misc2;     // x sun disk visibility, y grid alpha, z hologram time, w cube max lod
} g;
layout(set = 0, binding = 1) uniform samplerCube skyDay;
layout(set = 0, binding = 2) uniform samplerCube skyNight;
layout(set = 0, binding = 3) uniform sampler2DShadow shadowMap;
layout(set = 0, binding = 4) uniform sampler2D fontTex;
layout(set = 0, binding = 5) uniform sampler2D hdrTex;
layout(push_constant) uniform PC { vec4 mode; } pc;

vec3 skyAt(vec3 d, float lod) {
    return mix(textureLod(skyDay, d, lod).rgb, textureLod(skyNight, d, lod).rgb, g.sunCol.w);
}
float hash12(vec2 p) { vec3 p3 = fract(vec3(p.xyx) * 0.1031); p3 += dot(p3, p3.yzx + 33.33); return fract((p3.x + p3.y) * p3.z); }
float hash13(vec3 p3) { p3 = fract(p3 * 0.1031); p3 += dot(p3, p3.zyx + 31.32); return fract((p3.x + p3.y) * p3.z); }
float vnoise3(vec3 p) {
    vec3 i = floor(p), f = fract(p); f = f * f * (3.0 - 2.0 * f);
    return mix(mix(mix(hash13(i), hash13(i + vec3(1, 0, 0)), f.x), mix(hash13(i + vec3(0, 1, 0)), hash13(i + vec3(1, 1, 0)), f.x), f.y),
               mix(mix(hash13(i + vec3(0, 0, 1)), hash13(i + vec3(1, 0, 1)), f.x), mix(hash13(i + vec3(0, 1, 1)), hash13(i + vec3(1, 1, 1)), f.x), f.y), f.z);
}
