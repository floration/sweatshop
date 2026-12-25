// hatead.h - the title picture of Hateris: an ad for a soda that used to be better.
// Every part is a gif from the ggeocities generator. What is on it, and where, is in the constructor.
#pragma once

struct HateAd {
    // one look for a gif, spelled out, so that nothing on the ad is left to chance
    struct Look { const char* font; int pal, fill, depth, warp, motion, deco; };
    struct Part { PicP pic; int x, y; };                     // x and y: the middle

    static constexpr double TURN_MS = 2600;                  // how long one claim of a changing sticker stays
    int w, h; bool big;
    PicP rays;
    std::vector<Part> parts;
    std::vector<PicP> claims, lines;                         // these take turns
    int claimX, claimY, lineY;

    static PicP make(int kind, int size, int layout, const str& text, const Look& k, const char* motif = "", int bg = B_NONE) {
        Rng g(1997); Roll o; o.kind = kind; o.size = size; o.layout = layout; o.text = o.text2 = text; o.trend = trendId("infomercial"); o.motif = o.motif2 = std::max(0, motifId(motif)); o.own = o.plain = true;
        Recipe r = rollPic(g, o)->r;
        r[R_PAL] = TR[o.trend].pal0 + k.pal; r[R_FONT] = std::max(0, fontId(k.font)); r[R_FILL] = k.fill; r[R_DEPTH] = k.depth; r[R_WARP] = k.warp; r[R_MOTION] = k.motion; r[R_DECO] = k.deco; r[R_BG] = bg;
        r[R_LOOK] = F_FLAT; if (kind == KD_ICON) r[R_LOOK] = F_CLIP;
        r[R_ARR] = AR_ONE; r[R_PIX] = r[R_HALO] = 0; r[R_DITHER] = DI_NONE; r[R_PALM] = PM_ADAPT; r[R_COLORS] = at(COLORS, 32); r[R_FRAMES] = at(FRAMES, 8); r[R_DELAY] = at(DELAYS, 10);
        return POOL.get(r);
    }
    // the biggest word art that is not wider than this
    static PicP logo(const str& text, int width, const Look& k) {
        PicP best; for (int size : { 5, 0, 1, 2, 3, 6, 4, 7 }) { PicP p = make(KD_WORD, size, -1, text, k); if (!best || p->w <= width) best = p; } return best;
    }

    HateAd(int W, int H) : w(W), h(H), big(W >= 240) {
        const Look red = { "arialblack", 1, F_FLAT, DP_NONE, WP_NONE, MV_SWING, DC_NONE }, yellow = { "impact", 0, F_FLAT, DP_NONE, WP_NONE, MV_PULSE, DC_NONE }, white = { "arialblack", 2, F_FLAT, DP_NONE, WP_NONE, MV_BOUNCE, DC_NONE };
        const Look brand = { "impact", 1, F_FLAT, DP_STICKER, WP_BULGE, MV_PULSE, DC_NONE }, strip = { "impact", 2, F_FLAT, DP_NONE, WP_NONE, MV_STILL, DC_NONE }, can = { "impact", 1, F_FLAT, DP_NONE, WP_NONE, MV_SHAKE, DC_BUBBLES };
        auto at = [this](float x, float y) { return std::pair<int, int>((int)(w * x), (int)(h * y)); };
        auto put = [&](const PicP& p, float x, float y) { const auto q = at(x, y); parts.push_back({ p, q.first, q.second }); };

        rays = make(KD_TILE, 7, -1, "", { "impact", 2, F_FLAT, DP_NONE, WP_NONE, MV_STILL, DC_NONE }, "", B_BURST);
        put(make(KD_ICON, 9, -1, "", can, "sodacan"), .50f, .49f);
        put(logo("HATERIS", w - 2, brand), .50f, .085f);
        put(make(KD_STICKER, big ? 4 : 3, 0, "NOW WITH NEW & IMPROVED RULES!", yellow), .50f, .26f);
        put(make(KD_STICKER, big ? 1 : 0, 5, "BETTER TASTE!*", red), .72f, .635f);
        for (const char* s : { "SAME PRICE!", "MORE GAPS!", "30% LESS FUN!", "NOW IN BEIGE!", "NO REFUNDS!" }) claims.push_back(make(KD_STICKER, big ? 1 : 0, 8, s, white));
        for (const char* s : { "NOW WITH REAL HOLES", "NOBODY ASKED", "OLD RECIPE: FIRED", "20% FEWER ROWS" }) lines.push_back(make(KD_BLINKIE, 1, 0, s, strip, "sodacan"));
        std::tie(claimX, claimY) = at(.29f, big ? .755f : .74f); lineY = (int)(h * .855f);
    }

    static void center(const PicP& p, int x, int y, double ms) { drawPic(p, x - p->w / 2, y - p->h / 2, ms); }
    void print(int X, int y, const str& s, u32 c) const { ut(X + (w - textW(UI(), s)) / 2, y, s, c); }
    void draw(int X, int Y, double ms) const {
        ClipTo k({ X, Y, w, h }); fillB(X, Y, w, h, IN9);
        if (auto g = POOL.ready(rays)) blitTo(*g, frameOf(*g, ms), X + w / 2 - h / 2, Y, h, h);
        for (auto& p : parts) center(p.pic, X + p.x, Y + p.y, ms);
        const int turn = (int)(ms / TURN_MS);
        center(claims[turn % claims.size()], X + claimX, Y + claimY, ms); center(lines[turn / 2 % lines.size()], X + w / 2, Y + lineY, ms);
        const int foot = Y + h - 36; fillB(X, foot, w, 36, IK);
        print(X, foot + 3, big ? "*Taste not included. Contains gaps." : "*Taste not included.", IS);
        if (fmod(ms, 1000) < 700) print(X, foot + 19, "Press Enter", IY);
    }
};
