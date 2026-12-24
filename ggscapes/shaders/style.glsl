// What a style does to things and to the ground, before there is a picture: src/style.h. Included by common.glsl.
bool styled() { return v.st[2].y > 0.5; }

// The colors of things. dyed() in src/scape.h is the same
vec3 dyed(vec3 c) {
    float hi = max(c.r, max(c.g, c.b)), lo = min(c.r, min(c.g, c.b)), d = hi - lo, s = hi > 0.0 ? d/hi : 0.0, lum = dot(c, vec3(0.30,0.59,0.11)), h = 0.0;
    if (d > 1e-4) h = hi == c.r ? (c.g - c.b)/d : hi == c.g ? 2.0 + (c.b - c.r)/d : 4.0 + (c.r - c.g)/d;
    if (h < -0.35) h += 6.0;
    float grey = 1.0 - smoothstep(0.10, 0.24, s), col = 1.0 - grey, dark = 1.0 - smoothstep(0.10, 0.22, hi), b0 = smoothstep(0.55, 0.80, h), b1 = smoothstep(0.95, 1.25, h), b2 = smoothstep(2.7, 3.1, h), up = smoothstep(0.62, 0.80, lum),
          vivid = smoothstep(0.68, 0.85, s)*smoothstep(0.5, 0.7, hi), tall = smoothstep(0.22, 0.42, lum);
    float w[8] = float[8](col*b1*(1.0-b2)*tall, col*b1*(1.0-b2)*(1.0-tall), col*b0*(1.0-b1), col*(1.0-b0)*(1.0-vivid), grey*(1.0-up), grey*up, 0.0, col*((1.0-b0)*vivid + b2));
    const float REF[8] = float[8](0.42, 0.24, 0.50, 0.34, 0.42, 0.82, 0.08, 0.45);
    vec3 o = vec3(0);
    for (int i = 0; i < 8; i++) {
        vec3 t = v.st[5+i].rgb*clamp(lum/REF[i], 0.78, 1.22);
        if (i == 7) t = mix(t, c, 0.5);
        o += t*(i == 6 ? dark : w[i]*(1.0 - dark));
    }
    return mix(c, o, v.st[0].x);
}
vec4 shiver(vec4 q) { // corners only at whole dots of a small screen
    if (v.st[1].z <= 0.0 || q.w < 0.2) return q;
    vec2 g = vec2(320.0, 180.0)/(0.4 + 1.8*v.st[1].z);
    q.xy = floor(q.xy/q.w*g + 0.5)/g*q.w;
    return q;
}

#ifndef NO_DEEP
float away(float d) { return v.st[2].z > 0.5 ? 1.0/max(d, 0.15) : 1.0; } // for the ink: post.frag looks for where this jumps
vec3 facing(vec3 n, vec3 rel) { // the triangle's own direction instead of the soft one
    if (!styled() || v.st[1].y <= 0.0) return n;
    vec3 g = cross(dFdx(rel), dFdy(rel));
    float l = length(g);
    if (l < 1e-12) return n;
    g /= l;
    return normalize(mix(n, dot(g, n) < 0.0 ? -g : g, v.st[1].y));
}
float fbm(vec2 p, int sd) { return vnoise(p, sd)*0.55 + vnoise(p*2.1, sd+1)*0.30 + vnoise(p*4.3, sd+2)*0.15; }
// What it is made of. P: in meters, t: which way it looks, px: how large a pixel is there. shine: light of its own
vec3 surfaceOf(vec3 c, vec3 P, vec3 t, float px, inout vec3 shine) {
    int kind = int(v.st[1].w + 0.5);
    if (!styled() || kind == 0 || v.st[2].x <= 0.0) return c;
    float A = v.st[2].x, S = v.st[2].w, q = px/S;
    vec3 a = abs(t);
    bool top = a.y > 0.62;
    vec2 u = (top ? P.xz : a.x > a.z ? P.zy : P.xy)/S;
    if (kind == 1) {                   // strokes of a wide brush, two layers of them
        float bend = vnoise(u*0.35, 41)*5.0;
        vec2 r = vec2(cos(bend), sin(bend)), k = vec2(dot(u,r), dot(u,vec2(-r.y,r.x)));
        float s1 = vnoise(k*vec2(0.35,2.6), 42), s2 = vnoise(k*vec2(0.9,7.0) + 9.0, 43), f = 1.0 - smoothstep(0.15, 0.9, q);
        float m = (floor(s1*4.0 + 0.5)/4.0 - 0.5)*0.55 + (s1 - 0.5)*0.25 + (s2 - 0.5)*0.35*f;
        c *= 1.0 + m*0.75*A;
        c += (vec3(0.05,0.02,-0.05))*m*A;
    } else if (kind == 2) {            // dots, some of them in clumps
        float f = 1.0 - smoothstep(0.02, 0.10, q);
        ivec2 i = ivec2(floor(u*8.0));
        float h = hash(ivec3(i, 51)), h2 = hash(ivec3(i >> 1, 52)), h3 = hash(ivec3(ivec2(floor(u)), 53));
        c *= 1.0 + ((h - 0.5)*0.42 + (h2 - 0.5)*0.26)*A*f + (h3 - 0.5)*0.10*A;
    } else if (kind == 3) {            // light in a grid
        vec2 g = abs(fract(u/4.0 + 0.5) - 0.5)*4.0, g2 = abs(fract(u/32.0 + 0.5) - 0.5)*32.0;
        float w = 0.035 + q*0.7, l = max(1.0 - smoothstep(w*0.5, w + q, min(g.x,g.y)), (1.0 - smoothstep(0.08, 0.10 + q*2.0, min(g2.x,g2.y)))*0.8);
        l *= 1.0 - 0.8*smoothstep(0.5, 2.5, q);
        shine += v.st[4].rgb*l*A*(top ? 0.85 : 0.35);
    } else if (kind == 4) {            // plates, screwed on
        vec2 i = floor(u/3.0), f = fract(u/3.0);
        float h = hash(ivec3(ivec2(i), 54)), e = min(min(f.x,1.0-f.x), min(f.y,1.0-f.y))*3.0, k = 1.0 - smoothstep(0.1, 0.6, q);
        c *= 1.0 + (h - 0.5)*0.28*A - 0.5*A*k*(1.0 - smoothstep(0.03, 0.05 + q, e));
    } else if (kind == 5) {            // clay: dents, and the lines of a thumb
        float n = fbm(u*0.9, 55), k = 1.0 - smoothstep(0.01, 0.05, q);
        vec2 id = floor(u*0.8), m = (id + 0.3 + 0.4*vec2(hash(ivec3(ivec2(id),56)), hash(ivec3(ivec2(id),57))))/0.8;
        float r = length(u - m), print = smoothstep(0.42, 0.25, r)*step(0.45, hash(ivec3(ivec2(id),58)));
        c *= 1.0 + A*((n - 0.5)*0.55 + 0.10*sin((r + n*0.25)*95.0)*print*k - 0.10*print + (vnoise(u*9.0, 59) - 0.5)*0.12*(1.0 - smoothstep(0.03,0.2,q)));
    } else if (kind == 6) {            // stitches: rows of a V
        vec2 g = u*vec2(3.0, 3.0), f = vec2(fract(g.x) - 0.5, g.y);
        float k = 1.0 - smoothstep(0.06, 0.30, q), y = fract(f.y - abs(f.x)*1.3), across = 1.0 - abs(abs(f.x) - 0.25)*3.0, puff = sin(y*PI)*clamp(across,0.0,1.0);
        float row = hash(ivec3(int(floor(g.y - abs(f.x)*1.3)), int(floor(g.x*0.125)), 60));
        c *= 1.0 + A*(mix(0.0, (puff - 0.45)*0.75, k) + (row - 0.5)*0.12);
    } else if (kind == 7) {            // studs, one to a meter, only on top
        vec2 f = fract(u) - 0.5;
        float r = length(f), k = 1.0 - smoothstep(0.05, 0.35, q);
        if (top) {
            float rim = 1.0 - smoothstep(0.02, 0.05 + q, abs(r - 0.30)), sh = dot(normalize(f + 1e-5), normalize(v.sun.xz + 1e-5));
            c *= 1.0 + A*k*(rim*sh*0.55 + 0.10*step(r, 0.30) - 0.22*smoothstep(0.44, 0.30, r)*step(0.30, r)*step(sh, 0.0));
        }
    } else if (kind == 8) {            // paper: fibers, and shade along the folds
        float k = 1.0 - smoothstep(0.02, 0.15, q);
        c *= 1.0 + A*((vnoise(u*vec2(22.0,5.0), 61) - 0.5)*0.16*k + (vnoise(u*30.0, 62) - 0.5)*0.12*k + (fbm(u*0.30, 63) - 0.5)*0.30);
    } else {                           // dirt, rust and scratches
        float n = fbm(u*0.45, 64), n2 = fbm(u*2.3 + 7.0, 67), k = 1.0 - smoothstep(0.03, 0.25, q), run = vnoise(vec2(u.x*5.0, u.y*0.5), 70);
        c = mix(c, c*vec3(0.50,0.42,0.38), A*smoothstep(0.46, 0.66, n*0.7 + n2*0.3));
        c *= 1.0 + A*((n2 - 0.5)*0.45 - (top ? 0.0 : 0.22*smoothstep(0.55, 0.8, run)) - 0.35*k*(1.0 - smoothstep(0.0, 0.05, abs(vnoise(u*1.7, 71) - 0.5))));
    }
    return max(c, vec3(0));
}
vec3 finish(vec3 c, vec3 n, vec3 t, vec3 V) { // rim and shine, after the light
    if (!styled()) return c;
    float f = 1.0 - max(dot(n, -V), 0.0), sky = clamp(0.6 - 0.5*t.y*v.env.w, 0.0, 1.0), day = 0.35 + 0.65*clamp(dot(v.pal[7].rgb, vec3(0.33)), 0.0, 1.0);
    if (v.st[0].w > 0.0) {
        float r = pow(f, 3.2);
        if (v.st[0].y > 0.5) r = smoothstep(0.30, 0.42, r);
        c += v.st[4].rgb*r*v.st[0].w*sky*day*0.55;
    }
    if (v.st[1].x > 0.0) {
        vec3 R = reflect(V, n);
        float g = max(dot(R, v.sun.xyz), 0.0);
        c += (v.pal[7].rgb*(pow(g, 40.0)*0.9 + pow(g, 8.0)*0.12)*g_sun + air(R)*(0.04 + 0.45*pow(f, 4.0)))*v.st[1].x*0.8*g_out;
    }
    float m = max(c.r, max(c.g, c.b)); // too bright stays the color it is: a lawn in the sun does not turn yellow
    if (m > 0.70) c *= (0.70 + 0.27*(1.0 - exp((0.70 - m)/0.45)))/m;
    return c;
}
#endif
