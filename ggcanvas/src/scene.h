// scene.h - the lights around the easel, and the camera that takes the picture: what can be set, and the arithmetic behind it.
// Everything here is plain numbers of 4 bytes, so a scene can go into the painting's file as it is.
#pragma once
#include "paint.h"

struct v3 { float x, y, z; };
static v3 operator+(v3 a, v3 b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; } static v3 operator-(v3 a, v3 b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; } static v3 operator*(v3 a, float s) { return { a.x * s, a.y * s, a.z * s }; }
static float dot(v3 a, v3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; } static v3 cross(v3 a, v3 b) { return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; } static float length(v3 a) { return sqrtf(dot(a, a)); } static v3 unit(v3 a) { return a * (1 / tmax(1e-6f, length(a))); }

// The color of something glowing at that many Kelvin, next to daylight of 6500 K, which is exactly white. The eye gets used to a
// tinted light to some degree, so not all of it is shown.
static RGB warmth(float K) {
    if (fabsf(K - 6500) < 1) return { 1, 1, 1 }; auto rgb = [](float T) { float X = 0, Y = 0, Z = 0; for (float l = 390; l <= 710; l += 5) { float c[3]; cmf(l, c); const float p = planck(l, T); X += c[0] * p; Y += c[1] * p; Z += c[2] * p; } X /= Y; Z /= Y; return RGB{ 3.2404542f * X - 1.5371385f - .4985314f * Z, -.9692660f * X + 1.8760108f + .0415560f * Z, .0556434f * X - .2040259f + 1.0572252f * Z }; };
    const RGB a = rgb(K), b = rgb(6500); auto part = [](float p, float q) { return powf(tmax(p / q, .02f), .75f); }; RGB o = { part(a.r, b.r), part(a.g, b.g), part(a.b, b.b) }; const float y = .2126f * o.r + .7152f * o.g + .0722f * o.b; return { o.r / y, o.g / y, o.b / y };
}
static RGB hueOf(float h) { h = fmodf(h, 6.0f); return { clampv(fabsf(h - 3) - 1, 0.0f, 1.0f), clampv(2 - fabsf(h - 2), 0.0f, 1.0f), clampv(2 - fabsf(h - 4), 0.0f, 1.0f) }; }

enum { FARLIGHT, BULB, SOFTBOX, SPOT, NKIND }; static const char* KINDNAME[NKIND] = { "Far", "Bulb", "Softbox", "Spot" };
// ang: which side it stands on, 0 is right, 90 below, 270 above; ht: degrees above the canvas; dist, size, aim: in widths of a landscape
// sheet, so the scene grows with the canvas. haze: how many degrees of the sky a far light fills. beam: half the cone of a spot.
struct Light { int kind = FARLIGHT, on = 1; float ang = 225, ht = 42, dist = 1.1f, power = 1, kelvin = 6500, hue = 0, gel = 0, size = .10f, haze = 0, beam = 24, aimX = 0, aimY = 0; };
struct Scene {
    static const int MOST = 4; int n = 1, pick = 0; Light l[MOST]; float room = 1; int adapt = 1; // adapt: the eye gets used to more light than usual
    // Something that came out of a file
    void tidy() {
        const Light d; n = clampv(n, 1, (int)MOST); pick = clampv(pick, 0, n - 1); auto fit = [](float& v, float a, float b, float def) { v = v >= a && v <= b ? v : v < a ? a : v > b ? b : def; }; fit(room, 0, 3, 1); adapt = adapt != 0;
        for (Light& q : l) { if (q.kind < 0 || q.kind >= NKIND) q.kind = 0; q.on = q.on != 0; fit(q.ang, 0, 360, d.ang); fit(q.ht, 2, 90, d.ht); fit(q.dist, .1f, 5, d.dist); fit(q.power, 0, 5, 1); fit(q.kelvin, 1500, 15000, 6500); fit(q.hue, 0, 6, 0); fit(q.gel, 0, 1, 0); fit(q.size, .005f, 1.5f, d.size); fit(q.haze, 0, 60, 0); fit(q.beam, 4, 70, d.beam); fit(q.aimX, -1, 1, 0); fit(q.aimY, -1, 1, 0); }
    }
    bool same(const Scene& o) const { return !memcmp(this, &o, sizeof o); }
};
static RGB colorOf(const Light& l) { RGB c = warmth(l.kelvin); const RGB h = hueOf(l.hue); auto gel = [&](float v, float g) { return v * (1 - l.gel + l.gel * g * 1.6f) * l.power; }; return { gel(c.r, h.r), gel(c.g, h.g), gel(c.b, h.b) }; }
static v3 toward(const Light& l) { const float a = l.ang * 3.14159265f / 180, e = l.ht * 3.14159265f / 180; return { cosf(a) * cosf(e), sinf(a) * cosf(e), sinf(e) }; }
// Where it stands, in units from the middle of the canvas. S: the width of a landscape sheet. The floor is .925 S below the middle.
static v3 placeOf(const Light& l, float S) { v3 p = toward(l) * (l.dist * S); if (l.kind != FARLIGHT) p.y = tmin(p.y, .89f * S); return p; }
static void standAt(Light& l, v3 p, float S) { const float d = length(p); if (d < 1e-3f) return; l.dist = clampv(d / S, .12f, 4.0f); l.ht = clampv(asinf(clampv(p.z / d, -1.0f, 1.0f)) * 57.29578f, 4.0f, 89.0f); if (fabsf(p.x) + fabsf(p.y) > 1e-3f) { l.ang = atan2f(p.y, p.x) * 57.29578f; if (l.ang < 0) l.ang += 360; } }

// Three ways to look at something: right, down, forward
struct Looker { v3 eye, ax, ay, az; float tx, ty;
    // from the side (turn, in radians) and from above (lift) at a point, from so far off
    void aim(v3 at, float turn, float lift, float d) { const v3 b = { sinf(turn) * cosf(lift), -sinf(lift), cosf(turn) * cosf(lift) }; eye = at + b * d; az = b * -1.0f; ax = unit(cross(az, { 0, 1, 0 })); ay = cross(ax, az); }
    bool see(v3 p, float& x, float& y) const { const v3 d = p - eye; const float z = dot(d, az); if (z < 1) return false; x = dot(d, ax) / (z * tx); y = dot(d, ay) / (z * ty); return true; } // both from -1 to 1 inside the picture
    v3 ray(float x, float y) const { return az + ax * (x * tx) + ay * (y * ty); }
};
struct RoomCam { float turn = .62f, lift = .30f, dist = 3.1f; Looker look(float S, float w, float h) const { Looker k; k.ty = .36f; k.tx = k.ty * w / h; k.aim({ 0, .10f * S, .10f * S }, turn, lift, dist * S); return k; } };

// A tone curve through up to 8 points, never turning back on itself between them
struct Curve {
    static const int MOST = 8; int n = 2; v2 p[MOST] = { { 0, 0 }, { 1, 1 } }; bool plain() const { return n == 2 && p[0].x == 0 && p[0].y == 0 && p[1].x == 1 && p[1].y == 1; }
    float at(float x) const {
        if (x <= p[0].x) return p[0].y; if (x >= p[n - 1].x) return p[n - 1].y; float d[MOST], m[MOST]; for (int i = 0; i + 1 < n; i++) d[i] = (p[i + 1].y - p[i].y) / tmax(1e-4f, p[i + 1].x - p[i].x);
        m[0] = d[0]; m[n - 1] = d[n - 2]; for (int i = 1; i + 1 < n; i++) m[i] = d[i - 1] * d[i] <= 0 ? 0 : 2 * d[i - 1] * d[i] / (d[i - 1] + d[i]); int i = 0; while (i + 2 < n && x > p[i + 1].x) i++;
        const float h = p[i + 1].x - p[i].x, t = (x - p[i].x) / tmax(1e-4f, h), u = 1 - t; return clampv(u * u * (1 + 2 * t) * p[i].y + t * t * (3 - 2 * t) * p[i + 1].y + h * t * u * (u * m[i] - t * m[i + 1]), 0.0f, 1.0f);
    }
    int add(v2 q) { if (n >= MOST) return -1; int i = 0; while (i < n && p[i].x < q.x) i++; for (int k = n; k > i; k--) p[k] = p[k - 1]; p[i] = q; n++; return i; }
    void drop(int i) { if (n <= 2 || i <= 0 || i >= n - 1) return; for (; i + 1 < n; i++) p[i] = p[i + 1]; n--; }
    void move(int i, v2 q) { const float lo = i ? p[i - 1].x + .01f : 0, hi = i < n - 1 ? p[i + 1].x - .01f : 1; p[i] = { clampv(q.x, lo, hi), clampv(q.y, 0.0f, 1.0f) }; }
};

// What can go wrong with a picture (shaders\wear.glsl)
enum { W_DOUBLE, W_GHOST, W_WEIGHT, W_HATCH, W_OVERLAP, W_BLEND, W_DRY, W_POOL, W_UNDER, W_PAPER, W_SMEAR, W_PRINTS, W_OILS, W_ERASER, W_DUST, W_STAINS, W_FOLDS, W_WRINKLES, W_DENTS, W_SCRATCH, W_CRAQUELURE, W_FADING, W_FOXING, W_OXIDE, W_BADLIGHT, W_REFLECT, NWEAR };
static const struct { const char* n; const char* tip; } WEAR[NWEAR] = {
    { "Double lines", "Lines drawn twice, not quite in the same place." }, { "Ghost lines", "An earlier drawing that was erased still shows, a little to the side." }, { "Line weight", "Lines swell and thin out." }, { "Uneven hatching", "Some strokes heavier than others." }, { "Overlaps", "Strokes that went over the same place twice." }, { "Patchy blending", "Rubbed soft in some places, left raw in others." }, { "Dry brush", "The brush ran out and skipped the hollows." }, { "Ink pooling", "Dark rims and drops where wet color stood too long." }, { "Underpainting", "A warm first coat shows through." }, { "Paper showing", "Color missed the deepest hollows of the surface." },
    { "Smears", "A hand or a sleeve dragged the color along." }, { "Fingerprints", "Sooty ones and greasy ones. Look closer to see the ridges." }, { "Skin oils", "Yellow, shiny patches, mostly where a sheet is held." }, { "Eraser residue", "Crumbs, and pale places that were rubbed out." }, { "Dust", "Specks, lint and hairs." }, { "Stains", "Drips and splashes. Turned up far, somebody put a cup down." },
    { "Folds, cracks", "Folded twice, one corner bent. The color broke off along the crease." }, { "Wrinkles", "Low light shows them best." }, { "Dents", "Pushed in from the front or the back." }, { "Scratches", 0 }, { "Craquelure", "The cracks of old, brittle paint. The rims of the islands curl up." },
    { "Fading", "Too much sun. Reds go first." }, { "Foxing", "Rusty spots in old paper." }, { "Oxidation", "Paper, oil and varnish turn yellow and brown, the edges first." }, { "Bad lighting", "Two lamps of different color, a dark side, and the shadow of the phone." }, { "Reflections", "A window and the flash. Shiny paint shows them more." } };
static const struct { const char* n; int from, to; } WEARGROUP[5] = { { "Marks of the hand", 0, 10 }, { "Handling", 10, 16 }, { "Paper and canvas", 16, 21 }, { "Time", 21, 24 }, { "The photo", 24, 26 } };

// How the picture is taken and developed. As it stands here, it is the canvas just as the easel shows it.
struct Shot {
    // the lens: focal length in mm on a 36 mm frame; turn, lift: degrees the camera stands to the side and above; at, focus: from -1 to 1
    int lens = 0; float mm = 50, stop = 8, turn = 0, lift = 0, zoom = 1, atX = 0, atY = 0, focusX = 0, focusY = 0, bend = 0, fringe = 0, dark = 0, edge = 0;
    // the picture. radius: of the sharpness, in mm on a sheet of the normal size
    float expo = 0, warm = 0, tint = 0, sat = 1, con = 0, fade = 0, sharp = 0, radius = .3f, clear = 0, smooth = 0, glow = 0, grain = 0; Curve c[4];
    // wear and accidents, from 0 to 1 each in the order of WEAR, and which arrangement of them. Only the picture gets them, never the canvas.
    float wear[NWEAR] = {}; int mess = 1; float rim = 0; /* how much of the wall around the canvas is in the picture */ bool worn() const { for (float w : wear) if (w > 0) return true; return false; }
    bool plain() const { const Shot d; if (worn()) return false; for (auto& q : c) if (!q.plain()) return false; return !lens && rim == 0 && zoom == 1 && atX == 0 && atY == 0 && bend == 0 && fringe == 0 && dark == 0 && edge == 0 && expo == 0 && warm == 0 && tint == 0 && sat == 1 && con == 0 && fade == 0 && sharp == 0 && clear == 0 && smooth == 0 && glow == 0 && grain == 0; }
};
static const int NLENS = 9, NLOOK = 6;
static void setLens(Shot& s, int k) {
    static const struct { float mm, stop, zoom, bend, fringe, dark, edge, glow; } L[NLENS] = { { 50, 8, 1, 0, 0, 0, 0, 0 }, { 50, 4, 1, 0, .05f, .12f, 0, 0 }, { 24, 5.6f, 1, .05f, .25f, .40f, .05f, 0 }, { 85, 1.8f, 1, 0, .05f, .20f, 0, 0 }, { 100, 2.8f, 3, 0, 0, .08f, 0, 0 }, { 58, 1.4f, 1, .02f, .45f, .55f, .30f, .30f }, { 40, 11, 1, .16f, 1, 1.1f, .9f, .25f }, { 26, 10, 1, .02f, .15f, .15f, 0, 0 }, { 35, 180, 1, 0, 0, 1.5f, .25f, .15f } };
    s.lens = k; const auto& q = L[k]; s.mm = q.mm; s.stop = q.stop; s.zoom = q.zoom; s.bend = q.bend; s.fringe = q.fringe; s.dark = q.dark; s.edge = q.edge; s.glow = q.glow; if (!k) s.turn = s.lift = 0; if (s.zoom == 1) s.atX = s.atY = 0;
}
static const char* LENSNAME[NLENS] = { "Flat scan", "50 mm", "24 mm wide", "85 mm", "Macro", "Vintage", "Toy camera", "Phone", "Pinhole" };
static const char* LENSTIP[NLENS] = { "No lens at all: every spot seen straight on, as a scanner does.", "Sees much like the eye does.", "Close up and wide. Turn the camera and the near side grows large.", "Stands well back, with a thin slice in focus. Turn the camera to see it.", "Close to one spot. Drag the picture to choose it.", "Soft corners, color fringes and a glow, like an old fast lens.", "One plastic lens: bent, dark and smeared at the edges.", "Small sensor: nearly everything is sharp.", "No glass, only a hole. All of it equally in focus, and dark at the corners." };
static const char* LOOKNAME[NLOOK] = { "Natural", "Crisp", "Film", "Black & white", "Faded", "Punchy" };
static void setLook(Shot& s, int k) {
    static const struct { float expo, warm, tint, sat, con, fade, sharp, clear, smooth, glow, grain; } L[NLOOK] = { { 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 1.04f, .10f, 0, .9f, .35f, 0, 0, 0 }, { .05f, .18f, 0, .92f, .18f, .25f, 0, 0, .15f, .18f, .35f }, { 0, 0, 0, 0, .30f, 0, .4f, .30f, 0, 0, .20f }, { .10f, .22f, -.05f, .65f, -.20f, .70f, 0, 0, .10f, 0, .15f }, { .05f, .04f, 0, 1.30f, .35f, 0, .5f, .35f, 0, 0, 0 } };
    const auto& q = L[k]; s.expo = q.expo; s.warm = q.warm; s.tint = q.tint; s.sat = q.sat; s.con = q.con; s.fade = q.fade; s.sharp = q.sharp; s.clear = q.clear; s.smooth = q.smooth; s.glow = q.glow; s.grain = q.grain; for (auto& c : s.c) c = Curve(); s.radius = .3f;
}
static const int NWORN = 6; static const char* WORNNAME[NWORN] = { "None", "Sketchbook", "Studio wall", "Attic find", "Old master", "Phone photo" };
static void setWear(Shot& s, int k) {
    memset(s.wear, 0, sizeof s.wear); struct P { int i; float v; }; static const std::vector<P> L[NWORN] = { {},
        { { W_DOUBLE, .5f }, { W_GHOST, .6f }, { W_WEIGHT, .5f }, { W_HATCH, .4f }, { W_OVERLAP, .3f }, { W_SMEAR, .6f }, { W_PRINTS, .5f }, { W_ERASER, .35f }, { W_DUST, .25f }, { W_WRINKLES, .10f } },
        { { W_BLEND, .3f }, { W_DRY, .35f }, { W_UNDER, .3f }, { W_POOL, .3f }, { W_PRINTS, .3f }, { W_OILS, .3f }, { W_DUST, .4f }, { W_STAINS, .3f }, { W_DENTS, .4f }, { W_SCRATCH, .3f } },
        { { W_SMEAR, .3f }, { W_PRINTS, .3f }, { W_OILS, .5f }, { W_DUST, .7f }, { W_STAINS, .6f }, { W_FOLDS, .7f }, { W_WRINKLES, .3f }, { W_DENTS, .5f }, { W_SCRATCH, .5f }, { W_FADING, .5f }, { W_FOXING, .7f }, { W_OXIDE, .7f } },
        { { W_UNDER, .3f }, { W_DUST, .25f }, { W_DENTS, .25f }, { W_SCRATCH, .25f }, { W_CRAQUELURE, .8f }, { W_FADING, .15f }, { W_OXIDE, .8f }, { W_REFLECT, .10f } },
        { { W_PRINTS, .2f }, { W_DUST, .3f }, { W_WRINKLES, .2f }, { W_BADLIGHT, .7f }, { W_REFLECT, .5f } } };
    for (const P& p : L[k]) s.wear[p.i] = p.v;
}
// The tone curve of one color, everything taken together. x and the result are as stored in the file, from 0 to 1.
static float tone(const Shot& s, int k, float x) { const float t = x * x * (3 - 2 * x); x = s.con >= 0 ? lerpf(x, t, s.con) : lerpf(x, .5f + (x - .5f) * .4f, -s.con); x = s.c[k + 1].at(s.c[0].at(x)); return x * (1 - .20f * s.fade) + .13f * s.fade; }

// The camera, worked out for a canvas of W x H units (see shaders\photo.glsl)
struct Camera {
    Looker k = {}; bool lens = false, inside = true; float bend = 0, coc = 0, focus = 1, most = 0; float mid[2] = {}, half[2] = {}; float W, H;
    Camera(const Shot& s, float W_, float H_) : W(W_), H(H_) {
        lens = s.lens > 0; bend = s.bend; half[0] = W / 2 / s.zoom; half[1] = H / 2 / s.zoom; mid[0] = s.atX * (W / 2 - half[0]); mid[1] = s.atY * (H / 2 - half[1]); const float wide = 1 + .16f * s.rim; half[0] *= wide; half[1] *= wide;
        if (lens) {
            // the frame is 36 mm on its long side, and the camera stands where that side just takes in the canvas
            const float U = 5, sensor = 36 * U * tmin(1.0f, W / H), F = s.mm * U, m = sensor / (2 * half[0]), away = F * (1 + 1 / m); k.tx = half[0] / away; k.ty = half[1] / away; k.aim({ mid[0], mid[1], 0 }, s.turn * 3.14159265f / 180, s.lift * 3.14159265f / 180, away);
            focus = tmax(F * 1.05f, dot(v3{ s.focusX * W / 2, s.focusY * H / 2, 0 } - k.eye, k.az)); coc = .5f * (F / s.stop) * F / (focus - F) / sensor; most = .012f;
        }
        if (s.edge > 0) most = tmax(most, .012f); for (int i = 0; i < 25; i++) { v2 c; if (!toCanvas(i % 5 * .5f - 1, i / 5 * .5f - 1, c) || fabsf(c.x) > W / 2 * 1.002f || fabsf(c.y) > H / 2 * 1.002f) inside = false; }
    }
    // the same as in lens.frag
    bool toCanvas(float x, float y, v2& c) const { const float g = (1 + bend * (x * x + y * y) * .5f) / (1 + bend); x *= g; y *= g; if (!lens) { c = { mid[0] + x * half[0], mid[1] + y * half[1] }; return true; } const v3 d = k.ray(x, y); if (d.z > -1e-3f) return false; const float t = -k.eye.z / d.z; c = { k.eye.x + d.x * t, k.eye.y + d.y * t }; return true; }
    // how many pixels the steps after the lens look past the edge of a window, for a picture pw pixels wide
    static int margin(const Shot& s, const Camera& c, float pw) { float r = c.most + s.fringe * .0026f; r += tmax(tmax(s.smooth > 0 ? .0022f : 0.0f, s.clear != 0 ? .010f : 0.0f), s.sharp > 0 ? s.radius * 5 / c.W * s.zoom : 0.0f); return r <= 0 ? 0 : ((int)(r * pw) + 8 + 63) / 64 * 64; }
    void fill(const Shot& s, float (*o)[4]) const {
        for (int i = 0; i < 256; i++) for (int j = 0; j < 4; j++) o[i][j] = j < 3 ? tone(s, j, i / 255.0f) : 0; float (*q)[4] = o + 256; auto put = [&](int i, float a, float b, float c, float d) { q[i][0] = a; q[i][1] = b; q[i][2] = c; q[i][3] = d; };
        put(0, k.eye.x, k.eye.y, k.eye.z, lens ? 1.0f : 0.0f); put(1, k.ax.x, k.ax.y, k.ax.z, k.tx); put(2, k.ay.x, k.ay.y, k.ay.z, k.ty); put(3, k.az.x, k.az.y, k.az.z, bend); put(4, coc, focus, most, .010f * s.edge); put(5, mid[0], mid[1], half[0], half[1]); put(6, s.fringe, s.dark, s.glow, s.grain); put(7, powf(2, s.expo), s.sharp, s.clear, s.smooth);
        const float y0 = powf(2, .45f * s.warm), y2 = powf(2, -.45f * s.warm), y1 = powf(2, -.25f * s.tint), l = .2126f * y0 + .7152f * y1 + .0722f * y2; const bool white = s.warm == 0 && s.tint == 0; put(8, white ? 1 : y0 / l, white ? 1 : y1 / l, white ? 1 : y2 / l, s.sat); put(9, s.radius * 5 / W * s.zoom, .010f, .0022f, inside ? 1.0f : 0.0f);
        for (int i = 0; i < 28; i++) q[10 + i / 4][i & 3] = i < NWEAR ? s.wear[i] : i == NWEAR ? (float)s.mess : s.worn() ? 1.0f : 0.0f;
    }
};
