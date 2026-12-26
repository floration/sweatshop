// themes.h - colors for the interface. The code names colors as they are in the first theme; Ui::box, line, icon and text look up here what they are in the others.
// All colors of the themes 1 to 5 come from one palette of 32. The same color can be a surface or a letter, and letters need more contrast, so there are two lists.
#pragma once
struct Theme {
    const char* name; bool dark;
    u32 panel, ring, card, line, empty, good, pick;                             // surfaces: windows, their edge, cells, edge of a cell, empty cell, on display, selected tool
    u32 main, second, quiet, green, gold, red, off, key;                        // buttons
    u32 focus, ink, ink2, tGreen, tGold, tRed, tMain, rim;                      // the frame around what is selected, letters, the rim of the compass
};
static const int THEMES = 6;
static const Theme THEME[THEMES] = {
    { "Classic", false },
    { "Lagoon", false, 0xbae6ff, 0xffffff, 0xffffff, 0x5ec1ff, 0xcecff0, 0xa0fff0, 0xa0fff0, 0x257d9b, 0x5ec1ff, 0x827caf, 0x78d8b7, 0xffd9ae, 0xff5470, 0xaeabd3, 0x2f2556, 0x257d9b, 0x2f2556, 0x584c84, 0x257d9b, 0x985868, 0xff5470, 0x257d9b, 0x34ada1 },
    { "Wisteria", false, 0xe2d3ff, 0xffffff, 0xffffff, 0xbe9bff, 0xcecff0, 0xc9ffbf, 0xffccdc, 0x9968e2, 0x7789ef, 0x827caf, 0x78d8b7, 0xffd9ae, 0xff807e, 0xaeabd3, 0x584c84, 0x9968e2, 0x2f2556, 0x584c84, 0x257d9b, 0x985868, 0xff5470, 0x584c84, 0x9968e2 },
    { "Peach", false, 0xfff2d1, 0xffd9ae, 0xffffff, 0xffd9ae, 0xffd9ae, 0xcfd3af, 0xffd9ae, 0xff807e, 0xdda49f, 0xb78482, 0x78d8b7, 0xffa582, 0x985868, 0xe0bdc1, 0x985868, 0xff807e, 0x2f2556, 0x985868, 0x257d9b, 0x985868, 0xff5470, 0x985868, 0xff807e },
    { "Bubblegum", false, 0xffccdc, 0xffffff, 0xffffff, 0xff9bb6, 0xffeaf6, 0xbae6ff, 0xbae6ff, 0x7789ef, 0xbe9bff, 0x827caf, 0x78d8b7, 0xfff2d1, 0xff5470, 0xe0bdc1, 0x584c84, 0x7789ef, 0x2f2556, 0x584c84, 0x257d9b, 0x985868, 0xff5470, 0x584c84, 0xff9bb6 },
    { "Midnight", true, 0x2f2556, 0x827caf, 0x584c84, 0x827caf, 0x2f2556, 0x257d9b, 0x9968e2, 0xbe9bff, 0xaeabd3, 0x827caf, 0x78d8b7, 0xffd9ae, 0xff807e, 0x827caf, 0xa0fff0, 0xa0fff0, 0xffeaf6, 0xcecff0, 0xa0fff0, 0xffd9ae, 0xff9bb6, 0xa0fff0, 0xbe9bff },
};
static const u32 DARKEST = 0x2f2556;
static inline float lightOf(u32 c) { auto l = [](u32 v) { return powf((v & 255) / 255.0f, 2.2f); }; return 0.2126f * l(c >> 16) + 0.7152f * l(c >> 8) + 0.0722f * l(c); }
static inline float contrast(u32 a, u32 b) { const float x = lightOf(a) + 0.05f, y = lightOf(b) + 0.05f; return x > y ? x / y : y / x; }
static inline u32 onFill(u32 fill) { return contrast(0xffffff, fill) >= 3 ? 0xffffffu : DARKEST; }      // white letters on what is dark enough, dark ones on the rest
// a surface, kind as in ui.frag; big: large enough for a card, not a small white mark
static inline u32 fillIn(const Theme& t, u32 c, int kind, bool big) {
    switch (c) {
    case 0xf7fbfd: return t.panel; case 0xbfe0ee: return t.ring; case 0xffffff: return big ? t.card : c; case 0xdcebf3: case 0xb7dcec: return t.line;
    case 0xe9f1f5: case 0xe4edf2: case 0xe3edf2: case 0xe9f4fa: case 0xe6f1f7: case 0xeaf1f4: case 0xf0f5f8: case 0xe1f3fb: case 0xcfe6f0: return t.empty;
    case 0xe4f3e8: case 0xd8f0de: case 0xe3f2ea: return t.good; case 0xc8ebfb: return t.pick; case 0xe7b1ab: return 0xffccdc; case 0xf3d489: return 0xffd9ae;
    case 0x3fa9dc: return kind == 5 ? t.focus : t.main; case 0x7fb4cc: return t.second; case 0x7f9fae: case 0xa9c0cc: return t.quiet; case 0x4fb06a: case 0x3a9155: return t.green; case 0xe0a42c: return t.gold; case 0xd9564a: return t.red;
    case 0xb4c8d3: return t.quiet; /* the shape of what is not found yet */ case 0xb9c8d0: case 0xc3d3dc: case 0xc6d6de: case 0x9fb6c2: return t.off; case 0x2f4757: return t.key; case 0x6d8796: return t.ink2;
    case 0x12303f: case 0x123246: case 0x0e2430: case 0x173544: return DARKEST;
    // the wings
    case 0x7fae45: return 0x84a594; case 0x2f8fc4: return 0x25bcc6; case 0xb0703c: return 0xb78482; case 0x3f9f62: return 0x34ada1; case 0xcfa766: return 0xcfd3af; case 0x8f74c8: return 0x9968e2; case 0xd8743a: return 0xffa582; case 0xa8344a: return 0xff5470; case 0xe9bb3e: return 0xffd9ae; case 0x38569a: return 0x7789ef; case 0x643f86: return t.dark ? 0xbe9bffu : 0x584c84u;
    } return c;
}
static inline u32 letterIn(const Theme& t, u32 c) {
    switch (c) { case 0x2f4757: return t.ink; case 0x6d8796: return t.ink2; case 0x3fa9dc: return t.tMain; case 0x4fb06a: return t.tGreen; case 0xe0a42c: return t.tGold; case 0xd9564a: return t.tRed; case 0x173544: return DARKEST; case 0xb9c8d0: case 0xc3d3dc: return t.off; } return c;
}
