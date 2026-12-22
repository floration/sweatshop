// icons.h - 16x16 toolbox icons, written in ggpaint's little icon language (see ggpaint/src/iconkit.h; several of the
// drawings come straight from that set). Commands: f fill rect, r rect outline, l line, p pixel, o/O circle / filled,
// e/E ellipse / filled, t triangle, P/Q closed / open polyline, F flood fill, D dotted rect. Colour letter last.
#pragma once
#include "base.h"

enum { IC_SELECT, IC_PICK, IC_ERASER, IC_FILL, IC_HAND, IC_PENCIL, IC_BRUSH, IC_SPRAY, IC_LINE, IC_STAMP, IC_SPOOK, IC_TREE, IC_BALL, IC_BOMB, IC_DRAIN,
       IC_BEAT, IC_BASSLINE, IC_CHORDS, IC_ARP, IC_TUNE, IC_HEART, IC_SMILEY, IC_STAR, IC_PLAY, IC_STOP, IC_REC, IC_EYE, IC_SHUT, IC_DREAM, IC_SHOW, IC_SAVE, IC_COUNT };
#define ICON_HEART "O5,5,4,R O10,5,4,R t1,6,14,6,8,14,R O5,5,3,r O10,5,3,r t2,6,13,6,8,13,r p4,4,w "
static const char* ICONSRC[IC_COUNT] = {
    "D1,3,14,10",
    "f10,1,4,4,k l9,3,12,6,k l8,4,11,7,k P8,5,10,7,4,13,2,13,2,11,k F6,9,c",
    "P9,2,14,6,7,13,1,9,k F9,7,r l4,6,10,10,k F5,9,w",
    "P2,4,14,4,12,14,4,14,k F8,9,G Q2,4,4,0,12,0,14,4,k f3,5,10,2,b l14,5,14,10,b",
    "f4,6,8,7,s r4,6,8,7,k f4,2,2,5,s r4,2,2,5,k f6,1,2,6,s r6,1,2,6,k f8,2,2,5,s r8,2,2,5,k f10,4,2,4,s r10,4,2,4,k",
    "P11,1,14,4,5,13,2,14,3,10,k F9,6,y f2,13,2,2,k l9,3,12,6,k p12,3,r p11,3,r p12,2,r",
    "f10,1,4,5,B l9,6,13,6,k f7,6,5,3,g Q7,9,6,13,8,14,11,12,11,9,k F9,11,b",
    "f5,6,6,9,r r5,6,6,9,k f6,3,4,3,G r6,3,4,3,k p2,2,g p1,4,g p3,4,g p2,6,g",
    "l2,13,13,2,k l2,14,14,2,k",
    "O8,4,3,r o8,4,3,k f7,7,3,3,B f3,10,11,3,r r3,10,11,3,k f3,14,11,1,k",
    "P4,1,11,1,11,8,8,13,7,13,4,8,k F8,6,v f5,3,2,3,r f9,3,2,3,r Q8,14,11,15,13,13,15,15,m",
    "O8,6,5,e o8,6,5,E f7,10,2,5,B",
    "O8,6,4,r o8,6,4,k p6,4,w p7,4,w p6,5,w Q0,14,3,11,8,14,12,11,15,14,g",
    "O7,10,5,k p5,8,w p5,9,w l10,5,12,3,B p13,2,y p14,1,y p12,1,o p14,3,o p15,2,y",
    "f2,2,12,3,m f2,5,2,8,m f5,5,1,4,m f7,5,2,10,m f10,5,1,5,m f12,5,2,7,m",
    "E2,8,13,14,r f2,5,12,7,r e2,8,13,14,k f3,8,10,3,r E2,2,13,8,w e2,2,13,8,k l2,5,2,11,k l13,5,13,11,k",
    "f1,12,4,3,n f6,12,2,3,n f9,8,3,3,n f13,10,2,3,n",
    "f1,3,14,2,E f1,7,14,2,E f1,11,14,2,E",
    "f1,12,2,2,o f4,9,2,2,o f7,6,2,2,o f10,3,2,2,o f13,6,2,2,o",
    "E1,10,6,14,k f5,2,2,11,k l7,2,11,6,k l7,3,11,7,k",
    ICON_HEART,
    "O8,8,6,y o8,8,6,k f6,5,1,2,k f10,5,1,2,k Q5,10,6,11,10,11,11,10,k",
    "P8,1,10,6,15,6,11,9,13,14,8,11,3,14,5,9,1,6,6,6,k F8,8,y",
    "t4,2,4,13,13,8,e P4,2,4,13,13,8,k",
    "f3,3,10,10,r r3,3,10,10,k",
    "O8,8,5,r o8,8,5,R p6,6,w",
    "e1,4,14,11,k F8,7,w O8,7,2,k p7,6,w",
    "l2,7,5,9,k l5,9,10,9,k l10,9,13,7,k l4,10,3,12,k l8,10,8,12,k l11,10,12,12,k",
    "l2,14,9,7,k l3,14,10,7,k l1,13,8,6,k l9,7,11,5,w l10,7,12,5,w l13,0,13,4,y l11,2,15,2,y p8,1,y p14,7,y",
    "f0,1,16,14,R f3,3,10,9,z O8,8,3,o o8,8,3,k p7,7,k p9,7,k f3,12,10,3,B l2,1,2,14,r l13,1,13,14,r",
    "f1,1,14,14,n r1,1,14,14,k f4,1,7,5,G r4,1,7,5,k f8,2,2,3,n f3,9,10,6,w r3,9,10,6,k l5,11,10,11,g l5,13,10,13,g",
};

// packed 0xAABBGGRR style isn't needed: icons hold 0xRRGGBB with bit 24 set for a drawn pixel
static u32 iconColor(char ch) {
    switch (ch) {
    case 'k': return 0x1000000; case 'w': return 0x1FFFFFF; case 'r': return 0x1FF0000; case 'R': return 0x1800000; case 'g': return 0x1808080; case 'G': return 0x1C0C0C0;
    case 'y': return 0x1FFFF00; case 'Y': return 0x1808000; case 'e': return 0x100C000; case 'E': return 0x1008000; case 'b': return 0x10000FF; case 'n': return 0x1000080;
    case 'c': return 0x100FFFF; case 'm': return 0x1C000C0; case 'o': return 0x1FF8000; case 'B': return 0x1804000; case 's': return 0x1FFC080; case 'z': return 0x1FFFF80;
    case 'v': return 0x18000FF; case 'p': return 0x1FF80C0;
    }
    return 0x1000000;
}

static const u32* iconPixels(int id) {
    static u32 all[IC_COUNT][256]; static bool ready[IC_COUNT]; u32* px = all[id]; if (ready[id]) return px; ready[id] = true;
    auto put = [&](int x, int y, u32 c) { if (x >= 0 && y >= 0 && x < 16 && y < 16) px[y * 16 + x] = c; };
    auto line = [&](int x0, int y0, int x1, int y1, u32 c, bool dots) {
        int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1, dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1, err = dx + dy;
        for (;;) { if (!dots || !((x0 + y0) & 1)) put(x0, y0, c); if (x0 == x1 && y0 == y1) break; int e2 = 2 * err; if (e2 >= dy) { err += dy; x0 += sx; } if (e2 <= dx) { err += dx; y0 += sy; } }
    };
    auto box = [&](int x, int y, int w, int h, u32 c, bool dots) { line(x, y, x + w - 1, y, c, dots); line(x, y + h - 1, x + w - 1, y + h - 1, c, dots); line(x, y, x, y + h - 1, c, dots); line(x + w - 1, y, x + w - 1, y + h - 1, c, dots); };
    const char* s = ICONSRC[id];
    while (*s) {
        while (*s == ' ') s++; if (!*s) break;
        char cmd = *s++; int a[32], n = 0; u32 col = 0x1000000;
        while (*s && *s != ' ') {
            if (*s == ',') { s++; continue; }
            if (*s >= '0' && *s <= '9') { int v = 0; while (*s >= '0' && *s <= '9') v = v * 10 + *s++ - '0'; if (n < 32) a[n++] = v; } else col = iconColor(*s++);
        }
        while (n < 6) a[n++] = 0;
        auto circ = [&](int x, int y) { int dx = x - a[0], dy = y - a[1]; return dx * dx + dy * dy <= a[2] * a[2] + a[2] * 4 / 5; };
        auto elli = [&](int x, int y) { float rx = (a[2] - a[0]) / 2.f + .5f, ry = (a[3] - a[1]) / 2.f + .5f, dx = (x - (a[0] + a[2]) / 2.f) / rx, dy = (y - (a[1] + a[3]) / 2.f) / ry; return dx * dx + dy * dy <= 1.f; };
        switch (cmd) {
        case 'f': for (int y = 0; y < a[3]; y++) for (int x = 0; x < a[2]; x++) put(a[0] + x, a[1] + y, col); break;
        case 'r': box(a[0], a[1], a[2], a[3], col, false); break;
        case 'D': box(a[0], a[1], a[2], a[3], col, true); break;
        case 'l': line(a[0], a[1], a[2], a[3], col, false); break;
        case 'p': put(a[0], a[1], col); break;
        case 'O': case 'o': for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) if (circ(x, y) && (cmd == 'O' || !circ(x - 1, y) || !circ(x + 1, y) || !circ(x, y - 1) || !circ(x, y + 1))) put(x, y, col); break;
        case 'E': case 'e': for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) if (elli(x, y) && (cmd == 'E' || !elli(x - 1, y) || !elli(x + 1, y) || !elli(x, y - 1) || !elli(x, y + 1))) put(x, y, col); break;
        case 't': {
            float ar = (float)((a[2] - a[0]) * (a[5] - a[1]) - (a[3] - a[1]) * (a[4] - a[0])); if (ar == 0) break;
            for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) {
                float w0 = ((a[2] - x) * (a[5] - y) - (a[3] - y) * (a[4] - x)) / ar, w1 = ((a[4] - x) * (a[1] - y) - (a[5] - y) * (a[0] - x)) / ar;
                if (w0 >= -0.02f && w1 >= -0.02f && 1 - w0 - w1 >= -0.02f) put(x, y, col);
            } } break;
        case 'P': case 'Q': { int m = n / 2; for (int j = 1; j < m; j++) line(a[j * 2 - 2], a[j * 2 - 1], a[j * 2], a[j * 2 + 1], col, false); if (cmd == 'P') line(a[m * 2 - 2], a[m * 2 - 1], a[0], a[1], col, false); } break;
        case 'F': {
            u32 from = px[a[1] * 16 + a[0]], keep[256]; if (from == col) break; memcpy(keep, px, sizeof keep); std::vector<int> st(1, a[1] * 16 + a[0]); bool leak = false;
            while (!st.empty()) {
                int q = st.back(); st.pop_back(); if (px[q] != from) continue; int x = q & 15, y = q >> 4; if (x == 0 || y == 0 || x == 15 || y == 15) { leak = true; break; }
                px[q] = col; st.push_back(q + 1); st.push_back(q - 1); st.push_back(q + 16); st.push_back(q - 16);
            }
            if (leak) memcpy(px, keep, sizeof keep); } break;
        }
    }
    return px;
}
