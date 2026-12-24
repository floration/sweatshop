// The app itself: everything one sees and clicks. The screens are painted first, the chassis goes over them, then buttons.
#pragma once
static const u32 GRN = 0x62F04E, DIM = 0x359A32, DRK = 0x17451A, WHT = 0xE6FFDC, PNK = 0xFF5F9E, AMB = 0xFFBE48, CYA = 0x86DCFF, RED = 0xFF5040, BONE = 0xCDBFA8;
enum { T_SCAN, T_CHAT, T_DATE, T_ME, T_SLEEP, T_HELP, T_ALBUM, T_MATCH, T_GALA };
static Game GM; static int tab = T_ME, cur = -1, back_ = T_SCAN; static float now_ = 0, gdt = 0;
static struct { int x = -1, y = -1; bool down = false, press = false, rel = false; int wheel = 0; int key = 0; char ch = 0; } IN_;
static bool wantClose = false, wantMini = false, wantSize = false, anyHot = false; static int hotLast = -1, hotNow = -1;
static bool over(const Box& b) { return IN_.x >= b.x && IN_.y >= b.y && IN_.x < b.x + b.w && IN_.y < b.y + b.h; }
static bool hot(const Box& b, int id) { if (!over(b)) return false; hotNow = id; anyHot = true; return true; }

// ---------------------------------------------------------------- faces
static struct { std::string mood; float until = 0, talk = 0; } FACE;
static void feel(const char* m, float t = 2.6f) { FACE.mood = m; FACE.until = now_ + t; }
static std::string pose(int who, bool live) {
  int f = (int)(now_ * 8); std::string id = who < 0 ? "you" : CAST[who].id; u32 h = (u32)(f / 2 + who * 77) * 2654435761u >> 24; if (who < 0) return id + (h < 14 ? "_blink" : "_idle");
  if (live && now_ < FACE.talk && f % 3 != 2) return id + "_talk"; if (live && now_ < FACE.until) return id + "_" + FACE.mood; if (h < 14) return id + "_blink"; return id + (f / 5 % 2 ? "_idle2" : "_idle");
}
struct Heart { float x, y, v, s; }; static std::vector<Heart> HRT;
static void hearts(int n) { for (int i = 0; i < n; i++) HRT.push_back({(float)(20 + rand() % 270), 350.f + rand() % 60, 50.f + rand() % 60, (float)(rand() % 100)}); }
static void drawHeart(int x, int y, u32 c, int k = 1, int a = 256, int glow = 120) { static const char* H[6] = {" ## ## ", "#######", "#######", " ##### ", "  ###  ", "   #   "}; for (int j = 0; j < 6; j++) for (int i = 0; i < 7; i++) if (H[j][i] == '#') rect(x + i * k, y + j * k, k, k, c, a, glow); }
static void portrait(int who, int place, int dx, bool live) {
  const Box& v = S_VIEW; clipTo(v); int f = (int)(now_ * 8), bob = (f / 4) % 2; blit(art(std::string("bg_") + PLACE_ID[place]), v.x + dx, v.y); if (dx) { rect(v.x + dx - 1, v.y, 1, v.h, 0); rect(v.x + dx + v.w, v.y, 1, v.h, 0); }
  std::string p = pose(who, live); if (live && now_ < FACE.until) bob = f % 2; blit(art(p), v.x + dx, v.y + bob); noClip();
}
static void scan(const Box& b, u32 base = 0x040A05) { for (int y = b.y; y < b.y + b.h; y++) rect(b.x, y, b.w, 1, y & 1 ? base : mixc(base, 0x2A6A2C, 22)); }

// ---------------------------------------------------------------- talking
struct Pend { float wait; int who; std::string s, mood; }; static std::vector<Pend> PQ; static std::vector<Msg>* LOG_ = 0; static float reveal = 1e9f; static int scroll_ = 0; static u32 babN = 0;
static std::vector<Msg> dateLog; static struct { int who = -1, place = 0, m = 0, phase = 0, end = 0; } DT;      // phase 0 none, 1 choosing a place, 2 on the date, 3 over
static float pitchOf() { int w = tab == T_DATE ? DT.who : cur; return w >= 0 ? CAST[w].pitch : 1; }
static void post(Pend& p) { if (LOG_) LOG_->push_back({p.who, p.s}); if (!p.mood.empty()) { feel(p.mood.c_str()); if (p.mood == "love") { hearts(9); sGood(); } else sBad(); } if (p.who != ME) reveal = 0; scroll_ = 0; }
static void flush() { for (auto& p : PQ) if (LOG_) LOG_->push_back({p.who, p.s}); PQ.clear(); reveal = 1e9f; }
static void queue(float w, int who, const std::string& s, const char* mood = "") { PQ.push_back({w, who, s, mood}); }
static bool busy() { return !PQ.empty() || (LOG_ && !LOG_->empty() && LOG_->back().who != ME && reveal < LOG_->back().s.size()); }
static void talkUpdate(float dt) {
  if (LOG_ && !LOG_->empty() && LOG_->back().who != ME && reveal < LOG_->back().s.size()) { int a = (int)reveal; reveal += dt * 62; if (LOG_->back().who == THEM) { FACE.talk = now_ + .12f; if ((int)reveal / 5 != a / 5) sBabble(pitchOf(), babN++); } return; }
  if (!PQ.empty()) { PQ[0].wait -= dt; if (PQ[0].wait <= 0) { Pend p = PQ[0]; PQ.erase(PQ.begin()); post(p); } }
}
static void keep() { saveGame(GM, volMaster, volMusic); }
static void go(int t) { if (t != tab || t == T_CHAT) { flush(); HRT.clear(); FACE.until = FACE.talk = 0; } tab = t; scroll_ = 0; musicMood = t == T_DATE && DT.phase >= 2 ? 1 : t == T_GALA ? 1 : 0; if (t == T_DATE) LOG_ = &dateLog; if (t != T_CHAT && t != T_DATE) LOG_ = 0; }
static void openChat(int i) { flush(); cur = i; go(T_CHAT); LOG_ = &GM.c[i].log; if (GM.c[i].unread) { GM.c[i].unread = false; reveal = 0; keep(); } }

// ---------------------------------------------------------------- the right hand screen: text that flows and can be clicked
static int ty; static const int TX = S_TEXT.x + 9, TW_ = S_TEXT.w - 18;
static void para(const std::string& s, u32 c, int glow = 70, int gap = 5, int ind = 0) { for (auto& l : wrap(s, TW_ - ind)) { text(TX + ind, ty, l.c_str(), c, glow); ty += LH; } ty += gap; }
static void head(const char* s, u32 c = GRN) { text(TX, ty, s, c, 130, 2); ty += 26; rect(TX, ty - 3, TW_, 1, DIM, 256, 60); ty += 6; }
static int hgt(const std::string& s, int w) { return (int)wrap(s, w).size() * LH; }
static bool choice(int n, const std::string& s, bool on) {
  auto l = wrap(s, TW_ - 24); int h = (int)l.size() * LH + 7; Box b = {TX - 2, ty, TW_ + 4, h}; bool hv = on && hot(b, 100 + n); rect(b.x, b.y, b.w, b.h, hv ? 0x1E5A1E : 0x0B200D, 256, hv ? 40 : 0); frame(b.x, b.y, b.w, b.h, hv ? GRN : DRK, 256, hv ? 120 : 0);
  char k[2] = {(char)('1' + n), 0}; text(TX + 4, ty + 5, k, hv ? WHT : DIM, 60); int y = ty + 5; for (auto& t : l) { text(TX + 18, y, t.c_str(), !on ? DIM : hv ? WHT : GRN, hv ? 110 : 50); y += LH; } ty += h + 4; return on && ((hv && IN_.press) || IN_.key == '1' + n);
}
static void drawLog(const std::vector<Msg>& L, int y0, int y1) {      // newest at the bottom
  Clip old = CL; CL = {S_TEXT.x, y0, S_TEXT.x + S_TEXT.w, y1}; int total = 0; for (auto& m : L) total += hgt(m.s, m.who == SYS ? TW_ : TW_ - 30) + 8; if (over(S_TEXT) && IN_.wheel) scroll_ += IN_.wheel * 39; scroll_ = std::max(0, std::min(scroll_, std::max(0, total + 16 - (y1 - y0)))); int y = y1 + scroll_ - 2;
  if (!PQ.empty() && PQ[0].who == THEM) { y -= 16; int d = (int)(now_ * 5) % 4; for (int i = 0; i < 3; i++) rect(TX + 9 + i * 7, y + 4, 3, 3, i < d ? GRN : DRK, 256, i < d ? 120 : 0); }
  for (int i = (int)L.size() - 1; i >= 0 && y > y0; i--) {
    const Msg& m = L[i]; auto l = wrap(m.s, m.who == SYS ? TW_ : TW_ - 30); y -= (int)l.size() * LH + 8; int left = i + 1 == (int)L.size() && m.who != ME ? (int)std::min(reveal, 1e6f) : 1 << 20; int x = m.who == ME ? TX + 30 : m.who == SYS ? TX : TX + 9; u32 c = m.who == ME ? CYA : m.who == SYS ? 0x7FB874 : GRN;
    if (m.who == ME) rect(TX + TW_ - 1, y - 1, 2, (int)l.size() * LH, CYA, 200, 90); else if (m.who == THEM) rect(TX, y - 1, 2, (int)l.size() * LH, GRN, 200, 90);
    int yy = y; for (auto& t : l) { if (left <= 0) break; std::string u = t.substr(0, left); left -= (int)t.size() + 1; text(m.who == ME ? TX + TW_ - 7 - textW(u.c_str()) : x, yy, u.c_str(), c, m.who == SYS ? 30 : 75); yy += LH; }
  }
  if (total + 16 > y1 - y0) { int h = y1 - y0, b = std::max(14, h * h / (total + 16)), p = (h - b) - (h - b) * scroll_ / std::max(1, total + 16 - h); rect(S_TEXT.x + S_TEXT.w - 5, y0 + p, 2, b, DIM, 256, 40); }
  CL = old;
}

// ---------------------------------------------------------------- buttons, sliders, small displays
static int act[2]; static const char* actName[2]; static bool actOn[2]; static bool actClick[2]; static bool rndClick[3];
static void offer(int k, const char* n, bool on = true) { actName[k] = n; actOn[k] = on; }
static int held = -1;      // a button only counts when the press began on it
static int lampId = -1; static float lampTo = 0;      // a swipe lights the button it stands for
// The three glass buttons. Their symbols are part of the 3D render, which exists in four lights; this fades between them.
static void lampButton(int id, bool on, bool hv, bool dn) {
  static float lamp[3] = {0, 0, 0}; float& l = lamp[id - B_PASS]; float want = hv ? 2.f : on ? .86f + .14f * sinf(now_ * 2.2f - (id - B_PASS) * .9f) : 0.f; if (lampId == id) want = std::max(want, lampTo); l += (want - l) * (1 - expf(-gdt * (want > l ? 22.f : 9.f)));
  const Pic *p0 = &art(l < 1 ? "deck_off" : "deck_on"), *p1 = &art(l < 1 ? "deck_on" : "deck_hot"); int t = (int)((l < 1 ? l : l - 1) * 256); t = std::max(0, std::min(256, t)); if (dn) { p0 = p1 = &art("deck_down"); t = 0; } if (p0->w != S_DECK.w || p1->w != S_DECK.w) return;
  const Box& b = BTN[id]; float R = b.w / 2 + 8.f, cx = b.x + b.w / 2 - .5f, cy = b.y + b.h / 2 - .5f;
  for (int y = std::max(S_DECK.y, (int)(cy - R)); y < std::min(S_DECK.y + S_DECK.h, (int)(cy + R) + 2); y++) for (int x = std::max(S_DECK.x, (int)(cx - R)); x < std::min(S_DECK.x + S_DECK.w, (int)(cx + R) + 2); x++) {
    float d = R - sqrtf((x - cx) * (x - cx) + (y - cy) * (y - cy)); if (d <= 0) continue; int k = (y - S_DECK.y) * S_DECK.w + x - S_DECK.x; u32 u = p0->px[k], v = p1->px[k]; int g = ((int)(u >> 24) * (256 - t) + (int)(v >> 24) * t) >> 8; if (id == B_BEAM) g = g * 3 / 10; dot(x, y, mixc(u, v, t), (int)(std::min(1.f, d / 2) * 256), g);
  }
}
static bool button(int id, const char* label, bool on, bool lit) {
  const Box& b = BTN[id]; bool rnd = id >= B_PASS; bool hv = over(b); if (rnd && hv) { int dx = IN_.x - b.x - b.w / 2, dy = IN_.y - b.y - b.h / 2; hv = dx * dx + dy * dy < b.w * b.w / 4; } hv = hv && on; if (hv) { hotNow = id; anyHot = true; } bool dn = hv && IN_.down; int o = dn ? 2 : 0;
  if (dn && !rnd) blit(art("skin_down"), b.x - 1, b.y - 1, b.x - 1, b.y - 1, b.w + 2, b.h + 2);
  if (rnd) lampButton(id, on, hv, dn);
  else if (label) { u32 c = !on ? 0x6E6E7A : lit ? GRN : hv ? 0xD8FFC8 : BONE; int cx = b.x + b.w / 2, y = b.y + (b.h - 9) / 2 + o / 2 + 1; plaque(cx, y, label, c, lit || hv ? 130 : 0); }
  else { u32 c = hv ? GRN : 0x1A0C08; int g = hv ? 140 : 0, x = b.x + 3, y = b.y + 2; if (id == B_MINI) rect(x, y + 5, 7, 2, c, 256, g); else if (id == B_FULL) { frame(x, y, 7, 7, c, 256, g); rect(x, y, 7, 2, c, 256, g); } else { line(x, y, x + 6.f, y + 6.f, c, 256, g); line(x, y + 6.f, x + 6.f, y, c, 256, g); line(x + 1.f, y, x + 6.f, y + 5.f, c, 256, g); } }
  if (hv && IN_.press) { held = id; sClick(); } return hv && IN_.rel && held == id;
}
static int dragS = -1;
static void sliders() {
  int* eq = cur >= 0 ? GM.c[cur].eq : 0; static int idle[5] = {3, 3, 3, 3, 3}; if (!eq) eq = idle;
  for (int i = 0; i < 5; i++) {
    const Box& s = EQ_SLOT[i]; Box z = {s.x - 12, s.y - 6, s.w + 24, s.h + 12}; if (hot(z, 200 + i) && IN_.press) dragS = i; if (dragS == i) { int v = (int)lroundf(6 - 6.f * (IN_.y - s.y - 5) / (s.h - 10)); v = std::max(0, std::min(6, v)); if (v != eq[i]) { eq[i] = v; sNotch(); } }
    int y = s.y + 5 + (6 - eq[i]) * (s.h - 10) / 6; blit(art("skin"), s.x + s.w / 2 - PART_TV.w / 2, y - PART_TV.h / 2, PART_TV.x, PART_TV.y, PART_TV.w, PART_TV.h); if (dragS == i || hotNow == 200 + i) rect(s.x + s.w / 2 - 9, y, 18, 1, GRN, 256, 160);
  }
  const Box* H[2] = {&H_VOL, &H_MUS}; volatile float* V[2] = {&volMaster, &volMusic};
  for (int i = 0; i < 2; i++) { const Box& s = *H[i]; Box z = {s.x - 6, s.y - 7, s.w + 12, s.h + 14}; if (hot(z, 210 + i) && IN_.press) dragS = 10 + i; if (dragS == 10 + i) *V[i] = std::max(0.f, std::min(1.f, (IN_.x - s.x - 4.f) / (s.w - 8))); int x = s.x + 4 + (int)(*V[i] * (s.w - 8)); clipTo(s, 1); rect(s.x, s.y + 2, x - s.x, 2, GRN, 200, 110); noClip(); blit(art("skin"), x - PART_TH.w / 2, s.y + s.h / 2 - PART_TH.h / 2, PART_TH.x, PART_TH.y, PART_TH.w, PART_TH.h); }
  if (!IN_.down && dragS >= 0) { dragS = -1; keep(); }
}
static void digit(int x, int y, int d, u32 on, u32 off) {
  static const u8 S[10] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F}; static const int R_[7][4] = {{2, 0, 8, 2}, {10, 2, 2, 8}, {10, 12, 2, 8}, {2, 20, 8, 2}, {0, 12, 2, 8}, {0, 2, 2, 8}, {2, 10, 8, 2}};
  for (int s = 0; s < 7; s++) { bool l = S[d] >> s & 1; rect(x + R_[s][0], y + R_[s][1], R_[s][2], R_[s][3], l ? on : off, 256, l ? 150 : 0); }
}
static std::string ticker() {
  char b[256]; if (!GM.started) return "AREA 69 *** THE ONLY DATING APP CLEARED FOR CONTACT *** MAKE A PROFILE TO BEGIN YOUR FREE TRIAL"; int m = 0, st = 0; for (auto& c : GM.c) { m += c.st == ST_MATCHED; st += c.st == ST_STEADY; }
  if (tab == T_DATE && DT.phase >= 2) { snprintf(b, sizeof b, "ON A DATE WITH %s AT %s *** PLEASE KEEP ALL LIMBS", CAST[DT.who].name, PLACE_NAME[DT.place]); return b; }
  snprintf(b, sizeof b, "NIGHT %d OF %d *** %d IN CONTACT, %d GOING STEADY *** THE GALA IS IN %d NIGHT%s *** FIND A PLUS ONE *** ", GM.day, NIGHTS, m, st, NIGHTS - GM.day + 1, GM.day == NIGHTS ? "" : "S"); return b;
}
static void smallScreens() {
  const Box& m = S_MAIN; scan(m); clipTo(m, 2); int d = std::min(GM.day, 99); text(m.x + 10, m.y + 7, "NIGHT", DIM, 40); digit(m.x + 10, m.y + 22, d / 10, GRN, 0x0E2410); digit(m.x + 26, m.y + 22, d % 10, GRN, 0x0E2410);
  std::string t = ticker() + "     "; int w = textW(t.c_str()), o = (int)(now_ * 30) % w; Clip k = CL; CL.x0 = m.x + 62; CL.x1 = m.x + m.w - 8; rect(m.x + 62, m.y + 5, m.w - 70, 14, 0x0A1E0C); text(m.x + 64 - o, m.y + 8, t.c_str(), GRN, 100); text(m.x + 64 - o + w, m.y + 8, t.c_str(), GRN, 100); CL = k;
  for (int b = 0; b < 24; b++) { int h = (int)(SPEC[b] * 32); for (int y = 0; y < h; y += 2) rect(m.x + 64 + b * 5, m.y + 56 - y, 4, 1, y > 24 ? RED : y > 15 ? AMB : GRN, 256, 110); rect(m.x + 64 + b * 5, m.y + 57, 4, 1, DRK); }
  text(m.x + 192, m.y + 24, "69", GRN, 90); text(m.x + 209, m.y + 24, "kbps", DIM, 30); text(m.x + 241, m.y + 24, [] { for (auto& c : GM.c) if (c.st == ST_STEADY) return "duo"; return "solo"; }(), DIM, 30); text(m.x + 192, m.y + 45, "CHARGE", DIM, 30); for (int i = 0; i < CHARGES; i++) { bool on = i < GM.charge && GM.started; rect(m.x + 240 + i * 5, m.y + 44, 3, 10, on ? GM.charge < 3 ? AMB : GRN : DRK, 256, on ? 140 : 0); } noClip();
  // the curve of your voice
  const Box& c = S_CURVE; scan(c); clipTo(c, 2); for (int i = 0; i < 5; i++) rect(EQ_SLOT[i].x + 5, c.y, 1, c.h, DRK); rect(c.x, c.y + c.h / 2, c.w, 1, DRK); const int* eq = cur >= 0 ? GM.c[cur].eq : 0; float v[7]; for (int i = 0; i < 5; i++) v[i + 1] = eq ? (float)eq[i] : 3.f; v[0] = v[1]; v[6] = v[5]; float ly = 0;
  for (int x = 0; x < c.w; x++) { float u = std::max(0.f, std::min(3.999f, (c.x + x - EQ_SLOT[0].x - 5) / 55.f)); int i = (int)u; float q = u - i, a = v[i], b = v[i + 1], e = v[i + 2], f = v[std::min(i + 3, 6)], y = .5f * (2 * b + (e - a) * q + (2 * a - 5 * b + 4 * e - f) * q * q + (3 * b - a - 3 * e + f) * q * q * q); y = c.y + c.h - 6 - y / 6 * (c.h - 12); rect(c.x + x, (int)y, 1, c.y + c.h - (int)y, GRN, 26); if (x) line(c.x + x - 1.f, ly, c.x + x + .0f, y, GRN, 256, 140); ly = y; }
  noClip(); const Box& n = S_BANDS; scan(n); clipTo(n, 1); int fl = cur >= 0 && tab == T_CHAT ? GM.c[cur].band : -1;
  for (int i = 0; i < 5; i++) { bool f = i == fl; bool on = f && (int)(now_ * 3) % 2 == 0; int cx = EQ_SLOT[i].x + 5; textC(cx, n.y + 3, BAND[i], f ? on ? AMB : 0x8A6A2A : DIM, on ? 120 : 30); }
  noClip();
}
static void list() {
  const Box& b = S_LIST; scan(b); clipTo(b, 3); std::vector<int> v; for (int s : {ST_STEADY, ST_MATCHED, ST_PENDING, ST_GHOSTED, ST_DOOMED}) for (int i = 0; i < NB; i++) if (GM.c[i].st == s) v.push_back(i); static int top = 0; if (over(b)) top -= IN_.wheel; top = std::max(0, std::min(top, (int)v.size() - 9));
  if (v.empty()) { text(b.x + 10, b.y + 10, "PLAYLIST OF THE HEART", DIM, 40); text(b.x + 10, b.y + 27, GM.started ? "Nobody yet. Press SCAN and like" : "Make a profile first.", DIM, 20); if (GM.started) text(b.x + 10, b.y + 41, "somebody.", DIM, 20); }
  for (int r = 0; r < 9 && r + top < (int)v.size(); r++) {
    int i = v[r + top], y = b.y + 6 + r * 14; const Chat& c = GM.c[i]; Box z = {b.x + 3, y - 2, b.w - 6, 14}; bool can = c.st != ST_PENDING, hv = hot(z, 300 + i) && can; bool sel = i == cur && (tab == T_CHAT || tab == T_DATE); if (sel) rect(z.x, z.y, z.w, z.h, 0x17501A, 256, 20); u32 col = sel || hv ? WHT : c.st == ST_STEADY ? PNK : c.st >= ST_GHOSTED ? 0x4A5A48 : c.unread ? GRN : c.st == ST_PENDING ? DRK + 0x101010 : 0x46B840; int g = c.unread || sel ? 110 : 40;
    char t[64]; snprintf(t, sizeof t, "%d. %s", r + top + 1, CAST[i].name); text(b.x + 8, y, t, col, g); const char* s = 0; char q[16]; if (c.st == ST_PENDING) s = "waiting"; else if (c.st == ST_GHOSTED) s = "blocked you"; else if (c.st == ST_DOOMED) s = "it got messy"; else if (c.st == ST_STEADY) s = "steady"; else { snprintf(q, sizeof q, "%d%%", c.chem); s = q; } text(b.x + b.w - 10 - textW(s), y, s, col, g); if (c.unread && (int)(now_ * 2) % 2) drawHeart(b.x + b.w - 50, y + 1, PNK);
    if (hv && IN_.press) { sClick(); openChat(i); }
  }
  noClip(); const Box& f = S_FOOT; scan(f); clipTo(f, 1); char t[64]; int un = 0; for (auto& c : GM.c) un += c.unread; if (un) snprintf(t, sizeof t, "%d NEW MESSAGE%s", un, un > 1 ? "S" : ""); else snprintf(t, sizeof t, "%d OF %d BEINGS", (int)v.size(), NB); text(f.x + 8, f.y + 4, t, un ? AMB : DIM, un ? 110 : 30); noClip();
}
static void meter(const char* l, const char* r, int chem) {      // the plate under the picture
  const Box& b = S_NAME; scan(b); clipTo(b, 2); text(b.x + 9, b.y + 6, l, WHT, 100); if (r) text(b.x + b.w - 9 - textW(r), b.y + 6, r, DIM, 40);
  if (chem >= 0) { for (int i = 0; i < 49; i++) { bool on = i * 100 / 49 < chem; bool mark = i == ASK_AT * 49 / 100 || i == STEADY_AT * 49 / 100; rect(b.x + 9 + i * 6, b.y + (mark ? 19 : 21), 4, mark ? 11 : 8, on ? i * 100 / 49 >= STEADY_AT ? PNK : i * 100 / 49 >= ASK_AT ? AMB : GRN : mark ? DIM : DRK, 256, on ? 120 : 0); } }
  noClip();
}

// ---------------------------------------------------------------- pages
static float slide = 0, slideV = 0; static int slideWho = -1, slideAct = 0, dragX0 = -1; static int matched = -1;
static void act_(int k) { if (slideAct || GM.queue.empty()) return; if (k == 2 && GM.charge < 1) { sBad(); return; } slideAct = k + 1; slideWho = GM.queue[0]; slideV = k == 0 ? -1.f : 1.f; if (k == 0) sPass(); else if (k == 1) sLike(); else sBeam(); }
static void pageScan() {
  if (slideAct) { slide += slideV * gdt * 1500; if (fabsf(slide) > 340) { int i = slideWho, a = slideAct; slideAct = 0; slide = 0; if (a == 1) GM.pass(i); else if (GM.like(i, a == 3)) { matched = i; go(T_MATCH); sMatch(); hearts(26); keep(); return; } keep(); } }
  if (GM.queue.empty()) {
    blit(art("bg_void"), S_VIEW.x, S_VIEW.y); clipTo(S_VIEW); float a = now_ * 1.6f; int cx = S_VIEW.x + 156, cy = S_VIEW.y + 170; for (int r = 30; r <= 120; r += 30) for (int i = 0; i < 160; i++) dot(cx + (int)(cosf(i * .0393f) * r), cy + (int)(sinf(i * .0393f) * r), DIM, 200, 40); for (int k = 0; k < 26; k++) line((float)cx, (float)cy, cx + cosf(a - k * .02f) * 120, cy + sinf(a - k * .02f) * 120, GRN, 90 - k * 3, 90); textC(cx, S_VIEW.y + 316, "NO SIGNS OF LIFE", GRN, 120); noClip();
    meter("SCANNER", "empty", -1); head("ALL QUIET"); para("You have seen everybody in range tonight. New faces come by every night, and those you passed on come around again.", GRN); para("Talk to somebody on your list, take them out, or press SLEEP.", GRN); return;
  }
  int i = GM.queue[0]; const Being& b = CAST[i]; if (!slideAct) { if (over(S_VIEW)) { anyHot = true; if (IN_.press) dragX0 = IN_.x; } if (dragX0 >= 0) { slide = (float)(IN_.x - dragX0); if (!IN_.down) { dragX0 = -1; if (slide > 80) act_(1); else if (slide < -80) act_(0); } } else slide *= powf(.0001f, gdt); }
  if (slideAct) { lampId = slideAct == 1 ? B_PASS : slideAct == 2 ? B_LIKE : B_BEAM; lampTo = 2; } else if (dragX0 >= 0 && fabsf(slide) > 8) { lampId = slide > 0 ? B_LIKE : B_PASS; lampTo = 1 + std::min(1.f, fabsf(slide) / 80); }
  if (GM.queue.size() > 1 && fabsf(slide) > 1) { const Being& n = CAST[GM.queue[1]]; clipTo(S_VIEW); blit(art(std::string("bg_") + PLACE_ID[n.home]), S_VIEW.x, S_VIEW.y, 0, 0, -1, -1, 110); blit(art(std::string(n.id) + "_idle"), S_VIEW.x, S_VIEW.y, 0, 0, -1, -1, 110); noClip(); } else if (fabsf(slide) > 1) rect(S_VIEW.x, S_VIEW.y, S_VIEW.w, S_VIEW.h, 0);
  portrait(i, b.home, (int)slide, false); clipTo(S_VIEW); int a = (int)std::min(256.f, fabsf(slide) * 3); if (a > 30) { const char* s = slideAct == 3 ? "BEAMED" : slide > 0 ? "LIKE" : "NOPE"; u32 c = slideAct == 3 ? CYA : slide > 0 ? GRN : RED; int x = S_VIEW.x + 156 + (int)slide; int w = textW(s, 4); rect(x - w / 2 - 10, S_VIEW.y + 34, w + 20, 52, 0x050805, a / 2); frame(x - w / 2 - 10, S_VIEW.y + 34, w + 20, 52, c, a, 150); textC(x, S_VIEW.y + 40, s, c, 160, 4, a); } noClip();
  char t[80]; snprintf(t, sizeof t, "%d in range", (int)GM.queue.size()); meter(b.name, t, -1); text(S_NAME.x + 9, S_NAME.y + 20, b.kind, GRN, 70);
  head(b.name); para(std::string("Age: ") + b.age, GRN, 60, 1); para(std::string("Distance: ") + b.away, GRN, 60, 1); para(std::string("Seeking: ") + b.seeks, GRN, 60, 8); para(b.bio, WHT, 70, 9);
  text(TX, ty, "INTERESTS", DIM, 40); ty += 16; int x = TX; for (int k = 0; k < I_COUNT; k++) if (b.likes >> k & 1) { bool s = GM.likes >> k & 1; int w = textW(INTEREST[k]) + 12; if (x + w > TX + TW_) { x = TX; ty += 20; } rect(x, ty - 3, w, 16, s ? 0x4A1030 : 0x0B200D); frame(x, ty - 3, w, 16, s ? PNK : DIM, 256, s ? 120 : 30); text(x + 6, ty, INTEREST[k], s ? PNK : GRN, 80); x += w + 5; } ty += 24;
  int sh = GM.shared(i); if (sh) { snprintf(t, sizeof t, "%d in common with you.", sh); para(t, PNK, 80, 4); } else para("Nothing in common. Exciting!", DIM, 40, 4); ty = std::max(ty + 6, S_TEXT.y + S_TEXT.h - 50); para("LIKE is free and might be returned. BEAM costs 1 charge and always lands. You can also drag the picture.", DIM, 30, 0);
}
static void heartPic(int who, int place, int cx, int cy, float k, u32 rim) {      // a portrait in a heart
  Pic p = art(who < 0 ? pose(-1, false) : std::string(CAST[who].id) + "_love"); const Pic& g = art(std::string("bg_") + PLACE_ID[place]); if (!p.w || !g.w) return;
  for (int y = -80; y < 92; y++) for (int x = -92; x < 92; x++) { float u = x / (78 * k), v = -y / (74 * k) + .12f, q = u * u + v * v - .62f, h = q * q * q - u * u * v * v * v; if (h > .03f) continue; int sx = 156 + (int)(x * 1.55f / k), sy = 150 + (int)(y * 1.55f / k); u32 c = 0x201018; if (sx >= 0 && sy >= 0 && sx < p.w && sy < p.h) { c = g.px[sy * g.w + sx] & 0xFFFFFF; u32 f = p.px[sy * p.w + sx]; if (f >> 24) c = f & 0xFFFFFF; } if (h > -.004f) dot(cx + x, cy + y, rim, 256, 150); else dot(cx + x, cy + y, c); }
}
static void drawHearts() { clipTo(S_VIEW); for (auto& h : HRT) { h.y -= h.v * gdt; drawHeart(S_VIEW.x + (int)(h.x + sinf(h.y * .05f + h.s) * 8), S_VIEW.y + (int)h.y, h.s > 50 ? PNK : 0xFF90B8, h.s > 75 ? 3 : 2, 230); } HRT.erase(std::remove_if(HRT.begin(), HRT.end(), [](const Heart& h) { return h.y < -20; }), HRT.end()); noClip(); }
static void pageMatch() {
  int i = matched; const Box& v = S_VIEW; for (int y = 0; y < v.h; y++) rect(v.x, v.y + y, v.w, 1, mixc(0x2A1048, 0xC02860, y * 256 / v.h)); if (rand() % 12 == 0) hearts(1); drawHearts(); clipTo(v); float p = 1 + .03f * sinf(now_ * 7); textC(v.x + 157, v.y + 27, "CONTACT!", 0x30081C, 0, 4); textC(v.x + 156, v.y + 24, "CONTACT!", WHT, 170, 4);
  heartPic(-1, P_CRATER, v.x + 100, v.y + 172, .98f * p, WHT); heartPic(i, CAST[i].home, v.x + 210, v.y + 212, 1.04f * p, PNK); char t[120]; snprintf(t, sizeof t, "You and %s like each other.", CAST[i].name); textC(v.x + 156, v.y + 318, t, WHT, 120); noClip();
  meter(CAST[i].name, "new contact", GM.c[i].chem); head("A MATCH!", PNK); para(std::string(CAST[i].name) + " has replied from " + CAST[i].away + ". There is already a message waiting.", GRN, 70, 10); para("How to talk to them: pick a reply, but set the EQUALIZER first. It is your tone of voice. Everyone likes a different mix of warmth, weirdness, flirting, menace and jokes, and their profile gives it away.", GRN, 70, 10); para("After each message the band that was the most off starts to blink.", GRN);
  offer(0, "SAY SOMETHING"); offer(1, "KEEP SCANNING"); if (actClick[0]) openChat(i); else if (actClick[1]) go(T_SCAN);
}
static void pageChat() {
  if (cur < 0) { blit(art("bg_crater"), S_VIEW.x, S_VIEW.y); meter("NOBODY SELECTED", 0, -1); head("CHAT"); para("Pick somebody from the list on the left. If the list is empty, SCAN first.", GRN); return; }
  Chat& c = GM.c[cur]; const Being& b = CAST[cur]; LOG_ = &c.log; if (c.unread) c.unread = false; portrait(cur, b.home, 0, true); drawHearts(); char t[64]; snprintf(t, sizeof t, "attraction %d%%", c.chem); meter(b.name, t, c.chem);
  int bottom = S_TEXT.y + S_TEXT.h - 8; bool idle = !busy(); const Talk* tk = c.st == ST_MATCHED && c.step < 4 ? &b.chat[c.step] : 0; int hh = 0;
  if (tk && idle) { for (int k = 0; k < 3; k++) hh += hgt(tk->r[k].say, TW_ - 24) + 11; if (GM.charge < 1) hh = 34; } else if (idle && (c.st == ST_MATCHED)) hh = 62; else if (idle) hh = 22;
  int y0 = S_TEXT.y + 24; text(TX, S_TEXT.y + 8, b.name, WHT, 100); if (c.lock >= 0 && c.st == ST_MATCHED) { snprintf(t, sizeof t, "signal lock %d%%", c.lock); text(TX + TW_ - textW(t), S_TEXT.y + 8, t, c.lock > 85 ? PNK : AMB, 90); } rect(TX, S_TEXT.y + 20, TW_, 1, DRK); drawLog(c.log, y0, bottom - hh - 4);
  if (IN_.press && over(S_TEXT) && !idle) { if (reveal < 1e8f && !c.log.empty() && reveal < c.log.back().s.size()) reveal = 1e9f; else if (!PQ.empty()) PQ[0].wait = 0; } ty = bottom - hh; int pick = -1;
  if (tk && idle) { if (GM.charge < 1) para("Your charge is empty. Press SLEEP, they will wait.", AMB, 80); else for (int k = 0; k < 3; k++) if (choice(k, tk->r[GM.order(cur, c.step, k)].say, true)) pick = GM.order(cur, c.step, k); }
  if (pick >= 0) {
    const Reply& r = tk->r[pick]; int v = GM.reply(cur, r.score); sSend(); c.log.push_back({ME, r.say}); reveal = 1e9f; queue(1.0f, THEM, r.react, v >= 8 ? "love" : v <= -6 ? "mad" : "");
    if (c.st == ST_GHOSTED) queue(1.2f, SYS, std::string(b.name) + " has blocked you."); else if (c.step < 4) queue(1.5f, THEM, b.chat[c.step].line); else queue(1.0f, SYS, c.chem >= ASK_AT ? "They like you enough for a date. ASK OUT!" : "The conversation has run dry. Small talk can still save it, if your tone is right."); keep();
  } else if (idle && c.st == ST_MATCHED && c.step >= 4) {
    para(c.dates ? "One good evening behind you. A second date with 80% attraction makes it official." : c.chem >= ASK_AT ? "Ready for a date. It costs 3 charges." : "They need 55% attraction before a date. Small talk is all about your EQUALIZER.", AMB, 70);
  } else if (idle && c.st == ST_STEADY) para("Going steady. See you at the Gala.", PNK, 90); else if (idle && c.st >= ST_GHOSTED) para("This line is dead.", DIM, 40);
  if (c.st == ST_MATCHED) {
    bool rdy = idle && c.step >= 4; offer(0, "ASK OUT (3)", idle && GM.canAsk(cur) && GM.charge >= DATE_COST); offer(1, "SMALL TALK (1)", rdy && GM.charge >= 1);
    if (actClick[0]) { DT = {}; DT.who = cur; DT.phase = 1; go(T_DATE); } else if (actClick[1]) { int d = GM.small(cur); sSend(); c.log.push_back({ME, SMALL[(c.talked * 3 + cur) % 10]}); reveal = 1e9f; queue(1.f, THEM, d >= 4 ? b.good : d >= -1 ? b.meh : b.bad, d >= 4 ? "love" : d >= -1 ? "" : "mad"); if (c.st == ST_GHOSTED) queue(1.f, SYS, std::string(b.name) + " has blocked you."); keep(); }
  }
}
static void nextMoment() { const Being& b = CAST[DT.who]; int base = GM.c[DT.who].dates ? 2 : 0; queue(.9f, SYS, b.date[base + DT.m].line); }
static void pageDate() {
  if (DT.phase == 0) {
    blit(art("bg_diner"), S_VIEW.x, S_VIEW.y); meter("NO DATE TONIGHT", 0, -1); head("DATES"); para("When somebody is at 55% attraction and you have run through the first small talk, you can take them out for 3 charges.", GRN, 70, 9); para("Where you go matters. Read the profile: everyone has one place they love and one they can't stand.", GRN, 70, 9); para("Two good dates and 80% makes it official. Below 40%, some of them stop seeing you as company and start seeing you as something else.", GRN, 70, 12); bool any = false; for (int i = 0; i < NB; i++) if (GM.canAsk(i)) { if (!any) para("READY FOR A DATE:", DIM, 40, 4); int n = any ? 1 : 0; any = true; Box z = {TX, ty - 3, TW_, 17}; bool h = hot(z, 400 + i); text(TX + 6, ty, CAST[i].name, h ? WHT : PNK, 100); ty += 17; if (h && IN_.press) { sClick(); cur = i; if (GM.charge >= DATE_COST) { DT = {}; DT.who = i; DT.phase = 1; } else openChat(i); } (void)n; } if (!any) para("Nobody is ready yet.", DIM, 40); return;
  }
  const Being& b = CAST[DT.who]; Chat& c = GM.c[DT.who]; char t[64]; snprintf(t, sizeof t, "attraction %d%%", c.chem); cur = DT.who;
  if (DT.phase == 1) {
    static int look = -1; portrait(DT.who, look >= 0 ? look : b.home, 0, false); meter(b.name, look >= 0 ? PLACE_NAME[look] : t, c.chem); head("WHERE TO?"); para(std::string("Taking ") + b.name + " out costs 3 of your " + std::to_string(GM.charge) + " charges.", GRN, 60, 6); look = -1; int pk = -1;
    for (int p = 0; p < P_COUNT; p++) { Box z = {TX - 2, ty, TW_ + 4, 36}; bool h = hot(z, 420 + p); rect(z.x, z.y, z.w, z.h, h ? 0x1E5A1E : 0x0B200D); frame(z.x, z.y, z.w, z.h, h ? GRN : DRK, 256, h ? 110 : 0); text(TX + 6, ty + 6, PLACE_NAME[p], h ? WHT : GRN, 90); text(TX + 6, ty + 20, PLACE_NOTE[p], h ? GRN : DIM, 40); if (h) { look = p; if (IN_.press) pk = p; } ty += 40; }
    offer(0, "MAYBE LATER"); if (actClick[0]) { DT.phase = 0; openChat(cur); return; }
    if (pk >= 0) { sClick(); DT.place = pk; DT.phase = 2; DT.m = 0; dateLog.clear(); LOG_ = &dateLog; int v = GM.venue(DT.who, pk); reveal = 0; dateLog.push_back({SYS, std::string("Night ") + std::to_string(GM.day) + ". " + PLACE_NAME[pk] + "."}); queue(.5f, THEM, v > 5 ? b.atLove : v < 0 ? b.atHate : b.atOther, v > 5 ? "love" : v < 0 ? "mad" : ""); nextMoment(); musicMood = 1; keep(); }
    return;
  }
  portrait(DT.who, DT.place, 0, true); drawHearts(); meter(b.name, t, c.chem); int bottom = S_TEXT.y + S_TEXT.h - 8, base = c.dates ? 2 : 0; bool idle = !busy(); const Talk& tk = b.date[std::min(3, base + DT.m)]; int hh = 0; if (DT.phase == 2 && idle) for (int k = 0; k < 3; k++) hh += hgt(tk.r[k].say, TW_ - 24) + 11;
  text(TX, S_TEXT.y + 8, PLACE_NAME[DT.place], WHT, 100); rect(TX, S_TEXT.y + 20, TW_, 1, DRK); drawLog(dateLog, S_TEXT.y + 24, bottom - hh - 4); if (IN_.press && over(S_TEXT) && !idle) { if (!dateLog.empty() && reveal < dateLog.back().s.size()) reveal = 1e9f; else if (!PQ.empty()) PQ[0].wait = 0; }
  if (DT.phase == 2 && idle) {
    ty = bottom - hh; int pick = -1; for (int k = 0; k < 3; k++) if (choice(k, tk.r[GM.order(DT.who, 10 + base + DT.m, k)].say, true)) pick = GM.order(DT.who, 10 + base + DT.m, k);
    if (pick >= 0) {
      const Reply& r = tk.r[pick]; sSend(); GM.moment(DT.who, r.score); dateLog.push_back({ME, r.say}); reveal = 1e9f; queue(.9f, SYS, r.react, r.score == G ? "love" : r.score == B ? "mad" : ""); DT.m++;
      if (DT.m < 2 && c.st != ST_GHOSTED) nextMoment(); else { DT.phase = 3; DT.end = GM.verdict(DT.who); if (DT.end == 1) { queue(1.2f, THEM, b.steady, "love"); queue(.8f, SYS, std::string("You are going steady with ") + b.name + "!"); c.log.push_back({THEM, b.steady}); } else if (DT.end == 2) queue(1.2f, SYS, b.doom, "mad"); else { const char* s = c.chem >= STEADY_AT ? "A lovely night. One more like this and it is official." : c.chem >= ASK_AT ? "A nice night. There could be another one." : "You part politely. It needs more talk before there is another date."; queue(1.2f, SYS, s); c.log.push_back({SYS, std::string("You went out to ") + PLACE_NAME[DT.place] + "."}); } }
      keep();
    }
  }
  if (DT.phase == 3 && idle) { static int rung = -1; int k = GM.day * 100 + DT.who; if (rung != k) { rung = k; if (DT.end == 1) { sMatch(); hearts(30); } if (DT.end == 2) sDoom(); } offer(1, DT.end == 2 ? "OUCH" : "GO HOME"); if (actClick[1]) { int w = DT.who; int e = DT.end; DT = {}; if (e == 2) { cur = -1; go(T_SLEEP); } else openChat(w); } }
}
static std::vector<std::string> news; static bool morning = false;
static void pageMe() {
  static bool blinkInit = false; (void)blinkInit; portrait(-1, P_CRATER, 0, false); meter(GM.handle.empty() ? "?" : GM.handle.c_str(), "human", -1); text(S_NAME.x + 9, S_NAME.y + 20, "considered exotic", GRN, 70); bool ed = !GM.started; head(ed ? "NEW PROFILE" : "YOUR PROFILE"); text(TX, ty, "HANDLE", DIM, 40); ty += 17; Box f = {TX - 2, ty - 3, TW_ + 4, 19}; rect(f.x, f.y, f.w, f.h, 0x0B200D); frame(f.x, f.y, f.w, f.h, ed ? GRN : DRK, 256, ed ? 70 : 0); int x = text(TX + 5, ty + 1, GM.handle.c_str(), WHT, 100); if (ed && (int)(now_ * 2) % 2) rect(x + 1, ty + 1, 6, 10, GRN, 256, 140); ty += 27;
  if (ed) { if (IN_.key == VK_BACK && !GM.handle.empty()) GM.handle.pop_back(); char k = IN_.ch; if (k >= 32 && k < 127 && GM.handle.size() < 14) GM.handle += k; } int n = 0; for (int b = GM.likes; b; b &= b - 1) n++;
  char t[64]; snprintf(t, sizeof t, ed ? "PICK 3 INTERESTS (%d)" : "INTERESTS", n); text(TX, ty, t, DIM, 40); ty += 17; for (int i = 0; i < I_COUNT; i++) { Box z = {TX - 2 + i % 2 * 135, ty + i / 2 * 23, 131, 20}; bool s = GM.likes >> i & 1, h = ed && hot(z, 500 + i); rect(z.x, z.y, z.w, z.h, s ? 0x4A1030 : h ? 0x1E5A1E : 0x0B200D); frame(z.x, z.y, z.w, z.h, s ? PNK : h ? GRN : DRK, 256, s ? 110 : 0); textC(z.x + 65, z.y + 5, INTEREST[i], s ? PNK : h ? WHT : ed ? GRN : DIM, s ? 100 : 50); if (h && IN_.press) { sClick(); if (s) GM.likes &= ~(1 << i); else if (n < 3) { GM.likes |= 1 << i; n++; } } } ty += 6 * 23 + 9;
  if (ed) { para("The app shows you to beings all over the place. Shared interests make them like you back and give you a head start.", GRN, 50, 8); para("Ten nights from now is the Gala. Do not go alone.", AMB, 70); offer(1, "GO ONLINE", n == 3 && !GM.handle.empty()); if (actClick[1]) { GM.seed ^= GetTickCount() * 2654435761u; GM.begin(); keep(); sModem(); go(T_SCAN); } }
  else { int d = 0, m = 0; for (auto& c : GM.c) { d += c.dates; m += c.st >= ST_MATCHED; } snprintf(t, sizeof t, "Contacts made: %d", m); para(t, GRN, 60, 2); snprintf(t, sizeof t, "Dates survived: %d", d); para(t, GRN, 60, 2); int e = 0; for (auto b = GM.doomed; b; b &= b - 1) e++; snprintf(t, sizeof t, "Restored from backup: %d", e); para(t, GRN, 60, 2); }
}
static void toGala() { DT = {}; cur = -1; GM.partner = -1; go(T_GALA); }
static void pageSleep() {
  static float dark = 0; blit(art("bg_roof"), S_VIEW.x, S_VIEW.y, 0, 0, -1, -1, 170); clipTo(S_VIEW); for (int i = 0; i < 3; i++) { float p = fmodf(now_ * .35f + i * .33f, 1); textC(S_VIEW.x + 150 + (int)(p * 60), S_VIEW.y + 200 - (int)(p * 120), "Z", WHT, 100, 2 + i, (int)(256 * (1 - p))); } blit(art("you_blink"), S_VIEW.x, S_VIEW.y + 60 + (int)(sinf(now_ * 1.5f) * 2)); noClip(); (void)dark; char t[120]; meter(morning ? "GOOD MORNING" : "BEDTIME?", 0, -1);
  if (morning) { snprintf(t, sizeof t, "NIGHT %d", GM.day); head(t); if (news.empty()) para("You slept well. Nothing touched your feet.", GRN); for (auto& s : news) para(s, s.find("back") != std::string::npos ? PNK : GRN, 80); para("Your charge is full again.", GRN); if (GM.day == NIGHTS) para("This is the last night before the Gala!", AMB, 100); offer(1, "SCAN"); if (actClick[1]) { morning = false; go(T_SCAN); } return; }
  head("SLEEP"); snprintf(t, sizeof t, "%d charge%s left tonight.", GM.charge, GM.charge == 1 ? "" : "s"); para(t, GM.charge ? AMB : GRN, 80); if (GM.day >= NIGHTS) para("Tomorrow is the Gala. Whoever is steady by then can come with you.", PNK, 90); else { snprintf(t, sizeof t, "The Gala is in %d nights.", NIGHTS - GM.day + 1); para(t, GRN); } para("Sleeping refills your charge and brings new faces into range.", GRN);
  offer(1, GM.day >= NIGHTS ? "TO THE GALA" : "GOOD NIGHT"); if (actClick[1]) { sSleep(); DT = {}; news = GM.sleep(); keep(); if (GM.over) toGala(); else morning = true; }
}
static void pageHelp() {
  blit(art("bg_volcano"), S_VIEW.x, S_VIEW.y); blit(art(pose(9, false)), S_VIEW.x, S_VIEW.y); meter("HELP", "ask a rock", -1); head("HOW IT WORKS"); para("SCAN: drag the picture or use the big buttons. Left is no, right is yes. BEAM always works.", GRN, 60); para("CHAT: a message costs 1 charge. What you say counts, and so does your tone: the EQUALIZER. After each message the band that was furthest off blinks. The profile tells you what they like.", GRN, 60); para("DATE: from 55% attraction, 3 charges. Take them somewhere they love.", GRN, 60); para("Two dates and 80%: you go steady. Below 40% on a date: you may be eaten. The app has backups.", GRN, 60); para("The Gala is after night 10. Every being has an ending, and the ALBUM keeps the ones you have seen.", GRN, 60); para("Keys: arrows to swipe, 1 2 3 to reply, F11 full screen. The square button up right changes the window size.", DIM, 40);
}
static int albumAt = -1, albumTop = 0;      // the album shows three rows of six, the wheel and the bar on the right turn it
static void pageAlbum() {
  const Box& v = S_VIEW; rect(v.x, v.y, v.w, v.h, 0x0A0A12); static Pic th[NB]; int hv = -1; const int rows = (NB + 5) / 6, most = std::max(0, rows - 3); if (over(v)) albumTop -= IN_.wheel; static bool held_ = false; Box bar = {v.x + v.w - 8, v.y + 8, 8, 336}; if (hot(bar, 699) && IN_.press) held_ = true; if (!IN_.down) held_ = false; if (held_) albumTop = (IN_.y - bar.y - bar.h * 3 / rows / 2 + bar.h / rows / 2) * rows / bar.h; albumTop = std::max(0, std::min(albumTop, most)); rect(bar.x + 3, bar.y, 3, bar.h, 0x1C1C2C); rect(bar.x + 3, bar.y + bar.h * albumTop / rows, 3, bar.h * 3 / rows, held_ || hotNow == 699 ? WHT : GRN, 256, 90); clipTo(v);
  for (int i = albumTop * 6; i < std::min(NB, albumTop * 6 + 18); i++) {
    if (!th[i].w) th[i] = shrink(art(std::string(CAST[i].id) + "_love"), 0, 0, 312, 352, 92, 104); Box z = {v.x + 6 + i % 6 * 50, v.y + 8 + (i / 6 - albumTop) * 114, 48, 108}; bool k = (GM.loved | GM.doomed) >> i & 1, met = GM.c[i].st != ST_NEW || k; if (hot(z, 600 + i)) hv = i; rect(z.x, z.y, z.w, z.h, k ? 0x241830 : 0x12121C); Clip o = CL; CL = {z.x, z.y, z.x + z.w, z.y + z.h}; if (met) blit(th[i], z.x - 22, z.y + 3, 0, 0, -1, -1, k ? 256 : 120); else for (int y = 0; y < 104; y++) for (int x = 0; x < 92; x++) if (th[i].px[y * 92 + x] >> 24 > 127) dot(z.x - 22 + x, z.y + 3 + y, 0x1E1E2C); CL = o; frame(z.x, z.y, z.w, z.h, i == albumAt ? WHT : hv == i ? GRN : k ? PNK : 0x30304A, 256, hv == i || k ? 90 : 0); if (GM.loved >> i & 1) drawHeart(z.x + 4, z.y + z.h - 17, PNK, 2); if (GM.doomed >> i & 1) { rect(z.x + z.w - 15, z.y + z.h - 16, 11, 8, 0xE8DCC0); rect(z.x + z.w - 13, z.y + z.h - 8, 7, 3, 0xE8DCC0); rect(z.x + z.w - 13, z.y + z.h - 13, 2, 3, 0x181018); rect(z.x + z.w - 8, z.y + z.h - 13, 2, 3, 0x181018); }
  } noClip(); if (hv >= 0 && IN_.press) { sClick(); albumAt = hv; } int n = 0, d = 0; for (int i = 0; i < NB; i++) { n += GM.loved >> i & 1; d += GM.doomed >> i & 1; } char t[80]; snprintf(t, sizeof t, "%d of %d loved, %d of %d regretted", n, NB, d, NB); meter("ALBUM", 0, -1); text(S_NAME.x + 9, S_NAME.y + 20, t, GRN, 60);
  if (albumAt < 0) { head("ALBUM"); para("Everyone you have taken to the Gala, and everyone who has had you for dinner. It stays when you start over.", GRN); para("Click a picture to read how it ended.", GRN); }
  else { const Being& b = CAST[albumAt]; bool l = GM.loved >> albumAt & 1, x = GM.doomed >> albumAt & 1; head(l || x || GM.c[albumAt].st != ST_NEW ? b.name : "???"); if (l) { para("THE GALA", PNK, 90, 3); para(b.gala, GRN, 70, 10); } if (x) { para("THE OTHER WAY", RED, 90, 3); para(b.doom, GRN, 70, 10); } if (!l && !x) para("Nothing has ended here yet.", DIM, 40); }
}
static void pageGala() {
  std::vector<int> v; for (int i = 0; i < NB; i++) if (GM.c[i].st == ST_STEADY) v.push_back(i); static bool alone = false; int p = GM.partner;
  if (p < 0 && !alone && !v.empty()) { blit(art("bg_diner"), S_VIEW.x, S_VIEW.y); blit(art(pose(-1, false)), S_VIEW.x, S_VIEW.y); meter(GM.handle.c_str(), "dressed up", -1); head("THE GALA", PNK); para("The night is here. Who are you taking?", GRN); int k = 0; for (int i : v) { if (k < 9 && choice(k, CAST[i].name, true)) { GM.partner = i; GM.loved |= 1ull << i; sMatch(); hearts(40); keep(); } k++; } return; }
  if (p >= 0) { FACE.mood = "love"; FACE.until = now_ + 1; portrait(p, CAST[p].love, 0, true); if (rand() % 25 == 0) hearts(1); drawHearts(); meter(CAST[p].name, "your plus one", 100); head("THE GALA", PNK); para(CAST[p].gala, WHT, 80, 12); textC(TX + TW_ / 2, ty + 6, "THE END", PNK, 150, 2); }
  else { blit(art("bg_roof"), S_VIEW.x, S_VIEW.y); blit(art(pose(-1, false)), S_VIEW.x, S_VIEW.y); meter(GM.handle.c_str(), "party of one", -1); head("THE GALA"); para(SOLO, WHT, 80, 12); }
  offer(0, "ALBUM"); offer(1, "NEW TRIAL"); if (actClick[0]) { back_ = T_GALA; go(T_ALBUM); } if (actClick[1]) { u32 s = GM.rnd(); int r = GM.runs + 1; auto lo = GM.loved, d = GM.doomed; std::string h = GM.handle; GM = Game(); GM.seed = s ? s : 1; GM.loved = lo; GM.doomed = d; GM.runs = r; GM.handle = h; cur = -1; alone = false; keep(); go(T_ME); }
}

static void frameApp(float dt) {
  gdt = dt; now_ += dt; hotNow = -1; lampId = -1; anyHot = false; talkUpdate(dt); spectrum(dt); noClip(); for (int i = 0; i < WW * HH; i++) PX[i] = 0; clearText(); actName[0] = actName[1] = 0; actOn[0] = actOn[1] = false; ty = S_TEXT.y + 10; scan(S_TEXT); smallScreens(); int was = tab;
  switch (tab) { case T_SCAN: pageScan(); break; case T_CHAT: pageChat(); break; case T_DATE: pageDate(); break; case T_ME: pageMe(); break; case T_SLEEP: pageSleep(); break; case T_HELP: pageHelp(); break; case T_ALBUM: pageAlbum(); break; case T_MATCH: pageMatch(); break; case T_GALA: pageGala(); break; }
  if (tab != was) { actName[0] = actName[1] = 0; actOn[0] = actOn[1] = false; } list(); actClick[0] = actClick[1] = false; noClip(); blit(art("skin"), 0, 0, 0, 0, WW, HH);
  for (int y = 0; y < 24; y++) for (int x = 380; x < 586; x++) { u32& p = PX[y * WW + x]; int g = p >> 8 & 255, r = p >> 16 & 255; if (g > 130 && g > r + 50) p = (p & 0xFFFFFF) | 110u << 24; }      // the name is a lamp
  bool st = GM.started, onDate = tab == T_DATE && DT.phase >= 2, nav = st && !onDate && !GM.over;
  if (button(B_SCAN, "SCAN", nav, tab == T_SCAN || tab == T_MATCH)) { morning = false; go(T_SCAN); } if (button(B_CHAT, "CHAT", nav, tab == T_CHAT)) { int k = cur; if (k < 0 || GM.c[k].st < ST_MATCHED) { k = -1; for (int i = 0; i < NB; i++) if (GM.c[i].st == ST_MATCHED && (k < 0 || GM.c[i].unread)) k = i; } if (k >= 0) openChat(k); else { cur = -1; go(T_CHAT); } }
  if (button(B_DATE, "DATE", nav, tab == T_DATE)) { DT = {}; go(T_DATE); } if (button(B_ME, "ME", nav, tab == T_ME)) go(T_ME); if (button(B_SLEEP, "SLEEP", nav, tab == T_SLEEP)) { morning = false; go(T_SLEEP); }
  bool side = !onDate; if (button(B_HELP, "HELP", side, tab == T_HELP)) { if (tab == T_HELP) go(back_); else { if (tab != T_ALBUM) back_ = tab; go(T_HELP); } } if (button(B_ALBUM, "ALBUM", side, tab == T_ALBUM)) { if (tab == T_ALBUM) go(back_); else { if (tab != T_HELP) back_ = tab; go(T_ALBUM); } }
  for (int k = 0; k < 2; k++) actClick[k] = button(B_ACT1 + k, actName[k] ? actName[k] : "", actName[k] && actOn[k], false) || (k == 1 && IN_.key == VK_RETURN && actName[1] && actOn[1] && tab != T_ME);
  bool sw = tab == T_SCAN && !GM.queue.empty() && !slideAct; if (button(B_PASS, 0, sw, false) || (sw && IN_.key == VK_LEFT)) act_(0); if (button(B_BEAM, 0, sw && GM.charge > 0, false) || (sw && IN_.key == VK_UP)) act_(2); if (button(B_LIKE, 0, sw, false) || (sw && IN_.key == VK_RIGHT)) act_(1);
  if (button(B_MINI, 0, true, false)) wantMini = true; if (button(B_FULL, 0, true, false)) wantSize = true; if (button(B_CLOSE, 0, true, false)) wantClose = true; sliders(); plaque(43, 148, "VOL", BONE); plaque(182, 148, "MUS", BONE);
  if (hotNow != hotLast) { hotLast = hotNow; if (hotNow >= 0) sHover(); } if (IN_.rel) held = -1; IN_.press = IN_.rel = false; IN_.wheel = 0; IN_.key = 0; IN_.ch = 0;
}
