// cursor.h - the mouse pointers, drawn dot by dot. They are handed to Windows as real cursors, so they never lag behind the hand.
#pragma once

enum { CU_ARROW, CU_HAND, CU_TEXT, CU_WAIT, CU_SIZE, CU_BUSY, CU_BITTEN, CU_AIM, CU_CONE, CU_NONE };   // NONE: while the computer starts, and while a screen saver runs
static const char* const MOUSE_NAMES[] = { "White", "Black", "Steel", "Rainbow" }; static const int NMOUSE = 4, CUS = 32, GLASS = 11;
struct CurImg { u32 p[CUS * CUS]; int hx, hy; };   // 0 is see-through, everything else has 0xFF on top
static u32 hueOf(float h) { auto f = [&](float o) { float k = h + o; k -= floorf(k); return (int)(255 * sat(fabsf(k * 6 - 3) - 1)); }; return (u32)(f(0) << 16 | f(2 / 3.f) << 8 | f(1 / 3.f)); }
// a purple cone that points with its tip, lit from the top right. The Music Player has it
static void coneCursor(CurImg& o) {
    const float ax = .64f, ay = .77f, LEN = 23, R = 7.6f;     // along the axis, and how wide it ends
    for (int j = 0; j < CUS; j++) for (int i = 0; i < CUS; i++) {
        const float u = i * ax + j * ay, v = i * ay - j * ax, half = std::max(.7f, R * u / LEN), e = v / R, end = LEN + 2.6f * sqrtf(std::max(0.f, 1 - e * e));   // v: to the upper right
        if (u < -.4f || u > end || fabsf(v) > half) continue;
        const float t = sat((v / half + 1) / 2), k = floorf((t < .72f ? t / .72f : 1 - (t - .72f) * 1.6f) * 6 + .5f) / 6;
        o.p[j * CUS + i] = 0xFF000000 | mixu(0x2C1078, k > .82f ? 0xE4D4FF : 0x9A6CF4, k);
    }
}
// frame: 0..10 for the hourglass, any number for the rainbow
static CurImg curImg(int kind, int look, int frame, bool turned) {
    static const char* const ARROW[] = { "X", "XX", "X.X", "X..X", "X...X", "X....X", "X.....X", "X......X", "X.......X", "X........X", "X.....XXXXX", "X..X..X", "X.X X..X", "XX  X..X", "X    X..X", "     X..X", "      X..X", "      X..X", "       XX", nullptr };
    static const char* const HAND[] = { "     XX", "    X..X", "    X..X", "    X..X", "    X..X", "    X..XXX", "    X..X..XXX", "    X..X..X..XX", "    X..X..X..X.X", "XXX X..X..X..X..X", "X..XX..X..X..X..X", "X...X...........X", " X..X...........X", "  X.X...........X", "  X.............X", "   X............X", "   X...........X", "    X..........X", "    X..........X", "     X........X", "     X........X", "     XXXXXXXXXX", nullptr };
    static const char* const TEXT[] = { "XXX XXX", "   X", "   X", "   X", "   X", "   X", "   X", "   X", "   X", "   X", "   X", "   X", "   X", "   X", "   X", "XXX XXX", nullptr };
    static const char* const WAIT[] = { "XXXXXXXXXXXXX", "X...........X", "XXXXXXXXXXXXX", " X         X", " X         X", " X         X", " X         X", "  X       X", "   X     X", "    X   X", "     X X", "     X X", "    X   X", "   X     X", "  X       X", " X         X", " X         X", " X         X", " X         X", "XXXXXXXXXXXXX", "X...........X", "XXXXXXXXXXXXX", nullptr };
    static const char* const MINI[] = { "XXXXXXXXX", " X     X", " X     X", " X     X", "  X   X", "   X X", "   X X", "  X   X", " X     X", " X     X", " X     X", "XXXXXXXXX", nullptr };
    char g[CUS][CUS] = {}; auto put = [&](const char* const* a, int x, int y) { for (int j = 0; a[j]; j++) for (int i = 0; a[j][i]; i++) if (a[j][i] != ' ') g[y + j][x + i] = a[j][i]; };
    auto glass = [&](const char* const* a, int x, int y, int wd, int ht, int cap, int f) {   // fill it: glass is white, sand is dotted, and it runs from the top to the bottom
        put(a, x, y); for (int j = cap; j < ht - cap; j++) { int l = 0, r = wd - 1; while (a[j][l] == ' ') l++; r = (int)strlen(a[j]) - 1; int n = ht / 2 - cap - 1; bool topS = j < ht / 2 && j >= cap + 1 + f * n / 7, low = j >= ht / 2 && j >= ht - cap - f * n / 7, run_ = f < 7 && j >= ht / 2 - 1; for (int i = l + 1; i < r; i++) g[y + j][x + i] = (topS || low) && ((i + j) & 1) ? 's' : run_ && i == wd / 2 && (j + f) % 3 ? 's' : '.'; } };
    CurImg o = {}; switch (kind) {
    case CU_CONE: coneCursor(o); break;
    case CU_HAND: put(HAND, 0, 0); o.hx = 5; break; case CU_TEXT: put(TEXT, 4, 1); o.hx = 7; o.hy = 9; break;
    case CU_WAIT: glass(WAIT, 10, 5, 13, 22, 3, std::min(frame % GLASS, 7)); o.hx = o.hy = 16; if (frame % GLASS > 7) { char q[CUS][CUS]; memcpy(q, g, sizeof q); float a = (frame % GLASS - 7) * TAU / 8, c = cosf(a), s = sinf(a); for (int j = 0; j < CUS; j++) for (int i = 0; i < CUS; i++) { float x = i - 16.f, y = j - 15.5f; int u = (int)floorf(x * c + y * s + 16.5f), v = (int)floorf(-x * s + y * c + 16.f); g[j][i] = u >= 0 && v >= 0 && u < CUS && v < CUS ? q[v][u] : 0; } } break;
    case CU_SIZE: for (int j = 0; j < 15; j++) for (int i = 0; i < 15; i++) if (i + j < 7 || i + j > 21 || (abs(i - j) < 2 && i + j > 5 && i + j < 23)) g[j + 1][i + 1] = 'X'; o.hx = o.hy = 8; break;
    case CU_AIM: for (int j = 0; j < 31; j++) for (int i = 0; i < 31; i++) { int a = i - 15, b = j - 15, q = a * a + b * b; bool tick = (abs(a) < 2 || abs(b) < 2) && q > 40 && q < 215; if ((q > 78 && q < 146) || tick) g[j][i] = 'X'; if ((q > 95 && q < 126) || ((!a || !b) && q > 50 && q < 190)) g[j][i] = '.'; if (q < 6) g[j][i] = q < 2 ? '.' : 'X'; } o.hx = o.hy = 15; break;
    case CU_BUSY: put(ARROW, 0, 0); glass(MINI, 13, 6, 9, 12, 1, std::min(frame % GLASS, 7)); break;
    case CU_BITTEN: put(ARROW, 0, 0); for (int j = 0; j < CUS; j++) for (int i = 0; i < CUS; i++) if (g[j][i] == '.' && j > 4 && j < 15) g[j][i] = 'p'; for (int j = -4; j <= 4; j++) for (int i = -4; i <= 4; i++) { int r = i * i + j * j, x = 8 + i, y = 8 + j; if (r > 18) continue; g[y][x] = r > 11 ? 'X' : (i == j && abs(i) == 1) ? 'X' : r > 5 ? 'p' : 'r'; } break;
    default: put(ARROW, 0, 0); }
    const bool halo = kind == CU_TEXT || kind == CU_SIZE; if (halo) for (int j = 0; j < CUS; j++) for (int i = 0; i < CUS; i++) if (!g[j][i] && ((i && g[j][i - 1] == 'X') || (i + 1 < CUS && g[j][i + 1] == 'X') || (j && g[j - 1][i] == 'X') || (j + 1 < CUS && g[j + 1][i] == 'X'))) g[j][i] = '.';
    for (int j = 0; j < CUS; j++) for (int i = 0; i < CUS; i++) {
        char c = g[j][i]; if (!c) continue; u32 in, line = look == 1 ? 0xFFFFFF : 0; switch (look) { case 1: in = 0; break; case 2: { float v = sat(.98f - (i * .6f + j) * .028f + (i && g[j][i - 1] == 'X' ? .14f : 0) - (i + 1 < CUS && g[j][i + 1] == 'X' ? .22f : 0)); in = mixu(0x3A4A62, 0xF4F8FF, floorf(v * 6 + .5f) / 6); line = 0x101828; break; } case 3: in = hueOf((i + j) / 30.f - frame / 12.f); break; default: in = 0xFFFFFF; }
        if (halo && look > 1) { in = 0xFFFFFF; if (look == 3) line = mixu(hueOf((i + j) / 20.f - frame / 12.f), 0, .25f); } u32 k = c == 'X' ? line : c == 's' ? (look == 2 ? 0xB07818 : line) : c == 'r' ? 0xD01838 : c == 'p' ? 0xF07888 : in; o.p[j * CUS + i] = 0xFF000000 | (k & 0xFFFFFF); }
    if (turned) { std::reverse(o.p, o.p + CUS * CUS); o.hx = CUS - 1 - o.hx; o.hy = CUS - 1 - o.hy; } return o;
}
static int curFrame(int kind, int look, double now) { return kind == CU_WAIT || kind == CU_BUSY ? (int)fmod(now / 130, GLASS * 12) : look == 3 ? (int)fmod(now / 90, 12) : 0; }
static void drawCur(const CurImg& m, int x, int y, int z = 1) { for (int j = 0; j < CUS; j++) for (int i = 0; i < CUS; i++) if (u32 c = m.p[j * CUS + i]) fillB(x + (i - m.hx) * z, y + (j - m.hy) * z, z, z, c & 0xFFFFFF); }
// The same picture for Windows. z is how many dots of the monitor one dot of the desktop covers, so a dot of the pointer is as large as a dot
// of the desktop. That is seldom a whole number: a monitor dot between two of them gets some of each.
static std::vector<u32> curZoom(const CurImg& m, float z, int& n) {
    n = (int)ceilf(CUS * z - 1e-3f); std::vector<u32> o((size_t)n * n);
    for (int j = 0; j < n; j++) for (int i = 0; i < n; i++) {
        const float x0 = i / z, x1 = (i + 1) / z, y0 = j / z, y1 = (j + 1) / z; float a = 0, r = 0, g = 0, b = 0;
        for (int v = (int)y0; v < CUS && v < y1 - 1e-4f; v++) for (int u = (int)x0; u < CUS && u < x1 - 1e-4f; u++) if (const u32 c = m.p[v * CUS + u]) { const float k = (std::min(x1, u + 1.f) - std::max(x0, (float)u)) * (std::min(y1, v + 1.f) - std::max(y0, (float)v)) * z * z; a += k; r += k * (c >> 16 & 255); g += k * (c >> 8 & 255); b += k * (c & 255); }
        if (a > .004f) o[(size_t)j * n + i] = (u32)(sat(a) * 255 + .5f) << 24 | (u32)(r / a + .5f) << 16 | (u32)(g / a + .5f) << 8 | (u32)(b / a + .5f); }
    return o;
}
struct CurPic { std::vector<u32> p; int n = 0, hx = 0, hy = 0; };   // n x n dots of the monitor, and the one that points
static CurPic curPic(int kind, int look, int frame, bool turned, float z) {
    const CurImg m = curImg(kind, look, frame, turned);
    CurPic o;
    o.p = curZoom(m, z, o.n);
    o.hx = (int)std::max(0.f, turned ? (m.hx + 1) * z - 1 : m.hx * z);
    o.hy = (int)std::max(0.f, turned ? (m.hy + 1) * z - 1 : m.hy * z);
    return o;
}
// The pointer is part of the picture, so it ends where the picture ends and never lies on the cabinet. x, y: where it points to, in a window
// of w x h dots. False: all of it is on the picture, and nothing was cut off
static bool curCut(CurPic& c, float w, float h, int x, int y) {
    if (!g_crt) return false;
    float ox, oy, sw, sh;
    fitPicture(w, h, ox, oy, sw, sh);
    const int left = x - c.hx, top = y - c.hy, STEP = 8, g = c.n / STEP + 2;
    // How many dots it is to the edge of the picture, at every 8th dot. The glass is so smooth that the rest lies between
    std::vector<float> side((size_t)g * g), level((size_t)g * g);   // to the left or right one, and to the upper or lower one
    float least = 1e9f;
    for (int j = 0; j < g; j++) for (int i = 0; i < g; i++) {
        float a, b;
        onPic(w, h, left + i * STEP, top + j * STEP, a, b);
        const float r = (1 - fabsf(a)) * sw * .5f, s = (1 - fabsf(b)) * sh * .5f;
        side[(size_t)j * g + i] = r; level[(size_t)j * g + i] = s;
        least = std::min({ least, r, s });
    }
    if (least > 1) return false;
    bool any = false;
    for (int j = 0; j < c.n; j++) for (int i = 0; i < c.n; i++) {
        u32& d = c.p[(size_t)j * c.n + i];
        if (!d) continue;
        const float u = (i % STEP) / (float)STEP, v = (j % STEP) / (float)STEP;
        const size_t cell = (size_t)(j / STEP) * g + i / STEP;
        auto here = [&](const std::vector<float>& m) { const float* r = &m[cell]; return (r[0] * (1 - u) + r[1] * u) * (1 - v) + (r[g] * (1 - u) + r[g + 1] * u) * v; };
        const float in = sat(std::min(here(side), here(level)) + .5f);
        const u32 alpha = (u32)((d >> 24) * in + .5f);
        d = alpha ? alpha << 24 | (d & 0xFFFFFF) : 0;
        any |= alpha != 0;
    }
    if (!any) c.p[0] = 0x01000000;                         // Windows takes a picture without any alpha for a solid one
    return true;
}
static HCURSOR curMake(const CurPic& c);
static HCURSOR osCursor(int kind, int look, int frame, bool turned, float zoom, float w = 0, float h = 0, int x = 0, int y = 0) {
    if (kind == CU_NONE) return nullptr;
    const int z32 = clampv((int)(zoom * 32 + .5f), 16, 255);
    if (look != 3) frame %= GLASS;
    const int key = ((((frame * 2 + turned) * 256 + z32) * 8 + look) * 16) + kind;
    static std::map<int, std::pair<CurPic, HCURSOR>> had;
    auto it = had.find(key);
    if (it == had.end()) {
        const CurPic c = curPic(kind, look, frame, turned, z32 / 32.f);
        const HCURSOR made = curMake(c);
        if (!made) return LoadCursor(0, IDC_ARROW);
        it = had.emplace(key, std::make_pair(c, made)).first;
    }
    if (w <= 0) return it->second.second;
    // At the edge every place needs a picture of its own. The last few are kept, because Windows may still be showing one of them
    static struct { int key, x, y; float w, h; u64 tube; HCURSOR c; } cut[4] = {};
    static int turn = 0;
    const u64 tube = tvBakeKey();
    for (auto& q : cut) if (q.c && q.key == key && q.x == x && q.y == y && q.w == w && q.h == h && q.tube == tube) return q.c;
    CurPic c = it->second.first;
    if (!curCut(c, w, h, x, y)) return it->second.second;
    const HCURSOR made = curMake(c);
    if (!made) return it->second.second;
    auto& q = cut[turn = (turn + 1) % 4];
    if (q.c) DestroyCursor(q.c);
    q = { key, x, y, w, h, tube, made };
    return made;
}
static HCURSOR curMake(const CurPic& c) {
    const int n = c.n;
    BITMAPV5HEADER h = {}; h.bV5Size = sizeof h; h.bV5Width = n; h.bV5Height = -n; h.bV5Planes = 1; h.bV5BitCount = 32; h.bV5Compression = BI_BITFIELDS; h.bV5RedMask = 0xFF0000; h.bV5GreenMask = 0xFF00; h.bV5BlueMask = 0xFF; h.bV5AlphaMask = 0xFF000000; void* px = nullptr; HDC dc = GetDC(0); HBITMAP col = CreateDIBSection(dc, (BITMAPINFO*)&h, DIB_RGB_COLORS, &px, 0, 0); ReleaseDC(0, dc); if (!col) return nullptr;
    memcpy(px, c.p.data(), c.p.size() * 4);
    std::vector<u8> no((size_t)(n + 15) / 16 * 2 * n, 0);
    HBITMAP mask = CreateBitmap(n, n, 1, 1, no.data());
    ICONINFO ii = { FALSE, (DWORD)c.hx, (DWORD)c.hy, mask, col };
    const HCURSOR made = (HCURSOR)CreateIconIndirect(&ii);
    DeleteObject(col); DeleteObject(mask);
    return made;
}
// pointer trails, for people who lose things
static void curTrails(int x, int y, int kind, int look, double now, bool turned) {
    static struct { int x, y; double t; } T[7]; static int n = 0; if (!GS.trails) { n = 0; return; } if (!n || (now - T[0].t > 28 && (T[0].x != x || T[0].y != y))) { for (int i = std::min(n, 6); i > 0; i--) T[i] = T[i - 1]; T[0] = { x, y, now }; n = std::min(n + 1, 7); } while (n && now - T[n - 1].t > 260) n--; if (!n) return; CurImg m = curImg(kind, look, curFrame(kind, look, now), turned); for (int i = n; i-- > 0;) if (T[i].x != x || T[i].y != y) drawCur(m, T[i].x, T[i].y);
}
