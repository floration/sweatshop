// city.glsl - what the buildings of a city are made of, and everything on them (src/city.h). Included by mesh.frag, called once.
// p: in meters from the middle of its block, but y over the ground. c: how far along a wall, how many panels it has, whose wall it is, what it is (CT_). code: 127 * that minus 1 is the open window in it
const float GROUND_H = 3.4, FLOOR_H = 2.9;
vec3 townMat(vec3 p, vec3 n, vec4 c, float code, inout float wet) {
    int m = int(c.a*15.9375), sd = int(c.b*255.0 + 0.5), cols = int(c.g*255.0 + 0.5); float y = p.y; bool up = abs(n.y) > 0.6;
    vec2 q = texel(up ? p.xz : vec2(dot(p.xz, normalize(vec2(-n.z, n.x) + vec2(1e-5, 0.0))) + float(sd)*3.7, y)); float g = grit(q, 1.0/64.0, 301), g2 = grit(q, 1.0/21.0, 302), r = rough(q*1.7, 303); wet = 0.0;
    if (m == 1) {   // snow: soft, a little dirty, sparkling up close
        float d = smoothstep(0.50, 0.66, r + 0.06*(g2 - 0.5)); return mix(vec3(0.415, 0.465, 0.492), vec3(0.235, 0.272, 0.295), d*(up ? 0.5 : 0.8))*(0.84 + 0.14*g + 0.12*g2) + 0.10*speck(q, 1.0/64.0, 0.02, 305); }
    if (m == 3) return vec3(0.012, 0.013, 0.014)*(0.5 + g);
    if (m == 11) return vec3(0.020);
    if (m == 6) {   // tire tracks, pressed down and half melted
        float L = c.g*255.0, a = length(p.xz), x = (c.r - 0.5)*2.5 + 0.22*(vnoise(q*0.16, 256, 306) - 0.5), t = abs(abs(x) - 0.74), w = 0.15 + 0.14*(r - 0.5) + 0.05*(g2 - 0.5), e = smoothstep(0.0, 5.0, L*0.5 - a - 1.0 + 3.0*(r - 0.5));
        if (t > w*e || r + 0.10*(g - 0.5) > 0.60) discard; float tread = mix(0.5, step(0.5, fract((q.x + q.y)*7.0)), seen(0.1)); wet = 0.7; return mix(vec3(0.085, 0.088, 0.090), vec3(0.25, 0.265, 0.28), smoothstep(0.35, 1.0, t/w)*0.7 + 0.25*tread*(1.0 - t/w))*(0.75 + 0.5*g); }
    if (m == 8) {   // a cover over a drain: warm, so nothing stays on it
        vec2 d = c.rg - 0.5; float l = length(d)*2.0; if (l > 0.86 + 0.5*(r - 0.5)) discard; vec2 k = abs(fract(d*9.0) - 0.5); wet = 0.8; if (l > 0.72) return vec3(0.060, 0.062, 0.063)*(0.6 + 0.8*g); return vec3(0.050, 0.047, 0.044)*(0.5 + 0.9*g2)*(0.55 + 0.9*step(0.16, max(k.x, k.y)))*(1.0 - 0.7*step(0.66, l)); }
    if (m == 9) { float h = mod(y - 3.3, 2.9), x = abs(fract(c.r*float(cols)) - 0.5); if (!(h > 0.985 || abs(h - 0.52) < 0.022 || h < 0.07 || x > 0.465)) discard; return mix(vec3(0.030, 0.029, 0.028), vec3(0.075, 0.042, 0.028), smoothstep(0.45, 0.60, r))*(0.6 + 0.7*g) + (h > 1.02 ? vec3(0.28, 0.30, 0.32) : vec3(0.0)); }
    if (m == 10) { if (abs(c.r - 0.5) < 0.42 && fract(y/0.29) > 0.17) discard; return mix(vec3(0.030, 0.029, 0.028), vec3(0.075, 0.042, 0.028), smoothstep(0.45, 0.60, r))*(0.6 + 0.7*g); }
    float run = vnoise(vec2(q.x*1.9, q.y*0.22), 256, 307)*0.55 + vnoise(vec2(q.x*8.0, q.y*0.40), 256, 308)*0.45, low = vnoise(q*0.35, 256, 309);
    if (m == 4) { vec3 k = mix(vec3(0.060, 0.064, 0.066), vec3(0.090, 0.050, 0.032), smoothstep(0.44, 0.62, r*0.7 + run*0.3)); return k*(0.55 + 0.5*g + 0.3*g2); }
    if (m == 7) { vec3 k = sd >= 200 ? vec3(0.235, 0.238, 0.230) : mix(vec3(0.140, 0.155, 0.160), vec3(0.165, 0.140, 0.120), hash(ivec3(sd, 1, 311))); if (sd >= 200 && !up) k *= mix(1.0, 0.45 + 0.75*step(0.4, fract(y*17.0)), seen(0.06)*step(0.15, c.r)*step(c.r, 0.62)); k = mix(k, vec3(0.085, 0.052, 0.036), smoothstep(0.52, 0.66, r)); return k*(1.0 - 0.55*smoothstep(0.45, 0.72, run))*(0.62 + 0.34*g + 0.25*g2); }
    if (m == 2) return vec3(0.150, 0.155, 0.155)*(0.45 + 0.5*r + 0.25*g)*(1.0 - 0.5*smoothstep(0.45, 0.70, run));
    // ---- a wall: panels with a window each, every one cast, stained and patched on its own
    int style = sd & 3; float u = c.r*float(max(cols, 1)), col = floor(u), fu = fract(u), px = (fu - 0.5)*3.1; bool street = y < GROUND_H; float fl_ = street ? -1.0 : floor((y - GROUND_H)/FLOOR_H), fy = street ? y : y - GROUND_H - fl_*FLOOR_H;
    ivec3 id = ivec3(int(col) + sd*64, int(fl_) + 8, 320); float a = hash(id), b = hash(id + ivec3(0, 0, 1)), e = hash(id + ivec3(0, 0, 2)); bool blank = m == 5;
    vec3 k = style == 0 ? mix(vec3(0.118, 0.142, 0.152), vec3(0.172, 0.186, 0.188), a) : style == 1 ? mix(vec3(0.150, 0.138, 0.120), vec3(0.112, 0.114, 0.112), a) : style == 2 ? vec3(0.105, 0.062, 0.050) : mix(vec3(0.082, 0.098, 0.106), vec3(0.122, 0.130, 0.130), a);
    if (style == 2) { vec4 br = bricks(q, vec2(0.25, 0.083), 0.012, 312, true); float s = seen(0.083); k = mix(vec3(0.088, 0.060, 0.052), mix(mix(vec3(0.120, 0.060, 0.044), vec3(0.062, 0.046, 0.044), br.x), vec3(0.105, 0.102, 0.096), br.y), s); }
    else if (style == 1) { vec2 t = abs(fract(q/0.145) - 0.5); float s = seen(0.145); k *= 1.0 + s*(0.22*(hash(ivec3(ivec2(floor(q/0.145)) & 4095, 313)) - 0.5) - 0.40*step(0.455, max(t.x, t.y))); }
    float ex = min(fu, 1.0 - fu)*3.1, ey = street ? 1.0 : min(fy, FLOOR_H - fy);
    if (style != 2) { k *= 0.90 + 0.20*b*step(ex, 9.0); k *= 1.0 - 0.72*(1.0 - smoothstep(0.014, 0.040, min(ex, ey)*(1.0 + 0.0*fu) + 0.012*(g - 0.5))); k *= 1.0 - 0.30*(1.0 - smoothstep(0.03, 0.22, ey + 0.20*(r - 0.5))); }   // the joints between them, and what has run into those
    k *= 0.52 + 0.62*r + 0.20*(low - 0.5) + 0.20*(g - 0.5) + 0.14*(g2 - 0.5); k *= 1.0 - 0.46*smoothstep(0.50, 0.76, run + 0.30*(r - 0.5)); k = mix(k, vec3(0.19, 0.195, 0.19)*(0.7 + 0.5*g), 0.34*smoothstep(0.66, 0.80, run)*smoothstep(0.5, 0.7, low));
    if (e < 0.07 && !street) k = mix(k, vec3(0.185, 0.175, 0.160)*(0.6 + 0.6*r), 0.55*step(abs(px), 1.1)*step(abs(fy - 1.4), 1.0));   // patched up
    if (!blank) {
        if (street) {   // down here they've been bricked or boarded up
            float w = code < -0.005 ? 9.0 : abs(px), h = y; if (a < 0.55 && w < 0.78 && h > 0.95 && h < 2.45) { bool in_ = w < 0.70 && h > 1.03 && h < 2.37; if (!in_) k *= 1.35; else if (b < 0.5) { vec4 br = bricks(q, vec2(0.39, 0.19), 0.016, 314, true); k = vec3(0.150, 0.150, 0.146)*(0.5 + 0.35*br.x + 0.5*r)*(1.0 - 0.45*br.y*seen(0.19)); } else { float s = (h - 1.03)/0.168, f = fract(s); k = mix(vec3(0.115, 0.088, 0.064), vec3(0.080, 0.070, 0.060), hash(ivec3(int(s), sd, 315)))*(0.45 + 0.9*vnoise(vec2(q.x*3.0, q.y*40.0), 256, 316)); k *= f < 0.09 ? 0.25 : 1.0; } k *= in_ ? smoothstep(-0.05, 0.16, 2.37 - h)*0.5 + 0.5 : 1.0; }
            else if (a > 0.90 && w < 0.34 && abs(h - 2.55) < 0.22) k = vec3(0.045)*(0.5 + 1.4*step(0.5, fract(h*14.0))*seen(0.07));   // a vent
            float foot = exp(-y*1.5); k *= 1.0 - 0.60*foot; k = mix(k, vec3(0.150, 0.180, 0.198)*(0.7 + 0.5*g), smoothstep(0.50, 0.62, r + 0.16*(g2 - 0.5) + 0.34*exp(-y*3.2) - 0.16)*exp(-y*1.9)*step(0.4, v.town.y)); if (abs(y - 0.62) < 0.03 && style != 2) k *= 0.55; }
        else {
            int hc = int(code*127.0 + 0.5) - 1; bool hole = hc >= 0 && int(col) == hc/3 && int(fl_) == hc % 3; if (hole || b > 0.10) {
                float w = abs(fu - 0.5)/0.21, h = (fy - 0.95)/1.35; if (w < 1.0 && h > 0.0 && h < 1.0) {
                    if (hole) discard; float bx = abs(px), fr = min((1.0 - w)*0.65, min(h, 1.0 - h)*1.35); bool two = e > 0.35; float mid_ = two ? abs(px + (e > 0.7 ? 0.22 : 0.0)) : 1.0;
                    if (fr < 0.060 || mid_ < 0.032) k = vec3(0.205, 0.210, 0.205)*(0.45 + 0.5*r + 0.3*g)*(fr < 0.018 ? 0.35 : 1.0);
                    else { float cur = a < 0.42 ? smoothstep(0.35, 0.65, vnoise(vec2(px*13.0 + e*50.0, e*9.0), 256, 318)) : 0.0; k = mix(vec3(0.013, 0.016, 0.018), vec3(0.070, 0.072, 0.068), cur*0.8*step(a*1.6, h + 0.25)); k *= 1.0 - 0.65*smoothstep(0.80, 1.0, h); k += v.air.rgb*0.05*smoothstep(0.35, 0.75, vnoise(vec2(px*1.3 + b*20.0, fy*0.9 + px*0.8), 256, 319)); if (b > 0.93) k = mix(k, vec3(0.10, 0.082, 0.062)*(0.5 + r), step(0.1, fract(h*6.0))); wet = 0.9; } }
                else if (w < 1.16 && h < 0.0 && h > -0.085) k = h > -0.030 ? vec3(0.40, 0.43, 0.46)*(0.25 + 0.75*v.town.y) : vec3(0.155, 0.158, 0.155)*(0.5 + 0.7*r);   // the sill, with snow on it
                else if (w < 1.05 && h <= -0.085) k *= 1.0 - 0.62*smoothstep(0.40, 0.66, vnoise(vec2(px*8.0 + e*30.0, fy*0.5), 256, 321) + 0.10*(r - 0.5))*smoothstep(-0.72, -0.10, h); } } }   // and what has run down from it
    else if (street) k *= 1.0 - 0.60*exp(-y*1.5);
    return k*vec3(1.75, 2.05, 2.15); }
