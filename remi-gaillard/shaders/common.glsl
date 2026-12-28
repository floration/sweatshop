// shared by every shader: the view, noise, the sky, and the finishing touches every pixel gets
layout(set = 0, binding = 0) uniform View {
    mat4 vp;
    mat4 svp;       // the sun's view of the level, for the shadow map
    vec4 cam;       // xyz eye, w time
    vec4 camR;      // xyz right, w tan(half fov x)
    vec4 camU;      // xyz up, w tan(half fov y)
    vec4 camF;      // xyz forward, w level
    vec4 fog;       // x start, y end, zw picture size
    vec4 skyTop;    // rgb
    vec4 skyHor;    // rgb
    vec4 sun;       // xyz direction to the sun, w sky light
    vec4 sunCol;    // rgb
    vec4 sh;        // x one texel in uv, y one texel in meters, z 1 = turf without its stripes, for the self-test
    vec4 grass;     // x full density out to here, y blades end here, z amount (0 = off), w blade length scale
    vec4 press[8];  // balls and boots that bend the blades: xyz, w radius
    vec4 knock[4];  // where the mesh fence was hit: xyz, w how far it stands out there right now, toward the pitch
    vec4 bone[192]; // the reading man: three rows for each of his bones, from the bone's own space to the world
} U;

uint pcg(uint v) { uint s = v * 747796405u + 2891336453u; uint w = ((s >> ((s >> 28u) + 4u)) ^ s) * 277803737u; return (w >> 22u) ^ w; }
float h01(uint v) { return float(pcg(v)) * (1.0 / 4294967296.0); }
float h21(vec2 t) { uvec2 q = uvec2(ivec2(floor(t)) + 32768); return h01(q.x * 73856093u ^ q.y * 19349663u); }
float vnoise(vec2 p) { vec2 i = floor(p), f = p - i; f = f * f * (3.0 - 2.0 * f); return mix(mix(h21(i), h21(i + vec2(1, 0)), f.x), mix(h21(i + vec2(0, 1)), h21(i + vec2(1, 1)), f.x), f.y); }
float fbm(vec2 p) { return vnoise(p) * 0.55 + vnoise(p * 2.07 + 13.1) * 0.3 + vnoise(p * 4.13 + 7.7) * 0.15; }

vec3 lin(vec3 c) { return pow(c, vec3(2.2)); }      // colors are picked as they look, light is added up as it is
vec3 skyBase(vec3 d) { vec3 c = mix(lin(U.skyHor.rgb), lin(U.skyTop.rgb), pow(clamp(d.y, 0.0, 1.0), 0.55)) * 1.5; float s = max(dot(d, U.sun.xyz), 0.0); return c + U.sunCol.rgb * (pow(s, 10.0) * 0.045 + pow(s, 90.0) * 0.10); }
// what a shiny thing sees: the sky above, green ground below
bool favela() { return abs(U.camF.w - 2.0) < 0.5; }      // there the ground is concrete and brick, not grass
vec3 around(vec3 d, float rough) { return mix((favela() ? vec3(0.075, 0.065, 0.055) : vec3(0.045, 0.085, 0.025)) *(U.sunCol.r + 0.6), skyBase(vec3(d.x, max(d.y, 0.0), d.z)), smoothstep(-0.10 - rough * 0.5, 0.10 + rough * 0.5, d.y)); }
// the light that comes from everywhere: blue-white from above, green from the grass below
vec3 ambient(vec3 n) { return mix(favela() ? vec3(0.33, 0.28, 0.23) : vec3(0.25, 0.29, 0.17), vec3(0.62, 0.78, 1.0), n.y * 0.5 + 0.5) * U.sun.w; }

vec3 finish(vec3 c, vec3 p) {
    vec3 v = p - U.cam.xyz; float d = length(v), f = clamp((d - U.fog.x) / max(U.fog.y - U.fog.x, 1.0), 0.0, 1.0);
    return mix(c, skyBase(normalize(vec3(v.x, max(v.y, 0.0) + 0.02 * d, v.z))), f * f * 0.85);
}
vec3 screen(vec3 c) {      // light to picture: a film-like curve, straight in the shader that draws the thing. Nothing after this changes a color
    c *= 0.47; c = (c * (2.51 * c + 0.03)) / (c * (2.43 * c + 0.59) + 0.14); return pow(clamp(c, 0.0, 1.0), vec3(1.0 / 2.2));
}
