// fonts.h - part of main.cpp: the fonts imported from the other projects, and measuring for fonts whose letters
// aren't all equally wide. Nothing in here runs until a font other than an installed fixed-width one is picked.
#pragma once
#include "fontgen.h"

static const uint8_t* resBytes(int id, size_t& n) {
    n = 0; HRSRC r = FindResourceW(nullptr, MAKEINTRESOURCEW(id), MAKEINTRESOURCEW(10)); if (!r) return nullptr;
    HGLOBAL g = LoadResource(nullptr, r); if (!g) return nullptr;
    n = SizeofResource(nullptr, r); return (const uint8_t*)LockResource(g);
}
static std::vector<uint8_t> genBytes(int idx, int cut, const wchar_t* only, const std::string& family) {
    const fontgen::Entry& e = fontgen::list()[idx]; size_t n = 0; const uint8_t* p = nullptr;
    if (e.kind == fontgen::FILE_ || e.kind == fontgen::FON) { p = resBytes(e.kind == fontgen::FON ? 199 : 100 + e.a, n); if (!p) return {}; }
    return fontgen::build(idx, e.kind == fontgen::SMITH ? cut : 0, only, family, p, n);
}
static bool genPresent(int idx) { size_t n; return fontgen::list()[idx].kind != fontgen::FON || resBytes(199, n); }
static HANDLE addFontBytes(const std::vector<uint8_t>& b) {
    DWORD c = 0; return b.empty() ? nullptr : AddFontMemResourceEx((void*)b.data(), (DWORD)b.size(), nullptr, &c);
}

// ---------------------------------------------------------------- the imported font in use
static HANDLE g_genRes = nullptr;                 // the font handed to Windows, private to this process
static std::vector<uint8_t> g_genData;            // its bytes, until they're saved
static std::wstring genFile() { return g_ini.empty() ? L"" : g_ini.substr(0, g_ini.find_last_of(L'\\') + 1) + L"font.ttf"; }

static bool useGen(int idx, int cut) {
    static int serial = 0; char fam[32]; snprintf(fam, sizeof fam, "ggtext %d.%d.%u", idx, cut, (unsigned)(GetTickCount() % 100000 + serial++));
    std::vector<uint8_t> b = genBytes(idx, cut, nullptr, fam); HANDLE h = addFontBytes(b); if (!h) return false;
    if (g_genRes) RemoveFontMemResourceEx(g_genRes);
    g_genRes = h; g_genData.swap(b);
    const fontgen::Entry& e = fontgen::list()[idx];
    g_set.gen.assign(e.name.begin(), e.name.end()); g_set.genGroup.assign(e.group.begin(), e.group.end()); g_set.cut = cut; g_set.genFace.assign(fam, fam + strlen(fam));
    return true;
}
static void dropGen() { if (g_genRes) RemoveFontMemResourceEx(g_genRes); g_genRes = nullptr; g_genData.clear(); g_genData.shrink_to_fit(); g_set.gen.clear(); g_set.genGroup.clear(); g_set.genFace.clear(); g_set.cut = 0; }
// The finished font is kept next to the settings, so the next start loads it like any font file.
static void saveGenFont() {
    if (g_genData.empty() || g_ini.empty()) return;
    HANDLE f = CreateFileW(genFile().c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr); if (f == INVALID_HANDLE_VALUE) return;
    DWORD w; WriteFile(f, g_genData.data(), (DWORD)g_genData.size(), &w, nullptr); CloseHandle(f);
    g_genData.clear(); g_genData.shrink_to_fit();
}
static void loadGenFont() {
    if (g_set.genFace.empty()) return;
    std::vector<uint8_t> b; HANDLE f = CreateFileW(genFile().c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (f != INVALID_HANDLE_VALUE) { DWORD n = GetFileSize(f, nullptr), r = 0; if (n < (16u << 20)) { b.resize(n); if (!ReadFile(f, b.data(), n, &r, nullptr) || r != n) b.clear(); } CloseHandle(f); }
    g_genRes = addFontBytes(b); if (!g_genRes) dropGen();
}

// ---------------------------------------------------------------- pixel fonts
// How many pixels make up the font's em square, or 0 if its letters aren't built from square pixels. Such a font is
// only shown at whole multiples of that size, without smoothing, so every pixel of it stays a crisp square.
static int pixelCells(const wchar_t* face) {
    HDC dc = CreateCompatibleDC(nullptr); int res = 0;
    HFONT f = CreateFontW(-100, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_ONLY_PRECIS, 0, ANTIALIASED_QUALITY, 0, face); HGDIOBJ o = SelectObject(dc, f);
    UINT sz = GetOutlineTextMetricsW(dc, 0, nullptr); std::vector<char> om(std::max<size_t>(sz, sizeof(OUTLINETEXTMETRICW)));
    if (sz && GetOutlineTextMetricsW(dc, sz, (OUTLINETEXTMETRICW*)om.data())) {
        int em = (int)((OUTLINETEXTMETRICW*)om.data())->otmEMSquare; if (em < 16 || em > 16384) em = 1000;
        HFONT g = CreateFontW(-em, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_ONLY_PRECIS, 0, ANTIALIASED_QUALITY, 0, face); SelectObject(dc, g);
        std::vector<int> X, Y; bool curves = false; MAT2 id = {}; id.eM11.value = id.eM22.value = 1;
        for (const wchar_t* c = L"AEHMRSagest0258"; *c && !curves; c++) {
            GLYPHMETRICS gm; DWORD n = GetGlyphOutlineW(dc, *c, GGO_NATIVE | GGO_UNHINTED, &gm, 0, nullptr, &id); if (n == GDI_ERROR || !n) continue;
            std::vector<char> b(n); GetGlyphOutlineW(dc, *c, GGO_NATIVE | GGO_UNHINTED, &gm, n, b.data(), &id); int fx = 0; bool have = false;
            for (DWORD i = 0; i + sizeof(TTPOLYGONHEADER) <= n;) {
                TTPOLYGONHEADER* h = (TTPOLYGONHEADER*)&b[i]; DWORD e = i + h->cb, k = i + sizeof(TTPOLYGONHEADER); if (!h->cb) break;
                if (!have) { fx = h->pfxStart.x.value; have = true; }
                X.push_back(h->pfxStart.x.value - fx); Y.push_back(h->pfxStart.y.value);
                while (k < e) { TTPOLYCURVE* q = (TTPOLYCURVE*)&b[k]; if (q->wType != TT_PRIM_LINE) curves = true; for (int j = 0; j < q->cpfx; j++) { X.push_back(q->apfx[j].x.value - fx); Y.push_back(q->apfx[j].y.value); } k += sizeof(TTPOLYCURVE) + (q->cpfx - 1) * sizeof(POINTFX); }
                i = e;
            }
        }
        if (!curves && X.size() > 60) for (int c = 6; c <= 40 && !res; c++) {
            bool ok = true; double k = (double)c / em, tol = 0.02 + 1.2 * k;      // the last part: coordinates are whole numbers
            auto off = [&](int v) { double q = v * k; return fabs(q - floor(q + 0.5)) > tol; };
            for (int v : X) if (off(v)) { ok = false; break; }
            if (ok) for (int v : Y) if (off(v)) { ok = false; break; }
            if (ok) res = c;
        }
        SelectObject(dc, o); DeleteObject(g);
    }
    SelectObject(dc, o); DeleteObject(f); DeleteDC(dc); return res;
}
// how far these letters reach above (top) and below (bottom, negative) the line they stand on; false if the font has none of them
static bool extent(HDC dc, const wchar_t* chars, int& top, int& bottom) {
    bool any = false; MAT2 id = {}; id.eM11.value = id.eM22.value = 1; int n = (int)wcslen(chars); WORD gi[32]; if (n > 32 || GetGlyphIndicesW(dc, chars, n, gi, GGI_MARK_NONEXISTING_GLYPHS) == GDI_ERROR) return false;
    for (int i = 0; i < n; i++) {
        GLYPHMETRICS gm; if (gi[i] == 0xFFFF || GetGlyphOutlineW(dc, chars[i], GGO_METRICS, &gm, 0, nullptr, &id) == GDI_ERROR) continue;
        int t = gm.gmptGlyphOrigin.y, b = t - (int)gm.gmBlackBoxY; if (!any) { top = t; bottom = b; any = true; } else { top = std::max(top, t); bottom = std::min(bottom, b); }
    }
    return any;
}
static int snapPx(int px, int cells) { return cells ? std::max(1, (px + cells / 2) / cells) * cells : px; }

// ---------------------------------------------------------------- letter widths
static std::vector<short> g_adv[256];             // per 256 characters: pixels wide, or -1 when the font doesn't have it
static HDC g_measDC = nullptr;
static void fillAdv(int page) {
    std::vector<short>& v = g_adv[page]; v.assign(256, -1);
    if (!g_measDC) g_measDC = CreateCompatibleDC(nullptr);
    HGDIOBJ o = SelectObject(g_measDC, g_font); wchar_t c[256]; WORD gi[256]; INT w[256];
    for (int i = 0; i < 256; i++) c[i] = (wchar_t)(page * 256 + i);
    if (GetGlyphIndicesW(g_measDC, c, 256, gi, GGI_MARK_NONEXISTING_GLYPHS) != GDI_ERROR && GetCharWidth32W(g_measDC, page * 256, page * 256 + 255, w))
        for (int i = 0; i < 256; i++) if (gi[i] != 0xFFFF && w[i] >= 0 && w[i] < 30000) v[i] = (short)w[i];
    SelectObject(g_measDC, o);
}
static void clearAdv() { for (auto& p : g_adv) if (!p.empty()) { p.clear(); p.shrink_to_fit(); } }
