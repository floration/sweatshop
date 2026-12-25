// crt_tube.h - the shape of the tube, for the mouse. The same functions are in shaders/crt_common.glsl for the picture: change both.
// Lengths are in half screen heights: the picture is 2 tall, the middle is 0, 0 and y goes down.
#pragma once

static const float TUBE_ASP = 4 / 3.f;                     // every row of MODES has this shape
static const float TUBE_EYE = 7.f;                         // the eye, in front of the glass
static const float TUBE_PAST = .012f;                      // the glass goes on this far past the picture

// The size of the picture area of a new window, on a desktop with this much room. The shape is 16 : 9, so the whole cabinet is in it with
// some wall on both sides; the flat monitor has no cabinet and gets the shape of the picture. From 1257 dots on, every dot of a
// 640 x 480 desktop has a scan line and a color group of its own, so large screens get at least that
static void startSize(int roomW, int roomH, bool tube, int& w, int& h) {
    const float shape = tube ? 16 / 9.f : TUBE_ASP; roomW -= 20; roomH -= 50;      // the frame and the title of the window
    const int most = std::min(roomH, (int)(roomW / shape));
    h = most > 1500 ? 1344 : most >= 1257 ? 1257 : std::min(most, 960); w = (int)(h * shape + .5f);
}

// Where the line of sight through a place in the window meets the sphere of the glass, seen from the middle of that sphere, length 1
static void onGlass(float px, float py, float n[3]) {
    const float R = TV.tube_radius, D = TUBE_EYE;
    const float a = px * px + py * py + D * D, b = (D + R) * D, c = D * (D + 2 * R);
    const float t = (b - sqrtf(std::max(b * b - a * c, 0.f))) / a;
    n[0] = px * t / R; n[1] = py * t / R; n[2] = (D + R - D * t) / R;
}
// Half of the angle the picture covers, across and down, so that it is exactly as wide and high as fitPicture() says
static void tubeArc(float& ax, float& ay) {
    float n[3];
    onGlass(TUBE_ASP, 0, n); ax = atan2f(n[0], n[2]);
    onGlass(0, 1, n);        ay = atan2f(n[1], n[2]);
}
// From a place in the window to a place on the picture, -1..1
static void tubeAt(float px, float py, float& u, float& v) {
    float ax, ay, n[3];
    tubeArc(ax, ay); onGlass(px, py, n);
    const float a = atan2f(n[0], n[2]) / ax, b = atan2f(n[1], n[2]) / ay;
    u = a * (1 + TV.yoke * b * b);
    v = b * (1 + TV.yoke * a * a);
}
