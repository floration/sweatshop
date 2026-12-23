//# module core
// The building blocks. Shapes give the distance to their edge, positive inside, in units of the picture's height.

const float TAU = 6.2831853;
float luma(vec3 c) { return dot(c, vec3(0.299, 0.587, 0.114)); }
vec3 hsv(float h, float s, float v) { return v * mix(vec3(1.0), clamp(abs(fract(h + vec3(0.0, 0.6666667, 0.3333333)) * 6.0 - 3.0) - 1.0, 0.0, 1.0), s); }
vec3 rgb2hsv(vec3 c) {
    float hi = max(c.r, max(c.g, c.b)), lo = min(c.r, min(c.g, c.b)), d = hi - lo + 1e-6;
    float h = hi == c.r ? (c.g - c.b) / d : hi == c.g ? 2.0 + (c.b - c.r) / d : 4.0 + (c.r - c.g) / d;
    return vec3(fract(h / 6.0), d / (hi + 1e-6), hi);
}
vec2 turn(vec2 v, float a) { float c = cos(a), s = sin(a); return vec2(v.x * c - v.y * s, v.x * s + v.y * c); }
vec4 lay(vec3 c, float a) { return vec4(c * a, a); }
vec4 over(vec4 a, vec4 b) { return a + b * (1.0 - a.a); }
uint mixbits(uint x) { x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16; return x; }
uint bitsOf(vec3 p) { uvec3 q = uvec3(ivec3(floor(p))); return mixbits(q.x + mixbits(q.y + mixbits(q.z + 0x9e3779b9u))); }
float rnd3(vec3 p) { return float(bitsOf(p) >> 8) / 16777216.0; }
float rnd2(vec2 p) { return rnd3(vec3(p, 17.0)); }
float rnd1(float p) { return rnd3(vec3(p, 5.0, 31.0)); }
vec2 rnd22(vec2 p) { uint h = bitsOf(vec3(p, 3.0)); return vec2(float(h >> 8), float(mixbits(h) >> 8)) / 16777216.0; }
vec3 rnd33(vec3 p) { uint h = bitsOf(p), k = mixbits(h); return vec3(float(h >> 8), float(k >> 8), float(mixbits(k) >> 8)) / 16777216.0; }

// noise that comes round again after per cells (0: never)
vec3 wrapped(vec3 i, float per) { return per > 0.5 ? vec3(mod(i.xy, per), i.z) : i; }
float pnoise(vec3 p, float per) {
    vec3 i = floor(p), f = p - i, u = f * f * f * (f * (f * 6.0 - 15.0) + 10.0);
    float s = 0.0;
    for (int k = 0; k < 8; k++) {
        vec3 c = vec3(float(k & 1), float((k >> 1) & 1), float(k >> 2)), w = mix(1.0 - u, u, c);
        s += rnd3(wrapped(i + c, per)) * w.x * w.y * w.z;
    }
    return s;
}
float pgrad(vec3 p, float per) {
    vec3 i = floor(p), f = p - i, u = f * f * f * (f * (f * 6.0 - 15.0) + 10.0);
    float s = 0.0;
    for (int k = 0; k < 8; k++) {
        vec3 c = vec3(float(k & 1), float((k >> 1) & 1), float(k >> 2)), w = mix(1.0 - u, u, c);
        s += dot(rnd33(wrapped(i + c, per)) * 2.0 - 1.0, f - c) * w.x * w.y * w.z;
    }
    return s * 1.5;
}
float vnoise(vec3 p) { return pnoise(p, 0.0); }
float gnoise(vec3 p) { return pgrad(p, 0.0); }
float pfbm(vec3 p, int oct, float per) {
    float s = 0.0, a = 0.5, t = 0.0;
    for (int i = 0; i < oct; i++) {
        s += a * pnoise(p, per);
        t += a;
        p = p * 2.0 + vec3(0.0, 0.0, 19.7);
        per *= 2.0;
        a *= 0.5;
    }
    return s / t;
}
float fbm(vec3 p, int oct) { return pfbm(p, oct, 0.0); }
vec4 pcells(vec3 p, float per, float jitter) { // nearest, second nearest, number of the cell, distance to its border
    vec3 b = floor(p), near_ = vec3(0.0);
    float a = 9.0, c = 9.0, id = 0.0;
    for (int z = -1; z <= 1; z++) for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) {
        vec3 q = b + vec3(float(x), float(y), float(z)), w = wrapped(q, per), r = q + 0.5 + (rnd33(w) - 0.5) * jitter - p;
        float d = dot(r, r);
        if (d < a) { c = a; a = d; id = rnd3(w + 71.0); near_ = r; }
        else if (d < c) c = d;
    }
    a = sqrt(a);
    c = sqrt(c);
    return vec4(a, c, id, (c - a) * 0.5);
}
vec3 cells(vec3 p) { return pcells(p, 0.0, 1.0).xyz; }
float whole(float scale, float loop) { return loop > 0.5 ? max(1.0, floor(scale + 0.5)) : scale; }

vec3 rayDir(vec2 q) { return normalize(camFwd + (camRight * q.x + camUp * q.y) * 2.0 * tanHalf); }
vec3 posAt(vec2 q) { return camPos + rayDir(q) * distAt(q); }
vec3 heat(float t) { return vec3(clamp(t * 2.3, 0.0, 1.0), clamp(t * 1.8 - 0.45, 0.0, 1.0), clamp(t * 2.4 - 1.6, 0.0, 1.0)); }
float smin(float a, float b, float k) { float h = max(k - abs(a - b), 0.0) / max(k, 1e-5); return min(a, b) - h * h * k * 0.25; }
float smax(float a, float b, float k) { return -smin(-a, -b, k); }

// ---------------------------------------------------------------- results
//# node out_screen | Screen | Result
//# about What is seen: a picture of its own, or an effect over the scene.
//# special 1
//# in color color 0 0 0 1
vec4 out_screen(vec3 p) { return vec4(0.0); }

//# node out_surface | Surface | Result
//# about What an object is made of. The program lights it.
//# special 2
//# use surface
//# in color color 0.6 0.6 0.6 1
//# in height field.number 0
//# in rough number 0.5
//# in metal number 0
//# in glow color 0 0 0 0
//# in see number 1
//# knob relief Relief 0 2 0.5
//# knob push Push_out 0 0.6 0
//# choice shape Object ball|cube|donut|knot|pillar|tile 0
//# choice map Lay_it_on around|flat 0
//# knob size Size_of_pattern 0.2 4 1
//# toggle spin Turning 1
vec4 out_surface(vec3 p) { return vec4(0.0); }

//# node out_sky | Sky | Result
//# about Everything far away, all the way round.
//# special 3
//# use sky
//# in color color 0.3 0.5 0.8 1
vec4 out_sky(vec3 p) { return vec4(0.0); }

//# node out_particles | Particles | Result
//# about Many small pictures that fly. The graphics card works out where each one is.
//# special 4
//# use sprite
//# in color color 1 0.6 0.2 1
//# knob count How_many 1 20000 400 1
//# knob life Life,_seconds 0.1 10 2
//# knob size Size 0.005 2 0.15 0.005
//# knob grow Grows_to 0 6 0.4
//# knob speed Speed 0 12 2
//# knob spread Spread 0 1 0.25
//# knob area Starts_within 0 4 0.1
//# knob gravity Falls -8 8 -0.5
//# knob drag Slows_down 0 6 0.5
//# knob wind Turbulence 0 4 0.6
//# knob spin Spin 0 8 1
//# knob stretch Stretch_along_flight 0 1 0
//# knob fade Fade_out 0 1 0.6
//# toggle burst All_at_once 0
//# toggle add Light_only 1
vec4 out_particles(vec3 p) { return vec4(0.0); }

// ---------------------------------------------------------------- what is there
//# node scene | The scene | Input
//# about The picture the effect is laid over.
//# special 5
//# use screen
vec4 scene(vec3 p) { return vec4(0.0); }

//# node image | A picture file | Input
//# about Any .png, .jpg or .bmp. Drop one on the window.
//# special 6
vec4 image(vec3 p) { return vec4(0.0); }

//# node word | Word | Shapes
//# about Something written, as a shape.
//# special 7
//# knob size Size 0.02 1 0.3
//# knob weight Weight 0.02 0.4 0.13
float word(vec3 p) { return 0.0; }

//# node back | Last frame | Input
//# about What a node showed one frame ago. The only way to plug a chain into its own beginning.
//# special 8
//# in from picture
vec4 back(vec3 p) { return vec4(0.0); }

//# node number_ | Number | Input
//# about One number, for several nodes at once.
//# knob v Value -10 10 1
float number_(vec3 p, float v) { return v; }

//# node color_ | Color | Input
//# about One color, for several nodes at once.
//# color c Color 1 0.5 0.15
//# knob a Alpha 0 1 1
vec4 color_(vec3 p, vec3 c, float a) { return lay(c, a); }

//# node clock | Time | Input
//# about A number that changes with time.
//# choice kind Kind seconds|0_to_1|up_and_down|wave|steps|flicker 2
//# knob every Every,_seconds 0.05 20 2
//# knob shift Shift 0 1 0
//# knob lo From -5 5 0
//# knob hi To -5 5 1
float clock(vec3 p, float kind, float every, float shift, float lo, float hi) {
    float t = time / every + shift;
    if (kind < 0.5) return time + shift;
    float f = fract(t);
    if (kind < 1.5) return mix(lo, hi, f);
    if (kind < 2.5) return mix(lo, hi, 1.0 - abs(f * 2.0 - 1.0));
    if (kind < 3.5) return mix(lo, hi, 0.5 - 0.5 * cos(f * TAU));
    if (kind < 4.5) return mix(lo, hi, step(0.5, f));
    return mix(lo, hi, rnd1(floor(t)));
}

//# node place | Place | Input
//# about Where on the picture or object we are, moved, turned and scaled. Plug it into "at".
//# in by position
//# knob x Right -4 4 0
//# knob y Up -4 4 0
//# knob z Depth -4 4 0
//# knob sx Move_right -4 4 0
//# knob sy Move_up -4 4 0
//# knob turn_ Turn -3.1416 3.1416 0
//# knob zoom Zoom 0.05 10 1
vec3 place(vec3 p, vec3 by, float x, float y, float z, float sx, float sy, float turn_, float zoom) {
    vec3 q = by - vec3(x + sx * time, y + sy * time, z);
    return vec3(turn(q.xy, -turn_), q.z) / zoom;
}

//# node axis | One direction | Input
//# about Left to right, bottom to top, or any other single measure of the place.
//# in by position
//# choice what What across|up|depth|from_the_middle|angle 0
//# knob lo Zero_at -2 2 -0.5
//# knob hi One_at -2 2 0.5
float axis(vec3 p, vec3 by, float what, float lo, float hi) {
    float v = what < 0.5 ? by.x : what < 1.5 ? by.y : what < 2.5 ? by.z : what < 3.5 ? length(by) : atan(by.y, by.x) / TAU + 0.5;
    if (what > 3.5) return v;
    return (v - lo) / (abs(hi - lo) < 1e-4 ? 1e-4 : hi - lo);
}

//# node facing | Facing away | Input
//# about 0 where a surface looks at you, 1 at its rim.
//# use surface
//# knob sharp Sharpness 0.2 8 2.5
float facing(vec3 p, float sharp) { return pow(clamp(1.0 - abs(dot(gN, gV)), 0.0, 1.0), sharp); }

//# node lit_ | Lit side | Input
//# about 1 where a surface looks at the sun, 0 where it looks away.
//# use surface
//# knob soft Softness 0.01 1 1
float lit_(vec3 p, float soft) { return smoothstep(-soft, soft, dot(gN, sunDir)); }

//# node age | Age of the particle | Input
//# about 0 when a particle is born, 1 when it goes.
//# use sprite
float age(vec3 p) { return gAge; }

//# node each | Different for each | Input
//# about A random number for every particle.
//# use sprite
//# knob seed Seed 0 50 0 1
float each(vec3 p, float seed) { return rnd1(gSeed * 4096.0 + seed); }

//# node far | Distance | Input
//# about How far away the scene is: 0 at the near mark, 1 at the far mark.
//# use screen
//# knob near_ Near 0 100 1
//# knob far_ Far 0.5 400 30
float far(vec3 p, float near_, float far_) { return clamp((distAt(p.xy) - near_) / max(far_ - near_, 0.01), 0.0, 1.0); }

//# node spot | Point in the scene | Input
//# about The place in the world that is seen here. Plug it into "at" to paint a pattern onto the scene.
//# use screen
//# knob scale Scale 0.05 10 1
vec3 spot(vec3 p, float scale) { return posAt(p.xy) * scale; }

//# node slope | Which way it faces | Input
//# about The direction the scene faces, out of its distance. As a color: right, up, toward you.
//# use screen
vec3 slope(vec3 p) {
    vec2 e = vec2(px * 1.5, 0.0);
    vec3 c = posAt(p.xy), dx = posAt(p.xy + e) - c, dy = posAt(p.xy + e.yx) - c, dx2 = c - posAt(p.xy - e), dy2 = c - posAt(p.xy - e.yx);
    if (dot(dx2, dx2) < dot(dx, dx)) dx = dx2;
    if (dot(dy2, dy2) < dot(dy, dy)) dy = dy2;
    return normalize(cross(dx, dy) + 1e-7);
}

// ---------------------------------------------------------------- noise
//# node clouds | Cloudy noise | Noise
//# about Soft and lumpy, with finer and finer detail. The one to begin with.
//# in at position
//# knob scale Scale 0.5 40 4
//# knob detail Detail 1 8 5 1
//# knob speed Changes 0 4 0.2
//# knob contrast Contrast 0.2 6 1.6
//# knob seed Seed 0 100 0 1
//# toggle loop Repeats 0
float clouds(vec3 p, vec3 at, float scale, float detail, float speed, float contrast, float seed, float loop) {
    float s = whole(scale, loop);
    float v = pfbm(vec3((at.xy + 0.5) * s, at.z * s + time * speed + seed * 37.0), int(detail + 0.5), loop > 0.5 ? s : 0.0);
    return clamp((v - 0.5) * contrast + 0.5, 0.0, 1.0);
}

//# node soft | Soft noise | Noise
//# about Even hills and hollows without detail.
//# in at position
//# knob scale Scale 0.5 40 5
//# knob speed Changes 0 4 0.3
//# knob strength Strength 0 4 1.3
//# knob seed Seed 0 100 0 1
//# toggle loop Repeats 0
float soft(vec3 p, vec3 at, float scale, float speed, float strength, float seed, float loop) {
    float s = whole(scale, loop);
    return 0.5 + 0.5 * strength * pgrad(vec3((at.xy + 0.5) * s, at.z * s + time * speed + seed * 37.0), loop > 0.5 ? s : 0.0);
}

//# node ridges | Ridges | Noise
//# about Sharp crests, like mountains, veins or lightning.
//# in at position
//# knob scale Scale 0.5 40 4
//# knob detail Detail 1 8 5 1
//# knob sharp Sharpness 0.5 12 2
//# knob speed Changes 0 4 0.15
//# knob seed Seed 0 100 0 1
//# toggle loop Repeats 0
float ridges(vec3 p, vec3 at, float scale, float detail, float sharp, float speed, float seed, float loop) {
    float s = whole(scale, loop), per = loop > 0.5 ? s : 0.0, v = 0.0, a = 0.5, t = 0.0;
    vec3 q = vec3((at.xy + 0.5) * s, at.z * s + time * speed + seed * 37.0);
    for (int i = 0; i < int(detail + 0.5); i++) {
        v += a * pow(max(1.0 - abs(pgrad(q, per)) * 1.6, 0.0), sharp);
        t += a;
        a *= 0.5;
        q = q * 2.0 + vec3(0.0, 0.0, 11.3);
        per *= 2.0;
    }
    return v / t;
}

//# node cell | Cells | Noise
//# about Cracked ground, scales, bubbles, stained glass: space divided between scattered points.
//# in at position
//# knob scale Scale 0.5 40 6
//# knob jitter Disorder 0 1 1
//# knob speed Changes 0 4 0.2
//# knob border Border_width 0 0.4 0.06
//# knob seed Seed 0 100 0 1
//# toggle loop Repeats 0
//# out border_ number
//# out shade number
float cell(vec3 p, vec3 at, float scale, float jitter, float speed, float border, float seed, float loop, out float border_, out float shade) {
    float s = whole(scale, loop);
    vec4 c = pcells(vec3((at.xy + 0.5) * s, at.z * s + time * speed + seed * 37.0), loop > 0.5 ? s : 0.0, jitter);
    border_ = 1.0 - smoothstep(border * 0.6, border + 0.02, c.w);
    shade = c.z;
    return clamp(c.x, 0.0, 1.0);
}

//# node melt | Melted noise | Noise
//# about Noise bent by noise, twice. Marble, oil, smoke, gas planets.
//# in at position
//# knob scale Scale 0.5 20 3
//# knob bend Bend 0 6 2.4
//# knob speed Changes 0 2 0.12
//# knob detail Detail 1 7 4 1
//# knob seed Seed 0 100 0 1
float melt(vec3 p, vec3 at, float scale, float bend, float speed, float detail, float seed) {
    vec3 q = at * scale + vec3(seed * 13.0, 0.0, time * speed);
    int o = int(detail + 0.5);
    vec3 a = vec3(fbm(q, o), fbm(q + vec3(5.2, 1.3, 2.0), o), 0.0);
    vec3 b = vec3(fbm(q + a * bend + vec3(1.7, 9.2, 0.0), o), fbm(q + a * bend + vec3(8.3, 2.8, 0.0), o), 0.0);
    return clamp((fbm(q + b * bend, o) - 0.5) * 2.2 + 0.5, 0.0, 1.0);
}

//# node caustic | Light on water | Noise
//# about The bright net at the bottom of a pool.
//# in at position
//# knob scale Scale 0.5 20 4
//# knob speed Speed 0 4 0.8
//# knob sharp Sharpness 0.5 12 4
float caustic(vec3 p, vec3 at, float scale, float speed, float sharp) {
    vec3 q = vec3(at.xy * scale, at.z * scale);
    float a = pcells(q + vec3(0.0, 0.0, time * speed), 0.0, 1.0).x, b = pcells(q * 1.3 + vec3(3.0, 7.0, 9.0 - time * speed * 0.8), 0.0, 1.0).x;
    return pow(clamp(min(a, b) * 1.5, 0.0, 1.0), sharp) * 2.0;
}

//# node static_ | Static | Noise
//# about A new random number for every dot, many times a second.
//# knob dot_ Dot_size,_pixels 1 32 2 1
//# knob rate Changes_a_second 0 60 24 1
float static_(vec3 p, float dot_, float rate) { return rnd3(vec3(floor(p.xy / (px * dot_)), floor(time * rate))); }

//# node specks | Specks | Noise
//# about Scattered dots of different sizes: stars, dust, bubbles, freckles.
//# in at position
//# knob scale Scale 1 60 12
//# knob amount How_many 0 1 0.5
//# knob size Size 0.01 0.5 0.18
//# knob soft_ Softness 0 1 0.4
//# knob blink Twinkle 0 1 0.4
//# knob seed Seed 0 100 0 1
//# toggle loop Repeats 0
float specks(vec3 p, vec3 at, float scale, float amount, float size, float soft_, float blink, float seed, float loop) {
    float s = whole(scale, loop), v = 0.0;
    vec2 q = (at.xy + 0.5) * s, b = floor(q);
    for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) {
        vec2 c = b + vec2(float(x), float(y));
        vec3 r = rnd33(wrapped(vec3(c, seed + 3.0), loop > 0.5 ? s : 0.0));
        if (r.z > amount) continue;
        float z = size * (0.3 + 0.7 * rnd1(r.z * 991.0)), d = length(q - c - 0.5 - (r.xy - 0.5) * 0.8);
        v = max(v, (1.0 - smoothstep(z * (1.0 - soft_), z + px * s, d)) * (1.0 - blink * (0.5 + 0.5 * sin(time * (2.0 + 5.0 * r.x) + r.y * 40.0))));
    }
    return v;
}

//# node scratches | Scratches | Noise
//# about Thin lines in all directions, for wear and tear.
//# in at position
//# knob scale Scale 0.5 20 3
//# knob amount How_many 0 1 0.5
//# knob width Width 0.001 0.05 0.008
//# knob seed Seed 0 100 0 1
float scratches(vec3 p, vec3 at, float scale, float amount, float width, float seed) {
    float v = 0.0;
    for (int l = 0; l < 4; l++) {
        vec2 q = turn(at.xy, float(l) * 0.83 + seed) * scale + float(l) * 7.3, b = floor(q);
        for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) {
            vec2 c = b + vec2(float(x), float(y));
            vec3 r = rnd33(vec3(c, seed * 9.0 + float(l)));
            if (r.z > amount) continue;
            vec2 d = turn(q - c - r.xy, (rnd1(r.x * 777.0) - 0.5) * 1.6);
            d.y += d.x * d.x * (r.y - 0.5);
            float ln = 0.2 + 0.7 * r.y;
            v = max(v, (1.0 - smoothstep(0.0, width * scale * 0.5 + px * scale, abs(d.y))) * (1.0 - smoothstep(ln * 0.3, ln, abs(d.x))));
        }
    }
    return v;
}

// ---------------------------------------------------------------- shapes
//# node disc | Circle | Shapes
//# about A disc, or an oval.
//# in at position
//# knob size Size 0 1 0.3
//# knob squash Squash 0.2 5 1
float disc(vec3 p, vec3 at, float size, float squash) { vec2 q = at.xy * vec2(1.0, squash); float l = length(q); return (size - l) * (l < 1e-5 ? 1.0 : l / max(length(q * vec2(1.0, squash)), 1e-5)); }

//# node block | Rectangle | Shapes
//# about With corners as round as you like.
//# in at position
//# knob w Width 0 2 0.6
//# knob h Height 0 1 0.4
//# knob round_ Rounding 0 0.5 0.05
float block(vec3 p, vec3 at, float w, float h, float round_) {
    float r = min(round_, min(w, h) * 0.5);
    vec2 d = abs(at.xy) - vec2(w, h) * 0.5 + r;
    return r - length(max(d, 0.0)) - min(max(d.x, d.y), 0.0);
}

//# node star | Star and polygon | Shapes
//# about 3 corners and up; pull them in for a star.
//# in at position
//# knob n Corners 3 24 5 1
//# knob size Size 0.02 1 0.35
//# knob inner Pulled_in 0 0.95 0.5
//# knob turn_ Turn -3.1416 3.1416 0
//# knob spin Spin -4 4 0
float star(vec3 p, vec3 at, float n, float size, float inner, float turn_, float spin) {
    vec2 q = turn(at.xy, -turn_ - spin * time);
    float a = TAU / n, t = atan(q.x, q.y), k = abs(mod(t + a * 0.5, a) - a * 0.5);
    vec2 v = length(q) * vec2(sin(k), cos(k));
    vec2 tip = vec2(0.0, size), dent = size * (1.0 - inner) * mix(cos(a * 0.5), 1.0, 0.0) * vec2(sin(a * 0.5), cos(a * 0.5)) / mix(1.0, 1.0, inner);
    vec2 e = dent - tip, w = v - tip;
    float d = length(w - e * clamp(dot(w, e) / dot(e, e), 0.0, 1.0));
    return (e.x * w.y - e.y * w.x) < 0.0 ? d : -d;
}

//# node ring | Ring | Shapes
//# about A circle's line, whole or in part.
//# in at position
//# knob size Size 0 1 0.3
//# knob width Width 0.002 0.5 0.06
//# knob part_ How_much_of_it 0 1 1
//# knob spin Spin -6 6 0
float ring(vec3 p, vec3 at, float size, float width, float part_, float spin) {
    vec2 q = turn(at.xy, -spin * time);
    float a = part_ * 3.14159265, t = abs(atan(q.x, q.y));
    if (part_ > 0.999 || t < a) return width * 0.5 - abs(length(q) - size);
    return width * 0.5 - length(vec2(abs(q.x), q.y) - size * vec2(sin(a), cos(a)));
}

//# node stick | Line | Shapes
//# about From one point to another, with round ends.
//# in at position
//# knob x0 From,_across -1 1 -0.3
//# knob y0 From,_up -1 1 0
//# knob x1 To,_across -1 1 0.3
//# knob y1 To,_up -1 1 0
//# knob width Width 0.001 0.5 0.05
//# knob taper Pointed 0 1 0
float stick(vec3 p, vec3 at, float x0, float y0, float x1, float y1, float width, float taper) {
    vec2 a = vec2(x0, y0), e = vec2(x1, y1) - a, w = at.xy - a;
    float k = clamp(dot(w, e) / max(dot(e, e), 1e-6), 0.0, 1.0);
    return width * 0.5 * (1.0 - taper * k) - length(w - e * k);
}

//# node heart | Heart | Shapes
//# about It beats if you let it.
//# in at position
//# knob size Size 0.05 1 0.35
//# knob beat Beat 0 1 0
float heart(vec3 p, vec3 at, float size, float beat) {
    float s = size * (1.0 + beat * 0.12 * pow(0.5 + 0.5 * sin(time * 7.0), 6.0));
    vec2 q = at.xy / s;
    q.x = abs(q.x);
    q.y += 0.75;
    float d;
    if (q.y + q.x > 1.0) d = length(q - vec2(0.25, 0.75)) - 0.35355339;
    else d = sqrt(min(dot(q - vec2(0.0, 1.0), q - vec2(0.0, 1.0)), dot(q - 0.5 * max(q.x + q.y, 0.0), q - 0.5 * max(q.x + q.y, 0.0)))) * sign(q.x - q.y);
    return -d * s;
}

//# node gear | Gear | Shapes
//# about A wheel with teeth.
//# in at position
//# knob n Teeth 4 40 10 1
//# knob size Size 0.05 1 0.36
//# knob depth Tooth_height 0 0.3 0.07
//# knob hole Hole 0 0.9 0.35
//# knob spin Spin -6 6 0.5
float gear(vec3 p, vec3 at, float n, float size, float depth, float hole, float spin) {
    vec2 q = turn(at.xy, -spin * time);
    float l = length(q), a = TAU / n, t = abs(mod(atan(q.y, q.x), a) - a * 0.5) * l, w = size * a * 0.25;
    float body = size - depth - l, tooth = min(w - t + (size - l) * 0.35, size - l);
    return min(max(body, tooth), l - size * hole);
}

//# node drop_ | Drop | Shapes
//# about A tear, a flame, a petal.
//# in at position
//# knob size Size 0.05 1 0.25
//# knob long_ Length 0 3 1.4
float drop_(vec3 p, vec3 at, float size, float long_) {
    vec2 q = vec2(abs(at.x), at.y + size * 0.4);
    float h = max(size * long_, 1e-4), b = size / (h + size), a = sqrt(max(1.0 - b * b, 1e-6)), k = dot(q, vec2(-b, a));
    if (k < 0.0) return size - length(q);
    if (k > a * (h + size)) return -length(q - vec2(0.0, h + size));
    return size - dot(q, vec2(a, b));
}

//# node ball | Ball | Solid shapes
//# about A sphere. Plug it into "Look at it".
//# in at position
//# knob size Size 0 2 0.6
float ball(vec3 p, vec3 at, float size) { return size - length(at); }

//# node cube | Cube | Solid shapes
//# about A box with soft edges.
//# in at position
//# knob w Width 0 3 0.9
//# knob h Height 0 3 0.9
//# knob d Depth 0 3 0.9
//# knob round_ Rounding 0 0.5 0.06
float cube(vec3 p, vec3 at, float w, float h, float d, float round_) {
    vec3 q = abs(at) - vec3(w, h, d) * 0.5 + round_;
    return round_ - length(max(q, 0.0)) - min(max(q.x, max(q.y, q.z)), 0.0);
}

//# node donut | Donut | Solid shapes
//# about A ring with some body.
//# in at position
//# knob size Size 0 2 0.6
//# knob thick Thickness 0 1 0.22
float donut(vec3 p, vec3 at, float size, float thick) { return thick - length(vec2(length(at.xz) - size, at.y)); }

//# node pillar | Pillar | Solid shapes
//# about A cylinder that can narrow toward the top.
//# in at position
//# knob size Radius 0 2 0.35
//# knob tall Height 0 4 1.4
//# knob narrow Narrows 0 1 0
float pillar(vec3 p, vec3 at, float size, float tall, float narrow) {
    float k = clamp(at.y / max(tall, 1e-3) + 0.5, 0.0, 1.0);
    vec2 d = vec2(length(at.xz) - size * (1.0 - narrow * k), abs(at.y) - tall * 0.5);
    return -(length(max(d, 0.0)) + min(max(d.x, d.y), 0.0)) * (1.0 - 0.3 * narrow);
}

//# node foam | Endless lattice | Solid shapes
//# about A gyroid: one smooth wall that goes on for ever, everywhere.
//# in at position
//# knob scale Scale 0.5 20 6
//# knob thick Thickness 0 1.5 0.3
float foam(vec3 p, vec3 at, float scale, float thick) {
    vec3 q = at * scale + vec3(0.0, 0.0, time * 0.3);
    return (thick - abs(dot(sin(q), cos(q.yzx)))) / scale * 0.6;
}

//# node floor_ | Floor | Solid shapes
//# about Everything below a height, with hills if you plug some in.
//# in hills number 0
//# in at position
//# knob y Height -2 2 -0.6
//# knob strength Hills 0 2 0.3
float floor_(vec3 p, float hills, vec3 at, float y, float strength) { return (y + hills * strength - at.y) * (strength > 0.01 ? 0.7 : 1.0); }

//# node join | Join shapes | Shapes
//# about Together, cut out, or only where both are, with soft seams.
//# in a number -1
//# in b number -1
//# choice how How together|a_without_b|both|only_one 0
//# knob soft_ Soft_seam 0 0.5 0.05
float join(vec3 p, float a, float b, float how, float soft_) {
    if (how < 0.5) return smax(a, b, soft_);
    if (how < 1.5) return smin(a, -b, soft_);
    if (how < 2.5) return smin(a, b, soft_);
    return smin(smax(a, b, soft_), -smin(a, b, soft_), soft_);
}

//# node edit | Grow or hollow | Shapes
//# about Makes a shape fatter or thinner, turns it into an outline, or roughens its edge.
//# in shape number -1
//# in by number 0
//# knob grow Grow -0.3 0.3 0
//# knob shell Outline_width 0 0.3 0
//# knob strength How_much_"by" -1 1 0.1
float edit(vec3 p, float shape, float by, float grow, float shell, float strength) {
    float d = shape + grow + by * strength;
    return shell > 0.0005 ? shell * 0.5 - abs(d) : d;
}

//# node morph | Turn into | Shapes
//# about One shape becomes another.
//# in a number -1
//# in b number -1
//# in k number 0.5
float morph(vec3 p, float a, float b, float k) { return mix(a, b, clamp(k, 0.0, 1.0)); }

//# node fill | Fill a shape | Shapes
//# about Makes a shape visible: color inside, a line around, a shine outside.
//# in shape number -1
//# in inside color 1 0.55 0.2 1
//# color line_ Line 1 0.95 0.8
//# knob width Line_width 0 0.2 0
//# knob soft_ Soft_edge 0 0.3 0
//# color glow Shine 1 0.4 0.1
//# knob far_ Shine_reaches 0 0.6 0
vec4 fill(vec3 p, float shape, vec4 inside, vec3 line_, float width, float soft_, vec3 glow, float far_) {
    float e = max(px, soft_), a = smoothstep(-e * 0.5, e * 0.5, shape), l = width > 0.0005 ? smoothstep(-px, px, width - shape) * a : 0.0;
    vec4 c = mix(inside * a, vec4(line_, 1.0) * a, l);
    if (far_ > 0.0005) c += vec4(glow, 0.0) * exp(min(shape, 0.0) / far_ * 3.0) * (1.0 - a);
    return c;
}

//# node mask | Inside or outside | Shapes
//# about 1 inside a shape, 0 outside.
//# in shape number -1
//# knob soft_ Soft_edge 0 0.5 0
//# toggle flip Other_way_round 0
float mask(vec3 p, float shape, float soft_, float flip) { float e = max(px, soft_), a = smoothstep(-e * 0.5, e * 0.5, shape); return flip > 0.5 ? 1.0 - a : a; }

//# node look | Look at it | Solid shapes
//# about Draws solid shapes from the camera, with light and shadow.
//# use screen
//# in shape field.number -1
//# in color field.color 0.8 0.5 0.3 1
//# in behind color 0 0 0 0
//# knob shine Shine 0 1 0.4
//# knob rim Rim_light 0 2 0.4
//# color shade Shadow_color 0.12 0.14 0.25
//# knob steps Care 16 160 80 1
//# knob reach How_far 2 60 14
//# toggle shadow Shadows 1
vec4 look(vec3 p, vec4 behind, float shine, float rim, vec3 shade, float steps, float reach, float shadow) {
    vec3 o = camPos, d = rayDir(p.xy);
    float t = 0.0, h = 0.0;
    bool hit = false;
    for (int i = 0; i < int(steps); i++) {
        h = -shape(o + d * t);
        if (h < 0.0008 * (1.0 + t)) { hit = true; break; }
        t += h * 0.9;
        if (t > reach) break;
    }
    if (!hit) return behind;
    vec3 q = o + d * t;
    vec2 e = vec2(0.0015, 0.0);
    float c = shape(q);
    vec3 n = normalize(vec3(c - shape(q + e.xyy), c - shape(q + e.yxy), c - shape(q + e.yyx)) + 1e-9);
    float sh = 1.0;
    if (shadow > 0.5) {
        float s = 0.03;
        for (int i = 0; i < 28; i++) {
            h = -shape(q + n * 0.01 + sunDir * s);
            sh = min(sh, 9.0 * h / s);
            s += clamp(h, 0.02, 0.3);
            if (sh < 0.01 || s > 5.0) break;
        }
        sh = clamp(sh, 0.0, 1.0);
    }
    float ao = clamp(0.5 + 0.5 * -shape(q + n * 0.12) / 0.12, 0.0, 1.0), l = max(dot(n, sunDir), 0.0) * sh;
    vec4 k = color(q);
    vec3 r = k.rgb * (shade * (0.6 + 0.4 * n.y) * ao * 1.6 + vec3(1.05, 1.0, 0.9) * l);
    r += shine * pow(max(dot(n, normalize(sunDir - d)), 0.0), 60.0) * sh + rim * pow(1.0 - max(dot(n, -d), 0.0), 4.0) * mix(shade * 2.0, k.rgb, 0.5);
    return over(vec4(r, 1.0) * k.a, behind);
}

//# node cloud_ | Cloud in space | Solid shapes
//# about Smoke, mist or fire with depth: any number is taken for how thick the air is.
//# use screen
//# in thick field.number 0
//# in color field.color 0.9 0.9 0.95 1
//# in behind color 0 0 0 0
//# knob dense Thickness 0 40 8
//# knob cut Leave_out_below 0 1 0.45
//# knob size Size_of_the_space 0.2 4 1.2
//# knob glow Shines_by_itself 0 4 0
//# color shade Shadow_color 0.2 0.22 0.35
//# knob steps Care 12 96 48 1
vec4 cloud_(vec3 p, vec4 behind, float dense, float cut, float size, float glow, vec3 shade, float steps) {
    vec3 o = camPos, d = rayDir(p.xy);
    float b = dot(o, d), q = b * b - dot(o, o) + size * size;
    if (q < 0.0) return behind;
    q = sqrt(q);
    float t = max(-b - q, 0.0), end = -b + q, dt = (end - t) / steps, a = 0.0;
    vec3 c = vec3(0.0);
    t += dt * rnd2(floor(p.xy / px) + 0.5);
    for (int i = 0; i < int(steps); i++) {
        vec3 s = o + d * t;
        float edge = smoothstep(1.0, 0.55, length(s) / size), v = max(thick(s) * edge - cut, 0.0) * dense;
        if (v > 0.001) {
            float l = clamp((max(thick(s) * edge - cut, 0.0) - max(thick(s + sunDir * 0.12) * edge - cut, 0.0)) * 5.0 + 0.45, 0.0, 1.0), k = 1.0 - exp(-v * dt * 6.0);
            vec4 m = color(s);
            c += (1.0 - a) * k * m.rgb * mix(mix(shade, vec3(1.0), l), vec3(1.0 + glow), min(glow, 1.0));
            a += (1.0 - a) * k;
            if (a > 0.98) break;
        }
        t += dt;
    }
    return vec4(c, a) + behind * (1.0 - a);
}

// ---------------------------------------------------------------- patterns
//# node checker | Checkerboard | Pattern
//# about Two colors in turn, in all three directions on solid things.
//# in at position
//# in a color 0.9 0.88 0.8 1
//# in b color 0.12 0.13 0.16 1
//# knob scale Scale 1 60 8
vec4 checker(vec3 p, vec3 at, vec4 a, vec4 b, float scale) { vec3 q = floor(at * scale + vec3(0.0, 0.0, 0.001)); return mod(q.x + q.y + q.z, 2.0) < 0.5 ? a : b; }

//# node stripes | Stripes | Pattern
//# about Straight lines, hard or soft, moving if you like.
//# in at position
//# knob n How_many 1 100 10
//# knob width Width 0 1 0.5
//# knob soft_ Softness 0 1 0.05
//# knob turn_ Turn -3.1416 3.1416 0.7854
//# knob speed Speed -5 5 0
float stripes(vec3 p, vec3 at, float n, float width, float soft_, float turn_, float speed) {
    float x = abs(fract(turn(at.xy, -turn_).x * n - time * speed) - 0.5) * 2.0, e = max(soft_, px * n * 2.0);
    return 1.0 - smoothstep(width - e * 0.5, width + e * 0.5, x);
}

//# node lines_ | Grid | Pattern
//# about Thin lines both ways.
//# in at position
//# knob scale Scale 1 60 10
//# knob width Width 0.005 0.5 0.05
//# knob glow Glow 0 1 0
float lines_(vec3 p, vec3 at, float scale, float width, float glow) {
    vec2 q = abs(fract(at.xy * scale + 0.5) - 0.5);
    float d = min(q.x, q.y), l = 1.0 - smoothstep(width * 0.5 - px * scale * 0.5, width * 0.5 + px * scale, d);
    return max(l, glow * exp(-d * 9.0));
}

//# node bricks | Bricks | Pattern
//# about Rows set off against each other. Gives a number for every brick too.
//# in at position
//# knob scale Rows 1 40 6
//# knob long_ Length 0.5 6 2.2
//# knob gap Gap 0 0.4 0.08
//# knob round_ Rounding 0 0.5 0.1
//# out each_ number
float bricks(vec3 p, vec3 at, float scale, float long_, float gap, float round_, out float each_) {
    vec2 q = at.xy * scale + 0.5;
    float r = floor(q.y);
    q.x = q.x / long_ + 0.5 * mod(r, 2.0);
    vec2 c = vec2(floor(q.x), r), f = (fract(q) - 0.5) * vec2(long_, 1.0), d = abs(f) - vec2(long_, 1.0) * 0.5 + gap * 0.5 + round_ * 0.5;
    each_ = rnd2(c);
    float s = round_ * 0.5 - length(max(d, 0.0)) - min(max(d.x, d.y), 0.0);
    return smoothstep(0.0, max(0.06, px * scale), s);
}

//# node hexes | Honeycomb | Pattern
//# about Six-sided cells. Gives a number for every cell too.
//# in at position
//# knob scale Scale 1 60 9
//# knob gap Gap 0 0.4 0.08
//# out each_ number
//# out middle number
float hexes(vec3 p, vec3 at, float scale, float gap, out float each_, out float middle) {
    vec2 q = at.xy * scale, r = vec2(1.0, 1.7320508), a = mod(q, r) - r * 0.5, b = mod(q + r * 0.5, r) - r * 0.5, g = dot(a, a) < dot(b, b) ? a : b;
    vec2 k = abs(g);
    float e = 0.5 - max(k.x, dot(k, vec2(0.5, 0.8660254)));
    each_ = rnd2(floor((q - g) * 2.0 + 0.5));
    middle = 1.0 - length(g) * 2.0;
    return smoothstep(gap * 0.5, gap * 0.5 + max(0.03, px * scale), e);
}

//# node dots | Dots | Pattern
//# about Rows of dots; plug something into "size" and it is a halftone.
//# in size number 0.5
//# in at position
//# knob scale Scale 1 120 14
//# knob turn_ Turn -1.5708 1.5708 0.4
//# knob soft_ Softness 0 1 0.1
float dots(vec3 p, float size, vec3 at, float scale, float turn_, float soft_) {
    vec2 q = turn(at.xy, turn_) * scale;
    float d = length(fract(q) - 0.5), r = sqrt(clamp(size, 0.0, 1.0)) * 0.7, e = max(soft_ * 0.4, px * scale);
    return 1.0 - smoothstep(r - e, r + e, d);
}

//# node weave | Weave | Pattern
//# about Threads over and under each other.
//# in at position
//# knob scale Scale 2 80 16
//# knob gap Gap 0 0.5 0.12
//# out which number
float weave(vec3 p, vec3 at, float scale, float gap, out float which) {
    vec2 q = at.xy * scale, c = floor(q), f = fract(q) - 0.5;
    bool up = mod(c.x + c.y, 2.0) < 0.5;
    float a = up ? f.x : f.y, l = up ? f.y : f.x;
    which = up ? 1.0 : 0.0;
    float w = 1.0 - smoothstep(0.5 - gap, 0.5 - gap * 0.5, abs(a));
    return w * (0.45 + 0.55 * cos(l * 3.14159265)) * (0.7 + 0.3 * cos(a * 3.0));
}

//# node spiral | Spiral | Pattern
//# about Arms winding out from the middle.
//# in at position
//# knob arms Arms 1 16 3 1
//# knob tight Winding -40 40 14
//# knob speed Speed -10 10 2
//# knob soft_ Softness 0.01 1 0.6
float spiral(vec3 p, vec3 at, float arms, float tight, float speed, float soft_) {
    float v = 0.5 + 0.5 * sin(atan(at.y, at.x) * arms + length(at.xy) * tight - time * speed);
    return smoothstep(0.5 - soft_ * 0.5, 0.5 + soft_ * 0.5, v);
}

//# node rays_ | Rays | Pattern
//# about Beams from the middle.
//# in at position
//# knob n How_many 2 60 14 1
//# knob uneven Uneven 0 1 0.6
//# knob speed Speed -3 3 0.2
//# knob sharp Sharpness 0.3 12 2
float rays_(vec3 p, vec3 at, float n, float uneven, float speed, float sharp) {
    float a = atan(at.y, at.x) / TAU, q = a * n + time * speed, even = 0.5 + 0.5 * cos(q * TAU), rough_ = pnoise(vec3(mod(a * n, n), time * speed, 3.0), n);
    return pow(clamp(mix(even, rough_ * 1.3, uneven), 0.0, 1.0), sharp);
}

//# node truchet | Winding paths | Pattern
//# about Quarter circles turned at random: pipes, labyrinths, circuits.
//# in at position
//# knob scale Scale 1 40 7
//# knob width Width 0.02 0.9 0.25
//# knob seed Seed 0 100 0 1
//# out along number
float truchet(vec3 p, vec3 at, float scale, float width, float seed, out float along) {
    vec2 q = at.xy * scale, c = floor(q), f = fract(q) - 0.5;
    if (rnd3(vec3(c, seed)) > 0.5) f.x = -f.x;
    vec2 g = f.x + f.y > 0.0 ? 0.5 - f : f + 0.5;
    float d = abs(length(g) - 0.5);
    along = fract(atan(g.y, g.x) / 1.5707963);
    return 1.0 - smoothstep(width * 0.5 - px * scale, width * 0.5 + px * scale, d);
}

//# node fade_ | Gradient | Pattern
//# about From one color to another, straight, round or turning.
//# in at position
//# in a color 0.05 0.05 0.15 1
//# in b color 1 0.6 0.3 1
//# choice how How straight|round|turning|mirrored 0
//# knob turn_ Turn -3.1416 3.1416 1.5708
//# knob size Size 0.05 4 1
//# knob shift Shift -1 1 0
//# knob curve Curve 0.2 5 1
vec4 fade_(vec3 p, vec3 at, vec4 a, vec4 b, float how, float turn_, float size, float shift, float curve) {
    vec2 q = turn(at.xy, -turn_);
    float k = how < 0.5 ? q.x / size + 0.5 : how < 1.5 ? length(q) * 2.0 / size : how < 2.5 ? fract(atan(q.y, q.x) / TAU + 0.5) : abs(q.x) * 2.0 / size;
    return mix(a, b, pow(clamp(k + shift, 0.0, 1.0), curve));
}

//# node tunnel | Tunnel | Pattern
//# about Gives a place inside an endless tube. Plug it into "at" of a pattern.
//# knob speed Speed -4 4 0.6
//# knob twist Twist -4 4 0.3
//# knob n Around 1 12 3 1
vec3 tunnel(vec3 p, float speed, float twist, float n) { float r = length(p.xy) + 1e-4, z = 0.35 / r; return vec3((atan(p.y, p.x) / TAU + twist * z * 0.2) * n, z + time * speed, 0.0); }

//# node flatland | Floor to the horizon | Pattern
//# about Gives a place on a floor that goes on for ever. Plug it into "at" of a pattern.
//# knob high Height 0.05 2 0.3
//# knob speed Speed -4 4 0.5
//# knob horizon Horizon -0.5 0.5 0.05
vec3 flatland(vec3 p, float high, float speed, float horizon) { float z = high / max(abs(p.y - horizon), 0.002); return vec3(p.x * z, z + time * speed, 0.0); }

// ---------------------------------------------------------------- warps
//# node move | Move, turn, size | Warp
//# about Puts what is plugged in somewhere else, bigger, smaller or turned.
//# in from field.color
//# knob x Right -2 2 0
//# knob y Up -2 2 0
//# knob size Size 0.05 8 1
//# knob wide Stretch 0.1 8 1
//# knob turn_ Turn -3.1416 3.1416 0
//# knob spin Spin -6 6 0
//# knob sx Moves_right -3 3 0
//# knob sy Moves_up -3 3 0
vec4 move(vec3 p, float x, float y, float size, float wide, float turn_, float spin, float sx, float sy) {
    vec2 q = turn(p.xy - vec2(x, y), -turn_ - spin * time) / size;
    return from(vec3(q.x / wide - sx * time, q.y - sy * time, p.z / size));
}

//# node wobble | Wobble | Warp
//# about Bends everything with noise: water, heat, dreams, melted things.
//# in from field.color
//# in strength number 1
//# knob amount How_much 0 1 0.08
//# knob scale Scale 0.5 30 4
//# knob speed Speed 0 5 0.6
//# knob detail Detail 1 5 2 1
//# knob rise Rises -4 4 0
vec4 wobble(vec3 p, float strength, float amount, float scale, float speed, float detail, float rise) {
    vec3 q = vec3(p.xy * scale - vec2(0.0, rise * time), p.z * scale + time * speed);
    int o = int(detail + 0.5);
    vec3 d = vec3(fbm(q, o), fbm(q + vec3(31.7, 11.1, 5.0), o), 0.5) - 0.5;
    return from(p + d * 2.0 * amount * strength);
}

//# node swirl | Swirl | Warp
//# about Winds the middle up like a whirlpool.
//# in from field.color
//# knob amount How_much -12 12 3
//# knob size Size 0.05 3 0.5
//# knob speed Speed -6 6 0
vec4 swirl(vec3 p, float amount, float size, float speed) { float k = max(1.0 - length(p.xy) / size, 0.0); return from(vec3(turn(p.xy, amount * k * k + speed * time * k), p.z)); }

//# node ripple | Ripples | Warp
//# about Rings running out from the middle.
//# in from field.color
//# knob amount How_much 0 0.3 0.03
//# knob waves Waves 1 80 24
//# knob speed Speed -20 20 6
//# knob fade Fades 0 10 2
vec4 ripple(vec3 p, float amount, float waves, float speed, float fade) { float r = length(p.xy) + 1e-5; return from(vec3(p.xy + p.xy / r * sin(r * waves - time * speed) * amount * exp(-r * fade), p.z)); }

//# node shock | Shockwave | Warp
//# about One ring of bent light that races outward.
//# in from field.color
//# in when number -1
//# knob amount How_much 0 0.5 0.12
//# knob width Width 0.01 0.5 0.12
//# knob reach Reaches 0.2 3 1.1
//# knob every Every,_seconds 0.2 10 1.6
//# toggle show Bright_edge 1
vec4 shock(vec3 p, float when, float amount, float width, float reach, float every, float show) {
    float k = when >= 0.0 ? when : fract(time / every), r = length(p.xy) + 1e-5, x = (r - k * reach) / width, w = exp(-x * x * 4.0) * (1.0 - k);
    vec4 c = from(vec3(p.xy - p.xy / r * x * w * amount * 2.0, p.z));
    return c + vec4(vec3(0.8, 0.9, 1.0) * w * w * 0.35 * show, 0.0);
}

//# node bulge | Lens | Warp
//# about Makes the middle bigger, or smaller.
//# in from field.color
//# knob amount How_much -1 1 0.5
//# knob size Size 0.05 2 0.45
//# knob x Right -1 1 0
//# knob y Up -1 1 0
vec4 bulge(vec3 p, float amount, float size, float x, float y) {
    vec2 q = p.xy - vec2(x, y);
    float k = clamp(1.0 - length(q) / size, 0.0, 1.0);
    k = k * k * (3.0 - 2.0 * k);
    return from(vec3(q * (1.0 - amount * k * 0.85) + vec2(x, y), p.z));
}

//# node kaleido | Kaleidoscope | Warp
//# about Mirrors a slice all the way round.
//# in from field.color
//# knob n Slices 2 32 6 1
//# knob spin Spin -3 3 0.1
//# knob x Look_right -1 1 0.2
//# knob y Look_up -1 1 0.1
vec4 kaleido(vec3 p, float n, float spin, float x, float y) {
    float a = TAU / n, t = abs(mod(atan(p.y, p.x) + a * 0.5, a) - a * 0.5);
    return from(vec3(turn(length(p.xy) * vec2(cos(t), sin(t)), spin * time) + vec2(x, y), p.z));
}

//# node again | Repeat | Warp
//# about Lays copies side by side, each a little different if you like.
//# in from field.color
//# knob n How_many 1 40 3
//# knob turn_ Turned_at_random 0 1 0
//# knob size Sizes_at_random 0 1 0
//# knob off Shift_rows 0 1 0
//# toggle flip Mirrored 0
vec4 again(vec3 p, float n, float turn_, float size, float off, float flip) {
    vec2 q = p.xy * n + 0.5;
    q.x += off * mod(floor(q.y), 2.0);
    vec2 c = floor(q), f = fract(q) - 0.5;
    if (flip > 0.5) f *= 1.0 - 2.0 * mod(c, 2.0);
    vec2 r = rnd22(c);
    return from(vec3(turn(f, (r.x - 0.5) * TAU * turn_) / (1.0 - size * r.y * 0.8), p.z));
}

//# node around | Copies in a ring | Warp
//# about The same thing several times around the middle.
//# in from field.color
//# knob n How_many 1 48 8 1
//# knob size Ring_size 0 1 0.3
//# knob scale Size_of_each 0.02 2 0.3
//# knob spin Spin -4 4 0.2
//# toggle face Turned_outward 1
vec4 around(vec3 p, float n, float size, float scale, float spin, float face) {
    float a = TAU / n, t = atan(p.x, p.y) - spin * time, i = floor(t / a + 0.5), b = i * a + spin * time;
    vec2 q = p.xy - size * vec2(sin(b), cos(b));
    if (face > 0.5) q = turn(q, b);
    return from(vec3(q / scale, p.z));
}

//# node polar | Wrap around | Warp
//# about Bends a straight strip into a circle: across becomes around, up becomes out.
//# in from field.color
//# knob n Times_around 1 16 2 1
//# knob size Ring_size -0.5 1 0.3
//# knob tall Height 0.2 6 1.5
//# knob spin Spin -4 4 0
vec4 polar(vec3 p, float n, float size, float tall, float spin) { return from(vec3((atan(p.x, p.y) / TAU + spin * time * 0.1) * n, (length(p.xy) - size) * tall, p.z)); }

//# node blocky | Big pixels | Warp
//# about Fewer, bigger dots.
//# in from field.color
//# knob n Pixels_high 4 400 64 1
vec4 blocky(vec3 p, float n) { return from(vec3((floor(p.xy * n) + 0.5) / n, p.z)); }

//# node push | Push by a height | Warp
//# about Moves a picture down the slopes of another: glass, water, embossing.
//# in from field.color
//# in height field.number 0
//# knob amount How_much -0.5 0.5 0.06
//# knob fine Fineness 0.001 0.05 0.008
//# knob shine Shine 0 1 0
vec4 push(vec3 p, float amount, float fine, float shine) {
    float h = height(p);
    vec2 g = vec2(height(p + vec3(fine, 0.0, 0.0)) - h, height(p + vec3(0.0, fine, 0.0)) - h) / fine;
    vec4 c = from(vec3(p.xy + g * amount * 0.2, p.z));
    return c + vec4(vec3(pow(max(dot(normalize(vec3(-g * 0.25, 1.0)), normalize(vec3(-0.4, 0.6, 0.75))), 0.0), 40.0) * shine), 0.0);
}

//# node river | Flow | Warp
//# about Carries a pattern along without it ever running out: lava, clouds, slime.
//# in from field.color
//# in along field.number 0
//# knob amount How_far 0 1 0.2
//# knob speed Speed 0 3 0.4
//# knob x Drift_right -2 2 0
//# knob y Drift_up -2 2 0
vec4 river(vec3 p, float amount, float speed, float x, float y) {
    float e = 0.01, h = along(p);
    vec2 g = vec2(along(p + vec3(e, 0.0, 0.0)) - h, along(p + vec3(0.0, e, 0.0)) - h) / e, v = vec2(g.y, -g.x) * 0.3 + vec2(x, y);
    float a = fract(time * speed), b = fract(time * speed + 0.5);
    vec4 u = from(vec3(p.xy - v * amount * (a - 0.5), p.z)), w = from(vec3(p.xy - v * amount * (b - 0.5) + 0.37, p.z));
    return mix(u, w, abs(a * 2.0 - 1.0));
}

//# node twist | Twist | Warp
//# about Turns solid things around their upright axis, or bends flat ones.
//# in from field.color
//# knob amount How_much -10 10 2
//# knob speed Speed -4 4 0
vec4 twist(vec3 p, float amount, float speed) { vec2 q = turn(p.xz, p.y * amount + time * speed); return from(vec3(q.x, p.y, q.y)); }

//# node spin3 | Turn in space | Warp
//# about Turns solid shapes slowly or by hand.
//# in from field.color
//# knob ax Tip -3.1416 3.1416 0.4
//# knob ay Around -3.1416 3.1416 0
//# knob speed Speed -4 4 0.5
vec4 spin3(vec3 p, float ax, float ay, float speed) {
    vec2 a = turn(p.xz, ay + time * speed), b = turn(vec2(p.y, a.y), ax);
    return from(vec3(a.x, b.x, b.y));
}

//# node again3 | Repeat in space | Warp
//# about Copies of a solid shape in all directions, or a few of them.
//# in from field.color
//# knob gap Distance 0.3 8 1.6
//# knob n How_far_each_way 0 20 2 1
vec4 again3(vec3 p, float gap, float n) { return from(p - gap * clamp(floor(p / gap + 0.5), vec3(-n), vec3(n))); }

// ---------------------------------------------------------------- color
//# node ramp | Color by number | Color
//# about 0 gets the first color, 1 the last. Fire, ice, heat maps, sunsets.
//# in v number 0.5
//# color a First 0.02 0.01 0.06
//# color b Second 0.6 0.08 0.1
//# color c Third 1 0.5 0.08
//# color d Last 1 0.96 0.75
//# knob m1 Second_at 0 1 0.35
//# knob m2 Third_at 0 1 0.7
//# toggle hard Hard_steps 0
//# toggle clear See_through_where_dark 0
vec4 ramp(vec3 p, float v, vec3 a, vec3 b, vec3 c, vec3 d, float m1, float m2, float hard, float clear) {
    float k = clamp(v, 0.0, 1.0), n = max(m2, m1 + 0.001);
    vec3 r;
    if (hard > 0.5) r = k < m1 * 0.5 ? a : k < (m1 + n) * 0.5 ? b : k < (n + 1.0) * 0.5 ? c : d;
    else r = k < m1 ? mix(a, b, k / max(m1, 0.001)) : k < n ? mix(b, c, (k - m1) / (n - m1)) : mix(c, d, (k - n) / max(1.0 - n, 0.001));
    return clear > 0.5 ? lay(r, smoothstep(0.0, max(m1, 0.02), k)) : vec4(r, 1.0);
}

//# node rainbow | Endless colors | Color
//# about Runs through a circle of colors for as long as the number grows.
//# in v number 0.5
//# color mid Middle 0.5 0.5 0.5
//# color range Range 0.5 0.5 0.5
//# color phase Order 0 0.33 0.67
//# knob n Rounds 0 10 1
//# knob speed Speed -3 3 0.1
vec4 rainbow(vec3 p, float v, vec3 mid, vec3 range, vec3 phase, float n, float speed) { return vec4(mid + range * cos(TAU * (v * n + time * speed + phase)), 1.0); }

//# node hot | Glowing hot | Color
//# about From black over red and yellow to white, like iron or fire.
//# in v number 0.5
//# knob gain Heat 0 4 1
//# toggle clear See_through_where_dark 1
vec4 hot(vec3 p, float v, float gain, float clear) { vec3 c = heat(max(v * gain, 0.0)); return vec4(c, clear > 0.5 ? clamp(max(c.r, max(c.g, c.b)), 0.0, 1.0) : 1.0); }

//# node adjust | Adjust | Color
//# about Hue, saturation, brightness, contrast.
//# in color color 0.5 0.5 0.5 1
//# knob hue Hue -0.5 0.5 0
//# knob sat Saturation 0 3 1
//# knob bright Brightness 0 4 1
//# knob contrast Contrast 0 4 1
//# knob gamma Midtones 0.2 4 1
//# color tint Tint 1 1 1
vec4 adjust(vec3 p, vec4 color, float hue, float sat, float bright, float contrast, float gamma, vec3 tint) {
    float a = max(color.a, 1e-4);
    vec3 c = color.rgb / (color.a > 0.0 ? a : 1.0);
    if (abs(hue) > 0.0005) { vec3 h = rgb2hsv(max(c, 0.0)); c = hsv(h.x + hue, h.y, h.z); }
    c = mix(vec3(luma(c)), c, sat) * tint * bright;
    c = pow(max((c - 0.5) * contrast + 0.5, 0.0), vec3(1.0 / gamma));
    return vec4(c * (color.a > 0.0 ? color.a : 1.0), color.a);
}

//# node steps_ | Fewer colors | Color
//# about Rounds colors to a few steps, with a pattern of dots in between if you like.
//# in color color 0.5 0.5 0.5 1
//# knob n Steps 2 32 5 1
//# knob dither Dots_between 0 1 1
//# knob size Dot_size,_pixels 1 8 2 1
vec4 steps_(vec3 p, vec4 color, float n, float dither, float size) {
    ivec2 q = ivec2(floor(p.xy / (px * size) + 4096.0));
    int v = 0;
    for (int i = 0; i < 3; i++) { int x = (q.x >> i) & 1, y = (q.y >> i) & 1; v = v * 4 + 2 * (x ^ y) + y; }
    float t = mix(0.5, (float(v) + 0.5) / 64.0, dither);
    return vec4(min(floor(color.rgb * (n - 1.0) + t) / (n - 1.0), vec3(1.0)), color.a);
}

//# node invert | Turn around | Color
//# about Black becomes white, white becomes black.
//# in color color 0 0 0 1
vec4 invert(vec3 p, vec4 color) { return vec4(color.a - color.rgb, color.a); }

//# node alpha | How solid | Color
//# about Takes out how see-through a color is, as a number.
//# in color color 0 0 0 1
float alpha(vec3 p, vec4 color) { return color.a; }

//# node channel | One channel | Color
//# about Red, green, blue, hue, saturation or brightness by itself.
//# in color color 0 0 0 1
//# choice which Which red|green|blue|hue|saturation|brightness 0
float channel(vec3 p, vec4 color, float which) {
    if (which < 0.5) return color.r;
    if (which < 1.5) return color.g;
    if (which < 2.5) return color.b;
    vec3 h = rgb2hsv(max(color.rgb, 0.0));
    return which < 3.5 ? h.x : which < 4.5 ? h.y : h.z;
}

//# node build_ | Color from numbers | Color
//# about Red, green and blue out of three numbers, or hue, saturation and brightness.
//# in x number 0.5
//# in y number 0.5
//# in z number 0.5
//# in a number 1
//# choice how Numbers_are red_green_blue|hue_saturation_brightness 0
vec4 build_(vec3 p, float x, float y, float z, float a, float how) { return lay(how < 0.5 ? vec3(x, y, z) : hsv(x, y, z), a); }

// ---------------------------------------------------------------- numbers
//# node maths | Calculate | Numbers
//# about Two numbers in, one out.
//# in a number 0.5
//# in b number 0.5
//# choice how How a_+_b|a_-_b|a_x_b|a_:_b|smaller|bigger|a_to_the_b|difference|rest|average|b_-_a 2
float maths(vec3 p, float a, float b, float how) {
    if (how < 0.5) return a + b;
    if (how < 1.5) return a - b;
    if (how < 2.5) return a * b;
    if (how < 3.5) return a / (abs(b) < 1e-5 ? 1e-5 : b);
    if (how < 4.5) return min(a, b);
    if (how < 5.5) return max(a, b);
    if (how < 6.5) return pow(max(a, 0.0), b);
    if (how < 7.5) return abs(a - b);
    if (how < 8.5) return mod(a, abs(b) < 1e-5 ? 1e-5 : b);
    if (how < 9.5) return (a + b) * 0.5;
    return b - a;
}

//# node levels | Levels | Numbers
//# about Stretches a range of numbers to another. "From" becomes "to".
//# in v number 0.5
//# knob a From,_low -2 2 0
//# knob b From,_high -2 2 1
//# knob c To,_low -5 5 0
//# knob d To,_high -5 5 1
//# knob curve Curve 0.1 8 1
//# toggle keep Stay_in_range 1
float levels(vec3 p, float v, float a, float b, float c, float d, float curve, float keep) {
    float k = (v - a) / (abs(b - a) < 1e-5 ? 1e-5 : b - a);
    if (keep > 0.5) k = clamp(k, 0.0, 1.0);
    return mix(c, d, sign(k) * pow(abs(k), curve));
}

//# node cut_ | Cut off | Numbers
//# about 0 below a mark, 1 above it.
//# in v number 0.5
//# knob at_ Mark -1 2 0.5
//# knob soft_ Softness 0 1 0.02
float cut_(vec3 p, float v, float at_, float soft_) { return smoothstep(at_ - soft_ * 0.5 - 1e-5, at_ + soft_ * 0.5 + 1e-5, v); }

//# node band | Only near a value | Numbers
//# about 1 where the number is close to a mark: turns noise into lines, edges and rings.
//# in v number 0.5
//# in at_ number 0.5
//# knob width Width 0.001 1 0.05
//# knob soft_ Softness 0 1 0.5
float band(vec3 p, float v, float at_, float width, float soft_) { float d = abs(v - at_); return 1.0 - smoothstep(width * (1.0 - soft_), width, d); }

//# node shape_ | Reshape | Numbers
//# about Bends a number: waves, steps, folds.
//# in v number 0.5
//# choice how How wave|zigzag|stairs|saw|soft_step|circle|distance_from_the_middle 0
//# knob n Times 0.25 40 3
//# knob speed Speed -5 5 0
float shape_(vec3 p, float v, float how, float n, float speed) {
    float x = v * n - time * speed;
    if (how < 0.5) return 0.5 - 0.5 * cos(x * TAU);
    if (how < 1.5) return 1.0 - abs(fract(x) * 2.0 - 1.0);
    if (how < 2.5) return floor(x) / n;
    if (how < 3.5) return fract(x);
    if (how < 4.5) return smoothstep(0.0, 1.0, x);
    if (how < 5.5) return sqrt(max(1.0 - (x - 1.0) * (x - 1.0), 0.0));
    return abs(v - 0.5) * 2.0 * n;
}

// ---------------------------------------------------------------- mixing
//# node blend | Blend | Mix
//# about Lays one color on another, the way painting programs do.
//# in top color 1 1 1 1
//# in below color 0 0 0 1
//# in mask_ number 1
//# choice how How over|add|multiply|screen|overlay|lighter|darker|difference|soft_light|color_only 0
//# knob amount Amount 0 2 1
vec4 blend(vec3 p, vec4 top, vec4 below, float mask_, float how, float amount) {
    float k = mask_ * amount;
    vec3 a = top.rgb, b = below.rgb, r;
    if (how < 0.5) return over(top * clamp(k, 0.0, 1.0), below);
    if (how < 1.5) return vec4(b + a * k, clamp(below.a + top.a * k * 0.0, 0.0, 1.0));
    if (how < 2.5) r = b * (a + (1.0 - top.a));
    else if (how < 3.5) r = 1.0 - (1.0 - clamp(a, 0.0, 1.0)) * (1.0 - clamp(b, 0.0, 1.0));
    else if (how < 4.5) r = mix(2.0 * a * b, 1.0 - 2.0 * (1.0 - a) * (1.0 - b), step(0.5, b));
    else if (how < 5.5) r = max(a, b);
    else if (how < 6.5) r = min(a + (1.0 - top.a), b);
    else if (how < 7.5) r = abs(a - b);
    else if (how < 8.5) r = b * (b + 2.0 * a * (1.0 - b));
    else { vec3 h = rgb2hsv(max(a, 0.0)); r = hsv(h.x, h.y, max(b.r, max(b.g, b.b))); }
    return vec4(mix(b, r, clamp(k, 0.0, 1.0)), max(below.a, how < 3.5 && how > 2.5 ? top.a * k : 0.0));
}

//# node pick | Mix by a number | Mix
//# about 0 shows a, 1 shows b, everything between is a mixture.
//# in a color 0 0 0 1
//# in b color 1 1 1 1
//# in k number 0.5
vec4 pick(vec3 p, vec4 a, vec4 b, float k) { return mix(a, b, clamp(k, 0.0, 1.0)); }

//# node through | Cut out with | Mix
//# about Keeps a color only where the number is 1.
//# in color color 1 1 1 1
//# in mask_ number 1
vec4 through(vec3 p, vec4 color, float mask_) { return color * clamp(mask_, 0.0, 1.0); }

//# node bright | Make it shine | Mix
//# about Turns a color into light that adds to what is behind it.
//# in color color 1 0.5 0.2 1
//# in v number 1
//# knob gain Strength 0 10 1.5
//# knob solid Covers 0 1 0
vec4 bright(vec3 p, vec4 color, float v, float gain, float solid) { return vec4(color.rgb * max(v, 0.0) * gain, color.a * clamp(v, 0.0, 1.0) * solid); }

//# node dissolve | Burn away | Mix
//# about One thing eaten up by another along a pattern, with a glowing edge.
//# in a color 0 0 0 0
//# in b color 0 0 0 0
//# in pattern number 0.5
//# in k number 0.5
//# color edge Edge 1 0.45 0.08
//# knob width Edge_width 0 0.4 0.08
//# knob glow Edge_glow 0 6 2.5
vec4 dissolve(vec3 p, vec4 a, vec4 b, float pattern, float k, vec3 edge, float width, float glow) {
    float t = k * (1.0 + width * 2.0) - width, d = pattern - t;
    vec4 c = d > 0.0 ? a : b;
    float e = d > 0.0 ? 1.0 - smoothstep(0.0, width + 1e-4, d) : 0.0;
    return c + vec4(edge * e * e * glow * max(a.a, 0.0), 0.0);
}

// ---------------------------------------------------------------- light
//# node relief | Relief | Light
//# about Lights a flat picture as if it had hills: plug a height in.
//# in height field.number 0
//# in color color 0.6 0.55 0.5 1
//# knob deep Depth -4 4 1
//# knob turn_ Light_from -3.1416 3.1416 2.2
//# knob low Light_height 0.05 1.5 0.6
//# knob shine Shine 0 2 0.4
//# knob gloss Gloss 2 120 30
//# knob fine Fineness 0.5 12 1.5
vec4 relief(vec3 p, vec4 color, float deep, float turn_, float low, float shine, float gloss, float fine) {
    float e = px * fine;
    vec2 g = vec2(height(p + vec3(e, 0.0, 0.0)) - height(p - vec3(e, 0.0, 0.0)), height(p + vec3(0.0, e, 0.0)) - height(p - vec3(0.0, e, 0.0))) / (2.0 * e) * deep * 0.12;
    vec3 n = normalize(vec3(-g, 1.0)), l = vec3(cos(turn_) * cos(low), sin(turn_) * cos(low), sin(low));
    float d = max(dot(n, l), 0.0) / max(sin(low), 0.2);
    return vec4(color.rgb * (0.25 + 0.75 * d) + color.a * shine * pow(max(dot(n, normalize(l + vec3(0.0, 0.0, 1.0))), 0.0), gloss), color.a);
}

//# node rim_ | Rim glow | Light
//# about Light around the outline of an object: shields, ghosts, holograms.
//# use surface
//# color color Color 0.3 0.8 1
//# knob sharp Sharpness 0.3 8 2.5
//# knob gain Strength 0 6 1.5
vec4 rim_(vec3 p, vec3 color, float sharp, float gain) { float k = pow(clamp(1.0 - abs(dot(gN, gV)), 0.0, 1.0), sharp) * gain; return vec4(color * k, clamp(k, 0.0, 1.0)); }

//# node toon | Cartoon light | Light
//# about Light in a few flat steps with a dark outline. Best plugged into "glow" of a black surface.
//# use surface
//# in color color 0.9 0.4 0.3 1
//# color shade Shadow 0.25 0.15 0.35
//# knob n Steps 1 6 2 1
//# knob outline Outline 0 0.8 0.3
//# knob shine Shine 0 1 0.6
vec4 toon(vec3 p, vec4 color, vec3 shade, float n, float outline, float shine) {
    float l = clamp(dot(gN, sunDir) * 0.6 + 0.4, 0.0, 1.0), s = floor(l * (n + 0.999)) / n;
    vec3 c = mix(color.rgb * shade * 1.6, color.rgb, clamp(s, 0.0, 1.0));
    c += shine * step(0.965, dot(gN, normalize(sunDir + gV)));
    return vec4(c * step(outline, abs(dot(gN, gV))), 1.0);
}

//# node pearl | Shifting colors | Light
//# about Colors that change with the angle: oil, beetles, soap, foil.
//# use surface
//# in v number 0
//# knob n Bands 0.2 8 1.6
//# knob sat Colorful 0 1 0.6
//# knob shift Shift 0 1 0.5
vec4 pearl(vec3 p, float v, float n, float sat, float shift) { float k = abs(dot(gN, gV)); return vec4(mix(vec3(1.0), 0.5 + 0.5 * cos(TAU * (k * n + v + shift + vec3(0.0, 0.33, 0.67))), sat), 1.0); }

// ---------------------------------------------------------------- over the scene
//# node blur | Blur | Blur and glow
//# about Soft all over, or more in some places.
//# use screen
//# in scene picture
//# in amount number 1
//# knob size Size 0 0.2 0.02
vec4 blur(vec3 p, float amount, float size) {
    vec4 s = vec4(0.0);
    float r = size * amount, w = 0.0, j = rnd2(floor(p.xy / px)) * TAU;
    for (int i = 0; i < 32; i++) {
        float a = float(i) * 2.3999632 + j, q = sqrt((float(i) + 0.5) / 32.0), k = exp(-q * q * 1.6);
        s += scene(p.xy + vec2(cos(a), sin(a)) * q * r) * k;
        w += k;
    }
    return s / w;
}

//# node smear | Motion blur | Blur and glow
//# about Blurred along one direction, or toward the middle.
//# use screen
//# in scene picture
//# in amount number 1
//# choice how How straight|zoom|round_and_round 0
//# knob size Size 0 0.5 0.06
//# knob turn_ Direction -3.1416 3.1416 0
vec4 smear(vec3 p, float amount, float how, float size, float turn_) {
    vec4 s = vec4(0.0);
    float j = rnd2(floor(p.xy / px)) - 0.5;
    for (int i = 0; i < 20; i++) {
        float k = (float(i) + 0.5 + j) / 20.0 - 0.5;
        s += scene(how < 0.5 ? p.xy + vec2(cos(turn_), sin(turn_)) * k * size * amount : how < 1.5 ? p.xy * (1.0 + k * size * amount * 2.0) : turn(p.xy, k * size * amount * 4.0));
    }
    return s / 20.0;
}

//# node halo | Glow | Blur and glow
//# about Bright things shine into their surroundings.
//# use screen
//# in scene picture
//# knob from_ Starts_at 0 2 0.6
//# knob size Size 0 0.4 0.09
//# knob gain Strength 0 4 0.9
//# color tint Tint 1 1 1
vec4 halo(vec3 p, float from_, float size, float gain, vec3 tint) {
    vec3 s = vec3(0.0);
    float w = 0.0, j = rnd2(floor(p.xy / px)) * TAU;
    for (int i = 0; i < 40; i++) {
        float a = float(i) * 2.3999632 + j, q = (float(i) + 0.5) / 40.0, k = 1.0 - 0.75 * q;
        vec3 c = scene(p.xy + vec2(cos(a), sin(a)) * q * size).rgb;
        s += c * smoothstep(from_, from_ + 0.35, max(c.r, max(c.g, c.b))) * k;
        w += k;
    }
    vec4 c = scene(p.xy);
    return vec4(c.rgb + s / w * gain * tint * 1.6, c.a);
}

//# node edges | Outlines | Edges
//# about Finds edges in brightness, in distance, or both.
//# use screen
//# in scene field.color
//# knob width Width,_pixels 0.5 8 1.5
//# knob light_ From_brightness 0 8 1.5
//# knob far_ From_distance 0 8 2
float edges(vec3 p, float width, float light_, float far_) {
    float e = px * width, s = 0.0, d = 0.0, c = luma(scene(p).rgb), z = distAt(p.xy);
    for (int i = 0; i < 8; i++) {
        vec2 o = vec2(cos(float(i) * 0.7853982), sin(float(i) * 0.7853982)) * e;
        s = max(s, abs(luma(scene(p + vec3(o, 0.0)).rgb) - c));
        d = max(d, distAt(p.xy + o) + distAt(p.xy - o) - 2.0 * z);
    }
    return clamp(max(s * light_, far_ > 0.0 ? smoothstep(0.05, 0.25, d / z * far_) : 0.0), 0.0, 1.0);
}

//# node fringe | Color fringes | Lens
//# about Red and blue slip apart toward the rim, as in a cheap lens.
//# use screen
//# in scene field.color
//# knob amount How_much 0 0.1 0.012
//# knob all Also_in_the_middle 0 1 0
vec4 fringe(vec3 p, float amount, float all) {
    vec3 o = vec3(mix(p.xy * length(p.xy) * 2.0, vec2(1.0, 0.0), all) * amount, 0.0);
    vec4 c = scene(p);
    return vec4(scene(p - o).r, c.g, scene(p + o).b, c.a);
}

//# node corners | Dark corners | Lens
//# about Draws the eye to the middle.
//# use screen
//# in scene color 0.5 0.5 0.5 1
//# knob amount How_much 0 1 0.5
//# knob size Size 0.1 2 0.85
//# color color Color 0 0 0
vec4 corners(vec3 p, vec4 scene, float amount, float size, vec3 color) { return vec4(mix(scene.rgb, color, smoothstep(size * 0.35, size * 1.15, length(p.xy * vec2(0.85, 1.0))) * amount), scene.a); }

//# node fog | Fog | Depth
//# about Hides what is far away. Plug noise into "patches".
//# use screen
//# in scene color 0.5 0.5 0.5 1
//# in patches number 0.5
//# color color Color 0.62 0.68 0.75
//# knob near_ Begins_at 0 60 2
//# knob far_ Thick_at 1 300 35
//# knob low Lies_low 0 1 0
//# knob uneven Patchy 0 1 0
vec4 fog(vec3 p, vec4 scene, float patches, vec3 color, float near_, float far_, float low, float uneven) {
    float d = distAt(p.xy), k = 1.0 - exp(-max(d - near_, 0.0) / max(far_, 0.1) * 3.0);
    vec3 q = camPos + rayDir(p.xy) * min(d, 200.0);
    k *= mix(1.0, exp(-max(q.y, 0.0) * 0.6), low) * mix(1.0, clamp(patches * 1.6, 0.0, 1.3), uneven);
    return vec4(mix(scene.rgb, color, clamp(k, 0.0, 1.0)), scene.a);
}

//# node trail | Trails | Simulations
//# about Leaves a fading trace of everything bright.
//# use screen
//# in from field.color
//# history
//# knob keep How_long 0.5 0.995 0.93
//# knob zoom Drifts_outward -0.05 0.05 0.005
//# knob turn_ Turns -0.1 0.1 0
//# knob rise Rises -0.02 0.02 0
//# color tint Trace_turns 0.96 0.9 1
vec4 trail(vec3 p, float keep, float zoom, float turn_, float rise, vec3 tint) {
    vec4 l = last(turn(p.xy, turn_) * (1.0 - zoom) - vec2(0.0, rise)) * keep;
    l.rgb *= tint;
    if (frame < 1.5) l = vec4(0.0);
    return max(from(p), l - 0.0015);
}
