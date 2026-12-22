// Generates every set: 26 consoles and 6 PCs x (16 tilesets + 16 fonts + 16 palettes + 16 sounds + 16 instruments), previews, a manifest for index.html,
// and then checks its own output.
#include "common.h"
#include "tiles.h"
#include "font.h"
#include "audio.h"
#include "edits.h"
#include <psapi.h>
#include <exception>

struct Item { string name, file; };
static vector<Item> tset[NCON], fset[NCON], sset[NCON], iset[NCON];
static int fpx[NCON][16];
static Img scenes[NCON][16];

static Img half(const Img& a) {
    Img b(a.w / 2, a.h / 2); for (int y = 0; y < b.h; y++) for (int x = 0; x < b.w; x++) { C3 c{ 0,0,0 }; for (int k = 0; k < 4; k++) c = c + unpack(a.get(x * 2 + (k & 1), y * 2 + k / 2)); b.at(x, y) = pack(c * .25f); } return b;
}

// ---- drawing with the finished TTF files through Windows itself, which also proves they load
struct Canvas {
    HDC dc; HBITMAP bm; u32* px; int w, h;
    Canvas(int W, int H, u32 bg) : w(W), h(H) { BITMAPINFO bi = {}; bi.bmiHeader = { sizeof(BITMAPINFOHEADER), W, -H, 1, 32, BI_RGB }; dc = CreateCompatibleDC(0); bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, (void**)&px, 0, 0); SelectObject(dc, bm); SetBkMode(dc, TRANSPARENT); for (int i = 0; i < W * H; i++) px[i] = bg; }
    ~Canvas() { DeleteDC(dc); DeleteObject(bm); }
    bool text(const string& face, int size, int x, int y, const string& s, u32 col, bool aa, int* wd = 0) {
        HFONT f = CreateFontA(-size, 0, 0, 0, 400, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_ONLY_PRECIS, 0, aa ? ANTIALIASED_QUALITY : NONANTIALIASED_QUALITY, 0, face.c_str()); HGDIOBJ o = SelectObject(dc, f); char got[128] = {}; GetTextFaceA(dc, 128, got);
        SetTextColor(dc, RGB((col >> 16) & 255, (col >> 8) & 255, col & 255)); TextOutA(dc, x, y, s.c_str(), (int)s.size()); SIZE z; GetTextExtentPoint32A(dc, s.c_str(), (int)s.size(), &z); if (wd) *wd = z.cx; GdiFlush(); SelectObject(dc, o); DeleteObject(f); return face.substr(0, 31) == got;
    }
    void put(const Img& s, int dx, int dy, int k) { for (int y = 0; y < s.h * k; y++) for (int x = 0; x < s.w * k; x++) if (dx + x >= 0 && dy + y >= 0 && dx + x < w && dy + y < h) px[(dy + y) * w + dx + x] = s.get(x / k, y / k); }
    void rect(int x0, int y0, int x1, int y1, u32 c) { for (int y = std::max(0, y0); y < std::min(h, y1); y++) for (int x = std::max(0, x0); x < std::min(w, x1); x++) px[y * w + x] = c; }
    void save(const string& p) { Img i(w, h); for (int k = 0; k < w * h; k++) i.p[k] = px[k] | 0xFF000000; savePNG(p, i); }
};

static string js(const string& s) { string r = "\""; for (char c : s) { if (c == '"' || c == '\\') r += '\\'; r += c; } return r + "\""; }

// a crash says what and where, instead of ending without a word
static void memLine() { PROCESS_MEMORY_COUNTERS p = { sizeof(p) }; K32GetProcessMemoryInfo(GetCurrentProcess(), &p, sizeof(p)); MEMORYSTATUSEX m = { sizeof(m) }; GlobalMemoryStatusEx(&m); printf("memory: %.1f GB at most in use here, %.1f GB still free on this PC\n", p.PeakPagefileUsage / 1e9, m.ullAvailPageFile / 1e9); }
static LONG WINAPI onCrash(EXCEPTION_POINTERS* e) { printf("CRASH: code %08lx at setgen.exe+%llx\n", e->ExceptionRecord->ExceptionCode, (unsigned long long)((char*)e->ExceptionRecord->ExceptionAddress - (char*)GetModuleHandleA(0))); memLine(); TerminateProcess(GetCurrentProcess(), 3); return 0; }
static void onTerminate() { try { auto p = std::current_exception(); if (p) std::rethrow_exception(p); printf("CRASH: terminated\n"); } catch (const std::exception& x) { printf("CRASH: %s\n", x.what()); } catch (...) { printf("CRASH: unknown exception\n"); } memLine(); TerminateProcess(GetCurrentProcess(), 4); }

int main(int argc, char** argv) {
    setvbuf(stdout, 0, _IONBF, 0); SetUnhandledExceptionFilter(onCrash); std::set_terminate(onTerminate); DWORD t0 = GetTickCount(); string only = argc > 1 ? argv[1] : ""; auto want = [&](const char* k) { return only.empty() || only == k; };
    int ne = applyEditsFile("edits.txt"); if (ne) printf("edits.txt: %d changes\n", ne);
    // a rule broken by a hand edit is worth a warning, the same thing in a built-in set is a bug
    auto strict = [](bool edited, const string& s) { if (edited) { std::lock_guard<std::mutex> l(g_logm); printf("note, in an edited item: %s\n", s.c_str()); } else fail(s); };
    for (int c = 0; c < NCON; c++) { for (const char* d : { "tilesets/scenes", "fonts", "palettes", "sfx", "instruments" }) mkdirs(string(CON_DIR[c]) + "/" + d); tset[c].resize(16); fset[c].resize(16); sset[c].resize(16); iset[c].resize(16); }
    std::set<string> names; for (int c = 0; c < NCON; c++) for (int i = 0; i < 16; i++) { string n = getFont(c, i).name; if (!names.insert(n).second) strict(true, "two fonts called " + n); if (n.size() > 31) fail("font name too long " + n); }

    // tilesets
    pfor(NCON * 16, [&](int j) {
        int c = j / 16, i = j % 16; Theme th = getTheme(c, i); string b = num2(i + 1) + "_" + slug(th.name), d = string(CON_DIR[c]) + "/tilesets/"; tset[c][i] = { th.name, b };
        if (!want("tiles")) return;
        if (is2D(c)) {
            bool ed = isEdited(K_TILE, c, i); Img s = tileset2D(th); applyPaint(s, IT[K_TILE][c][i].paint); savePNG(d + b + ".png", s); scenes[c][i] = scene2D(th, s, IT[K_LEVEL][c][0].rec); savePNG(d + "scenes/" + b + ".png", scenes[c][i]);
            std::set<u32> cols; int blank = 0; for (int y = 0; y < 12; y++) for (int x = 0; x < 16; x++) { std::set<u32> tc; for (int k = 0; k < 256; k++) { u32 p = s.get(x * 16 + k % 16, y * 16 + k / 16); if (p >> 24) { tc.insert(p); cols.insert(p); } } if (tc.empty()) blank++; if ((c == NES || mono4(c)) && tc.size() > 4) strict(ed, "too many colours in a tile: " + b); } if (blank) strict(ed, b + " has empty tiles"); if ((mono4(c) || c == PCC) && cols.size() > 4) strict(ed, "more than 4 colors: " + b); if (c == PCE && cols.size() > 16) strict(ed, "more than 16 colors: " + b); if (c == PCV && cols.size() > 256) strict(ed, "more than 256 colors: " + b);
            if (c >= PCC && c <= PCV) { std::set<u32> all(cols); for (u32 p : scenes[c][i].p) all.insert(p); if (all.size() > (c == PCC ? 4u : c == PCE ? 16u : 256u)) strict(ed, "too many colors on screen: " + b + " " + std::to_string(all.size())); }
            if (!mono4(c)) for (u32 p : cols) if (palSnap(c, p & 0xffffff) != (p & 0xffffff)) { strict(ed, "a color the console does not have: " + b); break; }
            if (c == A26) { bool wide = true, line = true; for (int y = 0; y < 192; y++) for (int x = 0; x < 256; x += 16) { u32 one = 0; for (int k = 0; k < 16; k++) { u32 p = s.get(x + k, y); if (p != s.get(x + (k ^ 1), y)) wide = false; if (p >> 24 && p != 0xFF000000) { if (one && one != p) line = false; one = p; } } } if (!wide) strict(ed, "single-width pixels: " + b); if (!line) strict(ed, "two colors on one line of a tile: " + b); }
        } else {
            TexSet s = tileset3D(th); applyPaint(s.albedo, IT[K_TILE][c][i].paint); savePNG(d + b + ".png", s.albedo); if (hasMaps(c)) { savePNG(d + b + "_normal.png", s.normal); savePNG(d + b + map2(c) + ".png", s.gloss); }
            Img sc = scene3D(th, s); if (c == PCD) { std::set<u32> all(sc.p.begin(), sc.p.end()); for (u32 p : s.albedo.p) if (p >> 24) all.insert(p); if (all.size() > 256) strict(isEdited(K_TILE, c, i), "more than 256 colors: " + b); } if (sc.w > 400) sc = half(sc); scenes[c][i] = sc; savePNG(d + "scenes/" + b + ".png", sc);
            if (clut16(c)) for (int t = 0; t < 32; t++) { std::set<u32> tc; for (int y = 0; y < s.size; y++) for (int x = 0; x < s.size; x++) { u32 p = s.albedo.get((t % 8) * s.size + x, (t / 8) * s.size + y); if (p >> 24) tc.insert(p); } if (tc.size() > 16) strict(isEdited(K_TILE, c, i), "more than 16 colours in a texture: " + b); }
        } });
    memLine();
    // palettes: right size, no repeats
    if (want("tiles")) { std::set<string> pn; for (int c = 0; c < NCON; c++) for (int i = 0; i < 16; i++) { const ItemState& st = IT[K_PAL][c][i]; bool ed = isEdited(K_PAL, c, i); emitPal("", c, i, st); auto p = palColors(st.rec); std::set<u32> u(p.begin(), p.end()); string b = string(CON_DIR[c]) + " palette " + itemName(st); if ((int)p.size() != palMax(c)) strict(ed, b + " has " + std::to_string(p.size()) + " colors"); if (u.size() != p.size()) strict(ed, b + " repeats a color"); if (!pn.insert(string(CON_DIR[c]) + itemName(st)).second) strict(ed, b + " appears twice"); } }
    printf("tilesets %.1fs\n", (GetTickCount() - t0) / 1000.f);

    // fonts
    pfor(NCON * 16, [&](int j) { int c = j / 16, i = j % 16; string n = getFont(c, i).name, b = num2(i + 1) + "_" + slug(n); fset[c][i] = { n, b }; if (want("fonts")) { FontOut o = buildFont(c, i, string(CON_DIR[c]) + "/fonts/" + b); fpx[c][i] = o.nativePx; } });
    printf("fonts %.1fs\n", (GetTickCount() - t0) / 1000.f);

    // sound
    vector<SndStat> st(NCON * 16); vector<SndStat> sg(NCON);
    pfor(NCON * 16, [&](int j) { int c = j / 16, i = j % 16; auto p = split(SFX[c][i], '|'); string b = num2(i + 1) + "_" + slug(p[0]); sset[c][i] = { p[0], b }; if (!want("audio")) return; Snd r, l = renderShot(c, p[1], i + 1, conStereo(c) ? &r : 0); saveWav(string(CON_DIR[c]) + "/sfx/" + b + ".wav", l, conStereo(c) ? &r : 0, conRate(c)); st[j] = stat(p[0], l, conRate(c)); if (st[j].rms < .02f || st[j].dur < .02f || st[j].peak < .5f) strict(isEdited(K_SFX, c, i), "weak sound " + b); });
    vector<vector<vector<Sample>>> bank(NCON, vector<vector<Sample>>(16));
    pfor(NCON * 16, [&](int j) { int c = j / 16, i = j % 16; string n = split(INSTR[c][i], '|')[0], b = num2(i + 1) + "_" + slug(n); iset[c][i] = { n, b }; if (!want("audio")) return; if (isDrum(i)) bank[c][i].push_back(renderNote(c, i, 60, true)); else for (int m : { 45, 60, 75 }) bank[c][i].push_back(renderNote(c, i, m, true)); auto& s = bank[c][i][isDrum(i) ? 0 : 1]; Snd w = s.x; trimEnd(w, 0); if (s.loop) { size_t f = (size_t)(conRate(c) * .12f); for (size_t k = 0; k < f && k < w.size(); k++) w[w.size() - 1 - k] *= (float)k / f; } saveWav(string(CON_DIR[c]) + "/instruments/" + b + ".wav", w, 0, conRate(c)); for (auto& z : bank[c][i]) if (!isDrum(i) && c != A26 && !strstr(INSTR[c][i], "arp=")) { float ct = tuning(z.x, z.root, (float)conRate(c)); if (fabsf(ct) > 25) { std::lock_guard<std::mutex> l(g_logm); printf("tuning: %s %s note %d is %.0f cents off%s\n", CON_DIR[c], n.c_str(), z.root, ct, ct == 999 ? " (no clear pitch)" : ""); } } auto q = stat(n, s.x, conRate(c)); if (q.rms < .015f) strict(isEdited(K_INST, c, i), "weak instrument " + b); if (s.loop) { float a = s.x[s.loopB - 1], z = s.x[s.loopA]; if (fabsf(a - z) > .75f && !strstr(INSTR[c][i], "pu ") && !strstr(INSTR[c][i], "sa ")) strict(isEdited(K_INST, c, i), "loop clicks " + b); } });
    if (want("audio")) {
        pfor(NCON, [&](int c) { saveSF2(string(CON_DIR[c]) + "/instruments/" + CON_DIR[c] + ".sf2", c, bank[c]); renderSong(c, string(CON_DIR[c]) + "/demo.wav", sg[c]); });
        Snd all; for (int c = 0; c < NCON; c++) {                    // a taste of every console in one file
            auto w = readFile(string(CON_DIR[c]) + "/demo.wav"); if (w.size() < 100) { fail("no demo"); continue; } int chn = w[22], sr = conRate(c); const short* d = (const short*)&w[44]; size_t n = (w.size() - 44) / 2 / chn; float bpm = (float)atof(SONGS[c]); size_t start = (size_t)(4 * 4 * 60 / bpm * sr); float len = std::min(3.7f, 4 * 4 * 60 / bpm);
            size_t N = (size_t)(len * 32000); for (size_t i = 0; i < N; i++) { float p = start + (float)i * sr / 32000; size_t k = (size_t)p; if (k + 1 >= n) break; auto g = [&](size_t q) { float v = 0; for (int h = 0; h < chn; h++) v += d[q * chn + h]; return v / chn / 32768; }; float v = mixf(g(k), g(k + 1), p - k), f = std::min(1.f, std::min(i / 500.f, (N - i) / 6000.f)); all.push_back(v * f); } }
        mkdirs("previews"); saveWav("previews/all_consoles_32k.wav", all, 0, 32000);
    }
    printf("sound %.1fs\n", (GetTickCount() - t0) / 1000.f);

    // previews, drawn with the TTFs that were just written
    mkdirs("previews"); static vector<vector<u8>> keep; for (int c = 0; c < NCON; c++) for (int i = 0; i < 16; i++) { keep.push_back(readFile(string(CON_DIR[c]) + "/fonts/" + fset[c][i].file + ".ttf")); DWORD n = 0; if (keep.back().empty() || !AddFontMemResourceEx(keep.back().data(), (DWORD)keep.back().size(), 0, &n) || !n) fail("Windows will not load " + fset[c][i].file); }
    const string LBL = getFont(PS3, 1).name;
    for (int c = 0; c < NCON; c++) {
        if (want("fonts")) { Canvas k(1680, 16 + 8 * 150, 0xFF14161c); for (int i = 0; i < 16; i++) { int x = 16 + (i / 8) * 832, y = 12 + (i % 8) * 150; FontSpec f = getFont(c, i); k.rect(x, y, x + 816, y + 142, 0xFF1e222b); int a = f.pixel ? fpx[c][i] * std::max(2, 44 / fpx[c][i]) : 46, b = f.pixel ? fpx[c][i] * std::max(1, 24 / fpx[c][i]) : 24; u32 col = mono4(c) ? shades(c)[3] : pack(luma(f.c1) >= .4f || (f.c1.r > .6f && luma(f.c1) > .2f) ? f.c1 : luma(f.co) > .4f ? f.co : mix3(f.c1, { 1,1,1 }, .3f)); if (!k.text(f.name, a, x + 12, y + 6, f.name, col, !f.pixel)) fail("Windows swapped the font for " + f.name); k.text(f.name, b, x + 12, y + 66, "ABCDEFGHIJKLM NOPQRSTUVWXYZ 0123456789", 0xe8ecf0, !f.pixel); k.text(f.name, b, x + 12, y + 102, "abcdefghijklm nopqrstuvwxyz .,:;!?()&@#$%*+-=/", 0xa8b0bc, !f.pixel); } k.rect(832, 0, 848, k.h, 0xFF14161c); k.rect(1664, 0, 1680, k.h, 0xFF14161c); k.save(string("previews/") + CON_DIR[c] + "_fonts.png"); }
        if (want("tiles")) { int sw = scenes[c][0].w, sh = scenes[c][0].h, z = is2D(c) ? (sw < 200 ? 2 : 1) : 1; if (c == PS3) z = 1; int cw = sw * z + 12, ch = sh * z + 36; Canvas k(cw * 4 + 12, ch * 4 + 12, 0xFF14161c); for (int i = 0; i < 16; i++) { int x = 12 + (i % 4) * cw, y = 12 + (i / 4) * ch; k.put(scenes[c][i], x, y, z); k.text(LBL, 18, x, y + sh * z + 3, tset[c][i].name, 0xe8ecf0, true); } k.save(string("previews/") + CON_DIR[c] + "_tilesets.png");
            int sh2 = 32, ch2 = sh * z + sh2 + 42; Canvas q(cw * 4 + 12, ch2 * 4 + 12, 0xFF14161c); for (int i = 0; i < 16; i++) { int x = 12 + (i % 4) * cw, y = 12 + (i / 4) * ch2, w = sw * z; auto p = palColors(IT[K_PAL][c][i].rec); int n = (int)p.size(); q.put(recolor(scenes[c][i], p, c), x, y, z); for (int j = 0; j < n; j++) q.rect(x + w * j / n, y + sh * z + 4, x + w * (j + 1) / n, y + sh * z + 4 + sh2, 0xFF000000 | p[j]); q.text(LBL, 18, x, y + sh * z + sh2 + 7, itemName(IT[K_PAL][c][i]), 0xe8ecf0, true); } q.save(string("previews/") + CON_DIR[c] + "_palettes.png"); }   // each palette on one of that console's own scenes
    }
    if (only.empty()) {                                                      // one picture for the whole thing
        const int across = 8; Canvas k(across * 400 + 20, (NCON + across - 1) / across * 372 + 20, 0xFF101218); static const int pick[NCON] = { 0,0,2,3,9,1,0,12,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0 };
        for (int c = 0; c < NCON; c++) { int x = 20 + (c % across) * 400, y = 20 + (c / across) * 372; const Img& s = scenes[c][pick[c]]; float z = std::max(380.f / s.w, 300.f / s.h); Img t(380, 300); for (int b = 0; b < 300; b++) for (int a = 0; a < 380; a++) t.at(a, b) = s.get(std::min(s.w - 1, (int)((a + (s.w * z - 380) / 2) / z)), std::min(s.h - 1, (int)((b + (s.h * z - 300)) / z))); k.put(t, x, y, 1); FontSpec f = getFont(c, 0); int sz = f.pixel ? fpx[c][0] * 3 : 34; k.text(f.name, sz, x, y + 306, CON_NAME[c], mono4(c) ? shades(c)[3] : pack(luma(f.c1) < .35f ? f.co : f.c1), !f.pixel); }
        k.save("previews/overview.png");
        string m = manifestText(IT); writeFile("manifest.js", m.data(), m.size());
        // the tile order, for engines: which neighbours each terrain tile expects
        string j = "{\n \"sheet2d\":{\"tile\":16,\"columns\":16,\"rows\":12,\n  \"neighbour_bits\":{\"N\":1,\"NE\":2,\"E\":4,\"SE\":8,\"S\":16,\"SW\":32,\"W\":64,\"NW\":128},\n  \"terrain_masks\":["; for (int v : blobMasks()) j += std::to_string(v) + ","; j.pop_back(); j += "],\n  \"ground_first_tile\":0,\"structure_first_tile\":48,\"plain_variant_offset\":47},\n \"sheet3d\":{\"columns\":8,\"rows\":4,\"textures\":["; for (auto t : TEX_NAMES) j += js(t) + ","; j.pop_back(); j += "]}\n}\n"; writeFile("tile_layout.json", j.data(), j.size());
    }
    unsigned long long total = 0, big = 0; int files = 0; for (int c = 0; c < NCON; c++) { unsigned long long ct = 0; int n[5] = {}; const char* pat[5] = { "/tilesets/*.png","/fonts/*.ttf","/sfx/*.wav","/instruments/*.wav","/palettes/*.gpl" }; const char* sub[6] = { "/tilesets/","/tilesets/scenes/","/fonts/","/sfx/","/instruments/","/palettes/" }; WIN32_FIND_DATAA fd; for (int k = 0; k < 5; k++) { HANDLE h = FindFirstFileA((string(CON_DIR[c]) + pat[k]).c_str(), &fd); if (h != INVALID_HANDLE_VALUE) { do n[k]++; while (FindNextFileA(h, &fd)); FindClose(h); } } for (auto s : sub) { HANDLE h = FindFirstFileA((string(CON_DIR[c]) + s + "*").c_str(), &fd); if (h != INVALID_HANDLE_VALUE) { do if (!(fd.dwFileAttributes & 16)) { ct += fd.nFileSizeLow; big = std::max<unsigned long long>(big, fd.nFileSizeLow); files++; } while (FindNextFileA(h, &fd)); FindClose(h); } }
        printf("%-10s tilesets %d fonts %d sounds %d instruments %d palettes %d  %.1f MB\n", CON_DIR[c], hasMaps(c) ? n[0] / 3 : n[0], n[1], n[2], n[3], n[4], ct / 1e6); if (only.empty() && ((hasMaps(c) ? n[0] / 3 : n[0]) != 16 || n[1] != 16 || n[2] != 16 || n[3] != 16 || n[4] != 16)) fail(string("wrong count in ") + CON_DIR[c]); total += ct; }
    printf("%d files, %.1f MB, largest %.1f MB, %.1fs, %d errors\n", files, total / 1e6, big / 1e6, (GetTickCount() - t0) / 1000.f, (int)g_errors);
    return g_errors ? 1 : 0;
}
