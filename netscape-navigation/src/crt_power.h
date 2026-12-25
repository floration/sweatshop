// crt_power.h - the power button: what the tube does when it is switched off and on. No Vulkan in here.
//
// Off: the coils that spread the beam over the screen lose their current in a tenth of a second, the high voltage and the hot
// cathodes last for seconds. So the picture falls together to a line and then to a spot, and because all of the beam now lands in
// one place, that spot is far brighter than the picture was. It fades when the charge in the glass has run out.
// On: a cold cathode sends no electrons, so nothing can be seen for a moment. Then the picture comes slowly, red first and blue last,
// and a little too large, because the high voltage is not up yet and a slow beam is easy to bend.
#pragma once

static double crtClock() { return g_crtNow >= 0 ? g_crtNow : nowMs() / 1000; }

static struct {
    bool on = true;
    double at = -1e9;                                      // when the button was pressed last, in seconds
    float heat = 1, level = 1;                             // of the cathodes, 0..1, and how bright the picture was, at that moment
} POWER;

static float ease(float a, float b, float x) { x = clampv((x - a) / (b - a), 0.f, 1.f); return x * x * (3 - 2 * x); }
static float powerHeat(double now) {
    const float t = (float)clampv(now - POWER.at, 0., 1e6);
    return POWER.on ? 1 - (1 - POWER.heat) * expf(-t / 1.6f) : POWER.heat * expf(-t / 5);
}

// What the electron beam does now
struct TubeBeam {
    enum { SCANS, FALLS, DARK } state = SCANS;
    float w = 1, h = 1;                                    // size of the picture, 1 = normal
    float spot = 0;                                        // radius of the beam in picture heights, while the picture falls together
    float gun[3] = { 1, 1, 1 };                            // current of red, green, blue
    float blur = 1;                                        // width of the scan lines, 1 = normal
};
static TubeBeam powerBeam(double now) {
    TubeBeam b;
    if (TV.show_cabinet < .5f) return b;                   // no cabinet, no button
    const float t = (float)clampv(now - POWER.at, 0., 1e6);
    if (POWER.on) {
        if (t > 12) return b;
        const float heat = powerHeat(now), volts = ease(.10f, .60f, t);
        for (int k = 0; k < 3; k++) {
            static const float LATE[3] = { 0, .10f, .22f };
            b.gun[k] = ease(.45f, .95f, heat - LATE[k] * (1 - heat)) * volts;
        }
        b.w = b.h = 1 + .05f * (1 - b.gun[1]);
        b.blur = 1 + .8f * (1 - b.gun[1]);
        return b;
    }
    if (t > 5 || POWER.level <= 0) { b.state = TubeBeam::DARK; return b; }
    auto fall = [](float x, float ms) { x = std::max(x, 0.f) * 1000 / ms; return std::max(expf(-x * x), .004f); };
    b.state = TubeBeam::FALLS;
    b.h = fall(t, 75);
    b.w = fall(t - .05f, 150);
    b.spot = .0008f + .0020f * ease(.02f, .18f, t) + .0062f * ease(.3f, 1.8f, t);      // with the voltage goes the focus
    for (float& g : b.gun) g = POWER.level * expf(-std::max(t - .30f, 0.f) / .17f);
    return b;
}
static bool powerLed(double now) { return POWER.on || now - POWER.at < .45; }   // the capacitors of the supply feed it a moment longer
static void powerPress(double now) {
    const float heat = powerHeat(now), level = POWER.on ? powerBeam(now).gun[1] : 0;
    POWER.heat = heat; POWER.level = level; POWER.on = !POWER.on; POWER.at = now;
}
static bool tvOff() { return !POWER.on && g_crt && TV.show_cabinet >= .5f; }

// Half the width of the cabinet in a window that is hw half screen heights wide to each side, and whether loudspeakers and the button
// fit in. crt_solid.glsl has the same places for the button and the light: change both
static float cabinetHalf(float hw) { return std::min(hw, TUBE_ASP + .46f); }
static bool cabinetWide(float cab) { return cab > TUBE_ASP + .34f; }
struct Spot { float x0, y0, x1, y1; bool side; };          // in window dots; side: the real button. Otherwise it is the power light under the screen
static Spot powerSpot(float w, float h) {
    float ox, oy, sw, sh;
    fitPicture(w, h, ox, oy, sw, sh);
    const float cab = cabinetHalf(w / sh), inside = TUBE_ASP + .150f, k = sh / 2;
    const bool side = cabinetWide(cab);
    const float x = side ? (inside + cab) / 2 : TUBE_ASP * .90f, y = side ? .66f : 1 + TUBE_PAST + .021f;
    const float a = side ? std::min(.075f, (cab - inside) * .5f * .45f) : .035f, b = side ? .040f : .035f;
    const float cx = ox + sw / 2, cy = oy + k;
    return { cx + (x - a) * k, cy + (y - b) * k, cx + (x + a) * k, cy + (y + b) * k, side };
}
