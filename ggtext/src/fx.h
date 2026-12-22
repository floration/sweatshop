// fx.h - part of main.cpp: the effects imported from the other projects.
//   text effects    fonts/       every word on the page is drawn by one of its 196 animated shaders
//   paints          ggpaint/     the letters are filled with one of its shader paints
//   screen looks    the games    what they do to their finished picture, done to the page (looks.glsl)
//   picture effects funt/        one-off picture manglers, applied while you aren't typing (funt.cpp)
// They only change what the window shows, never the file. The first three run on the graphics card through OpenGL 3.3,
// loaded when the first effect is picked and given back when effects are turned off. With effects off none of this runs.
#pragma once
#include <map>
#include "funt.h"

struct Pic {                                      // a bitmap in memory that GDI can draw on
    HDC dc; HBITMAP bmp; HGDIOBJ old; uint32_t* px = nullptr; int w, h;
    Pic(int W, int H) : w(W), h(H) { BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = W; bi.bmiHeader.biHeight = -H; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; dc = CreateCompatibleDC(nullptr); bmp = CreateDIBSection(dc, &bi, 0, (void**)&px, nullptr, 0); old = SelectObject(dc, bmp); }
    ~Pic() { SelectObject(dc, old); DeleteObject(bmp); DeleteDC(dc); }
    Pic(const Pic&) = delete; Pic& operator=(const Pic&) = delete;
};
static void fitPic(Pic*& p, int w, int h) { if (p && p->w == w && p->h == h) return; delete p; p = new Pic(w, h); }
static double fxClock() { static LARGE_INTEGER f = {}, z; LARGE_INTEGER c; QueryPerformanceCounter(&c); if (!f.QuadPart) { QueryPerformanceFrequency(&f); z = c; } return (double)(c.QuadPart - z.QuadPart) / (double)f.QuadPart; }

// ---------------------------------------------------------------- OpenGL, just the parts used here
#define GLFUNCS(X) \
    X(void, glEnable, (unsigned)) X(void, glDisable, (unsigned)) X(void, glBlendFunc, (unsigned, unsigned)) X(void, glViewport, (int, int, int, int)) X(void, glScissor, (int, int, int, int)) \
    X(void, glGenTextures, (int, unsigned*)) X(void, glDeleteTextures, (int, const unsigned*)) X(void, glBindTexture, (unsigned, unsigned)) X(void, glTexParameteri, (unsigned, unsigned, int)) \
    X(void, glTexImage2D, (unsigned, int, int, int, int, int, unsigned, unsigned, const void*)) X(void, glTexSubImage2D, (unsigned, int, int, int, int, int, unsigned, unsigned, const void*)) \
    X(void, glReadPixels, (int, int, int, int, unsigned, unsigned, void*)) X(void, glDrawArrays, (unsigned, int, int)) X(unsigned, glGetError, (void)) X(const unsigned char*, glGetString, (unsigned)) \
    X(void, glActiveTexture, (unsigned)) X(void, glGenVertexArrays, (int, unsigned*)) X(void, glBindVertexArray, (unsigned)) \
    X(void, glGenFramebuffers, (int, unsigned*)) X(void, glBindFramebuffer, (unsigned, unsigned)) X(void, glFramebufferTexture2D, (unsigned, unsigned, unsigned, unsigned, int)) X(unsigned, glCheckFramebufferStatus, (unsigned)) \
    X(unsigned, glCreateShader, (unsigned)) X(void, glShaderSource, (unsigned, int, const char* const*, const int*)) X(void, glCompileShader, (unsigned)) X(void, glGetShaderiv, (unsigned, unsigned, int*)) X(void, glGetShaderInfoLog, (unsigned, int, int*, char*)) X(void, glDeleteShader, (unsigned)) \
    X(unsigned, glCreateProgram, (void)) X(void, glAttachShader, (unsigned, unsigned)) X(void, glLinkProgram, (unsigned)) X(void, glGetProgramiv, (unsigned, unsigned, int*)) X(void, glGetProgramInfoLog, (unsigned, int, int*, char*)) X(void, glDeleteProgram, (unsigned)) X(void, glUseProgram, (unsigned)) \
    X(int, glGetUniformLocation, (unsigned, const char*)) X(void, glUniform1i, (int, int)) X(void, glUniform1f, (int, float)) X(void, glUniform2f, (int, float, float)) X(void, glUniform3f, (int, float, float, float)) X(void, glUniform4f, (int, float, float, float, float)) X(void, glUniform4fv, (int, int, const float*))
#define X(r, n, a) static r(APIENTRY* n) a = nullptr;
GLFUNCS(X)
#undef X
enum { GLT2D = 0x0DE1, GLBGRA = 0x80E1, GLRGBA = 0x1908, GLUBYTE = 0x1401, GLFLOAT = 0x1406, GLFBO = 0x8D40, GLCOL0 = 0x8CE0, GLTEX0 = 0x84C0, GLBLEND = 0x0BE2, GLSCISSOR = 0x0C11 };
struct GpuTex { unsigned id = 0; int w = 0, h = 0; };
static struct Gpu {
    HMODULE lib = nullptr; HWND wnd = nullptr; HDC dc = nullptr; HGLRC rc = nullptr; bool failed = false; unsigned vao = 0, fbo = 0;
    GpuTex base, mask, scene, out[2]; int cur = 0; bool fresh = true;      // out: the look's result and the one before it
    unsigned prog = 0, copy = 0, look = 0; std::string progFor, lookFor, err;
} G;

static void* glProc(const char* n) {
    typedef PROC(WINAPI* GPA)(LPCSTR); static GPA wgl = (GPA)GetProcAddress(G.lib, "wglGetProcAddress");
    void* p = wgl ? (void*)wgl(n) : nullptr; if ((ULONG_PTR)p <= 3 || (LONG_PTR)p == -1) p = (void*)GetProcAddress(G.lib, n); return p;
}
static bool gpuFail(const char* why) { G.failed = true; G.err = why; return false; }
static bool gpuStart() {
    if (G.rc) return true;
    if (G.failed) return false;
    if (!G.lib) G.lib = LoadLibraryW(L"opengl32.dll");
    if (!G.lib) return gpuFail("no opengl32.dll");
    typedef HGLRC(WINAPI* CC)(HDC); typedef BOOL(WINAPI* MC)(HDC, HGLRC); typedef BOOL(WINAPI* DC_)(HGLRC); typedef HGLRC(WINAPI* CCA)(HDC, HGLRC, const int*);
    CC create = (CC)GetProcAddress(G.lib, "wglCreateContext"); MC current = (MC)GetProcAddress(G.lib, "wglMakeCurrent"); DC_ del = (DC_)GetProcAddress(G.lib, "wglDeleteContext"); if (!create || !current || !del) return gpuFail("no wgl");
    static bool reg = false; if (!reg) { WNDCLASSW wc = {}; wc.style = CS_OWNDC; wc.lpfnWndProc = DefWindowProcW; wc.hInstance = GetModuleHandleW(nullptr); wc.lpszClassName = L"ggtextgpu"; RegisterClassW(&wc); reg = true; }
    G.wnd = CreateWindowExW(0, L"ggtextgpu", L"", WS_POPUP, 0, 0, 8, 8, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr); G.dc = GetDC(G.wnd);
    PIXELFORMATDESCRIPTOR pf = {}; pf.nSize = sizeof pf; pf.nVersion = 1; pf.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL; pf.cColorBits = 32; int k = ChoosePixelFormat(G.dc, &pf); if (!k || !SetPixelFormat(G.dc, k, &pf)) return gpuFail("no pixel format");
    HGLRC old = create(G.dc); if (!old || !current(G.dc, old)) return gpuFail("no context");
    CCA attribs = (CCA)glProc("wglCreateContextAttribsARB"); const int want[] = { 0x2091, 3, 0x2092, 3, 0x9126, 1, 0 }; G.rc = attribs ? attribs(G.dc, nullptr, want) : nullptr;
    current(nullptr, nullptr); del(old); if (!G.rc || !current(G.dc, G.rc)) { G.rc = nullptr; return gpuFail("no OpenGL 3.3"); }
#define X(r, n, a) n = (r(APIENTRY*) a)glProc(#n); if (!n) { return gpuFail(#n); }
    GLFUNCS(X)
#undef X
    glGenVertexArrays(1, &G.vao); glBindVertexArray(G.vao); glGenFramebuffers(1, &G.fbo); glBindFramebuffer(GLFBO, G.fbo); return true;
}

static void gpuTex(GpuTex& t, int w, int h, int inner, unsigned fmt, unsigned type, const void* px) {
    if (!t.id) glGenTextures(1, &t.id);
    glBindTexture(GLT2D, t.id);
    if (t.w == w && t.h == h) { if (px) glTexSubImage2D(GLT2D, 0, 0, 0, w, h, fmt, type, px); return; }
    glTexImage2D(GLT2D, 0, inner, w, h, 0, fmt, type, px); t.w = w; t.h = h;
    for (unsigned p : { 0x2801u, 0x2800u }) glTexParameteri(GLT2D, p, 0x2601);
    for (unsigned p : { 0x2802u, 0x2803u }) glTexParameteri(GLT2D, p, 0x812F);
}
static unsigned gpuProgram(const std::string& frag) {
    static const char* vert = "#version 330 core\nuniform vec4 uAt, uQ; out vec2 vP; void main() { vec2 c = vec2(gl_VertexID & 1, gl_VertexID >> 1); vP = uQ.xy + c * uQ.zw; gl_Position = vec4(uAt.xy + c * uAt.zw, 0.0, 1.0); }";
    unsigned pr = glCreateProgram(); int ok = 0; char log[2048] = {};
    for (int k = 0; k < 2; k++) {
        const char* s = k ? frag.c_str() : vert; unsigned sh = glCreateShader(k ? 0x8B30 : 0x8B31); glShaderSource(sh, 1, &s, nullptr); glCompileShader(sh); glGetShaderiv(sh, 0x8B81, &ok);
        if (!ok) { glGetShaderInfoLog(sh, sizeof log, nullptr, log); G.err = log; glDeleteShader(sh); glDeleteProgram(pr); return 0; }
        glAttachShader(pr, sh); glDeleteShader(sh);
    }
    glLinkProgram(pr); glGetProgramiv(pr, 0x8B82, &ok); if (!ok) { glGetProgramInfoLog(pr, sizeof log, nullptr, log); G.err = log; glDeleteProgram(pr); return 0; }
    return pr;
}
static int gpuU(unsigned pr, const char* n) { return glGetUniformLocation(pr, n); }
static void gpuBind(unsigned pr, int unit, const char* n, unsigned tex) { glActiveTexture(GLTEX0 + unit); glBindTexture(GLT2D, tex); glUniform1i(gpuU(pr, n), unit); glActiveTexture(GLTEX0); }
static void gpuInto(const GpuTex& t) { glFramebufferTexture2D(GLFBO, GLCOL0, GLT2D, t.id, 0); glViewport(0, 0, t.w, t.h); }
static void gpuFull(unsigned pr) { glUniform4f(gpuU(pr, "uAt"), -1, -1, 2, 2); glUniform4f(gpuU(pr, "uQ"), 0, 0, 1, 1); glDrawArrays(5, 0, 4); }

// ---------------------------------------------------------------- the lists
struct FxItem { std::string id, name, group, flags; const char* src; size_t n; };
struct FxList { std::vector<FxItem> v; std::string common; };
// "//@ id|Name|Group|..." lines cut a shader file into effects
static const FxList& fxList(int res) {
    static FxList T, L; FxList& o = res == 300 ? T : L; if (!o.v.empty()) return o;
    size_t n = 0; const char* s = (const char*)resBytes(res, n); if (!s) return o;
    std::vector<size_t> at; for (size_t i = 0; i + 4 < n; i++) if ((!i || s[i - 1] == '\n') && s[i] == '/' && s[i + 1] == '/' && s[i + 2] == '@' && s[i + 3] == ' ') at.push_back(i);
    if (at.empty()) return o; o.common.assign(s, at[0]);
    for (size_t k = 0; k < at.size(); k++) {
        size_t a = at[k] + 4, e = a, end = k + 1 < at.size() ? at[k + 1] : n; while (e < end && s[e] != '\n') e++;
        std::vector<std::string> f(1); for (size_t i = a; i < e; i++) if (s[i] == '|') f.emplace_back(); else if (s[i] != '\r') f.back() += s[i];
        if (f.size() < 4) continue; FxItem it; it.id = f[0]; it.name = f[1]; it.group = f[2]; it.flags = res == 300 ? (f.size() > 5 ? f[5] : "") : f[3]; it.src = s + e + 1; it.n = end - e - 1; o.v.push_back(it);
    }
    return o;
}
static const char* PAINTS[] = { "Plain", "Rainbow", "Strobe", "Waves", "Plasma", "Sparkle", "Fire", "Pulse", "Static", "Ocean", "Hue Spin", "March", "Shine", "Matrix", "Lava", "Galaxy", "Checker", "Glitch", "Aurora", "Neon", "Disco", "Chrome", "Rain", "Electric", "Shimmer", "Bubbles", "Hypno", "Camo",
    "Heartbeat", "Candy", "Ripples", "Embers", "Sunset", "Ice", "Toxic", "Stars", "Scanlines", "Lightning", "Tie-Dye", "Lava Lamp", "Zebra", "Leopard", "Wood", "Marble", "Gold", "Holo", "Confetti", "Snow", "Clouds", "Smoke", "Caustics", "Radar", "Kaleido", "Trippy", "Swirl", "Blocks",
    "Equalizer", "Marquee", "Fireflies", "Sonar", "Thermal", "X-Ray", "Night Vision", "Sepia", "VHS", "TV Snow", "Halftone", "Stripes", "Polka", "Zigzag", "Argyle", "Tide", "Blend", "Target", "Ooze", "Magma", "Inferno", "Laser Grid", "Circuit", "Stained Glass", "Prism", "Opal", "Rust", "Slime", "Jelly", "Fish Scales", "Honey", "Wormhole",
    "Sparks", "Blink", "Breathe", "Invert", "Dither Fade", "Interference", "Spectrum", "Bokeh", "Scroll Up", "Scroll Up-Right", "Scroll Right", "Scroll Down-Right", "Scroll Down", "Scroll Down-Left", "Scroll Left", "Scroll Up-Left", "Rainbow Bands", "Rainbow Swirl", "Rainbow Rings", "Rainbow Glitter", "Rainbow Tiles", "Rainbow Wave" };
static const int NPAINT = (int)(sizeof PAINTS / sizeof PAINTS[0]);
static std::string picName(int i) { std::string s = funt::name(i); for (size_t k = 1; k < s.size(); k++) s[k] = (char)tolower((unsigned char)s[k]); if (s == "Ascii") return "ASCII"; if (s.compare(0, 4, "Crt ") == 0 || s == "Cctv") for (int k = 0; k < 4 && k < (int)s.size(); k++) s[k] = (char)toupper((unsigned char)s[k]); return s; }

// ---------------------------------------------------------------- what is switched on
static struct { std::string fx, look; int text = -1, paint = -1, look_ = -1, pic = -1; bool moves = false; } FX;
static bool fxOn() { return !g_set.fx.empty() || !g_set.look.empty(); }
static void fxResolve() {      // names from the settings -> list positions
    if (FX.fx == g_set.fx && FX.look == g_set.look) return;
    FX.fx = g_set.fx; FX.look = g_set.look; FX.text = FX.paint = FX.look_ = FX.pic = -1;
    auto tail = [](const std::string& s, const char* head) { size_t n = strlen(head); return s.compare(0, n, head) == 0 ? s.substr(n) : std::string(); };
    std::string t = tail(FX.fx, "text:"), p = tail(FX.fx, "paint:"), l = tail(FX.look, "look:"), q = tail(FX.look, "funt:");
    if (!t.empty()) { auto& v = fxList(300).v; for (size_t i = 0; i < v.size(); i++) if (v[i].id == t) FX.text = (int)i; }
    if (!p.empty()) for (int i = 0; i < NPAINT; i++) if (p == PAINTS[i]) FX.paint = i;
    if (!l.empty()) { auto& v = fxList(302).v; for (size_t i = 0; i < v.size(); i++) if (v[i].id == l) FX.look_ = (int)i; }
    if (!q.empty()) for (int i = 0; i < funt::count(); i++) if (q == funt::name(i)) FX.pic = i;
    FX.moves = FX.pic < 0 && (FX.text >= 0 || FX.paint > 0 || (FX.look_ >= 0 && fxList(302).v[FX.look_].flags.find('A') != std::string::npos));
}

// ---------------------------------------------------------------- words as distance fields
// The text shaders don't draw letters: they ask how far a point is from the nearest letter edge, measured in capital
// letter heights. So every different word gets a small texture of those distances, made once and kept.
struct Tile { GpuTex tex; float box[4], W; int n; std::vector<float> let; float phase; unsigned used; std::vector<uint8_t> cov; std::vector<float> d; };
struct Word { float x, y; Tile* t; };
static std::map<std::wstring, Tile> g_tiles; static std::vector<Word> g_words; static unsigned g_tileEpoch = 0, g_tileUse = 0; static bool g_tileLet = false; static float g_cap = 10;
static const float FXM = 1.3f, FXLO = -1.1f, FXHI = 2.3f, FXGAP = 0.6f;       // room around a word, and between its letters for effects that move them one by one

static void edt1(const float* f, float* d, int n, int* v, float* z) {      // squared distance transform of one line (Felzenszwalb and Huttenlocher)
    int k = 0; v[0] = 0; z[0] = -1e20f; z[1] = 1e20f;
    for (int q = 1; q < n; q++) { float s; for (;;) { int r = v[k]; s = ((f[q] + (float)q * q) - (f[r] + (float)r * r)) / (2.f * (q - r)); if (s > z[k]) break; k--; } k++; v[k] = q; z[k] = s; z[k + 1] = 1e20f; }
    k = 0; for (int q = 0; q < n; q++) { while (z[k + 1] < q) k++; int r = v[k]; d[q] = (float)(q - r) * (q - r) + f[r]; }
}
static void tileField(Tile& t, float px) {        // coverage -> signed distance in cap heights (px: how many pixels one is), bottom row first
    int w = t.tex.w, h = t.tex.h, m = std::max(w, h) + 2; std::vector<float> a((size_t)w * h), b((size_t)w * h), f(m), g(m), z(m); std::vector<int> v(m);
    for (size_t i = 0; i < a.size(); i++) { float c = t.cov[i] / 255.f; a[i] = c >= 1 ? 0 : c <= 0 ? 1e10f : c < 0.5f ? (0.5f - c) * (0.5f - c) : 0; b[i] = c <= 0 ? 0 : c >= 1 ? 1e10f : c > 0.5f ? (c - 0.5f) * (c - 0.5f) : 0; }
    for (auto* p : { &a, &b }) {
        for (int x = 0; x < w; x++) { for (int y = 0; y < h; y++) f[y] = (*p)[(size_t)y * w + x]; edt1(f.data(), g.data(), h, v.data(), z.data()); for (int y = 0; y < h; y++) (*p)[(size_t)y * w + x] = g[y]; }
        for (int y = 0; y < h; y++) { float* r = &(*p)[(size_t)y * w]; memcpy(f.data(), r, w * sizeof(float)); edt1(f.data(), r, w, v.data(), z.data()); }
    }
    t.d.resize(a.size()); for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { size_t i = (size_t)y * w + x; t.d[(size_t)(h - 1 - y) * w + x] = (sqrtf(std::min(b[i], 1e8f)) - sqrtf(std::min(a[i], 1e8f))) / px; }
    t.cov.clear(); t.cov.shrink_to_fit();
}
static void clearTiles() { for (auto& e : g_tiles) if (e.second.tex.id && G.rc) glDeleteTextures(1, &e.second.tex.id); g_tiles.clear(); g_words.clear(); }

static void fxWords(const std::vector<RowText>& rows, bool letters) {
    static HFONT hi = nullptr, hiFb = nullptr; static int hiAsc = 0, hiFbAsc = 0, SS = 1; static Pic* pad = nullptr;
    if (g_tileEpoch != g_fontEpoch || g_tileLet != letters || !hi) {
        clearTiles(); g_tileEpoch = g_fontEpoch; g_tileLet = letters; if (hi) DeleteObject(hi); if (hiFb) DeleteObject(hiFb);
        HDC dc = CreateCompatibleDC(nullptr); HGDIOBJ o = SelectObject(dc, g_font); int t = 0, b = 0; g_cap = extent(dc, L"H", t, b) && t - b > 2 ? (float)(t - b) : std::max(3.f, g_fontPx * 0.68f);
        SS = std::max(1, std::min(3, (int)ceilf(28 / g_cap)));
        auto mk = [&](const wchar_t* face, int& asc) { HFONT f = CreateFontW(-std::max(1, g_fontPx) * SS, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, 0, face); SelectObject(dc, f); TEXTMETRICW tm; GetTextMetricsW(dc, &tm); asc = tm.tmAscent; return f; };
        hi = mk((g_genRes ? g_set.genFace : g_set.face).c_str(), hiAsc); hiFb = mk(L"Consolas", hiFbAsc); SelectObject(dc, o); DeleteDC(dc);
    }
    g_words.clear(); g_tileUse++; const float C = g_cap * SS; const size_t most = letters ? 24 : 48; std::vector<Tile*> fresh; size_t work = 0;
    for (const RowText& r : rows) {
        int x = r.x; size_t i = 0, n = r.ws.size();
        while (i < n) {
            if (r.ws[i] == L' ' || r.ws[i] == 0xA0) { x += r.dx[i++]; continue; }
            size_t j = i; int w = 0; while (j < n && r.ws[j] != L' ' && r.ws[j] != 0xA0 && (j - i < most || r.dx[j] == 0)) w += r.dx[j++];      // (dx 0: second half of a pair)
            std::wstring key(r.ws.begin() + i, r.ws.begin() + j); auto it = g_tiles.find(key); Tile* t;
            if (it == g_tiles.end()) {
                t = &g_tiles[key]; int let = 0; for (size_t k = i; k < j; k++) if (r.dx[k]) let++;
                float sp = letters ? FXGAP * std::max(0, let - 1) : 0; t->W = w / g_cap; t->n = letters ? let : 0; int tw = (int)ceilf((t->W + sp + 2 * FXM) * C), th = (int)ceilf((FXHI - FXLO) * C);
                t->box[0] = -FXM; t->box[1] = FXHI - th / C; t->box[2] = tw / C; t->box[3] = th / C; unsigned hsh = 2166136261u; for (wchar_t c : key) hsh = (hsh ^ c) * 16777619u; t->phase = (hsh >> 8) % 997 * 0.011f;
                if (!pad || pad->w < tw || pad->h < th) { int pw = std::max(tw, pad ? pad->w : 0), ph = std::max(th, pad ? pad->h : 0); delete pad; pad = new Pic(pw, ph); }
                GdiFlush(); for (int y = 0; y < th; y++) memset(pad->px + (size_t)y * pad->w, 0, tw * 4);
                SetBkMode(pad->dc, TRANSPARENT); SetTextColor(pad->dc, RGB(255, 255, 255)); float px = FXM * C, x0 = 0; int nth = 0;
                for (size_t k = i; k < j;) {
                    size_t e = k + 1; while (e < j && r.dx[e] == 0) e++; const bool fb = r.fb[k] != 0; SelectObject(pad->dc, fb ? hiFb : hi);
                    ExtTextOutW(pad->dc, (int)lroundf(px), (int)lroundf(FXHI * C) - (fb ? hiFbAsc : hiAsc - g_lift * SS), 0, nullptr, &r.ws[k], (UINT)(e - k), nullptr);
                    float a = r.dx[k] / g_cap; if (letters) { float q[4] = { x0, x0 + a, FXGAP * nth, 0 }; t->let.insert(t->let.end(), q, q + 4); px += FXGAP * C; } x0 += a; px += r.dx[k] * SS; nth++; k = e;
                }
                GdiFlush(); t->cov.resize((size_t)tw * th); for (int y = 0; y < th; y++) for (int q = 0; q < tw; q++) t->cov[(size_t)y * tw + q] = (uint8_t)(pad->px[(size_t)y * pad->w + q] >> 8);
                t->tex.w = tw; t->tex.h = th; fresh.push_back(t); work += (size_t)tw * th;
            } else t = &it->second;
            t->used = g_tileUse; g_words.push_back({ (float)x, (float)(r.y + g_baseY), t }); x += w; i = j;
        }
    }
    std::atomic<size_t> next{ 0 }; auto job = [&] { for (size_t k; (k = next++) < fresh.size();) tileField(*fresh[k], C); };
    std::vector<std::thread> th; if (work > 150000) for (unsigned k = 1; k < std::min(8u, std::max(1u, std::thread::hardware_concurrency())); k++) th.emplace_back(job);
    job(); for (auto& t : th) t.join();
    for (Tile* t : fresh) { int w = t->tex.w, h = t->tex.h; t->tex.w = 0; gpuTex(t->tex, w, h, 0x822D, 0x1903, GLFLOAT, t->d.data()); t->d.clear(); t->d.shrink_to_fit(); }
    if (g_tiles.size() > 4000) for (auto it = g_tiles.begin(); it != g_tiles.end();) if (it->second.used != g_tileUse) { glDeleteTextures(1, &it->second.tex.id); it = g_tiles.erase(it); } else ++it;
}

// ---------------------------------------------------------------- drawing
// ggpaint keeps its paints in one long function, a block "    if (id == 12) { ... }" for each. All but the wanted one are
// cut out before compiling: it starts sooner and draws faster.
static std::string onePaint(const char* p, size_t n, int id) {
    std::string o; const char* head = "    if (id == "; const size_t hn = strlen(head);
    for (size_t i = 0; i < n;) {
        size_t e = i; while (e < n && p[e] != '\n') e++;
        if (e - i > hn && !memcmp(p + i, head, hn)) {
            size_t k = i + hn; int v = 0; while (k < e && p[k] >= '0' && p[k] <= '9') v = v * 10 + p[k++] - '0';
            if (p[k] == ')' && v != id) {
                size_t b = k; int depth = 0; bool open = false; for (; b < n; b++) { if (p[b] == '/' && b + 1 < n && p[b + 1] == '/') { while (b < n && p[b] != '\n') b++; } if (p[b] == '{') { depth++; open = true; } else if (p[b] == '}') { if (!--depth) break; } else if (p[b] == ';' && !open) break; }
                size_t q = b + 1; while (q < n && (p[q] == ' ' || p[q] == '\n' || p[q] == '\r')) q++;
                if (b < n && !(q + 4 < n && !memcmp(p + q, "else", 4))) { i = b + 1; continue; }
            }
        }
        o.append(p + i, std::min(n, e + 1) - i); i = e + 1;
    }
    return o;
}
static bool fxShaders() {
    if (FX.text >= 0 || FX.paint >= 0) {
        if (G.progFor != FX.fx) {
            if (G.prog) glDeleteProgram(G.prog); G.prog = 0; G.progFor = FX.fx; std::string s;
            if (FX.text >= 0) {
                const FxList& L = fxList(300); const FxItem& e = L.v[FX.text];
                s = "#version 330 core\nuniform sampler2D uSdf; uniform vec4 uBox; uniform float uPx, uW, uTime; in vec2 vP; out vec4 oCol;\nfloat sd(vec2 p) { return texture(uSdf, (p - uBox.xy) / uBox.zw).r; }\n"
                    "uniform int uN; uniform vec4 uL[24]; vec4 letter(int i) { return uL[i]; }\nfloat ltr(int i, vec2 p) { vec4 l = uL[i]; return p.x < l.x - 0.28 || p.x > l.y + 0.28 ? -0.28 : sd(p + vec2(l.z, 0.0)); }\n" + L.common + std::string(e.src, e.n) + "\nvoid main() { oCol = fx_" + e.id + "(vP, uTime); }\n";
            } else {
                size_t n = 0; const char* p = (const char*)resBytes(301, n);
                s = "#version 330 core\nuniform sampler2D uBase, uMask; uniform vec3 uInk; uniform float uTime, uPx; out vec4 oCol;\n" + onePaint(p, p ? n : 0, FX.paint) + "\n#define ID " + std::to_string(FX.paint) +
                    "\nvoid main() { ivec2 at = ivec2(gl_FragCoord.xy); vec3 b = texelFetch(uBase, at, 0).rgb, m = texelFetch(uMask, at, 0).rgb; if (m.r + m.g + m.b <= 0.0) { oCol = vec4(b, 1.0); return; }\n"
                    "vec2 p = floor(gl_FragCoord.xy / uPx); float t = fxStep(uTime, 60.0) / 60.0; vec3 c;\n"
                    "if (fxScrollId(ID)) { vec2 q = mod(p - fxScrollShift(ID, uTime), 8.0) - 3.5; c = abs(q.x) + abs(q.y) < 4.0 ? uInk : fxColor2(165.0, 252.0); }\n"      // 165 + 252 * 256: orange as RGB565
                    "else if (fxTwoColor(ID)) c = fxShade(ID, p, t, uInk, 165.0, 252.0); else c = fxShade(ID, p, t, uInk, mod(p.x * 3.0 + p.y, 256.0), 77.0);\noCol = vec4(mix(b, clamp(c, 0.0, 1.0), m), 1.0); }\n";
            }
            G.prog = gpuProgram(s);
        }
        if (!G.prog) return false;
    }
    if (!G.copy) G.copy = gpuProgram("#version 330 core\nuniform sampler2D uBase; out vec4 oCol; void main() { oCol = vec4(texelFetch(uBase, ivec2(gl_FragCoord.xy), 0).rgb, 1.0); }");
    if (FX.look_ >= 0 && G.lookFor != FX.look) {
        if (G.look) glDeleteProgram(G.look); G.lookFor = FX.look; const FxList& L = fxList(302); const FxItem& e = L.v[FX.look_]; G.fresh = true;
        G.look = gpuProgram("#version 330 core\n" + L.common + std::string(e.src, e.n) + "\nvoid main() { oCol = vec4(look_" + e.id + "(gl_FragCoord.xy), 1.0); }\n");
    }
    return G.copy && (FX.look_ < 0 || G.look);
}

static Pic *g_fxBase = nullptr, *g_fxMask = nullptr, *g_fxOut = nullptr;
static bool fxNeedGpu() { return FX.text >= 0 || FX.paint >= 0 || FX.look_ >= 0; }
// the page as it is now -> graphics card
static bool fxContent(int W, int H) {
    if (!gpuStart() || !fxShaders()) return false;
    const bool words = FX.text >= 0, fill = FX.paint >= 0; static std::vector<RowText> rows; rows.clear();
    fitPic(g_fxBase, W, H); paint(g_fxBase->dc, words || fill ? P_BASE : P_PAGE, words ? &rows : nullptr);
    if (fill) { fitPic(g_fxMask, W, H); paint(g_fxMask->dc, P_MASK); }
    GdiFlush(); gpuTex(G.base, W, H, 0x8058, GLBGRA, GLUBYTE, g_fxBase->px); if (fill) gpuTex(G.mask, W, H, 0x8058, GLBGRA, GLUBYTE, g_fxMask->px);
    gpuTex(G.scene, W, H, 0x8058, GLBGRA, GLUBYTE, nullptr);
    if (FX.look_ >= 0) { if (G.out[0].w != W || G.out[0].h != H) G.fresh = true; for (auto& t : G.out) gpuTex(t, W, H, 0x881A, GLRGBA, GLFLOAT, nullptr); }
    if (words) fxWords(rows, fxList(300).v[FX.text].flags == "L");
    return true;
}
// one frame of it at time t, into g_fxOut
static bool fxFrame(double t) {
    int W = G.base.w, H = G.base.h; if (!W || !H) return false;
    glDisable(GLBLEND); glDisable(GLSCISSOR); gpuInto(G.scene); if (glCheckFramebufferStatus(GLFBO) != 0x8CD5) return false;
    const float ft = (float)fmod(t, 4096.0), px = std::max(1.f, floorf(g_dpi / 96.f + 0.25f)); unsigned pr = FX.paint >= 0 ? G.prog : G.copy; glUseProgram(pr); gpuBind(pr, 0, "uBase", G.base.id);
    if (FX.paint >= 0) { gpuBind(pr, 1, "uMask", G.mask.id); glUniform1f(gpuU(pr, "uTime"), ft); glUniform1f(gpuU(pr, "uPx"), px); if (isDark()) glUniform3f(gpuU(pr, "uInk"), 0.36f, 0.72f, 1.f); else glUniform3f(gpuU(pr, "uInk"), 0.05f, 0.24f, 0.62f); }
    gpuFull(pr);
    if (FX.text >= 0) {
        pr = G.prog; glUseProgram(pr); glEnable(GLBLEND); glBlendFunc(1, 0x0303); int gw = gutterW(); glEnable(GLSCISSOR); glScissor(gw, 0, std::max(0, W - gw), H);
        int uAt = gpuU(pr, "uAt"), uQ = gpuU(pr, "uQ"), uBox = gpuU(pr, "uBox"), uW = gpuU(pr, "uW"), uT = gpuU(pr, "uTime"), uN = gpuU(pr, "uN"), uL = gpuU(pr, "uL[0]"); glUniform1f(gpuU(pr, "uPx"), 1 / g_cap); glUniform1i(gpuU(pr, "uSdf"), 0);
        for (size_t k = g_words.size(); k-- > 0;) {      // from the bottom up, so flames from the row below don't cover the words above
            const Word& w = g_words[k]; const Tile& q = *w.t; float x0 = w.x - FXM * g_cap, x1 = w.x + (q.W + FXM) * g_cap, y0 = w.y - FXLO * g_cap, y1 = w.y - FXHI * g_cap; if (x1 < gw || x0 > W || y0 < 0 || y1 > H) continue;
            glBindTexture(GLT2D, q.tex.id); glUniform4f(uAt, x0 / W * 2 - 1, y0 / H * 2 - 1, (x1 - x0) / W * 2, (y1 - y0) / H * 2); glUniform4f(uQ, -FXM, FXLO, q.W + 2 * FXM, FXHI - FXLO); glUniform4f(uBox, q.box[0], q.box[1], q.box[2], q.box[3]); glUniform1f(uW, q.W); glUniform1f(uT, ft + q.phase);
            if (q.n) { glUniform1i(uN, std::min(24, q.n)); glUniform4fv(uL, std::min(24, q.n), q.let.data()); }
            glDrawArrays(5, 0, 4);
        }
        glDisable(GLBLEND); glDisable(GLSCISSOR);
    }
    if (FX.look_ >= 0) {
        pr = G.look; glUseProgram(pr); gpuInto(G.out[G.cur ^= 1]); gpuBind(pr, 0, "uScene", G.scene.id); gpuBind(pr, 1, "uHist", G.fresh ? G.scene.id : G.out[G.cur ^ 1].id); G.fresh = false;
        glUniform2f(gpuU(pr, "uRes"), (float)W, (float)H); glUniform1f(gpuU(pr, "uTime"), ft); glUniform1f(gpuU(pr, "uPx"), px); gpuFull(pr);
    }
    fitPic(g_fxOut, W, H); glReadPixels(0, 0, W, H, GLBGRA, GLUBYTE, g_fxOut->px); return true;
}

// ---- funt's picture effects take from a few milliseconds to a few seconds, so a second thread does them
struct PicJob { std::vector<uint32_t> px; int w, h, fx; unsigned long long seed; uint64_t key; };
static PicJob g_pic; static bool g_picDone = false; static std::atomic<bool> g_picBusy{ false }; static unsigned long long g_picSeed = 1;      // g_pic: the finished one
static PicJob* g_picNext = nullptr;                // waiting for a pause in the typing
static void picRun(int fx, unsigned long long seed, std::vector<uint32_t>& px, int& w, int& h) {      // some of them zoom in on a random spot: if that was an empty one, try another
    const std::vector<uint32_t> in = px; const int w0 = w, h0 = h;
    for (int k = 0; k < 6; k++) { if (k) { px = in; w = w0; h = h0; } funt::run(fx, seed + k * 1000, px, w, h); for (uint32_t c : px) if ((c ^ px[0]) << 8) return; }
}
static void picStart() {
    if (!g_picNext || g_picBusy) return;
    PicJob* j = g_picNext; g_picNext = nullptr; g_picBusy = true; HWND to = g_hwnd;
    std::thread([j, to] { picRun(j->fx, j->seed, j->px, j->w, j->h); PostMessageW(to, WM_APP + 3, 0, (LPARAM)j); }).detach();
}
static void picFinished(PicJob* j) { g_pic.px.swap(j->px); g_pic.w = j->w; g_pic.h = j->h; g_pic.fx = j->fx; g_pic.key = j->key; delete j; g_picDone = true; g_picBusy = false; InvalidateRect(g_hwnd, nullptr, FALSE); }
static void caretPixel(POINT& pt);

static void fxDrop() {                            // effects off: give the graphics card and the memory back
    clearTiles(); delete g_fxBase; delete g_fxMask; delete g_fxOut; g_fxBase = g_fxMask = g_fxOut = nullptr; g_pic.px.clear(); g_pic.px.shrink_to_fit(); g_picDone = false; delete g_picNext; g_picNext = nullptr;
    if (G.rc) {
        typedef BOOL(WINAPI* MC)(HDC, HGLRC); typedef BOOL(WINAPI* DC_)(HGLRC); MC current = (MC)GetProcAddress(G.lib, "wglMakeCurrent"); DC_ del = (DC_)GetProcAddress(G.lib, "wglDeleteContext"); current(nullptr, nullptr); del(G.rc);
        ReleaseDC(G.wnd, G.dc); DestroyWindow(G.wnd); HMODULE l = G.lib; G = Gpu(); G.lib = l;
    }
}
static double g_fxCost = 0;                       // how long a frame takes, in ms (smoothed)
static void fxTimer() {
    static int now = 0; int want = 0;
    if (fxOn() && FX.moves && !G.failed && !IsIconic(g_hwnd) && !g_selftest) want = GetForegroundWindow() == g_hwnd ? std::max(10, (int)(g_fxCost * 1.6 + 7) / 8 * 8) : 66;
    if (want != now) { now = want; if (want) SetTimer(g_hwnd, 5, want, nullptr); else KillTimer(g_hwnd, 5); }
}
static void fxPaint(HDC hdc) {                    // instead of paint() while an effect is on
    fxResolve(); const int W = g_clientW, H = textH(); double a = fxClock();
    if (W < 1 || H < 1) { paint(hdc); return; }
    const bool gpu = fxNeedGpu(), pic = FX.pic >= 0, caret = g_caretOn; if (pic) g_caretOn = false;
    if (gpu && (!fxContent(W, H) || !fxFrame(pic ? 2.0 : a))) {
        g_caretOn = caret; static bool told = false; if (!told) { told = true; g_msg = G.failed ? L"Effects need a graphics driver with OpenGL 3.3" : L"This effect doesn't work with your graphics driver"; g_msgTime = GetTickCount(); }
        paint(hdc); fxTimer(); return;
    }
    if (!gpu) { fitPic(g_fxOut, W, H); paint(g_fxOut->dc, P_PAGE); GdiFlush(); }
    if (pic) {
        uint64_t key = 1469598103934665603ull ^ ((uint64_t)FX.pic << 32) ^ g_picSeed; const uint32_t* p = g_fxOut->px; for (size_t i = 0, n = (size_t)W * H; i < n; i++) key = (key ^ (p[i] & 0xFFFFFF)) * 1099511628211ull;
        const bool ready = g_picDone && g_pic.key == key;
        if (ready) { BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = g_pic.w; bi.bmiHeader.biHeight = -g_pic.h; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; SetStretchBltMode(hdc, HALFTONE); StretchDIBits(hdc, 0, 0, W, H, 0, 0, g_pic.w, g_pic.h, g_pic.px.data(), &bi, DIB_RGB_COLORS, SRCCOPY); }
        else { BitBlt(hdc, 0, 0, W, H, g_fxOut->dc, 0, 0, SRCCOPY); if (!g_picNext || g_picNext->key != key) { delete g_picNext; g_picNext = new PicJob{ std::vector<uint32_t>(p, p + (size_t)W * H), W, H, FX.pic, g_picSeed, key }; SetTimer(g_hwnd, 6, 300, nullptr); } }
        g_caretOn = caret; if (caret && g_focus && D.known) { POINT pt; caretPixel(pt); if (pt.x >= gutterW() && g_caret >= g_top && pt.y < H) { RECT r = { pt.x, pt.y, pt.x + std::max(2, S_(2)), std::min(H, (int)pt.y + g_lineH) }; InvertRect(hdc, &r); } }
    } else BitBlt(hdc, 0, 0, W, H, g_fxOut->dc, 0, 0, SRCCOPY);
    paint(hdc, P_STATUS); fxTimer();
}
static void fxTick() {                            // the next frame of a moving effect: same page, only the graphics card has work
    if (!fxOn() || !FX.moves || !G.base.id || G.base.w != g_clientW || G.base.h != textH()) { fxTimer(); return; }
    double a = fxClock(); if (!fxFrame(a)) return;
    HDC dc = GetDC(g_hwnd); BitBlt(dc, 0, 0, G.base.w, G.base.h, g_fxOut->dc, 0, 0, SRCCOPY); ReleaseDC(g_hwnd, dc);
    g_fxCost += ((fxClock() - a) * 1000 - g_fxCost) * 0.1; fxTimer();
}

// ---------------------------------------------------------------- the menu
enum { ID_FXOFF = 1100, ID_FXRANDOM, ID_FXPAGE, ID_LOOKOFF, ID_FXTEXT = 1200, ID_FXPAINT = 2200, ID_FXLOOK = 2600, ID_FXPIC = 3000, ID_FXEND = 3400 };
static HMENU g_fxMenu = nullptr;
static std::wstring wide(const std::string& s) { return std::wstring(s.begin(), s.end()); }
static void fxSet(const std::string& fx, const std::string& look) {
    const bool was = isDark(); g_set.fx = fx; g_set.look = look; g_picDone = false; G.fresh = true; fxResolve(); if (was != isDark()) applyDark();
    if (!fxOn()) fxDrop();
    fxTimer(); refresh(); saveSettings();
}
static bool fxCommand(int id) {
    if (id < ID_FXOFF || id >= ID_FXEND) return false;
    auto say = [](const std::string& s) { setMsg(wide(s)); };
    if (id == ID_FXRANDOM) {
        const int nt = (int)fxList(300).v.size(), np = NPAINT - 1, nl = (int)fxList(302).v.size(), nf = funt::count(); static unsigned s = GetTickCount(); s = s * 1664525u + 1013904223u; int r = (int)((s >> 8) % (unsigned)(nt + np + nl + nf));
        id = r < nt ? ID_FXTEXT + r : (r -= nt) < np ? ID_FXPAINT + 1 + r : (r -= np) < nl ? ID_FXLOOK + r : ID_FXPIC + r - nl; g_set.fx.clear(); g_set.look.clear();
    }
    if (id == ID_FXOFF) fxSet("", "");
    else if (id == ID_LOOKOFF) fxSet(g_set.fx, "");
    else if (id == ID_FXPAGE) { const bool was = isDark(); g_set.fxPage = !g_set.fxPage; if (was != isDark()) applyDark(); refresh(); saveSettings(); }
    else if (id >= ID_FXPIC) { int i = id - ID_FXPIC; if (i >= funt::count()) return true; g_picSeed++; fxSet(g_set.fx, std::string("funt:") + funt::name(i)); say(picName(i) + ": " + funt::blurb(i)); }
    else if (id >= ID_FXLOOK) { auto& v = fxList(302).v; int i = id - ID_FXLOOK; if (i >= (int)v.size()) return true; fxSet(g_set.fx, "look:" + v[i].id); say("Screen look: " + v[i].name); }
    else if (id >= ID_FXPAINT) { int i = id - ID_FXPAINT; if (i >= NPAINT) return true; fxSet(std::string("paint:") + PAINTS[i], g_set.look); say(std::string("Paint: ") + PAINTS[i]); }
    else if (id >= ID_FXTEXT) { auto& v = fxList(300).v; int i = id - ID_FXTEXT; if (i >= (int)v.size()) return true; fxSet("text:" + v[i].id, g_set.look); say("Text effect: " + v[i].name); }
    return true;
}
static void fxMenuOpen() {                        // filled the first time it opens, so starting up doesn't pay for it
    HMENU m = g_fxMenu; static HMENU subs[4] = {};
    if (!subs[0]) {
        while (GetMenuItemCount(m) > 0) DeleteMenu(m, 0, MF_BYPOSITION);
        for (auto& s : subs) s = CreatePopupMenu();
        auto grouped = [](HMENU to, const std::vector<FxItem>& v, int id) { std::string g; HMENU s = nullptr; for (size_t i = 0; i < v.size(); i++) { if (v[i].group != g) { g = v[i].group; s = CreatePopupMenu(); AppendMenuW(to, MF_POPUP, (UINT_PTR)s, wide(g).c_str()); } AppendMenuW(s, MF_STRING, id + i, wide(v[i].name).c_str()); } };
        auto sorted = [](HMENU to, std::vector<std::pair<std::string, int>> v, size_t per) { std::sort(v.begin(), v.end()); for (size_t i = 0; i < v.size(); i += per) { size_t e = std::min(v.size(), i + per); if (v.size() - e < per / 4) e = v.size(); HMENU s = CreatePopupMenu(); for (size_t k = i; k < e; k++) AppendMenuW(s, MF_STRING, v[k].second, wide(v[k].first).c_str()); AppendMenuW(to, MF_POPUP, (UINT_PTR)s, (wide(v[i].first) + L" to " + wide(v[e - 1].first)).c_str()); if (e == v.size()) break; } };
        grouped(subs[0], fxList(300).v, ID_FXTEXT); grouped(subs[2], fxList(302).v, ID_FXLOOK);
        std::vector<std::pair<std::string, int>> p, f, own; for (int i = 1; i < NPAINT; i++) p.push_back({ PAINTS[i], ID_FXPAINT + i }); sorted(subs[1], p, 22);
        for (int i = 0; i < funt::count(); i++) (funt::original(i) ? own : f).push_back({ picName(i), ID_FXPIC + i });
        HMENU o = CreatePopupMenu(); std::sort(own.begin(), own.end()); for (auto& e : own) AppendMenuW(o, MF_STRING, e.second, wide(e.first).c_str()); AppendMenuW(subs[3], MF_POPUP, (UINT_PTR)o, L"Only in funt"); sorted(subs[3], f, 19);
        AppendMenuW(m, MF_STRING, ID_FXOFF, L"&Off"); AppendMenuW(m, MF_STRING, ID_FXRANDOM, L"&Random"); AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(m, MF_POPUP, (UINT_PTR)subs[0], L"&Text Effects"); AppendMenuW(m, MF_POPUP, (UINT_PTR)subs[1], L"&Paints"); AppendMenuW(m, MF_POPUP, (UINT_PTR)subs[2], L"&Screen Looks"); AppendMenuW(m, MF_POPUP, (UINT_PTR)subs[3], L"P&icture Effects");
        AppendMenuW(m, MF_SEPARATOR, 0, nullptr); AppendMenuW(m, MF_STRING, ID_LOOKOFF, L"&No Screen Look"); AppendMenuW(m, MF_STRING, ID_FXPAGE, L"&Dark Page Behind Glowing Effects");
    }
    fxResolve(); auto chk = [&](int id, bool on) { CheckMenuItem(m, id, MF_BYCOMMAND | (on ? MF_CHECKED : MF_UNCHECKED)); };
    chk(ID_FXOFF, !fxOn()); chk(ID_FXPAGE, g_set.fxPage); EnableMenuItem(m, ID_LOOKOFF, MF_BYCOMMAND | (g_set.look.empty() ? MF_GRAYED : MF_ENABLED));
    for (size_t i = 0; i < fxList(300).v.size(); i++) chk(ID_FXTEXT + (int)i, FX.text == (int)i);
    for (int i = 1; i < NPAINT; i++) chk(ID_FXPAINT + i, FX.paint == i);
    for (size_t i = 0; i < fxList(302).v.size(); i++) chk(ID_FXLOOK + (int)i, FX.look_ == (int)i);
    for (int i = 0; i < funt::count(); i++) chk(ID_FXPIC + i, FX.pic == i);
}
