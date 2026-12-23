// ui_scene.h - part of struct UI: the room with the lights in it, as a panel beside the painting, and the capture screen.
bool sceneOn = false; float sceneX = 14, sceneY = 14; static const int SCENEW = 330, SCENEH = 480; Rect roomR = {}; int roomGrab = -1; v2 roomOff = {}, roomFrom = {}; // roomGrab: -1 walks around, 0 to 3 moves a light, 4 the spot it points at
Rect sceneBox() { const Rect c = center(); return { c.x + sceneX * s, c.y + sceneY * s, SCENEW * s, SCENEH * s }; }
void askScene() { sceneOn = !sceneOn; if (sceneOn && refShown() && refX < 200) sceneX = center().w / s - SCENEW - 14; }
u32 lightColor(const Light& l) { const RGB c = colorOf(l); const float m = tmax(1e-3f, tmax(c.r, tmax(c.g, c.b))); return packRGB({ c.r / m, c.g / m, c.b / m }); }

// The 3D view. Lights are taken hold of and moved; anywhere else walks around the easel.
void roomView(Rect r) {
    Scene& sc = a.scene; roomR = r; a.roomW = (int)r.w; a.roomH = (int)r.h; const float S = App::sheetW(); const Looker k = a.room.look(S, r.w, r.h); shadow(r, 4); quad({ r.x, r.y }, { r.x + r.w, r.y }, { r.x + r.w, r.y + r.h }, { r.x, r.y + r.h }, { 0, 0 }, { 1, 0 }, { 1, 1 }, { 0, 1 }, rgba(255, 255, 255), -3, 0, 0, 0);
    auto put = [&](v3 p, v2& o) { float x, y; if (!k.see(p, x, y)) return false; o = { r.x + r.w * (x + 1) / 2, r.y + r.h * (y + 1) / 2 }; return true; }; auto keep = [&](v2 p) { const float e = 9 * s; return v2{ clampv(p.x, r.x + e, r.x + r.w - e), clampv(p.y, r.y + e, r.y + r.h - e) }; };
    auto spot = [&](const Light& l) { return l.kind ? placeOf(l, S) : toward(l) * (1.15f * S); }; auto target = [&](const Light& l) { return l.kind == SPOT ? v3{ l.aimX * S, l.aimY * S, 0 } : v3{ 0, 0, 0 }; };
    v2 at[Scene::MOST + 1] = {}; bool seen[Scene::MOST + 1] = {}; for (int i = 0; i < sc.n; i++) if ((seen[i] = put(spot(sc.l[i]), at[i]))) at[i] = keep(at[i]); Light& cur = sc.l[sc.pick]; if (cur.kind == SPOT) seen[4] = put(target(cur), at[4]);
    const int i = ++id; const bool got = hit(r, i); int near_ = -1; float best = 15 * s; if (hot == i || got) for (int j = 0; j <= Scene::MOST; j++) if (seen[j]) { const float d = len(at[j] - m); if (d < best) { best = d; near_ = j; } }
    if (hot == i) late = near_ == 4 ? "Where the spot points. Drag it over the canvas." : near_ >= 0 ? "Drag the light to move it through the room." : "Drag to walk around the easel, wheel to step closer.";
    if (got) { roomGrab = near_; roomFrom = m; if (near_ >= 0) { roomOff = at[near_] - m; if (near_ < 4) sc.pick = near_; } }
    if (act == i && down && (m.x != roomFrom.x || m.y != roomFrom.y)) {
        const v2 q = m + roomOff; const v3 d = k.ray((q.x - r.x) / r.w * 2 - 1, (q.y - r.y) / r.h * 2 - 1);
        if (roomGrab < 0) { a.room.turn = clampv(a.room.turn - (m.x - roomFrom.x) * .009f / s, -1.45f, 1.45f); a.room.lift = clampv(a.room.lift + (m.y - roomFrom.y) * .007f / s, -.15f, 1.35f); }
        else if (roomGrab == 4) { if (d.z < -1e-3f) { const float t = -k.eye.z / d.z; cur.aimX = clampv((k.eye.x + d.x * t) / S, -SHAPEW[a.shapeId] / S / 2, SHAPEW[a.shapeId] / S / 2); cur.aimY = clampv((k.eye.y + d.y * t) / S, -SHAPEH[a.shapeId] / S / 2, SHAPEH[a.shapeId] / S / 2); } }
        else if (roomGrab < sc.n) { // it stays as far from the viewer as it was
            Light& l = sc.l[roomGrab]; const float t = dot(spot(l) - k.eye, k.az); v3 p = k.eye + d * t; p.z = tmax(p.z, .04f * S); const float was = l.dist; standAt(l, p, S); if (!l.kind) { l.dist = was; l.ht = tmax(l.ht, 8.0f); } }
        roomFrom = m;
    }
    for (int j = 0; j < sc.n; j++) {
        if (!seen[j]) continue; const Light& l = sc.l[j]; const bool on = j == sc.pick; const u32 c = l.on ? lightColor(l) : rgba(90, 88, 84); v2 t; if (on && put(target(l), t)) { const v2 g = t - at[j]; const float n = len(g); for (float u = 12 * s; u < n - 5 * s; u += 9 * s) line(at[j] + g * (u / n), at[j] + g * (tmin(u + 4 * s, n) / n), 1.2f * s, rgba(255, 255, 255, 150)); }
        const float R = (on ? 9 : 7) * s; const Rect q = { at[j].x - R, at[j].y - R, 2 * R, 2 * R }; if (l.on) shadow(q, on ? 9.0f : 6.0f, c); shadow(q, 1.5f, on ? C_PICK : rgba(20, 10, 26)); box(q, c); char b[4] = { (char)('1' + j), 0 }; textC({ at[j].x - R, at[j].y - R, 2 * R, 2 * R }, b, C_INK);
    }
    if (seen[4]) knob(at[4], 3.5f * s);
}
// Two sliders side by side
static Rect halfOf(float x, float y, float w, int side, float h) { const float g = w * .05f, k = (w - g) / 2; return { x + side * (k + g), y, k, h }; }
void lightsUi(float x, float y, float w) {
    Scene& sc = a.scene; roomView({ floorf(x), floorf(y), floorf(w), floorf(196 * s) }); y += 204 * s; char b[48]; const float bh = 23 * s; float q = x;
    for (int i = 0; i < sc.n; i++) { snprintf(b, 48, "%d", i + 1); if (button({ q, y, 30 * s, bh }, b, sc.pick == i, "Pick a light. The first one is the lamp of the bottom bar.")) sc.pick = i; q += 34 * s; }
    if (sc.n < Scene::MOST && button({ q, y, 50 * s, bh }, "+ Add", false, "Puts another light in the room.")) { Light n; n.kind = sc.n == 1 ? SOFTBOX : BULB; n.ang = fmodf(sc.l[sc.n - 1].ang + 95, 360.0f); n.ht = 38; n.power = .6f; n.kelvin = sc.n == 1 ? 6500 : 3000; n.size = n.kind == SOFTBOX ? .18f : .02f; sc.pick = sc.n; sc.l[sc.n++] = n; }
    Light& l = sc.l[sc.pick]; if (sc.n > 1 && button({ x + w - 66 * s, y, 66 * s, bh }, "Remove")) { for (int i = sc.pick; i + 1 < sc.n; i++) sc.l[i] = sc.l[i + 1]; sc.n--; sc.l[sc.n] = Light(); sc.pick = tmin(sc.pick, sc.n - 1); } if (button({ x + w - 66 * s - 46 * s, y, 42 * s, bh }, l.on ? "On" : "Off", l.on != 0)) l.on = !l.on; y += 28 * s;
    static const char* KT[NKIND] = { "Far away, like the sun or a window: the same everywhere on the canvas.", "A bare bulb. Bright close by, and it falls off with distance.", "A large soft panel facing the canvas. Soft shadows, broad shine.", "A cone of light. Drag the white square to point it." }; for (int i = 0; i < NKIND; i++) { const float k = (w - 12 * s) / 4; if (button({ x + i * (k + 4 * s), y, k, bh }, KINDNAME[i], l.kind == i, KT[i]) && l.kind != i) { l.kind = i; l.size = i == SOFTBOX ? .18f : .02f; } } y += 29 * s;
    const float h = 31 * s, st = 35 * s, mm = App::sheetW() / 5; snprintf(b, 48, "%.0f%%", l.power * 100); slider(halfOf(x, y, w, 0, h), "Power", b, l.power, 0, 4, 2); snprintf(b, 48, "%.0f K", l.kelvin); if (slider(halfOf(x, y, w, 1, h), "Warmth", b, l.kelvin, 1800, 12000, 1.6f, "The color of what glows. 2700 is a light bulb, 6500 daylight, 10000 blue sky.") && fabsf(l.kelvin - 6500) < 180) l.kelvin = 6500; y += st;
    snprintf(b, 48, "%.0f deg", l.ang); slider(halfOf(x, y, w, 0, h), "Side", b, l.ang, 0, 360, 1, "Which side it stands on. 270 is above."); snprintf(b, 48, "%.0f deg", l.ht); slider(halfOf(x, y, w, 1, h), "Height", b, l.ht, 8, 89, 1, "Low, raking light shows every ridge."); y += st;
    if (l.kind == FARLIGHT) { snprintf(b, 48, l.haze < .5f ? "sharp" : "%.0f deg", l.haze); slider(halfOf(x, y, w, 0, h), "Haze", b, l.haze, 0, 50, 1.4f, "Clear sun has sharp shadows, an overcast sky soft ones."); } else { snprintf(b, 48, "%.0f mm", l.dist * mm); slider(halfOf(x, y, w, 0, h), "Distance", b, l.dist, .12f, 4, 2, "Half as far is four times as bright."); if (l.kind == SPOT) { snprintf(b, 48, "%.0f deg", l.beam * 2); slider(halfOf(x, y, w, 1, h), "Beam", b, l.beam, 4, 60); } else { snprintf(b, 48, "%.0f mm", l.size * 2 * mm); slider(halfOf(x, y, w, 1, h), "Size", b, l.size, .01f, .8f, 2, "A larger light has softer shadows and a broader shine."); } }
    y += st; snprintf(b, 48, l.gel < .005f ? "none" : "%.0f%%", l.gel * 100); slider(halfOf(x, y, w, 0, h), "Color gel", b, l.gel, 0, 1, 1, "A sheet of colored plastic in front of the light."); { const Rect r = halfOf(x, y, w, 1, h); static const char* HN[6] = { "red", "yellow", "green", "cyan", "blue", "magenta" }; slider(r, "Its color", HN[(int)(l.hue + .5f) % 6], l.hue, 0, 5.99f); } y += st;
    snprintf(b, 48, "%.0f%%", sc.room * 100); slider(halfOf(x, y, w, 0, h), "Room light", b, sc.room, 0, 2, 1, "What comes from everywhere at once. Turn it down for drama."); bool used = sc.adapt != 0; const Rect r = halfOf(x, y, w, 1, h); check({ r.x, r.y + 5 * s, r.w, 20 * s }, "Eyes adapt", used, "More light than usual does not blind you. Turn it off to let bright spots burn out."); sc.adapt = used;
}
void scenePanel() {
    if (!sceneOn) return; keepIn(sceneX, sceneY, SCENEW, SCENEH); const Rect r = sceneBox(); sheet(r); if (title(r, "Scene", sceneX, sceneY)) { sceneOn = false; return; }
    if (button({ r.x + r.w - 96 * s, r.y + 6 * s, 62 * s, 20 * s }, "Reset")) a.scene = Scene(); lightsUi(r.x + 12 * s, r.y + 34 * s, r.w - 24 * s);
}
// The wheel over the room steps closer or back
bool wheelRoom(float d) { if ((!sceneOn && !cap) || !roomR.has(m)) return false; a.room.dist = clampv(a.room.dist * powf(.9f, d), 1.4f, 7.0f); return true; }

// ---- the capture screen: time stands still, and the picture is taken with any lens and light ------------------------------
bool cap = false, wantCapture = false, wantExport = false, keepLights = false, hasLast = false, lookGlass = false; int expType = 1, expPer = 1; Scene easel, lastScene; Shot lastShot; float capZoom = 1; v2 capPan = {}, capFrom = {}; bool capMoved = false, capPress = false, shut = false; Rect capR = {}; int curveK = 0, curveAt = -1; std::vector<float> hist; int histOf = -1;
void askCapture() { if (!cap) wantCapture = true; }
void openCapture() {
    wantCapture = false; if (cap || live) return; help = fresh = gallery = false; drop = false; a.freeze(true); cap = true; easel = a.scene; a.shot = Shot(); capZoom = 1; capPan = {}; keepLights = false; act = 0; curveAt = -1; histOf = -1; while (expPer > 1 && !a.canPic(expPer)) expPer /= 2;
}
// The lights as they were, whichever of them is picked now
bool easelLights() const { Scene q = a.scene; q.pick = easel.pick; return q.same(easel); }
void closeCapture() { shut = false; if (!cap) return; if (!a.shot.plain() || !easelLights()) { lastShot = a.shot; lastScene = a.scene; hasLast = true; } if (!keepLights) a.scene = easel; cap = capPress = false; a.bare = false; a.freeze(false); a.roomW = 0; act = 0; }
// The whole picture on the screen, before it is cut to the space there is
Rect capRect() { const float w = SHAPEW[a.shapeId], h = SHAPEH[a.shapeId], k = tmin((capR.w - 40 * s) / w, (capR.h - 40 * s) / h) * capZoom; return { floorf(capR.x + capR.w / 2 + capPan.x - w * k / 2), floorf(capR.y + capR.h / 2 + capPan.y - h * k / 2), w * k, h * k }; }
void capZoomAt(float d) { const Rect r = capRect(); const float fitW = r.w / capZoom, top = tmin(tmax(4.0f, 6 * a.picW() / (fitW * a.shot.zoom)), 40000 / fitW), z = clampv(capZoom * powf(1.2f, d), 1.0f, top), g = z / capZoom; const v2 mid = { capR.x + capR.w / 2 + capPan.x, capR.y + capR.h / 2 + capPan.y }; const v2 n = m + (mid - m) * g; capPan = { n.x - capR.x - capR.w / 2, n.y - capR.y - capR.h / 2 }; capZoom = z; if (z == 1) capPan = {}; }
bool wheelCap(float d) { if (!cap) return false; if (!wheelRoom(d) && capR.has(m)) capZoomAt(d); return true; }

void curveBox(Rect r) {
    Shot& t = a.shot; Curve& c = t.c[curveK]; box(r, C_WELL); for (int i = 1; i < 4; i++) { box({ r.x + r.w * i / 4, r.y, 1, r.h }, C_LINE); box({ r.x, r.y + r.h * i / 4, r.w, 1 }, C_LINE); }
    // how much of the picture is how bright, dark on the left
    if (hist.size() == 256) for (int k = curveK ? curveK - 1 : 0; k < (curveK ? curveK : 3); k++) { const u32 col = k == 0 ? rgba(200, 80, 70, 90) : k == 1 ? rgba(80, 170, 80, 90) : rgba(80, 110, 210, 90); for (int i = 0; i < 64; i++) { const float h = hist[i * 4 + k] * r.h * .92f; box({ r.x + r.w * i / 64, r.y + r.h - h, r.w / 64 + .5f, h }, col); } }
    const int i = ++id; const bool got = hit(r, i); auto put = [&](v2 p) { return v2{ r.x + p.x * r.w, r.y + r.h - p.y * r.h }; }; const v2 q = { clampv((m.x - r.x) / r.w, 0.0f, 1.0f), clampv(1 - (m.y - r.y) / r.h, 0.0f, 1.0f) }; int near_ = -1; float best = 11 * s; for (int j = 0; j < c.n; j++) { const float d = len(put(c.p[j]) - m); if (d < best) { best = d; near_ = j; } }
    if (hot == i) tip = "Click to add a point, drag it, right-click to take it off."; if (got) curveAt = near_ >= 0 ? near_ : c.add({ q.x, q.y }); if (act == i && down && curveAt >= 0 && curveAt < c.n) c.move(curveAt, q); if (!down) curveAt = -1; if (right && r.has(m) && near_ >= 0) c.drop(near_);
    static const u32 CC[4] = { C_TEXT, rgba(205, 72, 62), rgba(52, 140, 74), rgba(68, 98, 205) }; for (int k = 0; k < 4; k++) { if (k != curveK && t.c[k].plain()) continue; v2 p = put({ 0, t.c[k].at(0) }); const int N = 48; for (int j = 1; j <= N; j++) { const v2 e = put({ (float)j / N, t.c[k].at((float)j / N) }); line(p, e, (k == curveK ? 2 : 1.2f) * s, k == curveK ? CC[k] : fade(CC[k], .5f)); p = e; } }
    for (int j = 0; j < c.n; j++) knob(put(c.p[j]), 3.5f * s);
}
// Reads the finished preview back and counts its shades
void count() {
    if (histOf == a.shotNo || down || a.shotNo == 0 || !a.vk.shotI.i || a.vk.shotI.w != a.see.w) return; histOf = a.shotNo; std::vector<u8> px; a.vk.layerIO(a.vk.shotI, 0, px, false, 4); const int w = a.vk.shotI.w, h = a.vk.shotI.h, x0 = tmax(0, (int)-a.see.x0 + 1), y0 = tmax(0, (int)-a.see.y0 + 1), x1 = tmin(w, (int)(a.see.pw - a.see.x0) - 1), y1 = tmin(h, (int)(a.shotH(a.see.pw) - a.see.y0) - 1);
    hist.assign(256, 0); for (int y = y0; y < y1; y += 2) for (int x = x0; x < x1; x += 2) { const u8* p = &px[((size_t)y * w + x) * 4]; for (int k = 0; k < 3; k++) hist[(p[k] >> 2) * 4 + k]++; } std::vector<float> v; for (float f : hist) if (f > 0) v.push_back(f); if (v.empty()) return; std::sort(v.begin(), v.end()); const float top = tmax(1.0f, v[(size_t)((v.size() - 1) * .97f)]) * 1.15f; for (float& f : hist) f = sqrtf(tmin(1.0f, f / top));
}
// The choices for a video of the painting being made (video.h)
int filmTall = 1080, filmLong = 1; bool filmBrush = true, filmBench = true; double filmSpan = 0; size_t filmSeen = ~(size_t)0;
static float filmSecs(int i) { static const float S[5] = { 15, 30, 60, 180, 0 }; return S[clampv(i, 0, 4)]; }
bool filmable() const { return a.rec.on && a.rec.strokes > 0; }
void filmRow(float q, float by, float bh, Rect o) {
    char b[96]; static const int TALL[3] = { 720, 1080, 2160 }; static const char* TN[3] = { "720p", "1080p", "4K" }; for (int i = 0; i < 3; i++) { if (button({ q, by, 47 * s, bh }, TN[i], filmTall == TALL[i])) filmTall = TALL[i]; q += 50 * s; } q += 7 * s;
    static const char* LN[5] = { "15 s", "30 s", "1 min", "3 min", "Real time" }; if (button({ q, by, 72 * s, bh }, LN[filmLong], false, "How long the video may get. Click for the next one. Waits and pauses are cut short in all of them.")) filmLong = (filmLong + 1) % 5; q += 79 * s;
    if (button({ q, by, 48 * s, bh }, "Brush", filmBrush, "Shows the tool at work.")) filmBrush = !filmBrush; q += 51 * s; if (button({ q, by, 48 * s, bh }, "Tools", filmBench, "Beside the picture: the tool, its paint, the palette and the stroke count.")) filmBench = !filmBench; q += 54 * s;
    if (filmSeen != a.rec.log.size()) { filmSeen = a.rec.log.size(); filmSpan = a.rec.span(); } const float rest = 77 / 30.0f, secs = filmSecs(filmLong); const int n = (int)((secs > 0 ? tmin(filmSpan, (double)secs - rest) : filmSpan) + rest + .5f); snprintf(b, 96, "%d:%02d", n / 60, n % 60); const float ty = o.y + o.h / 2; text(q, ty - 3 * s, b, C_TEXT); snprintf(b, 96, a.rec.strokes == 1 ? "%d stroke" : "%d strokes", a.rec.strokes); text(q, ty + 14 * s, b, C_DIM);
    if (button({ o.x + o.w - 14 * s - 98 * s, by, 98 * s, bh }, "Make video", true, "Choose a name, and the painting is painted once more.")) wantExport = true;
}
// Everything that can go wrong with a picture (shaders\wear.glsl)
bool wearTab = false;
void wearPage(float x, float z, float w) {
    Shot& t = a.shot; char b[32]; const float tw = (w - 8 * s) / 3, h = 30 * s, st = 34 * s; text(x, z, "Start from", C_DIM, 1); z += 8 * s; for (int i = 0; i < NWORN; i++) if (button({ x + (i % 3) * (tw + 4 * s), z + (i / 3) * 25 * s, tw, 22 * s }, WORNNAME[i], !i && !t.worn(), i ? 0 : "Takes all of it off again.")) setWear(t, i); z += 54 * s;
    if (button({ x, z, w, 24 * s }, "Another arrangement", false, "The same amount of everything, in other places.")) t.mess = t.mess % 997 + 1; z += 42 * s;
    for (auto& g : WEARGROUP) { text(x, z, g.n, C_DIM, 1); z += 7 * s; for (int i = g.from; i < g.to; i++) { snprintf(b, 32, t.wear[i] < .005f ? "none" : "%.0f%%", t.wear[i] * 100); if (slider(halfOf(x, z + (i - g.from) / 2 * st, w, (i - g.from) & 1, h), WEAR[i].n, b, t.wear[i], 0, 1, 1, WEAR[i].tip) && t.wear[i] < .015f) t.wear[i] = 0; } z += (g.to - g.from + 1) / 2 * st + 14 * s; }
}
void capturePage() {
    Shot& t = a.shot; const float PW = floorf(330 * s), x = 12 * s, w = PW - 24 * s, BH = floorf(58 * s), xr = W - PW + 12 * s; char b[160]; capR = { PW, 0, W - 2 * PW, H - BH }; const Rect pr = capRect();
    // the picture itself, one pixel of it to one of the screen
    a.see = { capR.x - pr.x, capR.y - pr.y, pr.w, (int)capR.w, (int)capR.h }; quad({ capR.x, 0 }, { capR.x + a.see.w, 0 }, { capR.x + a.see.w, (float)a.see.h }, { capR.x, (float)a.see.h }, { 0, 0 }, { 1, 0 }, { 1, 1 }, { 0, 1 }, rgba(255, 255, 255), -4, 0, 0, 0);
    { const int i = ++id; if (hit(capR, i)) { capFrom = m; capMoved = false; capPress = true; } if (act == i && down) { const v2 d = m - capFrom; if (capMoved || len(d) > 4 * s) { capMoved = true; if (capZoom > 1) capPan = capPan + d; else if (t.zoom > 1) { const float room = 1 - 1 / t.zoom; t.atX = clampv(t.atX - 2 * d.x / pr.w / t.zoom / room, -1.0f, 1.0f); t.atY = clampv(t.atY - 2 * d.y / pr.h / t.zoom / room, -1.0f, 1.0f); } capFrom = m; } }
      const Camera k(t, SHAPEW[a.shapeId], SHAPEH[a.shapeId]); if (capPress && !down && !capMoved && t.lens && pr.has(m)) { v2 c; if (k.toCanvas((m.x - pr.x) / pr.w * 2 - 1, (m.y - pr.y) / pr.h * 2 - 1, c)) { t.focusX = clampv(c.x / (SHAPEW[a.shapeId] / 2), -1.0f, 1.0f); t.focusY = clampv(c.y / (SHAPEH[a.shapeId] / 2), -1.0f, 1.0f); say("In focus here now"); } } if (!down) capPress = false; }
    // left: the room
    box({ 0, 0, PW, (float)H }, C_PANEL); cast({ 0, 0, PW, (float)H }, 1); text(text(x, 32 * s, "Capture", C_TEXT, 2) + 14 * s, 32 * s, "Time stands still", C_DIM); lightsUi(x, 46 * s, w); float y = 46 * s + 450 * s; check({ x, y, w, 20 * s }, "Keep these lights on the easel", keepLights, "Otherwise the easel gets its own lights back when you return."); y += 48 * s;
    text(x, y, "Start from", C_DIM, 1); y += 8 * s; const float hw = (w - 6 * s) / 2; if (button({ x, y, hw, 26 * s }, "As on the easel", t.plain() && easelLights(), "The canvas just as you see it while painting.")) { t = Shot(); const int p = a.scene.pick; a.scene = easel; a.scene.pick = tmin(p, a.scene.n - 1); } if (hasLast && button({ x + hw + 6 * s, y, hw, 26 * s }, "Last capture", false, "The lens, the lights and the look of last time.")) { t = lastShot; a.scene = lastScene; } y += 44 * s;
    // right: lens, look, curves
    box({ W - PW, 0, PW, (float)H }, C_PANEL); cast({ W - PW, 0, PW, (float)H }, -1); for (int i = 0; i < 2; i++) { const float tw_ = (w - 6 * s) / 2; if (button({ xr + i * (tw_ + 6 * s), 10 * s, tw_, 25 * s }, i ? "Wear and accidents" : "Lens and look", wearTab == (i == 1), i ? "Dust, smears, folds, cracks, bad light: what can go wrong with a picture. The painting stays as it is." : "The camera, and how the picture is developed.")) wearTab = i == 1; }
    if (wearTab) wearPage(xr, 60 * s, w); else {
    float z = 43 * s; const float tw = (w - 8 * s) / 3, h = 30 * s, st = 34 * s; for (int i = 0; i < NLENS; i++) if (button({ xr + (i % 3) * (tw + 4 * s), z + (i / 3) * 25 * s, tw, 22 * s }, LENSNAME[i], t.lens == i, LENSTIP[i])) setLens(t, i); z += 81 * s;
    snprintf(b, 160, "%.2fx", t.zoom); if (slider(halfOf(xr, z, w, 0, h), "Closer", b, t.zoom, 1, 10, 2, "Takes in less of the canvas. Drag the picture to choose which part.") && t.zoom < 1.03f) { t.zoom = 1; t.atX = t.atY = 0; } snprintf(b, 160, "%.0f%%", t.dark * 100); slider(halfOf(xr, z, w, 1, h), "Dark corners", b, t.dark, 0, 1.5f); z += st;
    if (t.lens) {
        snprintf(b, 160, "%.0f mm", t.mm); slider(halfOf(xr, z, w, 0, h), "Focal length", b, t.mm, 18, 200, 1.6f, "Short lenses come close and stretch what is near, long ones stand back and flatten."); snprintf(b, 160, "f/%.1f", t.stop); slider(halfOf(xr, z, w, 1, h), "Aperture", b, t.stop, 1.2f, 32, 2.2f, "A low number gives a thin slice in focus. Click the picture to say where."); z += st;
        snprintf(b, 160, "%.0f deg", t.turn); if (slider(halfOf(xr, z, w, 0, h), "Camera side", b, t.turn, -65, 65) && fabsf(t.turn) < 2) t.turn = 0; snprintf(b, 160, "%.0f deg", t.lift); if (slider(halfOf(xr, z, w, 1, h), "Camera up", b, t.lift, -50, 65) && fabsf(t.lift) < 2) t.lift = 0; z += st;
        snprintf(b, 160, "%.0f%%", t.bend * 100); if (slider(halfOf(xr, z, w, 0, h), "Bent lines", b, t.bend, -.15f, .30f) && fabsf(t.bend) < .008f) t.bend = 0; snprintf(b, 160, "%.0f%%", t.fringe * 100); slider(halfOf(xr, z, w, 1, h), "Color fringes", b, t.fringe, 0, 2); z += st; snprintf(b, 160, "%.0f%%", t.edge * 100); slider(halfOf(xr, z, w, 0, h), "Soft corners", b, t.edge, 0, 1.2f); z += st;
    } else { wrap(xr, z + 14 * s, w, "No lens, no perspective: every spot straight on. Pick a lens to walk around the canvas, turn it and throw parts out of focus.", C_DIM); z += 4 * st; }
    z += 14 * s; text(xr, z, "Look", C_DIM, 1); z += 8 * s; for (int i = 0; i < NLOOK; i++) if (button({ xr + (i % 3) * (tw + 4 * s), z + (i / 3) * 25 * s, tw, 22 * s }, LOOKNAME[i])) setLook(t, i); z += 55 * s;
    struct Dial { const char* n; float* v; float lo, hi, still, snap; const char* tip; }; const Dial D[12] = { { "Exposure", &t.expo, -2, 2, 0, .06f, "In stops: +1 is twice the light." }, { "Warmth", &t.warm, -1, 1, 0, .04f, 0 }, { "Contrast", &t.con, -1, 1, 0, .04f, 0 }, { "Saturation", &t.sat, 0, 2, 1, .04f, 0 }, { "Tint", &t.tint, -1, 1, 0, .04f, "Greener to the left, more magenta to the right." }, { "Faded blacks", &t.fade, 0, 1, 0, 0, 0 },
        { "Sharpness", &t.sharp, 0, 3, 0, 0, "Judge it zoomed in: the wheel over the picture." }, { "Its width", &t.radius, .1f, 2, .3f, .02f, "How wide an edge it works on, in mm on the canvas." }, { "Local contrast", &t.clear, -1, 1.5f, 0, .05f, "Brings out brushwork and relief, or softens them." }, { "Smoothing", &t.smooth, 0, 1, 0, 0, "Evens out weave and speckle, and keeps the edges." }, { "Glow", &t.glow, 0, 1.5f, 0, 0, 0 }, { "Film grain", &t.grain, 0, 1, 0, 0, 0 } };
    for (int i = 0; i < 12; i++) { const Dial& d = D[i]; if (i == 0) snprintf(b, 160, "%+.1f", *d.v); else if (i == 7) snprintf(b, 160, "%.2f mm", *d.v); else snprintf(b, 160, d.lo < 0 ? "%+.0f" : "%.0f%%", *d.v * 100); if (slider(halfOf(xr, z + (i / 2) * st, w, i & 1, h), d.n, b, *d.v, d.lo, d.hi, 1, d.tip) && fabsf(*d.v - d.still) < d.snap) *d.v = d.still; } z += 6 * st + 16 * s;
    text(xr, z, "Curves", C_DIM, 1); { static const char* CN[4] = { "All", "Red", "Green", "Blue" }; const float cw = 47 * s; for (int k = 0; k < 4; k++) if (button({ xr + w - (4 - k) * (cw + 3 * s) + 3 * s, z - 14 * s, cw, 20 * s }, CN[k], curveK == k)) { curveK = k; curveAt = -1; } } z += 12 * s; count(); curveBox({ xr, z, w, tmax(60 * s, H - z - 12 * s) }); }
    // below: what comes out
    const Rect o = { PW, H - BH, W - 2 * PW, BH }; box(o, C_BASE); cast(o, 0); float q = o.x + 14 * s; const float by = o.y + 15 * s, bh = 28 * s; if (button({ q, by, 130 * s, bh }, "Back to painting", false, "Time goes on. Esc does the same.")) shut = true; q += 142 * s;
    { const int i = ++id; const Rect r = { q, by, 82 * s, bh }; hit(r, i); a.bare = lookGlass = act == i && down; if (hot == i) tip = "Hold it to see the picture without lens, look and wear."; box(r, lookGlass ? C_PICK : hot == i ? C_HOT : C_BTN); textC(r, "Compare", lookGlass ? C_INK : C_TEXT); q += 98 * s; }
    static const char* T[3] = { "PNG", "JPG", "Video" }; static const char* TT[3] = { "Exact, larger file.", "Smaller file.", "Shows how the painting was made: every stroke again, in order, with this lens, look and light." }; for (int i = 0; i < 3; i++) { if (button({ q, by, 46 * s, bh }, T[i], expType == i + 1, TT[i])) { if (i == 2 && !filmable()) say(a.rec.on ? "There are no strokes yet to make a video of" : "The strokes of this painting were not recorded. New canvases are, from the first stroke"); else expType = i + 1; } q += 49 * s; } q += 9 * s; if (expType == 3 && !filmable()) expType = 1;
    if (expType == 3) { filmRow(q, by, bh, o); if (!tip) tip = late; wrap(x, y, w, tip ? tip : "The strokes are painted again while the video is made. That can take a few minutes, and Esc stops it.", tip ? C_TEXT : C_DIM); return; }
    for (int i = 0; i < 4; i++) { const int per = 1 << i; if (!a.canPic(per)) continue; snprintf(b, 160, "%dx", per); if (button({ q, by, 36 * s, bh }, b, expPer == per, per == 1 ? "One pixel for each cell of the simulation." : "Edges are smoothed between the cells. That adds pixels, not paint detail.")) expPer = per; q += 39 * s; }
    const double mp = 1e-6 * a.picW() * a.picH() * expPer * expPer; snprintf(b, 160, "%d x %d", a.picW() * expPer, a.picH() * expPer); const float ty = o.y + BH / 2; text(q + 8 * s, ty - 3 * s, b, C_TEXT); text(q + 8 * s, ty + 14 * s, mp >= 1000 ? "takes minutes" : mp >= 250 ? "about a minute" : "pixels", mp >= 250 ? C_PICK : C_DIM); if (button({ o.x + o.w - 14 * s - 116 * s, by, 116 * s, bh }, "Capture", true, "Choose a name and save the picture.")) wantExport = true;
    if (!tip) tip = late; wrap(x, y, w, tip ? tip : t.lens ? "Click the picture to put that spot in focus. The wheel looks closer." : "The wheel looks closer at the picture, and dragging moves it.", tip ? C_TEXT : C_DIM);
}
