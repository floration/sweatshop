#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location=0) in vec3 rel; layout(location=1) in vec3 n; layout(location=2) in vec3 lp; layout(location=3) flat in vec4 c;
layout(location=4) flat in vec4 misc; layout(location=5) flat in vec4 fl; layout(location=6) flat in vec3 ln;
layout(location=0) out vec4 o;
void main() {
    float d = length(rel); vec3 N = normalize(n), V = rel/d; int mat = int(misc.x + 0.5), sd = int(misc.w); vec3 hs = fl.yzw;
    float sh = mat == 10 ? 1.0 : shadow(rel, N), night = v.env.y, lit_ = v.env.z;
    vec3 L = daylight(N, sh), P = lights(rel, N); vec3 q = c.rgb; vec3 glow = vec3(0);
    bool side = abs(ln.y) < 0.5; float u = abs(ln.x) > 0.5 ? lp.z : lp.x, hu = abs(ln.x) > 0.5 ? hs.z : hs.x;
    if (mat == 1 && side) {            // facade: windows, floor bands, corner piers. The ground floor is row 0
        float cols = max(1.0, floor((hu*2.0-1.2)/2.4)), cw = (hu*2.0-1.2)/cols, fu = (u + hu - 0.6)/cw, fv = (hs.y + lp.y)/3.4; vec2 id = floor(vec2(fu,fv)), f = fract(vec2(fu,fv)); float aa = clamp(d*0.0022, 0.004, 0.5);
        float in_ = step(0.0,fu)*step(fu,cols)*step((id.y+1.0)*3.4, hs.y*2.0); int fs = sd*7 + int(dot(ln, vec3(1,0,3)) + 5.0); float h = hash(ivec3(ivec2(id), fs)), style = hash(ivec3(sd,1,2)); vec2 lo = mix(vec2(0.14,0.22), vec2(0.04,0.34), step(0.6,style)), hi = 1.0 - mix(vec2(0.14,0.20), vec2(0.04,0.16), step(0.6,style));
        vec2 w2 = smoothstep(lo-aa, lo+aa, f)*(1.0 - smoothstep(hi-aa, hi+aa, f)); float w = w2.x*w2.y*in_; vec3 R = reflect(V, N); vec3 gl = air(R)*0.55 + vec3(0.02,0.03,0.05); gl *= 0.75 + 0.45*hash(ivec3(ivec2(id), fs+1));
        // people go to bed and get up again: every window has its own hours
        float hours = hash(ivec3(ivec2(id), fs + 9)), on = step(0.80 - 0.42*lit_*(0.6 + 0.4*sin(hours*6.28 + v.cam.w*0.02)), h)*lit_; vec3 lamp = mix(vec3(1.0,0.72,0.34), vec3(0.55,0.80,0.95)*(0.8 + 0.2*step(0.5, hash(ivec3(int(v.cam.w*4.0), fs, int(id.x))))), step(0.93,h));
        q *= 0.94 + 0.10*hash(ivec3(0,int(id.y),fs)); q *= 1.0 - 0.20*(1.0-smoothstep(0.0,0.06+aa,f.y));
        float det = 1.0 - smoothstep(16.0, 75.0, d), made = hash(ivec3(sd,3,9)); vec3 trim = mix(c.rgb*1.25, vec3(0.86,0.80,0.70), 0.35);
        if (made < 0.45) {             // bricks, with bigger stones up the corners
            vec2 b = vec2(u*2.4 + 64.0, lp.y*5.2 + 640.0); b.x += 0.5*mod(floor(b.y), 2.0); vec2 bf = fract(b); float joint = max(step(bf.x, 0.09), step(bf.y, 0.16)); q *= mix(1.0, (0.88 + 0.22*hash(ivec3(ivec2(floor(b)), fs)))*(1.0 - 0.16*joint), det);
            float pier = 1.0 - in_*step(-0.25,fu)*step(fu,cols+0.25), st = step(0.5, fract(lp.y*0.62)); q = mix(q, trim*(0.90 + 0.12*st), pier*step(hu-0.34-0.26*st, abs(u)));
        } else if (made < 0.72) {      // cast panels, a seam round every window
            vec2 e = min(f, 1.0-f)*vec2(cw,3.4); float seam = 1.0 - smoothstep(0.03, 0.07+aa, min(e.x,e.y)); q *= 1.0 - 0.28*seam*(0.35+0.65*det); q *= 0.95 + 0.09*hash(ivec3(ivec2(id)+7, fs));
        } else {                       // plaster that has come off here and there
            float bare = smoothstep(0.66, 0.72, vnoise(vec2(u*0.55 + float(sd), lp.y*0.42), sd)*0.75 + 0.25*vnoise(vec2(u*2.5, lp.y*2.5), sd+3)); vec2 b = vec2(u*2.4 + 64.0, lp.y*5.2 + 640.0); b.x += 0.5*mod(floor(b.y), 2.0); vec2 bf = fract(b); q = mix(q, vec3(0.50,0.30,0.24)*(0.8 + 0.3*hash(ivec3(ivec2(floor(b)), fs)))*(1.0 - 0.2*det*max(step(bf.x,0.09), step(bf.y,0.16))), bare*0.85);
        }
        q *= 0.90 + 0.16*vnoise(vec2(u*2.7 + float(sd), lp.y*0.23), sd+1);      // what the rain left
        vec2 fr = smoothstep(lo-vec2(0.055,0.045)-aa, lo-vec2(0.055,0.045)+aa, f)*(1.0 - smoothstep(hi+vec2(0.055,0.045)-aa, hi+vec2(0.055,0.045)+aa, f)); q = mix(q, trim, fr.x*fr.y*(1.0-w)*in_*0.8);
        float sill = in_*step(lo.x-0.09, f.x)*step(f.x, hi.x+0.09)*step(lo.y-0.105, f.y)*step(f.y, lo.y-0.04); q = mix(q, trim*1.15, sill*(0.3+0.7*det));
        float near_ = 1.0 - smoothstep(35.0, 95.0, d), inX = (f.x-lo.x)/(hi.x-lo.x), inY = (f.y-lo.y)/(hi.y-lo.y), h2 = hash(ivec3(ivec2(id), fs+2)), h3 = hash(ivec3(ivec2(id), fs+3));
        float cover = h2 < 0.30 ? step(1.0 - (0.2 + 0.6*h3), inY) : h2 < 0.58 ? step(0.5 - (0.16 + 0.2*h3), abs(inX-0.5)) : 0.0; vec3 cloth = mix(vec3(0.72,0.66,0.56), mix(vec3(0.60,0.34,0.30), vec3(0.40,0.50,0.52), step(0.5,h3)), step(0.6, fract(h3*7.0)))*(0.86 + 0.20*step(0.5, fract(h2 < 0.30 ? inY*9.0 : inX*11.0)));
        float bars = style < 0.6 ? max(1.0 - smoothstep(0.02, 0.035+aa*0.4, abs(f.x-0.5)), 1.0 - smoothstep(0.02, 0.03+aa*0.4, abs(inY-0.62)*(hi.y-lo.y))) : 1.0 - smoothstep(0.015, 0.03+aa*0.4, abs(fract(inX*3.0+0.5)-0.5)/3.0);
        // now and then somebody stands at a lit window and looks out
        float who = step(0.90, hash(ivec3(ivec2(id), fs + int(v.cam.w*0.05 + hours*20.0))))*near_, body = smoothstep(0.02, 0.0, max(length((vec2(inX,inY) - vec2(0.42 + 0.02*sin(v.cam.w + h*9.0), 0.52))*vec2(1.0,1.35)) - 0.13, -1.0)) + smoothstep(0.02, 0.0, length((vec2(inX,inY) - vec2(0.42,0.12))*vec2(1.0,0.9)) - 0.26);
        float deep = 1.0 - 0.45*(1.0 - smoothstep(0.0, 0.10, min(inX, 1.0-inY)));
        q = q*(L + P*2.6); vec3 lit = lamp*(1.25 + 0.35*night)*(1.06 - 0.22*(1.0-inY)*near_); lit = mix(lit, lit*cloth*1.1, cover*near_); lit = mix(lit, lamp*0.10, min(body,1.0)*who*(1.0-cover)); gl = mix(gl, cloth*L*0.62, cover*near_*0.9); gl *= mix(1.0, deep, near_);
        vec3 win = mix(gl, lit, on); win = mix(win, trim*L*0.75, bars*near_*0.9); q = mix(q, win, w);
    } else {
        if (mat == 1) { vec2 e = hs.xz - abs(lp.xz); float rim = 1.0 - smoothstep(0.5, 0.6+d*0.004, min(e.x,e.y)); q = mix(q*0.62*(0.9 + 0.2*vnoise(lp.xz*0.8, sd)), q*1.08, rim); }  // a flat roof with its parapet
        if (mat == 11) { q = mix(vec3(dot(q, vec3(0.3,0.5,0.2))), vec3(0.62,0.62,0.60), 0.35)*vec3(0.92,0.95,0.98)*(0.80 + 0.35*hash(ivec3(floor(lp*18.0)+512.0))); q = mix(q, vec3(0.34,0.42,0.22), 0.55*smoothstep(0.45,0.75, N.y*0.6 + 0.6*vnoise(lp.xz*6.0+lp.y*4.0, 3) - 0.1)); }   // garden stone, mossy on top
        if (mat == 2) { q *= 0.90 + 0.14*hash(ivec3(floor(lp*0.5)+512.0)); q *= side ? 0.86 : 1.0; }
        if (mat == 3) { float k = side ? hash(ivec3(ivec2(floor(vec2(u*1.6, lp.y*0.8)+64.0)), sd)) : 0.0; float on = step(0.42,k)*step(abs(u),hu-0.25)*step(abs(lp.y),hs.y-0.35); float fli = step(0.04, hash(ivec3(int(v.cam.w*9.0), sd, 4))); glow += q*(0.25 + on*1.5)*fli*step(0.4,hu)*(0.3 + 0.7*lit_); q *= 0.25; }
        if ((mat == 0 || mat == 7) && misc.z > 0.0) { float a = hash(ivec3(floor(lp*misc.z)+4096.0)), b = hash(ivec3(floor(lp*misc.z*0.31)+4096.0)); q *= 0.82 + 0.22*a + 0.14*b; }
        if (mat == 5) { float s1 = hash(ivec3(floor(lp*vec3(0.9,1.6,0.9))+512.0)), s2 = vnoise(vec2(lp.y*0.55 + 0.25*sin(lp.x*0.7+lp.z*0.5), 3.0), sd); q *= 0.74 + 0.24*s1 + 0.34*s2; q = mix(q, vec3(0.36,0.44,0.20)*(0.8+0.35*s1), smoothstep(0.55,0.75,N.y)); }   // rock, turf where it faces up
        if (fl.x > 0.9) { float g = mat == 0 || mat == 9 ? 0.35 + 1.15*lit_ : 1.5; vec3 e = c.rgb*g + misc.y*0.5; o = vec4(mat == 10 ? e : mix(e, air(V), haze(d)*0.6), 1); return; }
        if (mat == 4) { o = vec4(mix(q, air(V), haze(d)), 1); return; }
        if (mat == 7) L += v.keyCol.rgb*0.18*max(dot(V, v.key.xyz), 0.0)*sh;   // light through leaves
        q = q*(L + P*2.6);
        if (mat == 8 || mat == 10) {           // toys: glossy plastic, metal, and a rim so they read against the dark
            vec3 R = reflect(V, N); float fz = pow(1.0 - max(dot(-V, N), 0.0), 3.0), gloss = fl.x > 0.5 ? 1.0 : fl.x > 0.2 ? 0.5 : 0.0;
            vec3 env = mix(v.gnd.rgb*1.2, air(vec3(R.x, abs(R.y), R.z)) + v.sky.rgb*0.4, smoothstep(-0.25, 0.25, R.y)); env += vec3(0.9)*smoothstep(0.93, 0.99, dot(R, normalize(vec3(0.3,0.9,-0.25))))*0.35;
            if (fl.x > 0.5) q = mix(q, c.rgb*(env*1.5 + P*1.6 + 0.05), 0.72);
            float sp = pow(max(dot(R, v.key.xyz), 0.0), 40.0)*mix(1.0, sh, v.key.w); q += v.keyCol.rgb*sp*gloss*0.9 + env*fz*gloss*0.35;
            q += (v.sky.rgb*0.9 + vec3(0.10,0.12,0.16))*fz*0.55*c.a; q += c.rgb*0.06*c.a;
        }
    }
    q += glow; q = mix(q, vec3(1.6,1.45,1.2), clamp(misc.y,0.0,1.0));
    o = vec4(mat == 10 ? q : mix(q, air(V), haze(d)), 1);
}
