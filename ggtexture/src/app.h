// app.h - the editor: library on the left, properties on the right, the set along the bottom, the viewport in the middle
#pragma once
#include "compose.h"
#include "theme.h"
#include "ui.h"
#include "vk.h"

enum Mode { MO_EDIT, MO_TILE, MO_ROOM, MO_WALL };
static const int MODE_ORDER[4] = { MO_EDIT, MO_TILE, MO_WALL, MO_ROOM };   // as shown, and keys 1 to 4
static const char* MIRROR_NAME[4] = { "Off", "Left-right", "Up-down", "Both ways" };
static const int TOP = 28, VBAR = 24, LEFTW = 236, RIGHTW = 264, STRIP = 142, TH = 84;
static const char* MAP_NAME[8] = { "Lit", "Color", "Normal", "Height", "Rough", "Metal", "AO", "Glow" };
static const int SIZES[][2] = { { 1024, 1024 }, { 512, 512 }, { 256, 256 }, { 2048, 1024 }, { 1024, 2048 }, { 1024, 512 }, { 512, 1024 }, { 1024, 256 }, { 256, 1024 }, { 2048, 256 }, { 256, 2048 }, { 2048, 2048 } };

struct Thumb { int w = 0, h = 0; std::vector<u32> p; };
struct App {
    int mirror = 0, msx = 1, msy = 1, dsx = 1, dsy = 1; float wall[3] = { .62f, .1f, 1500 };   // mirroring for new elements; which mirror image is being dragged; the angled view: turn, tilt, distance
    Set set; int palIdx = 0, cur = 0, sel = -1, plate = -1, mode = MO_EDIT, map = 0, tab = 0, tool = -1, swatch = -1, tiles = 0; bool seams = false, snap = true; Elem proto; int newFinish = FI_PAINT, newColor = C_INK, face = FA_THORN; char newText[48] = "SECTOR 07";
    int size = 1, scrollSet = 0, shown = -1, last[32] = {};   // size of the next set; the strip: how far it is scrolled, what it last scrolled to; the variant last looked at of every role
    bool dirty[MAXT] = {}; Thumb th[MAXT]; bool changed = false; Set committed; std::vector<Set> undo, redo; float panX = 512, panY = 512, zoom = .6f, ang = 2.2f; bool fit = true; float cam[4] = { -.7f, 1.75f, -13.f, .13f }, pitch = .08f; int scrollLib = 0, scrollLay = 0;
    int drag = 0, hx = 0, hy = 0; float dx = 0, dy = 0; Elem start; int lx = 0, ly = 0; bool moved = false; std::string status; double statusT = 0; int exScale = 1; bool dx_ = false; int exAt = -1, exEnd = 0; std::string exDir, dir; HWND hwnd = 0; bool noShell = false; std::map<int, Thumb> icons; int vx = 0, vy = 0, vw = 1, vh = 1; int seedN = 0; bool wantFrame = true;
    Tex& T() { return set.t[cur]; }
    Elem* E() { return sel >= 0 && sel < (int)T().el.size() ? &T().el[sel] : nullptr; }
} A;
static UI ui;

static void say(const std::string& s) { A.status = s; A.statusT = nowMs(); }
static void mark(int i = -1) { A.dirty[i < 0 ? A.cur : i] = true; A.changed = true; }
static int setN() { return (int)A.set.t.size(); }
static void markAll() { for (int i = 0; i < setN(); i++) mark(i); }
static void deselect() { A.sel = A.plate = -1; A.drag = 0; }
static void selectTex(int i) { A.cur = std::max(0, std::min(i, setN() - 1)); A.last[A.T().role & 31] = A.cur; deselect(); A.tool = -1; A.fit = true; ui.focus = 0; }
static int roleTex(int role, int nth = 0) {   // the variant of a role last looked at, or the nth one after it; -1 when the set has none
    std::vector<int> v; int at = 0; for (int i = 0; i < setN(); i++) if (A.set.t[i].role == role) { if (A.last[role & 31] == i) at = (int)v.size(); v.push_back(i); } return v.empty() ? -1 : v[(at + nth) % v.size()];
}
static u32 freshSeed() { LARGE_INTEGER c; QueryPerformanceCounter(&c); return (u32)(c.QuadPart ^ (c.QuadPart >> 17)) % 99999 + 1; }

static void makeThumb(const Maps& m, Thumb& t, int size, float ang) {
    float k = (float)size / std::max(m.w, m.h); t.w = std::max(8, (int)(m.w * k)); t.h = std::max(8, (int)(m.h * k)); t.p.resize(t.w * t.h);
    for (int y = 0; y < t.h; y++) for (int x = 0; x < t.w; x++) { vec3 s(0); const int N = 4; for (int j = 0; j < N; j++) for (int i = 0; i < N; i++) { int X = std::min(m.w - 1, (int)((x + (i + .5f) / N) * m.w / t.w)), Y = std::min(m.h - 1, (int)((y + (j + .5f) / N) * m.h / t.h)); size_t q = (size_t)Y * m.w + X; s = s + litPixel(m.a[q], m.b[q], m.c[q], ang, (i + j) & 1 ? 1.f : shadowAt(m, X, Y, ang)); } s = s * (1.f / (N * N)); t.p[y * t.w + x] = packRGBA(s.x, s.y, s.z, 1); }
}
static void renderTex(int i) { double t0 = nowMs(); static Maps m; compose(A.set.t[i], A.set.pal, 1, m); const u32* d[3] = { m.a.data(), m.b.data(), m.c.data() }; if (V.ok && !uploadTex(i, m.w, m.h, d)) say("Out of video memory: try a smaller set"); makeThumb(m, A.th[i], TH, A.ang); A.dirty[i] = false; LOG("rendered %s in %.0f ms (%d elements)", A.set.t[i].name.c_str(), nowMs() - t0, (int)A.set.t[i].el.size()); }

// ---- undo: a copy of the set each time an edit is finished
static void commit() { if (!A.changed) return; A.undo.push_back(A.committed); if (A.undo.size() > 100) A.undo.erase(A.undo.begin()); A.redo.clear(); A.committed = A.set; A.changed = false; }
static bool sameTex(const Set& old, int i) { if (i >= (int)old.t.size()) return false; Set a, b; a.t.push_back(old.t[i]); b.t.push_back(A.set.t[i]); return saveText(a) == saveText(b); }
static void restore(std::vector<Set>& from, std::vector<Set>& to) {
    commit(); if (from.empty()) return; Set old = A.set; to.push_back(old); A.set = from.back(); from.pop_back(); A.committed = A.set; bool pal = memcmp(&old.pal, &A.set.pal, sizeof(Pal)) != 0;
    for (int i = 0; i < setN(); i++) if (pal || !sameTex(old, i)) A.dirty[i] = true; A.cur = std::min(A.cur, setN() - 1); if (old.t.size() != A.set.t.size()) A.fit = true; deselect(); if (pal) A.icons.clear();
}
static int nthOfRole(int at) { int n = 0; for (int i = 0; i < at; i++) n += A.set.t[i].role == A.set.t[at].role; return n; }
static void reselect(int role, int nth) { int f = firstOf(A.set, role); if (f < 0) { selectTex(0); return; } int i = f; for (int k = f; k < setN() && nth >= 0; k++) if (A.set.t[k].role == role) { i = k; nth--; } selectTex(i); }   // after a set was replaced: the same piece again
static void newSet(u32 seed) { int role = A.T().role, nth = nthOfRole(A.cur); makeSet(A.set, A.set.theme, seed, A.size); markAll(); reselect(role, nth); char b[64]; snprintf(b, sizeof b, "Set %u, %d textures", seed, setN()); say(b); }
static void resizeSet(int size) {   // more or fewer variants of the same set; what is already there stays as it is
    Set old = A.set; int role = A.T().role, nth = nthOfRole(A.cur); A.size = size; makeSet(A.set, old.theme, old.seed, size); int seen[32] = {};
    for (auto& t : A.set.t) { int want = seen[t.role & 31]++, k = 0; for (auto& o : old.t) if (o.role == t.role && k++ == want) { t = o; break; } }
    for (int i = 0; i < setN(); i++) if (!sameTex(old, i)) mark(i); A.changed = true; reselect(role, nth); char b[64]; snprintf(b, sizeof b, "%d textures", setN()); say(b);
}
static void addVariant() {   // one more of what is being edited, behind the others of its kind
    if (setN() >= MAXT) { say("The set is full"); return; } const Theme& th = THEMES[A.set.theme]; const Tex c = A.T(); int n = 0, at = A.cur; for (int i = 0; i < setN(); i++) if (A.set.t[i].role == c.role) { n++; at = i; } at++;
    Tex t; if (c.role < th.nrole) { makeTex(th, t, c.role, freshSeed(), c.style, n, c.base); } else { t = c; redoTex(th, t, freshSeed(), true); } std::string base = c.role < th.nrole ? th.roles[c.role].name : c.name; int k = 1; do t.name = base + "_" + std::to_string(k++); while (nameTaken(A.set, t.name));
    A.set.t.insert(A.set.t.begin() + at, t); const int m = setN(); std::rotate(V.tex + at * 3, V.tex + (m - 1) * 3, V.tex + m * 3); std::rotate(A.th + at, A.th + m - 1, A.th + m); std::rotate(A.dirty + at, A.dirty + m - 1, A.dirty + m); V.descDirty = true; A.th[at] = Thumb(); mark(at); selectTex(at);
}
static void removeTex() {
    if (setN() < 2) { say("A set needs at least one texture"); return; } const int m = setN(), at = A.cur, role = A.T().role; A.set.t.erase(A.set.t.begin() + at); std::rotate(V.tex + at * 3, V.tex + (at + 1) * 3, V.tex + m * 3); std::rotate(A.th + at, A.th + at + 1, A.th + m); std::rotate(A.dirty + at, A.dirty + at + 1, A.dirty + m); A.dirty[m - 1] = false; V.descDirty = true; A.changed = true; selectTex(at < setN() && A.set.t[at].role == role ? at : std::max(0, at - 1));
}
static bool sharedPlating(const Tex& t) { return t.layout == LY_PLAIN || t.layout == LY_CLEAN || t.layout == LY_EMBLEM; }
static void newPlating() { const u32 b = freshSeed(); for (int i = 0; i < setN(); i++) { Tex& t = A.set.t[i]; if (sharedPlating(t)) { t.base = b; dressTex(THEMES[A.set.theme], t, t.seed); mark(i); } } deselect(); }
static void applyPalette(int i) { A.palIdx = i; setPalette(A.set, i); markAll(); A.icons.clear(); }

// ---- export
static std::string exportName(int i) { std::string n = A.set.t[i].name; for (int k = 0; k < i; k++) if (_stricmp(A.set.t[k].name.c_str(), n.c_str()) == 0) return n + "_no" + std::to_string(i + 1); return n; }   // two textures may have the same name, their files may not
static void exportTex(int index, const std::string& dir) {
    const Tex& t = A.set.t[index];
    float S = (float)A.exScale; while (std::max(t.w, t.h) * S > 4096) S /= 2; Maps m; compose(t, A.set.pal, S, m); size_t n = (size_t)m.w * m.h; std::string base = dir + "\\" + exportName(index); std::atomic<int> bad(0);
    parallelFor(9, 1, [&](int a, int b) { for (int k = a; k < b; k++) {
        static const char* N[9] = { "color", "normal", "height", "rough", "metal", "ao", "glow", "orm", "lit" }; int ch = k == 2 || k == 3 || k == 4 || k == 5 ? 1 : 3, bits = k == 2 ? 16 : 8; std::vector<u8> o(n * ch * bits / 8);
        for (size_t i = 0; i < n; i++) { u8* q = &o[i * ch * bits / 8]; u32 A0 = m.a[i], B = m.b[i], C = m.c[i];
            switch (k) {
            case 0: q[0] = A0; q[1] = A0 >> 8; q[2] = A0 >> 16; break;
            case 1: { float x = (B & 255) / 127.5f - 1, y = (B >> 8 & 255) / 127.5f - 1; q[0] = B; q[1] = A.dx_ ? 255 - (B >> 8 & 255) : B >> 8; q[2] = (u8)(sqrtf(std::max(0.f, 1 - x * x - y * y)) * 127.5f + 127.5f); break; }
            case 2: { int v = (int)(sat(m.height[i] / (2 * HEIGHT_RANGE) + .5f) * 65535 + .5f); q[0] = v >> 8; q[1] = v; break; }
            case 3: q[0] = B >> 16; break; case 4: q[0] = B >> 24; break; case 5: q[0] = A0 >> 24; break;
            case 6: q[0] = C; q[1] = C >> 8; q[2] = C >> 16; break;
            case 7: q[0] = A0 >> 24; q[1] = B >> 16; q[2] = B >> 24; break;
            default: { u32 v = litPacked(m, i, A.ang); q[0] = v; q[1] = v >> 8; q[2] = v >> 16; } } }
        if (!writePng(base + "_" + N[k] + ".png", m.w, m.h, ch, bits, o.data())) bad++; } });
    if (bad) say("Could not write some files into " + dir);
}
static void startExport(int a, int b) {
    std::string ex = A.dir + "\\exports"; CreateDirectoryW(widen(ex).c_str(), 0); char n[80]; std::string th = THEMES[A.set.theme].name; for (auto& c : th) c = (char)(isalnum((u8)c) ? tolower((u8)c) : '_'); snprintf(n, sizeof n, "\\%s_%u", th.c_str(), A.set.seed); A.exDir = ex + n; CreateDirectoryW(widen(A.exDir).c_str(), 0);
    if (GetFileAttributesW(widen(A.exDir).c_str()) == INVALID_FILE_ATTRIBUTES) { say("Could not create " + A.exDir); return; } writeFile(A.exDir + "\\set.ggt", saveText(A.set).data(), saveText(A.set).size()); A.exAt = a; A.exEnd = b;
}
static void stepExport() {
    if (A.exAt < 0) return; A.exEnd = std::min(A.exEnd, setN()); if (A.exAt >= A.exEnd) { A.exAt = -1; return; } A.status.clear(); exportTex(A.exAt, A.exDir); bool err = !A.status.empty(); A.exAt++; if (err) { A.exAt = -1; return; }
    if (A.exAt >= A.exEnd) { A.exAt = -1; say("Exported to " + A.exDir); if (!A.noShell) ShellExecuteW(0, L"open", widen(A.exDir).c_str(), 0, 0, SW_SHOWNORMAL); } else { char b[64]; snprintf(b, sizeof b, "Exporting %d of %d", A.exAt + 1, A.exEnd); say(b); }
}
static void fileDialog(bool save) {
    wchar_t f[1024] = L""; std::wstring d = widen(A.dir + "\\sets"); CreateDirectoryW(d.c_str(), 0); if (save) swprintf(f, 1024, L"set_%u.ggt", A.set.seed); OPENFILENAMEW o = { sizeof o }; o.hwndOwner = A.hwnd; o.lpstrFilter = L"Texture sets (*.ggt)\0*.ggt\0"; o.lpstrFile = f; o.nMaxFile = 1024; o.lpstrInitialDir = d.c_str(); o.lpstrDefExt = L"ggt"; o.Flags = OFN_NOCHANGEDIR | OFN_HIDEREADONLY | (save ? OFN_OVERWRITEPROMPT : OFN_FILEMUSTEXIST);
    if (!(save ? GetSaveFileNameW(&o) : GetOpenFileNameW(&o))) return; std::string p = narrow(f);
    if (save) { std::string s = saveText(A.set); say(writeFile(p, s.data(), s.size()) ? "Saved " + p : "Could not save " + p); }
    else { std::vector<u8> b; Set s = A.set; if (readFile(p, b) && loadText(std::string(b.begin(), b.end()), s)) { s.theme = std::max(0, std::min(s.theme, NTHEME - 1)); A.set = s; A.icons.clear(); markAll(); selectTex(0); say("Opened " + p); } else say("That is not a ggtexture set"); }
}

// ---- geometry between the screen and the texture
static void toTex(int mx, int my, float& x, float& y) { x = A.panX + (mx - A.vx - A.vw * .5f) / A.zoom; y = A.panY + (my - A.vy - A.vh * .5f) / A.zoom; }
static void toScr(float x, float y, float& sx, float& sy) { sx = (x - A.panX) * A.zoom + A.vx + A.vw * .5f; sy = (y - A.panY) * A.zoom + A.vy + A.vh * .5f; }
static float near0(float d, float per, bool wrap) { return wrap ? d - per * roundf(d / per) : d; }
static void fitView() { Tex& t = A.T(); if (A.mode == MO_WALL) { A.panX = t.w / 2.f; A.panY = t.h / 2.f; A.wall[2] = clampf(std::max(t.w, t.h) * 1.75f, 700, 2600); A.fit = false; return; } float n = A.mode == MO_TILE ? (A.tiles ? (float)A.tiles + 1 : 3) : 1, nx = A.mode == MO_TILE && t.tileX ? n : 1, ny = A.mode == MO_TILE && t.tileY ? n : 1, pad = A.mode == MO_TILE ? .97f : .8f; A.zoom = std::min(A.vw * pad / (t.w * nx), A.vh * pad / (t.h * ny)); A.panX = t.w * nx / 2; A.panY = t.h * ny / 2; A.fit = false; }
static int hitElem(float x, float y) {
    Tex& t = A.T(); for (int i = (int)t.el.size() - 1; i >= 0; i--) for (int mi = 0; mi < 4; mi++) { Elem& e = t.el[i]; if (mi & ~e.mirror) continue; A.msx = mi & 1 ? -1 : 1; A.msy = mi & 2 ? -1 : 1; float dx = near0((mi & 1 ? t.w - x : x) - e.x, (float)t.w, t.tileX), dy = near0((mi & 2 ? t.h - y : y) - e.y, (float)t.h, t.tileY); if (e.type == ET_TRIM) { if (fabsf(e.vert ? dx : dy) <= e.h / 2) return i; continue; } float r = e.rot * PI / 180, c = cosf(r), s = sinf(r), m = 4 / A.zoom; if (fabsf(dx * c + dy * s) <= e.w / 2 + m && fabsf(-dx * s + dy * c) <= e.h / 2 + m) return i; } return -1;
}
static int hitPlate(float x, float y) { Tex& t = A.T(); for (size_t i = 0; i < t.plates.size(); i++) { Plate& p = t.plates[i]; float dx = near0(x - p.x - p.w / 2, (float)t.w, t.tileX), dy = near0(y - p.y - p.h / 2, (float)t.h, t.tileY); if (fabsf(dx) <= p.w / 2 && fabsf(dy) <= p.h / 2) return (int)i; } return -1; }
static float snapTo(float v, bool xAxis, float half) {   // to plate centers and edges first, then an 8 unit grid
    if (!A.snap || ui.in.alt) return v; Tex& t = A.T(); float best = 7, out = roundf(v / 8) * 8, per = xAxis ? (float)t.w : (float)t.h; for (auto& p : t.plates) { float a = xAxis ? p.x : p.y, l = xAxis ? p.w : p.h, c[4] = { a + l / 2, a, a + half + t.gap / 2, a + l - half - t.gap / 2 }; for (int i = 0; i < 4; i++) { if (i == 1 && half > 40) continue; float d = near0(c[i] - v, per, true); if (fabsf(d) < best) { best = fabsf(d); out = v + d; } } } return out;
}
static void fitPlate(Elem& e) { int i = hitPlate(e.x, e.y); if (i < 0) return; Plate& p = A.T().plates[i]; float m = A.T().gap / 2 + 22, w = std::max(16.f, p.w - 2 * m), h = std::max(16.f, p.h - 2 * m); e.x = p.x + p.w / 2; e.y = p.y + p.h / 2; e.rot = 0; if (e.type == ET_SYMBOL || e.type == ET_TEXT) { float k = std::min(w / e.w, h / e.h); e.w *= k; e.h *= k; } else { e.w = w; e.h = h; } cleanElem(e, A.T().w, A.T().h); }
static void wrapPos(Elem& e) { Tex& t = A.T(); e.x = t.tileX ? wrapf(e.x, (float)t.w) : clampf(e.x, 0, (float)t.w); e.y = t.tileY ? wrapf(e.y, (float)t.h) : clampf(e.y, 0, (float)t.h); }
static void placeElem(Elem e) { wrapPos(e); e.mirror = A.mirror; if (e.type == ET_TRIM) { e.w = 64; if (e.kind == TK_STRIPE || e.kind == TK_GROOVE || e.kind == TK_RIDGE || e.kind == TK_RAILS || e.kind == TK_TWIN) e.count = 1; else e.count = std::max(1, (int)(e.count * trimLen(e, A.T().w, A.T().h) / 1024 + .5f)); } cleanElem(e, A.T().w, A.T().h); A.T().el.push_back(e); A.sel = (int)A.T().el.size() - 1; A.plate = -1; mark(); }
static void deleteSel() { if (A.E()) { A.T().el.erase(A.T().el.begin() + A.sel); deselect(); mark(); } }
static void moveLayer(int d) { if (!A.E()) return; int j = std::max(0, std::min((int)A.T().el.size() - 1, A.sel + d)); if (j == A.sel) return; Elem e = *A.E(); A.T().el.erase(A.T().el.begin() + A.sel); A.T().el.insert(A.T().el.begin() + j, e); A.sel = j; mark(); }
static void dupSel() { if (!A.E()) return; Elem e = *A.E(); e.x += 32; e.y += 32; e.lock = false; wrapPos(e); A.T().el.insert(A.T().el.begin() + A.sel + 1, e); A.sel++; mark(); }
static std::string elemName(const Elem& e) { switch (e.type) { case ET_PANEL: return PANEL_NAME[e.kind]; case ET_INSET: return INSET_NAME[e.kind]; case ET_TRIM: return TRIM_NAME[e.kind]; case ET_SYMBOL: return SYM[e.kind].name; case ET_TEXT: return std::string("\"") + e.text + "\""; case ET_LINE: return LINE_NAME[e.kind]; case ET_SHAPE: return SHAPE_NAME[e.kind]; default: return BOLT_NAME[e.kind]; } }

// ---- library
static Elem protoFor(int type, int kind) {
    float w = 200, h = 130; if (type == ET_SYMBOL) { float a = SYM[kind].aspect; w = a >= 1 ? 200.f : 200 * a; h = a >= 1 ? 200 / a : 200.f; } else if (type == ET_TRIM) { w = 64; h = 36; } else if (type == ET_LINE) { w = 220; h = kind == LK_FRAME || kind == LK_BLOCK ? 130.f : 40.f; if (kind == LK_HAZARD) w = 300; } else if (type == ET_INSET && kind == IK_FAN) { w = h = 180; } else if (type == ET_PANEL) { w = 260; h = 180; } else if (type == ET_BOLTS) { h = kind == BK_ROW ? 24.f : 160.f; w = kind == BK_RING ? 160.f : 220.f; }
    Elem e = mk(type, kind, 0, 0, w, h); if (type == ET_SHAPE) { e.w = kind == SH_SHOULDER || kind == SH_WAIST ? 380.f : 240; e.h = kind == SH_KEYED ? 320.f : 180; if (kind == SH_TRI || kind == SH_CROSS || kind == SH_ELL) e.h = 240; } if (type == ET_SYMBOL || type == ET_TEXT) { e.mirror = 0; e.finish = A.newFinish; e.color = A.newColor; if (e.finish == FI_CHROME) { e.depth = 7; e.bevel = 7; } }
    if (type == ET_TEXT) { snprintf(e.text, sizeof e.text, "%s", A.newText[0] ? A.newText : "TEXT"); e.face = A.face; e.h = 72; e.w = 72 * textAspect(e.text, e.face, e.weight, 0) * (faceIsGdi(e.face) ? 1.f : 1.25f); if (e.w > A.T().w * .9f) { e.h *= A.T().w * .9f / e.w; e.w = A.T().w * .9f; } } return e;
}
static Thumb& icon(int type, int kind) {
    int id = type * 1000 + kind; auto it = A.icons.find(id); if (it != A.icons.end()) return it->second; Thumb& t = A.icons[id];
    if (type == ET_SYMBOL || type == ET_TEXT) {
        StampKey k = { type == ET_TEXT, kind, type == ET_TEXT ? 0 : SYM[kind].n, type == ET_TEXT ? .45f : SYM[kind].w, 0, 1, 96, "" }; float bw = 38, bh = 38, a; if (type == ET_TEXT) { k.s = g_faces[kind].name; for (auto& c : k.s) c = (char)toupper((u8)c); if (k.s.size() > 12) k.s.resize(12); a = textAspect(k.s, kind, .45f, 0) * 1.15f; bw = LEFTW - 40; bh = 20; k.res = 320; } else a = SYM[kind].aspect;
        float w = bw, h = bw / a; if (h > bh) { h = bh; w = h * a; } k.asp = a; Stamp s; std::vector<float> cov; stampCover(k, s, cov); if (cov.empty()) return t; t.w = std::max(4, (int)w); t.h = std::max(4, (int)h); t.p.resize(t.w * t.h); int iw = s.w - 2 * s.pad, ih = s.h - 2 * s.pad;
        for (int y = 0; y < t.h; y++) for (int x = 0; x < t.w; x++) { float v = 0; for (int j = 0; j < 4; j++) for (int i = 0; i < 4; i++) v += cov[(size_t)(s.pad + (int)((y + (j + .5f) / 4) * ih / t.h)) * s.w + s.pad + (int)((x + (i + .5f) / 4) * iw / t.w)]; v /= 16; vec3 c = mix(hexc(0xF1F3EE), hexc(0x141613), v); t.p[y * t.w + x] = packRGBA(c.x, c.y, c.z, 1); }
        return t;
    }
    Tex q; q.w = 256; q.h = type == ET_TRIM ? 64 : 128; q.wear = 0; q.plates.push_back({ -20, -20, 296, q.h + 40.f, C_PLATE, PD_NONE, 0, 0 }); q.tileX = type == ET_TRIM; q.tileY = false; Elem e = mk(type, kind, 128, q.h / 2.f, 210, 92); if (type == ET_TRIM) { e.h = 38; e.count = std::max(1, e.count / 3); } if (type == ET_INSET && kind == IK_FAN) { e.w = e.h = 108; e.corner = 54; } if (type == ET_SHAPE) { q.gap = 0; e.w = kind == SH_TRI || kind == SH_CROSS || kind == SH_ELL ? 140.f : 200; e.h = 96; e.count = 2; } if (type == ET_INSET && kind != IK_FAN) e.count = std::max(1, e.count * 3 / 4); if (type == ET_LINE && kind < LK_FRAME) e.h = 44; q.el.push_back(e); Maps m; compose(q, A.set.pal, 1, m); makeThumb(m, t, 104, A.ang); return t;
}
static void pick(int type, int kind) { A.proto = protoFor(type, kind); A.tool = type * 1000 + kind; A.mode = MO_EDIT; if (type != ET_SYMBOL && type != ET_TEXT) A.newFinish = A.newFinish; say(type == ET_TRIM ? "Click to lay the trim (hold Shift for vertical)" : "Click to place, or drag out a size"); }

static void swatches(int x, int y, int w, int& c, bool& ch) { int s = w / 8; for (int i = 0; i < 8; i++) { vec3 v = A.set.pal.c[i]; ui.rect(x + i * s, y, s - 2, 18, packRGBA(v.x, v.y, v.z, 1)); ui.frame(x + i * s, y, s - 2, 18, i == c ? U_INK : U_LINE); if (i == c) ui.frame(x + i * s + 1, y + 1, s - 4, 16, U_HI); if (ui.over(x + i * s, y, s - 2, 18)) ui.tip = COLOR_NAME[i]; if (ui.hit(x + i * s, y, s - 2, 18)) { c = i; ch = true; ui.focus = 0; } } }

static void leftPanel(int y0, int h) {
    const int x = 8, w = LEFTW - 16; ui.rect(0, y0, LEFTW, h, U_BG); ui.rect(LEFTW - 1, y0, 1, h, U_LINE); static const char* TABS[8] = { "Symbols", "Letters", "Trims", "Insets", "Shapes", "Panels", "Lines", "Bolts" }; static const int TT[8] = { ET_SYMBOL, ET_TEXT, ET_TRIM, ET_INSET, ET_SHAPE, ET_PANEL, ET_LINE, ET_BOLTS }; int y = y0 + 8;
    for (int i = 0; i < 8; i++) { int r = i / 4, n = 4, k = i & 3, bw = w / n; if (ui.button(x + k * bw, y + r * 20, bw - (k < n - 1 ? 2 : 0), 18, TABS[i], A.tab == i)) { A.tab = i; A.scrollLib = 0; } } y += 46;
    int type = TT[A.tab], n = type == ET_SYMBOL ? SY_COUNT : type == ET_TEXT ? (int)g_faces.size() : type == ET_TRIM ? TK_COUNT : type == ET_INSET ? IK_COUNT : type == ET_PANEL ? PK_COUNT : type == ET_LINE ? LK_COUNT : type == ET_SHAPE ? SH_COUNT : BK_COUNT;
    if (type == ET_TEXT) { if (ui.field(x, y, w - 58, A.newText, 48) && A.tool >= ET_TEXT * 1000 && A.tool / 1000 == ET_TEXT) A.proto = protoFor(ET_TEXT, A.face); if (ui.button(x + w - 54, y, 54, 19, "Random", false, "A word from the theme's word bank")) { const Theme& t = THEMES[A.set.theme]; snprintf(A.newText, 48, "%s", t.words[freshSeed() % t.nword]); if (A.tool / 1000 == ET_TEXT && A.tool >= 0) A.proto = protoFor(ET_TEXT, A.face); } y += 25; }
    if (type == ET_SYMBOL || type == ET_TEXT) { int d = ui.drop(x, y, w, 18, "Finish", FINISH_NAME, FI_COUNT, A.newFinish); bool ch = false; if (d >= 0) { A.newFinish = d; if (d == FI_GLOW && (A.newColor == C_INK || A.newColor == C_DARK || A.newColor == C_RECESS)) A.newColor = C_GLOW; ch = true; } y += 22; swatches(x, y, w, A.newColor, ch); if (ch && A.tool >= 0 && A.tool / 1000 == type) A.proto = protoFor(type, A.tool % 1000); y += 26; }
    int cw = type == ET_SYMBOL ? 44 : type == ET_TEXT ? w : 110, ch = type == ET_SYMBOL ? 44 : type == ET_TEXT ? 28 : type == ET_TRIM ? 46 : 72, per = std::max(1, w / cw), vis = y0 + h - y - 6, full = (n + per - 1) / per * ch; if (ui.over(0, y, LEFTW, vis) && ui.in.wheel) A.scrollLib -= ui.in.wheel * 44; A.scrollLib = std::max(0, std::min(A.scrollLib, std::max(0, full - vis))); ui.clip(0, y, LEFTW - 1, vis);
    for (int i = 0; i < n; i++) { int bx = x + i % per * cw, by = y + i / per * ch - A.scrollLib; if (by + ch < y || by > y + vis) continue; bool on = A.tool == type * 1000 + i, ho = ui.over(bx, by, cw - 2, ch - 2); ui.rect(bx, by, cw - 2, ch - 2, U_WHITE); Thumb& t = icon(type, i); bool named = type != ET_SYMBOL && type != ET_TEXT; if (named) { ui.image(bx + 2, by + 2, t.w, t.h, t.p.data()); ui.text(bx + 4, by + ch - 14, elemName(mk(type, i, 0, 0, 9, 9)).c_str()); } else ui.image(bx + (cw - 2 - t.w) / 2, by + (ch - 2 - t.h) / 2, t.w, t.h, t.p.data()); ui.frame(bx, by, cw - 2, ch - 2, on || ho ? U_INK : U_LINE); if (on) ui.frame(bx + 1, by + 1, cw - 4, ch - 4, U_HI); if (ho && type == ET_SYMBOL) ui.tip = SYM[i].name; if (ui.hit(bx, by, cw - 2, ch - 2)) { ui.focus = 0; if (type == ET_TEXT) A.face = i; if (on) A.tool = -1; else pick(type, i); } }
    if (full > vis) { int bh = std::max(20, vis * vis / full); ui.rect(LEFTW - 5, y + (vis - bh) * A.scrollLib / std::max(1, full - vis), 3, bh, U_DIM); } ui.noClip();
}

static void elemProps(int x, int& y, int w) {
    Elem& e = *A.E(); Tex& t = A.T(); bool ch = false; int d; const int R = 18, h2 = (w - 4) / 2; ui.header(x, y, w, TYPE_NAME[e.type]); y += 19;
    static const int KN[ET_COUNT] = { PK_COUNT, IK_COUNT, TK_COUNT, SY_COUNT, 0, LK_COUNT, BK_COUNT, SH_COUNT }; if (e.type == ET_TEXT) { ch |= ui.field(x, y, w, e.text, 48); y += 23; std::vector<std::string> f; for (auto& q : g_faces) f.push_back(q.name); if ((d = ui.drop(x, y, w, 18, "Face", f, e.face)) >= 0) { e.face = d; ch = true; } y += 21; }
    else { std::vector<std::string> v; for (int i = 0; i < KN[e.type]; i++) { Elem q = e; q.kind = i; v.push_back(elemName(q)); } if ((d = ui.drop(x, y, w, 18, "Kind", v, e.kind)) >= 0) { if (e.type == ET_SYMBOL) { e.count = SYM[d].n; e.weight = SYM[d].w; float s = std::max(e.w, e.h), a = SYM[d].aspect; e.w = a >= 1 ? s : s * a; e.h = a >= 1 ? s / a : s; } else { Elem q = mk(e.type, d, e.x, e.y, e.w, e.h); e.count = q.count; e.color = q.color; if (e.type == ET_INSET) e.corner = q.corner; } e.kind = d; ch = true; } y += 21; }
    bool fin = e.type == ET_SYMBOL || e.type == ET_TEXT || e.type == ET_LINE; if (fin) { if ((d = ui.drop(x, y, w, 18, "Finish", FINISH_NAME, FI_COUNT, e.finish)) >= 0) { e.finish = d; if (d == FI_CHROME && e.bevel < 6) { e.bevel = 7; e.depth = 7; } if (d == FI_GLOW && (e.color == C_INK || e.color == C_DARK || e.color == C_RECESS)) e.color = C_GLOW; ch = true; } y += 21; } swatches(x, y, w, e.color, ch); y += 22;
    if (e.type == ET_SHAPE) {
        if ((d = ui.drop(x, y, w, 18, "Does", OP_NAME, OP_COUNT, e.op)) >= 0) { e.op = d; if (d == OP_LINE) { e.bare = false; e.color = C_RECESS; e.depth = 2.5f; e.rim = 3; } ch = true; } y += 21; if (e.op != OP_LINE) { if ((d = ui.drop(x, y, w, 18, "Edge", EDGE_NAME, EG_COUNT, e.edge)) >= 0) { e.edge = d; ch = true; } y += 21; } ch |= ui.toggle(x, y, w, "Keep the color below", e.bare); y += R;
        if (SHAPE_A[e.kind]) { ch |= ui.slider(x, y, w, SHAPE_A[e.kind], e.weight, 0, 1, .02f, 2); y += R; } if (SHAPE_B[e.kind]) { ch |= ui.slider(x, y, w, SHAPE_B[e.kind], e.gap, 0, 1, .02f, 2); y += R; } if (e.kind == SH_KEYED) { ch |= ui.sliderI(x, y, w, "Teeth", e.count, 1, 8); y += R; } if (e.kind == SH_PIPE) { ch |= ui.sliderI(x, y, w, "Route", e.count, 1, 3); y += R; } if (e.kind == SH_CYBER) { ch |= ui.sliderI(x, y, w, "Shape number", e.count, 1, 128); y += R; }
        ch |= ui.slider(x, y, h2, e.op == OP_LEVEL ? "Height" : "Depth", e.depth, e.op == OP_LINE ? 0.f : -48.f, 40, 1, 0); if (e.op != OP_LINE) ch |= ui.slider(x + h2 + 4, y, h2, "Bevel", e.bevel, .5f, 64, 1, 0); y += R; ch |= ui.slider(x, y, h2, "Round", e.corner, 0, 200, 2, 0); if (e.op != OP_RELIEF) ch |= ui.slider(x + h2 + 4, y, h2, e.op == OP_LINE ? "Thickness" : "Seam", e.rim, 0, 16, .5f, 1); y += R;
    }
    bool rnd = e.type == ET_SYMBOL && (e.kind == SY_SIGIL || e.kind == SY_DAGGER || e.kind == SY_WINGS || e.kind == SY_BLOB || e.kind == SY_CIRCUIT);
    bool cnt = e.type == ET_SYMBOL || (e.type == ET_INSET && e.kind != IK_FLAT) || (e.type == ET_TRIM && e.kind != TK_GROOVE && e.kind != TK_RIDGE && e.kind != TK_RAILS && e.kind != TK_STRIPE && e.kind != TK_TWIN) || (e.type == ET_LINE && (e.kind == LK_DASHED || e.kind == LK_HAZARD)) || (e.type == ET_BOLTS && e.kind != BK_CORNERS);
    if (cnt) { ch |= ui.sliderI(x, y, w, rnd ? "Shape number" : "Count", e.count, 1, e.type == ET_TRIM || rnd ? 128 : 48); y += R; }
    bool wt = e.type == ET_SYMBOL || e.type == ET_TEXT || (e.type == ET_INSET && (e.kind == IK_PERF || e.kind == IK_HEX || e.kind >= IK_GRATE)) || (e.type == ET_TRIM && (e.kind == TK_LED || e.kind == TK_SLOTS || e.kind == TK_TEETH || e.kind == TK_CHEVRONS)); if (wt) { ch |= ui.slider(x, y, w, "Weight", e.weight, 0, 1, .02f, 2); y += R; } if (e.type == ET_TEXT && !faceIsGdi(e.face)) { ch |= ui.slider(x, y, w, "Letter gap", e.gap, 0, 1, .02f, 2); y += R; }
    if (e.type != ET_TRIM) { ch |= ui.slider(x, y, h2, "W", e.w, 8, (float)t.w, 4, 0); ch |= ui.slider(x + h2 + 4, y, h2, "H", e.h, 8, (float)t.h, 4, 0); y += R; ch |= ui.slider(x, y, w, "Rotation", e.rot, 0, 360, 5, 0); y += R; } else { ch |= ui.slider(x, y, w, "Thickness", e.h, 8, 200, 2, 0); y += R; }
    bool flat = fin && (e.finish == FI_PAINT || e.finish == FI_SATIN || e.finish == FI_HOLO); if (!flat && e.type != ET_BOLTS && e.type != ET_SHAPE) { ch |= ui.slider(x, y, h2, "Depth", e.depth, 0, 24, .5f, 1); ch |= ui.slider(x + h2 + 4, y, h2, fin && e.finish == FI_CHROME ? "Swell" : "Bevel", e.bevel, .5f, 32, .5f, 1); y += R; }
    bool box = e.type == ET_PANEL || e.type == ET_INSET || (e.type == ET_LINE && e.kind >= LK_FRAME); if (box) { ch |= ui.slider(x, y, h2, "Corner", e.corner, 0, 256, 2, 0); if ((d = ui.drop(x + h2 + 4, y, h2, 15, "", CORNER_NAME, CS_COUNT, e.style)) >= 0) { e.style = d; ch = true; } y += R; }
    if (e.type == ET_INSET || e.type == ET_BOLTS || (e.type == ET_LINE && e.kind != LK_BLOCK && e.kind != LK_HAZARD) || (e.type == ET_PANEL && e.kind == PK_STEPPED)) { ch |= ui.slider(x, y, w, e.type == ET_INSET ? "Rim" : e.type == ET_BOLTS ? "Bolt size" : e.type == ET_PANEL ? "Step" : "Thickness", e.rim, 1, 48, 1, 0); y += R; }
    if ((d = ui.drop(x, y, w, 18, "Mirror", MIRROR_NAME, 4, e.mirror)) >= 0) { e.mirror = d; ch = true; } y += 21;
    int hw = w / 2; if (e.type == ET_TRIM) { ch |= ui.toggle(x, y, hw, "Vertical", e.vert); } ch |= ui.toggle(x + (e.type == ET_TRIM ? hw : 0), y, hw, "Flip", e.flip); if (e.type != ET_TRIM) { ch |= ui.toggle(x + hw, y, hw, "Keep on reroll", e.lock); y += R; } else { y += R; ch |= ui.toggle(x, y, w, "Keep on reroll", e.lock); y += R; }
    int b = w / 3; if (ui.button(x, y, b - 2, 18, "Forward", false, "Move up one layer  ]")) moveLayer(1); else if (ui.button(x + b, y, b - 2, 18, "Back", false, "Move down one layer  [")) moveLayer(-1); else if (e.type != ET_TRIM && ui.button(x + 2 * b, y, b, 18, "Fit plate", false, "Center on the plate below and fill it")) { fitPlate(*A.E()); ch = true; } y += 21;
    if (ui.button(x, y, b - 2, 18, "Copy", false, "Ctrl+D")) dupSel(); else if (ui.button(x + b, y, b - 2, 18, "Delete", false, "Del")) deleteSel(); else if (ui.button(x + 2 * b, y, b, 18, "Done", false, "Esc")) deselect(); y += 24; if (ch && A.E()) { cleanElem(*A.E(), t.w, t.h); mark(); }
}
static void texProps(int x, int& y, int w) {
    Tex& t = A.T(); const int R = 18, h2 = (w - 4) / 2; bool ch = false, re = false; ui.header(x, y, w, "Texture"); y += 19; char nm[32]; snprintf(nm, sizeof nm, "%s", t.name.c_str()); if (ui.field(x, y, h2 + 10, nm, 32)) { std::string s = nm; for (auto& c : s) if (strchr("\\/:*?<>|", c)) c = '_'; if (!s.empty()) { t.name = s; A.changed = true; } }
    std::vector<std::string> sz; int cs = -1; for (int i = 0; i < 12; i++) { char b[32]; snprintf(b, sizeof b, "%d x %d", SIZES[i][0], SIZES[i][1]); sz.push_back(b); if (t.w == SIZES[i][0] && t.h == SIZES[i][1]) cs = i; } int d = ui.drop(x + h2 + 14, y, h2 - 10, 19, "", sz, cs); if (d >= 0) { float kx = (float)SIZES[d][0] / t.w, ky = (float)SIZES[d][1] / t.h; t.w = SIZES[d][0]; t.h = SIZES[d][1]; for (auto& e : t.el) { e.x *= kx; e.y *= ky; cleanElem(e, t.w, t.h); } re = true; A.fit = true; } y += 23;
    if (ui.button(x, y, h2, 20, "Tiles across", t.tileX, "Left and right edges meet")) { t.tileX = !t.tileX; re = true; } if (ui.button(x + h2 + 4, y, h2, 20, "Tiles down", t.tileY, "Top and bottom edges meet")) { t.tileY = !t.tileY; re = true; } y += 23;
    if (ui.button(x, y, h2, 20, "Add variant", false, "One more texture of this kind, matching the set")) { addVariant(); return; } if (ui.button(x + h2 + 4, y, h2, 20, "Remove", false, "Take this texture out of the set (Undo brings it back)")) { removeTex(); return; } y += 26;
    ui.header(x, y, w, "Layout"); y += 19; const Theme& th = THEMES[A.set.theme]; const char* const* own = th.designs(t); const int now = !own ? std::min(t.layout, th.nlayout - 1) : t.layout ? 1 + t.var % (th.ndesign - 1) : 0;
    if ((d = ui.drop(x, y, w, 18, "Design", own ? own : th.layouts, own ? th.ndesign : th.nlayout, now)) >= 0) { t.layout = own ? (d ? LY_BANDS : 0) : d; if (own && d) t.var = d - 1; if (sharedPlating(t)) t.wear = .1f; t.gap = d ? 3.f : 5; t.bevel = d ? 3.f : 4; t.corner = d ? 0.f : 12; genPlates(t); dressTex(th, t, freshSeed()); deselect(); A.scrollLay = 0; ch = true; } y += 24;
    if (t.layout) { ch |= ui.slider(x, y, h2, "Edge gap", t.gap, 0, 24, 1, 0); ch |= ui.slider(x + h2 + 4, y, h2, "Wear", t.wear, 0, 1, .02f, 2); y += R; ch |= ui.slider(x, y, h2, "Decals", t.density, 0, 1, .05f, 2); if (sharedPlating(t) && ui.button(x + h2 + 4, y - 1, h2, 17, "New plating", false, "New base plates for every clean wall of the set, so they keep fitting together")) { newPlating(); return; } y += R + 2;
        if (ui.button(x, y, h2, 20, "New variation", false, t.layout == LY_CLEAN ? "A clean wall is only plating: use New plating" : sharedPlating(t) ? "Something else on the same plating; kept elements stay" : "The same design with new proportions, parts and decals; kept elements stay") && t.layout != LY_CLEAN) { redoTex(th, t, freshSeed(), false); deselect(); ch = true; } if (ui.button(x + h2 + 4, y, h2, 20, "Clear details")) { t.el.clear(); deselect(); ch = true; } y += 26; if (re) { genPlates(t); A.plate = -1; ch = true; } if (ch) mark(); return; }
    re |= ui.sliderI(x, y, h2, "Columns", t.cols, 1, std::min(12, t.w / 48)); re |= ui.sliderI(x + h2 + 4, y, h2, "Rows", t.rows, 1, std::min(12, t.h / 48)); y += R; re |= ui.slider(x, y, h2, "Merge", t.merge, 0, 1, .05f, 2); re |= ui.slider(x + h2 + 4, y, h2, "Uneven", t.uneven, 0, 1, .05f, 2); y += R; re |= ui.slider(x, y, h2, "Variety", t.variety, 0, 1, .05f, 2); ch |= ui.slider(x + h2 + 4, y, h2, "Wear", t.wear, 0, 1, .02f, 2); y += R; ch |= ui.slider(x, y, h2, "Gap", t.gap, 0, 24, 1, 0); ch |= ui.slider(x + h2 + 4, y, h2, "Bevel", t.bevel, .5f, 20, .5f, 1); y += R; ch |= ui.slider(x, y, h2, "Corner", t.corner, 0, 64, 1, 0); if ((d = ui.drop(x + h2 + 4, y, h2, 15, "", CORNER_NAME, CS_COUNT, t.style)) >= 0) { t.style = d; ch = true; } y += R + 3;
    if (ui.button(x, y, h2, 20, "New plates")) { t.seed = freshSeed(); re = true; } if (ui.button(x + h2 + 4, y, h2, 20, "New details", false, "Rerolls everything on top except kept elements")) { dressTex(THEMES[A.set.theme], t, freshSeed()); deselect(); ch = true; } y += 23; ch |= ui.slider(x, y, h2, "Busyness", t.density, 0, 1, .05f, 2); if (ui.button(x + h2 + 4, y - 1, h2, 17, "Clear details")) { t.el.clear(); deselect(); ch = true; } y += 23;
    if (A.plate >= 0 && A.plate < (int)t.plates.size() && !re) { Plate& p = t.plates[A.plate]; ui.header(x, y, w, "Selected plate"); y += 19; swatches(x, y, w, p.tone, ch); y += 22; if ((d = ui.drop(x, y, w, 18, "Detail", DETAIL_NAME, PD_COUNT, p.detail)) >= 0) { p.detail = d; ch = true; } y += 21; ch |= ui.slider(x, y, h2, "Lift", p.lift, -6, 12, .5f, 1); ch |= ui.slider(x + h2 + 4, y, h2, "Shade", p.shade, -.3f, .3f, .01f, 2); y += R + 5; }
    if (re) { genPlates(t); A.plate = -1; ch = true; } if (ch) mark();
}
static void rightPanel(int x0, int y0, int h) {
    const int x = x0 + 8, w = RIGHTW - 16, h2 = (w - 4) / 2; ui.rect(x0, y0, RIGHTW, h, U_BG); ui.rect(x0, y0, 1, h, U_LINE); int y = y0 + 8; if (A.E()) elemProps(x, y, w); else texProps(x, y, w);
    ui.header(x, y, w, "Set colors"); y += 19; bool ch = false; int s = A.swatch; swatches(x, y, w, s, ch); if (ch) A.swatch = s == A.swatch ? -1 : s; y += 22; if (A.swatch >= 0) { vec3& c = A.set.pal.c[A.swatch]; bool m = ui.slider(x, y, w, "Red", c.x, 0, 1, 1 / 255.f, 2); y += 17; m |= ui.slider(x, y, w, "Green", c.y, 0, 1, 1 / 255.f, 2); y += 17; m |= ui.slider(x, y, w, "Blue", c.z, 0, 1, 1 / 255.f, 2); y += 17; m |= ui.slider(x, y, w, "Bare metal", A.set.pal.m[A.swatch], 0, 1, .02f, 2); y += 19; if (m) { A.palIdx = -1; markAll(); } } y += 2;
    ui.header(x, y, w, "Export"); y += 19; static const char* SC[3] = { "x1", "x2", "x4" }; int d = ui.drop(x, y, h2, 18, "Size", SC, 3, A.exScale == 4 ? 2 : A.exScale - 1); if (d >= 0) A.exScale = 1 << d; static const char* NM[2] = { "OpenGL", "DirectX" }; if ((d = ui.drop(x + h2 + 4, y, h2, 18, "Normals", NM, 2, A.dx_)) >= 0) A.dx_ = d == 1; y += 24;
    Tex& t = A.T(); ui.header(x, y, w, "Layers"); y += 17; int vis = (y0 + h - y - 4) / 15 * 15, n = (int)t.el.size(); if (vis < 15) return; if (ui.over(x, y, w, vis) && ui.in.wheel) A.scrollLay -= ui.in.wheel * 45; A.scrollLay = std::max(0, std::min(A.scrollLay, n * 15 - vis)); ui.clip(x, y, w, vis); if (!n) ui.text(x + 5, y + 5, "Pick something on the left", U_DIM);
    for (int i = 0; i < n; i++) { int k = n - 1 - i, by = y + i * 15 - A.scrollLay; if (by < y - 15 || by > y + vis) continue; Elem& e = t.el[k]; bool on = k == A.sel, ho = ui.over(x, by, w, 15); if (on || ho) ui.rect(x, by, w, 15, on ? U_HI : U_WHITE); vec3 c = A.set.pal.c[e.color]; ui.rect(x + 4, by + 4, 7, 7, packRGBA(c.x, c.y, c.z, 1)); ui.frame(x + 3, by + 3, 9, 9, U_LINE); ui.text(x + 17, by + 3, elemName(e).c_str(), U_INK, w - 60); if (e.lock) ui.text(x + w - 32, by + 3, "kept", U_DIM); if (ui.hit(x, by, w, 15)) { A.sel = k; A.plate = -1; A.mode = MO_EDIT; ui.focus = 0; } } ui.noClip();
}

static void topBar(int W) {
    ui.rect(0, 0, W, TOP, U_BG); ui.rect(0, TOP - 1, W, 1, U_LINE); ui.rect(0, 0, 86, TOP - 1, U_DARK); ui.text(10, 9, "ggtexture", U_HI); int x = 94, d; std::vector<std::string> v; for (int i = 0; i < NTHEME; i++) v.push_back(THEMES[i].name); if ((d = ui.drop(x, 4, 120, 20, "Theme", v, A.set.theme)) >= 0 && d != A.set.theme) { A.set.theme = d; applyPalette(0); newSet(freshSeed()); } x += 124;
    const Theme& th = THEMES[A.set.theme]; v.clear(); for (int i = 0; i < th.npal; i++) v.push_back(th.pals[i].name); if (A.palIdx < 0) v.push_back("Custom"); if ((d = ui.drop(x, 4, 150, 20, "Colors", v, A.palIdx < 0 ? th.npal : A.palIdx)) >= 0 && d < th.npal) applyPalette(d); x += 158;
    if ((d = ui.drop(x, 4, 98, 20, "Size", SIZE_NAME, NSIZE, A.size)) >= 0 && d != A.size) resizeSet(d); if (ui.over(x, 4, 98, 20)) ui.tip = "How many variants of every piece a set has"; x += 102;
    if (ui.button(x, 4, 96, 20, "Generate set", false, "A whole new matching set")) newSet(freshSeed()); x += 100; if (ui.button(x, 4, 110, 20, "Reroll texture", false, "Only the one being edited; kept elements stay")) { Tex& t = A.T(); if (t.layout == LY_CLEAN) newPlating(); else { redoTex(th, t, freshSeed(), true); deselect(); mark(); } } x += 118;
    if (ui.button(x, 4, 46, 20, "Undo", false, "Ctrl+Z")) restore(A.undo, A.redo); x += 49; if (ui.button(x, 4, 46, 20, "Redo", false, "Ctrl+Y")) restore(A.redo, A.undo); x += 54;
    if (ui.button(x, 4, 46, 20, "Open", false, "Ctrl+O")) { if (!A.noShell) fileDialog(false); ui.in = Input(); } x += 49; if (ui.button(x, 4, 46, 20, "Save", false, "Ctrl+S")) { if (!A.noShell) fileDialog(true); ui.in = Input(); } x += 54; if (ui.button(x, 4, 104, 20, "Export texture", false, "All maps of this texture as PNG") && A.exAt < 0) startExport(A.cur, A.cur + 1); x += 107; if (ui.button(x, 4, 78, 20, "Export set", false, "All maps of the whole set as PNG") && A.exAt < 0) startExport(0, setN());
}
static void viewBar(int x, int y, int w) {
    ui.rect(x, y, w, VBAR, U_BG2); ui.rect(x, y + VBAR - 1, w, 1, U_LINE); static const char* MN[4] = { "Edit", "Tile preview", "Wall", "Corridor" }; static const int MW[4] = { 44, 88, 44, 66 }; static const char* MT[4] = { "1", "2 - the texture repeated", "3 - the texture as a wall, at an angle", "4 - the whole set in a room" }; int bx = x + 6; for (int i = 0; i < 4; i++) { if (ui.button(bx, y + 3, MW[i], 18, MN[i], A.mode == MODE_ORDER[i], MT[i])) { A.mode = MODE_ORDER[i]; A.fit = true; A.tool = -1; } bx += MW[i] + 2; } bx += 10;
    if (A.mode != MO_ROOM && A.mode != MO_WALL) { for (int i = 0; i < 8; i++) { int bw = UI::textW(MAP_NAME[i]) + 12; if (ui.button(bx, y + 3, bw, 18, MAP_NAME[i], A.map == i)) A.map = i; bx += bw + 1; } bx += 9; }
    if (A.mode == MO_TILE) { static const char* TN[8] = { "Endless", "2 x 2", "3 x 3", "4 x 4", "5 x 5", "6 x 6", "7 x 7", "8 x 8" }; int d = ui.drop(bx, y + 3, 86, 18, "", TN, 8, A.tiles); if (d >= 0) { A.tiles = d; A.fit = true; } bx += 92; ui.toggle(bx, y + 4, 90, "Show seams", A.seams); }
    else if (A.mode == MO_EDIT) { ui.toggle(bx, y + 4, 60, "Snap", A.snap); int d = ui.drop(bx + 66, y + 3, std::max(70, std::min(126, x + w - bx - 70)), 18, "Mirror", MIRROR_NAME, 4, A.mirror); if (d >= 0) A.mirror = d; } else if (A.mode == MO_WALL) ui.text(bx, y + 8, "Drag to turn, right drag to slide, wheel to zoom", U_DIM); else ui.text(bx, y + 8, "Drag to look, WASD to walk", U_DIM);
}
static void strip(int x, int y, int w) {
    ui.rect(x, y, w, STRIP, U_BG); ui.rect(x, y, w, 1, U_LINE); const Theme& th = THEMES[A.set.theme]; int tx = x + 6, left = 0; ui.clip(x, y, w, STRIP);
    for (int o = 0; o < th.nrole; o++) { const int role = th.order[o], f = roleTex(role); if (f < 0) continue; int bw = UI::textW(th.roles[role].tab) + 12; if (ui.button(tx, y + 5, bw, 17, th.roles[role].tab, A.T().role == role) && A.T().role != role) selectTex(f); tx += bw + 2; }
    for (int i = 0; i < setN(); i++) left += A.dirty[i]; if (left > 1) { char b[48]; snprintf(b, sizeof b, "Rendering, %d to go", left); int bw = UI::textW(b); if (tx + 8 + bw < x + w - 6) ui.text(x + w - 8 - bw, y + 9, b, U_DIM); }
    const int y0 = y + 26, ch = STRIP - 36, vis = w - 12; auto cell = [&](const Tex& t) { return std::max(std::max((int)(t.w * (float)TH / std::max(t.w, t.h)), UI::textW(t.name.c_str())), 40) + 12; }; int full = 0, c0 = 0, c1 = 0; for (int i = 0; i < setN(); i++) { int c = cell(A.set.t[i]); if (i == A.cur) { c0 = full; c1 = full + c; } full += c + 3; }
    if (A.shown != A.cur) { A.shown = A.cur; if (c0 - 40 < A.scrollSet) A.scrollSet = c0 - 40; if (c1 + 40 > A.scrollSet + vis) A.scrollSet = c1 + 40 - vis; } if (ui.over(x, y, w, STRIP) && ui.in.wheel) A.scrollSet -= ui.in.wheel * 120; A.scrollSet = std::max(0, std::min(A.scrollSet, std::max(0, full - vis)));
    int bx = x + 6 - A.scrollSet, go = -1; for (int i = 0; i < setN(); i++) {
        const int c = cell(A.set.t[i]); if (bx + c > x && bx < x + w) { ui.clip(x + 6, y0, vis, ch); bool on = i == A.cur, ho = ui.over(bx, y0, c, ch); ui.rect(bx, y0, c, ch, on ? U_HI : ho ? U_WHITE : U_BG2); ui.frame(bx, y0, c, ch, on ? U_INK : U_LINE); Thumb& t = A.th[i]; if (t.w) ui.image(bx + (c - t.w) / 2, y0 + 4 + (TH - t.h) / 2, t.w, t.h, t.p.data()); ui.text(bx + (c - UI::textW(A.set.t[i].name.c_str())) / 2, y0 + 92, A.set.t[i].name.c_str()); if (ui.hit(bx, y0, c, ch)) go = i; } bx += c + 3;
    }
    ui.clip(x, y, w, STRIP); if (full > vis) { int bw = std::max(30, vis * vis / full); ui.rect(x + 6 + (vis - bw) * A.scrollSet / std::max(1, full - vis), y + STRIP - 7, bw, 3, U_DIM); } ui.noClip(); if (go >= 0 && go != A.cur) { selectTex(go); A.shown = go; }
}

static void corners(const Elem& e, float* px, float* py) { float r = e.rot * PI / 180, c = cosf(r), s = sinf(r); for (int i = 0; i < 4; i++) { float x = (i == 1 || i == 2 ? 1 : -1) * e.w / 2, y = (i >= 2 ? 1 : -1) * e.h / 2; toScr(e.x + x * c - y * s, e.y + x * s + y * c, px[i], py[i]); } }
static void outline(const Elem& e, u32 c, int dash) { Tex& t = A.T(); if (e.type == ET_TRIM) { float x0, y0, x1, y1; if (e.vert) { toScr(e.x - e.h / 2, 0, x0, y0); toScr(e.x + e.h / 2, (float)t.h, x1, y1); } else { toScr(0, e.y - e.h / 2, x0, y0); toScr((float)t.w, e.y + e.h / 2, x1, y1); } ui.line(x0, y0, x1, y0, c, dash); ui.line(x0, y1, x1, y1, c, dash); ui.line(x0, y0, x0, y1, c, dash); ui.line(x1, y0, x1, y1, c, dash); return; } float x[4], y[4]; corners(e, x, y); for (int i = 0; i < 4; i++) ui.line(x[i], y[i], x[(i + 1) & 3], y[(i + 1) & 3], c, dash); }
static void outline2(const Elem& e, int dash) { outline(e, rgb(0x141613), 0); ui.clipX0++; outline(e, U_HI, dash); ui.clipX0--; }

static void viewport() {
    Input& in = ui.in; Tex& t = A.T(); bool ho = ui.over(A.vx, A.vy, A.vw, A.vh); ui.clip(A.vx, A.vy, A.vw, A.vh); float mx, my; toTex(in.mx, in.my, mx, my); int ddx = in.mx - A.lx, ddy = in.my - A.ly; A.lx = in.mx; A.ly = in.my;
    if (A.mode == MO_ROOM) { if (ho && in.press) { A.drag = 9; ui.focus = 0; ui.active = -2; } if (!in.down) A.drag = 0; if (A.drag == 9) { A.cam[3] += ddx * .004f; A.pitch = clampf(A.pitch - ddy * .004f, -1.4f, 1.4f); } if (ho && in.wheel) { A.cam[0] += sinf(A.cam[3]) * in.wheel * .7f; A.cam[2] += cosf(A.cam[3]) * in.wheel * .7f; } A.cam[0] = clampf(A.cam[0], -1.9f, 1.9f); A.cam[2] = clampf(A.cam[2], -19, 19); ui.noClip(); return; }
    if (A.mode == MO_WALL) {
        if (ho && (in.press || in.rpress)) { A.drag = in.rpress ? 8 : 9; ui.focus = 0; ui.active = -2; } if (!in.down && !in.rdown) A.drag = 0; float k = A.wall[2] / A.vh; if (A.drag == 9) { A.wall[0] = clampf(A.wall[0] - ddx * .005f, -1.25f, 1.25f); A.wall[1] = clampf(A.wall[1] + ddy * .005f, -1.1f, 1.1f); }
        if (A.drag == 8) { A.panX -= ddx * k / std::max(.3f, cosf(A.wall[0])); A.panY -= ddy * k / std::max(.3f, cosf(A.wall[1])); } if (ho && in.wheel) A.wall[2] = clampf(A.wall[2] * powf(1.15f, -(float)in.wheel), 240, 9000); ui.noClip(); return;
    }
    if (ho && in.wheel) { float z = clampf(A.zoom * powf(1.18f, (float)in.wheel), .04f, 16); A.panX = mx - (mx - A.panX) * A.zoom / z; A.panY = my - (my - A.panY) * A.zoom / z; A.zoom = z; toTex(in.mx, in.my, mx, my); }
    if ((ho && in.rpress) || (A.mode == MO_TILE && ho && in.press)) { A.drag = 8; ui.focus = 0; ui.active = -2; } if (A.drag == 8) { if (in.rdown || in.down) { A.panX -= ddx / A.zoom; A.panY -= ddy / A.zoom; } else A.drag = 0; }
    float x0, y0, x1, y1; toScr(0, 0, x0, y0); toScr((float)t.w, (float)t.h, x1, y1);
    if (A.mode == MO_TILE) { if (A.seams) { u32 c = rgb(0xFF2FA0); float sw = t.w * A.zoom, sh = t.h * A.zoom; int n = A.tiles + 1; if (t.tileX && sw > 6) for (int i = A.tiles ? 0 : (int)floorf((A.vx - x0) / sw); i <= (A.tiles ? n : (int)((A.vx + A.vw - x0) / sw)); i++) ui.line(x0 + i * sw, t.tileY && !A.tiles ? (float)A.vy : y0, x0 + i * sw, t.tileY ? (A.tiles ? y0 + n * sh : (float)A.vy + A.vh) : y1, c, 4); if (t.tileY && sh > 6) for (int i = A.tiles ? 0 : (int)floorf((A.vy - y0) / sh); i <= (A.tiles ? n : (int)((A.vy + A.vh - y0) / sh)); i++) ui.line(t.tileX && !A.tiles ? (float)A.vx : x0, y0 + i * sh, t.tileX ? (A.tiles ? x0 + n * sw : (float)A.vx + A.vw) : x1, y0 + i * sh, c, 4); } ui.noClip(); return; }
    // edit mode
    u32 fr = rgb(0xF1F3EE); ui.frame((int)x0 - 1, (int)y0 - 1, (int)(x1 - x0) + 2, (int)(y1 - y0) + 2, fr);
    if (A.tool >= 0) {
        Elem g = A.proto; if (g.type == ET_TRIM) g.vert = in.shift; g.x = snapTo(mx, true, g.type == ET_TRIM ? g.h / 2 : g.w / 2); g.y = snapTo(my, false, g.h / 2);
        if (ho && in.press) { A.drag = 7; A.dx = g.type == ET_TRIM ? g.x : roundf(mx / 8) * 8; A.dy = g.type == ET_TRIM ? g.y : roundf(my / 8) * 8; A.moved = false; ui.active = -2; ui.focus = 0; }
        if (A.drag == 7) { float w = fabsf(mx - A.dx), h = fabsf(my - A.dy); if (g.type != ET_TRIM && std::max(w, h) * A.zoom > 10) { A.moved = true; if ((g.type == ET_SYMBOL || g.type == ET_TEXT) && !in.shift) { float k = std::max(w / g.w, h / g.h); w = g.w * k; h = g.h * k; } else if (A.snap && !in.alt) { w = roundf(w / 8) * 8; h = roundf(h / 8) * 8; } g.w = std::max(w, 8.f); g.h = std::max(h, 8.f); g.x = A.dx + (mx < A.dx ? -1 : 1) * g.w / 2; g.y = A.dy + (my < A.dy ? -1 : 1) * g.h / 2; if (g.kind == IK_FAN && g.type == ET_INSET) g.corner = std::min(g.w, g.h) / 2; } if (in.release) { A.drag = 0; placeElem(g); if (!in.ctrl) A.tool = -1; else A.sel = -1; ui.noClip(); return; } }
        if (ho || A.drag == 7) outline2(g, 3); ui.noClip(); return;
    }
    Elem* e = A.E(); static const int HX[8] = { -1, 0, 1, 1, 1, 0, -1, -1 }, HY[8] = { -1, -1, -1, 0, 1, 1, 1, 0 }; float hsx[9], hsy[9]; int nh = 0;
    if (e) { if (e->type == ET_TRIM) { float c = e->vert ? t.h / 2.f : t.w / 2.f; if (e->vert) { toScr(e->x - e->h / 2, c, hsx[0], hsy[0]); toScr(e->x + e->h / 2, c, hsx[1], hsy[1]); } else { toScr(c, e->y - e->h / 2, hsx[0], hsy[0]); toScr(c, e->y + e->h / 2, hsx[1], hsy[1]); } nh = 2; } else { float r = e->rot * PI / 180, c = cosf(r), s = sinf(r); for (int i = 0; i < 8; i++) { float X = HX[i] * e->w / 2, Y = HY[i] * e->h / 2; toScr(e->x + X * c - Y * s, e->y + X * s + Y * c, hsx[i], hsy[i]); } float Y = -e->h / 2 - 22 / A.zoom; toScr(e->x - Y * s, e->y + Y * c, hsx[8], hsy[8]); nh = 9; } }
    if (ho && in.press) {
        ui.focus = 0; ui.active = -2; A.moved = false; int g = -1; for (int i = nh - 1; i >= 0; i--) if (fabsf(hsx[i] - in.mx) < 7 && fabsf(hsy[i] - in.my) < 7) { g = i; break; }
        if (g >= 0) { A.start = *e; A.drag = g == 8 ? 3 : 2; A.hx = e->type == ET_TRIM ? (g ? 1 : -1) : HX[g & 7]; A.hy = e->type == ET_TRIM ? 0 : HY[g & 7]; if (g == 8) A.hx = A.hy = 0; }
        else { int i = hitElem(mx, my); if (i >= 0) { A.sel = i; A.plate = -1; A.start = t.el[i]; A.dx = mx; A.dy = my; A.dsx = A.msx; A.dsy = A.msy; A.drag = 1; if (in.alt) { dupSel(); A.T().el[A.sel] = A.start; } } else { deselect(); A.plate = hitPlate(mx, my); } } e = A.E();
    }
    if (e && A.drag >= 1 && A.drag <= 3 && in.down && (ddx || ddy || A.moved)) {
        A.moved = true; Elem o = *e;
        if (A.drag == 1) { float X = A.start.x + (mx - A.dx) * A.dsx, Y = A.start.y + (my - A.dy) * A.dsy; if (in.shift && e->type != ET_TRIM) { if (fabsf(mx - A.dx) > fabsf(my - A.dy)) Y = A.start.y; else X = A.start.x; } if (e->type != ET_TRIM || e->vert) e->x = snapTo(X, true, e->type == ET_TRIM ? e->h / 2 : e->w / 2); if (e->type != ET_TRIM || !e->vert) e->y = snapTo(Y, false, e->h / 2); wrapPos(*e); }
        else if (A.drag == 3) { float a = atan2f(my - e->y, mx - e->x) * 180 / PI + 90; e->rot = wrapf(in.alt ? a : roundf(a / 15) * 15, 360); }
        else if (e->type == ET_TRIM) { float d = e->vert ? mx - e->x : my - e->y; e->h = clampf(roundf(fabsf(d) * 2 / 2) * 2, 8, 200); }
        else { float r = A.start.rot * PI / 180, c = cosf(r), s = sinf(r), X = mx - A.start.x, Y = my - A.start.y, l = X * c + Y * s, m = -X * s + Y * c, sw = A.start.w, sh = A.start.h, nw = sw, nh2 = sh; if (A.hx) nw = std::max(8.f, l * A.hx + sw / 2); if (A.hy) nh2 = std::max(8.f, m * A.hy + sh / 2); bool keep = A.hx && A.hy && (e->type == ET_SYMBOL || e->type == ET_TEXT) != in.shift; if (keep) { float k = std::max(nw / sw, nh2 / sh); nw = sw * k; nh2 = sh * k; } else if (A.snap && !in.alt) { nw = std::max(8.f, roundf(nw / 4) * 4); nh2 = std::max(8.f, roundf(nh2 / 4) * 4); } nw = std::min(nw, (float)t.w); nh2 = std::min(nh2, (float)t.h); float cx = A.hx * (nw - sw) / 2, cy = A.hy * (nh2 - sh) / 2; e->w = nw; e->h = nh2; e->x = A.start.x + cx * c - cy * s; e->y = A.start.y + cx * s + cy * c; wrapPos(*e); if (e->type == ET_INSET && e->kind == IK_FAN) e->corner = std::min(nw, nh2) / 2; }
        if (memcmp(&o, e, sizeof(Elem))) mark();
    }
    if (!in.down && A.drag < 7) A.drag = 0;
    if (e) { outline2(*e, 4); if (e->type != ET_TRIM && nh == 9) ui.line(hsx[1], hsy[1], hsx[8], hsy[8], U_HI); for (int i = 0; i < nh; i++) { int X = (int)hsx[i], Y = (int)hsy[i]; ui.rect(X - 3, Y - 3, 7, 7, U_INK); ui.rect(X - 2, Y - 2, 5, 5, i == 8 ? rgb(0xFF2FA0) : U_HI); } }
    else if (A.plate >= 0 && A.plate < (int)t.plates.size()) { Plate& p = t.plates[A.plate]; Elem q; q.type = ET_PANEL; q.x = p.x + p.w / 2; q.y = p.y + p.h / 2; q.w = p.w; q.h = p.h; outline2(q, 6); }
    else if (ho && !A.drag) { int i = hitElem(mx, my); if (i >= 0) outline(t.el[i], fr, 2); }
    ui.noClip();
}

static void shortcuts() {
    Input& in = ui.in; if (ui.focus || ui.dropId) return; bool c = in.ctrl; if (c && in.key('Z')) restore(in.shift ? A.redo : A.undo, in.shift ? A.undo : A.redo); if (c && in.key('Y')) restore(A.redo, A.undo); if (c && in.key('D')) dupSel(); if (in.key(VK_DELETE) || in.key(VK_BACK)) deleteSel(); if (in.key(VK_ESCAPE)) { if (A.tool >= 0) A.tool = -1; else deselect(); } if (in.key(VK_OEM_4)) moveLayer(-1); if (in.key(VK_OEM_6)) moveLayer(1);
    if (c && in.key('S') && !A.noShell) { fileDialog(true); ui.in = Input(); return; } if (c && in.key('O') && !A.noShell) { fileDialog(false); ui.in = Input(); return; } if (!c) for (int i = 0; i < 4; i++) if (in.key('1' + i)) { A.mode = MODE_ORDER[i]; A.fit = true; A.tool = -1; } if (!c && in.key('F')) A.fit = true; if (in.key(VK_PRIOR)) selectTex((A.cur + setN() - 1) % setN()); if (in.key(VK_NEXT)) selectTex((A.cur + 1) % setN());
    if (Elem* e = A.E()) { float s = in.shift ? 16.f : 2.f, X = 0, Y = 0; if (in.key(VK_LEFT)) X = -s; if (in.key(VK_RIGHT)) X = s; if (in.key(VK_UP)) Y = -s; if (in.key(VK_DOWN)) Y = s; if (X || Y) { e->x += X; e->y += Y; wrapPos(*e); mark(); } }
    if (A.mode == MO_ROOM && !c) { static double last = 0; double now = nowMs(); float v = (float)std::min(now - last, 50.0) * .005f, f = 0, s = 0; last = now; if (in.held['W']) f = v; if (in.held['S']) f = -v; if (in.held['A']) s = -v; if (in.held['D']) s = v; if (f || s) A.wantFrame = true; A.cam[0] = clampf(A.cam[0] + sinf(A.cam[3]) * f + cosf(A.cam[3]) * s, -1.9f, 1.9f); A.cam[2] = clampf(A.cam[2] + cosf(A.cam[3]) * f - sinf(A.cam[3]) * s, -19, 19); }
}

// one frame: UI, edits, rendering what changed, drawing. w, h are window pixels, k the UI scale
static bool appFrame(int w, int h, int k, std::vector<u32>* shot = nullptr) {
    int W = w / k, H = h / k; if (W < 200 || H < 200) return false; ui.begin(W, H); A.vx = LEFTW; A.vy = TOP + VBAR; A.vw = std::max(40, W - LEFTW - RIGHTW); A.vh = std::max(40, H - TOP - VBAR - STRIP); if (A.fit) fitView();
    shortcuts(); viewport(); leftPanel(TOP, H - TOP); rightPanel(W - RIGHTW, TOP, H - TOP); viewBar(LEFTW, TOP, A.vw); strip(LEFTW, H - STRIP, A.vw); topBar(W); if (A.fit) fitView();
    if (!ui.tip.empty()) { int tw = UI::textW(ui.tip.c_str()) + 10, x = std::max(2, std::min(ui.in.mx + 12, W - tw - 2)), y = std::min(ui.in.my + 18, H - 20); ui.rect(x, y, tw, 17, U_DARK); ui.text(x + 5, y + 4, ui.tip.c_str(), U_WHITE); }
    else if (!A.status.empty() && (nowMs() - A.statusT < 6000 || A.exAt >= 0)) { int tw = UI::textW(A.status.c_str()) + 12, y = A.vy + A.vh - 24; ui.rect(A.vx + 6, y, tw, 18, U_DARK); ui.text(A.vx + 12, y + 5, A.status.c_str(), U_WHITE); }
    ui.endDrop(); if (!ui.in.down && !ui.focus) commit();
    static const int BR[14] = { R_WALL, R_TECH, R_FLOOR, R_CEILING, R_GRAPHIC, R_TRIM, R_PILLAR, R_LIGHTS, -1, R_PLAIN, R_PLAIN, R_CLEAN, R_WALL, R_TECH }, BN[14] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 1, 1 };   // what the shader's 14 slots hold: the corridor's pieces, and the texture being edited
    for (int i = 0; i < 14; i++) { int b = BR[i] < 0 ? A.cur : roleTex(BR[i], BN[i]); if (b < 0) b = roleTex(R_WALL, BN[i]); V.bind[i] = b < 0 ? A.cur : b; }
    if (A.dirty[A.cur]) renderTex(A.cur); else if (!ui.in.down && !ui.in.rdown) { int k = -1; if (A.mode == MO_ROOM) for (int b : V.bind) if (A.dirty[b]) { k = b; break; } for (int i = 0; i < setN() && k < 0; i++) if (A.dirty[i]) k = i; if (k >= 0) renderTex(k); }
    Tex& t = A.T(); PushC p = {}; p.vp[0] = (float)A.vx * k; p.vp[1] = (float)A.vy * k; p.vp[2] = (float)A.vw * k; p.vp[3] = (float)A.vh * k; p.pan[0] = A.panX; p.pan[1] = A.panY; p.zoom = A.zoom * k; p.ang = A.ang; p.size[0] = (float)t.w; p.size[1] = (float)t.h; p.mode = A.mode; p.map = A.map; p.slot = 8; p.flags = (t.tileX ? 1 : 0) | (t.tileY ? 2 : 0); p.count = A.tiles ? A.tiles + 1 : 0; p.uik = k; memcpy(p.cam, A.cam, sizeof p.cam); p.pitch = A.pitch; p.fov = 1.f; if (A.mode == MO_WALL) for (int i = 0; i < 3; i++) p.cam[i] = A.wall[i];
    bool ok = vkFrame(ui.px.data(), W, H, w, h, p, shot); stepExport(); return ok;
}
static bool appBusy() { if (A.exAt >= 0 || ui.dropResId || !V.ok) return A.exAt >= 0 || ui.dropResId; for (int i = 0; i < setN(); i++) if (A.dirty[i]) return true; return false; }
static void appInit(int palette, u32 seed) { A.set.theme = 0; A.palIdx = palette; setPalette(A.set, palette); makeSet(A.set, 0, seed, A.size); markAll(); selectTex(0); A.committed = A.set; A.changed = false; }
