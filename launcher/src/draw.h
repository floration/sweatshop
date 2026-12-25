// Drawing on a back buffer: GDI+ for shapes and pictures, GDI for text. Sizes are given at 96 dpi and scaled.
#pragma once
#include "send.h"

namespace col {
const uint32_t bg = 0x171512, side = 0x1E1B17, card = 0x2A2621, cardHi = 0x363029, line = 0x3A342C, text = 0xF1EADC, dim = 0xA79D8C, faint = 0x7D7466,
  hot = 0xFF7A2F, hotHi = 0xFF9250, ink = 0x1B1209, good = 0x8CCB6E, bad = 0xFF6B5E, paper = 0xEFE6D0, paperInk = 0x2A2117, paperDim = 0x7C6F58;
}
static COLORREF cref(uint32_t c) { return RGB(c >> 16 & 255, c >> 8 & 255, c & 255); }
static Gdiplus::Color gcol(uint32_t c, int a = 255) { return Gdiplus::Color((BYTE)a, c >> 16 & 255, c >> 8 & 255, c & 255); }

enum Face { F_SMALL, F_BODY, F_BOLD, F_HEAD, F_BIG, F_COUNT };
struct Hit { RECT r; int id; int arg; };
struct Ui {
  HWND wnd = 0; float s = 1; HFONT font[F_COUNT] = {}; HDC dc = 0; HBITMAP bm = 0; int bw = 0, bh = 0; std::unique_ptr<Gdiplus::Graphics> g;
  std::vector<Hit> hits; POINT mouse = {-1, -1}; Hit down = {{}, 0, 0};
  int px(float v) const { return (int)lroundf(v * s); }
  void setDpi(int dpi) {
    s = dpi / 96.f; const float size[F_COUNT] = {12.5f, 14.5f, 14.5f, 18, 30}; const int wt[F_COUNT] = {400, 400, 600, 600, 700};
    for (int i = 0; i < F_COUNT; i++) { if (font[i]) DeleteObject(font[i]); font[i] = CreateFontW(-px(size[i]), 0, 0, 0, wt[i], 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, i == F_BIG ? L"Bahnschrift" : L"Segoe UI"); }
  }
  void begin(HDC screen, int w, int h) {
    if (!dc) dc = CreateCompatibleDC(screen);
    if (w != bw || h != bh || !bm) { g.reset(); HBITMAP n = CreateCompatibleBitmap(screen, max(1, w), max(1, h)); SelectObject(dc, n); if (bm) DeleteObject(bm); bm = n; bw = w; bh = h; }
    g.reset(new Gdiplus::Graphics(dc)); g->SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias); g->SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
    SetBkMode(dc, TRANSPARENT); hits.clear();
  }
  void end(HDC screen) { g->Flush(Gdiplus::FlushIntentionSync); BitBlt(screen, 0, 0, bw, bh, dc, 0, 0, SRCCOPY); }
  void rect(RECT r, uint32_t c, int a = 255) { Gdiplus::SolidBrush b(gcol(c, a)); g->FillRectangle(&b, (INT)r.left, (INT)r.top, (INT)(r.right - r.left), (INT)(r.bottom - r.top)); }
  void path(Gdiplus::GraphicsPath& p, RECT r, float rad) {
    float d = min(rad * s * 2, (float)min(r.right - r.left, r.bottom - r.top)), x = (float)r.left, y = (float)r.top, w = (float)(r.right - r.left), h = (float)(r.bottom - r.top); if (d < 1) d = 1;
    p.AddArc(x, y, d, d, 180, 90); p.AddArc(x + w - d, y, d, d, 270, 90); p.AddArc(x + w - d, y + h - d, d, d, 0, 90); p.AddArc(x, y + h - d, d, d, 90, 90); p.CloseFigure();
  }
  void box(RECT r, uint32_t c, float rad = 6, int a = 255) { Gdiplus::GraphicsPath p; path(p, r, rad); Gdiplus::SolidBrush b(gcol(c, a)); g->FillPath(&b, &p); }
  void frame(RECT r, uint32_t c, float rad = 6, float w = 1) { Gdiplus::GraphicsPath p; path(p, r, rad); Gdiplus::Pen b(gcol(c), w * s); g->DrawPath(&b, &p); }
  void text(RECT r, const Str& t, int f, uint32_t c, UINT fl = DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS) {
    g->Flush(Gdiplus::FlushIntentionSync); SelectObject(dc, font[f]); SetTextColor(dc, cref(c)); WStr w = wide(t); DrawTextW(dc, w.c_str(), (int)w.size(), &r, fl | DT_NOPREFIX);
  }
  int width(const Str& t, int f) { SelectObject(dc, font[f]); WStr w = wide(t); SIZE z; GetTextExtentPoint32W(dc, w.c_str(), (int)w.size(), &z); return z.cx; }
  int height(const Str& t, int f, int w) { SelectObject(dc, font[f]); WStr x = wide(t); RECT r = {0, 0, w, 0}; DrawTextW(dc, x.c_str(), (int)x.size(), &r, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX); return r.bottom; }
  bool over(RECT r) const { return PtInRect(&r, mouse); }
  void hit(RECT r, int id, int arg = 0) { hits.push_back({r, id, arg}); }
  Hit at(POINT p) const { for (size_t i = hits.size(); i-- > 0;) if (PtInRect(&hits[i].r, p)) return hits[i]; return {{}, 0, 0}; }
  // kind 0 plain, 1 the main one, 2 only text
  void button(RECT r, const Str& t, int id, int arg = 0, int kind = 0, bool on = true) {
    bool h = on && over(r); uint32_t c = kind == 1 ? (h ? col::hotHi : col::hot) : h ? col::cardHi : col::card;
    if (kind != 2 || h) box(r, on ? c : col::card);
    text(r, t, F_BOLD, !on ? col::faint : kind == 1 ? col::ink : col::text, DT_SINGLELINE | DT_VCENTER | DT_CENTER | DT_END_ELLIPSIS);
    if (on) hit(r, id, arg);
  }
  int buttonW(const Str& t) { return width(t, F_BOLD) + px(32); }
  void picture(Gdiplus::Bitmap& b, RECT r, bool cover, bool smooth = true) {
    float w = (float)(r.right - r.left), h = (float)(r.bottom - r.top), bw2 = (float)b.GetWidth(), bh2 = (float)b.GetHeight(), k = cover ? max(w / bw2, h / bh2) : min(w / bw2, h / bh2);
    if (!cover && k > 1 && !smooth) k = max(1.f, floorf(min(k, 12.f)));
    float dw = bw2 * k, dh = bh2 * k; auto st = g->Save();
    g->SetClip(Gdiplus::Rect(r.left, r.top, r.right - r.left, r.bottom - r.top), Gdiplus::CombineModeIntersect);
    g->SetInterpolationMode(k > 1 && !smooth ? Gdiplus::InterpolationModeNearestNeighbor : k < 0.9f ? Gdiplus::InterpolationModeHighQualityBilinear : Gdiplus::InterpolationModeBilinear);
    g->DrawImage(&b, Gdiplus::RectF(r.left + (w - dw) / 2, r.top + (h - dh) / 2, dw, dh)); g->Restore(st);
  }
};
static RECT R(int x, int y, int w, int h) { return {x, y, x + w, y + h}; }
static RECT inset(RECT r, int d) { return {r.left + d, r.top + d, r.right - d, r.bottom - d}; }

// Pictures from the repo, fetched when something first asks for them and kept on disk by their hash.
// The pictures that came with the launcher are inside the exe (src/pics.rc), so the list looks right before any download.
struct Pics {
  std::shared_ptr<Gdiplus::Bitmap> built(const Str& name, int maxW) {
    Str key = "exe:" + name + (maxW ? "s" : "");
    { Lock l(m); auto i = have.find(key); if (i != have.end()) return i->second; }
    std::shared_ptr<Gdiplus::Bitmap> b; HRSRC r = FindResourceW(0, wide("P_" + replaceAll(name, "-", "_")).c_str(), (LPCWSTR)RT_RCDATA);
    if (r) { b = decode(Str((const char*)LockResource(LoadResource(0, r)), SizeofResource(0, r))); if (b && maxW) b = shrink(b, maxW); }
    Lock l(m); have[key] = b; return b;
  }
  static std::shared_ptr<Gdiplus::Bitmap> shrink(std::shared_ptr<Gdiplus::Bitmap> b, int maxW) {
    if ((int)b->GetWidth() <= maxW) return b;
    int h = max(1, (int)(b->GetHeight() * (float)maxW / b->GetWidth())); auto t = std::make_shared<Gdiplus::Bitmap>(maxW, h, PixelFormat32bppPARGB);
    Gdiplus::Graphics q(t.get()); q.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic); q.DrawImage(b.get(), 0, 0, maxW, h); return t;
  }
  std::map<Str, std::shared_ptr<Gdiplus::Bitmap>> have; std::set<Str> asked; std::mutex m;
  std::shared_ptr<Gdiplus::Bitmap> get(const RepoFile& f, int maxW = 0) {
    Str key = f.sha + (maxW ? "s" : "");
    { Lock l(m); auto i = have.find(key); if (i != have.end()) return i->second; if (!asked.insert(key).second) return nullptr; }
    Str commit; { Lock l(g_cat.m); commit = g_cat.commit; }
    push([this, f, key, commit, maxW] {
      Str d; WStr p = homePath("cache/pics/" + f.sha); std::shared_ptr<Gdiplus::Bitmap> b;
      if (!readFile(p, d) || gitSha(d.data(), d.size()) != f.sha) { Reply r = http("GET", rawUrl(commit, f.path)); if (r.ok()) { d = r.body; writeFile(p, d); } else d.clear(); }
      if (!d.empty()) b = decode(d);
      if (b && maxW) b = shrink(b, maxW);
      { Lock l(m); if (b) have[key] = b; else if (d.empty()) asked.erase(key); }
      if (b) refresh();
    });
    return nullptr;
  }
} g_pics;
