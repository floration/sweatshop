// editor.h - the level editor (goochie: place enemy spawns, events, pickups, treasure chests and jellyfish on a timeline,
// "kinda like keyframing stuff", easy and intuitive), and the world map's node editor.
//  LEVEL tab: a palette on the left, a preview of the play area in the middle, the keyframe's settings on the right, and
//    the timeline along the bottom: one lane per kind of thing. Click a lane to drop a keyframe at that moment, drag it to
//    retime it, right-click it to delete it, drag it about in the preview to place it. Space test-flies from the playhead.
//  WORLD MAP tab: the overworld in 3D. Move nodes, chain new ones on, link and unlink paths, choose each node's level,
//    move and reshape the islands.
// Everything saves next to the exe in levels\ (and is saved for you when you leave the editor or test-fly).
// Included by main.cpp after world.h; uses main's input globals.
#pragma once

static const vec3 EV_COL[EV_N] = { { 1, .45f, .35f }, { 1, .25f, .55f }, { .4f, .95f, 1 }, { 1, .82f, .25f }, { .7f, .65f, .95f }, { .55f, 1, .6f }, { 1, .95f, .7f }, { 1, .62f, .2f }, { 1, .35f, .1f }, { 1, 1, 1 } };
static const int LANE_DEFAULT[EV_TRACKS] = { EV_ENEMY, EV_JELLY, EV_CHEST, EV_PILLARS, EV_TALK, EV_END };
static Col CV(vec3 v, float a = 1) { return C(v.x, v.y, v.z, a); }

struct Editor {
    int tab = 0;                     // 0 the level timeline, 1 the world map
    World* w = nullptr; MapProgress* prog = nullptr;
    // ---- the level tab
    int node = -1; LevelDef lv; bool dirty = false; std::vector<LevelDef> hist;
    int sel = -1, brush = EV_ENEMY; float view0 = -1, pps = 12, playhead = 0;
    int drag = 0; float dragT0 = 0, dragGrab = 0;   // 1 a keyframe, 2 the playhead, 3 a keyframe in the preview, 4 a map node, 5 an island
    int typing = 0; std::string tbuf;                 // 1 the level's name, 2 a keyframe's text, 3 a node's name, 4 a node's file
    char msg[120] = {}; float msgT = 0; float t = 0;
    // ---- the map tab
    MapCam mc; int mSel = -1, mIsl = -1, mPalm = -1, tool = 0, linkFrom = -1; std::vector<int> islPalms; float rotGrab = 0; bool mDirty = false; std::vector<World> mhist; float gx0 = 0, gz0 = 0; bool panning = false; float panX = 0, panY = 0;
    bool wantPlay = false; float playFrom = 0;        // main.cpp picks these up to test-fly
    bool wantExit = false;

    void say(const char* f, ...) { va_list a; va_start(a, f); vsnprintf(msg, sizeof msg, f, a); va_end(a); msgT = 3; }
    void mark() { hist.push_back(lv); if (hist.size() > 80) hist.erase(hist.begin()); dirty = true; }
    void mmark() { mhist.push_back(*w); if (mhist.size() > 40) mhist.erase(mhist.begin()); mDirty = true; }
    bool editable() const { return node >= 0 && node < (int)w->nodes.size() && w->nodes[node].lv == LV_FILE; }
    void saveLv() { if (!editable()) return; if (!w->nodes[node].file[0]) snprintf(w->nodes[node].file, sizeof w->nodes[node].file, "level_%d", node); lv.sort(); if (saveLevel(lv, w->nodes[node].file)) { dirty = false; say("saved levels\\%s.lvl", w->nodes[node].file); } else say("couldn't save!"); }
    void saveMap() { if (saveWorld(*w)) { mDirty = false; say("saved levels\\world.map"); } }
    void autosave() { if (dirty) saveLv(); if (mDirty) saveMap(); }
    void openNode(int k) {
        if (dirty) saveLv(); node = k; hist.clear(); sel = -1; playhead = 0; drag = 0; typing = 0;
        if (editable()) { nodeLevel(*w, k, lv); if (!lvExists(w->nodes[k].file)) say("a placeholder level: change anything and it's yours"); }
        else lv = LevelDef();
        view0 = -1; pps = tmax(6.0f, tmin(40.0f, (UI_W - 140 - 20) / (lv.length + 6)));
    }
    void enter(World* ww, MapProgress* pp, int atNode) {
        w = ww; prog = pp; wantPlay = wantExit = false; t = 0;
        if (node < 0 || node >= (int)w->nodes.size()) { node = -1; for (int k = atNode; k < (int)w->nodes.size() && node < 0; k++) if (w->nodes[k].lv == LV_FILE) node = k; for (int k = 0; k < (int)w->nodes.size() && node < 0; k++) if (w->nodes[k].lv == LV_FILE) node = k; }
        if (node >= 0) { int k = node; node = -1; openNode(k); }
        mc.focus = atNode >= 0 && atNode < (int)w->nodes.size() ? V(w->nodes[atNode].x, 0, w->nodes[atNode].z) : V(0, 0, 0); mc.dist = 110;
    }
    int cycleNode(int dir) { int N = (int)w->nodes.size(); for (int s = 1; s <= N; s++) { int k = ((node < 0 ? 0 : node) + dir * s + N * 4) % N; if (w->nodes[k].lv != LV_START) return k; } return node; }

    // ---------------------------------------------------------------- little widgets
    Ui* u = nullptr; float cx = 0, cy = 0; bool click = false, rclick = false, used = false;
    bool in(float x, float y, float ww, float hh) const { return cx >= x && cx < x + ww && cy >= y && cy < y + hh; }
    void txt(float x, float y, Col c, int align, const char* f, ...) {
        char b[300]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a);
        u->pf = &g_pfEd; u->shadowOv = 1; float wd = (float)Ui::width(b, 1, &g_pfEd); u->text(x - (align == 1 ? floorf(wd / 2) : align == 2 ? wd : 0), y, b, c); u->pf = &g_pf; u->shadowOv = -1;
    }
    float capE() const { return (float)g_pfEd.cap; }
    void panel(float x, float y, float ww, float hh, Col edge = C(.95f, .5f, .35f, .9f)) { u->rect(x + 3, y + 3, ww, hh, C(0, 0, 0, .45f)); u->rect(x, y, ww, hh, edge); u->rect(x + 1, y + 1, ww - 2, hh - 2, C(.04f, .04f, .10f, .9f)); }
    bool button(float x, float y, float ww, float hh, const char* label, bool on = false, Col tint = C(.95f, .55f, .3f)) {
        bool hov = in(x, y, ww, hh);
        u->rect(x, y, ww, hh, on ? tint : hov ? C(.6f, .6f, .85f) : C(.3f, .3f, .45f));
        u->rect(x + 1, y + 1, ww - 2, hh - 2, on ? fade(tint, .55f) : hov ? C(.18f, .18f, .32f, .95f) : C(.09f, .09f, .16f, .95f));
        txt(x + ww * .5f, y + floorf((hh - capE()) * .5f), on ? WHITE : hov ? C(1, .95f, .8f) : C(.85f, .85f, .92f), 1, "%s", label);
        if (hov && click && !used) { used = true; snd(S_UI, .2f); return true; } return false;
    }
    void snd(int s, float v) { extern void edSound(int, float); edSound(s, v); }
    // a row: label on the left, the value in the middle, < and > to step it. Returns -1, 0 or +1
    int stepper(float x, float y, float ww, const char* label, const char* val) {
        const float h = 22, bw = 22; txt(x, y + floorf((h - capE()) * .5f), C(.7f, .72f, .85f), 0, "%s", label);
        float vx = x + ww * .38f, vw = ww - (vx - x);
        int r = 0; if (button(vx, y, bw, h, "<")) r = -1; if (button(x + ww - bw, y, bw, h, ">")) r = 1;
        txt(vx + vw * .5f, y + floorf((h - capE()) * .5f), WHITE, 1, "%s", val);
        if (r == 0 && in(vx + bw, y, vw - 2 * bw, h) && !used) { if (click) { used = true; r = 1; } else if (rclick) { used = true; r = -1; } }   // click the value itself: next, right-click: back
        return r;
    }
    // a text field: click to type into it, enter to keep, esc to drop
    bool field(float x, float y, float ww, const char* label, const char* val, int which) {
        const float h = 22; txt(x, y + floorf((h - capE()) * .5f), C(.7f, .72f, .85f), 0, "%s", label);
        float vx = x + ww * .38f, vw = ww - (vx - x); bool hov = in(vx, y, vw, h), on = typing == which;
        u->rect(vx, y, vw, h, on ? C(.4f, 1, .7f) : hov ? C(.6f, .6f, .85f) : C(.3f, .3f, .45f)); u->rect(vx + 1, y + 1, vw - 2, h - 2, C(.02f, .02f, .06f, .95f));
        std::string s = on ? tbuf + (fmodf(t, .8f) < .45f ? "_" : " ") : std::string(val);
        while (s.size() > 1 && Ui::width(s.c_str(), 1, &g_pfEd) > vw - 10) s.erase(0, 1);
        txt(vx + 5, y + floorf((h - capE()) * .5f), on ? C(.6f, 1, .8f) : WHITE, 0, "%s", s.c_str());
        if (hov && click && !used && !on) { used = true; if (which <= 2) mark(); else mmark(); typing = which; tbuf = val; return true; } return false;
    }

    // ---------------------------------------------------------------- the level tab
    float tlX0() const { return 140; } float tlX1() const { return UI_W - 12; }
    float tlY0() const { return UI_H - 236; } float laneH() const { return 30; } float rulerH() const { return 24; }
    float tX(float tt) const { return tlX0() + (tt - view0) * pps; }
    float xT(float x) const { return view0 + (x - tlX0()) / pps; }
    float laneY(int k) const { return tlY0() + rulerH() + k * laneH(); }
    int keyAt(float x, float y) const {
        int best = -1; float bd = 11;
        for (size_t i = 0; i < lv.ev.size(); i++) { const LvEvent& e = lv.ev[i]; float ex = tX(e.t), ey = laneY(evTrack(e.type)) + laneH() * .5f; if (fabsf(y - ey) > laneH() * .5f) continue; float d = fabsf(x - ex); if (d < bd) { bd = d; best = (int)i; } }
        return best;
    }
    void addKey(int type, float at) {
        mark(); LvEvent e = makeEvent(type, at);
        if (sel >= 0 && sel < (int)lv.ev.size() && lv.ev[sel].type == type && type != EV_END) { float tt = e.t; e = lv.ev[sel]; e.t = tt; }   // like the selected one: quick to lay down a run of the same
        if (type == EV_END) { for (size_t i = 0; i < lv.ev.size();) if (lv.ev[i].type == EV_END) lv.ev.erase(lv.ev.begin() + i); else i++; lv.length = at; }
        lv.ev.push_back(e); lv.sort(); for (size_t i = 0; i < lv.ev.size(); i++) if (lv.ev[i].t == e.t && lv.ev[i].type == e.type) sel = (int)i;
        if (at > lv.length - 2 && type != EV_END) lv.length = at + 6;
    }
    void delKey(int i) { if (i < 0 || i >= (int)lv.ev.size()) return; mark(); lv.ev.erase(lv.ev.begin() + i); sel = -1; }
    int resort(int i) { LvEvent e = lv.ev[i]; lv.sort(); for (size_t k = 0; k < lv.ev.size(); k++) if (!memcmp(&lv.ev[k], &e, sizeof e)) return (int)k; return -1; }

    // the preview: the play area face on. x -13..13, y -6..9 (the crab flies x -8.5..8.5, y -4.2..5.2)
    float pvX, pvY, pvW, pvH, pvS, pvCx, pvCy;
    void pvSetup(float x, float y, float ww, float hh) { pvX = x; pvY = y; pvW = ww; pvH = hh; pvS = tmin(ww / 27.0f, hh / 15.5f); pvCx = x + ww * .5f; pvCy = y + hh * .5f + 1.5f * pvS; }
    float px_(float wx) const { return pvCx + wx * pvS; } float py_(float wy) const { return pvCy - wy * pvS; }
    bool hasPos(int type) const { return type == EV_ENEMY || type == EV_BOSS || type == EV_JELLY || type == EV_CHEST; }
    void pvEvent(const LvEvent& e, float a, bool selected) {
        Col c = CV(EV_COL[e.type], a); float s = pvS;
        switch (e.type) {
        case EV_ENEMY: { int n = clampi(e.b, 1, 14);
            for (int i = 0; i < n; i++) { vec3 o = Game::formOffset(clampi(e.c, 0, F_NF - 1), i, n, 0); float x = px_(e.x + o.x), y = py_(e.y + o.y), r = tmax(3.0f, s * .45f);
                u->rect(x - r - 1, y - r - 1, 2 * r + 2, 2 * r + 2, C(0, 0, 0, .6f * a)); u->rect(x - r, y - r, 2 * r, 2 * r, c); }
            static const float EX[5][2] = { { 0, 0 }, { -1, 0 }, { 1, 0 }, { 0, 1 }, { 0, -1 } }; int en = clampi(e.d, 0, 4);
            if (en > 0) { float x0 = px_(e.x) + EX[en][0] * 6.5f * s, y0 = py_(e.y) - EX[en][1] * 4.5f * s; u->line(x0, y0, px_(e.x) + EX[en][0] * 2.5f * s, py_(e.y) - EX[en][1] * 2 * s, 2, fade(c, .6f)); }
            else u->ring(px_(e.x), py_(e.y), s * 4.5f, 1.5f, fade(c, .3f), 28);
            if (selected) txt(px_(e.x), py_(e.y) - s * 4 - capE() - 4, c, 1, "%d %s  %s", n, enemyKindName(e.a), ENTRY_KIND[en]); } break;
        case EV_BOSS: u->ring(px_(e.x), py_(e.y), s * 3, s * 1.2f, c, 24); txt(px_(e.x), py_(e.y) - capE() * .5f, c, 1, "BOSS"); break;
        case EV_JELLY: { int n = e.a == 0 ? 1 : clampi(e.b, 1, 16); u32 sd = 77;
            for (int k = 0; k < n; k++) { float x = e.x, y = e.y;
                if (e.a == 1) { x += k * .25f; y += k * .12f; } else if (e.a == 2) { float an = k * 2 * PI / n; x += cosf(an) * 2.4f; y += sinf(an) * 2.4f; } else if (e.a == 3) { x += (rnd01(sd) - .5f) * 3.6f; y += (rnd01(sd) - .5f) * 3.2f; }
                u->ring(px_(clampf(x, -PX, PX)), py_(clampf(y, PY0 + .3f, PY1 - .3f)), s * .55f, 2, c, 12); } } break;
        case EV_CHEST: { float xs[2] = { -19, 19 }; int nx = e.x == 0 ? 2 : 1; if (e.x != 0) xs[0] = e.x;
            for (int k = 0; k < nx; k++) { float x = px_(clampf(xs[k], -13, 13)), y = py_(-5.2f); u->rect(x - s * .9f, y - s * .7f, s * 1.8f, s * 1.4f, fade(c, e.x == 0 ? .5f : 1)); u->rect(x - s * .9f, y - s * .15f, s * 1.8f, 2, C(.3f, .15f, .05f, a)); } } break;
        case EV_PILLARS: for (int k = 0; k < SLOTS; k++) { int kind = pillarSlot(e.a, k); if (!kind) continue; float x = px_(Game::slotX(k)); u->rect(x - s * 1.2f, py_(9), s * 2.4f, py_(-6) - py_(9), kind == 2 ? C(.85f, .55f, .3f, .7f * a) : C(.45f, .48f, .6f, .75f * a));
                if (kind == 2) for (int j = 0; j < 5; j++) u->line(x - s * .8f, py_(8 - j * 3), x + s * .7f, py_(6.5f - j * 3), 1.5f, C(.3f, .15f, .05f, a)); } break;
        case EV_TALK: { float x = pvX + 10, y = pvY + 10; u->rect(x, y, pvW * .62f, capE() * 2 + 14, C(0, 0, 0, .6f * a)); txt(x + 6, y + 5, CV(WHO_COL[clampi(e.a, 0, W_N - 1)], a), 0, "%s", WHO_NAME[clampi(e.a, 0, W_N - 1)]); txt(x + 6, y + 9 + capE(), C(1, 1, 1, a), 0, "%s", e.text); } break;
        case EV_BANNER: txt(pvCx, pvY + pvH * .22f, fade(ORANGE, a), 1, "%s", e.text); break;
        case EV_SPAWN: u->ring(px_(e.x), py_(1), s * 2, 2, c, 18); txt(px_(e.x), py_(1) - capE() * .5f, c, 1, "%s", HZ_NAME[clampi(e.a, 0, HZ_N - 1)]); break;
        case EV_GOLEM: u->rect(px_(0) - 1, py_(8), 2, py_(-6) - py_(8), fade(c, .6f)); for (int k = 1; k < 3; k++) u->rect(px_(-PX), py_(PY0 + k * (PY1 - PY0) / 3), px_(PX) - px_(-PX), 2, fade(c, .6f)); txt(px_(0), py_(7), c, 1, "MAGMA GOLEM"); break;
        default: txt(pvCx, pvCy - capE(), C(1, 1, 1, a), 1, "THE END"); break;
        }
    }
    void levelTab() {
        const float W = UI_W, H = UI_H, cE = capE();
        // top bar: which level, its name, theme, length, save, play
        float y = 52;
        if (button(12, y, 30, 26, "<")) openNode(cycleNode(-1));
        { const char* nm = node >= 0 ? w->nodes[node].name : "(no level)"; float bw = 230; u->rect(46, y, bw, 26, C(.3f, .3f, .45f)); u->rect(47, y + 1, bw - 2, 24, C(.06f, .06f, .12f, .95f)); txt(46 + bw / 2, y + floorf((26 - cE) / 2), ORANGE, 1, "%s", nm); }
        if (button(280, y, 30, 26, ">")) openNode(cycleNode(1));
        if (!editable()) {
            float bx = W * .5f - 260, by = H * .3f; panel(bx, by, 520, 150);
            if (node >= 0) { const WNode& n = w->nodes[node]; txt(bx + 260, by + 18, ORANGE, 1, "%s", n.name); txt(bx + 260, by + 18 + cE * 2, WHITE, 1, "%s", n.lv == LV_START ? "this is where you start: there's no level here" : "a built-in level: the game lays this one out itself");
                if (n.lv >= 0 && button(bx + 100, by + 100, 320, 30, "MAKE IT A TIMELINE LEVEL")) { WNode& m = w->nodes[node]; int th = m.lv; m.lv = LV_FILE; char f[32]; snprintf(f, sizeof f, "%s", m.name); for (char* p = f; *p; p++) *p = (*p >= 'A' && *p <= 'Z') ? (char)(*p - 'A' + 'a') : (*p >= 'a' && *p <= 'z') || (*p >= '0' && *p <= '9') ? *p : '_'; snprintf(m.file, sizeof m.file, "%s", f); mmark();
                    int k = node; node = -1; openNode(k); lv.theme = th; mark(); say("now a timeline level: levels\\%s.lvl", f); } }
            else txt(bx + 260, by + 40, WHITE, 1, "no levels yet: add a node on the WORLD MAP tab");
            return;
        }
        if (field(316, y + 2, 330, "NAME", lv.name, 1)) {}
        if (button(662, y, 150, 26, THEME_NAME[clampi(lv.theme, 0, THEME_N - 1)])) { mark(); lv.theme = (lv.theme + 1) % THEME_N; }
        { int r = 0; txt(828, y + floorf((26 - cE) / 2), C(.7f, .72f, .85f), 0, "LENGTH"); if (button(890, y, 24, 26, "-")) r = -1; txt(950, y + floorf((26 - cE) / 2), WHITE, 1, "%.0fs", lv.length); if (button(986, y, 24, 26, "+")) r = 1;
          if (r) { mark(); lv.length = clampf(lv.length + r * 5, 15, 600); for (LvEvent& e : lv.ev) if (e.type == EV_END) e.t = lv.length; } }
        if (button(W - 300, y, 90, 26, dirty ? "SAVE *" : "SAVE", dirty)) saveLv();
        if (button(W - 204, y, 192, 26, "TEST FLY  (SPACE)", false, C(.4f, 1, .6f))) { wantPlay = true; playFrom = playhead; }

        // the palette
        float py0 = 88, pw = 172; panel(8, py0, pw + 8, tlY0() - py0 - 10);
        txt(16, py0 + 8, SAND, 0, "PLACE");
        for (int k = 0; k < EV_N; k++) { float by = py0 + 14 + cE + k * 30; bool on = brush == k;
            if (button(16, by, pw - 8, 26, "", on, CV(EV_COL[k]))) brush = k;
            float dx = 30, dy = by + 13; u->quad(dx, dy - 6, dx + 6, dy, dx, dy + 6, dx - 6, dy, CV(EV_COL[k])); txt(44, by + floorf((26 - cE) / 2), on ? WHITE : C(.85f, .85f, .92f), 0, "%d %s", k + 1, EV_NAME[k]); }
        { float hy = py0 + 14 + cE + EV_N * 30 + 8; const char* tips[] = { "click a lane below", "to drop one there", "drag: move in time", "right-click: delete", "ctrl+z undo  del delete", "ctrl+d copy  ctrl+s save" };
          for (int i = 0; i < 6 && hy + i * (cE + 6) < tlY0() - 24; i++) txt(16, hy + i * (cE + 6), fade(SAND, .6f), 0, "%s", tips[i]); }

        // the preview
        float rx = W - 300, vx = 196, vw = rx - 12 - vx, vy = py0, vh = tlY0() - py0 - 10;
        panel(vx, vy, vw, vh, C(.4f, .55f, .9f, .9f)); pvSetup(vx + 4, vy + 4, vw - 8, vh - 8);
        u->rect(pvX, py_(-6), pvW, pvY + pvH - py_(-6), C(.05f, .2f, .3f, .6f));   // the sea below the play area
        { float x0 = px_(-PX), x1 = px_(PX), y0 = py_(PY1), y1 = py_(PY0); for (float x = x0; x < x1; x += 10) { u->rect(x, y0, 5, 1, C(1, 1, 1, .25f)); u->rect(x, y1, 5, 1, C(1, 1, 1, .25f)); } for (float yy = y0; yy < y1; yy += 10) { u->rect(x0, yy, 1, 5, C(1, 1, 1, .25f)); u->rect(x1, yy, 1, 5, C(1, 1, 1, .25f)); }
          txt(x0 + 4, y1 - cE - 4, C(1, 1, 1, .3f), 0, "where you fly"); }
        for (size_t i = 0; i < lv.ev.size(); i++) { const LvEvent& e = lv.ev[i]; float dt = e.t - playhead; if ((int)i == sel) continue; if (dt < -.6f || dt > 4) continue; pvEvent(e, dt < 0 ? .25f : .75f - dt * .12f, false); }
        if (sel >= 0 && sel < (int)lv.ev.size()) pvEvent(lv.ev[sel], 1, true);
        txt(pvX + pvW - 6, pvY + pvH - cE - 6, C(.7f, .8f, 1, .8f), 2, "%.2fs", playhead);
        if (sel >= 0 && sel < (int)lv.ev.size() && hasPos(lv.ev[sel].type)) txt(pvX + 6, pvY + pvH - cE - 6, C(.7f, .8f, 1, .8f), 0, "drag here to place it");
        if (sel >= 0 && sel < (int)lv.ev.size() && hasPos(lv.ev[sel].type) && click && !used && in(pvX, pvY, pvW, pvH)) { used = true; mark(); drag = 3; }
        if (drag == 3) { if (!g_mb[0] || sel < 0 || sel >= (int)lv.ev.size()) drag = 0; else { LvEvent& e = lv.ev[sel]; float wx = (cx - pvCx) / pvS, wy = (pvCy - cy) / pvS;
            wx = roundf(wx * 2) / 2; wy = roundf(wy * 2) / 2; e.x = clampf(wx, -12, 12); e.y = clampf(wy, -3, 8); if (e.type == EV_JELLY) { e.x = clampf(e.x, -PX, PX); e.y = clampf(e.y, PY0, PY1); } if (e.type == EV_CHEST) { e.x = fabsf(e.x) < 2 ? 0 : (e.x < 0 ? -19.0f : 19.0f); } } }

        // the settings of the selected keyframe
        float ry = py0; panel(rx, ry, W - 8 - rx, tlY0() - py0 - 10); float fx = rx + 10, fw = W - 18 - fx - 10; float yy = ry + 10;
        if (sel >= 0 && sel < (int)lv.ev.size()) {
            LvEvent& e = lv.ev[sel]; char b[64];
            txt(fx, yy, CV(EV_COL[e.type]), 0, "%s", EV_NAME[e.type]); yy += cE + 12;
            snprintf(b, sizeof b, "%.2fs", e.t); int r = stepper(fx, yy, fw, "TIME", b); if (r) { mark(); e.t = tmax(0.0f, e.t + r * .25f); sel = resort(sel); return; } yy += 28;
            switch (e.type) {
            case EV_ENEMY:
                if ((r = stepper(fx, yy, fw, "KIND", enemyKindName(e.a)))) { mark(); e.a = stepKind(e.a, r); } yy += 28;
                snprintf(b, sizeof b, "%d", e.b); if ((r = stepper(fx, yy, fw, "HOW MANY", b))) { mark(); e.b = clampi(e.b + r, 1, 14); } yy += 28;
                if ((r = stepper(fx, yy, fw, "FORMATION", FORM_KIND[clampi(e.c, 0, 7)]))) { mark(); e.c = (e.c + r + 8) % 8; } yy += 28;
                if ((r = stepper(fx, yy, fw, "COMES IN", ENTRY_KIND[clampi(e.d, 0, 4)]))) { mark(); e.d = (e.d + r + 5) % 5; } yy += 28;
                snprintf(b, sizeof b, "%.1f", e.x); if ((r = stepper(fx, yy, fw, "ACROSS", b))) { mark(); e.x = clampf(e.x + r * .5f, -12, 12); } yy += 28;
                snprintf(b, sizeof b, "%.1f", e.y); if ((r = stepper(fx, yy, fw, "UP", b))) { mark(); e.y = clampf(e.y + r * .5f, -3, 8); } yy += 28;
                break;
            case EV_BOSS: txt(fx, yy, fade(SAND, .8f), 0, "Big Puffdar and his escort"); yy += cE + 8; txt(fx, yy, fade(SAND, .8f), 0, "arrive here"); yy += 28; break;
            case EV_JELLY:
                if ((r = stepper(fx, yy, fw, "SHAPE", JELLY_SHAPE[clampi(e.a, 0, 3)]))) { mark(); e.a = (e.a + r + 4) % 4; } yy += 28;
                if (e.a != 0) { snprintf(b, sizeof b, "%d", e.b); if ((r = stepper(fx, yy, fw, "HOW MANY", b))) { mark(); e.b = clampi(e.b + r, 2, 16); } yy += 28; }
                snprintf(b, sizeof b, "%.1f", e.x); if ((r = stepper(fx, yy, fw, "ACROSS", b))) { mark(); e.x = clampf(e.x + r * .5f, -PX, PX); } yy += 28;
                snprintf(b, sizeof b, "%.1f", e.y); if ((r = stepper(fx, yy, fw, "UP", b))) { mark(); e.y = clampf(e.y + r * .5f, PY0, PY1); } yy += 28;
                break;
            case EV_CHEST: { const char* sd = e.x == 0 ? "EITHER SIDE" : e.x < 0 ? "LEFT" : "RIGHT"; if ((r = stepper(fx, yy, fw, "SIDE", sd))) { mark(); int k = e.x == 0 ? 0 : e.x < 0 ? 1 : 2; k = (k + r + 3) % 3; e.x = k == 0 ? 0.0f : k == 1 ? -19.0f : 19.0f; } yy += 28; } break;
            case EV_PILLARS: { static const char* PK[3] = { "OPEN", "STONE", "BREAKS" }; txt(fx, yy, fade(SAND, .8f), 0, "four slots, left to right:"); yy += cE + 8;
                float sw = (fw - 12) / 4; for (int k = 0; k < SLOTS; k++) { int kind = pillarSlot(e.a, k); if (button(fx + k * (sw + 4), yy, sw, 40, PK[kind], kind > 0, kind == 2 ? C(.95f, .6f, .3f) : C(.6f, .62f, .8f))) { mark(); e.a = setPillarSlot(e.a, k, (kind + 1) % 3); } }
                yy += 48; } break;
            case EV_TALK:
                if ((r = stepper(fx, yy, fw, "WHO", WHO_NAME[clampi(e.a, 0, W_N - 1)]))) { mark(); e.a = (e.a + r + W_N) % W_N; } yy += 28;
                field(fx, yy, fw, "SAYS", e.text, 2); yy += 28; break;
            case EV_BANNER: field(fx, yy, fw, "TEXT", e.text, 2); yy += 28; break;
            case EV_SPAWN: if ((r = stepper(fx, yy, fw, "KIND", HZ_NAME[clampi(e.a, 0, HZ_N - 1)]))) { mark(); e.a = (clampi(e.a, 0, HZ_N - 1) + r + HZ_N) % HZ_N; } yy += 28;
                { const char* sd = e.x == 0 ? "ANYWHERE" : e.x < 0 ? "LEFT" : "RIGHT"; if ((r = stepper(fx, yy, fw, "SIDE", sd))) { mark(); int k = e.x == 0 ? 0 : e.x < 0 ? 1 : 2; k = (k + r + 3) % 3; e.x = k == 0 ? 0.0f : k == 1 ? -4.0f : 4.0f; } } yy += 28;
                txt(fx, yy, fade(SAND, .8f), 0, "a level with these only"); yy += cE + 8; txt(fx, yy, fade(SAND, .8f), 0, "gets the ones you place"); yy += 28; break;
            case EV_GOLEM: txt(fx, yy, fade(SAND, .8f), 0, "rises here. the clock waits"); yy += cE + 8; txt(fx, yy, fade(SAND, .8f), 0, "until it's beaten"); yy += 28; break;
            default: txt(fx, yy, fade(SAND, .8f), 0, "the level ends here,"); yy += cE + 8; txt(fx, yy, fade(SAND, .8f), 0, "once the enemies are gone"); yy += 28; break;
            }
            yy += 8; float hw = (fw - 8) / 2;
            if (button(fx, yy, hw, 26, "DUPLICATE")) { mark(); LvEvent c2 = e; c2.t += 1; lv.ev.push_back(c2); lv.sort(); for (size_t i = 0; i < lv.ev.size(); i++) if (!memcmp(&lv.ev[i], &c2, sizeof c2)) sel = (int)i; return; }
            if (button(fx + hw + 8, yy, hw, 26, "DELETE", false, C(1, .3f, .3f))) { delKey(sel); return; }
        } else {
            txt(fx, yy, SAND, 0, "LEVEL"); yy += cE + 12;
            int cnt[EV_N] = {}; for (const LvEvent& e : lv.ev) cnt[e.type]++;
            for (int k = 0; k < EV_N; k++) if (cnt[k]) { txt(fx, yy, CV(EV_COL[k]), 0, "%s", EV_NAME[k]); txt(fx + fw, yy, WHITE, 2, "%d", cnt[k]); yy += cE + 8; }
            yy += 6; txt(fx, yy, AQUA, 0, "%d jellyfish to collect", lv.jellyCount()); yy += cE + 16;
            txt(fx, yy, fade(SAND, .6f), 0, "click a keyframe to edit it"); yy += cE + 8; txt(fx, yy, fade(SAND, .6f), 0, "wheel: scroll  ctrl+wheel: zoom");
        }

        // the timeline
        float x0 = tlX0(), x1 = tlX1(), ty = tlY0(); panel(8, ty, W - 16, H - 8 - ty, C(.95f, .5f, .35f, .9f));
        u->rect(x0, ty + 1, x1 - x0, rulerH(), C(.12f, .12f, .2f, 1));
        float step = pps > 30 ? 1.0f : pps > 12 ? 2.0f : pps > 6 ? 5.0f : 10.0f;
        for (float s = floorf(tmax(0.0f, view0) / step) * step; tX(s) < x1; s += step) { float x = tX(s); if (x < x0) continue; u->rect(x, ty + rulerH() - 6, 1, 6, C(1, 1, 1, .5f)); txt(x + 3, ty + 4, C(.8f, .8f, .9f), 0, "%.0f", s); u->rect(x, ty + rulerH(), 1, EV_TRACKS * laneH(), C(1, 1, 1, .06f)); }
        for (int k = 0; k < EV_TRACKS; k++) { float ly = laneY(k); u->rect(16, ly, x1 - 16, laneH() - 1, k & 1 ? C(.07f, .07f, .13f, .9f) : C(.09f, .09f, .16f, .9f)); txt(22, ly + floorf((laneH() - cE) / 2), CV(EV_COL[LANE_DEFAULT[k]], .85f), 0, "%s", TRACK_NAME[k]); }
        if (tX(lv.length) > x0 && tX(lv.length) < x1) { float x = tX(lv.length); u->rect(x, ty + rulerH(), 2, EV_TRACKS * laneH(), C(1, .82f, .25f, .5f)); }
        if (tX(0) > x0) u->rect(x0, ty + rulerH(), tX(0) - x0, EV_TRACKS * laneH(), C(0, 0, 0, .4f));
        for (size_t i = 0; i < lv.ev.size(); i++) {
            const LvEvent& e = lv.ev[i]; float x = tX(e.t); if (x < x0 - 10 || x > x1 + 10) continue; float ly = laneY(evTrack(e.type)) + laneH() * .5f; bool s = (int)i == sel;
            float r = s ? 9.0f : 7.0f; Col c = CV(EV_COL[e.type]);
            u->quad(x, ly - r - 2, x + r + 2, ly, x, ly + r + 2, x - r - 2, ly, s ? WHITE : C(0, 0, 0, .8f)); u->quad(x, ly - r, x + r, ly, x, ly + r, x - r, ly, c);
            if (e.type == EV_BOSS) u->rect(x - 2, ly - 2, 4, 4, C(0, 0, 0, 1));
            if (s || pps > 22) { const char* lb = e.type == EV_ENEMY ? enemyKindName(e.a) : e.type == EV_JELLY ? JELLY_SHAPE[clampi(e.a, 0, 3)] : e.type == EV_TALK || e.type == EV_BANNER ? e.text : e.type == EV_BOSS ? "BOSS" : e.type == EV_GOLEM ? "GOLEM" : e.type == EV_SPAWN ? HZ_NAME[clampi(e.a, 0, HZ_N - 1)] : ""; if (*lb) { char sh[18]; snprintf(sh, sizeof sh, "%s", lb); txt(x + r + 4, ly - cE * .5f, s ? WHITE : fade(c, .8f), 0, "%s", sh); } }
        }
        { float x = tX(playhead); if (x >= x0 && x <= x1) { u->rect(x - 1, ty + 1, 2, rulerH() + EV_TRACKS * laneH(), C(1, .3f, .3f)); u->quad(x - 6, ty + 1, x + 6, ty + 1, x + 6, ty + 9, x - 6, ty + 9, C(1, .3f, .3f)); u->quad(x - 6, ty + 9, x + 6, ty + 9, x, ty + 15, x, ty + 15, C(1, .3f, .3f)); } }
        float hy = laneY(EV_TRACKS) + 6; txt(x0, hy, fade(SAND, .55f), 0, "click a lane: drop a %s   (1-9 picks)     drag the ruler: move the playhead     space: test fly from it", EV_NAME[brush]);
        // the timeline's mouse
        bool overTl = in(16, ty, x1 - 16, rulerH() + EV_TRACKS * laneH());
        if (overTl && g_wheel != 0) { if (g_key[VK_CONTROL]) { float at = xT(tmax(cx, x0)); pps = clampf(pps * (g_wheel > 0 ? 1.2f : 1 / 1.2f), 3, 120); view0 = at - (tmax(cx, x0) - x0) / pps; } else view0 -= g_wheel * 40 / pps; view0 = clampf(view0, -2, lv.length + 10); }
        if (click && !used && in(x0, ty, x1 - x0, rulerH())) { used = true; drag = 2; }
        if (drag == 2) { if (!g_mb[0]) drag = 0; else playhead = clampf(roundf(xT(cx) * 4) / 4, 0, lv.length); }
        if (!used && in(x0, ty + rulerH(), x1 - x0, EV_TRACKS * laneH())) {
            int k = keyAt(cx, cy); int lane = clampi((int)((cy - ty - rulerH()) / laneH()), 0, EV_TRACKS - 1);
            if (click) { used = true;
                if (k >= 0) { sel = k; mark(); drag = 1; dragGrab = cx - tX(lv.ev[k].t); typing = 0; }
                else { float at = tmax(0.0f, xT(cx)); if (!g_key[VK_SHIFT]) at = roundf(at * 4) / 4; int type = evTrack(brush) == lane ? brush : LANE_DEFAULT[lane]; brush = type; addKey(type, at); drag = 1; dragGrab = 0; } }
            else if (rclick && k >= 0) { used = true; delKey(k); }
        }
        if (drag == 1) { if (!g_mb[0] || sel < 0 || sel >= (int)lv.ev.size()) { drag = 0; if (sel >= 0 && sel < (int)lv.ev.size()) sel = resort(sel); }
            else { float at = tmax(0.0f, xT(cx - dragGrab)); if (!g_key[VK_SHIFT]) at = roundf(at * 4) / 4; lv.ev[sel].t = at; if (lv.ev[sel].type == EV_END) lv.length = tmax(10.0f, at); playhead = at; } }
        if (click && !used && !in(rx, py0, W - rx, tlY0() - py0)) { sel = -1; typing = 0; }
    }

    // ---------------------------------------------------------------- the map tab
    int mapPick(float x, float y) const {
        int best = -1; float bd = 26 * 26;
        for (size_t k = 0; k < w->nodes.size(); k++) { float sx, sy; vec3 p = V(w->nodes[k].x, surfH(*w, w->nodes[k].x, w->nodes[k].z, t), w->nodes[k].z); if (!project(mc.W(p), sx, sy)) continue; float d = (sx - x) * (sx - x) + (sy - y) * (sy - y); if (d < bd) { bd = d; best = (int)k; } }
        return best;
    }
    int islPick(float x, float y) const {
        for (size_t k = 0; k < w->isl.size(); k++) { const WIsland& I = w->isl[k]; float sx, sy; if (!project(mc.W(V(I.x, islProfile(I, 0, 0) + 4, I.z)), sx, sy)) continue; float hw = Ui::width(BIOME_NAME[I.biome], 1, &g_pfEd) * .5f + 8; if (fabsf(x - sx) < hw && fabsf(y - sy) < 14) return (int)k; }
        return -1;
    }
    // a palm under the mouse: grabbed by its trunk or its crown
    int palmPick(float x, float y) const {
        int best = -1; float bd = 22 * 22;
        for (size_t k = 0; k < w->palms.size(); k++) { const WPalm& p = w->palms[k]; vec3 b = V(p.x, groundH(*w, p.x, p.z), p.z);
            for (int j = 0; j <= PALM_SEGS; j += 2) { float sx, sy; if (!project(mc.W(palmTrunk(b, p, j)), sx, sy)) continue; float d = (sx - x) * (sx - x) + (sy - y) * (sy - y); if (d < bd) { bd = d; best = (int)k; } } }
        return best;
    }
    void newPalm(float x, float z) { mmark(); WPalm p; p.x = roundf(x * 10) / 10; p.z = roundf(z * 10) / 10; p.rot = mPalm >= 0 && mPalm < (int)w->palms.size() ? w->palms[mPalm].rot : 0; p.lean = .5f; p.sc = 1;
        p.seed = (u32)(w->palms.size() * 7919 + 17) % 100000; w->palms.push_back(p); mPalm = (int)w->palms.size() - 1; mSel = mIsl = -1; say("planted a palm (Q / E turn it)"); }
    void delNode(int k) { mmark(); w->removeNode(k); if (k < (int)prog->cleared.size()) prog->cleared.erase(prog->cleared.begin() + k); if (node == k) node = -1; else if (node > k) node--; mSel = -1; linkFrom = -1; }
    void newNode(float x, float z) {
        mmark(); WNode n; n.x = x; n.z = z; n.lv = LV_FILE; int num = (int)w->nodes.size();
        for (;; num++) { char f[32]; snprintf(f, sizeof f, "level_%d", num); bool clash = false; for (const WNode& m : w->nodes) if (!strcmp(m.file, f)) clash = true; if (!clash && !lvExists(f)) { snprintf(n.file, sizeof n.file, "%s", f); break; } }
        snprintf(n.name, sizeof n.name, "NEW LEVEL %d", num);
        w->nodes.push_back(n); prog->cleared.push_back(0); int k = (int)w->nodes.size() - 1; if (mSel >= 0) w->link(mSel, k); mSel = k; mIsl = -1;
        say("added %s%s", n.name, w->nodes.size() > 1 && w->nbrs(k).size() ? ", joined to the last one" : "");
    }
    void mapTab(FrameDesc& F) {
        const float W = UI_W, H = UI_H, cE = capE();
        F.cam = V(0, 0, 0);
        MapDraw md; md.editor = true; md.sel = mSel; md.linkFrom = linkFrom; md.selIsl = mIsl; md.selPalm = mPalm; md.hover = mapPick(cx, cy);
        drawWorld(F, *w, mc, t, md);
        // names over every node, island labels as handles
        for (size_t k = 0; k < w->nodes.size(); k++) { const WNode& n = w->nodes[k]; float sx, sy; if (!project(mc.W(V(n.x, surfH(*w, n.x, n.z, t) + 3.5f, n.z)), sx, sy)) continue; if (sx < -50 || sx > W + 50) continue;
            Col c = (int)k == mSel ? WHITE : n.lv == LV_START ? AQUA : n.lv >= 0 ? C(.5f, 1, .65f) : (n.file[0] && lvExists(n.file)) ? ORANGE : C(.85f, .75f, .95f); txt(sx, sy - cE, c, 1, "%s%s", n.name, (int)k == w->start ? "  (START)" : ""); }
        for (size_t k = 0; k < w->isl.size(); k++) { const WIsland& I = w->isl[k]; float sx, sy; if (!project(mc.W(V(I.x, islProfile(I, 0, 0) + 4, I.z)), sx, sy)) continue; float hw = Ui::width(BIOME_NAME[I.biome], 1, &g_pfEd) * .5f + 8;
            u->rect(sx - hw, sy - 12, hw * 2, 24, (int)k == mIsl ? C(.3f, .9f, .7f, .85f) : C(0, 0, 0, .5f)); txt(sx, sy - cE * .5f, (int)k == mIsl ? WHITE : BIOME_COL[I.biome], 1, "%s", BIOME_NAME[I.biome]); }
        // the toolbar
        float y = 92, bw = 176; panel(8, y - 6, bw + 16, 332);
        static const char* TOOLS[4] = { "V  MOVE / SELECT", "N  ADD NODES", "L  LINK PATHS", "P  PALM TREES" };
        for (int k = 0; k < 4; k++) if (button(16, y + k * 32, bw, 28, TOOLS[k], tool == k)) { tool = k; linkFrom = -1; }
        y += 4 * 32 + 8;
        if (button(16, y, bw, 28, "ADD ISLAND")) { mmark(); WIsland I; I.biome = B_CITY + (int)(w->isl.size() % 3); I.x = mc.focus.x; I.z = mc.focus.z; I.r = 30; I.seed = (u32)(w->isl.size() * 131 + 7); w->isl.push_back(I); mIsl = (int)w->isl.size() - 1; mSel = mPalm = -1; }
        y += 32; if (button(16, y, bw, 28, mDirty ? "SAVE MAP *" : "SAVE MAP", mDirty)) saveMap();
        y += 32; if (button(16, y, bw, 28, "UNDO  (CTRL+Z)")) mundo();
        y += 32; if (button(16, y, bw, 28, "RESET PROGRESS")) { for (u8& c : prog->cleared) c = 0; prog->at = w->start; saveProgress(*prog); say("progress cleared: back to the start"); }
        y += 32; if (button(16, y, bw, 28, "DEFAULT MAP", false, C(1, .3f, .3f))) { mmark(); *w = defaultWorld(); prog->cleared.assign(w->nodes.size(), 0); mSel = mIsl = mPalm = -1; say("the map as it ships (UNDO brings yours back)"); }
        { const char* hint = tool == 0 ? "drag nodes, palms and island names about" : tool == 1 ? "click the sea: a new node, joined to the selected one" : tool == 3 ? "click a palm to grab it, click the ground to plant one     Q / E: turn it" : linkFrom < 0 ? "click a node, then another: join or part them" : "now click the node to join it to";
          txt(W * .5f, H - 30, fade(SAND, .85f), 1, "%s      right-drag / WASD: pan     wheel: zoom     del: delete     esc: leave", hint); }
        // the side panel: the selected node or island
        float rx = W - 300, ry = 92, fw = 272, fx = rx + 10; float yy = ry + 10;
        if (mSel >= 0 && mSel < (int)w->nodes.size()) {
            WNode& n = w->nodes[mSel]; panel(rx, ry - 6, 292, 330); int r;
            txt(fx, yy, ORANGE, 0, "NODE"); yy += cE + 12;
            field(fx, yy, fw, "NAME", n.name, 3); yy += 28;
            static const char* LVK[4] = { "START", "TIMELINE LEVEL", "CORAL DEEP", "PILLAR STRAITS" };
            if ((r = stepper(fx, yy, fw, "LEVEL", LVK[n.lv + 2]))) { mmark(); n.lv = (n.lv + 2 + r + 4) % 4 - 2; if (n.lv == LV_START) w->start = mSel; if (n.lv == LV_FILE && !n.file[0]) snprintf(n.file, sizeof n.file, "level_%d", mSel); } yy += 28;
            if (n.lv == LV_FILE) { field(fx, yy, fw, "FILE", n.file, 4); yy += 28; txt(fx, yy, fade(SAND, .7f), 0, "%s", lvExists(n.file) ? "made in the editor" : "a placeholder until you save it"); yy += cE + 10; }
            if ((r = stepper(fx, yy, fw, "BOSS", n.boss ? "YES" : "NO"))) { mmark(); n.boss = !n.boss; } yy += 32;
            if (n.lv == LV_FILE && button(fx, yy, fw, 28, "EDIT ITS LEVEL", false, C(.4f, 1, .6f))) { tab = 0; openNode(mSel); return; } yy += 34;
            if (mSel != w->start && button(fx, yy, fw, 28, "MAKE IT THE START")) { mmark(); w->start = mSel; } yy += 34;
            if (button(fx, yy, fw, 28, "DELETE NODE", false, C(1, .3f, .3f))) { delNode(mSel); return; }
        } else if (mIsl >= 0 && mIsl < (int)w->isl.size()) {
            WIsland& I = w->isl[mIsl]; panel(rx, ry - 6, 292, 200); int r; char b[32];
            txt(fx, yy, BIOME_COL[I.biome], 0, "ISLAND"); yy += cE + 12;
            if ((r = stepper(fx, yy, fw, "KIND", BIOME_NAME[I.biome]))) { mmark(); I.biome = (I.biome - 1 + r + (B_N - 1)) % (B_N - 1) + 1; } yy += 28;
            snprintf(b, sizeof b, "%.0f", I.r); if ((r = stepper(fx, yy, fw, "SIZE", b))) { mmark(); I.r = clampf(I.r + r * 3, 12, 90); } yy += 28;
            snprintf(b, sizeof b, "%u", I.seed % 1000); if ((r = stepper(fx, yy, fw, "SHAPE", b))) { mmark(); I.seed += r; } yy += 36;
            if (button(fx, yy, fw, 28, "DELETE ISLAND", false, C(1, .3f, .3f))) { mmark(); w->isl.erase(w->isl.begin() + mIsl); mIsl = -1; return; }
        } else if (mPalm >= 0 && mPalm < (int)w->palms.size()) {
            WPalm& p = w->palms[mPalm]; panel(rx, ry - 6, 292, 236); int r; char b[32];
            txt(fx, yy, C(.45f, 1, .45f), 0, "PALM TREE"); yy += cE + 12;
            float deg = fmodf(p.rot * 180 / PI + 3600, 360); snprintf(b, sizeof b, "%.0f deg", deg);
            if ((r = stepper(fx, yy, fw, "TURN", b))) { mmark(); p.rot += r * PI / 12; } yy += 28;
            snprintf(b, sizeof b, "%.0f%%", p.lean * 100); if ((r = stepper(fx, yy, fw, "LEAN", b))) { mmark(); p.lean = clampf(p.lean + r * .1f, 0, 1.5f); } yy += 28;
            snprintf(b, sizeof b, "%.0f%%", p.sc * 100); if ((r = stepper(fx, yy, fw, "SIZE", b))) { mmark(); p.sc = clampf(p.sc + r * .1f, .4f, 3); } yy += 28;
            if ((r = stepper(fx, yy, fw, "LOOK", "SHUFFLE"))) { mmark(); p.seed = (p.seed * 2654435761u + 12345u + (u32)r) % 100000; } yy += 34;
            txt(fx, yy, fade(SAND, .7f), 0, "drag it about     Q / E turn it"); yy += cE + 10;
            if (button(fx, yy, fw, 28, "DELETE PALM", false, C(1, .3f, .3f))) { mmark(); w->palms.erase(w->palms.begin() + mPalm); mPalm = -1; return; }
        }
        // the map's mouse
        float gx = 0, gz = 0; bool onGround = mc.ground(cursorAim(cx, cy), 0, gx, gz);
        if (g_wheel != 0) mc.dist = clampf(mc.dist * (g_wheel > 0 ? 1 / 1.15f : 1.15f), 40, 260);
        if (g_mbHit[1] && !used) { panning = true; panX = cx; panY = cy; }
        if (panning) { if (!g_mb[1]) panning = false; else { float k = mc.dist / 520; mc.focus.x -= (cx - panX) * k; mc.focus.z -= (cy - panY) * k * 1.3f; panX = cx; panY = cy; } }
        // the ground under the mouse, on the hills too (a couple of steps toward where the ray meets the land)
        float lx = gx, lz = gz; bool onLand = onGround;
        for (int it = 0; it < 3 && onLand; it++) onLand = mc.ground(cursorAim(cx, cy), tmax(0.0f, groundH(*w, lx, lz)), lx, lz);
        if (click && !used && onGround) {
            used = true; int k = tool == 3 ? -1 : mapPick(cx, cy), kp = (tool == 0 || tool == 3) && k < 0 ? palmPick(cx, cy) : -1, ki = k < 0 && kp < 0 ? islPick(cx, cy) : -1;
            if (kp >= 0) { mPalm = kp; mSel = mIsl = -1; mmark(); drag = 6; gx0 = w->palms[kp].x - lx; gz0 = w->palms[kp].z - lz; }
            else if (tool == 3) { if (onLand && groundH(*w, lx, lz) > .3f) newPalm(lx, lz); else { mPalm = -1; say("palms go on the land"); } }
            else if (tool == 2) { if (k < 0) linkFrom = -1; else if (linkFrom < 0) { linkFrom = k; mSel = k; } else if (k != linkFrom) { mmark(); if (w->linked(linkFrom, k)) { w->unlink(linkFrom, k); say("path removed"); } else { w->link(linkFrom, k); say("path added"); } linkFrom = k; mSel = k; } }
            else if (tool == 1 && k < 0 && ki < 0) newNode(gx, gz);
            else if (k >= 0) { mSel = k; mIsl = mPalm = -1; mmark(); drag = 4; gx0 = w->nodes[k].x - gx; gz0 = w->nodes[k].z - gz; }
            else if (ki >= 0) { mIsl = ki; mSel = mPalm = -1; mmark(); drag = 5; gx0 = w->isl[ki].x - gx; gz0 = w->isl[ki].z - gz;
                islPalms.clear(); for (size_t i = 0; i < w->palms.size(); i++) if (islU(w->isl[ki], w->palms[i].x, w->palms[i].z) < 1.05f) islPalms.push_back((int)i); }   // its palms ride along
            else { mSel = -1; mIsl = -1; mPalm = -1; }
            typing = 0;
        }
        if (drag == 4) { if (!g_mb[0] || mSel < 0) drag = 0; else if (onGround) { w->nodes[mSel].x = roundf(gx + gx0); w->nodes[mSel].z = roundf(gz + gz0); } }
        if (drag == 5) { if (!g_mb[0] || mIsl < 0) drag = 0; else if (onGround) { WIsland& I = w->isl[mIsl]; float nx = roundf(gx + gx0), nz = roundf(gz + gz0), dx = nx - I.x, dz = nz - I.z; I.x = nx; I.z = nz;
            for (int i : islPalms) if (i < (int)w->palms.size()) { w->palms[i].x += dx; w->palms[i].z += dz; } } }
        if (drag == 6) { if (!g_mb[0] || mPalm < 0 || mPalm >= (int)w->palms.size()) drag = 0; else if (onLand) { w->palms[mPalm].x = roundf((lx + gx0) * 10) / 10; w->palms[mPalm].z = roundf((lz + gz0) * 10) / 10; mDirty = true; } }
        if (linkFrom >= 0 && linkFrom < (int)w->nodes.size() && onGround) { float sx, sy; const WNode& a = w->nodes[linkFrom]; if (project(mc.W(V(a.x, surfH(*w, a.x, a.z, t) + .5f, a.z)), sx, sy)) u->line(sx, sy, cx, cy, 3, C(.4f, 1, .6f, .8f)); }
    }
    void mundo() { if (mhist.empty()) { say("nothing to undo"); return; } *w = mhist.back(); mhist.pop_back(); prog->cleared.resize(w->nodes.size(), 0); mSel = mIsl = mPalm = -1; drag = 0; mDirty = true; say("undone"); }

    // ---------------------------------------------------------------- every frame
    void frame(FrameDesc& F, Ui& uu, float dt, float cursorX, float cursorY) {
        u = &uu; cx = cursorX; cy = cursorY; click = g_mbHit[0]; rclick = g_mbHit[1]; used = false; t += dt; msgT -= dt;
        const float W = UI_W, H = UI_H;
        // typing into a field
        if (typing) {   // what's typed goes straight in; enter, esc or a click anywhere else finishes
            for (char ch : g_typed) if (ch >= 32 && ch < 127 && tbuf.size() < 110) tbuf += ch;
            if (g_hit[VK_BACK] && !tbuf.empty()) tbuf.pop_back();
            if (typing == 1) { snprintf(lv.name, sizeof lv.name, "%s", tbuf.c_str()); dirty = true; }
            else if (typing == 2 && sel >= 0 && sel < (int)lv.ev.size()) { snprintf(lv.ev[sel].text, sizeof lv.ev[sel].text, "%s", tbuf.c_str()); dirty = true; }
            else if (typing == 3 && mSel >= 0 && mSel < (int)w->nodes.size()) { snprintf(w->nodes[mSel].name, sizeof w->nodes[mSel].name, "%s", tbuf.c_str()); mDirty = true; }
            else if (typing == 4 && mSel >= 0 && mSel < (int)w->nodes.size()) { std::string f; for (char ch : tbuf) f += (ch >= 'A' && ch <= 'Z') ? (char)(ch - 'A' + 'a') : ((ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') || ch == '_' || ch == '-') ? ch : '_';
                snprintf(w->nodes[mSel].file, sizeof w->nodes[mSel].file, "%s", f.empty() ? "level" : f.c_str()); mDirty = true; }
            else typing = 0;
            if (g_hit[VK_RETURN] || g_hit[VK_ESCAPE] || click || g_mbHit[1]) typing = 0;
        } else {
            bool ctl = g_key[VK_CONTROL];
            if (g_hit[VK_TAB]) { tab ^= 1; drag = 0; if (tab == 1 && node >= 0 && node < (int)w->nodes.size()) { mSel = node; mc.focus = V(w->nodes[node].x, 0, w->nodes[node].z); } }
            if (ctl && g_hit['S']) { if (tab == 0) saveLv(); else saveMap(); }
            if (g_hit[VK_ESCAPE]) { if (tab == 0 && sel >= 0) sel = -1; else if (tab == 1 && (mSel >= 0 || mIsl >= 0 || mPalm >= 0 || linkFrom >= 0)) { mSel = mIsl = mPalm = linkFrom = -1; } else { autosave(); wantExit = true; } }
            if (tab == 0 && editable()) {
                if (ctl && g_hit['Z']) { if (hist.empty()) say("nothing to undo"); else { lv = hist.back(); hist.pop_back(); sel = -1; dirty = true; say("undone"); } }
                if (ctl && g_hit['D'] && sel >= 0) { mark(); LvEvent c2 = lv.ev[sel]; c2.t += 1; lv.ev.push_back(c2); lv.sort(); for (size_t i = 0; i < lv.ev.size(); i++) if (!memcmp(&lv.ev[i], &c2, sizeof c2)) sel = (int)i; }
                if ((g_hit[VK_DELETE] || g_hit[VK_BACK]) && sel >= 0) delKey(sel);
                if (!ctl) for (int k = 0; k < EV_N && k < 10; k++) if (g_hit[k == 9 ? '0' : '1' + k]) brush = k;
                if (g_hit[VK_SPACE]) { wantPlay = true; playFrom = playhead; }
                if (g_hit[VK_LEFT] || g_hit[VK_RIGHT]) { float d = g_hit[VK_LEFT] ? -.25f : .25f; if (sel >= 0) { mark(); lv.ev[sel].t = tmax(0.0f, lv.ev[sel].t + d); playhead = lv.ev[sel].t; sel = resort(sel); } else playhead = clampf(playhead + d * 4, 0, lv.length); }
                if (g_hit[VK_HOME]) { playhead = 0; view0 = -1; }
            }
            if (tab == 1) {
                if (ctl && g_hit['Z']) mundo();
                if (!ctl) { if (g_hit['V']) tool = 0; if (g_hit['N']) tool = 1; if (g_hit['L']) { tool = 2; linkFrom = -1; } if (g_hit['P']) { tool = 3; linkFrom = -1; } }
                if (g_hit[VK_DELETE] && mSel >= 0) delNode(mSel);
                else if (g_hit[VK_DELETE] && mPalm >= 0 && mPalm < (int)w->palms.size()) { mmark(); w->palms.erase(w->palms.begin() + mPalm); mPalm = -1; }
                if (mPalm >= 0 && mPalm < (int)w->palms.size() && !ctl) {   // Q / E turn the selected palm (hold to keep turning)
                    if (g_hit['Q'] || g_hit['E']) mmark();
                    float r = (g_key['E'] ? 1.0f : 0.0f) - (g_key['Q'] ? 1.0f : 0.0f); if (r != 0) { w->palms[mPalm].rot += r * 2.2f * dt; mDirty = true; } }
                float k = mc.dist * .9f * dt; if (!ctl) { if (g_key['A'] || g_key[VK_LEFT]) mc.focus.x -= k; if (g_key['D'] || g_key[VK_RIGHT]) mc.focus.x += k; if (g_key['W'] || g_key[VK_UP]) mc.focus.z -= k; if (g_key['S'] || g_key[VK_DOWN]) mc.focus.z += k; }
            }
        }
        if (tab == 1) mapTab(F);
        else { uu.rect(0, 0, W, H, C(.02f, .02f, .06f, .55f)); levelTab(); }
        // the tabs, along the top
        panel(-4, -4, W + 8, 44, C(.95f, .5f, .35f, .9f));
        u->textf(14, 8, CORAL, 1, 0, "EDITOR");
        float tx = 30 + Ui::width("EDITOR");
        if (button(tx, 6, 150, 28, "LEVEL", tab == 0)) { tab = 0; drag = 0; }
        if (button(tx + 156, 6, 150, 28, "WORLD MAP", tab == 1)) { tab = 1; drag = 0; if (node >= 0 && node < (int)w->nodes.size()) mSel = node; }
        txt(tx + 320, 6 + floorf((28 - capE()) / 2), fade(SAND, .6f), 0, "TAB switches");
        if (button(W - 130, 6, 118, 28, "EXIT  (ESC)")) { autosave(); wantExit = true; }
        if (msgT > 0) { float a = clampf(msgT * 2, 0, 1), mw = (float)Ui::width(msg, 1, &g_pfEd) + 24; u->rect(W * .5f - mw * .5f, H * .5f - 160, mw, 28, C(0, 0, 0, .7f * a)); txt(W * .5f, H * .5f - 160 + floorf((28 - capE()) / 2), C(.6f, 1, .8f, a), 1, "%s", msg); }
    }
};
