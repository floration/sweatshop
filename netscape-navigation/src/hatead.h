// hatead.h - the title picture of Hateris: an ad for pieces that used to be better.
// The letters and stickers are gifs from the ggeocities generator, the pieces are the ones from the game.
#pragma once

struct HateAd {
    // one look for a gif, spelled out, so that nothing on the ad is left to chance
    struct Look { const char* font; int pal, fill, depth, warp, motion, deco; };
    struct Part { PicP pic; int x, y; };                     // x and y: the middle
    struct Drop { Dumb d; int x; float speed, start; };      // a small piece that falls past behind everything

    static constexpr double TURN_MS = 2600;                  // how long one piece and one claim stay
    static constexpr double SPIN_MS = 650;                   // the piece is turned this often. It does not help
    static const int PILE = 3;                               // rows of pieces that lie at the bottom
    int w, h; bool big;
    PicP rays;
    std::vector<Part> parts;
    std::vector<PicP> claims, lines;                         // these take turns
    std::vector<Dumb> stars;                                 // the pieces that are advertised
    std::vector<Drop> drops;
    int pile[PILE][HatePit::BW];                             // colors, -1 is a hole
    int claimX, claimY, lineY;

    static PicP make(int kind, int size, int layout, const str& text, const Look& k, const char* motif = "", int bg = B_NONE) {
        Rng g(1997); Roll o; o.kind = kind; o.size = size; o.layout = layout; o.text = o.text2 = text; o.trend = trendId("infomercial"); o.motif = o.motif2 = std::max(0, motifId(motif)); o.own = o.plain = true;
        Recipe r = rollPic(g, o)->r;
        r[R_PAL] = TR[o.trend].pal0 + k.pal; r[R_FONT] = std::max(0, fontId(k.font)); r[R_FILL] = k.fill; r[R_DEPTH] = k.depth; r[R_WARP] = k.warp; r[R_MOTION] = k.motion; r[R_DECO] = k.deco; r[R_BG] = bg;
        r[R_LOOK] = F_FLAT;
        r[R_ARR] = AR_ONE; r[R_PIX] = r[R_HALO] = 0; r[R_DITHER] = DI_NONE; r[R_PALM] = PM_ADAPT; r[R_COLORS] = at(COLORS, 32); r[R_FRAMES] = at(FRAMES, 8); r[R_DELAY] = at(DELAYS, 10);
        return POOL.get(r);
    }
    // the biggest word art that is not wider than this
    static PicP logo(const str& text, int width, const Look& k) {
        PicP best; for (int size : { 5, 0, 1, 2, 3, 6, 4, 7 }) { PicP p = make(KD_WORD, size, -1, text, k); if (!best || p->w <= width) best = p; } return best;
    }

    HateAd(int W, int H) : w(W), h(H), big(W >= 240) {
        const Look red = { "arialblack", 1, F_FLAT, DP_NONE, WP_NONE, MV_SWING, DC_NONE }, yellow = { "impact", 0, F_FLAT, DP_NONE, WP_NONE, MV_PULSE, DC_NONE }, white = { "arialblack", 2, F_FLAT, DP_NONE, WP_NONE, MV_BOUNCE, DC_NONE };
        const Look brand = { "impact", 1, F_FLAT, DP_STICKER, WP_BULGE, MV_PULSE, DC_NONE }, strip = { "impact", 2, F_FLAT, DP_NONE, WP_NONE, MV_STILL, DC_NONE };
        auto at = [this](float x, float y) { return std::pair<int, int>((int)(w * x), (int)(h * y)); };
        auto put = [&](const PicP& p, float x, float y) { const auto q = at(x, y); parts.push_back({ p, q.first, q.second }); };

        rays = make(KD_TILE, 7, -1, "", { "impact", 2, F_FLAT, DP_NONE, WP_NONE, MV_STILL, DC_NONE }, "", B_BURST);
        put(logo("HATERIS", w - 2, brand), .50f, .085f);
        put(make(KD_STICKER, big ? 4 : 3, 0, "NOW WITH NEW & IMPROVED RULES!", yellow), .50f, .26f);
        put(make(KD_STICKER, big ? 1 : 0, 5, "BETTER GAPS!*", red), .72f, .655f);
        for (const char* s : { "SAME PRICE!", "4 CORNERS! OR 9!", "30% LESS FIT!", "NO MORE LONG ONE!", "NO REFUNDS!" }) claims.push_back(make(KD_STICKER, big ? 1 : 0, 8, s, white));
        for (const char* s : { "NOW WITH REAL HOLES", "NOBODY ASKED", "OLD PIECES: FIRED", "20% FEWER ROWS" }) lines.push_back(make(KD_BLINKIE, 1, 0, s, strip, "warning"));
        std::tie(claimX, claimY) = at(.29f, big ? .755f : .74f); lineY = (int)(h * .855f);

        Rng g(1984);
        while (stars.size() < 9) { const Dumb d = Dumb::roll(g); if (Dumb::cells(d.m) == 5 && d.c != 6 && (stars.empty() || stars.back().c != d.c)) stars.push_back(d); }
        for (int i = 0; i < 9; i++) drops.push_back({ Dumb::roll(g), i * w / 9 - 8 + g.i(12), g.r(.03f, .07f), g.r(0, 900) });
        for (auto& row : pile) for (int& c : row) c = g.ch(.72f) ? g.i(7) : -1;
    }

    static void piece(const Dumb& d, int x, int y, int n) { for (int j = 0; j < 4; j++) for (int i = 0; i < 4; i++) if (d.on(i, j)) hateBlock(x + i * n, y + j * n, n, d.c); }
    static void center(const PicP& p, int x, int y, double ms) { drawPic(p, x - p->w / 2, y - p->h / 2, ms); }
    void print(int X, int y, const str& s, u32 c) const { ut(X + (w - textW(UI(), s)) / 2, y, s, c); }
    // the product, being turned, with its name under it
    void star(int X, int Y, double ms) const {
        Dumb d = stars[(size_t)(ms / TURN_MS) % stars.size()]; const double t = fmod(ms, TURN_MS);
        for (int i = (int)(t / SPIN_MS); i > 0; i--) d = d.turned();
        const int n = big ? 28 : 22, hop = (int)(6 * std::max(0., 1 - fmod(t, SPIN_MS) / 120)), cx = X + w / 2, cy = Y + (int)(h * .475f);
        int x0 = 4, x1 = -1, y0 = 4, y1 = -1;
        for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) if (d.on(x, y)) { x0 = std::min(x0, x); x1 = std::max(x1, x); y0 = std::min(y0, y); y1 = std::max(y1, y); }
        piece(d, cx - (x0 + x1 + 1) * n / 2, cy - (y0 + y1 + 1) * n / 2 - hop, n);
        const str tag = "\"" + d.name + "\""; const int tw = textW(UIB(), tag) + 12, tx = X + 6, ty = Y + (int)(h * .60f);
        fillB(tx, ty, tw, 18, IK); fillB(tx + 1, ty + 1, tw - 2, 16, IY); ut(tx + 6, ty + 3, tag, IK, true);
    }
    void draw(int X, int Y, double ms) const {
        ClipTo k({ X, Y, w, h }); fillB(X, Y, w, h, IN9);
        const int foot = Y + h - 36, cell = w / HatePit::BW, small_ = big ? 11 : 9;
        if (auto g = POOL.ready(rays)) blitTo(*g, frameOf(*g, ms), X + w / 2 - h / 2, Y, h, h);
        for (auto& d : drops) piece(d.d, X + d.x, Y - 48 + (int)fmod(d.start + ms * d.speed, h + 48), small_);
        for (int y = 0; y < PILE; y++) for (int x = 0; x < HatePit::BW; x++) if (pile[y][x] >= 0) hateBlock(X + x * cell, foot - (PILE - y) * cell, cell, pile[y][x]);
        star(X, Y, ms);
        for (auto& p : parts) center(p.pic, X + p.x, Y + p.y, ms);
        const int turn = (int)(ms / TURN_MS);
        center(claims[turn % claims.size()], X + claimX, Y + claimY, ms); center(lines[turn / 2 % lines.size()], X + w / 2, Y + lineY, ms);
        fillB(X, foot, w, 36, IK);
        print(X, foot + 3, big ? "*Than what, we cannot say." : "*Than what?", IS);
        if (fmod(ms, 1000) < 700) print(X, foot + 19, "Press Enter", IY);
    }
};
