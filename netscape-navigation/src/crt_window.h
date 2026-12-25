// crt_window.h - "Picture tube": a slider for every setting of the television, made from TV_LIST in crt_params.h
#pragma once

// A thumb on a groove, with a mark under the normal value. Returns true while it changes v
static bool slider(Box b, float& v, const TvParam& p) {
    const int thumb = 11, way = b.w - thumb;
    auto place = [&](float x) { return b.x + (int)((x - p.low) / (p.high - p.low) * way + .5f); };
    const float was = v;
    if (IN_.press && hot(b)) {
        const int left = place(v);
        g_drag = (void*)&p;
        g_dragOff = IN_.mx >= left && IN_.mx < left + thumb ? IN_.mx - left : thumb / 2;       // beside the thumb: it jumps there
    }
    if (g_drag == (void*)&p) v = p.low + (IN_.mx - g_dragOff - b.x) * (p.high - p.low) / way;
    else if (hot(b) && IN_.wheel) v += IN_.wheel * (p.high - p.low) / 50;
    if (v != was) v = strtof(tvNumber(p, tvClamp(p, v)).c_str(), nullptr);                     // no more digits than tv.txt has

    const int mid = b.y + b.h / 2;
    bevel(b.x, mid - 2, b.w, 4, true);
    fillB(place(p.normal) + thumb / 2, mid + 7, 1, 3, U_LO);
    bevel(place(v), b.y, thumb, b.h - 3, false);
    return v != was;
}

struct TubeWin : Win {
    static const int ROW = 30, LIST = 124;
    int group = 0; bool unsaved = false;
    TubeWin() { title = "Picture tube"; icon = "computer"; w = 560; h = 396; }

    void run(Box c, bool act) override {
        groups({ c.x + 8, c.y + 8, LIST, c.h - 72 }, act);
        const TvParam* over = nullptr;
        int y = c.y + 10;
        for (auto& p : TV_LIST) if (p.group == group) { row(p, { c.x + LIST + 20, y, c.w - LIST - 28, ROW }, over); y += ROW; }

        sink(c.x + 8, c.y + c.h - 58, c.w - 16, 20);
        ut(c.x + 14, c.y + c.h - 54, over ? str(over->what) + "." : "Point at something to read what it does. Right-click makes it normal.");
        if (button(c.x + 8, c.y + c.h - 32, 170, 24, "This page back to normal")) reset(group);
        if (button(c.x + 184, c.y + c.h - 32, 170, 24, "Everything back to normal")) reset(-1);
        if (unsaved && !IN_.down) { unsaved = false; tvSave(); }
    }
    void groups(Box b, bool act) {
        bevel(b.x, b.y, b.w, b.h, true, U_PAPER);
        if (act) { if (keyHit(VK_UP)) group = std::max(0, group - 1); if (keyHit(VK_DOWN)) group = std::min(TG_N - 1, group + 1); }
        for (int i = 0; i < TG_N; i++) {
            const Box r = { b.x + 2, b.y + 4 + i * 20, b.w - 4, 20 };
            if (hot(r) && IN_.press && i != group) { group = i; sClick(); }
            if (i == group) fillB(r.x, r.y, r.w, r.h, U_SEL);
            ut(r.x + 6, r.y + 4, TV_GROUPS[i], i == group ? 0xFFFFFF : U_INK);
        }
    }
    void row(const TvParam& p, Box b, const TvParam*& over) {
        float& v = p.value();
        if (hot(b)) { over = &p; if (IN_.rpress && !tvIsNormal(p)) { v = p.normal; unsaved = true; sClick(); } }
        if (p.kind == SWITCH) {
            if (tick(b.x, b.y + 6, p.label, v >= .5f)) { v = v >= .5f ? 0.f : 1.f; unsaved = true; }
            return;
        }
        ut(b.x, b.y + 8, p.label, U_INK, !tvIsNormal(p));                    // bold: not normal
        unsaved |= slider({ b.x + 178, b.y + 3, 160, 22 }, v, p);
        const str s = tvNumber(p, v);
        ut(b.x + b.w - textW(UI(), s) - 8, b.y + 8, s);
    }
    void reset(int only) {
        for (auto& p : TV_LIST) if (only < 0 || p.group == only) p.value() = p.normal;
        unsaved = true; sClick();
    }
};
