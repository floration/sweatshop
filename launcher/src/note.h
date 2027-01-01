// The note window: the game's frozen frame with things you can pick on it, the game's files, and the note itself.
#pragma once
#include "draw.h"
#include "look.h"

static Str g_toast; static ULONGLONG g_toastAt;
static const char* HOTKEYS[] = {"F8", "F9", "Pause", "Ctrl+Shift+P"};
static Str hotkeyName() { Str k = g_set.get("hotkey", "F8"); for (auto* h : HOTKEYS) if (k == h) return k; return "F8"; }
static void drawToast(Ui& u, int w, int h) {
  if (g_toast.empty() || GetTickCount64() - g_toastAt > 6000) return;
  int tw = min(u.width(g_toast, F_BOLD) + u.px(36), w - u.px(40)); RECT r = R((w - tw) / 2, h - u.px(64), tw, u.px(40));
  u.box(r, col::text, 8); u.text(inset(r, u.px(10)), g_toast, F_BOLD, col::ink, DT_SINGLELINE | DT_VCENTER | DT_CENTER | DT_END_ELLIPSIS);
}
static Str editText(HWND e) { int n = GetWindowTextLengthW(e); WStr w(n + 1, 0); w.resize(GetWindowTextW(e, &w[0], n + 1)); return replaceAll(utf8(w), "\r\n", "\n"); }
static HWND makeEdit(HWND p, DWORD style, int id, const wchar_t* cue) {
  HWND e = CreateWindowExW(0, L"EDIT", L"", WS_CHILD | WS_TABSTOP | style, 0, 0, 10, 10, p, (HMENU)(INT_PTR)id, GetModuleHandleW(0), 0);
  if (cue) SendMessageW(e, 0x1501 /*EM_SETCUEBANNER*/, TRUE, (LPARAM)cue);
  return e;
}
static void place(HWND e, RECT r, HFONT f, bool show = true) {
  RECT c; GetWindowRect(e, &c); MapWindowPoints(0, GetParent(e), (POINT*)&c, 2);
  if (!EqualRect(&c, &r)) MoveWindow(e, r.left, r.top, r.right - r.left, r.bottom - r.top, TRUE);
  if ((HFONT)SendMessageW(e, WM_GETFONT, 0, 0) != f) SendMessageW(e, WM_SETFONT, (WPARAM)f, TRUE);
  if (((GetWindowLongW(e, GWL_STYLE) & WS_VISIBLE) != 0) != show) ShowWindow(e, show ? SW_SHOWNA : SW_HIDE);
}

struct Item { int id = 0; bool busy = false; std::vector<std::shared_ptr<Shape>> shapes; int shape = -1, choice = 0; std::vector<Option> found; Str drawn, drawnMore; bool file = false; RECT r = {}; int sx = 0, sy = 0, level = -1; Str path, label; RepoFile src; std::shared_ptr<Gdiplus::Bitmap> mask, thumb; };
struct NoteWin {
  HWND wnd = 0; Ui u; HWND eNote = 0, eName = 0, eFind = 0; HBRUSH paper = 0, dark = 0;
  Str dest;      // whose channel gets it
  Str id, folder, title, sha; Image frame; std::shared_ptr<Gdiplus::Bitmap> frameBm, shown; int shownW = 0; Picker pick;
  std::vector<Item> items; int sel = -1, tab = 0, scroll = 0, listScroll = 0; bool dragging = false, moved = false; POINT from = {}, to = {}; RECT view = {}, imgRect = {};
  std::vector<RepoFile> files, shownFiles; Str find; int preview = -1; bool setting = false; int rowsTall = 0;
  std::function<void()> onClose; std::shared_ptr<Look> look; int busy = 0, sendAfter = 0, nextId = 1;      // busy: how many answers from the workers are still to come
  enum { H_TAB = 1, H_ITEM, H_DROP, H_SEND, H_LATER, H_BACK, H_FILE, H_ADDFILE, H_PLAY, H_FOLDER, H_NEXT };

  bool open() const { return wnd != 0; }
  void show(const Str& gid, const Str& gfolder, const Str& gtitle, const Image& f, HMONITOR mon, std::shared_ptr<Look> lk = nullptr, const Str& to = "") {
    if (wnd) close(); dest = to.empty() ? gfolder : to; look = lk; busy = sendAfter = 0;
    id = gid; folder = gfolder; title = gtitle; frame = f; items.clear(); sel = -1; scroll = listScroll = 0; find.clear(); preview = -1; shown.reset(); dragging = false;
    frameBm.reset(); if (!frame.empty()) { frameBm = asBitmap(frame); pick.load(frame); }
    tab = frame.empty() ? 1 : 0; sha.clear(); files.clear();
    { Lock l(g_cat.m); for (auto& g : g_cat.games) if (g->id == id) sha = g->have;
      for (auto& x : g_cat.files) if (startsWith(x.path, folder + "/") && baseName(x.path)[0] != '.' && !endsWith(x.path, ".exe") && !endsWith(x.path, ".bat") && x.path.find("/vkheaders/") == Str::npos && x.path.find("/spv/") == Str::npos) files.push_back(x); }
    auto rank = [](const Str& p) { Str e = extOf(p); const char* order[] = {"png jpg gif bmp", "wav mp3 ogg mid", "glb fbx obj", "ttf otf fnt", "frag vert comp glsl hlsl"}; for (int i = 0; i < 5; i++) if (!e.empty() && strstr(order[i], e.c_str())) return i; return 9; };
    std::stable_sort(files.begin(), files.end(), [&](const RepoFile& a, const RepoFile& b) { return rank(a.path) < rank(b.path); });
    filter();
    static ATOM cls = 0;
    if (!cls) { WNDCLASSW c = {}; c.lpfnWndProc = proc; c.hInstance = GetModuleHandleW(0); c.hCursor = LoadCursorW(0, (LPCWSTR)IDC_ARROW); c.lpszClassName = L"SweatshopNote"; c.hIcon = LoadIconW(c.hInstance, (LPCWSTR)1); cls = RegisterClassW(&c); }
    if (!paper) { paper = CreateSolidBrush(cref(0xFBF5E6)); dark = CreateSolidBrush(cref(col::card)); }
    WStr t = wide((dest == MEMO ? "Idea for " : "Note for ") + title);
    if (frame.empty()) {
      RECT m; GetWindowRect(g_main, &m); wnd = CreateWindowExW(0, L"SweatshopNote", t.c_str(), WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, m.left + 40, m.top + 40, max<int>(900, m.right - m.left - 80), max<int>(600, m.bottom - m.top - 80), 0, 0, GetModuleHandleW(0), this);
    } else {
      MONITORINFO mi = {}; mi.cbSize = sizeof mi; GetMonitorInfoW(mon, &mi); RECT m = mi.rcMonitor;
      wnd = CreateWindowExW(WS_EX_TOPMOST, L"SweatshopNote", t.c_str(), WS_POPUP | WS_CLIPCHILDREN, m.left, m.top, m.right - m.left, m.bottom - m.top, 0, 0, GetModuleHandleW(0), this);
    }
    ShowWindow(wnd, SW_SHOW); SetForegroundWindow(wnd); UpdateWindow(wnd); SetFocus(eNote);
    if (look) ask(0, nullptr);
  }
  void close() { if (!wnd) return; if (sendAfter) { busy = 0; save(sendAfter == 1); } DestroyWindow(wnd); }

  // ---- what the click landed on, from the game itself ----
  void ask(int id, std::shared_ptr<Shape> s) {
    busy++; auto l = look; HWND w = wnd; push([l, w, id, s] { auto* p = new Pick; p->id = id; p->look = l; if (id && s) l->read(*s, *p); else if (l->waitSource()) { Lock k(l->m); l->needState(); } if (!PostMessageW(w, WM_APP_LOOK, 0, (LPARAM)p)) delete p; });
  }
  void answer(Pick* p) {
    if (p->look != look) return; busy--; for (auto& i : items) if (i.id && i.id == p->id) { i.busy = false; i.found = p->found; i.drawn = p->drawn; i.drawnMore = p->detail; i.choice = 0; }
    if (!busy && sendAfter) { bool s = sendAfter == 1; sendAfter = 0; save(s); } InvalidateRect(wnd, 0, FALSE);
  }
  // Everything that could be meant by a click, nearest first: the shape on top, flat ones under it, the line it's in, its whole draw, then the same for the 3D scene underneath.
  bool trace(Item& i, POINT a) {
    if (!look || !look->cap.ok) return false; double top = 0; for (bool world : {false, true}) for (int l = 0; l < 3; l++) { auto s = std::make_shared<Shape>(); if (!hitTest(look->cap, a.x + 0.5, a.y + 0.5, frame.w, frame.h, world, *s)) break; growShape(look->cap, *s, l); if (!s->area) continue; bool dup = false; for (auto& o : i.shapes) dup |= o->draw == s->draw && o->area == s->area; if (dup) continue; i.shapes.push_back(s); if (!l && !world) { int ix, iy; toImage(look->cap, look->cap.j["images"].a[s->img], a.x + 0.5, a.y + 0.5, frame.w, frame.h, ix, iy); for (auto& b : under(look->cap, *s, ix, iy)) i.shapes.push_back(b); } }
    if (i.shapes.empty()) return false; i.shape = 0; auto part = [](const Shape& s) { return s.area / ((double)s.w * s.h); }; top = part(*i.shapes[0]); if (top > 0.4) for (size_t k = 1; k < i.shapes.size(); k++) if (part(*i.shapes[k]) < 0.3) { i.shape = (int)k; break; }
    return true;
  }
  void useShape(Item& i) {
    auto& s = *i.shapes[i.shape]; auto& im = look->cap.j["images"].a[s.img]; std::vector<uint8_t> m((size_t)pick.w * pick.h, 0); double x0, y0, x1, y1; toWindow(look->cap, im, s.x0, s.y0, frame.w, frame.h, x0, y0); toWindow(look->cap, im, s.x1 + 1, s.y1 + 1, frame.w, frame.h, x1, y1);
    i.r = {max<LONG>(0, (LONG)floor(x0)), max<LONG>(0, (LONG)floor(y0)), min<LONG>(frame.w, (LONG)ceil(x1)), min<LONG>(frame.h, (LONG)ceil(y1))};
    for (int y = 0; y < pick.h; y++) for (int x = 0; x < pick.w; x++) { int ix, iy; if (toImage(look->cap, im, (x + 0.5) * pick.k, (y + 0.5) * pick.k, frame.w, frame.h, ix, iy) && s.mask[(size_t)iy * s.w + ix]) m[(size_t)y * pick.w + x] = 1; }
    paintMask(i, m); i.id = nextId++; i.busy = true; i.found.clear(); i.drawn.clear(); i.drawnMore.clear(); ask(i.id, i.shapes[i.shape]);
  }
  Str contextText() {
    Str o = title + " (" + folder + ")" + (sha.empty() ? "" : ", exe " + sha) + "\n"; { Lock l(g_cat.m); o += "Repo at " + g_cat.commit + "\n"; } SYSTEMTIME t; GetLocalTime(&t); o += fmt("%04d-%02d-%02d %02d:%02d:%02d, window %dx%d\n\n", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond, frame.w, frame.h);
    Str n = trim(editText(eNote)); if (!n.empty()) o += "THE NOTE\n" + n + "\n\n";
    for (size_t k = 0; k < items.size(); k++) { Item& i = items[k]; Str nm = trim(i.label); o += fmt("PICK %d", (int)k + 1) + (nm.empty() ? "" : ": " + nm) + "\n"; if (i.file) { o += "File " + i.path + "\n\n"; continue; }
      o += fmt("On screen at %d,%d, %dx%d (%d.png)\n", (int)i.r.left, (int)i.r.top, (int)(i.r.right - i.r.left), (int)(i.r.bottom - i.r.top), (int)k + 1); if (!i.drawnMore.empty()) o += "\nHow it was drawn\n" + i.drawnMore;
      if (i.found.empty()) o += i.shapes.empty() ? "\nNo separate shape was drawn there, so this pick goes by colour.\n" : "\nNo object in the game's memory stood at that spot.\n";
      else for (size_t q = 0; q < i.found.size(); q++) { auto& f = i.found[(i.choice + q) % i.found.size()]; o += (q ? "\nAlso near that spot\n" : "\nThe object in the game's memory that stands there\n") + f.detail; } o += "\n"; }
    if (look) { if (look->cap.ok) o += "EVERYTHING DRAWN IN THIS FRAME\n" + look->drawList() + "\n"; if (!look->why.empty()) o += look->why + "\n\n"; o += "THE GAME'S STATE\n" + (busy || look->stateText.empty() ? Str("Nothing in its memory could be recognised for certain.\n") : look->stateText); }
    o += "\nObjects are matched to clicks by position, and named with the source in the repo. If the game was built from other source, fields can be off.\n"; return o;
  }
  void filter() { shownFiles.clear(); Str q = lower(find); for (auto& f : files) if (q.empty() || lower(f.path).find(q) != Str::npos) shownFiles.push_back(f); scroll = 0; preview = shownFiles.empty() ? -1 : min(preview, (int)shownFiles.size() - 1); }

  // frame pixels <-> window pixels
  float zoom() const { return frame.w ? (float)(imgRect.right - imgRect.left) / frame.w : 1; }
  POINT toFrame(POINT p) const { float z = zoom(); return {min<LONG>(frame.w - 1, max<LONG>(0, (LONG)((p.x - imgRect.left) / z))), min<LONG>(frame.h - 1, max<LONG>(0, (LONG)((p.y - imgRect.top) / z)))}; }
  RECT toView(RECT r) const { float z = zoom(); return {(LONG)(imgRect.left + r.left * z), (LONG)(imgRect.top + r.top * z), (LONG)(imgRect.left + r.right * z), (LONG)(imgRect.top + r.bottom * z)}; }

  void regrow(Item& i) {
    std::vector<uint8_t> m; int area; i.r = pick.grow(i.sx, i.sy, i.level, m, area);
    i.r.right = min<LONG>(i.r.right, frame.w); i.r.bottom = min<LONG>(i.r.bottom, frame.h); paintMask(i, m);
  }
  void paintMask(Item& i, const std::vector<uint8_t>& m) {
    int w = pick.w, h = pick.h;
    auto b = std::make_shared<Gdiplus::Bitmap>(w, h, PixelFormat32bppPARGB); Gdiplus::BitmapData d; Gdiplus::Rect all(0, 0, w, h);
    if (b->LockBits(&all, Gdiplus::ImageLockModeWrite, PixelFormat32bppPARGB, &d) == Gdiplus::Ok) {
      for (int y = 0; y < h; y++) { uint32_t* o = (uint32_t*)((BYTE*)d.Scan0 + y * d.Stride);
        for (int x = 0; x < w; x++) { size_t p = (size_t)y * w + x; bool in = m[p], edge = in && (!x || !y || x == w - 1 || y == h - 1 || !m[p - 1] || !m[p + 1] || !m[p - w] || !m[p + w]); o[x] = edge ? 0xFF000000 | col::hot : in ? 0x40401F0C : 0; } }
      b->UnlockBits(&d);
    }
    i.mask = b; thumb(i);
  }
  void thumb(Item& i) { RECT r = i.r; InflateRect(&r, 4, 4); Image c = crop(frame, r); if (c.empty()) return; auto src = asBitmap(c); i.thumb = std::make_shared<Gdiplus::Bitmap>(c.w, c.h, PixelFormat32bppPARGB); Gdiplus::Graphics q(i.thumb.get()); q.DrawImage(src.get(), 0, 0, c.w, c.h); }
  void select(int i) { sel = i; setting = true; SetWindowTextW(eName, i >= 0 ? wide(items[i].label).c_str() : L""); setting = false; InvalidateRect(wnd, 0, FALSE); }
  void add(Item i) { if (items.size() >= 8) { g_toast = "Eight things is the most one note can carry"; g_toastAt = GetTickCount64(); InvalidateRect(wnd, 0, FALSE); return; } items.push_back(i); select((int)items.size() - 1); }
  void drop(int i) { items.erase(items.begin() + i); select(items.empty() ? -1 : min(i, (int)items.size() - 1)); }

  Str message() {
    Str o = Str(dest == MEMO ? "Idea for " : "") + "**" + title + "** (`" + folder + "`" + (sha.empty() || dest == MEMO ? "" : ", build " + sha.substr(0, 7)) + ")\n", t = trim(editText(eNote)); if (!t.empty()) o += t + "\n";
    for (size_t k = 0; k < items.size(); k++) {
      Item& i = items[k]; Str n = trim(i.label); o += "\n" + std::to_string(k + 1) + ". " + (n.empty() ? "" : n + ": ");
      if (i.file) o += "`" + i.path + "`"; else o += "on screen at " + std::to_string(i.r.left) + "," + std::to_string(i.r.top) + ", " + std::to_string(i.r.right - i.r.left) + "x" + std::to_string(i.r.bottom - i.r.top) + " (" + std::to_string(k + 1) + ".png)";
      if (!i.found.empty()) o += "\n   " + i.found[i.choice].brief; if (!i.drawn.empty()) o += "\n   drawn with " + i.drawn;
    }
    // whatever room Discord leaves goes to the objects' own fields; context.txt has all of it
    int left = 0; for (auto& i : items) left += !i.found.empty(); for (size_t k = 0; k < items.size(); k++) if (!items[k].found.empty()) {
      int room = (1900 - (int)utf8Len(o)) / left--; if (room < 160) break; Str d = replaceAll(items[k].found[items[k].choice].dump, "```", "~~~"); if ((int)d.size() > room - 40) { d = d.substr(0, room - 60); d = d.substr(0, d.rfind('\n')) + "\n  ... more in context.txt"; } o += "\n```\n" + std::to_string(k + 1) + ". " + d + "\n```"; }
    return trim(o);
  }
  bool blank() { return items.empty() && trim(editText(eNote)).empty(); }
  void save(bool send) {
    if (blank()) return; if (busy) { sendAfter = send ? 1 : 2; say("Reading the game's memory first"); return; }
    std::vector<NoteFile> out;
    if (!frame.empty()) {
      Gdiplus::Bitmap b(frame.w, frame.h, PixelFormat32bppRGB); Ui t; { Gdiplus::Graphics g(&b); g.DrawImage(frameBm.get(), 0, 0, frame.w, frame.h); marks(g, 1, 0, 0, max(1.f, frame.w / 1280.f), false); }
      out.push_back({"screen.jpg", encode(b, true)});
      for (size_t k = 0; k < items.size(); k++) if (!items[k].file && items[k].thumb) {
        auto& s = *items[k].thumb; int w = s.GetWidth(), h = s.GetHeight(), z = max(1, min(8, 240 / max(w, h)));
        Gdiplus::Bitmap c(w * z, h * z, PixelFormat32bppRGB); { Gdiplus::Graphics g(&c); g.SetInterpolationMode(Gdiplus::InterpolationModeNearestNeighbor); g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf); g.DrawImage(&s, 0, 0, w * z, h * z); }
        out.push_back({std::to_string(k + 1) + ".png", encode(c, false)});
      }
    }
    if (look) out.push_back({"context.txt", contextText()});
    if (saveNote(folder, dest, title, message(), out).empty()) { say("Couldn't save the note in " + utf8(homePath("notes"))); return; }
    items.clear(); select(-1); SetWindowTextW(eNote, L""); SetFocus(eNote);
    refresh(); if (send && !hookFor(dest).empty()) { say("Sending"); sendWaiting(false); } else say("Saved. It's in your notes");
  }
  void say(const Str& s) { g_toast = s; g_toastAt = GetTickCount64(); InvalidateRect(wnd, 0, FALSE); }

  void marks(Gdiplus::Graphics& g, float z, float ox, float oy, float s, bool selHi) {
    Gdiplus::FontFamily ff(L"Segoe UI"); Gdiplus::Font font(ff.IsAvailable() ? &ff : Gdiplus::FontFamily::GenericSansSerif(), 13 * s, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::StringFormat sf; sf.SetAlignment(Gdiplus::StringAlignmentCenter); sf.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    for (size_t k = 0; k < items.size(); k++) {
      Item& i = items[k]; if (i.file) continue;
      float x = ox + i.r.left * z, y = oy + i.r.top * z, w = (i.r.right - i.r.left) * z, h = (i.r.bottom - i.r.top) * z;
      if (i.mask) { g.SetInterpolationMode(Gdiplus::InterpolationModeNearestNeighbor); float q = pick.k * z; g.DrawImage(i.mask.get(), Gdiplus::RectF(ox, oy, pick.w * q, pick.h * q)); }
      Gdiplus::Pen under(gcol(0, 150), 4 * s), pen(gcol(selHi && (int)k == sel ? col::text : col::hot), 2 * s); g.DrawRectangle(&under, x, y, w, h); g.DrawRectangle(&pen, x, y, w, h);
      Gdiplus::RectF t(x - 1 * s, max(oy, y - 20 * s), 20 * s, 20 * s); Gdiplus::SolidBrush b(gcol(col::hot)), ink(gcol(col::ink)); g.FillRectangle(&b, t); g.DrawString(std::to_wstring(k + 1).c_str(), -1, &font, t, &sf, &ink);
    }
  }

  void paint(HDC dc) {
    RECT c; GetClientRect(wnd, &c); int W = c.right, H = c.bottom; u.begin(dc, W, H); u.rect(c, col::bg);
    int pw = min(u.px(400), W * 45 / 100), top = u.px(56), pad = u.px(16), left = W - pw;
    int x = pad;
    const char* tabs[2] = {"Screen", "Game files"};
    for (int i = frame.empty() ? 1 : 0; i < 2; i++) { int w = u.buttonW(tabs[i]); RECT r = R(x, u.px(12), w, u.px(32)); if (tab == i) u.box(r, col::cardHi); u.button(r, tabs[i], H_TAB, i, 2); if (tab == i) u.rect(R(x + u.px(12), r.bottom, w - u.px(24), u.px(2)), col::hot); x += w + u.px(8); }
    u.text(R(x + u.px(8), u.px(12), left - x - pad, u.px(32)), tab == 0 ? look && look->cap.ok ? "Click a thing to see what it is in the game, scroll to pick more or less, or drag a box" : "Click a thing to pick it, scroll to grow or shrink the pick, or drag a box" : "Pick the picture, sound or shader the note is about", F_SMALL, col::dim);
    view = {pad, top, left - pad, H - pad};
    if (tab == 0) paintScreen(); else paintFiles();
    paintPaper(R(left, 0, pw, H));
    bool f = tab == 1; place(eFind, inset(R(view.left, view.top, min<LONG>(u.px(360), (view.right - view.left) / 2), u.px(36)), u.px(9)), u.font[F_BODY], f);
    drawToast(u, left, H); u.end(dc);
  }
  void paintScreen() {
    float z = min((view.right - view.left) / (float)frame.w, (view.bottom - view.top) / (float)frame.h); int w = max(1, (int)(frame.w * z)), h = max(1, (int)(frame.h * z));
    imgRect = R(view.left + (view.right - view.left - w) / 2, view.top + (view.bottom - view.top - h) / 2, w, h);
    if (!shown || shownW != w) { shown = std::make_shared<Gdiplus::Bitmap>(w, h, PixelFormat32bppRGB); shownW = w; Gdiplus::Graphics q(shown.get()); q.SetInterpolationMode(z < 1 ? Gdiplus::InterpolationModeHighQualityBicubic : Gdiplus::InterpolationModeNearestNeighbor); q.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf); q.DrawImage(frameBm.get(), 0, 0, w, h); }
    u.g->DrawImage(shown.get(), (INT)imgRect.left, (INT)imgRect.top, w, h);
    auto st = u.g->Save(); u.g->SetClip(Gdiplus::Rect(imgRect.left, imgRect.top, w, h)); marks(*u.g, z, (float)imgRect.left, (float)imgRect.top, u.s, true);
    if (dragging && moved) { Gdiplus::Pen p(gcol(col::hot), 2 * u.s); u.g->DrawRectangle(&p, (INT)min(from.x, to.x), (INT)min(from.y, to.y), (INT)abs(to.x - from.x), (INT)abs(to.y - from.y)); }
    u.g->Restore(st);
  }
  void paintFiles() {
    int lw = min<int>(u.px(360), (view.right - view.left) / 2); RECT find_ = R(view.left, view.top, lw, u.px(36)); u.box(find_, col::card);
    RECT list = {view.left, find_.bottom + u.px(8), view.left + lw, view.bottom}; int rh = u.px(30), n = (list.bottom - list.top) / rh; rowsTall = n;
    scroll = max(0, min(scroll, (int)shownFiles.size() - n));
    if (shownFiles.empty()) u.text(R(list.left, list.top, lw, rh), files.empty() ? "This one has no separate files" : "No files match", F_BODY, col::dim);
    for (int i = 0; i < n && i + scroll < (int)shownFiles.size(); i++) {
      auto& f = shownFiles[i + scroll]; RECT r = R(list.left, list.top + i * rh, lw, rh - u.px(2)); bool on = preview == i + scroll;
      if (on || u.over(r)) u.box(r, on ? col::cardHi : col::card, 4);
      Str rel = f.path.substr(folder.size() + 1), b = baseName(rel), d = rel.substr(0, rel.size() - b.size()); int bw = min(u.width(b, F_BODY) + u.px(10), lw - u.px(16));
      u.text(R(r.left + u.px(8), r.top, bw, rh - 2), b, F_BODY, col::text); if (lw - bw > u.px(60)) u.text(R(r.left + u.px(8) + bw, r.top, lw - bw - u.px(16), rh - 2), d, F_SMALL, col::faint, DT_SINGLELINE | DT_VCENTER | DT_RIGHT | DT_PATH_ELLIPSIS);
      u.hit(r, H_FILE, i + scroll);
    }
    if (preview < 0) return;
    auto& f = shownFiles[preview]; Str e = extOf(f.path); RECT p = {list.right + u.px(16), view.top, view.right, view.bottom - u.px(56)};
    if (p.right - p.left < u.px(80)) return;
    u.box(p, col::side);
    if (e == "png" || e == "jpg" || e == "gif" || e == "bmp") { auto b = g_pics.get(f); if (b) u.picture(*b, inset(p, u.px(16)), false, false); else u.text(p, "Loading", F_BODY, col::dim, DT_SINGLELINE | DT_CENTER | DT_VCENTER); }
    else u.text(inset(p, u.px(16)), f.path, F_BODY, col::dim, DT_WORDBREAK | DT_CENTER);
    int bw = u.buttonW("Add to the note"); u.button(R(p.left, view.bottom - u.px(40), bw, u.px(36)), "Add to the note", H_ADDFILE, 0, 1);
    if (e == "wav" || e == "mp3") u.button(R(p.left + bw + u.px(8), view.bottom - u.px(40), u.buttonW("Listen"), u.px(36)), "Listen", H_PLAY);
  }
  void paintPaper(RECT r) {
    u.rect(r, col::paper); int pad = u.px(18), x = r.left + pad, w = r.right - r.left - pad * 2, y = u.px(14);
    u.text(R(x, y, w, u.px(28)), title, F_HEAD, col::paperInk); y += u.px(28);
    Str to = whereTo(dest); bool idea = dest == MEMO;
    u.text(R(x, y, w, u.px(20)), to.empty() ? idea ? "No link to " + channelName(MEMO) + " yet, so ideas stay on this PC" : Str("No Discord link yet, so notes stay on this PC") : "Goes to " + to + (idea ? " as an idea" : ""), F_SMALL, col::paperDim); y += u.px(30);
    int foot = r.bottom - u.px(18) - u.px(40) * 2 - u.px(8), rh = u.px(48), show = (int)items.size(), room = max(1, (int)((foot - y - u.px(190)) / rh));
    listScroll = max(0, min(listScroll, show - room)); int seen = min(show, room);
    for (int k = 0; k < seen; k++) {
      int n = k + listScroll; Item& i = items[n]; RECT q = R(x, y + k * rh, w, rh - u.px(6)); u.box(q, n == sel ? 0xFBF5E6 : 0xE3D8BD, 4); if (n == sel) u.frame(q, col::hot, 4, 1.5f);
      RECT t = R(q.left + u.px(4), q.top + u.px(4), u.px(48), q.bottom - q.top - u.px(8)); u.box(t, 0x2A2117, 3); auto b = i.thumb; if (i.file && !b) { Str e = extOf(i.path); if (e == "png" || e == "jpg" || e == "gif" || e == "bmp") b = g_pics.get(i.src); if (!b) u.text(t, e, F_SMALL, col::text, DT_SINGLELINE | DT_CENTER | DT_VCENTER); }
      if (b) u.picture(*b, inset(t, u.px(2)), false, true);
      RECT d = R(q.right - u.px(32), q.top + (q.bottom - q.top - u.px(26)) / 2, u.px(26), u.px(26));
      Str name = trim(i.label); if (name.empty()) name = i.file ? baseName(i.path) : "Unnamed";
      u.hit(q, H_ITEM, n); Str sub = i.busy ? "Looking in the game's memory" : !i.found.empty() ? i.found[i.choice].brief : i.drawn; int half_ = (q.bottom - q.top) / 2;
      if (sub.empty()) u.text(R(t.right + u.px(8), q.top, d.left - t.right - u.px(12), q.bottom - q.top), std::to_string(n + 1) + ". " + name, F_BODY, col::paperInk);
      else { u.text(R(t.right + u.px(8), q.top + u.px(2), d.left - t.right - u.px(12), half_), std::to_string(n + 1) + ". " + name, F_BODY, col::paperInk); u.text(R(t.right + u.px(8), q.top + half_ - u.px(2), d.left - t.right - u.px(12), half_), sub, F_SMALL, col::paperDim); }
      u.text(d, "\xC3\x97", F_HEAD, u.over(d) ? 0xC03A1E : col::paperDim, DT_SINGLELINE | DT_CENTER | DT_VCENTER); u.hit(d, H_DROP, n);
    }
    y += seen * rh; bool named = sel >= 0;
    if (named) { u.text(R(x, y, w, u.px(20)), "What " + std::to_string(sel + 1) + " is called", F_SMALL, col::paperDim); y += u.px(22); RECT b = R(x, y, w, u.px(34)); u.box(b, 0xFBF5E6, 4); u.frame(b, 0xCDBF9E, 4); place(eName, inset(b, u.px(8)), u.font[F_BODY]); y += u.px(44);
      Item& i = items[sel]; if (!i.found.empty() || !i.drawn.empty() || (!i.file && look && !look->why.empty())) {
        Str t = i.drawn.empty() ? look->why + " This pick goes by colour." : i.found.empty() ? "Drawn with " + i.drawn + ". No object in memory stands at that spot" : i.found[i.choice].dump; int h = min((int)u.height(t, F_SMALL, w - u.px(16)), max(0, min((int)u.px(150), foot - y - u.px(130))));
        if (h > u.px(16)) { RECT b = R(x, y, w, h + u.px(10)); u.box(b, 0xE3D8BD, 4); u.text(R(x + u.px(8), y + u.px(5), w - u.px(16), h), t, F_SMALL, col::paperInk, DT_WORDBREAK | DT_EDITCONTROL | DT_END_ELLIPSIS); y += h + u.px(18); }
        if (i.found.size() > 1) { RECT b = R(x, y, w, u.px(28)); u.box(b, u.over(b) ? 0xD3C6A6 : 0xE3D8BD); u.text(b, "Not it? Next match (" + std::to_string(i.choice + 1) + " of " + std::to_string(i.found.size()) + ")", F_SMALL, col::paperInk, DT_SINGLELINE | DT_CENTER | DT_VCENTER); u.hit(b, H_NEXT); y += u.px(36); } } }
    else place(eName, R(0, 0, 10, 10), u.font[F_BODY], false);
    RECT b = R(x, y, w, max(u.px(60), foot - u.px(14) - y)); u.box(b, 0xFBF5E6, 4); u.frame(b, 0xCDBF9E, 4); place(eNote, inset(b, u.px(10)), u.font[F_BODY]);
    bool on = !blank(); int half = (w - u.px(8)) / 2;
    auto btn = [&](RECT q, const Str& t, int id_, bool main, bool en) { bool h = en && u.over(q); u.box(q, main ? (en ? h ? col::hotHi : col::hot : 0xDCCFB0) : h ? 0xD3C6A6 : 0xE3D8BD); u.text(q, t, F_BOLD, en ? col::ink : col::paperDim, DT_SINGLELINE | DT_CENTER | DT_VCENTER); if (en) u.hit(q, id_); };
    btn(R(x, foot, w, u.px(40)), to.empty() ? "Save note" : "Send to " + to, H_SEND, true, on);
    btn(R(x, foot + u.px(48), half, u.px(40)), to.empty() ? "Open notes folder" : "Save for later", to.empty() ? H_FOLDER : H_LATER, false, to.empty() || on);
    btn(R(x + w - half, foot + u.px(48), half, u.px(40)), frame.empty() ? "Close" : "Back to game (" + hotkeyName() + ")", H_BACK, false, true);
  }

  void click(Hit h) {
    switch (h.id) {
    case H_TAB: tab = h.arg; break;
    case H_ITEM: select(h.arg); UpdateWindow(wnd); SetFocus(eName); break;
    case H_DROP: drop(h.arg); break;
    case H_SEND: save(true); break;
    case H_LATER: save(false); break;
    case H_NEXT: if (sel >= 0 && !items[sel].found.empty()) items[sel].choice = (items[sel].choice + 1) % (int)items[sel].found.size(); break;
    case H_BACK: close(); return;
    case H_FOLDER: makeDirs(homePath("notes")); ShellExecuteW(0, L"open", homePath("notes").c_str(), 0, 0, SW_SHOWNORMAL); break;
    case H_FILE: preview = h.arg; break;
    case H_ADDFILE: { Item i; i.file = true; i.src = shownFiles[preview]; i.path = i.src.path; add(i); SetFocus(eNote); break; }
    case H_PLAY: {
      RepoFile f = shownFiles[preview]; Str commit; { Lock l(g_cat.m); commit = g_cat.commit; } HWND w = wnd;
      push([f, commit, w] { Reply r = http("GET", rawUrl(commit, f.path)); if (r.ok()) { writeFile(homePath("cache/next." + extOf(f.path)), r.body); PostMessageW(w, WM_APP_READY, 1, (LPARAM) new Str(extOf(f.path))); } });
      break; }
    }
    if (wnd) InvalidateRect(wnd, 0, FALSE);
  }
  void playSound(const Str& e) { mciSendStringW(L"close snd", 0, 0, 0); WStr a = homePath("cache/next." + e), b = homePath("cache/sound." + e); MoveFileExW(a.c_str(), b.c_str(), MOVEFILE_REPLACE_EXISTING); if (mciSendStringW((L"open \"" + b + L"\" type mpegvideo alias snd").c_str(), 0, 0, 0) == 0) mciSendStringW(L"play snd", 0, 0, 0); }

  static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_NCCREATE) { auto* t = (NoteWin*)((CREATESTRUCTW*)l)->lpCreateParams; t->wnd = h; SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)t); }
    auto* t = (NoteWin*)GetWindowLongPtrW(h, GWLP_USERDATA); return t ? t->handle(h, m, w, l) : DefWindowProcW(h, m, w, l);
  }
  LRESULT handle(HWND h, UINT m, WPARAM w, LPARAM l) {
    POINT p = {GET_X_LPARAM(l), GET_Y_LPARAM(l)};
    switch (m) {
    case WM_CREATE: {
      UINT(WINAPI* dpi)(HWND) = (UINT(WINAPI*)(HWND))(void*)GetProcAddress(GetModuleHandleW(L"user32.dll"), "GetDpiForWindow"); u.wnd = h; u.setDpi(dpi ? dpi(h) : 96);
      eNote = makeEdit(h, WS_VISIBLE | ES_MULTILINE | ES_WANTRETURN | ES_AUTOVSCROLL, 1, 0); eName = makeEdit(h, ES_AUTOHSCROLL, 2, L"for example: the top hat"); eFind = makeEdit(h, ES_AUTOHSCROLL, 3, L"Find a file"); return 0; }
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: { PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps); paint(dc); EndPaint(h, &ps); return 0; }
    case WM_SIZE: InvalidateRect(h, 0, FALSE); return 0;
    case WM_DPICHANGED: u.setDpi(HIWORD(w)); if (frame.empty()) { RECT* r = (RECT*)l; SetWindowPos(h, 0, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER); } InvalidateRect(h, 0, FALSE); return 0;
    case WM_CTLCOLOREDIT: { bool d = (HWND)l == eFind; SetTextColor((HDC)w, cref(d ? col::text : col::paperInk)); SetBkColor((HDC)w, cref(d ? col::card : 0xFBF5E6)); return (LRESULT)(d ? dark : paper); }
    case WM_COMMAND: if (HIWORD(w) == EN_CHANGE && !setting) { if (LOWORD(w) == 2 && sel >= 0) items[sel].label = editText(eName); if (LOWORD(w) == 3) { find = trim(editText(eFind)); filter(); } InvalidateRect(h, 0, FALSE); } return 0;
    case WM_SETCURSOR: { POINT c; GetCursorPos(&c); ScreenToClient(h, &c); if (LOWORD(l) == HTCLIENT && (HWND)w == h) { SetCursor(LoadCursorW(0, (LPCWSTR)(tab == 0 && PtInRect(&imgRect, c) ? IDC_CROSS : u.at(c).id ? IDC_HAND : IDC_ARROW))); return TRUE; } break; }
    case WM_LBUTTONDOWN:
      SetFocus(h); u.down = u.at(p);
      if (!u.down.id && tab == 0 && PtInRect(&imgRect, p)) { dragging = true; moved = false; from = to = p; SetCapture(h); } return 0;
    case WM_MOUSEMOVE: u.mouse = p; if (dragging) { to.x = max(imgRect.left, min(imgRect.right, p.x)); to.y = max(imgRect.top, min(imgRect.bottom, p.y)); if (abs(to.x - from.x) + abs(to.y - from.y) > u.px(6)) moved = true; } InvalidateRect(h, 0, FALSE); return 0;
    case WM_LBUTTONUP:
      if (dragging) {
        dragging = false; ReleaseCapture(); Item i;
        if (moved) { POINT a = toFrame({min(from.x, to.x), min(from.y, to.y)}), b = toFrame({max(from.x, to.x), max(from.y, to.y)}); i.r = {a.x, a.y, b.x + 1, b.y + 1}; thumb(i); }
        else if (trace(i, toFrame(from))) useShape(i);
        else { POINT a = toFrame(from); i.sx = min(pick.w - 1, (int)(a.x / pick.k)); i.sy = min(pick.h - 1, (int)(a.y / pick.k)); i.level = pick.best(i.sx, i.sy); 
          std::vector<uint8_t> m2; int area = 0; pick.grow(i.sx, i.sy, i.level, m2, area);
          if (area > pick.w * pick.h / 5) { int b = max(24, max(frame.w, frame.h) / 20); i.level = -1; i.r = {max<LONG>(0, a.x - b), max<LONG>(0, a.y - b), min<LONG>(frame.w, a.x + b), min<LONG>(frame.h, a.y + b)}; thumb(i); }   // that's the background: a box around the click says more
          else regrow(i); }
        add(i); UpdateWindow(h); if (IsWindowVisible(eName)) SetFocus(eName); return 0;
      }
      { Hit x = u.at(p); if (x.id && x.id == u.down.id && x.arg == u.down.arg) click(x); u.down.id = 0; } return 0;
    case WM_CAPTURECHANGED: dragging = false; return 0;
    case WM_MOUSEWHEEL: {
      int d = GET_WHEEL_DELTA_WPARAM(w) > 0 ? 1 : -1; ScreenToClient(h, &p); RECT c; GetClientRect(h, &c);
      if (p.x > view.right) listScroll -= d; else if (tab == 1) scroll -= d * 3;
      else if (sel >= 0 && items[sel].shape >= 0) { Item& i = items[sel]; int n = max(0, min((int)i.shapes.size() - 1, i.shape + d)); if (n != i.shape) { i.shape = n; useShape(i); } }
      else if (sel >= 0 && items[sel].level >= 0) { int n = max(0, min(11, items[sel].level + d)); if (n != items[sel].level) { items[sel].level = n; regrow(items[sel]); } }
      InvalidateRect(h, 0, FALSE); return 0; }
    case WM_APP_READY: if (w == 1) { Str* s = (Str*)l; playSound(*s); delete s; } return 0;
    case WM_APP_LOOK: { Pick* k = (Pick*)l; answer(k); delete k; return 0; }
    case WM_CLOSE: close(); return 0;
    case WM_DESTROY: mciSendStringW(L"close snd", 0, 0, 0); return 0;
    case WM_NCDESTROY: SetWindowLongPtrW(h, GWLP_USERDATA, 0); wnd = 0; u.hits.clear(); if (look) { look->stop = true; look.reset(); } if (onClose) onClose(); return 0;
    }
    return DefWindowProcW(h, m, w, l);
  }
} g_note;
