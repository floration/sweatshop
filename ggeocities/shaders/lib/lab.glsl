//# module lab
// Tools out of gqpaint's Lab, and a few effects of the other projects, as shaders.
// The Lab works in pixels with y going down, so these do too: a picture 480 pixels high with 0,0 in the middle.
// Every size below is the tool's own number of pixels.

const float CH = 480.0;
const float PI = 3.14159265;
const float TAU = 6.2831853;

vec2 toPix(vec2 q) { return vec2(q.x, -q.y) * CH; }
vec2 toPos(vec2 c) { return vec2(c.x, -c.y) / CH; }
float wideOf() { return res.x / res.y * CH; }
float sst(float a, float b, float x) {
    float t = clamp((x - a) / (b - a), 0.0, 1.0);
    return t * t * (3.0 - 2.0 * t);
}
int wrapi(int a, int n) { return a - n * int(floor(float(a) / float(n))); }
uint seedOf(float s) { return uint(max(s, 0.0) + 0.5); }
vec2 spin(vec2 v, float a) {
    float c = cos(a), s = sin(a);
    return vec2(v.x * c - v.y * s, v.x * s + v.y * c);
}

// the Lab's random numbers and noise
float lhash(int x, int y, uint s) {
    uint k = (uint(x) * 73856093u) ^ (uint(y) * 19349663u) ^ (s * 83492791u);
    k ^= k >> 13u;
    k *= 0x5bd1e995u;
    k ^= k >> 15u;
    return float(k & 0xFFFFu) / 65535.0;
}
float lnoise(float x, float y, uint s) {
    int i = int(floor(x)), j = int(floor(y));
    float u = x - floor(x), v = y - floor(y);
    u = u * u * (3.0 - 2.0 * u);
    v = v * v * (3.0 - 2.0 * v);
    return mix(mix(lhash(i, j, s), lhash(i + 1, j, s), u), mix(lhash(i, j + 1, s), lhash(i + 1, j + 1, s), u), v);
}
float lfbm(float x, float y, uint s) {
    return lnoise(x, y, s) * 0.5 + lnoise(x * 2.03, y * 2.03, s + 1u) * 0.3 + lnoise(x * 4.1, y * 4.1, s + 2u) * 0.2;
}

// colors. A picture's color is premultiplied; onWhite lays it on white paper
float tone(vec3 c) { return dot(c, vec3(77.0, 150.0, 29.0) / 256.0); }
vec3 onWhite(vec4 c) { return c.rgb + vec3(1.0 - c.a); }
vec4 toward(vec4 c, vec3 k, float t) { return vec4(mix(c.rgb, k * c.a, clamp(t, 0.0, 1.0)), c.a); }
vec4 dim(vec4 c, float k) { return vec4(clamp(c.rgb * k, vec3(0.0), vec3(c.a)), c.a); }
vec3 sat1(vec3 c) { return clamp(c, vec3(0.0), vec3(1.0)); }
vec3 hsvd(float h, float s, float v) { return hsv(fract(h / 360.0), clamp(s, 0.0, 1.0), clamp(v, 0.0, 1.0)); }
vec3 toHsv(vec3 c) {
    float hi = max(c.r, max(c.g, c.b)), lo = min(c.r, min(c.g, c.b)), d = hi - lo, h = 0.0;
    if (d > 0.00001) {
        if (hi == c.r) h = 60.0 * (c.g - c.b) / d;
        else if (hi == c.g) h = 120.0 + 60.0 * (c.b - c.r) / d;
        else h = 240.0 + 60.0 * (c.r - c.g) / d;
        if (h < 0.0) h += 360.0;
    }
    return vec3(h, hi > 0.0 ? d / hi : 0.0, hi);
}
float segD(vec2 q, vec2 a, vec2 b) {
    vec2 e = b - a;
    return length(q - a - e * clamp(dot(q - a, e) / max(dot(e, e), 0.000001), 0.0, 1.0));
}
const int B4[16] = int[16](0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5);
float bay4(int x, int y) { return (float(B4[(y & 3) * 4 + (x & 3)]) + 0.5) / 16.0; }
// gqpaint's Pulse paint: three breaths in four seconds; ph is where in its breath a spot is
float pulseK(float ph) { return 0.5 + 0.5 * sin(TAU * (time * 0.75 + ph)); }
vec3 pulse(vec3 c, float ph) { return mix(c * 0.35, c * 0.5 + 0.5, pulseK(ph)); }

// ======================================================================== glass and lenses

//# node lab_focus | Sharp in the middle | Picture filters | gqpaint
//# about The picture stays sharp around one spot and gets coarser ring by ring.
//# use screen
//# in scene picture
//# knob cx Middle_x -1 1 0
//# knob cy Middle_y -0.5 0.5 0
//# knob size Size 0.05 1.5 0.6
//# knob coarse Coarseness 0 1 0.5
//# choice kind Kind Blocks|Blur 0
vec4 lab_focus(vec3 p, float cx, float cy, float size, float coarse, float kind) {
    vec2 w = toPix(p.xy);
    float d = length(w - toPix(vec2(cx, cy))) / (size * CH);
    if (d < 0.26) return scene(p.xy);
    float t = min((d - 0.26) / 0.74, 1.0);
    vec2 corner = w;
    float b = 0.0;
    if (kind < 0.5) {
        float lv = 4.0 + floor(coarse * 2.0 + 0.5), k = min(lv, 1.0 + floor(t * lv));
        b = exp2(k);
        corner = floor(w / b) * b;
    } else {
        b = 2.0 * pow(t, 1.15) * (3.0 + coarse * 16.0);
        corner = w - 0.5 * b;
    }
    vec4 sum = vec4(0.0);
    for (int j = 0; j < 5; j++) {
        for (int i = 0; i < 5; i++) sum += scene(toPos(corner + (vec2(float(i), float(j)) + 0.5) * b / 5.0));
    }
    return sum / 25.0;
}

//# node lab_bulge | Water drop lens | Picture filters | gqpaint
//# about The picture swells up in one spot like under a drop of water, or is sucked in.
//# use screen
//# in scene picture
//# knob cx Middle_x -1 1 0
//# knob cy Middle_y -0.5 0.5 0
//# knob size Size 0.05 1.5 0.45
//# knob amount Swell -2 0.95 0.65
vec4 lab_bulge(vec3 p, float cx, float cy, float size, float amount) {
    vec2 m = vec2(cx, cy), v = p.xy - m;
    float d = min(length(v) / size, 1.0), w = 1.0 - d * d;
    return scene(m + v * (1.0 - amount * w * w));
}

//# node lab_pane | Pane of glass | Picture filters | gqpaint
//# about The picture seen through textured glass.
//# use screen
//# in scene picture
//# knob rough Strength 0 1 0.5
//# knob white White 0 3 1
//# knob seed Seed 0 999 1 1
//# choice kind Glass Frosted|Reeded|Pebbled|Ice 1
vec4 lab_pane(vec3 p, float rough, float white, float seed, float kind) {
    vec2 w = toPix(p.xy), at = w;
    ivec2 c = ivec2(floor(w));
    uint s = seedOf(seed);
    float milk = 0.0, shade = 1.0, x = w.x, y = w.y;
    if (kind < 0.5) {
        at += (vec2(lhash(c.x, c.y, s), lhash(c.x, c.y, s + 1u)) - 0.5) * 2.0 * (1.5 + rough * 7.0);
        milk = 0.08 + 0.2 * rough;
    } else if (kind < 1.5) {
        float flute = 5.0 + rough * 12.0, u = fract(x / flute) - 0.5;
        at.x = (floor(x / flute) + 0.5) * flute - u * flute * 1.8;
        shade = 1.0 + 0.12 * cos(u * TAU) + 0.3 * exp(-(u + 0.22) * (u + 0.22) / 0.006) - 0.25 * sst(0.4, 0.5, abs(u));
        milk = 0.04;
    } else if (kind < 2.5) {
        float a = 2.0 + rough * 10.0, k = 0.12;
        at += (vec2(lnoise(x * k, y * k, s), lnoise(x * k + 31.7, y * k + 11.3, s + 3u)) - 0.5) * 2.0 * a;
        shade = 1.0 + (lnoise(x * k + 1.0, y * k + 1.0, s) - lnoise(x * k - 1.0, y * k - 1.0, s)) * 0.6;
        milk = 0.05;
    } else {
        at += (vec2(lhash(c.x, c.y, s), lhash(c.x, c.y, s + 1u)) - 0.5) * 2.0 * (3.0 + rough * 10.0);
        float ridge = pow(1.0 - abs(lfbm(x * 0.07, y * 0.07, s + 7u) * 2.0 - 1.0), 6.0), fern = lnoise(x * 0.5 + y * 0.25, y * 0.5 - x * 0.25, s + 9u);
        milk = 0.22 + 0.55 * ridge + 0.25 * sst(0.6, 0.9, fern) * ridge;
    }
    return toward(dim(scene(toPos(at)), shade), vec3(0.957, 0.980, 1.0), milk * white);
}

//# node lab_cheap_lens | Cheap lens | Picture filters | gqpaint
//# about Red, green and blue do not land in the same place, so edges get colored fringes.
//# use screen
//# in scene picture
//# knob amount Strength 0 40 10
//# knob dark Dark_corners 0 1 0.35
//# choice kind Kind Radial|Sideways|Red_and_cyan_glasses 0
vec4 lab_cheap_lens(vec3 p, float amount, float dark, float kind) {
    vec2 w = toPix(p.xy), v = w / (vec2(wideOf(), CH) * 0.5), ra = w, ga = w, ba = w;
    float rr = length(v), k = 1.0;
    if (kind < 0.5) {
        vec2 u = w / (length(w) + 0.0001) * amount * rr * rr;
        ra = w + u;
        ba = w - u;
        ga = w + u * 0.15;
        k = 1.0 - dark * sst(0.5, 1.45, rr);
    } else if (kind < 1.5) {
        ra.x += amount * (0.45 + 0.55 * rr);
        ba.x -= amount * (0.45 + 0.55 * rr);
    } else {
        ra.x += amount * 0.6;
        ba.x -= amount * 0.6;
        ga = ba;
    }
    vec4 r = scene(toPos(ra)), g = scene(toPos(ga)), b = scene(toPos(ba));
    float red = kind > 1.5 ? tone(r.rgb) * 0.3 + r.r * 0.7 : r.r;
    return dim(vec4(min(vec3(red, g.g, b.b), vec3(g.a)), g.a), k);
}

//# node lab_haze | Heat haze | Picture filters | gqpaint
//# about Hot air rises in front of the picture and makes it shimmer.
//# use screen
//# in scene picture
//# in amount number 1
//# knob strength Strength 0 30 7
//# knob speed Speed 0 4 1
//# knob warm Warm_tint 0 0.5 0.06
vec4 lab_haze(vec3 p, float amount, float strength, float speed, float warm) {
    vec2 w = toPix(p.xy);
    float t = time * speed, rise = w.y + t * 70.0;
    float n1 = lnoise(w.x * 0.09, rise * 0.07, 3u), n2 = lnoise(w.x * 0.05 + 5.0, rise * 0.11, 6u);
    vec2 o = vec2((n1 - 0.5) * 2.0 * strength + sin(w.y * 0.45 + t * 14.0 + n2 * 4.0) * strength * 0.35, (n2 - 0.5) * strength) * amount;
    return toward(scene(toPos(w + o)), vec3(1.0, 0.957, 0.878), warm * amount);
}

//# node lab_kaleido | Kaleidoscope | Picture filters | gqpaint
//# about The picture in mirrored slices around the middle.
//# use screen
//# in scene picture
//# knob slices Slices 2 24 6 1
//# knob zoom Zoom 0.1 2 0.7
//# knob around Turn 0 1 0.1
//# knob spinning Spin -1 1 0
//# knob ox Look_at_x -1 1 0.1
//# knob oy Look_at_y -0.5 0.5 0.05
vec4 lab_kaleido(vec3 p, float slices, float zoom, float around, float spinning, float ox, float oy) {
    float wedge = TAU / slices, r = length(p.xy) * zoom, a = r > 0.0 ? mod(atan(p.y, p.x), wedge) : 0.0;
    if (a > wedge * 0.5) a = wedge - a;
    a += (around + time * spinning * 0.1) * TAU;
    return scene(vec2(ox, oy) + vec2(cos(a), sin(a)) * r);
}

//# node lab_lake | Lake reflection | Picture filters | gqpaint
//# about Everything below a line turns into a rippling mirror image of what is above it.
//# use screen
//# in scene picture
//# knob shore Shore -0.5 0.5 -0.12
//# knob ripple Ripples 0 1 0.5
//# knob speed Speed 0 4 1
//# color water Water 0.110 0.227 0.361
vec4 lab_lake(vec3 p, float shore, float ripple, float speed, vec3 water) {
    if (p.y >= shore) return scene(p.xy);
    vec2 w = toPix(p.xy);
    float dd = w.y + shore * CH, t = time * speed;
    float rip = sin(dd * 0.9 - t * 3.0 - lnoise(w.x * 0.05, dd * 0.08 - t * 0.4, 1u) * 6.0) * (0.6 + dd * 0.06) * (1.4 + 2.5 * ripple);
    vec3 col = onWhite(scene(vec2((w.x + rip) / CH, min(2.0 * shore - p.y, 0.499)))) * 0.82;
    float diag = length(vec2(wideOf(), CH));
    col = mix(col, water, 0.15 + 0.45 * clamp(dd / (diag * 0.5), 0.0, 1.0));
    float band = lnoise(w.x * 0.02, dd * 0.35 - t * 0.7, 5u);
    if (band > 0.72) col = mix(col, vec3(0.910, 0.957, 1.0), (band - 0.72) * 1.6);
    if (dd < 1.2) col = mix(col, vec3(1.0), 0.35);
    return vec4(col, 1.0);
}

//# node lab_droste | Picture in the picture | Picture filters | gqpaint
//# about A framed window shows the whole picture with the window in it, on and on.
//# use screen
//# in scene picture
//# knob cx Window_x -1 1 0.2
//# knob cy Window_y -0.5 0.5 -0.05
//# knob size Window_size 0.1 0.95 0.45
//# knob frame_w Frame 0 0.2 0.035
//# knob twist Turn_each_time -1 1 0
//# color wood Frame_color 0.85 0.62 0.2
vec4 lab_droste(vec3 p, float cx, float cy, float size, float frame_w, float twist, vec3 wood) {
    vec2 q = toPix(p.xy), c = toPix(vec2(cx, cy)), whole = vec2(wideOf(), CH) * 0.5, hb = whole * size;
    float fw = min(hb.x, hb.y) * 2.0 * frame_w;
    for (int i = 0; i < 24; i++) {
        vec2 v = (q - c) / hb;
        if (abs(v.x) >= 1.0 || abs(v.y) >= 1.0) break;
        if (abs(v.x) > 1.0 - fw / hb.x || abs(v.y) > 1.0 - fw / hb.y) return vec4(wood * max(1.0 - 0.06 * float(i), 0.0), 1.0);
        q = spin(v, twist) * whole;
    }
    if (abs(q.x) > whole.x || abs(q.y) > whole.y) return vec4(vec3(0.063), 1.0);
    return scene(toPos(q));
}

//# node lab_hole | Light bending hole | Picture filters | gqpaint
//# about A black hole that bends the picture around it into a ring with a hot rim.
//# use screen
//# in scene picture
//# knob cx Middle_x -1 1 0
//# knob cy Middle_y -0.5 0.5 0
//# knob reach Reach 0.05 1.5 0.5
//# knob mass Mass 0 1 0.5
//# knob swirl Swirl -6 6 1.6
//# color glow Glow 1 0.604 0.188
vec4 lab_hole(vec3 p, float cx, float cy, float reach, float mass, float swirl, vec3 glow) {
    vec2 m = toPix(vec2(cx, cy)), v = toPix(p.xy) - m;
    float R = reach * CH, the = R * (0.25 + 0.2 * mass), rh = the * 0.55, rho = length(v) + 0.001, d = rho / R;
    if (d >= 1.0) return scene(p.xy);
    if (rho < rh) return vec4(0.0, 0.0, 0.0, 1.0);
    float win = (1.0 - d * d) * (1.0 - d * d);
    vec2 u = spin(v / rho, swirl * (the / rho) * (the / rho) * win);
    vec4 col = scene(toPos(m + u * (rho - the * the / rho * win)));
    float rw = max(0.6, rh * 0.05), ring = exp(-(rho - rh * 1.08) * (rho - rh * 1.08) / (rw * rw * 2.0));
    float hot = exp(-(rho - rh * 1.3) * (rho - rh * 1.3) / (rh * rh * 0.06 + 0.5));
    vec3 k = mix(mix(col.rgb, glow, hot * 0.55), vec3(1.0, 0.957, 0.847), ring * 0.9) * (1.0 - 0.6 * sst(rh * 2.2, rh, rho));
    return vec4(k, max(col.a, max(ring, hot * 0.55)));
}

//# node lab_rain | Raindrops on glass | Picture filters | gqpaint
//# about Drops on a window, each one showing the picture upside down.
//# use screen
//# in scene picture
//# knob amount How_many 0 1 0.6
//# knob size Drop_size 0.2 4 1
//# knob fog Fogged_glass 0 1 0
//# knob seed Seed 0 999 1 1
vec4 lab_rain(vec3 p, float amount, float size, float fog, float seed) {
    vec2 w = toPix(p.xy);
    ivec2 c = ivec2(floor(w));
    uint s = seedOf(seed);
    vec2 jit = (vec2(lhash(c.x, c.y, s), lhash(c.x, c.y, s + 1u)) - 0.5) * 6.0 * fog;
    vec4 col = toward(scene(toPos(w + jit)), vec3(0.902, 0.925, 0.949), 0.48 * fog);
    for (int l = 0; l < 4; l++) {
        float S = size * (l == 0 ? 13.0 : l == 1 ? 21.0 : l == 2 ? 37.0 : 70.0);
        ivec2 g = ivec2(floor(w / S));
        uint sl = s + 11u + uint(l) * 7u;
        if (lhash(g.x, g.y, sl) > amount * 0.8) continue;
        float u = lhash(g.x, g.y, sl + 1u), r = S * (0.1 + 0.36 * u * u);
        vec2 m = (vec2(g) + 0.5) * S + (vec2(lhash(g.x, g.y, sl + 2u), lhash(g.x, g.y, sl + 3u)) - 0.5) * (S - 2.0 * r - 1.0);
        vec2 v = (w - m) / r;
        float d = length(v);
        if (d > 1.0 + 0.5 / r) continue;
        vec3 k = onWhite(scene(toPos(m - v * r * 2.4 * (1.0 + 0.5 * d * d))));
        k *= 1.0 - 0.6 * sst(0.6, 1.0, d) * clamp(0.55 - 0.45 * v.y, 0.0, 1.0);
        if (v.y > 0.2) k = mix(k, vec3(1.0), 0.4 * sst(0.7, 0.95, d) * v.y);
        vec2 h = v + vec2(0.35, 0.4);
        k = mix(k, vec3(1.0), 0.9 * exp(-dot(h, h) / 0.03));
        col = mix(col, vec4(k, 1.0), clamp((1.0 - d) * r + 0.5, 0.0, 1.0));
    }
    return col;
}

//# node lab_stained | Stained glass window | Picture filters | gqpaint
//# about Glowing pieces of colored glass held together by lead.
//# use screen
//# in scene picture
//# knob cell Piece_size 6 100 24
//# knob lead Lead_width 0 8 1.6
//# knob glow Glow 0 2 1
//# knob seed Seed 0 999 1 1
//# color metal Lead_color 0.06 0.06 0.08
vec4 lab_stained(vec3 p, float cell, float lead, float glow, float seed, vec3 metal) {
    vec2 w = toPix(p.xy), a = vec2(0.0), b = vec2(0.0);
    ivec2 g = ivec2(floor(w / cell)), id = ivec2(0);
    uint s = seedOf(seed);
    float d1 = 1000000000.0, d2 = 1000000000.0;
    for (int j = g.y - 1; j <= g.y + 1; j++) {
        for (int i = g.x - 1; i <= g.x + 1; i++) {
            vec2 q = (vec2(float(i), float(j)) + 0.15 + 0.7 * vec2(lhash(i, j, s), lhash(i, j, s + 1u))) * cell;
            float dd = dot(w - q, w - q);
            if (dd < d1) {
                d2 = d1;
                b = a;
                d1 = dd;
                a = q;
                id = ivec2(i, j);
            } else if (dd < d2) {
                d2 = dd;
                b = q;
            }
        }
    }
    float e = (d2 - d1) / (2.0 * (length(a - b) + 0.001));
    vec4 c0 = scene(toPos(a)), c1 = scene(toPos(a + vec2(2.0, 1.0))), c2 = scene(toPos(a + vec2(-1.0, -2.0)));
    vec3 h = toHsv(onWhite(mix(mix(c0, c1, 0.5), c2, 0.33)));
    float lit = 1.0 + (0.32 * (1.0 - clamp(sqrt(d1) / cell, 0.0, 1.0)) - 0.22 + (lnoise(w.x * 0.25, w.y * 0.25, s + uint(id.x * 7 + id.y * 13)) - 0.5) * 0.18) * glow;
    vec3 col = hsvd(h.x + (lhash(id.x, id.y, s + 2u) - 0.5) * 16.0 + 360.0, min(1.0, h.y * 1.35 + 0.2), min(1.0, h.z * 1.05 + 0.1) * lit);
    return vec4(mix(col, metal, lead > 0.0 ? clamp(lead + 0.5 - e, 0.0, 1.0) : 0.0), 1.0);
}

//# node lab_peephole | Door viewer | Picture filters | gqpaint
//# about The picture through the brass viewer of a front door.
//# use screen
//# in scene picture
//# knob size Size 0.05 0.5 0.38
//# knob wide How_much_it_sees 0.5 5 1.3
//# color brass Brass 0.941 0.816 0.439
//# color door Door 0.05 0.035 0.03
vec4 lab_peephole(vec3 p, float size, float wide, vec3 brass, vec3 door) {
    vec2 v = toPix(p.xy);
    float R = size * CH, rho = length(v) + 0.0001, rw = R * 0.16 + 1.5;
    vec2 u = v / rho;
    if (rho > R + rw) {
        float t = (rho - R - rw) / (R * 0.6);
        return vec4(door * (0.25 + 0.75 * sst(0.0, 1.0, t)), 1.0);
    }
    if (rho > R) {
        float t = (rho - R) / rw, prof = sin(t * PI), lit = 0.5 + 0.5 * (-(u.x + u.y) * 0.7071) * (t < 0.5 ? -1.0 : 1.0);
        vec3 k = mix(vec3(0.353, 0.227, 0.063), brass, clamp(prof * (0.35 + 0.75 * lit), 0.0, 1.0));
        if (prof > 0.9 && lit > 0.7) k = mix(k, vec3(1.0, 1.0, 0.878), 0.6);
        return vec4(k, 1.0);
    }
    float rn = rho / R;
    vec2 q = u * R * wide * tan(rn * 1.25) / tan(1.25);
    vec3 col = abs(q.x) > wideOf() * 0.5 || abs(q.y) > CH * 0.5 ? vec3(0.031) : onWhite(scene(toPos(q)));
    col *= 1.0 - 0.6 * rn * rn * rn * rn;
    vec2 h = v + vec2(0.45, 0.5) * R;
    col = mix(col, vec3(1.0), 0.25 * exp(-dot(h, h) / (R * R * 0.02)));
    return vec4(mix(vec3(0.165, 0.125, 0.063), col, clamp(R - rho + 0.5, 0.0, 1.0)), 1.0);
}

//# node lab_ball | Crystal ball | Picture filters | gqpaint
//# about A glass ball on a stand that shows the picture upside down.
//# use screen
//# in scene picture
//# knob cx Middle_x -1 1 0
//# knob cy Middle_y -0.5 0.5 0.04
//# knob size Size 0.05 0.5 0.3
//# knob sees How_much_it_sees 0.3 4 1.5
//# color stand Stand 0.45 0.25 0.10
vec4 lab_ball(vec3 p, float cx, float cy, float size, float sees, vec3 stand) {
    vec2 m = toPix(vec2(cx, cy)), w = toPix(p.xy) - m;
    float R = size * CH, top = R * 0.78, low = R * 1.22;
    vec4 col = scene(p.xy);
    vec2 e = vec2(w.x / (R * 1.35), (w.y - low - R * 0.05) / (R * 0.16));
    float q = dot(e, e);
    if (q < 1.0) col = over(vec4(0.0, 0.0, 0.0, 0.45 * (1.0 - q)), col);
    if (w.y > top && w.y < low) {
        float t = (w.y - top) / (low - top), hw = R * (0.62 + 0.33 * t * t), cov = clamp(hw - abs(w.x) + 0.5, 0.0, 1.0), u = w.x / hw;
        vec3 k = stand * (1.0 - clamp(0.45 * u + 0.1, 0.0, 0.6));
        if (u < -0.4 && u > -0.75) k = mix(k, vec3(1.0), 0.35);
        if (abs(w.y - top - (low - top) * 0.45) < 0.8) k *= 0.65;
        col = over(vec4(k, 1.0) * cov, col);
    }
    vec2 v = w / R;
    float d = length(v);
    if (d < 1.0 + 0.5 / R) {
        vec3 k = onWhite(scene(toPos(m - v * R * sees * (1.0 + 0.9 * d * d))));
        k = mix(k, vec3(0.784, 0.863, 1.0), 0.3 * d * d * d * d) * (1.0 - 0.55 * sst(0.82, 1.0, d));
        vec2 h = v + vec2(0.36, 0.42), g = v - vec2(0.42, 0.5);
        k = mix(k, vec3(1.0), 0.95 * sst(0.06, 0.025, h.x * h.x * 0.8 + h.y * h.y * 1.4));
        k = mix(k, vec3(1.0), 0.3 * exp(-dot(g, g) / 0.02));
        col = over(vec4(k, 1.0) * clamp((1.0 - d) * R + 0.5, 0.0, 1.0), col);
    }
    return col;
}

//# node lab_toytown | Toy town | Picture filters | gqpaint
//# about Only a band stays in focus and the colors turn bright, so the world looks like a model.
//# use screen
//# in scene picture
//# knob middle Band_height -0.5 0.5 -0.05
//# knob band Band_width 0 1 0.15
//# knob blur Blur 0 40 12
//# knob color Color 0 3 1.45
vec4 lab_toytown(vec3 p, float middle, float band, float blur, float color) {
    float r = min(blur, max(abs(p.y - middle) - band * 0.5, 0.0) * blur / 0.15);
    vec4 sum = vec4(0.0);
    float all = 0.0;
    vec2 w = toPix(p.xy);
    for (int k = 0; k < 40; k++) {
        float t = (float(k) + 0.5) / 40.0, a = float(k) * 2.399963, g = exp(-2.0 * t);
        sum += scene(toPos(w + vec2(cos(a), sin(a)) * sqrt(t) * r * 1.5)) * g;
        all += g;
    }
    sum /= all;
    float l = tone(sum.rgb);
    vec3 c = vec3(l) + (sum.rgb - vec3(l)) * color;
    c = 0.5 * sum.a + (c - vec3(0.5 * sum.a)) * 1.08;
    return vec4(clamp(c, vec3(0.0), vec3(sum.a)), sum.a);
}

//# node lab_bricks | Glass bricks | Picture filters | gqpaint
//# about A wall of glass blocks, each bending what is behind it.
//# use screen
//# in scene picture
//# knob size Brick_size 8 160 48
//# knob amount Bend 0 3 1
//# color mortar Mortar 0.82 0.82 0.80
//# choice kind Glass Lens|Wavy|Ribbed 0
vec4 lab_bricks(vec3 p, float size, float amount, vec3 mortar, float kind) {
    vec2 w = toPix(p.xy), g = floor(w / size), f = w - g * size;
    float gw = size >= 16.0 ? 2.0 : 1.0, inn = size - gw;
    if (f.x < gw || f.y < gw) return vec4(mortar * (f.x < 1.0 || f.y < 1.0 ? 0.75 : 1.0), 1.0);
    vec2 uv = (f - gw) / inn * 2.0 - 1.0, m = g * size + gw + inn * 0.5, at = w;
    bool flat_way = mod(g.x + g.y, 2.0) > 0.5;
    float rib = 0.0;
    if (kind < 0.5) {
        at = m - uv * inn * 0.5 * (0.5 + amount * (0.3 + 0.35 * dot(uv, uv)));
    } else if (kind < 1.5) {
        at += sin(uv.yx * PI * 2.5 + g) * inn * 0.18 * amount;
    } else {
        rib = fract(((flat_way ? uv.y : uv.x) + 1.0) / 0.5) - 0.5;
        float mv = -rib * 0.5 * inn * amount;
        at += flat_way ? vec2(0.0, mv) : vec2(mv, 0.0);
    }
    vec2 e = abs(uv);
    float sh = 1.0, k = sst(0.8, 1.0, max(e.x, e.y));
    sh += (e.x >= e.y ? uv.x < 0.0 : uv.y < 0.0) ? 0.35 * k : -0.35 * k;
    if (kind > 1.5) sh *= 0.85 + 0.3 * cos(rib * PI);
    return toward(dim(scene(toPos(at)), sh), vec3(0.847, 0.941, 0.941), 0.12);
}

//# node lab_pond | Pond rings | Picture filters | gqpaint
//# about Drops fall into the picture like into a pond and rings of ripples run out.
//# use screen
//# in scene picture
//# knob reach How_far 0.05 1 0.33
//# knob strength Strength 0 20 5
//# knob wave Ring_distance 3 40 9.5
//# knob pace Drops 0.1 3 1
vec4 lab_pond(vec3 p, float reach, float strength, float wave, float pace) {
    vec2 w = toPix(p.xy), o = vec2(0.0);
    float R = reach * CH, sl = 0.0;
    for (int i = 0; i < 6; i++) {
        float ph = time * pace / 2.6 + float(i) / 6.0, n = floor(ph), t = (ph - n) * 2.6;
        int turnNr = int(mod(n, 4096.0));
        vec2 m = (vec2(lhash(i, turnNr, 5u), lhash(i, turnNr, 6u)) - 0.5) * vec2(wideOf(), CH), v = w - m;
        float rho = length(v) + 0.001, front = R / 1.9 * t;
        if (rho > R || rho > front) continue;
        float behind = front - rho, env = sst(0.0, wave, behind) * exp(-behind / (R * 0.6)) * (1.0 - sst(R * 0.8, R, rho)) / (1.0 + rho / R) * sst(2.6, 1.9, t);
        o += v / rho * strength * sin(TAU / wave * behind) * env;
        sl += cos(TAU / wave * behind) * env * strength;
    }
    vec4 col = scene(toPos(w + o));
    float lit = sl * 0.1;
    return lit > 0.0 ? toward(col, vec3(1.0), min(0.6, lit)) : dim(col, 1.0 + max(-0.4, lit));
}

//# node lab_burst | Zoom burst | Picture filters | gqpaint
//# about The whole picture rushes toward a point, spins around it, or streaks like stars at warp speed.
//# use screen
//# in scene picture
//# knob cx Middle_x -1 1 0
//# knob cy Middle_y -0.5 0.5 0
//# knob amount Strength 0 0.8 0.2
//# choice kind Kind Zoom|Spin|Warp 0
vec4 lab_burst(vec3 p, float cx, float cy, float amount, float kind) {
    vec2 m = vec2(cx, cy), v = p.xy - m;
    vec4 sum = vec4(0.0), most = vec4(0.0);
    for (int i = 0; i < 20; i++) {
        float t = float(i) / 19.0;
        vec2 q = kind > 0.5 && kind < 1.5 ? spin(v, amount * 0.5 * (t - 0.5)) : v * (1.0 - amount * t * (kind > 1.5 ? 1.6 : 1.0));
        vec4 c = scene(m + q);
        sum += c;
        most = max(most, c * (1.0 - float(i) / 20.0 * 0.8));
    }
    sum /= 20.0;
    if (kind > 1.5) sum = max(sum, scene(p.xy) * 0.5 + most * 0.5);
    return sum;
}

// ======================================================================== other ways to draw a picture

const float SURVEY_AT[7] = float[7](0.0, 0.18, 0.38, 0.55, 0.7, 0.86, 1.0);
const vec3 SURVEY[7] = vec3[7](vec3(0.122, 0.333, 0.376), vec3(0.184, 0.541, 0.478), vec3(0.553, 0.765, 0.604), vec3(0.902, 0.886, 0.706), vec3(0.965, 0.910, 0.784), vec3(0.922, 0.682, 0.471), vec3(0.784, 0.345, 0.247));
vec3 surveyAt(float t) {
    t = clamp(t, 0.0, 1.0);
    vec3 c = SURVEY[0];
    for (int i = 0; i < 6; i++) c = mix(c, SURVEY[i + 1], clamp((t - SURVEY_AT[i]) / (SURVEY_AT[i + 1] - SURVEY_AT[i]), 0.0, 1.0));
    return c;
}

//# node lab_contours | Contour map | Picture filters | gqpaint
//# about Bright is high ground and dark is low, drawn as a map with height lines.
//# use screen
//# in scene picture
//# knob steps_n Height_steps 3 40 17
//# knob line Line_width 0.1 4 0.6
//# knob wander Wander 0 5 1.6
//# color ink Ink 0.35 0.20 0.10
//# color paper Paper 0.965 0.945 0.89
//# choice kind Map Paper|Survey 1
vec4 lab_contours(vec3 p, float steps_n, float line, float wander, vec3 ink, vec3 paper, float kind) {
    vec2 w = toPix(p.xy);
    float v[5];
    for (int k = 0; k < 5; k++) {
        vec2 o = k == 1 ? vec2(1.0, 0.0) : k == 2 ? vec2(-1.0, 0.0) : k == 3 ? vec2(0.0, 1.0) : k == 4 ? vec2(0.0, -1.0) : vec2(0.0);
        float l = 0.0;
        for (int j = -1; j <= 1; j++) {
            for (int i = -1; i <= 1; i++) l += tone(onWhite(scene(toPos(w + o + vec2(float(i), float(j)) * 4.0))));
        }
        v[k] = l / 9.0 * steps_n + (lfbm((w.x + o.x) / 144.0, (w.y + o.y) / 144.0, 3u) - 0.5) * wander;
    }
    float g = length(vec2(v[1] - v[2], v[3] - v[4])) * 0.5, nr = floor(v[0] + 0.5);
    bool major = wrapi(int(nr), 5) == 0;
    float cov = g > 0.0001 ? clamp((major ? line * 2.0 : line) + 0.5 - abs(v[0] - nr) / g, 0.0, 1.0) : 0.0;
    if (kind < 0.5) return vec4(mix(paper, ink, cov), 1.0);
    vec3 t = surveyAt(floor(v[0]) / steps_n), ln = mix(t, vec3(0.227, 0.125, 0.063), 0.35) * (major ? 0.38 : 0.55);
    return vec4(mix(t, ln, cov), 1.0);
}

const float ROCK_AT[6] = float[6](0.0, 0.2, 0.45, 0.7, 0.88, 1.0);
const vec3 ROCK[6] = vec3[6](vec3(0.180, 0.086, 0.063), vec3(0.478, 0.227, 0.110), vec3(0.722, 0.408, 0.180), vec3(0.867, 0.627, 0.400), vec3(0.941, 0.824, 0.635), vec3(0.980, 0.933, 0.863));
vec3 rockAt(float t) {
    t = clamp(t, 0.0, 1.0);
    vec3 c = ROCK[0];
    for (int i = 0; i < 5; i++) c = mix(c, ROCK[i + 1], clamp((t - ROCK_AT[i]) / (ROCK_AT[i + 1] - ROCK_AT[i]), 0.0, 1.0));
    return c;
}

//# node lab_strata | Rock layers | Picture filters | gqpaint
//# about The picture laid down as layers of rock, then broken and slipped along cracks.
//# use screen
//# in scene picture
//# knob thick Layer_height 3 60 12
//# knob faults Cracks 0 8 4 1
//# knob slip Slip 0 3 1
//# knob seed Seed 0 999 1 1
//# choice kind Color Rock|Picture 0
vec4 lab_strata(vec3 p, float thick, float faults, float slip, float seed, float kind) {
    vec2 w = toPix(p.xy), q = w, whole = vec2(wideOf(), CH);
    uint s = seedOf(seed);
    float fl = 0.0;
    for (int i = int(faults + 0.5) - 1; i >= 0; i--) {
        float ang = (lhash(i, 1, s) < 0.5 ? 1.0 : -1.0) * (0.25 + lhash(i, 2, s) * 0.55) + 1.5707963;
        vec2 a = (vec2(0.1 + 0.8 * lhash(i, 3, s), 0.2 + 0.6 * lhash(i, 4, s)) - 0.5) * whole, u = vec2(cos(ang), sin(ang));
        float d = dot(q - a, vec2(u.y, -u.x));
        fl = max(fl, clamp(1.4 - abs(d), 0.0, 1.0));
        if (d > 0.0) q -= u * (lhash(i, 5, s) < 0.5 ? -1.0 : 1.0) * thick * (0.7 + lhash(i, 6, s) * 2.6) * slip;
    }
    float dip = (lhash(9, 9, s) * 2.0 - 1.0) * 0.12, h = q.y + q.x * dip + (lfbm(q.x / 90.0, q.y / 260.0, s) - 0.5) * thick * 2.6;
    float layer = floor(h / thick), fr = h / thick - layer;
    vec3 src = onWhite(scene(toPos(vec2(q.x, q.y + (0.5 - fr) * thick))));
    float t = tone(src);
    t = floor(t * 6.0 + 0.5) / 6.0 * 0.65 + t * 0.35;
    float sh = (lhash(int(layer), 7, s) - 0.5) * 0.22 + 0.05 * sin(h * 2.4 + 4.0 * lnoise(q.x / 23.0, layer, s + 3u)) - 0.18 * max(0.0, 1.0 - fr / 0.14);
    sh += (lhash(int(floor(w.x)), int(floor(w.y)), s) - 0.5) * 0.05;
    vec3 col = kind > 0.5 ? sat1(src * (1.0 + sh * 1.6)) : rockAt(t + sh * 0.5);
    return vec4(mix(col, vec3(0.110, 0.055, 0.031), fl * 0.9), 1.0);
}

//# node lab_suns | Shadows of three suns | Picture filters | gqpaint
//# about Only the colored shadows that the dark parts throw are drawn, the things themselves stay bare paper.
//# use screen
//# in scene picture
//# knob level What_is_solid 0.03 0.97 0.45
//# knob len Shadow_length 2 150 20
//# color paper Paper 0.98 0.97 0.94
//# color one First_shadow 0 0.667 0.902
//# color two Second_shadow 0.902 0.157 0.549
//# color three Third_shadow 1 0.843 0
//# toggle evening Low_suns 0
vec4 lab_suns(vec3 p, float level, float len, vec3 paper, vec3 one, vec3 two, vec3 three, float evening) {
    vec2 w = toPix(p.xy);
    float solid = sst(level + 0.03, level - 0.03, tone(onWhite(scene(p.xy)))), far = evening > 0.5 ? len * 2.6 : len;
    vec3 col = paper;
    for (int k = 0; k < 3; k++) {
        float ang = k == 0 ? 1.9207963 : k == 1 ? 3.6651914 : 5.7595865, a = 0.0;
        if (evening > 0.5) ang = k == 0 ? 0.25 : k == 1 ? 2.9 : 1.75;
        vec2 d = vec2(cos(ang), sin(ang));
        for (int j = -2; j <= 2; j++) a += sst(level + 0.03, level - 0.03, tone(onWhite(scene(toPos(w - d * (far + float(j) * max(0.6, far * 0.06)))))));
        a = clamp(a / 5.0, 0.0, 1.0) * (1.0 - solid);
        col *= mix(vec3(1.0), k == 0 ? one : k == 1 ? two : three, a * 0.97);
    }
    return vec4(col, 1.0);
}

//# node lab_moire | Two line screens | Picture filters | gqpaint
//# about Two sets of lines lie on each other and the picture is only how far they are out of step.
//# use screen
//# in scene picture
//# knob period Line_distance 2 30 7
//# knob contrast Contrast 0.2 4 1.4
//# color ink First_ink 0.05 0.05 0.08
//# color ink_b Second_ink 0.05 0.05 0.08
//# color paper Paper 0.97 0.96 0.93
//# choice kind Lines Slanted|Upright|Rings 0
vec4 lab_moire(vec3 p, float period, float contrast, vec3 ink, vec3 ink_b, vec3 paper, float kind) {
    vec2 w = toPix(p.xy);
    float l = 0.0;
    for (int j = -1; j <= 1; j++) {
        for (int i = -1; i <= 1; i++) l += tone(onWhite(scene(toPos(w + vec2(float(i), float(j)) * 1.7))));
    }
    float dark = clamp((0.5 - l / 9.0) * contrast + 0.5, 0.0, 1.0), u = kind < 0.5 ? (w.x + w.y) * 0.70710678 : kind < 1.5 ? w.x : length(w);
    float f = u / period, g = f + dark * 0.5;
    f = abs(f - floor(f + 0.5)) * period;
    g = abs(g - floor(g + 0.5)) * period;
    vec3 col = mix(paper, ink, clamp(period * 0.25 + 0.5 - f, 0.0, 1.0));
    return vec4(mix(col, ink_b, clamp(period * 0.25 + 0.5 - g, 0.0, 1.0)), 1.0);
}

const vec4 SCRIPT[5] = vec4[5](vec4(0.08, 0.06, 0.92, 0.06), vec4(0.5, 0.06, 0.5, 0.94), vec4(0.5, 0.48, 0.86, 0.48), vec4(0.18, 0.42, 0.18, 0.94), vec4(0.0, 0.94, 1.0, 0.94));

//# node lab_tally | Tally marks | Picture filters | gqpaint
//# about The darkness of every spot is counted out from 0 to 10 in hand drawn strokes.
//# use screen
//# in scene picture
//# knob size Size 6 60 16
//# knob messy Messiness 0 1 0.5
//# knob contrast Contrast 0.2 4 1.3
//# color ink Ink 0.08 0.10 0.30
//# color paper Paper 0.97 0.96 0.92
//# choice kind Marks Gates|Chinese 0
vec4 lab_tally(vec3 p, float size, float messy, float contrast, vec3 ink, vec3 paper, float kind) {
    vec2 w = toPix(p.xy), cell = vec2(size * (kind > 0.5 ? 1.8 : 1.9), size), g = floor(w / cell), at = g * cell;
    float l = 0.0;
    for (int j = 0; j < 3; j++) {
        for (int i = 0; i < 3; i++) l += tone(onWhite(scene(toPos(at + (vec2(float(i), float(j)) + 0.5) / 3.0 * cell))));
    }
    int n = int(clamp((0.5 - l / 9.0) * contrast + 0.5, 0.0, 1.0) * 10.0 + 0.5);
    uint sd = 7u + uint(int(g.y) * 977 + int(g.x) * 31);
    float pad = size * 0.16, rad = max(0.45, size * 0.055), slop = size * (0.02 + messy * 0.16), cov = 0.0;
    float sp = (cell.x - 2.0 * pad) / 9.5, s = size - 2.0 * pad, gap = (cell.x - 2.0 * s) / 3.0;
    if (kind > 0.5) slop *= 0.6;
    for (int k = 0; k < n; k++) {
        int group = k / 5, m = k - group * 5;
        vec2 a = at, b = at;
        if (kind > 0.5) {
            vec2 o = at + vec2(gap + float(group) * (s + gap), pad);
            a = o + SCRIPT[m].xy * s;
            b = o + SCRIPT[m].zw * s;
        } else {
            float gx = pad + float(group) * sp * 5.5 + sp * 0.5;
            if (m < 4) {
                a += vec2(gx + float(m) * sp, pad);
                b += vec2(gx + float(m) * sp + sp * 0.15, size - pad);
            } else {
                a += vec2(gx - sp * 0.6, size - pad - size * 0.12);
                b += vec2(gx + 3.6 * sp, pad + size * 0.12);
            }
        }
        a += (vec2(lhash(k, 1, sd), lhash(k, 2, sd)) - 0.5) * slop;
        b += (vec2(lhash(k, 3, sd), lhash(k, 4, sd)) - 0.5) * slop;
        vec2 mid = (a + b) * 0.5 + (vec2(lhash(k, 5, sd), lhash(k, 6, sd)) - 0.5) * slop * 0.4;
        cov = max(cov, clamp(rad + 0.5 - min(segD(w, a, mid), segD(w, mid, b)), 0.0, 1.0));
    }
    return vec4(mix(paper, ink, cov), 1.0);
}

//# node lab_slit | Slit camera | Picture filters | gqpaint
//# about Every column is taken a moment later while the picture moves, and each color a bit apart.
//# use screen
//# in scene picture
//# knob amount How_much_it_moves 0 1.5 0.7
//# knob apart Color_delay 0 0.1 0.027
//# knob waves Waves 0.2 4 1
//# choice kind Movement Sway|Spin|Breathe|Blink 0
vec4 lab_slit(vec3 p, float amount, float apart, float waves, float kind) {
    vec2 w = toPix(p.xy);
    float W = wideOf(), least = min(W, CH);
    vec4 got[3];
    for (int k = 0; k < 3; k++) {
        float tau = w.x / W + 0.5 + float(k - 1) * apart;
        vec2 q = w;
        if (kind < 0.5) {
            float a = amount * least * 0.28;
            q += vec2(a * 0.45 * sin(tau * TAU * 0.8 * waves + 2.0), a * sin(tau * TAU * 1.4 * waves + 0.7) + a * 0.25 * sin(tau * TAU * 4.1 * waves));
        } else if (kind < 1.5) q = spin(w, (tau - 0.5) * amount * 3.2 * waves);
        else if (kind < 2.5) q = w / max(1.0 + amount * 0.55 * sin(tau * TAU * 1.25 * waves), 0.1);
        else {
            float d = (tau - 0.5) / 0.16 * waves;
            q.y = w.y / max(0.04, 1.0 - amount * 0.95 * exp(-d * d));
        }
        got[k] = scene(toPos(q));
    }
    vec3 c = vec3(onWhite(got[0]).r, onWhite(got[1]).g, onWhite(got[2]).b);
    return vec4(sat1(c * (1.0 + (lhash(int(floor(w.x)), 0, 1u) - 0.5) * 0.05)), 1.0);
}

//# node lab_xor | Number lattice | Picture filters | gqpaint
//# about The picture seen through a lattice of triangles that comes from comparing row and column numbers.
//# use screen
//# in scene picture
//# knob size Cell_size 1 30 5 1
//# knob bias Lighter -0.5 0.5 0
//# color dark Dark 0.055 0.043 0.031
//# color leaf Light 0.910 0.627 0.094
//# color pale Brightest 0.804 0.855 0.894
//# toggle own Picture_colors 0
vec4 lab_xor(vec3 p, float size, float bias, vec3 dark, vec3 leaf, vec3 pale, float own) {
    vec2 w = toPix(p.xy), g = floor(w / size);
    vec4 sum = vec4(0.0);
    for (int k = 0; k < 4; k++) sum += scene(toPos((g + vec2(0.25 + 0.5 * float(k & 1), 0.25 + 0.5 * float(k >> 1))) * size));
    vec3 mean = onWhite(sum * 0.25);
    float t = tone(mean) + bias, thr = (float((int(g.x) ^ int(g.y)) & 31) + 0.5) / 32.0;
    if (t <= thr) return vec4(dark, 1.0);
    if (own > 0.5) {
        vec3 h = toHsv(mean);
        return vec4(hsvd(h.x, h.y * 1.3 + 0.1, h.z * 1.15 + 0.1), 1.0);
    }
    return vec4(t > 0.5 + thr * 0.5 ? pale : leaf, 1.0);
}

//# node lab_needles | Compass needles | Picture filters | gqpaint
//# about A field of compass needles that turn further the brighter the picture is.
//# use screen
//# in scene picture
//# knob size Size 6 80 14
//# knob turnby Turn 0 360 90
//# knob sway Sway 0 0.5 0.04
//# color north Needle_north 0.839 0.149 0.149
//# color south Needle_south 0.094 0.086 0.110
//# color paper Paper 0.965 0.910 0.871
vec4 lab_needles(vec3 p, float size, float turnby, float sway, vec3 north, vec3 south, vec3 paper) {
    vec2 w = toPix(p.xy), g = floor(w / size), m = (g + 0.5) * size, v = w - m;
    float l = 0.0;
    for (int j = -1; j <= 1; j++) {
        for (int i = -1; i <= 1; i++) l += tone(onWhite(scene(toPos(m + vec2(float(i), float(j)) * size / 3.0))));
    }
    float beat = sqrt(28.0 + 26.0 * lhash(int(g.x), int(g.y), 4u)), th = l / 9.0 * radians(turnby) + sway * sin(time * beat + 6.0 * lhash(int(g.x), int(g.y), 9u));
    float hl = size * 0.43, hw = max(1.1, size * 0.1);
    vec2 u = vec2(sin(th), -cos(th));
    float t = dot(v, u) / hl, d = abs(v.x * u.y - v.y * u.x);
    float cov = abs(t) < 1.0 ? clamp(hw * (1.0 - abs(t)) - d + 0.6, 0.0, 1.0) : 0.0;
    vec3 col = mix(paper, t > 0.0 ? north : south, cov);
    if (size >= 9.0) col = mix(col, vec3(0.980, 0.941, 0.784), 0.9 * clamp(hw * 0.7 - length(v) + 0.5, 0.0, 1.0));
    return vec4(col, 1.0);
}

//# node lab_fur | Combed fur | Picture filters | gqpaint
//# about The picture as a pelt whose hairs follow its edges.
//# use screen
//# in scene picture
//# knob hair Hair_length 2 24 12 1
//# knob fine Fineness 0.2 2 0.85
//# knob comb Combed_to 0 360 270
//# knob curl Curl 0 6 1
//# knob shine Shine 0 3 1
vec4 lab_fur(vec3 p, float hair, float fine, float comb, float curl, float shine) {
    vec2 w = toPix(p.xy), first = vec2(0.0, 1.0);
    float wv = (lnoise(w.x * 0.03, w.y * 0.03, 1u) - 0.5) * curl - radians(comb), acc = 0.0, all = 0.0;
    vec2 way = vec2(cos(wv), sin(wv));
    int L = int(hair + 0.5);
    for (int side = 0; side < 2; side++) {
        vec2 q = w, dir = vec2(0.0);
        for (int k = 0; k <= L; k++) {
            float gx = tone(scene(toPos(q + vec2(3.0, 0.0))).rgb) - tone(scene(toPos(q - vec2(3.0, 0.0))).rgb);
            float gy = tone(scene(toPos(q + vec2(0.0, 3.0))).rgb) - tone(scene(toPos(q - vec2(0.0, 3.0))).rgb);
            float gl = sqrt(gx * gx + gy * gy);
            vec2 t = vec2(-gy, gx) / (gl + 0.00001);
            if (dot(t, way) < 0.0) t = -t;
            t = mix(way, t, sst(0.02, 0.2, gl));
            t /= length(t) + 0.00001;
            if (k == 0) {
                first = t;
                dir = side == 0 ? t : -t;
            } else dir = dot(t, dir) < 0.0 ? -t : t;
            if (side == 0 || k > 0) {
                float wt = 1.0 - float(k) / float(L + 1);
                acc += lnoise(q.x * fine, q.y * fine, 2u) * wt;
                all += wt;
            }
            q += dir;
        }
    }
    float v = clamp((acc / all - 0.5) * (2.2 + sqrt(hair) * 0.55) + 0.5, 0.0, 1.0);
    v = clamp(v * (0.75 + 0.5 * lfbm(w.x * 0.05, w.y * 0.05, 6u)), 0.0, 1.0);
    vec4 col = dim(scene(toPos(w - first * hair * 0.35)), 0.38 + 1.05 * v);
    return toward(col, vec3(1.0, 0.957, 0.878), max(v - 0.82, 0.0) * 1.6 * shine);
}

//# node lab_cylinder | Mirror cylinder | Picture filters | gqpaint
//# about The picture is stretched around a ring and a chrome cylinder in the middle bends it back.
//# use screen
//# in scene picture
//# knob size Cylinder 0.1 0.6 0.31
//# color paper Paper 0.95 0.94 0.90
//# choice kind Ring Full|Three_quarters|Half 0
vec4 lab_cylinder(vec3 p, float size, vec3 paper, float kind) {
    vec2 w = toPix(p.xy), whole = vec2(wideOf(), CH);
    float R1 = CH * 0.5 - 0.5, R0 = R1 * size, rho = length(w), span_a = kind < 0.5 ? TAU : kind < 1.5 ? TAU * 0.75 : PI;
    if (rho < R0) {
        if (rho > R0 - 1.4) return vec4(0.118, 0.118, 0.149, 1.0);
        vec2 n = w / R0;
        vec3 s = onWhite(scene(toPos(vec2(asin(clamp(n.x, -1.0, 1.0)) / PI, n.y * 0.5) * whole)));
        float sh = 0.55 + 0.45 * sqrt(max(0.0, 1.0 - n.x * n.x)), hi = exp(-((n.x + 0.45) / 0.13) * ((n.x + 0.45) / 0.13)) * 0.55;
        return vec4(mix(s * sh * vec3(0.92, 0.96, 1.0), vec3(1.0), hi + (rho > R0 - 3.0 ? 0.25 : 0.0)), 1.0);
    }
    vec3 col = paper;
    if (rho <= R1) {
        float a = atan(w.y, w.x) + PI * 0.5;
        if (a > PI) a -= TAU;
        if (abs(a) <= span_a * 0.5) {
            float t = (rho - R0) / (R1 - R0);
            col = onWhite(scene(toPos(vec2(-a / span_a, 0.5 - pow(clamp(t, 0.0, 1.0), 0.8)) * whole)));
            if (t > 0.985) col *= 0.65;
        }
    }
    float sr = length(w - R0 * vec2(0.18, 0.24));
    return vec4(col * (1.0 - 0.38 * sst(R0 * 1.06, R0 * 0.85, sr)), 1.0);
}

//# node lab_tape | Worn videotape | Picture filters | gqpaint
//# about A tape that is played, paused or rewound, with a torn band and smeared colors.
//# use screen
//# in scene picture
//# knob wear Wear 0 2.5 1
//# knob band_h Band_height 0.02 0.4 0.1
//# knob seed Seed 0 999 1 1
//# toggle moving Moving 1
//# choice kind Kind Play|Pause|Rewind 0
vec4 lab_tape(vec3 p, float wear, float band_h, float seed, float moving, float kind) {
    vec2 w = toPix(p.xy);
    float x = floor(w.x), y = floor(w.y), fy = y / CH + 0.5, tick = moving > 0.5 ? floor(mod(time, 200.0) * 15.0) : 0.0;
    uint s = seedOf(seed), sd = s + uint(tick) * 101u;
    int iy = int(y);
    float off = sin(y * 0.13 + float(s & 63u) + tick * 0.4) * 0.8 * wear + (lnoise(y * 0.2, 1.0, sd) - 0.5) * 3.0 * wear, band = 0.0;
    float b1 = 0.55 + 0.3 * lhash(1, 1, s) + (moving > 0.5 ? 0.06 * sin(time * 0.9) : 0.0), b2 = 0.12 + 0.25 * lhash(2, 2, s);
    if (kind < 0.5) {
        float d = (fy - b1) / band_h;
        band = max(1.0 - d * d, 0.0);
        off += band * (lnoise(y * 0.7, 3.0, sd) * 50.0 - 12.0) * wear;
    } else if (kind < 1.5) {
        float d = (fy - b1) / (band_h * 0.5), e = (fy - b2) / (band_h * 0.4);
        band = max(max(1.0 - d * d, 1.0 - e * e), 0.0);
        off += band * (lhash(iy, 5, sd) * 18.0 - 4.0) * wear;
    } else {
        float ph = fract(fy * 3.3 + 0.3 - (moving > 0.5 ? time * 0.8 : 0.0));
        band = ph < 0.18 ? sin(ph / 0.18 * PI) : 0.0;
        off += fy * 48.0 * wear + band * lnoise(y * 0.9, 4.0, sd) * 34.0 * wear;
    }
    if (fy > 0.93) off += (fy - 0.93) / 0.07 * 16.0 * wear;
    vec2 at = vec2(w.x + off, w.y);
    vec4 m = scene(toPos(at));
    float Y = (tone(scene(toPos(at - vec2(1.0, 0.0))).rgb) + 2.0 * tone(m.rgb) + tone(scene(toPos(at + vec2(1.0, 0.0))).rgb)) * 0.25;
    vec3 c = vec3(0.0);
    for (int k = -3; k <= 3; k++) {
        vec3 q = scene(toPos(at + vec2(float(k) * 1.7 - 3.0 * wear, 0.0))).rgb;
        c += q - vec3(tone(q));
    }
    c = (vec3(Y) + c * 0.8 / 7.0) * vec3(0.9, 0.88, 0.86) + vec3(0.071, 0.047, 0.078);
    c += (lhash(int(x), iy, sd) - 0.5) * 0.063 * wear;
    if (band > 0.0) {
        if (lhash(int(floor(x / 3.0)), iy, sd + 9u) < band * 0.45) c = vec3(0.588 + 0.412 * lhash(int(x), iy, sd + 3u));
        else c += band * vec3(0.118, 0.118, 0.141);
    }
    if ((iy & 1) != 0) c *= 0.92;
    return vec4(sat1(c), 1.0);
}

//# node lab_fax | Fax machine | Picture filters | gqpaint
//# about A crooked fax in pure black and white, or a photocopy of a photocopy.
//# use screen
//# in scene picture
//# knob contrast Contrast 0.5 4 1.9
//# knob light Lighter -0.3 0.4 0.09
//# knob tilt Tilt -0.1 0.1 0.02
//# knob dirt Dirt 0 2 1
//# knob seed Seed 0 999 1 1
//# choice kind Kind Fax|Photocopy 0
vec4 lab_fax(vec3 p, float contrast, float light, float tilt, float dirt, float seed, float kind) {
    vec2 w = toPix(p.xy);
    int x = int(floor(w.x)), y = int(floor(w.y));
    uint s = seedOf(seed);
    float W = wideOf();
    if (kind < 0.5) {
        int row = y >> 1;
        float yy = float(row * 2) + 1.0;
        if (lhash(0, row, s + 7u) < 0.03 * dirt) yy -= 2.0;
        float l = tone(onWhite(scene(toPos(spin(vec2(w.x, yy), tilt)))));
        l = (l - 0.5) * contrast + 0.5 + light;
        bool black = l < 0.5 + (bay4(x, row) - 0.5) * 0.431 + (lhash(x, y, s) - 0.5) * 0.157;
        for (int i = 0; i < 4; i++) {
            float sx = (lhash(i, 21, s) - 0.5) * W, s0 = lhash(i, 22, s) - 0.5;
            if (float(i) < dirt * 2.0 + 0.5 && x == int(floor(sx)) && w.y > s0 * CH && w.y < (s0 + lhash(i, 23, s) * 0.8) * CH) black = true;
        }
        vec3 paper = mix(vec3(0.949, 0.937, 0.894), vec3(0.886, 0.867, 0.800), lhash(x >> 2, y >> 2, s + 1u) * 0.5 * dirt);
        return vec4(black ? vec3(0.110, 0.110, 0.118) : paper, 1.0);
    }
    // nine copies of copies: each one 1.26 times harder and a touch lighter, a bit larger and softer than the last
    float l = 0.0, k = pow(1.0 + 0.137 * contrast, 9.0);
    for (int j = -1; j <= 1; j++) {
        for (int i = -1; i <= 1; i++) l += tone(onWhite(scene(toPos(spin(w / 1.065 + vec2(float(i), float(j)) * 1.6 - vec2(0.0, 6.0), tilt * 0.5)))));
    }
    l = (l / 9.0 - 0.5) * k + 0.5 + light / 0.09 * 0.0196 * (k - 1.0) / max(pow(k, 1.0 / 9.0) - 1.0, 0.0001);
    if (lhash(x, y, s + 31u) < 0.0108 * dirt) l -= 0.667;
    l = clamp(l, 0.0, 1.0);
    float e = min(W * 0.5 - abs(w.x), CH * 0.5 - abs(w.y)), ew = 19.0;
    if (e < ew) l *= 1.0 - (1.0 - e / ew) * (0.5 + 0.5 * lnoise(w.x * 0.3, w.y * 0.3, s)) * min(dirt, 1.0);
    return vec4(mix(vec3(0.078), vec3(0.969, 0.965, 0.945), l), 1.0);
}

//# node lab_corrupt | Corrupted file | Picture filters | gqpaint
//# about The picture file opened in a text editor and saved: rows slip, colors swap, bytes stick.
//# use screen
//# in scene picture
//# knob damage Damage 0 1 0.6
//# knob band Row_height 0.2 6 1
//# knob seed Seed 0 999 1 1
//# knob rate Changes_per_second 0 20 0
vec4 lab_corrupt(vec3 p, float damage, float band, float seed, float rate) {
    vec2 w = floor(toPix(p.xy) / 1.0), W = floor(vec2(wideOf(), CH) * 0.5);
    uint sd = seedOf(seed) + uint(floor(mod(time * rate, 5000.0))) * 17u;
    int x = int(w.x + W.x), y = int(w.y + W.y);
    float bh = floor((2.0 + floor(lhash(0, y / 20, sd + 1u) * 9.0)) * band + 0.5);
    bh = max(bh, 1.0);
    int bd = int(floor(float(y) / bh));
    float m = lhash(bd, 2, sd);
    vec4 q = scene(p.xy);
    if (lhash(bd, 1, sd) > 0.35 + 0.65 * damage) m = 0.1;
    if (damage <= 0.0) return q;
    if (m < 0.42) {
        int bo = 1 + int(lhash(bd, 3, sd) * 2.99), sh = int((lhash(bd, 4, sd) - 0.5) * 70.0 * damage);
        vec3 c = vec3(0.0);
        for (int k = 0; k < 3; k++) {
            int at = max(0, (x + sh) * 3 + k + bo), col = at / 3, ch = at - col * 3;
            vec3 s = scene(toPos(vec2(float(col) + 0.5 - W.x, w.y + 0.5))).rgb;
            float v = ch == 0 ? s.r : ch == 1 ? s.g : s.b;
            if (k == 0) c.r = v;
            else if (k == 1) c.g = v;
            else c.b = v;
        }
        return vec4(min(c, vec3(q.a)), q.a);
    }
    if (m < 0.6) return scene(toPos(vec2(w.x + 0.5, float(bd) * bh - W.y + 0.5 - floor(lhash(bd, 5, sd) * 30.0 * damage))));
    if (m < 0.8) {
        int part = 6 + int(lhash(bd, 6, sd) * 40.0), sx = x - wrapi(x + int(lhash(bd, 7, sd) * float(part)), part);
        return scene(toPos(vec2(float(sx) + 0.5 - W.x, w.y + 0.5)));
    }
    if (m < 0.93) {
        int k = int(lhash(bd, 9, sd) * 2.99), mask = lhash(bd, 8, sd) < 0.5 ? 0x80 : 0xE0;
        ivec3 c = ivec3(sat1(q.rgb) * 255.0 + 0.5);
        if (k == 0) c.r ^= mask;
        else if (k == 1) c.g ^= mask;
        else c.b ^= mask;
        return vec4(min(vec3(c) / 255.0, vec3(q.a)), q.a);
    }
    return lhash(bd, 10, sd) < 0.5 ? vec4(0.0, 0.0, 0.0, 1.0) : vec4(1.0, 0.0, 1.0, 1.0);
}

const vec3 TELE[8] = vec3[8](vec3(0.0), vec3(1.0, 0.0, 0.0), vec3(0.0, 1.0, 0.0), vec3(1.0, 1.0, 0.0), vec3(0.0, 0.0, 1.0), vec3(1.0, 0.0, 1.0), vec3(0.0, 1.0, 1.0), vec3(1.0));

//# node lab_teletext | Teletext | Picture filters | gqpaint
//# about The picture as a teletext page: six blocks to a letter and only two of eight colors in each.
//# use screen
//# in scene picture
//# knob size Block_size 2 20 5 1
//# toggle gaps Gaps_between_blocks 0
vec4 lab_teletext(vec3 p, float size, float gaps) {
    vec2 w = toPix(p.xy), b = vec2(size, floor(size * 1.34 + 0.5)), cell = b * vec2(2.0, 3.0), g = floor(w / cell) * cell, f = w - g;
    vec3 blk[6];
    for (int k = 0; k < 6; k++) {
        vec4 sum = vec4(0.0);
        for (int i = 0; i < 4; i++) sum += scene(toPos(g + (vec2(float(k & 1), float(k >> 1)) + vec2(0.25 + 0.5 * float(i & 1), 0.25 + 0.5 * float(i >> 1))) * b));
        blk[k] = onWhite(sum * 0.25);
    }
    float best = 1000000000.0;
    int bf = 7, bb = 0;
    for (int back = 0; back < 8; back++) {
        for (int fore = 0; fore < 8; fore++) {
            if (fore == back) continue;
            float cost = 0.0;
            for (int k = 0; k < 6; k++) {
                vec3 d = blk[k] - TELE[fore], e = blk[k] - TELE[back];
                cost += min(dot(d, d), dot(e, e));
            }
            if (back != 0) cost += cost / 8.0 + 0.0308;
            if (cost < best) {
                best = cost;
                bf = fore;
                bb = back;
            }
        }
    }
    int at = clamp(int(f.x / b.x), 0, 1) + 2 * clamp(int(f.y / b.y), 0, 2);
    vec3 d = blk[at] - TELE[bf], e = blk[at] - TELE[bb];
    vec2 r = mod(f, b);
    bool lit = dot(d, d) < dot(e, e) && !(gaps > 0.5 && (r.x >= b.x - 1.0 || r.y >= b.y - 1.0));
    return vec4(lit ? TELE[bf] : TELE[bb], 1.0);
}

//# node lab_craft | Craft fair | Picture filters | gqpaint
//# about The picture done in cross stitch, fuse beads or knitting.
//# use screen
//# in scene picture
//# knob size Stitch_size 4 50 11
//# color cloth Cloth_or_board 0.933 0.910 0.855
//# choice kind Craft Cross_stitch|Fuse_beads|Knitting 0
vec4 lab_craft(vec3 p, float size, vec3 cloth, float kind) {
    vec2 w = toPix(p.xy), cell = vec2(size, kind > 1.5 ? size * 1.25 : size), g = floor(w / cell), f = w / cell - g;
    vec4 sum = vec4(0.0);
    for (int k = 0; k < 9; k++) sum += scene(toPos((g + (vec2(float(k % 3), float(k / 3)) + 0.5) / 3.0) * cell));
    vec3 col = onWhite(sum / 9.0), o = cloth;
    if (kind < 0.5) {
        vec2 e = min(f, 1.0 - f);
        if (mod(floor(w.x) + floor(w.y), 2.0) > 0.5) o *= 0.96;
        if (e.x < 0.1 && e.y < 0.1) o = cloth * 0.7;
        if (e.x > 0.1 && e.y > 0.1) {
            float d1 = abs(f.x - f.y) * 0.7071 / 0.15, d2 = abs(f.x + f.y - 1.0) * 0.7071 / 0.15;
            if (d1 < 1.0) o = col * (1.0 - d1 * d1 * 0.6) * 0.82 * (0.9 + 0.1 * sin((f.x + f.y) * 22.0));
            if (d2 < 1.0) o = col * (1.08 - d2 * d2 * 0.6) * (0.9 + 0.1 * sin((f.x - f.y) * 22.0));
        }
    } else if (kind < 1.5) {
        col = floor(col * 5.0 + 0.5) / 5.0;
        vec2 e = f - 0.5;
        float d = length(e);
        if (d < 0.46 && d > 0.17) {
            float q = (d - 0.315) / 0.145;
            o = col * (1.0 - (e.x + e.y) * 0.55) * (1.0 - q * q * 0.3);
            vec2 h = e + vec2(0.17, 0.2);
            if (dot(h, h) < 0.008) o = mix(o, vec3(1.0), 0.7);
        } else if (d <= 0.17) o = col * 0.45;
        else if (d < 0.55 && e.x + e.y > 0.0) o = cloth * 0.82;
    } else {
        float lu = min(f.x, 1.0 - f.x), wd = 0.2 * sin(PI * f.y) + 0.05, dd = abs(lu - 0.06 - 0.4 * f.y) / wd;
        o = dd < 1.0 ? col * (1.0 - dd * dd * 0.45) * (0.72 + 0.28 * sin(PI * f.y)) * (0.94 + 0.06 * sin(lu * 40.0 + f.y * 12.0)) : col * 0.35;
    }
    return vec4(sat1(o), 1.0);
}

//# node lab_cooked | Cooked picture | Picture filters | gqpaint
//# about The picture deep fried, toasted, or heated unevenly in a microwave.
//# use screen
//# in scene picture
//# in heat number 1
//# knob done How_long 0 2.5 1.2
//# knob seed Seed 0 999 1 1
//# choice kind Kitchen Deep_fryer|Toaster|Microwave 0
vec4 lab_cooked(vec3 p, float heat, float done, float seed, float kind) {
    vec2 w = toPix(p.xy);
    float k = clamp(done * heat, 0.0, 2.5);
    int x = int(floor(w.x)), y = int(floor(w.y));
    uint sd = seedOf(seed);
    vec4 q = scene(p.xy);
    vec3 c = q.rgb;
    if (kind < 0.5) {
        vec2 b = floor(w / 8.0) * 8.0;
        vec3 big = (scene(toPos(b + 2.5)).rgb + scene(toPos(b + 5.5)).rgb) * 0.5;
        float Y = tone(c);
        c = vec3(Y) + mix(c - vec3(Y), big - vec3(tone(big)), min(1.0, k * 0.4));
        vec3 near = (scene(toPos(w + vec2(1.0, 0.0))).rgb + scene(toPos(w - vec2(1.0, 0.0))).rgb + scene(toPos(w + vec2(0.0, 1.0))).rgb + scene(toPos(w - vec2(0.0, 1.0))).rgb) * 0.25;
        c += (c - near) * k * 1.3;
        float m = (c.r + c.g + c.b) / 3.0;
        c = vec3(m) + (c - vec3(m)) * (1.0 + k * 1.3);
        c = vec3(0.5) + (c - vec3(0.5)) * (1.0 + k * 0.45) + vec3(0.133, 0.031, -0.133) * k;
        c += (lhash(x, y, sd) - 0.5) * k * 0.133;
    } else if (kind < 1.5) {
        float t = k * 0.55 * (0.6 + 0.8 * lfbm(w.x * 0.12, w.y * 0.12, sd));
        vec3 f = clamp(vec3(1.0) - vec3(0.28, 0.55, 0.85) * t, vec3(0.1, 0.07, 0.04), vec3(1.0));
        c = c * f + vec3(0.157, 0.086, 0.0) * t * f;
        c = mix(c, vec3(0.110, 0.071, 0.039), clamp((t - 0.9) * 1.2, 0.0, 1.0));
        if (lhash(x, y, sd + 3u) < 0.06 * k) c *= vec3(0.7, 0.65, 0.6);
    } else {
        float p1 = float(sd & 255u) * 0.1, wave = 0.5 + 0.5 * cos(w.x * 0.11 + p1) * cos(w.y * 0.11 + p1 * 0.7);
        float hot = k * wave * wave, cold = k * (1.0 - wave);
        q = scene(toPos(w + vec2(sin(w.y * 0.3 + p1) * hot * 2.5, -lnoise(w.x * 0.25, w.y * 0.25, sd) * hot * 7.0)));
        c = q.rgb + vec3(0.196, 0.125, 0.031) * hot;
        c = mix(c, vec3(1.0, 0.933, 0.745), clamp((hot - 1.2) * 1.5, 0.0, 1.0));
        c = mix(c, vec3(0.824, 0.910, 1.0), clamp(cold * 0.38, 0.0, 0.75));
        if (lhash(x, y, sd + 5u) > 1.0 - cold * 0.05) c = vec3(1.0);
    }
    return vec4(clamp(c, vec3(0.0), vec3(q.a)), q.a);
}

void nearestTwo(vec2 w, float S, uint s, out float d1, out float d2, out vec2 at, out int id) {
    ivec2 c = ivec2(floor(w / S));
    d1 = 1000000000.0;
    d2 = 1000000000.0;
    at = w;
    id = 0;
    for (int j = c.y - 1; j <= c.y + 1; j++) {
        for (int i = c.x - 1; i <= c.x + 1; i++) {
            vec2 q = (vec2(float(i), float(j)) + 0.5 + (vec2(lhash(i, j, s), lhash(j, i, s + 3u)) - 0.5) * 0.85) * S;
            float d = length(q - w);
            if (d < d1) {
                d2 = d1;
                d1 = d;
                at = q;
                id = i * 7919 + j;
            } else d2 = min(d2, d);
        }
    }
}

//# node lab_dried | Dried ground | Picture filters | gqpaint
//# about The picture dries out and cracks into curling clods.
//# use screen
//# in scene picture
//# in amount number 1
//# knob size Clod_size 8 150 34
//# knob gap Crack_width 0.2 6 1.3
//# knob seed Seed 0 999 1 1
//# color deep Crack_color 0.13 0.09 0.06
vec4 lab_dried(vec3 p, float amount, float size, float gap, float seed, vec3 deep) {
    vec2 w = toPix(p.xy), at = vec2(0.0), a2 = vec2(0.0);
    float d1 = 0.0, d2 = 0.0, f1 = 0.0, f2 = 0.0, gp = gap * amount;
    int id = 0, fine = 0;
    uint s = seedOf(seed);
    if (amount <= 0.001) return scene(p.xy);
    nearestTwo(w, size, s, d1, d2, at, id);
    float e = (d2 - d1) * 0.5 + (lnoise(w.x * 0.3, w.y * 0.3, s) - 0.5) * 1.2;
    if (e < gp) return vec4(deep * (e < gp * 0.5 ? 0.65 : 1.0), 1.0);
    vec4 col = scene(toPos(at + (w - at) * (1.0 + (gp + 1.5) / (size * 0.5))));
    float e2 = e - gp;
    if (e2 < 3.0) col = dim(col, 1.0 - 0.32 * (1.0 - e2 / 3.0));
    if (e2 < 4.0 && w.x - at.x + w.y - at.y < 0.0) col = toward(col, vec3(1.0), 0.18 * (1.0 - e2 / 4.0));
    nearestTwo(w * 2.3, size, s + 11u, f1, f2, a2, fine);
    if ((f2 - f1) * 0.5 / 2.3 < 0.45 && lhash(fine, 3, s) < 0.45) col = toward(col, deep, 0.55);
    return col;
}

//# node lab_pins | Pin screen | Picture filters | gqpaint
//# about Steel pins pushed out of a board as far as the picture is bright, each with its shadow.
//# use screen
//# in scene picture
//# knob size Pin_distance 4 50 10
//# knob contrast Contrast 0.2 4 1.3
//# color metal Pins 0.706 0.729 0.776
//# color board Board 0.149 0.157 0.180
//# toggle flip Dark_sticks_out 0
vec4 lab_pins(vec3 p, float size, float contrast, vec3 metal, vec3 board, float flip) {
    vec2 w = toPix(p.xy);
    float row = size * 0.8660254, R = size * 0.36, shadow = 0.0, headCov = 0.0;
    int j0 = int(floor(w.y / row));
    vec3 head = vec3(0.0), lamp = normalize(vec3(-0.48, -0.62, 0.62));
    for (int j = j0 - 2; j <= j0 + 1; j++) {
        float odd = float(j & 1) * 0.5;
        int i0 = int(floor(w.x / size - odd));
        for (int i = i0 - 2; i <= i0 + 1; i++) {
            vec2 m = vec2((float(i) + odd) * size, float(j) * row);
            vec4 c = scene(toPos(m)) * 0.4;
            c += (scene(toPos(m + vec2(size, size) * 0.25)) + scene(toPos(m - vec2(size, size) * 0.25))) * 0.3;
            float h = clamp((tone(onWhite(c)) - 0.5) * contrast + 0.5, 0.0, 1.0);
            if (flip > 0.5) h = 1.0 - h;
            shadow = max(shadow, clamp(R * 0.82 + 0.5 - segD(w, m, m + vec2(0.78, 0.9) * h * size * 1.25), 0.0, 1.0) * step(0.3, h * size * 1.25));
            float r = R * (0.82 + 0.3 * h), cov = clamp(r + 0.5 - length(w - m), 0.0, 1.0);
            if (cov > headCov) {
                vec2 n = (w - m) / r;
                float nz = sqrt(max(1.0 - dot(n, n), 0.0)), dif = clamp(dot(vec3(n, nz), lamp), 0.0, 1.0), spec = pow(clamp(2.0 * dif * nz - lamp.z, 0.0, 1.0), 14.0);
                head = mix(metal * (0.22 + 0.85 * h) * (0.25 + 0.85 * dif), vec3(1.0), spec * (0.35 + 0.65 * h));
                headCov = cov;
            }
        }
    }
    vec3 col = board * (0.85 + 0.3 * lhash(int(floor(w.x)), int(floor(w.y)), 1u)) * (1.0 - 0.65 * shadow);
    return vec4(sat1(mix(col, head, headCov)), 1.0);
}

//# node lab_filings | Iron filings | Picture filters | gqpaint
//# about Iron filings that lie along the outlines of the picture, or stand away from them.
//# use screen
//# in scene picture
//# knob size Distance 3 30 6
//# knob len Length 0.3 3 1.2
//# color paper Paper 0.96 0.95 0.92
//# toggle cross_way Stand_away 0
vec4 lab_filings(vec3 p, float size, float len, vec3 paper, float cross_way) {
    vec2 w = toPix(p.xy), g = floor(w / size);
    vec3 col = paper;
    for (int j = -1; j <= 1; j++) {
        for (int i = -1; i <= 1; i++) {
            vec2 c = g + vec2(float(i), float(j));
            int a = int(c.x), b = int(c.y);
            vec2 m = (c + 0.5 + (vec2(lhash(a, b, 1u), lhash(a, b, 2u)) - 0.5) * 0.6) * size;
            float gx = tone(onWhite(scene(toPos(m + vec2(3.0, 0.0))))) - tone(onWhite(scene(toPos(m - vec2(3.0, 0.0)))));
            float gy = tone(onWhite(scene(toPos(m + vec2(0.0, 3.0))))) - tone(onWhite(scene(toPos(m - vec2(0.0, 3.0)))));
            float gm = sqrt(gx * gx + gy * gy) * 15.0, ga = gm > 0.0 ? atan(gy, gx) : 0.0, na = lnoise(m.x / (size * 9.0), m.y / (size * 9.0), 3u) * TAU;
            if (cross_way < 0.5) ga += PI * 0.5;
            vec2 v = vec2(cos(2.0 * ga), sin(2.0 * ga)) * gm + vec2(cos(2.0 * na), sin(2.0 * na)) * 0.04;
            float an = atan(v.y, v.x) * 0.5;
            vec3 pc = onWhite(scene(toPos(m)));
            vec2 h = vec2(cos(an), sin(an)) * size * len * (0.8 + 0.4 * lhash(a, b, 4u)) * 0.5;
            col = mix(col, pc * (0.75 - 0.35 * tone(pc)), clamp(1.25 - segD(w, m - h, m + h), 0.0, 1.0));
        }
    }
    return vec4(col, 1.0);
}

const ivec2 AROUND[5] = ivec2[5](ivec2(0, 0), ivec2(0, -1), ivec2(0, 1), ivec2(-1, 0), ivec2(1, 0));

//# node lab_loom | Woven on a loom | Picture filters | gqpaint
//# about The picture as cloth: a dark thread goes over a light one as often as the picture is dark there.
//# use screen
//# in scene picture
//# knob size Thread_width 3 30 6
//# knob contrast Contrast 0.2 4 1.5
//# color warp Dark_thread 0.10 0.16 0.36
//# color weft Light_thread 0.93 0.91 0.85
//# choice kind Weave Twill|Plain|Satin 0
vec4 lab_loom(vec3 p, float size, float contrast, vec3 warp, vec3 weft, float kind) {
    vec2 w = toPix(p.xy), g = floor(w / size), f = w - g * size;
    bool up[5];
    for (int k = 0; k < 5; k++) {
        int i = int(g.x) + AROUND[k].x, j = int(g.y) + AROUND[k].y;
        vec4 sum = vec4(0.0);
        for (int n = 0; n < 4; n++) sum += scene(toPos((vec2(float(i), float(j)) + vec2(0.25 + 0.5 * float(n & 1), 0.25 + 0.5 * float(n >> 1))) * size));
        float d = 0.1 + 0.8 * clamp((0.5 - tone(onWhite(sum * 0.25))) * contrast + 0.5, 0.0, 1.0), t;
        if (kind < 0.5) t = (float(wrapi(i - j, 4)) + bay4(i >> 2, j >> 2)) / 4.0;
        else if (kind < 1.5) t = bay4(i, j);
        else t = (float(wrapi(i * 3 + j, 8)) + 0.5) / 8.0;
        up[k] = d > t;
    }
    bool on = up[0], before = on ? !up[1] : up[3], after = on ? !up[2] : up[4];
    float across = on ? f.x : f.y, along = on ? f.y : f.x, s = 0.5 + 0.5 * sin(PI * across / size), dive = size * 0.4;
    if (before) s *= 0.55 + 0.45 * sst(0.0, dive, along);
    if (after) s *= 0.55 + 0.45 * sst(0.0, dive, size - along);
    s *= 0.9 + 0.1 * sin((across + (on ? along : -along)) * TAU / max(2.0, size * 0.75));
    int thread = int(on ? g.x : g.y);
    s *= 1.0 - 0.16 * lhash(thread, on ? 7 : 13, 1u) - 0.06 * lnoise(float(thread) * 3.1, (on ? w.y : w.x) * 0.05, 6u);
    return vec4((on ? warp : weft) * (1.0 - (1.0 - s) * (on ? 0.85 : 0.6)), 1.0);
}

// the color of a soap film so many nanometers thick: light added up over the wavelengths
vec3 soapFilm(float d) {
    vec3 sum = vec3(0.0), all = vec3(0.0);
    for (int i = 0; i < 17; i++) {
        float l = 390.0 + float(i) * 20.0;
        vec3 e = (vec3(l) - vec3(605.0, 548.0, 452.0)) / vec3(42.0, 45.0, 30.0), c = exp(-e * e);
        c.r += 0.25 * exp(-((l - 445.0) / 22.0) * ((l - 445.0) / 22.0));
        float s = sin(TAU * 1.33 * d / l);
        sum += c * s * s;
        all += c;
    }
    sum = sum / all * 1.7;
    float m = (sum.r + sum.g + sum.b) / 3.0;
    return pow(sat1(vec3(m) + (sum - vec3(m)) * 1.6), vec3(0.8));
}

//# node lab_foam | Soap foam | Picture filters | gqpaint
//# about Bubbles whose skins are as thick as the picture is bright, which gives them their colors.
//# use screen
//# in scene picture
//# knob size Bubble_size 0.2 4 1
//# knob solid How_solid 0 1 0.7
//# knob thick Skin_thickness 50 1100 520
//# knob seed Seed 0 999 1 1
vec4 lab_foam(vec3 p, float size, float solid, float thick, float seed) {
    vec2 w = toPix(p.xy);
    vec4 col = scene(p.xy);
    uint s = seedOf(seed);
    for (int l = 0; l < 3; l++) {
        float S = size * (l == 0 ? 60.0 : l == 1 ? 30.0 : 15.0), r = 0.0, best = 1000.0;
        ivec2 g = ivec2(floor(w / S)), who = ivec2(0);
        vec2 m = vec2(0.0);
        uint sl = s + uint(l) * 13u;
        for (int j = -1; j <= 1; j++) {
            for (int i = -1; i <= 1; i++) {
                ivec2 c = g + ivec2(i, j);
                if (lhash(c.x, c.y, sl) > 0.75) continue;
                float rr = S * (0.28 + 0.3 * lhash(c.x, c.y, sl + 1u));
                vec2 mm = (vec2(c) + 0.25 + 0.5 * vec2(lhash(c.x, c.y, sl + 2u), lhash(c.x, c.y, sl + 3u))) * S;
                float d = length(w - mm);
                if (d < rr + 1.0 && d / rr < best) {
                    best = d / rr;
                    r = rr;
                    m = mm;
                    who = c;
                }
            }
        }
        if (best > 100.0) continue;
        vec2 v = (w - m) / r;
        float d = length(v), edge = clamp((1.0 - d) * r + 0.5, 0.0, 1.0), nz = sqrt(max(0.0, 1.0 - d * d));
        float th = 40.0 + (tone(onWhite(scene(p.xy))) * 0.35 + tone(onWhite(scene(toPos(m)))) * 0.65) * thick;
        th += 90.0 * (lfbm(w.x * 0.07 + v.x * 1.5, w.y * 0.07 + v.y * 0.8, sl + uint(who.x * 7 + who.y * 31)) - 0.5);
        th *= 0.72 + 0.28 * (v.y + 1.0);
        vec3 f = soapFilm(th);
        col = over(vec4(f, 1.0) * (0.45 + 0.5 * solid) * (0.55 + 0.45 * (1.0 - nz)) * edge, col);
        col = over(vec4(f * 0.45, 1.0) * 0.55 * sst(0.86, 0.97, d) * edge, col);
        vec2 h = v + vec2(0.38, 0.42), q = v - vec2(0.42, 0.45);
        col = over(vec4(clamp((1.0 - sqrt(h.x * h.x * 1.6 + h.y * h.y) / 0.24) * 2.5, 0.0, 1.0) * 0.9), col);
        col = over(vec4(max(1.0 - length(q) / 0.14, 0.0) * 0.35), col);
    }
    return col;
}

//# node lab_emboss | Pressed paper | Picture filters | gqpaint
//# about The picture pressed into white paper without any ink, seen only by the light of a lamp.
//# use screen
//# in scene picture
//# knob depth Depth 0 40 11
//# knob soft Softness 0.3 6 1.4
//# color paper Paper 0.957 0.945 0.918
//# choice kind Kind Raised|Sunk|Steps 0
vec4 lab_emboss(vec3 p, float depth, float soft, vec3 paper, float kind) {
    vec2 w = toPix(p.xy), half_box = vec2(wideOf(), CH) * 0.5;
    float h[4];
    for (int k = 0; k < 4; k++) {
        vec2 q = w + (k == 0 ? vec2(1.0, 0.0) : k == 1 ? vec2(-1.0, 0.0) : k == 2 ? vec2(0.0, 1.0) : vec2(0.0, -1.0));
        float sum = 0.0;
        for (int j = -1; j <= 1; j++) {
            for (int i = -1; i <= 1; i++) {
                float d = 1.0 - tone(onWhite(scene(toPos(q + vec2(float(i), float(j)) * soft))));
                if (kind > 1.5) d = floor(d * 3.99) / 3.0;
                sum += (kind > 0.5 && kind < 1.5 ? -d : d) * float((2 - abs(i)) * (2 - abs(j)));
            }
        }
        float e = min(half_box.x - abs(q.x), half_box.y - abs(q.y));
        h[k] = sum / 16.0 - 0.12 * sst(1.2, 6.0, e);
    }
    vec3 lamp = normalize(vec3(-0.55, -0.65, 0.52)), n = normalize(vec3((h[1] - h[0]) * 0.5 * depth, (h[3] - h[2]) * 0.5 * depth, 1.0));
    float v = dot(n, lamp) / lamp.z * (0.97 + 0.03 * lfbm(w.x * 0.9, w.y * 0.25, 1u) + 0.02 * (lhash(int(floor(w.x)), int(floor(w.y)), 1u) - 0.5));
    vec3 plain = paper * 0.9, col = v <= 1.0 ? plain * (0.5 + 0.5 * max(0.0, v)) : mix(plain, vec3(1.0), clamp((v - 1.0) * 4.0, 0.0, 1.0));
    if (v < 1.0) col = mix(col, vec3(0.376, 0.439, 0.627), min((1.0 - v) * 0.6, 1.0) * 0.35);
    return vec4(col, 1.0);
}

// the Lab's 3 x 5 letters, light to dark: nothing . : - + = T X A # 8, five rows of three bits
const int TYPED[11] = int[11](0, 2, 1040, 448, 1488, 3640, 29842, 23213, 11245, 24445, 31727);

//# node lab_typed | Typed letters | Picture filters | gqpaint
//# about The picture typed on a machine, with heavier letters where it is dark.
//# use screen
//# in scene picture
//# knob size Letter_size 1 8 2
//# knob contrast Contrast 0.2 4 1.3
//# color ink Ink 0.10 0.10 0.14
//# color paper Paper 0.955 0.94 0.89
//# toggle own Picture_colors 0
//# toggle flip Light_on_dark 0
vec4 lab_typed(vec3 p, float size, float contrast, vec3 ink, vec3 paper, float own, float flip) {
    vec2 w = toPix(p.xy), cell = vec2(4.0, 6.0) * size, g = floor(w / cell), f = (w - g * cell) / size;
    vec4 sum = vec4(0.0);
    for (int k = 0; k < 6; k++) sum += scene(toPos((g + (vec2(float(k & 1), float(k >> 1)) + 0.5) / vec2(2.0, 3.0)) * cell));
    vec3 mean = onWhite(sum / 6.0);
    float l = clamp((tone(mean) - 0.5) * contrast + 0.5, 0.0, 1.0);
    int n = int((flip > 0.5 ? l : 1.0 - l) * 10.99), cx = int(f.x), cy = int(f.y);
    bool lit = cx < 3 && cy < 5 && ((TYPED[n] >> (14 - cy * 3 - cx)) & 1) == 1;
    vec3 on = own > 0.5 ? mean : ink;
    if (flip > 0.5) return vec4(lit ? (own > 0.5 ? mean : paper) : ink, 1.0);
    return vec4(lit ? on * (0.85 + 0.15 * lhash(int(g.x), int(g.y), 1u)) : paper, 1.0);
}

//# node lab_flag | Waving flag | Picture filters | gqpaint
//# about The picture is a flag on a pole, with folds of light running along it.
//# use screen
//# in scene picture
//# knob size Size 0.2 1 0.72
//# knob folds Folds 0.5 8 2.4
//# knob wave Wave 0 0.3 0.06
//# knob light Light 0 1 0.6
//# knob speed Speed 0 4 1
//# color sky Behind 0.45 0.62 0.80
vec4 lab_flag(vec3 p, float size, float folds, float wave, float light, float speed, vec3 sky) {
    vec2 w = toPix(p.xy), whole = vec2(wideOf(), CH) * size;
    float x = w.x + whole.x * 0.5, u = x / whole.x, turns = u * folds - time * speed * 0.75;
    float post = w.x + whole.x * 0.5 + 3.0, top = -whole.y * 0.5;
    if (length(vec2(post - 1.5, w.y - top + 5.0)) < 3.0) return vec4(0.910, 0.753, 0.251, 1.0);
    if (post >= 0.0 && post < 3.0 && w.y > top - 4.0) return vec4(post < 1.0 ? vec3(0.690, 0.690, 0.722) : post < 2.0 ? vec3(0.439, 0.439, 0.471) : vec3(0.251, 0.251, 0.282), 1.0);
    float v = (w.y - top - wave * whole.y * u * (sin(turns * TAU) + u * 1.2)) / whole.y;
    if (u < 0.0 || u > 1.0 || v < 0.0 || v > 1.0) return vec4(sky, 1.0);
    vec3 col = onWhite(scene(vec2((u - 0.5) * wideOf() / CH, 0.5 - v)));
    float lit = cos(turns * TAU + v * 0.75) * u * light * 0.4;
    return vec4(lit > 0.0 ? mix(col, vec3(1.0), lit) : col * (1.0 + lit), 1.0);
}

const int SET_AT[12] = int[12](0, 2, 6, 8, 12, 16, 20, 24, 28, 32, 37, 45);
const int SET_C[45] = int[45](0x000000, 0xffffff,
    0x000000, 0x555555, 0xaaaaaa, 0xffffff,
    0x161314, 0xcbad91,
    0x0c2e0e, 0x2b561d, 0x69804a, 0xbdb460,
    0x010b12, 0x164619, 0x4e8f55, 0xadc165,
    0x000000, 0x6f4b2b, 0xc27638, 0xdcd483,
    0x000000, 0xae3875, 0x659bb1, 0xffffff,
    0x000000, 0x5b2c2d, 0xbc4042, 0xdcd483,
    0x161314, 0x5a402f, 0xa8996b, 0xedf5f4,
    0x010b12, 0x26335e, 0x5279af, 0x91b3c0, 0xedf5f4,
    0x000000, 0x231f42, 0x61234a, 0x8c3638, 0xc27638, 0xd3b56a, 0xdcd483, 0xffffff);
vec3 hexRgb(int c) { return vec3(float((c >> 16) & 255), float((c >> 8) & 255), float(c & 255)) / 255.0; }
int bayBits(int x, int y, int bits) {
    int v = 0;
    for (int i = 0; i < bits; i++) {
        int a = (x >> i) & 1, b = (y >> i) & 1;
        v = v * 4 + (a ^ b) * 2 + b;
    }
    return v;
}
float triUp(int v, int n) { return abs(float(wrapi(v, n)) - float(n) * 0.5 + 0.25); }
float cosUp(int v, int n) { return cos((float(v) + 0.5) / float(n) * TAU); }
const int DOT_N[11] = int[11](2, 4, 8, 8, 6, 8, 4, 4, 6, 8, 8);
float dotRaw(int kind, int x, int y) {
    if (kind < 3) return float(bayBits(x, y, kind + 1));
    if (kind == 4) return -cosUp(x, 6) - cosUp(y, 6);
    if (kind == 5) return -cosUp(x, 8) * cosUp(y, 8);
    if (kind == 6) return triUp(y, 4);
    if (kind == 7) return triUp(x, 4);
    if (kind == 8) return triUp(x + y, 6);
    if (kind == 9) return min(triUp(x + y, 8), triUp(x - y, 8) + 0.6);
    return (((x >> 2) + (y >> 2)) & 1) == 1 ? triUp(x, 4) : triUp(y, 4);
}
// where a spot stands among all the spots of its tile, 0 to 1: this is what makes every pattern equally strong
float dotRank(int kind, int x, int y, uint s) {
    if (kind == 3) return lhash(x, y, s);
    int n = DOT_N[kind], a = wrapi(x, n), b = wrapi(y, n), below = 0, fine = bayBits(a, b, 3);
    float mine = dotRaw(kind, a, b);
    for (int j = 0; j < n; j++) {
        for (int i = 0; i < n; i++) {
            float v = dotRaw(kind, i, j);
            if (v < mine - 0.0001 || (abs(v - mine) <= 0.0001 && bayBits(i, j, 3) < fine)) below++;
        }
    }
    return (float(below) + 0.5) / float(n * n);
}

//# node lab_dither | Dithered color sets | Picture filters | chest-nut
//# about Few colors with a dot pattern between them, in eleven sets from old screens to torchlight.
//# use screen
//# in scene picture
//# knob amount Dither 0 1.5 0.8
//# knob size Dot_size 1 8 2 1
//# knob bias Lighter -0.5 0.5 0
//# knob gamma Gamma 0.4 2.5 1.4
//# knob levels Steps_of_real_colors 2 16 4 1
//# choice dots Pattern Bayer_2x2|Bayer_4x4|Bayer_8x8|White_noise|Dots|Slanted_dots|Lines|Upright_lines|Slanted_lines|Crosshatch|Weave 1
//# choice colors Colors Real_colors|Black_and_white|Four_grays|Ink_on_paper|Handheld|Green_terminal|Amber_terminal|CGA|Blood|Bone|Ice|Torchlight 4
vec4 lab_dither(vec3 p, float amount, float size, float bias, float gamma, float levels, float dots, float colors) {
    vec2 g = floor(toPix(p.xy) / size);
    vec3 c = pow(sat1(onWhite(scene(toPos((g + 0.5) * size)))), vec3(1.0 / gamma));
    int k = int(colors + 0.5) - 1, set_nr = max(k, 0), n = k < 0 ? int(levels + 0.5) : SET_AT[set_nr + 1] - SET_AT[set_nr];
    float push = amount / float(k < 0 ? n : n - 1) * (dotRank(int(dots + 0.5), int(g.x), int(g.y), 1u) - 0.5) + bias;
    if (k < 0) return vec4(min(floor(sat1(c + push) * float(n)), vec3(float(n - 1))) / float(n - 1), 1.0);
    float l = clamp(dot(c, vec3(0.3, 0.59, 0.11)) + push, 0.0, 1.0);
    return vec4(hexRgb(SET_C[SET_AT[k] + min(int(l * float(n)), n - 1)]), 1.0);
}

// ======================================================================== the Lab: pictures out of numbers

//# node lab_julia | Julia flower | Lab | gqpaint
//# about A fractal flower that is different for every angle.
//# use picture
//# knob around Which_one 0 1 0.31
//# knob edge How_filled 0.9 1.1 1
//# knob zoom Zoom 0.2 20 1
//# knob drift Drift 0 1 0.1
//# knob hue Hue 0 360 200
//# choice kind Look Neon|Ink|Rings 0
vec4 lab_julia(vec3 p, float around, float edge, float zoom, float drift, float hue, float kind) {
    float th = (around + time * drift * 0.02) * TAU, view = 3.5 / zoom, m2 = 0.0;
    vec2 c = (vec2(cos(th), sin(th)) * 0.5 - vec2(cos(2.0 * th), sin(2.0 * th)) * 0.25) * edge, z = p.xy * view, dz = vec2(1.0, 0.0);
    int it = 0;
    m2 = dot(z, z);
    for (; it < 175 && m2 < 256.0; it++) {
        dz = 2.0 * vec2(z.x * dz.x - z.y * dz.y, z.x * dz.y + z.y * dz.x);
        z = vec2(z.x * z.x - z.y * z.y, 2.0 * z.x * z.y) + c;
        m2 = dot(z, z);
    }
    if (it >= 175) return kind < 0.5 ? vec4(0.0, 0.0, 0.0, 1.0) : kind < 1.5 ? vec4(vec3(0.7), 1.0) : vec4(0.05, 0.04, 0.08, 1.0);
    float mu = float(it) + 1.0 - log2(max(0.000001, log(m2) * 0.5 / log(2.0)));
    float de = 0.5 * sqrt(m2) * log(m2) * 0.5 / max(0.000001, length(dz)) / view * CH;
    if (kind < 0.5) {
        vec3 k = hsvd(hue + mu * 9.0, 0.8, 1.0) * clamp(exp(-de / 2.5) + 0.15 * exp(-de / 25.0), 0.0, 1.0);
        return vec4(de < 0.6 ? mix(k, vec3(1.0), 0.6) : k, 1.0);
    }
    if (kind < 1.5) return vec4(vec3(1.0 - clamp(clamp(1.3 - de, 0.0, 1.0) + 0.25 * sst(26.0, 175.0, mu), 0.0, 1.0)), 1.0);
    float t = 0.5 - 0.5 * cos(mu * 0.32);
    return vec4(mix(hsvd(hue + t * 80.0, 0.75 - 0.4 * t, 0.08 + 0.92 * t), vec3(1.0), sst(2.0, 0.0, de) * 0.55), 1.0);
}

//# node lab_truchet | Truchet tiles | Lab | gqpaint
//# about Square tiles turned at random that join into endless loops or a maze.
//# use picture
//# knob size Tile_size 8 160 40
//# knob line Line_width 0.02 0.6 0.13
//# knob seed Seed 0 999 1 1
//# color ink Ink 0.12 0.24 0.55
//# color paper Paper 0.98 0.84 0.35
//# choice kind Tiles Arcs|Maze|Triangles 0
vec4 lab_truchet(vec3 p, float size, float line, float seed, vec3 ink, vec3 paper, float kind) {
    vec2 w = toPix(p.xy), g = floor(w / size), f = w / size - g;
    int x = int(g.x), y = int(g.y);
    uint s = seedOf(seed);
    float aa = size / (px * CH), a = 0.0;
    bool o = lhash(x, y, s) >= 0.5, even = ((x + y) & 1) == 0;
    if (kind < 0.5) {
        vec2 q = o ? vec2(1.0 - f.x, f.y) : f;
        a = clamp((0.5 - min(length(q), length(1.0 - q))) * aa + 0.5, 0.0, 1.0);
        if (even == o) a = 1.0 - a;
    } else if (kind < 1.5) {
        a = clamp((line * 0.5 - abs(o ? f.x + f.y - 1.0 : f.x - f.y) * 0.70710678) * aa + 0.5, 0.0, 1.0);
    } else {
        int o4 = int(lhash(x, y, s + 3u) * 3.999);
        float d = (o4 & 1) == 1 ? f.x - f.y : f.x + f.y - 1.0;
        a = clamp(((o4 & 2) == 2 ? -d : d) * 0.70710678 * aa + 0.5, 0.0, 1.0);
    }
    return vec4(mix(paper, ink, a), 1.0);
}

float sideOf(vec2 q, vec2 a, vec2 b) { return (b.x - a.x) * (q.y - a.y) - (b.y - a.y) * (q.x - a.x); }

//# node lab_penrose | Penrose floor | Lab | gqpaint
//# about A floor of two kinds of tiles that never repeats.
//# use picture
//# knob level Smaller_tiles 1 11 6 1
//# knob zoom Zoom 0.2 6 1
//# knob around Turn 0 1 0.03
//# knob grout Grout 0 8 1.5
//# color thick Thick_tile 0.86 0.62 0.36
//# color thin Thin_tile 0.30 0.42 0.52
//# color line Grout_color 0.12 0.10 0.10
vec4 lab_penrose(vec3 p, float level, float zoom, float around, float grout, vec3 thick, vec3 thin, vec3 line) {
    const float PHI = 1.6180340;
    float rad = 1.8, turnA = around * TAU, sector = PI / 5.0;
    vec2 q = p.xy / zoom, a = vec2(0.0);
    float an = atan(q.y, q.x) - turnA, i = floor(an / sector + 0.5);
    float a1 = (i - 0.5) * sector + turnA, a2 = (i + 0.5) * sector + turnA;
    vec2 b = vec2(cos(a1), sin(a1)) * rad, c = vec2(cos(a2), sin(a2)) * rad;
    if (mod(i, 2.0) > 0.5) {
        vec2 t = b;
        b = c;
        c = t;
    }
    int kind = 0;
    for (int n = int(level + 0.5); n > 0; n--) {
        if (kind == 0) {
            vec2 m = a + (b - a) / PHI;
            if (sideOf(q, c, m) * sideOf(b, c, m) >= 0.0) {
                a = c;
                c = b;
                b = m;
            } else {
                vec2 oldA = a;
                a = m;
                b = c;
                c = oldA;
                kind = 1;
            }
        } else {
            vec2 m = b + (a - b) / PHI, r = b + (c - b) / PHI, oldA = a, oldB = b;
            if (sideOf(q, r, a) * sideOf(c, r, a) >= 0.0) {
                a = r;
                b = c;
                c = oldA;
            } else if (sideOf(q, m, r) * sideOf(b, m, r) >= 0.0) {
                a = m;
                b = r;
                c = oldB;
            } else {
                a = r;
                b = m;
                c = oldA;
                kind = 0;
            }
        }
    }
    vec2 mid = floor((b + c) * 0.5 * 300.0 + 0.5);
    vec3 col = (kind == 1 ? thick : thin) * (1.0 + (lhash(int(mid.x), int(mid.y), 3u) - 0.5) * 0.2);
    float e = min(segD(q, a, b), segD(q, a, c)) * zoom;
    return vec4(mix(sat1(col), line, grout > 0.0 ? clamp((grout * 0.5 / CH - e) / px + 0.5, 0.0, 1.0) : 0.0), 1.0);
}

float plateAt(int kind, vec2 q, float n, float m) {
    if (kind < 2) return cos(n * PI * q.x) * cos(m * PI * q.y) + (kind == 0 ? -1.0 : 1.0) * cos(m * PI * q.x) * cos(n * PI * q.y);
    vec2 v = q * 2.0 - 1.0;
    if (kind == 2) return length(v) > 0.0 ? cos(n * atan(v.y, v.x)) * cos((m - 0.5) * PI * length(v)) : 0.0;
    vec2 k = (q - 0.5) * (n + 2.0) * 3.5;
    return cos(k.x) + cos(k.x * 0.5 + k.y * 0.8660254) + cos(k.x * 0.5 - k.y * 0.8660254) - 0.3;
}

//# node lab_plate | Ringing plate | Lab | gqpaint
//# about Sand on a plate that rings: it gathers on the lines that stand still.
//# use picture
//# knob n First_number 1 12 3
//# knob m Second_number 1 16 5
//# knob spread Loose_sand 0.2 8 1.6
//# knob grain Grain_size 1 6 1.5
//# color sand Sand 0.925 0.784 0.471
//# color metal Plate 0.075 0.082 0.102
//# choice kind Plate Square|Diagonal|Round|Six_sided 0
vec4 lab_plate(vec3 p, float n, float m, float spread, float grain, vec3 sand, vec3 metal, float kind) {
    vec2 w = toPix(p.xy), g = floor(w / grain), q = (g + 0.5) * grain / CH + 0.5;
    int k = int(kind + 0.5);
    vec3 col = metal * (0.9 + 0.35 * lhash(int(g.x) >> 1, int(g.y) >> 1, 77u));
    if (k == 2 && length(q - 0.5) > 0.5) return vec4(0.0);
    float f = plateAt(k, q, n, m), e = 1.0 / CH;
    vec2 s = vec2(plateAt(k, q + vec2(e, 0.0), n, m) - f, plateAt(k, q + vec2(0.0, e), n, m) - f);
    float d = abs(f) / (length(s) + 0.004) / (spread * 1.6), heap = 0.92 * exp(-d * d) + 0.02 * exp(-d * 0.2);
    if (lhash(int(g.x), int(g.y), 5u) < heap) col = sand * (0.75 + 0.35 * lhash(int(g.x), int(g.y), 6u));
    return vec4(sat1(col), 1.0);
}

//# node lab_spiral | Endless spiral | Lab | gqpaint
//# about A spiral that winds inward forever, or a tunnel that rushes at you.
//# use picture
//# knob wide Band_width 4 100 40
//# knob speed Speed -4 4 1
//# color one First_color 0.75 0.10 0.45
//# color two Second_color 0.15 0.25 0.80
//# choice kind Kind One_arm|Two_arms|Rainbow|Tunnel 0
vec4 lab_spiral(vec3 p, float wide, float speed, vec3 one, vec3 two, float kind) {
    vec2 w = toPix(p.xy);
    float r = length(w), d = r / (CH * 0.5), th = r > 0.0 ? atan(w.y, w.x) / TAU : 0.0, t = time * 0.75 * (speed - 1.0);
    if (kind > 2.5) return vec4(pulse(one, t - 3.0 * CH * 0.5 / wide / (d * 3.0 + 0.6)) * (0.25 + 0.75 * clamp(d * 1.3, 0.0, 1.0)), 1.0);
    float ph = (kind > 0.5 && kind < 1.5 ? 2.0 : 1.0) * th + r / wide;
    if (kind > 1.5) return vec4(hsv(fract(ph + time * speed * 0.25), 0.8, 1.0), 1.0);
    return vec4(pulse(kind > 0.5 ? mix(one, two, clamp(d, 0.0, 1.0)) : one, ph + t), 1.0);
}

//# node lab_spinner | Loading spinner | Lab | gqpaint
//# about The turning sign that asks you to wait.
//# use picture
//# knob size Size 0.02 0.5 0.2
//# knob thick Thickness 0.2 2 1
//# color tint Color 0.20 0.55 0.95
//# choice kind Kind Dots|Ring|Bars|Typing 0
vec4 lab_spinner(vec3 p, float size, float thick, vec3 tint, float kind) {
    vec2 v = toPix(p.xy) / (size * CH);
    float aa = size * CH, cov = 0.0, ph = 0.0, r = length(v), an = r > 0.0 ? fract(atan(v.y, v.x) / TAU) : 0.0;
    if (kind < 0.5) {
        float i = floor(an * 8.0 + 0.5), a = i * TAU / 8.0;
        cov = clamp((0.2 * thick - length(v - vec2(cos(a), sin(a)) * 0.74)) * aa + 0.5, 0.0, 1.0);
        ph = -i / 8.0;
    } else if (kind < 1.5) {
        cov = clamp((0.16 * thick - abs(r - 0.84)) * aa + 0.5, 0.0, 1.0);
        ph = -an;
    } else if (kind < 2.5) {
        float i = floor(an * 12.0 + 0.5), a = i * TAU / 12.0;
        vec2 u = vec2(cos(a), sin(a));
        cov = clamp((0.08 * thick - segD(v, u * 0.45, u * 0.92)) * aa + 0.5, 0.0, 1.0);
        ph = -i / 12.0;
    } else {
        float i = clamp(floor(v.x / 0.66 + 0.5), -1.0, 1.0);
        cov = clamp((0.24 * thick - length(v - vec2(i * 0.66, 0.0))) * aa + 0.5, 0.0, 1.0);
        ph = -(i + 1.0) * 0.18;
    }
    return vec4(pulse(tint, ph), 1.0) * cov;
}

//# node lab_candle | Candle | Lab | gqpaint
//# about A candle whose flame runs up and sways, with a soft glow.
//# use picture
//# knob size Size 0.05 1 0.33
//# color outer Flame_edge 1 0.416 0.063
//# color inner Flame 1 0.690 0.188
//# color heart Flame_heart 1 0.965 0.784
//# color wax Wax 0.93 0.88 0.76
//# toggle stick With_the_candle 1
vec4 lab_candle(vec3 p, float size, vec3 outer, vec3 inner, vec3 heart, vec3 wax, float stick) {
    // measured with a flame 40 high, its foot at 0,0
    float H = 40.0, wd = H * 0.36, cw = wd * 0.75, top = H * 0.14, unit = size * CH / H;
    vec2 w = toPix(p.xy) / unit;
    vec4 col = vec4(0.0);
    if (stick > 0.5 && w.y > top && w.y < H * 1.9 && abs(w.x) < cw) {
        float u = w.x / cw, sh = 0.62 + 0.38 * (1.0 - u * u) - 0.18 * clamp(u, 0.0, 1.0), lit = clamp(1.0 - (w.y - top) / (H * 0.9), 0.0, 1.0) * 0.35;
        vec3 k = mix(wax * sh, vec3(1.0, 0.753, 0.376), lit);
        if (w.y < top + 2.0) k = mix(k, vec3(1.0), 0.3);
        float drip = segD(w, vec2(cw * 0.55, top), vec2(cw * 0.55, top + H * 0.35)) - 1.7;
        k = mix(k, mix(wax, vec3(1.0), 0.25), 0.9 * clamp(0.5 - drip * unit, 0.0, 1.0));
        col = vec4(k, 1.0);
    }
    float g = max(1.0 - length(w - vec2(0.0, -H * 0.4)) / (H * 1.05), 0.0);
    col = over(vec4(mix(inner, outer, 0.5), 1.0) * g * g * 0.32, col);
    col = over(vec4(0.165, 0.125, 0.094, 1.0) * clamp((1.0 - segD(w, vec2(0.0, H * 0.14), vec2(H * 0.02, -H * 0.12))) * unit + 0.5, 0.0, 1.0), col);
    float u = (H * 0.06 - w.y) / (H * 1.06);
    if (u <= 0.0 || u >= 1.0) return col;
    float hw = wd * 0.5 * (u < 0.32 ? sqrt(u / 0.32) : pow((1.0 - u) / 0.68, 1.1));
    float dx = w.x - H * 0.05 * u * u - sin(time * 2.3 + u * 2.0) * u * u * 1.5, d = abs(dx) / max(0.5, hw);
    float cov = clamp((hw - abs(dx)) * unit + 0.5, 0.0, 1.0);
    vec3 k = heart;
    if (!(d < 0.42 && u < 0.62 && u > 0.1)) {
        k = mix(inner, outer, clamp(d * 1.1 + u * 0.5 - 0.35, 0.0, 1.0));
        if (u < 0.1) k = mix(vec3(0.188, 0.314, 1.0), k, u / 0.1);
        float b = pulseK(-u * 1.15 + 0.42 * sst(-1.0, 1.0, dx) + lfbm(w.x * 0.25, w.y * 0.25, 1u) * 0.35);
        k = clamp(k + (b - 0.5) * 0.35, vec3(0.0), vec3(1.0));
    }
    return over(vec4(k, 1.0) * cov, col);
}

//# node lab_stars | Twinkling sky | Lab | gqpaint
//# about A night full of stars that twinkle each in its own time, the big ones with rays.
//# use picture
//# knob amount How_many 0 1 0.6
//# knob size Star_size 0.5 6 1.5
//# knob seed Seed 0 999 1 1
//# color sky Sky_tint 0.10 0.12 0.45
vec4 lab_stars(vec3 p, float amount, float size, float seed, vec3 sky) {
    vec2 w = toPix(p.xy) / size;
    float v = 0.5 - p.y, n = lfbm(w.x * 0.03, w.y * 0.03, seedOf(seed) + 9u);
    uint s = seedOf(seed);
    vec3 col = mix(mix(vec3(0.008, 0.012, 0.039), sky, 0.12), mix(vec3(0.039, 0.047, 0.133), sky, 0.45), clamp(v * v, 0.0, 1.0));
    col = mix(col, mix(sky, vec3(1.0), 0.3), max(0.0, n - 0.55) * 0.35);
    float S = 11.0;
    ivec2 g = ivec2(floor(w / S));
    for (int j = -1; j <= 1; j++) {
        for (int i = -1; i <= 1; i++) {
            ivec2 c = g + ivec2(i, j);
            if (lhash(c.x, c.y, s) > amount) continue;
            vec2 m = floor((vec2(c) + vec2(lhash(c.x, c.y, s + 1u), lhash(c.x, c.y, s + 2u))) * S) + 0.5, q = abs(w - m);
            float kind = lhash(c.x, c.y, s + 3u), ph = lhash(c.x, c.y, s + 4u), a = 0.0, d = 0.0;
            vec3 tint = mix(vec3(1.0), lhash(c.x, c.y, s + 5u) < 0.5 ? vec3(0.659, 0.784, 1.0) : vec3(1.0, 0.902, 0.627), lhash(c.x, c.y, s + 6u) * 0.6);
            float dotA = clamp(1.0 - max(q.x, q.y), 0.0, 1.0) * 1.4;
            if (kind < 0.7) a = min(dotA, 1.0) * (0.55 + 0.45 * lhash(c.x, c.y, s + 7u));
            else if (kind < 0.94) {
                d = max(q.x, q.y) * 0.1;
                a = max(min(dotA, 1.0), 0.45 * clamp(1.0 - min(q.x, q.y), 0.0, 1.0) * clamp(2.0 - max(q.x, q.y), 0.0, 1.0));
            } else {
                float R = 3.0 + floor(lhash(c.x, c.y, s + 8u) * 4.0), k = max(q.x, q.y);
                d = 0.09 * k;
                a = max(0.9 * clamp(1.0 - k / (R + 1.0), 0.0, 1.0) * clamp(1.0 - min(q.x, q.y), 0.0, 1.0), 0.3 * clamp(1.0 - length(q) / 2.6, 0.0, 1.0));
                a = max(a, min(dotA, 1.0));
            }
            col = mix(col, tint, a * (0.35 + 0.65 * pulseK(ph - d)));
        }
    }
    return vec4(col, 1.0);
}

//# node lab_hazard | Hazard tape | Lab | gqpaint
//# about A strip of striped warning tape with a glint that walks along it.
//# use picture
//# knob wide Tape_width 4 480 70
//# knob stripe Stripe_width 0.2 3 1.05
//# knob slope Angle -90 90 12
//# knob glint Glint 0 1 0.6
//# color one First_color 1 0.784 0
//# color two Second_color 0.094 0.094 0.094
vec4 lab_hazard(vec3 p, float wide, float stripe, float slope, float glint, vec3 one, vec3 two) {
    vec2 w = spin(toPix(p.xy), radians(slope));
    float hw = wide * 0.5, period = wide * stripe, cov = clamp((hw - abs(w.y)) / (px * CH) + 0.5, 0.0, 1.0);
    float f = fract((w.x + w.y) / period), aa = px * CH / period * 1.4;
    vec3 col = mix(two, one, clamp((0.25 - abs(f - 0.25)) / aa + 0.5, 0.0, 1.0));
    if (f > 0.75) col = mix(two, one, clamp((f - 1.0) / aa + 0.5, 0.0, 1.0));
    if (abs(w.y) > hw - 1.2) col = (tone(one) < tone(two) ? one : two) * 0.5;
    col = mix(col, pulse(col, -w.x / period), glint);
    return vec4(col, 1.0) * cov;
}

const vec3 SONG_A[6] = vec3[6](vec3(1.0, 0.75, 0.35), vec3(0.3, 0.75, 0.75), vec3(0.6, 0.25, 0.6), vec3(0.1, 0.15, 0.5), vec3(1.0, 0.6, 0.85), vec3(0.35, 0.5, 0.3));
const vec3 SONG_B[6] = vec3[6](vec3(1.0, 0.55, 0.55), vec3(0.15, 0.45, 0.7), vec3(0.3, 0.12, 0.45), vec3(0.03, 0.03, 0.2), vec3(0.65, 0.55, 1.0), vec3(0.18, 0.3, 0.25));

//# node lab_stage | Stage curtain | Lab | ggmusic
//# about A little theater: slow dithered waves of two colors between red curtains.
//# use picture
//# in loud number 0
//# knob size Pixel_size 1 10 3 1
//# knob curtain Curtain_width 0 200 74
//# knob speed Speed 0 4 1
//# choice song Colors Sunrise|Sea|Plum|Night|Candy|Forest 2
vec4 lab_stage(vec3 p, float loud, float size, float curtain, float speed, float song) {
    vec2 half_box = vec2(wideOf(), CH) * 0.5, c = floor((toPix(p.xy) + half_box) / size), q = (c + 0.5) * size;
    float T = time * speed, by = bay4(int(c.x), int(c.y));
    float v = 0.5 + 0.25 * sin(q.x * 0.013 + T * 0.6) + 0.25 * sin(q.y * 0.021 - T * 0.4 + sin(q.x * 0.009) * 2.0);
    int k = int(song + 0.5);
    vec3 col = v + (clamp(loud, 0.0, 1.0) - 0.3) * 0.35 > by ? SONG_A[k] : SONG_B[k];
    float e = min(q.x, half_box.x * 2.0 - q.x), edge = curtain + (curtain > 0.0 ? 14.0 * sin(q.y * 0.012 + T * 0.7) : 0.0);
    if (e < edge) {
        float f = 0.5 + 0.5 * sin(e * 0.32 + sin(q.y * 0.02 + T) * 1.2);
        col = f > by ? vec3(0.8, 0.05, 0.12) : vec3(0.42, 0.0, 0.08);
        if (e > edge - 5.0) col = vec3(1.0, 0.8, 0.1);
    }
    return vec4(col, 1.0);
}

// clampire's random numbers
float clamHash(int x, int y) {
    uint h = uint(x) * 374761393u + uint(y) * 668265263u;
    h = (h ^ (h >> 13u)) * 1274126177u;
    return float(h ^ (h >> 16u)) / 4294967295.0;
}
float clamNoise(vec2 q) {
    ivec2 i = ivec2(floor(q));
    vec2 f = fract(q);
    f = f * f * (3.0 - 2.0 * f);
    return mix(mix(clamHash(i.x, i.y), clamHash(i.x + 1, i.y), f.x), mix(clamHash(i.x, i.y + 1), clamHash(i.x + 1, i.y + 1), f.x), f.y);
}

//# node lab_print_sea | Printed sea floor | Lab | clampire
//# about A sea floor printed in two colors of dots, with slanted sunlight and drifting specks.
//# use picture
//# knob scale Scale 0.3 4 1
//# knob drift Drift 0 60 6
//# knob rays Sun_rays 0 5 1
//# color paper Paper 0.957 0.925 0.859
//# color big Large_dots 0.055 0.549 0.573
//# color little Small_dots 1 0.239 0.498
//# color sun Sunlight 1 0.788 0.235
vec4 lab_print_sea(vec3 p, float scale, float drift, float rays, vec3 paper, vec3 big, vec3 little, vec3 sun) {
    vec2 s = toPix(p.xy) + vec2(wideOf(), CH) * 0.5, w = s / scale + vec2(time * drift, 0.0);
    vec2 a = (floor(w / 16.0) + 0.5) * 16.0, b = (floor(w / 8.0) + 0.5) * 8.0;
    float aa = scale / (px * CH), n = clamNoise(a / 300.0) * 0.65 + clamNoise(a / 90.0) * 0.35, r = min((n - 0.45) * 13.0, 7.0);
    vec3 col = paper;
    if (r > 0.4) col = mix(col, col * big, 0.4 * clamp((r - length(w - a)) * aa + 0.5, 0.0, 1.0));
    r = min((clamNoise(b / 220.0 + vec2(40.0, -30.0)) - 0.62) * 9.0, 3.6);
    if (r > 0.3) col = mix(col, little, 0.26 * clamp((r - length(w - b)) * aa + 0.5, 0.0, 1.0));
    float W = wideOf(), H = CH;
    for (int i = 0; i < 5; i++) {
        float k = float(i), x = mod(k * W * 0.27 + time * 12.0 * ((i & 1) == 1 ? 1.0 : -0.6), W * 1.4) - W * 0.2, wd = 40.0 + k * 18.0, y = s.y / H;
        float left = x - y * (H * 0.45 + wd * 0.5), right = x + wd - y * H * 0.45;
        if (s.x > left && s.x < right) col = mix(col, col * sun, min(0.09 * rays, 1.0));
    }
    for (int i = 0; i < 40; i++) {
        float x = mod(clamHash(i, 1) * W * 1.2 + sin(time * 0.5 + float(i)) * 12.0, W * 1.2) - W * 0.1;
        float y = mod(clamHash(i, 2) * H * 1.2 + time * (8.0 + clamHash(i, 3) * 14.0), H * 1.2) - H * 0.1, z = 1.5 + clamHash(i, 4) * 1.5;
        if (s.x > x && s.x < x + z && s.y > y && s.y < y + z) col = mix(col, col * vec3(0.149, 0.184, 0.435), 0.18);
    }
    return vec4(col, 1.0);
}

// ======================================================================== simulations
// Their colors are their state, so read them with a gradient or a threshold.

// the middle of a cell of n pixels, as a place on the picture
vec2 cellPos(vec2 c, float n) { return ((c + 0.5) * n - res * 0.5) * px + vec2(1.0 - mod(n, 2.0)) * 0.5 * px; }
vec2 cellOf(vec2 q, float n) { return floor((q / px + res * 0.5) / n); }

const vec2 CORAL_FK[4] = vec2[4](vec2(0.0545, 0.062), vec2(0.0367, 0.0649), vec2(0.029, 0.057), vec2(0.078, 0.061));

//# node lab_coral | Coral growth | Simulations | gqpaint
//# about Two liquids that eat each other and grow into coral, spots, mazes or worms. Red is the food, green the growth.
//# use picture
//# in feed number 0
//# knob more_f Food -0.01 0.01 0
//# knob more_k Decay -0.005 0.005 0
//# knob seed Seed 0 999 1 1
//# choice kind Pattern Coral|Spots|Maze|Worms 0
//# history 16
vec4 lab_coral(vec3 p, float feed, float more_f, float more_k, float seed, float kind) {
    if (frame < 2.0) {
        ivec2 c = ivec2(cellOf(p.xy, 10.0));
        uint s = seedOf(seed);
        return lhash(c.x, c.y, s) < 0.12 ? vec4(0.5, 0.25 + 0.2 * lhash(c.x, c.y, s + 1u), 0.0, 1.0) : vec4(1.0, 0.0, 0.0, 1.0);
    }
    vec2 e = vec2(px, 0.0), c = last(p.xy).rg;
    vec2 side = last(p.xy + e).rg + last(p.xy - e).rg + last(p.xy + e.yx).rg + last(p.xy - e.yx).rg;
    vec2 diag = last(p.xy + vec2(px, px)).rg + last(p.xy - vec2(px, px)).rg + last(p.xy + vec2(px, -px)).rg + last(p.xy + vec2(-px, px)).rg;
    vec2 lap = side * 0.2 + diag * 0.05 - c, fk = CORAL_FK[int(kind + 0.5)] + vec2(more_f, more_k);
    float uvv = c.x * c.y * c.y;
    c += vec2(lap.x - uvv + fk.x * (1.0 - c.x), 0.5 * lap.y + uvv - (fk.x + fk.y) * c.y);
    c.y = max(c.y, clamp(feed, 0.0, 1.0) * 0.3);
    return vec4(clamp(c, vec2(0.0), vec2(1.0)), 0.0, 1.0);
}

//# node lab_maze | Living maze | Simulations | gqpaint
//# about Stripes that push and pull each other into a labyrinth, closing up where the input is dark.
//# use picture
//# in guide number 0.5
//# knob wave Stripe_distance 6 40 12
//# knob follow Follow_the_input 0 3 1.7
//# knob seed Seed 0 999 1 1
//# history
float lab_maze(vec3 p, float guide, float wave, float follow, float seed) {
    if (frame < 2.0) {
        ivec2 c = ivec2(cellOf(p.xy, max(1.0, floor(wave / 7.0))));
        return lhash(c.x, c.y, seedOf(seed)) < 0.5 + (0.5 - guide) * 0.4 ? 0.8 : 0.2;
    }
    float a = 0.0, b = 0.0, wa = 0.0, wb = 0.0, gap = wave * 0.2 * px;
    for (int j = -5; j <= 5; j++) {
        for (int i = -5; i <= 5; i++) {
            float d = float(i * i + j * j), ka = exp(-d / 2.65), kb = exp(-d / 11.5), v = last(p.xy + vec2(float(i), float(j)) * gap).r;
            a += v * ka;
            wa += ka;
            b += v * kb;
            wb += kb;
        }
    }
    float push = (a / wa - b / wb) * 14.0 + (0.5 - guide) * follow;
    return last(p.xy).r * 0.35 + 0.65 / (1.0 + exp(-push * 6.0));
}

//# node lab_life | Game of life | Simulations | gqpaint
//# about Cells live, are born and die by their number of neighbors. Red lives, green is tired, blue is where life was.
//# use picture
//# in seedling number 0
//# knob size Cell_size 1 24 4 1
//# knob wait Frames_per_step 1 60 5 1
//# knob fill Alive_at_the_start 0 1 0.35
//# knob ghost Ghosts_last 0 1 0.98
//# knob seed Seed 0 999 1 1
//# choice kind Rule Conway|High_life|Day_and_night|Brain 0
//# history
vec4 lab_life(vec3 p, float seedling, float size, float wait, float fill, float ghost, float seed, float kind) {
    vec2 c = cellOf(p.xy, size), most = floor(res / size);
    if (frame < 2.0) {
        float a = lhash(int(c.x), int(c.y), seedOf(seed)) < fill ? 1.0 : 0.0;
        return vec4(a, 0.0, a, 1.0);
    }
    vec4 me = last(cellPos(c, size));
    if (mod(frame, max(1.0, wait)) >= 1.0) return me;
    int n = 0;
    for (int j = -1; j <= 1; j++) {
        for (int i = -1; i <= 1; i++) {
            vec2 q = c + vec2(float(i), float(j));
            if ((i == 0 && j == 0) || q.x < 0.0 || q.y < 0.0 || q.x > most.x || q.y > most.y) continue;
            if (last(cellPos(q, size)).r > 0.5) n++;
        }
    }
    int born = 8, stay = 12;
    if (kind > 0.5) born = 72;
    if (kind > 1.5) {
        born = 456;
        stay = 472;
    }
    bool alive = me.r > 0.5, tired = false;
    if (kind > 2.5) {
        tired = alive;
        alive = !alive && me.g < 0.5 && n == 2;
    } else alive = (((alive ? stay : born) >> n) & 1) == 1;
    if (seedling > 0.5) alive = true;
    return vec4(alive ? 1.0 : 0.0, tired ? 1.0 : 0.0, alive ? 1.0 : me.b * ghost, 1.0);
}

//# node lab_sandpile | Sandpile | Simulations | gqpaint
//# about Sand poured on one spot: every heap of four topples onto its neighbors and a square mandala grows.
//# use picture
//# knob size Cell_size 1 16 3 1
//# knob pour Pouring 0 64 16 1
//# knob start Sand_at_the_start 0 3 0 1
//# history 12
vec4 lab_sandpile(vec3 p, float size, float pour, float start) {
    vec2 c = cellOf(p.xy, size), most = floor(res / size);
    // red: 0 to 3 grains. green: fours that are about to topple
    if (frame < 2.0) return vec4(floor(start + 0.5) / 3.0, 0.0, 0.0, 1.0);
    vec4 me = last(cellPos(c, size));
    float h = floor(me.r * 3.0 + 0.5);
    for (int k = 0; k < 4; k++) {
        vec2 q = c + (k == 0 ? vec2(1.0, 0.0) : k == 1 ? vec2(-1.0, 0.0) : k == 2 ? vec2(0.0, 1.0) : vec2(0.0, -1.0));
        if (q.x >= 0.0 && q.y >= 0.0 && q.x <= most.x && q.y <= most.y) h += floor(last(cellPos(q, size)).g * 64.0 + 0.5);
    }
    if (c == floor(most * 0.5)) h += floor(pour + 0.5);
    float fours = min(floor(h / 4.0), 64.0);
    return vec4((h - floor(h / 4.0) * 4.0) / 3.0, fours / 64.0, 0.0, 1.0);
}

//# node lab_wildfire | Wildfire | Simulations | gqpaint
//# about Fire that eats its way through whatever burns, faster upward. Red burns, green can burn, blue is burned.
//# use picture
//# in fuel number 1
//# knob spread Spreading 0.02 1 0.47
//# knob regrow Grows_back 0 0.05 0.004
//# knob sparks New_fires 0 1 0.3
//# knob size Cell_size 1 12 2 1
//# knob seed Seed 0 999 1 1
//# history
vec4 lab_wildfire(vec3 p, float fuel, float spread, float regrow, float sparks, float size, float seed) {
    vec2 c = cellOf(p.xy, size);
    int x = int(c.x), y = int(c.y);
    uint s = seedOf(seed), now = s + uint(mod(frame, 16384.0)) * 97u;
    float wood = clamp(fuel, 0.0, 1.0) * (0.3 + 0.7 * lfbm(c.x * 0.05, c.y * 0.05, s));
    if (frame < 2.0) return vec4(length(c - floor(res / size * vec2(0.5, 0.3))) < 3.0 ? 1.0 : 0.0, wood, 0.0, 1.0);
    vec4 me = last(cellPos(c, size));
    if (me.r > 0.01) {
        float r = me.r - 1.0 / (6.0 + floor(lhash(x, y, s + 3u) * 9.0));
        return r > 0.01 ? vec4(r, 0.0, me.b, 1.0) : vec4(0.0, 0.0, 1.0, 1.0);
    }
    float calm = 1.0;
    for (int k = 0; k < 4; k++) {
        vec2 q = k == 0 ? vec2(1.0, 0.0) : k == 1 ? vec2(-1.0, 0.0) : k == 2 ? vec2(0.0, -1.0) : vec2(0.0, 1.0);
        if (last(cellPos(c + q, size)).r > 0.01) calm *= 1.0 - clamp(me.g * spread * (k == 2 ? 1.6 : k == 3 ? 0.55 : 1.0), 0.0, 1.0);
    }
    if (lhash(x, y, now) > calm) return vec4(1.0, 0.0, me.b, 1.0);
    if (me.g > 0.2 && lhash(x, y, now + 1u) * 65535.0 < 0.5 && lhash(y, x, now + 2u) < sparks) return vec4(1.0, 0.0, me.b, 1.0);
    return vec4(0.0, min(me.g + regrow * wood, wood), max(me.b - regrow, 0.0), 1.0);
}

//# node lab_tank | Ripple tank | Simulations | gqpaint
//# about Real waves that run, bounce off the walls and cross each other. Red is the height, with calm water at a half.
//# use picture
//# in press number 0
//# knob rain Drops 0 1 0.3
//# knob drop Drop_size 1 40 7
//# knob calm Calms_down 0 0.05 0.004
//# knob speed Wave_speed 0.05 0.7 0.5
//# history 2
vec4 lab_tank(vec3 p, float press, float rain, float drop, float calm, float speed) {
    if (frame < 2.0) return vec4(0.5, 0.5, 0.5, 1.0);
    vec2 e = vec2(px, 0.0), me = last(p.xy).rg * 2.0 - 1.0;
    float around = last(p.xy + e).r + last(p.xy - e).r + last(p.xy + e.yx).r + last(p.xy - e.yx).r;
    float h = me.x, v = me.y + speed * speed * (around * 2.0 - 4.0 - 4.0 * h);
    v = (v - h * 0.0005) * (1.0 - calm);
    h += v;
    int beat = int(floor(mod(frame, 60000.0) / 8.0));
    if (mod(frame, 8.0) < 1.0 && lhash(beat, 1, 1u) < rain) {
        vec2 at = (vec2(lhash(beat, 2, 1u), lhash(beat, 3, 1u)) - 0.5) * vec2(res.x / res.y, 1.0);
        float d = length(p.xy - at) / (px * drop);
        h -= 0.35 * exp(-d * d);
    }
    h = mix(h, 0.6, clamp(press, 0.0, 1.0) * 0.2);
    // rounded here to steps the buffer can hold exactly: its own rounding would push all the water the same way
    return vec4(floor(clamp(vec2(h, v), vec2(-1.0), vec2(1.0)) * 1024.0 + 0.5) / 2048.0 + 0.5, 0.5, 1.0);
}
