//# module scr
// Effects over a finished picture, ported from the post passes of the other projects.
// The picture is taken as display colors (gamma encoded). Where the original worked on light, toL / toG go there and back.

float asp() { return res.x / res.y; }
vec2 uvOf(vec2 q) { return vec2(q.x / asp() + 0.5, 0.5 - q.y); }
vec2 posOf(vec2 u) { return vec2((u.x - 0.5) * asp(), 0.5 - u.y); }
// a grid of square cells, so many to the height, counted from the top left
vec2 cellOf(vec2 q, float lines) { return floor(vec2(q.x + 0.5 * asp(), 0.5 - q.y) * lines); }
vec2 cellPos(vec2 c, float lines) { return vec2((c.x + 0.5) / lines - 0.5 * asp(), 0.5 - (c.y + 0.5) / lines); }
float inFrame(vec2 q) { return (abs(q.x) <= 0.5 * asp() && abs(q.y) <= 0.5) ? 1.0 : 0.0; }
vec3 toL(vec3 c) { return pow(max(c, vec3(0.0)), vec3(2.2)); }
vec3 toG(vec3 c) { return pow(max(c, vec3(0.0)), vec3(1.0 / 2.2)); }
float y709(vec3 c) { return dot(c, vec3(0.2126, 0.7152, 0.0722)); }
float y601(vec3 c) { return dot(c, vec3(0.299, 0.587, 0.114)); }
vec4 opaque(vec3 c) { return vec4(clamp(c, 0.0, 1.0), 1.0); }
vec2 spiral(int i, int n) { float a = float(i) * 2.39996323; return sqrt((float(i) + 0.5) / float(n)) * vec2(cos(a), sin(a)); }
float hs(vec2 v, float t) { return rnd3(vec3(floor(v), mod(floor(t), 997.0))); }
float wob(float x, float row) { return vnoise(vec3(x, row, 0.5)); }
float ign(vec2 f) { return fract(52.9829189 * fract(dot(floor(f), vec2(0.06711056, 0.00583715)))); }
vec2 gaussTwo(vec2 r) { float m = sqrt(-2.0 * log(max(r.x, 1e-6))); return m * vec2(cos(6.2831853 * r.y), sin(6.2831853 * r.y)); }
vec3 yuvOf(vec3 g) { float y = y601(g); return vec3(y, (g.b - y) * 0.565, (g.r - y) * 0.713); }
vec3 rgbOf(vec3 v) { float r = v.x + v.z * 1.403; float b = v.x + v.y * 1.773; return vec3(r, (v.x - 0.299 * r - 0.114 * b) / 0.587, b); }
vec3 grad4(vec3 a, vec3 b, vec3 c, vec3 d, float x) { float t = clamp(x, 0.0, 1.0) * 3.0; return t < 1.0 ? mix(a, b, t) : t < 2.0 ? mix(b, c, t - 1.0) : mix(c, d, t - 2.0); }
float bayN(vec2 f, int n) {
    ivec2 q = ivec2(floor(f));
    int v = 0;
    for (int i = 0; i < n; i++) { int x = (q.x >> i) & 1; int y = (q.y >> i) & 1; v = v * 4 + 2 * (x ^ y) + y; }
    return (float(v) + 0.5) / float(1 << (2 * n));
}

// these look the picture up, so they belong to nodes with a "picture" input
vec3 lit(vec2 q) { return toL(scene(q).rgb); }
vec3 spread(vec2 q, float size, float fall) {   // six rings, each twice as wide: stands in for a pyramid of smaller copies
    vec3 acc = vec3(0.0);
    float ws = 0.0;
    float w = 1.0;
    float rad = 0.0037 * size;
    for (int l = 0; l < 6; l++) {
        for (int k = 0; k < 7; k++) {
            float a = (float(k) + float(l) * 0.37) * 0.8975979;
            acc += lit(q + vec2(cos(a), sin(a)) * rad) * w;
            ws += w;
        }
        rad *= 2.05;
        w *= fall;
    }
    return acc / ws;
}

// ================================================================ Lens

vec3 spectral(float l) {
    return vec3(exp(-pow(abs(l - 0.82) / 0.24, 2.0)), exp(-pow(abs(l - 0.5) / 0.2, 2.0)), exp(-pow(abs(l - 0.18) / 0.24, 2.0)));
}
vec2 lensBend(vec2 q, float k1, float k2, float s) {
    float r2 = dot(q, q);
    return q * max(1.0 + k1 * r2 + k2 * r2 * r2, 0.0) * s / max(1.0 + k1 + k2, 0.05);
}

//# node camera_lens | Camera lens | Lens | touch-grass
//# about Looks through a real lens with bent lines, color edges, soft corners and darker sides.
//# use screen
//# in scene picture
//# knob k1 Bend -0.5 0.5 0.16
//# knob k2 Bend_at_the_edge -0.5 0.5 0
//# knob ca Color_edges 0 20 2.5
//# knob vig Natural_darkening 0 1 0.5
//# knob vopt Dark_corners 0 1 0.15
//# knob soft Soft_corners 0 12 1.8
//# knob fov Angle_of_view 20 140 92
vec4 camera_lens(vec3 p, float k1, float k2, float ca, float vig, float vopt, float soft, float fov) {
    vec2 q = p.xy * 2.0 / asp();
    float rn = length(q) / sqrt(1.0 + 1.0 / (asp() * asp()));
    float blur = soft * rn * rn / 1080.0;
    vec3 acc = vec3(0.0);
    vec3 wsum = vec3(0.0);
    for (int i = 0; i < 7; i++) {
        float l = (float(i) + 0.5) / 7.0;
        vec3 w = spectral(l);
        int j = (i * 3) % 7;
        float ang = float(j) * 2.39996323 + 0.4;
        vec2 off = vec2(cos(ang), sin(ang)) * sqrt((float(j) + 0.5) / 7.0) * blur;
        vec2 s = lensBend((p.xy + off) * 2.0 / asp(), k1, k2, 1.0 + ca * 0.001 * (l - 0.5) * 2.0) * asp() * 0.5;
        acc += lit(s) * w * inFrame(s * 0.999);
        wsum += w;
    }
    vec3 col = acc / wsum;
    float theta = atan(length(lensBend(q, k1, k2, 1.0)) * tan(radians(fov * 0.5)));
    float c = cos(theta);
    col *= mix(1.0, c * c * c * c, vig) * (1.0 - vopt * pow(smoothstep(0.45, 1.1, rn), 1.5));
    return opaque(toG(col));
}

float lensInv(int k, float x) {
    if (k == 0) return x;
    if (k == 1) return x * 0.5 <= 1.0 ? 2.0 * asin(x * 0.5) : -1.0;
    if (k == 2) return 2.0 * atan(x * 0.5);
    return x <= 1.0 ? asin(x) : -1.0;
}
float lensFwd(int k, float t) {
    if (k == 0) return t;
    if (k == 1) return 2.0 * sin(t * 0.5);
    if (k == 2) return 2.0 * tan(t * 0.5);
    return sin(min(t, 1.5707));
}
float lensFall(int k, float t) {
    float c = cos(t);
    if (k == 0) return t > 1e-4 ? c * sin(t) / t : 1.0;
    if (k == 1) return c;
    if (k == 2) { float h = cos(t * 0.5); return c * h * h * h * h; }
    return 1.0;
}

//# node fisheye | Fisheye lens | Lens | touch-grass
//# about Swells the middle of the picture like a very wide round lens.
//# use screen
//# in scene field.color
//# choice kind Kind Even_angles|Even_areas|Keeps_shapes|Flat_dome 1
//# knob angle Angle_of_view 60 165 130
//# knob zoom Zoom 0.4 2 1
//# knob vig Darkening 0 1 0.35
//# color rim Outside 0 0 0
vec4 fisheye(vec3 p, float kind, float angle, float zoom, float vig, vec3 rim) {
    int k = int(kind + 0.5);
    vec2 q = p.xy * 2.0 / asp() / zoom;
    float r = length(q);
    float hf = radians(angle * 0.5);
    float t = lensInv(k, r * lensFwd(k, hf));
    float ok = t < 0.0 ? 0.0 : 1.0 - smoothstep(1.47, 1.5, t);
    t = t < 0.0 ? 1.5 : min(t, 1.5);
    vec2 dir = r > 1e-6 ? q / r : vec2(0.0);
    vec2 s = dir * tan(t) / tan(hf) * asp() * 0.5;
    vec2 e = vec2(0.5 * asp(), 0.5) - abs(s);
    ok *= smoothstep(-px, px, min(e.x, e.y));
    vec3 c = toL(scene(vec3(s, 0.0)).rgb) * mix(1.0, max(lensFall(k, t), 0.0), vig);
    return opaque(mix(rim, toG(c), ok));
}

//# node streaks | Anamorphic streaks | Lens | touch-grass
//# about Bright spots throw long thin lines of light to both sides, as in wide-screen films.
//# use screen
//# in scene picture
//# knob amount Strength 0 4 1
//# knob cut Brighter_than 0 1 0.7
//# knob reach Length 0.1 2 1.2
//# knob slant Slant -90 90 0
//# color tint Color 0.45 0.7 1
vec4 streaks(vec3 p, float amount, float cut, float reach, float slant, vec3 tint) {
    vec3 c = lit(p.xy);
    float a = radians(slant);
    vec2 d = vec2(cos(a), sin(a));
    float j = ign(uvOf(p.xy) * res);
    vec3 acc = vec3(0.0);
    float ws = 0.0;
    for (int i = 0; i < 28; i++) {
        float t = (float(i) + j) / 28.0;
        float w = exp(-t * t * 4.0 * 0.55) * (0.04 + t);
        vec2 o = d * t * t * reach;
        acc += (max(lit(p.xy + o) - cut, vec3(0.0)) * inFrame(p.xy + o) + max(lit(p.xy - o) - cut, vec3(0.0)) * inFrame(p.xy - o)) * w;
        ws += 2.0 * w;
    }
    return opaque(toG(c + acc / ws * amount * 6.0 * tint * vec3(1.0, 1.0, 1.3)));
}

//# node smear | Sensor smear | Lens | touch-grass
//# about Bright lights leak into the whole column above and below them, like on old digital cameras.
//# use screen
//# in scene picture
//# knob amount Strength 0 4 1
//# knob cut Brighter_than 0 1 0.75
//# color tint Color 1 1 1
vec4 smear(vec3 p, float amount, float cut, vec3 tint) {
    vec3 c = lit(p.xy);
    vec3 acc = vec3(0.0);
    for (int i = 0; i < 40; i++) acc += max(lit(vec2(p.x, (float(i) + 0.5) / 40.0 - 0.5)) - cut, vec3(0.0));
    return opaque(toG(c + acc / 40.0 * amount * 3.0 * tint));
}

//# node halation | Red halation | Lens | touch-grass
//# about A warm red halo around strong highlights, from light bouncing back through the film.
//# use screen
//# in scene picture
//# knob amount Strength 0 4 1
//# knob cut Brighter_than 0 1 0.5
//# knob size Size 0.002 0.1 0.02
//# color tint Color 1 0.32 0.08
vec4 halation(vec3 p, float amount, float cut, float size, vec3 tint) {
    vec3 near = vec3(0.0);
    for (int i = 0; i < 28; i++) near += max(lit(p.xy + spiral(i, 28) * size) - cut, vec3(0.0));
    near /= 28.0;
    return opaque(toG(lit(p.xy) + tint * dot(near, vec3(0.6, 0.3, 0.1)) * amount));
}

float smudgeAt(vec2 uv) {
    vec2 a = vec2(asp(), 1.0);
    float f = fbm(vec3(uv * a * 2.3 + vec2(3.7, 1.3), 0.0), 4);
    float st = fbm(vec3((uv.x * a.x + uv.y * 0.35) * 9.0 + 11.0, uv.y * 1.2 + 11.0, 0.0), 4);
    float pr = length((uv - vec2(0.68, 0.62)) * a);
    float mark = (1.0 - smoothstep(0.0, 0.25, pr)) * (0.6 + 0.4 * sin(pr * 160.0));
    return clamp(smoothstep(0.45, 0.8, f) * 0.8 + smoothstep(0.55, 0.85, st) * 0.5 + mark * 0.6, 0.0, 1.0);
}
float speckAt(vec2 q) {   // out of focus dust, one speck in some cells
    vec2 g = q / 0.035;
    float s = 0.0;
    for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) {
        vec2 c = floor(g) + vec2(float(i), float(j));
        if (rnd2(c + 71.0) > 0.35) continue;
        vec2 o = c + rnd22(c + 13.0);
        s = max(s, (1.0 - smoothstep(0.5, 1.0, length(g - o) / mix(0.08, 0.35, rnd2(c + 37.0)))) * (0.5 + 0.5 * rnd2(c + 99.0)));
    }
    return s;
}

//# node dirty_lens | Dirty lens | Lens | touch-grass
//# about Fingerprints, fog and dust on the front glass that glow where light hits them.
//# use screen
//# in scene picture
//# knob grease Fingerprints 0 1 0.6
//# knob fog Fog 0 1 0
//# knob dust Dust 0 1 0.4
//# knob size Glow_size 0.2 3 1
vec4 dirty_lens(vec3 p, float grease, float fog, float dust, float size) {
    vec2 uv = uvOf(p.xy);
    vec3 c = lit(p.xy);
    vec3 near = vec3(0.0);
    for (int i = 0; i < 10; i++) near += lit(p.xy + spiral(i, 10) * 0.012 * size);
    near /= 10.0;
    vec3 psf = spread(p.xy, size, 1.0);
    float rr = length(p.xy) / (0.5 * asp());
    float fg = clamp(fog * (0.7 + 0.6 * rr * rr) * (0.7 + 0.6 * fbm(vec3(uv * vec2(asp(), 1.0) * 5.0, 0.0), 4)), 0.0, 1.0);
    float du = dust * speckAt(p.xy);
    float s = clamp(grease * smudgeAt(uv) * 0.35 + fg * 0.8 + du * 0.25, 0.0, 0.92);
    c = mix(c, mix(near, psf, 0.65), s);
    c = mix(c, near, fg * 0.5);
    c = c * (1.0 - du * 0.25) + psf * du * 0.35;
    return opaque(toG(c));
}

float dropAt(vec2 q, float amount, float speed, float flow) {   // depth of the water on the glass
    vec2 c0 = floor(q);
    float h = 0.0;
    for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) {
        vec2 c = c0 + vec2(float(i), float(j));
        float life = time * speed * 0.25 + rnd2(c + 7.0);
        float slot = mod(floor(life), 512.0);
        float age = fract(life);
        vec3 k = vec3(c, slot);
        if (rnd3(k) > amount) continue;
        float r = mix(0.12, 0.5, pow(rnd3(k + 37.0), 2.0));
        vec2 o = c + vec2(rnd3(k + 11.0), rnd3(k + 23.0));
        o.y -= flow * age * age * smoothstep(0.2, 0.5, r) * 0.6;
        float d = length(q - o) / r;
        if (d < 1.0) h += (0.12 + r * 0.5) * sqrt(1.0 - d * d) * smoothstep(0.0, 0.02, age) * (1.0 - smoothstep(0.6, 1.0, age));
    }
    return h;
}

//# node lens_rain | Rain on the lens | Lens | touch-grass
//# about Drops land on the glass, bend the picture like tiny lenses, slide and dry up.
//# use screen
//# in scene picture
//# knob amount Drops 0 1 0.45
//# knob size Size 0.4 4 1.6
//# knob refr Bending 0 8 3
//# knob speed Speed 0 4 1
//# knob flow Sliding 0 1 0.6
vec4 lens_rain(vec3 p, float amount, float size, float refr, float speed, float flow) {
    float cs = 0.035 * size;
    vec2 q = p.xy / cs;
    float e = 0.08;
    float m0 = dropAt(q, amount, speed, flow);
    float mE = dropAt(q + vec2(e, 0.0), amount, speed, flow);
    float mW = dropAt(q - vec2(e, 0.0), amount, speed, flow);
    float mN = dropAt(q + vec2(0.0, e), amount, speed, flow);
    float mS = dropAt(q - vec2(0.0, e), amount, speed, flow);
    float m = (m0 * 2.0 + mE + mW + mS + mN) / 6.0;
    vec2 slope = clamp(vec2(mE - mW, mN - mS) / (2.0 * e), -3.0, 3.0);
    vec2 s = p.xy - slope * 0.0045 * refr * size;
    float cov = smoothstep(0.02, 0.15, m);
    vec3 near = vec3(0.0);
    for (int i = 0; i < 12; i++) near += lit(s + spiral(i, 12) * 0.008);
    near /= 12.0;
    vec3 c = mix(lit(s), near, cov * smoothstep(0.1, 0.6, m) * 0.7);
    return opaque(toG(mix(c, near, cov * 0.1)));
}

//# node star_filter | Star filter | Lens | ggsculpt
//# about Draws thin rays out of everything that is very bright.
//# use screen
//# in scene picture
//# knob points Rays 2 8 6 1
//# knob angle Angle 0 180 15
//# knob len Length 0.02 0.8 0.25
//# knob amount Strength 0 4 1
//# knob cut Brighter_than 0 1 0.7
vec4 star_filter(vec3 p, float points, float angle, float len, float amount, float cut) {
    int n = int(points + 0.5);
    float j = ign(uvOf(p.xy) * res);
    vec3 s = vec3(0.0);
    for (int k = 0; k < n; k++) {
        float a = radians(angle) + float(k) * 6.2831853 / float(n);
        vec2 d = vec2(cos(a), sin(a));
        for (int i = 0; i < 18; i++) {
            float t = (float(i) + j) / 18.0;
            vec2 q = p.xy + d * t * len;
            if (inFrame(q) < 0.5) break;
            vec3 c = lit(q);
            s += c * smoothstep(cut, cut + 0.3, y709(c)) * exp(-t * 4.5);
        }
    }
    return opaque(toG(lit(p.xy) + s * amount * 0.16 * 40.0 / 18.0));
}

//# node graduated | Graduated filter | Lens | ggsculpt
//# about Darkens one side of the picture softly, like tinted glass held in front of the lens.
//# use screen
//# in scene field.color
//# knob stops Darkness 0 6 1.5
//# knob angle Angle -180 180 0
//# knob soft Softness 0.01 1 0.25
//# knob place Position -0.6 0.6 0
//# color tint Glass_color 1 1 1
vec4 graduated(vec3 p, float stops, float angle, float soft, float place, vec3 tint) {
    float a = radians(angle);
    float z = dot(vec2(p.x / asp(), p.y), vec2(sin(a), cos(a))) - place;
    vec3 c = toL(scene(p).rgb);
    c *= mix(vec3(1.0), exp2(-stops) * tint, smoothstep(-soft, soft, z));
    return opaque(toG(c));
}

//# node diffusion | Diffusion filter | Lens | ggsculpt
//# about Softens the light into a gentle mist with a warm edge while the detail stays.
//# use screen
//# in scene picture
//# knob mist Mist 0 1 0.35
//# knob warm Warm_halo 0 2 0.4
//# knob size Size 0.2 3 1
//# color tint Halo_color 1 0.28 0.07
vec4 diffusion(vec3 p, float mist, float warm, float size, vec3 tint) {
    vec3 c = lit(p.xy);
    vec3 b = spread(p.xy, size, 0.81);
    return opaque(toG(mix(c, b, mist * 0.6) + b * tint * warm * 0.35));
}

//# node sweet_spot | Sweet spot lens | Lens | touch-grass
//# about Sharp in the middle and more and more blurred toward the edges.
//# use screen
//# in scene picture
//# knob sweet Sharp_area 0 0.8 0.3
//# knob blur Blur 0 60 16
//# knob x Middle_x -0.9 0.9 0
//# knob y Middle_y -0.5 0.5 0
vec4 sweet_spot(vec3 p, float sweet, float blur, float x, float y) {
    float r = length(p.xy - vec2(x, y)) * 2.0;
    float e = blur * pow(smoothstep(sweet, sweet + 0.9, r), 1.5) / 1080.0;
    vec3 acc = vec3(0.0);
    for (int i = 0; i < 40; i++) acc += lit(p.xy + spiral(i, 40) * e);
    return opaque(toG(acc / 40.0));
}

//# node gravity | Black hole | Lens | globular
//# about A black disk that bends the picture around itself and wears a glowing ring.
//# use screen
//# in scene field.color
//# knob x Middle_x -0.9 0.9 0
//# knob y Middle_y -0.5 0.5 0
//# knob size Size 0.01 0.4 0.1
//# knob pull Bending 0 4 1.3
//# knob glow Ring 0 3 0.85
//# color tint Ring_color 1 0.62 0.28
vec4 gravity(vec3 p, float x, float y, float size, float pull, float glow, vec3 tint) {
    vec2 q = p.xy - vec2(x, y);
    float cd = max(length(q), 1e-4);
    float bend = min(size * size * pull / cd, size * 2.5);
    vec3 c = scene(vec3(p.xy - q / cd * bend, 0.0)).rgb;
    float core = 1.0 - smoothstep(size - 1.5 * px, size + 1.5 * px, cd);
    float ring = exp(-pow(abs(cd - size * 1.1) / (0.002 + size * 0.05), 2.0));
    return opaque(mix(c, vec3(0.0), core) + tint * ring * glow * (1.0 - core));
}

// ================================================================ Depth

float cocOf(float d, float k, float focus, float most) { return clamp(k * (1.0 / max(d, 0.01) - 1.0 / focus), -most, most); }
float lensK(float mm, float fstop) { return mm * mm * 0.000001 / fstop / 0.036 * asp() * 0.5; }

//# node focus_blur | Depth of field | Depth | touch-grass
//# about Keeps one distance sharp and blurs what is nearer or farther, like a real lens.
//# use screen
//# in scene picture
//# knob focus Sharp_at_(meters) 0.2 100 5
//# knob mm Lens_(millimeters) 14 300 85
//# knob fstop Aperture 1 22 1.8
//# knob most Most_blur 2 64 24
//# knob squeeze Oval_spots 1 2 1
//# knob swirl Swirl 0 1 0
vec4 focus_blur(vec3 p, float focus, float mm, float fstop, float most, float squeeze, float swirl) {
    float R = most / 1080.0;
    float k = lensK(mm, fstop);
    float a0 = cocOf(distAt(p.xy), k, focus, R);
    vec3 sharp = lit(p.xy);
    float rn = clamp(length(p.xy) / (0.5 * length(vec2(asp(), 1.0))), 0.0, 1.0);
    vec2 rd = length(p.xy) > 1e-5 ? normalize(p.xy) : vec2(1.0, 0.0);
    float sw = swirl * rn * 0.8;
    float m0 = max(abs(a0) / px, 1.0);
    float wc = 1.0 / (m0 * m0);
    vec3 acc = sharp * wc;
    float wsum = wc;
    float asum = abs(a0) / px * wc;
    for (int i = 0; i < 48; i++) {
        vec2 o = spiral(i, 48) * R;
        float r = length(o);
        o -= rd * dot(o, rd) * sw;
        o.x /= squeeze;
        float sa = cocOf(distAt(p.xy + o), k, focus, R);
        float coc = abs(sa);
        if (sa < a0) coc = min(coc, abs(a0));
        float m = max(coc / px, 1.0);
        float w = clamp((coc - r) / px + 1.0, 0.0, 1.0) / (m * m);
        acc += lit(p.xy + o) * w;
        wsum += w;
        asum += coc / px * w;
    }
    float t = smoothstep(0.6, 1.8, max(abs(a0) / px, asum / wsum));
    return opaque(toG(mix(sharp, acc / wsum, t)));
}

//# node focus_check | Focus check | Depth | touch-grass
//# about Paints what is too near, too far and sharp in different colors.
//# use screen
//# in scene field.color
//# knob focus Sharp_at_(meters) 0.2 100 5
//# knob mm Lens_(millimeters) 14 300 85
//# knob fstop Aperture 1 22 1.8
//# color front Too_near 1 0.45 0.1
//# color back Too_far 0.15 0.4 1
//# color good Sharp 0.2 0.9 0.3
vec4 focus_check(vec3 p, float focus, float mm, float fstop, vec3 front, vec3 back, vec3 good) {
    float c = cocOf(distAt(p.xy), lensK(mm, fstop), focus, 24.0 / 1080.0) * 1080.0;
    float g = y709(scene(p).rgb) * 0.35;
    vec3 tint = c > 0.0 ? front : back;
    vec3 col = mix(vec3(g), tint * (0.25 + 0.75 * clamp(abs(c) / 8.0, 0.0, 1.0)), smoothstep(0.3, 1.0, abs(c)));
    if (abs(c) < 0.5) col = mix(col, good, 0.35);
    return opaque(col);
}

//# node quick_focus | Quick focus blur | Depth | cooking-hanma
//# about A light blur for everything away from one distance, cheaper than the real lens.
//# use screen
//# in scene picture
//# knob focus Sharp_at_(meters) 0.1 100 5
//# knob amount Strength 0 4 1
//# knob size Blur_size 1 40 9
vec4 quick_focus(vec3 p, float focus, float amount, float size) {
    float z = distAt(p.xy);
    float coc = clamp(abs(z - focus) / max(z, 0.05) * amount, 0.0, 1.0);
    vec3 acc = lit(p.xy);
    if (coc <= 0.02) return opaque(toG(acc));
    float wsum = 1.0;
    for (int i = 0; i < 16; i++) {
        vec2 q = p.xy + spiral(i, 16) * coc * size / 1080.0;
        float sz = distAt(q);
        float w = sz < z ? clamp(abs(sz - focus) / max(sz, 0.05) * amount, 0.0, 1.0) : 1.0;
        acc += lit(q) * w;
        wsum += w;
    }
    return opaque(toG(acc / wsum));
}

//# node depth_view | Depth view | Depth | murk
//# about Shows how far away things are, near in one color and far in another.
//# use screen
//# in scene field.color
//# knob far Far_(meters) 5 1000 140
//# knob blend Picture_mixed_in 0 1 0
//# color a Near 1 1 1
//# color b Far 0 0 0
vec4 depth_view(vec3 p, float far, float blend, vec3 a, vec3 b) {
    float k = clamp(log2(1.0 + max(distAt(p.xy), 0.0)) / log2(1.0 + far), 0.0, 1.0);
    return opaque(mix(mix(a, b, k), scene(p).rgb, blend));
}

//# node hollow_shade | Contact shadows | Depth | breakit
//# about Darkens corners and places where things meet, worked out from the depth.
//# use screen
//# in scene field.color
//# knob amount Strength 0 3 1.35
//# knob reach Reach_(meters) 0.02 3 0.55
//# knob bias Ignore_shallow 0 0.5 0.08
//# color tint Shadow_color 0 0 0
vec4 hollow_shade(vec3 p, float amount, float reach, float bias, vec3 tint) {
    vec3 col = scene(p).rgb;
    float zl = distAt(p.xy);
    if (zl > 2000.0 || zl <= 0.0) return opaque(col);
    vec3 o = posAt(p.xy);
    vec3 r1 = posAt(p.xy + vec2(px, 0.0)) - o;
    vec3 l1 = o - posAt(p.xy - vec2(px, 0.0));
    vec3 u1 = posAt(p.xy + vec2(0.0, px)) - o;
    vec3 d1 = o - posAt(p.xy - vec2(0.0, px));
    vec3 dx = dot(r1, r1) < dot(l1, l1) ? r1 : l1;
    vec3 dy = dot(u1, u1) < dot(d1, d1) ? u1 : d1;
    vec3 N = cross(dy, dx);
    N /= max(length(N), 1e-12);
    if (dot(N, camPos - o) < 0.0) N = -N;
    float R = min(reach, 0.12 + zl * 0.10);
    float rad = min(R / (zl * 1.2), 0.12);
    if (rad < 2.0 * px) return opaque(col);
    float j = ign(uvOf(p.xy) * res);
    float j2 = fract(j * 7.13 + 0.37);
    float occ = 0.0;
    for (int i = 0; i < 4; i++) {
        float a = (float(i) + j) * 1.5707963;
        vec2 dv = vec2(cos(a), sin(a)) * rad;
        float h = bias;
        for (int k = 0; k < 5; k++) {
            float t = (float(k) + 0.25 + j2 * 0.75) / 5.0;
            t *= t;
            vec3 q = posAt(p.xy + dv * t) - o;
            float l = length(q);
            float s = dot(q, N) / max(l, 1e-5);
            h = max(h, mix(bias, s, min(1.0, clamp(1.0 - l / R, 0.0, 1.0) * 1.6)));
        }
        occ += h - bias;
    }
    return opaque(mix(tint, col, clamp(1.0 - occ / 4.0 * amount, 0.0, 1.0)));
}

//# node crevices | Dark crevices | Depth | twilight
//# about Quick soft shading behind and between things that stand in front of each other.
//# use screen
//# in scene field.color
//# knob amount Strength 0 1 0.7
//# knob size Size 0.2 5 1
vec4 crevices(vec3 p, float amount, float size) {
    vec3 col = scene(p).rgb;
    float z = distAt(p.xy);
    if (z > 4000.0) return opaque(col);
    float rad = clamp(10.0 / max(z, 0.01), 1.0, 7.0) / 270.0 * size;
    float j = ign(uvOf(p.xy) * res);
    float occ = 0.0;
    for (int i = 0; i < 8; i++) {
        float a = float(i) * 0.785 + j * 0.8;
        float dz = z - distAt(p.xy + vec2(cos(a), sin(a)) * rad * (0.6 + float(i & 1)));
        occ += clamp(dz / (z * 0.03 + 0.04), 0.0, 1.0) * (1.0 - clamp((dz - z * 0.12) / (z * 0.1 + 0.1), 0.0, 1.0));
    }
    return opaque(col * (1.0 - amount * occ / 8.0 * 0.85));
}

// ================================================================ Edges

float nearness(vec2 q) { return 1.0 / max(distAt(q), 0.05); }

//# node depth_ink | Ink from depth | Edges | claudette
//# about Draws ink only where one thing stands in front of another, never on flat floors.
//# use screen
//# in scene field.color
//# knob amount Strength 0 1 0.55
//# knob width Width 0.5 6 1
//# knob low Starts_at 0.01 0.5 0.12
//# knob high Full_at 0.05 1 0.35
//# knob far Gone_at_(meters) 5 3000 2000
//# color ink Ink 0 0 0
vec4 depth_ink(vec3 p, float amount, float width, float low, float high, float far, vec3 ink) {
    float e1 = width * px;
    float w = nearness(p.xy);
    float wl = nearness(p.xy - vec2(e1, 0.0));
    float wr = nearness(p.xy + vec2(e1, 0.0));
    float wu = nearness(p.xy + vec2(0.0, e1));
    float wd = nearness(p.xy - vec2(0.0, e1));
    float e = (max(0.0, 2.0 * w - wl - wr) + max(0.0, 2.0 * w - wu - wd)) / w;
    float edge = smoothstep(low, max(high, low + 0.01), e) * (1.0 - smoothstep(far * 0.15, far, 1.0 / w));
    return opaque(mix(scene(p).rgb, ink, edge * amount));
}

//# node contours | Outlines and creases | Edges | duel
//# about Lines around shapes and along the folds where two faces meet.
//# use screen
//# in scene field.color
//# knob amount Strength 0 1 1
//# knob width Width 0.5 6 1.5
//# knob sens Sensitivity 0 1 0.5
//# knob crease Creases 0 1 1
//# knob far Gone_at_(meters) 5 3000 500
//# color ink Ink 0 0 0
vec4 contours(vec3 p, float amount, float width, float sens, float crease, float far, vec3 ink) {
    float e = width * px;
    float zc = max(distAt(p.xy), 0.01);
    float zl = max(distAt(p.xy - vec2(e, 0.0)), 0.01);
    float zr = max(distAt(p.xy + vec2(e, 0.0)), 0.01);
    float zd = max(distAt(p.xy - vec2(0.0, e)), 0.01);
    float zu = max(distAt(p.xy + vec2(0.0, e)), 0.01);
    float sil = max(max(zl, zr), max(zd, zu)) - zc;
    float eSil = smoothstep(1.0, 1.5, sil / (zc * mix(0.6, 0.03, sens)));
    float ic = 1.0 / zc;
    float kink = (abs(1.0 / zl + 1.0 / zr - 2.0 * ic) + abs(1.0 / zd + 1.0 / zu - 2.0 * ic)) / ic;
    float eCr = smoothstep(1.0, 1.6, kink / (mix(0.006, 0.0002, sens) * width)) * crease;
    float fade = 1.0 - smoothstep(far * 0.6, far, zc);
    return opaque(mix(scene(p).rgb, ink, max(eSil, eCr) * fade * amount));
}

float lumRoot(vec2 q) { return sqrt(max(y709(scene(q).rgb), 0.0)); }

//# node smooth_edges | Edge smoothing | Edges | touch-grass
//# about Finds jagged edges and walks along them to smooth the steps.
//# use screen
//# in scene picture
//# knob least Least_contrast 0.01 0.3 0.0312
//# knob rel Contrast_share 0.03 0.4 0.125
//# knob fine Fine_detail 0 1 0.75
vec4 smooth_edges(vec3 p, float least, float rel, float fine) {
    vec2 q = p.xy;
    vec3 cM = scene(q).rgb;
    float lM = lumRoot(q);
    float lN = lumRoot(q + vec2(0.0, -px));
    float lS = lumRoot(q + vec2(0.0, px));
    float lE = lumRoot(q + vec2(px, 0.0));
    float lW = lumRoot(q + vec2(-px, 0.0));
    float mx = max(lM, max(max(lN, lS), max(lE, lW)));
    float mn = min(lM, min(min(lN, lS), min(lE, lW)));
    float range = mx - mn;
    if (range < max(least, mx * rel)) return opaque(cM);
    float lNW = lumRoot(q + vec2(-px, -px));
    float lNE = lumRoot(q + vec2(px, -px));
    float lSW = lumRoot(q + vec2(-px, px));
    float lSE = lumRoot(q + vec2(px, px));
    float avg = (2.0 * (lN + lS + lE + lW) + lNW + lNE + lSW + lSE) / 12.0;
    float sub = smoothstep(0.0, 1.0, clamp(abs(avg - lM) / range, 0.0, 1.0));
    sub = sub * sub * fine;
    float eH = abs(lNW + lNE - 2.0 * lN) + 2.0 * abs(lW + lE - 2.0 * lM) + abs(lSW + lSE - 2.0 * lS);
    float eV = abs(lNW + lSW - 2.0 * lW) + 2.0 * abs(lN + lS - 2.0 * lM) + abs(lNE + lSE - 2.0 * lE);
    bool horz = eH >= eV;
    float l1 = horz ? lN : lW;
    float l2 = horz ? lS : lE;
    float g1 = abs(l1 - lM);
    float g2 = abs(l2 - lM);
    float stp = px;
    float lEdge = 0.5 * (l2 + lM);
    float grd = g2;
    if (g1 >= g2) { stp = -px; lEdge = 0.5 * (l1 + lM); grd = g1; }
    vec2 qe = q + (horz ? vec2(0.0, stp * 0.5) : vec2(stp * 0.5, 0.0));
    vec2 dir = horz ? vec2(px, 0.0) : vec2(0.0, px);
    float thr = grd * 0.25;
    vec2 p1 = qe - dir;
    vec2 p2 = qe + dir;
    float e1 = lumRoot(p1) - lEdge;
    float e2 = lumRoot(p2) - lEdge;
    bool d1 = abs(e1) >= thr;
    bool d2 = abs(e2) >= thr;
    for (int i = 1; i < 10; i++) {
        if (d1 && d2) break;
        float s = i < 4 ? 1.0 : i == 4 ? 1.5 : i < 8 ? 2.0 : i == 8 ? 4.0 : 8.0;
        if (!d1) { p1 -= dir * s; e1 = lumRoot(p1) - lEdge; d1 = abs(e1) >= thr; }
        if (!d2) { p2 += dir * s; e2 = lumRoot(p2) - lEdge; d2 = abs(e2) >= thr; }
    }
    float dist1 = horz ? q.x - p1.x : q.y - p1.y;
    float dist2 = horz ? p2.x - q.x : p2.y - q.y;
    float endE = dist1 < dist2 ? e1 : e2;
    bool good = (endE < 0.0) != (lM - lEdge < 0.0);
    float off = good ? 0.5 - min(dist1, dist2) / (dist1 + dist2) : 0.0;
    off = max(off, sub);
    return opaque(scene(q + (horz ? vec2(0.0, off * stp) : vec2(off * stp, 0.0))).rgb);
}

float lumPow(vec2 q) { return max(y709(scene(q).rgb), 0.0); }

//# node camera_sharpen | Camera sharpening | Edges | touch-grass
//# about Crisps up detail the way a camera does, with control over the bright halos.
//# use screen
//# in scene picture
//# knob amount Strength 0 3 0.5
//# knob radius Radius 0.5 4 1
//# knob core Ignore_noise 0 0.1 0.015
//# knob halo Halos 0 2 0.3
vec4 camera_sharpen(vec3 p, float amount, float radius, float core, float halo) {
    vec2 q = p.xy;
    float t = radius * px;
    float y0 = lumPow(q);
    float n = lumPow(q + vec2(0.0, t));
    float s = lumPow(q - vec2(0.0, t));
    float w = lumPow(q - vec2(t, 0.0));
    float e = lumPow(q + vec2(t, 0.0));
    float dg = lumPow(q + vec2(-t, -t)) + lumPow(q + vec2(t, -t)) + lumPow(q + vec2(-t, t)) + lumPow(q + vec2(t, t));
    float detail = y0 - (4.0 * y0 + 2.0 * (n + s + w + e) + dg) / 16.0;
    detail = sign(detail) * max(abs(detail) - core, 0.0);
    float lo = min(min(min(n, s), min(w, e)), y0);
    float hi = max(max(max(n, s), max(w, e)), y0);
    float room = (hi - lo) * halo;
    float ys = max(clamp(y0 + detail * amount * 2.0, lo - room, hi + room), 0.0);
    return opaque(y0 > 1e-4 ? scene(q).rgb * (ys / y0) : vec3(ys));
}

vec3 headroom(vec2 q) { vec3 c = lit(q); return c / (1.0 + max(c.r, max(c.g, c.b))); }

//# node gentle_sharpen | Gentle sharpening | Edges | touch-grass
//# about Sharpens soft places more than hard edges, so nothing gets a halo.
//# use screen
//# in scene picture
//# knob amount Strength 0 1 0.3
//# knob radius Radius 0.5 4 1
vec4 gentle_sharpen(vec3 p, float amount, float radius) {
    float t = radius * px;
    vec3 c = headroom(p.xy);
    vec3 n = headroom(p.xy + vec2(0.0, t));
    vec3 s = headroom(p.xy - vec2(0.0, t));
    vec3 e = headroom(p.xy + vec2(t, 0.0));
    vec3 w = headroom(p.xy - vec2(t, 0.0));
    vec3 mn = min(c, min(min(n, s), min(e, w)));
    vec3 mx = max(c, max(max(n, s), max(e, w)));
    vec3 amp = sqrt(clamp(min(mn, 1.0 - mx) / max(mx, vec3(1e-4)), 0.0, 1.0));
    vec3 k = -amp * mix(0.125, 0.2, amount) * amount;
    vec3 r = clamp((c + (n + s + e + w) * k) / (1.0 + 4.0 * k), 0.0, 0.999);
    return opaque(toG(r / max(1.0 - max(r.r, max(r.g, r.b)), 1e-4)));
}

// ================================================================ Grade

// The "Racing game" curve is the GT7 tone mapping, ported from gt7_tone_mapping.cpp, SIGGRAPH 2025 course supplemental.
// MIT License, Copyright (c) 2025 Polyphony Digital Inc.
// Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated
// documentation files (the "Software"), to deal in the Software without restriction, including without limitation
// the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and
// to permit persons to whom the Software is furnished to do so, subject to the following conditions: The above
// copyright notice and this permission notice shall be included in all copies or substantial portions of the
// Software. THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED.
float gtStep(float x, float e0, float e1) {
    float t = clamp((x - e0) / (e1 - e0), 0.0, 1.0);
    return t * t * (3.0 - 2.0 * t);
}
float gtCurve(float x) {   // peak 2.5, shoulder 0.25, gray point 0.538, straight part 0.444, toe 1.28
    if (x <= 0.0) return 0.0;
    float P = 2.5;
    float k = (0.444 - 1.0) / (0.25 - 1.0);
    if (x < 0.444 * P) {
        float wl = gtStep(x, 0.0, 0.538);
        return (1.0 - wl) * 0.538 * pow(x / 0.538, 1.28) + wl * x;
    }
    return P * 0.444 + P * k - P * k * exp(0.444 / k) * exp(-x / (k * P));
}
vec3 pqOf(vec3 v) {
    vec3 y = pow(max(v * 0.01, vec3(0.0)), vec3(0.1593017578125));
    return pow((0.8359375 + 18.8515625 * y) / (1.0 + 18.6875 * y), vec3(78.84375));
}
vec3 pqBack(vec3 n) {
    vec3 a = pow(max(n, vec3(0.0)), vec3(1.0 / 78.84375));
    return pow(max(a - 0.8359375, vec3(0.0)) / (18.8515625 - 18.6875 * a), vec3(1.0 / 0.1593017578125)) * 100.0;
}
vec3 toICtCp(vec3 c) {
    mat3 a = mat3(0.412109375, 0.166748047, 0.024169922, 0.523925781, 0.720458984, 0.075439453, 0.063964844, 0.112792969, 0.900390625);
    mat3 b = mat3(0.5, 1.613769531, 4.378173828, 0.5, -3.323486328, -4.245605469, 0.0, 1.709716797, -0.132568359);
    return b * pqOf(a * c);
}
vec3 fromICtCp(vec3 i) {
    mat3 b = mat3(1.0, 1.0, 1.0, 0.00860904, -0.00860904, 0.56003134, 0.11102963, -0.11102963, -0.32062717);
    mat3 a = mat3(3.4366067, -0.7913296, -0.0259499, -2.5064521, 1.9836005, -0.0989137, 0.0698454, -0.1922709, 1.1248636);
    return a * pqBack(b * i);
}
vec3 gtMap(vec3 c) {
    mat3 a = mat3(0.6274040, 0.0690970, 0.0163916, 0.3292820, 0.9195400, 0.0880132, 0.0433136, 0.0113612, 0.8955950);
    mat3 b = mat3(1.660491, -0.124550, -0.018151, -0.587641, 1.132900, -0.100579, -0.072850, -0.008349, 1.118730);
    vec3 rgb = a * (max(c, vec3(0.0)) * 2.5);
    vec3 ucs = toICtCp(rgb);
    vec3 sk = vec3(gtCurve(rgb.r), gtCurve(rgb.g), gtCurve(rgb.b));
    float chroma = 1.0 - gtStep(ucs.x / toICtCp(vec3(2.5)).x, 0.98, 1.16);
    vec3 scaled = fromICtCp(vec3(toICtCp(sk).x, ucs.yz * chroma));
    return clamp(b * (min(mix(sk, scaled, 0.6), vec3(2.5)) / 2.5), 0.0, 1.0);
}
vec3 acesFit(vec3 c) { return clamp((c * (2.51 * c + 0.03)) / (c * (2.43 * c + 0.59) + 0.14), 0.0, 1.0); }
vec3 acesRich(vec3 c) {
    mat3 a = mat3(0.59719, 0.07600, 0.02840, 0.35458, 0.90834, 0.13383, 0.04823, 0.01566, 0.83777);
    mat3 b = mat3(1.60475, -0.10208, -0.00327, -0.53108, 1.10813, -0.07276, -0.07367, -0.00605, 1.07602);
    vec3 v = a * c;
    return clamp(b * ((v * (v + 0.0245786) - 0.000090537) / (v * (0.983729 * v + 0.4329510) + 0.238081)), 0.0, 1.0);
}
vec3 videoKnee(vec3 c, float k) {
    vec3 e = toG(c);
    vec3 over_ = max(e - k, vec3(0.0));
    e = mix(e, k + (1.0 - k) * (1.0 - exp(-over_ / (1.0 - k))), step(vec3(k), e));
    return toL(clamp(e, 0.0, 1.0));
}

//# node tone_curve | Tone curve | Grade | touch-grass
//# about Fits bright light onto the screen without harsh white patches, with six kinds of curve.
//# use screen
//# in scene field.color
//# choice kind Curve Racing_game|Film|Video_camera|Hard_clip|Rich_film|Soft_rise 0
//# knob gain Exposure 0.1 8 1
//# knob knee Video_shoulder 0.4 0.98 0.8
//# knob desat White_highlights 0 1 0.6
vec4 tone_curve(vec3 p, float kind, float gain, float knee, float desat) {
    vec3 c = toL(scene(p).rgb) * gain;
    int m = int(kind + 0.5);
    vec3 d = m == 0 ? gtMap(c) : m == 1 ? acesFit(c) : m == 2 ? videoKnee(c, knee) : m == 3 ? clamp(c, 0.0, 1.0) : m == 4 ? acesRich(c) : 1.0 - exp(-c);
    if (m == 1 || m == 2) { float l = y709(d); d = mix(d, vec3(l), smoothstep(0.6, 1.0, l) * desat); }
    return opaque(toG(d));
}

//# node grading | Color grading | Grade | touch-grass
//# about The full set of picture controls, from warmth to shadows, middles and highlights.
//# use screen
//# in scene field.color
//# knob temp Warm_or_cool -1 1 0.15
//# knob tint Magenta_or_green -1 1 0
//# knob lift Shadows -0.2 0.2 0
//# knob gam Middles 0.5 2 1
//# knob gain Highlights 0.5 2 1
//# knob con Contrast 0.5 2 1.1
//# knob satur Saturation 0 2 1
//# knob vib Vibrance -1 1 0.25
vec4 grading(vec3 p, float temp, float tint, float lift, float gam, float gain, float con, float satur, float vib) {
    vec3 gn = vec3(1.0 + temp * 0.25, 1.0 - tint * 0.15, 1.0 - temp * 0.25);
    vec3 g = toG(clamp(clamp(toL(scene(p).rgb), 0.0, 1.0) * gn / y709(gn), 0.0, 1.0));
    g = gain * (g + lift * (1.0 - g));
    g = pow(max(g, vec3(0.0)), vec3(1.0 / gam));
    g = (g - 0.46) * con + 0.46;
    float l = y709(g);
    float sp = max(g.r, max(g.g, g.b)) - min(g.r, min(g.g, g.b));
    g = mix(vec3(l), g, satur * (1.0 + vib * (1.0 - clamp(sp * 2.0, 0.0, 1.0))));
    return opaque(g);
}

//# node split_tone | Split toning | Grade | duel
//# about Pushes one color into the shadows and another into the highlights.
//# use screen
//# in scene field.color
//# knob amount Strength 0 2 0.5
//# color lowc Shadows 0.25 0.5 0.72
//# color highc Highlights 0.75 0.55 0.3
vec4 split_tone(vec3 p, float amount, vec3 lowc, vec3 highc) {
    vec3 c = scene(p).rgb;
    float L = clamp(y709(c), 0.0, 1.0);
    c += amount * ((1.0 - L) * (1.0 - L) * (lowc - 0.5) + L * L * (highc - 0.5)) * 0.6;
    return opaque(c);
}

//# node film_response | Film response | Grade | ggsculpt
//# about Contrast that bends like film, tinted shadows and an optional black and white film with a color filter.
//# use screen
//# in scene field.color
//# knob con Contrast 0.5 3 1.3
//# knob satur Saturation 0 2 1
//# color tint Shadow_color 0.02 0.06 0.1
//# knob amount Shadow_strength 0 1 0.3
//# toggle gray Black_and_white 0
//# color filt Filter_color 0.6 0.3 0.1
vec4 film_response(vec3 p, float con, float satur, vec3 tint, float amount, float gray, vec3 filt) {
    vec3 c = toL(scene(p).rgb);
    if (gray > 0.5) c = vec3(dot(c, filt / max(filt.r + filt.g + filt.b, 0.001)));
    float s = pow(0.18 * pow(0.82 / 0.18, 1.0 / con), con);
    vec3 x = pow(max(c, vec3(1e-6)), vec3(con));
    vec3 y = x / (x + s);
    float l = max(y709(c), 1e-6);
    float lc = pow(l, con);
    y = mix(y, clamp(c / l * (lc / (lc + s)), 0.0, 1.0), 0.25);
    y = max(vec3(0.0), mix(vec3(y709(y)), y, satur));
    y = mix(y, y * (1.0 - amount) + tint * amount, 1.0 - smoothstep(0.0, 0.5, y709(y)));
    return opaque(toG(y));
}

vec3 rootLit(vec2 q) { return sqrt(lit(q)); }

//# node local_contrast | Local contrast | Grade | ggcanvas
//# about Makes shapes stand out from what is around them, or softens them when turned down.
//# use screen
//# in scene picture
//# knob amount Strength -1 2 0.6
//# knob radius Size 0.005 0.2 0.05
//# knob fine Fine_detail 0 2 0
vec4 local_contrast(vec3 p, float amount, float radius, float fine) {
    vec3 g0 = rootLit(p.xy);
    vec3 a = vec3(0.0);
    vec3 b = vec3(0.0);
    float w = 0.0;
    for (int i = 0; i < 40; i++) { vec2 q = spiral(i, 40); float k = exp(-2.0 * dot(q, q)); a += k * rootLit(p.xy + q * radius); w += k; }
    a /= w;
    w = 0.0;
    for (int i = 0; i < 12; i++) { vec2 q = spiral(i, 12); float k = exp(-2.0 * dot(q, q)); b += k * rootLit(p.xy + q * 2.0 * px); w += k; }
    b /= w;
    vec3 eye = vec3(0.3, 0.6, 0.1);
    vec3 g = g0 + amount * clamp(dot(g0 - a, eye), -0.2, 0.2) * 1.3 + clamp(fine * dot(g0 - b, eye), -0.22, 0.22);
    g = max(g, vec3(0.0));
    return opaque(toG(g * g));
}

const vec3 HOUSE[32] = vec3[32](
    vec3(236.0, 235.0, 231.0), vec3(203.0, 198.0, 193.0), vec3(178.0, 139.0, 120.0), vec3(132.0, 112.0, 102.0), vec3(105.0, 91.0, 89.0),
    vec3(79.0, 66.0, 64.0), vec3(53.0, 47.0, 46.0), vec3(114.0, 48.0, 18.0), vec3(132.0, 84.0, 37.0), vec3(167.0, 99.0, 67.0),
    vec3(220.0, 106.0, 54.0), vec3(246.0, 130.0, 191.0), vec3(215.0, 64.0, 96.0), vec3(197.0, 69.0, 43.0), vec3(176.0, 34.0, 34.0),
    vec3(141.0, 25.0, 49.0), vec3(106.0, 19.0, 37.0), vec3(62.0, 25.0, 9.0), vec3(64.0, 106.0, 59.0), vec3(118.0, 119.0, 29.0),
    vec3(147.0, 148.0, 70.0), vec3(211.0, 189.0, 70.0), vec3(153.0, 224.0, 168.0), vec3(57.0, 154.0, 77.0), vec3(32.0, 79.0, 26.0),
    vec3(15.0, 44.0, 12.0), vec3(26.0, 10.0, 1.0), vec3(20.0, 38.0, 106.0), vec3(25.0, 79.0, 128.0), vec3(32.0, 103.0, 167.0),
    vec3(73.0, 163.0, 180.0), vec3(29.0, 233.0, 222.0));

//# node palette_pull | Pull toward the house palette | Grade | multiplayer64
//# about Moves every color part of the way to the nearest of 32, so all things share one look.
//# use screen
//# in scene field.color
//# knob amount Strength 0 1 0.6
//# knob spare Spare_colors_from 0 1 0.55
vec4 palette_pull(vec3 p, float amount, float spare) {
    vec3 c = clamp(scene(p).rgb, 0.0, 1.0);
    vec3 best = c;
    float bd = 1e9;
    for (int i = 0; i < 32; i++) {
        vec3 q = HOUSE[i] / 255.0;
        vec3 d = (c - q) * vec3(0.30, 0.59, 0.11);
        float e = dot(d, d) + dot(c - q, c - q) * 0.15;
        if (e < bd) { bd = e; best = q; }
    }
    float sp = max(c.r, max(c.g, c.b)) - min(c.r, min(c.g, c.b));
    return opaque(mix(c, best, amount * (1.0 - smoothstep(spare, spare + 0.35, sp))));
}

const vec3 PASTEL[32] = vec3[32](
    vec3(47.0, 37.0, 86.0), vec3(88.0, 76.0, 132.0), vec3(130.0, 124.0, 175.0), vec3(174.0, 171.0, 211.0), vec3(206.0, 207.0, 240.0),
    vec3(255.0, 255.0, 255.0), vec3(201.0, 255.0, 191.0), vec3(120.0, 216.0, 183.0), vec3(52.0, 173.0, 161.0), vec3(37.0, 125.0, 155.0),
    vec3(37.0, 188.0, 198.0), vec3(160.0, 255.0, 240.0), vec3(132.0, 165.0, 148.0), vec3(207.0, 211.0, 175.0), vec3(255.0, 242.0, 209.0),
    vec3(255.0, 217.0, 174.0), vec3(255.0, 165.0, 130.0), vec3(255.0, 128.0, 126.0), vec3(255.0, 84.0, 112.0), vec3(152.0, 88.0, 104.0),
    vec3(183.0, 132.0, 130.0), vec3(221.0, 164.0, 159.0), vec3(224.0, 189.0, 193.0), vec3(119.0, 137.0, 239.0), vec3(94.0, 193.0, 255.0),
    vec3(186.0, 230.0, 255.0), vec3(226.0, 211.0, 255.0), vec3(190.0, 155.0, 255.0), vec3(153.0, 104.0, 226.0), vec3(255.0, 155.0, 182.0),
    vec3(255.0, 204.0, 220.0), vec3(255.0, 234.0, 246.0));
vec3 oklab(vec3 g) {
    vec3 c = mix(g / 12.92, pow((g + 0.055) / 1.055, vec3(2.4)), step(vec3(0.04045), g));
    vec3 m = vec3(0.4122214708 * c.r + 0.5363325363 * c.g + 0.0514459929 * c.b, 0.2119034982 * c.r + 0.6806995451 * c.g + 0.1073969566 * c.b, 0.0883024619 * c.r + 0.2817188376 * c.g + 0.6299787005 * c.b);
    m = pow(max(m, vec3(0.0)), vec3(1.0 / 3.0));
    return vec3(0.2104542553 * m.x + 0.7936177850 * m.y - 0.0040720468 * m.z, 1.9779984951 * m.x - 2.4285922050 * m.y + 0.4505937099 * m.z, 0.0259040371 * m.x + 0.7827717662 * m.y - 0.8086757660 * m.z);
}

//# node pastel_eye | Pastel palette matched by eye | Grade | realn
//# about Snaps to 32 pastel colors by how alike they look, so greens stay green in the dark.
//# use screen
//# in scene field.color
//# knob hue Hue_counts 0.5 6 2
//# knob mixer Dither 0 0.2 0
//# knob size Pixel_size 1 8 1 1
vec4 pastel_eye(vec3 p, float hue, float mixer, float size) {
    float lines = res.y / size;
    vec2 c = cellOf(p.xy, lines);
    vec3 L = oklab(clamp(scene(vec3(cellPos(c, lines), 0.0)).rgb + (bayN(c, 2) - 0.5) * mixer, 0.0, 1.0));
    float bd = 1e9;
    vec3 best = PASTEL[0];
    for (int i = 0; i < 32; i++) {
        vec3 d = L - oklab(PASTEL[i] / 255.0);
        float e = d.x * d.x + hue * (d.y * d.y + d.z * d.z);
        if (e < bd) { bd = e; best = PASTEL[i]; }
    }
    return opaque(best / 255.0);
}

const vec3 INKS[39] = vec3[39](
    vec3(166.0, 136.0, 74.0), vec3(144.0, 108.0, 48.0), vec3(130.0, 83.0, 55.0), vec3(131.0, 71.0, 61.0), vec3(102.0, 53.0, 46.0),
    vec3(86.0, 41.0, 35.0), vec3(97.0, 38.0, 56.0), vec3(70.0, 51.0, 44.0), vec3(50.0, 50.0, 48.0), vec3(62.0, 64.0, 85.0),
    vec3(56.0, 45.0, 53.0), vec3(50.0, 59.0, 66.0), vec3(31.0, 45.0, 54.0), vec3(20.0, 31.0, 37.0), vec3(11.0, 16.0, 22.0),
    vec3(36.0, 82.0, 115.0), vec3(78.0, 116.0, 153.0), vec3(94.0, 126.0, 139.0), vec3(121.0, 138.0, 146.0), vec3(135.0, 158.0, 163.0),
    vec3(227.0, 221.0, 209.0), vec3(189.0, 187.0, 174.0), vec3(175.0, 158.0, 148.0), vec3(144.0, 124.0, 117.0), vec3(162.0, 159.0, 126.0),
    vec3(150.0, 147.0, 114.0), vec3(120.0, 115.0, 93.0), vec3(105.0, 99.0, 83.0), vec3(79.0, 73.0, 59.0), vec3(33.0, 37.0, 40.0),
    vec3(89.0, 92.0, 85.0), vec3(75.0, 78.0, 79.0), vec3(87.0, 86.0, 42.0), vec3(103.0, 95.0, 48.0), vec3(114.0, 114.0, 52.0),
    vec3(115.0, 128.0, 75.0), vec3(95.0, 123.0, 83.0), vec3(59.0, 109.0, 98.0), vec3(50.0, 83.0, 74.0));

//# node two_inks | Printed in two nearest inks | Grade | carland
//# about Every pixel becomes one of the two closest of 39 dusty inks, woven together in a fixed pattern.
//# use screen
//# in scene field.color
//# knob amount Strength 0 1 1
//# knob size Pixel_size 1 8 1 1
vec4 two_inks(vec3 p, float amount, float size) {
    float lines = res.y / size;
    vec2 c = cellOf(p.xy, lines);
    vec3 col = clamp(scene(vec3(cellPos(c, lines), 0.0)).rgb, 0.0, 1.0);
    float bd = 1e9;
    float bd2 = 1e9;
    vec3 c1 = col;
    vec3 c2 = col;
    for (int i = 0; i < 39; i++) {
        vec3 q = INKS[i] / 255.0;
        vec3 e = (col - q) * vec3(0.30, 0.59, 0.11) * 3.0;
        vec3 e2 = col - q;
        float d = dot(e, e) + dot(e2, e2) * 0.35;
        if (d < bd) { bd2 = bd; c2 = c1; bd = d; c1 = q; }
        else if (d < bd2) { bd2 = d; c2 = q; }
    }
    float t = sqrt(bd) / (sqrt(bd) + sqrt(bd2) + 1e-5);
    return opaque(mix(col, t > bayN(c, 2) ? c2 : c1, amount));
}

//# node gradient_map | Gradient map | Grade | murk
//# about Recolors the picture by brightness through four colors of your choice, in steps if you like.
//# use screen
//# in scene field.color
//# color a Darkest 0.02 0.03 0.08
//# color b Dark 0.1 0.22 0.45
//# color c Bright 0.45 0.7 0.9
//# color d Brightest 0.95 0.98 1
//# knob levels Steps_(1_is_smooth) 1 16 1 1
//# knob con Contrast 0.3 3 1
//# knob amount Strength 0 1 1
vec4 gradient_map(vec3 p, vec3 a, vec3 b, vec3 c, vec3 d, float levels, float con, float amount) {
    vec3 col = scene(p).rgb;
    float l = clamp((dot(col, vec3(0.3, 0.59, 0.11)) - 0.5) * con + 0.5, 0.0, 1.0);
    if (levels > 1.5) { float n = floor(levels + 0.5) - 1.0; l = min(floor(l * n + bayN(uvOf(p.xy) * res, 2)), n) / n; }
    return opaque(mix(col, grad4(a, b, c, d, l), amount));
}

float hash12(vec2 v) { vec3 q = fract(vec3(v.x, v.y, v.x) * 0.1031); q += dot(q, q.yzx + 33.33); return fract((q.x + q.y) * q.z); }
float ditherT(vec2 v, int kind) {
    if (kind == 1) return bayN(v, 2);
    if (kind == 2) return bayN(v, 1);
    if (kind == 3) { vec2 q = vec2(v.x + v.y, v.y - v.x) * 0.7071 * 0.7853975; return 0.5 + 0.249 * (cos(q.x) + cos(q.y)); }
    if (kind == 4) return fract(v.y / 4.0) * 0.9375 + 0.03125;
    if (kind == 5) return fract((v.x + v.y) / 6.0) * 0.9 + 0.05;
    if (kind == 6) return min(abs(fract((v.x + v.y) / 8.0) - 0.5), abs(fract((v.x - v.y) / 8.0) - 0.5)) * 1.998;
    if (kind == 7) return ign(v);
    if (kind == 8) return fract(dot(v, vec2(0.7548776662, 0.5698402910)) + 0.5);
    if (kind == 9) return hash12(v);
    if (kind == 10) return hash12(v + mod(floor(time * 30.0), 600.0) * vec2(37.1, 17.3));
    return bayN(v, 3);
}

//# node dither_steps | Dither workshop | Grade | duel
//# about Reduces the picture to a few steps through any of eleven dot patterns, at any size.
//# use screen
//# in scene field.color
//# choice kind Pattern Fine_grid|Medium_grid|Coarse_grid|Round_dots|Rows|Slanted_rows|Woven|Smooth_noise|Even_noise|Noise|Moving_noise 0
//# knob steps Steps 1 16 3 1
//# knob amount Dither 0 1 1
//# knob size Dot_size 1 16 2 1
//# toggle keep Keep_the_hue 0
vec4 dither_steps(vec3 p, float kind, float steps, float amount, float size, float keep) {
    float lines = res.y / size;
    vec2 cl = cellOf(p.xy, lines);
    vec3 c = clamp(scene(vec3(cellPos(cl, lines), 0.0)).rgb, 0.0, 1.0);
    float d = (ditherT(cl, int(kind + 0.5)) - 0.5) * amount;
    if (keep > 0.5) {
        float l = max(y709(c), 1e-4);
        return opaque(c * (clamp(floor(l * steps + 0.5 + d) / steps, 0.0, 1.0) / l));
    }
    return opaque(floor(c * steps + 0.5 + d) / steps);
}

//# node paper_print | Printed on paper | Grade | timmy
//# about Lets the grain and fibers of paper show through the colors.
//# use screen
//# in scene field.color
//# knob amount Strength 0 3 1
//# knob size Size 0.5 6 2
//# knob flecks Bare_flecks 0 1 0.1
vec4 paper_print(vec3 p, float amount, float size, float flecks) {
    vec2 u = uvOf(p.xy) * res / size;
    vec3 c = clamp(scene(p).rgb, 0.0, 1.0);
    float n = vnoise(vec3(u * 0.012, 1.0)) * 0.6 + vnoise(vec3(u * 0.05, 2.0)) * 0.4;
    float k = (0.90 + 0.13 * n) * (0.965 + 0.05 * vnoise(vec3(u * vec2(0.9, 0.35), 3.0)));
    c *= mix(1.0, k, amount);
    c += (1.0 - c) * flecks * step(0.90, vnoise(vec3(u * 0.8, 4.0))) * vnoise(vec3(u * 0.1, 5.0));
    return opaque(c);
}

//# node misprint | Misprinted colors | Grade | timmy
//# about The red and blue plates sit a little beside the green one, on yellowed stock.
//# use screen
//# in scene field.color
//# knob shift Shift 0 10 1.5
//# knob angle Angle -180 180 34
//# knob rough Uneven_ink 0 4 1
//# color stock Paper 1 0.965 0.87
//# color base Faded_black 0.03 0.022 0.026
vec4 misprint(vec3 p, float shift, float angle, float rough, vec3 stock, vec3 base) {
    float a = radians(angle);
    vec3 e = vec3(cos(a), -sin(a), 0.0) * shift * px;
    vec3 c = vec3(scene(p - e).r, scene(p).g, scene(p + e * 0.6).b);
    c = clamp(c, 0.0, 1.0) * stock + base;
    c *= 1.0 + (0.08 * vnoise(vec3(uvOf(p.xy) * res * vec2(0.7, 0.5), 1.0)) - 0.06) * rough;
    return opaque(c);
}

//# node round_sight | Round thermal sight | Grade | murk
//# about A round heat scope in the middle of the picture, with three kinds of color.
//# use screen
//# in scene picture
//# choice kind Colors Embers|White_is_hot|Black_is_hot 0
//# knob size Size 0.05 0.5 0.36
//# knob x Middle_x -0.9 0.9 0
//# knob y Middle_y -0.5 0.5 0
//# knob snow Snow 0 1 0.05
//# knob dim Darker_outside 0 1 0.55
vec4 round_sight(vec3 p, float kind, float size, float x, float y, float snow, float dim) {
    vec3 c = scene(p.xy).rgb;
    vec2 d = p.xy - vec2(x, y);
    float r = length(d);
    float e = 1.0 / 360.0;
    vec2 f = uvOf(p.xy) * res;
    float fr = time * 60.0;
    if (r < size) {
        vec3 b = vec3(0.0);
        for (int i = 0; i < 12; i++) b += scene(p.xy + spiral(i, 12) * 0.008).rgb;
        float t = luma(b / 12.0 * 0.6 + c * 0.4);
        t += (hs(f, fr) - 0.5) * (0.055 + 0.5 * snow) + (hs(vec2(1.0, f.y), fr + 31.0) - 0.5) * 0.018;
        t *= 1.0 - 0.10 * mod(floor(f.y), 2.0);
        if (kind > 1.5) c = vec3(0.95, 0.98, 0.95) * clamp(0.92 - t * 0.95, 0.0, 1.0);
        else if (kind > 0.5) c = vec3(0.93, 1.0, 0.95) * clamp(t * 1.05 - 0.02, 0.0, 1.0);
        else {
            t = clamp(t, 0.0, 1.0);
            vec3 k1 = vec3(0.155, 0.055, 0.130);
            vec3 k2 = vec3(0.62, 0.17, 0.07);
            vec3 k3 = vec3(0.98, 0.60, 0.13);
            c = t < 0.22 ? mix(vec3(0.020, 0.014, 0.030), k1, t / 0.22) : t < 0.50 ? mix(k1, k2, (t - 0.22) / 0.28) : t < 0.78 ? mix(k2, k3, (t - 0.50) / 0.28) : mix(k3, vec3(1.0, 0.97, 0.84), (t - 0.78) / 0.22);
        }
        c *= 1.0 - 0.85 * smoothstep(size * 0.80, size, r);
    } else if (r < size + 4.0 * e) {
        c = vec3(0.035) + 0.11 * (0.5 + 0.5 * dot(d / r, vec2(-0.6, 0.8))) * (1.0 - smoothstep(size + e, size + 4.0 * e, r));
    } else c *= mix(1.0 - dim, 1.0, smoothstep(size + 4.0 * e, size + 16.0 * e, r));
    return opaque(c);
}

// ================================================================ Blur and glow

//# node scattered_bloom | Scattered bloom | Blur and glow | touch-grass
//# about All light spreads a little and bright light visibly, without a hard limit.
//# use screen
//# in scene picture
//# knob amount Strength 0 0.6 0.12
//# knob size Size 0.2 3 1
//# knob boost Highlights_count_more 0 8 2
vec4 scattered_bloom(vec3 p, float amount, float size, float boost) {
    vec3 c = lit(p.xy);
    vec3 b = spread(p.xy, size, 1.0);
    return opaque(toG(mix(c, b, amount) + b * b * boost * amount));
}

//# node spiral_bloom | Wide soft bloom | Blur and glow | cooking-hanma
//# about A small and a large glow around everything brighter than a limit.
//# use screen
//# in scene picture
//# knob amount Strength 0 6 1.5
//# knob cut Brighter_than 0 1 0.6
//# knob small Small_glow 0.002 0.08 0.018
//# knob large Large_glow 0.01 0.4 0.07
//# color tint Color 1 1 1
vec4 spiral_bloom(vec3 p, float amount, float cut, float small, float large, vec3 tint) {
    vec3 bl = vec3(0.0);
    for (int g = 0; g < 2; g++) {
        float R = g == 0 ? small : large;
        vec3 acc = vec3(0.0);
        for (int i = 0; i < 20; i++) {
            float a = float(i) * 2.39996 + float(g) * 1.3;
            float rr = sqrt((float(i) + 0.5) / 20.0);
            acc += max(lit(p.xy + vec2(cos(a), sin(a)) * rr * R) - cut, vec3(0.0)) * (1.0 - rr * 0.6);
        }
        bl += acc / 20.0 * (g == 0 ? 1.0 : 0.8);
    }
    return opaque(toG(lit(p.xy) + bl * amount * tint));
}

//# node core_glow | Glow with a tight core | Blur and glow | skiibal
//# about A strong glow close to the light with a faint wide one around it.
//# use screen
//# in scene picture
//# knob amount Strength 0 6 1.5
//# knob cut Brighter_than 0 1 0.5
//# knob size Size 0.005 0.2 0.05
//# knob wide Wide_part 0 1 0.22
//# color tint Color 1 1 1
vec4 core_glow(vec3 p, float amount, float cut, float size, float wide, vec3 tint) {
    vec3 acc = vec3(0.0);
    float w = 0.0;
    for (int i = 0; i < 40; i++) {
        vec2 q = spiral(i, 40);
        float d2 = dot(q, q) * 81.0;
        float k = exp(-d2 / 9.0) + wide * exp(-d2 / 60.0);
        acc += max(lit(p.xy + q * size) - cut, vec3(0.0)) * k;
        w += k;
    }
    return opaque(toG(lit(p.xy) + acc / w * amount * tint));
}

//# node light_shafts | Shafts of light | Blur and glow | skiibal
//# about Light streams away from the sun, or from a place you choose, past whatever blocks it.
//# use screen
//# in scene picture
//# knob amount Strength 0 6 1.5
//# knob cut Brighter_than 0 1 0.6
//# knob fall Fades_with_distance 0 4 1.3
//# toggle sun Follow_the_sun 1
//# knob x Source_x -1 1 0
//# knob y Source_y -0.6 0.6 0.3
//# color tint Color 1 0.85 0.6
vec4 light_shafts(vec3 p, float amount, float cut, float fall, float sun, float x, float y, vec3 tint) {
    vec3 c = lit(p.xy);
    vec2 s = vec2(x, y);
    if (sun > 0.5) {
        float sz = dot(sunDir, camFwd);
        if (sz < 0.05) return opaque(toG(c));
        vec3 up = rayDir(vec2(0.0, 0.5));
        float k = 0.5 * dot(up, camFwd) / max(dot(up, camUp), 1e-3);
        s = vec2(dot(sunDir, camRight), dot(sunDir, camUp)) / sz * k;
    }
    vec2 st = (s - p.xy) / 26.0;
    float j = ign(uvOf(p.xy) * res);
    float w = 1.0;
    vec3 a = vec3(0.0);
    for (int i = 0; i < 26; i++) {
        vec2 q = p.xy + st * (float(i) + j);
        if (inFrame(q) > 0.5) a += max(lit(q) - cut, vec3(0.0)) * w;
        w *= 0.965;
    }
    return opaque(toG(c + a / 26.0 * tint * amount * exp(-length(p.xy - s) * fall)));
}

//# node lens_haze | Lens haze | Blur and glow | ggcanvas
//# about Light scattered inside the glass lays a pale veil over the whole picture.
//# use screen
//# in scene picture
//# knob amount Strength 0 3 0.8
//# knob size Size 0.02 0.5 0.18
//# knob cut Brighter_than 0 1 0.45
//# knob veil Veil_from_everything 0 0.5 0.12
vec4 lens_haze(vec3 p, float amount, float size, float cut, float veil) {
    vec3 a = vec3(0.0);
    float w = 0.0;
    for (int i = 0; i < 40; i++) {
        vec2 q = spiral(i, 40);
        vec2 at = p.xy + q * size;
        if (inFrame(at) < 0.5) continue;
        float k = exp(-dot(q, q) * 3.5);
        vec3 c = lit(at);
        a += k * (max(c - cut, vec3(0.0)) * 1.2 + veil * c);
        w += k;
    }
    return opaque(toG(lit(p.xy) + amount * a / max(w, 1e-4)));
}

//# node zoom_blur | Zoom blur | Blur and glow | muskism
//# about Smears the picture toward one point as if rushing at it, with split colors.
//# use screen
//# in scene picture
//# knob amount Strength 0 0.6 0.12
//# knob x Middle_x -0.9 0.9 0
//# knob y Middle_y -0.5 0.5 0
//# knob split Color_split 0 0.05 0.006
vec4 zoom_blur(vec3 p, float amount, float x, float y, float split) {
    vec2 m = vec2(x, y);
    vec2 d = p.xy - m;
    vec3 acc = vec3(0.0);
    for (int i = 0; i < 12; i++) {
        vec2 q = d * (1.0 - amount * float(i) / 12.0);
        acc += vec3(lit(m + q * (1.0 + split)).r, lit(m + q).g, lit(m + q * (1.0 - split)).b);
    }
    return opaque(toG(acc / 12.0));
}

//# node sideways_soft | Sideways softening | Blur and glow | crabfox
//# about A small blur that is wider than it is tall, like a cheap video cable.
//# use screen
//# in scene picture
//# knob wide Sideways 0 8 1.65
//# knob tall Up_and_down 0 8 0.9
vec4 sideways_soft(vec3 p, float wide, float tall) {
    vec3 s = vec3(0.0);
    float tw = 0.0;
    for (int i = -2; i <= 2; i++) for (int j = -1; j <= 1; j++) {
        float w = (i == 0 ? 4.0 : (i == 1 || i == -1) ? 3.0 : 1.0) * (j == 0 ? 2.0 : 1.0);
        s += scene(p.xy + vec2(float(i) * wide, float(j) * tall) * px).rgb * w;
        tw += w;
    }
    return opaque(s / tw);
}

//# node out_of_focus | Out of focus | Blur and glow | ggcanvas
//# about Every bright point opens into a round disk, with red a little larger than blue.
//# use screen
//# in scene picture
//# knob size Size 0 0.1 0.015
//# knob fringe Color_edges 0 10 1
//# knob bright Bright_spots 0 8 1
vec4 out_of_focus(vec3 p, float size, float fringe, float bright) {
    vec2 sh = p.xy * fringe * 0.0036;
    vec3 a = vec3(0.0);
    vec3 w = vec3(0.0);
    for (int i = 0; i < 40; i++) {
        vec2 q = p.xy + spiral(i, 40) * size;
        vec3 c = vec3(lit(q - sh).r, lit(q).g, lit(q + sh).b);
        vec3 k = 1.0 + bright * c * c;
        a += c * k;
        w += k;
    }
    return opaque(toG(a / w));
}

//# node soft_surfaces | Smooth skin | Blur and glow | ggcanvas
//# about Smooths over what looks alike while the edges stay sharp.
//# use screen
//# in scene picture
//# knob amount Strength 0 1 0.5
//# knob size Size 0.002 0.05 0.012
vec4 soft_surfaces(vec3 p, float amount, float size) {
    vec3 g0 = rootLit(p.xy);
    float k = 0.5 / pow(0.02 + 0.09 * amount, 2.0);
    vec3 a = g0;
    float w = 1.0;
    for (int i = 0; i < 40; i++) {
        vec2 q = spiral(i, 40);
        vec3 c = rootLit(p.xy + q * size);
        vec3 d = c - g0;
        float v = exp(-dot(q, q) * 1.2 - dot(d, d) * k);
        a += v * c;
        w += v;
    }
    vec3 g = mix(g0, a / w, min(amount * 1.6, 1.0));
    return opaque(toG(g * g));
}

//# node clean_noise | Clean up noise | Blur and glow | ggsculpt
//# about Removes stray bright dots and speckle between places at the same depth; chain it with a growing step.
//# use screen
//# in scene picture
//# knob stepw Step 1 16 1 1
//# knob tol Tolerance 0.02 3 0.4
//# knob dots Bright_dot_limit 1 5 1.3
//# toggle deep Mind_the_depth 1
vec4 clean_noise(vec3 p, float stepw, float tol, float dots, float deep) {
    vec3 c0 = lit(p.xy);
    float m = 0.0;
    for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) if (x != 0 || y != 0) m = max(m, y709(lit(p.xy + vec2(float(x), float(y)) * px)));
    float l = y709(c0);
    if (l > m * dots) c0 *= m * dots / l;
    float l0 = log(y709(c0) + 1e-3);
    float z0 = distAt(p.xy);
    vec3 s = vec3(0.0);
    float w = 0.0;
    for (int y = -2; y <= 2; y++) for (int x = -2; x <= 2; x++) {
        vec2 q = p.xy + vec2(float(x), float(y)) * stepw * px;
        float kx = x == 0 ? 0.375 : (x == 1 || x == -1) ? 0.25 : 0.0625;
        float ky = y == 0 ? 0.375 : (y == 1 || y == -1) ? 0.25 : 0.0625;
        vec3 c = (x == 0 && y == 0) ? c0 : lit(q);
        float z = deep > 0.5 ? abs(z0 - distAt(q)) / (0.004 * z0 * stepw + 0.15) : 0.0;
        float k = kx * ky * exp(-z - abs(log(y709(c) + 1e-3) - l0) / tol);
        s += c * k;
        w += k;
    }
    return opaque(toG(s / max(w, 1e-6)));
}

// ================================================================ Film and tape

//# node video_tape | Video tape | Film and tape | touch-grass
//# about A tape recording with every fault on its own slider, from smeared color to dropouts.
//# use screen
//# in scene picture
//# knob lines Lines 120 1080 480 1
//# knob luma_tvl Sharpness 60 1200 240
//# knob col_tvl Color_sharpness 5 600 30
//# knob lag Color_lag 0 2 0.5
//# knob snr Clean_signal 15 60 34
//# knob track Wobble 0 4 1
//# knob drops Dropouts 0 60 8
vec4 video_tape(vec3 p, float lines, float luma_tvl, float col_tvl, float lag, float snr, float track, float drops) {
    vec2 uv = uvOf(p.xy);
    float line = floor(clamp(uv.y, 0.0, 0.9999) * lines);
    float fr = floor(time * 30.0) * 8.0;
    float A = asp();
    vec2 b = vec2(uv.x, (line + 0.5) / lines);
    b.x += track * (wob(line * 0.045, time * 2.3) - 0.5) * 0.0025;
    b.x += smoothstep(lines * 0.982, lines, line) * track * (0.012 + 0.02 * hs(vec2(line, 3.0), fr + 7.0));
    float sl = 0.6 / (luma_tvl * A);
    float sc = 0.6 / (col_tvl * A);
    float Y = 0.0;
    vec2 C = vec2(0.0);
    float ws = 0.0;
    for (int i = -4; i <= 4; i++) {
        float x = float(i) * 0.5;
        float w = exp(-0.5 * x * x);
        float dy = ((i & 1) == 0 ? -0.25 : 0.25) / lines;
        Y += yuvOf(clamp(scene(posOf(b + vec2(x * sl, dy))).rgb, 0.0, 1.0)).x * w;
        C += yuvOf(clamp(scene(posOf(b + vec2(x * sc - lag * 0.01, dy))).rgb, 0.0, 1.0)).yz * w;
        ws += w;
    }
    Y /= ws;
    C /= ws;
    float sg = pow(10.0, -snr / 20.0);
    float nx = uv.x * A * 360.0;
    float cx = uv.x * A * 27.0;
    float n = mix(hs(vec2(nx, line), fr), hs(vec2(nx + 1.0, line), fr), fract(nx)) + mix(hs(vec2(nx, line), fr + 1.0), hs(vec2(nx + 1.0, line), fr + 1.0), fract(nx)) - 1.0;
    Y += n * 2.45 * sg;
    vec2 cn = vec2(mix(hs(vec2(cx, line), fr + 2.0), hs(vec2(cx + 1.0, line), fr + 2.0), fract(cx)), mix(hs(vec2(cx, line), fr + 3.0), hs(vec2(cx + 1.0, line), fr + 3.0), fract(cx))) - 0.5;
    C += cn * 3.46 * sg * 1.6;
    if (hs(vec2(line, 1.0), fr + 4.0) < drops / 30.0 / lines) {
        float x0 = hs(vec2(line, 1.0), fr + 5.0);
        float len = 0.01 + 0.08 * hs(vec2(line, 1.0), fr + 6.0);
        float d = smoothstep(x0, x0 + 0.004, uv.x) * (1.0 - smoothstep(x0 + len, x0 + len + 0.01, uv.x));
        Y = mix(Y, 0.85 + 0.15 * hs(vec2(uv.x * 200.0, line), fr + 7.0), d * 0.9);
        C *= 1.0 - d;
    }
    return opaque(rgbOf(vec3(Y, C)));
}

//# node interlaced | Interlaced video | Film and tape | touch-grass
//# about Only every second line is new in each picture, so moving edges turn into combs.
//# use screen
//# in scene field.color
//# knob lines Lines 60 1080 480 1
//# knob hold Pictures_per_field 1 8 1 1
//# history
vec4 interlaced(vec3 p, float lines, float hold) {
    float line = floor((0.5 - p.y) * lines);
    float field = mod(floor(frame / max(hold, 1.0)), 2.0);
    if (frame > 2.5 && abs(mod(line, 2.0) - field) > 0.5) return vec4(last(p.xy).rgb, 1.0);
    return opaque(scene(vec3(p.x, 0.5 - (line + 0.5) / lines, 0.0)).rgb);
}

//# node film_gate | Film gate | Film and tape | touch-grass
//# about Projected film with grain, a shaking frame, flicker and rounded corners.
//# use screen
//# in scene field.color
//# knob grain Grain 0 0.6 0.16
//# knob gsize Grain_size 0.4 6 1.6
//# knob weave Shaking 0 8 1.5
//# knob flick Flicker 0 0.5 0.08
//# knob shape Frame_shape 0.8 3 1.333
//# knob corner Round_corners 0 0.25 0.06
//# knob fps Pictures_a_second 6 60 18 1
vec4 film_gate(vec3 p, float grain, float gsize, float weave, float flick, float shape, float corner, float fps) {
    float A = asp();
    vec2 h = shape < A ? vec2(0.5 * shape, 0.5) : vec2(0.5 * A, 0.5 * A / shape);
    float rr = corner * h.y * 2.0;
    vec2 q = abs(p.xy) - (h - rr);
    float outside = length(max(q, vec2(0.0))) + min(max(q.x, q.y), 0.0) - rr;
    float mask = clamp(0.5 - outside / px, 0.0, 1.0);
    float fr = mod(floor(time * fps), 4096.0);
    vec2 off = (vec2(rnd2(vec2(fr, 1.0)), rnd2(vec2(fr, 2.0))) - 0.5) * 2.0 * weave / 1080.0;
    vec3 c = toL(scene(vec3(p.xy - off, 0.0)).rgb);
    vec2 g = p.xy * 1080.0 / gsize + vec2(fract(fr * 0.6180339) * 517.0, fract(fr * 0.7548776) * 733.0);
    float n = (vnoise(vec3(g, 0.0)) - 0.5) * 2.4 + (vnoise(vec3(g * 2.13 + 9.1, 0.0)) - 0.5) * 1.2;
    c *= exp2(n * grain * mix(1.6, 0.45, sqrt(clamp(y709(c), 0.0, 1.0))));
    c *= exp2((rnd2(vec2(fr, 3.0)) - 0.5) * 2.0 * flick);
    return opaque(toG(c) * mask);
}

// one light well of a sensor: light in, what the camera records out. The fixed pattern never changes, the rest is new every frame.
float photosite(float s, float qe, vec2 site, float ch, float iso, float fixedK, float hot, float fr) {
    float gain = 100.0 / iso;
    float K = 12500.0 * gain * qe;
    vec2 g = gaussTwo(rnd33(vec3(site, 400.0 + ch)).xy);
    float colG = gaussTwo(rnd33(vec3(site.x, 77.0, 500.0 + ch)).xy).x;
    float leak = rnd3(vec3(site, 600.0 + ch)) < hot * 0.000001 ? -log(max(rnd3(vec3(site, 700.0 + ch)), 1e-6)) * 400.0 : 0.0;
    float mean = max(s, 0.0) * K * max(1.0 + 0.005 * fixedK * g.x, 0.0) + leak;
    float rd = sqrt(2.25 + 64.0 * gain * gain);
    float t = gaussTwo(rnd33(vec3(site, mod(fr, 331.0) * 4.0 + ch)).xy).x;
    float row = gaussTwo(rnd33(vec3(9.0, site.y, mod(fr, 331.0) * 4.0 + 3.0)).xy).x * 0.3;
    float e = mean + t * sqrt(mean + rd * rd) + row + (0.5 * g.y + 0.2 * colG) * fixedK;
    float full = 50000.0 * gain;
    e = min(e, full);
    float unit = 16383.0 / full;
    return floor(e * unit + 0.5) / unit / K;
}

//# node sensor_noise | Camera noise | Film and tape | touch-grass
//# about The speckle of a real camera chip, stronger in the dark and at high sensitivity.
//# use screen
//# in scene field.color
//# knob iso Sensitivity_(ISO) 100 51200 6400
//# knob size Grain_size 1 8 1 1
//# knob fixedk Fixed_pattern 0 20 1
//# knob hot Hot_pixels 0 2000 20
//# toggle still Hold_still 0
vec4 sensor_noise(vec3 p, float iso, float size, float fixedk, float hot, float still) {
    float lines = res.y / size;
    vec2 s = cellOf(p.xy, lines);
    vec3 c = toL(scene(vec3(cellPos(s, lines), 0.0)).rgb);
    float fr = still > 0.5 ? 0.0 : frame;
    return opaque(toG(vec3(photosite(c.r, 0.45, s, 0.0, iso, fixedk, hot, fr), photosite(c.g, 0.60, s, 1.0, iso, fixedk, hot, fr), photosite(c.b, 0.40, s, 2.0, iso, fixedk, hot, fr))));
}

float rawSite(vec2 s, float lines, float iso) {
    float ox = mod(s.x, 2.0);
    float oy = mod(s.y, 2.0);
    vec3 c = lit(cellPos(s, lines));
    if (ox + oy < 0.5) return photosite(c.r, 0.45, s, 0.0, iso, 1.0, 20.0, frame);
    if (ox + oy > 1.5) return photosite(c.b, 0.40, s, 2.0, iso, 1.0, 20.0, frame);
    return photosite(c.g, 0.60, s, 1.0, iso, 1.0, 20.0, frame);
}

//# node bayer_sensor | One color per pixel sensor | Film and tape | touch-grass
//# about Each sensor pixel sees only red, green or blue and the rest is guessed, with colored speckle and zipper edges.
//# use screen
//# in scene picture
//# knob iso Sensitivity_(ISO) 100 51200 1600
//# knob size Pixel_size 1 8 2 1
//# toggle raw Show_the_raw_mosaic 0
vec4 bayer_sensor(vec3 p, float iso, float size, float raw) {
    float n = res.y / size;
    vec2 s = cellOf(p.xy, n);
    float C = rawSite(s, n, iso);
    float ox = mod(s.x, 2.0);
    float oy = mod(s.y, 2.0);
    if (raw > 0.5) return opaque(toG(ox + oy < 0.5 ? vec3(C, 0.0, 0.0) : ox + oy > 1.5 ? vec3(0.0, 0.0, C) : vec3(0.0, C, 0.0)));
    float v1 = rawSite(s + vec2(0.0, -1.0), n, iso) + rawSite(s + vec2(0.0, 1.0), n, iso);
    float h1 = rawSite(s + vec2(-1.0, 0.0), n, iso) + rawSite(s + vec2(1.0, 0.0), n, iso);
    float v2 = rawSite(s + vec2(0.0, -2.0), n, iso) + rawSite(s + vec2(0.0, 2.0), n, iso);
    float h2 = rawSite(s + vec2(-2.0, 0.0), n, iso) + rawSite(s + vec2(2.0, 0.0), n, iso);
    float dg = rawSite(s + vec2(-1.0, -1.0), n, iso) + rawSite(s + vec2(1.0, -1.0), n, iso) + rawSite(s + vec2(-1.0, 1.0), n, iso) + rawSite(s + vec2(1.0, 1.0), n, iso);
    float gAt = (4.0 * C + 2.0 * (v1 + h1) - (v2 + h2)) / 8.0;
    float xAt = (6.0 * C + 2.0 * dg - 1.5 * (v2 + h2)) / 8.0;
    float rowC = (5.0 * C + 4.0 * h1 - h2 - dg + 0.5 * v2) / 8.0;
    float colC = (5.0 * C + 4.0 * v1 - v2 - dg + 0.5 * h2) / 8.0;
    vec3 rgb = ox + oy < 0.5 ? vec3(C, gAt, xAt) : ox + oy > 1.5 ? vec3(xAt, gAt, C) : oy < 0.5 ? vec3(rowC, C, colC) : vec3(colC, C, rowC);
    return opaque(toG(rgb));
}

//# node scratches | Scratches and dust | Film and tape | twilight
//# about Thin upright scratches and specks that jump about like on a worn film copy.
//# use screen
//# in scene field.color
//# knob amount Scratches 0 2 0.7
//# knob dust Dust 0 10 1
//# knob strong Strength 0 1 0.6
//# knob size Size 0.5 6 1
//# knob fps Pictures_a_second 4 60 18 1
vec4 scratches(vec3 p, float amount, float dust, float strong, float size, float fps) {
    vec3 col = scene(p).rgb;
    vec2 uv = uvOf(p.xy);
    float unit = size / 270.0;
    float fr = mod(floor(time * fps), 4096.0);
    for (int k = 0; k < 4; k++) {
        float fk = float(k);
        if (rnd2(vec2(fr, fk)) < amount * 0.5) {
            float w = abs(uv.x - rnd2(vec2(fr + 0.3, fk + 5.0))) * asp();
            float on = step(rnd2(vec2(floor(uv.y / (5.0 * unit)), fr + fk)), 0.8);
            col = mix(col, vec3(rnd2(vec2(fk + 50.0, fr)) > 0.4 ? 0.95 : 0.08), (1.0 - smoothstep(0.2 * px, max(unit, px), w)) * strong * on);
        }
    }
    vec2 c = floor(uv * vec2(asp(), 1.0) / (1.5 * unit));
    if (rnd3(vec3(c, fr)) > 1.0 - dust * 0.0012) col = mix(col, vec3(rnd2(vec2(fr, 3.0)) > 0.5 ? 0.92 : 0.04), min(strong * 1.6, 1.0));
    return opaque(col);
}

//# node rolling_shutter | Rolling shutter | Film and tape | touch-grass
//# about Leans and smears the picture the way a phone camera does when it is moved quickly.
//# use screen
//# in scene picture
//# knob vx Move_sideways -0.4 0.4 0.12
//# knob vy Move_up_and_down -0.4 0.4 0
//# knob open Shutter_open 0 1 0.5
//# knob readout Slow_readout 0 1 0.5
//# knob shake Shaking 0 1 0
vec4 rolling_shutter(vec3 p, float vx, float vy, float open, float readout, float shake) {
    vec2 v = vec2(vx, vy) + (vec2(wob(time * 9.0, 1.0), wob(time * 9.0, 5.0)) - 0.5) * shake * 0.4;
    vec2 b = p.xy + v * p.y * readout;
    vec3 acc = vec3(0.0);
    for (int i = 0; i < 16; i++) acc += lit(b - v * open * ((float(i) + 0.5) / 16.0 - 0.5));
    return opaque(toG(acc / 16.0));
}

vec3 toYCoCg(vec3 c) { return vec3(0.25 * c.r + 0.5 * c.g + 0.25 * c.b, 0.5 * c.r - 0.5 * c.b, -0.25 * c.r + 0.5 * c.g - 0.25 * c.b); }
vec3 fromYCoCg(vec3 y) { return vec3(y.x + y.y - y.z, y.x + y.z, y.x - y.y - y.z); }

//# node steady | Steady picture | Edges | touch-grass
//# about Blends each new picture into the ones before, which calms shimmer and grain without ghosts.
//# use screen
//# in scene picture
//# knob fresh New_picture_share 0.03 1 0.1
//# knob room Ghosts_allowed 0.2 8 1.25
//# history
vec4 steady(vec3 p, float fresh, float room) {
    vec3 m1 = vec3(0.0);
    vec3 m2 = vec3(0.0);
    for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) {
        vec3 s = toYCoCg(clamp(scene(p.xy + vec2(float(i), float(j)) * px).rgb, 0.0, 1.0));
        m1 += s;
        m2 += s * s;
    }
    vec3 c0 = toYCoCg(clamp(scene(p.xy).rgb, 0.0, 1.0));
    if (frame < 1.5) return opaque(fromYCoCg(c0));
    vec3 mu = m1 / 9.0;
    vec3 ext = room * sqrt(max(m2 / 9.0 - mu * mu, vec3(0.0))) + 0.0001;
    vec3 h = toYCoCg(last(p.xy).rgb);
    vec3 d = h - mu;
    vec3 a = abs(d / ext);
    float m = max(a.x, max(a.y, a.z));
    if (m > 1.0) h = mu + d / m;
    return opaque(fromYCoCg(mix(h, c0, fresh)));
}

vec3 tvPic(vec2 u) { return (u.x < 0.0 || u.x > 1.0) ? vec3(0.0) : clamp(scene(posOf(u)).rgb, 0.0, 1.0); }

//# node bad_reception | Bad reception | Film and tape | multiplayer64
//# about An old TV that rolls, tears into strips and fills with snow the more it is disturbed.
//# use screen
//# in scene picture
//# knob glitch Disturbance 0 1 0.3
//# knob snowy Snow 0 1 0
//# knob lines Lines 120 1080 480 1
//# knob bulge Bulging_glass 0 4 1
//# knob ghost Ghost_image 0 0.5 0.09
//# knob scan Dark_lines 0 1 0.17
vec4 bad_reception(vec3 p, float glitch, float snowy, float lines, float bulge, float ghost, float scan) {
    float A = asp();
    float t = time;
    float ft = floor(t * 30.0);
    vec2 cc = vec2(p.x / A, -p.y) * 2.0;
    cc *= 1.0 + vec2(0.028, 0.040) * bulge * cc.yx * cc.yx;
    vec2 u = cc * 0.5 + 0.5;
    vec2 e = (1.0 - abs(cc)) * vec2(A, 1.0);
    float tube = smoothstep(0.0, 0.02, min(e.x, e.y));
    if (tube <= 0.0) return vec4(0.0, 0.0, 0.0, 1.0);
    float gx = (p.x + 0.5 * A) * lines;
    float line = floor(clamp(u.y, 0.0, 0.9999) * lines);
    float seg = floor(line / 9.0);
    float grain = hs(vec2(gx / 2.0, line), ft);
    float snow = grain * grain * (0.80 + 0.5 * smoothstep(0.85, 1.0, fract(u.y * 0.7 - t * 1.7)));
    float x = u.x + (wob(line * 0.045 + t * 40.0, 7.0) - 0.5) * 0.0035;
    x += exp(-u.y * 16.0) * (0.010 + 0.10 * glitch) * sin(t * 5.0 + u.y * 9.0);
    x += (hs(vec2(seg, 3.0), ft) - 0.5) * 0.5 * glitch * step(1.0 - glitch * 0.75, hs(vec2(seg, 9.0), ft));
    float head = smoothstep(lines * 0.972, lines, line);
    x += head * (0.03 + 0.06 * hs(vec2(line, 7.0), ft));
    float trk = smoothstep(0.955, 1.0, abs(fract(u.y - t * 0.31) - 0.5) * 2.0);
    x += trk * 0.02 * (hs(vec2(line, 11.0), ft) - 0.2);
    float roll = glitch * glitch * 1.3;
    float y = fract(u.y + roll * (0.6 + 0.4 * sin(t * 1.7)));
    float yy = (floor(y * lines) + 0.5) / lines;
    float Y = 0.0;
    vec2 C = vec2(0.0);
    float ws = 0.0;
    for (int i = -4; i <= 4; i++) {
        float s = float(i) * 0.5;
        float w = exp(-0.5 * s * s);
        Y += yuvOf(tvPic(vec2(x + s * 0.0025 / A, yy))).x * w;
        C += yuvOf(tvPic(vec2(x + s * 0.02 / A - 0.0035 - 0.02 * glitch, yy))).yz * w;
        ws += w;
    }
    Y /= ws;
    C /= ws;
    Y += (yuvOf(tvPic(vec2(x - 0.022, yy))).x - 0.35) * ghost;
    if (roll > 0.02 && y < 0.045) { Y = 0.02; C = vec2(0.0); }
    Y += (hs(vec2(gx / 3.0, line), ft + 1.0) - 0.5) * 0.10;
    C += (vec2(hs(vec2(gx / 30.0, line / 2.0 + 700.0), ft), hs(vec2(gx / 30.0, line / 2.0 + 1900.0), ft)) - 0.5) * 0.07;
    float x0 = hs(vec2(line, 21.0), ft);
    if (hs(vec2(line, 20.0), ft) < 0.006 + 0.10 * glitch + 0.35 * trk && u.x > x0 && u.x < x0 + 0.02 + 0.10 * hs(vec2(line, 22.0), ft)) { Y = 0.75 + 0.35 * grain; C *= 0.1; }
    vec3 c = rgbOf(vec3(Y, C * 1.1));
    c = mix(c, vec3(snow), max(head * 0.65 * step(0.4, grain), step(1.0 - glitch * 0.55, hs(vec2(line / 3.0, 31.0), ft))));
    c = clamp(mix(c, snow * vec3(0.92, 0.96, 1.05), snowy), 0.0, 1.0);
    c *= 1.0 - scan * mod(line, 2.0);
    float st = mod(floor(gx), 3.0);
    c *= 0.95 + 0.10 * (st < 0.5 ? vec3(1.0, 0.0, 0.0) : st < 1.5 ? vec3(0.0, 1.0, 0.0) : vec3(0.0, 0.0, 1.0));
    c *= 0.97 + 0.03 * sin(u.y * 5.0 - t * 7.0);
    c *= 1.0 - 0.32 * smoothstep(0.55, 1.45, length(cc));
    return opaque(clamp(c * 1.08, 0.0, 1.0) * tube);
}

// ================================================================ Old machines

const float QL[64] = float[64](16.0, 11.0, 10.0, 16.0, 24.0, 40.0, 51.0, 61.0, 12.0, 12.0, 14.0, 19.0, 26.0, 58.0, 60.0, 55.0,
    14.0, 13.0, 16.0, 24.0, 40.0, 57.0, 69.0, 56.0, 14.0, 17.0, 22.0, 29.0, 51.0, 87.0, 80.0, 62.0,
    18.0, 22.0, 37.0, 56.0, 68.0, 109.0, 103.0, 77.0, 24.0, 35.0, 55.0, 64.0, 81.0, 104.0, 113.0, 92.0,
    49.0, 64.0, 78.0, 87.0, 103.0, 121.0, 120.0, 101.0, 72.0, 92.0, 95.0, 98.0, 112.0, 100.0, 103.0, 99.0);
const float QC[64] = float[64](17.0, 18.0, 24.0, 47.0, 99.0, 99.0, 99.0, 99.0, 18.0, 21.0, 26.0, 66.0, 99.0, 99.0, 99.0, 99.0,
    24.0, 26.0, 56.0, 99.0, 99.0, 99.0, 99.0, 99.0, 47.0, 66.0, 99.0, 99.0, 99.0, 99.0, 99.0, 99.0,
    99.0, 99.0, 99.0, 99.0, 99.0, 99.0, 99.0, 99.0, 99.0, 99.0, 99.0, 99.0, 99.0, 99.0, 99.0, 99.0,
    99.0, 99.0, 99.0, 99.0, 99.0, 99.0, 99.0, 99.0, 99.0, 99.0, 99.0, 99.0, 99.0, 99.0, 99.0, 99.0);
vec3 yccOf(vec3 c) {
    vec3 g = clamp(c, 0.0, 1.0);
    float y = y709(g);
    return vec3(y, (g.b - y) / 1.8556 + 0.5, (g.r - y) / 1.5748 + 0.5) * 255.0;
}
vec3 yccBack(vec3 v) {
    float y = v.x / 255.0;
    float cb = v.y / 255.0 - 0.5;
    float cr = v.z / 255.0 - 0.5;
    return vec3(y + 1.5748 * cr, y - 0.1873 * cb - 0.4681 * cr, y + 1.8556 * cb);
}

//# node block_video | Block compression | Old machines | touch-grass
//# about Real video compression in blocks of 8 by 8; with rare full pictures, movement smears and lingers.
//# use screen
//# in scene picture
//# knob quality Quality 1 100 18
//# knob size Pixel_size 1 10 2 1
//# choice sub Color_detail Full|Half|Quarter|Wide_quarter 2
//# knob gop Pictures_between_full_ones 1 300 1 1
//# history
vec4 block_video(vec3 p, float quality, float size, float sub, float gop) {
    float lines = res.y / size;
    vec2 cell = cellOf(p.xy, lines);
    vec2 blk = floor(cell / 8.0) * 8.0;
    int lx = int(cell.x - blk.x + 0.5);
    int ly = int(cell.y - blk.y + 0.5);
    bool key = gop < 1.5 || frame < 1.5 || mod(frame, floor(gop + 0.5)) < 0.5;
    float qs = max((quality < 50.0 ? 50.0 / quality : 2.0 - quality / 50.0) * (key ? 0.8 : 1.0), 0.01);
    int m = int(sub + 0.5);
    int cw = m == 0 ? 1 : m == 3 ? 4 : 2;
    int ch = m == 2 ? 2 : 1;
    float ct[64];
    vec3 a[64];
    vec3 b[64];
    vec3 pr[64];
    for (int n = 0; n < 8; n++) for (int k = 0; k < 8; k++) ct[n * 8 + k] = cos(float((2 * n + 1) * k) * 0.19634954) * (k == 0 ? 0.35355339 : 0.5);
    for (int j = 0; j < 8; j++) for (int i = 0; i < 8; i++) {
        vec2 q = cellPos(blk + vec2(float(i), float(j)), lines);
        a[j * 8 + i] = floor(yccOf(scene(q).rgb) + 0.5);
        pr[j * 8 + i] = key ? vec3(128.0) : yccOf(last(q).rgb);
    }
    for (int j = 0; j < 8; j++) for (int i = 0; i < 8; i++) {
        int bx = (i / cw) * cw;
        int by = (j / ch) * ch;
        vec2 s = vec2(0.0);
        for (int y = 0; y < ch; y++) for (int x = 0; x < cw; x++) { int o = (by + y) * 8 + bx + x; s += a[o].yz - pr[o].yz; }
        int o2 = j * 8 + i;
        b[o2] = vec3(a[o2].x - pr[o2].x, s / float(cw * ch));
    }
    for (int j = 0; j < 8; j++) for (int k = 0; k < 8; k++) {
        vec3 s = vec3(0.0);
        for (int i = 0; i < 8; i++) s += b[j * 8 + i] * ct[i * 8 + k];
        a[j * 8 + k] = s;
    }
    float dead = key ? 0.5 : 0.32;
    vec3 v = vec3(0.0);
    for (int w = 0; w < 8; w++) for (int k = 0; k < 8; k++) {
        vec3 s = vec3(0.0);
        for (int j = 0; j < 8; j++) s += a[j * 8 + k] * ct[j * 8 + w];
        int o = w * 8 + k;
        vec3 q = vec3(QL[o], QC[o], QC[o]) * qs;
        v += sign(s) * floor(abs(s) / q + dead) * q * ct[lx * 8 + k] * ct[ly * 8 + w];
    }
    vec2 pc = vec2(0.0);
    int px0 = (lx / cw) * cw;
    int py0 = (ly / ch) * ch;
    for (int y = 0; y < ch; y++) for (int x = 0; x < cw; x++) pc += pr[(py0 + y) * 8 + px0 + x].yz;
    v += vec3(pr[ly * 8 + lx].x, pc / float(cw * ch));
    return opaque(yccBack(v));
}

// The cartridge console's 16-bit picture: after "Updated N64 RDP Dither + VI Post-Process" (godotshaders.com, MIT),
// an approximation of angrylion-rdp-plus.
const int MAGIC[16] = int[16](0, 6, 1, 7, 4, 2, 5, 3, 3, 5, 2, 4, 7, 1, 6, 0);
int magicAt(ivec2 c) { return MAGIC[((c.y & 3) << 2) | (c.x & 3)]; }
int ditherCh(int c, int m) {
    int up = (c & 248) + 8;
    if (c > 248) up = 255;
    return m < (c & 7) ? up : c;
}
int median3(int a, int b, int c) { return max(min(a, b), min(max(a, b), c)); }

//# node cartridge | Cartridge console picture | Old machines | carland
//# about Low resolution, 16-bit color and the console's own trick for hiding its dither.
//# use screen
//# in scene picture
//# knob lines Lines 90 720 360 1
//# toggle repair Hide_the_dither 1
//# toggle divot Fill_single_dots 1
//# knob gam Brightness 0.6 2 1.15
vec4 cartridge(vec3 p, float lines, float repair, float divot, float gam) {
    ivec2 c0 = ivec2(cellOf(p.xy, lines));
    ivec3 d[15];
    for (int y = 0; y < 3; y++) for (int x = 0; x < 5; x++) {
        ivec2 c = c0 + ivec2(x - 2, y - 1);
        ivec3 v = ivec3(clamp(scene(cellPos(vec2(c), lines)).rgb, 0.0, 1.0) * 255.0 + 0.5);
        int m = magicAt(c);
        d[y * 5 + x] = ivec3(ditherCh(v.r, m), ditherCh(v.g, m), ditherCh(v.b, m));
    }
    ivec3 o[3];
    for (int k = 0; k < 3; k++) {
        ivec3 mid = d[5 + k + 1];
        ivec3 acc = ivec3(0);
        ivec3 q = mid >> 3;
        if (repair > 0.5) for (int y = 0; y < 3; y++) for (int x = 0; x < 3; x++) acc += clamp((d[y * 5 + k + x] >> 3) - q, ivec3(-1), ivec3(1));
        o[k] = clamp(q * 8 + acc, ivec3(0), ivec3(255));
    }
    ivec3 r = o[1];
    if (divot > 0.5) r = ivec3(median3(o[0].r, o[1].r, o[2].r), median3(o[0].g, o[1].g, o[2].g), median3(o[0].b, o[1].b, o[2].b));
    return opaque(pow(vec3(r) / 255.0, vec3(1.0 / gam)));
}

//# node low_pixels | Few pixels, few colors | Old machines | touch-grass
//# about Averages the picture into big square pixels with only a few levels of each color.
//# use screen
//# in scene field.color
//# knob lines Lines 24 480 144 1
//# knob levels Levels 2 32 6 1
//# knob dith Dither 0 1 1
//# choice pal Colors Color|Gray|Green_handheld 0
vec4 low_pixels(vec3 p, float lines, float levels, float dith, float pal) {
    vec2 c = cellOf(p.xy, lines);
    vec2 m = cellPos(c, lines);
    vec3 acc = vec3(0.0);
    for (int i = 0; i < 4; i++) acc += toL(scene(vec3(m + (vec2(float(i & 1), float(i >> 1)) - 0.5) * 0.5 / lines, 0.0)).rgb);
    vec3 e = clamp(toG(acc * 0.25), 0.0, 1.0);
    if (pal > 0.5) e = vec3(y601(e));
    float L = floor(levels + 0.5) - 1.0;
    e = clamp(floor(e * L + mix(0.5, bayN(c, 2), dith)), 0.0, L) / L;
    if (pal > 1.5) e = grad4(vec3(0.06, 0.22, 0.06), vec3(0.19, 0.38, 0.19), vec3(0.55, 0.67, 0.06), vec3(0.61, 0.74, 0.06), e.r);
    return opaque(e);
}

//# node lcd_gaps | Handheld screen | Old machines | fpts
//# about Big pixels with thin dark gaps between them, as on a small liquid crystal screen.
//# use screen
//# in scene field.color
//# knob lines Lines 40 720 240 1
//# knob gap Gap_darkness 0 1 0.25
//# knob width Gap_width 0.02 0.5 0.2
//# knob shade Shadow_of_the_pixels 0 1 0
//# color back Screen_color 0.094 0.078 0.145
vec4 lcd_gaps(vec3 p, float lines, float gap, float width, float shade, vec3 back) {
    vec2 c = cellOf(p.xy, lines);
    vec3 col = scene(vec3(cellPos(c, lines), 0.0)).rgb;
    vec2 f = fract(vec2(p.x + 0.5 * asp(), 0.5 - p.y) * lines);
    float hit = (f.x < width || f.y < width) ? 1.0 : 0.0;
    col *= 1.0 - shade * 0.3 * (1.0 - f.x * f.y);
    return opaque(mix(col, back, hit * gap));
}

//# node crisp_pixels | Crisp big pixels | Old machines | operation-copulation
//# about Enlarged pixels with hard edges that never shimmer, whatever the size.
//# use screen
//# in scene picture
//# knob lines Lines 24 1080 180 1
//# knob soft Edge_softness 0.5 8 1
vec4 crisp_pixels(vec3 p, float lines, float soft) {
    float big = max(res.y / lines / soft, 1.0);
    vec2 t = vec2(p.x + 0.5 * asp(), 0.5 - p.y) * lines;
    vec2 i = floor(t);
    vec2 d = t - i - 0.5;
    vec2 region = vec2(max(0.0, 0.5 - 0.5 / big));
    vec2 f = (d - clamp(d, -region, region)) * big;
    vec2 n = vec2(f.x < 0.0 ? -1.0 : 1.0, f.y < 0.0 ? -1.0 : 1.0);
    f = clamp(abs(f), 0.0, 1.0);
    vec3 a = mix(lit(cellPos(i, lines)), lit(cellPos(i + vec2(n.x, 0.0), lines)), f.x);
    vec3 b = mix(lit(cellPos(i + vec2(0.0, n.y), lines)), lit(cellPos(i + n, lines)), f.x);
    return opaque(toG(mix(a, b, f.y)));
}

//# node iris_wipe | Iris wipe | Old machines | claudette
//# about Closes the picture down to a circle, like the end of an old cartoon.
//# use screen
//# in scene field.color
//# knob size Opening 0 1.2 0.35
//# knob x Middle_x -0.9 0.9 0
//# knob y Middle_y -0.5 0.5 0
//# knob soft Soft_edge 0 0.3 0
//# color back Outside 0.04 0.03 0.06
vec4 iris_wipe(vec3 p, float size, float x, float y, float soft, vec3 back) {
    float d = length(p.xy - vec2(x, y));
    return opaque(mix(scene(p).rgb, back, smoothstep(size - 0.5 * px - soft, size + 0.5 * px, d)));
}

//# node color_565 | Sixteen bit color | Old machines | banban
//# about The color of a disc console of 1999: 5, 6 and 5 bits with a fine dither, smoothed as it is enlarged, and a soft bloom.
//# use screen
//# in scene picture
//# knob lines Lines 90 1080 480 1
//# knob coarse Coarseness 1 8 1
//# knob bloom Bloom 0 4 1
vec4 color_565(vec3 p, float lines, float coarse, float bloom) {
    vec2 st = vec2(p.x + 0.5 * asp(), 0.5 - p.y) * lines - 0.5, b = floor(st), f = st - b;
    vec3 lv = floor(vec3(31.0, 63.0, 31.0) / coarse + 0.5), s = vec3(0.0);
    for (int j = 0; j < 2; j++) for (int i = 0; i < 2; i++) {
        vec2 c = b + vec2(float(i), float(j));
        vec3 x = clamp(scene(cellPos(c, lines)).rgb, 0.0, 1.0);
        s += min(floor(x * lv + bayN(c, 2)) / lv, vec3(1.0)) * (i == 0 ? 1.0 - f.x : f.x) * (j == 0 ? 1.0 - f.y : f.y);
    }
    vec3 g = vec3(0.0);
    for (int i = 0; i < 8; i++) { float a = float(i) * 0.785; g += max(scene(p.xy + vec2(cos(a), sin(a)) * 4.5 / lines).rgb - 0.82, 0.0); }
    return opaque(s + g * 0.09 * bloom);
}

//# node square_wipe | Square wipe | Old machines | banban
//# about Squares inside squares close in from the edges until nothing of the picture is left.
//# use screen
//# in scene field.color
//# knob amount How_far 0 1 0.45
//# knob rings Rings 0.2 6 1.6
//# knob speed Falling_in -4 4 0.5
//# knob turned Turned -45 45 0
//# color a First_color 0.95 0.42 0.06
//# color b Second_color 1 0.55 0.12
vec4 square_wipe(vec3 p, float amount, float rings, float speed, float turned, vec3 a, vec3 b) {
    float t = radians(turned), A = asp(), far = 0.5 * (A * abs(cos(t)) + abs(sin(t))) + 0.02;
    vec2 q = abs(vec2(p.x * cos(t) - p.y * sin(t), p.x * sin(t) + p.y * cos(t)));
    far = max(far, 0.5 * (A * abs(sin(t)) + abs(cos(t))) + 0.02);
    float m = max(q.x, q.y), d = m - (1.0 - amount) * far;
    float r = step(0.5, fract(log(max(m, 1e-3)) * rings + time * speed));
    return opaque(mix(scene(p).rgb, mix(a, b, r), amount > 0.0 ? smoothstep(-px, px, d) : 0.0));
}

// ================================================================ Glitch

//# node jumping_slices | Jumping slices | Glitch | beamr
//# about Strips of the picture jump sideways for a moment while the colors pull apart.
//# use screen
//# in scene field.color
//# knob amount Strength 0 1 0.4
//# knob jump Jump 0 0.5 0.08
//# knob split Color_split 0 0.05 0.008
//# knob speed Speed 0 4 1
vec4 jumping_slices(vec3 p, float amount, float jump, float split, float speed) {
    float t = time * speed;
    float fy = (0.5 - p.y) * 1080.0;
    float band = floor(fy / (6.0 + 30.0 * hs(vec2(t * 13.0, 3.0), 1.0)));
    vec2 q = p.xy;
    if (hs(vec2(band, t * 17.0), 2.0) < amount * 0.35) q.x += (hs(vec2(band, 7.0), t * 9.0) - 0.5) * 2.0 * jump * amount;
    vec3 c = scene(vec3(q, 0.0)).rgb;
    float ca = split * amount;
    c.r = max(c.r, scene(vec3(q * (1.0 + ca), 0.0)).r * 0.9 + c.r * 0.1);
    c.b = max(c.b, scene(vec3(q * (1.0 - ca), 0.0)).b * 0.9 + c.b * 0.1);
    return opaque(c);
}

//# node old_blocks | Recycled blocks | Glitch | multiplayer64
//# about Blocks of the last picture slide on and only some of them are drawn anew.
//# use screen
//# in scene field.color
//# knob mosh Held_blocks 0 1 0.95
//# knob size Block_size 4 64 16 1
//# knob dx Slide_sideways -8 8 0.6
//# knob dy Slide_up -8 8 -0.3
//# knob grow Slide_outward -0.05 0.05 0.004
//# history
vec4 old_blocks(vec3 p, float mosh, float size, float dx, float dy, float grow) {
    vec3 c = scene(p).rgb;
    if (frame < 1.5) return opaque(c);
    float lines = res.y / size;
    vec2 id = cellOf(p.xy, lines);
    float n = rnd3(vec3(id, mod(frame, 977.0)));
    vec2 mv = vec2(dx, dy) + cellPos(id, lines) * grow * res.y;
    if (n > 0.7) mv = vec2(0.0);
    vec2 rr = vec2(rnd3(vec3(id + 500.0, mod(frame, 977.0))), rnd3(vec3(id + 900.0, mod(frame, 977.0))));
    vec2 whole = floor(mv + rr);
    float keep = (mosh > 0.98 || n < 0.7 * mosh) ? 1.0 : 0.0;
    return opaque(mix(c, last(p.xy - whole * px).rgb, keep));
}

//# node spiral_wipe | Spiral wipe | Glitch | twilight
//# about A turning black and white spiral swallows the picture from the middle.
//# use screen
//# in scene field.color
//# knob amount How_far 0 1 0.35
//# knob twist Twist 0.2 4 1.1
//# knob speed Speed -4 4 0.5
//# knob arms Arms 1 8 1 1
//# color a First_color 0 0 0
//# color b Second_color 1 1 1
vec4 spiral_wipe(vec3 p, float amount, float twist, float speed, float arms, vec3 a, vec3 b) {
    float r = length(p.xy);
    float an = r > 1e-5 ? atan(-p.y, p.x) : 0.0;
    float s = fract(an / 6.2831853 * floor(arms + 0.5) + log(r + 0.002) * twist - time * speed);
    float band = smoothstep(0.45, 0.5, s) - smoothstep(0.95, 1.0, s);
    float k = amount > 0.0 ? clamp(amount * 1.6 - r * 0.6, 0.0, 1.0) : 0.0;
    return opaque(mix(scene(p).rgb, mix(a, b, band), k));
}
