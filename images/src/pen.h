// pen.h - pen strokes as triangles, and SPECIMEN, the lettering: every letter is a few straight strokes on a 4 by 6 grid.
#pragma once
#include "render.h"

struct Pen {
    std::vector<InkV>* o = 0;
    void tri(vec2 a, vec2 b, vec2 c, float z, float ink) { InkV v[3] = { { a.x, a.y, z, ink }, { b.x, b.y, z, ink }, { c.x, c.y, z, ink } }; o->insert(o->end(), v, v + 3); }
    void disc(float x, float y, float r, float ink = 1, float z = 0) { if (r <= 0) return; int n = r < 3 ? 8 : r < 12 ? 14 : 36; for (int i = 0; i < n; i++) { float a = 2 * PI * i / n, b = 2 * PI * (i + 1) / n; tri(V2(x, y), V2(x + cosf(a) * r, y + sinf(a) * r), V2(x + cosf(b) * r, y + sinf(b) * r), z, ink); } }
    // a stroke that can be thinner at one end
    void seg(float x0, float y0, float x1, float y1, float r0, float r1, float ink = 1, float z0 = 0, float z1 = 0) {
        float dx = x1 - x0, dy = y1 - y0, l = sqrtf(dx * dx + dy * dy); if (l < 1e-4f) return; dx /= l; dy /= l; InkV a = { x0 - dy * r0, y0 + dx * r0, z0, ink }, b = { x0 + dy * r0, y0 - dx * r0, z0, ink }, c = { x1 + dy * r1, y1 - dx * r1, z1, ink }, d = { x1 - dy * r1, y1 + dx * r1, z1, ink }; InkV v[6] = { a, b, c, a, c, d }; o->insert(o->end(), v, v + 6);
    }
    void stroke(float x0, float y0, float x1, float y1, float r, float ink = 1) { seg(x0, y0, x1, y1, r, r, ink); disc(x0, y0, r, ink); disc(x1, y1, r, ink); }
    void rect(float x, float y, float w, float h, float ink) { tri(V2(x, y), V2(x + w, y), V2(x + w, y + h), 0, ink); tri(V2(x, y), V2(x + w, y + h), V2(x, y + h), 0, ink); }
    void box(float x, float y, float w, float h, float t) { rect(x, y, w, t, 1); rect(x, y + h - t, w, t, 1); rect(x, y, t, h, 1); rect(x + w - t, y, t, h, 1); }
    // part of a circle, a and b in turns
    void arc(float x, float y, float r, float t, float a, float b, float ink = 1) { int n = tmax(2, (int)(fabsf(b - a) * 48)); for (int i = 0; i < n; i++) { float p = 2 * PI * (lerpf(a, b, i / (float)n) - 0.25f), q = 2 * PI * (lerpf(a, b, (i + 1) / (float)n) - 0.25f); seg(x + cosf(p) * r, y + sinf(p) * r, x + cosf(q) * r, y + sinf(q) * r, t, t, ink); } }

    static const char* glyph(char c) {
        static const char* AZ[26] = { "0602204246 0444", "003041423303 334445360600", "4130100105163645", "00204244260600", "40000646 0333", "400006 0333", "41301001051636454323", "0006 4046 0343", "1030 2026 1636", "404536160504", "0006 400346", "000646", "0600234046", "06004640", "103041453616050110", "06003041423303", "103041453616050110 2446", "06003041423303 2346", "413010010213334445361605", "0040 2026", "000516364540", "0003264340", "0006244640", "0046 4006", "002340 2326", "00400646" };
        static const char* N[10] = { "103041453616050110 1432", "012026 0646", "01103041420646", "01103041423313 334445361605", "36300444", "4000033344453606", "3010010516364544330 3", "00402326", "103041423313020110 3344453616050413", "16364541301001021343" };
        if (c >= 'A' && c <= 'Z') return AZ[c - 'A']; if (c == '6') return "30100105163645443303"; if (c >= '0' && c <= '9') return N[c - '0'];
        switch (c) { case '.': return "2626"; case ',': return "2617"; case '\'': return "2021"; case '-': return "1333"; case ':': return "2222 2525"; case '/': return "0640"; case '?': return "01103041422324 2626"; case '!': return "2024 2626"; case '(': return "30121436"; case ')': return "10323416"; case '+': return "2125 0343"; case '>': return "014305"; case '<': return "410345"; case '=': return "0242 0444"; } return "";
    }
    static float width(const std::string& s, float size, float gap = 2.1f) { return s.empty() ? 0 : (s.size() * (4 + gap) - gap) * size / 6; }
    // size: height of a letter. align 0 left, .5 middle, 1 right
    float text(float x, float y, const std::string& s, float size, float align = 0, float ink = 1, float weight = 0.085f, float gap = 2.1f) {
        float u = size / 6, r = size * weight * 0.72f, y0 = y; size_t i = 0;
        while (i <= s.size()) {
            size_t e = s.find('\n', i); if (e == std::string::npos) e = s.size(); std::string line = s.substr(i, e - i); float px = x - align * width(line, size, gap);
            for (char c : line) { const char* g = glyph(c); float lx = 0, ly = 0; bool on = false; while (*g) { if (*g == ' ') { on = false; g++; continue; } float qx = px + (g[0] - '0') * u, qy = y + (g[1] - '0') * u; disc(qx, qy, r, ink); if (on) seg(lx, ly, qx, qy, r, r, ink); lx = qx; ly = qy; on = true; g += 2; } px += (4 + gap) * u; }
            y += size * 1.75f; i = e + 1;
        }
        return y - y0;
    }
};
