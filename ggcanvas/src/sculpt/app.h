// app.h - one session: the piece, the hand, the camera, and how a frame is put together.
#pragma once
#include "tools.h"
#include "studio.h"
#include "../font.h"

enum Page { P_WORK, P_KILN, P_STUDIO, P_SHOW, P_NEW };
struct Fresh { int mat = M_TERRA, shape = 1; v3 size = { 110, 150, 110 }; int detail = 3; }; // the New page: shape 0 block, 1 cylinder, 2 ball, 3 slab, 4 boulder, 5 empty table
static const char* SHAPEN[6] = { "Block", "Cylinder", "Ball", "Slab", "Boulder", "Empty table" };
static const float CELL[9] = { .5f, .35f, .25f, .18f, .125f, .09f, .0625f, .045f, .03f };

struct App {
    Gpu g; Piece p; Hand hand; View view; Studio bench = workshop(), studio; Page page = P_WORK; Fresh fresh; Font font; int W = 1600, H = 900; Cam cam = {}; float scale = 1; int N = 0, lastEdits = -1, most = 1200; u32 frameNo = 0; double moved = -1; std::vector<u8> lastLook; int pw = 0, ph = 0; bool pickPending = false, quiet = false, showTool = true, benchLight = true; float pieceH = 150; std::string title = "Untitled"; double traceMs = 0;
    App() : p(g), hand(p) { studio = threeLamps(); }
    static Studio threeLamps() { Studio s; s.nlamp = 3; s.lamp[0].az = -50; s.lamp[0].el = 38; s.lamp[0].watts = 70; s.lamp[0].w = 420; s.lamp[0].h = 560; s.lamp[1].az = 55; s.lamp[1].el = 15; s.lamp[1].dist = 900; s.lamp[1].watts = 18; s.lamp[1].w = s.lamp[1].h = 700; s.lamp[2].az = 160; s.lamp[2].el = 42; s.lamp[2].watts = 50; s.lamp[2].w = 160; s.lamp[2].h = 420; s.lamp[2].dist = 600; return s; }
    bool inStudio() const { return page == P_STUDIO; }

    // ---- a new piece --------------------------------------------------------------------------------------------------
    static v3 roomFor(v3 s) { return { s.x * 1.25f + 36, s.y * 1.22f + 34, s.z * 1.25f + 36 }; }
    static double bricksFor(v3 s, float cell) { const double a = 2.0 * (s.x * s.y + s.y * s.z + s.x * s.z), b = 8 * cell; return a / (b * b) * 1.9; }
    bool fits(v3 s, float cell) const { const v3 r = roomFor(s); const double n = (double)Piece::bricks(r.x, cell) * Piece::bricks(r.y, cell) * Piece::bricks(r.z, cell); return n < 4.2e7 && bricksFor(s, cell) < g.slots * .55 && Piece::bricks(r.x, cell) <= 512 && Piece::bricks(r.y, cell) <= 512 && Piece::bricks(r.z, cell) <= 512; }
    void newPiece(const Fresh& f) {
        float cell = CELL[clampv(f.detail, 0, 8)]; while (!fits(f.size, cell)) cell *= 1.2f; hand.on = false; p.clear(roomFor(f.size), cell); p.mainMat = f.mat; const v3 s = f.size; if (f.shape < 5) {
            static const int SH[5] = { S_BOX, S_CYL, S_BALL, S_BOX, S_BOULDER }; Op o = p.make(K_ADD, f.mat == M_MASON && (f.shape == 0 || f.shape == 3) ? S_WALL : SH[f.shape], { 0, -6, 0 }); Piece::put(o.dim, { s.x / 2, s.z / 2, s.y / 2 + 3 }, 0); if (f.shape == 1) o.dim[1] = o.dim[0]; if (f.shape == 2 || f.shape == 4) o.pos[1] = -s.y * .06f; o.side[3] = f.shape == 1 ? 2.0f : f.mat == M_MASON ? .8f : isClay(f.mat) ? 3.0f : 1.2f; o.id[2] = f.mat; o.col[3] = MAT[f.mat].wet; o.p1[2] = isClay(f.mat) ? .3f : f.mat == M_ICE ? .8f : .2f; if (!isClay(f.mat) && f.mat != M_ICE && f.mat != M_MASON && f.mat != M_PLASTER) o.p0[3] = .35f; if (f.mat == M_ICE) o.p0[3] = .1f; o.axis[3] = Hand::reachOf(o) + 4; p.apply(o); }
        p.weigh(true); p.modified = false; pieceH = s.y; view.at = { 0, s.y * .48f, 0 }; view.dist = tmax(s.y, tmax(s.x, s.z)) * 3.6f + 90; view.az = 28; view.el = 16; title = "Untitled"; touchAll(); }
    void touchAll() { N = 0; lastLook.clear(); p.pickOld = true; }

    // ---- frames --------------------------------------------------------------------------------------------------------
    const Studio& look() const { return inStudio() || !benchLight ? studio : bench; }
    void setup(int w, int h, bool photo) { const Studio& s = look(); cam = camOf(view, s, (float)w / h); setLook(p.G, s, view, cam, w, h, inStudio() || photo ? 0 : 0, pieceH, !inStudio() && benchLight && !photo); p.G.nl[1] = p.mainMat == M_ICE ? 9 : 6; p.G.nl[2] = 1; }
    void traceInto(int w, int h, int strip) { Push c = {}; for (int y = 0; y < h; y += strip) { c.y0 = y; g.run(g.pTrace, c, (w + 7) / 8, (tmin(strip, h - y) + 7) / 8); if (strip < h) { g.submit(); g.begin(); } } }
    void develop(int w, int h, int ow, int oh, int smooth) {
        Push c = {}; const int X = (w + 7) / 8, Y = (h + 7) / 8; c.mode = -1; g.run(g.pDen, c, X, Y); for (int i = 0; i < smooth; i++) { c.mode = i; g.run(g.pDen, c, X, Y); } c.mode = 100; c.op = smooth; g.run(g.pDen, c, X, Y); const int qx = ((w + 3) / 4 + 7) / 8, qy = ((h + 3) / 4 + 7) / 8; c = {}; g.run(g.pPost, c, qx, qy); if (p.G.post[2][3] > 0) { c.mode = 3; g.run(g.pPost, c, qx, qy); } for (int i = 0; i < 6; i++) { c.mode = 1; c.op = i; g.run(g.pPost, c, qx, qy); } c.mode = 2; c.op = 0; g.run(g.pPost, c, (ow + 7) / 8, (oh + 7) / 8); }
    int smoothFor(int n) const { return n < 12 ? 5 : n < 120 ? 4 : n < 500 ? 3 : 0; }
    // One frame. Work done by the hand since the last one is already in the list of commands.
    void frame(const std::vector<UiV>& ui, bool show) {
        const double t0 = nowSec(); if (!g.open) g.wait(); if (!g.open) p.weighed(); if (!g.setView(W, H)) fatal("Not enough graphics memory for a picture of that size");
        if (pickPending) { pickPending = false; havePick = true; } setup(W, H, false); std::vector<u8> now((u8*)&p.G.camP, (u8*)&p.G + sizeof(Glob)); memset(now.data() + offsetof(Glob, img) - offsetof(Glob, camP), 0, 16); const bool edited = lastEdits != p.edits; if (now != lastLook) { N = 0; moved = t0; lastLook = now; p.pickOld = true; } else if (edited) N = tmin(N, 5); lastEdits = p.edits;
        // while the camera moves, or when the card is slow, fewer pixels are traced
        float want = t0 - moved < .12 ? (traceMs > 60 ? .33f : .5f) : 1; if (want != scale) { scale = want; N = 0; } const int w = (int)(W * scale), h = (int)(H * scale); p.G.img[0] = (float)w; p.G.img[1] = (float)h; p.G.img[2] = (float)(++frameNo & 0xfffff); p.G.img[3] = (float)N; p.G.post[7][0] = (float)W; p.G.post[7][1] = (float)H; p.G.post[7][3] = 1;
        g.begin(); memcpy(g.ubo.p, &p.G, sizeof(Glob)); const bool drew = N < most; if (drew) { traceInto(w, h, h); } develop(w, h, W, H, smoothFor(N)); if (drew) N++;
        if (p.pickOld && (!hand.on || (hand.def().flags & HOLD && frameNo % 5 == 0))) { pw = W / 2; ph = H / 2; while ((double)pw * ph > Gpu::PICKMAX) { pw = pw * 3 / 4; ph = ph * 3 / 4; } Push c = {}; c.x0 = pw; c.y0 = ph; g.run(g.pPick, c, (pw + 7) / 8, (ph + 7) / 8); p.pickOld = false; pickPending = true; }
        g.drawUi(ui); if (show) g.present(); else g.submit(); if (show && drew) { g.wait(); traceMs = traceMs * .8 + (nowSec() - t0) * 200; } }
    bool havePick = false;
    // What is under a place on the screen, with its direction evened out over the width of the tool
    Hit under(v2 m, float mm) {
        Hit h = {}; if (!havePick || !pw) return h; if (!g.open) g.wait(); const Hit* s = (const Hit*)g.spot.p; auto at = [&](float x, float y) -> const Hit& { return s[clampv((int)(y / H * ph), 0, ph - 1) * pw + clampv((int)(x / W * pw), 0, pw - 1)]; }; h = at(m.x, m.y); if (h.t <= 0) return h; const float px = mm * .35f / h.t / cam.tx * W * .5f; v3 n = h.n; for (int i = 0; i < 12 && px > 1; i++) { const float a = i * .5236f, r = px * (i & 1 ? 1 : .55f); const Hit& q = at(m.x + cosf(a) * r, m.y + sinf(a) * r); if (q.t > 0 && len(q.p - h.p) < mm) n = n + q.n; } h.n = norm(n, h.n); return h; }
    v3 rayAt(v2 m) const { const float x = m.x / W * 2 - 1, y = m.y / H * 2 - 1; return norm(cam.r * (x * cam.tx) + cam.u * (-y * cam.ty) + cam.f); }
    bool project(v3 q, v2& o) const { const v3 d = q - cam.p; const float z = dot(d, cam.f); if (z < 1) return false; o = { (dot(d, cam.r) / z / cam.tx * .5f + .5f) * W, (-dot(d, cam.u) / z / cam.ty * .5f + .5f) * H }; return true; }

    // The photograph, at any size, with n rays for every pixel. told: how far it is; false stops it
    std::vector<u8> photo(int w, int h, int n, const std::function<bool(float)>& told) {
        const Page was = page; page = P_STUDIO; std::vector<u8> o; if (!g.setView(w, h)) { page = was; g.setView(W, H); return o; } setup(w, h, true); if (look().aspect) p.G.post[7][2] = 0; const int strip = clampv(1500000 / tmax(w, 1), 8, h) / 8 * 8; bool ok = true;
        for (int i = 0; ok && i < n; i++) { g.wait(); p.G.img[2] = (float)(i + 1); p.G.img[3] = (float)i; p.G.post[7][0] = (float)w; p.G.post[7][1] = (float)h; p.G.post[7][3] = 1; memcpy(g.ubo.p, &p.G, sizeof(Glob)); g.begin(); traceInto(w, h, tmax(8, strip)); if (i == n - 1) develop(w, h, w, h, n < 300 ? 3 : n < 700 ? 2 : 0); g.wait(); if (told && (i & 3) == 3) ok = told((float)i / n); } if (ok) o = g.grab(); page = was; g.setView(W, H); touchAll(); return o; }

    // ---- files ---------------------------------------------------------------------------------------------------------
    struct Extra { Studio s; View v; float h; char title[64]; };
    bool save(const char* path) { Extra e = {}; e.s = studio; e.v = view; e.h = pieceH; snprintf(e.title, 64, "%s", title.c_str()); return p.save(path, std::vector<u8>((u8*)&e, (u8*)&e + sizeof e)); }
    bool openFile(const char* path) { std::vector<u8> x; hand.on = false; if (!p.load(path, x)) return false; if (x.size() == sizeof(Extra)) { Extra e; memcpy(&e, x.data(), sizeof e); e.title[63] = 0; Studio& s = e.s; s.nlamp = clampv(s.nlamp, 0, 8); for (Lamp& l : s.lamp) { l.type = clampv(l.type, 0, 3); l.gobo = clampv(l.gobo, 0, 5); } s.back = clampv(s.back, 0, 5); s.sensor = clampv(s.sensor, 0, 3); s.aspect = clampv(s.aspect, 0, 6); s.film = clampv(s.film, 0, 7); s.glass = clampv(s.glass, 0, 8); s.stop = clampv(s.stop, 0, 13); studio = s; view = e.v; pieceH = e.h; title = e.title; } touchAll(); return true; }
};
