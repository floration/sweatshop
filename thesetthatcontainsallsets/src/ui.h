// A small software canvas and immediate-mode widgets. Coordinates are logical units; U is the display scale.
// Nothing here needs a window, so the tests can draw frames straight into PNG files.
#pragma once
#include "edits.h"

static HDC cvDC; static HBITMAP cvBM; static u32* cv; static int cvW, cvH; static float U = 1;
struct RC { int x0, y0, x1, y1; };
static RC clip; static vector<RC> clips;
static const u32 BG = 0xFF14161c, PANEL = 0xFF1d212a, EDGE = 0xFF343a46, BTN = 0xFF2a303c, HOT = 0xFF384152, ACC = 0xFFffc860, TXT = 0xFFe4e8ee, DIM = 0xFF9aa4b2, DARK = 0xFF0e1014, OFFT = 0xFF5c6573;
static int P(float v) { return (int)lroundf(v * U); }

static void useClip() { HRGN r = CreateRectRgn(clip.x0, clip.y0, clip.x1, clip.y1); SelectClipRgn(cvDC, r); DeleteObject(r); }
static void canvasSize(int w, int h) {
    if (w == cvW && h == cvH && cv) return; if (cvDC) { DeleteDC(cvDC); DeleteObject(cvBM); } cvW = std::max(16, w); cvH = std::max(16, h); BITMAPINFO bi = {}; bi.bmiHeader = { sizeof(BITMAPINFOHEADER), cvW, -cvH, 1, 32, BI_RGB };
    cvDC = CreateCompatibleDC(0); cvBM = CreateDIBSection(cvDC, &bi, DIB_RGB_COLORS, (void**)&cv, 0, 0); SelectObject(cvDC, cvBM); SetBkMode(cvDC, TRANSPARENT); GdiSetBatchLimit(1);
}
static void clipPush(float x, float y, float w, float h) { clips.push_back(clip); clip = { std::max(clip.x0, P(x)), std::max(clip.y0, P(y)), std::min(clip.x1, P(x + w)), std::min(clip.y1, P(y + h)) }; if (clip.x1 < clip.x0) clip.x1 = clip.x0; if (clip.y1 < clip.y0) clip.y1 = clip.y0; useClip(); }
static void clipPop() { clip = clips.back(); clips.pop_back(); useClip(); }
static u32 over8(u32 d, u32 s, int a) { int ia = 255 - a; u32 r = 0xFF000000; for (int k = 0; k < 24; k += 8) r |= (((((s >> k) & 255) * a + ((d >> k) & 255) * ia) + 127) / 255) << k; return r; }
static void rectPx(int x0, int y0, int x1, int y1, u32 c) { x0 = std::max(x0, clip.x0); y0 = std::max(y0, clip.y0); x1 = std::min(x1, clip.x1); y1 = std::min(y1, clip.y1); int a = c >> 24; for (int y = y0; y < y1; y++) { u32* p = cv + (size_t)y * cvW; if (a == 255) for (int x = x0; x < x1; x++) p[x] = c; else for (int x = x0; x < x1; x++) p[x] = over8(p[x], c, a); } }
static void rect(float x, float y, float w, float h, u32 c) { rectPx(P(x), P(y), P(x + w), P(y + h), c); }
static void frameR(float x, float y, float w, float h, u32 c, int t = 1) { int x0 = P(x), y0 = P(y), x1 = P(x + w), y1 = P(y + h); t = std::max(1, (int)lroundf(t * U)); rectPx(x0, y0, x1, y0 + t, c); rectPx(x0, y1 - t, x1, y1, c); rectPx(x0, y0 + t, x0 + t, y1 - t, c); rectPx(x1 - t, y0 + t, x1, y1 - t, c); }
static void dotPx(int x, int y, u32 c, float a) { if (x >= clip.x0 && y >= clip.y0 && x < clip.x1 && y < clip.y1 && a > 0) cv[(size_t)y * cvW + x] = over8(cv[(size_t)y * cvW + x], c, (int)(sat(a) * (c >> 24))); }
static void lineTo(float x0, float y0, float x1, float y1, float w, u32 c) {
    x0 *= U; y0 *= U; x1 *= U; y1 *= U; w *= U * .5f; float dx = x1 - x0, dy = y1 - y0, l2 = dx * dx + dy * dy + 1e-6f;
    for (int y = (int)floorf(std::min(y0, y1) - w - 1); y <= std::max(y0, y1) + w + 1; y++) for (int x = (int)floorf(std::min(x0, x1) - w - 1); x <= std::max(x0, x1) + w + 1; x++) { float X = x + .5f - x0, Y = y + .5f - y0, t = sat((X * dx + Y * dy) / l2); dotPx(x, y, c, w + .5f - hypotf(X - dx * t, Y - dy * t)); }
}
static void disc(float cx, float cy, float r, u32 c) { lineTo(cx, cy, cx, cy, r * 2, c); }
// nearest or smooth scaling; transparent texels show a checkerboard
static void image(const Img& im, float x, float y, float w, float h, bool smooth = false) {
    if (!im.w) return; int x0 = P(x), y0 = P(y), x1 = P(x + w), y1 = P(y + h); float sx = (float)im.w / std::max(1, x1 - x0), sy = (float)im.h / std::max(1, y1 - y0);
    for (int Y = std::max(y0, clip.y0); Y < std::min(y1, clip.y1); Y++) for (int X = std::max(x0, clip.x0); X < std::min(x1, clip.x1); X++) {
        float u = (X - x0 + .5f) * sx, v = (Y - y0 + .5f) * sy; u32 c;
        if (!smooth) c = im.get(std::min(im.w - 1, (int)u), std::min(im.h - 1, (int)v));
        else if (sx > 1.5f) { int a = 0, n = 0, r = 0, g = 0, b = 0; for (int j = 0; j < 3; j++) for (int i = 0; i < 3; i++) { u32 q = im.get((int)clampf(u + (i - 1) * sx / 3, 0, im.w - 1.f), (int)clampf(v + (j - 1) * sy / 3, 0, im.h - 1.f)); a += q >> 24; r += (q >> 16) & 255; g += (q >> 8) & 255; b += q & 255; n++; } c = (u32)(a / n) << 24 | (u32)(r / n) << 16 | (u32)(g / n) << 8 | (u32)(b / n); }
        else { u -= .5f; v -= .5f; int a = (int)floorf(u), b = (int)floorf(v); float fx = u - a, fy = v - b; auto G = [&](int i, int j) { return im.get(std::max(0, std::min(im.w - 1, a + i)), std::max(0, std::min(im.h - 1, b + j))); }; c = pack(mix3(mix3(unpack(G(0, 0)), unpack(G(1, 0)), fx), mix3(unpack(G(0, 1)), unpack(G(1, 1)), fx), fy)); }
        u32& d = cv[(size_t)Y * cvW + X]; int al = c >> 24; if (al == 255) d = c; else d = over8(((X / 6 + Y / 6) & 1) ? 0xFF20242c : 0xFF2a2f39, c, al);
    }
}

// ---- text, through GDI with fonts loaded from memory
static string faceN = "Tahoma", faceB = "Tahoma";
static std::map<string, HFONT> hfonts;
static HFONT hfont(const string& face, int pxs, bool aa) { string k = face + "|" + std::to_string(pxs) + (aa ? "a" : "n"); auto i = hfonts.find(k); if (i != hfonts.end()) return i->second; if (hfonts.size() > 300) { SelectObject(cvDC, GetStockObject(SYSTEM_FONT)); for (auto& h : hfonts) DeleteObject(h.second); hfonts.clear(); } return hfonts[k] = CreateFontA(-pxs, 0, 0, 0, 400, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_ONLY_PRECIS, 0, aa ? ANTIALIASED_QUALITY : NONANTIALIASED_QUALITY, 0, face.c_str()); }
static float textPx(float x, float y, const string& s, u32 c, const string& face, int pxs, bool aa) { SelectObject(cvDC, hfont(face, std::max(4, pxs), aa)); SetTextColor(cvDC, RGB((c >> 16) & 255, (c >> 8) & 255, c & 255)); TextOutA(cvDC, P(x), P(y), s.c_str(), (int)s.size()); SIZE z = {}; GetTextExtentPoint32A(cvDC, s.c_str(), (int)s.size(), &z); return z.cx / U; }
static float text(float x, float y, const string& s, u32 c = TXT, float size = 18, bool bold = false) { SetTextCharacterExtra(cvDC, P(1)); float w = textPx(x, y, s, c, bold ? faceB : faceN, P(size), true); SetTextCharacterExtra(cvDC, 0); return w; }
static float textW(const string& s, float size = 18, bool bold = false) { SelectObject(cvDC, hfont(bold ? faceB : faceN, P(size), true)); SetTextCharacterExtra(cvDC, P(1)); SIZE z = {}; GetTextExtentPoint32A(cvDC, s.c_str(), (int)s.size(), &z); SetTextCharacterExtra(cvDC, 0); return z.cx / U; }
static string fitS(string s, float w, float size = 18) { if (textW(s, size) <= w) return s; while (s.size() > 1 && textW(s + "..", size) > w) s.pop_back(); return s + ".."; }
static float midY(float y, float h, float size) { return y + (h - size * 1.02f) * .5f + size * .05f; }

// ---- input for one frame
struct Input { float mx = -1, my = -1, wheel = 0; bool dn = false, pr = false, re = false, rdn = false, rpr = false, mdn = false, dbl = false, ctrl = false, shift = false; vector<int> keys; string typed; bool held[256] = {}; };
static Input I; static bool again;
static u32 actId, focId; static string focBuf; static int focCur; static bool focAll;
static string tipNow, widgetCtx; static std::map<string, RC> widgets;     // remembered for the tests
static u32 idOf(const string& s) { u32 h = 2166136261u; for (char c : widgetCtx + "/" + s) h = (h ^ (u8)c) * 16777619u; return h | 2; }
static struct { bool open = false, inside = false; u32 id = 0, picked = 0; int pick = -1, cur = 0, hoverOnly = 0; float x = 0, y = 0, w = 0; vector<string> opt; } pop;
static bool over(float x, float y, float w, float h) { if (pop.open && !pop.inside) return false; float px = I.mx * U, py = I.my * U; return I.mx >= x && I.my >= y && I.mx < x + w && I.my < y + h && px >= clip.x0 && py >= clip.y0 && px < clip.x1 && py < clip.y1; }
static void remember(const string& l, float x, float y, float w, float h) { if (P(y + h * .5f) >= clip.y0 && P(y + h * .5f) < clip.y1) widgets[l] = { (int)x, (int)y, (int)(x + w), (int)(y + h) }; }

static bool button(const string& label, float x, float y, float w, float h, bool on = false, bool en = true, const char* tip = 0, float size = 18) {
    bool o = over(x, y, w, h); remember(label, x, y, w, h); if (o && tip) tipNow = tip;
    rect(x, y, w, h, on ? ACC : o && en ? HOT : BTN); u32 c = on ? 0xFF1a1408 : en ? TXT : OFFT; string s = fitS(label, w - 6, size); float tw = textW(s, size, on); text(x + (w - tw) * .5f, midY(y, h, size), s, c, size, on); return o && en && I.pr;
}
static bool swatch(const string& id, float x, float y, float w, float h, u32 col, bool on, const char* tip = 0) { remember(id, x, y, w, h); bool o = over(x, y, w, h); if (o && tip) tipNow = tip; if (col >> 24) rect(x, y, w, h, col | 0xFF000000); else { rect(x, y, w * .5f, h * .5f, 0xFF4a5160); rect(x + w * .5f, y + h * .5f, w * .5f, h * .5f, 0xFF4a5160); rect(x + w * .5f, y, w * .5f, h * .5f, 0xFF2a2f39); rect(x, y + h * .5f, w * .5f, h * .5f, 0xFF2a2f39); } if (on) { frameR(x - 2, y - 2, w + 4, h + 4, ACC, 2); } else if (o) frameR(x - 1, y - 1, w + 2, h + 2, TXT); return o && I.pr; }

// shared typing logic. returns 1 while text changes, 2 when finished with Enter or a click elsewhere
static int typing(u32 id, float x, float y, float w, float h, int maxn, const char* allowed) {
    int r = 0; if (I.pr && !over(x, y, w, h)) { focId = 0; return 2; }
    for (char c : I.typed) if (c >= 32 && c < 127 && (!allowed || strchr(allowed, c))) { if (focAll) { focBuf.clear(); focCur = 0; focAll = false; } if ((int)focBuf.size() < maxn) { focBuf.insert(focBuf.begin() + focCur, c); focCur++; r = 1; } }
    for (int k : I.keys) {
        if (k == VK_RETURN || k == VK_ESCAPE || k == VK_TAB) { focId = 0; r = 2; } else if (k == VK_BACK) { if (focAll) { focBuf.clear(); focCur = 0; } else if (focCur > 0) focBuf.erase(--focCur, 1); focAll = false; r = 1; }
        else if (k == VK_DELETE) { if (focAll) { focBuf.clear(); focCur = 0; } else if (focCur < (int)focBuf.size()) focBuf.erase(focCur, 1); focAll = false; r = 1; } else if (k == VK_LEFT) { focCur = std::max(0, focCur - 1); focAll = false; } else if (k == VK_RIGHT) { focCur = std::min((int)focBuf.size(), focCur + 1); focAll = false; } else if (k == VK_HOME) { focCur = 0; focAll = false; } else if (k == VK_END) { focCur = (int)focBuf.size(); focAll = false; } else if (k == 'A' && I.ctrl) focAll = true;
    }
    (void)id; return r;
}
static void drawTyping(float x, float y, float w, float h, float size) { rect(x, y, w, h, DARK); frameR(x, y, w, h, ACC); clipPush(x + 2, y, w - 4, h); float cx = textW(focBuf.substr(0, focCur), size), sh = std::max(0.f, cx - (w - 16)); if (focAll) rect(x + 6, y + 4, textW(focBuf, size), h - 8, 0xFF5a4a20); text(x + 6 - sh, midY(y, h, size), focBuf, TXT, size); rect(x + 6 - sh + cx, y + 5, 1.5f, h - 10, ACC); clipPop(); }
static bool textField(const string& name, string& s, float x, float y, float w, float h, int maxn, const char* allowed = 0, const char* tip = 0, bool live = true) {
    u32 id = idOf(name); remember(name, x, y, w, h); bool o = over(x, y, w, h); if (o && tip) tipNow = tip;
    if (focId == id) { int r = typing(id, x, y, w, h, maxn, allowed); if (r && (live || r == 2)) { bool ch = s != focBuf; s = focBuf; if (focId == id) drawTyping(x, y, w, h, 18); else again = true; return ch; } if (focId == id) { drawTyping(x, y, w, h, 18); return false; } }
    rect(x, y, w, h, DARK); frameR(x, y, w, h, o ? DIM : EDGE); clipPush(x, y, w - 4, h); text(x + 6, midY(y, h, 18), s); clipPop();
    if (o && I.pr) { focId = id; focBuf = s; focCur = (int)s.size(); focAll = true; again = true; } return false;
}
static bool slider(const string& name, float& v, float lo, float hi, float step, float x, float y, float w, bool lg = false, const char* tip = 0, const char* zero = 0) {
    const float h = 26, lw = 96, vw = 54; u32 id = idOf(name); float tx = x + lw, tw = w - lw - vw - 8; bool changed = false; remember(name, tx, y, tw, h); if (over(x, y, w, h) && tip) tipNow = tip;
    text(x, midY(y, h, 17), fitS(name, lw - 6, 17), DIM, 17); auto toT = [&](float q) { q = clampf(q, lo, hi); if (!lg) return (q - lo) / (hi - lo); float a = std::max(lo, hi / 2000); return sat(logf(std::max(q, a) / a) / logf(hi / a)); }; auto fromT = [&](float t) { if (!lg) return lo + (hi - lo) * t; float a = std::max(lo, hi / 2000); return t <= 0 ? lo : a * powf(hi / a, t); };
    if (over(tx - 4, y, tw + 8, h) && I.pr) actId = id; if (actId == id) { float t = sat((I.mx - tx) / tw), n = fromT(t); n = lg ? (float)atof([&] { char b[24]; snprintf(b, 24, "%.3g", n); return string(b); }().c_str()) : lo + roundf((n - lo) / step) * step; n = clampf(n, lo, hi); if (fabsf(n - v) > 1e-6f) { v = n; changed = true; } }
    float t = toT(v), my = y + h * .5f; rect(tx, my - 2, tw, 4, 0xFF39404d); rect(tx, my - 2, tw * t, 4, ACC); disc(tx + tw * t, my, actId == id ? 7.5f : 6, actId == id || over(tx, y, tw, h) ? 0xFFffe0a0 : ACC);
    float bx = x + w - vw; u32 nid = id ^ 0x5555; if (focId == nid) { int r = typing(nid, bx, y + 2, vw, h - 4, 9, "0123456789.-"); if (r == 2) { float n = clampf((float)atof(focBuf.c_str()), lo, hi); if (n != v) { v = n; changed = true; } again = true; } else { drawTyping(bx, y + 2, vw, h - 4, 16); return changed; } }
    string s = zero && v <= lo ? zero : numS(v); bool o = over(bx, y, vw, h); if (o) frameR(bx, y + 2, vw, h - 4, EDGE); text(bx + 6, midY(y, h, 16), fitS(s, vw - 6, 16), TXT, 16); if (o && I.pr) { focId = nid; focBuf = numS(v); focCur = (int)focBuf.size(); focAll = true; again = true; } return changed;
}
static bool combo(const string& name, const vector<string>& opt, int& cur, float x, float y, float w, float lw = 96, const char* tip = 0) {
    const float h = 26; u32 id = idOf(name); bool changed = false; if (pop.picked == id) { pop.picked = 0; if (pop.pick != cur) { cur = pop.pick; changed = true; } }
    if (lw > 0) text(x, midY(y, h, 17), fitS(name, lw - 6, 17), DIM, 17); float bx = x + lw, bw = w - lw; remember(name, bx, y, bw, h); bool o = over(bx, y, bw, h); if (o && tip) tipNow = tip; rect(bx, y + 1, bw, h - 2, o ? HOT : BTN);
    text(bx + 8, midY(y, h, 17), fitS(cur >= 0 && cur < (int)opt.size() ? opt[cur] : "", bw - 28, 17), TXT, 17); float ax = bx + bw - 14, ay = y + h * .5f; lineTo(ax - 4, ay - 2, ax, ay + 2, 1.6f, DIM); lineTo(ax, ay + 2, ax + 4, ay - 2, 1.6f, DIM);
    if (o && I.pr) { pop.open = true; pop.id = id; pop.opt = opt; pop.cur = cur; pop.x = bx; pop.y = y + h; pop.w = bw; I.pr = false; again = true; } return changed;
}
static void drawPopup(float ww, float wh) {
    if (!pop.open) return; pop.inside = true; int n = (int)pop.opt.size(), rows = n > 14 ? (n + 1) / 2 : n, cols = n > 14 ? 2 : 1; float rh = 25, w = std::max(pop.w, cols * 118.f), h = rows * rh + 6, x = std::min(pop.x, ww - w - 6), y = pop.y; if (y + h > wh - 6) y = std::max(6.f, pop.y - 26 - h);
    rect(x + 4, y + 4, w, h, 0x60000000); rect(x, y, w, h, 0xFF262c37); frameR(x, y, w, h, DIM); float cw = (w - 6) / cols;
    for (int i = 0; i < n; i++) { float ix = x + 3 + (i / rows) * cw, iy = y + 3 + (i % rows) * rh; bool o = over(ix, iy, cw, rh); remember("popup " + pop.opt[i], ix, iy, cw, rh); if (o) rect(ix, iy, cw, rh, HOT); text(ix + 7, midY(iy, rh, 17), fitS(pop.opt[i], cw - 10, 17), i == pop.cur ? ACC : TXT, 17); if (o && I.pr) { pop.picked = pop.id; pop.pick = i; pop.open = false; again = true; } }
    if (I.pr && pop.open) { pop.open = false; again = true; } for (int k : I.keys) if (k == VK_ESCAPE) { pop.open = false; again = true; } if (I.wheel) { pop.open = false; again = true; } pop.inside = false;
}

// ---- a scrolling column
static std::map<string, float> scrolls; static string scKey; static float scX, scY, scW, scH;
static float panelBegin(const string& key, float x, float y, float w, float h) { rect(x, y, w, h, PANEL); scKey = key; scX = x; scY = y; scW = w; scH = h; clipPush(x, y, w, h); return y + 12 - scrolls[key]; }
static void panelEnd(float yEnd) { float& s = scrolls[scKey], total = yEnd + s - scY + 14, most = std::max(0.f, total - scH); if (over(scX, scY, scW, scH) && I.wheel) { s -= I.wheel * 60; I.wheel = 0; again = true; } float o = s; s = clampf(s, 0, most); if (o != s) again = true; if (most > 0) { float bh = scH * scH / total; rect(scX + scW - 5, scY + (scH - bh) * s / most, 3, bh, 0xFF4a5364); } clipPop(); }

// ---- color picking
static void toHSV(C3 c, float& h, float& s, float& v) { float mx = std::max(c.r, std::max(c.g, c.b)), mn = std::min(c.r, std::min(c.g, c.b)), d = mx - mn; v = mx; s = mx > 0 ? d / mx : 0; if (d < 1e-5f) { h = 0; return; } h = mx == c.r ? (c.g - c.b) / d : mx == c.g ? 2 + (c.b - c.r) / d : 4 + (c.r - c.g) / d; h = fract(h / 6); }
static C3 fromHSV(float h, float s, float v) { auto f = [&](float n) { float k = fmodf(n + fract(h) * 6, 6); return v - v * s * std::max(0.f, std::min(std::min(k, 4 - k), 1.f)); }; return { f(5), f(3), f(1) }; }
struct HSVs { float h = 0, s = 0, v = 0; u32 last = 1; };
static std::map<u32, HSVs> pickers;
static bool picker(const string& name, u32& col, float x, float& y, float w) {      // col is 0xRRGGBB
    u32 id = idOf(name); HSVs& p = pickers[id]; bool ch = false; if (p.last != (col & 0xffffff)) { float h, s, v; toHSV(hexc(col), h, s, v); if (s > .01f && v > .01f) p.h = h; if (v > .01f) p.s = s; p.v = v; p.last = col & 0xffffff; }
    float sh = 116, sw = w; remember(name, x, y, sw, sh); remember(name + " hue", x, y + sh + 6, sw, 16);
    if (over(x, y, sw, sh) && I.pr) actId = id; if (over(x, y + sh + 6, sw, 16) && I.pr) actId = id ^ 0x7777;
    if (actId == id) { p.s = sat((I.mx - x) / sw); p.v = sat(1 - (I.my - y) / sh); ch = true; } if (actId == (id ^ 0x7777)) { p.h = std::min(.9999f, sat((I.mx - x) / sw)); ch = true; }
    if (ch) { u32 n = pack(fromHSV(p.h, p.s, p.v)) & 0xffffff; ch = n != (col & 0xffffff); col = n; p.last = n; }
    int x0 = P(x), y0 = P(y), x1 = P(x + sw), y1 = P(y + sh); C3 hue = fromHSV(p.h, 1, 1); for (int Y = std::max(y0, clip.y0); Y < std::min(y1, clip.y1); Y++) for (int X = x0; X < x1; X++) { float s = (float)(X - x0) / (x1 - x0), v = 1 - (float)(Y - y0) / (y1 - y0); cv[(size_t)Y * cvW + X] = pack(mix3({ 1,1,1 }, hue, s) * v); }
    for (int X = x0; X < x1; X++) rectPx(X, P(y + sh + 6), X + 1, P(y + sh + 22), pack(fromHSV((float)(X - x0) / (x1 - x0), 1, 1)));
    float cx = x + p.s * sw, cy = y + (1 - p.v) * sh; disc(cx, cy, 7, 0xFF000000); disc(cx, cy, 5.5f, 0xFFffffff); disc(cx, cy, 4, 0xFF000000 | col); float hx = x + p.h * sw; rect(hx - 3, y + sh + 4, 6, 20, 0xFF000000); rect(hx - 1.5f, y + sh + 5, 3, 18, 0xFFffffff);
    y += sh + 30; char b[8]; snprintf(b, 8, "%06x", col & 0xffffff); string hs = b; text(x, midY(y, 26, 17), "Hex", DIM, 17); if (textField(name + " hex", hs, x + 96, y, 90, 26, 6, "0123456789abcdefABCDEF", "Type a color as six hex digits", false) && hs.size() == 6) { col = (u32)strtoul(hs.c_str(), 0, 16); ch = true; } rect(x + 196, y, w - 196, 26, 0xFF000000 | col); y += 34; return ch;
}
