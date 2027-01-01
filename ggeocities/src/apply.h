// apply.h - changing a wall without rolling it again: one prop of the left side for everything on it, own sizes, and the editor for every text in a picture. Included inside struct App.
#pragma once
    // ---- one prop of the left side for the wall that is there. Everything else about each picture stays; the wall from before goes to Undo.
    enum { AP_TEXT = 1000, AP_OWN, AP_WEIGHT, AP_SRC }; int applied = 0;
    void putField(ItemP& it, int f) {   // gives one picture a new value for one knob, rolled by the left side
        bool lk[R_N + 1]; std::fill(lk, lk + R_N + 1, true); const int k = f == AP_TEXT ? (int)R_N : f; if (k != R_KIND && k != R_TREND && k != R_N && !fieldUsed(it->r, k)) return; lk[k] = false;
        const Recipe q = rollRecipe(opt, rng, &it->r, lk); if (f == AP_TEXT) { it->r.text = q.text; const int m_ = kindMode(it->r[R_KIND]); if (m_ != 11 && m_ != 20 && m_ != 23) it->r.text2 = q.text2; return; }
        const ItemP was = sel; sel = it; const Recipe n = with(f, q[f]); sel = was; it->r = n;
    }
    int apply(const std::vector<int>& fs, const std::function<bool(const Recipe&)>& fits = nullptr) {
        syncOpt(); bool mine[R_N + 1]; memcpy(mine, lock, sizeof lock); std::vector<ItemP> n; int done = 0, kept = 0, held = 0; ItemP now = sel; bool weigh = false;
        for (auto& i : wall) {
            if (i->keep) { kept++; n.push_back(i); continue; } if (fits && fits(i->r)) { n.push_back(i); continue; } auto it = std::make_shared<Item>(); { std::lock_guard<std::mutex> l(m); *it = *i; } it->ver = 0; bool any_ = false;
            for (int f : fs) { if (f == AP_WEIGHT) { any_ = weigh = true; continue; } if (f == AP_SRC) { it->r.text2 = g_picSrc; continue; } if (f == AP_OWN) { giveOwn(it->r, num(ownW[mode]), num(ownH[mode])); continue; } const int k = f == AP_TEXT ? (int)R_N : f; if (i == sel && mine[k]) { held++; continue; } memset(lock, 0, sizeof lock); putField(it, f); memcpy(lock, mine, sizeof lock); }
            if (!any_ && recKey(it->r) == recKey(i->r)) { n.push_back(i); continue; } it->was = it->g; it->g = nullptr; done++; if (i == sel) now = it; n.push_back(it);
        }
        applied = done; if (!done) { say(kept == (int)wall.size() && kept ? "Everything here is kept, so it stays as it is" : held ? "That knob is locked on this one" : "The whole wall is like that already"); return 0; }
        { std::lock_guard<std::mutex> l(m); jobs.clear(); } const int sc = scroll; setWall(n); scroll = sc; sel = now; for (auto& i : wall) if (!i->g) queue(i); say("Applied to " + std::to_string(done) + " of " + std::to_string(wall.size()) + (kept ? ", the kept ones stay" : "") + ". Undo takes it back"); (void)weigh; return done;
    }
    static const int APW = 40; int applyAt[16][2] = {};   // where the buttons are, for the self-test
    bool applyBtn(int id, int x, int y, int h = 15, const char* tp = "Gives this to the wall that is there. Nothing else about it changes, and Undo takes it back.") { if (id < 16) { applyAt[id][0] = x; applyAt[id][1] = y; } return button(x, y, APW, h, "Apply", tp); }
    // a select of the left side with its button
    void selectA(int id, int x, int y, int lw, int w, const char* label, int& v, const std::vector<std::string>& names, const std::vector<int>& fs) { select(id, x, y, lw, w - APW - 3, label, v, names); if (applyBtn(id, x + w - APW, y)) apply(fs); }
    void ticksA(int id, int w, int yy, const std::vector<int>& fs, const std::function<bool(const Recipe&)>& fits) { if (applyBtn(id, w - 62 - APW, yy, 14, "Rolls this again for everything on the wall that is not ticked. The rest stays as it is.")) apply(fs, fits); }
    void kindsA(int yy) { ticksA(6, 238, yy, { R_KIND }, [this](const Recipe& r) { return opt.kinds[r[R_KIND]] != 0; }); }
    static bool thingOn(const std::vector<u8>& v, const Recipe& r) { const int c = r[R_OBJ] < NICO ? (int)ICOBJ[r[R_OBJ]].cat : (int)IC_CLIP; return !fieldUsed(r, R_OBJ) || c >= (int)v.size() || v[c]; }
    int wordsA(int x, int y, int iw, const char* hint) { head(x, y, iw, "Your words"); field(1, x, y, iw - APW - 3, words, hint); if (applyBtn(10, x + iw - APW, y + 1, 15, "Puts these words on the wall that is there, or new ones from the dice when this is empty.")) apply({ AP_TEXT }); return ownRow(x, y + 20, iw); }
    // ---- own sizes
    std::string ownW[NMODE], ownH[NMODE], selW, selH; static int num(const std::string& s) { return s.empty() ? 0 : std::min(99999, atoi(s.c_str())); }
    static void giveOwn(Recipe& r, int w, int h) { if (kindMode(r[R_KIND]) == 23) return; r.cw = r.ch = 0; if (w < 1 && h < 1) return; if (w < 1 || h < 1) { const Size z = recipeSize(r); if (w < 1) w = std::max(1, h * z.w / std::max(1, z.h)); else h = std::max(1, w * z.h / std::max(1, z.w)); } ownClamp(w, h); r.cw = w; r.ch = h; }   // one number is enough, the other follows the usual shape
    bool numField(int id, int x, int y, int w, std::string& s, const char* hint) { if (focus == id) { std::string o; for (char c : chars) if (c == 8 || (c >= '0' && c <= '9')) o += c; chars = o; } return field(id, x, y, w, s, hint, 4); }
    int ownRow(int x, int y, int iw) {
        if (mode == 23) return y; text(x, y + 4, "Own size", 0); const bool o = over(x, y, iw - APW - 4, 17); numField(12, x + 62, y, 46, ownW[mode], "w"); text(x + 113, y + 4, "x", 0); numField(13, x + 124, y, 46, ownH[mode], "h"); if (o) tip = "Any size from 8 to 2000. Empty is the usual one, one number alone keeps the shape. It counts for every roll.";
        if (applyBtn(11, x + iw - APW, y + 1, 15, "Gives the wall that is there this size. Both empty: everything back to its usual size.")) apply({ AP_OWN }); return y + 21;
    }
    void setOwnSel() { if (!sel) return; const Recipe was = sel->r; giveOwn(sel->r, num(selW), num(selH)); focus = 0; if (was.cw != sel->r.cw || was.ch != sel->r.ch) edited(R_SIZE); say(sel->r.cw ? "Now " + std::to_string(sel->r.cw) + " x " + std::to_string(sel->r.ch) + " pixels" : "Back to its usual size"); }
    int ownSel(int ix, int y, int iw, int lw) {   // the same for the selected one, and the way into the text editor
        if (mode != 23) {
            if (focus != 14 && focus != 15) { selW = sel->r.cw ? std::to_string(sel->r.cw) : ""; selH = sel->r.cw ? std::to_string(sel->r.ch) : ""; } text(ix, y + 4, "own size", 0); if (over(ix, y, lw + 90, 17)) tip = "Any size from 8 to 2000. Empty is the usual one, one number alone keeps the shape.";
            numField(14, ix + lw, y, 42, selW, "w"); text(ix + lw + 46, y + 4, "x", 0); numField(15, ix + lw + 56, y, 42, selH, "h"); if (button(ix + lw + 101, y + 1, 30, 15, "Set", "Draws it again with this size (Enter)")) setOwnSel();
        }
        if (button(mode == 23 ? ix + lw : ix + lw + 134, y + 1, mode == 23 ? 98 : iw - lw - 134, 15, "Texts", "Every text in this one, ready to be changed. Nothing is rolled again (E)", edOpen ? 0xFFFF00 : 0xC0C0C0)) { if (edOpen) closeEdit(); else openEdit(); } return y + 20;
    }
    // ---- every text in the selected picture
    bool edOpen = false, edTaken = false; int edTop = 0, edShown = 1, edList0[3] = {}; std::vector<Seen> edRows; std::string edFor;
    void openEdit() { if (!sel) { say("Click one first"); return; } closePicker(); bigOpen = false; edOpen = true; edFor.clear(); edRows.clear(); edTop = 0; focus = 0; } void closeEdit() { edOpen = false; if (focus >= 100) focus = 0; }
    static u32 bare(const Recipe& r) { Recipe q = r; q.edits.clear(); const std::string k = recKey(q); return crc32((const u8*)k.data(), k.size()); }
    void setEdit(const Seen& q, const std::string& b) { auto& e = sel->r.edits; for (size_t i = 0; i < e.size(); i++) if (e[i].a == q.s) { if (b == q.s) e.erase(e.begin() + i); else e[i].b = b; edited(R_N); return; } if (b != q.s) { Edit1 n; n.a = q.s; n.b = b; n.typed = q.typed; e.push_back(n); edited(R_N); } }
    void drawEdit(int x, int y, int w, int h, double t) {
        if (!sel) { closeEdit(); return; } std::shared_ptr<Gif> g; { std::lock_guard<std::mutex> l(m); g = sel->g; } Recipe q = sel->r; q.edits.clear(); const std::string key_ = recKey(q); if (key_ != edFor) { edFor = key_; edTaken = false; edRows.clear(); edTop = 0; if (focus >= 100) focus = 0; }
        if (!edTaken && g && g->bare == bare(sel->r)) { edTaken = true; edRows = g->words; for (auto& e : sel->r.edits) { bool in = false; for (auto& r : edRows) in |= r.s == e.a; if (!in) edRows.push_back({ e.a, e.typed }); } }
        noClip(); const int X = x + 8, Y = y + 8, pw = w - 16, n = (int)edRows.size(), RH = 20, room = std::max(90, h - 92 - std::min(std::max(n, 4), 14) * RH), big = g ? clampv(std::min((pw - 24) / std::max(1, g->w), (room - 12) / std::max(1, g->h)), 1, 3) : 1, vh = clampv(g ? g->h * big + 12 : 160, 90, room), ph = std::min(h - 16, vh + 64 + std::max(n, 4) * RH); bev(X, Y, pw, ph, false); int yy = Y + 4; head(X + 4, yy, pw - 8, "Texts"); bool shut = button(X + pw - 20, Y + 6, 13, 12, "x", "Back to the wall (Esc)");
        const int vx = X + 8, vw = pw - 16; bev(vx, yy, vw, vh, true, 0x606068); clip(vx + 2, yy + 2, vx + vw - 2, yy + vh - 2); for (int j = 0; j < vh; j += 8) for (int i = (j / 8 & 1) * 8; i < vw; i += 16) box(vx + 2 + i, yy + 2 + j, 8, 8, 0x707078); if (g) { const int k = std::min(3, std::min((vw - 8) / std::max(1, g->w), (vh - 8) / std::max(1, g->h))); if (k >= 1) blitGif(*g, frameAt(*g, t), vx + (vw - g->w * k) / 2, yy + (vh - g->h * k) / 2, k, 1, g->h); else blitFit(*g, frameAt(*g, t), vx + 4, yy + 4, vw - 8, vh - 8); } noClip(); yy += vh + 6;
        text(vx, yy + 5, !edTaken ? "Drawing it, one moment" : n ? (n == 1 ? std::string("1 text. Click it and type,") : std::to_string(n) + " texts. Click one and type,") + " an empty line takes it out of the picture." : "There is no text in this one.", 0x404040, vw - 200); if (button(vx + vw - 190, yy, 108, 18, "All as it was", "Takes back every change to its texts")) { if (!sel->r.edits.empty()) { sel->r.edits.clear(); edited(R_N); } } if (button(vx + vw - 78, yy, 78, 18, "Done", "Back to the wall (Esc)")) shut = true; yy += 23;
        const int lh = Y + ph - 6 - yy, rows = std::max(1, lh / RH), most = std::max(0, n - rows), lw = clampv(vw * 36 / 100, 60, 320), fx = vx + lw + 6, fw = vw - lw - 6 - 24 - 14; edShown = rows; if (wheel && over(x, y, w, h)) { edTop -= wheel * 3; wheel = 0; } edTop = clampv(edTop, 0, most); edList0[0] = fx; edList0[1] = yy; edList0[2] = RH;
        for (int k = edTop; k < std::min(n, edTop + rows); k++) {
            const int ry = yy + (k - edTop) * RH; const Seen& s = edRows[k]; const Edit1* e = nullptr; for (auto& c : sel->r.edits) if (c.a == s.s) e = &c; std::string v = e ? e->b : s.s; text(vx + 2, ry + 4, edPrint(s.s), e ? 0x0000A0 : 0x606060, lw - 4); if (over(vx, ry, lw, RH - 2)) tip = edPrint(s.s) + (s.typed ? "  (typed out letter by letter)" : "");
            if (field(100 + k, fx, ry, fw, v, "nothing", 300)) { const Seen c = s; setEdit(c, v); break; } if (e && button(fx + fw + 4, ry + 1, 18, 15, "<", "As it was")) { const Seen c = s; setEdit(c, c.s); break; }
        }
        if (most) { const int bx = vx + vw - 12, bh = rows * RH, th_ = std::max(20, bh * rows / n); bev(bx, yy, 12, bh, true, 0xE0E0E0); bev(bx, yy + (bh - th_) * edTop / most, 12, th_, false); if (press && over(bx, yy, 12, bh)) { press = false; edTop = clampv((my - yy - th_ / 2) * most / std::max(1, bh - th_), 0, most); } }
        if (press && over(x, y, w, h)) { press = false; if (focus >= 100) focus = 0; if (!over(X, Y, pw, ph)) shut = true; } if (shut) closeEdit();
    }
    void editNext(int d) { const int n = (int)edRows.size(); if (!n) return; const int k = clampv(focus >= 100 ? focus - 100 + d : 0, 0, n - 1); focus = 100 + k; if (k < edTop) edTop = k; if (k >= edTop + edShown) edTop = k - edShown + 1; }
    bool applyKey(int k) {   // the keys of these fields; true when one was for them
        if (focus >= 100) { if (k == VK_ESCAPE) focus = 0; else if (k == VK_RETURN || k == VK_DOWN || k == VK_TAB) editNext(1); else if (k == VK_UP) editNext(-1); else if (k == 'V' && ctrl) paste(); return true; }
        if (focus >= 12 && focus <= 15) { if (k == VK_TAB) focus ^= 1; else if (k == VK_RETURN) { if (focus < 14) { focus = 0; apply({ AP_OWN }); } else setOwnSel(); } else if (k == VK_ESCAPE) focus = 0; else if (k == 'V' && ctrl) paste(); return true; }
        if (focus) return false; if (k == 'E') { if (edOpen) closeEdit(); else openEdit(); return true; } if (edOpen && k == VK_ESCAPE) { closeEdit(); return true; } if (edOpen && (k == VK_TAB || k == VK_DOWN)) { editNext(0); return true; } return false;
    }
