#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location=0) in vec3 uv; layout(location=1) in vec4 c; layout(location=2) in vec3 rel; layout(location=0) out vec4 o;
// premultiplied output: alpha 0 = purely additive. uv.z picks the shape: 0 soft disc, 1 streak, 2 solid, 3 lit sphere (a billboard bead), 4 chunky opaque blob (a 6x6 pixel disc),
// 5 to 6 a stain of blood (what's behind the point makes every one different), 7 the surface of an acid puddle, 8 to 9 fire (again every one is different),
// 10 a curtain of fire, 11 an explosion, 11.5 a glow, 12 to 13 a puff. Everything that burns, smokes or bleeds is made of big square texels, moves in steps and has only a few colors: sprites out of the late 90s
vec3 hot(float k) { return k < 0.16 ? vec3(0.26, 0.022, 0.006) : k < 0.34 ? vec3(0.58, 0.085, 0.010) : k < 0.54 ? vec3(0.95, 0.25, 0.022) : k < 0.76 ? vec3(1.20, 0.55, 0.075) : vec3(1.45, 1.10, 0.45); }
vec2 snap(vec2 p, vec2 n) { return (floor((p*0.5 + 0.5)*n) + 0.5)/n*2.0 - 1.0; }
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
    float r_ = length(dFdx(rel))/max(length(dFdx(uv.xy)), 1e-6), tx = clamp(0.055/max(r_, 1e-3), 0.03, 0.5); vec2 g_ = (floor(uv.xy/tx) + 0.5)*tx;   // squares of 5.5 cm
    float seed = fract(uv.z)*97.0, d = length(g_), a = atan(g_.y, g_.x); vec2 p = g_*2.6 + seed;
    float edge = 0.60 + 0.42*(vnoise(p, 256, 41) - 0.5) + 0.30*(vnoise(vec2(a*2.4 + seed, 3.0), 256, 42) - 0.4), in_ = step(d, edge);
    float drops = step(0.80, vnoise(g_*8.0 + seed*3.0, 256, 43))*step(d, 0.90), k = max(in_, drops)*c.a; if (k < 0.02) discard;
    vec3 n = normalize(cross(dFdx(rel), dFdy(rel))); if (dot(n, rel) > 0.0) n = -n; vec3 q = c.rgb*(0.55 + 0.75*floor(vnoise(g_*4.5 + seed, 256, 44)*4.0 + 0.5)/4.0), l, sp = vec3(0.0); built = true;
    if (dark()) l = expose(q*(darkLights(rel, n, 26.0, sp)*2.4 + 0.02) + sp*0.10); else l = q*daylight(n)*1.1 + q*lamps(rel, n)*1.6 + skyCol(reflect(normalize(rel), n))*0.035;
    if (c.g > c.r) {   // not blood but acid: it bubbles, and it shines a little by itself
        vec2 g = g_*5.0 + seed; ivec2 ci = ivec2(floor(g)); float ph = hash(ivec3(ci & 255, 34)), q = fract(v.cam.w*0.9 + ph*9.0), b = length(fract(g) - 0.5); l += c.rgb*(0.16 + 0.10*vnoise(g_*3.0 + v.cam.w*0.35 + seed, 256, 45)); if (ph > 0.45) l += c.rgb*0.55*(1.0 - smoothstep(0.0, 0.10, abs(b - 0.10 - 0.30*q)))*(1.0 - q); }
    vec3 f = dark() ? vec3(0.0) : skyCol(normalize(rel)); o = vec4(mix(l, f, fogAmt(rel, 1.0))*k, k);
}
void flame() {   // a tongue of fire, its root at the bottom of the quad. c.rg: how many texels across and up, c.a: how strong
    vec2 q = snap(uv.xy, max(floor(c.rg), vec2(3.0))); float seed = fract(uv.z)*61.0, t = floor(v.cam.w*14.0 + seed)/14.0, y = q.y*0.5 + 0.5, x = q.x + (vnoise(vec2(y*1.5 - t*2.3, seed), 256, 51) - 0.5)*0.95*y;
    float n = vnoise(vec2(x*1.6 + seed, y*2.0 - t*3.0 + seed), 256, 52)*0.6 + vnoise(vec2(x*3.6 + seed*2.0, y*4.2 - t*5.2), 256, 53)*0.4, w = 0.62*pow(1.0 - y, 0.85)*sqrt(smoothstep(0.0, 0.24, y)) + 0.01;   // like a drop: round at the root, thin at the tip, and nowhere near the quad's edges
    float k = n + 0.72*(1.0 - abs(x)/w) - 0.28*y - 0.42; if (k < 0.0 || y > 0.97) discard;
    float e = (1.0 - fogAmt(rel, 1.5))*c.a; o = vec4(hot(k*1.25)*e, 0.90*e);
}
void curtain() {   // a wall of fire. uv.x: meters along it, uv.y: 0 at the ground, 1 at the top, c.r: how high the picture is there in meters, c.g: how high it may burn here (0..1), c.b: which one. The picture is 1.4 times as high as the fire, so even its longest tips end inside it
    const float TX = 0.095; vec2 q = (floor(vec2(uv.x, uv.y*c.r)/TX) + 0.5)*TX; float t = floor(v.cam.w*14.0)/14.0, y = q.y/max(c.r*c.g/1.4, 0.05), s = c.b*17.0;
    float n = vnoise(vec2(q.x*0.75 + s, q.y*0.55 - t*2.1), 256, 54)*0.42 + vnoise(vec2(q.x*1.9 + s, q.y*1.3 - t*3.9), 256, 55)*0.34 + vnoise(vec2(q.x*4.6, q.y*2.9 - t*6.5), 256, 56)*0.24;
    float k = 0.98 - 1.36*y + (n - 0.5)*1.75; if (k < 0.0) discard; float e = 1.0 - fogAmt(rel, 1.5); o = vec4(hot(k*0.92)*e, 0.93*e);
}
void blast() {   // an explosion: a ball of fire that tears open and turns into smoke. c.r: how far it is, 0..1, c.g: which one, c.b: its size in meters
    float N = clamp(floor(c.b*2.0/0.085), 18.0, 44.0), T = floor(c.r*13.0)/13.0, s = c.g*53.0; vec2 q = snap(uv.xy, vec2(N)); float d = length(q), a = atan(q.y, q.x);
    float n = vnoise(q*2.1 + s - q*T*0.7, 256, 57)*0.5 + vnoise(q*4.7 + s*2.0 - q*T*1.6, 256, 58)*0.32 + vnoise(q*9.5 + s, 256, 59)*0.18, R = 0.42 + 0.56*sqrt(T) + 0.16*(vnoise(vec2(a*1.9 + s, 5.0), 256, 60) - 0.5);
    if (d + (n - 0.42)*0.75 > R || n < (T - 0.42)*1.15 || max(abs(q.x), abs(q.y)) > 0.985) discard; float heat = 1.30 - 1.75*T + (n - 0.5)*1.9 + (R - d)*0.45, f = fogAmt(rel, 1.3);
    vec3 col = heat > 0.10 ? hot(heat*0.85) : vec3(0.085, 0.072, 0.064)*(heat > -0.25 ? 1.5 : 1.0)*(q.y > 0.1 ? 1.35 : 1.0); o = vec4(mix(col, dark() ? vec3(0.0) : skyCol(normalize(rel)), f), 1.0);
}
void puff() {   // smoke, sparks, drops, bits of fire. The small ones are only a square
    float r = length(dFdx(rel))/max(length(dFdx(uv.xy)), 1e-6), N = clamp(floor(r*2.0/0.065), 1.0, 20.0), s = fract(uv.z)*83.0; if (N < 3.0) { o = c; return; }
    vec2 q = snap(uv.xy, vec2(N)); float n = vnoise(q*2.3 + s, 256, 61)*0.65 + vnoise(q*5.0 + s*1.7, 256, 62)*0.35, k = 1.0 - length(q) - (n - 0.30)*0.75; if (k < 0.0) discard;
    float lev = k > 0.50 ? 0.85 : k > 0.22 ? 0.58 : 0.30; o = c.a > 0.0 ? vec4(c.rgb*lev*(q.y + n*0.8 > 0.45 ? 1.30 : 0.92), c.a*lev) : c*lev;
}
layout(std430,set=0,binding=5) readonly buffer Screens { uint P[]; };   // the pictures on the screens (crt.h): 224 by 168 each, as many as there are. Must match render.h
vec3 px(int s, ivec2 i) { if (any(lessThan(i, ivec2(0))) || i.x > 223 || i.y > 167) return vec3(0.0); uint c = P[(s*168 + i.y)*224 + i.x]; vec3 k = vec3(c & 255u, c >> 8 & 255u, c >> 16 & 255u)/255.0; return k*k; }
vec3 dot4(int s, vec2 p, float w) {   // w: how many of its dots one pixel of ours covers
    if (w < 1.0) { vec2 q = p - 0.5; ivec2 i = ivec2(floor(q)); vec2 f = smoothstep(vec2(0.5 - 0.5*w), vec2(0.5 + 0.5*w), fract(q)); return mix(mix(px(s, i), px(s, i + ivec2(1, 0)), f.x), mix(px(s, i + ivec2(0, 1)), px(s, i + ivec2(1, 1)), f.x), f.y); }
    vec3 t = vec3(0.0); float o = w*0.25; for (int k = 0; k < 4; k++) { vec2 q = p + vec2(k & 1, k >> 1)*2.0*o - o; t += px(s, ivec2(floor(q))); } return t*0.25; }
void tube() {   // a tube's picture behind its glass. c.r: how bright, c.g: how badly it's disturbed, c.b: 1 no glass at all, it hangs in your eyes (a vision), c.a: how much of it there is
    int s = clamp(int(uv.z - 20.0 + 0.25), 0, 5); float t = v.cam.w; vec2 q = vec2(uv.x, -uv.y); bool eyes = c.b > 0.5; float r2 = dot(q, q); if (!eyes && c.b > 0.1 && r2 > 1.0) discard; if (!eyes) q *= 1.0 + 0.035*q.yx*q.yx + 0.012*r2; float edge = max(abs(q.x), abs(q.y));
    vec2 p = (q*0.5 + 0.5)*vec2(224.0, 168.0), fw = vec2(length(dFdx(p)), length(dFdy(p))); float w = max(fw.x, fw.y); int row = int(p.y), beat = int(floor(t*17.0));
    float bad = c.g*c.g, tear = hash(ivec3(row/5, beat, 21)); if (tear < bad*0.55) p.x += (hash(ivec3(row/5, beat, 22)) - 0.5)*46.0*c.g; p.x += sin(p.y*0.09 + t*9.0)*bad*5.0 + sin(p.y*0.7 + t*31.0)*(0.10 + bad*1.2); if (hash(ivec3(beat/3, 23, s)) < bad*0.4) p.y = mod(p.y + fract(t*1.7)*168.0, 168.0);
    float sp = eyes ? 1.5 + 5.0*c.g : 0.45 + 3.0*bad; vec3 k = vec3(dot4(s, p + vec2(sp, 0.0), w).r, dot4(s, p, w).g, dot4(s, p - vec2(sp, 0.0), w).b);
    k *= mix(1.0, 0.72 + 0.42*abs(sin(p.y*3.14159)), clamp(1.6 - w*1.4, 0.0, 1.0)); k *= 0.94 + 0.06*sin(t*61.0) + 0.16*smoothstep(0.90, 1.0, fract(uv.y*0.45 + t*0.21));
    float sn = hash(ivec3(ivec2(p), int(t*30.0))); k += vec3(0.75, 0.9, 1.0)*(0.010 + bad*0.55*step(0.72, sn))*sn; k *= c.r;
    if (eyes) { float l = max(k.r, max(k.g, k.b))*(1.0 - smoothstep(0.80, 1.0, edge)); o = vec4(k*c.a*(1.0 - smoothstep(0.80, 1.0, edge)), clamp(l*0.55, 0.0, 1.0)*c.a); return; }
    k *= (1.0 - smoothstep(0.97, 1.0, edge))*(1.0 - 0.30*r2*0.5); vec3 glass = vec3(0.012, 0.015, 0.014) + vec3(0.020, 0.024, 0.024)*smoothstep(0.35, 1.0, uv.y*0.7 - uv.x*0.5);
    o = vec4(mix(k*1.5 + glass, dark() ? vec3(0.0) : skyCol(normalize(rel)), fogAmt(rel, 1.2))*c.a, c.a); }
void main() {
    float a = 1.0; if (uv.z > 19.5) { tube(); return; }
    if (uv.z > 11.9) { puff(); return; } if (uv.z > 11.25) { vec2 q = snap(uv.xy, vec2(uv.z > 11.6 ? 36.0 : 16.0)); float k = 1.0 - dot(q, q); if (k <= 0.0) discard; o = c*(ceil(k*k*5.0)/5.0); return; }
    if (uv.z > 10.9) { blast(); return; } if (uv.z > 9.9) { curtain(); return; } if (uv.z > 7.9) { flame(); return; }
    if (uv.z > 6.5) { acid(); return; } if (uv.z > 4.9) { blood(); return; }
    if (uv.z > 3.5) { vec2 g = (floor((uv.xy * 0.5 + 0.5) * 6.0) + 0.5) / 6.0 * 2.0 - 1.0; if (dot(g, g) > 0.95) discard;
        float sh = g.y > 0.3 ? 1.12 : (g.y < -0.4 ? 0.82 : 1.0); o = vec4(c.rgb * sh, c.a); return; }
    if (uv.z > 2.5) { float r = dot(uv.xy,uv.xy); if (r >= 1.0) discard; vec3 n = vec3(uv.xy, sqrt(1.0-r)); float l = clamp(dot(n, normalize(vec3(-0.45,0.65,0.62))), 0.0, 1.0);
        o = vec4(c.rgb*(0.30 + 0.70*l) + vec3(0.55,0.52,0.48)*pow(l, 14.0)*c.a, c.a); return; }
    if (uv.z < 0.5) { float r = dot(uv.xy,uv.xy); if (r >= 1.0) discard; a = (1.0-r)*(1.0-r); } else if (uv.z < 1.5) a = 1.0 - uv.x*uv.x;
    o = c * a;
}
