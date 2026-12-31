#version 450
layout(set=0,binding=0) uniform sampler2D scene; layout(set=0,binding=1) uniform sampler2D scope; layout(set=0,binding=2) uniform sampler2D depthT; layout(set=0,binding=3) uniform sampler2D hist;   // hist: last frame's output
// a: scope cx,cy,radius,on   b: res, time, palette   c: death, flash, blackout, scope snow
// d: depth view, gradient map, dither mode, cell size   e: contrast, brightness, posterize levels, near   g: far
// g: far, datamosh, tan x, tan y   q: camera turn since last frame (quaternion)   t: camera shift since last frame, in last frame's view axes
layout(push_constant) uniform P { vec4 a; vec4 b; vec4 c; vec4 d; vec4 e; vec4 g; vec4 q; vec4 t; } p;
layout(location=0) out vec4 o;
float h(vec2 q, float t) { uvec2 u = uvec2(q); uint x = u.x*1597334677u ^ u.y*3812015801u ^ uint(t*60.0)*2798796415u; x ^= x>>15; x *= 0x85ebca6bu; x ^= x>>13; return float(x>>8)/16777216.0; }
float vnoise1(float x) { float i = floor(x), k = fract(x); k = k*k*(3.0 - 2.0*k); return mix(h(vec2(i, 77.0), 0.0), h(vec2(i + 1.0, 77.0), 0.0), k); }
const float B[16] =float[](0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5);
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
    if (i == 8) return g4(vec3(0.005,0.030,0.012), vec3(0.03,0.24,0.07), vec3(0.22,0.78,0.24), vec3(0.86,1.00,0.80), t);   // the night vision goggles
    return vec3(clamp(t,0.0,1.0));                                                                                  // mono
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
    vec2 q = (f/p.b.xy - 0.5); q.x *= min(p.b.x/p.b.y, 1.9)/1.6; float vig = 1.0 - smoothstep(0.22, 0.85, length(q))*(p.b.w > 5.0 ? 0.14 : 0.62);   // panoptik's white room (palette + 10) stays white into the corners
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
// ---- the TV station between games: colour bars and READY?, then a blue slate and FIGHT!, played off a worn tape on an old set.
// The tape is touch-grass's VHS: brightness and colour low-passed separately along each line (colour far worse, and late), a wobbling
// timebase, dropouts, head switching at the bottom. The letters are part of the recorded picture, so they smear with it.
// p.q: x 0 snow, 1 READY?, 2 FIGHT!   y glitch 0..1   z the word is lit   w the tape counter, seconds
const int FNT[320] = int[](   // ASCII 32..95, 5 columns each, bit 0 at the top
    0,0,0,0,0, 0,0,0x5F,0,0, 0,7,0,7,0, 0x14,0x7F,0x14,0x7F,0x14, 0x24,0x2A,0x7F,0x2A,0x12, 0x23,0x13,0x08,0x64,0x62, 0x36,0x49,0x56,0x20,0x50, 0,0x08,0x07,0x03,0,
    0,0x1C,0x22,0x41,0, 0,0x41,0x22,0x1C,0, 0x2A,0x1C,0x7F,0x1C,0x2A, 8,8,0x3E,8,8, 0,0x80,0x70,0x30,0, 8,8,8,8,8, 0,0,0x60,0x60,0, 0x20,0x10,8,4,2,
    0x3E,0x51,0x49,0x45,0x3E, 0,0x42,0x7F,0x40,0, 0x72,0x49,0x49,0x49,0x46, 0x21,0x41,0x49,0x4D,0x33, 0x18,0x14,0x12,0x7F,0x10, 0x27,0x45,0x45,0x45,0x39, 0x3C,0x4A,0x49,0x49,0x31, 0x41,0x21,0x11,9,7,
    0x36,0x49,0x49,0x49,0x36, 0x46,0x49,0x49,0x29,0x1E, 0,0,0x14,0,0, 0,0x40,0x34,0,0, 0,8,0x14,0x22,0x41, 0x14,0x14,0x14,0x14,0x14, 0,0x41,0x22,0x14,8, 2,1,0x59,9,6,
    0x3E,0x41,0x5D,0x59,0x4E, 0x7C,0x12,0x11,0x12,0x7C, 0x7F,0x49,0x49,0x49,0x36, 0x3E,0x41,0x41,0x41,0x22, 0x7F,0x41,0x41,0x41,0x3E, 0x7F,0x49,0x49,0x49,0x41, 0x7F,9,9,9,1, 0x3E,0x41,0x49,0x49,0x7A,
    0x7F,8,8,8,0x7F, 0,0x41,0x7F,0x41,0, 0x20,0x40,0x41,0x3F,1, 0x7F,8,0x14,0x22,0x41, 0x7F,0x40,0x40,0x40,0x40, 0x7F,2,0x1C,2,0x7F, 0x7F,4,8,0x10,0x7F, 0x3E,0x41,0x41,0x41,0x3E,
    0x7F,9,9,9,6, 0x3E,0x41,0x51,0x21,0x5E, 0x7F,9,0x19,0x29,0x46, 0x26,0x49,0x49,0x49,0x32, 1,1,0x7F,1,1, 0x3F,0x40,0x40,0x40,0x3F, 0x1F,0x20,0x40,0x20,0x1F, 0x3F,0x40,0x38,0x40,0x3F,
    0x63,0x14,8,0x14,0x63, 3,4,0x78,4,3, 0x61,0x59,0x49,0x4D,0x43, 0,0x7F,0x41,0x41,0x41, 2,4,8,0x10,0x20, 0,0x41,0x41,0x41,0x7F, 4,2,1,2,4, 0x40,0x40,0x40,0x40,0x40);
const int TXT[21] = int[](82,69,65,68,89,63,  70,73,71,72,84,33,  67,72,32,54,52,  80,76,65,89);   // READY? FIGHT! CH 64, PLAY
bool dotAt(int ch, ivec2 c) { return ch > 32 && ch < 96 && c.x >= 0 && c.x < 5 && c.y >= 0 && c.y < 7 && ((FNT[(ch - 32)*5 + c.x] >> c.y) & 1) == 1; }
bool glyphAt(int ch, vec2 q) {   // the 5x7 matrix doubled to 10x14 with its diagonals filled in: how teletext and VCR character generators rounded their letters
    ivec2 c = ivec2(floor(q)); if (dotAt(ch, c)) return true;
    ivec2 d = ivec2(fract(q.x) < 0.5 ? -1 : 1, fract(q.y) < 0.5 ? -1 : 1); return dotAt(ch, c + ivec2(d.x, 0)) && dotAt(ch, c + ivec2(0, d.y)) && !dotAt(ch, c + d); }
bool textAt(int id, vec2 q) {   // q in matrix dots from the top left, 6 to a letter. id: 0 READY? 1 FIGHT! 2 CH 64 3 PLAY 4 the tape counter
    if (q.x < 0.0 || q.y < 0.0 || q.y >= 7.0) return false; int i = int(q.x/6.0), n = id < 2 ? 6 : id == 2 ? 5 : id == 3 ? 4 : 10; if (i >= n) return false; int ch;
    if (id == 4) { int s = int(p.q.w); ch = i == 0 ? 83 : i == 1 ? 80 : i == 2 ? 32 : i == 3 ? 48 + (s/3600)%10 : (i == 4 || i == 7) ? 58 : i == 5 ? 48 + (s/600)%6 : i == 6 ? 48 + (s/60)%10 : i == 8 ? 48 + (s/10)%6 : 48 + s%10; }
    else ch = TXT[(id == 0 ? 0 : id == 1 ? 6 : id == 2 ? 12 : 17) + i];
    return glyphAt(ch, vec2(q.x - 6.0*float(i), q.y)); }
bool boldAt(int id, vec2 q) { return textAt(id, q) || textAt(id, q - vec2(0.5, 0.0)); }
vec3 colourBars(vec2 u) {   // SMPTE: seven bars, the reversed strip, then -I, white, +Q and black
    const vec3 S7[7] = vec3[](vec3(0.75), vec3(0.75,0.75,0.0), vec3(0.0,0.75,0.75), vec3(0.0,0.75,0.0), vec3(0.75,0.0,0.75), vec3(0.75,0.0,0.0), vec3(0.0,0.0,0.75)); int i = clamp(int(u.x*7.0), 0, 6);
    if (u.y < 0.67) return S7[i]; if (u.y < 0.75) return (i & 1) == 1 ? vec3(0.06) : S7[6 - i];
    return u.x < 0.179 ? vec3(0.0,0.13,0.30) : u.x < 0.357 ? vec3(1.0) : u.x < 0.536 ? vec3(0.20,0.0,0.42) : u.x > 0.786 && u.x < 0.82 ? vec3(0.11) : vec3(0.06); }
vec3 station(vec2 u) {   // the picture as it was recorded
    if (u.x < 0.0 || u.x > 1.0) return vec3(0.0);
    float A = p.b.x/p.b.y; bool go = p.q.x > 1.5; int id = go ? 1 : 0; vec2 m = vec2((u.x - 0.5)*A, u.y - 0.5);
    vec3 c = go ? mix(vec3(0.05,0.10,0.78), vec3(0.02,0.03,0.42), u.y) : colourBars(u);
    vec2 cs = go ? vec2(0.030, 0.044) : vec2(0.021, 0.031); cs *= min(1.0, A*0.84/(cs.x*35.0)); vec2 q = m/cs + vec2(17.5, 3.5);
    if (!go && abs(q.x - 17.5) < 20.5 && abs(q.y - 3.5) < 5.2) c = vec3(0.03);   // the caption's black box, punched into the bars
    if (p.q.z > 0.5 && abs(q.x - 17.5) < 19.5 && abs(q.y - 3.5) < 5.0) {
        if (boldAt(id, q)) c = go ? vec3(1.0, 0.93, 0.25) : vec3(0.96);
        else if (go && boldAt(id, q - vec2(1.0, 0.75))) c = vec3(0.0);   // a hard drop shadow, no outline
    }
    const float K = 0.0075; vec2 tl = (m - vec2(-A*0.5 + 0.11, -0.41))/K, tr = (m - vec2(A*0.5 - 0.11 - 29.0*K, -0.41))/K, br = (m - vec2(A*0.5 - 0.11 - 59.0*K, 0.36))/K;   // the deck's own display
    if (u.y < 0.2 || u.y > 0.8) {
        bool on = textAt(3, tl) || textAt(2, tr) || textAt(4, br) || (tl.x > 26.0 && abs(tl.y - 3.5) < 3.5 - (tl.x - 26.0)*0.7), sh = textAt(3, tl - 1.0) || textAt(2, tr - 1.0) || textAt(4, br - 1.0) || (tl.x > 27.0 && abs(tl.y - 4.5) < 3.5 - (tl.x - 27.0)*0.7);
        if (on) c = vec3(1.0); else if (sh) c = vec3(0.0); }
    return c;
}
vec3 yuvOf(vec3 g) { float y = dot(g, vec3(0.299, 0.587, 0.114)); return vec3(y, (g.b - y)*0.565, (g.r - y)*0.713); }
vec3 rgbOf(vec3 c) { float r = c.x + c.z*1.403, b = c.x + c.y*1.773; return vec3(r, (c.x - 0.299*r - 0.114*b)/0.587, b); }
vec3 tvSet(vec2 f) {
    vec2 res = p.b.xy; float A = res.x/res.y, t = p.b.z, ft = floor(t*30.0)/30.0 + 0.004, gl = clamp(p.q.y, 0.0, 1.0);
    vec2 cc = f/res*2.0 - 1.0; cc *= 1.0 + vec2(0.028, 0.040)*cc.yx*cc.yx; vec2 u = cc*0.5 + 0.5;   // the glass bulges
    vec2 e = (1.0 - abs(cc))*vec2(A, 1.0); float tube = smoothstep(0.0, 0.02, min(e.x, e.y)); if (tube <= 0.0) return vec3(0.0);
    float lines = min(480.0, res.y), line = floor(clamp(u.y, 0.0, 0.9999)*lines), seg = floor(line/9.0);
    float grain = h(vec2(floor(f.x/2.0), line), ft), snow = grain*grain*(0.80 + 0.5*smoothstep(0.85, 1.0, fract(u.y*0.7 - t*1.7))); vec3 c;
    if (p.q.x < 0.5) c = vec3(snow)*vec3(0.92, 0.96, 1.05);   // nothing on this channel
    else {
        float x = u.x, y = u.y;
        x += (vnoise1(line*0.045 + t*40.0) - 0.5)*0.0035;                                                    // the timebase wobbles
        x += exp(-u.y*16.0)*(0.010 + 0.10*gl)*sin(t*5.0 + u.y*9.0);                                           // and the top of the picture bends over
        x += (h(vec2(seg, 3.0), ft) - 0.5)*0.5*gl*step(1.0 - gl*0.75, h(vec2(seg, 9.0), ft));                 // torn in strips when it glitches
        float hs = smoothstep(lines*0.972, lines, line); x += hs*(0.03 + 0.06*h(vec2(line, 7.0), ft));        // head switching
        float band = abs(fract(u.y - t*0.31) - 0.5)*2.0, trk = smoothstep(0.955, 1.0, band); x += trk*0.02*(h(vec2(line, 11.0), ft) - 0.2);   // tracking noise crawling through
        float roll = gl*gl*1.3; y = fract(y + roll); bool blank = roll > 0.02 && y < 0.045;                   // vertical hold slips, the blanking bar goes by
        float sl = 0.6/(240.0*A), sc = 0.6/(30.0*A), Y = 0.0, wy = 0.0; vec2 C = vec2(0.0); float yy = (floor(y*lines) + 0.5)/lines;
        for (int i = -4; i <= 4; i++) { float s = float(i)*0.5, w = exp(-0.5*s*s); Y += yuvOf(station(vec2(x + s*sl, yy))).x*w; C += yuvOf(station(vec2(x + s*sc - 0.0035 - 0.02*gl, yy))).yz*w; wy += w; }
        Y /= wy; C /= wy;
        Y += (yuvOf(station(vec2(x - 0.022, yy))).x - 0.35)*0.09;                                             // a faint ghost off the aerial
        if (blank) { Y = 0.02; C = vec2(0.0); }
        Y += (h(vec2(floor(f.x/3.0), line), ft) - 0.5)*0.10; C += (vec2(h(vec2(floor(f.x/30.0), floor(line/2.0) + 700.0), ft), h(vec2(floor(f.x/30.0), floor(line/2.0) + 1900.0), ft)) - 0.5)*0.07;
        float x0 = h(vec2(line, 21.0), ft), ln = 0.02 + 0.10*h(vec2(line, 22.0), ft);                         // dropouts: oxide missing for a stretch of the line
        if (h(vec2(line, 20.0), ft) < 0.006 + 0.10*gl + 0.35*trk && u.x > x0 && u.x < x0 + ln) { Y = 0.75 + 0.35*grain; C *= 0.1; }
        c = rgbOf(vec3(Y, C*1.1)); c = mix(c, vec3(snow), max(hs*0.65*step(0.4, grain), step(1.0 - gl*0.55, h(vec2(floor(line/3.0), 31.0), ft))));
    }
    c = clamp(c, 0.0, 1.0); c *= 1.0 - 0.17*float(int(f.y) & 1); c *= 0.95 + 0.10*vec3(int(f.x)%3 == 0, int(f.x)%3 == 1, int(f.x)%3 == 2);   // scanlines and the phosphor stripes
    c *= 0.97 + 0.03*sin(u.y*5.0 - t*7.0); c *= 1.0 - 0.32*smoothstep(0.55, 1.45, length(cc)); return clamp(c*1.08, 0.0, 1.0)*tube;   // mains hum, darker corners
}
// ---- being shot, and being nearly dead. p.q: x hit, y how bad you feel, z TV static, all 0..1 (only while g.y is 0)
float lumOf(vec3 c) { return dot(c, vec3(0.30, 0.59, 0.11)); }
vec3 tap(vec2 q) { q = clamp(floor(q), vec2(0.0), p.b.xy - 1.0); return base(ivec2(q), q + 0.5); }
vec3 hurt(vec2 f, out float gray) {
    float hit = p.q.x, t = p.b.z, ft = floor(t*24.0)/24.0 + 0.003, sick = p.q.y*(0.80 + 0.20*pow(0.5 + 0.5*sin(t*6.6), 4.0)), amt = max(hit, sick*0.62);   // the sick one beats like a heart
    vec2 u = f/p.b.xy - 0.5; float edge = smoothstep(0.26, 0.68, length(u*vec2(1.0, 1.12))*1.08); vec2 q = f;
    q += vec2(sin(f.y*0.045 + t*6.1) + 0.6*sin(f.y*0.11 - t*4.3), cos(f.x*0.032 + t*5.3))*edge*amt*vec2(5.0, 4.0);                      // the rim of the picture swims
    float band = floor(f.y/7.0), b2 = floor(f.y/23.0); if (h(vec2(band, 3.0), ft) < hit*0.20 + sick*0.010) q.x += (h(vec2(band, 9.0), ft) - 0.5)*(60.0*hit + 22.0*sick); if (h(vec2(b2, 5.0), ft) < hit*0.16) q.x += (h(vec2(b2, 11.0), ft) - 0.5)*34.0*hit;   // blocks of lines torn sideways
    float wide = (hit*17.0 + sick*6.0)*(0.75 + 0.75*edge); vec2 dir = vec2(0.80, 0.0) + u*1.1; vec3 c = tap(q); float C = lumOf(c), A = 0.0, B_ = 0.0;
    for (int i = 0; i < 6; i++) { float s = (float(i) + 0.6)/6.0; A += lumOf(tap(q - dir*wide*s)); B_ += lumOf(tap(q + dir*wide*s)); } A /= 6.0; B_ /= 6.0;
    float g = 0.44*C + 0.28*(A + B_) + (A - B_)*1.25;                                                                                   // the aberration: a thick light fringe on one side of everything, a dark one on the other, no color in it
    vec3 soft = c; float br = C; for (int i = 0; i < 12; i++) { float a = float(i)*2.399963, r = 1.6 + 1.05*float(i); vec3 k = tap(q + vec2(cos(a), sin(a))*r*(0.55 + 0.75*max(edge, hit*0.6))); soft += k; br = max(br, lumOf(k)*(1.0 - 0.045*float(i))); } soft /= 13.0;
    float blur = clamp(edge*amt*1.5, 0.0, 1.0); g = mix(g, lumOf(soft) + (A - B_)*0.7, blur); c = mix(c, soft, blur);
    float glow = smoothstep(0.42, 0.72, br); g += glow*hit*0.55 + glow*sick*0.10;                                                       // whatever is bright flares up
    float ln = floor(f.y/2.0), x0 = h(vec2(ln, 17.0), ft)*1.3 - 0.3, on = step(h(vec2(ln, 21.0), ft), hit*0.055 + sick*0.0025)*step(x0, u.x + 0.5)*step(u.x + 0.5, x0 + 0.15 + 0.5*h(vec2(ln, 23.0), ft)); g += on*(h(vec2(ln, 25.0), ft) < 0.7 ? 0.38 : -0.30); c += on*0.25*hit;   // a streak here and there
    gray = clamp(hit*1.7 + sick*0.78, 0.0, 1.0); c = mix(c, vec3(g), gray); c *= 1.0 - edge*clamp(amt*1.25, 0.0, 0.92);
    if (p.q.z > 0.001) { float n = h(floor(f/vec2(2.0, 1.0)), t), l2 = h(vec2(ln, 31.0), t); c = mix(c, vec3(n*n*(0.75 + 0.4*l2)), p.q.z*(0.20 + 0.50*edge + 0.35*step(0.93, l2))); gray = max(gray, p.q.z); }
    return c; }
void main() {
    vec2 f = gl_FragCoord.xy; ivec2 px = ivec2(f);
    int dm = int(p.d.z + 0.5), gm = int(p.d.y + 0.5), lv = int(p.e.z + 0.5); float cell = max(1.0, floor(p.d.w + 0.5));
    if (dm > 0 && cell > 1.0) { vec2 cc = (floor(f/cell) + 0.5)*cell; cc = min(cc, p.b.xy - 1.0); px = ivec2(cc); }   // big cells: one colour per cell
    float gray = 0.0; vec3 c = p.g.y == 0.0 && p.q.x + p.q.y + p.q.z > 0.004 ? hurt(vec2(px) + 0.5, gray) : base(px, vec2(px) + 0.5);
    c = (c - 0.5)*p.e.x + 0.5 + p.e.y;   // contrast, brightness
    bool inScope = p.a.w > 0.5 && length(vec2(px) + 0.5 - p.a.xy) < p.a.z + 4.0;   // the thermal scope keeps its own colours: no palette pull, no gradient map over it
    float pull = p.c.x > 1.5 ? (texelFetch(depthT, px, 0).r >= 0.999999 ? 0.10 : p.c.x - 2.0) : p.c.x;   // + 2: a zone without fog, its sky keeps its own colors
    if (pull > 0.001 && !inScope) { vec3 cc = clamp(c, 0.0, 1.0); float sat = max(cc.r, max(cc.g, cc.b)) - min(cc.r, min(cc.g, cc.b)); c = mix(c, afr(cc), pull*(1.0 - gray)*(1.0 - smoothstep(0.55, 0.9, sat))); }
    if (gm == 8 && !inScope) { vec2 w = f/p.b.xy - 0.5; w.x *= p.b.x/p.b.y; float rim = min(length(w - vec2(0.30, 0.0)), length(w + vec2(0.30, 0.0))), n = h(floor(f), p.b.z); c = c*1.5 + (n - 0.5)*0.11 + step(0.9985, h(floor(f/2.0), p.b.z))*0.4; c *= 1.0 - 0.94*smoothstep(0.50, 0.66, rim); }   // goggles: grain, stray sparkles and the edges of two round pictures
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
        vec2 rr = vec2(h(bid + vec2(0.0, 5000.0), p.b.z), h(bid + vec2(5000.0, 0.0), p.b.z)); ivec2 mi = ivec2(floor(mv + rr));   // whole pixels only, rounded up or down by chance: a block moving 0.3 px a frame steps every third frame or so. Plain rounding froze every slow move, worse the higher the frame rate
        vec3 prev = texelFetch(hist, clamp(ivec2(f) - mi, ivec2(0), R), 0).rgb;
        float keep = (mosh > 0.98 || n < 0.7*mosh) ? 1.0 : 0.0;   // held: everything recycles
        o.rgb = mix(o.rgb, prev, keep);
    }
    if (stat > 0.001) o.rgb = mix(o.rgb, tvSet(f), clamp(stat, 0.0, 1.0));   // the TV station between games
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
