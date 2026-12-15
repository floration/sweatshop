/* FUNT: a funny image editor. Win32 + WIC (built into Windows), drawn in software with GDI. */
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <shellapi.h>
#include <commdlg.h>
#include <wincodec.h>
#include <cstdio>
#include <string>
#include <vector>
#include "img.h"
#include "font.h"
#include "effects.h"

static const int MAXDIM = 1400;
static IWICImagingFactory* g_wic = nullptr;

/* ---------------------------------------------------------------- image IO */
static void fitMax(Image& im) {
    int m = std::max(im.w, im.h);
    if (m > MAXDIM) im = resizeImg(im, std::max(1, im.w * MAXDIM / m), std::max(1, im.h * MAXDIM / m));
}

static bool loadImage(const wchar_t* path, Image& out) {
    if (!g_wic) return false;
    IWICBitmapDecoder* dec = nullptr;
    if (FAILED(g_wic->CreateDecoderFromFilename(path, nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &dec))) return false;
    IWICBitmapFrameDecode* fr = nullptr;
    IWICBitmapSource* conv = nullptr;
    bool ok = false;
    if (SUCCEEDED(dec->GetFrame(0, &fr)) && SUCCEEDED(WICConvertBitmapSource(GUID_WICPixelFormat32bppBGRA, fr, &conv))) {
        UINT w = 0, h = 0;
        conv->GetSize(&w, &h);
        IWICBitmapSource* src = conv;
        IWICBitmapScaler* sc = nullptr;
        UINT m = std::max(w, h);
        if (m > (UINT)MAXDIM && SUCCEEDED(g_wic->CreateBitmapScaler(&sc))) {
            UINT nw = std::max(1u, w * MAXDIM / m), nh = std::max(1u, h * MAXDIM / m);
            if (SUCCEEDED(sc->Initialize(conv, nw, nh, WICBitmapInterpolationModeFant))) { src = sc; w = nw; h = nh; }
        }
        if (w > 0 && h > 0) {
            out = Image((int)w, (int)h);
            if (SUCCEEDED(src->CopyPixels(nullptr, w * 4, w * h * 4, (BYTE*)out.p.data()))) {
                for (auto& c : out.p) {
                    int a = c >> 24;
                    if (a < 255) c = mixc(0xFFFFFFFF, c | 0xFF000000, a / 255.f);
                    else c |= 0xFF000000;
                }
                ok = true;
            }
        }
        if (sc) sc->Release();
    }
    if (conv) conv->Release();
    if (fr) fr->Release();
    dec->Release();
    return ok;
}

static bool saveImage(const wchar_t* path, const Image& im) {
    if (!g_wic || im.empty()) return false;
    std::wstring p(path);
    std::wstring ext = p.size() > 4 ? p.substr(p.size() - 4) : L"";
    for (auto& ch : ext) ch = (wchar_t)towlower(ch);
    GUID fmt = GUID_ContainerFormatPng;
    if (ext == L".jpg" || ext == L"jpeg") fmt = GUID_ContainerFormatJpeg;
    else if (ext == L".bmp") fmt = GUID_ContainerFormatBmp;
    IWICStream* st = nullptr;
    IWICBitmapEncoder* enc = nullptr;
    IWICBitmapFrameEncode* fe = nullptr;
    IPropertyBag2* pb = nullptr;
    bool ok = false;
    if (SUCCEEDED(g_wic->CreateStream(&st)) && SUCCEEDED(st->InitializeFromFilename(path, GENERIC_WRITE)) &&
        SUCCEEDED(g_wic->CreateEncoder(fmt, nullptr, &enc)) && SUCCEEDED(enc->Initialize(st, WICBitmapEncoderNoCache)) &&
        SUCCEEDED(enc->CreateNewFrame(&fe, &pb)) && SUCCEEDED(fe->Initialize(pb)) && SUCCEEDED(fe->SetSize(im.w, im.h))) {
        WICPixelFormatGUID pf = GUID_WICPixelFormat24bppBGR;
        fe->SetPixelFormat(&pf);
        HRESULT hr;
        if (IsEqualGUID(pf, GUID_WICPixelFormat24bppBGR)) {
            UINT stride = (im.w * 3 + 3) & ~3u;
            std::vector<BYTE> buf((size_t)stride * im.h);
            for (int y = 0; y < im.h; y++)
                for (int x = 0; x < im.w; x++) { uint32_t c = im.p[(size_t)y * im.w + x]; BYTE* d = &buf[(size_t)y * stride + x * 3]; d[0] = (BYTE)CB(c); d[1] = (BYTE)CG(c); d[2] = (BYTE)CR(c); }
            hr = fe->WritePixels(im.h, stride, (UINT)buf.size(), buf.data());
        } else {
            std::vector<uint32_t> buf = im.p;
            for (auto& c : buf) c |= 0xFF000000;
            hr = fe->WritePixels(im.h, im.w * 4, (UINT)(buf.size() * 4), (BYTE*)buf.data());
        }
        ok = SUCCEEDED(hr) && SUCCEEDED(fe->Commit()) && SUCCEEDED(enc->Commit());
    }
    if (pb) pb->Release();
    if (fe) fe->Release();
    if (enc) enc->Release();
    if (st) st->Release();
    return ok;
}

static bool pasteImage(HWND hw, Image& out, std::wstring& filePath) {
    if (!OpenClipboard(hw)) return false;
    bool ok = false;
    if (IsClipboardFormatAvailable(CF_HDROP)) {
        HDROP hd = (HDROP)GetClipboardData(CF_HDROP);
        wchar_t buf[MAX_PATH];
        if (hd && DragQueryFileW(hd, 0, buf, MAX_PATH)) { filePath = buf; ok = true; }
        CloseClipboard();
        return ok;
    }
    HANDLE h = GetClipboardData(CF_DIB);
    if (h) {
        BITMAPINFOHEADER* bi = (BITMAPINFOHEADER*)GlobalLock(h);
        if (bi && (bi->biBitCount == 24 || bi->biBitCount == 32) && (bi->biCompression == BI_RGB || bi->biCompression == BI_BITFIELDS)) {
            int w = bi->biWidth, hh = abs(bi->biHeight);
            bool bottomUp = bi->biHeight > 0;
            BYTE* bits = (BYTE*)bi + bi->biSize + ((bi->biCompression == BI_BITFIELDS && bi->biSize == sizeof(BITMAPINFOHEADER)) ? 12 : 0) + bi->biClrUsed * 4;
            int bpp = bi->biBitCount / 8;
            int stride = ((w * bi->biBitCount + 31) / 32) * 4;
            if (w > 0 && hh > 0) {
                out = Image(w, hh);
                for (int y = 0; y < hh; y++) {
                    BYTE* row = bits + (size_t)(bottomUp ? hh - 1 - y : y) * stride;
                    for (int x = 0; x < w; x++) out(x, y) = rgb(row[x * bpp + 2], row[x * bpp + 1], row[x * bpp]);
                }
                fitMax(out);
                ok = true;
            }
        }
        if (bi) GlobalUnlock(h);
    }
    CloseClipboard();
    return ok;
}

static bool copyImage(HWND hw, const Image& im) {
    if (im.empty() || !OpenClipboard(hw)) return false;
    EmptyClipboard();
    size_t sz = sizeof(BITMAPINFOHEADER) + (size_t)im.w * im.h * 4;
    HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, sz);
    bool ok = false;
    if (g) {
        BYTE* p = (BYTE*)GlobalLock(g);
        BITMAPINFOHEADER bi = {};
        bi.biSize = sizeof bi; bi.biWidth = im.w; bi.biHeight = im.h; bi.biPlanes = 1; bi.biBitCount = 32; bi.biCompression = BI_RGB;
        memcpy(p, &bi, sizeof bi);
        uint32_t* d = (uint32_t*)(p + sizeof bi);
        for (int y = 0; y < im.h; y++) memcpy(d + (size_t)(im.h - 1 - y) * im.w, &im.p[(size_t)y * im.w], im.w * 4);
        GlobalUnlock(g);
        ok = SetClipboardData(CF_DIB, g) != nullptr;
        if (!ok) GlobalFree(g);
    }
    CloseClipboard();
    return ok;
}

/* ---------------------------------------------------------------- state */
static HWND g_hw;
static Image g_fb, g_cur, g_orig;
static std::vector<Image> g_undo, g_redo;
static std::string g_title = "WELCOME TO FUNT", g_blurb = "Drop a picture on me, paste one, or ruin this nice demo.";
static int g_scroll = 0, g_hover = -1, g_hoverBtn = -1, g_last = -1;
static bool g_busy = false, g_peek = false;
static std::string g_toast;
static DWORD g_toastTime = 0;
static uint64_t g_seedCounter = 0;
static std::wstring g_fileName = L"demo";

enum { B_OPEN, B_PASTE, B_SAVE, B_COPY, B_UNDO, B_REDO, B_RESET, B_RANDOM, B_CHAOS, B_COUNT };
static const char* kBtnLabel[B_COUNT] = {"OPEN", "PASTE", "SAVE", "COPY", "UNDO", "REDO", "RESET", "RANDOM", "CHAOS!"};
struct Rect { int x, y, w, h; bool hit(int px, int py) const { return px >= x && py >= y && px < x + w && py < y + h; } };
static Rect g_btn[B_COUNT];

static const int TOPH = 52, LEFTW = 340, BOTH = 52, ITEMH = 26;
static const uint32_t C_BG = 0xFF1C1428, C_PANEL = 0xFF2C2240, C_TEXT = 0xFFFFF0C8, C_PINK = 0xFFFF5CAA, C_YEL = 0xFFFFD640, C_TEAL = 0xFF40DCC8, C_DIM = 0xFF8C7CA8;

static void layoutButtons() {
    int x = 12;
    for (int i = 0; i < B_COUNT; i++) {
        int w = textWidth(kBtnLabel[i], 2) + 24;
        g_btn[i] = {x, 10, w, 32};
        x += w + 8;
    }
}
static Rect listRect() { return {0, TOPH, LEFTW, g_fb.h - TOPH - BOTH}; }
static Rect viewRect() { return {LEFTW, TOPH, g_fb.w - LEFTW, g_fb.h - TOPH - BOTH}; }
static int maxScroll() { return std::max(0, kNumEffects * ITEMH + 16 - listRect().h); }

static void drawImageFit(const Image& im, Rect r) {
    if (im.empty()) return;
    int pad = 16;
    float s = std::min((float)(r.w - pad * 2) / im.w, (float)(r.h - pad * 2) / im.h);
    if (s <= 0) return;
    int dw = std::max(1, (int)(im.w * s)), dh = std::max(1, (int)(im.h * s));
    int dx = r.x + (r.w - dw) / 2, dy = r.y + (r.h - dh) / 2;
    fillRect(g_fb, dx + 6, dy + 6, dw, dh, 0xFF000000, .5f);
    for (int y = 0; y < dh; y++) {
        int Y = dy + y;
        if (Y < 0 || Y >= g_fb.h) continue;
        float sy = (y + .5f) / s;
        for (int x = 0; x < dw; x++) {
            int X = dx + x;
            if (X < 0 || X >= g_fb.w) continue;
            float sx = (x + .5f) / s;
            uint32_t c;
            if (s >= 1) c = im.get((int)sx, (int)sy);
            else {
                float o = .25f / s;
                uint32_t a = im.get((int)(sx - o), (int)(sy - o)), b = im.get((int)(sx + o), (int)(sy - o)), cc = im.get((int)(sx - o), (int)(sy + o)), d = im.get((int)(sx + o), (int)(sy + o));
                c = rgb((CR(a) + CR(b) + CR(cc) + CR(d)) >> 2, (CG(a) + CG(b) + CG(cc) + CG(d)) >> 2, (CB(a) + CB(b) + CB(cc) + CB(d)) >> 2);
            }
            g_fb.p[(size_t)Y * g_fb.w + X] = c;
        }
    }
}

static void render() {
    if (g_fb.empty()) return;
    std::fill(g_fb.p.begin(), g_fb.p.end(), C_BG);
    Rect v = viewRect();
    for (int y = v.y; y < v.y + v.h; y++)
        for (int x = v.x; x < v.x + v.w; x++) g_fb(x, y) = (((x - v.x) / 20 + (y - v.y) / 20) & 1) ? 0xFF241A32 : 0xFF201628;
    drawImageFit(g_peek ? g_orig : g_cur, v);
    if (g_peek) drawText(g_fb, v.x + 16, v.y + 12, "ORIGINAL (LET GO OF TAB)", 2, C_YEL, true);

    fillRect(g_fb, 0, 0, g_fb.w, TOPH, 0xFF120C1C);
    fillRect(g_fb, 0, TOPH - 3, g_fb.w, 3, C_PINK);
    for (int i = 0; i < B_COUNT; i++) {
        Rect b = g_btn[i];
        bool hot = g_hoverBtn == i;
        uint32_t bc = i == B_CHAOS ? 0xFFC02060 : (i == B_RANDOM ? 0xFF7030A0 : 0xFF3A2C54);
        if (hot) bc = mixc(bc, 0xFFFFFFFF, .25f);
        fillRect(g_fb, b.x + 3, b.y + 3, b.w, b.h, 0xFF000000);
        fillRect(g_fb, b.x, b.y, b.w, b.h, bc);
        fillRect(g_fb, b.x, b.y, b.w, 2, mixc(bc, 0xFFFFFFFF, .35f));
        bool dis = (i == B_UNDO && g_undo.empty()) || (i == B_REDO && g_redo.empty());
        drawText(g_fb, b.x + 12, b.y + 10, kBtnLabel[i], 2, dis ? C_DIM : C_TEXT, !dis);
    }
    const char* logo = "FUNT";
    int lx = g_fb.w - textWidth(logo, 4) - 16;
    if (lx > g_btn[B_COUNT - 1].x + g_btn[B_COUNT - 1].w + 16) {
        DWORD t = GetTickCount();
        for (int i = 0; logo[i]; i++) {
            char s[2] = {logo[i], 0};
            uint32_t col = hsv2rgb((t % 4000) / 4000.f + i * .15f, .55f, 1);
            drawText(g_fb, lx + i * 24, 12 + ((i & 1) ? 0 : 2), s, 4, col, true);
        }
    }

    Rect L = listRect();
    fillRect(g_fb, L.x, L.y, L.w, L.h, C_PANEL);
    fillRect(g_fb, L.x + L.w - 3, L.y, 3, L.h, 0xFF120C1C);
    for (int i = 0; i < kNumEffects; i++) {
        int y = L.y + 8 + i * ITEMH - g_scroll;
        if (y < L.y || y + ITEMH - 2 > L.y + L.h) continue;
        bool hot = g_hover == i;
        if (hot) fillRect(g_fb, 6, y, LEFTW - 15, ITEMH - 2, C_PINK);
        else if (i == g_last) fillRect(g_fb, 6, y, LEFTW - 15, ITEMH - 2, 0xFF3E5A64);
        char num[8]; snprintf(num, sizeof num, "%02d", i + 1);
        drawText(g_fb, 10, y + 6, num, 2, hot ? 0xFF1C1428 : C_DIM);
        uint32_t nc = kEffects[i].original ? C_YEL : C_TEXT;
        drawText(g_fb, 52, y + 6, kEffects[i].name, 2, hot ? 0xFF1C1428 : (i == g_last ? C_TEAL : nc));
        if (kEffects[i].original) drawText(g_fb, LEFTW - 30, y + 6, "*", 2, hot ? 0xFF1C1428 : C_PINK);
    }
    int ms = maxScroll();
    if (ms > 0) {
        int th = std::max(30, L.h * L.h / (kNumEffects * ITEMH + 16));
        int ty = L.y + (L.h - th) * g_scroll / ms;
        fillRect(g_fb, L.x + L.w - 9, ty, 5, th, C_DIM);
    }

    int by = g_fb.h - BOTH;
    fillRect(g_fb, 0, by, g_fb.w, BOTH, 0xFF120C1C);
    fillRect(g_fb, 0, by, g_fb.w, 3, C_TEAL);
    char info[96];
    snprintf(info, sizeof info, "%dX%d  UNDO:%d", g_cur.w, g_cur.h, (int)g_undo.size());
    int iw = textWidth(info, 1);
    drawText(g_fb, g_fb.w - iw - 12, by + 12, info, 1, C_DIM);
    drawText(g_fb, g_fb.w - textWidth("HOLD TAB: PEEK AT ORIGINAL", 1) - 12, by + 28, "HOLD TAB: PEEK AT ORIGINAL", 1, C_DIM);
    int avail = g_fb.w - std::max(iw, textWidth("HOLD TAB: PEEK AT ORIGINAL", 1)) - 40;
    int tsc = fitScale(g_title.c_str(), avail, 2);
    drawText(g_fb, 14, by + 10, g_title.c_str(), tsc, C_YEL, true);
    int bsc = fitScale(g_blurb.c_str(), avail, 2);
    drawText(g_fb, 14, by + (bsc == 2 ? 31 : 35), g_blurb.c_str(), bsc, C_TEXT);

    if (!g_toast.empty() && GetTickCount() - g_toastTime < 2500) {
        int tw = textWidth(g_toast.c_str(), 2) + 24;
        int tx = v.x + (v.w - tw) / 2, ty = v.y + 16;
        fillRect(g_fb, tx + 4, ty + 4, tw, 32, 0xFF000000, .6f);
        fillRect(g_fb, tx, ty, tw, 32, C_TEAL);
        drawText(g_fb, tx + 12, ty + 10, g_toast.c_str(), 2, 0xFF1C1428);
    }
    if (g_busy) {
        fillRect(g_fb, v.x, v.y, v.w, v.h, 0xFF000000, .55f);
        const char* t = "COOKING...";
        drawTextCentered(g_fb, v.x + v.w / 2, v.y + v.h / 2 - 14, t, 4, C_YEL, true);
    }
}

static void present(HDC dc) {
    BITMAPINFO bi = {};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = g_fb.w; bi.bmiHeader.biHeight = -g_fb.h; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; bi.bmiHeader.biCompression = BI_RGB;
    SetDIBitsToDevice(dc, 0, 0, g_fb.w, g_fb.h, 0, 0, 0, g_fb.h, g_fb.p.data(), &bi, DIB_RGB_COLORS);
}
static void redrawNow() {
    render();
    HDC dc = GetDC(g_hw);
    present(dc);
    ReleaseDC(g_hw, dc);
}
static void toast(const char* s) { g_toast = s; g_toastTime = GetTickCount(); SetTimer(g_hw, 2, 2600, nullptr); InvalidateRect(g_hw, nullptr, FALSE); }

static void pushUndo() {
    g_undo.push_back(g_cur);
    if (g_undo.size() > 24) g_undo.erase(g_undo.begin());
    g_redo.clear();
}

static void setImage(const Image& im, const std::wstring& name) {
    if (!g_cur.empty()) pushUndo();
    g_cur = im; g_orig = im; g_fileName = name; g_last = -1;
    g_title = "FRESH PICTURE LOADED";
    g_blurb = "It looks normal. For now. Click an effect.";
    std::wstring t = L"FUNT - " + name;
    SetWindowTextW(g_hw, t.c_str());
}
static void openPath(const std::wstring& path) {
    Image im;
    if (!loadImage(path.c_str(), im)) { toast("COULDN'T READ THAT ONE"); return; }
    size_t sl = path.find_last_of(L"\\/");
    setImage(im, sl == std::wstring::npos ? path : path.substr(sl + 1));
    InvalidateRect(g_hw, nullptr, FALSE);
}

static uint64_t freshSeed() { LARGE_INTEGER q; QueryPerformanceCounter(&q); return (uint64_t)q.QuadPart * 2654435761ull + (++g_seedCounter) * 0x9E3779B97F4A7C15ull; }

static bool runEffect(int i, Image& im, uint64_t seed) {
    Rng R(seed);
    try { Image tmp = im; kEffects[i].fn(tmp, R); if (tmp.empty()) return false; fitMax(tmp); im = tmp; return true; }
    catch (...) { return false; }
}

static void applyEffect(int i) {
    if (g_cur.empty() || i < 0 || i >= kNumEffects) return;
    g_busy = true; redrawNow();
    Image im = g_cur;
    bool ok = runEffect(i, im, freshSeed());
    g_busy = false;
    if (!ok) { toast("THE EFFECT FELL OVER. TRY AGAIN?"); return; }
    pushUndo();
    g_cur = im; g_last = i;
    g_title = kEffects[i].name;
    g_blurb = kEffects[i].blurb;
    InvalidateRect(g_hw, nullptr, FALSE);
}
static void applyChaos() {
    if (g_cur.empty()) return;
    g_busy = true; redrawNow();
    Rng R(freshSeed());
    int n = R.i(3, 5);
    Image im = g_cur;
    std::string names;
    for (int k = 0; k < n; k++) {
        int e = R.i(0, kNumEffects - 1);
        if (runEffect(e, im, freshSeed())) { if (!names.empty()) names += " + "; names += kEffects[e].name; }
    }
    g_busy = false;
    pushUndo();
    g_cur = im; g_last = -1;
    g_title = "CHAOS!";
    g_blurb = names;
    InvalidateRect(g_hw, nullptr, FALSE);
}

static void doOpen() {
    wchar_t buf[MAX_PATH] = L"";
    OPENFILENAMEW of = {};
    of.lStructSize = sizeof of; of.hwndOwner = g_hw;
    of.lpstrFilter = L"Pictures\0*.png;*.jpg;*.jpeg;*.bmp;*.gif;*.tif;*.tiff;*.ico;*.jxr;*.webp;*.heic\0All files\0*.*\0";
    of.lpstrFile = buf; of.nMaxFile = MAX_PATH; of.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
    if (GetOpenFileNameW(&of)) openPath(buf);
}
static void doSave() {
    if (g_cur.empty()) return;
    wchar_t buf[MAX_PATH];
    std::wstring base = g_fileName;
    size_t dot = base.find_last_of(L'.');
    if (dot != std::wstring::npos) base = base.substr(0, dot);
    base += L"_funted.png";
    wcsncpy(buf, base.c_str(), MAX_PATH - 1); buf[MAX_PATH - 1] = 0;
    OPENFILENAMEW of = {};
    of.lStructSize = sizeof of; of.hwndOwner = g_hw;
    of.lpstrFilter = L"PNG\0*.png\0JPEG\0*.jpg\0BMP\0*.bmp\0";
    of.lpstrFile = buf; of.nMaxFile = MAX_PATH; of.lpstrDefExt = L"png"; of.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;
    if (GetSaveFileNameW(&of)) toast(saveImage(buf, g_cur) ? "SAVED. FRAME IT." : "SAVE FAILED");
}
static void doPaste() {
    Image im; std::wstring path;
    if (pasteImage(g_hw, im, path)) {
        if (!path.empty()) openPath(path);
        else { setImage(im, L"pasted"); toast("PASTED"); }
    } else toast("NO PICTURE ON THE CLIPBOARD");
    InvalidateRect(g_hw, nullptr, FALSE);
}
static void doUndo() { if (g_undo.empty()) return; g_redo.push_back(g_cur); g_cur = g_undo.back(); g_undo.pop_back(); g_title = "UNDONE"; g_blurb = "As if it never happened. It did though."; InvalidateRect(g_hw, nullptr, FALSE); }
static void doRedo() { if (g_redo.empty()) return; g_undo.push_back(g_cur); g_cur = g_redo.back(); g_redo.pop_back(); g_title = "REDONE"; g_blurb = "Back again, like a bad penny."; InvalidateRect(g_hw, nullptr, FALSE); }
static void doReset() { if (g_orig.empty()) return; pushUndo(); g_cur = g_orig; g_last = -1; g_title = "RESET"; g_blurb = "Back to the boring original."; InvalidateRect(g_hw, nullptr, FALSE); }
static void doRandom() { Rng R(freshSeed()); applyEffect(R.i(0, kNumEffects - 1)); }

static void pressButton(int b) {
    switch (b) {
    case B_OPEN: doOpen(); break;
    case B_PASTE: doPaste(); break;
    case B_SAVE: doSave(); break;
    case B_COPY: toast(copyImage(g_hw, g_cur) ? "COPIED TO CLIPBOARD" : "COPY FAILED"); break;
    case B_UNDO: doUndo(); break;
    case B_REDO: doRedo(); break;
    case B_RESET: doReset(); break;
    case B_RANDOM: doRandom(); break;
    case B_CHAOS: applyChaos(); break;
    }
}

static int itemAt(int x, int y) {
    Rect L = listRect();
    if (!L.hit(x, y) || x > LEFTW - 10) return -1;
    int i = (y - L.y - 8 + g_scroll) / ITEMH;
    if (y - L.y - 8 + g_scroll < 0 || i < 0 || i >= kNumEffects) return -1;
    return i;
}

static LRESULT CALLBACK WndProc(HWND hw, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_SIZE: {
        int w = LOWORD(lp), h = HIWORD(lp);
        if (w > 0 && h > 0) { g_fb = Image(w, h); g_scroll = std::min(g_scroll, maxScroll()); }
        InvalidateRect(hw, nullptr, FALSE);
        return 0;
    }
    case WM_GETMINMAXINFO: { MINMAXINFO* mm = (MINMAXINFO*)lp; mm->ptMinTrackSize.x = 900; mm->ptMinTrackSize.y = 500; return 0; }
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps; HDC dc = BeginPaint(hw, &ps);
        render(); present(dc);
        EndPaint(hw, &ps);
        return 0;
    }
    case WM_TIMER: InvalidateRect(hw, nullptr, FALSE); if (wp == 2) KillTimer(hw, 2); return 0;
    case WM_MOUSEMOVE: {
        int x = (short)LOWORD(lp), y = (short)HIWORD(lp);
        int h = itemAt(x, y), hb = -1;
        for (int i = 0; i < B_COUNT; i++) if (g_btn[i].hit(x, y)) hb = i;
        if (h != g_hover || hb != g_hoverBtn) { g_hover = h; g_hoverBtn = hb; InvalidateRect(hw, nullptr, FALSE); }
        TRACKMOUSEEVENT tme = {sizeof tme, TME_LEAVE, hw, 0};
        TrackMouseEvent(&tme);
        return 0;
    }
    case WM_MOUSELEAVE: g_hover = -1; g_hoverBtn = -1; InvalidateRect(hw, nullptr, FALSE); return 0;
    case WM_LBUTTONDOWN: {
        int x = (short)LOWORD(lp), y = (short)HIWORD(lp);
        for (int i = 0; i < B_COUNT; i++) if (g_btn[i].hit(x, y)) { pressButton(i); return 0; }
        int it = itemAt(x, y);
        if (it >= 0) applyEffect(it);
        return 0;
    }
    case WM_MOUSEWHEEL: {
        int d = GET_WHEEL_DELTA_WPARAM(wp);
        g_scroll = clampi(g_scroll - d * ITEMH * 3 / 120, 0, maxScroll());
        POINT pt = {(short)LOWORD(lp), (short)HIWORD(lp)}; ScreenToClient(hw, &pt);
        g_hover = itemAt(pt.x, pt.y);
        InvalidateRect(hw, nullptr, FALSE);
        return 0;
    }
    case WM_KEYDOWN: {
        bool ctrl = GetKeyState(VK_CONTROL) < 0;
        if (ctrl) {
            if (wp == 'O') doOpen();
            else if (wp == 'S') doSave();
            else if (wp == 'V') doPaste();
            else if (wp == 'C') pressButton(B_COPY);
            else if (wp == 'Z') doUndo();
            else if (wp == 'Y') doRedo();
            return 0;
        }
        if (wp == VK_TAB) { if (!g_peek) { g_peek = true; InvalidateRect(hw, nullptr, FALSE); } return 0; }
        if (wp == VK_SPACE || wp == 'R') doRandom();
        else if (wp == 'X') applyChaos();
        else if (wp == VK_UP) { g_scroll = clampi(g_scroll - ITEMH * 3, 0, maxScroll()); InvalidateRect(hw, nullptr, FALSE); }
        else if (wp == VK_DOWN) { g_scroll = clampi(g_scroll + ITEMH * 3, 0, maxScroll()); InvalidateRect(hw, nullptr, FALSE); }
        return 0;
    }
    case WM_KEYUP: if (wp == VK_TAB) { g_peek = false; InvalidateRect(hw, nullptr, FALSE); } return 0;
    case WM_DROPFILES: {
        HDROP hd = (HDROP)wp;
        wchar_t buf[MAX_PATH];
        if (DragQueryFileW(hd, 0, buf, MAX_PATH)) openPath(buf);
        DragFinish(hd);
        return 0;
    }
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(hw, msg, wp, lp);
}

/* ---------------------------------------------------------------- self test: renders every effect to a contact sheet */
static int selfTest(const std::wstring& dir, const std::wstring& input) {
    CreateDirectoryW(dir.c_str(), nullptr);
    Image src;
    if (input.empty() || !loadImage(input.c_str(), src)) src = makeDemo(800, 600);
    FILE* log = _wfopen((dir + L"\\times.txt").c_str(), L"w");
    const int TW = 320, TH = 240, LBL = 22, COLS = 6, PER = 30;
    int sheets = (kNumEffects + PER - 1) / PER;
    for (int s = 0; s < sheets; s++) {
        int n = std::min(PER, kNumEffects - s * PER);
        int rows = (n + COLS - 1) / COLS;
        Image sheet(COLS * TW, rows * (TH + LBL), 0xFF1C1428);
        for (int k = 0; k < n; k++) {
            int i = s * PER + k;
            Image im = src;
            DWORD t0 = GetTickCount();
            bool ok = runEffect(i, im, 1234 + i * 77);
            DWORD dt = GetTickCount() - t0;
            if (log) fprintf(log, "%02d %-24s %s %5lu ms  %dx%d\n", i + 1, kEffects[i].name, ok ? "ok  " : "FAIL", (unsigned long)dt, im.w, im.h);
            Image th = resizeImg(im, TW - 8, TH - 8);
            int ox = (k % COLS) * TW, oy = (k / COLS) * (TH + LBL);
            float sc = std::min((float)(TW - 8) / im.w, (float)(TH - 8) / im.h);
            th = resizeImg(im, std::max(1, (int)(im.w * sc)), std::max(1, (int)(im.h * sc)));
            for (int y = 0; y < th.h; y++) for (int x = 0; x < th.w; x++) sheet(ox + 4 + x, oy + 4 + y) = th(x, y);
            char lbl[64]; snprintf(lbl, sizeof lbl, "%02d %s", i + 1, kEffects[i].name);
            drawText(sheet, ox + 6, oy + TH + 4, lbl, 2, ok ? 0xFFFFF0C8 : 0xFFFF4040);
        }
        wchar_t name[64]; swprintf(name, 64, L"\\sheet%d.png", s + 1);
        saveImage((dir + name).c_str(), sheet);
    }
    g_fb = Image(1280, 800);
    g_cur = src; g_orig = src;
    layoutButtons();
    g_hover = 3; g_last = 1;
    g_title = kEffects[1].name; g_blurb = kEffects[1].blurb;
    render();
    saveImage((dir + L"\\ui.png").c_str(), g_fb);
    Image ft(900, 200, 0xFF1C1428);
    drawText(ft, 10, 10, "ABCDEFGHIJKLMNOPQRSTUVWXYZ 0123456789", 2, 0xFFFFF0C8);
    drawText(ft, 10, 40, ".,!?:;-+=/'\"()[]%*<>#&_@$^|", 2, 0xFFFFF0C8);
    drawText(ft, 10, 80, "THE QUICK BROWN FOX JUMPS", 4, 0xFFFFD640, true);
    drawText(ft, 10, 130, "OVER THE LAZY DOG 1234567890!", 3, 0xFF40DCC8, true);
    saveImage((dir + L"\\font.png").c_str(), ft);
    if (log) fclose(log);
    return 0;
}

int WINAPI wWinMain(HINSTANCE hi, HINSTANCE, PWSTR, int show) {
    SetProcessDPIAware();
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&g_wic));
    fontInit();
    int argc = 0;
    wchar_t** argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (argc >= 3 && wcscmp(argv[1], L"--selftest") == 0) return selfTest(argv[2], argc >= 4 ? argv[3] : L"");

    WNDCLASSEXW wc = {sizeof wc};
    wc.lpfnWndProc = WndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
    wc.lpszClassName = L"FuntWnd";
    RegisterClassExW(&wc);
    RECT r = {0, 0, 1400, 860};
    AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    g_hw = CreateWindowExW(WS_EX_ACCEPTFILES, L"FuntWnd", L"FUNT", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top, nullptr, nullptr, hi, nullptr);
    layoutButtons();
    g_cur = makeDemo(800, 600); g_orig = g_cur;
    if (argc >= 2) openPath(argv[1]);
    DragAcceptFiles(g_hw, TRUE);
    ShowWindow(g_hw, show);
    SetTimer(g_hw, 1, 150, nullptr);
    MSG m;
    while (GetMessageW(&m, nullptr, 0, 0)) { TranslateMessage(&m); DispatchMessageW(&m); }
    return 0;
}
