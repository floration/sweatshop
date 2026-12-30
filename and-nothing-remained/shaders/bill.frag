#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location=0) in vec2 uv; layout(location=1) flat in vec4 c; layout(location=2) in vec3 r; layout(location=3) flat in float pic;
layout(location=0) out vec4 o;
// thirty-two palettes of 256 colors (the soldier's, the nine guns', the items', the masked man's, the two hazmat suits', the iron warden's, the enforcer's), then every picture, a byte a pixel: the soldier's (128x128 each), the guns', the sheet of items (512 wide), the masked man (192x192), the orange and the white suit (like the soldier), the iron warden (160x160), the enforcer (192x192).
// S[0]: where the guns' start, S[256]: where the sheet does, S[512]: the masked man, S[768] and S[1024]: the suits, S[1280]: the iron warden, S[1536]: the enforcer. A palette's alpha of 254 means it shines by itself: the lamps in a mask
layout(std430,set=0,binding=3) readonly buffer Sprites { uint S[]; };
// then the three creatures: S[1792] the flying torsos (160x160), S[2048] the centipedes (192x192), S[2304] the spiders (144x144)
const uint PALS = 8192u, PXS[9] = uint[9](128u, 192u, 128u, 128u, 160u, 192u, 160u, 192u, 144u);
uint pixel(uint at) { return (S[PALS + (at >> 2)] >> ((at & 3u)*8u)) & 255u; }
void main() {
    bool gun = c.a > 0.5, item = !gun && c.b > 1.5; uint who = uint(c.g*0.5), pal = item ? 10u : who == 0u ? uint(c.a + 0.5) : 10u + who, at; bool mask = !gun && !item && who == 1u;   // c.b 2: something lying around, uv is its place on the sheet. c.g: twice the model (props.h, MD_), plus how far he has faded
    if (gun) { uvec2 t = uvec2(clamp(floor(uv), vec2(0.0), c.rg - 1.0)); pal = uint(c.a + 0.5); at = S[0] + uint(pic + 0.5) + t.y*uint(c.r + 0.5) + t.x; }   // c.rg: its size. Past the edge the last row or column goes on
    else if (item) { uvec2 t = uvec2(max(floor(uv), vec2(0.0))); at = S[256] + t.y*512u + t.x; }
    else { vec2 g = floor(gl_FragCoord.xy); float fade = c.g - 2.0*float(who); if (fade > 0.01 && fract(52.9829189*fract(dot(g, vec2(0.06711056, 0.00583715)) + 0.37*floor(v.cam.w*30.0))) < fade) discard;
        uint n = PXS[min(who, 8u)]; uvec2 t = uvec2(clamp(floor(uv*float(n)), 0.0, float(n) - 1.0)); at = (who == 0u ? 0u : S[256u + 256u*who]) + uint(pic + 0.5)*n*n + t.y*n + t.x; }
    uint ix = pixel(at); if (ix == (item ? 255u : 0u)) discard;
    vec4 full = unpackUnorm4x8(S[pal*256u + ix]); vec3 q = full.rgb;
    if (gun) {   // held right in front of the eye, lit by whatever lights that spot. c.b: the frame with the muzzle flash, which is its own light
        vec3 rel = v.fwd.xyz*0.55 - v.up.xyz*0.2, n = normalize(v.up.xyz*0.6 - v.fwd.xyz*0.8), l; float fire = c.b*smoothstep(0.72, 0.90, max(q.r, max(q.g, q.b)));
        if (dark()) { vec3 sp; l = expose(q*(darkLights(rel, n, 0.0, sp)*2.2 + 0.07)); } else l = q*0.92*dayl()*(1.0 + v.env.y*0.5) + q*lights(rel, n)*1.6;
        o = vec4(mix(l, q, fire), 1); return; }
    float d = length(r), lum = dot(q, vec3(0.35, 0.50, 0.15)); vec3 n = normalize(-r/d + vec3(0.0, 0.5, 0.0));
    if (thermal()) { float T = item ? 0.12 + 0.12*lum : mix(0.16, 0.66, c.r) + (0.10 + 0.55*c.r)*min(lum, 0.5); o = vec4(vec3(mix(T, 0.10, fogAmt(r, 1.0))), 1); return; }   // the thermo sniper's sight. c.r: how warm he still is
    if (full.a < 0.999) { o = vec4(mix(q, skyCol(r/d), fogAmt(r, v.fog.y)), 1); return; }   // the lamps in his mask
    if (dark()) { vec3 sp; o = vec4(mix(expose(q*(darkLights(r, n, 0.0, sp)*1.5 + 0.02)), vec3(0.0), fogAmt(r, 1.0)), 1); return; }
    q = q*(item ? 0.80 : mask ? 0.66 : who >= 6u ? 0.72 : who == 5u ? 0.80 : who == 4u ? 0.64 : 0.50)*dayl()*(1.0 + v.env.y*1.6) + q*lights(r, n)*1.5;
    o = vec4(mix(q, skyCol(r/d), fogAmt(r, 1.0)), 1);
}
