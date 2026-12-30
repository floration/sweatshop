// bakefonts.cpp - writes src\fonts.inc: the outlines of the typefaces the UI themes are set in, so the game needs no font file and
// no font installed. A developer tool: build.bat compiles and runs it when obj\fonts exists. The result is committed.
// Every face here may be shipped: see the list in README.txt.
#define NOMINMAX
#include <windows.h>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <string>
#include <vector>
#pragma comment(lib, "gdi32.lib")

static const int EM = 1000;
static std::wstring nameIn(const wchar_t* path) {   // the family name inside a font file
    FILE* f = _wfopen(path, L"rb"); if (!f) return L""; fseek(f, 0, SEEK_END); long n = ftell(f); rewind(f); std::vector<BYTE> d(n); fread(d.data(), 1, n, f); fclose(f);
    auto u2 = [&](size_t o) { return o + 1 < d.size() ? d[o] * 256 + d[o + 1] : 0; }; auto u4 = [&](size_t o) { return (unsigned)u2(o) << 16 | u2(o + 2); };
    for (int i = 0; i < u2(4); i++) { size_t e = 12 + i * 16; if (!memcmp(&d[e], "name", 4)) { size_t t = u4(e + 8); int c = u2(t + 2), so = u2(t + 4); for (int k = 0; k < c; k++) { size_t r = t + 6 + k * 12; if (u2(r) == 3 && u2(r + 6) == 1) { std::wstring s; for (int j = 0; j < u2(r + 8); j += 2) s += (wchar_t)u2(t + so + u2(r + 10) + j); return s; } } } }
    return L"";
}
struct Face { const char* id; const wchar_t* name; const wchar_t* file; int weight; bool it; };
static const Face FACES[] = {
    { "Glamorous", 0, L"..\\duel\\assets\\glamorous.otf", 400, false }, { "Linux Libertine Display", L"Linux Libertine Display G", 0, 400, false }, { "Linux Libertine", L"Linux Libertine G", 0, 400, false }, { "Linux Libertine Italic", L"Linux Libertine G", 0, 400, true },
    { "Linux Biolinum", L"Linux Biolinum G", 0, 400, false }, { "Amiri", L"Amiri", 0, 400, false }, { "Amiri Italic", L"Amiri", 0, 400, true }, { "Gentium Italic", L"Gentium Basic", 0, 400, true }, { "Gentium", L"Gentium Basic", 0, 400, false },
    { "Park Lane", 0, L"..\\carland\\fonts\\parklane.ttf", 400, false }, { "Chopin Light", 0, L"..\\ggcanvas\\assets\\Chopin-Light.ttf", 400, false }, { "Rubik", L"Rubik", 0, 400, false }, { "Rubik Bold", L"Rubik", 0, 700, false } };
static wchar_t charOf(int c) { return c == '^' ? 0x00B0 : c == 127 ? 0x00C9 : (wchar_t)c; }   // the game writes ^ for degrees, and 127 for the E of Ecrin

int main() {
    HDC dc = CreateCompatibleDC(0); FILE* o = fopen("src\\fonts.inc", "w"); if (!o) { printf("cannot write src\\fonts.inc\n"); return 1; } int bad = 0;
    fprintf(o, "// Written by tools\\bakefonts.cpp. Do not edit. Outlines in thousandths of the type size, y down from the baseline, each point as the step from the one before.\n");
    std::vector<int> D, K; struct G { int at, adv; }; std::vector<G> gs; std::vector<int> cap, low, k0; const int NF = sizeof FACES / sizeof FACES[0];
    for (const Face& f : FACES) {
        std::wstring name = f.name ? f.name : L""; if (f.file) { if (!AddFontResourceExW(f.file, FR_PRIVATE, 0)) { printf("font file missing: %ls\n", f.file); bad++; } name = nameIn(f.file); }
        HFONT h = CreateFontW(-EM, 0, 0, 0, f.weight, f.it, 0, 0, DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, 0, ANTIALIASED_QUALITY, 0, name.c_str()); SelectObject(dc, h); wchar_t got[64]; GetTextFaceW(dc, 64, got); if (_wcsicmp(got, name.c_str())) { printf("typeface %ls came back as %ls\n", name.c_str(), got); bad++; }
        SetBkMode(dc, TRANSPARENT); SetTextAlign(dc, TA_BASELINE | TA_LEFT); int miss = 0, top[128] = {}; const size_t d0 = D.size();
        for (int c = 32; c < 128; c++) {
            wchar_t w = charOf(c); WORD gi = 0; GetGlyphIndicesW(dc, &w, 1, &gi, GGI_MARK_NONEXISTING_GLYPHS); if (gi == 0xffff) { gs.push_back({ -1, 0 }); miss++; continue; }
            int adv = 0; GetCharWidth32W(dc, w, w, &adv); BeginPath(dc); TextOutW(dc, 0, 0, &w, 1); EndPath(dc); int n = GetPath(dc, 0, 0, 0); std::vector<POINT> P(n > 0 ? n : 1); std::vector<BYTE> T(n > 0 ? n : 1); if (n > 0) GetPath(dc, P.data(), T.data(), n); else n = 0;
            gs.push_back({ (int)D.size(), adv }); int nc = 0; for (int i = 0; i < n; i++) nc += (T[i] & ~PT_CLOSEFIGURE) == PT_MOVETO; D.push_back(nc); int px = 0, py = 0; size_t cnt = 0;
            for (int i = 0; i < n; i++) { const int t = T[i] & ~PT_CLOSEFIGURE; top[c] = P[i].y < top[c] ? P[i].y : top[c]; auto step = [&](int k, int bit) { D.push_back((int)(P[k].x - px) * 2 + bit); D.push_back(P[k].y - py); px = P[k].x; py = P[k].y; }; if (t == PT_MOVETO) { cnt = D.size(); D.push_back(0); step(i, 0); } else if (t == PT_LINETO) { step(i, 0); D[cnt]++; } else if (t == PT_BEZIERTO && i + 2 < n) { step(i, 1); step(i + 1, 1); step(i + 2, 1); D[cnt]++; i += 2; } }
        }
        cap.push_back(-top['H']); low.push_back(-top['x']); k0.push_back((int)K.size() / 3); DWORD kn = GetKerningPairsW(dc, 0, 0); std::vector<KERNINGPAIR> kp(kn + 1); GetKerningPairsW(dc, kn, kp.data()); int used = 0;
        for (DWORD i = 0; i < kn; i++) if (kp[i].wFirst > 32 && kp[i].wFirst < 127 && kp[i].wSecond > 32 && kp[i].wSecond < 127 && abs(kp[i].iKernAmount) > 7) { K.push_back(kp[i].wFirst); K.push_back(kp[i].wSecond); K.push_back(kp[i].iKernAmount); used++; }
        printf("%-24s capitals %d, small letters %d, %d missing, %d kerning pairs, %d numbers\n", f.id, cap.back(), low.back(), miss, used, (int)(D.size() - d0)); if (cap.back() < 300) bad++;
    }
    k0.push_back((int)K.size() / 3); auto list = [&](const char* type, const char* name, const std::vector<int>& v) { fprintf(o, "static const %s %s[] = {", type, name); int col = 0; for (size_t i = 0; i < v.size(); i++) { if (col > 180) { fprintf(o, "\n"); col = 0; } col += fprintf(o, "%d,", v[i]); } fprintf(o, "0 };\n"); };
    fprintf(o, "enum { FACE_N = %d };\nstatic const char* const FACE_NAME[] = {", NF); for (const Face& f : FACES) fprintf(o, " \"%s\",", f.id); fprintf(o, " 0 };\n"); list("short", "FACE_CAP", cap); list("short", "FACE_LOW", low); list("int", "FACE_K0", k0); list("short", "FACE_KERN", K); std::vector<int> a, b; for (auto& g : gs) { a.push_back(g.at); b.push_back(g.adv); } list("int", "FACE_AT", a); list("short", "FACE_ADV", b); list("short", "FACE_D", D); fclose(o); return bad ? 1 : 0;
}
