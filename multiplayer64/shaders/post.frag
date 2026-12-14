#version 450
layout(set=0,binding=0) uniform sampler2D scene; layout(set=0,binding=1) uniform sampler2D scope; layout(set=0,binding=2) uniform sampler2D depthT; layout(set=0,binding=3) uniform sampler2D hist;   // hist: last frame's output
// a: scope cx,cy,radius,on   b: res, time, palette   c: death, flash, blackout, scope snow
// d: depth view, gradient map, dither mode, cell size   e: contrast, brightness, posterize levels, near   g: far
// g: far, datamosh, tan x, tan y   q: camera turn since last frame (quaternion)   t: camera shift since last frame, in last frame's view axes
layout(push_constant) uniform P { vec4 a; vec4 b; vec4 c; vec4 d; vec4 e; vec4 g; vec4 q; vec4 t; } p;
layout(location=0) out vec4 o;
float h(vec2 q, float t) { uvec2 u = uvec2(q); uint x = u.x*1597334677u ^ u.y*3812015801u ^ uint(t*60.0)*2798796415u; x ^= x>>15; x *= 0x85ebca6bu; x ^= x>>13; return float(x>>8)/16777216.0; }
const float B[16] = float[](0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5);
vec3 ember(float t) { t = clamp(t,0.0,1.0);
    vec3 a = vec3(0.020,0.014,0.030), b = vec3(0.155,0.055,0.130), c = vec3(0.62,0.17,0.07), d = vec3(0.98,0.60,0.13), e = vec3(1.0,0.97,0.84);
    return t < 0.22 ? mix(a,b,t/0.22) : t < 0.50 ? mix(b,c,(t-0.22)/0.28) : t < 0.78 ? mix(c,d,(t-0.50)/0.28) : mix(d,e,(t-0.78)/0.22); }
vec3 ironbow(float t) { t = clamp(t,0.0,1.0);   // the thermal scope: deep indigo cold, violet, then hot bodies in red-orange to yellow-white
    vec3 a = vec3(0.025,0.010,0.090), b = vec3(0.150,0.060,0.420), c = vec3(0.420,0.090,0.560), d = vec3(0.880,0.270,0.180), e = vec3(1.000,0.580,0.080), f = vec3(1.000,0.950,0.720);
    return t < 0.18 ? mix(a,b,t/0.18) : t < 0.36 ? mix(b,c,(t-0.18)/0.18) : t < 0.55 ? mix(c,d,(t-0.36)/0.19) : t < 0.78 ? mix(d,e,(t-0.55)/0.23) : mix(e,f,(t-0.78)/0.22); }
vec3 g4(vec3 a, vec3 b, vec3 c, vec3 d, float t) { t = clamp(t,0.0,1.0)*3.0; return t < 1.0 ? mix(a,b,t) : t < 2.0 ? mix(b,c,t-1.0) : mix(c,d,t-2.0); }
vec3 gradient(int i, float t) {
    if (i == 1) return ember(t);
    if (i == 2) return g4(vec3(0.02,0.03,0.08), vec3(0.10,0.22,0.45), vec3(0.45,0.70,0.90), vec3(0.95,0.98,1.00), t);   // frost
    if (i == 3) return g4(vec3(0.02,0.04,0.02), vec3(0.05,0.25,0.08), vec3(0.45,0.85,0.15), vec3(0.92,1.00,0.60), t);   // toxic
    if (i == 4) return g4(vec3(0.08,0.05,0.03), vec3(0.35,0.22,0.12), vec3(0.72,0.56,0.38), vec3(0.98,0.92,0.80), t);   // sepia
    if (i == 5) { t = clamp(t,0.0,1.0); return t < 0.25 ? vec3(0.06,0.22,0.06) : t < 0.5 ? vec3(0.19,0.38,0.19) : t < 0.75 ? vec3(0.55,0.67,0.06) : vec3(0.61,0.74,0.06); }   // four greens
    if (i == 6) return g4(vec3(0.05,0.02,0.12), vec3(0.38,0.08,0.38), vec3(0.95,0.38,0.32), vec3(1.00,0.88,0.55), t);   // dusk
    if (i == 7) return g4(vec3(0.0), vec3(0.15,0.0,0.0), vec3(0.85,0.10,0.05), vec3(1.0,0.95,0.90), t);                 // blood
    return vec3(clamp(t,0.0,1.0));                                                                                   // mono
}
// AFR-32: the house palette. Every colour is pulled part of the way toward its nearest entry (settings: palette pull),
// so the whole game shares one look but keeps some of its texture. Very saturated things (player eyes) are left alone.
const vec3 AFR[32] = vec3[](
    vec3(0xec,0xeb,0xe7), vec3(0xcb,0xc6,0xc1), vec3(0xb2,0x8b,0x78), vec3(0x84,0x70,0x66), vec3(0x69,0x5b,0x59),
    vec3(0x4f,0x42,0x40), vec3(0x35,0x2f,0x2e), vec3(0x72,0x30,0x12), vec3(0x84,0x54,0x25), vec3(0xa7,0x63,0x43),
    vec3(0xdc,0x6a,0x36), vec3(0xf6,0x82,0xbf), vec3(0xd7,0x40,0x60), vec3(0xc5,0x45,0x2b), vec3(0xb0,0x22,0x22),
    vec3(0x8d,0x19,0x31), vec3(0x6a,0x13,0x25), vec3(0x3e,0x19,0x09), vec3(0x40,0x6a,0x3b), vec3(0x76,0x77,0x1d),
    vec3(0x93,0x94,0x46), vec3(0xd3,0xbd,0x46), vec3(0x99,0xe0,0xa8), vec3(0x39,0x9a,0x4d), vec3(0x20,0x4f,0x1a),
    vec3(0x0f,0x2c,0x0c), vec3(0x1a,0x0a,0x01), vec3(0x14,0x26,0x6a), vec3(0x19,0x4f,0x80), vec3(0x20,0x67,0xa7),
    vec3(0x49,0xa3,0xb4), vec3(0x1d,0xe9,0xde));
vec3 afr(vec3 c) { vec3 best = c; float bd = 1e9; for (int i = 0; i < 32; i++) { vec3 q = AFR[i]/255.0, d = (c - q)*vec3(0.30,0.59,0.11); float e = dot(d,d) + dot(c-q,c-q)*0.15; if (e < bd) { bd = e; best = q; } } return best; }
float bayer(ivec2 q, int n) { int v = 0; for (int i = 0; i < n; i++) { int x = (q.x>>i)&1, y = (q.y>>i)&1; v = v*4 + 2*(x^y) + y; } return (float(v) + 0.5)/float(1 << (2*n)); }
// threshold in [0,1) for the dither modes: 1 bayer 2, 2 bayer 4, 3 bayer 8, 4 noise, 5 gradient noise, 6 halftone, 7 lines
float thresh(int m, vec2 f, float cell) {
    vec2 id = floor(f/cell), in_ = fract(f/cell);
    if (m == 1) return bayer(ivec2(id), 1);
    if (m == 2) return bayer(ivec2(id), 2);
    if (m == 3) return bayer(ivec2(id), 3);
    if (m == 4) return h(id, 0.0);
    if (m == 5) return fract(52.9829189*fract(dot(id, vec2(0.06711056, 0.00583715))));
    if (m == 6) { float r = length(in_ - 0.5)*1.4142; return clamp(r*r, 0.0, 0.999); }
    return clamp(abs(in_.y - 0.5)*2.0, 0.0, 0.999);
}
vec3 base(ivec2 px, vec2 f) {
    vec3 c = texelFetch(scene, px, 0).rgb;
    if (p.d.x > 0.5) {   // the z-buffer: near is white, far is black. The hands live in the first 8% of the range
        float D = texelFetch(depthT, px, 0).r, zn = p.e.w, zf = p.g.x;
        if (D < 0.08) c = vec3(1.0); else { float nd = (D - 0.08)/0.92, A = zf/(zf - zn), Bq = -zn*zf/(zf - zn), z = Bq/min(nd - A, -1e-6); c = vec3(1.0 - clamp(log2(1.0 + z)/log2(1.0 + min(zf, 140.0)), 0.0, 1.0)); }
    }
    vec2 q = (f/p.b.xy - 0.5); q.x *= min(p.b.x/p.b.y, 1.9)/1.6; float vig = 1.0 - smoothstep(0.22, 0.85, length(q))*0.62;
    c *= vig; c += (h(f, p.b.z) - 0.5)*0.022; c += vec3(1.0,0.75,0.5)*p.c.y*0.12;
    if (p.a.w > 0.5) {
        vec2 d = f - p.a.xy; float r = length(d), R = p.a.z;
        if (r < R) {
            float t = texelFetch(scope, ivec2(d + R), 0).r;
            float n = h(f, p.b.z) - 0.5, line = h(vec2(1.0, f.y), p.b.z) - 0.5;
            t += n*(0.055 + 0.5*p.c.w) + line*0.018; t *= 1.0 - 0.10*float(px.y & 1);
            if (p.b.w > 1.5) c = vec3(0.95,0.98,0.95)*clamp(0.92 - t*0.95, 0.0, 1.0); else if (p.b.w > 0.5) c = vec3(0.93,1.0,0.95)*clamp(t*1.05 - 0.02, 0.0, 1.0); else c = ironbow(t);
            c *= 1.0 - 0.85*smoothstep(R*0.80, R, r);
        } else if (r < R + 4.0) { float a = 0.5 + 0.5*dot(d/r, vec2(-0.6,-0.8)); c = vec3(0.035) + 0.11*a*smoothstep(R+4.0, R+1.0, r); }
        else c *= mix(0.45, 1.0, smoothstep(R+4.0, R+16.0, r));
    }
    return c;
}
void main() {
    vec2 f = gl_FragCoord.xy; ivec2 px = ivec2(f);
    int dm = int(p.d.z + 0.5), gm = int(p.d.y + 0.5), lv = int(p.e.z + 0.5); float cell = max(1.0, floor(p.d.w + 0.5));
    if (dm > 0 && cell > 1.0) { vec2 cc = (floor(f/cell) + 0.5)*cell; cc = min(cc, p.b.xy - 1.0); px = ivec2(cc); }   // big cells: one colour per cell
    vec3 c = base(px, vec2(px) + 0.5);
    c = (c - 0.5)*p.e.x + 0.5 + p.e.y;   // contrast, brightness
    bool inScope = p.a.w > 0.5 && length(vec2(px) + 0.5 - p.a.xy) < p.a.z + 4.0;   // the thermal scope keeps its own colours: no palette pull, no gradient map over it
    if (p.c.x > 0.001 && !inScope) { vec3 cc = clamp(c, 0.0, 1.0); float sat = max(cc.r, max(cc.g, cc.b)) - min(cc.r, min(cc.g, cc.b)); c = mix(c, afr(cc), p.c.x*(1.0 - smoothstep(0.55, 0.9, sat))); }
    bool quant = dm > 0 || lv >= 2; float L = float(lv >= 2 ? lv : 2) - 1.0;
    float t = dm > 0 ? thresh(dm, f, cell) : 0.5;
    if (gm > 0 && !inScope) {   // the gradient map: dither the brightness, then colour it, so only the ramp's colours show
        float l = clamp(dot(c, vec3(0.3,0.59,0.11)), 0.0, 1.0); if (quant) l = min(floor(l*L + t), L)/L; c = gradient(gm, l);
        if (!quant) c = floor(clamp(c,0.0,1.0)*36.0 + 0.5 + ((B[(px.y&3)*4 + (px.x&3)] + 0.5)/16.0 - 0.5)*0.95)/36.0;
    } else if (quant) c = min(floor(clamp(c,0.0,1.0)*L + t), vec3(L))/L;
    else { float bay = (B[(px.y&3)*4 + (px.x&3)] + 0.5)/16.0 - 0.5; c = floor(clamp(c,0.0,1.0)*36.0 + 0.5 + bay*0.95)/36.0; }   // crushed colour depth with ordered dither: the fog breaks up instead of banding
    o = vec4(clamp(c,0.0,1.0), 1);
    float gy = p.g.y, mosh = gy < 1.5 ? gy : 0.0, stat = gy >= 1.5 ? gy - 2.0 : 0.0;   // g.y: 0..1 the death datamosh, 2 + strength the TV static between games
    if (mosh > 0.001) {   // datamosh after ompuco: the last frame's pixels pushed along by blocky motion vectors, fresh pixels only where a block refreshes
        vec2 res = p.b.xy; ivec2 R = ivec2(res) - 1; vec2 bid = floor(f/8.0); ivec2 bc = clamp(ivec2(bid*8.0 + 4.0), ivec2(0), R);   // 8 px macroblocks: every pixel in one reads the same vector
        vec2 mv = vec2(0.0); float D = texelFetch(depthT, bc, 0).r;
        if (D >= 0.08) {   // camera motion vector: put the block's point back where last frame's camera saw it
            float nd = (D - 0.08)/0.92, zn = p.e.w, zf = p.g.x, A = zf/(zf - zn), Bq = -zn*zf/(zf - zn), z = Bq/min(nd - A, -1e-6);
            vec2 ndc = (vec2(bc) + 0.5)/res*2.0 - 1.0; vec3 v = vec3(ndc.x*p.g.z*z, -ndc.y*p.g.w*z, z);
            vec3 qv = p.q.xyz; vec3 w = v + 2.0*cross(qv, cross(qv, v) + p.q.w*v) + p.t.xyz;
            if (w.z > 0.05) { vec2 pn = vec2(w.x/(p.g.z*w.z), -w.y/(p.g.w*w.z)); mv = (vec2(bc) + 0.5) - (pn*0.5 + 0.5)*res; }
        }
        float n = fract(sin(dot(vec2(p.b.z, bid.x + bid.y*res.x), vec2(12.9898, 78.233)))*43758.5453);
        mv = max(abs(mv) - round(n/1.4)*1e4, 0.0)*sign(mv);   // lossy: about a third of the blocks drop their vector
        vec3 prev = texelFetch(hist, clamp(ivec2(floor(f - mv)), ivec2(0), R), 0).rgb;
        float keep = (mosh > 0.98 || n < 0.7*mosh) ? 1.0 : 0.0;   // held: everything recycles
        o.rgb = mix(o.rgb, prev, keep);
    }
    if (stat > 0.001) {   // TV static between games: chunky snow, a rolling bright bar, torn lines
        float t = p.b.z, roll = fract(f.y/p.b.y*0.7 - t*1.7), tear = (h(vec2(3.0, floor(f.y/3.0)), t) - 0.5)*18.0*step(0.82, h(vec2(9.0, floor(f.y/7.0)), t));
        vec2 cellp = floor((f + vec2(tear, 0.0))/2.0); float s = h(cellp, t); s = s*s*(0.85 + 0.6*smoothstep(0.9, 1.0, roll)) + 0.08*step(0.5, fract(f.y*0.5));
        vec3 sc = vec3(s)*vec3(0.92, 0.95, 1.0); sc = floor(sc*8.0 + 0.5)/8.0;
        o.rgb = mix(o.rgb, sc, clamp(stat, 0.0, 1.0));
    }
    float zap = p.t.w;
    if (zap > 0.001) {   // a strike about to land on you: the picture washes up toward white-teal and fizzes with static, harder the closer you are and the nearer the hit
        float t = p.b.z, z2 = zap*zap;
        vec3 tint = mix(vec3(0.55, 1.0, 0.95), vec3(1.0), z2);
        o.rgb = mix(o.rgb, o.rgb*0.55 + tint*0.6, zap*0.85) + tint*z2*0.35;
        vec2 cellp = floor(f/2.0); float s = h(cellp, t), flick = step(0.55, h(vec2(5.0, 1.0), t));
        float line = step(1.0 - 0.25*zap, h(vec2(7.0, floor(f.y/2.0)), t));   // whole bright scanlines flashing across
        o.rgb += (vec3(s*s)*vec3(0.75, 1.0, 1.0) - 0.15)*zap*(0.35 + 0.25*flick) + tint*line*zap*0.35;
        o.rgb = clamp(o.rgb, 0.0, 1.0);
    }
    o.rgb *= 1.0 - p.c.z;   // the fade to black goes on top of the mosh (while moshing, the CPU sends only this frame's step of the fade, since recycled pixels already carry the rest)
}
