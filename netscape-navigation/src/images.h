// images.h - the Images folder, the folder "downloads" in it, and the Image Viewer. Whatever is taken from a web page lands in downloads.
// The pictures that are there from the start are the rows of MY_IMAGES: a file name, a subject the camera of ggeocities knows (or a
// motif, then it is a gif), and wishes for the camera as in web\photos.txt.
#pragma once

struct MyImage { const char *file, *what, *order, *seed; };   // seed: any word, another word is another picture. Without one it is the file name
static const MyImage MY_IMAGES[] = {
    { "cat_ok.jpg", "cat", "shaky hands", "cat_not_ok.jpg" }, { "cat_not_ok.jpg", "cat", "*", "cat_ok.jpg" }, { "my_thumb_4.jpg", "beach", "a finger" }, { "diet_day1.jpg", "food", "*", "sandwich_before.jpg" }, { "diet_day2.jpg", "food", "too dark", "sandwich_after.jpg" },
    { "computer_day1.jpg", "computer", "*" }, { "car_before_the_tree.jpg", "my car", "*" }, { "birthday_nobody_told_me.jpg", "birthday", "*" }, { "lens_cap_again.jpg", "accident", "*", "floor_accident2.jpg" }, { "dog_or_rug.jpg", "dog", "out of focus" },
    { "wedding_dont_send.jpg", "wedding", "heads cut off" }, { "whale_maybe.jpg", "boats", "*" }, { "snow_proof.jpg", "snow day", "*" }, { "bigfoot_real.jpg", "mountains", "out of focus" },
    { "dolphin_FINAL2.gif", "dolphin", "" }, { "frog.gif", "frog", "" }, { "lamp_do_not_look.gif", "lavalamp", "" },
};
static const int MY_IMAGES_N = (int)(sizeof MY_IMAGES / sizeof *MY_IMAGES);

static PicP myImage(int i) {
    const MyImage& q = MY_IMAGES[i]; Rng g(hashStr(q.seed ? q.seed : q.file)); const int cam = camKindOf(q.what);
    if (cam < 0) { Roll o; o.kind = KD_PICTURE; o.motif = o.motif2 = std::max(0, motifId(q.what)); o.own = o.plain = true; o.layout = 0; o.trend = trendId("homepage 96"); o.size = 5; return rollPic(g, o); }
    RollOpts o; o.year = 1; o.mishap = 1; Recipe r; r[R_KIND] = cam; for (int f : CAM_ORDER) if (f != R_KIND) rollCamField(r, f, o, g);
    r[R_CAM] = 1; r[R_STAMP] = 1; r[R_YEAR] = 0; r[R_GOOF] = 0; str wish = str(q.order) + ": -"; camOrder(r, wish); return camPic(r, false, 4);
}
// one of the two folders
struct ImageDir {
    bool downs; int size() const { return downs ? (int)GS.downs.size() : MY_IMAGES_N; }
    str name(int i) const { return downs ? GS.downs[i].name : str(MY_IMAGES[i].file); }
    PicP pic(int i) const { if (!downs) return myImage(i); const Down& d = GS.downs[i]; return d.shot.empty() ? POOL.get(d.r) : shotPic(d.shot); }
};
static int fileKB(const PicP& p) { auto g = p ? POOL.ready(p) : nullptr; return g ? (int)(g->file.size() / 1024) + 1 : 0; }

// ------------------------------------------------------------------ out of the browser, into the folder
static str downName(const PicP& p) {
    const int k = p->r[R_KIND]; str n = !p->alt.empty() && p->photo ? p->alt + "_screenshot" : k == KD_ICON || k == KD_ICON3D || k == KD_PICTURE ? MOTIFS[p->r[R_MOTIF]].name : smKind(k) ? "smiley" : KD_NAMES[k]; const str e = p->photo ? ".gif" : extOf(p->r);
    n = lower(n); for (char& c : n) if (!isalnum((u8)c)) c = '_'; auto had = [&](const str& s) { for (auto& d : GS.downs) if (d.name == s) return true; return false; };
    if (!had(n + e)) return n + e; for (int i = 2;; i++) { const str s = n + "_" + num(i) + e; if (!had(s)) return s; }
}
static bool downPic(const PicP& p) {
    if (!p || (p->photo && p->alt.empty())) return false; if (GS.downs.size() >= 300) { msg("Images", "The folder downloads is full. Throw something away first.", "floppy"); return false; }
    GS.downs.push_back({ downName(p), p->photo ? p->alt : str(), p->r }); saveState(); toast("Images\\downloads\\" + GS.downs.back().name); return true;
}

// ------------------------------------------------------------------ the viewer: to the left, to the right, and that is all
struct ViewerWin : Win {
    ImageDir dir = { false }; int at = 0; PicP pic; str file;
    ViewerWin() { title = "Image Viewer"; icon = "picture"; w = 560; h = 448; sizable = true; }
    void open(bool downs, int i) { dir = { downs }; at = i; load(); }
    void load() { const int n = dir.size(); if (!n) { dead = true; return; } at = (at % n + n) % n; pic = dir.pic(at); file = dir.name(at); title = file + " - Image Viewer"; }
    void run(Box c, bool act) override {
        if (!pic || at >= dir.size() || dir.name(at) != file) { load(); if (dead) return; }                    // somebody has thrown it away
        const Box b = { c.x + 2, c.y + 2, c.w - 4, c.h - 40 }; bevel(b.x, b.y, b.w, b.h, true, U_LO); const Box in = { b.x + 2, b.y + 2, b.w - 4, b.h - 4 };
        { ClipTo k(in); if (auto g = POOL.ready(pic)) {
            const float z = std::min(1.f, std::min(in.w / (float)g->w, in.h / (float)g->h)); const int whole = std::max(1, std::min({ 4, in.w / g->w, in.h / g->h })), pw = z < 1 ? (int)(g->w * z) : g->w * whole, ph = z < 1 ? (int)(g->h * z) : g->h * whole;
            blitTo(*g, frameOf(*g, g_now), in.x + (in.w - pw) / 2, in.y + (in.h - ph) / 2, pw, ph);
        } else ut(in.x + in.w / 2 - 24, in.y + in.h / 2 - 6, "Opening", 0xFFFFFF); }
        const int y = c.y + c.h - 32, mid = c.x + c.w / 2; int go = 0;
        for (int d = -1; d <= 1; d += 2) { const Box q = { d < 0 ? mid - 66 : mid + 2, y, 64, 26 }; if (button(q.x, q.y, q.w, q.h, "")) go = d; const int o = hot(q) && IN_.down, cx = q.x + 32 + o, cy = q.y + 13 + o; for (int i = 0; i < 8; i++) fillB(cx + d * (4 - i) - (d < 0), cy - i, 1, i * 2, CK_ARROW); fillB(d < 0 ? cx + 4 : cx - 12, cy - 3, 8, 6, CK_ARROW); }
        if (act) { if (keyHit(VK_LEFT)) go = -1; if (keyHit(VK_RIGHT)) go = 1; IN_.ch.clear(); }
        if (go) { sClick(); at += go; load(); }
    }
    static const u32 CK_ARROW = 0x000080;
};
static void viewImage(bool downs, int i) { showW<ViewerWin>()->open(downs, i); }

// ------------------------------------------------------------------ the folder
static void savePic(const PicP& p, bool down);
struct ImagesWin : Win {
    bool downs = false; int sel = -1, sc = 0; double last = -9999; PicP pre; str preOf;
    ImagesWin() { title = "Images"; icon = "images"; w = 640; h = 420; sizable = true; }
    void go(bool d) { downs = d; sel = -1; sc = 0; pre = nullptr; preOf.clear(); title = d ? "Images\\downloads" : "Images"; }
    void toss(int i) { if (i < 0 || i >= (int)GS.downs.size()) return; helperEvent("trash", GS.downs[i].name); GS.downs.erase(GS.downs.begin() + i); sel = -1; saveState(); }
    void run(Box c, bool act) override {
        const ImageDir dir = { downs }; const int extra = !downs, n = dir.size() + extra; if (sel >= n) sel = -1; const int img = sel - extra; const bool on = sel >= 0, folder = on && img < 0;   // the first thing in Images is the other folder
        if (on && !folder) { if (preOf != dir.name(img)) { preOf = dir.name(img); pre = dir.pic(img); } } else pre = nullptr, preOf.clear();
        const Box a = { c.x + 2, c.y + 2, c.w - 4, c.h - 40 }; bevel(a.x, a.y, a.w, a.h, true, U_PAPER); str what = !n ? "There is nothing to select." : "Select an item to view it."; if (folder) what = "downloads\n\n" + num((int)GS.downs.size()) + " images from the internet"; else if (pre) { const int kb = fileKB(pre); what = preOf + (kb ? "\n" + num(pre->w) + " x " + num(pre->h) + ", " + num(kb) + " KB" : ""); }
        sidePane({ a.x + 2, a.y + 2, 150, a.h - 4 }, downs ? "folder" : "images", downs ? "downloads" : "Images", what);
        if (pre) if (auto g = POOL.ready(pre)) { const float z = std::min(1.f, std::min(126.f / g->w, 110.f / g->h)); const int pw = std::max(1, (int)(g->w * z)), ph = std::max(1, (int)(g->h * z)), px_ = a.x + 77 - pw / 2, py = a.y + a.h - 16 - ph; bevel(px_ - 2, py - 2, pw + 4, ph + 4, true); blitTo(*g, frameOf(*g, g_now), px_, py, pw, ph); }
        const Box b = { a.x + 152, a.y + 2, a.w - 170, a.h - 4 }; const int cw = 108, ch = 74, cols = std::max(1, b.w / cw); if (hot(a)) sc -= IN_.wheel * 60; scrollbar({ a.x + a.w - 18, a.y + 2, 16, a.h - 4 }, (n + cols - 1) / cols * ch + 12, sc, this); int open = -1;
        { ClipTo k(b); if (!n) { ut(b.x + 16, b.y + 20, "Nothing here yet. The web is full of images."); ut(b.x + 16, b.y + 38, "Right-click one and download it."); }
          for (int i = 0; i < n; i++) {
            const int x = b.x + 4 + i % cols * cw, y = b.y + 10 + i / cols * ch - sc; if (y > b.y + b.h || y < b.y - ch) continue;
            drawIco(i < extra ? "folder" : "picture", x + cw / 2 - 18, y, 1, sel == i); str s = i < extra ? str("downloads") : swapAll(dir.name(i - extra), "_", " "); auto l = wrapText(UI(), s, cw - 6); if (l.size() > 2) { l[1] = fitText(UI(), l[1] + " " + l[2], cw - 6); l.resize(2); } if (i >= extra) { size_t at = 0; const str f = dir.name(i - extra); for (auto& q : l) { for (size_t j = 0; j < q.size() && at + j < f.size(); j++) if (q[j] == ' ' && f[at + j] == '_') q[j] = '_'; at += q.size() + 1; } }
            for (int q = 0; q < (int)l.size(); q++) { const int tw = textW(UI(), l[q]); if (sel == i) fillB(x + (cw - tw) / 2 - 2, y + 35 + q * 13, tw + 3, 13, U_SEL); ut(x + (cw - tw) / 2, y + 36 + q * 13, l[q], sel == i ? 0xFFFFFF : U_INK); }
            if (hot({ x, y, cw - 2, ch - 4 })) { if (IN_.press) { if (sel == i && g_now - last < 500) open = i; sel = i; last = g_now; } if (IN_.rpress && i >= extra) { sel = i; const int k2 = i - extra; const PicP p = dir.pic(k2); std::vector<MenuItem> m = { { "Open", [d = downs, k2] { viewImage(d, k2); } }, { "Use as wallpaper", p->photo ? std::function<void()>() : [p] { GS.paper = p->r; GS.hasPaper = true; saveState(); } }, { "Save as a real file", [p] { savePic(p, false); } } }; if (downs) { m.push_back({ "-" }); m.push_back({ "Throw away", [this, k2] { toss(k2); } }); } openMenu(IN_.mx, IN_.my, m); } }
        } }
        const int y = c.y + c.h - 32; if (button(c.x + 6, y, 100, 24, "Open", on) || (on && act && keyHit(VK_RETURN))) open = sel; if (button(c.x + 112, y, 100, 24, "Up", downs) || (downs && act && keyHit(VK_BACK))) { go(false); return; } if (button(c.x + 218, y, 100, 24, "Throw away", downs && on)) { toss(sel); return; }
        ut(c.x + 330, y + 6, num(dir.size()) + " images"); if (act) IN_.ch.clear(); if (open >= 0) { sClick(); if (open < extra) go(true); else viewImage(downs, open - extra); }
    }
};
