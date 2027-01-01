#pragma once
// What the ground looks like. Every column of the map is a list of ranges, each from its first pixel to its last, and only inside of them
// is there anything to keep. Air is most of a map and costs nothing. Digging doesn't touch any of this: which pixels are still there is in
// the masks (terrain.h).
template <class T> struct Columns {
    struct Run { short y0, y1; int at; };   // from y0 to y1, both included; at: where its pixels start in p
    struct Column {
        std::vector<Run> runs; std::vector<T> p;
        T* find(int y) { for (auto& r : runs) if (y <= r.y1) return y >= r.y0 ? &p[r.at + y - r.y0] : 0; return 0; }
        // makes one range out of y0..y1 and everything that touches it
        void cover(int y0, int y1) {
            Column n; Run m = { (short)y0, (short)y1, 0 }; for (auto& r : runs) if (r.y1 >= y0 - 1 && r.y0 <= y1 + 1) { m.y0 = tmin(m.y0, r.y0); m.y1 = tmax(m.y1, r.y1); }
            auto add = [&](Run r) { r.at = (int)n.p.size(); n.runs.push_back(r); n.p.resize(n.p.size() + r.y1 - r.y0 + 1); }; bool in = false;
            for (auto& r : runs) { if (!in && r.y0 > m.y1) { add(m); in = true; } if (r.y1 < m.y0 || r.y0 > m.y1) add(r); } if (!in) add(m);
            for (auto& r : runs) memcpy(n.find(r.y0), &p[r.at], (r.y1 - r.y0 + 1) * sizeof(T)); runs.swap(n.runs); p.swap(n.p);
        }
    };
    std::vector<Column> c;
    void reset(int w) { c.clear(); c.shrink_to_fit(); c.resize(w); }
    T* at(int x, int y) { x = wrapX(x); return (size_t)x < c.size() ? c[x].find(y) : 0; }
    size_t bytes() const { size_t n = c.capacity() * sizeof(Column); for (auto& k : c) n += k.runs.capacity() * sizeof(Run) + k.p.capacity() * sizeof(T); return n; }
};
// The ranges of up to 64 columns next to each other, which are the bits of cols. p: their word in the first of h rows, each row is
// stride words further. f(bit, y0, y1), for each column from top to bottom
template <class F> static void columnRuns(const u64* p, int stride, int h, u64 cols, F f) {
    int from[64]; u64 was = 0; for (int y = 0; y <= h; y++) { u64 v = y < h ? p[(size_t)y * stride] & cols : 0; for (u64 t = v ^ was; t; t &= t - 1) { int b = ctz(t); if (v >> b & 1) from[b] = y; else f(b, from[b], y - 1); } was = v; }
}

// The soil: a byte for every pixel the islands had when they were made. Things: whatever stands on the ground or lies in it, with its
// shade in the top byte and the way it faces in the other three (canvas.h). Where there is a thing it hides the soil
enum { G_SHADE = 7, G_WALL = 8, G_GRASS = 16, G_ART = 32, G_THING = 128 };   // wall: the shade, 0 or 1, of the wall behind it; art: drawn into the soil, so it stays when the soil is exchanged for another
static Columns<u8> g_soil; static Columns<u32> g_things;
static int groundShade(int x, int y) { if (const u32* t = g_things.at(x, y)) return *t >> 24; const u8* s = g_soil.at(x, y); return s ? *s & G_SHADE : 0; }

// The part of it that is on the screen, unrolled once a frame: a byte per pixel, as in g_soil, or G_THING and the shade of the thing. A few
// rows above the picture and columns to its right are in it as well, for the sides of the islands
static const int THICK = 7;   // how thick they look
static u8 g_look[H + THICK][W + 4];
static void lookAt(int camx, int camy) {
    const int top = camy - THICK, low = camy + H - 1; memset(g_look, 0, sizeof g_look); if (g_soil.c.empty()) return;
    par((W + 4 + 127) / 128, [&](int part) { for (int i = part * 128; i < tmin(W + 4, part * 128 + 128); i++) {
        int x = wrapX(camx + i); const auto& s = g_soil.c[x]; for (auto& r : s.runs) { if (r.y0 > low) break; for (int y = tmax((int)r.y0, top); y <= tmin((int)r.y1, low); y++) g_look[y - top][i] = s.p[r.at + y - r.y0]; }
        const auto& t = g_things.c[x]; for (auto& r : t.runs) { if (r.y0 > low) break; for (int y = tmax((int)r.y0, top); y <= tmin((int)r.y1, low); y++) { u8& o = g_look[y - top][i]; o = (u8)((o & G_WALL) | G_THING | t.p[r.at + y - r.y0] >> 24); } }
    } });
}
