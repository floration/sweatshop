// The two icons of ggcrop, drawn in whole pixels with the sixteen Windows colors, and the writer of the .ico files in assets\.
// "icons" in obj\autotest writes the .ico files, the next build puts them into the exe.
#pragma once
#include "tools.h"

// 32 x 32, for the exe and its shortcuts: scissors on a window with a video. Drawn part by part, parts are split by '|':
//   R color x0 y0 x1 y1 box, E color x0 y0 x1 y1 disc, Z x0 y0 x1 y1 round hole, L color x y x y.. line, P color x y x y.. filled polygon, X color x y.. pixels
// Every part gets an outline: black at the bottom right, dark gray at the top left. "!n" in front: none. "!k": all black.
static const char kIconApp[] =
    "R s 0 1 27 25;L w 0 24 0 1 27 1;R n 2 3 25 6;R s 23 4 24 5;R s 20 4 21 5;R c 2 8 25 23;E y 4 10 8 14;P g 2 23 2 20 9 15 16 19 25 16 25 23;L e 2 21 9 16 16 20 25 17"
    "|E r 11 22 19 30;Z 14 25 16 27;L w 13 24 15 23|P s 18 23 27 10 28 9 28 13 21 24;L w 19 22 27 11"
    "|E r 22 22 30 30;Z 25 25 27 27;L w 24 24 26 23|P s 23 23 14 10 13 9 13 13 20 24;L w 14 11 22 22;L d 13 13 20 23|!n X k 20 20 21 20 20 21 21 21";

// 16 x 16, for the title bar: only the scissors
static const char* const kIconTitle[16] = {
    "..kk........kk..",
    "..kwk......kwk..",
    "..kwsk....kswk..",
    "...kwsk..kswk...",
    "....kwskkswk....",
    ".....kwsswk.....",
    "......kssk......",
    "......kddk......",
    "...kkkksskkkk...",
    "..krrrrkkrrrrk..",
    ".krrkkrkkrkkrrk.",
    ".krk..krrk..krk.",
    ".krk..krrk..krk.",
    ".krrkkrkkrkkrrk.",
    "..krrrk..krrrk..",
    "...kkk....kkk...",
};

// black white silver gray red maroon yellow olive lime green cyan teal blue navy pink violet
static const char kIconKeys[] = "kwsdrmyogectbnpv";
static const uint32_t kIconColors[16] = { 0x000000, 0xFFFFFF, 0xC0C0C0, 0x808080, 0xFF0000, 0x800000, 0xFFFF00, 0x808000, 0x00FF00, 0x008000, 0x00FFFF, 0x008080, 0x0000FF, 0x000080, 0xFF00FF, 0x800080 };

struct Icon {
    int n;
    std::vector<uint32_t> px, part;         // 0 = nothing there

    explicit Icon(int size) : n(size), px((size_t)size * size) {}

    static uint32_t color(char c) { return 0xFF000000u | kIconColors[strchr(kIconKeys, c) - kIconKeys]; }
    bool inside(int x, int y) const { return x >= 0 && y >= 0 && x < n && y < n; }
    void set(int x, int y, uint32_t c) { if (inside(x, y)) part[(size_t)y * n + x] = c; }

    void line(int x0, int y0, int x1, int y1, uint32_t c) {
        int dx = abs(x1 - x0), dy = -abs(y1 - y0), sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, error = dx + dy;
        for (;;) {
            set(x0, y0, c);
            if (x0 == x1 && y0 == y1) return;
            int twice = 2 * error;
            if (twice >= dy) { error += dy; x0 += sx; }
            if (twice <= dx) { error += dx; y0 += sy; }
        }
    }
    void disc(int x0, int y0, int x1, int y1, uint32_t c) {
        float cx = (x0 + x1) / 2.f, cy = (y0 + y1) / 2.f, rx = (x1 - x0 + 1) / 2.f, ry = (y1 - y0 + 1) / 2.f;
        for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
            float u = (x - cx) / rx, v = (y - cy) / ry;
            if (u * u + v * v <= 1) set(x, y, c);
        }
    }
    void polygon(const std::vector<int>& v, uint32_t c) {
        int corners = (int)v.size() / 2;
        auto edge = [&](int i, int& x0, int& y0, int& x1, int& y1) {
            int j = (i + 1) % corners;
            x0 = v[i * 2]; y0 = v[i * 2 + 1]; x1 = v[j * 2]; y1 = v[j * 2 + 1];
        };
        int x0, y0, x1, y1;
        for (int y = 0; y < n; y++) {
            std::vector<float> hits;
            for (int i = 0; i < corners; i++) {
                edge(i, x0, y0, x1, y1);
                if ((y0 <= y) != (y1 <= y)) hits.push_back(x0 + (float)(y - y0) * (x1 - x0) / (y1 - y0));
            }
            std::sort(hits.begin(), hits.end());
            for (size_t i = 0; i + 1 < hits.size(); i += 2) for (int x = (int)ceilf(hits[i]); x <= (int)floorf(hits[i + 1]); x++) set(x, y, c);
        }
        for (int i = 0; i < corners; i++) { edge(i, x0, y0, x1, y1); line(x0, y0, x1, y1, c); }
    }
    static std::vector<std::string> split(const std::string& s, char by) {
        std::vector<std::string> r;
        size_t at = 0, end;
        for (; (end = s.find(by, at)) != std::string::npos; at = end + 1) r.push_back(s.substr(at, end - at));
        r.push_back(s.substr(at));
        return r;
    }
    void shape(const std::string& s) {
        auto words = split(s, ' ');
        char kind = words[0][0];
        uint32_t c = kind == 'Z' ? 0 : color(words[1][0]);
        std::vector<int> v;
        for (size_t i = kind == 'Z' ? 1 : 2; i < words.size(); i++) v.push_back(atoi(words[i].c_str()));
        switch (kind) {
        case 'R': for (int y = v[1]; y <= v[3]; y++) for (int x = v[0]; x <= v[2]; x++) set(x, y, c); break;
        case 'E': case 'Z': disc(v[0], v[1], v[2], v[3], c); break;
        case 'L': for (size_t i = 0; i + 3 < v.size(); i += 2) line(v[i], v[i + 1], v[i + 2], v[i + 3], c); break;
        case 'P': polygon(v, c); break;
        case 'X': for (size_t i = 0; i + 1 < v.size(); i += 2) set(v[i], v[i + 1], c); break;
        }
    }
    // lays the finished part onto the icon
    void stamp(char outline) {
        auto on = [&](int x, int y) { return inside(x, y) && part[(size_t)y * n + x]; };
        for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) {
            uint32_t& to = px[(size_t)y * n + x];
            if (on(x, y)) { to = part[(size_t)y * n + x]; continue; }
            if (outline == 'n') continue;
            bool below = on(x - 1, y) || on(x, y - 1), above = on(x + 1, y) || on(x, y + 1);
            if (below || above) to = color(below || outline == 'k' ? 'k' : 'd');
        }
    }
};

static Icon appIcon() {
    Icon icon(32);
    for (std::string part : Icon::split(kIconApp, '|')) {
        char outline = 0;
        if (part[0] == '!') { outline = part[1]; part = part.substr(3); }
        icon.part.assign(icon.px.size(), 0);
        for (auto& s : Icon::split(part, ';')) icon.shape(s);
        icon.stamp(outline);
    }
    return icon;
}
static Icon titleIcon() {
    Icon icon(16);
    for (int i = 0; i < 256; i++) if (kIconTitle[i / 16][i % 16] != '.') icon.px[i] = Icon::color(kIconTitle[i / 16][i % 16]);
    return icon;
}

// One .ico with several sizes, 4 bits per pixel. Windows would blur a size that is missing, so each one holds the picture in
// whole multiples, centered
struct IconSize { const Icon* icon; int size; };
static Bytes icoFile(const std::vector<IconSize>& sizes) {
    Bytes head, body;
    auto number = [](Bytes& f, size_t v, int bytes) { for (int i = 0; i < bytes; i++) f.push_back((uint8_t)(v >> 8 * i)); };
    number(head, 0, 2);
    number(head, 1, 2);
    number(head, sizes.size(), 2);
    for (auto& s : sizes) {
        const int n = s.size, from = s.icon->n, zoom = n / from, margin = (n - zoom * from) / 2;
        const int row = (n * 4 + 31) / 32 * 4, maskRow = (n + 31) / 32 * 4;
        auto pixel = [&](int x, int y) -> uint32_t {
            x -= margin;
            y -= margin;
            return x < 0 || y < 0 || x >= zoom * from || y >= zoom * from ? 0 : s.icon->px[(size_t)(y / zoom) * from + x / zoom];
        };
        size_t start = body.size();
        number(body, 40, 4);        // a BITMAPINFOHEADER
        number(body, n, 4);
        number(body, n * 2, 4);
        number(body, 1, 2);
        number(body, 4, 2);
        number(body, 0, 4);
        number(body, (size_t)(row + maskRow) * n, 4);
        body.resize(body.size() + 16);
        for (uint32_t c : kIconColors) number(body, c, 4);
        for (int y = n - 1; y >= 0; y--) {
            size_t at = body.size();
            body.resize(at + row);
            for (int x = 0; x < n; x++) if (uint32_t c = pixel(x, y)) body[at + x / 2] |= (uint8_t)((std::find(kIconColors, kIconColors + 16, c & 0xFFFFFF) - kIconColors) << (x & 1 ? 0 : 4));
        }
        for (int y = n - 1; y >= 0; y--) {
            size_t at = body.size();
            body.resize(at + maskRow);
            for (int x = 0; x < n; x++) if (!pixel(x, y)) body[at + x / 8] |= (uint8_t)(0x80 >> (x & 7));
        }
        number(head, n, 1);
        number(head, n, 1);
        number(head, 16, 2);
        number(head, 1, 2);
        number(head, 4, 2);
        number(head, body.size() - start, 4);
        number(head, 6 + 16 * sizes.size() + start, 4);
    }
    head.insert(head.end(), body.begin(), body.end());
    return head;
}

// ---------------------------------------------------------------- for the Linux version, which can't ask Windows to draw these

// src\linux\font.inc: the letters at 8 pixels, exactly as they look here
static void writeLinuxFont() {
    Canvas2D g;             // loads the font
    HFONT font = CreateFontW(-8, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_ONLY_PRECIS, 0, NONANTIALIASED_QUALITY, 0, L"Nokia Cellphone FC");
    HGDIOBJ old = SelectObject(g.dc, font);
    TEXTMETRICW tm;
    GetTextMetricsW(g.dc, &tm);
    MAT2 same = { { 0, 1 }, { 0, 0 }, { 0, 0 }, { 0, 1 } };
    std::string s;
    for (wchar_t c = 32; c < 0x180; c++) {
        WORD index;
        GLYPHMETRICS m = {};
        uint32_t bits[64] = {};
        if (GetGlyphIndicesW(g.dc, &c, 1, &index, GGI_MARK_NONEXISTING_GLYPHS) != 1 || index == 0xffff) continue;
        GetGlyphOutlineW(g.dc, c, GGO_METRICS, &m, 0, 0, &same);       // a space has nothing but these
        const int wide = m.gmCellIncX;
        DWORD size = GetGlyphOutlineW(g.dc, c, GGO_BITMAP, &m, sizeof bits, bits, &same);
        int h = size && size != GDI_ERROR ? std::min<int>(12, m.gmBlackBoxY) : 0, advance = wide;
        if (c < 127 && h) advance = std::max(advance, (int)m.gmptGlyphOrigin.x + (int)m.gmBlackBoxX + 1);
        char b[128];
        snprintf(b, sizeof b, "{%d,%d,%d,%d,%d,{", c, advance, (int)m.gmptGlyphOrigin.x, (int)(tm.tmAscent - m.gmptGlyphOrigin.y), h);
        s += b;
        for (int i = 0; i < h; i++) { snprintf(b, sizeof b, "%s0x%04x", i ? "," : "", _byteswap_ulong(bits[i]) >> 16); s += b; }
        s += h ? "}},\n" : "0}},\n";
    }
    saveFile(L"src\\linux\\font.inc", s.data(), s.size());
    SelectObject(g.dc, old);
    DeleteObject(font);
}
// src\linux\icon.inc: width, height and pixels of each size, the way X11 wants them
static void writeLinuxIcons(const Icon& app, const Icon& title) {
    std::string s;
    char b[16];
    auto add = [&](const Icon& icon, int zoom) {
        int n = icon.n * zoom;
        s += std::to_string(n) + "," + std::to_string(n) + ",\n";
        for (int i = 0; i < n * n; i++) {
            snprintf(b, sizeof b, "0x%x,", icon.px[(size_t)(i / n / zoom) * icon.n + i % n / zoom]);
            s += b;
            if (i % n == n - 1) s += "\n";
        }
    };
    add(title, 1);
    add(app, 1);
    add(app, 2);
    add(app, 4);
    saveFile(L"src\\linux\\icon.inc", s.data(), s.size());
}

// Writes all of these files, and test_results\icons.png: the icons enlarged ten times, and every size as Windows loads it from this exe
static int makeIcons() {
    Icon app = appIcon(), title = titleIcon();
    std::vector<IconSize> appSizes, titleSizes;
    for (int s : { 16, 20, 24 }) appSizes.push_back({ &title, s });
    for (int s : { 32, 48, 64, 96, 128, 256 }) appSizes.push_back({ &app, s });
    for (int s : { 16, 20, 24, 32, 48 }) titleSizes.push_back({ &title, s });
    Bytes a = icoFile(appSizes), t = icoFile(titleSizes);
    saveFile(L"assets\\ggcrop.ico", a.data(), a.size());
    saveFile(L"assets\\title.ico", t.data(), t.size());
    writeLinuxFont();
    writeLinuxIcons(app, title);

    Canvas2D g;
    g.resize(940, 344);
    g.rect(0, 0, g.w, g.h, 0x008080);
    auto enlarge = [&](const Icon& icon, int x, int y, int zoom) {
        for (int j = 0; j < icon.n; j++) for (int i = 0; i < icon.n; i++)
            if (uint32_t c = icon.px[(size_t)j * icon.n + i]) g.rect(x + i * zoom, y + j * zoom, x + (i + 1) * zoom, y + (j + 1) * zoom, c & 0xFFFFFF);
    };
    enlarge(app, 12, 12, 10);
    enlarge(title, 344, 172, 10);
    for (int id : { 1, 2 }) {
        int x = 520;
        for (int s : { 16, 20, 24, 32, 48, 64, 96 }) {
            HICON icon = (HICON)LoadImageW(GetModuleHandleW(0), MAKEINTRESOURCEW(id), IMAGE_ICON, s, s, 0);
            DrawIconEx(g.dc, x, id * 120 - 100, icon, s, s, 0, 0, DI_NORMAL);
            DestroyIcon(icon);
            x += s + 12;
        }
    }
    g.finish();
    savePng(L"test_results\\icons.png", g.px, g.w, g.h);
    return 0;
}
