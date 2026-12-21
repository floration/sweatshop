// common.glsl - the one uniform block every pass reads, and the shared samplers.
layout(set = 0, binding = 0) uniform View {
    mat4 vp; mat4 shadow;
    vec4 cam, camR, camU, camF;            // cam.w = time, camR.w = tan x, camU.w = tan y
    vec4 fogCol, fogP, skyTop, skyHor;     // fogCol.w density, fogP.x height base, fogP.y height falloff, skyTop.w stars, skyHor.w moon
    vec4 sun, sunCol, ambCol, misc;        // sun.w ambient, sunCol.w shadow strength, misc.zw atlas size
    vec4 spotPos, spotDir, spotCol, clouds;
    vec4 lp[16]; vec4 lc[16];
    vec4 mat[160];                         // 40 materials x 4
    vec4 post[8];
} U;
layout(set = 0, binding = 1) uniform sampler2DShadow shadowMap;
layout(set = 0, binding = 2) uniform sampler2D sceneTex;
layout(set = 0, binding = 3) uniform sampler2D atlasN;
layout(set = 0, binding = 4) uniform sampler2D atlasL;

float h3(vec3 p) { p = fract(p * 0.3183099 + 0.1); p *= 17.0; return fract(p.x * p.y * p.z * (p.x + p.y + p.z)); }
float n3(vec3 x) {
    vec3 i = floor(x), f = fract(x); f = f * f * (3.0 - 2.0 * f);
    return mix(mix(mix(h3(i), h3(i + vec3(1, 0, 0)), f.x), mix(h3(i + vec3(0, 1, 0)), h3(i + vec3(1, 1, 0)), f.x), f.y),
               mix(mix(h3(i + vec3(0, 0, 1)), h3(i + vec3(1, 0, 1)), f.x), mix(h3(i + vec3(0, 1, 1)), h3(i + vec3(1, 1, 1)), f.x), f.y), f.z);
}
float h12(vec2 p) { vec3 p3 = fract(vec3(p.xyx) * 0.1031); p3 += dot(p3, p3.yzx + 33.33); return fract((p3.x + p3.y) * p3.z); }
vec3 skyCol(vec3 d) {
    vec3 c = mix(U.skyHor.rgb, U.skyTop.rgb, smoothstep(-0.05, 0.6, d.y));
    c = mix(c, U.fogCol.rgb, smoothstep(0.02, -0.25, d.y));
    return c + U.sunCol.rgb * pow(max(dot(d, U.sun.xyz), 0.0), 30.0) * 0.4;
}
