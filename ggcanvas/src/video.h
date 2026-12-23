// video.h - a video of the painting being made. The painting on the easel is put aside, the recording (record.h) is painted once more
// from a bare canvas by the same simulation, filmed through the camera of the capture screen, and the painting comes back. It ends on
// the real one: how paint mixes has some chance in it, so the second painting is very close, not the same dot for dot.
#pragma once
#include "ui.h"
#include "mp4.h"

struct Film {
    // tall: the height in pixels. secs: how long it may get; 0 for as long as it took, with the waits cut short. bench: tool, tubes and
    // palette beside the picture.
    struct Opt { int tall = 1080; float secs = 30; bool brush = true, bench = true; };
    enum Res { DONE, NOTHING, MEMORY, ENCODER, STOPPED, DISK }; struct Halt { Res why; };
    static const int LEAD = 12, FADE = 20, HOLD = 45;
    App& a; UI& u; std::function<bool(float)> tell; bool show = false; Film(App& x, UI& y) : a(x), u(y) {}
    Opt o; int W = 0, H = 0, pw = 0, ph = 0, count = 0, away = 99, region = 0, frames = 0; float side = 0; double owe = 0, h0 = 1 / 60.0, told_ = 0, shown_ = 0; float part = 0; Mp4Out* out = 0; std::vector<u8> px;

    static double frame() { return 1.0 / Mp4Out::FPS; }
    void size(const Opt& q) { o = q; H = ph = q.tall & ~1; pw = (int)(H * SHAPEW[a.shapeId] / SHAPEH[a.shapeId]) & ~1; side = q.bench ? (float)((int)(H * 400 / 900) & ~1) : 0; W = pw + (int)side; }
    // How many seconds of video come out of span seconds on show
    static float length(double span, float secs) { const float rest = (LEAD + FADE + HOLD) / (float)Mp4Out::FPS; return (float)(secs > 0 ? tmin(span, (double)tmax(secs - rest, 1.0f)) : span) + rest; }

    // ---- time ----------------------------------------------------------------------------------------------------------
    void go() { const double n = nowSec(); if (n - told_ < .1) return; told_ = n; if (tell && !tell(part)) throw Halt{ STOPPED }; }
    void drain() { while (!a.ops.empty()) { const float d = (float)tmin(owe, 1 / 60.0); owe -= d; a.frame(tmax(d, .0002f), {}, false); go(); } }
    // g seconds pass in the studio. Long waits go in the big steps of the Wait buttons.
    void pass(double g, bool wait) {
        owe += g; if (wait) { drain(); a.skip = owe; owe = 0; while (a.skip > 0) { a.frame(1 / 60.0f, {}, false); go(); } return; }
        for (;;) { const double h = a.st.on ? h0 : clampv(owe / 4, h0, .1); if (owe < h) return; a.frame((float)h, {}, false); owe -= h; go(); }
    }
    void apply(const Rec::Event& e) {
        const float P = e.p / 4096.0f; switch (e.k) {
        case Rec::SET: { bool loud = false, tip = false; for (auto& s : e.set) { loud = loud || s.first < App::LOUD; tip = tip || s.first == App::LOUD - 1 || s.first == App::LOUD - 2; } if (loud) drain(); a.giveSettings(e.set); if (tip) a.wakeAll(); if (!begun) { begun = true; a.reload(true); } break; }
        case Rec::BEGIN: region = e.region; a.strokeBegin(a.snapped(e.x, e.y, region), P, region); count++; break; case Rec::MOVE: a.strokeMove(a.snapped(e.x, e.y, region), P, e.dt * 1e-4f); break; case Rec::END: a.strokeEnd(P, e.dt * 1e-4f); break; case Rec::DWELL: a.dwell(); break;
        case Rec::RELOAD: a.reload(e.arg != 0); break; case Rec::WASH: a.wash(clampv(e.arg, 0, 2)); break; case Rec::PEEL: a.peelAll(); break; case Rec::PAPER: a.layPaper(clampv(e.arg, 0, (int)NSUPPORT - 1)); break; case Rec::SCRAPE: a.scrape(); break; default: break; }
        if (a.ops.size() > 3000) drain();
    }
    bool begun = false;

    // ---- the picture -----------------------------------------------------------------------------------------------------
    // Where a spot of the canvas is in the picture: the camera only knows the other way round, so this feels its way there
    v2 seen(v2 c) const {
        const float cw = SHAPEW[a.shapeId], ch = SHAPEH[a.shapeId]; const Camera k(a.shot, cw, ch); if (k.lens || !k.inside) c = a.cloth.shown(c); const v2 want = { c.x - cw / 2, c.y - ch / 2 }; float x = 0, y = 0; for (int i = 0; i < 12; i++) {
            const float e = .01f; v2 p, q, r; if (!k.toCanvas(x, y, p) || !k.toCanvas(x + e, y, q) || !k.toCanvas(x, y + e, r)) break; const v2 d = want - p, m = (q - p) * (1 / e), n = (r - p) * (1 / e); const float det = m.x * n.y - m.y * n.x; if (fabsf(det) < 1e-6f) break; x = clampv(x + (d.x * n.y - d.y * n.x) / det, -3.0f, 3.0f); y = clampv(y + (m.x * d.y - m.y * d.x) / det, -3.0f, 3.0f); }
        return { (x + 1) / 2 * pw, (y + 1) / 2 * ph };
    }
    void beside() {
        const float s = u.s, x = pw + 20 * s, R = (float)W; const Rect q = u.filmPal; u.box({ (float)pw, 0, side, q.y }, C_PANEL); u.box({ (float)pw, q.y + q.h, side, H - q.y - q.h }, C_PANEL); u.box({ (float)pw, q.y, q.x - pw, q.h }, C_PANEL); u.box({ q.x + q.w, q.y, R - q.x - q.w, q.h }, C_PANEL); u.shadow(q, 6);
        char b[96]; float y = 46 * s; u.icon(a.tool, { x - 3 * s, y - 22 * s, 30 * s, 30 * s }, C_NOTE); u.text(x + 34 * s, y, TOOL[a.tool].name, C_TEXT, 2); y += 27 * s; const float mm = a.size[a.tool]; snprintf(b, 96, a.tool == T_HAIR ? "%s, %.2f mm" : mm < 2.95f && mm != floorf(mm) ? "%s, %.1f mm" : "%s, %.0f mm", TYPE[a.type].name, mm); u.text(x, y, b, C_DIM, 1); y += 20 * s;
        if (holdsPaint(a.tool) || u.usesTubes()) {
            int n = 0; for (float p : a.parts) n += p > 0; const int most = 6; int k = 0; for (int i = 0; i < NPIG && k < most; i++) if (a.parts[i] > 0) { float um[NPIG] = {}; um[i] = 45 * PIG[i].fill; u.chip({ x, y, 28 * s, 17 * s }, packRGB(paintColor(um, 1.48f, .9f))); if (a.parts[i] != 1) snprintf(b, 96, a.parts[i] == floorf(a.parts[i]) ? "%s, %.0f parts" : "%s, %.2g parts", PIG[i].name, a.parts[i]); else snprintf(b, 96, "%s", PIG[i].name); if (++k == most && n > most) snprintf(b, 96, "and %d more", n - most + 1); u.text(x + 38 * s, y + 13 * s, b, C_TEXT); y += 23 * s; }
            if (holdsPaint(a.tool)) { bool any; const u32 c = u.onBrush(any); y += 8 * s; if (any) u.chip({ x, y, 28 * s, 28 * s }, c); else u.box({ x, y, 28 * s, 28 * s }, C_WELL); u.text(x + 38 * s, y + 18 * s, any ? "On it now" : "Clean", C_DIM); }
        }
        y = q.y - 40 * s; snprintf(b, 96, "Stroke %d of %d", tmin(count, a.rec.strokes), a.rec.strokes); u.text(x, y, b, C_TEXT, 1); y += 20 * s; const int day = (int)(a.studio / 86400), sec = (int)fmod(a.studio, 86400.0); snprintf(b, 96, "Day %d  %02d:%02d:%02d", day + 1, sec / 3600, sec / 60 % 60, sec % 60); u.text(x, y, b, C_DIM); if (a.tilt >= 1) { snprintf(b, 96, "Tipped %.0f deg", a.tilt); u.text(R - 20 * s - u.font.width(0, b), y, b, C_DIM); }
    }
    void page(bool brush) {
        u.v.clear(); u.quad({ 0, 0 }, { (float)pw, 0 }, { (float)pw, (float)ph }, { 0, (float)ph }, { 0, 0 }, { 1, 0 }, { 1, 1 }, { 0, 1 }, rgba(255, 255, 255), -4, 0, 0, 0); if (o.bench) beside(); away = a.st.on ? 0 : away + 1; if (!brush || !o.brush || away > 4 || (region && !o.bench)) return;
        const v2 c = a.st.on && oneShot(a.tool) ? a.st.prev : a.st.last; if (region) { const Rect q = u.filmPal; const float k = q.w / PALW; u.m = { q.x + (c.x - PALX) * k, q.y + (c.y - PALY) * k }; } else { u.m = seen(c); u.zoom = pw / SHAPEW[a.shapeId] * a.shot.zoom; u.pan = u.m - a.cloth.shown(c) * u.zoom; }
        u.cursor();
    }
    // One look at it, while no time passes
    void look(bool brush, bool present) {
        page(brush); const Rect q = u.filmPal; const float off[4] = { 1, -99999, -99999, 0 }, pv[4] = { q.w / PALW, q.x, q.y, 0 }; memcpy(a.G.cv, off, 16); memcpy(a.G.pv, o.bench ? pv : off, 16); a.see = { 0, 0, (float)pw, pw, ph }; a.roomW = 0; a.still = a.shotOn = a.shotDue = true; a.frame(0, u.v, present); a.still = a.shotOn = false;
    }
    bool dull() const { for (int i = 0; i < NTILE; i++) { const int k = a.chunkOf(i); if (a.vk.ck[k].region >= 0 && a.vk.painted(k) && (a.stale[i] || a.due[k])) return true; } return false; }
    double sec[3] = {}; u32 since = 0; // seconds for looking, for getting the picture off the card, and for packing it; and the count of frames at the start
    void add(const std::vector<u8>& p) { const double n = nowSec(); if (!out->frame(p.data())) throw Halt{ DISK }; sec[2] += nowSec() - n; frames++; go(); }
    void shoot(bool brush = true) { drain(); const double n = nowSec(); const bool pr = show && n - shown_ > .05; if (pr) shown_ = n; look(brush, pr); const double m = nowSec(); a.vk.layerIO(a.vk.scr, 0, px, false, 4); sec[0] += m - n; sec[1] += nowSec() - m; if (peek) peek(); add(px); }
    std::function<void()> first, peek, after; // for the tests: the old palette is there, a frame is made, the second painting is finished

    // ---- all of it -------------------------------------------------------------------------------------------------------
    void replay() {
        const std::vector<u8> log = a.rec.whole(); double all = 0; { Rec::Reader r(log); Rec::Event e; while (r.next(e)) all += Rec::shown(e); } const double body = tmax(length(all, o.secs) * (double)Mp4Out::FPS - LEAD - FADE - HOLD, 1.0), step = tmax(all, .001) / body; h0 = step > 6 * frame() ? 1 / 30.0 : 1 / 60.0;
        a.ops.clear(); a.st.on = false; a.use = 0; a.newCanvas(a.rec.support, a.rec.shape); a.scrape(); a.timeScale = 1; a.testing = false; a.hairs.tool = -1; memset(a.brushSum, 0, sizeof a.brushSum); a.frame(.0002f, {}, false);
        if (!a.recStart.h.empty()) { a.use |= App::usedIn(a.recStart); if (App::layersFor(a.use) > a.vk.moreLayers()) a.moreColors(App::layersFor(a.use)); App::Sheet s = a.recStart; a.adopt(s); if (first) first(); }
        for (int i = 0; i < 40; i++) { look(false, false); if (!dull()) break; } shoot(false); for (int i = 1; i < LEAD; i++) add(px);
        Rec::Reader r(log); Rec::Event e; double at = 0, next = step; while (r.next(e)) {
            double g = e.gap, w = Rec::shown(e); const bool wait = g > 3; while (at + w >= next && w > 1e-9) { const double f = (next - at) / w; pass(g * f, wait); g -= g * f; w -= w * f; at = next; next += step; part = (float)(at / all) * .97f; shoot(); }
            pass(g, wait); at += w; apply(e);
        }
        a.st.on = false; drain(); if (owe > 0) a.frame((float)tmin(owe, .1), {}, false); away = 99; shoot(false); shot0 = px; if (after) after();
    }
    std::vector<u8> shot0;
    Res make(const char* path, const Opt& q) {
        if (!a.rec.on || !a.rec.strokes) return NOTHING; double on, beside_; a.weigh(on, beside_); if (Renderer::freeRamMB() < on + 1500) return MEMORY; size(q); Mp4Out file(path, W, H); if (!file.ok) { LOG("       no encoder: %08lx", (unsigned long)file.why); return ENCODER; } out = &file;
        count = region = frames = 0; away = 99; owe = 0; part = 0; begun = false; sec[0] = sec[1] = sec[2] = 0; since = a.frameNo; const double t0 = nowSec(); Res res = DONE; Rec::Hush hush(a.rec);
        // what the interface and the bench were like
        const v2 pan = u.pan, m = u.m; const float zoom = u.zoom, built = u.built; const int uw = u.W, uh = u.H, act = u.act, sw = a.vk.scr.w, sh = a.vk.scr.h; const bool cap = u.cap, over = u.overPanel, sb = u.showBrush, bare = a.bare; const float cv[8] = { a.G.cv[0], a.G.cv[1], a.G.cv[2], a.G.cv[3], a.G.pv[0], a.G.pv[1], a.G.pv[2], a.G.pv[3] };
        const std::vector<u8> bench = a.takeBench(); const int tech = a.vk.techOn; App::Sheet old; a.still = a.shotOn = false; a.sheetOf(old, true);
        u.cap = u.overPanel = false; u.showBrush = true; u.act = 0; a.bare = false; u.W = W; u.H = H; u.scaleTo(H / 900.0f); { const float s = u.s, w = side - 40 * s; u.film = true; u.filmPal = { floorf(pw + 20 * s), floorf(H - 20 * s - w * 1.25f), floorf(w), floorf(w * 1.25f) }; } a.vk.setScreen(W, H); a.vk.boxed = true;
        try { replay(); } catch (Halt& x) { res = x.why; } catch (const std::bad_alloc&) { res = MEMORY; }
        LOG("       painted again in %.1f s: %d frames of it, %d of video. Looking %.1f s, fetching %.1f, packing %.1f", nowSec() - t0, (int)(a.frameNo - since), frames, sec[0], sec[1], sec[2]);
        // the painting comes back
        a.ops.clear(); a.giveBench(bench); a.st.on = a.still = a.shotOn = false; a.testing = true; a.blankRegion(0); a.blankRegion(1); a.slot[0].valid = a.slot[1].valid = false; a.vk.techOn = tech; a.vk.passes(); a.hairs.tool = -1; memset(a.brushSum, 0, sizeof a.brushSum); a.skip = 0; a.timeScale = 1; a.back.clear(); a.adopt(old); a.reload(true);
        for (int i = 0; i < 600 && (i < 2 || !a.ops.empty() || dull()); i++) a.frame(1e-5f, {}, false);
        if (res == DONE) try { a.giveBench(bench); a.st.on = false; count = a.rec.strokes; look(false, show); a.vk.layerIO(a.vk.scr, 0, px, false, 4); std::vector<u8> mix(px.size()); for (int i = 1; i <= FADE; i++) { const float t = i / (float)FADE; const int k = (int)(t * t * (3 - 2 * t) * 256 + .5f); parFor(16, [&](int j) { for (size_t n = px.size() * j / 16; n < px.size() * (j + 1) / 16; n++) mix[n] = (u8)((shot0[n] * (256 - k) + px[n] * k + 128) >> 8); }); add(mix); } for (int i = 0; i < HOLD; i++) add(px); part = 1; if (!file.done()) res = DISK; } catch (Halt& x) { res = x.why; } catch (const std::bad_alloc&) { res = MEMORY; }
        a.giveBench(bench); a.st.on = false; a.shotDue = true; a.bare = bare; u.film = false; u.cap = cap; u.overPanel = over; u.showBrush = sb; u.act = act; u.pan = pan; u.zoom = zoom; u.m = m; u.W = uw; u.H = uh; u.scaleTo(built); a.vk.boxed = false; a.vk.setScreen(sw, sh); memcpy(a.G.cv, cv, 16); memcpy(a.G.pv, cv + 4, 16); out = 0; px = {}; shot0 = {}; if (file.why != S_OK) LOG("       writing the video: %08lx", (unsigned long)file.why); return res;
    }
};
