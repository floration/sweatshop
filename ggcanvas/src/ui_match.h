// ui_match.h - part of struct UI: the reference picture beside or over the canvas, and the panel that finds the tubes for a color.
// Both panels float over the canvas and can be dragged by their title.
Reference ref; bool refOn = false, refCast = false, refGrid = false, wantRef = false; float refAlpha = .45f, refX = 14, refY = 14, refW = 300; v2 grabAt = {}; // places and sizes at interface size 1, from the corner of the canvas area
bool mixOn = false, drop = false, wantSample = false; v2 sampleC = {}; float mixX = -1, mixY = 0; RGB want = { .30f, .17f, .10f }; float hsv[3] = {}; Recipe rec; bool stale = true; double solvedAt = -9; int solvedFor = -1; const char* late = 0;
static const int MIXW = 330, MIXH = 356;
float refH() const { return 32 + (refW - 20) * ref.h / tmax(1, ref.w) + 74; }
Rect refBox() { const Rect c = center(); return { c.x + refX * s, c.y + refY * s, refW * s, refH() * s }; }
Rect mixBox() { const Rect c = center(); if (mixX < 0) { mixX = c.w / s - MIXW - 14; mixY = c.h / s - MIXH - 14; } return { c.x + mixX * s, c.y + mixY * s, MIXW * s, MIXH * s }; }
bool refShown() const { return refOn && ref.w > 0; }
// Is this point on one of the panels, so that it cannot paint?
bool over(v2 p) { return p.x < 226 * s || p.x > W - 356 * s || p.y > H - 96 * s || (refShown() && refBox().has(p)) || (mixOn && mixBox().has(p)) || (sceneOn && sceneBox().has(p)) || (frameOn && frameBox().has(p)); }
void keepIn(float& x, float& y, float w, float h) { const Rect c = center(); x = clampv(x, 0.0f, tmax(0.0f, c.w / s - w)); y = clampv(y, 0.0f, tmax(0.0f, c.h / s - h)); }

static void toHsv(RGB c, float o[3]) { const float r = toGamma(c.r), g = toGamma(c.g), b = toGamma(c.b), hi = tmax(r, tmax(g, b)), lo = tmin(r, tmin(g, b)), d = hi - lo; o[2] = hi; o[1] = hi > 0 ? d / hi : 0; if (d > 1e-4f) { float h = hi == r ? (g - b) / d : hi == g ? 2 + (b - r) / d : 4 + (r - g) / d; o[0] = h < 0 ? h + 6 : h; } }
static RGB hue(float h) { return { clampv(fabsf(h - 3) - 1, 0.0f, 1.0f), clampv(2 - fabsf(h - 2), 0.0f, 1.0f), clampv(2 - fabsf(h - 4), 0.0f, 1.0f) }; }
static u32 hsvC(float h, float sa, float va) { const RGB q = hue(h); auto e = [&](float x) { return (int)(255 * va * (1 - sa + sa * x) + .5f); }; return rgba(e(q.r), e(q.g), e(q.b)); }
void wish(RGB c) { want = { clampv(c.r, 0.0f, 1.0f), clampv(c.g, 0.0f, 1.0f), clampv(c.b, 0.0f, 1.0f) }; toHsv(want, hsv); stale = true; mixOn = true; }
void wishHsv() { const RGB q = hue(hsv[0]); auto e = [&](float x) { return toLinear(hsv[2] * (1 - hsv[1] + hsv[1] * x)); }; want = { e(q.r), e(q.g), e(q.b) }; stale = true; }
void takeSample() { if (!wantSample) return; wantSample = false; float o[3]; a.vk.colorAt((int)(sampleC.x * g_Z), (int)(sampleC.y * g_Z), clampv((int)(3 * g_Z), 1, 32), o); wish({ o[0], o[1], o[2] }); }
void askMatch() { mixOn = !mixOn; drop = false; if (mixOn) toHsv(want, hsv); }
// While a color is dragged about, the recipe follows about eight times a second
// Whether the second set of tubes has its memory only counts for the next color asked for: it gets it when a recipe is put on the brush, and that recipe has to stay as it is
void solve() { const int key = (int)(a.med * 100) * 128 + a.lamp * 16 + a.type; if (key != solvedFor) stale = true; if (!stale || (down && nowSec() - solvedAt < .12)) return; rec = Mixer(a.type, a.med).find(want, a.vk.extraOn); stale = false; solvedFor = key; solvedAt = nowSec(); }
void useRecipe() { memset(a.parts, 0, sizeof a.parts); for (int i = 0; i < rec.n; i++) a.parts[rec.pig[i]] = (float)rec.parts[i]; if (rec.n) lastTube = rec.pig[0]; a.reload(true); say(dips(a.tool) ? "On the brush" : "Picked. This tool carries no paint, a brush will"); }

void picture(Rect r, Rect clip, float alpha) { const float x0 = tmax(r.x, clip.x), y0 = tmax(r.y, clip.y), x1 = tmin(r.x + r.w, clip.x + clip.w), y1 = tmin(r.y + r.h, clip.y + clip.h); if (x0 >= x1 || y0 >= y1) return; const float u0 = (x0 - r.x) / r.w, u1 = (x1 - r.x) / r.w, w0 = (y0 - r.y) / r.h, w1 = (y1 - r.y) / r.h; quad({ x0, y0 }, { x1, y0 }, { x1, y1 }, { x0, y1 }, { u0, w0 }, { u1, w0 }, { u1, w1 }, { u0, w1 }, rgba(255, 255, 255, (int)(alpha * 255 + .5f)), -2, tmax(0.0f, log2f(ref.w / r.w)), 0, 0); }
// four squares along the short side, the old way of carrying a drawing over
void squares(Rect r, Rect clip) { const float d = tmin(r.w, r.h) / 4; auto bar = [&](float x, float y, float w, float h) { const float x0 = tmax(x, clip.x), y0 = tmax(y, clip.y), x1 = tmin(x + w, clip.x + clip.w), y1 = tmin(y + h, clip.y + clip.h); if (x1 > x0 && y1 > y0) solid({ x0, y0 }, { x1, y0 }, { x1, y1 }, { x0, y1 }, w > 2 && h > 2 ? rgba(0, 0, 0, 80) : rgba(255, 255, 255, 170)); }; for (int k = 0; k < 2; k++) { const float t = k ? 1.0f : 3.0f; for (float x = 0; x <= r.w + 1; x += d) bar(r.x + x - t / 2, r.y, t, r.h); for (float y = 0; y <= r.h + 1; y += d) bar(r.x, r.y + y - t / 2, r.w, t); } }
// The part of the canvas the picture covers: all of it, in the middle, as large as fits
Rect castRect() { const float w = SHAPEW[a.shapeId] * zoom, h = SHAPEH[a.shapeId] * zoom, k = tmin(w / tmax(1, ref.w), h / tmax(1, ref.h)); return { pan.x + (w - ref.w * k) / 2, pan.y + (h - ref.h * k) / 2, ref.w * k, ref.h * k }; }
// Light thrown on the canvas. It is no paint: it is not saved, not exported, and brushes do not feel it.
void castView() { if (!refShown()) return; const Rect r = castRect(), c = center(); if (refCast) picture(r, c, refAlpha); if (refGrid) squares(r, c); }

// The bar at the top of a panel: a name, a cross, and a handle to drag it by. True when the cross was clicked.
bool title(Rect r, const char* t, float& x, float& y) {
    const Rect k = { r.x + r.w - 28 * s, r.y + 5 * s, 22 * s, 22 * s }; const int c = ++id, i = ++id; const bool shut = hit(k, c); if (drive::rec) { drive::add('b', k.x, k.y, k.w, k.h, "Close"); drive::add('a', r.x, r.y, r.w - 30 * s, 30 * s, "Title bar", "", false, "Drag it to move the panel"); } if (hit({ r.x, r.y, r.w - 30 * s, 30 * s }, i)) grabAt = { m.x / s - x, m.y / s - y }; if (act == i && down) { x = m.x / s - grabAt.x; y = m.y / s - grabAt.y; }
    text(r.x + 10 * s, r.y + 21 * s, t, C_TEXT, 1); const u32 q = hot == c ? C_TEXT : C_DIM; const float cx = k.x + 11 * s, cy = k.y + 11 * s, e = 4.5f * s; line({ cx - e, cy - e }, { cx + e, cy + e }, 1.2f * s, q, true); line({ cx - e, cy + e }, { cx + e, cy - e }, 1.2f * s, q, true); return shut;
}
void refPanel() {
    if (!refShown()) return; refW = clampv(refW, 270.0f, 900.0f); while (refH() > center().h / s && refW > 160) refW -= 4; keepIn(refX, refY, refW, refH()); const Rect r = refBox(); sheet(r); if (title(r, "Reference", refX, refY)) { refOn = false; return; }
    const Rect p = { r.x + 10 * s, r.y + 32 * s, (refW - 20) * s, (refW - 20) * s * ref.h / ref.w }; shadow(p, 4); picture(p, p, 1); if (refGrid) squares(p, p); const int i = ++id; hit(p, i); if (drive::rec) drive::add('a', p.x, p.y, p.w, p.h, "Reference picture", ref.name.c_str(), false, "Click a color in it to find its tubes"); if (hot == i) late = "Click a color in the picture, and the matching panel says which tubes make it."; if (act == i && down) { const float u = clampv((m.x - p.x) / p.w, 0.0f, .999f), t = clampv((m.y - p.y) / p.h, 0.0f, .999f); const RGB c = ref.at(u, t); if (!mixOn || c.r != want.r || c.g != want.g || c.b != want.b) wish(c); }
    float y = p.y + p.h + 8 * s; bool cast = refCast; check({ p.x, y, 132 * s, 20 * s }, "Over the canvas", cast, 0); refCast = cast; check({ p.x + 136 * s, y, 58 * s, 20 * s }, "Grid", refGrid, 0); if (button({ p.x + p.w - 52 * s, y - 1 * s, 52 * s, 22 * s }, "Other")) wantRef = true;
    y += 26 * s; char b[32]; snprintf(b, 32, "%.0f%%", refAlpha * 100); slider({ p.x, y, p.w - 24 * s, 30 * s }, "How strong, over the canvas", b, refAlpha, .05f, 1);
    // the corner sizes it
    const Rect g = { r.x + r.w - 20 * s, r.y + r.h - 20 * s, 20 * s, 20 * s }; const int k = ++id; if (drive::rec) drive::add('a', g.x, g.y, g.w, g.h, "Corner", "", false, "Drag it to size the panel"); if (hit(g, k)) grabAt = { m.x / s - refW, 0 }; if (act == k && down) refW = clampv(m.x / s - grabAt.x, 270.0f, center().w / s - refX); for (int j = 1; j < 4; j++) line({ g.x + g.w - 4 * s, g.y + g.h - (4 + j * 3.5f) * s }, { g.x + g.w - (4 + j * 3.5f) * s, g.y + g.h - 4 * s }, 1.2f * s, hot == k || act == k ? C_TEXT : C_DIM);
}
void shaded(Rect r, u32 c0, u32 c1, u32 c2, u32 c3) { const size_t at = v.size(); solid({ r.x, r.y }, { r.x + r.w, r.y }, { r.x + r.w, r.y + r.h }, { r.x, r.y + r.h }, 0); const u32 c[6] = { c0, c1, c2, c0, c2, c3 }; for (int i = 0; i < 6; i++) v[at + i].c = c[i]; }
void mixPanel() {
    if (!mixOn) return; mixBox(); keepIn(mixX, mixY, MIXW, MIXH); solve(); const Rect r = mixBox(); sheet(r); if (title(r, "Match a color", mixX, mixY)) { mixOn = drop = false; return; }
    const Rect q = { r.x + 12 * s, r.y + 34 * s, 176 * s, 128 * s }, h = { q.x + q.w + 8 * s, q.y, 16 * s, q.h }; shadow(q, 3); shadow(h, 3); const int N = 10; for (int j = 0; j < N; j++) for (int i = 0; i < N; i++) { auto c = [&](int x, int y) { return hsvC(hsv[0], (float)x / N, 1 - (float)y / N); }; shaded({ q.x + q.w * i / N, q.y + q.h * j / N, q.w / N, q.h / N }, c(i, j), c(i + 1, j), c(i + 1, j + 1), c(i, j + 1)); }
    for (int i = 0; i < 6; i++) shaded({ h.x, h.y + h.h * i / 6, h.w, h.h / 6 }, hsvC((float)i, 1, 1), hsvC((float)i, 1, 1), hsvC(i + 1.0f, 1, 1), hsvC(i + 1.0f, 1, 1)); if (drive::rec) { drive::add('a', q.x, q.y, q.w, q.h, "Shade", "", false, "Saturation from left to right, brightness from bottom to top"); drive::add('a', h.x, h.y, h.w, h.h, "Hue", "", false, "Red, yellow, green, cyan, blue, magenta and back to red, from top to bottom"); } int k = ++id; hit(q, k); if (act == k && down) { hsv[1] = clampv((m.x - q.x) / q.w, 0.0f, 1.0f); hsv[2] = 1 - clampv((m.y - q.y) / q.h, 0.0f, 1.0f); wishHsv(); } k = ++id; hit(h, k); if (act == k && down) { hsv[0] = 6 * clampv((m.y - h.y) / h.h, 0.0f, .9999f); wishHsv(); }
    knob({ q.x + q.w * hsv[1], q.y + q.h * (1 - hsv[2]) }, 3.5f * s); { const Rect at = { h.x - 2 * s, h.y + h.h * hsv[0] / 6 - 2 * s, h.w + 4 * s, 4 * s }; shadow(at, 2); box(at, rgba(255, 255, 255)); }
    // the two lie against each other, as that is how the eye tells them apart
    const float x = h.x + h.w + 12 * s, w = r.x + r.w - 12 * s - x; text(x, q.y + 11 * s, "Wanted", C_DIM); shadow({ x, q.y + 18 * s, w, 92 * s }, 3); box({ x, q.y + 18 * s, w, 46 * s }, packRGB(want), 0); box({ x, q.y + 64 * s, w, 46 * s }, packRGB(rec.is), 0); text(x, q.y + 125 * s, "Can be mixed", C_DIM);
    float y = q.y + q.h + 24 * s; text(q.x, y, rec.off < .025f ? "Looks the same" : rec.off < .05f ? "Very close" : rec.off < .10f ? "Close" : "As near as these tubes can get", rec.off < .10f ? C_TEXT : C_PICK, 1); y += 10 * s;
    for (int i = 0; i < rec.n; i++) { float um[NPIG] = {}; um[rec.pig[i]] = 45 * PIG[rec.pig[i]].fill; chip({ q.x, y + 2 * s, 24 * s, 16 * s }, packRGB(paintColor(um, 1.48f, .9f))); char b[48]; snprintf(b, 48, "%d part%s", rec.parts[i], rec.parts[i] > 1 ? "s" : ""); text(q.x + 34 * s, y + 14 * s, b, C_TEXT); text(q.x + 94 * s, y + 14 * s, PIG[rec.pig[i]].name, C_TEXT); y += 22 * s; }
    text(q.x, r.y + r.h - 50 * s, a.type == WATERCOLOR || a.type == INK ? "For a solid coat. In a wash, use water, not white." : a.type == OIL ? "For a solid coat." : "For a solid coat, once it is dry.", C_DIM);
    const Rect b0 = { q.x, r.y + r.h - 38 * s, 160 * s, 27 * s }; drive::as("Pick from the canvas"); if (button(b0, drop ? "Now click the paint" : "Pick from the canvas", drop)) drop = !drop; if (button({ r.x + r.w - 12 * s - 138 * s, b0.y, 138 * s, 27 * s }, "Put on the brush", true)) useRecipe();
}
