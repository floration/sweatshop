// The dev menu, on F1. So far it holds the font picker: every font in assets/fonts.bin (tools/font.py packs them) for the text,
// the titles and the numbers, live on the table, which can be played while the menu is open.
#pragma once
struct FontFile { std::string name; const u8* z; u32 n; }; static std::vector<FontFile> FONTS;      // the first one is 256 Bytes, which is not packed
static const int SLOTF[3] = {BYTES, HEAD, NUMS}; static const char* SLOTN[4] = {"Text", "Titles", "Numbers", "All"}; static const int SMIN = 50, SMAX = 200;
static int fontOf[3] = {}, sizeOf[3] = {100, 100, 100}; static bool capsOf[3] = {}; 
static const char* DEFNAME = "Chekharda"; static const bool DEFCAPS = true; static int DEF = 0;      // what everything is written in unless somebody picks something else, and what RESET goes back to
static const int MENUF = PREV + NPREV - 1;      // the menu itself always has that font
static bool devOn = false, devGrab = false; static int devTab = 3, devX = WW - 470, devY = 120, grabX = 0, grabY = 0; static const int DEVW = 440, ROWH = 32;

static bool loadFace(int face, int font, int pct, int sizes, bool caps = false) {
  const FontFile& f = FONTS[font]; if (!font && pct == 100 && !caps) { FT[face] = FT[PREV]; return FT[PREV].ok; } std::vector<u8> own; if (!font) own.assign(f.z, f.z + f.n); else { Inflate z(f.z, f.n, own); z.run(); if (z.bad) return false; } FT[face] = Face(); return makeFace(FT[face], own, EM, sizes, false, pct, caps, face == NUMS);
}
static void devPath(char* p) { savePath(p); strcpy(strrchr(p, '\\') ? strrchr(p, '\\') + 1 : p, "area69_dates_fonts.sav"); }
static void saveFonts() { if (g_quiet) return; char p[MAX_PATH + 32]; devPath(p); if (FILE* f = fopen(p, "w")) { fprintf(f, "Default|%d|%s\n", (int)DEFCAPS, DEFNAME); for (int s = 0; s < 3; s++) fprintf(f, "%s|%d|%s%s\n", SLOTN[s], sizeOf[s], FONTS[fontOf[s]].name.c_str(), capsOf[s] ? "|caps" : ""); fclose(f); } }
static void useFont(int slot, int font, int pct, bool caps) { for (int s = 0; s < 3; s++) if (slot == 3 || slot == s) { fontOf[s] = font; sizeOf[s] = std::max(SMIN, std::min(SMAX, pct)); capsOf[s] = caps; loadFace(SLOTF[s], font, sizeOf[s], 4, caps); } FACES.clear(); }      // the numbers are painted into the cards
static void devInit() {      // after loadFont
  FT[PREV] = FT[HEAD] = FT[NUMS] = FT[BYTES]; u32 N = 0; const u8* d = resource(2, N); FONTS.push_back({"256 Bytes", d, N}); if (d) { std::vector<u8> own(d, d + N); measureFace(own, REF); }
  d = resource(3, N); u32 n = 0; if (d && N > 4) memcpy(&n, d, 4); for (u32 i = 0; i < n && (int)FONTS.size() < NPREV - 1 && 44 + 40 * i <= N; i++) { char nm[33] = {}; u32 at, len; const u8* e = d + 4 + 40 * i; memcpy(nm, e, 32); memcpy(&at, e + 32, 4); memcpy(&len, e + 36, 4); if (at > N || len > N - at) break; FONTS.push_back({nm, d + at, len}); }
  for (int i = 0; i < (int)FONTS.size(); i++) if (FONTS[i].name == DEFNAME) DEF = i; useFont(3, DEF, 100, DEFCAPS); loadFace(MENUF, DEF, 100, 1, DEFCAPS);
  if (g_quiet) return; char p[MAX_PATH + 32], l[128], d0[64]; sprintf(d0, "Default|%d|%s\n", (int)DEFCAPS, DEFNAME); devPath(p); if (FILE* f = fopen(p, "r")) { if (fgets(l, sizeof l, f) && !strcmp(l, d0)) while (fgets(l, sizeof l, f)) { char a[32] = {}, b[64] = {}; int pct = 100; if (sscanf(l, "%31[^|]|%d|%63[^|\n]", a, &pct, b) != 3) continue; for (int s = 0; s < 3; s++) if (!strcmp(a, SLOTN[s])) for (int i = 0; i < (int)FONTS.size(); i++) if (FONTS[i].name == b) useFont(s, i, pct, strstr(l, "|caps") != 0); } fclose(f); }
}
static Box devBox() { return {devX, devY, DEVW, 186 + (int)FONTS.size() * ROWH}; }
static Box devRow(int i) { return {devX + 16, devY + 112 + i * ROWH, DEVW - 32, ROWH}; }
static Box devTabBox(int i) { return {devX + 16 + i * 102, devY + 66, 100, 36}; }
static Box devFoot(int i) { static const int X[4] = {104, 214, 268, 350}, W[4] = {40, 40, 74, 74}; return {devX + X[i], devY + 126 + (int)FONTS.size() * ROWH, W[i], 40}; }      // smaller, bigger, all capitals, back to normal
static Box devClose() { return {devX + DEVW - 54, devY + 14, 40, 40}; }
static int devFont() { return fontOf[devTab == 3 ? 0 : devTab]; }
static int devSize() { return sizeOf[devTab == 3 ? 0 : devTab]; }
static bool devCaps() { return capsOf[devTab == 3 ? 0 : devTab]; }
static void devPick(int font, int pct, bool caps) { useFont(devTab, font, pct, caps); saveFonts(); sClick(); }
static void devDraw(bool press) {      // in the usual font, whatever has been picked
  In t(MENUF); noClip(); const Box b = devBox(); slab(b.x, b.y, b.w, b.h); ink(b.x + 22, b.y + 24, "DEV MENU", HILITE); ink(b.x + 154, b.y + 24, "Fonts", SOFT); bool any = false;
  auto key = [&](const Box& k, const char* s, bool on) { const bool hv = over(k); any |= hv; rect(k.x, k.y, k.w, k.h, on ? 0x9A6A20 : hv ? 0x5A4A50 : 0x382E34, 230); textC(k.x + k.w / 2, k.y + (k.h - 17) / 2, s, on || hv ? 0xFFFFFF : CREAM); return hv && press; };
  if (key(devClose(), "X", false)) { devOn = false; sClick(); return; } for (int i = 0; i < 4; i++) if (key(devTabBox(i), SLOTN[i], devTab == i)) { devTab = i; sClick(); }
  int pick = -1; for (int i = 0; i < (int)FONTS.size(); i++) {
    const Box r = devRow(i); int used = 0; for (int s = 0; s < 3; s++) if (devTab == 3 || devTab == s) used += fontOf[s] == i; const bool on = used == (devTab == 3 ? 3 : 1), hv = over(r); any |= hv; if (on || hv || used) rect(r.x, r.y, r.w, r.h - 2, on ? 0x9A6A20 : 0x5A4A50, on ? 230 : hv ? 200 : 110);
    { In own(PREV + i); std::string nm = FONTS[i].name; if (devCaps()) for (char& c : nm) c = (char)toupper(c); text(r.x + 12, r.y + 6, nm.c_str(), on || hv ? 0xFFFFFF : CREAM); text(r.x + 326, r.y + 6, "+2 -1", on || hv ? 0xFFFFFF : SOFT); } if (hv && press) pick = i;
  }
  if (pick >= 0) devPick(pick, devSize(), devCaps()); char s[16]; sprintf(s, "%d%%", devSize()); const Box m = devFoot(0), p = devFoot(1); ink(b.x + 24, m.y + 12, "Size", CREAM); textC((m.x + m.w + p.x) / 2, m.y + 12, s, CREAM);
  if (key(m, "-", false)) devPick(devFont(), devSize() - 5, devCaps()); if (key(p, "+", false)) devPick(devFont(), devSize() + 5, devCaps()); if (key(devFoot(2), "CAPS", devCaps())) devPick(devFont(), devSize(), !devCaps()); if (key(devFoot(3), "RESET", false)) devPick(DEF, 100, DEFCAPS);
  if (press && !any) { devGrab = true; grabX = IN_.x - devX; grabY = IN_.y - devY; } if (any) anyHot = true;      // anywhere else it can be dragged
}
static void devFrame(float dt) {
  if (IN_.key == VK_F1) { IN_.key = 0; devOn = !devOn; devGrab = false; sClick(); static bool made = false; if (!made) { made = true; for (int i = 1; i < (int)FONTS.size(); i++) loadFace(PREV + i, i, 100, 1); } }
  if (!devOn) { frameDates(dt); return; }
  const int n = (int)FONTS.size(), k = IN_.key; if (k == VK_UP || k == VK_DOWN) devPick((devFont() + (k == VK_DOWN ? 1 : n - 1)) % n, devSize(), devCaps()); if (k == VK_LEFT || k == VK_RIGHT) devPick(devFont(), devSize() + (k == VK_RIGHT ? 5 : -5), devCaps()); if (k == VK_UP || k == VK_DOWN || k == VK_LEFT || k == VK_RIGHT) IN_.key = 0;
  if (!IN_.down) devGrab = false; if (devGrab) { devX = std::max(0, std::min(WW - DEVW, IN_.x - grabX)); devY = std::max(0, std::min(HH - devBox().h, IN_.y - grabY)); }
  const int x = IN_.x, y = IN_.y; const bool mine = devGrab || over(devBox()), press = mine && IN_.press;      // the table does not feel the mouse through the menu
  if (mine) { if (IN_.rel && dragging) drop(); IN_.press = IN_.rel = false; IN_.wheel = 0; if (sel >= 0) IN_.x = devX > 200 ? devX - 1 : devX + DEVW + 1; else IN_.x = IN_.y = -9999; }
  frameDates(dt); IN_.x = x; IN_.y = y; if (mine) anyHot = false; devDraw(press);
}
