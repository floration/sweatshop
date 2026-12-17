// editor.h - the scene maker: a top-down map of the traced floor plan where cameras (with their switch zones), lights
// and the spawn point are placed, a live 320x240 preview through the PS1 pipeline, background baking on a worker thread,
// and hot reload of the scene file (so the geometry can be edited by hand while the editor stays open).
#pragma once
#include "game.h"
#include <wincodec.h>
#include <commdlg.h>
#include <memory>

static bool loadImageWIC(const std::string& path, std::vector<u32>& px, int& w, int& h) {
    IWICImagingFactory* f = 0; if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, 0, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&f)))) return false;
    std::wstring wp(path.begin(), path.end()); IWICBitmapDecoder* d = 0; IWICBitmapFrameDecode* fr = 0; IWICFormatConverter* cv = 0; bool ok = false;
    if (SUCCEEDED(f->CreateDecoderFromFilename(wp.c_str(), 0, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &d)) && SUCCEEDED(d->GetFrame(0, &fr)) && SUCCEEDED(f->CreateFormatConverter(&cv)) &&
        SUCCEEDED(cv->Initialize(fr, GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, 0, 0, WICBitmapPaletteTypeCustom))) {
        UINT W, H; cv->GetSize(&W, &H); w = (int)W; h = (int)H; px.resize((size_t)w * h); ok = SUCCEEDED(cv->CopyPixels(0, W * 4, W * H * 4, (BYTE*)px.data()));
    }
    if (cv) cv->Release(); if (fr) fr->Release(); if (d) d->Release(); f->Release(); return ok;
}
static u64 fileStamp(const std::string& p) { WIN32_FILE_ATTRIBUTE_DATA a; if (!GetFileAttributesExA(p.c_str(), GetFileExInfoStandard, &a)) return 0; return (u64)a.ftLastWriteTime.dwHighDateTime << 32 | a.ftLastWriteTime.dwLowDateTime; }

static const u32 CAMCOL[8] = { 0xff40d0ff, 0xff60ff70, 0xffff8050, 0xff40a0ff, 0xffff60e0, 0xff50ffff, 0xffa0a0ff, 0xff80ffc0 };

struct Editor {
    Engine* E = 0; float zoom = 28, panX = 5, panZ = 5; int sel = -1, selL = -1, drag = 0, lmx = 0, lmy = 0; bool zoneEdit = false, showWalk = false, showPlan = true, live = false, dirty = false, wantPlay = false; P2 playFrom; bool playFromMouse = false;
    std::vector<u32> plan; int planW = 0, planH = 0; std::string planLoaded; std::string status; float statusT = 0; u64 stamp = 0; float pollT = 0;
    std::thread worker; std::atomic<int> bakeDone{ 0 }; std::atomic<bool> baking{ false }; std::atomic<int> bakeCur{ -1 }; int bakeTotal = 0, seenDone = 0; BakeProgress prog; std::unique_ptr<Scene> snap; std::vector<int> bakeList;
    int W = 640, H = 400, mapW = 300; P2 hover = { 0, 0 }; bool hoverIn = false; std::vector<u32> prev;

    ~Editor() { if (worker.joinable()) worker.join(); }
    void say(const std::string& s) { status = s; statusT = 4; LOG("%s", s.c_str()); }
    void opened() { stamp = fileStamp(E->sc.path); loadPlan(); needFit = true; sel = E->sc.cams.empty() ? -1 : 0; selL = -1; zoneEdit = false; dirty = false; }
    void loadPlan() {
        plan.clear(); planW = planH = 0; planLoaded.clear(); if (E->sc.planPath.empty()) return; std::string p = E->sc.planPath; std::string dir = E->sc.path.substr(0, E->sc.path.find_last_of("/\\") + 1);
        if (!loadImageWIC(p, plan, planW, planH) && !loadImageWIC(dir + p, plan, planW, planH)) { say("could not load plan image " + p); return; } planLoaded = p;
    }
    bool needFit = true; int pv = 1;
    void fit() { const Scene& s = E->sc; needFit = false; panX = (s.minX + s.maxX) * .5f; panZ = (s.minZ + s.maxZ) * .5f; zoom = tmin((mapW - 40) / tmax(1.0f, s.maxX - s.minX), (H - 40) / tmax(1.0f, s.maxZ - s.minZ)); zoom = clampf(zoom, 4, 200); }
    float sx(float x) const { return mapW * .5f + (x - panX) * zoom; } float sy(float z) const { return H * .5f + (z - panZ) * zoom; }
    P2 w(int x, int y) const { return P(panX + (x - mapW * .5f) / zoom, panZ + (y - H * .5f) / zoom); }
    bool save() { Scene& s = E->sc; for (auto& c : s.cams) s.snapCam(c); if (!s.save(s.path)) { say("could not save " + s.path); return false; } stamp = fileStamp(s.path); dirty = false; say("saved " + s.path); return true; }
    void changed(bool lighting = false) { dirty = true; if (lighting) E->sc.rehash(); }

    void reload(bool keepEdits) {
        Scene old = E->sc; Scene n; if (!n.load(old.path)) { say("reload failed: " + n.err); return; }
        if (keepEdits) { n.cams = old.cams; n.lights = old.lights; n.spawn = old.spawn; n.spawnYaw = old.spawnYaw; n.ambient = old.ambient; n.rehash(); n.build(); }
        E->sc = n; E->rebuild(); E->loadBgs(); stamp = fileStamp(n.path); if (sel >= (int)n.cams.size()) sel = (int)n.cams.size() - 1; if (selL >= (int)n.lights.size()) selL = -1; if (n.planPath != old.planPath) loadPlan();
        say(keepEdits ? "scene file changed on disk: geometry reloaded, your camera edits kept" : "reloaded " + n.path);
    }
    void startBake(bool all, bool onlySel) {
        if (baking) { say("already baking"); return; } if (dirty) save(); Scene& s = E->sc; bakeList.clear();
        for (int i = 0; i < (int)s.cams.size(); i++) { if (onlySel && i != sel) continue; if (all || onlySel || !E->fresh(i)) bakeList.push_back(i); }
        if (bakeList.empty()) { say("every background is up to date (shift+B rebakes all)"); return; }
        snap.reset(new Scene(s)); bakeTotal = (int)bakeList.size(); bakeDone = 0; seenDone = 0; baking = true;
        if (worker.joinable()) worker.join();
        worker = std::thread([this]() { for (int i : bakeList) { bakeCur = i; Background bg = bakeCamera(*snap, snap->cams[i], &prog); saveBackground(bg, bgPath(*snap, snap->cams[i])); bakeDone++; } baking = false; });
        say("baking " + std::to_string(bakeTotal) + " background(s)...");
    }

    // 2D field of view, ray cast against the wall segments
    std::vector<P2> fovPoly(const Cam& c) const {
        std::vector<P2> out; P2 o = P(c.pos.x, c.pos.z); float yaw = atan2f(c.tgt.x - c.pos.x, -(c.tgt.z - c.pos.z)); float hf = atanf(tanf(c.fov * PI / 360) * 4 / 3); out.push_back(o);
        for (int i = 0; i <= 32; i++) { float a = yaw - hf + 2 * hf * i / 32; P2 d = P(sinf(a), -cosf(a)); float best = 25;
            for (auto& s : E->sc.solid) { P2 e = sub2(s.b, s.a); float den = cross2(d, e); if (fabsf(den) < 1e-6f) continue; P2 ao = sub2(s.a, o); float t = cross2(ao, e) / den, u = cross2(ao, d) / den; if (t > .05f && u >= 0 && u <= 1 && t < best) best = t; }
            out.push_back(P(o.x + d.x * best, o.z + d.z * best)); }
        return out;
    }

    void frame(Canvas& cv, int cw, int ch, float dt) {
        W = tmax(640, cw); H = tmax(400, ch); pv = (W >= 1150 && H >= 600) ? 2 : 1; mapW = W - (psx::SW * pv + 16); cv.resize(W, H); Scene& s = E->sc; statusT -= dt; if (needFit) fit();
        // hot reload
        pollT -= dt; if (pollT <= 0) { pollT = 1; u64 st = fileStamp(s.path); if (st && st != stamp) reload(dirty); }
        if (baking || seenDone < bakeDone) { if (seenDone < bakeDone) { seenDone = bakeDone; E->loadBgs(); if (!baking && seenDone >= bakeTotal) say("baked " + std::to_string(bakeTotal) + " background(s) into " + bakeDir(s)); } }
        input(dt);
        // ---- map ----
        cv.clip(0, 0, mapW, H); cv.fill(0, 0, mapW, H, RGBc(18, 20, 24));
        if (showPlan && planW) for (int y = 0; y < H; y++) for (int x = 0; x < mapW; x++) { P2 p = w(x, y); int px = (int)((p.x - s.planX) * s.planPPM), py = (int)((p.z - s.planZ) * s.planPPM); if (px >= 0 && py >= 0 && px < planW && py < planH) { u32 c = plan[(size_t)py * planW + px]; cv.px[(size_t)y * W + x] = RGBc((c & 255) * 2 / 5, (c >> 8 & 255) * 2 / 5, (c >> 16 & 255) * 2 / 5); } }
        if (zoom > 10) { for (int gx = (int)floorf(w(0, 0).x); gx <= (int)ceilf(w(mapW, 0).x); gx++) cv.blend((int)sx((float)gx), 0, 1, H, RGBc(255, 255, 255), 14); for (int gz = (int)floorf(w(0, 0).z); gz <= (int)ceilf(w(0, H).z); gz++) cv.blend(0, (int)sy((float)gz), mapW, 1, RGBc(255, 255, 255), 14); }
        for (auto& r : s.rooms) { std::vector<P2> q; for (auto& p : r.pts) q.push_back(P(sx(p.x), sy(p.z))); cv.poly(q, RGBc(70, 80, 100), planW && showPlan ? 40 : 90); }
        if (showWalk) for (int y = 0; y < H; y += 1) for (int x = 0; x < mapW; x += 1) { P2 p = w(x, y); if (s.grid.ok(p.x, p.z)) cv.pblend(x, y, RGBc(60, 255, 90), 40); }
        if (sel >= 0 && sel < (int)s.cams.size()) { std::vector<P2> fp = fovPoly(s.cams[sel]); for (auto& p : fp) p = P(sx(p.x), sy(p.z)); cv.poly(fp, CAMCOL[sel % 8], 45); }
        for (size_t i = 0; i < s.cams.size(); i++) { auto& z = s.cams[i].zone; if (z.size() < 2) continue; std::vector<P2> q; for (auto& p : z) q.push_back(P(sx(p.x), sy(p.z))); if ((int)i == sel && z.size() > 2) cv.poly(q, CAMCOL[i % 8], 35);
            for (size_t j = 0; j < q.size(); j++) { if (j + 1 == q.size() && (int)i == sel && zoneEdit) break; P2 a = q[j], b = q[(j + 1) % q.size()]; cv.line((int)a.x, (int)a.z, (int)b.x, (int)b.z, CAMCOL[i % 8], (int)i == sel ? 255 : 110); } }
        for (auto& sg : s.solid) cv.line((int)sx(sg.a.x), (int)sy(sg.a.z), (int)sx(sg.b.x), (int)sy(sg.b.z), RGBc(230, 230, 230));
        for (auto& o : s.openings) cv.line((int)sx(o.a.x), (int)sy(o.a.z), (int)sx(o.b.x), (int)sy(o.b.z), o.door ? RGBc(255, 150, 40) : RGBc(90, 200, 255));
        for (auto& r : s.rooms) { if (r.pts.empty()) continue; float cx = 0, cz = 0; for (auto& p : r.pts) { cx += p.x; cz += p.z; } cx /= r.pts.size(); cz /= r.pts.size(); if (zoom > 14) cv.text((int)sx(cx) - Canvas::textW(r.name.c_str()) / 2, (int)sy(cz) - 4, r.name.c_str(), RGBc(150, 160, 180)); }
        for (size_t i = 0; i < s.lights.size(); i++) { auto& l = s.lights[i]; int x = (int)sx(l.p.x), y = (int)sy(l.p.z); u32 c = rgbf(V(tmin(1.0f, l.col.x), tmin(1.0f, l.col.y), tmin(1.0f, l.col.z))); if ((int)i == selL) cv.circle(x, y, (int)(l.radius * zoom), c, false); cv.circle(x, y, 4, (int)i == selL ? RGBc(255, 255, 255) : c, true); }
        { int x = (int)sx(s.spawn.x), y = (int)sy(s.spawn.z); vec3 f = fwdOf(s.spawnYaw); cv.circle(x, y, 5, RGBc(80, 255, 80), false); cv.line(x, y, x + (int)(f.x * 12), y + (int)(f.z * 12), RGBc(80, 255, 80)); cv.text(x + 7, y - 4, "spawn", RGBc(80, 255, 80)); }
        for (size_t i = 0; i < s.cams.size(); i++) { auto& c = s.cams[i]; int x = (int)sx(c.pos.x), y = (int)sy(c.pos.z), tx = (int)sx(c.tgt.x), ty = (int)sy(c.tgt.z); u32 col = CAMCOL[i % 8]; bool S_ = (int)i == sel;
            cv.line(x, y, tx, ty, col, S_ ? 220 : 90); cv.circle(tx, ty, 3, col, false); cv.fill(x - 4, y - 4, 9, 9, S_ ? RGBc(255, 255, 255) : col); cv.fill(x - 2, y - 2, 5, 5, E->fresh((int)i) ? RGBc(20, 20, 20) : RGBc(220, 40, 40)); cv.text(x + 7, y - 12, c.name.c_str(), col); }
        if (hoverIn) cv.circle((int)sx(hover.x), (int)sy(hover.z), (int)tmax(2.0f, .25f * zoom), RGBc(255, 255, 120), false);
        cv.text(6, 6, s.name.c_str(), RGBc(255, 230, 120)); char b[256]; snprintf(b, sizeof b, "%s%s", s.path.c_str(), dirty ? "  (unsaved)" : ""); cv.text(6, 6 + TXT_LH, b, RGBc(150, 150, 150));
        if (zoneEdit) cv.text(6, H - 18, "ZONE EDIT: click adds a point, backspace removes, right click or Z finishes", RGBc(255, 255, 120));
        cv.noclip();
        // ---- side panel ----
        int px0 = mapW + 8, infoY = 16 + psx::SH * pv; cv.fill(mapW, 0, W - mapW, H, RGBc(30, 32, 38)); cv.fill(mapW, 0, 1, H, RGBc(70, 74, 84));
        if (sel >= 0 && sel < (int)s.cams.size()) {
            bool fr = E->fresh(sel); vec3 ap = hoverIn ? V(hover.x, 0, hover.z) : V(s.spawn.x, 0, s.spawn.z); float ay = hoverIn ? atan2f(s.cams[sel].pos.x - ap.x, -(s.cams[sel].pos.z - ap.z)) : s.spawnYaw;
            Key k = E->chr.anims.sample(A_IDLE, 0); E->frame(sel, live || !fr, true, k, ap, ay, 0, 0, 0, 0, ap); prev.resize(psx::SW * psx::SH); E->gpu.display(prev.data());
            for (int y = 0; y < psx::SH * pv; y++) for (int x = 0; x < psx::SW * pv; x++) cv.pset(px0 + x, 8 + y, prev[(y / pv) * psx::SW + x / pv]);
            cv.frame(px0 - 1, 7, psx::SW * pv + 2, psx::SH * pv + 2, CAMCOL[sel % 8]);
            const char* tag = (live || !fr) ? (fr ? "LIVE POLYGONS" : (E->bgs[sel].ok ? "STALE - B to rebake" : "NOT BAKED - B to bake")) : "BAKED BACKGROUND"; cv.blend(px0, 8, Canvas::textW(tag) + 8, 15, 0, 150); cv.text(px0 + 4, 11, tag, fr && !live ? RGBc(140, 255, 140) : RGBc(255, 170, 90));
            const Cam& c = s.cams[sel]; int y = infoY;
            snprintf(b, sizeof b, "camera %s  (%d of %d)", c.name.c_str(), sel + 1, (int)s.cams.size()); cv.text(px0, y, b, CAMCOL[sel % 8]); y += TXT_LH;
            snprintf(b, sizeof b, "pos %.2f %.2f %.2f   fov %.0f", c.pos.x, c.pos.y, c.pos.z, c.fov); cv.text(px0, y, b, RGBc(210, 210, 210)); y += TXT_LH;
            snprintf(b, sizeof b, "look %.2f %.2f %.2f   zone %d pts", c.tgt.x, c.tgt.y, c.tgt.z, (int)c.zone.size()); cv.text(px0, y, b, RGBc(210, 210, 210)); y += TXT_LH + 4;
        } else { cv.text(px0, 12, "no camera selected", RGBc(200, 200, 200)); cv.text(px0, 12 + TXT_LH, "C places one at the mouse", RGBc(150, 150, 150)); }
        if (selL >= 0 && selL < (int)s.lights.size()) { auto& l = s.lights[selL]; snprintf(b, sizeof b, "light %d: y %.2f  radius %.1f  power %.2f", selL + 1, l.p.y, l.radius, l.power); cv.text(px0, infoY + 3 * TXT_LH + 4, b, RGBc(255, 230, 150)); }
        const char* help[] = { "drag square: move cam   drag ring: aim", "C new cam  Del delete  Tab next cam", "Z draw zone  X clear zone  [ ] fov",
            "PgUp/PgDn height  Home/End aim height", "L new light  +/- radius  U/J height", "G spawn here  B bake  shift+B bake all",
            "Enter play  shift+Enter play from mouse", "space live/baked  W walk  I plan  F fit", "ctrl+S save  F5 reload  ctrl+O open" };
        const int NH = 9;
        int hy = tmax(infoY + 5 * TXT_LH, H - NH * TXT_LH - 30); for (int i = 0; i < NH; i++) cv.text(px0, hy + i * TXT_LH, help[i], RGBc(140, 146, 160));
        if (baking) { int bw = 320; float f = (bakeDone + (float)prog.rows / tmax(1, prog.total)) / tmax(1, bakeTotal); cv.fill(px0, H - 14, bw, 8, RGBc(50, 50, 60)); cv.fill(px0, H - 14, (int)(bw * f), 8, RGBc(255, 170, 60));
            snprintf(b, sizeof b, "baking %d/%d: %s", (int)bakeDone + 1, bakeTotal, bakeCur >= 0 && bakeCur < (int)snap->cams.size() ? snap->cams[bakeCur].name.c_str() : ""); cv.text(px0, H - 28, b, RGBc(255, 200, 120)); }
        else if (statusT > 0) { int tw = Canvas::textW(status.c_str()); cv.blend(4, H - 22 - (zoneEdit ? 16 : 0), tw + 8, 16, 0, 170); cv.text(8, H - 18 - (zoneEdit ? 16 : 0), status.c_str(), RGBc(255, 255, 255)); }
    }

    void input(float dt) {
        Scene& s = E->sc; int mx = g_in.mx, my = g_in.my; bool inMap = mx >= 0 && mx < mapW && my >= 0 && my < H; P2 m = w(mx, my); bool ctrl = key(VK_CONTROL), shift = key(VK_SHIFT);
        hover = m; hoverIn = inMap && s.grid.ok(m.x, m.z);
        Cam* c = sel >= 0 && sel < (int)s.cams.size() ? &s.cams[sel] : 0;
        if (g_in.wheel && inMap) { if (ctrl && c) { c->fov = clampf(c->fov - g_in.wheel * 2.0f, 15, 100); changed(); } else { P2 before = m; zoom = clampf(zoom * (g_in.wheel > 0 ? 1.2f : 1 / 1.2f), 4, 300); P2 after = w(mx, my); panX += before.x - after.x; panZ += before.z - after.z; } }
        if (g_in.rbHit && zoneEdit) { zoneEdit = false; say("zone finished"); }
        else if (g_in.rb || g_in.mb) { if (drag == 9) { panX -= (mx - lmx) / zoom; panZ -= (my - lmy) / zoom; } else if (inMap) drag = 9; }
        else if (drag == 9) drag = 0;
        if (g_in.lbHit && inMap) {
            drag = 0;
            if (zoneEdit && c) { c->zone.push_back(P(roundf(m.x * 20) / 20, roundf(m.z * 20) / 20)); changed(); }
            else {
                float best = 9 / zoom; auto near_ = [&](float x, float z) { return len(V(x - m.x, 0, z - m.z)); };
                if (c && near_(c->tgt.x, c->tgt.z) < best) { drag = 2; }
                for (size_t i = 0; i < s.cams.size() && !drag; i++) if (near_(s.cams[i].pos.x, s.cams[i].pos.z) < best) { sel = (int)i; selL = -1; drag = 1; }
                for (size_t i = 0; i < s.cams.size() && !drag; i++) if (near_(s.cams[i].tgt.x, s.cams[i].tgt.z) < best) { sel = (int)i; selL = -1; drag = 2; }
                for (size_t i = 0; i < s.lights.size() && !drag; i++) if (near_(s.lights[i].p.x, s.lights[i].p.z) < best) { selL = (int)i; drag = 3; }
                if (!drag && near_(s.spawn.x, s.spawn.z) < best) drag = 4;
                if (!drag) { selL = -1; }
            }
        }
        if (!g_in.lb && drag >= 1 && drag <= 4) { if (drag == 3) { s.rehash(); } drag = 0; }
        c = sel >= 0 && sel < (int)s.cams.size() ? &s.cams[sel] : 0;
        if (g_in.lb && (mx != lmx || my != lmy)) {
            if (drag == 1 && c) { c->pos.x = m.x; c->pos.z = m.z; changed(); }
            if (drag == 2 && c) { c->tgt.x = m.x; c->tgt.z = m.z; changed(); }
            if (drag == 3 && selL >= 0) { s.lights[selL].p.x = m.x; s.lights[selL].p.z = m.z; changed(true); }
            if (drag == 4) { s.spawn = m; changed(); }
        }
        lmx = mx; lmy = my;
        if (hit('C') && inMap && !ctrl) { Cam n; int k = (int)s.cams.size() + 1; for (;; k++) { bool used = false; for (auto& q : s.cams) if (q.name == "cam" + std::to_string(k)) used = true; if (!used) break; }
            n.name = "cam" + std::to_string(k); float rh = s.roomHeightAt(m); n.pos = V(m.x, rh - .3f, m.z); int ri = s.roomAt(m); P2 tg = P(m.x + 2, m.z + 2);
            if (ri >= 0) { float cx = 0, cz = 0; for (auto& p : s.rooms[ri].pts) { cx += p.x; cz += p.z; } cx /= s.rooms[ri].pts.size(); cz /= s.rooms[ri].pts.size(); if (len(V(cx - m.x, 0, cz - m.z)) > .5f) tg = P(cx, cz); }
            n.tgt = V(tg.x, .9f, tg.z); n.fov = 55; s.cams.push_back(n); sel = (int)s.cams.size() - 1; E->bgs.push_back(Background()); changed(); say("new camera " + n.name); }
        if (hit(VK_TAB) && !s.cams.empty()) { sel = (sel + (shift ? (int)s.cams.size() - 1 : 1)) % (int)s.cams.size(); zoneEdit = false; }
        if (hit(VK_DELETE)) { if (selL >= 0 && selL < (int)s.lights.size()) { s.lights.erase(s.lights.begin() + selL); selL = -1; changed(true); say("light deleted"); } else if (c) { s.cams.erase(s.cams.begin() + sel); if (sel < (int)E->bgs.size()) E->bgs.erase(E->bgs.begin() + sel); sel = tmin(sel, (int)s.cams.size() - 1); zoneEdit = false; changed(); say("camera deleted"); } }
        c = sel >= 0 && sel < (int)s.cams.size() ? &s.cams[sel] : 0;
        if (c) {
            float step = shift ? .02f : .1f;
            if (hit(VK_PRIOR)) { c->pos.y += step; changed(); } if (hit(VK_NEXT)) { c->pos.y = tmax(.2f, c->pos.y - step); changed(); }
            if (hit(VK_HOME)) { c->tgt.y += step; changed(); } if (hit(VK_END)) { c->tgt.y -= step; changed(); }
            if (hit('Z')) { zoneEdit = !zoneEdit; if (zoneEdit) say("zone edit: click to add points around the area this camera covers"); }
            if (hit('X') && !c->zone.empty()) { c->zone.clear(); changed(); say("zone cleared (camera now switches by visibility)"); }
            if (hit(VK_BACK) && !c->zone.empty()) { c->zone.pop_back(); changed(); }
            if (hit(VK_OEM_4)) { c->fov = tmax(15.0f, c->fov - 2); changed(); } if (hit(VK_OEM_6)) { c->fov = tmin(100.0f, c->fov + 2); changed(); }
        }
        if (hit(VK_ESCAPE)) { if (zoneEdit) zoneEdit = false; else { sel = -1; selL = -1; } }
        if (hit('L') && inMap) { Light l; l.p = V(m.x, s.roomHeightAt(m) - .3f, m.z); l.col = V(1, .88f, .72f); l.radius = 6; s.lights.push_back(l); selL = (int)s.lights.size() - 1; changed(true); say("new light"); }
        if (selL >= 0 && selL < (int)s.lights.size()) { Light& l = s.lights[selL];
            if (hit(VK_OEM_PLUS) || hit(VK_ADD)) { if (ctrl) l.power += .1f; else l.radius += .5f; changed(true); }
            if (hit(VK_OEM_MINUS) || hit(VK_SUBTRACT)) { if (ctrl) l.power = tmax(.1f, l.power - .1f); else l.radius = tmax(1.0f, l.radius - .5f); changed(true); }
            if (hit('U')) { l.p.y += .1f; changed(true); } if (hit('J')) { l.p.y = tmax(.1f, l.p.y - .1f); changed(true); } }
        if (hit('G') && inMap) { s.spawn = m; if (c) s.spawnYaw = atan2f(m.x - c->pos.x, -(m.z - c->pos.z)); changed(); say("spawn moved"); }
        if (hit('B') && !ctrl) startBake(shift, false);
        if (hit('B') && ctrl) startBake(false, true);
        if (hit(VK_SPACE)) live = !live;
        if (hit('W')) showWalk = !showWalk;
        if (hit('I')) showPlan = !showPlan;
        if (hit('F') && !ctrl) fit();
        if (hit('S') && ctrl) save();
        if (hit(VK_F5)) reload(false);
        if (hit('O') && ctrl) openDialog();
        if (hit(VK_RETURN)) { if (dirty) save(); wantPlay = true; playFromMouse = shift && hoverIn; playFrom = m; }
    }
    void openDialog() {
        char file[MAX_PATH] = { 0 }; OPENFILENAMEA o = {}; o.lStructSize = sizeof o; o.lpstrFilter = "Scene files (*.scn)\0*.scn\0All files\0*.*\0"; o.lpstrFile = file; o.nMaxFile = MAX_PATH; o.Flags = OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;
        if (!GetOpenFileNameA(&o)) return; if (dirty) save(); Scene n; if (!n.load(file)) { say("could not open: " + n.err); return; } E->sc = n; E->rebuild(); E->loadBgs(); opened(); say(std::string("opened ") + file);
    }
};
