#pragma once
// Small widget kit and the modal dialogs (message box, file open/save, colour editor, options, help).
// All custom drawn; nothing native, so it looks and works the same everywhere.
#include "state.h"

struct MouseUI { int x = 0, y = 0; bool down[3] = { false, false, false }; int pressX = -1, pressY = -1; };
static MouseUI g_m;   // UI (logical) coordinates
static bool hovering(const IRect& r) { return r.has(g_m.x, g_m.y); }
static bool pressedIn(const IRect& r) { return g_m.down[0] && r.has(g_m.pressX, g_m.pressY) && r.has(g_m.x, g_m.y); }
static bool clickedIn(const IRect& r, int x, int y) { return r.has(g_m.pressX, g_m.pressY) && r.has(x, y); }

static void drawButton(const IRect& r, const std::string& label, bool enabled = true, bool isDefault = false, bool latched = false) {
    uiRec(r, label, 'b', latched);
    bool down = latched || (enabled && pressedIn(r));
    fillRect(r.x0, r.y0, r.w(), r.h(), C_FACE);
    if (isDefault) { rectOutline(r.x0, r.y0, r.w(), r.h(), C_DARK); }
    IRect b = isDefault ? mkRect(r.x0 + 1, r.y0 + 1, r.w() - 2, r.h() - 2) : r;
    if (down) bevelPressed(b.x0, b.y0, b.w(), b.h());
    else bevelRaised(b.x0, b.y0, b.w(), b.h());
    int o = down ? 1 : 0;
    int tx = r.x0 + (r.w() - textWidth(label)) / 2 + o, ty = r.y0 + (r.h() - CAP_H) / 2 + o;
    if (enabled) drawText(tx, ty, label, C_TEXT); else drawTextEmbossed(tx, ty, label);
}
static void drawIconButton(const IRect& r, const char* const* ic, bool enabled = true, bool latched = false) {
    uiRec(r, ic == IC_UP ? "up" : "icon button", 'b', latched);
    bool down = latched || (enabled && pressedIn(r));
    fillRect(r.x0, r.y0, r.w(), r.h(), C_FACE);
    if (down) bevelToolDown(r.x0, r.y0, r.w(), r.h()); else bevelTool(r.x0, r.y0, r.w(), r.h());   // toolbox-style buttons
    drawIcon(r.x0 + (r.w() - 16) / 2 + (down ? 1 : 0), r.y0 + (r.h() - 16) / 2 + (down ? 1 : 0), ic, !enabled);
}
static void drawCheck(int x, int y, const std::string& label, bool on) {
    uiRec(mkRect(x, y, 19 + textWidth(label), 13), label, 'c', on);
    fillRect(x, y, 13, 13, C_WHITE); bevelSunken(x, y, 13, 13);
    if (on) for (int i = 0; i < 3; i++) { lineUI(x + 3, y + 5 + i, x + 5, y + 7 + i, C_DARK); lineUI(x + 5, y + 7 + i, x + 9, y + 3 + i, C_DARK); }
    drawText(x + 19, y + 2, label, C_TEXT);
}
static IRect checkRect(int x, int y, const std::string& label) { return mkRect(x, y, 19 + textWidth(label), 13); }
// slider: track with a thumb, value 0..1
static void drawSlider(const IRect& r, float v) {
    int ty = r.y0 + r.h() / 2 - 2; fillRect(r.x0, ty, r.w(), 4, C_WHITE); bevelSunken(r.x0, ty, r.w(), 4);
    int tx = r.x0 + (int)lroundf(v * (r.w() - 11));
    fillRect(tx, r.y0, 11, r.h(), C_FACE); bevelRaised(tx, r.y0, 11, r.h());
}
static float sliderValue(const IRect& r, int x) { return tclamp((x - r.x0 - 5) / (float)tmax(1, r.w() - 11), 0.f, 1.f); }

// A one-line text box. Selecting text works as everywhere: drag across it, double-click (all of it), Shift with the
// arrows / Home / End, Ctrl+A; the first click into a box that wasn't active selects all of it, so typing replaces
// it. Typing or pasting replaces the selection; Ctrl+C / X / V copy, cut and paste. Number boxes (numeric) only take
// digits, hex boxes only 0-9 and A-F, whether typed or pasted.
struct TextField {
    std::string text; size_t caret = 0, anchor = 0; bool focus = false, numeric = false, hex = false; size_t maxLen = 1000;
    bool dragging = false, firstClick = false; int pressX = 0; IRect lastR;
    void set(const std::string& s) { text = s; caret = anchor = s.size(); }
    bool hasSel() const { return caret != anchor; }
    size_t s0() const { return tmin(caret, anchor); }
    size_t s1() const { return tmax(caret, anchor); }
    void selectAll() { anchor = 0; caret = text.size(); }
    std::string selected() const { return text.substr(s0(), s1() - s0()); }
    void eraseSel() { if (!hasSel()) return; size_t a = s0(); text.erase(a, s1() - a); caret = anchor = a; }
    bool allowed(u32 c) const {
        if (c < 32) return false;
        if (numeric) return c >= '0' && c <= '9';
        if (hex) return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
        return true;
    }
    size_t posAt(const IRect& r, int mx) const {
        int x = r.x0 + 3 - scrollOff(r); size_t i = 0;
        while (i < text.size()) { size_t j = i; u32 c = utf8Next(text, j); int a = glyphOf(c).adv; if (mx < x + a / 2) return i; x += a; i = j; }
        return text.size();
    }
    int scrollOff(const IRect& r) const { int cw = textWidth(text.substr(0, caret)); return tmax(0, cw - (r.w() - 6 - 4)); }
    void draw(const IRect& r) {
        lastR = r; uiRec(r, text, 'f', focus);
        if (dragging) {   // a drag that started in here: the selection follows the mouse
            if (g_m.down[0]) { if (abs(g_m.x - pressX) > 2 || !firstClick) { caret = posAt(r, g_m.x); firstClick = false; } }
            else { if (firstClick && caret == anchor) selectAll(); dragging = false; firstClick = false; }
        }
        fillRect(r.x0, r.y0, r.w(), r.h(), C_WHITE); bevelSunken(r.x0, r.y0, r.w(), r.h());
        IRect inner = mkRect(r.x0 + 3, r.y0 + 2, r.w() - 6, r.h() - 4); IRect old = g_clip; setClip(inner);
        int off = scrollOff(r), cw = textWidth(text.substr(0, caret));
        int ty = r.y0 + (r.h() - CAP_H) / 2, tx = inner.x0 - off;
        if (focus && hasSel()) {
            int a = textWidth(text.substr(0, s0())), b = textWidth(text.substr(0, s1()));
            fillRect(tx + a, ty - 2, b - a, CAP_H + 4, HEX(0x000080));
            drawText(tx, ty, text.substr(0, s0()), C_TEXT); drawText(tx + a, ty, selected(), C_WHITE); drawText(tx + b, ty, text.substr(s1()), C_TEXT);
        } else drawText(tx, ty, text, C_TEXT);
        if (focus && !hasSel() && fmod(g_now, 1.0) < 0.6) vline(tx + cw, ty - 2, CAP_H + 4, C_DARK);
        g_clip = old;
    }
    // a click in the box (dbl: a double-click selects everything)
    void click(const IRect& r, int mx, bool dbl = false) {
        bool was = focus; focus = true; lastR = r;
        if (dbl) { selectAll(); dragging = false; return; }
        size_t p = posAt(r, mx);
        if (platMods() & MOD_SHIFT) caret = p; else caret = anchor = p;
        dragging = true; firstClick = !was; pressX = mx;   // a first click that doesn't drag selects all on release (in draw)
    }
    void insert(const std::string& in) {
        std::string s; size_t i = 0; while (i < in.size()) { size_t j = i; u32 c = utf8Next(in, j); if (allowed(c)) s += in.substr(i, j - i); i = j; }
        eraseSel(); if (text.size() + s.size() > maxLen) s = s.substr(0, maxLen > text.size() ? maxLen - text.size() : 0);
        while (!s.empty() && (s.back() & 0xC0) == 0x80 && s.size() < in.size()) s.pop_back();
        text.insert(caret, s); caret += s.size(); anchor = caret;
    }
    bool key(int k, int mods) {
        if (!focus) return false;
        bool sh = (mods & MOD_SHIFT) != 0, ctrl = (mods & MOD_CTRL) != 0;
        auto moveTo = [&](size_t p) { caret = p; if (!sh) anchor = p; };
        if (k == K_LEFT) { if (!sh && hasSel()) { moveTo(s0()); return true; } size_t p = caret; while (p > 0) { p--; if ((text[p] & 0xC0) != 0x80) break; } moveTo(p); return true; }
        if (k == K_RIGHT) { if (!sh && hasSel()) { moveTo(s1()); return true; } size_t p = caret; while (p < text.size()) { p++; if (p >= text.size() || (text[p] & 0xC0) != 0x80) break; } moveTo(p); return true; }
        if (k == K_HOME) { moveTo(0); return true; }
        if (k == K_END) { moveTo(text.size()); return true; }
        if (k == K_BACK) { if (hasSel()) { eraseSel(); return true; } if (caret > 0) { size_t s = caret; while (s > 0) { s--; if ((text[s] & 0xC0) != 0x80) break; } text.erase(s, caret - s); caret = anchor = s; } return true; }
        if (k == K_DEL) { if (hasSel()) { eraseSel(); return true; } if (caret < text.size()) { size_t e = caret + 1; while (e < text.size() && (text[e] & 0xC0) == 0x80) e++; text.erase(caret, e - caret); } return true; }
        if (ctrl && k == 'A') { selectAll(); return true; }
        if (ctrl && (k == 'C' || k == 'X')) { if (hasSel()) { platClipboardSetText(selected()); if (k == 'X') eraseSel(); } return true; }
        if (ctrl && k == 'V') { std::string s; if (platClipboardGetText(s)) insert(s); return true; }
        return false;
    }
    void chr(u32 c) {
        if (!focus || !allowed(c)) return;
        std::string s; utf8Append(s, c); insert(s);
    }
};

// ---------------------------------------------------------------- dialogs ----------------------------------------------------------------
struct Dialog {
    std::string title; int w = 300, h = 160; int ox = 0, oy = 0; bool closed = false; bool dragging = false; int dragDX = 0, dragDY = 0;
    virtual ~Dialog() {}
    IRect frame() const { return mkRect((UW - w) / 2 + ox, (UH - h) / 2 + oy, w, h); }
    IRect titleBar() const { IRect f = frame(); return mkRect(f.x0 + 4, f.y0 + 4, f.w() - 8, 18); }
    IRect closeBox() const { IRect t = titleBar(); return mkRect(t.x1 - 18, t.y0 + 2, 16, 14); }
    int bx() const { return frame().x0; }
    int by() const { return frame().y0 + 24; }   // top of the body
    void draw() {
        IRect f = frame();
        fillRect(f.x0, f.y0, f.w(), f.h(), C_FACE);
        bevel4(f.x0, f.y0, f.w(), f.h(), C_HILITE, C_LIGHT, C_SHADOW, C_DARK);   // same frame as the main window
        IRect t = titleBar();
        drawTitleFill(t);
        g_bold = true; drawText(t.x0 + 4, t.y0 + 4, title, C_WHITE); g_bold = false;
        IRect c = closeBox(); bool dn = pressedIn(c); fillRect(c.x0, c.y0, c.w(), c.h(), C_FACE); if (dn) bevelPressed(c.x0, c.y0, c.w(), c.h()); else bevelRaised(c.x0, c.y0, c.w(), c.h());
        drawCaptionGlyph(c.x0 + (dn ? 1 : 0), c.y0 + (dn ? 1 : 0), 2, false);
        drawBody();
    }
    virtual void drawBody() = 0;
    void down(int x, int y, int b, bool dbl) {
        if (b == 0 && titleBar().has(x, y) && !closeBox().has(x, y)) { dragging = true; dragDX = x - ox; dragDY = y - oy; return; }
        mouseDown(x, y, b, dbl);
    }
    void up(int x, int y, int b) {
        if (dragging) { dragging = false; return; }
        if (b == 0 && clickedIn(closeBox(), x, y)) { cancel(); return; }
        mouseUp(x, y, b);
    }
    void move(int x, int y) { if (dragging) { ox = x - dragDX; oy = y - dragDY; return; } mouseMove(x, y); }
    virtual void mouseDown(int, int, int, bool) {}
    virtual void mouseUp(int, int, int) {}
    virtual void mouseMove(int, int) {}
    virtual void key(int k, int mods) { if (k == K_ESC) cancel(); }
    virtual void chr(u32) {}
    virtual void wheel(float) {}
    virtual void cancel() { closed = true; }
};
static std::vector<std::unique_ptr<Dialog>> g_dialogs;
static void pushDialog(Dialog* d) { g_dialogs.emplace_back(d); }
static Dialog* topDialog() { return g_dialogs.empty() ? 0 : g_dialogs.back().get(); }

static std::vector<std::string> wrapText(const std::string& s, int width) {
    std::vector<std::string> out; std::string line, word;
    auto flushWord = [&]() {
        if (word.empty()) return;
        std::string t = line.empty() ? word : line + " " + word;
        if (textWidth(t) > width && !line.empty()) { out.push_back(line); line = word; } else line = t;
        word.clear();
    };
    for (char c : s) { if (c == '\n') { flushWord(); out.push_back(line); line.clear(); } else if (c == ' ') flushWord(); else word += c; }
    flushWord(); if (!line.empty()) out.push_back(line);
    return out;
}

struct MsgDialog : Dialog {
    std::vector<std::string> lines, buttons; std::function<void(int)> done; int def = 0;
    MsgDialog(const std::string& t, const std::string& text, std::vector<std::string> b, std::function<void(int)> cb, int width = 340) {
        title = t; buttons = b; done = cb; w = width; lines = wrapText(text, w - 70);
        h = 24 + 20 + (int)lines.size() * 14 + 50; if (h < 120) h = 120;
    }
    IRect btn(int i) const { int n = (int)buttons.size(), bw = 75, gap = 8, tot = n * bw + (n - 1) * gap; IRect f = frame(); return mkRect(f.x0 + (f.w() - tot) / 2 + i * (bw + gap), f.y1 - 34, bw, 23); }
    void drawBody() override {
        int y = by() + 16;
        // an info "i" bubble
        int ix = bx() + 16; fillRect(ix + 2, y, 20, 20, HEX(0xFFFFFF)); rectOutline(ix + 2, y, 20, 20, C_DARK); drawText(ix + 10, y + 6, "i", HEX(0x0000FF));
        for (auto& l : lines) { drawText(bx() + 50, y + 2, l, C_TEXT); y += 14; }
        for (int i = 0; i < (int)buttons.size(); i++) drawButton(btn(i), buttons[i], true, i == def);
    }
    void mouseUp(int x, int y, int b) override { if (b) return; for (int i = 0; i < (int)buttons.size(); i++) if (clickedIn(btn(i), x, y)) { finish(i); return; } }
    void finish(int i) { closed = true; if (done) done(i); }
    void key(int k, int) override {
        if (k == K_ENTER) finish(def);
        else if (k == K_ESC) finish((int)buttons.size() - 1);
        else if (k == K_TAB || k == K_RIGHT) def = (def + 1) % (int)buttons.size();
        else if (k == K_LEFT) def = (def + (int)buttons.size() - 1) % (int)buttons.size();
    }
    void cancel() override { finish((int)buttons.size() - 1); }
};
static void msgBox(const std::string& title, const std::string& text) { pushDialog(new MsgDialog(title, text, { "OK" }, nullptr)); }

// ---- file dialog ----
static bool isDirPath(const std::string& p) { std::vector<DirEntry> e; return !p.empty() && platListDir(p, e); }
static std::string joinPath(const std::string& d, const std::string& n) {
    if (d.empty()) return n;
    char last = d.back(); if (last == '/' || last == '\\') return d + n; return d + platPathSep() + n;
}
static std::string parentDir(const std::string& d) {
    std::string s = d; while (s.size() > 1 && (s.back() == '/' || s.back() == '\\')) s.pop_back();
#ifdef _WIN32
    if (s.size() <= 2 && s.size() >= 1 && s.back() == ':') return "";   // above a drive: the drive list
#endif
    size_t k = s.find_last_of("/\\"); if (k == std::string::npos) return "";
    std::string p = s.substr(0, k);
#ifdef _WIN32
    if (p.size() == 2 && p[1] == ':') p += "\\";
#else
    if (p.empty()) p = "/";
#endif
    return p;
}
struct FileDialog : Dialog {
    bool save; std::string dir; std::vector<DirEntry> items; int sel = -1, scroll = 0, type = 0; TextField name;
    std::function<void(const std::string&)> done; double lastClick = 0; int lastIdx = -1;
    static const char* typeName(bool save, int t) { if (!save) return "All pictures (*.png;*.bmp;*.ggp)"; return t == 0 ? "PNG (*.png)" : t == 1 ? "GGPaint with layers + shaders (*.ggp)" : t == 2 ? "Bitmap (*.bmp)" : "Looping GIF, shaders animated (*.gif)"; }
    static const char* typeExt(int t) { return t == 0 ? "png" : t == 1 ? "ggp" : t == 2 ? "bmp" : "gif"; }
    FileDialog(bool s, const std::string& start, const std::string& defName, std::function<void(const std::string&)> cb) {
        save = s; done = cb; w = 600; h = s ? 540 : 420; title = s ? "Save As" : "Open";
        dir = start; if (!isDirPath(dir)) dir = platHomeDir();
        name.focus = true; name.set(defName);
        std::string e = fileExt(defName); type = e == "ggp" ? 1 : e == "bmp" ? 2 : e == "gif" ? 3 : 0;
        refresh();
    }
    void refresh() {
        std::vector<DirEntry> all; platListDir(dir, all); items.clear();
        for (auto& e : all) { if (e.dir) items.push_back(e); }
        for (auto& e : all) { if (e.dir) continue; std::string x = fileExt(e.name); if (x == "png" || x == "bmp" || x == "ggp" || (save && x == "gif")) items.push_back(e); }
        std::sort(items.begin(), items.end(), [](const DirEntry& a, const DirEntry& b) { if (a.dir != b.dir) return a.dir; return lowerStr(a.name) < lowerStr(b.name); });
        sel = -1; scroll = 0;
    }
    IRect pathBox() const { return mkRect(bx() + 70, by() + 8, w - 70 - 70, 21); }
    IRect upBtn() const { return mkRect(bx() + w - 64, by() + 7, 24, 23); }
    IRect homeBtn() const { return mkRect(bx() + w - 36, by() + 7, 24, 23); }
    IRect list() const { return mkRect(bx() + 12, by() + 38, w - 24, h - 24 - 38 - (save ? 230 : 80)); }
    // dithering (save only; PNG, BMP and GIF): four rows of  < value >  and a preview of the middle of the picture
    IRect dRow(int i) const { IRect t = typeBox(); return mkRect(bx() + 104, t.y1 + 44 + i * 27, 244, 23); }
    IRect dPrev(int i) const { IRect r = dRow(i); return mkRect(r.x0, r.y0, 22, 23); }
    IRect dVal(int i) const { IRect r = dRow(i); return mkRect(r.x0 + 24, r.y0, 196, 23); }
    IRect dNext(int i) const { IRect r = dRow(i); return mkRect(r.x0 + 222, r.y0, 22, 23); }
    IRect dPreview() const { IRect r = dRow(0); return mkRect(r.x1 + 14, r.y0, bx() + w - 12 - (r.x1 + 14), dRow(3).y1 - r.y0); }
    std::string prevKey; std::vector<u32> prevPx; int prevW = 0, prevH = 0;
    // the file name's own extension decides what gets saved, so the type box (and with it the dither rows) follows it:
    // goochie saw the dither previewed but not saved when the name said .ggp while the box still said PNG
    void syncType() { std::string e = fileExt(name.text); if (e == "png") type = 0; else if (e == "ggp") type = 1; else if (e == "bmp") type = 2; else if (e == "gif") type = 3; }
    bool ditherable() const { return save && type != 1; }
    std::string dValue(int i) const {
        switch (i) {
        case 0: return DITHER_NAMES[g_dith.mode];
        case 1: return ditherPals()[g_dith.pal].name;
        case 2: return fmt("%d px blocks", g_dith.pix);
        default: return fmt("%d%%", g_dith.str);
        }
    }
    static void dStep(int i, int dir) {
        auto idxOf = [](const int* a, int n, int v) { for (int k = 0; k < n; k++) if (a[k] == v) return k; return 0; };
        auto wrap = [](int v, int n) { return ((v % n) + n) % n; };
        if (i == 0) g_dith.mode = wrap(g_dith.mode + dir, DITHER_N);
        else if (i == 1) g_dith.pal = wrap(g_dith.pal + dir, (int)ditherPals().size());
        else if (i == 2) g_dith.pix = PIX_OPTS[wrap(idxOf(PIX_OPTS, 6, g_dith.pix) + dir, 6)];
        else g_dith.str = STR_OPTS[wrap(idxOf(STR_OPTS, 4, g_dith.str) + dir, 4)];
    }
    void drawDither() {
        bool on = ditherable(); u32 tc = on ? C_TEXT : C_GRAYTEXT;
        static const char* LBL[4] = { "Dither:", "Colors:", "Pixel size:", "Strength:" };
        for (int i = 0; i < 4; i++) {
            bool rowOn = on && (i == 0 || g_dith.mode != 0) && !(i == 3 && g_dith.mode == 1);
            drawText(bx() + 12, dRow(i).y0 + 7, LBL[i], rowOn ? C_TEXT : C_GRAYTEXT);
            drawButton(dPrev(i), "<", rowOn); drawButton(dNext(i), ">", rowOn);
            IRect v = dVal(i); fillRect(v.x0, v.y0, v.w(), v.h(), rowOn ? C_WHITE : C_FACE); bevelSunken(v.x0, v.y0, v.w(), v.h());
            drawText(v.x0 + 5, v.y0 + 7, fitText(dValue(i), v.w() - 10), rowOn ? C_TEXT : C_GRAYTEXT);
        }
        IRect p = dPreview(); fillRect(p.x0, p.y0, p.w(), p.h(), C_FACE); bevelSunken(p.x0, p.y0, p.w(), p.h());
        if (!on) { drawText(p.x0 + 8, p.y0 + 8, ".ggp keeps everything", tc); return; }
        // the middle of the picture at 2x, dithered the way it will be saved
        g_dith.c1 = g_fg; g_dith.c2 = g_bg;
        int cw = (p.w() - 4) / 2, ch = (p.h() - 4) / 2;
        std::string key = fmt("%d %d %d %d %08X %08X %d %d %p", g_dith.mode, g_dith.pal, g_dith.pix, g_dith.str, g_dith.c1, g_dith.c2, g_doc.w, g_doc.h, (void*)&g_doc);
        if (key != prevKey) {
            prevKey = key; prevW = tmin(cw, g_doc.w); prevH = tmin(ch, g_doc.h); prevPx.assign((size_t)prevW * prevH, 0);
            int x0 = (g_doc.w - prevW) / 2, y0 = (g_doc.h - prevH) / 2;
            for (int y = 0; y < prevH; y++) for (int x = 0; x < prevW; x++) prevPx[(size_t)y * prevW + x] = compositeAt(g_doc, x0 + x, y0 + y, (float)g_fxTime, true);
            for (auto& b : g_doc.balloons) {   // balloons float over the picture, as they do in the saved file
                IRect r = balloonBox(b);
                for (int y = tmax(r.y0, y0); y < tmin(r.y1, y0 + prevH); y++) for (int x = tmax(r.x0, x0); x < tmin(r.x1, x0 + prevW); x++) {
                    u32 c = balloonPx(b, (float)g_fxTime, x + .5f, y + .5f); if (c) prevPx[(size_t)(y - y0) * prevW + x - x0] = frontOver(g_doc, x, y, (float)g_fxTime, c, b.born);
                }
            }
            ditherFlat(prevPx, prevW, prevH, g_dith);
        }
        IRect old = g_clip; setClip(mkRect(p.x0 + 2, p.y0 + 2, p.w() - 4, p.h() - 4));
        int ox = p.x0 + 2 + (cw - prevW), oy = p.y0 + 2 + (ch - prevH);
        for (int y = 0; y < prevH * 2; y++) for (int x = 0; x < prevW * 2; x++) {
            u32 c = prevPx[(size_t)(y / 2) * prevW + x / 2];
            u32 chk = ((x / 8 + y / 8) & 1) ? HEX(0xFFFFFF) : HEX(0xC8C8C8);   // a checkerboard behind see-through pixels
            int a = CA(c); pset(ox + x, oy + y, RGBA((CR(c) * a + CR(chk) * (255 - a)) / 255, (CG(c) * a + CG(chk) * (255 - a)) / 255, (CB(c) * a + CB(chk) * (255 - a)) / 255, 255));
        }
        g_clip = old;
    }
    // GIF frame rate (save only; used when the type is GIF)
    static constexpr int FPS_OPTS[3] = { 12, 24, 60 };
    IRect fpsBtn(int i) const { IRect t = typeBox(); return mkRect(t.x0 + i * 74, t.y1 + 9, 70, 23); }
    int rows() const { return (list().h() - 4) / 16; }
    IRect nameBox() const { IRect l = list(); return mkRect(bx() + 104, l.y1 + 10, w - 104 - 100, 21); }
    IRect typeBox() const { IRect l = list(); return mkRect(bx() + 104, l.y1 + 40, w - 104 - 100, 21); }
    IRect okBtn() const { IRect n = nameBox(); return mkRect(n.x1 + 10, n.y0, 76, 23); }
    IRect cancelBtn() const { IRect n = typeBox(); return mkRect(n.x1 + 10, n.y0, 76, 23); }
    void drawBody() override {
        if (save) syncType();
        drawText(bx() + 12, pathBox().y0 + 6, save ? "Save in:" : "Look in:", C_TEXT);
        IRect pb = pathBox(); fillRect(pb.x0, pb.y0, pb.w(), pb.h(), C_WHITE); bevelSunken(pb.x0, pb.y0, pb.w(), pb.h());
        drawText(pb.x0 + 4, pb.y0 + 6, fitText(dir.empty() ? std::string("My Computer") : dir, pb.w() - 8), C_TEXT);
        drawIconButton(upBtn(), IC_UP); drawButton(homeBtn(), "~");
        IRect l = list(); fillRect(l.x0, l.y0, l.w(), l.h(), C_WHITE); bevelSunken(l.x0, l.y0, l.w(), l.h());
        IRect old = g_clip; setClip(mkRect(l.x0 + 2, l.y0 + 2, l.w() - 4, l.h() - 4));
        for (int i = 0; i < rows() + 1; i++) {
            int k = scroll + i; if (k >= (int)items.size()) break;
            int y = l.y0 + 2 + i * 16; bool s = k == sel;
            if (s) fillRect(l.x0 + 2, y, l.w() - 4, 16, C_SELBG);
            u32 tc = s ? C_WHITE : C_TEXT;
            if (items[k].dir) { fillRect(l.x0 + 6, y + 4, 12, 9, HEX(0xFFFF80)); rectOutline(l.x0 + 6, y + 4, 12, 9, HEX(0x808000)); fillRect(l.x0 + 6, y + 2, 5, 2, HEX(0x808000)); }
            else { fillRect(l.x0 + 8, y + 2, 9, 12, C_WHITE); rectOutline(l.x0 + 8, y + 2, 9, 12, C_SHADOW); fillRect(l.x0 + 10, y + 5, 5, 4, fileExt(items[k].name) == "ggp" ? HEX(0xFF00FF) : HEX(0x0080FF)); }
            drawText(l.x0 + 24, y + 4, items[k].name, tc);
        }
        g_clip = old;
        if (items.empty()) drawText(l.x0 + 10, l.y0 + 10, dir.empty() ? "" : "(no pictures here)", C_GRAYTEXT);
        // scroll indicator
        if ((int)items.size() > rows()) {
            int th = tmax(10, l.h() * rows() / (int)items.size()), ty = l.y0 + 2 + (l.h() - 4 - th) * scroll / tmax(1, (int)items.size() - rows());
            fillRect(l.x1 - 8, ty, 5, th, C_SHADOW);
        }
        drawText(bx() + 12, nameBox().y0 + 6, "File name:", C_TEXT); name.draw(nameBox());
        drawText(bx() + 12, typeBox().y0 + 6, save ? "Save as type:" : "Files of type:", C_TEXT);
        IRect tb = typeBox(); fillRect(tb.x0, tb.y0, tb.w(), tb.h(), C_WHITE); bevelSunken(tb.x0, tb.y0, tb.w(), tb.h());
        drawText(tb.x0 + 4, tb.y0 + 6, typeName(save, type), C_TEXT);
        if (save) { IRect a = mkRect(tb.x1 - 18, tb.y0 + 2, 16, tb.h() - 4); fillRect(a.x0, a.y0, a.w(), a.h(), C_FACE); bevelRaised(a.x0, a.y0, a.w(), a.h()); drawIcon(a.x0, a.y0 + 1, IC_DOWN); }
        drawButton(okBtn(), save ? "Save" : "Open", true, true); drawButton(cancelBtn(), "Cancel");
        if (save) {
            bool gif = type == 3;
            u32 tc = gif ? C_TEXT : C_GRAYTEXT;
            drawText(bx() + 12, fpsBtn(0).y0 + 7, "GIF speed:", tc);
            for (int i = 0; i < 3; i++) drawButton(fpsBtn(i), fmt("%d fps", FPS_OPTS[i]), gif, false, gif && g_gifFps == FPS_OPTS[i]);
            if (gif) {
                int fr = gifFrames(g_gifFps);
                drawText(fpsBtn(2).x1 + 10, fpsBtn(0).y0 + 7, g_gifFps == 60 ? fmt("%d frames (plays at 50 fps)", fr) : fmt("%d frames, %.0f s loop", fr, (double)FX_LOOP), C_GRAYTEXT);
            }
            drawDither();
        }
    }
    void go(const std::string& d) { dir = d; refresh(); }
    void accept() {
        std::string n = name.text; while (!n.empty() && n.back() == ' ') n.pop_back();
        if (n.empty()) { if (sel >= 0 && items[sel].dir) go(joinPath(dir, items[sel].name)); return; }
        bool abs_ = n.size() > 1 && (n[0] == '/' || n[0] == '\\' || n[1] == ':');
        std::string full = abs_ ? n : joinPath(dir, n);
        if (n == "..") { go(parentDir(dir)); name.set(""); return; }
        if (isDirPath(full)) { go(full); name.set(""); return; }
        if (save) {
            std::string e = fileExt(full);
            if (e != "png" && e != "bmp" && e != "ggp" && e != "gif") full += std::string(".") + typeExt(type);
            FILE* f = platFopen(full, "rb");
            if (f) {
                fclose(f); auto cb = done; std::string p = full;
                closed = true;
                pushDialog(new MsgDialog("Save As", fileName(p) + " already exists. Do you want to replace it?", { "Yes", "No" }, [cb, p](int r) { if (r == 0 && cb) cb(p); }));
                return;
            }
        }
        closed = true; if (done) done(full);
    }
    void mouseDown(int x, int y, int b, bool dbl) override {
        if (b) return;
        if (nameBox().has(x, y)) { name.click(nameBox(), x, dbl); return; }
        IRect l = list();
        if (l.has(x, y)) {
            int k = scroll + (y - l.y0 - 2) / 16;
            if (k >= 0 && k < (int)items.size()) {
                bool d2 = dbl || (k == lastIdx && g_now - lastClick < 0.45);
                sel = k; lastIdx = k; lastClick = g_now;
                if (d2) { if (items[k].dir) { go(joinPath(dir, items[k].name)); lastIdx = -1; return; } name.set(items[k].name); accept(); return; }
                if (!items[k].dir) name.set(items[k].name);
            }
        }
    }
    void mouseUp(int x, int y, int b) override {
        if (b) return;
        if (clickedIn(okBtn(), x, y)) accept();
        else if (clickedIn(cancelBtn(), x, y)) cancel();
        else if (clickedIn(upBtn(), x, y)) go(parentDir(dir));
        else if (clickedIn(homeBtn(), x, y)) go(platHomeDir());
        else if ((syncType(), ditherable()) && [&]() {
            for (int i = 0; i < 4; i++) {
                if (i > 0 && g_dith.mode == 0) continue;
                if (clickedIn(dPrev(i), x, y)) { dStep(i, -1); return true; }
                if (clickedIn(dNext(i), x, y) || clickedIn(dVal(i), x, y)) { dStep(i, 1); return true; }
            }
            return false; }()) {}
        else if (save && type == 3 && clickedIn(fpsBtn(0), x, y)) g_gifFps = FPS_OPTS[0];
        else if (save && type == 3 && clickedIn(fpsBtn(1), x, y)) g_gifFps = FPS_OPTS[1];
        else if (save && type == 3 && clickedIn(fpsBtn(2), x, y)) g_gifFps = FPS_OPTS[2];
        else if (save && clickedIn(typeBox(), x, y)) {
            type = (type + 1) % 4;
            std::string n = name.text; size_t d = n.find_last_of('.');
            if (!n.empty()) { if (d != std::string::npos) n = n.substr(0, d); name.set(n + "." + typeExt(type)); }
        }
    }
    void wheel(float d) override { scroll = tclamp(scroll - (int)(d * 3), 0, tmax(0, (int)items.size() - rows())); }
    void key(int k, int mods) override {
        if (k == K_ESC) { cancel(); return; }
        if (k == K_ENTER) { accept(); return; }
        if (k == K_UP || k == K_DOWN) {
            if (items.empty()) return; sel = tclamp(sel + (k == K_UP ? -1 : 1), 0, (int)items.size() - 1);
            if (!items[sel].dir) name.set(items[sel].name);
            if (sel < scroll) scroll = sel; if (sel >= scroll + rows()) scroll = sel - rows() + 1; return;
        }
        if (k == K_BACK && name.text.empty()) { go(parentDir(dir)); return; }
        name.key(k, mods);
    }
    void chr(u32 c) override { name.chr(c); }
};

// ---- colour editor ----
struct ColorDialog : Dialog {
    float hh, ss, vv; int a; u32 orig; std::function<void(u32)> done; int drag = 0;
    TextField fr, fg_, fb, fa, fhex; TextField* fields[5];
    ColorDialog(u32 c, const std::string& t, std::function<void(u32)> cb) {
        title = t; w = 420; h = 300; orig = c; done = cb; rgb2hsv(CR(c), CG(c), CB(c), hh, ss, vv); a = CA(c);
        fields[0] = &fr; fields[1] = &fg_; fields[2] = &fb; fields[3] = &fa; fields[4] = &fhex;
        for (int i = 0; i < 4; i++) { fields[i]->numeric = true; fields[i]->maxLen = 3; }
        fhex.maxLen = 6; fhex.hex = true; syncFields();
    }
    u32 cur() const { return withA(hsv2rgbU(hh, ss, vv), a); }
    void syncFields() {
        u32 c = cur(); fr.set(std::to_string(CR(c))); fg_.set(std::to_string(CG(c))); fb.set(std::to_string(CB(c))); fa.set(std::to_string(a));
        fhex.set(fmt("%02X%02X%02X", CR(c), CG(c), CB(c)));
    }
    void fromFields(int which) {
        if (which == 4) {
            std::string s = fhex.text; if (s.size() != 6) return; u32 v = (u32)strtoul(s.c_str(), 0, 16);
            rgb2hsv(v >> 16 & 255, v >> 8 & 255, v & 255, hh, ss, vv);
        } else {
            int r = tclamp(atoi(fr.text.c_str()), 0, 255), g = tclamp(atoi(fg_.text.c_str()), 0, 255), b = tclamp(atoi(fb.text.c_str()), 0, 255);
            a = tclamp(atoi(fa.text.c_str()), 0, 255); rgb2hsv(r, g, b, hh, ss, vv);
        }
    }
    IRect sq() const { return mkRect(bx() + 12, by() + 10, 180, 180); }
    IRect hue() const { return mkRect(bx() + 200, by() + 10, 18, 180); }
    IRect alp() const { return mkRect(bx() + 226, by() + 10, 18, 180); }
    IRect field(int i) const { return mkRect(bx() + 300, by() + 66 + i * 26, i == 4 ? 70 : 44, 21); }
    IRect okBtn() const { return mkRect(bx() + w - 172, by() + h - 24 - 36, 75, 23); }
    IRect cancelBtn() const { return mkRect(bx() + w - 88, by() + h - 24 - 36, 75, 23); }
    void drawBody() override {
        IRect s = sq();
        for (int y = 0; y < s.h(); y++) for (int x = 0; x < s.w(); x++) pset(s.x0 + x, s.y0 + y, hsv2rgbU(hh, x / (float)(s.w() - 1), 1 - y / (float)(s.h() - 1)));
        bevelSunken(s.x0 - 2, s.y0 - 2, s.w() + 4, s.h() + 4);
        int cx = s.x0 + (int)(ss * (s.w() - 1)), cy = s.y0 + (int)((1 - vv) * (s.h() - 1));
        u32 ring = vv > 0.5f ? C_DARK : C_WHITE;
        for (int k = -5; k <= 5; k++) { if (abs(k) < 2) continue; pset(cx + k, cy, ring); pset(cx, cy + k, ring); }
        IRect hr = hue();
        for (int y = 0; y < hr.h(); y++) hline(hr.x0, hr.y0 + y, hr.w(), hsv2rgbU(y / (float)hr.h(), 1, 1));
        bevelSunken(hr.x0 - 2, hr.y0 - 2, hr.w() + 4, hr.h() + 4);
        int hy = hr.y0 + (int)(hh * hr.h()); fillRect(hr.x1 + 1, hy - 3, 3, 7, C_DARK); fillRect(hr.x0 - 4, hy - 3, 3, 7, C_DARK);
        IRect ar = alp(); u32 c = cur();
        for (int y = 0; y < ar.h(); y++) for (int x = 0; x < ar.w(); x++) {
            u32 ck = ((x / 6 + y / 6) & 1) ? HEX(0xCCCCCC) : HEX(0xFFFFFF); int al = 255 - y * 255 / (ar.h() - 1);
            pset(ar.x0 + x, ar.y0 + y, RGBA((CR(c) * al + CR(ck) * (255 - al)) / 255, (CG(c) * al + CG(ck) * (255 - al)) / 255, (CB(c) * al + CB(ck) * (255 - al)) / 255));
        }
        bevelSunken(ar.x0 - 2, ar.y0 - 2, ar.w() + 4, ar.h() + 4);
        int ay = ar.y0 + (int)((255 - a) / 255.f * (ar.h() - 1)); fillRect(ar.x1 + 1, ay - 3, 3, 7, C_DARK);
        // previews
        int px = bx() + 256; drawText(px, by() + 12, "New", C_TEXT); drawText(px + 64, by() + 12, "Old", C_TEXT);
        fillRect(px, by() + 26, 56, 30, withA(c, 255)); bevelSunken(px - 2, by() + 24, 60, 34);
        fillRect(px + 64, by() + 26, 56, 30, withA(orig, 255)); bevelSunken(px + 62, by() + 24, 60, 34);
        const char* lab[5] = { "Red:", "Green:", "Blue:", "Alpha:", "Hex: #" };
        for (int i = 0; i < 5; i++) { drawText(bx() + 256, field(i).y0 + 6, lab[i], C_TEXT); fields[i]->draw(field(i)); }
        drawButton(okBtn(), "OK", true, true); drawButton(cancelBtn(), "Cancel");
    }
    void pick(int x, int y) {
        if (drag == 1) { IRect s = sq(); ss = tclamp((x - s.x0) / (float)(s.w() - 1), 0.f, 1.f); vv = 1 - tclamp((y - s.y0) / (float)(s.h() - 1), 0.f, 1.f); }
        if (drag == 2) { IRect r = hue(); hh = tclamp((y - r.y0) / (float)r.h(), 0.f, 0.999f); }
        if (drag == 3) { IRect r = alp(); a = 255 - (int)lroundf(tclamp((y - r.y0) / (float)(r.h() - 1), 0.f, 1.f) * 255); }
        if (drag) syncFields();
    }
    void mouseDown(int x, int y, int b, bool dbl) override {
        if (b) return;
        for (int i = 0; i < 5; i++) if (field(i).has(x, y)) { for (int j = 0; j < 5; j++) if (j != i) fields[j]->focus = false; fields[i]->click(field(i), x, dbl); return; }
        for (auto f : fields) f->focus = false;
        if (sq().has(x, y)) drag = 1; else if (mkRect(hue().x0 - 4, hue().y0, hue().w() + 8, hue().h()).has(x, y)) drag = 2; else if (mkRect(alp().x0 - 4, alp().y0, alp().w() + 8, alp().h()).has(x, y)) drag = 3;
        pick(x, y);
    }
    void mouseMove(int x, int y) override { if (drag && g_m.down[0]) pick(x, y); }
    void mouseUp(int x, int y, int b) override {
        drag = 0; if (b) return;
        if (clickedIn(okBtn(), x, y)) { closed = true; if (done) done(cur()); }
        else if (clickedIn(cancelBtn(), x, y)) cancel();
    }
    void key(int k, int mods) override {
        if (k == K_ESC) { cancel(); return; }
        if (k == K_ENTER) { for (int i = 0; i < 5; i++) if (fields[i]->focus) fromFields(i); closed = true; if (done) done(cur()); return; }
        if (k == K_TAB) { int f = -1; for (int i = 0; i < 5; i++) if (fields[i]->focus) f = i; for (auto x : fields) x->focus = false; fields[(f + 1) % 5]->focus = true; fields[(f + 1) % 5]->selectAll(); return; }
        for (int i = 0; i < 5; i++) if (fields[i]->key(k, mods)) { fromFields(i); return; }
    }
    void chr(u32 c) override { for (int i = 0; i < 5; i++) if (fields[i]->focus) { fields[i]->chr(c); fromFields(i); } }
};

// ---- options ----
static void appCanvasSize(int w, int h, bool scale);   // in app.h
struct OptionsDialog : Dialog {
    TextField fw, fh; int drag = 0;
    OptionsDialog() { title = "Options"; w = 380; h = 384; fw.numeric = fh.numeric = true; fw.maxLen = fh.maxLen = 5; fw.set(std::to_string(g_doc.w)); fh.set(std::to_string(g_doc.h)); }
    IRect fW() const { return mkRect(bx() + 70, by() + 26, 60, 21); }
    IRect fH() const { return mkRect(bx() + 70, by() + 54, 60, 21); }
    IRect bResize() const { return mkRect(bx() + 150, by() + 25, 100, 23); }
    IRect bScale() const { return mkRect(bx() + 150, by() + 53, 100, 23); }
    IRect cSmooth() const { return checkRect(bx() + 20, by() + 104, "Smooth (anti-aliased) edges"); }
    IRect cGrid() const { return checkRect(bx() + 20, by() + 124, "Pixel grid when zoomed in 6x or more"); }
    IRect cAnim() const { return checkRect(bx() + 20, by() + 144, "Animate shader paints"); }
    IRect sSpeed() const { return mkRect(bx() + 160, by() + 172, 190, 18); }
    IRect sTol() const { return mkRect(bx() + 160, by() + 200, 190, 18); }
    IRect cAch() const { return checkRect(bx() + 20, by() + 256, "Track achievements (untick to pause)"); }
    IRect bClose() const { return mkRect(bx() + w - 88, by() + h - 24 - 36, 75, 23); }
    void drawBody() override {
        drawText(bx() + 14, by() + 236, "Achievements", C_TEXT); hline(bx() + 100, by() + 240, w - 116, C_SHADOW); hline(bx() + 100, by() + 241, w - 116, C_LIGHT);
        drawCheck(cAch().x0, cAch().y0, "Track achievements (untick to pause)", g_achTrack);
        drawText(bx() + 14, by() + 10, "Image", C_TEXT); hline(bx() + 54, by() + 14, w - 70, C_SHADOW); hline(bx() + 54, by() + 15, w - 70, C_LIGHT);
        drawText(bx() + 20, fW().y0 + 6, "Width:", C_TEXT); fw.draw(fW()); drawText(bx() + 20, fH().y0 + 6, "Height:", C_TEXT); fh.draw(fH());
        drawButton(bResize(), "Canvas size"); drawButton(bScale(), "Scale image");
        drawText(bx() + 14, by() + 88, "Painting", C_TEXT); hline(bx() + 70, by() + 92, w - 86, C_SHADOW); hline(bx() + 70, by() + 93, w - 86, C_LIGHT);
        drawCheck(cSmooth().x0, cSmooth().y0, "Smooth (anti-aliased) edges", g_smooth);
        drawCheck(cGrid().x0, cGrid().y0, "Pixel grid when zoomed in 6x or more", g_grid);
        drawCheck(cAnim().x0, cAnim().y0, "Animate shader paints", g_animate);
        drawText(bx() + 20, sSpeed().y0 + 5, fmt("Shader speed %.1fx", g_fxSpeed), C_TEXT); drawSlider(sSpeed(), g_fxSpeed / 3.f);
        drawText(bx() + 20, sTol().y0 + 5, fmt("Fill tolerance %d", g_tolerance), C_TEXT); drawSlider(sTol(), g_tolerance / 128.f);
        drawButton(bClose(), "Close", true, true);
    }
    void apply(bool scale) {
        int nw = tclamp(atoi(fw.text.c_str()), 1, 8192), nh = tclamp(atoi(fh.text.c_str()), 1, 8192);
        fw.set(std::to_string(nw)); fh.set(std::to_string(nh));
        if (nw != g_doc.w || nh != g_doc.h) appCanvasSize(nw, nh, scale);
    }
    void mouseDown(int x, int y, int b, bool dbl) override {
        if (b) return;
        if (fW().has(x, y)) { fh.focus = false; fw.click(fW(), x, dbl); return; }
        if (fH().has(x, y)) { fw.focus = false; fh.click(fH(), x, dbl); return; }
        fw.focus = fh.focus = false;
        if (sSpeed().has(x, y)) { drag = 1; mouseMove(x, y); } else if (sTol().has(x, y)) { drag = 2; mouseMove(x, y); }
    }
    void mouseMove(int x, int) override {
        if (drag == 1 && g_m.down[0]) g_fxSpeed = roundf(sliderValue(sSpeed(), x) * 30) / 10.f;
        if (drag == 2 && g_m.down[0]) g_tolerance = (int)lroundf(sliderValue(sTol(), x) * 128);
    }
    void mouseUp(int x, int y, int b) override {
        drag = 0; if (b) return;
        if (clickedIn(bResize(), x, y)) apply(false); else if (clickedIn(bScale(), x, y)) apply(true);
        else if (clickedIn(cSmooth(), x, y)) g_smooth = !g_smooth; else if (clickedIn(cGrid(), x, y)) g_grid = !g_grid; else if (clickedIn(cAnim(), x, y)) g_animate = !g_animate;
        else if (clickedIn(cAch(), x, y)) { g_achTrack = !g_achTrack; saveConfig(); }
        else if (clickedIn(bClose(), x, y)) cancel();
    }
    void key(int k, int mods) override {
        if (k == K_ESC) { cancel(); return; }
        if (k == K_ENTER) { if (fw.focus || fh.focus) apply(false); else cancel(); return; }
        if (k == K_TAB) { bool a = fw.focus; fw.focus = !a; fh.focus = a; (a ? fh : fw).selectAll(); return; }
        fw.key(k, mods); fh.key(k, mods);
    }
    void chr(u32 c) override { fw.chr(c); fh.chr(c); }
    void cancel() override { closed = true; saveConfig(); }
};

// ---- the Text tool's font picker: installed fonts (type to filter), a size, smooth / crisp, and a live preview ----
struct FontDialog : Dialog {
    TextField filter, fsize; std::vector<int> shown; std::string selPath; int scroll = 0, sscroll = 0; bool aa, vert = g_textVert;
    TtfFace face; std::string faceKey = "?"; std::map<u32, TGlyph> cache; std::string cacheKey;
    double lastClick = 0; int lastIdx = -1;
    static constexpr int SIZES[] = { 8, 9, 10, 11, 12, 14, 16, 18, 20, 24, 28, 32, 36, 40, 48, 56, 64, 72, 96, 128, 160, 200, 300, 400 };
    static constexpr int NSIZES = (int)(sizeof SIZES / sizeof SIZES[0]);
    FontDialog() {
        title = "Font"; w = 560; h = 440; aa = g_textAA; selPath = g_textFont;
        fsize.numeric = true; fsize.maxLen = 3; fsize.set(std::to_string(g_textSize));
        filter.focus = true; refilter(); scrollToSel();
        for (int i = 0; i < NSIZES; i++) if (SIZES[i] >= g_textSize) { sscroll = tmax(0, i - 3); break; }
    }
    IRect fFilter() const { return mkRect(bx() + 12, by() + 26, 330, 21); }
    IRect list() const { return mkRect(bx() + 12, by() + 52, 330, 228); }
    IRect fSize() const { return mkRect(bx() + 356, by() + 26, 70, 21); }
    IRect slist() const { return mkRect(bx() + 356, by() + 52, 70, 228); }
    IRect okBtn() const { return mkRect(bx() + w - 112, by() + 25, 100, 23); }
    IRect cancelBtn() const { return mkRect(bx() + w - 112, by() + 54, 100, 23); }
    IRect cSmooth() const { return checkRect(bx() + w - 112, by() + 96, "Smooth"); }
    IRect cCrisp() const { return checkRect(bx() + w - 112, by() + 116, "Crisp"); }
    IRect cVert() const { return checkRect(bx() + w - 112, by() + 146, "Vertical"); }
    IRect preview() const { return mkRect(bx() + 12, by() + 310, w - 24, h - 24 - 310 - 12); }
    int rows() const { return (list().h() - 4) / 16; }
    int size() const { return tclamp(atoi(fsize.text.c_str()), 4, 400); }
    void refilter() {
        const auto& F = installedFonts(); shown.clear(); std::string q = lowerStr(filter.text);
        for (int i = 0; i < (int)F.size(); i++) if (q.empty() || lowerStr(F[i].name).find(q) != std::string::npos) shown.push_back(i);
        scroll = tclamp(scroll, 0, tmax(0, (int)shown.size() - rows()));
    }
    int selRow() const { const auto& F = installedFonts(); for (int k = 0; k < (int)shown.size(); k++) if (F[shown[k]].path == selPath) return k; return -1; }
    void scrollToSel() { int r = selRow(); if (r < 0) return; if (r < scroll) scroll = r; if (r >= scroll + rows()) scroll = r - rows() + 1; }
    void pickRow(int k) { if (k < 0 || k >= (int)shown.size()) return; selPath = installedFonts()[shown[k]].path; scrollToSel(); }
    const TGlyph& glyph(u32 c) {
        if (faceKey != selPath) { faceKey = selPath; if (!loadFontFile(selPath, face)) loadFontFile("", face); }
        std::string key = selPath + "|" + std::to_string(size()) + (aa ? "a" : "c");
        if (key != cacheKey) { cache.clear(); cacheKey = key; }
        auto it = cache.find(c); if (it != cache.end()) return it->second;
        TGlyph& G = cache[c]; ttfRaster(face, c, (float)size(), aa, G); if (c == ' ' && G.adv <= 0) G.adv = size() / 3.f; return G;
    }
    void drawBody() override {
        const auto& F = installedFonts();
        drawText(bx() + 12, by() + 10, "Font:", C_TEXT); filter.draw(fFilter());
        drawText(fSize().x0, by() + 10, "Size (px):", C_TEXT); fsize.draw(fSize());
        IRect l = list(); fillRect(l.x0, l.y0, l.w(), l.h(), C_WHITE); bevelSunken(l.x0, l.y0, l.w(), l.h());
        IRect old = g_clip; setClip(mkRect(l.x0 + 2, l.y0 + 2, l.w() - 4, l.h() - 4));
        for (int i = 0; i <= rows(); i++) {
            int k = scroll + i; if (k >= (int)shown.size()) break;
            const FontEntry& e = F[shown[k]]; int y = l.y0 + 2 + i * 16; bool s = e.path == selPath;
            if (s) fillRect(l.x0 + 2, y, l.w() - 4, 16, C_SELBG);
            drawText(l.x0 + 6, y + 4, fitText(e.name, l.w() - 20), s ? C_WHITE : C_TEXT);
        }
        g_clip = old;
        if (shown.empty()) drawText(l.x0 + 10, l.y0 + 10, "(no fonts match)", C_GRAYTEXT);
        if ((int)shown.size() > rows()) { int th = tmax(10, l.h() * rows() / (int)shown.size()), ty = l.y0 + 2 + (l.h() - 4 - th) * scroll / tmax(1, (int)shown.size() - rows()); fillRect(l.x1 - 8, ty, 5, th, C_SHADOW); }
        IRect sl = slist(); fillRect(sl.x0, sl.y0, sl.w(), sl.h(), C_WHITE); bevelSunken(sl.x0, sl.y0, sl.w(), sl.h());
        setClip(mkRect(sl.x0 + 2, sl.y0 + 2, sl.w() - 4, sl.h() - 4));
        for (int i = 0; i <= rows(); i++) {
            int k = sscroll + i; if (k >= NSIZES) break; int y = sl.y0 + 2 + i * 16; bool s = SIZES[k] == size();
            if (s) fillRect(sl.x0 + 2, y, sl.w() - 4, 16, C_SELBG);
            drawText(sl.x0 + 6, y + 4, std::to_string(SIZES[k]), s ? C_WHITE : C_TEXT);
        }
        g_clip = old;
        drawButton(okBtn(), "OK", true, true); drawButton(cancelBtn(), "Cancel");
        drawCheck(cSmooth().x0, cSmooth().y0, "Smooth", aa); drawCheck(cCrisp().x0, cCrisp().y0, "Crisp", !aa);
        drawCheck(cVert().x0, cVert().y0, "Vertical", vert);
        // preview: the font at its real size (in the current colour on white), clipped to the box
        drawText(bx() + 12, preview().y0 - 16, "Preview:", C_TEXT);
        IRect p = preview(); fillRect(p.x0, p.y0, p.w(), p.h(), C_WHITE); bevelSunken(p.x0, p.y0, p.w(), p.h());
        setClip(mkRect(p.x0 + 2, p.y0 + 2, p.w() - 4, p.h() - 4));
        const TGlyph& H = glyph('H'); int capH = H.h ? -H.y0 : size() * 7 / 10;
        int base = p.y0 + (p.h() + capH) / 2; if (capH > p.h() - 8) base = p.y0 + 4 + capH;
        u32 ink = withA(g_fg, 255); if (((ink & 0xff) + (ink >> 8 & 0xff) + (ink >> 16 & 0xff)) > 700) ink = C_TEXT;
        float cx = (float)p.x0 + 8; std::string sample = "AaBbGgQq 0123 Hello!"; size_t i = 0;
        if (vert) {   // stacked letters, wrapping into the next column at the bottom of the box
            float sc = (float)size() / face.upem; int st = tmax(1, (int)lroundf((face.asc - face.desc) * sc * 0.82f)), cw = tmax(1, (int)lroundf(size() * 1.1f));
            int top = p.y0 + 4 + capH, row = 0, col = 0;
            while (i < sample.size()) {
                u32 c = utf8Next(sample, i); const TGlyph& G = glyph(c);
                int b2 = top + row * st; if (row > 0 && b2 - capH + st > p.y1) { col++; row = 0; b2 = top; }
                int mid = p.x0 + 8 + col * cw + cw / 2; if (mid - cw / 2 > p.x1) break;
                int gx = mid - (int)lroundf(G.adv / 2) + G.x0, gy = b2 + G.y0;
                for (int r = 0; r < G.h; r++) for (int k = 0; k < G.w; k++) { u8 a = G.cov[(size_t)r * G.w + k]; if (a) pblend(gx + k, gy + r, ink, a); }
                row++;
            }
            g_clip = old; return;
        }
        while (i < sample.size() && cx < p.x1) {
            u32 c = utf8Next(sample, i); const TGlyph& G = glyph(c); int gx = (int)lroundf(cx) + G.x0, gy = base + G.y0;
            for (int r = 0; r < G.h; r++) for (int k = 0; k < G.w; k++) { u8 a = G.cov[(size_t)r * G.w + k]; if (a) pblend(gx + k, gy + r, ink, a); }
            cx += G.adv;
        }
        g_clip = old;
    }
    void accept() {
        g_textFont = selPath; g_textSize = size(); g_textAA = aa; g_textVert = vert; closed = true; saveConfig();
    }
    void mouseDown(int x, int y, int b, bool dbl) override {
        if (b) return;
        if (fFilter().has(x, y)) { fsize.focus = false; filter.click(fFilter(), x, dbl); return; }
        if (fSize().has(x, y)) { filter.focus = false; fsize.click(fSize(), x, dbl); return; }
        IRect l = list(), sl = slist();
        if (l.has(x, y)) {
            int k = scroll + (y - l.y0 - 2) / 16; if (k < 0 || k >= (int)shown.size()) return;
            bool d2 = dbl || (k == lastIdx && g_now - lastClick < 0.45); lastIdx = k; lastClick = g_now;
            pickRow(k); if (d2) accept(); return;
        }
        if (sl.has(x, y)) { int k = sscroll + (y - sl.y0 - 2) / 16; if (k >= 0 && k < NSIZES) { fsize.set(std::to_string(SIZES[k])); if (dbl) accept(); } return; }
    }
    void mouseUp(int x, int y, int b) override {
        if (b) return;
        if (clickedIn(okBtn(), x, y)) accept(); else if (clickedIn(cancelBtn(), x, y)) cancel();
        else if (clickedIn(cSmooth(), x, y)) aa = true; else if (clickedIn(cCrisp(), x, y)) aa = false;
        else if (clickedIn(cVert(), x, y)) vert = !vert;
    }
    void wheel(float d) override {
        if (slist().has(g_m.x, g_m.y)) sscroll = tclamp(sscroll - (int)(d * 3), 0, tmax(0, NSIZES - rows()));
        else scroll = tclamp(scroll - (int)(d * 3), 0, tmax(0, (int)shown.size() - rows()));
    }
    void key(int k, int mods) override {
        if (k == K_ESC) { cancel(); return; }
        if (k == K_ENTER) { accept(); return; }
        if (k == K_TAB) { bool a = filter.focus; filter.focus = !a; fsize.focus = a; (a ? fsize : filter).selectAll(); return; }
        if ((k == K_UP || k == K_DOWN) && filter.focus) { int r = selRow(); pickRow(tclamp(r + (k == K_UP ? -1 : 1), 0, (int)shown.size() - 1)); return; }
        if ((k == K_UP || k == K_DOWN) && fsize.focus) { fsize.set(std::to_string(tclamp(size() + (k == K_UP ? 1 : -1), 4, 400))); fsize.selectAll(); return; }
        std::string before = filter.text;
        filter.key(k, mods); fsize.key(k, mods);
        if (filter.text != before) { refilter(); if (selRow() < 0 && !shown.empty()) pickRow(0); }
    }
    void chr(u32 c) override {
        std::string before = filter.text; filter.chr(c); fsize.chr(c);
        if (filter.text != before) { refilter(); scroll = 0; if (selRow() < 0 && !shown.empty()) pickRow(0); else scrollToSel(); }
    }
};
static void openFontDialog() { pushDialog(new FontDialog()); }

static const char* HELP_TEXT =
    "GGPaint: a paint program with layers and shader paints.\n"
    "\n"
    "Shader paints: pick one in the bottom row (Rainbow, Waves, Fire, ...). Every tool then paints with it and the paint stays animated in the picture. Click the selected one again, or the box at the left of that row, for plain colour. Patterns (left part of that row) work the same way.\n"
    "\n"
    "Layers are on the right: eye = show/hide, double-click a name to rename it, the slider sets the layer opacity.\n"
    "\n"
    "Keys: Ctrl+N new, Ctrl+O open, Ctrl+S save, Ctrl+Shift+S save as, Ctrl+Z undo, Ctrl+Y redo, Ctrl+A select all, Ctrl+D deselect, Ctrl+C / X / V copy / cut / paste, Del delete selection, arrows nudge a selection.\n"
    "Ctrl + / Ctrl - make the whole interface bigger or smaller. Ctrl+wheel zooms the picture, Ctrl+0 zoom to fit, Ctrl+1 actual size, Space or middle drag to pan, [ and ] brush size, X swap colours, Ctrl+Shift+N new layer, Ctrl+E merge down.\n"
    "Tools: P pencil, B brush, E eraser, F fill, I pick colour, T text, L line, R rectangle, O ellipse, S select, M shader brush, G gradient, A airbrush, Z magnifier.\n"
    "\n"
    "Save as .ggp to keep layers and animated paint. PNG and BMP save a flat picture with the shaders frozen in time. "
    "GIF saves one seamless loop: every shader repeats exactly every 4 seconds, which is 48 frames at 12 fps.";
