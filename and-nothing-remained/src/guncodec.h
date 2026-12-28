// guncodec.h - the gun pictures, packed with the same guessing as the soldier's (sprcodec.h): one stream per gun, a frame is guessed from the one before it
#pragma once
#include "sprcodec.h"
struct GunSpot { const uint8_t* c; const uint8_t* o; int W, H, X, Y; int at(int dx, int dy) const { int a = X + dx, b = Y + dy; return a < 0 || b < 0 || a >= W ? 0 : c[b * W + a]; } int was(int dx, int dy) const { int a = X + dx, b = Y + dy; return !o || a >= W || b >= H ? 0 : o[b * W + a]; }
    int outline() const { return !!at(-1, 0) | !!at(-2, 0) << 1 | !!at(0, -1) << 2 | !!at(0, -2) << 3 | !!at(-1, -1) << 4 | !!at(1, -1) << 5 | !!at(2, -1) << 6 | !!was(0, 0) << 7 | !!was(1, 0) << 8 | !!was(0, 1) << 9 | !!was(1, 1) << 10 | (o ? 1 : 0) << 11; } };
struct GunClip { int frames, w, h; };
// B is what reads or writes a bit: B(likelihood of a one, the bit when writing) gives the bit
template <class B> static void gunCode(uint8_t* px, const GunClip* clips, int nc, const unsigned char (*pal)[3], B&& bit) {
    SprModel* m = new SprModel(pal);
    for (int k = 0; k < nc; k++) for (int f = 0; f < clips[k].frames; f++) { const int n = clips[k].w * clips[k].h; GunSpot s = { px, f ? px - n : 0, clips[k].w, clips[k].h, 0, 0 };
        for (s.Y = 0; s.Y < s.H; s.Y++) for (s.X = 0; s.X < s.W; s.X++) { uint8_t& d = px[s.Y * s.W + s.X]; int o = s.outline(), b = bit(m->maskGuess(o), d != 0); m->maskLearn(o, b); if (!b) { d = 0; continue; }
            m->around(s.at(-1, 0), s.at(0, -1), s.at(-1, -1), s.at(1, -1), s.at(-2, 0), s.at(0, -2), s.was(0, 0), s.was(1, 0)); int node = 1; for (int j = 7; j >= 0; j--) { int q = bit(m->guess(node), d >> j & 1); m->learn(node, q); node = node * 2 + q; } d = (uint8_t)node; }
        px += n; }
    delete m;
}
