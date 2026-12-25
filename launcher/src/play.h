// Starting a game, freezing it, and taking the picture of its last frame.
#pragma once
#include "catalog.h"

typedef LONG(NTAPI* NtProc)(HANDLE);
static NtProc ntCall(const char* n) { return (NtProc)(void*)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), n); }

// The game runs in a job object, so games that start a second process (Cocaine Diesel unpacks one) are frozen whole.
struct Running { Str id, folder, title; HANDLE job = 0; bool paused = false; std::vector<HANDLE> frozen; HWND wnd = 0; };
static std::vector<Running> g_run;     // main thread only

static std::vector<DWORD> jobPids(HANDLE job) {
  std::vector<char> b(sizeof(JOBOBJECT_BASIC_PROCESS_ID_LIST) + 256 * sizeof(ULONG_PTR));
  auto* l = (JOBOBJECT_BASIC_PROCESS_ID_LIST*)b.data(); std::vector<DWORD> o;
  if (QueryInformationJobObject(job, JobObjectBasicProcessIdList, l, (DWORD)b.size(), 0))
    for (DWORD i = 0; i < l->NumberOfProcessIdsInList; i++) o.push_back((DWORD)l->ProcessIdList[i]);
  return o;
}
static Running* running(const Str& id) { for (auto& r : g_run) if (r.id == id) return &r; return nullptr; }

static HWND gameWindow(const Running& r) {
  struct Find { std::vector<DWORD> pids; HWND best; LONGLONG area; } f = {jobPids(r.job), 0, 0};
  HWND fg = GetForegroundWindow(); DWORD pid = 0; GetWindowThreadProcessId(fg, &pid);
  if (fg && std::count(f.pids.begin(), f.pids.end(), pid)) return fg;
  EnumWindows([](HWND h, LPARAM p) -> BOOL {
    auto* f = (Find*)p; DWORD pid; GetWindowThreadProcessId(h, &pid);
    RECT r; if (!IsWindowVisible(h) || IsIconic(h) || !std::count(f->pids.begin(), f->pids.end(), pid) || !GetClientRect(h, &r)) return TRUE;
    LONGLONG a = (LONGLONG)r.right * r.bottom; if (a > f->area) f->area = a, f->best = h;
    return TRUE; }, (LPARAM)&f);
  return f.best;
}

static void placeProbe(const Str& id);      // look.h
static Str launch(const Game& g) {
  WStr exe = gameFile(g.id);
  if (g.web) return (INT_PTR)ShellExecuteW(0, L"open", exe.c_str(), 0, dirOf(exe).c_str(), SW_SHOWNORMAL) > 32 ? "" : "Windows couldn't open the page";
  placeProbe(g.id); STARTUPINFOW si = {}; si.cb = sizeof si; PROCESS_INFORMATION pi = {};
  WStr cmd = L"\"" + exe + L"\"";
  HANDLE job = CreateJobObjectW(0, 0);
  if (!CreateProcessW(exe.c_str(), &cmd[0], 0, 0, FALSE, CREATE_SUSPENDED, 0, dirOf(exe).c_str(), &si, &pi)) {
    CloseHandle(job); return "Windows couldn't start it (error " + std::to_string(GetLastError()) + ")";
  }
  AssignProcessToJobObject(job, pi.hProcess);
  AllowSetForegroundWindow(pi.dwProcessId);
  ResumeThread(pi.hThread); CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
  Running r; r.id = g.id; r.folder = g.folder; r.title = g.title; r.job = job; g_run.push_back(r);
  return "";
}
static void freeze(Running& r) {
  if (r.paused) return;
  static NtProc suspend = ntCall("NtSuspendProcess"); if (!suspend) return;
  for (DWORD pid : jobPids(r.job)) {
    HANDLE h = OpenProcess(PROCESS_SUSPEND_RESUME, FALSE, pid); if (!h) continue;
    if (suspend(h) >= 0) r.frozen.push_back(h); else CloseHandle(h);
  }
  r.paused = !r.frozen.empty();
}
static void thaw(Running& r) {
  static NtProc resume = ntCall("NtResumeProcess");
  for (HANDLE h : r.frozen) { if (resume) resume(h); CloseHandle(h); }
  r.frozen.clear(); r.paused = false;
}
static void thawAll() { for (auto& r : g_run) thaw(r); }
// If the launcher itself falls over, don't leave a game stuck.
static LONG WINAPI onCrash(EXCEPTION_POINTERS*) { thawAll(); return EXCEPTION_EXECUTE_HANDLER; }

// ---- pictures ----
struct Image { int w = 0, h = 0; std::vector<uint32_t> px; bool empty() const { return px.empty(); } };  // BGRA, top row first
static std::unique_ptr<Gdiplus::Bitmap> asBitmap(const Image& i) {
  return std::unique_ptr<Gdiplus::Bitmap>(new Gdiplus::Bitmap(i.w, i.h, i.w * 4, PixelFormat32bppRGB, (BYTE*)i.px.data()));
}
static bool allBlack(const Image& i) { for (size_t k = 0; k < i.px.size(); k += 97) if (i.px[k] & 0xF8F8F8) return false; return true; }
static Image grab(HWND w, bool held = false) {      // held: the game is standing still and can't answer, so only the screen is any use
  Image im; RECT c; if (!w || !GetClientRect(w, &c) || c.right < 8 || c.bottom < 8) return im;
  POINT o = {0, 0}; ClientToScreen(w, &o);
  im.w = c.right; im.h = c.bottom; im.px.resize((size_t)im.w * im.h);
  BITMAPINFO bi = {}; bi.bmiHeader = {sizeof(BITMAPINFOHEADER), im.w, -im.h, 1, 32, BI_RGB};
  void* bits; HDC scr = GetDC(0), dc = CreateCompatibleDC(scr); HBITMAP bm = CreateDIBSection(scr, &bi, DIB_RGB_COLORS, &bits, 0, 0);
  HGDIOBJ old = SelectObject(dc, bm);
  auto take = [&] { GdiFlush(); memcpy(im.px.data(), bits, im.px.size() * 4); for (auto& p : im.px) p |= 0xFF000000; };
  // the screen first: it's what the player saw. Only a window that's behind something needs asking for its own picture.
  bool front = GetForegroundWindow() == w;
  if (front) { BitBlt(dc, 0, 0, im.w, im.h, scr, o.x, o.y, SRCCOPY | CAPTUREBLT); take(); }
  if (!held && (!front || allBlack(im))) { if (PrintWindow(w, dc, 1 | 2 /*client only, full content*/)) take(); }
  if (held ? !front : allBlack(im)) { BitBlt(dc, 0, 0, im.w, im.h, scr, o.x, o.y, SRCCOPY | CAPTUREBLT); take(); }
  SelectObject(dc, old); DeleteObject(bm); DeleteDC(dc); ReleaseDC(0, scr);
  return im;
}
static Image crop(const Image& s, RECT r) {
  Image o; r.left = max<LONG>(0, r.left); r.top = max<LONG>(0, r.top); r.right = min<LONG>(s.w, r.right); r.bottom = min<LONG>(s.h, r.bottom);
  if (r.right <= r.left || r.bottom <= r.top) return o;
  o.w = r.right - r.left; o.h = r.bottom - r.top; o.px.resize((size_t)o.w * o.h);
  for (int y = 0; y < o.h; y++) memcpy(&o.px[(size_t)y * o.w], &s.px[(size_t)(y + r.top) * s.w + r.left], o.w * 4);
  return o;
}
static Str encode(Gdiplus::Bitmap& b, bool jpg) {
  CLSID id; CLSIDFromString((LPOLESTR)(jpg ? L"{557CF401-1A04-11D3-9A73-0000F81EF32E}" : L"{557CF406-1A04-11D3-9A73-0000F81EF32E}"), &id);
  Gdiplus::EncoderParameters ep; ULONG q = 90; ep.Count = 1; ep.Parameter[0].Guid = {0x1d5be4b5, 0xfa4a, 0x452d, {0x9c, 0xdd, 0x5d, 0xb3, 0x51, 0x05, 0xe7, 0xeb}};
  ep.Parameter[0].Type = 4; ep.Parameter[0].NumberOfValues = 1; ep.Parameter[0].Value = &q;
  IStream* s = 0; CreateStreamOnHGlobal(0, TRUE, &s); Str o;
  if (s && b.Save(s, &id, jpg ? &ep : 0) == Gdiplus::Ok) {
    STATSTG st = {}; s->Stat(&st, STATFLAG_NONAME); o.resize((size_t)st.cbSize.QuadPart); LARGE_INTEGER z = {}; s->Seek(z, STREAM_SEEK_SET, 0); ULONG n; s->Read(&o[0], (ULONG)o.size(), &n);
  }
  if (s) s->Release();
  return o;
}
static std::shared_ptr<Gdiplus::Bitmap> decode(const Str& d) {
  HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, d.size()); if (!g) return nullptr;
  memcpy(GlobalLock(g), d.data(), d.size()); GlobalUnlock(g);
  IStream* s = 0; if (CreateStreamOnHGlobal(g, TRUE, &s) != S_OK) { GlobalFree(g); return nullptr; }
  std::shared_ptr<Gdiplus::Bitmap> r;
  { Gdiplus::Bitmap b(s);
    if (b.GetLastStatus() == Gdiplus::Ok && b.GetWidth() && b.GetHeight()) {     // drawn into a fresh one so the stream can go
      r.reset(new Gdiplus::Bitmap(b.GetWidth(), b.GetHeight(), PixelFormat32bppPARGB)); Gdiplus::Graphics q(r.get()); q.DrawImage(&b, 0, 0, b.GetWidth(), b.GetHeight());
    } }
  s->Release(); return r;
}

// ---- picking a thing by clicking on it ----
// Works on a shrunken copy. Grows outward from the click while neighbours look alike, at twelve strengths; the wheel
// walks through them. Only used where the probe has nothing to say, because it only knows colours.
struct Picker {
  int w = 0, h = 0; float k = 1; std::vector<uint32_t> px;
  void load(const Image& s) {
    k = max(1.f, max(s.w, s.h) / 960.f); w = max(1, (int)(s.w / k)); h = max(1, (int)(s.h / k)); px.resize((size_t)w * h);
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
      int x0 = (int)(x * k), y0 = (int)(y * k), x1 = min(s.w, max(x0 + 1, (int)((x + 1) * k))), y1 = min(s.h, max(y0 + 1, (int)((y + 1) * k))), r = 0, g = 0, b = 0, n = 0;
      for (int j = y0; j < y1; j++) for (int i = x0; i < x1; i++) { uint32_t p = s.px[(size_t)j * s.w + i]; b += p & 255; g += p >> 8 & 255; r += p >> 16 & 255; n++; }
      px[(size_t)y * w + x] = n ? (r / n) << 16 | (g / n) << 8 | (b / n) : 0;
    }
  }
  static int dist(uint32_t a, uint32_t b) {
    int r = (int)(a >> 16 & 255) - (int)(b >> 16 & 255), g = (int)(a >> 8 & 255) - (int)(b >> 8 & 255), c = (int)(a & 255) - (int)(b & 255);
    return (int)sqrtf(r * r * 2.f + g * g * 3.f + c * c * 1.f);
  }
  // mask is 1 where picked. Returns the box in full-size pixels.
  RECT grow(int sx, int sy, int level, std::vector<uint8_t>& mask, int& area) const {
    static const int step[12] = {5, 8, 11, 15, 20, 26, 33, 42, 54, 70, 92, 124}, far_[12] = {14, 24, 36, 50, 68, 88, 112, 140, 176, 224, 290, 400};
    mask.assign((size_t)w * h, 0); area = 0; int x0 = sx, x1 = sx, y0 = sy, y1 = sy; uint32_t seed = px[(size_t)sy * w + sx];
    std::vector<int> st(1, sy * w + sx); mask[st[0]] = 1;
    while (!st.empty()) {
      int p = st.back(); st.pop_back(); area++; int x = p % w, y = p / w;
      x0 = min(x0, x); x1 = max(x1, x); y0 = min(y0, y); y1 = max(y1, y);
      const int nx[4] = {x - 1, x + 1, x, x}, ny[4] = {y, y, y - 1, y + 1};
      for (int i = 0; i < 4; i++) {
        if (nx[i] < 0 || ny[i] < 0 || nx[i] >= w || ny[i] >= h) continue;
        int q = ny[i] * w + nx[i]; if (mask[q] || dist(px[q], px[p]) > step[level] || dist(px[q], seed) > far_[level]) continue;
        mask[q] = 1; st.push_back(q);
      }
    }
    return {(LONG)(x0 * k), (LONG)(y0 * k), (LONG)((x1 + 1) * k), (LONG)((y1 + 1) * k)};
  }
  int best(int sx, int sy) const {      // the strongest level that still looks like one thing instead of the whole view
    int l = 0, a; std::vector<uint8_t> m;
    for (int i = 0; i < 12; i++) { RECT r = grow(sx, sy, i, m, a); if (a > w * h * 0.10f || (r.right - r.left) > w * k * 0.5f || (r.bottom - r.top) > h * k * 0.6f) break; l = i; }
    return l;
  }
};
