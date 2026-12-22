// ui.h - lettering and flat shapes. The typeface was drawn for this game: one brush width, straight strokes and 45 degree
// corners on a 4 x 6 grid, the way letters get rolled onto a parking lot. Units: a 1080 line screen.
#pragma once
#include "render.h"

static const char* glyph(char c) {
    switch (c) {
    case 'A': return "06 01 10 30 41 46|03 43"; case 'B': return "00 06|00 30 41 42 33 03|33 44 45 36 06"; case 'C': return "41 30 10 01 05 16 36 45"; case 'D': return "00 30 41 45 36 06 00";
    case 'E': return "40 00 06 46|03 33"; case 'F': return "40 00 06|03 33"; case 'G': return "41 30 10 01 05 16 36 45 43 23"; case 'H': return "00 06|40 46|03 43"; case 'I': return "00 06";
    case 'J': return "30 35 26 16 05"; case 'K': return "00 06|40 41 23 03|23 45 46"; case 'L': return "00 06 36"; case 'M': return "06 00 22 40 46"; case 'N': return "06 00|01 45|40 46";
    case 'O': return "01 10 30 41 45 36 16 05 01"; case 'P': return "06 00 30 41 42 33 03"; case 'Q': return "01 10 30 41 45 36 16 05 01|24 46"; case 'R': return "06 00 30 41 42 33 03|13 46";
    case 'S': return "41 30 10 01 02 13 33 44 45 36 16 05"; case 'T': return "00 40|20 26"; case 'U': return "00 05 16 36 45 40"; case 'V': return "00 04 26 44 40"; case 'W': return "00 06 24 46 40";
    case 'X': return "00 01 45 46|40 41 05 06"; case 'Y': return "00 01 23 41 40|23 26"; case 'Z': return "00 40 41 05 06 46";
    case '0': return "01 10 20 31 35 26 16 05 01"; case '1': return "02 20 26"; case '2': return "01 10 20 31 32 05 06 36"; case '3': return "01 10 20 31 32 23 13|23 34 35 26 16 05"; case '4': return "26 20 02 04 34";
    case '5': return "30 00 02 22 33 35 26 16 05"; case '6': return "31 20 10 01 05 16 26 35 34 23 03"; case '7': return "00 30 31 13 16"; case '8': return "10 20 31 32 23 13 02 01 10|13 04 05 16 26 35 34 23"; case '9': return "05 16 26 35 31 20 10 01 02 13 33";
    case '$': return "41 30 10 01 02 13 33 44 45 36 16 05|20 26"; case '%': return "00 10 11 01 00|35 45 46 36 35|40 41 05 06"; case '.': return "06 06"; case ',': return "16 07"; case ':': return "02 02|05 05"; case ';': return "12 12|15 06"; case '!': return "00 04|06 06"; case '?': return "01 10 30 41 42 24|26 26";
    case '\'': return "00 01"; case '"': return "00 01|20 21"; case '-': return "03 23"; case '+': return "03 43|21 25"; case '/': return "40 41 05 06"; case '(': return "20 02 04 26"; case ')': return "00 22 24 06"; case '=': return "02 32|04 34"; case '#': return "11 15|31 35|02 42|04 44"; case '*': return "02 35|32 05"; case '<': return "20 02 24"; case '>': return "01 23 05"; case '&': return "46 01 10 20 21 04 05 16 26 44"; default: return "";
    }
}

struct Ui {
    std::vector<UiV>* o = 0; float S = 1, W = 1920, H = 1080; float mx = 0, my = 0; bool down = false, click = false, live = false; bool overAny = false;
    void begin(std::vector<UiV>& out, int w, int h) { o = &out; S = tmin(h / 1080.f, w / 1760.f); W = w / S; H = h / S; overAny = false; }
    void quad(float x0, float y0, float x1, float y1, const float* a, const float* b, u32 c) {
        float X_[4] = { x0, x1, x1, x0 }, Y_[4] = { y0, y0, y1, y1 }; for (int i : { 0, 1, 2, 0, 2, 3 }) { UiV v; v.x = X_[i]; v.y = Y_[i]; memcpy(v.a, a, 16); memcpy(v.b, b, 16); memcpy(v.c, &c, 4); o->push_back(v); }
    }
    void rect(float x, float y, float w, float h, u32 c, float r = 0, float line = 0) { x *= S; y *= S; w *= S; h *= S; float a[4] = { x + w / 2, y + h / 2, w / 2, h / 2 }, b[4] = { 0, r * S, line * S, 0 }; quad(x - 1, y - 1, x + w + 1, y + h + 1, a, b, c); }
    void line(float x0, float y0, float x1, float y1, float hw, u32 c, float worn = 0) {
        x0 *= S; y0 *= S; x1 *= S; y1 *= S; hw *= S; if (fabsf(x0 - x1) + fabsf(y0 - y1) < .02f) x1 += .03f; float a[4] = { x0, y0, x1, y1 }, b[4] = { 1, hw, worn, 0 }, e = hw * 1.5f + 1.5f;
        float dx = x1 - x0, dy = y1 - y0, l = sqrtf(dx * dx + dy * dy); dx *= e / l; dy *= e / l; float X_[4] = { x0 - dx - dy, x1 + dx - dy, x1 + dx + dy, x0 - dx + dy }, Y_[4] = { y0 - dy + dx, y1 + dy + dx, y1 + dy - dx, y0 - dy - dx };
        for (int i : { 0, 1, 2, 0, 2, 3 }) { UiV v; v.x = X_[i]; v.y = Y_[i]; memcpy(v.a, a, 16); memcpy(v.b, b, 16); memcpy(v.c, &c, 4); o->push_back(v); }
    }
    void icon(float x, float y, float w, float h, int layer, u32 c = 0xffffffff) { float a[4] = { x * S, y * S, w * S, h * S }, b[4] = { 2, (float)layer, 0, 0 }; quad(x * S, y * S, (x + w) * S, (y + h) * S, a, b, c); }
    static float adv(char c) { if (c == ' ') return 3.2f; const char* g = glyph(c); int m = 0; for (const char* p = g; *p; p++) if (p == g || p[-1] == ' ' || p[-1] == '|') m = tmax(m, *p - '0'); if (c >= '0' && c <= '9') m = 3; return m + 1.95f; }
    static float unit(float h) { return h / 6 * .80f; }
    static char up(char c) { return c >= 'a' && c <= 'z' ? (char)(c - 32) : c; }
    static float width(const char* s, float h) { float w = 0; for (; *s; s++) w += adv(up(*s)); return tmax(0.f, w - 1.95f) * unit(h); }
    // h: cap height, y: top. align 0 left, .5 centre, 1 right.
    float text(float x, float y, float h, const char* s, u32 c, float align = 0, float worn = 0, float weight = 1) {
        float ux = unit(h), uy = h / 6, hw = h * .062f * weight; x -= width(s, h) * align; for (; *s; s++) { char ch = up(*s); const char* g = glyph(ch); float px = 0, py = 0; bool pen = false; for (const char* p = g; *p; ) { if (*p == '|') { pen = false; p++; continue; } if (*p == ' ') { p++; continue; } float qx = x + (p[0] - '0') * ux, qy = y + (p[1] - '0') * uy; if (pen) line(px, py, qx, qy, hw, c, worn); px = qx; py = qy; pen = true; p += 2; } x += adv(ch) * ux; }
        return x;
    }
    void textFit(float x, float y, float h, float maxW, const char* s, u32 c, float align = 0) { float w = width(s, h); if (w > maxW) { float k = maxW / w; text(x, y + h * (1 - k) * .5f, h * k, s, c, align); } else text(x, y, h, s, c, align); }
    void shadowText(float x, float y, float h, const char* s, u32 c, float align = 0, float worn = 0) { u32 k = (c & 0xff000000) / 255 * 0; (void)k; u32 dk = rgb(0, 0, 0, (c >> 24) / 255.f * .55f); text(x, y + h * .05f, h, s, dk, align, 0, 2.0f); text(x, y, h, s, c, align, worn); }
    void key(float& x, float y, const char* k, const char* what) { float w = tmax(34.f, width(k, 15) + 20); rect(x, y, w, 32, rgb(.96f, .95f, .90f, .92f), 6); text(x + w / 2, y + 8.5f, 15, k, rgb(.08f, .08f, .08f), .5f); x += w + 10; shadowText(x, y + 8.5f, 15, what, rgb(1, 1, 1, .95f)); x += width(what, 15) + 30; }
    bool over(float x, float y, float w, float h) { return live && mx >= x && my >= y && mx < x + w && my < y + h; }
};
static std::string money(double v) { char b[64]; long long n = (long long)floor(v + 1e-6); snprintf(b, sizeof b, "%lld", n); std::string s = b, r; int k = 0; for (int i = (int)s.size() - 1; i >= 0; i--) { r.insert(r.begin(), s[i]); if (++k % 3 == 0 && i > 0) r.insert(r.begin(), ','); } return "$" + r; }
