#pragma once
// The beauty pass: rooms of the world map painted over as one picture by tools\beauty.h. Only what you see changes. Every
// cell shows its part of the picture as long as its tiles are the ones that were painted over; a cell somebody edited, or
// anything else that changes in play, shows its tiles again, so walls, saves and the editor know nothing of this.
static const unsigned char BEAUTY[] = {
#include "beauty.inc"
};
struct Paint { std::string name; int w = 0, h = 0; std::vector<u16> id; std::vector<Cell> was[2]; };   // id: by whole or cut, frame, cell; was: the tiles painted over
struct Piece { Pal pal; u8 px[64]; };
static std::vector<Paint> g_paints; static std::vector<Piece> g_pieces; static int g_paintFrames = 1; static bool g_beauty = true;   // O in the game: off shows the plain tiles

// rooms: the world map's as they were built, which is what the picture was painted from
static void loadBeauty(const std::vector<Room>& rooms) {
    if (!g_paints.empty()) return; const u8* p = BEAUTY; const u8* e = p + sizeof BEAUTY; auto u = [&] { int v = e - p >= 2 ? p[0] | p[1] << 8 : 0; p = e - p >= 2 ? p + 2 : e; return v; };
    int nc = u(); if (e - p < nc * 3) return; std::vector<u32> col; for (int i = 0; i < nc; i++, p += 3) col.push_back((u32)p[0] << 16 | p[1] << 8 | p[2]);
    int np = u(); if (e - p < np * 20) return; g_pieces.resize(np); for (auto& q : g_pieces) { for (int i = 0; i < 4; i++) q.pal.c[i] = p[i] < nc ? col[p[i]] : 0; for (int i = 0; i < 64; i++) q.px[i] = (u8)(1 + (p[4 + i / 4] >> (i % 4 * 2) & 3)); p += 20; }
    int nr = u(); g_paintFrames = tmax(1, u());
    for (int r = 0; r < nr && p < e; r++) {
        Paint a; int l = *p++; if (e - p < l) break; a.name.assign((const char*)p, l); p += l; a.w = u(); a.h = u(); a.id.resize((size_t)a.w * a.h * g_paintFrames * 2); for (auto& i : a.id) { i = (u16)u(); if (i >= np) i = 0; }
        for (auto& q : rooms) if (q.name == a.name && q.w == a.w && q.h == a.h) { a.was[0] = q.L[0]; a.was[1] = q.L[1]; g_paints.push_back(a); break; }
    }
}
static const Paint* paintOf(const Room& r) { if (g_beauty) for (auto& p : g_paints) if (p.name == r.name && p.w == r.w && p.h == r.h) return &p; return 0; }
// what of the picture belongs on cell k: the piece, or -1 where the tiles are not the ones it was painted over
static int pieceAt(const Paint& p, const Room& r, size_t k, int frame) {
    if (r.L[0][k] != p.was[0][k]) return -1; const Cell &a = r.L[1][k], &b = p.was[1][k]; int cut = 0;
    if (a != b) { if (b.t && P.tiles[b.t].col == C_BUSH && a.t == b.t + 2 && a.pal == b.pal && a.fl == b.fl) cut = 1; else return -1; }
    return p.id[((size_t)(cut * g_paintFrames + frame) * p.h * p.w) + k];
}
// the ground and what stands on it
static void drawGround(const Room& r, int ox, int oy) {
    const Paint* p = paintOf(r); if (!p) { drawLayer(r, 0, ox, oy); drawLayer(r, 1, ox, oy); return; }
    int f = (int)(g_tick / 11 % g_paintFrames), x0 = tmax(0, (CX0 - ox) / 8), y0 = tmax(0, (CY0 - oy) / 8), x1 = tmin(r.w, (CX1 - ox + 7) / 8), y1 = tmin(r.h, (CY1 - oy + 7) / 8);
    for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) { size_t k = (size_t)y * r.w + x; int i = pieceAt(*p, r, k, f); if (i >= 0) drawPx(g_pieces[i].px, g_pieces[i].pal, ox + x * 8, oy + y * 8, 0); else for (int l = 0; l < 2; l++) drawCell(r.L[l][k], ox + x * 8, oy + y * 8); }
}
