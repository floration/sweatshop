// theme.h - the colors of the interface, shared by painting (ui.h) and sculpting (sculpt/ui.h).
#pragma once
#include "base.h"

struct Rect { float x, y, w, h; bool has(v2 p) const { return p.x >= x && p.y >= y && p.x < x + w && p.y < y + h; } };
static u32 rgba(int r, int g, int b, int a = 255) { return (u32)r | (u32)g << 8 | (u32)b << 16 | (u32)a << 24; }
static u32 fade(u32 c, float k) { return (c & 0xffffff) | (u32)((c >> 24) * k) << 24; }
// Pastel stone. Coral marks what is chosen, and C_NOTE is the same for writing, dark enough to read on marble.
static const u32 C_PANEL = rgba(246, 235, 229), C_BASE = rgba(238, 226, 228), C_WELL = rgba(219, 207, 217), C_BTN = rgba(250, 242, 234), C_HOT = rgba(255, 226, 209), C_TEXT = rgba(52, 37, 62), C_DIM = rgba(84, 66, 94), C_PICK = rgba(242, 163, 142), C_INK = rgba(66, 40, 58), C_LINE = rgba(204, 188, 204), C_NOTE = rgba(158, 50, 44), C_FILL = rgba(143, 186, 188), C_VEIL = rgba(214, 200, 216, 176);
