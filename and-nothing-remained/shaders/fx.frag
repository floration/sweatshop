#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location=0) in vec3 uv; layout(location=1) in vec4 c; layout(location=2) in vec3 rel; layout(location=0) out vec4 o;
// premultiplied output: alpha 0 = purely additive. uv.z picks the shape: 0 soft disc, 1 streak, 2 solid, 3 lit sphere (a billboard bead), 4 chunky opaque blob (a 6x6 pixel disc),
// 5 to 6 a stain of blood (what's behind the point makes every one different), 7 the surface of an acid puddle, 8 to 9 fire (again every one is different)
void acid() {
    vec2 w = v.cam.xz + rel.xz; float t = v.cam.w, d = length(rel); vec3 dir = rel/d;
    float a = vnoise(w*0.9 + vec2(t*0.10, -t*0.07), 256, 31), b = vnoise(w*2.3 + a*1.8 - vec2(t*0.16, t*0.05), 256, 32), e = vnoise(w*7.0 + b*2.0, 256, 33);
    float n = a*0.40 + b*0.40 + e*0.20; vec3 col = mix(vec3(0.030, 0.085, 0.012), vec3(0.170, 0.330, 0.035), smoothstep(0.30, 0.68, n));
    vec2 g = w*2.2; ivec2 ci = ivec2(floor(g)); float ph = hash(ivec3(ci & 255, 34)), T = t*0.5 + ph*9.0, k = fract(T); vec2 at = vec2(hash(ivec3(ci & 255, 35 + int(floor(T)))), hash(ivec3(ci & 255, 77 + int(floor(T)))))*0.5 + 0.25;   // bubbles: they swell and burst
    if (ph > 0.55) { float q = length(fract(g) - at), r = 0.05 + 0.17*k; col = mix(col, vec3(0.34, 0.55, 0.08), (1.0 - smoothstep(0.0, 0.05, abs(q - r)))*(1.0 - k)); }
    float fr = pow(1.0 - clamp(abs(dir.y), 0.0, 1.0), 3.0); vec3 nn = vec3(0.0, 1.0, 0.0);
    vec3 lit = col*(0.30 + 0.85*dayl()) + col*lights(rel, nn)*1.6 + skyCol(normalize(vec3(dir.x, abs(dir.y) + 0.1, dir.z)))*0.35*fr; float al = rel.y < 0.0 ? mix(0.86, 0.97, fr) : 0.75;
    o = vec4(mix(lit, skyCol(dir), fogAmt(rel, 1.0))*al, al);
}
void blood() {
    float seed = fract(uv.z)*97.0, d = length(uv.xy), a = atan(uv.y, uv.x); vec2 p = uv.xy*2.6 + seed;
    float edge = 0.60 + 0.42*(vnoise(p, 256, 41) - 0.5) + 0.30*(vnoise(vec2(a*2.4 + seed, 3.0), 256, 42) - 0.4), in_ = 1.0 - smoothstep(edge - 0.05, edge + 0.02, d);
    float drops = step(0.80, vnoise(uv.xy*8.0 + seed*3.0, 256, 43))*(1.0 - smoothstep(0.78, 0.98, d)), k = max(in_, drops)*c.a; if (k < 0.02) discard;
    vec3 n = normalize(cross(dFdx(rel), dFdy(rel))); if (dot(n, rel) > 0.0) n = -n; vec3 q = c.rgb*(0.55 + 0.75*vnoise(uv.xy*4.5 + seed, 256, 44)), l, sp = vec3(0.0); built = true;
    if (dark()) l = expose(q*(darkLights(rel, n, 26.0, sp)*2.4 + 0.02) + sp*0.10); else l = q*daylight(n)*1.1 + q*lights(rel, n)*1.6 + skyCol(reflect(normalize(rel), n))*0.035;
    if (c.g > c.r) {   // not blood but acid: it bubbles, and it shines a little by itself
        vec2 g = uv.xy*5.0 + seed; ivec2 ci = ivec2(floor(g)); float ph = hash(ivec3(ci & 255, 34)), q = fract(v.cam.w*0.9 + ph*9.0), b = length(fract(g) - 0.5); l += c.rgb*(0.16 + 0.10*vnoise(uv.xy*3.0 + v.cam.w*0.35 + seed, 256, 45)); if (ph > 0.45) l += c.rgb*0.55*(1.0 - smoothstep(0.0, 0.10, abs(b - 0.10 - 0.30*q)))*(1.0 - q); }
    vec3 f = dark() ? vec3(0.0) : skyCol(normalize(rel)); o = vec4(mix(l, f, fogAmt(rel, 1.0))*k, k);
}
void flame() {   // a tongue of fire, its root at the bottom of the quad. c.a: how strong
    float seed = fract(uv.z)*61.0, t = v.cam.w, y = uv.y*0.5 + 0.5, x = uv.x + (vnoise(vec2(y*1.5 - t*2.3, seed), 256, 51) - 0.5)*0.95*y;
    float n = vnoise(vec2(x*1.6 + seed, y*2.0 - t*3.0 + seed), 256, 52)*0.6 + vnoise(vec2(x*3.6 + seed*2.0, y*4.2 - t*5.2), 256, 53)*0.4, w = 0.60*pow(1.0 - y, 0.85)*sqrt(smoothstep(0.0, 0.24, y)) + 0.01;   // like a drop: round at the root, thin at the tip, and nowhere near the quad's edges
    float k = smoothstep(0.34, 0.84, n + 0.66*(1.0 - abs(x)/w) - 0.20*y)*smoothstep(0.0, 0.10, y)*(1.0 - smoothstep(0.86, 1.0, y)); if (k < 0.02) discard;
    vec3 col = mix(mix(vec3(0.75, 0.09, 0.01), vec3(1.25, 0.42, 0.05), smoothstep(0.05, 0.50, k)), vec3(1.5, 1.05, 0.42), smoothstep(0.72, 1.04, k)*(1.0 - 0.7*y)); float e = (1.0 - fogAmt(rel, 1.5))*c.a;
    o = vec4(col*c.rgb*k*e, k*e*0.62);
}
void main() {
    float a = 1.0;
    if (uv.z > 7.9) { flame(); return; }
    if (uv.z > 6.5) { acid(); return; } if (uv.z > 4.9) { blood(); return; }
    if (uv.z > 3.5) { vec2 g = (floor((uv.xy * 0.5 + 0.5) * 6.0) + 0.5) / 6.0 * 2.0 - 1.0; if (dot(g, g) > 0.95) discard;
        float sh = g.y > 0.3 ? 1.12 : (g.y < -0.4 ? 0.82 : 1.0); o = vec4(c.rgb * sh, c.a); return; }
    if (uv.z > 2.5) { float r = dot(uv.xy,uv.xy); if (r >= 1.0) discard; vec3 n = vec3(uv.xy, sqrt(1.0-r)); float l = clamp(dot(n, normalize(vec3(-0.45,0.65,0.62))), 0.0, 1.0);
        o = vec4(c.rgb*(0.30 + 0.70*l) + vec3(0.55,0.52,0.48)*pow(l, 14.0)*c.a, c.a); return; }
    if (uv.z < 0.5) { float r = dot(uv.xy,uv.xy); if (r >= 1.0) discard; a = (1.0-r)*(1.0-r); } else if (uv.z < 1.5) a = 1.0 - uv.x*uv.x;
    o = c * a;
}
