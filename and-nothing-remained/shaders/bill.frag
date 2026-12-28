#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location=0) in vec2 uv; layout(location=1) flat in vec4 c; layout(location=2) in vec3 r; layout(location=3) flat in float pic;
layout(location=0) out vec4 o;
// twelve palettes of 256 colors (the enemies', the nine guns', the items', the masked man's), then every picture, a byte a pixel: the enemies' (128x128 each), the guns', the sheet of items (512 wide), the masked man (192x192). S[0]: where the guns' start, S[256]: where the sheet does, S[512]: where the masked man does
layout(std430,set=0,binding=3) readonly buffer Sprites { uint S[]; };
const uint PALS = 3072u, PX = 128u, MPX = 192u;
uint pixel(uint at) { return (S[PALS + (at >> 2)] >> ((at & 3u)*8u)) & 255u; }
void main() {
    bool gun = c.a > 0.5, item = !gun && c.b > 1.5, mask = !gun && !item && c.g > 1.5; uint pal = item ? 10u : mask ? 11u : uint(c.a + 0.5), at;   // c.b 2: something lying around, uv is its place on the sheet. c.g 2..3: the masked man, the rest of it how far he has faded
    if (gun) { uvec2 t = uvec2(clamp(floor(uv), vec2(0.0), c.rg - 1.0)); at = S[0] + uint(pic + 0.5) + t.y*uint(c.r + 0.5) + t.x; }   // c.rg: its size. Past the edge the last row or column goes on
    else if (item) { uvec2 t = uvec2(max(floor(uv), vec2(0.0))); at = S[256] + t.y*512u + t.x; }
    else if (mask) { vec2 g = floor(gl_FragCoord.xy); float fade = c.g - 2.0; if (fade > 0.01 && fract(52.9829189*fract(dot(g, vec2(0.06711056, 0.00583715)) + 0.37*floor(v.cam.w*30.0))) < fade) discard;
        uvec2 t = uvec2(clamp(floor(uv*float(MPX)), 0.0, float(MPX) - 1.0)); at = S[512] + uint(pic + 0.5)*MPX*MPX + t.y*MPX + t.x; }
    else { uvec2 t = uvec2(clamp(floor(uv*float(PX)), 0.0, float(PX) - 1.0)); at = uint(pic + 0.5)*PX*PX + t.y*PX + t.x; }
    uint ix = pixel(at); if (ix == (item ? 255u : 0u)) discard;
    vec3 q = unpackUnorm4x8(S[pal*256u + ix]).rgb;
    if (gun) {   // held right in front of the eye, lit by whatever lights that spot. c.b: the frame with the muzzle flash, which is its own light
        vec3 rel = v.fwd.xyz*0.55 - v.up.xyz*0.2, n = normalize(v.up.xyz*0.6 - v.fwd.xyz*0.8), l; float fire = c.b*smoothstep(0.72, 0.90, max(q.r, max(q.g, q.b)));
        if (dark()) { vec3 sp; l = expose(q*(darkLights(rel, n, 0.0, sp)*2.2 + 0.07)); } else l = q*0.92*dayl()*(1.0 + v.env.y*0.5) + q*lights(rel, n)*1.6;
        o = vec4(mix(l, q, fire), 1); return; }
    float d = length(r), lum = dot(q, vec3(0.35, 0.50, 0.15)); vec3 n = normalize(-r/d + vec3(0.0, 0.5, 0.0));
    if (thermal()) { float T = item ? 0.12 + 0.12*lum : mix(0.16, 0.66, c.r) + (0.10 + 0.55*c.r)*min(lum, 0.5); o = vec4(vec3(mix(T, 0.10, fogAmt(r, 1.0))), 1); return; }   // the thermo sniper's sight. c.r: how warm he still is
    if (!item && !mask && q.r > 0.99 && q.g < 0.15) { o = vec4(mix(q, skyCol(r/d), fogAmt(r, v.fog.y)), 1); return; }   // the lamps in his mask
    if (dark()) { vec3 sp; o = vec4(mix(expose(q*(darkLights(r, n, 0.0, sp)*1.5 + 0.02)), vec3(0.0), fogAmt(r, 1.0)), 1); return; }
    q = q*(item ? 0.80 : mask ? 0.66 : 0.50)*dayl()*(1.0 + v.env.y*1.6) + q*lights(r, n)*1.5;
    o = vec4(mix(q, skyCol(r/d), fogAmt(r, 1.0)), 1);
}
