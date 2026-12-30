// studio.h - lamps, backdrop, camera, glass and film. Sizes are real: a 50 mm lens at f/2.8 half a meter from a vase has the thin
// band of sharpness it would have on a table at home.
#pragma once
#include "piece.h"

struct Lamp { int type = 0, gobo = 0, on = 1; float az = 40, el = 40, dist = 700, w = 400, h = 400, watts = 60, kelvin = 5600, hue = 0, gel = 0, grid = 0, turn_ = 0, aim = .5f; }; // type: 0 softbox, 1 dish, 2 bulb, 3 sun. aim: height on the piece
static const char* LAMPN[4] = { "Softbox", "Dish", "Bulb", "Sun" }; static const char* GOBON[6] = { "None", "Window", "Blinds", "Leaves", "Spot", "Slit" };
struct Film { const char* name; float contrast, sat, grain; float tint[3]; float tintAmt; bool bw; const char* about; };
static const Film FILMS[8] = { { "Neutral digital", 1.42f, 1.0f, 0, { 0, 0, 0 }, 0, false, "As the sensor sees it" }, { "Portrait negative", 1.28f, .93f, .22f, { .09f, .06f, .04f }, .5f, false, "Gentle, warm shadows" }, { "Vivid slide", 1.72f, 1.22f, .12f, { 0, .005f, .02f }, .4f, false, "Deep blacks, strong color" }, { "Tungsten cinema", 1.5f, .9f, .25f, { .0f, .03f, .05f }, .7f, false, "Teal shadows" },
    { "Faded print", 1.12f, .72f, .3f, { .13f, .1f, .09f }, .9f, false, "Blacks that never quite get there" }, { "Fine black and white", 1.45f, 0, .12f, { 0, 0, 0 }, 0, true, "Smooth tones" }, { "Pushed black and white", 1.9f, 0, .8f, { 0, 0, 0 }, 0, true, "Hard contrast and big grain" }, { "Warm toned print", 1.4f, 1, .25f, { .05f, .028f, .015f }, .8f, true, "Black and white on brown paper" } };
static const char* BACKN[6] = { "Paper sweep", "Wood", "Black acrylic", "Concrete", "Black velvet", "White acrylic" };
struct FilterDef { const char* name; float r, g, b; const char* about; };
static const FilterDef GLASS[9] = { { "Clear", 1, 1, 1, "" }, { "Warming 81A", 1.0f, .9f, .74f, "" }, { "Warming 85", 1, .72f, .42f, "Daylight on tungsten film" }, { "Cooling 80A", .45f, .66f, 1, "Lamp light on daylight film" }, { "Yellow", .95f, .85f, .16f, "Black and white: lifts stone, darkens blue" }, { "Orange", 1, .5f, .06f, "Black and white: stronger still" }, { "Red", 1, .1f, .04f, "Black and white: drama" }, { "Green", .2f, .9f, .25f, "Black and white: warm things go dark" }, { "Blue", .12f, .25f, 1, "Black and white: old film look" } };
static const float STOPS[14] = { 1.2f, 1.4f, 1.8f, 2, 2.8f, 4, 5.6f, 8, 11, 16, 22, 32, 45, 64 };
struct SensorDef { const char* name; float w; }; static const SensorDef SENSOR[4] = { { "Micro 4/3", 17.3f }, { "APS-C", 23.5f }, { "Full frame", 36 }, { "Medium 6x7", 70 } };
struct AspectDef { const char* name; float a; }; static const AspectDef ASPECT[7] = { { "Window", 0 }, { "3:2", 1.5f }, { "4:3", 1.3333f }, { "1:1", 1 }, { "4:5", .8f }, { "2:3", .66667f }, { "16:9", 1.77778f } };

struct Studio { // plain numbers only: it is written into files as it is
    int ver = 1, nlamp = 0; Lamp lamp[8]; float amb = .15f, ambK = 6500; int back = 0; float backR = .5f, backG = .48f, backB = .45f, backDist = 600, backBend = 250, backTurn = 0; int hideLamps = 1, backFollows = 1;
    int sensor = 2, aspect = 0, blades = 8, stop = 7, film = 0, glass = 0; float focal = 85, shutter = 60, iso = 100, whiteK = 5600, focus = 0, bladeTurn = 10, squeeze = 1; // focus 0: on the point the camera looks at
    float shiftX = 0, shiftY = 0, tiltX = 0, tiltY = 0, distort = 0, fringe = 0, vignette = .15f; float nd = 0, polar = 0, polarA = 0, mist = 0, halation = 0, star = 0, starA = 45, starL = .3f; int starN = 4; float grad = 0, gradA = 0, gradSoft = .25f, gradAt = 0; float contrast = 1, sat = 1, grain = 1;
};
struct View { float az = 30, el = 16, dist = 620; v3 at = { 0, 80, 0 }; };

static v3 kelvin(float k) { // color of something glowing that hot, brightest part 1
    k /= 100; float r = k <= 66 ? 255 : 329.698727f * powf(k - 60, -.1332047592f), g = k <= 66 ? 99.4708025861f * logf(k) - 161.1195681661f : 288.1221695283f * powf(k - 60, -.0755148492f), b = k >= 66 ? 255 : k <= 19 ? 0 : 138.5177312231f * logf(k - 10) - 305.0447927307f; auto l = [](float v) { return powf(clampv(v / 255, 0.003f, 1.0f), 2.2f); }; return { l(r), l(g), l(b) }; }
static v3 hueCol(float h) { auto f = [&](float o) { float q = h + o; q -= floorf(q); return clampv(fabsf(q * 6 - 3) - 1, 0.0f, 1.0f); }; return { f(0), f(2 / 3.0f), f(1 / 3.0f) }; }

struct Cam { v3 p, r, u, f; float tx, ty; };
static Cam camOf(const View& w, const Studio& s, float aspect) {
    Cam c; const float a = w.az * RAD, e = w.el * RAD; v3 back = { sinf(a) * cosf(e), sinf(e), cosf(a) * cosf(e) }; c.f = -back; c.r = norm(cross(c.f, { 0, 1, 0 }), { cosf(a), 0, -sinf(a) }); c.u = cross(c.r, c.f); c.p = w.at + back * w.dist; const float sw = SENSOR[s.sensor].w * s.squeeze, fit = s.aspect ? ASPECT[s.aspect].a : aspect;
    // the sensor's width is the longer side of the picture, whatever its shape
    const float wide = fit >= 1 ? sw : sw * fit; c.tx = wide / 2 / s.focal; c.ty = c.tx / fit; if (aspect > fit) c.tx = c.ty * aspect; else c.ty = c.tx / aspect; return c;
}
// The lamps of the workshop: a big window on the left, a weaker fill, a rim light
static Studio workshop() { Studio s; s.nlamp = 3; s.lamp[0] = Lamp(); s.lamp[0].az = -48; s.lamp[0].el = 44; s.lamp[0].dist = 900; s.lamp[0].w = 520; s.lamp[0].h = 620; s.lamp[0].watts = 150; s.lamp[0].kelvin = 5900; s.lamp[1].az = 62; s.lamp[1].el = 22; s.lamp[1].dist = 1000; s.lamp[1].w = s.lamp[1].h = 700; s.lamp[1].watts = 34; s.lamp[1].kelvin = 4300; s.lamp[2].az = 165; s.lamp[2].el = 48; s.lamp[2].dist = 900; s.lamp[2].w = 260; s.lamp[2].h = 500; s.lamp[2].watts = 80; s.lamp[2].kelvin = 6500; s.amb = .2f; s.back = 1; s.backR = .33f; s.backG = .22f; s.backB = .14f; s.backDist = 1e6f; s.stop = 10; s.iso = 800; s.vignette = .1f; s.focal = 60; return s; }

// Writes lamps, room, lens and film into what the shaders read. n: samples so far; w, h: size of the picture
static void setLook(Glob& G, const Studio& s, const View& w, const Cam& c, int W, int H, float wheel, float pieceH, bool preview) {
    auto put = Piece::put; G.nl[0] = 0; const v3 wb = kelvin(s.whiteK); for (int i = 0; i < s.nlamp && i < 8; i++) {
        const Lamp& l = s.lamp[i]; if (!l.on) continue; LightG& o = G.L[G.nl[0]++]; o = {}; const float a = (l.az + (s.backFollows ? w.az : 0)) * RAD, e = l.el * RAD; const v3 d = { sinf(a) * cosf(e), sinf(e), cosf(a) * cosf(e) }, aim = { 0, pieceH * l.aim, 0 }; v3 col = kelvin(l.kelvin); const v3 hc = hueCol(l.hue); col = { col.x * lerpf(1, hc.x, l.gel), col.y * lerpf(1, hc.y, l.gel), col.z * lerpf(1, hc.z, l.gel) }; const v3 p = aim + d * l.dist, n = -d; v3 r = norm(cross({ 0, 1, 0 }, n), { 1, 0, 0 }), u = cross(n, r); r = turn(r, n, l.turn_ * RAD); u = turn(u, n, l.turn_ * RAD);
        const float hw = l.w / 2, hh = (l.type == 0 ? l.h : l.w) / 2, area = l.type == 0 ? 4 * hw * hh : 3.14159265f * hw * hw; const float power = l.watts * 21000.0f; // the same lamp made larger gets softer, not brighter
        put(o.pos, p, (float)l.type); put(o.u, r * hw, l.type == 2 || l.type == 3 ? 0 : (float)l.gobo); put(o.v, u * hh, l.type == 2 ? 0 : l.grid); put(o.n, n, l.type == 3 ? .0047f * tmax(1.0f, l.w / 50) : 0); if (l.type == 3) put(o.em, col * (l.watts * .045f), 1); else put(o.em, col * (power / area), area); }
    const v3 ak = kelvin(s.ambK) * s.amb; put(G.amb0, ak * .9f, (float)s.back); put(G.amb1, ak * .45f, s.backDist); put(G.floorC, { s.backR, s.backG, s.backB }, .5f); const float ba = (s.backTurn + 180 + (s.backFollows ? w.az : 0)) * RAD; G.back[0] = sinf(ba); G.back[1] = cosf(ba); G.back[2] = s.backBend; G.back[3] = wheel;
    const float N = STOPS[clampv(s.stop, 0, 13)]; const float ev = 75 * (s.iso / 100) * (60 / s.shutter) / (N * N) * powf(2, -s.nd); /* f/8, 1/60, ISO 100 suits a 60 watt lamp at 70 cm */ put(G.camP, c.p, s.focus > 1 ? s.focus : w.dist); put(G.camR, c.r, c.tx); put(G.camU, c.u, c.ty); put(G.camF, c.f, preview ? 0 : s.focal / (2 * N)); G.lens[0] = s.shiftX * c.tx * 2; G.lens[1] = s.shiftY * c.ty * 2; G.lens[2] = tanf(s.tiltX * RAD) * 6; G.lens[3] = tanf(s.tiltY * RAD) * 6; G.lens2[0] = (float)s.blades; G.lens2[1] = s.bladeTurn / 60; G.lens2[2] = s.distort * .12f; G.lens2[3] = s.squeeze; G.img[0] = (float)W; G.img[1] = (float)H;
    G.filt[0] = s.polar; G.filt[1] = s.polarA * RAD; G.filt[2] = (float)s.hideLamps; G.filt[3] = 24 / tmax(ev, 1e-4f); const FilterDef& gl = GLASS[s.glass]; const Film& f = FILMS[s.film]; const float lost = f.bw ? .3f / tmax(.08f, .35f * gl.r + .5f * gl.g + .15f * gl.b) * 2.6f : 1; const v3 wbn = { 1 / wb.x, 1 / wb.y, 1 / wb.z }; const float lw = .2126f * wbn.x + .7152f * wbn.y + .0722f * wbn.z;
    // what a colored filter takes away has to be made up with exposure, as with a light meter behind the lens
    G.post[0][0] = ev * gl.r * wbn.x / lw * lost; G.post[0][1] = ev * gl.g * wbn.y / lw * lost; G.post[0][2] = ev * gl.b * wbn.z / lw * lost; G.post[0][3] = (float)s.film; if (!f.bw) { const float m = (gl.r + gl.g + gl.b) / 3; for (int k = 0; k < 3; k++) G.post[0][k] /= m; } G.post[1][0] = f.contrast * s.contrast; G.post[1][1] = f.bw && f.tintAmt > 0 ? 1 : f.sat * s.sat; G.post[1][2] = f.grain * s.grain; G.post[1][3] = s.vignette * (1 + 1.5f / N) * 2;
    G.post[2][0] = s.mist; G.post[2][1] = s.halation; G.post[2][2] = s.fringe * .05f; G.post[2][3] = s.star; G.post[3][0] = s.grad; G.post[3][1] = s.gradA * RAD; G.post[3][2] = tmax(.01f, s.gradSoft); G.post[3][3] = s.gradAt; put(G.post[4], { f.tint[0], f.tint[1], f.tint[2] }, f.tintAmt * .5f); G.post[5][0] = (float)s.starN; G.post[5][1] = s.starA * RAD; G.post[5][2] = s.starL; put(G.post[6], { .35f, .5f, .15f }, f.bw ? 1.0f : 0.0f); G.post[7][2] = s.aspect ? ASPECT[s.aspect].a : 0; }
