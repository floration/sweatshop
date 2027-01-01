// The window: the picture, the strip of clips, the timeline and three buttons.
#pragma once
#include "canvas.h"
#include "encode.h"
#include "player.h"
#ifdef _WIN32
#include "dialog.h"
#else
#include "linux/dialog.h"
#endif

struct Clip {
    std::shared_ptr<Movie> movie;
    int first = 0, last = 0;            // the marked part, both included
    int cur = 0;                        // the frame we are looking at
    double viewL = 0, viewR = 1;        // visible part of the timeline, in frames
    std::shared_ptr<Picture> thumb;     // of the first frame

    int frames() const { return last - first + 1; }
    double sec() const { return movie->endTime(last) - movie->timeOf(first); }
};

struct App {
    // Blocks never change size: 10 of them, the + and the margins are exactly 1280 wide
    enum { kBlock = 118, kGap = 4, kAdd = 28, kThumb = 27, kMargin = 16 };
    // what the mouse is on. A block is hBlock + its index, the x on it is hRemove + its index
    enum Spot { hNone = -1, hPlayhead, hStart, hEnd, hPlay, hExport, hFit, hLimit, hAdd, hScroll, hView, hPan, hBlock = 100, hRemove = 100000 };
    enum Handle { Playhead, Start, End };

    HWND wnd = 0;
    int W = 1280, H = 720, sc = 1;      // sc: screen pixels per pixel of ours
    bool mute = false, ticking = false;
    Canvas2D g;
    Box4 rView, rStrip, rBar, rLine, rLineBar, rPlay, rExport, rFit;

    std::vector<Clip> clips;
    int active = -1;                    // the selected clip
    Handle touched = Playhead;          // what the arrow keys move
    std::unique_ptr<Player> player, ahead;      // ahead: the next clip, made ready while this one plays
    int aheadFor = -1, playEnd = 0;
    std::wstring why;                   // why Export has to re-encode, empty = it does not
    std::wstring note;                  // the latest news, next to the buttons
    bool bad = false;                   // and it is not good news

    int drag = hNone, hot = hNone, pressX = 0, grabX = 0, dragX = 0, scroll = 0;
    bool carrying = false;              // a block is being moved
    double panAt = 0;

    struct Opening { std::wstring path; int at; bool reveal; };
    std::deque<Opening> queue;
    std::vector<Clip> loaded;
    std::wstring loadErr;
    std::thread loader;
    bool loading = false;

    std::thread saver;
    bool saving = false, saveOk = false, fitting = false, encoding = false;     // fitting: "Export to 20 MB"
    int64_t limit = kDiscordLimit;      // of that button, in bytes
    bool typing = false, typeOver = false;      // the number on it is being changed; typeOver: the next key replaces all of it
    std::wstring typed;
    Job job;
    FitResult result;
    std::wstring outPath, savingWhy;

    Clip& clip() { return clips[active]; }
    bool empty() const { return clips.empty(); }
    int count() const { return (int)clips.size(); }
    void redraw() { InvalidateRect(wnd, 0, 0); }
    void say(const std::wstring& s, bool isBad = false) { note = s; bad = isBad; }
    Clips refs() const { return refs(clips); }
    static Clips refs(const std::vector<Clip>& clips) { Clips r; for (auto& c : clips) r.push_back({ c.movie.get(), c.first, c.last }); return r; }

    // ---------------------------------------------------------------- layout

    void layout() {
        int m = kMargin * sc, y = H - 44 * sc, button = 28 * sc;
        rView = { 0, 0, W, H - 216 * sc };
        rStrip = { m, H - 204 * sc, W - m - (kAdd + kGap) * sc, H - 144 * sc };
        rBar = { m, H - 139 * sc, W - m, H - 131 * sc };
        rLine = { m, H - 102 * sc, W - m, H - 62 * sc };
        rLineBar = { m, H - 55 * sc, W - m, H - 47 * sc };
        rPlay = { m, y, m + 64 * sc, y + button };
        rExport = { W - m - 96 * sc, y, W - m, y + button };
        rFit = { rExport.left - 144 * sc, y, rExport.left - 8 * sc, y + button };
        scrollTo(scroll);
        g.resize(W, H);
        for (Player* p : { player.get(), ahead.get() }) if (p) { Box4 r = pictureRect(*p->movie); p->resize(r.w(), r.h()); }
    }
    Box4 pictureRect(const Movie& m) const {
        Size s = shownSize(m.vt());
        double k = std::min(rView.w() / s.w, rView.h() / s.h);
        int w = std::max(2, (int)(s.w * k + .5)), h = std::max(2, (int)(s.h * k + .5)), x = (rView.w() - w) / 2, y = (rView.h() - h) / 2;
        return { x, y, x + w, y + h };
    }

    // the field with the number in "Export to 20 MB"
    Box4 limitRect() {
        int before = g.textWidth(Small, L"Export to "), field = g.textWidth(Small, L"00000") + 8 * sc, after = g.textWidth(Small, L" MB");
        int x = rFit.midX() - (before + field + after) / 2 + before;
        return { x, (int)rFit.top + 5 * sc, x + field, (int)rFit.bottom - 5 * sc };
    }

    int xOf(double frame) { return rLine.left + (int)floor((frame - clip().viewL) / (clip().viewR - clip().viewL) * rLine.w() + .5); }
    double frameAt(int x) { return clip().viewL + (double)(x - rLine.left) / rLine.w() * (clip().viewR - clip().viewL); }
    void view(double from, double width) {
        Clip& c = clip();
        width = std::min<double>(width, c.movie->frames());
        c.viewL = clamp(from, 0.0, c.movie->frames() - width);
        c.viewR = c.viewL + width;
    }
    bool zoomedIn() { return clip().viewR - clip().viewL < clip().movie->frames() - .5; }
    // the handle of the scroll bar under the timeline, which is only there when zoomed in
    Box4 lineThumb() {
        const Clip& c = clip();
        double all = c.movie->frames(), width = c.viewR - c.viewL;
        int w = std::max(24 * sc, (int)(rLineBar.w() * width / all + .5));
        int x = rLineBar.left + (int)((rLineBar.w() - w) * c.viewL / std::max(1.0, all - width) + .5);
        return { x, (int)rLineBar.top, x + w, (int)rLineBar.bottom };
    }

    int pitch() const { return (kBlock + kGap) * sc; }
    int stripWidth() const { return count() * pitch() - kGap * sc; }
    int maxScroll() const { return std::max(0, stripWidth() - rStrip.w()); }
    void scrollTo(int s) { scroll = clamp(s, 0, maxScroll()); }
    Box4 blockAt(int x) const { return { x, (int)rStrip.top, x + kBlock * sc, (int)rStrip.bottom }; }
    Box4 blockRect(int i) const { return blockAt(rStrip.left + i * pitch() - scroll); }
    Box4 crossRect(const Box4& b) const { return { (int)b.right - 16 * sc, (int)b.top, (int)b.right, (int)b.top + 16 * sc }; }
    int stripEnd() const { return std::min<int>(rStrip.left + stripWidth(), rStrip.right); }     // of the blocks, or of the strip if it is full
    Box4 addRect() const { int x = stripEnd() + kGap * sc; return { x, (int)rStrip.top, x + kAdd * sc, (int)rStrip.bottom }; }
    int carriedX() const { return clamp<int>(dragX - grabX, rStrip.left, stripEnd() - kBlock * sc); }
    Box4 scrollThumb() const {
        int w = std::max(24 * sc, MulDiv(rBar.w(), rStrip.w(), std::max(1, stripWidth())));
        int x = rBar.left + MulDiv(rBar.w() - w, scroll, std::max(1, maxScroll()));
        return { x, (int)rBar.top, x + w, (int)rBar.bottom };
    }
    void reveal(int i) {
        Box4 r = blockRect(i);
        if (r.left < rStrip.left) scrollTo(scroll + r.left - rStrip.left);
        else if (r.right > rStrip.right) scrollTo(scroll + r.right - rStrip.right);
    }

    // ---------------------------------------------------------------- drawing

    template <class... T> static std::wstring format(const wchar_t* f, T... values) { wchar_t b[128]; swprintf(b, 128, f, values...); return b; }

    static std::wstring clock(double sec) {
        int64_t ms = std::max<int64_t>(0, llround(sec * 1000));
        int h = (int)(ms / 3600000), m = (int)(ms / 60000 % 60), s = (int)(ms / 1000 % 60), rest = (int)(ms % 1000);
        return h ? format(L"%d:%02d:%02d.%03d", h, m, s, rest) : format(L"%02d:%02d.%03d", m, s, rest);
    }
    void centered(Font f, const Box4& r, int y, const std::wstring& s, uint32_t color) { g.text(f, r.midX() - g.textWidth(f, s) / 2, y, s, color); }

    void render() {
        g.rect(0, 0, W, H, cBack);
        if (empty()) drawEmpty();
        else {
            drawPicture();
            drawStrip();
            drawTimes();
            drawTimeline();
            drawButtons();
        }
        g.finish();
    }
    void drawEmpty() {
        Box4 all = { 0, 0, W, H };
        std::wstring s = loading ? L"Reading..." : !note.empty() ? note : L"Drop videos here";
        centered(Big, all, H / 2 - 14 * sc, g.fit(Big, s, W - 2 * kMargin * sc), bad ? cRed : cInk);
        if (!loading) centered(Small, all, H / 2 + 20 * sc, bad ? L"Drop another video or click to pick one" : L"or click to pick some. mp4, mov, m4v, mkv, webm", cDim);
    }
    void drawPicture() {
        g.rect(rView, cBlack);
        auto p = player->picture();
        if (!p) p = clip().thumb;           // the small one until the first real one is there
        if (p) g.image(*p, pictureRect(*clip().movie));
        if (!player->dead) return;
        g.rect(0, 0, W, 24 * sc, cBack);
        g.text(Small, 16 * sc, 5 * sc, g.fit(Small, noPicture(), W - 32 * sc), cInk);
    }

    void drawStrip() {
        g.clip(rStrip.left, rStrip.right);
        for (int i = 0; i < count(); i++) {
            Box4 r = blockRect(i);
            if (r.right <= rStrip.left || r.left >= rStrip.right) continue;
            if (carrying && i == active) g.rect(r, cStrip); else drawBlock(i, r);
        }
        if (carrying) drawBlock(active, blockAt(carriedX()));
        g.noClip();
        if (maxScroll()) {
            g.rect(rBar, cStrip);
            g.rect(scrollThumb(), drag == hScroll || hot == hScroll ? cInk : cSelected);
        }

        Box4 add = addRect();
        g.rect(add, hot == hAdd ? cButtonHot : cButton);
        int x = add.midX(), y = add.midY(), arm = 5 * sc;
        if (loading) for (int i : { -arm, 0, arm }) g.rect(x + i - sc, y - sc, x + i + sc, y + sc, cInk);
        else {
            g.rect(x - arm, y - sc, x + arm, y + sc, cInk);
            g.rect(x - sc, y - arm, x + sc, y + arm, cInk);
        }
    }
    void drawBlock(int i, const Box4& r) {
        const Clip& c = clips[i];
        bool on = i == active, hover = hot == hBlock + i || hot == hRemove + i, cross = hover && !carrying;
        uint32_t ink = on ? cInk : cDim;
        g.rect(r, on ? cInk : hover ? cButtonHot : cButton);
        if (on) g.rect(r.grown(-2 * sc), cButtonHot);

        int l = r.left + 4 * sc, right = r.right - 4 * sc, y = r.top + 19 * sc;
        g.text(Small, l, r.top + 3 * sc, g.fit(Small, nameOf(c.movie->path), right - l - (cross ? 14 * sc : 0)), ink);
        if (c.thumb) {
            int full = kThumb * sc, most = 48 * sc, h = full, w = std::max(1, (int)((double)c.thumb->w * h / c.thumb->h + .5));
            if (w > most) { h = std::max(1, h * most / w); w = most; }
            int top = y + (full - h) / 2;
            g.image(*c.thumb, { l, top, l + w, top + h });
        }
        std::wstring length = clock(c.sec());
        if (g.textWidth(Small, length) > right - l - 50 * sc) length.resize(length.size() - 4);     // hours: no room for milliseconds
        g.text(Small, right - g.textWidth(Small, length), y + 7 * sc, length, ink);

        // the whole video as a bar, the part that is kept is bright
        int bottom = r.bottom - 4 * sc, top = bottom - 7 * sc;
        double k = (double)(right - l) / c.movie->frames();
        int a = l + (int)(c.first * k), b = l + (int)ceil((c.last + 1) * k);
        if (b - a < 2 * sc) { a = std::min(a, right - 2 * sc); b = a + 2 * sc; }
        g.rect(l, top, right, bottom, cBack);
        g.rect(a, top, b, bottom, ink);

        if (!cross) return;
        Box4 q = crossRect(r);
        g.rect(q, hot == hRemove + i ? cRed : cBack);
        for (int j = 0; j < 6; j++) for (int side : { j, 5 - j }) {
            int x = q.left + (5 + side) * sc, yy = q.top + (5 + j) * sc;
            g.rect(x, yy, x + sc, yy + sc, cInk);
        }
    }

    void drawTimes() {
        const Clip& c = clip();
        auto stamp = [&](int f) { return clock(c.movie->timeOf(f)) + format(L"  f%d", f); };
        std::wstring a = L"Start " + stamp(c.first), b = stamp(c.cur), z = L"End " + stamp(c.last);
        int y = H - 124 * sc, wa = g.textWidth(Small, a), wb = g.textWidth(Small, b), wz = g.textWidth(Small, z);
        g.text(Small, rLine.left, y, a, touched == Start ? cInk : cDim);
        g.text(Small, rLine.right - wz, y, z, touched == End ? cInk : cDim);
        if (wa + wb + wz + 60 * sc < rLine.w()) g.text(Small, (W - wb) / 2, y, b, touched == Playhead ? cInk : cDim);
    }
    void drawTimeline() {
        const Clip& c = clip();
        const int top = rLine.top, bottom = rLine.bottom, over = 4 * sc, handle = 6 * sc;
        auto inside = [&](double f) { return f >= c.viewL - 1e-6 && f <= c.viewR + 1e-6; };
        g.rect(rLine, cStrip);
        g.rect(clamp<int>(xOf(c.first), rLine.left, rLine.right), top, clamp<int>(xOf(c.last + 1), rLine.left, rLine.right), bottom, cSelected);

        // single frames, once there is room for them
        if (rLine.w() / (c.viewR - c.viewL) >= 6 * sc) for (int f = (int)ceil(c.viewL); f < c.viewR; f++) g.rect(xOf(f), bottom - 8 * sc, xOf(f) + 1, bottom, cBack);
        // key frames: small marks along the top
        auto& keys = c.movie->keys;
        auto k = std::lower_bound(keys.begin(), keys.end(), (int)ceil(c.viewL)), end = std::lower_bound(k, keys.end(), (int)ceil(c.viewR));
        if ((end - k) * 5 * sc < rLine.w()) for (; k < end; ++k) g.rect(xOf(*k), top, xOf(*k) + sc, top + 7 * sc, cInk);

        if (inside(c.first)) { int x = xOf(c.first); g.rect(x - handle, top - over, x, bottom + over, touched == Start || hot == hStart ? cWhite : cInk); }
        if (inside(c.last + 1)) { int x = xOf(c.last + 1); g.rect(x, top - over, x + handle, bottom + over, touched == End || hot == hEnd ? cWhite : cInk); }
        if (inside(c.cur) && c.cur < c.viewR) { int x = xOf(c.cur); g.rect(x, top - over, x + 2 * sc, bottom + over, cRed); }

        if (!zoomedIn()) return;
        g.rect(rLineBar, cStrip);
        g.rect(lineThumb(), drag == hView || hot == hView ? cInk : cSelected);
    }

    void drawButton(const Box4& r, const std::wstring& s, Spot spot, bool enabled) {
        g.rect(r, hot == spot && enabled ? cButtonHot : cButton);
        centered(Small, r, r.midY() - 7 * sc, s, enabled ? cInk : cDim);
    }
    // the button that was pressed turns into progress and Cancel
    void drawExport(const Box4& r, const std::wstring& s, Spot spot, bool pressed) {
        if (!saving || !pressed) { drawButton(r, s, spot, !saving); return; }
        g.rect(r, cButton);
        g.rect(r.left, r.top, r.left + r.w() * job.permille / 1000, r.bottom, cSelected);
        centered(Small, r, r.midY() - 7 * sc, L"Cancel", cInk);
    }
    void drawFit() {
        drawExport(rFit, L"", hFit, fitting);
        if (saving && fitting) return;
        Box4 r = limitRect();
        uint32_t ink = saving ? cDim : cInk;
        std::wstring s = typing ? typed : limitText();
        int y = rFit.midY() - 7 * sc, w = g.textWidth(Small, s), x = r.midX() - w / 2;
        g.text(Small, r.left - g.textWidth(Small, L"Export to "), y, L"Export to ", ink);
        g.text(Small, r.right, y, L" MB", ink);
        g.rect(r, typing || (hot == hLimit && !saving) ? cInk : cSelected);
        g.rect(r.grown(-sc), cBack);
        if (typing && typeOver) g.rect(x - 2 * sc, r.top + 3 * sc, x + w + sc, r.bottom - 3 * sc, cSelected);
        g.text(Small, x, y, s, ink);
        if (typing && !typeOver) g.rect(x + w, r.top + 4 * sc, x + w + sc, r.bottom - 4 * sc, cInk);
    }
    void drawButtons() {
        drawButton(rPlay, player->playing ? L"Stop" : L"Play", hPlay, true);
        drawExport(rExport, L"Export", hExport, !fitting);
        drawFit();

        double sec = 0;
        int frames = 0;
        for (auto& c : clips) { sec += c.sec(); frames += c.frames(); }
        std::wstring length = (count() > 1 ? L"Total " : L"Length ") + clock(sec) + format(L"  %d frame%ls", frames, frames == 1 ? L"" : L"s"), news = note;
        if (saving && encoding) news = job.pass < 2 ? L"Encoding" : format(L"Fitting the size, pass %d", (int)job.pass);
        if (news.empty() && !why.empty()) news = L"Export will re-encode: " + why;

        int x = rPlay.right + 16 * sc, y = rPlay.top + 7 * sc, end = rFit.left - 16 * sc, newsX = x + g.textWidth(Small, length) + 24 * sc;
        if (!news.empty() && newsX + g.textWidth(Small, news) > end) newsX = x;     // no room for both: the news wins
        else g.text(Small, x, y, g.fit(Small, length, end - x), cInk);
        if (!news.empty()) g.text(Small, newsX, y, g.fit(Small, news, end - newsX), bad ? cRed : cDim);
    }

    // ---------------------------------------------------------------- clips

    std::unique_ptr<Player> makePlayer(int i, int frame) {
        std::unique_ptr<Player> p(new Player(clips[i].movie, wnd, mute));
        Box4 r = pictureRect(*clips[i].movie);
        p->resize(r.w(), r.h());
        p->show(frame);
        return p;
    }
    void dropAhead() { ahead.reset(); aheadFor = -1; }

    void select(int i) {
        if (i == active) return;
        halt();
        active = i;
        touched = Playhead;
        if (aheadFor == i && ahead) player = std::move(ahead);
        else if (!player || player->movie != clip().movie) { player.reset(); player = makePlayer(i, clip().cur); }
        dropAhead();
        reveal(i);
        player->show(clip().cur);
        SetWindowTextW(wnd, (nameOf(clip().movie->path) + L" - ggcrop").c_str());
        redraw();
    }
    // the order, the number or a start changed
    void changed() {
        scrollTo(scroll);
        dropAhead();
        why.clear();
        if (count() > 1) canJoin(refs(), why);
        refreshThumb();
        redraw();
    }
    // the picture on a block is the clip's first frame. Taken from the big one when that shows it
    void refreshThumb() {
        if (empty() || drag == hStart) return;
        Clip& c = clip();
        if (c.thumb && c.thumb->frame == c.first) return;
        auto p = player->picture();
        if (!p || p->frame != c.first) return;
        c.thumb = std::make_shared<Picture>();
        shrink(*p, kThumb * sc, *c.thumb);
    }
    void remove(int i) {
        if (i < 0 || i >= count()) return;
        if (count() == 1) { clear(); return; }
        drag = hot = hNone;
        carrying = false;
        say(L"");
        dropAhead();
        int next = i < active ? active - 1 : active;
        bool selected = i == active;
        if (selected) halt();
        clips.erase(clips.begin() + i);
        active = selected ? -1 : next;
        if (selected) select(std::min(i, count() - 1));
        changed();
    }
    void clear() {
        player.reset();
        dropAhead();
        clips.clear();
        active = -1;
        scroll = 0;
        drag = hot = hNone;
        carrying = typing = false;
        why.clear();
        say(L"");
        SetWindowTextW(wnd, L"ggcrop");
        redraw();
    }

    // ---------------------------------------------------------------- opening files, one after the other on a thread

    // at: place on the strip, -1 = the end
    void open(std::vector<std::wstring> paths, int at = -1) {
        std::sort(paths.begin(), paths.end(), [](const std::wstring& a, const std::wstring& b) {
            return CompareStringEx(LOCALE_NAME_USER_DEFAULT, LINGUISTIC_IGNORECASE | SORT_DIGITSASNUMBERS, a.c_str(), -1, b.c_str(), -1, 0, 0, 0) == CSTR_LESS_THAN;
        });
        if (!loading) say(L"");
        for (auto& p : paths) queue.push_back({ p, at, !empty() });
        loadNext();
    }
    void open(const std::wstring& path, int at = -1) { open(std::vector<std::wstring>{ path }, at); }

    void loadNext() {
        if (loading || queue.empty()) return;
        loading = true;
        loader = std::thread([this, path = queue.front().path, thumbH = kThumb * sc] {
            CoInitializeEx(0, COINIT_MULTITHREADED);
            loaded.clear();
            loadErr.clear();
            try { load(path, thumbH); } catch (...) { loaded.clear(); loadErr = L"This file is damaged."; }
            CoUninitialize();
            PostMessageW(wnd, WM_LOADED, 0, 0);
        });
        redraw();
    }
    void load(const std::wstring& path, int thumbH) {
        auto m = std::make_shared<Movie>();
        if (!openMovie(*m, path)) { loadErr = m->err.empty() ? L"Can't read this file." : m->err; return; }
        auto parts = m->parts;              // a file joined before comes apart again
        if (parts.size() < 2) parts = { { 0, m->frames() - 1, 0 } };
        for (auto& p : parts) {
            Clip c;
            c.movie = m;
            c.first = c.cur = p.first;
            c.last = p.last;
            c.viewR = m->frames();
            loaded.push_back(c);
        }
        // the software decoder starts faster, and for one picture that is what counts
        for (bool gpu : { false, true }) {
            VideoDecoder d(*m);
            if (!d.open(gpu)) continue;
            Size s = shownSize(m->vt());
            int thumbW = std::max(1, (int)(s.w * thumbH / s.h + .5));
            for (auto& c : loaded) c.thumb = thumbnail(d, c.first, thumbW, thumbH);
            if (loaded[0].thumb) return;
        }
    }
    static std::shared_ptr<Picture> thumbnail(VideoDecoder& d, int frame, int w, int h) {
        d.seekFrame(frame);
        Decoded s;
        int place = -1;
        VideoDecoder::Step r;
        do r = d.step(s, place); while (r == VideoDecoder::Busy || (r == VideoDecoder::Frame && place < d.t.firstShown + frame));
        auto p = std::make_shared<Picture>();
        p->frame = frame;
        return r == VideoDecoder::Frame && d.toScreen(s, w, h, *p) ? p : nullptr;
    }
    void onLoaded() {
        loader.join();
        loading = false;
        Opening o = queue.front();
        queue.pop_front();
        if (!loadErr.empty()) say(empty() && queue.empty() ? loadErr : nameOf(o.path) + L": " + loadErr, true);
        else {
            int at = o.at < 0 ? count() : std::min(o.at, count()), n = (int)loaded.size();
            clips.insert(clips.begin() + at, loaded.begin(), loaded.end());
            if (active >= at) active += n;
            if (active < 0) select(at);
            for (auto& q : queue) if (q.at >= at) q.at += n;
            if (o.reveal && !carrying) reveal(at + n - 1);
            changed();
        }
        loaded.clear();
        loadNext();
        redraw();
    }
    void pick() {
        std::wstring err;
        auto paths = askForVideos(wnd, err);
        if (!paths.empty()) open(paths);
        if (!err.empty()) { say(err, true); redraw(); }
    }
    void onDrop(HDROP d) {
        std::vector<std::wstring> paths;
        for (UINT i = 0, n = DragQueryFileW(d, 0xffffffff, 0, 0); i < n; i++) {
            std::wstring s(DragQueryFileW(d, i, 0, 0), 0);
            DragQueryFileW(d, i, &s[0], (UINT)s.size() + 1);
            paths.push_back(s);
        }
        POINT p;
        int at = -1;        // between two blocks: that is where they go
        if (DragQueryPoint(d, &p) && !empty() && p.y >= rStrip.top && p.y < rStrip.bottom) at = clamp((int)floor((double)(p.x - rStrip.left + scroll) / pitch() + .5), 0, count());
        DragFinish(d);
        open(paths, at);
    }

    // ---------------------------------------------------------------- frames and playing

    void halt() { if (player && player->playing) player->stop(); }

    // goes to a frame, and takes a handle along
    void go(int f, Handle what) {
        if (empty()) return;
        halt();
        Clip& c = clip();
        int before = c.first;
        f = clamp(f, 0, c.movie->frames() - 1);
        if (what == Start) c.first = f = std::min(f, c.last);
        if (what == End) c.last = f = std::max(f, c.first);
        c.cur = f;
        touched = what;
        if (what != Playhead && !loading) say(L"");
        double at = what == End ? f + 1 : f, width = c.viewR - c.viewL;
        if (drag < 0 && (at < c.viewL || at + (what != End) > c.viewR)) view(at - width / 2, width);
        player->show(f);
        if (c.first != before && drag < 0) changed();
        redraw();
    }
    void zoom(double k, int x) {
        Clip& c = clip();
        double f = frameAt(x), all = c.movie->frames(), part = (f - c.viewL) / (c.viewR - c.viewL);
        double width = clamp((c.viewR - c.viewL) * k, std::min(12.0, all), all);
        view(f - part * width, width);
        redraw();
    }
    void togglePlay() {
        if (empty()) return;
        if (player->playing) { halt(); redraw(); return; }
        if (clip().cur == clip().last && active > 0 && active == count() - 1) { select(0); clip().cur = clip().first; }     // at the very end: start over
        else if (clip().cur == clip().last) clip().cur = clip().first;
        else if (clip().cur == clip().movie->frames() - 1) clip().cur = 0;
        run();
    }
    void run() {
        const Clip& c = clip();
        playEnd = c.cur <= c.last ? c.last : c.movie->frames() - 1;
        touched = Playhead;
        player->show(c.cur);
        player->play(c.movie->timeOf(c.cur), c.movie->endTime(playEnd));
        redraw();
    }
    void playOn() {
        double t = player->now();
        int f = std::min(clip().movie->frameAt(t), playEnd);
        bool goesOn = playEnd == clip().last && active + 1 < count();
        if (goesOn && aheadFor != active + 1 && player->until - t < 1.5) {
            aheadFor = active + 1;
            ahead = makePlayer(aheadFor, clips[aheadFor].first);
        }
        if (t >= player->until) {
            halt();
            redraw();
            f = playEnd;
            if (goesOn) {           // straight on into the next clip
                clip().cur = f;
                select(active + 1);
                clip().cur = clip().first;
                run();
                return;
            }
        }
        Clip& c = clip();
        if (f == c.cur) return;
        bool wasInView = c.cur < c.viewR;       // if not, someone scrolled away and wants to stay there
        c.cur = f;
        player->show(f);
        if (f >= c.viewR && wasInView && drag < 0) view(f, c.viewR - c.viewL);
        redraw();
    }

    // ---------------------------------------------------------------- exporting, on a thread

    void save(bool fit) {
        if (empty() || saving) return;
        halt();
        changed();
        fitting = fit;
        savingWhy = why;
        encoding = fitting || !why.empty();

        const std::wstring& src = clips[0].movie->path;
        size_t slash = src.find_last_of(L"\\/"), dot = src.find_last_of(L'.');
        if (dot == std::wstring::npos || (slash != std::wstring::npos && dot < slash)) dot = src.size();
        std::wstring base = src.substr(0, dot) + (fitting ? L"_" + limitText() + L"mb" : L"_cut");
        std::wstring ext = encoding || clips[0].movie->mkv || dot == src.size() ? L".mp4" : src.substr(dot);
        outPath = base + ext;
        for (int i = 2; GetFileAttributesW(outPath.c_str()) != INVALID_FILE_ATTRIBUTES; i++) outPath = base + std::to_wstring(i) + ext;

        saving = true;
        say(L"");
        job.cancel = false;
        job.permille = job.pass = 0;
        job.err.clear();
        result = FitResult();
        saver = std::thread([this, list = clips] {
            CoInitializeEx(0, COINIT_MULTITHREADED);
            if (encoding) SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
            try { saveOk = encoding ? exportFit(refs(list), outPath, fitting ? limit : 0, job, result) : exportCut(refs(list), outPath, job); }
            catch (...) { saveOk = job.fail(L"Export failed."); }
            CoUninitialize();
            PostMessageW(wnd, WM_SAVED, 0, 0);
        });
        redraw();
    }
    void onSaved() {
        saver.join();
        saving = false;
        redraw();
        if (!saveOk) { say(job.err, !job.cancel); return; }
        std::wstring s = L"Saved " + nameOf(outPath);
        if (fitting) s += result.size >= 1000000 ? format(L", %.1f MB", ceil(result.size / 1e5) / 10) : format(L", %.0f KB", ceil(result.size / 1e3));
        else if (encoding) s += L", re-encoded: " + savingWhy;
        if (result.soundMissing) s += std::wstring(L", sound missing: ") + kDecoderName + L" can't decode it";
        say(s);
    }

    // ---------------------------------------------------------------- mouse and keys

    int spotAt(int x, int y) {
        if (empty()) return hNone;
        if (rPlay.has(x, y)) return hPlay;
        if (rExport.has(x, y)) return hExport;
        if (rFit.has(x, y)) return !saving && limitRect().has(x, y) ? hLimit : hFit;
        if (addRect().has(x, y)) return hAdd;
        if (maxScroll() && Box4(rBar.left, rBar.top - 2 * sc, rBar.right, rBar.bottom + 2 * sc).has(x, y)) return hScroll;
        if (rStrip.has(x, y)) {
            int i = (x - rStrip.left + scroll) / pitch();
            if (i >= count() || !blockRect(i).has(x, y)) return hNone;
            return (crossRect(blockRect(i)).has(x, y) ? hRemove : hBlock) + i;
        }
        if (zoomedIn() && Box4(rLineBar.left, rLineBar.top - 2 * sc, rLineBar.right, rLineBar.bottom + 2 * sc).has(x, y)) return hView;
        int reach = 8 * sc;
        if (y < rLine.top - reach || y >= rLine.bottom + reach) return hNone;
        int toStart = abs(x - (xOf(clip().first) - 3 * sc)), toEnd = abs(x - (xOf(clip().last + 1) + 3 * sc));
        if (toStart <= reach && toStart <= toEnd) return hStart;
        if (toEnd <= reach) return hEnd;
        return x >= rLine.left - reach && x <= rLine.right + reach ? hPlayhead : hNone;
    }
    void grab(int spot) { drag = spot; SetCapture(wnd); }

    // ---- the number in "Export to 20 MB"

    std::wstring limitText() const { return format(L"%g", limit / 1e6); }
    void startTyping() {
        typing = typeOver = true;
        typed = limitText();
        redraw();
    }
    // a number that makes no sense leaves it as it was
    void stopTyping(bool take = true) {
        if (!typing) return;
        typing = false;
        double mb = wcstod(typed.c_str(), 0);
        if (take && mb >= .1) limit = llround(std::min(mb, 9999.0) * 1e6);
        redraw();
    }
    void type(wchar_t c) {
        if (!typing) return;
        if (c == L',') c = L'.';
        bool digit = c >= L'0' && c <= L'9', dot = c == L'.', back = c == L'\b';
        if (!digit && !dot && !back) return;
        if (typeOver) typed.clear();
        else if (back && !typed.empty()) typed.pop_back();
        typeOver = false;
        if (!back && typed.size() < 5 && !(dot && typed.find(L'.') != std::wstring::npos)) typed += c;
        redraw();
    }

    void press(int x, int y) {
        int spot = spotAt(x, y);
        if (spot == hLimit) { startTyping(); return; }
        stopTyping();
        if (spot >= hRemove) { remove(spot - hRemove); return; }
        if (spot >= hBlock) {
            select(spot - hBlock);
            reveal(active);
            pressX = x;
            grabX = x - blockRect(active).left;
            grab(hBlock);
            redraw();
            return;
        }
        switch (spot) {
        case hPlay: togglePlay(); break;
        case hAdd: pick(); break;
        case hExport: case hFit:
            if (!saving) save(spot == hFit);
            else if (fitting == (spot == hFit)) job.cancel = true;
            break;
        case hScroll: case hView: {
            Box4 t = spot == hView ? lineThumb() : scrollThumb();
            grabX = x >= t.left && x < t.right ? x - t.left : t.w() / 2;
            grab(spot);
            dragTo(x);
            break;
        }
        case hPlayhead: grab(hPlayhead); dragTo(x); break;
        case hStart: grab(hStart); go(clip().first, Start); break;
        case hEnd: grab(hEnd); go(clip().last, End); break;
        }
    }
    void release() {
        bool moved = carrying, startMoved = drag == hStart;
        drag = hNone;
        carrying = false;
        if (moved) { hot = hNone; reveal(active); }
        if (moved || startMoved) changed();
        redraw();
    }
    void dragTo(int x) {
        dragX = x;
        redraw();
        if (drag == hScroll) {
            int room = rBar.w() - scrollThumb().w();
            if (room > 0) scrollTo(MulDiv(x - grabX - rBar.left, maxScroll(), room));
            return;
        }
        if (drag == hBlock) { carry(x); return; }
        double width = clip().viewR - clip().viewL;
        if (drag == hView) {
            int room = rLineBar.w() - lineThumb().w();
            if (room > 0) view((double)(x - grabX - rLineBar.left) / room * (clip().movie->frames() - width), width);
            return;
        }
        if (drag == hPan) { view(clip().viewL + panAt - frameAt(x), width); return; }
        // past the end of the timeline: scroll it
        if (x < rLine.left) view(clip().viewL - width * .03, width);
        if (x > rLine.right) view(clip().viewL + width * .03, width);
        double f = frameAt(clamp<int>(x, rLine.left, rLine.right));
        if (drag == hPlayhead) go((int)floor(f), Playhead);
        if (drag == hStart) go((int)floor(f + .5), Start);
        if (drag == hEnd) go((int)floor(f + .5) - 1, End);
    }
    // moves the selected block, the others make room
    void carry(int x) {
        if (count() < 2 || (!carrying && abs(x - pressX) < 5 * sc)) return;
        if (!carrying) halt();
        carrying = true;
        int to = clamp((carriedX() + kBlock * sc / 2 - (int)rStrip.left + scroll) / pitch(), 0, count() - 1);
        auto at = clips.begin() + active;
        if (to > active) std::rotate(at, at + 1, clips.begin() + to + 1);
        if (to < active) std::rotate(clips.begin() + to, at, at + 1);
        if (to != active) { active = to; dropAhead(); }
    }
    void wheel(int x, int y, double notches, bool ctrl) {
        if (empty()) return;
        if (ctrl && y >= rLine.top - 4 * sc && y < rLineBar.bottom + 2 * sc) {      // scrolls the timeline, if there is anything to scroll
            double width = clip().viewR - clip().viewL;
            view(clip().viewL - notches * width * .15, width);
            redraw();
            return;
        }
        if (y >= rStrip.top && y < rBar.bottom + 2 * sc) { scrollTo(scroll - (int)(notches * pitch())); redraw(); }
        else zoom(pow(0.8, notches), clamp<int>(x, rLine.left, rLine.right));
    }
    void hover(int spot) {
        if (spot == hot) return;
        hot = spot;
        redraw();
    }

    void key(WPARAM k) {
        if (typing) {       // the other keys belong to the number, see type()
            if (k == VK_RETURN || k == VK_ESCAPE) stopTyping(k == VK_RETURN);
            return;
        }
        if (k == 'O' && GetKeyState(VK_CONTROL) < 0) { pick(); return; }
        if (empty() || carrying) return;
        Clip& c = clip();
        int step = GetKeyState(VK_SHIFT) < 0 ? 10 : 1, at = touched == Start ? c.first : touched == End ? c.last : c.cur;
        switch (k) {
        case VK_LEFT: go(at - step, touched); break;
        case VK_RIGHT: go(at + step, touched); break;
        case VK_HOME: go(c.first, Playhead); break;
        case VK_END: go(c.last, Playhead); break;
        case VK_SPACE: togglePlay(); break;
        case VK_DELETE: remove(active); break;
        case VK_RETURN: save(false); break;
        case VK_ESCAPE: if (saving) job.cancel = true; else { halt(); redraw(); } break;
        case 'I':
            if (c.cur > c.last) c.last = c.movie->frames() - 1;
            go(c.cur, Start);
            touched = Playhead;
            break;
        case 'O':
            if (c.cur < c.first) { c.first = 0; changed(); }
            go(c.cur, End);
            touched = Playhead;
            break;
        }
    }

    // ---------------------------------------------------------------- window

    // The timer only runs while something moves by itself. Otherwise the app does nothing at all
    void updateTimer() {
        bool need = saving || carrying || (player && player->playing);
        if (need == ticking) return;
        ticking = need;
        if (need) { timeBeginPeriod(1); SetTimer(wnd, 1, 8, 0); }
        else { KillTimer(wnd, 1); timeEndPeriod(1); }
    }
    void tick() {
        if (saving) redraw();
        if (carrying) {         // carried to an edge: the strip follows
            int edge = 24 * sc, before = scroll;
            if (dragX < rStrip.left + edge) scrollTo(scroll - 5 * sc);
            if (dragX > rStrip.right - edge) scrollTo(scroll + 5 * sc);
            if (scroll != before) dragTo(dragX);
        }
        if (player && player->playing) playOn();
    }

    LRESULT handle(UINT msg, WPARAM w, LPARAM l) {
        int x = GET_X_LPARAM(l), y = GET_Y_LPARAM(l);
        switch (msg) {
        case WM_SIZE:
            if (w == SIZE_MINIMIZED || !LOWORD(l) || !HIWORD(l)) return 0;
            W = LOWORD(l);
            H = HIWORD(l);
            layout();
            redraw();
            return 0;
        case WM_DPICHANGED: {
            sc = std::max(1, (HIWORD(w) + 48) / 96);
            g.setScale(sc);
            const RECT& r = *(RECT*)l;
            SetWindowPos(wnd, 0, r.left, r.top, r.right - r.left, r.bottom - r.top, SWP_NOZORDER | SWP_NOACTIVATE);
            layout();
            redraw();
            return 0;
        }
        case WM_GETMINMAXINFO: ((MINMAXINFO*)l)->ptMinTrackSize = { 640 * sc, 480 * sc }; return 0;
        case WM_ERASEBKGND: return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC to = BeginPaint(wnd, &ps);
            render();
            BitBlt(to, 0, 0, W, H, g.dc, 0, 0, SRCCOPY);
            EndPaint(wnd, &ps);
            return 0;
        }
        case WM_LBUTTONDOWN:
            if (!empty()) press(x, y);
            else if (!loading) pick();
            return 0;
        case WM_MBUTTONDOWN: {
            int spot = spotAt(x, y);
            if (spot == hPlayhead || spot == hStart || spot == hEnd) { panAt = frameAt(x); grab(hPan); }
            return 0;
        }
        case WM_MOUSEMOVE: {
            if (drag != hNone) { dragTo(x); return 0; }
            TRACKMOUSEEVENT t = { sizeof t, TME_LEAVE, wnd, 0 };
            TrackMouseEvent(&t);
            hover(spotAt(x, y));
            return 0;
        }
        case WM_MOUSELEAVE: if (drag == hNone) hover(hNone); return 0;
        case WM_LBUTTONUP: case WM_MBUTTONUP: if (drag != hNone) { release(); ReleaseCapture(); } return 0;
        case WM_CAPTURECHANGED: if (drag != hNone) release(); return 0;
        case WM_MOUSEWHEEL: {
            POINT p = { x, y };
            ScreenToClient(wnd, &p);
            wheel(p.x, p.y, GET_WHEEL_DELTA_WPARAM(w) / 120.0, LOWORD(w) & MK_CONTROL);
            return 0;
        }
        case WM_KEYDOWN: key(w); return 0;
        case WM_CHAR: type((wchar_t)w); return 0;
        case WM_KILLFOCUS: stopTyping(); return 0;
        case WM_SETCURSOR: {
            if (LOWORD(l) != HTCLIENT) break;
            POINT p;
            GetCursorPos(&p);
            ScreenToClient(wnd, &p);
            SetCursor(LoadCursorW(0, (LPCWSTR)(spotAt(p.x, p.y) == hLimit ? IDC_IBEAM : IDC_ARROW)));
            return 1;
        }
        case WM_DROPFILES: onDrop((HDROP)w); return 0;
        case WM_TIMER: tick(); return 0;
        case WM_PICTURE: refreshThumb(); redraw(); return 0;
        case WM_LOADED: onLoaded(); return 0;
        case WM_SAVED: onSaved(); return 0;
        case WM_DESTROY:
            job.cancel = true;
            if (saver.joinable()) saver.join();
            if (loader.joinable()) loader.join();
            saving = carrying = false;
            player.reset();
            ahead.reset();
            PostQuitMessage(0);
            return 0;
        }
        return DefWindowProcW(wnd, msg, w, l);
    }
    static LRESULT CALLBACK windowProc(HWND h, UINT m, WPARAM w, LPARAM l) {
        App* a = (App*)GetWindowLongPtrW(h, GWLP_USERDATA);
        if (m == WM_NCCREATE) {
            a = (App*)((CREATESTRUCTW*)l)->lpCreateParams;
            a->wnd = h;
            SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)a);
        }
        if (!a) return DefWindowProcW(h, m, w, l);
        LRESULT r = a->handle(m, w, l);
        a->updateTimer();
        return r;
    }
    bool create(bool visible) {
        HINSTANCE in = GetModuleHandleW(0);
        auto icon = [&](int id, int size) { return (HICON)LoadImageW(in, MAKEINTRESOURCEW(id), IMAGE_ICON, GetSystemMetrics(size), GetSystemMetrics(size), 0); };
        WNDCLASSEXW c = { sizeof c };
        c.lpfnWndProc = windowProc;
        c.hInstance = in;
        c.lpszClassName = L"ggcrop";
        c.hCursor = LoadCursorW(0, (LPCWSTR)IDC_ARROW);
        c.hIcon = icon(1, SM_CXICON);
        c.hIconSm = icon(2, SM_CXSMICON);
        RegisterClassExW(&c);

        HDC screen = GetDC(0);
        if (visible) sc = std::max(1, (GetDeviceCaps(screen, LOGPIXELSX) + 48) / 96);
        ReleaseDC(0, screen);
        g.setScale(sc);
        RECT r = { 0, 0, 1280 * sc, 720 * sc };
        AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, 0);
        CreateWindowExW(visible ? WS_EX_ACCEPTFILES : 0, L"ggcrop", L"ggcrop", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top, 0, 0, in, this);
        if (!wnd) return false;
        GetClientRect(wnd, &r);
        W = r.right;
        H = r.bottom;
        layout();
        if (visible) ShowWindow(wnd, SW_SHOWDEFAULT);
        return true;
    }
};

#ifdef _WIN32
inline void startSystem() {
    typedef BOOL(WINAPI * SetDpi)(HANDLE);
    SetDpi perMonitor = (SetDpi)GetProcAddress(GetModuleHandleW(L"user32.dll"), "SetProcessDpiAwarenessContext");
    if (perMonitor) perMonitor((HANDLE)-4); else SetProcessDPIAware();
    // run as administrator, Windows throws away files dropped from Explorer unless these are let in. 0x49 carries their names
    for (UINT m : { (UINT)WM_DROPFILES, (UINT)WM_COPYDATA, 0x49u }) ChangeWindowMessageFilter(m, MSGFLT_ADD);
    CoInitializeEx(0, COINIT_APARTMENTTHREADED);
    MFStartup(MF_VERSION, MFSTARTUP_LITE);
}
#endif
