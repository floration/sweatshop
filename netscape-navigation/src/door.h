// door.h - the way from the glass to the power button. The pointer is held on the glass, but a button nobody can reach is no use:
// push against the right edge at the height of the button for a moment, and the pointer slips out onto the cabinet. There it can only
// go to the button and back.
#pragma once

static bool onPower(float w, float h, int x, int y) {
    if (!g_crt || TV.show_cabinet < .5f || inPic(w, h, x, y)) return false;
    const Spot s = powerSpot(w, h);
    return x >= s.x0 && x <= s.x1 && y >= s.y0 && y <= s.y1;
}

struct Door { bool open = false; double since = 0; };
static const double DOOR_MS = 150;                         // so long the pointer has to push

// Once per frame while the pointer is held. True: the door is open, and the pointer may be anywhere in area (window dots)
static bool doorTick(Door& d, float w, float h, int x, int y, bool down, double now, RECT& area) {
    const Spot s = powerSpot(w, h);
    if (!g_crt || TV.show_cabinet < .5f || !s.side) { d = Door(); return false; }
    const float mid = (s.y0 + s.y1) / 2, reach = (s.y1 - s.y0) * 1.4f;
    const bool in = inPic(w, h, x, y);
    const bool pushes = in && !inPic(w, h, x + 6, y) && x > w / 2 && fabsf(y - mid) < reach && !down;
    if (d.open) d.open = !in || pushes;
    else if (pushes) { if (d.since == 0) d.since = now; d.open = now - d.since >= DOOR_MS; }
    if (!d.open) { if (!pushes) d.since = 0; return false; }
    float ox, oy, sw, sh;
    fitPicture(w, h, ox, oy, sw, sh);
    const LONG right = (LONG)std::min(w, s.x1 + 8);
    if (in) area = { (LONG)ox, (LONG)oy, right, (LONG)(oy + sh) };
    else area = { (LONG)(ox + sw / 2), (LONG)(mid - reach), right, (LONG)(mid + reach) };
    return true;
}
