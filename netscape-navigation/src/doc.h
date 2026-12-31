// doc.h - a web page: text, links, gifs, tables, fields. Lays it out, draws it, and can print its HTML for View Source.
#pragma once
#include "gfx.h"
#include <set>

enum { IN_TEXT, IN_PIC, IN_BR, IN_FIELD, IN_BTN };
struct Inl { int k = IN_TEXT; str s, href; int f = TF_TIMES, px = 16; bool b = false, i = false, u = false, blink = false, pre = false; u32 col = 0; PicP pic; int w = 0, field = -1, border = 0; bool said = false, head = false, fill = false; };   // said: voice.h leaves it alone; head: part of a heading; fill: see Pg::fill
enum { BK_FLOW, BK_HR, BK_TABLE, BK_GAP, BK_MARQ };
struct Blk; struct Cel { std::vector<Blk> b; int w = 0; int bg = -1; };
struct Blk { int k = BK_FLOW, al = 0; std::vector<Inl> in; std::vector<std::vector<Cel>> rows; int w = 0, h = 0, pad = 4, bw = 0; u32 bc = 0x808080; };
struct Doc {
    str url, title, comment; u32 bg = 0xC0C0C0, fg = 0, link = 0x0000EE, vlink = 0x551A8B; PicP tile; int fam = TF_TIMES, px = 16; std::vector<Blk> b; std::vector<str> fields; u64 tune = 0; int margin = 10, popups = 0; u64 seed = 0; bool error = false; int mouse = 0;   // mouse: the pointer this page wants, see sitecur.h
};
typedef std::shared_ptr<Doc> DocP;
static std::map<str, int> g_visited;

// ------------------------------------------------------------------ writing pages
struct Pg {
    DocP d; std::vector<std::vector<Blk>*> st; int f, px, al = 0; bool b = false, i = false, u = false, bl = false; u32 col; str href; bool navDone = false, said = false, hd = false; int paper = -1; std::set<str> once;  // once: remarks this page has made; navDone: the menu of the site is on the page already; paper: what a cell without a color gets in a table with lines (they would show through)
    Pg(DocP q) : d(q), f(q->fam), px(q->px), col(q->fg) { st.push_back(&d->b); }
    std::vector<Blk>& out() { return *st.back(); }
    Blk& flow() { auto& o = out(); if (o.empty() || o.back().k != BK_FLOW || o.back().al != al) { Blk n; n.al = al; o.push_back(n); } return o.back(); }
    Inl& put(Inl n) { n.href = href; n.f = f; n.px = px; n.b = b; n.i = i; n.u = u; n.blink = bl; n.said = said; n.head = hd; n.col = href.empty() ? col : 0xFFFFFFFF; auto& v = flow().in; v.push_back(n); return v.back(); }
    void raw(const str& s) { if (!s.empty()) { Inl n; n.s = s; put(n); } }
    Pg& code(const str& s) { const int of = f, op = px; f = TF_COURIER; px = 14; Inl n; n.s = s; n.pre = true; put(n); f = of; px = op; return *this; }   // one line of a listing: never broken, every space counts
    Pg& fill(const str& pattern, int percent = 100) { Inl n; n.s = pattern; n.fill = true; n.w = percent; put(n); return *this; }   // a typed line, "+|-|+": the middle is repeated until the line is that wide
    Pg& br(int n = 1) { while (n--) { Inl q; q.k = IN_BR; put(q); } return *this; }
    // <b> <i> <u> <big> <small> <blink> <br> <c=RRGGBB> and {address|label}
    Pg& t(const str& s) {
        str cur; auto fl = [&] { raw(cur); cur.clear(); }; std::vector<u32> cs; for (size_t p = 0; p < s.size(); p++) {
            if (s[p] == '<') { size_t e = s.find('>', p); if (e == str::npos) { cur += '<'; continue; } str q = s.substr(p + 1, e - p - 1); bool hit = true; auto is = [&](const char* k) { return q == k; };
                if (!is("b") && !is("/b") && !is("i") && !is("/i") && !is("u") && !is("/u") && !is("big") && !is("/big") && !is("small") && !is("/small") && !is("blink") && !is("/blink") && !is("br") && q.compare(0, 2, "c=") && !is("/c")) hit = false; if (!hit) { cur += '<'; continue; }
                fl(); if (is("br")) br(); else if (is("b")) b = true; else if (is("/b")) b = false; else if (is("i")) i = true; else if (is("/i")) i = false; else if (is("u")) u = true; else if (is("/u")) u = false; else if (is("blink")) bl = true; else if (is("/blink")) bl = false; else if (is("big")) px += 8; else if (is("/big")) px -= 8; else if (is("small")) px -= 3; else if (is("/small")) px += 3; else if (is("/c")) { if (!cs.empty()) { col = cs.back(); cs.pop_back(); } } else { cs.push_back(col); col = (u32)strtoul(q.c_str() + 2, 0, 16); } p = e; continue; }
            if (s[p] == '{') { size_t m = s.find('|', p), e = s.find('}', p); if (m != str::npos && e != str::npos && m < e) { fl(); href = s.substr(p + 1, m - p - 1); raw(s.substr(m + 1, e - m - 1)); href.clear(); p = e; continue; } }
            cur += s[p];
        } fl(); return *this;
    }
    Pg& a(const str& h, const str& s) { href = h; raw(s); href.clear(); return *this; }
    Pg& pic(const PicP& p, const str& h = "", int border = 0) { if (!p) return *this; Inl n; n.k = IN_PIC; n.pic = p; n.border = border; href = h; put(n); href.clear(); return *this; }
    Pg& p() { gap(10); return *this; }
    Pg& gap(int h) { Blk n; n.k = BK_GAP; n.h = h; out().push_back(n); return *this; }
    Pg& hr(int w = 0) { Blk n; n.k = BK_HR; n.w = w; n.h = 12; out().push_back(n); return *this; }
    Pg& center() { al = 1; return *this; } Pg& left() { al = 0; return *this; } Pg& right() { al = 2; return *this; }
    Pg& h(const str& s, int size = 24) { int o = px; bool ob = b, oh = hd; px = size; b = hd = true; t(s); px = o; b = ob; hd = oh; Blk n; n.k = BK_GAP; n.h = 4; out().push_back(n); return *this; }
    Pg& marq(const str& s, u32 c) { Blk n; n.k = BK_MARQ; Inl q; q.s = s; q.f = f; q.px = px; q.b = true; q.col = c; n.in.push_back(q); n.h = px + 8; out().push_back(n); return *this; }
    int field(int w, const str& init = "") { d->fields.push_back(init); Inl n; n.k = IN_FIELD; n.w = w; n.field = (int)d->fields.size() - 1; put(n); return n.field; }
    Pg& btn(const str& label, const str& act) { Inl n; n.k = IN_BTN; n.s = label; href = act; put(n); href.clear(); return *this; }
    // tables: beg(width), then cell(width, color) for every cell and row() between rows, then end()
    Pg& beg(int w, int pad = 4, int bw = 0, u32 bc = 0x808080) { Blk n; n.k = BK_TABLE; n.al = al; n.w = w; n.pad = pad; n.bw = bw; n.bc = bc; n.rows.push_back({}); out().push_back(n); tb.push_back({ &out(), (int)out().size() - 1, al, col, false }); return *this; }
    Pg& row() { auto& q = tb.back(); if (q.open) { st.pop_back(); q.open = false; } (*q.o)[q.i].rows.push_back({}); return *this; }
    Pg& cell(int w = 0, int bg = -1, int align = 0) { auto& q = tb.back(); if (q.open) st.pop_back(); q.open = true; auto& r = (*q.o)[q.i].rows.back(); if (r.empty()) r.reserve(16); Cel c; c.w = w; c.bg = bg < 0 && (*q.o)[q.i].bw ? paper : bg; r.push_back(c); st.push_back(&r.back().b); al = align; return *this; }
    Pg& end() { auto q = tb.back(); if (q.open) st.pop_back(); tb.pop_back(); al = q.al; col = q.col; return *this; }
    struct Tb { std::vector<Blk>* o; int i, al; u32 col; bool open; }; std::vector<Tb> tb;
};

// ------------------------------------------------------------------ layout
enum { DR_TEXT, DR_PIC, DR_FIELD, DR_BTN, DR_HR, DR_RECT, DR_FRAME, DR_MARQ };
struct Dr { int k, x, y, w, h; const Inl* in; str s; u32 c; };
static str fillText(const str& pattern, int n) { const size_t a = pattern.find('|'), b = pattern.rfind('|'); str o = pattern.substr(0, a); while (n-- > 0) o += pattern.substr(a + 1, b - a - 1); return o + pattern.substr(b + 1); }
static str fillWidth(const str& pattern, Face& F, int w) {
    const int one = textW(F, fillText(pattern, 1)), nine = textW(F, fillText(pattern, 9));
    int n = std::max(1, 1 + (w - one) * 8 / std::max(1, nine - one)); while (n > 0 && textW(F, fillText(pattern, n)) > w) n--;
    return fillText(pattern, n);
}
static int layFlow(const Blk& b, int x, int y, int w, std::vector<Dr>& out) {
    struct It { Dr d; int asc, desc, sp; }; std::vector<It> ln; int lw = 0, y0 = y; bool any_ = false;
    auto flush = [&](int blank) { if (ln.empty()) { y += blank; return; } int asc = 0, desc = 0; for (auto& i : ln) { asc = std::max(asc, i.asc); desc = std::max(desc, i.desc); } int X = x + (b.al == 1 ? std::max(0, (w - lw) / 2) : b.al == 2 ? std::max(0, w - lw) : 0); bool first = true;
        for (auto& i : ln) { if (!first) X += i.sp; Dr d = i.d; d.x = X; d.y = y + asc - i.asc; X += d.w; if (d.k == DR_TEXT && !first && !out.empty() && out.back().k == DR_TEXT && out.back().in == d.in && out.back().y == d.y) { out.back().s += str(i.sp ? " " : "") + d.s; out.back().w = d.x + d.w - out.back().x; } else out.push_back(d); first = false; } y += asc + desc + 2; ln.clear(); lw = 0; };
    bool space = false; for (auto& n : b.in) {
        Face& F = face(n.f, n.px, n.b, n.i); int sw = F.g[' '].adv;
        if (n.k == IN_BR) { flush(F.h); space = false; continue; }
        auto add = [&](Dr d, int asc, int desc, int sp) { if (!ln.empty() && lw + sp + d.w > w) { flush(0); sp = 0; } if (ln.empty()) sp = 0; lw += sp + d.w; ln.push_back({ d, asc, desc, sp }); any_ = true; };
        if (n.k == IN_PIC) { const int e = n.border * 2, low = smKind(n.pic->r[R_KIND]) || (icKind(n.pic->r[R_KIND]) && n.pic->h <= 16) ? 3 : 0; add({ DR_PIC, 0, 0, n.pic->w + e, n.pic->h + e, &n, "", 0 }, n.pic->h + e - low, low, space ? sw : 0); /* smileys sit in the line like a letter */ space = false; continue; }
        if (n.k == IN_FIELD) { add({ DR_FIELD, 0, 0, n.w, 22, &n, "", 0 }, 16, 6, space ? sw : 0); space = false; continue; }
        if (n.k == IN_BTN) { add({ DR_BTN, 0, 0, textW(UI(), n.s) + 20, 22, &n, "", 0 }, 16, 6, space ? sw : 4); space = false; continue; }
        if (n.fill) { const str s = fillWidth(n.s, F, w * n.w / 100); add({ DR_TEXT, 0, 0, textW(F, s), F.h, &n, s, 0 }, F.asc, F.h - F.asc, 0); space = false; continue; }
        if (n.pre) { add({ DR_TEXT, 0, 0, textW(F, n.s), F.h, &n, n.s, 0 }, F.asc, F.h - F.asc, 0); space = false; continue; }
        size_t p = 0; const str& s = n.s; while (p < s.size()) { if (s[p] == ' ') { space = true; p++; continue; } size_t e = s.find(' ', p); if (e == str::npos) e = s.size(); str wd = s.substr(p, e - p); p = e;
            while (textW(F, wd) > w && wd.size() > 4) { size_t k = wd.size() - 1; while (k > 1 && textW(F, wd.substr(0, k)) > w) k--; add({ DR_TEXT, 0, 0, textW(F, wd.substr(0, k)), F.h, &n, wd.substr(0, k), 0 }, F.asc, F.h - F.asc, space ? sw : 0); wd = wd.substr(k); space = false; }
            add({ DR_TEXT, 0, 0, textW(F, wd), F.h, &n, wd, 0 }, F.asc, F.h - F.asc, space ? sw : 0); space = false; }
    } flush(0); return y - y0;
}
static int layBlocks(const std::vector<Blk>& v, int x, int y, int w, std::vector<Dr>& out) {
    int y0 = y; for (auto& b : v) switch (b.k) {
    case BK_FLOW: y += layFlow(b, x, y, w, out); break; case BK_GAP: y += b.h; break; case BK_MARQ: out.push_back({ DR_MARQ, x, y, w, b.h, &b.in[0], "", 0 }); y += b.h; break;
    case BK_HR: { int q = b.w ? std::min(b.w, w) : w; out.push_back({ DR_HR, x + (w - q) / 2, y + 5, q, 2, nullptr, "", 0 }); y += b.h; break; }
    case BK_TABLE: { int tw = b.w > 0 ? std::min(b.w, w) : b.w < 0 ? w * -b.w / 100 : w, tx = x + (b.al == 1 ? (w - tw) / 2 : b.al == 2 ? w - tw : 0); size_t fr = out.size(); if (b.bw) out.push_back({ DR_FRAME, tx, y, tw, 0, nullptr, "", b.bc }); y += b.bw;
        for (auto& r : b.rows) { if (r.empty()) continue; int fix = 0, nf = 0, n = (int)r.size(), in = tw - b.bw * (n + 1); for (auto& c : r) { if (c.w > 0) fix += c.w; else if (c.w < 0) fix += in * -c.w / 100; else nf++; } int sh = nf ? std::max(10, (in - fix) / nf) : 0, cx = tx + b.bw, hh = 0; std::vector<size_t> bg; int left_ = in; int idx = 0;
            for (auto& c : r) { int cw = c.w > 0 ? c.w : c.w < 0 ? in * -c.w / 100 : sh; if (++idx == n) cw = left_; left_ -= cw; bg.push_back(out.size()); if (c.bg >= 0) out.push_back({ DR_RECT, cx, y, cw, 0, nullptr, "", (u32)c.bg }); int q = layBlocks(c.b, cx + b.pad, y + b.pad, cw - 2 * b.pad, out) + 2 * b.pad; hh = std::max(hh, q); cx += cw + b.bw; }
            for (size_t i = 0; i < r.size(); i++) if (r[i].bg >= 0) out[bg[i]].h = hh; y += hh + b.bw; }
        if (b.bw) out[fr].h = y - out[fr].y; break; }
    } return y - y0;
}

// ------------------------------------------------------------------ looking at a page
struct Inp { int mx = -1, my = -1, wheel = 0; bool down = false, press = false, rel = false, rpress = false, dbl = false; std::vector<int> keys; str ch; bool ctrl = false; };
static Inp IN_; static void* g_drag = nullptr; static int g_dragOff = 0; static int g_cursor = 0;   // cursor: 0 arrow, 1 hand, 2 text, 3 wait
static bool hot(Box b) { return meet(b, SF->c).in(IN_.mx, IN_.my); }
static bool button(int x, int y, int w, int h, const str& s, bool on = true, bool held = false) { Box b = { x, y, w, h }; bool ov = on && hot(b), dn = held || (ov && IN_.down); bevel(x, y, w, h, held); if (dn && !held) { lineB(x, y, w, h, U_DK); lineB(x + 1, y + 1, w - 2, h - 2, U_LO); } if (held) ditherB(x + 2, y + 2, w - 4, h - 4, U_HI); int o = dn ? 1 : 0; Face& F = UI(); str q = fitText(F, s, w - 4); int tx = x + (w - textW(F, q)) / 2 + o, ty = y + (h - 12) / 2 + o; if (!on) { ut(tx + 1, ty + 1, q, U_HI); ut(tx, ty, q, U_LO); } else ut(tx, ty, q); return ov && IN_.press; }
static bool typeIn(str& s, size_t cap = 200) { bool ch = false; for (char c : IN_.ch) { if (c == 8) { if (!s.empty()) { s.pop_back(); ch = true; } } else if (c >= 32 && c < 127 && s.size() < cap) { s += c; ch = true; } } IN_.ch.clear(); return ch; }
static bool keyHit(int k) { for (size_t i = 0; i < IN_.keys.size(); i++) if (IN_.keys[i] == k) { IN_.keys.erase(IN_.keys.begin() + i); return true; } return false; }
static void fieldBox(int x, int y, int w, int h, const str& s, bool focus, double now, u32 bg = U_PAPER) { bevel(x, y, w, h, true, bg); ClipTo c({ x + 3, y + 2, w - 6, h - 4 }); Face& F = UI(); int tw = textW(F, s), ox = std::max(0, tw + 4 - (w - 10)); ut(x + 5 - ox, y + (h - 12) / 2, s); if (focus && fmod(now, 1000) < 500) fillB(x + 5 - ox + tw, y + (h - 14) / 2, 1, 14, U_INK); }
static void scrollbar(Box a, int total, int& sc, void* id) {   // a: the strip it lives in, 16 wide; the view is as tall as the strip
    int view = a.h, mx = std::max(0, total - view); fillB(a.x, a.y, a.w, a.h, U_HI); ditherB(a.x, a.y, a.w, a.h, U_FACE); int b = 16; if (button(a.x, a.y, 16, b, "")) sc -= 60; if (button(a.x, a.y + a.h - b, 16, b, "")) sc += 60; for (int i = 0; i < 4; i++) { fillB(a.x + 7 - i, a.y + 6 + i, 2 + 2 * i, 1, U_INK); fillB(a.x + 7 - i, a.y + a.h - 7 - i, 2 + 2 * i, 1, U_INK); }
    int tr = a.h - 2 * b; if (mx > 0 && tr > 30) { int th = std::max(20, (int)((long long)tr * view / total)), ty = a.y + b + (int)((long long)(tr - th) * clampv(sc, 0, mx) / mx); Box t = { a.x, ty, 16, th }; if (IN_.press && hot(t)) { g_drag = id; g_dragOff = IN_.my - ty; } else if (IN_.press && hot({ a.x, a.y + b, 16, tr })) sc += IN_.my < ty ? -view + 30 : view - 30; if (g_drag == id) sc = (int)((long long)(IN_.my - g_dragOff - a.y - b) * mx / std::max(1, tr - th)); bevel(t.x, t.y, t.w, t.h, false); }
    sc = clampv(sc, 0, mx);
}
struct View {
    DocP d; std::vector<Dr> dr; int lw = -1, H = 0, sc = 0, focus = -1; str hover; std::map<const Pic*, float> got; PicP ctx;
    float need = 0, have = 0; bool loading = false; std::vector<PicP> pics;
    void set(DocP q) { d = q; lw = -1; sc = 0; focus = -1; got.clear(); pics.clear(); loading = true; dr.clear(); }
    void layout(int w) { if (w == lw || !d) return; bool first = lw < 0; lw = w; dr.clear(); H = layBlocks(d->b, d->margin, d->margin, w - 2 * d->margin, dr) + 2 * d->margin; if (first) { std::vector<std::pair<int, PicP>> o; for (auto& q : dr) if (q.k == DR_PIC) o.push_back({ q.y, q.in->pic }); std::stable_sort(o.begin(), o.end(), [](auto& a, auto& b) { return a.first < b.first; }); if (d->tile) pics.push_back(d->tile); for (auto& q : o) if (std::find(pics.begin(), pics.end(), q.second) == pics.end()) pics.push_back(q.second); POOL.hurry(pics); } }
    // pictures come in a few at a time, at the speed of the line
    void download(float bytes) {
        need = have = 0; loading = false; int act = 0; float share = bytes / 4; for (auto& p : pics) { auto g = POOL.ready(p); float n = g ? (float)g->file.size() + 200 : 6000, & h = got[p.get()]; if (h < n) { loading = true; if (g && act < 4) h = std::min(n, h + share); act++; } need += n; have += std::min(h, n); }
    }
    void stop() { for (auto& p : pics) { auto g = POOL.ready(p); if (g) got[p.get()] = 1e9f; } }
    // draws into c and returns the address that was clicked
    str run(Box c, bool active, double now, bool instant = false) {
        ClipTo cl(c); str go; hover.clear(); if (!d) { fillB(c.x, c.y, c.w, c.h, 0xC0C0C0); return go; } int w = c.w - 16; layout(w); Box body = { c.x, c.y, w, c.h };
        bool ov = hot(body); if (ov || hot({ c.x + w, c.y, 16, c.h })) { sc -= IN_.wheel * 60; } if (active && focus < 0) { if (keyHit(VK_DOWN)) sc += 40; if (keyHit(VK_UP)) sc -= 40; if (keyHit(VK_NEXT)) sc += c.h - 40; if (keyHit(VK_PRIOR)) sc -= c.h - 40; if (keyHit(VK_HOME)) sc = 0; if (keyHit(VK_END)) sc = H; }
        scrollbar({ c.x + w, c.y, 16, c.h }, H, sc, this); if (ov && IN_.press) focus = -1; ctx = nullptr;
        ClipTo c2(body); fillB(c.x, c.y, w, c.h, d->bg); auto shown = [&](const PicP& p, const Gif& g) { return instant ? 1.f : sat(got[p.get()] / ((float)g.file.size() + 200)); };
        if (d->tile) if (auto g = POOL.ready(d->tile)) if (shown(d->tile, *g) >= 1) tileGif(*g, frameOf(*g, now), body, 0, sc);
        for (auto& q : dr) {
            int x = c.x + q.x, y = c.y + q.y - sc; if (q.k != DR_RECT && q.k != DR_FRAME && (y > c.y + c.h || y + q.h < c.y)) continue; const Inl* n = q.in; bool link = n && !n->href.empty(), over = ov && (link || q.k == DR_FIELD || q.k == DR_PIC) && hot({ x, y, q.w, q.h }); u32 col = n ? n->col : 0; if (link && col == 0xFFFFFFFF) col = g_visited.count(n->href) ? d->vlink : d->link; if (over && link) { hover = n->href; g_cursor = 1; if (IN_.press) go = n->href; }
            switch (q.k) {
            case DR_TEXT: if (n->blink && fmod(now, 1000) > 650) break; { Face& F = face(n->f, n->px, n->b, n->i); text(F, x, y, q.s, col); if (link || n->u) fillB(x, y + F.asc + 1, q.w, n->px > 24 ? 2 : 1, col); } break;
            case DR_PIC: { auto g = POOL.ready(n->pic); int e = n->border; if (over && IN_.rpress) ctx = n->pic; float k = g ? shown(n->pic, *g) : 0; if (link && e) for (int i = 0; i < e; i++) lineB(x + i, y + i, q.w - 2 * i, q.h - 2 * i, col); if (k <= 0) { lineB(x + e, y + e, q.w - 2 * e, q.h - 2 * e, 0x808080); if (q.w > 24 && q.h > 20) { fillB(x + e + 4, y + e + 4, 12, 12, 0xFFFFFF); fillB(x + e + 6, y + e + 6, 4, 4, 0xE03030); fillB(x + e + 10, y + e + 10, 4, 4, 0x3060D0); lineB(x + e + 4, y + e + 4, 12, 12, 0x808080); } } else blit(*g, k >= 1 ? frameOf(*g, now) : 0, x + e, y + e, k >= 1 ? 1 << 20 : (int)(k * g->h)); break; }
            case DR_FIELD: if (over) { g_cursor = 2; if (IN_.press) focus = n->field; } if (active && focus == n->field) { typeIn(d->fields[n->field]); } fieldBox(x, y, q.w, q.h, d->fields[n->field], active && focus == n->field, now); break;
            case DR_BTN: if (button(x, y, q.w, q.h, n->s) && ov) go = n->href; if (active && focus >= 0 && keyHit(VK_RETURN)) go = n->href; break;
            case DR_HR: { float l = lumu(d->bg); fillB(x, y, q.w, 1, mixu(d->bg, l > .3f ? 0 : 0xFFFFFF, .45f)); fillB(x, y + 1, q.w, 1, mixu(d->bg, 0xFFFFFF, l > .3f ? .7f : .2f)); break; }
            case DR_RECT: fillB(x, y, q.w, q.h, q.c); break; case DR_FRAME: fillB(x, y, q.w, q.h, q.c); break;   // the cells go on top, so this is what shows between them
            case DR_MARQ: { Face& F = face(n->f, n->px, n->b); int tw = textW(F, n->s) + q.w, o = (int)fmod(now * .08, tw); ClipTo c3({ x, y, q.w, q.h }); text(F, x + q.w - o, y + 3, n->s, n->col); break; }
            }
        } return go;
    }
};
static str esc(str s) { return swapAll(swapAll(s, "&", "&amp;"), "<", "&lt;"); }
static void srcBlocks(const std::vector<Blk>& v, const Doc& d, str& o, int in) {
    str pad(in * 2, ' '); char c[32]; for (auto& b : v) {
        if (b.k == BK_HR) { o += pad + "<HR>\n"; continue; } if (b.k == BK_GAP) { o += pad + "<P>\n"; continue; } if (b.k == BK_MARQ) { o += pad + "<MARQUEE>" + esc(b.in[0].s) + "</MARQUEE>\n"; continue; }
        if (b.k == BK_TABLE) { o += pad + "<TABLE WIDTH=\"" + (b.w > 0 ? num(b.w) : num(b.w ? -b.w : 100) + "%") + "\" CELLPADDING=\"" + num(b.pad) + "\">\n"; for (auto& r : b.rows) { o += pad + " <TR>\n"; for (auto& q : r) { snprintf(c, 32, " BGCOLOR=\"#%06X\"", q.bg & 0xFFFFFF); o += pad + "  <TD" + (q.bg >= 0 ? c : "") + ">\n"; srcBlocks(q.b, d, o, in + 2); o += pad + "  </TD>\n"; } o += pad + " </TR>\n"; } o += pad + "</TABLE>\n"; continue; }
        if (b.al == 1) o += pad + "<CENTER>\n"; o += pad; for (auto& n : b.in) { if (n.k == IN_BR) { o += "<BR>\n" + pad; continue; } if (!n.href.empty()) o += "<A HREF=\"" + n.href + "\">"; if (n.k == IN_PIC) o += "<IMG SRC=\"" + lower(swapAll(KD_NAMES[n.pic->r[R_KIND]], " ", "_")) + num(n.pic->r[R_SEED] % 1000) + extOf(n.pic->r) + "\" WIDTH=" + num(n.pic->w) + " HEIGHT=" + num(n.pic->h) + ">"; else if (n.k == IN_FIELD) o += "<INPUT TYPE=\"text\">"; else if (n.k == IN_BTN) o += "<INPUT TYPE=\"submit\" VALUE=\"" + n.s + "\">"; else o += str(n.b ? "<B>" : "") + (n.blink ? "<BLINK>" : "") + esc(n.fill ? fillText(n.s, 14) : n.s) + (n.blink ? "</BLINK>" : "") + (n.b ? "</B>" : ""); if (!n.href.empty()) o += "</A>"; } o += "\n"; if (b.al == 1) o += pad + "</CENTER>\n";
    }
}
static str htmlOf(const Doc& d) { char c[160]; snprintf(c, 160, "<BODY BGCOLOR=\"#%06X\" TEXT=\"#%06X\" LINK=\"#%06X\" VLINK=\"#%06X\"%s>\n", d.bg, d.fg, d.link, d.vlink, d.tile ? " BACKGROUND=\"bg.gif\"" : ""); str o = "<HTML>\n<HEAD>\n<TITLE>" + esc(d.title) + "</TITLE>\n<META NAME=\"GENERATOR\" CONTENT=\"Notepad and tears\">\n</HEAD>\n" + c; if (!d.comment.empty()) o += "<!-- " + d.comment + " -->\n"; if (d.tune) o += "<BGSOUND SRC=\"music.mid\" LOOP=\"INFINITE\">\n"; srcBlocks(d.b, d, o, 0); return o + "</BODY>\n</HTML>\n"; }
