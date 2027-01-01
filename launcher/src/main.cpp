// The Sweatshop launcher: gets, updates and runs everything in the repo, freezes a game so you can pick things on
// its screen, and sends notes about them to Discord. See README.txt.
#include "note.h"
#include "test.h"
#include "install.h"

enum { V_GAMES, V_NOTES, V_SETTINGS };
enum { H_TAB = 100, H_ROW, H_PLAY, H_NOTE, H_FREEZE, H_FOLDER, H_REMOVE, H_HIDE, H_VIEW, H_ALL, H_CHECK, H_HOTKEY, H_AUTO, H_ADDHOOK, H_CLEARHOOKS, H_SENDALL, H_NOTEDIR, H_NOTEDEL, H_ONLINE, H_LOOK, H_FAV, H_IDEA };
enum { T_ALL, T_PC, T_UPDATES, T_HIDDEN, T_FAV };
enum { HK_PAUSE = 1 };
static const char* PIC_DIR = "launcher/pics/";

struct App {
  HWND wnd = 0; Ui u; HWND eFind = 0, eName = 0, eHook = 0; HBRUSH dark = 0;
  int view = V_GAMES, tab = 0, scroll = 0, detail = 0, detailMax = 0, notesScroll = 0; Str sel, find; bool anyHidden = false, filling = false, hkOk = false;
  RECT list = {}; std::vector<Game> rows; std::vector<Note> notes; std::map<Str, RepoFile> pics; Str picsFor;
  std::set<int> openIdeas; std::vector<Note> mine; int mineRev = 0;      // mine: your own ideas, kept in step with g_notesRev

  static bool fav(const Str& id) { return !g_set.get("fav." + id).empty(); }
  void star(const Str& id) { bool on = !fav(id); g_set.set("fav." + id, on ? "1" : ""); InvalidateRect(wnd, 0, FALSE); }

  static bool hidden(const Str& id) { return !g_set.get("hide." + id).empty(); }
  void hide(Str id) {      // or show again; the selection moves to the next one, so several can go in a row
    bool on = !hidden(id); size_t i = 0; while (i < rows.size() && rows[i].id != id) i++;
    if (sel == id && i < rows.size() && rows.size() > 1) { sel = rows[i + 1 < rows.size() ? i + 1 : i - 1].id; detail = 0; g_set.set("last", sel); }
    g_set.set("hide." + id, on ? "1" : ""); say(on ? "Hidden. Find it under Hidden" : "Back in the list");
  }

  std::vector<Game> snapshot(int* stale = 0, int* have = 0, size_t* missing = 0) {
    Lock l(g_cat.m); std::vector<Game> o; Str q = lower(find); bool& any = anyHidden; any = false; if (stale) *stale = *have = 0, *missing = 0;
    for (auto& g : g_cat.games) any |= hidden(g->id);
    if (!any && tab == 3) tab = 0;
    for (auto& g : g_cat.games) {
      bool off = any && hidden(g->id); if (stale && off) *have += g->installed(); else if (stale) { *stale += g->stale(); *have += g->installed(); if (!g->installed() || g->stale()) *missing += g->size; }
      if (tab == T_FAV ? !fav(g->id) : off != (tab == T_HIDDEN)) continue;      // a favorite shows there even when it's hidden from the rest
      if (tab == 1 &&!g->installed()) continue;
      if (tab == 2 && !g->stale() && !g->job) continue;
      if (!q.empty() && lower(g->title + " " + g->folder).find(q) == Str::npos) continue;
      o.push_back(*g);
    }
    if (picsFor != g_cat.commit) { picsFor = g_cat.commit; pics.clear(); for (auto& f : g_cat.files) if (startsWith(f.path, PIC_DIR)) { Str b = baseName(f.path); pics[b.substr(0, b.rfind('.'))] = f; } }
    return o;
  }
  std::shared_ptr<Game> find_(const Str& id) { Lock l(g_cat.m); for (auto& g : g_cat.games) if (g->id == id) return g; return nullptr; }
  std::shared_ptr<Gdiplus::Bitmap> pic(const Game& g, bool small) { Str n = g.web ? g.folder : stem(g.id); if (auto b = g_pics.built(n, small ? 144 : 0)) return b; auto i = pics.find(n); return i == pics.end() ? nullptr : g_pics.get(i->second, small ? 144 : 0); }
  static Str mb(size_t n) { char b[32]; snprintf(b, 32, n < 1048576 ? "%.0f KB" : "%.1f MB", n < 1048576 ? n / 1024.0 : n / 1048576.0); return b; }

  // a flat colour with the first letter, for things that have no picture
  void tile(const Game& g, RECT r, bool small) {
    if (auto b = pic(g, small)) { u.picture(*b, r, true); return; }
    unsigned h = 7; for (char c : g.folder) h = h * 31 + (unsigned char)c; const uint32_t c[] = {0x5B4636, 0x3E5247, 0x5A3B3B, 0x3D4A5C, 0x5C5333, 0x4D3F58};
    u.rect(r, c[h % 6]); u.text(r, Str(1, (char)toupper((unsigned char)g.title[0])), small ? F_HEAD : F_BIG, 0xE8DDC6, DT_SINGLELINE | DT_CENTER | DT_VCENTER);
  }

  void paint(HDC dc) {
    RECT c; GetClientRect(wnd, &c); int W = c.right, H = c.bottom; u.begin(dc, W, H); u.rect(c, col::bg);
    int stale, have; size_t missing; rows = snapshot(&stale, &have, &missing); int side = u.px(370), pad = u.px(16);
    u.rect(R(0, 0, side, H), col::side);
    u.text(R(pad, u.px(14), side - pad * 2, u.px(40)), "SWEATSHOP", F_BIG, col::text);
    RECT f = R(pad, u.px(64), side - pad * 2, u.px(36)); u.box(f, col::card); place(eFind, inset(f, u.px(9)), u.font[F_BODY]);
    Str tabs[5] = {"All", "On this PC", stale ? "Updates (" + std::to_string(stale) + ")" : "Updates", "Hidden", "Favorites"}; const int order[5] = {T_ALL, T_FAV, T_PC, T_UPDATES, T_HIDDEN}; int x = pad - u.px(8), nt = 4 + anyHidden, sum = 0;
    for (int k = 0; k < nt; k++) sum += u.width(tabs[order[k]], F_BOLD);
    int gap = max(u.px(6), min(u.px(20), (side - x * 2 - sum) / nt));      // the tabs move closer together when there are many
    x = pad - gap / 2; for (int k = 0; k < nt; k++) { int i = order[k], w = u.width(tabs[i], F_BOLD) + gap; RECT r = R(x, u.px(108), w, u.px(30)); u.text(r, tabs[i], F_BOLD, tab == i ? col::text : u.over(r) ? col::text : col::dim, DT_SINGLELINE | DT_CENTER | DT_VCENTER); if (tab == i) u.rect(R(x + gap / 2, r.bottom, w - gap, u.px(2)), col::hot); u.hit(r, H_TAB, i); x += w; }
    int foot = u.px(140); list = {0, u.px(148), side, H - foot}; paintList();
    u.rect(R(0, H - foot, side, 1), col::line);
    Str st; bool busy = false; int jobs = 0; { Lock l(g_cat.m); st = g_cat.status; busy = g_cat.checking; for (auto& g : g_cat.games) jobs += g->job != 0; }
    if (jobs) st = "Downloading " + std::to_string(jobs) + (jobs == 1 ? " game" : " games"); else if (st.empty()) st = std::to_string(have) + " on this PC, everything " + (stale ? "else " : "") + "up to date";
    if (!jobs && !busy && stale && st.find("limiting") == Str::npos) st = std::to_string(stale) + (stale == 1 ? " update waiting" : " updates waiting");
    u.text(R(pad, H - foot + u.px(8), side - pad * 2, u.px(24)), st, F_SMALL, col::dim);
    u.button(R(pad, H - foot + u.px(38), side - pad * 2, u.px(36)), busy ? "Checking for updates" : "Check for updates", H_CHECK, 0, 0, !busy);
    int bw = (side - pad * 2 - u.px(16)) / 3, by = H - u.px(52);
    const char* names[3] = {"Games", "Notes", "Settings"}; for (int i = 0; i < 3; i++) { RECT r = R(pad + i * (bw + u.px(8)), by, bw, u.px(36)); u.button(r, names[i], H_VIEW, i); if (view == i) u.frame(r, col::hot, 6, 1.5f); }
    RECT m = {side, 0, W, H}; bool s = view == V_SETTINGS;
    if (view == V_GAMES) paintDetail(m, missing, stale); else if (view == V_NOTES) paintNotes(m); else paintSettings(m);
    if (!s) { place(eName, R(0, 0, 10, 10), u.font[F_BODY], false); place(eHook, R(0, 0, 10, 10), u.font[F_BODY], false); }
    drawToast(u, W, H); u.end(dc);
  }
  void drawStar(RECT r, bool on, uint32_t c) {
    Gdiplus::PointF p[10]; float cx = (r.left + r.right) / 2.f, cy = (r.top + r.bottom) / 2.f + u.s * 0.5f, big = u.s * 8;
    for (int i = 0; i < 10; i++) { float a = -1.5708f + i * 0.62832f, q = i % 2 ? big * 0.45f : big; p[i] = Gdiplus::PointF(cx + cosf(a) * q, cy + sinf(a) * q); }
    if (on) { Gdiplus::SolidBrush b(gcol(c)); u.g->FillPolygon(&b, p, 10); } else { Gdiplus::Pen b(gcol(c), 1.3f * u.s); u.g->DrawPolygon(&b, p, 10); }
  }
  void paintList() {
    int rh = u.px(54), n = (int)rows.size(), tall = list.bottom - list.top; scroll = max(0, min(scroll, n * rh - tall));
    HRGN clip = CreateRectRgnIndirect(&list); SelectClipRgn(u.dc, clip); auto st = u.g->Save(); u.g->SetClip(Gdiplus::Rect(list.left, list.top, list.right - list.left, tall));
    if (!n) u.text(R(u.px(16), list.top + u.px(8), list.right - u.px(32), u.px(60)), tab == T_FAV && find.empty() ? "No favorites yet. Click the star on a game to put it here" : tab == 2 && find.empty() ? "Everything is up to date" : tab == 1 && find.empty() ? "Nothing here yet. Press Get on a game" : find.empty() ? "Waiting for the list" : "No games match", F_BODY, col::dim, DT_WORDBREAK);
    for (int i = scroll / rh; i < n && i * rh - scroll < tall; i++) {
      Game& g = rows[i]; RECT r = R(u.px(8), list.top + i * rh - scroll, list.right - u.px(16), rh - u.px(2)); bool on = g.id == sel && view == V_GAMES;
      if (on || u.over(r)) u.box(r, on ? col::cardHi : col::card);
      RECT t = R(r.left + u.px(8), r.top + u.px(6), u.px(72), u.px(40)); tile(g, t, true);
      Str tag; uint32_t c = col::faint; if (auto* p = running(g.id)) { tag = p->paused ? "Paused" : "Running"; c = col::good; } else if (g.job == 2) { tag = std::to_string((int)(g.progress * 100)) + "%"; c = col::hot; } else if (g.job == 1) { tag = "Waiting"; c = col::hot; } else if (!g.error.empty()) { tag = "Failed"; c = col::bad; } else if (g.stale()) { tag = "Update"; c = col::hot; }
      int tw = tag.empty() ? 0 : u.width(tag, F_SMALL) + u.px(8), tx = t.right + u.px(12), w = r.right - tx - u.px(10);
      u.text(R(tx, r.top + u.px(6), w - u.px(24), u.px(22)), g.title, F_BOLD, g.installed() ? col::text : col::dim); u.text(R(tx, r.top + u.px(26), w - tw, u.px(18)), channelName(g.folder), F_SMALL, col::faint);
      if (tw) u.text(R(r.right - tw - u.px(10), r.top + u.px(26), tw, u.px(18)), tag, F_SMALL, c, DT_SINGLELINE | DT_VCENTER | DT_RIGHT);
      RECT h = {r.left, max(r.top, list.top), r.right, min(r.bottom, list.bottom)}; u.hit(h, H_ROW, i);
      RECT s = R(r.right - u.px(34), r.top + u.px(2), u.px(32), u.px(26)), sh; bool like = fav(g.id), at = u.over(s); drawStar(s, like, like ? at ? col::hotHi : col::hot : at ? col::text : 0x5A5146);
      if (IntersectRect(&sh, &s, &list)) u.hit(sh, H_FAV, i);
    }
    if (n * rh > tall) { int h = max(u.px(30), tall * tall / (n * rh)), y = list.top + (tall - h) * scroll / max(1, n * rh - tall); u.box(R(list.right - u.px(6), y, u.px(4), h), col::line, 2); }
    u.g->Restore(st); u.g->Flush(Gdiplus::FlushIntentionSync); SelectClipRgn(u.dc, 0); DeleteObject(clip);
  }
  // What the memo channel has on this project, each idea folded to its first lines until it's clicked. Your own notes that
  // aren't on that list yet come first.
  void paintIdeas(const Game& g, int x, int& y, int w) {
    std::vector<Idea> l; Str all; { Lock k(g_cat.m); auto i = g_cat.ideas.find(g.folder); if (i != g_cat.ideas.end()) l = i->second; all = g_cat.ideasFlat; }
    if (mineRev != g_notesRev) { mineRev = g_notesRev; mine = listNotes(); mine.erase(std::remove_if(mine.begin(), mine.end(), [](const Note& n) { return n.to != MEMO; }), mine.end()); }
    w = min(w, u.px(720)); int pad = u.px(14), in = w - pad * 2, line = u.height("X", F_BODY, in);
    u.text(R(x, y, w, u.px(26)), "Ideas", F_HEAD, col::text); y += u.px(34); bool none = l.empty();
    for (auto& n : mine) {
      size_t nl = n.text.find('\n'); Str t = nl == Str::npos ? "" : trim(n.text.substr(nl + 1)); if (n.folder != g.folder || t.empty() || ideaListed(t, all)) continue;
      none = false; int h = min(line * 3, u.height(t, F_BODY, in)), tall = u.px(38) + h + u.px(6); u.box(R(x, y, w, tall), col::side);
      u.text(R(x + pad, y + u.px(8), in, u.px(20)), Str("Your note, ") + (n.sent ? "sent, not on the list yet" : hookFor(MEMO).empty() ? "waiting for a link to " + channelName(MEMO) : "not sent yet"), F_SMALL, n.sent ? col::faint : col::hot);
      u.text(R(x + pad, y + u.px(30), in, h), t, F_BODY, col::dim, DT_WORDBREAK | DT_EDITCONTROL | DT_END_ELLIPSIS); y += tall + u.px(8);
    }
    for (auto& d : l) {
      bool open = openIdeas.count(d.n) != 0; Str intro; size_t k = 0; while (k < d.lines.size() && (!k || !d.lines[k].dot)) { if (k) intro += "\n"; intro += d.lines[k].text; k++; }
      int full = intro.empty() ? 0 : u.height(intro, F_BODY, in), shut = min(full, line * 3), rest = (int)(d.lines.size() - k); bool more = full > shut || rest;
      auto body = [&](int top, bool draw) {      // returns where it ends
        for (auto& q : d.lines) { int ix = u.px(16) * q.depth + (q.dot ? u.px(14) : 0), h = u.height(q.text, F_BODY, in - ix); if (draw) { if (q.dot) u.text(R(x + pad + ix - u.px(14), top, u.px(14), line), "\xE2\x80\xA2", F_BODY, col::faint); u.text(R(x + pad + ix, top, in - ix, h), q.text, F_BODY, col::dim, DT_WORDBREAK); } top += h + u.px(4); }
        return top; };
      int top = u.px(54), tall = (open ? body(top, false) : top + shut) + (more ? u.px(30) : u.px(10)); RECT r = R(x, y, w, tall); bool at = more && u.over(r);
      u.box(r, at ? col::card : col::side); int sw = d.state.empty() ? 0 : u.width(d.state, F_SMALL) + u.px(4);
      u.text(R(x + pad, y + u.px(8), in - sw - u.px(10), u.px(22)), d.name, F_BOLD, col::text); if (sw) u.text(R(x + w - pad - sw, y + u.px(8), sw, u.px(22)), d.state, F_SMALL, d.state == "liked" ? col::good : d.state == "open" ? col::hot : col::faint, DT_SINGLELINE | DT_VCENTER | DT_RIGHT);
      u.text(R(x + pad, y + u.px(29), in, u.px(18)), "#" + std::to_string(d.n) + (d.who.empty() ? "" : ", " + d.who), F_SMALL, col::faint);
      if (open) body(y + top, true); else if (shut) u.text(R(x + pad, y + top, in, shut), intro, F_BODY, col::dim, DT_WORDBREAK | DT_EDITCONTROL | DT_END_ELLIPSIS);
      if (more) { u.text(R(x + pad, r.bottom - u.px(26), in, u.px(20)), open ? "Show less" : rest ? "Show " + std::to_string(rest) + (rest == 1 ? " more line" : " more lines") : "Show all of it", F_SMALL, at ? col::text : col::faint); u.hit(r, H_IDEA, d.n); }
      y += tall + u.px(8);
    }
    if (none) { u.text(R(x, y, w, u.px(24)), "None yet. Write a note to add one", F_BODY, col::dim); y += u.px(28); }
    y += u.px(18);
  }
  void paintDetail(RECT m, size_t missing, int stale) {
    auto gp = find_(sel); if (!gp) { u.text(m, "Pick a game", F_HEAD, col::faint, DT_SINGLELINE | DT_CENTER | DT_VCENTER); return; }
    Game g; { Lock l(g_cat.m); g = *gp; } wantChanges(g.folder);
    int W = m.right - m.left, pad = u.px(28), w = min(W - pad * 2, u.px(960)), x = m.left + pad, y = -detail; HRGN clip = CreateRectRgnIndirect(&m); SelectClipRgn(u.dc, clip);
    int ph = min((int)((m.bottom - m.top) * 0.52f), w * 9 / 16); auto b = pic(g, false);
    RECT p = R(m.left, y, W, ph); if (b) { u.rect(p, 0x0E0C0A); u.picture(*b, p, b->GetWidth() * 1.f / b->GetHeight() > 1.2f); } else tile(g, p, false);
    y += ph + u.px(20); u.text(R(x, y, w, u.px(40)), g.title, F_BIG, col::text); y += u.px(42);
    Str sub = channelName(g.folder) + ", " + mb(g.size) + (g.web ? ", opens in your browser" : ""); u.text(R(x, y, w, u.px(22)), sub, F_SMALL, col::faint); y += u.px(36);
    auto* run = running(g.id); int bx = x, bh = u.px(42);
    auto btn = [&](const Str& t, int id, int kind, bool on = true) { int bw = u.buttonW(t) + (kind == 1 ? u.px(28) : 0); u.button(R(bx, y, bw, bh), t, id, 0, kind, on); bx += bw + u.px(8); };
    if (run) { btn(run->paused ? "Back to game" : "Pause and pick", H_FREEZE, 1); }
    else if (g.job) { int bw = u.px(200); RECT r = R(bx, y, bw, bh); u.box(r, col::card); if (g.progress > 0.02f) u.box(R(bx, y, max(u.px(12), (int)(bw * g.progress)), bh), 0x8A4620); u.text(r, g.job == 1 ? "Waiting" : "Downloading " + std::to_string((int)(g.progress * 100)) + "%", F_BOLD, col::text, DT_SINGLELINE | DT_CENTER | DT_VCENTER); bx += bw + u.px(8); }
    else btn(!g.installed() ? "Get and play" : g.stale() ? "Update and play" : "Play", H_PLAY, 1);
    btn("Write a note", H_NOTE, 0); if (g.installed()) btn("Folder", H_FOLDER, 0); if (g.installed() && !run && !g.job) btn("Remove", H_REMOVE, 0);
    btn(hidden(g.id) ? "Show in list" : "Hide", H_HIDE, 0);
    y += bh + u.px(12);
    if (run && !run->paused) { u.text(R(x, y, w, u.px(24)), hkOk ? "Press " + hotkeyName() + " in the game to freeze it and write a note" : hotkeyName() + " is taken by another program. Pick another key in Settings", F_BODY, hkOk ? col::good : col::bad); y += u.px(30); }
    if (!g.error.empty()) { u.text(R(x, y, w, u.px(24)), g.error, F_BODY, col::bad); y += u.px(30); }
    y += u.px(8); if (!g.about.empty()) { int h = u.height(g.about, F_BODY, min(w, u.px(720))); u.text(R(x, y, min(w, u.px(720)), h), g.about, F_BODY, col::dim, DT_WORDBREAK); y += h + u.px(26); }
    paintIdeas(g, x, y, w);
    std::vector<Change> ch; { Lock l(g_cat.m); auto i = g_cat.changes.find(g.folder); if (i != g_cat.changes.end()) ch = i->second; }
    if (!ch.empty()) { u.text(R(x, y, w, u.px(26)), "What changed", F_HEAD, col::text); y += u.px(34); for (auto& c : ch) { u.text(R(x, y, u.px(92), u.px(24)), c.when, F_SMALL, col::faint); u.text(R(x + u.px(96), y, w - u.px(96), u.px(24)), c.text, F_BODY, col::dim); y += u.px(26); } }
    if (missing && g_cat.online) { y += u.px(18); Str t = stale ? "Get and update everything (" + mb(missing) + ")" : "Get every game (" + mb(missing) + ")"; u.button(R(x, y, u.buttonW(t), u.px(36)), t, H_ALL); y += u.px(36); }
    int total = y + detail + u.px(28); detailMax = max(0, total - (int)m.bottom); if (detail > detailMax) { detail = detailMax; InvalidateRect(wnd, 0, FALSE); }
    SelectClipRgn(u.dc, 0); DeleteObject(clip);
  }
  void paintNotes(RECT m) {
    int pad = u.px(28), x = m.left + pad, w = min((int)(m.right - m.left) - pad * 2, u.px(900)), y = u.px(20); int wait = 0; for (auto& n : notes) wait += !n.sent;
    u.text(R(x, y, w, u.px(40)), "Notes", F_BIG, col::text); y += u.px(52);
    if (notes.empty()) { u.text(R(x, y, w, u.px(60)), "Nothing yet. Start a game and press " + hotkeyName() + " to freeze it, then click what the note is about.", F_BODY, col::dim, DT_WORDBREAK); return; }
    if (wait) { Str t = "Send " + std::to_string(wait) + " waiting"; u.button(R(x, y, u.buttonW(t), u.px(36)), t, H_SENDALL, 0, 1); y += u.px(52); }
    int rh = u.px(84), n = max(1, (int)(m.bottom - y - u.px(12)) / rh); notesScroll = max(0, min(notesScroll, (int)notes.size() - n));
    for (int k = 0; k < n && k + notesScroll < (int)notes.size(); k++) {
      Note& o = notes[k + notesScroll]; RECT r = R(x, y + k * rh, w, rh - u.px(8)); u.box(r, col::side); size_t nl = o.text.find('\n'); Str body = nl == Str::npos ? "" : replaceAll(o.text.substr(nl + 1), "\n", "  ");
      int bw = u.px(76), rx = r.right - bw * 2 - u.px(16); u.text(R(r.left + u.px(14), r.top + u.px(10), rx - r.left - u.px(20), u.px(22)), o.title, F_BOLD, col::text);
      u.text(R(r.left + u.px(14), r.top + u.px(32), rx - r.left - u.px(20), u.px(20)), trim(body), F_BODY, col::dim); u.text(R(r.left + u.px(14), r.top + u.px(53), rx - r.left, u.px(18)), (o.to == MEMO ? "Idea, " : "") + replaceAll(o.when, ".", ":") + (o.sent ? ", sent" : hookFor(o.to).empty() ? ", no Discord link for it" : ", not sent"), F_SMALL, o.sent ? col::faint : col::hot);
      u.button(R(rx, r.top + (rh - u.px(8) - u.px(32)) / 2, bw, u.px(32)), "Open", H_NOTEDIR, k + notesScroll); u.button(R(rx + bw + u.px(6), r.top + (rh - u.px(8) - u.px(32)) / 2, bw, u.px(32)), "Delete", H_NOTEDEL, k + notesScroll);
    }
  }
  void paintSettings(RECT m) {
    int pad = u.px(28), x = m.left + pad, w = min((int)(m.right - m.left) - pad * 2, u.px(620)), y = u.px(20); u.text(R(x, y, w, u.px(40)), "Settings", F_BIG, col::text); y += u.px(60);
    auto label = [&](const Str& t, const Str& s) { u.text(R(x, y, w, u.px(22)), t, F_BOLD, col::text); y += u.px(22); int h = u.height(s, F_SMALL, w); u.text(R(x, y, w, h), s, F_SMALL, col::dim, DT_WORDBREAK); y += h + u.px(8); };
    label("Your name", "Shown on the notes you send."); RECT e = R(x, y, u.px(300), u.px(36)); u.box(e, col::card); place(eName, inset(e, u.px(9)), u.font[F_BODY]); y += u.px(56);
    label("Pause key", "Freezes the game you're playing and opens the note. Press it again to go back."); u.button(R(x, y, u.px(150), u.px(36)), hotkeyName(), H_HOTKEY); y += u.px(56);
    label("Updates", "Checks every ten minutes while the launcher is open, and when you press Check for updates."); Str a = g_set.get("auto_update", "1") == "1" ? "Games update by themselves" : "Games wait for you to update"; u.button(R(x, y, u.buttonW(a), u.px(36)), a, H_AUTO); y += u.px(56);
    label("Look inside games", "Finds the real object behind a click, by watching what the game draws and reading its memory while it is frozen. Counts from the next start of a game."); Str li = looking() ? "On" : "Off"; u.button(R(x, y, u.px(150), u.px(36)), li, H_LOOK); y += u.px(56);
    int own = 0; bool all = false; { Lock l(g_set.m); for (auto& k : g_set.v) if (startsWith(k.first, "hook.") || startsWith(k.first, "chan.")) { if (k.first == "hook.*") all = true; else own++; } }
    label("Discord", (own ? "Linked to " + std::to_string(own) + (own == 1 ? " channel. " : " channels. ") : Str()) + (all ? "Notes without their own channel go to the shared one. " : "") +
      "Paste a channel's webhook link to send every note there, or folder=link to send one game's notes to its own channel. In Discord: Edit Channel, Integrations, Webhooks. Anyone who has the link can post there, so it stays in your settings on this PC.");
    e = R(x, y, w - u.px(92), u.px(36)); u.box(e, col::card); place(eHook, inset(e, u.px(9)), u.font[F_BODY]); u.button(R(x + w - u.px(84), y, u.px(84), u.px(36)), "Add", H_ADDHOOK, 0, 1); y += u.px(46);
    if (own || all) u.button(R(x, y, u.buttonW("Forget Discord links"), u.px(34)), "Forget Discord links", H_CLEARHOOKS);
  }

  void say(const Str& s) { g_toast = s; g_toastAt = GetTickCount64(); SetTimer(wnd, 2, 6200, 0); InvalidateRect(wnd, 0, FALSE); if (g_note.open()) { InvalidateRect(g_note.wnd, 0, FALSE); } }
  void hotkey() {
    UnregisterHotKey(wnd, HK_PAUSE); hkOk = false; if (g_run.empty()) return; Str k = hotkeyName();
    hkOk = RegisterHotKey(wnd, HK_PAUSE, 0x4000 /*no repeat*/ | (k[0] == 'C' ? MOD_CONTROL | MOD_SHIFT : 0), k == "F8" ? VK_F8 : k == "F9" ? VK_F9 : k == "Pause" ? VK_PAUSE : 'P') != 0;
  }
  void start(const Str& id) {
    auto g = find_(id); if (!g) return; Game c; { Lock l(g_cat.m); c = *g; } if (running(id)) return;
    if (looking() && !c.web) wantSource(c.folder, c.id); Str e = launch(c); if (!e.empty()) { say(e); return; }
    if (!c.web) { hotkey(); SetTimer(wnd, 1, 500, 0); }
    InvalidateRect(wnd, 0, FALSE);
  }
  void play(const Str& id) {
    auto g = find_(id); if (!g) return; bool need, online; { Lock l(g_cat.m); need = !g->installed() || g->stale(); online = g_cat.online; }
    if (need && (online || !g->installed())) enqueue(g, true); else start(id);
  }
  // Freeze the game in front (or the one asked for), or let it go again.
  void toggle(const Str& id) {
    if (g_note.open() && !g_note.frame.empty()) { g_note.close(); return; }
    Running* r = id.empty() ? nullptr : running(id);
    if (!r) { DWORD pid = 0; GetWindowThreadProcessId(GetForegroundWindow(), &pid); for (auto& x : g_run) { auto p = jobPids(x.job); if (std::count(p.begin(), p.end(), pid)) r = &x; } }
    if (!r && !g_run.empty()) r = &g_run.back();
    if (!r) return;
    if (r->paused) { thaw(*r); InvalidateRect(wnd, 0, FALSE); return; }
    r->wnd = gameWindow(*r); if (r->wnd && GetForegroundWindow() == wnd) { SetForegroundWindow(r->wnd); Sleep(250); }
    Asked a; if (looking()) a = askProbe(*r); Image f = grab(r->wnd, a.held); if (f.empty()) { release(a); say("Couldn't see the game's window"); return; }
    Str rid = r->id; HWND gw = r->wnd; HMONITOR mon = MonitorFromWindow(gw, MONITOR_DEFAULTTONEAREST);
    freeze(*r); release(a); if (!r->paused) { say("Windows wouldn't let the launcher pause this one"); }
    std::shared_ptr<Look> look; if (looking()) {
      look = std::make_shared<Look>(); look->src = wantSource(r->folder, r->id); look->fw = f.w; look->fh = f.h; if (a.held) look->cap.load(lookFile()); DeleteFileW(lookFile().c_str());
      if (!look->cap.ok) look->why = a.pid ? "The game drew no frame while the launcher was waiting, so there's no list of what it drew." : "This game doesn't draw in a way the launcher can follow."; else if (look->cap.j["images"].a.empty()) look->why = "This game paints its whole picture itself and hands over the finished frame.";
      auto pids = jobPids(r->job); DWORD pid = a.pid ? a.pid : pids.empty() ? 0 : pids.back(); look->hasMem = pid && look->mem.open(pid); }
    g_note.onClose = [this, rid, gw] { if (auto* q = running(rid)) thaw(*q); if (IsWindow(gw)) SetForegroundWindow(gw); InvalidateRect(wnd, 0, FALSE); };
    g_note.show(rid, r->folder, r->title, f, mon, look); InvalidateRect(wnd, 0, FALSE);
  }
  void tick() {        // has a game been closed?
    for (size_t i = 0; i < g_run.size(); i++) if (!g_run[i].paused && jobPids(g_run[i].job).empty()) { CloseHandle(g_run[i].job); g_run.erase(g_run.begin() + i--); hotkey(); InvalidateRect(wnd, 0, FALSE); }
    if (g_run.empty()) KillTimer(wnd, 1);
  }
  void click(Hit h) {
    auto g = find_(sel);
    switch (h.id) {
    case H_TAB: tab = h.arg; scroll = 0; break;
    case H_ROW: if (h.arg < (int)rows.size()) { sel = rows[h.arg].id; view = V_GAMES; detail = 0; g_set.set("last", sel); } break;
    case H_PLAY: play(sel); break;
    case H_FREEZE: toggle(sel); break;
    case H_NOTE: if (g) { g_note.close(); g_note.onClose = nullptr; g_note.show(g->id, g->folder, g->title, Image(), 0, nullptr, MEMO); } break;      // an idea; what's wrong in a running game goes through Pause and pick
    case H_FAV: if (h.arg < (int)rows.size()) star(rows[h.arg].id); break;
    case H_IDEA: if (!openIdeas.erase(h.arg)) openIdeas.insert(h.arg); break;
    case H_FOLDER: ShellExecuteW(0, L"open", dirOf(gameFile(sel)).c_str(), 0, 0, SW_SHOWNORMAL); break;
    case H_REMOVE: if (g) { DeleteFileW(gameFile(sel).c_str()); DeleteFileW((dirOf(gameFile(sel)) + L"\\vulkan-1.dll").c_str()); Str s = localSha(sel); { Lock l(g_cat.m); g->have = s; g->error.clear(); } say(s.empty() ? "Removed. Its saves are still in the folder" : "It's still in use, so it wasn't removed"); } break;
    case H_HIDE: if (g) hide(sel); break;
    case H_VIEW: view = h.arg; if (view == V_NOTES) notes = listNotes(); if (view == V_SETTINGS) { filling = true; SetWindowTextW(eName, wide(g_set.get("name")).c_str()); filling = false; } break;
    case H_ALL: { std::vector<std::shared_ptr<Game>> t; { Lock l(g_cat.m); for (auto& x : g_cat.games) if ((!x->installed() || x->stale()) && !x->job && !hidden(x->id)) t.push_back(x); } for (auto& x : t) enqueue(x, false); break; }
    case H_CHECK: { { Lock l(g_pics.m); std::set<Str> k; for (auto& a : g_pics.asked) if (g_pics.have.count(a)) k.insert(a); g_pics.asked = k; } check(true); break; }
    case H_HOTKEY: { int i = 0; while (hotkeyName() != HOTKEYS[i]) i++; g_set.set("hotkey", HOTKEYS[(i + 1) % 4]); hotkey(); break; }
    case H_LOOK: g_set.set("look_inside", looking() ? "0" : "1"); break;
    case H_AUTO: g_set.set("auto_update", g_set.get("auto_update", "1") == "1" ? "0" : "1"); break;
    case H_ADDHOOK: { Str t = trim(editText(eHook)); if (isHook(t)) t = "*=" + t; if (importHooks(t)) { SetWindowTextW(eHook, L""); say("Linked"); sendWaiting(true); } else say("That isn't a Discord webhook link"); break; }
    case H_CLEARHOOKS: { { Lock l(g_set.m); for (auto i = g_set.v.begin(); i != g_set.v.end();) if (startsWith(i->first, "hook.") || startsWith(i->first, "chan.") || startsWith(i->first, "name.") || i->first == "directory") i = g_set.v.erase(i); else ++i; } g_set.save(); say("Discord links removed"); break; }
    case H_SENDALL: say("Sending"); sendWaiting(false); break;
    case H_NOTEDIR: ShellExecuteW(0, L"open", notes[h.arg].dir.c_str(), 0, 0, SW_SHOWNORMAL); break;
    case H_NOTEDEL: {      // to the recycle bin, so a slip can be undone
      WStr p = notes[h.arg].dir + WStr(2, L'\0'); SHFILEOPSTRUCTW o = {}; o.hwnd = wnd; o.wFunc = FO_DELETE; o.pFrom = p.c_str(); o.fFlags = FOF_ALLOWUNDO | FOF_NOCONFIRMATION | FOF_SILENT; SHFileOperationW(&o); g_notesRev++; notes = listNotes(); break; }
    }
    InvalidateRect(wnd, 0, FALSE);
  }

  static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l);
  LRESULT handle(HWND h, UINT m, WPARAM w, LPARAM l) {
    POINT p = {GET_X_LPARAM(l), GET_Y_LPARAM(l)};
    switch (m) {
    case WM_CREATE: {
      wnd = g_main = h; UINT(WINAPI* dpi)(HWND) = (UINT(WINAPI*)(HWND))(void*)GetProcAddress(GetModuleHandleW(L"user32.dll"), "GetDpiForWindow"); u.wnd = h; u.setDpi(dpi ? dpi(h) : 96); dark = CreateSolidBrush(cref(col::card));
      eFind = makeEdit(h, WS_VISIBLE | ES_AUTOHSCROLL, 1, L"Find a game"); eName = makeEdit(h, ES_AUTOHSCROLL, 2, 0); eHook = makeEdit(h, ES_AUTOHSCROLL, 3, L"https://discord.com/api/webhooks/..."); SendMessageW(eHook, EM_SETLIMITTEXT, 1000, 0);
      SetTimer(h, 3, 60000, 0); return 0; }
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: { PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps); paint(dc); EndPaint(h, &ps); return 0; }
    case WM_SIZE: InvalidateRect(h, 0, FALSE); return 0;
    case WM_GETMINMAXINFO: ((MINMAXINFO*)l)->ptMinTrackSize = {u.px(960), u.px(560)}; return 0;
    case WM_DPICHANGED: { u.setDpi(HIWORD(w)); RECT* r = (RECT*)l; SetWindowPos(h, 0, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER); return 0; }
    case WM_CTLCOLOREDIT: SetTextColor((HDC)w, cref(col::text)); SetBkColor((HDC)w, cref(col::card)); return (LRESULT)dark;
    case WM_COMMAND: if (HIWORD(w) == EN_CHANGE && !filling) { if (LOWORD(w) == 1) { find = trim(editText(eFind)); scroll = 0; InvalidateRect(h, 0, FALSE); } if (LOWORD(w) == 2) g_set.set("name", trim(editText(eName))); } return 0;
    case WM_SETCURSOR: if (LOWORD(l) == HTCLIENT && (HWND)w == h) { POINT c; GetCursorPos(&c); ScreenToClient(h, &c); SetCursor(LoadCursorW(0, (LPCWSTR)(u.at(c).id ? IDC_HAND : IDC_ARROW))); return TRUE; } break;
    case WM_MOUSEMOVE: { Hit a = u.at(u.mouse), b = u.at(p); u.mouse = p; if (a.id != b.id || a.arg != b.arg) InvalidateRect(h, 0, FALSE); return 0; }
    case WM_LBUTTONDOWN: SetFocus(h); u.down = u.at(p); return 0;
    case WM_LBUTTONUP: { Hit x = u.at(p); if (x.id && x.id == u.down.id && x.arg == u.down.arg) click(x); u.down.id = 0; return 0; }
    case WM_LBUTTONDBLCLK: { Hit x = u.at(p); if (x.id == H_ROW) { click(x); if (!running(sel)) play(sel); } else u.down = x; return 0; }
    case WM_RBUTTONUP: { Hit x = u.at(p); if (x.id != H_ROW || x.arg >= (int)rows.size()) return 0;
      Str id = rows[x.arg].id; HMENU menu = CreatePopupMenu(); AppendMenuW(menu, MF_STRING, 2, fav(id) ? L"Remove from favorites" : L"Add to favorites"); AppendMenuW(menu, MF_STRING, 1, hidden(id) ? L"Show in list" : L"Hide"); ClientToScreen(h, &p);
      int did = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON, p.x, p.y, 0, h, 0); if (did == 1) hide(id); if (did == 2) star(id); DestroyMenu(menu); return 0; }
    case WM_MOUSEWHEEL: { int d = GET_WHEEL_DELTA_WPARAM(w); ScreenToClient(h, &p); if (p.x < list.right) scroll -= d * u.px(54) * 2 / 120; else if (view == V_GAMES) detail = max(0, min(detailMax, detail - d * u.px(80) / 120)); else if (view == V_NOTES) notesScroll -= d > 0 ? 1 : -1; u.mouse = p; InvalidateRect(h, 0, FALSE); return 0; }
    case WM_HOTKEY: toggle(""); return 0;
    case WM_TIMER: if (w == 1) tick(); else if (w == 2) { KillTimer(h, 2); InvalidateRect(h, 0, FALSE); if (g_note.open()) InvalidateRect(g_note.wnd, 0, FALSE); } else if (w == 3) { bool due; { Lock l2(g_cat.m); due = GetTickCount64() - g_cat.lastCheck > 600000; } if (due) { check(); sendWaiting(true); } } return 0;
    case WM_APP_REFRESH: { if (sel.empty() || !find_(sel)) { Str last = g_set.get("last"); if (find_(last)) sel = last; else { Lock k(g_cat.m); if (!g_cat.games.empty()) sel = g_cat.games[0]->id; } } if (view == V_NOTES) notes = listNotes(); InvalidateRect(h, 0, FALSE); if (g_note.open()) InvalidateRect(g_note.wnd, 0, FALSE); return 0; }
    case WM_APP_READY: { Str* s = (Str*)l; start(*s); delete s; return 0; }
    case WM_APP_TOAST: { Str* s = (Str*)l; say(*s); delete s; return 0; }
    case WM_APP_RESTART:     // the new exe is in place; swap to it only when nothing would be lost
      if (!g_run.empty() || g_note.open()) say("The launcher updated itself. The new one starts next time you open it");
      else { bool busy = false; { Lock k(g_cat.m); for (auto& g : g_cat.games) busy |= g->job != 0; } if (!busy) { ShellExecuteW(0, L"open", exePath0.c_str(), L"--updated", 0, SW_SHOWNORMAL); DestroyWindow(h); } else say("The launcher updated itself. The new one starts next time you open it"); } return 0;
    case WM_CLOSE: DestroyWindow(h); return 0;
    case WM_DESTROY: { WINDOWPLACEMENT wp = {}; wp.length = sizeof wp; GetWindowPlacement(h, &wp); RECT r = wp.rcNormalPosition; g_set.set("window", std::to_string(r.left) + " " + std::to_string(r.top) + " " + std::to_string(r.right - r.left) + " " + std::to_string(r.bottom - r.top)); thawAll(); PostQuitMessage(0); return 0; }
    }
    return DefWindowProcW(h, m, w, l);
  }
  WStr exePath0;
  // For the self-test: draws the window into a file without ever showing it, to look at the layout.
  void snap(const Str& name) {
    RECT c; GetClientRect(wnd, &c); HDC s = GetDC(wnd), d = CreateCompatibleDC(s); HBITMAP b = CreateCompatibleBitmap(s, c.right, c.bottom); HGDIOBJ was = SelectObject(d, b);
    paint(d); SelectObject(d, was); { Gdiplus::Bitmap p(b, (HPALETTE)0); writeFile(homePath(name), encode(p, false)); } DeleteObject(b); DeleteDC(d); ReleaseDC(wnd, s);
  }
} g_app;
LRESULT CALLBACK App::proc(HWND h, UINT m, WPARAM w, LPARAM l) { return g_app.handle(h, m, w, l); }

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, LPWSTR, int) {
  int argc; LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc); std::vector<Str> arg; for (int i = 1; i < argc; i++) arg.push_back(utf8(argv[i]));
  if (arg.size() == 3 && arg[0] == "--stamp") return stampExe(arg[1], arg[2]);
  typedef BOOL(WINAPI * SetDpi)(HANDLE); SetDpi setDpi = (SetDpi)(void*)GetProcAddress(GetModuleHandleW(L"user32.dll"), "SetProcessDpiAwarenessContext");
  if (setDpi) setDpi((HANDLE)-4);     // sharp on every monitor
  CoInitializeEx(0, COINIT_APARTMENTTHREADED); if ((arg.empty() || arg[0] != "--selftest") && install()) return 0;
  initHome(); g_set.load(); srand(GetTickCount());
  Gdiplus::GdiplusStartupInput gi; ULONG_PTR tok; Gdiplus::GdiplusStartup(&tok, &gi, 0);
  if (!arg.empty() && arg[0] == "--selftest") {
    int bad = selfTest(); WNDCLASSW t = {}; t.lpfnWndProc = App::proc; t.hInstance = inst; t.lpszClassName = L"SweatshopTest"; RegisterClassW(&t);
    CreateWindowExW(0, t.lpszClassName, L"", WS_OVERLAPPEDWINDOW, 0, 0, 960, 560, 0, 0, inst, 0); g_app.sel = g_cat.games[0]->id; g_cat.status = "";
    g_app.say(checkAnswer(true, "", 0, 0, false)); g_app.snap("idle.png"); g_toast.clear();
    // the real list from the memo channel when it's there, with one idea open and a note of your own
    Str ideas; if (readFile(L"..\\memo\\IDEAS.md", ideas)) {
      setIdeas(ideas); g_cat.games[0]->folder = "netscape-navigation"; g_cat.games[1]->folder = "huntergather"; g_cat.games[1]->have = "old"; for (int i : {1, 2}) g_set.set("fav." + g_cat.games[i]->id, "1"); g_set.set("hide." + g_cat.games[3]->id, "1");
      Note own; own.folder = "netscape-navigation"; own.to = MEMO; own.text = "Idea for **x**\nA made-up idea from the self-test"; g_app.mine = {own}; g_app.mineRev = g_notesRev; g_app.openIdeas = {3};
      SetWindowPos(g_app.wnd, 0, 0, 0, 1240, 800, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE); g_app.detail = 330; g_app.snap("ideas.png"); g_app.tab = T_FAV; g_app.sel = g_cat.games[1]->id; g_app.detail = 0; g_app.snap("favorites.png"); g_app.tab = T_ALL;
      for (int i : {1, 2}) g_set.set("fav." + g_cat.games[i]->id, ""); g_set.set("hide." + g_cat.games[3]->id, ""); } g_cat.checking = true; g_cat.status = "Checking for updates"; g_app.view = V_SETTINGS; g_app.snap("checking.png"); return bad;
  }
  bool updated = !arg.empty() && arg[0] == "--updated"; g_noSelfUpdate = !arg.empty() && arg[0] == "--no-update";
  HANDLE one = CreateMutexW(0, TRUE, L"sweatshop_launcher"); 
  if (GetLastError() == ERROR_ALREADY_EXISTS) {
    if (updated) WaitForSingleObject(one, 10000);
    else { HWND w = FindWindowW(L"SweatshopLauncher", 0); if (w) { if (IsIconic(w)) ShowWindow(w, SW_RESTORE); SetForegroundWindow(w); } return 0; }
  }
  SetUnhandledExceptionFilter(onCrash);
  g_app.exePath0 = exePath(); DeleteFileW((g_app.exePath0 + L".old").c_str());
  { Str me, hooks; if (readFile(g_app.exePath0, me) && payload(me, &hooks) != me.size()) { Str id = gitSha(hooks.data(), hooks.size()); if (g_set.get("hooks_from") != id) { importHooks(hooks); g_set.set("hooks_from", id); } } }   // once, so links you removed stay removed
  if (g_set.get("name").empty()) { wchar_t n[128] = {}; DWORD c = 128; GetUserNameW(n, &c); g_set.set("name", utf8(n)); }

  WNDCLASSW c = {}; c.style = CS_DBLCLKS; c.lpfnWndProc = App::proc; c.hInstance = inst; c.hIcon = LoadIconW(inst, (LPCWSTR)1); c.hCursor = LoadCursorW(0, (LPCWSTR)IDC_ARROW); c.lpszClassName = L"SweatshopLauncher"; RegisterClassW(&c);
  int x = CW_USEDEFAULT, y = CW_USEDEFAULT, w = 1240, h = 800; RECT r; if (sscanf(g_set.get("window").c_str(), "%d %d %d %d", &x, &y, &w, &h) == 4) { r = {x, y, x + w, y + h}; if (!MonitorFromRect(&r, MONITOR_DEFAULTTONULL)) x = y = CW_USEDEFAULT, w = 1240, h = 800; }
  HWND wnd = CreateWindowExW(0, L"SweatshopLauncher", L"Sweatshop", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, x, y, w, h, 0, 0, inst, 0); ShowWindow(wnd, SW_SHOW);
  startWorkers(); push([] { loadCache(); refresh(); check(); sendWaiting(true); });

  MSG m;
  while (GetMessageW(&m, 0, 0, 0) > 0) {
    if (m.message == WM_KEYDOWN && g_note.open() && (m.hwnd == g_note.wnd || IsChild(g_note.wnd, m.hwnd))) {
      bool ctrl = GetKeyState(VK_CONTROL) < 0; if (m.wParam == VK_ESCAPE) { g_note.close(); continue; } if (m.wParam == VK_RETURN && ctrl) { g_note.save(true); continue; }
      if (m.wParam == 'A' && ctrl) { SendMessageW(m.hwnd, EM_SETSEL, 0, -1); continue; }
      if (m.wParam == VK_DELETE && m.hwnd == g_note.wnd && g_note.sel >= 0) { g_note.drop(g_note.sel); continue; }
    }
    TranslateMessage(&m); DispatchMessageW(&m);
  }
  ReleaseMutex(one);
  ExitProcess(0);        // workers may be mid-download; half-written files are named .part and never used
}
